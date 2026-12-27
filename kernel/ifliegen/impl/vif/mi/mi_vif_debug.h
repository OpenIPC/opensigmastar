#ifndef _MI_VIF_IMPL_DEBUG_H_
#define _MI_VIF_IMPL_DEBUG_H_

typedef struct MI_VIF_IMPL_DevRes_s MI_VIF_IMPL_DevRes_t;
typedef struct mi_sys_ChnOutputTaskInfo_s mi_sys_ChnOutputTaskInfo_t;

#include "mi_common_datatype.h"
#include "mi_sys_internal.h"
#include "mi_vif_datatype.h"

MI_U32 MI_VIF_DEBUG_GetDevDebugLevel(MI_VIF_DEV DevId);

MI_S32 MI_VIF_DEBUG_PrepareOutTaskMetaInfo(MI_VIF_IMPL_DevRes_t *pstDevRes, mi_sys_TaskPrepareRes_e ePrePareTaskStatus);

MI_S32 MI_VIF_DEBUG_CheckOutputTaskStatusDev(MI_VIF_IMPL_DevRes_t *pstDevRes, mi_sys_ChnOutputTaskInfo_t *pstOutputTask, MI_BOOL bPortHaveFrameMode, mi_sys_TaskStatus_e eStatus);

MI_S32 MI_VIF_DEBUG_API(const char *func, MI_U16 Line, ...);

void MI_VIF_DEBUG_WriteFile(MI_U8 *pu8Name, MI_U8 *pu8Buf, MI_U32 u32Len, MI_U32 u32Offset);

void MI_VIF_DEBUG_DumpFrame(MI_VIF_IMPL_DevRes_t *pDevCtx, mi_sys_ChnOutputTaskInfo_t *pstOutputTask, mi_sys_TaskStatus_e eStatus);

void MI_VIF_DEBUG_ChangeBuf(MI_VIF_IMPL_DevRes_t *pstDevRes, mi_sys_ChnOutputTaskInfo_t *pstOutputTask);

MI_S32 MI_VIF_DEBUG_HWReset(MI_VIF_DEV DevId);

void MI_VIF_DEBUG_GetBufCnt(MI_VIF_IMPL_DevRes_t *pstDevRes, mi_sys_ChnOutputTaskInfo_t *pstOutputTask);

MI_S32 MI_VIF_DEBUG_SetClk(MI_U32 u32ClkIdx, MI_U32 u32ClkRate);

MI_S32 MI_VIF_DEBUG_GetClk(MI_U32 u32ClkIdx, MI_U32 *pu32ClkRate);

MI_U32 MI_VIF_DEBUG_GetClkRateByIdx(MI_U32 u32Id, MI_U32 idx);

MI_U32 MI_VIF_DEBUG_GetClkDfs(MI_U32 u32Id, MI_U8 *u8ExtClkNumerator, MI_U8 *u8ExtClkDenominator);

MI_S32 MI_VIF_DEBUG_GetInts(void *m, MI_U8 u8CoreId);

MI_S32 MI_VIF_DEBUG_GetInfo(void *m, MI_U8 u8CoreId);

MI_S32 MI_VIF_DEBUG_GetHwTimer(void *m, MI_U8 u8CoreId);

MI_S32 MI_VIF_DEBUG_GetWdmaInt(void *m, MI_U8 u8CoreId);

#endif
