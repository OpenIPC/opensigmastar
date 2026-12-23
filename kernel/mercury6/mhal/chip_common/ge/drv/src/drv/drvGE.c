#include "../../../../common/mhal_common.h"
#include "../../pub/MsDevice.h"
#include "cam_os_wrapper.h"
#include "../../inc/drv_ge_os.h"
#include "include/drvGE.h"
#include "../../../hal/mercury6/include/halGE.h"
#include "include/drvGE_private.h"

#ifndef TRUE
#define TRUE                        1
#endif
#ifndef FALSE
#define FALSE                       0
#endif

#define GE_D_DBUG(fmt, args...)     CamOsPrintf("[Utopia][GE DRV]: " fmt, ##args)

#define GE_CTX_INIT_MAGIC           0x55AABEEF
#define GE_PALETTE_NUM              256
#define GE_INTENSITY_NUM            16

#define REG_GE_EN                   0x0000
#define REG_GE_CFG                  0x0001
#define REG_GE_TH                   0x0003
#define REG_GE_ROP2                 0x0010
#define REG_GE_BLEND                0x0011
#define REG_GE_ALPHA                0x0012
#define REG_GE_ALPHA_CONST          0x0013
#define REG_GE_SCK_HTH_L            0x0014
#define REG_GE_SCK_HTH_H            0x0015
#define REG_GE_SCK_LTH_L            0x0016
#define REG_GE_SCK_LTH_H            0x0017
#define REG_GE_DCK_HTH_L            0x0018
#define REG_GE_DCK_HTH_H            0x0019
#define REG_GE_DCK_LTH_L            0x001A
#define REG_GE_DCK_LTH_H            0x001B
#define REG_GE_OP_MODE              0x001C
#define REG_GE_ATEST_TH             0x001D
#define REG_GE_YUV_MODE             0x001F
#define REG_GE_SRC_BASE_L           0x0020
#define REG_GE_SRC_BASE_H           0x0021
#define REG_GE_DST_BASE_L           0x0026
#define REG_GE_DST_BASE_H           0x0027
#define REG_GE_VCMDQ_BASE_L         0x0028
#define REG_GE_VCMDQ_BASE_H         0x0029
#define REG_GE_VCMDQ_SIZE           0x002A
#define REG_GE_CLUT_L               0x002D
#define REG_GE_CLUT_H               0x002E
#define REG_GE_CLUT_CTRL            0x002F
#define REG_GE_SRC_PITCH            0x0030
#define REG_GE_TAG                  0x0032
#define REG_GE_DST_PITCH            0x0033
#define REG_GE_FMT                  0x0034
#define REG_GE_I0_C_L               0x0035
#define REG_GE_I0_C_H               0x0036
#define REG_GE_CLIP_L               0x0055
#define REG_GE_CLIP_R               0x0056
#define REG_GE_CLIP_T               0x0057
#define REG_GE_CLIP_B               0x0058
#define REG_GE_ROT_MODE             0x0059
#define REG_GE_STBB_CK_L            0x005C
#define REG_GE_STBB_CK_H            0x005D
#define REG_GE_CMD                  0x0060
#define REG_GE_LINE_DELTA           0x0061
#define REG_GE_LINE_STYLE           0x0062
#define REG_GE_LINE_LENGTH          0x0063
#define REG_GE_STBB_DX              0x0064
#define REG_GE_STBB_DY              0x0065
#define REG_GE_ITALIC_OFFSET        0x0066
#define REG_GE_ITALIC_DELTA         0x0067
#define REG_GE_PRIM_V0_X            0x0068
#define REG_GE_PRIM_V0_Y            0x0069
#define REG_GE_PRIM_V1_X            0x006A
#define REG_GE_PRIM_V1_Y            0x006B
#define REG_GE_PRIM_V2_X            0x006C
#define REG_GE_PRIM_V2_Y            0x006D
#define REG_GE_STBB_WIDTH           0x006E
#define REG_GE_STBB_HEIGHT          0x006F
#define REG_GE_PRIM_C_L             0x0070
#define REG_GE_PRIM_C_H             0x0071
#define REG_GE_PRIM_RDX_L           0x0072
#define REG_GE_PRIM_RDX_H           0x0073
#define REG_GE_PRIM_RDY_L           0x0074
#define REG_GE_PRIM_RDY_H           0x0075
#define REG_GE_PRIM_GDX_L           0x0076
#define REG_GE_PRIM_GDX_H           0x0077
#define REG_GE_PRIM_GDY_L           0x0078
#define REG_GE_PRIM_GDY_H           0x0079
#define REG_GE_PRIM_BDX_L           0x007A
#define REG_GE_PRIM_BDX_H           0x007B
#define REG_GE_PRIM_BDY_L           0x007C
#define REG_GE_PRIM_BDY_H           0x007D
#define REG_GE_PRIM_ADX             0x007E
#define REG_GE_PRIM_ADY             0x007F

#define GE_EN_GE                    0x0001
#define GE_EN_DITHER                0x0002
#define GE_EN_BLEND                 0x0004
#define GE_EN_ASCK                  0x0008
#define GE_EN_ADCK                  0x0010
#define GE_EN_ROP2                  0x0020
#define GE_EN_SCK                   0x0040
#define GE_EN_DCK                   0x0080
#define GE_EN_LINEPAT               0x0100
#define GE_EN_DFB_BLD               0x0400
#define GE_EN_ACMP                  0x0800
#define GE_EN_ATEST                 0x1000
#define GE_EN_ONE_PIXEL_MODE        0x8000

#define GE_CFG_VCMDQ                0x0002
#define GE_CFG_BLT_STRETCH          0x0010
#define GE_CFG_BLT_ITALIC           0x0040
#define GE_CFG_SPLIT_MODE           0x4000

#define GE_YUV_SRC_MIU2             0x2000
#define GE_YUV_DST_MIU2             0x4000

#define GE_LINEPAT_RST              0x0100
#define GE_CLUT_WR                  0x0100

#define GE_PRIM_LINE                0x0010
#define GE_PRIM_RECT                0x0030
#define GE_PRIM_BITBLT              0x0040
#define GE_SRC_DIR_X_INV            0x0080
#define GE_SRC_DIR_Y_INV            0x0100
#define GE_DST_DIR_X_INV            0x0200
#define GE_DST_DIR_Y_INV            0x0400
#define GE_LINE_GRADIENT            0x0800
#define GE_RECT_GRADIENT_X          0x1000
#define GE_RECT_GRADIENT_Y          0x2000
#define GE_STRETCH_NEAREST          0x4000
#define GE_STRETCH_BITBLT           0x8000
#define GE_LINE_MAJOR_Y             0x8000

#define GE_FMT_I8                   0x0004
#define GE_FMT_ARGB1555             0x0009
#define GE_FMT_ARGB1555_DST         0x000C

typedef struct
{
    MS_U32 u32BlitFlags;
    MS_U32 u32TrapeHeight;
    MS_U32 u32SrcX;
    MS_U32 u32SrcY;
    MS_U32 u32SrcW;
    MS_U32 u32SrcH;
    MS_S32 s32DeltaSrcX;
    MS_S32 s32DeltaSrcY;
    MS_U32 u32DstX0;
    MS_U32 u32DstY0;
    MS_U32 u32DstX1;
    MS_U32 u32DstY1;
    MS_S32 s32DeltaDstX0;
    MS_S32 s32DeltaDstY0;
    MS_S32 s32DeltaDstX1;
    MS_U32 s32DeltaDstY1;
} GE_TrapeBatchBlitObj;

typedef struct
{
    MS_U32 u32FillFlags;
    MS_U32 u32TrapeHeight;
    MS_U32 u32ColorS;
    MS_U32 u32ColorE;
    MS_S32 s32ColorDeltaB;
    MS_S32 s32ColorDeltaG;
    MS_S32 s32ColorDeltaR;
    MS_S32 s32ColorDeltaA;
    MS_U32 u32DstX0;
    MS_U32 u32DstY0;
    MS_U32 u32DstX1;
    MS_U32 u32DstY1;
    MS_S32 s32DeltaDstX0;
    MS_S32 s32DeltaDstY0;
    MS_S32 s32DeltaDstX1;
    MS_U32 s32DeltaDstY1;
} GE_TrapeBatchFillObj;

static void GE_BeginDraw(GE_Context *pGECtx, MS_BOOL bHWSemLock);
static void GE_EndDraw(GE_Context *pGECtx, MS_BOOL bHWSemLock);
static MS_BOOL GE_FastClip(GE_Context *pGECtx, MS_U16 x0, MS_U16 y0, MS_U16 x1, MS_U16 y1);
static MS_BOOL GE_FastClipTrapezoid(GE_Context *pGECtx, MS_U16 u16X0, MS_U16 u16Y0, MS_U16 u16X1, MS_U16 u16Y1, MS_U16 u16DeltaTop, MS_U16 u16DeltaBottom, MS_BOOL bYTrapezoid);
static MS_BOOL GE_RectOverlap(GE_CTX_LOCAL *pGECtxLocal, GE_Rect *rect0, GE_DstBitBltType *rect1);
static MS_BOOL GE_TrapezoidOverlap(GE_Rect *pGeRect, GE_Trapezoid *pGeTrapezoid);
static MS_U16 GE_GetFmt(GE_BufFmt fmt);
MS_U32 GE_Divide2Fixed(MS_U16 u16x, MS_U16 u16y, MS_U8 nInteger, MS_U8 nFraction, MS_U16 mole);
static void GE_CalcColorDelta(MS_U32 color0, MS_U32 color1, MS_U16 ratio, GE_ColorDelta *delta);
static void GE_NormalizeTrapezoidDef(GE_Trapezoid *pGeTrapezoid, GE_Normalized_Trapezoid *pGeNormTrapezoid, MS_BOOL bYTrapezoid);
static GE_Result GE_SetPalette(GE_CTX_LOCAL *pGECtxLocal);
static GE_Result GE_Restore_PaletteContext(GE_CTX_LOCAL *pGECtxLocal);
static GE_Result GE_TrapezoidBlitEx(GE_CTX_LOCAL *pGECtxLocal, GE_TrapeBatchBlitObj *pTrapeBatchBlitObj);
static GE_Result GE_TrapezoidBlit(GE_CTX_LOCAL *pGECtxLocal, GE_Rect *pSrcRect, GE_Normalized_Trapezoid *pGENormTrapezoid, MS_U32 u32Flags, GE_ScaleInfo *pScaleinfo);
static GE_Result GE_TrapezoidFillEx(GE_CTX_LOCAL *pGECtxLocal, GE_TrapeBatchFillObj *pTrapeBatchFillObj);
static GE_Result GE_TrapezoidFill(GE_CTX_LOCAL *pGECtxLocal, MS_BOOL bYTrapezoid, GE_Normalized_Trapezoid *pGENormTrapezoid, MS_U32 u32ColorS, MS_U32 u32ColorE, GE_ColorDelta *pColorDeltaX, GE_ColorDelta *pColorDeltaY);
GE_Result GE_Get_Resource(GE_Context *pGECtx, MS_BOOL bHWSemLock);
GE_Result GE_Free_Resource(GE_Context *pGECtx, MS_BOOL bHWSemLock);
GE_Result MDrv_GE_Get_Semaphore(GE_Context *pGECtx, MS_U32 u32RPoolID);
GE_Result MDrv_GE_Free_Semaphore(GE_Context *pGECtx, MS_U32 u32RPoolID);
GE_Result MDrv_GE_Reset(GE_Context *pGECtx);
GE_Result MDrv_GE_SetDither(GE_Context *pGECtx, MS_BOOL enable);
GE_Result MDrv_GE_SetOnePixelMode(GE_Context *pGECtx, MS_BOOL enable);
GE_Result MDrv_GE_SetSrcColorKey(GE_Context *pGECtx, MS_BOOL enable, GE_CKOp eCKOp, MS_U32 ck_low, MS_U32 ck_high);
GE_Result MDrv_GE_SetDstColorKey(GE_Context *pGECtx, MS_BOOL enable, GE_CKOp eCKOp, MS_U32 ck_low, MS_U32 ck_high);
GE_Result MDrv_GE_SetIntensity(GE_Context *pGECtx, MS_U32 idx, MS_U32 color);
GE_Result MDrv_GE_GetIntensity(GE_Context *pGECtx, MS_U32 idx, MS_U32 *color);
GE_Result MDrv_GE_SetROP2(GE_Context *pGECtx, MS_BOOL enable, GE_Rop2 eRop2);
GE_Result MDrv_GE_SetLinePattern(GE_Context *pGECtx, MS_BOOL enable, MS_U8 pattern, GE_LinePatRep eRep);
GE_Result MDrv_GE_ResetLinePattern(GE_Context *pGECtx);
GE_Result MDrv_GE_SetAlphaBlend(GE_Context *pGECtx, MS_BOOL enable, GE_BlendOp eBlendOp);
GE_Result MDrv_GE_SetAlphaBlendCoef(GE_Context *pGECtx, GE_BlendOp eBlendOp);
GE_Result MDrv_GE_QueryDFBBldCaps(GE_Context *pGECtx, MS_U16 *pU16SupportedBldFlags);
GE_Result MDrv_GE_EnableDFBBlending(GE_Context *pGECtx, MS_BOOL enable);
GE_Result MDrv_GE_SetDFBBldFlags(GE_Context *pGECtx, MS_U16 u16DFBBldFlags);
GE_Result MDrv_GE_SetDFBBldOP(GE_Context *pGECtx, GE_DFBBldOP geSrcBldOP, GE_DFBBldOP geDstBldOP);
GE_Result MDrv_GE_SetDFBBldConstColor(GE_Context *pGECtx, GE_RgbColor geRgbColor);
GE_Result MDrv_GE_SetDFBBldSrcColorMask(GE_Context *pGECtx, GE_RgbColor geRgbColor);
GE_Result MDrv_GE_EnableTrapezoidAA(GE_Context *pGECtx, MS_BOOL bEnable);
GE_Result MDrv_GE_EnableTrapSubPixCorr(GE_Context *pGECtx, MS_BOOL bEnable);
GE_Result MDrv_GE_SetClipWindow(GE_Context *pGECtx, GE_Rect *rect);
GE_Result MDrv_GE_GetClipWindow(GE_Context *pGECtx, GE_Rect *rect);
GE_Result MDrv_GE_SetItalic(GE_Context *pGECtx, MS_U8 x_offset, MS_U8 y_offset, MS_U8 delta);
GE_Result MDrv_GE_SetAlphaConst(GE_Context *pGECtx, MS_U8 aconst);
GE_Result MDrv_GE_SetAlphaSrc(GE_Context *pGECtx, GE_AlphaSrc eAlphaSrc);
GE_Result MDrv_GE_SetAlphaCmp(GE_Context *pGECtx, MS_BOOL enable, GE_ACmpOp eACmpOp);
GE_Result MDrv_GE_SetAlphaTest(GE_Context *pGECtx, MS_BOOL enable, GE_ATestOp eATestOp, MS_U8 a_low, MS_U8 a_high);
GE_Result MDrv_GE_SetPalette(GE_Context *pGECtx, MS_U16 start, MS_U16 num, MS_U32 *palette);
GE_Result MDrv_GE_GetPalette(GE_Context *pGECtx, MS_U16 start, MS_U16 num, MS_U32 *palette);
GE_Result MDrv_GE_SetYUVMode(GE_Context *pGECtx, GE_YUVMode *mode);
GE_Result MDrv_GE_SetSrcBuffer(GE_Context *pGECtx, GE_BufFmt src_fmt, MS_U16 pix_width, MS_U16 pix_height, MS_PHY addr, MS_U16 pitch, MS_U32 flags);
GE_Result MDrv_GE_GetBufferInfo(GE_Context *pGECtx, GE_BufInfo *bufinfo);
GE_Result MDrv_GE_SetDstBuffer(GE_Context *pGECtx, GE_BufFmt dst_fmt, MS_U16 pix_width, MS_U16 pix_height, MS_PHY addr, MS_U16 pitch, MS_U32 flags);
GE_Result MDrv_GE_BitBltByTwoSourceBuffer(GE_Context *pGECtx, GE_BufFmt dst_fmt, GE_Rect *pSrc0Rect, GE_Rect *pSrc1Rect, GE_Rect *pDestRect, MS_PHY addr, MS_U16 pitch, MS_U32 flags, GE_ScaleInfo *scaleinfo);
GE_Result MDrv_GE_DrawLine(GE_Context *pGECtx, GE_Point *v0, GE_Point *v1, MS_U32 color, MS_U32 color2, MS_U32 flags, MS_U32 width);
GE_Result MDrv_GE_FillRect(GE_Context *pGECtx, GE_Rect *rect, MS_U32 color, MS_U32 color2, MS_U32 flags);
GE_Result MDrv_GE_FillTrapezoid(GE_Context *pGECtx, GE_Trapezoid *pGeTrapezoid, MS_U32 u32ColorS, MS_U32 u32ColorE, MS_U32 u32Flags);
GE_Result MDrv_GE_BitBltEX(GE_Context *pGECtx, GE_Rect *src, GE_DstBitBltType *dst, MS_U32 flags, GE_ScaleInfo *scaleinfo);
GE_Result MDrv_GE_BitBltEX_Trape(GE_Context *pGECtx, GE_Rect *pSrcRect, GE_DstBitBltType *pDstRect, MS_U32 u32Flags, GE_ScaleInfo *pScaleinfo);
GE_Result MDrv_SetBltScaleCoeff(MS_U16 coef);
GE_Result MDrv_GetBltScaleCoeff(MS_U16 *coef);
GE_Result MDrv_GE_WaitIdle(GE_Context *pGECtx);
static void GE_AtExit(void *pInstance);
void MDrv_GE_Exit(void *pInstance);
GE_Result MDrv_GE_Init(void *pInstance, GE_Config *cfg, GE_Context **ppGECtx);
GE_Result MDrv_GE_GetConfig(GE_Config *cfg);
GE_Result MDrv_GE_Chip_Proprity_Init(GE_Context *pGECtx, GE_CHIP_PROPERTY **ppGeChipPro);
GE_Result MDrv_GE_WriteProtect(GE_Context *pGECtx, MS_U8 miu, MS_PHY addr_low, MS_PHY addr_high, GE_WPType eWPType);
GE_Result MDrv_GE_PowerOff(GE_Context *pGECtx);
GE_Result MDrv_GE_GetFmtCaps(GE_Context *pGECtx, GE_BufFmt fmt, GE_BufType type, GE_FmtCaps *caps);
GE_Result MDrv_GE_SetAlpha_ARGB1555(GE_Context *pGECtx, MS_U8 coef);
GE_Result MDrv_GE_GetAlpha_ARGB1555(GE_Context *pGECtx, MS_U8 *coef);
GE_Result MDrv_GE_SetAlphaThr_ARGB1555(GE_Context *pGECtx, MS_U8 coef);
GE_Result MDrv_GE_GetAlphaThr_ARGB1555(GE_Context *pGECtx, MS_U8 *coef);
GE_Result MDrv_GE_SetTAGID(GE_Context *pGECtx, MS_U16 u16tag);
GE_Result MDrv_GE_GetTAGID(GE_Context *pGECtx, MS_U16 *u16tag);
GE_Result MDrv_GE_WaitTAGID(GE_Context *pGECtx, MS_U16 tagID);
GE_Result MDrv_GE_GetNextTAGID(GE_Context *pGECtx, MS_BOOL bStepTagBefore, MS_U16 *u16NextTagID);
GE_Result MDrv_GE_SetNextTAGID(GE_Context *pGECtx, MS_U16 *tagID);
GE_Result MDrv_GE_SetDbgLevel(GE_Context *pGECtx, MS_U32 level);
GE_Result MDrv_GE_GetInfo(GE_Context *pGECtx, GE_DbgInfo *dbg);
GE_Result MDrv_GE_GetStatus(GE_Context *pGECtx, MS_BOOL *bstatus);
GE_Result MDrv_GE_EnableVCmdQueue(GE_Context *pGECtx, MS_U16 blEnable);
GE_Result MDrv_GE_SetVCmdBuffer(GE_Context *pGECtx, MS_PHY PhyAddr, GE_VcmqBufSize enBufSize);
GE_Result MDrv_GE_SetVCmd_W_Thread(GE_Context *pGECtx, MS_U8 u8W_Threshold);
GE_Result MDrv_GE_SetVCmd_R_Thread(GE_Context *pGECtx, MS_U8 u8R_Threshold);
GE_Result MDrv_GE_GetLibVer(GE_Context *pGECtx, const MSIF_Version **ppVersion);
GE_Result MDrv_GE_SetStrBltSckType(GE_Context *pGECtx, GE_StretchCKType TYPE, MS_U32 *CLR);
GE_Result MDrv_GE_Get_GetHK(GE_Context *pGECtx, MS_BOOL *bIsHK);
GE_Result MDrv_GE_Set_SetHK(GE_Context *pGECtx, MS_BOOL bIsHK);
GE_Result MDrv_GE_DrawOval(GE_Context *pGECtx, GE_OVAL_FILL_INFO *pOval);
MS_U32 MDrv_GESTR_WaitIdle(void);
MS_U32 MDrv_GESTR_SetPalette(MS_U32 *GEPalette);
GE_Result MDrv_GE_SetPowerState(GE_Context *pGECtx, EN_POWER_MODE u16PowerState, void *pModule);
GE_Result MDrv_GE_STR_SetPowerState(EN_POWER_MODE u16PowerState, void *pModule);
GE_Result MDrv_GE_SetClock(GE_Context *pGECtx, MS_BOOL bEnable);
MS_BOOL _GE_TextOutPatch(GE_Context *pGECtx);
GE_Result MDrv_GE_SetTLBMode(GE_Context *pGECtx, GE_TLB_Mode tlb_type);
GE_Result MDrv_GE_GetTLBSRCADDR(GE_Context *pGECtx, MS_PHY *addr);
GE_Result MDrv_GE_GetTLBDSTADDR(GE_Context *pGECtx, MS_PHY *addr);
GE_Result MDrv_GE_SetTLBSrcBaseAddr(GE_Context *pGECtx, MS_PHY phyaddr);
GE_Result MDrv_GE_SetTLBDstBaseAddr(GE_Context *pGECtx, MS_PHY phyaddr);
GE_Result MDrv_GE_TLBFlushTable(GE_Context *pGECtx, MS_BOOL bEnable);
GE_Result MDrv_GE_SetTLBTag(GE_Context *pGECtx, MS_U16 tag);
GE_Result MDrv_GE_StopTLBFlush(GE_Context *pGECtx);
GE_Result MDrv_GE_SetBurstMiuLen(GE_Context *pGECtx, MS_BOOL bEnable, MS_U32 u32BurstLen);
GE_Result MDrv_GE_RestoreRegInfo(GE_Context *pGECtx, GE_RESTORE_REG_ACTION eRESTORE_ACTION, MS_U16 *value);
GE_Result MDrv_GE_EnableInterrupt(GE_Context *pGECtx);
GE_Result MDrv_GE_DisableInterrupt(GE_Context *pGECtx);
GE_Result MDrv_GE_ClearInterrupt(GE_Context *pGECtx);
MS_BOOL MDrv_GE_TagFinish(GE_Context *pGECtx, MS_U16 tagId);
MS_BOOL MDrv_GE_SupportInterrupt(GE_Context *pGECtx);
void MDrv_GE_GetIsrNum(u32 *u32IsrNum);

void *g_pGFXResource[2];

GE_CTX_SHARED g_drvGECtxShared;

DrvGeOsMutexConfig_t _gstDrvGeMutex;

static MSIF_Version _drv_ge_version =
{
    .DDI =
    {
        .tag = {'M', 'S', 'I', 'F'},
        .type = {'0', '0'},
        .customer = 0x0000,
        .model = 0x0000,
        .chip = 0x000F,
        .cpu = '1',
        .name = {'G', 'E', '_', '_'},
        .version = {'1', '7'},
        .build = {'0', '2'},
        .change = {'0', '0', '5', '5', '2', '5', '0', '9'},
        .os = '0',
    },
};

static MS_U32 __maybe_unused dbg_level = 0;

MS_BOOL bDither = FALSE;

static void GE_BeginDraw(GE_Context *pGECtx, MS_BOOL bHWSemLock)
{
    GE_CTX_LOCAL *pGECtxLocal = (GE_CTX_LOCAL *)pGECtx;

    if ((pGECtxLocal->u32CTXInitMagic == GE_CTX_INIT_MAGIC) && (pGECtxLocal->s32GEMutex >= 0))
    {
        if (pGECtxLocal->s32GE_Recursive_Lock_Cnt <= 0)
        {
            while (DrvGeOsObtainMutex(&_gstDrvGeMutex) == FALSE)
            {
                GE_D_DBUG("\033[0;31m [%s][%d] Obtian GE Mutex Fail \033[m;\n", __FUNCTION__, 416);
            }
            pGECtxLocal->s32GE_Recursive_Lock_Cnt++;
            if (pGECtxLocal->pSharedCtx->u32LstGEClientId != pGECtxLocal->u32GEClientId)
            {
                GE_Restore_HAL_Context(&pGECtxLocal->halLocalCtx, pGECtxLocal->pSharedCtx->bNotFirstInit);
                pGECtxLocal->pSharedCtx->u32LstGEClientId = pGECtxLocal->u32GEClientId;
            }
        }
        else
        {
            pGECtxLocal->s32GE_Recursive_Lock_Cnt++;
        }
    }
}

static void GE_EndDraw(GE_Context *pGECtx, MS_BOOL bHWSemLock)
{
    GE_CTX_LOCAL *pGECtxLocal = (GE_CTX_LOCAL *)pGECtx;

    if (pGECtxLocal->s32GE_Recursive_Lock_Cnt <= 0)
    {
        GE_D_DBUG("\nAssert in %s,%d\n", __FUNCTION__, 421);
        GE_D_DBUG("\nGE_RETURN: Fatal Error, No Mutex to release[Cnt=%td]\n", pGECtxLocal->s32GE_Recursive_Lock_Cnt);
    }
    if (--pGECtxLocal->s32GE_Recursive_Lock_Cnt <= 0)
    {
        while (DrvGeOsReleaseMutex(&_gstDrvGeMutex) == FALSE)
        {
            GE_D_DBUG("\033[0;31m [%s][%d] Release GE Mutex Fail \033[m;\n", __FUNCTION__, 421);
        }
    }
}

static MS_BOOL GE_FastClip(GE_Context *pGECtx, MS_U16 x0, MS_U16 y0, MS_U16 x1, MS_U16 y1)
{
    GE_CTX_LOCAL *pGECtxLocal = (GE_CTX_LOCAL *)pGECtx;

    if (((x0 < pGECtxLocal->u16ClipL) && (x1 < pGECtxLocal->u16ClipL)) ||
        ((x0 > pGECtxLocal->u16ClipR) && (x1 > pGECtxLocal->u16ClipR)) ||
        ((y0 < pGECtxLocal->u16ClipT) && (y1 < pGECtxLocal->u16ClipT)) ||
        ((y0 > pGECtxLocal->u16ClipB) && (y1 > pGECtxLocal->u16ClipB)))
    {
        return TRUE;
    }
    else
    {
        return FALSE;
    }
}

static MS_BOOL GE_FastClipTrapezoid(GE_Context *pGECtx, MS_U16 u16X0, MS_U16 u16Y0, MS_U16 u16X1, MS_U16 u16Y1, MS_U16 u16DeltaTop, MS_U16 u16DeltaBottom, MS_BOOL bYTrapezoid)
{
    GE_CTX_LOCAL *pGECtxLocal = (GE_CTX_LOCAL *)pGECtx;
    MS_U16 u16MinusX, u16MaxX, u16MinusY, u16MaxY;

    if (bYTrapezoid)
    {
        u16MinusX = u16X1;
        u16MaxX = u16X0;
        u16MinusY = (u16Y0 < u16Y1) ? u16Y0 : u16Y1;
        u16MaxY = ((u16Y0 + u16DeltaTop) > (u16Y1 + u16DeltaBottom)) ? (u16Y0 + u16DeltaTop) : (u16Y1 + u16DeltaBottom);
    }
    else
    {
        u16MinusX = (u16X0 < u16X1) ? u16X0 : u16X1;
        u16MaxX = ((u16X0 + u16DeltaTop) > (u16X1 + u16DeltaBottom)) ? (u16X0 + u16DeltaTop) : (u16X1 + u16DeltaBottom);
        u16MinusY = u16Y0;
        u16MaxY = u16Y1;
    }

    if ((u16MaxX < pGECtxLocal->u16ClipL) || (u16MinusX > pGECtxLocal->u16ClipR) ||
        (u16MaxY < pGECtxLocal->u16ClipT) ||
        (u16MinusY > pGECtxLocal->u16ClipB))
    {
        return TRUE;
    }

    return FALSE;
}

static MS_BOOL GE_RectOverlap(GE_CTX_LOCAL *pGECtxLocal, GE_Rect *rect0, GE_DstBitBltType *rect1)
{
    if ((pGECtxLocal->PhySrcAddr == pGECtxLocal->PhyDstAddr) && (rect1->dstblk.x <= (rect0->x + rect0->width - 1)) &&
        (rect0->x <= (rect1->dstblk.x + rect1->dstblk.width - 1)) &&
        (rect1->dstblk.y <= (rect0->y + rect0->height - 1)) &&
        (rect0->y <= (rect1->dstblk.y + rect1->dstblk.height - 1)))
    {
        return TRUE;
    }

    return FALSE;
}

static MS_BOOL GE_TrapezoidOverlap(GE_Rect *pGeRect, GE_Trapezoid *pGeTrapezoid)
{
    MS_U16 u16DeltaX, u16DeltaY;
    MS_U16 u16MinorX, u16MajorX, u16MinorY, u16MajorY;
    MS_U16 u16CheckMinorX0, u16CheckMinorX1, u16CheckMajorX0, u16CheckMajorX1;

    u16MinorX = (pGeTrapezoid->u16X0 < pGeTrapezoid->u16X1) ? pGeTrapezoid->u16X0 : pGeTrapezoid->u16X1;
    u16MajorX = (pGeTrapezoid->u16X0 < pGeTrapezoid->u16X1) ? pGeTrapezoid->u16X1 : pGeTrapezoid->u16X0;
    u16MinorY = (pGeTrapezoid->u16Y0 < pGeTrapezoid->u16Y1) ? pGeTrapezoid->u16Y0 : pGeTrapezoid->u16Y1;
    u16MajorY = (pGeTrapezoid->u16Y0 < pGeTrapezoid->u16Y1) ? pGeTrapezoid->u16Y1 : pGeTrapezoid->u16Y0;

    if ((pGeRect->y > u16MajorY) || ((pGeRect->y + pGeRect->height - 1) < u16MajorY))
    {
        return FALSE;
    }

    u16CheckMinorX0 = u16CheckMinorX1 = u16CheckMajorX0 = u16CheckMajorX1 = 0;

    u16DeltaX = u16MajorX - u16MinorX;
    u16DeltaY = u16MajorY - u16MinorY;

    if (pGeRect->y >= u16MinorY)
    {
        u16CheckMinorX0 = (MS_S16)((pGeTrapezoid->u16Y0 <= pGeTrapezoid->u16Y1) ? pGeTrapezoid->u16X0 : pGeTrapezoid->u16X1)
                        + (MS_S16)((u16MinorX == ((pGeTrapezoid->u16Y0 <= pGeTrapezoid->u16Y1) ? pGeTrapezoid->u16X0 : pGeTrapezoid->u16X1)) ?
                                   (pGeRect->y - u16MinorY) : (u16MinorY - pGeRect->y))
                        * (MS_S16)(u16DeltaY ? u16DeltaX / u16DeltaY : 0);
    }

    if (((pGeRect->y + pGeRect->height - 1) >= u16MinorY) && ((pGeRect->y + pGeRect->height - 1) == u16MajorY))
    {
        u16CheckMinorX1 = (MS_S16)((pGeTrapezoid->u16Y0 <= pGeTrapezoid->u16Y1) ? pGeTrapezoid->u16X0 : pGeTrapezoid->u16X1)
                        + (MS_S16)((u16MinorX == ((pGeTrapezoid->u16Y0 <= pGeTrapezoid->u16Y1) ? pGeTrapezoid->u16X0 : pGeTrapezoid->u16X1)) ?
                                   ((pGeRect->y + pGeRect->height - 1) - u16MinorY) : (u16MinorY - (pGeRect->y + pGeRect->height - 1)))
                        * (MS_S16)(u16DeltaY ? u16DeltaX / u16DeltaY : 0);
    }

    u16MinorX = ((pGeTrapezoid->u16X0 + pGeTrapezoid->u16DeltaTop) <= (pGeTrapezoid->u16X1 + pGeTrapezoid->u16DeltaBottom)) ?
                (pGeTrapezoid->u16X0 + pGeTrapezoid->u16DeltaTop) : (pGeTrapezoid->u16X1 + pGeTrapezoid->u16DeltaBottom);
    u16MajorX = ((pGeTrapezoid->u16X0 + pGeTrapezoid->u16DeltaTop) <= (pGeTrapezoid->u16X1 + pGeTrapezoid->u16DeltaBottom)) ?
                (pGeTrapezoid->u16X1 + pGeTrapezoid->u16DeltaBottom) : (pGeTrapezoid->u16X0 + pGeTrapezoid->u16DeltaTop);
    u16DeltaX = u16MajorX - u16MinorX;

    if (pGeRect->y >= u16MinorY)
    {
        u16CheckMajorX0 = (MS_S16)((pGeTrapezoid->u16Y0 <= pGeTrapezoid->u16Y1) ? (MS_U16)(pGeTrapezoid->u16X0 + pGeTrapezoid->u16DeltaTop) : (MS_U16)(pGeTrapezoid->u16X1 + pGeTrapezoid->u16DeltaBottom))
                        + (MS_S16)((u16MinorX == ((pGeTrapezoid->u16Y0 <= pGeTrapezoid->u16Y1) ? (MS_U16)(pGeTrapezoid->u16X0 + pGeTrapezoid->u16DeltaTop) : (MS_U16)(pGeTrapezoid->u16X1 + pGeTrapezoid->u16DeltaBottom))) ?
                                   (pGeRect->y - u16MinorY) : (u16MinorY - pGeRect->y))
                        * (MS_S16)(u16DeltaY ? u16DeltaX / u16DeltaY : 0);
    }

    if (((pGeRect->y + pGeRect->height - 1) >= u16MinorY) && ((pGeRect->y + pGeRect->height - 1) == u16MajorY))
    {
        u16CheckMajorX1 = (MS_S16)((pGeTrapezoid->u16Y0 <= pGeTrapezoid->u16Y1) ? (MS_U16)(pGeTrapezoid->u16X0 + pGeTrapezoid->u16DeltaTop) : (MS_U16)(pGeTrapezoid->u16X1 + pGeTrapezoid->u16DeltaBottom))
                        + (MS_S16)((u16MinorX == ((pGeTrapezoid->u16Y0 <= pGeTrapezoid->u16Y1) ? (MS_U16)(pGeTrapezoid->u16X0 + pGeTrapezoid->u16DeltaTop) : (MS_U16)(pGeTrapezoid->u16X1 + pGeTrapezoid->u16DeltaBottom))) ?
                                   (u16MajorY - u16MinorY) : (u16MinorY - (pGeRect->y + pGeRect->height - 1)))
                        * (MS_S16)(u16DeltaY ? u16DeltaX / u16DeltaY : 0);
    }

    if (u16CheckMinorX0 || u16CheckMajorX0)
    {
        if ((u16CheckMajorX0 < pGeRect->x) || (u16CheckMinorX0 > (pGeRect->x + pGeRect->width - 1)))
        {
            return FALSE;
        }
    }

    if (u16CheckMinorX1 || u16CheckMajorX1)
    {
        if ((u16CheckMajorX1 < pGeRect->x) || (u16CheckMinorX1 > (pGeRect->x + pGeRect->width - 1)))
        {
            return FALSE;
        }
    }

    return TRUE;
}

static MS_U16 GE_GetFmt(GE_BufFmt fmt)
{
    switch (fmt)
    {
        case E_GE_FMT_I1:
            return 0x00;
        case E_GE_FMT_I2:
            return 0x01;
        case E_GE_FMT_I4:
            return 0x02;
        case E_GE_FMT_I8:
            return 0x04;
        case E_GE_FMT_FaBaFgBg2266:
            return 0x06;
        case E_GE_FMT_1ABFgBg12355:
            return 0x07;
        case E_GE_FMT_RGB565:
            return 0x08;
        case E_GE_FMT_ARGB1555:
            return 0x09;
        case E_GE_FMT_ARGB4444:
            return 0x0A;
        case E_GE_FMT_ARGB1555_DST:
            return 0x0C;
        case E_GE_FMT_YUV422:
            return 0x0E;
        case E_GE_FMT_ARGB8888:
            return 0x0F;
        case E_GE_FMT_RGBA5551:
            return 0x10;
        case E_GE_FMT_RGBA4444:
            return 0x13;
        case E_GE_FMT_BGRA5551:
            return 0x12;
        case E_GE_FMT_ABGR1555:
            return 0x11;
        case E_GE_FMT_ABGR4444:
            return 0x14;
        case E_GE_FMT_BGRA4444:
            return 0x15;
        case E_GE_FMT_BGR565:
            return 0x16;
        case E_GE_FMT_RGBA8888:
            return 0x1D;
        case E_GE_FMT_BGRA8888:
            return 0x1F;
        case E_GE_FMT_ABGR8888:
            return 0x1E;
        default:
            return 0xFFFF;
    }
}

MS_U32 GE_Divide2Fixed(MS_U16 u16x, MS_U16 u16y, MS_U8 nInteger, MS_U8 nFraction, MS_U16 mole)
{
    MS_U8 neg = 0;
    MS_U32 mask;
    MS_U32 u32x;
    MS_U32 u32y;

    if (u16x == 0)
    {
        return 0;
    }

    if (u16x & 0x8000)
    {
        u16x = ~u16x;
        u16x = u16x + 1;
        neg++;
    }

    if (u16y & 0x8000)
    {
        u16y = ~u16y;
        u16y = u16y + 1;
        neg++;
    }

    u32x = ((MS_U32)u16x) << nFraction;
    u32y = (MS_U32)u16y;
    if (mole != 0)
    {
        u32y = u32y * 1000;
        u32x = u32x * mole;
    }

    u32x = u32x / u32y;
    if (neg & 0x01)
    {
        u32x = (~u32x) + 1;
    }

    mask = (1 << (nInteger + nFraction + 1)) - 1;
    u32x &= mask;

    return u32x;
}

static void GE_CalcColorDelta(MS_U32 color0, MS_U32 color1, MS_U16 ratio, GE_ColorDelta *delta)
{
    MS_U8 a0, r0, g0, b0;
    MS_U8 a1, r1, g1, b1;

    b0 = color0 & 0xFF;
    g0 = (color0 >> 8) & 0xFF;
    r0 = (color0 >> 16) & 0xFF;
    a0 = (color0 >> 24) & 0xFF;
    b1 = color1 & 0xFF;
    g1 = (color1 >> 8) & 0xFF;
    r1 = (color1 >> 16) & 0xFF;
    a1 = (color1 >> 24) & 0xFF;

    if (b0 > b1)
    {
        delta->b = GE_Divide2Fixed(b0 - b1, ratio, 7, 12, 0);
        delta->b = (1 << 20) - delta->b;
    }
    else
    {
        delta->b = GE_Divide2Fixed(b1 - b0, ratio, 7, 12, 0);
    }

    if (g0 > g1)
    {
        delta->g = GE_Divide2Fixed(g0 - g1, ratio, 7, 12, 0);
        delta->g = (1 << 20) - delta->g;
    }
    else
    {
        delta->g = GE_Divide2Fixed(g1 - g0, ratio, 7, 12, 0);
    }

    if (r0 > r1)
    {
        delta->r = GE_Divide2Fixed(r0 - r1, ratio, 7, 12, 0);
        delta->r = (1 << 20) - delta->r;
    }
    else
    {
        delta->r = GE_Divide2Fixed(r1 - r0, ratio, 7, 12, 0);
    }

    if (a0 > a1)
    {
        delta->a = GE_Divide2Fixed(a0 - a1, ratio, 4, 11, 0);
        delta->a = (1 << 16) - delta->a;
    }
    else
    {
        delta->a = GE_Divide2Fixed(a1 - a0, ratio, 4, 11, 0);
    }
}

static void GE_NormalizeTrapezoidDef(GE_Trapezoid *pGeTrapezoid, GE_Normalized_Trapezoid *pGeNormTrapezoid, MS_BOOL bYTrapezoid)
{
    MS_U16 u16DeltaR, u16DeltaM;
    MS_BOOL bMinus;

    pGeNormTrapezoid->u16X0 = pGeTrapezoid->u16X0;
    pGeNormTrapezoid->u16Y0 = pGeTrapezoid->u16Y0;

    if (bYTrapezoid)
    {
        pGeNormTrapezoid->u16X1 = pGeTrapezoid->u16X1;
        pGeNormTrapezoid->u16Y1 = pGeTrapezoid->u16Y0 + pGeTrapezoid->u16DeltaTop;
    }
    else
    {
        pGeNormTrapezoid->u16X1 = pGeTrapezoid->u16X0 + pGeTrapezoid->u16DeltaTop;
        pGeNormTrapezoid->u16Y1 = pGeTrapezoid->u16Y1;
    }

    if (bYTrapezoid)
    {
        bMinus = (pGeTrapezoid->u16Y0 > pGeTrapezoid->u16Y1);
        u16DeltaR = bMinus ? (pGeTrapezoid->u16Y0 - pGeTrapezoid->u16Y1) : (pGeTrapezoid->u16Y1 - pGeTrapezoid->u16Y0);
        u16DeltaM = pGeTrapezoid->u16X0 - pGeTrapezoid->u16X1;
    }
    else
    {
        bMinus = (pGeTrapezoid->u16X0 > pGeTrapezoid->u16X1);
        u16DeltaR = bMinus ? (pGeTrapezoid->u16X0 - pGeTrapezoid->u16X1) : (pGeTrapezoid->u16X1 - pGeTrapezoid->u16X0);
        u16DeltaM = pGeTrapezoid->u16Y1 - pGeTrapezoid->u16Y0;
    }

    pGeNormTrapezoid->u32DeltaL = GE_Divide2Fixed(u16DeltaR, u16DeltaM, 5, 12, 0);
    if (bMinus)
    {
        pGeNormTrapezoid->u32DeltaL = (1 << 18) - pGeNormTrapezoid->u32DeltaL;
    }

    if (bYTrapezoid)
    {
        bMinus = ((pGeTrapezoid->u16Y0 + pGeTrapezoid->u16DeltaTop) > (pGeTrapezoid->u16Y1 + pGeTrapezoid->u16DeltaBottom));
        u16DeltaR = bMinus ? ((pGeTrapezoid->u16Y0 + pGeTrapezoid->u16DeltaTop) - (pGeTrapezoid->u16Y1 + pGeTrapezoid->u16DeltaBottom))
                           : ((pGeTrapezoid->u16Y1 + pGeTrapezoid->u16DeltaBottom) - (pGeTrapezoid->u16Y0 + pGeTrapezoid->u16DeltaTop));
        u16DeltaM = pGeTrapezoid->u16X0 - pGeTrapezoid->u16X1;
    }
    else
    {
        bMinus = ((pGeTrapezoid->u16X0 + pGeTrapezoid->u16DeltaTop) > (pGeTrapezoid->u16X1 + pGeTrapezoid->u16DeltaBottom));
        u16DeltaR = bMinus ? ((pGeTrapezoid->u16X0 + pGeTrapezoid->u16DeltaTop) - (pGeTrapezoid->u16X1 + pGeTrapezoid->u16DeltaBottom))
                           : ((pGeTrapezoid->u16X1 + pGeTrapezoid->u16DeltaBottom) - (pGeTrapezoid->u16X0 + pGeTrapezoid->u16DeltaTop));
        u16DeltaM = pGeTrapezoid->u16Y1 - pGeTrapezoid->u16Y0;
    }

    pGeNormTrapezoid->u32DeltaR = GE_Divide2Fixed(u16DeltaR, u16DeltaM, 5, 12, 0);
    if (bMinus)
    {
        pGeNormTrapezoid->u32DeltaR = (1 << 18) - pGeNormTrapezoid->u32DeltaR;
    }
}

static GE_Result GE_SetPalette(GE_CTX_LOCAL *pGECtxLocal)
{
    MS_U32 u32Idx;

    for (u32Idx = 0; u32Idx < GE_PALETTE_NUM; u32Idx++)
    {
        GE_WriteReg(&pGECtxLocal->halLocalCtx, REG_GE_CLUT_H, ((pGECtxLocal->halLocalCtx.u32Palette[u32Idx] >> 8) & 0xFF) | (pGECtxLocal->halLocalCtx.u32Palette[u32Idx] << 8));
        GE_WriteReg(&pGECtxLocal->halLocalCtx, REG_GE_CLUT_L, (pGECtxLocal->halLocalCtx.u32Palette[u32Idx] >> 24) | ((pGECtxLocal->halLocalCtx.u32Palette[u32Idx] >> 16) << 8));
        GE_WriteReg(&pGECtxLocal->halLocalCtx, REG_GE_CLUT_CTRL, (u32Idx & 0xFF) | GE_CLUT_WR);
    }

    return E_GE_OK;
}

static GE_Result GE_Restore_PaletteContext(GE_CTX_LOCAL *pGECtxLocal)
{
    if (pGECtxLocal->bSrcPaletteOn == TRUE)
    {
        if ((pGECtxLocal->u32GESEMID != pGECtxLocal->u16GEPrevSEMID)
            || (pGECtxLocal->halLocalCtx.bPaletteDirty == TRUE)
            || ((pGECtxLocal->pSharedCtx->u32LstGEPaletteClientId != pGECtxLocal->u32GEClientId) && (pGECtxLocal->pSharedCtx->u32LstGEPaletteClientId != 0)))
        {
            GE_SetPalette(pGECtxLocal);
            pGECtxLocal->pSharedCtx->u32LstGEPaletteClientId = pGECtxLocal->u32GEClientId;
            pGECtxLocal->halLocalCtx.bPaletteDirty = FALSE;
            pGECtxLocal->bSrcPaletteOn = FALSE;
        }
    }

    return E_GE_OK;
}

static GE_Result GE_TrapezoidBlitEx(GE_CTX_LOCAL *pGECtxLocal, GE_TrapeBatchBlitObj *pTrapeBatchBlitObj)
{
    MS_U32 u32BlitIdx;
    GE_Rect geBlitSrc;
    GE_DstBitBltType geBlitDst;
    MS_S32 s32FixSrcX, s32FixSrcY;
    MS_S32 s32FixDstX0, s32FixDstY0, s32FixDstX1, s32FixDstY1;

    s32FixSrcX = pTrapeBatchBlitObj->u32SrcX << 12;
    s32FixSrcY = pTrapeBatchBlitObj->u32SrcY << 12;

    s32FixDstX0 = pTrapeBatchBlitObj->u32DstX0 << 12;
    s32FixDstY0 = pTrapeBatchBlitObj->u32DstY0 << 12;
    s32FixDstX1 = pTrapeBatchBlitObj->u32DstX1 << 12;
    s32FixDstY1 = pTrapeBatchBlitObj->u32DstY1 << 12;

    for (u32BlitIdx = 0; u32BlitIdx < pTrapeBatchBlitObj->u32TrapeHeight; u32BlitIdx++)
    {
        geBlitSrc.x = s32FixSrcX >> 12;
        geBlitSrc.y = s32FixSrcY >> 12;
        geBlitSrc.width = pTrapeBatchBlitObj->u32SrcW;
        geBlitSrc.height = pTrapeBatchBlitObj->u32SrcH;

        geBlitDst.dstblk.x = s32FixDstX0 >> 12;
        geBlitDst.dstblk.y = s32FixDstY0 >> 12;
        geBlitDst.dstblk.width = (s32FixDstX1 >> 12) - geBlitDst.dstblk.x + 1;
        geBlitDst.dstblk.height = (s32FixDstY1 >> 12) - geBlitDst.dstblk.y + 1;

        MDrv_GE_BitBltEX(&pGECtxLocal->ctxHeader, &geBlitSrc, &geBlitDst, pTrapeBatchBlitObj->u32BlitFlags, NULL);

        s32FixSrcX += pTrapeBatchBlitObj->s32DeltaSrcX;
        s32FixSrcY += pTrapeBatchBlitObj->s32DeltaSrcY;

        s32FixDstX0 += pTrapeBatchBlitObj->s32DeltaDstX0;
        s32FixDstY0 += pTrapeBatchBlitObj->s32DeltaDstY0;
        s32FixDstX1 += pTrapeBatchBlitObj->s32DeltaDstX1;
        s32FixDstY1 += pTrapeBatchBlitObj->s32DeltaDstY1;
    }

    return E_GE_OK;
}

static GE_Result GE_TrapezoidBlit(GE_CTX_LOCAL *pGECtxLocal, GE_Rect *pSrcRect, GE_Normalized_Trapezoid *pGENormTrapezoid, MS_U32 u32Flags, GE_ScaleInfo *pScaleinfo)
{
    GE_TrapeBatchBlitObj geTrapeBatchBlitObj;
    MS_BOOL bYTrapezoid = (u32Flags & E_GE_FLAG_TRAPEZOID_Y) ? TRUE : FALSE;

    if (bYTrapezoid)
    {
        geTrapeBatchBlitObj.u32TrapeHeight = pGENormTrapezoid->u16X0 + 1 - pGENormTrapezoid->u16X1;

        geTrapeBatchBlitObj.u32BlitFlags = u32Flags & (E_GE_FLAG_BLT_STRETCH | E_GE_FLAG_BLT_ITALIC | E_GE_FLAG_BLT_MIRROR_V | E_GE_FLAG_STRETCH_NEAREST);

        geTrapeBatchBlitObj.u32SrcX = (u32Flags & E_GE_FLAG_BLT_MIRROR_H) ? pSrcRect->x : (pSrcRect->x + pSrcRect->width);
        geTrapeBatchBlitObj.u32SrcY = (u32Flags & E_GE_FLAG_BLT_MIRROR_V) ? (pSrcRect->y + pSrcRect->height - 1) : pSrcRect->y;
        geTrapeBatchBlitObj.u32SrcW = 1;
        geTrapeBatchBlitObj.u32SrcH = pSrcRect->height;
        geTrapeBatchBlitObj.s32DeltaSrcX = (u32Flags & E_GE_FLAG_BLT_MIRROR_H) ? pScaleinfo->x : -pScaleinfo->x;
        geTrapeBatchBlitObj.s32DeltaSrcY = 0;

        geTrapeBatchBlitObj.u32DstX0 = pGENormTrapezoid->u16X0;
        geTrapeBatchBlitObj.u32DstY0 = pGENormTrapezoid->u16Y0;
        geTrapeBatchBlitObj.u32DstX1 = pGENormTrapezoid->u16X0;
        geTrapeBatchBlitObj.u32DstY1 = pGENormTrapezoid->u16Y1;
        geTrapeBatchBlitObj.s32DeltaDstX0 = -(1 << 12);
        geTrapeBatchBlitObj.s32DeltaDstY0 = (pGENormTrapezoid->u32DeltaL & 0x20000) ? (MS_S32)(pGENormTrapezoid->u32DeltaL - 0x40000) : (MS_S32)pGENormTrapezoid->u32DeltaL;
        geTrapeBatchBlitObj.s32DeltaDstX1 = -(1 << 12);
        geTrapeBatchBlitObj.s32DeltaDstY1 = (pGENormTrapezoid->u32DeltaR & 0x20000) ? (MS_S32)(pGENormTrapezoid->u32DeltaR - 0x40000) : (MS_S32)pGENormTrapezoid->u32DeltaR;
    }
    else
    {
        geTrapeBatchBlitObj.u32TrapeHeight = pGENormTrapezoid->u16Y1 + 1 - pGENormTrapezoid->u16Y0;

        geTrapeBatchBlitObj.u32BlitFlags = u32Flags & (E_GE_FLAG_BLT_STRETCH | E_GE_FLAG_BLT_ITALIC | E_GE_FLAG_BLT_MIRROR_H | E_GE_FLAG_STRETCH_NEAREST);

        geTrapeBatchBlitObj.u32SrcX = (u32Flags & E_GE_FLAG_BLT_MIRROR_H) ? (pSrcRect->x + pSrcRect->width - 1) : pSrcRect->x;
        geTrapeBatchBlitObj.u32SrcY = (u32Flags & E_GE_FLAG_BLT_MIRROR_V) ? (pSrcRect->y + pSrcRect->height) : pSrcRect->y;
        geTrapeBatchBlitObj.u32SrcW = pSrcRect->width;
        geTrapeBatchBlitObj.u32SrcH = 1;
        geTrapeBatchBlitObj.s32DeltaSrcX = 0;
        geTrapeBatchBlitObj.s32DeltaSrcY = (u32Flags & E_GE_FLAG_BLT_MIRROR_V) ? -pScaleinfo->y : pScaleinfo->y;

        geTrapeBatchBlitObj.u32DstX0 = pGENormTrapezoid->u16X0;
        geTrapeBatchBlitObj.u32DstY0 = pGENormTrapezoid->u16Y0;
        geTrapeBatchBlitObj.u32DstX1 = pGENormTrapezoid->u16X1;
        geTrapeBatchBlitObj.u32DstY1 = pGENormTrapezoid->u16Y0;
        geTrapeBatchBlitObj.s32DeltaDstX0 = (pGENormTrapezoid->u32DeltaL & 0x20000) ? (MS_S32)(pGENormTrapezoid->u32DeltaL - 0x40000) : (MS_S32)pGENormTrapezoid->u32DeltaL;
        geTrapeBatchBlitObj.s32DeltaDstY0 = (1 << 12);
        geTrapeBatchBlitObj.s32DeltaDstX1 = (pGENormTrapezoid->u32DeltaR & 0x20000) ? (MS_S32)(pGENormTrapezoid->u32DeltaR - 0x40000) : (MS_S32)pGENormTrapezoid->u32DeltaR;
        geTrapeBatchBlitObj.s32DeltaDstY1 = (1 << 12);
    }

    GE_TrapezoidBlitEx(pGECtxLocal, &geTrapeBatchBlitObj);

    return E_GE_OK;
}

static GE_Result GE_TrapezoidFillEx(GE_CTX_LOCAL *pGECtxLocal, GE_TrapeBatchFillObj *pTrapeBatchFillObj)
{
    MS_U32 u32FillIdx;
    GE_Rect geFillDst;
    MS_S32 s32ColorB, s32ColorG, s32ColorR, s32ColorA;
    MS_S32 s32FixDstX0, s32FixDstY0, s32FixDstX1, s32FixDstY1;

    s32ColorB = (pTrapeBatchFillObj->u32ColorS & 0xFF) << 12;
    s32ColorG = ((pTrapeBatchFillObj->u32ColorS >> 8) & 0xFF) << 12;
    s32ColorR = ((pTrapeBatchFillObj->u32ColorS >> 16) & 0xFF) << 12;
    s32ColorA = ((pTrapeBatchFillObj->u32ColorS >> 24) & 0xFF) << 12;

    s32FixDstX0 = pTrapeBatchFillObj->u32DstX0 << 12;
    s32FixDstY0 = pTrapeBatchFillObj->u32DstY0 << 12;
    s32FixDstX1 = pTrapeBatchFillObj->u32DstX1 << 12;
    s32FixDstY1 = pTrapeBatchFillObj->u32DstY1 << 12;

    for (u32FillIdx = 0; u32FillIdx < pTrapeBatchFillObj->u32TrapeHeight; u32FillIdx++)
    {
        pTrapeBatchFillObj->u32ColorS = ((s32ColorB >> 12) & 0xFF)
                                      | (((s32ColorG >> 12) & 0xFF) << 8)
                                      | (((s32ColorR >> 12) & 0xFF) << 16)
                                      | (((s32ColorA >> 12) & 0xFF) << 24);

        geFillDst.x = s32FixDstX0 >> 12;
        geFillDst.y = s32FixDstY0 >> 12;
        geFillDst.width = (s32FixDstX1 >> 12) - geFillDst.x + 1;
        geFillDst.height = (s32FixDstY1 >> 12) - geFillDst.y + 1;

        MDrv_GE_FillRect(&pGECtxLocal->ctxHeader, &geFillDst, pTrapeBatchFillObj->u32ColorS, pTrapeBatchFillObj->u32ColorE, pTrapeBatchFillObj->u32FillFlags);

        s32ColorB += pTrapeBatchFillObj->s32ColorDeltaB;
        s32ColorG += pTrapeBatchFillObj->s32ColorDeltaG;
        s32ColorR += pTrapeBatchFillObj->s32ColorDeltaR;
        s32ColorA += pTrapeBatchFillObj->s32ColorDeltaA;

        s32FixDstX0 += pTrapeBatchFillObj->s32DeltaDstX0;
        s32FixDstY0 += pTrapeBatchFillObj->s32DeltaDstY0;
        s32FixDstX1 += pTrapeBatchFillObj->s32DeltaDstX1;
        s32FixDstY1 += pTrapeBatchFillObj->s32DeltaDstY1;
    }

    return E_GE_OK;
}

static GE_Result GE_TrapezoidFill(GE_CTX_LOCAL *pGECtxLocal, MS_BOOL bYTrapezoid, GE_Normalized_Trapezoid *pGENormTrapezoid, MS_U32 u32ColorS, MS_U32 u32ColorE, GE_ColorDelta *pColorDeltaX, GE_ColorDelta *pColorDeltaY)
{
    GE_TrapeBatchFillObj geTrapeBatchFillObj;

    geTrapeBatchFillObj.u32ColorS = u32ColorS;
    geTrapeBatchFillObj.u32ColorE = u32ColorE;

    if (bYTrapezoid)
    {
        geTrapeBatchFillObj.u32TrapeHeight = pGENormTrapezoid->u16X0 + 1 - pGENormTrapezoid->u16X1;

        geTrapeBatchFillObj.u32FillFlags = (NULL != pColorDeltaY) ? E_GE_FLAG_RECT_GRADIENT_Y : 0;

        if (NULL != pColorDeltaX)
        {
            geTrapeBatchFillObj.s32ColorDeltaB = (pColorDeltaX->b & 0x80000) ? (MS_S32)(pColorDeltaX->b - 0x100000) : (MS_S32)pColorDeltaX->b;
            geTrapeBatchFillObj.s32ColorDeltaG = (pColorDeltaX->g & 0x80000) ? (MS_S32)(pColorDeltaX->g - 0x100000) : (MS_S32)pColorDeltaX->g;
            geTrapeBatchFillObj.s32ColorDeltaR = (pColorDeltaX->r & 0x80000) ? (MS_S32)(pColorDeltaX->r - 0x100000) : (MS_S32)pColorDeltaX->r;
            geTrapeBatchFillObj.s32ColorDeltaA = (pColorDeltaX->a & 0x8000) ? (MS_S32)(pColorDeltaX->a - 0x10000) : (MS_S32)pColorDeltaX->a;
            geTrapeBatchFillObj.s32ColorDeltaA <<= 1;
        }
        else
        {
            geTrapeBatchFillObj.s32ColorDeltaB = geTrapeBatchFillObj.s32ColorDeltaG = 0;
            geTrapeBatchFillObj.s32ColorDeltaR = geTrapeBatchFillObj.s32ColorDeltaA = 0;
        }

        geTrapeBatchFillObj.u32DstX0 = pGENormTrapezoid->u16X0;
        geTrapeBatchFillObj.u32DstY0 = pGENormTrapezoid->u16Y0;
        geTrapeBatchFillObj.u32DstX1 = pGENormTrapezoid->u16X0;
        geTrapeBatchFillObj.u32DstY1 = pGENormTrapezoid->u16Y1;
        geTrapeBatchFillObj.s32DeltaDstX0 = -(1 << 12);
        geTrapeBatchFillObj.s32DeltaDstY0 = (pGENormTrapezoid->u32DeltaL & 0x20000) ? (MS_S32)(pGENormTrapezoid->u32DeltaL - 0x40000) : (MS_S32)pGENormTrapezoid->u32DeltaL;
        geTrapeBatchFillObj.s32DeltaDstX1 = -(1 << 12);
        geTrapeBatchFillObj.s32DeltaDstY1 = (pGENormTrapezoid->u32DeltaR & 0x20000) ? (MS_S32)(pGENormTrapezoid->u32DeltaR - 0x40000) : (MS_S32)pGENormTrapezoid->u32DeltaR;
    }
    else
    {
        geTrapeBatchFillObj.u32TrapeHeight = pGENormTrapezoid->u16Y1 + 1 - pGENormTrapezoid->u16Y0;

        geTrapeBatchFillObj.u32FillFlags = (NULL != pColorDeltaX) ? E_GE_FLAG_RECT_GRADIENT_X : 0;

        if (NULL != pColorDeltaY)
        {
            geTrapeBatchFillObj.s32ColorDeltaB = (pColorDeltaY->b & 0x80000) ? (MS_S32)(pColorDeltaY->b - 0x100000) : (MS_S32)pColorDeltaY->b;
            geTrapeBatchFillObj.s32ColorDeltaG = (pColorDeltaY->g & 0x80000) ? (MS_S32)(pColorDeltaY->g - 0x100000) : (MS_S32)pColorDeltaY->g;
            geTrapeBatchFillObj.s32ColorDeltaR = (pColorDeltaY->r & 0x80000) ? (MS_S32)(pColorDeltaY->r - 0x100000) : (MS_S32)pColorDeltaY->r;
            geTrapeBatchFillObj.s32ColorDeltaA = (pColorDeltaY->a & 0x8000) ? (MS_S32)(pColorDeltaY->a - 0x10000) : (MS_S32)pColorDeltaY->a;
            geTrapeBatchFillObj.s32ColorDeltaA <<= 1;
        }
        else
        {
            geTrapeBatchFillObj.s32ColorDeltaB = geTrapeBatchFillObj.s32ColorDeltaG = 0;
            geTrapeBatchFillObj.s32ColorDeltaR = geTrapeBatchFillObj.s32ColorDeltaA = 0;
        }

        geTrapeBatchFillObj.u32DstX0 = pGENormTrapezoid->u16X0;
        geTrapeBatchFillObj.u32DstY0 = pGENormTrapezoid->u16Y0;
        geTrapeBatchFillObj.u32DstX1 = pGENormTrapezoid->u16X1;
        geTrapeBatchFillObj.u32DstY1 = pGENormTrapezoid->u16Y0;
        geTrapeBatchFillObj.s32DeltaDstX0 = (pGENormTrapezoid->u32DeltaL & 0x20000) ? (MS_S32)(pGENormTrapezoid->u32DeltaL - 0x40000) : (MS_S32)pGENormTrapezoid->u32DeltaL;
        geTrapeBatchFillObj.s32DeltaDstY0 = (1 << 12);
        geTrapeBatchFillObj.s32DeltaDstX1 = (pGENormTrapezoid->u32DeltaR & 0x20000) ? (MS_S32)(pGENormTrapezoid->u32DeltaR - 0x40000) : (MS_S32)pGENormTrapezoid->u32DeltaR;
        geTrapeBatchFillObj.s32DeltaDstY1 = (1 << 12);
    }

    GE_TrapezoidFillEx(pGECtxLocal, &geTrapeBatchFillObj);

    return E_GE_OK;
}

GE_Result GE_Get_Resource(GE_Context *pGECtx, MS_BOOL bHWSemLock)
{
    GE_BeginDraw(pGECtx, bHWSemLock);

    return E_GE_OK;
}

GE_Result GE_Free_Resource(GE_Context *pGECtx, MS_BOOL bHWSemLock)
{
    GE_EndDraw(pGECtx, bHWSemLock);

    return E_GE_OK;
}

GE_Result MDrv_GE_Get_Semaphore(GE_Context *pGECtx, MS_U32 u32RPoolID)
{
    return E_GE_OK;
}

GE_Result MDrv_GE_Free_Semaphore(GE_Context *pGECtx, MS_U32 u32RPoolID)
{
    return E_GE_OK;
}

GE_Result MDrv_GE_Reset(GE_Context *pGECtx)
{
    GE_CTX_LOCAL *pGECtxLocal = (GE_CTX_LOCAL *)pGECtx;

    GE_ResetState(&pGECtxLocal->halLocalCtx);

    return E_GE_OK;
}

GE_Result MDrv_GE_SetDither(GE_Context *pGECtx, MS_BOOL enable)
{
    MS_U16 u16en;
    GE_CTX_LOCAL *pGECtxLocal = (GE_CTX_LOCAL *)pGECtx;

    u16en = GE_ReadReg(&pGECtxLocal->halLocalCtx, REG_GE_EN);
    if (enable)
    {
        u16en |= GE_EN_DITHER;
    }
    else
    {
        u16en &= ~GE_EN_DITHER;
    }
    GE_WriteReg(&pGECtxLocal->halLocalCtx, REG_GE_EN, u16en);

    return E_GE_OK;
}

GE_Result MDrv_GE_SetOnePixelMode(GE_Context *pGECtx, MS_BOOL enable)
{
    GE_CTX_LOCAL *pGECtxLocal = (GE_CTX_LOCAL *)pGECtx;
    GE_Result geResult;

    if (pGECtx == NULL)
    {
        GE_D_DBUG("\n%s, %d, 1st param. can't be null pointer\n", __FUNCTION__, 1298);
        return E_GE_FAIL;
    }

    geResult = GE_SetOnePixelMode(&pGECtxLocal->halLocalCtx, enable);

    return geResult;
}

GE_Result MDrv_GE_SetSrcColorKey(GE_Context *pGECtx, MS_BOOL enable, GE_CKOp eCKOp, MS_U32 ck_low, MS_U32 ck_high)
{
    MS_U16 u16en = 0, u16op, u16tmp;
    GE_CTX_LOCAL *pGECtxLocal = (GE_CTX_LOCAL *)pGECtx;

    u16op = GE_ReadReg(&pGECtxLocal->halLocalCtx, REG_GE_OP_MODE);
    switch (eCKOp)
    {
        case E_GE_CK_EQ:
            u16en = GE_EN_SCK;
            u16op &= ~(0x0001);
            break;
        case E_GE_CK_NE:
            u16en = GE_EN_SCK;
            u16op |= 0x0001;
            break;
        case E_GE_ALPHA_EQ:
            u16en = GE_EN_ASCK;
            u16op &= ~(0x0004);
            break;
        case E_GE_ALPHA_NE:
            u16en = GE_EN_ASCK;
            u16op |= 0x0004;
            break;
        case E_GE_CAK_EQ:
            u16en = GE_EN_SCK | GE_EN_ASCK;
            u16op &= ~(0x0001 | 0x0004);
            break;
        case E_GE_CAK_NE:
            u16en = GE_EN_SCK | GE_EN_ASCK;
            u16op |= (0x0001 | 0x0004);
            break;
        default:
            break;
    }

    GE_WriteReg(&pGECtxLocal->halLocalCtx, REG_GE_OP_MODE, u16op);

    if (enable)
    {
        GE_WriteReg(&pGECtxLocal->halLocalCtx, REG_GE_SCK_LTH_L, ck_low & 0xFFFF);
        GE_WriteReg(&pGECtxLocal->halLocalCtx, REG_GE_SCK_LTH_H, ck_low >> 16);
        GE_WriteReg(&pGECtxLocal->halLocalCtx, REG_GE_SCK_HTH_L, ck_high & 0xFFFF);
        GE_WriteReg(&pGECtxLocal->halLocalCtx, REG_GE_SCK_HTH_H, ck_high >> 16);

        u16tmp = GE_ReadReg(&pGECtxLocal->halLocalCtx, REG_GE_EN);
        u16tmp &= ~(GE_EN_SCK | GE_EN_ASCK);
        u16tmp |= u16en;
        GE_WriteReg(&pGECtxLocal->halLocalCtx, REG_GE_EN, u16tmp);
    }
    else
    {
        u16tmp = GE_ReadReg(&pGECtxLocal->halLocalCtx, REG_GE_EN);
        u16tmp &= ~(GE_EN_SCK | GE_EN_ASCK);
        GE_WriteReg(&pGECtxLocal->halLocalCtx, REG_GE_EN, u16tmp);
    }

    return E_GE_OK;
}

GE_Result MDrv_GE_SetDstColorKey(GE_Context *pGECtx, MS_BOOL enable, GE_CKOp eCKOp, MS_U32 ck_low, MS_U32 ck_high)
{
    MS_U16 u16en = 0, u16op, u16tmp;
    GE_CTX_LOCAL *pGECtxLocal = (GE_CTX_LOCAL *)pGECtx;

    u16op = GE_ReadReg(&pGECtxLocal->halLocalCtx, REG_GE_OP_MODE);
    switch (eCKOp)
    {
        case E_GE_CK_EQ:
            u16en = GE_EN_DCK;
            u16op |= 0x0002;
            break;
        case E_GE_CK_NE:
            u16en = GE_EN_DCK;
            u16op &= ~(0x0002);
            break;
        case E_GE_ALPHA_EQ:
            u16en = GE_EN_ADCK;
            u16op |= 0x0008;
            break;
        case E_GE_ALPHA_NE:
            u16en = GE_EN_ADCK;
            u16op &= ~(0x0008);
            break;
        case E_GE_CAK_EQ:
            u16en = GE_EN_DCK | GE_EN_ADCK;
            u16op |= (0x0002 | 0x0008);
            break;
        case E_GE_CAK_NE:
            u16en = GE_EN_DCK | GE_EN_ADCK;
            u16op &= ~(0x0002 | 0x0008);
            break;
        default:
            break;
    }

    GE_WriteReg(&pGECtxLocal->halLocalCtx, REG_GE_OP_MODE, u16op);

    if (enable)
    {
        GE_WriteReg(&pGECtxLocal->halLocalCtx, REG_GE_DCK_LTH_L, ck_low & 0xFFFF);
        GE_WriteReg(&pGECtxLocal->halLocalCtx, REG_GE_DCK_LTH_H, ck_low >> 16);
        GE_WriteReg(&pGECtxLocal->halLocalCtx, REG_GE_DCK_HTH_L, ck_high & 0xFFFF);
        GE_WriteReg(&pGECtxLocal->halLocalCtx, REG_GE_DCK_HTH_H, ck_high >> 16);

        u16tmp = GE_ReadReg(&pGECtxLocal->halLocalCtx, REG_GE_EN);
        u16tmp &= ~(GE_EN_DCK | GE_EN_ADCK);
        u16tmp |= u16en;
        GE_WriteReg(&pGECtxLocal->halLocalCtx, REG_GE_EN, u16tmp);
    }
    else
    {
        u16tmp = GE_ReadReg(&pGECtxLocal->halLocalCtx, REG_GE_EN);
        u16tmp &= ~(GE_EN_DCK | GE_EN_ADCK);
        GE_WriteReg(&pGECtxLocal->halLocalCtx, REG_GE_EN, u16tmp);
    }

    return E_GE_OK;
}

GE_Result MDrv_GE_SetIntensity(GE_Context *pGECtx, MS_U32 idx, MS_U32 color)
{
    GE_CTX_LOCAL *pGECtxLocal = (GE_CTX_LOCAL *)pGECtx;

    if (idx < GE_INTENSITY_NUM)
    {
        GE_WriteReg(&pGECtxLocal->halLocalCtx, REG_GE_I0_C_L + (2 * idx), color & 0xFFFF);
        GE_WriteReg(&pGECtxLocal->halLocalCtx, REG_GE_I0_C_H + (2 * idx), color >> 16);
    }
    else
    {
        return E_GE_FAIL_PARAM;
    }

    return E_GE_OK;
}

GE_Result MDrv_GE_GetIntensity(GE_Context *pGECtx, MS_U32 idx, MS_U32 *color)
{
    GE_CTX_LOCAL *pGECtxLocal = (GE_CTX_LOCAL *)pGECtx;

    if (idx < GE_INTENSITY_NUM)
    {
        *color = (GE_ReadReg(&pGECtxLocal->halLocalCtx, REG_GE_I0_C_H + (2 * idx)) << 16) | GE_ReadReg(&pGECtxLocal->halLocalCtx, REG_GE_I0_C_L + (2 * idx));
    }
    else
    {
        return E_GE_FAIL_PARAM;
    }

    return E_GE_OK;
}

GE_Result MDrv_GE_SetROP2(GE_Context *pGECtx, MS_BOOL enable, GE_Rop2 eRop2)
{
    MS_U16 u16en, u16rop2;
    GE_CTX_LOCAL *pGECtxLocal = (GE_CTX_LOCAL *)pGECtx;

    u16en = GE_ReadReg(&pGECtxLocal->halLocalCtx, REG_GE_EN);
    if (enable)
    {
        u16en |= GE_EN_ROP2;

        u16rop2 = (GE_ReadReg(&pGECtxLocal->halLocalCtx, REG_GE_ROP2) & ~0x000F) | eRop2;
        GE_WriteReg(&pGECtxLocal->halLocalCtx, REG_GE_ROP2, u16rop2);
    }
    else
    {
        u16en &= ~GE_EN_ROP2;
    }
    GE_WriteReg(&pGECtxLocal->halLocalCtx, REG_GE_EN, u16en);

    return E_GE_OK;
}

GE_Result MDrv_GE_SetLinePattern(GE_Context *pGECtx, MS_BOOL enable, MS_U8 pattern, GE_LinePatRep eRep)
{
    MS_U16 u16en, u16style;
    GE_CTX_LOCAL *pGECtxLocal = (GE_CTX_LOCAL *)pGECtx;

    u16en = GE_ReadReg(&pGECtxLocal->halLocalCtx, REG_GE_EN);
    if (enable)
    {
        u16en |= GE_EN_LINEPAT;

        u16style = GE_ReadReg(&pGECtxLocal->halLocalCtx, REG_GE_LINE_STYLE) & GE_LINEPAT_RST;
        u16style |= (pattern & 0x3F) | ((MS_U8)(eRep << 6));
        GE_WriteReg(&pGECtxLocal->halLocalCtx, REG_GE_LINE_STYLE, u16style);
    }
    else
    {
        u16en &= ~GE_EN_LINEPAT;
        GE_WriteReg(&pGECtxLocal->halLocalCtx, REG_GE_LINE_STYLE, GE_LINEPAT_RST);
    }
    GE_WriteReg(&pGECtxLocal->halLocalCtx, REG_GE_EN, u16en);

    return E_GE_OK;
}

GE_Result MDrv_GE_ResetLinePattern(GE_Context *pGECtx)
{
    MS_U16 u16style;
    GE_CTX_LOCAL *pGECtxLocal = (GE_CTX_LOCAL *)pGECtx;

    u16style = GE_ReadReg(&pGECtxLocal->halLocalCtx, REG_GE_LINE_STYLE) | GE_LINEPAT_RST;
    GE_WriteReg(&pGECtxLocal->halLocalCtx, REG_GE_LINE_STYLE, u16style);

    return E_GE_OK;
}

GE_Result MDrv_GE_SetAlphaBlend(GE_Context *pGECtx, MS_BOOL enable, GE_BlendOp eBlendOp)
{
    MS_U16 u16en;
    GE_CTX_LOCAL *pGECtxLocal = (GE_CTX_LOCAL *)pGECtx;

    u16en = GE_ReadReg(&pGECtxLocal->halLocalCtx, REG_GE_EN);
    if (enable)
    {
        u16en |= GE_EN_BLEND;

        if (GE_SetBlend(&pGECtxLocal->halLocalCtx, eBlendOp) != E_GE_OK)
        {
            return E_GE_FAIL_PARAM;
        }
    }
    else
    {
        u16en &= ~GE_EN_BLEND;
    }
    GE_WriteReg(&pGECtxLocal->halLocalCtx, REG_GE_EN, u16en);

    return E_GE_OK;
}

GE_Result MDrv_GE_SetAlphaBlendCoef(GE_Context *pGECtx, GE_BlendOp eBlendOp)
{
    GE_CTX_LOCAL *pGECtxLocal = (GE_CTX_LOCAL *)pGECtx;

    if (GE_SetBlend(&pGECtxLocal->halLocalCtx, eBlendOp) != E_GE_OK)
    {
        return E_GE_FAIL_PARAM;
    }

    return E_GE_OK;
}

GE_Result MDrv_GE_QueryDFBBldCaps(GE_Context *pGECtx, MS_U16 *pU16SupportedBldFlags)
{
    GE_CTX_LOCAL *pGECtxLocal = (GE_CTX_LOCAL *)pGECtx;
    GE_Result geResult;

    geResult = GE_QueryDFBBldCaps(&pGECtxLocal->halLocalCtx, pU16SupportedBldFlags);

    return geResult;
}

GE_Result MDrv_GE_EnableDFBBlending(GE_Context *pGECtx, MS_BOOL enable)
{
    GE_CTX_LOCAL *pGECtxLocal = (GE_CTX_LOCAL *)pGECtx;
    GE_Result geResult;

    geResult = GE_EnableDFBBld(&pGECtxLocal->halLocalCtx, enable);

    return geResult;
}

GE_Result MDrv_GE_SetDFBBldFlags(GE_Context *pGECtx, MS_U16 u16DFBBldFlags)
{
    GE_CTX_LOCAL *pGECtxLocal = (GE_CTX_LOCAL *)pGECtx;
    GE_Result geResult;

    geResult = GE_SetDFBBldFlags(&pGECtxLocal->halLocalCtx, u16DFBBldFlags);

    return geResult;
}

GE_Result MDrv_GE_SetDFBBldOP(GE_Context *pGECtx, GE_DFBBldOP geSrcBldOP, GE_DFBBldOP geDstBldOP)
{
    GE_CTX_LOCAL *pGECtxLocal = (GE_CTX_LOCAL *)pGECtx;
    GE_Result geResult;

    geResult = GE_SetDFBBldOP(&pGECtxLocal->halLocalCtx, geSrcBldOP, geDstBldOP);

    return geResult;
}

GE_Result MDrv_GE_SetDFBBldConstColor(GE_Context *pGECtx, GE_RgbColor geRgbColor)
{
    GE_CTX_LOCAL *pGECtxLocal = (GE_CTX_LOCAL *)pGECtx;
    GE_Result geResult;

    geResult = GE_SetDFBBldConstColor(&pGECtxLocal->halLocalCtx, geRgbColor);

    return geResult;
}

GE_Result MDrv_GE_SetDFBBldSrcColorMask(GE_Context *pGECtx, GE_RgbColor geRgbColor)
{
    GE_CTX_LOCAL *pGECtxLocal = (GE_CTX_LOCAL *)pGECtx;
    GE_Result geResult;

    geResult = GE_SetDFBBldSrcColorMask(&pGECtxLocal->halLocalCtx, geRgbColor);

    return geResult;
}

GE_Result MDrv_GE_EnableTrapezoidAA(GE_Context *pGECtx, MS_BOOL bEnable)
{
    GE_CTX_LOCAL *pGECtxLocal = (GE_CTX_LOCAL *)pGECtx;
    GE_Result geResult;

    geResult = GE_EnableTrapezoidAA(&pGECtxLocal->halLocalCtx, bEnable);

    return geResult;
}

GE_Result MDrv_GE_EnableTrapSubPixCorr(GE_Context *pGECtx, MS_BOOL bEnable)
{
    GE_CTX_LOCAL *pGECtxLocal = (GE_CTX_LOCAL *)pGECtx;
    GE_Result geResult;

    geResult = GE_EnableTrapSubPixCorr(&pGECtxLocal->halLocalCtx, bEnable);

    return geResult;
}

GE_Result MDrv_GE_SetClipWindow(GE_Context *pGECtx, GE_Rect *rect)
{
    GE_CTX_LOCAL *pGECtxLocal = (GE_CTX_LOCAL *)pGECtx;

    if (rect == NULL)
    {
        GE_D_DBUG("%s: Null pointer\n", __FUNCTION__);
        return E_GE_FAIL_PARAM;
    }

    pGECtxLocal->u16ClipL = rect->x;
    pGECtxLocal->u16ClipT = rect->y;
    pGECtxLocal->u16ClipR = (rect->x + rect->width - 1);
    pGECtxLocal->u16ClipB = (rect->y + rect->height - 1);

    GE_WriteReg(&pGECtxLocal->halLocalCtx, REG_GE_CLIP_L, pGECtxLocal->u16ClipL);
    GE_WriteReg(&pGECtxLocal->halLocalCtx, REG_GE_CLIP_T, pGECtxLocal->u16ClipT);
    GE_WriteReg(&pGECtxLocal->halLocalCtx, REG_GE_CLIP_R, pGECtxLocal->u16ClipR);
    GE_WriteReg(&pGECtxLocal->halLocalCtx, REG_GE_CLIP_B, pGECtxLocal->u16ClipB);

    return E_GE_OK;
}

GE_Result MDrv_GE_GetClipWindow(GE_Context *pGECtx, GE_Rect *rect)
{
    GE_CTX_LOCAL *pGECtxLocal = (GE_CTX_LOCAL *)pGECtx;

    if (rect == NULL)
    {
        GE_D_DBUG("%s: Null pointer\n", __FUNCTION__);
        return E_GE_FAIL_PARAM;
    }

    rect->x = GE_ReadReg(&pGECtxLocal->halLocalCtx, REG_GE_CLIP_L);
    rect->y = GE_ReadReg(&pGECtxLocal->halLocalCtx, REG_GE_CLIP_T);
    rect->width = GE_ReadReg(&pGECtxLocal->halLocalCtx, REG_GE_CLIP_R) - rect->x + 1;
    rect->height = GE_ReadReg(&pGECtxLocal->halLocalCtx, REG_GE_CLIP_B) - rect->y + 1;

    return E_GE_OK;
}

GE_Result MDrv_GE_SetItalic(GE_Context *pGECtx, MS_U8 x_offset, MS_U8 y_offset, MS_U8 delta)
{
    GE_CTX_LOCAL *pGECtxLocal = (GE_CTX_LOCAL *)pGECtx;

    GE_WriteReg(&pGECtxLocal->halLocalCtx, REG_GE_ITALIC_OFFSET, (y_offset << 8) | x_offset);
    GE_WriteReg(&pGECtxLocal->halLocalCtx, REG_GE_ITALIC_DELTA, delta & 0x1F);

    return E_GE_OK;
}

GE_Result MDrv_GE_SetAlphaConst(GE_Context *pGECtx, MS_U8 aconst)
{
    GE_CTX_LOCAL *pGECtxLocal = (GE_CTX_LOCAL *)pGECtx;

    GE_WriteReg(&pGECtxLocal->halLocalCtx, REG_GE_ALPHA_CONST, aconst);

    return E_GE_OK;
}

GE_Result MDrv_GE_SetAlphaSrc(GE_Context *pGECtx, GE_AlphaSrc eAlphaSrc)
{
    GE_Result ret;
    GE_CTX_LOCAL *pGECtxLocal = (GE_CTX_LOCAL *)pGECtx;

    ret = GE_SetAlpha(&pGECtxLocal->halLocalCtx, eAlphaSrc);

    return ret;
}

GE_Result MDrv_GE_SetAlphaCmp(GE_Context *pGECtx, MS_BOOL enable, GE_ACmpOp eACmpOp)
{
    MS_U16 u16en, u16op;
    GE_CTX_LOCAL *pGECtxLocal = (GE_CTX_LOCAL *)pGECtx;

    u16en = GE_ReadReg(&pGECtxLocal->halLocalCtx, REG_GE_EN);
    if (enable)
    {
        u16en |= GE_EN_ACMP;

        u16op = (GE_ReadReg(&pGECtxLocal->halLocalCtx, REG_GE_OP_MODE) & ~0x0010) | ((eACmpOp << 4) & 0x0010);
        GE_WriteReg(&pGECtxLocal->halLocalCtx, REG_GE_OP_MODE, u16op);
    }
    else
    {
        u16en &= ~GE_EN_ACMP;
    }
    GE_WriteReg(&pGECtxLocal->halLocalCtx, REG_GE_EN, u16en);

    return E_GE_OK;
}

GE_Result MDrv_GE_SetAlphaTest(GE_Context *pGECtx, MS_BOOL enable, GE_ATestOp eATestOp, MS_U8 a_low, MS_U8 a_high)
{
    MS_U16 u16en, u16op;
    GE_CTX_LOCAL *pGECtxLocal = (GE_CTX_LOCAL *)pGECtx;

    u16en = GE_ReadReg(&pGECtxLocal->halLocalCtx, REG_GE_EN);
    if (enable)
    {
        u16en |= GE_EN_ATEST;
        GE_WriteReg(&pGECtxLocal->halLocalCtx, REG_GE_ATEST_TH, (a_low << 8) | a_high);

        u16op = (GE_ReadReg(&pGECtxLocal->halLocalCtx, REG_GE_OP_MODE) & ~0x0020) | (eATestOp << 5);
        GE_WriteReg(&pGECtxLocal->halLocalCtx, REG_GE_OP_MODE, u16op);
    }
    else
    {
        u16en &= ~GE_EN_ATEST;
    }
    GE_WriteReg(&pGECtxLocal->halLocalCtx, REG_GE_EN, u16en);

    return E_GE_OK;
}

GE_Result MDrv_GE_SetPalette(GE_Context *pGECtx, MS_U16 start, MS_U16 num, MS_U32 *palette)
{
    GE_CTX_LOCAL *pGECtxLocal = (GE_CTX_LOCAL *)pGECtx;
    MS_U32 i;

    if (palette == NULL)
    {
        GE_D_DBUG("%s: Null pointer\n", __FUNCTION__);
        return E_GE_FAIL_PARAM;
    }

    if ((start + num) > GE_PALETTE_NUM)
    {
        return E_GE_FAIL_PARAM;
    }

    for (i = 0; i < num; i++)
    {
        pGECtxLocal->halLocalCtx.u32Palette[start + i] = palette[i];
    }

    pGECtxLocal->halLocalCtx.bPaletteDirty = TRUE;

    return E_GE_OK;
}

GE_Result MDrv_GE_GetPalette(GE_Context *pGECtx, MS_U16 start, MS_U16 num, MS_U32 *palette)
{
    GE_CTX_LOCAL *pGECtxLocal = (GE_CTX_LOCAL *)pGECtx;
    MS_U32 i;

    if (palette == NULL)
    {
        GE_D_DBUG("%s: Null pointer\n", __FUNCTION__);
        return E_GE_FAIL_PARAM;
    }

    if ((MS_U32)(num - start + 1) > GE_PALETTE_NUM)
    {
        return E_GE_FAIL_PARAM;
    }

    for (i = start; i <= num; i++)
    {
        palette[i - start] = pGECtxLocal->halLocalCtx.u32Palette[i];
    }

    return E_GE_OK;
}

GE_Result MDrv_GE_SetYUVMode(GE_Context *pGECtx, GE_YUVMode *mode)
{
    MS_U16 u16YuvMode, u16Reg;
    GE_CTX_LOCAL *pGECtxLocal = (GE_CTX_LOCAL *)pGECtx;

    if (mode == NULL)
    {
        GE_D_DBUG("%s: Null pointer\n", __FUNCTION__);
        return E_GE_FAIL_PARAM;
    }

    u16Reg = GE_ReadReg(&pGECtxLocal->halLocalCtx, REG_GE_YUV_MODE);
    u16Reg &= ~0x00FF;
    u16YuvMode = mode->rgb2yuv;
    u16YuvMode |= (mode->out_range << 2) | (mode->in_range << 3);
    u16YuvMode |= (mode->src_fmt << 4);
    u16YuvMode |= (mode->dst_fmt << 6);

    GE_WriteReg(&pGECtxLocal->halLocalCtx, REG_GE_YUV_MODE, u16Reg | u16YuvMode);

    return E_GE_OK;
}

GE_Result MDrv_GE_SetSrcBuffer(GE_Context *pGECtx, GE_BufFmt src_fmt, MS_U16 pix_width, MS_U16 pix_height, MS_PHY addr, MS_U16 pitch, MS_U32 flags)
{
    GE_Result ret;
    GE_FmtCaps caps;
    MS_U16 u16fmt;
    MS_U8 miu;
    MS_U16 reg_val;
    GE_CTX_LOCAL *pGECtxLocal = (GE_CTX_LOCAL *)pGECtx;

    src_fmt = (GE_BufFmt)(src_fmt & 0xFF);
    ret = GE_GetFmtCaps(&pGECtxLocal->halLocalCtx, src_fmt, E_GE_BUF_SRC, &caps);
    if (ret != E_GE_OK)
    {
        GE_D_DBUG("%s: format fail\n", __FUNCTION__);
        return ret;
    }

    if (addr != ((addr + (caps.u8BaseAlign - 1)) & ~(caps.u8BaseAlign - 1)))
    {
        GE_D_DBUG("%s: address fail\n", __FUNCTION__);
        return E_GE_FAIL_ADDR;
    }

    if (pitch != ((pitch + (caps.u8PitchAlign - 1)) & ~(caps.u8PitchAlign - 1)))
    {
        GE_D_DBUG("%s: pitch fail\n", __FUNCTION__);
        return E_GE_FAIL_PITCH;
    }

    u16fmt = GE_GetFmt(src_fmt);
    GE_WriteReg(&pGECtxLocal->halLocalCtx, REG_GE_FMT, (GE_ReadReg(&pGECtxLocal->halLocalCtx, REG_GE_FMT) & ~0x001F) | u16fmt);

    pGECtxLocal->PhySrcAddr = _GFXAPI_PHYS_ADDR_IN_MIU(addr) | (addr & 0x80000000UL);

    miu = _GFXAPI_MIU_ID(addr);
    addr = GE_ConvertAPIAddr2HAL(&pGECtxLocal->halLocalCtx, miu, _GFXAPI_PHYS_ADDR_IN_MIU(addr));

    if (miu > 1)
    {
        reg_val = GE_ReadReg(&pGECtxLocal->halLocalCtx, REG_GE_YUV_MODE) | GE_YUV_SRC_MIU2;
    }
    else
    {
        reg_val = GE_ReadReg(&pGECtxLocal->halLocalCtx, REG_GE_YUV_MODE) & ~GE_YUV_SRC_MIU2;
    }
    GE_WriteReg(&pGECtxLocal->halLocalCtx, REG_GE_YUV_MODE, reg_val);

    GE_WriteReg(&pGECtxLocal->halLocalCtx, REG_GE_SRC_BASE_L, addr & 0xFFFF);
    GE_WriteReg(&pGECtxLocal->halLocalCtx, REG_GE_SRC_BASE_H, addr >> 16);

    GE_WriteReg(&pGECtxLocal->halLocalCtx, REG_GE_SRC_PITCH, pitch);

    if (flags & E_GE_FLAG_BUF_TILE)
    {
        ret = GE_SetSrcTile(&pGECtxLocal->halLocalCtx, TRUE);
    }
    else
    {
        GE_SetSrcTile(&pGECtxLocal->halLocalCtx, FALSE);
    }

    return ret;
}

GE_Result MDrv_GE_GetBufferInfo(GE_Context *pGECtx, GE_BufInfo *bufinfo)
{
    GE_CTX_LOCAL *pGECtxLocal = (GE_CTX_LOCAL *)pGECtx;

    bufinfo->srcfmt = pGECtxLocal->ctxHeader.pBufInfo.srcfmt;
    bufinfo->dstfmt = pGECtxLocal->ctxHeader.pBufInfo.dstfmt;

    bufinfo->srcpit = GE_ReadReg(&pGECtxLocal->halLocalCtx, REG_GE_SRC_PITCH);
    bufinfo->dstpit = GE_ReadReg(&pGECtxLocal->halLocalCtx, REG_GE_DST_PITCH);

    bufinfo->dstaddr = pGECtxLocal->PhyDstAddr;
    bufinfo->srcaddr = pGECtxLocal->PhySrcAddr;

    return E_GE_OK;
}

GE_Result MDrv_GE_SetDstBuffer(GE_Context *pGECtx, GE_BufFmt dst_fmt, MS_U16 pix_width, MS_U16 pix_height, MS_PHY addr, MS_U16 pitch, MS_U32 flags)
{
    GE_Result ret;
    GE_FmtCaps caps;
    MS_U16 u16fmt;
    MS_U8 miu;
    MS_U16 reg_val;
    GE_CTX_LOCAL *pGECtxLocal = (GE_CTX_LOCAL *)pGECtx;

    dst_fmt = (GE_BufFmt)(dst_fmt & 0xFF);
    ret = GE_GetFmtCaps(&pGECtxLocal->halLocalCtx, dst_fmt, E_GE_BUF_DST, &caps);
    if (ret != E_GE_OK)
    {
        GE_D_DBUG("%s: format fail\n", __FUNCTION__);
        return ret;
    }

    if (addr != ((addr + (caps.u8BaseAlign - 1)) & ~(caps.u8BaseAlign - 1)))
    {
        GE_D_DBUG("%s: address fail\n", __FUNCTION__);
        return E_GE_FAIL_ADDR;
    }

    if (pitch != ((pitch + (caps.u8PitchAlign - 1)) & ~(caps.u8PitchAlign - 1)))
    {
        GE_D_DBUG("%s: pitch fail\n", __FUNCTION__);
        return E_GE_FAIL_PITCH;
    }

    u16fmt = GE_GetFmt(dst_fmt);
    GE_WriteReg(&pGECtxLocal->halLocalCtx, REG_GE_FMT, (GE_ReadReg(&pGECtxLocal->halLocalCtx, REG_GE_FMT) & ~0x1F00) | (u16fmt << 8));

    pGECtxLocal->PhyDstAddr = _GFXAPI_PHYS_ADDR_IN_MIU(addr) | (addr & 0x80000000UL);

    miu = _GFXAPI_MIU_ID(addr);
    addr = GE_ConvertAPIAddr2HAL(&pGECtxLocal->halLocalCtx, miu, _GFXAPI_PHYS_ADDR_IN_MIU(addr));

    if (miu > 1)
    {
        reg_val = GE_ReadReg(&pGECtxLocal->halLocalCtx, REG_GE_YUV_MODE) | GE_YUV_DST_MIU2;
    }
    else
    {
        reg_val = GE_ReadReg(&pGECtxLocal->halLocalCtx, REG_GE_YUV_MODE) & ~GE_YUV_DST_MIU2;
    }
    GE_WriteReg(&pGECtxLocal->halLocalCtx, REG_GE_YUV_MODE, reg_val);

    GE_WriteReg(&pGECtxLocal->halLocalCtx, REG_GE_DST_BASE_L, addr & 0xFFFF);
    GE_WriteReg(&pGECtxLocal->halLocalCtx, REG_GE_DST_BASE_H, addr >> 16);

    GE_WriteReg(&pGECtxLocal->halLocalCtx, REG_GE_DST_PITCH, pitch);

    if (flags & E_GE_FLAG_BUF_TILE)
    {
        ret = GE_SetDstTile(&pGECtxLocal->halLocalCtx, TRUE);
    }
    else
    {
        GE_SetDstTile(&pGECtxLocal->halLocalCtx, FALSE);
    }

    return ret;
}

GE_Result MDrv_GE_BitBltByTwoSourceBuffer(GE_Context *pGECtx, GE_BufFmt dst_fmt, GE_Rect *pSrc0Rect, GE_Rect *pSrc1Rect, GE_Rect *pDestRect, MS_PHY addr, MS_U16 pitch, MS_U32 flags, GE_ScaleInfo *scaleinfo)
{
    GE_Result ret;
    GE_FmtCaps caps;
    MS_U16 u16fmt = 0;
    MS_U16 u16en = 0;
    GE_Point v0, v1;
    MS_U8 miu;
    MS_U16 reg_val;
    GE_CTX_LOCAL *pGECtxLocal = (GE_CTX_LOCAL *)pGECtx;
    GE_Rect src;
    GE_DstBitBltType dst;

    if (pGECtxLocal->halLocalCtx.pGeChipPro->bSupportTwoSourceBitbltMode == FALSE)
    {
        return E_GE_NOT_SUPPORT;
    }

    dst_fmt = (GE_BufFmt)(dst_fmt & 0xFF);
    ret = GE_GetFmtCaps(&pGECtxLocal->halLocalCtx, dst_fmt, E_GE_BUF_DST, &caps);
    if (ret != E_GE_OK)
    {
        GE_D_DBUG("%s: format fail\n", __FUNCTION__);
        return ret;
    }

    if (addr != ((addr + (caps.u8BaseAlign - 1)) & ~(caps.u8BaseAlign - 1)))
    {
        GE_D_DBUG("%s: address fail\n", __FUNCTION__);
        return E_GE_FAIL_ADDR;
    }

    if (pitch != ((pitch + (caps.u8PitchAlign - 1)) & ~(caps.u8PitchAlign - 1)))
    {
        GE_D_DBUG("%s: pitch fail\n", __FUNCTION__);
        return E_GE_FAIL_PITCH;
    }

    if (flags & E_GE_FLAG_BLT_STRETCH)
    {
        MS_U16 src1fmt;
        MS_U16 destfmt;

        src1fmt = (GE_ReadReg(&pGECtxLocal->halLocalCtx, REG_GE_FMT) & 0x1F00) >> 8;
        destfmt = GE_GetFmt(dst_fmt);
        if (src1fmt != destfmt)
        {
            GE_D_DBUG("[%s] Two source stretch bitblt HW limitation: src1 format and dest format must be the same. src1 format:%d, dest format:%d\n", __FUNCTION__, src1fmt, destfmt);
            return E_GE_FAIL_STRETCH;
        }
    }

    GEWD_ReadReg(&pGECtxLocal->halLocalCtx, REG_GE_EN, &u16en);
    u16en |= GE_EN_GE;
    GEWD_WriteReg(&pGECtxLocal->halLocalCtx, REG_GE_EN, u16en);

    GEWD_ReadReg(&pGECtxLocal->halLocalCtx, REG_GE_FMT, &u16fmt);
    u16fmt = (u16fmt & ~0x1F00) | (GE_GetFmt(dst_fmt) << 8);
    GEWD_WriteReg(&pGECtxLocal->halLocalCtx, REG_GE_FMT, u16fmt);

    miu = _GFXAPI_MIU_ID(addr);
    addr = GE_ConvertAPIAddr2HAL(&pGECtxLocal->halLocalCtx, miu, _GFXAPI_PHYS_ADDR_IN_MIU(addr));
    if (miu > 1)
    {
        reg_val = GE_ReadReg(&pGECtxLocal->halLocalCtx, REG_GE_YUV_MODE) | GE_YUV_DST_MIU2;
    }
    else
    {
        reg_val = GE_ReadReg(&pGECtxLocal->halLocalCtx, REG_GE_YUV_MODE) & ~GE_YUV_DST_MIU2;
    }
    GE_WriteReg(&pGECtxLocal->halLocalCtx, REG_GE_YUV_MODE, reg_val);

    GEWD_WriteReg(&pGECtxLocal->halLocalCtx, REG_GE_DST_BASE_L, addr & 0xFFFF);
    GEWD_WriteReg(&pGECtxLocal->halLocalCtx, REG_GE_DST_BASE_H, addr >> 16);

    GEWD_WriteReg(&pGECtxLocal->halLocalCtx, REG_GE_DST_PITCH, pitch);

    v0.x = pDestRect->x;
    v0.y = pDestRect->y;
    v1.x = v0.x + pDestRect->width - 1;
    v1.y = v0.y + pDestRect->height - 1;

    GEWD_WriteReg(&pGECtxLocal->halLocalCtx, REG_GE_PRIM_V0_X, v0.x);
    GEWD_WriteReg(&pGECtxLocal->halLocalCtx, REG_GE_PRIM_V0_Y, v0.y);
    GEWD_WriteReg(&pGECtxLocal->halLocalCtx, REG_GE_PRIM_V1_X, v1.x);
    GEWD_WriteReg(&pGECtxLocal->halLocalCtx, REG_GE_PRIM_V1_Y, v1.y);

    src.x = pSrc0Rect->x;
    src.y = pSrc0Rect->y;
    src.width = pSrc0Rect->width;
    src.height = pSrc0Rect->height;
    dst.dstblk.x = pSrc1Rect->x;
    dst.dstblk.y = pSrc1Rect->y;
    dst.dstblk.width = pSrc1Rect->width;
    dst.dstblk.height = pSrc1Rect->height;

    ret = MDrv_GE_BitBltEX(pGECtx, &src, &dst, flags, scaleinfo);
    GEWD_ReadReg(&pGECtxLocal->halLocalCtx, REG_GE_EN, &u16en);
    u16en &= ~GE_EN_GE;
    GEWD_WriteReg(&pGECtxLocal->halLocalCtx, REG_GE_EN, u16en);

    return ret;
}

GE_Result MDrv_GE_DrawLine(GE_Context *pGECtx, GE_Point *v0, GE_Point *v1, MS_U32 color, MS_U32 color2, MS_U32 flags, MS_U32 width)
{
    MS_U16 u16cmd;
    MS_U16 u16cfg;
    MS_U16 dw, dh, dminor, dmajor;
    MS_BOOL y_major;
    MS_U32 u32Start;
    MS_U32 u32End;
    MS_U32 i;
    MS_BOOL bDstXInv;
    GE_CTX_LOCAL *pGECtxLocal = (GE_CTX_LOCAL *)pGECtx;

    if ((v0 == NULL) ||
        (v1 == NULL))
    {
        GE_D_DBUG("%s: NULL pointer\n", __FUNCTION__);
        return E_GE_FAIL_PARAM;
    }

    if (GE_FastClip(pGECtx, v0->x, v0->y, v1->x, v1->y) && (width == 1))
    {
        return E_GE_NOT_DRAW;
    }

    dw = (v0->x >= v1->x) ? (v0->x - v1->x) : (v1->x - v0->x);
    dh = (v0->y >= v1->y) ? (v0->y - v1->y) : (v1->y - v0->y);

    if (dw >= dh)
    {
        y_major = (dw == 0) ? TRUE : FALSE;
    }
    else
    {
        y_major = TRUE;
    }

    GE_Restore_PaletteContext(pGECtxLocal);

    GE_SetRotate(&pGECtxLocal->halLocalCtx, E_GE_ROTATE_0);
    u16cfg = GE_ReadReg(&pGECtxLocal->halLocalCtx, REG_GE_CFG);
    u16cfg &= ~(GE_CFG_BLT_STRETCH | GE_CFG_BLT_ITALIC);
    GE_WriteReg(&pGECtxLocal->halLocalCtx, REG_GE_CFG, u16cfg);

    if (y_major)
    {
        dmajor = dh;
        dminor = dw;
        dminor = GE_Divide2Fixed(dminor, dmajor, 1, 12, 0);
        if (v0->x > v1->x)
        {
            dminor = (1 << 14) - dminor;
        }
        u16cmd = (v0->y > v1->y) ? GE_DST_DIR_X_INV : 0;
        GE_WriteReg(&pGECtxLocal->halLocalCtx, REG_GE_LINE_DELTA, (dminor << 1) | GE_LINE_MAJOR_Y);
    }
    else
    {
        dmajor = dw;
        dminor = dh;
        dminor = GE_Divide2Fixed(dminor, dmajor, 1, 12, 0);
        if (v0->y > v1->y)
        {
            dminor = (1 << 14) - dminor;
        }
        u16cmd = (v0->x > v1->x) ? GE_DST_DIR_X_INV : 0;
        GE_WriteReg(&pGECtxLocal->halLocalCtx, REG_GE_LINE_DELTA, dminor << 1);
    }

    GE_WriteReg(&pGECtxLocal->halLocalCtx, REG_GE_PRIM_C_L, color & 0xFFFF);
    GE_WriteReg(&pGECtxLocal->halLocalCtx, REG_GE_PRIM_C_H, color >> 16);

    if (flags & E_GE_FLAG_LINE_GRADIENT)
    {
        GE_ColorDelta delta;

        GE_CalcColorDelta(color, color2, dmajor, &delta);

        GE_WriteReg(&pGECtxLocal->halLocalCtx, REG_GE_PRIM_RDX_L, delta.r & 0xFFFF);
        GE_WriteReg(&pGECtxLocal->halLocalCtx, REG_GE_PRIM_RDX_H, delta.r >> 16);

        GE_WriteReg(&pGECtxLocal->halLocalCtx, REG_GE_PRIM_GDX_L, delta.g & 0xFFFF);
        GE_WriteReg(&pGECtxLocal->halLocalCtx, REG_GE_PRIM_GDX_H, delta.g >> 16);

        GE_WriteReg(&pGECtxLocal->halLocalCtx, REG_GE_PRIM_BDX_L, delta.b & 0xFFFF);
        GE_WriteReg(&pGECtxLocal->halLocalCtx, REG_GE_PRIM_BDX_H, delta.b >> 16);

        GE_WriteReg(&pGECtxLocal->halLocalCtx, REG_GE_PRIM_ADX, delta.a);

        u16cmd |= GE_LINE_GRADIENT;
    }

    GE_WriteReg(&pGECtxLocal->halLocalCtx, REG_GE_PRIM_V0_X, v0->x);
    GE_WriteReg(&pGECtxLocal->halLocalCtx, REG_GE_PRIM_V0_Y, v0->y);
    GE_WriteReg(&pGECtxLocal->halLocalCtx, REG_GE_PRIM_V1_X, v1->x);
    GE_WriteReg(&pGECtxLocal->halLocalCtx, REG_GE_PRIM_V1_Y, v1->y);
    GE_WriteReg(&pGECtxLocal->halLocalCtx, REG_GE_LINE_LENGTH, dmajor);

    u16cmd |= GE_PRIM_LINE;

    u32Start = v0->x;
    u32End = v1->x;

    if (y_major)
    {
        if (v0->y >= v1->y)
        {
            if (v1->y > 1)
            {
                GE_WriteReg(&pGECtxLocal->halLocalCtx, REG_GE_PRIM_V1_Y, v1->y - 2);
            }
            else
            {
                GE_WriteReg(&pGECtxLocal->halLocalCtx, REG_GE_PRIM_V1_Y, v1->y);
            }
        }
        else
        {
            GE_WriteReg(&pGECtxLocal->halLocalCtx, REG_GE_PRIM_V1_Y, v1->y + 2);
        }

        for (i = 0; i <= width; i++)
        {
            GE_WriteReg(&pGECtxLocal->halLocalCtx, REG_GE_LINE_LENGTH, dmajor + 1);

            GE_WriteReg(&pGECtxLocal->halLocalCtx, REG_GE_PRIM_V0_X, u32Start + i);
            GE_WriteReg(&pGECtxLocal->halLocalCtx, REG_GE_PRIM_V1_X, u32End + i);

            bDstXInv = (u16cmd & GE_DST_DIR_X_INV) ? TRUE : FALSE;
            HAL_GE_AdjustDstWin(&pGECtxLocal->halLocalCtx, bDstXInv);

            GE_WriteReg(&pGECtxLocal->halLocalCtx, REG_GE_CMD, u16cmd);
        }
    }
    else
    {
        if (u32Start >= u32End)
        {
            if (u32End > 1)
            {
                GE_WriteReg(&pGECtxLocal->halLocalCtx, REG_GE_PRIM_V1_X, u32End - 2);
            }
            else
            {
                GE_WriteReg(&pGECtxLocal->halLocalCtx, REG_GE_PRIM_V1_X, u32End);
            }
        }
        else
        {
            GE_WriteReg(&pGECtxLocal->halLocalCtx, REG_GE_PRIM_V1_X, u32End + 2);
        }

        u32Start = v0->y;
        u32End = v1->y;
        for (i = 0; i <= width; i++)
        {
            GE_WriteReg(&pGECtxLocal->halLocalCtx, REG_GE_LINE_LENGTH, dmajor + 1);

            GE_WriteReg(&pGECtxLocal->halLocalCtx, REG_GE_PRIM_V0_Y, u32Start + i);
            GE_WriteReg(&pGECtxLocal->halLocalCtx, REG_GE_PRIM_V1_Y, u32End + i);

            bDstXInv = (u16cmd & GE_DST_DIR_X_INV) ? TRUE : FALSE;
            HAL_GE_AdjustDstWin(&pGECtxLocal->halLocalCtx, bDstXInv);

            GE_WriteReg(&pGECtxLocal->halLocalCtx, REG_GE_CMD, u16cmd);
        }
    }

    return E_GE_OK;
}

GE_Result MDrv_GE_FillRect(GE_Context *pGECtx, GE_Rect *rect, MS_U32 color, MS_U32 color2, MS_U32 flags)
{
    MS_U16 u16cmd = 0;
    MS_U16 u16cfg;
    MS_U16 u16fmt;
    MS_U16 u16fmt2;
    GE_ColorDelta delta;
    MS_U32 color_right_top = 0;
    MS_BOOL bDstXInv;
    GE_CTX_LOCAL *pGECtxLocal = (GE_CTX_LOCAL *)pGECtx;

    if (rect == NULL)
    {
        GE_D_DBUG("%s: Null pointer\n", __FUNCTION__);
        return E_GE_FAIL_PARAM;
    }

    if ((rect->width == 0) || (rect->height == 0))
    {
        return E_GE_FAIL_PARAM;
    }

    if (GE_FastClip(pGECtx, rect->x, rect->y, rect->x + rect->width - 1, rect->y + rect->height - 1))
    {
        return E_GE_NOT_DRAW;
    }

    GE_Restore_PaletteContext(pGECtxLocal);

    GE_SetRotate(&pGECtxLocal->halLocalCtx, E_GE_ROTATE_0);
    u16cfg = GE_ReadReg(&pGECtxLocal->halLocalCtx, REG_GE_CFG);
    if (pGECtxLocal->halLocalCtx.pGeChipPro->bSupportSpiltMode)
    {
        u16cfg &= ~GE_CFG_SPLIT_MODE;
    }
    u16cfg &= ~(GE_CFG_BLT_STRETCH | GE_CFG_BLT_ITALIC);
    GE_WriteReg(&pGECtxLocal->halLocalCtx, REG_GE_CFG, u16cfg);

    GE_WriteReg(&pGECtxLocal->halLocalCtx, REG_GE_PRIM_V0_X, rect->x);
    GE_WriteReg(&pGECtxLocal->halLocalCtx, REG_GE_PRIM_V0_Y, rect->y);
    GE_WriteReg(&pGECtxLocal->halLocalCtx, REG_GE_PRIM_V1_X, rect->x + rect->width - 1);
    GE_WriteReg(&pGECtxLocal->halLocalCtx, REG_GE_PRIM_V1_Y, rect->y + rect->height - 1);

    if (pGECtxLocal->halLocalCtx.pGeChipPro->bFourPixelModeStable)
    {
        GE_WriteReg(&pGECtxLocal->halLocalCtx, REG_GE_STBB_WIDTH, rect->width);
        GE_WriteReg(&pGECtxLocal->halLocalCtx, REG_GE_STBB_HEIGHT, rect->height);

        u16fmt = GE_ReadReg(&pGECtxLocal->halLocalCtx, REG_GE_FMT) & 0x1F00;
        u16fmt2 = u16fmt >> 8;
        GE_WriteReg(&pGECtxLocal->halLocalCtx, REG_GE_FMT, u16fmt | u16fmt2);
    }

    GE_WriteReg(&pGECtxLocal->halLocalCtx, REG_GE_PRIM_C_L, color & 0xFFFF);
    GE_WriteReg(&pGECtxLocal->halLocalCtx, REG_GE_PRIM_C_H, color >> 16);

    if ((flags & (E_GE_FLAG_RECT_GRADIENT_X | E_GE_FLAG_RECT_GRADIENT_Y)) == (E_GE_FLAG_RECT_GRADIENT_X | E_GE_FLAG_RECT_GRADIENT_Y))
    {
        MS_U8 a0, r0, g0, b0;
        MS_U8 a1, r1, g1, b1;
        MS_U8 a2, r2, g2, b2;

        b0 = color & 0xFF;
        g0 = (color >> 8) & 0xFF;
        r0 = (color >> 16) & 0xFF;
        a0 = (color >> 24) & 0xFF;
        b1 = color2 & 0xFF;
        g1 = (color2 >> 8) & 0xFF;
        r1 = (color2 >> 16) & 0xFF;
        a1 = (color2 >> 24) & 0xFF;

        b2 = b0 + ((b1 - b0) * rect->width * rect->width) / (rect->width * rect->width + rect->height * rect->height);
        g2 = g0 + ((g1 - g0) * rect->width * rect->width) / (rect->width * rect->width + rect->height * rect->height);
        r2 = r0 + ((r1 - r0) * rect->width * rect->width) / (rect->width * rect->width + rect->height * rect->height);
        a2 = a0 + ((a1 - a0) * rect->width * rect->width) / (rect->width * rect->width + rect->height * rect->height);
        color_right_top = (a2 << 24) | (r2 << 16) | (g2 << 8) | b2;
    }
    else if (flags & E_GE_FLAG_RECT_GRADIENT_X)
    {
        color_right_top = color2;
    }
    else if (flags & E_GE_FLAG_RECT_GRADIENT_Y)
    {
        color_right_top = color;
    }

    if ((flags & E_GE_FLAG_RECT_GRADIENT_X) && (rect->width > 1))
    {
        GE_CalcColorDelta(color, color_right_top, rect->width - 1, &delta);
        GE_WriteReg(&pGECtxLocal->halLocalCtx, REG_GE_PRIM_RDX_L, delta.r & 0xFFFF);
        GE_WriteReg(&pGECtxLocal->halLocalCtx, REG_GE_PRIM_RDX_H, delta.r >> 16);
        GE_WriteReg(&pGECtxLocal->halLocalCtx, REG_GE_PRIM_GDX_L, delta.g & 0xFFFF);
        GE_WriteReg(&pGECtxLocal->halLocalCtx, REG_GE_PRIM_GDX_H, delta.g >> 16);
        GE_WriteReg(&pGECtxLocal->halLocalCtx, REG_GE_PRIM_BDX_L, delta.b & 0xFFFF);
        GE_WriteReg(&pGECtxLocal->halLocalCtx, REG_GE_PRIM_BDX_H, delta.b >> 16);
        GE_WriteReg(&pGECtxLocal->halLocalCtx, REG_GE_PRIM_ADX, delta.a);
        u16cmd |= GE_RECT_GRADIENT_X;
    }

    if ((flags & E_GE_FLAG_RECT_GRADIENT_Y) && (rect->height > 1))
    {
        GE_CalcColorDelta(color_right_top, color2, rect->height - 1, &delta);
        GE_WriteReg(&pGECtxLocal->halLocalCtx, REG_GE_PRIM_RDY_L, delta.r & 0xFFFF);
        GE_WriteReg(&pGECtxLocal->halLocalCtx, REG_GE_PRIM_RDY_H, delta.r >> 16);
        GE_WriteReg(&pGECtxLocal->halLocalCtx, REG_GE_PRIM_GDY_L, delta.g & 0xFFFF);
        GE_WriteReg(&pGECtxLocal->halLocalCtx, REG_GE_PRIM_GDY_H, delta.g >> 16);
        GE_WriteReg(&pGECtxLocal->halLocalCtx, REG_GE_PRIM_BDY_L, delta.b & 0xFFFF);
        GE_WriteReg(&pGECtxLocal->halLocalCtx, REG_GE_PRIM_BDY_H, delta.b >> 16);
        GE_WriteReg(&pGECtxLocal->halLocalCtx, REG_GE_PRIM_ADY, delta.a);
        u16cmd |= GE_RECT_GRADIENT_Y;
    }

    bDstXInv = FALSE;
    HAL_GE_AdjustDstWin(&pGECtxLocal->halLocalCtx, bDstXInv);

    GE_WriteReg(&pGECtxLocal->halLocalCtx, REG_GE_CMD, GE_PRIM_RECT | u16cmd);

    return E_GE_OK;
}

GE_Result MDrv_GE_FillTrapezoid(GE_Context *pGECtx, GE_Trapezoid *pGeTrapezoid, MS_U32 u32ColorS, MS_U32 u32ColorE, MS_U32 u32Flags)
{
    GE_Result geResult;
    GE_CTX_LOCAL *pGECtxLocal = (GE_CTX_LOCAL *)pGECtx;
    GE_Normalized_Trapezoid geNormTrapezoid;
    GE_ColorDelta geColorDeltaX, geColorDeltaY;
    GE_ColorDelta *pGeColorDeltaX = NULL, *pGeColorDeltaY = NULL;
    MS_BOOL bYTrapezoid = (u32Flags & E_GE_FLAG_TRAPEZOID_Y) ? TRUE : FALSE;

    if (pGeTrapezoid == NULL)
    {
        GE_D_DBUG("%s: Null pointer\n", __FUNCTION__);
        return E_GE_FAIL_PARAM;
    }

    if (((pGeTrapezoid->u16Y0 >= pGeTrapezoid->u16Y1) && !bYTrapezoid) ||
        ((pGeTrapezoid->u16X0 <= pGeTrapezoid->u16X1) && bYTrapezoid) ||
        (pGeTrapezoid->u16DeltaTop == 0) ||
        (pGeTrapezoid->u16DeltaBottom == 0))
    {
        return E_GE_FAIL_PARAM;
    }

    if (GE_FastClipTrapezoid(pGECtx, pGeTrapezoid->u16X0, pGeTrapezoid->u16Y0, pGeTrapezoid->u16X1, pGeTrapezoid->u16Y1,
                             pGeTrapezoid->u16DeltaTop, pGeTrapezoid->u16DeltaBottom, bYTrapezoid))
    {
        return E_GE_NOT_DRAW;
    }

    GE_NormalizeTrapezoidDef(pGeTrapezoid, &geNormTrapezoid, bYTrapezoid);

    if (u32Flags & E_GE_FLAG_TRAPEZOID_GRADIENT_X)
    {
        pGeColorDeltaX = &geColorDeltaX;
        if (bYTrapezoid)
        {
            GE_CalcColorDelta(u32ColorS, u32ColorE, pGeTrapezoid->u16X0 - pGeTrapezoid->u16X1, pGeColorDeltaX);
        }
        else
        {
            GE_CalcColorDelta(u32ColorS, u32ColorE, pGeTrapezoid->u16DeltaTop, pGeColorDeltaX);
        }
    }

    if (u32Flags & E_GE_FLAG_TRAPEZOID_GRADIENT_Y)
    {
        pGeColorDeltaY = &geColorDeltaY;
        if (bYTrapezoid)
        {
            GE_CalcColorDelta(u32ColorS, u32ColorE, pGeTrapezoid->u16DeltaTop, pGeColorDeltaY);
        }
        else
        {
            GE_CalcColorDelta(u32ColorS, u32ColorE, pGeTrapezoid->u16Y1 - pGeTrapezoid->u16Y0, pGeColorDeltaY);
        }
    }

    GE_Restore_PaletteContext(pGECtxLocal);

    geResult = GE_FillTrapezoid(&pGECtxLocal->halLocalCtx, bYTrapezoid, &geNormTrapezoid, u32ColorS, pGeColorDeltaX, pGeColorDeltaY);
    if (geResult != E_GE_OK)
    {
        geResult = GE_TrapezoidFill(pGECtxLocal, bYTrapezoid, &geNormTrapezoid, u32ColorS, u32ColorE, pGeColorDeltaX, pGeColorDeltaY);
    }

    return geResult;
}

GE_Result MDrv_GE_BitBltEX(GE_Context *pGECtx, GE_Rect *src, GE_DstBitBltType *dst, MS_U32 flags, GE_ScaleInfo *scaleinfo)
{
    MS_U16 u16cmd = 0;
    MS_U16 u16cfg = 0;
    MS_U16 u16en = 0;
    MS_U16 temp;
    MS_BOOL bOverlap = FALSE;
    MS_BOOL bNonOnePixelMode = FALSE;
    GE_Point v0, v1, v2;
    MS_U8 u8Rot;
    PatchBitBltInfo patchBitBltInfo;
    MS_BOOL bDstXInv = FALSE;
    MS_U16 u16tmp, Srcfmt, Dstfmt;
    MS_U16 u16tmp_dy;
    GE_CTX_LOCAL *pGECtxLocal = (GE_CTX_LOCAL *)pGECtx;

    if ((src == NULL) ||
        (dst == NULL))
    {
        GE_D_DBUG("%s: Null pointer\n", __FUNCTION__);
        return E_GE_FAIL_PARAM;
    }

    if (flags & (E_GE_FLAG_TRAPEZOID_X | E_GE_FLAG_TRAPEZOID_Y))
    {
        return MDrv_GE_BitBltEX_Trape(pGECtx, src, dst, flags, scaleinfo);
    }

    if ((src->width == 0) || (src->height == 0) || (dst->dstblk.width == 0) || (dst->dstblk.height == 0))
    {
        return E_GE_FAIL_PARAM;
    }

    if (GE_FastClip(pGECtx, dst->dstblk.x, dst->dstblk.y, dst->dstblk.x + dst->dstblk.width - 1, dst->dstblk.y + dst->dstblk.height - 1))
    {
        if (!(flags & (E_GE_FLAG_BLT_ITALIC | E_GE_FLAG_BLT_ROTATE_90 | E_GE_FLAG_BLT_ROTATE_180 | E_GE_FLAG_BLT_ROTATE_270)))
        {
            return E_GE_NOT_DRAW;
        }
    }

    if (flags & E_GE_FLAG_BLT_OVERLAP)
    {
        if (flags & (E_GE_FLAG_BLT_STRETCH | E_GE_FLAG_BLT_ITALIC | E_GE_FLAG_BLT_MIRROR_H | E_GE_FLAG_BLT_MIRROR_V | E_GE_FLAG_BLT_ROTATE_90 | E_GE_FLAG_BLT_ROTATE_180 | E_GE_FLAG_BLT_ROTATE_270))
        {
            return E_GE_FAIL_OVERLAP;
        }

        bOverlap = GE_RectOverlap(pGECtxLocal, src, dst);
    }

    if (flags & E_GE_FLAG_BLT_ITALIC)
    {
        if (flags & (E_GE_FLAG_BLT_MIRROR_H | E_GE_FLAG_BLT_MIRROR_V | E_GE_FLAG_BLT_ROTATE_90 | E_GE_FLAG_BLT_ROTATE_180 | E_GE_FLAG_BLT_ROTATE_270))
        {
            return E_GE_FAIL_ITALIC;
        }
    }

    GE_SetRotate(&pGECtxLocal->halLocalCtx, E_GE_ROTATE_0);
    u16cfg = GE_ReadReg(&pGECtxLocal->halLocalCtx, REG_GE_CFG) & ~(GE_CFG_BLT_STRETCH | GE_CFG_BLT_ITALIC);

    if (flags & E_GE_FLAG_BYPASS_STBCOEF)
    {
        if (scaleinfo == NULL)
        {
            return E_GE_FAIL_PARAM;
        }
    }

    if ((flags & E_GE_FLAG_BLT_STRETCH) || (flags & E_GE_FLAG_BYPASS_STBCOEF))
    {
        u16cfg |= GE_CFG_BLT_STRETCH;
        if (flags & E_GE_FLAG_STRETCH_NEAREST)
        {
            u16cmd |= GE_STRETCH_NEAREST;
        }
        u16cmd |= GE_STRETCH_BITBLT;
    }
    else
    {
        if ((src->width != dst->dstblk.width) || (src->height != dst->dstblk.height))
        {
            return E_GE_FAIL_STRETCH;
        }
    }

    if (GE_SetBltScaleRatio(&pGECtxLocal->halLocalCtx, src, dst, (GE_Flag)flags, scaleinfo) == E_GE_FAIL_PARAM)
    {
        return E_GE_FAIL_PARAM;
    }

    u16tmp = GE_ReadReg(&pGECtxLocal->halLocalCtx, REG_GE_FMT);
    Srcfmt = u16tmp & 0x1F;
    Dstfmt = (u16tmp >> 8) & 0x1F;
    if ((Srcfmt == GE_FMT_I8) && (Dstfmt != GE_FMT_I8))
    {
        pGECtxLocal->bSrcPaletteOn = TRUE;
    }
    else
    {
        pGECtxLocal->bSrcPaletteOn = FALSE;
    }

    GE_Restore_PaletteContext(pGECtxLocal);

    v0.x = dst->dstblk.x;
    v0.y = dst->dstblk.y;
    v1.x = v0.x + dst->dstblk.width - 1;
    v1.y = v0.y + dst->dstblk.height - 1;
    v2.x = src->x;
    v2.y = src->y;

    if (bOverlap)
    {
        if (v2.x < v0.x)
        {
            temp = v0.x;
            v0.x = v1.x;
            v1.x = temp;
            v2.x = src->x + src->width - 1;
            u16cmd |= (GE_SRC_DIR_X_INV | GE_DST_DIR_X_INV);
        }
        if (v2.y < v0.y)
        {
            temp = v0.y;
            v0.y = v1.y;
            v1.y = temp;
            v2.y = src->y + src->height - 1;
            u16cmd |= (GE_SRC_DIR_Y_INV | GE_DST_DIR_Y_INV);
        }
    }

    if (flags & E_GE_FLAG_BLT_MIRROR_H)
    {
        u16cmd |= GE_SRC_DIR_X_INV;
    }

    if (flags & E_GE_FLAG_BLT_MIRROR_V)
    {
        u16cmd |= GE_SRC_DIR_Y_INV;
    }

    if (flags & E_GE_FLAG_BLT_DST_MIRROR_H)
    {
        temp = v0.x;
        v0.x = v1.x;
        v1.x = temp;
        u16cmd |= GE_DST_DIR_X_INV;
    }

    if (flags & E_GE_FLAG_BLT_DST_MIRROR_V)
    {
        temp = v0.y;
        v0.y = v1.y;
        v1.y = temp;
        u16cmd |= GE_DST_DIR_Y_INV;
    }

    if (flags & E_GE_FLAG_BLT_ITALIC)
    {
        u16cfg |= GE_CFG_BLT_ITALIC;
    }

    if (flags & E_GE_FLAG_BLT_ROTATE_270)
    {
        GE_SetRotate(&pGECtxLocal->halLocalCtx, (GE_RotateAngle)((flags & E_GE_FLAG_BLT_ROTATE_270) >> 16));
    }

    GE_WriteReg(&pGECtxLocal->halLocalCtx, REG_GE_PRIM_V0_X, v0.x);
    GE_WriteReg(&pGECtxLocal->halLocalCtx, REG_GE_PRIM_V0_Y, v0.y);
    GE_WriteReg(&pGECtxLocal->halLocalCtx, REG_GE_PRIM_V1_X, v1.x);
    GE_WriteReg(&pGECtxLocal->halLocalCtx, REG_GE_PRIM_V1_Y, v1.y);
    GE_WriteReg(&pGECtxLocal->halLocalCtx, REG_GE_PRIM_V2_X, v2.x);
    GE_WriteReg(&pGECtxLocal->halLocalCtx, REG_GE_PRIM_V2_Y, v2.y);
    GE_WriteReg(&pGECtxLocal->halLocalCtx, REG_GE_STBB_WIDTH, src->width);

    u16tmp_dy = src->height;

    if (pGECtxLocal->halLocalCtx.bYScalingPatch)
    {
        if (u16tmp_dy > 5)
        {
            u16tmp_dy -= 5;
        }
    }

    GE_WriteReg(&pGECtxLocal->halLocalCtx, REG_GE_STBB_HEIGHT, u16tmp_dy);

    u8Rot = GE_ReadReg(&pGECtxLocal->halLocalCtx, REG_GE_ROT_MODE) & 0x0003;

    if (u8Rot == E_GE_ROTATE_0)
    {
        if (!bOverlap)
        {
            if (!(flags & E_GE_FLAG_BLT_DST_MIRROR_H))
            {
                GE_WriteReg(&pGECtxLocal->halLocalCtx, REG_GE_PRIM_V0_X, v0.x);
                GE_WriteReg(&pGECtxLocal->halLocalCtx, REG_GE_PRIM_V1_X, v0.x + dst->dstblk.width - 1);
            }
            if (!(flags & E_GE_FLAG_BLT_DST_MIRROR_V))
            {
                GE_WriteReg(&pGECtxLocal->halLocalCtx, REG_GE_PRIM_V0_Y, v0.y);
                GE_WriteReg(&pGECtxLocal->halLocalCtx, REG_GE_PRIM_V1_Y, v0.y + dst->dstblk.height - 1);
            }
        }
    }
    else if (u8Rot == E_GE_ROTATE_90)
    {
        GE_WriteReg(&pGECtxLocal->halLocalCtx, REG_GE_PRIM_V0_X, v0.x + dst->dstblk.height - 1);
        GE_WriteReg(&pGECtxLocal->halLocalCtx, REG_GE_PRIM_V0_Y, v0.y);
        GE_WriteReg(&pGECtxLocal->halLocalCtx, REG_GE_PRIM_V1_X, v0.x + dst->dstblk.height + dst->dstblk.width - 2);
        GE_WriteReg(&pGECtxLocal->halLocalCtx, REG_GE_PRIM_V1_Y, v0.y + dst->dstblk.height - 1);
    }
    else if (u8Rot == E_GE_ROTATE_180)
    {
        GE_WriteReg(&pGECtxLocal->halLocalCtx, REG_GE_PRIM_V0_X, v0.x + dst->dstblk.width - 1);
        GE_WriteReg(&pGECtxLocal->halLocalCtx, REG_GE_PRIM_V0_Y, v0.y + dst->dstblk.height - 1);
        GE_WriteReg(&pGECtxLocal->halLocalCtx, REG_GE_PRIM_V1_X, v0.x + dst->dstblk.width * 2 - 2);
        GE_WriteReg(&pGECtxLocal->halLocalCtx, REG_GE_PRIM_V1_Y, v0.y + dst->dstblk.height * 2 - 2);
    }
    else
    {
        GE_WriteReg(&pGECtxLocal->halLocalCtx, REG_GE_PRIM_V0_X, v0.x);
        GE_WriteReg(&pGECtxLocal->halLocalCtx, REG_GE_PRIM_V0_Y, v0.y + dst->dstblk.width - 1);
        GE_WriteReg(&pGECtxLocal->halLocalCtx, REG_GE_PRIM_V1_X, v0.x + dst->dstblk.width - 1);
        GE_WriteReg(&pGECtxLocal->halLocalCtx, REG_GE_PRIM_V1_Y, v0.y + dst->dstblk.height + dst->dstblk.width - 2);
    }

    u16cfg |= (GE_ReadReg(&pGECtxLocal->halLocalCtx, REG_GE_CFG) & 0x000F);

    if (pGECtxLocal->halLocalCtx.pGeChipPro->bSupportSpiltMode)
    {
        u16cfg |= GE_CFG_SPLIT_MODE;
    }

    GE_WriteReg(&pGECtxLocal->halLocalCtx, REG_GE_CFG, u16cfg);

    u16en = GE_ReadReg(&pGECtxLocal->halLocalCtx, REG_GE_EN);

    patchBitBltInfo.flags = flags;
    patchBitBltInfo.src.width = src->width;
    patchBitBltInfo.src.height = src->height;
    patchBitBltInfo.dst.dstblk.width = dst->dstblk.width;
    patchBitBltInfo.dst.dstblk.height = dst->dstblk.height;
    patchBitBltInfo.scaleinfo = scaleinfo;
    bNonOnePixelMode = GE_NonOnePixelModeCaps(&pGECtxLocal->halLocalCtx, &patchBitBltInfo);

    if (bNonOnePixelMode && (u16en & GE_EN_ONE_PIXEL_MODE))
    {
        GE_SetOnePixelMode(&pGECtxLocal->halLocalCtx, FALSE);
    }
    else if (!bNonOnePixelMode && !(u16en & GE_EN_ONE_PIXEL_MODE))
    {
        GE_SetOnePixelMode(&pGECtxLocal->halLocalCtx, TRUE);
    }

    u16tmp = GE_ReadReg(&pGECtxLocal->halLocalCtx, REG_GE_STBB_DX);
    u16tmp_dy = GE_ReadReg(&pGECtxLocal->halLocalCtx, REG_GE_STBB_DY);
    if (((flags & E_GE_FLAG_BLT_STRETCH) && ((u16tmp != 0x1000) || (u16tmp_dy != 0x1000))) || (u8Rot != E_GE_ROTATE_0))
    {
        HAL_GE_EnableCalcSrc_WidthHeight(&pGECtxLocal->halLocalCtx, FALSE);
    }
    else
    {
        HAL_GE_EnableCalcSrc_WidthHeight(&pGECtxLocal->halLocalCtx, TRUE);
    }

    if (u8Rot == E_GE_ROTATE_0)
    {
        bDstXInv = (u16cmd & GE_DST_DIR_X_INV) ? TRUE : FALSE;
        HAL_GE_AdjustDstWin(&pGECtxLocal->halLocalCtx, bDstXInv);
    }
    else
    {
        HAL_GE_AdjustRotateDstWin(&pGECtxLocal->halLocalCtx, u8Rot);
    }

    u16tmp = GE_ReadReg(&pGECtxLocal->halLocalCtx, REG_GE_FMT);
    Srcfmt = u16tmp & 0x1F;
    Dstfmt = (u16tmp >> 8) & 0x1F;
    if ((Srcfmt == Dstfmt) ||
        ((Srcfmt == GE_FMT_ARGB1555) && (Dstfmt == GE_FMT_ARGB1555_DST)) ||
        ((Srcfmt == GE_FMT_ARGB1555_DST) && (Dstfmt == GE_FMT_ARGB1555)))
    {
        MDrv_GE_SetDither(pGECtx, FALSE);
    }

    GE_WriteReg(&pGECtxLocal->halLocalCtx, REG_GE_CMD, GE_PRIM_BITBLT | u16cmd);

    if (u16en & GE_EN_ONE_PIXEL_MODE)
    {
        GE_SetOnePixelMode(&pGECtxLocal->halLocalCtx, TRUE);
    }
    else
    {
        GE_SetOnePixelMode(&pGECtxLocal->halLocalCtx, FALSE);
    }

    return E_GE_OK;
}

GE_Result MDrv_GE_BitBltEX_Trape(GE_Context *pGECtx, GE_Rect *pSrcRect, GE_DstBitBltType *pDstRect, MS_U32 u32Flags, GE_ScaleInfo *pScaleinfo)
{
    GE_Result geResult;
    GE_CTX_LOCAL *pGECtxLocal = (GE_CTX_LOCAL *)pGECtx;
    GE_Trapezoid *pGeTrapezoid = &pDstRect->dsttrapeblk;
    GE_Normalized_Trapezoid geNormTrapezoid;
    GE_ScaleInfo geScaleinfo, *pGeScaleInfo = (u32Flags & E_GE_FLAG_BYPASS_STBCOEF) ? pScaleinfo : &geScaleinfo;
    MS_BOOL bYTrapezoid = (u32Flags & E_GE_FLAG_TRAPEZOID_Y) ? TRUE : FALSE;

    if (NULL == pGeScaleInfo)
    {
        return E_GE_FAIL_PARAM;
    }

    if ((pSrcRect->width == 0) || (pSrcRect->height == 0) ||
        ((pGeTrapezoid->u16Y0 >= pGeTrapezoid->u16Y1) && !bYTrapezoid) ||
        ((pGeTrapezoid->u16X0 <= pGeTrapezoid->u16X1) && bYTrapezoid) ||
        (pGeTrapezoid->u16DeltaTop == 0) ||
        (pGeTrapezoid->u16DeltaBottom == 0))
    {
        return E_GE_FAIL_PARAM;
    }

    if (GE_FastClipTrapezoid(pGECtx, pGeTrapezoid->u16X0, pGeTrapezoid->u16Y0, pGeTrapezoid->u16X1, pGeTrapezoid->u16Y1,
                             pGeTrapezoid->u16DeltaTop, pGeTrapezoid->u16DeltaBottom, bYTrapezoid)
        && !(u32Flags & E_GE_FLAG_BLT_ITALIC))
    {
        return E_GE_NOT_DRAW;
    }

    if (u32Flags & E_GE_FLAG_BLT_OVERLAP)
    {
        if (!GE_TrapezoidOverlap(pSrcRect, pGeTrapezoid))
        {
            u32Flags &= ~E_GE_FLAG_BLT_OVERLAP;
        }
        else
        {
            return E_GE_FAIL_OVERLAP;
        }
    }

    if (u32Flags & E_GE_FLAG_BLT_ITALIC)
    {
        if (u32Flags & (E_GE_FLAG_BLT_MIRROR_H | E_GE_FLAG_BLT_MIRROR_V))
        {
            return E_GE_FAIL_ITALIC;
        }
    }

    u32Flags &= ~E_GE_FLAG_BLT_ROTATE_270;

    GE_NormalizeTrapezoidDef(pGeTrapezoid, &geNormTrapezoid, bYTrapezoid);

    if (!(u32Flags & E_GE_FLAG_BYPASS_STBCOEF))
    {
        if (bYTrapezoid)
        {
            GE_CalcBltScaleRatio(&pGECtxLocal->halLocalCtx, pSrcRect->width, pSrcRect->height,
                                 geNormTrapezoid.u16X0 - geNormTrapezoid.u16X1 + 1, pGeTrapezoid->u16DeltaTop, pGeScaleInfo);
        }
        else
        {
            GE_CalcBltScaleRatio(&pGECtxLocal->halLocalCtx, pSrcRect->width, pSrcRect->height,
                                 pGeTrapezoid->u16DeltaTop, geNormTrapezoid.u16Y1 - geNormTrapezoid.u16Y0 + 1, pGeScaleInfo);
        }
    }

    GE_Restore_PaletteContext(pGECtxLocal);

    geResult = GE_BitBltEX_Trape(&pGECtxLocal->halLocalCtx, pSrcRect, &geNormTrapezoid, u32Flags, pGeScaleInfo);
    if (geResult != E_GE_OK)
    {
        geResult = GE_TrapezoidBlit(pGECtxLocal, pSrcRect, &geNormTrapezoid, u32Flags, pGeScaleInfo);
    }

    return geResult;
}

GE_Result MDrv_SetBltScaleCoeff(MS_U16 coef)
{
    GE_SetBltScaleCoeff(coef);

    return E_GE_OK;
}

GE_Result MDrv_GetBltScaleCoeff(MS_U16 *coef)
{
    GE_GetBltScaleCoeff(coef);

    return E_GE_OK;
}

GE_Result MDrv_GE_WaitIdle(GE_Context *pGECtx)
{
    GE_CTX_LOCAL *pGECtxLocal = (GE_CTX_LOCAL *)pGECtx;

    GE_WaitIdle(&pGECtxLocal->halLocalCtx);

    return E_GE_OK;
}

static void GE_AtExit(void *pInstance)
{
    GE_CTX_LOCAL *pGECtxLocal = NULL;
    GFX_INSTANT_PRIVATE *psGFXInstPriTmp;

    UtopiaInstanceGetPrivate(pInstance, (void **)&psGFXInstPriTmp);
    pGECtxLocal = &psGFXInstPriTmp->GFXPrivate_g_drvGECtxLocal;

    UtopiaInstanceGetPrivate(pInstance, (void **)&psGFXInstPriTmp);

    if (pGECtxLocal->s32GE_Recursive_Lock_Cnt > 0)
    {
        pGECtxLocal->s32GE_Recursive_Lock_Cnt = 0;

        DrvGeOsReleaseMutex(&_gstDrvGeMutex);
    }
}

void MDrv_GE_Exit(void *pInstance)
{
    GE_CTX_LOCAL *pGECtxLocal = (GE_CTX_LOCAL *)pInstance;

    DrvGeOsSetClkOff();
    GE_AtExit(pInstance);

    HAL_GE_exit(&pGECtxLocal->halLocalCtx);

    DrvGeOsDestroyMutex(&_gstDrvGeMutex);
}

GE_Result MDrv_GE_Init(void *pInstance, GE_Config *cfg, GE_Context **ppGECtx)
{
    MS_U32 regaddr = 0x0;
    MS_PHY u32regsize = 0x0;
    GE_CTX_LOCAL *pGECtxLocal = NULL;
    GE_CTX_SHARED *pGEShared;
    MS_BOOL bNeedInitShared = FALSE;
    GFX_INSTANT_PRIVATE *psGFXInstPriTmp;

    UtopiaInstanceGetPrivate(pInstance, (void **)&psGFXInstPriTmp);
    pGECtxLocal = &psGFXInstPriTmp->GFXPrivate_g_drvGECtxLocal;
    pGECtxLocal->ctxHeader.pInstance = pInstance;

    DrvDeOsSetClk(0);

    memset(&g_drvGECtxShared, 0, sizeof(GE_CTX_SHARED));
    pGEShared = &g_drvGECtxShared;
    bNeedInitShared = TRUE;

    pGECtxLocal->u32GESEMID = 2;
    pGECtxLocal->u16GEPrevSEMID = 2;
    pGECtxLocal->bIsComp = cfg->bIsCompt;
    pGECtxLocal->bSrcPaletteOn = FALSE;
    pGECtxLocal->bDstPaletteOn = FALSE;
    pGECtxLocal->u32CTXInitMagic = GE_CTX_INIT_MAGIC;

    pGECtxLocal->pSharedCtx = pGEShared;
    GE_Init_HAL_Context(&pGECtxLocal->halLocalCtx, &pGEShared->halSharedCtx, bNeedInitShared);

    pGEShared->bInit = TRUE;
    pGEShared->u32VCmdQSize = cfg->u32VCmdQSize;
    pGEShared->PhyVCmdQAddr = cfg->PhyVCmdQAddr;
    pGEShared->bIsHK = cfg->bIsHK;
    pGEShared->bIsCompt = cfg->bIsCompt;

    pGECtxLocal->halLocalCtx.bIsComp = pGECtxLocal->bIsComp;

    pGECtxLocal->u32GEClientId = ++pGEShared->u32GEClientAllocator;
    if (0 == pGECtxLocal->u32GEClientId)
    {
        pGECtxLocal->u32GEClientId = pGEShared->u32GEClientAllocator = 1;
    }

    pGECtxLocal->ctxHeader.u32GE_DRV_Version = 1;
    pGECtxLocal->ctxHeader.bGEMode4MultiProcessAccess = FALSE;
    pGECtxLocal->ctxHeader.s32CurrentProcess = 0;
    pGECtxLocal->ctxHeader.s32CurrentThread = 0;

    pGECtxLocal->pSharedCtx->halSharedCtx.bGE_DirectToReg = TRUE;

    *ppGECtx = (GE_Context *)pGECtxLocal;

    if (!OSAL_GE_GetMapBase(&regaddr, &u32regsize))
    {
        return E_GE_FAIL;
    }
    GE_Set_IOMap_Base(&pGECtxLocal->halLocalCtx, regaddr);

    if (!OSAL_GE_GetMapBase2(&regaddr, &u32regsize))
    {
        return E_GE_FAIL;
    }
    GE_Set_IOMap_Base2(&pGECtxLocal->halLocalCtx, regaddr);

    pGECtxLocal->s32GE_Recursive_Lock_Cnt = 0;
    pGECtxLocal->s32GELock = -1;

    DrvGeOsCreateMutex(&_gstDrvGeMutex);
    pGECtxLocal->s32GEMutex = _gstDrvGeMutex.s32Id;
    if (pGECtxLocal->s32GEMutex < 0)
    {
        GE_D_DBUG("%s Fail\n", __FUNCTION__);
        return E_GE_FAIL;
    }

    GE_Get_Resource(*ppGECtx, TRUE);

    (*ppGECtx)->pBufInfo.srcfmt = E_GE_FMT_ARGB1555;
    (*ppGECtx)->pBufInfo.dstfmt = E_GE_FMT_ARGB1555;
    GE_Init(&pGECtxLocal->halLocalCtx, cfg);

    GE_InitCtxHalPalette(&pGECtxLocal->halLocalCtx);

    GE_SetActiveCtrlMiu1(&pGECtxLocal->halLocalCtx);

    MDrv_GE_SetVCmd_W_Thread(*ppGECtx, 0x4);
    MDrv_GE_SetVCmd_R_Thread(*ppGECtx, 0x4);

    pGECtxLocal->pSharedCtx->bNotFirstInit = TRUE;

    GE_Free_Resource(*ppGECtx, TRUE);

    return E_GE_OK;
}

GE_Result MDrv_GE_GetConfig(GE_Config *cfg)
{
    GE_CTX_SHARED *pGEShared = &g_drvGECtxShared;

    if (pGEShared->bInit == FALSE)
    {
        return E_GE_FAIL;
    }
    cfg->u32VCmdQSize = pGEShared->u32VCmdQSize;
    cfg->PhyVCmdQAddr = pGEShared->PhyVCmdQAddr;
    cfg->bIsHK = pGEShared->bIsHK;
    cfg->bIsCompt = pGEShared->bIsCompt;

    return E_GE_OK;
}

GE_Result MDrv_GE_Chip_Proprity_Init(GE_Context *pGECtx, GE_CHIP_PROPERTY **ppGeChipPro)
{
    GE_CTX_LOCAL *pGECtxLocal;

    if (pGECtx == NULL)
    {
        GE_D_DBUG("\n%s, %d, 1st param. can't be null pointer\n", __FUNCTION__, 4005);
        return E_GE_FAIL;
    }

    pGECtxLocal = (GE_CTX_LOCAL *)pGECtx;

    GE_Chip_Proprity_Init(&pGECtxLocal->halLocalCtx);
    *ppGeChipPro = pGECtxLocal->halLocalCtx.pGeChipPro;

    return E_GE_OK;
}

GE_Result MDrv_GE_WriteProtect(GE_Context *pGECtx, MS_U8 miu, MS_PHY addr_low, MS_PHY addr_high, GE_WPType eWPType)
{
    GE_Result ret;
    GE_CTX_LOCAL *pGECtxLocal = (GE_CTX_LOCAL *)pGECtx;

    if ((addr_high & 0x07FFFFFF) < (addr_low & 0x07FFFFFF))
    {
        return E_GE_FAIL;
    }

    ret = GE_WriteProtect(&pGECtxLocal->halLocalCtx, miu, addr_low, addr_high, eWPType);

    return ret;
}

GE_Result MDrv_GE_PowerOff(GE_Context *pGECtx)
{
    GE_CTX_LOCAL *pGECtxLocal = (GE_CTX_LOCAL *)pGECtx;

    GE_WaitIdle(&pGECtxLocal->halLocalCtx);

    return E_GE_OK;
}

GE_Result MDrv_GE_GetFmtCaps(GE_Context *pGECtx, GE_BufFmt fmt, GE_BufType type, GE_FmtCaps *caps)
{
    GE_Result ret;
    GE_CTX_LOCAL *pGECtxLocal = (GE_CTX_LOCAL *)pGECtx;

    ret = GE_GetFmtCaps(&pGECtxLocal->halLocalCtx, fmt, type, caps);

    return ret;
}

GE_Result MDrv_GE_SetAlpha_ARGB1555(GE_Context *pGECtx, MS_U8 coef)
{
    MS_U16 u16tmp;
    GE_CTX_LOCAL *pGECtxLocal = (GE_CTX_LOCAL *)pGECtx;

    u16tmp = GE_ReadReg(&pGECtxLocal->halLocalCtx, REG_GE_BLEND);
    u16tmp &= 0x00FF;
    u16tmp |= (coef << 8);
    GE_WriteReg(&pGECtxLocal->halLocalCtx, REG_GE_BLEND, u16tmp);

    return E_GE_OK;
}

GE_Result MDrv_GE_GetAlpha_ARGB1555(GE_Context *pGECtx, MS_U8 *coef)
{
    MS_U16 u16tmp;
    GE_CTX_LOCAL *pGECtxLocal = (GE_CTX_LOCAL *)pGECtx;

    if (coef == NULL)
    {
        return E_GE_FAIL_PARAM;
    }

    u16tmp = GE_ReadReg(&pGECtxLocal->halLocalCtx, REG_GE_BLEND);
    *coef = (u16tmp >> 8);

    return E_GE_OK;
}

GE_Result MDrv_GE_SetAlphaThr_ARGB1555(GE_Context *pGECtx, MS_U8 coef)
{
    MS_U16 u16tmp;
    GE_CTX_LOCAL *pGECtxLocal = (GE_CTX_LOCAL *)pGECtx;

    u16tmp = GE_ReadReg(&pGECtxLocal->halLocalCtx, REG_GE_ALPHA);
    u16tmp &= 0xFF00;
    u16tmp |= coef;
    GE_WriteReg(&pGECtxLocal->halLocalCtx, REG_GE_ALPHA, u16tmp);

    return E_GE_OK;
}

GE_Result MDrv_GE_GetAlphaThr_ARGB1555(GE_Context *pGECtx, MS_U8 *coef)
{
    MS_U16 u16tmp;
    GE_CTX_LOCAL *pGECtxLocal = (GE_CTX_LOCAL *)pGECtx;

    if (coef == NULL)
    {
        return E_GE_FAIL_PARAM;
    }

    u16tmp = GE_ReadReg(&pGECtxLocal->halLocalCtx, REG_GE_ALPHA);
    *coef = (u16tmp & 0xFF);

    return E_GE_OK;
}

GE_Result MDrv_GE_SetTAGID(GE_Context *pGECtx, MS_U16 u16tag)
{
    GE_CTX_LOCAL *pGECtxLocal = (GE_CTX_LOCAL *)pGECtx;
    MS_U8 i;

    for (i = 0; i < 4; i++)
    {
        GE_WriteReg(&pGECtxLocal->halLocalCtx, REG_GE_TAG, u16tag);
    }

    return E_GE_OK;
}

GE_Result MDrv_GE_GetTAGID(GE_Context *pGECtx, MS_U16 *u16tag)
{
    GE_CTX_LOCAL *pGECtxLocal = (GE_CTX_LOCAL *)pGECtx;

    *u16tag = GE_ReadReg(&pGECtxLocal->halLocalCtx, REG_GE_TAG);

    return E_GE_OK;
}

GE_Result MDrv_GE_WaitTAGID(GE_Context *pGECtx, MS_U16 tagID)
{
    GE_CTX_LOCAL *pGECtxLocal = (GE_CTX_LOCAL *)pGECtx;

    GE_WaitTAGID(&pGECtxLocal->halLocalCtx, tagID);

    return E_GE_OK;
}

GE_Result MDrv_GE_GetNextTAGID(GE_Context *pGECtx, MS_BOOL bStepTagBefore, MS_U16 *u16NextTagID)
{
    GE_CTX_LOCAL *pGECtxLocal = (GE_CTX_LOCAL *)pGECtx;

    *u16NextTagID = GE_GetNextTAGID(&pGECtxLocal->halLocalCtx, bStepTagBefore);

    return E_GE_OK;
}

GE_Result MDrv_GE_SetNextTAGID(GE_Context *pGECtx, MS_U16 *tagID)
{
    GE_CTX_LOCAL *pGECtxLocal = (GE_CTX_LOCAL *)pGECtx;
    MS_U8 i;

    *tagID = GE_GetNextTAGID(&pGECtxLocal->halLocalCtx, TRUE);

    for (i = 0; i < 4; i++)
    {
        GE_WriteReg(&pGECtxLocal->halLocalCtx, REG_GE_TAG, *tagID);
    }

    return E_GE_OK;
}

GE_Result MDrv_GE_SetDbgLevel(GE_Context *pGECtx, MS_U32 level)
{
    return E_GE_OK;
}

GE_Result MDrv_GE_GetInfo(GE_Context *pGECtx, GE_DbgInfo *dbg)
{
    GE_CTX_LOCAL *pGECtxLocal = (GE_CTX_LOCAL *)pGECtx;
    MS_U32 i;

    for (i = 0; i < 0x80; i++)
    {
        if (GE_Map_Share_Reg(&pGECtxLocal->halLocalCtx, i) == TRUE)
        {
            dbg->gedump[i] = pGECtxLocal->halLocalCtx.pHALShared->u16ShareRegImage[i];
        }
        else
        {
            dbg->gedump[i] = pGECtxLocal->halLocalCtx.u16RegGETable[i];
        }
    }

    dbg->semstaus = 0;

    return E_GE_OK;
}

GE_Result MDrv_GE_GetStatus(GE_Context *pGECtx, MS_BOOL *bstatus)
{
    *bstatus = TRUE;

    return E_GE_OK;
}

GE_Result MDrv_GE_EnableVCmdQueue(GE_Context *pGECtx, MS_U16 blEnable)
{
    MS_U16 u16tmp;
    GE_CTX_LOCAL *pGECtxLocal = (GE_CTX_LOCAL *)pGECtx;

    GE_WaitIdle(&pGECtxLocal->halLocalCtx);

    u16tmp = GE_ReadReg(&pGECtxLocal->halLocalCtx, REG_GE_CFG);

    if (blEnable)
    {
        u16tmp |= GE_CFG_VCMDQ;
    }
    else
    {
        u16tmp &= ~GE_CFG_VCMDQ;
    }
    GE_WriteReg(&pGECtxLocal->halLocalCtx, REG_GE_CFG, u16tmp);

    return E_GE_OK;
}

GE_Result MDrv_GE_SetVCmdBuffer(GE_Context *pGECtx, MS_PHY PhyAddr, GE_VcmqBufSize enBufSize)
{
    GE_Result ret;
    GE_CTX_LOCAL *pGECtxLocal = (GE_CTX_LOCAL *)pGECtx;

    GE_WaitIdle(&pGECtxLocal->halLocalCtx);

    ret = GE_SetVCmdBuffer(&pGECtxLocal->halLocalCtx, PhyAddr, enBufSize);

    return ret;
}

GE_Result MDrv_GE_SetVCmd_W_Thread(GE_Context *pGECtx, MS_U8 u8W_Threshold)
{
    MS_U16 u16tmp;
    GE_CTX_LOCAL *pGECtxLocal = (GE_CTX_LOCAL *)pGECtx;

    GE_WaitIdle(&pGECtxLocal->halLocalCtx);

    u16tmp = GE_ReadReg(&pGECtxLocal->halLocalCtx, REG_GE_TH);

    u16tmp &= ~0x00F0;
    u16tmp |= (u8W_Threshold << 4);

    GE_WriteReg(&pGECtxLocal->halLocalCtx, REG_GE_TH, u16tmp);

    return E_GE_OK;
}

GE_Result MDrv_GE_SetVCmd_R_Thread(GE_Context *pGECtx, MS_U8 u8R_Threshold)
{
    MS_U16 u16tmp;
    GE_CTX_LOCAL *pGECtxLocal = (GE_CTX_LOCAL *)pGECtx;

    GE_WaitIdle(&pGECtxLocal->halLocalCtx);

    u16tmp = GE_ReadReg(&pGECtxLocal->halLocalCtx, REG_GE_TH);

    u16tmp &= ~0x0F00;
    u16tmp |= (u8R_Threshold << 8);

    GE_WriteReg(&pGECtxLocal->halLocalCtx, REG_GE_TH, u16tmp);

    return E_GE_OK;
}

GE_Result MDrv_GE_GetLibVer(GE_Context *pGECtx, const MSIF_Version **ppVersion)
{
    if (!ppVersion)
    {
        return E_GE_FAIL;
    }

    *ppVersion = &_drv_ge_version;

    return E_GE_OK;
}

GE_Result MDrv_GE_SetStrBltSckType(GE_Context *pGECtx, GE_StretchCKType TYPE, MS_U32 *CLR)
{
    MS_U16 u16tmp;
    GE_CTX_LOCAL *pGECtxLocal = (GE_CTX_LOCAL *)pGECtx;

    GE_WaitIdle(&pGECtxLocal->halLocalCtx);

    u16tmp = GE_ReadReg(&pGECtxLocal->halLocalCtx, REG_GE_ROT_MODE);

    u16tmp &= ~(0x00C0);

    switch (TYPE)
    {
        case E_GE_DONOTHING:
            break;

        case E_GE_NEAREST:
            u16tmp |= 0x0040;
            break;

        case E_GE_REPLACE_KEY_2_CUS:
            u16tmp |= 0x0080;
            break;

        default:
            GE_D_DBUG("[%s] ERROR Stretch Type\n", __FUNCTION__);
            break;
    }

    GE_WriteReg(&pGECtxLocal->halLocalCtx, REG_GE_STBB_CK_L, (*CLR) & 0xFFFF);
    GE_WriteReg(&pGECtxLocal->halLocalCtx, REG_GE_STBB_CK_H, (*CLR) >> 16);
    GE_WriteReg(&pGECtxLocal->halLocalCtx, REG_GE_ROT_MODE, u16tmp);

    return E_GE_OK;
}

GE_Result MDrv_GE_Get_GetHK(GE_Context *pGECtx, MS_BOOL *bIsHK)
{
    GE_CTX_LOCAL *pGECtxLocal = (GE_CTX_LOCAL *)pGECtx;

    *bIsHK = (pGECtxLocal->u32GESEMID == 2);

    return E_GE_OK;
}

GE_Result MDrv_GE_Set_SetHK(GE_Context *pGECtx, MS_BOOL bIsHK)
{
    GE_CTX_LOCAL *pGECtxLocal = (GE_CTX_LOCAL *)pGECtx;

    if (bIsHK)
    {
        pGECtxLocal->u32GESEMID = 2;
    }
    else
    {
        pGECtxLocal->u32GESEMID = 3;
    }

    return E_GE_OK;
}

GE_Result MDrv_GE_DrawOval(GE_Context *pGECtx, GE_OVAL_FILL_INFO *pOval)
{
    GE_CTX_LOCAL *pGECtxLocal = (GE_CTX_LOCAL *)pGECtx;
    MS_S32 x, y, c_x, c_y;
    MS_S32 Xchange, Ychange;
    MS_S32 EllipseError;
    MS_S32 TwoASquare, TwoBSquare;
    MS_S32 StoppingX, StoppingY;
    MS_U32 Xradius, Yradius;
    MS_U16 u16Color0, u16Color1;
    MS_BOOL bDstXInv = FALSE;

    GE_Restore_PaletteContext(pGECtxLocal);

    Xradius = (pOval->dstBlock.width >> 1) - pOval->u32LineWidth;
    Yradius = (pOval->dstBlock.height >> 1) - pOval->u32LineWidth;

    c_x = pOval->dstBlock.x + (pOval->dstBlock.width >> 1);
    c_y = pOval->dstBlock.y + (pOval->dstBlock.height >> 1);

    TwoASquare = 2 * Xradius * Xradius;
    TwoBSquare = 2 * Yradius * Yradius;

    x = Xradius - 1;
    y = 0;
    Xchange = Yradius * Yradius * (1 - 2 * Xradius);
    Ychange = Xradius * Xradius;
    EllipseError = 0;
    StoppingX = TwoBSquare * Xradius;
    StoppingY = 0;

    GE_WriteReg(&pGECtxLocal->halLocalCtx, REG_GE_LINE_STYLE, 0x013F);
    GE_WriteReg(&pGECtxLocal->halLocalCtx, REG_GE_LINE_STYLE, 0x003F);

    GE_WriteReg(&pGECtxLocal->halLocalCtx, REG_GE_LINE_DELTA, 0);

    u16Color0 = (pOval->color.g << 8) + pOval->color.b;
    u16Color1 = (pOval->color.a << 8) + pOval->color.r;

    GE_WriteReg(&pGECtxLocal->halLocalCtx, REG_GE_PRIM_C_L, u16Color0);
    GE_WriteReg(&pGECtxLocal->halLocalCtx, REG_GE_PRIM_C_H, u16Color1);

    while (StoppingX > StoppingY)
    {
        GE_WriteReg(&pGECtxLocal->halLocalCtx, REG_GE_PRIM_V0_X, c_x - x);
        GE_WriteReg(&pGECtxLocal->halLocalCtx, REG_GE_PRIM_V1_X, c_x + x);
        GE_WriteReg(&pGECtxLocal->halLocalCtx, REG_GE_PRIM_V0_Y, c_y + y);
        GE_WriteReg(&pGECtxLocal->halLocalCtx, REG_GE_PRIM_V1_Y, c_y + 1 + y);
        GE_WriteReg(&pGECtxLocal->halLocalCtx, REG_GE_LINE_LENGTH, 2 * x + 1);
        HAL_GE_AdjustDstWin(&pGECtxLocal->halLocalCtx, bDstXInv);
        GE_WriteReg(&pGECtxLocal->halLocalCtx, REG_GE_CMD, GE_PRIM_LINE);

        GE_WriteReg(&pGECtxLocal->halLocalCtx, REG_GE_PRIM_V0_Y, c_y - y);
        GE_WriteReg(&pGECtxLocal->halLocalCtx, REG_GE_PRIM_V1_Y, c_y + 1 - y);
        HAL_GE_AdjustDstWin(&pGECtxLocal->halLocalCtx, bDstXInv);
        GE_WriteReg(&pGECtxLocal->halLocalCtx, REG_GE_CMD, GE_PRIM_LINE);

        y++;
        StoppingY += TwoASquare;
        EllipseError += Ychange;
        Ychange += TwoASquare;
        if ((2 * EllipseError + Xchange) > 0)
        {
            x--;
            StoppingX -= TwoBSquare;
            EllipseError += Xchange;
            Xchange += TwoBSquare;
        }
    }

    x = 0;
    y = Yradius - 1;
    Xchange = Yradius * Yradius;
    Ychange = Xradius * Xradius * (1 - 2 * Yradius);
    EllipseError = 0;
    StoppingX = 0;
    StoppingY = TwoASquare * Yradius;

    while (StoppingX < StoppingY)
    {
        GE_WriteReg(&pGECtxLocal->halLocalCtx, REG_GE_PRIM_V0_X, c_x - x);
        GE_WriteReg(&pGECtxLocal->halLocalCtx, REG_GE_PRIM_V1_X, c_x + x);
        GE_WriteReg(&pGECtxLocal->halLocalCtx, REG_GE_PRIM_V0_Y, c_y + y);
        GE_WriteReg(&pGECtxLocal->halLocalCtx, REG_GE_PRIM_V1_Y, c_y + y + 1);
        GE_WriteReg(&pGECtxLocal->halLocalCtx, REG_GE_LINE_LENGTH, 2 * x + 1);
        HAL_GE_AdjustDstWin(&pGECtxLocal->halLocalCtx, bDstXInv);
        GE_WriteReg(&pGECtxLocal->halLocalCtx, REG_GE_CMD, GE_PRIM_LINE);

        GE_WriteReg(&pGECtxLocal->halLocalCtx, REG_GE_PRIM_V0_Y, c_y - y);
        GE_WriteReg(&pGECtxLocal->halLocalCtx, REG_GE_PRIM_V1_Y, c_y - y + 1);
        HAL_GE_AdjustDstWin(&pGECtxLocal->halLocalCtx, bDstXInv);
        GE_WriteReg(&pGECtxLocal->halLocalCtx, REG_GE_CMD, GE_PRIM_LINE);

        x++;
        StoppingX += TwoBSquare;
        EllipseError += Xchange;
        Xchange += TwoBSquare;
        if ((2 * EllipseError + Ychange) > 0)
        {
            y--;
            StoppingY -= TwoASquare;
            EllipseError += Ychange;
            Ychange += TwoASquare;
        }
    }

    return E_GE_OK;
}

MS_U32 MDrv_GESTR_WaitIdle(void)
{
    return 0;
}

MS_U32 MDrv_GESTR_SetPalette(MS_U32 *GEPalette)
{
    return 0;
}

GE_Result MDrv_GE_SetPowerState(GE_Context *pGECtx, EN_POWER_MODE u16PowerState, void *pModule)
{
    GE_Config cfg;
    GE_CTX_LOCAL *pGECtxLocal = (GE_CTX_LOCAL *)pGECtx;
    MS_U16 i;

    memset(&cfg, 0, sizeof(GE_Config));

    switch (u16PowerState)
    {
        case E_POWER_SUSPEND:
            pGECtxLocal->u16RegCfg = GE_ReadReg(&pGECtxLocal->halLocalCtx, REG_GE_CFG);
            pGECtxLocal->PhyVcmdqAddr = GE_ReadReg(&pGECtxLocal->halLocalCtx, REG_GE_VCMDQ_BASE_L);
            pGECtxLocal->PhyVcmdqAddr |= (GE_ReadReg(&pGECtxLocal->halLocalCtx, REG_GE_VCMDQ_BASE_H) << 16);
            pGECtxLocal->u16VcmdqMiuMsb = GE_ReadReg(&pGECtxLocal->halLocalCtx, REG_GE_YUV_MODE);
            pGECtxLocal->u16VcmdqSize = GE_ReadReg(&pGECtxLocal->halLocalCtx, REG_GE_VCMDQ_SIZE);
            break;

        case E_POWER_RESUME:
            GE_WriteReg(&pGECtxLocal->halLocalCtx, REG_GE_CFG, pGECtxLocal->u16RegCfg);
            for (i = 0; i < 5; i++)
            {
                GE_WriteReg(&pGECtxLocal->halLocalCtx, REG_GE_VCMDQ_BASE_L, pGECtxLocal->PhyVcmdqAddr & 0xFFFF);
                GE_WriteReg(&pGECtxLocal->halLocalCtx, REG_GE_VCMDQ_BASE_H, (pGECtxLocal->PhyVcmdqAddr >> 16) & 0xFFFF);
            }
            GE_WriteReg(&pGECtxLocal->halLocalCtx, REG_GE_YUV_MODE, pGECtxLocal->u16VcmdqMiuMsb);
            GE_WriteReg(&pGECtxLocal->halLocalCtx, REG_GE_VCMDQ_SIZE, pGECtxLocal->u16VcmdqSize);

            GE_Init(&pGECtxLocal->halLocalCtx, &cfg);

            GE_InitCtxHalPalette(&pGECtxLocal->halLocalCtx);

            GE_SetActiveCtrlMiu1(&pGECtxLocal->halLocalCtx);
            break;

        default:
            break;
    }

    return E_GE_OK;
}

GE_Result MDrv_GE_STR_SetPowerState(EN_POWER_MODE u16PowerState, void *pModule)
{
    return E_GE_OK;
}

GE_Result MDrv_GE_SetClock(GE_Context *pGECtx, MS_BOOL bEnable)
{
    MS_U16 u16tmp;
    GE_CTX_LOCAL *pGECtxLocal = (GE_CTX_LOCAL *)pGECtx;

    GE_WaitIdle(&pGECtxLocal->halLocalCtx);

    if (bEnable)
    {
        GE_SetClock(&pGECtxLocal->halLocalCtx, TRUE);
        u16tmp = GE_ReadReg(&pGECtxLocal->halLocalCtx, REG_GE_EN);
        u16tmp |= GE_EN_GE;
        GE_WriteReg(&pGECtxLocal->halLocalCtx, REG_GE_EN, u16tmp);
    }
    else
    {
        u16tmp = GE_ReadReg(&pGECtxLocal->halLocalCtx, REG_GE_EN);
        u16tmp &= ~GE_EN_GE;
        GE_WriteReg(&pGECtxLocal->halLocalCtx, REG_GE_EN, u16tmp);
        GE_SetClock(&pGECtxLocal->halLocalCtx, FALSE);
    }

    return E_GE_OK;
}

MS_BOOL _GE_TextOutPatch(GE_Context *pGECtx)
{
    return FALSE;
}

GE_Result MDrv_GE_SetTLBMode(GE_Context *pGECtx, GE_TLB_Mode tlb_type)
{
    GE_CTX_LOCAL *pGECtxLocal = (GE_CTX_LOCAL *)pGECtx;

    GE_SetTLBMode(&pGECtxLocal->halLocalCtx, tlb_type);

    return E_GE_OK;
}

GE_Result MDrv_GE_GetTLBSRCADDR(GE_Context *pGECtx, MS_PHY *addr)
{
    GE_CTX_LOCAL *pGECtxLocal = (GE_CTX_LOCAL *)pGECtx;

    GE_GetTLBSRCADDR(&pGECtxLocal->halLocalCtx, addr);

    return E_GE_OK;
}

GE_Result MDrv_GE_GetTLBDSTADDR(GE_Context *pGECtx, MS_PHY *addr)
{
    GE_CTX_LOCAL *pGECtxLocal = (GE_CTX_LOCAL *)pGECtx;

    GE_GetTLBDSTADDR(&pGECtxLocal->halLocalCtx, addr);

    return E_GE_OK;
}

GE_Result MDrv_GE_SetTLBSrcBaseAddr(GE_Context *pGECtx, MS_PHY phyaddr)
{
    GE_CTX_LOCAL *pGECtxLocal = (GE_CTX_LOCAL *)pGECtx;

    GE_SetTLBSrcBaseAddr(&pGECtxLocal->halLocalCtx, phyaddr);

    return E_GE_OK;
}

GE_Result MDrv_GE_SetTLBDstBaseAddr(GE_Context *pGECtx, MS_PHY phyaddr)
{
    GE_CTX_LOCAL *pGECtxLocal = (GE_CTX_LOCAL *)pGECtx;

    GE_SetTLBDstBaseAddr(&pGECtxLocal->halLocalCtx, phyaddr);

    return E_GE_OK;
}

GE_Result MDrv_GE_TLBFlushTable(GE_Context *pGECtx, MS_BOOL bEnable)
{
    GE_CTX_LOCAL *pGECtxLocal = (GE_CTX_LOCAL *)pGECtx;

    GE_FlushTLBTable(&pGECtxLocal->halLocalCtx, bEnable);

    return E_GE_OK;
}

GE_Result MDrv_GE_SetTLBTag(GE_Context *pGECtx, MS_U16 tag)
{
    GE_CTX_LOCAL *pGECtxLocal = (GE_CTX_LOCAL *)pGECtx;

    GE_SetTLBTag(&pGECtxLocal->halLocalCtx, tag);

    return E_GE_OK;
}

GE_Result MDrv_GE_StopTLBFlush(GE_Context *pGECtx)
{
    GE_CTX_LOCAL *pGECtxLocal = (GE_CTX_LOCAL *)pGECtx;

    GE_StopFlushTLB(&pGECtxLocal->halLocalCtx);

    return E_GE_OK;
}

GE_Result MDrv_GE_SetBurstMiuLen(GE_Context *pGECtx, MS_BOOL bEnable, MS_U32 u32BurstLen)
{
    GE_CTX_LOCAL *pGECtxLocal = (GE_CTX_LOCAL *)pGECtx;

    HAL_GE_SetBurstMiuLen(&pGECtxLocal->halLocalCtx, bEnable, u32BurstLen);

    return E_GE_OK;
}

GE_Result MDrv_GE_RestoreRegInfo(GE_Context *pGECtx, GE_RESTORE_REG_ACTION eRESTORE_ACTION, MS_U16 *value)
{
    GE_CTX_LOCAL *pGECtxLocal = (GE_CTX_LOCAL *)pGECtx;

    switch (eRESTORE_ACTION)
    {
        case E_GE_SAVE_REG_GE_EN:
            *value = GE_ReadReg(&pGECtxLocal->halLocalCtx, REG_GE_EN);
            break;

        case E_GE_RESTORE_REG_GE_EN:
            GE_WriteReg(&pGECtxLocal->halLocalCtx, REG_GE_EN, *value);
            break;

        case E_GE_DISABLE_REG_EN:
            GE_WriteReg(&pGECtxLocal->halLocalCtx, REG_GE_EN, (*value) & ~(GE_EN_DITHER | GE_EN_BLEND | GE_EN_ASCK | GE_EN_ADCK | GE_EN_SCK | GE_EN_DCK | GE_EN_DFB_BLD));
            break;

        default:
            break;
    }

    return E_GE_OK;
}

GE_Result MDrv_GE_EnableInterrupt(GE_Context *pGECtx)
{
    GE_CTX_LOCAL *pGECtxLocal = (GE_CTX_LOCAL *)pGECtx;

    GE_Enable_INT(&pGECtxLocal->halLocalCtx);

    return E_GE_OK;
}

GE_Result MDrv_GE_DisableInterrupt(GE_Context *pGECtx)
{
    GE_CTX_LOCAL *pGECtxLocal = (GE_CTX_LOCAL *)pGECtx;

    GE_Disable_INT(&pGECtxLocal->halLocalCtx);

    return E_GE_OK;
}

GE_Result MDrv_GE_ClearInterrupt(GE_Context *pGECtx)
{
    GE_CTX_LOCAL *pGECtxLocal = (GE_CTX_LOCAL *)pGECtx;

    GE_Clear_INT(&pGECtxLocal->halLocalCtx);

    return E_GE_OK;
}

MS_BOOL MDrv_GE_TagFinish(GE_Context *pGECtx, MS_U16 tagId)
{
    GE_CTX_LOCAL *pGECtxLocal = (GE_CTX_LOCAL *)pGECtx;
    MS_BOOL ret;

    ret = GE_Tag_Finish(&pGECtxLocal->halLocalCtx, tagId);

    return ret;
}

MS_BOOL MDrv_GE_SupportInterrupt(GE_Context *pGECtx)
{
    return TRUE;
}

void MDrv_GE_GetIsrNum(u32 *u32IsrNum)
{
    GE_GetIsrNum(u32IsrNum);
}
