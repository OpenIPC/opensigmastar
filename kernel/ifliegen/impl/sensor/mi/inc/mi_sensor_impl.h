#ifndef _MI_SENSOR_IMPL_H_
#define _MI_SENSOR_IMPL_H_

typedef struct MI_SNR_Anadec_SrcAttr_s MI_SNR_Anadec_SrcAttr_t;
typedef struct MI_SNR_PADInfo_s MI_SNR_PADInfo_t;
typedef struct MI_SNR_PlaneInfo_s MI_SNR_PlaneInfo_t;
typedef struct MI_SNR_Res_s MI_SNR_Res_t;

#include "mi_common_datatype.h"
#include "mi_sensor_datatype.h"
#include "mi_common_internal.h"

MI_S32 MI_SENSOR_IMPL_LoadExternalConfig(void);

MI_S32 MI_SENSOR_IMPL_Insmod(void);

MI_S32 MI_SENSOR_IMPL_Rmmod(void);

MI_S32 MI_SENSOR_IMPL_Init(void);

MI_S32 MI_SENSOR_IMPL_DeInit(void);

MI_S32 MI_SENSOR_IMPL_Enable(MI_SNR_PADID ePADId, const MI_COMMON_Client_t *pstClient);

MI_S32 MI_SENSOR_IMPL_Disable(MI_SNR_PADID ePADId, const MI_COMMON_Client_t *pstClient);

void MI_SENSOR_IMPL_ClientExit(const MI_COMMON_Client_t *pstClient);

MI_S32 MI_SENSOR_IMPL_GetPadInfo(MI_SNR_PADID ePADId, MI_SNR_PADInfo_t *pstPadInfo);

MI_S32 MI_SENSOR_IMPL_GetPlaneInfo(MI_SNR_PADID ePADId, MI_U32 u32PlaneID, MI_SNR_PlaneInfo_t *pstPlaneInfo);

MI_S32 MI_SENSOR_IMPL_GetFps(MI_SNR_PADID ePADId, MI_U32 *pFps);

MI_S32 MI_SENSOR_IMPL_SetFps(MI_SNR_PADID ePADId, MI_U32 u32Fps);

MI_S32 MI_SENSOR_IMPL_GetAnadecSrcType(MI_SNR_PADID ePADId, MI_U32 u32PlaneID, MI_SNR_Anadec_SrcAttr_t *pstSrcAttr);

MI_S32 MI_SENSOR_IMPL_SetAnadecSrcType(MI_SNR_PADID ePADId, MI_U32 u32PlaneID, MI_SNR_Anadec_SrcAttr_t *pstSrcAttr);

MI_S32 MI_SENSOR_IMPL_QueryResCount(MI_SNR_PADID ePADId, MI_U32 *pResCount);

MI_S32 MI_SENSOR_IMPL_GetRes(MI_SNR_PADID ePADId, MI_U8 u8ResIdx, MI_SNR_Res_t *pstRes);

MI_S32 MI_SENSOR_IMPL_GetCurRes(MI_SNR_PADID ePADId, MI_U8 *pu8CurResIdx, MI_SNR_Res_t *pstCurRes);

MI_S32 MI_SENSOR_IMPL_SetRes(MI_SNR_PADID ePADId, MI_U8 u8ResIdx);

MI_S32 MI_SENSOR_IMPL_SetOrien(MI_SNR_PADID ePADId, MI_BOOL bMirror, MI_BOOL bFlip);

MI_S32 MI_SENSOR_IMPL_GetOrien(MI_SNR_PADID ePADId, MI_BOOL *pbMirror, MI_BOOL *pbFlip);

MI_S32 MI_SENSOR_IMPL_SetPlaneMode(MI_SNR_PADID ePADId, MI_BOOL bEnable);

MI_S32 MI_SENSOR_IMPL_GetPlaneMode(MI_SNR_PADID ePADId, MI_BOOL *pbEnable);

MI_S32 MI_SENSOR_IMPL_CustFunction(MI_SNR_PADID ePADId, MI_U32 u32CmdId, MI_U32 u32DataSize, void *pCustData, MI_SNR_CUST_DIR_e eDir);

MI_S32 MI_SENSOR_IMPL_GetHdrCap(MI_SNR_PADID ePADId, MI_U32 *pu32HdrCap);

MI_S32 MI_SENSOR_IMPL_SetHdrType(MI_SNR_PADID ePADId, MI_SNR_HDRType_e eHdrType);

void MI_SENSOR_IMPL_PMVoteOn(void);

void MI_SENSOR_IMPL_PMVoteOff(void);

MI_S32 MI_SENSOR_IMPL_ModParamPrint(void);

void MI_SENSOR_IMPL_MulSnrRtParamInit(void);

MI_S32 MI_SENSOR_IMPL_RegisterSensorFSCb(void *pfPwmFS, void *data);

MI_S32 MI_SENSOR_IMPL_UnRegisterSensorFSCb(void);

int MI_SENSOR_IMPL_PwmIsr(int irq, void *priv);

void MI_SENSOR_IMPL_PwmParamInit(void);

MI_S32 MI_SENSOR_IMPL_ModParamInit(void);

MI_S32 MI_SENSOR_IMPL_GetSnrPmStatus(MI_SNR_PADID ePADId, MI_U32 *pValue);

MI_S32 MI_SENSOR_IMPL_PreSuspend(MI_SNR_PADID ePADId);

MI_S32 MI_SENSOR_IMPL_ExitPreSuspend(MI_SNR_PADID ePADId);

MI_S32 MI_SENSOR_IMPL_InitSensor(MI_U32 nSNRPadID);

void MI_SENSOR_IMPL_InitBackupParam(void);

#endif
