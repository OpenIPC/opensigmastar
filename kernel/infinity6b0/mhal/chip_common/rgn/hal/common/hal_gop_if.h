#ifndef _MHAL_CHIP_COMMON_RGN_HAL_COMMON_HAL_GOP_IF_H_
#define _MHAL_CHIP_COMMON_RGN_HAL_COMMON_HAL_GOP_IF_H_

#include "../infinity6b0/inc/hal_gop.h"
#include "../infinity6b0/inc/hal_rgn_common.h"

typedef struct
{
    short unsigned int u16Htotal;
    short unsigned int u16Vtotal;
    short unsigned int u16HdeStart;
    short unsigned int u16VdeStart;
    short unsigned int u16Width;
    short unsigned int u16Height;
    unsigned char bInterlaceMode;
    unsigned char bYuvOutput;
} HalGopVideoTimingInfoConfig_t;

typedef enum
{
    E_HAL_GOP_DISPLAY_MODE_INTERLACE = 0,
    E_HAL_GOP_DISPLAY_MODE_PROGRESS = 1,
} HalGopDisplayModeType_e;

typedef enum
{
    E_HAL_GOP_OUT_FMT_RGB = 0,
    E_HAL_GOP_OUT_FMT_YUV = 1,
} HalGopOutFormatType_e;

typedef enum
{
    E_HAL_GOP_ALLBANK_DOUBLE_WR = 256,
    E_HAL_GOP_FORCE_WR = 512,
    E_HAL_GOP_ONEBANK_DOUBLE_WR = 1024,
} HalGopWrRegType_e;

typedef enum
{
    E_HAL_GOP_GWIN_ARGB1555_DEFINE_ALPHA0 = 0,
    E_HAL_GOP_GWIN_ARGB1555_DEFINE_ALPHA1 = 1,
} HalGopGwinArgb1555Def_e;

typedef enum
{
    E_HAL_GOP_GWIN_ALPHA_DEFINE_ALPHA0 = 0,
    E_HAL_GOP_GWIN_ALPHA_DEFINE_ALPHA1 = 1,
    E_HAL_GOP_GWIN_ALPHA_DEFINE_CONST = 2,
} HalGopGwinAlphaDef_e;

typedef enum
{
    E_HAL_QUERY_GOP_OK = 0,
    E_HAL_QUERY_GOP_CFGERR = 1,
    E_HAL_QUERY_GOP_SIZEERR = 2,
    E_HAL_QUERY_GOP_NOTSUPPORT = 3,
    E_HAL_QUERY_GOP_NOTBIND = 4,
    E_HAL_QUERY_GOP_NONEED = 5,
} HalGopQueryRet_e;

typedef enum
{
    E_HAL_QUERY_SETVIDEOTIMINGINFO = 0,
    E_HAL_QUERY_GOP_MAX = 1,
} HalGopQueryFunction_e;

typedef struct
{
    HalGopQueryFunction_e enQF;
    HalGopIdType_e eGopId;
    void *pCfg;
    unsigned int u32CfgSize;
} HalGopQueryInputConfig_t;

typedef struct
{
    HalGopQueryRet_e enQueryRet;
    void (*pfForSet)(HalGopIdType_e, void *);
    void *pPatch;
    void (*pfForPatch)(HalGopIdType_e, void *);
} HalGopQueryOutputConfig_t;

typedef struct
{
    HalGopQueryInputConfig_t stInQ;
    HalGopQueryOutputConfig_t stOutQ;
} HalGopQueryFuncConfig_t;

typedef struct
{
    short unsigned int u16X;
    short unsigned int u16Y;
    short unsigned int u16Width;
    short unsigned int u16Height;
} HalGopWindowType_t;

typedef struct
{
    unsigned char u8ConstantAlpahValue;
    unsigned char u8Argb1555Alpha0Val;
    unsigned char u8Argb1555Alpha1Val;
} HalGopGwinAlphaVal_t;

typedef struct
{
    HalGopDisplayModeType_e eDisplayMode;
    HalGopOutFormatType_e eOutFormat;
    HalGopWindowType_t tStretchWindow;
} HalGopParamConfig_t;

typedef struct
{
    HalGopGwinSrcFormat_e eSrcFmt;
    HalGopWindowType_t tDispWindow;
    unsigned int u32BaseAddr;
    short unsigned int u16Base_XOffset;
    unsigned int u32Base_YOffset;
} HalGopGwinParamConfig_t;

typedef struct
{
    unsigned char u8Idx;
    unsigned char u8A;
    unsigned char u8R;
    unsigned char u8G;
    unsigned char u8B;
} HalGopPaletteConfig_t;

typedef struct
{
    unsigned char bEn;
    unsigned char u8R;
    unsigned char u8G;
    unsigned char u8B;
} HalGopColorKeyConfig_t;

typedef struct
{
    HalGopIdType_e eGopId;
    HalGopGwinIdType_e eGwinId;
    unsigned int u32Reg;
    unsigned int u16Val;
    unsigned int u16Msk;
    unsigned int u32RegType;
    HalRgnCmdqIdType_e eCmdqId;
} HalGopShadowConfig_t;

unsigned char HalGopQuery(void *pQF);

void HalGopInit(void);

void HalGopGetClkNum(HalGopIdType_e eGopId, unsigned int *u32clknum);

void HalGopSetAlphaPointVal(HalGopGwinAlphaDef_e enType, HalGopGwinAlphaVal_t *tAlphaVal, unsigned char **p8Alpha);

void HalGopMiuSelect(HalGopIdType_e eGopId, unsigned int *u32BaseAddr);

void HalGopUpdateBaseXoffset(HalGopIdType_e eGopId, HalGopGwinIdType_e eGwinId, short unsigned int u16Xoffset);

void HalGopUpdateBase(HalGopIdType_e eGopId, HalGopGwinIdType_e eGwinId, unsigned int u32BaseAddr);

void HalGopSetGwinMemPitchDirect(HalGopIdType_e eGopId, HalGopGwinIdType_e eGwinId, unsigned int u32MemPitch);

void HalGopUpdateParam(HalGopIdType_e eGopId, HalGopParamConfig_t *ptParamCfg);

unsigned char HalGopCheckIdSupport(HalGopIdType_e eGopId);

void HalGopUpdateGwinParam(HalGopIdType_e eGopId, HalGopGwinIdType_e eGwinId, HalGopGwinParamConfig_t *ptParamCfg);

void HalGopSetStretchWindowSize(HalGopIdType_e eGopId, HalGopWindowType_t *ptSrcWinCfg, HalGopWindowType_t *ptDstWinCfg);

void HalGopSetGwinSize(HalGopIdType_e eGopId, HalGopGwinIdType_e eGwinId, HalGopWindowType_t *ptGwinCfg, HalGopGwinSrcFormat_e eSrcFmt);

void HalGopSetGwinSrcFmt(HalGopIdType_e eGopId, HalGopGwinIdType_e eGwinId, HalGopGwinSrcFormat_e eSrcFmt);

void HalGopSetAlphaBlending(HalGopIdType_e eGopId, HalGopGwinIdType_e eGwinId, unsigned char bConstantAlpha, unsigned char Alpha);

void HalGopSetColorKey(HalGopIdType_e eGopId, HalGopColorKeyConfig_t *ptCfg, unsigned char bVYU);

void HalGopSetPaletteRiu(HalGopIdType_e eGopId, HalGopPaletteConfig_t *ptCfg);

void HalGopSetEnableGwin(HalGopIdType_e eGopId, HalGopGwinIdType_e eGwinId, unsigned char bEn);

void HalGopBindOsd(HalGopIdType_e eGopId);

void HalGopEnsureIdle(HalGopIdType_e eGopId);

void HalGopSetArgb1555Alpha(HalGopIdType_e eGopId, HalGopGwinIdType_e eGwinId, HalGopGwinArgb1555Def_e eAlphaType, unsigned char u8AlphaVal);

void HalGopSetAlphaInvert(HalGopIdType_e eGopId, unsigned char bInv);

unsigned char HalGopCheckAlphaZeroOpaque(HalGopIdType_e eGopId, unsigned char bEn, unsigned char bConAlpha, HalGopGwinSrcFormat_e eFmt);

#endif
