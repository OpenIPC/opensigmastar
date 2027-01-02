#ifndef _DRV_SCL_UIO_H_
#define _DRV_SCL_UIO_H_

#include "drv_scl_typedef.h"
#include "MsTypes.h"

u32 scl_vip_handle_init(void *handle, scl_handle_t *scl_vip_hal);
u32 scl_vip_handle_release(void *phandle);

#endif
