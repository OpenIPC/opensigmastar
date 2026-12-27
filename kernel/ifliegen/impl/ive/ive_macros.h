#ifndef _IVE_MACROS_H_
#define _IVE_MACROS_H_

#include "cam_os_wrapper.h"

#define IVE_MSG_ERR "(3)"
#define IVE_MSG_WRN "(4)"

#define IVE_MSG(level, fmt, ...) CamOsPrintf("[%s, %s] " fmt, level, __func__, ##__VA_ARGS__)

#endif
