#ifndef _CHIP_COMMON_RGN_HAL_MERCURY6_INC_HAL_RGN_COMMON_H_
#define _CHIP_COMMON_RGN_HAL_MERCURY6_INC_HAL_RGN_COMMON_H_

#include <linux/kern_levels.h>

#ifndef TRUE
#define TRUE 1
#endif
#ifndef FALSE
#define FALSE 0
#endif

#define HAL_RGN_DBG_LV_HAL      0x01
#define HAL_RGN_DBG_LV_REG      0x04
#define HAL_RGN_DBG_LV_REGMSK   0x08

#define HALRGNDBG(lv, fmt, args...) \
    do { if (gbrgndbglv & (lv)) CamOsPrintf(KERN_DEBUG fmt, ##args); } while (0)
#define HALRGNERR(fmt, args...) CamOsPrintf(KERN_WARNING fmt, ##args)


typedef enum
{
    E_HAL_RGN_CMDQ_VPE_ID_0 = 0,
    E_HAL_RGN_CMDQ_DIVP_ID_1 = 1,
    E_HAL_RGN_CMDQ_LDC_ID_2 = 2,
    E_HAL_RGN_CMDQ_DISP_ID_3 = 3,
    E_HAL_RGN_CMDQ_ID_NUM = 4,
} HalRgnCmdqIdType_e;

typedef enum
{
    E_HAL_RGN_OSD_FLAG_PORT0 = 1,
    E_HAL_RGN_OSD_FLAG_PORT1 = 2,
    E_HAL_RGN_OSD_FLAG_PORT2 = 4,
    E_HAL_RGN_OSD_FLAG_PORT3 = 8,
    E_HAL_RGN_OSD_FLAG_DIP = 16,
    E_HAL_RGN_OSD_FLAG_LDC = 32,
    E_HAL_RGN_OSD_FLAG_PORT4 = 64,
    E_HAL_RGN_OSD_FLAG_PORT5 = 128,
    E_HAL_RGN_OSD_FLAG_DISP0_CUR = 256,
    E_HAL_RGN_OSD_FLAG_DISP0_UI = 512,
    E_HAL_RGN_OSD_FLAG_DISP1_CUR = 1024,
    E_HAL_RGN_OSD_FLAG_DISP1_UI = 2048,
} HalRgnOsdFlag_e;

#endif
