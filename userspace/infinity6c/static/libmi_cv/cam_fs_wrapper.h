#ifndef _CAM_FS_WRAPPER_H_
#define _CAM_FS_WRAPPER_H_

#include <fcntl.h>
#include "cam_os_wrapper.h"

#define CAM_FS_OK 0

typedef void *CamFsFd;

int CamFsOpen(CamFsFd *ptFd, const char *szPath, unsigned int nFlag, unsigned int nMode);

int CamFsClose(CamFsFd tFd);

int CamFsRead(CamFsFd tFd, void *pBuf, unsigned int nCount);

int CamFsWrite(CamFsFd tFd, const void *pBuf, unsigned int nCount);

int CamFsSeek(CamFsFd tFd, unsigned int nOffset, unsigned int nWhence);

#endif
