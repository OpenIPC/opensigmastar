#ifndef _MHAL_INCLUDE_VIF_MHAL_VIF_H_
#define _MHAL_INCLUDE_VIF_MHAL_VIF_H_

#include "../../chip_common/vif/drv/pub/mhal_vif_datatype.h"
#include "../common/mhal_common.h"
#include "cam_os_wrapper.h"
#include <linux/types.h>

MS_S32 MHal_VIF_Init(void);

MS_S32 MHal_VIF_Deinit(void);

MS_S32 MHal_VIF_GroupSetConfig(MHal_VIF_GROUP nVifGroup, MHal_VIF_GroupCfg_t *pstGroupAttr, MHalAllocPhyMem_t *pstAlloc);

MS_S32 MHal_VIF_GroupEnable(MHal_VIF_GROUP nVifGroup);

MS_S32 MHal_VIF_GroupDisable(MHal_VIF_GROUP nVifGroup);

MS_S32 MHal_VIF_DevSetConfig(MHal_VIF_DEV nVifDev, MHal_VIF_DevCfg_t *pstDevAttr);

MS_S32 MHal_VIF_DevEnable(MHal_VIF_DEV nVifDev);

MS_S32 MHal_VIF_DevDisable(MHal_VIF_DEV nVifDev);

MS_S32 MHal_VIF_PipeSetConfig(MHal_VIF_DEV nVifDev, MHal_VIF_PIPE nVifPipe, MHal_VIF_PipeCfg_t *pstPipe);

MS_S32 MHal_VIF_PortSetConfig(MHal_VIF_PIPE nVifPipe, MHal_VIF_PORT nVifPort, MHal_VIF_PortCfg_t *pstPort);

MS_S32 MHal_VIF_PortStatQuery(MHal_VIF_PIPE nVifPipe, MHal_VIF_PORT nVifPort, MHal_VIF_PortStat_t *pstStat);

MS_S32 MHal_VIF_QueueFrameBuffer(MHal_VIF_DEV nVifDev, MHal_VIF_PORT nVifPort, const MHal_VIF_RingBufElm_t *ptFbInfo);

MS_S32 MHal_VIF_QueryFramesInfo(MHal_VIF_PIPE nVifPipe, MHal_VIF_PORT nVifPort, MHal_VIF_FrameInfo_t *pFrameInfo);

MS_S32 MHal_VIF_DevReset(MHal_VIF_DEV nVifDev, MHal_VIF_ResetType_e eResetType);

MS_S32 MHal_VIF_RegisterEventCallback(MHal_VIF_DEV nVifDev, MHal_VIF_EventType_e eEventType, MHal_VIF_EventCallback_fp CallBack, u32 Param, void *pPrivateData);

MS_S32 MHal_VIF_RegisterFrameEventCallback(MHal_VIF_PIPE nVifPipe, MHal_VIF_PORT nVifPort, MHal_VIF_FrameEventType_e eEventType, MHal_VIF_FrameEventCallback_fp CallBack, u32 Param, void *pPrivateData);

MS_S32 MHal_VIF_RegisterGetPtsCallback(MHal_VIF_GetPts_fp pCallBack);

MS_S32 MHal_VIF_GetVIFDev2SensorPadMux(MHal_VIF_GROUP nVifGroup, MHal_VIFDev2SnrPadMux_t *pstMuxCfg);

MS_S32 MHal_VIF_InputMask(MHal_VIF_DEV nVifDev, MS_BOOL bMask);

MS_S32 MHal_VIF_GetInputMask(MHal_VIF_DEV nVifDev, MS_BOOL *bMask);

MS_S32 MHal_VIF_PatGenCfg(u32 u32Group, MHal_VifPatGenCfg_t *tVifPatGen);

MS_S32 MHal_VIF_DataGenEnable(MHal_VIF_GROUP nVifGroup, MS_U8 Enable);

MS_S32 Mhal_VIF_DevSelectAFifo(MHal_VIF_DEV nVifDev, MHal_AFIFO_ID_e FifoID, bool IsMerged);

MS_S32 Mhal_VIF_DevGetAFifoID(MHal_VIF_DEV nVifDev, MHal_AFIFO_ID_e *AFifoID);

MS_S32 Mhal_VIF_GetAFifoInfo(MHal_AFIFO_ID_e AFifoID, MHal_VIF_FIFO_Info_t *FifoInfo);

MS_S32 Mhal_VIF_GetRealTimePipeSourceInfo(MHal_VIF_PIPE nVifPipe, MHal_VIF_DEV *nVifDev);

#endif
