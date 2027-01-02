#ifndef _CHIP_COMMON_RGN_HAL_INFINITY6E_INC_HAL_OSD_H_
#define _CHIP_COMMON_RGN_HAL_INFINITY6E_INC_HAL_OSD_H_


typedef enum
{
    E_HAL_OSD_PORT0 = 0,
    E_HAL_OSD_PORT1 = 1,
    E_HAL_OSD_PORT2 = 2,
    E_HAL_OSD_DIP = 3,
    E_HAL_OSD_LDC = 4,
    E_HAL_OSD_ID_MAX = 5,
} HalOsdIdType_e;

typedef enum
{
    E_HAL_GOP_AE0 = 0,
    E_HAL_GOP_AE1 = 1,
    E_HAL_GOP_AE2 = 2,
    E_HAL_GOP_AE3 = 3,
    E_HAL_GOP_AE4 = 4,
    E_HAL_GOP_AE5 = 5,
    E_HAL_GOP_AE6 = 6,
    E_HAL_GOP_AE7 = 7,
} HalOsdColorInvWindowIdType_e;

#endif
