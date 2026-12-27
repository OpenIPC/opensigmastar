#ifndef _MI_DEVICE_ATTR_H_
#define _MI_DEVICE_ATTR_H_

#include <time.h>

typedef struct mi_device_attr_s
{
    int         midev_fd;
    int         mipid;
    int         debugFd;
    int         debugLevel;
    time_t      debugModified;
    const char *moduleName;
} mi_device_attr_t;

void MI_COMMON_Init(void);
int  _MI_WRAPPER_DEVICE_Open(mi_device_attr_t *pstDeviceAttr);
int  _MI_WRAPPER_DEVICE_Close(mi_device_attr_t *pstDeviceAttr);

#endif
