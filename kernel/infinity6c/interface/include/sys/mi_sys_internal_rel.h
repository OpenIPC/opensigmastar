#ifndef _INTERFACE_INCLUDE_SYS_MI_SYS_INTERNAL_REL_H_
#define _INTERFACE_INCLUDE_SYS_MI_SYS_INTERNAL_REL_H_

#include "../../../mhal/include/common/mhal_common.h"
#include "mi_common_datatype.h"

typedef void *MI_SYS_DRV_HANDLE;

struct MI_SYS_AllocInfo_s
{
    MI_BOOL bTail;
    MI_U32 u32Align;
};

typedef struct MI_SYS_AllocInfo_s MI_SYS_AllocInfo_t;

struct MI_SYS_DEBUG_HANDLE_s
{
    MI_S32 (*OnPrintOut)(struct MI_SYS_DEBUG_HANDLE_s, char *, ...);
    void *file;
};

typedef struct MI_SYS_DEBUG_HANDLE_s MI_SYS_DEBUG_HANDLE_t;

struct mi_sys_ModuleDevProcfsOps_s
{
    MI_S32 (*OnDumpDevAttr)(MI_SYS_DEBUG_HANDLE_t, MI_U32, void *);
    MI_S32 (*OnDumpChannelAttr)(MI_SYS_DEBUG_HANDLE_t, MI_U32, void *);
    MI_S32 (*OnDumpInputPortAttr)(MI_SYS_DEBUG_HANDLE_t, MI_U32, void *);
    MI_S32 (*OnDumpOutPortAttr)(MI_SYS_DEBUG_HANDLE_t, MI_U32, void *);
    MI_S32 (*OnHelp)(MI_SYS_DEBUG_HANDLE_t, MI_U32, void *);
    MI_S32 (*OnExecCmd)(MI_SYS_DEBUG_HANDLE_t, MI_U32, MI_U8, MI_U8 **, void *);
};

typedef struct mi_sys_ModuleDevProcfsOps_s mi_sys_ModuleDevProcfsOps_t;

struct MI_ModuleDev_Proc_DbgFsCmd_s
{
    char *pu8Cmd;
    MI_S32 (*fpExecCmd)(MI_SYS_DEBUG_HANDLE_t, MI_U32, MI_U8, MI_U8 **, void *);
};

typedef struct MI_ModuleDev_Proc_DbgFsCmd_s MI_ModuleDev_Proc_DbgFsCmd_t;

struct mi_sys_ModuleDevInfoRel_s
{
    MI_ModuleId_e eModuleId;
    MI_U32 u32DevId;
    MI_U64 u64DevAddrRange;
};

typedef struct mi_sys_ModuleDevInfoRel_s mi_sys_ModuleDevInfoRel_t;

MI_S32 mi_sys_VFlushInvCache(void *pVirtAddr, MI_U32 u32Size);

MI_S32 mi_sys_UnRegisterDev(MI_SYS_DRV_HANDLE miSysDrvHandle);

MI_S32 mi_sys_GetModuleMMaHeapName(MI_SYS_DRV_HANDLE miSysDrvHandle, MI_U8 *pu8MmaHeapName, MS_U32 u32MmaHeapNameSize, MI_U32 u32MmaSize);

void *mi_sys_Vmap(MI_PHY u64PhyAddr, MI_U32 u32Size, MI_BOOL bCache);

MI_S32 mi_sys_PrivateDevChnHeapFree(MI_SYS_DRV_HANDLE miSysDrvHandle, MI_S32 s32ChnId, MI_PHY phyAddr);

void mi_sys_UnVmap(void *pVirtAddr);

MI_S32 mi_sys_MMA_Free(MI_PHY phyAddr);

MI_S32 mi_sys_MMA_Alloc(MI_U8 *u8MMAHeapName, MI_U8 *bufName, MI_U32 u32blkSize, MI_PHY *phyAddr);

#endif
