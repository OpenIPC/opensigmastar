#ifndef _INTERFACE_INCLUDE_IPU_IPU_IRQ_H_
#define _INTERFACE_INCLUDE_IPU_IPU_IRQ_H_

#include "ipu_common_datatype.h"
#include "ipu_task.h"

enum irqreturn
{
    IRQ_NONE = 0,
    IRQ_HANDLED = 1,
    IRQ_WAKE_THREAD = 2,
};

typedef enum irqreturn irqreturn_t;

int MI_IPU_CCIF_dev_init(ipu_dev_t *pstIpuDev, IPU_Task_Struct_t **ppastTaskStruct, MI_IPU_drv_struct *pstDrvStruct);

int MI_IPU_CCIF_dev_deinit(ipu_dev_t *pstIpuDev);

#endif
