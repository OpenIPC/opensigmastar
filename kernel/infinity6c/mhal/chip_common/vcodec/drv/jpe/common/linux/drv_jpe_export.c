#include <linux/module.h>
#include "../../../../../../include/common/mhal_common.h"
#include "../../../pub/mhal_venc.h"

MS_S32 MHAL_JPE_CreateDevice(MS_U32 u32DevId, MHAL_VENC_DEV_HANDLE *ppstDevHandle);
MS_S32 MHAL_JPE_DestroyDevice(MHAL_VENC_DEV_HANDLE pstDevHandle);
MS_S32 MHAL_JPE_SetDevConfig(MHAL_VENC_DEV_HANDLE pstDevHandle, MHAL_VENC_IDX eType, MHAL_VENC_Param_t *pstParam);
MS_S32 MHAL_JPE_GetDevConfig(MHAL_VENC_DEV_HANDLE pstDevHandle, MHAL_VENC_IDX eType, MHAL_VENC_Param_t *pstParam);
MS_S32 MHAL_JPE_CreateInstance(MHAL_VENC_DEV_HANDLE pstDevHandle, MHAL_VENC_INST_HANDLE *ppstInstHandle);
MS_S32 MHAL_JPE_DestroyInstance(MHAL_VENC_INST_HANDLE pstInstHandle);
MS_S32 MHAL_JPE_SetParam(MHAL_VENC_INST_HANDLE pstInstHandle, MHAL_VENC_IDX eType, MHAL_VENC_Param_t *pstParam);
MS_S32 MHAL_JPE_GetParam(MHAL_VENC_INST_HANDLE pstInstHandle, MHAL_VENC_IDX eType, MHAL_VENC_Param_t *pstParam);
MS_S32 MHAL_JPE_EncodeOneFrame(MHAL_VENC_INST_HANDLE pstInstHandle, MHAL_VENC_InOutBuf_t *pstInOutBuf);
MS_S32 MHAL_JPE_BarrierOneFrame(MHAL_VENC_INST_HANDLE pstInstHandle);
MS_S32 MHAL_JPE_EncodeFrameDone(MHAL_VENC_INST_HANDLE pstInstHandle, MHAL_VENC_EncResult_t *pstEncRet);
MS_S32 MHAL_JPE_QueryBufSize(MHAL_VENC_INST_HANDLE pstInstHandle, MHAL_VENC_InternalBuf_t *pstParam);
MS_S32 MHAL_JPE_GetEngStatus(MHAL_VENC_DEV_HANDLE pstDevHandle, MHAL_VENC_EncStatus_t *pstParam);
MS_S32 MHAL_JPE_EncodeAddOutBuff(MHAL_VENC_DEV_HANDLE pstDevHandle, MHAL_VENC_AddOutBuf_t *pstAddOutBuf);
MS_S32 MHAL_JPE_EncodeCancel(MHAL_VENC_INST_HANDLE pstInstHandle);
MS_S32 MHAL_JPE_CheckInstanceStatus(MHAL_VENC_INST_HANDLE pstInstHandle, MHAL_VENC_InstanceStatus_e *peEnStatus);
MS_S32 MHAL_JPE_ReleaseFrame(MHAL_VENC_INST_HANDLE pstInstHandle, MHAL_VENC_Buffer_t *pstBuffer);

EXPORT_SYMBOL(MHAL_JPE_CreateDevice);
EXPORT_SYMBOL(MHAL_JPE_DestroyDevice);
EXPORT_SYMBOL(MHAL_JPE_SetDevConfig);
EXPORT_SYMBOL(MHAL_JPE_GetDevConfig);
EXPORT_SYMBOL(MHAL_JPE_CreateInstance);
EXPORT_SYMBOL(MHAL_JPE_DestroyInstance);
EXPORT_SYMBOL(MHAL_JPE_SetParam);
EXPORT_SYMBOL(MHAL_JPE_GetParam);
EXPORT_SYMBOL(MHAL_JPE_EncodeOneFrame);
EXPORT_SYMBOL(MHAL_JPE_BarrierOneFrame);
EXPORT_SYMBOL(MHAL_JPE_EncodeFrameDone);
EXPORT_SYMBOL(MHAL_JPE_QueryBufSize);
EXPORT_SYMBOL(MHAL_JPE_GetEngStatus);
EXPORT_SYMBOL(MHAL_JPE_EncodeAddOutBuff);
EXPORT_SYMBOL(MHAL_JPE_EncodeCancel);
EXPORT_SYMBOL(MHAL_JPE_CheckInstanceStatus);
EXPORT_SYMBOL(MHAL_JPE_ReleaseFrame);
