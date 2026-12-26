#ifndef _DRV_CSI_ISR_H_
#define _DRV_CSI_ISR_H_


#include "cam_os_wrapper.h"

s32 DRV_CSI_IsrIntShow(u32 nSnrPad, void *m);

s32 DRV_CSI_IsrHandler(u32 nSnrPad, void *para);

s32 DRV_CSI_IsrIntRptShow(u32 nSnrPad, void *m);

#endif
