#ifndef _CHIP_COMMON_ISPSCL_DRV_INC_ISPSCL_LOG_H_
#define _CHIP_COMMON_ISPSCL_DRV_INC_ISPSCL_LOG_H_

#define ISPSCL_LOG_INFO     0x01
#define ISPSCL_LOG_ERR      0x02
#define ISPSCL_LOG_TIME     0x04
#define ISPSCL_LOG_FLOW     0x08
#define ISPSCL_LOG_TIME_REC 0x40

#define ISPSCL_LOG(lv, fmt, args...)            \
    do                                          \
    {                                           \
        if (IspSclLogGetEn() & (lv))            \
            CamOsPrintf(fmt, ##args);           \
    } while (0)

unsigned int IspSclLogGetEn(void);

#endif
