#ifndef _INTERFACE_INCLUDE_ISP_MI_ISP_INTERNAL_H_
#define _INTERFACE_INCLUDE_ISP_MI_ISP_INTERNAL_H_

#include "../../../mhal/include/common/mhal_cmdq.h"
#include "../../../mhal/include/ispmid/mhal_vpe_isp.h"
#include "../sys/mi_sys_internal.h"
#include "mi_common_datatype.h"
#include "mi_sys_datatype.h"

struct mi_isp_LdcChnParam_s
{
    MHalVpeIspRotationType_e eRotType;
    MI_SYS_WindowRect_t stInputRect;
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
    E_MI_ISP_CBFUNC_MAX = 6,
} mi_isp_CBFuncType_e;

typedef MI_S32 (*MI_ISP_LDC_RESET)(MI_U32);

typedef MI_S32 (*MI_ISP_LDC_PREPARE)(MI_U32, MI_U32, MHAL_CMDQ_CmdqInterface_t *, mi_sys_ChnInputTaskInfo_t *, mi_sys_ChnOutputTaskInfo_t *, MI_SYS_WindowRect_t *);

typedef mi_sys_TaskStatus_e (*MI_ISP_LDC_PROCESS)(MI_U32, MI_U32, MHAL_CMDQ_CmdqInterface_t *, mi_sys_ChnInputTaskInfo_t *, mi_sys_ChnOutputTaskInfo_t *, mi_isp_LdcChnParam_t *);

typedef MI_S32 (*MI_ISP_LDC_BARRIER)(MI_U32, MI_U32, MHAL_CMDQ_CmdqInterface_t *, mi_sys_ChnInputTaskInfo_t *, mi_sys_ChnOutputTaskInfo_t *);

typedef MI_S32 (*MI_ISP_LDC_NOTIFY_FRAME_DONE)(MI_U32, MI_U32, mi_sys_ChnOutputTaskInfo_t *);

MI_S32 mi_isp_RegisterLdcFuncCB(MI_U32 u32DevId, mi_isp_CBFuncType_e eFuncType, void *pfnCBFunction);

MI_S32 mi_isp_UnRegisterLdcFuncCB(MI_U32 u32DevId, mi_isp_CBFuncType_e eFuncType);

#endif
