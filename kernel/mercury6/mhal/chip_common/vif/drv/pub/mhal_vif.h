#ifndef _CHIP_COMMON_VIF_DRV_PUB_MHAL_VIF_H_
#define _CHIP_COMMON_VIF_DRV_PUB_MHAL_VIF_H_

#include "../../../../include/common/mhal_common.h"
#include "mhal_vif_datatype.h"

MS_S32 MHal_VIF_Init(void);

MS_S32 MHal_VIF_Deinit(void);

MS_S32 MHal_VIF_Reset(void);

MS_S32 MHal_VIF_GroupSetConfig(MHal_VIF_GROUP nVifGroup, MHal_VIF_GroupCfg_t *pstGroupAttr, MHalAllocPhyMem_t *pstAlloc);

MS_S32 MHal_VIF_GroupEnable(MHal_VIF_GROUP nVifGroup);

MS_S32 MHal_VIF_GroupDisable(MHal_VIF_GROUP nVifGroup);

MS_S32 MHal_VIF_DevSetConfig(MHal_VIF_DEV nVifDev, MHal_VIF_DevCfg_t *pstDevAttr);

MS_S32 MHal_VIF_DevEnable(MHal_VIF_DEV nVifDev);

MS_S32 MHal_VIF_DevDisable(MHal_VIF_DEV nVifDev);

MS_S32 MHal_VIF_PipeSetConfig(MHal_VIF_DEV nVifDev, MHal_VIF_PIPE nVifPipe, MHal_VIF_PipeCfg_t *pstPipe);

MS_S32 MHal_VIF_PipeQuery(MHal_VIF_PIPE nVifPipe, MHal_VIF_DEV *pVifDev);

MS_S32 MHal_VIF_PortSetConfig(MHal_VIF_PIPE nVifPipe, MHal_VIF_PORT nVifPort, MHal_VIF_PortCfg_t *pstPort);

MS_S32 MHal_VIF_PortStatQuery(MHal_VIF_PIPE nVifPipe, MHal_VIF_PORT nVifPort, MHal_VIF_PortStat_t *pstStat);

MS_S32 MHal_VIF_QueueFrameBuffer(MHal_VIF_DEV nVifDev, MHal_VIF_PORT nVifPort, const MHal_VIF_RingBufElm_t *ptFbInfo);

MS_S32 MHal_VIF_QueryFrames(MHal_VIF_DEV nVifDev, MHal_VIF_PORT nVifPort, MS_U32 *pNumBuf);

MS_S32 MHal_VIF_DequeueFrameBuffer(MHal_VIF_DEV nVifDev, MHal_VIF_PORT nVifPort, MHal_VIF_RingBufElm_t *ptFbInfo);

MS_S32 MHal_VIF_SetMclk(MHal_VIF_GROUP nVifGroup, MHal_VIF_MclkSource_e nMclk);

MS_S32 MHal_VIF_RegisterEventCallback(MHal_VIF_DEV nVifDev, MHal_VIF_EventType_e eEventType, MHal_VIF_EventCallback_fp CallBack, u32 Param, void *pPrivateData);

MS_S32 MHal_VIF_DevReset(MHal_VIF_DEV nVifDev, MHal_VIF_ResetType_e eResetType);

MS_S32 MHal_VIF_GroupReset(MHal_VIF_GROUP nVifGroup, MHal_VIF_GroupResetType_e eResetType);

MS_S32 MHal_VIF_RegisterGetPtsCallback(MHal_VIF_GetPts_fp pCallBack);

MS_S32 MHal_VIF_SetVIFDev2SensorPadMux(MHal_VIF_GROUP nVifGroup, MHal_VIFDev2SnrPadMux_t *pstMuxCfg);

MS_S32 MHal_VIF_GetVIFDev2SensorPadMux(MHal_VIF_GROUP nVifGroup, MHal_VIFDev2SnrPadMux_t *pstMuxCfg);

MS_S32 MHal_VIF_InputMask(MHal_VIF_DEV nVifDev, MS_BOOL bMask);

MS_S32 MHal_VIF_GetInputMask(MHal_VIF_DEV nVifDev, MS_BOOL *bMask);

MS_U64 MHal_Vif_GetSensorFrmCnt64(MHal_VIF_DEV nVifDev);

#endif
