#ifndef _HAL_CCIF_CLIENT_H_
#define _HAL_CCIF_CLIENT_H_

#include "ccif_common.h"
#include "mi_common_datatype.h"

int hal_ccif_cpu_init(dev_ccif *dev);
void hal_ccif_cpu_exit(void);

void hal_ccif_to_riscv_package(dev_ccif *dev, ccif_package_t *p_pkg);

void hal_ccif_cpu_get_package(dev_ccif *dev, ccif_package_t *p_pkg);

int ccif_get_channel_package(dev_ccif *dev, ccif_package_t *p_pkg, MI_U32 channel);

#endif
