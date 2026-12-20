#include "cam_os_wrapper.h"
#include "../../inc/ispscl_log.h"

static u32 g_uIspSclLogEn = ISPSCL_LOG_INFO | ISPSCL_LOG_ERR | ISPSCL_LOG_FLOW;

static char _g_u8sIspSclLogPrintTimeRecBuf[512];
static u16 _g_u16IspSclLogPrintTimeRecIndex;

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

    if (g_uIspSclLogEn & (ISPSCL_LOG_TIME | ISPSCL_LOG_TIME_REC))
    {
        CamOsGetMonotonicTime(&tRes);
        if (g_uIspSclLogEn & ISPSCL_LOG_TIME_REC)
        {
            _g_u16IspSclLogPrintTimeRecIndex += CamOsSnprintf(&_g_u8sIspSclLogPrintTimeRecBuf[_g_u16IspSclLogPrintTimeRecIndex],
                                                              sizeof(_g_u8sIspSclLogPrintTimeRecBuf) - _g_u16IspSclLogPrintTimeRecIndex,
                                                              "\r\n%lu:%s", tRes.nSec * 1000000 + tRes.nNanoSec / 1000, msg);
        }
        else
        {
            CamOsPrintf("\r\n%lu:%s", tRes.nSec * 1000000 + tRes.nNanoSec / 1000, msg);
        }
    }
}

void IspSclLogPrintTimeRec(void)
{
    if (_g_u16IspSclLogPrintTimeRecIndex)
    {
        CamOsPrintf("%s", _g_u8sIspSclLogPrintTimeRecBuf);
        if (_g_u16IspSclLogPrintTimeRecIndex > 255)
            CamOsPrintf("%s", &_g_u8sIspSclLogPrintTimeRecBuf[251]);
    }
    _g_u16IspSclLogPrintTimeRecIndex = 0;
    memset(_g_u8sIspSclLogPrintTimeRecBuf, 0, sizeof(_g_u8sIspSclLogPrintTimeRecBuf));
}
