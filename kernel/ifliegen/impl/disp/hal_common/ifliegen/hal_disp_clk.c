#include "hal_disp_clk.h"
#include "disp_debug.h"
#include "disp_macros.h"
#include "drv_disp_ctx.h"
#include "drv_disp_os.h"
#include "hal_disp.h"
#include "hal_disp_chip.h"
#include "hal_disp_utility.h"

#define REG_CLKGEN_ODCLK (*(volatile MI_U16 *)(0xFD000000 + (0x113348 << 1)))

#define PARSING_CLK_GP_CTRL_TYPE(x) \
    ((x) == E_HAL_DISP_CLK_GP_CTRL_HDMI ? "HDMI" \
     : (x) == E_HAL_DISP_CLK_GP_CTRL_LCD ? "LCD" \
     : (x) == E_HAL_DISP_CLK_GP_CTRL_DAC ? "DAC" \
     : (x) == E_HAL_DISP_CLK_GP_CTRL_MIPIDSI ? "MIPIDSI" \
     : (x) == E_HAL_DISP_CLK_GP_CTRL_CVBS ? "CVBS" \
     : (x) == E_HAL_DISP_CLK_GP_CTRL_HDMI_DAC ? "HDMI_DAC" \
     : (x) == E_HAL_DISP_CLK_GP_CTRL_LVDS ? "LVDS" \
     : (x) == E_HAL_DISP_CLK_GP_CTRL_LVDS_1 ? "LVDS_1" \
     : (x) == E_HAL_DISP_CLK_GP_CTRL_DUAL_LVDS ? "DUAL_LVDS" \
     : (x) == E_HAL_DISP_CLK_GP_CTRL_NONE ? "NONE" \
     : "UNKNOWN")

typedef struct
{
    MI_U32 u32Reg;
    MI_U16 u16Mask;
    MI_U16 u16Shift;
} HAL_DISP_CLK_SetReg_t;

MI_U32 g_u32DispClkNum = E_HAL_DISP_CLK_NUM;
MI_U32 g_u32DispClkDispPllId = E_HAL_DISP_CLK_DISPPLL_CLK;
MI_U32 g_u32DispPiexClkId = E_HAL_DISP_CLK_DISP_PIXEL_0;
HAL_DISP_CLK_GpCtrlConfig_t g_stDispClkGpCtrlCfg[HAL_DISP_DEVICE_MAX];

static void _HAL_DISP_CLK_FillRegStruct(HAL_DISP_CLK_SetReg_t *pCfg, MI_U32 u32Reg, MI_U16 u16Mak, MI_U16 u16shift)
{
    pCfg->u32Reg = u32Reg;
    pCfg->u16Mask = u16Mak;
    pCfg->u16Shift = u16shift;
}

static void _HAL_DISP_CLK_GetVal(MI_U16 u16Val, MI_U8 *pbEn, MI_U32 *pu32ClkRate)
{
    *pbEn = u16Val & 0x1 ? 0 : 1;
    *pu32ClkRate = u16Val >> 2;
}

static MI_U16 _HAL_DISP_CLK_SetVal(MI_U8 bEn, MI_U32 u32ClkRate, MI_U16 u16shift)
{
    MI_U16 u16Val;

    u16Val = bEn ? 0 : 1 << u16shift;
    u16Val |= u32ClkRate << (u16shift + 2);
    return u16Val;
}

void HAL_DISP_CLK_SetOdclk(HAL_DISP_CLK_GpCtrlType_e *eDevType, MI_U8 *u8bEn)
{
    MI_U8 idx;
    MI_U16 u16Val;

    for (idx = 0; idx < HAL_DISP_DEVICE_MAX; idx++)
    {
        if (eDevType[idx] & E_HAL_DISP_CLK_GP_CTRL_LCD)
        {
            u16Val = u8bEn[idx] ? 0 : 1;
            REG_CLKGEN_ODCLK = (REG_CLKGEN_ODCLK & ~0x00F0) | ((u16Val << 4) & 0x00F0);
            REG_CLKGEN_ODCLK = (REG_CLKGEN_ODCLK & ~0x0F00) | ((u16Val << 8) & 0x0F00);
        }
    }
}

MI_U8 HAL_DISP_CLK_GetClkMuxAttr(MI_U32 u32Idx)
{
    return u32Idx == E_HAL_DISP_CLK_DISPPLL_CLK ? 0 : 1;
}

void HAL_DISP_CLK_GetClkDispPixel0(MI_U32 u32Dev, MI_U8 *pbEn, MI_U32 *pu32ClkRate)
{
    MI_U16 u16Val = 0;

    if (u32Dev == 0)
    {
        u16Val = HAL_DISP_UTILITY_R2BYTEDirect(0x103892) & 0x3F;
    }
    _HAL_DISP_CLK_GetVal(u16Val, pbEn, pu32ClkRate);
}

void HAL_DISP_CLK_SetClkDispPixel0(MI_U32 u32Dev, MI_U8 bEn, MI_U32 u32ClkRate)
{
    if (DRV_DISP_OS_SetPixelClkConfig(u32Dev, u32ClkRate) == 0)
    {
        MI_U16 u16Val;
        HAL_DISP_CLK_SetReg_t stCfg;

        if (u32Dev == 0)
        {
            _HAL_DISP_CLK_FillRegStruct(&stCfg, 0x103892, 0x3F, 0);
        }
        else
        {
            DISP_ERR(127, ", Dev Not Support:%d\n", u32Dev);
            return;
        }
        u16Val = _HAL_DISP_CLK_SetVal(bEn, u32ClkRate, stCfg.u16Shift);
        HAL_DISP_UTILITY_W2BYTEMSKDirectAndNoshadow(stCfg.u32Reg, u16Val, stCfg.u16Mask);
    }
}

MI_U32 HAL_DISP_CLK_MapBasicClkgenToIdx(HAL_DISP_CLK_Type_e enClkType, MI_U32 u32ClkRate)
{
    MI_U32 u32ClkIdx = 0;

    switch (enClkType)
    {
        case E_HAL_DISP_CLK_FCLK:
            u32ClkIdx = 0;
            break;
        case E_HAL_DISP_CLK_DISP_PIXEL_0:
            u32ClkIdx = 6;
            break;
        case E_HAL_DISP_CLK_DISPPLL_CLK:
            u32ClkIdx = 0;
            break;
        default:
            DISP_ERR(153, ", Type Not Support:%d\n", enClkType);
            break;
    }
    return u32ClkIdx;
}

MI_U32 HAL_DISP_CLK_MapBasicClkgenToRate(HAL_DISP_CLK_Type_e enClkType, MI_U32 u32ClkRateIdx)
{
    MI_U32 u32ClkRate = 0;

    switch (enClkType)
    {
        case E_HAL_DISP_CLK_FCLK:
            u32ClkRate = u32ClkRateIdx == 0   ? 345000000
                         : u32ClkRateIdx == 1 ? 384000000
                         : u32ClkRateIdx == 2 ? 320000000
                         : u32ClkRateIdx == 3 ? 288000000
                         : u32ClkRateIdx == 4 ? 216000000
                                              : 345000000;
            break;
        case E_HAL_DISP_CLK_DISP_PIXEL_0:
            u32ClkRate = u32ClkRateIdx == 0   ? 320000000
                         : u32ClkRateIdx == 1 ? 288000000
                         : u32ClkRateIdx == 2 ? 384000000
                         : u32ClkRateIdx == 3 ? 172000000
                         : u32ClkRateIdx == 4 ? 54000000
                                              : 320000000;
            break;
        case E_HAL_DISP_CLK_DISPPLL_CLK:
            u32ClkRate = 148500000;
            break;
        default:
            DISP_ERR(184, ", Type Not Support:%d\n", enClkType);
            break;
    }
    return u32ClkRate;
}

void HAL_DISP_CLK_GetBasicClkgen(HAL_DISP_CLK_Type_e enClkType, MI_U8 *pbEn, MI_U32 *pu32ClkRate)
{
    MI_U16 u16Val;
    HAL_DISP_CLK_SetReg_t stCfg;

    switch (enClkType)
    {
        case E_HAL_DISP_CLK_FCLK:
            _HAL_DISP_CLK_FillRegStruct(&stCfg, 0x1038C8, 0x1F, 0);
            break;
        case E_HAL_DISP_CLK_DISP_PIXEL_0:
            _HAL_DISP_CLK_FillRegStruct(&stCfg, 0x103892, 0x1F, 0);
            break;
        case E_HAL_DISP_CLK_DISPPLL_CLK:
            _HAL_DISP_CLK_FillRegStruct(&stCfg, 0x103780, 0x8000, 15);
            break;
        default:
            DISP_ERR(206, ", Type Not Support:%d\n", enClkType);
            return;
    }
    u16Val = (HAL_DISP_UTILITY_R2BYTEDirect(stCfg.u32Reg) & stCfg.u16Mask) >> stCfg.u16Shift;
    _HAL_DISP_CLK_GetVal(u16Val, pbEn, pu32ClkRate);
}

void HAL_DISP_CLK_SetBasicClkgen(HAL_DISP_CLK_Type_e enClkType, MI_U8 bEn, MI_U32 u32ClkRate)
{
    HAL_DISP_CLK_SetReg_t stCfg;
    MI_U16 u16Val;

    switch (enClkType)
    {
        case E_HAL_DISP_CLK_FCLK:
            _HAL_DISP_CLK_FillRegStruct(&stCfg, 0x1038C8, 0x1F, 0);
            break;
        case E_HAL_DISP_CLK_DISP_PIXEL_0:
            _HAL_DISP_CLK_FillRegStruct(&stCfg, 0x103892, 0x1F, 0);
            break;
        case E_HAL_DISP_CLK_DISPPLL_CLK:
            _HAL_DISP_CLK_FillRegStruct(&stCfg, 0x103780, 0x8000, 15);
            break;
        default:
            DISP_ERR(231, ", Type Not Support:%d\n", enClkType);
            return;
    }
    u16Val = _HAL_DISP_CLK_SetVal(bEn, u32ClkRate, stCfg.u16Shift);
    HAL_DISP_UTILITY_W2BYTEMSKDirectAndNoshadow(stCfg.u32Reg, u16Val, stCfg.u16Mask);
}

void HAL_DISP_CLK_InitGpCtrlCfg(void *pCtx)
{
    DRV_DISP_CTX_Config_t *pstDispCtxCfg = (DRV_DISP_CTX_Config_t *)pCtx;
    DRV_DISP_CTX_DeviceContain_t *pstDevContain = NULL;
    HAL_DISP_HwContain_t *pstHalHwContain = NULL;

    if (pstDispCtxCfg)
    {
        pstDevContain = pstDispCtxCfg->pstCtxContain->pstDevContain[pstDispCtxCfg->u32ContainIdx];
        if (pstDevContain && pstDevContain->u32DevId < HAL_DISP_DEVICE_MAX)
        {
            pstHalHwContain = pstDispCtxCfg->pstCtxContain->pstHalHwContain;
            if (pstHalHwContain && pstHalHwContain->bClkGpCtrl[pstDevContain->u32DevId] == 0)
            {
                CamOsMemset(g_stDispClkGpCtrlCfg, 0, sizeof(g_stDispClkGpCtrlCfg));
                pstDispCtxCfg->pstCtxContain->pstHalHwContain->pvClkGpCtrl[pstDevContain->u32DevId] =
                    &g_stDispClkGpCtrlCfg[pstDevContain->u32DevId];
                pstHalHwContain->bClkGpCtrl[pstDevContain->u32DevId] = 1;
            }
        }
    }
}

void HAL_DISP_CLK_DeInitGpCtrlCfg(void *pCtx)
{
    DRV_DISP_CTX_Config_t *pstDispCtxCfg = (DRV_DISP_CTX_Config_t *)pCtx;
    DRV_DISP_CTX_DeviceContain_t *pstDevContain =
        pstDispCtxCfg->pstCtxContain->pstDevContain[pstDispCtxCfg->u32ContainIdx];
    HAL_DISP_HwContain_t *pstHalHwContain = pstDispCtxCfg->pstCtxContain->pstHalHwContain;

    if (pstHalHwContain->bClkGpCtrl[pstDevContain->u32DevId] == 1)
    {
        pstHalHwContain->pvClkGpCtrl[pstDevContain->u32DevId] = NULL;
        pstHalHwContain->bClkGpCtrl[pstDevContain->u32DevId] = 0;
    }
}

void HAL_DISP_CLK_SetGpCtrlCfg(void *pCtx)
{
    DRV_DISP_CTX_Config_t *pstDispCtxCfg = (DRV_DISP_CTX_Config_t *)pCtx;
    HAL_DISP_CLK_GpCtrlConfig_t *pstClkGpCtrlCfg[HAL_DISP_DEVICE_MAX];
    HAL_DISP_CLK_GpCtrlType_e eDevType[HAL_DISP_DEVICE_MAX];
    MI_U8 u8bEn[HAL_DISP_DEVICE_MAX];
    MI_U8 idx;
    HAL_DISP_CLK_GpCtrlConfig_t stFameClkGpCtrlCfg = {0, E_HAL_DISP_CLK_GP_CTRL_NONE};

    for (idx = 0; idx < HAL_DISP_DEVICE_MAX; idx++)
    {
        pstClkGpCtrlCfg[idx] = pstDispCtxCfg->pstCtxContain->pstHalHwContain->pvClkGpCtrl[idx]
                                   ? pstDispCtxCfg->pstCtxContain->pstHalHwContain->pvClkGpCtrl[idx]
                                   : &stFameClkGpCtrlCfg;
        eDevType[idx] = pstClkGpCtrlCfg[idx]->eType;
        u8bEn[idx] = pstClkGpCtrlCfg[idx]->bEn;
    }
    DISP_DBG(305, DISP_DBG_LEVEL_CLK, ", Dev0(%d, %s)\n", u8bEn[0], PARSING_CLK_GP_CTRL_TYPE(eDevType[0]));
    HAL_DISP_CLK_SetOdclk(eDevType, u8bEn);
}

void HAL_DISP_CLK_Init(MI_U8 bEn) {}

MI_U32 HAL_DISP_CLK_GetClkDispPllId(MI_U8 u8LpllId)
{
    return g_u32DispClkDispPllId;
}

MI_U32 HAL_DISP_CLK_GetDispPixelClkId(MI_U32 u32Dev)
{
    return g_u32DispPiexClkId;
}
