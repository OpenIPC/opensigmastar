#include "cam_os_wrapper.h"
#include "csi_log.h"
#include "drv_csi.h"
#include "sensor_macros.h"

void CSI_UT_Cmd(const char *pCmdStr)
{
    char cmd[64];

    CamOsSscanf(pCmdStr, "%s", cmd);

    if (CamOsStrncmp(cmd, "dbg", CamOsStrlen("dbg")) == 0)
    {
        u8 n;
        u32 u32DbgEn;

        CamOsSscanf(pCmdStr, "%s %u", cmd, &u32DbgEn);
        for (n = 0; n < 8; n++)
            CSI_LOG_SetEn(n, (u32DbgEn >> n) & 0x1);
        goto CSI_UT_EXIT;
    }

    if (CamOsStrncmp(cmd, "recv_size_chk", CamOsStrlen("recv_size_chk")) == 0)
    {
        u32 uId;
        u32 uImgW;
        u32 uImgH;

        CamOsSscanf(pCmdStr, "%s %u %u %u", cmd, &uId, &uImgW, &uImgH);
        DRV_CSI_DbgSetRecvSize(uId, uImgW, uImgH);
        goto CSI_UT_EXIT;
    }

CSI_UT_EXIT:
    return;
}

int CSI_UT_CsiIoCtl(unsigned int cmd, void *p)
{
    return 0;
}
