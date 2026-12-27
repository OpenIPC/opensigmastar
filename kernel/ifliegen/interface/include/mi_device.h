#ifndef _MI_DEVICE_H_
#define _MI_DEVICE_H_

#include "cam_device_wrapper.h"
#include "cam_os_wrapper.h"
#include "cam_proc_wrapper.h"
#include "mi_common_datatype.h"
#include "mi_common_internal.h"

typedef struct
{
    MI_COMMON_Client_t stClient;
    struct module *    owner;
} MI_DEVICE_File_t;

typedef MI_S32 (*MI_DEVICE_WrapperFunction_t)(struct MI_DEVICE_Context_s *, void *);

struct MI_DEVICE_IoctlWrapper_s
{
    MI_DEVICE_WrapperFunction_t ioctl_func;
    MI_U32 u32IoctlSize;
};

typedef struct MI_DEVICE_IoctlWrapper_s MI_DEVICE_IoctlWrapper_t;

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
    unsigned int table_size;
    unsigned int ut_table_size;
    void (*connected)(MI_COMMON_Client_t *);
    void (*disconnected)(MI_COMMON_Client_t *);
    int (*resume)(void);
    int (*suspend)(void);
    int (*resume_early)(void);
    int (*suspend_late)(void);
    CamOsRwsem_t *pstRwsem;
};

typedef struct MI_DEVICE_Object_s MI_DEVICE_Object_t;

CamProcEntry_t *MI_DEVICE_GetProcModuleDir(void);
CamProcEntry_t *MI_DEVICE_GetProcCommonModuleDir(void);
CamProcEntry_t *MI_DEVICE_GetProcHalDir_Tag(int module_id);
void MI_DEVICE_SetProcHalDir_Tag(int module_id, CamProcEntry_t *pEntry);
void MI_DEVICE_VersionShow(CamProcSeqFile_t *m, void *pData);
void MI_DEVICE_DebugShow(CamProcSeqFile_t *m, void *pData);
void MI_DEVICE_DebugWrite(char *pBuf, int nLen, void *pData);
void MI_DEVICE_NumberShow(CamProcSeqFile_t *m, void *pData);
void MI_DEVICE_NumberWrite(char *pBuf, int nLen, void *pData);
struct CamClass *MI_DEVICE_GetClass(void);
int MI_DEVICE_Register(MI_DEVICE_Object_t *device);
void MI_DEVICE_Unregister(MI_DEVICE_Object_t *device);
void MI_DEVICE_NotifyMiSysExit(void);
MI_BOOL MI_DEVICE_IsCurrentExiting(void);
int MI_DEVICE_IsMmExist(void);
int MI_DEVICE_GetPid(void);
int MI_DEVICE_GetTgid(void);
void MI_COMMON_RecodeTimeStamp(int mark, const char *name);

#endif
