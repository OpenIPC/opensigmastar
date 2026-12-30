#include <linux/module.h>
#include "../../pub/mhal_vif.h"

MS_S32 MHal_VIF_Init(void);
MS_S32 MHal_VIF_Deinit(void);
MS_S32 MHal_VIF_Reset(void);
MS_S32 MHal_VIF_RegisterEventCallback(MHal_VIF_CHN u32VifChn, MHal_VIF_EventType_e eEventType, MHal_VIF_EventCallback_fp CallBack, u32 Param, void *pPrivateData);
MS_S32 MHal_VIF_RegisterGetPtsCallback(MHal_VIF_GetPts_fp pCallBack);
MS_S32 MHal_VIF_SetVIFDev2SensorPadMux(MHal_VIFDev2SnrPadMuxConf_t *pstVIFDevMap, MS_U8 u8Length);
MS_S32 MHal_VIF_GetVIFDev2SensorPadMux(MHal_VIFDev2SnrPadMuxConf_t *pstVIFDevMap, MS_U8 u8Length);
MS_S32 MHal_VIF_GetInputMask(MHal_VIF_CHN u32VifChn, MS_BOOL *bMask);
MS_U64 MHal_Vif_GetSensorFrmCnt64(MS_U32 u32VifChn);
MS_S32 MHal_VIF_ChnQuery(MHal_VIF_CHN u32VifChn, MHal_VIF_ChnStat_t *pstStat);
MS_S32 MHal_VIF_SubChnSetConfig(MHal_VIF_CHN u32VifChn, MHal_VIF_SubChnCfg_t *pstAttr);
MS_S32 MHal_VIF_SubChnEnable(MHal_VIF_CHN u32VifChn);
MS_S32 MHal_VIF_SubChnDisable(MHal_VIF_CHN u32VifChn);
MS_S32 MHal_VIF_SubChnQuery(MHal_VIF_CHN u32VifChn, MHal_VIF_ChnStat_t *pstStat);
MS_S32 MHal_VIF_StartMCU(void);
MS_S32 MHal_VIF_StopMCU(void);
MS_S32 MHal_VIF_ChnReset(MHal_VIF_CHN u32VifChn, MHal_VIF_ResetType_e eResetType);

EXPORT_SYMBOL(MHal_VIF_Init);
EXPORT_SYMBOL(MHal_VIF_Deinit);
EXPORT_SYMBOL(MHal_VIF_Reset);
EXPORT_SYMBOL(MHal_VIF_DevSetConfig);
EXPORT_SYMBOL(MHal_VIF_DevEnable);
EXPORT_SYMBOL(MHal_VIF_DevDisable);
EXPORT_SYMBOL(MHal_VIF_QueueFrameBuffer);
EXPORT_SYMBOL(MHal_VIF_QueryFrames);
EXPORT_SYMBOL(MHal_VIF_DequeueFrameBuffer);
EXPORT_SYMBOL(MHal_VIF_RegisterEventCallback);
EXPORT_SYMBOL(MHal_VIF_RegisterGetPtsCallback);
EXPORT_SYMBOL(MHal_VIF_SetVIFDev2SensorPadMux);
EXPORT_SYMBOL(MHal_VIF_GetVIFDev2SensorPadMux);
EXPORT_SYMBOL(MHal_VIF_InputMask);
EXPORT_SYMBOL(MHal_VIF_GetInputMask);
EXPORT_SYMBOL(MHal_Vif_GetSensorFrmCnt64);
EXPORT_SYMBOL(MHal_VIF_ChnSetConfig);
EXPORT_SYMBOL(MHal_VIF_ChnEnable);
EXPORT_SYMBOL(MHal_VIF_ChnDisable);
EXPORT_SYMBOL(MHal_VIF_ChnQuery);
EXPORT_SYMBOL(MHal_VIF_SubChnSetConfig);
EXPORT_SYMBOL(MHal_VIF_SubChnEnable);
EXPORT_SYMBOL(MHal_VIF_SubChnDisable);
EXPORT_SYMBOL(MHal_VIF_SubChnQuery);
EXPORT_SYMBOL(MHal_VIF_StartMCU);
EXPORT_SYMBOL(MHal_VIF_StopMCU);
EXPORT_SYMBOL(MHal_VIF_ChnReset);
