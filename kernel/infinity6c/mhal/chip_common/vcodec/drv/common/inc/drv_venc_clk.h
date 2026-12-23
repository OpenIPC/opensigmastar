#ifndef _MHAL_CHIP_COMMON_VCODEC_DRV_COMMON_INC_DRV_VENC_CLK_H_
#define _MHAL_CHIP_COMMON_VCODEC_DRV_COMMON_INC_DRV_VENC_CLK_H_

#include "../../../hal/common/inc/mhve_def.h"
#include "drv_venc_module.h"

int DrvVencClkOn(struct venc_device *pstDev, int s32On);

int DrvVencClkInit(venc_clk_type_e eType, struct venc_device *pstDev, int u32ClkRate);

int DrvVencClkDeinit(struct venc_device *pstDev);

int DrvVencClkVenPll(unsigned int u32ClkRate);

int DrvVencClkGetVenpllIndex(venc_clk_type_e eType);

uint32 DrvVencGetMaxClk(venc_clk_type_e e_type);

#endif
