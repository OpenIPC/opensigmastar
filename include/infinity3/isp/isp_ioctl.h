#ifndef _ISP_IOCTL_H_
#define _ISP_IOCTL_H_

#include "MsTypes.h"

u32 isp_ioctl_get_isp_flag(void);
int IspIoctl(int, void *);

#endif
