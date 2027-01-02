#include "mhal_common.h"
#include "MsDevice.h"
#include "apiGFX.h"
#include "apiGFX_v2.h"
#include "apiGFX_private.h"
#include "cam_os_wrapper.h"
#include "drv_ge_os.h"

#undef inline
#define inline inline __attribute__((unused)) notrace

#define UTOPIA_STATUS_SUCCESS   0x00000000
#define UTOPIA_STATUS_FAIL      0x00000001

#define MODULE_GFX              0

#ifndef TRUE
#define TRUE                    1
#endif
#ifndef FALSE
#define FALSE                   0
#endif

#define GFXFONT_FLAG_SCALE      0x02
#define GFXFONT_FLAG_COMPACT    0x04
#define GFXFONT_FLAG_VARWIDTH   0x20
#define GFXFONT_FLAG_GAP        0x40

#define GFX_ERR(fmt, args...)   CamOsPrintf("[Utopia][GE API]: " fmt, ##args)
#define GFX_DBUG(fmt, args...)  CamOsPrintf(fmt, ##args)

#define APIGFX_CHECK_NULL(pParameter)                                               \
    if (pParameter == NULL)                                                         \
    {                                                                               \
        GFX_ERR("\n Input Parameter is NULL, please to check! \n");                 \
        return GFX_INIT_FAIL;                                                       \
    }

#define APIGFX_CHECK_INIT()                                                         \
    if (pGEInstance == NULL)                                                        \
    {                                                                               \
        GFX_ERR("\nshould call MApi_GFX_Init first\n");                             \
        return GFX_INIT_FAIL;                                                       \
    }

static inline void GFX_FireInfoLock(void);
static inline void GFX_FireInfoUnLock(void);
static inline GFX_Result _GFX_RegisterAllCBFunc(void);
GFX_Result MApi_GFX_RegisterGetFontCB(MS_PHY (*fpGFX_CB)(MS_S8, GFX_FontInfo *));
GFX_Result MApi_GFX_RegisterGetBMPCB(MS_PHY (*fpGFX_CB)(MS_S16, GFX_BitmapInfo *));
inline GFX_Result MApi_GFX_ClearFrameBufferByWord(MS_PHY StrAddr, MS_U32 length, MS_U32 ClearValue);
inline GFX_Result MApi_GFX_ClearFrameBuffer(MS_PHY StrAddr, MS_U32 length, MS_U8 ClearValue);
void MApi_GFX_RectFrame(GFX_RectFillInfo *pblock, GFX_DrawLineInfo *plinefmt);
GFX_Result MApi_GFX_TextOut(MS_S32 fhandle, MS_U8 *pindex, MS_U32 strwidth, GFX_TextOutInfo *pfmt);
GFX_Result MApi_GFX_QueryTextDispLength(MS_S32 fhandle, MS_U8 *pu8index, MS_U32 u32strwidth, GFX_TextOutInfo *pfmt, MS_U32 *pu32DispLength);
GFX_Result MApi_GFX_CharacterOut(GFX_CharInfo *pChar, GFX_TextOutInfo *pfmt);
GFX_Result MApi_GFX_DrawBitmap(MS_S32 handle, GFX_DrawBmpInfo *pbmpfmt);
void MApi_GFX_Init(GFX_Config *geConfig);
GFX_Result MApi_GFX_SetDither(MS_BOOL enable);
inline GFX_Result MApi_GFX_SetOnePixelMode(MS_BOOL enable);
inline GFX_Result MApi_GFX_SetSrcColorKey(MS_BOOL enable, GFX_ColorKeyMode opMode, GFX_Buffer_Format fmt, void *ps_color, void *pe_color);
inline GFX_Result MApi_GFX_SetDstColorKey(MS_BOOL enable, GFX_ColorKeyMode opMode, GFX_Buffer_Format fmt, void *ps_color, void *pe_color);
inline GFX_Result MApi_GFX_SetIntensity(MS_U32 id, GFX_Buffer_Format fmt, MS_U32 *pColor);
inline GFX_Result MApi_GFX_GetIntensity(MS_U32 idx, MS_U32 *color);
inline GFX_Result MApi_GFX_SetROP2(MS_BOOL enable, GFX_ROP2_Op eRopMode);
GFX_Result MApi_GFX_DrawLine(GFX_DrawLineInfo *pline);
GFX_Result MApi_GFX_RectFill(GFX_RectFillInfo *pfillblock);
GFX_Result MApi_GFX_TriFill(GFX_TriFillInfo *ptriblock);
GFX_Result MApi_GFX_SpanFill(GFX_SpanFillInfo *pspanblock);
GFX_Result MApi_GFX_TrapezoidFill(GFX_RectFillInfo *pGfxFillInfo);
inline GFX_Result MApi_GFX_EnableTrapezoidAA(MS_BOOL bEnable);
GFX_Result MApi_GFX_EnableTrapSubPixCorr(MS_BOOL bEnable);
inline GFX_Result MApi_GFX_SetClip(GFX_Point *v0, GFX_Point *v1);
inline GFX_Result MApi_GFX_GetClip(GFX_Point *v0, GFX_Point *v1);
GFX_Result MApi_GFX_SetAlphaSrcFrom(GFX_AlphaSrcFrom eMode);
GFX_Result MApi_GFX_SetAlphaCmp(MS_BOOL enable, GFX_ACmpOp eMode);
inline GFX_Result MApi_GFX_BeginDraw(void);
inline GFX_Result MApi_GFX_EndDraw(void);
inline GFX_Result MApi_GFX_Line_Pattern_Reset(void);
inline GFX_Result MApi_GFX_Set_Line_Pattern(MS_BOOL enable, MS_U8 linePattern, MS_U8 repeatFactor);
inline GFX_Result MApi_GFX_SetItalic(MS_BOOL enable, MS_U8 ini_line, MS_U8 ini_dis, MS_U8 delta);
GFX_Result MApi_GFX_SetRotate(GFX_RotateAngle angle);
GFX_Result MApi_GFX_SetAlphaBlending(GFX_BlendCoef blendcoef, MS_U8 u8ConstantAlpha);
GFX_Result MApi_GFX_EnableAlphaBlending(MS_BOOL enable);
GFX_Result MApi_GFX_QueryDFBBldCaps(MS_U16 *pU16SupportedBldFlags);
GFX_Result MApi_GFX_EnableDFBBlending(MS_BOOL enable);
GFX_Result MApi_GFX_SetDFBBldFlags(MS_U16 u16DFBBldFlags);
GFX_Result MApi_GFX_SetDFBBldOP(GFX_DFBBldOP gfxSrcBldOP, GFX_DFBBldOP gfxDstBldOP);
GFX_Result MApi_GFX_SetDFBBldConstColor(GFX_RgbColor gfxRgbColor);
GFX_Result MApi_GFX_SetDFBBldSrcColorMask(GFX_RgbColor gfxRgbColor);
GFX_Result MApi_GFX_SetAlpha(MS_BOOL enable, GFX_BlendCoef coef, GFX_AlphaSrcFrom db_abl, MS_U8 abl_const);
GFX_Result MApi_GFX_SetMirror(MS_BOOL isMirrorX, MS_BOOL isMirrorY);
GFX_Result MApi_GFX_SetDstMirror(MS_BOOL isMirrorX, MS_BOOL isMirrorY);
GFX_Result MApi_GFX_SetNearestMode(MS_BOOL enable);
inline GFX_Result MApi_GFX_SetPatchMode(MS_BOOL enable);
inline GFX_Result MApi_GFX_SetTLBMode(EN_GFX_TLB_Mode TLBmode);
inline GFX_Result MApi_GFX_SetTLBBaseADDR(MS_PHY phyTLBSrcMiuAddr, MS_PHY phyTLBDstMiuAddr);
inline GFX_Result MApi_GFX_SetTLBFlushTable(MS_BOOL enable);
inline GFX_Result MApi_GFX_SetTLBTag(MS_U16 tag);
GFX_Result MApi_GFX_SetSrcBufferInfo(PGFX_BufferInfo bufInfo, MS_U32 offsetofByte);
GFX_Result MApi_GFX_SetDstBufferInfo(PGFX_BufferInfo bufInfo, MS_U32 offsetofByte);
GFX_Result MApi_GFX_GetBufferInfo(PGFX_BufferInfo srcbufInfo, PGFX_BufferInfo dstbufInfo);
GFX_Result MApi_GFX_BitBlt(GFX_DrawRect *drawbuf, MS_U32 drawflag);
GFX_Result MApi_GFX_BitBltEx(GFX_DrawRect *drawbuf, MS_U32 drawflag, GFX_ScaleInfo *ScaleInfo);
GFX_Result MApi_GFX_BitbltByTwoSourceBuffer(PGFX_BufferInfo dstbufInfo, GFX_DrawTwoSourceRect *pdrawbuf, MS_U32 drawflag);
inline GFX_Result MApi_GFX_SetPaletteOpt(GFX_PaletteEntry *pPalArray, MS_U16 u32PalStart, MS_U16 u32PalEnd);
GFX_Result MApi_GFX_SetDC_CSC_FMT(GFX_YUV_Rgb2Yuv mode, GFX_YUV_OutRange yuv_out_range, GFX_YUV_InRange uv_in_range, GFX_YUV_422 srcfmt, GFX_YUV_422 dstfmt);
inline GFX_Result MApi_GFX_SetAlpha_ARGB1555(MS_U8 coef);
inline GFX_Result MApi_GFX_SetAlphaThr_ARGB1555(MS_U8 coef);
inline GFX_Result MApi_GFX_SetScallingCoeff(MS_U16 coef);
inline GFX_Result MApi_GFX_GetAlpha_ARGB1555(MS_U8 *coef);
inline GFX_Result MApi_GFX_GetAlphaThr_ARGB1555(MS_U8 *coef);
inline GFX_Result MApi_GFX_GetScallingCoeff(MS_U16 *coef);
inline GFX_Result MApi_GFX_SetTAGID(MS_U16 tagID);
inline GFX_Result MApi_GFX_GetTAGID(MS_U16 *tagID);
inline GFX_Result MApi_GFX_WaitForTAGID(MS_U16 tagID);
MS_U16 MApi_GFX_GetNextTAGID(MS_BOOL bStepTagBefore);
MS_U16 MApi_GFX_SetNextTAGID(void);
inline GFX_Result MApi_GFX_EnableVCmdQueue(MS_U16 blEnable);
inline GFX_Result MApi_GFX_SetVCmdBuffer(MS_PHY PhyAddr, GFX_VcmqBufSize enBufSize);
inline GFX_Result MApi_GE_SetVCmd_W_Thread(MS_U8 u8W_Threshold);
inline GFX_Result MApi_GE_SetVCmd_R_Thread(MS_U8 u8R_Threshold);
inline void MApi_GFX_SetDbgLevel(MS_U32 level);
inline GFX_Result MApi_GFX_FlushQueue(void);
GFX_Result MApi_GFX_SetStrBltSckType(GFX_StretchCKType type, GFX_RgbColor *color);
GFX_Result MApi_GFX_GetHK(MS_BOOL *bIsHK);
inline GFX_Result MApi_GFX_SetHK(MS_BOOL bIsHK);
GFX_Result MApi_GFX_DrawOval(GFX_OvalFillInfo *pOval);
inline GFX_Result MApi_GFX_GetInfo(GFX_DbgInfo *dbg);
GFX_Result MApi_GFX_GetStatus(MS_BOOL *pStatus);
inline GFX_Result MApi_GFX_PowerOn(void);
inline GFX_Result MApi_GFX_PowerOff(void);
inline GFX_Result MApi_GFX_WriteProtect(MS_U8 miu, MS_PHY addr_low, MS_PHY addr_high, GFX_WPType eWPType);
GFX_Result MApi_GFX_GetAlignCaps(GFX_FmtAlignCapsInfo *pAlignCapsInfo);
inline GFX_Result MApi_GFX_SetConfig(EN_GFX_CONFIG_TYPE enType, void *plist, MS_U32 u32Len);
inline GFX_Result MApi_GFX_GetConfig(EN_GFX_CONFIG_INIT enType, void *plist, MS_U32 u32Len);
inline void MApi_GE_Exit(void);
inline GFX_Result MApi_GFX_GetGECaps(EN_GFX_CAPS eCapType, MS_U32 *pRet, MS_U32 ret_size);
void MDrv_GE_ClearFrameBuffer(MS_PHY StrAddr, MS_U32 length, MS_U8 ClearValue);
void MDrv_GE_SetPaletteOpt(GFX_PaletteEntry *pPalArray, MS_U16 u32PalStart, MS_U16 u32PalEnd);
void MDrv_GE_SetAlpha(MS_BOOL enable, MS_U8 coef, MS_U8 db_abl, MS_U8 abl_const);
void MDrv_GE_SetPatchMode(MS_BOOL repeat);
void MDrv_GE_SetNearestMode(MS_BOOL enable);
GFX_Result MDrv_GE_EnableAlphaBlending(MS_BOOL enable);
GFX_Result MDrv_GE_SetAlphaBlending(GFX_BlendCoef blendcoef, MS_U8 u8ConstantAlpha);
void msAPI_GE_ClearFrameBufferByWord(MS_PHY StrAddr, MS_U32 length, MS_U32 ClearValue);
void MDrv_GE_PE_SetIntensity(MS_U8 id, GFX_Buffer_Format fmt, MS_U32 *pcolor);
MS_U32 MApi_GFX_SetPowerState(EN_POWER_MODE u16PowerState);
inline GFX_Result MApi_GE_EnableInterrupt(void);
inline GFX_Result MApi_GE_DisableInterrupt(void);
inline GFX_Result MApi_GE_ClearInterrupt(void);
inline MS_BOOL MApi_GE_TagIsFinish(MS_U16 tagID);
inline MS_BOOL MApi_GE_SupportInterrupt(void);
GFX_Result MAPI_GE_GetIrqNum(MS_U32 *u32IrqId);

void *pGEInstance;

static void (*fpGFX_CBGetFont)(MS_S8, GFX_FontInfo *);

static void (*fpGFX_CBGetBMP)(MS_S16, GFX_BitmapInfo *);

GFX_FireInfo GFXFireInfo;

GFX_Set_VQ GFXSerVQ;

static inline void GFX_FireInfoLock(void)
{
}

static inline void GFX_FireInfoUnLock(void)
{
}

static inline GFX_Result _GFX_RegisterAllCBFunc(void)
{
    GFX_Result eRet = GFX_SUCCESS;

    return eRet;
}

GFX_Result MApi_GFX_RegisterGetFontCB(MS_PHY (*fpGFX_CB)(MS_S8, GFX_FontInfo *))
{
    GFX_Result eRet = GFX_SUCCESS;

    if (fpGFX_CB == NULL)
    {
        return GFX_INVALID_PARAMETERS;
    }

    fpGFX_CBGetFont = (void (*)(MS_S8, GFX_FontInfo *))fpGFX_CB;

    return eRet;
}

GFX_Result MApi_GFX_RegisterGetBMPCB(MS_PHY (*fpGFX_CB)(MS_S16, GFX_BitmapInfo *))
{
    GFX_Result eRet = GFX_SUCCESS;

    if (fpGFX_CB == NULL)
    {
        return GFX_INVALID_PARAMETERS;
    }

    fpGFX_CBGetBMP = (void (*)(MS_S16, GFX_BitmapInfo *))fpGFX_CB;

    return eRet;
}

inline GFX_Result MApi_GFX_ClearFrameBufferByWord(MS_PHY StrAddr, MS_U32 length, MS_U32 ClearValue)
{
    GFX_MISC_ARGS GFXInfo;
    GFX_ClearFrameBuffer Info;

    memset(&GFXInfo, 0, sizeof(GFX_MISC_ARGS));
    memset(&Info, 0, sizeof(GFX_ClearFrameBuffer));

    Info.StrAddr = StrAddr;
    Info.length = length;
    Info.ClearValue = ClearValue;

    GFXInfo.eGFX_MISCType = E_MISC_CLEAR_FRAME_BY_WORLD;
    GFXInfo.pGFX_Info = (void *)&Info;
    GFXInfo.u32Size = sizeof(GFX_ClearFrameBuffer);

    if (Ioctl_GFX_MISC(pGEInstance, (void *)&GFXInfo) != UTOPIA_STATUS_SUCCESS)
    {
        GFX_ERR("%s fail [LINE:%d]\n", __FUNCTION__, 401);
    }

    return GFX_SUCCESS;
}

inline GFX_Result MApi_GFX_ClearFrameBuffer(MS_PHY StrAddr, MS_U32 length, MS_U8 ClearValue)
{
    GFX_MISC_ARGS GFXInfo;
    GFX_ClearFrameBuffer Info;

    memset(&GFXInfo, 0, sizeof(GFX_MISC_ARGS));
    memset(&Info, 0, sizeof(GFX_ClearFrameBuffer));

    Info.StrAddr = StrAddr;
    Info.length = length;
    Info.ClearValue = ClearValue;

    GFXInfo.eGFX_MISCType = E_MISC_CLEAR_FRAME;
    GFXInfo.pGFX_Info = (void *)&Info;
    GFXInfo.u32Size = sizeof(GFX_ClearFrameBuffer);

    if (Ioctl_GFX_MISC(pGEInstance, (void *)&GFXInfo) != UTOPIA_STATUS_SUCCESS)
    {
        GFX_ERR("%s fail [LINE:%d]\n", __FUNCTION__, 437);
    }

    return GFX_SUCCESS;
}

void MApi_GFX_RectFrame(GFX_RectFillInfo *pblock, GFX_DrawLineInfo *plinefmt)
{
    GFX_DrawLineInfo pline;

    memset(&pline, 0, sizeof(GFX_DrawLineInfo));
    pline.colorRange.color_s = pblock->colorRange.color_s;
    pline.colorRange.color_e = pblock->colorRange.color_e;

    pline.x1 = pblock->dstBlock.x;
    pline.x2 = pblock->dstBlock.x + pblock->dstBlock.width;
    pline.y2 = pblock->dstBlock.y;
    pline.y1 = pblock->dstBlock.y;
    pline.flag = 0;

    MApi_GFX_DrawLine(&pline);

    pline.y1 = pblock->dstBlock.y + pblock->dstBlock.height - 1;
    pline.y2 = pblock->dstBlock.y + pblock->dstBlock.height - 1;
    MApi_GFX_DrawLine(&pline);

    pline.x2 = pblock->dstBlock.x;
    pline.y1 = pblock->dstBlock.y;
    pline.y2 = pblock->dstBlock.y + pblock->dstBlock.height;
    MApi_GFX_DrawLine(&pline);

    pline.x1 = pblock->dstBlock.x + pblock->dstBlock.width - 1;
    pline.x2 = pblock->dstBlock.x + pblock->dstBlock.width - 1;
    MApi_GFX_DrawLine(&pline);
}

GFX_Result MApi_GFX_TextOut(MS_S32 fhandle, MS_U8 *pindex, MS_U32 strwidth, GFX_TextOutInfo *pfmt)
{
    GFX_FontInfo tfontTable;
    GFX_Result eRet = GFX_SUCCESS;
    MS_U16 i;
    GFX_TEXTOUT_ARGS GFXTextArgs;
    GFX_TextOut_V2 GFXTextOut;

    if (fpGFX_CBGetFont == NULL)
    {
        return GFX_INVALID_FONT_HANDLE;
    }
    fpGFX_CBGetFont((MS_S8)fhandle, &tfontTable);

    if (tfontTable.inUsed == FALSE)
    {
        return GFX_INVALID_FONT_HANDLE;
    }

    if ((pindex == NULL) || (pfmt == NULL))
    {
        return GFX_FAIL;
    }

    APIGFX_CHECK_INIT();

    memset(&GFXTextArgs, 0, sizeof(GFX_TEXTOUT_ARGS));
    memset(&GFXTextOut, 0, sizeof(GFX_TextOut_V2));

    GFXTextOut.fHandle = fhandle;

    if (strwidth == 2)
    {
        MS_U16 *pCharAr = (MS_U16 *)GFXTextOut.charArray;
        MS_U16 *pUnicodeChar = (MS_U16 *)pindex;

        for (i = 0; i < (sizeof(GFXTextOut.charArray) / 2); i++)
        {
            pCharAr[i] = pUnicodeChar[i];
            if (pCharAr[i] == 0)
            {
                break;
            }
        }
    }
    else
    {
        for (i = 0; i < sizeof(GFXTextOut.charArray); i++)
        {
            GFXTextOut.charArray[i] = pindex[i];
            if (GFXTextOut.charArray[i] == 0)
            {
                break;
            }
        }
    }

    GFXTextOut.u32StrWidth = strwidth;
    GFXTextOut.pTextInfo = pfmt;
    GFXTextOut.pFonttable = &tfontTable;
    GFXTextArgs.eGFX_TextType = E_LOADTEXTOUT;
    GFXTextArgs.pGFX_TextOut = (void *)&GFXTextOut;
    GFXTextArgs.u32Size = sizeof(GFX_TextOut_V2);
    GFXTextOut.pFireInfo = &GFXFireInfo;

    if (Ioctl_GFX_Font(pGEInstance, (void *)&GFXTextArgs) != UTOPIA_STATUS_SUCCESS)
    {
        GFX_ERR("%s fail [LINE:%d]\n", __FUNCTION__, 595);
        eRet = GFX_FAIL;
    }

    GFXFireInfo.eFireInfo = 0;

    return eRet;
}

GFX_Result MApi_GFX_QueryTextDispLength(MS_S32 fhandle, MS_U8 *pu8index, MS_U32 u32strwidth, GFX_TextOutInfo *pfmt, MS_U32 *pu32DispLength)
{
    MS_U16 *pu16TmpIndex;
    MS_U8 *pu8TmpIndex;
    MS_U32 u32Length = 0;
    MS_S8 dis;
    GFX_FontInfo fonttable;
    GFX_FontInfo *pFont = &fonttable;
    MS_U32 ptr_addr;

    APIGFX_CHECK_INIT();

    if (fpGFX_CBGetFont == NULL)
    {
        return GFX_INVALID_FONT_HANDLE;
    }
    fpGFX_CBGetFont((MS_S8)fhandle, &fonttable);

    if (pFont->inUsed == FALSE)
    {
        return GFX_INVALID_FONT_HANDLE;
    }

    if (pu8index == NULL)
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

    if (u32strwidth == 0x1)
    {
        pu8TmpIndex = pu8index;
        while (*pu8TmpIndex != 0)
        {
            if (pfmt->flag & GFXFONT_FLAG_SCALE)
            {
                u32Length = u32Length + pfmt->dstblk.width - dis;
            }
            else
            {
                if ((pfmt->flag & GFXFONT_FLAG_VARWIDTH) && (pFont->pBBox != NULL))
                {
                    u32Length = u32Length + pFont->pBBox[*pu8TmpIndex].u8Width - dis;
                }
                else
                {
                    u32Length = u32Length + pFont->width - dis;
                }
            }
            pu8TmpIndex++;
        }
        *pu32DispLength = u32Length + dis;
    }
    else if (u32strwidth == 0x2)
    {
        ptr_addr = (MS_U32)pu8index;
        if (ptr_addr % 2 != 0)
        {
            GFX_ERR("%s: %d\n", __FUNCTION__, 705);
            return GFX_INVALID_PARAMETERS;
        }
        pu16TmpIndex = (MS_U16 *)pu8index;
        while (*pu16TmpIndex != 0)
        {
            if (pfmt->flag & GFXFONT_FLAG_SCALE)
            {
                u32Length = u32Length + pfmt->dstblk.width - dis;
            }
            else
            {
                if ((pfmt->flag & GFXFONT_FLAG_VARWIDTH) && (pFont->pBBox != NULL))
                {
                    u32Length = u32Length + pFont->pBBox[*pu16TmpIndex].u8Width - dis;
                }
                else
                {
                    u32Length = u32Length + pFont->width - dis;
                }
            }
            pu16TmpIndex++;
        }
        *pu32DispLength = u32Length + dis;
    }
    else
    {
        *pu32DispLength = 0;
        return GFX_INVALID_PARAMETERS;
    }

    return GFX_SUCCESS;
}

GFX_Result MApi_GFX_CharacterOut(GFX_CharInfo *pChar, GFX_TextOutInfo *pfmt)
{
    GFX_Result eRet = GFX_SUCCESS;
    GFX_TEXTOUT_ARGS GFXTextArgs;
    GFX_CharacterOut GFXCharacterout;

    if ((pChar == NULL) || (pfmt == NULL))
    {
        return GFX_FAIL;
    }

    APIGFX_CHECK_INIT();

    memset(&GFXTextArgs, 0, sizeof(GFX_TEXTOUT_ARGS));
    memset(&GFXCharacterout, 0, sizeof(GFX_CharacterOut));

    GFXCharacterout.pChar = pChar;
    GFXCharacterout.pTextInfo = pfmt;
    GFXTextArgs.eGFX_TextType = E_CHARACTEROUT;
    GFXTextArgs.pGFX_TextOut = (void *)&GFXCharacterout;
    GFXTextArgs.u32Size = sizeof(GFX_CharacterOut);
    GFXCharacterout.pFireInfo = &GFXFireInfo;

    if (Ioctl_GFX_Font(pGEInstance, (void *)&GFXTextArgs) != UTOPIA_STATUS_SUCCESS)
    {
        GFX_ERR("%s fail [LINE:%d]\n", __FUNCTION__, 776);
        eRet = GFX_FAIL;
    }

    GFXFireInfo.eFireInfo = 0;

    return eRet;
}

GFX_Result MApi_GFX_DrawBitmap(MS_S32 handle, GFX_DrawBmpInfo *pbmpfmt)
{
    GFX_Result eRet;
    GFX_BitmapInfo bmpinfo;
    GFX_BufferInfo srcinfo;
    GFX_BITMAP_ARGS pGFXBitmap;
    GFX_Bitmap pGFXBitmapInfo;

    if (pbmpfmt == NULL)
    {
        return GFX_FAIL;
    }

    APIGFX_CHECK_INIT();

    memset(&pGFXBitmap, 0, sizeof(GFX_BITMAP_ARGS));
    memset(&pGFXBitmapInfo, 0, sizeof(GFX_Bitmap));

    if (fpGFX_CBGetBMP == NULL)
    {
        return GFX_INVALID_BMP_HANDLE;
    }
    fpGFX_CBGetBMP((MS_S16)handle, &bmpinfo);

    if (bmpinfo.inUsed == FALSE)
    {
        return GFX_INVALID_BMP_HANDLE;
    }

    srcinfo.u32Addr = bmpinfo.addr;
    srcinfo.u32Width = bmpinfo.width;
    srcinfo.u32Height = bmpinfo.height;
    srcinfo.u32Pitch = bmpinfo.pitch;
    srcinfo.u32ColorFmt = bmpinfo.fmt;

    MApi_GFX_SetSrcBufferInfo(&srcinfo, 0);

    pGFXBitmapInfo.handle = handle;
    pGFXBitmapInfo.pBmpInfo = pbmpfmt;
    pGFXBitmap.pGFX_Bitmap = &pGFXBitmapInfo;
    pGFXBitmap.u32Size = sizeof(GFX_Bitmap);
    pGFXBitmapInfo.pFireInfo = &GFXFireInfo;
    GFXFireInfo.eFireInfo |= GFX_DST_INFO;

    if (Ioctl_GFX_Bitmap(pGEInstance, (void *)&pGFXBitmap) != UTOPIA_STATUS_SUCCESS)
    {
        GFX_ERR("%s fail [LINE:%d]\n", __FUNCTION__, 841);
        eRet = GFX_FAIL;
    }
    else
    {
        eRet = GFX_SUCCESS;
    }

    GFXFireInfo.eFireInfo = 0;

    return eRet;
}

void MApi_GFX_Init(GFX_Config *geConfig)
{
    GFX_INIT_ARGS GFXInit;
    GFX_Init_Config GFXInitInfo;

    memset(&GFXInit, 0, sizeof(GFX_INIT_ARGS));
    GFXInitInfo.u32VCmdQSize = geConfig->u32VCmdQSize;
    GFXInitInfo.u32VCmdQAddr = geConfig->u32VCmdQAddr;
    GFXInitInfo.bIsHK = geConfig->bIsHK;
    GFXInitInfo.bIsCompt = geConfig->bIsCompt;

    GFXInit.pGFX_Init = &GFXInitInfo;
    GFXInit.u32Size = sizeof(GFX_Init_Config);

    if ((pGEInstance == NULL) && (UtopiaOpen(MODULE_GFX, &pGEInstance, 0, NULL) != UTOPIA_STATUS_SUCCESS))
    {
        GFX_ERR("%s fail [LINE:%d]    GFXOpen Fail\n", __FUNCTION__, 874);
        return;
    }

    if (Ioctl_GFX_Init(pGEInstance, (void *)&GFXInit) != UTOPIA_STATUS_SUCCESS)
    {
        GFX_ERR("%s fail [LINE:%d]    GFXIoctl Fail\n", __FUNCTION__, 880);
    }
}
EXPORT_SYMBOL(MApi_GFX_Init);

GFX_Result MApi_GFX_SetDither(MS_BOOL enable)
{
    APIGFX_CHECK_INIT();

    GFXFireInfo.bDither = enable;
    GFXFireInfo.eFireInfo |= GFX_DITHER_INFO;

    return GFX_SUCCESS;
}
EXPORT_SYMBOL(MApi_GFX_SetDither);

inline GFX_Result MApi_GFX_SetOnePixelMode(MS_BOOL enable)
{
    GFX_Result eRet = GFX_SUCCESS;
    GFX_SETCONFIG_ARGS GFXSetConfig;

    APIGFX_CHECK_INIT();

    memset(&GFXSetConfig, 0, sizeof(GFX_SETCONFIG_ARGS));
    GFXSetConfig.eGFX_SetConfig = E_GFX_SET_ONEPIXELMODE;
    GFXSetConfig.pGFX_ConfigInfo = (void *)&enable;
    GFXSetConfig.u32Size = sizeof(MS_BOOL);

    if (Ioctl_GFX_SetConfig(pGEInstance, (void *)&GFXSetConfig) != UTOPIA_STATUS_SUCCESS)
    {
        GFX_ERR("%s fail [LINE:%d]\n", __FUNCTION__, 940);
        eRet = GFX_FAIL;
    }

    return eRet;
}
EXPORT_SYMBOL(MApi_GFX_SetOnePixelMode);

inline GFX_Result MApi_GFX_SetSrcColorKey(MS_BOOL enable, GFX_ColorKeyMode opMode, GFX_Buffer_Format fmt, void *ps_color, void *pe_color)
{
    GFX_Result eRet = GFX_SUCCESS;
    MS_U32 *pS_color = (MS_U32 *)ps_color;
    MS_U32 *pE_color = (MS_U32 *)pe_color;

    if ((ps_color == NULL) || (pe_color == NULL))
    {
        return GFX_FAIL;
    }

    APIGFX_CHECK_INIT();

    GFXFireInfo.GFXSetSrcColorKey.bEnable = enable;
    GFXFireInfo.GFXSetSrcColorKey.eOpMode = opMode;
    GFXFireInfo.GFXSetSrcColorKey.eFmt = fmt;
    GFXFireInfo.GFXSetSrcColorKey.S_color = *pS_color;
    GFXFireInfo.GFXSetSrcColorKey.E_color = *pE_color;
    GFXFireInfo.eFireInfo |= GFX_SRC_CLRKEY_INFO;

    return eRet;
}
EXPORT_SYMBOL(MApi_GFX_SetSrcColorKey);

inline GFX_Result MApi_GFX_SetDstColorKey(MS_BOOL enable, GFX_ColorKeyMode opMode, GFX_Buffer_Format fmt, void *ps_color, void *pe_color)
{
    GFX_Result eRet = GFX_SUCCESS;
    MS_U32 *pS_color = (MS_U32 *)ps_color;
    MS_U32 *pE_color = (MS_U32 *)pe_color;

    if ((ps_color == NULL) || (pe_color == NULL))
    {
        return GFX_FAIL;
    }

    APIGFX_CHECK_INIT();

    GFXFireInfo.GFXSetDstColorKey.bEnable = enable;
    GFXFireInfo.GFXSetDstColorKey.eOpMode = opMode;
    GFXFireInfo.GFXSetDstColorKey.eFmt = fmt;
    GFXFireInfo.GFXSetDstColorKey.S_color = *pS_color;
    GFXFireInfo.GFXSetDstColorKey.E_color = *pE_color;
    GFXFireInfo.eFireInfo |= GFX_DST_CLRKEY_INFO;

    return eRet;
}
EXPORT_SYMBOL(MApi_GFX_SetDstColorKey);

inline GFX_Result MApi_GFX_SetIntensity(MS_U32 id, GFX_Buffer_Format fmt, MS_U32 *pColor)
{
    GFX_Result eRet = GFX_SUCCESS;
    GFX_ABL_ARGS GFXSetABL_ARGS;
    GFX_Set_Intensity GFXSetIntensity;

    if (pColor == NULL)
    {
        return GFX_FAIL;
    }

    APIGFX_CHECK_INIT();

    memset(&GFXSetABL_ARGS, 0, sizeof(GFX_ABL_ARGS));
    memset(&GFXSetIntensity, 0, sizeof(GFX_Set_Intensity));

    GFXSetABL_ARGS.eGFX_SetABL = E_GFX_SET_INTENSITY;
    GFXSetABL_ARGS.pGFX_ABL = (void *)&GFXSetIntensity;
    GFXSetABL_ARGS.u32Size = sizeof(GFX_Set_Intensity);

    GFXSetIntensity.u32Id = id;
    GFXSetIntensity.eFmt = fmt;
    GFXSetIntensity.pColor = pColor;

    if (Ioctl_GFX_SetABL(pGEInstance, (void *)&GFXSetABL_ARGS) != UTOPIA_STATUS_SUCCESS)
    {
        GFX_ERR("%s fail [LINE:%d]\n", __FUNCTION__, 1085);
        eRet = GFX_FAIL;
    }

    return eRet;
}
EXPORT_SYMBOL(MApi_GFX_SetIntensity);

inline GFX_Result MApi_GFX_GetIntensity(MS_U32 idx, MS_U32 *color)
{
    GFX_Result eRet = GFX_SUCCESS;
    GFX_GETINFO_ARGS GFXGetInfo;
    GFX_Get_Intensity GFXGetIntensity;

    if (color == NULL)
    {
        return GFX_FAIL;
    }

    APIGFX_CHECK_INIT();

    memset(&GFXGetInfo, 0, sizeof(GFX_GETINFO_ARGS));
    memset(&GFXGetIntensity, 0, sizeof(GFX_Get_Intensity));
    GFXGetInfo.eGFX_GetConfig = E_GFX_GET_INTENSITY;
    GFXGetInfo.pGFX_GetInfo = (void *)&GFXGetIntensity;
    GFXGetInfo.u32Size = sizeof(GFX_Get_Intensity);

    GFXGetIntensity.u32Id = idx;
    GFXGetIntensity.pColor = color;

    if (Ioctl_GFX_GetInfo(pGEInstance, (void *)&GFXGetInfo) != UTOPIA_STATUS_SUCCESS)
    {
        GFX_ERR("%s fail [LINE:%d]\n", __FUNCTION__, 1128);
        eRet = GFX_FAIL;
    }

    return eRet;
}
EXPORT_SYMBOL(MApi_GFX_GetIntensity);

inline GFX_Result MApi_GFX_SetROP2(MS_BOOL enable, GFX_ROP2_Op eRopMode)
{
    GFX_Result eRet = GFX_SUCCESS;
    GFX_ABL_ARGS GFXSetABL_ARGS;
    GFX_Set_ROP GFXSetROP;

    APIGFX_CHECK_INIT();

    memset(&GFXSetABL_ARGS, 0, sizeof(GFX_ABL_ARGS));
    memset(&GFXSetROP, 0, sizeof(GFX_Set_ROP));
    GFXSetABL_ARGS.eGFX_SetABL = E_GFX_SET_ROP;
    GFXSetABL_ARGS.pGFX_ABL = (void *)&GFXSetROP;
    GFXSetABL_ARGS.u32Size = sizeof(GFX_Set_ROP);

    GFXSetROP.bEnable = enable;
    GFXSetROP.eRopMode = eRopMode;

    if (Ioctl_GFX_SetABL(pGEInstance, (void *)&GFXSetABL_ARGS) != UTOPIA_STATUS_SUCCESS)
    {
        GFX_ERR("%s fail [LINE:%d]\n", __FUNCTION__, 1166);
        eRet = GFX_FAIL;
    }

    return eRet;
}
EXPORT_SYMBOL(MApi_GFX_SetROP2);

GFX_Result MApi_GFX_DrawLine(GFX_DrawLineInfo *pline)
{
    GFX_Result eRet = GFX_SUCCESS;
    GFX_LINEDRAW_ARGS GFXDrawLine;
    GFX_Set_DrawLineInfo GFXDrawLineInfo;

    if (pline == NULL)
    {
        return GFX_FAIL;
    }

    APIGFX_CHECK_INIT();

    memset(&GFXDrawLine, 0, sizeof(GFX_LINEDRAW_ARGS));
    memset(&GFXDrawLineInfo, 0, sizeof(GFX_Set_DrawLineInfo));

    GFXDrawLineInfo.pFireInfo = &GFXFireInfo;
    GFXDrawLineInfo.pDrawLineInfo = pline;
    GFXDrawLine.pLineInfo = &GFXDrawLineInfo;
    GFXDrawLine.u32Size = sizeof(GFX_Set_DrawLineInfo);

    if (Ioctl_GFX_LineDraw(pGEInstance, (void *)&GFXDrawLine) != UTOPIA_STATUS_SUCCESS)
    {
        GFX_ERR("%s fail [LINE:%d]\n", __FUNCTION__, 1206);
        eRet = GFX_FAIL;
    }

    GFXFireInfo.eFireInfo = 0;

    return eRet;
}
EXPORT_SYMBOL(MApi_GFX_DrawLine);

GFX_Result MApi_GFX_RectFill(GFX_RectFillInfo *pfillblock)
{
    GFX_Result eRet = GFX_SUCCESS;
    GFX_RECTFILL_ARGS GFXRectFill;
    GFX_Set_RectFillInfo GFXRectFillInfo;

    APIGFX_CHECK_NULL(pfillblock);
    APIGFX_CHECK_INIT();

    memset(&GFXRectFill, 0, sizeof(GFX_RECTFILL_ARGS));
    memset(&GFXRectFillInfo, 0, sizeof(GFX_Set_RectFillInfo));

    GFXRectFillInfo.pFireInfo = &GFXFireInfo;
    GFXRectFillInfo.pRectFillInfo = pfillblock;
    GFXRectFill.pFillBlock = &GFXRectFillInfo;
    GFXRectFill.u32Size = sizeof(GFX_Set_RectFillInfo);

    if (Ioctl_GFX_RectFill(pGEInstance, (void *)&GFXRectFill) != UTOPIA_STATUS_SUCCESS)
    {
        GFX_ERR("%s fail [LINE:%d]\n", __FUNCTION__, 1244);
        eRet = GFX_FAIL;
    }

    GFXFireInfo.eFireInfo = 0;

    return eRet;
}
EXPORT_SYMBOL(MApi_GFX_RectFill);

GFX_Result MApi_GFX_TriFill(GFX_TriFillInfo *ptriblock)
{
    GFX_Result eRet = GFX_SUCCESS;
    GFX_TRIFILL_ARGS GFXTriFill;
    GFX_Set_TriFillInfo GFXTriFillInfo;

    APIGFX_CHECK_NULL(ptriblock);
    APIGFX_CHECK_INIT();

    memset(&GFXTriFill, 0, sizeof(GFX_TRIFILL_ARGS));
    memset(&GFXTriFillInfo, 0, sizeof(GFX_Set_TriFillInfo));

    GFXTriFillInfo.pFireInfo = &GFXFireInfo;
    GFXTriFillInfo.pTriFillInfo = ptriblock;
    GFXTriFill.pFillBlock = &GFXTriFillInfo;
    GFXTriFill.u32Size = sizeof(GFX_Set_TriFillInfo);

    if (Ioctl_GFX_TriFill(pGEInstance, (void *)&GFXTriFill) != UTOPIA_STATUS_SUCCESS)
    {
        GFX_ERR("%s fail [LINE:%d]\n", __FUNCTION__, 1283);
        eRet = GFX_FAIL;
    }

    GFXFireInfo.eFireInfo = 0;

    return eRet;
}

GFX_Result MApi_GFX_SpanFill(GFX_SpanFillInfo *pspanblock)
{
    GFX_Result eRet = GFX_SUCCESS;
    GFX_SPANFILL_ARGS GFXSpanFill;
    GFX_Set_SpanFillInfo GFXSpanFillInfo;

    APIGFX_CHECK_NULL(pspanblock);
    APIGFX_CHECK_INIT();

    memset(&GFXSpanFill, 0, sizeof(GFX_SPANFILL_ARGS));
    memset(&GFXSpanFillInfo, 0, sizeof(GFX_Set_SpanFillInfo));

    GFXSpanFillInfo.pFireInfo = &GFXFireInfo;
    GFXSpanFillInfo.pSpanFillInfo = pspanblock;
    GFXSpanFill.pFillBlock = &GFXSpanFillInfo;
    GFXSpanFill.u32Size = sizeof(GFX_Set_SpanFillInfo);

    if (Ioctl_GFX_SpanFill(pGEInstance, (void *)&GFXSpanFill) != UTOPIA_STATUS_SUCCESS)
    {
        GFX_ERR("%s fail [LINE:%d]\n", __FUNCTION__, 1322);
        eRet = GFX_FAIL;
    }

    GFXFireInfo.eFireInfo = 0;

    return eRet;
}

GFX_Result MApi_GFX_TrapezoidFill(GFX_RectFillInfo *pGfxFillInfo)
{
    return GFX_SUCCESS;
}

inline GFX_Result MApi_GFX_EnableTrapezoidAA(MS_BOOL bEnable)
{
    return GFX_SUCCESS;
}

GFX_Result MApi_GFX_EnableTrapSubPixCorr(MS_BOOL bEnable)
{
    return MApi_GFX_EnableTrapezoidAA(bEnable);
}

inline GFX_Result MApi_GFX_SetClip(GFX_Point *v0, GFX_Point *v1)
{
    GFX_Result eRet = GFX_SUCCESS;

    if ((v0 == NULL) || (v1 == NULL))
    {
        return GFX_FAIL;
    }

    APIGFX_CHECK_INIT();

    GFXFireInfo.GFXSetClip.V0.x = v0->x;
    GFXFireInfo.GFXSetClip.V0.y = v0->y;
    GFXFireInfo.GFXSetClip.V1.x = v1->x;
    GFXFireInfo.GFXSetClip.V1.y = v1->y;
    GFXFireInfo.eFireInfo |= GFX_CLIP_INFO;

    return eRet;
}
EXPORT_SYMBOL(MApi_GFX_SetClip);

inline GFX_Result MApi_GFX_GetClip(GFX_Point *v0, GFX_Point *v1)
{
    GFX_Result eRet = GFX_SUCCESS;

    if ((v0 == NULL) || (v1 == NULL))
    {
        return GFX_FAIL;
    }

    APIGFX_CHECK_INIT();

    v0->x = GFXFireInfo.GFXSetClip.V0.x;
    v0->y = GFXFireInfo.GFXSetClip.V0.y;
    v1->x = GFXFireInfo.GFXSetClip.V1.x;
    v1->y = GFXFireInfo.GFXSetClip.V1.y;

    return eRet;
}
EXPORT_SYMBOL(MApi_GFX_GetClip);

GFX_Result MApi_GFX_SetAlphaSrcFrom(GFX_AlphaSrcFrom eMode)
{
    GFX_Result eRet = GFX_SUCCESS;

    APIGFX_CHECK_INIT();

    GFXFireInfo.GFXSetABL.eDb_abl = eMode;
    GFXFireInfo.eFireInfo |= GFX_ABL_INFO;

    return eRet;
}
EXPORT_SYMBOL(MApi_GFX_SetAlphaSrcFrom);

GFX_Result MApi_GFX_SetAlphaCmp(MS_BOOL enable, GFX_ACmpOp eMode)
{
    GFX_Result eRet = GFX_SUCCESS;

    APIGFX_CHECK_INIT();

    GFXFireInfo.GFXSetAlphaCmp.enable = enable;
    GFXFireInfo.GFXSetAlphaCmp.eMode = eMode;
    GFXFireInfo.eFireInfo |= GFX_ALPHA_CMP_INFO;

    return eRet;
}
EXPORT_SYMBOL(MApi_GFX_SetAlphaCmp);

inline GFX_Result MApi_GFX_BeginDraw(void)
{
    GFX_MISC_ARGS GFXInfo;
    MS_U32 value = 0;

    memset(&GFXInfo, 0, sizeof(GFX_MISC_ARGS));

    GFXInfo.eGFX_MISCType = E_MISC_BEGINE_DRAW;
    GFXInfo.pGFX_Info = (void *)&value;
    GFXInfo.u32Size = sizeof(GFX_MISC_ARGS);

    if (Ioctl_GFX_MISC(pGEInstance, (void *)&GFXInfo) != UTOPIA_STATUS_SUCCESS)
    {
        GFX_ERR("%s fail [LINE:%d]\n", __FUNCTION__, 1552);
    }

    return GFX_SUCCESS;
}
EXPORT_SYMBOL(MApi_GFX_BeginDraw);

inline GFX_Result MApi_GFX_EndDraw(void)
{
    GFX_MISC_ARGS GFXInfo;
    MS_U32 value = 0;

    memset(&GFXInfo, 0, sizeof(GFX_MISC_ARGS));

    GFXInfo.eGFX_MISCType = E_MISC_END_DRAW;
    GFXInfo.pGFX_Info = (void *)&value;
    GFXInfo.u32Size = sizeof(GFX_MISC_ARGS);

    if (Ioctl_GFX_MISC(pGEInstance, (void *)&GFXInfo) != UTOPIA_STATUS_SUCCESS)
    {
        GFX_ERR("%s fail [LINE:%d]\n", __FUNCTION__, 1579);
    }

    return GFX_SUCCESS;
}
EXPORT_SYMBOL(MApi_GFX_EndDraw);

inline GFX_Result MApi_GFX_Line_Pattern_Reset(void)
{
    GFX_MISC_ARGS GFXInfo;
    MS_U32 value = 0;

    memset(&GFXInfo, 0, sizeof(GFX_MISC_ARGS));

    GFXInfo.eGFX_MISCType = E_MISC_LINE_PATTERN_RESET;
    GFXInfo.pGFX_Info = (void *)&value;
    GFXInfo.u32Size = sizeof(GFX_MISC_ARGS);

    if (Ioctl_GFX_MISC(pGEInstance, (void *)&GFXInfo) != UTOPIA_STATUS_SUCCESS)
    {
        GFX_ERR("%s fail [LINE:%d]\n", __FUNCTION__, 1606);
    }

    return GFX_SUCCESS;
}
EXPORT_SYMBOL(MApi_GFX_Line_Pattern_Reset);

inline GFX_Result MApi_GFX_Set_Line_Pattern(MS_BOOL enable, MS_U8 linePattern, MS_U8 repeatFactor)
{
    GFX_MISC_ARGS GFXInfo;
    GFX_SetLinePattern Info;

    memset(&GFXInfo, 0, sizeof(GFX_MISC_ARGS));
    memset(&Info, 0, sizeof(GFX_SetLinePattern));

    Info.enable = enable;
    Info.linePattern = linePattern;
    Info.repeatFactor = repeatFactor;

    GFXInfo.eGFX_MISCType = E_MISC_LINE_PATTERN;
    GFXInfo.pGFX_Info = (void *)&Info;
    GFXInfo.u32Size = sizeof(GFX_SetLinePattern);

    if (Ioctl_GFX_MISC(pGEInstance, (void *)&GFXInfo) != UTOPIA_STATUS_SUCCESS)
    {
        GFX_ERR("%s fail [LINE:%d]\n", __FUNCTION__, 1641);
    }

    return GFX_SUCCESS;
}
EXPORT_SYMBOL(MApi_GFX_Set_Line_Pattern);

inline GFX_Result MApi_GFX_SetItalic(MS_BOOL enable, MS_U8 ini_line, MS_U8 ini_dis, MS_U8 delta)
{
    GFX_Result eRet = GFX_SUCCESS;
    GFX_SETCONFIG_ARGS GFXSetConfig;
    GFX_Set_Italic GFXSetItalic;

    APIGFX_CHECK_INIT();

    memset(&GFXSetConfig, 0, sizeof(GFX_SETCONFIG_ARGS));
    memset(&GFXSetItalic, 0, sizeof(GFX_Set_Italic));
    GFXSetConfig.eGFX_SetConfig = E_GFX_SET_ITALIC;
    GFXSetConfig.pGFX_ConfigInfo = (void *)&GFXSetItalic;
    GFXSetConfig.u32Size = sizeof(GFX_Set_Italic);

    GFXSetItalic.bEnable = enable;
    GFXSetItalic.u8Ini_line = ini_line;
    GFXSetItalic.u8Ini_dis = ini_dis;
    GFXSetItalic.u8Delta = delta;

    if (Ioctl_GFX_SetConfig(pGEInstance, (void *)&GFXSetConfig) != UTOPIA_STATUS_SUCCESS)
    {
        GFX_ERR("%s fail [LINE:%d]\n", __FUNCTION__, 1685);
        eRet = GFX_FAIL;
    }

    return eRet;
}
EXPORT_SYMBOL(MApi_GFX_SetItalic);

GFX_Result MApi_GFX_SetRotate(GFX_RotateAngle angle)
{
    APIGFX_CHECK_INIT();

    GFXFireInfo.GFXSetAngle = angle;
    GFXFireInfo.eFireInfo |= GFX_ROTATE_INFO;

    return GFX_SUCCESS;
}
EXPORT_SYMBOL(MApi_GFX_SetRotate);

GFX_Result MApi_GFX_SetAlphaBlending(GFX_BlendCoef blendcoef, MS_U8 u8ConstantAlpha)
{
    GFX_Result eRet = GFX_SUCCESS;

    APIGFX_CHECK_INIT();

    GFXFireInfo.GFXSetABL.eABLCoef = blendcoef;
    GFXFireInfo.GFXSetABL.u8Alpha_Const = u8ConstantAlpha;

    GFXFireInfo.GFXSetDFB.sRGBColor.a = u8ConstantAlpha;
    GFXFireInfo.eFireInfo |= GFX_ABL_INFO;

    GFXFireInfo.eFireInfo |= GFX_DFB_INFO;

    return eRet;
}
EXPORT_SYMBOL(MApi_GFX_SetAlphaBlending);

GFX_Result MApi_GFX_EnableAlphaBlending(MS_BOOL enable)
{
    GFX_Result eRet = GFX_SUCCESS;

    APIGFX_CHECK_INIT();

    GFXFireInfo.GFXSetABL.bEnable = enable;
    GFXFireInfo.eFireInfo |= GFX_ABL_INFO;

    return eRet;
}
EXPORT_SYMBOL(MApi_GFX_EnableAlphaBlending);

GFX_Result MApi_GFX_QueryDFBBldCaps(MS_U16 *pU16SupportedBldFlags)
{
    GFX_Result gfxResult;

    gfxResult = MApi_GFX_GetGECaps(E_GFX_CAP_DFB_BLENDING, (MS_U32 *)(void *)pU16SupportedBldFlags, sizeof(MS_U16));

    return gfxResult;
}
EXPORT_SYMBOL(MApi_GFX_QueryDFBBldCaps);

GFX_Result MApi_GFX_EnableDFBBlending(MS_BOOL enable)
{
    GFX_Result eRet = GFX_SUCCESS;

    APIGFX_CHECK_INIT();

    GFXFireInfo.GFXSetDFB.bEnable = enable;
    GFXFireInfo.eFireInfo |= GFX_DFB_INFO;

    return eRet;
}
EXPORT_SYMBOL(MApi_GFX_EnableDFBBlending);

GFX_Result MApi_GFX_SetDFBBldFlags(MS_U16 u16DFBBldFlags)
{
    GFX_Result eRet = GFX_SUCCESS;

    APIGFX_CHECK_INIT();

    GFXFireInfo.GFXSetDFB.u16DFBBldFlags = u16DFBBldFlags;
    GFXFireInfo.eFireInfo |= GFX_DFB_INFO;

    return eRet;
}
EXPORT_SYMBOL(MApi_GFX_SetDFBBldFlags);

GFX_Result MApi_GFX_SetDFBBldOP(GFX_DFBBldOP gfxSrcBldOP, GFX_DFBBldOP gfxDstBldOP)
{
    GFX_Result eRet = GFX_SUCCESS;

    APIGFX_CHECK_INIT();

    GFXFireInfo.GFXSetDFB.eSrcBldOP = gfxSrcBldOP;
    GFXFireInfo.GFXSetDFB.eDstBldOP = gfxDstBldOP;
    GFXFireInfo.eFireInfo |= GFX_DFB_INFO;

    return eRet;
}
EXPORT_SYMBOL(MApi_GFX_SetDFBBldOP);

GFX_Result MApi_GFX_SetDFBBldConstColor(GFX_RgbColor gfxRgbColor)
{
    GFX_Result eRet = GFX_SUCCESS;

    APIGFX_CHECK_INIT();

    GFXFireInfo.GFXSetDFB.sRGBColor = gfxRgbColor;

    GFXFireInfo.GFXSetABL.u8Alpha_Const = gfxRgbColor.a;
    GFXFireInfo.eFireInfo |= GFX_DFB_INFO;

    GFXFireInfo.eFireInfo |= GFX_ABL_INFO;

    return eRet;
}
EXPORT_SYMBOL(MApi_GFX_SetDFBBldConstColor);

GFX_Result MApi_GFX_SetDFBBldSrcColorMask(GFX_RgbColor gfxRgbColor)
{
    return GFX_SUCCESS;
}

GFX_Result MApi_GFX_SetAlpha(MS_BOOL enable, GFX_BlendCoef coef, GFX_AlphaSrcFrom db_abl, MS_U8 abl_const)
{
    GFX_Result eRet = GFX_SUCCESS;

    APIGFX_CHECK_INIT();

    GFXFireInfo.GFXSetABL.bEnable = enable;
    GFXFireInfo.GFXSetABL.eABLCoef = coef;
    GFXFireInfo.GFXSetABL.eDb_abl = db_abl;
    GFXFireInfo.GFXSetABL.u8Alpha_Const = abl_const;

    GFXFireInfo.GFXSetDFB.sRGBColor.a = abl_const;
    GFXFireInfo.eFireInfo |= GFX_ABL_INFO;

    GFXFireInfo.eFireInfo |= GFX_DFB_INFO;

    return eRet;
}
EXPORT_SYMBOL(MApi_GFX_SetAlpha);

GFX_Result MApi_GFX_SetMirror(MS_BOOL isMirrorX, MS_BOOL isMirrorY)
{
    APIGFX_CHECK_INIT();

    GFXFireInfo.GFXSetMirror.bMirrorX = isMirrorX;
    GFXFireInfo.GFXSetMirror.bMirrorY = isMirrorY;
    GFXFireInfo.eFireInfo |= GFX_SRC_MIRROR_INFO;

    return GFX_SUCCESS;
}
EXPORT_SYMBOL(MApi_GFX_SetMirror);

GFX_Result MApi_GFX_SetDstMirror(MS_BOOL isMirrorX, MS_BOOL isMirrorY)
{
    APIGFX_CHECK_INIT();

    GFXFireInfo.GFXSetDstMirror.bMirrorX = isMirrorX;
    GFXFireInfo.GFXSetDstMirror.bMirrorY = isMirrorY;
    GFXFireInfo.eFireInfo |= GFX_DST_MIRROR_INFO;

    return GFX_SUCCESS;
}
EXPORT_SYMBOL(MApi_GFX_SetDstMirror);

GFX_Result MApi_GFX_SetNearestMode(MS_BOOL enable)
{
    APIGFX_CHECK_INIT();

    GFXFireInfo.bNearest = enable;
    GFXFireInfo.eFireInfo |= GFX_NEAREST_INFO;

    return GFX_SUCCESS;
}
EXPORT_SYMBOL(MApi_GFX_SetNearestMode);

inline GFX_Result MApi_GFX_SetPatchMode(MS_BOOL enable)
{
    GFX_MISC_ARGS GFXInfo;

    memset(&GFXInfo, 0, sizeof(GFX_MISC_ARGS));

    GFXInfo.eGFX_MISCType = E_MISC_PATCH_MODE;
    GFXInfo.pGFX_Info = (void *)&enable;
    GFXInfo.u32Size = sizeof(MS_BOOL);

    if (Ioctl_GFX_MISC(pGEInstance, (void *)&GFXInfo) != UTOPIA_STATUS_SUCCESS)
    {
        GFX_ERR("%s fail [LINE:%d]\n", __FUNCTION__, 2036);
    }

    return GFX_SUCCESS;
}

inline GFX_Result MApi_GFX_SetTLBMode(EN_GFX_TLB_Mode TLBmode)
{
    GFX_Result eRet = GFX_SUCCESS;
    MS_U32 value = 0;
    GFX_TLB_ARGS GFXSetTLBConfig;

    APIGFX_CHECK_INIT();

    memset(&GFXSetTLBConfig, 0, sizeof(GFX_SETCONFIG_ARGS));

    GFXSetTLBConfig.en_cmd = E_GFX_TLB_SET_MODE;
    GFXSetTLBConfig.psetting = (void *)&value;
    GFXSetTLBConfig.TLB_mode = TLBmode;
    GFXSetTLBConfig.u32Size = sizeof(GFX_TLB_ARGS);

    if (Ioctl_GFX_TLB(pGEInstance, (void *)&GFXSetTLBConfig) != UTOPIA_STATUS_SUCCESS)
    {
        GFX_ERR("%s fail [LINE:%d]\n", __FUNCTION__, 2066);
        eRet = GFX_FAIL;
    }
    else
    {
        eRet = GFX_SUCCESS;
    }

    return eRet;
}
EXPORT_SYMBOL(MApi_GFX_SetTLBMode);

inline GFX_Result MApi_GFX_SetTLBBaseADDR(MS_PHY phyTLBSrcMiuAddr, MS_PHY phyTLBDstMiuAddr)
{
    GFX_Result eRet = GFX_SUCCESS;
    GFX_TLB_ARGS GFXTLBARGS;
    GFX_SetTLB_Addr GFXSetTLBAddr;

    APIGFX_CHECK_INIT();

    memset(&GFXTLBARGS, 0, sizeof(GFX_TLB_ARGS));
    memset(&GFXSetTLBAddr, 0, sizeof(GFX_SetTLB_Addr));

    GFXTLBARGS.en_cmd = E_GFX_TLB_SET_ADDR;
    GFXTLBARGS.psetting = (void *)&GFXSetTLBAddr;
    GFXTLBARGS.u32Size = sizeof(GFX_SetTLB_Addr);

    GFXSetTLBAddr.tlb_src_addr = phyTLBSrcMiuAddr;
    GFXSetTLBAddr.tlb_dst_addr = phyTLBDstMiuAddr;

    if (Ioctl_GFX_TLB(pGEInstance, (void *)&GFXTLBARGS) != UTOPIA_STATUS_SUCCESS)
    {
        GFX_ERR("%s fail [LINE:%d]\n", __FUNCTION__, 2104);
        eRet = GFX_FAIL;
    }
    else
    {
        eRet = GFX_SUCCESS;
    }

    return eRet;
}
EXPORT_SYMBOL(MApi_GFX_SetTLBBaseADDR);

inline GFX_Result MApi_GFX_SetTLBFlushTable(MS_BOOL enable)
{
    GFX_Result eRet = GFX_SUCCESS;
    GFX_TLB_ARGS GFXTLBARGS;

    APIGFX_CHECK_INIT();

    memset(&GFXTLBARGS, 0, sizeof(GFX_TLB_ARGS));

    GFXTLBARGS.en_cmd = E_GFX_TLB_FLUSH_TABLE;
    GFXTLBARGS.psetting = (void *)&enable;
    GFXTLBARGS.u32Size = sizeof(MS_BOOL);

    if (Ioctl_GFX_TLB(pGEInstance, (void *)&GFXTLBARGS) != UTOPIA_STATUS_SUCCESS)
    {
        GFX_ERR("%s fail [LINE:%d]\n", __FUNCTION__, 2136);
        eRet = GFX_FAIL;
    }
    else
    {
        eRet = GFX_SUCCESS;
    }

    return eRet;
}
EXPORT_SYMBOL(MApi_GFX_SetTLBFlushTable);

inline GFX_Result MApi_GFX_SetTLBTag(MS_U16 tag)
{
    GFX_Result eRet = GFX_SUCCESS;
    GFX_TLB_ARGS GFXTLBARGS;

    APIGFX_CHECK_INIT();

    memset(&GFXTLBARGS, 0, sizeof(GFX_TLB_ARGS));

    GFXTLBARGS.en_cmd = E_GFX_TLB_TAG;
    GFXTLBARGS.psetting = (void *)&tag;
    GFXTLBARGS.u32Size = sizeof(MS_U16);

    if (Ioctl_GFX_TLB(pGEInstance, (void *)&GFXTLBARGS) != UTOPIA_STATUS_SUCCESS)
    {
        GFX_ERR("%s fail [LINE:%d]\n", __FUNCTION__, 2168);
        eRet = GFX_FAIL;
    }
    else
    {
        eRet = GFX_SUCCESS;
    }

    return eRet;
}
EXPORT_SYMBOL(MApi_GFX_SetTLBTag);

GFX_Result MApi_GFX_SetSrcBufferInfo(PGFX_BufferInfo bufInfo, MS_U32 offsetofByte)
{
    GFX_Result eRet = GFX_SUCCESS;

    APIGFX_CHECK_NULL(bufInfo);
    APIGFX_CHECK_INIT();

    GFXFireInfo.SrcbufInfo = *bufInfo;
    GFXFireInfo.u32SrcOffsetofByte = offsetofByte;
    GFXFireInfo.eFireInfo |= GFX_SRC_INFO;

    return eRet;
}
EXPORT_SYMBOL(MApi_GFX_SetSrcBufferInfo);

GFX_Result MApi_GFX_SetDstBufferInfo(PGFX_BufferInfo bufInfo, MS_U32 offsetofByte)
{
    GFX_Result eRet = GFX_SUCCESS;

    APIGFX_CHECK_NULL(bufInfo);
    APIGFX_CHECK_INIT();

    GFXFireInfo.DstbufInfo = *bufInfo;
    GFXFireInfo.u32DstOffsetofByte = offsetofByte;
    GFXFireInfo.eFireInfo |= GFX_DST_INFO;

    return eRet;
}
EXPORT_SYMBOL(MApi_GFX_SetDstBufferInfo);

GFX_Result MApi_GFX_GetBufferInfo(PGFX_BufferInfo srcbufInfo, PGFX_BufferInfo dstbufInfo)
{
    GFX_Result eRet = GFX_SUCCESS;

    APIGFX_CHECK_NULL(srcbufInfo);
    APIGFX_CHECK_NULL(dstbufInfo);
    APIGFX_CHECK_INIT();

    *srcbufInfo = GFXFireInfo.SrcbufInfo;
    *dstbufInfo = GFXFireInfo.DstbufInfo;

    return eRet;
}
EXPORT_SYMBOL(MApi_GFX_GetBufferInfo);

GFX_Result MApi_GFX_BitBlt(GFX_DrawRect *drawbuf, MS_U32 drawflag)
{
    GFX_Result eRet = GFX_SUCCESS;
    GFX_ScaleInfo ScaleInfo;
    GFX_BITBLT_ARGS GFXBitBlt;
    GFX_BitBltInfo GFXBitBltInfo;

    APIGFX_CHECK_NULL(drawbuf);
    APIGFX_CHECK_INIT();

    memset(&GFXBitBlt, 0, sizeof(GFX_BITBLT_ARGS));
    memset(&GFXBitBltInfo, 0, sizeof(GFX_BitBltInfo));
    memset(&ScaleInfo, 0, sizeof(GFX_ScaleInfo));

    GFXBitBlt.pGFX_BitBlt = &GFXBitBltInfo;
    GFXBitBlt.u32Size = sizeof(GFX_BitBltInfo);

    GFXBitBltInfo.pFireInfo = &GFXFireInfo;
    GFXBitBltInfo.pDrawRect = drawbuf;
    GFXBitBltInfo.u32DrawFlag = drawflag;
    GFXBitBltInfo.pScaleInfo = &ScaleInfo;

    if (Ioctl_GFX_BitBlt(pGEInstance, (void *)&GFXBitBlt) != UTOPIA_STATUS_SUCCESS)
    {
        GFX_ERR("%s fail [LINE:%d]\n", __FUNCTION__, 2300);
        eRet = GFX_FAIL;
    }

    GFXFireInfo.eFireInfo = 0;

    return eRet;
}
EXPORT_SYMBOL(MApi_GFX_BitBlt);

GFX_Result MApi_GFX_BitBltEx(GFX_DrawRect *drawbuf, MS_U32 drawflag, GFX_ScaleInfo *ScaleInfo)
{
    GFX_Result eRet = GFX_SUCCESS;
    GFX_BITBLT_ARGS GFXBitBlt;
    GFX_BitBltInfo GFXBitBltInfo;

    APIGFX_CHECK_NULL(drawbuf);
    APIGFX_CHECK_NULL(ScaleInfo);
    APIGFX_CHECK_INIT();

    memset(&GFXBitBlt, 0, sizeof(GFX_BITBLT_ARGS));
    memset(&GFXBitBltInfo, 0, sizeof(GFX_BitBltInfo));

    GFXBitBlt.pGFX_BitBlt = &GFXBitBltInfo;
    GFXBitBlt.u32Size = sizeof(GFX_BitBltInfo);

    GFXBitBltInfo.pFireInfo = &GFXFireInfo;
    GFXBitBltInfo.pDrawRect = drawbuf;
    GFXBitBltInfo.u32DrawFlag = drawflag;
    GFXBitBltInfo.pScaleInfo = ScaleInfo;

    if (Ioctl_GFX_BitBlt(pGEInstance, (void *)&GFXBitBlt) != UTOPIA_STATUS_SUCCESS)
    {
        GFX_ERR("%s fail [LINE:%d]\n", __FUNCTION__, 2347);
        eRet = GFX_FAIL;
    }

    GFXFireInfo.eFireInfo = 0;

    return eRet;
}
EXPORT_SYMBOL(MApi_GFX_BitBltEx);

GFX_Result MApi_GFX_BitbltByTwoSourceBuffer(PGFX_BufferInfo dstbufInfo, GFX_DrawTwoSourceRect *pdrawbuf, MS_U32 drawflag)
{
    GFX_Result eRet = GFX_SUCCESS;
    GFX_TWOSRC_BITBLT_ARGS GFXTwoSrcBitBlt;
    GFX_TwoSrc_BitBltInfo GFXTwoSrcBitBltInfo;
    GFX_Src_BufferInfo GFXDstBufferInfo;

    APIGFX_CHECK_NULL(dstbufInfo);
    APIGFX_CHECK_NULL(pdrawbuf);
    APIGFX_CHECK_INIT();

    memset(&GFXTwoSrcBitBlt, 0, sizeof(GFX_TWOSRC_BITBLT_ARGS));
    memset(&GFXTwoSrcBitBltInfo, 0, sizeof(GFX_TwoSrc_BitBltInfo));
    memset(&GFXDstBufferInfo, 0, sizeof(GFX_Src_BufferInfo));

    GFXTwoSrcBitBlt.pGFX_TwoSrc_BitBlt = &GFXTwoSrcBitBltInfo;
    GFXTwoSrcBitBlt.u32Size = sizeof(GFX_TwoSrc_BitBltInfo);

    GFXTwoSrcBitBltInfo.pDstbufInfo = (GFX_Dst_BufferInfo *)&GFXDstBufferInfo;
    GFXTwoSrcBitBltInfo.pFireInfo = &GFXFireInfo;
    GFXDstBufferInfo.pBufInfo = dstbufInfo;
    GFXDstBufferInfo.u32OffsetByte = 0;

    GFXTwoSrcBitBltInfo.pDrawTwoSrcRect = pdrawbuf;
    GFXTwoSrcBitBltInfo.u32DrawFlag = drawflag;

    if (Ioctl_GFX_TwoSrcBitBlt(pGEInstance, (void *)&GFXTwoSrcBitBlt) != UTOPIA_STATUS_SUCCESS)
    {
        GFX_ERR("%s fail [LINE:%d]\n", __FUNCTION__, 2400);
        eRet = GFX_FAIL;
    }

    GFXFireInfo.eFireInfo = 0;

    return eRet;
}
EXPORT_SYMBOL(MApi_GFX_BitbltByTwoSourceBuffer);

inline GFX_Result MApi_GFX_SetPaletteOpt(GFX_PaletteEntry *pPalArray, MS_U16 u32PalStart, MS_U16 u32PalEnd)
{
    GFX_Result eRet = GFX_SUCCESS;
    GFX_SETCONFIG_ARGS GFXSetConfig;
    GFX_Set_PaletteOpt GFXSetPaletteOpt;

    if (pPalArray == NULL)
    {
        GFX_ERR("[%s][%d]    pPalArray =NULL\n", __FUNCTION__, 2428);
        return GFX_FAIL;
    }

    APIGFX_CHECK_INIT();

    memset(&GFXSetConfig, 0, sizeof(GFX_SETCONFIG_ARGS));
    memset(&GFXSetPaletteOpt, 0, sizeof(GFX_Set_PaletteOpt));

    GFXSetPaletteOpt.pPalArray = pPalArray;
    GFXSetPaletteOpt.u32PalStart = u32PalStart;
    GFXSetPaletteOpt.u32PalEnd = u32PalEnd;

    GFXSetConfig.eGFX_SetConfig = E_GFX_SET_PALETTEOPT;
    GFXSetConfig.pGFX_ConfigInfo = (void *)&GFXSetPaletteOpt;
    GFXSetConfig.u32Size = sizeof(GFX_Set_PaletteOpt);

    if (Ioctl_GFX_SetConfig(pGEInstance, (void *)&GFXSetConfig) != UTOPIA_STATUS_SUCCESS)
    {
        GFX_ERR("%s fail [LINE:%d]\n", __FUNCTION__, 2449);
        eRet = GFX_FAIL;
    }

    return eRet;
}
EXPORT_SYMBOL(MApi_GFX_SetPaletteOpt);

GFX_Result MApi_GFX_SetDC_CSC_FMT(GFX_YUV_Rgb2Yuv mode, GFX_YUV_OutRange yuv_out_range, GFX_YUV_InRange uv_in_range, GFX_YUV_422 srcfmt, GFX_YUV_422 dstfmt)
{
    GFX_Result eRet = GFX_SUCCESS;

    APIGFX_CHECK_INIT();

    GFXFireInfo.GFXSetCSC.mode = mode;
    GFXFireInfo.GFXSetCSC.yuv_out_range = yuv_out_range;
    GFXFireInfo.GFXSetCSC.uv_in_range = uv_in_range;
    GFXFireInfo.GFXSetCSC.srcfmt = srcfmt;
    GFXFireInfo.GFXSetCSC.dstfmt = dstfmt;
    GFXFireInfo.eFireInfo |= GFX_CSC_INFO;

    return eRet;
}
EXPORT_SYMBOL(MApi_GFX_SetDC_CSC_FMT);

inline GFX_Result MApi_GFX_SetAlpha_ARGB1555(MS_U8 coef)
{
    GFX_Result eRet = GFX_SUCCESS;
    GFX_MISC_ARGS GFXInfo;

    APIGFX_CHECK_INIT();

    memset(&GFXInfo, 0, sizeof(GFX_MISC_ARGS));
    GFXInfo.eGFX_MISCType = E_MISC_SET_ALB_1555;
    GFXInfo.pGFX_Info = (void *)&coef;
    GFXInfo.u32Size = sizeof(MS_U8);

    if (Ioctl_GFX_MISC(pGEInstance, (void *)&GFXInfo) != UTOPIA_STATUS_SUCCESS)
    {
        GFX_ERR("%s fail [LINE:%d]\n", __FUNCTION__, 2509);
    }

    return eRet;
}
EXPORT_SYMBOL(MApi_GFX_SetAlpha_ARGB1555);

inline GFX_Result MApi_GFX_GetAlpha_ARGB1555(MS_U8 *coef)
{
    GFX_Result eRet = GFX_SUCCESS;
    GFX_MISC_ARGS GFXInfo;

    APIGFX_CHECK_INIT();

    memset(&GFXInfo, 0, sizeof(GFX_MISC_ARGS));
    GFXInfo.eGFX_MISCType = E_MISC_GET_ALB_1555;
    GFXInfo.pGFX_Info = (void *)coef;
    GFXInfo.u32Size = sizeof(MS_U8);

    if (Ioctl_GFX_MISC(pGEInstance, (void *)&GFXInfo) != UTOPIA_STATUS_SUCCESS)
    {
        GFX_ERR("%s fail [LINE:%d]\n", __FUNCTION__, 2539);
    }

    return eRet;
}
EXPORT_SYMBOL(MApi_GFX_GetAlpha_ARGB1555);

inline GFX_Result MApi_GFX_SetAlphaThr_ARGB1555(MS_U8 coef)
{
    GFX_Result eRet = GFX_SUCCESS;
    GFX_MISC_ARGS GFXInfo;

    APIGFX_CHECK_INIT();

    memset(&GFXInfo, 0, sizeof(GFX_MISC_ARGS));
    GFXInfo.eGFX_MISCType = E_MISC_SET_ALBThr_1555;
    GFXInfo.pGFX_Info = (void *)&coef;
    GFXInfo.u32Size = sizeof(MS_U8);

    if (Ioctl_GFX_MISC(pGEInstance, (void *)&GFXInfo) != UTOPIA_STATUS_SUCCESS)
    {
        GFX_ERR("%s fail [LINE:%d]\n", __FUNCTION__, __LINE__);
    }

    return eRet;
}
EXPORT_SYMBOL(MApi_GFX_SetAlphaThr_ARGB1555);

inline GFX_Result MApi_GFX_GetAlphaThr_ARGB1555(MS_U8 *coef)
{
    GFX_Result eRet = GFX_SUCCESS;
    GFX_MISC_ARGS GFXInfo;

    APIGFX_CHECK_INIT();

    memset(&GFXInfo, 0, sizeof(GFX_MISC_ARGS));
    GFXInfo.eGFX_MISCType = E_MISC_GET_ALBThr_1555;
    GFXInfo.pGFX_Info = (void *)coef;
    GFXInfo.u32Size = sizeof(MS_U8);

    if (Ioctl_GFX_MISC(pGEInstance, (void *)&GFXInfo) != UTOPIA_STATUS_SUCCESS)
    {
        GFX_ERR("%s fail [LINE:%d]\n", __FUNCTION__, __LINE__);
    }

    return eRet;
}
EXPORT_SYMBOL(MApi_GFX_GetAlphaThr_ARGB1555);

inline GFX_Result MApi_GFX_SetScallingCoeff(MS_U16 coef)
{
    GFX_Result eRet = GFX_SUCCESS;
    GFX_MISC_ARGS GFXInfo;

    APIGFX_CHECK_INIT();

    memset(&GFXInfo, 0, sizeof(GFX_MISC_ARGS));
    GFXInfo.eGFX_MISCType = E_MISC_SET_SCALLCOEFF;
    GFXInfo.pGFX_Info = (void *)&coef;
    GFXInfo.u32Size = sizeof(MS_U16);

    if (Ioctl_GFX_MISC(pGEInstance, (void *)&GFXInfo) != UTOPIA_STATUS_SUCCESS)
    {
        GFX_ERR("%s fail [LINE:%d]\n", __FUNCTION__, __LINE__);
    }

    return eRet;
}
EXPORT_SYMBOL(MApi_GFX_SetScallingCoeff);

inline GFX_Result MApi_GFX_GetScallingCoeff(MS_U16 *coef)
{
    GFX_Result eRet = GFX_SUCCESS;
    GFX_MISC_ARGS GFXInfo;

    APIGFX_CHECK_INIT();

    memset(&GFXInfo, 0, sizeof(GFX_MISC_ARGS));
    GFXInfo.eGFX_MISCType = E_MISC_GET_SCALLCOEFF;
    GFXInfo.pGFX_Info = (void *)coef;
    GFXInfo.u32Size = sizeof(MS_U16);

    if (Ioctl_GFX_MISC(pGEInstance, (void *)&GFXInfo) != UTOPIA_STATUS_SUCCESS)
    {
        GFX_ERR("%s fail [LINE:%d]\n", __FUNCTION__, __LINE__);
    }

    return eRet;
}
EXPORT_SYMBOL(MApi_GFX_GetScallingCoeff);

inline GFX_Result MApi_GFX_SetTAGID(MS_U16 tagID)
{
    GFX_Result eRet = GFX_SUCCESS;
    GFX_SETCONFIG_ARGS GFXSetConfig;

    APIGFX_CHECK_INIT();

    memset(&GFXSetConfig, 0, sizeof(GFX_SETCONFIG_ARGS));
    GFXSetConfig.eGFX_SetConfig = E_GFX_SET_TAGID;
    GFXSetConfig.pGFX_ConfigInfo = (void *)&tagID;
    GFXSetConfig.u32Size = sizeof(MS_U32);

    if (Ioctl_GFX_SetConfig(pGEInstance, (void *)&GFXSetConfig) != UTOPIA_STATUS_SUCCESS)
    {
        GFX_ERR("%s fail [LINE:%d]\n", __FUNCTION__, 2569);
        eRet = GFX_FAIL;
    }

    return eRet;
}
EXPORT_SYMBOL(MApi_GFX_SetTAGID);

inline GFX_Result MApi_GFX_GetTAGID(MS_U16 *tagID)
{
    GFX_Result eRet = GFX_SUCCESS;
    GFX_GETINFO_ARGS GFXGetInfo;

    if (tagID == NULL)
    {
        eRet = GFX_FAIL;
    }

    APIGFX_CHECK_INIT();

    memset(&GFXGetInfo, 0, sizeof(GFX_GETINFO_ARGS));
    GFXGetInfo.eGFX_GetConfig = E_GFX_GET_TAGID;
    GFXGetInfo.u32Size = sizeof(MS_U16);
    GFXGetInfo.pGFX_GetInfo = (void *)tagID;

    if (Ioctl_GFX_GetInfo(pGEInstance, (void *)&GFXGetInfo) != UTOPIA_STATUS_SUCCESS)
    {
        GFX_ERR("%s fail [LINE:%d]\n", __FUNCTION__, 2605);
        eRet = GFX_FAIL;
    }

    return eRet;
}
EXPORT_SYMBOL(MApi_GFX_GetTAGID);

inline GFX_Result MApi_GFX_WaitForTAGID(MS_U16 tagID)
{
    GFX_Result eRet = GFX_SUCCESS;
    GFX_SETCONFIG_ARGS GFXSetConfig;

    APIGFX_CHECK_INIT();

    memset(&GFXSetConfig, 0, sizeof(GFX_SETCONFIG_ARGS));
    GFXSetConfig.eGFX_SetConfig = E_GFX_SET_WAITFORTAGID;
    GFXSetConfig.pGFX_ConfigInfo = (void *)&tagID;
    GFXSetConfig.u32Size = sizeof(MS_U32);

    if (Ioctl_GFX_SetConfig(pGEInstance, (void *)&GFXSetConfig) != UTOPIA_STATUS_SUCCESS)
    {
        GFX_ERR("%s fail [LINE:%d]\n", __FUNCTION__, 2637);
        eRet = GFX_FAIL;
    }

    return eRet;
}
EXPORT_SYMBOL(MApi_GFX_WaitForTAGID);

MS_U16 MApi_GFX_GetNextTAGID(MS_BOOL bStepTagBefore)
{
    MS_U16 u16Ret;
    GFX_GETINFO_ARGS GFXGetInfo;
    GFX_Get_NextTagID GFXGetNextID;

    APIGFX_CHECK_INIT();

    memset(&GFXGetInfo, 0, sizeof(GFX_GETINFO_ARGS));
    memset(&GFXGetNextID, 0, sizeof(GFX_Get_NextTagID));
    GFXGetInfo.eGFX_GetConfig = E_GFX_GET_NEXTTAGID;
    GFXGetInfo.pGFX_GetInfo = (void *)&GFXGetNextID;
    GFXGetInfo.u32Size = sizeof(GFX_Get_NextTagID);

    GFXGetNextID.bStepTagBefore = bStepTagBefore;
    GFXGetNextID.pTagID = &u16Ret;

    if (Ioctl_GFX_GetInfo(pGEInstance, (void *)&GFXGetInfo) != UTOPIA_STATUS_SUCCESS)
    {
        GFX_ERR("%s fail [LINE:%d]\n", __FUNCTION__, 2673);
    }

    return u16Ret;
}
EXPORT_SYMBOL(MApi_GFX_GetNextTAGID);

MS_U16 MApi_GFX_SetNextTAGID(void)
{
    MS_U16 tagID = 0xFF;
    GFX_SETCONFIG_ARGS GFXSetConfig;

    APIGFX_CHECK_INIT();

    memset(&GFXSetConfig, 0, sizeof(GFX_SETCONFIG_ARGS));
    GFXSetConfig.eGFX_SetConfig = E_GFX_SET_NEXTTAGID;
    GFXSetConfig.pGFX_ConfigInfo = (void *)&tagID;
    GFXSetConfig.u32Size = sizeof(MS_U32);

    if (Ioctl_GFX_SetConfig(pGEInstance, (void *)&GFXSetConfig) != UTOPIA_STATUS_SUCCESS)
    {
        GFX_ERR("%s fail [LINE:%d]\n", __FUNCTION__, 2704);
    }

    return tagID;
}
EXPORT_SYMBOL(MApi_GFX_SetNextTAGID);

inline GFX_Result MApi_GFX_EnableVCmdQueue(MS_U16 blEnable)
{
    GFX_Result eRet = GFX_SUCCESS;
    GFX_SETCONFIG_ARGS GFXSetConfig;

    APIGFX_CHECK_INIT();

    memset(&GFXSetConfig, 0, sizeof(GFX_SETCONFIG_ARGS));

    GFXSerVQ.bEnable = blEnable;

    GFXSetConfig.eGFX_SetConfig = E_GFX_SET_VQ;
    GFXSetConfig.pGFX_ConfigInfo = (void *)&GFXSerVQ;
    GFXSetConfig.u32Size = sizeof(GFX_Set_VQ);

    if (Ioctl_GFX_SetConfig(pGEInstance, (void *)&GFXSetConfig) != UTOPIA_STATUS_SUCCESS)
    {
        GFX_ERR("%s fail [LINE:%d]\n", __FUNCTION__, 2738);
        eRet = GFX_FAIL;
    }

    return eRet;
}
EXPORT_SYMBOL(MApi_GFX_EnableVCmdQueue);

inline GFX_Result MApi_GFX_SetVCmdBuffer(MS_PHY PhyAddr, GFX_VcmqBufSize enBufSize)
{
    GFX_Result eRet = GFX_SUCCESS;
    GFX_SETCONFIG_ARGS GFXSetConfig;

    APIGFX_CHECK_INIT();

    memset(&GFXSetConfig, 0, sizeof(GFX_SETCONFIG_ARGS));
    GFXSetConfig.eGFX_SetConfig = E_GFX_SET_VQ;
    GFXSetConfig.pGFX_ConfigInfo = (void *)&GFXSerVQ;
    GFXSetConfig.u32Size = sizeof(GFX_Set_VQ);

    GFXSerVQ.u32Addr = PhyAddr;
    GFXSerVQ.enBufSize = enBufSize;

    if (Ioctl_GFX_SetConfig(pGEInstance, (void *)&GFXSetConfig) != UTOPIA_STATUS_SUCCESS)
    {
        GFX_ERR("%s fail [LINE:%d]\n", __FUNCTION__, 2774);
        eRet = GFX_FAIL;
    }

    return eRet;
}
EXPORT_SYMBOL(MApi_GFX_SetVCmdBuffer);

inline GFX_Result MApi_GE_SetVCmd_W_Thread(MS_U8 u8W_Threshold)
{
    GFX_Result eRet = GFX_SUCCESS;
    GFX_SETCONFIG_ARGS GFXSetConfig;

    APIGFX_CHECK_INIT();

    memset(&GFXSetConfig, 0, sizeof(GFX_SETCONFIG_ARGS));
    GFXSetConfig.eGFX_SetConfig = E_GFX_SET_VQ;
    GFXSetConfig.pGFX_ConfigInfo = (void *)&GFXSerVQ;
    GFXSetConfig.u32Size = sizeof(GFX_Set_VQ);

    GFXSerVQ.u8W_Threshold = u8W_Threshold;

    if (Ioctl_GFX_SetConfig(pGEInstance, (void *)&GFXSetConfig) != UTOPIA_STATUS_SUCCESS)
    {
        GFX_ERR("%s fail [LINE:%d]\n", __FUNCTION__, 2809);
        eRet = GFX_FAIL;
    }

    return eRet;
}
EXPORT_SYMBOL(MApi_GE_SetVCmd_W_Thread);

inline GFX_Result MApi_GE_SetVCmd_R_Thread(MS_U8 u8R_Threshold)
{
    GFX_Result eRet = GFX_SUCCESS;
    GFX_SETCONFIG_ARGS GFXSetConfig;

    APIGFX_CHECK_INIT();

    memset(&GFXSetConfig, 0, sizeof(GFX_SETCONFIG_ARGS));
    GFXSetConfig.eGFX_SetConfig = E_GFX_SET_VQ;
    GFXSetConfig.pGFX_ConfigInfo = (void *)&GFXSerVQ;
    GFXSetConfig.u32Size = sizeof(GFX_Set_VQ);

    GFXSerVQ.u8R_Threshold = u8R_Threshold;

    if (Ioctl_GFX_SetConfig(pGEInstance, (void *)&GFXSetConfig) != UTOPIA_STATUS_SUCCESS)
    {
        GFX_ERR("%s fail [LINE:%d]\n", __FUNCTION__, 2842);
        eRet = GFX_FAIL;
    }

    return eRet;
}
EXPORT_SYMBOL(MApi_GE_SetVCmd_R_Thread);

inline void MApi_GFX_SetDbgLevel(MS_U32 level)
{
    GFX_MISC_ARGS GFXInfo;
    MS_U32 u32level;

    memset(&GFXInfo, 0, sizeof(GFX_MISC_ARGS));

    u32level = level;

    GFXInfo.eGFX_MISCType = E_MISC_DEBUG_LEVEL;
    GFXInfo.pGFX_Info = (void *)&u32level;
    GFXInfo.u32Size = sizeof(MS_U32);

    if (Ioctl_GFX_MISC(pGEInstance, (void *)&GFXInfo) != UTOPIA_STATUS_SUCCESS)
    {
        GFX_ERR("%s fail [LINE:%d]\n", __FUNCTION__, 2871);
    }
}
EXPORT_SYMBOL(MApi_GFX_SetDbgLevel);

inline GFX_Result MApi_GFX_FlushQueue(void)
{
    GFX_Result eRet = GFX_SUCCESS;
    MS_U32 value = 0;
    GFX_SETCONFIG_ARGS GFXSetConfig;

    APIGFX_CHECK_INIT();

    memset(&GFXSetConfig, 0, sizeof(GFX_SETCONFIG_ARGS));

    GFXSetConfig.eGFX_SetConfig = E_GFX_SET_FLUSHQUEUE;
    GFXSetConfig.u32Size = sizeof(MS_U32);
    GFXSetConfig.pGFX_ConfigInfo = (void *)&value;

    if (Ioctl_GFX_SetConfig(pGEInstance, (void *)&GFXSetConfig) != UTOPIA_STATUS_SUCCESS)
    {
        GFX_ERR("%s fail [LINE:%d]\n", __FUNCTION__, 2900);
        eRet = GFX_FAIL;
    }

    return eRet;
}
EXPORT_SYMBOL(MApi_GFX_FlushQueue);

GFX_Result MApi_GFX_SetStrBltSckType(GFX_StretchCKType type, GFX_RgbColor *color)
{
    GFXFireInfo.sttype.type = type;
    GFXFireInfo.sttype.color = *color;
    GFXFireInfo.eFireInfo |= GFX_STR_BLT_SCK_INFO;

    return GFX_SUCCESS;
}
EXPORT_SYMBOL(MApi_GFX_SetStrBltSckType);

GFX_Result MApi_GFX_GetHK(MS_BOOL *bIsHK)
{
    GFX_MISC_ARGS GFXInfo;
    MS_BOOL IsHK = TRUE;

    memset(&GFXInfo, 0, sizeof(GFX_MISC_ARGS));

    GFXInfo.eGFX_MISCType = E_MISC_GET_HK;
    GFXInfo.pGFX_Info = (void *)&IsHK;
    GFXInfo.u32Size = sizeof(MS_BOOL);

    if (Ioctl_GFX_MISC(pGEInstance, (void *)&GFXInfo) != UTOPIA_STATUS_SUCCESS)
    {
        GFX_ERR("%s fail [LINE:%d]\n", __FUNCTION__, 2951);
    }

    *bIsHK = IsHK;

    return GFX_SUCCESS;
}
EXPORT_SYMBOL(MApi_GFX_GetHK);

inline GFX_Result MApi_GFX_SetHK(MS_BOOL bIsHK)
{
    GFX_MISC_ARGS GFXInfo;
    MS_BOOL IsHK;

    memset(&GFXInfo, 0, sizeof(GFX_MISC_ARGS));

    IsHK = bIsHK;
    GFXInfo.eGFX_MISCType = E_MISC_SET_HK;
    GFXInfo.pGFX_Info = (void *)&IsHK;
    GFXInfo.u32Size = sizeof(MS_BOOL);

    if (Ioctl_GFX_MISC(pGEInstance, (void *)&GFXInfo) != UTOPIA_STATUS_SUCCESS)
    {
        GFX_ERR("%s fail [LINE:%d]\n", __FUNCTION__, 2979);
    }

    return GFX_SUCCESS;
}
EXPORT_SYMBOL(MApi_GFX_SetHK);

GFX_Result MApi_GFX_DrawOval(GFX_OvalFillInfo *pOval)
{
    GFX_Result eRet = GFX_SUCCESS;
    GFX_DRAW_OVAL_ARGS GFXDrawOval;
    GFX_Set_DrawOvalInfo GFXDrawOvalInfo;

    APIGFX_CHECK_INIT();

    memset(&GFXDrawOval, 0, sizeof(GFX_DRAW_OVAL_ARGS));
    memset(&GFXDrawOvalInfo, 0, sizeof(GFX_Set_DrawOvalInfo));

    GFXDrawOvalInfo.pFireInfo = &GFXFireInfo;
    GFXDrawOvalInfo.pDrawOvalInfo = pOval;
    GFXDrawOval.psetting = (void *)&GFXDrawOvalInfo;
    GFXDrawOval.u32Size = sizeof(GFX_Set_DrawOvalInfo);

    if (Ioctl_GFX_DrawOval(pGEInstance, (void *)&GFXDrawOval) != UTOPIA_STATUS_SUCCESS)
    {
        GFX_ERR("%s fail [LINE:%d]\n", __FUNCTION__, 3013);
        eRet = GFX_FAIL;
    }

    GFXFireInfo.eFireInfo = 0;

    return eRet;
}
EXPORT_SYMBOL(MApi_GFX_DrawOval);

inline GFX_Result MApi_GFX_GetInfo(GFX_DbgInfo *dbg)
{
    GFX_Result eRet = GFX_SUCCESS;
    GFX_GETINFO_ARGS GFXGetInfo;
    GFX_DbgInfo GFXDbgInfo;

    if (dbg == NULL)
    {
        return GFX_FAIL;
    }

    APIGFX_CHECK_INIT();

    memset(&GFXGetInfo, 0, sizeof(GFX_GETINFO_ARGS));
    memset(&GFXDbgInfo, 0, sizeof(GFX_DbgInfo));

    GFXGetInfo.eGFX_GetConfig = E_GFX_GET_DBGINFO;
    GFXGetInfo.u32Size = sizeof(GFX_DbgInfo);
    GFXGetInfo.pGFX_GetInfo = (void *)dbg;

    if (Ioctl_GFX_GetInfo(pGEInstance, (void *)&GFXGetInfo) != UTOPIA_STATUS_SUCCESS)
    {
        GFX_ERR("%s fail [LINE:%d]\n", __FUNCTION__, 3078);
        eRet = GFX_FAIL;
    }

    return eRet;
}
EXPORT_SYMBOL(MApi_GFX_GetInfo);

GFX_Result MApi_GFX_GetStatus(MS_BOOL *pStatus)
{
    *pStatus = TRUE;

    return GFX_SUCCESS;
}
EXPORT_SYMBOL(MApi_GFX_GetStatus);

inline GFX_Result MApi_GFX_PowerOn(void)
{
    GFX_Result eRet = GFX_SUCCESS;
    MS_BOOL bVal = TRUE;
    GFX_SETCONFIG_ARGS GFXSetConfig;

    APIGFX_CHECK_INIT();

    memset(&GFXSetConfig, 0, sizeof(GFX_SETCONFIG_ARGS));
    GFXSetConfig.eGFX_SetConfig = E_GFX_SET_POWERON;
    GFXSetConfig.pGFX_ConfigInfo = (void *)&bVal;
    GFXSetConfig.u32Size = sizeof(MS_BOOL);

    if (Ioctl_GFX_SetConfig(pGEInstance, (void *)&GFXSetConfig) != UTOPIA_STATUS_SUCCESS)
    {
        GFX_ERR("%s fail [LINE:%d]\n", __FUNCTION__, 3129);
        eRet = GFX_FAIL;
    }

    return eRet;
}
EXPORT_SYMBOL(MApi_GFX_PowerOn);

inline GFX_Result MApi_GFX_PowerOff(void)
{
    GFX_Result eRet = GFX_SUCCESS;
    MS_BOOL bVal = FALSE;
    GFX_SETCONFIG_ARGS GFXSetConfig;

    APIGFX_CHECK_INIT();

    memset(&GFXSetConfig, 0, sizeof(GFX_SETCONFIG_ARGS));
    GFXSetConfig.eGFX_SetConfig = E_GFX_SET_POWERON;
    GFXSetConfig.pGFX_ConfigInfo = (void *)&bVal;
    GFXSetConfig.u32Size = sizeof(MS_BOOL);

    if (Ioctl_GFX_SetConfig(pGEInstance, (void *)&GFXSetConfig) != UTOPIA_STATUS_SUCCESS)
    {
        GFX_ERR("%s fail [LINE:%d]\n", __FUNCTION__, 3161);
        eRet = GFX_FAIL;
    }

    return eRet;
}
EXPORT_SYMBOL(MApi_GFX_PowerOff);

inline GFX_Result MApi_GFX_WriteProtect(MS_U8 miu, MS_PHY addr_low, MS_PHY addr_high, GFX_WPType eWPType)
{
    GFX_Result eRet = GFX_SUCCESS;
    GFX_SETCONFIG_ARGS GFXSetConfig;
    GFX_Set_WriteProtect GFXSetMiuProtect;

    APIGFX_CHECK_INIT();

    memset(&GFXSetConfig, 0, sizeof(GFX_SETCONFIG_ARGS));
    memset(&GFXSetMiuProtect, 0, sizeof(GFX_Set_WriteProtect));

    GFXSetConfig.eGFX_SetConfig = E_GFX_SET_WRITEPROTECT;
    GFXSetConfig.pGFX_ConfigInfo = (void *)&GFXSetMiuProtect;
    GFXSetConfig.u32Size = sizeof(GFX_Set_WriteProtect);

    GFXSetMiuProtect.u8Miu = miu;
    GFXSetMiuProtect.u32Addr_Low = addr_low;
    GFXSetMiuProtect.u32Addr_High = addr_high;
    GFXSetMiuProtect.eWPType = eWPType;

    if (Ioctl_GFX_SetConfig(pGEInstance, (void *)&GFXSetConfig) != UTOPIA_STATUS_SUCCESS)
    {
        GFX_ERR("%s fail [LINE:%d]\n", __FUNCTION__, 3202);
        eRet = GFX_FAIL;
    }

    return eRet;
}
EXPORT_SYMBOL(MApi_GFX_WriteProtect);

GFX_Result MApi_GFX_GetAlignCaps(GFX_FmtAlignCapsInfo *pAlignCapsInfo)
{
    MApi_GFX_GetGECaps(E_GFX_CAP_ALIGN, (MS_U32 *)(void *)pAlignCapsInfo, sizeof(GFX_FmtAlignCapsInfo));

    return GFX_SUCCESS;
}
EXPORT_SYMBOL(MApi_GFX_GetAlignCaps);

inline GFX_Result MApi_GFX_SetConfig(EN_GFX_CONFIG_TYPE enType, void *plist, MS_U32 u32Len)
{
    GFX_Result eRet = GFX_SUCCESS;
    GFX_SETCONFIG_ARGS GFXSetConfig;

    APIGFX_CHECK_INIT();

    memset(&GFXSetConfig, 0, sizeof(GFX_SETCONFIG_ARGS));
    switch (enType)
    {
        case E_GFX_CONFIG_BURST_MIU_LENGTH:
            if (u32Len != sizeof(GFX_Set_BurstMiuLen))
            {
                eRet = GFX_INVALID_PARAMETERS;
                return eRet;
            }
            GFXSetConfig.eGFX_SetConfig = E_GFX_SET_BURSTMIULEN;
            GFXSetConfig.pGFX_ConfigInfo = plist;
            GFXSetConfig.u32Size = u32Len;
            break;
        default:
            eRet = GFX_INVALID_PARAMETERS;
            return eRet;
    }

    if (Ioctl_GFX_SetConfig(pGEInstance, (void *)&GFXSetConfig) != UTOPIA_STATUS_SUCCESS)
    {
        GFX_DBUG("%s fail [LINE:%d]\n", __FUNCTION__, 3252);
        eRet = GFX_FAIL;
    }

    return eRet;
}
EXPORT_SYMBOL(MApi_GFX_SetConfig);

inline GFX_Result MApi_GFX_GetConfig(EN_GFX_CONFIG_INIT enType, void *plist, MS_U32 u32Len)
{
    GFX_Result eRet = GFX_SUCCESS;
    GFX_GETCONFIG_ARGS GFXGetConfig;

    if (pGEInstance == NULL)
    {
        if (UtopiaOpen(MODULE_GFX, &pGEInstance, 0, NULL) != UTOPIA_STATUS_SUCCESS)
        {
            GFX_ERR("%s fail [LINE:%d]    GFXOpen Fail\n", __FUNCTION__, 3269);
            return GFX_FAIL;
        }
    }

    memset(&GFXGetConfig, 0, sizeof(GFX_GETCONFIG_ARGS));
    switch (enType)
    {
        case E_GFX_CONFIG_INIT:
            if (u32Len != sizeof(GFX_Config))
            {
                eRet = GFX_INVALID_PARAMETERS;
                return eRet;
            }
            GFXGetConfig.eGFX_GetConfig = E_GFX_GET_INIT;
            GFXGetConfig.pGFX_ConfigInfo = plist;
            GFXGetConfig.u32Size = u32Len;
            break;
        default:
            eRet = GFX_INVALID_PARAMETERS;
            return eRet;
    }

    if (Ioctl_GFX_GetConfig(pGEInstance, (void *)&GFXGetConfig) != UTOPIA_STATUS_SUCCESS)
    {
        GFX_DBUG("%s fail [LINE:%d]\n", __FUNCTION__, 3294);
        eRet = GFX_FAIL;
    }
    else
    {
        eRet = GFX_SUCCESS;
    }

    return eRet;
}
EXPORT_SYMBOL(MApi_GFX_GetConfig);

inline void MApi_GE_Exit(void)
{
    GFX_MISC_ARGS GFXInfo;
    MS_U32 value = 0;

    memset(&GFXInfo, 0, sizeof(GFX_MISC_ARGS));

    GFXInfo.eGFX_MISCType = E_MISC_EXIT;
    GFXInfo.pGFX_Info = (void *)&value;
    GFXInfo.u32Size = sizeof(GFX_MISC_ARGS);

    if (Ioctl_GFX_MISC(pGEInstance, (void *)&GFXInfo) != UTOPIA_STATUS_SUCCESS)
    {
        GFX_ERR("%s fail [LINE:%d]\n", __FUNCTION__, 3321);
    }
}
EXPORT_SYMBOL(MApi_GE_Exit);

inline GFX_Result MApi_GFX_GetGECaps(EN_GFX_CAPS eCapType, MS_U32 *pRet, MS_U32 ret_size)
{
    GFX_Result eRet = GFX_SUCCESS;
    GFX_GETCAPS_ARGS GFXGetCaps;
    GFX_Get_CAPS GetCaps;

    if (pRet == NULL)
    {
        return GFX_FAIL;
    }

    APIGFX_CHECK_INIT();

    memset(&GFXGetCaps, 0, sizeof(GFX_GETCAPS_ARGS));
    memset(&GetCaps, 0, sizeof(GFX_Get_CAPS));

    GFXGetCaps.eCaps = eCapType;
    GFXGetCaps.pGFX_GetCaps = (void *)&GetCaps;
    GFXGetCaps.u32Size = sizeof(GFX_Get_CAPS);

    GetCaps.eCapType = eCapType;
    GetCaps.pRet = pRet;
    GetCaps.Ret_Size = ret_size;

    if (Ioctl_GFX_GetCaps(pGEInstance, (void *)&GFXGetCaps) != UTOPIA_STATUS_SUCCESS)
    {
        GFX_ERR("%s fail [LINE:%d]\n", __FUNCTION__, 3355);
        eRet = GFX_FAIL;
    }

    return eRet;
}
EXPORT_SYMBOL(MApi_GFX_GetGECaps);

void MDrv_GE_ClearFrameBuffer(MS_PHY StrAddr, MS_U32 length, MS_U8 ClearValue)
{
    MApi_GFX_ClearFrameBuffer(StrAddr, length, ClearValue);
}

void MDrv_GE_SetPaletteOpt(GFX_PaletteEntry *pPalArray, MS_U16 u32PalStart, MS_U16 u32PalEnd)
{
    MApi_GFX_SetPaletteOpt(pPalArray, u32PalStart, u32PalEnd);
}

void MDrv_GE_SetAlpha(MS_BOOL enable, MS_U8 coef, MS_U8 db_abl, MS_U8 abl_const)
{
    MApi_GFX_SetAlpha(enable, (GFX_BlendCoef)coef, (GFX_AlphaSrcFrom)db_abl, abl_const);
}

void MDrv_GE_SetPatchMode(MS_BOOL repeat)
{
    MApi_GFX_SetPatchMode(repeat);
}

void MDrv_GE_SetNearestMode(MS_BOOL enable)
{
    MApi_GFX_SetNearestMode(enable);
}

GFX_Result MDrv_GE_EnableAlphaBlending(MS_BOOL enable)
{
    APIGFX_CHECK_INIT();

    return MApi_GFX_EnableAlphaBlending(enable);
}

GFX_Result MDrv_GE_SetAlphaBlending(GFX_BlendCoef blendcoef, MS_U8 u8ConstantAlpha)
{
    APIGFX_CHECK_INIT();

    return MApi_GFX_SetAlphaBlending(blendcoef, u8ConstantAlpha);
}

void msAPI_GE_ClearFrameBufferByWord(MS_PHY StrAddr, MS_U32 length, MS_U32 ClearValue)
{
    MApi_GFX_ClearFrameBufferByWord(StrAddr, length, ClearValue);
}

void MDrv_GE_PE_SetIntensity(MS_U8 id, GFX_Buffer_Format fmt, MS_U32 *pcolor)
{
    MApi_GFX_SetIntensity(id, fmt, pcolor);
}

MS_U32 MApi_GFX_SetPowerState(EN_POWER_MODE u16PowerState)
{
    MS_U32 u32Return = UTOPIA_STATUS_FAIL;
    GFX_POWERSTATE_ARGS pGFXPowerStateArg;

    APIGFX_CHECK_INIT();

    memset(&pGFXPowerStateArg, 0, sizeof(GFX_POWERSTATE_ARGS));
    pGFXPowerStateArg.eGFX_PowerStateType = u16PowerState;

    u32Return = Ioctl_GFX_PowerState(pGEInstance, (void *)&pGFXPowerStateArg);
    if (u32Return != UTOPIA_STATUS_SUCCESS)
    {
        GFX_ERR("%s fail [LINE:%d]\n", __FUNCTION__, 3474);
        u32Return = UTOPIA_STATUS_FAIL;
    }

    return u32Return;
}

inline GFX_Result MApi_GE_EnableInterrupt(void)
{
    GFX_Result eRet = GFX_SUCCESS;

    APIGFX_CHECK_INIT();

    if (Ioctl_GFX_EnableInterrupt(pGEInstance, NULL) != UTOPIA_STATUS_SUCCESS)
    {
        GFX_ERR("%s fail [LINE:%d]\n", __FUNCTION__, 3496);
        eRet = GFX_FAIL;
    }

    return eRet;
}
EXPORT_SYMBOL(MApi_GE_EnableInterrupt);

inline GFX_Result MApi_GE_DisableInterrupt(void)
{
    GFX_Result eRet = GFX_SUCCESS;

    APIGFX_CHECK_INIT();

    if (Ioctl_GFX_DisableInterrupt(pGEInstance, NULL) != UTOPIA_STATUS_SUCCESS)
    {
        GFX_ERR("%s fail [LINE:%d]\n", __FUNCTION__, 3513);
        eRet = GFX_FAIL;
    }

    return eRet;
}
EXPORT_SYMBOL(MApi_GE_DisableInterrupt);

inline GFX_Result MApi_GE_ClearInterrupt(void)
{
    GFX_Result eRet = GFX_SUCCESS;

    APIGFX_CHECK_INIT();

    if (Ioctl_GFX_ClearInterrupt(pGEInstance, NULL) != UTOPIA_STATUS_SUCCESS)
    {
        GFX_ERR("%s fail [LINE:%d]\n", __FUNCTION__, 3531);
        eRet = GFX_FAIL;
    }

    return eRet;
}
EXPORT_SYMBOL(MApi_GE_ClearInterrupt);

inline MS_BOOL MApi_GE_TagIsFinish(MS_U16 tagID)
{
    MS_BOOL bFinished = FALSE;
    GFX_Get_TagId_Status GFXTagStatus;

    GFXTagStatus.tagId = tagID;
    GFXTagStatus.pbFinished = &bFinished;

    if (Ioctl_GFX_TagIsFinish(pGEInstance, (void *)&GFXTagStatus) != UTOPIA_STATUS_SUCCESS)
    {
        GFX_ERR("%s fail [LINE:%d]\n", __FUNCTION__, 3551);
        return FALSE;
    }

    return bFinished;
}
EXPORT_SYMBOL(MApi_GE_TagIsFinish);

inline MS_BOOL MApi_GE_SupportInterrupt(void)
{
    MS_BOOL bSupportInt = FALSE;
    GFX_Get_Support_INT GFXSupportInt;

    GFXSupportInt.pbSupport = &bSupportInt;

    if (Ioctl_GFX_SupportInterrupt(pGEInstance, (void *)&GFXSupportInt) != UTOPIA_STATUS_SUCCESS)
    {
        GFX_ERR("%s fail [LINE:%d]\n", __FUNCTION__, 3568);
        return FALSE;
    }

    return bSupportInt;
}
EXPORT_SYMBOL(MApi_GE_SupportInterrupt);

GFX_Result MAPI_GE_GetIrqNum(MS_U32 *u32IrqId)
{
    Ioctl_GFX_GetIrqNum(pGEInstance, u32IrqId);

    return GFX_SUCCESS;
}
EXPORT_SYMBOL(MAPI_GE_GetIrqNum);
