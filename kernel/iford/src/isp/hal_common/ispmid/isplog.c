#include "cam_os_wrapper.h"
#include "../isplog.h"

static u32 g_uIspLogEn = 3;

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
    u64 u64Time;

    if ((g_uIspLogEn & 0x44) != 0)
    {
        CamOsGetMonotonicTime(&tRes);
        if ((g_uIspLogEn & 0x40) != 0)
        {
            u64Time = (u64)tRes.nSec * 1000000 + (s64)tRes.nNanoSec / 1000;
            g_u16IspLogPrintTimeRecIndex += CamOsSnprintf(g_s8IspLogPrintTimeRecBuf + g_u16IspLogPrintTimeRecIndex, 0x200 - g_u16IspLogPrintTimeRecIndex, "\r\n%lu:%s", u64Time, msg);
        }
        else
        {
            u64Time = (u64)tRes.nSec * 1000000 + (s64)tRes.nNanoSec / 1000;
            CamOsPrintf("\r\n%lld:%s", u64Time, msg);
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

