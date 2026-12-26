#ifndef _MI_SYS_DMA_H_
#define _MI_SYS_DMA_H_

typedef struct MI_SYS_FrameData_s MI_SYS_FrameData_t;
typedef struct MI_SYS_WindowRect_s MI_SYS_WindowRect_t;

#include "mi_common_datatype.h"
#include "mi_sys_datatype.h"

MI_S32 MI_SYS_DMA_MemsetPa(MI_PHY pa, MI_U32 u32Val, MI_U32 u32Lenth);

MI_S32 MI_SYS_DMA_MemcpyPa(MI_PHY paDst, MI_PHY paSrc, MI_U32 u32Lenth);

MI_S32 MI_SYS_DMA_MemcpyPaEx(MI_PHY paDst, MI_PHY paSrc, MI_U32 u32Lenth, MI_SYS_MemcpyDirect_e eDirect);

MI_S32 MI_SYS_DMA_BufFillPa(MI_SYS_FrameData_t *pstBuf, MI_U32 u32Val, MI_SYS_WindowRect_t *pstRect);

MI_S32 MI_SYS_DMA_BufBlitPa(MI_SYS_FrameData_t *pstDstBuf, MI_SYS_WindowRect_t *pstDstRect, MI_SYS_FrameData_t *pstSrcBuf, MI_SYS_WindowRect_t *pstSrcRect);

#endif
