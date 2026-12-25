#ifndef _INTERFACE_INCLUDE_COMMON_MI_COMMON_PROCESS_H_
#define _INTERFACE_INCLUDE_COMMON_MI_COMMON_PROCESS_H_

#include "mi_common_datatype.h"

typedef enum
{
    E_MI_COMMON_RESOURCE_LEVEL_0 = 0,
    E_MI_COMMON_RESOURCE_LEVEL_1 = 1,
    E_MI_COMMON_RESOURCE_LEVEL_2 = 2,
    E_MI_COMMON_RESOURCE_LEVEL_3 = 3,
    E_MI_COMMON_RESOURCE_LEVEL_4 = 4,
    E_MI_COMMON_RESOURCE_LEVEL_5 = 5,
    E_MI_COMMON_RESOURCE_LEVEL_MAX = 6,
} MI_COMMON_ProcessLevel_e;

struct MI_COMMON_ResourceInfo_s
{
    MI_ModuleId_e eModuleId;
    MI_COMMON_ProcessLevel_e eProcessLevel;
    MI_U64 u64Key;
    void *pPrivateData;
    MI_U32 u32DataSize;
    MI_S32 s32Pid;
};

typedef struct MI_COMMON_ResourceInfo_s MI_COMMON_ResourceInfo_t;

MI_U32 MI_COMMON_GetResKeyVal(MI_U8 *u8String);

MI_S32 MI_COMMON_CheckResourceExist(MI_ModuleId_e eModId, MI_U64 u64Key, MI_S32 s32Pid);

MI_S32 MI_COMMON_FindResourcePidByKey(MI_ModuleId_e eModId, MI_U64 u64Key);

MI_S32 MI_COMMON_AddResource(MI_COMMON_ResourceInfo_t *pstResourceInfo);

MI_S32 MI_COMMON_DelResource(MI_COMMON_ResourceInfo_t *pstResourceInfo);

MI_S32 MI_COMMON_ProcessExit(MI_ModuleId_e eModId, MI_S32 s32Pid, MI_S32 (*mi_common_FreeResource)(MI_COMMON_ResourceInfo_t *));

void MI_COMMON_ProcessRegisterEarlyFreeCb(MI_S32 (*pfnEarlyFree)(MI_ModuleId_e eModId, MI_U32 u32Key, void *pPrivateData));

#endif
