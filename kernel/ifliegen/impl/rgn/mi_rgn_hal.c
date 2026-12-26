#include "mi_rgn_hal.h"
#include "mhal_rgn_internal.h"
#include "mi_rgn_datatype_internal.h"
#include "mi_sys_internal.h"
#include "cam_os_util_list.h"
#include "cam_os_wrapper.h"
#include "mhal_rgn_datatype.h"
#include "mi_common_datatype.h"
#include "mi_rgn_datatype.h"
#include "mi_rgn_sys.h"
#include "rgn_macros.h"

#define MI_RGN_HAL_API ((MHAL_RGN_InternalApis_t *)MHAL_RGN_GetInternalApis())
#define MI_RGN_HAL_GWIN_ADDR_ALIGN 16
#define MI_RGN_HAL_GOP_PITCH_ALIGN 16

#define MI_RGN_HAL_COLOR_U(color) ((color)&0xff)
#define MI_RGN_HAL_COLOR_Y(color) (((color) >> 8) & 0xff)
#define MI_RGN_HAL_COLOR_V(color) (((color) >> 16) & 0xff)

#define MI_RGN_HAL_IS_SAME_COLOR(entry) ((entry).u8U == u8U && (entry).u8Y == u8Y && (entry).u8V == u8V)

#define MI_RGN_HAL_DEV_NAME(type)                    \
    ((type) == E_MHAL_RGN_DEV_TYPE_GOP   ? "gop"     \
     : (type) == E_MHAL_RGN_DEV_TYPE_MFF ? "mff"     \
     : (type) == E_MHAL_RGN_DEV_TYPE_CI  ? "color invert" \
                                         : "")

#define MI_RGN_HAL_BIT_TO_PIXEL(line, fmt, bit, pixel) \
    do                                                 \
    {                                                  \
        switch (fmt)                                   \
        {                                              \
            case E_MI_RGN_BUF_FMT_ARGB1555:            \
            case E_MI_RGN_BUF_FMT_ARGB4444:            \
            case E_MI_RGN_BUF_FMT_RGB565:              \
                pixel = (bit) / 16;                    \
                break;                                 \
            case E_MI_RGN_BUF_FMT_2BPP:                \
                pixel = (bit) / 2;                     \
                break;                                 \
            case E_MI_RGN_BUF_FMT_4BPP:                \
                pixel = (bit) / 4;                     \
                break;                                 \
            case E_MI_RGN_BUF_FMT_8BPP:                \
                pixel = (bit) / 8;                     \
                break;                                 \
            case E_MI_RGN_BUF_FMT_ARGB8888:            \
                pixel = (bit) / 32;                    \
                break;                                 \
            default:                                   \
                pixel = 0;                             \
                MI_SYS_PROC_BugOn(line);               \
                break;                                 \
        }                                              \
    } while (0)

struct MI_RGN_HAL_InsData_s
{
    void *pHalIns;
    MI_U32 u32InsRef;
};

typedef struct MI_RGN_HAL_InsData_s MI_RGN_HAL_InsData_t;

struct MI_RGN_HAL_InsListHeadData_s
{
    struct CamOsListHead_t stHalInsList;
    CamOsRwsem_t stHalInsHeadDataSem;
};

typedef struct MI_RGN_HAL_InsListHeadData_s MI_RGN_HAL_InsListHeadData_t;

struct MI_RGN_HAL_InsListData_s
{
    struct CamOsListHead_t stHalInsList;
    MI_U32 u32Id;
    MI_RGN_HAL_InsData_t astInsData[E_MHAL_RGN_DEV_TYPE_MAX];
};

typedef struct MI_RGN_HAL_InsListData_s MI_RGN_HAL_InsListData_t;

MHAL_RGN_ChipCapOps_t g_stMhalChipCapOps;

static MI_RGN_HAL_InsListHeadData_t g_astHalInsMap[E_MI_RGN_SRC_TYPE_MAX];

MI_S32 MI_RGN_HAL_IncColorRef(void *pPalette, MI_U8 u8PaletteNum, MI_U32 u32Color)
{
    MI_U8 i;
    MI_U8 u8Target = u8PaletteNum;
    MI_RGN_HAL_YUVPaletteEntry_t *pstYUVPalette = pPalette;
    MI_U8 u8U = MI_RGN_HAL_COLOR_U(u32Color);
    MI_U8 u8Y = MI_RGN_HAL_COLOR_Y(u32Color);
    MI_U8 u8V = MI_RGN_HAL_COLOR_V(u32Color);

    if (!u8PaletteNum)
    {
        return MI_SUCCESS;
    }
    for (i = 0; i < u8PaletteNum; i++)
    {
        if (pstYUVPalette[i].u16RefCnt && MI_RGN_HAL_IS_SAME_COLOR(pstYUVPalette[i].stEntry))
        {
            pstYUVPalette[i].u16RefCnt++;
            return MI_SUCCESS;
        }
        if (!pstYUVPalette[i].u16RefCnt)
        {
            u8Target = i;
        }
    }
    if (u8Target >= u8PaletteNum)
    {
        return MI_ERR_RGN_ILLEGAL_PARAM;
    }
    pstYUVPalette[u8Target].stEntry.u8Y = u8Y;
    pstYUVPalette[u8Target].stEntry.u8U = u8U;
    pstYUVPalette[u8Target].stEntry.u8V = u8V;
    pstYUVPalette[u8Target].u16RefCnt++;
    return MI_SUCCESS;
}

MI_S32 MI_RGN_HAL_DecColorRef(void *pPalette, MI_U8 u8PaletteNum, MI_U32 u32Color)
{
    MI_U8 i;
    MI_RGN_HAL_YUVPaletteEntry_t *pstYUVPalette = pPalette;
    MI_U8 u8U = MI_RGN_HAL_COLOR_U(u32Color);
    MI_U8 u8Y = MI_RGN_HAL_COLOR_Y(u32Color);
    MI_U8 u8V = MI_RGN_HAL_COLOR_V(u32Color);

    if (!u8PaletteNum)
    {
        return MI_SUCCESS;
    }
    for (i = 0; i < u8PaletteNum; i++)
    {
        if (MI_RGN_HAL_IS_SAME_COLOR(pstYUVPalette[i].stEntry) && pstYUVPalette[i].u16RefCnt)
        {
            pstYUVPalette[i].u16RefCnt--;
            return MI_SUCCESS;
        }
    }
    return MI_ERR_RGN_EXIST;
}

MI_U8 MI_RGN_HAL_GetColorIndex(void *pPalette, MI_U8 u8PaletteNum, MI_U32 u32Color)
{
    MI_U8 i;
    MI_RGN_HAL_YUVPaletteEntry_t *pstYUVPalette = pPalette;
    MI_U8 u8U = MI_RGN_HAL_COLOR_U(u32Color);
    MI_U8 u8Y = MI_RGN_HAL_COLOR_Y(u32Color);
    MI_U8 u8V = MI_RGN_HAL_COLOR_V(u32Color);

    for (i = 0; i < u8PaletteNum; i++)
    {
        if (pstYUVPalette[i].u16RefCnt && MI_RGN_HAL_IS_SAME_COLOR(pstYUVPalette[i].stEntry))
        {
            return i;
        }
    }
    return 0;
}

MI_S32 MI_RGN_HAL_CalOsdBufInitPara(mi_rgn_BufInitParam_t *pstInitParam, MI_RGN_PixelFormat_e ePixelFmt, MI_RGN_Size_t *pstSize)
{
    MI_U32 u32Stride = 0;

    CamOsMemset(pstInitParam, 0, sizeof(mi_rgn_BufInitParam_t));
    pstInitParam->u32InitVal = g_u32ColorKeyMask;
    switch (ePixelFmt)
    {
        case E_MI_RGN_PIXEL_FORMAT_ARGB1555:
        case E_MI_RGN_PIXEL_FORMAT_ARGB4444:
        case E_MI_RGN_PIXEL_FORMAT_RGB565:
            u32Stride = MI_RGN_ALIGN_UP(pstSize->u32Width * 2, MI_RGN_HAL_GOP_PITCH_ALIGN);
            break;
        case E_MI_RGN_PIXEL_FORMAT_I2:
            u32Stride = MI_RGN_ALIGN_UP(pstSize->u32Width / 4, MI_RGN_HAL_GOP_PITCH_ALIGN);
            break;
        case E_MI_RGN_PIXEL_FORMAT_I4:
            u32Stride = MI_RGN_ALIGN_UP(pstSize->u32Width / 2, MI_RGN_HAL_GOP_PITCH_ALIGN);
            break;
        case E_MI_RGN_PIXEL_FORMAT_I8:
            u32Stride = MI_RGN_ALIGN_UP(pstSize->u32Width, MI_RGN_HAL_GOP_PITCH_ALIGN);
            break;
        case E_MI_RGN_PIXEL_FORMAT_ARGB8888:
            u32Stride = MI_RGN_ALIGN_UP(pstSize->u32Width * 4, MI_RGN_HAL_GOP_PITCH_ALIGN);
            break;
        default:
            MI_SYS_PROC_BugOn(274);
            break;
    }
    pstInitParam->stSize = *pstSize;
    pstInitParam->u32Stride = u32Stride;
    MI_RGN_CONVERT_BUF_FORMAT(ePixelFmt, pstInitParam->eFmt);
    return MI_SUCCESS;
}

MI_S32 MI_RGN_HAL_Active(void *pHalIns)
{
    return MI_RGN_HAL_API->fpActive(pHalIns) ? MI_ERR_RGN_BUSY : MI_SUCCESS;
}

MI_S32 MI_RGN_HAL_Deactive(void *pHalIns)
{
    return MI_RGN_HAL_API->fpDeactive(pHalIns) ? MI_ERR_RGN_BUSY : MI_SUCCESS;
}

MI_S32 MI_RGN_HAL_SetResolution(MI_RGN_Size_t *pstScreenSize, void *pHalIns)
{
    MHAL_RGN_ResolutionConfig_t stMhalResolutionCfg;

    stMhalResolutionCfg.u32Width = pstScreenSize->u32Width;
    stMhalResolutionCfg.u32Height = pstScreenSize->u32Height;
    MI_RGN_HAL_API->fpSetResolution(pHalIns, &stMhalResolutionCfg);
    return MI_SUCCESS;
}

MI_S32 MI_RGN_HAL_Reset(void *pHalIns)
{
    MI_RGN_HAL_API->fpReset(pHalIns);
    return MI_SUCCESS;
}

MI_S32 MI_RGN_HAL_Process(MHAL_CMDQ_CmdqInterface_t *pstCmdqIntf, MHAL_RGN_CmdBuf_t *pstCmdBuf, void *pHalIns)
{
    MI_S32 s32Ret;
    MHAL_RGN_CmdqConfig_t stMhalCmdqCfg;

    stMhalCmdqCfg.pstCmdqInf = pstCmdqIntf;
    stMhalCmdqCfg.pstCmdBuf = pstCmdBuf;
    MI_RGN_HAL_API->fpSetCmdq(pHalIns, &stMhalCmdqCfg);
    s32Ret = MI_RGN_HAL_API->fpProcess(pHalIns);
    if (s32Ret == -1)
    {
        MI_SYS_PROC_BugOn(365);
    }
    return s32Ret;
}

MI_S32 MI_RGN_HAL_GopSetPalette(void *pPalette, MI_U32 u32Num, void *pHalIns)
{
    MHAL_RGN_GopPaletteTblConfig_t stMhalGopPaletteTblCfg;

    stMhalGopPaletteTblCfg.u32EntryNum = u32Num;
    stMhalGopPaletteTblCfg.pstEntry = pPalette;
    MI_RGN_HAL_API->fpGopSetPaletteTbl(pHalIns, &stMhalGopPaletteTblCfg);
    return MI_SUCCESS;
}

static void _MI_RGN_HAL_ConfigGopGwinAlpha(MI_U32 u32GwinId, MI_RGN_OsdAlphaAttr_t *pstOsdAlphaAttr, void *pHalIns)
{
    MHAL_RGN_GopGwinAlphaConfig_t stMhalGwinAlphaCfg;
    MHAL_RGN_GopGwinArgb1555AlphaConfig_t stMhalGwinArgb1555Alphacfg;

    CamOsMemset(&stMhalGwinAlphaCfg, 0, sizeof(stMhalGwinAlphaCfg));
    stMhalGwinAlphaCfg.u32GwinId = u32GwinId;
    switch (pstOsdAlphaAttr->eAlphaMode)
    {
        case E_MI_RGN_PIXEL_ALPHA:
            stMhalGwinAlphaCfg.eAlphaType = E_MHAL_GOP_GWIN_ALPHA_PIXEL;
            MI_RGN_HAL_API->fpGopGwinSetAlphaType(pHalIns, &stMhalGwinAlphaCfg);
            CamOsMemset(&stMhalGwinArgb1555Alphacfg, 0, sizeof(stMhalGwinArgb1555Alphacfg));
            stMhalGwinArgb1555Alphacfg.u32GwinId = u32GwinId;
            stMhalGwinArgb1555Alphacfg.eAlphaType = E_MHAL_GOP_GWIN_ARGB1555_ALPHA0;
            stMhalGwinArgb1555Alphacfg.u8AlphaVal = pstOsdAlphaAttr->stAlphaPara.stArgb1555Alpha.u8BgAlpha;
            MI_RGN_HAL_API->fpGopSetArgb1555AlphaVal(pHalIns, &stMhalGwinArgb1555Alphacfg);
            stMhalGwinArgb1555Alphacfg.eAlphaType = E_MHAL_GOP_GWIN_ARGB1555_ALPHA1;
            stMhalGwinArgb1555Alphacfg.u8AlphaVal = pstOsdAlphaAttr->stAlphaPara.stArgb1555Alpha.u8FgAlpha;
            MI_RGN_HAL_API->fpGopSetArgb1555AlphaVal(pHalIns, &stMhalGwinArgb1555Alphacfg);
            break;
        case E_MI_RGN_CONSTANT_ALPHA:
            stMhalGwinAlphaCfg.eAlphaType = E_MHAL_GOP_GWIN_ALPHA_CONSTANT;
            stMhalGwinAlphaCfg.u8ConstAlphaVal = pstOsdAlphaAttr->stAlphaPara.u8ConstantAlpha;
            MI_RGN_HAL_API->fpGopGwinSetAlphaType(pHalIns, &stMhalGwinAlphaCfg);
            break;
        default:
            MI_SYS_PROC_BugOn(413);
            break;
    }
}

static void _MI_RGN_HAL_ConfigGopGwinAddr(MI_U32 u32GwinId, MHAL_RGN_WindowConfig_t *pstCanvasRect, MHAL_RGN_WindowConfig_t *pstCalRect,
                                          mi_rgn_BufInfo_t *pstBufInfo, void *pHalIns)
{
    MI_U32 u32Bits;
    MI_U32 u32BitsGap;
    MI_U32 u32PixelGap;
    MI_U32 u32YOffsetBytes;
    MS_PHYADDR phyCalAddr;
    MHAL_RGN_GopGwinBufferConfig_t stMhalGwinBufferCfg;

    MI_BUG_ON(442, pstCalRect->u32X < pstCanvasRect->u32X);
    MI_BUG_ON(443, pstCalRect->u32Y < pstCanvasRect->u32Y);
    u32YOffsetBytes = pstBufInfo->u32Stride * (pstCalRect->u32Y - pstCanvasRect->u32Y);
    _MI_RGN_HAL_BufFmtBitsPerPixel(&u32Bits, pstCalRect->u32X - pstCanvasRect->u32X, pstBufInfo->eFmt);
    phyCalAddr = MI_RGN_ALIGN_DOWN(pstBufInfo->phyAddr + (u32YOffsetBytes + u32Bits / 8), MI_RGN_HAL_GWIN_ADDR_ALIGN);
    u32BitsGap = u32Bits - (phyCalAddr - (pstBufInfo->phyAddr + u32YOffsetBytes)) * 8;
    MI_RGN_HAL_BIT_TO_PIXEL(448, pstBufInfo->eFmt, u32BitsGap, u32PixelGap);
    CamOsMemset(&stMhalGwinBufferCfg, 0, sizeof(stMhalGwinBufferCfg));
    stMhalGwinBufferCfg.u32GwinId = u32GwinId;
    stMhalGwinBufferCfg.phyAddr = phyCalAddr;
    stMhalGwinBufferCfg.u16Xoffset = u32PixelGap;
    MI_RGN_HAL_API->fpGopGwinSetBuffer(pHalIns, &stMhalGwinBufferCfg);
}

MI_S32 MI_RGN_HAL_SetGopColorKey(mi_rgn_BufFmt_e eFmt, MS_BOOL bEn, MS_U32 u32ColorKeyVal, void *pGopHalIns)
{
    MI_U8 u8R = 0;
    MI_U8 u8G = 0;
    MI_U8 u8B = 0;
    MHAL_RGN_GopColorKeyConfig_t stMhalColorKeyCfg;

    switch (eFmt)
    {
        case E_MI_RGN_BUF_FMT_ARGB1555:
            u8R = (u32ColorKeyVal >> 10) & 0x1f;
            u8R = (u8R << 3) | (u8R >> 2);
            u8G = (u32ColorKeyVal >> 5) & 0x1f;
            u8G = (u8G << 3) | (u8G >> 2);
            u8B = u32ColorKeyVal & 0x1f;
            u8B = (u8B << 3) | (u8B >> 2);
            break;
        case E_MI_RGN_BUF_FMT_ARGB4444:
            u8R = (u32ColorKeyVal >> 8) & 0xf;
            u8R = (u8R << 4) | u8R;
            u8G = u32ColorKeyVal & 0xf0;
            u8G = u8G | (u8G >> 4);
            u8B = u32ColorKeyVal & 0xf;
            u8B = (u8B << 4) | u8B;
            break;
        case E_MI_RGN_BUF_FMT_ARGB8888:
            u8R = (u32ColorKeyVal >> 16) & 0xff;
            u8G = (u32ColorKeyVal >> 8) & 0xff;
            u8B = u32ColorKeyVal & 0xff;
            break;
        case E_MI_RGN_BUF_FMT_RGB565:
            u8R = (u32ColorKeyVal >> 11) & 0x1f;
            u8R = (u8R << 3) | (u8R >> 2);
            u8G = (u32ColorKeyVal >> 5) & 0x3f;
            u8G = (u8G << 2) | (u8G >> 4);
            u8B = u32ColorKeyVal & 0x1f;
            u8B = (u8B << 3) | (u8B >> 2);
            break;
        case E_MI_RGN_BUF_FMT_2BPP:
        case E_MI_RGN_BUF_FMT_4BPP:
        case E_MI_RGN_BUF_FMT_8BPP:
            u8R = u32ColorKeyVal;
            u8G = u32ColorKeyVal;
            u8B = u32ColorKeyVal;
            break;
        default:
            MI_SYS_PROC_BugOn(511);
            break;
    }
    CamOsMemset(&stMhalColorKeyCfg, 0, sizeof(stMhalColorKeyCfg));
    stMhalColorKeyCfg.bEn = bEn;
    stMhalColorKeyCfg.u8R = u8R;
    stMhalColorKeyCfg.u8G = u8G;
    stMhalColorKeyCfg.u8B = u8B;
    MI_RGN_HAL_API->fpGopSetColorKey(pGopHalIns, &stMhalColorKeyCfg);
    return MI_SUCCESS;
}

static MI_S32 _MI_RGN_HAL_CaculateOverlapRect(const MHAL_RGN_WindowConfig_t *pstRectA, const MHAL_RGN_WindowConfig_t *pstRectB,
                                              MHAL_RGN_WindowConfig_t *pstRectC)
{
    CamOsMemset(pstRectC, 0, sizeof(MHAL_RGN_WindowConfig_t));
    if (pstRectA->u32X > pstRectB->u32X + pstRectB->u32Width || pstRectB->u32X > pstRectA->u32X + pstRectA->u32Width
        || pstRectA->u32Y > pstRectB->u32Y + pstRectB->u32Height || pstRectB->u32Y > pstRectA->u32Y + pstRectA->u32Height)
    {
        return MI_SUCCESS;
    }
    pstRectC->u32X = MI_RGN_MAX(pstRectA->u32X, pstRectB->u32X);
    pstRectC->u32Y = MI_RGN_MAX(pstRectA->u32Y, pstRectB->u32Y);
    pstRectC->u32Width = ((MI_S32)(pstRectA->u32X + pstRectA->u32Width) > (MI_S32)(pstRectB->u32X + pstRectB->u32Width) ? (pstRectB->u32X + pstRectB->u32Width) : (pstRectA->u32X + pstRectA->u32Width)) - pstRectC->u32X;
    pstRectC->u32Width = MI_RGN_MAX((MI_S32)pstRectC->u32Width, 0);
    pstRectC->u32Height = ((MI_S32)(pstRectA->u32Y + pstRectA->u32Height) > (MI_S32)(pstRectB->u32Y + pstRectB->u32Height) ? (pstRectB->u32Y + pstRectB->u32Height) : (pstRectA->u32Y + pstRectA->u32Height)) - pstRectC->u32Y;
    pstRectC->u32Height = MI_RGN_MAX((MI_S32)pstRectC->u32Height, 0);
    return MI_SUCCESS;
}

MI_S32 MI_RGN_HAL_ConfigGopGwin(MI_U32 u32GwinId, MI_RGN_HAL_GwinInfo_t *pstGwinInfo, mi_rgn_ProcessCmdInfo_t *pstCmdInfo, void *pHalIns)
{
    MI_RGN_HAL_FrontBufInfo_t *pstFrontBufInfo = &pstGwinInfo->stFront;
    MHAL_RGN_WindowConfig_t stMhalSrcWinCfg;
    MHAL_RGN_WindowConfig_t stMhalDstWinCfg;
    MHAL_RGN_WindowConfig_t stMhalCalWinCfg;
    MHAL_RGN_GopGwinPixelFmtConfig_t stMhalGwinPixelFmtCfg;
    MHAL_RGN_GopGwinWinConfig_t stMhalGwinWinCfg;
    MHAL_RGN_GopGwinOnOffConfig_t stMhalGwinOnOffCfg;
    MHAL_RGN_GopGwinPaletteIdxConfig_t stMhalGwinPaletteIdxCfg;
    MHAL_RGN_GopPixelFormat_e eMhalPixelFmt;

    stMhalSrcWinCfg.u32Width = pstCmdInfo->stChnPortAttr.stScreenSize.u32Width;
    stMhalSrcWinCfg.u32Height = pstCmdInfo->stChnPortAttr.stScreenSize.u32Height;
    stMhalSrcWinCfg.u32X = 0;
    stMhalSrcWinCfg.u32Y = 0;
    stMhalDstWinCfg.u32Width = pstCmdInfo->stChnPortAttr.stWindowSize.u32Width;
    stMhalDstWinCfg.u32Height = pstCmdInfo->stChnPortAttr.stWindowSize.u32Height;
    stMhalDstWinCfg.u32X = pstCmdInfo->stChnPortAttr.stWindowPoint.s32X;
    stMhalDstWinCfg.u32Y = pstCmdInfo->stChnPortAttr.stWindowPoint.s32Y;
    _MI_RGN_HAL_CaculateOverlapRect(&stMhalSrcWinCfg, &stMhalDstWinCfg, &stMhalCalWinCfg);
    stMhalSrcWinCfg = stMhalCalWinCfg;
    if (pstFrontBufInfo->bShow && !MI_RGN_SYS_CheckBufInfoEmpty(&pstFrontBufInfo->stBufInfo) && !pstGwinInfo->bOff)
    {
        MS_U32 u32WidthCheck;

        stMhalDstWinCfg.u32X = pstFrontBufInfo->stPoint.s32X;
        stMhalDstWinCfg.u32Y = pstFrontBufInfo->stPoint.s32Y;
        stMhalDstWinCfg.u32Width = pstFrontBufInfo->stBufInfo.stSize.u32Width;
        stMhalDstWinCfg.u32Height = pstFrontBufInfo->stBufInfo.stSize.u32Height;
        _MI_RGN_HAL_CaculateOverlapRect(&stMhalSrcWinCfg, &stMhalDstWinCfg, &stMhalCalWinCfg);
        u32WidthCheck = stMhalCalWinCfg.u32Width / 2 * 2;
        if (stMhalCalWinCfg.u32Width == 0 || stMhalCalWinCfg.u32Height == 0 || u32WidthCheck == 0)
        {
            return MI_ERR_RGN_NOBUF;
        }
        _MI_RGN_HAL_MapBuffmtToMhal(&eMhalPixelFmt, pstFrontBufInfo->stBufInfo.eFmt);
        MI_BUG_ON(597, eMhalPixelFmt == E_MHAL_GOP_PIXEL_FORMAT_MAX);
        _MI_RGN_HAL_ConfigGopGwinAlpha(u32GwinId, &pstFrontBufInfo->stOsdAlphaAttr, pHalIns);
        CamOsMemset(&stMhalGwinPixelFmtCfg, 0, sizeof(stMhalGwinPixelFmtCfg));
        stMhalGwinPixelFmtCfg.u32GwinId = u32GwinId;
        stMhalGwinPixelFmtCfg.ePixelFormat = eMhalPixelFmt;
        MI_RGN_HAL_API->fpGopGwinSetPixelFormat(pHalIns, &stMhalGwinPixelFmtCfg);
        CamOsMemset(&stMhalGwinWinCfg, 0, sizeof(stMhalGwinWinCfg));
        stMhalGwinWinCfg.u32GwinId = u32GwinId;
        stMhalGwinWinCfg.u32Stride = pstFrontBufInfo->stBufInfo.u32Stride;
        stMhalGwinWinCfg.stWinCfg = stMhalCalWinCfg;
        stMhalGwinWinCfg.stWinCfg.u32X = stMhalCalWinCfg.u32X - stMhalSrcWinCfg.u32X;
        stMhalGwinWinCfg.stWinCfg.u32Y = stMhalCalWinCfg.u32Y - stMhalSrcWinCfg.u32Y;
        stMhalGwinWinCfg.stDestWinCfg = stMhalCalWinCfg;
        stMhalGwinWinCfg.stDestWinCfg.u32X = stMhalCalWinCfg.u32X - stMhalSrcWinCfg.u32X;
        stMhalGwinWinCfg.stDestWinCfg.u32Y = stMhalCalWinCfg.u32Y - stMhalSrcWinCfg.u32Y;
        MI_RGN_HAL_API->fpGopGwinSetWindow(pHalIns, &stMhalGwinWinCfg);
        _MI_RGN_HAL_ConfigGopGwinAddr(u32GwinId, &stMhalDstWinCfg, &stMhalCalWinCfg, &pstFrontBufInfo->stBufInfo, pHalIns);
        CamOsMemset(&stMhalGwinOnOffCfg, 0, sizeof(stMhalGwinOnOffCfg));
        stMhalGwinOnOffCfg.u32GwinId = u32GwinId;
        stMhalGwinOnOffCfg.bEn = TRUE;
        MI_RGN_HAL_API->fpGopGwinSetOnOff(pHalIns, &stMhalGwinOnOffCfg);
        CamOsMemset(&stMhalGwinPaletteIdxCfg, 0, sizeof(stMhalGwinPaletteIdxCfg));
        if (pstFrontBufInfo->stBufInfo.eFmt == E_MI_RGN_BUF_FMT_2BPP || pstFrontBufInfo->stBufInfo.eFmt == E_MI_RGN_BUF_FMT_4BPP)
        {
            stMhalGwinPaletteIdxCfg.u8PaletteIdx = pstFrontBufInfo->u8PaletteIdx;
        }
        stMhalGwinPaletteIdxCfg.u32GwinId = u32GwinId;
        MI_RGN_HAL_API->fpGopGwinSetPaletteIndex(pHalIns, &stMhalGwinPaletteIdxCfg);
        return MI_SUCCESS;
    }
    return MI_ERR_RGN_NOBUF;
}

MI_S32 MI_RGN_HAL_SetGopEncMode(mi_rgn_ProcessCmdInfo_t *pstCmdInfo, void *pHalIns)
{
    MHAL_RGN_GopEncFormatConfig_t stMhalEncMdCfg;

    if (pstCmdInfo->stChnPortAttr.enType != E_MI_RGN_SRC_TYPE_VENC && pstCmdInfo->stChnPortAttr.enType != E_MI_RGN_SRC_TYPE_JPE)
    {
        return MI_SUCCESS;
    }
    CamOsMemset(&stMhalEncMdCfg, 0, sizeof(stMhalEncMdCfg));
    switch (pstCmdInfo->stChnPortAttr.enGopEncMode)
    {
        case E_MI_GOP_ENC_MD_VENC_H265:
            stMhalEncMdCfg.eEncMode = E_MHAL_GOP_ENC_MD_VENC_H265;
            break;
        case E_MI_GOP_ENC_MD_VENC_H264:
            stMhalEncMdCfg.eEncMode = E_MHAL_GOP_ENC_MD_VENC_H264;
            break;
        case E_MI_GOP_ENC_MD_VENC_AV1:
            stMhalEncMdCfg.eEncMode = E_MHAL_GOP_ENC_MD_VENC_AV1;
            break;
        case E_MI_GOP_ENC_MD_JPE_420:
            stMhalEncMdCfg.eEncMode = E_MHAL_GOP_ENC_MD_JPE_420;
            break;
        case E_MI_GOP_ENC_MD_JPE_422:
            stMhalEncMdCfg.eEncMode = E_MHAL_GOP_ENC_MD_JPE_422;
            break;
        default:
            DBG_ERR(641, "Err format!!\n");
            stMhalEncMdCfg.eEncMode = E_MHAL_GOP_ENC_MD_MAX;
            break;
    }
    MI_RGN_HAL_API->fpGopSetEncMode(pHalIns, &stMhalEncMdCfg);
    return MI_SUCCESS;
}

MI_S32 MI_RGN_HAL_SetGopBaseWin(MI_RGN_Size_t *pstScreenSize, void *pHalIns)
{
    MHAL_RGN_GopStretchWinConfig_t stMhalStretchWinCfg;

    stMhalStretchWinCfg.stDestWinCfg.u32X = 0;
    stMhalStretchWinCfg.stSrcWinCfg.u32X = 0;
    stMhalStretchWinCfg.stDestWinCfg.u32Width = pstScreenSize->u32Width;
    stMhalStretchWinCfg.stSrcWinCfg.u32Width = pstScreenSize->u32Width;
    stMhalStretchWinCfg.stDestWinCfg.u32Y = 0;
    stMhalStretchWinCfg.stSrcWinCfg.u32Y = 0;
    stMhalStretchWinCfg.stDestWinCfg.u32Height = pstScreenSize->u32Height;
    stMhalStretchWinCfg.stSrcWinCfg.u32Height = pstScreenSize->u32Height;
    MI_RGN_HAL_API->fpGopSetBaseWindow(pHalIns, &stMhalStretchWinCfg);
    return MI_SUCCESS;
}

MI_S32 MI_RGN_HAL_DisableGopGwin(MI_U32 u32GwinIdStart, MI_U32 u32GwinCnt, void *pHalIns)
{
    MHAL_RGN_GopGwinOnOffConfig_t stMhalGwinOnOffCfg;
    MI_U32 u32GwinId;

    for (u32GwinId = u32GwinIdStart; u32GwinId < u32GwinCnt; u32GwinId++)
    {
        CamOsMemset(&stMhalGwinOnOffCfg, 0, sizeof(stMhalGwinOnOffCfg));
        stMhalGwinOnOffCfg.u32GwinId = u32GwinId;
        stMhalGwinOnOffCfg.bEn = FALSE;
        MI_RGN_HAL_API->fpGopGwinSetOnOff(pHalIns, &stMhalGwinOnOffCfg);
    }
    return MI_SUCCESS;
}

MI_S32 MI_RGN_HAL_ConfigMffWin(MHAL_RGN_MffWindowConfig_t *pstWinInfo, void *pHalIns)
{
    return MI_RGN_HAL_API->fpMffSetWindow(pHalIns, pstWinInfo);
}

MI_S32 MI_RGN_HAL_DisableMffWin(MI_U16 u16WinIdStart, MI_U16 u16WinCnt, MI_U8 u8GroupId, void *pHalIns)
{
    MI_U16 u16WinId;
    MHAL_RGN_MffWindowConfig_t stMhalWinCfg;

    CamOsMemset(&stMhalWinCfg, 0, sizeof(stMhalWinCfg));
    for (u16WinId = u16WinIdStart; u16WinId < u16WinCnt; u16WinId++)
    {
        stMhalWinCfg.u16WinId = u16WinId;
        stMhalWinCfg.bEn = FALSE;
        stMhalWinCfg.u8GroupId = u8GroupId;
        MI_RGN_HAL_API->fpMffSetWindow(pHalIns, &stMhalWinCfg);
    }
    return MI_SUCCESS;
}

MI_S32 MI_RGN_HAL_SetMffPalette(MI_RGN_HAL_YUVPaletteEntry_t *pstYUVPalette, MI_U16 u16Num, MI_U8 u8GroupId, void *pHalIns)
{
    MI_U16 u16ColorIdx;
    MHAL_RGN_MffPaletteConfig_t stMhalPaletteCfg;

    for (u16ColorIdx = 0; u16ColorIdx < u16Num; u16ColorIdx++)
    {
        stMhalPaletteCfg.u8Idx = u16ColorIdx;
        stMhalPaletteCfg.u8GroupId = u8GroupId;
        stMhalPaletteCfg.stEntry = pstYUVPalette[u16ColorIdx].stEntry;
        MI_RGN_HAL_API->fpMffSetPalette(pHalIns, &stMhalPaletteCfg);
    }
    return MI_SUCCESS;
}

MI_S32 MI_RGN_HAL_SetMffInputResolution(MI_RGN_Size_t *pstInputSize, void *pHalIns)
{
    MHAL_RGN_ResolutionConfig_t stMhalInputResCfg;

    stMhalInputResCfg.u32Width = pstInputSize->u32Width;
    stMhalInputResCfg.u32Height = pstInputSize->u32Height;
    MI_RGN_HAL_API->fpMffSetInputResolution(pHalIns, &stMhalInputResCfg);
    return MI_SUCCESS;
}

MI_S32 MI_RGN_HAL_DisableMff(MI_U8 u8GroupNum, void *pHalIns)
{
    MI_U32 u8GroupId;

    for (u8GroupId = 0; u8GroupId < u8GroupNum; u8GroupId++)
    {
        MI_RGN_HAL_API->fpMffDisableAllWindow(pHalIns, u8GroupId);
    }
    return MI_SUCCESS;
}

MI_BOOL MI_RGN_HAL_CheckInstanceExist(MHAL_RGN_TargetType_e eMhalTargetType, MHAL_RGN_DevType_e eMhalDevType)
{
    MI_U32 u32GroupId;

    switch (eMhalDevType)
    {
        case E_MHAL_RGN_DEV_TYPE_GOP:
            if (g_stMhalChipCapOps.fpGetGopGwinCnt)
            {
                return g_stMhalChipCapOps.fpGetGopGwinCnt(eMhalTargetType) ? TRUE : FALSE;
            }
            break;
        case E_MHAL_RGN_DEV_TYPE_MFF:
            if (g_stMhalChipCapOps.fpGetMffGroupNum)
            {
                for (u32GroupId = 0; u32GroupId < g_stMhalChipCapOps.fpGetMffGroupNum(eMhalTargetType); u32GroupId++)
                {
                    if (g_stMhalChipCapOps.fpGetMffWinCnt(eMhalTargetType, u32GroupId))
                    {
                        return TRUE;
                    }
                }
            }
            break;
        case E_MHAL_RGN_DEV_TYPE_CI:
            if (g_stMhalChipCapOps.fpIsSupportColorInvert)
            {
                return g_stMhalChipCapOps.fpIsSupportColorInvert(eMhalTargetType) ? TRUE : FALSE;
            }
            break;
        default:
            break;
    }
    return FALSE;
}

MI_BOOL MI_RGN_HAL_CheckAnyInstanceExist(mi_rgn_ProcessSourceType_e eType)
{
    MHAL_RGN_TargetType_e eMhalTargetType = E_MHAL_RGN_TARGET_TYPE_MAX;
    MHAL_RGN_DevType_e eMhalDevType;
    MI_BOOL bExist = FALSE;

    _MI_RGN_HAL_MapGoptypeToMhal(&eMhalTargetType, eType);
    for (eMhalDevType = E_MHAL_RGN_DEV_TYPE_GOP; eMhalDevType < E_MHAL_RGN_DEV_TYPE_MAX; eMhalDevType++)
    {
        bExist |= MI_RGN_HAL_CheckInstanceExist(eMhalTargetType, eMhalDevType);
    }
    return bExist;
}

MI_S32 MI_RGN_HAL_GetStrongInstance(mi_rgn_ProcessSourceType_e eProcessSrcType, MI_U32 u32Id, MHAL_RGN_DevType_e eMhalDevType, void **ppIns)
{
    MI_RGN_HAL_InsListData_t *pos;
    MI_S32 s32Ret;
    MHAL_RGN_TargetType_e eMhalTargetType;
    MHAL_RGN_DevAttr_t stMhalDevAttr;
    void *pHalIns = NULL;

    if (eMhalDevType >= E_MHAL_RGN_DEV_TYPE_MAX)
    {
        return MI_ERR_RGN_ILLEGAL_PARAM;
    }
    _MI_RGN_HAL_MapGoptypeToMhal(&eMhalTargetType, eProcessSrcType);
    CamOsRwsemDownRead(&g_astHalInsMap[eProcessSrcType].stHalInsHeadDataSem);
    CAM_OS_LIST_FOR_EACH_ENTRY(pos, &g_astHalInsMap[eProcessSrcType].stHalInsList, stHalInsList)
    {
        if (pos->u32Id != u32Id)
        {
            continue;
        }
        if (pos->astInsData[eMhalDevType].pHalIns)
        {
            *ppIns = pos->astInsData[eMhalDevType].pHalIns;
            pos->astInsData[eMhalDevType].u32InsRef++;
            CamOsRwsemUpRead(&g_astHalInsMap[eProcessSrcType].stHalInsHeadDataSem);
            return MI_SUCCESS;
        }
        break;
    }
    CamOsRwsemUpRead(&g_astHalInsMap[eProcessSrcType].stHalInsHeadDataSem);
    CamOsRwsemDownWrite(&g_astHalInsMap[eProcessSrcType].stHalInsHeadDataSem);
    CAM_OS_LIST_FOR_EACH_ENTRY(pos, &g_astHalInsMap[eProcessSrcType].stHalInsList, stHalInsList)
    {
        if (pos->u32Id != u32Id)
        {
            continue;
        }
        if (pos->astInsData[eMhalDevType].pHalIns)
        {
            *ppIns = pos->astInsData[eMhalDevType].pHalIns;
            pos->astInsData[eMhalDevType].u32InsRef++;
            CamOsRwsemUpWrite(&g_astHalInsMap[eProcessSrcType].stHalInsHeadDataSem);
            return MI_SUCCESS;
        }
        break;
    }
    stMhalDevAttr.eDevType = eMhalDevType;
    stMhalDevAttr.eTargetType = eMhalTargetType;
    stMhalDevAttr.u32Id = u32Id;
    s32Ret = MI_RGN_HAL_API->fpCreate(&stMhalDevAttr, &pHalIns);
    if (s32Ret == MI_SUCCESS)
    {
        s32Ret = MI_RGN_HAL_API->fpActive(pHalIns);
        if (s32Ret)
        {
            DBG_WRN(929, "Active %d type %d id %d failed, This path conflict with other, Please check flow !!!\n", eMhalDevType, eProcessSrcType,
                    u32Id);
            MI_RGN_HAL_API->fpDestory(pHalIns);
            CamOsRwsemUpWrite(&g_astHalInsMap[eProcessSrcType].stHalInsHeadDataSem);
            return MI_ERR_RGN_BUSY;
        }
        if (&pos->stHalInsList == &g_astHalInsMap[eProcessSrcType].stHalInsList)
        {
            pos = CamOsMemAlloc(sizeof(MI_RGN_HAL_InsListData_t));
            MI_BUG_ON(939, !pos);
            CamOsMemset(pos, 0, sizeof(MI_RGN_HAL_InsListData_t));
            CAM_OS_LIST_ADD_TAIL(&pos->stHalInsList, &g_astHalInsMap[eProcessSrcType].stHalInsList);
            pos->u32Id = u32Id;
        }
        pos->astInsData[eMhalDevType].u32InsRef++;
        pos->astInsData[eMhalDevType].pHalIns = pHalIns;
        *ppIns = pHalIns;
        DBG_INFO(947, "Create %s ins %px type %d id %d\n", MI_RGN_HAL_DEV_NAME(eMhalDevType), pos->astInsData[eMhalDevType].pHalIns,
                 eProcessSrcType, u32Id);
    }
    CamOsRwsemUpWrite(&g_astHalInsMap[eProcessSrcType].stHalInsHeadDataSem);
    return s32Ret;
}

MI_S32 MI_RGN_HAL_GetWeakInstance(mi_rgn_ProcessSourceType_e eProcessSrcType, MI_U32 u32Id, MHAL_RGN_DevType_e eMhalDevType, void **ppIns)
{
    MI_RGN_HAL_InsListData_t *pos;
    MI_RGN_HAL_InsListData_t *posN;

    CamOsRwsemDownRead(&g_astHalInsMap[eProcessSrcType].stHalInsHeadDataSem);
    CAM_OS_LIST_FOR_EACH_ENTRY_SAFE(pos, posN, &g_astHalInsMap[eProcessSrcType].stHalInsList, stHalInsList)
    {
        if (pos->u32Id != u32Id)
        {
            continue;
        }
        if (pos->astInsData[eMhalDevType].pHalIns)
        {
            *ppIns = pos->astInsData[eMhalDevType].pHalIns;
            CamOsRwsemUpRead(&g_astHalInsMap[eProcessSrcType].stHalInsHeadDataSem);
            return MI_SUCCESS;
        }
        CamOsRwsemUpRead(&g_astHalInsMap[eProcessSrcType].stHalInsHeadDataSem);
        *ppIns = NULL;
        return MI_ERR_RGN_BUSY;
    }
    CamOsRwsemUpRead(&g_astHalInsMap[eProcessSrcType].stHalInsHeadDataSem);
    *ppIns = NULL;
    return MI_ERR_RGN_BUSY;
}

MI_S32 MI_RGN_HAL_WeakenInstance(mi_rgn_ProcessSourceType_e eProcessSrcType, MI_U32 u32Id, MHAL_RGN_DevType_e eMhalDevType)
{
    MI_RGN_HAL_InsListData_t *pos;
    MI_RGN_HAL_InsListData_t *posN;
    MHAL_RGN_DevType_e eDevTypeInx;

    if (eMhalDevType >= E_MHAL_RGN_DEV_TYPE_MAX)
    {
        return MI_ERR_RGN_ILLEGAL_PARAM;
    }
    CamOsRwsemDownWrite(&g_astHalInsMap[eProcessSrcType].stHalInsHeadDataSem);
    CAM_OS_LIST_FOR_EACH_ENTRY_SAFE(pos, posN, &g_astHalInsMap[eProcessSrcType].stHalInsList, stHalInsList)
    {
        if (pos->u32Id != u32Id)
        {
            continue;
        }
        if (!pos->astInsData[eMhalDevType].pHalIns)
        {
            break;
        }
        if (pos->astInsData[eMhalDevType].u32InsRef && --pos->astInsData[eMhalDevType].u32InsRef == 0)
        {
            DBG_INFO(1013, "Destroy %s ins %px type %d id %d\n", MI_RGN_HAL_DEV_NAME(eMhalDevType),
                     pos->astInsData[eMhalDevType].pHalIns, eProcessSrcType, u32Id);
            MI_RGN_HAL_Deactive(pos->astInsData[eMhalDevType].pHalIns);
            MI_RGN_HAL_API->fpDestory(pos->astInsData[eMhalDevType].pHalIns);
            pos->astInsData[eMhalDevType].pHalIns = NULL;
            for (eDevTypeInx = 0; eDevTypeInx < E_MHAL_RGN_DEV_TYPE_MAX; eDevTypeInx++)
            {
                if (pos->astInsData[eDevTypeInx].pHalIns)
                {
                    break;
                }
            }
            if (eDevTypeInx == E_MHAL_RGN_DEV_TYPE_MAX)
            {
                CAM_OS_LIST_DEL(&pos->stHalInsList);
                CamOsMemRelease(pos);
            }
        }
        CamOsRwsemUpWrite(&g_astHalInsMap[eProcessSrcType].stHalInsHeadDataSem);
        return MI_SUCCESS;
    }
    CamOsRwsemUpWrite(&g_astHalInsMap[eProcessSrcType].stHalInsHeadDataSem);
    return MI_ERR_RGN_BUSY;
}

MI_S32 MI_RGN_HAL_Suspend(mi_rgn_ProcessSourceType_e enType, MI_U32 u32Id)
{
    void *pIns = NULL;
    MHAL_RGN_DevType_e eDevType;

    for (eDevType = E_MHAL_RGN_DEV_TYPE_GOP; eDevType < E_MHAL_RGN_DEV_TYPE_MAX; eDevType++)
    {
        MI_RGN_HAL_GetWeakInstance(enType, u32Id, eDevType, &pIns);
        if (pIns)
        {
            MI_RGN_HAL_API->fpActive(pIns);
            MI_RGN_HAL_API->fpSuspend(pIns);
            MI_RGN_HAL_API->fpDeactive(pIns);
        }
    }
    return MI_SUCCESS;
}

MI_S32 MI_RGN_HAL_Resume(mi_rgn_ProcessSourceType_e enType, MI_U32 u32Id)
{
    void *pIns = NULL;
    MHAL_RGN_DevType_e eDevType;

    for (eDevType = E_MHAL_RGN_DEV_TYPE_GOP; eDevType < E_MHAL_RGN_DEV_TYPE_MAX; eDevType++)
    {
        MI_RGN_HAL_GetWeakInstance(enType, u32Id, eDevType, &pIns);
        if (pIns)
        {
            MI_RGN_HAL_API->fpActive(pIns);
            MI_RGN_HAL_API->fpResume(pIns);
            MI_RGN_HAL_API->fpDeactive(pIns);
        }
    }
    return MI_SUCCESS;
}

MI_S32 MI_RGN_HAL_SetEnv(void)
{
    MI_U8 u8Idx;

    CamOsMemset(g_astHalInsMap, 0, sizeof(g_astHalInsMap));
    for (u8Idx = 0; u8Idx < E_MI_RGN_SRC_TYPE_MAX; u8Idx++)
    {
        CAM_OS_INIT_LIST_HEAD(&g_astHalInsMap[u8Idx].stHalInsList);
        CamOsRwsemInit(&g_astHalInsMap[u8Idx].stHalInsHeadDataSem);
    }
    MI_RGN_HAL_API->fpGetChipCapOps(&g_stMhalChipCapOps);
    return MI_SUCCESS;
}

void MI_RGN_HAL_Rmmod(void)
{
    MI_U8 i;

    for (i = 0; i < E_MI_RGN_SRC_TYPE_MAX; i++)
    {
        CamOsRwsemDeinit(&g_astHalInsMap[i].stHalInsHeadDataSem);
    }
}
