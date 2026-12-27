#include "mi_common_datatype.h"
#include "mi_module_define.h"

#define CSI_LANE_NUM 9
#define CSI_LOG_ERR 0x2
#define CSI_MSG(level, fmt, arg...) \
    do \
    { \
        if (CSI_LOG_GetEn() & (level)) \
            CamOsPrintf(fmt, ##arg); \
    } while (0)
#define CSI_PAD_NUM  3
#define REG_PADGPIO_SR_IO00 0x43
#define SNR_LOG(level, fmt, arg...) \
    do \
    { \
        if (SENSORIF_LOG_GetEn() & (level)) \
            CamOsPrintf(fmt, ##arg); \
    } while (0)
#define SNR_LOG_DBG 0x8
#define SNR_LOG_ERR 0x2
#define SNR_LOG_MSG 0x1
