#ifndef _MHAL_CHIP_COMMON_VIF_DRV_INC_DRV_VIF_ISR_H_
#define _MHAL_CHIP_COMMON_VIF_DRV_INC_DRV_VIF_ISR_H_

#include "../../hal/infinity6c/pub/vif_datatype.h"

void DrvVifResetIntStats(void);

int DrvVifIntShow(VifChannel_e ch, char *sBuf, unsigned int nStrLen);

int DrvVifItuTdmIsr(VifChannel_e eCH, void *para);

#endif
