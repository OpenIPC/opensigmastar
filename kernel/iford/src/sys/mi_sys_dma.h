#ifndef _IMPL_SYS_MI_SYS_DMA_H_
#define _IMPL_SYS_MI_SYS_DMA_H_

#include "mi_common_datatype.h"
#include "mi_sys_datatype.h"

MI_S32 MI_SYS_Dma_MemsetPa(MI_PHY pa, MI_U32 u32Val, MI_U32 u32Lenth);

MI_S32 MI_SYS_Dma_MemcpyPa(MI_PHY paDst, MI_PHY paSrc, MI_U32 u32Lenth);

MI_S32 MI_SYS_Dma_MemcpyPaEx(MI_PHY paDst, MI_PHY paSrc, MI_U32 u32Lenth, MI_SYS_MemcpyDirect_e eDirect);

MI_S32 MI_SYS_Dma_BufFillPa(MI_SYS_FrameData_t *pstBuf, MI_U32 u32Val, MI_SYS_WindowRect_t *pstRect);

MI_S32 MI_SYS_Dma_BufBlitPa(MI_SYS_FrameData_t *pstDstBuf, MI_SYS_WindowRect_t *pstDstRect, MI_SYS_FrameData_t *pstSrcBuf, MI_SYS_WindowRect_t *pstSrcRect);

#endif
