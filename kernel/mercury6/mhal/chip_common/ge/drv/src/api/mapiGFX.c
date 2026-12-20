#include "../../../../common/mhal_common.h"
#include "../../pub/MsDevice.h"
#include "../../inc/drv_ge_os.h"
#include "../../pub/apiGFX.h"
#include "../../pub/apiGFX_v2.h"
#include "../drv/include/drvGE.h"
#include "../../../hal/mercury6/include/halGE.h"
#include "../drv/include/drvGE_private.h"
#include "../../pub/apiGFX_private.h"
#include "cam_os_wrapper.h"

#undef inline
#define inline inline __attribute__((unused)) notrace

#ifndef TRUE
#define TRUE                            1
#endif
#ifndef FALSE
#define FALSE                           0
#endif

#define UTOPIA_STATUS_SUCCESS           0x00000000
#define UTOPIA_STATUS_FAIL              0x00000001
#define UTOPIA_STATUS_NOT_SUPPORTED     0x00000002
#define UTOPIA_STATUS_ERR_NOT_AVAIL     0x00000022

#define MODULE_GFX                      0

#define MAPI_CMD_GFX_INIT               0
#define MAPI_CMD_GFX_GET_INFO           1
#define MAPI_CMD_GFX_LINEDRAW           2
#define MAPI_CMD_GFX_RECTFILL           3
#define MAPI_CMD_GFX_BITBLT             4
#define MAPI_CMD_GFX_SET_ABL            5
#define MAPI_CMD_GFX_SET_CONFIG         6
#define MAPI_CMD_GFX_GET_CONFIG         7
#define MAPI_CMD_GFX_BITMAP             8
#define MAPI_CMD_GFX_FONT               9
#define MAPI_CMD_GFX_POWERSTATE         10
#define MAPI_CMD_GFX_CB                 11
#define MAPI_CMD_GFX_MISC               12
#define MAPI_CMD_GFX_TWOSRCBITBLT       13
#define MAPI_CMD_GFX_TLB                14
#define MAPI_CMD_GFX_GET_CAPS           15
#define MAPI_CMD_GFX_DRAW_OVAL          16
#define MAPI_CMD_GFX_TRIFILL            17
#define MAPI_CMD_GFX_SPANFILL           18
#define MAPI_CMD_GFX_ENABLE_INTERRUPT   20
#define MAPI_CMD_GFX_DISABLE_INTERRUPT  21
#define MAPI_CMD_GFX_CLEAR_INTERRUPT    22
#define MAPI_CMD_GFX_TAGID_IS_FINISH    23
#define MAPI_CMD_GFX_SUPPORT_INTERRUPT  24

#define GFX_YUV_OP1                     0
#define GFX_YUV_OP2                     1
#define GFX_YUV_OP3                     2
#define GFX_YUV_OP4                     3

#define GFXLINE_FLAG_COLOR_GRADIENT     0x01
#define GFXRECT_FLAG_COLOR_GRADIENT_X   0x01
#define GFXRECT_FLAG_COLOR_GRADIENT_Y   0x02

#define GFXDRAW_FLAG_SCALE              0x01
#define GFXDRAW_FLAG_TRAPEZOID_X        0x04
#define GFXDRAW_FLAG_TRAPEZOID_Y        0x08

#define GFXFONT_FLAG_SCALE              0x02
#define GFXFONT_FLAG_COMPACT            0x04
#define GFXFONT_FLAG_VARWIDTH           0x20
#define GFXFONT_FLAG_GAP                0x40
#define GFXFONT_FLAG_BOLD               0x80

#define GFX_SRC_COLORKEY                0x01
#define GFX_DST_COLORKEY                0x02

#define GFX_TEXTOUT_MAX_GLYPH           250

#define GFXIOCTL_SRC_FILE "/home/causer/swnas/workspace/ALL--ALKAID--ReleaseBuild/alkaid/sdk/mhal/chip_common/ge/drv/src/api/mapiGFX.c"

#define ABS(x)                          (((x) > 0) ? (x) : -(x))
#define MIN(a, b)                       (((a) < (b)) ? (a) : (b))

#define GFX_ERR(fmt, args...)           CamOsPrintf("[Utopia][GE API]: " fmt, ##args)

#define GFX_DEBUGINFO(fmt, args...)                                                 \
    if (psGFXInstPri->GFXPrivate_g_apiGFXLocal.u32dbglvl <= 1)                      \
    {                                                                               \
        GFX_ERR("%s" fmt, "[GFXDBG]", ##args);                                      \
    }

#define GFX_ERR_MSG(line, ret)          GFX_DEBUGINFO("%s %d, ERROR: %08lx\n", __FUNCTION__, line, ret)

#define GFX_CTX(psGFXInstPri)           ((psGFXInstPri)->GFXPrivate_g_apiGFXLocal.g_pGEContext)

#define SETUP_DDA(xs, ys, xe, ye, dda)                                              \
    do                                                                              \
    {                                                                               \
        uint64_t dx = (xe) - (xs);                                                  \
        uint64_t dy = (ye) - (ys);                                                  \
        uint64_t result;                                                            \
        dda.xi = xs;                                                                \
        if (dy != 0)                                                                \
        {                                                                           \
            result = dx;                                                            \
            do_div(result, dy);                                                     \
            dda.mi = result;                                                        \
            result = dx;                                                            \
            dda.mf = 2 * do_div(result, dy);                                        \
            dda.xf = -dy;                                                           \
            dda._2dy = 2 * dy;                                                      \
            if (dda.mf < 0)                                                         \
            {                                                                       \
                dda.mf += dda._2dy;                                                 \
                dda.mi--;                                                           \
            }                                                                       \
        }                                                                           \
        else                                                                        \
        {                                                                           \
            dda.mi = 0;                                                             \
            dda.mf = 0;                                                             \
            dda.xf = 0;                                                             \
            dda._2dy = 0;                                                           \
        }                                                                           \
    } while (0)

#define INC_DDA(dda)                                                                \
    do                                                                              \
    {                                                                               \
        dda.xi += dda.mi;                                                           \
        dda.xf += dda.mf;                                                           \
        if (dda.xf > 0)                                                             \
        {                                                                           \
            dda.xi++;                                                               \
            dda.xf -= dda._2dy;                                                     \
        }                                                                           \
    } while (0)

typedef struct
{
    int xi;
    int xf;
    int mi;
    int mf;
    int _2dy;
} DDA;

static void _API_GE_ENTRY(GE_Context *pGECtx);
static MS_U16 _API_GE_RETURN(GE_Context *pGECtx, MS_U16 ret);
static inline MS_S32 MapRet(GFX_Result eGFXResoult);
static inline MS_U32 MApi_GFX_MapStrSCKType(MS_U32 gfxOP, MS_U32 *geOP);
static inline MS_U32 MApi_GFX_MapYUVOp(MS_U32 OpType, MS_U32 gfxOp, MS_U32 *geOP);
static inline MS_U32 MApi_GFX_MapACmp(MS_U32 gfxACmp, MS_U32 *geACmp);
static MS_U32 MApi_GFX_MapBLDCOEF(MS_U32 gfxCOEF, MS_U32 *geCOEF);
static MS_U32 MApi_GFX_MapABLCOEF(MS_U32 gfxABL, MS_U32 *geABL);
static MS_U32 MApi_GFX_MapROP2(MS_U32 gfxROP, MS_U32 *geROP);
static MS_U32 MApi_GFX_MapCKOP(MS_U32 gfxCKOP, MS_U32 *geCKOP);
static MS_U32 GFX_RectBltFlags(void *pInstance);
static inline MS_U32 MApi_GFX_MapVCMQSZ(MS_U32 gfxOP, MS_U32 *geOP);
static inline MS_U32 MApi_GFX_MapDFBBldFlag(MS_U16 gfxBldFlag, MS_U16 *geBldFlag);
static inline MS_U32 MApi_GFX_MapDFBBldOP(GFX_DFBBldOP gfxBldOP, GE_DFBBldOP *geBldOP);
static inline MS_BOOL GFX_CheckInClipWindow(MS_U16 u16X1, MS_U16 u16Y1, MS_U16 u16X2, MS_U16 u16Y2);
inline void GFX_ConvertRGB2DBFmt(GFX_Buffer_Format Fmt, MS_U32 *colorinfo, MS_U16 *low, MS_U16 *high);
inline void GFX_ConvertRGB2PCFmt(GFX_Buffer_Format Fmt, MS_U32 *colorinfo, MS_U16 *low, MS_U16 *high);
GFX_Result MApi_GFX_GetBufferInfo_U02(void *pInstance, PGFX_BufferInfo srcbufInfo, PGFX_BufferInfo dstbufInfo);
GFX_Result MApi_GFX_GetClip_U02(void *pInstance, GFX_Point *v0, GFX_Point *v1);
GFX_Result MApi_GFX_GetGECaps_U02(void *pInstance, EN_GFX_CAPS eCapType, MS_U32 *pRet, MS_U32 ret_size);
GFX_Result MApi_GFX_GetDBGInfo_U02(void *pInstance, GFX_DbgInfo *dbg);
GFX_Result MApi_GFX_DrawLine_U02(void *pInstance, GFX_DrawLineInfo *pline);
GFX_Result MApi_GFX_RectFill_U02(void *pInstance, GFX_RectFillInfo *pfillblock);
GFX_Result MApi_GFX_TriFill_U02(void *pInstance, GFX_TriFillInfo *pfillblock);
MS_BOOL clip_rectangle(GFX_Block clip, GFX_Block *dstBlock);
GFX_Result MApi_GFX_SpanFill_U02(void *pInstance, GFX_SpanFillInfo *pfillblock);
GFX_Result MApi_GFX_BitBlt_U02(void *pInstance, GFX_DrawRect *drawbuf, MS_U32 drawflag, GFX_ScaleInfo *ScaleInfo);
GFX_Result MApi_GFX_BitbltByTwoSourceBuffer_U02(void *pInstance, PGFX_BufferInfo dstbufInfo, GFX_DrawTwoSourceRect *pdrawbuf, MS_U32 drawflag);
GFX_Result MApi_GFX_SetSrcColorKey_U02(void *pInstance, MS_BOOL enable, GFX_ColorKeyMode opMode, GFX_Buffer_Format fmt, void *ps_color, void *pe_color);
GFX_Result MApi_GFX_SetDstColorKey_U02(void *pInstance, MS_BOOL enable, GFX_ColorKeyMode opMode, GFX_Buffer_Format fmt, void *ps_color, void *pe_color);
GFX_Result MApi_GFX_SetROP2_U02(void *pInstance, MS_BOOL enable, GFX_ROP2_Op eRopMode);
GFX_Result MApi_GFX_SetIntensity_U02(void *pInstance, MS_U32 id, GFX_Buffer_Format fmt, MS_U32 *pColor);
GFX_Result MApi_GFX_SetDFBBldOP_U02(void *pInstance, GFX_DFBBldOP gfxSrcBldOP, GFX_DFBBldOP gfxDstBldOP);
GFX_Result MApi_GFX_SetDFBBldConstColor_U02(void *pInstance, GFX_RgbColor gfxRgbColor);
GFX_Result MApi_GFX_SetDFBBldFlags_U02(void *pInstance, MS_U16 u16DFBBldFlags);
GFX_Result MApi_GFX_SetClip_U02(void *pInstance, GFX_Point *v0, GFX_Point *v1);
GFX_Result MApi_GFX_SetPaletteOpt_U02(void *pInstance, GFX_PaletteEntry *pPalArray, MS_U16 u32PalStart, MS_U16 u32PalEnd);
GFX_Result MApi_GFX_SetVCmdBuffer_U02(void *pInstance, MS_PHY PhyAddr, GFX_VcmqBufSize enBufSize);
GFX_Result MApi_GFX_EnableAlphaBlending_U02(void *pInstance, MS_BOOL enable);
GFX_Result MApi_GFX_SetAlpha_U02(void *pInstance, MS_BOOL enable, GFX_BlendCoef coef, GFX_AlphaSrcFrom db_abl, MS_U8 abl_const);
GFX_Result MApi_GFX_DrawBitmap_U02(void *pInstance, GFX_BufferInfo srcbufinfo, GFX_DrawBmpInfo *pbmpfmt);
static inline GFX_Result GFX_TextOutEx(void *pInstance, MS_S32 fhandle, MS_U8 *pindex, MS_U32 strwidth, GFX_TextOutInfo *pfmt, GFX_FontInfo *pFonttable);
GFX_Result MApi_GFX_TextOut_U02(void *pInstance, MS_S32 fhandle, MS_U8 *pindex, MS_U32 strwidth, GFX_TextOutInfo *pfmt, GFX_FontInfo *pFonttable);
GFX_Result MApi_GFX_CharacterOut_U02(void *pInstance, GFX_CharInfo *pChar, GFX_TextOutInfo *pfmt);
GFX_Result MApi_GFX_ClearFrameBufferByWord_U02(void *pInstance, MS_PHY StrAddr, MS_U32 length, MS_U32 ClearValue);
GFX_Result MApi_GFX_ClearFrameBuffer_U02(void *pInstance, MS_PHY StrAddr, MS_U32 length, MS_U8 ClearValue);
GFX_Result MApi_GFX_SetAlphaCmp_U02(void *pInstance, MS_BOOL enable, GFX_ACmpOp eMode);
GFX_Result MApi_GFX_Set_Line_Pattern_U02(void *pInstance, MS_BOOL enable, MS_U8 linePattern, MS_U8 repeatFactor);
GFX_Result MApi_GFX_BeginDraw_U02(void *pInstance);
GFX_Result MApi_GFX_EndDraw_U02(void *pInstance);
void MApi_GFX_SetDbgLevel_U02(void *pInstance, MS_U32 level);
GFX_Result MApi_GFX_GetHK_U02(void *pInstance, MS_BOOL *bIsHK);
GFX_Result MApi_GFX_SetHK_U02(void *pInstance, MS_BOOL bIsHK);
GFX_Result MApi_GFX_DrawOval_U02(void *pInstance, GFX_OvalFillInfo *pOval);
GFX_Result MApi_GFX_SetDC_CSC_FMT_U02(void *pInstance, GFX_YUV_Rgb2Yuv mode, GFX_YUV_OutRange yuv_out_range, GFX_YUV_InRange uv_in_range, GFX_YUV_422 srcfmt, GFX_YUV_422 dstfmt);
GFX_Result MApi_GFX_SetStrBltSckType_U02(void *pInstance, GFX_StretchCKType type, GFX_RgbColor *color);
GFX_Result MApi_GFX_SetAlpha_ARGB1555_U02(void *pInstance, MS_U8 coef);
GFX_Result MApi_GFX_GetAlpha_ARGB1555_U02(void *pInstance, MS_U8 *coef);
GFX_Result MApi_GFX_SetAlphaThr_ARGB1555_U02(void *pInstance, MS_U8 coef);
GFX_Result MApi_GFX_GetAlphaThr_ARGB1555_U02(void *pInstance, MS_U8 *coef);
static MS_BOOL GFX_SetFireInfo(void *pInstance, GFX_FireInfo *pFireInfo);
MS_U16 Ioctl_GFX_Init(void *pInstance, void *pArgs);
MS_U16 Ioctl_GFX_GetCaps(void *pInstance, void *pArgs);
MS_U16 Ioctl_GFX_GetInfo(void *pInstance, void *pArgs);
MS_S32 Ioctl_GFX_LineDraw(void *pInstance, void *pArgs);
MS_S32 Ioctl_GFX_RectFill(void *pInstance, void *pArgs);
MS_S32 Ioctl_GFX_TriFill(void *pInstance, void *pArgs);
MS_S32 Ioctl_GFX_SpanFill(void *pInstance, void *pArgs);
MS_S32 Ioctl_GFX_BitBlt(void *pInstance, void *pArgs);
MS_S32 Ioctl_GFX_TwoSrcBitBlt(void *pInstance, void *pArgs);
MS_S32 Ioctl_GFX_SetABL(void *pInstance, void *pArgs);
MS_S32 Ioctl_GFX_SetConfig(void *pInstance, void *pArgs);
MS_U16 Ioctl_GFX_GetConfig(void *pInstance, void *pArgs);
MS_S32 Ioctl_GFX_Bitmap(void *pInstance, void *pArgs);
MS_S32 Ioctl_GFX_Font(void *pInstance, void *pArgs);
MS_S32 Ioctl_GFX_PowerState(void *pInstance, void *pArgs);
MS_S32 Ioctl_GFX_CB(void *pInstance, void *pArgs);
MS_S32 Ioctl_GFX_MISC(void *pInstance, void *pArgs);
MS_S32 Ioctl_GFX_TLB(void *pInstance, void *pArgs);
MS_S32 Ioctl_GFX_DrawOval(void *pInstance, void *pArgs);
inline MS_U32 GFXStr(MS_U32 u32PowerState, void *pModule);
void GFXRegisterToUtopia(FUtopiaOpen ModuleType);
MS_U32 GFXOpen(void **ppInstance, const void *const pAttribute);
MS_S32 Ioctl_GFX_EnableInterrupt(void *pInstance, void *pArgs);
MS_S32 Ioctl_GFX_ClearInterrupt(void *pInstance, void *pArgs);
MS_S32 Ioctl_GFX_DisableInterrupt(void *pInstance, void *pArgs);
MS_S32 Ioctl_GFX_TagIsFinish(void *pInstance, void *pArgs);
MS_S32 Ioctl_GFX_SupportInterrupt(void *pInstance, void *pArgs);
void Ioctl_GFX_GetIrqNum(void *pInstance, MS_U32 *u32IrqNum);
MS_U32 GFXIoctl(void *pInstance, MS_U32 u32Cmd, void *pArgs);
MS_U32 GFXClose(void *pInstance);

static MS_U32 u32CheckMutexCnt;

static void _API_GE_ENTRY(GE_Context *pGECtx)
{
    GE_Get_Resource(pGECtx, TRUE);
    if (u32CheckMutexCnt != 0)
    {
        GFX_ERR("\033[0;31m [%s][%d] Entry not zero!!!! u32CheckMutexCnt=%tu \033[m;\n", __FUNCTION__, 216, u32CheckMutexCnt);
    }
    u32CheckMutexCnt++;
}

static MS_U16 _API_GE_RETURN(GE_Context *pGECtx, MS_U16 ret)
{
    u32CheckMutexCnt--;
    if (u32CheckMutexCnt != 0)
    {
        GFX_ERR("\033[0;31m [%s][%d] Entry/Return Not pair!!!!! u32CheckMutexCnt=%td \033[m;\n", __FUNCTION__, 221, u32CheckMutexCnt);
    }
    GE_Free_Resource(pGECtx, TRUE);

    return ret;
}

static inline MS_S32 MapRet(GFX_Result eGFXResoult)
{
    MS_U32 u32Ret = UTOPIA_STATUS_FAIL;

    switch (eGFXResoult)
    {
        case GFX_SUCCESS:
            u32Ret = UTOPIA_STATUS_SUCCESS;
            break;
        case GFX_NON_ALIGN_ADDRESS:
        case GFX_NON_ALIGN_PITCH:
        case GFX_INVALID_PARAMETERS:
        case GFX_DRV_NOT_SUPPORT:
            u32Ret = UTOPIA_STATUS_NOT_SUPPORTED;
            break;
        default:
            u32Ret = UTOPIA_STATUS_FAIL;
            break;
    }

    return u32Ret;
}

static inline MS_U32 MApi_GFX_MapStrSCKType(MS_U32 gfxOP, MS_U32 *geOP)
{
    switch (gfxOP)
    {
        case GFX_DONOTHING:
            *geOP = E_GE_DONOTHING;
            break;
        case GFX_NEAREST:
            *geOP = E_GE_NEAREST;
            break;
        case GFX_REPLACE_KEY_2_CUS:
            *geOP = E_GE_REPLACE_KEY_2_CUS;
            break;
        default:
            return GFX_INVALID_PARAMETERS;
    }

    return GFX_SUCCESS;
}

static inline MS_U32 MApi_GFX_MapYUVOp(MS_U32 OpType, MS_U32 gfxOp, MS_U32 *geOP)
{
    switch (OpType)
    {
        case GFX_YUV_OP1:
            switch (gfxOp)
            {
                case GFX_YUV_RGB2YUV_PC:
                    *geOP = E_GE_YUV_RGB2YUV_PC;
                    break;
                case GFX_YUV_RGB2YUV_255:
                    *geOP = E_GE_YUV_RGB2YUV_255;
                    break;
                default:
                    return GFX_INVALID_PARAMETERS;
            }
            break;
        case GFX_YUV_OP2:
            switch (gfxOp)
            {
                case GFX_YUV_OUT_255:
                    *geOP = E_GE_YUV_OUT_255;
                    break;
                case GFX_YUV_OUT_PC:
                    *geOP = E_GE_YUV_OUT_PC;
                    break;
                default:
                    return GFX_INVALID_PARAMETERS;
            }
            break;
        case GFX_YUV_OP3:
            switch (gfxOp)
            {
                case GFX_YUV_IN_255:
                    *geOP = E_GE_YUV_IN_255;
                    break;
                case GFX_YUV_IN_127:
                    *geOP = E_GE_YUV_IN_127;
                    break;
                default:
                    return GFX_INVALID_PARAMETERS;
            }
            break;
        case GFX_YUV_OP4:
            switch (gfxOp)
            {
                case GFX_YUV_YVYU:
                    *geOP = E_GE_YUV_YVYU;
                    break;
                case GFX_YUV_YUYV:
                    *geOP = E_GE_YUV_YUYV;
                    break;
                case GFX_YUV_VYUY:
                    *geOP = E_GE_YUV_VYUY;
                    break;
                case GFX_YUV_UYVY:
                    *geOP = E_GE_YUV_UYVY;
                    break;
                default:
                    return GFX_INVALID_PARAMETERS;
            }
            break;
        default:
            return GFX_INVALID_PARAMETERS;
    }

    return GFX_SUCCESS;
}

static inline MS_U32 MApi_GFX_MapACmp(MS_U32 gfxACmp, MS_U32 *geACmp)
{
    switch (gfxACmp)
    {
        case GFX_ACMP_OP_MAX:
            *geACmp = E_GE_ACMP_OP_MAX;
            break;
        case GFX_GE_ACMP_OP_MIN:
            *geACmp = E_GE_ACMP_OP_MIN;
            break;
        default:
            return GFX_INVALID_PARAMETERS;
    }

    return GFX_SUCCESS;
}

static MS_U32 MApi_GFX_MapBLDCOEF(MS_U32 gfxCOEF, MS_U32 *geCOEF)
{
    switch (gfxCOEF)
    {
        case COEF_ONE:
            *geCOEF = E_GE_BLEND_ONE;
            break;
        case COEF_CONST:
            *geCOEF = E_GE_BLEND_CONST;
            break;
        case COEF_ASRC:
            *geCOEF = E_GE_BLEND_ASRC;
            break;
        case COEF_ADST:
            *geCOEF = E_GE_BLEND_ADST;
            break;
        case COEF_ZERO:
            *geCOEF = E_GE_BLEND_ZERO;
            break;
        case COEF_1_CONST:
            *geCOEF = E_GE_BLEND_CONST_INV;
            break;
        case COEF_1_ASRC:
            *geCOEF = E_GE_BLEND_ASRC_INV;
            break;
        case COEF_1_ADST:
            *geCOEF = E_GE_BLEND_ADST_INV;
            break;
        case COEF_ROP8_ALPHA:
            *geCOEF = E_GE_BLEND_ROP8_ALPHA;
            break;
        case COEF_ROP8_SRCOVER:
            *geCOEF = E_GE_BLEND_ROP8_SRCOVER;
            break;
        case COEF_ROP8_DSTOVER:
            *geCOEF = E_GE_BLEND_ROP8_DSTOVER;
            break;
        case COEF_CONST_SRC:
            *geCOEF = E_GE_BLEND_ALPHA_ADST;
            break;
        case COEF_1_CONST_SRC:
            *geCOEF = E_GE_BLEND_INV_CONST;
            break;
        case COEF_SRC_ATOP_DST:
            *geCOEF = E_GE_BLEND_SRC_ATOP_DST;
            break;
        case COEF_DST_ATOP_SRC:
            *geCOEF = E_GE_BLEND_DST_ATOP_SRC;
            break;
        case COEF_SRC_XOR_DST:
            *geCOEF = E_GE_BLEND_SRC_XOR_DST;
            break;
        default:
            return GFX_INVALID_PARAMETERS;
    }

    return GFX_SUCCESS;
}

static MS_U32 MApi_GFX_MapABLCOEF(MS_U32 gfxABL, MS_U32 *geABL)
{
    switch (gfxABL)
    {
        case ABL_FROM_CONST:
            *geABL = E_GE_ALPHA_CONST;
            break;
        case ABL_FROM_ASRC:
            *geABL = E_GE_ALPHA_ASRC;
            break;
        case ABL_FROM_ADST:
            *geABL = E_GE_ALPHA_ADST;
            break;
        case ABL_FROM_ROP8_SRC:
            *geABL = E_GE_ALPHA_ROP8_SRC;
            break;
        case ABL_FROM_ROP8_IN:
            *geABL = E_GE_ALPHA_ROP8_IN;
            break;
        case ABL_FROM_ROP8_DSTOUT:
            *geABL = E_GE_ALPHA_ROP8_DSTOUT;
            break;
        case ABL_FROM_ROP8_SRCOUT:
            *geABL = E_GE_ALPHA_ROP8_SRCOUT;
            break;
        case ABL_FROM_ROP8_OVER:
            *geABL = E_GE_ALPHA_ROP8_OVER;
            break;
        case ABL_FROM_ROP8_INV_CONST:
            *geABL = E_GE_ALPHA_ROP8_INV_CONST;
            break;
        case ABL_FROM_ROP8_INV_ASRC:
            *geABL = E_GE_ALPHA_ROP8_INV_ASRC;
            break;
        case ABL_FROM_ROP8_INV_ADST:
            *geABL = E_GE_ALPHA_ROP8_INV_ADST;
            break;
        case ABL_FROM_ROP8_SRC_ATOP_DST:
            *geABL = E_GE_ALPHA_ROP8_SRC_ATOP_DST;
            break;
        case ABL_FROM_ROP8_DST_ATOP_SRC:
            *geABL = E_GE_ALPHA_ROP8_DST_ATOP_SRC;
            break;
        case ABL_FROM_ROP8_SRC_XOR_DST:
            *geABL = E_GE_ALPHA_ROP8_SRC_XOR_DST;
            break;
        case ABL_FROM_ROP8_INV_SRC_ATOP_DST:
            *geABL = E_GE_ALPHA_ROP8_INV_SRC_ATOP_DST;
            break;
        case ABL_FROM_ROP8_INV_DST_ATOP_SRC:
            *geABL = E_GE_ALPHA_ROP8_INV_DST_ATOP_SRC;
            break;
        default:
            return GFX_INVALID_PARAMETERS;
    }

    return GFX_SUCCESS;
}

static MS_U32 MApi_GFX_MapROP2(MS_U32 gfxROP, MS_U32 *geROP)
{
    switch (gfxROP)
    {
        case ROP2_OP_ZERO:
            *geROP = E_GE_ROP2_ZERO;
            break;
        case ROP2_OP_NOT_PS_OR_PD:
            *geROP = E_GE_ROP2_NOT_PS_OR_PD;
            break;
        case ROP2_OP_NS_AND_PD:
            *geROP = E_GE_ROP2_NS_AND_PD;
            break;
        case ROP2_OP_NS:
            *geROP = E_GE_ROP2_NS;
            break;
        case ROP2_OP_PS_AND_ND:
            *geROP = E_GE_ROP2_PS_AND_ND;
            break;
        case ROP2_OP_ND:
            *geROP = E_GE_ROP2_ND;
            break;
        case ROP2_OP_PS_XOR_PD:
            *geROP = E_GE_ROP2_PS_XOR_PD;
            break;
        case ROP2_OP_NOT_PS_AND_PD:
            *geROP = E_GE_ROP2_NOT_PS_AND_PD;
            break;
        case ROP2_OP_PS_AND_PD:
            *geROP = E_GE_ROP2_PS_AND_PD;
            break;
        case ROP2_OP_NOT_PS_XOR_PD:
            *geROP = E_GE_ROP2_NOT_PS_XOR_PD;
            break;
        case ROP2_OP_PD:
            *geROP = E_GE_ROP2_PD;
            break;
        case ROP2_OP_NS_OR_PD:
            *geROP = E_GE_ROP2_NS_OR_PD;
            break;
        case ROP2_OP_PS:
            *geROP = E_GE_ROP2_PS;
            break;
        case ROP2_OP_PS_OR_ND:
            *geROP = E_GE_ROP2_PS_OR_ND;
            break;
        case ROP2_OP_PD_OR_PS:
            *geROP = E_GE_ROP2_PD_OR_PS;
            break;
        case ROP2_OP_ONE:
            *geROP = E_GE_ROP2_ONE;
            break;
        default:
            return GFX_INVALID_PARAMETERS;
    }

    return GFX_SUCCESS;
}

static MS_U32 MApi_GFX_MapCKOP(MS_U32 gfxCKOP, MS_U32 *geCKOP)
{
    switch (gfxCKOP)
    {
        case CK_OP_EQUAL:
            *geCKOP = E_GE_CK_EQ;
            break;
        case CK_OP_NOT_EQUAL:
            *geCKOP = E_GE_CK_NE;
            break;
        case AK_OP_EQUAL:
            *geCKOP = E_GE_ALPHA_EQ;
            break;
        case AK_OP_NOT_EQUAL:
            *geCKOP = E_GE_ALPHA_NE;
            break;
        case ACK_OP_EQUAL:
            *geCKOP = E_GE_CAK_EQ;
            break;
        case ACK_OP_NOT_EQUAL:
            *geCKOP = E_GE_CAK_NE;
            break;
        default:
            return GFX_INVALID_PARAMETERS;
    }

    return GFX_SUCCESS;
}

static MS_U32 GFX_RectBltFlags(void *pInstance)
{
    MS_U32 flags = 0;
    GFX_INSTANT_PRIVATE *psGFXInstPri = NULL;
    UtopiaInstanceGetPrivate(pInstance, (void **)&psGFXInstPri);

    if (psGFXInstPri->GFXPrivate_g_apiGFXLocal._bItalic)
    {
        flags |= E_GE_FLAG_BLT_ITALIC;
    }
    if (psGFXInstPri->GFXPrivate_g_apiGFXLocal._bMirrorH)
    {
        flags |= E_GE_FLAG_BLT_MIRROR_H;
    }
    if (psGFXInstPri->GFXPrivate_g_apiGFXLocal._bMirrorV)
    {
        flags |= E_GE_FLAG_BLT_MIRROR_V;
    }
    if (psGFXInstPri->GFXPrivate_g_apiGFXLocal._bDstMirrorH)
    {
        flags |= E_GE_FLAG_BLT_DST_MIRROR_H;
    }
    if (psGFXInstPri->GFXPrivate_g_apiGFXLocal._bDstMirrorV)
    {
        flags |= E_GE_FLAG_BLT_DST_MIRROR_V;
    }

    switch (psGFXInstPri->GFXPrivate_g_apiGFXLocal._angle)
    {
        case GEROTATE_90:
            flags |= E_GE_FLAG_BLT_ROTATE_90;
            break;
        case GEROTATE_180:
            flags |= E_GE_FLAG_BLT_ROTATE_180;
            break;
        case GEROTATE_270:
            flags |= E_GE_FLAG_BLT_ROTATE_270;
            break;
        default:
            break;
    }

    if (psGFXInstPri->GFXPrivate_g_apiGFXLocal._bNearest)
    {
        flags |= E_GE_FLAG_STRETCH_NEAREST;
    }

    return flags;
}

static inline MS_U32 MApi_GFX_MapVCMQSZ(MS_U32 gfxOP, MS_U32 *geOP)
{
    switch (gfxOP)
    {
        case GFX_VCMD_4K:
            *geOP = E_GE_VCMD_4K;
            break;
        case GFX_VCMD_8K:
            *geOP = E_GE_VCMD_8K;
            break;
        case GFX_VCMD_16K:
            *geOP = E_GE_VCMD_16K;
            break;
        case GFX_VCMD_32K:
            *geOP = E_GE_VCMD_32K;
            break;
        case GFX_VCMD_64K:
            *geOP = E_GE_VCMD_64K;
            break;
        case GFX_VCMD_128K:
            *geOP = E_GE_VCMD_128K;
            break;
        case GFX_VCMD_256K:
            *geOP = E_GE_VCMD_256K;
            break;
        case GFX_VCMD_512K:
            *geOP = E_GE_VCMD_512K;
            break;
        case GFX_VCMD_1024K:
            *geOP = E_GE_VCMD_1024K;
            break;
        default:
            return GFX_INVALID_PARAMETERS;
    }

    return GFX_SUCCESS;
}

static inline MS_U32 MApi_GFX_MapDFBBldFlag(MS_U16 gfxBldFlag, MS_U16 *geBldFlag)
{
    *geBldFlag = gfxBldFlag;

    return GFX_SUCCESS;
}

static inline MS_U32 MApi_GFX_MapDFBBldOP(GFX_DFBBldOP gfxBldOP, GE_DFBBldOP *geBldOP)
{
    *geBldOP = (GE_DFBBldOP)gfxBldOP;

    return GFX_SUCCESS;
}

static inline MS_BOOL GFX_CheckInClipWindow(MS_U16 u16X1, MS_U16 u16Y1, MS_U16 u16X2, MS_U16 u16Y2)
{
    return TRUE;
}

inline void GFX_ConvertRGB2DBFmt(GFX_Buffer_Format Fmt, MS_U32 *colorinfo, MS_U16 *low, MS_U16 *high)
{
    GFX_RgbColor *color = NULL;
    GFX_BlinkData *blinkData = NULL;

    if ((colorinfo == NULL) || (low == NULL) || (high == NULL))
    {
        GFX_ERR("Convert RGB2DB FAIL\n");
        return;
    }

    if ((Fmt == GFX_FMT_1ABFGBG12355) || (Fmt == GFX_FMT_FABAFGBG2266))
    {
        blinkData = (GFX_BlinkData *)colorinfo;
    }
    else
    {
        color = (GFX_RgbColor *)colorinfo;
    }

    switch (Fmt)
    {
        case GFX_FMT_RGB565:
            *low = ((color->b & 0xf8) + (color->b >> 5)) | (((color->g & 0xfc) + (color->g >> 6)) << 8);
            *high = ((color->r & 0xf8) + (color->r >> 5)) | (color->a << 8);
            break;
        case GFX_FMT_RGBA5551:
            if (color->a)
            {
                *low = ((color->b & 0xf8) + (color->b >> 5)) | (0xff << 8);
            }
            else
            {
                *low = ((color->b & 0xf8) + (color->b >> 5));
            }
            *high = ((color->g & 0xf8) + (color->g >> 5)) | (((color->r & 0xf8) + (color->r >> 5)) << 8);
            break;
        case GFX_FMT_ARGB1555:
            *low = ((color->b & 0xf8) + (color->b >> 5)) | (((color->g & 0xf8) + (color->g >> 5)) << 8);
            if (color->a)
            {
                *high = ((color->r & 0xf8) + (color->r >> 5)) | (0xff << 8);
            }
            else
            {
                *high = ((color->r & 0xf8) + (color->r >> 5));
            }
            break;
        case GFX_FMT_RGBA4444:
            *low = ((color->a & 0xf0) + (color->a >> 4)) | (((color->b & 0xf0) + (color->b >> 4)) << 8);
            *high = ((color->g & 0xf0) + (color->g >> 4)) | (((color->r & 0xf0) + (color->r >> 4)) << 8);
            break;
        case GFX_FMT_ARGB4444:
            *low = ((color->b & 0xf0) + (color->b >> 4)) | (((color->g & 0xf0) + (color->g >> 4)) << 8);
            *high = ((color->r & 0xf0) + (color->r >> 4)) | (((color->a & 0xf0) + (color->a >> 4)) << 8);
            break;
        case GFX_FMT_ABGR8888:
            *low = (color->g << 8) | color->r;
            *high = (color->a << 8) | color->b;
            break;
        case GFX_FMT_I8:
            *low = (color->b << 8) | color->b;
            *high = (color->b << 8) | color->b;
            break;
        case GFX_FMT_1ABFGBG12355:
            *low = (0x1 << 15) | ((blinkData->ctrl_flag & 0x1f) << 10) | ((blinkData->foreground & 0x1f) << 5)
                   | (blinkData->background & 0x1f);
            *high = (0x1 << 15) | ((blinkData->ctrl_flag & 0x1f) << 10) | ((blinkData->foreground & 0x1f) << 5)
                    | (blinkData->background & 0x1f);
            break;
        case GFX_FMT_FABAFGBG2266:
            *low = (blinkData->Bits3.Fa << 14) | (blinkData->Bits3.Ba << 12) | ((blinkData->foreground & 0x3f) << 6)
                   | (blinkData->background & 0x3f);
            *high = *low;
            break;
        default:
            *low = (color->g << 8) | color->b;
            *high = (color->a << 8) | color->r;
            break;
    }
}

inline void GFX_ConvertRGB2PCFmt(GFX_Buffer_Format Fmt, MS_U32 *colorinfo, MS_U16 *low, MS_U16 *high)
{
    GFX_RgbColor *color = NULL;
    GFX_BlinkData *blinkData = NULL;

    if ((colorinfo == NULL) || (low == NULL) || (high == NULL))
    {
        GFX_ERR("Convert RGB2DB FAIL\n");
        return;
    }

    if ((Fmt == GFX_FMT_1ABFGBG12355) || (Fmt == GFX_FMT_FABAFGBG2266))
    {
        blinkData = (GFX_BlinkData *)colorinfo;
    }
    else
    {
        color = (GFX_RgbColor *)colorinfo;
    }

    switch (Fmt)
    {
        case GFX_FMT_RGB565:
            *low = ((color->b & 0xf8) + (color->b >> 5)) | (((color->g & 0xfc) + (color->g >> 6)) << 8);
            *high = ((color->r & 0xf8) + (color->r >> 5)) | (color->a << 8);
            break;
        case GFX_FMT_RGBA5551:
            if (color->a)
            {
                *low = ((color->b & 0xf8) + (color->b >> 5)) | (0xff << 8);
            }
            else
            {
                *low = ((color->b & 0xf8) + (color->b >> 5));
            }
            *high = ((color->g & 0xf8) + (color->g >> 5)) | (((color->r & 0xf8) + (color->r >> 5)) << 8);
            break;
        case GFX_FMT_ARGB1555:
            *low = ((color->b & 0xf8) + (color->b >> 5)) | (((color->g & 0xf8) + (color->g >> 5)) << 8);
            if (color->a)
            {
                *high = ((color->r & 0xf8) + (color->r >> 5)) | (0xff << 8);
            }
            else
            {
                *high = ((color->r & 0xf8) + (color->r >> 5));
            }
            break;
        case GFX_FMT_RGBA4444:
            *low = ((color->a & 0xf0) + (color->a >> 4)) | (((color->b & 0xf0) + (color->b >> 4)) << 8);
            *high = ((color->g & 0xf0) + (color->g >> 4)) | (((color->r & 0xf0) + (color->r >> 4)) << 8);
            break;
        case GFX_FMT_ARGB4444:
            *low = ((color->b & 0xf0) + (color->b >> 4)) | (((color->g & 0xf0) + (color->g >> 4)) << 8);
            *high = ((color->r & 0xf0) + (color->r >> 4)) | (((color->a & 0xf0) + (color->a >> 4)) << 8);
            break;
        case GFX_FMT_ABGR8888:
            *low = (color->g << 8) | color->r;
            *high = (color->a << 8) | color->b;
            break;
        case GFX_FMT_I8:
            *low = (color->b << 8) | color->b;
            *high = (color->b << 8) | color->b;
            break;
        case GFX_FMT_1ABFGBG12355:
            *low = ((blinkData->foreground & 0x1f) << 11) | ((blinkData->background & 0x1f) << 3);
            *high = (0x1 << 15) | (blinkData->Bits.Alpha << 6) | (blinkData->Bits.Blink << 3);
            break;
        case GFX_FMT_FABAFGBG2266:
            *low = ((blinkData->foreground & 0x3f) << 10) | ((blinkData->background & 0x3f) << 2);
            *high = (blinkData->Bits3.Fa << 14) | (blinkData->Bits3.Ba << 6);
            break;
        default:
            *low = (color->g << 8) | color->b;
            *high = (color->a << 8) | color->r;
            break;
    }
}

GFX_Result MApi_GFX_GetBufferInfo_U02(void *pInstance, PGFX_BufferInfo srcbufInfo, PGFX_BufferInfo dstbufInfo)
{
    GE_BufInfo bufinfo;
    GE_Result ret;
    GFX_INSTANT_PRIVATE *psGFXInstPri = NULL;
    UtopiaInstanceGetPrivate(pInstance, (void **)&psGFXInstPri);

    ret = MDrv_GE_GetBufferInfo(GFX_CTX(psGFXInstPri), &bufinfo);
    srcbufInfo->u32ColorFmt = (GFX_Buffer_Format)bufinfo.srcfmt;
    srcbufInfo->u32Pitch = bufinfo.srcpit;
    srcbufInfo->u32Addr = bufinfo.srcaddr;

    dstbufInfo->u32ColorFmt = (GFX_Buffer_Format)bufinfo.dstfmt;
    dstbufInfo->u32Pitch = bufinfo.dstpit;
    dstbufInfo->u32Addr = bufinfo.dstaddr;

    return (GFX_Result)ret;
}

GFX_Result MApi_GFX_GetClip_U02(void *pInstance, GFX_Point *v0, GFX_Point *v1)
{
    GE_Rect rect;
    GFX_INSTANT_PRIVATE *psGFXInstPri = NULL;
    UtopiaInstanceGetPrivate(pInstance, (void **)&psGFXInstPri);

    MDrv_GE_GetClipWindow(GFX_CTX(psGFXInstPri), &rect);
    v0->x = rect.x;
    v0->y = rect.y;
    v1->x = rect.x + rect.width - 1;
    v1->y = v0->y + rect.height - 1;

    return GFX_SUCCESS;
}

GFX_Result MApi_GFX_GetGECaps_U02(void *pInstance, EN_GFX_CAPS eCapType, MS_U32 *pRet, MS_U32 ret_size)
{
    GFX_INSTANT_PRIVATE *psGFXInstPri = NULL;
    UtopiaInstanceGetPrivate(pInstance, (void **)&psGFXInstPri);

    switch (eCapType)
    {
        case E_GFX_CAP_MULTI_PIXEL:
        {
            GFX_CapMultiPixelInfo *pMultiPixelInfo;

            if (ret_size != sizeof(GFX_CapMultiPixelInfo))
            {
                GFX_ERR("[%s] ERROR, invalid input structure size :%td on GFX_CapMultiPixelInfo\n", __FUNCTION__, ret_size);
                return GFX_INVALID_PARAMETERS;
            }
            pMultiPixelInfo = (GFX_CapMultiPixelInfo *)pRet;
            pMultiPixelInfo->bSupportMultiPixel = psGFXInstPri->GFXPrivate_g_apiGFXLocal.pGeChipProperty->bSupportMultiPixel;
            pMultiPixelInfo->WordUnit = psGFXInstPri->GFXPrivate_g_apiGFXLocal.pGeChipProperty->WordUnit;
            break;
        }
        case E_GFX_CAP_BLT_DOWN_SCALE:
        {
            GFX_BLT_DownScaleInfo *pBltDownScaleInfo;

            if (ret_size != sizeof(GFX_BLT_DownScaleInfo))
            {
                GFX_ERR("[%s] ERROR, invalid input structure size :%td on GFX_BLT_DownScaleInfo\n", __FUNCTION__, ret_size);
                return GFX_INVALID_PARAMETERS;
            }
            pBltDownScaleInfo = (GFX_BLT_DownScaleInfo *)pRet;
            pBltDownScaleInfo->bFullRangeSupport = psGFXInstPri->GFXPrivate_g_apiGFXLocal.pGeChipProperty->BltDownScaleCaps.bFullRangeSupport;
            pBltDownScaleInfo->u8RangeMax = psGFXInstPri->GFXPrivate_g_apiGFXLocal.pGeChipProperty->BltDownScaleCaps.u8RangeMax;
            pBltDownScaleInfo->u8RangeMin = psGFXInstPri->GFXPrivate_g_apiGFXLocal.pGeChipProperty->BltDownScaleCaps.u8RangeMin;
            pBltDownScaleInfo->u8ContinuousRangeMin = psGFXInstPri->GFXPrivate_g_apiGFXLocal.pGeChipProperty->BltDownScaleCaps.u8ContinuousRangeMin;
            break;
        }
        case E_GFX_CAP_DFB_BLENDING:
        {
            MS_U16 *pU16SupportedBldFlags;

            if (ret_size != sizeof(MS_U16))
            {
                GFX_ERR("[%s] ERROR, invalid input structure size :%td on GFX_CAP_DFB_BLENDING\n", __FUNCTION__, ret_size);
                return GFX_INVALID_PARAMETERS;
            }
            pU16SupportedBldFlags = (MS_U16 *)pRet;
            MDrv_GE_QueryDFBBldCaps(GFX_CTX(psGFXInstPri), pU16SupportedBldFlags);
            break;
        }
        case E_GFX_CAP_ALIGN:
        {
            GFX_FmtAlignCapsInfo *pAlignCapsInfo = (GFX_FmtAlignCapsInfo *)pRet;
            GE_FmtCaps caps;

            memset(&caps, 0, sizeof(GE_FmtCaps));
            MDrv_GE_GetFmtCaps(GFX_CTX(psGFXInstPri), (GE_BufFmt)pAlignCapsInfo->u32ColorFmt, (GE_BufType)pAlignCapsInfo->eBufferType, &caps);

            switch (pAlignCapsInfo->eFmtCapsType)
            {
                case E_GFX_FMT_CAP_NONE:
                    pAlignCapsInfo->u8BaseAlign = caps.u8BaseAlign;
                    pAlignCapsInfo->u8PitchAlign = caps.u8PitchAlign;
                    break;
                case E_GFX_FMT_CAP_MULTI_PIXEL:
                    pAlignCapsInfo->u8BaseAlign = caps.u8Non1pAlign;
                    pAlignCapsInfo->u8PitchAlign = caps.u8Non1pAlign;
                    if (psGFXInstPri->GFXPrivate_g_apiGFXLocal.pGeChipProperty->bSupportMultiPixel == FALSE)
                    {
                        GFX_ERR("[%s] not support multi-pixel mode\n", __FUNCTION__);
                        return GFX_INVALID_PARAMETERS;
                    }
                    break;
                default:
                    GFX_ERR("[%s] not support GFX format capability case: %d\n", __FUNCTION__, pAlignCapsInfo->eFmtCapsType);
                    break;
            }
            break;
        }
        case E_GFX_CAP_TLB:
        {
            MS_BOOL *bSupportTLB;

            if (ret_size != sizeof(MS_BOOL))
            {
                GFX_ERR("[%s] ERROR, invalid input structure size :%td on MS_BOOL\n", __FUNCTION__, ret_size);
                return GFX_INVALID_PARAMETERS;
            }
            bSupportTLB = (MS_BOOL *)pRet;
            *bSupportTLB = psGFXInstPri->GFXPrivate_g_apiGFXLocal.pGeChipProperty->bSupportTLBMode;
            break;
        }
        default:
            GFX_ERR("[%s]not support GFX capability case: %d\n", __FUNCTION__, eCapType);
            return GFX_INVALID_PARAMETERS;
    }

    return GFX_SUCCESS;
}

GFX_Result MApi_GFX_GetDBGInfo_U02(void *pInstance, GFX_DbgInfo *dbg)
{
    GE_DbgInfo tGEDBG;
    GFX_INSTANT_PRIVATE *psGFXInstPri = NULL;
    UtopiaInstanceGetPrivate(pInstance, (void **)&psGFXInstPri);

    memset(&tGEDBG, 0, sizeof(GE_DbgInfo));

    MDrv_GE_GetInfo(GFX_CTX(psGFXInstPri), &tGEDBG);

    memcpy(dbg, &tGEDBG, sizeof(GFX_DbgInfo));

    return GFX_SUCCESS;
}

GFX_Result MApi_GFX_DrawLine_U02(void *pInstance, GFX_DrawLineInfo *pline)
{
    GFX_RgbColor color_s, color_e;
    MS_U32 u32data;
    MS_U16 u16Color0 = 0, u16Color1 = 0;
    GE_Point v0, v1;
    MS_U32 color, color2;
    MS_U32 flags = 0;
    GFX_INSTANT_PRIVATE *psGFXInstPri = NULL;
    UtopiaInstanceGetPrivate(pInstance, (void **)&psGFXInstPri);

    v0.x = pline->x1;
    v0.y = pline->y1;
    color_s = pline->colorRange.color_s;
    memcpy(&u32data, &color_s, sizeof(MS_U32));
    GFX_ConvertRGB2PCFmt(pline->fmt, &u32data, &u16Color0, &u16Color1);
    color = (u16Color1 << 16) | u16Color0;

    v1.x = pline->x2;
    v1.y = pline->y2;
    color_e = pline->colorRange.color_e;
    memcpy(&u32data, &color_e, sizeof(MS_U32));
    GFX_ConvertRGB2PCFmt(pline->fmt, &u32data, &u16Color0, &u16Color1);
    color2 = (u16Color1 << 16) | u16Color0;

    if (pline->flag & GFXLINE_FLAG_COLOR_GRADIENT)
    {
        flags |= E_GE_FLAG_LINE_GRADIENT;
    }

    return (GFX_Result)MDrv_GE_DrawLine(GFX_CTX(psGFXInstPri), &v0, &v1, color, color2, flags, pline->width);
}

GFX_Result MApi_GFX_RectFill_U02(void *pInstance, GFX_RectFillInfo *pfillblock)
{
    GFX_RgbColor color_s, color_e;
    MS_U16 u16Color0, u16Color1;
    GFX_BlinkData blinkData;
    GE_Rect rect;
    MS_U32 color, color2;
    MS_U32 flags = 0;
    GFX_INSTANT_PRIVATE *psGFXInstPri = NULL;
    UtopiaInstanceGetPrivate(pInstance, (void **)&psGFXInstPri);

    rect.x = pfillblock->dstBlock.x;
    rect.y = pfillblock->dstBlock.y;
    rect.width = pfillblock->dstBlock.width;
    rect.height = pfillblock->dstBlock.height;

    color_s = pfillblock->colorRange.color_s;
    memcpy(&color, &color_s, sizeof(MS_U32));
    if ((pfillblock->fmt == GFX_FMT_1ABFGBG12355) || (pfillblock->fmt == GFX_FMT_FABAFGBG2266))
    {
        if (pfillblock->fmt == GFX_FMT_1ABFGBG12355)
        {
            memcpy(&blinkData, &color_s, sizeof(GFX_BlinkData));
            u16Color0 = ((blinkData.foreground & 0x1f) << 11) | ((blinkData.background & 0x1f) << 3);
            u16Color1 = (0xff << 8) | (blinkData.Bits.Blink << 3)
                        | (blinkData.Bits.Alpha << 6);
        }
        else
        {
            memcpy(&blinkData, &color_s, sizeof(GFX_BlinkData));
            u16Color0 = ((blinkData.foreground & 0x3f) << 10) | ((blinkData.background & 0x3f) << 2);
            u16Color1 = (blinkData.Bits3.Ba << 6)
                        | (blinkData.Bits3.Fa << 14);
        }
        color = (u16Color1 << 16) | u16Color0;
    }

    color_e = pfillblock->colorRange.color_e;
    memcpy(&color2, &color_e, sizeof(MS_U32));
    if ((pfillblock->fmt == GFX_FMT_1ABFGBG12355) || (pfillblock->fmt == GFX_FMT_FABAFGBG2266))
    {
        if (pfillblock->fmt == GFX_FMT_1ABFGBG12355)
        {
            memcpy(&blinkData, &color_e, sizeof(GFX_BlinkData));
            u16Color0 = ((blinkData.foreground & 0x1f) << 11) | ((blinkData.background & 0x1f) << 3);
            u16Color1 = (0xff << 8) | (blinkData.Bits.Blink << 3)
                        | (blinkData.Bits.Alpha << 6);
        }
        else
        {
            memcpy(&blinkData, &color_e, sizeof(GFX_BlinkData));
            u16Color0 = ((blinkData.foreground & 0x3f) << 10) | ((blinkData.background & 0x3f) << 2);
            u16Color1 = (blinkData.Bits3.Ba << 6)
                        | (blinkData.Bits3.Fa << 14);
        }
        color2 = (u16Color1 << 16) | u16Color0;
    }

    if (pfillblock->flag & GFXRECT_FLAG_COLOR_GRADIENT_X)
    {
        flags |= E_GE_FLAG_RECT_GRADIENT_X;
    }
    if (pfillblock->flag & GFXRECT_FLAG_COLOR_GRADIENT_Y)
    {
        flags |= E_GE_FLAG_RECT_GRADIENT_Y;
    }

    return (GFX_Result)MDrv_GE_FillRect(GFX_CTX(psGFXInstPri), &rect, color, color2, flags);
}

GFX_Result MApi_GFX_TriFill_U02(void *pInstance, GFX_TriFillInfo *pfillblock)
{
    int y, yend;
    DDA dda0, dda1;
    int clip_x0 = 0, clip_x1 = 0, clip_y0 = 0, clip_y1 = 0;
    MS_BOOL bClip = FALSE;
    GFX_RectFillInfo rectInfo;

    if ((pfillblock->clip_box.width != 0) && (pfillblock->clip_box.height != 0))
    {
        bClip = TRUE;
        clip_x0 = pfillblock->clip_box.x;
        clip_x1 = pfillblock->clip_box.x + pfillblock->clip_box.width;
        clip_y0 = pfillblock->clip_box.y;
        clip_y1 = pfillblock->clip_box.y + pfillblock->clip_box.height;
    }

    rectInfo.fmt = pfillblock->fmt;
    rectInfo.colorRange.color_s = pfillblock->colorRange.color_s;
    rectInfo.colorRange.color_e = pfillblock->colorRange.color_e;
    rectInfo.flag = pfillblock->flag;

    y = pfillblock->tri.y0;
    yend = pfillblock->tri.y2;

    if (bClip && (yend > clip_y1))
    {
        yend = clip_y1;
    }

    SETUP_DDA(pfillblock->tri.x0, pfillblock->tri.y0, pfillblock->tri.x2, pfillblock->tri.y2, dda0);
    SETUP_DDA(pfillblock->tri.x0, pfillblock->tri.y0, pfillblock->tri.x1, pfillblock->tri.y1, dda1);

    while (y <= yend)
    {
        if (y == pfillblock->tri.y1)
        {
            if (pfillblock->tri.y1 == pfillblock->tri.y2)
            {
                return GFX_SUCCESS;
            }
            SETUP_DDA(pfillblock->tri.x1, pfillblock->tri.y1, pfillblock->tri.x2, pfillblock->tri.y2, dda1);
        }

        rectInfo.dstBlock.width = ABS(dda0.xi - dda1.xi);
        rectInfo.dstBlock.x = MIN(dda0.xi, dda1.xi);

        if (bClip && (clip_x1 < rectInfo.dstBlock.x + rectInfo.dstBlock.width))
        {
            rectInfo.dstBlock.width = clip_x1 - rectInfo.dstBlock.x + 1;
        }

        if (rectInfo.dstBlock.width > 0)
        {
            if (bClip && (clip_x0 > rectInfo.dstBlock.x))
            {
                rectInfo.dstBlock.width -= (clip_x0 - rectInfo.dstBlock.x);
                rectInfo.dstBlock.x = clip_x0;
            }
            rectInfo.dstBlock.y = y;
            rectInfo.dstBlock.height = 1;

            if (rectInfo.dstBlock.width > 0)
            {
                if ((bClip == FALSE) || (rectInfo.dstBlock.y >= clip_y0))
                {
                    MApi_GFX_RectFill_U02(pInstance, &rectInfo);
                }
            }
        }

        INC_DDA(dda0);
        INC_DDA(dda1);

        y++;
    }

    return GFX_SUCCESS;
}

MS_BOOL clip_rectangle(GFX_Block clip, GFX_Block *dstBlock)
{
    if ((clip.x >= dstBlock->x + dstBlock->width) || (dstBlock->x > clip.x + clip.width)
        || (clip.y >= dstBlock->y + dstBlock->height) || (dstBlock->y > clip.y + clip.height))
    {
        return FALSE;
    }

    if (dstBlock->x < clip.x)
    {
        dstBlock->width -= (clip.x - dstBlock->x);
        dstBlock->x = clip.x;
    }

    if (dstBlock->y < clip.y)
    {
        dstBlock->height -= (clip.y - dstBlock->y);
        dstBlock->y = clip.y;
    }

    if ((clip.x + clip.width) < (dstBlock->x + dstBlock->width - 1))
    {
        dstBlock->width = clip.x + clip.width - dstBlock->x + 1;
    }

    if ((clip.y + clip.height) < (dstBlock->y + dstBlock->height - 1))
    {
        dstBlock->height = clip.y + clip.height - dstBlock->y + 1;
    }

    return TRUE;
}

GFX_Result MApi_GFX_SpanFill_U02(void *pInstance, GFX_SpanFillInfo *pfillblock)
{
    GFX_RectFillInfo rectInfo;
    MS_BOOL bClip = FALSE;
    int i;

    rectInfo.fmt = pfillblock->fmt;
    rectInfo.colorRange.color_s = pfillblock->colorRange.color_s;
    rectInfo.colorRange.color_e = pfillblock->colorRange.color_e;
    rectInfo.flag = pfillblock->flag;

    if ((pfillblock->clip_box.width != 0) && (pfillblock->clip_box.height != 0))
    {
        bClip = TRUE;
    }

    for (i = 0; i < pfillblock->span.num_spans; i++)
    {
        rectInfo.dstBlock.x = pfillblock->span.spans[i].x;
        rectInfo.dstBlock.y = pfillblock->span.y + i;
        rectInfo.dstBlock.width = pfillblock->span.spans[i].w;
        rectInfo.dstBlock.height = 1;

        if (bClip && !clip_rectangle(pfillblock->clip_box, &rectInfo.dstBlock))
        {
            continue;
        }

        MApi_GFX_RectFill_U02(pInstance, &rectInfo);
    }

    return GFX_SUCCESS;
}

GFX_Result MApi_GFX_BitBlt_U02(void *pInstance, GFX_DrawRect *drawbuf, MS_U32 drawflag, GFX_ScaleInfo *ScaleInfo)
{
    union
    {
        GFX_Block drawbufblk;
        GE_Rect blk;
        GE_DstBitBltType dstblk;
        GFX_Trapezoid dsttrapeblk;
    } sBltSrcBlk, sBltDstBlk;
    GE_ScaleInfo gecaleInfo;
    MS_U32 flags = 0;
    GFX_INSTANT_PRIVATE *psGFXInstPri = NULL;
    UtopiaInstanceGetPrivate(pInstance, (void **)&psGFXInstPri);

    if (drawflag & GFXDRAW_FLAG_SCALE)
    {
        flags |= E_GE_FLAG_BLT_STRETCH;
    }

    if (drawflag & GFXDRAW_FLAG_TRAPEZOID_X)
    {
        flags |= E_GE_FLAG_TRAPEZOID_X;
    }

    if (drawflag & GFXDRAW_FLAG_TRAPEZOID_Y)
    {
        flags |= E_GE_FLAG_TRAPEZOID_Y;
    }

    flags |= GFX_RectBltFlags(pInstance);

    if ((ScaleInfo != NULL) && (ScaleInfo->u32DeltaX != 0) && (ScaleInfo->u32DeltaY != 0))
    {
        gecaleInfo.init_x = ScaleInfo->u32InitDelatX;
        gecaleInfo.init_y = ScaleInfo->u32InitDelatY;
        gecaleInfo.x = ScaleInfo->u32DeltaX;
        gecaleInfo.y = ScaleInfo->u32DeltaY;

        flags |= E_GE_FLAG_BYPASS_STBCOEF;
    }

    if ((flags & (E_GE_FLAG_BLT_STRETCH | E_GE_FLAG_BLT_ITALIC | E_GE_FLAG_BLT_MIRROR_H | E_GE_FLAG_BLT_MIRROR_V
                  | E_GE_FLAG_BLT_ROTATE_90 | E_GE_FLAG_BLT_ROTATE_180 | E_GE_FLAG_BLT_ROTATE_270))
        == 0)
    {
        flags |= E_GE_FLAG_BLT_OVERLAP;
    }

    sBltSrcBlk.drawbufblk = drawbuf->srcblk;
    sBltDstBlk.dsttrapeblk = drawbuf->dsttrapeblk;

    return (GFX_Result)MDrv_GE_BitBltEX(GFX_CTX(psGFXInstPri), &sBltSrcBlk.blk, &sBltDstBlk.dstblk, flags,
                                        (ScaleInfo == NULL) ? NULL : &gecaleInfo);
}

GFX_Result MApi_GFX_BitbltByTwoSourceBuffer_U02(void *pInstance, PGFX_BufferInfo dstbufInfo, GFX_DrawTwoSourceRect *pdrawbuf, MS_U32 drawflag)
{
    GE_Rect bitbltSrc0Rect;
    GE_Rect bitbltSrc1Rect;
    GE_Rect bitbltDestRect;
    MS_U32 flags = 0;
    GFX_INSTANT_PRIVATE *psGFXInstPri = NULL;
    UtopiaInstanceGetPrivate(pInstance, (void **)&psGFXInstPri);

    if ((dstbufInfo == NULL) || (pdrawbuf == NULL))
    {
        return GFX_INVALID_PARAMETERS;
    }

    if (drawflag & GFXDRAW_FLAG_SCALE)
    {
        if ((pdrawbuf->srcblk0.width != pdrawbuf->dstblk.width) && (pdrawbuf->srcblk0.height != pdrawbuf->dstblk.height))
        {
            flags |= E_GE_FLAG_BLT_STRETCH;
        }
    }

    if (drawflag & GFXDRAW_FLAG_TRAPEZOID_X)
    {
        flags |= E_GE_FLAG_TRAPEZOID_X;
    }

    if (drawflag & GFXDRAW_FLAG_TRAPEZOID_Y)
    {
        flags |= E_GE_FLAG_TRAPEZOID_Y;
    }

    flags |= GFX_RectBltFlags(pInstance);

    if ((flags & (E_GE_FLAG_BLT_STRETCH | E_GE_FLAG_BLT_ITALIC | E_GE_FLAG_BLT_MIRROR_H | E_GE_FLAG_BLT_MIRROR_V
                  | E_GE_FLAG_BLT_ROTATE_90 | E_GE_FLAG_BLT_ROTATE_180 | E_GE_FLAG_BLT_ROTATE_270))
        == 0)
    {
        flags |= E_GE_FLAG_BLT_OVERLAP;
    }

    bitbltSrc0Rect.x = pdrawbuf->srcblk0.x;
    bitbltSrc0Rect.y = pdrawbuf->srcblk0.y;
    bitbltSrc0Rect.width = pdrawbuf->srcblk0.width;
    bitbltSrc0Rect.height = pdrawbuf->srcblk0.height;
    bitbltSrc1Rect.x = pdrawbuf->srcblk1.x;
    bitbltSrc1Rect.y = pdrawbuf->srcblk1.y;
    bitbltSrc1Rect.width = pdrawbuf->dstblk.width;
    bitbltSrc1Rect.height = pdrawbuf->dstblk.height;
    bitbltDestRect.x = pdrawbuf->dstblk.x;
    bitbltDestRect.y = pdrawbuf->dstblk.y;
    bitbltDestRect.width = pdrawbuf->dstblk.width;
    bitbltDestRect.height = pdrawbuf->dstblk.height;

    return (GFX_Result)MDrv_GE_BitBltByTwoSourceBuffer(GFX_CTX(psGFXInstPri), (GE_BufFmt)dstbufInfo->u32ColorFmt,
                                                       &bitbltSrc0Rect, &bitbltSrc1Rect, &bitbltDestRect, dstbufInfo->u32Addr,
                                                       dstbufInfo->u32Pitch, flags, NULL);
}

GFX_Result MApi_GFX_SetSrcColorKey_U02(void *pInstance, MS_BOOL enable, GFX_ColorKeyMode opMode, GFX_Buffer_Format fmt, void *ps_color, void *pe_color)
{
    MS_U32 ck_low, ck_high, u32op1 = 0, ret;
    MS_U16 u16Color0 = 0, u16Color1 = 0;
    GFX_INSTANT_PRIVATE *psGFXInstPri = NULL;
    UtopiaInstanceGetPrivate(pInstance, (void **)&psGFXInstPri);

    GFX_ConvertRGB2DBFmt(fmt, (MS_U32 *)ps_color, &u16Color0, &u16Color1);
    ck_low = (u16Color1 << 16) | u16Color0;
    GFX_ConvertRGB2DBFmt(fmt, (MS_U32 *)pe_color, &u16Color0, &u16Color1);
    ck_high = (u16Color1 << 16) | u16Color0;

    ret = MApi_GFX_MapCKOP(opMode, &u32op1);
    if (ret != GFX_SUCCESS)
    {
        GFX_ERR_MSG(1476, ret);
    }

    return (GFX_Result)MDrv_GE_SetSrcColorKey(GFX_CTX(psGFXInstPri), enable, (GE_CKOp)u32op1, ck_low, ck_high);
}

GFX_Result MApi_GFX_SetDstColorKey_U02(void *pInstance, MS_BOOL enable, GFX_ColorKeyMode opMode, GFX_Buffer_Format fmt, void *ps_color, void *pe_color)
{
    MS_U32 ck_low, ck_high, u32op1 = 0, ret;
    MS_U16 u16Color0 = 0, u16Color1 = 0;
    GFX_INSTANT_PRIVATE *psGFXInstPri = NULL;
    UtopiaInstanceGetPrivate(pInstance, (void **)&psGFXInstPri);

    GFX_ConvertRGB2DBFmt(fmt, (MS_U32 *)ps_color, &u16Color0, &u16Color1);
    ck_low = (u16Color1 << 16) | u16Color0;
    GFX_ConvertRGB2DBFmt(fmt, (MS_U32 *)pe_color, &u16Color0, &u16Color1);
    ck_high = (u16Color1 << 16) | u16Color0;

    ret = MApi_GFX_MapCKOP(opMode, &u32op1);
    if (ret != GFX_SUCCESS)
    {
        GFX_ERR_MSG(1501, ret);
    }

    return (GFX_Result)MDrv_GE_SetDstColorKey(GFX_CTX(psGFXInstPri), enable, (GE_CKOp)u32op1, ck_low, ck_high);
}

GFX_Result MApi_GFX_SetROP2_U02(void *pInstance, MS_BOOL enable, GFX_ROP2_Op eRopMode)
{
    MS_U32 u32ROPmode = 0, ret;
    GFX_INSTANT_PRIVATE *psGFXInstPri = NULL;
    UtopiaInstanceGetPrivate(pInstance, (void **)&psGFXInstPri);

    ret = MApi_GFX_MapROP2(eRopMode, &u32ROPmode);
    if (ret != GFX_SUCCESS)
    {
        GFX_ERR_MSG(1515, ret);
    }

    return (GFX_Result)MDrv_GE_SetROP2(GFX_CTX(psGFXInstPri), enable, (GE_Rop2)u32ROPmode);
}

GFX_Result MApi_GFX_SetIntensity_U02(void *pInstance, MS_U32 id, GFX_Buffer_Format fmt, MS_U32 *pColor)
{
    MS_U16 u16Color0 = 0, u16Color1 = 0;
    GFX_INSTANT_PRIVATE *psGFXInstPri = NULL;
    UtopiaInstanceGetPrivate(pInstance, (void **)&psGFXInstPri);

    GFX_ConvertRGB2DBFmt(fmt, pColor, &u16Color0, &u16Color1);

    return (GFX_Result)MDrv_GE_SetIntensity(GFX_CTX(psGFXInstPri), id, (u16Color1 << 16) | u16Color0);
}

GFX_Result MApi_GFX_SetDFBBldOP_U02(void *pInstance, GFX_DFBBldOP gfxSrcBldOP, GFX_DFBBldOP gfxDstBldOP)
{
    GE_DFBBldOP geSrcBldOP, geDstBldOP;
    GFX_Result u32Ret;
    GFX_INSTANT_PRIVATE *psGFXInstPri = NULL;
    UtopiaInstanceGetPrivate(pInstance, (void **)&psGFXInstPri);

    u32Ret = MApi_GFX_MapDFBBldOP(gfxSrcBldOP, &geSrcBldOP);
    if (u32Ret != GFX_SUCCESS)
    {
        GFX_ERR_MSG(1539, u32Ret);
        return u32Ret;
    }

    u32Ret = MApi_GFX_MapDFBBldOP(gfxDstBldOP, &geDstBldOP);
    if (u32Ret != GFX_SUCCESS)
    {
        GFX_ERR_MSG(1542, u32Ret);
        return u32Ret;
    }

    return (GFX_Result)MDrv_GE_SetDFBBldOP(GFX_CTX(psGFXInstPri), geSrcBldOP, geDstBldOP);
}

GFX_Result MApi_GFX_SetDFBBldConstColor_U02(void *pInstance, GFX_RgbColor gfxRgbColor)
{
    GE_RgbColor geRgbColor;
    GFX_INSTANT_PRIVATE *psGFXInstPri = NULL;
    UtopiaInstanceGetPrivate(pInstance, (void **)&psGFXInstPri);

    geRgbColor.a = gfxRgbColor.a;
    geRgbColor.r = gfxRgbColor.r;
    geRgbColor.g = gfxRgbColor.g;
    geRgbColor.b = gfxRgbColor.b;

    return (GFX_Result)MDrv_GE_SetDFBBldConstColor(GFX_CTX(psGFXInstPri), geRgbColor);
}

GFX_Result MApi_GFX_SetDFBBldFlags_U02(void *pInstance, MS_U16 u16DFBBldFlags)
{
    MS_U16 u16DrvDFBBldFlags;
    GFX_Result u32Ret;
    GFX_INSTANT_PRIVATE *psGFXInstPri = NULL;
    UtopiaInstanceGetPrivate(pInstance, (void **)&psGFXInstPri);

    u32Ret = MApi_GFX_MapDFBBldFlag(u16DFBBldFlags, &u16DrvDFBBldFlags);
    if (u32Ret != GFX_SUCCESS)
    {
        GFX_ERR_MSG(1571, u32Ret);
        return u32Ret;
    }

    return (GFX_Result)MDrv_GE_SetDFBBldFlags(GFX_CTX(psGFXInstPri), u16DrvDFBBldFlags);
}

GFX_Result MApi_GFX_SetClip_U02(void *pInstance, GFX_Point *v0, GFX_Point *v1)
{
    GE_Rect rect;
    GFX_INSTANT_PRIVATE *psGFXInstPri = NULL;
    UtopiaInstanceGetPrivate(pInstance, (void **)&psGFXInstPri);

    rect.x = v0->x;
    rect.y = v0->y;
    rect.width = v1->x - v0->x + 1;
    rect.height = v1->y - v0->y + 1;

    return (GFX_Result)MDrv_GE_SetClipWindow(GFX_CTX(psGFXInstPri), &rect);
}

GFX_Result MApi_GFX_SetPaletteOpt_U02(void *pInstance, GFX_PaletteEntry *pPalArray, MS_U16 u32PalStart, MS_U16 u32PalEnd)
{
    MS_U16 i;
    MS_U16 j = 0;
    MS_U32 u32data;
    GFX_INSTANT_PRIVATE *psGFXInstPri = NULL;
    UtopiaInstanceGetPrivate(pInstance, (void **)&psGFXInstPri);

    for (i = u32PalStart; i <= u32PalEnd; i++)
    {
        u32data = ((MS_U32 *)pPalArray)[j];
        MDrv_GE_SetPalette(GFX_CTX(psGFXInstPri), i, 1, &u32data);
        j++;
    }

    return GFX_SUCCESS;
}

GFX_Result MApi_GFX_SetVCmdBuffer_U02(void *pInstance, MS_PHY PhyAddr, GFX_VcmqBufSize enBufSize)
{
    MS_U32 u32op1 = 0, ret;
    GFX_INSTANT_PRIVATE *psGFXInstPri = NULL;
    UtopiaInstanceGetPrivate(pInstance, (void **)&psGFXInstPri);

    ret = MApi_GFX_MapVCMQSZ(enBufSize, &u32op1);
    if (ret != GFX_SUCCESS)
    {
        GFX_ERR_MSG(1629, ret);
    }

    ret = MDrv_GE_SetVCmdBuffer(GFX_CTX(psGFXInstPri), PhyAddr, (GE_VcmqBufSize)u32op1);

    if (ret == E_GE_OK)
    {
        return GFX_SUCCESS;
    }
    else
    {
        return GFX_FAIL;
    }
}

GFX_Result MApi_GFX_EnableAlphaBlending_U02(void *pInstance, MS_BOOL enable)
{
    GFX_INSTANT_PRIVATE *psGFXInstPri = NULL;
    UtopiaInstanceGetPrivate(pInstance, (void **)&psGFXInstPri);

    return (GFX_Result)MDrv_GE_SetAlphaBlend(GFX_CTX(psGFXInstPri), enable,
                                             (GE_BlendOp)psGFXInstPri->GFXPrivate_g_apiGFXLocal.pABLInfo.eBldCoef);
}

GFX_Result MApi_GFX_SetAlpha_U02(void *pInstance, MS_BOOL enable, GFX_BlendCoef coef, GFX_AlphaSrcFrom db_abl, MS_U8 abl_const)
{
    MS_U32 u32op1 = 0, u32op2 = 0, ret;
    GFX_INSTANT_PRIVATE *psGFXInstPri = NULL;
    UtopiaInstanceGetPrivate(pInstance, (void **)&psGFXInstPri);

    ret = MApi_GFX_MapBLDCOEF(coef, &u32op1);
    if (ret != GFX_SUCCESS)
    {
        GFX_ERR_MSG(1658, ret);
    }

    ret = MApi_GFX_MapABLCOEF(db_abl, &u32op2);
    if (ret != GFX_SUCCESS)
    {
        GFX_ERR_MSG(1662, ret);
    }

    MDrv_GE_SetAlphaConst(GFX_CTX(psGFXInstPri), abl_const);
    MDrv_GE_SetAlphaSrc(GFX_CTX(psGFXInstPri), (GE_AlphaSrc)u32op2);
    MDrv_GE_SetAlphaBlend(GFX_CTX(psGFXInstPri), enable, (GE_BlendOp)u32op1);

    return GFX_SUCCESS;
}

GFX_Result MApi_GFX_DrawBitmap_U02(void *pInstance, GFX_BufferInfo srcbufinfo, GFX_DrawBmpInfo *pbmpfmt)
{
    GFX_INSTANT_PRIVATE *psGFXInstPri = NULL;
    UtopiaInstanceGetPrivate(pInstance, (void **)&psGFXInstPri);

    {
        MS_U32 flags = 0;
        GE_Rect src;
        union
        {
            GE_Rect dstblk;
            GE_DstBitBltType drvdstblk;
        } dst;

        src.x = 0;
        src.y = 0;
        src.width = srcbufinfo.u32Width;
        src.height = srcbufinfo.u32Height;
        dst.dstblk.x = pbmpfmt->x;
        dst.dstblk.y = pbmpfmt->y;
        dst.dstblk.width = pbmpfmt->width;
        dst.dstblk.height = pbmpfmt->height;

        if (pbmpfmt->bScale == TRUE)
        {
            flags |= E_GE_FLAG_BLT_STRETCH;
        }
        else
        {
            flags = 0;
        }

        flags |= GFX_RectBltFlags(pInstance);

        if (flags & E_GE_FLAG_BLT_MIRROR_H)
        {
            src.x = src.width;
        }

        if (flags & E_GE_FLAG_BLT_MIRROR_V)
        {
            src.y = src.height;
        }

        MDrv_GE_BitBltEX(GFX_CTX(psGFXInstPri), &src, &dst.drvdstblk, flags, NULL);
    }

    return GFX_SUCCESS;
}

static inline GFX_Result GFX_TextOutEx(void *pInstance, MS_S32 fhandle, MS_U8 *pindex, MS_U32 strwidth, GFX_TextOutInfo *pfmt, GFX_FontInfo *pFonttable)
{
    MS_U32 flags = 0, offset;
    MS_PHY addr;
    MS_U16 char_idx;
    MS_U32 pitch;
    MS_S32 dis;
    GE_Rect src;
    GE_BufFmt fmt;
    MS_U32 ptr_addr;
    union
    {
        GE_Rect dstblk;
        GE_DstBitBltType drvdstblk;
    } dst;
    GFX_INSTANT_PRIVATE *psGFXInstPri = NULL;
    UtopiaInstanceGetPrivate(pInstance, (void **)&psGFXInstPri);

    if (pFonttable->inUsed == FALSE)
    {
        return GFX_INVALID_FONT_HANDLE;
    }

    if (pindex == NULL)
    {
        return GFX_INVALID_PARAMETERS;
    }

    if (pfmt->flag & GFXFONT_FLAG_COMPACT)
    {
        dis = pfmt->dis;
    }
    else if (pfmt->flag & GFXFONT_FLAG_GAP)
    {
        dis = -pfmt->dis;
    }
    else
    {
        dis = 0;
    }

    offset = pFonttable->offset;
    addr = pFonttable->addr;
    fmt = (GE_BufFmt)pFonttable->fmt;
    pitch = pFonttable->pitch;

    if (strwidth == 2)
    {
        ptr_addr = (MS_U32)pindex;
        if (ptr_addr % 2 != 0)
        {
            return GFX_INVALID_PARAMETERS;
        }
        char_idx = *(MS_U16 *)pindex;
        pindex += 2;
    }
    else
    {
        char_idx = *pindex;
        pindex++;
    }

    src.x = 0;
    src.y = 0;
    src.width = pFonttable->width;
    src.height = pFonttable->height;

    dst.dstblk.x = pfmt->dstblk.x;
    dst.dstblk.y = pfmt->dstblk.y;

    if (pfmt->flag & GFXFONT_FLAG_SCALE)
    {
        dst.dstblk.width = pfmt->dstblk.width;
        dst.dstblk.height = pfmt->dstblk.height;
        flags |= E_GE_FLAG_BLT_STRETCH;
    }
    else
    {
        dst.dstblk.width = src.width;
        dst.dstblk.height = src.height;
    }

    while (char_idx != 0)
    {
        MDrv_GE_SetSrcBuffer(GFX_CTX(psGFXInstPri), fmt, src.width, src.height, addr + (char_idx * offset), pitch, 0);

        flags |= GFX_RectBltFlags(pInstance);
        MDrv_GE_BitBltEX(GFX_CTX(psGFXInstPri), &src, &dst.drvdstblk, flags, NULL);

        if (strwidth == 2)
        {
            ptr_addr = (MS_U32)pindex;
            if (ptr_addr % 2 != 0)
            {
                return GFX_INVALID_PARAMETERS;
            }
            char_idx = *(MS_U16 *)pindex;
            pindex += 2;
        }
        else
        {
            char_idx = *pindex;
            pindex++;
        }

        dst.dstblk.x = dst.dstblk.x + dst.dstblk.width - dis;
    }

    return GFX_SUCCESS;
}

GFX_Result MApi_GFX_TextOut_U02(void *pInstance, MS_S32 fhandle, MS_U8 *pindex, MS_U32 strwidth, GFX_TextOutInfo *pfmt, GFX_FontInfo *pFonttable)
{
    GFX_GlyphDispInfo *pGlyInfo = pfmt->pGlyphDispInfo;
    MS_U16 glyph_index, char_code;
    GFX_RgbColor tmpclr1, tmpclr2;
    MS_U32 ptr_addr;
    MS_U16 *ptr_u16;
    MS_BOOL bTextOutPatch;
    GFX_INSTANT_PRIVATE *psGFXInstPri = NULL;
    UtopiaInstanceGetPrivate(pInstance, (void **)&psGFXInstPri);

    if (pFonttable == NULL)
    {
        return GFX_INVALID_FONT_HANDLE;
    }

    bTextOutPatch = _GE_TextOutPatch(GFX_CTX(psGFXInstPri));

    if (bTextOutPatch == TRUE)
    {
        if (pfmt->color.a != 0)
        {
            MApi_GFX_SetAlpha_U02(pInstance, TRUE, COEF_ASRC, ABL_FROM_CONST, pfmt->color.a);
        }
    }
    else
    {
        MApi_GFX_SetAlpha_U02(pInstance, TRUE, COEF_ASRC, ABL_FROM_CONST, pfmt->color.a);
        pfmt->color.a = 0xFF;
    }

    if (pFonttable->fmt == GFX_FMT_I2)
    {
        pfmt->color.a = (pfmt->color.a) ? 0xFF : 0x0;
        MApi_GFX_SetIntensity_U02(pInstance, 3, GFX_FMT_ARGB8888, &pfmt->u32data);
        pfmt->color.a = (pfmt->color.a) ? 0xAA : 0x0;
        MApi_GFX_SetIntensity_U02(pInstance, 2, GFX_FMT_ARGB8888, &pfmt->u32data);
        pfmt->color.a = (pfmt->color.a) ? 0x55 : 0x0;
        MApi_GFX_SetIntensity_U02(pInstance, 1, GFX_FMT_ARGB8888, &pfmt->u32data);
    }
    else if (pFonttable->fmt == GFX_FMT_I4)
    {
        pfmt->color.a = (pfmt->color.a) ? 0xFF : 0x0;
        MApi_GFX_SetIntensity_U02(pInstance, 15, GFX_FMT_ARGB8888, &pfmt->u32data);
        pfmt->color.a = (pfmt->color.a) ? 0xEE : 0x0;
        MApi_GFX_SetIntensity_U02(pInstance, 14, GFX_FMT_ARGB8888, &pfmt->u32data);
        pfmt->color.a = (pfmt->color.a) ? 0xDD : 0x0;
        MApi_GFX_SetIntensity_U02(pInstance, 13, GFX_FMT_ARGB8888, &pfmt->u32data);
        pfmt->color.a = (pfmt->color.a) ? 0xCC : 0x0;
        MApi_GFX_SetIntensity_U02(pInstance, 12, GFX_FMT_ARGB8888, &pfmt->u32data);
        pfmt->color.a = (pfmt->color.a) ? 0xBB : 0x0;
        MApi_GFX_SetIntensity_U02(pInstance, 11, GFX_FMT_ARGB8888, &pfmt->u32data);
        pfmt->color.a = (pfmt->color.a) ? 0xAA : 0x0;
        MApi_GFX_SetIntensity_U02(pInstance, 10, GFX_FMT_ARGB8888, &pfmt->u32data);
        pfmt->color.a = (pfmt->color.a) ? 0x99 : 0x0;
        MApi_GFX_SetIntensity_U02(pInstance, 9, GFX_FMT_ARGB8888, &pfmt->u32data);
        pfmt->color.a = (pfmt->color.a) ? 0x88 : 0x0;
        MApi_GFX_SetIntensity_U02(pInstance, 8, GFX_FMT_ARGB8888, &pfmt->u32data);
        pfmt->color.a = (pfmt->color.a) ? 0x77 : 0x0;
        MApi_GFX_SetIntensity_U02(pInstance, 7, GFX_FMT_ARGB8888, &pfmt->u32data);
        pfmt->color.a = (pfmt->color.a) ? 0x66 : 0x0;
        MApi_GFX_SetIntensity_U02(pInstance, 6, GFX_FMT_ARGB8888, &pfmt->u32data);
        pfmt->color.a = (pfmt->color.a) ? 0x55 : 0x0;
        MApi_GFX_SetIntensity_U02(pInstance, 5, GFX_FMT_ARGB8888, &pfmt->u32data);
        pfmt->color.a = (pfmt->color.a) ? 0x44 : 0x0;
        MApi_GFX_SetIntensity_U02(pInstance, 4, GFX_FMT_ARGB8888, &pfmt->u32data);
        pfmt->color.a = (pfmt->color.a) ? 0x33 : 0x0;
        MApi_GFX_SetIntensity_U02(pInstance, 3, GFX_FMT_ARGB8888, &pfmt->u32data);
        pfmt->color.a = (pfmt->color.a) ? 0x22 : 0x0;
        MApi_GFX_SetIntensity_U02(pInstance, 2, GFX_FMT_ARGB8888, &pfmt->u32data);
        pfmt->color.a = (pfmt->color.a) ? 0x11 : 0x0;
        MApi_GFX_SetIntensity_U02(pInstance, 1, GFX_FMT_ARGB8888, &pfmt->u32data);
    }
    else
    {
        pfmt->color.a = (pfmt->color.a) ? 0xFF : 0x0;
        MApi_GFX_SetIntensity_U02(pInstance, 1, GFX_FMT_ARGB8888, &pfmt->u32data);
    }

    pfmt->u32data = 0xff010101;
    MApi_GFX_SetIntensity_U02(pInstance, 0, GFX_FMT_ARGB8888, &pfmt->u32data);

    tmpclr1.a = 0x0;
    tmpclr1.r = 0x0;
    tmpclr1.g = 0x0;
    tmpclr1.b = 0x0;
    tmpclr2.a = 0x1;
    tmpclr2.r = 0x1;
    tmpclr2.g = 0x1;
    tmpclr2.b = 0x1;

    MApi_GFX_SetSrcColorKey_U02(pInstance, TRUE, CK_OP_EQUAL, GFX_FMT_ARGB8888, &tmpclr1, &tmpclr2);

    if ((pfmt->flag & GFXFONT_FLAG_VARWIDTH) && (pFonttable->pBBox != NULL))
    {
        MS_U32 i;
        MS_U32 u32PosX = 0;
        MS_U32 u32PosY = 0;
        MS_U32 u32Width;
        MS_U32 u32Height;
        MS_S8 dis;
        MS_U16 gap = 0;
        MS_U32 start = 0;
        GFX_FontInfo *pFont = pFonttable;
        GFX_CharInfo Char;
        GFX_TextOutInfo fmt;
        MS_S32 spoint_overlay_x = 0;
        MS_S32 spoint_overlay_y = 0;

        if (pFont->inUsed == FALSE)
        {
            return GFX_INVALID_FONT_HANDLE;
        }

        if (pindex == NULL)
        {
            return GFX_INVALID_PARAMETERS;
        }

        if (pGlyInfo == NULL)
        {
            MApi_GFX_SetSrcColorKey_U02(pInstance, FALSE, CK_OP_EQUAL, GFX_FMT_ARGB8888, &tmpclr1, &tmpclr2);
            return GFX_INVALID_PARAMETERS;
        }

        if (pfmt->flag & GFXFONT_FLAG_COMPACT)
        {
            dis = pfmt->dis;
        }
        else if (pfmt->flag & GFXFONT_FLAG_GAP)
        {
            dis = 0;
            gap = pfmt->gap;
        }
        else
        {
            dis = 0;
        }

        fmt = *pfmt;
        Char.fmt = pFont->fmt;
        Char.Voffset = 0;
        Char.height = pFont->height;
        Char.pitch = pFont->pitch;

        for (i = 0; i < GFX_TEXTOUT_MAX_GLYPH; i++, pGlyInfo++)
        {
            if (strwidth == 2)
            {
                ptr_addr = (MS_U32)pindex;
                if (ptr_addr % 2 != 0)
                {
                    MApi_GFX_SetSrcColorKey_U02(pInstance, FALSE, CK_OP_EQUAL, GFX_FMT_ARGB8888, &tmpclr1, &tmpclr2);
                    return GFX_INVALID_PARAMETERS;
                }
                ptr_u16 = (MS_U16 *)pindex;
                char_code = ptr_u16[i];
            }
            else
            {
                char_code = pindex[i];
            }

            if (char_code == 0)
            {
                break;
            }

            glyph_index = char_code;
            if (pfmt->pGlyphDispInfo != NULL)
            {
                glyph_index = pGlyInfo->u16Index;
            }

            if (i == 0)
            {
                u32PosX = pfmt->dstblk.x;
                u32PosY = pfmt->dstblk.y;
                start = u32PosX;
                spoint_overlay_x = u32PosX;
                spoint_overlay_y = u32PosY;
            }

            if (pGlyInfo->u16Index != 0xFFFF)
            {
                if (pfmt->flag & GFXFONT_FLAG_SCALE)
                {
                    u32Width = pGlyInfo->u8Width * (pfmt->dstblk.width / pFont->width);
                    u32Height = pFont->height * (pfmt->dstblk.height / pFont->height);
                }
                else
                {
                    u32Width = pGlyInfo->u8Width;
                    u32Height = pFont->height;
                }

                fmt.dstblk.x = u32PosX;
                fmt.dstblk.y = u32PosY;
                fmt.dstblk.width = u32Width;
                fmt.dstblk.height = u32Height;

                Char.addr = pFont->addr + (glyph_index * pFont->offset);
                Char.Hoffset = pGlyInfo->u8X0;
                Char.width = pGlyInfo->u8Width;

                if ((pGlyInfo->overlap_info.s8Xoffset != 0) || (pGlyInfo->overlap_info.s8Yoffset != 0))
                {
                    Char.Hoffset = 0;
                    Char.width = pFont->width;
                    fmt.dstblk.width = pFont->width;
                    fmt.dstblk.height = pFont->height;
                }

                {
                    MS_U32 flags = 0;
                    GE_Rect src;
                    union
                    {
                        GE_Rect dstblk;
                        GE_DstBitBltType drvdstblk;
                    } dst;

                    MDrv_GE_SetSrcBuffer(GFX_CTX(psGFXInstPri), (GE_BufFmt)Char.fmt, 0, 0, Char.addr, Char.pitch, 0);

                    src.x = Char.Hoffset;
                    src.y = Char.Voffset;
                    src.width = Char.width;
                    src.height = Char.height;

                    if (fmt.flag & GFXFONT_FLAG_SCALE)
                    {
                        flags |= E_GE_FLAG_BLT_STRETCH;
                    }

                    if (psGFXInstPri->GFXPrivate_g_apiGFXLocal._bMirrorH)
                    {
                        src.x = pGlyInfo->u8X0 + pGlyInfo->u8Width - 1;
                    }

                    dst.dstblk.x = fmt.dstblk.x;
                    dst.dstblk.y = fmt.dstblk.y;
                    dst.dstblk.width = fmt.dstblk.width;
                    dst.dstblk.height = fmt.dstblk.height;

                    flags |= GFX_RectBltFlags(pInstance);

                    MDrv_GE_BitBltEX(GFX_CTX(psGFXInstPri), &src, &dst.drvdstblk, flags, NULL);

                    if (fmt.flag & GFXFONT_FLAG_BOLD)
                    {
                        dst.dstblk.x -= 1;
                        MDrv_GE_BitBltEX(GFX_CTX(psGFXInstPri), &src, &dst.drvdstblk, flags, NULL);

                        dst.dstblk.x += 2;
                        MDrv_GE_BitBltEX(GFX_CTX(psGFXInstPri), &src, &dst.drvdstblk, flags, NULL);

                        dst.dstblk.y -= 1;
                        MDrv_GE_BitBltEX(GFX_CTX(psGFXInstPri), &src, &dst.drvdstblk, flags, NULL);

                        dst.dstblk.y += 2;
                        MDrv_GE_BitBltEX(GFX_CTX(psGFXInstPri), &src, &dst.drvdstblk, flags, NULL);
                    }
                }

                if ((i + 1 >= GFX_TEXTOUT_MAX_GLYPH)
                    || (((strwidth == 2) ? ((MS_U16 *)pindex)[i + 1] : pindex[i + 1]) == 0)
                    || (((pGlyInfo + 1)->overlap_info.s8Xoffset == 0) && ((pGlyInfo + 1)->overlap_info.s8Yoffset == 0)))
                {
                    u32PosX = start + u32Width + gap - dis;
                    u32PosY = pfmt->dstblk.y;
                    if (u32PosX <= spoint_overlay_x)
                    {
                        u32PosX = spoint_overlay_x;
                    }
                    start = u32PosX;
                }
                else
                {
                    u32PosX = start + (pGlyInfo + 1)->overlap_info.s8Xoffset;
                    u32PosY = spoint_overlay_y + (pGlyInfo + 1)->overlap_info.s8Yoffset;
                    spoint_overlay_x = u32PosX + pFont->width;
                }
            }
        }

        MApi_GFX_SetSrcColorKey_U02(pInstance, FALSE, CK_OP_EQUAL, GFX_FMT_ARGB8888, &tmpclr1, &tmpclr2);

        return GFX_SUCCESS;
    }
    else
    {
        MS_U32 ret;

        ret = GFX_TextOutEx(pInstance, fhandle, pindex, strwidth, pfmt, pFonttable);
        MApi_GFX_SetSrcColorKey_U02(pInstance, FALSE, CK_OP_EQUAL, GFX_FMT_ARGB8888, &tmpclr1, &tmpclr2);
        return (GFX_Result)ret;
    }
}

GFX_Result MApi_GFX_CharacterOut_U02(void *pInstance, GFX_CharInfo *pChar, GFX_TextOutInfo *pfmt)
{
    {
        MS_U32 flags = 0;
        GE_Rect src;
        union
        {
            GE_Rect dstblk;
            GE_DstBitBltType drvdstblk;
        } dst;
        GFX_INSTANT_PRIVATE *psGFXInstPri = NULL;
        UtopiaInstanceGetPrivate(pInstance, (void **)&psGFXInstPri);

        MDrv_GE_SetSrcBuffer(GFX_CTX(psGFXInstPri), (GE_BufFmt)pChar->fmt, 0, 0, pChar->addr, pChar->pitch, 0);
        src.x = pChar->Hoffset;
        src.y = pChar->Voffset;
        src.width = pChar->width;
        src.height = pChar->height;

        if (pfmt->flag & GFXFONT_FLAG_SCALE)
        {
            flags |= E_GE_FLAG_BLT_STRETCH;
        }

        dst.dstblk.x = pfmt->dstblk.x;
        dst.dstblk.y = pfmt->dstblk.y;
        dst.dstblk.width = pfmt->dstblk.width;
        dst.dstblk.height = pfmt->dstblk.height;

        flags |= GFX_RectBltFlags(pInstance);
        return (GFX_Result)MDrv_GE_BitBltEX(GFX_CTX(psGFXInstPri), &src, &dst.drvdstblk, flags, NULL);
    }
}

GFX_Result MApi_GFX_ClearFrameBufferByWord_U02(void *pInstance, MS_PHY StrAddr, MS_U32 length, MS_U32 ClearValue)
{
    GE_Rect rect;
    MS_U32 color, color2;
    MS_PHY tmpaddr;
    GE_BufInfo bufinfo;
    GE_Rect clip;
    MS_U32 flags = 0;
    MS_U16 u16RegGEEN = 0;
    GFX_INSTANT_PRIVATE *psGFXInstPri = NULL;
    UtopiaInstanceGetPrivate(pInstance, (void **)&psGFXInstPri);

    if (length % 4 != 0)
    {
        return GFX_INVALID_PARAMETERS;
    }

    MDrv_GE_RestoreRegInfo(GFX_CTX(psGFXInstPri), E_GE_SAVE_REG_GE_EN, &u16RegGEEN);
    MDrv_GE_RestoreRegInfo(GFX_CTX(psGFXInstPri), E_GE_DISABLE_REG_EN, &u16RegGEEN);

    MDrv_GE_GetBufferInfo(GFX_CTX(psGFXInstPri), &bufinfo);
    MDrv_GE_SetAlphaSrc(GFX_CTX(psGFXInstPri), E_GE_ALPHA_ASRC);
    MDrv_GE_SetAlphaBlend(GFX_CTX(psGFXInstPri), FALSE, E_GE_BLEND_ONE);
    clip.x = 0;
    clip.y = 0;
    clip.width = 1920;
    clip.height = 1080;
    MDrv_GE_SetClipWindow(GFX_CTX(psGFXInstPri), &clip);

    color = ClearValue;
    color2 = color;
    tmpaddr = StrAddr;

    while (length >= 0x1000)
    {
        rect.height = (length / 0x1000);
        if (rect.height > 1080)
        {
            rect.height = 1080;
        }
        rect.x = 0;
        rect.y = 0;
        rect.width = 1024;

        MDrv_GE_SetDstBuffer(GFX_CTX(psGFXInstPri), E_GE_FMT_ARGB8888, 1024, 1, tmpaddr, 4096, flags);
        MDrv_GE_FillRect(GFX_CTX(psGFXInstPri), &rect, color, color2, flags);
        tmpaddr += rect.height * 0x1000;
        length -= rect.height * 0x1000;
    }

    if (length > 0)
    {
        rect.x = 0;
        rect.y = 0;
        rect.width = length / 4;
        rect.height = 1;
        MDrv_GE_SetDstBuffer(GFX_CTX(psGFXInstPri), E_GE_FMT_ARGB8888, 1024, 1, tmpaddr, 4096, flags);
        MDrv_GE_FillRect(GFX_CTX(psGFXInstPri), &rect, color, color2, flags);
    }

    MDrv_GE_SetDstBuffer(GFX_CTX(psGFXInstPri), bufinfo.dstfmt, 0, 0, bufinfo.dstaddr, bufinfo.dstpit, 0);

    MDrv_GE_RestoreRegInfo(GFX_CTX(psGFXInstPri), E_GE_RESTORE_REG_GE_EN, &u16RegGEEN);

    return GFX_SUCCESS;
}

GFX_Result MApi_GFX_ClearFrameBuffer_U02(void *pInstance, MS_PHY StrAddr, MS_U32 length, MS_U8 ClearValue)
{
    GE_Rect rect;
    MS_U32 color, color2;
    MS_PHY tmpaddr;
    GE_BufInfo bufinfo;
    GE_Rect clip;
    MS_U32 flags = 0;
    MS_U16 u16RegGEEN = 0;
    GFX_INSTANT_PRIVATE *psGFXInstPri = NULL;
    UtopiaInstanceGetPrivate(pInstance, (void **)&psGFXInstPri);

    MDrv_GE_RestoreRegInfo(GFX_CTX(psGFXInstPri), E_GE_SAVE_REG_GE_EN, &u16RegGEEN);
    MDrv_GE_RestoreRegInfo(GFX_CTX(psGFXInstPri), E_GE_DISABLE_REG_EN, &u16RegGEEN);

    MDrv_GE_GetBufferInfo(GFX_CTX(psGFXInstPri), &bufinfo);
    MDrv_GE_SetAlphaSrc(GFX_CTX(psGFXInstPri), E_GE_ALPHA_ASRC);
    MDrv_GE_SetAlphaBlend(GFX_CTX(psGFXInstPri), FALSE, E_GE_BLEND_ONE);
    clip.x = 0;
    clip.y = 0;
    clip.width = 1920;
    clip.height = 1080;
    MDrv_GE_SetClipWindow(GFX_CTX(psGFXInstPri), &clip);

    color = (ClearValue << 8) | ClearValue;
    color2 = color;
    tmpaddr = StrAddr;

    while (length >= 0x400)
    {
        rect.height = (length / 0x400);
        if (rect.height > 1080)
        {
            rect.height = 1080;
        }
        rect.x = 0;
        rect.y = 0;
        rect.width = 1024;

        MDrv_GE_SetDstBuffer(GFX_CTX(psGFXInstPri), E_GE_FMT_I8, 1024, 1, tmpaddr, 1024, flags);
        MDrv_GE_FillRect(GFX_CTX(psGFXInstPri), &rect, color, color2, flags);
        tmpaddr += rect.height * 0x400;
        length -= rect.height * 0x400;
    }

    if (length > 0)
    {
        rect.x = 0;
        rect.y = 0;
        rect.width = length;
        rect.height = 1;
        MDrv_GE_SetDstBuffer(GFX_CTX(psGFXInstPri), E_GE_FMT_I8, 1024, 1, tmpaddr, 1024, flags);
        MDrv_GE_FillRect(GFX_CTX(psGFXInstPri), &rect, color, color2, flags);
    }

    MDrv_GE_SetDstBuffer(GFX_CTX(psGFXInstPri), bufinfo.dstfmt, 0, 0, bufinfo.dstaddr, bufinfo.dstpit, 0);

    MDrv_GE_RestoreRegInfo(GFX_CTX(psGFXInstPri), E_GE_RESTORE_REG_GE_EN, &u16RegGEEN);

    return GFX_SUCCESS;
}

GFX_Result MApi_GFX_SetAlphaCmp_U02(void *pInstance, MS_BOOL enable, GFX_ACmpOp eMode)
{
    MS_U32 u32op1 = 0, ret;
    GFX_INSTANT_PRIVATE *psGFXInstPri = NULL;
    UtopiaInstanceGetPrivate(pInstance, (void **)&psGFXInstPri);

    ret = MApi_GFX_MapACmp(eMode, &u32op1);
    if (ret != GFX_SUCCESS)
    {
        GFX_ERR_MSG(2473, ret);
    }

    return (GFX_Result)MDrv_GE_SetAlphaCmp(GFX_CTX(psGFXInstPri), enable, (GE_ACmpOp)u32op1);
}

GFX_Result MApi_GFX_Set_Line_Pattern_U02(void *pInstance, MS_BOOL enable, MS_U8 linePattern, MS_U8 repeatFactor)
{
    GFX_INSTANT_PRIVATE *psGFXInstPri = NULL;
    UtopiaInstanceGetPrivate(pInstance, (void **)&psGFXInstPri);

    psGFXInstPri->GFXPrivate_g_apiGFXLocal._line_enable = enable;
    psGFXInstPri->GFXPrivate_g_apiGFXLocal._line_pattern = linePattern;
    psGFXInstPri->GFXPrivate_g_apiGFXLocal._line_factor = repeatFactor;
    return (GFX_Result)MDrv_GE_SetLinePattern(GFX_CTX(psGFXInstPri), enable, linePattern, (GE_LinePatRep)repeatFactor);
}

GFX_Result MApi_GFX_BeginDraw_U02(void *pInstance)
{
    GFX_INSTANT_PRIVATE *psGFXInstPri = NULL;
    UtopiaInstanceGetPrivate(pInstance, (void **)&psGFXInstPri);

    GE_Get_Resource(GFX_CTX(psGFXInstPri), TRUE);

    psGFXInstPri->GFXPrivate_g_apiGFXLocal.u32LockStatus++;

    return GFX_SUCCESS;
}

GFX_Result MApi_GFX_EndDraw_U02(void *pInstance)
{
    GFX_INSTANT_PRIVATE *psGFXInstPri = NULL;
    UtopiaInstanceGetPrivate(pInstance, (void **)&psGFXInstPri);

    if (psGFXInstPri->GFXPrivate_g_apiGFXLocal.u32LockStatus == 0)
    {
        return GFX_DRV_FAIL_LOCKED;
    }

    GE_Free_Resource(GFX_CTX(psGFXInstPri), TRUE);

    psGFXInstPri->GFXPrivate_g_apiGFXLocal.u32LockStatus--;
    return GFX_SUCCESS;
}

void MApi_GFX_SetDbgLevel_U02(void *pInstance, MS_U32 level)
{
    GFX_INSTANT_PRIVATE *psGFXInstPri = NULL;
    UtopiaInstanceGetPrivate(pInstance, (void **)&psGFXInstPri);

    psGFXInstPri->GFXPrivate_g_apiGFXLocal.u32dbglvl = level;
    MDrv_GE_SetDbgLevel(GFX_CTX(psGFXInstPri), level);
    GFX_DEBUGINFO(", Set DBG LEVEL to %d \n", psGFXInstPri->GFXPrivate_g_apiGFXLocal.u32dbglvl);
}

GFX_Result MApi_GFX_GetHK_U02(void *pInstance, MS_BOOL *bIsHK)
{
    GFX_INSTANT_PRIVATE *psGFXInstPri = NULL;
    UtopiaInstanceGetPrivate(pInstance, (void **)&psGFXInstPri);

    MDrv_GE_Get_GetHK(GFX_CTX(psGFXInstPri), bIsHK);

    return GFX_SUCCESS;
}

GFX_Result MApi_GFX_SetHK_U02(void *pInstance, MS_BOOL bIsHK)
{
    GFX_INSTANT_PRIVATE *psGFXInstPri = NULL;
    UtopiaInstanceGetPrivate(pInstance, (void **)&psGFXInstPri);

    MDrv_GE_Set_SetHK(GFX_CTX(psGFXInstPri), bIsHK);

    return GFX_SUCCESS;
}

GFX_Result MApi_GFX_DrawOval_U02(void *pInstance, GFX_OvalFillInfo *pOval)
{
    GE_OVAL_FILL_INFO stOval;
    GFX_INSTANT_PRIVATE *psGFXInstPri = NULL;
    UtopiaInstanceGetPrivate(pInstance, (void **)&psGFXInstPri);

    memcpy(&stOval, pOval, sizeof(GE_OVAL_FILL_INFO));
    MDrv_GE_DrawOval(GFX_CTX(psGFXInstPri), &stOval);

    return GFX_SUCCESS;
}

GFX_Result MApi_GFX_SetDC_CSC_FMT_U02(void *pInstance, GFX_YUV_Rgb2Yuv mode, GFX_YUV_OutRange yuv_out_range, GFX_YUV_InRange uv_in_range, GFX_YUV_422 srcfmt, GFX_YUV_422 dstfmt)
{
    GE_YUVMode yuvmode;
    MS_U32 u32op1 = 0, ret;
    GFX_INSTANT_PRIVATE *psGFXInstPri = NULL;
    UtopiaInstanceGetPrivate(pInstance, (void **)&psGFXInstPri);

    ret = MApi_GFX_MapYUVOp(GFX_YUV_OP1, mode, &u32op1);
    if (ret != GFX_SUCCESS)
    {
        GFX_ERR_MSG(2570, ret);
    }
    yuvmode.rgb2yuv = (GE_Csc_Rgb2Yuv)u32op1;

    ret = MApi_GFX_MapYUVOp(GFX_YUV_OP2, yuv_out_range, &u32op1);
    if (ret != GFX_SUCCESS)
    {
        GFX_ERR_MSG(2576, ret);
    }
    yuvmode.out_range = (GE_YUV_OutRange)u32op1;

    ret = MApi_GFX_MapYUVOp(GFX_YUV_OP3, uv_in_range, &u32op1);
    if (ret != GFX_SUCCESS)
    {
        GFX_ERR_MSG(2582, ret);
    }
    yuvmode.in_range = (GE_YUV_InRange)u32op1;

    ret = MApi_GFX_MapYUVOp(GFX_YUV_OP4, dstfmt, &u32op1);
    if (ret != GFX_SUCCESS)
    {
        GFX_ERR_MSG(2588, ret);
    }
    yuvmode.dst_fmt = (GE_YUV_422)u32op1;

    ret = MApi_GFX_MapYUVOp(GFX_YUV_OP4, srcfmt, &u32op1);
    if (ret != GFX_SUCCESS)
    {
        GFX_ERR_MSG(2594, ret);
    }
    yuvmode.src_fmt = (GE_YUV_422)u32op1;

    MDrv_GE_SetYUVMode(GFX_CTX(psGFXInstPri), &yuvmode);

    return GFX_SUCCESS;
}

GFX_Result MApi_GFX_SetStrBltSckType_U02(void *pInstance, GFX_StretchCKType type, GFX_RgbColor *color)
{
    MS_U32 u32tmp, ret;
    GFX_INSTANT_PRIVATE *psGFXInstPri = NULL;
    UtopiaInstanceGetPrivate(pInstance, (void **)&psGFXInstPri);

    ret = MApi_GFX_MapStrSCKType(type, &u32tmp);
    if (ret != GFX_SUCCESS)
    {
        return (GFX_Result)ret;
    }

    ret = MDrv_GE_SetStrBltSckType(GFX_CTX(psGFXInstPri), (GE_StretchCKType)u32tmp, (MS_U32 *)color);

    return (GFX_Result)ret;
}

GFX_Result MApi_GFX_SetAlpha_ARGB1555_U02(void *pInstance, MS_U8 coef)
{
    GFX_INSTANT_PRIVATE *psGFXInstPri = NULL;
    UtopiaInstanceGetPrivate(pInstance, (void **)&psGFXInstPri);

    return (GFX_Result)MDrv_GE_SetAlpha_ARGB1555(GFX_CTX(psGFXInstPri), coef);
}

GFX_Result MApi_GFX_GetAlpha_ARGB1555_U02(void *pInstance, MS_U8 *coef)
{
    GFX_INSTANT_PRIVATE *psGFXInstPri = NULL;
    UtopiaInstanceGetPrivate(pInstance, (void **)&psGFXInstPri);

    return (GFX_Result)MDrv_GE_GetAlpha_ARGB1555(GFX_CTX(psGFXInstPri), coef);
}

GFX_Result MApi_GFX_SetAlphaThr_ARGB1555_U02(void *pInstance, MS_U8 coef)
{
    GFX_INSTANT_PRIVATE *psGFXInstPri = NULL;
    UtopiaInstanceGetPrivate(pInstance, (void **)&psGFXInstPri);

    return (GFX_Result)MDrv_GE_SetAlphaThr_ARGB1555(GFX_CTX(psGFXInstPri), coef);
}

GFX_Result MApi_GFX_GetAlphaThr_ARGB1555_U02(void *pInstance, MS_U8 *coef)
{
    GFX_INSTANT_PRIVATE *psGFXInstPri = NULL;
    UtopiaInstanceGetPrivate(pInstance, (void **)&psGFXInstPri);

    return (GFX_Result)MDrv_GE_GetAlphaThr_ARGB1555(GFX_CTX(psGFXInstPri), coef);
}

static MS_BOOL GFX_SetFireInfo(void *pInstance, GFX_FireInfo *pFireInfo)
{
    GFX_INSTANT_PRIVATE *psGFXInstPri = NULL;
    UtopiaInstanceGetPrivate(pInstance, (void **)&psGFXInstPri);

    if (pFireInfo->eFireInfo & GFX_SRC_INFO)
    {
        MDrv_GE_SetSrcBuffer(GFX_CTX(psGFXInstPri), (GE_BufFmt)pFireInfo->SrcbufInfo.u32ColorFmt,
                             pFireInfo->SrcbufInfo.u32Width, pFireInfo->SrcbufInfo.u32Height,
                             pFireInfo->SrcbufInfo.u32Addr, pFireInfo->SrcbufInfo.u32Pitch,
                             pFireInfo->u32SrcOffsetofByte);
    }

    if (pFireInfo->eFireInfo & GFX_DST_INFO)
    {
        MDrv_GE_SetDstBuffer(GFX_CTX(psGFXInstPri), (GE_BufFmt)pFireInfo->DstbufInfo.u32ColorFmt,
                             pFireInfo->DstbufInfo.u32Width, pFireInfo->DstbufInfo.u32Height,
                             pFireInfo->DstbufInfo.u32Addr, pFireInfo->DstbufInfo.u32Pitch,
                             pFireInfo->u32DstOffsetofByte);
    }

    if (pFireInfo->eFireInfo & GFX_CLIP_INFO)
    {
        MApi_GFX_SetClip_U02(pInstance, &pFireInfo->GFXSetClip.V0, &pFireInfo->GFXSetClip.V1);
    }

    if (pFireInfo->eFireInfo & GFX_DFB_INFO)
    {
        memcpy(&psGFXInstPri->GFXPrivate_g_apiGFXLocal.u32geRgbColor, &pFireInfo->GFXSetDFB.sRGBColor, sizeof(MS_U32));
        MDrv_GE_EnableDFBBlending(GFX_CTX(psGFXInstPri), pFireInfo->GFXSetDFB.bEnable);
        MApi_GFX_SetDFBBldOP_U02(pInstance, pFireInfo->GFXSetDFB.eSrcBldOP, pFireInfo->GFXSetDFB.eDstBldOP);
        MApi_GFX_SetDFBBldConstColor_U02(pInstance, pFireInfo->GFXSetDFB.sRGBColor);
        MApi_GFX_SetDFBBldFlags_U02(pInstance, pFireInfo->GFXSetDFB.u16DFBBldFlags);
    }

    if (pFireInfo->eFireInfo & GFX_ABL_INFO)
    {
        MS_U32 u32BLDCOEF = 0;
        MS_U32 u32ABLSRC = 0;

        ((GE_RgbColor *)&psGFXInstPri->GFXPrivate_g_apiGFXLocal.u32geRgbColor)->a = pFireInfo->GFXSetABL.u8Alpha_Const;
        MApi_GFX_MapBLDCOEF(pFireInfo->GFXSetABL.eABLCoef, &u32BLDCOEF);
        MApi_GFX_MapABLCOEF(pFireInfo->GFXSetABL.eDb_abl, &u32ABLSRC);
        psGFXInstPri->GFXPrivate_g_apiGFXLocal.pABLInfo.eBldCoef = (GE_BlendOp)u32BLDCOEF;
        psGFXInstPri->GFXPrivate_g_apiGFXLocal.pABLInfo.eABLSrc = (GE_AlphaSrc)u32ABLSRC;
        psGFXInstPri->GFXPrivate_g_apiGFXLocal.pABLInfo.u32ABLConstCoef = pFireInfo->GFXSetABL.u8Alpha_Const;
        MApi_GFX_SetAlpha_U02(pInstance, pFireInfo->GFXSetABL.bEnable, pFireInfo->GFXSetABL.eABLCoef,
                              pFireInfo->GFXSetABL.eDb_abl, pFireInfo->GFXSetABL.u8Alpha_Const);
    }

    if (pFireInfo->eFireInfo & GFX_SRC_CLRKEY_INFO)
    {
        MApi_GFX_SetSrcColorKey_U02(pInstance, pFireInfo->GFXSetSrcColorKey.bEnable,
                                    pFireInfo->GFXSetSrcColorKey.eOpMode, pFireInfo->GFXSetSrcColorKey.eFmt,
                                    &pFireInfo->GFXSetSrcColorKey.S_color, &pFireInfo->GFXSetSrcColorKey.E_color);
    }

    if (pFireInfo->eFireInfo & GFX_DST_CLRKEY_INFO)
    {
        MApi_GFX_SetDstColorKey_U02(pInstance, pFireInfo->GFXSetDstColorKey.bEnable,
                                    pFireInfo->GFXSetDstColorKey.eOpMode, pFireInfo->GFXSetDstColorKey.eFmt,
                                    &pFireInfo->GFXSetDstColorKey.S_color, &pFireInfo->GFXSetDstColorKey.E_color);
    }

    if (pFireInfo->eFireInfo & GFX_ALPHA_CMP_INFO)
    {
        MApi_GFX_SetAlphaCmp_U02(pInstance, pFireInfo->GFXSetAlphaCmp.enable, pFireInfo->GFXSetAlphaCmp.eMode);
    }

    if (pFireInfo->eFireInfo & GFX_SRC_MIRROR_INFO)
    {
        psGFXInstPri->GFXPrivate_g_apiGFXLocal._bMirrorH = pFireInfo->GFXSetMirror.bMirrorX;
        psGFXInstPri->GFXPrivate_g_apiGFXLocal._bMirrorV = pFireInfo->GFXSetMirror.bMirrorY;
    }

    if (pFireInfo->eFireInfo & GFX_DST_MIRROR_INFO)
    {
        psGFXInstPri->GFXPrivate_g_apiGFXLocal._bDstMirrorH = pFireInfo->GFXSetDstMirror.bMirrorX;
        psGFXInstPri->GFXPrivate_g_apiGFXLocal._bDstMirrorV = pFireInfo->GFXSetDstMirror.bMirrorY;
    }

    if (pFireInfo->eFireInfo & GFX_ROTATE_INFO)
    {
        psGFXInstPri->GFXPrivate_g_apiGFXLocal._angle = pFireInfo->GFXSetAngle;
    }

    if (pFireInfo->eFireInfo & GFX_CSC_INFO)
    {
        MApi_GFX_SetDC_CSC_FMT_U02(pInstance, pFireInfo->GFXSetCSC.mode, pFireInfo->GFXSetCSC.yuv_out_range,
                                   pFireInfo->GFXSetCSC.uv_in_range, pFireInfo->GFXSetCSC.srcfmt,
                                   pFireInfo->GFXSetCSC.dstfmt);
    }

    if (pFireInfo->eFireInfo & GFX_STR_BLT_SCK_INFO)
    {
        MApi_GFX_SetStrBltSckType_U02(pInstance, pFireInfo->sttype.type, &pFireInfo->sttype.color);
    }

    if (pFireInfo->eFireInfo & GFX_NEAREST_INFO)
    {
        psGFXInstPri->GFXPrivate_g_apiGFXLocal._bNearest = pFireInfo->bNearest;
    }

    if (pFireInfo->eFireInfo & GFX_DITHER_INFO)
    {
        psGFXInstPri->GFXPrivate_g_apiGFXLocal.bDither = pFireInfo->bDither;
        MDrv_GE_SetDither(GFX_CTX(psGFXInstPri), psGFXInstPri->GFXPrivate_g_apiGFXLocal.bDither);
    }

    return FALSE;
}

MS_U16 Ioctl_GFX_Init(void *pInstance, void *pArgs)
{
    GFX_INIT_ARGS *pGFXInit = (GFX_INIT_ARGS *)pArgs;
    GE_Config cfg;
    GFX_INSTANT_PRIVATE *psGFXInstPri = NULL;
    UtopiaInstanceGetPrivate(pInstance, (void **)&psGFXInstPri);

    if (pGFXInit->pGFX_Init == NULL)
    {
        GFX_ERR("GFX init FAIL\n");
        return UTOPIA_STATUS_FAIL;
    }

    memset(&cfg, 0, sizeof(GE_Config));
    cfg.bIsCompt = pGFXInit->pGFX_Init->bIsCompt;
    cfg.bIsHK = pGFXInit->pGFX_Init->bIsHK;

    cfg.u32VCmdQSize = pGFXInit->pGFX_Init->u32VCmdQSize;
    cfg.PhyVCmdQAddr = pGFXInit->pGFX_Init->u32VCmdQAddr;

    if (psGFXInstPri->GFXPrivate_g_apiGFXLocal._bInit == FALSE)
    {
        MDrv_GE_Init(pInstance, &cfg, &psGFXInstPri->GFXPrivate_g_apiGFXLocal.g_pGEContext);
        GFX_CTX(psGFXInstPri)->pBufInfo.tlbmode = E_GE_TLB_NONE;
    }

    _API_GE_ENTRY(GFX_CTX(psGFXInstPri));

    MDrv_GE_Chip_Proprity_Init(GFX_CTX(psGFXInstPri), &psGFXInstPri->GFXPrivate_g_apiGFXLocal.pGeChipProperty);
    MDrv_GE_SetOnePixelMode(GFX_CTX(psGFXInstPri), !(psGFXInstPri->GFXPrivate_g_apiGFXLocal.pGeChipProperty->bFourPixelModeStable));
    psGFXInstPri->GFXPrivate_g_apiGFXLocal._bInit = TRUE;

    _API_GE_RETURN(GFX_CTX(psGFXInstPri), UTOPIA_STATUS_SUCCESS);
    return UTOPIA_STATUS_SUCCESS;
}

MS_U16 Ioctl_GFX_GetCaps(void *pInstance, void *pArgs)
{
    GFX_GETCAPS_ARGS *pGFXGetCaps = (GFX_GETCAPS_ARGS *)pArgs;
    GFX_Get_CAPS *pGFXGetCAPS;
    GFX_Result u32Ret;
    GFX_INSTANT_PRIVATE *psGFXInstPri = NULL;
    UtopiaInstanceGetPrivate(pInstance, (void **)&psGFXInstPri);

    _API_GE_ENTRY(GFX_CTX(psGFXInstPri));

    pGFXGetCAPS = (GFX_Get_CAPS *)pGFXGetCaps->pGFX_GetCaps;
    u32Ret = MApi_GFX_GetGECaps_U02(pInstance, pGFXGetCAPS->eCapType, pGFXGetCAPS->pRet, pGFXGetCAPS->Ret_Size);
    _API_GE_RETURN(GFX_CTX(psGFXInstPri), MapRet(u32Ret));
    return MapRet(u32Ret);
}

MS_U16 Ioctl_GFX_GetInfo(void *pInstance, void *pArgs)
{
    EN_GFX_GET_CONFIG eCmd;
    GFX_GETINFO_ARGS *pGFXGetInfo = (GFX_GETINFO_ARGS *)pArgs;
    GFX_Get_BufferInfo *pGFXGetBufferInfo;
    GFX_Get_NextTagID *pGFXNextTagID;
    GFX_Get_Clip_Property *pGFXGetClip;
    GFX_Get_Intensity *pGFXGetIntensity;
    GFX_DbgInfo *pGFXGetDBGInfo;
    GFX_Result u32Ret = GFX_FAIL;
    MS_U16 pu16Val = 0;
    GFX_INSTANT_PRIVATE *psGFXInstPri = NULL;
    UtopiaInstanceGetPrivate(pInstance, (void **)&psGFXInstPri);
    _API_GE_ENTRY(GFX_CTX(psGFXInstPri));

    eCmd = pGFXGetInfo->eGFX_GetConfig;

    switch (eCmd)
    {
        case E_GFX_GET_BUFFERINFO:
            pGFXGetBufferInfo = (GFX_Get_BufferInfo *)pGFXGetInfo->pGFX_GetInfo;
            u32Ret = MApi_GFX_GetBufferInfo_U02(pInstance, pGFXGetBufferInfo->pSrcbufInfo->pBufInfo,
                                                pGFXGetBufferInfo->pDstbufInfo->pBufInfo);
            break;

        case E_GFX_GET_TAGID:
            u32Ret = (GFX_Result)MDrv_GE_GetTAGID(GFX_CTX(psGFXInstPri), &pu16Val);
            if (pGFXGetInfo->pGFX_GetInfo)
            {
                *(MS_U16 *)pGFXGetInfo->pGFX_GetInfo = pu16Val;
            }
            break;

        case E_GFX_GET_NEXTTAGID:
            pGFXNextTagID = (GFX_Get_NextTagID *)pGFXGetInfo->pGFX_GetInfo;
            u32Ret = (GFX_Result)MDrv_GE_GetNextTAGID(GFX_CTX(psGFXInstPri), pGFXNextTagID->bStepTagBefore, pGFXNextTagID->pTagID);
            break;

        case E_GFX_GET_CLIP:
            pGFXGetClip = (GFX_Get_Clip_Property *)pGFXGetInfo->pGFX_GetInfo;
            u32Ret = MApi_GFX_GetClip_U02(pInstance, pGFXGetClip->pV0, pGFXGetClip->pV1);
            break;

        case E_GFX_GET_INTENSITY:
            pGFXGetIntensity = (GFX_Get_Intensity *)pGFXGetInfo->pGFX_GetInfo;
            u32Ret = (GFX_Result)MDrv_GE_GetIntensity(GFX_CTX(psGFXInstPri), pGFXGetIntensity->u32Id, pGFXGetIntensity->pColor);
            break;

        case E_GFX_GET_DBGINFO:
            pGFXGetDBGInfo = (GFX_DbgInfo *)pGFXGetInfo->pGFX_GetInfo;
            u32Ret = MApi_GFX_GetDBGInfo_U02(pInstance, pGFXGetDBGInfo);
            break;

        default:
            GFX_ERR("[%s][%d] Error Cmd=%d \n", __FUNCTION__, 2847, eCmd);
            break;
    }

    _API_GE_RETURN(GFX_CTX(psGFXInstPri), MapRet(u32Ret));
    return MapRet(u32Ret);
}

MS_S32 Ioctl_GFX_LineDraw(void *pInstance, void *pArgs)
{
    GFX_LINEDRAW_ARGS *pGFXLineDraw = (GFX_LINEDRAW_ARGS *)pArgs;
    GFX_Set_DrawLineInfo *pGFXLineInfo;
    GFX_Result u32Ret;
    GE_RgbColor geRgbColor;
    GFX_INSTANT_PRIVATE *psGFXInstPri = NULL;
    UtopiaInstanceGetPrivate(pInstance, (void **)&psGFXInstPri);
    _API_GE_ENTRY(GFX_CTX(psGFXInstPri));

    pGFXLineInfo = pGFXLineDraw->pLineInfo;

    MDrv_GE_SetTLBMode(GFX_CTX(psGFXInstPri), GFX_CTX(psGFXInstPri)->pBufInfo.tlbmode);

    if (GFX_CTX(psGFXInstPri)->pBufInfo.bEnflushtlbtable)
    {
        MDrv_GE_TLBFlushTable(GFX_CTX(psGFXInstPri), TRUE);
    }

    if ((GFX_CTX(psGFXInstPri)->pBufInfo.tlbmode == E_GE_TLB_DST) || (GFX_CTX(psGFXInstPri)->pBufInfo.tlbmode == E_GE_TLB_SRC_DST))
    {
        MDrv_GE_SetTLBDstBaseAddr(GFX_CTX(psGFXInstPri), GFX_CTX(psGFXInstPri)->pBufInfo.tlbdstaddr);
    }

    GFX_SetFireInfo(pInstance, pGFXLineInfo->pFireInfo);

    geRgbColor.a = (psGFXInstPri->GFXPrivate_g_apiGFXLocal.u32geRgbColor >> 24) & 0xff;
    geRgbColor.r = (psGFXInstPri->GFXPrivate_g_apiGFXLocal.u32geRgbColor >> 16) & 0xff;
    geRgbColor.g = (psGFXInstPri->GFXPrivate_g_apiGFXLocal.u32geRgbColor >> 8) & 0xff;
    geRgbColor.b = psGFXInstPri->GFXPrivate_g_apiGFXLocal.u32geRgbColor & 0xff;
    MDrv_GE_SetDFBBldConstColor(GFX_CTX(psGFXInstPri), geRgbColor);

    u32Ret = MApi_GFX_DrawLine_U02(pInstance, pGFXLineInfo->pDrawLineInfo);
    if (GFX_CTX(psGFXInstPri)->pBufInfo.bEnflushtlbtable)
    {
        MDrv_GE_TLBFlushTable(GFX_CTX(psGFXInstPri), FALSE);
        GFX_CTX(psGFXInstPri)->pBufInfo.bEnflushtlbtable = FALSE;
    }

    _API_GE_RETURN(GFX_CTX(psGFXInstPri), MapRet(u32Ret));
    return MapRet(u32Ret);
}

MS_S32 Ioctl_GFX_RectFill(void *pInstance, void *pArgs)
{
    GFX_RECTFILL_ARGS *pGFXRectFill = (GFX_RECTFILL_ARGS *)pArgs;
    GFX_Set_RectFillInfo *pGFXRectInfo;
    GFX_Result u32Ret;
    GE_RgbColor geRgbColor;
    GFX_INSTANT_PRIVATE *psGFXInstPri = NULL;
    UtopiaInstanceGetPrivate(pInstance, (void **)&psGFXInstPri);
    _API_GE_ENTRY(GFX_CTX(psGFXInstPri));

    pGFXRectInfo = pGFXRectFill->pFillBlock;

    MDrv_GE_SetTLBMode(GFX_CTX(psGFXInstPri), GFX_CTX(psGFXInstPri)->pBufInfo.tlbmode);

    if (GFX_CTX(psGFXInstPri)->pBufInfo.bEnflushtlbtable)
    {
        MDrv_GE_TLBFlushTable(GFX_CTX(psGFXInstPri), TRUE);
    }

    if ((GFX_CTX(psGFXInstPri)->pBufInfo.tlbmode == E_GE_TLB_DST) || (GFX_CTX(psGFXInstPri)->pBufInfo.tlbmode == E_GE_TLB_SRC_DST))
    {
        MDrv_GE_SetTLBDstBaseAddr(GFX_CTX(psGFXInstPri), GFX_CTX(psGFXInstPri)->pBufInfo.tlbdstaddr);
    }

    GFX_SetFireInfo(pInstance, pGFXRectInfo->pFireInfo);

    geRgbColor.a = (psGFXInstPri->GFXPrivate_g_apiGFXLocal.u32geRgbColor >> 24) & 0xff;
    geRgbColor.r = (psGFXInstPri->GFXPrivate_g_apiGFXLocal.u32geRgbColor >> 16) & 0xff;
    geRgbColor.g = (psGFXInstPri->GFXPrivate_g_apiGFXLocal.u32geRgbColor >> 8) & 0xff;
    geRgbColor.b = psGFXInstPri->GFXPrivate_g_apiGFXLocal.u32geRgbColor & 0xff;
    MDrv_GE_SetDFBBldConstColor(GFX_CTX(psGFXInstPri), geRgbColor);

    u32Ret = MApi_GFX_RectFill_U02(pInstance, pGFXRectInfo->pRectFillInfo);
    if (GFX_CTX(psGFXInstPri)->pBufInfo.bEnflushtlbtable)
    {
        MDrv_GE_TLBFlushTable(GFX_CTX(psGFXInstPri), FALSE);
        GFX_CTX(psGFXInstPri)->pBufInfo.bEnflushtlbtable = FALSE;
    }

    _API_GE_RETURN(GFX_CTX(psGFXInstPri), MapRet(u32Ret));
    return MapRet(u32Ret);
}

MS_S32 Ioctl_GFX_TriFill(void *pInstance, void *pArgs)
{
    GFX_TRIFILL_ARGS *pGFXTriFill = (GFX_TRIFILL_ARGS *)pArgs;
    GFX_Set_TriFillInfo *pGFXTriInfo;
    GFX_Result u32Ret;
    GE_RgbColor geRgbColor;
    GFX_INSTANT_PRIVATE *psGFXInstPri = NULL;
    UtopiaInstanceGetPrivate(pInstance, (void **)&psGFXInstPri);
    _API_GE_ENTRY(GFX_CTX(psGFXInstPri));

    pGFXTriInfo = pGFXTriFill->pFillBlock;

    MDrv_GE_SetTLBMode(GFX_CTX(psGFXInstPri), GFX_CTX(psGFXInstPri)->pBufInfo.tlbmode);

    if (GFX_CTX(psGFXInstPri)->pBufInfo.bEnflushtlbtable)
    {
        MDrv_GE_TLBFlushTable(GFX_CTX(psGFXInstPri), TRUE);
    }

    if ((GFX_CTX(psGFXInstPri)->pBufInfo.tlbmode == E_GE_TLB_DST) || (GFX_CTX(psGFXInstPri)->pBufInfo.tlbmode == E_GE_TLB_SRC_DST))
    {
        MDrv_GE_SetTLBDstBaseAddr(GFX_CTX(psGFXInstPri), GFX_CTX(psGFXInstPri)->pBufInfo.tlbdstaddr);
    }

    GFX_SetFireInfo(pInstance, pGFXTriInfo->pFireInfo);

    geRgbColor.a = (psGFXInstPri->GFXPrivate_g_apiGFXLocal.u32geRgbColor >> 24) & 0xff;
    geRgbColor.r = (psGFXInstPri->GFXPrivate_g_apiGFXLocal.u32geRgbColor >> 16) & 0xff;
    geRgbColor.g = (psGFXInstPri->GFXPrivate_g_apiGFXLocal.u32geRgbColor >> 8) & 0xff;
    geRgbColor.b = psGFXInstPri->GFXPrivate_g_apiGFXLocal.u32geRgbColor & 0xff;
    MDrv_GE_SetDFBBldConstColor(GFX_CTX(psGFXInstPri), geRgbColor);

    u32Ret = MApi_GFX_TriFill_U02(pInstance, pGFXTriInfo->pTriFillInfo);
    if (GFX_CTX(psGFXInstPri)->pBufInfo.bEnflushtlbtable)
    {
        MDrv_GE_TLBFlushTable(GFX_CTX(psGFXInstPri), FALSE);
        GFX_CTX(psGFXInstPri)->pBufInfo.bEnflushtlbtable = FALSE;
    }

    _API_GE_RETURN(GFX_CTX(psGFXInstPri), MapRet(u32Ret));
    return MapRet(u32Ret);
}

MS_S32 Ioctl_GFX_SpanFill(void *pInstance, void *pArgs)
{
    GFX_SPANFILL_ARGS *pGFXSpanFill = (GFX_SPANFILL_ARGS *)pArgs;
    GFX_Set_SpanFillInfo *pGFXSpanInfo;
    GFX_Result u32Ret;
    GE_RgbColor geRgbColor;
    GFX_INSTANT_PRIVATE *psGFXInstPri = NULL;
    UtopiaInstanceGetPrivate(pInstance, (void **)&psGFXInstPri);
    _API_GE_ENTRY(GFX_CTX(psGFXInstPri));

    pGFXSpanInfo = pGFXSpanFill->pFillBlock;

    MDrv_GE_SetTLBMode(GFX_CTX(psGFXInstPri), GFX_CTX(psGFXInstPri)->pBufInfo.tlbmode);

    if (GFX_CTX(psGFXInstPri)->pBufInfo.bEnflushtlbtable)
    {
        MDrv_GE_TLBFlushTable(GFX_CTX(psGFXInstPri), TRUE);
    }

    if ((GFX_CTX(psGFXInstPri)->pBufInfo.tlbmode == E_GE_TLB_DST) || (GFX_CTX(psGFXInstPri)->pBufInfo.tlbmode == E_GE_TLB_SRC_DST))
    {
        MDrv_GE_SetTLBDstBaseAddr(GFX_CTX(psGFXInstPri), GFX_CTX(psGFXInstPri)->pBufInfo.tlbdstaddr);
    }

    GFX_SetFireInfo(pInstance, pGFXSpanInfo->pFireInfo);

    geRgbColor.a = (psGFXInstPri->GFXPrivate_g_apiGFXLocal.u32geRgbColor >> 24) & 0xff;
    geRgbColor.r = (psGFXInstPri->GFXPrivate_g_apiGFXLocal.u32geRgbColor >> 16) & 0xff;
    geRgbColor.g = (psGFXInstPri->GFXPrivate_g_apiGFXLocal.u32geRgbColor >> 8) & 0xff;
    geRgbColor.b = psGFXInstPri->GFXPrivate_g_apiGFXLocal.u32geRgbColor & 0xff;
    MDrv_GE_SetDFBBldConstColor(GFX_CTX(psGFXInstPri), geRgbColor);

    u32Ret = MApi_GFX_SpanFill_U02(pInstance, pGFXSpanInfo->pSpanFillInfo);
    if (GFX_CTX(psGFXInstPri)->pBufInfo.bEnflushtlbtable)
    {
        MDrv_GE_TLBFlushTable(GFX_CTX(psGFXInstPri), FALSE);
        GFX_CTX(psGFXInstPri)->pBufInfo.bEnflushtlbtable = FALSE;
    }

    _API_GE_RETURN(GFX_CTX(psGFXInstPri), MapRet(u32Ret));
    return MapRet(u32Ret);
}

MS_S32 Ioctl_GFX_BitBlt(void *pInstance, void *pArgs)
{
    GFX_BITBLT_ARGS *pGFXBitblt = (GFX_BITBLT_ARGS *)pArgs;
    GFX_BitBltInfo *pGFXBitBltInfo;
    GFX_Result u32Ret;
    GE_RgbColor geRgbColor;
    GFX_INSTANT_PRIVATE *psGFXInstPri = NULL;
    UtopiaInstanceGetPrivate(pInstance, (void **)&psGFXInstPri);
    _API_GE_ENTRY(GFX_CTX(psGFXInstPri));

    pGFXBitBltInfo = pGFXBitblt->pGFX_BitBlt;

    MDrv_GE_SetTLBMode(GFX_CTX(psGFXInstPri), GFX_CTX(psGFXInstPri)->pBufInfo.tlbmode);

    if (GFX_CTX(psGFXInstPri)->pBufInfo.bEnflushtlbtable)
    {
        MDrv_GE_TLBFlushTable(GFX_CTX(psGFXInstPri), TRUE);
    }

    if ((GFX_CTX(psGFXInstPri)->pBufInfo.tlbmode == E_GE_TLB_SRC) || (GFX_CTX(psGFXInstPri)->pBufInfo.tlbmode == E_GE_TLB_SRC_DST))
    {
        MDrv_GE_SetTLBSrcBaseAddr(GFX_CTX(psGFXInstPri), GFX_CTX(psGFXInstPri)->pBufInfo.tlbsrcaddr);
    }

    if ((GFX_CTX(psGFXInstPri)->pBufInfo.tlbmode == E_GE_TLB_DST) || (GFX_CTX(psGFXInstPri)->pBufInfo.tlbmode == E_GE_TLB_SRC_DST))
    {
        MDrv_GE_SetTLBDstBaseAddr(GFX_CTX(psGFXInstPri), GFX_CTX(psGFXInstPri)->pBufInfo.tlbdstaddr);
    }

    GFX_SetFireInfo(pInstance, pGFXBitBltInfo->pFireInfo);

    geRgbColor.a = (psGFXInstPri->GFXPrivate_g_apiGFXLocal.u32geRgbColor >> 24) & 0xff;
    geRgbColor.r = (psGFXInstPri->GFXPrivate_g_apiGFXLocal.u32geRgbColor >> 16) & 0xff;
    geRgbColor.g = (psGFXInstPri->GFXPrivate_g_apiGFXLocal.u32geRgbColor >> 8) & 0xff;
    geRgbColor.b = psGFXInstPri->GFXPrivate_g_apiGFXLocal.u32geRgbColor & 0xff;
    MDrv_GE_SetDFBBldConstColor(GFX_CTX(psGFXInstPri), geRgbColor);

    u32Ret = MApi_GFX_BitBlt_U02(pInstance, pGFXBitBltInfo->pDrawRect, pGFXBitBltInfo->u32DrawFlag, pGFXBitBltInfo->pScaleInfo);

    if (GFX_CTX(psGFXInstPri)->pBufInfo.bEnflushtlbtable)
    {
        MDrv_GE_TLBFlushTable(GFX_CTX(psGFXInstPri), FALSE);
        GFX_CTX(psGFXInstPri)->pBufInfo.bEnflushtlbtable = FALSE;
    }

    _API_GE_RETURN(GFX_CTX(psGFXInstPri), MapRet(u32Ret));
    return MapRet(u32Ret);
}

MS_S32 Ioctl_GFX_TwoSrcBitBlt(void *pInstance, void *pArgs)
{
    GFX_TWOSRC_BITBLT_ARGS *pGFXTwoSrcBitblt = (GFX_TWOSRC_BITBLT_ARGS *)pArgs;
    GFX_TwoSrc_BitBltInfo *pGFXTwoSrcBitBltInfo;
    GFX_Result u32Ret;
    GFX_INSTANT_PRIVATE *psGFXInstPri = NULL;
    UtopiaInstanceGetPrivate(pInstance, (void **)&psGFXInstPri);
    _API_GE_ENTRY(GFX_CTX(psGFXInstPri));

    pGFXTwoSrcBitBltInfo = pGFXTwoSrcBitblt->pGFX_TwoSrc_BitBlt;

    MDrv_GE_SetTLBMode(GFX_CTX(psGFXInstPri), GFX_CTX(psGFXInstPri)->pBufInfo.tlbmode);
    if (GFX_CTX(psGFXInstPri)->pBufInfo.bEnflushtlbtable)
    {
        MDrv_GE_TLBFlushTable(GFX_CTX(psGFXInstPri), TRUE);
    }

    if ((GFX_CTX(psGFXInstPri)->pBufInfo.tlbmode == E_GE_TLB_SRC) || (GFX_CTX(psGFXInstPri)->pBufInfo.tlbmode == E_GE_TLB_SRC_DST))
    {
        MDrv_GE_SetTLBSrcBaseAddr(GFX_CTX(psGFXInstPri), GFX_CTX(psGFXInstPri)->pBufInfo.tlbsrcaddr);
    }

    if ((GFX_CTX(psGFXInstPri)->pBufInfo.tlbmode == E_GE_TLB_DST) || (GFX_CTX(psGFXInstPri)->pBufInfo.tlbmode == E_GE_TLB_SRC_DST))
    {
        MDrv_GE_SetTLBDstBaseAddr(GFX_CTX(psGFXInstPri), GFX_CTX(psGFXInstPri)->pBufInfo.tlbdstaddr);
    }

    GFX_SetFireInfo(pInstance, pGFXTwoSrcBitBltInfo->pFireInfo);

    u32Ret = MApi_GFX_BitbltByTwoSourceBuffer_U02(pInstance, pGFXTwoSrcBitBltInfo->pDstbufInfo->pBufInfo,
                                                  pGFXTwoSrcBitBltInfo->pDrawTwoSrcRect, pGFXTwoSrcBitBltInfo->u32DrawFlag);

    if (GFX_CTX(psGFXInstPri)->pBufInfo.bEnflushtlbtable)
    {
        MDrv_GE_TLBFlushTable(GFX_CTX(psGFXInstPri), FALSE);
        GFX_CTX(psGFXInstPri)->pBufInfo.bEnflushtlbtable = FALSE;
    }

    _API_GE_RETURN(GFX_CTX(psGFXInstPri), MapRet(u32Ret));
    return MapRet(u32Ret);
}

MS_S32 Ioctl_GFX_SetABL(void *pInstance, void *pArgs)
{
    EN_GFX_SET_ABL eCmd;
    GFX_ABL_ARGS *pGFXABL = (GFX_ABL_ARGS *)pArgs;
    GFX_Set_ABL *pGFXSetABL;
    GFX_Set_Colorkey *pGFXSetColorKey;
    GFX_Set_ROP *pGFXSetROP;
    GFX_Set_DFB *pGFXSetDFB;
    GFX_Set_Intensity *pGFXSetIntensity;
    GFX_Result u32Ret;
    MS_U32 u32BLDCOEF = 0;
    MS_U32 u32ABLSRC = 0;
    GFX_INSTANT_PRIVATE *psGFXInstPri = NULL;
    UtopiaInstanceGetPrivate(pInstance, (void **)&psGFXInstPri);
    _API_GE_ENTRY(GFX_CTX(psGFXInstPri));

    eCmd = pGFXABL->eGFX_SetABL;

    switch (eCmd)
    {
        case E_GFX_SET_ABL:
            pGFXSetABL = (GFX_Set_ABL *)pGFXABL->pGFX_ABL;
            ((GE_RgbColor *)&psGFXInstPri->GFXPrivate_g_apiGFXLocal.u32geRgbColor)->a = pGFXSetABL->u8Alpha_Const;
            MApi_GFX_MapBLDCOEF(pGFXSetABL->eABLCoef, &u32BLDCOEF);
            u32Ret = MApi_GFX_MapABLCOEF(pGFXSetABL->eDb_abl, &u32ABLSRC);
            psGFXInstPri->GFXPrivate_g_apiGFXLocal.pABLInfo.eBldCoef = (GE_BlendOp)u32BLDCOEF;
            psGFXInstPri->GFXPrivate_g_apiGFXLocal.pABLInfo.eABLSrc = (GE_AlphaSrc)u32ABLSRC;
            psGFXInstPri->GFXPrivate_g_apiGFXLocal.pABLInfo.u32ABLConstCoef = pGFXSetABL->u8Alpha_Const;
            MApi_GFX_SetAlpha_U02(pInstance, pGFXSetABL->bEnable, pGFXSetABL->eABLCoef, pGFXSetABL->eDb_abl, pGFXSetABL->u8Alpha_Const);
            break;

        case E_GFX_SET_COLORKEY:
            pGFXSetColorKey = (GFX_Set_Colorkey *)pGFXABL->pGFX_ABL;
            if (pGFXSetColorKey->ColorKey_Type & GFX_SRC_COLORKEY)
            {
                MApi_GFX_SetSrcColorKey_U02(pInstance, pGFXSetColorKey->pSrcbufInfo->bEnable,
                                            pGFXSetColorKey->pSrcbufInfo->eOpMode, pGFXSetColorKey->pSrcbufInfo->eFmt,
                                            pGFXSetColorKey->pSrcbufInfo->pS_color, pGFXSetColorKey->pSrcbufInfo->pE_color);
            }

            if (pGFXSetColorKey->ColorKey_Type & GFX_DST_COLORKEY)
            {
                MApi_GFX_SetDstColorKey_U02(pInstance, pGFXSetColorKey->pDstbufInfo->bEnable,
                                            pGFXSetColorKey->pDstbufInfo->eOpMode, pGFXSetColorKey->pDstbufInfo->eFmt,
                                            pGFXSetColorKey->pDstbufInfo->pS_color, pGFXSetColorKey->pDstbufInfo->pE_color);
            }
            u32Ret = GFX_SUCCESS;
            break;

        case E_GFX_SET_ROP:
            pGFXSetROP = (GFX_Set_ROP *)pGFXABL->pGFX_ABL;
            MApi_GFX_SetROP2_U02(pInstance, pGFXSetROP->bEnable, pGFXSetROP->eRopMode);
            u32Ret = GFX_SUCCESS;
            break;

        case E_GFX_SET_DFB:
            pGFXSetDFB = (GFX_Set_DFB *)pGFXABL->pGFX_ABL;
            memcpy(&psGFXInstPri->GFXPrivate_g_apiGFXLocal.u32geRgbColor, &pGFXSetDFB->sRGBColor, sizeof(MS_U32));
            MDrv_GE_EnableDFBBlending(GFX_CTX(psGFXInstPri), pGFXSetDFB->bEnable);
            MApi_GFX_SetDFBBldOP_U02(pInstance, pGFXSetDFB->eSrcBldOP, pGFXSetDFB->eDstBldOP);
            MApi_GFX_SetDFBBldConstColor_U02(pInstance, pGFXSetDFB->sRGBColor);
            MApi_GFX_SetDFBBldFlags_U02(pInstance, pGFXSetDFB->u16DFBBldFlags);
            u32Ret = GFX_SUCCESS;
            break;

        case E_GFX_SET_INTENSITY:
            pGFXSetIntensity = (GFX_Set_Intensity *)pGFXABL->pGFX_ABL;
            MApi_GFX_SetIntensity_U02(pInstance, pGFXSetIntensity->u32Id, pGFXSetIntensity->eFmt, pGFXSetIntensity->pColor);
            u32Ret = GFX_SUCCESS;
            break;

        default:
            GFX_ERR("[%s][%d] Error Cmd=%d \n", __FUNCTION__, 3209, eCmd);
            u32Ret = GFX_FAIL;
            break;
    }

    _API_GE_RETURN(GFX_CTX(psGFXInstPri), MapRet(u32Ret));
    return MapRet(u32Ret);
}

MS_S32 Ioctl_GFX_SetConfig(void *pInstance, void *pArgs)
{
    EN_GFX_SET_CONFIG eCmd;
    GFX_SETCONFIG_ARGS *pGFXSetConfig = (GFX_SETCONFIG_ARGS *)pArgs;
    GFX_Set_VQ *pGFXSetVQ;
    GFX_Set_Mirror *pGFXSetMirror;
    GFX_Set_Italic *pGFXSetItalic;
    GFX_Set_PaletteOpt *pGFXSetPaletteOpt;
    GFX_Set_Clip_Property *pGFXSetClip;
    GFX_Set_WriteProtect *pGFXSetWP;
    GFX_Set_AlphaCompare *pGFXSetCMP;
    GFX_Set_CSC *pGFXSetCSC;
    GFX_Set_BurstMiuLen *pGFXSetBurstMiuLen;
    MS_BOOL *pbVal;
    MS_U32 *pu32Val;
    GFX_Result u32Ret;
    GFX_INSTANT_PRIVATE *psGFXInstPri = NULL;
    UtopiaInstanceGetPrivate(pInstance, (void **)&psGFXInstPri);
    _API_GE_ENTRY(GFX_CTX(psGFXInstPri));

    eCmd = pGFXSetConfig->eGFX_SetConfig;

    switch (eCmd)
    {
        case E_GFX_SET_POWERON:
            pbVal = (MS_BOOL *)pGFXSetConfig->pGFX_ConfigInfo;
            MDrv_GE_SetClock(GFX_CTX(psGFXInstPri), *pbVal);
            u32Ret = GFX_SUCCESS;
            break;

        case E_GFX_SET_FLUSHQUEUE:
            MDrv_GE_WaitIdle(GFX_CTX(psGFXInstPri));
            u32Ret = GFX_SUCCESS;
            break;

        case E_GFX_SET_TAGID:
            pu32Val = (MS_U32 *)pGFXSetConfig->pGFX_ConfigInfo;
            MDrv_GE_SetTAGID(GFX_CTX(psGFXInstPri), *(MS_U16 *)pu32Val);
            u32Ret = GFX_SUCCESS;
            break;

        case E_GFX_SET_NEXTTAGID:
            MDrv_GE_SetNextTAGID(GFX_CTX(psGFXInstPri), (MS_U16 *)pGFXSetConfig->pGFX_ConfigInfo);
            u32Ret = GFX_SUCCESS;
            break;

        case E_GFX_SET_WAITFORTAGID:
            pu32Val = (MS_U32 *)pGFXSetConfig->pGFX_ConfigInfo;
            MDrv_GE_WaitTAGID(GFX_CTX(psGFXInstPri), *(MS_U16 *)pu32Val);
            u32Ret = GFX_SUCCESS;
            break;

        case E_GFX_SET_ONEPIXELMODE:
            pbVal = (MS_BOOL *)pGFXSetConfig->pGFX_ConfigInfo;
            MDrv_GE_SetOnePixelMode(GFX_CTX(psGFXInstPri), *pbVal);
            u32Ret = GFX_SUCCESS;
            break;

        case E_GFX_SET_DITHER:
            pbVal = (MS_BOOL *)pGFXSetConfig->pGFX_ConfigInfo;
            psGFXInstPri->GFXPrivate_g_apiGFXLocal.bDither = *pbVal;
            MDrv_GE_SetDither(GFX_CTX(psGFXInstPri), *pbVal);
            u32Ret = GFX_SUCCESS;
            break;

        case E_GFX_SET_VQ:
            pGFXSetVQ = (GFX_Set_VQ *)pGFXSetConfig->pGFX_ConfigInfo;
            MDrv_GE_EnableVCmdQueue(GFX_CTX(psGFXInstPri), pGFXSetVQ->bEnable);
            MApi_GFX_SetVCmdBuffer_U02(pInstance, pGFXSetVQ->u32Addr, pGFXSetVQ->enBufSize);
            MDrv_GE_SetVCmd_R_Thread(GFX_CTX(psGFXInstPri), pGFXSetVQ->u8R_Threshold);
            MDrv_GE_SetVCmd_W_Thread(GFX_CTX(psGFXInstPri), pGFXSetVQ->u8W_Threshold);
            u32Ret = GFX_SUCCESS;
            break;

        case E_GFX_SET_MIRROR:
            pGFXSetMirror = (GFX_Set_Mirror *)pGFXSetConfig->pGFX_ConfigInfo;
            psGFXInstPri->GFXPrivate_g_apiGFXLocal._bMirrorH = pGFXSetMirror->bMirrorX;
            psGFXInstPri->GFXPrivate_g_apiGFXLocal._bMirrorV = pGFXSetMirror->bMirrorY;
            u32Ret = GFX_SUCCESS;
            break;

        case E_GFX_SET_DST_MIRROR:
            pGFXSetMirror = (GFX_Set_Mirror *)pGFXSetConfig->pGFX_ConfigInfo;
            psGFXInstPri->GFXPrivate_g_apiGFXLocal._bDstMirrorH = pGFXSetMirror->bMirrorX;
            psGFXInstPri->GFXPrivate_g_apiGFXLocal._bDstMirrorV = pGFXSetMirror->bMirrorY;
            u32Ret = GFX_SUCCESS;
            break;

        case E_GFX_SET_ROTATE:
            pu32Val = (MS_U32 *)pGFXSetConfig->pGFX_ConfigInfo;
            psGFXInstPri->GFXPrivate_g_apiGFXLocal._angle = *pu32Val;
            u32Ret = GFX_SUCCESS;
            break;

        case E_GFX_SET_ITALIC:
            pGFXSetItalic = (GFX_Set_Italic *)pGFXSetConfig->pGFX_ConfigInfo;
            MDrv_GE_SetItalic(GFX_CTX(psGFXInstPri), pGFXSetItalic->u8Ini_dis, pGFXSetItalic->u8Ini_line, pGFXSetItalic->u8Delta);
            u32Ret = GFX_SUCCESS;
            break;

        case E_GFX_SET_NEARESTMODE:
            pbVal = (MS_BOOL *)pGFXSetConfig->pGFX_ConfigInfo;
            psGFXInstPri->GFXPrivate_g_apiGFXLocal._bNearest = *pbVal;
            u32Ret = GFX_SUCCESS;
            break;

        case E_GFX_SET_PALETTEOPT:
            pGFXSetPaletteOpt = (GFX_Set_PaletteOpt *)pGFXSetConfig->pGFX_ConfigInfo;
            MApi_GFX_SetPaletteOpt_U02(pInstance, pGFXSetPaletteOpt->pPalArray, pGFXSetPaletteOpt->u32PalStart, pGFXSetPaletteOpt->u32PalEnd);
            u32Ret = GFX_SUCCESS;
            break;

        case E_GFX_SET_CLIP:
            pGFXSetClip = (GFX_Set_Clip_Property *)pGFXSetConfig->pGFX_ConfigInfo;
            MApi_GFX_SetClip_U02(pInstance, pGFXSetClip->pV0, pGFXSetClip->pV1);
            u32Ret = GFX_SUCCESS;
            break;

        case E_GFX_SET_WRITEPROTECT:
            pGFXSetWP = (GFX_Set_WriteProtect *)pGFXSetConfig->pGFX_ConfigInfo;
            MDrv_GE_WriteProtect(GFX_CTX(psGFXInstPri), pGFXSetWP->u8Miu, pGFXSetWP->u32Addr_Low, pGFXSetWP->u32Addr_High, (GE_WPType)pGFXSetWP->eWPType);
            u32Ret = GFX_SUCCESS;
            break;

        case E_GFX_SET_ALPHA_COMPARE:
            pGFXSetCMP = (GFX_Set_AlphaCompare *)pGFXSetConfig->pGFX_ConfigInfo;
            MApi_GFX_SetAlphaCmp_U02(pInstance, pGFXSetCMP->enable, pGFXSetCMP->eMode);
            u32Ret = GFX_SUCCESS;
            break;

        case E_GFX_SET_CSC:
            pGFXSetCSC = (GFX_Set_CSC *)pGFXSetConfig->pGFX_ConfigInfo;
            MApi_GFX_SetDC_CSC_FMT_U02(pInstance, pGFXSetCSC->mode, pGFXSetCSC->yuv_out_range, pGFXSetCSC->uv_in_range,
                                       pGFXSetCSC->srcfmt, pGFXSetCSC->dstfmt);
            u32Ret = GFX_SUCCESS;
            break;

        case E_GFX_SET_BURSTMIULEN:
            pGFXSetBurstMiuLen = (GFX_Set_BurstMiuLen *)pGFXSetConfig->pGFX_ConfigInfo;
            MDrv_GE_SetBurstMiuLen(GFX_CTX(psGFXInstPri), pGFXSetBurstMiuLen->bEnable, pGFXSetBurstMiuLen->u32BurstLen);
            u32Ret = GFX_SUCCESS;
            break;

        default:
            GFX_ERR("[%s][%d] Error Cmd=%d \n", __FUNCTION__, 3392, eCmd);
            u32Ret = GFX_FAIL;
            break;
    }

    _API_GE_RETURN(GFX_CTX(psGFXInstPri), MapRet(u32Ret));
    return MapRet(u32Ret);
}

MS_U16 Ioctl_GFX_GetConfig(void *pInstance, void *pArgs)
{
    EN_GFX_GET_CONFIG eCmd;
    GFX_GETCONFIG_ARGS *pGFXGetConfig = (GFX_GETCONFIG_ARGS *)pArgs;
    GFX_Config *stGFXcfg;
    GE_Config cfg;
    GFX_Result u32Ret;

    eCmd = pGFXGetConfig->eGFX_GetConfig;

    switch (eCmd)
    {
        case E_GFX_GET_INIT:
            memset(&cfg, 0, sizeof(GE_Config));
            if (MDrv_GE_GetConfig(&cfg) == E_GE_FAIL)
            {
                return UTOPIA_STATUS_FAIL;
            }
            stGFXcfg = (GFX_Config *)pGFXGetConfig->pGFX_ConfigInfo;
            stGFXcfg->bIsCompt = cfg.bIsCompt;
            stGFXcfg->bIsHK = cfg.bIsHK;
            stGFXcfg->u32VCmdQSize = cfg.u32VCmdQSize;
            stGFXcfg->u32VCmdQAddr = cfg.PhyVCmdQAddr;
            u32Ret = UTOPIA_STATUS_SUCCESS;
            break;

        default:
            GFX_ERR("[%s][%d] Error Cmd=%d \n", __FUNCTION__, 3428, eCmd);
            u32Ret = UTOPIA_STATUS_FAIL;
            break;
    }

    return u32Ret;
}

MS_S32 Ioctl_GFX_Bitmap(void *pInstance, void *pArgs)
{
    GFX_BITMAP_ARGS *pGFXBitmap = (GFX_BITMAP_ARGS *)pArgs;
    GFX_Result u32Ret;
    GE_RgbColor geRgbColor;
    GFX_INSTANT_PRIVATE *psGFXInstPri = NULL;
    UtopiaInstanceGetPrivate(pInstance, (void **)&psGFXInstPri);
    _API_GE_ENTRY(GFX_CTX(psGFXInstPri));

    MDrv_GE_SetTLBMode(GFX_CTX(psGFXInstPri), GFX_CTX(psGFXInstPri)->pBufInfo.tlbmode);

    if (GFX_CTX(psGFXInstPri)->pBufInfo.bEnflushtlbtable)
    {
        MDrv_GE_TLBFlushTable(GFX_CTX(psGFXInstPri), TRUE);
    }

    if ((GFX_CTX(psGFXInstPri)->pBufInfo.tlbmode == E_GE_TLB_SRC) || (GFX_CTX(psGFXInstPri)->pBufInfo.tlbmode == E_GE_TLB_SRC_DST))
    {
        MDrv_GE_SetTLBSrcBaseAddr(GFX_CTX(psGFXInstPri), GFX_CTX(psGFXInstPri)->pBufInfo.tlbsrcaddr);
    }

    if ((GFX_CTX(psGFXInstPri)->pBufInfo.tlbmode == E_GE_TLB_DST) || (GFX_CTX(psGFXInstPri)->pBufInfo.tlbmode == E_GE_TLB_SRC_DST))
    {
        MDrv_GE_SetTLBDstBaseAddr(GFX_CTX(psGFXInstPri), GFX_CTX(psGFXInstPri)->pBufInfo.tlbdstaddr);
    }

    GFX_SetFireInfo(pInstance, pGFXBitmap->pGFX_Bitmap->pFireInfo);

    geRgbColor.a = (psGFXInstPri->GFXPrivate_g_apiGFXLocal.u32geRgbColor >> 24) & 0xff;
    geRgbColor.r = (psGFXInstPri->GFXPrivate_g_apiGFXLocal.u32geRgbColor >> 16) & 0xff;
    geRgbColor.g = (psGFXInstPri->GFXPrivate_g_apiGFXLocal.u32geRgbColor >> 8) & 0xff;
    geRgbColor.b = psGFXInstPri->GFXPrivate_g_apiGFXLocal.u32geRgbColor & 0xff;
    MDrv_GE_SetDFBBldConstColor(GFX_CTX(psGFXInstPri), geRgbColor);

    u32Ret = MApi_GFX_DrawBitmap_U02(pInstance, pGFXBitmap->pGFX_Bitmap->pFireInfo->SrcbufInfo, pGFXBitmap->pGFX_Bitmap->pBmpInfo);
    if (GFX_CTX(psGFXInstPri)->pBufInfo.bEnflushtlbtable)
    {
        MDrv_GE_TLBFlushTable(GFX_CTX(psGFXInstPri), FALSE);
        GFX_CTX(psGFXInstPri)->pBufInfo.bEnflushtlbtable = FALSE;
    }

    _API_GE_RETURN(GFX_CTX(psGFXInstPri), MapRet(u32Ret));
    return MapRet(u32Ret);
}

MS_S32 Ioctl_GFX_Font(void *pInstance, void *pArgs)
{
    GFX_TEXTTYPE eCmd;
    GFX_TEXTOUT_ARGS *pGFXTextOutArg = (GFX_TEXTOUT_ARGS *)pArgs;
    GFX_TextOut_V2 *pGFXTextOut;
    GFX_CharacterOut *pGFXCharacterOut;
    GFX_Result u32Ret;
    GE_RgbColor geRgbColor;
    GFX_INSTANT_PRIVATE *psGFXInstPri = NULL;
    UtopiaInstanceGetPrivate(pInstance, (void **)&psGFXInstPri);
    _API_GE_ENTRY(GFX_CTX(psGFXInstPri));

    eCmd = pGFXTextOutArg->eGFX_TextType;

    switch (eCmd)
    {
        case E_LOADTEXTOUT:
            pGFXTextOut = (GFX_TextOut_V2 *)pGFXTextOutArg->pGFX_TextOut;

            MDrv_GE_SetTLBMode(GFX_CTX(psGFXInstPri), GFX_CTX(psGFXInstPri)->pBufInfo.tlbmode);

            if (GFX_CTX(psGFXInstPri)->pBufInfo.bEnflushtlbtable)
            {
                MDrv_GE_TLBFlushTable(GFX_CTX(psGFXInstPri), TRUE);
            }

            if ((GFX_CTX(psGFXInstPri)->pBufInfo.tlbmode == E_GE_TLB_SRC) || (GFX_CTX(psGFXInstPri)->pBufInfo.tlbmode == E_GE_TLB_SRC_DST))
            {
                MDrv_GE_SetTLBSrcBaseAddr(GFX_CTX(psGFXInstPri), GFX_CTX(psGFXInstPri)->pBufInfo.tlbsrcaddr);
            }

            if ((GFX_CTX(psGFXInstPri)->pBufInfo.tlbmode == E_GE_TLB_DST) || (GFX_CTX(psGFXInstPri)->pBufInfo.tlbmode == E_GE_TLB_SRC_DST))
            {
                MDrv_GE_SetTLBDstBaseAddr(GFX_CTX(psGFXInstPri), GFX_CTX(psGFXInstPri)->pBufInfo.tlbdstaddr);
            }

            GFX_SetFireInfo(pInstance, pGFXTextOut->pFireInfo);

            geRgbColor.a = (psGFXInstPri->GFXPrivate_g_apiGFXLocal.u32geRgbColor >> 24) & 0xff;
            geRgbColor.r = (psGFXInstPri->GFXPrivate_g_apiGFXLocal.u32geRgbColor >> 16) & 0xff;
            geRgbColor.g = (psGFXInstPri->GFXPrivate_g_apiGFXLocal.u32geRgbColor >> 8) & 0xff;
            geRgbColor.b = psGFXInstPri->GFXPrivate_g_apiGFXLocal.u32geRgbColor & 0xff;
            MDrv_GE_SetDFBBldConstColor(GFX_CTX(psGFXInstPri), geRgbColor);

            MApi_GFX_TextOut_U02(pInstance, pGFXTextOut->fHandle, pGFXTextOut->charArray, pGFXTextOut->u32StrWidth,
                                 pGFXTextOut->pTextInfo, pGFXTextOut->pFonttable);
            u32Ret = GFX_SUCCESS;
            break;

        case E_CHARACTEROUT:
            pGFXCharacterOut = (GFX_CharacterOut *)pGFXTextOutArg->pGFX_TextOut;

            MDrv_GE_SetTLBMode(GFX_CTX(psGFXInstPri), GFX_CTX(psGFXInstPri)->pBufInfo.tlbmode);

            if (GFX_CTX(psGFXInstPri)->pBufInfo.bEnflushtlbtable)
            {
                MDrv_GE_TLBFlushTable(GFX_CTX(psGFXInstPri), TRUE);
            }

            if ((GFX_CTX(psGFXInstPri)->pBufInfo.tlbmode == E_GE_TLB_SRC) || (GFX_CTX(psGFXInstPri)->pBufInfo.tlbmode == E_GE_TLB_SRC_DST))
            {
                MDrv_GE_SetTLBSrcBaseAddr(GFX_CTX(psGFXInstPri), GFX_CTX(psGFXInstPri)->pBufInfo.tlbsrcaddr);
            }

            if ((GFX_CTX(psGFXInstPri)->pBufInfo.tlbmode == E_GE_TLB_DST) || (GFX_CTX(psGFXInstPri)->pBufInfo.tlbmode == E_GE_TLB_SRC_DST))
            {
                MDrv_GE_SetTLBDstBaseAddr(GFX_CTX(psGFXInstPri), GFX_CTX(psGFXInstPri)->pBufInfo.tlbdstaddr);
            }

            GFX_SetFireInfo(pInstance, pGFXCharacterOut->pFireInfo);

            geRgbColor.a = (psGFXInstPri->GFXPrivate_g_apiGFXLocal.u32geRgbColor >> 24) & 0xff;
            geRgbColor.r = (psGFXInstPri->GFXPrivate_g_apiGFXLocal.u32geRgbColor >> 16) & 0xff;
            geRgbColor.g = (psGFXInstPri->GFXPrivate_g_apiGFXLocal.u32geRgbColor >> 8) & 0xff;
            geRgbColor.b = psGFXInstPri->GFXPrivate_g_apiGFXLocal.u32geRgbColor & 0xff;
            MDrv_GE_SetDFBBldConstColor(GFX_CTX(psGFXInstPri), geRgbColor);

            MApi_GFX_CharacterOut_U02(pInstance, pGFXCharacterOut->pChar, pGFXCharacterOut->pTextInfo);
            u32Ret = GFX_SUCCESS;
            break;

        default:
            GFX_ERR("[%s][%d] Error Cmd=%d \n", __FUNCTION__, 3567, eCmd);
            u32Ret = GFX_FAIL;
            break;
    }

    if (GFX_CTX(psGFXInstPri)->pBufInfo.bEnflushtlbtable)
    {
        MDrv_GE_TLBFlushTable(GFX_CTX(psGFXInstPri), FALSE);
        GFX_CTX(psGFXInstPri)->pBufInfo.bEnflushtlbtable = FALSE;
    }

    _API_GE_RETURN(GFX_CTX(psGFXInstPri), MapRet(u32Ret));
    return MapRet(u32Ret);
}

MS_S32 Ioctl_GFX_PowerState(void *pInstance, void *pArgs)
{
    EN_POWER_MODE eCmd;
    GFX_POWERSTATE_ARGS *pGFXPowerStateArg = (GFX_POWERSTATE_ARGS *)pArgs;
    GFX_Result u32Ret;
    void *pModule = NULL;
    GFX_INSTANT_PRIVATE *psGFXInstPri = NULL;
    UtopiaInstanceGetPrivate(pInstance, (void **)&psGFXInstPri);

    eCmd = pGFXPowerStateArg->eGFX_PowerStateType;

    switch (eCmd)
    {
        case E_POWER_SUSPEND:
            GFX_ERR(" [%s][%d] E_POWER_SUSPEND Start\n", __FUNCTION__, 3595);
            GE_Get_Resource(GFX_CTX(psGFXInstPri), FALSE);
            MDrv_GE_WaitIdle(GFX_CTX(psGFXInstPri));
            MDrv_GE_SetPowerState(GFX_CTX(psGFXInstPri), pGFXPowerStateArg->eGFX_PowerStateType, pModule);
            GFX_ERR(" [%s][%d] E_POWER_SUSPEND End\n", __FUNCTION__, 3599);
            u32Ret = GFX_SUCCESS;
            break;

        case E_POWER_RESUME:
            GFX_ERR(" [%s][%d] E_POWER_RESUME Start\n", __FUNCTION__, 3604);
            MDrv_GE_SetClock(GFX_CTX(psGFXInstPri), TRUE);
            UtopiaInstanceGetModule(pInstance, &pModule);

            MDrv_GE_SetPowerState(GFX_CTX(psGFXInstPri), pGFXPowerStateArg->eGFX_PowerStateType, pModule);

            MDrv_GE_SetVCmd_W_Thread(GFX_CTX(psGFXInstPri), 0x4);
            MDrv_GE_SetVCmd_R_Thread(GFX_CTX(psGFXInstPri), 0x4);
            MDrv_GE_SetOnePixelMode(GFX_CTX(psGFXInstPri), !(psGFXInstPri->GFXPrivate_g_apiGFXLocal.pGeChipProperty->bFourPixelModeStable));

            GE_Free_Resource(GFX_CTX(psGFXInstPri), FALSE);

            GFX_ERR(" [%s][%d] E_POWER_RESUME End\n", __FUNCTION__, 3622);
            u32Ret = GFX_SUCCESS;
            break;

        default:
            GFX_ERR("[%s][%d] Error Cmd=%d \n", __FUNCTION__, 3627, eCmd);
            u32Ret = GFX_FAIL;
            break;
    }

    return u32Ret;
}

MS_S32 Ioctl_GFX_CB(void *pInstance, void *pArgs)
{
    EN_GFX_CB_MODE eCmd;
    GFX_CB_ARGS *pGFXCBArg = (GFX_CB_ARGS *)pArgs;
    GFX_Result u32Ret;
    GFX_INSTANT_PRIVATE *psGFXInstPri = NULL;
    UtopiaInstanceGetPrivate(pInstance, (void **)&psGFXInstPri);
    _API_GE_ENTRY(GFX_CTX(psGFXInstPri));

    eCmd = pGFXCBArg->eGFX_CBType;

    switch (eCmd)
    {
        case E_CB_GETFONT:
            psGFXInstPri->GFXPrivate_g_apiGFXLocal.fpGetFont = (void (*)(MS_S8, GE_FontInfo *))pGFXCBArg->pGFX_CBInfo;
            u32Ret = GFX_SUCCESS;
            break;

        case E_CB_GETBMP:
            psGFXInstPri->GFXPrivate_g_apiGFXLocal.fpGetBMP = (void (*)(MS_S16, GE_BitmapInfo *))pGFXCBArg->pGFX_CBInfo;
            u32Ret = GFX_SUCCESS;
            break;

        default:
            GFX_ERR("[%s][%d] Error Cmd=%d \n", __FUNCTION__, 3659, eCmd);
            u32Ret = GFX_FAIL;
            break;
    }

    _API_GE_RETURN(GFX_CTX(psGFXInstPri), MapRet(u32Ret));
    return MapRet(u32Ret);
}

MS_S32 Ioctl_GFX_MISC(void *pInstance, void *pArgs)
{
    EN_GFX_MISC_MODE eCmd;
    GFX_MISC_ARGS *pGFXMISCArg = (GFX_MISC_ARGS *)pArgs;
    GFX_ClearFrameBuffer *pGFXClearFrame;
    GFX_SetLinePattern *pGFXSetLinePattern;
    GFX_SetStrBltSckType *pStrBltSckType;
    MS_U32 *pLevel;
    MS_BOOL *pIsHK;
    MS_BOOL *pbPatch;
    MS_U8 *pALB1555;
    MS_U16 *pSCoeff;
    GFX_Result u32Ret = GFX_FAIL;
    GFX_INSTANT_PRIVATE *psGFXInstPri = NULL;
    UtopiaInstanceGetPrivate(pInstance, (void **)&psGFXInstPri);

    eCmd = pGFXMISCArg->eGFX_MISCType;

    if (eCmd == E_MISC_EXIT)
    {
        MDrv_GE_Exit(pInstance);
        return GFX_SUCCESS;
    }

    _API_GE_ENTRY(GFX_CTX(psGFXInstPri));

    switch (eCmd)
    {
        case E_MISC_CLEAR_FRAME_BY_WORLD:
            pGFXClearFrame = (GFX_ClearFrameBuffer *)pGFXMISCArg->pGFX_Info;
            MApi_GFX_ClearFrameBufferByWord_U02(pInstance, pGFXClearFrame->StrAddr, pGFXClearFrame->length, pGFXClearFrame->ClearValue);
            u32Ret = GFX_SUCCESS;
            break;

        case E_MISC_CLEAR_FRAME:
            pGFXClearFrame = (GFX_ClearFrameBuffer *)pGFXMISCArg->pGFX_Info;
            MApi_GFX_ClearFrameBuffer_U02(pInstance, pGFXClearFrame->StrAddr, pGFXClearFrame->length, (MS_U8)pGFXClearFrame->ClearValue);
            u32Ret = GFX_SUCCESS;
            break;

        case E_MISC_LINE_PATTERN_RESET:
            MDrv_GE_ResetLinePattern(GFX_CTX(psGFXInstPri));
            u32Ret = GFX_SUCCESS;
            break;

        case E_MISC_LINE_PATTERN:
            pGFXSetLinePattern = (GFX_SetLinePattern *)pGFXMISCArg->pGFX_Info;
            MApi_GFX_Set_Line_Pattern_U02(pInstance, pGFXSetLinePattern->enable, pGFXSetLinePattern->linePattern, pGFXSetLinePattern->repeatFactor);
            u32Ret = GFX_SUCCESS;
            break;

        case E_MISC_BEGINE_DRAW:
            MApi_GFX_BeginDraw_U02(pInstance);
            u32Ret = GFX_SUCCESS;
            break;

        case E_MISC_END_DRAW:
            MApi_GFX_EndDraw_U02(pInstance);
            u32Ret = GFX_SUCCESS;
            break;

        case E_MISC_DEBUG_LEVEL:
            pLevel = (MS_U32 *)pGFXMISCArg->pGFX_Info;
            MApi_GFX_SetDbgLevel_U02(pInstance, *pLevel);
            u32Ret = GFX_SUCCESS;
            break;

        case E_MISC_SET_HK:
            pIsHK = (MS_BOOL *)pGFXMISCArg->pGFX_Info;
            MApi_GFX_SetHK_U02(pInstance, *pIsHK);
            u32Ret = GFX_SUCCESS;
            break;

        case E_MISC_GET_HK:
            pIsHK = (MS_BOOL *)pGFXMISCArg->pGFX_Info;
            MApi_GFX_GetHK_U02(pInstance, pIsHK);
            u32Ret = GFX_SUCCESS;
            break;

        case E_MISC_PATCH_MODE:
            pbPatch = (MS_BOOL *)pGFXMISCArg->pGFX_Info;
            psGFXInstPri->GFXPrivate_g_apiGFXLocal._bPatchMode = *pbPatch;
            u32Ret = GFX_SUCCESS;
            break;

        case E_MISC_STR_BLT_SCK_TYPE:
            pStrBltSckType = (GFX_SetStrBltSckType *)pGFXMISCArg->pGFX_Info;
            MApi_GFX_SetStrBltSckType_U02(pInstance, pStrBltSckType->type, &pStrBltSckType->color);
            u32Ret = GFX_SUCCESS;
            break;

        case E_MISC_SET_ALB_1555:
            pALB1555 = (MS_U8 *)pGFXMISCArg->pGFX_Info;
            MApi_GFX_SetAlpha_ARGB1555_U02(pInstance, *pALB1555);
            u32Ret = GFX_SUCCESS;
            break;

        case E_MISC_GET_ALB_1555:
            pALB1555 = (MS_U8 *)pGFXMISCArg->pGFX_Info;
            MApi_GFX_GetAlpha_ARGB1555_U02(pInstance, pALB1555);
            u32Ret = GFX_SUCCESS;
            break;

        case E_MISC_SET_ALBThr_1555:
            pALB1555 = (MS_U8 *)pGFXMISCArg->pGFX_Info;
            MApi_GFX_SetAlphaThr_ARGB1555_U02(pInstance, *pALB1555);
            u32Ret = GFX_SUCCESS;
            break;

        case E_MISC_GET_ALBThr_1555:
            pALB1555 = (MS_U8 *)pGFXMISCArg->pGFX_Info;
            MApi_GFX_GetAlphaThr_ARGB1555_U02(pInstance, pALB1555);
            u32Ret = GFX_SUCCESS;
            break;

        case E_MISC_SET_SCALLCOEFF:
            pSCoeff = (MS_U16 *)pGFXMISCArg->pGFX_Info;
            MDrv_SetBltScaleCoeff(*pSCoeff);
            break;

        case E_MISC_GET_SCALLCOEFF:
            pSCoeff = (MS_U16 *)pGFXMISCArg->pGFX_Info;
            MDrv_GetBltScaleCoeff(pSCoeff);
            break;

        default:
            GFX_ERR("[%s][%d] Error Cmd=%d \n", __FUNCTION__, 3794, eCmd);
            u32Ret = GFX_FAIL;
            break;
    }

    _API_GE_RETURN(GFX_CTX(psGFXInstPri), MapRet(u32Ret));
    return MapRet(u32Ret);
}

MS_S32 Ioctl_GFX_TLB(void *pInstance, void *pArgs)
{
    GFX_TLB_ARGS *pGFXTLB = (GFX_TLB_ARGS *)pArgs;
    EN_GFX_TLB_CMD en_cmd;
    GFX_Result u32Ret = GFX_FAIL;
    GFX_SetTLB_Addr *pGFX_SetTLB_Addr;
    MS_BOOL *tlb_flush;
    MS_U16 *u16tag;
    GFX_INSTANT_PRIVATE *psGFXInstPri = NULL;
    UtopiaInstanceGetPrivate(pInstance, (void **)&psGFXInstPri);
    _API_GE_ENTRY(GFX_CTX(psGFXInstPri));

    en_cmd = pGFXTLB->en_cmd;

    switch (en_cmd)
    {
        case E_GFX_TLB_SET_MODE:
            GFX_CTX(psGFXInstPri)->pBufInfo.tlbmode = (GE_TLB_Mode)pGFXTLB->TLB_mode;
            u32Ret = GFX_SUCCESS;
            break;

        case E_GFX_TLB_SET_ADDR:
            pGFX_SetTLB_Addr = (GFX_SetTLB_Addr *)pGFXTLB->psetting;
            GFX_CTX(psGFXInstPri)->pBufInfo.tlbsrcaddr = pGFX_SetTLB_Addr->tlb_src_addr;
            GFX_CTX(psGFXInstPri)->pBufInfo.tlbdstaddr = pGFX_SetTLB_Addr->tlb_dst_addr;
            u32Ret = GFX_SUCCESS;
            break;

        case E_GFX_TLB_FLUSH_TABLE:
            tlb_flush = (MS_BOOL *)pGFXTLB->psetting;
            GFX_CTX(psGFXInstPri)->pBufInfo.bEnflushtlbtable = *tlb_flush;
            u32Ret = GFX_SUCCESS;
            break;

        case E_GFX_TLB_TAG:
            u16tag = (MS_U16 *)pGFXTLB->psetting;
            MDrv_GE_SetTLBTag(GFX_CTX(psGFXInstPri), *u16tag);
            u32Ret = GFX_SUCCESS;
            break;

        default:
            GFX_ERR("[%s][%d] Error Cmd=%d \n", __FUNCTION__, 3848, en_cmd);
            u32Ret = GFX_FAIL;
            break;
    }

    _API_GE_RETURN(GFX_CTX(psGFXInstPri), MapRet(u32Ret));
    return MapRet(u32Ret);
}

MS_S32 Ioctl_GFX_DrawOval(void *pInstance, void *pArgs)
{
    GFX_DRAW_OVAL_ARGS *pGFXOvalDraw = (GFX_DRAW_OVAL_ARGS *)pArgs;
    GFX_Set_DrawOvalInfo *pGFXOvalInfo;
    GFX_Result u32Ret;
    GFX_INSTANT_PRIVATE *psGFXInstPri = NULL;
    UtopiaInstanceGetPrivate(pInstance, (void **)&psGFXInstPri);
    _API_GE_ENTRY(GFX_CTX(psGFXInstPri));

    pGFXOvalInfo = (GFX_Set_DrawOvalInfo *)pGFXOvalDraw->psetting;

    MDrv_GE_SetTLBMode(GFX_CTX(psGFXInstPri), GFX_CTX(psGFXInstPri)->pBufInfo.tlbmode);

    if (GFX_CTX(psGFXInstPri)->pBufInfo.bEnflushtlbtable)
    {
        MDrv_GE_TLBFlushTable(GFX_CTX(psGFXInstPri), TRUE);
    }

    if ((GFX_CTX(psGFXInstPri)->pBufInfo.tlbmode == E_GE_TLB_DST) || (GFX_CTX(psGFXInstPri)->pBufInfo.tlbmode == E_GE_TLB_SRC_DST))
    {
        MDrv_GE_SetTLBDstBaseAddr(GFX_CTX(psGFXInstPri), GFX_CTX(psGFXInstPri)->pBufInfo.tlbdstaddr);
    }

    GFX_SetFireInfo(pInstance, pGFXOvalInfo->pFireInfo);

    u32Ret = MApi_GFX_DrawOval_U02(pInstance, pGFXOvalInfo->pDrawOvalInfo);

    if (GFX_CTX(psGFXInstPri)->pBufInfo.bEnflushtlbtable)
    {
        MDrv_GE_TLBFlushTable(GFX_CTX(psGFXInstPri), FALSE);
        GFX_CTX(psGFXInstPri)->pBufInfo.bEnflushtlbtable = FALSE;
    }

    _API_GE_RETURN(GFX_CTX(psGFXInstPri), MapRet(u32Ret));
    return MapRet(u32Ret);
}

inline MS_U32 GFXStr(MS_U32 u32PowerState, void *pModule)
{
    MS_U32 u32Return = UTOPIA_STATUS_FAIL;

    switch (u32PowerState)
    {
        case E_POWER_SUSPEND:
            GFX_ERR("[%s][%d] Kernel STR Suspend Start!!!!!\n", __FUNCTION__, 3901);
            MDrv_GE_STR_SetPowerState((EN_POWER_MODE)u32PowerState, pModule);
            GFX_ERR("[%s][%d] Kernel STR Suspend End!!!!!\n", __FUNCTION__, 3903);
            u32Return = UTOPIA_STATUS_SUCCESS;
            break;
        case E_POWER_RESUME:
            GFX_ERR("[%s][%d] Kernel STR Resume Start!!!!!\n", __FUNCTION__, 3907);
            MDrv_GE_STR_SetPowerState((EN_POWER_MODE)u32PowerState, pModule);
            GFX_ERR("[%s][%d] Kernel STR Resume End!!!!!\n", __FUNCTION__, 3909);
            u32Return = UTOPIA_STATUS_SUCCESS;
            break;
        default:
            GFX_ERR("[%s][%d] PowerState:%tx not Implement now!!!\n", __FUNCTION__, 3913, u32PowerState);
            break;
    }

    return u32Return;
}

void GFXRegisterToUtopia(FUtopiaOpen ModuleType)
{
    void *pUtopiaModule = NULL;
    void *psResource = NULL;

    UtopiaModuleCreate(MODULE_GFX, 8, &pUtopiaModule);
    UtopiaModuleRegister(pUtopiaModule);
    UtopiaModuleSetupFunctionPtr(pUtopiaModule, (FUtopiaOpen)GFXOpen, (FUtopiaClose)GFXClose, (FUtopiaIOctl)GFXIoctl);

    UtopiaModuleSetupSTRFunctionPtr(pUtopiaModule, (FUtopiaSTR)GFXStr);
    UtopiaModuleSetSTRPrivate(pUtopiaModule, 0x604);

    UtopiaModuleAddResourceStart(pUtopiaModule, 0);
    UtopiaResourceCreate("ge0", sizeof(GFX_Resource_PRIVATE), &psResource);
    UtopiaResourceRegister(pUtopiaModule, psResource, 0);
    UtopiaModuleAddResourceEnd(pUtopiaModule, 0);
}

MS_U32 GFXOpen(void **ppInstance, const void *const pAttribute)
{
    UtopiaInstanceCreate(sizeof(GFX_INSTANT_PRIVATE), ppInstance);

    return UTOPIA_STATUS_SUCCESS;
}

MS_S32 Ioctl_GFX_EnableInterrupt(void *pInstance, void *pArgs)
{
    GFX_INSTANT_PRIVATE *psGFXInstPri = NULL;
    UtopiaInstanceGetPrivate(pInstance, (void **)&psGFXInstPri);

    MDrv_GE_EnableInterrupt(GFX_CTX(psGFXInstPri));
    return UTOPIA_STATUS_SUCCESS;
}

MS_S32 Ioctl_GFX_ClearInterrupt(void *pInstance, void *pArgs)
{
    GFX_INSTANT_PRIVATE *psGFXInstPri = NULL;
    UtopiaInstanceGetPrivate(pInstance, (void **)&psGFXInstPri);
    MDrv_GE_ClearInterrupt(GFX_CTX(psGFXInstPri));
    return UTOPIA_STATUS_SUCCESS;
}

MS_S32 Ioctl_GFX_DisableInterrupt(void *pInstance, void *pArgs)
{
    GFX_INSTANT_PRIVATE *psGFXInstPri = NULL;
    UtopiaInstanceGetPrivate(pInstance, (void **)&psGFXInstPri);

    MDrv_GE_DisableInterrupt(GFX_CTX(psGFXInstPri));
    return UTOPIA_STATUS_SUCCESS;
}

MS_S32 Ioctl_GFX_TagIsFinish(void *pInstance, void *pArgs)
{
    GFX_Get_TagId_Status *pTagIdStatus = (GFX_Get_TagId_Status *)pArgs;
    GFX_INSTANT_PRIVATE *psGFXInstPri = NULL;
    UtopiaInstanceGetPrivate(pInstance, (void **)&psGFXInstPri);

    *pTagIdStatus->pbFinished = MDrv_GE_TagFinish(GFX_CTX(psGFXInstPri), pTagIdStatus->tagId);
    return UTOPIA_STATUS_SUCCESS;
}

MS_S32 Ioctl_GFX_SupportInterrupt(void *pInstance, void *pArgs)
{
    GFX_Get_Support_INT *pSupportGEInt = (GFX_Get_Support_INT *)pArgs;
    GFX_INSTANT_PRIVATE *psGFXInstPri = NULL;
    UtopiaInstanceGetPrivate(pInstance, (void **)&psGFXInstPri);

    *pSupportGEInt->pbSupport = MDrv_GE_SupportInterrupt(GFX_CTX(psGFXInstPri));
    return UTOPIA_STATUS_SUCCESS;
}

void Ioctl_GFX_GetIrqNum(void *pInstance, MS_U32 *u32IrqNum)
{
    MDrv_GE_GetIsrNum(u32IrqNum);
}

MS_U32 GFXIoctl(void *pInstance, MS_U32 u32Cmd, void *pArgs)
{
    if (pInstance == NULL)
    {
        GFX_ERR("[%s:%s:%d]GFXIoctl's pInstance =NULL\n", GFXIOCTL_SRC_FILE, __FUNCTION__, 4024);
        return UTOPIA_STATUS_ERR_NOT_AVAIL;
    }

    switch (u32Cmd)
    {
        case MAPI_CMD_GFX_INIT:
            Ioctl_GFX_Init(pInstance, pArgs);
            break;

        case MAPI_CMD_GFX_GET_INFO:
            Ioctl_GFX_GetInfo(pInstance, pArgs);
            break;

        case MAPI_CMD_GFX_GET_CAPS:
            Ioctl_GFX_GetCaps(pInstance, pArgs);
            break;

        case MAPI_CMD_GFX_LINEDRAW:
            Ioctl_GFX_LineDraw(pInstance, pArgs);
            break;

        case MAPI_CMD_GFX_RECTFILL:
            Ioctl_GFX_RectFill(pInstance, pArgs);
            break;

        case MAPI_CMD_GFX_TRIFILL:
            Ioctl_GFX_TriFill(pInstance, pArgs);
            break;

        case MAPI_CMD_GFX_SPANFILL:
            Ioctl_GFX_SpanFill(pInstance, pArgs);
            break;

        case MAPI_CMD_GFX_BITBLT:
            Ioctl_GFX_BitBlt(pInstance, pArgs);
            break;

        case MAPI_CMD_GFX_TWOSRCBITBLT:
            Ioctl_GFX_TwoSrcBitBlt(pInstance, pArgs);
            break;

        case MAPI_CMD_GFX_SET_ABL:
            Ioctl_GFX_SetABL(pInstance, pArgs);
            break;

        case MAPI_CMD_GFX_SET_CONFIG:
            Ioctl_GFX_SetConfig(pInstance, pArgs);
            break;

        case MAPI_CMD_GFX_GET_CONFIG:
            return (Ioctl_GFX_GetConfig(pInstance, pArgs) == UTOPIA_STATUS_SUCCESS);

        case MAPI_CMD_GFX_BITMAP:
            Ioctl_GFX_Bitmap(pInstance, pArgs);
            break;

        case MAPI_CMD_GFX_FONT:
            Ioctl_GFX_Font(pInstance, pArgs);
            break;

        case MAPI_CMD_GFX_POWERSTATE:
            Ioctl_GFX_PowerState(pInstance, pArgs);
            break;

        case MAPI_CMD_GFX_CB:
            Ioctl_GFX_CB(pInstance, pArgs);
            break;

        case MAPI_CMD_GFX_MISC:
            Ioctl_GFX_MISC(pInstance, pArgs);
            break;

        case MAPI_CMD_GFX_TLB:
            Ioctl_GFX_TLB(pInstance, pArgs);
            break;

        case MAPI_CMD_GFX_DRAW_OVAL:
            Ioctl_GFX_DrawOval(pInstance, pArgs);
            break;

        case MAPI_CMD_GFX_ENABLE_INTERRUPT:
            Ioctl_GFX_EnableInterrupt(pInstance, pArgs);
            break;

        case MAPI_CMD_GFX_DISABLE_INTERRUPT:
            Ioctl_GFX_DisableInterrupt(pInstance, pArgs);
            break;

        case MAPI_CMD_GFX_CLEAR_INTERRUPT:
            Ioctl_GFX_ClearInterrupt(pInstance, pArgs);
            break;

        case MAPI_CMD_GFX_TAGID_IS_FINISH:
            Ioctl_GFX_TagIsFinish(pInstance, pArgs);
            break;

        case MAPI_CMD_GFX_SUPPORT_INTERRUPT:
            Ioctl_GFX_SupportInterrupt(pInstance, pArgs);
            break;

        default:
            GFX_ERR("[%s][%d]\n", __FUNCTION__, 4125);
            break;
    }

    return UTOPIA_STATUS_SUCCESS;
}

MS_U32 GFXClose(void *pInstance)
{
    GFX_ERR("\n[GFX INFO] GFX close");
    UtopiaInstanceDelete(pInstance);

    return TRUE;
}
