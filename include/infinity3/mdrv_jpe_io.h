#ifndef _MDRV_JPE_IO_H_
#define _MDRV_JPE_IO_H_

#include <linux/ioctl.h>
#include <linux/types.h>

#define JPE_IOC_MAGIC 'J'

#define JPE_IOC_INIT 0x20004a00
#define JPE_IOC_ENCODE_FRAME 0x20004a01
#define JPE_IOC_GETBITS _IOW(JPE_IOC_MAGIC, 2, __u32)
#define JPE_IOC_GET_CAPS _IOW(JPE_IOC_MAGIC, 3, __u32)
#define JPE_IOC_SET_OUTBUF _IOW(JPE_IOC_MAGIC, 4, __u32)

#endif
