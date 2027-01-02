#ifndef _IMPL_ISP_HAL_COMMON_ISPLOG_H_
#define _IMPL_ISP_HAL_COMMON_ISPLOG_H_

unsigned int IspLogGetEn(void);

#define ISP_LOG_DBG 0x1
#define ISP_LOG_ERR 0x2
#define ISP_LOG_ISR 0x4
#define ISP_LOG_INFO 0x8
#define ISP_LOG_SHD 0x10
#define ISP_LOG_TIME 0x40

#define ISPMID_LOG(lv, fmt, ...) \
    do \
    { \
        if (IspLogGetEn() & (lv)) \
            CamOsPrintf(fmt, ##__VA_ARGS__); \
    } while (0)
#define ISPMID_DBG(fmt, ...) ISPMID_LOG(ISP_LOG_DBG, fmt, ##__VA_ARGS__)
#define ISPMID_ERR(fmt, ...) ISPMID_LOG(ISP_LOG_ERR, fmt, ##__VA_ARGS__)
#define ISPMID_ISR(fmt, ...) ISPMID_LOG(ISP_LOG_ISR, fmt, ##__VA_ARGS__)
#define ISPMID_INFO(fmt, ...) ISPMID_LOG(ISP_LOG_INFO, fmt, ##__VA_ARGS__)
#define ISPMID_SHD(fmt, ...) ISPMID_LOG(ISP_LOG_SHD, fmt, ##__VA_ARGS__)

void IspLogSetEn(int id, int en);
unsigned int IspLogGetEn(void);

void IspLogPrintTimeStamp(char *msg);

#endif
