#ifndef _MI_VDISP_BLIT_H_
#define _MI_VDISP_BLIT_H_

#include "mi_common_datatype.h"
#include "mi_sys_datatype.h"
#include "mi_vdisp_impl.h"
#include "region_substract.h"

MI_U16 vdisp_blit_copy(vdisp_copyinfo_t *copyinfo);

MI_U16 vdisp_blit_fill(MI_SYS_BufInfo_t *buf, RECT *pRect, MI_U32 u32ColorVal);

void vdisp_blit_finish(MI_U16 u16Fence);

MI_S32 vdisp_blit_open(void);

MI_S32 vdisp_blit_close(void);

#endif
