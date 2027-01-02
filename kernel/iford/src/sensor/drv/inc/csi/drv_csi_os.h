#ifndef _IMPL_SENSOR_DRV_INC_CSI_DRV_CSI_OS_H_
#define _IMPL_SENSOR_DRV_INC_CSI_DRV_CSI_OS_H_

#include <linux/types.h>
#include "cam_os_wrapper.h"

void *csi_ioremap(u32 u32PhyAddr, u32 u32Size);

void csi_iounmap(void *pVirtAddr);

int csi_devnode_init(void);

void *csi_module_get_dev(void);

int csi_of_property_read_u32(const char *name, u32 *value);

int csi_of_property_read_u32_array(const char *name, u32 *value, size_t size);

int csi_irq_of_parse_and_map(int index);

int csi_request_irq(unsigned int irq, const char *name, void *dev);

void csi_free_irq(unsigned int irq, void *dev);

int csi_register_misc_device(void);

void csi_unregister_misc_device(void);

#endif
