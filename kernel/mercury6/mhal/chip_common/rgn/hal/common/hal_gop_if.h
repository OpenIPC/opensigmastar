#ifndef _CHIP_COMMON_RGN_HAL_COMMON_HAL_GOP_IF_H_
#define _CHIP_COMMON_RGN_HAL_COMMON_HAL_GOP_IF_H_

#include "../../../../include/common/mhal_common.h"
#include "../mercury6/inc/hal_gop.h"
#include "cam_os_wrapper.h"

typedef struct
{
    u16 u16Htotal;
    u16 u16Vtotal;
    u16 u16HdeStart;
    u16 u16VdeStart;
    u16 u16Width;
    u16 u16Height;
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
    E_HAL_QUERY_SETCSCINFO = 1,
    E_HAL_QUERY_SETOUTPUTFORMAT = 2,
    E_HAL_QUERY_GETFORCEUPDATE = 3,
    E_HAL_QUERY_TRANSGOPIDTOTYPE = 4,
    E_HAL_QUERY_GOP_MAX = 5,
} HalGopQueryFunction_e;

typedef enum
{
    E_HAL_GOP_CSC_OFF = 0,
    E_HAL_GOP_CSC_R2Y = 1,
    E_HAL_GOP_CSC_Y2R = 2,
    E_HAL_GOP_CSC_NUM = 3,
} HalGopCscType_e;

typedef enum
{
    E_HAL_GOP_TYPE_SCL = 0,
    E_HAL_GOP_TYPE_DISP = 1,
    E_HAL_GOP_TYPE_MAX = 2,
} HalGopSrcType_e;

typedef struct
{
    HalGopQueryFunction_e enQF;
    HalGopIdType_e eGopId;
    void *pCfg;
    u32 u32CfgSize;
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
    u16 u16X;
    u16 u16Y;
    u16 u16Width;
    u16 u16Height;
} HalGopWindowType_t;

typedef struct
{
    u8 u8ConstantAlpahValue;
    u8 u8Argb1555Alpha0Val;
    u8 u8Argb1555Alpha1Val;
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
    u32 u32BaseAddr;
    u16 u16Base_XOffset;
    u32 u32Base_YOffset;
} HalGopGwinParamConfig_t;

typedef struct
{
    u8 u8Idx;
    u8 u8A;
    u8 u8R;
    u8 u8G;
    u8 u8B;
} HalGopPaletteConfig_t;

typedef struct
{
    unsigned char bEn;
    u8 u8R;
    u8 u8G;
    u8 u8B;
} HalGopColorKeyConfig_t;

typedef struct
{
    HalGopCscType_e eType;
    u8 u8CoefNum;
    u16 *pu16Coef;
} HalGopCscConfig_t;

typedef struct
{
    unsigned char bEn;
} HalGopForceUpdateConfig_t;

unsigned char HalGopQuery(void *pQF);

void HalGopInit(void);

void HalGopGetClkNum(HalGopIdType_e eGopId, MS_U32 *u32clknum);

void HalGopSetAlphaPointVal(HalGopGwinAlphaDef_e enType, HalGopGwinAlphaVal_t *tAlphaVal, u8 **p8Alpha);

void HalGopMiuSelect(HalGopIdType_e eGopId, MS_U32 *u32BaseAddr);

void HalGopUpdateBaseXoffset(HalGopIdType_e eGopId, HalGopGwinIdType_e eGwinId, MS_U16 u16Xoffset);

void HalGopUpdateBase(HalGopIdType_e eGopId, HalGopGwinIdType_e eGwinId, MS_U32 u32BaseAddr);

void HalGopSetGwinMemPitchDirect(HalGopIdType_e eGopId, HalGopGwinIdType_e eGwinId, MS_U32 u32MemPitch);

void HalGopUpdateParam(HalGopIdType_e eGopId, HalGopParamConfig_t *ptParamCfg);

unsigned char HalGopCheckIdSupport(HalGopIdType_e eGopId);

void HalGopUpdateGwinParam(HalGopIdType_e eGopId, HalGopGwinIdType_e eGwinId, HalGopGwinParamConfig_t *ptParamCfg);

void HalGopSetStretchWindowSize(HalGopIdType_e eGopId, HalGopWindowType_t *ptSrcWinCfg, HalGopWindowType_t *ptDstWinCfg);

void HalGopSetGwinSize(HalGopIdType_e eGopId, HalGopGwinIdType_e eGwinId, HalGopWindowType_t *ptGwinCfg, HalGopGwinSrcFormat_e eSrcFmt);

void HalGopSetGwinSrcFmt(HalGopIdType_e eGopId, HalGopGwinIdType_e eGwinId, HalGopGwinSrcFormat_e eSrcFmt);

void HalGopSetAlphaBlending(HalGopIdType_e eGopId, HalGopGwinIdType_e eGwinId, unsigned char bConstantAlpha, u8 Alpha);

void HalGopSetColorKey(HalGopIdType_e eGopId, HalGopColorKeyConfig_t *ptCfg, unsigned char bVYU);

void HalGopSetPaletteRiu(HalGopIdType_e eGopId, HalGopPaletteConfig_t *ptCfg);

void HalGopSetEnableGwin(HalGopIdType_e eGopId, HalGopGwinIdType_e eGwinId, unsigned char bEn);

void HalGopBindOsd(HalGopIdType_e eGopId);

void HalGopEnsureIdle(HalGopIdType_e eGopId);

void HalGopSetArgb1555Alpha(HalGopIdType_e eGopId, HalGopGwinIdType_e eGwinId, HalGopGwinArgb1555Def_e eAlphaType, u8 u8AlphaVal);

void HalGopSetAlphaInvert(HalGopIdType_e eGopId, unsigned char bInv);

unsigned char HalGopCheckAlphaZeroOpaque(HalGopIdType_e eGopId, unsigned char bEn, unsigned char bConAlpha, HalGopGwinSrcFormat_e eFmt);

#endif
