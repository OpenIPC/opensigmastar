#ifndef _IMPL_SENSOR_HAL_CHIP_IFADO_INC_HAL_CSI_H_
#define _IMPL_SENSOR_HAL_CHIP_IFADO_INC_HAL_CSI_H_

#include "cam_os_wrapper.h"
#include "reg_csi2_mac_common.h"
#include "reg_csi2_mipi0.h"
#include "reg_dphy_ana_common.h"
#include "reg_dphy_dig_common.h"

#define CSI_PAD_NUM  3
#define CSI_LANE_NUM 9

extern u32 g_au32CsiBanks[6];

extern u32 g_au32CsiAtopBanks[1];

extern u32 g_au32CsiAnaLaneSelect[CSI_PAD_NUM][CSI_LANE_NUM];

extern u32 g_au32CsiAnaLanePnSwap[CSI_PAD_NUM][CSI_LANE_NUM];

extern volatile MIPIGroup_t *g_ptMipiAtop[1];

extern volatile DPHYAnaCommon_t *g_ptAna[2];

extern volatile DPHYdigCommon_t *g_ptDig[2];

extern volatile CSImacCommon_t *g_ptMac[2];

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
