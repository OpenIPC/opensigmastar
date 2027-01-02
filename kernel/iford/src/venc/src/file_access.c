#include "cam_os_wrapper.h"
#include "cam_fs_wrapper.h"
#include "mi_common_datatype.h"
#include "internal/kernel/mi_print.h"
#include "../inc/file_access.h"
#include "../mi_venc_log.h"

CamFsFd OpenFile(char *path, int flag, int mode);
int WriteFile(CamFsFd tFd, char *buf, int writelen);
int CloseFile(CamFsFd tFd);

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
    MI_S32 MVar2;
    CamFsFd tFd;
    int iVar3;
    u32 uVar4;

    if ((pVir == NULL) || (u32Size == 0))
    {
        DBG_ERR(152, "phyAddr[%px] size[%u]\n", pVir, u32Size);
        MVar2 = 0x1f;
    }
    else
    {
        tFd = OpenFile(szFileName,0x40c040c,0x1a4);
        if (tFd == (CamFsFd)0x0)
        {
            DBG_ERR(160, "open %s error\n", szFileName);
            MVar2 = -1;
        }
        else
        {
            uVar4 = 0;
            DBG_INFO(166, "dump sz:%d\n", u32Size);
            do
            {
                iVar3 = WriteFile(tFd,(char *)((int)pVir + uVar4),u32Size - uVar4);
                uVar4 = uVar4 + iVar3;
            } while (uVar4 < u32Size);
            CloseFile(tFd);
            MVar2 = 0;
        }
    }
    return MVar2;
}
