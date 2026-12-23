#include "cam_os_wrapper.h"
#include "../../inc/csi_log.h"
#include "../../pub/drv_csi.h"

void DrvCsiUt(const char *pCmdStr);

void DrvCsiUt(const char *pCmdStr)
{
    char cmd[64] = "";

    sscanf(pCmdStr, "%63s", cmd);

    if (strcmp(cmd, "dbg") == 0)
    {
        u8 n;
        u32 u32DbgEn;

        sscanf(pCmdStr, "%63s %u", cmd, &u32DbgEn);
        for (n = 0; n < 8; n++)
            CsiLogSetEn(n, (u32DbgEn >> n) & 1);
    }
    else if (strcmp(cmd, "recv_size_chk") == 0)
    {
        u32 uId;
        u32 uImgW;
        u32 uImgH;

        sscanf(pCmdStr, "%63s %u %u %u", cmd, &uId, &uImgW, &uImgH);
        DrvCsiDbgSetRecvSize(uId, uImgW, uImgH);
    }
}
