#ifndef _HAL_CSI_H_
#define _HAL_CSI_H_


#include "drv_types.h"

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

#endif
