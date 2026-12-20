#ifndef _CHIP_COMMON_DISP_HAL_MERCURY6_INC_HAL_DISP_CLK_H_
#define _CHIP_COMMON_DISP_HAL_MERCURY6_INC_HAL_DISP_CLK_H_


typedef enum
{
    E_HAL_DISP_CLK_GP_CTRL_NONE = 0,
    E_HAL_DISP_CLK_GP_CTRL_HDMI = 1,
    E_HAL_DISP_CLK_GP_CTRL_LCD = 2,
    E_HAL_DISP_CLK_GP_CTRL_DAC = 4,
    E_HAL_DISP_CLK_GP_CTRL_MIPIDSI = 8,
    E_HAL_DISP_CLK_GP_CTRL_CVBS = 16,
    E_HAL_DISP_CLK_GP_CTRL_HDMI_DAC = 5,
} HalDispClkGpCtrlType_e;

typedef struct
{
    unsigned char bEn;
    HalDispClkGpCtrlType_e eType;
} HalDispClkGpCtrlConfig_t;

long unsigned int HalDispClkMapMopToIdx(long unsigned int u32ClkRate);

long unsigned int HalDispClkMapMopToRate(long unsigned int u32ClkIdx);

void HalDispClkSetMop0(unsigned char bEn, long unsigned int u32ClkRate);

void HalDispClkGetMop0(unsigned char *pbEn, long unsigned int *pu32ClkRate);

void HalDispClkSetMop1(unsigned char bEn, long unsigned int u32ClkRate);

void HalDispClkGetMop1(unsigned char *pbEn, long unsigned int *pu32ClkRate);

long unsigned int HalDispClkMapDisp432ToIdx(long unsigned int u32ClkRate);

long unsigned int HalDispClkMapDisp432ToRate(long unsigned int u32ClkRateIdx);

void HalDispClkSetDisp432(unsigned char bEn, long unsigned int u32ClkRate);

void HalDispClkGetDisp432(unsigned char *pbEn, long unsigned int *pu32ClkRate);

long unsigned int HalDispClkMapDisp216ToIdx(long unsigned int u32ClkRate);

long unsigned int HalDispClkMapDisp216ToRate(long unsigned int u32ClkRateIdx);

void HalDispClkSetDisp216(unsigned char bEn, long unsigned int u32ClkRate);

void HalDispClkGetDisp216(unsigned char *pbEn, long unsigned int *pu32ClkRate);

void HalDispClkInitGpCtrlCfg(void *pCtx);

void HalDispClkDeInitGpCtrlCfg(void *pCtx);

void HalDispClkSetGpCtrlCfg(void *pCtx);

void HalDispClkSetMergeOdClk(void *pCtx);

void HalDispClkInit(unsigned char bEn);

#endif
