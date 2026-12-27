#ifndef _MI_IPU_IRQ_H_
#define _MI_IPU_IRQ_H_

typedef struct IPU_Task_Struct_s IPU_Task_Struct_t;

#include "mi_ipu_task.h"

int MI_IPU_IRQ_Init(ipu_dev_t *pstIpuDev, IPU_Task_Struct_t **ppastTaskStruct, MI_IPU_drv_struct_t *pstDrvStruct);

int MI_IPU_IRQ_Deinit(ipu_dev_t *pstIpuDev);

#endif
