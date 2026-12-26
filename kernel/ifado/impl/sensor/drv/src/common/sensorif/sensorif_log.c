#include "cam_os_wrapper.h"
#include "../../../inc/sensorif/sensorif_log.h"

static u32 g_u32SnrIfLogEn = SNR_LOG_MSG | SNR_LOG_ERR | SNR_LOG_DBG;

void SNRIFLogSetEn(int id, int en)
{
    if (en)
        g_u32SnrIfLogEn |= id;
    else
        g_u32SnrIfLogEn &= ~id;
}

unsigned int SNRIFLogGetEn(void)
{
    return g_u32SnrIfLogEn;
}
