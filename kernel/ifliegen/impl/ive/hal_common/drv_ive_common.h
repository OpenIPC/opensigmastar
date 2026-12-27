#ifndef _DRV_IVE_COMMON_H_
#define _DRV_IVE_COMMON_H_


#include "drv_ive_datatype.h"

void DRV_IVE_COMMON_TryAddWork(DRV_IVE_DEV_DATA *dev_data);

void DRV_IVE_COMMON_Isr(u32 irq, void *data);

void DRV_IVE_COMMON_DrvIveResetStatus(DRV_IVE_FILE_DATA *file_data);

#endif
