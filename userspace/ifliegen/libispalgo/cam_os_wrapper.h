#ifndef _CAM_OS_WRAPPER_H_
#define _CAM_OS_WRAPPER_H_

#include <string.h>
#include <stdlib.h>
#include <stdio.h>

#ifndef NULL
#define NULL ((void *)0)
#endif

#define CAM_OS_MIN(a,b) (((a)<(b))?(a):(b))
#define CAM_OS_MAX(a,b) (((a)>(b))?(a):(b))

typedef unsigned char u8;

typedef short unsigned int u16;

typedef unsigned int u32;

typedef long long unsigned int u64;

typedef int s32;

typedef long long int s64;

void CamOsPrintf(const char *szFmt, ...);

void CamOsMemcpy(void *pDst, const void *pSrc, u32 nSize);

void CamOsMemset(void *pPtr, u32 nVal, u32 nSize);

s32 CamOsSnprintf(char *szBuf, u32 nSize, const char *szFmt, ...);

void CamOsQsort(void *pBase, u32 nNum, u32 nSize, int (*pfnCmp)(const void *, const void *));

void *CamOsMemCalloc(u32 nNum, u32 nSize);

void CamOsMemRelease(void *pPtr);

u64 CamOsMathDivU64(u64 nDividend, u64 nDivisor, u64 *pRemainder);

s64 CamOsMathDivS64(s64 nDividend, s64 nDivisor, s64 *pRemainder);

#endif
