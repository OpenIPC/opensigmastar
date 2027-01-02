#ifndef _DRV_CAM_AE_HDR_H_
#define _DRV_CAM_AE_HDR_H_

#include "drv_cam_autoexposure.h"

#define AE_LOCAL __attribute__((visibility("hidden")))

AE_LOCAL void AE_InitHdrDynamicRatio(cam_ae_handle_t *handle);
AE_LOCAL void AE_UpdateHdrRatio(cam_ae_handle_t *handle);
AE_LOCAL MS_U32 AE_GetHdrRatio(cam_ae_handle_t *handle);
AE_LOCAL void AE_OutputHdrRatio(cam_ae_handle_t *handle);
MS_U32 AECalHistEntropy(cam_ae_handle_t *handle);
MS_U32 AEUpdateShortExpoTbl(cam_ae_handle_t *handle);
MS_S32 pAE_SetHDRMLDynamicRatioParam(cam_ae_handle_t *handle, AE_HDR_DYNAMIC_RATIO_MI_PARAM *strParam);
MS_S32 pAE_GetHDRMLDynamicRatioParam(cam_ae_handle_t *handle, AE_HDR_DYNAMIC_RATIO_MI_PARAM *strParam);
MS_S32 pAE_SetHDRSMDynamicRatioParam(cam_ae_handle_t *handle, AE_HDR_DYNAMIC_RATIO_MI_PARAM *strParam);
MS_S32 pAE_GetHDRSMDynamicRatioParam(cam_ae_handle_t *handle, AE_HDR_DYNAMIC_RATIO_MI_PARAM *strParam);
MS_S32 pAE_GetHDRDynamicRatioInfo(cam_ae_handle_t *handle, AE_QUERY_HDR_DYNAMIC_RATIO_INFO_TYPE_t *strParamInfo);
MS_S32 pAE_SetExpoTableModeParam(cam_ae_handle_t *handle, AE_EXPO_TABLE_MDOE_TYPE_t *strParam);
MS_S32 pAE_GetExpoTableModeParam(cam_ae_handle_t *handle, AE_EXPO_TABLE_MDOE_TYPE_t *strParam);
MS_S32 pAE_SetFastMode(cam_ae_handle_t *handle, MS_CAM_BOOL *enable);
MS_S32 pAE_GetFastMode(cam_ae_handle_t *handle, MS_CAM_BOOL *enable);

#endif
