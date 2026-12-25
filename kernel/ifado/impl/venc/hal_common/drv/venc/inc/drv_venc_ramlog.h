#ifndef _IMPL_VENC_HAL_COMMON_DRV_VENC_INC_DRV_VENC_RAMLOG_H_
#define _IMPL_VENC_HAL_COMMON_DRV_VENC_INC_DRV_VENC_RAMLOG_H_

#include "../../../hal/common/inc/mhve_def.h"
#include "drv_venc_dev.h"

E_CODEC_RET DrvVencRamlogRegist(ST_DrvVencDev *pstDrvVencDev);

E_CODEC_RET DrvVencRamlogUnRegist(ST_DrvVencDev *pstDrvVencDev);

E_CODEC_RET DrvVencRamlogInit(void);

E_CODEC_RET DrvVencRamlogDeInit(void);

E_CODEC_RET DrvVencStarRamlogthread(uint8 *u8Path);

#endif
