#ifndef _IMPL_SENSOR_DRV_INC_CSI_CSI_LOG_H_
#define _IMPL_SENSOR_DRV_INC_CSI_CSI_LOG_H_


#define CSI_LOG_ERR 0x2

#define CSI_MSG(level, fmt, arg...) \
    do \
    { \
        if (CsiLogGetEn() & (level)) \
            CamOsPrintf(fmt, ##arg); \
    } while (0)

void CsiLogSetEn(int id, int en);

unsigned int CsiLogGetEn(void);

void CSI_UT_cmd(const char *pCmdStr);

#endif
