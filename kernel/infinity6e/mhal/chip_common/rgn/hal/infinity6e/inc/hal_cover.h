#ifndef _CHIP_COMMON_RGN_HAL_INFINITY6E_INC_HAL_COVER_H_
#define _CHIP_COMMON_RGN_HAL_INFINITY6E_INC_HAL_COVER_H_


typedef enum
{
    E_HAL_ISPSCL0_COVER = 0,
    E_HAL_ISPSCL1_COVER = 1,
    E_HAL_ISPSCL2_COVER = 2,
    E_HAL_DIP_COVER_ID = 3,
    E_HAL_COVER_ID_NUM = 4,
} HalCoverIdType_e;

typedef enum
{
    E_HAL_COVER_BWIN_ID_0 = 0,
    E_HAL_COVER_BWIN_ID_1 = 1,
    E_HAL_COVER_BWIN_ID_2 = 2,
    E_HAL_COVER_BWIN_ID_3 = 3,
    E_HAL_COVER_BWIN_ID_NUM = 4,
} HalCoverWinIdType_e;

typedef enum
{
    E_HAL_COVER_CMDQ_VPE_ID_0 = 0,
    E_HAL_COVER_CMDQ_DIVP_ID_1 = 1,
    E_HAL_COVER_CMDQ_ID_NUM = 1,
} HalCoverCmdqIdType_e;

#endif
