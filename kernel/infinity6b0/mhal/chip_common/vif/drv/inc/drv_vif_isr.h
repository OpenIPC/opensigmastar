#ifndef _MHAL_CHIP_COMMON_VIF_DRV_INC_DRV_VIF_ISR_H_
#define _MHAL_CHIP_COMMON_VIF_DRV_INC_DRV_VIF_ISR_H_

#include "../../hal/infinity6b0/pub/vif_datatype.h"
#include "drv_vif.h"

struct vif_isr_para
{
    VifRingBufShm_t *ringbuf;
};

void DrvVif_ResetIntStats(void);

int DrvVif_IntShow(VIF_CHANNEL_e ch, char *sBuf, unsigned int nStrLen);

int DrvVif_ISR(VIF_CHANNEL_e eCH, void *para);

#endif
