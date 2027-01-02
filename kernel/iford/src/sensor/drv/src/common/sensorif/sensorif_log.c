#include "cam_os_wrapper.h"
#include "../../../inc/sensorif/sensorif_log.h"

static u32 g_u32SnrIfLogEn = 0xf;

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
