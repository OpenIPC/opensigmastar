#include "isp_macros.h"

static u32 g_ispDbgSkipFuncFlag[1][8];

int HAL_ISP_DbgSetSkipFuncCfg(u32 dev, int chn, u32 flag)
{
    int i;

    if (dev != 0)
    {
        ISP_ERR(22, "dev=%d out of range\n", dev);
        return -1;
    }
    if (flag >= E_ISP_SKIP_FUNC_MAX)
    {
        ISP_ERR(26, "flag = 0x%x out of range\n", flag);
        return -1;
    }
    if (chn < 0)
    {
        for (i = 0; i < 8; i++)
        {
            g_ispDbgSkipFuncFlag[0][i] = flag == E_ISP_SKIP_FUNC_NONE ? 0 : g_ispDbgSkipFuncFlag[0][i] | flag;
        }
        ISP_INF(36, "dev[%d] chn[0] flag = 0x%x\n", 0, g_ispDbgSkipFuncFlag[0][0]);
        return 0;
    }
    if (chn > 7)
    {
        ISP_ERR(40, "dev=%d or chn=%d out of range\n", 0, chn);
        return -1;
    }
    g_ispDbgSkipFuncFlag[0][chn] = flag == E_ISP_SKIP_FUNC_NONE ? 0 : g_ispDbgSkipFuncFlag[0][chn] | flag;
    ISP_INF(42, "dev[%d] chn[%d] flag = 0x%x\n", 0, chn, g_ispDbgSkipFuncFlag[0][chn]);
    return 0;
}

bool HAL_ISP_DbgGetSkipFuncCfg(u32 dev, u32 chn, u32 flag)
{
    if (dev == 0 && chn < 8)
    {
        if ((flag & g_ispDbgSkipFuncFlag[0][chn]) == 0)
        {
            return false;
        }
        return true;
    }
    ISP_ERR(51, "dev=%d or chn=%d out of range, flag:%d\n", dev, chn, flag);
    return false;
}
