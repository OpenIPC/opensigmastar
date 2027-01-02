#ifndef _MHAL_CHIP_COMMON_PANEL_DRV_PNL_INC_DRV_PNL_CTX_H_
#define _MHAL_CHIP_COMMON_PANEL_DRV_PNL_INC_DRV_PNL_CTX_H_

#include "../../../hal/pub/hal_pnl_st.h"

typedef enum
{
    E_HAL_PNL_CTX_FLAG_NONE = 0,
    E_HAL_PNL_CTX_FLAG_PARAM = 1,
    E_HAL_PNL_CTX_FLAG_MIPIDSI = 2,
    E_HAL_PNL_CTX_FLAG_SSC = 4,
    E_HAL_PNL_CTX_FLAG_TIMING = 8,
    E_HAL_PNL_CTX_FLAG_POWER = 16,
    E_HAL_PNL_CTX_FLAG_BACKLIGHT_ONOFF = 32,
    E_HAL_PNL_CTX_FLAG_BACKLIGHT_LEVEL = 64,
    E_HAL_PNL_CTX_FLAG_CURRENT = 128,
    E_HAL_PNL_CTX_FLAG_TEST_PAT = 256,
} DrvPnlCtxHalContainFlag_e;

typedef struct
{
    DrvPnlCtxHalContainFlag_e enFlag;
    HalPnlLinkType_e enLinkType;
    HalPnlParamConfig_t stParamCfg;
    HalPnlMipiDsiConfig_t stMipiDisCfg;
    HalPnlSscConfig_t stSscCfg;
    HalPnlTimingConfig_t stTimingCfg;
    HalPnlPowerConfig_t stPowerCfg;
    HalPnlBackLightOnOffConfig_t stBackLightOnOffCfg;
    HalPnlBackLightLevelConfig_t stBackLightLevelCfg;
    HalPnlCurrentConfig_t stCurrentCfg;
    HalPnlTestPatternConfig_t stTestPatCfg;
} DrvPnlCtxHalContain_t;

typedef struct
{
    HalPnlHwTimeGenConfig_t stTimeGenCfg;
    HalPnlHwLpllConfig_t stLplLConfig;
    HalPnlHwPolarityConfig_t stPolarityConfig;
    HalPnlHwMipiDsiConfig_t stMipiDsiCfg;
} DrvPnlCtxHwContain_t;

typedef struct
{
    HalPnlUnifiedParamConfig_t stHalPnlUdParamCfg;
} DrvPnlUnifiedParamConfig_t;

typedef struct
{
    unsigned char bUsed;
    short unsigned int u16Id;
    short int s16CtxId;
    DrvPnlCtxHalContain_t *pstHalCtx;
    DrvPnlCtxHwContain_t *pstHwCtx;
    DrvPnlUnifiedParamConfig_t *pstHalUnfdCtx;
} DrvPnlCtxConfig_t;

typedef struct
{
    short int s16CtxId;
} DrvPnlCtxAllocConfig_t;

unsigned char DrvPnlCtxInit(void);

unsigned char DrvPnlCtxAllocate(DrvPnlCtxAllocConfig_t *pAllocCfg, DrvPnlCtxConfig_t **pCtx);

unsigned char DrvPnlCtxFree(DrvPnlCtxConfig_t *pCtx);

unsigned char DrvPnlCtxIsAllFree(void);

unsigned char DrvPnlCtxGet(DrvPnlCtxAllocConfig_t *pAllocCfg, DrvPnlCtxConfig_t **pCtx);

#endif
