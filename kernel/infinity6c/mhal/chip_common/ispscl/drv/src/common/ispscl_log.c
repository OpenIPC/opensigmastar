#include "cam_os_wrapper.h"
#include "../../inc/ispscl_log.h"

static u32 g_uIspSclLogEn = 0x0B;

static char g_as8IspSclLogPrintTimeRecBuf[512];
static u16 g_u16IspSclLogPrintTimeRecIndex;

void IspSclLogSetEn(int id, int en)
{
    u32 u32Mask = id;

    if (en)
        g_uIspSclLogEn |= u32Mask;
    else
        g_uIspSclLogEn &= ~u32Mask;
}

unsigned int IspSclLogGetEn(void)
{
    return g_uIspSclLogEn;
}

void IspSclLogPrintTimeStamp(char *msg)
{
    CamOsTimespec_t tRes;

    if (g_uIspSclLogEn & (0x04 | 0x40))
    {
        CamOsGetMonotonicTime(&tRes);
        if (g_uIspSclLogEn & 0x40)
        {
            if (g_u16IspSclLogPrintTimeRecIndex >= sizeof(g_as8IspSclLogPrintTimeRecBuf))
                g_u16IspSclLogPrintTimeRecIndex = 0;
            g_u16IspSclLogPrintTimeRecIndex += CamOsSnprintf(&g_as8IspSclLogPrintTimeRecBuf[g_u16IspSclLogPrintTimeRecIndex],
                                                             sizeof(g_as8IspSclLogPrintTimeRecBuf) - g_u16IspSclLogPrintTimeRecIndex,
                                                             "\r\n%lu:%s", tRes.nSec * 1000000 + tRes.nNanoSec / 1000, msg);
        }
    }
}

void IspSclLogPrintTimeRec(void)
{
    if (g_u16IspSclLogPrintTimeRecIndex > 255)
        CamOsPrintf("%s", &g_as8IspSclLogPrintTimeRecBuf[251]);

    g_u16IspSclLogPrintTimeRecIndex = 0;
    memset(g_as8IspSclLogPrintTimeRecBuf, 0, sizeof(g_as8IspSclLogPrintTimeRecBuf));
}
