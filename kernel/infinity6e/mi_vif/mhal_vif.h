#ifndef _MHAL_VIF_H_
#define _MHAL_VIF_H_


MS_S32 MHal_VIF_Init(void);

MS_S32 MHal_VIF_Deinit(void);

MS_S32 MHal_VIF_DevSetConfig(MHal_VIF_DEV u32VifDev, MHal_VIF_DevCfg_t *pstDevAttr, MHalAllocPhyMem_t *pstAlloc);

MS_S32 MHal_VIF_DevEnable(MHal_VIF_DEV u32VifDev);

MS_S32 MHal_VIF_DevDisable(MHal_VIF_DEV u32VifDev);

MS_S32 MHal_VIF_ChnSetConfig(MHal_VIF_CHN u32VifChn, MHal_VIF_ChnCfg_t *pstAttr);

MS_S32 MHal_VIF_ChnEnable(MHal_VIF_CHN u32VifChn);

MS_S32 MHal_VIF_ChnDisable(MHal_VIF_CHN u32VifChn);

MS_S32 MHal_VIF_ChnQuery(MHal_VIF_CHN u32VifChn, MHal_VIF_ChnStat_t *pstStat);

MS_S32 MHal_VIF_SubChnQuery(MHal_VIF_CHN u32VifChn, MHal_VIF_ChnStat_t *pstStat);

MS_S32 MHal_VIF_QueueFrameBuffer(MHal_VIF_CHN u32VifChn, MHal_VIF_PORT u32ChnPort, const MHal_VIF_RingBufElm_t *ptFbInfo);

MS_S32 MHal_VIF_QueryFrames(MHal_VIF_CHN u32VifChn, MHal_VIF_PORT u32ChnPort, MS_U32 *pNumBuf);

MS_S32 MHal_VIF_DequeueFrameBuffer(MHal_VIF_CHN u32VifChn, MHal_VIF_PORT u32ChnPort, MHal_VIF_RingBufElm_t *ptFbInfo);

MS_S32 MHal_VIF_ChnReset(MHal_VIF_CHN u32VifChn, MHal_VIF_ResetType_e eResetType);

MS_S32 MHal_VIF_StopMCU(void);

MS_S32 MHal_VIF_RegisterEventCallback(MHal_VIF_CHN u32VifChn, MHal_VIF_EventType_e eEventType, MHal_VIF_EventCallback_fp CallBack, u32 Param, void *pPrivateData);

MS_S32 MHal_VIF_RegisterGetPtsCallback(MHal_VIF_GetPts_fp pCallBack);

MS_S32 MHal_VIF_SetVIFDev2SensorPadMux(MHal_VIFDev2SnrPadMuxConf_t *pstVIFDevMap, MS_U8 u8Length);

MS_S32 MHal_VIF_GetVIFDev2SensorPadMux(MHal_VIFDev2SnrPadMuxConf_t *pstVIFDevMap, MS_U8 u8Length);

MS_S32 MHal_VIF_InputMask(MHal_VIF_CHN u32VifChn, MS_BOOL bMask);

MS_S32 MHal_VIF_GetInputMask(MHal_VIF_CHN u32VifChn, MS_BOOL *bMask);

MS_U64 MHal_Vif_GetSensorFrmCnt64(MS_U32 u32VifChn);

#endif
