#include "hal_rgn_mff.h"
#include "../rgn_debug.h"
#include "cam_os_wrapper.h"
#include "hal_rgn_cmdq.h"

#define HAL_RGN_MFF_GROUP_MAX 3
#define HAL_RGN_MFF_REG_SCL0_BASE 0x121500
#define HAL_RGN_MFF_REG_SCL1_BASE 0x121600
#define HAL_RGN_MFF_REG_SCL2_BASE 0x121700
#define HAL_RGN_MFF_REG_SCL3_BASE 0x121800
#define HAL_RGN_MFF_REG_SCL4_BASE 0x121900
#define HAL_RGN_MFF_REG_SCL5_BASE 0x121a00
#define HAL_RGN_MFF_REG_SCL6_BASE 0x121b00
#define HAL_RGN_MFF_REG_VENC_BASE 0x168700
#define HAL_RGN_MFF_REG_JPE_BASE 0x123300
#define HAL_RGN_MFF_REG_PLT_OFFSET 0xa0
#define HAL_RGN_MFF_PALETTE_NUM 16
#define HAL_RGN_MFF_SCL_WIN_NUM 4
#define HAL_RGN_MFF_VENC_WIN_NUM 32
#define HAL_RGN_MFF_BORDER_MAX 32

#define HAL_RGN_MFF_ALIGN_UP(val, align) (((val) & ((align)-1)) ? (((val) + (align)-1) & ~((align)-1)) : (val))

typedef struct HAL_RGN_MFF_WindowSetItem_s
{
    MS_U16 u16XStart;
    MS_U16 u16YStart;
    MS_U16 u16XEnd;
    MS_U16 u16YEnd;
} HAL_RGN_MFF_WindowSetItem_t;

typedef struct HAL_RGN_MFF_Win_s
{
    MHAL_RGN_WindowConfig_t stWin;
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
            return u32GroupId == 0 ? HAL_RGN_MFF_SCL_WIN_NUM : 0;
        case E_MHAL_RGN_TARGET_TYPE_VENC:
        case E_MHAL_RGN_TARGET_TYPE_JPE:
            return u32GroupId == 0 ? HAL_RGN_MFF_VENC_WIN_NUM : 0;
        default:
            return 0;
    }
}

MS_U32 HAL_RGN_MFF_GetWinBufferSize(MHAL_RGN_TargetType_e eTargetType)
{
    switch (eTargetType)
    {
        case E_MHAL_RGN_TARGET_TYPE_VENC:
        case E_MHAL_RGN_TARGET_TYPE_JPE:
            return HAL_RGN_MFF_VENC_WIN_NUM * sizeof(HAL_RGN_MFF_WindowSetItem_t);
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
        case E_MHAL_RGN_TARGET_TYPE_JPE:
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
            return u32GroupId == 0 && eColorMode == E_MHAL_RGN_MFF_COLOR_MODE_YUV;
        case E_MHAL_RGN_TARGET_TYPE_VENC:
        case E_MHAL_RGN_TARGET_TYPE_JPE:
            return u32GroupId == 0 && eColorMode == E_MHAL_RGN_MFF_COLOR_MODE_PALETTE;
        default:
            return 0;
    }
}

MS_U32 HAL_RGN_MFF_GetMapPitchAlign(void)
{
    return 16;
}

MS_U32 HAL_RGN_MFF_GetHAlign(MHAL_RGN_TargetType_e eTargetType, MS_U32 u32GroupId, MHAL_RGN_MffBlockSize_e eBlockSize)
{
    switch (eTargetType)
    {
        case E_MHAL_RGN_TARGET_TYPE_VENC:
        case E_MHAL_RGN_TARGET_TYPE_JPE:
            return u32GroupId == 0 ? 2 : 1;
        default:
            return 1;
    }
}

MS_U32 HAL_RGN_MFF_GetVAlign(MHAL_RGN_TargetType_e eTargetType, MS_U32 u32GroupId, MHAL_RGN_MffBlockSize_e eBlockSize)
{
    switch (eTargetType)
    {
        case E_MHAL_RGN_TARGET_TYPE_VENC:
        case E_MHAL_RGN_TARGET_TYPE_JPE:
            return u32GroupId == 0 ? 2 : 1;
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
    return 0;
}

MS_U32 HAL_RGN_MFF_GetFrameMaxBorderSize(MHAL_RGN_TargetType_e eTargetType)
{
    return HAL_RGN_MFF_BORDER_MAX;
}

MS_U32 HAL_RGN_MFF_GetGroupNum(MHAL_RGN_TargetType_e eTargetType)
{
    switch (eTargetType)
    {
        case E_MHAL_RGN_TARGET_TYPE_SCL:
            return 1;
        case E_MHAL_RGN_TARGET_TYPE_VENC:
        case E_MHAL_RGN_TARGET_TYPE_JPE:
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
        case E_MHAL_RGN_TARGET_TYPE_JPE:
            return eMffType == E_MHAL_RGN_MFF_TYPE_FRAME ? 0 : 1;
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

static void _HAL_RGN_MFF_VencFrameSetPalette(const HAL_RGN_MFF_Dev_t *pstMffDev)
{
    MHAL_RGN_Cmdq_t *pstRgnCmdq = pstMffDev->stMffDev.stRgnDev.pstRgnCmdq;
    MS_U32 u32GroupId = HAL_RGN_MFF_GetGroupId(pstMffDev->stMffDev.stRgnDev.stRgnDevAttr.eTargetType, E_MHAL_RGN_MFF_TYPE_FRAME);
    MS_U8 i;

    for (i = 0; i < HAL_RGN_MFF_GetPaletteNum(pstMffDev->stMffDev.stRgnDev.stRgnDevAttr.eTargetType, u32GroupId); i++)
    {
        HAL_RGN_CMDQ_W2BMSK(pstMffDev->u32FramePltBase + i * 4, pstMffDev->pstFramePalette[i].u8Y | (pstMffDev->pstFramePalette[i].u8U << 8), 0xffff, pstRgnCmdq);
        HAL_RGN_CMDQ_W2BMSK(pstMffDev->u32FramePltBase + i * 4 + 2, pstMffDev->pstFramePalette[i].u8V, 0xffff, pstRgnCmdq);
    }
}

static void _HAL_RGN_MFF_SclSetWIn(const HAL_RGN_MFF_Dev_t *pstMffDev, const HAL_RGN_MFF_Win_t *pstWin, MS_U32 u32Index)
{
    MHAL_RGN_Cmdq_t *pstRgnCmdq = pstMffDev->stMffDev.stRgnDev.pstRgnCmdq;
    MS_U16 u16XStart = HAL_RGN_MFF_ALIGN_UP(pstWin->stWin.u32X, 4);
    MS_U16 u16YStart = HAL_RGN_MFF_ALIGN_UP(pstWin->stWin.u32Y, 2);
    MS_U16 u16XEnd = HAL_RGN_MFF_ALIGN_UP(pstWin->stWin.u32X + pstWin->stWin.u32Width, 4);
    MS_U16 u16YEnd = HAL_RGN_MFF_ALIGN_UP(pstWin->stWin.u32Y + pstWin->stWin.u32Height, 2);
    MS_U32 u32ColorVal = pstWin->u32ColorVal;
    MS_U16 u16Offset = u32Index << 4;

    HAL_RGN_CMDQ_W2BMSK(pstMffDev->u32CoverRegBase + 0x40 + u16Offset, pstWin->bEn ? 1 : 0, 0x1, pstRgnCmdq);
    if (pstWin->eColorMode == E_MHAL_RGN_MFF_COLOR_MODE_YUV)
    {
        HAL_RGN_CMDQ_W2BMSK(pstMffDev->u32CoverRegBase + 0x42 + u16Offset, u16XStart, 0x1fff, pstRgnCmdq);
        HAL_RGN_CMDQ_W2BMSK(pstMffDev->u32CoverRegBase + 0x44 + u16Offset, u16XEnd, 0x1fff, pstRgnCmdq);
        HAL_RGN_CMDQ_W2BMSK(pstMffDev->u32CoverRegBase + 0x46 + u16Offset, u16YStart, 0x1fff, pstRgnCmdq);
        HAL_RGN_CMDQ_W2BMSK(pstMffDev->u32CoverRegBase + 0x48 + u16Offset, u16YEnd, 0x1fff, pstRgnCmdq);
        HAL_RGN_CMDQ_W2BMSK(pstMffDev->u32CoverRegBase + 0x4a + u16Offset, (u32ColorVal >> 16) & 0xff, 0xff, pstRgnCmdq);
        HAL_RGN_CMDQ_W2BMSK(pstMffDev->u32CoverRegBase + 0x4a + u16Offset, u32ColorVal & 0xff00, 0xff00, pstRgnCmdq);
        HAL_RGN_CMDQ_W2BMSK(pstMffDev->u32CoverRegBase + 0x4c + u16Offset, u32ColorVal & 0xff, 0xff, pstRgnCmdq);
    }
}

static void _HAL_RGN_MFF_VencFrameSetWinBuffer(const HAL_RGN_MFF_Dev_t *pstMffDev, const HAL_RGN_MFF_Win_t *pstWin)
{
    HAL_RGN_MFF_WindowSetItem_t *pastItem = pstMffDev->stWinBuffer.pAddr;
    MS_U16 u16Index = pstWin - pstMffDev->stFrameWinDev.pastWin;

    pastItem[u16Index].u16XStart = HAL_RGN_MFF_ALIGN_UP(pstWin->stWin.u32X, 2);
    pastItem[u16Index].u16YStart = HAL_RGN_MFF_ALIGN_UP(pstWin->stWin.u32Y, 2);
    pastItem[u16Index].u16XEnd = HAL_RGN_MFF_ALIGN_UP(pstWin->stWin.u32X + pstWin->stWin.u32Width, 2);
    pastItem[u16Index].u16YEnd = HAL_RGN_MFF_ALIGN_UP(pstWin->stWin.u32Y + pstWin->stWin.u32Height, 2);
    pastItem[u16Index].u16XEnd = pastItem[u16Index].u16XEnd ? pastItem[u16Index].u16XEnd - 1 : 0;
    pastItem[u16Index].u16YEnd = pastItem[u16Index].u16YEnd ? pastItem[u16Index].u16YEnd - 1 : 0;
}

static void _HAL_RGN_MFF_VencFrameSetWIn(const HAL_RGN_MFF_Dev_t *pstMffDev, const HAL_RGN_MFF_Win_t *pstWin)
{
    MHAL_RGN_Cmdq_t *pstRgnCmdq = pstMffDev->stMffDev.stRgnDev.pstRgnCmdq;
    MS_U16 u16Index = pstWin - pstMffDev->stCoverWinDev.pastWin;
    MS_U16 u16XStart = HAL_RGN_MFF_ALIGN_UP(pstWin->stWin.u32X, 2);
    MS_U16 u16YStart = HAL_RGN_MFF_ALIGN_UP(pstWin->stWin.u32Y, 2);
    MS_U16 u16XEnd = HAL_RGN_MFF_ALIGN_UP(pstWin->stWin.u32X + pstWin->stWin.u32Width, 2);
    MS_U16 u16YEnd = HAL_RGN_MFF_ALIGN_UP(pstWin->stWin.u32Y + pstWin->stWin.u32Height, 2);

    u16XEnd = u16XEnd ? u16XEnd - 1 : 0;
    u16YEnd = u16YEnd ? u16YEnd - 1 : 0;
    HAL_RGN_CMDQ_W2BMSK(pstMffDev->u32FrameRegBase + 0x80, u16XStart, 0xffff, pstRgnCmdq);
    HAL_RGN_CMDQ_W2BMSK(pstMffDev->u32FrameRegBase + 0x82, u16YStart, 0xffff, pstRgnCmdq);
    HAL_RGN_CMDQ_W2BMSK(pstMffDev->u32FrameRegBase + 0x84, u16XEnd, 0xffff, pstRgnCmdq);
    HAL_RGN_CMDQ_W2BMSK(pstMffDev->u32FrameRegBase + 0x86, u16YEnd, 0xffff, pstRgnCmdq);
    HAL_RGN_CMDQ_W2BMSK(pstMffDev->u32FrameRegBase + 0x88, (u16Index & 0xff) | 0x100, 0x1ff, pstRgnCmdq);
    HAL_RGN_CMDQ_W2BMSK(pstMffDev->u32FrameRegBase + 0x88, 0x200, 0x200, pstRgnCmdq);
    HAL_RGN_CMDQ_W2BMSK(pstMffDev->u32FrameRegBase + 0x88, 0, 0x300, pstRgnCmdq);
}

static void _HAL_RGN_MFF_VencFrameSetDev(const HAL_RGN_MFF_Dev_t *pstMffDev)
{
    MHAL_RGN_Cmdq_t *pstRgnCmdq = pstMffDev->stMffDev.stRgnDev.pstRgnCmdq;
    MS_U16 u16BufEn = (pstMffDev->stWinBuffer.pAddr && pstMffDev->stWinBuffer.phyAddr) ? 0x10 : 0;
    MS_U16 au16Border[8] = {0};
    MS_U16 au16Color[8] = {0};
    MS_U32 u32Addr;
    int i;

    for (i = 0; i < pstMffDev->stFrameWinDev.u32WinNum && pstMffDev->stFrameWinDev.pastWin[i].bEn; i++)
    {
        au16Border[i / 4] |= (pstMffDev->stFrameWinDev.pastWin[i].u32BorderSize / 2 - 1) << ((i % 4) * 4);
        au16Color[i / 4] |= pstMffDev->stFrameWinDev.pastWin[i].u8ColorIdx << ((i % 4) * 4);
    }
    HAL_RGN_CMDQ_W2BMSK(pstMffDev->u32FrameRegBase + 0x20, au16Border[0], 0xffff, pstRgnCmdq);
    HAL_RGN_CMDQ_W2BMSK(pstMffDev->u32FrameRegBase + 0x22, au16Border[1], 0xffff, pstRgnCmdq);
    HAL_RGN_CMDQ_W2BMSK(pstMffDev->u32FrameRegBase + 0x24, au16Border[2], 0xffff, pstRgnCmdq);
    HAL_RGN_CMDQ_W2BMSK(pstMffDev->u32FrameRegBase + 0x26, au16Border[3], 0xffff, pstRgnCmdq);
    HAL_RGN_CMDQ_W2BMSK(pstMffDev->u32FrameRegBase + 0x28, au16Border[4], 0xffff, pstRgnCmdq);
    HAL_RGN_CMDQ_W2BMSK(pstMffDev->u32FrameRegBase + 0x2a, au16Border[5], 0xffff, pstRgnCmdq);
    HAL_RGN_CMDQ_W2BMSK(pstMffDev->u32FrameRegBase + 0x2c, au16Border[6], 0xffff, pstRgnCmdq);
    HAL_RGN_CMDQ_W2BMSK(pstMffDev->u32FrameRegBase + 0x2e, au16Border[7], 0xffff, pstRgnCmdq);
    HAL_RGN_CMDQ_W2BMSK(pstMffDev->u32FrameRegBase + 0x60, au16Color[0], 0xffff, pstRgnCmdq);
    HAL_RGN_CMDQ_W2BMSK(pstMffDev->u32FrameRegBase + 0x62, au16Color[1], 0xffff, pstRgnCmdq);
    HAL_RGN_CMDQ_W2BMSK(pstMffDev->u32FrameRegBase + 0x64, au16Color[2], 0xffff, pstRgnCmdq);
    HAL_RGN_CMDQ_W2BMSK(pstMffDev->u32FrameRegBase + 0x66, au16Color[3], 0xffff, pstRgnCmdq);
    HAL_RGN_CMDQ_W2BMSK(pstMffDev->u32FrameRegBase + 0x68, au16Color[4], 0xffff, pstRgnCmdq);
    HAL_RGN_CMDQ_W2BMSK(pstMffDev->u32FrameRegBase + 0x6a, au16Color[5], 0xffff, pstRgnCmdq);
    HAL_RGN_CMDQ_W2BMSK(pstMffDev->u32FrameRegBase + 0x6c, au16Color[6], 0xffff, pstRgnCmdq);
    HAL_RGN_CMDQ_W2BMSK(pstMffDev->u32FrameRegBase + 0x6e, au16Color[7], 0xffff, pstRgnCmdq);
    HAL_RGN_CMDQ_W2BMSK(pstMffDev->u32FrameRegBase + 0x10, (i << 8) | (i > 0 ? 1 : 0) | u16BufEn, 0xff11, pstRgnCmdq);
    if (u16BufEn)
    {
        u32Addr = pstMffDev->stWinBuffer.phyAddr >> 4;
        HAL_RGN_CMDQ_W2BMSK(pstMffDev->u32FrameRegBase + 0x8c, u32Addr & 0xffff, 0xffff, pstRgnCmdq);
        HAL_RGN_CMDQ_W2BMSK(pstMffDev->u32FrameRegBase + 0x8e, u32Addr >> 16, 0xffff, pstRgnCmdq);
    }
}

MS_S32 HAL_RGN_MFF_Reset(const MHAL_RGN_Dev_t *pstRgnDev, MHAL_RGN_ResetMode_e eRstMode)
{
    HAL_RGN_MFF_Dev_t *pstMffDev = (HAL_RGN_MFF_Dev_t *)pstRgnDev;

    if (eRstMode & E_MHAL_RESET_MD_SW_INIT)
    {
        _HAL_RGN_MFF_DataReset(pstMffDev);
        RGN_DBG(RGN_DBG_MFF, 353, "SW_INIT");
    }
    if (eRstMode & E_MHAL_RESET_MD_HW_INIT)
    {
        RGN_DBG(RGN_DBG_MFF, 358, "HW_INIT");
    }
    if (eRstMode & E_MHAL_RESET_MD_REG_SYNC)
    {
        RGN_DBG(RGN_DBG_MFF, 362, "REG SYNC");
    }
    if (eRstMode & E_MHAL_RESET_MD_SRAM_SYNC)
    {
        RGN_DBG(RGN_DBG_MFF, 366, "SRAM SYNC");
    }
    return 0;
}

MS_S32 HAL_RGN_MFF_Process(const MHAL_RGN_Dev_t *pstRgnDev)
{
    HAL_RGN_MFF_Dev_t *pstMffDev = (HAL_RGN_MFF_Dev_t *)pstRgnDev;
    MS_U32 i;

    pstMffDev->u16MosaicSramBase = 0;
    for (i = 0; i < pstMffDev->stCoverWinDev.u32WinNum; i++)
    {
        _HAL_RGN_MFF_SclSetWIn(pstMffDev, &pstMffDev->stCoverWinDev.pastWin[i], i);
    }
    HAL_RGN_CMDQ_RegUpdate(pstMffDev->stMffDev.stRgnDev.pstRgnCmdq);
    return 0;
}

MS_S32 HAL_RGN_MFF_VencReset(const MHAL_RGN_Dev_t *pstRgnDev, MHAL_RGN_ResetMode_e eRstMode)
{
    HAL_RGN_MFF_Dev_t *pstMffDev = (HAL_RGN_MFF_Dev_t *)pstRgnDev;

    if (eRstMode & E_MHAL_RESET_MD_SW_INIT)
    {
        _HAL_RGN_MFF_DataReset(pstMffDev);
        RGN_DBG(RGN_DBG_MFF, 398, "SW_INIT");
    }
    if (eRstMode & E_MHAL_RESET_MD_HW_INIT)
    {
        RGN_DBG(RGN_DBG_MFF, 403, "HW_INIT");
    }
    if (eRstMode & E_MHAL_RESET_MD_REG_SYNC)
    {
        RGN_DBG(RGN_DBG_MFF, 407, "REG SYNC");
    }
    if (eRstMode & E_MHAL_RESET_MD_SRAM_SYNC)
    {
        RGN_DBG(RGN_DBG_MFF, 411, "SRAM SYNC");
    }
    return 0;
}

MS_S32 HAL_RGN_MFF_VencProcess(const MHAL_RGN_Dev_t *pstRgnDev)
{
    HAL_RGN_MFF_Dev_t *pstMffDev = (HAL_RGN_MFF_Dev_t *)pstRgnDev;
    MS_U32 i;

    if (pstMffDev->stWinBuffer.pAddr && pstMffDev->stWinBuffer.phyAddr)
    {
        for (i = 0; i < pstMffDev->stFrameWinDev.u32WinNum; i++)
        {
            _HAL_RGN_MFF_VencFrameSetWinBuffer(pstMffDev, &pstMffDev->stFrameWinDev.pastWin[i]);
        }
    }
    else
    {
        for (i = 0; i < pstMffDev->stFrameWinDev.u32WinNum && pstMffDev->stFrameWinDev.pastWin[i].bEn; i++)
        {
            _HAL_RGN_MFF_VencFrameSetWIn(pstMffDev, &pstMffDev->stFrameWinDev.pastWin[i]);
        }
    }
    _HAL_RGN_MFF_VencFrameSetPalette(pstMffDev);
    _HAL_RGN_MFF_VencFrameSetDev(pstMffDev);
    HAL_RGN_CMDQ_RegUpdate(pstMffDev->stMffDev.stRgnDev.pstRgnCmdq);
    return 0;
}

MS_S32 HAL_RGN_MFF_VencSetPalette(const MHAL_RGN_MffDev_t *pstRgnMffDev, const MHAL_RGN_MffPaletteConfig_t *pstPaletteCfg)
{
    HAL_RGN_MFF_Dev_t *pstMffDev = (HAL_RGN_MFF_Dev_t *)pstRgnMffDev;

    if (pstPaletteCfg->u32GroupId >= pstMffDev->u32GroupNum)
    {
        RGN_ERR(454, "Group id out of range");
        return -1;
    }
    if (pstPaletteCfg->u8Idx >= HAL_RGN_MFF_PALETTE_NUM)
    {
        RGN_ERR(455, "Idx out of range");
        return -1;
    }
    pstMffDev->pastPalette[pstPaletteCfg->u32GroupId][pstPaletteCfg->u8Idx] = pstPaletteCfg->stEntry;
    RGN_DBG(RGN_DBG_MFF, 457, "[%d]: ( %x, %x, %x )", pstPaletteCfg->u8Idx, pstPaletteCfg->stEntry.u8Y, pstPaletteCfg->stEntry.u8U, pstPaletteCfg->stEntry.u8V);
    return 0;
}

MS_S32 HAL_RGN_MFF_SetPalette(const MHAL_RGN_MffDev_t *pstRgnMffDev, const MHAL_RGN_MffPaletteConfig_t *pstPaletteCfg)
{
    HAL_RGN_MFF_Dev_t *pstMffDev = (HAL_RGN_MFF_Dev_t *)pstRgnMffDev;

    if (pstPaletteCfg->u32GroupId >= pstMffDev->u32GroupNum)
    {
        RGN_ERR(465, "Group id out of range");
        return -1;
    }
    RGN_ERR(466, "Idx out of range");
    return -1;
}

MS_S32 HAL_RGN_MFF_VencSetWinBuffer(const MHAL_RGN_MffDev_t *pstRgnMffDev, const MHAL_RGN_BufferConfig_t *pstBufferCfg)
{
    HAL_RGN_MFF_Dev_t *pstMffDev = (HAL_RGN_MFF_Dev_t *)pstRgnMffDev;

    pstMffDev->stWinBuffer = *pstBufferCfg;
    RGN_DBG(RGN_DBG_MFF, 477, "phy: 0x%llx, vir: 0x%px", pstBufferCfg->phyAddr, pstBufferCfg->pAddr);
    return 0;
}

MS_S32 HAL_RGN_MFF_SetColor(const MHAL_RGN_MffDev_t *pstRgnMffDev, const MHAL_RGN_MffColorConfig_t *pstColorCfg)
{
    HAL_RGN_MFF_Dev_t *pstMffDev = (HAL_RGN_MFF_Dev_t *)pstRgnMffDev;

    if (pstColorCfg->u32GroupId >= pstMffDev->u32GroupNum)
    {
        RGN_ERR(485, "Group id out of range");
        return -1;
    }
    if (pstColorCfg->eColorMode == E_MHAL_RGN_MFF_COLOR_MODE_PALETTE)
    {
        RGN_ERR(488, "Idx out of range");
        return -1;
    }
    else if (pstColorCfg->eColorMode == E_MHAL_RGN_MFF_COLOR_MODE_YUV)
    {
        pstMffDev->pastWin[pstColorCfg->u32GroupId][pstColorCfg->u32WinId].u32ColorVal = pstColorCfg->u32Color;
        pstMffDev->pastWin[pstColorCfg->u32GroupId][pstColorCfg->u32WinId].eColorMode = pstColorCfg->eColorMode;
        RGN_DBG(RGN_DBG_MFF, 497, "[%d] - YUV (%d)", pstColorCfg->u32WinId, pstColorCfg->u32Color);
    }
    else
    {
        RGN_ERR(501, "Color mode %d not support\n", pstColorCfg->eColorMode);
        return -1;
    }
    return 0;
}

MS_S32 HAL_RGN_MFF_VencSetColor(const MHAL_RGN_MffDev_t *pstRgnMffDev, const MHAL_RGN_MffColorConfig_t *pstColorCfg)
{
    HAL_RGN_MFF_Dev_t *pstMffDev = (HAL_RGN_MFF_Dev_t *)pstRgnMffDev;

    if (pstColorCfg->u32GroupId >= pstMffDev->u32GroupNum)
    {
        RGN_ERR(509, "Group id out of range");
        return -1;
    }
    pstMffDev->pastWin[pstColorCfg->u32GroupId][pstColorCfg->u32WinId].u8ColorIdx = pstColorCfg->u8PaletteIdx;
    RGN_DBG(RGN_DBG_MFF, 511, "[%d]: %d", pstColorCfg->u32WinId, pstColorCfg->u8PaletteIdx);
    return 0;
}

MS_S32 HAL_RGN_MFF_SetWindow(const MHAL_RGN_MffDev_t *pstRgnMffDev, const MHAL_RGN_MffWindowConfig_t *pstWinCfg)
{
    HAL_RGN_MFF_Dev_t *pstMffDev = (HAL_RGN_MFF_Dev_t *)pstRgnMffDev;

    if (pstWinCfg->u32GroupId >= pstMffDev->u32GroupNum)
    {
        RGN_ERR(518, "Group id out of range");
        return -1;
    }
    if (pstWinCfg->u32GroupId != HAL_RGN_MFF_GetGroupId(pstRgnMffDev->stRgnDev.stRgnDevAttr.eTargetType, pstWinCfg->eMffType))
    {
        RGN_ERR(519, "Group and mff type not match");
        return -1;
    }
    pstMffDev->pastWin[pstWinCfg->u32GroupId][pstWinCfg->u32WinId].stWin = pstWinCfg->stWinCfg;
    pstMffDev->pastWin[pstWinCfg->u32GroupId][pstWinCfg->u32WinId].eMffType = pstWinCfg->eMffType;
    RGN_DBG(RGN_DBG_MFF, 522, "[%d] - ( %d, %d, %d, %d )", pstWinCfg->u32WinId, pstWinCfg->stWinCfg.u32X, pstWinCfg->stWinCfg.u32Y, pstWinCfg->stWinCfg.u32Width,
            pstWinCfg->stWinCfg.u32Height);
    return 0;
}

MS_S32 HAL_RGN_MFF_VencSetWindow(const MHAL_RGN_MffDev_t *pstRgnMffDev, const MHAL_RGN_MffWindowConfig_t *pstWinCfg)
{
    HAL_RGN_MFF_Dev_t *pstMffDev = (HAL_RGN_MFF_Dev_t *)pstRgnMffDev;

    if (pstWinCfg->u32GroupId >= pstMffDev->u32GroupNum)
    {
        RGN_ERR(530, "Group id out of range");
        return -1;
    }
    if (pstWinCfg->u32GroupId != HAL_RGN_MFF_GetGroupId(pstRgnMffDev->stRgnDev.stRgnDevAttr.eTargetType, pstWinCfg->eMffType))
    {
        RGN_ERR(531, "Group and mff type not match");
        return -1;
    }
    pstMffDev->pastWin[pstWinCfg->u32GroupId][pstWinCfg->u32WinId].stWin = pstWinCfg->stWinCfg;
    pstMffDev->pastWin[pstWinCfg->u32GroupId][pstWinCfg->u32WinId].eMffType = pstWinCfg->eMffType;
    RGN_DBG(RGN_DBG_MFF, 534, "[%d] - ( %d, %d, %d, %d )", pstWinCfg->u32WinId, pstWinCfg->stWinCfg.u32X, pstWinCfg->stWinCfg.u32Y, pstWinCfg->stWinCfg.u32Width,
            pstWinCfg->stWinCfg.u32Height);
    return 0;
}

MS_S32 HAL_RGN_MFF_VencSetBorder(const MHAL_RGN_MffDev_t *pstRgnMffDev, const MHAL_RGN_MffBorderConfig_t *pstBorderCfg)
{
    HAL_RGN_MFF_Dev_t *pstMffDev = (HAL_RGN_MFF_Dev_t *)pstRgnMffDev;

    if (pstBorderCfg->u32GroupId >= pstMffDev->u32GroupNum)
    {
        RGN_ERR(542, "Group id out of range");
        return -1;
    }
    if (pstBorderCfg->u32Size > HAL_RGN_MFF_BORDER_MAX)
    {
        RGN_ERR(543, "border size out of range");
        return -1;
    }
    pstMffDev->pastWin[pstBorderCfg->u32GroupId][pstBorderCfg->u32WinId].u32BorderSize = HAL_RGN_MFF_ALIGN_UP(pstBorderCfg->u32Size, 2);
    RGN_DBG(RGN_DBG_MFF, 545, "[%d] - %d", pstBorderCfg->u32WinId, pstBorderCfg->u32Size);
    return 0;
}

MS_S32 HAL_RGN_MFF_SetOnOff(const MHAL_RGN_MffDev_t *pstRgnMffDev, const MHAL_RGN_MffOnOffConfig_t *pstOnOffCfg)
{
    HAL_RGN_MFF_Dev_t *pstMffDev = (HAL_RGN_MFF_Dev_t *)pstRgnMffDev;

    if (pstOnOffCfg->u32GroupId >= pstMffDev->u32GroupNum)
    {
        RGN_ERR(554, "Group id out of range");
        return -1;
    }
    if (pstOnOffCfg->bEn && !pstMffDev->pastWin[0][pstOnOffCfg->u32WinId].bEn)
    {
        pstMffDev->au32WinEnCnt[pstOnOffCfg->u32GroupId]++;
    }
    else if (!pstOnOffCfg->bEn && pstMffDev->pastWin[0][pstOnOffCfg->u32WinId].bEn)
    {
        pstMffDev->au32WinEnCnt[pstOnOffCfg->u32GroupId]--;
    }
    pstMffDev->pastWin[pstOnOffCfg->u32GroupId][pstOnOffCfg->u32WinId].bEn = pstOnOffCfg->bEn;
    RGN_DBG(RGN_DBG_MFF, 564, "[%d] - %d", pstOnOffCfg->u32WinId, pstOnOffCfg->bEn);
    return 0;
}

MS_S32 HAL_RGN_MFF_VencSetOnOff(const MHAL_RGN_MffDev_t *pstRgnMffDev, const MHAL_RGN_MffOnOffConfig_t *pstOnOffCfg)
{
    HAL_RGN_MFF_Dev_t *pstMffDev = (HAL_RGN_MFF_Dev_t *)pstRgnMffDev;

    if (pstOnOffCfg->u32GroupId >= pstMffDev->u32GroupNum)
    {
        RGN_ERR(572, "Group id out of range");
        return -1;
    }
    if (pstOnOffCfg->bEn && !pstMffDev->pastWin[0][pstOnOffCfg->u32WinId].bEn)
    {
        pstMffDev->au32WinEnCnt[pstOnOffCfg->u32GroupId]++;
    }
    else if (!pstOnOffCfg->bEn && pstMffDev->pastWin[0][pstOnOffCfg->u32WinId].bEn)
    {
        pstMffDev->au32WinEnCnt[pstOnOffCfg->u32GroupId]--;
    }
    pstMffDev->pastWin[pstOnOffCfg->u32GroupId][pstOnOffCfg->u32WinId].bEn = pstOnOffCfg->bEn;
    RGN_DBG(RGN_DBG_MFF, 582, "[%d] - %d", pstOnOffCfg->u32WinId, pstOnOffCfg->bEn);
    return 0;
}

static const MHAL_RGN_DevOps_t G_ST_SCL_DEV_OPS = {
    .fpReset = HAL_RGN_MFF_Reset,
    .fpProcess = HAL_RGN_MFF_Process,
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
    .fpSetBorder = HAL_RGN_MFF_VencSetBorder,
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
        RGN_ERR(800, "Cover Dev Alloc.");
        return NULL;
    }
    CamOsMemset(pstMffDev, 0, sizeof(HAL_RGN_MFF_Dev_t));
    switch (pstRgnDevAttr->eTargetType)
    {
        case E_MHAL_RGN_TARGET_TYPE_SCL:
            pstMffDev->u32CoverRegBase = pstRgnDevAttr->u32Id == 0   ? HAL_RGN_MFF_REG_SCL0_BASE
                                         : pstRgnDevAttr->u32Id == 1 ? HAL_RGN_MFF_REG_SCL1_BASE
                                         : pstRgnDevAttr->u32Id == 2 ? HAL_RGN_MFF_REG_SCL2_BASE
                                         : pstRgnDevAttr->u32Id == 3 ? HAL_RGN_MFF_REG_SCL3_BASE
                                         : pstRgnDevAttr->u32Id == 4 ? HAL_RGN_MFF_REG_SCL4_BASE
                                         : pstRgnDevAttr->u32Id == 5 ? HAL_RGN_MFF_REG_SCL5_BASE
                                         : pstRgnDevAttr->u32Id == 6 ? HAL_RGN_MFF_REG_SCL6_BASE
                                                                     : HAL_RGN_MFF_REG_SCL0_BASE;
            pstMffDev->stMffDev.stRgnDev.pstOps = &G_ST_SCL_DEV_OPS;
            pstMffDev->stMffDev.pstOps = &G_ST_SCL_MFF_OPS;
            break;
        case E_MHAL_RGN_TARGET_TYPE_VENC:
            pstMffDev->u32FrameRegBase = HAL_RGN_MFF_REG_VENC_BASE;
            pstMffDev->u32FramePltBase = HAL_RGN_MFF_REG_VENC_BASE + HAL_RGN_MFF_REG_PLT_OFFSET;
            pstMffDev->stMffDev.stRgnDev.pstOps = &G_ST_VENC_DEV_OPS;
            pstMffDev->stMffDev.pstOps = &G_ST_VENC_MFF_OPS;
            break;
        case E_MHAL_RGN_TARGET_TYPE_JPE:
            pstMffDev->u32FrameRegBase = HAL_RGN_MFF_REG_JPE_BASE;
            pstMffDev->u32FramePltBase = HAL_RGN_MFF_REG_JPE_BASE + HAL_RGN_MFF_REG_PLT_OFFSET;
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
        if (!ppstWin)
        {
            RGN_ERR(848, "Win Alloc.");
            goto FREE_WIN;
        }
        CamOsMemset(pstMffDev->pastWin[i], 0, HAL_RGN_MFF_GetWinCnt(pstRgnDevAttr->eTargetType, i) * sizeof(HAL_RGN_MFF_Win_t));
        if (HAL_RGN_MFF_GetPaletteNum(pstRgnDevAttr->eTargetType, i))
        {
            pstMffDev->pastPalette[i] = CamOsMemAlloc(HAL_RGN_MFF_GetPaletteNum(pstRgnDevAttr->eTargetType, i) * sizeof(MHAL_RGN_YUVPaletteEntry_t));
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
