#ifndef _MHAL_CHIP_COMMON_SENSORIF_DRV_INC_SENSORIF_LOG_H_
#define _MHAL_CHIP_COMMON_SENSORIF_DRV_INC_SENSORIF_LOG_H_

#define SNRIF_LOG_ERR (0x1)
#define SNRIF_LOG_WRN (0x2)
#define SNRIF_LOG_DBG (0x8)
#define SNRIF_DMSG(level, fmt, args...)     \
    do                                      \
    {                                       \
        if (SNRIFLogGetEn() & (level))      \
            CamOsPrintf(fmt, ##args);       \
    } while (0)


unsigned int SNRIFLogGetEn(void);

#endif
