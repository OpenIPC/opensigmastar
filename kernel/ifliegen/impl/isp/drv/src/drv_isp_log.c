#include "isp_macros.h"

int g_ispLogLevel = 6;
u32 g_ispLogPoint[16];

void DRV_ISP_LogSetLevel(int lv)
{
    g_ispLogLevel = lv;
}

void DRV_ISP_LogGetLevel(void)
{
    CamOsPrintf("config level = %d, setting level = %d\n", 3, g_ispLogLevel);
}

void DRV_ISP_LogSetPoint(int point, int enable)
{
    u32 mask;

    if (point == -1)
    {
        CamOsMemset(g_ispLogPoint, enable != 0 ? -1 : 0, sizeof(g_ispLogPoint));
        return;
    }
    if ((u32)point >= 512)
    {
        return;
    }
    mask = 1 << (point & 0x1f);
    if (enable == 0)
    {
        g_ispLogPoint[point >> 5] &= ~mask;
    }
    else
    {
        g_ispLogPoint[point >> 5] |= mask;
    }
}

bool DRV_ISP_LogGetPoint(int point)
{
    if ((u32)point > 511)
    {
        return false;
    }
    return ((1 << (point & 0x1fU)) & g_ispLogPoint[point >> 5]) != 0;
}
