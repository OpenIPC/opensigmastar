#ifndef _MI_DEVICE_H_
#define _MI_DEVICE_H_

#include <linux/device.h>
#include <linux/fs.h>
#include <linux/proc_fs.h>
#include <linux/types.h>
#include "mi_common_datatype.h"
#include "mi_common_internal.h"

typedef struct
{
    MI_COMMON_Client_t stClient;
    struct list_head list;
    struct signal_struct *pstOwner;
    MI_BOOL bExiting;
    struct module *pstModule;
} MI_DEVICE_File_t;

typedef MI_S32 (*MI_DEVICE_WrapperFunction_t)(struct MI_DEVICE_Context_s *, void *);

struct MI_DEVICE_Object_s
{
    struct list_head list;
    struct proc_dir_entry *dir;
    const char *name;
    int minor;
    struct device *this_device;
    MI_DEVICE_WrapperFunction_t *ioctl_table;
    int table_size;
    void (*connected)(MI_COMMON_Client_t *);
    void (*disconnected)(MI_COMMON_Client_t *);
    int (*resume)(void);
    int (*suspend)(void);
};

typedef struct MI_DEVICE_Object_s MI_DEVICE_Object_t;

int MI_DEVICE_Register(MI_DEVICE_Object_t *device);
void MI_DEVICE_Unregister(MI_DEVICE_Object_t *device);
struct proc_dir_entry *MI_DEVICE_GetProcModuleDir(void);
void MI_DEVICE_NotifyMiSysExit(void);
MI_S32 MI_SYS_Is_InsmodModule(const char *name);

extern const struct file_operations mi_device_number_ops;
extern const struct file_operations mi_device_debug_file_ops;
extern const struct file_operations mi_device_debug_func_ops;
extern const struct file_operations mi_device_version_ops;

#endif
