#ifndef _CHIP_COMMON_VIF_DRV_INC_DRV_VIF_FRAME_HANDLER_H_
#define _CHIP_COMMON_VIF_DRV_INC_DRV_VIF_FRAME_HANDLER_H_

#include "cam_os_wrapper.h"
#include "drv_vif.h"

typedef struct
{
    u8 bitMaskShift;
    u32 bitMask;
} Dma_idxInfo;

s32 DrvVifFrameHandlerInit(void);

s32 DrvVifFrameStartHandler(u32 idx, VifRingBufShm_t *pstRingBuf);

s32 DrvVifFrameLineCountHandler(u32 idx, VifRingBufShm_t *pstRingBuf);

#endif
