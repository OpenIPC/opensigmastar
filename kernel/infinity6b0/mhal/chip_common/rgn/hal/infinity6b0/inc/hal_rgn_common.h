#ifndef _MHAL_CHIP_COMMON_RGN_HAL_INFINITY6B0_INC_HAL_RGN_COMMON_H_
#define _MHAL_CHIP_COMMON_RGN_HAL_INFINITY6B0_INC_HAL_RGN_COMMON_H_

#define TRUE 1
#define FALSE 0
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
    E_HAL_RGN_CMDQ_ID_NUM = 2,
} HalRgnCmdqIdType_e;

typedef enum
{
    E_HAL_RGN_OSD_FLAG_PORT0 = 1,
    E_HAL_RGN_OSD_FLAG_PORT1 = 2,
    E_HAL_RGN_OSD_FLAG_PORT2 = 4,
    E_HAL_RGN_OSD_FLAG_PORT3 = 8,
    E_HAL_RGN_OSD_FLAG_DIP = 16,
} HalRgnOsdFlag_e;

#endif
