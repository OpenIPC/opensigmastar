#ifndef _MHAL_INCLUDE_SENSORIF_MHAL_SENSORIF_H_
#define _MHAL_INCLUDE_SENSORIF_MHAL_SENSORIF_H_

#include "../common/mhal_common.h"
#include "mhal_sensorif_datatype.h"

MS_S32 MHal_SNR_SetOrien(MHal_SNR_PAD_ID_e eSNRPADId, MS_BOOL bMirror, MS_BOOL bFlip);

MS_S32 MHal_SNR_GetOrien(MHal_SNR_PAD_ID_e eSNRPADId, MS_BOOL *bMirror, MS_BOOL *bFlip);

MS_S32 MHal_SNR_SetFPS(MHal_SNR_PAD_ID_e eSNRPADId, MS_U32 fps);

MS_S32 MHal_SNR_GetFPS(MHal_SNR_PAD_ID_e eSNRPADId, MS_U32 *fps);

MS_S32 MHal_SNR_SetRes(MHal_SNR_PAD_ID_e eSNRPADId, MS_U8 u8ResIdx);

MS_S32 MHal_SNR_GetCurRes(MHal_SNR_PAD_ID_e eSNRPADId, MS_U8 *u8CurResIdx, MHal_SNR_Res_t *pstCurRes);

MS_S32 MHal_SNR_GetRes(MHal_SNR_PAD_ID_e eSNRPADId, MS_U8 u8ResIdx, MHal_SNR_Res_t *pstRes);

MS_S32 MHal_SNR_QueryResCount(MHal_SNR_PAD_ID_e eSNRPADId, MS_U32 *pResCount);

MS_S32 MHal_SNR_GetInfo(MHal_SNR_PAD_ID_e eSNRPADId, MHal_SNR_Info_t *pstSnrInfo);

MS_S32 MHal_SNR_GetPlaneInfo(MHal_SNR_PAD_ID_e eSNRPADId, MS_U32 u32PlaneID, MHal_SNR_PlaneInfo_t *pstSnrPlaneInfo);

MS_S32 MHal_SNR_SensorEnable(MHal_SNR_PAD_ID_e eSNRPADId);

MS_S32 MHal_SNR_SensorDisable(MHal_SNR_PAD_ID_e eSNRPADId);

MS_S32 MHal_SNR_SetPlaneMode(MHal_SNR_PAD_ID_e eSNRPADId, MS_U32 u32Enable);

MS_S32 MHal_SNR_GetAnadecSrcAttr(MHal_SNR_PAD_ID_e eSNRPADId, MS_U32 u32PlaneID, MHal_SNR_Anadec_SrcAttr_t *psrcAttr);

MS_S32 MHal_SNR_SetAnadecSrcAttr(MHal_SNR_PAD_ID_e eSNRPADId, MS_U32 u32PlaneID, MHal_SNR_Anadec_SrcAttr_t *psrcAttr);

MS_S32 MHal_SNR_CustFunction(MHal_SNR_PAD_ID_e eSNRPADId, MS_U32 u32CmdID, void *pParam);

MS_S32 MHal_SNR_SwitchSensor(MHal_SNR_PAD_ID_e eSNRPADId, MS_U32 u32SensorId);

MS_S32 MHal_SNR_GetSwitchSensorId(MHal_SNR_PAD_ID_e eSNRPADId, MS_U32 *pu32SensorId);

#endif
