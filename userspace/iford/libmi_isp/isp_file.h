#ifndef _ISP_FILE_H_
#define _ISP_FILE_H_

#include "cam_fs_wrapper.h"

/* The whole file in memory, NULL if it cannot be read. The caller frees the memory and closes the file */
static char *_MI_ISP_ReadFile(const char *pszFunc, const char *filepath, CamFsFd *ptFd, MI_U32 *pu32Size)
{
    CamFsFd tFd = NULL;
    char *pData;

    if (CamFsOpen(&tFd, filepath, CAM_FS_O_RDONLY, 0) != CAM_FS_OK)
    {
        CamOsPrintf("[%s][%s] File path does not exist. %s not found!\n", __FILE__, pszFunc, filepath);
        return NULL;
    }

    *pu32Size = CamFsSeek(tFd, 0, CAM_FS_SEEK_END);
    pData = CamOsMemCalloc(*pu32Size, 1);
    if (pData == NULL)
    {
        CamOsPrintf("[%s][%s] Memory allocate fail. Size: %d!\n", __FILE__, pszFunc, *pu32Size);
        CamFsClose(tFd);
        return NULL;
    }
    CamFsSeek(tFd, 0, CAM_FS_SEEK_SET);
    CamFsRead(tFd, pData, *pu32Size);
    *ptFd = tFd;

    return pData;
}

#define fclose CamFsClose

#endif
