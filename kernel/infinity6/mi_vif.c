// SPDX-License-Identifier: GPL-2.0
/*
 * mi_vif.ko for SigmaStar infinity6 (SSC323, SSC325), rebuilt from SigmaStar's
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
#include <linux/io.h>
#include <linux/ioctl.h>
#include <linux/jiffies.h>
#include <linux/ktime.h>
#include <linux/list.h>
#include <linux/mutex.h>
#include <linux/printk.h>
#include <linux/proc_fs.h>
#include <linux/stddef.h>
#include <linux/string.h>
#include <linux/time.h>
#include <linux/types.h>
#include <linux/uaccess.h>
#include <linux/vmalloc.h>
#include <linux/module.h>
#include <linux/moduleparam.h>

#include "mi_common.h"

struct mi_device;

#define MI_VIF_IOC_SET_DEV_ATTR	_IOW('i', 0, u32[13])
#define MI_VIF_IOC_ENABLE_DEV	_IOW('i', 2, u32)
#define MI_VIF_IOC_DISABLE_DEV	_IOW('i', 3, u32)
#define MI_VIF_IOC_SET_CHN_PORT_ATTR	_IOW('i', 4, u32[10])
#define MI_VIF_IOC_ENABLE_CHN_PORT	_IOW('i', 6, u32[2])
#define MI_VIF_IOC_DISABLE_CHN_PORT	_IOW('i', 7, u32[2])
#define MI_VIF_IOC_SET_DEV2SNR_PAD_MUX	_IOW('i', 9, u32[2])
#define MI_VIF_IOC_GET_DEV_ATTR	_IOWR('i', 1, u32[13])
#define MI_VIF_IOC_GET_CHN_PORT_ATTR	_IOWR('i', 5, u32[10])
#define MI_VIF_IOC_QUERY	_IOW('i', 8, u32[9])
#define MI_VIF_IMPL_C_FILE "/home/zhiyong.fan/work/alkaid/I6/develop_i6_ipc_Macaron-ALPHA023-0531/sdk/interface/src/vif/../../../impl/vif/mi_vif_impl.c"

/*
 * Procfs dump callback for the input ports: prints nothing and returns 0.
 *
 * The parameters follow the other dump callbacks (print function and its
 * handle). The binary only spills r0/r1 to the stack, which suggests the two
 * are really one 8-byte struct passed by value.
 */
typedef int (*mi_vif_dump_fn)(void *, void *, const char *, ...);

extern int MHal_VIF_ChnDisable(u32 vif_chn);
extern int MHal_VIF_ChnEnable(u32 vif_chn);
extern int MHal_VIF_ChnQuery(u32 vif_chn, u32 *stat);
extern int MHal_VIF_ChnSetConfig(u32 vif_chn, u32 *cfg);
extern int MHal_VIF_Deinit(void);
extern int MHal_VIF_DequeueFrameBuffer(u32 vif_chn, u32 port, void *buf);
extern int MHal_VIF_DevDisable(u32 dev);
extern int MHal_VIF_DevEnable(u32 dev);
extern int MHal_VIF_DevSetConfig(u32 dev, u32 *attr, void *alloc_ops);
extern int MHal_VIF_Init(void);
extern int MHal_VIF_InputMask(u32 vif_chn, u32 mask);
extern int MHal_VIF_SetVIFDev2SensorPadMux(void *map, u32 count);
extern int MHal_VIF_StopMCU(void);
extern int MHal_VIF_SubChnDisable(u32 vif_chn);
extern int MHal_VIF_SubChnEnable(u32 vif_chn);
extern int MHal_VIF_SubChnQuery(u32 vif_chn, u32 *stat);
extern int MHal_VIF_SubChnSetConfig(u32 vif_chn, u32 *cfg);
extern int MI_COMMON_Print(const char *fmt, ...);
extern struct proc_dir_entry *MI_COMMON_RealGetSelfDir(struct proc_dir_entry *dir);
extern void MI_SYS_LOG_IMPL_PrintLog(const char *fmt, ...);
extern int MHal_VIF_RegisterEventCallback(u32 dev, u32 arg2, void (*cb)(u32, u32, u32, u8 *), u32 arg4, void *priv);
extern int mi_sys_DisableOutputPort(void *hMiSys, u32 chn, u32 port, u32 arg4);
extern int mi_sys_EnableChannel(void *hMiSys, u32 chn);
extern int mi_sys_EnableOutputPort(void *hMiSys, u32 chn, u32 port, u32 arg4);
extern void mi_sys_NotifyWakeupISREvent(u32, u32, ...);
extern int mi_sys_PrivateDevChnHeapAlloc(u32, u32, u32, const char *, ...);
extern int mi_sys_PrivateDevChnHeapFree(u32, u32, u32, u32, ...);
extern void *mi_sys_RegisterDev(void *dev_info, void *arg1, void *proc_ops, struct proc_dir_entry *dir);
extern int mi_sys_UnRegisterDev(void *handle);
extern int mi_sys_UnVmap(void *pVirtAddr, u32 arg2, u32 arg3, ...);
extern int mi_sys_VFlushInvCache(void *pVirtAddr, u32 arg2, u32 arg3, ...);
extern void *mi_sys_Vmap(u64 phyAddr, u32 u32Size, u32 bCache);

int MI_VIF_SetDevAttr(u32 dev, const u32 *attr);
int MI_VIF_EnableDev(u32 dev);
int MI_VIF_DisableDev(u32 dev);
int MI_VIF_SetChnPortAttr(u32 chn, u32 port, const u32 *attr);
int MI_VIF_EnableChnPort(u32 chn, u32 port);
int MI_VIF_DisableChnPort(u32 chn, u32 port);
int MI_VIF_SetDev2SnrPadMux(void *info, u8 count);
int MI_VIF_GetDevAttr(u32 dev, void *attr);
int MI_VIF_GetChnPortAttr(u32 chn, u32 port, void *attr);
int MI_VIF_Query(u32 chn, u32 port, void *stat);
int MI_VIF_IOCTL_SetDev2SnrPadMux(void *ctx, void *payload);
int MI_VIF_IOCTL_Query(void *ctx, void *payload);
int MI_VIF_IOCTL_DisableChnPort(void *ctx, void *payload);
int MI_VIF_IOCTL_EnableChnPort(void *ctx, void *payload);
int MI_VIF_IOCTL_GetChnPortAttr(void *ctx, void *payload);
int MI_VIF_IOCTL_SetChnPortAttr(void *ctx, void *payload);
int MI_VIF_IOCTL_DisableDev(void *ctx, void *payload);
int MI_VIF_IOCTL_EnableDev(void *ctx, void *payload);
int MI_VIF_IOCTL_GetDevAttr(void *ctx, void *payload);
int MI_VIF_IOCTL_SetDevAttr(void *ctx, void *payload);
void mi_vif_process_exit(void *client);
void mi_vif_process_init(u32 *client, u32 arg2, u32 arg3, u32 arg4);
u32 MI_DEVICE_WrapperFunction(u8 arg1);
u32 MI_DEVICE_GetDebugLevel(void);
bool MI_DEVICE_IsDebugFileMatch(char *file_name);
bool MI_DEVICE_IsDebugFuncMatch(char *func_name);
struct mi_device *MI_DEVICE_Instance(void);
struct proc_dir_entry *MI_DEVICE_GetSelfDir(void);
int _MI_VIF_OnBindInputPort(void);
int _MI_VIF_OnUnBindInputPort(void);
int _MI_VIF_OnBindOutputPort(void);
int _MI_VIF_OnUnBindOutputPort(void);
int _MI_VIF_OnDumpInputPortAttr(mi_vif_dump_fn print, void *arg2);
int _MI_VIF_OnHelp(mi_vif_dump_fn print, void *arg2);
bool _MI_VIF_CheckOutputTaskStatusDev(u32 arg1, u8 *arg2, u32 arg3, u8 *arg4);
int _MI_VIF_EnqueueOutputTaskDev(u32 arg1, u8 *arg2, u8 *dev);
int _MI_VIF_OnDumpDevAttr(mi_vif_dump_fn print, void *arg2);
int _MI_VIF_OnDumpOutPortAttr(mi_vif_dump_fn print, void *arg2);
void _MI_VIF_DumpRegBank(mi_vif_dump_fn print, void *arg2, u32 bank);
int _MI_VIF_OnDumpChannelAttr(mi_vif_dump_fn print, void *arg2);
void *_MI_VIF_IMPL_MiSysMap(u64 phyAddr, u32 u32Size, u32 bCache);
int _MI_VIF_IMPL_MiSysFree(u32 arg1, u32 arg2, u32 arg3, u32 arg4);
int _MI_VIF_OnPollingAsyncOutputTaskConfigDev(u32 arg1, u8 *arg2, u32 arg3, u8 *dev);
int _MI_VIF_DequeueOutputTaskDev(u32 arg1, u32 *arg2, u8 *dev);
void _MI_ISR_FrameEndCallback(u32 arg1, u32 cb_type, u32 arg3, u8 *arg4);
void _MI_ISR_FrameStartCallback(u32 arg1, u32 cb_type, u32 arg3, u8 *arg4);
int _MI_VIF_BarrierOutputTaskDev(u32 arg1, u32 arg2, u8 *base, u32 arg4);
void _MI_ISR_FrameLineCountCallback(u32 arg1, u32 cb_type, u32 arg3, u8 *arg4);
int _MI_VIF_OnGetOutputPortBindCapability(u32 arg1, void *arg2, void *arg3, void *pstPortBindCaps);
void _MI_VIF_FlushPortBuffer(int vif_chn, int port);
int _MI_VIF_IMPL_MiSysFlashCache(void *pVirtAddr, u32 arg2, u32 arg3);
int _MI_VIF_IMPL_MiSysUnMap(void *pVirtAddr, u32 arg2, u32 arg3);
int _MI_VIF_IMPL_MiSysAlloc(const char *arg1, u32 arg2, u32 phyAddr, u32 arg4);
int _MI_VIF_CreateDevice(void);
int _mi_vif_CheckDevAttr(u32 *attr);
int _mi_vif_CheckChnPortAttr(u32 arg0, u32 port, u32 *attr);
int MI_VIF_IMPL_Init(void);
int MI_VIF_IMPL_SetDevAttr(u32 dev, u32 *attr);
int MI_VIF_IMPL_GetDevAttr(u32 dev, u32 *attr);
int MI_VIF_IMPL_EnableDev(u32 dev);
int MI_VIF_IMPL_DisableDev(u32 dev);
int MI_VIF_IMPL_SetChnPortAttr(u32 chn, u32 port, u32 *attr);
int MI_VIF_IMPL_GetChnPortAttr(u32 arg0, u32 arg1, u32 *arg2);
int MI_VIF_IMPL_EnableChnPort(u32 chn, u32 port);
int MI_VIF_IMPL_DisableChnPort(u32 chn, u32 port);
int MI_VIF_IMPL_DeInit(void);
int MI_VIF_IMPL_Query(u32 arg0, int arg1, u8 *arg2);
int MI_VIF_IMPL_SetDev2SnrPadMux(u32 info, u8 count);
int __init init_module(void);
void __exit cleanup_module(void);

static u8 mi_vif_bss[0x1721] __aligned(8);

/*
 * The initialised objects, one block so that it keeps the stock .data layout.
 * The device and channel records in .bss have not been typed; the functions
 * reach them at their stock offsets.
 */
static struct {
	struct mutex lock;			/* 0x00 */
	mi_ioctl_fn ioctls[10];			/* 0x24 */
	unsigned int debug_level;		/* 0x4c */
	struct mi_device dev;			/* 0x50 */
} mi_vif_data = {
	.lock = __MUTEX_INITIALIZER(mi_vif_data.lock),
	.ioctls = {
		(mi_ioctl_fn)MI_VIF_IOCTL_SetDevAttr,
		(mi_ioctl_fn)MI_VIF_IOCTL_GetDevAttr,
		(mi_ioctl_fn)MI_VIF_IOCTL_EnableDev,
		(mi_ioctl_fn)MI_VIF_IOCTL_DisableDev,
		(mi_ioctl_fn)MI_VIF_IOCTL_SetChnPortAttr,
		(mi_ioctl_fn)MI_VIF_IOCTL_GetChnPortAttr,
		(mi_ioctl_fn)MI_VIF_IOCTL_EnableChnPort,
		(mi_ioctl_fn)MI_VIF_IOCTL_DisableChnPort,
		(mi_ioctl_fn)MI_VIF_IOCTL_Query,
		(mi_ioctl_fn)MI_VIF_IOCTL_SetDev2SnrPadMux,
	},
	.debug_level = 2,
	.dev = {
		.name = "vif",
		.ioctls = mi_vif_data.ioctls,
		.nr_ioctls = 10,
		.open = (void (*)(void *))mi_vif_process_init,
		.release = (void (*)(void *))mi_vif_process_exit,
	},
};

_Static_assert(offsetof(typeof(mi_vif_data), dev) == 0x50, "dev");
_Static_assert(sizeof(mi_vif_data) == 0x78, "data");

/*
 * Set the attributes of a VIF device. Payload: { dev, 48 bytes of attributes }.
 *
 * MI_DEVICE_WrapperFunction() picks the handler by command number. The handler
 * leaves the mutex it locked in ctx[2], and it is released here.
 */
int MI_VIF_SetDevAttr(u32 dev, const u32 *attr)
{
	void *ctx[4];
	u32 payload[13];
	int (*handler)(void *ctx, void *payload);
	int ret;

	memset(payload, 0, sizeof(payload));
	payload[0] = dev;
	memcpy(&payload[1], attr, sizeof(payload) - sizeof(u32));
	memset(ctx, 0, sizeof(ctx));
	handler = (int (*)(void *, void *))MI_DEVICE_WrapperFunction((u8)_IOC_NR(MI_VIF_IOC_SET_DEV_ATTR));
	ret = handler(ctx, payload);
	if (ctx[2])
		mutex_unlock(ctx[2]);
	return ret;
}

EXPORT_SYMBOL(MI_VIF_SetDevAttr);

/*
 * Enable a VIF device.
 *
 * MI_DEVICE_WrapperFunction() picks the handler by command number. The handler
 * leaves the mutex it locked in ctx[2], and it is released here.
 */
int MI_VIF_EnableDev(u32 dev)
{
	void *ctx[4];
	u32 payload;
	int (*handler)(void *ctx, void *payload);
	int ret;

	payload = dev;
	memset(ctx, 0, sizeof(ctx));
	handler = (int (*)(void *, void *))MI_DEVICE_WrapperFunction((u8)_IOC_NR(MI_VIF_IOC_ENABLE_DEV));
	ret = handler(ctx, &payload);
	if (ctx[2])
		mutex_unlock(ctx[2]);
	return ret;
}

EXPORT_SYMBOL(MI_VIF_EnableDev);

/*
 * Disable a VIF device.
 *
 * MI_DEVICE_WrapperFunction() picks the handler by command number. The handler
 * leaves the mutex it locked in ctx[2], and it is released here.
 */
int MI_VIF_DisableDev(u32 dev)
{
	void *ctx[4];
	u32 payload;
	int (*handler)(void *ctx, void *payload);
	int ret;

	payload = dev;
	memset(ctx, 0, sizeof(ctx));
	handler = (int (*)(void *, void *))MI_DEVICE_WrapperFunction((u8)_IOC_NR(MI_VIF_IOC_DISABLE_DEV));
	ret = handler(ctx, &payload);
	if (ctx[2])
		mutex_unlock(ctx[2]);
	return ret;
}

EXPORT_SYMBOL(MI_VIF_DisableDev);

/*
 * Set the attributes of a VIF channel port. Payload: { chn, port, 32 bytes of
 * attributes }.
 *
 * MI_DEVICE_WrapperFunction() picks the handler by command number. The handler
 * leaves the mutex it locked in ctx[2], and it is released here.
 */
int MI_VIF_SetChnPortAttr(u32 chn, u32 port, const u32 *attr)
{
	void *ctx[4];
	u32 payload[10];
	int (*handler)(void *ctx, void *payload);
	int ret;

	memset(payload, 0, sizeof(payload));
	payload[0] = chn;
	payload[1] = port;
	memcpy(&payload[2], attr, sizeof(payload) - 2 * sizeof(u32));
	memset(ctx, 0, sizeof(ctx));
	handler = (int (*)(void *, void *))MI_DEVICE_WrapperFunction((u8)_IOC_NR(MI_VIF_IOC_SET_CHN_PORT_ATTR));
	ret = handler(ctx, payload);
	if (ctx[2])
		mutex_unlock(ctx[2]);
	return ret;
}

EXPORT_SYMBOL(MI_VIF_SetChnPortAttr);

/*
 * Enable a port of a VIF channel. Payload: { chn, port }.
 *
 * MI_DEVICE_WrapperFunction() picks the handler by command number. The handler
 * leaves the mutex it locked in ctx[2], and it is released here.
 */
int MI_VIF_EnableChnPort(u32 chn, u32 port)
{
	void *ctx[4];
	u32 payload[2];
	int (*handler)(void *ctx, void *payload);
	int ret;

	memset(payload, 0, sizeof(payload));
	payload[0] = chn;
	payload[1] = port;
	memset(ctx, 0, sizeof(ctx));
	handler = (int (*)(void *, void *))MI_DEVICE_WrapperFunction((u8)_IOC_NR(MI_VIF_IOC_ENABLE_CHN_PORT));
	ret = handler(ctx, payload);
	if (ctx[2])
		mutex_unlock(ctx[2]);
	return ret;
}

EXPORT_SYMBOL(MI_VIF_EnableChnPort);

/*
 * Disable a port of a VIF channel. Payload: { chn, port }.
 *
 * MI_DEVICE_WrapperFunction() picks the handler by command number. The handler
 * leaves the mutex it locked in ctx[2], and it is released here.
 */
int MI_VIF_DisableChnPort(u32 chn, u32 port)
{
	void *ctx[4];
	u32 payload[2];
	int (*handler)(void *ctx, void *payload);
	int ret;

	memset(payload, 0, sizeof(payload));
	payload[0] = chn;
	payload[1] = port;
	memset(ctx, 0, sizeof(ctx));
	handler = (int (*)(void *, void *))MI_DEVICE_WrapperFunction((u8)_IOC_NR(MI_VIF_IOC_DISABLE_CHN_PORT));
	ret = handler(ctx, payload);
	if (ctx[2])
		mutex_unlock(ctx[2]);
	return ret;
}

EXPORT_SYMBOL(MI_VIF_DisableChnPort);

/*
 * Route sensor pads to VIF devices. Payload, 8 bytes: the entry count as a byte
 * at offset 0 and the array pointer at offset 4. The IMPL function copies count
 * entries of 8 bytes from that pointer with copy_from_user().
 *
 * MI_DEVICE_WrapperFunction() picks the handler by command number. The handler
 * leaves the mutex it locked in ctx[2], and it is released here.
 */
int MI_VIF_SetDev2SnrPadMux(void *info, u8 count)
{
	void *ctx[4];
	u32 payload[2];
	int (*handler)(void *ctx, void *payload);
	int ret;

	memset(payload, 0, sizeof(payload));
	*(u8 *)payload = count;
	payload[1] = (u32)info;
	memset(ctx, 0, sizeof(ctx));
	handler = (int (*)(void *, void *))MI_DEVICE_WrapperFunction((u8)_IOC_NR(MI_VIF_IOC_SET_DEV2SNR_PAD_MUX));
	ret = handler(ctx, payload);
	if (ctx[2])
		mutex_unlock(ctx[2]);
	return ret;
}

EXPORT_SYMBOL(MI_VIF_SetDev2SnrPadMux);

/*
 * Get the attributes of a VIF device. Payload: { dev, 48 bytes of attributes }.
 * The attributes are copied out only when the handler returns 0.
 *
 * MI_DEVICE_WrapperFunction() picks the handler by command number. The handler
 * leaves the mutex it locked in ctx[2], and it is released here.
 */
int MI_VIF_GetDevAttr(u32 dev, void *attr)
{
	void *ctx[4];
	u32 payload[13];
	int (*handler)(void *ctx, void *payload);
	int ret;

	memset(payload, 0, sizeof(payload));
	payload[0] = dev;
	memset(ctx, 0, sizeof(ctx));
	handler = (int (*)(void *, void *))MI_DEVICE_WrapperFunction((u8)_IOC_NR(MI_VIF_IOC_GET_DEV_ATTR));
	ret = handler(ctx, payload);
	if (ctx[2])
		mutex_unlock(ctx[2]);
	if (ret == 0)
		memcpy(attr, &payload[1], sizeof(payload) - 1 * sizeof(u32));
	return ret;
}

EXPORT_SYMBOL(MI_VIF_GetDevAttr);

/*
 * Get the attributes of a VIF channel port. Payload: { chn, port, 32 bytes of
 * attributes }. They are copied out only when the handler returns 0.
 *
 * MI_DEVICE_WrapperFunction() picks the handler by command number. The handler
 * leaves the mutex it locked in ctx[2], and it is released here.
 */
int MI_VIF_GetChnPortAttr(u32 chn, u32 port, void *attr)
{
	void *ctx[4];
	u32 payload[10];
	int (*handler)(void *ctx, void *payload);
	int ret;

	memset(payload, 0, sizeof(payload));
	payload[0] = chn;
	payload[1] = port;
	memset(ctx, 0, sizeof(ctx));
	handler = (int (*)(void *, void *))MI_DEVICE_WrapperFunction((u8)_IOC_NR(MI_VIF_IOC_GET_CHN_PORT_ATTR));
	ret = handler(ctx, payload);
	if (ctx[2])
		mutex_unlock(ctx[2]);
	if (ret == 0)
		memcpy(attr, &payload[2], sizeof(payload) - 2 * sizeof(u32));
	return ret;
}

EXPORT_SYMBOL(MI_VIF_GetChnPortAttr);

/*
 * Query the state of a VIF channel port. Payload: { chn, port, 28 bytes of
 * status }. The status is copied out only when the handler returns 0. The
 * command is encoded _IOW although data comes back.
 *
 * MI_DEVICE_WrapperFunction() picks the handler by command number. The handler
 * leaves the mutex it locked in ctx[2], and it is released here.
 */
int MI_VIF_Query(u32 chn, u32 port, void *stat)
{
	void *ctx[4];
	u32 payload[9];
	int (*handler)(void *ctx, void *payload);
	int ret;

	memset(payload, 0, sizeof(payload));
	payload[0] = chn;
	payload[1] = port;
	memset(ctx, 0, sizeof(ctx));
	handler = (int (*)(void *, void *))MI_DEVICE_WrapperFunction((u8)_IOC_NR(MI_VIF_IOC_QUERY));
	ret = handler(ctx, payload);
	if (ctx[2])
		mutex_unlock(ctx[2]);
	if (ret == 0)
		memcpy(stat, &payload[2], sizeof(payload) - 2 * sizeof(u32));
	return ret;
}

EXPORT_SYMBOL(MI_VIF_Query);

/*
 * ioctl handler: the payload holds a byte at offset 0 and a word at offset 4.
 * Both are read before the lock is taken. The module mutex is recorded at
 * ctx+8 for the dispatcher to release. The impl's r0 reaches the return
 * unchanged.
 */
int MI_VIF_IOCTL_SetDev2SnrPadMux(void *ctx, void *payload)
{
	u32 field = *(u32 *)((u8 *)payload + 4);
	u8 pad = *(u8 *)payload;

	mutex_lock((struct mutex *)((u8 *)((char *)&mi_vif_data + 0x0)));
	*(void **)((u8 *)ctx + 8) = ((u8 *)((char *)&mi_vif_data + 0x0));
	return MI_VIF_IMPL_SetDev2SnrPadMux(field, pad);
}

/*
 * Ioctl handler. payload[0] and payload[1] are read before the lock is taken,
 * and the third argument is payload+8. The mutex address is stored at ctx+8
 * for the dispatcher to release. The impl's r0 reaches the return unchanged;
 * its prototype is not recovered, so int is assumed here.
 */
int MI_VIF_IOCTL_Query(void *ctx, void *payload)
{
	u32 *args = payload;
	u32 arg0 = args[0];
	int arg1 = args[1];

	mutex_lock((struct mutex *)((u8 *)((char *)&mi_vif_data + 0x0)));
	*(void **)((u8 *)ctx + 8) = ((u8 *)((char *)&mi_vif_data + 0x0));
	return MI_VIF_IMPL_Query(arg0, arg1, (u8 *)(args + 2));
}

/*
 * Ioctl handler (mi_ioctl_fn). payload[0] and payload[1] are read before the
 * lock is taken. The mutex address is stored at ctx+0x8, where the dispatcher
 * in mi_common reads it back for mutex_unlock(). The tail call returns the
 * callee's r0.
 */
int MI_VIF_IOCTL_DisableChnPort(void *ctx, void *payload)
{
	u32 *args = payload;
	u32 arg0 = args[0];
	u32 arg1 = args[1];

	mutex_lock((struct mutex *)((u8 *)((char *)&mi_vif_data + 0x0)));
	*(void **)((u8 *)ctx + 0x8) = ((u8 *)((char *)&mi_vif_data + 0x0));
	return MI_VIF_IMPL_DisableChnPort(arg0, arg1);
}

/*
 * Ioctl handler (mi_ioctl_fn). payload[0] and payload[1] are read before the
 * lock is taken. The mutex address is stored at ctx+0x8, where the dispatcher
 * in mi_common reads it back for mutex_unlock(). The tail call returns the
 * callee's r0.
 */
int MI_VIF_IOCTL_EnableChnPort(void *ctx, void *payload)
{
	u32 *args = payload;
	u32 arg0 = args[0];
	u32 arg1 = args[1];

	mutex_lock((struct mutex *)((u8 *)((char *)&mi_vif_data + 0x0)));
	*(void **)((u8 *)ctx + 0x8) = ((u8 *)((char *)&mi_vif_data + 0x0));
	return MI_VIF_IMPL_EnableChnPort(arg0, arg1);
}

/*
 * Ioctl handler (mi_ioctl_fn). payload[0] and payload[1] are read before the
 * lock is taken, and the attribute block starts at payload+8. The mutex
 * address is stored at ctx+0x8, where the dispatcher in mi_common reads it
 * back for mutex_unlock(). The tail call returns the callee's r0.
 */
int MI_VIF_IOCTL_GetChnPortAttr(void *ctx, void *payload)
{
	u32 *args = payload;
	u32 arg0 = args[0];
	u32 arg1 = args[1];

	mutex_lock((struct mutex *)((u8 *)((char *)&mi_vif_data + 0x0)));
	*(void **)((u8 *)ctx + 0x8) = ((u8 *)((char *)&mi_vif_data + 0x0));
	return MI_VIF_IMPL_GetChnPortAttr(arg0, arg1, args + 2);
}

/*
 * Ioctl handler (mi_ioctl_fn). payload[0] and payload[1] are read before the
 * lock is taken, and the attribute block starts at payload+8. The mutex
 * address is stored at ctx+0x8, where the dispatcher in mi_common reads it
 * back for mutex_unlock(). The tail call returns the callee's r0.
 */
int MI_VIF_IOCTL_SetChnPortAttr(void *ctx, void *payload)
{
	u32 *args = payload;
	u32 arg0 = args[0];
	u32 arg1 = args[1];

	mutex_lock((struct mutex *)((u8 *)((char *)&mi_vif_data + 0x0)));
	*(void **)((u8 *)ctx + 0x8) = ((u8 *)((char *)&mi_vif_data + 0x0));
	return MI_VIF_IMPL_SetChnPortAttr(arg0, arg1, args + 2);
}

/*
 * ioctl handler: take the module mutex and record it at ctx+8 for the
 * dispatcher to release. The impl's r0 reaches the return unchanged.
 */
int MI_VIF_IOCTL_DisableDev(void *ctx, void *payload)
{
	u32 dev = *(u32 *)payload;

	mutex_lock((struct mutex *)((u8 *)((char *)&mi_vif_data + 0x0)));
	*(void **)((u8 *)ctx + 8) = ((u8 *)((char *)&mi_vif_data + 0x0));
	return MI_VIF_IMPL_DisableDev(dev);
}

/*
 * ioctl handler: take the module mutex and record it at ctx+8 for the
 * dispatcher to release. The impl's r0 reaches the return unchanged.
 */
int MI_VIF_IOCTL_EnableDev(void *ctx, void *payload)
{
	u32 dev = *(u32 *)payload;

	mutex_lock((struct mutex *)((u8 *)((char *)&mi_vif_data + 0x0)));
	*(void **)((u8 *)ctx + 8) = ((u8 *)((char *)&mi_vif_data + 0x0));
	return MI_VIF_IMPL_EnableDev(dev);
}

/*
 * ioctl handler: take the module mutex and record it at ctx+8 for the
 * dispatcher to release. The attribute buffer is the payload after the
 * leading device id word. The impl's r0 reaches the return unchanged.
 */
int MI_VIF_IOCTL_GetDevAttr(void *ctx, void *payload)
{
	u32 *args = payload;
	u32 dev = args[0];

	mutex_lock((struct mutex *)((u8 *)((char *)&mi_vif_data + 0x0)));
	*(void **)((u8 *)ctx + 8) = ((u8 *)((char *)&mi_vif_data + 0x0));
	return MI_VIF_IMPL_GetDevAttr(dev, args + 1);
}

/*
 * Ioctl handler (mi_ioctl_fn). payload[0] is read before the lock is taken and
 * the attribute block starts at payload+4. The mutex address is stored at
 * ctx+0x8, where the dispatcher in mi_common reads it back for mutex_unlock().
 * The tail call returns the callee's r0.
 */
int MI_VIF_IOCTL_SetDevAttr(void *ctx, void *payload)
{
	u32 *args = payload;
	u32 arg0 = args[0];

	mutex_lock((struct mutex *)((u8 *)((char *)&mi_vif_data + 0x0)));
	*(void **)((u8 *)ctx + 0x8) = ((u8 *)((char *)&mi_vif_data + 0x0));
	return MI_VIF_IMPL_SetDevAttr(arg0, args + 1);
}

/*
 * Release callback of a /dev/mi_vif open file. client+0 is the mi_device
 * pointer, client+4 the tgid. The device name is at +0xc of the mi_device.
 * The pseudo-C's extra printf arguments are register noise: the stock call
 * passes three registers and the format consumes two. The return value of
 * MI_VIF_IMPL_DeInit() is dropped, since the release callback is void.
 */
void mi_vif_process_exit(void *client)
{
	void *mdev = *(void **)client;

	MI_COMMON_Print("client [%d] disconnected, module:%s\n",
			*(u32 *)((u8 *)client + 4),
			*(const char **)((u8 *)mdev + 0xc));
	MI_VIF_IMPL_DeInit();
}

/*
 * Connect callback. The binary passes four words; only the first one is read,
 * the other three never reach the function's behaviour, so they are kept as
 * unused parameters. The return value of MI_VIF_IMPL_Init is ignored and
 * this function returns nothing (not a tail call).
 */
void mi_vif_process_init(u32 *client, u32 arg2, u32 arg3, u32 arg4)
{
	MI_COMMON_Print("client [%d] connected, module:%s\n", client[1],
			(const char *)*(u32 *)(*client + 0xc));
	MI_VIF_IMPL_Init();
}

u32 MI_DEVICE_WrapperFunction(u8 arg1)
{
	if (arg1 < 10)
		return ((u32 *)((char *)&mi_vif_data + 0x24))[arg1];

	return 0;
}

u32 MI_DEVICE_GetDebugLevel(void)
{
	return *(u32 *)(((u8 *)((char *)&mi_vif_data + 0x0)) + 0x4c);
}

bool MI_DEVICE_IsDebugFileMatch(char *file_name)
{
	char *slash;

	if (((char *)((char *)mi_vif_bss + 0x0))[0] == '\0')
		return false;

	slash = strrchr(file_name, '/');
	if (slash != NULL)
		file_name = slash + 1;

	return strstr(((char *)((char *)mi_vif_bss + 0x0)), file_name) != NULL;
}

bool MI_DEVICE_IsDebugFuncMatch(char *func_name)
{
	if (((char *)((char *)mi_vif_bss + 0x100))[0] == '\0')
		return false;

	return strstr(((char *)((char *)mi_vif_bss + 0x100)), func_name) != NULL;
}

struct mi_device *MI_DEVICE_Instance(void)
{
	return (struct mi_device *)((char *)((char *)&mi_vif_data + 0x50));
}

struct proc_dir_entry *MI_DEVICE_GetSelfDir(void)
{
	return *(struct proc_dir_entry **)(((u8 *)((char *)&mi_vif_data + 0x0)) + 0x58);
}

/* Callback; the binary returns constant 0 and ignores its arguments. */
int _MI_VIF_OnBindInputPort(void)
{
	return 0;
}

/* Callback; the binary returns constant 0 and ignores its arguments. */
int _MI_VIF_OnUnBindInputPort(void)
{
	return 0;
}

/* Callback; the binary returns constant 0 and ignores its arguments. */
int _MI_VIF_OnBindOutputPort(void)
{
	return 0;
}

/* Callback; the binary returns constant 0 and ignores its arguments. */
int _MI_VIF_OnUnBindOutputPort(void)
{
	return 0;
}

int _MI_VIF_OnDumpInputPortAttr(mi_vif_dump_fn print, void *arg2)
{
	return 0;
}

/*
 * Help callback for the proc entry: prints nothing and returns 0. The binary
 * spills r0/r1, the two words of the debug handle {OnPrintOut, file} that the
 * other dump callbacks of this module take.
 */
int _MI_VIF_OnHelp(mi_vif_dump_fn print, void *arg2)
{
	return 0;
}

/*
 * Warns when the output task is not in the state the RGB realtime bind needs
 * (device field at +0x508 is not 3), then returns whether the value at arg2+8
 * differs from the device counter at +0x534. The warning is emitted at debug
 * level 2 or above, or when the function or file debug filter matches.
 */
bool _MI_VIF_CheckOutputTaskStatusDev(u32 arg1, u8 *arg2, u32 arg3, u8 *arg4)
{
	if (*(u32 *)(arg4 + 0x508) != 3 &&
	    (MI_DEVICE_GetDebugLevel() > 1 ||
	     MI_DEVICE_IsDebugFuncMatch("_MI_VIF_CheckOutputTaskStatusDev") ||
	     MI_DEVICE_IsDebugFileMatch(MI_VIF_IMPL_C_FILE)))
		MI_SYS_LOG_IMPL_PrintLog("\033[1;33m[MI WRN ]: %s[%d]: Current version only supports RGB Realtime bind!!!\n\033[0m",
					 "_MI_VIF_CheckOutputTaskStatusDev", 404);

	return *(u32 *)(arg2 + 8) != *(u32 *)(arg4 + 0x534);
}

/*
 * Stamps the task at arg2 with the device counter at +0x534 and checks the
 * output buffer attached to it (pointer at arg2+0x10). Returns 0 when there is
 * no buffer or it fits the port selected by the word at arg2+0 (0x13c bytes per
 * port), and 3 when it does not.
 *
 * An invalid config is only logged, and the checks go on. They cope with it.
 */
int _MI_VIF_EnqueueOutputTaskDev(u32 arg1, u8 *arg2, u8 *dev)
{
	u8 *buf;
	u8 *port;

	*(u32 *)(arg2 + 8) = *(u32 *)(dev + 0x534);

	if ((*(u32 *)(arg2 + 4) != 1 ||
	     (*(u8 *)(arg2 + 0xc) == 0 && *(u8 **)(arg2 + 0x10) == NULL)) &&
	    (MI_DEVICE_GetDebugLevel() > 1 ||
	     MI_DEVICE_IsDebugFuncMatch("_MI_VIF_EnqueueOutputTaskDev") ||
	     MI_DEVICE_IsDebugFileMatch(MI_VIF_IMPL_C_FILE)))
		MI_SYS_LOG_IMPL_PrintLog("\033[1;33m[MI WRN ]: %s[%d]: Invalid output buffer config!!!\n\033[0m",
					 "_MI_VIF_EnqueueOutputTaskDev", 0x161);

	buf = *(u8 **)(arg2 + 0x10);
	if (buf == NULL)
		return 0;

	if (*(u32 *)(buf + 0x10) != 1 || *(u32 *)(buf + 0x34) != 0) {
		if (MI_DEVICE_GetDebugLevel() > 1 ||
		    MI_DEVICE_IsDebugFuncMatch("_MI_VIF_EnqueueOutputTaskDev") ||
		    MI_DEVICE_IsDebugFileMatch(MI_VIF_IMPL_C_FILE))
			MI_SYS_LOG_IMPL_PrintLog("\033[1;33m[MI WRN ]: %s[%d]: Current version could only support RGB Realtime Frametype output buf!!!\n\033[0m",
						 "_MI_VIF_EnqueueOutputTaskDev",
						 0x16b);
		return 3;
	}

	port = dev + *(u32 *)arg2 * 0x13c;
	if (*(u32 *)(port + 0x20) != *(u32 *)(buf + 0x38) ||
	    *(u32 *)(port + 0x2c) != *(u32 *)(buf + 0x24)) {
		if (MI_DEVICE_GetDebugLevel() > 1 ||
		    MI_DEVICE_IsDebugFuncMatch("_MI_VIF_EnqueueOutputTaskDev") ||
		    MI_DEVICE_IsDebugFileMatch(MI_VIF_IMPL_C_FILE))
			MI_SYS_LOG_IMPL_PrintLog("\033[1;33m[MI WRN ]: %s[%d]: Invalid output buffer width/height for VIF output buf!!!\n\033[0m",
						 "_MI_VIF_EnqueueOutputTaskDev",
						 0x172);
		return 3;
	}

	return 0;
}

/*
 * Prints the attributes of each of the four VIF devices whose flag at +0x504 is
 * set, and the data sequence (+0x518) for devices whose interface mode
 * (+0x508) is 1. The first two argument words are the debug handle
 * {OnPrintOut, file}, and the callback gets both back as its first two
 * arguments. Always returns 0.
 */
int _MI_VIF_OnDumpDevAttr(mi_vif_dump_fn print, void *arg2)
{
	int i;

	if (!print) {
		printk("[%s][%s][%d]Case %s BUG ON!!!\n",
		       "/home/zhiyong.fan/work/alkaid/I6/develop_i6_ipc_Macaron-ALPHA023-0531/sdk/interface/src/vif/../../../impl/vif/mi_vif_impl.c",
		       "_MI_VIF_OnDumpDevAttr", 0x216,
		       "handle.OnPrintOut == NULL");
		BUG();
	}

	print((void *)print, arg2, "----------------------------------dump Dev Attr--------------------------------------------------\n");
	print((void *)print, arg2, "dev intf work clk hdr\n");

	for (i = 0; i < 4; i++) {
		u8 *dev = ((u8 *)((char *)mi_vif_bss + 0x210)) + i * 0x540;

		if (!dev[0x504])
			continue;

		print((void *)print, arg2, "%3d %4d %4d %3d %3d\n", i,
		      *(u32 *)(dev + 0x508), *(u32 *)(dev + 0x50c),
		      *(u32 *)(dev + 0x514), *(u32 *)(dev + 0x510));

		if (*(u32 *)(dev + 0x508) == 1)
			print((void *)print, arg2, "eDataSeq:%d\n",
			      *(u32 *)(dev + 0x518));
	}

	return 0;
}

/*
 * Prints, for every enabled port (byte +0x18 == 1) of the 4 devices x 4
 * channels x 2 ports, first the attributes stored in the module state and then
 * the status returned by the HAL. The first two argument words are the debug
 * handle {OnPrintOut, file}, and the callback gets both back as its first two
 * arguments. Always returns 0.
 *
 * Field names in the comments come from the column headers the function
 * prints; the layout of the 0x34-byte HAL status block is otherwise unknown.
 *
 * The HAL query is passed the channel index within the device (0..3), not the
 * absolute channel dev * 4 + chn that MI_VIF_IMPL_Query passes. That makes no
 * difference: only device 0 is ever created, so no port of another is enabled.
 */
int _MI_VIF_OnDumpOutPortAttr(mi_vif_dump_fn print, void *arg2)
{
	/* Layout unknown. The bytes are why stock guards this stack frame. */
	union {
		u32 w[0x34 / 4];
		u8 raw[0x34];
	} stat;
	u8 *st = stat.raw;
	int dev, chn, port;

	if (!print) {
		printk("[%s][%s][%d]Case %s BUG ON!!!\n",
		       "/home/zhiyong.fan/work/alkaid/I6/develop_i6_ipc_Macaron-ALPHA023-0531/sdk/interface/src/vif/../../../impl/vif/mi_vif_impl.c",
		       "_MI_VIF_OnDumpOutPortAttr", 0x2a0,
		       "handle.OnPrintOut == NULL");
		BUG();
	}

	print((void *)print, arg2, "-------------------------------------dump outport attr-----------------------------------------------\n");
	print((void *)print, arg2, "dev chn port cap              dest       sel scan  fmt rate  linecnt  mi_frame_status\n");

	for (dev = 0; dev < 4; dev++) {
		for (chn = 0; chn < 4; chn++) {
			for (port = 0; port < 2; port++) {
				u8 *p = ((u8 *)((char *)mi_vif_bss + 0x210)) + dev * 0x540 + chn * 0x13c +
					port * 0x80;

				if (p[0x18] != 1)
					continue;

				print((void *)print, arg2, "%3d %3d %4d ",
				      dev, chn, port);
				/* cap */
				print((void *)print, arg2, "(%u,%u,%4u,%4u) ",
				      *(u16 *)(p + 0x1c), *(u16 *)(p + 0x1e),
				      *(u16 *)(p + 0x20), *(u16 *)(p + 0x22));
				/* dest */
				print((void *)print, arg2, "(%4u,%4u) ",
				      *(u16 *)(p + 0x24), *(u16 *)(p + 0x26));
				/* sel scan fmt rate linecnt */
				print((void *)print, arg2,
				      "%d    %d    %d    %d    %d    ",
				      *(u32 *)(p + 0x28), *(u32 *)(p + 0x2c),
				      *(u32 *)(p + 0x30), *(u32 *)(p + 0x34),
				      *(u32 *)(p + 0x38));
				/* mi_frame_status */
				print((void *)print, arg2, "(%u,%x,%x,%u)",
				      *(u32 *)(p + 0x60), *(u32 *)(p + 0x58),
				      *(u32 *)(p + 0x5c), *(u32 *)(p + 0x54));
				print((void *)print, arg2, "\n");
			}
		}
	}

	print((void *)print, arg2, "\ndev chn port rev_size    out_size     sub_out_size  rwd_idx    mhal_frame_status    ring_buf_status\n");

	for (dev = 0; dev < 4; dev++) {
		for (chn = 0; chn < 4; chn++) {
			for (port = 0; port < 2; port++) {
				u8 *p = ((u8 *)((char *)mi_vif_bss + 0x210)) + dev * 0x540 + chn * 0x13c +
					port * 0x80;

				if (p[0x18] != 1)
					continue;

				memset(&stat, 0, sizeof(stat));
				if (port == 0)
					MHal_VIF_ChnQuery(chn, stat.w);
				else
					MHal_VIF_SubChnQuery(chn, stat.w);

				print((void *)print, arg2, "%3d %3d %4d ",
				      dev, chn, port);
				/* rev_size, out_size, sub_out_size */
				print((void *)print, arg2,
				      "(%4u,%4u) (%4u,%4u) (%4u,%4u) ",
				      *(u32 *)(st + 0x14), *(u32 *)(st + 0x18),
				      *(u32 *)(st + 0x1c), *(u32 *)(st + 0x20),
				      *(u32 *)(st + 0x24), *(u32 *)(st + 0x28));
				/* rwd_idx */
				print((void *)print, arg2, "(%1u,%1u,%1u) ",
				      st[0x4], st[0x5], st[0x6]);
				/* mhal_frame_status */
				print((void *)print, arg2, "(%x,%x,%x,%x)",
				      *(u32 *)(st + 0x8), *(u32 *)(st + 0xc),
				      *(u32 *)(st + 0x0), *(u32 *)(st + 0x10));
				/* ring_buf_status */
				print((void *)print, arg2,
				      "(%u,%u,%u,%u,%u,%u,%u,%u)",
				      st[0x2c], st[0x2d], st[0x2e], st[0x2f],
				      st[0x30], st[0x31], st[0x32], st[0x33]);
				print((void *)print, arg2, "\n");
			}
		}
	}

	return 0;
}

/*
 * Prints the 128 32-bit words (0x200 bytes) of one register bank, eight per
 * row. The function has no symbol and no string that names it, so the name is
 * descriptive. The first two argument words are the debug handle {OnPrintOut,
 * file}, and the callback gets both back as its first two arguments.
 *
 * Vendor bug, fixed: the result of ioremap() was not checked.
 */
void _MI_VIF_DumpRegBank(mi_vif_dump_fn print, void *arg2, u32 bank)
{
	void __iomem *regs;
	int i;

	if (!(*(void __iomem * *)((char *)mi_vif_bss + 0x1718)))
		(*(void __iomem * *)((char *)mi_vif_bss + 0x1718)) = ioremap(0x1f000000, 0x400000);
	if (!(*(void __iomem * *)((char *)mi_vif_bss + 0x1718)))
		return;

	regs = (*(void __iomem * *)((char *)mi_vif_bss + 0x1718)) + bank * 0x200;

	print((void *)print, arg2, "BANK = 0x%4X\n", bank);

	for (i = 0; i < 0x80; i += 8) {
		print((void *)print, arg2, "%02x: ", i);
		print((void *)print, arg2, "0x%04X ",
		      readl_relaxed(regs + i * 4));
		print((void *)print, arg2, "0x%04X ",
		      readl_relaxed(regs + i * 4 + 0x4));
		print((void *)print, arg2, "0x%04X ",
		      readl_relaxed(regs + i * 4 + 0x8));
		print((void *)print, arg2, "0x%04X ",
		      readl_relaxed(regs + i * 4 + 0xc));
		print((void *)print, arg2, "0x%04X ",
		      readl_relaxed(regs + i * 4 + 0x10));
		print((void *)print, arg2, "0x%04X ",
		      readl_relaxed(regs + i * 4 + 0x14));
		print((void *)print, arg2, "0x%04X ",
		      readl_relaxed(regs + i * 4 + 0x18));
		print((void *)print, arg2, "0x%04X ",
		      readl_relaxed(regs + i * 4 + 0x1c));
		print((void *)print, arg2, "\n");
	}
}

/*
 * Dumps the VIF channel, DMA and clock register banks, each group only when its
 * flag is set. The first two argument words are the debug handle {OnPrintOut,
 * file}, and the callback gets both back as its first two arguments. Always
 * returns 0.
 */
int _MI_VIF_OnDumpChannelAttr(mi_vif_dump_fn print, void *arg2)
{
	u32 chn_banks[8] = {
		0x1502, 0x1503, 0x1504, 0x1505, 0x1506, 0x1507, 0x1705, 0x1706,
	};
	u32 clk_banks[4] = { 0x100a, 0x100b, 0x1033, 0x1432 };
	u32 dma_banks[21] = {
		0x1420, 0x1421, 0x1422, 0x1423, 0x1424, 0x1425, 0x1426, 0x1427,
		0x1428, 0x1429, 0x142a, 0x142b, 0x142c, 0x142d, 0x142e, 0x142f,
		0x1509, 0x1514, 0x1516, 0x1517, 0x153b,
	};
	int i;

	if (!print) {
		printk("[%s][%s][%d]Case %s BUG ON!!!\n",
		       "/home/zhiyong.fan/work/alkaid/I6/develop_i6_ipc_Macaron-ALPHA023-0531/sdk/interface/src/vif/../../../impl/vif/mi_vif_impl.c",
		       "_MI_VIF_OnDumpChannelAttr", 0x26f,
		       "handle.OnPrintOut == NULL");
		BUG();
	}

	if ((*(u8 *)((char *)mi_vif_bss + 0x1715))) {
		print((void *)print, arg2,
		      "---------------------VIF CHN BANK----------------------------------\n");
		for (i = 0; i < 8; i++)
			_MI_VIF_DumpRegBank(print, arg2, chn_banks[i]);
	}

	if ((*(u8 *)((char *)mi_vif_bss + 0x1714))) {
		print((void *)print, arg2,
		      "---------------------VIF DMA BANK----------------------------------\n");
		for (i = 0; i < 21; i++)
			_MI_VIF_DumpRegBank(print, arg2, dma_banks[i]);
	}

	if ((*(u8 *)((char *)mi_vif_bss + 0x1716))) {
		print((void *)print, arg2,
		      "---------------------VIF CLOCK BANK--------------------------------\n");
		for (i = 0; i < 4; i++)
			_MI_VIF_DumpRegBank(print, arg2, clk_banks[i]);
	}

	return 0;
}

void *_MI_VIF_IMPL_MiSysMap(u64 phyAddr, u32 u32Size, u32 bCache)
{
	return mi_sys_Vmap(phyAddr, u32Size, bCache);
}

int _MI_VIF_IMPL_MiSysFree(u32 arg1, u32 arg2, u32 arg3, u32 arg4)
{
	return mi_sys_PrivateDevChnHeapFree(6, 0, 0, arg4, arg1, arg2, arg3);
}

/*
 * Looks for a channel (four, 0x13c bytes apart) that has not yet been polled at
 * the current device counter (+0x534) and describes its main port (port 0) in
 * the task configuration at arg2. A second, sub port entry is 0x80 bytes after
 * the first; it is only warned about. Returns 0 as soon as one channel filled
 * arg2, and 0x1c when none did or the device is not ready (bytes at +0 and
 * +0x500).
 */
int _MI_VIF_OnPollingAsyncOutputTaskConfigDev(u32 arg1, u8 *arg2, u32 arg3,
					      u8 *dev)
{
	u32 chn;

	if (dev[0] == 0 || dev[0x500] == 0)
		return 0x1c;

	for (chn = 0; chn < 4; chn++) {
		u8 *slot = dev + chn * 0x13c;
		u32 filled = 0;
		u32 port;

		if (*(u32 *)(slot + 0x10) == *(u32 *)(dev + 0x534))
			continue;
		*(u32 *)(slot + 0x10) = *(u32 *)(dev + 0x534);

		for (port = 0; port < 2; port++) {
			if (slot[port * 0x80 + 0x14] == 0)
				continue;

			if (port != 0) {
				if (MI_DEVICE_GetDebugLevel() > 1 ||
				    MI_DEVICE_IsDebugFuncMatch("_MI_VIF_OnPollingAsyncOutputTaskConfigDev") ||
				    MI_DEVICE_IsDebugFileMatch(MI_VIF_IMPL_C_FILE))
					MI_SYS_LOG_IMPL_PrintLog("\033[1;33m[MI WRN ]: %s[%d]: Current version doesn't support VIF sub port output!!!\n\033[0m",
								 "_MI_VIF_OnPollingAsyncOutputTaskConfigDev",
								 0x1d1);
				continue;
			}

			*(u32 *)(arg2 + 0x00) = chn;
			*(u32 *)(arg2 + 0x14) = port;
			filled++;
			*(u8 *)(arg2 + 0x04) = 1;
			*(u32 *)(arg2 + 0x10) = 1;
			*(u32 *)(arg2 + 0x24) = 0;
			*(u32 *)(arg2 + 0x28) = *(u32 *)(slot + 0x2c);
			*(u16 *)(arg2 + 0x20) = *(u16 *)(slot + 0x20);
			*(u16 *)(arg2 + 0x22) = *(u16 *)(slot + 0x22);
		}

		if (filled) {
			*(u32 *)(dev + chn * 0x13c + 0x140) = 0;
			return 0;
		}

		if (slot[0x144] == 0)
			*(u32 *)(slot + 0x140) = 1;
	}

	return 0x1c;
}

/*
 * Takes one pending output task from the slot selected by *arg2 & 3. Slots are
 * 0x13c bytes; the atomic pending count is at +0x13c from dev + slot offset.
 * Returns 3 when nothing is pending, which is logged as a dropped task, and 1
 * otherwise.
 *
 * On success the slot's counter at +0x58 is bumped, as is the one at +0x48.
 * When more than 100 jiffies have passed since the stamp at +0x4c, the +0x48
 * counter is first saved to +0x50 and restarted.
 */
int _MI_VIF_DequeueOutputTaskDev(u32 arg1, u32 *arg2, u8 *dev)
{
	u32 slot = (*arg2 & 3) * 0x13c;
	atomic_t *pending = (atomic_t *)(dev + slot + 0x13c);

	if (atomic_read(pending) <= 0) {
		if (MI_DEVICE_GetDebugLevel() > 1 ||
		    MI_DEVICE_IsDebugFuncMatch("_MI_VIF_DequeueOutputTaskDev") ||
		    MI_DEVICE_IsDebugFileMatch(MI_VIF_IMPL_C_FILE))
			MI_SYS_LOG_IMPL_PrintLog("\033[1;33m[MI WRN ]: %s[%d]: %s drop task\n\033[0m",
						 "_MI_VIF_DequeueOutputTaskDev",
						 0x1a9, __func__);
		return 3;
	}

	atomic_dec(pending);

	if (jiffies - *(u32 *)(dev + slot + 0x4c) > 100) {
		*(u32 *)(dev + slot + 0x50) = *(u32 *)(dev + slot + 0x48);
		*(u32 *)(dev + slot + 0x48) = 0;
		*(u32 *)(dev + slot + 0x4c) = jiffies;
	}

	*(u32 *)(dev + slot + 0x48) += 1;
	*(u32 *)(dev + slot + 0x58) += 1;

	return 1;
}

/*
 * VIF callback for the frame-end interrupt. Same prototype as
 * _MI_ISR_FrameStartCallback, but unlike that one it does not
 * check the callback type. The device record in arg4 is used only when its
 * first byte is set. Its sequence counter at +0x534 is bumped and the ISR
 * waiter whose handle is at +4 is woken.
 *
 * Uncertain: the binary leaves the new sequence value in r2 and arg4 in r3 at
 * the call. MI_SYS_IMPL_NotifyWakeupISREvent overwrites r2 and r3 before it
 * reads them, so the callee takes two arguments and those registers are only
 * left over from this function. The two-argument call is kept, as in _MI_ISR_FrameStartCallback.
 */
void _MI_ISR_FrameEndCallback(u32 arg1, u32 cb_type, u32 arg3, u8 *arg4)
{
	if (arg4 != NULL && *arg4 != 0) {
		*(u32 *)(arg4 + 0x534) += 1;
		mi_sys_NotifyWakeupISREvent(*(u32 *)(arg4 + 4), 0);
	}
}

/*
 * VIF callback for the frame-start interrupt. A nonzero arg2 is the callback
 * type; anything other than frame start is logged as an error. The device
 * pointer in arg4 is used only when its first byte is set, and then its
 * counter at +0x534 is bumped and the waiter at +4 is woken.
 */
void _MI_ISR_FrameStartCallback(u32 arg1, u32 cb_type, u32 arg3, u8 *arg4)
{
	if (cb_type != 0 &&
	    (MI_DEVICE_GetDebugLevel() != 0 ||
	     MI_DEVICE_IsDebugFuncMatch("_MI_ISR_FrameStartCallback") ||
	     MI_DEVICE_IsDebugFileMatch(MI_VIF_IMPL_C_FILE)))
		MI_SYS_LOG_IMPL_PrintLog("\033[1;31m[MI ERR ]: %s[%d]: VIF callback type %d, not frame start(%d) err \n\033[0m",
					 "_MI_ISR_FrameStartCallback", 0x138, cb_type, 0);

	if (arg4 != NULL && *arg4 != 0) {
		u32 seq = *(u32 *)(arg4 + 0x534) + 1;

		*(u32 *)(arg4 + 0x534) = seq;
		mi_sys_NotifyWakeupISREvent(*(u32 *)(arg4 + 4), 0);
	}
}

int _MI_VIF_BarrierOutputTaskDev(u32 arg1, u32 arg2, u8 *base, u32 arg4)
{
	u32 slot = (arg2 & 3) * 0x13c;
	atomic_t *counter = (atomic_t *)(base + slot + 0x13c);
	u32 seq;

	atomic_inc(counter);

	if (*(u32 *)(base + slot + 0x48) < 2) {
		seq = *(u32 *)(base + 0x534) + 1;
		*(u32 *)(base + 0x534) = seq;
		mi_sys_NotifyWakeupISREvent(*(u32 *)(base + 4), 0, (u32)base, seq, arg4);
	}

	return 0;
}

/*
 * VIF callback for the line-count interrupt. Same prototype as
 * _MI_ISR_FrameStartCallback; the callback type is not checked.
 * When the device record in arg4 is live (first byte set), this reads the raw
 * monotonic clock in microseconds, bumps the sequence counter at +0x534, wakes
 * the ISR waiter whose handle is at +4, and logs the timestamp at KERN_DEBUG.
 *
 * The binary multiplies only the low 32 bits of tv_sec, sign-extended (smlal).
 * That is what the 32-bit 4.9 getrawmonotonic() inline gives: it calls
 * getrawmonotonic64() and narrows the result to a struct timespec, whose tv_sec
 * is a 32-bit long. So the helper is written here instead of
 * getrawmonotonic64(). The idiv for tv_nsec / 1000 is the compiler's
 * __aeabi_idiv.
 *
 * Uncertain: the variable name and the u64 type. The value is a signed 64-bit
 * product, printed with %llu.
 */
void _MI_ISR_FrameLineCountCallback(u32 arg1, u32 cb_type, u32 arg3, u8 *arg4)
{
	struct timespec ts;
	u64 ts_us;

	if (arg4 == NULL || *arg4 == 0)
		return;

	getrawmonotonic(&ts);
	ts_us = (s64)ts.tv_sec * 1000000 + ts.tv_nsec / 1000;

	*(u32 *)(arg4 + 0x534) += 1;
	mi_sys_NotifyWakeupISREvent(*(u32 *)(arg4 + 4), 0);

	printk(KERN_DEBUG "callback ts %llu\n", ts_us);
}

/*
 * Port-bind capability callback, output side (installed in the device info
 * by _MI_VIF_CreateDevice). arg1 is not read. When the local port (arg2) has
 * zero in its words at +0x4, +0x8 and +0x10, and the peer port (arg3) has 7
 * in its first word and zero at +0x4, +0x8 and +0x10, bit 2 is set in the
 * word at +0xc of the caps. Always returns 0.
 *
 * Uncertain: arg2 and arg3 look like channel-port descriptors whose first
 * word is a module id (VIF allocates with module id 6, so 7 is probably
 * VPE) followed by device and channel ids; the word at +0xc that both checks
 * skip and the one at +0x10 are not identified, nor is the meaning of bit 2
 * in the caps. Offsets are therefore kept.
 */
int _MI_VIF_OnGetOutputPortBindCapability(u32 arg1, void *arg2, void *arg3,
					  void *pstPortBindCaps)
{
	u8 *port = arg2;
	u8 *peer = arg3;

	if (pstPortBindCaps == NULL) {
		printk("[%s][%s][%d]Case %s BUG ON!!!\n", MI_VIF_IMPL_C_FILE,
		       __func__, 0x1ef, "pstPortBindCaps == NULL");
		BUG();
	}

	if (*(u32 *)(port + 0x4) == 0 && *(u32 *)(port + 0x8) == 0 &&
	    *(u32 *)(port + 0x10) == 0 && *(u32 *)(peer + 0x0) == 7 &&
	    *(u32 *)(peer + 0x4) == 0 && *(u32 *)(peer + 0x8) == 0 &&
	    *(u32 *)(peer + 0x10) == 0)
		*(u32 *)((u8 *)pstPortBindCaps + 0xc) |= 4;

	return 0;
}

/*
 * Drains the frame buffers still queued in the HAL for one port of a VIF
 * channel. The channel block is 0x13c bytes, four to a device, and holds 0x80
 * bytes per port; the word at +0x60 counts the queued buffers. The dequeued
 * buffer description is discarded.
 *
 * The binary has no symbol for this function (objdump .text+0xe40). The name is
 * the function name string it passes to the log.
 */
void _MI_VIF_FlushPortBuffer(int vif_chn, int port)
{
	u8 *state = ((u8 *)((char *)mi_vif_bss + 0x210)) + (vif_chn / 4) * 0x540 +
		    (vif_chn % 4) * 0x13c + port * 0x80;
	u32 buf[84 / sizeof(u32)];

	while (*(u32 *)(state + 0x60)) {
		if (MHal_VIF_DequeueFrameBuffer(vif_chn, port, buf)) {
			printk("[%s][%s][%d]Case %s BUG ON!!!\n",
			       "/home/zhiyong.fan/work/alkaid/I6/develop_i6_ipc_Macaron-ALPHA023-0531/sdk/interface/src/vif/../../../impl/vif/mi_vif_impl.c",
			       "_MI_VIF_FlushPortBuffer", 0x2ff, "1");
			BUG();
		}
		*(u32 *)(state + 0x60) -= 1;
	}
}

int _MI_VIF_IMPL_MiSysFlashCache(void *pVirtAddr, u32 arg2, u32 arg3)
{
	if (pVirtAddr == NULL) {
		/*
		 * The binary also pushes arg2 and arg3 after the expression string,
		 * but the format has no conversion for them and the kernel's printk
		 * ignores them, so they are not passed here.
		 */
		printk("[%s][%s][%d]Case %s BUG ON!!!\n",
		       "/home/zhiyong.fan/work/alkaid/I6/develop_i6_ipc_Macaron-ALPHA023-0531/sdk/interface/src/vif/../../../impl/vif/mi_vif_impl.c",
		       "_MI_VIF_IMPL_MiSysFlashCache", 0x34b, "NULL == pVirtAddr");
		BUG();
	}

	return mi_sys_VFlushInvCache(pVirtAddr, arg2, arg3);
}

int _MI_VIF_IMPL_MiSysUnMap(void *pVirtAddr, u32 arg2, u32 arg3)
{
	if (pVirtAddr == NULL) {
		/*
		 * The binary also pushes arg2 and arg3 after the expression string,
		 * but the format has no conversion for them and the kernel's printk
		 * ignores them, so they are not passed here.
		 */
		printk("[%s][%s][%d]Case %s BUG ON!!!\n",
		       "/home/zhiyong.fan/work/alkaid/I6/develop_i6_ipc_Macaron-ALPHA023-0531/sdk/interface/src/vif/../../../impl/vif/mi_vif_impl.c",
		       "_MI_VIF_IMPL_MiSysUnMap", 0x357, "NULL == pVirtAddr");
		BUG();
	}

	return mi_sys_UnVmap(pVirtAddr, arg2, arg3);
}

/*
 * Allocation callback handed to the HAL (alloc_ops in MI_VIF_IMPL_SetDevAttr,
 * MI_VIF_IMPL_SetDevAttr). Allocates from the private heap of module 6 (VIF), device 0,
 * channel 0, under the buffer name the HAL passes, or "vif-mhal" when it
 * passes none. The callee's r0 is returned unchanged.
 *
 * Uncertain: phyAddr is the address the callee writes the physical address
 * to (the assert names it), but it is kept as u32 to match the declaration
 * in MI_VIF_IMPL_SetDevAttr. The meaning of arg2 (passed as the 5th argument,
 * probably the size) and arg4 (passed as the 8th) is not established.
 */
int _MI_VIF_IMPL_MiSysAlloc(const char *arg1, u32 arg2, u32 phyAddr, u32 arg4)
{
	if (phyAddr == 0) {
		printk("[%s][%s][%d]Case %s BUG ON!!!\n", MI_VIF_IMPL_C_FILE,
		       __func__, 0x33c, "NULL == phyAddr");
		BUG();
	}

	if (arg1 == NULL)
		arg1 = "vif-mhal";

	return mi_sys_PrivateDevChnHeapAlloc(6, 0, 0, arg1, arg2, phyAddr, 0,
					     arg4);
}

/*
 * Sets up the single device block and registers it with mi_sys. Returns 0, also
 * when already initialised, or 0x1f when the registration fails.
 *
 * The binary has no symbol for this function (objdump .text+0xf84). The name is
 * the function name string it passes to the log.
 */
int _MI_VIF_CreateDevice(void)
{
	u32 dev_info[0x1ac / 4];
	void *proc_ops[5];
	static struct lock_class_key chn_lock_key;
	int i;

	if (((u8 *)((char *)mi_vif_bss + 0x210))[0x4]) {
		if (MI_DEVICE_GetDebugLevel() > 1 ||
		    MI_DEVICE_IsDebugFuncMatch("_MI_VIF_CreateDevice") ||
		    MI_DEVICE_IsDebugFileMatch(MI_VIF_IMPL_C_FILE))
			MI_SYS_LOG_IMPL_PrintLog("\033[1;33m[MI WRN ]: %s[%d]: Already Initialized\n\033[0m",
						 "_MI_VIF_CreateDevice", 0x3c2);
		return 0;
	}

	memset(((u8 *)((char *)mi_vif_bss + 0x210)) + 0x4, 0, 0x540);
	((u8 *)((char *)mi_vif_bss + 0x210))[0x5] = 0;

	/*
	 * mutex_init() of each channel lock, spelled out to keep the stock name
	 * string without inventing the struct.
	 */
	for (i = 0; i < 4; i++)
		__mutex_init((struct mutex *)(((u8 *)((char *)mi_vif_bss + 0x210)) + 0x11c + i * 0x13c),
			     "&pstDevRes->astChnRes[u32VifChn].stLock",
			     &chn_lock_key);

	memset(dev_info, 0, sizeof(dev_info));
	dev_info[0] = 6;
	dev_info[1] = 0;
	dev_info[2] = 0;
	dev_info[3] = 2;
	dev_info[4] = 4;
	dev_info[5] = 1;
	dev_info[6] = (*(u32 *)((char *)mi_vif_bss + 0x171c));
	dev_info[12] = (u32)_MI_VIF_EnqueueOutputTaskDev;
	dev_info[13] = (u32)_MI_VIF_BarrierOutputTaskDev;
	dev_info[16] = (u32)_MI_VIF_CheckOutputTaskStatusDev;
	dev_info[17] = (u32)_MI_VIF_DequeueOutputTaskDev;
	dev_info[18] = (u32)_MI_VIF_OnPollingAsyncOutputTaskConfigDev;
	dev_info[21] = 0;
	dev_info[22] = (u32)_MI_VIF_OnGetOutputPortBindCapability;
	dev_info[23] = (u32)_MI_VIF_OnBindInputPort;
	dev_info[24] = (u32)_MI_VIF_OnUnBindInputPort;
	dev_info[25] = (u32)_MI_VIF_OnBindOutputPort;
	dev_info[26] = (u32)_MI_VIF_OnUnBindOutputPort;
	dev_info[29] = 1;

	memset(proc_ops, 0, sizeof(proc_ops));
	proc_ops[0] = _MI_VIF_OnDumpDevAttr;
	proc_ops[1] = _MI_VIF_OnDumpChannelAttr;
	proc_ops[2] = _MI_VIF_OnDumpInputPortAttr;
	proc_ops[3] = _MI_VIF_OnDumpOutPortAttr;
	proc_ops[4] = _MI_VIF_OnHelp;

	*(void **)(((u8 *)((char *)mi_vif_bss + 0x210)) + 0x8) =
		mi_sys_RegisterDev(dev_info, ((u8 *)((char *)mi_vif_bss + 0x210)) + 0x4, proc_ops,
				   MI_COMMON_RealGetSelfDir(MI_DEVICE_GetSelfDir()));
	if (*(void **)(((u8 *)((char *)mi_vif_bss + 0x210)) + 0x8) == NULL) {
		if (MI_DEVICE_GetDebugLevel() != 0 ||
		    MI_DEVICE_IsDebugFuncMatch("_MI_VIF_CreateDevice") ||
		    MI_DEVICE_IsDebugFileMatch(MI_VIF_IMPL_C_FILE))
			MI_SYS_LOG_IMPL_PrintLog("\033[1;31m[MI ERR ]: %s[%d]: Failed to register dev[%d].\033[0m",
						 "_MI_VIF_CreateDevice", 0x3f7,
						 0);
		return 0x1f;
	}

	*(u32 *)(((u8 *)((char *)mi_vif_bss + 0x210)) + 0xc) = 4;
	((u8 *)((char *)mi_vif_bss + 0x210))[0x4] = 1;

	if (MI_DEVICE_GetDebugLevel() > 3 ||
	    MI_DEVICE_IsDebugFuncMatch("_MI_VIF_CreateDevice") ||
	    MI_DEVICE_IsDebugFileMatch(MI_VIF_IMPL_C_FILE))
		MI_SYS_LOG_IMPL_PrintLog("\033[1;36m<<<%s[%d] \n\033[0m",
					 "_MI_VIF_CreateDevice", 0x3fe);
	return 0;
}

/*
 * Range-checks VIF device attributes. Word 0 is intfmode, 1 workmode, 3
 * clkedge and 4 dataSeq, in the order MI_VIF_IMPL_GetDevAttr() logs them;
 * dataSeq is checked only for intfmode 1.
 */
int _mi_vif_CheckDevAttr(u32 *attr)
{
	if (attr == NULL) {
		if (MI_DEVICE_GetDebugLevel() != 0 ||
		    MI_DEVICE_IsDebugFuncMatch("_mi_vif_CheckDevAttr") ||
		    MI_DEVICE_IsDebugFileMatch(MI_VIF_IMPL_C_FILE))
			MI_SYS_LOG_IMPL_PrintLog("\033[1;31m[MI ERR ]: %s[%d]: NULL pointer!!!\n\033[0m",
						 "_mi_vif_CheckDevAttr", 200);
		return 0xa0062006;
	}

	if (attr[0] >= 5) {
		if (MI_DEVICE_GetDebugLevel() != 0 ||
		    MI_DEVICE_IsDebugFuncMatch("_mi_vif_CheckDevAttr") ||
		    MI_DEVICE_IsDebugFileMatch(MI_VIF_IMPL_C_FILE))
			MI_SYS_LOG_IMPL_PrintLog("\033[1;31m[MI ERR ]: %s[%d]: %d para is too big! [%d %d]\n\033[0m",
						 "_mi_vif_CheckDevAttr", 201,
						 attr[0], 0, 5);
		return 0xa0062003;
	}

	if (attr[1] >= 5) {
		if (MI_DEVICE_GetDebugLevel() != 0 ||
		    MI_DEVICE_IsDebugFuncMatch("_mi_vif_CheckDevAttr") ||
		    MI_DEVICE_IsDebugFileMatch(MI_VIF_IMPL_C_FILE))
			MI_SYS_LOG_IMPL_PrintLog("\033[1;31m[MI ERR ]: %s[%d]: %d para is too big! [%d %d]\n\033[0m",
						 "_mi_vif_CheckDevAttr", 202,
						 attr[1], 0, 5);
		return 0xa0062003;
	}

	if (attr[3] >= 3) {
		if (MI_DEVICE_GetDebugLevel() != 0 ||
		    MI_DEVICE_IsDebugFuncMatch("_mi_vif_CheckDevAttr") ||
		    MI_DEVICE_IsDebugFileMatch(MI_VIF_IMPL_C_FILE))
			MI_SYS_LOG_IMPL_PrintLog("\033[1;31m[MI ERR ]: %s[%d]: %d para is too big! [%d %d]\n\033[0m",
						 "_mi_vif_CheckDevAttr", 203,
						 attr[3], 0, 3);
		return 0xa0062003;
	}

	if (attr[0] == 1 && attr[4] >= 4) {
		if (MI_DEVICE_GetDebugLevel() != 0 ||
		    MI_DEVICE_IsDebugFuncMatch("_mi_vif_CheckDevAttr") ||
		    MI_DEVICE_IsDebugFileMatch(MI_VIF_IMPL_C_FILE))
			MI_SYS_LOG_IMPL_PrintLog("\033[1;31m[MI ERR ]: %s[%d]: %d para is too big! [%d %d]\n\033[0m",
						 "_mi_vif_CheckDevAttr", 207,
						 attr[4], 0, 4);
		return 0xa0062003;
	}

	return 0;
}

/*
 * Validates channel port attributes. The buffer holds u16 capture width and
 * height at +4 and +6, u16 destination width and height at +8 and +10, and
 * four words from +0xc that are each range checked. Only port 0 must have equal
 * capture and destination sizes. The first argument is not used.
 */
int _mi_vif_CheckChnPortAttr(u32 arg0, u32 port, u32 *attr)
{
	const u16 *size = (const u16 *)attr;

	if (attr[3] >= 4) {
		if (MI_DEVICE_GetDebugLevel() != 0 ||
		    MI_DEVICE_IsDebugFuncMatch("_mi_vif_CheckChnPortAttr") ||
		    MI_DEVICE_IsDebugFileMatch(MI_VIF_IMPL_C_FILE))
			MI_SYS_LOG_IMPL_PrintLog("\033[1;31m[MI ERR ]: %s[%d]: %d para is too big! [%d %d]\n\033[0m",
						 "_mi_vif_CheckChnPortAttr",
						 215, attr[3], 0, 4);
		return 0xa0062003;
	}

	if (attr[4] >= 2) {
		if (MI_DEVICE_GetDebugLevel() != 0 ||
		    MI_DEVICE_IsDebugFuncMatch("_mi_vif_CheckChnPortAttr") ||
		    MI_DEVICE_IsDebugFileMatch(MI_VIF_IMPL_C_FILE))
			MI_SYS_LOG_IMPL_PrintLog("\033[1;31m[MI ERR ]: %s[%d]: %d para is too big! [%d %d]\n\033[0m",
						 "_mi_vif_CheckChnPortAttr",
						 216, attr[4], 0, 2);
		return 0xa0062003;
	}

	if (attr[5] >= 76) {
		if (MI_DEVICE_GetDebugLevel() != 0 ||
		    MI_DEVICE_IsDebugFuncMatch("_mi_vif_CheckChnPortAttr") ||
		    MI_DEVICE_IsDebugFileMatch(MI_VIF_IMPL_C_FILE))
			MI_SYS_LOG_IMPL_PrintLog("\033[1;31m[MI ERR ]: %s[%d]: %d para is too big! [%d %d]\n\033[0m",
						 "_mi_vif_CheckChnPortAttr",
						 217, attr[5], 0, 76);
		return 0xa0062003;
	}

	if (attr[6] >= 5) {
		if (MI_DEVICE_GetDebugLevel() != 0 ||
		    MI_DEVICE_IsDebugFuncMatch("_mi_vif_CheckChnPortAttr") ||
		    MI_DEVICE_IsDebugFileMatch(MI_VIF_IMPL_C_FILE))
			MI_SYS_LOG_IMPL_PrintLog("\033[1;31m[MI ERR ]: %s[%d]: %d para is too big! [%d %d]\n\033[0m",
						 "_mi_vif_CheckChnPortAttr",
						 218, attr[6], 0, 5);
		return 0xa0062003;
	}

	if (size[2] < 32 || size[3] < 32)
		return 0xa0062003;

	if (port != 0)
		return 0;

	if (size[5] != size[3]) {
		if (MI_DEVICE_GetDebugLevel() != 0 ||
		    MI_DEVICE_IsDebugFuncMatch("_mi_vif_CheckChnPortAttr") ||
		    MI_DEVICE_IsDebugFileMatch(MI_VIF_IMPL_C_FILE))
			MI_SYS_LOG_IMPL_PrintLog("\033[1;31m[MI ERR ]: %s[%d]: Port 0 stCapRect.u32Height must equal stDestSize.u32Height!\n\033[0m",
						 "_mi_vif_CheckChnPortAttr",
						 239);
		return 0xa0062003;
	}

	if (size[4] != size[2]) {
		if (MI_DEVICE_GetDebugLevel() != 0 ||
		    MI_DEVICE_IsDebugFuncMatch("_mi_vif_CheckChnPortAttr") ||
		    MI_DEVICE_IsDebugFileMatch(MI_VIF_IMPL_C_FILE))
			MI_SYS_LOG_IMPL_PrintLog("\033[1;31m[MI ERR ]: %s[%d]: Port 0 stCapRect.u32Width must equal stDestSize.u32Width!\n\033[0m",
						 "_mi_vif_CheckChnPortAttr",
						 245);
		return 0xa0062003;
	}

	return 0;
}

/*
 * Creates the VIF device and initialises the HAL on the first call; later calls
 * only raise the count. The count stays raised when the first call fails.
 *
 * Vendor bug, fixed here and in MI_VIF_IMPL_DeInit(): the count was a byte, which
 * wraps when the device is opened 256 times. The next three bytes are unused.
 */
int MI_VIF_IMPL_Init(void)
{
	int ret;

	if ((*(u32 *)((char *)mi_vif_bss + 0x210))++ != 0) {
		if (MI_DEVICE_GetDebugLevel() != 0 ||
		    MI_DEVICE_IsDebugFuncMatch("MI_VIF_IMPL_Init") ||
		    MI_DEVICE_IsDebugFileMatch(MI_VIF_IMPL_C_FILE))
			MI_SYS_LOG_IMPL_PrintLog("\033[1;31m[MI ERR ]: %s[%d]: MI_VIF already initialized, return ok !\n\033[0m",
						 "MI_VIF_IMPL_Init", 0x40c);
		return 0;
	}

	ret = _MI_VIF_CreateDevice();
	if (ret != 0)
		return ret;

	if (MHal_VIF_Init() != 0) {
		if (MI_DEVICE_GetDebugLevel() != 0 ||
		    MI_DEVICE_IsDebugFuncMatch("MI_VIF_IMPL_Init") ||
		    MI_DEVICE_IsDebugFileMatch(MI_VIF_IMPL_C_FILE))
			MI_SYS_LOG_IMPL_PrintLog("\033[1;31m[MI ERR ]: %s[%d]:  MHalVifInit failed!\n\033[0m",
						 "MI_VIF_IMPL_Init", 0x418);
		printk("[%s][%s][%d]Case %s BUG ON!!!\n",
		       MI_VIF_IMPL_C_FILE, "MI_VIF_IMPL_Init", 0x419, "1");
		BUG();
	}

	if (MI_DEVICE_GetDebugLevel() > 4 ||
	    MI_DEVICE_IsDebugFuncMatch("MI_VIF_IMPL_Init") ||
	    MI_DEVICE_IsDebugFileMatch(MI_VIF_IMPL_C_FILE))
		MI_SYS_LOG_IMPL_PrintLog("\033[1;32m[MI INFO]:%s[%d]: MHal_VIF_Init success!\n\033[0m",
					 "MI_VIF_IMPL_Init", 0x41d);

	return 0;
}

/*
 * Passes the attributes of a VIF device to the HAL in a 0x88-byte block, and on
 * success stores the first 0x30 bytes of that block in the device record.
 *
 * Vendor bugs, fixed:
 * - the HAL block was not cleared, only the words set below were initialised.
 * - the record got the start of the HAL block, whose layout differs from the
 *   caller's attributes: only words 0 to 2 line up, word 3 landed in word 5 and
 *   word 4 in word 10. The other words were uninitialised stack, which
 *   MI_VIF_IMPL_GetDevAttr() hands to userspace. It and _MI_VIF_OnDumpDevAttr()
 *   both read the record in the caller's layout.
 * - attributes the HAL refuses (interface or HDR mode) ended in BUG().
 *
 * Vendor behaviour kept: the result of _mi_vif_CheckDevAttr() is ignored, as a
 * caller may depend on values it rejects. attr is read by the trace before the
 * NULL check, but no caller passes NULL.
 */
int MI_VIF_IMPL_SetDevAttr(u32 dev, u32 *attr)
{
	u32 hal_attr[0x88 / 4];
	void *alloc_ops[5];

	if (MI_DEVICE_GetDebugLevel() > 3 ||
	    MI_DEVICE_IsDebugFuncMatch("MI_VIF_IMPL_SetDevAttr") ||
	    MI_DEVICE_IsDebugFileMatch(MI_VIF_IMPL_C_FILE))
		MI_SYS_LOG_IMPL_PrintLog("\033[1;36m>>>%s[%d] \ndev %d\n\033[0m",
					 "MI_VIF_IMPL_SetDevAttr", 1138, dev);

	memset(alloc_ops, 0, sizeof(alloc_ops));

	if (MI_DEVICE_GetDebugLevel() > 3 ||
	    MI_DEVICE_IsDebugFuncMatch("MI_VIF_IMPL_SetDevAttr") ||
	    MI_DEVICE_IsDebugFileMatch(MI_VIF_IMPL_C_FILE))
		MI_SYS_LOG_IMPL_PrintLog("\033[1;36m>>>%s[%d] \ndev %d,intfmode %d,workmode %d,HDRtype %d,clkedge %d,dataSeq %d,bitorder %d, Hsyncpolar %d, vsyncPolarity %d, pclkPolarity %d, hsyncdelay %d, vsyncdelay %d, pclkdelay %d\n\033[0m",
					 "MI_VIF_IMPL_SetDevAttr", 1143, dev,
					 attr[0], attr[1], attr[2], attr[3],
					 attr[4], attr[5], attr[7], attr[6],
					 attr[8], attr[10], attr[9], attr[11]);

	if ((int)dev < 0) {
		if (MI_DEVICE_GetDebugLevel() != 0 ||
		    MI_DEVICE_IsDebugFuncMatch("MI_VIF_IMPL_SetDevAttr") ||
		    MI_DEVICE_IsDebugFileMatch(MI_VIF_IMPL_C_FILE))
			MI_SYS_LOG_IMPL_PrintLog("\033[1;31m[MI ERR ]: %s[%d]: %d para is too small [%d %d]!\n\033[0m",
						 "MI_VIF_IMPL_SetDevAttr", 1145,
						 dev, 0, 4);
		return 0xa0062001;
	}

	if ((int)dev >= 4) {
		if (MI_DEVICE_GetDebugLevel() != 0 ||
		    MI_DEVICE_IsDebugFuncMatch("MI_VIF_IMPL_SetDevAttr") ||
		    MI_DEVICE_IsDebugFileMatch(MI_VIF_IMPL_C_FILE))
			MI_SYS_LOG_IMPL_PrintLog("\033[1;31m[MI ERR ]: %s[%d]: %d para is too big! [%d %d]\n\033[0m",
						 "MI_VIF_IMPL_SetDevAttr", 1145,
						 dev, 0, 4);
		return 0xa0062001;
	}

	if (attr == NULL) {
		if (MI_DEVICE_GetDebugLevel() != 0 ||
		    MI_DEVICE_IsDebugFuncMatch("MI_VIF_IMPL_SetDevAttr") ||
		    MI_DEVICE_IsDebugFileMatch(MI_VIF_IMPL_C_FILE))
			MI_SYS_LOG_IMPL_PrintLog("\033[1;31m[MI ERR ]: %s[%d]: NULL pointer!!!\n\033[0m",
						 "MI_VIF_IMPL_SetDevAttr", 1146);
		return 0xa0062006;
	}

	if (((u8 *)((char *)mi_vif_bss + 0x210))[dev * 0x540 + 0x504] == 1) {
		if (MI_DEVICE_GetDebugLevel() != 0 ||
		    MI_DEVICE_IsDebugFuncMatch("MI_VIF_IMPL_SetDevAttr") ||
		    MI_DEVICE_IsDebugFileMatch(MI_VIF_IMPL_C_FILE))
			MI_SYS_LOG_IMPL_PrintLog("\033[1;31m[MI ERR ]: %s[%d]: dev %d has been enabled!\n\033[0m",
						 "MI_VIF_IMPL_SetDevAttr", 1152,
						 dev);
		return 0xa0062082;
	}

	_mi_vif_CheckDevAttr(attr);

	memset(hal_attr, 0, sizeof(hal_attr));
	hal_attr[0x00 / 4] = attr[0];
	hal_attr[0x04 / 4] = attr[1];
	hal_attr[0x08 / 4] = attr[2];
	hal_attr[0x14 / 4] = attr[3];
	hal_attr[0x28 / 4] = attr[4];
	*((u8 *)hal_attr + 0x6d) = attr[5];
	hal_attr[0x74 / 4] = attr[7];
	hal_attr[0x70 / 4] = attr[6];
	hal_attr[0x78 / 4] = attr[8];
	hal_attr[0x80 / 4] = attr[10];
	hal_attr[0x7c / 4] = attr[9];
	hal_attr[0x84 / 4] = attr[11];

	alloc_ops[0] = _MI_VIF_IMPL_MiSysAlloc;
	alloc_ops[1] = _MI_VIF_IMPL_MiSysFree;
	alloc_ops[2] = _MI_VIF_IMPL_MiSysMap;
	alloc_ops[3] = _MI_VIF_IMPL_MiSysUnMap;
	alloc_ops[4] = _MI_VIF_IMPL_MiSysFlashCache;

	if (MI_DEVICE_GetDebugLevel() > 1 ||
	    MI_DEVICE_IsDebugFuncMatch("MI_VIF_IMPL_SetDevAttr") ||
	    MI_DEVICE_IsDebugFileMatch(MI_VIF_IMPL_C_FILE))
		MI_SYS_LOG_IMPL_PrintLog("\033[1;33m[MI WRN ]: %s[%d]: MHal_VIF_DevSetConfig u32VifDev %u, eHDRMode %d\n\033[0m",
					 "MI_VIF_IMPL_SetDevAttr", 1177, dev,
					 hal_attr[0x08 / 4]);

	if (MHal_VIF_DevSetConfig(dev, hal_attr, alloc_ops) != 0) {
		if (MI_DEVICE_GetDebugLevel() != 0 ||
		    MI_DEVICE_IsDebugFuncMatch("MI_VIF_IMPL_SetDevAttr") ||
		    MI_DEVICE_IsDebugFileMatch(MI_VIF_IMPL_C_FILE))
			MI_SYS_LOG_IMPL_PrintLog("\033[1;31m[MI ERR ]: %s[%d]: DevSetConfig failed!\n\033[0m",
						 "MI_VIF_IMPL_SetDevAttr", 1180);
		return 0xa0062003;
	}

	memcpy(((u8 *)((char *)mi_vif_bss + 0x210)) + dev * 0x540 + 0x508, attr, 0x30);

	if (MI_DEVICE_GetDebugLevel() > 3 ||
	    MI_DEVICE_IsDebugFuncMatch("MI_VIF_IMPL_SetDevAttr") ||
	    MI_DEVICE_IsDebugFileMatch(MI_VIF_IMPL_C_FILE))
		MI_SYS_LOG_IMPL_PrintLog("\033[1;36m<<<%s[%d] \n\033[0m",
					 "MI_VIF_IMPL_SetDevAttr", 1187);

	return 0;
}

/*
 * Copies the stored attributes of a VIF device to the caller's buffer. The exit
 * trace prints words 7 and 6, and words 10 and 9, in swapped order.
 */
int MI_VIF_IMPL_GetDevAttr(u32 dev, u32 *attr)
{
	if (MI_DEVICE_GetDebugLevel() > 3 ||
	    MI_DEVICE_IsDebugFuncMatch("MI_VIF_IMPL_GetDevAttr") ||
	    MI_DEVICE_IsDebugFileMatch(MI_VIF_IMPL_C_FILE))
		MI_SYS_LOG_IMPL_PrintLog("\033[1;36m>>>%s[%d] \ndev %d\n\033[0m",
					 "MI_VIF_IMPL_GetDevAttr", 1194, dev);

	if ((int)dev < 0) {
		if (MI_DEVICE_GetDebugLevel() != 0 ||
		    MI_DEVICE_IsDebugFuncMatch("MI_VIF_IMPL_GetDevAttr") ||
		    MI_DEVICE_IsDebugFileMatch(MI_VIF_IMPL_C_FILE))
			MI_SYS_LOG_IMPL_PrintLog("\033[1;31m[MI ERR ]: %s[%d]: %d para is too small [%d %d]!\n\033[0m",
						 "MI_VIF_IMPL_GetDevAttr", 1196,
						 dev, 0, 4);
		return 0xa0062001;
	}

	if ((int)dev >= 4) {
		if (MI_DEVICE_GetDebugLevel() != 0 ||
		    MI_DEVICE_IsDebugFuncMatch("MI_VIF_IMPL_GetDevAttr") ||
		    MI_DEVICE_IsDebugFileMatch(MI_VIF_IMPL_C_FILE))
			MI_SYS_LOG_IMPL_PrintLog("\033[1;31m[MI ERR ]: %s[%d]: %d para is too big! [%d %d]\n\033[0m",
						 "MI_VIF_IMPL_GetDevAttr", 1196,
						 dev, 0, 4);
		return 0xa0062001;
	}

	if (attr == NULL) {
		if (MI_DEVICE_GetDebugLevel() != 0 ||
		    MI_DEVICE_IsDebugFuncMatch("MI_VIF_IMPL_GetDevAttr") ||
		    MI_DEVICE_IsDebugFileMatch(MI_VIF_IMPL_C_FILE))
			MI_SYS_LOG_IMPL_PrintLog("\033[1;31m[MI ERR ]: %s[%d]: NULL pointer!!!\n\033[0m",
						 "MI_VIF_IMPL_GetDevAttr", 1197);
		return 0xa0062006;
	}

	memcpy(attr, (u32 *)(((u8 *)((char *)mi_vif_bss + 0x210)) + dev * 0x540 + 0x508), 0x30);

	if (MI_DEVICE_GetDebugLevel() > 3 ||
	    MI_DEVICE_IsDebugFuncMatch("MI_VIF_IMPL_GetDevAttr") ||
	    MI_DEVICE_IsDebugFileMatch(MI_VIF_IMPL_C_FILE))
		MI_SYS_LOG_IMPL_PrintLog("\033[1;36m<<<%s[%d] \ndev %d,intfmode %d,workmode %d,HDRtype %d,clkedge %d,dataSeq %d,bitorder %d, Hsyncpolar %d, vsyncPolarity %d, pclkPolarity %d, hsyncdelay %d, vsyncdelay %d, pclkdelay %d\n\033[0m",
					 "MI_VIF_IMPL_GetDevAttr", 1204, dev,
					 attr[0], attr[1], attr[2], attr[3],
					 attr[4], attr[5], attr[7], attr[6],
					 attr[8], attr[10], attr[9], attr[11]);

	return 0;
}

/*
 * Enables a VIF device through the HAL if its enable flag is 0, then sets the
 * flag. The failure message names DevSetConfig although the failing call is
 * MHal_VIF_DevEnable() (vendor wording, kept).
 */
int MI_VIF_IMPL_EnableDev(u32 dev)
{
	if ((int)dev < 0) {
		if (MI_DEVICE_GetDebugLevel() != 0 ||
		    MI_DEVICE_IsDebugFuncMatch("MI_VIF_IMPL_EnableDev") ||
		    MI_DEVICE_IsDebugFileMatch(MI_VIF_IMPL_C_FILE))
			MI_SYS_LOG_IMPL_PrintLog("\033[1;31m[MI ERR ]: %s[%d]: %d para is too small [%d %d]!\n\033[0m",
						 "MI_VIF_IMPL_EnableDev", 1213,
						 dev, 0, 4);
		return 0xa0062001;
	}

	if ((int)dev >= 4) {
		if (MI_DEVICE_GetDebugLevel() != 0 ||
		    MI_DEVICE_IsDebugFuncMatch("MI_VIF_IMPL_EnableDev") ||
		    MI_DEVICE_IsDebugFileMatch(MI_VIF_IMPL_C_FILE))
			MI_SYS_LOG_IMPL_PrintLog("\033[1;31m[MI ERR ]: %s[%d]: %d para is too big! [%d %d]\n\033[0m",
						 "MI_VIF_IMPL_EnableDev", 1213,
						 dev, 0, 4);
		return 0xa0062001;
	}

	if (MI_DEVICE_GetDebugLevel() > 3 ||
	    MI_DEVICE_IsDebugFuncMatch("MI_VIF_IMPL_EnableDev") ||
	    MI_DEVICE_IsDebugFileMatch(MI_VIF_IMPL_C_FILE))
		MI_SYS_LOG_IMPL_PrintLog("\033[1;36m>>>%s[%d] \ndev:%d bEnable:%d\n\033[0m",
					 "MI_VIF_IMPL_EnableDev", 1216, dev,
					 ((u8 *)((char *)mi_vif_bss + 0x210))[dev * 0x540 + 0x504]);

	if (((u8 *)((char *)mi_vif_bss + 0x210))[dev * 0x540 + 0x504] == 0) {
		if (MHal_VIF_DevEnable(dev) != 0) {
			if (MI_DEVICE_GetDebugLevel() != 0 ||
			    MI_DEVICE_IsDebugFuncMatch("MI_VIF_IMPL_EnableDev") ||
			    MI_DEVICE_IsDebugFileMatch(MI_VIF_IMPL_C_FILE))
				MI_SYS_LOG_IMPL_PrintLog("\033[1;31m[MI ERR ]: %s[%d]: DevSetConfig failed!\n\033[0m",
							 "MI_VIF_IMPL_EnableDev",
							 1222);
			return 0x1f;
		}
		((u8 *)((char *)mi_vif_bss + 0x210))[dev * 0x540 + 0x504] = 1;
	}

	if (MI_DEVICE_GetDebugLevel() > 3 ||
	    MI_DEVICE_IsDebugFuncMatch("MI_VIF_IMPL_EnableDev") ||
	    MI_DEVICE_IsDebugFileMatch(MI_VIF_IMPL_C_FILE))
		MI_SYS_LOG_IMPL_PrintLog("\033[1;36m<<<%s[%d] \ndev: %d isEnable: %d\n\033[0m",
					 "MI_VIF_IMPL_EnableDev", 1228, dev,
					 ((u8 *)((char *)mi_vif_bss + 0x210))[dev * 0x540 + 0x504]);

	return 0;
}

/*
 * Disables a VIF device through the HAL if its enable flag is 1, then clears
 * the flag. A device that is not enabled is left alone and 0 is returned.
 */
int MI_VIF_IMPL_DisableDev(u32 dev)
{
	if (MI_DEVICE_GetDebugLevel() > 3 ||
	    MI_DEVICE_IsDebugFuncMatch("MI_VIF_IMPL_DisableDev") ||
	    MI_DEVICE_IsDebugFileMatch(MI_VIF_IMPL_C_FILE))
		MI_SYS_LOG_IMPL_PrintLog("\033[1;36m>>>%s[%d] \nu32VifDev:%d\n\033[0m",
					 "MI_VIF_IMPL_DisableDev", 1236, dev);

	if ((int)dev < 0) {
		if (MI_DEVICE_GetDebugLevel() != 0 ||
		    MI_DEVICE_IsDebugFuncMatch("MI_VIF_IMPL_DisableDev") ||
		    MI_DEVICE_IsDebugFileMatch(MI_VIF_IMPL_C_FILE))
			MI_SYS_LOG_IMPL_PrintLog("\033[1;31m[MI ERR ]: %s[%d]: %d para is too small [%d %d]!\n\033[0m",
						 "MI_VIF_IMPL_DisableDev", 1237,
						 dev, 0, 4);
		return 0xa0062001;
	}

	if ((int)dev >= 4) {
		if (MI_DEVICE_GetDebugLevel() != 0 ||
		    MI_DEVICE_IsDebugFuncMatch("MI_VIF_IMPL_DisableDev") ||
		    MI_DEVICE_IsDebugFileMatch(MI_VIF_IMPL_C_FILE))
			MI_SYS_LOG_IMPL_PrintLog("\033[1;31m[MI ERR ]: %s[%d]: %d para is too big! [%d %d]\n\033[0m",
						 "MI_VIF_IMPL_DisableDev", 1237,
						 dev, 0, 4);
		return 0xa0062001;
	}

	if (((u8 *)((char *)mi_vif_bss + 0x210))[dev * 0x540 + 0x504] == 1) {
		if (MHal_VIF_DevDisable(dev) != 0) {
			if (MI_DEVICE_GetDebugLevel() != 0 ||
			    MI_DEVICE_IsDebugFuncMatch("MI_VIF_IMPL_DisableDev") ||
			    MI_DEVICE_IsDebugFileMatch(MI_VIF_IMPL_C_FILE))
				MI_SYS_LOG_IMPL_PrintLog("\033[1;31m[MI ERR ]: %s[%d]: DisableDev failed!\n\033[0m",
							 "MI_VIF_IMPL_DisableDev",
							 1245);
			return 0x1f;
		}
		((u8 *)((char *)mi_vif_bss + 0x210))[dev * 0x540 + 0x504] = 0;
	}

	if (MI_DEVICE_GetDebugLevel() > 3 ||
	    MI_DEVICE_IsDebugFuncMatch("MI_VIF_IMPL_DisableDev") ||
	    MI_DEVICE_IsDebugFileMatch(MI_VIF_IMPL_C_FILE))
		MI_SYS_LOG_IMPL_PrintLog("\033[1;36m<<<%s[%d] \nu32VifDev: %d isEnable: %d\n\033[0m",
					 "MI_VIF_IMPL_DisableDev", 1252, dev,
					 ((u8 *)((char *)mi_vif_bss + 0x210))[dev * 0x540 + 0x504]);

	return 0;
}

/*
 * Sets the attributes of a VIF channel port (16 channels, 2 ports) and passes
 * them to the HAL. attr is the 0x20-byte block the trace prints: u16 capture
 * x, y, width, height at +0, u16 destination width, height at +8, then words
 * field type (+0xc), scan mode (+0x10), pixel format (+0x14), frame rate
 * (+0x18) and frame-mode line count (+0x1c).
 *
 * The pixel format is split into a bayer id ((pix - 16) % 12) and a bit mode
 * ((pix - 16) / 12) by the inlined _MI_VIF_TransPixelFormatToBayerId, and
 * _MI_VIF_TransMIPixelFrmotToMhal (also inlined) maps them to the HAL values.
 * The binary does that with a 12-case switch whose cases give exactly
 * 0x24 + bayer id, and a 5-case switch whose cases give the bit mode itself.
 *
 * HAL block for port 0 (0x30 bytes): u16 capture rectangle at +0, field type
 * +0x8, scan mode +0xc, HAL pixel +0x10, bit mode +0x14, frame rate +0x18,
 * line count +0x1c, line-count callback +0x24, frame-end callback +0x28.
 * HAL block for port 1 (8 bytes): frame rate, frame-end callback.
 *
 * Vendor bugs, fixed:
 * - the pixel-format and bit-mode error returns left the channel mutex locked.
 * - a channel the HAL refuses ended in BUG(). It only takes 0 and 4.
 * - devices 1 to 3 can be enabled, but only device 0 is created. The mutexes of
 *   the others are never initialised, and locking one is an oops. This function,
 *   MI_VIF_IMPL_EnableChnPort() and MI_VIF_IMPL_DisableChnPort() now test the
 *   created flag at +0x4.
 *
 * Vendor behaviour kept, as the intent is not known:
 * - an enabled port is rejected unless all fields match except the frame
 *   rate, which must differ; only a frame-rate change is accepted.
 * - the line count is the capture height when the caller's line count is 0,
 *   and 0 otherwise; the caller's own value is never used.
 * - the workmode == 3 test on port 0 is always true (any other workmode has
 *   already returned), so the frame-end callback is always cleared there.
 *
 * Uncertain: what workmode 3 and intfmodes 1 and 4 mean (likely RGB realtime,
 * digital camera and MIPI), and the names of the HAL block fields beyond the
 * ones the trace and warning strings name.
 */
int MI_VIF_IMPL_SetChnPortAttr(u32 chn, u32 port, u32 *attr)
{
	u32 cfg[0x30 / 4];
	u32 sub_cfg[2];
	u16 *attr16 = (u16 *)attr;
	u8 *dev_rec;
	u8 *port_rec;
	struct mutex *lock;
	u32 pix, bayer_id, bit_mode, hal_pixel, line_count;
	int dev, ret;

	if (MI_DEVICE_GetDebugLevel() > 3 ||
	    MI_DEVICE_IsDebugFuncMatch("MI_VIF_IMPL_SetChnPortAttr") ||
	    MI_DEVICE_IsDebugFileMatch(MI_VIF_IMPL_C_FILE))
		MI_SYS_LOG_IMPL_PrintLog("\033[1;36m>>>%s[%d] \nChn:%d,Port:%d,cap(%d,%d,%d,%d),destsize(%d,%d),fieldType %d,scanmode %d,pixel %d,framerate %d,linecount %d\n\033[0m",
					 "MI_VIF_IMPL_SetChnPortAttr", 1273,
					 chn, port,
					 attr16[0], attr16[1], attr16[2], attr16[3],
					 attr16[4], attr16[5],
					 attr[3], attr[4], attr[5], attr[6],
					 attr[7]);

	if ((int)chn < 0) {
		if (MI_DEVICE_GetDebugLevel() != 0 ||
		    MI_DEVICE_IsDebugFuncMatch("MI_VIF_IMPL_SetChnPortAttr") ||
		    MI_DEVICE_IsDebugFileMatch(MI_VIF_IMPL_C_FILE))
			MI_SYS_LOG_IMPL_PrintLog("\033[1;31m[MI ERR ]: %s[%d]: %d para is too small [%d %d]!\n\033[0m",
						 "MI_VIF_IMPL_SetChnPortAttr",
						 1275, chn, 0, 16);
		return 0xa0062002;
	}

	if ((int)chn >= 16) {
		if (MI_DEVICE_GetDebugLevel() != 0 ||
		    MI_DEVICE_IsDebugFuncMatch("MI_VIF_IMPL_SetChnPortAttr") ||
		    MI_DEVICE_IsDebugFileMatch(MI_VIF_IMPL_C_FILE))
			MI_SYS_LOG_IMPL_PrintLog("\033[1;31m[MI ERR ]: %s[%d]: %d para is too big! [%d %d]\n\033[0m",
						 "MI_VIF_IMPL_SetChnPortAttr",
						 1275, chn, 0, 16);
		return 0xa0062002;
	}

	if ((int)port < 0) {
		if (MI_DEVICE_GetDebugLevel() != 0 ||
		    MI_DEVICE_IsDebugFuncMatch("MI_VIF_IMPL_SetChnPortAttr") ||
		    MI_DEVICE_IsDebugFileMatch(MI_VIF_IMPL_C_FILE))
			MI_SYS_LOG_IMPL_PrintLog("\033[1;31m[MI ERR ]: %s[%d]: %d para is too small [%d %d]!\n\033[0m",
						 "MI_VIF_IMPL_SetChnPortAttr",
						 1276, port, 0, 2);
		return 0xa0062080;
	}

	if ((int)port >= 2) {
		if (MI_DEVICE_GetDebugLevel() != 0 ||
		    MI_DEVICE_IsDebugFuncMatch("MI_VIF_IMPL_SetChnPortAttr") ||
		    MI_DEVICE_IsDebugFileMatch(MI_VIF_IMPL_C_FILE))
			MI_SYS_LOG_IMPL_PrintLog("\033[1;31m[MI ERR ]: %s[%d]: %d para is too big! [%d %d]\n\033[0m",
						 "MI_VIF_IMPL_SetChnPortAttr",
						 1276, port, 0, 2);
		return 0xa0062080;
	}

	if (attr == NULL) {
		if (MI_DEVICE_GetDebugLevel() != 0 ||
		    MI_DEVICE_IsDebugFuncMatch("MI_VIF_IMPL_SetChnPortAttr") ||
		    MI_DEVICE_IsDebugFileMatch(MI_VIF_IMPL_C_FILE))
			MI_SYS_LOG_IMPL_PrintLog("\033[1;31m[MI ERR ]: %s[%d]: NULL pointer!!!\n\033[0m",
						 "MI_VIF_IMPL_SetChnPortAttr",
						 1277);
		return 0xa0062006;
	}

	dev = (int)chn >> 2;
	dev_rec = ((u8 *)((char *)mi_vif_bss + 0x210)) + dev * 0x540;

	if (dev_rec[0x504] == 0) {
		if (MI_DEVICE_GetDebugLevel() != 0 ||
		    MI_DEVICE_IsDebugFuncMatch("MI_VIF_IMPL_SetChnPortAttr") ||
		    MI_DEVICE_IsDebugFileMatch(MI_VIF_IMPL_C_FILE))
			MI_SYS_LOG_IMPL_PrintLog("\033[1;31m[MI ERR ]: %s[%d]: dev %d not enabled!\n\033[0m",
						 "MI_VIF_IMPL_SetChnPortAttr",
						 1284, dev);
		return 0xa0062081;
	}

	if (!dev_rec[0x4])
		return 0xa0062081;
	/* workmode */
	if (*(u32 *)(dev_rec + 0x50c) != 3)
		return 0xa0062008;

	/* intfmode */
	if ((*(u32 *)(dev_rec + 0x508) == 4 ||
	     *(u32 *)(dev_rec + 0x508) == 1) && port == 1) {
		if (MI_DEVICE_GetDebugLevel() != 0 ||
		    MI_DEVICE_IsDebugFuncMatch("MI_VIF_IMPL_SetChnPortAttr") ||
		    MI_DEVICE_IsDebugFileMatch(MI_VIF_IMPL_C_FILE))
			MI_SYS_LOG_IMPL_PrintLog("\033[1;31m[MI ERR ]: %s[%d]: dev %d does not support port %d!\n\033[0m",
						 "MI_VIF_IMPL_SetChnPortAttr",
						 1300, dev, 1);
		return 0xa0062008;
	}

	port_rec = dev_rec + (chn & 3) * 0x13c + port * 0x80;

	if (port_rec[0x18] == 1 &&
	    (*(u32 *)(port_rec + 0x1c) != attr[0] ||
	     *(u32 *)(port_rec + 0x20) != attr[1] ||
	     *(u32 *)(port_rec + 0x24) != attr[2] ||
	     *(u32 *)(port_rec + 0x28) != attr[3] ||
	     *(u32 *)(port_rec + 0x30) != attr[5] ||
	     *(u32 *)(port_rec + 0x2c) != attr[4] ||
	     *(u32 *)(port_rec + 0x34) == attr[6])) {
		if (MI_DEVICE_GetDebugLevel() != 0 ||
		    MI_DEVICE_IsDebugFuncMatch("MI_VIF_IMPL_SetChnPortAttr") ||
		    MI_DEVICE_IsDebugFileMatch(MI_VIF_IMPL_C_FILE))
			MI_SYS_LOG_IMPL_PrintLog("\033[1;31m[MI ERR ]: %s[%d]: chn %d port :%d has been enabled!\n\033[0m",
						 "MI_VIF_IMPL_SetChnPortAttr",
						 1309, chn, port);
		return 0xa0062084;
	}

	ret = _mi_vif_CheckChnPortAttr(chn, port, attr);
	if (ret != 0)
		return ret;

	lock = (struct mutex *)(dev_rec + (chn & 3) * 0x13c + 0x11c);
	mutex_lock(lock);

	/* inlined _MI_VIF_TransPixelFormatToBayerId */
	pix = attr[5];
	if (pix < 16) {
		if (MI_DEVICE_GetDebugLevel() != 0 ||
		    MI_DEVICE_IsDebugFuncMatch("_MI_VIF_TransPixelFormatToBayerId") ||
		    MI_DEVICE_IsDebugFileMatch(MI_VIF_IMPL_C_FILE))
			MI_SYS_LOG_IMPL_PrintLog("\033[1;31m[MI ERR ]: %s[%d]: sys Pixel %d err\n\033[0m",
						 "_MI_VIF_TransPixelFormatToBayerId",
						 864, pix);
		if (MI_DEVICE_GetDebugLevel() != 0 ||
		    MI_DEVICE_IsDebugFuncMatch("MI_VIF_IMPL_SetChnPortAttr") ||
		    MI_DEVICE_IsDebugFileMatch(MI_VIF_IMPL_C_FILE))
			MI_SYS_LOG_IMPL_PrintLog("\033[1;31m[MI ERR ]: %s[%d]: Trans pixelformat %d To BayerId Fail\n\033[0m",
						 "MI_VIF_IMPL_SetChnPortAttr",
						 1322, attr[5]);
		mutex_unlock(lock);
		return 0xa0062008;
	}
	bit_mode = (pix - 16) / 12;
	bayer_id = (pix - 16) % 12;

	/* inlined _MI_VIF_TransMIPixelFrmotToMhal */
	hal_pixel = 0x24 + bayer_id;
	if (bit_mode > 4) {
		if (MI_DEVICE_GetDebugLevel() != 0 ||
		    MI_DEVICE_IsDebugFuncMatch("_MI_VIF_TransMIPixelFrmotToMhal") ||
		    MI_DEVICE_IsDebugFileMatch(MI_VIF_IMPL_C_FILE))
			MI_SYS_LOG_IMPL_PrintLog("\033[1;31m[MI ERR ]: %s[%d]: sys eBitMode %d err\n\033[0m",
						 "_MI_VIF_TransMIPixelFrmotToMhal",
						 939, bit_mode);
		if (MI_DEVICE_GetDebugLevel() != 0 ||
		    MI_DEVICE_IsDebugFuncMatch("MI_VIF_IMPL_SetChnPortAttr") ||
		    MI_DEVICE_IsDebugFileMatch(MI_VIF_IMPL_C_FILE))
			MI_SYS_LOG_IMPL_PrintLog("\033[1;31m[MI ERR ]: %s[%d]: Trans bayerid %d, bitmode %d To mhal Fail\n\033[0m",
						 "MI_VIF_IMPL_SetChnPortAttr",
						 1329, bayer_id, bit_mode);
		mutex_unlock(lock);
		return 0xa0062008;
	}

	if (port == 0) {
		memset(cfg, 0, sizeof(cfg));

		line_count = 0;
		if (attr[7] == 0)
			line_count = attr16[3];

		((u16 *)cfg)[0] = attr16[0];
		((u16 *)cfg)[1] = attr16[1];
		((u16 *)cfg)[2] = attr16[2];
		((u16 *)cfg)[3] = attr16[3];
		cfg[0x08 / 4] = attr[3];
		cfg[0x0c / 4] = attr[4];
		cfg[0x10 / 4] = hal_pixel;
		cfg[0x14 / 4] = bit_mode;
		cfg[0x18 / 4] = attr[6];
		cfg[0x20 / 4] = 0;
		cfg[0x24 / 4] = 0;
		/* chn 0, 4, 8 or 12: the first channel of each device */
		cfg[0x28 / 4] = (chn & ~0xcU) == 0 ?
				(u32)_MI_ISR_FrameEndCallback : 0;

		if (*(u32 *)(dev_rec + 0x50c) == 3) {
			cfg[0x28 / 4] = 0;
			if ((*(u8 *)((char *)mi_vif_bss + 0x1720)) != 0 && line_count != 0) {
				cfg[0x1c / 4] = line_count;
				cfg[0x24 / 4] = (u32)_MI_ISR_FrameLineCountCallback;
				if (MI_DEVICE_GetDebugLevel() > 1 ||
				    MI_DEVICE_IsDebugFuncMatch("MI_VIF_IMPL_SetChnPortAttr") ||
				    MI_DEVICE_IsDebugFileMatch(MI_VIF_IMPL_C_FILE))
					MI_SYS_LOG_IMPL_PrintLog("\033[1;33m[MI WRN ]: %s[%d]: u32FrameModeLineCount = %d, OnFrameLineCount = %p\n\033[0m",
								 "MI_VIF_IMPL_SetChnPortAttr",
								 1386, cfg[0x1c / 4],
								 (void *)cfg[0x24 / 4]);
			}
		}

		if (MHal_VIF_ChnSetConfig(chn, cfg) != 0) {
			if (MI_DEVICE_GetDebugLevel() != 0 ||
			    MI_DEVICE_IsDebugFuncMatch("MI_VIF_IMPL_SetChnPortAttr") ||
			    MI_DEVICE_IsDebugFileMatch(MI_VIF_IMPL_C_FILE))
				MI_SYS_LOG_IMPL_PrintLog("\033[1;31m[MI ERR ]: %s[%d]: ChnSetConfig failed!\n\033[0m",
							 "MI_VIF_IMPL_SetChnPortAttr",
							 1392);
			mutex_unlock(lock);
			return 0xa0062003;
		}
	} else {
		memset(sub_cfg, 0, sizeof(sub_cfg));
		sub_cfg[0] = attr[6];
		sub_cfg[1] = (chn & ~0xcU) == 0 ?
			     (u32)_MI_ISR_FrameEndCallback : 0;

		if (MHal_VIF_SubChnSetConfig(chn, sub_cfg) != 0) {
			if (MI_DEVICE_GetDebugLevel() != 0 ||
			    MI_DEVICE_IsDebugFuncMatch("MI_VIF_IMPL_SetChnPortAttr") ||
			    MI_DEVICE_IsDebugFileMatch(MI_VIF_IMPL_C_FILE))
				MI_SYS_LOG_IMPL_PrintLog("\033[1;31m[MI ERR ]: %s[%d]: SubChnSetConfig failed!\n\033[0m",
							 "MI_VIF_IMPL_SetChnPortAttr",
							 1414);
			mutex_unlock(lock);
			return 0xa0062003;
		}
		line_count = 0;
	}

	memcpy(port_rec + 0x1c, attr, 0x20);
	*(u32 *)(port_rec + 0x38) = line_count;

	mutex_unlock(lock);

	if (MI_DEVICE_GetDebugLevel() > 3 ||
	    MI_DEVICE_IsDebugFuncMatch("MI_VIF_IMPL_SetChnPortAttr") ||
	    MI_DEVICE_IsDebugFileMatch(MI_VIF_IMPL_C_FILE))
		MI_SYS_LOG_IMPL_PrintLog("\033[1;36m<<<%s[%d] \n\033[0m",
					 "MI_VIF_IMPL_SetChnPortAttr", 1426);

	return 0;
}

/*
 * Copies the stored attributes of a VIF channel port (16 channels, 2 ports) to
 * the caller's buffer.
 */
int MI_VIF_IMPL_GetChnPortAttr(u32 arg0, u32 arg1, u32 *arg2)
{
	if (MI_DEVICE_GetDebugLevel() > 3 ||
	    MI_DEVICE_IsDebugFuncMatch("MI_VIF_IMPL_GetChnPortAttr") ||
	    MI_DEVICE_IsDebugFileMatch(MI_VIF_IMPL_C_FILE))
		MI_SYS_LOG_IMPL_PrintLog("\033[1;36m>>>%s[%d] \nChn:%d Port:%d\n\033[0m",
					 "MI_VIF_IMPL_GetChnPortAttr", 1437,
					 arg0, arg1);

	if ((int)arg0 < 0) {
		if (MI_DEVICE_GetDebugLevel() != 0 ||
		    MI_DEVICE_IsDebugFuncMatch("MI_VIF_IMPL_GetChnPortAttr") ||
		    MI_DEVICE_IsDebugFileMatch(MI_VIF_IMPL_C_FILE))
			MI_SYS_LOG_IMPL_PrintLog("\033[1;31m[MI ERR ]: %s[%d]: %d para is too small [%d %d]!\n\033[0m",
						 "MI_VIF_IMPL_GetChnPortAttr",
						 1439, arg0, 0, 16);
		return 0xa0062002;
	}

	if ((int)arg0 >= 16) {
		if (MI_DEVICE_GetDebugLevel() != 0 ||
		    MI_DEVICE_IsDebugFuncMatch("MI_VIF_IMPL_GetChnPortAttr") ||
		    MI_DEVICE_IsDebugFileMatch(MI_VIF_IMPL_C_FILE))
			MI_SYS_LOG_IMPL_PrintLog("\033[1;31m[MI ERR ]: %s[%d]: %d para is too big! [%d %d]\n\033[0m",
						 "MI_VIF_IMPL_GetChnPortAttr",
						 1439, arg0, 0, 16);
		return 0xa0062002;
	}

	if ((int)arg1 < 0) {
		if (MI_DEVICE_GetDebugLevel() != 0 ||
		    MI_DEVICE_IsDebugFuncMatch("MI_VIF_IMPL_GetChnPortAttr") ||
		    MI_DEVICE_IsDebugFileMatch(MI_VIF_IMPL_C_FILE))
			MI_SYS_LOG_IMPL_PrintLog("\033[1;31m[MI ERR ]: %s[%d]: %d para is too small [%d %d]!\n\033[0m",
						 "MI_VIF_IMPL_GetChnPortAttr",
						 1440, arg1, 0, 2);
		return 0xa0062080;
	}

	if ((int)arg1 >= 2) {
		if (MI_DEVICE_GetDebugLevel() != 0 ||
		    MI_DEVICE_IsDebugFuncMatch("MI_VIF_IMPL_GetChnPortAttr") ||
		    MI_DEVICE_IsDebugFileMatch(MI_VIF_IMPL_C_FILE))
			MI_SYS_LOG_IMPL_PrintLog("\033[1;31m[MI ERR ]: %s[%d]: %d para is too big! [%d %d]\n\033[0m",
						 "MI_VIF_IMPL_GetChnPortAttr",
						 1440, arg1, 0, 2);
		return 0xa0062080;
	}

	if (arg2 == NULL) {
		if (MI_DEVICE_GetDebugLevel() != 0 ||
		    MI_DEVICE_IsDebugFuncMatch("MI_VIF_IMPL_GetChnPortAttr") ||
		    MI_DEVICE_IsDebugFileMatch(MI_VIF_IMPL_C_FILE))
			MI_SYS_LOG_IMPL_PrintLog("\033[1;31m[MI ERR ]: %s[%d]: NULL pointer!!!\n\033[0m",
						 "MI_VIF_IMPL_GetChnPortAttr",
						 1441);
		return 0xa0062006;
	}

	memcpy(arg2, (u32 *)(((u8 *)((char *)mi_vif_bss + 0x210)) + ((int)arg0 >> 2) * 0x540 +
			     (arg0 & 3) * 0x13c + arg1 * 0x80 + 0x1c), 0x20);

	if (MI_DEVICE_GetDebugLevel() > 3 ||
	    MI_DEVICE_IsDebugFuncMatch("MI_VIF_IMPL_GetChnPortAttr") ||
	    MI_DEVICE_IsDebugFileMatch(MI_VIF_IMPL_C_FILE))
		MI_SYS_LOG_IMPL_PrintLog("\033[1;36m<<<%s[%d] \nChn:%d,Port:%d,cap(%d,%d,%d,%d),destsize(%d,%d),fieldType %d,scanmode %d,pixel %d,framerate %d,linecount %d\n\033[0m",
					 "MI_VIF_IMPL_GetChnPortAttr", 1450,
					 arg0, arg1,
					 ((u16 *)arg2)[0], ((u16 *)arg2)[1],
					 ((u16 *)arg2)[2], ((u16 *)arg2)[3],
					 ((u16 *)arg2)[4], ((u16 *)arg2)[5],
					 arg2[3], arg2[4], arg2[5], arg2[6],
					 arg2[7]);

	return 0;
}

/*
 * Enables one port of a VIF channel. There are four channels to a device, each
 * with a 0x13c-byte block holding 0x80 bytes per port. The channel's mutex is at
 * +0x11c and the port's enable flag at +0x18. The device has to be enabled
 * (+0x504) and its stored work mode (+0x50c) has to be 3.
 *
 * Vendor bugs, fixed: a device that was never created was not noticed (see
 * MI_VIF_IMPL_SetChnPortAttr()), and port 1 of channels 1 to 3 could be enabled
 * although the HAL has no such channels, so that disabling it ended in BUG().
 */
int MI_VIF_IMPL_EnableChnPort(u32 chn, u32 port)
{
	u8 *dev_rec;
	u8 *chn_rec;
	u8 *port_rec;
	struct mutex *lock;
	u32 chn_in_dev;
	int dev;
	int ret;

	if (MI_DEVICE_GetDebugLevel() > 3 ||
	    MI_DEVICE_IsDebugFuncMatch("MI_VIF_IMPL_EnableChnPort") ||
	    MI_DEVICE_IsDebugFileMatch(MI_VIF_IMPL_C_FILE))
		MI_SYS_LOG_IMPL_PrintLog("\033[1;36m>>>%s[%d] \nChn:%d Port:%d\n\033[0m",
					 "MI_VIF_IMPL_EnableChnPort", 1464,
					 chn, port);

	if ((int)chn < 0) {
		if (MI_DEVICE_GetDebugLevel() != 0 ||
		    MI_DEVICE_IsDebugFuncMatch("MI_VIF_IMPL_EnableChnPort") ||
		    MI_DEVICE_IsDebugFileMatch(MI_VIF_IMPL_C_FILE))
			MI_SYS_LOG_IMPL_PrintLog("\033[1;31m[MI ERR ]: %s[%d]: %d para is too small [%d %d]!\n\033[0m",
						 "MI_VIF_IMPL_EnableChnPort",
						 1466, chn, 0, 16);
		return 0xa0062002;
	}

	if ((int)chn >= 16) {
		if (MI_DEVICE_GetDebugLevel() != 0 ||
		    MI_DEVICE_IsDebugFuncMatch("MI_VIF_IMPL_EnableChnPort") ||
		    MI_DEVICE_IsDebugFileMatch(MI_VIF_IMPL_C_FILE))
			MI_SYS_LOG_IMPL_PrintLog("\033[1;31m[MI ERR ]: %s[%d]: %d para is too big! [%d %d]\n\033[0m",
						 "MI_VIF_IMPL_EnableChnPort",
						 1466, chn, 0, 16);
		return 0xa0062002;
	}

	if ((int)port < 0) {
		if (MI_DEVICE_GetDebugLevel() != 0 ||
		    MI_DEVICE_IsDebugFuncMatch("MI_VIF_IMPL_EnableChnPort") ||
		    MI_DEVICE_IsDebugFileMatch(MI_VIF_IMPL_C_FILE))
			MI_SYS_LOG_IMPL_PrintLog("\033[1;31m[MI ERR ]: %s[%d]: %d para is too small [%d %d]!\n\033[0m",
						 "MI_VIF_IMPL_EnableChnPort",
						 1467, port, 0, 2);
		return 0xa0062080;
	}

	if ((int)port >= 2) {
		if (MI_DEVICE_GetDebugLevel() != 0 ||
		    MI_DEVICE_IsDebugFuncMatch("MI_VIF_IMPL_EnableChnPort") ||
		    MI_DEVICE_IsDebugFileMatch(MI_VIF_IMPL_C_FILE))
			MI_SYS_LOG_IMPL_PrintLog("\033[1;31m[MI ERR ]: %s[%d]: %d para is too big! [%d %d]\n\033[0m",
						 "MI_VIF_IMPL_EnableChnPort",
						 1467, port, 0, 2);
		return 0xa0062080;
	}

	dev = (int)chn >> 2;
	dev_rec = ((u8 *)((char *)mi_vif_bss + 0x210)) + dev * 0x540;

	if (dev_rec[0x504] == 0) {
		if (MI_DEVICE_GetDebugLevel() != 0 ||
		    MI_DEVICE_IsDebugFuncMatch("MI_VIF_IMPL_EnableChnPort") ||
		    MI_DEVICE_IsDebugFileMatch(MI_VIF_IMPL_C_FILE))
			MI_SYS_LOG_IMPL_PrintLog("\033[1;31m[MI ERR ]: %s[%d]: dev %d not enabled!\n\033[0m",
						 "MI_VIF_IMPL_EnableChnPort",
						 1475, dev);
		return 0xa0062081;
	}

	if (!dev_rec[0x4])
		return 0xa0062081;
	if (chn & 3)
		return 0xa0062002;
	if (*(u32 *)(dev_rec + 0x50c) != 3)
		return 0xa0062008;

	chn_in_dev = chn & 3;
	chn_rec = dev_rec + chn_in_dev * 0x13c;
	port_rec = chn_rec + port * 0x80;
	lock = (struct mutex *)(chn_rec + 0x11c);

	mutex_lock(lock);

	if (chn_rec[0x18] == 0 && chn_rec[0x98] == 0)
		atomic_set((atomic_t *)(chn_rec + 0x140), 0);

	if (port_rec[0x18] != 0) {
		if (MI_DEVICE_GetDebugLevel() > 1 ||
		    MI_DEVICE_IsDebugFuncMatch("MI_VIF_IMPL_EnableChnPort") ||
		    MI_DEVICE_IsDebugFileMatch(MI_VIF_IMPL_C_FILE))
			MI_SYS_LOG_IMPL_PrintLog("\033[1;33m[MI WRN ]: %s[%d]: the port has been enabled\n\033[0m",
						 "MI_VIF_IMPL_EnableChnPort",
						 1532);
		ret = 0;
		goto out;
	}

	if (port == 0) {
		if (MHal_VIF_ChnEnable(chn) != 0) {
			if (MI_DEVICE_GetDebugLevel() != 0 ||
			    MI_DEVICE_IsDebugFuncMatch("MI_VIF_IMPL_EnableChnPort") ||
			    MI_DEVICE_IsDebugFileMatch(MI_VIF_IMPL_C_FILE))
				MI_SYS_LOG_IMPL_PrintLog("\033[1;31m[MI ERR ]: %s[%d]: ChnEnable failed!\n\033[0m",
							 "MI_VIF_IMPL_EnableChnPort",
							 1507);
			ret = 0x1f;
			goto out;
		}
	} else {
		if (MHal_VIF_SubChnEnable(chn) != 0) {
			if (MI_DEVICE_GetDebugLevel() != 0 ||
			    MI_DEVICE_IsDebugFuncMatch("MI_VIF_IMPL_EnableChnPort") ||
			    MI_DEVICE_IsDebugFileMatch(MI_VIF_IMPL_C_FILE))
				MI_SYS_LOG_IMPL_PrintLog("\033[1;31m[MI ERR ]: %s[%d]: SubChnEnable failed!\n\033[0m",
							 "MI_VIF_IMPL_EnableChnPort",
							 1516);
			ret = 0x1f;
			goto out;
		}
	}

	MHal_VIF_RegisterEventCallback(dev, 0, _MI_ISR_FrameStartCallback, 0,
				       dev_rec + 4);

	if (mi_sys_EnableChannel(*(void **)(dev_rec + 8), chn_in_dev) != 0) {
		printk("[%s][%s][%d]Case %s BUG ON!!!\n", MI_VIF_IMPL_C_FILE,
		       "MI_VIF_IMPL_EnableChnPort", 1524,
		       "MI_SUCCESS != mi_sys_EnableChannel(pstDevRes->hMiDev, u32VifChnNumInDev)");
		BUG();
	}

	*(u32 *)(chn_rec + 0x144) = 0;
	chn_rec[0x148] = 1;

	if (mi_sys_EnableOutputPort(*(void **)(dev_rec + 8), chn_in_dev, 0,
				    port) != 0) {
		printk("[%s][%s][%d]Case %s BUG ON!!!\n", MI_VIF_IMPL_C_FILE,
		       "MI_VIF_IMPL_EnableChnPort", 1527,
		       "MI_SUCCESS != mi_sys_EnableOutputPort(pstDevRes->hMiDev, u32VifChnNumInDev, 0, u32ChnPort)");
		BUG();
	}

	port_rec[0x18] = 1;
	ret = 0;

out:
	mutex_unlock(lock);

	if (MI_DEVICE_GetDebugLevel() > 3 ||
	    MI_DEVICE_IsDebugFuncMatch("MI_VIF_IMPL_EnableChnPort") ||
	    MI_DEVICE_IsDebugFileMatch(MI_VIF_IMPL_C_FILE))
		MI_SYS_LOG_IMPL_PrintLog("\033[1;36m<<<%s[%d] \n\033[0m",
					 "MI_VIF_IMPL_EnableChnPort", 1537);

	return ret;
}

/*
 * Disables one port of a VIF channel. Does nothing, and still returns 0, when
 * the device's stored work mode (+0x50c) is not 3. There are four channels to a
 * device, each with a 0x13c-byte block holding 0x80 bytes per port. The port's
 * enable flag is at +0x18.
 *
 * When neither port of the channel stays enabled, the channel's stop request
 * (+0x148 cleared) is given up to 50 sleeps of 20 ms to be acknowledged at
 * +0x144, and the counter at +0x140 as long again to drop to 0.
 */
int MI_VIF_IMPL_DisableChnPort(u32 chn, u32 port)
{
	u8 *dev_rec;
	u8 *chn_rec;
	u8 *port_rec;
	struct mutex *lock;
	u32 chn_in_dev;
	int dev;
	int count;

	if (MI_DEVICE_GetDebugLevel() > 3 ||
	    MI_DEVICE_IsDebugFuncMatch("MI_VIF_IMPL_DisableChnPort") ||
	    MI_DEVICE_IsDebugFileMatch(MI_VIF_IMPL_C_FILE))
		MI_SYS_LOG_IMPL_PrintLog("\033[1;36m>>>%s[%d] \nChn:%d Port:%d\n\033[0m",
					 "MI_VIF_IMPL_DisableChnPort", 1552,
					 chn, port);

	if ((int)chn < 0) {
		if (MI_DEVICE_GetDebugLevel() != 0 ||
		    MI_DEVICE_IsDebugFuncMatch("MI_VIF_IMPL_DisableChnPort") ||
		    MI_DEVICE_IsDebugFileMatch(MI_VIF_IMPL_C_FILE))
			MI_SYS_LOG_IMPL_PrintLog("\033[1;31m[MI ERR ]: %s[%d]: %d para is too small [%d %d]!\n\033[0m",
						 "MI_VIF_IMPL_DisableChnPort",
						 1554, chn, 0, 16);
		return 0xa0062002;
	}

	if ((int)chn >= 16) {
		if (MI_DEVICE_GetDebugLevel() != 0 ||
		    MI_DEVICE_IsDebugFuncMatch("MI_VIF_IMPL_DisableChnPort") ||
		    MI_DEVICE_IsDebugFileMatch(MI_VIF_IMPL_C_FILE))
			MI_SYS_LOG_IMPL_PrintLog("\033[1;31m[MI ERR ]: %s[%d]: %d para is too big! [%d %d]\n\033[0m",
						 "MI_VIF_IMPL_DisableChnPort",
						 1554, chn, 0, 16);
		return 0xa0062002;
	}

	if ((int)port < 0) {
		if (MI_DEVICE_GetDebugLevel() != 0 ||
		    MI_DEVICE_IsDebugFuncMatch("MI_VIF_IMPL_DisableChnPort") ||
		    MI_DEVICE_IsDebugFileMatch(MI_VIF_IMPL_C_FILE))
			MI_SYS_LOG_IMPL_PrintLog("\033[1;31m[MI ERR ]: %s[%d]: %d para is too small [%d %d]!\n\033[0m",
						 "MI_VIF_IMPL_DisableChnPort",
						 1555, port, 0, 2);
		return 0xa0062080;
	}

	if ((int)port >= 2) {
		if (MI_DEVICE_GetDebugLevel() != 0 ||
		    MI_DEVICE_IsDebugFuncMatch("MI_VIF_IMPL_DisableChnPort") ||
		    MI_DEVICE_IsDebugFileMatch(MI_VIF_IMPL_C_FILE))
			MI_SYS_LOG_IMPL_PrintLog("\033[1;31m[MI ERR ]: %s[%d]: %d para is too big! [%d %d]\n\033[0m",
						 "MI_VIF_IMPL_DisableChnPort",
						 1555, port, 0, 2);
		return 0xa0062080;
	}

	dev = (int)chn >> 2;
	dev_rec = ((u8 *)((char *)mi_vif_bss + 0x210)) + dev * 0x540;

	/* Vendor bug, fixed: see MI_VIF_IMPL_SetChnPortAttr(). */
	if (!dev_rec[0x4])
		return 0;
	if (*(u32 *)(dev_rec + 0x50c) != 3)
		return 0;

	chn_in_dev = chn & 3;
	chn_rec = dev_rec + chn_in_dev * 0x13c;
	port_rec = chn_rec + port * 0x80;
	lock = (struct mutex *)(chn_rec + 0x11c);

	mutex_lock(lock);

	if (port_rec[0x18] == 1) {
		port_rec[0x18] = 0;

		if (chn_rec[0x18] == 0 && chn_rec[0x98] == 0) {
			chn_rec[0x148] = 0;

			count = 50;
			while (*(u32 *)(chn_rec + 0x144) != 1) {
				msleep(20);
				if (--count == 0) {
					if (MI_DEVICE_GetDebugLevel() > 1 ||
					    MI_DEVICE_IsDebugFuncMatch("MI_VIF_IMPL_DisableChnPort") ||
					    MI_DEVICE_IsDebugFileMatch(MI_VIF_IMPL_C_FILE))
						MI_SYS_LOG_IMPL_PrintLog("\033[1;33m[MI WRN ]: %s[%d]: wait stop flag timeout\n\033[0m",
									 "MI_VIF_IMPL_DisableChnPort",
									 1596);
					break;
				}
			}

			count = 51;
			while (atomic_read((atomic_t *)(chn_rec + 0x140)) != 0) {
				if (--count == 0) {
					if (MI_DEVICE_GetDebugLevel() > 1 ||
					    MI_DEVICE_IsDebugFuncMatch("MI_VIF_IMPL_DisableChnPort") ||
					    MI_DEVICE_IsDebugFileMatch(MI_VIF_IMPL_C_FILE))
						MI_SYS_LOG_IMPL_PrintLog("\033[1;33m[MI WRN ]: %s[%d]: try 50, mhal not return buffer\n\033[0m",
									 "MI_VIF_IMPL_DisableChnPort",
									 1608);
					break;
				}
				msleep(20);
			}
		}

		_MI_VIF_FlushPortBuffer(chn, port);

		if (mi_sys_DisableOutputPort(*(void **)(dev_rec + 8),
					     chn_in_dev, 0, port) != 0) {
			printk("[%s][%s][%d]Case %s BUG ON!!!\n",
			       MI_VIF_IMPL_C_FILE,
			       "MI_VIF_IMPL_DisableChnPort", 1618,
			       "MI_SUCCESS != mi_sys_DisableOutputPort(pstDevRes->hMiDev, u32VifChnNumInDev, 0, u32ChnPort)");
			BUG();
		}

		if (MI_DEVICE_GetDebugLevel() > 4 ||
		    MI_DEVICE_IsDebugFuncMatch("MI_VIF_IMPL_DisableChnPort") ||
		    MI_DEVICE_IsDebugFileMatch(MI_VIF_IMPL_C_FILE))
			MI_SYS_LOG_IMPL_PrintLog("\033[1;32m[MI INFO]:%s[%d]: vif mask\n\033[0m",
						 "MI_VIF_IMPL_DisableChnPort",
						 1621);

		if (MHal_VIF_InputMask(chn, 1) != 0) {
			if (MI_DEVICE_GetDebugLevel() != 0 ||
			    MI_DEVICE_IsDebugFuncMatch("MI_VIF_IMPL_DisableChnPort") ||
			    MI_DEVICE_IsDebugFileMatch(MI_VIF_IMPL_C_FILE))
				MI_SYS_LOG_IMPL_PrintLog("\033[1;31m[MI ERR ]: %s[%d]: VIF chn %d, mask fail \n\033[0m",
							 "MI_VIF_IMPL_DisableChnPort",
							 1624, chn);
			printk("[%s][%s][%d]Case %s BUG ON!!!\n",
			       MI_VIF_IMPL_C_FILE,
			       "MI_VIF_IMPL_DisableChnPort", 1625, "1");
			BUG();
		}

		if (port == 0) {
			if (MHal_VIF_ChnDisable(chn) != 0) {
				if (MI_DEVICE_GetDebugLevel() != 0 ||
				    MI_DEVICE_IsDebugFuncMatch("MI_VIF_IMPL_DisableChnPort") ||
				    MI_DEVICE_IsDebugFileMatch(MI_VIF_IMPL_C_FILE))
					MI_SYS_LOG_IMPL_PrintLog("\033[1;31m[MI ERR ]: %s[%d]: ChnDisable failed!\n\033[0m",
								 "MI_VIF_IMPL_DisableChnPort",
								 1635);
				printk("[%s][%s][%d]Case %s BUG ON!!!\n",
				       MI_VIF_IMPL_C_FILE,
				       "MI_VIF_IMPL_DisableChnPort", 1636, "1");
				BUG();
			}
		} else {
			if (MHal_VIF_SubChnDisable(chn) != 0) {
				if (MI_DEVICE_GetDebugLevel() != 0 ||
				    MI_DEVICE_IsDebugFuncMatch("MI_VIF_IMPL_DisableChnPort") ||
				    MI_DEVICE_IsDebugFileMatch(MI_VIF_IMPL_C_FILE))
					MI_SYS_LOG_IMPL_PrintLog("\033[1;31m[MI ERR ]: %s[%d]: SubChnDisable failed!\n\033[0m",
								 "MI_VIF_IMPL_DisableChnPort",
								 1645);
				printk("[%s][%s][%d]Case %s BUG ON!!!\n",
				       MI_VIF_IMPL_C_FILE,
				       "MI_VIF_IMPL_DisableChnPort", 1646, "1");
				BUG();
			}
		}

		*(u32 *)(port_rec + 0x60) = 0;
		*(u32 *)(port_rec + 0x50) = 0;
		*(u32 *)(port_rec + 0x54) = 0;
	} else {
		if (MI_DEVICE_GetDebugLevel() > 1 ||
		    MI_DEVICE_IsDebugFuncMatch("MI_VIF_IMPL_DisableChnPort") ||
		    MI_DEVICE_IsDebugFileMatch(MI_VIF_IMPL_C_FILE))
			MI_SYS_LOG_IMPL_PrintLog("\033[1;33m[MI WRN ]: %s[%d]: the port has not been enabled\n\033[0m",
						 "MI_VIF_IMPL_DisableChnPort",
						 1658);
	}

	mutex_unlock(lock);

	if (MI_DEVICE_GetDebugLevel() > 3 ||
	    MI_DEVICE_IsDebugFuncMatch("MI_VIF_IMPL_DisableChnPort") ||
	    MI_DEVICE_IsDebugFileMatch(MI_VIF_IMPL_C_FILE))
		MI_SYS_LOG_IMPL_PrintLog("\033[1;36m<<<%s[%d] \n\033[0m",
					 "MI_VIF_IMPL_DisableChnPort", 1663);

	return 0;
}

/*
 * Drops one init reference. The last one disables all ports and devices, stops
 * the HAL, drains the queued buffers and unregisters the device from mi_sys.
 * The stock log strings name the inlined helpers _MI_VIF_FlushBuffer and
 * _MI_VIF_DestroyDevice.
 */
int MI_VIF_IMPL_DeInit(void)
{
	int chn;
	int ret;

	if (--*(u32 *)((char *)mi_vif_bss + 0x210) != 0) {
		if (MI_DEVICE_GetDebugLevel() != 0 ||
		    MI_DEVICE_IsDebugFuncMatch("MI_VIF_IMPL_DeInit") ||
		    MI_DEVICE_IsDebugFileMatch(MI_VIF_IMPL_C_FILE))
			MI_SYS_LOG_IMPL_PrintLog("\033[1;31m[MI ERR ]: %s[%d]: MI_VIF already DeInit, return ok !\n\033[0m",
						 "MI_VIF_IMPL_DeInit", 0x44a);
		return 0;
	}

	/*
	 * Vendor bug, fixed: MI_VIF_IMPL_Init() keeps the count raised when it
	 * cannot create the device, and closing the file then ended in BUG().
	 */
	if (!((u8 *)((char *)mi_vif_bss + 0x210))[0x4])
		return 0;
	for (chn = 0; chn < 16; chn++) {
		MI_VIF_IMPL_DisableChnPort(chn, 0);
		MI_VIF_IMPL_DisableChnPort(chn, 1);
	}

	MI_VIF_IMPL_DisableDev(0);
	MI_VIF_IMPL_DisableDev(1);
	MI_VIF_IMPL_DisableDev(2);
	MI_VIF_IMPL_DisableDev(3);

	if (MHal_VIF_StopMCU() != 0) {
		if (MI_DEVICE_GetDebugLevel() != 0 ||
		    MI_DEVICE_IsDebugFuncMatch("MI_VIF_IMPL_DeInit") ||
		    MI_DEVICE_IsDebugFileMatch(MI_VIF_IMPL_C_FILE))
			MI_SYS_LOG_IMPL_PrintLog("\033[1;31m[MI ERR ]: %s[%d]: MHal_VIF_StopMCU failed!\n\033[0m",
						 "MI_VIF_IMPL_DeInit", 0x45d);
		printk("[%s][%s][%d]Case %s BUG ON!!!\n",
		       MI_VIF_IMPL_C_FILE, "MI_VIF_IMPL_DeInit", 0x45e, "1");
		BUG();
	}

	if (MI_DEVICE_GetDebugLevel() > 3 ||
	    MI_DEVICE_IsDebugFuncMatch("_MI_VIF_FlushBuffer") ||
	    MI_DEVICE_IsDebugFileMatch(MI_VIF_IMPL_C_FILE))
		MI_SYS_LOG_IMPL_PrintLog("\033[1;36m>>>%s[%d] \n\033[0m",
					 "_MI_VIF_FlushBuffer", 0x317);

	for (chn = 0; chn < 16; chn++) {
		if (((u8 *)((char *)mi_vif_bss + 0x210))[(chn >> 2) * 0x540 + 0x4]) {
			if (((u8 *)((char *)mi_vif_bss + 0x210))[(chn >> 2) * 0x540 +
				       (chn & 3) * 0x13c + 0x18] == 1)
				MHal_VIF_ChnDisable(chn);
			if (((u8 *)((char *)mi_vif_bss + 0x210))[(chn >> 2) * 0x540 +
				       (chn & 3) * 0x13c + 0x98] == 1)
				MHal_VIF_SubChnDisable(chn);
		}
	}

	for (chn = 0; chn < 16; chn++) {
		if (((u8 *)((char *)mi_vif_bss + 0x210))[(chn >> 2) * 0x540 + 0x4]) {
			struct mutex *lock =
				(struct mutex *)(((u8 *)((char *)mi_vif_bss + 0x210)) +
						 (chn >> 2) * 0x540 +
						 (chn & 3) * 0x13c + 0x11c);

			mutex_lock(lock);
			if (((u8 *)((char *)mi_vif_bss + 0x210))[(chn >> 2) * 0x540 +
				       (chn & 3) * 0x13c + 0x18])
				_MI_VIF_FlushPortBuffer(chn, 0);
			/*
			 * Vendor bug, fixed: port 1 was flushed according to
			 * the enable flag of port 0 (+0x18, not +0x98).
			 */
			if (((u8 *)((char *)mi_vif_bss + 0x210))[(chn >> 2) * 0x540 +
				       (chn & 3) * 0x13c + 0x98])
				_MI_VIF_FlushPortBuffer(chn, 1);
			mutex_unlock(lock);
		}
	}

	if (MI_DEVICE_GetDebugLevel() > 3 ||
	    MI_DEVICE_IsDebugFuncMatch("_MI_VIF_FlushBuffer") ||
	    MI_DEVICE_IsDebugFileMatch(MI_VIF_IMPL_C_FILE))
		MI_SYS_LOG_IMPL_PrintLog("\033[1;36m<<<%s[%d] \n\033[0m",
					 "_MI_VIF_FlushBuffer", 0x337);

	if (MHal_VIF_Deinit() != 0) {
		if (MI_DEVICE_GetDebugLevel() != 0 ||
		    MI_DEVICE_IsDebugFuncMatch("MI_VIF_IMPL_DeInit") ||
		    MI_DEVICE_IsDebugFileMatch(MI_VIF_IMPL_C_FILE))
			MI_SYS_LOG_IMPL_PrintLog("\033[1;31m[MI ERR ]: %s[%d]: create MHal_VIF_Deinit failed!\n\033[0m",
						 "MI_VIF_IMPL_DeInit", 0x465);
		printk("[%s][%s][%d]Case %s BUG ON!!!\n",
		       MI_VIF_IMPL_C_FILE, "MI_VIF_IMPL_DeInit", 0x466, "1");
		BUG();
	}

	/* The message says "return ok", but this is a BUG(). See above. */
	if (!((u8 *)((char *)mi_vif_bss + 0x210))[0x4]) {
		if (MI_DEVICE_GetDebugLevel() > 4 ||
		    MI_DEVICE_IsDebugFuncMatch("_MI_VIF_DestroyDevice") ||
		    MI_DEVICE_IsDebugFileMatch(MI_VIF_IMPL_C_FILE))
			MI_SYS_LOG_IMPL_PrintLog("\033[1;32m[MI INFO]:%s[%d]: MI_VIF dev %u already deinit, return ok !\n\033[0m",
						 "_MI_VIF_DestroyDevice", 0x42e,
						 0);
		printk("[%s][%s][%d]Case %s BUG ON!!!\n",
		       MI_VIF_IMPL_C_FILE, "_MI_VIF_DestroyDevice", 0x42f,
		       "1");
		BUG();
	}

	ret = mi_sys_UnRegisterDev(*(void **)(((u8 *)((char *)mi_vif_bss + 0x210)) + 0x8));
	if (ret != 0) {
		if (MI_DEVICE_GetDebugLevel() != 0 ||
		    MI_DEVICE_IsDebugFuncMatch("_MI_VIF_DestroyDevice") ||
		    MI_DEVICE_IsDebugFileMatch(MI_VIF_IMPL_C_FILE))
			MI_SYS_LOG_IMPL_PrintLog("\033[1;31m[MI ERR ]: %s[%d]: mi_sys_UnRegisterDev :d%d %X\n\033[0m",
						 "_MI_VIF_DestroyDevice", 0x437,
						 0, ret);
	}

	*(void **)(((u8 *)((char *)mi_vif_bss + 0x210)) + 0x8) = NULL;
	((u8 *)((char *)mi_vif_bss + 0x210))[0x4] = 0;

	return 0;
}

/*
 * Fills the 0x1c-byte status of a VIF channel port: the enable byte at +0x0,
 * framerate at +0x8, vbfail at +0x10, width at +0x14 and height at +0x18. The
 * words at +0x4 (intCnt) and +0xc (lostInt) are logged but not written here.
 *
 * Vendor bug, fixed: the HAL looks the channel up in a table that only has
 * entries for 0 and 1, and any other channel made it follow a NULL pointer.
 */
int MI_VIF_IMPL_Query(u32 arg0, int arg1, u8 *arg2)
{
	/* Layout unknown. The bytes are why stock guards this stack frame. */
	union {
		u32 w[0x34 / 4];
		u8 raw[0x34];
	} stat;
	u8 *port;
	u8 ret;

	memset(&stat, 0, sizeof(stat));

	if (MI_DEVICE_GetDebugLevel() > 3 ||
	    MI_DEVICE_IsDebugFuncMatch("MI_VIF_IMPL_Query") ||
	    MI_DEVICE_IsDebugFileMatch(MI_VIF_IMPL_C_FILE))
		MI_SYS_LOG_IMPL_PrintLog("\033[1;36m>>>%s[%d] \nchn %d, port %d\n\033[0m",
					 "MI_VIF_IMPL_Query", 0x68f,
					 arg0, arg1);

	if ((int)arg0 < 0) {
		if (MI_DEVICE_GetDebugLevel() != 0 ||
		    MI_DEVICE_IsDebugFuncMatch("MI_VIF_IMPL_Query") ||
		    MI_DEVICE_IsDebugFileMatch(MI_VIF_IMPL_C_FILE))
			MI_SYS_LOG_IMPL_PrintLog("\033[1;31m[MI ERR ]: %s[%d]: %d para is too small [%d %d]!\n\033[0m",
						 "MI_VIF_IMPL_Query", 0x691,
						 arg0, 0, 16);
		return 0xa0062002;
	}

	if ((int)arg0 >= 16) {
		if (MI_DEVICE_GetDebugLevel() != 0 ||
		    MI_DEVICE_IsDebugFuncMatch("MI_VIF_IMPL_Query") ||
		    MI_DEVICE_IsDebugFileMatch(MI_VIF_IMPL_C_FILE))
			MI_SYS_LOG_IMPL_PrintLog("\033[1;31m[MI ERR ]: %s[%d]: %d para is too big! [%d %d]\n\033[0m",
						 "MI_VIF_IMPL_Query", 0x691,
						 arg0, 0, 16);
		return 0xa0062002;
	}

	if (arg0 > 1)
		return 0xa0062002;
	if (arg1 < 0) {
		if (MI_DEVICE_GetDebugLevel() != 0 ||
		    MI_DEVICE_IsDebugFuncMatch("MI_VIF_IMPL_Query") ||
		    MI_DEVICE_IsDebugFileMatch(MI_VIF_IMPL_C_FILE))
			MI_SYS_LOG_IMPL_PrintLog("\033[1;31m[MI ERR ]: %s[%d]: %d para is too small [%d %d]!\n\033[0m",
						 "MI_VIF_IMPL_Query", 0x692,
						 arg1, 0, 2);
		return 0xa0062080;
	}

	if (arg1 >= 2) {
		if (MI_DEVICE_GetDebugLevel() != 0 ||
		    MI_DEVICE_IsDebugFuncMatch("MI_VIF_IMPL_Query") ||
		    MI_DEVICE_IsDebugFileMatch(MI_VIF_IMPL_C_FILE))
			MI_SYS_LOG_IMPL_PrintLog("\033[1;31m[MI ERR ]: %s[%d]: %d para is too big! [%d %d]\n\033[0m",
						 "MI_VIF_IMPL_Query", 0x692,
						 arg1, 0, 2);
		return 0xa0062080;
	}

	if (arg2 == NULL) {
		if (MI_DEVICE_GetDebugLevel() != 0 ||
		    MI_DEVICE_IsDebugFuncMatch("MI_VIF_IMPL_Query") ||
		    MI_DEVICE_IsDebugFileMatch(MI_VIF_IMPL_C_FILE))
			MI_SYS_LOG_IMPL_PrintLog("\033[1;31m[MI ERR ]: %s[%d]: NULL pointer!!!\n\033[0m",
						 "MI_VIF_IMPL_Query", 0x693);
		return 0xa0062006;
	}

	if (MI_DEVICE_GetDebugLevel() > 4 ||
	    MI_DEVICE_IsDebugFuncMatch("MI_VIF_IMPL_Query") ||
	    MI_DEVICE_IsDebugFileMatch(MI_VIF_IMPL_C_FILE))
		MI_SYS_LOG_IMPL_PrintLog("\033[1;32m[MI INFO]:%s[%d]: ChnID:%d\tPortID: %d\n\033[0m",
					 "MI_VIF_IMPL_Query", 0x699,
					 arg0, arg1);

	port = ((u8 *)((char *)mi_vif_bss + 0x210)) + ((int)arg0 >> 2) * 0x540 + (arg0 & 3) * 0x13c +
	       arg1 * 0x80;

	arg2[0x0] = port[0x18];
	*(u32 *)(arg2 + 0x18) = *(u16 *)(port + 0x26);
	*(u32 *)(arg2 + 0x14) = *(u16 *)(port + 0x24);
	*(u32 *)(arg2 + 0x8) = *(u32 *)(port + 0x54);

	if (arg1 == 0)
		ret = MHal_VIF_ChnQuery(arg0, stat.w);
	else
		ret = MHal_VIF_SubChnQuery(arg0, stat.w);

	if (ret != 0) {
		*(u32 *)(arg2 + 0x10) = 0;
		printk("[%s][%s][%d]Case %s BUG ON!!!\n",
		       MI_VIF_IMPL_C_FILE, "MI_VIF_IMPL_Query", 0x6b3, "1");
		BUG();
	}

	*(u32 *)(arg2 + 0x10) = stat.w[0];

	if (MI_DEVICE_GetDebugLevel() > 3 ||
	    MI_DEVICE_IsDebugFuncMatch("MI_VIF_IMPL_Query") ||
	    MI_DEVICE_IsDebugFileMatch(MI_VIF_IMPL_C_FILE))
		MI_SYS_LOG_IMPL_PrintLog("\033[1;36m<<<%s[%d] \nenable %d, intCnt %d, framerate %d, lostInt %d, vbfail %d, pic(%dx%d)\n\033[0m",
					 "MI_VIF_IMPL_Query", 0x6b7, arg2[0x0],
					 *(u32 *)(arg2 + 0x4),
					 *(u32 *)(arg2 + 0x8),
					 *(u32 *)(arg2 + 0xc),
					 *(u32 *)(arg2 + 0x10),
					 *(u32 *)(arg2 + 0x14),
					 *(u32 *)(arg2 + 0x18));

	return 0;
}

/*
 * Copies count 8-byte entries {sensorPadId, planeid} from the user pointer
 * info, where the entry index is the VIF device id, records them in the
 * per-device state and passes the whole array to the HAL. Returns 0, or
 * 0xa0062006 if the buffer cannot be allocated.
 *
 * The parameter types follow the caller MI_VIF_IOCTL_SetDev2SnrPadMux, which
 * passes the payload word (the user pointer) as u32 and the count as a byte.
 *
 * Vendor bugs, fixed: a failed copy_from_user() was only logged, and the
 * zero-filled entries were still stored and applied; count was not checked
 * against the four devices, so a larger count wrote past the device records.
 *
 * Vendor behaviour kept: the HAL's return value is ignored. It refuses any count
 * but 2.
 */
int MI_VIF_IMPL_SetDev2SnrPadMux(u32 info, u8 count)
{
	unsigned long size = count * 8;
	u32 *map;
	unsigned long left;
	int i;

	if (count > 4)
		return 0xa0062003;
	map = vmalloc(size);
	if (!map) {
		if (MI_DEVICE_GetDebugLevel() != 0 ||
		    MI_DEVICE_IsDebugFuncMatch("MI_VIF_IMPL_SetDev2SnrPadMux") ||
		    MI_DEVICE_IsDebugFileMatch(MI_VIF_IMPL_C_FILE))
			MI_SYS_LOG_IMPL_PrintLog("\033[1;31m[MI ERR ]: %s[%d]: vmalloc size %d fail\n\033[0m",
						 "MI_VIF_IMPL_SetDev2SnrPadMux", 0x6c4,
						 size);
		return 0xa0062006;
	}

	left = copy_from_user(map, (const void __user *)info, size);
	if (left) {
		if (MI_DEVICE_GetDebugLevel() != 0 ||
		    MI_DEVICE_IsDebugFuncMatch("MI_VIF_IMPL_SetDev2SnrPadMux") ||
		    MI_DEVICE_IsDebugFileMatch(MI_VIF_IMPL_C_FILE))
			MI_SYS_LOG_IMPL_PrintLog("\033[1;31m[MI ERR ]: %s[%d]: copy from user Fail ret %d\n\033[0m",
						 "MI_VIF_IMPL_SetDev2SnrPadMux", 0x6cb,
						 left);
		vfree(map);
		return 0xa0062003;
	}

	for (i = 0; i < count; i++) {
		if (MI_DEVICE_GetDebugLevel() > 3 ||
		    MI_DEVICE_IsDebugFuncMatch("MI_VIF_IMPL_SetDev2SnrPadMux") ||
		    MI_DEVICE_IsDebugFileMatch(MI_VIF_IMPL_C_FILE))
			MI_SYS_LOG_IMPL_PrintLog("\033[1;36m>>>%s[%d] \nDevid %d, sensorPadId %d, planeid %d\n\033[0m",
						 "MI_VIF_IMPL_SetDev2SnrPadMux", 0x6d2,
						 i, map[i * 2], map[i * 2 + 1]);

		*(u32 *)(((u8 *)((char *)mi_vif_bss + 0x210)) + i * 0x540 + 0x53c) = map[i * 2];
		*(u32 *)(((u8 *)((char *)mi_vif_bss + 0x210)) + i * 0x540 + 0x540) = map[i * 2 + 1];
	}

	MHal_VIF_SetVIFDev2SensorPadMux(map, i);
	vfree(map);

	return 0;
}

/* No result of proc_mkdir() or proc_create_data() is checked. */
int __init init_module(void)
{
	struct proc_dir_entry **dir =
		(struct proc_dir_entry **)(((u8 *)((char *)&mi_vif_data + 0x0)) + 0x58);

	INIT_LIST_HEAD((struct list_head *)((char *)((char *)&mi_vif_data + 0x50)));

	*dir = proc_mkdir("mi_vif",
			  (struct proc_dir_entry *)MI_DEVICE_GetProcModuleDir());
	(*(struct proc_dir_entry * *)((char *)mi_vif_bss + 0x200)) = proc_create_data("debug_level", 0640, *dir,
				      &mi_device_number_ops,
				      ((u8 *)((char *)&mi_vif_data + 0x0)) + 0x4c);
	(*(struct proc_dir_entry * *)((char *)mi_vif_bss + 0x204)) = proc_create_data("debug_file", 0640, *dir,
				      &mi_device_debug_file_ops, ((char *)((char *)mi_vif_bss + 0x0)));
	(*(struct proc_dir_entry * *)((char *)mi_vif_bss + 0x208)) = proc_create_data("debug_func", 0640, *dir,
				      &mi_device_debug_func_ops, ((char *)((char *)mi_vif_bss + 0x100)));
	(*(struct proc_dir_entry * *)((char *)mi_vif_bss + 0x20c)) = proc_create_data("module_version_file", 0640, *dir,
				      &mi_device_version_ops,
				      "Sigmastar Module version: project_commit.e95b2e40 sdk_commit.7b7bb9706 build_time.20200730094008");

	MI_COMMON_Print("module [%s] init\n", "vif");

	return MI_DEVICE_Register((struct mi_device *)((char *)((char *)&mi_vif_data + 0x50)));
}

void __exit cleanup_module(void)
{
	proc_remove((*(struct proc_dir_entry * *)((char *)mi_vif_bss + 0x200)));
	proc_remove((*(struct proc_dir_entry * *)((char *)mi_vif_bss + 0x204)));
	proc_remove((*(struct proc_dir_entry * *)((char *)mi_vif_bss + 0x208)));
	proc_remove((*(struct proc_dir_entry * *)((char *)mi_vif_bss + 0x20c)));
	proc_remove(*(struct proc_dir_entry **)(((u8 *)((char *)&mi_vif_data + 0x0)) + 0x58));
	MI_DEVICE_Unregister((struct mi_device *)((char *)((char *)&mi_vif_data + 0x50)));
}

module_param_string(debug_func, (char *)mi_vif_bss + 0x100, 256, 0644);
module_param_string(debug_file, (char *)mi_vif_bss, 256, 0644);
module_param_named(debug_level, mi_vif_data.debug_level, uint, 0644);
module_param_named(vif_support_irq, *(bool *)(mi_vif_bss + 0x1720), bool, 0644);
MODULE_PARM_DESC(vif_support_irq, "0 (vif supports irq), 1 (vif does not support irq)");
module_param_named(thread_priority, *(int *)(mi_vif_bss + 0x171c), int, 0644);
MODULE_PARM_DESC(thread_priority, "set vif work thread priority");

MODULE_LICENSE("GPL v2");
MODULE_AUTHOR("Sigmastar");
