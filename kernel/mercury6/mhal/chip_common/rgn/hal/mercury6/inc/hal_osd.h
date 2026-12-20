#ifndef _CHIP_COMMON_RGN_HAL_MERCURY6_INC_HAL_OSD_H_
#define _CHIP_COMMON_RGN_HAL_MERCURY6_INC_HAL_OSD_H_


typedef enum
{
    E_HAL_OSD_PORT0 = 0,
    E_HAL_OSD_PORT1 = 1,
    E_HAL_OSD_PORT2 = 2,
    E_HAL_OSD_DIP = 3,
    E_HAL_OSD_LDC = 4,
    E_HAL_OSD_PORT3 = 5,
    E_HAL_OSD_PORT4 = 6,
    E_HAL_OSD_PORT5 = 7,
    E_HAL_OSD_DISP0_CUR = 8,
    E_HAL_OSD_DISP0_UI = 9,
    E_HAL_OSD_DISP1_CUR = 10,
    E_HAL_OSD_DISP1_UI = 11,
    E_HAL_OSD_ID_MAX = 12,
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
