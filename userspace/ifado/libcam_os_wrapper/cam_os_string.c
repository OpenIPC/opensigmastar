#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "cam_os_wrapper.h"

#define CAM_OS_CACHE_LINE_SIZE 64

s32 CamOsSprintf(char *szBuf, const char *szFmt, ...)
{
    va_list tArgs;
    s32 nRet;

    va_start(tArgs, szFmt);
    nRet = vsprintf(szBuf, szFmt, tArgs);
    va_end(tArgs);

    return nRet;
}

void *CamOsMemcpy(void *pDst, const void *pSrc, u32 nSize)
{
    return memcpy(pDst, pSrc, nSize);
}

void *CamOsMemset(void *pBuf, s32 nVal, u32 nSize)
{
    return memset(pBuf, nVal, nSize);
}

s32 CamOsMemcmp(const void *pA, const void *pB, u32 nSize)
{
    return memcmp(pA, pB, nSize);
}

size_t CamOsStrlen(const char *szStr)
{
    return strlen(szStr);
}

char *CamOsStrncpy(char *szDst, const char *szSrc, size_t nSize)
{
    return strncpy(szDst, szSrc, nSize);
}

void CamOsQsort(void *pBase, size_t nNum, size_t nSize, int (*pfnCompare)(const void *, const void *))
{
    qsort(pBase, nNum, nSize, pfnCompare);
}

u32 CamOsGetCacheLineSize(void)
{
    return CAM_OS_CACHE_LINE_SIZE;
}
