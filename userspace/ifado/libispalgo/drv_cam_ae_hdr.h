#ifndef _DRV_CAM_AE_HDR_H_
#define _DRV_CAM_AE_HDR_H_

#include "drv_cam_autoexposure.h"

void AE_InitHdrFuncPtr(cam_ae_handle_t *handle);
void AE_InitHdrDynamicRatio(cam_ae_handle_t *handle);
void AE_UpdateHdrRatio(cam_ae_handle_t *handle);
MS_U32 AE_GetHdrRatio(cam_ae_handle_t *handle);
void AE_OutputHdrRatio(cam_ae_handle_t *handle);

#endif
