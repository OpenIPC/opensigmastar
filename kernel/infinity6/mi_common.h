/* SPDX-License-Identifier: GPL-2.0 */
/*
 * What mi_common.ko shares with the other MI modules. Inferred from the stock
 * 4.9.84 binaries; unused members are unknown.
 */
#ifndef MI_COMMON_H
#define MI_COMMON_H

#include <linux/fs.h>
#include <linux/list.h>
#include <linux/proc_fs.h>
#include <linux/types.h>

typedef int (*mi_ioctl_fn)(void *ctx, void *payload);

/* One registered MI module, owned by the caller of MI_DEVICE_Register(). */
struct mi_device {
	struct list_head node;			/* 0x00 */
	struct proc_dir_entry *proc_dir;	/* 0x08, unused by mi_common */
	const char *name;			/* 0x0c */
	u32 minor;				/* 0x10 */
	struct device *dev;			/* 0x14 */
	mi_ioctl_fn *ioctls;			/* 0x18 */
	int nr_ioctls;				/* 0x1c */
	void (*open)(void *priv);		/* 0x20 */
	void (*release)(void *priv);		/* 0x24 */
};

/* Per open file, passed to the open and release callbacks. */
struct mi_file {
	struct mi_device *mdev;
	pid_t tgid;
	pid_t pid;
};

u32 MI_DEVICE_GetProcModuleDir(void);
int MI_DEVICE_Register(struct mi_device *mdev);
void MI_DEVICE_Unregister(struct mi_device *mdev);
int MI_SYS_Is_InsmodModule(const char *name);

extern const struct file_operations mi_device_version_ops;
extern const struct file_operations mi_device_debug_func_ops;
extern const struct file_operations mi_device_debug_file_ops;
extern const struct file_operations mi_device_number_ops;

#endif
