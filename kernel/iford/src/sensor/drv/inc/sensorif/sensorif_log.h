#ifndef _IMPL_SENSOR_DRV_INC_SENSORIF_SENSORIF_LOG_H_
#define _IMPL_SENSOR_DRV_INC_SENSORIF_SENSORIF_LOG_H_

#include "cam_os_wrapper.h"

#define SNR_LOG_MSG 0x1
#define SNR_LOG_ERR 0x2
#define SNR_LOG_WRN 0x4
#define SNR_LOG_DBG 0x8

#define SNR_LOG(level, fmt, arg...) \
    do \
    { \
        if (SNRIFLogGetEn() & (level)) \
            CamOsPrintf(fmt, ##arg); \
    } while (0)

void SNRIFLogSetEn(int id, int en);

unsigned int SNRIFLogGetEn(void);

#endif
