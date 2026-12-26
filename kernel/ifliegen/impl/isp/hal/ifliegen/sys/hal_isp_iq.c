#include "isp_macros.h"

#define ISP_REG_RANGE_W(hal, dest, cfg, first, end) \
    HAL_ISP_RegTableW(hal, (u16 *)(dest) + (first), (u16 *)&(cfg) + (first), (u16 *)&(cfg) + (end))

void HAL_ISP_ApplyObcStaPipe(HAL_ISP_HANDLE hnd, HalIspRegShadow_t *pIspShd, HalIspRegShadowPerFrame_t *pIspShdPerFrame)
{
    ISP_HalHandle_t *hal = hnd;

    ISP_REG_RANGE_W(hal, hal->isp_vif_gain_cfg, pIspShdPerFrame->vif_gain_cfg, 0, 16);
}

void HAL_ISP_ApplyLscStaPipe(HAL_ISP_HANDLE hnd, HalIspRegShadow_t *pIspShd, HalIspRegShadowPerFrame_t *pIspShdPerFrame)
{
    static ISP_RegIndexTableWM_t s_stApplyLSCRegTable[8] = {
        {.offset = 0, .mask = 1},
        {.offset = 0, .mask = 2},
        {.offset = 2, .mask = 0x1fff},
        {.offset = 4, .mask = 0x1fff},
        {.offset = 6, .mask = 31},
        {.offset = 8, .mask = 255},
        {.offset = 10, .mask = 2047},
        {.offset = 12, .mask = 2047},
    };
    ISP_HalHandle_t *hal = hnd;
    volatile hal_reg_isp_vif_lsc0 *dest;

    dest = hal->isp_vif_lsc_cfg;
    HAL_ISP_RegIndexTableWM(hal, dest, &pIspShd->vif_lsc_cfg, s_stApplyLSCRegTable, 8);
    ISP_REG_RANGE_W(hal, dest, pIspShd->vif_lsc_cfg, 32, 94);
    ISP_REG_RANGE_W(hal, dest, pIspShd->vif_lsc_cfg, 96, 158);
    ISP_REG_RANGE_W(hal, dest, pIspShd->vif_lsc_cfg, 160, 222);
}

void HAL_ISP_ApplyAlscStaPipe(HAL_ISP_HANDLE hnd, HalIspRegShadow_t *pIspShd, HalIspRegShadowPerFrame_t *pIspShdPerFrame)
{
    static ISP_RegIndexTableWM_t s_stApplyALSCRegTable[10] = {
        {.offset = 128, .mask = 1},
        {.offset = 128, .mask = 2},
        {.offset = 128, .mask = 4},
        {.offset = 130, .mask = 4095},
        {.offset = 132, .mask = 4095},
        {.offset = 134, .mask = 255},
        {.offset = 134, .mask = 0xff00},
        {.offset = 136, .mask = 255},
        {.offset = 148, .mask = 4095},
        {.offset = 150, .mask = 4095},
    };
    ISP_HalHandle_t *hal = hnd;
    volatile hal_reg_isp_vif_gain *dest;

    dest = hal->isp_vif_gain_cfg;
    HAL_ISP_RegIndexTableWM(hal, dest, &pIspShdPerFrame->vif_gain_cfg, s_stApplyALSCRegTable, 10);
    ISP_REG_RANGE_W(hal, dest, pIspShdPerFrame->vif_gain_cfg, 160, 184);
    ISP_REG_RANGE_W(hal, dest, pIspShdPerFrame->vif_gain_cfg, 192, 216);
}

void HAL_ISP_ApplyDobc1(HAL_ISP_HANDLE hnd, HalIspRegShadow_t *pIspShd, HalIspRegShadowPerFrame_t *pIspShdPerFrame)
{
    static ISP_RegIndexTableWM_t s_stApplyDOBC1RegTable[3] = {
        {.offset = 0, .mask = 1},
        {.offset = 0, .mask = 2},
        {.offset = 0, .mask = 8},
    };
    ISP_HalHandle_t *hal = hnd;
    volatile hal_reg_isp_dobc1 *dest;

    dest = hal->isp_dobc1_cfg;
    HAL_ISP_RegIndexTableWM(hal, dest, &pIspShdPerFrame->isp_dobc1_cfg, s_stApplyDOBC1RegTable, 3);
    ISP_REG_RANGE_W(hal, dest, pIspShdPerFrame->isp_dobc1_cfg, 32, 140);
    ISP_REG_RANGE_W(hal, dest, pIspShdPerFrame->isp_dobc1_cfg, 160, 166);
    ISP_REG_RANGE_W(hal, dest, pIspShdPerFrame->isp_dobc1_cfg, 192, 206);
}

void HAL_ISP_ApplyDobc0(HAL_ISP_HANDLE hnd, HalIspRegShadow_t *pIspShd, HalIspRegShadowPerFrame_t *pIspShdPerFrame)
{
    static ISP_RegIndexTableWM_t s_stApplyDOBC0RegTable[3] = {
        {.offset = 0, .mask = 1},
        {.offset = 0, .mask = 2},
        {.offset = 0, .mask = 8},
    };
    ISP_HalHandle_t *hal = hnd;
    volatile hal_reg_isp_dobc *dest;

    dest = hal->isp_dobc0_cfg;
    HAL_ISP_RegIndexTableWM(hal, dest, &pIspShdPerFrame->isp_dobc0_cfg, s_stApplyDOBC0RegTable, 3);
    ISP_REG_RANGE_W(hal, dest, pIspShdPerFrame->isp_dobc0_cfg, 32, 140);
    ISP_REG_RANGE_W(hal, dest, pIspShdPerFrame->isp_dobc0_cfg, 160, 166);
    ISP_REG_RANGE_W(hal, dest, pIspShdPerFrame->isp_dobc0_cfg, 192, 206);
}

void HAL_ISP_ApplyOgo(HAL_ISP_HANDLE hnd, HalIspRegShadow_t *pIspShd, HalIspRegShadowPerFrame_t *pIspShdPerFrame)
{
    static ISP_RegIndexTableWM_t s_stApplyOGORegTable[2] = {
        {.offset = 0, .mask = 16},
        {.offset = 0, .mask = 32},
    };
    ISP_HalHandle_t *hal = hnd;
    volatile hal_reg_isp_dobc *dest;

    dest = hal->isp_dobc0_cfg;
    HAL_ISP_RegIndexTableWM(hal, dest, &pIspShdPerFrame->isp_dobc0_cfg, s_stApplyOGORegTable, 2);
    ISP_REG_RANGE_W(hal, dest, pIspShdPerFrame->isp_dobc0_cfg, 216, 254);
}

void HAL_ISP_ApplyAiBnr(HAL_ISP_HANDLE hnd, HalIspRegShadow_t *pIspShd, HalIspRegShadowPerFrame_t *pIspShdPerFrame)
{
    static ISP_RegIndexTableWM_t s_stApplyANF0RegTable[4] = {
        {.offset = 0, .mask = 1},
        {.offset = 0, .mask = 4},
        {.offset = 116, .mask = 127},
        {.offset = 174, .mask = 127},
    };
    static ISP_RegIndexTableWM_t s_stApplyANF1RegTable[6] = {
        {.offset = 194, .mask = 112},
        {.offset = 200, .mask = 112},
        {.offset = 202, .mask = 1},
        {.offset = 202, .mask = 112},
        {.offset = 202, .mask = 256},
        {.offset = 204, .mask = 2047},
    };
    ISP_HalHandle_t *hal = hnd;
    volatile hal_reg_isp_aibnr0 *dest;
    volatile hal_reg_isp_aibnr1 *dest1;

    dest = hal->isp_aibnr0_cfg;
    dest1 = hal->isp_aibnr1_cfg;
    HAL_ISP_RegIndexTableWM(hal, dest, &pIspShd->isp_aibnr0_cfg, s_stApplyANF0RegTable, 4);
    ISP_REG_RANGE_W(hal, dest, pIspShd->isp_aibnr0_cfg, 4, 18);
    ISP_REG_RANGE_W(hal, dest, pIspShd->isp_aibnr0_cfg, 20, 22);
    ISP_REG_RANGE_W(hal, dest, pIspShd->isp_aibnr0_cfg, 24, 30);
    ISP_REG_RANGE_W(hal, dest, pIspShd->isp_aibnr0_cfg, 32, 62);
    ISP_REG_RANGE_W(hal, dest, pIspShd->isp_aibnr0_cfg, 64, 94);
    ISP_REG_RANGE_W(hal, dest, pIspShd->isp_aibnr0_cfg, 96, 98);
    ISP_REG_RANGE_W(hal, dest, pIspShd->isp_aibnr0_cfg, 100, 114);
    ISP_REG_RANGE_W(hal, dest, pIspShd->isp_aibnr0_cfg, 118, 124);
    ISP_REG_RANGE_W(hal, dest, pIspShd->isp_aibnr0_cfg, 126, 132);
    ISP_REG_RANGE_W(hal, dest, pIspShd->isp_aibnr0_cfg, 134, 140);
    ISP_REG_RANGE_W(hal, dest, pIspShd->isp_aibnr0_cfg, 142, 156);
    ISP_REG_RANGE_W(hal, dest, pIspShd->isp_aibnr0_cfg, 158, 172);
    ISP_REG_RANGE_W(hal, dest, pIspShd->isp_aibnr0_cfg, 176, 182);
    ISP_REG_RANGE_W(hal, dest, pIspShd->isp_aibnr0_cfg, 184, 190);
    ISP_REG_RANGE_W(hal, dest, pIspShd->isp_aibnr0_cfg, 192, 198);
    ISP_REG_RANGE_W(hal, dest, pIspShd->isp_aibnr0_cfg, 200, 214);
    ISP_REG_RANGE_W(hal, dest, pIspShd->isp_aibnr0_cfg, 216, 230);
    ISP_REG_RANGE_W(hal, dest, pIspShd->isp_aibnr0_cfg, 232, 238);
    ISP_REG_RANGE_W(hal, dest, pIspShd->isp_aibnr0_cfg, 240, 242);
    HAL_ISP_RegIndexTableWM(hal, hal->isp_aibnr1_cfg, &pIspShd->isp_aibnr1_cfg, s_stApplyANF1RegTable, 6);
    ISP_REG_RANGE_W(hal, dest1, pIspShd->isp_aibnr1_cfg, 96, 110);
    ISP_REG_RANGE_W(hal, dest1, pIspShd->isp_aibnr1_cfg, 196, 198);
}

void HAL_ISP_ApplyDpc(HAL_ISP_HANDLE hnd, HalIspRegShadow_t *pIspShd, HalIspRegShadowPerFrame_t *pIspShdPerFrame)
{
    static ISP_RegIndexTableWM_t s_stApplyDPCRegTable0[67] = {
        {.offset = 0, .mask = 1},
        {.offset = 0, .mask = 32},
        {.offset = 0, .mask = 64},
        {.offset = 0, .mask = 256},
        {.offset = 0, .mask = 512},
        {.offset = 10, .mask = 1},
        {.offset = 10, .mask = 2},
        {.offset = 10, .mask = 4},
        {.offset = 10, .mask = 8},
        {.offset = 10, .mask = 16},
        {.offset = 10, .mask = 256},
        {.offset = 10, .mask = 512},
        {.offset = 10, .mask = 1024},
        {.offset = 10, .mask = 2048},
        {.offset = 10, .mask = 0x1000},
        {.offset = 32, .mask = 4095},
        {.offset = 34, .mask = 4095},
        {.offset = 36, .mask = 4095},
        {.offset = 38, .mask = 4095},
        {.offset = 40, .mask = 4095},
        {.offset = 42, .mask = 4095},
        {.offset = 44, .mask = 4095},
        {.offset = 46, .mask = 4095},
        {.offset = 48, .mask = 4095},
        {.offset = 50, .mask = 4095},
        {.offset = 52, .mask = 4095},
        {.offset = 54, .mask = 4095},
        {.offset = 56, .mask = 4095},
        {.offset = 58, .mask = 4095},
        {.offset = 60, .mask = 4095},
        {.offset = 62, .mask = 2047},
        {.offset = 64, .mask = 2047},
        {.offset = 66, .mask = 2047},
        {.offset = 68, .mask = 2047},
        {.offset = 70, .mask = 2047},
        {.offset = 72, .mask = 0xffff},
        {.offset = 74, .mask = 0xffff},
        {.offset = 76, .mask = 0xffff},
        {.offset = 78, .mask = 0xffff},
        {.offset = 80, .mask = 0xffff},
        {.offset = 82, .mask = 0xffff},
        {.offset = 84, .mask = 4095},
        {.offset = 86, .mask = 4095},
        {.offset = 88, .mask = 4095},
        {.offset = 90, .mask = 4095},
        {.offset = 92, .mask = 4095},
        {.offset = 94, .mask = 2047},
        {.offset = 96, .mask = 2047},
        {.offset = 98, .mask = 2047},
        {.offset = 100, .mask = 2047},
        {.offset = 102, .mask = 2047},
        {.offset = 104, .mask = 0xffff},
        {.offset = 106, .mask = 0xffff},
        {.offset = 108, .mask = 0xffff},
        {.offset = 110, .mask = 0xffff},
        {.offset = 112, .mask = 0xffff},
        {.offset = 114, .mask = 0xffff},
        {.offset = 160, .mask = 1},
        {.offset = 160, .mask = 2},
        {.offset = 160, .mask = 4},
        {.offset = 160, .mask = 8},
        {.offset = 160, .mask = 16},
        {.offset = 162, .mask = 15},
        {.offset = 162, .mask = 240},
        {.offset = 162, .mask = 3840},
        {.offset = 162, .mask = 0xf000},
        {.offset = 164, .mask = 15},
    };
    ISP_HalHandle_t *hal = hnd;
    volatile hal_reg_isp_dpc *dest;

    dest = hal->isp_dpc_cfg;
    HAL_ISP_RegIndexTableWM(hal, dest, &pIspShd->isp_dpc_cfg, s_stApplyDPCRegTable0, 67);
    ISP_REG_RANGE_W(hal, dest, pIspShd->isp_dpc_cfg, 116, 118);
    ISP_REG_RANGE_W(hal, dest, pIspShd->isp_dpc_cfg, 120, 134);
    ISP_REG_RANGE_W(hal, dest, pIspShd->isp_dpc_cfg, 166, 176);
    ISP_REG_RANGE_W(hal, dest, pIspShd->isp_dpc_cfg, 178, 188);
}

void HAL_ISP_ApplySpikeNr(HAL_ISP_HANDLE hnd, HalIspRegShadow_t *pIspShd, HalIspRegShadowPerFrame_t *pIspShdPerFrame)
{
    static ISP_RegIndexTableWM_t s_stApplySpikeNRRegTable[23] = {
        {.offset = 64, .mask = 1},
        {.offset = 64, .mask = 2},
        {.offset = 66, .mask = 31},
        {.offset = 64, .mask = 48},
        {.offset = 128, .mask = 15},
        {.offset = 130, .mask = 127},
        {.offset = 130, .mask = 0x7f00},
        {.offset = 132, .mask = 127},
        {.offset = 132, .mask = 0x7f00},
        {.offset = 134, .mask = 127},
        {.offset = 134, .mask = 0x7f00},
        {.offset = 136, .mask = 127},
        {.offset = 136, .mask = 0x7f00},
        {.offset = 138, .mask = 127},
        {.offset = 138, .mask = 0x7f00},
        {.offset = 140, .mask = 127},
        {.offset = 140, .mask = 0x7f00},
        {.offset = 142, .mask = 127},
        {.offset = 142, .mask = 0x7f00},
        {.offset = 144, .mask = 127},
        {.offset = 194, .mask = 31},
        {.offset = 194, .mask = 3840},
        {.offset = 196, .mask = 127},
    };
    ISP_HalHandle_t *hal = hnd;
    volatile hal_reg_isp_ct_spk *dest;

    dest = hal->isp_ct_spk_cfg;
    HAL_ISP_RegIndexTableWM(hal, dest, &pIspShd->isp_ct_spk_cfg, s_stApplySpikeNRRegTable, 23);
    ISP_REG_RANGE_W(hal, dest, pIspShd->isp_ct_spk_cfg, 72, 76);
    ISP_REG_RANGE_W(hal, dest, pIspShd->isp_ct_spk_cfg, 78, 100);
    ISP_REG_RANGE_W(hal, dest, pIspShd->isp_ct_spk_cfg, 104, 126);
    ISP_REG_RANGE_W(hal, dest, pIspShd->isp_ct_spk_cfg, 146, 160);
    ISP_REG_RANGE_W(hal, dest, pIspShd->isp_ct_spk_cfg, 200, 222);
}

void HAL_ISP_ApplyBsnr(HAL_ISP_HANDLE hnd, HalIspRegShadow_t *pIspShd, HalIspRegShadowPerFrame_t *pIspShdPerFrame)
{
}

void HAL_ISP_ApplyDm(HAL_ISP_HANDLE hnd, HalIspRegShadow_t *pIspShd, HalIspRegShadowPerFrame_t *pIspShdPerFrame)
{
    static ISP_RegIndexTableWM_t s_stApplyDMRegTable[23] = {
        {.offset = 0, .mask = 1},
        {.offset = 0, .mask = 16},
        {.offset = 0, .mask = 256},
        {.offset = 0, .mask = 1024},
        {.offset = 0, .mask = 0x3000},
        {.offset = 0, .mask = 0x8000},
        {.offset = 4, .mask = 63},
        {.offset = 6, .mask = 1},
        {.offset = 6, .mask = 2},
        {.offset = 6, .mask = 4},
        {.offset = 8, .mask = 63},
        {.offset = 10, .mask = 15},
        {.offset = 54, .mask = 7},
        {.offset = 56, .mask = 255},
        {.offset = 58, .mask = 1},
        {.offset = 58, .mask = 2},
        {.offset = 58, .mask = 4},
        {.offset = 58, .mask = 112},
        {.offset = 60, .mask = 255},
        {.offset = 62, .mask = 31},
        {.offset = 64, .mask = 7},
        {.offset = 66, .mask = 255},
        {.offset = 68, .mask = 31},
    };
    ISP_HalHandle_t *hal = hnd;
    volatile hal_reg_isp_ci *dest;

    dest = hal->isp_ci_cfg;
    HAL_ISP_RegIndexTableWM(hal, dest, &pIspShd->isp_ci_cfg, s_stApplyDMRegTable, 23);
    ISP_REG_RANGE_W(hal, dest, pIspShd->isp_ci_cfg, 70, 74);
    ISP_REG_RANGE_W(hal, dest, pIspShd->isp_ci_cfg, 32, 42);
    ISP_REG_RANGE_W(hal, dest, pIspShd->isp_ci_cfg, 78, 96);
    ISP_REG_RANGE_W(hal, dest, pIspShd->isp_ci_cfg, 98, 116);
}

void HAL_ISP_ApplyGammaC2A(HAL_ISP_HANDLE hnd, HalIspRegShadow_t *pIspShd, HalIspRegShadowPerFrame_t *pIspShdPerFrame)
{
    static ISP_RegIndexTableWM_t s_stApplyGammaC2ARegTable[4] = {
        {.offset = 0, .mask = 1},
        {.offset = 2, .mask = 2},
        {.offset = 4, .mask = 1},
        {.offset = 6, .mask = 1023},
    };
    ISP_HalHandle_t *hal = hnd;

    HAL_ISP_RegIndexTableWM(hal, hal->isp_pxl2_cfg, &pIspShd->isp_pxl2_cfg, s_stApplyGammaC2ARegTable, 4);
}

void HAL_ISP_ApplyGe(HAL_ISP_HANDLE hnd, HalIspRegShadow_t *pIspShd, HalIspRegShadowPerFrame_t *pIspShdPerFrame)
{
}

void HAL_ISP_ApplyAntict(HAL_ISP_HANDLE hnd, HalIspRegShadow_t *pIspShd, HalIspRegShadowPerFrame_t *pIspShdPerFrame)
{
    static ISP_RegIndexTableWM_t s_stApplyANTICTRegTable[14] = {
        {.offset = 0, .mask = 1},
        {.offset = 0, .mask = 2},
        {.offset = 0, .mask = 4},
        {.offset = 0, .mask = 8},
        {.offset = 0, .mask = 16},
        {.offset = 0, .mask = 32},
        {.offset = 2, .mask = 255},
        {.offset = 4, .mask = 255},
        {.offset = 6, .mask = 4095},
        {.offset = 8, .mask = 255},
        {.offset = 10, .mask = 255},
        {.offset = 12, .mask = 4095},
        {.offset = 14, .mask = 15},
        {.offset = 46, .mask = 15},
    };
    ISP_HalHandle_t *hal = hnd;
    volatile hal_reg_isp_ct_spk *dest;

    dest = hal->isp_ct_spk_cfg;
    HAL_ISP_RegIndexTableWM(hal, dest, &pIspShd->isp_ct_spk_cfg, s_stApplyANTICTRegTable, 14);
    ISP_REG_RANGE_W(hal, dest, pIspShd->isp_ct_spk_cfg, 16, 30);
    ISP_REG_RANGE_W(hal, dest, pIspShd->isp_ct_spk_cfg, 48, 62);
}

void HAL_ISP_ApplyRgbir(HAL_ISP_HANDLE hnd, HalIspRegShadow_t *pIspShd, HalIspRegShadowPerFrame_t *pIspShdPerFrame)
{
}

void HAL_ISP_ApplyFalseColor(HAL_ISP_HANDLE hnd, HalIspRegShadow_t *pIspShd, HalIspRegShadowPerFrame_t *pIspShdPerFrame)
{
}

void HAL_ISP_IqApplyDecomp(HAL_ISP_HANDLE hnd, HalIspRegShadow_t *pIspShd, HalIspRegShadowPerFrame_t *pIspShdPerFrame)
{
    static ISP_RegIndexTableWM_t s_stApplyDECOMPIsp6RegTable[1] = {
        {.offset = 0, .mask = 1},
    };
    ISP_HalHandle_t *hal = hnd;
    volatile hal_reg_isp_decomp *dest;

    dest = hal->isp_decomp_cfg;
    HAL_ISP_RegIndexTableWM(hal, dest, &pIspShd->isp_decomp_cfg, s_stApplyDECOMPIsp6RegTable, 1);
    ISP_REG_RANGE_W(hal, dest, pIspShd->isp_decomp_cfg, 2, 30);
    ISP_REG_RANGE_W(hal, dest, pIspShd->isp_decomp_cfg, 32, 90);
    ISP_REG_RANGE_W(hal, dest, pIspShd->isp_decomp_cfg, 96, 126);
    ISP_REG_RANGE_W(hal, dest, pIspShd->isp_decomp_cfg, 128, 134);
}

void HAL_ISP_ApplyDecompP1(HAL_ISP_HANDLE hnd, HalIspRegShadow_t *pIspShd, HalIspRegShadowPerFrame_t *pIspShdPerFrame)
{
    static ISP_RegIndexTableWM_t s_stApplyDECOMPIsp6RegTable[2] = {
        {.offset = 0, .mask = 1},
        {.offset = 128, .mask = 15},
    };
    ISP_HalHandle_t *hal = hnd;
    volatile hal_reg_isp_decomp1 *dest;

    dest = hal->isp_decomp1_cfg;
    HAL_ISP_RegIndexTableWM(hal, dest, &pIspShd->isp_decomp1_cfg, s_stApplyDECOMPIsp6RegTable, 2);
    ISP_REG_RANGE_W(hal, dest, pIspShd->isp_decomp1_cfg, 2, 30);
    ISP_REG_RANGE_W(hal, dest, pIspShd->isp_decomp1_cfg, 32, 60);
    ISP_REG_RANGE_W(hal, dest, pIspShd->isp_decomp1_cfg, 64, 126);
}

void HAL_ISP_ApplyFpn(HAL_ISP_HANDLE hnd, HalIspRegShadow_t *pIspShd, HalIspRegShadowPerFrame_t *pIspShdPerFrame)
{
    static ISP_RegIndexTableWM_t s_stApplyFPNIsp6RegTable[27] = {
        {.offset = 0, .mask = 1},
        {.offset = 0, .mask = 24},
        {.offset = 68, .mask = 1},
        {.offset = 70, .mask = 255},
        {.offset = 72, .mask = 15},
        {.offset = 74, .mask = 0xffff},
        {.offset = 76, .mask = 255},
        {.offset = 78, .mask = 15},
        {.offset = 80, .mask = 0xffff},
        {.offset = 82, .mask = 255},
        {.offset = 84, .mask = 15},
        {.offset = 86, .mask = 0xffff},
        {.offset = 88, .mask = 255},
        {.offset = 90, .mask = 15},
        {.offset = 92, .mask = 0xffff},
        {.offset = 94, .mask = 255},
        {.offset = 96, .mask = 255},
        {.offset = 98, .mask = 255},
        {.offset = 0, .mask = 4},
        {.offset = 0, .mask = 2},
        {.offset = 2, .mask = 4095},
        {.offset = 4, .mask = 4095},
        {.offset = 10, .mask = 4095},
        {.offset = 12, .mask = 4095},
        {.offset = 8, .mask = 255},
        {.offset = 6, .mask = 255},
        {.offset = 6, .mask = 0xff00},
    };
    ISP_HalHandle_t *hal = hnd;
    volatile hal_reg_isp_fpn *dest;

    dest = hal->isp_fpn_cfg;
    HAL_ISP_RegIndexTableWM(hal, dest, &pIspShd->isp_fpn_cfg, s_stApplyFPNIsp6RegTable, 27);
    ISP_REG_RANGE_W(hal, dest, pIspShd->isp_fpn_cfg, 16, 40);
    ISP_REG_RANGE_W(hal, dest, pIspShd->isp_fpn_cfg, 42, 66);
}

void HAL_ISP_ApplyFpnP1(HAL_ISP_HANDLE hnd, HalIspRegShadow_t *pIspShd, HalIspRegShadowPerFrame_t *pIspShdPerFrame)
{
}

void HAL_ISP_ApplyObc(HAL_ISP_HANDLE hnd, HalIspRegShadow_t *pIspShd, HalIspRegShadowPerFrame_t *pIspShdPerFrame)
{
}

void HAL_ISP_ApplyObcb(HAL_ISP_HANDLE hnd, HalIspRegShadow_t *pIspShd, HalIspRegShadowPerFrame_t *pIspShdPerFrame)
{
}

void HAL_ISP_ApplyObcP1(HAL_ISP_HANDLE hnd, HalIspRegShadow_t *pIspShd, HalIspRegShadowPerFrame_t *pIspShdPerFrame)
{
    static ISP_RegIndexTableWM_t s_stApplyOBCP1RegTable[10] = {
        {.offset = 0, .mask = 1},
        {.offset = 0, .mask = 2},
        {.offset = 2, .mask = 0xffff},
        {.offset = 4, .mask = 0xffff},
        {.offset = 6, .mask = 0xffff},
        {.offset = 8, .mask = 0xffff},
        {.offset = 10, .mask = 0x3fff},
        {.offset = 12, .mask = 0x3fff},
        {.offset = 14, .mask = 0x3fff},
        {.offset = 16, .mask = 0x3fff},
    };
    ISP_HalHandle_t *hal = hnd;

    HAL_ISP_RegIndexTableWM(hal, hal->isp_gain1_cfg, pIspShdPerFrame, s_stApplyOBCP1RegTable, 10);
}

void HAL_ISP_ApplyObcP2(HAL_ISP_HANDLE hnd, HalIspRegShadow_t *pIspShd, HalIspRegShadowPerFrame_t *pIspShdPerFrame)
{
}

void HAL_ISP_ApplyGamma16to16Isp(HAL_ISP_HANDLE hnd, HalIspRegShadow_t *pIspShd, HalIspRegShadowPerFrame_t *pIspShdPerFrame)
{
}

void HAL_ISP_ApplyGammaC2CP1(HAL_ISP_HANDLE hnd, HalIspRegShadow_t *pIspShd, HalIspRegShadowPerFrame_t *pIspShdPerFrame)
{
}

void HAL_ISP_ApplyLsc(HAL_ISP_HANDLE hnd, HalIspRegShadow_t *pIspShd, HalIspRegShadowPerFrame_t *pIspShdPerFrame)
{
    static ISP_RegIndexTableWM_t s_stApplyLSCRegTable[8] = {
        {.offset = 0, .mask = 1},
        {.offset = 0, .mask = 2},
        {.offset = 2, .mask = 0x1fff},
        {.offset = 4, .mask = 0x1fff},
        {.offset = 6, .mask = 31},
        {.offset = 8, .mask = 255},
        {.offset = 10, .mask = 2047},
        {.offset = 12, .mask = 2047},
    };
    ISP_HalHandle_t *hal = hnd;
    volatile hal_reg_isp_lsc *dest1;

    dest1 = hal->isp_lsc_cfg;
    HAL_ISP_RegIndexTableWM(hal, dest1, &pIspShd->isp_lsc_cfg, s_stApplyLSCRegTable, 8);
    ISP_REG_RANGE_W(hal, dest1, pIspShd->isp_lsc_cfg, 32, 94);
    ISP_REG_RANGE_W(hal, dest1, pIspShd->isp_lsc_cfg, 96, 158);
    ISP_REG_RANGE_W(hal, dest1, pIspShd->isp_lsc_cfg, 160, 222);
}

void HAL_ISP_ApplyLscP1(HAL_ISP_HANDLE hnd, HalIspRegShadow_t *pIspShd, HalIspRegShadowPerFrame_t *pIspShdPerFrame)
{
}

void HAL_ISP_ApplyAlsc(HAL_ISP_HANDLE hnd, HalIspRegShadow_t *pIspShd, HalIspRegShadowPerFrame_t *pIspShdPerFrame, u32 sid)
{
    static ISP_RegIndexTableWM_t s_stApplyALSCRegTable[10] = {
        {.offset = 128, .mask = 1},
        {.offset = 128, .mask = 2},
        {.offset = 128, .mask = 4},
        {.offset = 130, .mask = 4095},
        {.offset = 132, .mask = 4095},
        {.offset = 134, .mask = 255},
        {.offset = 134, .mask = 0xff00},
        {.offset = 136, .mask = 255},
        {.offset = 148, .mask = 4095},
        {.offset = 150, .mask = 4095},
    };
    ISP_HalHandle_t *hal = hnd;
    volatile hal_reg_isp_alsc *dest;

    dest = hal->isp_alsc_cfg;
    HAL_ISP_RegIndexTableWM(hal, dest, &pIspShd->isp_alsc_cfg, s_stApplyALSCRegTable, 10);
    ISP_REG_RANGE_W(hal, dest, pIspShd->isp_alsc_cfg, 160, 184);
    ISP_REG_RANGE_W(hal, dest, pIspShd->isp_alsc_cfg, 192, 216);
}

void HAL_ISP_ApplyAlscP1(HAL_ISP_HANDLE hnd, HalIspRegShadow_t *pIspShd, HalIspRegShadowPerFrame_t *pIspShdPerFrame)
{
}

void HAL_ISP_ApplyHdr(HAL_ISP_HANDLE hnd, HalIspRegShadow_t *pIspShd, HalIspRegShadowPerFrame_t *pIspShdPerFrame)
{
    static ISP_RegIndexTableWM_t s_stApplyHdrRegTable[81] = {
        {.offset = 0, .mask = 4},
        {.offset = 0, .mask = 8},
        {.offset = 0, .mask = 16},
        {.offset = 0, .mask = 32},
        {.offset = 0, .mask = 64},
        {.offset = 0, .mask = 128},
        {.offset = 0, .mask = 256},
        {.offset = 0, .mask = 512},
        {.offset = 2, .mask = 0xffff},
        {.offset = 4, .mask = 15},
        {.offset = 6, .mask = 255},
        {.offset = 6, .mask = 0xff00},
        {.offset = 8, .mask = 2047},
        {.offset = 8, .mask = 0x4000},
        {.offset = 8, .mask = 0x8000},
        {.offset = 14, .mask = 0xffff},
        {.offset = 16, .mask = 0xffff},
        {.offset = 18, .mask = 3},
        {.offset = 20, .mask = 0xffff},
        {.offset = 22, .mask = 3},
        {.offset = 24, .mask = 3},
        {.offset = 24, .mask = 12},
        {.offset = 92, .mask = 1},
        {.offset = 92, .mask = 192},
        {.offset = 92, .mask = 0x7000},
        {.offset = 132, .mask = 7},
        {.offset = 132, .mask = 112},
        {.offset = 132, .mask = 1792},
        {.offset = 132, .mask = 0x7000},
        {.offset = 134, .mask = 7},
        {.offset = 134, .mask = 112},
        {.offset = 136, .mask = 511},
        {.offset = 138, .mask = 511},
        {.offset = 140, .mask = 511},
        {.offset = 142, .mask = 511},
        {.offset = 144, .mask = 511},
        {.offset = 146, .mask = 511},
        {.offset = 148, .mask = 511},
        {.offset = 150, .mask = 7},
        {.offset = 150, .mask = 112},
        {.offset = 150, .mask = 1792},
        {.offset = 150, .mask = 0x7000},
        {.offset = 152, .mask = 7},
        {.offset = 152, .mask = 112},
        {.offset = 154, .mask = 511},
        {.offset = 156, .mask = 511},
        {.offset = 158, .mask = 511},
        {.offset = 160, .mask = 511},
        {.offset = 162, .mask = 511},
        {.offset = 164, .mask = 511},
        {.offset = 166, .mask = 511},
        {.offset = 168, .mask = 0xffff},
        {.offset = 170, .mask = 0xffff},
        {.offset = 172, .mask = 15},
        {.offset = 174, .mask = 0xffff},
        {.offset = 176, .mask = 15},
        {.offset = 178, .mask = 0xffff},
        {.offset = 180, .mask = 15},
        {.offset = 182, .mask = 0xffff},
        {.offset = 184, .mask = 15},
        {.offset = 186, .mask = 4095},
        {.offset = 188, .mask = 0xffff},
        {.offset = 190, .mask = 15},
        {.offset = 192, .mask = 0xffff},
        {.offset = 194, .mask = 15},
        {.offset = 196, .mask = 0xffff},
        {.offset = 198, .mask = 15},
        {.offset = 200, .mask = 0xffff},
        {.offset = 202, .mask = 15},
        {.offset = 204, .mask = 0xffff},
        {.offset = 206, .mask = 0xffff},
        {.offset = 208, .mask = 0xffff},
        {.offset = 210, .mask = 0xffff},
        {.offset = 220, .mask = 0xffff},
        {.offset = 222, .mask = 15},
        {.offset = 224, .mask = 0xffff},
        {.offset = 226, .mask = 15},
        {.offset = 228, .mask = 0xffff},
        {.offset = 230, .mask = 15},
        {.offset = 232, .mask = 0xffff},
        {.offset = 234, .mask = 15},
    };
    static ISP_RegIndexTableWM_t s_stApplyHdr1RegTable[35] = {
        {.offset = 32, .mask = 1023},
        {.offset = 34, .mask = 511},
        {.offset = 36, .mask = 15},
        {.offset = 38, .mask = 511},
        {.offset = 40, .mask = 511},
        {.offset = 42, .mask = 511},
        {.offset = 48, .mask = 2047},
        {.offset = 50, .mask = 2047},
        {.offset = 52, .mask = 2047},
        {.offset = 54, .mask = 2047},
        {.offset = 56, .mask = 2047},
        {.offset = 58, .mask = 2047},
        {.offset = 60, .mask = 2047},
        {.offset = 62, .mask = 2047},
        {.offset = 82, .mask = 511},
        {.offset = 82, .mask = 3584},
        {.offset = 84, .mask = 4095},
        {.offset = 86, .mask = 4095},
        {.offset = 88, .mask = 4095},
        {.offset = 90, .mask = 4095},
        {.offset = 100, .mask = 4095},
        {.offset = 102, .mask = 4095},
        {.offset = 104, .mask = 4095},
        {.offset = 106, .mask = 4095},
        {.offset = 108, .mask = 1},
        {.offset = 128, .mask = 1},
        {.offset = 130, .mask = 63},
        {.offset = 130, .mask = 0x3f00},
        {.offset = 156, .mask = 7},
        {.offset = 232, .mask = 1023},
        {.offset = 234, .mask = 1023},
        {.offset = 236, .mask = 0xffff},
        {.offset = 238, .mask = 1023},
        {.offset = 240, .mask = 1023},
        {.offset = 242, .mask = 0xffff},
    };
    ISP_HalHandle_t *hal = hnd;
    volatile hal_reg_isp_hdr *dest;
    volatile u8 *dest1;

    dest = hal->isp_hdr_cfg;
    dest1 = (volatile u8 *)hal->isp_hdr1_cfg;
    HAL_ISP_RegIndexTableWM(hal, dest, &pIspShd->isp_hdr_cfg, s_stApplyHdrRegTable, 81);
    ISP_REG_RANGE_W(hal, dest, pIspShd->isp_hdr_cfg, 26, 56);
    ISP_REG_RANGE_W(hal, dest, pIspShd->isp_hdr_cfg, 96, 126);
    HAL_ISP_RegIndexTableWM(hal, hal->isp_hdr1_cfg, &pIspShd->isp_hdr1_cfg, s_stApplyHdr1RegTable, 35);
    ISP_REG_RANGE_W(hal, dest1, pIspShd->isp_hdr1_cfg, 0, 16);
    ISP_REG_RANGE_W(hal, dest1, pIspShd->isp_hdr1_cfg, 64, 80);
    ISP_REG_RANGE_W(hal, dest1, pIspShd->isp_hdr1_cfg, 132, 134);
    ISP_REG_RANGE_W(hal, dest1, pIspShd->isp_hdr1_cfg, 136, 142);
    ISP_REG_RANGE_W(hal, dest1, pIspShd->isp_hdr1_cfg, 144, 146);
    ISP_REG_RANGE_W(hal, dest1, pIspShd->isp_hdr1_cfg, 148, 154);
    ISP_REG_RANGE_W(hal, dest1, pIspShd->isp_hdr1_cfg, 160, 190);
}

void HAL_ISP_ApplyHdr16to12(HAL_ISP_HANDLE hnd, HalIspRegShadow_t *pIspShd, HalIspRegShadowPerFrame_t *pIspShdPerFrame)
{
}

void HAL_ISP_ApplySdc(HAL_ISP_HANDLE hnd, HalIspRegShadow_t *pIspShd, HalIspRegShadowPerFrame_t *pIspShdPerFrame)
{
}

void HAL_ISP_ApplyNm(HAL_ISP_HANDLE hnd, HalIspRegShadow_t *pIspShd, HalIspRegShadowPerFrame_t *pIspShdPerFrame)
{
}

void HAL_ISP_ApplyPostDn(HAL_ISP_HANDLE hnd, HalIspRegShadow_t *pIspShd, HalIspRegShadowPerFrame_t *pIspShdPerFrame)
{
}

void HAL_ISP_ApplyWdrLoc(HAL_ISP_HANDLE hnd, HalIspRegShadow_t *pIspShd, HalIspRegShadowPerFrame_t *pIspShdPerFrame)
{
    static ISP_RegIndexTableWM_t s_stApplyWdrLocWdr0RegTable[55] = {
        {.offset = 0, .mask = 8},
        {.offset = 0, .mask = 48},
        {.offset = 0, .mask = 128},
        {.offset = 0, .mask = 1536},
        {.offset = 0, .mask = 2048},
        {.offset = 0, .mask = 0x1000},
        {.offset = 0, .mask = 0x2000},
        {.offset = 0, .mask = 0xc000},
        {.offset = 2, .mask = 1},
        {.offset = 2, .mask = 2},
        {.offset = 2, .mask = 4},
        {.offset = 2, .mask = 8},
        {.offset = 2, .mask = 16},
        {.offset = 2, .mask = 32},
        {.offset = 2, .mask = 128},
        {.offset = 2, .mask = 0xff00},
        {.offset = 4, .mask = 4095},
        {.offset = 4, .mask = 0xc000},
        {.offset = 6, .mask = 4095},
        {.offset = 6, .mask = 0xc000},
        {.offset = 8, .mask = 255},
        {.offset = 8, .mask = 0xff00},
        {.offset = 14, .mask = 255},
        {.offset = 14, .mask = 0x7f00},
        {.offset = 14, .mask = 0x8000},
        {.offset = 16, .mask = 15},
        {.offset = 16, .mask = 240},
        {.offset = 16, .mask = 3840},
        {.offset = 18, .mask = 1},
        {.offset = 18, .mask = 16},
        {.offset = 20, .mask = 511},
        {.offset = 24, .mask = 1},
        {.offset = 24, .mask = 2},
        {.offset = 24, .mask = 0xff00},
        {.offset = 26, .mask = 7},
        {.offset = 28, .mask = 3},
        {.offset = 28, .mask = 16},
        {.offset = 36, .mask = 255},
        {.offset = 36, .mask = 0xff00},
        {.offset = 38, .mask = 255},
        {.offset = 38, .mask = 0xff00},
        {.offset = 40, .mask = 255},
        {.offset = 40, .mask = 0xff00},
        {.offset = 42, .mask = 255},
        {.offset = 42, .mask = 0xff00},
        {.offset = 44, .mask = 255},
        {.offset = 46, .mask = 255},
        {.offset = 46, .mask = 1792},
        {.offset = 48, .mask = 255},
        {.offset = 48, .mask = 1792},
        {.offset = 52, .mask = 2047},
        {.offset = 54, .mask = 2047},
        {.offset = 56, .mask = 2047},
        {.offset = 58, .mask = 2047},
        {.offset = 232, .mask = 768},
    };
    static ISP_RegIndexTableWM_t s_stApplyWdrLocWdr1RegTable[15] = {
        {.offset = 0, .mask = 4095},
        {.offset = 2, .mask = 4095},
        {.offset = 4, .mask = 4095},
        {.offset = 6, .mask = 7},
        {.offset = 6, .mask = 112},
        {.offset = 8, .mask = 1023},
        {.offset = 10, .mask = 1023},
        {.offset = 12, .mask = 31},
        {.offset = 12, .mask = 0x1f00},
        {.offset = 18, .mask = 1023},
        {.offset = 20, .mask = 1023},
        {.offset = 22, .mask = 0x1fff},
        {.offset = 24, .mask = 0x1fff},
        {.offset = 26, .mask = 31},
        {.offset = 26, .mask = 0x1f00},
    };
    static ISP_RegIndexTableWM_t s_stApplyWdrLocWdr2RegTable[32] = {
        {.offset = 0, .mask = 15},
        {.offset = 0, .mask = 0xff00},
        {.offset = 2, .mask = 255},
        {.offset = 4, .mask = 255},
        {.offset = 6, .mask = 3},
        {.offset = 6, .mask = 1792},
        {.offset = 8, .mask = 127},
        {.offset = 10, .mask = 127},
        {.offset = 12, .mask = 255},
        {.offset = 14, .mask = 15},
        {.offset = 14, .mask = 0x7ff0},
        {.offset = 16, .mask = 1},
        {.offset = 18, .mask = 255},
        {.offset = 20, .mask = 255},
        {.offset = 22, .mask = 1023},
        {.offset = 24, .mask = 1},
        {.offset = 26, .mask = 255},
        {.offset = 28, .mask = 255},
        {.offset = 30, .mask = 1023},
        {.offset = 32, .mask = 63},
        {.offset = 64, .mask = 63},
        {.offset = 64, .mask = 0x3f00},
        {.offset = 66, .mask = 255},
        {.offset = 68, .mask = 255},
        {.offset = 70, .mask = 255},
        {.offset = 72, .mask = 255},
        {.offset = 80, .mask = 31},
        {.offset = 80, .mask = 0x1f00},
        {.offset = 82, .mask = 1023},
        {.offset = 84, .mask = 1023},
        {.offset = 86, .mask = 127},
        {.offset = 88, .mask = 127},
    };
    ISP_HalHandle_t *hal = hnd;
    volatile hal_reg_isp_wdr0 *dest0;
    volatile hal_reg_isp_wdr1 *dest1;

    dest0 = hal->isp_wdr0_cfg;
    dest1 = hal->isp_wdr1_cfg;
    HAL_ISP_RegIndexTableWM(hal, dest0, &pIspShdPerFrame->isp_wdr0_cfg, s_stApplyWdrLocWdr0RegTable, 55);
    ISP_REG_RANGE_W(hal, dest0, pIspShdPerFrame->isp_wdr0_cfg, 96, 110);
    ISP_REG_RANGE_W(hal, dest0, pIspShdPerFrame->isp_wdr0_cfg, 112, 126);
    HAL_ISP_RegIndexTableWM(hal, hal->isp_wdr1_cfg, &pIspShdPerFrame->isp_wdr1_cfg, s_stApplyWdrLocWdr1RegTable, 15);
    ISP_REG_RANGE_W(hal, dest1, pIspShdPerFrame->isp_wdr1_cfg, 32, 38);
    ISP_REG_RANGE_W(hal, dest1, pIspShdPerFrame->isp_wdr1_cfg, 64, 70);
    HAL_ISP_RegIndexTableWM(hal, hal->isp_wdr2_cfg, &pIspShdPerFrame->isp_wdr2_cfg, s_stApplyWdrLocWdr2RegTable, 32);
}

int HAL_ISP_SetWdrTbl(HAL_ISP_HANDLE hnd, ISP_WDR_TBL_TYPE_e enWdrType, void *pTbl)
{
    return 0;
}

int HAL_ISP_GetWdrTbl(HAL_ISP_HANDLE hnd, ISP_WDR_TBL_TYPE_e enWdrType, void *pTbl)
{
    return 0;
}

void HAL_ISP_ApplyWdrTbl(HAL_ISP_HANDLE hnd, HalIspRegShadow_t *pIspShd, HalIspRegShadowPerFrame_t *pIspShdPerFrame)
{
}

void HAL_ISP_ReadWdrTbl(HAL_ISP_HANDLE hnd, HalIspRegShadow_t *pIspShd)
{
}

void HAL_ISP_Apply3dnr(HAL_ISP_HANDLE hnd, HalIspRegShadow_t *pIspShd, HalIspRegShadowPerFrame_t *pIspShdPerFrame)
{
    static ISP_RegIndexTableWM_t s_stApply3dnr0RegTable[50] = {
        {.offset = 6, .mask = 32},
        {.offset = 6, .mask = 64},
        {.offset = 6, .mask = 16},
        {.offset = 6, .mask = 8},
        {.offset = 6, .mask = 128},
        {.offset = 6, .mask = 768},
        {.offset = 6, .mask = 0x4000},
        {.offset = 6, .mask = 0x8000},
        {.offset = 10, .mask = 192},
        {.offset = 10, .mask = 0xc000},
        {.offset = 10, .mask = 31},
        {.offset = 10, .mask = 0x1f00},
        {.offset = 64, .mask = 127},
        {.offset = 66, .mask = 3},
        {.offset = 66, .mask = 12},
        {.offset = 66, .mask = 48},
        {.offset = 66, .mask = 192},
        {.offset = 66, .mask = 1792},
        {.offset = 72, .mask = 63},
        {.offset = 72, .mask = 0x3f00},
        {.offset = 74, .mask = 63},
        {.offset = 76, .mask = 31},
        {.offset = 76, .mask = 992},
        {.offset = 76, .mask = 0x7c00},
        {.offset = 78, .mask = 31},
        {.offset = 78, .mask = 992},
        {.offset = 78, .mask = 0x7c00},
        {.offset = 80, .mask = 31},
        {.offset = 80, .mask = 992},
        {.offset = 80, .mask = 0x7c00},
        {.offset = 82, .mask = 31},
        {.offset = 82, .mask = 992},
        {.offset = 96, .mask = 1},
        {.offset = 96, .mask = 240},
        {.offset = 96, .mask = 0x1f00},
        {.offset = 156, .mask = 1},
        {.offset = 156, .mask = 510},
        {.offset = 156, .mask = 3584},
        {.offset = 156, .mask = 0xf000},
        {.offset = 158, .mask = 15},
        {.offset = 160, .mask = 0x3fff},
        {.offset = 162, .mask = 15},
        {.offset = 162, .mask = 240},
        {.offset = 162, .mask = 3840},
        {.offset = 192, .mask = 0x7fff},
        {.offset = 194, .mask = 0x7fff},
        {.offset = 196, .mask = 0x7fff},
        {.offset = 198, .mask = 0x7fff},
        {.offset = 154, .mask = 127},
        {.offset = 154, .mask = 256},
    };
    static ISP_RegIndexTableWM_t s_stApply3dnr2RegTable[0];
    static ISP_RegIndexTableWM_t s_stApply3Dnr3RegTable[4] = {
        {.offset = 128, .mask = 1},
        {.offset = 128, .mask = 0xff00},
        {.offset = 130, .mask = 255},
        {.offset = 130, .mask = 0xff00},
    };
    static ISP_RegIndexTableWM_t s_stApplyTnrRegTable[3] = {
        {.offset = 98, .mask = 127},
        {.offset = 98, .mask = 0x7f00},
        {.offset = 120, .mask = 768},
    };
    static ISP_RegIndexTableWM_t s_stApplyTnrLogRegTable[2] = {
        {.offset = 0, .mask = 1},
        {.offset = 0, .mask = 2},
    };
    ISP_HalHandle_t *hal = hnd;
    volatile void *dest0;
    volatile void *dest1;
    volatile void *dest2;
    volatile void *dest3;
    volatile void *dest4;
    volatile void *dest5;

    dest2 = hal->isp_dnr02_cfg;
    dest3 = hal->isp_dnr03_cfg;
    dest0 = hal->isp_dnr00_cfg;
    dest1 = hal->isp_dnr01_cfg;
    dest4 = hal->isp_tnr_cfg;
    dest5 = hal->isp_tnr_log_cfg;
    HAL_ISP_RegIndexTableWM(hal, dest0, &pIspShdPerFrame->isp_3dnr0_cfg, s_stApply3dnr0RegTable, 50);
    ISP_REG_RANGE_W(hal, dest0, pIspShdPerFrame->isp_3dnr0_cfg, 98, 128);
    ISP_REG_RANGE_W(hal, dest0, pIspShdPerFrame->isp_3dnr0_cfg, 130, 136);
    ISP_REG_RANGE_W(hal, dest0, pIspShdPerFrame->isp_3dnr0_cfg, 138, 152);
    ISP_REG_RANGE_W(hal, dest1, pIspShdPerFrame->isp_3dnr1_cfg, 0, 22);
    ISP_REG_RANGE_W(hal, dest1, pIspShdPerFrame->isp_3dnr1_cfg, 26, 48);
    ISP_REG_RANGE_W(hal, dest1, pIspShdPerFrame->isp_3dnr1_cfg, 52, 74);
    ISP_REG_RANGE_W(hal, dest1, pIspShdPerFrame->isp_3dnr1_cfg, 78, 100);
    ISP_REG_RANGE_W(hal, dest1, pIspShdPerFrame->isp_3dnr1_cfg, 104, 126);
    ISP_REG_RANGE_W(hal, dest1, pIspShdPerFrame->isp_3dnr1_cfg, 130, 152);
    ISP_REG_RANGE_W(hal, dest1, pIspShdPerFrame->isp_3dnr1_cfg, 154, 168);
    ISP_REG_RANGE_W(hal, dest1, pIspShdPerFrame->isp_3dnr1_cfg, 170, 184);
    ISP_REG_RANGE_W(hal, dest1, pIspShdPerFrame->isp_3dnr1_cfg, 186, 200);
    ISP_REG_RANGE_W(hal, dest1, pIspShdPerFrame->isp_3dnr1_cfg, 202, 216);
    ISP_REG_RANGE_W(hal, dest1, pIspShdPerFrame->isp_3dnr1_cfg, 224, 238);
    ISP_REG_RANGE_W(hal, dest1, pIspShdPerFrame->isp_3dnr1_cfg, 240, 254);
    HAL_ISP_RegIndexTableWM(hal, dest2, &pIspShdPerFrame->isp_3dnr2_cfg, s_stApply3dnr2RegTable, 0);
    ISP_REG_RANGE_W(hal, dest2, pIspShdPerFrame->isp_3dnr2_cfg, 0, 22);
    ISP_REG_RANGE_W(hal, dest2, pIspShdPerFrame->isp_3dnr2_cfg, 26, 48);
    ISP_REG_RANGE_W(hal, dest2, pIspShdPerFrame->isp_3dnr2_cfg, 52, 74);
    ISP_REG_RANGE_W(hal, dest2, pIspShdPerFrame->isp_3dnr2_cfg, 78, 100);
    ISP_REG_RANGE_W(hal, dest2, pIspShdPerFrame->isp_3dnr2_cfg, 104, 126);
    ISP_REG_RANGE_W(hal, dest2, pIspShdPerFrame->isp_3dnr2_cfg, 130, 152);
    ISP_REG_RANGE_W(hal, dest2, pIspShdPerFrame->isp_3dnr2_cfg, 160, 186);
    ISP_REG_RANGE_W(hal, dest2, pIspShdPerFrame->isp_3dnr2_cfg, 192, 224);
    ISP_REG_RANGE_W(hal, dest2, pIspShdPerFrame->isp_3dnr2_cfg, 226, 246);
    HAL_ISP_RegWM(hal, hal->isp0_cfg, 0x46, pIspShd->isp0_cfg.reg_mask_isp_misc_frame_done, 1);
    HAL_ISP_RegIndexTableWM(hal, dest3, &pIspShd->isp_3dnr3_cfg, s_stApply3Dnr3RegTable, 4);
    ISP_REG_RANGE_W(hal, dest3, pIspShd->isp_3dnr3_cfg, 132, 202);
    HAL_ISP_RegIndexTableWM(hal, dest4, &pIspShd->isp_tnr_cfg, s_stApplyTnrRegTable, 3);
    ISP_REG_RANGE_W(hal, dest4, pIspShd->isp_tnr_cfg, 128, 142);
    HAL_ISP_RegIndexTableWM(hal, dest5, &pIspShd->isp_tnr_log_cfg, s_stApplyTnrLogRegTable, 2);
    ISP_REG_RANGE_W(hal, dest5, pIspShd->isp_tnr_log_cfg, 2, 30);
    ISP_REG_RANGE_W(hal, dest5, pIspShd->isp_tnr_log_cfg, 32, 60);
    ISP_REG_RANGE_W(hal, dest5, pIspShd->isp_tnr_log_cfg, 64, 94);
    ISP_REG_RANGE_W(hal, dest5, pIspShd->isp_tnr_log_cfg, 96, 126);
    ISP_REG_RANGE_W(hal, dest5, pIspShd->isp_tnr_log_cfg, 128, 156);
    ISP_REG_RANGE_W(hal, dest5, pIspShd->isp_tnr_log_cfg, 160, 188);
    ISP_REG_RANGE_W(hal, dest5, pIspShd->isp_tnr_log_cfg, 192, 222);
    ISP_REG_RANGE_W(hal, dest5, pIspShd->isp_tnr_log_cfg, 224, 254);
}

void HAL_ISP_Apply3dnrNe(HAL_ISP_HANDLE hnd, HalIspRegShadow_t *pIspShd, HalIspRegShadowPerFrame_t *pIspShdPerFrame)
{
}

void HAL_ISP_ApplyCcm(HAL_ISP_HANDLE hnd, HalIspRegShadow_t *pIspShd, HalIspRegShadowPerFrame_t *pIspShdPerFrame)
{
    static ISP_RegIndexTableWM_t s_stApplyCCMIsp8RegTable[24] = {
        {.offset = 0, .mask = 1},
        {.offset = 6, .mask = 1},
        {.offset = 6, .mask = 16},
        {.offset = 6, .mask = 256},
        {.offset = 8, .mask = 1},
        {.offset = 8, .mask = 16},
        {.offset = 8, .mask = 256},
        {.offset = 10, .mask = 1},
        {.offset = 10, .mask = 16},
        {.offset = 12, .mask = 1},
        {.offset = 12, .mask = 16},
        {.offset = 12, .mask = 256},
        {.offset = 16, .mask = 0x1fff},
        {.offset = 18, .mask = 0x1fff},
        {.offset = 20, .mask = 0x1fff},
        {.offset = 22, .mask = 0x1fff},
        {.offset = 24, .mask = 0x1fff},
        {.offset = 26, .mask = 0x1fff},
        {.offset = 28, .mask = 0x1fff},
        {.offset = 30, .mask = 0x1fff},
        {.offset = 32, .mask = 0x1fff},
        {.offset = 34, .mask = 0x1fff},
        {.offset = 36, .mask = 0x1fff},
        {.offset = 38, .mask = 0x1fff},
    };
    ISP_HalHandle_t *hal = hnd;

    HAL_ISP_RegIndexTableWM(hal, hal->isp_pxl0_cfg, &pIspShd->isp_pxl0_cfg, s_stApplyCCMIsp8RegTable, 24);
}

void HAL_ISP_ApplyHsv(HAL_ISP_HANDLE hnd, HalIspRegShadow_t *pIspShd, HalIspRegShadowPerFrame_t *pIspShdPerFrame)
{
    static ISP_RegIndexTableWM_t s_stApplyHSVRegTable[8] = {
        {.offset = 64, .mask = 1},
        {.offset = 64, .mask = 2},
        {.offset = 64, .mask = 4},
        {.offset = 64, .mask = 8},
        {.offset = 64, .mask = 16},
        {.offset = 64, .mask = 32},
        {.offset = 64, .mask = 64},
        {.offset = 64, .mask = 0x7000},
    };
    static ISP_RegIndexTableWM_t s_stApplyHSV1RegTable[8] = {
        {.offset = 152, .mask = 0xffff},
        {.offset = 154, .mask = 0xffff},
        {.offset = 156, .mask = 4095},
        {.offset = 158, .mask = 4095},
        {.offset = 160, .mask = 0xffff},
        {.offset = 162, .mask = 4095},
        {.offset = 164, .mask = 4095},
        {.offset = 166, .mask = 0xffff},
    };
    ISP_HalHandle_t *hal = hnd;
    volatile void *dest0;
    volatile void *dest1;

    dest0 = hal->isp_pxl0_cfg;
    dest1 = hal->isp_pxl1_cfg;
    HAL_ISP_RegIndexTableWM(hal, dest0, &pIspShd->isp_pxl0_cfg, s_stApplyHSVRegTable, 8);
    ISP_REG_RANGE_W(hal, dest0, pIspShd->isp_pxl0_cfg, 66, 100);
    ISP_REG_RANGE_W(hal, dest0, pIspShd->isp_pxl0_cfg, 102, 136);
    ISP_REG_RANGE_W(hal, dest0, pIspShd->isp_pxl0_cfg, 138, 140);
    ISP_REG_RANGE_W(hal, dest0, pIspShd->isp_pxl0_cfg, 144, 152);
    ISP_REG_RANGE_W(hal, dest0, pIspShd->isp_pxl0_cfg, 154, 224);
    ISP_REG_RANGE_W(hal, dest0, pIspShd->isp_pxl0_cfg, 226, 228);
    ISP_REG_RANGE_W(hal, dest0, pIspShd->isp_pxl0_cfg, 230, 238);
    HAL_ISP_RegIndexTableWM(hal, hal->isp_pxl1_cfg, &pIspShd->isp_pxl1_cfg, s_stApplyHSV1RegTable, 8);
    ISP_REG_RANGE_W(hal, dest1, pIspShd->isp_pxl1_cfg, 0, 70);
    ISP_REG_RANGE_W(hal, dest1, pIspShd->isp_pxl1_cfg, 72, 142);
    ISP_REG_RANGE_W(hal, dest1, pIspShd->isp_pxl1_cfg, 144, 150);
}

void HAL_ISP_ApplyYcct(HAL_ISP_HANDLE hnd, HalIspRegShadow_t *pIspShd, HalIspRegShadowPerFrame_t *pIspShdPerFrame)
{
    static ISP_RegIndexTableWM_t s_stApplyYCCTRegTable[16] = {
        {.offset = 96, .mask = 1},
        {.offset = 98, .mask = 1023},
        {.offset = 100, .mask = 1023},
        {.offset = 102, .mask = 1023},
        {.offset = 104, .mask = 4095},
        {.offset = 106, .mask = 4095},
        {.offset = 108, .mask = 4095},
        {.offset = 110, .mask = 1023},
        {.offset = 112, .mask = 1023},
        {.offset = 114, .mask = 1023},
        {.offset = 116, .mask = 1023},
        {.offset = 118, .mask = 1023},
        {.offset = 120, .mask = 1023},
        {.offset = 122, .mask = 1023},
        {.offset = 124, .mask = 1023},
        {.offset = 126, .mask = 1023},
    };
    ISP_HalHandle_t *hal = hnd;

    HAL_ISP_RegIndexTableWM(hal, hal->isp_pxl2_cfg, &pIspShd->isp_pxl2_cfg, s_stApplyYCCTRegTable, 16);
}

void HAL_ISP_ApplyRoi(HAL_ISP_HANDLE hnd, HalIspRegShadow_t *pIspShd, HalIspRegShadowPerFrame_t *pIspShdPerFrame)
{
}

void HAL_ISP_ApplyR2Y(HAL_ISP_HANDLE hnd, HalIspRegShadow_t *pIspShd, HalIspRegShadowPerFrame_t *pIspShdPerFrame)
{
    static ISP_RegIndexTableWM_t s_stApplyR2YRegTable[21] = {
        {.offset = 32, .mask = 1},
        {.offset = 34, .mask = 1},
        {.offset = 34, .mask = 16},
        {.offset = 34, .mask = 256},
        {.offset = 36, .mask = 1},
        {.offset = 36, .mask = 16},
        {.offset = 36, .mask = 256},
        {.offset = 38, .mask = 1},
        {.offset = 38, .mask = 16},
        {.offset = 40, .mask = 1},
        {.offset = 40, .mask = 16},
        {.offset = 40, .mask = 256},
        {.offset = 42, .mask = 0x1fff},
        {.offset = 44, .mask = 0x1fff},
        {.offset = 46, .mask = 0x1fff},
        {.offset = 48, .mask = 0x1fff},
        {.offset = 50, .mask = 0x1fff},
        {.offset = 52, .mask = 0x1fff},
        {.offset = 54, .mask = 0x1fff},
        {.offset = 56, .mask = 0x1fff},
        {.offset = 58, .mask = 0x1fff},
    };
    ISP_HalHandle_t *hal = hnd;

    HAL_ISP_RegIndexTableWM(hal, hal->isp_pxl2_cfg, &pIspShd->isp_pxl2_cfg, s_stApplyR2YRegTable, 21);
}

void HAL_ISP_ApplyXnr(HAL_ISP_HANDLE hnd, HalIspRegShadow_t *pIspShd, HalIspRegShadowPerFrame_t *pIspShdPerFrame)
{
    static ISP_RegIndexTableWM_t s_stApplyXNRRegTable[36] = {
        {.offset = 0, .mask = 1},
        {.offset = 8, .mask = 1023},
        {.offset = 10, .mask = 1023},
        {.offset = 12, .mask = 1023},
        {.offset = 14, .mask = 1023},
        {.offset = 16, .mask = 1023},
        {.offset = 18, .mask = 1023},
        {.offset = 20, .mask = 1023},
        {.offset = 22, .mask = 1023},
        {.offset = 24, .mask = 1023},
        {.offset = 26, .mask = 1023},
        {.offset = 32, .mask = 3},
        {.offset = 36, .mask = 1023},
        {.offset = 38, .mask = 15},
        {.offset = 44, .mask = 127},
        {.offset = 46, .mask = 127},
        {.offset = 48, .mask = 127},
        {.offset = 56, .mask = 511},
        {.offset = 58, .mask = 1},
        {.offset = 64, .mask = 255},
        {.offset = 66, .mask = 255},
        {.offset = 68, .mask = 255},
        {.offset = 70, .mask = 255},
        {.offset = 72, .mask = 255},
        {.offset = 74, .mask = 255},
        {.offset = 76, .mask = 255},
        {.offset = 78, .mask = 255},
        {.offset = 80, .mask = 255},
        {.offset = 82, .mask = 255},
        {.offset = 84, .mask = 255},
        {.offset = 86, .mask = 255},
        {.offset = 88, .mask = 255},
        {.offset = 90, .mask = 255},
        {.offset = 92, .mask = 255},
        {.offset = 94, .mask = 255},
        {.offset = 54, .mask = 255},
    };
    ISP_HalHandle_t *hal = hnd;

    HAL_ISP_RegIndexTableWM(hal, hal->isp_xnr_cfg, &pIspShd->isp_xnr_cfg, s_stApplyXNRRegTable, 36);
}

void HAL_ISP_ApplyYee(HAL_ISP_HANDLE hnd, HalIspRegShadow_t *pIspShd, HalIspRegShadowPerFrame_t *pIspShdPerFrame)
{
    static ISP_RegIndexTableWM_t s_stApplyYeeShpRegTable[16] = {
        {.offset = 40, .mask = 15},
        {.offset = 42, .mask = 240},
        {.offset = 42, .mask = 3840},
        {.offset = 42, .mask = 0xf000},
        {.offset = 44, .mask = 15},
        {.offset = 44, .mask = 240},
        {.offset = 70, .mask = 127},
        {.offset = 70, .mask = 0x7f00},
        {.offset = 72, .mask = 0x1fff},
        {.offset = 74, .mask = 1023},
        {.offset = 76, .mask = 1023},
        {.offset = 78, .mask = 255},
        {.offset = 0, .mask = 2},
        {.offset = 0, .mask = 4},
        {.offset = 0, .mask = 8},
        {.offset = 0, .mask = 16},
    };
    static ISP_RegIndexTableWM_t s_stApplyYee0RegTable[47] = {
        {.offset = 0, .mask = 1},
        {.offset = 0, .mask = 2},
        {.offset = 0, .mask = 8},
        {.offset = 0, .mask = 4},
        {.offset = 0, .mask = 768},
        {.offset = 2, .mask = 63},
        {.offset = 2, .mask = 0x3f00},
        {.offset = 4, .mask = 63},
        {.offset = 4, .mask = 0x3f00},
        {.offset = 6, .mask = 63},
        {.offset = 6, .mask = 0x3f00},
        {.offset = 8, .mask = 63},
        {.offset = 8, .mask = 0x3f00},
        {.offset = 10, .mask = 63},
        {.offset = 10, .mask = 0x3f00},
        {.offset = 12, .mask = 63},
        {.offset = 12, .mask = 0x3f00},
        {.offset = 150, .mask = 7},
        {.offset = 150, .mask = 112},
        {.offset = 150, .mask = 1792},
        {.offset = 150, .mask = 0x7000},
        {.offset = 152, .mask = 7},
        {.offset = 152, .mask = 112},
        {.offset = 152, .mask = 1792},
        {.offset = 152, .mask = 0x7000},
        {.offset = 154, .mask = 7},
        {.offset = 154, .mask = 112},
        {.offset = 154, .mask = 1792},
        {.offset = 154, .mask = 0x7000},
        {.offset = 156, .mask = 127},
        {.offset = 158, .mask = 127},
        {.offset = 160, .mask = 127},
        {.offset = 162, .mask = 127},
        {.offset = 156, .mask = 0x7f00},
        {.offset = 158, .mask = 0x7f00},
        {.offset = 160, .mask = 0x7f00},
        {.offset = 162, .mask = 0x7f00},
        {.offset = 164, .mask = 127},
        {.offset = 164, .mask = 0x7f00},
        {.offset = 166, .mask = 127},
        {.offset = 166, .mask = 0x7f00},
        {.offset = 168, .mask = 127},
        {.offset = 168, .mask = 0x7f00},
        {.offset = 170, .mask = 127},
        {.offset = 170, .mask = 0x7f00},
        {.offset = 180, .mask = 127},
        {.offset = 180, .mask = 0x7f00},
    };
    static ISP_RegIndexTableWM_t s_stApplyYee1RegTable[15] = {
        {.offset = 0, .mask = 255},
        {.offset = 2, .mask = 0x1f00},
        {.offset = 4, .mask = 3},
        {.offset = 6, .mask = 255},
        {.offset = 8, .mask = 0x1f00},
        {.offset = 10, .mask = 3},
        {.offset = 12, .mask = 511},
        {.offset = 14, .mask = 511},
        {.offset = 16, .mask = 511},
        {.offset = 18, .mask = 511},
        {.offset = 20, .mask = 511},
        {.offset = 22, .mask = 511},
        {.offset = 24, .mask = 511},
        {.offset = 26, .mask = 511},
        {.offset = 28, .mask = 15},
    };
    static ISP_RegIndexTableWM_t s_stApplyYee2RegTable[4] = {
        {.offset = 20, .mask = 1023},
        {.offset = 188, .mask = 3},
        {.offset = 188, .mask = 48},
        {.offset = 190, .mask = 127},
    };
    ISP_HalHandle_t *hal = hnd;
    volatile hal_reg_isp_ee *dest;
    volatile hal_reg_isp_yee0 *dest0;
    volatile hal_reg_isp_yee1 *dest1;
    volatile u8 *dest2;

    dest = hal->isp_ee_cfg;
    dest0 = hal->isp_yee0_cfg;
    dest1 = hal->isp_yee1_cfg;
    dest2 = (volatile u8 *)hal->isp_yee2_cfg;
    HAL_ISP_RegIndexTableWM(hal, dest, &pIspShd->isp_ee_cfg, s_stApplyYeeShpRegTable, 16);
    ISP_REG_RANGE_W(hal, dest, pIspShd->isp_ee_cfg, 32, 38);
    ISP_REG_RANGE_W(hal, dest, pIspShd->isp_ee_cfg, 46, 68);
    ISP_REG_RANGE_W(hal, dest, pIspShd->isp_ee_cfg, 80, 82);
    ISP_REG_RANGE_W(hal, dest, pIspShd->isp_ee_cfg, 84, 90);
    HAL_ISP_RegIndexTableWM(hal, hal->isp_yee0_cfg, &pIspShd->isp_yee00_cfg, s_stApplyYee0RegTable, 47);
    ISP_REG_RANGE_W(hal, dest0, pIspShd->isp_yee00_cfg, 32, 38);
    ISP_REG_RANGE_W(hal, dest0, pIspShd->isp_yee00_cfg, 40, 46);
    ISP_REG_RANGE_W(hal, dest0, pIspShd->isp_yee00_cfg, 80, 90);
    ISP_REG_RANGE_W(hal, dest0, pIspShd->isp_yee00_cfg, 48, 52);
    ISP_REG_RANGE_W(hal, dest0, pIspShd->isp_yee00_cfg, 56, 62);
    ISP_REG_RANGE_W(hal, dest0, pIspShd->isp_yee00_cfg, 64, 70);
    ISP_REG_RANGE_W(hal, dest0, pIspShd->isp_yee00_cfg, 96, 106);
    ISP_REG_RANGE_W(hal, dest0, pIspShd->isp_yee00_cfg, 72, 76);
    ISP_REG_RANGE_W(hal, dest0, pIspShd->isp_yee00_cfg, 112, 118);
    ISP_REG_RANGE_W(hal, dest0, pIspShd->isp_yee00_cfg, 120, 126);
    ISP_REG_RANGE_W(hal, dest0, pIspShd->isp_yee00_cfg, 128, 138);
    ISP_REG_RANGE_W(hal, dest0, pIspShd->isp_yee00_cfg, 144, 148);
    ISP_REG_RANGE_W(hal, dest0, pIspShd->isp_yee00_cfg, 192, 222);
    ISP_REG_RANGE_W(hal, dest0, pIspShd->isp_yee00_cfg, 224, 254);
    HAL_ISP_RegIndexTableWM(hal, hal->isp_yee1_cfg, &pIspShd->isp_yee01_cfg, s_stApplyYee1RegTable, 15);
    ISP_REG_RANGE_W(hal, dest1, pIspShd->isp_yee01_cfg, 30, 46);
    ISP_REG_RANGE_W(hal, dest1, pIspShd->isp_yee01_cfg, 48, 62);
    ISP_REG_RANGE_W(hal, dest1, pIspShd->isp_yee01_cfg, 96, 104);
    ISP_REG_RANGE_W(hal, dest1, pIspShd->isp_yee01_cfg, 132, 138);
    ISP_REG_RANGE_W(hal, dest1, pIspShd->isp_yee01_cfg, 128, 130);
    ISP_REG_RANGE_W(hal, dest1, pIspShd->isp_yee01_cfg, 144, 150);
    ISP_REG_RANGE_W(hal, dest1, pIspShd->isp_yee01_cfg, 192, 194);
    ISP_REG_RANGE_W(hal, dest1, pIspShd->isp_yee01_cfg, 196, 208);
    ISP_REG_RANGE_W(hal, dest1, pIspShd->isp_yee01_cfg, 210, 222);
    ISP_REG_RANGE_W(hal, dest1, pIspShd->isp_yee01_cfg, 228, 240);
    ISP_REG_RANGE_W(hal, dest1, pIspShd->isp_yee01_cfg, 242, 254);
    HAL_ISP_RegIndexTableWM(hal, hal->isp_yee2_cfg, &pIspShdPerFrame->isp_yee02_cfg, s_stApplyYee2RegTable, 4);
    ISP_REG_RANGE_W(hal, dest2, pIspShdPerFrame->isp_yee02_cfg, 0, 8);
    ISP_REG_RANGE_W(hal, dest2, pIspShdPerFrame->isp_yee02_cfg, 10, 18);
    ISP_REG_RANGE_W(hal, dest2, pIspShdPerFrame->isp_yee02_cfg, 32, 40);
    ISP_REG_RANGE_W(hal, dest2, pIspShdPerFrame->isp_yee02_cfg, 48, 56);
    ISP_REG_RANGE_W(hal, dest2, pIspShdPerFrame->isp_yee02_cfg, 112, 128);
    ISP_REG_RANGE_W(hal, dest2, pIspShdPerFrame->isp_yee02_cfg, 130, 146);
    ISP_REG_RANGE_W(hal, dest2, pIspShdPerFrame->isp_yee02_cfg, 148, 150);
    ISP_REG_RANGE_W(hal, dest2, pIspShdPerFrame->isp_yee02_cfg, 152, 154);
    ISP_REG_RANGE_W(hal, dest2, pIspShdPerFrame->isp_yee02_cfg, 156, 162);
    ISP_REG_RANGE_W(hal, dest2, pIspShdPerFrame->isp_yee02_cfg, 164, 170);
    ISP_REG_RANGE_W(hal, dest2, pIspShdPerFrame->isp_yee02_cfg, 172, 186);
    ISP_REG_RANGE_W(hal, dest2, pIspShdPerFrame->isp_yee02_cfg, 192, 206);
    ISP_REG_RANGE_W(hal, dest2, pIspShdPerFrame->isp_yee02_cfg, 208, 222);
    ISP_REG_RANGE_W(hal, dest2, pIspShdPerFrame->isp_yee02_cfg, 224, 232);
}

void HAL_ISP_ApplyYee1(HAL_ISP_HANDLE hnd, HalIspRegShadow_t *pIspShd, HalIspRegShadowPerFrame_t *pIspShdPerFrame)
{
    static ISP_RegIndexTableWM_t s_stApplyYeeShpRegTable[14] = {
        {.offset = 168, .mask = 15},
        {.offset = 170, .mask = 240},
        {.offset = 170, .mask = 3840},
        {.offset = 170, .mask = 0xf000},
        {.offset = 172, .mask = 15},
        {.offset = 172, .mask = 240},
        {.offset = 198, .mask = 127},
        {.offset = 198, .mask = 0x7f00},
        {.offset = 200, .mask = 0x1fff},
        {.offset = 202, .mask = 1023},
        {.offset = 204, .mask = 1023},
        {.offset = 16, .mask = 2},
        {.offset = 16, .mask = 4},
        {.offset = 16, .mask = 8},
    };
    static ISP_RegIndexTableWM_t s_stApplyYee0RegTable[13] = {
        {.offset = 0, .mask = 1},
        {.offset = 0, .mask = 2},
        {.offset = 0, .mask = 8},
        {.offset = 0, .mask = 16},
        {.offset = 0, .mask = 768},
        {.offset = 4, .mask = 0x3f00},
        {.offset = 8, .mask = 0x3f00},
        {.offset = 152, .mask = 1792},
        {.offset = 152, .mask = 0x7000},
        {.offset = 162, .mask = 127},
        {.offset = 162, .mask = 0x7f00},
        {.offset = 168, .mask = 0x7f00},
        {.offset = 170, .mask = 0x7f00},
    };
    static ISP_RegIndexTableWM_t s_stApplyYee1RegTable[8] = {
        {.offset = 0, .mask = 255},
        {.offset = 2, .mask = 0x1f00},
        {.offset = 4, .mask = 3},
        {.offset = 20, .mask = 511},
        {.offset = 22, .mask = 511},
        {.offset = 24, .mask = 511},
        {.offset = 26, .mask = 511},
        {.offset = 110, .mask = 0x1f00},
    };
    static ISP_RegIndexTableWM_t s_stApplyYee2RegTable[6] = {
        {.offset = 20, .mask = 1023},
        {.offset = 60, .mask = 4095},
        {.offset = 62, .mask = 4095},
        {.offset = 64, .mask = 2047},
        {.offset = 66, .mask = 2047},
        {.offset = 190, .mask = 127},
    };
    ISP_HalHandle_t *hal = hnd;
    volatile hal_reg_isp_ee *dest;
    volatile hal_reg_isp_yee10 *dest0;
    volatile hal_reg_isp_yee11 *dest1;
    volatile u8 *dest2;

    dest0 = hal->isp_yee10_cfg;
    dest1 = hal->isp_yee11_cfg;
    dest = hal->isp_ee_cfg;
    dest2 = (volatile u8 *)hal->isp_yee12_cfg;
    HAL_ISP_RegIndexTableWM(hal, dest, &pIspShd->isp_ee_cfg, s_stApplyYeeShpRegTable, 14);
    ISP_REG_RANGE_W(hal, dest, pIspShd->isp_ee_cfg, 160, 166);
    ISP_REG_RANGE_W(hal, dest, pIspShd->isp_ee_cfg, 174, 196);
    HAL_ISP_RegIndexTableWM(hal, hal->isp_yee10_cfg, &pIspShd->isp_yee10_cfg, s_stApplyYee0RegTable, 13);
    ISP_REG_RANGE_W(hal, dest0, pIspShd->isp_yee10_cfg, 48, 52);
    ISP_REG_RANGE_W(hal, dest0, pIspShd->isp_yee10_cfg, 72, 76);
    ISP_REG_RANGE_W(hal, dest0, pIspShd->isp_yee10_cfg, 224, 254);
    HAL_ISP_RegIndexTableWM(hal, hal->isp_yee11_cfg, &pIspShd->isp_yee11_cfg, s_stApplyYee1RegTable, 8);
    ISP_REG_RANGE_W(hal, dest1, pIspShd->isp_yee11_cfg, 48, 62);
    ISP_REG_RANGE_W(hal, dest1, pIspShd->isp_yee11_cfg, 96, 104);
    ISP_REG_RANGE_W(hal, dest1, pIspShd->isp_yee11_cfg, 112, 116);
    HAL_ISP_RegIndexTableWM(hal, hal->isp_yee12_cfg, &pIspShdPerFrame->isp_yee12_cfg, s_stApplyYee2RegTable, 6);
    ISP_REG_RANGE_W(hal, dest2, pIspShdPerFrame->isp_yee12_cfg, 0, 8);
    ISP_REG_RANGE_W(hal, dest2, pIspShdPerFrame->isp_yee12_cfg, 10, 18);
    ISP_REG_RANGE_W(hal, dest2, pIspShdPerFrame->isp_yee12_cfg, 32, 40);
    ISP_REG_RANGE_W(hal, dest2, pIspShdPerFrame->isp_yee12_cfg, 48, 56);
    ISP_REG_RANGE_W(hal, dest2, pIspShdPerFrame->isp_yee12_cfg, 70, 72);
    ISP_REG_RANGE_W(hal, dest2, pIspShdPerFrame->isp_yee12_cfg, 74, 78);
    ISP_REG_RANGE_W(hal, dest2, pIspShdPerFrame->isp_yee12_cfg, 80, 82);
    ISP_REG_RANGE_W(hal, dest2, pIspShdPerFrame->isp_yee12_cfg, 84, 96);
    ISP_REG_RANGE_W(hal, dest2, pIspShdPerFrame->isp_yee12_cfg, 98, 110);
    ISP_REG_RANGE_W(hal, dest2, pIspShdPerFrame->isp_yee12_cfg, 112, 128);
    ISP_REG_RANGE_W(hal, dest2, pIspShdPerFrame->isp_yee12_cfg, 130, 146);
    ISP_REG_RANGE_W(hal, dest2, pIspShdPerFrame->isp_yee12_cfg, 148, 150);
    ISP_REG_RANGE_W(hal, dest2, pIspShdPerFrame->isp_yee12_cfg, 152, 154);
    ISP_REG_RANGE_W(hal, dest2, pIspShdPerFrame->isp_yee12_cfg, 156, 162);
    ISP_REG_RANGE_W(hal, dest2, pIspShdPerFrame->isp_yee12_cfg, 164, 170);
    ISP_REG_RANGE_W(hal, dest2, pIspShdPerFrame->isp_yee12_cfg, 172, 186);
    ISP_REG_RANGE_W(hal, dest2, pIspShdPerFrame->isp_yee12_cfg, 192, 206);
}

void HAL_ISP_ApplySiir(HAL_ISP_HANDLE hnd, HalIspRegShadow_t *pIspShd, HalIspRegShadowPerFrame_t *pIspShdPerFrame)
{
    static ISP_RegIndexTableWM_t s_stApplySiirRegTable[51] = {
        {.offset = 0, .mask = 1},
        {.offset = 2, .mask = 1},
        {.offset = 2, .mask = 48},
        {.offset = 4, .mask = 255},
        {.offset = 6, .mask = 255},
        {.offset = 6, .mask = 0x3f00},
        {.offset = 8, .mask = 255},
        {.offset = 10, .mask = 255},
        {.offset = 10, .mask = 0x3f00},
        {.offset = 12, .mask = 2047},
        {.offset = 14, .mask = 255},
        {.offset = 16, .mask = 63},
        {.offset = 18, .mask = 63},
        {.offset = 20, .mask = 63},
        {.offset = 22, .mask = 63},
        {.offset = 24, .mask = 63},
        {.offset = 26, .mask = 63},
        {.offset = 28, .mask = 63},
        {.offset = 30, .mask = 63},
        {.offset = 32, .mask = 255},
        {.offset = 34, .mask = 255},
        {.offset = 36, .mask = 255},
        {.offset = 38, .mask = 255},
        {.offset = 40, .mask = 255},
        {.offset = 42, .mask = 255},
        {.offset = 44, .mask = 255},
        {.offset = 46, .mask = 255},
        {.offset = 48, .mask = 255},
        {.offset = 50, .mask = 255},
        {.offset = 52, .mask = 255},
        {.offset = 54, .mask = 255},
        {.offset = 56, .mask = 255},
        {.offset = 58, .mask = 255},
        {.offset = 60, .mask = 255},
        {.offset = 62, .mask = 255},
        {.offset = 64, .mask = 255},
        {.offset = 66, .mask = 255},
        {.offset = 68, .mask = 255},
        {.offset = 70, .mask = 255},
        {.offset = 72, .mask = 255},
        {.offset = 74, .mask = 255},
        {.offset = 76, .mask = 255},
        {.offset = 78, .mask = 255},
        {.offset = 80, .mask = 255},
        {.offset = 82, .mask = 255},
        {.offset = 84, .mask = 255},
        {.offset = 86, .mask = 255},
        {.offset = 88, .mask = 255},
        {.offset = 90, .mask = 255},
        {.offset = 92, .mask = 255},
        {.offset = 94, .mask = 255},
    };
    ISP_HalHandle_t *hal = hnd;
    volatile hal_reg_isp_shp0 *dest;

    dest = hal->isp_shp0_cfg;
    HAL_ISP_RegIndexTableWM(hal, dest, &pIspShd->isp_shp_cfg, s_stApplySiirRegTable, 51);
    ISP_REG_RANGE_W(hal, dest, pIspShd->isp_shp_cfg, 96, 110);
    ISP_REG_RANGE_W(hal, dest, pIspShd->isp_shp_cfg, 112, 126);
}

void HAL_ISP_ApplyPfc(HAL_ISP_HANDLE hnd, HalIspRegShadow_t *pIspShd, HalIspRegShadowPerFrame_t *pIspShdPerFrame)
{
    static ISP_RegIndexTableWM_t s_stApplyPfcRegTable[19] = {
        {.offset = 0, .mask = 256},
        {.offset = 10, .mask = 1},
        {.offset = 10, .mask = 2},
        {.offset = 10, .mask = 4},
        {.offset = 10, .mask = 0x1f00},
        {.offset = 128, .mask = 1},
        {.offset = 128, .mask = 2},
        {.offset = 128, .mask = 48},
        {.offset = 128, .mask = 768},
        {.offset = 130, .mask = 3},
        {.offset = 132, .mask = 255},
        {.offset = 134, .mask = 63},
        {.offset = 136, .mask = 255},
        {.offset = 138, .mask = 63},
        {.offset = 140, .mask = 1},
        {.offset = 142, .mask = 15},
        {.offset = 144, .mask = 15},
        {.offset = 146, .mask = 15},
        {.offset = 232, .mask = 7},
    };
    ISP_HalHandle_t *hal = hnd;

    HAL_ISP_RegIndexTableWM(hal, hal->isp_wdr0_cfg, &pIspShdPerFrame->isp_wdr0_cfg, s_stApplyPfcRegTable, 19);
}

void HAL_ISP_ApplyLce(HAL_ISP_HANDLE hnd, HalIspRegShadow_t *pIspShd, HalIspRegShadowPerFrame_t *pIspShdPerFrame)
{
}

void HAL_ISP_ApplyDlc(HAL_ISP_HANDLE hnd, HalIspRegShadow_t *pIspShd, HalIspRegShadowPerFrame_t *pIspShdPerFrame)
{
}

void HAL_ISP_ApplyUvc(HAL_ISP_HANDLE hnd, HalIspRegShadow_t *pIspShd, HalIspRegShadowPerFrame_t *pIspShdPerFrame)
{
}

void HAL_ISP_ApplyIxc(HAL_ISP_HANDLE hnd, HalIspRegShadow_t *pIspShd, HalIspRegShadowPerFrame_t *pIspShdPerFrame)
{
}

void HAL_ISP_ApplyFcc(HAL_ISP_HANDLE hnd, HalIspRegShadow_t *pIspShd, HalIspRegShadowPerFrame_t *pIspShdPerFrame)
{
}

void HAL_ISP_ApplyAck(HAL_ISP_HANDLE hnd, HalIspRegShadow_t *pIspShd, HalIspRegShadowPerFrame_t *pIspShdPerFrame)
{
}

void HAL_ISP_ApplyAdjUV(HAL_ISP_HANDLE hnd, HalIspRegShadow_t *pIspShd, HalIspRegShadowPerFrame_t *pIspShdPerFrame)
{
    static ISP_RegIndexTableWM_t s_stApplyADJUVRegTable[43] = {
        {.offset = 64, .mask = 1},
        {.offset = 64, .mask = 12},
        {.offset = 64, .mask = 16},
        {.offset = 66, .mask = 15},
        {.offset = 66, .mask = 240},
        {.offset = 66, .mask = 3840},
        {.offset = 66, .mask = 0xf000},
        {.offset = 68, .mask = 15},
        {.offset = 68, .mask = 240},
        {.offset = 68, .mask = 3840},
        {.offset = 68, .mask = 0xf000},
        {.offset = 70, .mask = 15},
        {.offset = 70, .mask = 240},
        {.offset = 76, .mask = 255},
        {.offset = 76, .mask = 0xff00},
        {.offset = 78, .mask = 255},
        {.offset = 78, .mask = 0xff00},
        {.offset = 80, .mask = 255},
        {.offset = 80, .mask = 0xff00},
        {.offset = 82, .mask = 255},
        {.offset = 82, .mask = 0xff00},
        {.offset = 84, .mask = 255},
        {.offset = 84, .mask = 0xff00},
        {.offset = 86, .mask = 255},
        {.offset = 86, .mask = 0xff00},
        {.offset = 88, .mask = 255},
        {.offset = 88, .mask = 0xff00},
        {.offset = 90, .mask = 255},
        {.offset = 90, .mask = 0xff00},
        {.offset = 92, .mask = 255},
        {.offset = 92, .mask = 0xff00},
        {.offset = 94, .mask = 255},
        {.offset = 94, .mask = 0xff00},
        {.offset = 96, .mask = 255},
        {.offset = 96, .mask = 0xff00},
        {.offset = 98, .mask = 255},
        {.offset = 98, .mask = 0xff00},
        {.offset = 112, .mask = 255},
        {.offset = 112, .mask = 0xff00},
        {.offset = 114, .mask = 255},
        {.offset = 114, .mask = 0xff00},
        {.offset = 116, .mask = 255},
        {.offset = 116, .mask = 0xff00},
    };
    ISP_HalHandle_t *hal = hnd;

    HAL_ISP_RegIndexTableWM(hal, hal->isp_yuv0_cfg, &pIspShd->isp_yuv_cfg, s_stApplyADJUVRegTable, 43);
}

void HAL_ISP_ApplyMxnr(HAL_ISP_HANDLE hnd, HalIspRegShadow_t *pIspShd, HalIspRegShadowPerFrame_t *pIspShdPerFrame)
{
}

void HAL_ISP_ApplyYuvGamma(HAL_ISP_HANDLE hnd, HalIspRegShadow_t *pIspShd, HalIspRegShadowPerFrame_t *pIspShdPerFrame)
{
    static ISP_RegIndexTableWM_t s_stApplyYUVGamaRegTable[6] = {
        {.offset = 128, .mask = 1},
        {.offset = 130, .mask = 64},
        {.offset = 150, .mask = 1},
        {.offset = 152, .mask = 1023},
        {.offset = 154, .mask = 1023},
        {.offset = 156, .mask = 1023},
    };
    ISP_HalHandle_t *hal = hnd;

    HAL_ISP_RegIndexTableWM(hal, hal->isp_yuv0_cfg, &pIspShd->isp_yuv_cfg, s_stApplyYUVGamaRegTable, 6);
}

void HAL_ISP_ApplyYcuvm10(HAL_ISP_HANDLE hnd, HalIspRegShadow_t *pIspShd, HalIspRegShadowPerFrame_t *pIspShdPerFrame)
{
    static ISP_RegIndexTableWM_t s_stApplyYCUVM10RegTable[8] = {
        {.offset = 192, .mask = 1},
        {.offset = 192, .mask = 2},
        {.offset = 194, .mask = 255},
        {.offset = 196, .mask = 127},
        {.offset = 198, .mask = 255},
        {.offset = 200, .mask = 255},
        {.offset = 202, .mask = 255},
        {.offset = 204, .mask = 255},
    };
    ISP_HalHandle_t *hal = hnd;

    HAL_ISP_RegIndexTableWM(hal, hal->isp_yuv0_cfg, &pIspShd->isp_yuv_cfg, s_stApplyYCUVM10RegTable, 8);
}

void HAL_ISP_ApplyColorTrans(HAL_ISP_HANDLE hnd, HalIspRegShadow_t *pIspShd, HalIspRegShadowPerFrame_t *pIspShdPerFrame)
{
    static ISP_RegIndexTableWM_t s_stApplyColorTransRegTable[19] = {
        {.offset = 208, .mask = 1},
        {.offset = 208, .mask = 2},
        {.offset = 208, .mask = 12},
        {.offset = 210, .mask = 1023},
        {.offset = 212, .mask = 1023},
        {.offset = 214, .mask = 1023},
        {.offset = 216, .mask = 1023},
        {.offset = 218, .mask = 1023},
        {.offset = 220, .mask = 1023},
        {.offset = 222, .mask = 1023},
        {.offset = 224, .mask = 1023},
        {.offset = 226, .mask = 1023},
        {.offset = 228, .mask = 2047},
        {.offset = 230, .mask = 2047},
        {.offset = 232, .mask = 2047},
        {.offset = 236, .mask = 1023},
        {.offset = 238, .mask = 1023},
        {.offset = 240, .mask = 1023},
        {.offset = 242, .mask = 1023},
    };
    ISP_HalHandle_t *hal = hnd;

    HAL_ISP_RegIndexTableWM(hal, hal->isp_yuv0_cfg, &pIspShd->isp_yuv_cfg, s_stApplyColorTransRegTable, 19);
}

void HAL_ISP_ApplyLog(HAL_ISP_HANDLE hnd, HalIspRegShadow_t *pIspShd, HalIspRegShadowPerFrame_t *pIspShdPerFrame)
{
    static ISP_RegIndexTableWM_t s_stApplyLogRegTable[8] = {
        {.offset = 0, .mask = 1},
        {.offset = 254, .mask = 1},
        {.offset = 224, .mask = 255},
        {.offset = 224, .mask = 0xff00},
        {.offset = 226, .mask = 255},
        {.offset = 228, .mask = 255},
        {.offset = 228, .mask = 0xff00},
        {.offset = 230, .mask = 255},
    };
    ISP_HalHandle_t *hal = hnd;
    volatile hal_reg_isp_log *dest;

    dest = hal->isp_log_cfg;
    HAL_ISP_RegIndexTableWM(hal, dest, &pIspShdPerFrame->isp_log_cfg, s_stApplyLogRegTable, 8);
    ISP_REG_RANGE_W(hal, dest, pIspShdPerFrame->isp_log_cfg, 2, 72);
    ISP_REG_RANGE_W(hal, dest, pIspShdPerFrame->isp_log_cfg, 74, 218);
}

void HAL_ISP_ApplyGamma16to12(HAL_ISP_HANDLE hnd, HalIspRegShadow_t *pIspShd, HalIspRegShadowPerFrame_t *pIspShdPerFrame)
{
}

void HAL_ISP_ApplyGamma12to16(HAL_ISP_HANDLE hnd, HalIspRegShadow_t *pIspShd, HalIspRegShadowPerFrame_t *pIspShdPerFrame)
{
}

void HAL_ISP_ApplyBnr(HAL_ISP_HANDLE hnd, HalIspRegShadow_t *pIspShd, HalIspRegShadowPerFrame_t *pIspShdPerFrame)
{
}

void HAL_ISP_ApplyGnr(HAL_ISP_HANDLE hnd, HalIspRegShadow_t *pIspShd, HalIspRegShadowPerFrame_t *pIspShdPerFrame)
{
    static ISP_RegIndexTableWM_t s_stApplyMLNR0RegTable[42] = {
        {.offset = 0, .mask = 1},
        {.offset = 0, .mask = 2},
        {.offset = 0, .mask = 4},
        {.offset = 0, .mask = 8},
        {.offset = 0, .mask = 16},
        {.offset = 0, .mask = 32},
        {.offset = 0, .mask = 128},
        {.offset = 0, .mask = 256},
        {.offset = 0, .mask = 512},
        {.offset = 0, .mask = 1024},
        {.offset = 0, .mask = 0x1000},
        {.offset = 0, .mask = 2048},
        {.offset = 0, .mask = 0x2000},
        {.offset = 0, .mask = 0x4000},
        {.offset = 2, .mask = 15},
        {.offset = 2, .mask = 240},
        {.offset = 2, .mask = 1792},
        {.offset = 2, .mask = 2048},
        {.offset = 2, .mask = 0x1000},
        {.offset = 28, .mask = 2047},
        {.offset = 30, .mask = 2047},
        {.offset = 32, .mask = 0x1fff},
        {.offset = 34, .mask = 0x1fff},
        {.offset = 36, .mask = 511},
        {.offset = 38, .mask = 511},
        {.offset = 40, .mask = 0xff00},
        {.offset = 96, .mask = 255},
        {.offset = 96, .mask = 0xff00},
        {.offset = 98, .mask = 255},
        {.offset = 98, .mask = 0xff00},
        {.offset = 100, .mask = 255},
        {.offset = 100, .mask = 0xff00},
        {.offset = 102, .mask = 255},
        {.offset = 102, .mask = 0xff00},
        {.offset = 152, .mask = 127},
        {.offset = 152, .mask = 0x7f00},
        {.offset = 154, .mask = 0x1fff},
        {.offset = 156, .mask = 1023},
        {.offset = 158, .mask = 1023},
        {.offset = 168, .mask = 15},
        {.offset = 168, .mask = 240},
        {.offset = 170, .mask = 31},
    };
    static ISP_RegIndexTableWM_t s_stApplyMLNR1RegTable[36] = {
        {.offset = 0, .mask = 4095},
        {.offset = 2, .mask = 4095},
        {.offset = 4, .mask = 255},
        {.offset = 4, .mask = 0x7f00},
        {.offset = 6, .mask = 63},
        {.offset = 6, .mask = 1792},
        {.offset = 24, .mask = 255},
        {.offset = 24, .mask = 1792},
        {.offset = 26, .mask = 31},
        {.offset = 26, .mask = 0x1f00},
        {.offset = 28, .mask = 15},
        {.offset = 30, .mask = 4095},
        {.offset = 136, .mask = 15},
        {.offset = 136, .mask = 0xff00},
        {.offset = 184, .mask = 255},
        {.offset = 184, .mask = 1792},
        {.offset = 186, .mask = 255},
        {.offset = 186, .mask = 0xff00},
        {.offset = 188, .mask = 255},
        {.offset = 188, .mask = 1792},
        {.offset = 190, .mask = 255},
        {.offset = 190, .mask = 0xff00},
        {.offset = 192, .mask = 15},
        {.offset = 192, .mask = 0xff00},
        {.offset = 210, .mask = 255},
        {.offset = 210, .mask = 1792},
        {.offset = 212, .mask = 255},
        {.offset = 212, .mask = 0xff00},
        {.offset = 214, .mask = 255},
        {.offset = 214, .mask = 1792},
        {.offset = 216, .mask = 255},
        {.offset = 216, .mask = 0xff00},
        {.offset = 218, .mask = 255},
        {.offset = 218, .mask = 1792},
        {.offset = 220, .mask = 255},
        {.offset = 220, .mask = 0xff00},
    };
    ISP_HalHandle_t *hal = hnd;
    volatile hal_reg_isp_mlnr0 *dest;
    volatile hal_reg_isp_mlnr1 *dest1;

    dest = hal->isp_mlnr0_cfg;
    dest1 = hal->isp_mlnr1_cfg;
    HAL_ISP_RegIndexTableWM(hal, dest, &pIspShdPerFrame->isp_mlnr0_cfg, s_stApplyMLNR0RegTable, 42);
    ISP_REG_RANGE_W(hal, dest, pIspShdPerFrame->isp_mlnr0_cfg, 4, 18);
    ISP_REG_RANGE_W(hal, dest, pIspShdPerFrame->isp_mlnr0_cfg, 64, 78);
    ISP_REG_RANGE_W(hal, dest, pIspShdPerFrame->isp_mlnr0_cfg, 80, 94);
    ISP_REG_RANGE_W(hal, dest, pIspShdPerFrame->isp_mlnr0_cfg, 128, 150);
    ISP_REG_RANGE_W(hal, dest, pIspShdPerFrame->isp_mlnr0_cfg, 172, 174);
    ISP_REG_RANGE_W(hal, dest, pIspShdPerFrame->isp_mlnr0_cfg, 216, 220);
    ISP_REG_RANGE_W(hal, dest, pIspShdPerFrame->isp_mlnr0_cfg, 224, 238);
    ISP_REG_RANGE_W(hal, dest, pIspShdPerFrame->isp_mlnr0_cfg, 240, 242);
    HAL_ISP_RegIndexTableWM(hal, hal->isp_mlnr1_cfg, &pIspShd->isp_mlnr1_cfg, s_stApplyMLNR1RegTable, 36);
    ISP_REG_RANGE_W(hal, dest1, pIspShd->isp_mlnr1_cfg, 8, 22);
    ISP_REG_RANGE_W(hal, dest1, pIspShd->isp_mlnr1_cfg, 32, 46);
    ISP_REG_RANGE_W(hal, dest1, pIspShd->isp_mlnr1_cfg, 48, 54);
    ISP_REG_RANGE_W(hal, dest1, pIspShd->isp_mlnr1_cfg, 56, 70);
    ISP_REG_RANGE_W(hal, dest1, pIspShd->isp_mlnr1_cfg, 128, 134);
    ISP_REG_RANGE_W(hal, dest1, pIspShd->isp_mlnr1_cfg, 138, 152);
    ISP_REG_RANGE_W(hal, dest1, pIspShd->isp_mlnr1_cfg, 160, 174);
    ISP_REG_RANGE_W(hal, dest1, pIspShd->isp_mlnr1_cfg, 176, 182);
    ISP_REG_RANGE_W(hal, dest1, pIspShd->isp_mlnr1_cfg, 194, 208);
    ISP_REG_RANGE_W(hal, dest1, pIspShd->isp_mlnr1_cfg, 240, 246);
    ISP_REG_RANGE_W(hal, dest1, pIspShd->isp_mlnr1_cfg, 224, 238);
}

void HAL_ISP_ApplyUvm(HAL_ISP_HANDLE hnd, HalIspRegShadow_t *pIspShd, HalIspRegShadowPerFrame_t *pIspShdPerFrame)
{
}

void HAL_ISP_ApplyDs(HAL_ISP_HANDLE hnd, HalIspRegShadow_t *pIspShd, HalIspRegShadowPerFrame_t *pIspShdPerFrame)
{
    static ISP_RegIndexTableWM_t s_stApplyDSRegTable[10] = {
        {.offset = 16, .mask = 16},
        {.offset = 206, .mask = 0x1fff},
        {.offset = 208, .mask = 0x1fff},
        {.offset = 210, .mask = 2047},
        {.offset = 212, .mask = 2047},
        {.offset = 214, .mask = 0xffff},
        {.offset = 216, .mask = 1023},
        {.offset = 218, .mask = 1023},
        {.offset = 220, .mask = 1023},
        {.offset = 222, .mask = 31},
    };
    ISP_HalHandle_t *hal = hnd;

    HAL_ISP_RegIndexTableWM(hal, hal->isp_ee_cfg, &pIspShd->isp_ee_cfg, s_stApplyDSRegTable, 10);
}

void HAL_ISP_ApplyDefog(HAL_ISP_HANDLE hnd, HalIspRegShadow_t *pIspShd, HalIspRegShadowPerFrame_t *pIspShdPerFrame)
{
    static ISP_RegIndexTableWM_t s_stApplyDEFOGRegTable[5] = {
        {.offset = 176, .mask = 1},
        {.offset = 178, .mask = 4095},
        {.offset = 180, .mask = 4095},
        {.offset = 182, .mask = 4095},
        {.offset = 184, .mask = 0xffff},
    };
    ISP_HalHandle_t *hal = hnd;

    HAL_ISP_RegIndexTableWM(hal, hal->isp_wdr0_cfg, &pIspShdPerFrame->isp_wdr0_cfg, s_stApplyDEFOGRegTable, 5);
}

void HAL_ISP_ApplyYclpf(HAL_ISP_HANDLE hnd, HalIspRegShadow_t *pIspShd, HalIspRegShadowPerFrame_t *pIspShdPerFrame)
{
}

void HAL_ISP_IqInitCfg(HAL_ISP_HANDLE hnd)
{
    ISP_HalHandle_t *handle = hnd;
    ISP_RegValueTableWM_t stIqInitCfgIsp8RegTable[24];

    HAL_ISP_RegWM(handle, handle->isp_dnr03_cfg, 0x6a, 200, 0xfff);
    HAL_ISP_RegWM(handle, handle->isp_dnr03_cfg, 0x66, 2000, 0xfff);
    HAL_ISP_RegWM(handle, handle->isp_dnr03_cfg, 0x64, 2000, 0xfff);
    HAL_ISP_RegWM(handle, handle->isp_dnr03_cfg, 0x68, 1, 0xff);
    HAL_ISP_RegWM(handle, handle->isp_dnr03_cfg, 0x62, 1, 0x60);
    HAL_ISP_RegWM(handle, handle->isp_dnr03_cfg, 0x62, 1, 0x80);
    HAL_ISP_RegWM(handle, handle->isp_dnr03_cfg, 0x62, 0, 8);
    HAL_ISP_RegWM(handle, handle->isp_dnr03_cfg, 0x62, 1, 0x200);
    memcpy(stIqInitCfgIsp8RegTable, (const ISP_RegValueTableWM_t [24]){
        {.offset = 32, .mask = 1, .val = 1},
        {.offset = 34, .mask = 1, .val = 0},
        {.offset = 34, .mask = 16, .val = 0},
        {.offset = 34, .mask = 256, .val = 0},
        {.offset = 36, .mask = 1, .val = 0},
        {.offset = 36, .mask = 16, .val = 0},
        {.offset = 36, .mask = 256, .val = 0},
        {.offset = 38, .mask = 1, .val = 1},
        {.offset = 38, .mask = 16, .val = 1},
        {.offset = 40, .mask = 1, .val = 0},
        {.offset = 40, .mask = 16, .val = 0},
        {.offset = 40, .mask = 256, .val = 0},
        {.offset = 42, .mask = 0x1fff, .val = 512},
        {.offset = 44, .mask = 0x1fff, .val = 0x1e53},
        {.offset = 46, .mask = 0x1fff, .val = 0x1fad},
        {.offset = 48, .mask = 0x1fff, .val = 306},
        {.offset = 50, .mask = 0x1fff, .val = 601},
        {.offset = 52, .mask = 0x1fff, .val = 117},
        {.offset = 54, .mask = 0x1fff, .val = 0x1f53},
        {.offset = 56, .mask = 0x1fff, .val = 0x1ead},
        {.offset = 58, .mask = 0x1fff, .val = 512},
        {.offset = 64, .mask = 7, .val = 1},
        {.offset = 66, .mask = 1, .val = 1},
        {.offset = 68, .mask = 1, .val = 1},
    }, sizeof(stIqInitCfgIsp8RegTable));
    HAL_ISP_RegValueTableWM(handle, handle->isp_pxl2_cfg, stIqInitCfgIsp8RegTable, 24);
    HAL_ISP_RegWM(handle, handle->isp_ee_cfg, 0x8a, 1, 1);
    HAL_ISP_RegWM(handle, handle->isp_ci_cfg, 0, 1, 1);
    HAL_ISP_RegWM(handle, handle->isp_yuv0_cfg, 0xd0, 1, 2);
    HAL_ISP_RegWM(handle, handle->isp_dma420_cfg.wdma420, 0xa2, 128, 0xff);
    HAL_ISP_RegWM(handle, handle->isp_dma420_cfg.wdma420, 0xa2, 16, 0xff00);
    HAL_ISP_RegWM(handle, handle->isp_dma420_cfg.wdma420, 0xa4, 128, 0xff);
    HAL_ISP_RegWM(handle, handle->isp_dma420_cfg.wdma420, 0xa4, 128, 0xff00);
    HAL_ISP_RegWM(handle, handle->isp_sta_cfg, 0, 1, 0x10);
    HAL_ISP_RegWM(handle, handle->isp_sta_cfg, 0, 1, 0x100);
    HAL_ISP_RegWM(handle, handle->isp_sta_cfg, 0, 1, 0x200);
    HAL_ISP_RegWM(handle, handle->isp_sta_cfg, 0, 1, 0x1000);
    HAL_ISP_RegWM(handle, handle->isp_sta_cfg, 0x30, 0, 1);
}

void HAL_ISP_IqBypass(HAL_ISP_HANDLE hnd)
{
    ISP_HalHandle_t *handle = hnd;

    HAL_ISP_RegWM(handle, handle->isp_wdr0_cfg, 0, 0, 1);
    HAL_ISP_RegWM(handle, handle->isp_wdr0_cfg, 4, 0x400, 0xfff);
    HAL_ISP_RegWM(handle, handle->isp_wdr0_cfg, 4, 0, 0xc000);
    HAL_ISP_RegWM(handle, handle->isp_wdr0_cfg, 6, 0x400, 0xfff);
    HAL_ISP_RegWM(handle, handle->isp_wdr0_cfg, 6, 0, 0xc000);
    HAL_ISP_RegWM(handle, handle->isp_dobc0_cfg, 0, 0, 1);
    HAL_ISP_RegWM(handle, handle->isp_dobc0_cfg, 0, 0, 0x10);
    HAL_ISP_RegWM(handle, handle->isp_dobc1_cfg, 0, 0, 1);
    HAL_ISP_RegWM(handle, handle->isp_gain1_cfg, 0, 0, 1);
    HAL_ISP_RegWM(handle, handle->isp_lsc_cfg, 0, 0, 1);
    HAL_ISP_RegWM(handle, handle->isp_alsc_cfg, 0x80, 0, 1);
    HAL_ISP_RegWM(handle, handle->isp_dpc_cfg, 0, 0, 0x20);
    HAL_ISP_RegWM(handle, handle->isp_dpc_cfg, 0, 0, 0x40);
    HAL_ISP_RegWM(handle, handle->isp_ct_spk_cfg, 0, 0, 1);
    HAL_ISP_RegWM(handle, handle->isp_log_cfg, 0, 0, 1);
    HAL_ISP_RegWM(handle, handle->isp_ct_spk_cfg, 0x40, 0, 1);
    HAL_ISP_RegWM(handle, handle->isp_decomp_cfg, 0, 0, 1);
    HAL_ISP_RegWM(handle, handle->isp_decomp1_cfg, 0, 0, 1);
    HAL_ISP_RegWM(handle, handle->isp_fpn_cfg, 0, 0, 1);
    HAL_ISP_RegWM(handle, handle->isp_tnr_cfg, 0x62, 0, 0x7f00);
    HAL_ISP_RegWM(handle, handle->isp_tnr_cfg, 0x62, 0, 0x7f);
    HAL_ISP_RegWM(handle, handle->isp_ci_cfg, 0, 0, 0x10);
    HAL_ISP_RegWM(handle, handle->isp_pxl0_cfg, 0, 0, 1);
    HAL_ISP_RegWM(handle, handle->isp_pxl0_cfg, 0x40, 0, 1);
    HAL_ISP_RegWM(handle, handle->isp_pxl2_cfg, 0, 0, 1);
    HAL_ISP_RegWM(handle, handle->isp_pxl2_cfg, 0x60, 0, 1);
    HAL_ISP_RegWM(handle, handle->isp_xnr_cfg, 0, 0, 1);
    HAL_ISP_RegWM(handle, handle->isp_shp0_cfg, 0, 0, 1);
    HAL_ISP_RegWM(handle, handle->isp_mlnr0_cfg, 0, 0, 1);
    HAL_ISP_RegWM(handle, handle->isp_yuv0_cfg, 0x40, 0, 1);
    HAL_ISP_RegWM(handle, handle->isp_yuv0_cfg, 0x40, 0, 0xc);
    HAL_ISP_RegWM(handle, handle->isp_yuv0_cfg, 0x80, 0, 1);
    HAL_ISP_RegWM(handle, handle->isp_yuv0_cfg, 0xc0, 0, 1);
    HAL_ISP_RegWM(handle, handle->isp_yuv0_cfg, 0xd0, 0, 1);
    HAL_ISP_RegWM(handle, handle->isp_yee0_cfg, 0, 0, 1);
    HAL_ISP_RegWM(handle, handle->isp_yee10_cfg, 0, 0, 1);
}

void HAL_ISP_IqSetWbgCfg(HAL_ISP_HANDLE hnd, IqWbgCfg_t *wbg)
{
    int r_offset;
    int gr_gain;
    int gr_offset;
    int gain;
    int offset;
    int gb_gain;
    int gb_offset;
    volatile hal_reg_isp_gain0 *pVirtBase;
    int r_gain;
    u16 dither;
    static ISP_RegIndexTableWM_t s_stIspIqWbPreGainCfgIsp1RegTable[13] = {
        {.offset = 96, .mask = 2},
        {.offset = 98, .mask = 0x1fff},
        {.offset = 100, .mask = 0xffff},
        {.offset = 102, .mask = 31},
        {.offset = 104, .mask = 0x1fff},
        {.offset = 106, .mask = 0xffff},
        {.offset = 108, .mask = 31},
        {.offset = 116, .mask = 0x1fff},
        {.offset = 118, .mask = 0xffff},
        {.offset = 120, .mask = 31},
        {.offset = 110, .mask = 0x1fff},
        {.offset = 112, .mask = 0xffff},
        {.offset = 114, .mask = 31},
    };
    static ISP_RegIndexTableWM_t s_stIspIqWbPostGainCfgIsp6RegTable[13] = {
        {.offset = 128, .mask = 2},
        {.offset = 130, .mask = 0x1fff},
        {.offset = 132, .mask = 0xffff},
        {.offset = 134, .mask = 31},
        {.offset = 136, .mask = 0x1fff},
        {.offset = 138, .mask = 0xffff},
        {.offset = 140, .mask = 31},
        {.offset = 148, .mask = 0x1fff},
        {.offset = 150, .mask = 0xffff},
        {.offset = 152, .mask = 31},
        {.offset = 142, .mask = 0x1fff},
        {.offset = 144, .mask = 0xffff},
        {.offset = 146, .mask = 31},
    };
    ISP_HalHandle_t *handle = hnd;
    volatile hal_reg_isp_gain1 *pIspCfg1;
    u8 wbgIsHdrMode;
    const ISP_RegIndexTableWM_t *pRegTable;

    HAL_ISP_RegWM(handle, handle->isp_gain0_cfg, 0x60, wbg->before_denoise, 1);
    HAL_ISP_RegWM(handle, handle->isp_gain0_cfg, 0x80, wbg->before_denoise == 0, 1);
    pVirtBase = handle->isp_gain0_cfg;
    pRegTable = (u8)wbg->before_denoise ? s_stIspIqWbPreGainCfgIsp1RegTable : s_stIspIqWbPostGainCfgIsp6RegTable;
    wbgIsHdrMode = wbg->bWbgIsHdrMode;
    dither = wbg->dither;
    if (wbgIsHdrMode == 0)
    {
        HAL_ISP_RegWM(handle, pVirtBase, pRegTable[0].offset, dither, pRegTable[0].mask);
        r_gain = IQ_MIN(wbg->r_gain, 0x1fff);
        HAL_ISP_RegWM(handle, pVirtBase, pRegTable[1].offset, r_gain, pRegTable[1].mask);
        HAL_ISP_RegWM(handle, pVirtBase, pRegTable[2].offset, wbg->r_offset, pRegTable[2].mask);
        r_offset = IQ_MIN(wbg->r_offset, 0x1fffff);
        HAL_ISP_RegWM(handle, pVirtBase, pRegTable[3].offset, (r_offset >> 16) & 0x1f, pRegTable[3].mask);
        gr_gain = IQ_MIN(wbg->gr_gain, 0x1fff);
        HAL_ISP_RegWM(handle, pVirtBase, pRegTable[4].offset, gr_gain, pRegTable[4].mask);
        HAL_ISP_RegWM(handle, pVirtBase, pRegTable[5].offset, wbg->gr_offset, pRegTable[5].mask);
        gr_offset = IQ_MIN(wbg->gr_offset, 0x1fffff);
        HAL_ISP_RegWM(handle, pVirtBase, pRegTable[6].offset, (gr_offset >> 16) & 0x1f, pRegTable[6].mask);
        gain = IQ_MIN(wbg->b_gain, 0x1fff);
        HAL_ISP_RegWM(handle, pVirtBase, pRegTable[7].offset, gain, pRegTable[7].mask);
        HAL_ISP_RegWM(handle, pVirtBase, pRegTable[8].offset, wbg->b_offset, pRegTable[8].mask);
        offset = IQ_MIN(wbg->b_offset, 0x1fffff);
        HAL_ISP_RegWM(handle, pVirtBase, pRegTable[9].offset, (offset >> 16) & 0x1f, pRegTable[9].mask);
        gb_gain = IQ_MIN(wbg->gb_gain, 0x1fff);
        HAL_ISP_RegWM(handle, pVirtBase, pRegTable[10].offset, gb_gain, pRegTable[10].mask);
        HAL_ISP_RegWM(handle, pVirtBase, pRegTable[11].offset, wbg->gb_offset, pRegTable[11].mask);
        gb_offset = IQ_MIN(wbg->gb_offset, 0x1fffff);
        HAL_ISP_RegWM(handle, pVirtBase, pRegTable[12].offset, (gb_offset >> 16) & 0x1f, pRegTable[12].mask);
    }
    else
    {
        HAL_ISP_RegWM(handle, pVirtBase, pRegTable[0].offset, dither, pRegTable[0].mask);
        HAL_ISP_RegWM(handle, pVirtBase, pRegTable[1].offset, 0x400, pRegTable[1].mask);
        HAL_ISP_RegWM(handle, pVirtBase, pRegTable[2].offset, 0, pRegTable[2].mask);
        HAL_ISP_RegWM(handle, pVirtBase, pRegTable[3].offset, 0, pRegTable[3].mask);
        HAL_ISP_RegWM(handle, pVirtBase, pRegTable[4].offset, 0x400, pRegTable[4].mask);
        HAL_ISP_RegWM(handle, pVirtBase, pRegTable[5].offset, 0, pRegTable[5].mask);
        HAL_ISP_RegWM(handle, pVirtBase, pRegTable[6].offset, 0, pRegTable[6].mask);
        HAL_ISP_RegWM(handle, pVirtBase, pRegTable[7].offset, 0x400, pRegTable[7].mask);
        HAL_ISP_RegWM(handle, pVirtBase, pRegTable[8].offset, 0, pRegTable[8].mask);
        HAL_ISP_RegWM(handle, pVirtBase, pRegTable[9].offset, 0, pRegTable[9].mask);
        HAL_ISP_RegWM(handle, pVirtBase, pRegTable[10].offset, 0x400, pRegTable[10].mask);
        HAL_ISP_RegWM(handle, pVirtBase, pRegTable[11].offset, 0, pRegTable[11].mask);
        HAL_ISP_RegWM(handle, pVirtBase, pRegTable[12].offset, 0, pRegTable[12].mask);
    }
    pVirtBase = handle->isp_gain0_cfg;
    pIspCfg1 = handle->isp_gain1_cfg;
    if (wbgIsHdrMode == 0)
    {
        HAL_ISP_RegWM(handle, pVirtBase, 0x40, 0, 1);
        HAL_ISP_RegWM(handle, pIspCfg1, 0x40, 0, 1);
        return;
    }
    HAL_ISP_RegWM(handle, pVirtBase, 0x40, 1, 1);
    HAL_ISP_RegWM(handle, pVirtBase, 0x40, wbg->dither, 2);
    HAL_ISP_RegWM(handle, pVirtBase, 0x42, IQ_MIN(wbg->r_gain, 0x1fff), 0x1fff);
    HAL_ISP_RegWM(handle, pVirtBase, 0x44, wbg->r_offset, 0xffff);
    r_offset = IQ_MIN(wbg->r_offset, 0x1fffff);
    HAL_ISP_RegWM(handle, pVirtBase, 0x46, (r_offset >> 16) & 0x1f, 0x1f);
    HAL_ISP_RegWM(handle, pVirtBase, 0x48, IQ_MIN(wbg->gr_gain, 0x1fff), 0x1fff);
    HAL_ISP_RegWM(handle, pVirtBase, 0x4a, wbg->gr_offset, 0xffff);
    gr_offset = IQ_MIN(wbg->gr_offset, 0x1fffff);
    HAL_ISP_RegWM(handle, pVirtBase, 0x4c, (gr_offset >> 16) & 0x1f, 0x1f);
    HAL_ISP_RegWM(handle, pVirtBase, 0x54, IQ_MIN(wbg->b_gain, 0x1fff), 0x1fff);
    HAL_ISP_RegWM(handle, pVirtBase, 0x56, wbg->b_offset, 0xffff);
    offset = IQ_MIN(wbg->b_offset, 0x1fffff);
    HAL_ISP_RegWM(handle, pVirtBase, 0x58, (offset >> 16) & 0x1f, 0x1f);
    HAL_ISP_RegWM(handle, pVirtBase, 0x4e, IQ_MIN(wbg->gb_gain, 0x1fff), 0x1fff);
    HAL_ISP_RegWM(handle, pVirtBase, 0x50, wbg->gb_offset, 0xffff);
    gb_offset = IQ_MIN(wbg->gb_offset, 0x1fffff);
    HAL_ISP_RegWM(handle, pVirtBase, 0x52, (gb_offset >> 16) & 0x1f, 0x1f);
    HAL_ISP_RegWM(handle, pIspCfg1, 0x40, 1, 1);
    HAL_ISP_RegWM(handle, pIspCfg1, 0x40, wbg->dither, 2);
    HAL_ISP_RegWM(handle, pIspCfg1, 0x42, IQ_MIN(wbg->r_gain, 0x1fff), 0x1fff);
    HAL_ISP_RegWM(handle, pIspCfg1, 0x44, wbg->r_offset, 0xffff);
    r_offset = IQ_MIN(wbg->r_offset, 0x1fffff);
    HAL_ISP_RegWM(handle, pIspCfg1, 0x46, (r_offset >> 16) & 0x1f, 1);
    HAL_ISP_RegWM(handle, pIspCfg1, 0x48, IQ_MIN(wbg->gr_gain, 0x1fff), 0x1fff);
    HAL_ISP_RegWM(handle, pIspCfg1, 0x4a, wbg->gr_offset, 0xffff);
    gr_offset = IQ_MIN(wbg->gr_offset, 0x1fffff);
    HAL_ISP_RegWM(handle, pIspCfg1, 0x4c, (gr_offset >> 16) & 0x1f, 1);
    HAL_ISP_RegWM(handle, pIspCfg1, 0x54, IQ_MIN(wbg->b_gain, 0x1fff), 0x1fff);
    HAL_ISP_RegWM(handle, pIspCfg1, 0x56, wbg->b_offset, 0xffff);
    offset = IQ_MIN(wbg->b_offset, 0x1fffff);
    HAL_ISP_RegWM(handle, pIspCfg1, 0x58, (offset >> 16) & 0x1f, 1);
    HAL_ISP_RegWM(handle, pIspCfg1, 0x4e, IQ_MIN(wbg->gb_gain, 0x1fff), 0x1fff);
    HAL_ISP_RegWM(handle, pIspCfg1, 0x50, wbg->gb_offset, 0xffff);
    gb_offset = IQ_MIN(wbg->gb_offset, 0x1fffff);
    HAL_ISP_RegWM(handle, pIspCfg1, 82, (gb_offset >> 16) & 0x1f, 1);
}

void HAL_ISP_SetObcDGain(HAL_ISP_HANDLE hnd, MS_BOOL bEn, int dgain)
{
    HAL_ISP_RegWM(hnd, ((ISP_HalHandle_t *)hnd)->isp_vif_gain_cfg, 0x18, bEn != 0, 0xffff);
    HAL_ISP_RegWM(hnd, ((ISP_HalHandle_t *)hnd)->isp_vif_gain_cfg, 0x1a, dgain, 0xffff);
    HAL_ISP_RegWM(hnd, ((ISP_HalHandle_t *)hnd)->isp_vif_gain_cfg, 0x1c, (u32)(dgain << 14) >> 30, 3);
}

void HAL_ISP_SetAeStaGain(HAL_ISP_HANDLE hnd, MS_BOOL bEn, int dgain)
{
    HAL_ISP_RegWM(hnd, ((ISP_HalHandle_t *)hnd)->isp_gain1_cfg, 0x60, bEn != 0, 2);
    HAL_ISP_RegWM(hnd, ((ISP_HalHandle_t *)hnd)->isp_gain1_cfg, 0x6e, dgain, 0xffff);
    HAL_ISP_RegWM(hnd, ((ISP_HalHandle_t *)hnd)->isp_gain1_cfg, 0x70, (u32)(dgain << 14) >> 30, 3);
}

void HAL_ISP_SetAfStaGain(HAL_ISP_HANDLE hnd, MS_BOOL bEn, int dgain)
{
    HAL_ISP_RegWM(hnd, ((ISP_HalHandle_t *)hnd)->isp_gain1_cfg, 0x9a, bEn != 0, 2);
    HAL_ISP_RegWM(hnd, ((ISP_HalHandle_t *)hnd)->isp_gain1_cfg, 0xac, dgain, 0xffff);
    HAL_ISP_RegWM(hnd, ((ISP_HalHandle_t *)hnd)->isp_gain1_cfg, 0xae, (u32)(dgain << 14) >> 30, 3);
}

void HAL_ISP_SetAwbStaGain(HAL_ISP_HANDLE hnd, MS_BOOL bEn, int dgain)
{
    HAL_ISP_RegWM(hnd, ((ISP_HalHandle_t *)hnd)->isp_gain1_cfg, 0x72, bEn != 0, 2);
    HAL_ISP_RegWM(hnd, ((ISP_HalHandle_t *)hnd)->isp_gain1_cfg, 0x84, dgain, 0xffff);
    HAL_ISP_RegWM(hnd, ((ISP_HalHandle_t *)hnd)->isp_gain1_cfg, 0x86, (u32)(dgain << 14) >> 30, 3);
}

void HAL_ISP_SetHistoStaGain(HAL_ISP_HANDLE hnd, MS_BOOL bEn, int dgain)
{
    HAL_ISP_RegWM(hnd, ((ISP_HalHandle_t *)hnd)->isp_gain1_cfg, 0x88, bEn != 0, 2);
    HAL_ISP_RegWM(hnd, ((ISP_HalHandle_t *)hnd)->isp_gain1_cfg, 0x96, dgain, 0xffff);
    HAL_ISP_RegWM(hnd, ((ISP_HalHandle_t *)hnd)->isp_gain1_cfg, 0x98, (u32)(dgain << 14) >> 30, 3);
}

void HAL_ISP_IqSetDgainP0(HAL_ISP_HANDLE hnd, u32 gainPreP0, u32 gainP0)
{
    ISP_HalHandle_t *handle = hnd;

    HAL_ISP_RegWM(handle, handle->isp_dobc0_cfg, 0, gainP0 != 0, 4);
    HAL_ISP_RegWM(handle, handle->isp_dobc0_cfg, 0xa8, gainP0, 0xffff);
    HAL_ISP_RegWM(handle, handle->isp_dobc0_cfg, 0xaa, (gainP0 << 14) >> 30, 3);
}

void HAL_ISP_IqSetDgainP1(HAL_ISP_HANDLE hnd, u32 gainP1)
{
    ISP_HalHandle_t *handle = hnd;

    HAL_ISP_RegWM(handle, handle->isp_gain1_cfg, 0x20, gainP1 != 0, 1);
    HAL_ISP_RegWM(handle, handle->isp_gain1_cfg, 0x22, gainP1, 0xffff);
    HAL_ISP_RegWM(handle, handle->isp_gain1_cfg, 0x24, (gainP1 << 14) >> 30, 3);
}

void HAL_ISP_IqSetDgainPost(HAL_ISP_HANDLE hnd, u32 gainPost)
{
    ISP_HalHandle_t *handle = hnd;

    HAL_ISP_RegWM(handle, handle->isp_dobc1_cfg, 0, gainPost != 0, 4);
    HAL_ISP_RegWM(handle, handle->isp_dobc1_cfg, 0xa8, gainPost, 0xffff);
    HAL_ISP_RegWM(handle, handle->isp_dobc1_cfg, 0xaa, (gainPost << 14) >> 30, 3);
}

bool HAL_ISP_GetWdrEnStatus(ISP_IqData_t *pIqData, u32 actIdx)
{
    if (actIdx < 9)
    {
        return pIqData->tIqShdPerFrm[actIdx].isp_wdr0_cfg.reg_wdr_en;
    }
    ISP_ERR(4173, "bad idx:%d\n", actIdx);
    return false;
}
