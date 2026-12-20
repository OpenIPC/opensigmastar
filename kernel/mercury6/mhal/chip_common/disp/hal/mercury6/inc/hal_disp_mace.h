#ifndef _CHIP_COMMON_DISP_HAL_MERCURY6_INC_HAL_DISP_MACE_H_
#define _CHIP_COMMON_DISP_HAL_MERCURY6_INC_HAL_DISP_MACE_H_


typedef enum
{
    E_HAL_DISP_MACE_FLAG_NONE = 0,
    E_HAL_DISP_MACE_FLAG_BW = 1,
    E_HAL_DISP_MACE_FLAG_LPF = 2,
    E_HAL_DISP_MACE_FLAG_HCORING = 4,
    E_HAL_DISP_MACE_FLAG_PEAKING = 8,
    E_HAL_DISP_MACE_FLAG_FCC = 16,
    E_HAL_DISP_MACE_FLAG_DLC_DCR = 32,
    E_HAL_DISP_MACE_FLAG_GAMMA = 64,
    E_HAL_DISP_MACE_FLAG_3X3MATRIX = 128,
    E_HAL_DISP_MACE_FLAG_PICTURE = 256,
} HalDispMaceFlag_e;

typedef struct
{
    unsigned char bUpdate;
    unsigned char u8Bw2sbri;
    unsigned char u8BleEn;
    unsigned char u8WleEn;
    unsigned char u8BlackStart;
    unsigned char u8BlackSlop;
    unsigned char u8WhiteStart;
    unsigned char u8WhiteSlop;
} HalDispMaceBwExtensionConfig_t;

typedef struct
{
    unsigned char bUpdate;
    unsigned char u8LpfY;
    unsigned char u8LpfC;
} HalDispMaceLpfConfig_t;

typedef struct
{
    unsigned char bUpdate;
    short unsigned int u16DcrEn;
    short unsigned int u16DcrOffset;
    short unsigned int u16Hactive;
    short unsigned int u16Vactive;
    short unsigned int u16Hblank;
    short unsigned int u16PwmDuty;
    short unsigned int u16PwmPeriod;
    short unsigned int u16DlcEn;
    short unsigned int u16DlcOffset;
    short unsigned int u16DlcGain;
    short unsigned int u16YGain;
    short unsigned int u16YGainOffset;
} HalDispMaceDlcDcrConfig_t;

typedef struct
{
    unsigned char bUpdate;
    unsigned char u8YBand1HCoringEn;
    unsigned char u8YBand2HCoringEn;
    unsigned char u8HCoringYDither_En;
    unsigned char u8YTableStep;
    unsigned char u8CBand1HCoringEn;
    unsigned char u8CBand2HCoringEn;
    unsigned char u8HCoringCDither_En;
    unsigned char u8CTableStep;
    unsigned char u8PcMode;
    unsigned char u8HighPassEn;
    unsigned char u8CoringTable0;
    unsigned char u8CoringTable1;
    unsigned char u8CoringTable2;
    unsigned char u8CoringTable3;
} HalDispMaceHCoringConfig_t;

typedef struct
{
    unsigned char bUpdate;
    unsigned char u8LtiEn;
    unsigned char u8LtiCoef;
    unsigned char u8LtiStep;
    unsigned char u8LtiMediaFilterOn;
    unsigned char u8CtiEn;
    unsigned char u8CtiCoef;
    unsigned char u8CtiStep;
    unsigned char u8CtiMediaFilterOn;
    unsigned char u8DiffAdapEn;
    unsigned char u8PosLimitTh;
    unsigned char u8NegLimitTh;
    unsigned char u8PeakingEn;
    unsigned char u8Band1Coef;
    unsigned char u8Band1Step;
    unsigned char u8Band1DiffAdapEn;
    unsigned char u8Band1PosLimitTh;
    unsigned char u8Band1NegLimitTh;
    unsigned char u8Band2Coef;
    unsigned char u8Band2Step;
    unsigned char u8Band2DiffAdapEn;
    unsigned char u8Band2PosLimitTh;
    unsigned char u8Band2NegLimitTh;
    unsigned char u8CoringTh1;
    unsigned char u8CoringTh2;
    unsigned char u8PeakingTerm1Sel;
    unsigned char u8PeakingTerm2Sel;
    unsigned char u8PeakingTerm3Sel;
    unsigned char u8PeakingTerm4Sel;
} HalDispMacePeakingConfig_t;

typedef struct
{
    unsigned char bUpdate;
    unsigned char u8Cb_T1;
    unsigned char u8Cr_T1;
    unsigned char u8Cb_T2;
    unsigned char u8Cr_T2;
    unsigned char u8Cb_T3;
    unsigned char u8Cr_T3;
    unsigned char u8Cb_T4;
    unsigned char u8Cr_T4;
    unsigned char u8Cb_T5;
    unsigned char u8Cr_T5;
    unsigned char u8Cb_T6;
    unsigned char u8Cr_T6;
    unsigned char u8Cb_T7;
    unsigned char u8Cr_T7;
    unsigned char u8Cb_T8;
    unsigned char u8Cr_T8;
    unsigned char u8CbCr_D1D_D1U;
    unsigned char u8CbCr_D2D_D2U;
    unsigned char u8CbCr_D3D_D3U;
    unsigned char u8CbCr_D4D_D4U;
    unsigned char u8CbCr_D5D_D5U;
    unsigned char u8CbCr_D6D_D6U;
    unsigned char u8CbCr_D7D_D7U;
    unsigned char u8CbCr_D8D_D8U;
    unsigned char u8CbCr_D9;
    unsigned char u8K_T2_K_T1;
    unsigned char u8K_T4_K_T3;
    unsigned char u8K_T6_K_T5;
    unsigned char u8K_T8_K_T7;
    unsigned char u8En;
} HalDispMaceFccConfig_t;

typedef struct
{
    unsigned char bUpdate;
    unsigned char u8En;
    unsigned char u8R[33];
    unsigned char u8G[33];
    unsigned char u8B[33];
} HalDispMaceGammaConfig_t;

typedef struct
{
    unsigned char bUpdate;
    unsigned char u8Id;
    unsigned char bEn;
    unsigned char u8RangeR;
    unsigned char u8RangeG;
    unsigned char u8RangeB;
    short unsigned int u16Coef11;
    short unsigned int u16Coef12;
    short unsigned int u16Coef13;
    short unsigned int u16Coef21;
    short unsigned int u16Coef22;
    short unsigned int u16Coef23;
    short unsigned int u16Coef31;
    short unsigned int u16Coef32;
    short unsigned int u16Coef33;
} HalDispMace3x3MatrixConfig_t;

typedef struct
{
    HalDispMaceFlag_e enFlag;
    HalDispMaceBwExtensionConfig_t stBwExtCfg;
    HalDispMaceLpfConfig_t stLpfCfg;
    HalDispMaceDlcDcrConfig_t stDlcDcrCfg;
    HalDispMaceHCoringConfig_t stHCoringCfg;
    HalDispMacePeakingConfig_t stPeakingCfg;
    HalDispMaceFccConfig_t stFccCfg;
    HalDispMaceGammaConfig_t stGammaCfg;
    HalDispMace3x3MatrixConfig_t st3x3MatrixCfg;
} HalDispMaceHwContext_t;

void HalDispMaceSetGammaConfig(HalDispMaceGammaConfig_t *pstGammaCfg, void *pCtx);

void HalDispMaceGetHwCtx(HalDispMaceHwContext_t **pstMaceCtx, void *pCtx);

#endif
