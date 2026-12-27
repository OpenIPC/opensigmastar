#include "cam_os_wrapper.h"
#include "sensorif_log.h"
#include "sensor_macros.h"

static u32 g_u32CsiLogEn = SNR_LOG_MSG | SNR_LOG_ERR;

void SENSORIF_LOG_SetEn(int id, int en)
{
    if (en)
        g_u32CsiLogEn |= id;
    else
        g_u32CsiLogEn &= ~id;
}

unsigned int SENSORIF_LOG_GetEn(void)
{
    return g_u32CsiLogEn;
}
