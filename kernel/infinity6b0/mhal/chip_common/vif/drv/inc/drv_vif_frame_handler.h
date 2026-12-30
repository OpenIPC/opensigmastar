#ifndef _MHAL_CHIP_COMMON_VIF_DRV_INC_DRV_VIF_FRAME_HANDLER_H_
#define _MHAL_CHIP_COMMON_VIF_DRV_INC_DRV_VIF_FRAME_HANDLER_H_

#include "drv_vif.h"

typedef struct
{
    unsigned char bitMaskShift;
    unsigned int bitMask;
} Dma_idxInfo;

int DrvVifFrameHandlerInit(void);

int DrvVifFrameStartHandler(unsigned int idx, VifRingBufShm_t *pstRingBuf);

int DrvVifFrameLineCountHandler(unsigned int idx, VifRingBufShm_t *pstRingBuf);

#endif
