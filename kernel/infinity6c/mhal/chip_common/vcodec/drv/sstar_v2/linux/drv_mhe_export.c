#include <linux/module.h>
#include "../../../../../include/common/mhal_common.h"
#include "../../pub/mhal_venc.h"

MS_S32 MHAL_MHE_CreateDevice(MS_U32 u32DevId, MHAL_VENC_DEV_HANDLE *ppstDevHandle);
MS_S32 MHAL_MHE_DestroyDevice(MHAL_VENC_DEV_HANDLE pstDevHandle);
MS_S32 MHAL_MHE_SetDevConfig(MHAL_VENC_DEV_HANDLE pstDevHandle, MHAL_VENC_IDX eType, MHAL_VENC_Param_t *pstParam);
MS_S32 MHAL_MHE_GetDevConfig(MHAL_VENC_DEV_HANDLE pstDevHandle, MHAL_VENC_IDX eType, MHAL_VENC_Param_t *pstParam);
MS_S32 MHAL_MHE_CreateInstance(MHAL_VENC_DEV_HANDLE pstDevHandle, MHAL_VENC_INST_HANDLE *ppstInstHandle);
MS_S32 MHAL_MHE_DestroyInstance(MHAL_VENC_INST_HANDLE pstInstHandle);
MS_S32 MHAL_MHE_SetParam(MHAL_VENC_INST_HANDLE pstInstHandle, MHAL_VENC_IDX eType, MHAL_VENC_Param_t *pstParam);
MS_S32 MHAL_MHE_GetParam(MHAL_VENC_INST_HANDLE pstInstHandle, MHAL_VENC_IDX eType, MHAL_VENC_Param_t *pstParam);
MS_S32 MHAL_MHE_EncodeOneFrame(MHAL_VENC_INST_HANDLE pstInstHandle, MHAL_VENC_InOutBuf_t *pstInOutBuf);
MS_S32 MHAL_MHE_EncodeFrameDone(MHAL_VENC_INST_HANDLE pstInstHandle, MHAL_VENC_EncResult_t *pstEncRet);
MS_S32 MHAL_MHE_QueryBufSize(MHAL_VENC_INST_HANDLE pstInstHandle, MHAL_VENC_InternalBuf_t *pstParam);
MS_S32 MHAL_MHE_GetEngStatus(MHAL_VENC_DEV_HANDLE pstDevHandle, MHAL_VENC_EncStatus_t *pstParam);
MS_S32 MHAL_MHE_EncodeAddOutBuff(MHAL_VENC_DEV_HANDLE pstDevHandle, MHAL_VENC_AddOutBuf_t *pstAddOutBuf);
MS_S32 MHAL_MHE_CheckInstanceStatus(MHAL_VENC_INST_HANDLE pstInstHandle, MHAL_VENC_InstanceStatus_e *penStatus);
MS_S32 MHAL_MHE_EncodeCancel(MHAL_VENC_INST_HANDLE pstInstHandle);

EXPORT_SYMBOL(MHAL_MHE_CreateDevice);
EXPORT_SYMBOL(MHAL_MHE_DestroyDevice);
EXPORT_SYMBOL(MHAL_MHE_SetDevConfig);
EXPORT_SYMBOL(MHAL_MHE_GetDevConfig);
EXPORT_SYMBOL(MHAL_MHE_CreateInstance);
EXPORT_SYMBOL(MHAL_MHE_DestroyInstance);
EXPORT_SYMBOL(MHAL_MHE_SetParam);
EXPORT_SYMBOL(MHAL_MHE_GetParam);
EXPORT_SYMBOL(MHAL_MHE_EncodeOneFrame);
EXPORT_SYMBOL(MHAL_MHE_EncodeFrameDone);
EXPORT_SYMBOL(MHAL_MHE_QueryBufSize);
EXPORT_SYMBOL(MHAL_MHE_GetEngStatus);
EXPORT_SYMBOL(MHAL_MHE_EncodeAddOutBuff);
EXPORT_SYMBOL(MHAL_MHE_CheckInstanceStatus);
EXPORT_SYMBOL(MHAL_MHE_EncodeCancel);
