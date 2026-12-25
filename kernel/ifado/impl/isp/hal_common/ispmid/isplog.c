#include "cam_os_wrapper.h"
#include "../isplog.h"

static u32 g_uIspLogEn = ISP_LOG_DBG | ISP_LOG_ERR;

static char g_s8IspLogPrintTimeRecBuf[512];
static u16 g_u16IspLogPrintTimeRecIndex;

void IspLogSetEn(int id, int en);
unsigned int IspLogGetEn(void);
void IspLogPrintTimeStamp(char *msg);
void IspLogPrintTimeRec(void);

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
            g_u16IspLogPrintTimeRecIndex += CamOsSnprintf(g_s8IspLogPrintTimeRecBuf + g_u16IspLogPrintTimeRecIndex,
                                                           sizeof(g_s8IspLogPrintTimeRecBuf) - g_u16IspLogPrintTimeRecIndex,
                                                           "\n%lu:%s", tRes.nSec * 1000000 + tRes.nNanoSec / 1000, msg);
            if (g_u16IspLogPrintTimeRecIndex >= sizeof(g_s8IspLogPrintTimeRecBuf))
            {
                g_u16IspLogPrintTimeRecIndex = 0;
            }
        }
        else
        {
            CamOsPrintf("\n%lld:%s", tRes.nSec * 1000000 + tRes.nNanoSec / 1000, msg);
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
    CamOsMemset(g_s8IspLogPrintTimeRecBuf, 0, sizeof(g_s8IspLogPrintTimeRecBuf));
}

