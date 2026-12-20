#ifndef _CHIP_COMMON_HDMITX_HAL_MERCURY6_HDMITX_HAL_HDMITX_TOP_TBL_H_
#define _CHIP_COMMON_HDMITX_HAL_MERCURY6_HDMITX_HAL_HDMITX_TOP_TBL_H_

#include "../../../../../include/common/mhal_common.h"

typedef enum
{
    HAL_HDMITX_IP_NORMAL = 0,
    HAL_HDMITX_IP_COMMON = 1,
} E_HAL_HDMITX_IP_TYPE;

typedef struct
{
    MS_U8 *pData;
    MS_U16 u16RegNum;
    E_HAL_HDMITX_IP_TYPE enIPType;
} HAL_HDMITX_INFO;

extern HAL_HDMITX_INFO stHAL_HDMITX_TOP_TBL[2];

#endif
