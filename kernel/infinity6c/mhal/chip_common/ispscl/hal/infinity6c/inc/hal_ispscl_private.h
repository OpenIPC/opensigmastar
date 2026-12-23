#ifndef _MHAL_CHIP_COMMON_ISPSCL_HAL_INFINITY6C_INC_HAL_ISPSCL_PRIVATE_H_
#define _MHAL_CHIP_COMMON_ISPSCL_HAL_INFINITY6C_INC_HAL_ISPSCL_PRIVATE_H_

#include "../../../../common/hal_isp_cmdq_if.h"
#include "../pub/infinity6c_reg_isp0.h"
#include "../pub/infinity6c_reg_isp1.h"
#include "../pub/infinity6c_reg_isp_vif.h"
#include "../pub/infinity6c_reg_isp_xvr.h"
#include "cam_os_wrapper.h"

typedef struct
{
    volatile infinity6c_reg_isp0 *isp0_cfg;
    volatile infinity6c_reg_isp1 *isp1_cfg;
    volatile infinity6c_reg_isp_xvr *isp_xvr_cfg;
    volatile infinity6c_reg_isp_vif *isp_vif_cfg;
    IspCmdqIf_t *pIspSclHalRegCmdQ;
    u32 nDevId;
} IspScl_Hal_Handle_t;

#endif
