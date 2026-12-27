#ifndef _MI_VDISP_BLIT_H_
#define _MI_VDISP_BLIT_H_

typedef struct MI_COMMON_RGNSUB_Rect_s MI_COMMON_RGNSUB_Rect_t;
typedef struct MI_SYS_BufInfo_s MI_SYS_BufInfo_t;
typedef struct MI_SYS_WindowRect_s MI_SYS_WindowRect_t;

#include "mi_common_datatype.h"
#include "mi_sys_datatype.h"

MI_S32 MI_VDISP_BLIT_Fill(MI_SYS_BufInfo_t *pstOutBufInfo, MI_SYS_WindowRect_t *pWinRect, MI_U32 u32ColorVal);

MI_U16 MI_VDISP_BLIT_VdispBlitFill(MI_SYS_BufInfo_t *buf, MI_COMMON_RGNSUB_Rect_t *pRect, MI_U32 u32ColorVal);

MI_S32 MI_VDISP_BLIT_VdispBlitOpen(void);

MI_S32 MI_VDISP_BLIT_VdispBlitClose(void);

#endif
