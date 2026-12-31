#ifndef _MI_GFX_IMPL_H_
#define _MI_GFX_IMPL_H_

#include "mi_common_datatype.h"
#include "mi_gfx_datatype.h"
#include <linux/mutex.h>

MI_S32 MI_GFX_IMPL_Open(void);

MI_S32 MI_GFX_IMPL_Close(void);

void MI_GFX_IMPL_DeInit(void);

MI_S32 MI_GFX_IMPL_PendingDone(MI_U16 u16TargetFence);

MI_S32 MI_GFX_IMPL_WaitAllDone(MI_BOOL bWaitAllDone, MI_U16 u16TargetFence, struct mutex *pstMutex);

MI_S32 MI_GFX_IMPL_QuickFill(MI_GFX_Surface_t *pstDst, MI_GFX_Rect_t *pstDstRect, MI_U32 u32ColorVal, MI_U16 *pu16Fence);

MI_S32 MI_GFX_IMPL_GetAlphaThresholdValue(MI_U8 *pu8ThresholdValue);

MI_S32 MI_GFX_IMPL_SetAlphaThresholdValue(MI_U8 u8ThresholdValue);

MI_S32 MI_GFX_IMPL_BitBlit(MI_GFX_Surface_t *pstSrc, MI_GFX_Rect_t *pstSrcRect, MI_GFX_Surface_t *pstDst, MI_GFX_Rect_t *pstDstRect, MI_GFX_Opt_t *pstOpt, MI_U16 *pu16Fence);

#endif
