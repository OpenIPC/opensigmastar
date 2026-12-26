// SPDX-License-Identifier: GPL-2.0
/*
 * mi_sensor.ko for SigmaStar infinity6 (SSC323, SSC325), rebuilt from SigmaStar's
 * 4.9.84 module. Builds against OpenIPC's sigmastar-infinity6 kernel with
 * infinity6-ssc009a.config.
 *
 * "Stock" in the comments means SigmaStar's binary. "Vendor bug" comments mark
 * its faults; docs/infinity6-vendor-bugs.md lists them.
 *
 * Struct and field names are inferred from use. Unused members are unknown.
 */
#include <linux/bug.h>
#include <linux/kernel.h>
#include <linux/module.h>
#include <linux/moduleparam.h>
#include <linux/mutex.h>
#include <linux/proc_fs.h>
#include <linux/string.h>
#include <linux/uaccess.h>
#include <linux/vmalloc.h>

#include "mi_common.h"

#define MI_SNR_SRC "/home/zhiyong.fan/work/alkaid/I6/develop_i6_ipc_Macaron-ALPHA023-0531/sdk/interface/src/sensor/../../../impl/sensor/mi_sensor_impl.c"

#define MI_ERR_SNR_NOT_ENABLED		((int)0xa01b2001)
#define MI_ERR_SNR_ILLEGAL_PARAM	((int)0xa01b2003)
#define MI_ERR_SNR_NULL_PTR		((int)0xa01b2006)
#define MI_ERR_SNR_BAD_PADID		((int)0xa01b2008)
#define MI_ERR_SNR_FAIL			((int)0xa01b201f)

#define MI_SNR_PADS		4
#define MI_SNR_PLANES		2
#define MI_SNR_IOCTLS		16
#define MI_DEBUG_FILTER_LEN	256

/* ioctl numbers of /dev/mi_sensor, type 'i' */
#define MI_SNR_IOCTL_ENABLE		0x40046900
#define MI_SNR_IOCTL_DISABLE		0x40046901
#define MI_SNR_IOCTL_GET_PADINFO	0xc0346902
#define MI_SNR_IOCTL_GET_PLANEINFO	0xc0406903
#define MI_SNR_IOCTL_GET_FPS		0xc0086904
#define MI_SNR_IOCTL_SET_FPS		0x40086905
#define MI_SNR_IOCTL_GET_BT656SRC	0xc00c6906
#define MI_SNR_IOCTL_QUERY_RESCOUNT	0xc0086907
#define MI_SNR_IOCTL_GET_RES		0xc03c6908
#define MI_SNR_IOCTL_GET_CURRES		0xc03c6909
#define MI_SNR_IOCTL_SET_RES		0x4008690a
#define MI_SNR_IOCTL_SET_ORIEN		0x4008690b
#define MI_SNR_IOCTL_GET_ORIEN		0xc008690c
#define MI_SNR_IOCTL_SET_PLANEMODE	0x4008690d
#define MI_SNR_IOCTL_GET_PLANEMODE	0xc008690e
#define MI_SNR_IOCTL_CUSTFUNCTION	0xc014690f

struct mi_snr_rect {
	u16 x, y, w, h;
};

struct mi_snr_size {
	u16 w, h;
};

/*
 * The text members in these four structs are why stock guards the stack of the
 * functions that keep one as a local.
 */

/* One sensor mode, 0x34 bytes. */
struct mi_snr_res {
	struct mi_snr_rect crop;
	struct mi_snr_size out;
	u32 max_fps;
	u32 min_fps;
	char desc[32];
};

/* One plane of a pad, 0x38 bytes. */
struct mi_snr_plane_info {
	u32 plane_id;
	char sensor_name[32];
	struct mi_snr_rect crop;
	u32 bayer_id;
	u32 pix_precision;
	u32 hdr_src;
};

/* What MHal_SNR_GetRes and GetCurRes fill, 0x40 bytes. */
struct mhal_snr_res {
	u32 crop_w, crop_h;
	u32 max_fps, min_fps;
	u32 crop_x, crop_y;
	u32 out_w, out_h;
	char desc[32];
};

/* What MHal_SNR_GetPlaneInfo fills, 0x38 bytes. */
struct mhal_snr_plane_info {
	struct mi_snr_rect crop;
	u32 pixel_format;
	u32 pix_precision;
	u32 plane_id;
	u32 hdr_src;
	char sensor_name[32];
};

struct mi_snr_plane {
	struct mi_snr_plane_info info;
	u32 src_type;			/* BT656 source type */
};

/* Cached state of one sensor pad, 0xf0 bytes. */
struct mi_snr_pad {
	u8 enabled;
	u32 fps;						/* 0x04 */
	struct mi_snr_plane plane[MI_SNR_PLANES];		/* 0x08 */
	u32 pad_info[12];					/* 0x80 */
	u32 res_count;						/* 0xb0 */
	struct mi_snr_res cur_res;				/* 0xb4 */
	u8 cur_res_idx;						/* 0xe8 */
	u8 res_idx;
	u8 mirror;
	u8 flip;
	u8 plane_mode;						/* 0xec */
};

/* The dispatcher in mi_common passes four words. */
struct mi_ioctl_ctx {
	const char *name;
	unsigned long one;
	struct mutex *unlock;		/* unlocked by the caller if set */
	struct mi_file *file;
};

/* /proc command callbacks get a two word handle: the print function first. */
typedef void (*mi_print_fn)(void *self, u32 arg, const char *fmt, ...);

/* mi_sys.ko */
extern void MI_SYS_LOG_IMPL_PrintLog(const char *fmt, ...);
extern int MI_COMMON_Print(const char *fmt, ...);
extern struct proc_dir_entry *MI_COMMON_RealGetSelfDir(struct proc_dir_entry *dir);
extern void *mi_sys_RegisterDev(void *dev_info, void *arg1, void *proc_ops,
				struct proc_dir_entry *dir);
extern int mi_sys_RegistCommand(const char *name, u32 argc, void *handler,
				void *handle);
extern int mi_sys_UnRegisterDev(void *handle);

/* mhal.ko */
extern int MHal_SNR_SensorEnable(u32 pad);
extern int MHal_SNR_SensorDisable(u32 pad);
extern int MHal_SNR_GetInfo(u32 pad, u32 *info);
extern int MHal_SNR_GetPlaneInfo(u32 pad, u32 plane_id,
				 struct mhal_snr_plane_info *info);
extern int MHal_SNR_GetBT656SrcType(u32 pad, u32 plane_id, u32 *src_type);
extern int MHal_SNR_GetFPS(u32 pad, u32 *fps);
extern int MHal_SNR_SetFPS(u32 pad, u32 fps);
extern int MHal_SNR_QueryResCount(u32 pad, u32 *count);
extern int MHal_SNR_GetRes(u32 pad, u8 res_idx, struct mhal_snr_res *info);
extern int MHal_SNR_GetCurRes(u32 pad, u8 *res_idx, struct mhal_snr_res *info);
extern int MHal_SNR_SetRes(u32 pad, u8 res_idx);
extern int MHal_SNR_GetOrien(u32 pad, u8 *mirror, u8 *flip);
extern int MHal_SNR_SetOrien(u32 pad, u8 mirror, u8 flip);
extern int MHal_SNR_SetPlaneMode(u32 pad, u8 plane_mode);
extern int MHal_SNR_CustFunction(u32 pad, u32 cmd_id, void *data);

/* Module state. The initialised objects are one block in the stock .data. */
static DEFINE_MUTEX(mi_snr_mutex);
static mi_ioctl_fn mi_snr_ioctls[MI_SNR_IOCTLS];
static unsigned int debug_level = 2;

static char debug_file[MI_DEBUG_FILTER_LEN];
static char debug_func[MI_DEBUG_FILTER_LEN];
static struct proc_dir_entry *proc_debug_level;
static struct proc_dir_entry *proc_debug_file;
static struct proc_dir_entry *proc_debug_func;
static struct proc_dir_entry *proc_version;
static struct mi_snr_pad pads[MI_SNR_PADS];
/* Vendor bug, fixed: the count wrapped when the device was opened 256 times. */
static u32 init_count;
void *hSnrSYShandle;

module_param_string(debug_func, debug_func, sizeof(debug_func), 0644);
module_param_string(debug_file, debug_file, sizeof(debug_file), 0644);
module_param(debug_level, uint, 0644);

/* Debug output */

noinline u32 MI_DEVICE_GetDebugLevel(void)
{
	return debug_level;
}

/* True if the base name of path occurs in the debug_file filter. */
noinline bool MI_DEVICE_IsDebugFileMatch(const char *path)
{
	const char *base;

	if (!debug_file[0])
		return false;
	base = strrchr(path, '/');
	if (base)
		path = base + 1;
	return strstr(debug_file, path);
}

noinline bool MI_DEVICE_IsDebugFuncMatch(const char *func)
{
	if (!debug_func[0])
		return false;
	return strstr(debug_func, func);
}

#define SNR_LOG(enabled, line, fmt, ...)				\
	do {								\
		if ((enabled) ||					\
		    MI_DEVICE_IsDebugFuncMatch(__func__) ||		\
		    MI_DEVICE_IsDebugFileMatch(MI_SNR_SRC))		\
			MI_SYS_LOG_IMPL_PrintLog(fmt, __func__, line,	\
						 ##__VA_ARGS__);	\
	} while (0)
#define SNR_ERR(line, ...)	SNR_LOG(MI_DEVICE_GetDebugLevel() != 0, line, __VA_ARGS__)
#define SNR_WRN(line, ...)	SNR_LOG(MI_DEVICE_GetDebugLevel() > 1, line, __VA_ARGS__)
#define SNR_DBG(line, ...)	SNR_LOG(MI_DEVICE_GetDebugLevel() > 3, line, __VA_ARGS__)
#define SNR_INFO(line, ...)	SNR_LOG(MI_DEVICE_GetDebugLevel() > 4, line, __VA_ARGS__)

#define SNR_ASSERT_PRINT(print, line)					\
	do {								\
		if (!(print)) {						\
			printk("[%s][%s][%d]Case %s BUG ON!!!\n",	\
			       MI_SNR_SRC, __func__, line,		\
			       "handle.OnPrintOut == NULL");		\
			BUG();						\
		}							\
	} while (0)

u32 MI_DEVICE_GetDebugLevel(void);
struct mi_device *MI_DEVICE_Instance(void);
struct proc_dir_entry *MI_DEVICE_GetSelfDir(void);
mi_ioctl_fn MI_DEVICE_WrapperFunction(u32 cmd);
int _MI_SNR_TransSnrPadIdToMhal(u32 pad_id);
int _MI_SNR_TransMhalPixelToBayerId(u32 pixel_format);
int MI_SNR_IMPL_Enable(u32 pad_id);
int MI_SNR_IMPL_Disable(u32 pad_id);
int MI_SNR_IMPL_GetPadInfo(u32 pad_id, u32 *out);
int MI_SNR_IMPL_GetPlaneInfo(u32 pad_id, u32 plane_id,
			     struct mi_snr_plane_info *info);
int MI_SNR_IMPL_GetFps(u32 pad_id, u32 *out);
int MI_SNR_IMPL_SetFps(u32 pad_id, u32 fps);
int MI_SNR_IMPL_GetBT656SrcType(u32 pad_id, u32 plane_id, void *src_type);
int MI_SNR_IMPL_QueryResCount(u32 pad_id, u32 *out);
int MI_SNR_IMPL_GetRes(u32 pad_id, u8 res_idx, struct mi_snr_res *res);
int MI_SNR_IMPL_GetCurRes(u32 pad_id, u8 *res_idx, struct mi_snr_res *res);
int MI_SNR_IMPL_SetRes(u32 pad_id, u8 res_idx);
int MI_SNR_IMPL_SetOrien(u32 pad_id, u8 mirror, u8 flip);
int MI_SNR_IMPL_GetOrien(u32 pad_id, u8 *mirror_out, u8 *flip_out);
int MI_SNR_IMPL_SetPlaneMode(u32 pad_id, u8 plane_mode);
int MI_SNR_IMPL_GetPlaneMode(u32 pad_id, u8 *mode);
int MI_SNR_IMPL_CustFunction(u32 pad_id, u32 cmd_id, u32 data_size, void __user *data, u32 dir);
int MI_SNR_IMPL_DeInit(void);
static int _MI_SNR_ProcSetMirrorFlip(mi_print_fn on_print_out, u32 arg, u32 arg2, u32 arg3, char **argv);
static int _MI_SNR_ProcOnHelp(mi_print_fn on_print_out, u32 arg);
static int _MI_SNR_ProcSetFps(mi_print_fn on_print_out, u32 arg, u32 arg2, u32 arg3, char **argv);
static int _MI_SNR_ProcOnDumpPlaneAttr(mi_print_fn on_print_out, u32 arg);
static int _MI_SNR_ProcOnDumpPadAttr(mi_print_fn on_print_out, u32 arg);
int MI_SNR_IMPL_Init(void);

/*
 * Ids 0..3 map to themselves. Id 3 returns silently; larger ids log an error
 * and also return 3.
 */
int _MI_SNR_TransSnrPadIdToMhal(u32 pad_id)
{
	switch (pad_id) {
	case 0:
		return 0;
	case 1:
		return 1;
	case 2:
		return 2;
	default:
		SNR_ERR(0x80, "\033[1;31m[MI ERR ]: %s[%d]: SNR padid %d >= %d, use default set\n\033[0m",
						 pad_id, 3);
		/* fall through */
	case 3:
		return 3;
	}
}

/* MHal pixel formats 0x24..0x2f map to bayer ids 0..11; anything else is 0. */
int _MI_SNR_TransMhalPixelToBayerId(u32 pixel_format)
{
	switch (pixel_format) {
	case 0x24:
		return 0;
	case 0x25:
		return 1;
	case 0x26:
		return 2;
	case 0x27:
		return 3;
	case 0x28:
		return 4;
	case 0x29:
		return 5;
	case 0x2a:
		return 6;
	case 0x2b:
		return 7;
	case 0x2c:
		return 8;
	case 0x2d:
		return 9;
	case 0x2e:
		return 10;
	case 0x2f:
		return 11;
	default:
		SNR_ERR(0xb5, "\033[1;31m[MI ERR ]: %s[%d]: SNR mhalPixelFormat %d err not bayer\n\033[0m", pixel_format);
		return 0;
	}
}

/* Returns 0 on success, 0xa01b201f when MHal fails. */
int MI_SNR_IMPL_Enable(u32 pad_id)
{
	int pad;

	pad = _MI_SNR_TransSnrPadIdToMhal(pad_id);
	SNR_DBG(0xc3, "\033[1;36m>>>%s[%d] \nPadId %d\n\033[0m", pad_id);

	if (MHal_SNR_SensorEnable(pad)) {
		SNR_ERR(0xcd, "\033[1;31m<<<%s[%d] SNR pad %d enable fail\n\033[0m", pad_id);
		return MI_ERR_SNR_FAIL;
	}

	pads[pad].enabled = 1;

	SNR_DBG(0xd2, "\033[1;36m<<<%s[%d] \n\033[0m");
	return 0;
}

/* Returns 0 on success or when the pad was not enabled, 0xa01b201f when MHal
 * fails. */
int MI_SNR_IMPL_Disable(u32 pad_id)
{
	int pad;

	pad = _MI_SNR_TransSnrPadIdToMhal(pad_id);
	SNR_DBG(0xdb, "\033[1;36m>>>%s[%d] \nPadId %d\n\033[0m", pad_id);

	if (pads[pad].enabled == 1) {
		if (MHal_SNR_SensorDisable(pad)) {
			SNR_ERR(0xe1, "\033[1;31m<<<%s[%d] SNR pad %d disable fail\n\033[0m", pad_id);
			return MI_ERR_SNR_FAIL;
		}
		pads[pad].enabled = 0;
	} else {
		SNR_ERR(0xe8, "\033[1;31m<<<%s[%d] PadId %d, not enable\n\033[0m", pad);
	}

	SNR_DBG(0xeb, "\033[1;36m<<<%s[%d] \n\033[0m");
	return 0;
}

/*
 * out is 0x30 bytes. Only its first three words are filled here (plane count,
 * interface mode, HDR mode, going by the log format); the other words are left
 * as the caller passed them, and all twelve are copied to the pad state.
 *
 * Returns 0 on success, 0xa01b2006 when out is NULL, 0xa01b201f when MHal
 * fails.
 */
int MI_SNR_IMPL_GetPadInfo(u32 pad_id, u32 *out)
{
	u32 info[12];
	u32 *saved;
	int pad;
	int i;

	pad = _MI_SNR_TransSnrPadIdToMhal(pad_id);
	memset(info, 0, sizeof(info));
	SNR_DBG(0xf7, "\033[1;36m>>>%s[%d] \nPadId %d\n\033[0m", pad);

	if (!out) {
		SNR_ERR(0xf9, "\033[1;31m[MI ERR ]: %s[%d]: NULL pointer!!!\n\033[0m");
		return MI_ERR_SNR_NULL_PTR;
	}

	if (MHal_SNR_GetInfo(pad, info)) {
		SNR_ERR(0xfd, "\033[1;31m<<<%s[%d] SNR pad %d GetPadInfo fail\n\033[0m", pad);
		return MI_ERR_SNR_FAIL;
	}

	out[2] = info[1];
	out[1] = info[0];
	out[0] = info[2];

	saved = pads[pad].pad_info;
	for (i = 0; i < 12; i += 2) {
		u32 lo = out[i];
		u32 hi = out[i + 1];

		saved[i] = lo;
		saved[i + 1] = hi;
	}

	SNR_DBG(0x107, "\033[1;36m<<<%s[%d] \npad %d, hdrmode %d, intfmode %d, planecount %d\n\033[0m", pad, out[2], out[1], out[0]);
	return 0;
}

/*
 * The output is 0x38 bytes: +0x00 plane id, +0x04 sensor name (32 bytes),
 * +0x24 capture rectangle (four u16), +0x2c bayer id, +0x30 pixel precision,
 * +0x34 HDR source.
 *
 * Returns 0 on success, 0xa01b2006 when info is NULL, 0xa01b201f on a bad
 * plane or a MHal failure.
 */
int MI_SNR_IMPL_GetPlaneInfo(u32 pad_id, u32 plane_id,
			     struct mi_snr_plane_info *info)
{
	struct mhal_snr_plane_info mhal_info;
	int pad;

	pad = _MI_SNR_TransSnrPadIdToMhal(pad_id);
	memset(&mhal_info, 0, sizeof(mhal_info));
	SNR_DBG(0x113, "\033[1;36m>>>%s[%d] \nPadId %d, planeid %d \n\033[0m", pad, plane_id);

	if (!info) {
		SNR_ERR(0x115, "\033[1;31m[MI ERR ]: %s[%d]: NULL pointer!!!\n\033[0m");
		return MI_ERR_SNR_NULL_PTR;
	}

	if (plane_id > 1) {
		SNR_ERR(0x119, "\033[1;31m[MI ERR ]: %s[%d]: planeid %d > max %d\n\033[0m", plane_id, 2);
		return MI_ERR_SNR_FAIL;
	}

	if (MHal_SNR_GetPlaneInfo(pad, plane_id, &mhal_info)) {
		SNR_ERR(0x121, "\033[1;31m<<<%s[%d] SNR pad %d planeid %d GetPlaneInfo fail\n\033[0m", pad, plane_id);
		return MI_ERR_SNR_FAIL;
	}

	info->bayer_id = _MI_SNR_TransMhalPixelToBayerId(mhal_info.pixel_format);
	info->pix_precision = mhal_info.pix_precision;
	memcpy(info->sensor_name, mhal_info.sensor_name, sizeof(info->sensor_name));
	info->plane_id = mhal_info.plane_id;
	info->crop = mhal_info.crop;
	info->hdr_src = mhal_info.hdr_src;

	pads[pad].plane[plane_id].info = *info;

	SNR_DBG(0x12f, "\033[1;36m<<<%s[%d] \npad %d, plane %d, bayerid %d, pixprec %d, sensorname %s, planeid %d,HDRsrc %d, caprect(%d,%d,%d,%d)\033[0m", pad, plane_id,
					 info->bayer_id, info->pix_precision,
					 info->sensor_name, info->plane_id,
					 info->hdr_src, info->crop.x, info->crop.y,
					 info->crop.w, info->crop.h);
	return 0;
}

/* Returns 0 on success, 0xa01b2006 when out is NULL, 0xa01b201f when MHal
 * fails. */
int MI_SNR_IMPL_GetFps(u32 pad_id, u32 *out)
{
	u32 fps = 0;
	int pad;

	pad = _MI_SNR_TransSnrPadIdToMhal(pad_id);
	SNR_DBG(0x139, "\033[1;36m>>>%s[%d] \nPadId %d\n\033[0m", pad_id);

	if (!out) {
		SNR_ERR(0x13b, "\033[1;31m[MI ERR ]: %s[%d]: NULL pointer!!!\n\033[0m");
		return MI_ERR_SNR_NULL_PTR;
	}

	/* MHal gets pad_id, not the translated pad as in Enable, Disable and
	 * GetPadInfo. It refuses ids above 3, so those fail here. */
	if (MHal_SNR_GetFPS(pad_id, &fps)) {
		SNR_ERR(0x13f, "\033[1;31m<<<%s[%d] SNR pad %d GetFps fail\n\033[0m", pad);
		return MI_ERR_SNR_FAIL;
	}

	*out = fps;
	pads[pad].fps = fps;

	/* Log text only: "Pad %d" receives fps and "getfps %d" has * no argument. */
	SNR_DBG(0x146, "\033[1;36m<<<%s[%d] \nPad %d, getfps %d\n\033[0m", fps);
	return 0;
}

/* Returns 0 on success, 0xa01b201f when MHal fails. */
int MI_SNR_IMPL_SetFps(u32 pad_id, u32 fps)
{
	int pad;

	pad = _MI_SNR_TransSnrPadIdToMhal(pad_id);
	SNR_DBG(0x14f, "\033[1;36m>>>%s[%d] \nPadId %d, fps %d\n\033[0m", pad_id, fps);

	/* MHal gets pad_id, not the translated pad as in Enable, Disable and
	 * GetPadInfo. It refuses ids above 3, so those fail here. */
	if (MHal_SNR_SetFPS(pad_id, fps)) {
		SNR_ERR(0x153, "\033[1;31m<<<%s[%d] SNR pad %d SetFps fail\n\033[0m", pad);
		return MI_ERR_SNR_FAIL;
	}

	pads[pad].fps = fps;

	SNR_DBG(0x158, "\033[1;36m<<<%s[%d] \n\033[0m");
	return 0;
}

/* Returns 0 on success, 0xa01b2006 when src_type is NULL, 0xa01b201f on a bad
 * plane or a MHal failure. */
int MI_SNR_IMPL_GetBT656SrcType(u32 pad_id, u32 plane_id, void *src_type)
{
	int pad;
	int ret;
	u32 type;

	pad = _MI_SNR_TransSnrPadIdToMhal(pad_id);
	type = 6;
	SNR_DBG(0x164, "\033[1;36m>>>%s[%d] \nPadId %d,PlaneId %d\n\033[0m", pad_id, plane_id);

	if (!src_type) {
		SNR_ERR(0x166, "\033[1;31m[MI ERR ]: %s[%d]: NULL pointer!!!\n\033[0m");
		return MI_ERR_SNR_NULL_PTR;
	}

	if (plane_id > 1) {
		SNR_ERR(0x16a, "\033[1;31m[MI ERR ]: %s[%d]: planeid %d > max %d\n\033[0m", plane_id, 2);
		return MI_ERR_SNR_FAIL;
	}

	ret = MHal_SNR_GetBT656SrcType(pad, plane_id, &type);
	if (ret != 0) {
		SNR_ERR(0x172, "\033[1;31m<<<%s[%d] SNR pad %d plane %d GetBt656SrcType fail\n\033[0m", pad, plane_id);
		return MI_ERR_SNR_FAIL;
	}

	*(u32 *)src_type = type;
	pads[pad].plane[plane_id].src_type = type;

	SNR_DBG(0x178, "\033[1;36m<<<%s[%d] \nPad %d, Plane %d, srctype %d\n\033[0m", pad_id, plane_id, *(u32 *)src_type);
	return 0;
}

/* Returns 0 on success, 0xa01b2006 when out is NULL, 0xa01b201f when MHal
 * fails. */
int MI_SNR_IMPL_QueryResCount(u32 pad_id, u32 *out)
{
	int pad;
	u32 count;

	pad = _MI_SNR_TransSnrPadIdToMhal(pad_id);
	count = 0;
	SNR_DBG(0x183, "\033[1;36m>>>%s[%d] \nPadId %d\n\033[0m", pad_id);

	if (!out) {
		SNR_ERR(0x185, "\033[1;31m[MI ERR ]: %s[%d]: NULL pointer!!!\n\033[0m");
		return MI_ERR_SNR_NULL_PTR;
	}

	if (MHal_SNR_QueryResCount(pad, &count)) {
		SNR_ERR(0x188, "\033[1;31m<<<%s[%d] SNR pad %d query res count fail\n\033[0m", pad);
		return MI_ERR_SNR_FAIL;
	}

	*out = count;
	pads[pad].res_count = count;

	SNR_DBG(0x18f, "\033[1;36m<<<%s[%d] \nPad %d, ResCount %d\n\033[0m", pad_id, count);
	return 0;
}

/*
 * Returns 0 on success, 0xa01b2006 when res is NULL, 0xa01b201f when MHal
 * fails. MHal fills 0x40 bytes of words; res receives 0x34 bytes, laid out as
 * in MI_SNR_IMPL_GetCurRes. No per-pad state is updated.
 */
int MI_SNR_IMPL_GetRes(u32 pad_id, u8 res_idx, struct mi_snr_res *res)
{
	int pad;
	struct mhal_snr_res info;

	pad = _MI_SNR_TransSnrPadIdToMhal(pad_id);
	memset(&info, 0, sizeof(info));
	SNR_DBG(0x199, "\033[1;36m>>>%s[%d] \nPadId %d, ResIndex %d\n\033[0m", pad_id, res_idx);

	if (!res) {
		SNR_ERR(0x19b, "\033[1;31m[MI ERR ]: %s[%d]: NULL pointer!!!\n\033[0m");
		return MI_ERR_SNR_NULL_PTR;
	}

	if (MHal_SNR_GetRes(pad, res_idx, &info)) {
		SNR_ERR(0x19f, "\033[1;31m<<<%s[%d] SNR pad %d residx %d, getRes fail\n\033[0m", pad, res_idx);
		return MI_ERR_SNR_FAIL;
	}

	res->crop.x = info.crop_x;
	res->crop.y = info.crop_y;
	res->crop.w = info.crop_w;
	res->crop.h = info.crop_h;
	res->out.w = info.out_w;
	res->out.h = info.out_h;
	res->max_fps = info.max_fps;
	res->min_fps = info.min_fps;
	memcpy(res->desc, info.desc, sizeof(res->desc));

	SNR_DBG(0x1af, "\033[1;36m<<<%s[%d] \nPad %d, ResIndex %d, ResCrop(%d,%d,%d,%d), ResOutputsize(%d,%d), maxfps %d, minfps %d, ResDec %s\n\033[0m", pad_id, res_idx,
					 res->crop.x, res->crop.y,
					 res->crop.w, res->crop.h,
					 res->out.w, res->out.h,
					 res->max_fps, res->min_fps,
					 res->desc);
	return 0;
}

/*
 * Returns 0 on success, 0xa01b2006 when res is NULL, 0xa01b201f when MHal
 * fails. MHal fills 0x40 bytes of words; res receives 0x34 bytes: six u16
 * (crop x4, output size x2), two u32 (max and min fps) and a 32-byte name.
 * res_idx is written without a NULL check; the only caller never passes NULL.
 */
int MI_SNR_IMPL_GetCurRes(u32 pad_id, u8 *res_idx, struct mi_snr_res *res)
{
	int pad;
	u8 idx;
	struct mhal_snr_res info;
	struct mi_snr_pad *state;

	pad = _MI_SNR_TransSnrPadIdToMhal(pad_id);
	idx = 0;
	memset(&info, 0, sizeof(info));
	SNR_DBG(0x1bb, "\033[1;36m>>>%s[%d] \nPadId %d\n\033[0m", pad_id);

	if (!res) {
		SNR_ERR(0x1bd, "\033[1;31m[MI ERR ]: %s[%d]: NULL pointer!!!\n\033[0m");
		return MI_ERR_SNR_NULL_PTR;
	}

	if (MHal_SNR_GetCurRes(pad, &idx, &info)) {
		SNR_ERR(0x1c1, "\033[1;31m<<<%s[%d] SNR pad %d GetCurRes fail\n\033[0m", pad);
		return MI_ERR_SNR_FAIL;
	}

	*res_idx = idx;
	res->crop.x = info.crop_x;
	res->crop.y = info.crop_y;
	res->crop.w = info.crop_w;
	res->crop.h = info.crop_h;
	res->out.w = info.out_w;
	res->out.h = info.out_h;
	res->max_fps = info.max_fps;
	res->min_fps = info.min_fps;
	memcpy(res->desc, info.desc, sizeof(res->desc));

	state = &pads[pad];
	state->cur_res_idx = idx;
	state->cur_res = *res;

	SNR_DBG(0x1d5, "\033[1;36m<<<%s[%d] \nPad %d, CurResIndex %d, CurResCrop(%d,%d,%d,%d), CurResOutputsize(%d,%d), maxfps %d, minfps %d, ResDec %s\n\033[0m", pad_id, idx,
					 res->crop.x, res->crop.y,
					 res->crop.w, res->crop.h,
					 res->out.w, res->out.h,
					 res->max_fps, res->min_fps,
					 res->desc);
	return 0;
}

/* Returns 0 on success, 0xa01b201f on a MHal failure. */
int MI_SNR_IMPL_SetRes(u32 pad_id, u8 res_idx)
{
	int pad;
	int ret;

	pad = _MI_SNR_TransSnrPadIdToMhal(pad_id);
	SNR_DBG(0x1df, "\033[1;36m>>>%s[%d] \nPadId %d, ResIndex %d\n\033[0m", pad_id, res_idx);

	ret = MHal_SNR_SetRes(pad, res_idx);
	if (ret != 0) {
		SNR_ERR(0x1e3, "\033[1;31m<<<%s[%d] SNR pad %d index %d setRes fail\n\033[0m", pad, res_idx);
		return MI_ERR_SNR_FAIL;
	}

	pads[pad].res_idx = res_idx;

	SNR_DBG(0x1e8, "\033[1;36m<<<%s[%d] \n\033[0m");
	return 0;
}

/* Returns 0 on success, 0xa01b201f on a MHal failure. */
int MI_SNR_IMPL_SetOrien(u32 pad_id, u8 mirror, u8 flip)
{
	int pad;
	int ret;

	pad = _MI_SNR_TransSnrPadIdToMhal(pad_id);
	SNR_DBG(0x1f2, "\033[1;36m>>>%s[%d] \nPadId %d, bMirror %d, bFlip %d\n\033[0m", pad_id, mirror, flip);

	ret = MHal_SNR_SetOrien(pad, mirror, flip);
	if (ret != 0) {
		SNR_ERR(0x1f6, "\033[1;31m<<<%s[%d] SNR pad %d mirror %d, flip %d, setorien fail\n\033[0m", pad, mirror, flip);
		return MI_ERR_SNR_FAIL;
	}

	pads[pad].mirror = mirror;
	pads[pad].flip = flip;

	SNR_DBG(0x1fd, "\033[1;36m<<<%s[%d] \n\033[0m");
	return 0;
}

/* Returns 0 on success, 0xa01b2006 when either output is NULL, 0xa01b201f on a
 * MHal failure. */
int MI_SNR_IMPL_GetOrien(u32 pad_id, u8 *mirror_out, u8 *flip_out)
{
	int pad;
	int ret;
	u8 mirror;
	u8 flip;

	pad = _MI_SNR_TransSnrPadIdToMhal(pad_id);
	mirror = 0;
	flip = 0;
	SNR_DBG(0x209, "\033[1;36m>>>%s[%d] \nPadId %d\n\033[0m", pad);

	if (!mirror_out) {
		SNR_ERR(0x20b, "\033[1;31m[MI ERR ]: %s[%d]: NULL pointer!!!\n\033[0m");
		return MI_ERR_SNR_NULL_PTR;
	}

	if (!flip_out) {
		SNR_ERR(0x20c, "\033[1;31m[MI ERR ]: %s[%d]: NULL pointer!!!\n\033[0m");
		return MI_ERR_SNR_NULL_PTR;
	}

	ret = MHal_SNR_GetOrien(pad, &mirror, &flip);
	if (ret != 0) {
		SNR_ERR(0x210, "\033[1;31m<<<%s[%d] SNR pad %d getorien fail\n\033[0m", pad);
		return MI_ERR_SNR_FAIL;
	}

	*mirror_out = mirror;
	*flip_out = flip;
	pads[pad].mirror = mirror;
	pads[pad].flip = flip;

	SNR_DBG(0x219, "\033[1;36m<<<%s[%d] \npad %d, bmirror %d, bFlip %d\n\033[0m", pad, mirror, flip);
	return 0;
}

/* Returns 0 on success, 0xa01b201f on a MHal failure. */
int MI_SNR_IMPL_SetPlaneMode(u32 pad_id, u8 plane_mode)
{
	int pad;
	int ret;

	pad = _MI_SNR_TransSnrPadIdToMhal(pad_id);
	SNR_DBG(0x223, "\033[1;36m>>>%s[%d] \nPadId %d, enable %d\n\033[0m", pad, plane_mode);

	ret = MHal_SNR_SetPlaneMode(pad, plane_mode);
	if (ret != 0) {
		SNR_ERR(0x227, "\033[1;31m<<<%s[%d] SNR pad %d benable %d, setplanemode faile\n\033[0m", pad, plane_mode);
		return MI_ERR_SNR_FAIL;
	}

	pads[pad].plane_mode = plane_mode;

	SNR_DBG(0x22d, "\033[1;36m<<<%s[%d] \n\033[0m");
	return 0;
}

/* Returns 0 on success, 0xa01b2006 when mode is NULL. */
int MI_SNR_IMPL_GetPlaneMode(u32 pad_id, u8 *mode)
{
	int pad;

	pad = _MI_SNR_TransSnrPadIdToMhal(pad_id);
	SNR_DBG(0x237, "\033[1;36m>>>%s[%d] \nPadId %d\n\033[0m", pad);

	if (!mode) {
		SNR_ERR(0x238, "\033[1;31m[MI ERR ]: %s[%d]: NULL pointer!!!\n\033[0m");
		return MI_ERR_SNR_NULL_PTR;
	}

	*mode = pads[pad].plane_mode;

	/* Log text only: the format has four conversions (%s, %d, * %d, %d) but only three values are passed. The "padid" slot * receives *mode, the last slot reads whatever is on the stack. */
	SNR_DBG(0x23b, "\033[1;36m<<<%s[%d] \npadid %d, get planemode %d\n\033[0m", *mode);
	return 0;
}

/*
 * Copies data_size bytes of user data into a vmalloc buffer, hands it to
 * MHal_SNR_CustFunction, and when dir is 1 copies the buffer back to user
 * space.
 *
 * Returns 0 on success, 0xa01b2006 when data is NULL, and 1 when a user copy
 * or the MHal call fails.
 *
 * Vendor bugs, fixed:
 *  - dir > 1 was logged as an error and 0xa01b2003 remembered as the return
 *    value, but the function carried on and executed the command anyway.
 *  - Every path that returns 1 leaked the vmalloc buffer, and the vmalloc
 *    result was never checked for NULL. A size of 0 still passes NULL on, as
 *    there may be commands without data.
 *
 * The sensor driver is not told data_size, so it can run past a buffer that is
 * shorter than the command needs.
 *
 * Uncertain: the meaning of dir values 0 and 1 is inferred only from the
 * copy-back on 1 and the "edir ... > max 1" message.
 */
int MI_SNR_IMPL_CustFunction(u32 pad_id, u32 cmd_id, u32 data_size,
			     void __user *data, u32 dir)
{
	u32 pad;
	int ret;
	void *buf;

	pad = _MI_SNR_TransSnrPadIdToMhal(pad_id);

	if (!data) {
		SNR_ERR(0x245, "\033[1;31m[MI ERR ]: %s[%d]: NULL pointer!!!\n\033[0m");
		return MI_ERR_SNR_NULL_PTR;
	}

	SNR_DBG(0x247, "\033[1;36m>>>%s[%d] \nPadid %d, cmdid %d, paramsize %d, dir %d \n\033[0m",
					 pad_id, cmd_id, data_size, dir);

	if (dir > 1) {
		SNR_ERR(0x24c, "\033[1;31m[MI ERR ]: %s[%d]: edir %d, parame err > max %d \n\033[0m",
						 dir, 1);
		return MI_ERR_SNR_ILLEGAL_PARAM;
	} else {
		ret = 0;
	}

	buf = vmalloc(data_size);
	if (!buf && data_size)
		return MI_ERR_SNR_FAIL;

	if (copy_from_user(buf, data, data_size)) {
		SNR_ERR(0x250, "\033[1;31m[MI ERR ]: %s[%d]: [%s %d]exec function failed\n\033[0m",
						 "MI_SNR_IMPL_CustFunction", 0x250);
		vfree(buf);
		return 1;
	}
	SNR_INFO(0x250, "\033[1;32m[MI INFO]:%s[%d]: (%s %d)exec function pass\n\033[0m",
					 "MI_SNR_IMPL_CustFunction", 0x250);

	if (MHal_SNR_CustFunction(pad, cmd_id, buf) != 0) {
		SNR_ERR(0x252, "\033[1;31m[MI ERR ]: %s[%d]: [%s %d]exec function failed\n\033[0m",
						 "MI_SNR_IMPL_CustFunction", 0x252);
		vfree(buf);
		return 1;
	}
	SNR_INFO(0x252, "\033[1;32m[MI INFO]:%s[%d]: (%s %d)exec function pass\n\033[0m",
					 "MI_SNR_IMPL_CustFunction", 0x252);

	if (dir == 1) {
		if (copy_to_user(data, buf, data_size)) {
			SNR_ERR(0x256, "\033[1;31m[MI ERR ]: %s[%d]: [%s %d]exec function failed\n\033[0m",
							 "MI_SNR_IMPL_CustFunction", 0x256);
			vfree(buf);
			return 1;
		}
		SNR_INFO(0x256, "\033[1;32m[MI INFO]:%s[%d]: (%s %d)exec function pass\n\033[0m",
						 "MI_SNR_IMPL_CustFunction", 0x256);
	}

	vfree(buf);
	return ret;
}

/*
 * Reference counted; only the last call tears down. Always returns 0.
 * mi_common calls Init on every open and this on every release, so they match.
 * Only pads 0..2 are force disabled, although the state holds four.
 */
int MI_SNR_IMPL_DeInit(void)
{
	int pad;

	if (--init_count) {
		SNR_WRN(0x38d, "\033[1;33m[MI WRN ]: %s[%d]: have another connect not do sensor deinit \n\033[0m");
		return 0;
	}

	for (pad = 0; pad != 3; pad++) {
		if (pads[pad].enabled == 1) {
			SNR_WRN(0x395, "\033[1;33m[MI WRN ]: %s[%d]: snr padid %d, force disable\n\033[0m", pad);
			MI_SNR_IMPL_Disable(pad);
			pads[pad].enabled = 0;
		}
	}

	mi_sys_UnRegisterDev(hSnrSYShandle);
	hSnrSYShandle = NULL;
	/* Vendor quirk: clears all four entries. */
	memset(pads, 0, sizeof(pads));
	return 0;
}

/*
 * "setmirrorflip [PadId, bMirror, bFlip]" proc command. arg2 and arg3 are not
 * used. Returns 0, 0xa01b2008 for a pad id above 3, or 0xa01b2001 for a pad
 * that is not enabled. MHal failures are only logged.
 *
 * Unlike MI_SNR_IMPL_SetOrien, the pad id is used as is, without
 * _MI_SNR_TransSnrPadIdToMhal().
 */
static int _MI_SNR_ProcSetMirrorFlip(mi_print_fn on_print_out, u32 arg,
				     u32 arg2, u32 arg3, char **argv)
{
	u32 pad_id = 0;
	u32 mirror = 0;
	u32 flip = 0;
	u8 cur_mirror = 0;
	u8 cur_flip = 0;

	(void)!kstrtouint(argv[1], 10, &pad_id);
	(void)!kstrtouint(argv[2], 10, &mirror);
	(void)!kstrtouint(argv[3], 10, &flip);

	if (pad_id >= 4) {
		on_print_out((void *)on_print_out, arg,
			     "not support Padid %d\n", pad_id);
		return MI_ERR_SNR_BAD_PADID;
	}

	if (!pads[pad_id].enabled) {
		on_print_out((void *)on_print_out, arg,
			     "eSnrPadId %d, not enable\n", pad_id);
		return MI_ERR_SNR_NOT_ENABLED;
	}

	if (MHal_SNR_SetOrien(pad_id, mirror, flip)) {
		/* Log text only: the format has five * conversions but only two values are passed. */
	SNR_ERR(0x325, "\033[1;31m[MI ERR ]: %s[%d]: Dev %d, Set Mirror %d, Flip %d, Fail\n\033[0m");
	}

	if (MHal_SNR_GetOrien(pad_id, &cur_mirror, &cur_flip)) {
		SNR_ERR(0x32a, "\033[1;31m[MI ERR ]: %s[%d]: Dev %d. getMirror Fail \n\033[0m", pad_id);
	}

	/* Stored even if GetOrien failed; the values are then what it left in
	 * the zero-initialised locals. */
	pads[pad_id].mirror = cur_mirror;
	pads[pad_id].flip = cur_flip;
	return 0;
}

static int _MI_SNR_ProcOnHelp(mi_print_fn on_print_out, u32 arg)
{
	SNR_ASSERT_PRINT(on_print_out, 0x301);
	on_print_out((void *)on_print_out, arg, "\r\n setmirrorflip      [PadId, bMirror, bFlip];\n");
	on_print_out((void *)on_print_out, arg, "\r\n setfps             [Padid, fps];\n");
	return 0;
}

/*
 * Handler of the "setfps [Padid, fps]" proc command. arg2 and arg3 are not
 * used.
 *
 * Returns 0 on success, 0xa01b2008 on a bad pad id, 0xa01b2001 when the pad is
 * not enabled, 0xa01b201f when setting the frame rate fails.
 */
static int _MI_SNR_ProcSetFps(mi_print_fn on_print_out, u32 arg, u32 arg2,
		       u32 arg3, char **argv)
{
	u32 pad_id = 0;
	u32 fps = 0;
	int ret;

	/* Parse errors are ignored; the value then stays 0. */
	ret = kstrtouint(argv[1], 10, &pad_id);
	ret = kstrtouint(argv[2], 10, &fps);

	/* Pad 3 passes, although the plane dump only walks pads 0 to 2. The
	 * state holds four, so this is safe. */
	if (pad_id > 3) {
		on_print_out((void *)on_print_out, arg,
			     "not support Padid %d\n", pad_id);
		return MI_ERR_SNR_BAD_PADID;
	}

	if (!pads[pad_id].enabled) {
		on_print_out((void *)on_print_out, arg,
			     "eSnrPadId %d, not enable\n", pad_id);
		return MI_ERR_SNR_NOT_ENABLED;
	}

	if (MI_SNR_IMPL_SetFps(pad_id, fps)) {
		on_print_out((void *)on_print_out, arg,
			     "eSnrPadId %d, setfps %d fail\n", pad_id, fps);
		return MI_ERR_SNR_FAIL;
	}
	return 0;
}

/* Prints one line per plane (two planes) of each enabled pad. */
static int _MI_SNR_ProcOnDumpPlaneAttr(mi_print_fn on_print_out, u32 arg)
{
	u32 pad_id;
	u32 plane_id;

	SNR_ASSERT_PRINT(on_print_out, 0x2da);

	on_print_out((void *)on_print_out, arg,
		     "\r\n-------------------------- start dump plane info --------------------------------\n");
	on_print_out((void *)on_print_out, arg,
		     "%7s%9s%20s%9s%10s%9s%7s%7s%7s%7s\n",
		     "Padid", "Planeid", "SnrName", "BayerId", "ePixPrec",
		     "eHdrSrc", "CropX", "CropY", "CropW", "CropH");

	for (pad_id = 0; pad_id < 3; pad_id++) {
		if (pads[pad_id].enabled != 1)
			continue;

		for (plane_id = 0; plane_id < 2; plane_id++) {
			/* Filled by GetBT656SrcType but never printed. */
			u32 src_type = 6;
			struct mi_snr_plane_info info;
			const char *bayer;
			const char *prec;

			memset(&info, 0, sizeof(info));
			MI_SNR_IMPL_GetPlaneInfo(pad_id, plane_id, &info);
			MI_SNR_IMPL_GetBT656SrcType(pad_id, plane_id, &src_type);

			on_print_out((void *)on_print_out, arg, "%7d",
				     pad_id);
			on_print_out((void *)on_print_out, arg, "%9d",
				     info.plane_id);
			on_print_out((void *)on_print_out, arg, "%20s",
				     info.sensor_name);

			switch (info.bayer_id) {
			case 0:
				bayer = "RG";
				break;
			case 1:
				bayer = "GR";
				break;
			case 2:
				bayer = "BG";
				break;
			case 3:
				bayer = "GB";
				break;
			case 4:
				bayer = "R0";
				break;
			case 5:
				bayer = "G0";
				break;
			case 6:
				bayer = "B0";
				break;
			case 7:
				bayer = "G1";
				break;
			case 8:
				bayer = "G2";
				break;
			case 9:
				bayer = "I0";
				break;
			case 10:
				bayer = "G3";
				break;
			case 11:
				bayer = "I1";
				break;
			case 12:
				bayer = "MAX";
				break;
			default:
				bayer = "ERROR";
				break;
			}
			on_print_out((void *)on_print_out, arg, "%9s",
				     bayer);

			switch (info.pix_precision) {
			case 0:
				prec = "8BPP";
				break;
			case 1:
				prec = "10BPP";
				break;
			case 2:
				prec = "12BPP";
				break;
			case 3:
				prec = "14BPP";
				break;
			case 4:
				prec = "16BPP";
				break;
			case 5:
				prec = "MAX";
				break;
			default:
				prec = "ERROR";
				break;
			}
			on_print_out((void *)on_print_out, arg, "%10s",
				     prec);

			on_print_out((void *)on_print_out, arg, "%9d",
				     info.hdr_src);
			on_print_out((void *)on_print_out, arg, "%7d",
				     info.crop.x);
			on_print_out((void *)on_print_out, arg, "%7d",
				     info.crop.y);
			on_print_out((void *)on_print_out, arg, "%7d",
				     info.crop.w);
			on_print_out((void *)on_print_out, arg, "%7d\n",
				     info.crop.h);
		}
	}
	return 0;
}

/*
 * Prints the state of each enabled pad (three pads), its interface
 * attributes, every resolution it supports and the current one. Always
 * returns 0.
 *
 * Resolution buffers (0x34 bytes, layout as in MI_SNR_IMPL_GetCurRes):
 * u16 CropX/CropY/CropW/CropH/OutW/OutH at +0x0..+0xa, u32 MaxFps at +0xc,
 * u32 MinFps at +0x10, strResDesc at +0x14.
 *
 * Kept as in the binary: pad_info, fps, mirror and flip are filled through
 * the IMPL getters but never printed; the table prints the cached per-pad
 * state instead. Only res_count is used, as the loop bound, and res_idx is a
 * u8 so a count above 255 would never terminate.
 *
 * Uncertain: the field names for +0x8c..+0xac come only from the column
 * headers; columns and values are matched by print order.
 */
static int _MI_SNR_ProcOnDumpPadAttr(mi_print_fn on_print_out, u32 arg)
{
	u32 pad_id;
	u32 fps = 0;
	u32 res_count = 0;
	u8 res_idx = 0;
	u8 mirror = 0;
	u8 flip = 0;
	u32 pad_info[12];
	struct mi_snr_res res;
	struct mi_snr_res cur_res;
	struct mi_snr_pad *state;
	const char *intf;

	SNR_ASSERT_PRINT(on_print_out, 0x26f);

	memset(pad_info, 0, sizeof(pad_info));
	memset(&res, 0, sizeof(res));
	memset(&cur_res, 0, sizeof(cur_res));

	on_print_out((void *)on_print_out, arg,
		     "\r\n-------------------------- start dump Pad info --------------------------------\n");
	on_print_out((void *)on_print_out, arg,
		     "%7s%11s%9s%9s%7s%5s%8s%10s%9s%10s\n",
		     "PadId", "PlaneMode", "bEnable", "bmirror", "bflip",
		     "fps", "ResCnt", "intfmode", "hdrmode", "planecnt");

	for (pad_id = 0; pad_id < 3; pad_id++) {
		state = &pads[pad_id];
		if (state->enabled != 1)
			continue;

		MI_SNR_IMPL_GetPadInfo(pad_id, pad_info);
		MI_SNR_IMPL_GetFps(pad_id, &fps);
		MI_SNR_IMPL_QueryResCount(pad_id, &res_count);
		MI_SNR_IMPL_GetOrien(pad_id, &mirror, &flip);

		on_print_out((void *)on_print_out, arg, "%7d", pad_id);
		on_print_out((void *)on_print_out, arg, "%11d", state->plane_mode);
		on_print_out((void *)on_print_out, arg, "%9d", state->enabled);
		on_print_out((void *)on_print_out, arg, "%9d", state->mirror);
		on_print_out((void *)on_print_out, arg, "%7d", state->flip);
		on_print_out((void *)on_print_out, arg, "%5d",
			     state->fps);
		on_print_out((void *)on_print_out, arg, "%8d",
			     state->res_count);

		switch (state->pad_info[1]) {
		case 0:
			intf = "BT656";
			break;
		case 1:
			intf = "DIG_CAM";
			break;
		case 2:
			intf = "BT1120_ST";
			break;
		case 3:
			intf = "BT1120_INTE";
			break;
		case 4:
			intf = "MIPI";
			break;
		case 5:
			intf = "MAX";
			break;
		default:
			intf = "ERROR";
			break;
		}
		on_print_out((void *)on_print_out, arg, "%10s", intf);
		on_print_out((void *)on_print_out, arg, "%9d",
			     state->pad_info[2]);
		on_print_out((void *)on_print_out, arg, "%10d\n",
			     state->pad_info[0]);

		if (state->pad_info[1] == 4) {
			on_print_out((void *)on_print_out, arg,
				     "%15s%10s%11s%9s%11s%11s%9s%11s%11s%10s\n",
				     "MipiAttr", "YuvOrder", "HdrHwMode",
				     "DataFmt", "HdrVchNum", "HsyncMode",
				     "LaneNum", "LPackType0", "LPackType1",
				     "samDelay");
			on_print_out((void *)on_print_out, arg, "%25d",
				     state->pad_info[5]);
			on_print_out((void *)on_print_out, arg, "%11d",
				     state->pad_info[8]);
			on_print_out((void *)on_print_out, arg, "%9d",
				     state->pad_info[4]);
			on_print_out((void *)on_print_out, arg, "%11d",
				     state->pad_info[9]);
			on_print_out((void *)on_print_out, arg, "%11d",
				     state->pad_info[6]);
			on_print_out((void *)on_print_out, arg, "%9d",
				     state->pad_info[3]);
			on_print_out((void *)on_print_out, arg, "%11d",
				     state->pad_info[10]);
			on_print_out((void *)on_print_out, arg, "%11d",
				     state->pad_info[11]);
			on_print_out((void *)on_print_out, arg, "%10d\n",
				     state->pad_info[7]);
		} else if (state->pad_info[1] == 0) {
			on_print_out((void *)on_print_out, arg,
				     "%16s%9s%9s%10s%6s%7s%6s%8s%8s%9s\n",
				     "BT656Attr", "BitSwap", "ClkEdge",
				     "Multinum", "HPol", "PcPol", "VPol",
				     "HDelay", "VDelay", "PcDelay");
			on_print_out((void *)on_print_out, arg, "%25d",
				     state->pad_info[11]);
			on_print_out((void *)on_print_out, arg, "%9d",
				     state->pad_info[10]);
			on_print_out((void *)on_print_out, arg, "%10d",
				     state->pad_info[3]);
			on_print_out((void *)on_print_out, arg, "%6d",
				     state->pad_info[5]);
			on_print_out((void *)on_print_out, arg, "%7d",
				     state->pad_info[6]);
			on_print_out((void *)on_print_out, arg, "%6d",
				     state->pad_info[4]);
			on_print_out((void *)on_print_out, arg, "%8d",
				     state->pad_info[8]);
			on_print_out((void *)on_print_out, arg, "%8d",
				     state->pad_info[7]);
			on_print_out((void *)on_print_out, arg, "%9d\n",
				     state->pad_info[9]);
		} else {
			on_print_out((void *)on_print_out, arg,
				     "%19s%6s%7s%6s%8s%8s%9s\n",
				     "ParallelAttr", "HPol", "PcPol", "VPol",
				     "HDelay", "VDelay", "PcDelay");
			on_print_out((void *)on_print_out, arg, "%25d",
				     state->pad_info[4]);
			on_print_out((void *)on_print_out, arg, "%7d",
				     state->pad_info[5]);
			on_print_out((void *)on_print_out, arg, "%6d",
				     state->pad_info[3]);
			on_print_out((void *)on_print_out, arg, "%8d",
				     state->pad_info[7]);
			on_print_out((void *)on_print_out, arg, "%8d",
				     state->pad_info[6]);
			on_print_out((void *)on_print_out, arg, "%9d\n",
				     state->pad_info[8]);
		}

		on_print_out((void *)on_print_out, arg,
			     "%10s%18s%7s%7s%7s%7s%6s%6s%8s%8s\n",
			     "Res", "strResDesc", "CropX", "CropY", "CropW",
			     "CropH", "OutW", "OutH", "MaxFps", "MinFps");

		for (res_idx = 0; res_idx < res_count; res_idx++) {
			MI_SNR_IMPL_GetRes(pad_id, res_idx, &res);
			on_print_out((void *)on_print_out, arg, "%28s",
				     res.desc);
			on_print_out((void *)on_print_out, arg, "%7d",
				     res.crop.x);
			on_print_out((void *)on_print_out, arg, "%7d",
				     res.crop.y);
			on_print_out((void *)on_print_out, arg, "%7d",
				     res.crop.w);
			on_print_out((void *)on_print_out, arg, "%7d",
				     res.crop.h);
			on_print_out((void *)on_print_out, arg, "%6d",
				     res.out.w);
			on_print_out((void *)on_print_out, arg, "%6d",
				     res.out.h);
			on_print_out((void *)on_print_out, arg, "%8d",
				     res.max_fps);
			on_print_out((void *)on_print_out, arg, "%8d\n",
				     res.min_fps);
		}

		MI_SNR_IMPL_GetCurRes(pad_id, &res_idx, &cur_res);
		on_print_out((void *)on_print_out, arg, "%10s%18s",
			     "Cur", cur_res.desc);
		on_print_out((void *)on_print_out, arg, "%7d",
			     cur_res.crop.x);
		on_print_out((void *)on_print_out, arg, "%7d",
			     cur_res.crop.y);
		on_print_out((void *)on_print_out, arg, "%7d",
			     cur_res.crop.w);
		on_print_out((void *)on_print_out, arg, "%7d",
			     cur_res.crop.h);
		on_print_out((void *)on_print_out, arg, "%6d",
			     cur_res.out.w);
		on_print_out((void *)on_print_out, arg, "%6d",
			     cur_res.out.h);
		on_print_out((void *)on_print_out, arg, "%8d",
			     cur_res.max_fps);
		on_print_out((void *)on_print_out, arg, "%8d\n",
			     cur_res.min_fps);
	}

	on_print_out((void *)on_print_out, arg,
		     "-------------------------- End dump Pad  info --------------------------------\n");
	return 0;
}

/*
 * Reference counted; only the first call registers the device. Always returns
 * 0, and the results of the mi_sys calls are not checked.
 */
int MI_SNR_IMPL_Init(void)
{
	u32 dev_info[0x1ac / 4];
	void *proc_ops[5];

	if (init_count++) {
		SNR_WRN(0x35a, "\033[1;33m[MI WRN ]: %s[%d]: SNR have init \n\033[0m");
		return 0;
	}

	memset(dev_info, 0, sizeof(dev_info));
	dev_info[0] = 0x1b;
	dev_info[3] = 1;
	dev_info[4] = 1;
	dev_info[5] = 1;

	memset(proc_ops, 0, sizeof(proc_ops));
	proc_ops[0] = _MI_SNR_ProcOnDumpPadAttr;
	proc_ops[1] = _MI_SNR_ProcOnDumpPlaneAttr;
	proc_ops[4] = _MI_SNR_ProcOnHelp;

	hSnrSYShandle = mi_sys_RegisterDev(dev_info, NULL, proc_ops,
					MI_COMMON_RealGetSelfDir(MI_DEVICE_GetSelfDir()));
	mi_sys_RegistCommand("setmirrorflip", 3, _MI_SNR_ProcSetMirrorFlip,
			     hSnrSYShandle);
	mi_sys_RegistCommand("setfps", 2, _MI_SNR_ProcSetFps, hSnrSYShandle);
	return 0;
}

/* ioctl handlers: take the module mutex, the dispatcher releases it */

static __always_inline void snr_lock(void *ctx)
{
	mutex_lock(&mi_snr_mutex);
	((struct mi_ioctl_ctx *)ctx)->unlock = &mi_snr_mutex;
}

#define SNR_HANDLER(name, call)						\
	static int MI_SNR_IOCTL_##name(void *ctx, void *payload)	\
	{								\
		u32 *args = payload;					\
		u8 *bytes = payload;					\
									\
		(void)bytes;						\
		snr_lock(ctx);						\
		return call;						\
	}

SNR_HANDLER(Enable, MI_SNR_IMPL_Enable(args[0]))
SNR_HANDLER(Disable, MI_SNR_IMPL_Disable(args[0]))
SNR_HANDLER(GetPadInfo, MI_SNR_IMPL_GetPadInfo(args[0], args + 1))
SNR_HANDLER(GetPlaneInfo, MI_SNR_IMPL_GetPlaneInfo(args[0], args[1], payload + 8))
SNR_HANDLER(GetFps, MI_SNR_IMPL_GetFps(args[0], args + 1))
SNR_HANDLER(SetFps, MI_SNR_IMPL_SetFps(args[0], args[1]))
SNR_HANDLER(GetBT656SrcType,
	    MI_SNR_IMPL_GetBT656SrcType(args[0], args[1], args + 2))
SNR_HANDLER(QueryResCount, MI_SNR_IMPL_QueryResCount(args[0], args + 1))
SNR_HANDLER(GetRes, MI_SNR_IMPL_GetRes(args[0], bytes[4], payload + 8))
SNR_HANDLER(GetCurRes, MI_SNR_IMPL_GetCurRes(args[0], bytes + 4, payload + 8))
SNR_HANDLER(SetRes, MI_SNR_IMPL_SetRes(args[0], bytes[4]))
SNR_HANDLER(SetOrien, MI_SNR_IMPL_SetOrien(args[0], bytes[4], bytes[5]))
SNR_HANDLER(GetOrien, MI_SNR_IMPL_GetOrien(args[0], bytes + 4, bytes + 5))
SNR_HANDLER(SetPlaneMode, MI_SNR_IMPL_SetPlaneMode(args[0], bytes[4]))
SNR_HANDLER(GetPlaneMode, MI_SNR_IMPL_GetPlaneMode(args[0], bytes + 4))
SNR_HANDLER(CustFunction,
	    MI_SNR_IMPL_CustFunction(args[0], args[1], args[2],
				     (void __user *)args[3], args[4]))

static mi_ioctl_fn mi_snr_ioctls[MI_SNR_IOCTLS] = {
	MI_SNR_IOCTL_Enable,
	MI_SNR_IOCTL_Disable,
	MI_SNR_IOCTL_GetPadInfo,
	MI_SNR_IOCTL_GetPlaneInfo,
	MI_SNR_IOCTL_GetFps,
	MI_SNR_IOCTL_SetFps,
	MI_SNR_IOCTL_GetBT656SrcType,
	MI_SNR_IOCTL_QueryResCount,
	MI_SNR_IOCTL_GetRes,
	MI_SNR_IOCTL_GetCurRes,
	MI_SNR_IOCTL_SetRes,
	MI_SNR_IOCTL_SetOrien,
	MI_SNR_IOCTL_GetOrien,
	MI_SNR_IOCTL_SetPlaneMode,
	MI_SNR_IOCTL_GetPlaneMode,
	MI_SNR_IOCTL_CustFunction,
};

/* Device registration */

static int mi_sensor_process_init(struct mi_file *client)
{
	MI_COMMON_Print("client [%d] connected, module:%s\n", client->tgid,
			client->mdev->name);
	return MI_SNR_IMPL_Init();
}

static void mi_sensor_process_exit(struct mi_file *client)
{
	MI_COMMON_Print("client [%d] disconnected, module:%s\n", client->tgid,
			client->mdev->name);
	MI_SNR_IMPL_DeInit();
}

static struct mi_device mi_snr_dev = {
	.name = "sensor",
	.ioctls = mi_snr_ioctls,
	.nr_ioctls = MI_SNR_IOCTLS,
	.open = (void (*)(void *))mi_sensor_process_init,
	.release = (void (*)(void *))mi_sensor_process_exit,
};

noinline mi_ioctl_fn MI_DEVICE_WrapperFunction(u32 cmd)
{
	u8 nr = cmd;

	if (nr >= MI_SNR_IOCTLS)
		return NULL;
	return mi_snr_ioctls[nr];
}

struct mi_device *MI_DEVICE_Instance(void)
{
	return &mi_snr_dev;
}

noinline struct proc_dir_entry *MI_DEVICE_GetSelfDir(void)
{
	return mi_snr_dev.proc_dir;
}

/*
 * Kernel API. Each call goes through the ioctl handler of the same name with a
 * payload laid out as userspace would pass it.
 */
static __always_inline int snr_call(u32 cmd, void *payload)
{
	struct mi_ioctl_ctx ctx;
	int ret;

	memset(&ctx, 0, sizeof(ctx));
	ret = MI_DEVICE_WrapperFunction(cmd)(&ctx, payload);
	if (ctx.unlock)
		mutex_unlock(ctx.unlock);
	return ret;
}

int MI_SNR_Enable(u32 pad_id)
{
	return snr_call(MI_SNR_IOCTL_ENABLE, &pad_id);
}
EXPORT_SYMBOL(MI_SNR_Enable);

int MI_SNR_Disable(u32 pad_id)
{
	return snr_call(MI_SNR_IOCTL_DISABLE, &pad_id);
}
EXPORT_SYMBOL(MI_SNR_Disable);

/* ioctl payloads that carry one of the structs above */
struct mi_snr_plane_args {
	u32 pad_id;
	u32 plane_id;
	struct mi_snr_plane_info info;
};

struct mi_snr_res_args {
	u32 pad_id;
	u8 res_idx;
	struct mi_snr_res res;
};

int MI_SNR_GetPadInfo(u32 pad_id, void *info)
{
	u32 payload[13];
	int ret;

	memset(payload, 0, sizeof(payload));
	payload[0] = pad_id;
	memcpy(&payload[1], info, 48);
	ret = snr_call(MI_SNR_IOCTL_GET_PADINFO, payload);
	if (!ret)
		memcpy(info, &payload[1], 48);
	return ret;
}
EXPORT_SYMBOL(MI_SNR_GetPadInfo);

int MI_SNR_GetPlaneInfo(u32 pad_id, u32 plane_id, struct mi_snr_plane_info *info)
{
	struct mi_snr_plane_args args;
	int ret;

	memset(&args, 0, sizeof(args));
	args.pad_id = pad_id;
	args.plane_id = plane_id;
	args.info = *info;
	ret = snr_call(MI_SNR_IOCTL_GET_PLANEINFO, &args);
	if (!ret)
		*info = args.info;
	return ret;
}
EXPORT_SYMBOL(MI_SNR_GetPlaneInfo);

int MI_SNR_GetFps(u32 pad_id, u32 *fps)
{
	u32 payload[2] = { pad_id, *fps };
	int ret = snr_call(MI_SNR_IOCTL_GET_FPS, payload);

	if (!ret)
		*fps = payload[1];
	return ret;
}
EXPORT_SYMBOL(MI_SNR_GetFps);

int MI_SNR_SetFps(u32 pad_id, u32 fps)
{
	u32 payload[2] = { pad_id, fps };

	return snr_call(MI_SNR_IOCTL_SET_FPS, payload);
}
EXPORT_SYMBOL(MI_SNR_SetFps);

int MI_SNR_GetBT656SrcType(u32 pad_id, u32 plane_id, u32 *type)
{
	u32 payload[3] = { pad_id, plane_id, *type };
	int ret = snr_call(MI_SNR_IOCTL_GET_BT656SRC, payload);

	if (!ret)
		*type = payload[2];
	return ret;
}
EXPORT_SYMBOL(MI_SNR_GetBT656SrcType);

int MI_SNR_QueryResCount(u32 pad_id, u32 *count)
{
	u32 payload[2] = { pad_id, *count };
	int ret = snr_call(MI_SNR_IOCTL_QUERY_RESCOUNT, payload);

	if (!ret)
		*count = payload[1];
	return ret;
}
EXPORT_SYMBOL(MI_SNR_QueryResCount);

int MI_SNR_GetRes(u32 pad_id, u8 res_idx, struct mi_snr_res *res)
{
	struct mi_snr_res_args args;
	int ret;

	memset(&args, 0, sizeof(args));
	args.pad_id = pad_id;
	args.res_idx = res_idx;
	args.res = *res;
	ret = snr_call(MI_SNR_IOCTL_GET_RES, &args);
	if (!ret)
		*res = args.res;
	return ret;
}
EXPORT_SYMBOL(MI_SNR_GetRes);

/* Vendor bug, fixed: the current index was not copied back to *res_idx. */
int MI_SNR_GetCurRes(u32 pad_id, u8 *res_idx, struct mi_snr_res *res)
{
	struct mi_snr_res_args args;
	int ret;

	memset(&args, 0, sizeof(args));
	args.pad_id = pad_id;
	args.res_idx = *res_idx;
	args.res = *res;
	ret = snr_call(MI_SNR_IOCTL_GET_CURRES, &args);
	if (!ret)
		*res_idx = args.res_idx;
	if (!ret)
		*res = args.res;
	return ret;
}
EXPORT_SYMBOL(MI_SNR_GetCurRes);

int MI_SNR_SetRes(u32 pad_id, u8 res_idx)
{
	u32 payload[2] = { pad_id, 0 };

	*(u8 *)&payload[1] = res_idx;
	return snr_call(MI_SNR_IOCTL_SET_RES, payload);
}
EXPORT_SYMBOL(MI_SNR_SetRes);

int MI_SNR_SetOrien(u32 pad_id, u8 mirror, u8 flip)
{
	u32 payload[2] = { pad_id, 0 };

	((u8 *)payload)[4] = mirror;
	((u8 *)payload)[5] = flip;
	return snr_call(MI_SNR_IOCTL_SET_ORIEN, payload);
}
EXPORT_SYMBOL(MI_SNR_SetOrien);

int MI_SNR_GetOrien(u32 pad_id, u8 *mirror, u8 *flip)
{
	u32 payload[2] = { pad_id, 0 };
	int ret;

	((u8 *)payload)[5] = *flip;
	((u8 *)payload)[4] = *mirror;
	ret = snr_call(MI_SNR_IOCTL_GET_ORIEN, payload);
	if (!ret) {
		*flip = ((u8 *)payload)[5];
		*mirror = ((u8 *)payload)[4];
	}
	return ret;
}
EXPORT_SYMBOL(MI_SNR_GetOrien);

int MI_SNR_SetPlaneMode(u32 pad_id, u8 mode)
{
	u32 payload[2] = { pad_id, 0 };

	*(u8 *)&payload[1] = mode;
	return snr_call(MI_SNR_IOCTL_SET_PLANEMODE, payload);
}
EXPORT_SYMBOL(MI_SNR_SetPlaneMode);

int MI_SNR_GetPlaneMode(u32 pad_id, u8 *mode)
{
	u32 payload[2] = { pad_id, 0 };
	int ret;

	*(u8 *)&payload[1] = *mode;
	ret = snr_call(MI_SNR_IOCTL_GET_PLANEMODE, payload);
	if (!ret)
		*mode = *(u8 *)&payload[1];
	return ret;
}
EXPORT_SYMBOL(MI_SNR_GetPlaneMode);

int MI_SNR_CustFunction(u32 pad_id, u32 cmd_id, u32 size, u32 data, u32 dir)
{
	u32 payload[5] = { pad_id, cmd_id, size, data, dir };

	return snr_call(MI_SNR_IOCTL_CUSTFUNCTION, payload);
}
EXPORT_SYMBOL(MI_SNR_CustFunction);

/* Module */

int __init init_module(void)
{
	struct proc_dir_entry *dir;

	BUILD_BUG_ON(offsetof(struct mi_snr_pad, res_count) != 0xb0);
	BUILD_BUG_ON(sizeof(struct mi_snr_pad) != 0xf0);
	BUILD_BUG_ON(sizeof(struct mi_snr_res) != 0x34);
	BUILD_BUG_ON(sizeof(struct mi_snr_plane_info) != 0x38);
	BUILD_BUG_ON(sizeof(struct mhal_snr_res) != 0x40);
	BUILD_BUG_ON(sizeof(struct mhal_snr_plane_info) != 0x38);
	BUILD_BUG_ON(sizeof(struct mi_snr_res_args) != 0x3c);
	BUILD_BUG_ON(sizeof(struct mi_snr_plane_args) != 0x40);

	INIT_LIST_HEAD(&mi_snr_dev.node);
	dir = proc_mkdir("mi_sensor",
			 (struct proc_dir_entry *)MI_DEVICE_GetProcModuleDir());
	mi_snr_dev.proc_dir = dir;
	proc_debug_level = proc_create_data("debug_level", 0640, dir,
					    &mi_device_number_ops,
					    &debug_level);
	proc_debug_file = proc_create_data("debug_file", 0640, mi_snr_dev.proc_dir,
					   &mi_device_debug_file_ops,
					   debug_file);
	proc_debug_func = proc_create_data("debug_func", 0640, mi_snr_dev.proc_dir,
					   &mi_device_debug_func_ops,
					   debug_func);
	proc_version = proc_create_data("module_version_file", 0640,
					mi_snr_dev.proc_dir,
					&mi_device_version_ops,
					"Sigmastar Module version: project_commit.e95b2e40 sdk_commit.7b7bb9706 build_time.20200730093930");
	MI_COMMON_Print("module [%s] init\n", "sensor");
	return MI_DEVICE_Register(&mi_snr_dev);
}

void __exit cleanup_module(void)
{
	proc_remove(proc_debug_level);
	proc_remove(proc_debug_file);
	proc_remove(proc_debug_func);
	proc_remove(proc_version);
	proc_remove(mi_snr_dev.proc_dir);
	MI_DEVICE_Unregister(&mi_snr_dev);
}

MODULE_LICENSE("GPL v2");
MODULE_AUTHOR("Sigmastar");
