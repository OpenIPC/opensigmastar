#ifndef _MI_VGE_H_
#define _MI_VGE_H_

#include "mi_common.h"
#include "mi_vge_datatype.h"

#ifdef __cplusplus
extern "C" {
#endif

MI_S32 MI_VGE_CreateDev(MI_VGE_DEV devId, MI_VGE_DeviceAttr_t *pstDevAtr);
MI_S32 MI_VGE_DestroyDev(MI_VGE_DEV devId);
MI_S32 MI_VGE_StartJob(MI_VGE_HANDLE *hHandle);
MI_S32 MI_VGE_EndJob(MI_VGE_HANDLE hHandle);
MI_S32 MI_VGE_CancelJob(MI_VGE_HANDLE hHandle);
MI_S32 MI_VGE_AddLineTask(MI_VGE_HANDLE hHandle, const MI_VGE_Task_t *pstTask, const MI_VGE_Line_t *pstLine,
                          MI_U32 u32LineCnt);
MI_S32 MI_VGE_AddCoverTask(MI_VGE_HANDLE hHandle, const MI_VGE_Task_t *pstTask, const MI_VGE_Cover_t *pstCover,
                           MI_U32 u32CoverCnt);
MI_S32 MI_VGE_AddOsdTask(MI_VGE_HANDLE hHandle, const MI_VGE_Task_t *pstTask, const MI_VGE_Osd_t *pstOsd,
                         MI_U32 u32OsdCnt);
MI_S32 MI_VGE_AddMosaicTask(MI_VGE_HANDLE hHandle, const MI_VGE_Task_t *pstTask, const MI_VGE_Mosaic_t *pstMosaic,
                            MI_U32 u32MosaicCnt);
MI_S32 MI_VGE_AddFaceFrameTask(MI_VGE_HANDLE hHandle, const MI_VGE_Task_t *pstTask,
                               const MI_VGE_FaceFrame_t *pstFaceFrame, MI_U32 u32FaceFrameCnt);

#ifdef __cplusplus
}
#endif

#endif
