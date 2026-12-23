#ifndef _INTERFACE_INCLUDE_IPU_IRQ_H_
#define _INTERFACE_INCLUDE_IPU_IRQ_H_

#include "ipu_common_datatype.h"
#include "ipu_task.h"

int MI_IPU_CCIF_dev_init(ipu_dev_t *pstIpuDev, IPU_Task_Struct_t **ppastTaskStruct, MI_IPU_drv_struct *pstDrvStruct);
void MI_IPU_CCIF_dev_deinit(void);

#endif
