#include "mi_common_datatype.h"
#include "mi_sys_datatype.h"
#include "../common/hal_common/mhal_common.h"
#include "../sys/hal_common/mhal_cmdq.h"
#include "cam_os_wrapper.h"
#include "../../interface/include/internal/kernel/mi_print.h"
#include "../../interface/include/sys/mi_sys_internal_rel.h"
#include "../../interface/include/sys/mi_sys_internal.h"
#include "mi_isp_datatype.h"
#include "../../interface/include/isp/mhal_vpe_isp.h"
#include "../../interface/include/isp/mi_isp_internal.h"
#include "../common/hal_common/hal_isp_cmdq_if.h"
#include "hal_common/ifado/hal_mload.h"
#include "hal_common/drv_mload.h"
#include "hal_common/ifado/hal_isp_af.h"
#include "hal_common/drv_ms_isp_general.h"
#include "hal_common/drv_ms_rwcfg.h"
#include "hal_common/ifado/ifado_reg_isp0.h"
#include "hal_common/ifado/ifado_reg_isp1.h"
#include "hal_common/ifado/ifado_reg_isp2.h"
#include "hal_common/ifado/ifado_reg_isp_af1.h"
#include "hal_common/ifado/ifado_reg_isp_af.h"
#include "hal_common/ifado/ifado_reg_isp_alsc.h"
#include "hal_common/ifado/ifado_reg_isp_ci.h"
#include "hal_common/ifado/ifado_reg_isp_ct_spk.h"
#include "hal_common/ifado/ifado_reg_isp_decomp.h"
#include "hal_common/ifado/ifado_reg_isp_dnr00.h"
#include "hal_common/ifado/ifado_reg_isp_dnr01.h"
#include "hal_common/ifado/ifado_reg_isp_dnr02.h"
#include "hal_common/ifado/ifado_reg_isp_dnr03.h"
#include "hal_common/ifado/ifado_reg_isp_dnr04.h"
#include "hal_common/ifado/ifado_reg_isp_dnr05.h"
#include "hal_common/ifado/ifado_reg_isp_dnr06.h"
#include "hal_common/ifado/ifado_reg_isp_dnr07.h"
#include "hal_common/ifado/ifado_reg_isp_dobc.h"
#include "hal_common/ifado/ifado_reg_isp_dpc.h"
#include "hal_common/ifado/ifado_reg_isp_ee.h"
#include "hal_common/ifado/ifado_reg_isp_fbcd.h"
#include "hal_common/ifado/ifado_reg_isp_gain1.h"
#include "hal_common/ifado/ifado_reg_isp_hdr1.h"
#include "hal_common/ifado/ifado_reg_isp_hdr.h"
#include "hal_common/ifado/ifado_reg_isp_tnr.h"
#include "hal_common/ifado/ifado_reg_isp_log.h"
#include "hal_common/ifado/ifado_reg_isp_lsc.h"
#include "hal_common/ifado/ifado_reg_isp_mlnr0.h"
#include "hal_common/ifado/ifado_reg_isp_mlnr1.h"
#include "hal_common/ifado/ifado_reg_isp_mload.h"
#include "hal_common/ifado/ifado_reg_isp_patgen.h"
#include "hal_common/ifado/ifado_reg_isp_pxl0.h"
#include "hal_common/ifado/ifado_reg_isp_pxl1.h"
#include "hal_common/ifado/ifado_reg_isp_rgbir.h"
#include "hal_common/ifado/ifado_reg_isp_rot.h"
#include "hal_common/ifado/ifado_reg_isp_shp0.h"
#include "hal_common/ifado/ifado_reg_isp_sta.h"
#include "hal_common/ifado/ifado_reg_isp_tnr_log.h"
#include "hal_common/ifado/ifado_reg_isp_wdr0.h"
#include "hal_common/ifado/ifado_reg_isp_wdr1.h"
#include "hal_common/ifado/ifado_reg_isp_wdr2.h"
#include "hal_common/ifado/ifado_reg_isp_wdr3.h"
#include "hal_common/ifado/ifado_reg_isp_wdr4.h"
#include "hal_common/ifado/ifado_reg_isp_wdr5.h"
#include "hal_common/ifado/ifado_reg_isp_wdr6.h"
#include "hal_common/ifado/ifado_reg_isp_xnr.h"
#include "hal_common/ifado/ifado_reg_isp_xvr2.h"
#include "hal_common/ifado/ifado_reg_isp_xvr.h"
#include "hal_common/ifado/ifado_reg_isp_yee0.h"
#include "hal_common/ifado/ifado_reg_isp_yee10.h"
#include "hal_common/ifado/ifado_reg_isp_yee11.h"
#include "hal_common/ifado/ifado_reg_isp_yee12.h"
#include "hal_common/ifado/ifado_reg_isp_yee1.h"
#include "hal_common/ifado/ifado_reg_isp_yee2.h"
#include "hal_common/ifado/ifado_reg_isp_yuv0.h"
#include "hal_common/ifado/hal_isp.h"
#include "hal_common/ifado/hal_isp_shadow.h"
#include "hal_common/drv_isp_shadow.h"
#include "mi_isp_iq_datatype.h"
#include "mi_isp_hw_dep_datatype.h"
#include "hal_common/ifado/iq_apiset.h"
#include "mi_isp_ae_datatype.h"
#include "hal_common/isp_3a_if.h"
#include "mi_sensor_datatype.h"
#include "../sensor/mi/inc/mi_syscfg_sensor_datatype.h"
#include "../../interface/include/sensor/drv_ss_cus_sensor.h"
#include "../sensor/hal/pub/hal_sensor_if_pub.h"
#include "../sensor/hal/chip/ifado/inc/hal_sensor_if.h"
#include "../sensor/drv/inc/sensorif/drv_sensor_if.h"
#include "../../interface/include/sensor/mi_sensor_internal.h"
#include "hal_common/drv_isp.h"
#include "hal_common/libcamera.h"
#include "hal_common/isp_utility.h"
#include "../vif/drv/pub/drv_wdma_isrcb.h"
#include "mi_vif_datatype.h"
#include "../vif/drv/pub/drv_vif_internal.h"
#include "../../interface/include/vif/mi_vif_internal.h"
#include "hal_common/libcamera_private.h"
#include "hal_common/ifado/hal_interrupt_handler.h"
#include "mi_isp_impl_datatype.h"

#define MI_ISP_MAX_DEVICE_NUM 1

MI_BOOL IS_PRINT_MATCH_isp(int level, const char *file, const char *func);

#define MI_PRINT_MATCH IS_PRINT_MATCH_isp

extern MI_ISP_IMPL_ModuleRes_t g_stIspModRes;

MI_S32 mi_isp_RegisterLdcFuncCB(MI_U32 u8DevId, mi_isp_CBFuncType_e eFuncType, void *pfnCBFunction);
MI_S32 mi_isp_UnRegisterLdcFuncCB(MI_U32 u8DevId, mi_isp_CBFuncType_e eFuncType);

MI_S32 mi_isp_RegisterLdcFuncCB(MI_U32 u8DevId, mi_isp_CBFuncType_e eFuncType, void *pfnCBFunction)
{
    MI_ISP_IMPL_ModuleRes_t *pstModuleRes = &g_stIspModRes;

    DBG_ENTER(27, "dev %d, eFuncType %d, pfnCBFunction %px\n", u8DevId, eFuncType, pfnCBFunction);
    if (u8DevId >= MI_ISP_MAX_DEVICE_NUM)
    {
        DBG_ERR(33, "devId %d, no support \n", u8DevId);
        return MI_ERR_ISP_NOT_SUPPORT;
    }
    switch (eFuncType)
    {
        case E_MI_ISP_CBFUNC_LDCRESET:
            pstModuleRes->stLdcFuncCB[u8DevId].pfnLdcRest = (MI_ISP_LDC_RESET)pfnCBFunction;
            break;
        case E_MI_ISP_CBFUNC_LDCPREPARE:
            pstModuleRes->stLdcFuncCB[u8DevId].pfnLdcPrepare = (MI_ISP_LDC_PREPARE)pfnCBFunction;
            break;
        case E_MI_ISP_CBFUNC_LDCPROCESS:
            pstModuleRes->stLdcFuncCB[u8DevId].pfnLdcProcess = (MI_ISP_LDC_PROCESS)pfnCBFunction;
            break;
        case E_MI_ISP_CBFUNC_LDCBARRIER:
            pstModuleRes->stLdcFuncCB[u8DevId].pfnLdcBarrier = (MI_ISP_LDC_BARRIER)pfnCBFunction;
            break;
        case E_MI_ISP_CBFUNC_LDCNOTIFYFD:
            pstModuleRes->stLdcFuncCB[u8DevId].pfnLdcNotifyFD = (MI_ISP_LDC_NOTIFY_FRAME_DONE)pfnCBFunction;
            break;
        case E_MI_ISP_CBFUNC_LDCSTITCHBARRIER:
            pstModuleRes->stLdcFuncCB[u8DevId].pfnLdcStitchBarrier = (MI_ISP_LDC_BARRIER)pfnCBFunction;
            break;
        default:
            DBG_ERR(59, "CBFnucType %d Invalid\n", eFuncType);
            return MI_ERR_ISP_ILLEGAL_PARAM;
    }
    DBG_EXIT_OK(63, "\n");
    return MI_SUCCESS;
}

MI_S32 mi_isp_UnRegisterLdcFuncCB(MI_U32 u8DevId, mi_isp_CBFuncType_e eFuncType)
{
    MI_ISP_IMPL_ModuleRes_t *pstModuleRes = &g_stIspModRes;

    DBG_ENTER(74, "dev %d, eFuncType %d\n", u8DevId, eFuncType);
    if (u8DevId >= MI_ISP_MAX_DEVICE_NUM)
    {
        DBG_ERR(80, "devId %d, no support \n", u8DevId);
        return MI_ERR_ISP_NOT_SUPPORT;
    }
    switch (eFuncType)
    {
        case E_MI_ISP_CBFUNC_LDCRESET:
            pstModuleRes->stLdcFuncCB[u8DevId].pfnLdcRest = NULL;
            break;
        case E_MI_ISP_CBFUNC_LDCPREPARE:
            pstModuleRes->stLdcFuncCB[u8DevId].pfnLdcPrepare = NULL;
            break;
        case E_MI_ISP_CBFUNC_LDCPROCESS:
            pstModuleRes->stLdcFuncCB[u8DevId].pfnLdcProcess = NULL;
            break;
        case E_MI_ISP_CBFUNC_LDCBARRIER:
            pstModuleRes->stLdcFuncCB[u8DevId].pfnLdcBarrier = NULL;
            break;
        case E_MI_ISP_CBFUNC_LDCNOTIFYFD:
            pstModuleRes->stLdcFuncCB[u8DevId].pfnLdcNotifyFD = NULL;
            break;
        case E_MI_ISP_CBFUNC_LDCSTITCHBARRIER:
            pstModuleRes->stLdcFuncCB[u8DevId].pfnLdcStitchBarrier = NULL;
            break;
        default:
            DBG_ERR(106, "CBFnucType %d Invalid\n", eFuncType);
            return MI_ERR_ISP_ILLEGAL_PARAM;
    }
    DBG_EXIT_OK(111, "\n");
    return MI_SUCCESS;
}

mi_isp_internal_api_t g_mi_isp_internal_api = {
    .mi_isp_RegisterLdcFuncCB   = mi_isp_RegisterLdcFuncCB,
    .mi_isp_UnRegisterLdcFuncCB = mi_isp_UnRegisterLdcFuncCB,
};
