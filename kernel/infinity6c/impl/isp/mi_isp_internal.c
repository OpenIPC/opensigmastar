#include "cam_os_wrapper.h"
#include "mi_common_datatype.h"
#include "../../interface/include/internal/kernel/mi_print.h"
#include "mi_sys_datatype.h"
#include "mi_isp_datatype.h"
#include "../../interface/include/isp/mi_isp_internal.h"
#include "mi_isp_impl_datatype.h"

#define MI_ISP_MAX_DEVICE_NUM 1

#define DBG_ERR(line, fmt, args...) \
    MI_SYS_Proc_Print(1, 1, "", "\033[1;31m", fmt, IS_PRINT_MATCH_isp, "", "", line, ##args)

MI_BOOL IS_PRINT_MATCH_isp(int level, const char *file, const char *func);

extern MI_ISP_IMPL_ModuleRes_t g_stIspModRes;

MI_S32 mi_isp_RegisterLdcFuncCB(MI_U32 u32DevId, mi_isp_CBFuncType_e eFuncType, void *pfnCBFunction)
{
    MI_S32                   s32Ret       = MI_SUCCESS;
    MI_ISP_IMPL_ModuleRes_t *pstModuleRes = &g_stIspModRes;

    if (u32DevId >= MI_ISP_MAX_DEVICE_NUM)
    {
        DBG_ERR(37, "devId %d, no support \n", u32DevId);
        return MI_ERR_ISP_NOT_SUPPORT;
    }

    switch (eFuncType)
    {
        case E_MI_ISP_CBFUNC_LDCRESET:
            pstModuleRes->stLdcFuncCB[u32DevId].pfnLdcRest = (MI_ISP_LDC_RESET)pfnCBFunction;
            break;
        case E_MI_ISP_CBFUNC_LDCPREPARE:
            pstModuleRes->stLdcFuncCB[u32DevId].pfnLdcPrepare = (MI_ISP_LDC_PREPARE)pfnCBFunction;
            break;
        case E_MI_ISP_CBFUNC_LDCPROCESS:
            pstModuleRes->stLdcFuncCB[u32DevId].pfnLdcProcess = (MI_ISP_LDC_PROCESS)pfnCBFunction;
            break;
        case E_MI_ISP_CBFUNC_LDCBARRIER:
            pstModuleRes->stLdcFuncCB[u32DevId].pfnLdcBarrier = (MI_ISP_LDC_BARRIER)pfnCBFunction;
            break;
        case E_MI_ISP_CBFUNC_LDCNOTIFYFD:
            pstModuleRes->stLdcFuncCB[u32DevId].pfnLdcNotifyFD = (MI_ISP_LDC_NOTIFY_FRAME_DONE)pfnCBFunction;
            break;
        default:
            DBG_ERR(60, "CBFnucType %d Invalid\n", eFuncType);
            s32Ret = MI_ERR_ISP_ILLEGAL_PARAM;
            break;
    }

    return s32Ret;
}

MI_S32 mi_isp_UnRegisterLdcFuncCB(MI_U32 u32DevId, mi_isp_CBFuncType_e eFuncType)
{
    MI_S32                   s32Ret       = MI_SUCCESS;
    MI_ISP_IMPL_ModuleRes_t *pstModuleRes = &g_stIspModRes;

    if (u32DevId >= MI_ISP_MAX_DEVICE_NUM)
    {
        DBG_ERR(78, "devId %d, no support \n", u32DevId);
        return MI_ERR_ISP_NOT_SUPPORT;
    }

    switch (eFuncType)
    {
        case E_MI_ISP_CBFUNC_LDCRESET:
            pstModuleRes->stLdcFuncCB[u32DevId].pfnLdcRest = NULL;
            break;
        case E_MI_ISP_CBFUNC_LDCPREPARE:
            pstModuleRes->stLdcFuncCB[u32DevId].pfnLdcPrepare = NULL;
            break;
        case E_MI_ISP_CBFUNC_LDCPROCESS:
            pstModuleRes->stLdcFuncCB[u32DevId].pfnLdcProcess = NULL;
            break;
        case E_MI_ISP_CBFUNC_LDCBARRIER:
            pstModuleRes->stLdcFuncCB[u32DevId].pfnLdcBarrier = NULL;
            break;
        case E_MI_ISP_CBFUNC_LDCNOTIFYFD:
            pstModuleRes->stLdcFuncCB[u32DevId].pfnLdcNotifyFD = NULL;
            break;
        default:
            DBG_ERR(101, "CBFnucType %d Invalid\n", eFuncType);
            s32Ret = MI_ERR_ISP_ILLEGAL_PARAM;
            break;
    }

    return s32Ret;
}
