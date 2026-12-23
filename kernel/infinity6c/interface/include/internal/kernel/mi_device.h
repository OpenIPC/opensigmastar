#ifndef _INTERFACE_INCLUDE_INTERNAL_KERNEL_MI_DEVICE_H_
#define _INTERFACE_INCLUDE_INTERNAL_KERNEL_MI_DEVICE_H_

#include "cam_os_wrapper.h"
#include "cam_proc_wrapper.h"
#include "mi_common_datatype.h"
#include "mi_common_internal.h"
#include <linux/device.h>
#include <linux/device/class.h>
#include <linux/types.h>

typedef struct
{
    MI_COMMON_Client_t stClient;
} MI_DEVICE_File_t;

typedef MI_S32 (*MI_DEVICE_WrapperFunction_t)(struct MI_DEVICE_Context_s *, void *);

typedef void (*MI_MODULE_Insmod)(const char *);

typedef void (*MI_MODULE_Rmmod)(const char *);

struct MI_DEVICE_Object_s
{
    struct list_head list;
    CamProcEntry_t *dir;
    const char *name;
    MI_ModuleId_e module_id;
    int minor;
    struct device *this_device;
    MI_DEVICE_WrapperFunction_t *ioctl_table;
    int table_size;
    void (*connected)(MI_COMMON_Client_t *);
    void (*disconnected)(MI_COMMON_Client_t *);
    int (*resume)(void);
    int (*suspend)(void);
    CamOsRwsem_t *pstRwsem;
};

typedef struct MI_DEVICE_Object_s MI_DEVICE_Object_t;

int MI_DEVICE_Register(MI_DEVICE_Object_t *device);

void MI_DEVICE_Unregister(MI_DEVICE_Object_t *device);

struct class *MI_DEVICE_GetClass(void);

void MI_DEVICE_NotifyMiSysExit(void);

#endif
