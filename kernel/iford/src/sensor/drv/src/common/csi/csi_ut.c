#include "cam_os_wrapper.h"
#include "../../../inc/csi/csi_log.h"
#include "../../../inc/csi/drv_csi.h"

void CSI_UT_cmd(const char *pCmdStr)
{
    char cmd[64];

    CamOsSscanf(pCmdStr, "%s", cmd);

    if (CamOsStrncmp(cmd, "dbg", CamOsStrlen("dbg")) == 0)
    {
        u32 nLevel;
        u32 i;

        CamOsSscanf(pCmdStr, "%s %u", cmd, &nLevel);
        for (i = 0; i < 8; i++)
            CsiLogSetEn(i, (nLevel >> i) & 1);
    }
    else if (CamOsStrncmp(cmd, "recv_size_chk", CamOsStrlen("recv_size_chk")) == 0)
    {
        u32 nSnrPad;
        u32 nWidth;
        u32 nHeight;

        CamOsSscanf(pCmdStr, "%s %u %u %u", cmd, &nSnrPad, &nWidth, &nHeight);
        DRV_CSI_DbgSetRecvSize(nSnrPad, nWidth, nHeight);
    }
}
