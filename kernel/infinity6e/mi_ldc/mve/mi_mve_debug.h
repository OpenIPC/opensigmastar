#ifndef _MI_MVE_DEBUG_H_
#define _MI_MVE_DEBUG_H_

#ifdef __cplusplus
extern "C"
{
    void CamOsPrintf(const char *szFmt, ...);
    void *CamOsMemAlloc(unsigned int nSize);
    void CamOsMemRelease(void *pPtr);
}
#else
#include "cam_os_wrapper.h"
#endif

#define ALGO_MSG_ERR_COLOR ""

#define ALGO_PRINT(level, fmt, args...) CamOsPrintf("[%s] %s" fmt, #level, level##_COLOR, ##args)

#endif
