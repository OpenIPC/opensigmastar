#ifndef _MHAL_CHIP_COMMON_VIF_DRV_PUB_MHAL_VIF_H_
#define _MHAL_CHIP_COMMON_VIF_DRV_PUB_MHAL_VIF_H_

#include "../../../../include/common/mhal_common.h"
#include "mhal_vif_datatype.h"

MS_S32 MHal_VIF_DevSetConfig(MHal_VIF_DEV u32VifDev, MHal_VIF_DevCfg_t *pstDevAttr, MHalAllocPhyMem_t *pstAlloc);

MS_S32 MHal_VIF_DevEnable(MHal_VIF_DEV u32VifDev);

MS_S32 MHal_VIF_DevDisable(MHal_VIF_DEV u32VifDev);

MS_S32 MHal_VIF_ChnSetConfig(MHal_VIF_CHN u32VifChn, MHal_VIF_ChnCfg_t *pstAttr);

MS_S32 MHal_VIF_ChnEnable(MHal_VIF_CHN u32VifChn);

MS_S32 MHal_VIF_ChnDisable(MHal_VIF_CHN u32VifChn);

MS_S32 MHal_VIF_QueueFrameBuffer(MHal_VIF_CHN u32VifChn, MHal_VIF_PORT u32ChnPort, const MHal_VIF_RingBufElm_t *ptFbInfo);

MS_S32 MHal_VIF_QueryFrames(MHal_VIF_CHN u32VifChn, MHal_VIF_PORT u32ChnPort, MS_U32 *pNumBuf);

MS_S32 MHal_VIF_DequeueFrameBuffer(MHal_VIF_CHN u32VifChn, MHal_VIF_PORT u32ChnPort, MHal_VIF_RingBufElm_t *ptFbInfo);

MS_S32 MHal_VIF_InputMask(MHal_VIF_CHN u32VifChn, MS_BOOL bMask);

#endif
