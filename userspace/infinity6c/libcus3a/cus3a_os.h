#ifndef _CUS3A_OS_H_
#define _CUS3A_OS_H_

#include "cam_os_wrapper.h"

typedef unsigned char u8;
typedef unsigned short u16;
typedef unsigned int u32;
typedef int s32;
typedef unsigned long long u64;

int CamOsSnprintf(char *szBuf, unsigned int nSize, const char *szFmt, ...);

#endif
