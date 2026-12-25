#ifndef _IMPL_ISP_MI_ISP_IMPL_H_
#define _IMPL_ISP_MI_ISP_IMPL_H_

#include "mi_common_datatype.h"
#include "mi_isp_datatype.h"
#include "mi_sys_datatype.h"
#include "mi_isp_impl_datatype.h"

MI_S32 MI_ISP_IMPL_Insmod(void);

MI_S32 MI_ISP_IMPL_Rmmod(void);

MI_S32 MI_ISP_IMPL_Init(void);

MI_S32 MI_ISP_IMPL_DeInit(void);

MI_S32 MI_ISP_IMPL_CreateDevice(MI_ISP_DEV MultiDevId, MI_ISP_DevAttr_t *pstDevAttr);

MI_S32 MI_ISP_IMPL_DestoryDevice(MI_ISP_DEV devId);

MI_S32 MI_ISP_IMPL_CreateChannel(MI_ISP_DEV devId, MI_ISP_CHANNEL chnId, MI_ISP_ChannelAttr_t *pstChAttr);

MI_S32 MI_ISP_IMPL_DestroyChannel(MI_ISP_DEV devId, MI_ISP_CHANNEL chnId, MI_BOOL bForce);

MI_S32 MI_ISP_IMPL_SetInputPortCrop(MI_ISP_DEV devId, MI_ISP_CHANNEL chnId, MI_SYS_WindowRect_t *pstCropInfo);

MI_S32 MI_ISP_IMPL_GetInputPortCrop(MI_ISP_DEV devId, MI_ISP_CHANNEL chnId, MI_SYS_WindowRect_t *pstCropInfo);

MI_S32 MI_ISP_IMPL_SetChnParam(MI_ISP_DEV devId, MI_ISP_CHANNEL chnId, MI_ISP_ChnParam_t *pstChnParam);

MI_S32 MI_ISP_IMPL_GetChnParam(MI_ISP_DEV devId, MI_ISP_CHANNEL chnId, MI_ISP_ChnParam_t *pstChnParam);

MI_S32 MI_ISP_IMPL_GetSubChnId(MI_ISP_DEV DevId, MI_ISP_CHANNEL MainChnId, MI_ISP_BindSnrId_e eSensorBindId, MI_U32 *pu32SubChnId);

MI_S32 MI_ISP_IMPL_SetInsideLdcParam(MI_ISP_DEV devId, MI_ISP_CHANNEL chnId, MI_ISP_LdcAttr_t stLdcParam);

MI_S32 MI_ISP_IMPL_SetSubChnParam(MI_ISP_DEV devId, MI_ISP_CHANNEL chnId, MI_ISP_SUB_CHANNEL subChnId, MI_ISP_ChnParam_t *pstChnParam);

MI_S32 MI_ISP_IMPL_GetSubChnParam(MI_ISP_DEV devId, MI_ISP_CHANNEL chnId, MI_ISP_SUB_CHANNEL subChnId, MI_ISP_ChnParam_t *pstChnParam);

MI_S32 MI_ISP_IMPL_StartChannel(MI_ISP_DEV devId, MI_ISP_CHANNEL chnId);

MI_S32 MI_ISP_IMPL_StopChannel(MI_ISP_DEV devId, MI_ISP_CHANNEL chnId);

MI_S32 MI_ISP_IMPL_SetOutputPortParam(MI_ISP_DEV devId, MI_ISP_CHANNEL chnId, MI_ISP_PORT portId, MI_ISP_OutPortParam_t *pstOutPortParam);

MI_S32 MI_ISP_IMPL_GetOutputPortParam(MI_ISP_DEV devId, MI_ISP_CHANNEL chnId, MI_ISP_PORT portId, MI_ISP_OutPortParam_t *pstOutPortParam);

MI_S32 MI_ISP_IMPL_EnableOutputPort(MI_ISP_DEV devId, MI_ISP_CHANNEL chnId, MI_ISP_PORT portId);

MI_S32 MI_ISP_IMPL_DisableOutputPort(MI_ISP_DEV devId, MI_ISP_CHANNEL chnId, MI_ISP_PORT portId);

MI_S32 MI_ISP_IMPL_AllocIQDataBuf(MI_U32 u32Size, void **pUserVirAddr);

MI_S32 MI_ISP_IMPL_FreeIQDataBuf(void *pUserBuf);

MI_S32 MI_ISP_IMPL_FreeAllIQDataBuf(void);

MI_S32 MI_ISP_IMPL_SetIQApiData(MI_ISP_IQApiHeader_t *pstIspDataHeader, void *pVirData);

MI_S32 MI_ISP_IMPL_GetIQApiData(MI_ISP_IQApiHeader_t *pstIspDataHeader, void *pVirData);

MI_S32 MI_ISP_IMPL_CallBackTaskRegister(MI_ISP_DEV devId, MI_ISP_IMPL_InternalCallBackParam_t *pstCallBackParam);

MI_S32 MI_ISP_IMPL_CallBackTaskUnregister(MI_ISP_DEV devId, MI_ISP_IMPL_InternalCallBackParam_t *pCallBackParam);

MI_S32 MI_ISP_IMPL_SkipFrame(MI_ISP_DEV devId, MI_ISP_CHANNEL chnId, MI_U32 u32FrameNum);

MI_S32 MI_ISP_IMPL_LoadPortZoomTable(MI_ISP_DEV devId, MI_ISP_CHANNEL chnId, MI_ISP_ZoomEntry_t *pVirTableAddr, MI_U32 u32EntryNum);

MI_S32 MI_ISP_IMPL_StartPortZoom(MI_ISP_DEV devId, MI_ISP_CHANNEL chnId, MI_ISP_ZoomAttr_t *pstZoomAttr);

MI_S32 MI_ISP_IMPL_StopPortZoom(MI_ISP_DEV devId, MI_ISP_CHANNEL chnId);

MI_S32 MI_ISP_IMPL_GetPortCurZoomAttr(MI_ISP_DEV devId, MI_ISP_CHANNEL chnId, MI_ISP_ZoomAttr_t *pstZoomAttr);

MI_S32 MI_ISP_IMPL_GetAllMhalChnId(MI_ISP_DEV devId, MI_ISP_CHANNEL chnId, MI_U32 *pu32MhalChnNum, MI_U32 *pau32MhalChnId);

MI_S32 MI_ISP_IMPL_InitCus3a(MI_ISP_DEV devId);

MI_S32 MI_ISP_IMPL_ReleaseCus3a(MI_ISP_DEV devId);

MI_S32 MI_ISP_IMPL_Cus3aEnUsrAE(MI_ISP_DEV DevId, MI_ISP_CHANNEL ChnId, MI_BOOL bEn);

MI_S32 MI_ISP_IMPL_Cus3aEnUsrAWB(MI_ISP_DEV DevId, MI_ISP_CHANNEL ChnId, MI_BOOL bEn);

MI_S32 MI_ISP_IMPL_Cus3aEnUsrAF(MI_ISP_DEV DevId, MI_ISP_CHANNEL ChnId, MI_BOOL bEn);

MI_S32 MI_ISP_IMPL_Cus3aCondUpdate(MI_ISP_DEV DevId, MI_ISP_CHANNEL ChnId, MI_U32 u32AlgoType, MI_U8 bEnable);

MI_S32 MI_ISP_IMPL_Cus3aCondWait(MI_ISP_DEV DevId, MI_ISP_CHANNEL ChnId, MI_U32 u32AlgoType, MI_U8 bEnable, MI_U32 u32TimeWait);

MI_S32 MI_ISP_IMPL_Cus3aTriggerEvent(MI_ISP_DEV DevId, MI_ISP_CHANNEL ChnId, MI_U32 u32AlgoType, MI_U8 bEnable);

#endif
