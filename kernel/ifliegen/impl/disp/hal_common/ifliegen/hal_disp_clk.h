#ifndef _HAL_DISP_CLK_H_
#define _HAL_DISP_CLK_H_


#include "hal_disp_chip.h"
#include "mi_common_datatype.h"

typedef enum
{
    E_HAL_DISP_CLK_GP_CTRL_NONE = 0,
    E_HAL_DISP_CLK_GP_CTRL_HDMI = 1,
    E_HAL_DISP_CLK_GP_CTRL_LCD = 2,
    E_HAL_DISP_CLK_GP_CTRL_DAC = 4,
    E_HAL_DISP_CLK_GP_CTRL_MIPIDSI = 8,
    E_HAL_DISP_CLK_GP_CTRL_CVBS = 16,
    E_HAL_DISP_CLK_GP_CTRL_BT1120_SDR = 32,
    E_HAL_DISP_CLK_GP_CTRL_BT1120_DDR = 64,
    E_HAL_DISP_CLK_GP_CTRL_MIPIDSI_1 = 128,
    E_HAL_DISP_CLK_GP_CTRL_HDMI_DAC = 5,
    E_HAL_DISP_CLK_GP_CTRL_HVP = 256,
    E_HAL_DISP_CLK_GP_CTRL_LVDS = 512,
    E_HAL_DISP_CLK_GP_CTRL_LVDS_1 = 1024,
    E_HAL_DISP_CLK_GP_CTRL_DUAL_LVDS = 2048,
    E_HAL_DISP_CLK_GP_CTRL_INTERNAL = 32768,
} HAL_DISP_CLK_GpCtrlType_e;

typedef struct
{
    MI_U8 bEn;
    HAL_DISP_CLK_GpCtrlType_e eType;
} HAL_DISP_CLK_GpCtrlConfig_t;

void HAL_DISP_CLK_SetClkDispPixel0(MI_U32 u32Dev, MI_U8 bEn, MI_U32 u32ClkRate);

void HAL_DISP_CLK_SetBasicClkgen(HAL_DISP_CLK_Type_e enClkType, MI_U8 bEn, MI_U32 u32ClkRate);

MI_U32 HAL_DISP_CLK_MapBasicClkgenToIdx(HAL_DISP_CLK_Type_e enClkType, MI_U32 u32ClkRate);

void HAL_DISP_CLK_GetBasicClkgen(HAL_DISP_CLK_Type_e enClkType, MI_U8 *pbEn, MI_U32 *pu32ClkRate);

MI_U32 HAL_DISP_CLK_MapBasicClkgenToRate(HAL_DISP_CLK_Type_e enClkType, MI_U32 u32ClkRateIdx);

void HAL_DISP_CLK_InitGpCtrlCfg(void *pCtx);

void HAL_DISP_CLK_DeInitGpCtrlCfg(void *pCtx);

void HAL_DISP_CLK_SetGpCtrlCfg(void *pCtx);

void HAL_DISP_CLK_Init(MI_U8 bEn);

void HAL_DISP_CLK_SetOdclk(HAL_DISP_CLK_GpCtrlType_e *eDevType, MI_U8 *u8bEn);

MI_U8 HAL_DISP_CLK_GetClkMuxAttr(MI_U32 u32Idx);

void HAL_DISP_CLK_GetClkDispPixel0(MI_U32 u32Dev, MI_U8 *pbEn, MI_U32 *pu32ClkRate);

MI_U32 HAL_DISP_CLK_GetClkDispPllId(MI_U8 u8LpllId);

MI_U32 HAL_DISP_CLK_GetDispPixelClkId(MI_U32 u32Dev);

#endif
