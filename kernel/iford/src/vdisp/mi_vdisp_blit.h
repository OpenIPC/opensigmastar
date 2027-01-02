#ifndef _IMPL_VDISP_MI_VDISP_BLIT_H_
#define _IMPL_VDISP_MI_VDISP_BLIT_H_

#include "common/mi_common_rgnsub.h"
#include "mi_common_datatype.h"
#include "mi_sys_datatype.h"
#include "mi_vdisp_impl.h"

MI_U16 MI_VDISP_BLIT_VdispBlitCopy(vdisp_copyinfo_t *copyinfo);

MI_U16 MI_VDISP_BLIT_VdispBlitFill(MI_SYS_BufInfo_t *buf, RECT *pRect, MI_U32 u32ColorVal);

void MI_VDISP_BLIT_VdispBlitFinish(MI_U16 u16Fence);

MI_S32 MI_VDISP_BLIT_VdispBlitOpen(void);

MI_S32 MI_VDISP_BLIT_VdispBlitClose(void);

#endif
