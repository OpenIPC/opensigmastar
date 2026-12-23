#ifndef _MHAL_CHIP_COMMON_VCODEC_DRV_SSTAR_V2_INC_DRV_VENC_WRAPPER_H_
#define _MHAL_CHIP_COMMON_VCODEC_DRV_SSTAR_V2_INC_DRV_VENC_WRAPPER_H_

#include "../../../../../include/common/mhal_common.h"
#include "../../pub/mhal_venc.h"

MS_S32 MHAL_VENC_Wrapper_CreateDevice(MS_U32 u32DevId, MHAL_VENC_DEV_HANDLE *ppstDevHandle);

MS_S32 MHAL_VENC_Wrapper_DestroyDevice(MHAL_VENC_DEV_HANDLE pstDevHandle);

MS_S32 MHAL_VENC_Wrapper_SetDevConfig(MHAL_VENC_DEV_HANDLE pstDevHandle, MHAL_VENC_IDX eType, MHAL_VENC_Param_t *pstParam);

MS_S32 MHAL_VENC_Wrapper_GetDevConfig(MHAL_VENC_DEV_HANDLE pstDevHandle, MHAL_VENC_IDX eType, MHAL_VENC_Param_t *pstParam);

MS_S32 MHAL_VENC_Wrapper_CreateInstance(MHAL_VENC_DEV_HANDLE pstDevHandle, MHAL_VENC_INST_HANDLE *ppstInstHandle, MHAL_VENC_ModeType_e eCodecType);

MS_S32 MHAL_VENC_Wrapper_DestoryInstance(MHAL_VENC_INST_HANDLE pstInstHandle);

MS_S32 MHAL_VENC_Wrapper_SetParam(MHAL_VENC_INST_HANDLE pstInstHandle, MHAL_VENC_IDX eType, MHAL_VENC_Param_t *pstParam);

MS_S32 MHAL_VENC_Wrapper_GetParam(MHAL_VENC_INST_HANDLE pstInstHandle, MHAL_VENC_IDX eType, MHAL_VENC_Param_t *pstParam);

MS_S32 MHAL_VENC_Wrapper_EncodeOneFrame(MHAL_VENC_INST_HANDLE pstInstHandle, MHAL_VENC_InOutBuf_t *pstInOutBuf);

MS_S32 MHAL_VENC_Wrapper_EncodeFrameDone(MHAL_VENC_INST_HANDLE pstInstHandle, MHAL_VENC_EncResult_t *pstEncRet);

MS_S32 MHAL_VENC_Wrapper_QueryBufSize(MHAL_VENC_INST_HANDLE pstInstHandle, MHAL_VENC_InternalBuf_t *pstParam);

MS_S32 MHAL_VENC_Wrapper_GetEngStatus(MHAL_VENC_DEV_HANDLE pstDevHandle, MHAL_VENC_EncStatus_t *pstParam);

MS_S32 MHAL_VENC_Wrapper_EncodeAddOutBuff(MHAL_VENC_DEV_HANDLE pstDevHandle, MHAL_VENC_AddOutBuf_t *pstAddOutBuf);

MS_S32 MHAL_VENC_Wrapper_EncodeCancel(MHAL_VENC_INST_HANDLE pstInstHandle);

MS_S32 MHAL_VENC_Wrapper_CheckInstanceStatus(MHAL_VENC_INST_HANDLE pstInstHandle, MHAL_VENC_InstanceStatus_e *penStatus);

#endif
