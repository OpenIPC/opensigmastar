#include "hal_rgn_mff.h"
#include "../rgn_debug.h"
#include "cam_os_wrapper.h"
#include "hal_rgn_cmdq.h"
#include "hal_rgn_geometry.h"

#define HAL_RGN_MFF_GROUP_MAX 3
#define HAL_RGN_MFF_REG_SCL0_BASE 0x122d00
#define HAL_RGN_MFF_REG_SCL1_BASE 0x122d80
#define HAL_RGN_MFF_REG_SCL2_BASE 0x123d00
#define HAL_RGN_MFF_REG_VENC_BASE 0x168700
#define HAL_RGN_MFF_REG_VENC_PLT_BASE 0x1687a0
#define HAL_RGN_MFF_REG_SCL_EN 0x121028
#define HAL_RGN_MFF_PALETTE_NUM 16

#define HAL_RGN_MFF_ALIGN_UP(val, align) (((val) & ((align)-1)) ? (((val) + (align)-1) & ~((align)-1)) : (val))

typedef struct HAL_RGN_MFF_WindowSetItem_s
{
    MHAL_RGN_PointS16_t astCoord[4];
    MS_U32 u32Reserved;
    MS_U16 u16CosVal;
    MS_U16 u16SinVal;
    MS_U16 u16XStart;
    MS_U16 u16YStart;
    MS_U16 u16XEnd;
    MS_U16 u16YEnd;
} HAL_RGN_MFF_WindowSetItem_t;

typedef struct HAL_RGN_MFF_Win_s
{
    MHAL_RGN_AreaType_e eAreaType;
    union
    {
        MHAL_RGN_WindowLineConfig_t stWinLine;
        MHAL_RGN_WindowConfig_t stWin;
    };
    MHAL_RGN_MffType_e eMffType;
    MHAL_RGN_MffColorMode_e eColorMode;
    MHAL_RGN_MffBlockSize_e eBlockSize;
    MS_U8 u8ColorIdx;
    MS_U32 u32ColorVal;
    MS_U32 u32BorderSize;
    MS_BOOL bEn;
} HAL_RGN_MFF_Win_t;

typedef struct HAL_RGN_MFF_WinDev_s
{
    MS_U32 u32WinNum;
    MS_U32 *pu32WinEnCnt;
    HAL_RGN_MFF_Win_t *pastWin;
} HAL_RGN_MFF_WinDev_t;

typedef struct HAL_RGN_MFF_Dev_s
{
    MHAL_RGN_MffDev_t stMffDev;
    MS_U32 u32GroupNum;
    MS_U32 u32CoverRegBase;
    MS_U32 u32CoverPltBase;
    MS_U32 u32MosaicRegBase;
    MS_U32 u32FrameRegBase;
    MS_U32 u32FramePltBase;
    MS_U16 u16MosaicSramBase;
    MHAL_RGN_ResolutionConfig_t stInputResolution;
    MHAL_RGN_ResolutionConfig_t stResolution;
    MS_BOOL bScalerDownMT;
    MHAL_RGN_MffMapConfig_t stMap;
    MHAL_RGN_MffBlockSize_e eBlockSize;
    MHAL_RGN_BufferConfig_t stWinBuffer;
    MHAL_RGN_YUVPaletteEntry_t *pstCoverPalette;
    MHAL_RGN_YUVPaletteEntry_t *pstFramePalette;
    HAL_RGN_MFF_WinDev_t stCoverWinDev;
    HAL_RGN_MFF_WinDev_t stMosaicWinDev;
    HAL_RGN_MFF_WinDev_t stFrameWinDev;
    MS_U32 au32WinEnCnt[HAL_RGN_MFF_GROUP_MAX];
    HAL_RGN_MFF_Win_t *pastWin[HAL_RGN_MFF_GROUP_MAX];
    MHAL_RGN_YUVPaletteEntry_t *pastPalette[HAL_RGN_MFF_GROUP_MAX];
} HAL_RGN_MFF_Dev_t;

MS_U32 HAL_RGN_MFF_GetWinCnt(MHAL_RGN_TargetType_e eTargetType, MS_U32 u32GroupId)
{
    switch (eTargetType)
    {
        case E_MHAL_RGN_TARGET_TYPE_SCL:
            return u32GroupId == 0 ? 4 : 0;
        case E_MHAL_RGN_TARGET_TYPE_VENC:
            return u32GroupId == 0 ? 16 : 0;
        default:
            return 0;
    }
}

MS_U32 HAL_RGN_MFF_GetWinBufferSize(MHAL_RGN_TargetType_e eTargetType)
{
    switch (eTargetType)
    {
        case E_MHAL_RGN_TARGET_TYPE_VENC:
            return 16 * sizeof(HAL_RGN_MFF_WindowSetItem_t);
        default:
            return 0;
    }
}

MS_BOOL HAL_RGN_MFF_IsSupportMosaicBlockSize(MHAL_RGN_TargetType_e eTargetType, MHAL_RGN_MffBlockSize_e eBlockSize)
{
    return 0;
}

MS_BOOL HAL_RGN_MFF_IsSupportMosaicDiffBlock(MHAL_RGN_TargetType_e eTargetType)
{
    return 0;
}

MS_U32 HAL_RGN_MFF_GetPaletteNum(MHAL_RGN_TargetType_e eTargetType, MS_U32 u32GroupId)
{
    switch (eTargetType)
    {
        case E_MHAL_RGN_TARGET_TYPE_VENC:
            return u32GroupId == 0 ? HAL_RGN_MFF_PALETTE_NUM : 0;
        default:
            return 0;
    }
}

MS_BOOL HAL_RGN_MFF_IsSupportColorMode(MHAL_RGN_TargetType_e eTargetType, MS_U32 u32GroupId, MHAL_RGN_MffColorMode_e eColorMode)
{
    switch (eTargetType)
    {
        case E_MHAL_RGN_TARGET_TYPE_SCL:
            return eColorMode == E_MHAL_RGN_MFF_COLOR_MODE_YUV;
        case E_MHAL_RGN_TARGET_TYPE_VENC:
            return eColorMode == E_MHAL_RGN_MFF_COLOR_MODE_PALETTE;
        default:
            return 0;
    }
}

MS_U32 HAL_RGN_MFF_GetMapPitchAlign(void)
{
    return 16;
}

MS_U32 HAL_RGN_MFF_GetHAlign(MHAL_RGN_TargetType_e eTargetType, MHAL_RGN_MffType_e eMffType, MHAL_RGN_MffBlockSize_e eBlockSize)
{
    switch (eTargetType)
    {
        case E_MHAL_RGN_TARGET_TYPE_SCL:
        case E_MHAL_RGN_TARGET_TYPE_SCL_RDMA:
        case E_MHAL_RGN_TARGET_TYPE_SCL_ISP:
            return eMffType == E_MHAL_RGN_MFF_TYPE_COVER ? 4 : 1;
        case E_MHAL_RGN_TARGET_TYPE_VENC:
            return eMffType == E_MHAL_RGN_MFF_TYPE_COVER ? 2 : 1;
        default:
            return 1;
    }
}

MS_U32 HAL_RGN_MFF_GetVAlign(MHAL_RGN_TargetType_e eTargetType, MHAL_RGN_MffType_e eMffType, MHAL_RGN_MffBlockSize_e eBlockSize)
{
    switch (eTargetType)
    {
        case E_MHAL_RGN_TARGET_TYPE_SCL:
        case E_MHAL_RGN_TARGET_TYPE_SCL_RDMA:
        case E_MHAL_RGN_TARGET_TYPE_SCL_ISP:
        case E_MHAL_RGN_TARGET_TYPE_VENC:
        case E_MHAL_RGN_TARGET_TYPE_JPE:
            return eMffType == E_MHAL_RGN_MFF_TYPE_COVER ? 2 : 1;
        default:
            return 1;
    }
}

MS_BOOL HAL_RGN_MFF_IsSupportMap(MHAL_RGN_TargetType_e eTargetType, MS_U32 u32GroupId)
{
    return 0;
}

MS_BOOL HAL_RGN_MFF_IsSupportRotate(MHAL_RGN_TargetType_e eTargetType, MS_U32 u32GroupId)
{
    return eTargetType == E_MHAL_RGN_TARGET_TYPE_VENC && u32GroupId == 0;
}

MS_U32 HAL_RGN_MFF_GetFrameMaxBorderSize(void)
{
    return 16;
}

MS_U32 HAL_RGN_MFF_GetGroupNum(MHAL_RGN_TargetType_e eTargetType)
{
    switch (eTargetType)
    {
        case E_MHAL_RGN_TARGET_TYPE_SCL:
        case E_MHAL_RGN_TARGET_TYPE_SCL_RDMA:
        case E_MHAL_RGN_TARGET_TYPE_SCL_ISP:
        case E_MHAL_RGN_TARGET_TYPE_VENC:
            return 1;
        default:
            return 0;
    }
}

MS_U32 HAL_RGN_MFF_GetGroupId(MHAL_RGN_TargetType_e eTargetType, MHAL_RGN_MffType_e eMffType)
{
    switch (eTargetType)
    {
        case E_MHAL_RGN_TARGET_TYPE_SCL:
            return eMffType == E_MHAL_RGN_MFF_TYPE_COVER ? 0 : 1;
        case E_MHAL_RGN_TARGET_TYPE_VENC:
            return (eMffType == E_MHAL_RGN_MFF_TYPE_COVER || eMffType == E_MHAL_RGN_MFF_TYPE_FRAME) ? 0 : 1;
        default:
            return 0;
    }
}

static void _HAL_RGN_MFF_DataReset(HAL_RGN_MFF_Dev_t *pstMffDev)
{
    MS_U32 i;

    for (i = 0; i < pstMffDev->u32GroupNum; i++)
    {
        if (pstMffDev->pastPalette[i])
        {
            CamOsMemset(pstMffDev->pastPalette[i], 0,
                        HAL_RGN_MFF_GetPaletteNum(pstMffDev->stMffDev.stRgnDev.stRgnDevAttr.eTargetType, i) * sizeof(MHAL_RGN_YUVPaletteEntry_t));
        }
        if (pstMffDev->pastWin[i])
        {
            CamOsMemset(pstMffDev->pastWin[i], 0, HAL_RGN_MFF_GetWinCnt(pstMffDev->stMffDev.stRgnDev.stRgnDevAttr.eTargetType, i) * sizeof(HAL_RGN_MFF_Win_t));
        }
    }
}

static void _HAL_RGN_MFF_RegReset(const HAL_RGN_MFF_Dev_t *pstMffDev)
{
    MHAL_RGN_Cmdq_t *pstRgnCmdq = pstMffDev->stMffDev.stRgnDev.pstRgnCmdq;

    HAL_RGN_CMDQ_W2BMSK(pstMffDev->u32CoverRegBase + 0x14, 0, 0xffff, pstRgnCmdq);
}

static void _HAL_RGN_MFF_VencFrameSetPalette(const HAL_RGN_MFF_Dev_t *pstMffDev)
{
    MHAL_RGN_Cmdq_t *pstRgnCmdq = pstMffDev->stMffDev.stRgnDev.pstRgnCmdq;
    MS_U32 u32GroupId = HAL_RGN_MFF_GetGroupId(pstMffDev->stMffDev.stRgnDev.stRgnDevAttr.eTargetType, E_MHAL_RGN_MFF_TYPE_COVER);
    MS_U8 i;

    for (i = 0; i < HAL_RGN_MFF_GetPaletteNum(pstMffDev->stMffDev.stRgnDev.stRgnDevAttr.eTargetType, u32GroupId); i++)
    {
        HAL_RGN_CMDQ_W2BMSK(pstMffDev->u32CoverPltBase + i * 4, pstMffDev->pstCoverPalette[i].u8Y | (pstMffDev->pstCoverPalette[i].u8U << 8), 0xffff, pstRgnCmdq);
        HAL_RGN_CMDQ_W2BMSK(pstMffDev->u32CoverPltBase + i * 4 + 2, pstMffDev->pstCoverPalette[i].u8V, 0xffff, pstRgnCmdq);
    }
}

static void _HAL_RGN_MFF_SclSetWIn(const HAL_RGN_MFF_Dev_t *pstMffDev, const HAL_RGN_MFF_Win_t *pstWin)
{
    MHAL_RGN_Cmdq_t *pstRgnCmdq = pstMffDev->stMffDev.stRgnDev.pstRgnCmdq;
    MS_U16 u16Index = pstWin - pstMffDev->stCoverWinDev.pastWin;
    MS_U16 u16XStart = HAL_RGN_MFF_ALIGN_UP(pstWin->stWin.u32X, 4);
    MS_U16 u16YStart = HAL_RGN_MFF_ALIGN_UP(pstWin->stWin.u32Y, 2);
    MS_U16 u16XEnd = HAL_RGN_MFF_ALIGN_UP(pstWin->stWin.u32X + pstWin->stWin.u32Width, 4);
    MS_U16 u16YEnd = HAL_RGN_MFF_ALIGN_UP(pstWin->stWin.u32Y + pstWin->stWin.u32Height, 2);
    MS_U32 u32ColorVal = pstWin->u32ColorVal;
    MS_U16 u16Offset = (u16Index + 1) << 4;

    HAL_RGN_CMDQ_W2BMSK(pstMffDev->u32CoverRegBase + u16Offset, pstWin->bEn ? 1 : 0, 0x1, pstRgnCmdq);
    HAL_RGN_CMDQ_W2BMSK(pstMffDev->u32CoverRegBase + 0x2 + u16Offset, u16XStart, 0x1fff, pstRgnCmdq);
    HAL_RGN_CMDQ_W2BMSK(pstMffDev->u32CoverRegBase + 0x4 + u16Offset, u16XEnd, 0x1fff, pstRgnCmdq);
    HAL_RGN_CMDQ_W2BMSK(pstMffDev->u32CoverRegBase + 0x6 + u16Offset, u16YStart, 0x1fff, pstRgnCmdq);
    HAL_RGN_CMDQ_W2BMSK(pstMffDev->u32CoverRegBase + 0x8 + u16Offset, u16YEnd, 0x1fff, pstRgnCmdq);
    HAL_RGN_CMDQ_W2BMSK(pstMffDev->u32CoverRegBase + 0xa + u16Offset, (u32ColorVal >> 16) & 0xff, 0xff, pstRgnCmdq);
    HAL_RGN_CMDQ_W2BMSK(pstMffDev->u32CoverRegBase + 0xa + u16Offset, u32ColorVal & 0xff00, 0xff00, pstRgnCmdq);
    HAL_RGN_CMDQ_W2BMSK(pstMffDev->u32CoverRegBase + 0xc + u16Offset, u32ColorVal & 0xff, 0xff, pstRgnCmdq);
}

static void _HAL_RGN_MFF_VencCoverFrameSetWinBuffer(const HAL_RGN_MFF_Dev_t *pstMffDev, const HAL_RGN_MFF_Win_t *pstWin)
{
    HAL_RGN_MFF_WindowSetItem_t *pastItem = pstMffDev->stWinBuffer.pAddr;
    MS_U16 u16Index = pstWin - pstMffDev->stCoverWinDev.pastWin;
    MS_U16 u16XStart = 0;
    MS_U16 u16YStart = 0;
    MS_U16 u16XEnd = 0;
    MS_U16 u16YEnd = 0;
    MHAL_RGN_PointS16_t astCoord[4];
    HAL_RGN_CFF_Coord_t stCoord;

    CamOsMemset(astCoord, 0, sizeof(astCoord));
    CamOsMemset(&stCoord, 0, sizeof(stCoord));
    if (pstWin->eAreaType == E_MHAL_RGN_AREA_TYPE_LINE)
    {
        ALG_GE_GetRectCoords(&pstWin->stWinLine, astCoord);
    }
    else
    {
        u16XStart = pstWin->stWin.u32X & ~1;
        u16YStart = pstWin->stWin.u32Y & ~1;
        u16XEnd = (pstWin->stWin.u32X + pstWin->stWin.u32Width + 1) & ~1;
        u16YEnd = (pstWin->stWin.u32Y + pstWin->stWin.u32Height + 1) & ~1;
        if (u16XEnd)
        {
            u16XEnd--;
        }
        if (u16YEnd)
        {
            u16YEnd--;
        }
    }
    if (pstWin->eAreaType == E_MHAL_RGN_AREA_TYPE_LINE)
    {
        if (HAL_RGN_CFF_ConvertCoordAlg(astCoord, &stCoord))
        {
            CamOsPrintf("GE_HEADER_CffConvertCoordAlg failed.\n");
            return;
        }
    }
    else
    {
        astCoord[0].s16X = u16XStart;
        astCoord[0].s16Y = u16YStart;
        astCoord[1].s16X = u16XEnd;
        astCoord[1].s16Y = u16YStart;
        astCoord[2].s16X = u16XEnd;
        astCoord[2].s16Y = u16YEnd;
        astCoord[3].s16X = u16XStart;
        astCoord[3].s16Y = u16YEnd;
        stCoord.s16SinVal = 0;
        stCoord.s16CosVal = 0;
        stCoord.u16XStart = u16XStart;
        stCoord.u16YStart = u16YStart;
        stCoord.u16XEnd = u16XEnd;
        stCoord.u16YEnd = u16YEnd;
    }
    pastItem[u16Index].astCoord[0].s16X = astCoord[2].s16X;
    pastItem[u16Index].astCoord[0].s16Y = astCoord[2].s16Y;
    pastItem[u16Index].astCoord[1].s16X = astCoord[1].s16X;
    pastItem[u16Index].astCoord[1].s16Y = astCoord[1].s16Y;
    pastItem[u16Index].astCoord[2].s16X = astCoord[3].s16X;
    pastItem[u16Index].astCoord[2].s16Y = astCoord[3].s16Y;
    pastItem[u16Index].astCoord[3].s16X = astCoord[0].s16X;
    pastItem[u16Index].astCoord[3].s16Y = astCoord[0].s16Y;
    pastItem[u16Index].u32Reserved = 0;
    pastItem[u16Index].u16CosVal = stCoord.s16CosVal;
    pastItem[u16Index].u16SinVal = stCoord.s16SinVal;
    pastItem[u16Index].u16XStart = stCoord.u16XStart;
    pastItem[u16Index].u16YStart = stCoord.u16YStart;
    pastItem[u16Index].u16XEnd = stCoord.u16XEnd;
    pastItem[u16Index].u16YEnd = stCoord.u16YEnd;
    RGN_DBG(RGN_DBG_MFF, 0x1fc, "astInCoord[0](x,y):%d, %d,astInCoord[1](x,y): %d, %d astInCoord[2](x,y):%d, %d,astInCoord[3](x,y): %d, %d\n",
            pastItem[u16Index].astCoord[0].s16X, pastItem[u16Index].astCoord[0].s16Y, pastItem[u16Index].astCoord[1].s16X, pastItem[u16Index].astCoord[1].s16Y,
            pastItem[u16Index].astCoord[2].s16X, pastItem[u16Index].astCoord[2].s16Y, pastItem[u16Index].astCoord[3].s16X, pastItem[u16Index].astCoord[3].s16Y);
    RGN_DBG(RGN_DBG_MFF, 0x203, " CosVal:%d SinVal:%d\n", pastItem[u16Index].u16CosVal, pastItem[u16Index].u16SinVal);
    RGN_DBG(RGN_DBG_MFF, 0x206, "u16XStart:%d, u16YStart:%d, u16XEnd:%d, u16YEnd:%d\n", pastItem[u16Index].u16XStart, pastItem[u16Index].u16YStart,
            pastItem[u16Index].u16XEnd, pastItem[u16Index].u16YEnd);
}

static void _HAL_RGN_MFF_VencCoverFrameSetWinReg(const HAL_RGN_MFF_Dev_t *pstMffDev, const HAL_RGN_MFF_Win_t *pstWin)
{
    MHAL_RGN_Cmdq_t *pstRgnCmdq = pstMffDev->stMffDev.stRgnDev.pstRgnCmdq;
    MS_U16 u16Index = pstWin - pstMffDev->stCoverWinDev.pastWin;
    MS_U16 u16XStart = 0;
    MS_U16 u16YStart = 0;
    MS_U16 u16XEnd = 0;
    MS_U16 u16YEnd = 0;
    MHAL_RGN_PointS16_t astCoord[4];
    HAL_RGN_CFF_Coord_t stCoord;

    CamOsMemset(astCoord, 0, sizeof(astCoord));
    CamOsMemset(&stCoord, 0, sizeof(stCoord));
    if (pstWin->eAreaType == E_MHAL_RGN_AREA_TYPE_LINE)
    {
        ALG_GE_GetRectCoords(&pstWin->stWinLine, astCoord);
    }
    else
    {
        u16XStart = pstWin->stWin.u32X & ~1;
        u16YStart = pstWin->stWin.u32Y & ~1;
        u16XEnd = (pstWin->stWin.u32X + pstWin->stWin.u32Width + 1) & ~1;
        u16YEnd = (pstWin->stWin.u32Y + pstWin->stWin.u32Height + 1) & ~1;
        if (u16XEnd)
        {
            u16XEnd--;
        }
        if (u16YEnd)
        {
            u16YEnd--;
        }
    }
    if (pstWin->eAreaType == E_MHAL_RGN_AREA_TYPE_LINE)
    {
        if (HAL_RGN_CFF_ConvertCoordAlg(astCoord, &stCoord))
        {
            CamOsPrintf("HAL_RGN_CFF_ConvertCoordAlg failed.\n");
            return;
        }
    }
    else
    {
        astCoord[0].s16X = u16XStart;
        astCoord[0].s16Y = u16YStart;
        astCoord[1].s16X = u16XEnd;
        astCoord[1].s16Y = u16YStart;
        astCoord[2].s16X = u16XEnd;
        astCoord[2].s16Y = u16YEnd;
        astCoord[3].s16X = u16XStart;
        astCoord[3].s16Y = u16YEnd;
        stCoord.s16SinVal = 0;
        stCoord.s16CosVal = 0;
        stCoord.u16XStart = u16XStart;
        stCoord.u16YStart = u16YStart;
        stCoord.u16XEnd = u16XEnd;
        stCoord.u16YEnd = u16YEnd;
    }
    HAL_RGN_CMDQ_W2BMSK(pstMffDev->u32CoverRegBase + 0x70, astCoord[0].s16X, 0xffff, pstRgnCmdq);
    HAL_RGN_CMDQ_W2BMSK(pstMffDev->u32CoverRegBase + 0x72, astCoord[0].s16Y, 0xffff, pstRgnCmdq);
    HAL_RGN_CMDQ_W2BMSK(pstMffDev->u32CoverRegBase + 0x78, astCoord[1].s16X, 0xffff, pstRgnCmdq);
    HAL_RGN_CMDQ_W2BMSK(pstMffDev->u32CoverRegBase + 0x7a, astCoord[1].s16Y, 0xffff, pstRgnCmdq);
    HAL_RGN_CMDQ_W2BMSK(pstMffDev->u32CoverRegBase + 0x7c, astCoord[2].s16X, 0xffff, pstRgnCmdq);
    HAL_RGN_CMDQ_W2BMSK(pstMffDev->u32CoverRegBase + 0x7e, astCoord[2].s16Y, 0xffff, pstRgnCmdq);
    HAL_RGN_CMDQ_W2BMSK(pstMffDev->u32CoverRegBase + 0x74, astCoord[3].s16X, 0xffff, pstRgnCmdq);
    HAL_RGN_CMDQ_W2BMSK(pstMffDev->u32CoverRegBase + 0x76, astCoord[3].s16Y, 0xffff, pstRgnCmdq);
    HAL_RGN_CMDQ_W2BMSK(pstMffDev->u32CoverRegBase + 0x80, stCoord.s16CosVal, 0xffff, pstRgnCmdq);
    HAL_RGN_CMDQ_W2BMSK(pstMffDev->u32CoverRegBase + 0x82, stCoord.s16SinVal, 0xffff, pstRgnCmdq);
    HAL_RGN_CMDQ_W2BMSK(pstMffDev->u32CoverRegBase + 0x60, stCoord.u16XStart, 0xffff, pstRgnCmdq);
    HAL_RGN_CMDQ_W2BMSK(pstMffDev->u32CoverRegBase + 0x62, stCoord.u16YStart, 0xffff, pstRgnCmdq);
    HAL_RGN_CMDQ_W2BMSK(pstMffDev->u32CoverRegBase + 0x64, stCoord.u16XEnd, 0xffff, pstRgnCmdq);
    HAL_RGN_CMDQ_W2BMSK(pstMffDev->u32CoverRegBase + 0x66, stCoord.u16YEnd, 0xffff, pstRgnCmdq);
    HAL_RGN_CMDQ_W2BMSK(pstMffDev->u32CoverRegBase + 0x68, u16Index & 0xff, 0xff, pstRgnCmdq);
    HAL_RGN_CMDQ_W2BMSK(pstMffDev->u32CoverRegBase + 0x68, 0x100, 0x100, pstRgnCmdq);
    HAL_RGN_CMDQ_W2BMSK(pstMffDev->u32CoverRegBase + 0x68, 0, 0x100, pstRgnCmdq);
    HAL_RGN_CMDQ_W2BMSK(pstMffDev->u32CoverRegBase + 0x68, 0x200, 0x200, pstRgnCmdq);
    HAL_RGN_CMDQ_W2BMSK(pstMffDev->u32CoverRegBase + 0x68, 0, 0x200, pstRgnCmdq);
}

static void _HAL_RGN_MFF_VencFrameSetWIn(const HAL_RGN_MFF_Dev_t *pstMffDev)
{
    MHAL_RGN_Cmdq_t *pstRgnCmdq = pstMffDev->stMffDev.stRgnDev.pstRgnCmdq;
    MS_U16 u16WinEnCnt = *pstMffDev->stCoverWinDev.pu32WinEnCnt << 8;
    MS_U16 u16FrameEn = 0;
    MS_U16 u16BufEn;
    MS_U16 au16Border[4] = {0};
    MS_U16 au16Color[4] = {0};
    MS_U16 au16ColorMask[4] = {0};
    MS_U32 u32Addr;
    int i;

    for (i = 0; i < pstMffDev->stCoverWinDev.u32WinNum; i++)
    {
        if (pstMffDev->stCoverWinDev.pastWin[i].bEn)
        {
            au16Border[i / 4] |= ((pstMffDev->stFrameWinDev.pastWin[i].u32BorderSize - 1) & 0xf) << ((i % 4) * 4);
            au16Color[i / 4] |= pstMffDev->stCoverWinDev.pastWin[i].u8ColorIdx << ((i % 4) * 4);
            au16ColorMask[i / 4] |= 0xf << ((i % 4) * 4);
            u16FrameEn |= (pstMffDev->stCoverWinDev.pastWin[i].eMffType == E_MHAL_RGN_MFF_TYPE_COVER) << i;
        }
    }
    u16BufEn = (pstMffDev->stWinBuffer.pAddr && pstMffDev->stWinBuffer.phyAddr) ? 0x10 : 0;
    HAL_RGN_CMDQ_W2BMSK(pstMffDev->u32FrameRegBase + 0x20, au16Border[0], 0xffff, pstRgnCmdq);
    HAL_RGN_CMDQ_W2BMSK(pstMffDev->u32FrameRegBase + 0x22, au16Border[1], 0xffff, pstRgnCmdq);
    HAL_RGN_CMDQ_W2BMSK(pstMffDev->u32FrameRegBase + 0x24, au16Border[2], 0xffff, pstRgnCmdq);
    HAL_RGN_CMDQ_W2BMSK(pstMffDev->u32FrameRegBase + 0x26, au16Border[3], 0xffff, pstRgnCmdq);
    HAL_RGN_CMDQ_W2BMSK(pstMffDev->u32CoverRegBase + 0x40, au16Color[0], au16ColorMask[0], pstRgnCmdq);
    HAL_RGN_CMDQ_W2BMSK(pstMffDev->u32CoverRegBase + 0x42, au16Color[1], au16ColorMask[1], pstRgnCmdq);
    HAL_RGN_CMDQ_W2BMSK(pstMffDev->u32CoverRegBase + 0x44, au16Color[2], au16ColorMask[2], pstRgnCmdq);
    HAL_RGN_CMDQ_W2BMSK(pstMffDev->u32CoverRegBase + 0x46, au16Color[3], au16ColorMask[3], pstRgnCmdq);
    HAL_RGN_CMDQ_W2BMSK(pstMffDev->u32CoverRegBase + 0x12, u16FrameEn, 0xffff, pstRgnCmdq);
    HAL_RGN_CMDQ_W2BMSK(pstMffDev->u32CoverRegBase + 0x10, u16BufEn | u16WinEnCnt, 0xff10, pstRgnCmdq);
    if (u16BufEn)
    {
        u32Addr = pstMffDev->stWinBuffer.phyAddr >> 4;
        HAL_RGN_CMDQ_W2BMSK(pstMffDev->u32CoverRegBase + 0x6c, u32Addr & 0xffff, 0xffff, pstRgnCmdq);
        HAL_RGN_CMDQ_W2BMSK(pstMffDev->u32CoverRegBase + 0x6e, u32Addr >> 16, 0xffff, pstRgnCmdq);
    }
}

MS_S32 HAL_RGN_MFF_Reset(const MHAL_RGN_Dev_t *pstRgnDev, MHAL_RGN_ResetMode_e eRstMode)
{
    HAL_RGN_MFF_Dev_t *pstMffDev = (HAL_RGN_MFF_Dev_t *)pstRgnDev;

    if (eRstMode & E_MHAL_RESET_MD_SW_INIT)
    {
        _HAL_RGN_MFF_DataReset(pstMffDev);
        RGN_DBG(RGN_DBG_MFF, 0x217, "SW_INIT");
    }
    if (eRstMode & E_MHAL_RESET_MD_HW_INIT)
    {
        _HAL_RGN_MFF_RegReset(pstMffDev);
        RGN_DBG(RGN_DBG_MFF, 0x21c, "HW_INIT");
    }
    if (eRstMode & E_MHAL_RESET_MD_REG_SYNC)
    {
        RGN_DBG(RGN_DBG_MFF, 0x220, "REG SYNC");
    }
    if (eRstMode & E_MHAL_RESET_MD_SRAM_SYNC)
    {
        RGN_DBG(RGN_DBG_MFF, 0x224, "SRAM SYNC");
    }
    return 0;
}

MS_S32 HAL_RGN_MFF_Process(const MHAL_RGN_Dev_t *pstRgnDev)
{
    HAL_RGN_MFF_Dev_t *pstMffDev = (HAL_RGN_MFF_Dev_t *)pstRgnDev;
    MS_U32 i;

    for (i = 0; i < pstMffDev->stCoverWinDev.u32WinNum; i++)
    {
        _HAL_RGN_MFF_SclSetWIn(pstMffDev, &pstMffDev->stCoverWinDev.pastWin[i]);
    }
    return HAL_RGN_CMDQ_REG_UPDATE(pstMffDev->stMffDev.stRgnDev.pstRgnCmdq);
}

MS_S32 HAL_RGN_MFF_VencReset(const MHAL_RGN_Dev_t *pstRgnDev, MHAL_RGN_ResetMode_e eRstMode)
{
    HAL_RGN_MFF_Dev_t *pstMffDev = (HAL_RGN_MFF_Dev_t *)pstRgnDev;

    if (eRstMode & E_MHAL_RESET_MD_SW_INIT)
    {
        _HAL_RGN_MFF_DataReset(pstMffDev);
        RGN_DBG(RGN_DBG_MFF, 0x25a, "SW_INIT");
    }
    if (eRstMode & E_MHAL_RESET_MD_HW_INIT)
    {
        _HAL_RGN_MFF_RegReset(pstMffDev);
        RGN_DBG(RGN_DBG_MFF, 0x25f, "HW_INIT");
    }
    if (eRstMode & E_MHAL_RESET_MD_REG_SYNC)
    {
        RGN_DBG(RGN_DBG_MFF, 0x263, "REG SYNC");
    }
    if (eRstMode & E_MHAL_RESET_MD_SRAM_SYNC)
    {
        RGN_DBG(RGN_DBG_MFF, 0x267, "SRAM SYNC");
    }
    return 0;
}

MS_S32 HAL_RGN_MFF_VencProcess(const MHAL_RGN_Dev_t *pstRgnDev)
{
    HAL_RGN_MFF_Dev_t *pstMffDev = (HAL_RGN_MFF_Dev_t *)pstRgnDev;
    MS_U32 i;

    if (*pstMffDev->stCoverWinDev.pu32WinEnCnt)
    {
        HAL_RGN_CMDQ_W2BMSK(pstMffDev->u32CoverRegBase + 0x10, 0x1, 0x1, pstMffDev->stMffDev.stRgnDev.pstRgnCmdq);
        if (pstMffDev->stWinBuffer.pAddr && pstMffDev->stWinBuffer.phyAddr)
        {
            for (i = 0; i < pstMffDev->stCoverWinDev.u32WinNum && pstMffDev->stCoverWinDev.pastWin[i].bEn; i++)
            {
                _HAL_RGN_MFF_VencCoverFrameSetWinBuffer(pstMffDev, &pstMffDev->stCoverWinDev.pastWin[i]);
            }
        }
        else
        {
            for (i = 0; i < pstMffDev->stCoverWinDev.u32WinNum && pstMffDev->stCoverWinDev.pastWin[i].bEn; i++)
            {
                _HAL_RGN_MFF_VencCoverFrameSetWinReg(pstMffDev, &pstMffDev->stCoverWinDev.pastWin[i]);
            }
        }
        _HAL_RGN_MFF_VencFrameSetPalette(pstMffDev);
        _HAL_RGN_MFF_VencFrameSetWIn(pstMffDev);
    }
    if (!*pstMffDev->stCoverWinDev.pu32WinEnCnt)
    {
        HAL_RGN_CMDQ_W2BMSK(pstMffDev->u32CoverRegBase + 0x10, 0, 0xff10, pstMffDev->stMffDev.stRgnDev.pstRgnCmdq);
        HAL_RGN_CMDQ_W2BMSK(pstMffDev->u32CoverRegBase + 0x10, 0, 0x1, pstMffDev->stMffDev.stRgnDev.pstRgnCmdq);
    }
    return HAL_RGN_CMDQ_REG_UPDATE(pstMffDev->stMffDev.stRgnDev.pstRgnCmdq);
}

MS_S32 HAL_RGN_MFF_SclActivate(const MHAL_RGN_Dev_t *pstRgnDev)
{
    MS_U16 u16Sel = pstRgnDev->stRgnDevAttr.eTargetType == E_MHAL_RGN_TARGET_TYPE_SCL        ? pstRgnDev->stRgnDevAttr.u32Id
                    : pstRgnDev->stRgnDevAttr.eTargetType == E_MHAL_RGN_TARGET_TYPE_SCL_RDMA ? 8
                    : pstRgnDev->stRgnDevAttr.eTargetType == E_MHAL_RGN_TARGET_TYPE_SCL_ISP  ? 7
                                                                                             : 0;

    HAL_RGN_CMDQ_W2BMSK(HAL_RGN_MFF_REG_SCL_EN, u16Sel | 0x10, 0x1f, pstRgnDev->pstRgnCmdq);
    return 0;
}

MS_S32 HAL_RGN_MFF_SclDeactivate(const MHAL_RGN_Dev_t *pstRgnDev)
{
    return 0;
}

MS_S32 HAL_RGN_MFF_VencSetPalette(const MHAL_RGN_MffDev_t *pstRgnMffDev, const MHAL_RGN_MffPaletteConfig_t *pstPaletteCfg)
{
    HAL_RGN_MFF_Dev_t *pstMffDev = (HAL_RGN_MFF_Dev_t *)pstRgnMffDev;

    if (pstPaletteCfg->u32GroupId >= pstMffDev->u32GroupNum)
    {
        RGN_ERR(0x29d, "Group id out of range");
        return -1;
    }
    if (pstPaletteCfg->u8Idx >= HAL_RGN_MFF_PALETTE_NUM)
    {
        RGN_ERR(0x29e, "Idx out of range");
        return -1;
    }
    pstMffDev->pastPalette[pstPaletteCfg->u32GroupId][pstPaletteCfg->u8Idx] = pstPaletteCfg->stEntry;
    RGN_DBG(RGN_DBG_MFF, 0x2a0, "[%d]: ( %x, %x, %x )", pstPaletteCfg->u8Idx, pstPaletteCfg->stEntry.u8Y, pstPaletteCfg->stEntry.u8U, pstPaletteCfg->stEntry.u8V);
    return 0;
}

MS_S32 HAL_RGN_MFF_VencSetWinBuffer(const MHAL_RGN_MffDev_t *pstRgnMffDev, const MHAL_RGN_BufferConfig_t *pstBufferCfg)
{
    HAL_RGN_MFF_Dev_t *pstMffDev = (HAL_RGN_MFF_Dev_t *)pstRgnMffDev;

    pstMffDev->stWinBuffer = *pstBufferCfg;
    RGN_DBG(RGN_DBG_MFF, 0x2a9, "phy: 0x%llx, vir: 0x%px", pstBufferCfg->phyAddr, pstBufferCfg->pAddr);
    return 0;
}

MS_S32 HAL_RGN_MFF_SetColor(const MHAL_RGN_MffDev_t *pstRgnMffDev, const MHAL_RGN_MffColorConfig_t *pstColorCfg)
{
    HAL_RGN_MFF_Dev_t *pstMffDev = (HAL_RGN_MFF_Dev_t *)pstRgnMffDev;

    if (pstColorCfg->u32GroupId >= pstMffDev->u32GroupNum)
    {
        RGN_ERR(0x2b2, "Group id out of range");
        return -1;
    }
    if (pstColorCfg->eColorMode == E_MHAL_RGN_MFF_COLOR_MODE_PALETTE)
    {
        RGN_ERR(0x2b5, "Idx out of range");
        return -1;
    }
    else if (pstColorCfg->eColorMode == E_MHAL_RGN_MFF_COLOR_MODE_YUV)
    {
        pstMffDev->pastWin[pstColorCfg->u32GroupId][pstColorCfg->u32WinId].u32ColorVal = pstColorCfg->u32Color;
        pstMffDev->pastWin[pstColorCfg->u32GroupId][pstColorCfg->u32WinId].eColorMode = pstColorCfg->eColorMode;
        RGN_DBG(RGN_DBG_MFF, 0x2be, "[%d] - YUV (%d)", pstColorCfg->u32WinId, pstColorCfg->u32Color);
    }
    else
    {
        RGN_ERR(0x2c2, "Color mode %d not support\n", pstColorCfg->eColorMode);
        return -1;
    }
    return 0;
}

MS_S32 HAL_RGN_MFF_VencSetColor(const MHAL_RGN_MffDev_t *pstRgnMffDev, const MHAL_RGN_MffColorConfig_t *pstColorCfg)
{
    HAL_RGN_MFF_Dev_t *pstMffDev = (HAL_RGN_MFF_Dev_t *)pstRgnMffDev;

    if (pstColorCfg->u32GroupId >= pstMffDev->u32GroupNum)
    {
        RGN_ERR(0x2ca, "Group id out of range");
        return -1;
    }
    pstMffDev->pastWin[pstColorCfg->u32GroupId][pstColorCfg->u32WinId].u8ColorIdx = pstColorCfg->u8PaletteIdx;
    RGN_DBG(RGN_DBG_MFF, 0x2cc, "[%d]: %d", pstColorCfg->u32WinId, pstColorCfg->u8PaletteIdx);
    return 0;
}

MS_S32 HAL_RGN_MFF_SetWindow(const MHAL_RGN_MffDev_t *pstRgnMffDev, const MHAL_RGN_MffWindowConfig_t *pstWinCfg)
{
    HAL_RGN_MFF_Dev_t *pstMffDev = (HAL_RGN_MFF_Dev_t *)pstRgnMffDev;

    if (pstWinCfg->u32GroupId >= pstMffDev->u32GroupNum)
    {
        RGN_ERR(0x2d3, "Group id out of range");
        return -1;
    }
    if (pstWinCfg->u32GroupId != HAL_RGN_MFF_GetGroupId(pstRgnMffDev->stRgnDev.stRgnDevAttr.eTargetType, pstWinCfg->eMffType))
    {
        RGN_ERR(0x2d4, "Group and mff type not match");
        return -1;
    }
    pstMffDev->pastWin[pstWinCfg->u32GroupId][pstWinCfg->u32WinId].stWin = pstWinCfg->stWinCfg;
    pstMffDev->pastWin[pstWinCfg->u32GroupId][pstWinCfg->u32WinId].eMffType = pstWinCfg->eMffType;
    RGN_DBG(RGN_DBG_MFF, 0x2d7, "[%d] - ( %d, %d, %d, %d )", pstWinCfg->u32WinId, pstWinCfg->stWinCfg.u32X, pstWinCfg->stWinCfg.u32Y, pstWinCfg->stWinCfg.u32Width,
            pstWinCfg->stWinCfg.u32Height);
    return 0;
}

MS_S32 HAL_RGN_MFF_VencSetWindow(const MHAL_RGN_MffDev_t *pstRgnMffDev, const MHAL_RGN_MffWindowConfig_t *pstWinCfg)
{
    HAL_RGN_MFF_Dev_t *pstMffDev = (HAL_RGN_MFF_Dev_t *)pstRgnMffDev;

    if (pstWinCfg->u32GroupId >= pstMffDev->u32GroupNum)
    {
        RGN_ERR(0x2df, "Group id out of range");
        return -1;
    }
    if (pstWinCfg->u32GroupId != HAL_RGN_MFF_GetGroupId(pstRgnMffDev->stRgnDev.stRgnDevAttr.eTargetType, pstWinCfg->eMffType))
    {
        RGN_ERR(0x2e0, "Group and mff type not match");
        return -1;
    }
    if (pstWinCfg->eAreaType == E_MHAL_RGN_AREA_TYPE_RECT)
    {
        pstMffDev->pastWin[pstWinCfg->u32GroupId][pstWinCfg->u32WinId].eAreaType = E_MHAL_RGN_AREA_TYPE_RECT;
        pstMffDev->pastWin[pstWinCfg->u32GroupId][pstWinCfg->u32WinId].stWin = pstWinCfg->stWinCfg;
        RGN_DBG(RGN_DBG_MFF, 0x2e5, "[%d] - ( %d, %d, %d, %d )", pstWinCfg->u32WinId, pstWinCfg->stWinCfg.u32X, pstWinCfg->stWinCfg.u32Y, pstWinCfg->stWinCfg.u32Width,
                pstWinCfg->stWinCfg.u32Height);
    }
    else
    {
        pstMffDev->pastWin[pstWinCfg->u32GroupId][pstWinCfg->u32WinId].eAreaType = E_MHAL_RGN_AREA_TYPE_LINE;
        pstMffDev->pastWin[pstWinCfg->u32GroupId][pstWinCfg->u32WinId].stWinLine = pstWinCfg->stWinLineCfg;
        pstMffDev->pastWin[pstWinCfg->u32GroupId][pstWinCfg->u32WinId].stWinLine.u32Width = (pstWinCfg->stWinLineCfg.u32Width + 1) & ~1;
        RGN_DBG(RGN_DBG_MFF, 0x2ed, "[%d] - [%d, %d] [%d, %d]  %d", pstWinCfg->u32WinId, pstWinCfg->stWinLineCfg.stPointFrom.s16X, pstWinCfg->stWinLineCfg.stPointFrom.s16Y,
                pstWinCfg->stWinLineCfg.stPointTo.s16X, pstWinCfg->stWinLineCfg.stPointTo.s16Y, pstWinCfg->stWinLineCfg.u32Width);
    }
    pstMffDev->pastWin[pstWinCfg->u32GroupId][pstWinCfg->u32WinId].eMffType = pstWinCfg->eMffType;
    return 0;
}

MS_S32 HAL_RGN_MFF_SetBorder(const MHAL_RGN_MffDev_t *pstRgnMffDev, const MHAL_RGN_MffBorderConfig_t *pstBorderCfg)
{
    HAL_RGN_MFF_Dev_t *pstMffDev = (HAL_RGN_MFF_Dev_t *)pstRgnMffDev;

    if (pstBorderCfg->u32GroupId >= pstMffDev->u32GroupNum)
    {
        RGN_ERR(0x2fb, "Group id out of range");
        return -1;
    }
    pstMffDev->pastWin[pstBorderCfg->u32GroupId][pstBorderCfg->u32WinId].u32BorderSize = HAL_RGN_MFF_ALIGN_UP(pstBorderCfg->u32Size, 2);
    RGN_DBG(RGN_DBG_MFF, 0x2fd, "[%d] - %d", pstBorderCfg->u32WinId, pstBorderCfg->u32Size);
    return 0;
}

MS_S32 HAL_RGN_MFF_SetOnOff(const MHAL_RGN_MffDev_t *pstRgnMffDev, const MHAL_RGN_MffOnOffConfig_t *pstOnOffCfg)
{
    HAL_RGN_MFF_Dev_t *pstMffDev = (HAL_RGN_MFF_Dev_t *)pstRgnMffDev;

    if (pstOnOffCfg->u32GroupId >= pstMffDev->u32GroupNum)
    {
        RGN_ERR(0x305, "Group id out of range");
        return -1;
    }
    if (pstOnOffCfg->bEn && !pstMffDev->pastWin[pstOnOffCfg->u32GroupId][pstOnOffCfg->u32WinId].bEn)
    {
        pstMffDev->au32WinEnCnt[pstOnOffCfg->u32GroupId]++;
    }
    else if (!pstOnOffCfg->bEn && pstMffDev->pastWin[pstOnOffCfg->u32GroupId][pstOnOffCfg->u32WinId].bEn)
    {
        pstMffDev->au32WinEnCnt[pstOnOffCfg->u32GroupId]--;
    }
    pstMffDev->pastWin[pstOnOffCfg->u32GroupId][pstOnOffCfg->u32WinId].bEn = pstOnOffCfg->bEn;
    RGN_DBG(RGN_DBG_MFF, 0x30f, "[%d] - %d", pstOnOffCfg->u32WinId, pstOnOffCfg->bEn);
    return 0;
}

MS_S32 HAL_RGN_MFF_VencSetOnOff(const MHAL_RGN_MffDev_t *pstRgnMffDev, const MHAL_RGN_MffOnOffConfig_t *pstOnOffCfg)
{
    HAL_RGN_MFF_Dev_t *pstMffDev = (HAL_RGN_MFF_Dev_t *)pstRgnMffDev;

    if (pstOnOffCfg->u32GroupId >= pstMffDev->u32GroupNum)
    {
        RGN_ERR(0x316, "Group id out of range");
        return -1;
    }
    if (pstOnOffCfg->bEn && !pstMffDev->pastWin[pstOnOffCfg->u32GroupId][pstOnOffCfg->u32WinId].bEn)
    {
        pstMffDev->au32WinEnCnt[pstOnOffCfg->u32GroupId]++;
    }
    else if (!pstOnOffCfg->bEn && pstMffDev->pastWin[pstOnOffCfg->u32GroupId][pstOnOffCfg->u32WinId].bEn)
    {
        pstMffDev->au32WinEnCnt[pstOnOffCfg->u32GroupId]--;
    }
    pstMffDev->pastWin[pstOnOffCfg->u32GroupId][pstOnOffCfg->u32WinId].bEn = pstOnOffCfg->bEn;
    RGN_DBG(RGN_DBG_MFF, 0x320, "[%d] - %d", pstOnOffCfg->u32WinId, pstOnOffCfg->bEn);
    return 0;
}

static const MHAL_RGN_DevOps_t G_ST_SCL_DEV_OPS = {
    .fpReset = HAL_RGN_MFF_Reset,
    .fpProcess = HAL_RGN_MFF_Process,
    .fpActivate = HAL_RGN_MFF_SclActivate,
    .fpDeactivate = HAL_RGN_MFF_SclDeactivate,
};

static const MHAL_RGN_MffOps_t G_ST_SCL_MFF_OPS = {
    .fpSetWindow = HAL_RGN_MFF_SetWindow,
    .fpSetOnOff = HAL_RGN_MFF_SetOnOff,
    .fpSetColor = HAL_RGN_MFF_SetColor,
};

static const MHAL_RGN_DevOps_t G_ST_VENC_DEV_OPS = {
    .fpReset = HAL_RGN_MFF_VencReset,
    .fpProcess = HAL_RGN_MFF_VencProcess,
};

static const MHAL_RGN_MffOps_t G_ST_VENC_MFF_OPS = {
    .fpSetPalette = HAL_RGN_MFF_VencSetPalette,
    .fpSetWinBuffer = HAL_RGN_MFF_VencSetWinBuffer,
    .fpSetWindow = HAL_RGN_MFF_VencSetWindow,
    .fpSetOnOff = HAL_RGN_MFF_VencSetOnOff,
    .fpSetColor = HAL_RGN_MFF_VencSetColor,
    .fpSetBorder = HAL_RGN_MFF_SetBorder,
};

MS_S32 HAL_RGN_MFF_GetCap(MHAL_RGN_ChipCapOps_t *pstChipCapOps)
{
    pstChipCapOps->fpGetMffGroupId = HAL_RGN_MFF_GetGroupId;
    pstChipCapOps->fpGetMffGroupNum = HAL_RGN_MFF_GetGroupNum;
    pstChipCapOps->fpGetMffWinCnt = HAL_RGN_MFF_GetWinCnt;
    pstChipCapOps->fpGetMffWinBufferSize = HAL_RGN_MFF_GetWinBufferSize;
    pstChipCapOps->fpGetMffPaletteNum = HAL_RGN_MFF_GetPaletteNum;
    pstChipCapOps->fpGetMffMapPitchAlign = HAL_RGN_MFF_GetMapPitchAlign;
    pstChipCapOps->fpGetMffHAlign = HAL_RGN_MFF_GetHAlign;
    pstChipCapOps->fpGetMffVAlign = HAL_RGN_MFF_GetVAlign;
    pstChipCapOps->fpGetMffFrameMaxBorderSize = HAL_RGN_MFF_GetFrameMaxBorderSize;
    pstChipCapOps->fpIsSupportMffMosaicBlockSize = HAL_RGN_MFF_IsSupportMosaicBlockSize;
    pstChipCapOps->fpIsSupportMffMosaicDiffBlock = HAL_RGN_MFF_IsSupportMosaicDiffBlock;
    pstChipCapOps->fpIsSupportMffColorMode = HAL_RGN_MFF_IsSupportColorMode;
    pstChipCapOps->fpIsSupportMffMap = HAL_RGN_MFF_IsSupportMap;
    pstChipCapOps->fpIsSupportMffRotate = HAL_RGN_MFF_IsSupportRotate;
    return 0;
}

MHAL_RGN_Dev_t *HAL_RGN_MFF_Create(const MHAL_RGN_DevAttr_t *pstRgnDevAttr)
{
    HAL_RGN_MFF_Dev_t *pstMffDev = CamOsMemAlloc(sizeof(HAL_RGN_MFF_Dev_t));
    HAL_RGN_MFF_Win_t **ppstWin;
    MS_U32 u32GroupId;
    MS_U32 i;

    if (!pstMffDev)
    {
        RGN_ERR(0x419, "Cover Dev Alloc.");
        return NULL;
    }
    CamOsMemset(pstMffDev, 0, sizeof(HAL_RGN_MFF_Dev_t));
    switch (pstRgnDevAttr->eTargetType)
    {
        case E_MHAL_RGN_TARGET_TYPE_SCL:
        case E_MHAL_RGN_TARGET_TYPE_SCL_RDMA:
        case E_MHAL_RGN_TARGET_TYPE_SCL_ISP:
            pstMffDev->u32CoverRegBase = pstRgnDevAttr->u32Id == 0   ? HAL_RGN_MFF_REG_SCL0_BASE
                                         : pstRgnDevAttr->u32Id == 1 ? HAL_RGN_MFF_REG_SCL1_BASE
                                         : pstRgnDevAttr->u32Id == 2 ? HAL_RGN_MFF_REG_SCL2_BASE
                                                                     : HAL_RGN_MFF_REG_SCL0_BASE;
            pstMffDev->stMffDev.stRgnDev.pstOps = &G_ST_SCL_DEV_OPS;
            pstMffDev->stMffDev.pstOps = &G_ST_SCL_MFF_OPS;
            break;
        case E_MHAL_RGN_TARGET_TYPE_VENC:
            pstMffDev->u32CoverRegBase = HAL_RGN_MFF_REG_VENC_BASE;
            pstMffDev->u32CoverPltBase = HAL_RGN_MFF_REG_VENC_PLT_BASE;
            pstMffDev->u32FrameRegBase = HAL_RGN_MFF_REG_VENC_BASE;
            pstMffDev->u32FramePltBase = HAL_RGN_MFF_REG_VENC_PLT_BASE;
            pstMffDev->stMffDev.stRgnDev.pstOps = &G_ST_VENC_DEV_OPS;
            pstMffDev->stMffDev.pstOps = &G_ST_VENC_MFF_OPS;
            break;
        case E_MHAL_RGN_TARGET_TYPE_JPE:
            pstMffDev->stMffDev.stRgnDev.pstOps = &G_ST_VENC_DEV_OPS;
            pstMffDev->stMffDev.pstOps = &G_ST_VENC_MFF_OPS;
            break;
        default:
            goto FREE_DEV;
    }
    pstMffDev->u32GroupNum = HAL_RGN_MFF_GetGroupNum(pstRgnDevAttr->eTargetType);
    if (!pstMffDev->u32GroupNum)
    {
        return &pstMffDev->stMffDev.stRgnDev;
    }
    ppstWin = pstMffDev->pastWin;
    for (i = 0; i < pstMffDev->u32GroupNum; i++)
    {
        ppstWin[i] = CamOsMemAlloc(HAL_RGN_MFF_GetWinCnt(pstRgnDevAttr->eTargetType, i) * sizeof(HAL_RGN_MFF_Win_t));
        if (!ppstWin[i])
        {
            RGN_ERR(0x444, "Win Alloc.");
            goto FREE_WIN;
        }
        CamOsMemset(pstMffDev->pastWin[i], 0, HAL_RGN_MFF_GetWinCnt(pstRgnDevAttr->eTargetType, i) * sizeof(HAL_RGN_MFF_Win_t));
        if (HAL_RGN_MFF_GetPaletteNum(pstRgnDevAttr->eTargetType, i))
        {
            pstMffDev->pastPalette[i] = CamOsMemAlloc(HAL_RGN_MFF_GetPaletteNum(pstRgnDevAttr->eTargetType, i) * sizeof(MHAL_RGN_YUVPaletteEntry_t));
            if (!pstMffDev->pastPalette[i])
            {
                RGN_ERR(0x444, "Palette Alloc.");
                goto FREE_WIN;
            }
            CamOsMemset(pstMffDev->pastPalette[i], 0, HAL_RGN_MFF_GetPaletteNum(pstRgnDevAttr->eTargetType, i) * sizeof(MHAL_RGN_YUVPaletteEntry_t));
        }
    }
    u32GroupId = HAL_RGN_MFF_GetGroupId(pstRgnDevAttr->eTargetType, E_MHAL_RGN_MFF_TYPE_COVER);
    if (u32GroupId < pstMffDev->u32GroupNum)
    {
        pstMffDev->stCoverWinDev.pu32WinEnCnt = &pstMffDev->au32WinEnCnt[u32GroupId];
        pstMffDev->stCoverWinDev.u32WinNum = HAL_RGN_MFF_GetWinCnt(pstRgnDevAttr->eTargetType, u32GroupId);
        pstMffDev->stCoverWinDev.pastWin = pstMffDev->pastWin[HAL_RGN_MFF_GetGroupId(pstRgnDevAttr->eTargetType, E_MHAL_RGN_MFF_TYPE_COVER)];
        u32GroupId = HAL_RGN_MFF_GetGroupId(pstRgnDevAttr->eTargetType, E_MHAL_RGN_MFF_TYPE_COVER);
        if (HAL_RGN_MFF_GetPaletteNum(pstRgnDevAttr->eTargetType, u32GroupId))
        {
            pstMffDev->pstCoverPalette = pstMffDev->pastPalette[u32GroupId];
        }
    }
    u32GroupId = HAL_RGN_MFF_GetGroupId(pstRgnDevAttr->eTargetType, E_MHAL_RGN_MFF_TYPE_MOSAIC);
    if (u32GroupId < pstMffDev->u32GroupNum)
    {
        pstMffDev->stMosaicWinDev.pu32WinEnCnt = &pstMffDev->au32WinEnCnt[u32GroupId];
        pstMffDev->stMosaicWinDev.u32WinNum = HAL_RGN_MFF_GetWinCnt(pstRgnDevAttr->eTargetType, u32GroupId);
        pstMffDev->stMosaicWinDev.pastWin = pstMffDev->pastWin[HAL_RGN_MFF_GetGroupId(pstRgnDevAttr->eTargetType, E_MHAL_RGN_MFF_TYPE_MOSAIC)];
    }
    u32GroupId = HAL_RGN_MFF_GetGroupId(pstRgnDevAttr->eTargetType, E_MHAL_RGN_MFF_TYPE_FRAME);
    if (u32GroupId < pstMffDev->u32GroupNum)
    {
        pstMffDev->stFrameWinDev.pu32WinEnCnt = &pstMffDev->au32WinEnCnt[u32GroupId];
        pstMffDev->stFrameWinDev.u32WinNum = HAL_RGN_MFF_GetWinCnt(pstRgnDevAttr->eTargetType, u32GroupId);
        pstMffDev->stFrameWinDev.pastWin = pstMffDev->pastWin[HAL_RGN_MFF_GetGroupId(pstRgnDevAttr->eTargetType, E_MHAL_RGN_MFF_TYPE_FRAME)];
        u32GroupId = HAL_RGN_MFF_GetGroupId(pstRgnDevAttr->eTargetType, E_MHAL_RGN_MFF_TYPE_FRAME);
        if (HAL_RGN_MFF_GetPaletteNum(pstRgnDevAttr->eTargetType, u32GroupId))
        {
            pstMffDev->pstFramePalette = pstMffDev->pastPalette[u32GroupId];
        }
    }
    return &pstMffDev->stMffDev.stRgnDev;
FREE_WIN:
    for (i = 0; i < pstMffDev->u32GroupNum; i++)
    {
        if (pstMffDev->pastPalette[i])
        {
            CamOsMemRelease(pstMffDev->pastPalette[i]);
        }
        if (pstMffDev->pastWin[i])
        {
            CamOsMemRelease(pstMffDev->pastWin[i]);
        }
    }
FREE_DEV:
    CamOsMemRelease(pstMffDev);
    return NULL;
}

void HAL_RGN_MFF_Destory(const MHAL_RGN_Dev_t *pstRgnDev)
{
    HAL_RGN_MFF_Dev_t *pstMffDev = (HAL_RGN_MFF_Dev_t *)pstRgnDev;
    MS_U32 i;

    for (i = 0; i < pstMffDev->u32GroupNum; i++)
    {
        if (pstMffDev->pastPalette[i])
        {
            CamOsMemRelease(pstMffDev->pastPalette[i]);
        }
        if (pstMffDev->pastWin[i])
        {
            CamOsMemRelease(pstMffDev->pastWin[i]);
        }
    }
    CamOsMemRelease(pstMffDev);
}
