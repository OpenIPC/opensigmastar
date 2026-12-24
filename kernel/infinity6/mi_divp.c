// SPDX-License-Identifier: GPL-2.0
/*
 * mi_divp.ko for SigmaStar infinity6 (SSC323, SSC325), rebuilt from SigmaStar's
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
#include <linux/init.h>
#include <linux/interrupt.h>
#include <linux/kernel.h>
#include <linux/list.h>
#include <linux/mutex.h>
#include <linux/printk.h>
#include <linux/proc_fs.h>
#include <linux/sched.h>
#include <linux/semaphore.h>
#include <linux/string.h>
#include <linux/types.h>
#include <linux/wait.h>
#include <linux/module.h>
#include <linux/moduleparam.h>

#include "mi_common.h"

struct mi_device;

#define MI_DIVP_IMPL_C_FILE "/home/zhiyong.fan/work/alkaid/I6/develop_i6_ipc_Macaron-ALPHA023-0531/sdk/interface/src/divp/../../../impl/divp/mi_divp_impl.c"
#define MI_DIVP_SRC "/home/zhiyong.fan/work/alkaid/I6/develop_i6_ipc_Macaron-ALPHA023-0531/sdk/interface/src/divp/../../../impl/divp/mi_divp_impl.c"
#define DIVP_ENQ_LOG_ON(level, func)					\
	(MI_DEVICE_GetDebugLevel() > (level) ||				\
	 MI_DEVICE_IsDebugFuncMatch(func) ||				\
	 MI_DEVICE_IsDebugFileMatch(MI_DIVP_IMPL_C_FILE))

/*
 * The first argument is the print callback, and the binary passes that same
 * pointer again as the callback's first argument. mi_sys calls the callbacks
 * with its two word handle spread over the first two arguments, so this is how
 * the print function gets it.
 */
typedef int (*mi_divp_dump_fn)(void *, void *, const char *, ...);

extern void MHAL_DIVP_CleanFrameDoneIsr(void);
extern int MHAL_DIVP_DeInit(int id);
extern int MHAL_DIVP_DestroyInstance(void *hInstance);
extern int MHAL_DIVP_EnableFrameDoneIsr(int enable);
extern int MHAL_DIVP_GetChipCapbility(u32 u32Index, u32 *pu32Caps);
extern int MHAL_DIVP_GetIrqNum(u32 *irq);
extern int MHAL_DIVP_Init(int id);
extern int MHAL_DIVP_ProcessDramData(void *instance, void *in_info, void *out_info, u32 arg4);
extern int MHAL_DIVP_SetAttr(void *instance, u32 attr_type, void *value, u32 arg4);
extern int MI_COMMON_Print(const char *fmt, ...);
extern struct proc_dir_entry *MI_COMMON_RealGetSelfDir(struct proc_dir_entry *dir);
extern void MI_SYS_LOG_IMPL_PrintLog(const char *fmt, ...);
extern int MHAL_DIVP_CreateInstance(u32 dev_idx, u16 max_width, u16 max_height, int (*alloc)(u32, u32, u32, u32), int (*free)(u32, u32, u32, u32), u8 chn, void **instance);
extern int mi_rgn_DivpProcess(void *divp_info, u32 arg2, void *arg3);
extern int mi_rgn_NotifyFenceDone(u64 u64Fence);
extern int mi_sys_DisableChannel(void *hMiSys, u32 chn);
extern int mi_sys_DisableInputPort(void *hMiSys, u32 chn, u32 port, u32 arg4);
extern int mi_sys_DisableOutputPort(void *hMiSys, u32 chn, u32 port, u32 arg4);
extern int mi_sys_EnableChannel(void *hMiSys, u32 chn);
extern int mi_sys_EnableInputPort(void *hMiSys, u32 chn, u32 port, u32 arg4);
extern int mi_sys_EnableOutputPort(void *hMiSys, u32 chn, u32 port, u32 arg4);
extern void mi_sys_NotifyWakeupISREvent(u32 arg1, u8 arg2);
extern int mi_sys_PrivateDevChnHeapAlloc(u32, u32, u32, const char *, ...);
extern int mi_sys_PrivateDevChnHeapFree(u32, u32, u32, u32, ...);
extern int mi_sys_RegistCommand(const char *name, u32 arg1, void *handler, void *handle);
extern void *mi_sys_RegisterDev(void *dev_info, void *arg1, void *proc_ops, struct proc_dir_entry *dir);
extern int mi_sys_UnRegisterDev(void *handle);

int MI_DIVP_CreateChn(u32 chn, u32 *attr);
int MI_DIVP_DestroyChn(u32 chn);
int MI_DIVP_SetChnAttr(u32 chn, u32 *attr);
int MI_DIVP_GetChnAttr(u32 chn, u32 *attr);
int MI_DIVP_StartChn(u32 chn);
int MI_DIVP_StopChn(u32 chn);
int MI_DIVP_SetOutputPortAttr(u32 chn, u32 *attr);
int MI_DIVP_GetOutputPortAttr(u32 chn, u32 *attr);
int MI_DIVP_RefreshChn(u32 chn);
long MI_DIVP_IOCTL_RefreshChn(void *ctx, void *payload);
int MI_DIVP_IOCTL_GetOutputPortAttr(void *ctx, void *payload);
long MI_DIVP_IOCTL_SetOutputPortAttr(void *ctx, void *payload);
int MI_DIVP_IOCTL_StopChn(void *ctx, void *payload);
int MI_DIVP_IOCTL_StartChn(void *ctx, void *payload);
int MI_DIVP_IOCTL_GetChnAttr(void *ctx, void *payload);
int MI_DIVP_IOCTL_SetChnAttr(void *ctx, void *payload);
int MI_DIVP_IOCTL_DestroyChn(void *ctx, void *payload);
void mi_divp_process_exit(void *client);
int mi_divp_process_init(void *client);
u32 MI_DEVICE_WrapperFunction(u8 idx);
u32 MI_DEVICE_GetDebugLevel(void);
bool MI_DEVICE_IsDebugFileMatch(const char *path);
bool MI_DEVICE_IsDebugFuncMatch(const char *func_name);
int MI_DIVP_IOCTL_CreateChn(void *ctx, void *payload);
struct mi_device *MI_DEVICE_Instance(void);
struct proc_dir_entry *MI_DEVICE_GetSelfDir(void);
int _MI_DIVP_CheckPassSkipMode(void);
int _MI_DIVP_OnBindInputPort(void);
int _MI_DIVP_OnUnBindInputPort(void);
int _MI_DIVP_OnBindOutputPort(void);
int _MI_DIVP_OnUnBindOutputPort(void);
int _MI_DIVP_OnDumpDevAttr(mi_divp_dump_fn print, void *arg2);
int _MI_DIVP_OnDumpChannelAttr(mi_divp_dump_fn print, void *arg2);
int _MI_DIVP_OnDumpInputPortAttr(mi_divp_dump_fn print, void *arg2);
int _MI_DIVP_OnDumpOutPortAttr(mi_divp_dump_fn print, void *arg2);
static int _MI_DIVP_OnHelp(void);
int mi_divp_Alloc(u32 arg1, u32 arg2, u32 arg3, u32 arg4);
int mi_divp_Free(u32 arg1, u32 arg2, u32 arg3, u32 arg4);
int mi_divp_CheckFrameID(mi_divp_dump_fn print, void *arg2, u32 arg3, u32 argc, char **argv);
int mi_divp_StopOneChnl(mi_divp_dump_fn print, void *arg2, u32 arg3, u32 argc, char **argv);
int mi_divp_ProcessOneChnl(mi_divp_dump_fn print, void *arg2, u32 arg3, u32 argc, char **argv);
irqreturn_t mi_divp_Isr(int arg1, void *pstDevRes);
int _MI_DIVP_DequeueOutputTask(u32 arg1, void *pstOutputTask, u32 arg3);
int _MI_DIVP_BarrierInputTask(void *arg1, u32 chn);
int _MI_DIVP_OnPreProcessInputTask(u32 arg1, void *pstInputTask, void *pstBufConfig);
int _mi_divp_CheckAttrValue(u32 *attr);
int _MI_DIVP_OnGetInputPortBindCapability(u32 arg1, u32 arg2, u32 arg3, void *pstPortBindCaps);
int _MI_DIVP_OnGetOutputPortBindCapability(u32 arg1, u32 arg2, u32 arg3, void *pstPortBindCaps);
int _MI_DIVP_DequeueInputTask(u32 arg1, void *pstInputTask);
int _MI_DIVP_CreateDevice(void);
int _MI_DIVP_CheckOutputTaskStatus(u32 arg1, void *pstOutputTask, u32 arg3);
int _MI_DIVP_CheckInputTaskStatus(u32 arg1, void *pstInputTask, u32 arg3);
int mi_divp_dump_FrameInfo(void *pstInputInfo, void *pstOutputInfo);
int _MI_DIVP_EnqueueInputTask(u32 arg1, void *pstInputTask, void *arg3);
int _MI_DIVP_IsrHandler(void);
int mi_divp_Init(void);
int MI_IMPL_DIVP_CreateChn(u32 chn, u32 *attr);
int MI_IMPL_DIVP_DestroyChn(u32 chn);
int MI_IMPL_DIVP_SetChnAttr(u32 chn, u32 *attr);
int MI_IMPL_DIVP_GetChnAttr(u32 chn, u32 *attr);
int MI_IMPL_DIVP_StartChn(u32 chn);
int MI_IMPL_DIVP_StopChn(int chn);
int mi_divp_DeInit(void);
int MI_IMPL_DIVP_RefreshChn(u32 divp_chn);
int MI_IMPL_DIVP_SetOutputPortAttr(u32 chn, u32 *attr);
int MI_IMPL_DIVP_GetOutputPortAttr(u32 chn, u32 *attr);
int __init init_module(void);
void __exit cleanup_module(void);

static u8 mi_divp_bss[0xb84] __aligned(8);

/*
 * The initialised objects, one block so that it keeps the stock .data layout.
 * The per-channel records in .bss have not been typed; the functions reach them
 * at their stock offsets.
 */
static struct {
	struct mutex lock;			/* 0x00 */
	mi_ioctl_fn ioctls[9];			/* 0x24 */
	unsigned int debug_level;		/* 0x48 */
	struct mi_device dev;			/* 0x4c */
	wait_queue_head_t isr_waitqueue;	/* 0x74 */
	struct semaphore task_list_sem;		/* 0x8c */
	struct list_head task_list;		/* 0xa8 */
} mi_divp_data = {
	.lock = __MUTEX_INITIALIZER(mi_divp_data.lock),
	.ioctls = {
		(mi_ioctl_fn)MI_DIVP_IOCTL_CreateChn,
		(mi_ioctl_fn)MI_DIVP_IOCTL_DestroyChn,
		(mi_ioctl_fn)MI_DIVP_IOCTL_SetChnAttr,
		(mi_ioctl_fn)MI_DIVP_IOCTL_GetChnAttr,
		(mi_ioctl_fn)MI_DIVP_IOCTL_StartChn,
		(mi_ioctl_fn)MI_DIVP_IOCTL_StopChn,
		(mi_ioctl_fn)MI_DIVP_IOCTL_SetOutputPortAttr,
		(mi_ioctl_fn)MI_DIVP_IOCTL_GetOutputPortAttr,
		(mi_ioctl_fn)MI_DIVP_IOCTL_RefreshChn,
	},
	.debug_level = 2,
	.dev = {
		.name = "divp",
		.ioctls = mi_divp_data.ioctls,
		.nr_ioctls = 9,
		.open = (void (*)(void *))mi_divp_process_init,
		.release = (void (*)(void *))mi_divp_process_exit,
	},
	.isr_waitqueue = __WAIT_QUEUE_HEAD_INITIALIZER(mi_divp_data.isr_waitqueue),
	.task_list_sem = __SEMAPHORE_INITIALIZER(mi_divp_data.task_list_sem, 1),
	.task_list = LIST_HEAD_INIT(mi_divp_data.task_list),
};

_Static_assert(offsetof(typeof(mi_divp_data), dev) == 0x4c, "dev");
_Static_assert(sizeof(mi_divp_data) == 0xb0, "data");

/*
 * In-kernel entry for command 0x40246900. The low byte selects the handler.
 * The 36-byte payload is the channel id followed by the 32-byte create
 * attributes. The handler may leave the mutex it locked in ctx[2]; it is
 * unlocked here. The handler's r0 is the return value.
 */
int MI_DIVP_CreateChn(u32 chn, u32 *attr)
{
	u32 payload[9];
	void *ctx[4];
	int (*handler)(void *ctx, void *payload);
	int ret;
	int i;

	memset(payload, 0, sizeof(payload));
	for (i = 0; i < 8; i++)
		payload[1 + i] = attr[i];
	payload[0] = chn;
	memset(ctx, 0, sizeof(ctx));
	handler = (int (*)(void *, void *))MI_DEVICE_WrapperFunction((u8)0x40246900);
	ret = handler(ctx, payload);
	if (ctx[2])
		mutex_unlock(ctx[2]);
	return ret;
}

EXPORT_SYMBOL(MI_DIVP_CreateChn);

/*
 * In-kernel entry for command 0x40046901. The low byte selects the handler.
 * The handler may leave the mutex it locked in ctx[2]; it is unlocked here.
 * The handler's r0 is the return value.
 */
int MI_DIVP_DestroyChn(u32 chn)
{
	void *ctx[4];
	u32 payload = chn;
	int (*handler)(void *ctx, void *payload);
	int ret;

	memset(ctx, 0, sizeof(ctx));
	handler = (int (*)(void *, void *))MI_DEVICE_WrapperFunction((u8)0x40046901);
	ret = handler(ctx, &payload);
	if (ctx[2])
		mutex_unlock(ctx[2]);
	return ret;
}

EXPORT_SYMBOL(MI_DIVP_DestroyChn);

/*
 * In-kernel entry for command 0x40246902. The low byte selects the handler.
 * The 36-byte payload is the channel id followed by the 32-byte channel
 * attributes.
 * The handler may leave the mutex it locked in ctx[2]; it is unlocked here.
 * The handler's r0 is the return value.
 */
int MI_DIVP_SetChnAttr(u32 chn, u32 *attr)
{
	u32 payload[9];
	void *ctx[4];
	int (*handler)(void *ctx, void *payload);
	int ret;
	int i;

	memset(payload, 0, sizeof(payload));
	for (i = 0; i < 8; i++)
		payload[1 + i] = attr[i];
	payload[0] = chn;
	memset(ctx, 0, sizeof(ctx));
	handler = (int (*)(void *, void *))MI_DEVICE_WrapperFunction((u8)0x40246902);
	ret = handler(ctx, payload);
	if (ctx[2])
		mutex_unlock(ctx[2]);
	return ret;
}

EXPORT_SYMBOL(MI_DIVP_SetChnAttr);

/*
 * In-kernel entry for command 0xc0246903. The low byte selects the handler.
 * The 36-byte payload is the channel id followed by the 32-byte channel
 * attributes, which are copied to the caller only if the handler returns 0.
 * The handler may leave the mutex it locked in ctx[2]; it is unlocked here.
 * The handler's r0 is the return value.
 */
int MI_DIVP_GetChnAttr(u32 chn, u32 *attr)
{
	u32 payload[9];
	void *ctx[4];
	int (*handler)(void *ctx, void *payload);
	int ret;
	int i;

	memset(payload, 0, sizeof(payload));
	payload[0] = chn;
	memset(ctx, 0, sizeof(ctx));
	handler = (int (*)(void *, void *))MI_DEVICE_WrapperFunction((u8)0xc0246903);
	ret = handler(ctx, payload);
	if (ctx[2])
		mutex_unlock(ctx[2]);
	if (!ret) {
		for (i = 0; i < 8; i++)
			attr[i] = payload[1 + i];
	}
	return ret;
}

EXPORT_SYMBOL(MI_DIVP_GetChnAttr);

/*
 * In-kernel entry for command 0x40046904. The low byte selects the handler.
 * The handler may leave the mutex it locked in ctx[2]; it is unlocked here.
 * The handler's r0 is the return value.
 */
int MI_DIVP_StartChn(u32 chn)
{
	void *ctx[4];
	u32 payload = chn;
	int (*handler)(void *ctx, void *payload);
	int ret;

	memset(ctx, 0, sizeof(ctx));
	handler = (int (*)(void *, void *))MI_DEVICE_WrapperFunction((u8)0x40046904);
	ret = handler(ctx, &payload);
	if (ctx[2])
		mutex_unlock(ctx[2]);
	return ret;
}

EXPORT_SYMBOL(MI_DIVP_StartChn);

/*
 * In-kernel entry for command 0x40046905. The low byte selects the handler.
 * The handler may leave the mutex it locked in ctx[2]; it is unlocked here.
 * The handler's r0 is the return value.
 */
int MI_DIVP_StopChn(u32 chn)
{
	void *ctx[4];
	u32 payload = chn;
	int (*handler)(void *ctx, void *payload);
	int ret;

	memset(ctx, 0, sizeof(ctx));
	handler = (int (*)(void *, void *))MI_DEVICE_WrapperFunction((u8)0x40046905);
	ret = handler(ctx, &payload);
	if (ctx[2])
		mutex_unlock(ctx[2]);
	return ret;
}

EXPORT_SYMBOL(MI_DIVP_StopChn);

/*
 * In-kernel entry for command 0x40146906. The low byte selects the handler.
 * The 20-byte payload is the channel id followed by the 16-byte output port
 * attributes.
 * The handler may leave the mutex it locked in ctx[2]; it is unlocked here.
 * The handler's r0 is the return value.
 */
int MI_DIVP_SetOutputPortAttr(u32 chn, u32 *attr)
{
	u32 payload[5];
	void *ctx[4];
	int (*handler)(void *ctx, void *payload);
	int ret;
	int i;

	memset(payload, 0, sizeof(payload));
	for (i = 0; i < 4; i++)
		payload[1 + i] = attr[i];
	payload[0] = chn;
	memset(ctx, 0, sizeof(ctx));
	handler = (int (*)(void *, void *))MI_DEVICE_WrapperFunction((u8)0x40146906);
	ret = handler(ctx, payload);
	if (ctx[2])
		mutex_unlock(ctx[2]);
	return ret;
}

EXPORT_SYMBOL(MI_DIVP_SetOutputPortAttr);

/*
 * In-kernel entry for command 0xc0146907. The low byte selects the handler.
 * The 20-byte payload is the channel id followed by the 16-byte output port
 * attributes, which are copied to the caller only if the handler returns 0.
 * The handler may leave the mutex it locked in ctx[2]; it is unlocked here.
 * The handler's r0 is the return value.
 */
int MI_DIVP_GetOutputPortAttr(u32 chn, u32 *attr)
{
	u32 payload[5];
	void *ctx[4];
	int (*handler)(void *ctx, void *payload);
	int ret;
	int i;

	memset(payload, 0, sizeof(payload));
	payload[0] = chn;
	memset(ctx, 0, sizeof(ctx));
	handler = (int (*)(void *, void *))MI_DEVICE_WrapperFunction((u8)0xc0146907);
	ret = handler(ctx, payload);
	if (ctx[2])
		mutex_unlock(ctx[2]);
	if (!ret) {
		for (i = 0; i < 4; i++)
			attr[i] = payload[1 + i];
	}
	return ret;
}

EXPORT_SYMBOL(MI_DIVP_GetOutputPortAttr);

/*
 * In-kernel entry for command 0x40046908. The low byte selects the handler.
 * The handler may leave the mutex it locked in ctx[2]; it is unlocked here.
 * The handler's r0 is the return value.
 */
int MI_DIVP_RefreshChn(u32 chn)
{
	void *ctx[4];
	u32 payload = chn;
	int (*handler)(void *ctx, void *payload);
	int ret;

	memset(ctx, 0, sizeof(ctx));
	handler = (int (*)(void *, void *))MI_DEVICE_WrapperFunction((u8)0x40046908);
	ret = handler(ctx, &payload);
	if (ctx[2])
		mutex_unlock(ctx[2]);
	return ret;
}

EXPORT_SYMBOL(MI_DIVP_RefreshChn);

/*
 * Ioctl handler. Reads the channel before taking the lock, records the lock in
 * ctx[2] for the dispatcher to release, then returns the implementation's result.
 * g_data_0000 is the .data object whose first word is the mutex.
 */
long MI_DIVP_IOCTL_RefreshChn(void *ctx, void *payload)
{
	u32 *args = payload;
	u32 chn = args[0];

	mutex_lock((struct mutex *)((u8 *)((char *)&mi_divp_data + 0x0)));
	*(void **)((u8 *)ctx + 0x8) = ((u8 *)((char *)&mi_divp_data + 0x0));
	return MI_IMPL_DIVP_RefreshChn(chn);
}

/* payload[0] is the channel id. The 16-byte port attribute block the callee
 * fills is copied to payload+4 after the call. The callee's r0 is the return
 * value. */
int MI_DIVP_IOCTL_GetOutputPortAttr(void *ctx, void *payload)
{
	u32 *args = payload;
	u32 chn = args[0];
	u32 attr[4];
	int ret;
	int i;

	memset(attr, 0, sizeof(attr));
	mutex_lock((struct mutex *)((u8 *)((char *)&mi_divp_data + 0x0)));
	*(void **)((u8 *)ctx + 0x8) = ((u8 *)((char *)&mi_divp_data + 0x0));
	ret = MI_IMPL_DIVP_GetOutputPortAttr(chn, attr);
	for (i = 0; i < 4; i++)
		args[1 + i] = attr[i];
	return ret;
}

/*
 * Ioctl handler. The channel is the first payload word and the port attribute
 * starts at the second, so it is passed as args + 1. The lock is recorded in
 * ctx[2] as in MI_DIVP_IOCTL_RefreshChn.
 */
long MI_DIVP_IOCTL_SetOutputPortAttr(void *ctx, void *payload)
{
	u32 *args = payload;
	u32 chn = args[0];

	mutex_lock((struct mutex *)((u8 *)((char *)&mi_divp_data + 0x0)));
	*(void **)((u8 *)ctx + 0x8) = ((u8 *)((char *)&mi_divp_data + 0x0));
	return MI_IMPL_DIVP_SetOutputPortAttr(chn, args + 1);
}

/* payload[0] is the channel id. The mutex address is stored at ctx+0x8 so the
 * dispatcher unlocks it. The callee's r0 is the return value. */
int MI_DIVP_IOCTL_StopChn(void *ctx, void *payload)
{
	int chn = *(int *)payload;

	mutex_lock((struct mutex *)((u8 *)((char *)&mi_divp_data + 0x0)));
	*(void **)((u8 *)ctx + 0x8) = ((u8 *)((char *)&mi_divp_data + 0x0));
	return MI_IMPL_DIVP_StopChn(chn);
}

/* payload[0] is the channel id. The mutex address is stored at ctx+0x8 so the
 * dispatcher unlocks it. The callee's r0 is the return value. */
int MI_DIVP_IOCTL_StartChn(void *ctx, void *payload)
{
	u32 chn = *(u32 *)payload;

	mutex_lock((struct mutex *)((u8 *)((char *)&mi_divp_data + 0x0)));
	*(void **)((u8 *)ctx + 0x8) = ((u8 *)((char *)&mi_divp_data + 0x0));
	return MI_IMPL_DIVP_StartChn(chn);
}

/* payload[0] is the channel id. The 32-byte attribute block the callee fills
 * is copied to payload+4 after the call. The callee's r0 is the return value. */
int MI_DIVP_IOCTL_GetChnAttr(void *ctx, void *payload)
{
	u32 *args = payload;
	u32 chn = args[0];
	u32 attr[8];
	int ret;
	int i;

	memset(attr, 0, sizeof(attr));
	mutex_lock((struct mutex *)((u8 *)((char *)&mi_divp_data + 0x0)));
	*(void **)((u8 *)ctx + 0x8) = ((u8 *)((char *)&mi_divp_data + 0x0));
	ret = MI_IMPL_DIVP_GetChnAttr(chn, attr);
	for (i = 0; i < 8; i++)
		args[1 + i] = attr[i];
	return ret;
}

/* payload[0] is the channel id, payload+4 the 32-byte attribute block. The
 * block is copied out of the payload before the mutex is taken. The callee's
 * r0 is the return value. */
int MI_DIVP_IOCTL_SetChnAttr(void *ctx, void *payload)
{
	u32 *args = payload;
	u32 chn = args[0];
	u32 attr[8];
	int ret;
	int i;

	memset(attr, 0, sizeof(attr));
	for (i = 0; i < 8; i++)
		attr[i] = args[1 + i];
	mutex_lock((struct mutex *)((u8 *)((char *)&mi_divp_data + 0x0)));
	*(void **)((u8 *)ctx + 0x8) = ((u8 *)((char *)&mi_divp_data + 0x0));
	ret = MI_IMPL_DIVP_SetChnAttr(chn, attr);
	return ret;
}

/* payload[0] is the channel id. The mutex address is stored at ctx+0x8 so the
 * dispatcher unlocks it. The callee's r0 is the return value. */
int MI_DIVP_IOCTL_DestroyChn(void *ctx, void *payload)
{
	u32 chn = *(u32 *)payload;

	mutex_lock((struct mutex *)((u8 *)((char *)&mi_divp_data + 0x0)));
	*(void **)((u8 *)ctx + 0x8) = ((u8 *)((char *)&mi_divp_data + 0x0));
	return MI_IMPL_DIVP_DestroyChn(chn);
}

/* Release callback of a /dev/mi_divp open file. The file object is a mi_file:
 * the mi_device pointer at +0, the tgid at +4. The device name is at +0xc of
 * the mi_device. */
void mi_divp_process_exit(void *client)
{
	void *mdev = *(void **)client;

	MI_COMMON_Print("client [%d] disconnected, module:%s\n",
			*(u32 *)((u8 *)client + 4),
			*(const char **)((u8 *)mdev + 0xc));
	mi_divp_DeInit();
}

/*
 * Per-open hook. The argument is the open file: the mi_device pointer at +0x0
 * and the client tgid at +0x4. The module name is the mi_device name at +0xc.
 * The result of mi_divp_Init() is the return value.
 */
int mi_divp_process_init(void *client)
{
	void *mdev = *(void **)client;
	u32 tgid = *(u32 *)((u8 *)client + 0x4);
	const char *name = *(const char **)((u8 *)mdev + 0xc);

	MI_COMMON_Print("client [%d] connected, module:%s\n", tgid, name);
	return mi_divp_Init();
}

u32 MI_DEVICE_WrapperFunction(u8 idx)
{
	if (idx < 9)
		return *(u32 *)(((u8 *)((char *)&mi_divp_data + 0x0)) + 0x24 + (u32)idx * 4);

	return 0;
}

u32 MI_DEVICE_GetDebugLevel(void)
{
	return *(u32 *)(((u8 *)((char *)&mi_divp_data + 0x0)) + 0x48);
}

bool MI_DEVICE_IsDebugFileMatch(const char *path)
{
	char *slash;

	if (((char *)((char *)mi_divp_bss + 0x0))[0] == '\0')
		return false;

	/* Match on the base name only. */
	slash = strrchr(path, '/');
	if (slash != NULL)
		path = slash + 1;

	return strstr(((char *)((char *)mi_divp_bss + 0x0)), path) != NULL;
}

bool MI_DEVICE_IsDebugFuncMatch(const char *func_name)
{
	if (((char *)((char *)mi_divp_bss + 0x100))[0] == '\0')
		return false;

	return strstr(((char *)((char *)mi_divp_bss + 0x100)), func_name) != NULL;
}

/* payload[0] is the channel id, payload+4 the create attributes. Ctx words:
 * ctx[0] is the "common" string and ctx[1] is 1, set by the dispatcher. The
 * log is printed when the debug level is above 4, or when the debug filters
 * match. */
int MI_DIVP_IOCTL_CreateChn(void *ctx, void *payload)
{
	static const char file[] =
		"/home/zhiyong.fan/work/alkaid/I6/develop_i6_ipc_Macaron-ALPHA023-0531/sdk/interface/src/divp/divp_ioctl.c";
	static const char func[] = "MI_DIVP_IOCTL_CreateChn";
	static const char fmt[] =
		"\033[1;32m[MI INFO]:%s[%d]:  module name: %s, eFrom:%d\n\033[0m";
	u32 *args = payload;
	u32 chn = args[0];
	u32 level;

	mutex_lock((struct mutex *)((u8 *)((char *)&mi_divp_data + 0x0)));
	level = *(u32 *)(((u8 *)((char *)&mi_divp_data + 0x0)) + 0x48);
	*(void **)((u8 *)ctx + 0x8) = ((u8 *)((char *)&mi_divp_data + 0x0));
	if (level > 4 || MI_DEVICE_IsDebugFuncMatch(func) ||
	    MI_DEVICE_IsDebugFileMatch(file)) {
		/* The stock call passes ctx[1] and ctx[0] in the %s and %d slots
		 * of the format, in that order. The slot types do not match
		 * (ctx[1] is 1, ctx[0] is a string pointer). Kept as built. */
		MI_SYS_LOG_IMPL_PrintLog(fmt, func, 0x42, ((u32 *)ctx)[1],
					 *(void **)ctx);
	}
	return MI_IMPL_DIVP_CreateChn(chn, args + 1);
}

struct mi_device *MI_DEVICE_Instance(void)
{
	return (struct mi_device *)((u8 *)((char *)&mi_divp_data + 0x4c));
}

struct proc_dir_entry *MI_DEVICE_GetSelfDir(void)
{
	return *(struct proc_dir_entry **)(((u8 *)((char *)&mi_divp_data + 0x0)) + 0x54);
}

/* Callback; the binary returns constant 0 and ignores its arguments. */
int _MI_DIVP_CheckPassSkipMode(void)
{
	return 0;
}

/* Callback; the binary returns constant 0 and ignores its arguments. */
int _MI_DIVP_OnBindInputPort(void)
{
	return 0;
}

/* Callback; the binary returns constant 0 and ignores its arguments. */
int _MI_DIVP_OnUnBindInputPort(void)
{
	return 0;
}

/* Callback; the binary returns constant 0 and ignores its arguments. */
int _MI_DIVP_OnBindOutputPort(void)
{
	return 0;
}

/* Callback; the binary returns constant 0 and ignores its arguments. */
int _MI_DIVP_OnUnBindOutputPort(void)
{
	return 0;
}

int _MI_DIVP_OnDumpDevAttr(mi_divp_dump_fn print, void *arg2)
{
	print((void *)print, arg2, "\r\n-------------------------- Start dump DEV  --------------------------------\n");
	print((void *)print, arg2, "%10s%10s%10s\n", "BufState", "waitIsr", "ISRNum");
	print((void *)print, arg2, "%10d", *(u32 *)(((u8 *)((char *)mi_divp_bss + 0x210)) + 0x868));
	print((void *)print, arg2, "%10d", *(u8 *)(((u8 *)((char *)mi_divp_bss + 0x210)) + 0x888));
	print((void *)print, arg2, "%10d\n", *(u32 *)(((u8 *)((char *)mi_divp_bss + 0x210)) + 0x884));
	print((void *)print, arg2, "-------------------------- End dump DEV  -----------------------------------\n");

	return 0;
}

int _MI_DIVP_OnDumpChannelAttr(mi_divp_dump_fn print, void *arg2)
{
	u8 *chn;
	u8 *attr;
	int i;

	print((void *)print, arg2, "\r\n-------------------------- start dump CHN info --------------------------------\n");
	print((void *)print, arg2, "%7s%8s%9s%17s%12s%12s\n", "ChnId",
	      "Status", "AttrChg", "bSendFrameTwice", "FieldType0",
	      "FieldType1");

	for (i = 0; i < 7; i++) {
		chn = ((u8 *)((char *)mi_divp_bss + 0x210)) + i * 0x120;
		if (*(u32 *)(chn + 0x34) == 0)
			continue;
		print((void *)print, arg2, "%7d", i);
		print((void *)print, arg2, "%8d", *(u32 *)(chn + 0x34));
		print((void *)print, arg2, "%9d", *(u8 *)(chn + 0x30));
		print((void *)print, arg2, "%17d", *(u8 *)(chn + 0xfe));
		print((void *)print, arg2, "%12d", *(u32 *)(chn + 0xf4));
		print((void *)print, arg2, "%12d", *(u32 *)(chn + 0xf8));
	}

	print((void *)print, arg2, "\r\n%19s%6s%6s%7s%7s%7s%7s%10s%10s%9s%13s%11s\n",
	      "ChnID", "MaxW", "MaxH", "CropX", "CropY", "CropW", "CropH",
	      "bHMirror", "bVMirror", "eDiType", "eRotateType", "eTnrLevel");

	for (i = 0; i < 7; i++) {
		chn = ((u8 *)((char *)mi_divp_bss + 0x210)) + i * 0x120;
		if (*(u32 *)(chn + 0x34) == 0)
			continue;

		attr = chn + 0x38;
		print((void *)print, arg2, "%12s", "ChnAttr");
		print((void *)print, arg2, "%7d", i);
		print((void *)print, arg2, "%6d", *(u32 *)(attr + 0x00));
		print((void *)print, arg2, "%6d", *(u32 *)(attr + 0x04));
		print((void *)print, arg2, "%7d", *(u16 *)(attr + 0x14));
		print((void *)print, arg2, "%7d", *(u16 *)(attr + 0x16));
		print((void *)print, arg2, "%7d", *(u16 *)(attr + 0x18));
		print((void *)print, arg2, "%7d", *(u16 *)(attr + 0x1a));
		print((void *)print, arg2, "%10d", *(u8 *)(attr + 0x1c));
		print((void *)print, arg2, "%10d", *(u8 *)(attr + 0x1d));
		print((void *)print, arg2, "%9d", *(u32 *)(attr + 0x0c));
		print((void *)print, arg2, "%13d", *(u32 *)(attr + 0x10));
		print((void *)print, arg2, "%11d\n", *(u32 *)(attr + 0x08));

		attr = chn + 0x58;
		print((void *)print, arg2, "%12s", "ChnAttrPre");
		print((void *)print, arg2, "%7d", i);
		print((void *)print, arg2, "%6d", *(u32 *)(attr + 0x00));
		print((void *)print, arg2, "%6d", *(u32 *)(attr + 0x04));
		print((void *)print, arg2, "%7d", *(u16 *)(attr + 0x14));
		print((void *)print, arg2, "%7d", *(u16 *)(attr + 0x16));
		print((void *)print, arg2, "%7d", *(u16 *)(attr + 0x18));
		print((void *)print, arg2, "%7d", *(u16 *)(attr + 0x1a));
		print((void *)print, arg2, "%10d", *(u8 *)(attr + 0x1c));
		print((void *)print, arg2, "%10d", *(u8 *)(attr + 0x1d));
		print((void *)print, arg2, "%9d", *(u32 *)(attr + 0x0c));
		print((void *)print, arg2, "%13d", *(u32 *)(attr + 0x10));
		print((void *)print, arg2, "%11d\n", *(u32 *)(attr + 0x08));

		attr = chn + 0x78;
		print((void *)print, arg2, "%12s", "ChnAttrOrg");
		print((void *)print, arg2, "%7d", i);
		print((void *)print, arg2, "%6d", *(u32 *)(attr + 0x00));
		print((void *)print, arg2, "%6d", *(u32 *)(attr + 0x04));
		print((void *)print, arg2, "%7d", *(u16 *)(attr + 0x14));
		print((void *)print, arg2, "%7d", *(u16 *)(attr + 0x16));
		print((void *)print, arg2, "%7d", *(u16 *)(attr + 0x18));
		print((void *)print, arg2, "%7d", *(u16 *)(attr + 0x1a));
		print((void *)print, arg2, "%10d", *(u8 *)(attr + 0x1c));
		print((void *)print, arg2, "%10d", *(u8 *)(attr + 0x1d));
		print((void *)print, arg2, "%9d", *(u32 *)(attr + 0x0c));
		print((void *)print, arg2, "%13d", *(u32 *)(attr + 0x10));
		print((void *)print, arg2, "%11d\r\n", *(u32 *)(attr + 0x08));
	}

	print((void *)print, arg2, "-------------------------- end dump CHN info --------------------------------\n");
	return 0;
}

int _MI_DIVP_OnDumpInputPortAttr(mi_divp_dump_fn print, void *arg2)
{
	u8 *chn_rec;
	int chn;

	print((void *)print, arg2, "\r\n-------------------------- start dump INPUT PORT info --------------------------------\n");
	print((void *)print, arg2, "%7s%10s%8s%7s%8s%7s%8s%12s%8s\n",
	      "ChnId", "InputChg", "bIPChg", "Width", "Height", "Pixel",
	      "Stride", "GetBuffCnt", "2Pmode");

	for (chn = 0; chn < 7; chn++) {
		chn_rec = ((u8 *)((char *)mi_divp_bss + 0x210)) + chn * 0x120;
		if (*(u32 *)(chn_rec + 0x34) == 0)
			continue;

		print((void *)print, arg2, "%7d", chn);
		print((void *)print, arg2, "%10d", *(u8 *)(chn_rec + 0xfc));   /* InputChg */
		print((void *)print, arg2, "%8d", *(u8 *)(chn_rec + 0xf0));    /* bIPChg */
		print((void *)print, arg2, "%7d", *(u16 *)(chn_rec + 0xc8));   /* Width */
		print((void *)print, arg2, "%8d", *(u16 *)(chn_rec + 0xca));   /* Height */
		print((void *)print, arg2, "%7d", *(u32 *)(chn_rec + 0xcc));   /* Pixel */
		print((void *)print, arg2, "%8d", *(u32 *)(chn_rec + 0xd0));   /* Stride */
		print((void *)print, arg2, "%12llu", *(u64 *)(chn_rec + 0x120)); /* GetBuffCnt */
		print((void *)print, arg2, "%8d\n", *(u8 *)(chn_rec + 0x108)); /* 2Pmode */
	}

	print((void *)print, arg2, "-------------------------- end dump INPUT PORT info --------------------------------\n");

	return 0;
}

int _MI_DIVP_OnDumpOutPortAttr(mi_divp_dump_fn print, void *arg2)
{
	u8 *chn_rec;
	int chn;

	print((void *)print, arg2, "\r\n-------------------------- start dump OUTPUT PORT info --------------------------------\n");
	print((void *)print, arg2, "%7s%11s%10s%10s%11s%10s%8s%9s%15s\n",
	      "ChnId", "OutputChg", "CompMode", "PreWidth", "PreHeight",
	      "PrePixel", "Stride", "phyaddr", "FinishTaskCnt");

	for (chn = 0; chn < 7; chn++) {
		chn_rec = ((u8 *)((char *)mi_divp_bss + 0x210)) + chn * 0x120;
		if (*(u32 *)(chn_rec + 0x34) == 0)
			continue;

		print((void *)print, arg2, "%7d", chn);
		print((void *)print, arg2, "%11d", *(u8 *)(chn_rec + 0xfd));   /* OutputChg */
		print((void *)print, arg2, "%10d", *(u32 *)(chn_rec + 0xa4));  /* CompMode */
		print((void *)print, arg2, "%10d", *(u16 *)(chn_rec + 0xdc));  /* PreWidth */
		print((void *)print, arg2, "%11d", *(u16 *)(chn_rec + 0xde));  /* PreHeight */
		print((void *)print, arg2, "%8d", *(u32 *)(chn_rec + 0xe0));   /* PrePixel */
		print((void *)print, arg2, "%8d", *(u32 *)(chn_rec + 0xe4));   /* Stride */
		print((void *)print, arg2, "%11llx", *(u64 *)(chn_rec + 0xe8)); /* phyaddr */
		print((void *)print, arg2, "%8llu\n", *(u64 *)(chn_rec + 0x128)); /* FinishTaskCnt */
	}

	print((void *)print, arg2, "-------------------------- end dump OUTPUT PORT info --------------------------------\n");

	return 0;
}

/* Local (static) callback; the binary returns constant 0. */
static int _MI_DIVP_OnHelp(void)
{
	return 0;
}

int mi_divp_Alloc(u32 arg1, u32 arg2, u32 arg3, u32 arg4)
{
	/* arg1 is not read: the binary overwrites r0 with the constant 12. */
	return mi_sys_PrivateDevChnHeapAlloc(12, 0, 0, "divp-mhal", arg2, arg3, 0, arg4);
}

int mi_divp_Free(u32 arg1, u32 arg2, u32 arg3, u32 arg4)
{
	return mi_sys_PrivateDevChnHeapFree(12, 0, 0, arg4, arg1, arg2, arg3);
}

/*
 * Handler of the "checkframeid" proc command (argv: channel, ON or OFF). The
 * first two argument words are passed back to the print callback; arg3 is not
 * used. Returns 0, or 0x200 on any rejected input.
 *
 * Vendor bug, fixed: the channel id was not range checked.
 *
 * Asking for the state the flag already has is reported as an argv[2] error.
 */
int mi_divp_CheckFrameID(mi_divp_dump_fn print, void *arg2, u32 arg3, u32 argc,
			 char **argv)
{
	u8 chn;
	u8 *state;

	if (!print) {
		printk("[%s][%s][%d]Case %s BUG ON!!!\n", MI_DIVP_IMPL_C_FILE,
		       "mi_divp_CheckFrameID", 0x8a0,
		       "handle.OnPrintOut == NULL");
		BUG();
	}

	if (argc <= 2) {
		print((void *)print, arg2, "Unsupport command count: %d.\n",
		      argc);
		print((void *)print, arg2,
		      "DIVP CHECK FRAMEID CHANNEL ID; [ON, OFF];.\n");
		return 0x200;
	}

	chn = simple_strtoul(argv[1], NULL, 10);
	if (chn > 6) {
		print((void *)print, arg2, "channelID[%d] is out of range.\n",
		      chn);
		return 0x200;
	}
	state = ((u8 *)((char *)mi_divp_bss + 0x210)) + chn * 0x120;

	if (*(u32 *)(state + 0x34) != 2) {
		print((void *)print, arg2,
		      "channelID[%d] is not started status.\n", chn);
		return 0x200;
	}

	if (!strcmp(argv[2], "ON") && !state[0x130]) {
		state[0x130] = 1;
	} else if (!strcmp(argv[2], "OFF") && state[0x130] == 1) {
		state[0x130] = 0;
	} else {
		print((void *)print, arg2, "argv[2] is error[ON, OFF].\n");
		return 0x200;
	}

	print((void *)print, arg2, "ChanID %d bCheckFrameID %d \r\n", chn,
	      state[0x130]);
	return 0;
}

/*
 * Handler of the "stoponechannel" proc command (argv: channel, ON or OFF). The
 * first two argument words are passed back to the print callback; arg3 is not
 * used. Returns 0, or 0x200 on any rejected input.
 *
 * Vendor bug, fixed: the channel id was not range checked.
 */
int mi_divp_StopOneChnl(mi_divp_dump_fn print, void *arg2, u32 arg3, u32 argc,
			char **argv)
{
	u8 chn;
	u8 *state;

	if (!print) {
		printk("[%s][%s][%d]Case %s BUG ON!!!\n", MI_DIVP_IMPL_C_FILE,
		       "mi_divp_StopOneChnl", 0x8cf,
		       "handle.OnPrintOut == NULL");
		BUG();
	}

	if (argc <= 2) {
		print((void *)print, arg2, "Unsupport command count: %d.\n",
		      argc);
		print((void *)print, arg2,
		      "DIVP STOP ONE CHANNEL CHANNEL ID; [ON, OFF];\n");
		return 0x200;
	}

	chn = simple_strtoul(argv[1], NULL, 10);
	if (chn > 6) {
		print((void *)print, arg2, "channelID[%d] is out of range.\n",
		      chn);
		return 0x200;
	}
	state = ((u8 *)((char *)mi_divp_bss + 0x210)) + chn * 0x120;

	if (*(u32 *)(state + 0x34) != 2) {
		print((void *)print, arg2,
		      "channelID[%d] is error not Enable.\n", chn);
		return 0x200;
	}

	if (!strcmp(argv[2], "ON")) {
		state[0x131] = 1;
	} else if (!strcmp(argv[2], "OFF")) {
		state[0x131] = 0;
	} else {
		/* chn is passed although the format has no conversion. */
		print((void *)print, arg2, "argv[2] is error[ON, OFF].\n",
		      chn);
		return 0x200;
	}

	print((void *)print, arg2, "ChanID %d bStop %d \r\n", chn,
	      state[0x131]);
	return 0;
}

/*
 * Handler of the "processonechannel" proc command (argv: channel, ON or OFF).
 * The first two argument words are passed back to the print callback; arg3 is
 * not used. Returns 0, or 0x200 on any rejected input.
 *
 * Vendor bug, fixed: the channel id was not range checked. It is also stored
 * before argv[2] has been validated, which is kept.
 */
int mi_divp_ProcessOneChnl(mi_divp_dump_fn print, void *arg2, u32 arg3,
			   u32 argc, char **argv)
{
	u8 chn;

	if (!print) {
		printk("[%s][%s][%d]Case %s BUG ON!!!\n", MI_DIVP_IMPL_C_FILE,
		       "mi_divp_ProcessOneChnl", 0x8fc,
		       "handle.OnPrintOut == NULL");
		BUG();
	}

	if (argc <= 2) {
		print((void *)print, arg2, "Unsupport command count: %d.\n",
		      argc);
		print((void *)print, arg2,
		      "DIVP DISPOS ONE CHANNEL CHANNEL ID; [ON, OFF];\n");
		return 0x200;
	}

	chn = simple_strtoul(argv[1], NULL, 10);
	if (chn > 6) {
		print((void *)print, arg2, "channelID[%d] is out of range.\n",
		      chn);
		return 0x200;
	}

	if (*(u32 *)(((u8 *)((char *)mi_divp_bss + 0x210)) + chn * 0x120 + 0x34) != 2) {
		print((void *)print, arg2,
		      "channelID[%d] is error not Enable.\n", chn);
		return 0x200;
	}

	*(u32 *)(((u8 *)((char *)mi_divp_bss + 0x210)) + 0x96c) = chn;

	if (!strcmp(argv[2], "ON")) {
		((u8 *)((char *)mi_divp_bss + 0x210))[0x968] = 1;
	} else if (!strcmp(argv[2], "OFF")) {
		((u8 *)((char *)mi_divp_bss + 0x210))[0x968] = 0;
	} else {
		/* chn is passed although the format has no conversion. */
		print((void *)print, arg2, "argv[2] is error[ON, OFF].\n",
		      chn);
		return 0x200;
	}

	print((void *)print, arg2, "ChanID %d bEnable %d \r\n", chn,
	      ((u8 *)((char *)mi_divp_bss + 0x210))[0x968]);
	return 0;
}

/*
 * Interrupt handler. Its second argument is the device resource. With no
 * resource it returns IRQ_WAKE_THREAD (2), not IRQ_NONE. That cannot happen: it
 * is only requested with the resource. The normal path returns IRQ_HANDLED.
 */
irqreturn_t mi_divp_Isr(int arg1, void *pstDevRes)
{
	wait_queue_head_t *wq;

	if (!pstDevRes) {
		if (MI_DEVICE_GetDebugLevel() != 0 ||
		    MI_DEVICE_IsDebugFuncMatch("mi_divp_Isr") ||
		    MI_DEVICE_IsDebugFileMatch(MI_DIVP_SRC))
			MI_SYS_LOG_IMPL_PrintLog("\033[1;31m[MI ERR ]: %s[%d]: NULL == pstDevRes \n\033[0m",
						 "mi_divp_Isr", 0x336);
		return IRQ_WAKE_THREAD;
	}

	MHAL_DIVP_CleanFrameDoneIsr();
	*(u32 *)((u8 *)pstDevRes + 0x860) = 2;
	*(int *)((u8 *)pstDevRes + 0x87c) += 1;

	wq = (wait_queue_head_t *)((u8 *)((char *)&mi_divp_data + 0x74));
	if (waitqueue_active(wq))
		wake_up_all(wq);
	mi_sys_NotifyWakeupISREvent(*(u32 *)((u8 *)pstDevRes + 0x4),
				    *(u8 *)((u8 *)pstDevRes + 0x7f0));

	if (MI_DEVICE_GetDebugLevel() > 4 ||
	    MI_DEVICE_IsDebugFuncMatch("mi_divp_Isr") ||
	    MI_DEVICE_IsDebugFileMatch(MI_DIVP_SRC))
		MI_SYS_LOG_IMPL_PrintLog("\033[1;32m[MI INFO]:%s[%d]: ISR came\n\033[0m",
					 "mi_divp_Isr", 0x33f);
	return IRQ_HANDLED;
}

/*
 * Output task dequeue callback. The first and third arguments are not used.
 * The channel id at +0x0 of the task is not range checked. A failed fence
 * notify is only logged.
 */
int _MI_DIVP_DequeueOutputTask(u32 arg1, void *pstOutputTask, u32 arg3)
{
	u32 chn = *(u32 *)pstOutputTask;
	atomic_t *count;

	if (mi_rgn_NotifyFenceDone(*(u64 *)(((u8 *)((char *)mi_divp_bss + 0x210)) + chn * 0x120 + 0x110))) {
		if (MI_DEVICE_GetDebugLevel() != 0 ||
		    MI_DEVICE_IsDebugFuncMatch("_MI_DIVP_DequeueOutputTask") ||
		    MI_DEVICE_IsDebugFileMatch(MI_DIVP_IMPL_C_FILE))
			MI_SYS_LOG_IMPL_PrintLog("\033[1;31m[MI ERR ]: %s[%d]:  mi_rgn_NotifyFenceDone failed. u64Fence = %llu.\n\033[0m",
						 "_MI_DIVP_DequeueOutputTask", 1986,
						 *(u64 *)(((u8 *)((char *)mi_divp_bss + 0x210)) + chn * 0x120 + 0x110));
	}

	count = (atomic_t *)(((u8 *)((char *)mi_divp_bss + 0x210)) + chn * 0x120 + 0x10c);
	if (atomic_read(count) <= 0) {
		if (MI_DEVICE_GetDebugLevel() > 1 ||
		    MI_DEVICE_IsDebugFuncMatch("_MI_DIVP_DequeueOutputTask") ||
		    MI_DEVICE_IsDebugFileMatch(MI_DIVP_IMPL_C_FILE))
			MI_SYS_LOG_IMPL_PrintLog("\033[1;33m[MI WRN ]: %s[%d]: %s drop task\n\033[0m",
						 "_MI_DIVP_DequeueOutputTask", 1992,
						 "_MI_DIVP_DequeueOutputTask");
		return 3;
	}

	atomic_dec(count);
	return 1;
}

/*
 * Barrier input callback; arg1 is not used. It increments the channel's
 * counter and returns 0. The log message says a task is added to
 * divp_working_common_task_list, but the binary adds nothing to a list and does
 * not write the fence value it prints.
 */
int _MI_DIVP_BarrierInputTask(void *arg1, u32 chn)
{
	u16 *pu16Fence = (u16 *)(((u8 *)((char *)mi_divp_bss + 0x210)) + 0x960);

	atomic_inc((atomic_t *)(((u8 *)((char *)mi_divp_bss + 0x210)) + chn * 0x120 + 0x10c));

	if (MI_DEVICE_GetDebugLevel() > 4 ||
	    MI_DEVICE_IsDebugFuncMatch("_MI_DIVP_BarrierInputTask") ||
	    MI_DEVICE_IsDebugFileMatch(MI_DIVP_IMPL_C_FILE))
		MI_SYS_LOG_IMPL_PrintLog("\033[1;32m[MI INFO]:%s[%d]:  add task to divp_working_common_task_list! *pu16Fence = %u. pu16Fence = %p.\n\033[0m",
					 "_MI_DIVP_BarrierInputTask", 0x762,
					 *pu16Fence, pu16Fence);

	return 0;
}

/*
 * Input task pre-process callback. The first argument is not used. The task
 * holds the channel id at +0x0 and the input buffer info pointer at +0xc.
 * pstBufConfig is filled in: +0x10 eBufType, +0x18 u64TargetPts, +0x20 width,
 * +0x22 height, +0x24 eFrameScanMode, +0x28 eFormat.
 *
 * The semaphore is picked by the first word of pstBufConfig, not by the task's
 * channel id. When 2 is returned it is left held.
 */
int _MI_DIVP_OnPreProcessInputTask(u32 arg1, void *pstInputTask, void *pstBufConfig)
{
	u8 *task = pstInputTask;
	u8 *config = pstBufConfig;
	u8 *buf;
	u8 *entry;
	u32 chn;

	if (!config) {
		printk("[%s][%s][%d]Case %s BUG ON!!!\n", MI_DIVP_IMPL_C_FILE,
		       "_MI_DIVP_OnPreProcessInputTask", 1660,
		       "!pstBufConfig");
		BUG();
	}

	if (!task) {
		printk("[%s][%s][%d]Case %s BUG ON!!!\n", MI_DIVP_IMPL_C_FILE,
		       "_MI_DIVP_OnPreProcessInputTask", 1661,
		       "!pstInputTask");
		BUG();
	}

	chn = *(u32 *)task;
	if (chn >= 7) {
		if (MI_DEVICE_GetDebugLevel() != 0 ||
		    MI_DEVICE_IsDebugFuncMatch("_MI_DIVP_OnPreProcessInputTask") ||
		    MI_DEVICE_IsDebugFileMatch(MI_DIVP_IMPL_C_FILE))
			MI_SYS_LOG_IMPL_PrintLog("\033[1;31m[MI ERR ]: %s[%d]: DivpChn is invalid! DivpChn = %u.\n\033[0m",
							 "_MI_DIVP_OnPreProcessInputTask", 1662,
							 *(u32 *)task);
		return 0xa00c2002;
	}

	down((struct semaphore *)(((u8 *)((char *)mi_divp_bss + 0x210)) + 0x894 + *(u32 *)config * 0x1c));

	entry = ((u8 *)((char *)mi_divp_bss + 0x210)) + chn * 0x120;
	if (*(u32 *)(entry + 0x34) == 2) {
		*(u32 *)(entry + 0x118) = 0;
		*(u8 *)(config + 0x4) = 1;
	} else {
		*(u32 *)(entry + 0x118) = 1;
		*(u8 *)(config + 0x4) = 0;
	}

	buf = *(u8 **)(task + 0xc);
	if (!buf) {
		printk("[%s][%s][%d]Case %s BUG ON!!!\n", MI_DIVP_IMPL_C_FILE,
		       "_MI_DIVP_OnPreProcessInputTask", 1686,
		       "!pstInputPortBufInfo");
		BUG();
	}

	*(u8 *)(config + 0x8) = 0;
	*(u32 *)(config + 0x10) = 1;
	*(u64 *)(config + 0x18) = *(u64 *)buf;
	*(u32 *)(config + 0x28) = *(u32 *)(entry + 0xa0);
	*(u32 *)(config + 0x24) = 0;
	*(u16 *)(config + 0x20) = *(u32 *)(entry + 0x98);
	*(u16 *)(config + 0x22) = *(u32 *)(entry + 0x9c);

	if (MI_DEVICE_GetDebugLevel() > 4 ||
	    MI_DEVICE_IsDebugFuncMatch("_MI_DIVP_OnPreProcessInputTask") ||
	    MI_DEVICE_IsDebugFileMatch(MI_DIVP_IMPL_C_FILE))
		MI_SYS_LOG_IMPL_PrintLog("\033[1;32m[MI INFO]:%s[%d]: u32PortId[%u] eBufType[%u] eFormat[%u] eFrameScanMode[%u] u16Width[%u] u16Height[%u] u64TargetPts[0x%llx]\n\033[0m",
						 "_MI_DIVP_OnPreProcessInputTask", 1699,
						 0,
						 *(u32 *)(config + 0x10),
						 *(u32 *)(config + 0x28),
						 *(u32 *)(config + 0x24),
						 *(u16 *)(config + 0x20),
						 *(u16 *)(config + 0x22),
						 *(u64 *)(config + 0x18));

	if (*(u32 *)(entry + 0x48) != 0 && *(u32 *)(buf + 0x10) == 1) {
		*(u16 *)(buf + 0x38) = (*(u16 *)(buf + 0x38) + 31) & ~31;
		*(u16 *)(buf + 0x3a) = (*(u16 *)(buf + 0x3a) + 31) & ~31;
	}

	*(u64 *)(entry + 0x120) += 1;

	if (*(u8 *)(entry + 0x130) == 1)
		MI_SYS_LOG_IMPL_PrintLog("\033[1;31m[MI DIVP PROCFS]:ChnID %d, PTS = %lld\n\033[0m",
					 chn, *(u64 *)buf);

	if (*(u8 *)(entry + 0x131) == 1 ||
	    (*(u8 *)(((u8 *)((char *)mi_divp_bss + 0x210)) + 0x968) == 1 &&
	     *(u32 *)(((u8 *)((char *)mi_divp_bss + 0x210)) + 0x96c) != chn))
		return 2;

	up((struct semaphore *)(((u8 *)((char *)mi_divp_bss + 0x210)) + 0x894 + *(u32 *)config * 0x1c));
	return 0;
}

/*
 * The stock module has no symbol for this function (.text+0x1218). The name is
 * the function name string it passes to the log.
 *
 * attr is the channel attribute block: max width at +0x0, max height at +0x4,
 * rotate type at +0x10, crop width and height (u16) at +0x18 and +0x1a.
 * Only rotate type 4 is rejected; larger values pass this check.
 */
int _mi_divp_CheckAttrValue(u32 *attr)
{
	u16 crop_w = *(u16 *)((u8 *)attr + 0x18);
	u16 crop_h = *(u16 *)((u8 *)attr + 0x1a);

	if (attr[4] != 4 && attr[1] >= crop_h && attr[0] >= crop_w &&
	    attr[1] <= 4096 && attr[0] <= 4096)
		return 0;

	if (MI_DEVICE_GetDebugLevel() != 0 ||
	    MI_DEVICE_IsDebugFuncMatch("_mi_divp_CheckAttrValue") ||
	    MI_DEVICE_IsDebugFileMatch(MI_DIVP_IMPL_C_FILE))
		MI_SYS_LOG_IMPL_PrintLog("\033[1;31m[MI ERR ]: %s[%d]:  Can't change channel static attribute. max(W,H) = (%u,%u) \n eRotateType = %u, crop window (W,H) = (%u, %u) \n\033[0m",
					 "_mi_divp_CheckAttrValue", 0x660,
					 attr[0], attr[1], attr[4], crop_w,
					 crop_h);
	return 0xa00c2003;
}

/*
 * Port-bind capability callback. The first three arguments are not used by the
 * binary. The caps object gets 1 at +0xc.
 */
int _MI_DIVP_OnGetInputPortBindCapability(u32 arg1, u32 arg2, u32 arg3, void *pstPortBindCaps)
{
	if (pstPortBindCaps == NULL) {
		printk("[%s][%s][%d]Case %s BUG ON!!!\n", MI_DIVP_IMPL_C_FILE,
		       "_MI_DIVP_OnGetInputPortBindCapability", 2009,
		       "pstPortBindCaps == NULL");
		BUG();
	}

	*(u32 *)((char *)pstPortBindCaps + 0xc) = 1;
	return 0;
}

/*
 * Port-bind capability callback, output side. The first three arguments are not
 * used by the binary. The caps object gets 1 at +0xc.
 */
int _MI_DIVP_OnGetOutputPortBindCapability(u32 arg1, u32 arg2, u32 arg3, void *pstPortBindCaps)
{
	if (pstPortBindCaps == NULL) {
		printk("[%s][%s][%d]Case %s BUG ON!!!\n", MI_DIVP_IMPL_C_FILE,
		       "_MI_DIVP_OnGetOutputPortBindCapability", 2017,
		       "pstPortBindCaps == NULL");
		BUG();
	}

	*(u32 *)((char *)pstPortBindCaps + 0xc) = 1;
	return 0;
}

/*
 * mi_sys "dequeue input task" callback (stored at .bss+0x210+0x81c by
 * _MI_DIVP_CreateDevice). The first word of the input task is the DIVP channel
 * id. Returns 1 when the channel id is valid (< 7), otherwise logs and returns
 * 0xa00c2002 (the module's invalid-channel error code).
 *
 * arg1 is not used. The binary reserves a stack slot with push {r0, r1, ...},
 * so the stale r0 sits where a fifth log argument would go; the format string
 * consumes only three, so it is not passed here.
 */
int _MI_DIVP_DequeueInputTask(u32 arg1, void *pstInputTask)
{
	if (!pstInputTask) {
		printk("[%s][%s][%d]Case %s BUG ON!!!\n", MI_DIVP_IMPL_C_FILE,
		       "_MI_DIVP_DequeueInputTask", 0x78a, "!pstInputTask");
		BUG();
	}

	if (*(u32 *)pstInputTask < 7)
		return 1;

	if (MI_DEVICE_GetDebugLevel() != 0 ||
	    MI_DEVICE_IsDebugFuncMatch("_MI_DIVP_DequeueInputTask") ||
	    MI_DEVICE_IsDebugFileMatch(MI_DIVP_IMPL_C_FILE))
		MI_SYS_LOG_IMPL_PrintLog("\033[1;31m[MI ERR ]: %s[%d]: DivpChn is invalid! DivpChn = %u.\n\033[0m",
					 "_MI_DIVP_DequeueInputTask", 0x78b,
					 *(u32 *)pstInputTask);
	return 0xa00c2002;
}

/*
 * One-time device setup, called by mi_divp_Init(). The stock module has no
 * symbol for this function (.text+0x136c). The name is the function name string
 * it passes to the log.
 *
 * Always returns 0: failures of MHAL_DIVP_Init() and request_irq() are only
 * logged and setup carries on.
 *
 * Vendor bug, fixed: setup also carried on without a mi_sys device, and
 * registering the proc commands for it ended in BUG().
 */
int _MI_DIVP_CreateDevice(void)
{
	u32 caps = 0;
	u32 irq = 0;
	u32 dev_info[0x1ac / 4];
	void *proc_ops[5];
	static struct lock_class_key input_wait_key;
	int ret;
	int i;

	if (((u8 *)((char *)mi_divp_bss + 0x210))[0x8]) {
		if (MI_DEVICE_GetDebugLevel() > 1 ||
		    MI_DEVICE_IsDebugFuncMatch("_MI_DIVP_CreateDevice") ||
		    MI_DEVICE_IsDebugFileMatch(MI_DIVP_IMPL_C_FILE))
			MI_SYS_LOG_IMPL_PrintLog("\033[1;33m[MI WRN ]: %s[%d]: Already Initialized\n\033[0m",
						 "_MI_DIVP_CreateDevice", 0x93e);
		return 0;
	}

	memset(((u8 *)((char *)mi_divp_bss + 0x210)) + 0x8, 0, 0x960);
	((u8 *)((char *)mi_divp_bss + 0x210))[0x9] = 0;
	((u8 *)((char *)mi_divp_bss + 0x210))[0x8] = 1;
	/*
	 * init_waitqueue_head(&pstDevRes->inputWaitqueue), spelled out to keep
	 * the stock name string without inventing the struct.
	 */
	__init_waitqueue_head((wait_queue_head_t *)(((u8 *)((char *)mi_divp_bss + 0x210)) + 0x86c),
			      "&pstDevRes->inputWaitqueue", &input_wait_key);

	if (MHAL_DIVP_GetChipCapbility(0, &caps) == 0 && (caps & 1)) {
		if (MHAL_DIVP_Init(0)) {
			/* The message is about deinit: a vendor mistake. */
			if (MI_DEVICE_GetDebugLevel() != 0 ||
			    MI_DEVICE_IsDebugFuncMatch("_MI_DIVP_CreateDevice") ||
			    MI_DEVICE_IsDebugFileMatch(MI_DIVP_IMPL_C_FILE))
				MI_SYS_LOG_IMPL_PrintLog("\033[1;31m[MI ERR ]: %s[%d]: deinit channel %u fail! \n\033[0m",
							 "_MI_DIVP_CreateDevice",
							 0x955, 0);
		} else {
			*(u32 *)(((u8 *)((char *)mi_divp_bss + 0x210)) + 0x88c) += 1;
		}
	} else {
		if (MI_DEVICE_GetDebugLevel() != 0 ||
		    MI_DEVICE_IsDebugFuncMatch("_MI_DIVP_CreateDevice") ||
		    MI_DEVICE_IsDebugFileMatch(MI_DIVP_IMPL_C_FILE))
			MI_SYS_LOG_IMPL_PrintLog("\033[1;31m[MI ERR ]: %s[%d]: u32DivpCaps = 0x%x, u32Index = %u. \n\033[0m",
						 "_MI_DIVP_CreateDevice", 0x95e,
						 caps, 0);
	}

	/* Seven channels of 0x120 bytes from +0x18, one semaphore each. */
	for (i = 0; i < 7; i++) {
		u8 *chn = ((u8 *)((char *)mi_divp_bss + 0x210)) + 0x18 + i * 0x120;

		memset(chn, 0, 0x120);
		*(u32 *)(chn + 0x10) = 0xff;
		*(u32 *)(chn + 0x4c) = 3;
		*(u32 *)(chn + 0x48) = 4;
		chn[0x5c] = 0;
		chn[0x5d] = 0;
		*(u32 *)(chn + 0x50) = 0;
		sema_init((struct semaphore *)(((u8 *)((char *)mi_divp_bss + 0x210)) + 0x894 + i * 0x1c),
			  1);
	}

	/* The 100-byte mi_sys callback table is at +0x7fc. */
	*(void **)(((u8 *)((char *)mi_divp_bss + 0x210)) + 0x860) = ((u8 *)((char *)mi_divp_bss + 0x210)) + 0x8;
	((u8 *)((char *)mi_divp_bss + 0x210))[0x7f8] = 0;
	*(void **)(((u8 *)((char *)mi_divp_bss + 0x210)) + 0x7fc) = _MI_DIVP_OnPreProcessInputTask;
	*(u32 *)(((u8 *)((char *)mi_divp_bss + 0x210)) + 0x84c) = 0;
	*(u32 *)(((u8 *)((char *)mi_divp_bss + 0x210)) + 0x854) = 1;
	*(void **)(((u8 *)((char *)mi_divp_bss + 0x210)) + 0x804) = _MI_DIVP_EnqueueInputTask;
	*(void **)(((u8 *)((char *)mi_divp_bss + 0x210)) + 0x808) = _MI_DIVP_BarrierInputTask;
	*(void **)(((u8 *)((char *)mi_divp_bss + 0x210)) + 0x818) = _MI_DIVP_CheckInputTaskStatus;
	*(void **)(((u8 *)((char *)mi_divp_bss + 0x210)) + 0x81c) = _MI_DIVP_DequeueInputTask;
	*(void **)(((u8 *)((char *)mi_divp_bss + 0x210)) + 0x820) = _MI_DIVP_CheckOutputTaskStatus;
	*(void **)(((u8 *)((char *)mi_divp_bss + 0x210)) + 0x824) = _MI_DIVP_DequeueOutputTask;
	*(void **)(((u8 *)((char *)mi_divp_bss + 0x210)) + 0x830) = _MI_DIVP_CheckPassSkipMode;
	*(void **)(((u8 *)((char *)mi_divp_bss + 0x210)) + 0x834) = _MI_DIVP_OnGetInputPortBindCapability;
	*(void **)(((u8 *)((char *)mi_divp_bss + 0x210)) + 0x838) = _MI_DIVP_OnGetOutputPortBindCapability;
	*(void **)(((u8 *)((char *)mi_divp_bss + 0x210)) + 0x83c) = _MI_DIVP_OnBindInputPort;
	*(void **)(((u8 *)((char *)mi_divp_bss + 0x210)) + 0x840) = _MI_DIVP_OnUnBindInputPort;
	*(void **)(((u8 *)((char *)mi_divp_bss + 0x210)) + 0x844) = _MI_DIVP_OnBindOutputPort;
	*(void **)(((u8 *)((char *)mi_divp_bss + 0x210)) + 0x848) = _MI_DIVP_OnUnBindOutputPort;

	memset(dev_info, 0, sizeof(dev_info));
	dev_info[0] = 12;
	dev_info[1] = 0;
	dev_info[2] = 1;
	dev_info[3] = 1;
	dev_info[4] = 6;
	dev_info[5] = 1;
	dev_info[6] = *(u32 *)(((u8 *)((char *)mi_divp_bss + 0x210)) + 0x970);
	memcpy(&dev_info[7], ((u8 *)((char *)mi_divp_bss + 0x210)) + 0x7fc, 100);

	memset(proc_ops, 0, sizeof(proc_ops));
	proc_ops[0] = _MI_DIVP_OnDumpDevAttr;
	proc_ops[1] = _MI_DIVP_OnDumpChannelAttr;
	proc_ops[2] = _MI_DIVP_OnDumpInputPortAttr;
	proc_ops[3] = _MI_DIVP_OnDumpOutPortAttr;
	proc_ops[4] = _MI_DIVP_OnHelp;

	*(void **)(((u8 *)((char *)mi_divp_bss + 0x210)) + 0xc) =
		mi_sys_RegisterDev(dev_info, ((u8 *)((char *)mi_divp_bss + 0x210)) + 0x8, proc_ops,
				   MI_COMMON_RealGetSelfDir(MI_DEVICE_GetSelfDir()));
	if (*(void **)(((u8 *)((char *)mi_divp_bss + 0x210)) + 0xc) == NULL) {
		if (MI_DEVICE_GetDebugLevel() != 0 ||
		    MI_DEVICE_IsDebugFuncMatch("_MI_DIVP_CreateDevice") ||
		    MI_DEVICE_IsDebugFileMatch(MI_DIVP_IMPL_C_FILE))
			MI_SYS_LOG_IMPL_PrintLog("\033[1;31m[MI ERR ]: %s[%d]: Failed to register dev[%d].\033[0m",
						 "_MI_DIVP_CreateDevice", 0x9a7,
						 0);
	}

	if (!*(void **)(((u8 *)((char *)mi_divp_bss + 0x210)) + 0xc)) {
		if (*(u32 *)(((u8 *)((char *)mi_divp_bss + 0x210)) + 0x88c))
			MHAL_DIVP_DeInit(0);
		*(u32 *)(((u8 *)((char *)mi_divp_bss + 0x210)) + 0x88c) = 0;
		((u8 *)((char *)mi_divp_bss + 0x210))[0x8] = 0;
		return 0;
	}
	mi_sys_RegistCommand("checkframeid", 2, mi_divp_CheckFrameID,
			     *(void **)(((u8 *)((char *)mi_divp_bss + 0x210)) + 0xc));
	mi_sys_RegistCommand("processonechannel", 2, mi_divp_ProcessOneChnl,
			     *(void **)(((u8 *)((char *)mi_divp_bss + 0x210)) + 0xc));
	mi_sys_RegistCommand("stoponechannel", 2, mi_divp_StopOneChnl,
			     *(void **)(((u8 *)((char *)mi_divp_bss + 0x210)) + 0xc));

	*(u32 *)(((u8 *)((char *)mi_divp_bss + 0x210)) + 0x10) = 6;
	*(u16 *)(((u8 *)((char *)mi_divp_bss + 0x210)) + 0x960) = 0;

	MHAL_DIVP_GetIrqNum(&irq);
	if (MI_DEVICE_GetDebugLevel() > 4 ||
	    MI_DEVICE_IsDebugFuncMatch("_MI_DIVP_CreateDevice") ||
	    MI_DEVICE_IsDebugFileMatch(MI_DIVP_IMPL_C_FILE))
		MI_SYS_LOG_IMPL_PrintLog("\033[1;32m[MI INFO]:%s[%d]: u32IrqId = %d.\n\033[0m",
					 "_MI_DIVP_CreateDevice", 0x9b3, irq);

	ret = request_irq(irq, mi_divp_Isr, IRQF_ONESHOT, "mi_divp_isr",
			  ((u8 *)((char *)mi_divp_bss + 0x210)) + 0x8);
	if (ret) {
		if (MI_DEVICE_GetDebugLevel() != 0 ||
		    MI_DEVICE_IsDebugFuncMatch("_MI_DIVP_CreateDevice") ||
		    MI_DEVICE_IsDebugFileMatch(MI_DIVP_IMPL_C_FILE))
			MI_SYS_LOG_IMPL_PrintLog("\033[1;31m[MI ERR ]: %s[%d]: request_irq failed. u32IrqId = %u, s32IrqRet = %d.\n\n \033[0m",
						 "_MI_DIVP_CreateDevice", 0x9b7,
						 irq, ret);
	}

	MHAL_DIVP_EnableFrameDoneIsr(1);
	if (MI_DEVICE_GetDebugLevel() > 3 ||
	    MI_DEVICE_IsDebugFuncMatch("_MI_DIVP_CreateDevice") ||
	    MI_DEVICE_IsDebugFileMatch(MI_DIVP_IMPL_C_FILE))
		MI_SYS_LOG_IMPL_PrintLog("\033[1;36m<<<%s[%d] \n\033[0m",
					 "_MI_DIVP_CreateDevice", 0x9bd);
	return 0;
}

/*
 * Task status callback. The first argument is not used. The task holds the
 * channel id at +0x0 and a u32 at +0x8 that is compared with state +0x884.
 */
int _MI_DIVP_CheckOutputTaskStatus(u32 arg1, void *pstOutputTask, u32 arg3)
{
	u8 *task = pstOutputTask;
	u32 chn;

	if (!task) {
		printk("[%s][%s][%d]Case %s BUG ON!!!\n", MI_DIVP_IMPL_C_FILE,
		       "_MI_DIVP_CheckOutputTaskStatus", 1945,
		       "!pstOutputTask");
		BUG();
	}

	chn = *(u32 *)task;
	if (chn >= 7) {
		if (MI_DEVICE_GetDebugLevel() != 0 ||
		    MI_DEVICE_IsDebugFuncMatch("_MI_DIVP_CheckOutputTaskStatus") ||
		    MI_DEVICE_IsDebugFileMatch(MI_DIVP_IMPL_C_FILE))
			MI_SYS_LOG_IMPL_PrintLog("\033[1;31m[MI ERR ]: %s[%d]: DivpChn is invalid! DivpChn = %u.\n\033[0m",
						 "_MI_DIVP_CheckOutputTaskStatus", 1946,
						 chn);
		return 0xa00c2002;
	}

	if (*(u32 *)(task + 0x8) != *(u32 *)(((u8 *)((char *)mi_divp_bss + 0x210)) + 0x884)) {
		*(u32 *)(((u8 *)((char *)mi_divp_bss + 0x210)) + 0x868) = 3;
		*(u64 *)(((u8 *)((char *)mi_divp_bss + 0x210)) + chn * 0x120 + 0x128) += 1;
		return 1;
	}

	if (arg3 > 1000) {
		if (MI_DEVICE_GetDebugLevel() > 1 ||
		    MI_DEVICE_IsDebugFuncMatch("_MI_DIVP_CheckOutputTaskStatus") ||
		    MI_DEVICE_IsDebugFileMatch(MI_DIVP_IMPL_C_FILE))
			MI_SYS_LOG_IMPL_PrintLog("\033[1;33m[MI WRN ]: %s[%d]: force check %u\n\033[0m",
						 "_MI_DIVP_CheckOutputTaskStatus", 1968,
						 chn);
		return 3;
	}

	return 0;
}

/*
 * Task status callback. The first argument is not used. The task holds the
 * channel id at +0x0 and a u32 at +0x8 that is compared with state +0x884.
 */
int _MI_DIVP_CheckInputTaskStatus(u32 arg1, void *pstInputTask, u32 arg3)
{
	u8 *task = pstInputTask;
	u32 chn;

	if (!task) {
		printk("[%s][%s][%d]Case %s BUG ON!!!\n", MI_DIVP_IMPL_C_FILE,
		       "_MI_DIVP_CheckInputTaskStatus", 1899,
		       "!pstInputTask");
		BUG();
	}

	chn = *(u32 *)task;
	if (chn >= 7) {
		if (MI_DEVICE_GetDebugLevel() != 0 ||
		    MI_DEVICE_IsDebugFuncMatch("_MI_DIVP_CheckInputTaskStatus") ||
		    MI_DEVICE_IsDebugFileMatch(MI_DIVP_IMPL_C_FILE))
			MI_SYS_LOG_IMPL_PrintLog("\033[1;31m[MI ERR ]: %s[%d]: DivpChn is invalid! DivpChn = %u.\n\033[0m",
						 "_MI_DIVP_CheckInputTaskStatus", 1900,
						 chn);
		return 0xa00c2002;
	}

	if (*(u32 *)(task + 0x8) != *(u32 *)(((u8 *)((char *)mi_divp_bss + 0x210)) + 0x884)) {
		*(u32 *)(((u8 *)((char *)mi_divp_bss + 0x210)) + 0x868) = 3;
		return 1;
	}

	if (arg3 > 1000) {
		if (MI_DEVICE_GetDebugLevel() > 1 ||
		    MI_DEVICE_IsDebugFuncMatch("_MI_DIVP_CheckInputTaskStatus") ||
		    MI_DEVICE_IsDebugFileMatch(MI_DIVP_IMPL_C_FILE))
			MI_SYS_LOG_IMPL_PrintLog("\033[1;33m[MI WRN ]: %s[%d]: force check %u\n\033[0m",
						 "_MI_DIVP_CheckInputTaskStatus", 1918,
						 chn);
		return 3;
	}

	return 0;
}

/*
 * Log the input and output frame info; either pointer may be NULL, not both.
 * Layout used: three u64 buffer addresses at +0x0, then u16 width at +0x1c,
 * u16 height at +0x1e and three u16 strides at +0x20.
 */
int mi_divp_dump_FrameInfo(void *pstInputInfo, void *pstOutputInfo)
{
	u8 *in = pstInputInfo;
	u8 *out = pstOutputInfo;

	BUG_ON(!in && !out);

	if (in) {
		if (MI_DEVICE_GetDebugLevel() > 4 ||
		    MI_DEVICE_IsDebugFuncMatch("mi_divp_dump_FrameInfo") ||
		    MI_DEVICE_IsDebugFileMatch(MI_DIVP_IMPL_C_FILE))
			MI_SYS_LOG_IMPL_PrintLog("\033[1;32m[MI INFO]:%s[%d]: DivpInputInfo: u64BufAddr[0](0x%llx) u64BufAddr[1](0x%llx)                 u64BufAddr[2](0x%llx) u16InputWidth(%d) u16InputHeight(%d)                 u16Stride[0](%d) u16Stride[1](%d) u16Stride[2](%d)\n\033[0m",
						 "mi_divp_dump_FrameInfo", 655,
						 *(u64 *)(in + 0x0), *(u64 *)(in + 0x8),
						 *(u64 *)(in + 0x10), *(u16 *)(in + 0x1c),
						 *(u16 *)(in + 0x1e), *(u16 *)(in + 0x20),
						 *(u16 *)(in + 0x22), *(u16 *)(in + 0x24));
	}

	if (out) {
		if (MI_DEVICE_GetDebugLevel() > 4 ||
		    MI_DEVICE_IsDebugFuncMatch("mi_divp_dump_FrameInfo") ||
		    MI_DEVICE_IsDebugFileMatch(MI_DIVP_IMPL_C_FILE))
			MI_SYS_LOG_IMPL_PrintLog("\033[1;32m[MI INFO]:%s[%d]: DivpOutputInfo: u64BufAddr[0](0x%llx) u64BufAddr[1](0x%llx)                 u64BufAddr[2](0x%llx) u16OutputWidth(%d) u16OutputHeight(%d)                 u16Stride[0](%d) u16Stride[1](%d) u16Stride[2](%d)\n\033[0m",
						 "mi_divp_dump_FrameInfo", 666,
						 *(u64 *)(out + 0x0), *(u64 *)(out + 0x8),
						 *(u64 *)(out + 0x10), *(u16 *)(out + 0x1c),
						 *(u16 *)(out + 0x1e), *(u16 *)(out + 0x20),
						 *(u16 *)(out + 0x22), *(u16 *)(out + 0x24));
	}

	return 0;
}

/*
 * The stock binary inlines _mi_divp_GetInputInfo (with
 * _mi_divp_GetInputInfoFromFrameData, _mi_divp_CheckIPModeChange,
 * _MI_DIVP_ProcessTaskSideBandMsg, _mi_divp_SwCrop, _mi_divp_GetDiSettings and
 * _mi_divp_CheckInputWidthAlignment), _mi_divp_GetOutputInfo,
 * _mi_divp_SetChnAttr and _mi_divp_SetInput2Pmode into this function; each
 * part is marked below and logs under its own function name.
 *
 * pstInputTask: channel id +0x0, a u32 written at +0x8, input buffer +0xc.
 * arg3 (output task): channel id +0x0, a u32 written at +0x8, a u8 at +0xc
 * that must be 0, output buffer +0x10. A buffer has u64Pts +0x0, a u64
 * sideband message +0x8, eBufType +0x10 (1 = frame, 0 = raw), pixel format
 * +0x24, compress mode +0x28 and, for frames: tile mode +0x20, a scan field
 * +0x2c, field type +0x30, u16 width/height +0x38/+0x3a, three u64 addresses
 * +0x48 and three u32 strides +0x60.
 *
 * in_info (0x90 bytes, passed to MHAL): u64BufAddr[3] +0x0, u32BufSize +0x18,
 * u16InputWidth/Height +0x1c/+0x1e, u16Stride[3] +0x20, u64Pts +0x28,
 * ePxlFmt +0x30, eTileMode +0x34, eScanMode +0x38, crop window +0x3c, a
 * capture window for compressed input +0x54, eDiMode +0x80, eFieldOrderType
 * +0x84, eFieldType +0x88 and the 2P-mode flag +0x8c. out_info (0x30 bytes)
 * has the same first fields and ePxlFmt at +0x28.
 *
 * Uncertain: the pixel-format tables at .rodata+0x2d3 (MI to HAL) and
 * +0x2ec (HAL to MI) are the compiled form of switch statements; the
 * meaning of the constant 0x1b000000 in the 2P-mode check is unknown;
 * MHAL_DIVP_SetAttr type numbers (0 TNR, 1 DI, 2 rotate, 3 crop, 4 mirror)
 * come from the error strings. The result of the output-info step is only
 * logged, and the function returns 0 once it has taken the semaphore.
 */
int _MI_DIVP_EnqueueInputTask(u32 arg1, void *pstInputTask, void *arg3)
{
	/* .rodata+0x2d3: MI pixel format to HAL, 14 for anything else. */
	static const u8 pxl_mi_to_hal[16] = {
		0, 1, 2, 14, 3, 4, 14, 5, 6, 7, 8, 9, 10, 11, 12, 13
	};
	/* .rodata+0x2ec: HAL pixel format back to MI, 3 for anything else. */
	static const u8 pxl_hal_to_mi[14] = {
		0, 1, 2, 4, 5, 7, 8, 9, 10, 11, 12, 13, 14, 15
	};
	u8 *in_task = pstInputTask;
	u8 *out_task = arg3;
	u8 *in_buf, *out_buf, *buf, *e;
	u8 rgn_info[0x48];
	u8 in[0x90] __aligned(8);
	u8 out[0x30] __aligned(8);
	u8 unused0[0x28], unused1[0x60], unused2[0x90], unused3[0x30];
	u16 sw[4];
	u8 mirror[2];
	u32 di_hal, tnr_hal, rot_hal;
	u64 *in_addr = (u64 *)(in + 0x00);
	u32 *in_size = (u32 *)(in + 0x18);
	u16 *in_w = (u16 *)(in + 0x1c);
	u16 *in_h = (u16 *)(in + 0x1e);
	u16 *in_stride = (u16 *)(in + 0x20);
	u64 *in_pts = (u64 *)(in + 0x28);
	u32 *in_pxl = (u32 *)(in + 0x30);
	u32 *in_tile = (u32 *)(in + 0x34);
	u32 *in_scan = (u32 *)(in + 0x38);
	u16 *in_crop = (u16 *)(in + 0x3c);
	u16 *in_capwin = (u16 *)(in + 0x54);
	u32 *in_dimode = (u32 *)(in + 0x80);
	u32 *in_fieldorder = (u32 *)(in + 0x84);
	u32 *in_field = (u32 *)(in + 0x88);
	u64 *out_addr = (u64 *)(out + 0x00);
	u32 *out_size = (u32 *)(out + 0x18);
	u16 *out_w = (u16 *)(out + 0x1c);
	u16 *out_h = (u16 *)(out + 0x1e);
	u16 *out_stride = (u16 *)(out + 0x20);
	u32 *out_pxl = (u32 *)(out + 0x28);
	u16 *crop;
	u32 chn, c, v;
	u16 in_w_saved, in_h_saved;
	bool compress = false;
	bool twice;
	bool failed;
	u64 total;
	int ret = 0;
	int out_ret;
	int size;
	int i;

	memset(rgn_info, 0, sizeof(rgn_info));

	if (!in_task) {
		printk("[%s][%s][%d]Case %s BUG ON!!!\n", MI_DIVP_IMPL_C_FILE,
		       "_MI_DIVP_EnqueueInputTask", 0x6de, "!pstInputTask");
		BUG();
	}

	chn = *(u32 *)in_task;
	if (chn > 6) {
		if (DIVP_ENQ_LOG_ON(0, "_MI_DIVP_EnqueueInputTask"))
			MI_SYS_LOG_IMPL_PrintLog("\033[1;31m[MI ERR ]: %s[%d]: DivpChn is invalid! DivpChn = %u.\n\033[0m",
						 "_MI_DIVP_EnqueueInputTask", 0x6df,
						 *(u32 *)in_task);
		return 0xa00c2002;
	}

	in_buf = *(u8 **)(in_task + 0xc);
	if (!in_buf) {
		if (DIVP_ENQ_LOG_ON(0, "_MI_DIVP_EnqueueInputTask"))
			MI_SYS_LOG_IMPL_PrintLog("\033[1;31m[MI ERR ]: %s[%d]: Invalid Input buffer, skip input frame\n\033[0m",
						 "_MI_DIVP_EnqueueInputTask", 0x6e9);
		return 3;
	}
	if (!out_task)
		return 3;
	out_buf = *(u8 **)(out_task + 0x10);
	if (!out_buf)
		return 3;
	if (out_task[0xc])
		return 3;

	memset(in, 0, sizeof(in));
	memset(out, 0, sizeof(out));
	memset(unused0, 0, sizeof(unused0));
	memset(unused1, 0, sizeof(unused1));
	memset(unused2, 0, sizeof(unused2));
	memset(unused3, 0, sizeof(unused3));

	*(u32 *)(in_task + 0x8) = *(u32 *)(((u8 *)((char *)mi_divp_bss + 0x210)) + 0x884);
	*(u32 *)(out_task + 0x8) = *(u32 *)(((u8 *)((char *)mi_divp_bss + 0x210)) + 0x884);

	e = ((u8 *)((char *)mi_divp_bss + 0x210)) + chn * 0x120;
	if (*(u32 *)(e + 0x34) != 2) {
		if (DIVP_ENQ_LOG_ON(0, "_MI_DIVP_EnqueueInputTask"))
			MI_SYS_LOG_IMPL_PrintLog("\033[1;31m[MI ERR ]: %s[%d]: eStatus %d not start\n\033[0m",
						 "_MI_DIVP_EnqueueInputTask", 0x743,
						 *(u32 *)(e + 0x34));
		return 3;
	}

	down((struct semaphore *)(((u8 *)((char *)mi_divp_bss + 0x210)) + *(u32 *)in_task * 0x1c + 0x894));

	/* ---- _mi_divp_GetInputInfo ---- */
	c = *(u32 *)in_task;
	if (c > 6) {
		if (DIVP_ENQ_LOG_ON(0, "_mi_divp_GetInputInfo"))
			MI_SYS_LOG_IMPL_PrintLog("\033[1;31m[MI ERR ]: %s[%d]: DivpChn is invalid! DivpChn = %u.\n\033[0m",
						 "_mi_divp_GetInputInfo", 0x584,
						 *(u32 *)in_task);
		goto rgn;
	}
	buf = *(u8 **)(in_task + 0xc);
	if (!buf) {
		if (DIVP_ENQ_LOG_ON(0, "_mi_divp_GetInputInfo"))
			MI_SYS_LOG_IMPL_PrintLog("\033[1;31m[MI ERR ]: %s[%d]: pstInBuf is NULL\n\033[0m",
						 "_mi_divp_GetInputInfo", 0x58b);
		goto rgn;
	}

	if (DIVP_ENQ_LOG_ON(4, "_mi_divp_GetInputInfo"))
		MI_SYS_LOG_IMPL_PrintLog("\033[1;32m[MI INFO]:%s[%d]: eBufType = %d.\n\033[0m",
					 "_mi_divp_GetInputInfo", 0x58f,
					 *(u32 *)(buf + 0x10));
	*in_pts = *(u64 *)buf;

	if (*(u32 *)(buf + 0x10) == 1) {
		compress = (*(u32 *)(buf + 0x28) & ~4u) != 0;
		if (DIVP_ENQ_LOG_ON(4, "_mi_divp_GetInputInfo"))
			MI_SYS_LOG_IMPL_PrintLog("\033[1;32m[MI INFO]:%s[%d]:  eFieldType = %u, u64Pts = 0x%llx.\n\033[0m",
						 "_mi_divp_GetInputInfo", 0x59d,
						 *(u32 *)(buf + 0x30), *(u64 *)buf);

		/* ---- _mi_divp_GetInputInfoFromFrameData ---- */
		v = *(u32 *)in_task;
		if (v > 6) {
			if (DIVP_ENQ_LOG_ON(0, "_mi_divp_GetInputInfoFromFrameData"))
				MI_SYS_LOG_IMPL_PrintLog("\033[1;31m[MI ERR ]: %s[%d]: DivpChn is invalid! DivpChn = %u.\n\033[0m",
							 "_mi_divp_GetInputInfoFromFrameData",
							 0x349, v);
			ret = 0xa00c2002;
		} else {
			u8 *fe = ((u8 *)((char *)mi_divp_bss + 0x210)) + v * 0x120;
			u32 t;

			in_addr[0] = *(u64 *)(buf + 0x48);
			in_addr[1] = *(u64 *)(buf + 0x50);
			in_addr[2] = *(u64 *)(buf + 0x58);
			*in_w = *(u16 *)(buf + 0x38);
			*in_h = *(u16 *)(buf + 0x3a);
			in_stride[0] = *(u32 *)(buf + 0x60);
			in_stride[1] = *(u32 *)(buf + 0x64);
			in_stride[2] = *(u32 *)(buf + 0x68);

			t = *(u32 *)(buf + 0x24);
			*in_pxl = t < 16 ? pxl_mi_to_hal[t] : 14;
			size = in_stride[0] * *in_h;
			if (*in_pxl - 9 < 2)
				size = size * 3 / 2;
			else if (*in_pxl == 8)
				size = size * 2;
			*in_size = size;

			/* Tile mode and field type pass through identity tables. */
			t = *(u32 *)(buf + 0x20);
			*in_tile = t < 5 ? t : 5;

			t = *(u32 *)(buf + 0x2c);
			if (t == 0)
				*in_scan = 0;
			else if (t == 1)
				*in_scan = *(u32 *)(buf + 0x30) == 3 ? 1 : 2;
			else
				*in_scan = 3;

			t = *(u32 *)(buf + 0x30);
			*in_field = t < 4 ? t : 4;

			if (DIVP_ENQ_LOG_ON(4, "_mi_divp_GetInputInfoFromFrameData"))
				MI_SYS_LOG_IMPL_PrintLog("\033[1;32m[MI INFO]:%s[%d]: eFieldType = %d. ePxlFmt = %u, eScanMode = %u, eTileMode = %d.\n\033[0m",
							 "_mi_divp_GetInputInfoFromFrameData",
							 0x36c, *in_field, *in_pxl,
							 *in_scan, *in_tile);
			if (DIVP_ENQ_LOG_ON(4, "_mi_divp_GetInputInfoFromFrameData"))
				MI_SYS_LOG_IMPL_PrintLog("\033[1;32m[MI INFO]:%s[%d]: u16InputWidth = %d. u16InputHeight = %u, u32BufSize = 0x%x, u64BufAddr[0] = 0x%llx, u64BufAddr[1] = 0x%llx.\n\033[0m",
							 "_mi_divp_GetInputInfoFromFrameData",
							 0x36f, *in_w, *in_h, *in_size,
							 in_addr[0], in_addr[1]);
			if (DIVP_ENQ_LOG_ON(4, "_mi_divp_GetInputInfoFromFrameData"))
				MI_SYS_LOG_IMPL_PrintLog("\033[1;32m[MI INFO]:%s[%d]: u64BufAddr[2] = 0x%llx, u16Stride[0] = %u, u16Stride[1] = %u, u16Stride[2] = %u, eDiMode = %u\n\033[0m",
							 "_mi_divp_GetInputInfoFromFrameData",
							 0x372, in_addr[2], in_stride[0],
							 in_stride[1], in_stride[2],
							 *in_dimode);

			crop = (u16 *)(fe + 0x4c);
			if (DIVP_ENQ_LOG_ON(4, "_mi_divp_GetInputInfoFromFrameData"))
				MI_SYS_LOG_IMPL_PrintLog("\033[1;32m[MI INFO]:%s[%d]: source crop(x, y, w, h) = (%u, %u, %u, %u). \n\033[0m",
							 "_mi_divp_GetInputInfoFromFrameData",
							 0x377, crop[0], crop[1], crop[2],
							 crop[3]);

			if (crop[0] > *in_w || crop[1] > *in_h) {
				if (DIVP_ENQ_LOG_ON(0, "_mi_divp_GetInputInfoFromFrameData"))
					MI_SYS_LOG_IMPL_PrintLog("\033[1;31m[MI ERR ]: %s[%d]: Crop window's start is out of input frame. crop(x, y, w, h) = (%u, %u, %u, %u). input frame size (w, h) = (%u, %u).\n\033[0m",
								 "_mi_divp_GetInputInfoFromFrameData",
								 0x380, crop[0], crop[1],
								 crop[2], crop[3], *in_w,
								 *in_h);
				ret = 0xa00c2003;
			} else {
				/* Clip the original crop size to the frame. */
				int avail_w = *in_w - crop[0];
				int avail_h = *in_h - crop[1];
				int orig_w = *(u16 *)(fe + 0x90);
				int orig_h = *(u16 *)(fe + 0x92);

				crop[2] = orig_w < avail_w ? orig_w : avail_w;
				crop[3] = avail_h < orig_h ? avail_h : orig_h;
				ret = 0;
			}

			if (DIVP_ENQ_LOG_ON(4, "_mi_divp_GetInputInfoFromFrameData"))
				MI_SYS_LOG_IMPL_PrintLog("\033[1;32m[MI INFO]:%s[%d]: s32Ret = 0x%x, dest crop(x, y, w, h) = (%u, %u, %u, %u). \n\033[0m",
							 "_mi_divp_GetInputInfoFromFrameData",
							 0x38c, ret, crop[0], crop[1],
							 crop[2], crop[3]);
		}
	} else if (*(u32 *)(buf + 0x10) == 0) {
		if (DIVP_ENQ_LOG_ON(0, "_mi_divp_GetInputInfo"))
			MI_SYS_LOG_IMPL_PrintLog("\033[1;31m[MI ERR ]: %s[%d]: Invalid buffer data. buffer type is E_MI_SYS_BUFDATA_RAW!\n\033[0m",
						 "_mi_divp_GetInputInfo", 0x5a2);
		/* A plain BUG_ON: the binary has no printk on this path. */
		BUG_ON(*(u32 *)(buf + 0x10) == 0);
		ret = 0xa00c2003;
	}

	/*
	 * Vendor quirk kept: the stored format is compared after mapping the
	 * HAL format back to MI, but the HAL format is what gets stored.
	 */
	e = ((u8 *)((char *)mi_divp_bss + 0x210)) + c * 0x120;
	if (*(u32 *)(e + 0xc8) == *(u32 *)(in + 0x1c) &&
	    *(u32 *)(e + 0xcc) == (*in_pxl < 14 ? pxl_hal_to_mi[*in_pxl] : 3u)) {
		e[0xfc] = 0;
	} else {
		*(u16 *)(e + 0xc8) = *in_w;
		*(u32 *)(e + 0xd0) = in_stride[0];
		e[0xfc] = 1;
		*(u16 *)(e + 0xca) = *in_h;
		*(u32 *)(e + 0xcc) = *in_pxl;
		if (DIVP_ENQ_LOG_ON(4, "_mi_divp_GetInputInfo"))
			MI_SYS_LOG_IMPL_PrintLog("\033[1;32m[MI INFO]:%s[%d]: bInputChange = %u.\n\033[0m",
						 "_mi_divp_GetInputInfo", 0x5b1,
						 e[0xfc]);
	}

	if (ret == 0) {
		u8 *ce;

		/* ---- _mi_divp_CheckIPModeChange ---- */
		v = *(u32 *)in_task;
		if (v > 6) {
			if (DIVP_ENQ_LOG_ON(0, "_mi_divp_CheckIPModeChange"))
				MI_SYS_LOG_IMPL_PrintLog("\033[1;31m[MI ERR ]: %s[%d]: DivpChn is invalid! DivpChn = %u.\n\033[0m",
							 "_mi_divp_CheckIPModeChange",
							 0x396, v);
		} else {
			ce = ((u8 *)((char *)mi_divp_bss + 0x210)) + v * 0x120;
			if (*in_scan == 0) {
				/* Progressive input: switch DI off if it was on. */
				if (*(u32 *)(ce + 0x64) - 1 < 2) {
					*(u32 *)(ce + 0x44) = 0;
					ce[0xf0] = 1;
					ce[0x30] = 1;
				} else {
					ce[0xf0] = 0;
				}
			} else if (*(u32 *)(ce + 0x64) == 0 || ce[0xfc]) {
				u32 di = *(u32 *)(ce + 0x84);

				if (di - 1 > 1)
					di = 2;
				*(u32 *)(ce + 0x44) = di;
				ce[0x30] = 1;
				*(u32 *)(ce + 0xf4) = 0;
				*(u32 *)(ce + 0xf8) = 0;
				if (*in_field == 1)
					*in_fieldorder = 1;
				else if (*in_field == 2)
					*in_fieldorder = 0;
			}
			if (DIVP_ENQ_LOG_ON(4, "_mi_divp_CheckIPModeChange"))
				MI_SYS_LOG_IMPL_PrintLog("\033[1;32m[MI INFO]:%s[%d]: bIPchg = %d.\n\033[0m",
							 "_mi_divp_CheckIPModeChange",
							 0x3cd, ce[0xf0]);
		}

		/* ---- _MI_DIVP_ProcessTaskSideBandMsg ---- */
		v = *(u32 *)out_task;
		if (v > 6) {
			if (DIVP_ENQ_LOG_ON(0, "_MI_DIVP_ProcessTaskSideBandMsg"))
				MI_SYS_LOG_IMPL_PrintLog("\033[1;31m[MI ERR ]: %s[%d]: parameter error\n\033[0m",
							 "_MI_DIVP_ProcessTaskSideBandMsg",
							 0x3e1);
		} else if (!(buf = *(u8 **)(out_task + 0x10))) {
			if (DIVP_ENQ_LOG_ON(0, "_MI_DIVP_ProcessTaskSideBandMsg"))
				MI_SYS_LOG_IMPL_PrintLog("\033[1;31m[MI ERR ]: %s[%d]: pstOutputPortBufInfo is NULL\n\033[0m",
							 "_MI_DIVP_ProcessTaskSideBandMsg",
							 0x3ec);
		} else {
			u64 msg = *(u64 *)(buf + 0x8);

			ce = ((u8 *)((char *)mi_divp_bss + 0x210)) + v * 0x120;
			if ((msg >> 61) == 0) {
				if (*(u32 *)(buf + 0x24) != *(u32 *)(ce + 0xa0))
					*(u32 *)(buf + 0x24) = *(u32 *)(ce + 0xa0);
			} else if ((msg >> 61) == 1) {
				/* Crop message: x:13 y:12 w:13 h:12 fmt:8. */
				u32 x = msg & 0x1fff;
				u32 y = (msg >> 13) & 0xfff;
				u32 w = (msg >> 25) & 0x1fff;
				u32 h = (msg >> 38) & 0xfff;
				u32 fmt = (msg >> 50) & 0xff;
				bool valid;

				valid = x + w <= *(u16 *)(buf + 0x38) &&
					y + h <= *(u16 *)(buf + 0x3a) &&
					w && h &&
					(fmt == 0 ? *(u32 *)(buf + 0x24) == 0 :
						    fmt == 12);
				if (!valid) {
					if (DIVP_ENQ_LOG_ON(0, "_MI_DIVP_ProcessTaskSideBandMsg"))
						MI_SYS_LOG_IMPL_PrintLog("\033[1;31m[MI ERR ]: %s[%d]: Invalid divp sideband Msg{crop:x%u.y%u.w%u.h%u,fmt:%u} from chn%u, output buf{size:w%u.h%u, fmt:%u}\n\033[0m",
									 "_MI_DIVP_ProcessTaskSideBandMsg",
									 0x400, x, y, w, h, fmt,
									 *(u32 *)out_task,
									 *(u16 *)(buf + 0x38),
									 *(u16 *)(buf + 0x3a),
									 *(u32 *)(buf + 0x24));
				} else {
					u32 xr, yr, wr, hr, ow, oh;

					if (DIVP_ENQ_LOG_ON(4, "_MI_DIVP_ProcessTaskSideBandMsg"))
						MI_SYS_LOG_IMPL_PrintLog("\033[1;32m[MI INFO]:%s[%d]: divp sideband Msg{crop:x%u.y%u.w%u.h%u,fmt:%u} from chn%u, output buf{size:w%u.h%u, fmt:%u}\n\033[0m",
									 "_MI_DIVP_ProcessTaskSideBandMsg",
									 0x406, x, y, w, h, fmt,
									 *(u32 *)out_task,
									 *(u16 *)(buf + 0x38),
									 *(u16 *)(buf + 0x3a),
									 *(u32 *)(buf + 0x24));
					if (*(u32 *)(buf + 0x10) != 1 ||
					    *(u16 *)(buf + 0x38) == 0 ||
					    *(u16 *)(buf + 0x3a) == 0) {
						printk("[%s][%s][%d]Case %s BUG ON!!!\n",
						       MI_DIVP_IMPL_C_FILE,
						       "_MI_DIVP_ProcessTaskSideBandMsg",
						       0x40a,
						       "(pstOutputPortBufInfo->eBufType != E_MI_SYS_BUFDATA_FRAME) || (pstOutputPortBufInfo->stFrameData.u16Width == 0) || (pstOutputPortBufInfo->stFrameData.u16Height == 0)");
						BUG();
					}

					/* Ratios to the output size, 13.19 fixed point. */
					xr = (x << 19) / *(u16 *)(buf + 0x38);
					yr = (y << 19) / *(u16 *)(buf + 0x3a);
					wr = (w << 19) / *(u16 *)(buf + 0x38);
					hr = (h << 19) / *(u16 *)(buf + 0x3a);

					crop = (u16 *)(ce + 0x4c);
					if (DIVP_ENQ_LOG_ON(4, "_MI_DIVP_ProcessTaskSideBandMsg"))
						MI_SYS_LOG_IMPL_PrintLog("\033[1;32m[MI INFO]:%s[%d]: crop src :x%u.y%u.w%u.h%u.\n\033[0m",
									 "_MI_DIVP_ProcessTaskSideBandMsg",
									 0x412, crop[0], crop[1],
									 crop[2], crop[3]);
					ow = crop[2];
					oh = crop[3];
					crop[0] = (crop[0] + ((ow * xr) >> 19)) & ~1u;
					crop[2] = ((ow * wr) >> 20) << 1;
					crop[3] = ((oh * hr) >> 20) << 1;
					crop[1] = (crop[1] + ((oh * yr) >> 19)) & ~1u;
					if (DIVP_ENQ_LOG_ON(4, "_MI_DIVP_ProcessTaskSideBandMsg"))
						MI_SYS_LOG_IMPL_PrintLog("\033[1;32m[MI INFO]:%s[%d]: crop dst :x%u.y%u.w%u.h%u.\n\033[0m",
									 "_MI_DIVP_ProcessTaskSideBandMsg",
									 0x41e, crop[0], crop[1],
									 crop[2], crop[3]);

					*(u32 *)(buf + 0x24) = fmt;
					/* Bit 60 marks the message as consumed. */
					*(u64 *)(buf + 0x8) |= 1ULL << 60;
				}
			}
		}

		/* ---- _mi_divp_SwCrop ---- */
		v = *(u32 *)in_task;
		if (v > 6) {
			if (DIVP_ENQ_LOG_ON(0, "_mi_divp_SwCrop"))
				MI_SYS_LOG_IMPL_PrintLog("\033[1;31m[MI ERR ]: %s[%d]: DivpChn is invalid! DivpChn = %u.\n\033[0m",
							 "_mi_divp_SwCrop", 0x2a7, v);
		} else {
			u16 *orig;

			ce = ((u8 *)((char *)mi_divp_bss + 0x210)) + v * 0x120;
			crop = (u16 *)(ce + 0x4c);
			orig = (u16 *)(ce + 0x8c);
			memset(sw, 0, sizeof(sw));

			if (DIVP_ENQ_LOG_ON(4, "_mi_divp_SwCrop"))
				MI_SYS_LOG_IMPL_PrintLog("\033[1;32m[MI INFO]:%s[%d]: DivpChn = %d, bCompressMode = %u, bChnAttrChg = %u.\n\033[0m",
							 "_mi_divp_SwCrop", 0x2af, v,
							 compress, ce[0x30]);
			if (DIVP_ENQ_LOG_ON(4, "_mi_divp_SwCrop"))
				MI_SYS_LOG_IMPL_PrintLog("\033[1;32m[MI INFO]:%s[%d]: current crop window (%u, %u, %u, %u)\n\033[0m",
							 "_mi_divp_SwCrop", 0x2b2, crop[0],
							 crop[1], crop[2], crop[3]);
			if (DIVP_ENQ_LOG_ON(4, "_mi_divp_SwCrop"))
				MI_SYS_LOG_IMPL_PrintLog("\033[1;32m[MI INFO]:%s[%d]: original crop window (%u, %u, %u, %u)\n\033[0m",
							 "_mi_divp_SwCrop", 0x2b5, orig[0],
							 orig[1], orig[2], orig[3]);

			if (*(u32 *)(ce + 0x4c) == 0 && *(u32 *)(ce + 0x50) == 0) {
				crop[2] = *in_w;
				crop[3] = *in_h;
			}

			if (crop[0] > 63 || crop[1] > 63 ||
			    *in_w - crop[0] - crop[2] > 31 ||
			    *in_h - crop[1] - crop[3] > 31) {
				int sx = (crop[0] >> 6) << 6;
				int sy = (crop[1] >> 6) << 6;
				int ex = (u16)((crop[0] + crop[2] + 31) & ~31);
				int ey = (u16)((crop[1] + crop[3] + 31) & ~31);

				if (DIVP_ENQ_LOG_ON(4, "_mi_divp_SwCrop"))
					MI_SYS_LOG_IMPL_PrintLog("\033[1;32m[MI INFO]:%s[%d]: (u16StartX, u16StartY, u16EndX, u16EndY) =  (%u, %u, %u, %u)\n\033[0m",
								 "_mi_divp_SwCrop", 0x2ce,
								 sx, sy, ex, ey);
				sw[0] = sx;
				sw[1] = sy;
				sw[2] = *in_w - sx < ex - sx ? *in_w - sx : ex - sx;
				sw[3] = ey - sy < *in_h - sy ? ey - sy : *in_h - sy;
				if (DIVP_ENQ_LOG_ON(4, "_mi_divp_SwCrop"))
					MI_SYS_LOG_IMPL_PrintLog("\033[1;32m[MI INFO]:%s[%d]: SW capture window (%u, %u, %u, %u)\n\033[0m",
								 "_mi_divp_SwCrop", 0x2d4,
								 sw[0], sw[1], sw[2], sw[3]);

				if (compress) {
					in_capwin[0] += (sw[0] >> 5) << 5;
					in_capwin[1] += sw[1];
					in_capwin[3] = sw[3];
					in_capwin[2] = (sw[2] + 31) & ~31;
				} else {
					/* Move the buffer addresses to the window start. */
					if (*in_pxl == 0) {
						in_addr[0] += sw[0] * 2 + sw[1] * in_stride[0];
					} else if (*in_pxl == 9) {
						in_addr[0] += sw[0] + in_stride[0] * sw[1];
						in_addr[1] += sw[0] + in_stride[1] * (sw[1] >> 1);
					} else if (*in_pxl - 11 <= 2) {
						int off;

						if (*in_tile == 2 || *in_tile == 4) {
							off = sw[0] << 5;
						} else if (*in_tile == 3) {
							off = sw[0] << 4;
						} else {
							off = -1;
							if (DIVP_ENQ_LOG_ON(0, "_mi_divp_SwCrop"))
								MI_SYS_LOG_IMPL_PrintLog("\033[1;31m[MI ERR ]: %s[%d]: unsupported SW crop. eTileMode = %u.\n\033[0m",
											 "_mi_divp_SwCrop",
											 0x313,
											 *in_tile);
						}
						if (off >= 0) {
							in_addr[0] += off + in_stride[0] * sw[1];
							in_addr[1] += off + in_stride[1] * (sw[1] >> 1);
						}
					}
					*in_w = sw[2];
					*in_h = sw[3];
				}

				if (*(u16 *)(ce + 0x6c) != crop[0] + sw[0] ||
				    *(u16 *)(ce + 0x6e) != sw[1] + crop[1]) {
					crop[0] -= sw[0];
					ce[0x30] = 1;
					crop[1] -= sw[1];
				}
			}

			in_crop[0] = crop[0];
			in_crop[1] = crop[1];
			in_crop[2] = crop[2];
			in_crop[3] = crop[3];
			if (DIVP_ENQ_LOG_ON(4, "_mi_divp_SwCrop"))
				MI_SYS_LOG_IMPL_PrintLog("\033[1;32m[MI INFO]:%s[%d]: s32Ret = 0x%x, bCompressMode = %u, bChnAttrChg = %u.\n\033[0m",
							 "_mi_divp_SwCrop", 0x328, 0,
							 compress, ce[0x30]);
			if (DIVP_ENQ_LOG_ON(4, "_mi_divp_SwCrop"))
				MI_SYS_LOG_IMPL_PrintLog("\033[1;32m[MI INFO]:%s[%d]: current crop window (%u, %u, %u, %u).\n\033[0m",
							 "_mi_divp_SwCrop", 0x32a, crop[0],
							 crop[1], crop[2], crop[3]);
		}

		/* ---- _mi_divp_GetDiSettings ---- */
		v = *(u32 *)in_task;
		if (v > 6) {
			if (DIVP_ENQ_LOG_ON(0, "_mi_divp_GetDiSettings"))
				MI_SYS_LOG_IMPL_PrintLog("\033[1;31m[MI ERR ]: %s[%d]: DivpChn is invalid! DivpChn = %u.\n\033[0m",
							 "_mi_divp_GetDiSettings", 0x4f2, v);
		} else {
			ce = ((u8 *)((char *)mi_divp_bss + 0x210)) + v * 0x120;
			if (*(u32 *)(ce + 0x44) == 2) {
				if (memcmp(ce + 0x38, ce + 0x58, 0x20) == 0) {
					/*
					 * The two previous field types pass through an
					 * identity table for values below 4.
					 */
					u32 prev2 = *(u32 *)(ce + 0xf4);
					u32 prev1 = *(u32 *)(ce + 0xf8);

					if ((prev2 == 1 && prev1 == 2 && *in_field == 1) ||
					    (prev2 == 2 && prev1 == 1 && *in_field == 2))
						*in_dimode = 2;
					else
						*in_dimode = 0;
				} else {
					if (DIVP_ENQ_LOG_ON(4, "_mi_divp_GetDiSettings"))
						MI_SYS_LOG_IMPL_PrintLog("\033[1;32m[MI INFO]:%s[%d]: current attr: DivpChn = %d, bHorMirror = %d, bVerMirror = %d, eDiType = %d, eRotateType = %d, eTnrLevel = %d, \n  u32MaxWidth = %u, u32MaxHeight = %u, crop(x, y, w, h) = (%u, %u, %u, %u). \n\033[0m",
									 "_mi_divp_GetDiSettings", 0x503, v,
									 ce[0x54], ce[0x55],
									 *(u32 *)(ce + 0x44),
									 *(u32 *)(ce + 0x48),
									 *(u32 *)(ce + 0x40),
									 *(u32 *)(ce + 0x38),
									 *(u32 *)(ce + 0x3c),
									 *(u16 *)(ce + 0x4c),
									 *(u16 *)(ce + 0x4e),
									 *(u16 *)(ce + 0x50),
									 *(u16 *)(ce + 0x52));
					if (DIVP_ENQ_LOG_ON(4, "_mi_divp_GetDiSettings"))
						MI_SYS_LOG_IMPL_PrintLog("\033[1;32m[MI INFO]:%s[%d]: pre attr: DivpChn = %d, bHorMirror = %d, bVerMirror = %d, eDiType = %d, eRotateType = %d, eTnrLevel = %d, \n  u32MaxWidth = %u, u32MaxHeight = %u, crop(x, y, w, h) = (%u, %u, %u, %u). \n\033[0m",
									 "_mi_divp_GetDiSettings", 0x508, v,
									 ce[0x74], ce[0x75],
									 *(u32 *)(ce + 0x64),
									 *(u32 *)(ce + 0x68),
									 *(u32 *)(ce + 0x60),
									 *(u32 *)(ce + 0x58),
									 *(u32 *)(ce + 0x5c),
									 *(u16 *)(ce + 0x6c),
									 *(u16 *)(ce + 0x6e),
									 *(u16 *)(ce + 0x70),
									 *(u16 *)(ce + 0x72));
					*in_dimode = 0;
					*(u32 *)(ce + 0xf4) = 0;
					*(u32 *)(ce + 0xf8) = 0;
				}
			} else {
				*in_dimode = *(u32 *)(ce + 0x44) == 1 ? 1 : 3;
			}
			*(u32 *)(ce + 0xf4) = *(u32 *)(ce + 0xf8);
			*(u32 *)(ce + 0xf8) = *in_field;
		}
	}

	/* ---- back in _mi_divp_GetInputInfo ---- */
	e = ((u8 *)((char *)mi_divp_bss + 0x210)) + c * 0x120;
	in_crop[0] = *(u16 *)(e + 0x4c);
	in_crop[1] = *(u16 *)(e + 0x4e);
	in_crop[2] = *(u16 *)(e + 0x50);
	in_crop[3] = *(u16 *)(e + 0x52);

	/* ---- _mi_divp_CheckInputWidthAlignment ---- */
	if (*in_pxl == 0) {
		if (*in_w & 0xf) {
			u16 aligned = (*in_w + 15) & ~15;

			if (in_stride[0] >= aligned * 2) {
				if (DIVP_ENQ_LOG_ON(4, "_mi_divp_CheckInputWidthAlignment"))
					MI_SYS_LOG_IMPL_PrintLog("\033[1;32m[MI INFO]:%s[%d]: attention: input width %u align to %u.\n\033[0m",
								 "_mi_divp_CheckInputWidthAlignment",
								 0x43f, *in_w, aligned);
				*in_w = aligned;
			}
		}
	} else if (*in_pxl - 9 <= 4) {
		if (*in_w & 0x1f) {
			u16 aligned = (*in_w + 31) & ~31;

			if (in_stride[0] >= aligned) {
				if (DIVP_ENQ_LOG_ON(4, "_mi_divp_CheckInputWidthAlignment"))
					MI_SYS_LOG_IMPL_PrintLog("\033[1;32m[MI INFO]:%s[%d]: attention: input width %u align to %u.\n\033[0m",
								 "_mi_divp_CheckInputWidthAlignment",
								 0x450, *in_w, aligned);
				*in_w = aligned;
			}
		}
	}

	if (DIVP_ENQ_LOG_ON(4, "_mi_divp_GetInputInfo"))
		MI_SYS_LOG_IMPL_PrintLog("\033[1;32m[MI INFO]:%s[%d]: eFieldType = %d. ePxlFmt = %u, eScanMode = %u, eTileMode = %d. eDiType = %u, eFieldOrderType = %u.\n\033[0m",
					 "_mi_divp_GetInputInfo", 0x5ce, *in_field,
					 *in_pxl, *in_scan, *in_tile,
					 *(u32 *)(e + 0x44), *in_fieldorder);
	if (DIVP_ENQ_LOG_ON(4, "_mi_divp_GetInputInfo"))
		MI_SYS_LOG_IMPL_PrintLog("\033[1;32m[MI INFO]:%s[%d]: u16InputWidth = %d. u16InputHeight = %u, u32BufSize = 0x%x, u64BufAddr[0] = 0x%llx, u64BufAddr[1] = 0x%llx.\n\033[0m",
					 "_mi_divp_GetInputInfo", 0x5d1, *in_w,
					 *in_h, *in_size, in_addr[0], in_addr[1]);
	if (DIVP_ENQ_LOG_ON(4, "_mi_divp_GetInputInfo"))
		MI_SYS_LOG_IMPL_PrintLog("\033[1;32m[MI INFO]:%s[%d]: u64BufAddr[2] = 0x%llx, u16Stride[0] = %u, u16Stride[1] = %u, u16Stride[2] = %u, eDiMode = %u\n\033[0m",
					 "_mi_divp_GetInputInfo", 0x5d4, in_addr[2],
					 in_stride[0], in_stride[1], in_stride[2],
					 *in_dimode);
	if (DIVP_ENQ_LOG_ON(4, "_mi_divp_GetInputInfo"))
		MI_SYS_LOG_IMPL_PrintLog("\033[1;32m[MI INFO]:%s[%d]: s32Ret = 0x%x.\n\033[0m",
					 "_mi_divp_GetInputInfo", 0x5d6, ret);
	if (ret)
		goto rgn;

	/* ---- _mi_divp_GetOutputInfo ---- */
	v = *(u32 *)out_task;
	if (v > 6) {
		if (DIVP_ENQ_LOG_ON(0, "_mi_divp_GetOutputInfo"))
			MI_SYS_LOG_IMPL_PrintLog("\033[1;31m[MI ERR ]: %s[%d]: DivpChn is invalid! DivpChn = %u.\n\033[0m",
						 "_mi_divp_GetOutputInfo", 0x5e2,
						 *(u32 *)out_task);
		goto rgn;
	}
	buf = *(u8 **)(out_task + 0x10);
	if (!buf) {
		if (DIVP_ENQ_LOG_ON(0, "_mi_divp_GetOutputInfo"))
			MI_SYS_LOG_IMPL_PrintLog("\033[1;31m[MI ERR ]: %s[%d]: pstOutBuf is NULL\n\033[0m",
						 "_mi_divp_GetOutputInfo", 0x5e9);
		goto rgn;
	}

	e = ((u8 *)((char *)mi_divp_bss + 0x210)) + v * 0x120;
	if (DIVP_ENQ_LOG_ON(4, "_mi_divp_GetOutputInfo"))
		MI_SYS_LOG_IMPL_PrintLog("\033[1;32m[MI INFO]:%s[%d]: eBufType = %d.\n\033[0m",
					 "_mi_divp_GetOutputInfo", 0x5ed,
					 *(u32 *)(buf + 0x10));

	if (*(u32 *)(buf + 0x10) == 1) {
		u32 t;

		out_addr[0] = *(u64 *)(buf + 0x48);
		out_addr[1] = *(u64 *)(buf + 0x50);
		out_addr[2] = *(u64 *)(buf + 0x58);
		*out_w = *(u16 *)(buf + 0x38);
		*out_h = *(u16 *)(buf + 0x3a);
		out_stride[0] = *(u32 *)(buf + 0x60);
		out_stride[1] = *(u32 *)(buf + 0x64);
		out_stride[2] = *(u32 *)(buf + 0x68);

		/* The port format is passed for both of the first two values. */
		if (DIVP_ENQ_LOG_ON(4, "_mi_divp_GetOutputInfo"))
			MI_SYS_LOG_IMPL_PrintLog("\033[1;32m[MI INFO]:%s[%d]: chn port_out_pxl_fmt = %u. buf_cfg_pxl_fmt = %u. buf_pxl_fmt = %u.\n\033[0m",
						 "_mi_divp_GetOutputInfo", 0x5fc,
						 *(u32 *)(e + 0xa0),
						 *(u32 *)(e + 0xa0),
						 *(u32 *)(buf + 0x24));

		t = *(u32 *)(buf + 0x24);
		*out_pxl = t < 16 ? pxl_mi_to_hal[t] : 14;
		size = out_stride[0] * *out_h;
		if (*out_pxl - 9 < 2)
			size = size * 3 / 2;
		else if (*out_pxl == 8)
			size = size * 2;
		*out_size = size;

		if (*(u32 *)(e + 0xdc) == *(u32 *)(out + 0x1c) &&
		    *(u32 *)(e + 0xe0) == (*out_pxl < 14 ? pxl_hal_to_mi[*out_pxl] : 3u)) {
			e[0xfd] = 0;
		} else {
			*(u16 *)(e + 0xdc) = *out_w;
			*(u32 *)(e + 0xe0) = *out_pxl;
			*(u16 *)(e + 0xde) = *out_h;
			e[0xfd] = 1;
			*(u32 *)(e + 0xe4) = out_stride[0];
			*(u64 *)(e + 0xe8) = out_addr[0];
			if (DIVP_ENQ_LOG_ON(4, "_mi_divp_GetOutputInfo"))
				MI_SYS_LOG_IMPL_PrintLog("\033[1;32m[MI INFO]:%s[%d]: bOutputChange = %u.\n\033[0m",
							 "_mi_divp_GetOutputInfo", 0x617,
							 e[0xfd]);
			if ((*(u16 *)(e + 0xdc) != *(u32 *)(e + 0x98) ||
			     *(u16 *)(e + 0xde) != *(u32 *)(e + 0x9c)) &&
			    DIVP_ENQ_LOG_ON(1, "_mi_divp_GetOutputInfo"))
				MI_SYS_LOG_IMPL_PrintLog("\033[1;33m[MI WRN ]: %s[%d]: User Set Output W=%d, H=%d OutputBuffer Info W=%d, H=%d\n\033[0m",
							 "_mi_divp_GetOutputInfo", 0x61d,
							 *(u32 *)(e + 0x98),
							 *(u32 *)(e + 0x9c),
							 *(u16 *)(e + 0xdc),
							 *(u16 *)(e + 0xde));
		}
		out_ret = 0;
	} else if (*(u32 *)(buf + 0x10) == 0) {
		if (DIVP_ENQ_LOG_ON(0, "_mi_divp_GetOutputInfo"))
			MI_SYS_LOG_IMPL_PrintLog("\033[1;31m[MI ERR ]: %s[%d]:  DIVP can't support  output customized or raw data. buftype = %u.\n\033[0m",
						 "_mi_divp_GetOutputInfo", 0x629,
						 *(u32 *)(buf + 0x10));
		out_ret = 0xa00c2008;
	} else {
		out_ret = 0;
	}

	if (DIVP_ENQ_LOG_ON(4, "_mi_divp_GetOutputInfo"))
		MI_SYS_LOG_IMPL_PrintLog("\033[1;32m[MI INFO]:%s[%d]: ePxlFmt = %u, u16OutputWidth = %u, u16OutputHeight = %u, u32BufSize = 0x%x, \n\033[0m",
					 "_mi_divp_GetOutputInfo", 0x62f, *out_pxl,
					 *out_w, *out_h, *out_size);
	if (DIVP_ENQ_LOG_ON(4, "_mi_divp_GetOutputInfo"))
		MI_SYS_LOG_IMPL_PrintLog("\033[1;32m[MI INFO]:%s[%d]: u64BufAddr[0] = 0x%llx, u64BufAddr[1] = 0x%llx, u64BufAddr[2] = 0x%llx, u16Stride[0] = %u, u16Stride[1] = %u, u16Stride[2] = %u,\n\n\033[0m",
					 "_mi_divp_GetOutputInfo", 0x631, out_addr[0],
					 out_addr[1], out_addr[2], out_stride[0],
					 out_stride[1], out_stride[2]);
	mi_divp_dump_FrameInfo(NULL, out);
	if (DIVP_ENQ_LOG_ON(4, "_mi_divp_GetOutputInfo"))
		MI_SYS_LOG_IMPL_PrintLog("\033[1;32m[MI INFO]:%s[%d]: s32Ret = 0x%x.\n\033[0m",
					 "_mi_divp_GetOutputInfo", 0x635, out_ret);

rgn:
	e = ((u8 *)((char *)mi_divp_bss + 0x210)) + chn * 0x120;
	*(u32 *)(rgn_info + 0x0) = chn;
	rgn_info[0x8] = 1;
	*(u32 *)(rgn_info + 0xc) = *(u16 *)(e + 0xdc);
	*(u32 *)(rgn_info + 0x10) = *(u16 *)(e + 0xde);
	if (mi_rgn_DivpProcess(rgn_info, 0, e + 0x110) &&
	    DIVP_ENQ_LOG_ON(0, "_MI_DIVP_EnqueueInputTask"))
		MI_SYS_LOG_IMPL_PrintLog("\033[1;31m[MI ERR ]: %s[%d]: mi_rgn_DivpProcess failed.\n\033[0m",
					 "_MI_DIVP_EnqueueInputTask", 0x713);

	/* Run the HAL twice after a change when TNR is on for progressive input. */
	if ((e[0xfc] || e[0xfd] || e[0x30]) && *(u32 *)(e + 0x40) - 1 <= 2)
		twice = *in_scan == 0;
	else
		twice = false;

	/* ---- _mi_divp_SetChnAttr ---- */
	in_w_saved = *in_w;
	in_h_saved = *in_h;
	di_hal = 5;
	tnr_hal = 4;
	rot_hal = 4;
	v = *(u32 *)out_task;
	if (v > 6) {
		if (DIVP_ENQ_LOG_ON(0, "_mi_divp_SetChnAttr"))
			MI_SYS_LOG_IMPL_PrintLog("\033[1;31m[MI ERR ]: %s[%d]: DivpChn is invalid! DivpChn = %u.\n\033[0m",
						 "_mi_divp_SetChnAttr", 0x462, v);
	} else {
		u8 *force = ((u8 *)((char *)mi_divp_bss + 0x210)) + 0x958 + v;
		u8 *ce = ((u8 *)((char *)mi_divp_bss + 0x210)) + v * 0x120;

		memset(mirror, 0, sizeof(mirror));
		if (DIVP_ENQ_LOG_ON(4, "_mi_divp_SetChnAttr"))
			MI_SYS_LOG_IMPL_PrintLog("\033[1;32m[MI INFO]:%s[%d]: current attr: DivpChn = %d, bHorMirror = %d, bVerMirror = %d, eDiType = %d, eRotateType = %d, eTnrLevel = %d, \n  u32MaxWidth = %u, u32MaxHeight = %u, crop(x, y, w, h) = (%u, %u, %u, %u). \n\033[0m",
						 "_mi_divp_SetChnAttr", 0x46b, v,
						 ce[0x54], ce[0x55],
						 *(u32 *)(ce + 0x44), *(u32 *)(ce + 0x48),
						 *(u32 *)(ce + 0x40), *(u32 *)(ce + 0x38),
						 *(u32 *)(ce + 0x3c), *(u16 *)(ce + 0x4c),
						 *(u16 *)(ce + 0x4e), *(u16 *)(ce + 0x50),
						 *(u16 *)(ce + 0x52));
		if (DIVP_ENQ_LOG_ON(4, "_mi_divp_SetChnAttr"))
			MI_SYS_LOG_IMPL_PrintLog("\033[1;32m[MI INFO]:%s[%d]: pre attr: DivpChn = %d, bHorMirror = %d, bVerMirror = %d, eDiType = %d, eRotateType = %d, eTnrLevel = %d, \n  u32MaxWidth = %u, u32MaxHeight = %u, crop(x, y, w, h) = (%u, %u, %u, %u). \n\033[0m",
						 "_mi_divp_SetChnAttr", 0x470, v,
						 ce[0x74], ce[0x75],
						 *(u32 *)(ce + 0x64), *(u32 *)(ce + 0x68),
						 *(u32 *)(ce + 0x60), *(u32 *)(ce + 0x58),
						 *(u32 *)(ce + 0x5c), *(u16 *)(ce + 0x6c),
						 *(u16 *)(ce + 0x6e), *(u16 *)(ce + 0x70),
						 *(u16 *)(ce + 0x72));
		if (DIVP_ENQ_LOG_ON(4, "_mi_divp_SetChnAttr"))
			MI_SYS_LOG_IMPL_PrintLog("\033[1;32m[MI INFO]:%s[%d]: original attr: DivpChn = %d, bHorMirror = %d, bVerMirror = %d, eDiType = %d, eRotateType = %d, eTnrLevel = %d, \n  u32MaxWidth = %u, u32MaxHeight = %u, crop(x, y, w, h) = (%u, %u, %u, %u). \n\033[0m",
						 "_mi_divp_SetChnAttr", 0x476, v,
						 ce[0x94], ce[0x95],
						 *(u32 *)(ce + 0x84), *(u32 *)(ce + 0x88),
						 *(u32 *)(ce + 0x80), *(u32 *)(ce + 0x78),
						 *(u32 *)(ce + 0x7c), *(u16 *)(ce + 0x8c),
						 *(u16 *)(ce + 0x8e), *(u16 *)(ce + 0x90),
						 *(u16 *)(ce + 0x92));

		failed = false;
		if (ce[0x30] || *force) {
			/* DI type. */
			if (*(u32 *)(ce + 0x44) != *(u32 *)(ce + 0x64) || *force) {
				switch (*(u32 *)(ce + 0x44)) {
				case 0:
					di_hal = 0;
					break;
				case 1:
					di_hal = 1;
					break;
				case 2:
					di_hal = 2;
					break;
				case 3:
					di_hal = 5;
					break;
				default:
					if (DIVP_ENQ_LOG_ON(0, "_mi_divp_TransMiDiTypeToHal"))
						MI_SYS_LOG_IMPL_PrintLog("\033[1;31m[MI ERR ]: %s[%d]:  invalid di type = %u.\n\033[0m",
									 "_mi_divp_TransMiDiTypeToHal",
									 0x14f,
									 *(u32 *)(ce + 0x44));
					di_hal = 0;
					break;
				}
				if (MHAL_DIVP_SetAttr(*(void **)(ce + 0x100), 1,
						      &di_hal, 0) == 0) {
					*(u32 *)(ce + 0x64) = *(u32 *)(ce + 0x44);
				} else {
					if (DIVP_ENQ_LOG_ON(0, "_mi_divp_SetChnAttr"))
						MI_SYS_LOG_IMPL_PrintLog("\033[1;31m[MI ERR ]: %s[%d]:  setAttr fail!attr type = E_MHAL_DIVP_ATTR_DI, attr value = %u\n\033[0m",
									 "_mi_divp_SetChnAttr",
									 0x486,
									 *(u32 *)(ce + 0x44));
					failed = true;
				}
			}

			/* TNR level. */
			if (*(u32 *)(ce + 0x40) != *(u32 *)(ce + 0x60) || *force) {
				switch (*(u32 *)(ce + 0x40)) {
				case 0:
					tnr_hal = 0;
					break;
				case 1:
					tnr_hal = 1;
					break;
				case 2:
					tnr_hal = 2;
					break;
				case 3:
					tnr_hal = 4;
					break;
				default:
					if (DIVP_ENQ_LOG_ON(0, "_mi_divp_TransMiTnrLevelToHal"))
						MI_SYS_LOG_IMPL_PrintLog("\033[1;31m[MI ERR ]: %s[%d]:  invalid Tnr level = %u.\n\033[0m",
									 "_mi_divp_TransMiTnrLevelToHal",
									 0x191,
									 *(u32 *)(ce + 0x40));
					tnr_hal = 0;
					break;
				}
				if (MHAL_DIVP_SetAttr(*(void **)(ce + 0x100), 0,
						      &tnr_hal, 0) == 0) {
					*(u32 *)(ce + 0x60) = *(u32 *)(ce + 0x40);
				} else {
					if (DIVP_ENQ_LOG_ON(0, "_mi_divp_SetChnAttr"))
						MI_SYS_LOG_IMPL_PrintLog("\033[1;31m[MI ERR ]: %s[%d]:  setAttr fail!attr type = E_MHAL_DIVP_ATTR_TNR, attr value = %u\n\033[0m",
									 "_mi_divp_SetChnAttr",
									 0x496,
									 *(u32 *)(ce + 0x40));
					failed = true;
				}
			}

			/* Rotation, only for input up to 1920x2160. */
			if (in_w_saved <= 1920 && in_h_saved <= 2160) {
				switch (*(u32 *)(ce + 0x48)) {
				case 0:
					rot_hal = 0;
					break;
				case 1:
					rot_hal = 1;
					break;
				case 2:
					rot_hal = 2;
					break;
				case 3:
					rot_hal = 3;
					break;
				case 4:
					rot_hal = 4;
					break;
				default:
					if (DIVP_ENQ_LOG_ON(0, "_mi_divp_TransSysRotateToDivpHal"))
						MI_SYS_LOG_IMPL_PrintLog("\033[1;31m[MI ERR ]: %s[%d]:  invalid rotate type = %u.\n\033[0m",
									 "_mi_divp_TransSysRotateToDivpHal",
									 0x172,
									 *(u32 *)(ce + 0x48));
					rot_hal = 0;
					break;
				}
				if (*(u32 *)(ce + 0x48) != *(u32 *)(ce + 0x68) || *force) {
					if (MHAL_DIVP_SetAttr(*(void **)(ce + 0x100),
							      2, &rot_hal, 0) == 0) {
						*(u32 *)(ce + 0x68) = *(u32 *)(ce + 0x48);
					} else {
						if (DIVP_ENQ_LOG_ON(0, "_mi_divp_SetChnAttr"))
							MI_SYS_LOG_IMPL_PrintLog("\033[1;31m[MI ERR ]: %s[%d]:  setAttr fail!attr type = E_MHAL_DIVP_ATTR_ROTATE, attr value = %u\n\033[0m",
										 "_mi_divp_SetChnAttr",
										 0x4a8,
										 *(u32 *)(ce + 0x48));
						failed = true;
					}
				}
			}

			/* Mirror. */
			if (*(u16 *)(ce + 0x54) != *(u16 *)(ce + 0x74) || *force) {
				mirror[0] = ce[0x54];
				mirror[1] = ce[0x55];
				if (MHAL_DIVP_SetAttr(*(void **)(ce + 0x100), 4,
						      mirror, 0) == 0) {
					ce[0x74] = ce[0x54];
					ce[0x75] = ce[0x55];
				} else {
					if (DIVP_ENQ_LOG_ON(0, "_mi_divp_SetChnAttr"))
						MI_SYS_LOG_IMPL_PrintLog("\033[1;31m[MI ERR ]: %s[%d]:  setAttr fail!attr type = E_MHAL_DIVP_ATTR_MIRROR, Mirror(H, V) = (%u, %u)\n\033[0m",
									 "_mi_divp_SetChnAttr",
									 0x4bd, ce[0x54],
									 ce[0x55]);
					failed = true;
				}
			}

			/* Crop window. */
			if (*(u32 *)(ce + 0x4c) != *(u32 *)(ce + 0x6c) ||
			    *(u32 *)(ce + 0x50) != *(u32 *)(ce + 0x70) || *force) {
				if (MHAL_DIVP_SetAttr(*(void **)(ce + 0x100), 3,
						      ce + 0x4c, 0) == 0) {
					*(u32 *)(ce + 0x6c) = *(u32 *)(ce + 0x4c);
					*(u32 *)(ce + 0x70) = *(u32 *)(ce + 0x50);
				} else {
					if (DIVP_ENQ_LOG_ON(0, "_mi_divp_SetChnAttr"))
						MI_SYS_LOG_IMPL_PrintLog("\033[1;31m[MI ERR ]: %s[%d]:  setAttr fail!attr type = E_MHAL_DIVP_ATTR_CROP, crop(x, y, W, H) = (%u, %u, %u, %u)\n\033[0m",
									 "_mi_divp_SetChnAttr",
									 0x4d2,
									 *(u16 *)(ce + 0x4c),
									 *(u16 *)(ce + 0x4e),
									 *(u16 *)(ce + 0x50),
									 *(u16 *)(ce + 0x52));
					failed = true;
				}
			}
		}
		/* A failed SetAttr leaves the flag set, so the next frame retries. */
		ce[0x30] = failed;

		/* Restore the crop window from the original attribute. */
		*(u16 *)(ce + 0x4c) = *(u16 *)(ce + 0x8c);
		*(u16 *)(ce + 0x52) = *(u16 *)(ce + 0x92);
		*(u16 *)(ce + 0x4e) = *(u16 *)(ce + 0x8e);
		*(u16 *)(ce + 0x50) = *(u16 *)(ce + 0x90);
		*force = 0;
	}

	/*
	 * ---- _mi_divp_SetInput2Pmode ----
	 * Only the first six channels are scanned, although ids up to 6 pass
	 * the range checks above.
	 */
	total = 0;
	for (i = 0; i < 6; i++) {
		u8 *ce = ((u8 *)((char *)mi_divp_bss + 0x210)) + i * 0x120;

		if (*(u32 *)(ce + 0x34) == 2)
			total += *(u16 *)(ce + 0xc8) * *(u16 *)(ce + 0xca);
	}
	if (total == 0) {
		if (DIVP_ENQ_LOG_ON(4, "_mi_divp_SetInput2Pmode"))
			MI_SYS_LOG_IMPL_PrintLog("\033[1;32m[MI INFO]:%s[%d]: total area %llu\n\033[0m",
						 "_mi_divp_SetInput2Pmode", 0x543, total);
	} else {
		u16 ratio = 0x1b000000ULL / total;

		for (i = 0; i < 6; i++) {
			u8 *ce = ((u8 *)((char *)mi_divp_bss + 0x210)) + i * 0x120;
			int ow, oh, iw, ih;

			if (*(u32 *)(ce + 0x34) != 2)
				continue;
			if (ratio > 39) {
				ce[0x108] = 0;
				continue;
			}
			ow = *(u16 *)(ce + 0xdc);
			iw = *(u16 *)(ce + 0xc8);
			ih = *(u16 *)(ce + 0xca);
			oh = *(u16 *)(ce + 0xde);
			if (ow == 0 || oh == 0) {
				if (DIVP_ENQ_LOG_ON(4, "_mi_divp_SetInput2Pmode"))
					MI_SYS_LOG_IMPL_PrintLog("\033[1;32m[MI INFO]:%s[%d]: output widthxheight %d x %d\n\033[0m",
								 "_mi_divp_SetInput2Pmode",
								 0x555, ow, oh);
				continue;
			}
			if (iw > ih)
				ce[0x108] = (u16)(iw * 2 / (ow * 3)) != 0;
			else
				ce[0x108] = iw * ih / (oh * ow) > 1;
		}
	}

	e = ((u8 *)((char *)mi_divp_bss + 0x210)) + chn * 0x120;
	in[0x8c] = e[0x108];
	if (MHAL_DIVP_ProcessDramData(*(void **)(e + 0x100), in, out, 0) == 0 &&
	    twice)
		MHAL_DIVP_ProcessDramData(*(void **)(e + 0x100), in, out, 0);

	*(u64 *)out_buf = *(u64 *)in_buf;
	up((struct semaphore *)(((u8 *)((char *)mi_divp_bss + 0x210)) + *(u32 *)in_task * 0x1c + 0x894));
	return 0;
}

/* Not referenced by any call in the pack; the binary returns constant 0. */
int _MI_DIVP_IsrHandler(void)
{
	return 0;
}

/* The callee's result is ignored. */
int mi_divp_Init(void)
{
	_MI_DIVP_CreateDevice();
	return 0;
}

/*
 * attr is the 32-byte channel attribute: u32MaxWidth +0x0, u32MaxHeight +0x4,
 * eTnrLevel +0x8, eDiType +0xc, eRotateType +0x10, crop x/y/w/h (u16) at
 * +0x14..+0x1a, bHorMirror +0x1c, bVerMirror +0x1d (names from the log).
 *
 * Vendor bugs, fixed:
 * - chn was not range checked, and is used to write to the channel array. There
 *   are seven entries, but the mi_sys device has six channels.
 * - every close of the device file tears the device down. Another process that
 *   still had it open could go on with the mi_sys device that was freed.
 *
 * Uncertain: the 6-byte local cleared at entry is never used. What the MHAL device index means is
 * not known beyond chn % device count mapping onto 0, 1 or 2.
 */
int MI_IMPL_DIVP_CreateChn(u32 chn, u32 *attr)
{
	u8 unused[6];
	u8 *entry;
	struct semaphore *chn_sem;
	u32 dev_idx;
	int ret;
	int i;

	if (MI_DEVICE_GetDebugLevel() > 3 ||
	    MI_DEVICE_IsDebugFuncMatch("MI_IMPL_DIVP_CreateChn") ||
	    MI_DEVICE_IsDebugFileMatch(MI_DIVP_IMPL_C_FILE))
		MI_SYS_LOG_IMPL_PrintLog("\033[1;36m>>>%s[%d] \n\033[0m",
					 "MI_IMPL_DIVP_CreateChn", 0xa18);

	memset(unused, 0, sizeof(unused));

	if (!attr) {
		if (MI_DEVICE_GetDebugLevel() != 0 ||
		    MI_DEVICE_IsDebugFuncMatch("MI_IMPL_DIVP_CreateChn") ||
		    MI_DEVICE_IsDebugFileMatch(MI_DIVP_IMPL_C_FILE))
			MI_SYS_LOG_IMPL_PrintLog("\033[1;31m[MI ERR ]: %s[%d]: Invalid parameter! NULL pointer.\n\033[0m",
						 "MI_IMPL_DIVP_CreateChn", 0xa1e);
		return 0xa00c2006;
	}

	if (MI_DEVICE_GetDebugLevel() > 3 ||
	    MI_DEVICE_IsDebugFuncMatch("MI_IMPL_DIVP_CreateChn") ||
	    MI_DEVICE_IsDebugFileMatch(MI_DIVP_IMPL_C_FILE))
		MI_SYS_LOG_IMPL_PrintLog("\033[1;36m>>>%s[%d] \nDivpChn = %d, bHorMirror = %d, bVerMirror = %d, eDiType = %d, eRotateType = %d, eTnrLevel = %d, \n  u32MaxWidth = %u, u32MaxHeight = %u, crop(x, y, w, h) = (%u, %u, %u, %u). \n\033[0m",
					 "MI_IMPL_DIVP_CreateChn", 0xa21, chn,
					 *((u8 *)attr + 0x1c), *((u8 *)attr + 0x1d),
					 attr[3], attr[4], attr[2], attr[0], attr[1],
					 *(u16 *)((u8 *)attr + 0x14),
					 *(u16 *)((u8 *)attr + 0x16),
					 *(u16 *)((u8 *)attr + 0x18),
					 *(u16 *)((u8 *)attr + 0x1a));

	if (chn > 5)
		return 0xa00c2002;
	if (!((u8 *)((char *)mi_divp_bss + 0x210))[0x8])
		return 0xa00c2010;
	entry = ((u8 *)((char *)mi_divp_bss + 0x210)) + chn * 0x120;

	if (*(u32 *)(((u8 *)((char *)mi_divp_bss + 0x210)) + 0x890) > 5) {
		if (MI_DEVICE_GetDebugLevel() != 0 ||
		    MI_DEVICE_IsDebugFuncMatch("MI_IMPL_DIVP_CreateChn") ||
		    MI_DEVICE_IsDebugFileMatch(MI_DIVP_IMPL_C_FILE))
			MI_SYS_LOG_IMPL_PrintLog("\033[1;31m<<<%s[%d] \033[0m",
						 "MI_IMPL_DIVP_CreateChn", 0xa27);
		ret = 0xa00c2005;
		goto out;
	}

	if (*(u32 *)(entry + 0x28) != 0xff) {
		if (MI_DEVICE_GetDebugLevel() != 0 ||
		    MI_DEVICE_IsDebugFuncMatch("MI_IMPL_DIVP_CreateChn") ||
		    MI_DEVICE_IsDebugFileMatch(MI_DIVP_IMPL_C_FILE))
			MI_SYS_LOG_IMPL_PrintLog("\033[1;31m<<<%s[%d] \033[0m",
						 "MI_IMPL_DIVP_CreateChn", 0xa2c);
		ret = 0xa00c2004;
		goto out;
	}

	ret = _mi_divp_CheckAttrValue(attr);
	if (ret) {
		if (MI_DEVICE_GetDebugLevel() != 0 ||
		    MI_DEVICE_IsDebugFuncMatch("MI_IMPL_DIVP_CreateChn") ||
		    MI_DEVICE_IsDebugFileMatch(MI_DIVP_IMPL_C_FILE))
			MI_SYS_LOG_IMPL_PrintLog("\033[1;31m<<<%s[%d]  Failed to create channel. invalid input parameter.\n\033[0m",
						 "MI_IMPL_DIVP_CreateChn", 0xa71);
		goto out;
	}

	switch (chn % *(u32 *)(((u8 *)((char *)mi_divp_bss + 0x210)) + 0x88c)) {
	case 1:
		dev_idx = 1;
		break;
	case 2:
		dev_idx = 2;
		break;
	default:
		dev_idx = 0;
		break;
	}

	if (MHAL_DIVP_CreateInstance(dev_idx, (u16)attr[0], (u16)attr[1],
				     mi_divp_Alloc, mi_divp_Free, (u8)chn,
				     (void **)(entry + 0x100))) {
		if (MI_DEVICE_GetDebugLevel() != 0 ||
		    MI_DEVICE_IsDebugFuncMatch("MI_IMPL_DIVP_CreateChn") ||
		    MI_DEVICE_IsDebugFileMatch(MI_DIVP_IMPL_C_FILE))
			MI_SYS_LOG_IMPL_PrintLog("\033[1;31m<<<%s[%d]  Failed to create instance in HAL layer.\n\033[0m",
						 "MI_IMPL_DIVP_CreateChn", 0xa6b);
		ret = 0xa00c201f;
		goto out;
	}

	chn_sem = (struct semaphore *)(((u8 *)((char *)mi_divp_bss + 0x210)) + chn * 0x1c + 0x894);
	down(chn_sem);
	*(u32 *)(entry + 0x28) = chn;
	*(u32 *)(entry + 0x34) = 1;
	for (i = 0; i < 8; i++)
		((u32 *)(entry + 0x38))[i] = attr[i];
	for (i = 0; i < 8; i++)
		((u32 *)(entry + 0x78))[i] = attr[i];
	*(u32 *)(entry + 0x58) = attr[0];
	*(u32 *)(entry + 0x5c) = attr[1];
	entry[0x30] = 1;
	*(u32 *)(((u8 *)((char *)mi_divp_bss + 0x210)) + 0x890) += 1;
	atomic_set((atomic_t *)(entry + 0x10c), 0);
	up(chn_sem);

	if (MI_DEVICE_GetDebugLevel() > 3 ||
	    MI_DEVICE_IsDebugFuncMatch("MI_IMPL_DIVP_CreateChn") ||
	    MI_DEVICE_IsDebugFileMatch(MI_DIVP_IMPL_C_FILE))
		MI_SYS_LOG_IMPL_PrintLog("\033[1;36m<<<%s[%d] \n\033[0m",
					 "MI_IMPL_DIVP_CreateChn", 0xa67);

out:
	if (MI_DEVICE_GetDebugLevel() > 4 ||
	    MI_DEVICE_IsDebugFuncMatch("MI_IMPL_DIVP_CreateChn") ||
	    MI_DEVICE_IsDebugFileMatch(MI_DIVP_IMPL_C_FILE))
		MI_SYS_LOG_IMPL_PrintLog("\033[1;32m[MI INFO]:%s[%d]: s32Ret = 0x%x.\n\033[0m",
					 "MI_IMPL_DIVP_CreateChn", 0xa75, ret);
	if (MI_DEVICE_GetDebugLevel() > 3 ||
	    MI_DEVICE_IsDebugFuncMatch("MI_IMPL_DIVP_CreateChn") ||
	    MI_DEVICE_IsDebugFileMatch(MI_DIVP_IMPL_C_FILE))
		MI_SYS_LOG_IMPL_PrintLog("\033[1;36m<<<%s[%d] \n\033[0m",
					 "MI_IMPL_DIVP_CreateChn", 0xa76);
	return ret;
}

/*
 * Destroy a channel that is not in status 2 (started). It waits for the
 * entry's task counter to drain, then for the channel to leave the list.
 */
int MI_IMPL_DIVP_DestroyChn(u32 chn)
{
	u8 *entry;
	struct semaphore *chn_sem;
	struct list_head *pos;
	bool found;
	int wait;
	int ret;

	if (MI_DEVICE_GetDebugLevel() > 3 ||
	    MI_DEVICE_IsDebugFuncMatch("MI_IMPL_DIVP_DestroyChn") ||
	    MI_DEVICE_IsDebugFileMatch(MI_DIVP_IMPL_C_FILE))
		MI_SYS_LOG_IMPL_PrintLog("\033[1;36m>>>%s[%d] \n\033[0m",
					 "MI_IMPL_DIVP_DestroyChn", 0xa81);

	if (chn > 6) {
		if (MI_DEVICE_GetDebugLevel() != 0 ||
		    MI_DEVICE_IsDebugFuncMatch("MI_IMPL_DIVP_DestroyChn") ||
		    MI_DEVICE_IsDebugFileMatch(MI_DIVP_IMPL_C_FILE))
			MI_SYS_LOG_IMPL_PrintLog("\033[1;31m[MI ERR ]: %s[%d]: DivpChn is invalid! DivpChn = %u.\n\033[0m",
						 "MI_IMPL_DIVP_DestroyChn", 0xa84, chn);
		return 0xa00c2002;
	}

	if (MI_DEVICE_GetDebugLevel() > 3 ||
	    MI_DEVICE_IsDebugFuncMatch("MI_IMPL_DIVP_DestroyChn") ||
	    MI_DEVICE_IsDebugFileMatch(MI_DIVP_IMPL_C_FILE))
		MI_SYS_LOG_IMPL_PrintLog("\033[1;36m>>>%s[%d] \nDivpChn = %d.\n\033[0m",
					 "MI_IMPL_DIVP_DestroyChn", 0xa85, chn);

	entry = ((u8 *)((char *)mi_divp_bss + 0x210)) + chn * 0x120;
	if (*(u32 *)(entry + 0x34) == 2) {
		if (MI_DEVICE_GetDebugLevel() != 0 ||
		    MI_DEVICE_IsDebugFuncMatch("MI_IMPL_DIVP_DestroyChn") ||
		    MI_DEVICE_IsDebugFileMatch(MI_DIVP_IMPL_C_FILE))
			MI_SYS_LOG_IMPL_PrintLog("\033[1;31m<<<%s[%d]  destroy channel fail. channel is not stopped. u32ChnId = %d.\n\033[0m",
						 "MI_IMPL_DIVP_DestroyChn", 0xa8d, chn);
		ret = 0xa00c2014;
		goto out;
	}

	/* A timeout here is ignored. */
	wait = 151;
	while (atomic_read((atomic_t *)(entry + 0x10c)) > 0 && --wait) {
		if (MI_DEVICE_GetDebugLevel() > 1 ||
		    MI_DEVICE_IsDebugFuncMatch("MI_IMPL_DIVP_DestroyChn") ||
		    MI_DEVICE_IsDebugFileMatch(MI_DIVP_IMPL_C_FILE))
			MI_SYS_LOG_IMPL_PrintLog("\033[1;33m[MI WRN ]: %s[%d]: ATOMtask %d\n\033[0m",
						 "MI_IMPL_DIVP_DestroyChn", 0xa95,
						 atomic_read((atomic_t *)(entry + 0x10c)));
		schedule_timeout_interruptible(1);
	}

	wait = 0;
	for (;;) {
		down(&(*(struct semaphore *)((char *)&mi_divp_data + 0x8c)));
		found = false;
		if (!list_empty_careful(&(*(struct list_head *)((char *)&mi_divp_data + 0xa8)))) {
			list_for_each(pos, &(*(struct list_head *)((char *)&mi_divp_data + 0xa8))) {
				if (*(u32 *)((u8 *)pos + 0x54) == chn) {
					found = true;
					break;
				}
			}
		}
		up(&(*(struct semaphore *)((char *)&mi_divp_data + 0x8c)));
		if (!found || wait == 100)
			break;
		wait++;
		schedule_timeout_interruptible(1);
	}

	ret = 0;
	if (wait == 100) {
		if (MI_DEVICE_GetDebugLevel() != 0 ||
		    MI_DEVICE_IsDebugFuncMatch("MI_IMPL_DIVP_DestroyChn") ||
		    MI_DEVICE_IsDebugFileMatch(MI_DIVP_IMPL_C_FILE))
			MI_SYS_LOG_IMPL_PrintLog("\033[1;31m<<<%s[%d] \033[0m",
						 "MI_IMPL_DIVP_DestroyChn", 0xaae);
		ret = 0xa00c2012;
	}

	chn_sem = (struct semaphore *)(((u8 *)((char *)mi_divp_bss + 0x210)) + chn * 0x1c + 0x894);
	down(chn_sem);
	if (!ret && !MHAL_DIVP_DestroyInstance(*(void **)(entry + 0x100))) {
		memset(entry + 0x18, 0, 0x120);
		*(u32 *)(entry + 0x28) = 0xff;
		*(u32 *)(entry + 0x34) = 4;
		*(u32 *)(((u8 *)((char *)mi_divp_bss + 0x210)) + 0x890) -= 1;
	} else {
		/* When the MHAL call fails, ret is still 0 in this message. */
		if (MI_DEVICE_GetDebugLevel() != 0 ||
		    MI_DEVICE_IsDebugFuncMatch("MI_IMPL_DIVP_DestroyChn") ||
		    MI_DEVICE_IsDebugFileMatch(MI_DIVP_IMPL_C_FILE))
			MI_SYS_LOG_IMPL_PrintLog("\033[1;31m<<<%s[%d]  Failed to destroy channel. s32Ret = %d \n\033[0m",
						 "MI_IMPL_DIVP_DestroyChn", 0xabe, ret);
		ret = 0xa00c201f;
	}
	up(chn_sem);

	if (MI_DEVICE_GetDebugLevel() > 3 ||
	    MI_DEVICE_IsDebugFuncMatch("MI_IMPL_DIVP_DestroyChn") ||
	    MI_DEVICE_IsDebugFileMatch(MI_DIVP_IMPL_C_FILE))
		MI_SYS_LOG_IMPL_PrintLog("\033[1;36m<<<%s[%d] \n\033[0m",
					 "MI_IMPL_DIVP_DestroyChn", 0xac3);

out:
	if (MI_DEVICE_GetDebugLevel() > 4 ||
	    MI_DEVICE_IsDebugFuncMatch("MI_IMPL_DIVP_DestroyChn") ||
	    MI_DEVICE_IsDebugFileMatch(MI_DIVP_IMPL_C_FILE))
		MI_SYS_LOG_IMPL_PrintLog("\033[1;32m[MI INFO]:%s[%d]: s32Ret = 0x%x.\n\033[0m",
					 "MI_IMPL_DIVP_DestroyChn", 0xac6, ret);
	if (MI_DEVICE_GetDebugLevel() > 3 ||
	    MI_DEVICE_IsDebugFuncMatch("MI_IMPL_DIVP_DestroyChn") ||
	    MI_DEVICE_IsDebugFileMatch(MI_DIVP_IMPL_C_FILE))
		MI_SYS_LOG_IMPL_PrintLog("\033[1;36m<<<%s[%d] \n\033[0m",
					 "MI_IMPL_DIVP_DestroyChn", 0xac7);
	return ret;
}

int MI_IMPL_DIVP_SetChnAttr(u32 chn, u32 *attr)
{
	struct semaphore *sem;
	u8 *entry;
	int ret;

	if (chn >= 7) {
		if (MI_DEVICE_GetDebugLevel() != 0 ||
		    MI_DEVICE_IsDebugFuncMatch("MI_IMPL_DIVP_SetChnAttr") ||
		    MI_DEVICE_IsDebugFileMatch(MI_DIVP_IMPL_C_FILE))
			MI_SYS_LOG_IMPL_PrintLog("\033[1;31m[MI ERR ]: %s[%d]: DivpChn is invalid! DivpChn = %u.\n\033[0m",
							 "MI_IMPL_DIVP_SetChnAttr", 2770,
							 chn);
		return 0xa00c2002;
	}

	if (!attr) {
		if (MI_DEVICE_GetDebugLevel() != 0 ||
		    MI_DEVICE_IsDebugFuncMatch("MI_IMPL_DIVP_SetChnAttr") ||
		    MI_DEVICE_IsDebugFileMatch(MI_DIVP_IMPL_C_FILE))
			MI_SYS_LOG_IMPL_PrintLog("\033[1;31m[MI ERR ]: %s[%d]: Invalid parameter! NULL pointer.\n\033[0m",
							 "MI_IMPL_DIVP_SetChnAttr", 2771);
		return 0xa00c2006;
	}

	if (MI_DEVICE_GetDebugLevel() > 3 ||
	    MI_DEVICE_IsDebugFuncMatch("MI_IMPL_DIVP_SetChnAttr") ||
	    MI_DEVICE_IsDebugFileMatch(MI_DIVP_IMPL_C_FILE))
		MI_SYS_LOG_IMPL_PrintLog("\033[1;36m>>>%s[%d] \nDivpChn = %d, bHorMirror = %d, bVerMirror = %d, eDiType = %d, eRotateType = %d, eTnrLevel = %d, \n  u32MaxWidth = %u, u32MaxHeight = %u, crop(x, y, w, h) = (%u, %u, %u, %u). \n\033[0m",
						 "MI_IMPL_DIVP_SetChnAttr", 2779,
						 chn,
						 *(u8 *)((u8 *)attr + 0x1c),
						 *(u8 *)((u8 *)attr + 0x1d),
						 attr[3],
						 attr[4],
						 attr[2],
						 attr[0],
						 attr[1],
						 *(u16 *)((u8 *)attr + 0x14),
						 *(u16 *)((u8 *)attr + 0x16),
						 *(u16 *)((u8 *)attr + 0x18),
						 *(u16 *)((u8 *)attr + 0x1a));

	ret = _mi_divp_CheckAttrValue(attr);
	if (ret == 0) {
		sem = (struct semaphore *)(((u8 *)((char *)mi_divp_bss + 0x210)) + 0x894 + chn * 0x1c);
		entry = ((u8 *)((char *)mi_divp_bss + 0x210)) + chn * 0x120;
		down(sem);
		if (memcmp(entry + 0x38, attr, 0x20) != 0) {
			*(u8 *)(entry + 0x30) = 1;
			memcpy(entry + 0x38, attr, 0x20);
			memcpy(entry + 0x78, attr, 0x20);
		}
		up(sem);

		if (MI_DEVICE_GetDebugLevel() > 3 ||
		    MI_DEVICE_IsDebugFuncMatch("MI_IMPL_DIVP_SetChnAttr") ||
		    MI_DEVICE_IsDebugFileMatch(MI_DIVP_IMPL_C_FILE))
			MI_SYS_LOG_IMPL_PrintLog("\033[1;36m<<<%s[%d] \n\033[0m",
							 "MI_IMPL_DIVP_SetChnAttr", 2793);
	} else {
		if (MI_DEVICE_GetDebugLevel() != 0 ||
		    MI_DEVICE_IsDebugFuncMatch("MI_IMPL_DIVP_SetChnAttr") ||
		    MI_DEVICE_IsDebugFileMatch(MI_DIVP_IMPL_C_FILE))
			MI_SYS_LOG_IMPL_PrintLog("\033[1;31m<<<%s[%d]  invalid channel attribute!!\n\033[0m",
							 "MI_IMPL_DIVP_SetChnAttr", 2797);
		/* The helper's only non-zero value is 0xa00c2003. */
		ret = 0xa00c2003;
	}

	if (MI_DEVICE_GetDebugLevel() > 4 ||
	    MI_DEVICE_IsDebugFuncMatch("MI_IMPL_DIVP_SetChnAttr") ||
	    MI_DEVICE_IsDebugFileMatch(MI_DIVP_IMPL_C_FILE))
		MI_SYS_LOG_IMPL_PrintLog("\033[1;32m[MI INFO]:%s[%d]: s32Ret = 0x%x.\n\033[0m",
						 "MI_IMPL_DIVP_SetChnAttr", 2801,
						 ret);

	return ret;
}

int MI_IMPL_DIVP_GetChnAttr(u32 chn, u32 *attr)
{
	struct semaphore *sem;

	if (chn >= 7) {
		if (MI_DEVICE_GetDebugLevel() != 0 ||
		    MI_DEVICE_IsDebugFuncMatch("MI_IMPL_DIVP_GetChnAttr") ||
		    MI_DEVICE_IsDebugFileMatch(MI_DIVP_IMPL_C_FILE))
			MI_SYS_LOG_IMPL_PrintLog("\033[1;31m[MI ERR ]: %s[%d]: DivpChn is invalid! DivpChn = %u.\n\033[0m",
							 "MI_IMPL_DIVP_GetChnAttr", 2812,
							 chn);
		return 0xa00c2002;
	}

	if (!attr) {
		if (MI_DEVICE_GetDebugLevel() != 0 ||
		    MI_DEVICE_IsDebugFuncMatch("MI_IMPL_DIVP_GetChnAttr") ||
		    MI_DEVICE_IsDebugFileMatch(MI_DIVP_IMPL_C_FILE))
			MI_SYS_LOG_IMPL_PrintLog("\033[1;31m[MI ERR ]: %s[%d]: Invalid parameter! NULL pointer.\n\033[0m",
							 "MI_IMPL_DIVP_GetChnAttr", 2813);
		return 0xa00c2006;
	}

	if (MI_DEVICE_GetDebugLevel() > 3 ||
	    MI_DEVICE_IsDebugFuncMatch("MI_IMPL_DIVP_GetChnAttr") ||
	    MI_DEVICE_IsDebugFileMatch(MI_DIVP_IMPL_C_FILE))
		MI_SYS_LOG_IMPL_PrintLog("\033[1;36m>>>%s[%d] \nChn%d\n\033[0m",
						 "MI_IMPL_DIVP_GetChnAttr", 2814,
						 chn);

	sem = (struct semaphore *)(((u8 *)((char *)mi_divp_bss + 0x210)) + 0x894 + chn * 0x1c);
	down(sem);
	memcpy(attr, ((u8 *)((char *)mi_divp_bss + 0x210)) + chn * 0x120 + 0x38, 0x20);
	up(sem);

	if (MI_DEVICE_GetDebugLevel() > 3 ||
	    MI_DEVICE_IsDebugFuncMatch("MI_IMPL_DIVP_GetChnAttr") ||
	    MI_DEVICE_IsDebugFileMatch(MI_DIVP_IMPL_C_FILE))
		MI_SYS_LOG_IMPL_PrintLog("\033[1;36m<<<%s[%d] \nDivpChn = %d, bHorMirror = %d, bVerMirror = %d, eDiType = %d, eRotateType = %d, eTnrLevel = %d, \n  u32MaxWidth = %u, u32MaxHeight = %u, crop(x, y, w, h) = (%u, %u, %u, %u). s32Ret = 0x%x.\n\033[0m",
						 "MI_IMPL_DIVP_GetChnAttr", 2826,
						 chn,
						 *(u8 *)((u8 *)attr + 0x1c),
						 *(u8 *)((u8 *)attr + 0x1d),
						 attr[3],
						 attr[4],
						 attr[2],
						 attr[0],
						 attr[1],
						 *(u16 *)((u8 *)attr + 0x14),
						 *(u16 *)((u8 *)attr + 0x16),
						 *(u16 *)((u8 *)attr + 0x18),
						 *(u16 *)((u8 *)attr + 0x1a),
						 0);

	return 0;
}

/*
 * Starting an already started channel does nothing and succeeds.
 *
 * Vendor bug, fixed: a channel that was never created was started as well, and
 * frames then reached the HAL without an instance.
 */
int MI_IMPL_DIVP_StartChn(u32 chn)
{
	u8 *entry;

	if (MI_DEVICE_GetDebugLevel() > 3 ||
	    MI_DEVICE_IsDebugFuncMatch("MI_IMPL_DIVP_StartChn") ||
	    MI_DEVICE_IsDebugFileMatch(MI_DIVP_IMPL_C_FILE))
		MI_SYS_LOG_IMPL_PrintLog("\033[1;36m>>>%s[%d] \n\033[0m",
					 "MI_IMPL_DIVP_StartChn", 0xb13);

	if (chn > 6) {
		if (MI_DEVICE_GetDebugLevel() != 0 ||
		    MI_DEVICE_IsDebugFuncMatch("MI_IMPL_DIVP_StartChn") ||
		    MI_DEVICE_IsDebugFileMatch(MI_DIVP_IMPL_C_FILE))
			MI_SYS_LOG_IMPL_PrintLog("\033[1;31m[MI ERR ]: %s[%d]: DivpChn is invalid! DivpChn = %u.\n\033[0m",
						 "MI_IMPL_DIVP_StartChn", 0xb15, chn);
		return 0xa00c2002;
	}

	if (MI_DEVICE_GetDebugLevel() > 3 ||
	    MI_DEVICE_IsDebugFuncMatch("MI_IMPL_DIVP_StartChn") ||
	    MI_DEVICE_IsDebugFileMatch(MI_DIVP_IMPL_C_FILE))
		MI_SYS_LOG_IMPL_PrintLog("\033[1;36m>>>%s[%d] \nDivpChn = %d.\n\033[0m",
					 "MI_IMPL_DIVP_StartChn", 0xb16, chn);

	entry = ((u8 *)((char *)mi_divp_bss + 0x210)) + chn * 0x120;
	if (*(u32 *)(entry + 0x28) == 0xff || !((u8 *)((char *)mi_divp_bss + 0x210))[0x8])
		return 0xa00c2005;
	if (!*(u8 *)(entry + 0x1a)) {
		*(u32 *)(entry + 0x34) = 2;
		mi_sys_EnableOutputPort(*(void **)(((u8 *)((char *)mi_divp_bss + 0x210)) + 0xc), chn, 0, 0);
		mi_sys_EnableInputPort(*(void **)(((u8 *)((char *)mi_divp_bss + 0x210)) + 0xc), chn, 0, 0);
		mi_sys_EnableChannel(*(void **)(((u8 *)((char *)mi_divp_bss + 0x210)) + 0xc), chn);
		*(u32 *)(entry + 0x118) = 0;
		*(u8 *)(entry + 0x1a) = 1;
	}

	if (MI_DEVICE_GetDebugLevel() > 3 ||
	    MI_DEVICE_IsDebugFuncMatch("MI_IMPL_DIVP_StartChn") ||
	    MI_DEVICE_IsDebugFileMatch(MI_DIVP_IMPL_C_FILE))
		MI_SYS_LOG_IMPL_PrintLog("\033[1;36m<<<%s[%d] \n\033[0m",
					 "MI_IMPL_DIVP_StartChn", 0xb24);
	return 0;
}

/*
 * Vendor bug, fixed: the channel id was not range checked here.
 *
 * Both waits give up after a time limit and the channel is disabled anyway.
 */
int MI_IMPL_DIVP_StopChn(int chn)
{
	u8 *entry;
	int wait;

	if (MI_DEVICE_GetDebugLevel() > 3 ||
	    MI_DEVICE_IsDebugFuncMatch("MI_IMPL_DIVP_StopChn") ||
	    MI_DEVICE_IsDebugFileMatch(MI_DIVP_IMPL_C_FILE))
		MI_SYS_LOG_IMPL_PrintLog("\033[1;36m>>>%s[%d] \n\033[0m",
					 "MI_IMPL_DIVP_StopChn", 0xb2d);

	if ((u32)chn > 6)
		return 0xa00c2002;
	entry = ((u8 *)((char *)mi_divp_bss + 0x210)) + chn * 0x120;
	if (*(u8 *)(entry + 0x1a) == 1) {
		if (*(u32 *)(entry + 0x34) <= 2) {
			*(u32 *)(entry + 0x34) = 3;
		} else {
			if (MI_DEVICE_GetDebugLevel() > 4 ||
			    MI_DEVICE_IsDebugFuncMatch("MI_IMPL_DIVP_StopChn") ||
			    MI_DEVICE_IsDebugFileMatch(MI_DIVP_IMPL_C_FILE))
				MI_SYS_LOG_IMPL_PrintLog("\033[1;32m[MI INFO]:%s[%d]: channel has been stopped. eStatus = %u.\n\033[0m",
							 "MI_IMPL_DIVP_StopChn", 0xb39,
							 *(u32 *)(entry + 0x34));
		}

		wait = 10;
		do {
			if (*(u32 *)(entry + 0x118) == 1)
				break;
			msleep(20);
		} while (--wait);

		wait = 51;
		while (atomic_read((atomic_t *)(entry + 0x10c)) != 0) {
			if (--wait == 0) {
				if (MI_DEVICE_GetDebugLevel() > 1 ||
				    MI_DEVICE_IsDebugFuncMatch("MI_IMPL_DIVP_StopChn") ||
				    MI_DEVICE_IsDebugFileMatch(MI_DIVP_IMPL_C_FILE))
					MI_SYS_LOG_IMPL_PrintLog("\033[1;33m[MI WRN ]: %s[%d]: try 50, mhal not return buffer\n\033[0m",
								 "MI_IMPL_DIVP_StopChn", 0xb53);
				break;
			}
			msleep(20);
		}

		mi_sys_DisableChannel(*(void **)(((u8 *)((char *)mi_divp_bss + 0x210)) + 0xc), chn);
		mi_sys_DisableOutputPort(*(void **)(((u8 *)((char *)mi_divp_bss + 0x210)) + 0xc), chn, 0, 0);
		mi_sys_DisableInputPort(*(void **)(((u8 *)((char *)mi_divp_bss + 0x210)) + 0xc), chn, 0, 0);
		*(u8 *)(entry + 0x1a) = 0;
	}

	if (MI_DEVICE_GetDebugLevel() > 3 ||
	    MI_DEVICE_IsDebugFuncMatch("MI_IMPL_DIVP_StopChn") ||
	    MI_DEVICE_IsDebugFileMatch(MI_DIVP_IMPL_C_FILE))
		MI_SYS_LOG_IMPL_PrintLog("\033[1;36m<<<%s[%d] \n\033[0m",
					 "MI_IMPL_DIVP_StopChn", 0xb64);
	return 0;
}

/* Device teardown. Always returns 0; failures are only logged. */
int mi_divp_DeInit(void)
{
	u32 irq = 0;
	u32 caps = 0;
	int ret;
	int i;

	if (!((u8 *)((char *)mi_divp_bss + 0x210))[0x8]) {
		if (MI_DEVICE_GetDebugLevel() > 1 ||
		    MI_DEVICE_IsDebugFuncMatch("_MI_DIVP_DestroyDevice") ||
		    MI_DEVICE_IsDebugFileMatch(MI_DIVP_IMPL_C_FILE))
			MI_SYS_LOG_IMPL_PrintLog("\033[1;33m[MI WRN ]: %s[%d]: Already deinit\n\033[0m",
						 "_MI_DIVP_DestroyDevice",
						 0x9d4);
		return 0;
	}

	for (i = 0; i < 7; i++) {
		if (*(u32 *)(((u8 *)((char *)mi_divp_bss + 0x210)) + i * 0x120 + 0x28) == 0xff)
			continue;

		MI_IMPL_DIVP_StopChn(i);
		ret = MI_IMPL_DIVP_DestroyChn(i);
		if (MI_DEVICE_GetDebugLevel() != 0 ||
		    MI_DEVICE_IsDebugFuncMatch("_MI_DIVP_DestroyDevice") ||
		    MI_DEVICE_IsDebugFileMatch(MI_DIVP_IMPL_C_FILE))
			MI_SYS_LOG_IMPL_PrintLog("\033[1;31m[MI ERR ]: %s[%d]:  Force destroying channel %u ---%s.\n\033[0m",
						 "_MI_DIVP_DestroyDevice",
						 0x9e1, i,
						 ret == 0 ? "success" : "failed");
	}

	MHAL_DIVP_EnableFrameDoneIsr(0);
	MHAL_DIVP_GetIrqNum(&irq);
	free_irq(irq, ((u8 *)((char *)mi_divp_bss + 0x210)) + 0x8);

	ret = mi_sys_UnRegisterDev(*(void **)(((u8 *)((char *)mi_divp_bss + 0x210)) + 0xc));
	if (ret) {
		if (MI_DEVICE_GetDebugLevel() != 0 ||
		    MI_DEVICE_IsDebugFuncMatch("_MI_DIVP_DestroyDevice") ||
		    MI_DEVICE_IsDebugFileMatch(MI_DIVP_IMPL_C_FILE))
			MI_SYS_LOG_IMPL_PrintLog("\033[1;31m[MI ERR ]: %s[%d]: mi_sys_UnRegisterDev :d%d %X\n\033[0m",
						 "_MI_DIVP_DestroyDevice",
						 0x9ee, 0, ret);
	}

	if (MHAL_DIVP_GetChipCapbility(0, &caps) == 0 && (caps & 1)) {
		if (MHAL_DIVP_DeInit(0)) {
			if (MI_DEVICE_GetDebugLevel() != 0 ||
			    MI_DEVICE_IsDebugFuncMatch("_MI_DIVP_DestroyDevice") ||
			    MI_DEVICE_IsDebugFileMatch(MI_DIVP_IMPL_C_FILE))
				MI_SYS_LOG_IMPL_PrintLog("\033[1;31m[MI ERR ]: %s[%d]: deinit channel %u fail! \n\033[0m",
							 "_MI_DIVP_DestroyDevice",
							 0x9f9, 0);
		}
	} else {
		if (MI_DEVICE_GetDebugLevel() != 0 ||
		    MI_DEVICE_IsDebugFuncMatch("_MI_DIVP_DestroyDevice") ||
		    MI_DEVICE_IsDebugFileMatch(MI_DIVP_IMPL_C_FILE))
			MI_SYS_LOG_IMPL_PrintLog("\033[1;31m[MI ERR ]: %s[%d]: u32DivpCaps = 0x%x, u32Index = %u. \n\033[0m",
						 "_MI_DIVP_DestroyDevice",
						 0x9fe, caps, 0);
	}

	((u8 *)((char *)mi_divp_bss + 0x210))[0x8] = 0;
	*(u32 *)(((u8 *)((char *)mi_divp_bss + 0x210)) + 0x88c) = 0;
	*(u32 *)(((u8 *)((char *)mi_divp_bss + 0x210)) + 0x890) = 0;
	return 0;
}

int MI_IMPL_DIVP_RefreshChn(u32 divp_chn)
{
	if (MI_DEVICE_GetDebugLevel() > 3 ||
	    MI_DEVICE_IsDebugFuncMatch("MI_IMPL_DIVP_RefreshChn") ||
	    MI_DEVICE_IsDebugFileMatch(MI_DIVP_SRC))
		MI_SYS_LOG_IMPL_PrintLog("\033[1;36m>>>%s[%d] \n\033[0m",
					 "MI_IMPL_DIVP_RefreshChn", 0xb6a);

	if (MI_DEVICE_GetDebugLevel() > 3 ||
	    MI_DEVICE_IsDebugFuncMatch("MI_IMPL_DIVP_RefreshChn") ||
	    MI_DEVICE_IsDebugFileMatch(MI_DIVP_SRC))
		MI_SYS_LOG_IMPL_PrintLog("\033[1;36m>>>%s[%d] \nDivpChn = %u. \n\033[0m",
					 "MI_IMPL_DIVP_RefreshChn", 0xb6b, divp_chn);

	if (MI_DEVICE_GetDebugLevel() > 3 ||
	    MI_DEVICE_IsDebugFuncMatch("MI_IMPL_DIVP_RefreshChn") ||
	    MI_DEVICE_IsDebugFileMatch(MI_DIVP_SRC))
		MI_SYS_LOG_IMPL_PrintLog("\033[1;36m<<<%s[%d] \n\033[0m",
					 "MI_IMPL_DIVP_RefreshChn", 0xb6d);

	return 0;
}

/*
 * attr is width, height, pixel format, compress mode. When the channel rotates,
 * width and height are rounded up to 32 in the caller's buffer. The rotate type
 * is read without the semaphore.
 */
int MI_IMPL_DIVP_SetOutputPortAttr(u32 chn, u32 *attr)
{
	struct semaphore *sem;
	int ret;

	if (chn >= 7) {
		if (MI_DEVICE_GetDebugLevel() != 0 ||
		    MI_DEVICE_IsDebugFuncMatch("MI_IMPL_DIVP_SetOutputPortAttr") ||
		    MI_DEVICE_IsDebugFileMatch(MI_DIVP_IMPL_C_FILE))
			MI_SYS_LOG_IMPL_PrintLog("\033[1;31m[MI ERR ]: %s[%d]: DivpChn is invalid! DivpChn = %u.\n\033[0m",
							 "MI_IMPL_DIVP_SetOutputPortAttr", 2938,
							 chn);
		return 0xa00c2002;
	}

	if (!attr) {
		if (MI_DEVICE_GetDebugLevel() != 0 ||
		    MI_DEVICE_IsDebugFuncMatch("MI_IMPL_DIVP_SetOutputPortAttr") ||
		    MI_DEVICE_IsDebugFileMatch(MI_DIVP_IMPL_C_FILE))
			MI_SYS_LOG_IMPL_PrintLog("\033[1;31m[MI ERR ]: %s[%d]: Invalid parameter! NULL pointer.\n\033[0m",
							 "MI_IMPL_DIVP_SetOutputPortAttr", 2939);
		return 0xa00c2006;
	}

	if (MI_DEVICE_GetDebugLevel() > 3 ||
	    MI_DEVICE_IsDebugFuncMatch("MI_IMPL_DIVP_SetOutputPortAttr") ||
	    MI_DEVICE_IsDebugFileMatch(MI_DIVP_IMPL_C_FILE))
		MI_SYS_LOG_IMPL_PrintLog("\033[1;36m>>>%s[%d] \nDivpChn = %d. port Width = %u, Height = %u, pixelformat = %u, eCompressMode = %d.\n\033[0m",
						 "MI_IMPL_DIVP_SetOutputPortAttr", 2941,
						 chn,
						 attr[0],
						 attr[1],
						 attr[2],
						 attr[3]);

	if (attr[0] <= 0x1000 && attr[0] > 0x7f &&
	    attr[1] - 0x40 <= 0xfc0 &&
	    (attr[2] <= 2 || attr[2] - 11 <= 1 || attr[2] == 4) &&
	    attr[3] == 0) {
		if (*(u32 *)(((u8 *)((char *)mi_divp_bss + 0x210)) + chn * 0x120 + 0x48) != 0) {
			attr[0] = (attr[0] + 31) & ~31;
			attr[1] = (attr[1] + 31) & ~31;
		}

		sem = (struct semaphore *)(((u8 *)((char *)mi_divp_bss + 0x210)) + 0x894 + chn * 0x1c);
		down(sem);
		memcpy(((u8 *)((char *)mi_divp_bss + 0x210)) + chn * 0x120 + 0x98, attr, 0x10);
		up(sem);
		ret = 0;
	} else {
		if (MI_DEVICE_GetDebugLevel() != 0 ||
		    MI_DEVICE_IsDebugFuncMatch("MI_IMPL_DIVP_SetOutputPortAttr") ||
		    MI_DEVICE_IsDebugFileMatch(MI_DIVP_IMPL_C_FILE))
			MI_SYS_LOG_IMPL_PrintLog("\033[1;31m<<<%s[%d]  invalid output port attribute!!\n\033[0m",
							 "MI_IMPL_DIVP_SetOutputPortAttr", 2959);
		ret = 0xa00c2003;
	}

	if (MI_DEVICE_GetDebugLevel() > 3 ||
	    MI_DEVICE_IsDebugFuncMatch("MI_IMPL_DIVP_SetOutputPortAttr") ||
	    MI_DEVICE_IsDebugFileMatch(MI_DIVP_IMPL_C_FILE))
		MI_SYS_LOG_IMPL_PrintLog("\033[1;36m<<<%s[%d] \nDivpChn = %d. port Width = %u, Height = %u, pixelformat = %u, eCompressMode = %d.\n\033[0m",
						 "MI_IMPL_DIVP_SetOutputPortAttr", 2984,
						 chn,
						 *(u32 *)(((u8 *)((char *)mi_divp_bss + 0x210)) + chn * 0x120 + 0x98),
						 *(u32 *)(((u8 *)((char *)mi_divp_bss + 0x210)) + chn * 0x120 + 0x9c),
						 *(u32 *)(((u8 *)((char *)mi_divp_bss + 0x210)) + chn * 0x120 + 0xa0),
						 *(u32 *)(((u8 *)((char *)mi_divp_bss + 0x210)) + chn * 0x120 + 0xa4));

	if (MI_DEVICE_GetDebugLevel() > 3 ||
	    MI_DEVICE_IsDebugFuncMatch("MI_IMPL_DIVP_SetOutputPortAttr") ||
	    MI_DEVICE_IsDebugFileMatch(MI_DIVP_IMPL_C_FILE))
		MI_SYS_LOG_IMPL_PrintLog("\033[1;36m<<<%s[%d] \ns32Ret = 0x%x.\n\033[0m",
						 "MI_IMPL_DIVP_SetOutputPortAttr", 2985,
						 ret);

	return ret;
}

int MI_IMPL_DIVP_GetOutputPortAttr(u32 chn, u32 *attr)
{
	struct semaphore *sem;

	if (chn >= 7) {
		if (MI_DEVICE_GetDebugLevel() != 0 ||
		    MI_DEVICE_IsDebugFuncMatch("MI_IMPL_DIVP_GetOutputPortAttr") ||
		    MI_DEVICE_IsDebugFileMatch(MI_DIVP_IMPL_C_FILE))
			MI_SYS_LOG_IMPL_PrintLog("\033[1;31m[MI ERR ]: %s[%d]: DivpChn is invalid! DivpChn = %u.\n\033[0m",
							 "MI_IMPL_DIVP_GetOutputPortAttr", 2996,
							 chn);
		return 0xa00c2002;
	}

	if (!attr) {
		if (MI_DEVICE_GetDebugLevel() != 0 ||
		    MI_DEVICE_IsDebugFuncMatch("MI_IMPL_DIVP_GetOutputPortAttr") ||
		    MI_DEVICE_IsDebugFileMatch(MI_DIVP_IMPL_C_FILE))
			MI_SYS_LOG_IMPL_PrintLog("\033[1;31m[MI ERR ]: %s[%d]: Invalid parameter! NULL pointer.\n\033[0m",
							 "MI_IMPL_DIVP_GetOutputPortAttr", 2997);
		return 0xa00c2006;
	}

	if (MI_DEVICE_GetDebugLevel() > 3 ||
	    MI_DEVICE_IsDebugFuncMatch("MI_IMPL_DIVP_GetOutputPortAttr") ||
	    MI_DEVICE_IsDebugFileMatch(MI_DIVP_IMPL_C_FILE))
		MI_SYS_LOG_IMPL_PrintLog("\033[1;36m>>>%s[%d] \nchn%d\n\033[0m",
						 "MI_IMPL_DIVP_GetOutputPortAttr", 2998,
						 chn);

	sem = (struct semaphore *)(((u8 *)((char *)mi_divp_bss + 0x210)) + 0x894 + chn * 0x1c);
	down(sem);
	memcpy(attr, ((u8 *)((char *)mi_divp_bss + 0x210)) + chn * 0x120 + 0x98, 0x10);
	up(sem);

	if (MI_DEVICE_GetDebugLevel() > 3 ||
	    MI_DEVICE_IsDebugFuncMatch("MI_IMPL_DIVP_GetOutputPortAttr") ||
	    MI_DEVICE_IsDebugFileMatch(MI_DIVP_IMPL_C_FILE))
		MI_SYS_LOG_IMPL_PrintLog("\033[1;36m<<<%s[%d] \nDivpChn = %d. port Width = %u, Height = %u, pixelformat = %u, eCompressMode = %d, s32Ret = 0x%x\n\033[0m",
						 "MI_IMPL_DIVP_GetOutputPortAttr", 3008,
						 chn,
						 attr[0],
						 attr[1],
						 attr[2],
						 attr[3],
						 0);

	return 0;
}

/* No result of proc_mkdir() or proc_create_data() is checked. */
int __init init_module(void)
{
	struct proc_dir_entry **dir =
		(struct proc_dir_entry **)(((u8 *)((char *)&mi_divp_data + 0x0)) + 0x54);

	INIT_LIST_HEAD((struct list_head *)((u8 *)((char *)&mi_divp_data + 0x4c)));

	*dir = proc_mkdir("mi_divp",
			  (struct proc_dir_entry *)MI_DEVICE_GetProcModuleDir());
	(*(struct proc_dir_entry * *)((char *)mi_divp_bss + 0x200)) = proc_create_data("debug_level", 0640, *dir,
				      &mi_device_number_ops,
				      ((u8 *)((char *)&mi_divp_data + 0x0)) + 0x48);
	(*(struct proc_dir_entry * *)((char *)mi_divp_bss + 0x204)) = proc_create_data("debug_file", 0640, *dir,
				      &mi_device_debug_file_ops, ((char *)((char *)mi_divp_bss + 0x0)));
	(*(struct proc_dir_entry * *)((char *)mi_divp_bss + 0x208)) = proc_create_data("debug_func", 0640, *dir,
				      &mi_device_debug_func_ops, ((char *)((char *)mi_divp_bss + 0x100)));
	(*(struct proc_dir_entry * *)((char *)mi_divp_bss + 0x20c)) = proc_create_data("module_version_file", 0640, *dir,
				      &mi_device_version_ops,
				      "Sigmastar Module version: project_commit.e95b2e40 sdk_commit.7b7bb9706 build_time.20200730094011");

	MI_COMMON_Print("module [%s] init\n", "divp");

	return MI_DEVICE_Register((struct mi_device *)((u8 *)((char *)&mi_divp_data + 0x4c)));
}

void __exit cleanup_module(void)
{
	proc_remove((*(struct proc_dir_entry * *)((char *)mi_divp_bss + 0x200)));
	proc_remove((*(struct proc_dir_entry * *)((char *)mi_divp_bss + 0x204)));
	proc_remove((*(struct proc_dir_entry * *)((char *)mi_divp_bss + 0x208)));
	proc_remove((*(struct proc_dir_entry * *)((char *)mi_divp_bss + 0x20c)));
	proc_remove(*(struct proc_dir_entry **)(((u8 *)((char *)&mi_divp_data + 0x0)) + 0x54));
	MI_DEVICE_Unregister((struct mi_device *)((u8 *)((char *)&mi_divp_data + 0x4c)));
}

module_param_string(debug_func, (char *)mi_divp_bss + 0x100, 256, 0644);
module_param_string(debug_file, (char *)mi_divp_bss, 256, 0644);
module_param_named(debug_level, mi_divp_data.debug_level, uint, 0644);
module_param_named(thread_priority, *(int *)(mi_divp_bss + 0xb80), int, 0644);
MODULE_PARM_DESC(thread_priority, "set divp work thread priority");

MODULE_LICENSE("GPL v2");
MODULE_AUTHOR("colin.hu <colin.hu@sigmastar.com.cn>");
