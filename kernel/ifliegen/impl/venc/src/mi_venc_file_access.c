#include "cam_os_wrapper.h"
#include "cam_fs_wrapper.h"
#include "mi_common_datatype.h"
#include "mi_print.h"
#include "mi_venc_file_access.h"
#include "venc_macros.h"

int MI_VENC_FILE_AccessWriteFile(CamFsFd tFd, char *buf, int writelen);

CamFsFd MI_VENC_FILE_AccessOpenFile(char *path, int flag, int mode)
{
    CamFsFd tFd = NULL;

    if (CamFsOpen(&tFd, path, flag, mode) != CAM_FS_OK)
        return NULL;
    return tFd;
}

int MI_VENC_FILE_AccessWriteFile(CamFsFd tFd, char *buf, int writelen)
{
    return CamFsWrite(tFd, buf, writelen);
}

int MI_VENC_FILE_AccessCloseFile(CamFsFd tFd)
{
    CamFsClose(tFd);
    return 0;
}

MI_S32 MI_VENC_FILE_AccessMapMemToFile(char *szFileName, void *pVir, MI_U32 u32Size, CamFsFd *ptFd)
{
    CamFsFd pu8Fd;
    MI_U32  u32TotalWriteSize = 0;
    MI_S32  s32WriteSize;

    if (pVir == NULL || u32Size == 0)
    {
        DBG_ERR(153, "phyAddr[%px] size[%u]\n", pVir, u32Size);
        return E_MI_ERR_FAILED;
    }
    if (ptFd == NULL)
    {
        pu8Fd = MI_VENC_FILE_AccessOpenFile(szFileName, CAM_FS_O_RDWR | CAM_FS_O_CREAT | CAM_FS_O_APPEND, 0644);
        if (pu8Fd == NULL)
        {
            DBG_ERR(162, "open %s error\n", szFileName);
            return -1;
        }
    }
    else
    {
        pu8Fd = *ptFd;
        if (pu8Fd == NULL)
        {
            return -1;
        }
    }
    DBG_INFO(171, "dump sz:%d\n", u32Size);
    do
    {
        s32WriteSize = MI_VENC_FILE_AccessWriteFile(pu8Fd, (char *)pVir + u32TotalWriteSize, u32Size - u32TotalWriteSize);
        if (s32WriteSize <= 0)
        {
            DBG_ERR(177, "write %s error\n", szFileName);
            MI_VENC_FILE_AccessCloseFile(pu8Fd);
            if (ptFd != NULL)
            {
                *ptFd = NULL;
            }
            return -1;
        }
        if (~u32TotalWriteSize <= s32WriteSize)
        {
            DBG_ERR(191, "u32TotalWriteSize overflow\n");
            MI_VENC_FILE_AccessCloseFile(pu8Fd);
            return -1;
        }
        u32TotalWriteSize += s32WriteSize;
    } while (u32TotalWriteSize < u32Size);
    if (ptFd == NULL)
    {
        MI_VENC_FILE_AccessCloseFile(pu8Fd);
    }
    return 0;
}
