#ifndef _CHIP_COMMON_VIF_DRV_INC_VIF_LOG_H_
#define _CHIP_COMMON_VIF_DRV_INC_VIF_LOG_H_

#include "cam_os_wrapper.h"

#define VIF_LOG_LV_DBG  0x1
#define VIF_LOG_LV_ERR  0x2
#define VIF_LOG_LV_WRN  0x4
#define VIF_LOG_LV_INFO 0x8

#define VIFLOG(lv, fmt, args...) \
    do { \
        if (VIFLogGetEn() & (lv)) \
            CamOsPrintf(fmt, ##args); \
    } while (0)

#define VIF_PIPE_LOG(pipe, lv, fmt, args...) \
    do { \
        if (VIFPipeDbgGetEn(pipe) && (VIFLogGetEn() & (lv))) \
            CamOsPrintf(fmt, ##args); \
    } while (0)

void VIFLogSetEn(int id, int en);

unsigned int VIFLogGetEn(void);

void VIFPipeDbgSetEn(u8 pipe, u8 en);

u32 VIFPipeDbgGetEn(u8 pipe);

#endif
