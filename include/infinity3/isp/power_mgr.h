#ifndef _POWER_MGR_H_
#define _POWER_MGR_H_

#include "ptasking.h"
#include "camera_info.h"

typedef struct
{
    PThreadData thread;
    CameraInfo_t *camera;
} power_mgr_handle;

void power_mgr_release(power_mgr_handle *handle);

#endif
