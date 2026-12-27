#ifndef _MI_SYS_INTERNAL_REL_H_
#define _MI_SYS_INTERNAL_REL_H_

typedef struct mi_sys_AllocInfo_s mi_sys_AllocInfo_t;
typedef struct mi_sys_DebugHandle_s mi_sys_DebugHandle_t;
typedef struct mi_sys_ModuleDevInfoRel_s mi_sys_ModuleDevInfoRel_t;
typedef struct mi_sys_ModuleDevProcDbgFsCmd_s mi_sys_ModuleDevProcDbgFsCmd_t;
typedef struct mi_sys_ModuleDevProcfsOps_s mi_sys_ModuleDevProcfsOps_t;

#include "cam_proc_wrapper.h"
#include "mi_common_datatype.h"

typedef void *MI_SYS_DRV_HANDLE;

struct mi_sys_AllocInfo_s
{
    MI_BOOL bTail;
    MI_U32 u32Align;
};

typedef struct mi_sys_AllocInfo_s mi_sys_AllocInfo_t;

struct mi_sys_DebugHandle_s
{
    MI_S32 (*OnPrintOut)(struct mi_sys_DebugHandle_s, char *, ...);
    void *file;
};

typedef struct mi_sys_DebugHandle_s mi_sys_DebugHandle_t;

struct mi_sys_ModuleDevProcfsOps_s
{
    MI_S32 (*OnDumpDevAttr)(mi_sys_DebugHandle_t, MI_U8, void *);
    MI_S32 (*OnDumpChannelAttr)(mi_sys_DebugHandle_t, MI_U8, void *);
    MI_S32 (*OnDumpInputPortAttr)(mi_sys_DebugHandle_t, MI_U8, void *);
    MI_S32 (*OnDumpOutPortAttr)(mi_sys_DebugHandle_t, MI_U8, void *);
    MI_S32 (*OnHelp)(mi_sys_DebugHandle_t, MI_U8, void *);
    MI_S32 (*OnExecCmd)(mi_sys_DebugHandle_t, MI_U8, MI_U8, MI_U8 **, void *);
    void (*OnDbgHalInit)(void);
    void (*OnDbgHalDeInit)(void);
};

typedef struct mi_sys_ModuleDevProcfsOps_s mi_sys_ModuleDevProcfsOps_t;

struct mi_sys_ModuleDevProcDbgFsCmd_s
{
    char *pu8Cmd;
    MI_S32 (*fpExecCmd)(mi_sys_DebugHandle_t, MI_U8, MI_U8, MI_U8 **, void *);
};

typedef struct mi_sys_ModuleDevProcDbgFsCmd_s mi_sys_ModuleDevProcDbgFsCmd_t;

struct mi_sys_ModuleDevInfoRel_s
{
    MI_ModuleId_e eModuleId;
    MI_U8 u8DevId;
    MI_U64 u64DevAddrRange;
};

typedef struct mi_sys_ModuleDevInfoRel_s mi_sys_ModuleDevInfoRel_t;

void MI_SYS_PROC_BugOn(MI_U32 u32Line);

CamProcEntry_t *MI_DEVICE_GetSelfDir_scl(void);

CamProcEntry_t *MI_DEVICE_GetSelfDir_rgn(void);

CamProcEntry_t *MI_DEVICE_GetSelfDir_sensor(void);

CamProcEntry_t *MI_DEVICE_GetSelfDir_ai(void);

CamProcEntry_t *MI_DEVICE_GetSelfDir_ao(void);

CamProcEntry_t *MI_DEVICE_GetSelfDir_vif(void);

CamProcEntry_t *MI_DEVICE_GetSelfDir_vdf(void);

CamProcEntry_t *MI_DEVICE_GetSelfDir_ive(void);

CamProcEntry_t *MI_DEVICE_GetSelfDir_sys(void);

CamProcEntry_t *MI_DEVICE_GetSelfDir_vdisp(void);

CamProcEntry_t *MI_DEVICE_GetSelfDir_dummy(void);

CamProcEntry_t *MI_DEVICE_GetSelfDir_venc(void);

CamProcEntry_t *MI_DEVICE_GetSelfDir_fb(void);

CamProcEntry_t *MI_DEVICE_GetSelfDir_disp(void);

CamProcEntry_t *MI_DEVICE_GetSelfDir_ipu(void);

CamProcEntry_t *MI_DEVICE_GetSelfDir_isp(void);

#endif
