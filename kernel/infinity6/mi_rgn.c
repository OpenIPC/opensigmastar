// SPDX-License-Identifier: GPL-2.0
/*
 * mi_rgn.ko for SigmaStar infinity6 (SSC323, SSC325), rebuilt from SigmaStar's
 * 4.9.84 module. Builds against OpenIPC's sigmastar-infinity6 kernel with
 * infinity6-ssc009a.config.
 *
 * "Stock" in the comments means SigmaStar's binary. "Vendor bug" comments mark
 * its faults; docs/infinity6-vendor-bugs.md lists them.
 *
 * Struct and field names are inferred from use. Unused members are unknown.
 */
#include <asm/uaccess.h>
#include <linux/atomic.h>
#include <linux/bug.h>
#include <linux/err.h>
#include <linux/fs.h>
#include <linux/gfp.h>
#include <linux/kernel.h>
#include <linux/ktime.h>
#include <linux/list.h>
#include <linux/mutex.h>
#include <linux/printk.h>
#include <linux/proc_fs.h>
#include <linux/semaphore.h>
#include <linux/seq_file.h>
#include <linux/slab.h>
#include <linux/string.h>
#include <linux/time64.h>
#include <linux/types.h>
#include <linux/uaccess.h>
#include <linux/workqueue.h>
#include <linux/module.h>
#include <linux/moduleparam.h>

#include "mi_common.h"

struct mi_device;

#define RGN_BITMAP_LOG_ENABLED(name, level) \
	(MI_DEVICE_GetDebugLevel() > (level) || \
	 MI_DEVICE_IsDebugFuncMatch(name) || MI_DEVICE_IsDebugFileMatch(file))
#define RGN_WINDOW_LOG_ENABLED(name, level) \
	(MI_DEVICE_GetDebugLevel() > (level) || \
	 MI_DEVICE_IsDebugFuncMatch(name) || MI_DEVICE_IsDebugFileMatch(file))
#define RGN_WORD(base, offset) (*(u32 *)((u8 *)(base) + (offset)))
#define RGN_BYTE(base, offset) (*((u8 *)(base) + (offset)))
#define RGN_LIST(base, offset) ((struct list_head *)((u8 *)(base) + (offset)))
#define RGN_PA(base, offset) ((u64)RGN_WORD(base, offset) | ((u64)RGN_WORD(base, (offset) + 4) << 32))
#define RGN_LOG(level, match, fmt, name, line, ...) \
	do { \
		if (MI_DEVICE_GetDebugLevel() > (level) || \
		    MI_DEVICE_IsDebugFuncMatch(match) || \
		    MI_DEVICE_IsDebugFileMatch(file)) \
			MI_SYS_LOG_IMPL_PrintLog(fmt, name, line, ##__VA_ARGS__); \
	} while (0)
#define RGN_ASSERT(condition, name, line, expression) \
	do { \
		if (condition) { \
			printk("[%s][%s][%d]Case %s BUG ON!!!\n", file, name, line, expression); \
			BUG(); \
		} \
	} while (0)
#define RGN_FREE(ptr) \
	do { \
		mi_rgn_MemFreeCnt((int)(ptr), 1); \
		kfree(ptr); \
	} while (0)

extern void MHAL_RGN_CoverDeinit(void);
extern int MHAL_RGN_CoverDisable(u32 cover, u32 layer);
extern int MHAL_RGN_CoverEnable(u32 cover, u32 layer);
extern void MHAL_RGN_CoverInit(void);
extern int MHAL_RGN_CoverSetColor(u32 cover, u32 layer, u32 color);
extern int MHAL_RGN_CoverSetWindow(u32 cover, u32 layer, u32 x, u32 y, u32 width, u32 height);
extern u32 MHAL_RGN_GetChipCapability(u32 selector, u32 format);
extern void MHAL_RGN_GopDeinit(void);
extern int MHAL_RGN_GopGwinDisable(u32 gop, u32 window);
extern int MHAL_RGN_GopGwinEnable(u32 gop, u32 window);
extern int MHAL_RGN_GopGwinSetBuffer(u32 gop, u32 window, u64 address);
extern int MHAL_RGN_GopGwinSetPixelFormat(u32 gop, u32 window, u32 format);
extern int MHAL_RGN_GopGwinSetWindow(u32 gop, u32 window, u32 width, u32 height, u32 pitch, u32 x, u32 y);
extern void MHAL_RGN_GopInit(void);
extern int MHAL_RGN_GopSetAlphaType(u32 gop, u32 window, u32 type, u8 alpha);
extern int MHAL_RGN_GopSetAlphaZeroOpaque(u32 gop, u8 enabled, u8 opaque, u32 format);
extern void MHAL_RGN_GopSetArgb1555AlphaVal(int, int, int, int);
extern int MHAL_RGN_GopSetBaseWindow(u32 gop, const u32 *src, const u32 *dst);
extern void MHAL_RGN_GopSetColorInverseEnable(int, int);
extern int MHAL_RGN_GopSetColorInverseParam(u32 gop, u32 index, u32 word0, u32 word1, u32 word2, u32 word3, u16 last);
extern int MHAL_RGN_GopSetColorInverseUpdate(u32 gop);
extern int MHAL_RGN_GopSetColorkey(u32 gop, u8 enabled, u8 r, u8 g, u8 b);
extern int MHAL_RGN_GopSetMirFlip(u32 gop, u32 mode);
extern void MHAL_RGN_GopSetPalette(u32 gop, u8 a, u8 b, u8 c, u8 d, u8 index);
extern int MHAL_RGN_SetupCmdQ(void *cmdq, int module);
extern void MI_COMMON_Print(const char *format, ...);
extern struct proc_dir_entry *MI_COMMON_RealGetSelfDir(struct proc_dir_entry *dir);
extern int MI_SYS_FlushInvCache(u32 arg0, u32 arg1);
extern void MI_SYS_LOG_IMPL_PrintLog(const char *fmt, ...);
extern int MI_SYS_Mmap(u32 arg0, u32 arg1, u32 arg2, u32 *out, u8 arg4);
extern int MI_SYS_Munmap(u32 arg0, u32 arg1);
extern u32 mi_sys_BufBlitPa(void *arg0, u16 *arg1, void *arg2, u16 *arg3);
extern u32 mi_sys_BufFillPa(void *buf, u32 color, const u16 *rect);
extern int mi_sys_MMA_Alloc(char *heap_name, char *name, u32 u32blkSize, u64 *phyAddr);
extern int mi_sys_MMA_Free(u32 phys_lo, u32 phys_hi);
extern u32 mi_sys_MemsetPa(u64 pa, u32 val, u32 len);
extern int mi_sys_PrivateDevChnHeapAlloc(u32 module, u32 dev, u32 chn, const char *name, u32 size, u64 *phyAddr, u8 flag);
extern u32 mi_sys_PrivateDevChnHeapFree(int arg0, int arg1, int arg2, u32 arg3, u32 arg4, u32 arg5);
extern u32 mi_sys_RegistCommand(u32 arg0, u32 arg1, u32 arg2, int arg3);
extern void *mi_sys_RegisterDev(void *dev_info, void *arg1, void *proc_ops, struct proc_dir_entry *dir);
extern int mi_sys_UnRegisterDev(void *handle);
extern int mi_sys_UnVmap(void *pVirtAddr);
extern int mi_sys_VFlushInvCache(u32 arg0, u32 arg1);
extern void *mi_sys_Vmap(u64 phyAddr, u32 u32Size, u32 bCache);
extern int _MI_RGN_IMPL_OnHelp(int (*print)(u32, struct seq_file *, const char *, ...), struct seq_file *m);

int MI_RGN_Init(u32 palette_addr);
int MI_RGN_DeInit(void);
int MI_RGN_Destroy(u32 handle);
int MI_RGN_Create(u32 handle, const u32 *attr);
int MI_RGN_GetAttr(u32 handle, u32 *attr);
int MI_RGN_SetBitMap(u32 handle, const u32 *bitmap);
int MI_RGN_AttachToChn(u32 handle, const u32 *port, const u32 *attr);
int MI_RGN_DetachFromChn(u32 handle, const u32 *channel);
int MI_RGN_SetDisplayAttr(u32 handle, const u32 *port, const u32 *attr);
int MI_RGN_GetDisplayAttr(u32 handle, const u32 *port, u32 *attr);
int MI_RGN_ScaleRect(const u32 *rect, const u32 *arg2, const u32 *arg3);
int MI_RGN_GetCanvasInfo(int handle, int *info);
int MI_RGN_UpdateCanvas(int handle);
u32 MI_RGN_IOCTL_ScaleRect(u8 *context, u32 *args);
u32 MI_RGN_IOCTL_UpdateCanvas(void *context, u32 *args);
u32 MI_RGN_IOCTL_GetCanvasInfo(void *context, u32 *args);
int MI_RGN_IOCTL_GetDisplayAttr(u32 *context, u32 *args);
int MI_RGN_IOCTL_SetDisplayAttr(void *context, u32 *args);
int MI_RGN_IOCTL_DetachFromChn(u8 *context, u32 *args);
int MI_RGN_IOCTL_AttachToChn(u8 *context, u32 *args);
u32 MI_RGN_IOCTL_SetBitMap(void *context, u32 *args);
u32 MI_RGN_IOCTL_GetAttr(void *context, u32 *args);
int MI_RGN_IOCTL_Destroy(u8 *context, u32 *args);
int MI_RGN_IOCTL_Create(u8 *context, u32 *args);
int MI_RGN_IOCTL_DeInit(u8 *context);
int MI_RGN_IOCTL_Init(u8 *context, u32 *args);
void mi_rgn_process_exit(u32 *client);
void mi_rgn_process_init(int *client, u32 arg2, u32 arg3, u32 arg4);
u32 MI_DEVICE_WrapperFunction(u32 cmd);
u32 MI_DEVICE_GetDebugLevel(void);
bool MI_DEVICE_IsDebugFileMatch(const char *name);
bool MI_DEVICE_IsDebugFuncMatch(const char *name);
u32 MI_DEVICE_Instance(void);
u32 MI_DEVICE_GetSelfDir(void);
int _MI_RGN_IMPL_GetCapability(void (*print)(void *, u32, const char *, ...), u32 arg);
int _MI_RGN_IMPL_OnHelp(int (*print)(u32, struct seq_file *, const char *, ...), struct seq_file *m);
u32 _MI_RGN_IMPL_GetWindowListData(void *owner, int *port, void **point);
u32 _MI_RGN_IMPL_CheckOsdPosAttr(u32 *point, u32 format);
u32 _MI_RGN_IMPL_CheckCoverAttr(u32 *point, u32 *cover);
int _MI_RGN_IMPL_SetColorKeyMask(u32 arg1, u32 arg2, u32 arg3, u32 arg4, void *arg5);
int _MI_RGN_IMPL_SetFbListMaxCnt(u32 arg1, u32 arg2, u32 arg3, u32 arg4, char **argv);
int _MI_RGN_IMPL_SetDispOnOff(u32 arg1, u32 arg2, u32 arg3, u32 arg4, char **argv);
int _MI_RGN_IMPL_SetRgnScale(u32 arg0, u32 arg1, u32 arg2, u32 arg3, char **argv);
u32 _MI_RGN_IMPL_SetMirFlipMode(u32 arg1, u32 arg2, u32 arg3, u32 arg4, char **argv);
int _MI_RGN_IMPL_DumpBufUsedInfo(void (*print)(void *, u32, const char *, ...), u32 arg);
int _MI_RGN_IMPL_DumpRegionAttr(void (*print)(void *, u32, const char *, ...), u32 arg);
int _MI_RGN_IMPL_WriteFile(const char *path, const void *buffer, size_t length);
u32 mi_rgn_DivpProcess(u32 *cmd, u32 arg2, u32 *fence);
u32 mi_rgn_VpeProcess(u32 *cmd, u32 arg2, u32 *fence);
u32 _MI_RGN_IMPL_GetHandleListData(u32 handle, void **point);
u32 _MI_RGN_IMPL_ForceUpdate(int (*print)(void *, void *, const char *, ...), void *context, u32 arg3, u32 arg4, char **argv);
int _MI_RGN_IMPL_CheckOsdColorInvAttr(u8 *attr, u32 *size);
u32 _MI_RGN_IMPL_CheckOsdAlphaAttr(const u32 *attr);
u32 mi_rgn_NotifyFenceDone(u32 arg, u32 packed);
int mi_rgn_Deinit(void);
u32 mi_rgn_Init(void);
u32 MI_RGN_IMPL_GetAttr(u32 handle, u32 *attr);
u32 MI_RGN_IMPL_SetBitMap(u32 handle, u32 *bitmap);
u32 MI_RGN_IMPL_GetCanvasInfo(u32 handle, u32 *info);
u32 MI_RGN_IMPL_UpdateCanvas(u32 handle);
u32 MI_RGN_IMPL_ScaleRect(u32 *channel_port, u32 *input, u32 *output);
int MI_RGN_IMPL_SetDisplayAttr(u32 handle, u32 *port, u32 *attr);
int MI_RGN_IMPL_GetDisplayAttr(u32 handle, u32 *port, u32 *attr);
void mi_rgn_MemAllocCnt(void *ptr, u32 size, int kind);
int _MI_RGN_IMPL_GetDumpListHead(u8 *chn_port, void **out);
void mi_rgn_MemCntPrint(void);
void mi_rgn_MemFreeCnt(int addr, int kind);
int MI_RGN_IMPL_Init(u32 palette_addr);
int _MI_RGN_IMPL_DumpColorInvertAttr(void (*print)(void *, u32, const char *, ...), u32 arg);
int _MI_RGN_IMPL_DumpPalette(void (*print)(void *, u32, const char *, ...), u32 arg);
u32 _MI_RGN_IMPL_DumpFrontBufToFile(int (*print)(void *, void *, const char *, ...), void *context, u32 arg3, u32 arg4, char **argv);
u32 _MI_RGN_IMPL_DumpRgnBufToFile(int (*print)(void *, void *, const char *, ...), void *context, u32 arg3, u32 arg4, char **argv);
int _MI_RGN_IMPL_DumpChannelPortInfo(void (*print)(void *, u32, const char *, ...), u32 arg);
int _MI_RGN_IMPL_OnDumpDevAttr(void *arg1, void *arg2, void *arg3, void *arg4);
int MI_RGN_IMPL_DeInit(void);
int MI_RGN_IMPL_Create(u32 handle, int *attributes);
u32 MI_RGN_IMPL_Destroy(u32 handle);
int MI_RGN_IMPL_AttachToChn(u32 handle, int *port, u8 *attr);
int MI_RGN_IMPL_DetachFromChn(u32 handle, u32 *port);
s64 mi_rgn_GetCurTime(void);
bool _mi_rgn_drv_check_canvasinfo_empty(const u32 *canvas);
void _mi_rgn_drv_buf_set_color_key_mask(u32 mask);
int _mi_rgn_drv_get_chport_list_head(int *port, void **head);
int _mi_rgn_drv_scale_rect(int *port, u32 *src, u32 *dst);
int _mi_rgn_drv_window_getchport(void *window, u32 *chport);
int _mi_rgn_drv_window_getattr(void *window, u32 *attr);
int mi_rgn_DrvGetInstance(void *window_ops, u32 *buffer_ops);
int _mi_rgn_drv_set_color_key(u32 color_key, u8 enabled);
int _mi_rgn_drv_pre_queue_del_work(u32 *buffer, int index, struct list_head *head);
int _mi_rgn_drv_clear_front_buffer(u32 index, int *port);
int _mi_rgn_drv_update_front_buffer(u32 idx, int *port, u8 *attr, u32 *front);
int _mi_rgn_drv_set_disp_on_off(int *port, u32 index, u32 enabled);
int _mi_rgn_drv_get_scalinginfo(int *port, u32 *canvas_win, u32 *screen_win);
int _mi_rgn_drv_get_frontbufferinfo(u32 idx, int *port, u32 *front, u32 *point, u8 *show, u32 *alpha, u8 *mul_count, u8 *osd_count);
int _mi_rgn_drv_window_blitosd_front_buffer(void *window);
int _mi_rgn_drv_calpixstride(u32 format, u32 *width);
int _mi_rgn_drv_caculate_frontbuffer_size(struct list_head *head);
int _mi_rgn_cal_frontbuffer(void *arg1, u8 *window, u8 **buffers);
int _mi_rgn_drv_get_capability(u8 *capability);
u32 _mi_rgn_drv_init_buf(u32 *buffer);
int _mi_rgn_drv_misys_buf_alloc(u32 *canvas, char *heap_name, char *name, u8 flag);
u32 _mi_rgn_drv_buf_fill(u32 *surface, u32 *size, u32 *pos, u32 color);
int _mi_rgn_drv_blit_buffer(u32 *to, u32 *from, u32 *pos);
void _mi_rgn_drv_dequeue_draw_work(struct work_struct *work);
u32 _mi_rgn_drv_window_set_palette(const void *palette);
int _mi_rgn_drv_window_update(int *port, u32 *size, int update, u32 mirror, void *cmdq, u32 arg6, u8 arg7);
u32 _mi_rgn_drv_window_get_palette(void *destination);
int _mi_rgn_drv_set_fb_list_cnt(int *port, u8 override_count, u8 max_count);
u32 _mi_rgn_drv_window_wait_for_buffer_ready(void *window, u32 arg2);
int _mi_rgn_drv_window_check_front_buffer_busy(void *window);
int _mi_rgn_drv_window_setattr(int *window, int *attr);
int _mi_rgn_drv_window_destroy(int *window);
int _mi_rgn_drv_window_create(int *window, int *port, int *display_attr, int *region_attr, int *back_buffer);
int _mi_rgn_drv_misys_buf_del(u32 *canvas);
u32 _mi_rgn_drv_clear_wq_and_frontbuffer(int *port);
int _mi_rgn_drv_enqueue_buf_init_opt(const u32 *canvas, struct list_head *head);
int _mi_rgn_drv_rebuild_frontbuffer(u8 *head, int *port, int synchronous);
int _mi_rgn_drv_window_display(int *port);
int _mi_rgn_drv_update_buf(u32 sequence, int *port);
int _mi_rgn_drv_buf_done(u32 sequence, int *port);
u32 mi_rgn_drv_init_buf_work(void);
u32 mi_rgn_DrvInit(void);
u32 mi_rgn_drv_deinit_buf_work(void);
int mi_rgn_DrvDeinit(void);
int init_module(void);
void cleanup_module(void);

static u8 mi_rgn_bss[0x3b41] __aligned(8);

/*
 * The initialised objects, one block so that it keeps the stock .data layout.
 * Members named after their offset had no symbol. The records in .bss have not
 * been typed; the functions reach them at their stock offsets.
 */
static struct {
	struct semaphore sem_0;                           /* 0x000 */
	struct mutex lock;                                /* 0x01c */
	mi_ioctl_fn ioctls[13];                           /* 0x040 */
	unsigned int debug_level;                         /* 0x074 */
	struct mi_device dev;                             /* 0x078 */
	struct list_head list_a0;                         /* 0x0a0 */
	unsigned long words_a8[26];                       /* 0x0a8 */
	struct semaphore sem_110;                         /* 0x110 */
	struct semaphore sem_12c;                         /* 0x12c */
	struct list_head list_148;                        /* 0x148 */
	unsigned long words_150[2];                       /* 0x150 */
	struct semaphore sem_158;                         /* 0x158 */
	struct list_head list_174;                        /* 0x174 */
	unsigned long words_17c[1];                       /* 0x17c */
	u8 byte_180;                                      /* 0x180 */
} mi_rgn_data = {
	.sem_0 = __SEMAPHORE_INITIALIZER(mi_rgn_data.sem_0, 1),
	.lock = __MUTEX_INITIALIZER(mi_rgn_data.lock),
	.ioctls = {
		(mi_ioctl_fn)MI_RGN_IOCTL_Init,
		(mi_ioctl_fn)MI_RGN_IOCTL_DeInit,
		(mi_ioctl_fn)MI_RGN_IOCTL_Create,
		(mi_ioctl_fn)MI_RGN_IOCTL_Destroy,
		(mi_ioctl_fn)MI_RGN_IOCTL_GetAttr,
		(mi_ioctl_fn)MI_RGN_IOCTL_SetBitMap,
		(mi_ioctl_fn)MI_RGN_IOCTL_AttachToChn,
		(mi_ioctl_fn)MI_RGN_IOCTL_DetachFromChn,
		(mi_ioctl_fn)MI_RGN_IOCTL_SetDisplayAttr,
		(mi_ioctl_fn)MI_RGN_IOCTL_GetDisplayAttr,
		(mi_ioctl_fn)MI_RGN_IOCTL_GetCanvasInfo,
		(mi_ioctl_fn)MI_RGN_IOCTL_UpdateCanvas,
		(mi_ioctl_fn)MI_RGN_IOCTL_ScaleRect,
	},
	.debug_level = 2,
	.dev = {
		.name = "rgn",
		.ioctls = mi_rgn_data.ioctls,
		.nr_ioctls = 13,
		.open = (void (*)(void *))mi_rgn_process_init,
		.release = (void (*)(void *))mi_rgn_process_exit,
	},
	.list_a0 = LIST_HEAD_INIT(mi_rgn_data.list_a0),
	.sem_110 = __SEMAPHORE_INITIALIZER(mi_rgn_data.sem_110, 1),
	.sem_12c = __SEMAPHORE_INITIALIZER(mi_rgn_data.sem_12c, 1),
	.list_148 = LIST_HEAD_INIT(mi_rgn_data.list_148),
	.sem_158 = __SEMAPHORE_INITIALIZER(mi_rgn_data.sem_158, 1),
	.list_174 = LIST_HEAD_INIT(mi_rgn_data.list_174),
	.words_17c = {
		[0] = 0x23232323,
	},
	.byte_180 = 0x1,
};

_Static_assert(offsetof(typeof(mi_rgn_data), sem_0) == 0x0, "sem_0");
_Static_assert(offsetof(typeof(mi_rgn_data), lock) == 0x1c, "lock");
_Static_assert(offsetof(typeof(mi_rgn_data), ioctls) == 0x40, "ioctls");
_Static_assert(offsetof(typeof(mi_rgn_data), debug_level) == 0x74, "debug_level");
_Static_assert(offsetof(typeof(mi_rgn_data), dev) == 0x78, "dev");
_Static_assert(offsetof(typeof(mi_rgn_data), list_a0) == 0xa0, "list_a0");
_Static_assert(offsetof(typeof(mi_rgn_data), words_a8) == 0xa8, "words_a8");
_Static_assert(offsetof(typeof(mi_rgn_data), sem_110) == 0x110, "sem_110");
_Static_assert(offsetof(typeof(mi_rgn_data), sem_12c) == 0x12c, "sem_12c");
_Static_assert(offsetof(typeof(mi_rgn_data), list_148) == 0x148, "list_148");
_Static_assert(offsetof(typeof(mi_rgn_data), words_150) == 0x150, "words_150");
_Static_assert(offsetof(typeof(mi_rgn_data), sem_158) == 0x158, "sem_158");
_Static_assert(offsetof(typeof(mi_rgn_data), list_174) == 0x174, "list_174");
_Static_assert(offsetof(typeof(mi_rgn_data), words_17c) == 0x17c, "words_17c");
_Static_assert(offsetof(typeof(mi_rgn_data), byte_180) == 0x180, "byte_180");

int MI_RGN_Init(u32 palette_addr)
{
	u32 context[4];
	int (*handler)(void *, void *);
	int result;

	memset(context, 0, sizeof(context));
	handler = (int (*)(void *, void *))MI_DEVICE_WrapperFunction(0x40046900);
	result = handler(context, &palette_addr);
	if (context[2])
		mutex_unlock((struct mutex *)context[2]);
	return result;
}

EXPORT_SYMBOL(MI_RGN_Init);

int MI_RGN_DeInit(void)
{
	void *context[4];
	int (*handler)(void *, void *);
	int result;

	memset(context, 0, sizeof(context));
	handler = (int (*)(void *, void *))MI_DEVICE_WrapperFunction(0x6901);
	result = handler(context, NULL);
	if (context[2])
		mutex_unlock(context[2]);
	return result;
}

EXPORT_SYMBOL(MI_RGN_DeInit);

int MI_RGN_Destroy(u32 handle)
{
	u32 context[4];
	int (*handler)(void *, void *);
	int result;

	memset(context, 0, sizeof(context));
	handler = (int (*)(void *, void *))MI_DEVICE_WrapperFunction(0x40046903);
	result = handler(context, &handle);
	if (context[2])
		mutex_unlock((struct mutex *)context[2]);
	return result;
}

EXPORT_SYMBOL(MI_RGN_Destroy);

int MI_RGN_Create(u32 handle, const u32 *attr)
{
	void *ctx[4];
	u32 payload[5];
	int (*handler)(void *, void *);
	int ret;

	memset(payload, 0, sizeof(payload));
	memcpy(&payload[1], attr, 4 * sizeof(u32));
	payload[0] = handle;
	memset(ctx, 0, sizeof(ctx));
	handler = (int (*)(void *, void *))MI_DEVICE_WrapperFunction(0x40146902);
	ret = handler(ctx, payload);
	if (ctx[2])
		mutex_unlock(ctx[2]);
	return ret;
}

EXPORT_SYMBOL(MI_RGN_Create);

int MI_RGN_GetAttr(u32 handle, u32 *attr)
{
	void *ctx[4];
	u32 payload[5];
	int (*handler)(void *, void *);
	int ret;

	memset(payload, 0, sizeof(payload));
	memcpy(payload + 1, attr, 4 * sizeof(u32));
	payload[0] = handle;
	memset(ctx, 0, sizeof(ctx));
	handler = (int (*)(void *, void *))MI_DEVICE_WrapperFunction(0xc0146904);
	ret = handler(ctx, payload);
	if (ctx[2])
		mutex_unlock(ctx[2]);
	if (!ret)
		memcpy(attr, payload + 1, 4 * sizeof(u32));
	return ret;
}

EXPORT_SYMBOL(MI_RGN_GetAttr);

int MI_RGN_SetBitMap(u32 handle, const u32 *bitmap)
{
	void *ctx[4];
	u32 payload[5];
	int (*handler)(void *, void *);
	int ret;

	memset(payload, 0, sizeof(payload));
	memcpy(&payload[1], bitmap, 4 * sizeof(u32));
	payload[0] = handle;
	memset(ctx, 0, sizeof(ctx));
	handler = (int (*)(void *, void *))MI_DEVICE_WrapperFunction(0x40146905);
	ret = handler(ctx, payload);
	if (ctx[2])
		mutex_unlock(ctx[2]);
	return ret;
}

EXPORT_SYMBOL(MI_RGN_SetBitMap);

int MI_RGN_AttachToChn(u32 handle, const u32 *port, const u32 *attr)
{
	void *ctx[4];
	u32 payload[15];
	int (*handler)(void *, void *);
	int ret;

	memset(payload, 0, sizeof(payload));
	payload[0] = handle;
	memcpy(payload + 1, port, 4 * sizeof(u32));
	memcpy(payload + 5, attr, 10 * sizeof(u32));
	memset(ctx, 0, sizeof(ctx));
	handler = (int (*)(void *, void *))MI_DEVICE_WrapperFunction(0x403c6906);
	ret = handler(ctx, payload);
	if (ctx[2])
		mutex_unlock(ctx[2]);
	return ret;
}

EXPORT_SYMBOL(MI_RGN_AttachToChn);

int MI_RGN_DetachFromChn(u32 handle, const u32 *channel)
{
	void *ctx[4];
	u32 payload[5];
	int (*handler)(void *, void *);
	int ret;

	memset(payload, 0, sizeof(payload));
	memcpy(&payload[1], channel, 4 * sizeof(u32));
	payload[0] = handle;
	memset(ctx, 0, sizeof(ctx));
	handler = (int (*)(void *, void *))MI_DEVICE_WrapperFunction(0x40146907);
	ret = handler(ctx, payload);
	if (ctx[2])
		mutex_unlock(ctx[2]);
	return ret;
}

EXPORT_SYMBOL(MI_RGN_DetachFromChn);

int MI_RGN_SetDisplayAttr(u32 handle, const u32 *port, const u32 *attr)
{
	void *ctx[4];
	u32 payload[15];
	int (*handler)(void *, void *);
	int ret;

	memset(payload, 0, sizeof(payload));
	payload[0] = handle;
	memcpy(payload + 1, port, 4 * sizeof(u32));
	memcpy(payload + 5, attr, 10 * sizeof(u32));
	memset(ctx, 0, sizeof(ctx));
	handler = (int (*)(void *, void *))MI_DEVICE_WrapperFunction(0x403c6908);
	ret = handler(ctx, payload);
	if (ctx[2])
		mutex_unlock(ctx[2]);
	return ret;
}

EXPORT_SYMBOL(MI_RGN_SetDisplayAttr);

int MI_RGN_GetDisplayAttr(u32 handle, const u32 *port, u32 *attr)
{
	void *ctx[4];
	u32 payload[15];
	int (*handler)(void *, void *);
	int ret;

	memset(payload, 0, sizeof(payload));
	payload[0] = handle;
	memcpy(payload + 1, port, 4 * sizeof(u32));
	memset(ctx, 0, sizeof(ctx));
	handler = (int (*)(void *, void *))MI_DEVICE_WrapperFunction(0xc03c6909);
	ret = handler(ctx, payload);
	if (ctx[2])
		mutex_unlock(ctx[2]);
	if (!ret)
		memcpy(attr, payload + 5, 10 * sizeof(u32));
	return ret;
}

EXPORT_SYMBOL(MI_RGN_GetDisplayAttr);

int MI_RGN_ScaleRect(const u32 *rect, const u32 *arg2, const u32 *arg3)
{
	void *ctx[4];
	u32 payload[8];
	int (*handler)(void *, void *);
	int ret;

	memset(payload, 0, sizeof(payload));
	memcpy(payload, rect, 4 * sizeof(u32));
	memcpy(payload + 4, arg2, 2 * sizeof(u32));
	memcpy(payload + 6, arg3, 2 * sizeof(u32));
	memset(ctx, 0, sizeof(ctx));
	handler = (int (*)(void *, void *))MI_DEVICE_WrapperFunction(0x4020690c);
	ret = handler(ctx, payload);
	if (ctx[2])
		mutex_unlock(ctx[2]);
	return ret;
}

EXPORT_SYMBOL(MI_RGN_ScaleRect);

int MI_RGN_GetCanvasInfo(int handle, int *info)
{
	u32 args[10] = { 0 };
	u32 context[4];
	u32 *entry = (u32 *)(((u8 *)((char *)mi_rgn_bss + 0x0)) + handle * 8);
	int (*handler)(void *, void *);
	int result;

	args[0] = handle;
	memset(context, 0, sizeof(context));
	handler = (int (*)(void *, void *))MI_DEVICE_WrapperFunction(0xc028690a);
	result = handler(context, args);
	if (context[2])
		mutex_unlock((struct mutex *)context[2]);
	if (result)
		return result;
	down((struct semaphore *)((u8 *)((char *)&mi_rgn_data + 0x0)));
	if (!entry[0]) {
		u32 size = args[6] * args[7];

		context[0] = 0;
		result = MI_SYS_Mmap(args[2], args[3], size, context, 1);
		if (result || !context[0]) {
			up((struct semaphore *)((u8 *)((char *)&mi_rgn_data + 0x0)));
			return 0xa0032011;
		}
		entry[0] = context[0];
		entry[1] = size;
	}
	args[4] = entry[0];
	up((struct semaphore *)((u8 *)((char *)&mi_rgn_data + 0x0)));
	memcpy(info, args + 2, 32);
	return 0;
}

EXPORT_SYMBOL(MI_RGN_GetCanvasInfo);

int MI_RGN_UpdateCanvas(int handle)
{
	u32 *entry = (u32 *)(((u8 *)((char *)mi_rgn_bss + 0x0)) + handle * 8);
	u32 context[4];
	int (*handler)(void *, void *);
	int result;

	down((struct semaphore *)((u8 *)((char *)&mi_rgn_data + 0x0)));
	if (entry[0]) {
		if (MI_SYS_FlushInvCache(entry[0], entry[1]) ||
		    MI_SYS_Munmap(entry[0], entry[1])) {
			up((struct semaphore *)((u8 *)((char *)&mi_rgn_data + 0x0)));
			return 0xa0032011;
		}
		entry[0] = 0;
		entry[1] = 0;
	}
	up((struct semaphore *)((u8 *)((char *)&mi_rgn_data + 0x0)));
	memset(context, 0, sizeof(context));
	handler = (int (*)(void *, void *))MI_DEVICE_WrapperFunction(0x4004690b);
	result = handler(context, &handle);
	if (context[2])
		mutex_unlock((struct mutex *)context[2]);
	return result;
}

EXPORT_SYMBOL(MI_RGN_UpdateCanvas);

u32 MI_RGN_IOCTL_ScaleRect(u8 *context, u32 *args)
{
	mutex_lock(&(*(struct mutex *)((char *)&mi_rgn_data + 0x1c)));
	*(struct mutex **)(context + 8) = &(*(struct mutex *)((char *)&mi_rgn_data + 0x1c));
	return MI_RGN_IMPL_ScaleRect(args, args + 4, args + 6);
}

u32 MI_RGN_IOCTL_UpdateCanvas(void *context, u32 *args)
{
	mutex_lock(&(*(struct mutex *)((char *)&mi_rgn_data + 0x1c)));
	*(struct mutex **)((u8 *)context + 8) = &(*(struct mutex *)((char *)&mi_rgn_data + 0x1c));
	return MI_RGN_IMPL_UpdateCanvas(args[0]);
}

u32 MI_RGN_IOCTL_GetCanvasInfo(void *context, u32 *args)
{
	mutex_lock(&(*(struct mutex *)((char *)&mi_rgn_data + 0x1c)));
	*(struct mutex **)((u8 *)context + 8) = &(*(struct mutex *)((char *)&mi_rgn_data + 0x1c));
	return MI_RGN_IMPL_GetCanvasInfo(args[0], args + 2);
}

int MI_RGN_IOCTL_GetDisplayAttr(u32 *context, u32 *args)
{
	struct mutex *lock = &(*(struct mutex *)((char *)&mi_rgn_data + 0x1c));
	u32 handle = args[0];

	mutex_lock(lock);
	*(struct mutex **)((u8 *)context + 8) = lock;
	return MI_RGN_IMPL_GetDisplayAttr(handle, args + 1, args + 5);
}

int MI_RGN_IOCTL_SetDisplayAttr(void *context, u32 *args)
{
	mutex_lock(&(*(struct mutex *)((char *)&mi_rgn_data + 0x1c)));
	*(struct mutex **)((u8 *)context + 8) = &(*(struct mutex *)((char *)&mi_rgn_data + 0x1c));
	return MI_RGN_IMPL_SetDisplayAttr(args[0], args + 1, args + 5);
}

int MI_RGN_IOCTL_DetachFromChn(u8 *context, u32 *args)
{
 u32 handle = args[0];
 mutex_lock(&(*(struct mutex *)((char *)&mi_rgn_data + 0x1c)));
 *(struct mutex **)(context + 8) = &(*(struct mutex *)((char *)&mi_rgn_data + 0x1c));
 return MI_RGN_IMPL_DetachFromChn(handle, args + 1);
}

int MI_RGN_IOCTL_AttachToChn(u8 *context, u32 *args)
{
 u32 handle = args[0];
 mutex_lock(&(*(struct mutex *)((char *)&mi_rgn_data + 0x1c)));
 *(struct mutex **)(context + 8) = &(*(struct mutex *)((char *)&mi_rgn_data + 0x1c));
 return MI_RGN_IMPL_AttachToChn(handle, (int *)(args + 1), (u8 *)(args + 5));
}

u32 MI_RGN_IOCTL_SetBitMap(void *context, u32 *args)
{
	mutex_lock(&(*(struct mutex *)((char *)&mi_rgn_data + 0x1c)));
	*(struct mutex **)((u8 *)context + 8) = &(*(struct mutex *)((char *)&mi_rgn_data + 0x1c));
	return MI_RGN_IMPL_SetBitMap(args[0], args + 1);
}

u32 MI_RGN_IOCTL_GetAttr(void *context, u32 *args)
{
 u32 handle = args[0];
 mutex_lock(&(*(struct mutex *)((char *)&mi_rgn_data + 0x1c)));
 *(struct mutex **)((u8 *)context + 8) = &(*(struct mutex *)((char *)&mi_rgn_data + 0x1c));
 return MI_RGN_IMPL_GetAttr(handle, args + 1);
}

int MI_RGN_IOCTL_Destroy(u8 *context, u32 *args)
{
	u32 handle = *args;

	mutex_lock(&(*(struct mutex *)((char *)&mi_rgn_data + 0x1c)));
	*(struct mutex **)(context + 8) = &(*(struct mutex *)((char *)&mi_rgn_data + 0x1c));
	return MI_RGN_IMPL_Destroy(handle);
}

int MI_RGN_IOCTL_Create(u8 *context, u32 *args)
{
	u32 handle = *args;

	mutex_lock(&(*(struct mutex *)((char *)&mi_rgn_data + 0x1c)));
	*(struct mutex **)(context + 8) = &(*(struct mutex *)((char *)&mi_rgn_data + 0x1c));
	return MI_RGN_IMPL_Create(handle, (int *)(args + 1));
}

int MI_RGN_IOCTL_DeInit(u8 *context)
{
	struct mutex *lock = &(*(struct mutex *)((char *)&mi_rgn_data + 0x1c));

	mutex_lock(lock);
	*(struct mutex **)(context + 8) = lock;
	return MI_RGN_IMPL_DeInit();
}

int MI_RGN_IOCTL_Init(u8 *context, u32 *args)
{
	struct mutex *lock = &(*(struct mutex *)((char *)&mi_rgn_data + 0x1c));

	mutex_lock(lock);
	*(struct mutex **)(context + 8) = lock;
	return MI_RGN_IMPL_Init(args[0]);
}

void mi_rgn_process_exit(u32 *client)
{
	MI_COMMON_Print("client [%d] disconnected, module:%s\n",
		client[1], *(u32 *)(*(u32 *)client + 0xc));
	MI_RGN_IMPL_DeInit();
}

void mi_rgn_process_init(int *client, u32 arg2, u32 arg3, u32 arg4)
{
	MI_COMMON_Print("client [%d] connected, module:%s\n", client[1], *(u32 *)(client[0] + 0xc), client, arg4);
}

u32 MI_DEVICE_WrapperFunction(u32 cmd)
{
	u32 index = cmd & 0xff;

	if (index >= 0xd)
		return 0;
	return *(u32 *)((u8 *)&(*(struct mutex *)((char *)&mi_rgn_data + 0x1c)) + 0x24 + index * sizeof(u32));
}

u32 MI_DEVICE_GetDebugLevel(void)
{
	return *(u32 *)((u8 *)&(*(u32 *)((char *)&mi_rgn_data + 0x78)) + 0x58);
}

bool MI_DEVICE_IsDebugFileMatch(const char *name)
{
	const char *base;

	if (!((u8 *)((char *)mi_rgn_bss + 0x2000))[0])
		return false;
	base = strrchr(name, '/');
	if (base)
		name = base + 1;
	return strstr((const char *)((u8 *)((char *)mi_rgn_bss + 0x2000)), name) != NULL;
}

bool MI_DEVICE_IsDebugFuncMatch(const char *name)
{
	const char *debug_names = (const char *)((u8 *)((char *)mi_rgn_bss + 0x2000)) + 0x100;

	if (!debug_names[0])
		return false;
	return strstr(debug_names, name) != NULL;
}

u32 MI_DEVICE_Instance(void)
{
	return (u32)((u8 *)&(*(struct mutex *)((char *)&mi_rgn_data + 0x1c)) + 0x5c);
}

u32 MI_DEVICE_GetSelfDir(void)
{
	return *(u32 *)((u8 *)&(*(struct mutex *)((char *)&mi_rgn_data + 0x1c)) + 0x64);
}

int _MI_RGN_IMPL_GetCapability(void (*print)(void *, u32, const char *, ...), u32 arg)
{
	u8 *p = ((u8 *)((char *)mi_rgn_bss + 0x2210));
	int i;
	const char *range = "%-13s : %4d (0 ~ %4d)\n";
	const char *size = "  %-7s : %d ~ %4d\n";

	print(print, arg, "\n----------- Start dump region capability info ----------\n");
	print(print, arg, "Module name : REGION\n");
	print(print, arg, "\nLimitation :\n");
	for (i = 0; i < 7; i++)
		print(print, arg, "%-13s : fmt%4d %-11s\n", "Osd supported format", i, p[i] ? "Support" : "Unsupport");
	print(print, arg, range, "Region handle", 0x400, 0x3ff);
	print(print, arg, range, "Vpe channel", p[9], p[9] - 1);
	print(print, arg, range, "Vpe port", p[10], p[10] - 1);
	print(print, arg, range, "Divp channel", p[11], p[11] - 1);
	print(print, arg, range, "Divp port", p[12], p[12] - 1);
	print(print, arg, "%-13s : %4d (each channel port)\n", "Osd attach", p[14]);
	print(print, arg, "%-13s : %4d (each channel port)\n", "Cover attach", p[13]);
	print(print, arg, "\nOsd support :\n");
	print(print, arg, size, "Width", *(u16 *)(p + 0x18), *(u16 *)(p + 0x1c));
	print(print, arg, size, "Height", *(u16 *)(p + 0x1a), *(u16 *)(p + 0x1e));
	print(print, arg, "  %-7s : %d frontbuffs\n", "HW mode", p[15]);
	print(print, arg, "  %-7s : 0x%x \n", "Color key value", *(u32 *)(p + 0x20));
	print(print, arg, "  %-7s : %-11s\n", "X pos overlap", p[8] ? "Support" : "Unsupport");
	print(print, arg, "  %-7s : %-11s\n", "Overlap", p[7] ? "Support" : "Unsupport");
	print(print, arg, "\nCover support :\n");
	print(print, arg, "Size :\n");
	print(print, arg, size, "Width", *(u16 *)(p + 0x10), *(u16 *)(p + 0x14));
	print(print, arg, size, "Height", *(u16 *)(p + 0x12), *(u16 *)(p + 0x16));
	print(print, arg, "  %-7s : Support\n", "Overlap");
	print(print, arg, "-----------End dump region capability info ----------\n");
	return 0;
}

int _MI_RGN_IMPL_OnHelp(int (*print)(u32, struct seq_file *, const char *, ...),
			struct seq_file *m)
{
	u32 value = 6;

	print((u32)print, m, "Hello %d %s %x %p %u %ld %lu %lx %llx\n",
	      6, "haha", 6U, (void *)&value, 6U, 6L, 6UL, 6UL, 6ULL);
	return 0;
}

u32 _MI_RGN_IMPL_GetWindowListData(void *owner, int *port, void **point)
{
 const char *const name = "_MI_RGN_IMPL_GetWindowListData";
 const char *const file = "/home/zhiyong.fan/work/alkaid/I6/develop_i6_ipc_Macaron-ALPHA023-0531/sdk/interface/src/rgn/../../../impl/rgn/mi_rgn_impl.c";
 struct list_head *head, *node;
 u32 found_port[4];
 unsigned int line;
 if (!owner || !port || !point) {
  line = !owner ? 0xf4 : !port ? 0xf5 : 0xf6;
  if (MI_DEVICE_GetDebugLevel() || MI_DEVICE_IsDebugFuncMatch(name) || MI_DEVICE_IsDebugFileMatch(file))
   MI_SYS_LOG_IMPL_PrintLog("\033[1;31m<<<%s[%d] parameter pointer is null.[%s,%d]\n\033[0m", name, line, name, line);
  printk("[%s][%s][%d]Case %s BUG ON!!!\n", file, name, line, "1");
  BUG();
 }
 *point = NULL;
 head = (struct list_head *)((u8 *)owner + 8);
 for (node = head->next; node != head; node = node->next) {
  (*(void (**)(u32 value, u32 *port))((char *)&mi_rgn_data + 0xc4))(*(u32 *)((u8 *)node + 8), found_port);
  if (found_port[2] == port[2] && found_port[3] == port[3] && found_port[0] == port[0]) {
   *point = node;
   break;
  }
 }
 return 0;
}

u32 _MI_RGN_IMPL_CheckOsdPosAttr(u32 *point, u32 format)
{
 const char *file = "/home/zhiyong.fan/work/alkaid/I6/develop_i6_ipc_Macaron-ALPHA023-0531/sdk/interface/src/rgn/../../../impl/rgn/mi_rgn_impl.c";
 const char *name = "_MI_RGN_IMPL_CheckOsdPosAttr";
 u32 max, value, line;
 if (!point) { printk("[%s][%s][%d]Case %s BUG ON!!!\n", file, name, 0xbb, "!pstPonit"); BUG(); }
 if (format >= 7) return 0xa0032003;
 if (point[0] > (u32)(*(u16 *)(((u8 *)((char *)mi_rgn_bss + 0x2210)) + 0x1c) - 1)) {
  max = *(u16 *)(((u8 *)((char *)mi_rgn_bss + 0x2210)) + 0x1c) - 1; value = point[0]; line = 0xc0;
 } else if (point[1] > (u32)(*(u16 *)(((u8 *)((char *)mi_rgn_bss + 0x2210)) + 0x1e) - 1)) {
  max = *(u16 *)(((u8 *)((char *)mi_rgn_bss + 0x2210)) + 0x1e) - 1; value = point[1]; line = 0xc1;
 } else {
  if ((format == 2 && (point[0] & 3)) || (format == 3 && (point[0] & 1))) {
   line = format == 2 ? 0xc5 : 0xc8;
   if (MI_DEVICE_GetDebugLevel() || MI_DEVICE_IsDebugFuncMatch(name) || MI_DEVICE_IsDebugFileMatch(file))
    MI_SYS_LOG_IMPL_PrintLog("\033[1;31m<<<%s[%d] Check ALIGN false!\n\033[0m", name, line);
   if (MI_DEVICE_GetDebugLevel() || MI_DEVICE_IsDebugFuncMatch(name) || MI_DEVICE_IsDebugFileMatch(file)) {
    if (format == 2) MI_SYS_LOG_IMPL_PrintLog("\033[1;31m[MI ERR ]: %s[%d]: I2 format need to align by 4 pixels\n\033[0m", name, line);
    else MI_SYS_LOG_IMPL_PrintLog("\033[1;31m[MI ERR ]: %s[%d]: I4 format need to align by 2 pixels\n\033[0m", name, line);
   }
   return 0xa0032003;
  }
  return 0;
 }
 if (MI_DEVICE_GetDebugLevel() || MI_DEVICE_IsDebugFuncMatch(name) || MI_DEVICE_IsDebugFileMatch(file))
  MI_SYS_LOG_IMPL_PrintLog("\033[1;31m<<<%s[%d]  parameter is out of range.[%s,%d][MIN %d MAX %d PARA %d]\n\033[0m", name, line, name, line, 0, max, value);
 return 0xa0032003;
}

u32 _MI_RGN_IMPL_CheckCoverAttr(u32 *point, u32 *cover)
{
 const char *file = "/home/zhiyong.fan/work/alkaid/I6/develop_i6_ipc_Macaron-ALPHA023-0531/sdk/interface/src/rgn/../../../impl/rgn/mi_rgn_impl.c";
 const char *name = "_MI_RGN_IMPL_CheckCoverAttr";
 u32 min, max, value, line;
 if (!cover) { printk("[%s][%s][%d]Case %s BUG ON!!!\n", file, name, 0xaf, "!pstCoverPara"); BUG(); }
 if (!point) { printk("[%s][%s][%d]Case %s BUG ON!!!\n", file, name, 0xb0, "!pstPonit"); BUG(); }
 if (cover[2] < *(u16 *)(((u8 *)((char *)mi_rgn_bss + 0x2210)) + 0x12) || cover[2] > *(u16 *)(((u8 *)((char *)mi_rgn_bss + 0x2210)) + 0x16)) {
  min = *(u16 *)(((u8 *)((char *)mi_rgn_bss + 0x2210)) + 0x12); max = *(u16 *)(((u8 *)((char *)mi_rgn_bss + 0x2210)) + 0x16); value = cover[2]; line = 0xb2;
 } else if (cover[1] < *(u16 *)(((u8 *)((char *)mi_rgn_bss + 0x2210)) + 0x10) || cover[1] > *(u16 *)(((u8 *)((char *)mi_rgn_bss + 0x2210)) + 0x14)) {
  min = *(u16 *)(((u8 *)((char *)mi_rgn_bss + 0x2210)) + 0x10); max = *(u16 *)(((u8 *)((char *)mi_rgn_bss + 0x2210)) + 0x14); value = cover[1]; line = 0xb3;
 } else if (point[1] > (u32)(*(u16 *)(((u8 *)((char *)mi_rgn_bss + 0x2210)) + 0x16) - 1)) {
  min = 0; max = *(u16 *)(((u8 *)((char *)mi_rgn_bss + 0x2210)) + 0x16) - 1; value = point[1]; line = 0xb4;
 } else if (point[0] > (u32)(*(u16 *)(((u8 *)((char *)mi_rgn_bss + 0x2210)) + 0x14) - 1)) {
  min = 0; max = *(u16 *)(((u8 *)((char *)mi_rgn_bss + 0x2210)) + 0x14) - 1; value = point[0]; line = 0xb5;
 } else return 0;
 if (MI_DEVICE_GetDebugLevel() || MI_DEVICE_IsDebugFuncMatch(name) || MI_DEVICE_IsDebugFileMatch(file))
  MI_SYS_LOG_IMPL_PrintLog("\033[1;31m<<<%s[%d]  parameter is out of range.[%s,%d][MIN %d MAX %d PARA %d]\n\033[0m", name, line, name, line, min, max, value);
 return 0xa0032003;
}

int _MI_RGN_IMPL_SetColorKeyMask(u32 arg1, u32 arg2, u32 arg3,
			       u32 arg4, void *arg5)
{
	const char *text = *(const char **)((u8 *)arg5 + 4);
	u32 mask = arg4;

	if (text) {
		if (text[0] == '0' && (text[1] & 0xdf) == 'X')
			text += 2;
		sscanf(text, "%x", &mask);
		(*(void (**)(u32 mask))((char *)&mi_rgn_data + 0x108))(mask);
	}
	return 0;
}

int _MI_RGN_IMPL_SetFbListMaxCnt(u32 arg1, u32 arg2, u32 arg3, u32 arg4,
				char **argv)
{
	char *end = NULL;
	u32 channel[4] = { 0 };
	u8 arg5, arg6;

	channel[0] = simple_strtoul(argv[1], &end, 10);
	channel[2] = simple_strtoul(argv[2], &end, 10);
	channel[3] = simple_strtoul(argv[3], &end, 10);
	arg5 = simple_strtoul(argv[4], &end, 10);
	arg6 = simple_strtoul(argv[5], &end, 10);
	(*(void (**)(u32 *channel, u8 arg2, u8 arg3))((char *)&mi_rgn_data + 0xe0))(channel, arg5, arg6);
	return 0;
}

int _MI_RGN_IMPL_SetDispOnOff(u32 arg1, u32 arg2, u32 arg3, u32 arg4,
			     char **argv)
{
	char *end = NULL;
	u32 channel[4] = { 0 };
	u8 handle, off;

	channel[0] = simple_strtoul(argv[1], &end, 10);
	channel[2] = simple_strtoul(argv[2], &end, 10);
	channel[3] = simple_strtoul(argv[3], &end, 10);
	handle = simple_strtoul(argv[4], &end, 10);
	off = simple_strtoul(argv[5], &end, 10);
	(*(void (**)(u32 *channel, u8 handle, bool on))((char *)&mi_rgn_data + 0xdc))(channel, handle, off == 0);
	return 0;
}

int _MI_RGN_IMPL_SetRgnScale(u32 arg0, u32 arg1, u32 arg2, u32 arg3, char **argv)
{
	char *end = NULL;
	u32 channel[4], input[2], output[2];
	u32 a = simple_strtoul(argv[1], &end, 10);
	u32 b = simple_strtoul(argv[2], &end, 10);
	u32 c = simple_strtoul(argv[3], &end, 10);
	u32 d = simple_strtoul(argv[4], &end, 10);
	u32 e = simple_strtoul(argv[5], &end, 10);
	u32 f = simple_strtoul(argv[6], &end, 10);
	u32 g = simple_strtoul(argv[7], &end, 10);

	memset(channel, 0, sizeof(channel));
	memset(input, 0, sizeof(input));
	memset(output, 0, sizeof(output));
	channel[0] = a; channel[1] = 0; channel[2] = b; channel[3] = c;
	input[0] = d; input[1] = e;
	output[0] = f; output[1] = g;
	down((struct semaphore *)((u8 *)&(*(struct list_head *)((char *)&mi_rgn_data + 0xa0)) + 0x70));
	(*(int (**)(u32 *, u32 *, u32 *))((u8 *)&(*(struct list_head *)((char *)&mi_rgn_data + 0xa0)) + 0x44))(channel, input, output);
	up((struct semaphore *)((u8 *)&(*(struct list_head *)((char *)&mi_rgn_data + 0xa0)) + 0x70));
	return 0;
}

u32 _MI_RGN_IMPL_SetMirFlipMode(u32 arg1, u32 arg2, u32 arg3, u32 arg4, char **argv)
{
 const char *name = "_MI_RGN_IMPL_SetMirFlipMode";
 const char *file = "/home/zhiyong.fan/work/alkaid/I6/develop_i6_ipc_Macaron-ALPHA023-0531/sdk/interface/src/rgn/../../../impl/rgn/mi_rgn_impl.c";
 char *end = NULL;
 u32 mod = simple_strtoul(argv[1], &end, 10);
 u32 port = simple_strtoul(argv[2], &end, 10);
 u8 mode = simple_strtoul(argv[3], &end, 10);
 u32 value = simple_strtoul(argv[4], &end, 10);
 u32 result = 0;
 int line;
 const char *fmt;

 down(&(*(struct semaphore *)((char *)&mi_rgn_data + 0x110)));
 if (mod == 0 && port < 4) {
  ((u8 *)((char *)mi_rgn_bss + 0x2210))[0x24 + port * 8] = mode;
  *(u32 *)(((u8 *)((char *)mi_rgn_bss + 0x2210)) + 0x28 + port * 8) = value;
 } else if (mod == 1 && port == 0) {
  ((u8 *)((char *)mi_rgn_bss + 0x2210))[0x44] = mode;
  *(u32 *)(((u8 *)((char *)mi_rgn_bss + 0x2210)) + 0x48) = value;
 } else {
  line = mod == 0 ? 0x353 : mod == 1 ? 0x35e : 0x367;
  fmt = mod <= 1 ? "\033[1;31m[MI ERR ]: %s[%d]: Error portId!\n\033[0m" : "\033[1;31m[MI ERR ]: %s[%d]: Error modId!\n\033[0m";
  if (MI_DEVICE_GetDebugLevel() || MI_DEVICE_IsDebugFuncMatch(name) || MI_DEVICE_IsDebugFileMatch(file))
   MI_SYS_LOG_IMPL_PrintLog(fmt, name, line);
  result = 0xa0032003;
 }
 up(&(*(struct semaphore *)((char *)&mi_rgn_data + 0x110)));
 return result;
}

int _MI_RGN_IMPL_DumpBufUsedInfo(void (*print)(void *, u32, const char *, ...), u32 arg)
{
	u8 *data = (u8 *)&(*(struct list_head *)((char *)&mi_rgn_data + 0xa0));
	struct semaphore *lock = (struct semaphore *)(data + 0x8c);

	print(print, arg, "\n---------------------------------------- Start dump info of buffers in used ----------------------------------------\n");
	down(lock);
	print(print, arg, "Memory used:\n");
	print(print, arg, "%-10s : %d bytes\n", "kmalloc", *(u32 *)(data + 0xb0));
	print(print, arg, "%-10s : %d bytes\n", "mma malloc", *(u32 *)(data + 0xb4));
	up(lock);
	print(print, arg, "---------------------------------------- End dump info of buffers in used ------------------------------------------\n");
	return 0;
}

int _MI_RGN_IMPL_DumpRegionAttr(void (*print)(void *, u32, const char *, ...),
				u32 arg)
{
	struct list_head *node;

	print(print, arg,
	      "\n---------------------------------------------- Start dump region attr ----------------------------------------------\n");
	print(print, arg, "%8s%13s%13s%13s%13s%13s%13s%13s\n",
	      "Handle", "Type", "Width", "Height", "Stride", "Format",
	      "VirAddr", "PhyAddr");

	down(&(*(struct semaphore *)((char *)&mi_rgn_data + 0x158)));
	list_for_each(node, &(*(struct list_head *)((char *)&mi_rgn_data + 0xa0))) {
		const u8 *region = (const u8 *)node;
		u32 type = *(const u32 *)(region + 0x14);

		if (type == 0) {
			/* The stock format prints a 32-bit word of the u64 physical address. */
			print(print, arg, "%8d%13s%13d%13d%13d%13d%13x%13x\n",
			      *(const s32 *)(region + 0x10), "OSD",
			      *(const s32 *)(region + 0x1c),
			      *(const s32 *)(region + 0x20),
			      *(const s32 *)(region + 0x3c),
			      *(const s32 *)(region + 0x18),
			      *(const u32 *)(region + 0x30),
			      *(const u64 *)(region + 0x28));
		} else if (type == 1) {
			print(print, arg, "%8d%13s\n",
			      *(const s32 *)(region + 0x10), "COVER");
		}
	}
	up(&(*(struct semaphore *)((char *)&mi_rgn_data + 0x158)));

	print(print, arg,
	      "----------------------------------------------- End dump region attr -----------------------------------------------\n");
	return 0;
}

int _MI_RGN_IMPL_WriteFile(const char *path, const void *buffer, size_t length)
{
	struct file *file;
	loff_t position = 0;
	mm_segment_t old_fs;
	int result;

	file = filp_open(path, O_RDWR | O_CREAT, 0644);
	if (IS_ERR(file)) {
		printk("Create file:%s error.\n", path);
		return -1;
	}
	old_fs = get_fs();
	set_fs(KERNEL_DS);
	result = vfs_write(file, (const char __user *)buffer, length, &position);
	filp_close(file, NULL);
	set_fs(old_fs);
	return result;
}

u32 mi_rgn_DivpProcess(u32 *cmd, u32 arg2, u32 *fence)
{
 const char *file = "/home/zhiyong.fan/work/alkaid/I6/develop_i6_ipc_Macaron-ALPHA023-0531/sdk/interface/src/rgn/../../../impl/rgn/mi_rgn_impl.c";
 const char *name = "mi_rgn_DivpProcess";
 u8 *data = (u8 *)&(*(struct list_head *)((char *)&mi_rgn_data + 0xa0));
 u32 channel[4], rect[2], ret = 0;
 int (*callback)(u32 *, u32 *, u32, u32, u32, u32, u32);
 if (!cmd) { printk("[%s][%s][%d]Case %s BUG ON!!!\n", file, name, 0x79e, "!pstCmdInfo"); BUG(); }
 if (!fence) { printk("[%s][%s][%d]Case %s BUG ON!!!\n", file, name, 0x79f, "!pu64Fence"); BUG(); }
 down(&(*(struct semaphore *)((char *)&mi_rgn_data + 0x110)));
 if (!data[0x6c]) goto out;
 if (cmd[0] > 5) { ret = 0xa0032002; goto out; }
 memset(channel, 0, sizeof(channel));
 fence[0] = *(u32 *)(((u8 *)((char *)mi_rgn_bss + 0x2210)) + 0x4c + cmd[0] * 4);
 fence[1] = (u8)cmd[0] | 0x100;
 rect[0] = cmd[3]; rect[1] = cmd[4];
 channel[0] = 1; channel[2] = cmd[0]; channel[3] = 0;
 if (((u8 *)((char *)mi_rgn_bss + 0x2210))[0x44]) cmd[5] = *(u32 *)(((u8 *)((char *)mi_rgn_bss + 0x2210)) + 0x48);
 callback = *(void **)(data + 0x48);
 if (!callback(channel, rect, (u8)cmd[2], cmd[5], arg2, fence[0], (u8)cmd[1]))
  atomic_inc((atomic_t *)(((u8 *)((char *)mi_rgn_bss + 0x2210)) + 0x4c + channel[2] * 4));
 else {
  if (MI_DEVICE_GetDebugLevel() || MI_DEVICE_IsDebugFuncMatch(name) || MI_DEVICE_IsDebugFileMatch(file))
   MI_SYS_LOG_IMPL_PrintLog("\033[1;31m<<<%s[%d] _MI_RGN_IMPL_UpdateChPortListData error.\n\033[0m", name, 0x7c0);
  ret = 0xa0032003;
 }
out:
 up(&(*(struct semaphore *)((char *)&mi_rgn_data + 0x110)));
 return ret;
}

EXPORT_SYMBOL(mi_rgn_DivpProcess);

u32 mi_rgn_VpeProcess(u32 *cmd, u32 arg2, u32 *fence)
{
	const char *const file = "/home/zhiyong.fan/work/alkaid/I6/develop_i6_ipc_Macaron-ALPHA023-0531/sdk/interface/src/rgn/../../../impl/rgn/mi_rgn_impl.c";
	const char *const name = "mi_rgn_VpeProcess";
	u8 *data = (u8 *)&(*(struct list_head *)((char *)&mi_rgn_data + 0xa0));
	u32 channel[4], rect[2], ret = 0, i;
	int (*callback)(u32 *, u32 *, u32, u32, u32, u32, u32);

	if (!cmd) { printk("[%s][%s][%d]Case %s BUG ON!!!\n", file, name, 0x7d5, "!pstCmdInfo"); BUG(); }
	if (!fence) { printk("[%s][%s][%d]Case %s BUG ON!!!\n", file, name, 0x7d6, "!pu64Fence"); BUG(); }
	down(&(*(struct semaphore *)((char *)&mi_rgn_data + 0x110)));
	if (!data[0x6c]) goto out;
	if (cmd[0] > 1) { ret = 0xa0032002; goto out; }
	memset(channel, 0, sizeof(channel));
	fence[0] = *(u32 *)(((u8 *)((char *)mi_rgn_bss + 0x2210)) + 0x64 + cmd[0] * 4);
	fence[1] = (u8)cmd[0];
	for (i = 0; i < 4; i++) {
		u32 *item = cmd + i * 4;
		rect[0] = item[3]; rect[1] = item[4];
		channel[0] = 0; channel[2] = cmd[0]; channel[3] = i;
		if (((u8 *)((char *)mi_rgn_bss + 0x2210))[0x24 + i * 8])
			item[5] = *(u32 *)(((u8 *)((char *)mi_rgn_bss + 0x2210)) + 0x28 + i * 8);
		callback = *(void **)(data + 0x48);
		if (callback(channel, rect, (u8)item[2], item[5], arg2, fence[0], (u8)cmd[1])) {
			if (MI_DEVICE_GetDebugLevel() || MI_DEVICE_IsDebugFuncMatch(name) || MI_DEVICE_IsDebugFileMatch(file))
				MI_SYS_LOG_IMPL_PrintLog("\033[1;31m<<<%s[%d] _MI_RGN_IMPL_UpdateChPortListData error.\n\033[0m", name, 0x7f6);
			ret = 0xa0032003;
			goto out;
		}
	}
	atomic_inc((atomic_t *)(((u8 *)((char *)mi_rgn_bss + 0x2210)) + 0x64 + channel[2] * 4));
out:
	up(&(*(struct semaphore *)((char *)&mi_rgn_data + 0x110)));
	return ret;
}

EXPORT_SYMBOL(mi_rgn_VpeProcess);

u32 _MI_RGN_IMPL_GetHandleListData(u32 handle, void **point)
{
	const char *const file_name = "/home/zhiyong.fan/work/alkaid/I6/develop_i6_ipc_Macaron-ALPHA023-0531/sdk/interface/src/rgn/../../../impl/rgn/mi_rgn_impl.c";
	struct list_head *node;

	if (!point) {
		if (MI_DEVICE_GetDebugLevel() ||
		    MI_DEVICE_IsDebugFuncMatch("_MI_RGN_IMPL_GetHandleListData") ||
		    MI_DEVICE_IsDebugFileMatch(file_name))
			MI_SYS_LOG_IMPL_PrintLog("\033[1;31m<<<%s[%d] parameter pointer is null.[%s,%d]\n\033[0m", "_MI_RGN_IMPL_GetHandleListData", 0x89, "_MI_RGN_IMPL_GetHandleListData", 0x89);
		printk("[%s][%s][%d]Case %s BUG ON!!!\n", file_name, "_MI_RGN_IMPL_GetHandleListData", 0x89, "!pstPonit");
		BUG();
	}
	*point = NULL;
	for (node = (*(struct list_head *)((char *)&mi_rgn_data + 0xa0)).next; node != &(*(struct list_head *)((char *)&mi_rgn_data + 0xa0)); node = node->next) {
		if (*(u32 *)((u8 *)node + 0x10) == handle) {
			*point = node;
			break;
		}
	}
	return 0;
}

u32 _MI_RGN_IMPL_ForceUpdate(int (*print)(void *, void *, const char *, ...),
			   void *context, u32 arg3, u32 arg4, char **argv)
{
	const char *const name = "_MI_RGN_IMPL_ForceUpdate";
	const char *const file = "/home/zhiyong.fan/work/alkaid/I6/develop_i6_ipc_Macaron-ALPHA023-0531/sdk/interface/src/rgn/../../../impl/rgn/mi_rgn_impl.c";
	struct list_head *head, *node;
	void *entry = NULL;
	char *end = NULL;
	s32 handle;
	const char *message;
	int line;

	handle = (s32)simple_strtoul(argv[1], &end, 10);
	if (!(*(u8 *)((char *)&mi_rgn_data + 0x10e))) {
		if (MI_DEVICE_GetDebugLevel() || MI_DEVICE_IsDebugFuncMatch(name) ||
		    MI_DEVICE_IsDebugFileMatch(file))
			MI_SYS_LOG_IMPL_PrintLog("\033[1;31m<<<%s[%d] RGN did not initialize\n\033[0m",
						 name, 0x3d0, name, 0x3d0);
		return 0xa0032010;
	}
	/* The stock upper-bound check compares the parsed word as signed. */
	if (handle >= 0x400) {
		if (MI_DEVICE_GetDebugLevel() || MI_DEVICE_IsDebugFuncMatch(name) ||
		    MI_DEVICE_IsDebugFileMatch(file))
			MI_SYS_LOG_IMPL_PrintLog("\033[1;31m<<<%s[%d] Handle num out of range.\n\033[0m",
						 name, 0x3d1);
		return 0xa0032001;
	}

	down(&(*(struct semaphore *)((char *)&mi_rgn_data + 0x158)));
	_MI_RGN_IMPL_GetHandleListData(handle, &entry);
	if (!entry) {
		message = "\033[1;31m<<<%s[%d] Handle not found.\n\033[0m";
		line = 0x3d7;
	} else if (*(u32 *)((u8 *)entry + 0x14)) {
		message = "\033[1;31m<<<%s[%d] Region is not osd.\n\033[0m";
		line = 0x3de;
	} else {
		head = (struct list_head *)((u8 *)entry + 8);
		/* Check every window for a busy front buffer before blitting. */
		list_for_each(node, head)
			(*(void (**)(u32))((char *)&mi_rgn_data + 0xcc))(*(u32 *)((u8 *)node + 8));
		list_for_each(node, head)
			(*(void (**)(u32))((char *)&mi_rgn_data + 0xc8))(*(u32 *)((u8 *)node + 8));
		goto unlock;
	}

	if (MI_DEVICE_GetDebugLevel() || MI_DEVICE_IsDebugFuncMatch(name) ||
	    MI_DEVICE_IsDebugFileMatch(file))
		MI_SYS_LOG_IMPL_PrintLog(message, name, line);

unlock:
	up(&(*(struct semaphore *)((char *)&mi_rgn_data + 0x158)));
	/* The stock handler reports success even after logging a lookup or type error. */
	return 0;
}

int _MI_RGN_IMPL_CheckOsdColorInvAttr(u8 *attr, u32 *size)
{
 const char *file = "/home/zhiyong.fan/work/alkaid/I6/develop_i6_ipc_Macaron-ALPHA023-0531/sdk/interface/src/rgn/../../../impl/rgn/mi_rgn_impl.c";
 const char *func = "_MI_RGN_IMPL_CheckOsdColorInvAttr";
 u32 w, h, limit, min, max, value, line;
 if (!attr) { printk("[%s][%s][%d]Case %s BUG ON!!!\n", file, func, 0xe2, "!pstAttr"); BUG(); }
 if (!size) { printk("[%s][%s][%d]Case %s BUG ON!!!\n", file, func, 0xe3, "!pstSize"); BUG(); }
 if (!*attr) return 0;
 if (MI_DEVICE_GetDebugLevel() > 4 || MI_DEVICE_IsDebugFuncMatch(func) || MI_DEVICE_IsDebugFileMatch(file))
  MI_SYS_LOG_IMPL_PrintLog("\033[1;32m[MI INFO]:%s[%d]: attachChn: WDiv=%d HDiv=%d\n\033[0m", func, 0xe7, *(u16 *)(attr + 10), *(u16 *)(attr + 12));
 w = *(u16 *)(attr + 10); h = *(u16 *)(attr + 12);
 limit = size[0];
 if (w < (limit + 63) / 64 || w > (limit > 255 ? 256 : limit)) { line = 0xe8; value = w; goto range; }
 limit = size[1];
 if (h < (limit + 63) / 64 || h > (limit > 255 ? 256 : limit)) { line = 0xe9; value = h; goto range; }
 if (w * h - 1 < 0x800) return 0;
 line = 0xea; min = 1; max = 0x800; value = w * h; goto log;
range:
 min = (limit + 63) / 64; max = limit > 255 ? 256 : limit;
log:
 if (MI_DEVICE_GetDebugLevel() || MI_DEVICE_IsDebugFuncMatch(func) || MI_DEVICE_IsDebugFileMatch(file))
  MI_SYS_LOG_IMPL_PrintLog("\033[1;31m<<<%s[%d]  parameter is out of range.[%s,%d][MIN %d MAX %d PARA %d]\n\033[0m", func, line, func, line, min, max, value);
 return 0xa0032003;
}

u32 _MI_RGN_IMPL_CheckOsdAlphaAttr(const u32 *attr)
{
	const char *const file_name = "/home/zhiyong.fan/work/alkaid/I6/develop_i6_ipc_Macaron-ALPHA023-0531/sdk/interface/src/rgn/../../../impl/rgn/mi_rgn_impl.c";

	if (!attr) {
		printk("[%s][%s][%d]Case %s BUG ON!!!\n", file_name,
		       "_MI_RGN_IMPL_CheckOsdAlphaAttr", 0xd2, "!pstAttr");
		BUG();
	}
	if (*attr < 2)
		return 0;
	if (MI_DEVICE_GetDebugLevel() ||
	    MI_DEVICE_IsDebugFuncMatch("_MI_RGN_IMPL_CheckOsdAlphaAttr") ||
	    MI_DEVICE_IsDebugFileMatch(file_name))
		MI_SYS_LOG_IMPL_PrintLog("\033[1;31m[MI ERR ]: %s[%d]: Alpha mode error!\n\033[0m", "_MI_RGN_IMPL_CheckOsdAlphaAttr", 0xda);
	return 0xa0032003;
}

u32 mi_rgn_NotifyFenceDone(u32 arg, u32 packed)
{
	u32 port[4];

	down(&(*(struct semaphore *)((char *)&mi_rgn_data + 0x110)));
	if ((*(u8 *)((char *)&mi_rgn_data + 0x10c))) {
		memset(port, 0, sizeof(port));
		port[0] = (packed >> 8) & 0xff;
		port[1] = 0;
		port[2] = packed & 0xff;
		port[3] = 0;
		if ((*(int (**)(u32, u32 *))((char *)&mi_rgn_data + 0xec))(arg, port)) {
			if (MI_DEVICE_GetDebugLevel() ||
			    MI_DEVICE_IsDebugFuncMatch("mi_rgn_NotifyFenceDone") ||
			    MI_DEVICE_IsDebugFileMatch("/home/zhiyong.fan/work/alkaid/I6/develop_i6_ipc_Macaron-ALPHA023-0531/sdk/interface/src/rgn/../../../impl/rgn/mi_rgn_impl.c"))
				MI_SYS_LOG_IMPL_PrintLog("\033[1;31m<<<%s[%d] stWinManger done error.\n\033[0m", "mi_rgn_NotifyFenceDone", 0x76c);
			/* The vendor error path leaves the semaphore held. */
			return 0xa0032003;
		}
	}
	up(&(*(struct semaphore *)((char *)&mi_rgn_data + 0x110)));
	return 0;
}

EXPORT_SYMBOL(mi_rgn_NotifyFenceDone);

int mi_rgn_Deinit(void)
{
	u8 *state = (u8 *)&(*(struct list_head *)((char *)&mi_rgn_data + 0xa0));
	struct semaphore *lock = (struct semaphore *)(state + 0x70);

	if (state[0x6d]) {
		down(lock);
		memset(state + 8, 0, 0x54);
		memset(state + 0x5c, 0, 0x10);
		state[0x6c] = 0;
		up(lock);
		state[0x6d] = 0;
	}
	return 0;
}

EXPORT_SYMBOL(mi_rgn_Deinit);

u32 mi_rgn_Init(void)
{
	u8 *state = (u8 *)&(*(struct list_head *)((char *)&mi_rgn_data + 0xa0));
	struct semaphore *lock = (struct semaphore *)(state + 0x70);

	if (state[0x6d] != 1) {
		down(lock);
		mi_rgn_DrvGetInstance(state + 8, (u32 *)(state + 0x5c));
		state[0x6c] = 1;
		up(lock);
		state[0x6d] = 1;
	}
	return 0;
}

EXPORT_SYMBOL(mi_rgn_Init);

u32 MI_RGN_IMPL_GetAttr(u32 handle, u32 *attr)
{
	const char *const name = "MI_RGN_IMPL_GetAttr";
	const char *const file = "/home/zhiyong.fan/work/alkaid/I6/develop_i6_ipc_Macaron-ALPHA023-0531/sdk/interface/src/rgn/../../../impl/rgn/mi_rgn_impl.c";
	void *node = NULL;
	int i;

	if (!(*(u8 *)((char *)&mi_rgn_data + 0x10e))) {
		if (MI_DEVICE_GetDebugLevel() || MI_DEVICE_IsDebugFuncMatch(name) || MI_DEVICE_IsDebugFileMatch(file))
			MI_SYS_LOG_IMPL_PrintLog("\033[1;31m<<<%s[%d] RGN did not initialize\n\033[0m", name, 0x50b, name, 0x50b);
		return 0xa0032010;
	}
	if (handle >= 0x400) {
		if (MI_DEVICE_GetDebugLevel() || MI_DEVICE_IsDebugFuncMatch(name) || MI_DEVICE_IsDebugFileMatch(file))
			MI_SYS_LOG_IMPL_PrintLog("\033[1;31m<<<%s[%d] Handle num out of range.\n\033[0m", name, 0x50c);
		return 0xa0032001;
	}
	if (!attr) {
		if (MI_DEVICE_GetDebugLevel() || MI_DEVICE_IsDebugFuncMatch(name) || MI_DEVICE_IsDebugFileMatch(file))
			MI_SYS_LOG_IMPL_PrintLog("\033[1;31m<<<%s[%d] parameter pointer is null.[%s,%d]\n\033[0m", name, 0x50d, name, 0x50d);
		return 0xa0032006;
	}
	down(&(*(struct semaphore *)((char *)&mi_rgn_data + 0x158)));
	_MI_RGN_IMPL_GetHandleListData(handle, &node);
	if (node) {
		for (i = 0; i < 4; i++)
			attr[i] = ((u32 *)((u8 *)node + 0x14))[i];
		up(&(*(struct semaphore *)((char *)&mi_rgn_data + 0x158)));
		return 0;
	}
	if (MI_DEVICE_GetDebugLevel() || MI_DEVICE_IsDebugFuncMatch(name) || MI_DEVICE_IsDebugFileMatch(file))
		MI_SYS_LOG_IMPL_PrintLog("\033[1;31m<<<%s[%d] Handle not found.\n\033[0m", name, 0x518);
	up(&(*(struct semaphore *)((char *)&mi_rgn_data + 0x158)));
	return 0xa0032001;
}

u32 MI_RGN_IMPL_SetBitMap(u32 handle, u32 *bitmap)
{
	const char *const name = "MI_RGN_IMPL_SetBitMap";
	const char *const check_name = "_MI_RGN_IMPL_CheckCanvasBufAttr";
	const char *const file = "/home/zhiyong.fan/work/alkaid/I6/develop_i6_ipc_Macaron-ALPHA023-0531/sdk/interface/src/rgn/../../../impl/rgn/mi_rgn_impl.c";
	const char *const range_error = "\033[1;31m<<<%s[%d]  parameter is out of range.[%s,%d][MIN %d MAX %d PARA %d]\n\033[0m";
	const u8 __user *pixels;
	struct list_head *head, *node;
	void *entry = NULL;
	u8 *region, *dst;
	u32 format, width, height, bits_per_pixel, src_stride, row_bytes;
	u32 status, line;
	u16 row;

	if (!(*(u8 *)((char *)&mi_rgn_data + 0x10e))) {
		if (RGN_BITMAP_LOG_ENABLED(name, 0))
			MI_SYS_LOG_IMPL_PrintLog("\033[1;31m<<<%s[%d] RGN did not initialize\n\033[0m",
						 name, 0x535, name, 0x535);
		return 0xa0032010;
	}
	if (!bitmap || !bitmap[3]) {
		line = bitmap ? 0x537 : 0x536;
		if (RGN_BITMAP_LOG_ENABLED(name, 0))
			MI_SYS_LOG_IMPL_PrintLog("\033[1;31m<<<%s[%d] parameter pointer is null.[%s,%d]\n\033[0m",
						 name, line, name, line);
		return 0xa0032006;
	}
	if (handle >= 1024) {
		if (RGN_BITMAP_LOG_ENABLED(name, 0))
			MI_SYS_LOG_IMPL_PrintLog("\033[1;31m<<<%s[%d] Handle num out of range.\n\033[0m",
						 name, 0x538);
		return 0xa0032001;
	}

	down(&(*(struct semaphore *)((char *)&mi_rgn_data + 0x158)));
	_MI_RGN_IMPL_GetHandleListData(handle, &entry);
	region = entry;
	if (!region) {
		if (RGN_BITMAP_LOG_ENABLED(name, 0))
			MI_SYS_LOG_IMPL_PrintLog("\033[1;31m<<<%s[%d] Handle not found.\n\033[0m",
						 name, 0x53f);
		status = 0xa0032001;
		goto unlock;
	}

	status = 0xa0032003;
	if (*(u32 *)(region + 0x14)) {
		if (RGN_BITMAP_LOG_ENABLED(name, 0))
			MI_SYS_LOG_IMPL_PrintLog("\033[1;31m<<<%s[%d] Reg type error.\n\033[0m",
						 name, 0x547);
		goto unlock;
	}
	if (region[0x48]) {
		if (RGN_BITMAP_LOG_ENABLED(name, 1))
			MI_SYS_LOG_IMPL_PrintLog("\033[1;33m[MI WRN ]: %s[%d]: Warning! GetCavas by another process, so ignore SetBitMap\n\033[0m",
						 name, 0x54e);
		goto success;
	}

	format = bitmap[0];
	width = bitmap[1];
	height = bitmap[2];
	pixels = (const u8 __user *)(unsigned long)bitmap[3];
	switch (format) {
	case 0:
	case 1:
	case 5:
		bits_per_pixel = 16;
		break;
	case 2:
		bits_per_pixel = 2;
		break;
	case 3:
		bits_per_pixel = 4;
		break;
	case 4:
		bits_per_pixel = 8;
		break;
	case 6:
		bits_per_pixel = 32;
		break;
	default:
		if (RGN_BITMAP_LOG_ENABLED(name, 0))
			MI_SYS_LOG_IMPL_PrintLog("\033[1;31m[MI ERR ]: %s[%d]: Err format!!\n\033[0m",
						 name, 0x557);
		printk("[%s][%s][%d]Case %s BUG ON!!!\n", file, name, 0x557, "TRUE");
		BUG();
	}
	if (height < *(u16 *)(((u8 *)((char *)mi_rgn_bss + 0x2210)) + 0x1a) ||
	    height > *(u16 *)(((u8 *)((char *)mi_rgn_bss + 0x2210)) + 0x1e)) {
		if (RGN_BITMAP_LOG_ENABLED(check_name, 0))
			MI_SYS_LOG_IMPL_PrintLog(range_error, check_name, 0x9a,
						 check_name, 0x9a,
						 *(u16 *)(((u8 *)((char *)mi_rgn_bss + 0x2210)) + 0x1a),
						 *(u16 *)(((u8 *)((char *)mi_rgn_bss + 0x2210)) + 0x1e),
						 height);
		goto invalid_format;
	}
	if (width < *(u16 *)(((u8 *)((char *)mi_rgn_bss + 0x2210)) + 0x18) ||
	    width > *(u16 *)(((u8 *)((char *)mi_rgn_bss + 0x2210)) + 0x1c)) {
		if (RGN_BITMAP_LOG_ENABLED(check_name, 0))
			MI_SYS_LOG_IMPL_PrintLog(range_error, check_name, 0x9b,
						 check_name, 0x9b,
						 *(u16 *)(((u8 *)((char *)mi_rgn_bss + 0x2210)) + 0x18),
						 *(u16 *)(((u8 *)((char *)mi_rgn_bss + 0x2210)) + 0x1c),
						 width);
		goto invalid_format;
	}
	if ((format == 2 && (width & 3)) || (format == 3 && (width & 1))) {
		line = format == 2 ? 0xa2 : 0xa5;
		if (RGN_BITMAP_LOG_ENABLED(check_name, 0))
			MI_SYS_LOG_IMPL_PrintLog("\033[1;31m<<<%s[%d] Check ALIGN false!\n\033[0m",
						 check_name, line);
		if (RGN_BITMAP_LOG_ENABLED(check_name, 0))
			MI_SYS_LOG_IMPL_PrintLog(format == 2 ?
				"\033[1;31m[MI ERR ]: %s[%d]: I2 format need to align up to 1 byte a pixel\n\033[0m" :
				"\033[1;31m[MI ERR ]: %s[%d]: I4 format need to align up to 1 byte a pixel\n\033[0m",
				check_name, line);
		goto invalid_format;
	}
	if (*(u32 *)(region + 0x40) != format) {
		if (RGN_BITMAP_LOG_ENABLED(name, 0))
			MI_SYS_LOG_IMPL_PrintLog("\033[1;31m<<<%s[%d] Pix fmt does not match.\n\033[0m",
						 name, 0x562);
		goto unlock;
	}

	src_stride = (width * bits_per_pixel + 7) >> 3;
	width = min(width, *(u32 *)(region + 0x34));
	height = min(height, *(u32 *)(region + 0x38));
	row_bytes = (width * bits_per_pixel + 7) >> 3;
	if (!access_ok(VERIFY_READ, pixels, height * src_stride)) {
		if (RGN_BITMAP_LOG_ENABLED(name, 0))
			MI_SYS_LOG_IMPL_PrintLog("\033[1;31m<<<%s[%d] User data error.\n\033[0m",
						 name, 0x572);
		goto unlock;
	}
	dst = mi_sys_Vmap(*(u64 *)(region + 0x28),
			  height * *(u32 *)(region + 0x3c), 1);
	*(void **)(region + 0x30) = dst;
	if (!dst) {
		if (RGN_BITMAP_LOG_ENABLED(name, 0))
			MI_SYS_LOG_IMPL_PrintLog("\033[1;31m<<<%s[%d] User data error.\n\033[0m",
						 name, 0x57b);
		status = 0xa003200c;
		goto unlock;
	}

	head = (struct list_head *)(region + 8);
	list_for_each(node, head)
		(*(void (**)(u32))((char *)&mi_rgn_data + 0xcc))(*(u32 *)((u8 *)node + 8));

	for (row = 0; row < height; row++) {
		unsigned long uncopied = copy_from_user(dst, pixels, row_bytes);

		/* The stock path accepts short copies, with the unread bytes zeroed. */
		(void)uncopied;
		pixels += src_stride;
		dst += *(u32 *)(region + 0x3c);
	}
	mi_sys_VFlushInvCache(*(u32 *)(region + 0x30),
			     height * *(u32 *)(region + 0x3c));
	mi_sys_UnVmap(*(void **)(region + 0x30));
	node = head->next;
	*(void **)(region + 0x30) = NULL;
	for (; node != head; node = node->next)
		(*(void (**)(u32))((char *)&mi_rgn_data + 0xc8))(*(u32 *)((u8 *)node + 8));
success:
	status = 0;
	goto unlock;

invalid_format:
	if (RGN_BITMAP_LOG_ENABLED(name, 0))
		MI_SYS_LOG_IMPL_PrintLog("\033[1;31m<<<%s[%d] ePixelFmt error!\n\033[0m",
					 name, 0x55c);
unlock:
	up(&(*(struct semaphore *)((char *)&mi_rgn_data + 0x158)));
	return status;
}

u32 MI_RGN_IMPL_GetCanvasInfo(u32 handle, u32 *info)
{
	const char *name = "MI_RGN_IMPL_GetCanvasInfo";
	const char *file = "/home/zhiyong.fan/work/alkaid/I6/develop_i6_ipc_Macaron-ALPHA023-0531/sdk/interface/src/rgn/../../../impl/rgn/mi_rgn_impl.c";
	void *entry = NULL;
	struct list_head *head, *node;
	unsigned int i;

	if (!(*(u8 *)((char *)&mi_rgn_data + 0x10e))) {
		if (MI_DEVICE_GetDebugLevel() || MI_DEVICE_IsDebugFuncMatch(name) || MI_DEVICE_IsDebugFileMatch(file))
			MI_SYS_LOG_IMPL_PrintLog("\033[1;31m<<<%s[%d] RGN did not initialize\n\033[0m", name, 0x5a6, name, 0x5a6);
		return 0xa0032010;
	}
	if (!info) {
		if (MI_DEVICE_GetDebugLevel() || MI_DEVICE_IsDebugFuncMatch(name) || MI_DEVICE_IsDebugFileMatch(file))
			MI_SYS_LOG_IMPL_PrintLog("\033[1;31m<<<%s[%d] parameter pointer is null.[%s,%d]\n\033[0m", name, 0x5a7, name, 0x5a7);
		return 0xa0032006;
	}
	if (handle >= 1024) {
		if (MI_DEVICE_GetDebugLevel() || MI_DEVICE_IsDebugFuncMatch(name) || MI_DEVICE_IsDebugFileMatch(file))
			MI_SYS_LOG_IMPL_PrintLog("\033[1;31m<<<%s[%d] Handle num out of range.\n\033[0m", name, 0x5a8);
		return 0xa0032001;
	}
	down(&(*(struct semaphore *)((char *)&mi_rgn_data + 0x158)));
	_MI_RGN_IMPL_GetHandleListData(handle, &entry);
	if (!entry) {
		if (MI_DEVICE_GetDebugLevel() || MI_DEVICE_IsDebugFuncMatch(name) || MI_DEVICE_IsDebugFileMatch(file))
			MI_SYS_LOG_IMPL_PrintLog("\033[1;31m<<<%s[%d] Handle not found.\n\033[0m", name, 0x5ae);
	} else if (*(u32 *)((u8 *)entry + 0x14)) {
		if (MI_DEVICE_GetDebugLevel() || MI_DEVICE_IsDebugFuncMatch(name) || MI_DEVICE_IsDebugFileMatch(file))
			MI_SYS_LOG_IMPL_PrintLog("\033[1;31m<<<%s[%d] Region is not osd.\n\033[0m", name, 0x5b6);
	} else {
		head = (struct list_head *)((u8 *)entry + 8);
		for (node = head->next; node != head; node = node->next)
			(*(void (**)(u32))((char *)&mi_rgn_data + 0xcc))(*(u32 *)((u8 *)node + 8));
		for (i = 0; i < 8; i++)
			info[i] = ((u32 *)((u8 *)entry + 0x28))[i];
		*((u8 *)entry + 0x48) = 1;
		up(&(*(struct semaphore *)((char *)&mi_rgn_data + 0x158)));
		return 0;
	}
	up(&(*(struct semaphore *)((char *)&mi_rgn_data + 0x158)));
	return 0xa0032001;
}

u32 MI_RGN_IMPL_UpdateCanvas(u32 handle)
{
 const char *name = "MI_RGN_IMPL_UpdateCanvas";
 const char *file = "/home/zhiyong.fan/work/alkaid/I6/develop_i6_ipc_Macaron-ALPHA023-0531/sdk/interface/src/rgn/../../../impl/rgn/mi_rgn_impl.c";
 void *entry = NULL;
 struct list_head *head, *node;
 const char *fmt;
 int line;
 u32 result;
 if (!(*(u8 *)((char *)&mi_rgn_data + 0x10e))) {
  if (MI_DEVICE_GetDebugLevel() || MI_DEVICE_IsDebugFuncMatch(name) || MI_DEVICE_IsDebugFileMatch(file))
   MI_SYS_LOG_IMPL_PrintLog("\033[1;31m<<<%s[%d] RGN did not initialize\n\033[0m", name, 0x5cf, name, 0x5cf);
  return 0xa0032010;
 }
 if (handle >= 1024) {
  if (MI_DEVICE_GetDebugLevel() || MI_DEVICE_IsDebugFuncMatch(name) || MI_DEVICE_IsDebugFileMatch(file))
   MI_SYS_LOG_IMPL_PrintLog("\033[1;31m<<<%s[%d] Handle num out of range.\n\033[0m", name, 0x5d0);
  return 0xa0032001;
 }
 down(&(*(struct semaphore *)((char *)&mi_rgn_data + 0x158)));
 _MI_RGN_IMPL_GetHandleListData(handle, &entry);
 result = 0xa0032001;
 if (!entry) {
  fmt = "\033[1;31m<<<%s[%d] Handle not found.\n\033[0m"; line = 0x5d6;
 } else if (*(u32 *)((u8 *)entry + 0x14)) {
  fmt = "\033[1;31m<<<%s[%d] Region is not osd.\n\033[0m"; line = 0x5dd;
 } else if (!*((u8 *)entry + 0x48)) {
  fmt = "\033[1;31m<<<%s[%d] Canvas didn't get.\n\033[0m"; line = 0x5e4;
  result = 0xa0032009;
 } else {
  head = (struct list_head *)((u8 *)entry + 8);
  for (node = head->next; node != head; node = node->next)
   (*(void (**)(u32))((char *)&mi_rgn_data + 0xc8))(*(u32 *)((u8 *)node + 8));
  *((u8 *)entry + 0x48) = 0;
  up(&(*(struct semaphore *)((char *)&mi_rgn_data + 0x158)));
  return 0;
 }
 if (MI_DEVICE_GetDebugLevel() || MI_DEVICE_IsDebugFuncMatch(name) || MI_DEVICE_IsDebugFileMatch(file))
  MI_SYS_LOG_IMPL_PrintLog(fmt, name, line);
 up(&(*(struct semaphore *)((char *)&mi_rgn_data + 0x158)));
 return result;
}

u32 MI_RGN_IMPL_ScaleRect(u32 *channel_port, u32 *input, u32 *output)
{
	if (!(*(u8 *)((char *)&mi_rgn_data + 0x10e))) {
		if (MI_DEVICE_GetDebugLevel() ||
		    MI_DEVICE_IsDebugFuncMatch("MI_RGN_IMPL_ScaleRect") ||
		    MI_DEVICE_IsDebugFileMatch("/home/zhiyong.fan/work/alkaid/I6/develop_i6_ipc_Macaron-ALPHA023-0531/sdk/interface/src/rgn/../../../impl/rgn/mi_rgn_impl.c"))
			MI_SYS_LOG_IMPL_PrintLog("\033[1;31m<<<%s[%d] RGN did not initialize\n\033[0m", "MI_RGN_IMPL_ScaleRect", 0x5fc, "MI_RGN_IMPL_ScaleRect", 0x5fc);
		return 0xa0032010;
	}
	return (*(u32 (**)(u32 *channel_port, u32 *input, u32 *output))((char *)&mi_rgn_data + 0xe4))(channel_port, input, output);
}

int MI_RGN_IMPL_SetDisplayAttr(u32 handle, u32 *port, u32 *attr)
{
 const char *name = "MI_RGN_IMPL_SetDisplayAttr";
 const char *file = "/home/zhiyong.fan/work/alkaid/I6/develop_i6_ipc_Macaron-ALPHA023-0531/sdk/interface/src/rgn/../../../impl/rgn/mi_rgn_impl.c";
 const char *message = NULL; unsigned int line = 0; void *entry = NULL, *window = NULL; int result;
 if (!(*(u8 *)((char *)&mi_rgn_data + 0x10e))) {
  if (MI_DEVICE_GetDebugLevel() || MI_DEVICE_IsDebugFuncMatch(name) || MI_DEVICE_IsDebugFileMatch(file))
   MI_SYS_LOG_IMPL_PrintLog("\033[1;31m<<<%s[%d] RGN did not initialize\n\033[0m", name, 0x691, name, 0x691);
  return 0xa0032010;
 }
 if (!attr || !port) {
  line = !attr ? 0x692 : 0x693;
  if (MI_DEVICE_GetDebugLevel() || MI_DEVICE_IsDebugFuncMatch(name) || MI_DEVICE_IsDebugFileMatch(file))
   MI_SYS_LOG_IMPL_PrintLog("\033[1;31m<<<%s[%d] parameter pointer is null.[%s,%d]\n\033[0m", name, line, name, line);
  return 0xa0032006;
 }
 down(&(*(struct semaphore *)((char *)&mi_rgn_data + 0x158)));
 _MI_RGN_IMPL_GetHandleListData(handle, &entry);
 if (!entry) { result = 0xa0032001; message = "\033[1;31m<<<%s[%d] Handle not found.\n\033[0m"; line = 0x69a; goto out; }
 if (*(u32 *)((u8 *)entry + 0x14) == 0) {
  result = _MI_RGN_IMPL_CheckOsdColorInvAttr((u8 *)attr + 0x18, (u32 *)((u8 *)entry + 0x1c));
  if (result) { message = "\033[1;31m<<<%s[%d] Osd color invert error\n\033[0m"; line = 0x6a5; goto out; }
  result = _MI_RGN_IMPL_CheckOsdAlphaAttr(attr + 4);
  if (result) { message = "\033[1;31m<<<%s[%d] Osd alpha para error\n\033[0m"; line = 0x6ab; goto out; }
  result = _MI_RGN_IMPL_CheckOsdPosAttr(attr + 1, *(u32 *)((u8 *)entry + 0x18));
  if (result) { message = "\033[1;31m<<<%s[%d] Osd pos error\n\033[0m"; line = 0x6b1; goto out; }
 } else if (*(u32 *)((u8 *)entry + 0x14) == 1) {
  result = _MI_RGN_IMPL_CheckCoverAttr(attr + 1, attr + 3);
  if (result) { message = "\033[1;31m<<<%s[%d] Cover attr error!\n\033[0m"; line = 0x6bb; goto out; }
 } else { printk("[%s][%s][%d]Case %s BUG ON!!!\n", file, name, 0x6c2, "1"); BUG(); }
 if (_MI_RGN_IMPL_GetWindowListData(entry, (int *)port, &window) || !window) {
  result = 0xa0032012; message = "\033[1;31m<<<%s[%d] pstChnPort and handle do not match.\n\033[0m"; line = 0x6c9;
 } else {
  result = (*(int (**)(u32, void *))((char *)&mi_rgn_data + 0xbc))(*(u32 *)((u8 *)window + 8), attr);
  if (result) { message = "\033[1;31m<<<%s[%d] Set chn attr error.\n\033[0m"; line = 0x6d1; }
 }
out:
 if (message && (MI_DEVICE_GetDebugLevel() || MI_DEVICE_IsDebugFuncMatch(name) || MI_DEVICE_IsDebugFileMatch(file)))
  MI_SYS_LOG_IMPL_PrintLog(message, name, line);
 up(&(*(struct semaphore *)((char *)&mi_rgn_data + 0x158)));
 return result;
}

int MI_RGN_IMPL_GetDisplayAttr(u32 handle, u32 *port, u32 *attr)
{
	const char *name = "MI_RGN_IMPL_GetDisplayAttr";
	const char *file = "/home/zhiyong.fan/work/alkaid/I6/develop_i6_ipc_Macaron-ALPHA023-0531/sdk/interface/src/rgn/../../../impl/rgn/mi_rgn_impl.c";
	void *entry = NULL, *window = NULL;
	unsigned int line;
	int result;

	if (!(*(u8 *)((char *)&mi_rgn_data + 0x10e))) {
		if (MI_DEVICE_GetDebugLevel() || MI_DEVICE_IsDebugFuncMatch(name) || MI_DEVICE_IsDebugFileMatch(file))
			MI_SYS_LOG_IMPL_PrintLog("\033[1;31m<<<%s[%d] RGN did not initialize\n\033[0m", name, 0x6e2, name, 0x6e2);
		return 0xa0032010;
	}
	if (!attr || !port) {
		line = !attr ? 0x6e3 : 0x6e4;
		if (MI_DEVICE_GetDebugLevel() || MI_DEVICE_IsDebugFuncMatch(name) || MI_DEVICE_IsDebugFileMatch(file))
			MI_SYS_LOG_IMPL_PrintLog("\033[1;31m<<<%s[%d] parameter pointer is null.[%s,%d]\n\033[0m", name, line, name, line);
		return 0xa0032006;
	}
	down(&(*(struct semaphore *)((char *)&mi_rgn_data + 0x158)));
	_MI_RGN_IMPL_GetHandleListData(handle, &entry);
	if (!entry) {
		if (MI_DEVICE_GetDebugLevel() || MI_DEVICE_IsDebugFuncMatch(name) || MI_DEVICE_IsDebugFileMatch(file))
			MI_SYS_LOG_IMPL_PrintLog("\033[1;31m<<<%s[%d] Handle not found.\n\033[0m", name, 0x6ec);
		result = 0xa0032001;
	} else if (_MI_RGN_IMPL_GetWindowListData(entry, (int *)port, &window) || !window) {
		if (MI_DEVICE_GetDebugLevel() || MI_DEVICE_IsDebugFuncMatch(name) || MI_DEVICE_IsDebugFileMatch(file))
			MI_SYS_LOG_IMPL_PrintLog("\033[1;31m<<<%s[%d] pstChnPort and handle do not match.\n\033[0m", name, 0x6f4);
		result = 0xa0032012;
	} else {
		result = (*(int (**)(u32, void *))((char *)&mi_rgn_data + 0xc0))(*(u32 *)((u8 *)window + 8), attr);
		if (result && (MI_DEVICE_GetDebugLevel() || MI_DEVICE_IsDebugFuncMatch(name) || MI_DEVICE_IsDebugFileMatch(file)))
			MI_SYS_LOG_IMPL_PrintLog("\033[1;31m<<<%s[%d] Get chn attr error.\n\033[0m", name, 0x6fc);
	}
	up(&(*(struct semaphore *)((char *)&mi_rgn_data + 0x158)));
	return result;
}

void mi_rgn_MemAllocCnt(void *ptr, u32 size, int kind)
{
	const char *const file = "/home/zhiyong.fan/work/alkaid/I6/develop_i6_ipc_Macaron-ALPHA023-0531/sdk/interface/src/rgn/../../../impl/rgn/mi_rgn_impl.c";
	struct semaphore *lock = (struct semaphore *)((u8 *)((char *)&mi_rgn_data + 0x12c));
	struct list_head *head = (struct list_head *)((u8 *)((char *)&mi_rgn_data + 0x148));
	const char *condition;
	int line;
	u8 *entry;

	if (!ptr) {
		condition = "!pAddr";
		line = 0x70d;
		goto bad_alloc;
	}

	down(lock);
	entry = kmalloc(16, GFP_KERNEL);
	if (!entry) {
		condition = "!pstBufCnt";
		line = 0x710;
		goto bad_alloc;
	}

	*(void **)(entry + 0xc) = ptr;
	(*(u32 *)((char *)&mi_rgn_data + 0x150)) += 16;
	if (kind)
		(*(u32 *)((char *)&mi_rgn_data + 0x150)) += size;
	else
		(*(u32 *)((char *)&mi_rgn_data + 0x154)) += size;
	*(u32 *)(entry + 8) = size;
	list_add_tail((struct list_head *)entry, head);
	up(lock);
	return;

bad_alloc:
	printk("[%s][%s][%d]Case %s BUG ON!!!\n", file,
	       "mi_rgn_MemAllocCnt", line, condition);
	BUG();
}

int _MI_RGN_IMPL_GetDumpListHead(u8 *chn_port, void **out)
{
 u8 *data = (u8 *)&(*(struct list_head *)((char *)&mi_rgn_data + 0xa0)), *entry, *buffer;
 struct list_head *head = (struct list_head *)(data + 0xd4), *node;
 u32 key, i;
 const char *reason;
 int line;
 void (*get_buffer)(u32, void *, void *, void *, void *, void *, void *, void *);
 void (*get_info)(void *, void *, void *);
 if (!chn_port) { line = 0x19e; reason = "!pstChnPort"; goto fail; }
 if (!out) { line = 0x19f; reason = "!ppstDumpListHead"; goto fail; }
 key = *(u32 *)(chn_port + 12) | ((u32)*chn_port << 16) | ((*(u32 *)(chn_port + 8) & 0xff) << 8);
 for (node = head->next; node != head; node = node->next) {
  u32 k = *(u32 *)((u8 *)node + 16);
  if (k == key) { *out = node; return 0; }
  if (key < k) break;
 }
 entry = kmalloc  (0x3c, 0x024000c0);
 mi_rgn_MemAllocCnt(entry, 0x3c, 1);
 if (!entry) { line = 0x1b2; reason = "!pstList"; goto fail; }
 *(u32 *)(entry + 16) = key;
 memcpy(entry + 20, chn_port, 16);
 entry[56] = ((u8 *)((char *)mi_rgn_bss + 0x2210))[15];
 buffer = kmalloc((u32)entry[56] << 6, 0x024000c0);
 *(u8 **)(entry + 36) = buffer;
 mi_rgn_MemAllocCnt(buffer, (u32)entry[56] << 6, 1);
 if (!buffer) { line = 0x1b7; reason = "!pstList->pstFrontBuffer"; goto fail; }
 for (i = 0; i < entry[56]; i++) {
  u8 *p = *(u8 **)(entry + 36) + i * 0x40;
  get_buffer = *(void **)(data + 0x34);
  get_buffer(i, entry + 20, p + 8, p + 0x30, p, p + 0x28, p + 0x38, p + 0x39);
 }
 get_info = *(void **)(data + 0x38);
 get_info(entry + 20, entry + 40, entry + 48);
 INIT_LIST_HEAD((struct list_head *)(entry + 8));
 list_add_tail((struct list_head *)entry, node);
 *out = entry;
 return 0;
fail:
 printk("[%s][%s][%d]Case %s BUG ON!!!\n", "/home/zhiyong.fan/work/alkaid/I6/develop_i6_ipc_Macaron-ALPHA023-0531/sdk/interface/src/rgn/../../../impl/rgn/mi_rgn_impl.c", "_MI_RGN_IMPL_GetDumpListHead", line, reason);
 BUG();
}

void mi_rgn_MemCntPrint(void)
{
	struct semaphore *lock = (struct semaphore *)((u8 *)((char *)&mi_rgn_data + 0x12c));
	int kmalloc_count;

	down(lock);
	kmalloc_count = (int)(*(u32 *)((char *)&mi_rgn_data + 0x150));
	if (kmalloc_count == 0 && (*(u32 *)((char *)&mi_rgn_data + 0x154)) == 0)
		printk("\033[5;36mRegion Buffer Clear ready!!!!\n\033[0m");
	else
		printk("\033[1;31mOops!!!!! Region buffer not cleared!! kmalloc %d mma %d\n\033[0m",
		       kmalloc_count, (int)(*(u32 *)((char *)&mi_rgn_data + 0x154)));
	up(lock);
}

void mi_rgn_MemFreeCnt(int addr, int kind)
{
	const char *const name = "mi_rgn_MemFreeCnt";
	const char *const file = "/home/zhiyong.fan/work/alkaid/I6/develop_i6_ipc_Macaron-ALPHA023-0531/sdk/interface/src/rgn/../../../impl/rgn/mi_rgn_impl.c";
	struct list_head *head = (struct list_head *)((u8 *)((char *)&mi_rgn_data + 0x148));
	struct list_head *entry, *next;

	down((struct semaphore *)((u8 *)((char *)&mi_rgn_data + 0x12c)));
	list_for_each_safe(entry, next, head) {
		if (*(int *)((u8 *)entry + 12) == addr) {
			list_del(entry);
			(*(u32 *)((char *)&mi_rgn_data + 0x150)) -= 16;
			if (kind)
				(*(u32 *)((char *)&mi_rgn_data + 0x150)) -= *(u32 *)((u8 *)entry + 8);
			else
				(*(u32 *)((char *)&mi_rgn_data + 0x154)) -= *(u32 *)((u8 *)entry + 8);
			kfree(entry);
			up((struct semaphore *)((u8 *)((char *)&mi_rgn_data + 0x12c)));
			return;
		}
	}
	if (MI_DEVICE_GetDebugLevel() || MI_DEVICE_IsDebugFuncMatch(name) || MI_DEVICE_IsDebugFileMatch(file))
		MI_SYS_LOG_IMPL_PrintLog("\033[1;31m[MI ERR ]: %s[%d]: Free buf error Bad addr is %x.\n\033[0m", name, 0x745, addr);
	printk("[%s][%s][%d]Case %s BUG ON!!!\n", file, name, 0x746, "1");
	BUG();
}

int MI_RGN_IMPL_Init(u32 palette_addr)
{
	const char *const file_name = "/home/zhiyong.fan/work/alkaid/I6/develop_i6_ipc_Macaron-ALPHA023-0531/sdk/interface/src/rgn/../../../impl/rgn/mi_rgn_impl.c";
	const void __user *palette_user = (const void __user *)palette_addr;
	u8 *const drv_ops = (u8 *)&(*(struct list_head *)((char *)&mi_rgn_data + 0xa0));
	void **const device_handle = (void **)(((u8 *)((char *)mi_rgn_bss + 0x2210)) + 0x6c);
	u32 dev_info[0x1ac / sizeof(u32)];
	void *proc_ops[5];
	struct proc_dir_entry *dir;
	void *handle;
	void *palette;
	unsigned long uncopied;
	u32 (*set_palette)(const void *);
	int (*get_capability)(u8 *);

	if (!palette_user) {
		if (MI_DEVICE_GetDebugLevel() ||
		    MI_DEVICE_IsDebugFuncMatch(__func__) ||
		    MI_DEVICE_IsDebugFileMatch(file_name))
			MI_SYS_LOG_IMPL_PrintLog("\033[1;31m<<<%s[%d] parameter pointer is null.[%s,%d]\n\033[0m",
						 __func__, 0x40e, __func__, 0x40e);
		return 0xa0032006;
	}

	if ((*(u8 *)((char *)&mi_rgn_data + 0x10e)) == 1)
		return 0xa0032012;

	*(u32 *)(((u8 *)((char *)mi_rgn_bss + 0x2210)) + 0x64) = 0;
	*(u32 *)(((u8 *)((char *)mi_rgn_bss + 0x2210)) + 0x68) = 0;
	*(u32 *)(((u8 *)((char *)mi_rgn_bss + 0x2210)) + 0x4c) = 0;
	*(u32 *)(((u8 *)((char *)mi_rgn_bss + 0x2210)) + 0x50) = 0;
	*(u32 *)(((u8 *)((char *)mi_rgn_bss + 0x2210)) + 0x54) = 0;
	*(u32 *)(((u8 *)((char *)mi_rgn_bss + 0x2210)) + 0x58) = 0;
	*(u32 *)(((u8 *)((char *)mi_rgn_bss + 0x2210)) + 0x5c) = 0;
	*(u32 *)(((u8 *)((char *)mi_rgn_bss + 0x2210)) + 0x60) = 0;

	memset(dev_info, 0, sizeof(dev_info));
	dev_info[0] = 3;
	dev_info[1] = 0;
	dev_info[4] = 0;
	memset(proc_ops, 0, sizeof(proc_ops));
	memset(((u8 *)((char *)mi_rgn_bss + 0x2210)) + 0x24, 0, 0x20);
	memset(((u8 *)((char *)mi_rgn_bss + 0x2210)) + 0x44, 0, 8);
	proc_ops[0] = _MI_RGN_IMPL_OnDumpDevAttr;
	proc_ops[4] = _MI_RGN_IMPL_OnHelp;
	dir = MI_COMMON_RealGetSelfDir((struct proc_dir_entry *)MI_DEVICE_GetSelfDir());
	handle = mi_sys_RegisterDev(dev_info, NULL, proc_ops, dir);
	*device_handle = handle;
	if (!handle) {
		if (MI_DEVICE_GetDebugLevel() ||
		    MI_DEVICE_IsDebugFuncMatch(__func__) ||
		    MI_DEVICE_IsDebugFileMatch(file_name))
			MI_SYS_LOG_IMPL_PrintLog("\033[1;31m<<<%s[%d] mi_sys_RegisterDev error.\n\033[0m",
						 __func__, 0x436);
		return 0xa0032001;
	}

	mi_sys_RegistCommand((u32)"getcap", 0, (u32)_MI_RGN_IMPL_GetCapability, (int)handle);
	mi_sys_RegistCommand((u32)"dumprgn", 0, (u32)_MI_RGN_IMPL_DumpRegionAttr, (int)*device_handle);
	mi_sys_RegistCommand((u32)"dumpchport", 0, (u32)_MI_RGN_IMPL_DumpChannelPortInfo, (int)*device_handle);
	mi_sys_RegistCommand((u32)"bufcnt", 0, (u32)_MI_RGN_IMPL_DumpBufUsedInfo, (int)*device_handle);
	mi_sys_RegistCommand((u32)"dumpRgnBuf", 2, (u32)_MI_RGN_IMPL_DumpRgnBufToFile, (int)*device_handle);
	mi_sys_RegistCommand((u32)"dumpFrontBuf", 4, (u32)_MI_RGN_IMPL_DumpFrontBufToFile, (int)*device_handle);
	mi_sys_RegistCommand((u32)"dumpPalette", 0, (u32)_MI_RGN_IMPL_DumpPalette, (int)*device_handle);
	mi_sys_RegistCommand((u32)"setDispOnOff", 5, (u32)_MI_RGN_IMPL_SetDispOnOff, (int)*device_handle);
	mi_sys_RegistCommand((u32)"setFbListMaxCnt", 5, (u32)_MI_RGN_IMPL_SetFbListMaxCnt, (int)*device_handle);
	mi_sys_RegistCommand((u32)"forceUpdate", 1, (u32)_MI_RGN_IMPL_ForceUpdate, (int)*device_handle);
	mi_sys_RegistCommand((u32)"dumpColorInvert", 0, (u32)_MI_RGN_IMPL_DumpColorInvertAttr, (int)*device_handle);
	mi_sys_RegistCommand((u32)"setMirFlipMode", 4, (u32)_MI_RGN_IMPL_SetMirFlipMode, (int)*device_handle);
	mi_sys_RegistCommand((u32)"setRgnScale", 7, (u32)_MI_RGN_IMPL_SetRgnScale, (int)*device_handle);
	mi_sys_RegistCommand((u32)"setcolorkeymask", 1, (u32)_MI_RGN_IMPL_SetColorKeyMask, (int)*device_handle);

	mi_rgn_DrvInit();
	mi_rgn_Init();

	if (!access_ok(VERIFY_READ, palette_user, 0x400)) {
		if (MI_DEVICE_GetDebugLevel() ||
		    MI_DEVICE_IsDebugFuncMatch(__func__) ||
		    MI_DEVICE_IsDebugFileMatch(file_name))
			MI_SYS_LOG_IMPL_PrintLog("\033[1;31m[MI ERR ]: %s[%d]: palette point error!\n\033[0m",
						 __func__, 0x453);
		return 0xa0032006;
	}

	palette = kmalloc(0x400, GFP_KERNEL);
	mi_rgn_MemAllocCnt(palette, 0x400, 1);
	if (!palette) {
		printk("[%s][%s][%d]Case %s BUG ON!!!\n", file_name,
		       __func__, 0x457, "!pstPaletteTableAlloc");
		BUG();
	}

	/* Stock proceeds with the zero-filled tail even after a short copy. */
	uncopied = copy_from_user(palette, palette_user, 0x400);
	(void)uncopied;
	set_palette = *(typeof(set_palette) *)(drv_ops + 8);
	(*(u8 *)((char *)&mi_rgn_data + 0x10e)) = 1;
	set_palette(palette);
	memset(((u8 *)((char *)mi_rgn_bss + 0x2210)), 0, 0x24);
	get_capability = *(typeof(get_capability) *)(drv_ops + 0x10);
	get_capability(((u8 *)((char *)mi_rgn_bss + 0x2210)));
	mi_rgn_MemFreeCnt((int)palette, 1);
	kfree(palette);
	return 0;
}

int _MI_RGN_IMPL_DumpColorInvertAttr(void (*print)(void *, u32, const char *, ...),
				    u32 arg)
{
	const char *const file = "/home/zhiyong.fan/work/alkaid/I6/develop_i6_ipc_Macaron-ALPHA023-0531/sdk/interface/src/rgn/../../../impl/rgn/mi_rgn_impl.c";
	const char *const name = __func__;
	struct list_head *dump_list = (struct list_head *)((u8 *)&(*(struct list_head *)((char *)&mi_rgn_data + 0xa0)) + 0xd4);
	struct list_head *region, *window, *group, *next_group;
	void *dump_group = NULL;
	u32 chn_port[4], display_attr[10];
	u8 area_id = 0;

	down(&(*(struct semaphore *)((char *)&mi_rgn_data + 0x158)));
	list_for_each(region, &(*(struct list_head *)((char *)&mi_rgn_data + 0xa0))) {
		u8 *region_data = (u8 *)region;
		struct list_head *windows = (struct list_head *)(region_data + 8);

		list_for_each(window, windows) {
			u8 *snapshot;

			(*(void (**)(u32 value, u32 *port))((char *)&mi_rgn_data + 0xc4))(*(u32 *)((u8 *)window + 8), chn_port);
			(*(int (**)(u32, void *))((char *)&mi_rgn_data + 0xc0))(*(u32 *)((u8 *)window + 8), display_attr);
			snapshot = kmalloc(0x68, GFP_KERNEL);
			mi_rgn_MemAllocCnt(snapshot, 0x68, 1);
			if (!snapshot) {
				printk("[%s][%s][%d]Case %s BUG ON!!!\n",
				       file, name, 0x2f4, "!pstChnPort");
				BUG();
			}

			*(u32 *)(snapshot + 8) = *(u32 *)(region_data + 0x10);
			memcpy(snapshot + 0x0c, region_data + 0x14, 0x10);
			memcpy(snapshot + 0x20, region_data + 0x28, 0x20);
			memcpy(snapshot + 0x40, display_attr, sizeof(display_attr));
			_MI_RGN_IMPL_GetDumpListHead((u8 *)chn_port, &dump_group);
			list_add_tail((struct list_head *)snapshot,
				      (struct list_head *)((u8 *)dump_group + 8));
		}
	}
	up(&(*(struct semaphore *)((char *)&mi_rgn_data + 0x158)));

	/* The dump callback receives its own address as its first argument. */
	print(print, arg,
	      "\n---------------------------------------------- Start dump color invert info ----------------------------------------------\n");
	print(print, arg, "%8s%10s%7s%8s%11s%6s%6s%7s%8s%9s%11s%5s%5s%5s%6s%6s\n",
	      "Handle", "OsdLayer", "bShow", "AreaId", "BColorInv",
	      "PosX", "PosY", "Width", "Height", "InvMode", "Threshold",
	      "Th1", "Th2", "Th3", "DivW", "DivH");

	list_for_each_safe(group, next_group, dump_list) {
		struct list_head *snapshots = (struct list_head *)((u8 *)group + 8);
		struct list_head *snapshot, *next_snapshot;

		mi_rgn_MemFreeCnt(*(int *)((u8 *)group + 0x24), 1);
		kfree(*(void **)((u8 *)group + 0x24));
		list_for_each_safe(snapshot, next_snapshot, snapshots) {
			u8 *data = (u8 *)snapshot;

			if (*(u32 *)(data + 0x0c) == 0) {
				struct {
					u16 th1, th2, th3;
					u16 x, y, width, height, div_width, div_height;
				} invert;
				u32 mode = *(u32 *)(data + 0x5c);
				int threshold = *(u16 *)(data + 0x60);

				memset(&invert, 0, sizeof(invert));
				if (mode == 0) {
					invert.th1 = (0x100 + threshold) >> 1;
					invert.th2 = (0x100 - threshold) >> 1;
				} else if (mode == 1) {
					invert.th1 = threshold >> 1;
					invert.th2 = invert.th1;
				} else if (MI_DEVICE_GetDebugLevel() ||
					   MI_DEVICE_IsDebugFuncMatch(name) ||
					   MI_DEVICE_IsDebugFileMatch(file)) {
					MI_SYS_LOG_IMPL_PrintLog("\033[1;31m[MI ERR ]: %s[%d]: Invalid invert color mode!\n\033[0m",
								 name, 0x31e);
				}

				if (data[0x58]) {
					invert.x = *(u32 *)(data + 0x44);
					invert.y = *(u32 *)(data + 0x48);
					invert.width = *(u32 *)(data + 0x14);
					invert.height = *(u32 *)(data + 0x18);
					invert.div_width = *(u16 *)(data + 0x62);
					invert.div_height = *(u16 *)(data + 0x64);
				}
				print(print, arg,
				      "%8d%10d%7d%8d%11d%6d%6d%7d%8d%9d%11d%5d%5d%5d%6d%6d\n",
				      *(s32 *)(data + 8), *(s32 *)(data + 0x4c),
				      data[0x40], area_id++, data[0x58], invert.x,
				      invert.y, invert.width, invert.height,
				      *(s32 *)(data + 0x5c), *(u16 *)(data + 0x60),
				      invert.th1, invert.th2, invert.th3,
				      invert.div_width, invert.div_height);
			}
			list_del(snapshot);
			mi_rgn_MemFreeCnt((int)snapshot, 1);
			kfree(snapshot);
		}
		list_del(group);
		mi_rgn_MemFreeCnt((int)group, 1);
		kfree(group);
	}

	print(print, arg,
	      "---------------------------------------------- End dump color invert info ------------------------------------------------\n");
	return 0;
}

int _MI_RGN_IMPL_DumpPalette(void (*print)(void *, u32, const char *, ...), u32 arg)
{
 u8 *palette = kmalloc(0x400, GFP_KERNEL);
 unsigned int i;
 void (*get_palette)(void *) = *(void (**)(void *))((u8 *)&(*(struct list_head *)((char *)&mi_rgn_data + 0xa0)) + 0xc);
 mi_rgn_MemAllocCnt(palette, 0x400, 1);
 if (!palette) {
  printk("[%s][%s][%d]Case %s BUG ON!!!\n", "/home/zhiyong.fan/work/alkaid/I6/develop_i6_ipc_Macaron-ALPHA023-0531/sdk/interface/src/rgn/../../../impl/rgn/mi_rgn_impl.c", "_MI_RGN_IMPL_DumpPalette", 0x2ce, "!pstPalette");
  BUG();
 }
 print(print, arg, "\n------------------------------------- Start dump palette--------------------------------------------------------------\n");
 print(print, arg, "%8s%8s%8s%8s%8s\n", "Index", "Alpha", "Red", "Green", "Blue");
 get_palette(palette);
 for (i = 0; i < 256; i++)
  print(print, arg, "%8d%8x%8x%8x%8x\n", i, palette[i * 4], palette[i * 4 + 1], palette[i * 4 + 2], palette[i * 4 + 3]);
 print(print, arg, "------------------------------------- End dump palette--------------------------------------------------------------\n");
 mi_rgn_MemFreeCnt((int)palette, 1);
 kfree(palette);
 return 0;
}

u32 _MI_RGN_IMPL_DumpFrontBufToFile(int (*print)(void *, void *, const char *, ...),
				    void *context, u32 arg3, u32 arg4, char **argv)
{
	const char *const name = "_MI_RGN_IMPL_DumpFrontBufToFile";
	const char *const file = "/home/zhiyong.fan/work/alkaid/I6/develop_i6_ipc_Macaron-ALPHA023-0531/sdk/interface/src/rgn/../../../impl/rgn/mi_rgn_impl.c";
	char *end = NULL;
	char *path;
	int chn_port[4];
	u32 front[8], point[2], alpha[2];
	u8 show = 1, mul_count, osd_count;
	u8 index;

	path = kmalloc(0x100, GFP_KERNEL);
	mi_rgn_MemAllocCnt(path, 0x100, 1);
	/* The vendor accounts for the allocation before clearing it. */
	memset(path, 0, 0x100);
	memset(chn_port, 0, sizeof(chn_port));
	chn_port[0] = simple_strtoul(argv[1], &end, 10);
	chn_port[2] = simple_strtoul(argv[2], &end, 10);
	chn_port[3] = simple_strtoul(argv[3], &end, 10);
	point[0] = 0;
	point[1] = 0;

	down(&(*(struct semaphore *)((char *)&mi_rgn_data + 0x158)));
	for (index = 0; index < ((u8 *)((char *)mi_rgn_bss + 0x2210))[0xf]; index++) {
		int (*get_frontbufferinfo)(u32 idx, int *port, u32 *front, u32 *point,
					   u8 *show, u32 *alpha, u8 *mul_count,
					   u8 *osd_count);
		u64 phys_addr;
		u32 width, height, stride, format;
		void *mapping;

		memset(front, 0, sizeof(front));
		/* The window ops start at +8. Slot 11 holds _mi_rgn_drv_get_frontbufferinfo. */
		get_frontbufferinfo = *(typeof(get_frontbufferinfo) *)((u8 *)&(*(struct list_head *)((char *)&mi_rgn_data + 0xa0)) + 0x34);
		get_frontbufferinfo(index, chn_port, front, point, &show, alpha,
				    &mul_count, &osd_count);
		phys_addr = (u64)front[1] << 32 | front[0];
		width = front[3];
		height = front[4];
		stride = front[5];
		format = front[6];
		/* The stock check skips the slot only if all four fields are zero. */
		if (!phys_addr && !width && !height && !stride)
			continue;

		mapping = mi_sys_Vmap(phys_addr, height * stride, 1);
		if (!mapping) {
			if (MI_DEVICE_GetDebugLevel() ||
			    MI_DEVICE_IsDebugFuncMatch(name) ||
			    MI_DEVICE_IsDebugFileMatch(file))
				MI_SYS_LOG_IMPL_PrintLog("\033[1;31m<<<%s[%d] Map error.\n\033[0m",
							 name, 0x205);
			continue;
		}

		/* Vendor bug, fixed: a long directory name overran the buffer. */
		snprintf(path, 0x100, "%s/%s_Chn%d_Port%d_frontBuf%d_fmt%d_%dX%d_stride%d",
			argv[4], chn_port[0] == 0 ? "Vpe" : "Divp", chn_port[2],
			chn_port[3], index, format, width, height, stride);
		_MI_RGN_IMPL_WriteFile(path, mapping, front[4] * front[5]);
		mi_sys_UnVmap(mapping);
		print(print, context, "dump %s chn %d port %d frontbuff info to %s\n",
		      chn_port[0] == 0 ? "Vpe" : "Divp", chn_port[2], chn_port[3], path);
	}
	up(&(*(struct semaphore *)((char *)&mi_rgn_data + 0x158)));
	mi_rgn_MemFreeCnt((int)path, 1);
	kfree(path);
	return 0;
}

u32 _MI_RGN_IMPL_DumpRgnBufToFile(int (*print)(void *, void *, const char *, ...), void *context, u32 arg3, u32 arg4, char **argv)
{
 const char *const name = "_MI_RGN_IMPL_DumpRgnBufToFile";
 const char *const file = "/home/zhiyong.fan/work/alkaid/I6/develop_i6_ipc_Macaron-ALPHA023-0531/sdk/interface/src/rgn/../../../impl/rgn/mi_rgn_impl.c";
 void *entry = NULL, *mapping;
 char *end = NULL, *path;
 u32 handle = simple_strtoul(argv[1], &end, 10);
 u8 *buf;

 path = kmalloc(0x100, GFP_KERNEL);
 mi_rgn_MemAllocCnt(path, 0x100, 1);
 memset(path, 0, 0x100);
 down(&(*(struct semaphore *)((char *)&mi_rgn_data + 0x158)));
 _MI_RGN_IMPL_GetHandleListData(handle, &entry);
 buf = entry;
 if (buf && !*(u32 *)(buf + 0x14)) {
  mapping = mi_sys_Vmap(*(u64 *)(buf + 0x28), *(u32 *)(buf + 0x38) * *(u32 *)(buf + 0x3c), 1);
  if (!mapping) {
   if (MI_DEVICE_GetDebugLevel() || MI_DEVICE_IsDebugFuncMatch(name) || MI_DEVICE_IsDebugFileMatch(file))
    MI_SYS_LOG_IMPL_PrintLog("\033[1;31m<<<%s[%d] Map error.\n\033[0m", name, 0x22b);
   up(&(*(struct semaphore *)((char *)&mi_rgn_data + 0x158)));
   /* Vendor bug, fixed: this error path leaked the path buffer. */
   mi_rgn_MemFreeCnt((int)path, 1);
   kfree(path);
   return 0xa003200d;
  }
  /* Vendor bug, fixed: a long directory name overran the buffer. */
  snprintf(path, 0x100, "%s/Rgn%d_canvasInfo_fmt%d_%dX%d_stride%d", argv[2], handle, *(u32 *)(buf + 0x40), *(u32 *)(buf + 0x34), *(u32 *)(buf + 0x38), *(u32 *)(buf + 0x3c));
  _MI_RGN_IMPL_WriteFile(path, mapping, *(u32 *)(buf + 0x38) * *(u32 *)(buf + 0x3c));
  mi_sys_UnVmap(mapping);
  print(print, context, "dump rgn %d canvas info to %s\n", handle, path);
 }
 up(&(*(struct semaphore *)((char *)&mi_rgn_data + 0x158)));
 mi_rgn_MemFreeCnt((int)path, 1);
 kfree(path);
 return 0;
}

int _MI_RGN_IMPL_DumpChannelPortInfo(void (*print)(void *, u32, const char *, ...),
				    u32 arg)
{
	const char *const source = "/home/zhiyong.fan/work/alkaid/I6/develop_i6_ipc_Macaron-ALPHA023-0531/sdk/interface/src/rgn/../../../impl/rgn/mi_rgn_impl.c";
	u8 *data = (u8 *)&(*(struct list_head *)((char *)&mi_rgn_data + 0xa0));
	struct list_head *ports = (struct list_head *)(data + 0xd4);
	struct list_head *region, *window, *port, *next_port;
	void *dump_port = NULL;
	const char *reason;
	int line;

	down(&(*(struct semaphore *)((char *)&mi_rgn_data + 0x158)));
	list_for_each(region, &(*(struct list_head *)((char *)&mi_rgn_data + 0xa0))) {
		u8 *entry = (u8 *)region;

		list_for_each(window, (struct list_head *)(entry + 8)) {
			void **window_ptr = (void **)((u8 *)window + 8);
			int (*get_chn_port)(void *, u32 *);
			int (*get_window_attr)(void *, u32 *);
			u32 chn_port[4];
			u32 window_attr[10];
			u8 *snapshot;

			get_chn_port = *(typeof(get_chn_port) *)(data + 0x24);
			get_chn_port(*window_ptr, chn_port);
			get_window_attr = *(typeof(get_window_attr) *)(data + 0x20);
			get_window_attr(*window_ptr, window_attr);
			snapshot = kmalloc(0x68, GFP_KERNEL);
			mi_rgn_MemAllocCnt(snapshot, 0x68, 1);
			if (!snapshot) {
				reason = "!pstChnPort";
				line = 614;
				goto fail;
			}

			*(u32 *)(snapshot + 8) = *(u32 *)(entry + 0x10);
			memcpy(snapshot + 0xc, entry + 0x14, 0x10);
			memcpy(snapshot + 0x20, entry + 0x28, 0x20);
			memcpy(snapshot + 0x40, window_attr, sizeof(window_attr));
			_MI_RGN_IMPL_GetDumpListHead((u8 *)chn_port, &dump_port);
			list_add_tail((struct list_head *)snapshot,
				      (struct list_head *)((u8 *)dump_port + 8));
		}
	}
	up(&(*(struct semaphore *)((char *)&mi_rgn_data + 0x158)));

	list_for_each_safe(port, next_port, ports) {
		u8 *entry = (u8 *)port;
		struct list_head *snapshot, *next_snapshot;
		u8 index;

		print(print, arg,
		      "\n--------------------------------------- Start dump %s Channel %d port %d info -------------------------------------------------------\n",
		      *(u32 *)(entry + 0x14) ? "Divp" : "Vpe",
		      *(s32 *)(entry + 0x1c), *(s32 *)(entry + 0x20));
		print(print, arg,
		      "--------------------------------------------------- Scaling Info --------------------------------------------------------------------\n");
		print(print, arg, "%17s%17s%17s%17s\n%17d%17d%17d%17d\n",
		      "CanvasWidth", "CanvasHeight", "ScreenWidth", "ScreenHeight",
		      *(s32 *)(entry + 0x28), *(s32 *)(entry + 0x2c),
		      *(s32 *)(entry + 0x30), *(s32 *)(entry + 0x34));
		print(print, arg,
		      "-------------------------------------------------- frontbuff info ------------------------------------------------------------------\n");
		print(print, arg, "%6s%6s%9s%9s%6s%8s%9s%9s%9s%9s%10s%9s%8s%8s%7s%7s\n",
		      "Index", "bShow", "OffsetX", "OffsetY", "Width", "Height",
		      "Stride", "Format", "VirAddr", "PhyAddr", "AlphaMode",
		      "AlphaVal", "BgAlpha", "FgAlpha", "BufCnt", "OsdCnt");

		for (index = 0; index < entry[0x38]; index++) {
			const u8 *buf = *(u8 **)(entry + 0x24) + index * 0x40;
			u32 alpha_mode = *(const u32 *)(buf + 0x28);

			if (alpha_mode == 0) {
				print(print, arg, "%6d%6d%9d%9d%6d%8d%9d%9d%9x%9llx%10s%9s%8d%8d%7d%7d\n",
				      index, buf[0], *(const s32 *)(buf + 0x30),
				      *(const s32 *)(buf + 0x34), *(const s32 *)(buf + 0x14),
				      *(const s32 *)(buf + 0x18), *(const s32 *)(buf + 0x1c),
				      *(const s32 *)(buf + 0x20), *(const u32 *)(buf + 0x10),
				      *(const u64 *)(buf + 8), "Pixel", "", buf[0x2c],
				      buf[0x2d], buf[0x38], buf[0x39]);
			} else if (alpha_mode == 1) {
				print(print, arg, "%6d%6d%9d%9d%6d%8d%9d%9d%9x%9llx%10s%9d%8s%8s%7d%7d\n",
				      index, buf[0], *(const s32 *)(buf + 0x30),
				      *(const s32 *)(buf + 0x34), *(const s32 *)(buf + 0x14),
				      *(const s32 *)(buf + 0x18), *(const s32 *)(buf + 0x1c),
				      *(const s32 *)(buf + 0x20), *(const u32 *)(buf + 0x10),
				      *(const u64 *)(buf + 8), "Constant", buf[0x2c],
				      "", "", buf[0x38], buf[0x39]);
			} else {
				reason = "1";
				line = 653;
				goto fail;
			}
		}
		mi_rgn_MemFreeCnt(*(int *)(entry + 0x24), 1);
		kfree(*(void **)(entry + 0x24));

		print(print, arg,
		      "--------------------------------------------------- region info --------------------------------------------------------------------\n");
		print(print, arg, "%8s%7s%7s%7s%9s%7s%7s%7s%10s%10s%8s%9s%9s%10s%8s%8s\n",
		      "Handle", "Type", "bShow", "Layer", "Color", "Width", "Height",
		      "Stride", "PositionX", "PositionY", "Format", "VirAddr",
		      "PhyAddr", "AlphaMode", "BgAlpha", "FgAlpha");
		list_for_each_safe(snapshot, next_snapshot, (struct list_head *)(entry + 8)) {
			const u8 *row = (const u8 *)snapshot;
			u32 type = *(const u32 *)(row + 0xc);

			if (type == 0) {
				u32 alpha_mode = *(const u32 *)(row + 0x50);

				if (alpha_mode == 0) {
					print(print, arg, "%8d%7s%7d%7d%9s%7d%7d%7d%10d%10d%8d%9x%9llx%10s%8d%8d\n",
					      *(const s32 *)(row + 8), "OSD", row[0x40],
					      *(const s32 *)(row + 0x4c), "",
					      *(const s32 *)(row + 0x14), *(const s32 *)(row + 0x18),
					      *(const s32 *)(row + 0x34), *(const s32 *)(row + 0x44),
					      *(const s32 *)(row + 0x48), *(const s32 *)(row + 0x10),
					      *(const u32 *)(row + 0x28), *(const u64 *)(row + 0x20),
					      "Pixel", row[0x54], row[0x55]);
				} else if (alpha_mode == 1) {
					print(print, arg, "%8d%7s%7d%7d%9s%7d%7d%7d%10d%10d%8d%9x%9llx%10s%8d\n",
					      *(const s32 *)(row + 8), "OSD", row[0x40],
					      *(const s32 *)(row + 0x4c), "",
					      *(const s32 *)(row + 0x14), *(const s32 *)(row + 0x18),
					      *(const s32 *)(row + 0x34), *(const s32 *)(row + 0x44),
					      *(const s32 *)(row + 0x48), *(const s32 *)(row + 0x10),
					      *(const u32 *)(row + 0x28), *(const u64 *)(row + 0x20),
					      "Constant", row[0x54]);
				} else {
					reason = "1";
					line = 685;
					goto fail;
				}
			} else if (type == 1) {
				print(print, arg, "%8d%7s%7d%7d%9x%7d%7d%7s%10d%10d%8s%9s%9s\n",
				      *(const s32 *)(row + 8), "COVER", row[0x40],
				      *(const s32 *)(row + 0x4c), *(const u32 *)(row + 0x58),
				      *(const s32 *)(row + 0x50), *(const s32 *)(row + 0x54),
				      "", *(const s32 *)(row + 0x44), *(const s32 *)(row + 0x48),
				      "", "", "");
			}

			list_del(snapshot);
			mi_rgn_MemFreeCnt((int)snapshot, 1);
			kfree(snapshot);
		}

		print(print, arg,
		      "--------------------------------------- End dump %s Channel %d port %d info --------------------------------------------------------\n",
		      *(u32 *)(entry + 0x14) ? "Divp" : "Vpe",
		      *(s32 *)(entry + 0x1c), *(s32 *)(entry + 0x20));
		list_del(port);
		mi_rgn_MemFreeCnt((int)port, 1);
		kfree(port);
	}
	return 0;

fail:
	printk("[%s][%s][%d]Case %s BUG ON!!!\n", source,
	       "_MI_RGN_IMPL_DumpChannelPortInfo", line, reason);
	BUG();
}

int _MI_RGN_IMPL_OnDumpDevAttr(void *arg1, void *arg2, void *arg3, void *arg4)
{
	_MI_RGN_IMPL_GetCapability(arg1, (u32)arg2);
	_MI_RGN_IMPL_DumpRegionAttr(arg1, (u32)arg2);
	_MI_RGN_IMPL_DumpChannelPortInfo(arg1, (u32)arg2);
	_MI_RGN_IMPL_DumpColorInvertAttr(arg1, (u32)arg2);
	_MI_RGN_IMPL_DumpBufUsedInfo(arg1, (u32)arg2);
	return 0;
}

int MI_RGN_IMPL_DeInit(void)
{
	u8 *data = (u8 *)&(*(struct list_head *)((char *)&mi_rgn_data + 0xa0));
	struct list_head *region, *next_region, *windows, *window, *next_window;
	void *device;

	if (!(*(u8 *)((char *)&mi_rgn_data + 0x10e)))
		return (int)0xa0032012;

	(*(u8 *)((char *)&mi_rgn_data + 0x10e)) = 0;
	down(&(*(struct semaphore *)((char *)&mi_rgn_data + 0x158)));
	list_for_each_safe(region, next_region, &(*(struct list_head *)((char *)&mi_rgn_data + 0xa0))) {
		u8 *region_data = (u8 *)region;

		windows = (struct list_head *)(region_data + 8);
		list_for_each_safe(window, next_window, windows) {
			u32 *window_handle = (u32 *)((u8 *)window + 8);

			(*(void (**)(u32))(data + 0x18))(*window_handle);
			list_del(window);
			printk("\033[1;31mApps need check buffer clear flow. Driver clear window handler buffer %lx.\n\033[0m",
			       (unsigned long)*window_handle);
			mi_rgn_MemFreeCnt((int)window, 1);
			kfree(window);
		}

		if (!*(u32 *)(region_data + 0x14))
			(*(void (**)(void *))(data + 0x60))(region_data + 0x28);

		list_del(region);
		printk("\033[1;31mApps need check buffer clear flow. Driver clear region handler %d.\n\033[0m",
		       *(int *)(region_data + 0x10));
		mi_rgn_MemFreeCnt((int)region, 1);
		kfree(region);
	}
	up(&(*(struct semaphore *)((char *)&mi_rgn_data + 0x158)));

	device = *(void **)(((u8 *)((char *)mi_rgn_bss + 0x2210)) + 0x6c);
	if (device)
		mi_sys_UnRegisterDev(device);
	mi_rgn_Deinit();
	mi_rgn_DrvDeinit();
	mi_rgn_MemCntPrint();
	return 0;
}

int MI_RGN_IMPL_Create(u32 handle, int *attributes)
{
	const char *const name = "MI_RGN_IMPL_Create";
	const char *const check_name = "_MI_RGN_IMPL_CheckRgnOsdAttr";
	const char *const file_name = "/home/zhiyong.fan/work/alkaid/I6/develop_i6_ipc_Macaron-ALPHA023-0531/sdk/interface/src/rgn/../../../impl/rgn/mi_rgn_impl.c";
	const char *const null_format = "\033[1;31m<<<%s[%d] parameter pointer is null.[%s,%d]\n\033[0m";
	u8 *data = (u8 *)&(*(struct list_head *)((char *)&mi_rgn_data + 0xa0));
	void *region = NULL;
	u8 *entry;
	char canvas_name[30];
	int (*alloc_canvas)(u32 *canvas, char *heap_name, char *name, u8 flag);
	u32 width, height, format;
	u32 osd_error_line, dimension;
	unsigned int limit_offset;
	const char *align_error;
	int ret;

#define RGN_CREATE_LOG_ENABLED(level, func) \
	(MI_DEVICE_GetDebugLevel() > (level) || \
	 MI_DEVICE_IsDebugFuncMatch(func) || MI_DEVICE_IsDebugFileMatch(file_name))

	if (RGN_CREATE_LOG_ENABLED(3, name))
		MI_SYS_LOG_IMPL_PrintLog("\033[1;36m>>>%s[%d] \n\033[0m", name, 0x47d);

	if (!attributes) {
		if (RGN_CREATE_LOG_ENABLED(0, name))
			MI_SYS_LOG_IMPL_PrintLog(null_format, name, 0x47e, name, 0x47e);
		return 0xa0032006;
	}
	if (handle >= 0x400) {
		if (RGN_CREATE_LOG_ENABLED(0, name))
			MI_SYS_LOG_IMPL_PrintLog("\033[1;31m<<<%s[%d] Handle num out of range.\n\033[0m",
						 name, 0x47f);
		return 0xa0032001;
	}
	if (!(*(u8 *)((char *)&mi_rgn_data + 0x10e))) {
		if (RGN_CREATE_LOG_ENABLED(0, name))
			MI_SYS_LOG_IMPL_PrintLog("\033[1;31m<<<%s[%d] RGN did not initialize\n\033[0m",
						 name, 0x480, name, 0x480);
		return 0xa0032010;
	}

	down(&(*(struct semaphore *)((char *)&mi_rgn_data + 0x158)));
	_MI_RGN_IMPL_GetHandleListData(handle, &region);
	if (region) {
		if (RGN_CREATE_LOG_ENABLED(0, name))
			MI_SYS_LOG_IMPL_PrintLog("\033[1;31m<<<%s[%d] Handle exists.\n\033[0m",
						 name, 0x487);
		ret = 0xa0032001;
		goto unlock;
	}

	entry = kmalloc(0x50, GFP_KERNEL);
	mi_rgn_MemAllocCnt(entry, 0x50, 1);
	if (!entry) {
		if (RGN_CREATE_LOG_ENABLED(0, name))
			MI_SYS_LOG_IMPL_PrintLog(null_format, name, 0x491, name, 0x491);
		ret = 0xa003200c;
		goto unlock;
	}

	memset(entry, 0, 0x50);
	INIT_LIST_HEAD((struct list_head *)(entry + 8));
	if (attributes[0] == 1)
		goto insert_region;
	if (attributes[0] != 0) {
		if (RGN_CREATE_LOG_ENABLED(0, name))
			MI_SYS_LOG_IMPL_PrintLog("\033[1;31m<<<%s[%d] Region type error!\n\033[0m",
						 name, 0x4c1);
		ret = 0xa0032003;
		goto free_entry;
	}

	height = attributes[3];
	if (height < *(u16 *)(((u8 *)((char *)mi_rgn_bss + 0x2210)) + 0x1a) ||
	    height > *(u16 *)(((u8 *)((char *)mi_rgn_bss + 0x2210)) + 0x1e)) {
		osd_error_line = 0x6e;
		limit_offset = 0x1a;
		dimension = 3;
		goto bad_dimension;
	}
	width = attributes[2];
	if (width < *(u16 *)(((u8 *)((char *)mi_rgn_bss + 0x2210)) + 0x18) ||
	    width > *(u16 *)(((u8 *)((char *)mi_rgn_bss + 0x2210)) + 0x1c)) {
		osd_error_line = 0x6f;
		limit_offset = 0x18;
		dimension = 2;
		goto bad_dimension;
	}
	format = attributes[1];
	if (format >= 7 || !((u8 *)((char *)mi_rgn_bss + 0x2210))[format])
		goto bad_osd_attr;

	if (format == 2 && (width & 3)) {
		osd_error_line = 0x78;
		align_error = "\033[1;31m[MI ERR ]: %s[%d]: I2 format need to align up to 1 byte a pixel\n\033[0m";
		goto bad_alignment;
	}
	if (format == 3 && (width & 1)) {
		osd_error_line = 0x7b;
		align_error = "\033[1;31m[MI ERR ]: %s[%d]: I4 format need to align up to 1 byte a pixel\n\033[0m";
		goto bad_alignment;
	}

	*(u32 *)(entry + 0x40) = format;
	*(u32 *)(entry + 0x38) = attributes[3];
	*(u32 *)(entry + 0x34) = attributes[2];
	memset(canvas_name, 0, sizeof(canvas_name));
	sprintf(canvas_name, "rgn-bb_%d", handle);
	alloc_canvas = *(typeof(alloc_canvas) *)(data + 0x5c);
	if (alloc_canvas((u32 *)(entry + 0x28), NULL, canvas_name, 1)) {
		if (RGN_CREATE_LOG_ENABLED(0, name))
			MI_SYS_LOG_IMPL_PrintLog("\033[1;31m<<<%s[%d] MiSys alloc buffer error!\n\033[0m",
						 name, 0x4ae);
		ret = 0xa003200c;
		goto free_entry;
	}

	if (RGN_CREATE_LOG_ENABLED(4, name))
		MI_SYS_LOG_IMPL_PrintLog("\033[1;32m[MI INFO]:%s[%d]: Canvas pa alloc %llx\n\033[0m",
					 name, 0x4b4, *(u64 *)(entry + 0x28));

insert_region:
	*(u32 *)(entry + 0x10) = handle;
	memcpy(entry + 0x14, attributes, 4 * sizeof(*attributes));
	if (RGN_CREATE_LOG_ENABLED(4, name))
		MI_SYS_LOG_IMPL_PrintLog("\033[1;32m[MI INFO]:%s[%d]: handle %d\n\033[0m",
					 name, 0x4cb, *(u32 *)(entry + 0x10));
	list_add_tail((struct list_head *)entry, &(*(struct list_head *)((char *)&mi_rgn_data + 0xa0)));
	up(&(*(struct semaphore *)((char *)&mi_rgn_data + 0x158)));
	if (RGN_CREATE_LOG_ENABLED(3, name))
		MI_SYS_LOG_IMPL_PrintLog("\033[1;36m<<<%s[%d] \n\033[0m", name, 0x4cf);
	return 0;

bad_alignment:
	if (RGN_CREATE_LOG_ENABLED(0, check_name))
		MI_SYS_LOG_IMPL_PrintLog("\033[1;31m<<<%s[%d] Check ALIGN false!\n\033[0m",
					 check_name, osd_error_line);
	if (RGN_CREATE_LOG_ENABLED(0, check_name))
		MI_SYS_LOG_IMPL_PrintLog(align_error, check_name, osd_error_line);
	goto bad_osd_attr;

bad_dimension:
	if (RGN_CREATE_LOG_ENABLED(0, check_name))
		MI_SYS_LOG_IMPL_PrintLog("\033[1;31m<<<%s[%d]  parameter is out of range.[%s,%d][MIN %d MAX %d PARA %d]\n\033[0m",
					 check_name, osd_error_line, check_name, osd_error_line,
					 *(u16 *)(((u8 *)((char *)mi_rgn_bss + 0x2210)) + limit_offset),
					 *(u16 *)(((u8 *)((char *)mi_rgn_bss + 0x2210)) + limit_offset + 4),
					 attributes[dimension]);
bad_osd_attr:
	if (RGN_CREATE_LOG_ENABLED(0, name))
		MI_SYS_LOG_IMPL_PrintLog("\033[1;31m<<<%s[%d] Check osd attr error!\n\033[0m",
					 name, 0x4a1);
	ret = 0xa0032003;
free_entry:
	mi_rgn_MemFreeCnt((int)entry, 1);
	kfree(entry);
unlock:
	up(&(*(struct semaphore *)((char *)&mi_rgn_data + 0x158)));
	return ret;
#undef RGN_CREATE_LOG_ENABLED
}

u32 MI_RGN_IMPL_Destroy(u32 handle)
{
 const char *name = "MI_RGN_IMPL_Destroy";
 const char *file = "/home/zhiyong.fan/work/alkaid/I6/develop_i6_ipc_Macaron-ALPHA023-0531/sdk/interface/src/rgn/../../../impl/rgn/mi_rgn_impl.c";
 u8 *data = (u8 *)&(*(struct list_head *)((char *)&mi_rgn_data + 0xa0)), *entry = NULL;
 struct list_head *head, *node, *next;
 if (!(*(u8 *)((char *)&mi_rgn_data + 0x10e))) {
  if (MI_DEVICE_GetDebugLevel() || MI_DEVICE_IsDebugFuncMatch(name) || MI_DEVICE_IsDebugFileMatch(file))
   MI_SYS_LOG_IMPL_PrintLog("\033[1;31m<<<%s[%d] RGN did not initialize\n\033[0m", name, 0x4db, name, 0x4db);
  return 0xa0032010;
 }
 if (handle >= 0x400) {
  if (MI_DEVICE_GetDebugLevel() || MI_DEVICE_IsDebugFuncMatch(name) || MI_DEVICE_IsDebugFileMatch(file))
   MI_SYS_LOG_IMPL_PrintLog("\033[1;31m<<<%s[%d] Handle num out of range.\n\033[0m", name, 0x4dc);
  return 0xa0032001;
 }
 down(&(*(struct semaphore *)((char *)&mi_rgn_data + 0x158)));
 _MI_RGN_IMPL_GetHandleListData(handle, (void **)&entry);
 if (!entry) {
  if (MI_DEVICE_GetDebugLevel() || MI_DEVICE_IsDebugFuncMatch(name) || MI_DEVICE_IsDebugFileMatch(file))
   MI_SYS_LOG_IMPL_PrintLog("\033[1;31m<<<%s[%d] Handle not found.\n\033[0m", name, 0x4e3);
  up(&(*(struct semaphore *)((char *)&mi_rgn_data + 0x158)));
  return 0xa0032001;
 }
 head = (struct list_head *)(entry + 8);
 list_for_each_safe(node, next, head) {
  (*(void (**)(u32))(data + 0x18))(*(u32 *)((u8 *)node + 8));
  list_del(node);
  mi_rgn_MemFreeCnt((int)node, 1);
  kfree(node);
 }
 if (*(u32 *)(entry + 0x14) == 0)
  (*(void (**)(void *))(data + 0x60))(entry + 0x28);
 else if (*(u32 *)(entry + 0x14) != 1) {
  printk("[%s][%s][%d]Case %s BUG ON!!!\n", file, name, 0x4fa, "1");
  BUG();
 }
 list_del((struct list_head *)entry);
 mi_rgn_MemFreeCnt((int)entry, 1);
 kfree(entry);
 up(&(*(struct semaphore *)((char *)&mi_rgn_data + 0x158)));
 return 0;
}

int MI_RGN_IMPL_AttachToChn(u32 handle, int *port, u8 *attr)
{
 const char *name = "MI_RGN_IMPL_AttachToChn";
 const char *file = "/home/zhiyong.fan/work/alkaid/I6/develop_i6_ipc_Macaron-ALPHA023-0531/sdk/interface/src/rgn/../../../impl/rgn/mi_rgn_impl.c";
 u8 *data = (u8 *)&(*(struct list_head *)((char *)&mi_rgn_data + 0xa0)), *owner = NULL;
 void *window = NULL;
 struct list_head *node;
 const char *error;
 unsigned int line;
 int ret;
#define LOG_ENABLED (MI_DEVICE_GetDebugLevel() || MI_DEVICE_IsDebugFuncMatch(name) || MI_DEVICE_IsDebugFileMatch(file))
 if (!data[0x6e]) {
  if (LOG_ENABLED) MI_SYS_LOG_IMPL_PrintLog("\033[1;31m<<<%s[%d] RGN did not initialize\n\033[0m", name, 0x60a, name, 0x60a);
  return 0xa0032010;
 }
 if (!port || !attr) {
  line = !port ? 0x60b : 0x60c;
  if (LOG_ENABLED) MI_SYS_LOG_IMPL_PrintLog("\033[1;31m<<<%s[%d] parameter pointer is null.[%s,%d]\n\033[0m", name, line, name, line);
  return 0xa0032006;
 }
 down(&(*(struct semaphore *)((char *)&mi_rgn_data + 0x158)));
 _MI_RGN_IMPL_GetHandleListData(handle, (void **)&owner);
 if (!owner) {
  if (LOG_ENABLED) MI_SYS_LOG_IMPL_PrintLog("\033[1;31m<<<%s[%d] Handle not found.\n\033[0m", name, 0x613);
  ret = 0xa0032001; goto out;
 }
 ret = _MI_RGN_IMPL_GetWindowListData(owner, port, &window);
 if (ret || window) {
  if (LOG_ENABLED) MI_SYS_LOG_IMPL_PrintLog("\033[1;31m<<<%s[%d] Channel port has been attached.\n\033[0m", name, 0x61b);
  ret = 0xa0032012; goto out;
 }
 if (*(u32 *)(owner + 0x14) == 0) {
  ret = _MI_RGN_IMPL_CheckOsdColorInvAttr(attr + 0x18, (u32 *)(owner + 0x1c));
  error = "\033[1;31m<<<%s[%d] Osd color invert error\n\033[0m"; line = 0x628;
  if (ret) goto attr_error;
  ret = _MI_RGN_IMPL_CheckOsdAlphaAttr((u32 *)(attr + 0x10));
  error = "\033[1;31m<<<%s[%d] Osd alpha para error\n\033[0m"; line = 0x62e;
  if (ret) goto attr_error;
  ret = _MI_RGN_IMPL_CheckOsdPosAttr((u32 *)(attr + 4), *(u32 *)(owner + 0x18));
  error = "\033[1;31m<<<%s[%d] Osd pos error\n\033[0m"; line = 0x634;
 } else if (*(u32 *)(owner + 0x14) == 1) {
  ret = _MI_RGN_IMPL_CheckCoverAttr((u32 *)(attr + 4), (u32 *)(attr + 0xc));
  error = "\033[1;31m<<<%s[%d] Cover attr error!\n\033[0m"; line = 0x63e;
 } else {
  printk("[%s][%s][%d]Case %s BUG ON!!!\n", file, name, 0x645, "1"); BUG();
 }
 if (ret) {
attr_error:
  if (LOG_ENABLED) MI_SYS_LOG_IMPL_PrintLog(error, name, line);
  goto out;
 }
 node = kmalloc(12, GFP_KERNEL);
 mi_rgn_MemAllocCnt(node, 12, 1);
 if (!node) {
  if (LOG_ENABLED) MI_SYS_LOG_IMPL_PrintLog("\033[1;31m<<<%s[%d] parameter pointer is null.[%s,%d]\n\033[0m", name, 0x64c, name, 0x64c);
  ret = 0xa003200c; goto out;
 }
 memset(node, 0, 12);
 ret = (*(int (**)(void *, int *, u8 *, void *, void *))(data + 0x14))((u8 *)node + 8, port, attr, owner + 0x14, owner + 0x28);
 if (ret) {
  if (LOG_ENABLED) MI_SYS_LOG_IMPL_PrintLog("\033[1;31m<<<%s[%d] Window create error.\n\033[0m", name, 0x653);
  mi_rgn_MemFreeCnt((int)node, 1); kfree(node);
 } else {
  list_add_tail(node, (struct list_head *)(owner + 8));
  if (MI_DEVICE_GetDebugLevel() > 4 || MI_DEVICE_IsDebugFuncMatch(name) || MI_DEVICE_IsDebugFileMatch(file))
   MI_SYS_LOG_IMPL_PrintLog("\033[1;32m[MI INFO]:%s[%d]: Handle %d attached to mode %d channel %d port %d x %d y %d success\n\033[0m", name, 0x659, handle, port[0], port[2], port[3], *(u32 *)(attr + 4), *(u32 *)(attr + 8));
 }
out:
 up(&(*(struct semaphore *)((char *)&mi_rgn_data + 0x158))); return ret;
#undef LOG_ENABLED
}

int MI_RGN_IMPL_DetachFromChn(u32 handle, u32 *port)
{
 const char *name = "MI_RGN_IMPL_DetachFromChn";
 const char *file = "/home/zhiyong.fan/work/alkaid/I6/develop_i6_ipc_Macaron-ALPHA023-0531/sdk/interface/src/rgn/../../../impl/rgn/mi_rgn_impl.c";
 void *entry = NULL, *window = NULL;
 u8 *data = (u8 *)&(*(struct list_head *)((char *)&mi_rgn_data + 0xa0));
 if (!(*(u8 *)((char *)&mi_rgn_data + 0x10e))) {
  if (MI_DEVICE_GetDebugLevel() || MI_DEVICE_IsDebugFuncMatch(name) || MI_DEVICE_IsDebugFileMatch(file))
   MI_SYS_LOG_IMPL_PrintLog("\033[1;31m<<<%s[%d] RGN did not initialize\n\033[0m", name, 0x669, name, 0x669);
  return 0xa0032010;
 }
 if (!port) {
  if (MI_DEVICE_GetDebugLevel() || MI_DEVICE_IsDebugFuncMatch(name) || MI_DEVICE_IsDebugFileMatch(file))
   MI_SYS_LOG_IMPL_PrintLog("\033[1;31m<<<%s[%d] parameter pointer is null.[%s,%d]\n\033[0m", name, 0x66a, name, 0x66a);
  return 0xa0032006;
 }
 down(&(*(struct semaphore *)((char *)&mi_rgn_data + 0x158)));
 _MI_RGN_IMPL_GetHandleListData(handle, &entry);
 if (!entry) {
  if (MI_DEVICE_GetDebugLevel() || MI_DEVICE_IsDebugFuncMatch(name) || MI_DEVICE_IsDebugFileMatch(file))
   MI_SYS_LOG_IMPL_PrintLog("\033[1;31m<<<%s[%d] Handle not found.\n\033[0m", name, 0x671);
  up(&(*(struct semaphore *)((char *)&mi_rgn_data + 0x158)));
  return 0xa0032001;
 }
 if (_MI_RGN_IMPL_GetWindowListData(entry, (int *)port, &window) || !window) {
  if (MI_DEVICE_GetDebugLevel() || MI_DEVICE_IsDebugFuncMatch(name) || MI_DEVICE_IsDebugFileMatch(file))
   MI_SYS_LOG_IMPL_PrintLog("\033[1;31m<<<%s[%d] pstChnPort and handle do not match.\n\033[0m", name, 0x679);
  up(&(*(struct semaphore *)((char *)&mi_rgn_data + 0x158)));
  return 0xa0032012;
 }
 (*(void (**)(u32))(data + 0x18))(*(u32 *)((u8 *)window + 8));
 list_del((struct list_head *)window);
 mi_rgn_MemFreeCnt((int)window, 1);
 kfree(window);
 if (MI_DEVICE_GetDebugLevel() > 4 || MI_DEVICE_IsDebugFuncMatch(name) || MI_DEVICE_IsDebugFileMatch(file))
  MI_SYS_LOG_IMPL_PrintLog("\033[1;32m[MI INFO]:%s[%d]: Handle %d detached success mode %d channel %d port %d\n\033[0m", name, 0x681, handle, port[0], port[2], port[3]);
 up(&(*(struct semaphore *)((char *)&mi_rgn_data + 0x158)));
 return 0;
}

s64 mi_rgn_GetCurTime(void)
{
	struct timespec64 now;
	u32 scratch[2];

	/* The stock function clears a separate eight-byte stack slot. */
	memset(scratch, 0, sizeof(scratch));
	ktime_get_ts64(&now);

	/* The stock conversion uses only the signed low word of tv_sec. */
	return (s64)(s32)now.tv_sec * NSEC_PER_SEC + now.tv_nsec;
}

bool _mi_rgn_drv_check_canvasinfo_empty(const u32 *canvas)
{
	return !canvas[1] && !canvas[0] && !canvas[4] &&
	       !canvas[3] && !canvas[5] && !canvas[2];
}

void _mi_rgn_drv_buf_set_color_key_mask(u32 mask)
{
	(*(u32 *)((char *)mi_rgn_bss + 0x2280)) = mask;
}

int _mi_rgn_drv_get_chport_list_head(int *port, void **head)
{
	const char *const name = "_mi_rgn_drv_get_chport_list_head";
	const char *const file = "/home/zhiyong.fan/work/alkaid/I6/develop_i6_ipc_Macaron-ALPHA023-0531/sdk/interface/src/rgn/../../../impl/rgn/mi_rgn_drv.c";
	unsigned int line, max;
	int value;

	if (!port || !head) {
		line = !port ? 0x30b : 0x30c;
		if (MI_DEVICE_GetDebugLevel() || MI_DEVICE_IsDebugFuncMatch(name) ||
		    MI_DEVICE_IsDebugFileMatch(file))
			MI_SYS_LOG_IMPL_PrintLog("\033[1;31m<<<%s[%d] parameter pointer is null.[%s,%d]\n\033[0m", name, line, name, line);
		printk("[%s][%s][%d]Case %s BUG ON!!!\n", file, name, line, "TRUE");
		BUG();
	}
	*head = NULL;
	if (port[0] == 0) {
		if ((u32)port[2] >= 2) {
			line = 0x313; max = 1; value = port[2];
		} else if ((u32)port[3] >= 4) {
			line = 0x314; max = 3; value = port[3];
		} else {
			*head = ((u8 *)((char *)mi_rgn_bss + 0x2288)) + port[2] * 0x5e0 + port[3] * 0x178;
			return 0;
		}
	} else if (port[0] == 1) {
		if ((u32)port[2] >= 6) {
			line = 0x31b; max = 5; value = port[2];
		} else if (port[3]) {
			line = 0x31c; max = 0; value = port[3];
		} else {
			*head = ((u8 *)((char *)mi_rgn_bss + 0x2288)) + 0xbc0 + port[2] * 0x178;
			return 0;
		}
	} else {
		return 0xa0032003;
	}
	if (MI_DEVICE_GetDebugLevel() || MI_DEVICE_IsDebugFuncMatch(name) ||
	    MI_DEVICE_IsDebugFileMatch(file))
		MI_SYS_LOG_IMPL_PrintLog("\033[1;31m<<<%s[%d]  parameter is out of range.[%s,%d][MIN %d MAX %d PARA %d]\n\033[0m", name, line, name, line, 0, max, value);
	return 0xa0032003;
}

int _mi_rgn_drv_scale_rect(int *port, u32 *src, u32 *dst)
{
 const char *const name = "_mi_rgn_drv_scale_rect";
 const char *const file = "/home/zhiyong.fan/work/alkaid/I6/develop_i6_ipc_Macaron-ALPHA023-0531/sdk/interface/src/rgn/../../../impl/rgn/mi_rgn_drv.c";
 unsigned int line = 0; u32 *bad = NULL; void *head = NULL; int ret;
 if (src[0] > 0x1000) { line = 0x7f1; bad = &src[0]; }
 else if (src[1] > 0x1000) { line = 0x7f2; bad = &src[1]; }
 else if (dst[0] > 0x1000) { line = 0x7f3; bad = &dst[0]; }
 else if (dst[1] > 0x1000) { line = 0x7f4; bad = &dst[1]; }
 if (bad) {
  if (MI_DEVICE_GetDebugLevel() || MI_DEVICE_IsDebugFuncMatch(name) || MI_DEVICE_IsDebugFileMatch(file))
   MI_SYS_LOG_IMPL_PrintLog("\033[1;31m<<<%s[%d]  parameter is out of range.[%s,%d][MIN %d MAX %d PARA %d]\n\033[0m", name, line, name, line, 0, 0x1000, *bad);
  return 0xa0032003;
 }
 if (dst[1] != src[1] && src[0] > 1920) {
  if (MI_DEVICE_GetDebugLevel() || MI_DEVICE_IsDebugFuncMatch(name) || MI_DEVICE_IsDebugFileMatch(file))
   MI_SYS_LOG_IMPL_PrintLog("\033[1;31m<<<%s[%d] SrcW can't exceed 1920 when do vscaling\n\033[0m", name, 0x7fb);
  return 0xa0032003;
 }
 if (dst[0] < src[0]) {
  if (MI_DEVICE_GetDebugLevel() > 1 || MI_DEVICE_IsDebugFuncMatch(name) || MI_DEVICE_IsDebugFileMatch(file))
   MI_SYS_LOG_IMPL_PrintLog("\033[1;33m[MI WRN ]: %s[%d]: dstW=%d, srcW=%d, dstW should not be less than srcW, set srcW to %d\n\033[0m", name, 0x802, dst[0], src[0], dst[0]);
  src[0] = dst[0];
 }
 if (dst[1] < src[1]) {
  if (MI_DEVICE_GetDebugLevel() > 1 || MI_DEVICE_IsDebugFuncMatch(name) || MI_DEVICE_IsDebugFileMatch(file))
   MI_SYS_LOG_IMPL_PrintLog("\033[1;33m[MI WRN ]: %s[%d]: dstH=%d, srcH=%d, dstH should not be less than srcH, set srcH to %d\n\033[0m", name, 0x808, dst[1], src[1], dst[1]);
  src[1] = dst[1];
 }
 ret = _mi_rgn_drv_get_chport_list_head(port, &head);
 if (!ret) {
  *(u32 *)((u8 *)head + 0x14) = src[0]; *(u32 *)((u8 *)head + 0x18) = src[1];
  *(u32 *)((u8 *)head + 0x1c) = dst[0]; *(u32 *)((u8 *)head + 0x20) = dst[1];
  *((u8 *)head + 0x24) = 1;
 } else if (MI_DEVICE_GetDebugLevel() || MI_DEVICE_IsDebugFuncMatch(name) || MI_DEVICE_IsDebugFileMatch(file))
  MI_SYS_LOG_IMPL_PrintLog("\033[1;31m<<<%s[%d] Get ch port List fail.\n\033[0m", name, 0x80f);
 return ret;
}

int _mi_rgn_drv_window_getchport(void *window, u32 *chport)
{
	const char *const name = "_mi_rgn_drv_window_getchport";
	const char *const file = "/home/zhiyong.fan/work/alkaid/I6/develop_i6_ipc_Macaron-ALPHA023-0531/sdk/interface/src/rgn/../../../impl/rgn/mi_rgn_drv.c";
	unsigned int line;
	int i;

	if (!window || !chport) {
		line = !window ? 0xd4c : 0xd4d;
		if (MI_DEVICE_GetDebugLevel() || MI_DEVICE_IsDebugFuncMatch(name) ||
		    MI_DEVICE_IsDebugFileMatch(file))
			MI_SYS_LOG_IMPL_PrintLog("\033[1;31m<<<%s[%d] parameter pointer is null.[%s,%d]\n\033[0m", name, line, name, line);
		printk("[%s][%s][%d]Case %s BUG ON!!!\n", file, name, line, "TRUE");
		BUG();
	}
	for (i = 0; i < 4; i++)
		chport[i] = *(u32 *)((u8 *)window + 0xc + i * 4);
	return 0;
}

int _mi_rgn_drv_window_getattr(void *window, u32 *attr)
{
	const char *const name = "_mi_rgn_drv_window_getattr";
	const char *const file = "/home/zhiyong.fan/work/alkaid/I6/develop_i6_ipc_Macaron-ALPHA023-0531/sdk/interface/src/rgn/../../../impl/rgn/mi_rgn_drv.c";
	unsigned int line;
	int i;

	if (!window || !attr) {
		line = !window ? 0xd58 : 0xd59;
		if (MI_DEVICE_GetDebugLevel() || MI_DEVICE_IsDebugFuncMatch(name) ||
		    MI_DEVICE_IsDebugFileMatch(file))
			MI_SYS_LOG_IMPL_PrintLog("\033[1;31m<<<%s[%d] parameter pointer is null.[%s,%d]\n\033[0m", name, line, name, line);
		printk("[%s][%s][%d]Case %s BUG ON!!!\n", file, name, line, "TRUE");
		BUG();
	}
	if (MI_DEVICE_GetDebugLevel() > 3 || MI_DEVICE_IsDebugFuncMatch(name) ||
	    MI_DEVICE_IsDebugFileMatch(file))
		MI_SYS_LOG_IMPL_PrintLog("\033[1;36m>>>%s[%d] \n\033[0m", name, 0xd5a);
	for (i = 0; i < 10; i++)
		attr[i] = *(u32 *)((u8 *)window + 0x1c + i * 4);
	return 0;
}

int mi_rgn_DrvGetInstance(void *window_ops, u32 *buffer_ops)
{
	const char *const file = "/home/zhiyong.fan/work/alkaid/I6/develop_i6_ipc_Macaron-ALPHA023-0531/sdk/interface/src/rgn/../../../impl/rgn/mi_rgn_drv.c";
	const char *const name = "mi_rgn_DrvGetInstance";
	const char *condition;
	int line;
	u32 window_callbacks[21];
	u32 buffer_callbacks[4];
	int i;

	if (!window_ops || !buffer_ops) {
		if (!window_ops) {
			condition = "!pstWm";
			line = 0xfab;
		} else {
			condition = "!pstBm";
			line = 0xfac;
		}
		printk("[%s][%s][%d]Case %s BUG ON!!!\n", file, name, line, condition);
		BUG();
	}

	__memzero(buffer_callbacks, sizeof(buffer_callbacks));
	__memzero(window_callbacks, 0x10);

	window_callbacks[0] = (u32)_mi_rgn_drv_window_set_palette;
	window_callbacks[1] = (u32)_mi_rgn_drv_window_get_palette;
	window_callbacks[2] = (u32)_mi_rgn_drv_get_capability;
	window_callbacks[3] = (u32)_mi_rgn_drv_window_create;
	window_callbacks[4] = (u32)_mi_rgn_drv_window_destroy;
	window_callbacks[5] = (u32)_mi_rgn_drv_window_setattr;
	window_callbacks[6] = (u32)_mi_rgn_drv_window_getattr;
	window_callbacks[7] = (u32)_mi_rgn_drv_window_getchport;
	window_callbacks[8] = (u32)_mi_rgn_drv_window_blitosd_front_buffer;
	window_callbacks[9] = (u32)_mi_rgn_drv_window_check_front_buffer_busy;
	window_callbacks[10] = (u32)_mi_rgn_drv_window_display;
	window_callbacks[11] = (u32)_mi_rgn_drv_get_frontbufferinfo;
	window_callbacks[12] = (u32)_mi_rgn_drv_get_scalinginfo;
	window_callbacks[13] = (u32)_mi_rgn_drv_set_disp_on_off;
	window_callbacks[14] = (u32)_mi_rgn_drv_set_fb_list_cnt;
	window_callbacks[15] = (u32)_mi_rgn_drv_scale_rect;
	window_callbacks[16] = (u32)_mi_rgn_drv_window_update;
	window_callbacks[17] = (u32)_mi_rgn_drv_buf_done;
	window_callbacks[18] = (u32)_mi_rgn_drv_set_color_key;
	window_callbacks[19] = (u32)_mi_rgn_drv_update_front_buffer;
	window_callbacks[20] = (u32)_mi_rgn_drv_clear_front_buffer;

	buffer_callbacks[0] = (u32)_mi_rgn_drv_misys_buf_alloc;
	buffer_callbacks[1] = (u32)_mi_rgn_drv_misys_buf_del;
	buffer_callbacks[2] = (u32)_mi_rgn_drv_calpixstride;
	buffer_callbacks[3] = (u32)_mi_rgn_drv_buf_set_color_key_mask;

	memcpy(window_ops, window_callbacks, sizeof(window_callbacks));
	for (i = 0; i < 4; i += 2) {
		u32 first = buffer_callbacks[i];
		u32 second = buffer_callbacks[i + 1];

		buffer_ops[i] = first;
		buffer_ops[i + 1] = second;
	}

	return 0;
}

EXPORT_SYMBOL(mi_rgn_DrvGetInstance);

int _mi_rgn_drv_set_color_key(u32 color_key, u8 enabled)
{
	(*(u32 *)((char *)&mi_rgn_data + 0x17c)) = color_key;
	(*(u8 *)((char *)&mi_rgn_data + 0x180)) = enabled;
	memset(((u8 *)((char *)mi_rgn_bss + 0x3718)), 0, 0x23);
	return 0;
}

int _mi_rgn_drv_pre_queue_del_work(u32 *buffer, int index, struct list_head *head)
{
 const char *name = "_mi_rgn_drv_pre_queue_del_work";
 const char *file = "/home/zhiyong.fan/work/alkaid/I6/develop_i6_ipc_Macaron-ALPHA023-0531/sdk/interface/src/rgn/../../../impl/rgn/mi_rgn_drv.c";
 const char *condition;
 int line;
 u32 *work;
 if (!buffer) {
  if (MI_DEVICE_GetDebugLevel() || MI_DEVICE_IsDebugFuncMatch(name) || MI_DEVICE_IsDebugFileMatch(file))
   MI_SYS_LOG_IMPL_PrintLog("\033[1;31m<<<%s[%d] parameter pointer is null.[%s,%d]\n\033[0m", name, 0x709, name, 0x709);
  line = 0x709; condition = "TRUE";
  goto fail;
 }
 if (_mi_rgn_drv_check_canvasinfo_empty(buffer)) {
  line = 0x70a; condition = "_mi_rgn_drv_check_canvasinfo_empty(&pBuffer->stFront)";
  goto fail;
 }
 work = kmalloc(0x30, GFP_KERNEL);
 mi_rgn_MemAllocCnt(work, 0x30, 1);
 if (!work) {
  line = 0x70c; condition = "pstBufDelWork == NULL";
  goto fail;
 }
 memset(work, 0, 0x30);
 work[2] = index + 1;
 memcpy(work + 4, buffer, 0x20);
 memset(buffer, 0, 0x20);
 memset((u8 *)buffer + 0x28, 0, 8);
 *((u8 *)buffer + 0x31) = 0;
 if (MI_DEVICE_GetDebugLevel() > 4 || MI_DEVICE_IsDebugFuncMatch(name) || MI_DEVICE_IsDebugFileMatch(file))
  MI_SYS_LOG_IMPL_PrintLog("\033[1;32m[MI INFO]:%s[%d]: pa %llx va %lx\n\033[0m", name, 0x713, (unsigned long long)work[4] | ((unsigned long long)work[5] << 32), (unsigned long)work[6]);
 list_add_tail((struct list_head *)work, head);
 return 0;
fail:
 printk("[%s][%s][%d]Case %s BUG ON!!!\n", file, name, line, condition);
 BUG();
}

int _mi_rgn_drv_clear_front_buffer(u32 index, int *port)
{
	const char *const name = "_mi_rgn_drv_clear_front_buffer";
	const char *const file = "/home/zhiyong.fan/work/alkaid/I6/develop_i6_ipc_Macaron-ALPHA023-0531/sdk/interface/src/rgn/../../../impl/rgn/mi_rgn_drv.c";
	void *head = NULL;
	int ret;

	if (index >= 4) {
		if (MI_DEVICE_GetDebugLevel() || MI_DEVICE_IsDebugFuncMatch(name) ||
		    MI_DEVICE_IsDebugFileMatch(file))
			MI_SYS_LOG_IMPL_PrintLog("\033[1;31m[MI ERR ]: %s[%d]: Wrong idx\n\033[0m", name, 0xc46);
		return 0xa0032003;
	}
	if (!port) {
		if (MI_DEVICE_GetDebugLevel() || MI_DEVICE_IsDebugFuncMatch(name) ||
		    MI_DEVICE_IsDebugFileMatch(file))
			MI_SYS_LOG_IMPL_PrintLog("\033[1;31m<<<%s[%d] parameter pointer is null.[%s,%d]\n\033[0m", name, 0xc4a, name, 0xc4a);
		printk("[%s][%s][%d]Case %s BUG ON!!!\n", file, name, 0xc4a, "TRUE");
		BUG();
	}
	ret = _mi_rgn_drv_get_chport_list_head(port, &head);
	if (ret) {
		if (MI_DEVICE_GetDebugLevel() || MI_DEVICE_IsDebugFuncMatch(name) ||
		    MI_DEVICE_IsDebugFileMatch(file))
			MI_SYS_LOG_IMPL_PrintLog("\033[1;31m<<<%s[%d] Get ch port List fail.\n\033[0m", name, 0xc4e);
	} else {
		down((struct semaphore *)((u8 *)head + 0x150));
		memset((u8 *)head + index * 0x38 + 0x68, 0, 0x38);
		*((u8 *)head + index * 0x38 + 0x98) = 0;
		up((struct semaphore *)((u8 *)head + 0x150));
	}
	return ret;
}

int _mi_rgn_drv_update_front_buffer(u32 idx, int *port, u8 *attr, u32 *front)
{
	const char *const name = "_mi_rgn_drv_update_front_buffer";
	const char *const file = "/home/zhiyong.fan/work/alkaid/I6/develop_i6_ipc_Macaron-ALPHA023-0531/sdk/interface/src/rgn/../../../impl/rgn/mi_rgn_drv.c";
	unsigned int line, i;
	void *head = NULL;
	struct semaphore *sem;
	u8 *entry;
	int result;

	if (idx > 3) {
		if (MI_DEVICE_GetDebugLevel() || MI_DEVICE_IsDebugFuncMatch(name) || MI_DEVICE_IsDebugFileMatch(file))
			MI_SYS_LOG_IMPL_PrintLog("\033[1;31m[MI ERR ]: %s[%d]: Wrong idx\n\033[0m", name, 0xc26);
		return 0xa0032003;
	}
	if (!port || !attr || !front) {
		line = !port ? 0xc2a : !attr ? 0xc2b : 0xc2c;
		if (MI_DEVICE_GetDebugLevel() || MI_DEVICE_IsDebugFuncMatch(name) || MI_DEVICE_IsDebugFileMatch(file))
			MI_SYS_LOG_IMPL_PrintLog("\033[1;31m<<<%s[%d] parameter pointer is null.[%s,%d]\n\033[0m", name, line, name, line);
		printk("[%s][%s][%d]Case %s BUG ON!!!\n", file, name, line, "TRUE");
		BUG();
	}
	result = _mi_rgn_drv_get_chport_list_head(port, &head);
	if (result) {
		if (MI_DEVICE_GetDebugLevel() || MI_DEVICE_IsDebugFuncMatch(name) || MI_DEVICE_IsDebugFileMatch(file))
			MI_SYS_LOG_IMPL_PrintLog("\033[1;31m<<<%s[%d] Get ch port List fail.\n\033[0m", name, 0xc31);
		return result;
	}
	sem = (struct semaphore *)((u8 *)head + 0x150);
	down(sem);
	entry = (u8 *)head + idx * 0x38;
	entry[0x99] = attr[0];
	for (i = 0; i < 8; i++) *(u32 *)(entry + 0x68 + i * 4) = front[i];
	*(u32 *)(entry + 0x88) = *(u32 *)(attr + 0x10);
	*(u32 *)(entry + 0x8c) = *(u32 *)(attr + 0x14);
	*(u32 *)(entry + 0x90) = *(u32 *)(attr + 4);
	*(u32 *)(entry + 0x94) = *(u32 *)(attr + 8);
	entry[0x98] = 1;
	up(sem);
	return result;
}

int _mi_rgn_drv_set_disp_on_off(int *port, u32 index, u32 enabled)
{
	const char *const file = "/home/zhiyong.fan/work/alkaid/I6/develop_i6_ipc_Macaron-ALPHA023-0531/sdk/interface/src/rgn/../../../impl/rgn/mi_rgn_drv.c";
	const char *const name = "_mi_rgn_drv_set_disp_on_off";
	void *head = NULL;
	int ret;

	if (!port) {
		printk("[%s][%s][%d]Case %s BUG ON!!!\n", file, name, 0xd79, "!pstAttachedChnPort");
		BUG();
	}
	if (index >= 4) {
		if (MI_DEVICE_GetDebugLevel() || MI_DEVICE_IsDebugFuncMatch(name) || MI_DEVICE_IsDebugFileMatch(file))
			MI_SYS_LOG_IMPL_PrintLog("\033[1;31m[MI ERR ]: %s[%d]: Idx error!\n\033[0m", name, 0xd7c);
		return 0xa0032003;
	}
	ret = _mi_rgn_drv_get_chport_list_head(port, &head);
	if (ret) {
		if (MI_DEVICE_GetDebugLevel() || MI_DEVICE_IsDebugFuncMatch(name) || MI_DEVICE_IsDebugFileMatch(file))
			MI_SYS_LOG_IMPL_PrintLog("\033[1;31m<<<%s[%d] Get ch port List fail.\n\033[0m", name, 0xd83);
	} else {
		down((struct semaphore *)((u8 *)head + 0x150));
		*((u8 *)head + 0x25 + index) = enabled;
		up((struct semaphore *)((u8 *)head + 0x150));
	}
	return ret;
}

int _mi_rgn_drv_get_scalinginfo(int *port, u32 *canvas_win, u32 *screen_win)
{
	const char *const name = "_mi_rgn_drv_get_scalinginfo";
	const char *const file = "/home/zhiyong.fan/work/alkaid/I6/develop_i6_ipc_Macaron-ALPHA023-0531/sdk/interface/src/rgn/../../../impl/rgn/mi_rgn_drv.c";
	const char *condition;
	unsigned int line;
	void *head = NULL;
	struct semaphore *sem;

	if (!port || !canvas_win || !screen_win) {
		if (!port) {
			line = 0x34d;
			condition = "!pstChnPort";
		} else if (!canvas_win) {
			line = 0x34e;
			condition = "!pstCanvasWin";
		} else {
			line = 0x34f;
			condition = "!pstScreenWin";
		}
		printk("[%s][%s][%d]Case %s BUG ON!!!\n", file, name, line, condition);
		BUG();
	}
	memset(canvas_win, 0, 8);
	memset(screen_win, 0, 8);
	if (_mi_rgn_drv_get_chport_list_head(port, &head)) {
		if (MI_DEVICE_GetDebugLevel() || MI_DEVICE_IsDebugFuncMatch(name) ||
		    MI_DEVICE_IsDebugFileMatch(file))
			MI_SYS_LOG_IMPL_PrintLog("\033[1;31m<<<%s[%d] Get ch port List fail.\n\033[0m", name, 0x356);
		return 0xa0032003;
	}
	sem = (struct semaphore *)((u8 *)head + 0x150);
	down(sem);
	canvas_win[0] = *(u32 *)((u8 *)head + 0x14);
	canvas_win[1] = *(u32 *)((u8 *)head + 0x18);
	screen_win[0] = *(u32 *)((u8 *)head + 0x1c);
	screen_win[1] = *(u32 *)((u8 *)head + 0x20);
	up(sem);
	return 0;
}

int _mi_rgn_drv_get_frontbufferinfo(u32 idx, int *port, u32 *front, u32 *point,
				   u8 *show, u32 *alpha, u8 *mul_count, u8 *osd_count)
{
	const char *const name = "_mi_rgn_drv_get_frontbufferinfo";
	const char *const file = "/home/zhiyong.fan/work/alkaid/I6/develop_i6_ipc_Macaron-ALPHA023-0531/sdk/interface/src/rgn/../../../impl/rgn/mi_rgn_drv.c";
	const char *condition = NULL;
	unsigned int line = 0, i;
	void *head = NULL;
	u8 *entry;
	struct semaphore *sem;

	if (!port) { line = 0x32e; condition = "!pstChnPort"; }
	else if (!front) { line = 0x32f; condition = "!pstFrontBufInfo"; }
	else if (!point) { line = 0x330; condition = "!pstPoint"; }
	else if (!show) { line = 0x331; condition = "!bShow"; }
	else if (!alpha) { line = 0x332; condition = "!pstOsdAlphaAttr"; }
	else if (!mul_count) { line = 0x333; condition = "!pu8MulListCnt"; }
	else if (!osd_count) { line = 0x334; condition = "!pu8OsdCnt"; }
	else if (idx >= 5) { line = 0x335; condition = "idx > MI_RGN_MAX_GOP_GWIN_NUM"; }
	if (condition) {
		printk("[%s][%s][%d]Case %s BUG ON!!!\n", file, name, line, condition);
		BUG();
	}
	if (_mi_rgn_drv_get_chport_list_head(port, &head)) {
		if (MI_DEVICE_GetDebugLevel() || MI_DEVICE_IsDebugFuncMatch(name) || MI_DEVICE_IsDebugFileMatch(file))
			MI_SYS_LOG_IMPL_PrintLog("\033[1;31m<<<%s[%d] Get ch port List fail.\n\033[0m", name, 0x33a);
		return 0xa0032003;
	}
	sem = (struct semaphore *)((u8 *)head + 0x150);
	down(sem);
	entry = (u8 *)head + idx * 0x38;
	for (i = 0; i < 8; i++) front[i] = *(u32 *)(entry + 0x68 + i * 4);
	point[0] = *(u32 *)(entry + 0x90);
	point[1] = *(u32 *)(entry + 0x94);
	alpha[0] = *(u32 *)(entry + 0x88);
	alpha[1] = *(u32 *)(entry + 0x8c);
	*show = entry[0x99];
	*mul_count = *((u8 *)head + idx + 0x148);
	*osd_count = *((u8 *)head + idx + 0x14c);
	up(sem);
	return 0;
}

int _mi_rgn_drv_window_blitosd_front_buffer(void *window)
{
 const char *const name = "_mi_rgn_drv_window_blitosd_front_buffer";
 const char *const file = "/home/zhiyong.fan/work/alkaid/I6/develop_i6_ipc_Macaron-ALPHA023-0531/sdk/interface/src/rgn/../../../impl/rgn/mi_rgn_drv.c";
 void *head = NULL;
 int ret;
 if (!window) {
  if (MI_DEVICE_GetDebugLevel() || MI_DEVICE_IsDebugFuncMatch(name) || MI_DEVICE_IsDebugFileMatch(file))
   MI_SYS_LOG_IMPL_PrintLog("\033[1;31m<<<%s[%d] parameter pointer is null.[%s,%d]\n\033[0m", name, 0xbec, name, 0xbec);
  printk("[%s][%s][%d]Case %s BUG ON!!!\n", file, name, 0xbec, "TRUE");
  BUG();
 }
 ret = _mi_rgn_drv_get_chport_list_head((int *)((u8 *)window + 0xc), &head);
 if (ret) {
  if (MI_DEVICE_GetDebugLevel() || MI_DEVICE_IsDebugFuncMatch(name) || MI_DEVICE_IsDebugFileMatch(file))
   MI_SYS_LOG_IMPL_PrintLog("\033[1;31m<<<%s[%d] Get ch port List fail.\n\033[0m", name, 0xbf0);
 } else {
  down((struct semaphore *)((u8 *)head + 0x150));
  if (*(int *)((u8 *)head + 0x30) == 1) {
   *((u8 *)head + 0x34) = 1;
   *((u8 *)window + 0x78) = 1;
   *(u32 *)((u8 *)head + 0x30) = 0;
  } else if (MI_DEVICE_GetDebugLevel() || MI_DEVICE_IsDebugFuncMatch(name) || MI_DEVICE_IsDebugFileMatch(file))
   MI_SYS_LOG_IMPL_PrintLog("\033[1;31m[MI ERR ]: %s[%d]: Front buf state error!!! error state is %d\n\033[0m", name, 0xbf7, *(int *)((u8 *)head + 0x30));
  if (MI_DEVICE_GetDebugLevel() > 4 || MI_DEVICE_IsDebugFuncMatch(name) || MI_DEVICE_IsDebugFileMatch(file))
   MI_SYS_LOG_IMPL_PrintLog("\033[1;32m[MI INFO]:%s[%d]: Buf update!\n\033[0m", name, 0xbff);
  up((struct semaphore *)((u8 *)head + 0x150));
 }
 return ret;
}

int _mi_rgn_drv_calpixstride(u32 format, u32 *width)
{
	static const u8 g_rodata_07d3[] = { 0, 1, 2, 3, 4, 5, 6 };
	const char *const name = "_mi_rgn_drv_calpixstride";
	const char *const file = "/home/zhiyong.fan/work/alkaid/I6/develop_i6_ipc_Macaron-ALPHA023-0531/sdk/interface/src/rgn/../../../impl/rgn/mi_rgn_drv.c";
	const char *condition;
	int line;
	u32 mhal_format, alignment, bytes;

	if (!width) {
		line = 0x2b6;
		if (MI_DEVICE_GetDebugLevel() ||
		    MI_DEVICE_IsDebugFuncMatch(name) ||
		    MI_DEVICE_IsDebugFileMatch(file))
			MI_SYS_LOG_IMPL_PrintLog("\033[1;31m<<<%s[%d] parameter pointer is null.[%s,%d]\n\033[0m",
						 name, line, name, line);
		condition = "TRUE";
		goto fail;
	}

	mhal_format = format < ARRAY_SIZE(g_rodata_07d3) ?
		g_rodata_07d3[format] : 8;
	if (mhal_format == 8) {
		line = 0x2b9;
		condition = "eMhalPixFmt == E_MHAL_RGN_PIXEL_FORMAT_MAX";
		goto fail;
	}

	alignment = MHAL_RGN_GetChipCapability(5, mhal_format);
	bytes = *width;
	switch (format) {
	case 2:
		bytes >>= 2;
		break;
	case 3:
		bytes >>= 1;
		break;
	case 4:
		break;
	case 6:
		bytes *= 4;
		break;
	default:
		bytes *= 2;
		break;
	}
	return ((bytes + alignment - 1) / alignment) * alignment;

fail:
	printk("[%s][%s][%d]Case %s BUG ON!!!\n", file, name, line, condition);
	BUG();
}

int _mi_rgn_drv_caculate_frontbuffer_size(struct list_head *head)
{
	static const u8 g_rodata_0826[] = { 0, 1, 2, 3, 4, 5, 6 };
	const char *const name = "_mi_rgn_drv_caculate_frontbuffer_size";
	const char *const file = "/home/zhiyong.fan/work/alkaid/I6/develop_i6_ipc_Macaron-ALPHA023-0531/sdk/interface/src/rgn/../../../impl/rgn/mi_rgn_drv.c";
	u8 *front = (u8 *)head;
	struct list_head *entry;
	const char *condition;
	int line;
	u32 origin[2];
	u32 max_right = 0, max_bottom = 0, format = 0;
	u32 field_40 = 0, field_44 = 0;
	u32 mhal_format, aligned_x, width, alignment;
	u8 flags = 0;
	bool first = true;

	if (!head) {
		if (MI_DEVICE_GetDebugLevel() ||
		    MI_DEVICE_IsDebugFuncMatch(name) ||
		    MI_DEVICE_IsDebugFileMatch(file))
			MI_SYS_LOG_IMPL_PrintLog("\033[1;31m<<<%s[%d] parameter pointer is null.[%s,%d]\n\033[0m",
						 name, 0x845, name, 0x845);
		line = 0x845;
		condition = "1";
		goto fail;
	}

	if (list_empty(head)) {
		if (MI_DEVICE_GetDebugLevel() > 4 ||
		    MI_DEVICE_IsDebugFuncMatch(name) ||
		    MI_DEVICE_IsDebugFileMatch(file))
			MI_SYS_LOG_IMPL_PrintLog("\033[1;32m[MI INFO]:%s[%d]: Empty front buffer!\n\033[0m",
						 name, 0x849);
		return 0;
	}

	memset(origin, 0, sizeof(origin));
	list_for_each(entry, head) {
		u8 *region = (u8 *)entry;
		u32 region_format = *(u32 *)(region + 0x28);
		u32 x, y, right, bottom;

		if (!first && format != region_format) {
			if (MI_DEVICE_GetDebugLevel() ||
			    MI_DEVICE_IsDebugFuncMatch(name) ||
			    MI_DEVICE_IsDebugFileMatch(file))
				MI_SYS_LOG_IMPL_PrintLog("\033[1;31m[MI ERR ]: %s[%d]: Only support one format!\n\033[0m",
							 name, 0x85e);
			return (s32)0xa0032008;
		}
		x = *(u32 *)(region + 0x34);
		y = *(u32 *)(region + 0x38);
		right = x + *(u32 *)(region + 0x1c);
		bottom = y + *(u32 *)(region + 0x20);
		if (first) {
			format = region_format;
			origin[0] = x;
			origin[1] = y;
			max_right = right;
			max_bottom = bottom;
			field_40 = *(u32 *)(region + 0x40);
			field_44 = *(u32 *)(region + 0x44);
			first = false;
		} else {
			origin[0] = min(origin[0], x);
			origin[1] = min(origin[1], y);
			max_right = max(max_right, right);
			max_bottom = max(max_bottom, bottom);
		}
		flags |= region[0x30];
	}

	max_right = min(max_right, 0x1000U);
	max_bottom = min(max_bottom, 0x1000U);
	mhal_format = format < ARRAY_SIZE(g_rodata_0826) ?
		g_rodata_0826[format] : 8;
	if (mhal_format == 8) {
		line = 0x86b;
		condition = "E_MHAL_RGN_PIXEL_FORMAT_MAX == eMhalFormat";
		goto fail;
	}

	alignment = MHAL_RGN_GetChipCapability(4, mhal_format);
	aligned_x = origin[0] / alignment;
	aligned_x *= MHAL_RGN_GetChipCapability(4, mhal_format);
	*(u32 *)(front + 0x34) = origin[1];
	*(u32 *)(front + 0x30) = aligned_x;

	alignment = MHAL_RGN_GetChipCapability(3, mhal_format);
	/* The stock width calculation subtracts the aligned X position twice. */
	width = alignment + origin[0] - 1 + max_right - 2 * aligned_x;
	width /= MHAL_RGN_GetChipCapability(3, mhal_format);
	width *= MHAL_RGN_GetChipCapability(3, mhal_format);
	*(u32 *)(front + 0x20) = format;
	*(u32 *)(front + 0x18) = max_bottom - origin[1];
	*(u32 *)(front + 0x14) = width;
	*(u32 *)(front + 0x28) = field_40;
	*(u32 *)(front + 0x2c) = field_44;
	front[0x39] = flags;

	if (MI_DEVICE_GetDebugLevel() > 4 ||
	    MI_DEVICE_IsDebugFuncMatch(name) ||
	    MI_DEVICE_IsDebugFileMatch(file))
		MI_SYS_LOG_IMPL_PrintLog("\033[1;32m[MI INFO]:%s[%d]: Calculate frontbuffer max width %d height %d start pos x: %d y: %d\n\033[0m",
					 name, 0x875, *(u32 *)(front + 0x14),
					 *(u32 *)(front + 0x18),
					 *(u32 *)(front + 0x30),
					 *(u32 *)(front + 0x34));
	return 0;

fail:
	printk("[%s][%s][%d]Case %s BUG ON!!!\n", file, name, line, condition);
	BUG();
}

int _mi_rgn_cal_frontbuffer(void *arg1, u8 *window, u8 **buffers)
{
	const char *const name = "_mi_rgn_cal_frontbuffer";
	const char *const file = "/home/zhiyong.fan/work/alkaid/I6/develop_i6_ipc_Macaron-ALPHA023-0531/sdk/interface/src/rgn/../../../impl/rgn/mi_rgn_drv.c";
	const char *condition;
	struct list_head *head = NULL, *entry;
	u32 nearest_distance = U32_MAX;
	unsigned int selected = 0, index;
	bool new_buffer = false;
	int line, ret;

	if (MI_DEVICE_GetDebugLevel() > 3 ||
	    MI_DEVICE_IsDebugFuncMatch(name) ||
	    MI_DEVICE_IsDebugFileMatch(file))
		MI_SYS_LOG_IMPL_PrintLog("\033[1;36m>>>%s[%d] \n\033[0m", name, 0x89c);

	if (!arg1 || !window || !buffers) {
		line = !arg1 ? 0x89e : (!window ? 0x89f : 0x8a0);
		if (MI_DEVICE_GetDebugLevel() ||
		    MI_DEVICE_IsDebugFuncMatch(name) ||
		    MI_DEVICE_IsDebugFileMatch(file))
			MI_SYS_LOG_IMPL_PrintLog("\033[1;31m<<<%s[%d] parameter pointer is null.[%s,%d]\n\033[0m",
						 name, line, name, line);
		condition = "1";
		goto fail;
	}

	if (MI_DEVICE_GetDebugLevel() > 4 ||
	    MI_DEVICE_IsDebugFuncMatch(name) ||
	    MI_DEVICE_IsDebugFileMatch(file))
		MI_SYS_LOG_IMPL_PrintLog("\033[1;32m[MI INFO]:%s[%d]: Start to cal osd x %d y %d w %d h %d\n\033[0m",
					 name, 0x8a2, *(u32 *)(window + 0x20),
					 *(u32 *)(window + 0x24),
					 *(u32 *)(window + 0x4c),
					 *(u32 *)(window + 0x50));

	for (index = 0; index < 4; index++) {
		struct list_head *candidate;
		u32 x, y, distance = U32_MAX;
		u8 *buffer = buffers[index];

		if (!buffer) {
			buffers[index] = kmalloc(0x50, GFP_KERNEL);
			mi_rgn_MemAllocCnt(buffers[index], 0x50, 1);
			if (!buffers[index]) {
				line = 0x8a9;
				condition = "!pstTmpFbMultiData[i]";
				goto fail;
			}
			memset(buffers[index], 0, 0x50);
			INIT_LIST_HEAD((struct list_head *)(buffers[index] + 8));
			candidate = (struct list_head *)((unsigned long)buffers[index] + 8);
			selected = index;
			if (candidate) {
				head = candidate;
				new_buffer = true;
			}
			break;
		}

		candidate = (struct list_head *)(buffer + 8);
		x = *(u32 *)(window + 0x20) + (*(u32 *)(window + 0x4c) >> 1);
		y = *(u32 *)(window + 0x24) + (*(u32 *)(window + 0x50) >> 1);
		list_for_each(entry, candidate) {
			u8 *region = (u8 *)entry;
			u32 region_x = *(u32 *)(region + 0x34) +
				       (*(u32 *)(region + 0x1c) >> 1);
			u32 region_y = *(u32 *)(region + 0x38) +
				       (*(u32 *)(region + 0x20) >> 1);
			u32 dx = x > region_x ? x - region_x : region_x - x;
			u32 dy = y > region_y ? y - region_y : region_y - y;

			distance = min(distance, dx * dx + dy * dy);
		}
		if (distance < nearest_distance) {
			nearest_distance = distance;
			selected = index;
			head = candidate;
		}
	}

	if (head) {
		u8 *region = kmalloc(0x58, GFP_KERNEL);
		u8 *buffer = (u8 *)head - 8;

		mi_rgn_MemAllocCnt(region, 0x58, 1);
		if (!region) {
			line = new_buffer ? 0x8c2 : 0x8d2;
			condition = "!pChnPortListDataDesc";
			goto fail;
		}
		memset(region, 0, 0x58);
		memcpy(region + 0x10, window + 0x58, 0x20);
		memcpy(region + 0x30, window + 0x1c, 0x28);
		region[0x8] = window[0x8];
		buffer[0x4a] |= window[0x79];
		buffer[0x49] |= window[0x78];
		window[0x79] = 0;
		window[0x78] = 0;
		buffer[0x48]++;
		list_add_tail((struct list_head *)region, head);

		if (MI_DEVICE_GetDebugLevel() > 4 ||
		    MI_DEVICE_IsDebugFuncMatch(name) ||
		    MI_DEVICE_IsDebugFileMatch(file)) {
			if (new_buffer)
				MI_SYS_LOG_IMPL_PrintLog("\033[1;32m[MI INFO]:%s[%d]: Reason Use empty buffer! Idx %d\n\033[0m",
							 name, 0x8cd, selected);
			else
				MI_SYS_LOG_IMPL_PrintLog("\033[1;32m[MI INFO]:%s[%d]: Reason: Near region ! Idx %d\n\033[0m",
							 name, 0x8dd, selected);
		}
	}

	ret = _mi_rgn_drv_caculate_frontbuffer_size((struct list_head *)(buffers[selected] + 8));
	if (ret)
		return ret;

scan_again:
	for (index = 0; index < 4; index++) {
		struct list_head *src_head, *dst_head, *next;
		u8 *other = buffers[index];
		u8 *active, *source, *dest;
		u32 x, y, other_x, other_y;
		bool overlap_x, overlap_y;
		u8 x_overlap_capability;
		unsigned int from;

		if (index == selected || !other ||
		    list_empty((struct list_head *)(other + 8)))
			continue;
		active = buffers[selected];
		x = *(u32 *)(active + 0x38);
		y = *(u32 *)(active + 0x3c);
		other_x = *(u32 *)(other + 0x38);
		other_y = *(u32 *)(other + 0x3c);
		overlap_x = other_x <= x + *(u32 *)(active + 0x1c) - 1 &&
			    x <= other_x + *(u32 *)(other + 0x1c) - 1;
		overlap_y = other_y <= y + *(u32 *)(active + 0x20) - 1 &&
			    y <= other_y + *(u32 *)(other + 0x20) - 1;
		x_overlap_capability = MHAL_RGN_GetChipCapability(2, 0);
		if (!overlap_x || (x_overlap_capability && !overlap_y))
			continue;

		if (MI_DEVICE_GetDebugLevel() > 4 ||
		    MI_DEVICE_IsDebugFuncMatch(name) ||
		    MI_DEVICE_IsDebugFileMatch(file))
			MI_SYS_LOG_IMPL_PrintLog("\033[1;32m[MI INFO]:%s[%d]: Overlap!\n\033[0m",
						 name, 0x90d);

		from = max(index, selected);
		selected = min(index, selected);
		source = buffers[from];
		dest = buffers[selected];
		src_head = (struct list_head *)(source + 8);
		dst_head = (struct list_head *)(dest + 8);
		list_for_each_safe(entry, next, src_head) {
			list_del(entry);
			source[0x48]--;
			list_add_tail(entry, dst_head);
			dest[0x48]++;
		}
		dest[0x4a] |= source[0x4a];
		dest[0x49] |= source[0x49];
		memset(source + 0x10, 0, 0x38);
		mi_rgn_MemFreeCnt((int)(unsigned long)source, 1);
		kfree(source);
		buffers[from] = NULL;
		ret = _mi_rgn_drv_caculate_frontbuffer_size(dst_head);
		if (ret)
			return ret;
		goto scan_again;
	}

	if (MI_DEVICE_GetDebugLevel() > 4 ||
	    MI_DEVICE_IsDebugFuncMatch(name) ||
	    MI_DEVICE_IsDebugFileMatch(file))
		MI_SYS_LOG_IMPL_PrintLog("\033[1;32m[MI INFO]:%s[%d]: Cal end!\n\033[0m",
					 name, 0x940);
	return 0;

fail:
	printk("[%s][%s][%d]Case %s BUG ON!!!\n", file, name, line, condition);
	BUG();
}

int _mi_rgn_drv_get_capability(u8 *capability)
{
	const char *const file = "/home/zhiyong.fan/work/alkaid/I6/develop_i6_ipc_Macaron-ALPHA023-0531/sdk/interface/src/rgn/../../../impl/rgn/mi_rgn_drv.c";
	u32 format;
	u8 x_overlap, front_buffers, color_key_enabled;

	if (!capability) {
		printk("[%s][%s][%d]Case %s BUG ON!!!\n", file,
		       "_mi_rgn_drv_get_capability", 0x2de, "!pstCap");
		BUG();
	}

	for (format = 0; format < 7; format++)
		capability[format] = MHAL_RGN_GetChipCapability(0, format);
	capability[7] = MHAL_RGN_GetChipCapability(1, 0);
	x_overlap = MHAL_RGN_GetChipCapability(2, 0);

	/* Cover and OSD dimensions are stored as 16-bit values. */
	*(u16 *)(capability + 0x10) = 1;
	*(u16 *)(capability + 0x12) = 1;
	*(u16 *)(capability + 0x14) = 0x2000;
	*(u16 *)(capability + 0x16) = 0x2000;
	*(u16 *)(capability + 0x18) = 1;
	*(u16 *)(capability + 0x1a) = 1;
	*(u16 *)(capability + 0x1c) = 0x1000;
	*(u16 *)(capability + 0x1e) = 0x1000;

	capability[8] = x_overlap;
	capability[9] = 2;
	capability[0xa] = 4;
	capability[0xb] = 6;
	capability[0xc] = 1;
	capability[0xd] = 4;
	capability[0xe] = 8;
	front_buffers = MHAL_RGN_GetChipCapability(6, 0);
	color_key_enabled = (*(u8 *)((char *)&mi_rgn_data + 0x180));
	capability[0xf] = front_buffers;
	*(u32 *)(capability + 0x20) = color_key_enabled ?
		(*(u32 *)((char *)&mi_rgn_data + 0x17c)) | (*(u32 *)((char *)mi_rgn_bss + 0x2280)) : 0;
	return 0;
}

u32 _mi_rgn_drv_init_buf(u32 *buffer)
{
	const char *const name = "_mi_rgn_drv_init_buf";
	const char *const file = "/home/zhiyong.fan/work/alkaid/I6/develop_i6_ipc_Macaron-ALPHA023-0531/sdk/interface/src/rgn/../../../impl/rgn/mi_rgn_drv.c";
	u32 format, value = 0;
	u64 pa;

	if (!buffer) {
		if (MI_DEVICE_GetDebugLevel() || MI_DEVICE_IsDebugFuncMatch(name) || MI_DEVICE_IsDebugFileMatch(file))
			MI_SYS_LOG_IMPL_PrintLog("\033[1;31m<<<%s[%d] parameter pointer is null.[%s,%d]\n\033[0m", name, 0x623, name, 0x623);
		printk("[%s][%s][%d]Case %s BUG ON!!!\n", file, name, 0x623, "TRUE");
		BUG();
	}
	format = buffer[6];
	if (format > 6) {
		printk("[%s][%s][%d]Case %s BUG ON!!!\n", file, name, 0x63b, "1");
		BUG();
	}
	if (((1U << format) & 0x63) && (*(u8 *)((char *)&mi_rgn_data + 0x180)))
		value = (*(u32 *)((char *)&mi_rgn_data + 0x17c)) | (*(u32 *)((char *)mi_rgn_bss + 0x2280));
	pa = (u64)buffer[0] | ((u64)buffer[1] << 32);
	mi_sys_MemsetPa(pa, value, buffer[5] * buffer[4]);
	return 0;
}

int _mi_rgn_drv_misys_buf_alloc(u32 *canvas, char *heap_name, char *name, u8 flag)
{
	const char *const func = "_mi_rgn_drv_misys_buf_alloc";
	const char *const file = "/home/zhiyong.fan/work/alkaid/I6/develop_i6_ipc_Macaron-ALPHA023-0531/sdk/interface/src/rgn/../../../impl/rgn/mi_rgn_drv.c";
	u64 *phys = (u64 *)canvas;
	u32 stride, size;
	int ret;

	if (!canvas || !name) {
		int line = canvas ? 0x64f : 0x64e;

		if (MI_DEVICE_GetDebugLevel() ||
		    MI_DEVICE_IsDebugFuncMatch(func) ||
		    MI_DEVICE_IsDebugFileMatch(file))
			MI_SYS_LOG_IMPL_PrintLog("\033[1;31m<<<%s[%d] parameter pointer is null.[%s,%d]\n\033[0m",
						 func, line, func, line);
		printk("[%s][%s][%d]Case %s BUG ON!!!\n", file, func, line, "TRUE");
		BUG();
	}

	stride = _mi_rgn_drv_calpixstride(canvas[6], &canvas[3]);
	canvas[5] = stride;
	size = stride * canvas[4];
	if (!size) {
		printk("[%s][%s][%d]Case %s BUG ON!!!\n",
		       file, func, 0x653, "u32Size == 0");
		BUG();
	}

	canvas[2] = 0;
	canvas[0] = 0;
	canvas[1] = 0;
	if (mi_sys_PrivateDevChnHeapAlloc(3, 0, 0, name, size, phys, flag)) {
		if (MI_DEVICE_GetDebugLevel() > 1 ||
		    MI_DEVICE_IsDebugFuncMatch(func) ||
		    MI_DEVICE_IsDebugFileMatch(file))
			MI_SYS_LOG_IMPL_PrintLog("\033[1;33m[MI WRN ]: %s[%d]: RGN Buf pool is too small, please check!!! Alloc from mma!\n\033[0m",
						 func, 0x65a);
		if (mi_sys_MMA_Alloc(heap_name, name, size, phys))
			return 0xa003200c;
	}

	ret = _mi_rgn_drv_init_buf(canvas);
	if (!ret) {
		mi_rgn_MemAllocCnt((void *)canvas[0], size, 0);
		return 0;
	}

	if (MI_DEVICE_GetDebugLevel() ||
	    MI_DEVICE_IsDebugFuncMatch(func) ||
	    MI_DEVICE_IsDebugFileMatch(file))
		MI_SYS_LOG_IMPL_PrintLog("\033[1;31m<<<%s[%d] Alloc buf error!\n\033[0m",
					 func, 0x66b);

	/* Stock uses MMA free here after either allocation path. */
	mi_sys_MMA_Free(canvas[0], canvas[1]);
	canvas[2] = 0;
	canvas[0] = 0;
	canvas[1] = 0;
	return ret;
}

u32 _mi_rgn_drv_buf_fill(u32 *surface, u32 *size, u32 *pos, u32 color)
{
 const char *name = "_mi_rgn_drv_buf_fill";
 const char *file = "/home/zhiyong.fan/work/alkaid/I6/develop_i6_ipc_Macaron-ALPHA023-0531/sdk/interface/src/rgn/../../../impl/rgn/mi_rgn_drv.c";
 const char *failure = NULL; unsigned int line = 0; u32 buf[24], fmt; u16 rect[4];
 if (!surface) { failure = "!pstSurface"; line = 0x5ac; }
 else if (!size) { failure = "!pstRectSize"; line = 0x5ad; }
 else if (!pos) { failure = "!pstRectPos"; line = 0x5ae; }
 else if (!(surface[0] | surface[1])) { failure = "!pstSurface->phyAddr"; line = 0x5af; }
 else if (_mi_rgn_drv_check_canvasinfo_empty(surface)) { failure = "_mi_rgn_drv_check_canvasinfo_empty(pstSurface)"; line = 0x5b0; }
 if (failure) { printk("[%s][%s][%d]Case %s BUG ON!!!\n", file, name, line, failure); BUG(); }
 if ((surface[3] < size[0] + pos[0] || surface[4] < size[1] + pos[1]) &&
     (MI_DEVICE_GetDebugLevel() > 4 || MI_DEVICE_IsDebugFuncMatch(name) || MI_DEVICE_IsDebugFileMatch(file)))
  MI_SYS_LOG_IMPL_PrintLog("\033[1;32m[MI INFO]:%s[%d]: Buf fill size over range!!!Surface w: %d h: %d fill pos x: %d y: %d size w: %d h: %d\n\033[0m", name, 0x5b7, surface[3], surface[4], pos[0], pos[1], size[0], size[1]);
 memset(buf, 0, sizeof(buf)); memset(rect, 0, sizeof(rect));
 switch (surface[6]) {
 case 0: fmt = 5; break; case 1: fmt = 6; break; case 2: fmt = 7; break;
 case 3: fmt = 8; break; case 4: fmt = 9; break; case 5: fmt = 4; break;
 case 6: fmt = 1; break; default: fmt = 0x4c; break;
 }
 buf[1] = fmt; buf[10] = surface[0]; buf[11] = surface[1];
 *(u16 *)((u8 *)buf + 0x18) = surface[3]; *(u16 *)((u8 *)buf + 0x1a) = surface[4]; buf[16] = surface[5];
 rect[0] = pos[0]; rect[1] = pos[1]; rect[2] = size[0]; rect[3] = size[1];
 switch (surface[6]) {
 case 0: color = ((color & 0xff) >> 3) | ((color & 0xf800) >> 6) | ((color & 0xf80000) >> 9) | ((color & 0x80000000) >> 16); color |= color << 16; break;
 case 1: color = ((color & 0xff) >> 4) | ((color & 0xf000) >> 8) | ((color & 0xf00000) >> 12) | ((color & 0xf0000000) >> 16); color |= color << 16; break;
 case 5: color = ((color & 0xff) >> 3) | ((color & 0xfc00) >> 5) | ((color & 0xf80000) >> 8); color |= color << 16; break;
 case 2: case 3: case 4: case 6: break;
 default: printk("[%s][%s][%d]Case %s BUG ON!!!\n", file, name, 0x5e6, "TRUE"); BUG();
 }
 if (MI_DEVICE_GetDebugLevel() > 4 || MI_DEVICE_IsDebugFuncMatch(name) || MI_DEVICE_IsDebugFileMatch(file))
  MI_SYS_LOG_IMPL_PrintLog("\033[1;32m[MI INFO]:%s[%d]: DMA Src w: %d h: %d format : %d phy %llx fill pos x: %d y: %d size w: %d h: %d color %x\n\033[0m", name, 0x5ec, (u16)surface[3], (u16)surface[4], fmt, ((u64)surface[1] << 32) | surface[0], rect[0], rect[1], rect[2], rect[3], color);
 mi_sys_BufFillPa(buf, color, rect);
 return 0;
}

int _mi_rgn_drv_blit_buffer(u32 *to, u32 *from, u32 *pos)
{
 const char *const name = "_mi_rgn_drv_blit_buffer";
 const char *const file = "/home/zhiyong.fan/work/alkaid/I6/develop_i6_ipc_Macaron-ALPHA023-0531/sdk/interface/src/rgn/../../../impl/rgn/mi_rgn_drv.c";
 u32 dst[24], src[24];
 u16 dr[4], sr[4];
 unsigned int line;
 const char *condition;
 if (!from || !to || !pos) {
  line = !from ? 0x5f8 : !to ? 0x5f9 : 0x5fa;
  if (MI_DEVICE_GetDebugLevel() || MI_DEVICE_IsDebugFuncMatch(name) || MI_DEVICE_IsDebugFileMatch(file))
   MI_SYS_LOG_IMPL_PrintLog("\033[1;31m<<<%s[%d] parameter pointer is null.[%s,%d]\n\033[0m", name, line, name, line);
  condition = "TRUE";
  goto fail;
 }
 if (_mi_rgn_drv_check_canvasinfo_empty(to)) { line = 0x5fb; condition = "_mi_rgn_drv_check_canvasinfo_empty(pstCanvasInfoTo)"; goto fail; }
 if (_mi_rgn_drv_check_canvasinfo_empty(from)) { line = 0x5fc; condition = "_mi_rgn_drv_check_canvasinfo_empty(pstCanvasInfoFrom)"; goto fail; }
 if (MI_DEVICE_GetDebugLevel() > 4 || MI_DEVICE_IsDebugFuncMatch(name) || MI_DEVICE_IsDebugFileMatch(file))
  MI_SYS_LOG_IMPL_PrintLog("\033[1;32m[MI INFO]:%s[%d]: Blit from size w %d h %d, stride : %d to size w %d h %d, start pos x: %d y: %d stride : %d (va %lx,pa %llx) to (va %lx,pa %llx)\n\033[0m", name, 0x600, from[3], from[4], from[5], to[3], to[4], pos[0], pos[1], to[5], from[2], (u64)from[0] | ((u64)from[1] << 32), to[2], (u64)to[0] | ((u64)to[1] << 32));
 memset(dst, 0, sizeof(dst)); memset(dr, 0, sizeof(dr)); memset(src, 0, sizeof(src)); memset(sr, 0, sizeof(sr));
 dst[1] = to[6] < 5 ? to[6] + 5 : to[6] == 5 ? 4 : to[6] == 6 ? 1 : 0x4c;
 src[1] = from[6] < 5 ? from[6] + 5 : from[6] == 5 ? 4 : from[6] == 6 ? 1 : 0x4c;
 ((u16 *)dst)[12] = to[3]; ((u16 *)dst)[13] = to[4]; dst[16] = to[5]; dst[10] = to[0]; dst[11] = to[1];
 ((u16 *)src)[12] = from[3]; ((u16 *)src)[13] = from[4]; src[16] = from[5]; src[10] = from[0]; src[11] = from[1];
 dr[0] = pos[0]; dr[1] = pos[1]; dr[2] = from[3]; dr[3] = from[4]; sr[2] = from[3]; sr[3] = from[4];
 mi_sys_BufBlitPa(dst, dr, src, sr);
 return 0;
fail:
 printk("[%s][%s][%d]Case %s BUG ON!!!\n", file, name, line, condition);
 BUG();
}

void _mi_rgn_drv_dequeue_draw_work(struct work_struct *work)
{
	const char *const name = "_mi_rgn_drv_dequeue_draw_work";
	const char *const dup_name = "_mi_rgn_drv_dup_frontbuffer_info";
	const char *const file = "/home/zhiyong.fan/work/alkaid/I6/develop_i6_ipc_Macaron-ALPHA023-0531/sdk/interface/src/rgn/../../../impl/rgn/mi_rgn_drv.c";
	const char *const bug_fmt = "[%s][%s][%d]Case %s BUG ON!!!\n";
	u8 **head_ptr;
	u8 *head, *slot, *buffer, *port_desc, *other_desc;
	struct list_head *draw_ops, *entry, *next, *bucket, *pos;
	u32 sort_entries[4][4];
	LIST_HEAD(sorted);
	bool multiple = false;
	unsigned int line, i;
	const char *format;

	if (!work) {
		if (MI_DEVICE_GetDebugLevel() ||
		    MI_DEVICE_IsDebugFuncMatch(name) ||
		    MI_DEVICE_IsDebugFileMatch(file))
			MI_SYS_LOG_IMPL_PrintLog("\033[1;31m<<<%s[%d] parameter pointer is null.[%s,%d]\n\033[0m",
						name, 0x742, name, 0x742);
		printk(bug_fmt, file, name, 0x742, "TRUE");
		BUG();
	}

	draw_ops = (struct list_head *)((u8 *)work + 0x10);
	list_for_each_safe(entry, next, draw_ops) {
		u32 *op = (u32 *)entry;

		switch (op[2]) {
		case 0:
			_mi_rgn_drv_init_buf(op + 4);
			format = "\033[1;32m[MI INFO]:%s[%d]: Init\n\033[0m";
			line = 0x74d;
			break;
		case 1:
			_mi_rgn_drv_buf_fill(op + 4, op + 0xc, op + 0xe, op[0x10]);
			format = "\033[1;32m[MI INFO]:%s[%d]: Fill\n\033[0m";
			line = 0x753;
			break;
		case 2:
			_mi_rgn_drv_blit_buffer(op + 4, op + 0xc, op + 0x14);
			format = "\033[1;32m[MI INFO]:%s[%d]: Blit\n\033[0m";
			line = 0x759;
			break;
		default:
			printk(bug_fmt, file, name, 0x75d, "1");
			BUG();
		}
		if (MI_DEVICE_GetDebugLevel() > 4 ||
		    MI_DEVICE_IsDebugFuncMatch(name) ||
		    MI_DEVICE_IsDebugFileMatch(file))
			MI_SYS_LOG_IMPL_PrintLog(format, name, line);

		list_del(entry);
		mi_rgn_MemFreeCnt((int)entry, 1);
		kfree(entry);
	}

	head_ptr = (u8 **)((u8 *)work + 0x18);
	down((struct semaphore *)(*head_ptr + 0x150));
	*(u32 *)(*head_ptr + 0x30) = 0;
	head = *head_ptr;
	if (!head[0x35])
		goto unlock;

	for (i = 0; i < 4; i++) {
		bucket = (struct list_head *)(head + 0x38 + i * 0xc);
		if (list_empty(bucket))
			continue;
		buffer = (u8 *)bucket->next;
		if (!buffer) {
			printk(bug_fmt, file, dup_name, 0x6a4, "!pstFbMultiData");
			BUG();
		}
		if (buffer[0x48] > 1) {
			multiple = true;
			break;
		}
	}

	for (slot = head + 0x68; slot != head + 0x148; slot += 0x38) {
		if (!slot[0x30])
			__memzero(slot, 0x38);
	}
	__memzero(head + 0x148, 4);
	__memzero(head + 0x14c, 4);

	for (i = 0; i < 4; i++) {
		bucket = (struct list_head *)(head + 0x38 + i * 0xc);
		if (!list_empty(bucket)) {
			if (((u8 *)bucket)[9]) {
				entry = bucket->prev;
				if (!entry) {
					line = multiple ? 0x6be : 0x6dc;
					printk(bug_fmt, file, dup_name, line, "!pstFbMultiData");
					BUG();
				}
				list_del(entry);
				list_add(entry, bucket);
			} else {
				entry = bucket->next;
				if (!entry) {
					line = multiple ? 0x6c5 : 0x6e3;
					printk(bug_fmt, file, dup_name, line, "!pstFbMultiData");
					BUG();
				}
			}
			buffer = (u8 *)entry;

			if (multiple) {
				slot = head + 0x68 + i * 0x38;
				if (!slot[0x30]) {
					memcpy(slot, buffer + 0x10, 0x38);
					head[0x148 + i] = ((u8 *)bucket)[8];
					head[0x14c + i] = buffer[0x48];
				}
			} else {
				u8 *sort_entry = (u8 *)sort_entries[i];

				port_desc = *(u8 **)(buffer + 8);
				if (!port_desc) {
					printk(bug_fmt, file, dup_name, 0x6e6, "!pstChnPortDescPos");
					BUG();
				}
				*(u8 **)(sort_entry + 8) = buffer + 8;
				sort_entry[0xc] = ((u8 *)bucket)[8];
				list_for_each(pos, &sorted) {
					other_desc = **(u8 ***)((u8 *)pos + 8);
					if (!other_desc) {
						printk(bug_fmt, file, dup_name, 0x6ec, "!pstChnPortDescPosN");
						BUG();
					}
					if (*(u32 *)(other_desc + 0x3c) < *(u32 *)(port_desc + 0x3c) ||
					    (*(u32 *)(other_desc + 0x3c) == *(u32 *)(port_desc + 0x3c) &&
					     other_desc[8] < port_desc[8]))
						break;
				}
				list_add_tail((struct list_head *)sort_entry, pos);
			}
		}
		((u8 *)bucket)[9] = 0;
	}

	if (!multiple) {
		i = 0;
		list_for_each(pos, &sorted) {
			u8 *sort_entry = (u8 *)pos;

			slot = head + 0x68 + i * 0x38;
			if (!slot[0x30]) {
				buffer = *(u8 **)(sort_entry + 8);
				memcpy(slot, buffer + 8, 0x38);
				head[0x148 + i] = sort_entry[0xc];
				head[0x14c + i] = buffer[0x40];
			}
			i++;
		}
	}
	(*head_ptr)[0x35] = 0;

unlock:
	up((struct semaphore *)(*head_ptr + 0x150));
	mi_rgn_MemFreeCnt((int)work, 1);
	kfree(work);
}

u32 _mi_rgn_drv_window_set_palette(const void *palette)
{
	const char *name = "_mi_rgn_drv_window_set_palette";
	const char *file = "/home/zhiyong.fan/work/alkaid/I6/develop_i6_ipc_Macaron-ALPHA023-0531/sdk/interface/src/rgn/../../../impl/rgn/mi_rgn_drv.c";
	unsigned int gop, index;
	u8 value;

	if (!palette) {
		if (MI_DEVICE_GetDebugLevel() || MI_DEVICE_IsDebugFuncMatch(name) || MI_DEVICE_IsDebugFileMatch(file))
			MI_SYS_LOG_IMPL_PrintLog("\033[1;31m<<<%s[%d] parameter pointer is null.[%s,%d]\n\033[0m", name, 0xcf4, name, 0xcf4);
		return 0xa0032006;
	}
	memcpy(((u8 *)((char *)mi_rgn_bss + 0x373b)), palette, 0x400);
	((u8 *)((char *)mi_rgn_bss + 0x373b))[0] = 0xff;
	value = (*(u8 *)((char *)&mi_rgn_data + 0x180)) ? (u8)((*(u32 *)((char *)&mi_rgn_data + 0x17c)) | (*(u32 *)((char *)mi_rgn_bss + 0x2280))) : 0;
	((u8 *)((char *)mi_rgn_bss + 0x373b))[1] = value;
	((u8 *)((char *)mi_rgn_bss + 0x373b))[2] = value;
	((u8 *)((char *)mi_rgn_bss + 0x373b))[3] = value;
	for (gop = 0; gop < 5; gop++)
		for (index = 0; index < 256; index++)
			MHAL_RGN_GopSetPalette(gop, ((u8 *)((char *)mi_rgn_bss + 0x373b))[index * 4], ((u8 *)((char *)mi_rgn_bss + 0x373b))[index * 4 + 1], ((u8 *)((char *)mi_rgn_bss + 0x373b))[index * 4 + 2], ((u8 *)((char *)mi_rgn_bss + 0x373b))[index * 4 + 3], index);
	return 0;
}

int _mi_rgn_drv_window_update(int *port, u32 *size, int update, u32 mirror,
			      void *cmdq, u32 arg6, u8 arg7)
{
	static const u8 indexed_bpp[] = { 2, 4, 8, 16, 32 };
	const char *const name = "_mi_rgn_drv_window_update";
	const char *const inverse_name = "_mi_rgn_drv_hal_config_color_invertion";
	const char *const file = "/home/zhiyong.fan/work/alkaid/I6/develop_i6_ipc_Macaron-ALPHA023-0531/sdk/interface/src/rgn/../../../impl/rgn/mi_rgn_drv.c";
	const char *const bug = "[%s][%s][%d]Case %s BUG ON!!!\n";
	const char *const mirror_warning = "\033[1;33m[MI WRN ]: %s[%d]: Not support %d mode, set to E_MHAL_RGN_MIRFLIP_NONE by default\n\033[0m";
	struct list_head *head, *node;
	struct semaphore *sem;
	void *entry = NULL;
	u8 *port_data;
	u32 *canvas;
	u32 cover, layer, gop, mode, alignment, i;
	u32 src[4], dst[4];
	int ret;

	if (!size || !port) {
		int line = !size ? 0xebf : 0xec0;

		if (RGN_WINDOW_LOG_ENABLED(name, 0))
			MI_SYS_LOG_IMPL_PrintLog("\033[1;31m<<<%s[%d] parameter pointer is null.[%s,%d]\n\033[0m",
						 name, line, name, line);
		printk(bug, file, name, line, "TRUE");
		BUG();
	}
	ret = _mi_rgn_drv_get_chport_list_head(port, &entry);
	if (ret) {
		if (RGN_WINDOW_LOG_ENABLED(name, 0))
			MI_SYS_LOG_IMPL_PrintLog("\033[1;31m<<<%s[%d] Get ch port List fail.\n\033[0m",
						 name, 0xec7);
		return ret;
	}

	port_data = entry;
	sem = (struct semaphore *)(port_data + 0x150);
	down(sem);
	if (!update)
		goto finish;

	MHAL_RGN_SetupCmdQ(cmdq, port[0]);
	/* The cover, GOP and mirror tables map their in-range inputs to themselves. */
	cover = 5;
	if (port[0] == 1 && port[3] == 0)
		cover = 4;
	else if (port[0] == 0 && (u32)port[3] < 4)
		cover = port[3];
	if (cover != 5) {
		layer = 0;
		head = (struct list_head *)(port_data + 8);
		list_for_each(node, head) {
			u32 *attr = (u32 *)node;
			u32 x, y, width, height;

			if (!((u8 *)node)[0x1c])
				continue;
			width = attr[11] * size[0] >> 13;
			height = attr[12] * size[1] >> 13;
			x = attr[8] * size[0] >> 13;
			y = attr[9] * size[1] >> 13;
			if (mirror == 1 || mirror == 3)
				x = size[0] - width - x;
			if (mirror == 2 || mirror == 3)
				y = size[1] - height - y;
			MHAL_RGN_CoverSetWindow(cover, layer, x, y, width, height);
			MHAL_RGN_CoverSetColor(cover, layer, attr[13]);
			MHAL_RGN_CoverEnable(cover, layer);
			layer++;
		}
		for (; layer < 4; layer++)
			MHAL_RGN_CoverDisable(cover, layer);
	}

	if (port[0] == 1)
		gop = port[3] == 0 ? 4 : 5;
	else if (port[0] == 0)
		gop = (u32)port[3] < 4 ? port[3] : 5;
	else
		gop = 0;
	mode = mirror < 4 ? mirror : 4;

	alignment = MHAL_RGN_GetChipCapability(3, 0);
	if (!port_data[0x24]) {
		*(u32 *)(port_data + 0x14) = size[0];
		*(u32 *)(port_data + 0x18) = size[1];
		*(u32 *)(port_data + 0x1c) = size[0];
		*(u32 *)(port_data + 0x20) = size[1];
	}
	*(u32 *)(port_data + 0x14) =
		*(u32 *)(port_data + 0x14) / alignment * alignment;
	if ((*(u32 *)(port_data + 0x14) > size[0] ||
	     *(u32 *)(port_data + 0x18) > size[1] ||
	     *(u32 *)(port_data + 0x1c) > size[0] ||
	     *(u32 *)(port_data + 0x20) > size[1]) &&
	    RGN_WINDOW_LOG_ENABLED(name, 1))
		MI_SYS_LOG_IMPL_PrintLog("\033[1;33m[MI WRN ]: %s[%d]: The width&height of srcWnd and dstWnd can't exceed the width&height of the video frame.\n\033[0m",
					 name, 0xf1d);

	src[2] = *(u32 *)(port_data + 0x14) =
		min(size[0], *(u32 *)(port_data + 0x14));
	src[3] = *(u32 *)(port_data + 0x18) =
		min(size[1], *(u32 *)(port_data + 0x18));
	dst[2] = *(u32 *)(port_data + 0x1c) =
		min(size[0], *(u32 *)(port_data + 0x1c));
	dst[3] = *(u32 *)(port_data + 0x20) =
		min(size[1], *(u32 *)(port_data + 0x20));
	src[0] = dst[0] = 0;
	src[1] = dst[1] = 0;
	if (mode & 1) {
		src[0] = size[0] - src[2];
		dst[0] = size[0] - dst[2];
	}
	if (mode & 2) {
		src[1] = size[1] - src[3];
		dst[1] = size[1] - dst[3];
	}
	/* The stock mirror warnings omit the argument for the final %d. */
	if (mode == 4 && RGN_WINDOW_LOG_ENABLED(name, 1))
		MI_SYS_LOG_IMPL_PrintLog(mirror_warning, name, 0xf1e);

	canvas = (u32 *)(port_data + 0x68);
	for (i = 0; i < 4; i++, canvas += 0x38 / sizeof(*canvas)) {
		u32 format, x, y, width, height, pitch, bpp;
		u64 address;
		u8 *color_cache;

		/* The GWIN and in-range pixel format tables are identity maps. */
		if (!((u8 *)canvas)[0x31] || _mi_rgn_drv_check_canvasinfo_empty(canvas) ||
		    canvas[10] >= size[0] || canvas[11] >= size[1] || port_data[0x25 + i])
			goto disable_window;

		format = canvas[6];
		color_cache = ((u8 *)((char *)mi_rgn_bss + 0x3718)) + gop * 7;
		if (!color_cache[format]) {
			u32 key, red, green, blue;
			u8 enabled;

			memset(color_cache, 0, 7);
			color_cache[format] = 1;
			enabled = (*(u8 *)((char *)&mi_rgn_data + 0x180));
			key = (*(u32 *)((char *)&mi_rgn_data + 0x17c));
			switch (format) {
			case 0:
				red = (key >> 10) & 0x1f;
				green = (key >> 5) & 0x1f;
				blue = key & 0x1f;
				red = (red << 3) | (red >> 2);
				green = (green << 3) | (green >> 2);
				blue = (blue << 3) | (blue >> 2);
				break;
			case 1:
				red = (key >> 8) & 0xf;
				green = (key >> 4) & 0xf;
				blue = key & 0xf;
				red |= red << 4;
				green |= green << 4;
				blue |= blue << 4;
				break;
			case 2:
			case 3:
			case 4:
				red = green = blue = key & 0xff;
				break;
			case 5:
				red = (key >> 11) & 0x1f;
				green = (key >> 5) & 0x3f;
				blue = key & 0x1f;
				red = (red << 3) | (red >> 2);
				green = (green << 2) | (green >> 4);
				blue = (blue << 3) | (blue >> 2);
				break;
			case 6:
				red = (key >> 16) & 0xff;
				green = (key >> 8) & 0xff;
				blue = key & 0xff;
				break;
			default:
				printk(bug, file, "_mi_rgn_drv_hal_config_color", 0xe4e, "1");
				BUG();
			}
			MHAL_RGN_GopSetColorkey(gop, enabled, red, green, blue);
			MHAL_RGN_GopSetAlphaZeroOpaque(gop, 0, format == 5, format);
		}

		switch (canvas[8]) {
		case 0:
			MHAL_RGN_GopSetAlphaType(gop, i, 1, 0);
			MHAL_RGN_GopSetArgb1555AlphaVal(gop, i, 1, ((u8 *)canvas)[0x25]);
			MHAL_RGN_GopSetArgb1555AlphaVal(gop, i, 0, ((u8 *)canvas)[0x24]);
			break;
		case 1:
			MHAL_RGN_GopSetAlphaType(gop, i, 0, ((u8 *)canvas)[0x24]);
			break;
		default:
			printk(bug, file, "_mi_rgn_drv_hal_config_alpha", 0xdf2, "1");
			BUG();
		}

		format = canvas[6];
		MHAL_RGN_GopGwinSetPixelFormat(gop, i, format < 7 ? format : 8);
		x = canvas[10];
		y = canvas[11];
		if (x >= *(u32 *)(port_data + 0x14) || y >= *(u32 *)(port_data + 0x18))
			goto disable_window;
		width = canvas[3];
		height = canvas[4];
		if (x + width > *(u32 *)(port_data + 0x14))
			width = *(u32 *)(port_data + 0x14) - x;
		if (y + height > *(u32 *)(port_data + 0x18))
			height = *(u32 *)(port_data + 0x18) - y;
		format = canvas[6];
		bpp = format - 2 < ARRAY_SIZE(indexed_bpp) ? indexed_bpp[format - 2] : 16;
		address = ((u64)canvas[1] << 32) | canvas[0];
		pitch = canvas[5];
		if (mode & 2) {
			y = src[3] - y - height;
			address += (u32)(pitch * (height - 1));
		}
		if (mode & 1) {
			x = src[2] - x - width;
			address -= ((canvas[3] - width) * bpp) >> 3;
		}
		if (mode == 4 && RGN_WINDOW_LOG_ENABLED(name, 1))
			MI_SYS_LOG_IMPL_PrintLog(mirror_warning, name, 0xf34);
		MHAL_RGN_GopGwinSetWindow(gop, i, width, height, pitch, x, y);
		MHAL_RGN_GopGwinSetBuffer(gop, i, address);
		MHAL_RGN_GopGwinEnable(gop, i);
		continue;

disable_window:
		MHAL_RGN_GopGwinDisable(gop, i);
		MHAL_RGN_GopGwinSetWindow(gop, i, 0, 0, 0, 0, 0);
	}

	MHAL_RGN_GopSetMirFlip(gop, mode);
	i = 0;
	head = entry;
	list_for_each(node, head) {
		u8 *attr = (u8 *)node;
		u16 inverse[9] = { 0 };
		u16 threshold;
		u32 x, y, width, height;

		if (!attr[0x1c])
			continue;
		threshold = *(u16 *)(attr + 0x3c);
		switch (*(u32 *)(attr + 0x38)) {
		case 0:
			inverse[0] = (0x100 + threshold) >> 1;
			inverse[1] = (0x100 - threshold) >> 1;
			break;
		case 1:
			inverse[0] = inverse[1] = threshold >> 1;
			break;
		default:
			if (RGN_WINDOW_LOG_ENABLED(inverse_name, 0))
				MI_SYS_LOG_IMPL_PrintLog("\033[1;31m[MI ERR ]: %s[%d]: Invalid invert color mode!\033[0m",
							 inverse_name, 0xe73);
			break;
		}
		if (attr[0x34] && !port_data[0x24]) {
			x = *(u32 *)(attr + 0x20);
			y = *(u32 *)(attr + 0x24);
			width = *(u32 *)(attr + 0x4c);
			height = *(u32 *)(attr + 0x50);
			if (x + width <= *(u32 *)(port_data + 0x14) &&
			    y + height <= *(u32 *)(port_data + 0x18)) {
				inverse[3] = x;
				inverse[4] = y;
				inverse[5] = width;
				inverse[6] = height;
				inverse[7] = *(u16 *)(attr + 0x3e);
				inverse[8] = *(u16 *)(attr + 0x40);
				if (mode & 1)
					inverse[3] = size[0] - inverse[3] - inverse[5];
				if (mode & 2)
					inverse[4] = size[1] - inverse[4] - inverse[6];
				if (mode == 4 && RGN_WINDOW_LOG_ENABLED(inverse_name, 1))
					MI_SYS_LOG_IMPL_PrintLog(mirror_warning, inverse_name, 0xe95);
			}
		}
		MHAL_RGN_GopSetColorInverseParam(gop, i,
				inverse[0] | ((u32)inverse[1] << 16),
				inverse[2] | ((u32)inverse[3] << 16),
				inverse[4] | ((u32)inverse[5] << 16),
				inverse[6] | ((u32)inverse[7] << 16), inverse[8]);
		i++;
	}
	MHAL_RGN_GopSetColorInverseUpdate(gop);
	MHAL_RGN_GopSetBaseWindow(gop, src, dst);

finish:
	*(u32 *)(port_data + 0x2c) = arg6;
	if (!port_data[0x36])
		port_data[0x37] = arg7 ? 2 : 1;
	up(sem);
	return ret;
}

u32 _mi_rgn_drv_window_get_palette(void *destination)
{
	const char *name = "_mi_rgn_drv_window_get_palette";
	const char *file = "/home/zhiyong.fan/work/alkaid/I6/develop_i6_ipc_Macaron-ALPHA023-0531/sdk/interface/src/rgn/../../../impl/rgn/mi_rgn_drv.c";

	if (!destination) {
		if (MI_DEVICE_GetDebugLevel() || MI_DEVICE_IsDebugFuncMatch(name) || MI_DEVICE_IsDebugFileMatch(file))
			MI_SYS_LOG_IMPL_PrintLog("\033[1;31m<<<%s[%d] parameter pointer is null.[%s,%d]\n\033[0m", name, 0xd08, name, 0xd08);
		return 0xa0032006;
	}
	memcpy(destination, ((u8 *)((char *)mi_rgn_bss + 0x373b)), 0x400);
	return 0;
}

int _mi_rgn_drv_set_fb_list_cnt(int *port, u8 override_count, u8 max_count)
{
	const char *const file = "/home/zhiyong.fan/work/alkaid/I6/develop_i6_ipc_Macaron-ALPHA023-0531/sdk/interface/src/rgn/../../../impl/rgn/mi_rgn_drv.c";
	const char *const name = "_mi_rgn_drv_set_fb_list_cnt";
	void *head = NULL;
	u8 *port_state;
	struct semaphore *sem;
	int ret;

	if (!port) {
		printk("[%s][%s][%d]Case %s BUG ON!!!\n", file, name,
		       0xd65, "!pstAttachedChnPort");
		BUG();
	}

	ret = _mi_rgn_drv_get_chport_list_head(port, &head);
	if (ret) {
		if (MI_DEVICE_GetDebugLevel() || MI_DEVICE_IsDebugFuncMatch(name) ||
		    MI_DEVICE_IsDebugFileMatch(file))
			MI_SYS_LOG_IMPL_PrintLog("\033[1;31m<<<%s[%d] Get ch port List fail.\n\033[0m",
						 name, 0xd69);
		return ret;
	}

	port_state = head;
	sem = (struct semaphore *)(port_state + 0x150);
	down(sem);
	port_state[0x36] = override_count;
	port_state[0x37] = max_count;
	up(sem);

	return ret;
}

u32 _mi_rgn_drv_window_wait_for_buffer_ready(void *window, u32 arg2)
{
	const char *const name = "_mi_rgn_drv_window_wait_for_buffer_ready";
	const char *const file_name = "/home/zhiyong.fan/work/alkaid/I6/develop_i6_ipc_Macaron-ALPHA023-0531/sdk/interface/src/rgn/../../../impl/rgn/mi_rgn_drv.c";
	u8 *p = window;
	struct semaphore *sem;
	u32 state;

	if (!window) {
		if (MI_DEVICE_GetDebugLevel() || MI_DEVICE_IsDebugFuncMatch(name) ||
		    MI_DEVICE_IsDebugFileMatch(file_name))
			MI_SYS_LOG_IMPL_PrintLog("\033[1;31m<<<%s[%d] parameter pointer is null.[%s,%d]\n\033[0m", name, 3000, name, 3000);
		printk("[%s][%s][%d]Case %s BUG ON!!!\n", file_name, name, 3000, "TRUE");
		BUG();
	}
	sem = (struct semaphore *)(p + 0x150);
	down(sem);
	state = *(u32 *)(p + 0x30);
	p[0x34] = 0;
	up(sem);
	if (state == 2) {
		if (MI_DEVICE_GetDebugLevel() > 4 || MI_DEVICE_IsDebugFuncMatch(name) ||
		    MI_DEVICE_IsDebugFileMatch(file_name))
			MI_SYS_LOG_IMPL_PrintLog("\033[1;32m[MI INFO]:%s[%d]: Too fast. Waiting for device ready!\n\033[0m", name, 0xbc1);
		flush_workqueue((*(struct workqueue_struct * *)((char *)mi_rgn_bss + 0x3b3c)));
	}
	return 0;
}

int _mi_rgn_drv_window_check_front_buffer_busy(void *window)
{
	const char *const name = "_mi_rgn_drv_window_check_front_buffer_busy";
	const char *const file = "/home/zhiyong.fan/work/alkaid/I6/develop_i6_ipc_Macaron-ALPHA023-0531/sdk/interface/src/rgn/../../../impl/rgn/mi_rgn_drv.c";
	void *head = NULL;
	int ret;

	if (!window) {
		if (MI_DEVICE_GetDebugLevel() || MI_DEVICE_IsDebugFuncMatch(name) || MI_DEVICE_IsDebugFileMatch(file))
			MI_SYS_LOG_IMPL_PrintLog("\033[1;31m<<<%s[%d] parameter pointer is null.[%s,%d]\n\033[0m", name, 0xbce, name, 0xbce);
		printk("[%s][%s][%d]Case %s BUG ON!!!\n", file, name, 0xbce, "TRUE");
		BUG();
	}
	ret = _mi_rgn_drv_get_chport_list_head((int *)((u8 *)window + 0xc), &head);
	if (ret) {
		if (MI_DEVICE_GetDebugLevel() || MI_DEVICE_IsDebugFuncMatch(name) || MI_DEVICE_IsDebugFileMatch(file))
			MI_SYS_LOG_IMPL_PrintLog("\033[1;31m<<<%s[%d] Get ch port List fail.\n\033[0m", name, 0xbd2);
		return ret;
	}
	_mi_rgn_drv_window_wait_for_buffer_ready(head, 0);
	down((struct semaphore *)((u8 *)head + 0x150));
	if (*(u32 *)((u8 *)head + 0x30) == 2) {
		if (MI_DEVICE_GetDebugLevel() || MI_DEVICE_IsDebugFuncMatch(name) || MI_DEVICE_IsDebugFileMatch(file))
			MI_SYS_LOG_IMPL_PrintLog("\033[1;31m[MI ERR ]: %s[%d]: Front buf state error!!!\n\033[0m", name, 0xbd9);
	} else {
		*(u32 *)((u8 *)head + 0x30) = 1;
	}
	if (MI_DEVICE_GetDebugLevel() > 4 || MI_DEVICE_IsDebugFuncMatch(name) || MI_DEVICE_IsDebugFileMatch(file))
		MI_SYS_LOG_IMPL_PrintLog("\033[1;32m[MI INFO]:%s[%d]: Buf holding!\n\033[0m", name, 0xbdf);
	up((struct semaphore *)((u8 *)head + 0x150));
	return ret;
}

int _mi_rgn_drv_window_setattr(int *window, int *attr)
{
 const char *name = "_mi_rgn_drv_window_setattr";
 const char *file = "/home/zhiyong.fan/work/alkaid/I6/develop_i6_ipc_Macaron-ALPHA023-0531/sdk/interface/src/rgn/../../../impl/rgn/mi_rgn_drv.c";
 u8 *port = NULL;
 struct semaphore *sem;
 struct list_head *node, *head;
 int ret, i;
 if (!window) { printk("[%s][%s][%d]Case %s BUG ON!!!\n", file, name, 0xd16, "!pstChPortListData"); BUG(); }
 if (MI_DEVICE_GetDebugLevel() > 3 || MI_DEVICE_IsDebugFuncMatch(name) || MI_DEVICE_IsDebugFileMatch(file))
  MI_SYS_LOG_IMPL_PrintLog("\033[1;36m>>>%s[%d] \n\033[0m", name, 0xd17);
 ret = _mi_rgn_drv_get_chport_list_head(window + 3, (void **)&port);
 if (ret) {
  if (MI_DEVICE_GetDebugLevel() || MI_DEVICE_IsDebugFuncMatch(name) || MI_DEVICE_IsDebugFileMatch(file))
   MI_SYS_LOG_IMPL_PrintLog("\033[1;31m<<<%s[%d] Get ch port List fail.\n\033[0m", name, 0xd1c);
  return ret;
 }
 sem = (struct semaphore *)(port + 0x150);
 if (window[17] == 1) {
  down(sem);
  if (attr[3] != window[10]) {
   for (i = 0; i < 10; i++) window[7+i] = attr[i];
   list_del((struct list_head *)window);
   head = (struct list_head *)(port + 8);
   for (node = head->next; node != head && *(u32 *)((u8 *)node + 40) <= (u32)window[10]; node = node->next) { }
   list_add_tail((struct list_head *)window, node);
  } else {
   for (i = 0; i < 10; i++) window[7+i] = attr[i];
  }
 } else {
  if (window[17]) { printk("[%s][%s][%d]Case %s BUG ON!!!\n", file, name, 0xd3f, "1"); BUG(); }
  _mi_rgn_drv_window_wait_for_buffer_ready(port, 0);
  down(sem);
  if (*(int *)(port + 0x30) != 1) { port[0x34] = 1; ((u8 *)window)[0x79] = 1; }
  for (i = 0; i < 10; i++) window[7+i] = attr[i];
 }
 up(sem);
 return 0;
}

int _mi_rgn_drv_window_destroy(int *window)
{
 const char *const name = "_mi_rgn_drv_window_destroy";
 const char *const file = "/home/zhiyong.fan/work/alkaid/I6/develop_i6_ipc_Macaron-ALPHA023-0531/sdk/interface/src/rgn/../../../impl/rgn/mi_rgn_drv.c";
 u8 *head = NULL, *entry;
 u8 index = 0;
 int ret;
 if (!window) {
  if (MI_DEVICE_GetDebugLevel() || MI_DEVICE_IsDebugFuncMatch(name) || MI_DEVICE_IsDebugFileMatch(file))
   MI_SYS_LOG_IMPL_PrintLog("\033[1;31m<<<%s[%d] parameter pointer is null.[%s,%d]\n\033[0m", name, 0xcbe, name, 0xcbe);
  return 0xa0032006;
 }
 ret = _mi_rgn_drv_get_chport_list_head(window + 3, (void **)&head);
 if (ret) {
  if (MI_DEVICE_GetDebugLevel() || MI_DEVICE_IsDebugFuncMatch(name) || MI_DEVICE_IsDebugFileMatch(file))
   MI_SYS_LOG_IMPL_PrintLog("\033[1;31m<<<%s[%d] Get ch port List fail.\n\033[0m", name, 0xcc3);
  return ret;
 }
 if (MI_DEVICE_GetDebugLevel() > 4 || MI_DEVICE_IsDebugFuncMatch(name) || MI_DEVICE_IsDebugFileMatch(file))
  MI_SYS_LOG_IMPL_PrintLog("\033[1;32m[MI INFO]:%s[%d]: Rgn type %d\n\033[0m", name, 0xcc6, window[17]);
 if (window[17] == 0) {
  _mi_rgn_drv_window_wait_for_buffer_ready(head, 0);
  down((struct semaphore *)(head + 0x150));
  --*(u16 *)(head + 0x12);
  list_del((struct list_head *)window);
  if (*(u32 *)(head + 0x30) != 1)
   head[0x34] = 1;
  for (entry = *(u8 **)head; entry != head; entry = *(u8 **)entry)
   entry[8] = index++;
 } else {
  if (window[17] != 1) {
   printk("[%s][%s][%d]Case %s BUG ON!!!\n", file, name, 0xce6, "TRUE");
   BUG();
  }
  down((struct semaphore *)(head + 0x150));
  --*(u16 *)(head + 0x10);
  list_del((struct list_head *)window);
 }
 up((struct semaphore *)(head + 0x150));
 mi_rgn_MemFreeCnt((int)window, 1);
 kfree(window);
 return 0;
}

int _mi_rgn_drv_window_create(int *window, int *port, int *display_attr,
			     int *region_attr, int *back_buffer)
{
	const char *const name = "_mi_rgn_drv_window_create";
	const char *const file = "/home/zhiyong.fan/work/alkaid/I6/develop_i6_ipc_Macaron-ALPHA023-0531/sdk/interface/src/rgn/../../../impl/rgn/mi_rgn_drv.c";
	const char *const null_fmt = "\033[1;31m<<<%s[%d] parameter pointer is null.[%s,%d]\n\033[0m";
	const char *error_fmt;
	void *head = NULL;
	u8 *entry, *base;
	struct semaphore *sem;
	struct list_head *cover_list, *position;
	u16 *count;
	int line = 0;
	int ret;

	if (!window)
		line = 0xc5f;
	else if (!port)
		line = 0xc60;
	else if (!display_attr)
		line = 0xc61;
	else if (!region_attr)
		line = 0xc62;
	else if (!back_buffer)
		line = 0xc63;
	if (line) {
		if (MI_DEVICE_GetDebugLevel() || MI_DEVICE_IsDebugFuncMatch(name) ||
		    MI_DEVICE_IsDebugFileMatch(file))
			MI_SYS_LOG_IMPL_PrintLog(null_fmt, name, line, name, line);
		printk("[%s][%s][%d]Case %s BUG ON!!!\n", file, name, line, "TRUE");
		BUG();
	}

	*window = 0;
	ret = _mi_rgn_drv_get_chport_list_head(port, &head);
	if (ret) {
		if (MI_DEVICE_GetDebugLevel() || MI_DEVICE_IsDebugFuncMatch(name) ||
		    MI_DEVICE_IsDebugFileMatch(file))
			MI_SYS_LOG_IMPL_PrintLog("\033[1;31m<<<%s[%d] Get ch port List fail.\n\033[0m",
						 name, 0xc69);
		goto clear_window;
	}

	entry = kmalloc(0x80, GFP_KERNEL);
	mi_rgn_MemAllocCnt(entry, 0x80, 1);
	if (!entry) {
		if (MI_DEVICE_GetDebugLevel() || MI_DEVICE_IsDebugFuncMatch(name) ||
		    MI_DEVICE_IsDebugFileMatch(file))
			MI_SYS_LOG_IMPL_PrintLog(null_fmt, name, 0xc6e, name, 0xc6e);
		ret = 0xa003200c;
		goto clear_window;
	}
	memset(entry, 0, 0x80);
	memcpy(entry + 0xc, port, 0x10);
	memcpy(entry + 0x1c, display_attr, 0x28);
	memcpy(entry + 0x44, region_attr, 0x10);
	*window = (int)entry;

	base = head;
	sem = (struct semaphore *)(base + 0x150);
	switch (*region_attr) {
	case 0:
		_mi_rgn_drv_window_wait_for_buffer_ready(head, 0);
		down(sem);
		count = (u16 *)(base + 0x12);
		if (*count == 8) {
			error_fmt = "\033[1;31m<<<%s[%d] Osd is full.\n\033[0m";
			line = 0xc80;
			break;
		}
		list_add_tail((struct list_head *)entry, (struct list_head *)base);
		entry[0x8] = *count;
		++*count;
		memcpy(entry + 0x58, back_buffer, 0x20);
		if (MI_DEVICE_GetDebugLevel() > 4 || MI_DEVICE_IsDebugFuncMatch(name) ||
		    MI_DEVICE_IsDebugFileMatch(file))
			MI_SYS_LOG_IMPL_PrintLog("\033[1;32m[MI INFO]:%s[%d]: Back buf %llx\n\033[0m",
						 name, 0xc88, *(u64 *)(entry + 0x58));
		if (*(u32 *)(base + 0x30) != 1) {
			base[0x34] = 1;
			entry[0x78] = 1;
		}
		goto unlock_success;
	case 1:
		down(sem);
		count = (u16 *)(base + 0x10);
		if (*count == 4) {
			error_fmt = "\033[1;31m<<<%s[%d] Cover is full.\n\033[0m";
			line = 0xc98;
			break;
		}
		cover_list = (struct list_head *)(base + 0x8);
		list_for_each(position, cover_list) {
			if (*(u32 *)((u8 *)position + 0x28) > *(u32 *)(entry + 0x28))
				break;
		}
		list_add_tail((struct list_head *)entry, position);
		++*count;
		goto unlock_success;
	default:
		sem = NULL;
		error_fmt = "\033[1;31m<<<%s[%d] Type error.\n\033[0m";
		line = 0xca8;
		break;
	}

	mi_rgn_MemFreeCnt((int)entry, 1);
	kfree(entry);
	if (MI_DEVICE_GetDebugLevel() || MI_DEVICE_IsDebugFuncMatch(name) ||
	    MI_DEVICE_IsDebugFileMatch(file))
		MI_SYS_LOG_IMPL_PrintLog(error_fmt, name, line);
	if (sem)
		up(sem);
	ret = 0xa0032003;
clear_window:
	*window = 0;
	return ret;

unlock_success:
	up(sem);
	return 0;
}

int _mi_rgn_drv_misys_buf_del(u32 *canvas)
{
	const char *const name = "_mi_rgn_drv_misys_buf_del";
	const char *const file = "/home/zhiyong.fan/work/alkaid/I6/develop_i6_ipc_Macaron-ALPHA023-0531/sdk/interface/src/rgn/../../../impl/rgn/mi_rgn_drv.c";

	if (!canvas) {
		if (MI_DEVICE_GetDebugLevel() ||
		    MI_DEVICE_IsDebugFuncMatch(name) ||
		    MI_DEVICE_IsDebugFileMatch(file))
			MI_SYS_LOG_IMPL_PrintLog("\033[1;31m<<<%s[%d] parameter pointer is null.[%s,%d]\n\033[0m",
						 name, 0x678, name, 0x678);
		printk("[%s][%s][%d]Case %s BUG ON!!!\n", file, name, 0x678, "TRUE");
		BUG();
	}

	mi_rgn_MemFreeCnt(canvas[0], 0);
	if (mi_sys_PrivateDevChnHeapFree(3, 0, 0, canvas[1],
					canvas[0], canvas[1]))
		return 0xa0032011;

	__memzero(canvas, 0x20);
	return 0;
}

u32 _mi_rgn_drv_clear_wq_and_frontbuffer(int *port)
{
 const char *const name = "_mi_rgn_drv_clear_wq_and_frontbuffer";
 const char *const file = "/home/zhiyong.fan/work/alkaid/I6/develop_i6_ipc_Macaron-ALPHA023-0531/sdk/interface/src/rgn/../../../impl/rgn/mi_rgn_drv.c";
 void *head = NULL;
 u8 *base;
 struct list_head *node, *next, *child, *child_next, *list;
 int i;
 if (_mi_rgn_drv_get_chport_list_head(port, &head)) {
  if (MI_DEVICE_GetDebugLevel() || MI_DEVICE_IsDebugFuncMatch(name) || MI_DEVICE_IsDebugFileMatch(file))
   MI_SYS_LOG_IMPL_PrintLog("\033[1;31m<<<%s[%d] Get ch port List fail.\n\033[0m", name, 0xd99);
  return 0xa0032003;
 }
 base = head;
 flush_workqueue((*(struct workqueue_struct * *)((char *)mi_rgn_bss + 0x3b3c)));
 down((struct semaphore *)(base + 0x150));
 if (base[0x24]) {
  base[0x24] = 0;
  memset(base + 0x1c, 0, 8);
  memset(base + 0x14, 0, 8);
 }
 base[0x34] = 0;
 list = (struct list_head *)(base + 0x16c);
 list_for_each_safe(node, next, list) {
  list_del(node);
  if (_mi_rgn_drv_misys_buf_del((u32 *)((u8 *)node + 0x10))) {
   printk("[%s][%s][%d]Case %s BUG ON!!!\n", file, "_mi_rgn_drv_buf_cancel_del_work", 0x7d2, "MI_RGN_OK != _mi_rgn_drv_misys_buf_del(&pos->stDelWorkData.stBuffer)");
   BUG();
  }
  mi_rgn_MemFreeCnt((int)node, 1);
  kfree(node);
 }
 for (i = 0; i < 4; i++) {
  if (!base[0x40 + i * 12])
   continue;
  list = (struct list_head *)(base + 0x38 + i * 12);
  list_for_each_safe(node, next, list) {
   list_for_each_safe(child, child_next, (struct list_head *)((u8 *)node + 8)) {
    list_del(child);
    mi_rgn_MemFreeCnt((int)child, 1);
    kfree(child);
   }
   if (!_mi_rgn_drv_check_canvasinfo_empty((u32 *)((u8 *)node + 0x10)))
    _mi_rgn_drv_misys_buf_del((u32 *)((u8 *)node + 0x10));
   list_del(node);
   mi_rgn_MemFreeCnt((int)node, 1);
   kfree(node);
  }
  base[0x40 + i * 12] = 0;
 }
 memset(base + 0x68, 0, 0xe0);
 up((struct semaphore *)(base + 0x150));
 return 0;
}

int _mi_rgn_drv_enqueue_buf_init_opt(const u32 *canvas, struct list_head *head)
{
	const char *const name = "_mi_rgn_drv_enqueue_buf_init_opt";
	const char *const file = "/home/zhiyong.fan/work/alkaid/I6/develop_i6_ipc_Macaron-ALPHA023-0531/sdk/interface/src/rgn/../../../impl/rgn/mi_rgn_drv.c";
	const char *condition;
	u8 *opt;
	int line;

	if (!canvas) {
		line = 0x771;
		condition = "!pstCanvasInfo";
		goto fail;
	}
	if (!head) {
		line = 0x772;
		condition = "!pbufOptListHead";
		goto fail;
	}

	opt = kmalloc(0x58, GFP_KERNEL);
	mi_rgn_MemAllocCnt(opt, 0x58, 1);
	if (!opt) {
		line = 0x775;
		condition = "!pstbufOptData";
		goto fail;
	}

	*(u32 *)(opt + 0x08) = 0;
	memcpy(opt + 0x10, canvas, 0x20);
	if (MI_DEVICE_GetDebugLevel() > 4 ||
	    MI_DEVICE_IsDebugFuncMatch(name) ||
	    MI_DEVICE_IsDebugFileMatch(file)) {
		u64 addr = (u64)canvas[1] << 32 | canvas[0];

		MI_SYS_LOG_IMPL_PrintLog("\033[1;32m[MI INFO]:%s[%d]: w %d h %d addr %llx\n\033[0m",
					 name, 0x779, (s32)canvas[3], (s32)canvas[4], addr);
	}

	list_add_tail((struct list_head *)opt, head);
	return 0;

fail:
	printk("[%s][%s][%d]Case %s BUG ON!!!\n", file, name, line, condition);
	BUG();
}

int _mi_rgn_drv_rebuild_frontbuffer(u8 *head, int *port, int synchronous)
{
	const char *const file = "/home/zhiyong.fan/work/alkaid/I6/develop_i6_ipc_Macaron-ALPHA023-0531/sdk/interface/src/rgn/../../../impl/rgn/mi_rgn_drv.c";
	const char *const rebuild = "_mi_rgn_drv_rebuild_frontbuffer";
	const char *const adjust = "_mi_rgn_drv_adjust_buf_opt";
	const char *const resize = "_mi_rgn_drv_check_frontbuffer_resize_flag";
	const char *const create_work = "_mi_rgn_drv_create_buf_draw_work_list";
	const char *const enqueue_blit = "_mi_rgn_drv_enqueue_buf_blit_opt";
	const char *const draw = "_mi_rgn_drv_do_draw_work";
	struct list_head *windows = RGN_LIST(head, 0);
	struct list_head *deferred_delete = RGN_LIST(head, 0x16c);
	struct list_head *entry, *next, *child, *child_next;
	struct list_head *bucket, *draw_ops;
	u8 *pending[4], *old_tail[4], *old_first[4];
	u32 allocated[4][8], pos[2];
	bool has_room[4], blit[4], init[4], drop_old[4];
	struct work_struct *work;
	unsigned int i;
	int ret = 0;

	RGN_LOG(4, rebuild, "\033[1;32m[MI INFO]:%s[%d]: ############################Start Mod %d Chn %d Port %d############################\n\033[0m",
		rebuild, 0xa0d, port[0], port[2], port[3]);
	memset(pos, 0, sizeof(pos));
	memset(old_tail, 0, sizeof(old_tail));
	memset(old_first, 0, sizeof(old_first));
	memset(pending, 0, sizeof(pending));
	memset(allocated, 0, sizeof(allocated));

	if ((u8)MHAL_RGN_GetChipCapability(1, 0) && *(u16 *)(head + 0x12) <= 4) {
		u8 slot = 0;

		list_for_each(entry, windows) {
			u8 *buffer = kmalloc(0x50, GFP_KERNEL);
			u8 *window;

			pending[slot++] = buffer;
			mi_rgn_MemAllocCnt(buffer, 0x50, 1);
			RGN_ASSERT(!buffer, rebuild, 0xa1b, "!pstTmpFbMultiData[i]");
			memset(buffer, 0, 0x50);
			INIT_LIST_HEAD(RGN_LIST(buffer, 8));

			window = kmalloc(0x58, GFP_KERNEL);
			mi_rgn_MemAllocCnt(window, 0x58, 1);
			RGN_ASSERT(!window, rebuild, 0xa1f, "!pChnPortListDataDesc");
			memset(window, 0, 0x58);
			memcpy(window + 0x10, (u8 *)entry + 0x58, 0x20);
			memcpy(window + 0x30, (u8 *)entry + 0x1c, 0x28);
			window[8] = RGN_BYTE(entry, 8);
			buffer[0x4a] |= RGN_BYTE(entry, 0x79);
			buffer[0x49] |= RGN_BYTE(entry, 0x78);
			buffer[0x48]++;
			RGN_BYTE(entry, 0x79) = 0;
			RGN_BYTE(entry, 0x78) = 0;
			list_add_tail(RGN_LIST(window, 0), RGN_LIST(buffer, 8));
			memset(buffer + 0x10, 0, 0x38);
			ret = _mi_rgn_drv_caculate_frontbuffer_size(RGN_LIST(buffer, 8));
			if (ret)
				goto cleanup;
		}
	} else {
		struct list_head *nearest = NULL, *farthest = NULL;
		u32 min_distance = U32_MAX, max_distance = 0;

		list_for_each(entry, windows) {
			u32 x = RGN_WORD(entry, 0x20), y = RGN_WORD(entry, 0x24);
			u32 distance = x * x + y * y;

			if (distance < min_distance) {
				min_distance = distance;
				nearest = entry;
			}
			if (distance > max_distance) {
				max_distance = distance;
				farthest = entry;
			}
		}

		/* Seed the grouping with the two extremes before assigning other windows. */
		if (nearest) {
			ret = _mi_rgn_cal_frontbuffer(head, (u8 *)nearest, pending);
			if (ret)
				goto cleanup;
		}
		if (farthest && farthest != nearest) {
			ret = _mi_rgn_cal_frontbuffer(head, (u8 *)farthest, pending);
			if (ret)
				goto cleanup;
		}
		list_for_each(entry, windows) {
			if (entry == nearest || entry == farthest)
				continue;
			ret = _mi_rgn_cal_frontbuffer(head, (u8 *)entry, pending);
			if (ret)
				goto cleanup;
		}
	}

	for (i = 0; i < 4; i++) {
		bucket = RGN_LIST(head, 0x38 + 0xc * i);
		while (RGN_BYTE(bucket, 8) > head[0x37]) {
			entry = bucket->prev;
			if (!_mi_rgn_drv_check_canvasinfo_empty((u32 *)entry + 4))
				_mi_rgn_drv_pre_queue_del_work((u32 *)entry + 4,
							      RGN_WORD(head, 0x2c), deferred_delete);
			list_for_each_safe(child, child_next, RGN_LIST(entry, 8)) {
				RGN_BYTE(entry, 0x48)--;
				list_del(child);
				RGN_FREE(child);
			}
			list_del(entry);
			RGN_FREE(entry);
			RGN_BYTE(bucket, 8)--;
			RGN_LOG(4, rebuild, "\033[1;32m[MI INFO]:%s[%d]: Cut the mul list left: %d\n\033[0m",
				rebuild, 0xaac, RGN_BYTE(bucket, 8));
		}
		if (!list_empty(bucket)) {
			old_tail[i] = (u8 *)bucket->prev;
			old_first[i] = (u8 *)bucket->next;
		}
		has_room[i] = RGN_BYTE(bucket, 8) < head[0x37];
	}

	if (!head[0x37]) {
		RGN_LOG(1, rebuild, "\033[1;33m[MI WRN ]: %s[%d]: Mul list cnt setting is zero!\n\033[0m",
			rebuild, 0xabc);
		goto cleanup;
	}

	for (i = 0; i < 4; i++) {
		u8 *front = pending[i] ? pending[i] + 8 : NULL;
		u8 *previous = old_tail[i] ? old_tail[i] + 8 : NULL;
		u8 *in_use = old_first[i] ? old_first[i] + 8 : NULL;
		bool changed = true, allocate = false;
		struct list_head *front_list, *prev_list;
		LIST_HEAD(sorted);
		u8 count, old_count;
		u32 x;

		RGN_LOG(4, rebuild, "\033[1;32m[MI INFO]:%s[%d]: ######################Check idx %d start##############################\n\033[0m",
			rebuild, 0xac7, i);
		blit[i] = false;
		init[i] = false;
		drop_old[i] = false;

		if (!front) {
			drop_old[i] = true;
			RGN_LOG(4, adjust, "\033[1;32m[MI INFO]:%s[%d]: New buf is empty, and Mul buf need to del it if exist .\n\033[0m",
				adjust, 0x955);
			goto adjusted;
		}

		front_list = RGN_LIST(front, 0);
		list_for_each_safe(entry, next, front_list) {
			struct list_head *before;

			list_del(entry);
			list_for_each(before, &sorted) {
				u32 layer = RGN_WORD(entry, 0x3c);
				u32 other_layer = RGN_WORD(before, 0x3c);

				if (other_layer > layer ||
				    (other_layer == layer && RGN_BYTE(before, 8) > RGN_BYTE(entry, 8)))
					break;
			}
			list_add_tail(entry, before);
		}
		list_splice_init(&sorted, front_list);
		if (!previous) {
			blit[i] = true;
			allocate = true;
			RGN_LOG(4, adjust, "\033[1;32m[MI INFO]:%s[%d]: New buf is not empty, Must blit!.\n\033[0m",
				adjust, 0x96e);
			goto adjusted;
		}

		/* The inlined resize check tests the address of the embedded canvas. */
		if ((unsigned long)front + 8 == 0) {
			RGN_LOG(0, resize, "\033[1;31m<<<%s[%d] parameter pointer is null.[%s,%d]\n\033[0m",
				resize, 0x87c, resize, 0x87c);
			RGN_ASSERT(true, resize, 0x87c, "TRUE");
		}
		if (RGN_WORD(front, 0x18) != RGN_WORD(previous, 0x18) ||
		    RGN_WORD(front, 0x14) != RGN_WORD(previous, 0x14)) {
			RGN_LOG(4, resize, "\033[1;32m[MI INFO]:%s[%d]: Need to alloc buffer. 0: w %d h %d 1: w %d h %d!\n\033[0m",
				resize, 0x88a, RGN_WORD(previous, 0x14), RGN_WORD(previous, 0x18),
				RGN_WORD(front, 0x14), RGN_WORD(front, 0x18));
			drop_old[i] = true;
			blit[i] = true;
			allocate = true;
			RGN_LOG(4, adjust, "\033[1;32m[MI INFO]:%s[%d]: New buf is different, need del old first. New buf need blit, new 0x%llx old 0x%llx!\n\033[0m",
				adjust, 0x978, RGN_PA(front, 8), RGN_PA(previous, 8));
			goto adjusted;
		}
		RGN_LOG(4, resize, "\033[1;32m[MI INFO]:%s[%d]: Buffer size is same. w %d h %d!\n\033[0m",
			resize, 0x881, RGN_WORD(front, 0x14), RGN_WORD(front, 0x18));

		prev_list = RGN_LIST(previous, 0);
		count = front[0x40];
		old_count = previous[0x40];
		if (count != old_count) {
			init[i] = true;
			blit[i] = true;
			RGN_LOG(4, adjust, "\033[1;32m[MI INFO]:%s[%d]: List count not match cur is %d new is %d need init and blit!!\n\033[0m",
				adjust, 0x981, old_count, count);
		} else if (front[0x41]) {
			blit[i] = true;
			RGN_LOG(4, adjust, "\033[1;32m[MI INFO]:%s[%d]: bUpdate flag is raise, must blit!\n\033[0m",
				adjust, 0x988);
			if (front[0x40] > 1) {
				init[i] = true;
				RGN_LOG(4, adjust, "\033[1;32m[MI INFO]:%s[%d]: And buf cnt is larger than 1 must init buf!\n\033[0m",
					adjust, 0x98c);
			}
			x = RGN_WORD(front_list->next, 0x34);
			if (RGN_WORD(front, 0x30) != x && x != RGN_WORD(prev_list->next, 0x34)) {
				RGN_LOG(4, adjust, "\033[1;32m[MI INFO]:%s[%d]: [Update] Xpos has offset gap and x pos is changed so need init buf.\n\033[0m",
					adjust, 0x993);
				init[i] = true;
			}
		} else if (front[0x42]) {
			RGN_LOG(4, adjust, "\033[1;32m[MI INFO]:%s[%d]: bSetAttr flag is raise!\n\033[0m",
				adjust, 0x99a);
			if (front[0x40] > 1) {
				init[i] = true;
				blit[i] = true;
				RGN_LOG(4, adjust, "\033[1;32m[MI INFO]:%s[%d]: Buf cnt is larger than 1 must init buf and blit!\n\033[0m",
					adjust, 0x99f);
			} else {
				x = RGN_WORD(front_list->next, 0x34);
				if (RGN_WORD(front, 0x30) == x || x == RGN_WORD(prev_list->next, 0x34)) {
					RGN_ASSERT(!in_use, adjust, 0x9b3, "!pstUse");
					RGN_LOG(4, adjust, "\033[1;32m[MI INFO]:%s[%d]: Need update pos, bShow and alphaAttr to current used buf.\n\033[0m",
						adjust, 0x9b4);
					memcpy(in_use + 0x28, front + 0x28, 0x10);
					in_use[0x39] = front[0x39];
					changed = false;
					goto adjusted;
				}
				RGN_LOG(4, adjust, "\033[1;32m[MI INFO]:%s[%d]: [Setattr] Xpos has offset gap and x pos is changed so need init buf.\n\033[0m",
					adjust, 0x9aa);
				init[i] = true;
				blit[i] = true;
			}
		} else {
			if (old_count) {
				struct list_head *old_window = prev_list->next;

				list_for_each(entry, front_list) {
					if (RGN_PA(entry, 0x10) != RGN_PA(old_window, 0x10)) {
						RGN_LOG(4, adjust, "\033[1;32m[MI INFO]:%s[%d]: Back buf is different!!! need blit!! old is 0x%llx new is 0x%llx\n\033[0m",
							adjust, 0x9c4, RGN_PA(old_window, 0x10), RGN_PA(entry, 0x10));
						blit[i] = true;
						if (front[0x40] > 1) {
							init[i] = true;
							RGN_LOG(4, adjust, "\033[1;32m[MI INFO]:%s[%d]: And buf cnt is larger than 1 must init buf\n\033[0m",
								adjust, 0x9c9);
						} else {
							x = RGN_WORD(front_list->next, 0x34);
							if (RGN_WORD(front, 0x30) != x &&
							    x != RGN_WORD(prev_list->next, 0x34)) {
								RGN_LOG(4, adjust, "\033[1;32m[MI INFO]:%s[%d]: Xpos has offset gap and x pos is changed so need init buf.\n\033[0m",
									adjust, 0x9d2);
								init[i] = true;
							}
						}
						break;
					}
					old_window = old_window->next;
				}
			}
			if (!blit[i]) {
				RGN_LOG(4, adjust, "\033[1;32m[MI INFO]:%s[%d]: Nothing to do!!\n\033[0m",
					adjust, 0x9dc);
				changed = false;
				goto adjusted;
			}
		}

		if (has_room[i]) {
			init[i] = false;
			allocate = true;
			RGN_LOG(4, adjust, "\033[1;32m[MI INFO]:%s[%d]: Lack buf, and alloc buf!\n\033[0m",
				adjust, 0x9e5);
		} else {
			memcpy(front + 8, previous + 8, 0xc);
			RGN_WORD(front, 0x1c) = _mi_rgn_drv_calpixstride(RGN_WORD(previous, 0x20),
								       (u32 *)(previous + 0x14));
		}

adjusted:
		RGN_BYTE(head, 0x41 + 0xc * i) = changed;
		if (allocate) {
			char name[16];

			RGN_LOG(4, rebuild, "\033[1;32m[MI INFO]:%s[%d]: Creat a new buffer\n\033[0m",
				rebuild, 0xacb);
			RGN_ASSERT(!front, rebuild, 0xacc, "!pstFrontBufferDescNew");
			memset(name, 0, sizeof(name));
			sprintf(name, "rgn-fb-%d_%d_%d_%d", port[0], port[2], port[3], i);
			memcpy(allocated[i], front + 8, 0x20);
			ret = _mi_rgn_drv_misys_buf_alloc(allocated[i], "mma_heap_name0", name, 0);
			if (ret) {
				memset(allocated[i], 0, sizeof(allocated[i]));
				RGN_LOG(0, rebuild, "\033[1;31m<<<%s[%d] _mi_rgn_drv_misys_buf_alloc fail.\n\033[0m",
					rebuild, 0xad4);
				goto cleanup;
			}
			memcpy(front + 8, allocated[i], 0x20);
		}

		RGN_LOG(4, rebuild, "\033[1;32m[MI INFO]:%s[%d]: ######################Check idx %d end##############################\n\033[0m",
			rebuild, 0xad9, i);
	}

	RGN_ASSERT(!head, create_work, 0x7b1, "!pstHeadData");
	work = kmalloc(0x1c, GFP_KERNEL);
	mi_rgn_MemAllocCnt(work, 0x1c, 1);
	RGN_ASSERT(!work, create_work, 0x7b3, "!pstBufDrawWork");
	memset(work, 0, 0x1c);
	INIT_WORK(work, _mi_rgn_drv_dequeue_draw_work);
	draw_ops = RGN_LIST(work, 0x10);
	*(u8 **)((u8 *)work + 0x18) = head;
	INIT_LIST_HEAD(draw_ops);
	RGN_WORD(head, 0x30) = 2;

	for (i = 0; i < 4; i++) {
		u8 *buffer = pending[i];
		u8 *front = buffer ? buffer + 8 : NULL;

		bucket = RGN_LIST(head, 0x38 + 0xc * i);
		RGN_ASSERT(RGN_BYTE(bucket, 8) > head[0x37], rebuild, 0xae2,
			   "pstChPortHeadData->astFbMultiDataHead[i].u8MultiListCnt > pstChPortHeadData->u8SetMulListCnt");
		if (!RGN_BYTE(bucket, 9)) {
			if (buffer) {
				list_for_each_safe(child, child_next, RGN_LIST(buffer, 8)) {
					buffer[0x48]--;
					list_del(child);
					RGN_FREE(child);
				}
				RGN_FREE(buffer);
				pending[i] = NULL;
			}
			continue;
		}

		if (drop_old[i]) {
			list_for_each_safe(entry, next, bucket) {
				if (!_mi_rgn_drv_check_canvasinfo_empty((u32 *)entry + 4))
					_mi_rgn_drv_pre_queue_del_work((u32 *)entry + 4,
								      RGN_WORD(head, 0x2c), deferred_delete);
				list_for_each_safe(child, child_next, RGN_LIST(entry, 8)) {
					RGN_BYTE(entry, 0x48)--;
					list_del(child);
					RGN_FREE(child);
				}
				list_del(entry);
				RGN_BYTE(bucket, 8)--;
				RGN_FREE(entry);
				old_tail[i] = NULL;
			}
		}
		if (init[i]) {
			RGN_ASSERT(!front, rebuild, 0xafd, "!pstFrontBufferDescNew");
			_mi_rgn_drv_enqueue_buf_init_opt((const u32 *)(front + 8), draw_ops);
		}
		if (blit[i]) {
			RGN_ASSERT(!front, rebuild, 0xb02, "!pstFrontBufferDescNew");
			list_for_each(entry, RGN_LIST(front, 0)) {
				u32 *op;

				if (!RGN_BYTE(entry, 0x30) && front[0x40] > 1)
					continue;
				pos[0] = RGN_WORD(entry, 0x34) - RGN_WORD(front, 0x30);
				pos[1] = RGN_WORD(entry, 0x38) - RGN_WORD(front, 0x34);
				RGN_LOG(4, rebuild, "\033[1;32m[MI INFO]:%s[%d]: Layer %d, idx %d\n\033[0m",
					rebuild, 0xb0c, RGN_WORD(entry, 0x3c), i);
				RGN_ASSERT((unsigned long)front + 8 == 0, enqueue_blit, 0x782, "!pstCanvasInfoTo");
				RGN_ASSERT((unsigned long)entry + 0x10 == 0, enqueue_blit, 0x783, "!pstCanvasInfoFrom");
				op = kmalloc(0x58, GFP_KERNEL);
				mi_rgn_MemAllocCnt(op, 0x58, 1);
				RGN_ASSERT(!op, enqueue_blit, 0x788, "!pstbufOptData");
				op[2] = 2;
				memcpy(op + 4, front + 8, 0x20);
				memcpy(op + 0xc, (u8 *)entry + 0x10, 0x20);
				memcpy(op + 0x14, pos, sizeof(pos));
				RGN_LOG(4, enqueue_blit, "\033[1;32m[MI INFO]:%s[%d]: w %d h %d from addr %llx to addr %llx\n\033[0m",
					enqueue_blit, 0x78e, RGN_WORD(entry, 0x1c), RGN_WORD(entry, 0x20),
					RGN_PA(entry, 0x10), RGN_PA(op, 0x10));
				list_add_tail(RGN_LIST(op, 0), draw_ops);
			}
		}

		if (!pending[i])
			continue;
		if (!has_room[i] && old_tail[i]) {
			/* The new descriptor uses the old canvas when the list is full. */
			entry = RGN_LIST(old_tail[i], 0);
			list_for_each_safe(child, child_next, RGN_LIST(entry, 8)) {
				RGN_BYTE(entry, 0x48)--;
				list_del(child);
				RGN_FREE(child);
			}
			list_del(entry);
			RGN_BYTE(bucket, 8)--;
			RGN_FREE(entry);
			old_tail[i] = NULL;
		}
		list_add_tail(RGN_LIST(pending[i], 0), bucket);
		RGN_BYTE(bucket, 8)++;
		pending[i][0x49] = 0;
		pending[i][0x4a] = 0;
	}

	if (!synchronous) {
		queue_work_on(1, (*(struct workqueue_struct * *)((char *)mi_rgn_bss + 0x3b3c)), work);
	} else {
		list_for_each_safe(entry, next, draw_ops) {
			u32 *op = (u32 *)entry;

			switch (op[2]) {
			case 0:
				_mi_rgn_drv_init_buf(op + 4);
				RGN_LOG(4, draw, "\033[1;32m[MI INFO]:%s[%d]: Init\n\033[0m",
					draw, 0x724);
				break;
			case 1:
				_mi_rgn_drv_buf_fill(op + 4, op + 0xc, op + 0xe, op[0x10]);
				RGN_LOG(4, draw, "\033[1;32m[MI INFO]:%s[%d]: Fill\n\033[0m",
					draw, 0x72a);
				break;
			case 2:
				_mi_rgn_drv_blit_buffer(op + 4, op + 0xc, op + 0x14);
				RGN_LOG(4, draw, "\033[1;32m[MI INFO]:%s[%d]: Blit\n\033[0m",
					draw, 0x730);
				break;
			default:
				RGN_ASSERT(true, draw, 0x734, "1");
			}
			list_del(entry);
			RGN_FREE(entry);
		}
		RGN_WORD(*(u8 **)((u8 *)work + 0x18), 0x30) = 0;
		RGN_FREE(work);
	}
	RGN_LOG(4, rebuild, "\033[1;32m[MI INFO]:%s[%d]: ############################End Mod %d Chn %d Port %d############################\n\033[0m",
		rebuild, 0xb71, port[0], port[2], port[3]);
	return 0;

cleanup:
	for (i = 0; i < 4; i++) {
		if (!_mi_rgn_drv_check_canvasinfo_empty(allocated[i]))
			_mi_rgn_drv_misys_buf_del(allocated[i]);
	}
	for (i = 0; i < 4; i++) {
		if (!pending[i])
			continue;
		list_for_each_safe(child, child_next, RGN_LIST(pending[i], 8)) {
			list_del(child);
			RGN_FREE(child);
		}
		RGN_FREE(pending[i]);
		pending[i] = NULL;
	}
	return ret;
}

int _mi_rgn_drv_window_display(int *port)
{
	const char *const name = "_mi_rgn_drv_window_display";
	const char *const file = "/home/zhiyong.fan/work/alkaid/I6/develop_i6_ipc_Macaron-ALPHA023-0531/sdk/interface/src/rgn/../../../impl/rgn/mi_rgn_drv.c";
	void *head = NULL;
	u8 *base;
	struct semaphore *lock;
	int ret;

	if (!port) {
		if (MI_DEVICE_GetDebugLevel() || MI_DEVICE_IsDebugFuncMatch(name) ||
		    MI_DEVICE_IsDebugFileMatch(file))
			MI_SYS_LOG_IMPL_PrintLog("\033[1;31m<<<%s[%d] parameter pointer is null.[%s,%d]\n\033[0m",
						 name, 0xc09, name, 0xc09);
		printk("[%s][%s][%d]Case %s BUG ON!!!\n", file, name, 0xc09, "TRUE");
		BUG();
	}

	ret = _mi_rgn_drv_get_chport_list_head(port, &head);
	if (ret) {
		if (MI_DEVICE_GetDebugLevel() || MI_DEVICE_IsDebugFuncMatch(name) ||
		    MI_DEVICE_IsDebugFileMatch(file))
			MI_SYS_LOG_IMPL_PrintLog("\033[1;31m<<<%s[%d] Get ch port List fail.\n\033[0m",
						 name, 0xc0d);
		return ret;
	}

	base = head;
	lock = (struct semaphore *)(base + 0x150);
	down(lock);
	if (*(u32 *)(base + 0x30) != 1) {
		ret = _mi_rgn_drv_rebuild_frontbuffer(base, port, 1);
		if (!ret)
			base[0x35] = 1;
	}
	up(lock);
	return ret;
}

int _mi_rgn_drv_update_buf(u32 sequence, int *port)
{
	const char *const file = "/home/zhiyong.fan/work/alkaid/I6/develop_i6_ipc_Macaron-ALPHA023-0531/sdk/interface/src/rgn/../../../impl/rgn/mi_rgn_drv.c";
	const char *const name = "_mi_rgn_drv_update_buf";
	const char *const del_name = "_mi_rgn_drv_enqueue_del_work";
	void *head = NULL;
	u8 *data;
	struct list_head *list, *pos, *next;

	if (_mi_rgn_drv_get_chport_list_head(port, &head)) {
		if (MI_DEVICE_GetDebugLevel() || MI_DEVICE_IsDebugFuncMatch(name) ||
		    MI_DEVICE_IsDebugFileMatch(file))
			MI_SYS_LOG_IMPL_PrintLog("\033[1;31m<<<%s[%d] Get ch port List fail.\n\033[0m",
						 name, 0xb97);
		return 0xa0032003;
	}
	data = head;
	down((struct semaphore *)(data + 0x150));
	if (sequence <= *(u32 *)(data + 0x2c) && *(u32 *)(data + 0x30) != 2 &&
	    data[0x34] && !_mi_rgn_drv_rebuild_frontbuffer(data, port, 0)) {
		data[0x34] = 0;
		data[0x35] = 1;
	}
	list = (struct list_head *)(data + 0x16c);
	list_for_each_safe(pos, next, list) {
		u8 *item = (u8 *)pos;

		if (*(u32 *)(item + 8) >= sequence)
			break;
		list_del(pos);
		if (MI_DEVICE_GetDebugLevel() > 4 || MI_DEVICE_IsDebugFuncMatch(del_name) ||
		    MI_DEVICE_IsDebugFileMatch(file))
			MI_SYS_LOG_IMPL_PrintLog("\033[1;32m[MI INFO]:%s[%d]: pa %llx va %lx\n\033[0m",
						 del_name, 0x7e4, *(u64 *)(item + 0x10),
						 *(unsigned long *)(item + 0x18));
		if (_mi_rgn_drv_misys_buf_del((u32 *)(item + 0x10))) {
			printk("[%s][%s][%d]Case %s BUG ON!!!\n", file, del_name, 0x7e5,
			       "MI_RGN_OK != _mi_rgn_drv_misys_buf_del(&pos->stDelWorkData.stBuffer)");
			BUG();
		}
		mi_rgn_MemFreeCnt((int)pos, 1);
		kfree(pos);
	}
	up((struct semaphore *)(data + 0x150));
	return 0;
}

int _mi_rgn_drv_buf_done(u32 sequence, int *port)
{
	int local_port[4] = { port[0], port[1], port[2], port[3] };
	int index;

	switch (local_port[0]) {
	case 0:
		for (index = 0; index < 4; index++) {
			local_port[3] = index;
			_mi_rgn_drv_update_buf(sequence, local_port);
		}
		break;
	case 1:
		local_port[3] = 0;
		_mi_rgn_drv_update_buf(sequence, local_port);
		break;
	default:
		printk("[%s][%s][%d]Case %s BUG ON!!!\n",
		       "/home/zhiyong.fan/work/alkaid/I6/develop_i6_ipc_Macaron-ALPHA023-0531/sdk/interface/src/rgn/../../../impl/rgn/mi_rgn_drv.c",
		       "_mi_rgn_drv_buf_done", 0xde0, "1");
		BUG();
	}
	return 0;
}

u32 mi_rgn_drv_init_buf_work(void)
{
	(*(struct workqueue_struct * *)((char *)mi_rgn_bss + 0x3b3c)) = create_singlethread_workqueue("RGN BUF WQ");
	if (!(*(struct workqueue_struct * *)((char *)mi_rgn_bss + 0x3b3c))) {
		if (MI_DEVICE_GetDebugLevel() ||
		    MI_DEVICE_IsDebugFuncMatch("mi_rgn_drv_init_buf_work") ||
		    MI_DEVICE_IsDebugFileMatch("/home/zhiyong.fan/work/alkaid/I6/develop_i6_ipc_Macaron-ALPHA023-0531/sdk/interface/src/rgn/../../../impl/rgn/mi_rgn_drv.c"))
			MI_SYS_LOG_IMPL_PrintLog("\033[1;31m<<<%s[%d] create_singlethread_workqueue error.\n\033[0m", "mi_rgn_drv_init_buf_work", 0xf71);
		return 0xa0032008;
	}
	return 0;
}

u32 mi_rgn_DrvInit(void)
{
 int dev, port, i;
 u8 *head;
 static const u16 offsets[] = { 0, 8, 0x16c, 0x38, 0x44, 0x50, 0x5c, 0x164 };
 if (((u8 *)((char *)mi_rgn_bss + 0x3378))[0x7c8])
  return 0;
 MHAL_RGN_CoverInit();
 MHAL_RGN_GopInit();
 for (dev = 0; dev < 5; dev++) {
  for (port = 0; port < 4; port++) {
   MHAL_RGN_GopSetArgb1555AlphaVal(dev, port, 1, 0xff);
   MHAL_RGN_GopSetArgb1555AlphaVal(dev, port, 0, 0);
  }
  MHAL_RGN_GopSetColorInverseEnable(dev, 1);
 }
 memset(((u8 *)((char *)mi_rgn_bss + 0x2288)), 0, 0x1490);
 for (dev = 0; dev < 14; dev++) {
  head = ((u8 *)((char *)mi_rgn_bss + 0x2288)) + dev * 0x178;
  for (i = 0; i < 8; i++)
   INIT_LIST_HEAD((struct list_head *)(head + offsets[i]));
  head[0x37] = 1;
  *(u32 *)(head + 0x150) = 1;
  *(u32 *)(head + 0x154) = 0xdead4ead;
  *(u32 *)(head + 0x158) = 0xffffffff;
  *(u32 *)(head + 0x15c) = 0xffffffff;
  *(u32 *)(head + 0x160) = 1;
 }
 memset(((u8 *)((char *)mi_rgn_bss + 0x3718)), 0, 0x23);
 mi_rgn_drv_init_buf_work();
 ((u8 *)((char *)mi_rgn_bss + 0x3378))[0x7c8] = 1;
 return 0;
}

EXPORT_SYMBOL(mi_rgn_DrvInit);

u32 mi_rgn_drv_deinit_buf_work(void)
{
	const char *const name = "mi_rgn_drv_deinit_buf_work";
	const char *const file = "/home/zhiyong.fan/work/alkaid/I6/develop_i6_ipc_Macaron-ALPHA023-0531/sdk/interface/src/rgn/../../../impl/rgn/mi_rgn_drv.c";
	int port[4];
	int channel, index;
	int line = 0xf89;

	port[0] = 0;
	port[1] = 0;
	for (channel = 0; channel < 2; channel++) {
		port[2] = channel;
		for (index = 0; index < 4; index++) {
			port[3] = index;
			if (_mi_rgn_drv_clear_wq_and_frontbuffer(port))
				goto clear_failed;
		}
	}

	port[0] = 1;
	line = 0xf98;
	for (channel = 0; channel < 6; channel++) {
		port[2] = channel;
		port[3] = 0;
		if (_mi_rgn_drv_clear_wq_and_frontbuffer(port))
			goto clear_failed;
	}

	destroy_workqueue((*(struct workqueue_struct * *)((char *)mi_rgn_bss + 0x3b3c)));
	(*(struct workqueue_struct * *)((char *)mi_rgn_bss + 0x3b3c)) = NULL;
	return 0;

clear_failed:
	if (MI_DEVICE_GetDebugLevel() || MI_DEVICE_IsDebugFuncMatch(name) ||
	    MI_DEVICE_IsDebugFileMatch(file))
		MI_SYS_LOG_IMPL_PrintLog("\033[1;31m<<<%s[%d] _mi_rgn_drv_clear_front_buffer fail.\n\033[0m",
					 name, line);
	return 0xa0032003;
}

int mi_rgn_DrvDeinit(void)
{
 if (((u8 *)((char *)mi_rgn_bss + 0x3378))[0x7c8]) {
  MHAL_RGN_GopDeinit();
  MHAL_RGN_CoverDeinit();
  mi_rgn_drv_deinit_buf_work();
  memset(((u8 *)((char *)mi_rgn_bss + 0x2288)), 0, 0x1490);
  ((u8 *)((char *)mi_rgn_bss + 0x3378))[0x7c8] = 0;
 }
 return 0;
}

EXPORT_SYMBOL(mi_rgn_DrvDeinit);

int init_module(void)
{
	u8 *data = (u8 *)&(*(struct mutex *)((char *)&mi_rgn_data + 0x1c));
	u8 *state = ((u8 *)((char *)mi_rgn_bss + 0x2000));
	struct list_head *node = (struct list_head *)(data + 0x5c);
	struct proc_dir_entry **dir = (struct proc_dir_entry **)(data + 0x64);

	INIT_LIST_HEAD(node);
	*dir = proc_mkdir("mi_rgn", (struct proc_dir_entry *)MI_DEVICE_GetProcModuleDir());
	*(struct proc_dir_entry **)(state + 0x200) = proc_create_data("debug_level", 0640, *dir, &mi_device_number_ops, data + 0x58);
	*(struct proc_dir_entry **)(state + 0x204) = proc_create_data("debug_file", 0640, *dir, &mi_device_debug_file_ops, state);
	*(struct proc_dir_entry **)(state + 0x208) = proc_create_data("debug_func", 0640, *dir, &mi_device_debug_func_ops, state + 0x100);
	*(struct proc_dir_entry **)(state + 0x20c) = proc_create_data("module_version_file", 0640, *dir, &mi_device_version_ops, "Sigmastar Module version: project_commit.e95b2e40 sdk_commit.7b7bb9706 build_time.20200730093937");
	MI_COMMON_Print("module [%s] init\n", "rgn");
	return MI_DEVICE_Register((struct mi_device *)node);
}

void cleanup_module(void)
{
	u8 *state = ((u8 *)((char *)mi_rgn_bss + 0x2000));
	u8 *data = (u8 *)&(*(struct mutex *)((char *)&mi_rgn_data + 0x1c));

	proc_remove(*(struct proc_dir_entry **)(state + 0x200));
	proc_remove(*(struct proc_dir_entry **)(state + 0x204));
	proc_remove(*(struct proc_dir_entry **)(state + 0x208));
	proc_remove(*(struct proc_dir_entry **)(state + 0x20c));
	proc_remove(*(struct proc_dir_entry **)(data + 0x64));
	MI_DEVICE_Unregister((struct mi_device *)(data + 0x5c));
}

module_param_string(debug_func, (char *)mi_rgn_bss + 0x2100, 256, 0644);
module_param_string(debug_file, (char *)mi_rgn_bss + 0x2000, 256, 0644);
module_param_named(debug_level, mi_rgn_data.debug_level, uint, 0644);

MODULE_LICENSE("GPL v2");
MODULE_AUTHOR("malloc.peng@sigmastar.com.cn");
