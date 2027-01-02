#ifndef __IFLIEGEN_OD_INTERNAL_H__
#define __IFLIEGEN_OD_INTERNAL_H__

#include "../../infinity6c/libOD_LINUX/od_internal.h"

#undef OD_VERSION
#ifdef CHIP_IFORD
#define OD_VERSION 20240827
#else
#define OD_VERSION 20250704
#endif

#endif
