#include "cam_os_wrapper.h"
#include "../../inc/isplog.h"

void IspLogSetEn(int id, int en);
unsigned int IspLogGetEn(void);
void IspLogPrintTimeStamp(char *msg);
void IspLogPrintTimeRec(void);

static unsigned int g_uIspLogEn = 3;

static char _g_u8sIspLogPrintTimeRecBuf[512];
static short unsigned int _g_u16IspLogPrintTimeRecIndex;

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
            _g_u16IspLogPrintTimeRecIndex += CamOsSnprintf(_g_u8sIspLogPrintTimeRecBuf + _g_u16IspLogPrintTimeRecIndex,
                                                           sizeof(_g_u8sIspLogPrintTimeRecBuf) - _g_u16IspLogPrintTimeRecIndex,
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
    if (_g_u16IspLogPrintTimeRecIndex)
    {
        CamOsPrintf("%s", _g_u8sIspLogPrintTimeRecBuf);
        if (_g_u16IspLogPrintTimeRecIndex > 255)
            CamOsPrintf("%s", _g_u8sIspLogPrintTimeRecBuf + 251);
    }
    _g_u16IspLogPrintTimeRecIndex = 0;
    memset(_g_u8sIspLogPrintTimeRecBuf, 0, sizeof(_g_u8sIspLogPrintTimeRecBuf));
}
