#ifndef _MHAL_INCLUDE_VIF_MHAL_VIF_H_
#define _MHAL_INCLUDE_VIF_MHAL_VIF_H_

#include "mhal_common.h"
#include "mhal_vif_datatype.h"

MS_S32 MHal_VIF_Init(void);

MS_S32 MHal_VIF_Deinit(void);

MS_S32 MHal_VIF_DevSetConfig(MHal_VIF_DEV, MHal_VIF_DevCfg_t *, MHalAllocPhyMem_t *);

MS_S32 MHal_VIF_DevEnable(MHal_VIF_DEV);

MS_S32 MHal_VIF_DevDisable(MHal_VIF_DEV);

MS_S32 MHal_VIF_ChnSetConfig(MHal_VIF_CHN, MHal_VIF_ChnCfg_t *);

MS_S32 MHal_VIF_ChnEnable(MHal_VIF_CHN);

MS_S32 MHal_VIF_ChnDisable(MHal_VIF_CHN);

MS_S32 MHal_VIF_ChnQuery(MHal_VIF_CHN, MHal_VIF_ChnStat_t *);

MS_S32 MHal_VIF_SubChnSetConfig(MHal_VIF_CHN, MHal_VIF_SubChnCfg_t *);

MS_S32 MHal_VIF_SubChnEnable(MHal_VIF_CHN);

MS_S32 MHal_VIF_SubChnDisable(MHal_VIF_CHN);

MS_S32 MHal_VIF_SubChnQuery(MHal_VIF_CHN, MHal_VIF_ChnStat_t *);

MS_S32 MHal_VIF_QueueFrameBuffer(MHal_VIF_CHN, MHal_VIF_PORT, const MHal_VIF_RingBufElm_t *);

MS_S32 MHal_VIF_QueryFrames(MHal_VIF_CHN, MHal_VIF_PORT, MS_U32 *);

MS_S32 MHal_VIF_DequeueFrameBuffer(MHal_VIF_CHN, MHal_VIF_PORT, MHal_VIF_RingBufElm_t *);

MS_S32 MHal_VIF_StopMCU(void);

MS_S32 MHal_VIF_RegisterEventCallback(MHal_VIF_CHN, MHal_VIF_EventType_e, MHal_VIF_EventCallback_fp, unsigned int, void *);

MS_S32 MHal_VIF_RegisterGetPtsCallback(MHal_VIF_GetPts_fp);

MS_S32 MHal_VIF_SetVIFDev2SensorPadMux(MHal_VIFDev2SnrPadMuxConf_t *, MS_U8);

MS_S32 MHal_VIF_InputMask(MHal_VIF_CHN, MS_BOOL);

#endif
