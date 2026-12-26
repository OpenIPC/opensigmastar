#ifndef _INTERFACE_INCLUDE_INTERNAL_KERNEL_MI_DEVICE_H_
#define _INTERFACE_INCLUDE_INTERNAL_KERNEL_MI_DEVICE_H_

#include "cam_device_wrapper.h"
#include "cam_os_wrapper.h"
#include "cam_proc_wrapper.h"
#include "mi_common_datatype.h"
#include "mi_common_internal.h"

struct CamClass;
struct CamDevice;
struct CamOsListHead_t;
struct module;
struct MI_DEVICE_Context_s;

typedef struct
{
    MI_COMMON_Client_t     stClient;
    struct module *        owner;
    struct CamOsListHead_t list;
} MI_DEVICE_File_t;

typedef MI_S32 (*MI_DEVICE_WrapperFunction_t)(struct MI_DEVICE_Context_s *, void *);

struct MI_DEVICE_IoctlWrapper_s
{
    MI_DEVICE_WrapperFunction_t ioctl_func;
    MI_U32 u32IoctlSize;
};

typedef struct MI_DEVICE_IoctlWrapper_s MI_DEVICE_IoctlWrapper_t;

typedef void (*MI_MODULE_Insmod)(const char *);

typedef void (*MI_MODULE_Rmmod)(const char *);

struct MI_DEVICE_Object_s
{
    struct CamOsListHead_t list;
    CamProcEntry_t *dir;
    const char *name;
    MI_ModuleId_e module_id;
    int minor;
    struct CamDevice *this_device;
    MI_DEVICE_IoctlWrapper_t *ioctl_table;
    MI_DEVICE_IoctlWrapper_t *ut_ioctl_table;
    int table_size;
    int ut_table_size;
    void (*connected)(MI_COMMON_Client_t *);
    void (*disconnected)(MI_COMMON_Client_t *);
    int (*resume)(void);
    int (*suspend)(void);
    int (*resume_early)(void);
    int (*suspend_late)(void);
    CamOsRwsem_t *pstRwsem;
};

typedef struct MI_DEVICE_Object_s MI_DEVICE_Object_t;

int MI_DEVICE_Register(MI_DEVICE_Object_t *device);

int MI_DEVICE_RegisterOwner(MI_DEVICE_Object_t *device, struct module *owner);

void MI_DEVICE_Unregister(MI_DEVICE_Object_t *device);

struct CamClass *MI_DEVICE_GetClass(void);

void MI_DEVICE_NotifyMiSysExit(void);

CamProcEntry_t *MI_DEVICE_GetProcModuleDir(void);

CamProcEntry_t *MI_DEVICE_GetProcCommonModuleDir(void);

CamProcEntry_t *MI_DEVICE_GetProcHalDir_Tag(int module_id);

void MI_DEVICE_SetProcHalDir_Tag(int module_id, CamProcEntry_t *pEntry);

#endif
