#include "isp_macros.h"

u32 HAL_ISP_ClkGetDefaultValue(u32 dev, u32 *pClkRateId)
{
    if (pClkRateId != NULL)
    {
        *pClkRateId = 0;
    }
    return 288000000;
}

u32 HAL_ISP_ClkGetAutoDscRate(u32 ispClkRate)
{
    u32 id;
    u32 isp2DscClkTable[4][2];

    isp2DscClkTable[0][0] = 288000000;
    isp2DscClkTable[0][1] = 192000000;
    isp2DscClkTable[1][0] = 172000000;
    isp2DscClkTable[1][1] = 0x75aef40;
    isp2DscClkTable[2][0] = 320000000;
    isp2DscClkTable[2][1] = 240000000;
    isp2DscClkTable[3][0] = 384000000;
    isp2DscClkTable[3][1] = 288000000;
    for (id = 0; id < 4; id++)
    {
        if (isp2DscClkTable[id][0] == ispClkRate)
        {
            return isp2DscClkTable[id][1];
        }
    }
    return 0;
}
