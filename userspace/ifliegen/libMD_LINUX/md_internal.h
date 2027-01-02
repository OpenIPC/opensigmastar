#ifndef __IFLIEGEN_MD_INTERNAL_H__
#define __IFLIEGEN_MD_INTERNAL_H__

#include "../../infinity6c/libMD_LINUX/md_internal.h"

#undef MD_VERSION_STRING
#undef MD_VERSION_NUMBER
#ifdef CHIP_IFORD
#define MD_VERSION_STRING "20240827"
#define MD_VERSION_NUMBER 20240827
#else
#define MD_VERSION_STRING "20250704"
#define MD_VERSION_NUMBER 20250704
#endif

#endif
