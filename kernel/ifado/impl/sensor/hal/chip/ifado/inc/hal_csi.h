#ifndef _IMPL_SENSOR_HAL_CHIP_IFADO_INC_HAL_CSI_H_
#define _IMPL_SENSOR_HAL_CHIP_IFADO_INC_HAL_CSI_H_

#include "cam_os_wrapper.h"
#include "reg_csi2_mac_common.h"
#include "reg_csi2_mipi0.h"
#include "reg_dphy_ana_common.h"
#include "reg_dphy_dig_common.h"

extern u32 g_au32OtpBanks[];

extern u32 g_au32CsiBanks[];

extern u32 g_au32CsiAtopBanks[];

extern u32 g_au32CsiAnaLaneSelect[3][9];

extern u32 g_au32CsiAnaLanePnSwap[3][9];

extern u32 g_au32Csusmipi_padigLaneSelect[3][9];

extern u32 g_au32Csusmipi_padigLanePnSwap[3][9];

extern volatile MIPIGroup_t *g_ptMipiAtop[];

extern volatile DPHYAnaCommon_t *g_ptAna[];

extern volatile DPHYdigCommon_t *g_ptDig[];

extern volatile CSImacCommon_t *g_ptMac[];

extern volatile void *g_ptChipTop;

extern volatile u16 *g_ptOtp[];

extern volatile u32 g_u32MipiMode;

typedef enum
{
    E_CSI_CLK_DISABLE = -1,
    E_CSI_CLK_108M = 0,
    E_CSI_CLK_86M = 1,
    E_CSI_CLK_144M = 2,
    E_CSI_CLK_172M = 3,
    E_CSI_CLK_216M = 4,
    E_CSI_CLK_288M = 5,
    E_CSI_CLK_40M = 6,
    E_CSI_CLK_24M = 7,
    E_CSI_CLK_12M = 8,
    E_CSI_CLK_123M = 9,
    E_CSI_CLK_320M = 10,
    E_CSI_CLK_384M = 11,
    E_CSI_CLK_432M = 12,
    E_CSI_CLK_240M = 13,
} CsiClk_e;

#endif
