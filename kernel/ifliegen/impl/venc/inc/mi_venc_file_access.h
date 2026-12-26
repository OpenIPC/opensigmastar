#ifndef _MI_VENC_FILE_ACCESS_H_
#define _MI_VENC_FILE_ACCESS_H_


#include "cam_fs_wrapper.h"
#include "mi_common_datatype.h"

CamFsFd MI_VENC_FILE_AccessOpenFile(char *path, int flag, int mode);

int MI_VENC_FILE_AccessCloseFile(CamFsFd tFd);

MI_S32 MI_VENC_FILE_AccessMapMemToFile(char *szFileName, void *pVir, MI_U32 u32Size, CamFsFd *ptFd);

#endif
