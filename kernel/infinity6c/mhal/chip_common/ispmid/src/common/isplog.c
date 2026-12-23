#include "cam_os_wrapper.h"
#include "../../inc/isplog.h"

void IspLogPrintTimeRec(void);

static u32 g_uIspLogEn = ISP_LOG_DBG | ISP_LOG_ERR | ISP_LOG_INFO;

static char g_s8IspLogPrintTimeRecBuf[512];
static u16 g_u16IspLogPrintTimeRecIndex;

void IspLogSetEn(int id, int en)
{
    u32 u32Mask = id;

    if (en)
        g_uIspLogEn |= u32Mask;
    else
        g_uIspLogEn &= ~u32Mask;
}

unsigned int IspLogGetEn(void)
{
    return g_uIspLogEn;
}

void IspLogPrintTimeStamp(char *msg)
{
    CamOsTimespec_t tRes;

    if (g_uIspLogEn & (ISP_LOG_TIME | ISP_LOG_ISR))
    {
        CamOsGetMonotonicTime(&tRes);
        if (g_uIspLogEn & ISP_LOG_TIME)
        {
            if (g_u16IspLogPrintTimeRecIndex >= sizeof(g_s8IspLogPrintTimeRecBuf))
                g_u16IspLogPrintTimeRecIndex = 0;
            g_u16IspLogPrintTimeRecIndex += CamOsSnprintf(g_s8IspLogPrintTimeRecBuf + g_u16IspLogPrintTimeRecIndex,
                                                           sizeof(g_s8IspLogPrintTimeRecBuf) - g_u16IspLogPrintTimeRecIndex,
                                                           "\r\n%lu:%s", tRes.nSec * 1000000 + tRes.nNanoSec / 1000, msg);
        }
        else
        {
            CamOsPrintf("\r\n%lu:%s", tRes.nSec * 1000000 + tRes.nNanoSec / 1000, msg);
        }
    }
}

void IspLogPrintTimeRec(void)
{
    if (g_u16IspLogPrintTimeRecIndex)
    {
        CamOsPrintf("%s", g_s8IspLogPrintTimeRecBuf);
        if (g_u16IspLogPrintTimeRecIndex > 255)
            CamOsPrintf("%s", g_s8IspLogPrintTimeRecBuf + 251);
    }
    g_u16IspLogPrintTimeRecIndex = 0;
    memset(g_s8IspLogPrintTimeRecBuf, 0, sizeof(g_s8IspLogPrintTimeRecBuf));
}
