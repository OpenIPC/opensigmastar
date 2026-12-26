#include "cam_os_wrapper.h"
#include "cam_fs_wrapper.h"
#include "mi_common_datatype.h"
#include "../../../interface/include/internal/kernel/mi_print.h"
#include "../inc/file_access.h"

MI_BOOL IS_PRINT_MATCH_venc(int level, const char *file, const char *func);
CamFsFd OpenFile(char *path, int flag, int mode);
int WriteFile(CamFsFd tFd, char *buf, int writelen);
int CloseFile(CamFsFd tFd);

#define MI_PRINT_MATCH IS_PRINT_MATCH_venc

CamFsFd OpenFile(char *path, int flag, int mode)
{
    CamFsFd tFd = NULL;

    if (CamFsOpen(&tFd, path, flag, mode) != CAM_FS_OK)
        return NULL;
    return tFd;
}

int WriteFile(CamFsFd tFd, char *buf, int writelen)
{
    return CamFsWrite(tFd, buf, writelen);
}

int CloseFile(CamFsFd tFd)
{
    CamFsClose(tFd);
    return 0;
}

MI_S32 _MI_VENC_MapMemToFile(char *szFileName, void *pVir, MI_U32 u32Size)
{
    CamFsFd tFd;
    MI_S32 s32Ret;
    MI_U32 u32Done = 0;

    if (pVir == NULL || u32Size == 0)
    {
        DBG_ERR(153, "phyAddr[%px] size[%u]\n", pVir, u32Size);
        return E_MI_ERR_FAILED;
    }
    tFd = OpenFile(szFileName, CAM_FS_O_RDWR | CAM_FS_O_CREAT | CAM_FS_O_APPEND, 0644);
    if (tFd == NULL)
    {
        DBG_ERR(161, "open %s error\n", szFileName);
        return -1;
    }
    DBG_INFO(165, "dump sz:%d\n", u32Size);
    do
    {
        s32Ret = WriteFile(tFd, (char *)pVir + u32Done, u32Size - u32Done);
        if (s32Ret <= 0)
        {
            DBG_ERR(171, "write %s error\n", szFileName);
            CloseFile(tFd);
            return -1;
        }
        u32Done += s32Ret;
    } while (u32Done < u32Size);
    CloseFile(tFd);
    return 0;
}
