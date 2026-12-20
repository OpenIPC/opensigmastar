#include "../../../../../include/common/mhal_common.h"
#include "cam_os_wrapper.h"
#include "../../../drv/inc/linux/rgn_debug.h"
#include "../inc/hal_rgn_common.h"
#include "../../common/hal_rgn_if.h"
#include "../inc/hal_gop.h"
#include "../../common/hal_gop_if.h"

#define HAL_GOP_REG_BASE(eGopId) \
    ((eGopId) == E_HAL_GOP_ID_0 ? 0x128100 : \
     (eGopId) == E_HAL_GOP_ID_1 ? 0x128400 : \
     (eGopId) == E_HAL_GOP_ID_2 ? 0x128700 : \
     (eGopId) == E_HAL_GOP_ID_3 ? 0x129100 : \
     (eGopId) == E_HAL_GOP_ID_4 ? 0x129400 : \
     (eGopId) == E_HAL_GOP_ID_5 ? 0x129700 : \
     (eGopId) == E_HAL_GOP_ID_6 ? 0x11A100 : \
     (eGopId) == E_HAL_GOP_ID_7 ? 0x11A400 : \
     (eGopId) == E_HAL_GOP_ID_8 ? 0x11B100 : \
     (eGopId) == E_HAL_GOP_ID_9 ? 0x11B400 : 0)

#define HAL_GOP_IS_DISP_UI(eGopId) ((eGopId) == E_HAL_GOP_ID_7 || (eGopId) == E_HAL_GOP_ID_9)

#define HAL_GOP_PIXEL_TO_BYTE(eFmt, u32Pixel) \
    (((eFmt) == E_HAL_GOP_GWIN_SRC_ARGB8888 || (eFmt) == E_HAL_GOP_GWIN_SRC_ABGR8888) ? ((u32Pixel) * 4) : \
     ((eFmt) == E_HAL_GOP_GWIN_SRC_ARGB1555 || (eFmt) == E_HAL_GOP_GWIN_SRC_ARGB4444 || \
      (eFmt) == E_HAL_GOP_GWIN_SRC_RGB1555 || (eFmt) == E_HAL_GOP_GWIN_SRC_RGB565 || \
      (eFmt) == E_HAL_GOP_GWIN_SRC_2266 || (eFmt) == E_HAL_GOP_GWIN_SRC_UV7Y8 || \
      (eFmt) == E_HAL_GOP_GWIN_SRC_UV8Y8 || (eFmt) == E_HAL_GOP_GWIN_SRC_RGBA5551 || \
      (eFmt) == E_HAL_GOP_GWIN_SRC_RGBA4444) ? ((u32Pixel) * 2) : \
     ((eFmt) == E_HAL_GOP_GWIN_SRC_I8_PALETTE) ? (u32Pixel) : \
     ((eFmt) == E_HAL_GOP_GWIN_SRC_I4_PALETTE) ? ((u32Pixel) / 2) : \
     ((eFmt) == E_HAL_GOP_GWIN_SRC_I2_PALETTE) ? ((u32Pixel) / 4) : (u32Pixel))

#define HAL_GOP_FMT_STR(eFmt) \
    ((eFmt) == E_HAL_GOP_GWIN_SRC_RGB1555 ? "RGB1555" : \
     (eFmt) == E_HAL_GOP_GWIN_SRC_RGB565 ? "RGB565" : \
     (eFmt) == E_HAL_GOP_GWIN_SRC_ARGB4444 ? "ARGB4444" : \
     (eFmt) == E_HAL_GOP_GWIN_SRC_2266 ? "2266" : \
     (eFmt) == E_HAL_GOP_GWIN_SRC_I8_PALETTE ? "I8_PALETTE" : \
     (eFmt) == E_HAL_GOP_GWIN_SRC_ARGB8888 ? "ARGB8888" : \
     (eFmt) == E_HAL_GOP_GWIN_SRC_ARGB1555 ? "ARGB1555" : \
     (eFmt) == E_HAL_GOP_GWIN_SRC_ABGR8888 ? "ABGR8888" : \
     (eFmt) == E_HAL_GOP_GWIN_SRC_UV7Y8 ? "YV7Y8" : \
     (eFmt) == E_HAL_GOP_GWIN_SRC_UV8Y8 ? "UV8Y8" : \
     (eFmt) == E_HAL_GOP_GWIN_SRC_RGBA5551 ? "TGBA5551" : \
     (eFmt) == E_HAL_GOP_GWIN_SRC_RGBA4444 ? "RGBA444" : \
     (eFmt) == E_HAL_GOP_GWIN_SRC_I4_PALETTE ? "I4_PALETTE" : \
     (eFmt) == E_HAL_GOP_GWIN_SRC_I2_PALETTE ? "I2_PALETTE" : "UNKNOWN")

typedef struct
{
    MS_U16 u16HStart;
    MS_U16 u16VStart;
    MS_U16 u16HEnd;
    MS_U16 u16VEnd;
} HalGopGwinSizeReg_t;

extern unsigned long gGopDmaThd;

static inline unsigned char _HalGopIdTransCmdqID(HalGopIdType_e eGopId, HalRgnCmdqIdType_e *pCmdqId);
static inline MS_U16 _HalGopGetDoubleRW(HalGopIdType_e eGopId);
static void _HalGopWriteDoubleBuffer(MS_U32 GOP_Reg_Base, HalGopIdType_e eGopId, HalRgnCmdqIdType_e eCmdqId);
static inline MS_U32 _HalGopGetBaseAddr(HalGopIdType_e eGopId);
static MS_U32 _HalGopGetGwinBaseAddr(HalGopIdType_e eGopId, HalGopGwinIdType_e eGwinId);
static inline MS_U32 _HalGopGwinRegBaseShift(HalGopGwinIdType_e eGwinId);
static inline MS_U16 _HalGopGetMiuAlign(HalGopIdType_e eGopId);
void _HalGopCalStrWinRatio(MS_U32 *ratio_floor, MS_U32 *init, MS_U16 src, MS_U16 dst);
static inline HalGopGwinSrcFormatRealVal_e _HalGopSrcFmtTransRealVal(HalGopIdType_e eGopId, HalGopGwinSrcFormat_e eSrcFmt);
static inline MS_U8 _HalGopSetClkSrc(HalGopIdType_e eGopId, MS_U16 *pu16ClkSrc);
static MS_U16 _HalGopGetBindMode(HalGopIdType_e eGopId, HalGopOutFormatType_e *outFmt);
static inline MS_U16 _HalGopGetStretchWidth(HalGopIdType_e eGopId, MS_U16 u16Width);
static inline void _HalGopGetGwinSize(HalGopIdType_e eGopId, HalGopGwinIdType_e eGwinId, HalGopWindowType_t *ptGwinCfg, HalGopGwinSrcFormat_e eSrcFmt, HalGopGwinSizeReg_t *pstGwinSz, HalGopGwinSizeReg_t *pstGwinReg);
void HalGopGetClkNum(HalGopIdType_e eGopId, MS_U32 *u32clknum);
unsigned char HalGopSetClkEnable(HalGopIdType_e eGopId);
unsigned char HalGopSetClkDisable(HalGopIdType_e eGopId, unsigned char bEn);
void HalGopMiuSelect(HalGopIdType_e eGopId, MS_U32 *u32BaseAddr);
void HalGopUpdateBaseXoffset(HalGopIdType_e eGopId, HalGopGwinIdType_e eGwinId, MS_U16 u16Xoffset);
void HalGopUpdateBase(HalGopIdType_e eGopId, HalGopGwinIdType_e eGwinId, MS_U32 u32BaseAddr);
void HalGopSetGwinMemPitchDirect(HalGopIdType_e eGopId, HalGopGwinIdType_e eGwinId, MS_U32 u32MemPitch);
unsigned char HalGopCheckIdSupport(HalGopIdType_e eGopId);
void HalGopSetAlphaPointVal(HalGopGwinAlphaDef_e enType, HalGopGwinAlphaVal_t *tAlphaVal, u8 **p8Alpha);
void HalGopUpdateParam(HalGopIdType_e eGopId, HalGopParamConfig_t *ptParamCfg);
void HalGopUpdateGwinParam(HalGopIdType_e eGopId, HalGopGwinIdType_e eGwinId, HalGopGwinParamConfig_t *ptParamCfg);
void HalGopSetStretchWindowSize(HalGopIdType_e eGopId, HalGopWindowType_t *ptSrcWinCfg, HalGopWindowType_t *ptDstWinCfg);
void HalGopSetGwinSize(HalGopIdType_e eGopId, HalGopGwinIdType_e eGwinId, HalGopWindowType_t *ptGwinCfg, HalGopGwinSrcFormat_e eSrcFmt);
void HalGopSetGwinSrcFmt(HalGopIdType_e eGopId, HalGopGwinIdType_e eGwinId, HalGopGwinSrcFormat_e eSrcFmt);
void HalGopSetAlphaBlending(HalGopIdType_e eGopId, HalGopGwinIdType_e eGwinId, unsigned char bConstantAlpha, u8 Alpha);
void HalGopSetColorKey(HalGopIdType_e eGopId, HalGopColorKeyConfig_t *ptCfg, unsigned char bVYU);
void HalGopSetPaletteRiu(HalGopIdType_e eGopId, HalGopPaletteConfig_t *ptCfg);
unsigned char HalGopCheckAlphaZeroOpaque(HalGopIdType_e eGopId, unsigned char bEn, unsigned char bConAlpha, HalGopGwinSrcFormat_e eFmt);
void HalGopSetAlphaInvert(HalGopIdType_e eGopId, unsigned char bInv);
void HalGopBindOsd(HalGopIdType_e eGopId);
void HalGopEnsureIdle(HalGopIdType_e eGopId);
void HalGopSetEnableGwin(HalGopIdType_e eGopId, HalGopGwinIdType_e eGwinId, unsigned char bEn);
void HalGopSetArgb1555Alpha(HalGopIdType_e eGopId, HalGopGwinIdType_e eGwinId, HalGopGwinArgb1555Def_e eAlphaType, u8 u8AlphaVal);
inline void HalGopTransGopIdToType(HalGopIdType_e eGopId, void *pCfg);
void HalGopSetOutputFormat(HalGopIdType_e eGopId, void *pCfg);
void HalGopInit(void);
unsigned char HalGopQuery(void *pQF);

HalGopWrRegType_e _eGopWrRegMd = E_HAL_GOP_ALLBANK_DOUBLE_WR;

void (*gGoppfForSet[E_HAL_QUERY_GOP_MAX])(HalGopIdType_e, void *);

HalGopOutFormatType_e geOutFormat[E_HAL_GOP_ID_MAX] =
{
    E_HAL_GOP_OUT_FMT_YUV, E_HAL_GOP_OUT_FMT_YUV, E_HAL_GOP_OUT_FMT_YUV, E_HAL_GOP_OUT_FMT_YUV,
    E_HAL_GOP_OUT_FMT_YUV, E_HAL_GOP_OUT_FMT_YUV, E_HAL_GOP_OUT_FMT_RGB, E_HAL_GOP_OUT_FMT_RGB,
    E_HAL_GOP_OUT_FMT_RGB, E_HAL_GOP_OUT_FMT_RGB,
};

static inline unsigned char _HalGopIdTransCmdqID(HalGopIdType_e eGopId, HalRgnCmdqIdType_e *pCmdqId)
{
    switch (eGopId)
    {
        case E_HAL_GOP_ID_0:
        case E_HAL_GOP_ID_1:
        case E_HAL_GOP_ID_2:
        case E_HAL_GOP_ID_3:
        case E_HAL_GOP_ID_4:
            *pCmdqId = E_HAL_RGN_CMDQ_VPE_ID_0;
            return TRUE;
        case E_HAL_GOP_ID_5:
            if (geGopOsdFlag & E_HAL_RGN_OSD_FLAG_DIP)
            {
                *pCmdqId = E_HAL_RGN_CMDQ_DIVP_ID_1;
            }
            else if (geGopOsdFlag & E_HAL_RGN_OSD_FLAG_LDC)
            {
                *pCmdqId = E_HAL_RGN_CMDQ_LDC_ID_2;
            }
            else
            {
                *pCmdqId = E_HAL_RGN_CMDQ_VPE_ID_0;
            }
            return TRUE;
        case E_HAL_GOP_ID_6:
        case E_HAL_GOP_ID_7:
        case E_HAL_GOP_ID_8:
        case E_HAL_GOP_ID_9:
            *pCmdqId = E_HAL_RGN_CMDQ_DISP_ID_3;
            return TRUE;
        default:
            *pCmdqId = E_HAL_RGN_CMDQ_ID_NUM;
            HALRGNERR("[GOP]%s %d: wrong GOPId\n", __FUNCTION__, 171);
            break;
    }
    return FALSE;
}

static inline MS_U16 _HalGopGetDoubleRW(HalGopIdType_e eGopId)
{
    MS_U16 u16DoubleRW;

    if (_eGopWrRegMd == E_HAL_GOP_FORCE_WR)
    {
        u16DoubleRW = E_HAL_GOP_FORCE_WR;
    }
    else if (_eGopWrRegMd == E_HAL_GOP_ALLBANK_DOUBLE_WR)
    {
        u16DoubleRW = E_HAL_GOP_ALLBANK_DOUBLE_WR;
    }
    else
    {
        u16DoubleRW = E_HAL_GOP_ONEBANK_DOUBLE_WR;
    }
    return u16DoubleRW;
}

static void _HalGopWriteDoubleBuffer(MS_U32 GOP_Reg_Base, HalGopIdType_e eGopId, HalRgnCmdqIdType_e eCmdqId)
{
    MS_U16 GOP_Reg_DB;

    GOP_Reg_DB = _HalGopGetDoubleRW(eGopId);
    HalRgnWrite2ByteMsk(GOP_Reg_Base + 0xFE, 0, 0x0F00, eCmdqId);
    HalRgnWrite2ByteMsk(GOP_Reg_Base + 0xFE, GOP_Reg_DB, 0x0F0F, eCmdqId);
    HalRgnWrite2ByteMsk(GOP_Reg_Base + 0xFE, 0, 0x0F00, eCmdqId);
}

static inline MS_U32 _HalGopGetBaseAddr(HalGopIdType_e eGopId)
{
    MS_U32 u32Base;

    u32Base = HAL_GOP_REG_BASE(eGopId);
    if (u32Base == 0)
    {
        HALRGNERR("[%s]Wrong eGopId=%d", __FUNCTION__, eGopId);
        CamOsPanic("");
    }
    return u32Base;
}

static MS_U32 _HalGopGetGwinBaseAddr(HalGopIdType_e eGopId, HalGopGwinIdType_e eGwinId)
{
    MS_U32 u32Base, u32GwinShift;

    u32Base = HAL_GOP_REG_BASE(eGopId);
    if (u32Base == 0)
    {
        HALRGNERR("[%s]Wrong eGopId=%d", __FUNCTION__, eGopId);
        CamOsPanic("");
    }
    if (eGwinId >= E_HAL_GOP_GWIN_ID_NUM)
    {
        HALRGNERR("[%s]Wrong eGwinId=%d", __FUNCTION__, eGwinId);
        CamOsPanic("");
    }
    u32GwinShift = (eGwinId >= E_HAL_GOP_GWIN_ID_4) ? 0x200 : 0x100;
    return u32Base + u32GwinShift;
}

static inline MS_U32 _HalGopGwinRegBaseShift(HalGopGwinIdType_e eGwinId)
{
    MS_U32 u32RegBaseShift = 0;

    switch (eGwinId)
    {
        case E_HAL_GOP_GWIN_ID_0:
            u32RegBaseShift = 0x00;
            break;
        case E_HAL_GOP_GWIN_ID_1:
            u32RegBaseShift = 0x20;
            break;
        case E_HAL_GOP_GWIN_ID_2:
            u32RegBaseShift = 0x40;
            break;
        case E_HAL_GOP_GWIN_ID_3:
            u32RegBaseShift = 0x60;
            break;
        case E_HAL_GOP_GWIN_ID_4:
            u32RegBaseShift = 0x00;
            break;
        case E_HAL_GOP_GWIN_ID_5:
            u32RegBaseShift = 0x20;
            break;
        case E_HAL_GOP_GWIN_ID_6:
            u32RegBaseShift = 0x40;
            break;
        case E_HAL_GOP_GWIN_ID_7:
            u32RegBaseShift = 0x60;
            break;
        default:
            HALRGNERR("[%s]Wrong eGwinId=%d", __FUNCTION__, eGwinId);
            CamOsPanic("");
            break;
    }
    return u32RegBaseShift;
}

static inline MS_U16 _HalGopGetMiuAlign(HalGopIdType_e eGopId)
{
    MS_U16 u16MiuAlign = 16;

    if (eGopId >= E_HAL_GOP_ID_MAX)
    {
        HALRGNERR("[%s]Wrong eGopId=%d", __FUNCTION__, eGopId);
        CamOsPanic("");
    }
    return u16MiuAlign;
}

void _HalGopCalStrWinRatio(MS_U32 *ratio_floor, MS_U32 *init, MS_U16 src, MS_U16 dst)
{
    if (src == dst)
    {
        *ratio_floor = 4096;
        *init = 0;
    }
    else
    {
        *ratio_floor = (src * 4096) / dst;
        *init = (src * 4096) - (*ratio_floor) * dst;
    }
}

static inline HalGopGwinSrcFormatRealVal_e _HalGopSrcFmtTransRealVal(HalGopIdType_e eGopId, HalGopGwinSrcFormat_e eSrcFmt)
{
    HalGopGwinSrcFormatRealVal_e eVal;

    if (HAL_GOP_IS_DISP_UI(eGopId))
    {
        switch (eSrcFmt)
        {
            case E_HAL_GOP_GWIN_SRC_I8_PALETTE:
                eVal = E_HAL_GOP_OLD_GWIN_SRC_I8_PALETTE;
                break;
            case E_HAL_GOP_GWIN_SRC_I4_PALETTE:
                eVal = E_HAL_GOP_OLD_GWIN_SRC_I4_PALETTE;
                break;
            case E_HAL_GOP_GWIN_SRC_I2_PALETTE:
                eVal = E_HAL_GOP_OLD_GWIN_SRC_I2_PALETTE;
                break;
            case E_HAL_GOP_GWIN_SRC_ARGB1555:
                eVal = E_HAL_GOP_OLD_GWIN_SRC_ARGB1555;
                break;
            case E_HAL_GOP_GWIN_SRC_ARGB4444:
                eVal = E_HAL_GOP_OLD_GWIN_SRC_ARGB4444;
                break;
            case E_HAL_GOP_GWIN_SRC_RGB1555:
                eVal = E_HAL_GOP_OLD_GWIN_SRC_RGB1555;
                break;
            case E_HAL_GOP_GWIN_SRC_RGB565:
                eVal = E_HAL_GOP_OLD_GWIN_SRC_RGB565;
                break;
            case E_HAL_GOP_GWIN_SRC_2266:
                eVal = E_HAL_GOP_OLD_GWIN_SRC_2266;
                break;
            case E_HAL_GOP_GWIN_SRC_ARGB8888:
                eVal = E_HAL_GOP_OLD_GWIN_SRC_ARGB8888;
                break;
            case E_HAL_GOP_GWIN_SRC_ABGR8888:
                eVal = E_HAL_GOP_OLD_GWIN_SRC_ABGR8888;
                break;
            case E_HAL_GOP_GWIN_SRC_UV7Y8:
                eVal = E_HAL_GOP_OLD_GWIN_SRC_UV7Y8;
                break;
            case E_HAL_GOP_GWIN_SRC_UV8Y8:
                eVal = E_HAL_GOP_OLD_GWIN_SRC_UV8Y8;
                break;
            case E_HAL_GOP_GWIN_SRC_RGBA5551:
                eVal = E_HAL_GOP_OLD_GWIN_SRC_RGBA5551;
                break;
            case E_HAL_GOP_GWIN_SRC_RGBA4444:
                eVal = E_HAL_GOP_OLD_GWIN_SRC_RGBA4444;
                break;
            default:
                eVal = E_HAL_GOP_GWIN_SRC_VAL_NOTSUPPORT;
                HALRGNERR("[GOP]%s %d: GOPId=0x%x %s not support\n", __FUNCTION__, 350, eGopId, HAL_GOP_FMT_STR(eSrcFmt));
                break;
        }
    }
    else
    {
        switch (eSrcFmt)
        {
            case E_HAL_GOP_GWIN_SRC_I8_PALETTE:
                eVal = E_HAL_GOP_NEW_GWIN_SRC_I8_PALETTE;
                break;
            case E_HAL_GOP_GWIN_SRC_I4_PALETTE:
                eVal = E_HAL_GOP_NEW_GWIN_SRC_I4_PALETTE;
                break;
            case E_HAL_GOP_GWIN_SRC_I2_PALETTE:
                eVal = E_HAL_GOP_NEW_GWIN_SRC_I2_PALETTE;
                break;
            case E_HAL_GOP_GWIN_SRC_ARGB1555:
                eVal = E_HAL_GOP_NEW_GWIN_SRC_ARGB1555;
                break;
            case E_HAL_GOP_GWIN_SRC_ARGB4444:
                eVal = E_HAL_GOP_NEW_GWIN_SRC_ARGB4444;
                break;
            default:
                eVal = E_HAL_GOP_GWIN_SRC_VAL_NOTSUPPORT;
                HALRGNERR("[GOP]%s %d: GOPId=0x%x %s not support\n", __FUNCTION__, 373, eGopId, HAL_GOP_FMT_STR(eSrcFmt));
                break;
        }
    }
    return eVal;
}

static inline MS_U8 _HalGopSetClkSrc(HalGopIdType_e eGopId, MS_U16 *pu16ClkSrc)
{
    if (eGopId == E_HAL_GOP_ID_5)
    {
        if (geGopOsdFlag & E_HAL_RGN_OSD_FLAG_LDC)
        {
            *pu16ClkSrc = 0x4000;
        }
        else
        {
            *pu16ClkSrc = 0x2000;
        }
        return TRUE;
    }
    return FALSE;
}

static MS_U16 _HalGopGetBindMode(HalGopIdType_e eGopId, HalGopOutFormatType_e *outFmt)
{
    *outFmt = geOutFormat[eGopId];
    if (eGopId == E_HAL_GOP_ID_5 && (geGopOsdFlag & E_HAL_RGN_OSD_FLAG_LDC))
    {
        return (*outFmt << 10) | 0x4000;
    }
    else if (eGopId == E_HAL_GOP_ID_6 || eGopId == E_HAL_GOP_ID_8)
    {
        return (*outFmt << 10) | 0x4000;
    }
    else if (eGopId == E_HAL_GOP_ID_7 || eGopId == E_HAL_GOP_ID_9)
    {
        return (*outFmt << 10) | 0x000A;
    }
    return (*outFmt << 10) | 0x4002;
}

static inline MS_U16 _HalGopGetStretchWidth(HalGopIdType_e eGopId, MS_U16 u16Width)
{
    if (HAL_GOP_IS_DISP_UI(eGopId))
    {
        u16Width = u16Width / 2;
    }
    return u16Width;
}

static inline void _HalGopGetGwinSize(HalGopIdType_e eGopId, HalGopGwinIdType_e eGwinId, HalGopWindowType_t *ptGwinCfg, HalGopGwinSrcFormat_e eSrcFmt, HalGopGwinSizeReg_t *pstGwinSz, HalGopGwinSizeReg_t *pstGwinReg)
{
    MS_U16 MIU_BUS = _HalGopGetMiuAlign(eGopId);

    if (HAL_GOP_IS_DISP_UI(eGopId))
    {
        pstGwinSz->u16HStart = HAL_GOP_PIXEL_TO_BYTE(eSrcFmt, ptGwinCfg->u16X) / MIU_BUS;
        pstGwinSz->u16VStart = ptGwinCfg->u16Y;
        pstGwinSz->u16HEnd = HAL_GOP_PIXEL_TO_BYTE(eSrcFmt, (ptGwinCfg->u16X + ptGwinCfg->u16Width)) / MIU_BUS;
        pstGwinSz->u16VEnd = ptGwinCfg->u16Y + ptGwinCfg->u16Height;
        pstGwinReg->u16HStart = 0x08;
        pstGwinReg->u16VStart = 0x0C;
        pstGwinReg->u16HEnd = 0x0A;
        pstGwinReg->u16VEnd = 0x10;
    }
    else
    {
        pstGwinSz->u16HStart = ptGwinCfg->u16X;
        pstGwinSz->u16VStart = ptGwinCfg->u16Y;
        pstGwinSz->u16HEnd = ptGwinCfg->u16X + ptGwinCfg->u16Width - 1;
        pstGwinSz->u16VEnd = ptGwinCfg->u16Y + ptGwinCfg->u16Height - 1;
        pstGwinReg->u16HStart = 0x06;
        pstGwinReg->u16VStart = 0x0A;
        pstGwinReg->u16HEnd = 0x08;
        pstGwinReg->u16VEnd = 0x0C;
    }
}

void HalGopGetClkNum(HalGopIdType_e eGopId, MS_U32 *u32clknum)
{
    HalRgnCmdqIdType_e eCmdqId;

    if (_HalGopIdTransCmdqID(eGopId, &eCmdqId))
    {
        if (eGopId == E_HAL_GOP_ID_5 && (geGopOsdFlag & E_HAL_RGN_OSD_FLAG_LDC))
        {
            *u32clknum = 2;
        }
        else if (eGopId >= E_HAL_GOP_ID_6 && eGopId <= E_HAL_GOP_ID_9)
        {
            *u32clknum = 3;
        }
        else
        {
            *u32clknum = 1;
        }
    }
    else
    {
        HALRGNERR("[GOP]%s %d: wrong GOPId\n", __FUNCTION__, 476);
        *u32clknum = 0;
    }
}

unsigned char HalGopSetClkEnable(HalGopIdType_e eGopId)
{
    HalRgnCmdqIdType_e eCmdqId = E_HAL_RGN_CMDQ_ID_NUM;
    MS_U16 u16Clk;
    MS_U32 u32ClkReg;

    _HalGopIdTransCmdqID(eGopId, &eCmdqId);
    if (eGopId >= E_HAL_GOP_ID_6 && eGopId <= E_HAL_GOP_ID_9)
    {
        return FALSE;
    }
    if (eGopId == E_HAL_GOP_ID_5)
    {
        u32ClkReg = (geGopOsdFlag & E_HAL_RGN_OSD_FLAG_LDC) ? 0x1038A6 : 0x1038C8;
    }
    else
    {
        u32ClkReg = 0x1038C8;
    }
    eCmdqId = E_HAL_RGN_CMDQ_ID_NUM;
    u16Clk = HalRgnRead2Byte(u32ClkReg);
    if (u16Clk & 0x0001)
    {
        HalRgnWrite2ByteMsk(u32ClkReg, 0x0000, 0x0001, eCmdqId);
    }
    return (u16Clk & 0x0001);
}

unsigned char HalGopSetClkDisable(HalGopIdType_e eGopId, unsigned char bEn)
{
    MS_U32 u32ClkReg;
    MS_U16 u16Clk;
    HalRgnCmdqIdType_e eCmdqId = E_HAL_RGN_CMDQ_ID_NUM;

    _HalGopIdTransCmdqID(eGopId, &eCmdqId);
    if (eGopId < E_HAL_GOP_ID_6 || eGopId > E_HAL_GOP_ID_9)
    {
        if (eGopId == E_HAL_GOP_ID_5)
        {
            u32ClkReg = (geGopOsdFlag & E_HAL_RGN_OSD_FLAG_LDC) ? 0x1038A6 : 0x1038C8;
        }
        else
        {
            u32ClkReg = 0x1038C8;
        }
        if (bEn)
        {
            u16Clk = HalRgnRead2Byte(u32ClkReg);
        }
    }
    return bEn;
}

void HalGopMiuSelect(HalGopIdType_e eGopId, MS_U32 *u32BaseAddr)
{
}

void HalGopUpdateBaseXoffset(HalGopIdType_e eGopId, HalGopGwinIdType_e eGwinId, MS_U16 u16Xoffset)
{
    MS_U32 GOP_Reg_Base;
    MS_U32 GWIN_Reg_Shift_Base;
    HalRgnCmdqIdType_e eCmdqId;

    if (eGopId != E_HAL_GOP_ID_7 && eGopId != E_HAL_GOP_ID_9)
    {
        GOP_Reg_Base = _HalGopGetGwinBaseAddr(eGopId, eGwinId);
        GWIN_Reg_Shift_Base = _HalGopGwinRegBaseShift(eGwinId);
        HALRGNDBG(HAL_RGN_DBG_LV_HAL, "[GOP]%s %d: Id:%02x, in, Xoffset=0x%x \n", __FUNCTION__, 550, eGopId, u16Xoffset);
        _HalGopIdTransCmdqID(eGopId, &eCmdqId);
        HalRgnWrite2ByteMsk(GOP_Reg_Base + GWIN_Reg_Shift_Base + 0x10, u16Xoffset << 8, 0x3F00, eCmdqId);
        _HalGopWriteDoubleBuffer(GOP_Reg_Base, eGopId, eCmdqId);
    }
    else
    {
        HALRGNERR("[GOP]%s %d: GOPId=0x%x not support\n", __FUNCTION__, 561, eGopId);
    }
}

void HalGopUpdateBase(HalGopIdType_e eGopId, HalGopGwinIdType_e eGwinId, MS_U32 u32BaseAddr)
{
    MS_U32 GOP_Reg_Base;
    MS_U32 GWIN_Reg_Shift_Base;
    MS_U16 MIU_BUS;
    MS_U32 u32TempVal;
    HalRgnCmdqIdType_e eCmdqId;

    GOP_Reg_Base = _HalGopGetGwinBaseAddr(eGopId, eGwinId);
    GWIN_Reg_Shift_Base = _HalGopGwinRegBaseShift(eGwinId);
    MIU_BUS = _HalGopGetMiuAlign(eGopId);
    HALRGNDBG(HAL_RGN_DBG_LV_REG, "[GOP]%s %d: Id:%02x, in, addr=0x%x \n", __FUNCTION__, 574, eGopId, u32BaseAddr);
    _HalGopIdTransCmdqID(eGopId, &eCmdqId);
    u32TempVal = u32BaseAddr / MIU_BUS;
    HalRgnWrite2ByteMsk(GOP_Reg_Base + GWIN_Reg_Shift_Base + 0x02, u32TempVal & 0xFFFF, 0xFFFF, eCmdqId);
    HalRgnWrite2ByteMsk(GOP_Reg_Base + GWIN_Reg_Shift_Base + 0x04, u32TempVal >> 16, 0xFFFF, eCmdqId);
    _HalGopWriteDoubleBuffer(GOP_Reg_Base, eGopId, eCmdqId);
}

void HalGopSetGwinMemPitchDirect(HalGopIdType_e eGopId, HalGopGwinIdType_e eGwinId, MS_U32 u32MemPitch)
{
    MS_U32 GOP_Reg_Base;
    MS_U32 GWIN_Reg_Shift_Base;
    MS_U16 MIU_BUS, u16Reg;
    HalRgnCmdqIdType_e eCmdqId;

    HALRGNDBG(HAL_RGN_DBG_LV_HAL, "[GOP]%s %d\n", __FUNCTION__, 592);
    GOP_Reg_Base = _HalGopGetGwinBaseAddr(eGopId, eGwinId);
    GWIN_Reg_Shift_Base = _HalGopGwinRegBaseShift(eGwinId);
    MIU_BUS = _HalGopGetMiuAlign(eGopId);
    _HalGopIdTransCmdqID(eGopId, &eCmdqId);
    u16Reg = HAL_GOP_IS_DISP_UI(eGopId) ? 0x12 : 0x0E;
    HalRgnWrite2ByteMsk(GOP_Reg_Base + GWIN_Reg_Shift_Base + u16Reg, u32MemPitch / MIU_BUS, 0x07FF, eCmdqId);
    _HalGopWriteDoubleBuffer(GOP_Reg_Base, eGopId, eCmdqId);
}

unsigned char HalGopCheckIdSupport(HalGopIdType_e eGopId)
{
    unsigned char bRet;

    bRet = (eGopId > E_HAL_GOP_ID_MAX) ? FALSE : TRUE;
    HALRGNDBG(HAL_RGN_DBG_LV_REG, "[GOP]%s %hhd\n", __FUNCTION__, bRet);
    return bRet;
}

void HalGopSetAlphaPointVal(HalGopGwinAlphaDef_e enType, HalGopGwinAlphaVal_t *tAlphaVal, u8 **p8Alpha)
{
    switch (enType)
    {
        case E_HAL_GOP_GWIN_ALPHA_DEFINE_ALPHA0:
            *p8Alpha = &tAlphaVal->u8ConstantAlpahValue;
            break;
        case E_HAL_GOP_GWIN_ALPHA_DEFINE_ALPHA1:
            *p8Alpha = &tAlphaVal->u8Argb1555Alpha1Val;
            break;
        case E_HAL_GOP_GWIN_ALPHA_DEFINE_CONST:
            *p8Alpha = &tAlphaVal->u8ConstantAlpahValue;
            break;
        default:
            break;
    }
}

void HalGopUpdateParam(HalGopIdType_e eGopId, HalGopParamConfig_t *ptParamCfg)
{
    MS_U32 GOP_Reg_Base;
    HalRgnCmdqIdType_e eCmdqId;
    MS_U16 u16Width, u16Mode;

    HALRGNDBG(HAL_RGN_DBG_LV_HAL, "[GOP]%s %d: Id:%02x, Disp:%s, Out:%s, (%d %d %d %d)\n", __FUNCTION__, 633, eGopId,
              ptParamCfg->eDisplayMode == E_HAL_GOP_DISPLAY_MODE_INTERLACE ? "INTERLACE" :
              ptParamCfg->eDisplayMode == E_HAL_GOP_DISPLAY_MODE_PROGRESS ? "PROGRESS" : "UNKNOWN",
              ptParamCfg->eOutFormat == E_HAL_GOP_OUT_FMT_RGB ? "RGB" :
              ptParamCfg->eOutFormat == E_HAL_GOP_OUT_FMT_YUV ? "YUV" : "UNKNOWIN",
              ptParamCfg->tStretchWindow.u16X, ptParamCfg->tStretchWindow.u16Y,
              ptParamCfg->tStretchWindow.u16Width, ptParamCfg->tStretchWindow.u16Height);

    GOP_Reg_Base = _HalGopGetBaseAddr(eGopId);

    _HalGopIdTransCmdqID(eGopId, &eCmdqId);

    HalRgnWrite2ByteMsk(GOP_Reg_Base, 0x0001, 0x0001, eCmdqId);
    HalRgnWrite2ByteMsk(GOP_Reg_Base, 0x0000, 0x0001, eCmdqId);

    u16Mode = _HalGopGetBindMode(eGopId, &ptParamCfg->eOutFormat);
    HalRgnWrite2ByteMsk(GOP_Reg_Base, u16Mode, 0x440A, eCmdqId);

    HalRgnWrite2ByteMsk(GOP_Reg_Base + 0x04, 0x0080, 0x00C0, eCmdqId);

    HalRgnWrite2ByteMsk(GOP_Reg_Base + 0x32, gGopDmaThd ? gGopDmaThd : 0x40, 0x00FF, eCmdqId);
    if (HAL_GOP_IS_DISP_UI(eGopId))
        HalRgnWrite2ByteMsk(GOP_Reg_Base + 0x20, 0x0501, 0x0FFF, eCmdqId);
    else
        HalRgnWrite2ByteMsk(GOP_Reg_Base + 0xE0, 0x0000, 0xC000, eCmdqId);

    u16Width = _HalGopGetStretchWidth(eGopId, ptParamCfg->tStretchWindow.u16Width);
    HalRgnWrite2ByteMsk(GOP_Reg_Base + 0x60, u16Width, 0x0FFF, eCmdqId);
    HalRgnWrite2ByteMsk(GOP_Reg_Base + 0x62, ptParamCfg->tStretchWindow.u16Height, 0x0FFF, eCmdqId);
    HalRgnWrite2ByteMsk(GOP_Reg_Base + 0x64, ptParamCfg->tStretchWindow.u16X, 0x0FFF, eCmdqId);
    HalRgnWrite2ByteMsk(GOP_Reg_Base + 0x68, ptParamCfg->tStretchWindow.u16Y, 0x0FFF, eCmdqId);

    HalRgnWrite2ByteMsk(0x113742, 0x0000, 0xFFFF, eCmdqId);

    _HalGopWriteDoubleBuffer(GOP_Reg_Base, eGopId, eCmdqId);
}

void HalGopUpdateGwinParam(HalGopIdType_e eGopId, HalGopGwinIdType_e eGwinId, HalGopGwinParamConfig_t *ptParamCfg)
{
    u32 GOP_Reg_Base;
    u16 MIU_BUS;
    u32 u32BaseAddr;
    u32 GWIN_Reg_Shift_Base;
    HalGopGwinSizeReg_t stGwinSz, stGwinReg;
    HalRgnCmdqIdType_e eCmdqId;

    HALRGNDBG(HAL_RGN_DBG_LV_HAL, "[GOP]%s %d: Id:%02x, Src:%s, (%d %d %d %d), Base:%08x Offset(%04x, %08x)\n", __FUNCTION__, 682,
              eGopId, HAL_GOP_FMT_STR(ptParamCfg->eSrcFmt),
              ptParamCfg->tDispWindow.u16X, ptParamCfg->tDispWindow.u16Y,
              ptParamCfg->tDispWindow.u16Width, ptParamCfg->tDispWindow.u16Height,
              ptParamCfg->u32BaseAddr, ptParamCfg->u16Base_XOffset, ptParamCfg->u32Base_YOffset);

    GOP_Reg_Base = _HalGopGetGwinBaseAddr(eGopId, eGwinId);
    GWIN_Reg_Shift_Base = _HalGopGwinRegBaseShift(eGwinId);
    MIU_BUS = _HalGopGetMiuAlign(eGopId);

    _HalGopGetGwinSize(eGopId, eGwinId, &ptParamCfg->tDispWindow, ptParamCfg->eSrcFmt, &stGwinSz, &stGwinReg);

    _HalGopIdTransCmdqID(eGopId, &eCmdqId);

    u32BaseAddr = ptParamCfg->u32BaseAddr / MIU_BUS;

    HalRgnWrite2ByteMsk(GOP_Reg_Base + GWIN_Reg_Shift_Base + 0x02, u32BaseAddr & 0xFFFF, 0xFFFF, eCmdqId);

    HalRgnWrite2ByteMsk(GOP_Reg_Base + GWIN_Reg_Shift_Base + 0x04, u32BaseAddr >> 16, 0x0FFF, eCmdqId);

    HalRgnWrite2ByteMsk(GOP_Reg_Base + GWIN_Reg_Shift_Base + 0x0E,
                        HAL_GOP_PIXEL_TO_BYTE(ptParamCfg->eSrcFmt, ptParamCfg->tDispWindow.u16Width) / MIU_BUS, 0x07FF, eCmdqId);

    if (eGopId != E_HAL_GOP_ID_7 && eGopId != E_HAL_GOP_ID_9)
        HalRgnWrite2ByteMsk(GOP_Reg_Base + GWIN_Reg_Shift_Base + 0x10, (ptParamCfg->u16Base_XOffset << 8) | 0x00FF, 0x3FFF, eCmdqId);
    else
        HalRgnWrite2ByteMsk(GOP_Reg_Base + GWIN_Reg_Shift_Base + 0x14, 0x00FF, 0x00FF, eCmdqId);

    HalRgnWrite2ByteMsk(GOP_Reg_Base + GWIN_Reg_Shift_Base + stGwinReg.u16HStart, stGwinSz.u16HStart, 0x0FFF, eCmdqId);
    HalRgnWrite2ByteMsk(GOP_Reg_Base + GWIN_Reg_Shift_Base + stGwinReg.u16HEnd, stGwinSz.u16HEnd, 0x0FFF, eCmdqId);
    HalRgnWrite2ByteMsk(GOP_Reg_Base + GWIN_Reg_Shift_Base + stGwinReg.u16VStart, stGwinSz.u16VStart, 0x0FFF, eCmdqId);
    HalRgnWrite2ByteMsk(GOP_Reg_Base + GWIN_Reg_Shift_Base + stGwinReg.u16VEnd, stGwinSz.u16VEnd, 0x0FFF, eCmdqId);

    _HalGopWriteDoubleBuffer(GOP_Reg_Base, eGopId, eCmdqId);
}

void HalGopSetStretchWindowSize(HalGopIdType_e eGopId, HalGopWindowType_t *ptSrcWinCfg, HalGopWindowType_t *ptDstWinCfg)
{
    MS_U32 GOP_Reg_Base;
    HalRgnCmdqIdType_e eCmdqId;
    MS_U16 u16Width;
    MS_U32 u32RatioFloor = 0, u32Init = 0;

    HALRGNDBG(HAL_RGN_DBG_LV_HAL, "[GOP]%s %d\n", __FUNCTION__, 727);
    GOP_Reg_Base = _HalGopGetBaseAddr(eGopId);
    _HalGopIdTransCmdqID(eGopId, &eCmdqId);
    u16Width = _HalGopGetStretchWidth(eGopId, ptSrcWinCfg->u16Width);

    HalRgnWrite2ByteMsk(GOP_Reg_Base + 0x60, u16Width, 0xFFFF, eCmdqId);
    HalRgnWrite2ByteMsk(GOP_Reg_Base + 0x62, ptSrcWinCfg->u16Height, 0xFFFF, eCmdqId);
    HalRgnWrite2ByteMsk(GOP_Reg_Base + 0x64, ptSrcWinCfg->u16X, 0xFFFF, eCmdqId);
    HalRgnWrite2ByteMsk(GOP_Reg_Base + 0x68, ptSrcWinCfg->u16Y, 0xFFFF, eCmdqId);

    if (HAL_GOP_IS_DISP_UI(eGopId))
    {
        if (ptSrcWinCfg->u16Width > ptDstWinCfg->u16Width || ptSrcWinCfg->u16Height > ptDstWinCfg->u16Height)
        {
            HALRGNERR("[GOP]%s %d: DISP_UI Not Support H/V scaling down\n", __FUNCTION__, 746);
            HALRGNERR("[GOP]%s %d: SrcW=%d, SrcH=%d, DstW=%d, DstH=%d\n", __FUNCTION__, 747,
                      ptSrcWinCfg->u16Width, ptSrcWinCfg->u16Height, ptDstWinCfg->u16Width, ptDstWinCfg->u16Height);
        }
        else
        {
            _HalGopCalStrWinRatio(&u32RatioFloor, &u32Init, ptSrcWinCfg->u16Width, ptDstWinCfg->u16Width);
            HALRGNDBG(HAL_RGN_DBG_LV_HAL, "[GOP]ID:%d,W:src=%d,dst=%d,ratio=0x%x,init=0x%x\n", eGopId,
                      ptSrcWinCfg->u16Width, ptDstWinCfg->u16Width, u32RatioFloor, u32Init);
            HalRgnWrite2ByteMsk(GOP_Reg_Base + 0x6A, u32RatioFloor & 0x1FFF, 0xFFFF, eCmdqId);
            HalRgnWrite2ByteMsk(GOP_Reg_Base + 0x70, u32Init & 0x1FFF, 0xFFFF, eCmdqId);

            _HalGopCalStrWinRatio(&u32RatioFloor, &u32Init, ptSrcWinCfg->u16Height, ptDstWinCfg->u16Height);
            HALRGNDBG(HAL_RGN_DBG_LV_HAL, "[GOP]ID:%d,H:src=%d,dst=%d,ratio=0x%x,init=0x%x\n", eGopId,
                      ptSrcWinCfg->u16Height, ptDstWinCfg->u16Height, u32RatioFloor, u32Init);
            HalRgnWrite2ByteMsk(GOP_Reg_Base + 0x6C, u32RatioFloor & 0x1FFF, 0xFFFF, eCmdqId);
            HalRgnWrite2ByteMsk(GOP_Reg_Base + 0x72, u32Init & 0x1FFF, 0xFFFF, eCmdqId);

            HalRgnWrite2ByteMsk(GOP_Reg_Base + 0x74, 0x0000, 0xFFFF, eCmdqId);
        }
    }

    _HalGopWriteDoubleBuffer(GOP_Reg_Base, eGopId, eCmdqId);
}

void HalGopSetGwinSize(HalGopIdType_e eGopId, HalGopGwinIdType_e eGwinId, HalGopWindowType_t *ptGwinCfg, HalGopGwinSrcFormat_e eSrcFmt)
{
    MS_U32 GOP_Reg_Base;
    MS_U32 GWIN_Reg_Shift_Base;
    HalRgnCmdqIdType_e eCmdqId;
    HalGopGwinSizeReg_t stGwinSz, stGwinReg;

    HALRGNDBG(HAL_RGN_DBG_LV_HAL, "[GOP]%s %d\n", __FUNCTION__, 781);
    GOP_Reg_Base = _HalGopGetGwinBaseAddr(eGopId, eGwinId);
    GWIN_Reg_Shift_Base = _HalGopGwinRegBaseShift(eGwinId);

    _HalGopGetGwinSize(eGopId, eGwinId, ptGwinCfg, eSrcFmt, &stGwinSz, &stGwinReg);

    _HalGopIdTransCmdqID(eGopId, &eCmdqId);
    HalRgnWrite2ByteMsk(GOP_Reg_Base + GWIN_Reg_Shift_Base + stGwinReg.u16HStart, stGwinSz.u16HStart, 0x0FFF, eCmdqId);
    HalRgnWrite2ByteMsk(GOP_Reg_Base + GWIN_Reg_Shift_Base + stGwinReg.u16HEnd, stGwinSz.u16HEnd, 0x0FFF, eCmdqId);
    HalRgnWrite2ByteMsk(GOP_Reg_Base + GWIN_Reg_Shift_Base + stGwinReg.u16VStart, stGwinSz.u16VStart, 0x0FFF, eCmdqId);
    HalRgnWrite2ByteMsk(GOP_Reg_Base + GWIN_Reg_Shift_Base + stGwinReg.u16VEnd, stGwinSz.u16VEnd, 0x0FFF, eCmdqId);

    _HalGopWriteDoubleBuffer(GOP_Reg_Base, eGopId, eCmdqId);
}

void HalGopSetGwinSrcFmt(HalGopIdType_e eGopId, HalGopGwinIdType_e eGwinId, HalGopGwinSrcFormat_e eSrcFmt)
{
    MS_U32 GOP_Reg_Base;
    MS_U32 GWIN_Reg_Shift_Base;
    HalRgnCmdqIdType_e eCmdqId;
    HalGopGwinIdType_e eGwinIdTmp;
    HalGopGwinIdType_e eGwinMax = (eGopId == E_HAL_GOP_ID_6 || eGopId == E_HAL_GOP_ID_7 || eGopId == E_HAL_GOP_ID_8) ?
                                  E_HAL_GOP_GWIN_ID_0 :
                                  (eGopId == E_HAL_GOP_ID_9) ? E_HAL_GOP_GWIN_ID_0 : E_HAL_GOP_GWIN_ID_7;
    HalGopGwinSrcFormatRealVal_e eValSrcFmt;

    HALRGNDBG(HAL_RGN_DBG_LV_HAL, "[GOP]%s %d\n", __FUNCTION__, 805);

    _HalGopIdTransCmdqID(eGopId, &eCmdqId);
    eValSrcFmt = _HalGopSrcFmtTransRealVal(eGopId, eSrcFmt);
    for (eGwinIdTmp = E_HAL_GOP_GWIN_ID_0; eGwinIdTmp <= eGwinMax; eGwinIdTmp++)
    {
        GOP_Reg_Base = _HalGopGetGwinBaseAddr(eGopId, eGwinIdTmp);
        GWIN_Reg_Shift_Base = _HalGopGwinRegBaseShift(eGwinIdTmp);
        HalRgnWrite2ByteMsk(GOP_Reg_Base + GWIN_Reg_Shift_Base, eValSrcFmt << 4, 0x00F0, eCmdqId);
    }

    _HalGopWriteDoubleBuffer(GOP_Reg_Base, eGopId, eCmdqId);
}

void HalGopSetAlphaBlending(HalGopIdType_e eGopId, HalGopGwinIdType_e eGwinId, unsigned char bConstantAlpha, u8 Alpha)
{
    MS_U32 GOP_Reg_Base;
    MS_U32 GWIN_Reg_Shift_Base;
    MS_U16 u16ATypeCon, u16ATypePix, u16ATypeMsk, u16AValReg;
    HalRgnCmdqIdType_e eCmdqId;

    HALRGNDBG(HAL_RGN_DBG_LV_HAL, "[GOP]%s %d: Id:%02x, bConstantAlpha:%d, Alpha:%x\n", __FUNCTION__, 828, eGopId, bConstantAlpha, Alpha);
    GOP_Reg_Base = _HalGopGetGwinBaseAddr(eGopId, eGwinId);
    GWIN_Reg_Shift_Base = _HalGopGwinRegBaseShift(eGwinId);
    _HalGopIdTransCmdqID(eGopId, &eCmdqId);

    if (HAL_GOP_IS_DISP_UI(eGopId))
    {
        u16ATypeCon = 0x0000;
        u16ATypePix = 0x4000;
        u16ATypeMsk = 0x4000;
        u16AValReg = 0x14;
    }
    else
    {
        u16ATypeCon = 0x0000;
        u16ATypePix = 0x0002;
        u16ATypeMsk = 0x0002;
        u16AValReg = 0x10;
    }

    HalRgnWrite2ByteMsk(GOP_Reg_Base + GWIN_Reg_Shift_Base, bConstantAlpha ? u16ATypeCon : u16ATypePix, u16ATypeMsk, eCmdqId);

    if (bConstantAlpha)
    {
        HalRgnWrite2ByteMsk(GOP_Reg_Base + GWIN_Reg_Shift_Base + u16AValReg, Alpha, 0x00FF, eCmdqId);
    }

    _HalGopWriteDoubleBuffer(GOP_Reg_Base, eGopId, eCmdqId);
}

void HalGopSetColorKey(HalGopIdType_e eGopId, HalGopColorKeyConfig_t *ptCfg, unsigned char bVYU)
{
    MS_U32 GOP_Reg_Base;
    HalRgnCmdqIdType_e eCmdqId;

    HALRGNDBG(HAL_RGN_DBG_LV_HAL, "[GOP]%s %d: Id:%02x, bEn:%d, (R=%x, G=%x, B=%x)\n", __FUNCTION__, 860, eGopId,
              ptCfg->bEn, ptCfg->u8R, ptCfg->u8G, ptCfg->u8B);

    GOP_Reg_Base = _HalGopGetBaseAddr(eGopId);
    _HalGopIdTransCmdqID(eGopId, &eCmdqId);
    if (bVYU == 0 || HAL_GOP_IS_DISP_UI(eGopId))
    {
        if (ptCfg->bEn)
        {
            HalRgnWrite2ByteMsk(GOP_Reg_Base, bVYU ? 0x0020 : 0x0800, bVYU ? 0x0020 : 0x0800, eCmdqId);
            HalRgnWrite2ByteMsk(GOP_Reg_Base + (bVYU ? 0x4C : 0x48), (ptCfg->u8G << 8) | ptCfg->u8B, 0xFFFF, eCmdqId);
            HalRgnWrite2ByteMsk(GOP_Reg_Base + (bVYU ? 0x4E : 0x4A), ptCfg->u8R, 0x00FF, eCmdqId);
        }
        else
        {
            HalRgnWrite2ByteMsk(GOP_Reg_Base, 0x0000, bVYU ? 0x0020 : 0x0800, eCmdqId);
        }

        _HalGopWriteDoubleBuffer(GOP_Reg_Base, eGopId, eCmdqId);
    }
}

void HalGopSetPaletteRiu(HalGopIdType_e eGopId, HalGopPaletteConfig_t *ptCfg)
{
    MS_U32 GOP_Reg_Base;
    HalRgnCmdqIdType_e eCmdqId;
    HalRgnCmdqIdType_e eGopBindType = E_HAL_RGN_CMDQ_ID_NUM;
    MS_U16 u16ClkSrc;

    _HalGopIdTransCmdqID(eGopId, &eCmdqId);

    GOP_Reg_Base = _HalGopGetBaseAddr(eGopId);

    HalRgnWrite2ByteMsk(GOP_Reg_Base + 0xFE, 0x0200, 0x0200, eGopBindType);

    if (ptCfg->u8Idx == 0)
    {
        if (_HalGopSetClkSrc(eGopId, &u16ClkSrc))
        {
            HalRgnWrite2ByteMsk(GOP_Reg_Base + 0x20, u16ClkSrc, 0x7800, eGopBindType);
        }
    }

    HalRgnWrite2ByteMsk(GOP_Reg_Base + 0x0A, 0x0000, 0x3000, eGopBindType);

    HalRgnWrite2ByteMsk(GOP_Reg_Base + 0x06, (ptCfg->u8G << 8) | ptCfg->u8B, 0xFFFF, eGopBindType);
    HalRgnWrite2ByteMsk(GOP_Reg_Base + 0x08, (ptCfg->u8A << 8) | ptCfg->u8R, 0xFFFF, eGopBindType);

    HalRgnWrite2ByteMsk(GOP_Reg_Base + 0x0A, ptCfg->u8Idx, 0x00FF, eGopBindType);
    if (ptCfg->u8Idx == 0)
    {
        HALRGNDBG(HAL_RGN_DBG_LV_HAL, "[GOP]%s %d\n", __FUNCTION__, 920);
    }

    HalRgnWrite2ByteMsk(GOP_Reg_Base + 0x0A, 0x0100, 0x0100, eGopBindType);
    HalRgnWrite2ByteMsk(GOP_Reg_Base + 0x0A, 0x0000, 0x0100, eGopBindType);

    HalRgnWrite2ByteMsk(GOP_Reg_Base + 0xFE, 0x0000, 0x0200, eGopBindType);
}

unsigned char HalGopCheckAlphaZeroOpaque(HalGopIdType_e eGopId, unsigned char bEn, unsigned char bConAlpha, HalGopGwinSrcFormat_e eFmt)
{
    if (HAL_GOP_IS_DISP_UI(eGopId))
    {
        if (eFmt != E_HAL_GOP_GWIN_SRC_ARGB1555 || bConAlpha)
        {
            bEn = bEn ? FALSE : TRUE;
        }
    }
    return bEn;
}

void HalGopSetAlphaInvert(HalGopIdType_e eGopId, unsigned char bInv)
{
    MS_U32 GOP_Reg_Base;
    HalRgnCmdqIdType_e eCmdqId;

    HALRGNDBG(HAL_RGN_DBG_LV_HAL, "[GOP]%s %d\n", __FUNCTION__, 950);
    GOP_Reg_Base = _HalGopGetBaseAddr(eGopId);
    _HalGopIdTransCmdqID(eGopId, &eCmdqId);
    HalRgnWrite2ByteMsk(GOP_Reg_Base, bInv ? 0x8000 : 0x0000, 0x8000, eCmdqId);

    _HalGopWriteDoubleBuffer(GOP_Reg_Base, eGopId, eCmdqId);
}

void HalGopBindOsd(HalGopIdType_e eGopId)
{
    MS_U32 GOP_Reg_Base;
    HalRgnCmdqIdType_e eCmdqId;
    MS_U16 u16Mode, u16ClkSrc;
    HalGopOutFormatType_e outFmt;

    GOP_Reg_Base = _HalGopGetBaseAddr(eGopId);
    _HalGopIdTransCmdqID(eGopId, &eCmdqId);

    u16Mode = _HalGopGetBindMode(eGopId, &outFmt);

    HalRgnWrite2ByteMsk(GOP_Reg_Base, u16Mode, 0x440A, eCmdqId);

    if (_HalGopSetClkSrc(eGopId, &u16ClkSrc))
    {
        HalRgnWrite2ByteMsk(GOP_Reg_Base + 0x20, u16ClkSrc, 0x7800, eCmdqId);
    }

    _HalGopWriteDoubleBuffer(GOP_Reg_Base, eGopId, eCmdqId);
}

void HalGopEnsureIdle(HalGopIdType_e eGopId)
{
}

void HalGopSetEnableGwin(HalGopIdType_e eGopId, HalGopGwinIdType_e eGwinId, unsigned char bEn)
{
    MS_U32 GOP_Reg_Base;
    MS_U32 GWIN_Reg_Shift_Base;
    HalRgnCmdqIdType_e eCmdqId;

    HALRGNDBG(HAL_RGN_DBG_LV_HAL, "[GOP]%s %d: Set GopId=%d GwinId=%d enable_GOP = [%d]\n", __FUNCTION__, 987, eGopId, eGwinId, bEn);
    GOP_Reg_Base = _HalGopGetGwinBaseAddr(eGopId, eGwinId);
    GWIN_Reg_Shift_Base = _HalGopGwinRegBaseShift(eGwinId);
    _HalGopIdTransCmdqID(eGopId, &eCmdqId);

    HalRgnWrite2ByteMsk(GOP_Reg_Base + GWIN_Reg_Shift_Base, bEn ? 0x0001 : 0x0000, 0x0001, eCmdqId);

    _HalGopWriteDoubleBuffer(GOP_Reg_Base, eGopId, eCmdqId);
}

void HalGopSetArgb1555Alpha(HalGopIdType_e eGopId, HalGopGwinIdType_e eGwinId, HalGopGwinArgb1555Def_e eAlphaType, u8 u8AlphaVal)
{
    MS_U32 GOP_Reg_Base;
    MS_U32 GWIN_Reg_Shift_Base;
    HalRgnCmdqIdType_e eCmdqId;

    if (eGopId != E_HAL_GOP_ID_7 && eGopId != E_HAL_GOP_ID_9)
    {
        HALRGNDBG(HAL_RGN_DBG_LV_HAL, "[GOP]%s %d: Set GopId=%d GwinId=%d, argb1555 alpha type=%d, val=%d\n", __FUNCTION__, 1005,
                  eGopId, eGwinId, eAlphaType, u8AlphaVal);
        GOP_Reg_Base = _HalGopGetGwinBaseAddr(eGopId, eGwinId);
        GWIN_Reg_Shift_Base = _HalGopGwinRegBaseShift(eGwinId);
        _HalGopIdTransCmdqID(eGopId, &eCmdqId);

        if (eAlphaType == E_HAL_GOP_GWIN_ARGB1555_DEFINE_ALPHA0)
        {
            HalRgnWrite2ByteMsk(GOP_Reg_Base + GWIN_Reg_Shift_Base + 0x10, u8AlphaVal, 0x00FF, eCmdqId);
        }
        else if (eAlphaType == E_HAL_GOP_GWIN_ARGB1555_DEFINE_ALPHA1)
        {
            HalRgnWrite2ByteMsk(GOP_Reg_Base + GWIN_Reg_Shift_Base + 0x12, u8AlphaVal, 0x00FF, eCmdqId);
        }

        _HalGopWriteDoubleBuffer(GOP_Reg_Base, eGopId, eCmdqId);
    }
    else
    {
        CamOsPrintf(KERN_DEBUG "[GOP]%s %d: GOPId=0x%x not support\n", __FUNCTION__, 1023, eGopId);
    }
}

inline void HalGopTransGopIdToType(HalGopIdType_e eGopId, void *pCfg)
{
    HalGopSrcType_e *eType = (HalGopSrcType_e *)pCfg;

    if (eGopId <= E_HAL_GOP_ID_5)
    {
        *eType = E_HAL_GOP_TYPE_SCL;
    }
    else if (eGopId >= E_HAL_GOP_ID_6 && eGopId <= E_HAL_GOP_ID_9)
    {
        *eType = E_HAL_GOP_TYPE_DISP;
    }
    else
    {
        *eType = E_HAL_GOP_TYPE_MAX;
    }
}

void HalGopSetOutputFormat(HalGopIdType_e eGopId, void *pCfg)
{
    u32 GOP_Reg_Base;
    HalRgnCmdqIdType_e eCmdqId;
    HalGopOutFormatType_e *peOutputFmt = (HalGopOutFormatType_e *)pCfg;

    HALRGNDBG(HAL_RGN_DBG_LV_HAL, "[GOP]%s %d\n", __FUNCTION__, 1050);
    GOP_Reg_Base = _HalGopGetBaseAddr(eGopId);
    _HalGopIdTransCmdqID(eGopId, &eCmdqId);

    geOutFormat[eGopId] = *peOutputFmt;
    HalRgnWrite2ByteMsk(GOP_Reg_Base, *peOutputFmt << 10, 0x0400, eCmdqId);
    _HalGopWriteDoubleBuffer(GOP_Reg_Base, eGopId, eCmdqId);
}

void HalGopInit(void)
{
    memset(gGoppfForSet, 0, sizeof(gGoppfForSet[0]) * E_HAL_QUERY_TRANSGOPIDTOTYPE);
    gGoppfForSet[E_HAL_QUERY_SETOUTPUTFORMAT] = HalGopSetOutputFormat;
    gGoppfForSet[E_HAL_QUERY_TRANSGOPIDTOTYPE] = HalGopTransGopIdToType;
}

unsigned char HalGopQuery(void *pQF)
{
    unsigned char bRet = TRUE;
    HalGopQueryFuncConfig_t *pQFunc = (HalGopQueryFuncConfig_t *)pQF;

    if (pQFunc->stInQ.enQF < E_HAL_QUERY_GOP_MAX)
    {
        pQFunc->stOutQ.pfForSet = gGoppfForSet[pQFunc->stInQ.enQF];
        pQFunc->stOutQ.pfForPatch = NULL;
    }
    if (pQFunc->stOutQ.pfForSet == NULL)
    {
        pQFunc->stOutQ.enQueryRet = E_HAL_QUERY_GOP_NOTSUPPORT;
    }
    else
    {
        pQFunc->stOutQ.enQueryRet = E_HAL_QUERY_GOP_OK;
    }
    return bRet;
}
