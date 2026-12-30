#ifndef _IMPL_VPE_MI_VPE_IMPL_H_
#define _IMPL_VPE_MI_VPE_IMPL_H_

#include "mi_common_datatype.h"
#include "mi_sys_datatype.h"
#include "mi_vpe_datatype.h"
#include "mi_vpe_impl_internal.h"

MI_S32 MI_VPE_IMPL_CreateChannel(MI_VPE_CHANNEL VpeCh, MI_VPE_ChannelAttr_t *pstVpeChAttr);

MI_S32 MI_VPE_IMPL_DestroyChannel(MI_VPE_CHANNEL VpeCh);

MI_S32 MI_VPE_IMPL_GetChannelAttr(MI_VPE_CHANNEL VpeCh, MI_VPE_ChannelAttr_t *pstVpeChAttr);

MI_S32 MI_VPE_IMPL_SetChannelAttr(MI_VPE_CHANNEL VpeCh, MI_VPE_ChannelAttr_t *pstVpeChAttr);

MI_S32 MI_VPE_IMPL_StartChannel(MI_VPE_CHANNEL VpeCh);

MI_S32 MI_VPE_IMPL_StopChannel(MI_VPE_CHANNEL VpeCh);

MI_S32 MI_VPE_IMPL_SetChannelParam(MI_VPE_CHANNEL VpeCh, MI_VPE_ChannelPara_t *pstVpeParam);

MI_S32 MI_VPE_IMPL_GetChannelParam(MI_VPE_CHANNEL VpeCh, MI_VPE_ChannelPara_t *pstVpeParam);

MI_S32 MI_VPE_IMPL_SetChannelCrop(MI_VPE_CHANNEL VpeCh, MI_SYS_WindowRect_t *pstCropInfo);

MI_S32 MI_VPE_IMPL_GetChannelCrop(MI_VPE_CHANNEL VpeCh, MI_SYS_WindowRect_t *pstCropInfo);

MI_S32 MI_VPE_IMPL_GetChannelRegionLuma(MI_VPE_CHANNEL VpeCh, MI_VPE_RegionInfo_t *pstRegionInfo, MI_U32 *pu32LumaData, MI_S32 s32MilliSec);

MI_S32 MI_VPE_IMPL_SetChannelRotation(MI_VPE_CHANNEL VpeCh, MI_SYS_Rotate_e eType);

MI_S32 MI_VPE_IMPL_GetChannelRotation(MI_VPE_CHANNEL VpeCh, MI_SYS_Rotate_e *pType);

MI_S32 MI_VPE_IMPL_EnablePort(MI_VPE_CHANNEL VpeCh, MI_VPE_PORT VpePort);

MI_S32 MI_VPE_IMPL_DisablePort(MI_VPE_CHANNEL VpeCh, MI_VPE_PORT VpePort);

MI_S32 MI_VPE_IMPL_SetPortMode(MI_VPE_CHANNEL VpeCh, MI_VPE_PORT VpePort, MI_VPE_PortMode_t *pstVpeMode);

MI_S32 MI_VPE_IMPL_GetPortMode(MI_VPE_CHANNEL VpeCh, MI_VPE_PORT VpePort, MI_VPE_PortMode_t *pstVpeMode);

MI_S32 MI_VPE_IMPL_GetIspApiData(MI_VPE_IspApiHeader_t *pstIspDataHeader, void *pVirData);

MI_S32 MI_VPE_IMPL_SetIspApiData(MI_VPE_IspApiHeader_t *pstIspDataHeader, void *pVirData);

MI_S32 MI_VPE_IMPL_SetPortCrop(MI_VPE_CHANNEL VpeCh, MI_VPE_PORT VpePort, MI_SYS_WindowRect_t *pstOutCropInfo);

MI_S32 MI_VPE_IMPL_GetPortCrop(MI_VPE_CHANNEL VpeCh, MI_VPE_PORT VpePort, MI_SYS_WindowRect_t *pstOutCropInfo);

MI_S32 MI_VPE_IMPL_SetPortShowPosition(MI_VPE_CHANNEL VpeCh, MI_VPE_PORT VpePort, MI_SYS_WindowRect_t *pstPortPositionInfo);

MI_S32 MI_VPE_IMPL_GetPortShowPosition(MI_VPE_CHANNEL VpeCh, MI_VPE_PORT VpePort, MI_SYS_WindowRect_t *pstPortPositionInfo);

MI_S32 MI_VPE_IMPL_SkipFrame(MI_VPE_CHANNEL VpeCh, MI_U32 u32FrameNum);

MI_S32 MI_VPE_IMPL_Alloc_IspDataBuf(MI_U32 u32Size, void **pUserVirAddr);

MI_S32 MI_VPE_IMPL_Free_IspDataBuf(void *pUserBuf);

MI_S32 MI_VPE_IMPL_LDCBegViewConfig(MI_VPE_CHANNEL VpeCh);

MI_S32 MI_VPE_IMPL_LDCEndViewConfig(MI_VPE_CHANNEL VpeCh);

MI_S32 MI_VPE_IMPL_LDCSetViewConfig(MI_VPE_CHANNEL VpeCh, void *pConfigAddr, MI_U32 u32ConfigSize);

MI_S32 MI_VPE_IMPL_Init(void);

MI_S32 MI_VPE_IMPL_DeInit(void);

MI_S32 mi_vpe_earlyInitDevParam(char *cmd, char (*Param)[128]);

MI_S32 MI_VPE_IMPL_CallBackTask_Register(MI_VPE_InternalCallBackParam_t *pCallBackParam);

MI_S32 MI_VPE_IMPL_CallBackTask_Unregister(MI_VPE_InternalCallBackParam_t *pCallBackParam);

#endif
