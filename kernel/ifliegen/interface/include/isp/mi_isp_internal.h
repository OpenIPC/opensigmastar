#ifndef _MI_ISP_INTERNAL_H_
#define _MI_ISP_INTERNAL_H_

typedef struct MHAL_CMDQ_CmdqInterface_s MHAL_CMDQ_CmdqInterface_t;
typedef struct MI_SYS_WindowRect_s MI_SYS_WindowRect_t;
typedef struct mi_isp_LdcChnParam_s mi_isp_LdcChnParam_t;
typedef struct mi_sys_ChnInputTaskInfo_s mi_sys_ChnInputTaskInfo_t;
typedef struct mi_sys_ChnOutputTaskInfo_s mi_sys_ChnOutputTaskInfo_t;

#include "mi_common_datatype.h"
#include "mi_sys_datatype.h"
#include "mi_sys_internal.h"

struct mi_isp_LdcChnParam_s
{
    MI_U32 eRotType;
    MI_SYS_WindowRect_t stInputRect;
    MI_U32 u32PlaneIndex;
};

typedef struct mi_isp_LdcChnParam_s mi_isp_LdcChnParam_t;

typedef enum
{
    E_MI_ISP_CBFUNC_NONE = 0,
    E_MI_ISP_CBFUNC_LDCRESET = 1,
    E_MI_ISP_CBFUNC_LDCPREPARE = 2,
    E_MI_ISP_CBFUNC_LDCPROCESS = 3,
    E_MI_ISP_CBFUNC_LDCBARRIER = 4,
    E_MI_ISP_CBFUNC_LDCNOTIFYFD = 5,
    E_MI_ISP_CBFUNC_LDCSTITCHBARRIER = 6,
    E_MI_ISP_CBFUNC_MAX = 7,
} mi_isp_CBFuncType_e;

typedef MI_S32 (*MI_ISP_LDC_RESET)(MI_U32);

typedef MI_S32 (*MI_ISP_LDC_PREPARE)(MI_U32, MI_U32, MHAL_CMDQ_CmdqInterface_t *, mi_sys_ChnInputTaskInfo_t *, mi_sys_ChnOutputTaskInfo_t *, MI_SYS_WindowRect_t *);

typedef mi_sys_TaskStatus_e (*MI_ISP_LDC_PROCESS)(MI_U32, MI_U32, MHAL_CMDQ_CmdqInterface_t *, mi_sys_ChnInputTaskInfo_t *, mi_sys_ChnOutputTaskInfo_t *, mi_isp_LdcChnParam_t *);

typedef MI_S32 (*MI_ISP_LDC_BARRIER)(MI_U32, MHAL_CMDQ_CmdqInterface_t *);

typedef MI_S32 (*MI_ISP_LDC_NOTIFY_FRAME_DONE)(MI_U32, MI_U32, mi_sys_ChnOutputTaskInfo_t *);

typedef struct
{
    MI_S32 (*mi_isp_RegisterLdcFuncCB)(MI_U32, mi_isp_CBFuncType_e, void *);
    MI_S32 (*mi_isp_UnRegisterLdcFuncCB)(MI_U32, mi_isp_CBFuncType_e);
    MI_S32 (*mi_isp_GetInfoString)(MI_U32, MI_U32, MI_U32, MI_U32, MI_U32, MI_U32, MI_U32, MI_U8 *);
} MI_ISP_InternalApi_t;

extern MI_ISP_InternalApi_t g_miIspInternalApi;

#endif
