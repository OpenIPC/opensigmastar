#ifndef _IMPL_SENSOR_DRV_INC_CSI_DRV_CSI_ISR_H_
#define _IMPL_SENSOR_DRV_INC_CSI_DRV_CSI_ISR_H_

#include "cam_os_wrapper.h"

s32 DRV_CSI_ISR_IntShow(u32 nSnrPad, void *m);

s32 DRV_CSI_ISR_IsrHandler(u32 nSnrPad, void *para);

s32 DRV_CSI_ISR_IntRptShow(u32 nSnrPad, void *m);

#endif
