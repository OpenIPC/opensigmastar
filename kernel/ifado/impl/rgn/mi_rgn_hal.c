#include "mi_rgn_hal.h"
#include "../../interface/include/rgn/mhal_rgn_internal.h"
#include "../../interface/include/rgn/mi_rgn_datatype_internal.h"
#include "../../interface/include/sys/mi_sys_internal.h"
#include "cam_os_util_list.h"
#include "cam_os_wrapper.h"
#include "hal_common/mhal_rgn_datatype.h"
#include "mi_common_datatype.h"
#include "mi_rgn_datatype.h"
#include "mi_rgn_local.h"
#include "mi_rgn_sys.h"

#define MI_RGN_HAL_API ((MHAL_RGN_InternalApis_t *)MHAL_RGN_GetInternalApis())
#define MI_RGN_HAL_GWIN_ADDR_ALIGN 16

#define MI_RGN_HAL_COLOR_U(color) ((color)&0xff)
#define MI_RGN_HAL_COLOR_Y(color) (((color) >> 8) & 0xff)
#define MI_RGN_HAL_COLOR_V(color) (((color) >> 16) & 0xff)

#define MI_RGN_HAL_IS_SAME_COLOR(entry, color)                                                                     \
    ((entry).u8U == MI_RGN_HAL_COLOR_U(color) && (entry).u8Y == MI_RGN_HAL_COLOR_Y(color)                          \
     && (entry).u8V == MI_RGN_HAL_COLOR_V(color))

#define MI_RGN_HAL_DEV_NAME(type)                    \
    ((type) == E_MHAL_RGN_DEV_TYPE_GOP   ? "gop"     \
     : (type) == E_MHAL_RGN_DEV_TYPE_MFF ? "mff"     \
     : (type) == E_MHAL_RGN_DEV_TYPE_CI  ? "color invert" \
                                         : "")

#define MI_RGN_HAL_PIXEL_TO_BIT(line, fmt, pixel, bit) \
    do                                                 \
    {                                                  \
        switch (fmt)                                   \
        {                                              \
            case E_MI_RGN_BUF_FMT_ARGB1555:            \
            case E_MI_RGN_BUF_FMT_ARGB4444:            \
            case E_MI_RGN_BUF_FMT_RGB565:              \
                bit = (pixel)*16;                      \
                break;                                 \
            case E_MI_RGN_BUF_FMT_2BPP:                \
                bit = (pixel)*2;                       \
                break;                                 \
            case E_MI_RGN_BUF_FMT_4BPP:                \
                bit = (pixel)*4;                       \
                break;                                 \
            case E_MI_RGN_BUF_FMT_8BPP:                \
                bit = (pixel)*8;                       \
                break;                                 \
            case E_MI_RGN_BUF_FMT_ARGB8888:            \
                bit = (pixel)*32;                      \
                break;                                 \
            default:                                   \
                bit = 0;                               \
                DBG_ERR(line, "Err format!!\n");       \
                MI_SYS_Proc_BugOn(line);               \
                break;                                 \
        }                                              \
    } while (0)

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
                DBG_ERR(line, "Err format!!\n");       \
                MI_SYS_Proc_BugOn(line);               \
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
    MI_RGN_HAL_YUVPaletteEntry_t *pstYUVPalette = pPalette;
    MI_S16 s16FreeIdx = u8PaletteNum;
    MI_U8 i;

    if (!u8PaletteNum)
    {
        return MI_SUCCESS;
    }
    for (i = 0; i < u8PaletteNum; i++)
    {
        if (!pstYUVPalette[i].u32RefCnt)
        {
            s16FreeIdx = i;
        }
        else if (MI_RGN_HAL_IS_SAME_COLOR(pstYUVPalette[i].stEntry, u32Color))
        {
            pstYUVPalette[i].u32RefCnt++;
            return MI_SUCCESS;
        }
    }
    if (s16FreeIdx >= u8PaletteNum)
    {
        return MI_ERR_RGN_ILLEGAL_PARAM;
    }
    pstYUVPalette[s16FreeIdx].stEntry.u8Y = MI_RGN_HAL_COLOR_Y(u32Color);
    pstYUVPalette[s16FreeIdx].stEntry.u8U = MI_RGN_HAL_COLOR_U(u32Color);
    pstYUVPalette[s16FreeIdx].stEntry.u8V = MI_RGN_HAL_COLOR_V(u32Color);
    pstYUVPalette[s16FreeIdx].u32RefCnt++;
    return MI_SUCCESS;
}

MI_S32 MI_RGN_HAL_DecColorRef(void *pPalette, MI_U8 u8PaletteNum, MI_U32 u32Color)
{
    MI_RGN_HAL_YUVPaletteEntry_t *pstYUVPalette = pPalette;
    MI_U8 i;

    if (!u8PaletteNum)
    {
        return MI_SUCCESS;
    }
    for (i = 0; i < u8PaletteNum; i++)
    {
        if (MI_RGN_HAL_IS_SAME_COLOR(pstYUVPalette[i].stEntry, u32Color) && pstYUVPalette[i].u32RefCnt)
        {
            pstYUVPalette[i].u32RefCnt--;
            return MI_SUCCESS;
        }
    }
    return MI_ERR_RGN_EXIST;
}

MI_U8 MI_RGN_HAL_GetColorIndex(void *pPalette, MI_U8 u8PaletteNum, MI_U32 u32Color)
{
    MI_RGN_HAL_YUVPaletteEntry_t *pstYUVPalette = pPalette;
    MI_U8 i;

    for (i = 0; i < u8PaletteNum; i++)
    {
        if (pstYUVPalette[i].u32RefCnt && MI_RGN_HAL_IS_SAME_COLOR(pstYUVPalette[i].stEntry, u32Color))
        {
            return i;
        }
    }
    return 0;
}

MI_S32 MI_RGN_HAL_CalOsdBufInitPara(mi_rgn_BufInitParam_t *pstInitParam, MI_RGN_PixelFormat_e ePixelFmt, MI_RGN_Size_t *pstSize)
{
    MI_U32 u32PitchAlign;
    MI_U32 u32Stride;

    if (!g_stMhalChipCapOps.fpGetGopPitchAlign)
    {
        return MI_ERR_RGN_NOT_SUPPORT;
    }
    CamOsMemset(pstInitParam, 0, sizeof(mi_rgn_BufInitParam_t));
    pstInitParam->u32InitVal = g_u32ColorKeyMask;
    u32PitchAlign = g_stMhalChipCapOps.fpGetGopPitchAlign();
    switch (ePixelFmt)
    {
        case E_MI_RGN_PIXEL_FORMAT_I2:
            u32Stride = (pstSize->u32Width / 4 + u32PitchAlign - 1) / u32PitchAlign * u32PitchAlign;
            break;
        case E_MI_RGN_PIXEL_FORMAT_I4:
            u32Stride = (pstSize->u32Width / 2 + u32PitchAlign - 1) / u32PitchAlign * u32PitchAlign;
            break;
        case E_MI_RGN_PIXEL_FORMAT_I8:
            u32Stride = (pstSize->u32Width + u32PitchAlign - 1) / u32PitchAlign * u32PitchAlign;
            break;
        case E_MI_RGN_PIXEL_FORMAT_ARGB1555:
        case E_MI_RGN_PIXEL_FORMAT_ARGB4444:
        case E_MI_RGN_PIXEL_FORMAT_RGB565:
            u32Stride = (pstSize->u32Width * 2 + u32PitchAlign - 1) / u32PitchAlign * u32PitchAlign;
            break;
        case E_MI_RGN_PIXEL_FORMAT_ARGB8888:
            u32Stride = (pstSize->u32Width * 4 + u32PitchAlign - 1) / u32PitchAlign * u32PitchAlign;
            break;
        default:
            u32Stride = 0;
            MI_SYS_Proc_BugOn(0x142);
            break;
    }
    pstInitParam->stSize = *pstSize;
    pstInitParam->u32Stride = u32Stride;
    MI_RGN_CONVERT_BUF_FORMAT(ePixelFmt, pstInitParam->eFmt);
    return MI_SUCCESS;
}

void MI_RGN_HAL_CalCoverMapBufInitPara(mi_rgn_BufInitParam_t *pstInitParam, MI_RGN_Size_t *pstSize, MHAL_RGN_MffMapBlockSize_e eMhalMffMapBlkSize)
{
    MI_U32 u32BlkSize;

    CamOsMemset(pstInitParam, 0, sizeof(mi_rgn_BufInitParam_t));
    switch (eMhalMffMapBlkSize)
    {
        case E_MHAL_RGN_MFF_MAP_BLOCK_SIZE_1:
            u32BlkSize = 1;
            break;
        case E_MHAL_RGN_MFF_MAP_BLOCK_SIZE_2:
            u32BlkSize = 2;
            break;
        case E_MHAL_RGN_MFF_MAP_BLOCK_SIZE_4:
            u32BlkSize = 4;
            break;
        case E_MHAL_RGN_MFF_MAP_BLOCK_SIZE_8:
            u32BlkSize = 8;
            break;
        default:
            u32BlkSize = 1;
            DBG_ERR(0x15e, "Illegal block size.\n");
            break;
    }
    pstInitParam->stSize.u32Width = (pstSize->u32Width + u32BlkSize - 1) / u32BlkSize * u32BlkSize / u32BlkSize;
    pstInitParam->stSize.u32Height = pstSize->u32Height / u32BlkSize;
    pstInitParam->eFmt = E_MI_RGN_BUF_FMT_1BPP;
    pstInitParam->u32Stride = ((pstInitParam->stSize.u32Width + 7) / 8 + g_stMhalChipCapOps.fpGetMffMapPitchAlign() - 1)
                              / g_stMhalChipCapOps.fpGetMffMapPitchAlign() * g_stMhalChipCapOps.fpGetMffMapPitchAlign();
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
    MHAL_RGN_ResolutionConfig_t stResolutionCfg;

    stResolutionCfg.u32Width = pstScreenSize->u32Width;
    stResolutionCfg.u32Height = pstScreenSize->u32Height;
    MI_RGN_HAL_API->fpSetResolution(pHalIns, &stResolutionCfg);
    return MI_SUCCESS;
}

MI_S32 MI_RGN_HAL_Reset(void *pHalIns)
{
    MI_RGN_HAL_API->fpReset(pHalIns);
    return MI_SUCCESS;
}

MI_S32 MI_RGN_HAL_Process(MHAL_CMDQ_CmdqInterface_t *pstCmdqIntf, void *pHalIns)
{
    MHAL_RGN_CmdqConfig_t stCmdqCfg;

    stCmdqCfg.pstCmdqInf = pstCmdqIntf;
    MI_RGN_HAL_API->fpSetCmdq(pHalIns, &stCmdqCfg);
    if (MI_RGN_HAL_API->fpProcess(pHalIns))
    {
        MI_SYS_Proc_BugOn(0x199);
    }
    return MI_SUCCESS;
}

MI_S32 MI_RGN_HAL_GopSetPalette(void *pPalette, MI_U32 u32Num, void *pHalIns)
{
    MHAL_RGN_GopPaletteTblConfig_t stPaletteTblCfg;

    stPaletteTblCfg.u32EntryNum = u32Num;
    stPaletteTblCfg.pstEntry = pPalette;
    MI_RGN_HAL_API->fpGopSetPaletteTbl(pHalIns, &stPaletteTblCfg);
    return MI_SUCCESS;
}

static void _MI_RGN_HAL_ConfigGopGwinAlpha(MI_U32 u32GwinId, MI_RGN_OsdAlphaAttr_t *pstOsdAlphaAttr, void *pHalIns)
{
    MHAL_RGN_GopGwinAlphaConfig_t stAlphaCfg;
    MHAL_RGN_GopGwinArgb1555AlphaConfig_t stArgb1555AlphaCfg;

    CamOsMemset(&stAlphaCfg, 0, sizeof(stAlphaCfg));
    stAlphaCfg.u32GwinId = u32GwinId;
    switch (pstOsdAlphaAttr->eAlphaMode)
    {
        case E_MI_RGN_PIXEL_ALPHA:
            stAlphaCfg.eAlphaType = E_MHAL_GOP_GWIN_ALPHA_PIXEL;
            MI_RGN_HAL_API->fpGopGwinSetAlphaType(pHalIns, &stAlphaCfg);
            CamOsMemset(&stArgb1555AlphaCfg, 0, sizeof(stArgb1555AlphaCfg));
            stArgb1555AlphaCfg.u32GwinId = u32GwinId;
            stArgb1555AlphaCfg.eAlphaType = 0;
            stArgb1555AlphaCfg.u8AlphaVal = pstOsdAlphaAttr->stAlphaPara.stArgb1555Alpha.u8BgAlpha;
            MI_RGN_HAL_API->fpGopSetArgb1555AlphaVal(pHalIns, &stArgb1555AlphaCfg);
            stArgb1555AlphaCfg.eAlphaType = 1;
            stArgb1555AlphaCfg.u8AlphaVal = pstOsdAlphaAttr->stAlphaPara.stArgb1555Alpha.u8FgAlpha;
            MI_RGN_HAL_API->fpGopSetArgb1555AlphaVal(pHalIns, &stArgb1555AlphaCfg);
            break;
        case E_MI_RGN_CONSTANT_ALPHA:
            stAlphaCfg.eAlphaType = E_MHAL_GOP_GWIN_ALPHA_CONSTANT;
            stAlphaCfg.u8ConstAlphaVal = pstOsdAlphaAttr->stAlphaPara.u8ConstantAlpha;
            MI_RGN_HAL_API->fpGopGwinSetAlphaType(pHalIns, &stAlphaCfg);
            break;
        default:
            MI_SYS_Proc_BugOn(0x1c9);
            break;
    }
}

static void _MI_RGN_HAL_ConfigGopGwinAddr(MI_U32 u32GwinId, MHAL_RGN_WindowConfig_t *pstCanvasRect, MHAL_RGN_WindowConfig_t *pstCalRect,
                                          mi_rgn_BufInfo_t *pstBufInfo, void *pHalIns)
{
    MHAL_RGN_GopGwinBufferConfig_t stBufferCfg;
    MI_U32 u32LineOffset;
    MI_U32 u32Bit;
    MI_U16 u16Xoffset;
    MI_PHY phyAddr;

    if (pstCalRect->u32X < pstCanvasRect->u32X)
    {
        MI_SYS_Proc_BugOn(0x1e6);
    }
    if (pstCalRect->u32Y < pstCanvasRect->u32Y)
    {
        MI_SYS_Proc_BugOn(0x1e7);
    }
    u32LineOffset = pstBufInfo->u32Stride * (pstCalRect->u32Y - pstCanvasRect->u32Y);
    MI_RGN_HAL_PIXEL_TO_BIT(0x1e9, pstBufInfo->eFmt, pstCalRect->u32X - pstCanvasRect->u32X, u32Bit);
    phyAddr = (pstBufInfo->phyAddr + (u32LineOffset + u32Bit / 8)) & ~(MI_PHY)(MI_RGN_HAL_GWIN_ADDR_ALIGN - 1);
    u32Bit -= (MI_U32)(phyAddr - (pstBufInfo->phyAddr + u32LineOffset)) * 8;
    MI_RGN_HAL_BIT_TO_PIXEL(0x1ec, pstBufInfo->eFmt, u32Bit, u16Xoffset);
    CamOsMemset(&stBufferCfg, 0, sizeof(stBufferCfg));
    stBufferCfg.u32GwinId = u32GwinId;
    stBufferCfg.u16Xoffset = u16Xoffset;
    stBufferCfg.phyAddr = phyAddr;
    MI_RGN_HAL_API->fpGopGwinSetBuffer(pHalIns, &stBufferCfg);
}

MI_S32 MI_RGN_HAL_SetGopColorKey(mi_rgn_BufFmt_e eFmt, MS_BOOL bEn, MS_U32 u32ColorKeyVal, void *pGopHalIns)
{
    MHAL_RGN_GopColorKeyConfig_t stColorKeyCfg;
    MI_U8 u8R;
    MI_U8 u8G;
    MI_U8 u8B;

    switch (eFmt)
    {
        case E_MI_RGN_BUF_FMT_ARGB1555:
            u8R = (((u32ColorKeyVal >> 10) & 0x1f) << 3) | ((u32ColorKeyVal >> 12) & 0x7);
            u8G = (((u32ColorKeyVal >> 5) & 0x1f) << 3) | ((u32ColorKeyVal >> 7) & 0x7);
            u8B = ((u32ColorKeyVal & 0x1f) << 3) | ((u32ColorKeyVal >> 2) & 0x7);
            break;
        case E_MI_RGN_BUF_FMT_ARGB4444:
            u8R = (((u32ColorKeyVal >> 8) & 0xf) << 4) | ((u32ColorKeyVal >> 8) & 0xf);
            u8G = (((u32ColorKeyVal >> 4) & 0xf) << 4) | ((u32ColorKeyVal >> 4) & 0xf);
            u8B = ((u32ColorKeyVal & 0xf) << 4) | (u32ColorKeyVal & 0xf);
            break;
        case E_MI_RGN_BUF_FMT_ARGB8888:
            u8R = (u32ColorKeyVal >> 16) & 0xff;
            u8G = (u32ColorKeyVal >> 8) & 0xff;
            u8B = u32ColorKeyVal & 0xff;
            break;
        case E_MI_RGN_BUF_FMT_RGB565:
            u8R = (((u32ColorKeyVal >> 11) & 0x1f) << 3) | ((u32ColorKeyVal >> 13) & 0x7);
            u8G = (((u32ColorKeyVal >> 5) & 0x3f) << 2) | ((u32ColorKeyVal >> 9) & 0x3);
            u8B = ((u32ColorKeyVal & 0x1f) << 3) | ((u32ColorKeyVal >> 2) & 0x7);
            break;
        case E_MI_RGN_BUF_FMT_2BPP:
        case E_MI_RGN_BUF_FMT_4BPP:
        case E_MI_RGN_BUF_FMT_8BPP:
            u8R = u32ColorKeyVal;
            u8G = u32ColorKeyVal;
            u8B = u32ColorKeyVal;
            break;
        default:
            u8R = 0;
            u8G = 0;
            u8B = 0;
            MI_SYS_Proc_BugOn(0x22b);
            break;
    }
    CamOsMemset(&stColorKeyCfg, 0, sizeof(stColorKeyCfg));
    stColorKeyCfg.bEn = bEn;
    stColorKeyCfg.u8R = u8R;
    stColorKeyCfg.u8G = u8G;
    stColorKeyCfg.u8B = u8B;
    MI_RGN_HAL_API->fpGopSetColorKey(pGopHalIns, &stColorKeyCfg);
    return MI_SUCCESS;
}

static MI_S32 _MI_RGN_HAL_CaculateOverlapRect(const MHAL_RGN_WindowConfig_t *pstRectA, const MHAL_RGN_WindowConfig_t *pstRectB,
                                              MHAL_RGN_WindowConfig_t *pstRectC)
{
    MI_S32 s32Width;
    MI_S32 s32Height;

    CamOsMemset(pstRectC, 0, sizeof(MHAL_RGN_WindowConfig_t));
    if (pstRectA->u32X > pstRectB->u32X + pstRectB->u32Width || pstRectB->u32X > pstRectA->u32X + pstRectA->u32Width
        || pstRectA->u32Y > pstRectB->u32Y + pstRectB->u32Height || pstRectB->u32Y > pstRectA->u32Y + pstRectA->u32Height)
    {
        return MI_SUCCESS;
    }
    pstRectC->u32X = MI_RGN_MAX(pstRectA->u32X, pstRectB->u32X);
    pstRectC->u32Y = MI_RGN_MAX(pstRectA->u32Y, pstRectB->u32Y);
    s32Width = MI_RGN_MIN((MI_S32)(pstRectA->u32X + pstRectA->u32Width), (MI_S32)(pstRectB->u32X + pstRectB->u32Width)) - pstRectC->u32X;
    pstRectC->u32Width = MI_RGN_MAX(s32Width, 0);
    s32Height = MI_RGN_MIN((MI_S32)(pstRectA->u32Y + pstRectA->u32Height), (MI_S32)(pstRectB->u32Y + pstRectB->u32Height)) - pstRectC->u32Y;
    pstRectC->u32Height = MI_RGN_MAX(s32Height, 0);
    return MI_SUCCESS;
}

MI_S32 MI_RGN_HAL_ConfigGopGwin(MI_U32 u32GwinId, MI_RGN_HAL_GwinInfo_t *pstGwinInfo, mi_rgn_ProcessCmdInfo_t *pstCmdInfo, void *pHalIns)
{
    MHAL_RGN_WindowConfig_t stScreenRect;
    MHAL_RGN_WindowConfig_t stCanvasRect;
    MHAL_RGN_WindowConfig_t stCalRect;
    MHAL_RGN_GopGwinPixelFmtConfig_t stPixelFmtCfg;
    MHAL_RGN_GopGwinWinConfig_t stWinCfg;
    MHAL_RGN_GopGwinOnOffConfig_t stOnOffCfg;
    MHAL_RGN_GopGwinPaletteIdxConfig_t stPltIdxCfg;
    MHAL_RGN_GopPixelFormat_e eMhalPixelFmt;

    stScreenRect.u32X = 0;
    stScreenRect.u32Y = 0;
    stScreenRect.u32Width = pstCmdInfo->stChnPortAttr.stScreenSize.u32Width;
    stScreenRect.u32Height = pstCmdInfo->stChnPortAttr.stScreenSize.u32Height;
    stCanvasRect.u32X = pstCmdInfo->stChnPortAttr.stWindowPoint.u32X;
    stCanvasRect.u32Y = pstCmdInfo->stChnPortAttr.stWindowPoint.u32Y;
    stCanvasRect.u32Width = pstCmdInfo->stChnPortAttr.stWindowSize.u32Width;
    stCanvasRect.u32Height = pstCmdInfo->stChnPortAttr.stWindowSize.u32Height;
    _MI_RGN_HAL_CaculateOverlapRect(&stScreenRect, &stCanvasRect, &stCalRect);
    stScreenRect = stCalRect;
    if (!pstGwinInfo->stFront.bShow || MI_RGN_SYS_CheckBufInfoEmpty(&pstGwinInfo->stFront.stBufInfo) || pstGwinInfo->bOff)
    {
        return MI_ERR_RGN_NOBUF;
    }
    stCanvasRect.u32X = pstGwinInfo->stFront.stPoint.u32X;
    stCanvasRect.u32Y = pstGwinInfo->stFront.stPoint.u32Y;
    stCanvasRect.u32Width = pstGwinInfo->stFront.stBufInfo.stSize.u32Width;
    stCanvasRect.u32Height = pstGwinInfo->stFront.stBufInfo.stSize.u32Height;
    _MI_RGN_HAL_CaculateOverlapRect(&stScreenRect, &stCanvasRect, &stCalRect);
    if (!stCalRect.u32Width || !stCalRect.u32Height || (stCalRect.u32Width / 2 * 2) == 0)
    {
        return MI_ERR_RGN_NOBUF;
    }
    switch (pstGwinInfo->stFront.stBufInfo.eFmt)
    {
        case E_MI_RGN_BUF_FMT_ARGB1555:
            eMhalPixelFmt = E_MHAL_GOP_PIXEL_FORMAT_ARGB1555;
            break;
        case E_MI_RGN_BUF_FMT_ARGB4444:
            eMhalPixelFmt = E_MHAL_GOP_PIXEL_FORMAT_ARGB4444;
            break;
        case E_MI_RGN_BUF_FMT_2BPP:
            eMhalPixelFmt = E_MHAL_GOP_PIXEL_FORMAT_I2;
            break;
        case E_MI_RGN_BUF_FMT_4BPP:
            eMhalPixelFmt = E_MHAL_GOP_PIXEL_FORMAT_I4;
            break;
        case E_MI_RGN_BUF_FMT_8BPP:
            eMhalPixelFmt = E_MHAL_GOP_PIXEL_FORMAT_I8;
            break;
        case E_MI_RGN_BUF_FMT_RGB565:
            eMhalPixelFmt = E_MHAL_GOP_PIXEL_FORMAT_RGB565;
            break;
        case E_MI_RGN_BUF_FMT_ARGB8888:
            eMhalPixelFmt = E_MHAL_GOP_PIXEL_FORMAT_ARGB8888;
            break;
        default:
            eMhalPixelFmt = E_MHAL_GOP_PIXEL_FORMAT_MAX;
            MI_SYS_Proc_BugOn(0x281);
            break;
    }
    _MI_RGN_HAL_ConfigGopGwinAlpha(u32GwinId, &pstGwinInfo->stFront.stOsdAlphaAttr, pHalIns);
    CamOsMemset(&stPixelFmtCfg, 0, sizeof(stPixelFmtCfg));
    stPixelFmtCfg.u32GwinId = u32GwinId;
    stPixelFmtCfg.ePixelFormat = eMhalPixelFmt;
    MI_RGN_HAL_API->fpGopGwinSetPixelFormat(pHalIns, &stPixelFmtCfg);
    CamOsMemset(&stWinCfg, 0, sizeof(stWinCfg));
    stWinCfg.u32GwinId = u32GwinId;
    stWinCfg.u32Stride = pstGwinInfo->stFront.stBufInfo.u32Stride;
    stWinCfg.stWinCfg = stCalRect;
    stWinCfg.stWinCfg.u32X -= stScreenRect.u32X;
    stWinCfg.stWinCfg.u32Y -= stScreenRect.u32Y;
    MI_RGN_HAL_API->fpGopGwinSetWindow(pHalIns, &stWinCfg);
    _MI_RGN_HAL_ConfigGopGwinAddr(u32GwinId, &stCanvasRect, &stCalRect, &pstGwinInfo->stFront.stBufInfo, pHalIns);
    CamOsMemset(&stOnOffCfg, 0, sizeof(stOnOffCfg));
    stOnOffCfg.u32GwinId = u32GwinId;
    stOnOffCfg.bEn = TRUE;
    MI_RGN_HAL_API->fpGopGwinSetOnOff(pHalIns, &stOnOffCfg);
    CamOsMemset(&stPltIdxCfg, 0, sizeof(stPltIdxCfg));
    stPltIdxCfg.u32GwinId = u32GwinId;
    if (pstGwinInfo->stFront.stBufInfo.eFmt == E_MI_RGN_BUF_FMT_2BPP || pstGwinInfo->stFront.stBufInfo.eFmt == E_MI_RGN_BUF_FMT_4BPP)
    {
        stPltIdxCfg.u8PaletteIdx = pstGwinInfo->stFront.u8PaletteIdx;
    }
    MI_RGN_HAL_API->fpGopGwinSetPaletteIndex(pHalIns, &stPltIdxCfg);
    return MI_SUCCESS;
}

MI_S32 MI_RGN_HAL_SetGopEncMode(mi_rgn_ProcessCmdInfo_t *pstCmdInfo, void *pHalIns)
{
    MHAL_RGN_GopEncFormatConfig_t stEncFmtCfg;

    if (pstCmdInfo->stChnPortAttr.enType != E_MI_RGN_SRC_TYPE_VENC && pstCmdInfo->stChnPortAttr.enType != E_MI_RGN_SRC_TYPE_JPE)
    {
        return MI_SUCCESS;
    }
    CamOsMemset(&stEncFmtCfg, 0, sizeof(stEncFmtCfg));
    switch (pstCmdInfo->stChnPortAttr.enGopEncMode)
    {
        case E_MI_GOP_ENC_MD_VENC_H265:
            stEncFmtCfg.eEncMode = E_MHAL_GOP_ENC_MD_VENC_H265;
            break;
        case E_MI_GOP_ENC_MD_VENC_H264:
            stEncFmtCfg.eEncMode = E_MHAL_GOP_ENC_MD_VENC_H264;
            break;
        case E_MI_GOP_ENC_MD_VENC_AV1:
            stEncFmtCfg.eEncMode = E_MHAL_GOP_ENC_MD_VENC_AV1;
            break;
        case E_MI_GOP_ENC_MD_JPE_420:
            stEncFmtCfg.eEncMode = E_MHAL_GOP_ENC_MD_JPE_420;
            break;
        case E_MI_GOP_ENC_MD_JPE_422:
            stEncFmtCfg.eEncMode = E_MHAL_GOP_ENC_MD_JPE_422;
            break;
        default:
            stEncFmtCfg.eEncMode = E_MHAL_GOP_ENC_MD_MAX;
            DBG_ERR(0x2aa, "Err format!!\n");
            break;
    }
    MI_RGN_HAL_API->fpGopSetEncMode(pHalIns, &stEncFmtCfg);
    return MI_SUCCESS;
}

MI_S32 MI_RGN_HAL_SetGopBaseWin(MI_RGN_Size_t *pstScreenSize, void *pHalIns)
{
    MHAL_RGN_GopStretchWinConfig_t stStretchWinCfg;

    stStretchWinCfg.stDestWinCfg.u32X = 0;
    stStretchWinCfg.stSrcWinCfg.u32X = 0;
    stStretchWinCfg.stDestWinCfg.u32Width = pstScreenSize->u32Width;
    stStretchWinCfg.stSrcWinCfg.u32Width = pstScreenSize->u32Width;
    stStretchWinCfg.stDestWinCfg.u32Y = 0;
    stStretchWinCfg.stSrcWinCfg.u32Y = 0;
    stStretchWinCfg.stDestWinCfg.u32Height = pstScreenSize->u32Height;
    stStretchWinCfg.stSrcWinCfg.u32Height = pstScreenSize->u32Height;
    MI_RGN_HAL_API->fpGopSetBaseWindow(pHalIns, &stStretchWinCfg);
    return MI_SUCCESS;
}

MI_S32 MI_RGN_HAL_DisableGopGwin(MI_U32 u32GwinIdStart, MI_U32 u32GwinCnt, void *pHalIns)
{
    MHAL_RGN_GopGwinOnOffConfig_t stOnOffCfg;
    MI_U32 i;

    for (i = u32GwinIdStart; i < u32GwinCnt; i++)
    {
        CamOsMemset(&stOnOffCfg, 0, sizeof(stOnOffCfg));
        stOnOffCfg.u32GwinId = i;
        stOnOffCfg.bEn = FALSE;
        MI_RGN_HAL_API->fpGopGwinSetOnOff(pHalIns, &stOnOffCfg);
    }
    return MI_SUCCESS;
}

static inline void _MI_RGN_HAL_ConvertWinCfg(MHAL_RGN_MffWindowConfig_t *pstWinCfg, MI_RGN_HAL_MffWinInfo_t *pstWinInfo)
{
    pstWinCfg->eAreaType = pstWinInfo->eAreaType;
    if (pstWinInfo->eAreaType == E_MHAL_RGN_AREA_TYPE_LINE)
    {
        pstWinCfg->stWinLineCfg.u32Width = pstWinInfo->stLine.u32Width;
        pstWinCfg->stWinLineCfg.stPointFrom.s16X = pstWinInfo->stLine.stPointFrom.u32X;
        pstWinCfg->stWinLineCfg.stPointFrom.s16Y = pstWinInfo->stLine.stPointFrom.u32Y;
        pstWinCfg->stWinLineCfg.stPointTo.s16X = pstWinInfo->stLine.stPointTo.u32X;
        pstWinCfg->stWinLineCfg.stPointTo.s16Y = pstWinInfo->stLine.stPointTo.u32Y;
    }
    else
    {
        pstWinCfg->stWinCfg.u32X = pstWinInfo->stRect.s32X;
        pstWinCfg->stWinCfg.u32Y = pstWinInfo->stRect.s32Y;
        pstWinCfg->stWinCfg.u32Width = pstWinInfo->stRect.u32Width;
        pstWinCfg->stWinCfg.u32Height = pstWinInfo->stRect.u32Height;
    }
}

MI_S32 MI_RGN_HAL_ConfigMffCoverWin(MI_U32 u32WinId, MHAL_RGN_TargetType_e eMhalTargetType, MI_U32 u32GroupId, MI_RGN_HAL_MffWinInfo_t *pstWinInfo,
                                    void *pHalIns)
{
    MHAL_RGN_MffWindowConfig_t stWinCfg = {0};
    MHAL_RGN_MffColorConfig_t stColorCfg = {0};
    MHAL_RGN_MffOnOffConfig_t stOnOffCfg;

    stWinCfg.u32WinId = u32WinId;
    stWinCfg.u32GroupId = u32GroupId;
    stWinCfg.eMffType = E_MHAL_RGN_MFF_TYPE_COVER;
    _MI_RGN_HAL_ConvertWinCfg(&stWinCfg, pstWinInfo);
    MI_RGN_HAL_API->fpMffSetWindow(pHalIns, &stWinCfg);
    stColorCfg.u32WinId = u32WinId;
    stColorCfg.u32GroupId = u32GroupId;
    if (g_stMhalChipCapOps.fpIsSupportMffColorMode(eMhalTargetType, u32GroupId, E_MHAL_RGN_MFF_COLOR_MODE_PALETTE))
    {
        stColorCfg.eColorMode = E_MHAL_RGN_MFF_COLOR_MODE_PALETTE;
        stColorCfg.u8PaletteIdx = pstWinInfo->u8ColorIdx;
    }
    else
    {
        stColorCfg.eColorMode = E_MHAL_RGN_MFF_COLOR_MODE_YUV;
        stColorCfg.u32Color = pstWinInfo->u32Color;
    }
    MI_RGN_HAL_API->fpMffSetColor(pHalIns, &stColorCfg);
    stOnOffCfg.u32WinId = u32WinId;
    stOnOffCfg.u32GroupId = u32GroupId;
    stOnOffCfg.bEn = TRUE;
    MI_RGN_HAL_API->fpMffSetOnOff(pHalIns, &stOnOffCfg);
    return MI_SUCCESS;
}

MI_S32 MI_RGN_HAL_DisableMffWin(MI_U32 u32WinIdStart, MI_U32 u32WinCnt, MI_U32 u32GroupId, void *pHalIns)
{
    MHAL_RGN_MffOnOffConfig_t stOnOffCfg;
    MI_U32 i;

    for (i = u32WinIdStart; i < u32WinCnt; i++)
    {
        CamOsMemset(&stOnOffCfg, 0, sizeof(stOnOffCfg));
        stOnOffCfg.u32WinId = i;
        stOnOffCfg.u32GroupId = u32GroupId;
        stOnOffCfg.bEn = FALSE;
        MI_RGN_HAL_API->fpMffSetOnOff(pHalIns, &stOnOffCfg);
    }
    return MI_SUCCESS;
}

MI_S32 MI_RGN_HAL_SetMffCmdBuf(MI_PHY phyAddr, MI_VIRT virtAddr, void *pHalIns)
{
    MHAL_RGN_BufferConfig_t stBufferCfg = {
        .phyAddr = phyAddr,
        .pAddr = (void *)virtAddr,
    };

    MI_RGN_HAL_API->fpMffSetWindowBuffer(pHalIns, &stBufferCfg);
    return MI_SUCCESS;
}

MI_S32 MI_RGN_HAL_SetMffPalette(MI_RGN_HAL_YUVPaletteEntry_t *pstYUVPalette, MI_U8 u8Num, MI_U32 u32GroupId, void *pHalIns)
{
    MHAL_RGN_MffPaletteConfig_t stPaletteCfg;
    MI_U8 i;

    for (i = 0; i < u8Num; i++)
    {
        stPaletteCfg.u8Idx = i;
        stPaletteCfg.u32GroupId = u32GroupId;
        stPaletteCfg.stEntry = pstYUVPalette[i].stEntry;
        MI_RGN_HAL_API->fpMffSetPalette(pHalIns, &stPaletteCfg);
    }
    return MI_SUCCESS;
}

MI_S32 MI_RGN_HAL_SetMffCoverMap(MI_BOOL bEn, MHAL_RGN_MffMapBlockSize_e eBlockSize, MI_PHY phyAddr, void *pHalIns)
{
    MHAL_RGN_MffMapConfig_t stMapCfg = {
        .phyAddr = phyAddr,
        .eBlockSize = eBlockSize,
        .bEn = bEn,
    };

    MI_RGN_HAL_API->fpMffCoverSetMap(pHalIns, &stMapCfg);
    return MI_SUCCESS;
}

MI_S32 MI_RGN_HAL_SetMffInputResolution(MI_RGN_Size_t *pstInputSize, void *pHalIns)
{
    MHAL_RGN_ResolutionConfig_t stResolutionCfg;

    stResolutionCfg.u32Width = pstInputSize->u32Width;
    stResolutionCfg.u32Height = pstInputSize->u32Height;
    MI_RGN_HAL_API->fpMffSetInputResolution(pHalIns, &stResolutionCfg);
    return MI_SUCCESS;
}

MI_S32 MI_RGN_HAL_DisableMff(MHAL_RGN_TargetType_e eMhalTargetType, void *pHalIns)
{
    MI_U32 u32GroupNum = g_stMhalChipCapOps.fpGetMffGroupNum(eMhalTargetType);
    MI_U32 i;

    MI_RGN_HAL_SetMffCmdBuf(0, 0, pHalIns);
    MI_RGN_HAL_SetMffCoverMap(FALSE, E_MHAL_RGN_MFF_MAP_BLOCK_SIZE_1, 0, pHalIns);
    for (i = 0; i < u32GroupNum; i++)
    {
        MI_RGN_HAL_DisableMffWin(0, g_stMhalChipCapOps.fpGetMffWinCnt(eMhalTargetType, i), i, pHalIns);
    }
    return MI_SUCCESS;
}

MI_S32 MI_RGN_HAL_ConfigMffFrameWin(MI_U32 u32WinId, MHAL_RGN_TargetType_e eMhalTargetType, MI_U32 u32GroupId, MI_RGN_HAL_MffWinInfo_t *pstWinInfo,
                                    void *pHalIns)
{
    MHAL_RGN_MffWindowConfig_t stWinCfg;
    MHAL_RGN_MffColorConfig_t stColorCfg;
    MHAL_RGN_MffBorderConfig_t stBorderCfg;
    MHAL_RGN_MffOnOffConfig_t stOnOffCfg;

    stWinCfg.u32WinId = u32WinId;
    stWinCfg.u32GroupId = u32GroupId;
    stWinCfg.eMffType = E_MHAL_RGN_MFF_TYPE_FRAME;
    _MI_RGN_HAL_ConvertWinCfg(&stWinCfg, pstWinInfo);
    MI_RGN_HAL_API->fpMffSetWindow(pHalIns, &stWinCfg);
    stColorCfg.u32WinId = u32WinId;
    stColorCfg.u32GroupId = u32GroupId;
    if (g_stMhalChipCapOps.fpIsSupportMffColorMode(eMhalTargetType, u32GroupId, E_MHAL_RGN_MFF_COLOR_MODE_PALETTE))
    {
        stColorCfg.eColorMode = E_MHAL_RGN_MFF_COLOR_MODE_PALETTE;
        stColorCfg.u8PaletteIdx = pstWinInfo->u8ColorIdx;
    }
    else
    {
        stColorCfg.eColorMode = E_MHAL_RGN_MFF_COLOR_MODE_YUV;
        stColorCfg.u32Color = pstWinInfo->u32Color;
    }
    MI_RGN_HAL_API->fpMffSetColor(pHalIns, &stColorCfg);
    stBorderCfg.u32WinId = u32WinId;
    stBorderCfg.u32GroupId = u32GroupId;
    stBorderCfg.u32Size = pstWinInfo->u32Thickness;
    MI_RGN_HAL_API->fpMffSetBorder(pHalIns, &stBorderCfg);
    stOnOffCfg.u32WinId = u32WinId;
    stOnOffCfg.u32GroupId = u32GroupId;
    stOnOffCfg.bEn = TRUE;
    MI_RGN_HAL_API->fpMffSetOnOff(pHalIns, &stOnOffCfg);
    return MI_SUCCESS;
}

MI_BOOL MI_RGN_HAL_CheckInstanceExist(mi_rgn_ProcessSourceType_e eType, MHAL_RGN_DevType_e eMhalDevType)
{
    MHAL_RGN_TargetType_e eMhalTargetType;
    MI_U32 i;

    MI_RGN_CONVERT_TARGET_TYPE(eType, eMhalTargetType);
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
                for (i = 0; i < g_stMhalChipCapOps.fpGetMffGroupNum(eMhalTargetType); i++)
                {
                    if (g_stMhalChipCapOps.fpGetMffWinCnt(eMhalTargetType, i))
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

MI_S32 MI_RGN_HAL_GetStrongInstance(mi_rgn_ProcessSourceType_e eProcessSrcType, MI_U32 u32Id, MHAL_RGN_DevType_e eMhalDevType, void **ppIns)
{
    MI_RGN_HAL_InsListHeadData_t *pstInsLhd;
    MI_RGN_HAL_InsListData_t *pstInsLd;
    MHAL_RGN_DevAttr_t stDevAttr;
    void *pHalIns = NULL;
    MI_S32 s32Ret;

    if (!MI_RGN_HAL_CheckInstanceExist(eProcessSrcType, eMhalDevType))
    {
        return MI_ERR_RGN_UNEXIST;
    }
    pstInsLhd = &g_astHalInsMap[eProcessSrcType];
    CamOsRwsemDownRead(&pstInsLhd->stHalInsHeadDataSem);
    CAM_OS_LIST_FOR_EACH_ENTRY(pstInsLd, &pstInsLhd->stHalInsList, stHalInsList)
    {
        if (pstInsLd->u32Id == u32Id)
        {
            if (pstInsLd->astInsData[eMhalDevType].pHalIns)
            {
                if (MI_RGN_HAL_API->fpActive(pstInsLd->astInsData[eMhalDevType].pHalIns))
                {
                    DBG_WRN(0x42c, "Active %s type %d id %d failed, This path conflict with other, Please check flow !!!\n",
                            MI_RGN_HAL_DEV_NAME(eMhalDevType), eProcessSrcType, u32Id);
                    CamOsRwsemUpRead(&pstInsLhd->stHalInsHeadDataSem);
                    return MI_ERR_RGN_BUSY;
                }
                *ppIns = pstInsLd->astInsData[eMhalDevType].pHalIns;
                pstInsLd->astInsData[eMhalDevType].u32InsRef++;
                CamOsRwsemUpRead(&pstInsLhd->stHalInsHeadDataSem);
                return MI_SUCCESS;
            }
            break;
        }
    }
    CamOsRwsemUpRead(&pstInsLhd->stHalInsHeadDataSem);
    CamOsRwsemDownWrite(&pstInsLhd->stHalInsHeadDataSem);
    CAM_OS_LIST_FOR_EACH_ENTRY(pstInsLd, &pstInsLhd->stHalInsList, stHalInsList)
    {
        if (pstInsLd->u32Id == u32Id)
        {
            if (pstInsLd->astInsData[eMhalDevType].pHalIns)
            {
                if (MI_RGN_HAL_API->fpActive(pstInsLd->astInsData[eMhalDevType].pHalIns))
                {
                    DBG_WRN(0x44c, "Active %s type %d id %d failed, This path conflict with other, Please check flow !!!\n",
                            MI_RGN_HAL_DEV_NAME(eMhalDevType), eProcessSrcType, u32Id);
                    CamOsRwsemUpWrite(&pstInsLhd->stHalInsHeadDataSem);
                    return MI_ERR_RGN_BUSY;
                }
                *ppIns = pstInsLd->astInsData[eMhalDevType].pHalIns;
                pstInsLd->astInsData[eMhalDevType].u32InsRef++;
                CamOsRwsemUpWrite(&pstInsLhd->stHalInsHeadDataSem);
                return MI_SUCCESS;
            }
            break;
        }
    }
    stDevAttr.eDevType = eMhalDevType;
    MI_RGN_CONVERT_TARGET_TYPE(eProcessSrcType, stDevAttr.eTargetType);
    stDevAttr.u32Id = u32Id;
    s32Ret = MI_RGN_HAL_API->fpCreate(&stDevAttr, &pHalIns);
    if (s32Ret)
    {
        CamOsRwsemUpWrite(&pstInsLhd->stHalInsHeadDataSem);
        return s32Ret;
    }
    if (MI_RGN_HAL_API->fpActive(pHalIns))
    {
        DBG_WRN(0x468, "Active %s type %d id %d failed, This path conflict with other, Please check flow !!!\n",
                MI_RGN_HAL_DEV_NAME(eMhalDevType), eProcessSrcType, u32Id);
        MI_RGN_HAL_API->fpDestory(pHalIns);
        CamOsRwsemUpWrite(&pstInsLhd->stHalInsHeadDataSem);
        return MI_ERR_RGN_BUSY;
    }
    if (&pstInsLd->stHalInsList == &pstInsLhd->stHalInsList)
    {
        pstInsLd = CamOsMemAlloc(sizeof(MI_RGN_HAL_InsListData_t));
        if (!pstInsLd)
        {
            MI_SYS_Proc_BugOn(0x476);
        }
        CamOsMemset(pstInsLd, 0, sizeof(MI_RGN_HAL_InsListData_t));
        CAM_OS_LIST_ADD_TAIL(&pstInsLd->stHalInsList, &pstInsLhd->stHalInsList);
        pstInsLd->u32Id = u32Id;
    }
    pstInsLd->astInsData[eMhalDevType].u32InsRef++;
    pstInsLd->astInsData[eMhalDevType].pHalIns = pHalIns;
    *ppIns = pHalIns;
    DBG_INFO(0x47e, "Create %s ins %px type %d id %d\n", MI_RGN_HAL_DEV_NAME(eMhalDevType), pstInsLd->astInsData[eMhalDevType].pHalIns,
             eProcessSrcType, u32Id);
    CamOsRwsemUpWrite(&pstInsLhd->stHalInsHeadDataSem);
    return MI_SUCCESS;
}

MI_S32 MI_RGN_HAL_GetWeakInstance(mi_rgn_ProcessSourceType_e eProcessSrcType, MI_U32 u32Id, MHAL_RGN_DevType_e eMhalDevType, void **ppIns)
{
    MI_RGN_HAL_InsListHeadData_t *pstInsLhd = &g_astHalInsMap[eProcessSrcType];
    MI_RGN_HAL_InsListData_t *pstInsLd;
    MI_RGN_HAL_InsListData_t *pstInsLdNext;

    CamOsRwsemDownRead(&pstInsLhd->stHalInsHeadDataSem);
    CAM_OS_LIST_FOR_EACH_ENTRY_SAFE(pstInsLd, pstInsLdNext, &pstInsLhd->stHalInsList, stHalInsList)
    {
        if (pstInsLd->u32Id == u32Id)
        {
            if (!pstInsLd->astInsData[eMhalDevType].pHalIns)
            {
                break;
            }
            *ppIns = pstInsLd->astInsData[eMhalDevType].pHalIns;
            CamOsRwsemUpRead(&pstInsLhd->stHalInsHeadDataSem);
            return MI_SUCCESS;
        }
    }
    CamOsRwsemUpRead(&pstInsLhd->stHalInsHeadDataSem);
    *ppIns = NULL;
    return MI_ERR_RGN_BUSY;
}

MI_S32 MI_RGN_HAL_WeakenInstance(mi_rgn_ProcessSourceType_e eProcessSrcType, MI_U32 u32Id, MHAL_RGN_DevType_e eMhalDevType)
{
    MI_RGN_HAL_InsListHeadData_t *pstInsLhd = &g_astHalInsMap[eProcessSrcType];
    MI_RGN_HAL_InsListData_t *pstInsLd;
    MI_RGN_HAL_InsListData_t *pstInsLdNext;
    int i;

    CamOsRwsemDownWrite(&pstInsLhd->stHalInsHeadDataSem);
    CAM_OS_LIST_FOR_EACH_ENTRY_SAFE(pstInsLd, pstInsLdNext, &pstInsLhd->stHalInsList, stHalInsList)
    {
        if (pstInsLd->u32Id == u32Id)
        {
            if (!pstInsLd->astInsData[eMhalDevType].pHalIns)
            {
                break;
            }
            if (pstInsLd->astInsData[eMhalDevType].u32InsRef && --pstInsLd->astInsData[eMhalDevType].u32InsRef == 0)
            {
                DBG_INFO(0x4bc, "Destroy %s ins %px type %d id %d\n", MI_RGN_HAL_DEV_NAME(eMhalDevType),
                         pstInsLd->astInsData[eMhalDevType].pHalIns, eProcessSrcType, u32Id);
                MI_RGN_HAL_API->fpDestory(pstInsLd->astInsData[eMhalDevType].pHalIns);
                pstInsLd->astInsData[eMhalDevType].pHalIns = NULL;
                for (i = 0; i < E_MHAL_RGN_DEV_TYPE_MAX; i++)
                {
                    if (pstInsLd->astInsData[i].pHalIns)
                    {
                        break;
                    }
                }
                if (i == E_MHAL_RGN_DEV_TYPE_MAX)
                {
                    CAM_OS_LIST_DEL(&pstInsLd->stHalInsList);
                    CamOsMemRelease(pstInsLd);
                }
            }
            CamOsRwsemUpWrite(&pstInsLhd->stHalInsHeadDataSem);
            return MI_SUCCESS;
        }
    }
    CamOsRwsemUpWrite(&pstInsLhd->stHalInsHeadDataSem);
    return MI_ERR_RGN_BUSY;
}

MI_S32 MI_RGN_HAL_Suspend(mi_rgn_ProcessSourceType_e enType, MI_U32 u32Id)
{
    void *pHalIns = NULL;
    int i;

    for (i = 0; i < E_MHAL_RGN_DEV_TYPE_MAX; i++)
    {
        MI_RGN_HAL_GetWeakInstance(enType, u32Id, i, &pHalIns);
        if (pHalIns)
        {
            MI_RGN_HAL_API->fpSuspend(pHalIns);
        }
    }
    return MI_SUCCESS;
}

MI_S32 MI_RGN_HAL_Resume(mi_rgn_ProcessSourceType_e enType, MI_U32 u32Id)
{
    void *pHalIns = NULL;
    int i;

    for (i = 0; i < E_MHAL_RGN_DEV_TYPE_MAX; i++)
    {
        MI_RGN_HAL_GetWeakInstance(enType, u32Id, i, &pHalIns);
        if (pHalIns)
        {
            MI_RGN_HAL_API->fpResume(pHalIns);
        }
    }
    return MI_SUCCESS;
}

MI_S32 MI_RGN_HAL_SetEnv(void)
{
    int i;

    CamOsMemset(g_astHalInsMap, 0, sizeof(g_astHalInsMap));
    for (i = 0; i < E_MI_RGN_SRC_TYPE_MAX; i++)
    {
        CAM_OS_INIT_LIST_HEAD(&g_astHalInsMap[i].stHalInsList);
        CamOsRwsemInit(&g_astHalInsMap[i].stHalInsHeadDataSem);
    }
    MI_RGN_HAL_API->fpGetChipCapOps(&g_stMhalChipCapOps);
    return MI_SUCCESS;
}

void MI_RGN_HAL_Rmmod(void)
{
    int i;

    for (i = 0; i < E_MI_RGN_SRC_TYPE_MAX; i++)
    {
        CamOsRwsemDeinit(&g_astHalInsMap[i].stHalInsHeadDataSem);
    }
}
