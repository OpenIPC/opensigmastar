#ifndef _CAM_FS_WRAPPER_H_
#define _CAM_FS_WRAPPER_H_

#include "cam_os_wrapper.h"

#ifndef O_RDONLY
#define O_RDONLY 00000000
#endif

#ifndef SEEK_SET
#define SEEK_SET 0
#endif
#ifndef SEEK_END
#define SEEK_END 2
#endif

typedef int s32;

typedef enum
{
    CAM_FS_OK   = 0,
    CAM_FS_FAIL = -1,
} CamFsRet_e;

typedef void *CamFsFd;

CamFsRet_e CamFsOpen(CamFsFd *ptFd, const char *szPath, u32 nFlag, u32 nMode);

CamFsRet_e CamFsClose(CamFsFd tFd);

s32 CamFsRead(CamFsFd tFd, void *pBuf, u32 nCount);

s32 CamFsSeek(CamFsFd tFd, u32 nOffset, u32 nWhence);

#endif
