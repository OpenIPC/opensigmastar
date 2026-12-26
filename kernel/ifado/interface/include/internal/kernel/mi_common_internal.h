#ifndef _INTERFACE_INCLUDE_INTERNAL_KERNEL_MI_COMMON_INTERNAL_H_
#define _INTERFACE_INCLUDE_INTERNAL_KERNEL_MI_COMMON_INTERNAL_H_

#include "cam_os_wrapper.h"
#include "cam_proc_wrapper.h"
#include "mi_common_datatype.h"

struct MI_DEVICE_Object_s;

void MI_COMMON_ModuleIdToPrefixName(MI_ModuleId_e eModuleId, char *prefix_name);

typedef enum
{
    E_MI_COMMON_CALL_FROM_API = 0,
    E_MI_COMMON_CALL_FROM_IOCTL = 1,
} MI_COMMON_CallFrom_e;

typedef enum
{
    E_MI_MODPARAMTYPE_MI_U8 = 0,
    E_MI_MODPARAMTYPE_MI_U16 = 1,
    E_MI_MODPARAMTYPE_MI_U32 = 2,
    E_MI_MODPARAMTYPE_MI_U64 = 3,
    E_MI_MODPARAMTYPE_MI_S8 = 4,
    E_MI_MODPARAMTYPE_MI_S16 = 5,
    E_MI_MODPARAMTYPE_MI_S32 = 6,
    E_MI_MODPARAMTYPE_MI_S64 = 7,
    E_MI_MODPARAMTYPE_MI_BOOL = 8,
    E_MI_MODPARAMTYPE_MI_VIRT = 9,
} MI_COMMON_ModParamType_e;

struct MI_COMMON_Client_s
{
    struct MI_DEVICE_Object_s *pstDevice;
    int pid;
    int tid;
    void *private;
};

typedef struct MI_COMMON_Client_s MI_COMMON_Client_t;

struct MI_DEVICE_Context_s
{
    const char *strModuleName;
    MI_COMMON_CallFrom_e eFrom;
    CamOsRwsem_t *pstRwsem;
    MI_BOOL bRwsem;
    MI_COMMON_Client_t *pstClient;
};

typedef struct MI_DEVICE_Context_s MI_DEVICE_Context_t;

CamProcEntry_t *MI_DEVICE_GetProcHalDir_Tag(int module_id);

void MI_DEVICE_SetProcHalDir_Tag(int module_id, CamProcEntry_t *pEntry);

#endif
