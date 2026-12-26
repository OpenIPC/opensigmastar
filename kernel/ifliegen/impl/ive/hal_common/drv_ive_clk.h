#ifndef _DRV_IVE_CLK_H_
#define _DRV_IVE_CLK_H_


#include "cam_os_wrapper.h"
#include "drv_ive_datatype.h"

unsigned int DRV_IVE_CLK_RoundRate(DRV_IVE_DEV_DATA *dev_data, u32 u32TargetRate);

int DRV_IVE_CLK_SetRate(DRV_IVE_DEV_DATA *dev_data);

int DRV_IVE_CLK_Init(DRV_IVE_DEV_DATA *dev_data, u32 u32InitClkRate);

void DRV_IVE_CLK_Release(DRV_IVE_DEV_DATA *dev_data);

int DRV_IVE_CLK_Enable(DRV_IVE_DEV_DATA *dev_data);

void DRV_IVE_CLK_Disable(DRV_IVE_DEV_DATA *dev_data, u8 bResetParent);

#endif
