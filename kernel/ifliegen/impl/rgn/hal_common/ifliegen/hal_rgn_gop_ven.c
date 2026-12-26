#include "hal_rgn_gop.h"
#include "hal_rgn_gop_ven.h"
#include "rgn_debug.h"
#include "cam_os_wrapper.h"
#include "hal_rgn_cmdq.h"
#include "hal_rgn_ven_cmd.h"
#include "rgn_macros.h"

#define HAL_RGN_GOP_VEN_ALIGN_DOWN(val) (((val) & 1) ? (((val)-1) & ~1) : (val))
#define HAL_RGN_GOP_VEN_GWIN_NUM 8

extern void set_default_reg_ge(reg_reg_ge *reg_ge);

typedef enum
{
    E_HAL_GOP_NEW_GWIN_SRC_I8_PALETTE = 0,
    E_HAL_GOP_NEW_GWIN_SRC_I4_PALETTE = 1,
    E_HAL_GOP_NEW_GWIN_SRC_I2_PALETTE = 2,
    E_HAL_GOP_NEW_GWIN_SRC_ARGB1555 = 3,
    E_HAL_GOP_NEW_GWIN_SRC_ARGB4444 = 4,
    E_HAL_GOP_GWIN_SRC_VAL_NOTSUPPORT = 0xff,
} HAL_RGN_GOP_VenGwinSrcFormat_e;

static void _HAL_RGN_GOP_VenRegReset(const HAL_RGN_GOP_Dev_t *pstGopDev, MS_U32 u32Base, void *pCmd,
                                     void (*fpWrite4BMask)(MS_U32, MS_U16, MS_U32, MS_U32, void *))
{
    MS_U32 u32XiuBase = 0xc000;

    if (u32Base != u32XiuBase)
    {
        fpWrite4BMask(u32Base, 0xc0, 0x1000, 0x1000, pCmd);
        fpWrite4BMask(u32Base, 0xc0, 0, 0x1000, pCmd);
    }
    fpWrite4BMask(u32Base, 0x168, 0x20, 0x20, pCmd);
    fpWrite4BMask(u32Base, 0x118, pstGopDev->u32DmaThrd << 10, 0x3fc00, pCmd);
}

static void _HAL_RGN_GOP_VenSetPaletteTblByMiu(HAL_RGN_GOP_Dev_t *pstGopDev, MS_U32 u32Base, void *pCmd,
                                               void (*fpWrite4BMask)(MS_U32, MS_U16, MS_U32, MS_U32, void *))
{
    MS_U16 i;
    MS_U32 *pu32Addr = (MS_U32 *)pstGopDev->virtPaleAddr;
    MS_PHY phyAddr = pstGopDev->phyPaleAddr;
    MS_U16 u16MiuBus = 16;

    if (pstGopDev->eResetMode & E_MHAL_RESET_MD_SRAM_SYNC)
    {
        fpWrite4BMask(u32Base, 0xc0, 0x3, 0x3, pCmd);
        fpWrite4BMask(u32Base, 0xc4, phyAddr / u16MiuBus, 0xffffffff, pCmd);
        for (i = 0; i < 16; i++)
        {
            const MHAL_RGN_GopPaletteEntry_t *pstEntry = &pstGopDev->astPalette[i];

            pu32Addr[i] = (pstEntry->u8A << 24) | (pstEntry->u8R << 16) | (pstEntry->u8G << 8) | pstEntry->u8B;
        }
    }
    else
    {
        fpWrite4BMask(u32Base, 0xc4, 0, 0xffffffff, pCmd);
        fpWrite4BMask(u32Base, 0xc0, 0, 0x3, pCmd);
    }
}

static void _HAL_RGN_GOP_VenSetPaletteTbl(const HAL_RGN_GOP_Dev_t *pstGopDev, MS_U32 u32Base, void *pCmd,
                                          void (*fpWrite4BMask)(MS_U32, MS_U16, MS_U32, MS_U32, void *))
{
    MS_U16 i;

    if (pstGopDev->eResetMode & E_MHAL_RESET_MD_SRAM_SYNC)
    {
        fpWrite4BMask(u32Base, 0xc0, 0x2, 0x3, pCmd);
        for (i = 0; i < 16; i++)
        {
            const MHAL_RGN_GopPaletteEntry_t *pstEntry = &pstGopDev->astPalette[i];

            fpWrite4BMask(u32Base, 0xc8, (pstEntry->u8A << 24) | (pstEntry->u8R << 16) | (pstEntry->u8G << 8) | pstEntry->u8B, 0xffffffff, pCmd);
            fpWrite4BMask(u32Base, 0xcc, 0x2 | (i << 2), 0x3fe, pCmd);
            fpWrite4BMask(u32Base, 0xcc, 0x2 | (i << 2), 0x3fe, pCmd);
            fpWrite4BMask(u32Base, 0xcc, 0x2 | (i << 2), 0x3fe, pCmd);
            fpWrite4BMask(u32Base, 0xcc, 0, 0x2, pCmd);
            fpWrite4BMask(u32Base, 0xcc, 0, 0x2, pCmd);
            fpWrite4BMask(u32Base, 0xcc, 0, 0x2, pCmd);
        }
    }
    fpWrite4BMask(u32Base, 0xc0, 0, 0x2, pCmd);
}

static void _HAL_RGN_GOP_VenSetColorKey(const HAL_RGN_GOP_Dev_t *pstGopDev, MS_U32 u32Base, void *pCmd,
                                        void (*fpWrite4BMask)(MS_U32, MS_U16, MS_U32, MS_U32, void *))
{
    MS_BOOL bEn = pstGopDev->stColorKey.bEn;
    MS_U8 u8R = pstGopDev->stColorKey.u8R;
    MS_U8 u8G = pstGopDev->stColorKey.u8G;
    MS_U8 u8B = pstGopDev->stColorKey.u8B;

    if (bEn)
    {
        fpWrite4BMask(u32Base, 0x168, 0x40, 0x40, pCmd);
        fpWrite4BMask(u32Base, 0x168, ((u8R << 16) | (u8G << 8) | u8B) << 8, 0xffffff00, pCmd);
    }
    else
    {
        fpWrite4BMask(u32Base, 0x168, 0, 0x40, pCmd);
    }
}

static void _HAL_RGN_GOP_VenSetGwinSrcFmt(const HAL_RGN_GOP_Dev_t *pstGopDev, MS_U32 u32Base, void *pCmd,
                                          void (*fpWrite4BMask)(MS_U32, MS_U16, MS_U32, MS_U32, void *))
{
    const HAL_RGN_GOP_VenGwinSrcFormat_e aePixelFmtMapping[8] = {
        E_HAL_GOP_NEW_GWIN_SRC_ARGB1555,   E_HAL_GOP_NEW_GWIN_SRC_ARGB4444,   E_HAL_GOP_NEW_GWIN_SRC_I2_PALETTE, E_HAL_GOP_NEW_GWIN_SRC_I4_PALETTE,
        E_HAL_GOP_NEW_GWIN_SRC_I8_PALETTE, E_HAL_GOP_GWIN_SRC_VAL_NOTSUPPORT, E_HAL_GOP_GWIN_SRC_VAL_NOTSUPPORT, E_HAL_GOP_GWIN_SRC_VAL_NOTSUPPORT,
    };
    MS_U32 u32Val;

    u32Val = aePixelFmtMapping[pstGopDev->pastGwinInfo[0].ePixelFmt] | (aePixelFmtMapping[pstGopDev->pastGwinInfo[1].ePixelFmt] << 4)
             | (aePixelFmtMapping[pstGopDev->pastGwinInfo[2].ePixelFmt] << 8) | (aePixelFmtMapping[pstGopDev->pastGwinInfo[3].ePixelFmt] << 12)
             | (aePixelFmtMapping[pstGopDev->pastGwinInfo[4].ePixelFmt] << 16) | (aePixelFmtMapping[pstGopDev->pastGwinInfo[5].ePixelFmt] << 20)
             | (aePixelFmtMapping[pstGopDev->pastGwinInfo[6].ePixelFmt] << 24) | (aePixelFmtMapping[pstGopDev->pastGwinInfo[7].ePixelFmt] << 28);
    fpWrite4BMask(u32Base, 0x11c, u32Val, 0xffffffff, pCmd);
}

static void _HAL_RGN_GOP_VenSetGwinPaletteIdx(const HAL_RGN_GOP_Dev_t *pstGopDev, MS_U32 u32Base, void *pCmd,
                                              void (*fpWrite4BMask)(MS_U32, MS_U16, MS_U32, MS_U32, void *))
{
    MS_U32 u32Val;
    MS_U32 u32Mask = 0x3f3f3f3f;

    u32Val = ((pstGopDev->pastGwinInfo[0].u8PaletteIdx & 0xf) << 24) | ((pstGopDev->pastGwinInfo[1].u8PaletteIdx & 0xf) << 16)
             | ((pstGopDev->pastGwinInfo[2].u8PaletteIdx & 0xf) << 8) | (pstGopDev->pastGwinInfo[3].u8PaletteIdx & 0xf);
    fpWrite4BMask(u32Base, 0x160, u32Val, u32Mask, pCmd);
    u32Val = ((pstGopDev->pastGwinInfo[4].u8PaletteIdx & 0xf) << 24) | ((pstGopDev->pastGwinInfo[5].u8PaletteIdx & 0xf) << 16)
             | ((pstGopDev->pastGwinInfo[6].u8PaletteIdx & 0xf) << 8) | (pstGopDev->pastGwinInfo[7].u8PaletteIdx & 0xf);
    fpWrite4BMask(u32Base, 0x164, u32Val, u32Mask, pCmd);
}

static void _HAL_RGN_GOP_VenSetGwinSize(const HAL_RGN_GOP_Dev_t *pstGopDev, MS_U32 u32Base, void *pCmd,
                                        void (*fpWrite4BMask)(MS_U32, MS_U16, MS_U32, MS_U32, void *))
{
    MS_U16 u16MiuBus = 16;
    MS_U16 u16HStart;
    MS_U16 u16VStart;
    MS_U16 u16HEnd;
    MS_U16 u16VEnd;
    MS_U32 u32Val;
    MS_U8 i;

    for (i = 0; i < pstGopDev->u8GwinNum; i++)
    {
        u16HStart = pstGopDev->pastGwinInfo[i].stSrcWinCfg.u32X;
        u16VStart = pstGopDev->pastGwinInfo[i].stSrcWinCfg.u32Y;
        u16HEnd = pstGopDev->pastGwinInfo[i].stSrcWinCfg.u32X + pstGopDev->pastGwinInfo[i].stSrcWinCfg.u32Width;
        u16VEnd = pstGopDev->pastGwinInfo[i].stSrcWinCfg.u32Y + pstGopDev->pastGwinInfo[i].stSrcWinCfg.u32Height;
        u16HEnd = u16HEnd ? u16HEnd - 1 : 0;
        u16VEnd = u16VEnd ? u16VEnd - 1 : 0;
        u32Val = u16HEnd | (u16HStart << 16);
        fpWrite4BMask(u32Base, 0xd8 + i * 8, u32Val, 0xffffffff, pCmd);
        u32Val = u16VEnd | (u16VStart << 16);
        fpWrite4BMask(u32Base, 0xdc + i * 8, u32Val, 0xffffffff, pCmd);
    }
    for (i = 0; i < pstGopDev->u8GwinNum / 2; i++)
    {
        u32Val = (pstGopDev->pastGwinInfo[i * 2 + 1].u32Stride / u16MiuBus) | ((pstGopDev->pastGwinInfo[i * 2].u32Stride / u16MiuBus) << 16);
        fpWrite4BMask(u32Base, 0x140 + i * 4, u32Val, 0x7fff7fff, pCmd);
    }
}

static void _HAL_RGN_GOP_VenSetGwinBuffer(const HAL_RGN_GOP_Dev_t *pstGopDev, MS_U32 u32Base, void *pCmd,
                                          void (*fpWrite4BMask)(MS_U32, MS_U16, MS_U32, MS_U32, void *))
{
    MS_U32 u32TempVal;
    MS_U16 u16MiuBus = 16;
    MS_U8 i;

    for (i = 0; i < pstGopDev->u8GwinNum; i++)
    {
        u32TempVal = pstGopDev->pastGwinInfo[i].phyAddr / u16MiuBus;
        fpWrite4BMask(u32Base, 0x120 + i * 4, u32TempVal, 0xffffffff, pCmd);
    }
}

static void _HAL_RGN_GOP_VenSetGwinEnable(const HAL_RGN_GOP_Dev_t *pstGopDev, MS_U32 u32Base, void *pCmd,
                                          void (*fpWrite4BMask)(MS_U32, MS_U16, MS_U32, MS_U32, void *))
{
    MS_U32 u32Val;
    MS_U32 u32Mask = 0x88888888;

    u32Val = (pstGopDev->pastGwinInfo[0].bEn << 31) | (pstGopDev->pastGwinInfo[1].bEn << 27) | (pstGopDev->pastGwinInfo[2].bEn << 23)
             | (pstGopDev->pastGwinInfo[3].bEn << 19) | (pstGopDev->pastGwinInfo[4].bEn << 15) | (pstGopDev->pastGwinInfo[5].bEn << 11)
             | (pstGopDev->pastGwinInfo[6].bEn << 7) | (pstGopDev->pastGwinInfo[7].bEn << 3);
    fpWrite4BMask(u32Base, 0xd4, u32Val, u32Mask, pCmd);
}

static void _HAL_RGN_GOP_VenSetGwinAlpha(const HAL_RGN_GOP_Dev_t *pstGopDev, MS_U32 u32Base, void *pCmd,
                                         void (*fpWrite4BMask)(MS_U32, MS_U16, MS_U32, MS_U32, void *))
{
    MS_U32 u32Val;
    MS_U32 u32Mask;
    MS_U8 i;

    u32Mask = 0x40404040;
    u32Val = pstGopDev->pastGwinInfo[0].eAlphaType == E_MHAL_GOP_GWIN_ALPHA_CONSTANT ? 0 : 0x40000000;
    u32Val |= pstGopDev->pastGwinInfo[1].eAlphaType == E_MHAL_GOP_GWIN_ALPHA_CONSTANT ? 0 : 0x400000;
    u32Val |= pstGopDev->pastGwinInfo[2].eAlphaType == E_MHAL_GOP_GWIN_ALPHA_CONSTANT ? 0 : 0x4000;
    u32Val |= pstGopDev->pastGwinInfo[3].eAlphaType == E_MHAL_GOP_GWIN_ALPHA_CONSTANT ? 0 : 0x40;
    fpWrite4BMask(u32Base, 0x160, u32Val, u32Mask, pCmd);
    u32Val = pstGopDev->pastGwinInfo[4].eAlphaType == E_MHAL_GOP_GWIN_ALPHA_CONSTANT ? 0 : 0x40000000;
    u32Val |= pstGopDev->pastGwinInfo[5].eAlphaType == E_MHAL_GOP_GWIN_ALPHA_CONSTANT ? 0 : 0x400000;
    u32Val |= pstGopDev->pastGwinInfo[6].eAlphaType == E_MHAL_GOP_GWIN_ALPHA_CONSTANT ? 0 : 0x4000;
    u32Val |= pstGopDev->pastGwinInfo[7].eAlphaType == E_MHAL_GOP_GWIN_ALPHA_CONSTANT ? 0 : 0x40;
    fpWrite4BMask(u32Base, 0x164, u32Val, u32Mask, pCmd);
    u32Mask = 0xffffffff;
    for (i = 0; i < pstGopDev->u8GwinNum / 2; i++)
    {
        if (pstGopDev->pastGwinInfo[i * 2].eAlphaType == E_MHAL_GOP_GWIN_ALPHA_CONSTANT)
        {
            u32Val = pstGopDev->pastGwinInfo[i * 2].u8ConstAlphaVal << 24;
        }
        else
        {
            u32Val = (pstGopDev->pastGwinInfo[i * 2].au8Argb1555AlphaVal[0] << 24) | (pstGopDev->pastGwinInfo[i * 2].au8Argb1555AlphaVal[1] << 16);
        }
        if (pstGopDev->pastGwinInfo[i * 2 + 1].eAlphaType == E_MHAL_GOP_GWIN_ALPHA_CONSTANT)
        {
            u32Val |= pstGopDev->pastGwinInfo[i * 2 + 1].u8ConstAlphaVal << 8;
        }
        else
        {
            u32Val |= (pstGopDev->pastGwinInfo[i * 2 + 1].au8Argb1555AlphaVal[0] << 8) | pstGopDev->pastGwinInfo[i * 2 + 1].au8Argb1555AlphaVal[1];
        }
        fpWrite4BMask(u32Base, 0x150 + i * 4, u32Val, u32Mask, pCmd);
    }
}

static void _HAL_RGN_GOP_VenDoProcess(HAL_RGN_GOP_Dev_t *pstGopDev, MI_U32 u32Base, void *pCmd,
                                      void (*fpWrite4BMask)(MS_U32, MS_U16, MS_U32, MS_U32, void *))
{
    if (pstGopDev->eResetMode & E_MHAL_RESET_MD_HW_INIT)
    {
        _HAL_RGN_GOP_VenRegReset(pstGopDev, u32Base, pCmd, fpWrite4BMask);
    }
    if (pstGopDev->phyPaleAddr && pstGopDev->virtPaleAddr)
    {
        _HAL_RGN_GOP_VenSetPaletteTblByMiu(pstGopDev, u32Base, pCmd, fpWrite4BMask);
    }
    else
    {
        _HAL_RGN_GOP_VenSetPaletteTbl(pstGopDev, u32Base, pCmd, fpWrite4BMask);
    }
    _HAL_RGN_GOP_VenSetColorKey(pstGopDev, u32Base, pCmd, fpWrite4BMask);
    _HAL_RGN_GOP_VenSetGwinSize(pstGopDev, u32Base, pCmd, fpWrite4BMask);
    _HAL_RGN_GOP_VenSetGwinAlpha(pstGopDev, u32Base, pCmd, fpWrite4BMask);
    _HAL_RGN_GOP_VenSetGwinBuffer(pstGopDev, u32Base, pCmd, fpWrite4BMask);
    _HAL_RGN_GOP_VenSetGwinPaletteIdx(pstGopDev, u32Base, pCmd, fpWrite4BMask);
    _HAL_RGN_GOP_VenSetGwinSrcFmt(pstGopDev, u32Base, pCmd, fpWrite4BMask);
    _HAL_RGN_GOP_VenSetGwinEnable(pstGopDev, u32Base, pCmd, fpWrite4BMask);
}

static void _HAL_RGN_GOP_VenSetGwinAlign(const struct HAL_RGN_GOP_Dev_s *pstGopDev, HAL_RGN_GOP_GwinInfo_t *pstGwinInfo)
{
    pstGwinInfo->stSrcWinCfg.u32X = HAL_RGN_GOP_VEN_ALIGN_DOWN(pstGwinInfo->stSrcWinCfg.u32X);
    pstGwinInfo->stSrcWinCfg.u32Y = HAL_RGN_GOP_VEN_ALIGN_DOWN(pstGwinInfo->stSrcWinCfg.u32Y);
    pstGwinInfo->stSrcWinCfg.u32Width = HAL_RGN_GOP_VEN_ALIGN_DOWN(pstGwinInfo->stSrcWinCfg.u32Width);
    pstGwinInfo->stSrcWinCfg.u32Height = HAL_RGN_GOP_VEN_ALIGN_DOWN(pstGwinInfo->stSrcWinCfg.u32Height);
}

static void _HAL_RGN_GOP_VenProcess(struct HAL_RGN_GOP_Dev_s *pstGopDev)
{
    if (pstGopDev->stGopDev.stRgnDev.pstCmdBuf && pstGopDev->stGopDev.stRgnDev.pstCmdBuf->phyCmdBuf && pstGopDev->stGopDev.stRgnDev.pstCmdBuf->virtCmdBuf)
    {
        HAL_RGN_VEN_CmdMiu_t stCmdMiu;
        MS_U32 u32XiuBase = 0xc000;

        CamOsMemset(&stCmdMiu, 0, sizeof(stCmdMiu));
        stCmdMiu.pstCmdBuf = pstGopDev->stGopDev.stRgnDev.pstCmdBuf;
        set_default_reg_ge(&stCmdMiu.stRegGe);
        pstGopDev->phyPaleAddr = pstGopDev->stGopDev.stRgnDev.pstCmdBuf->phyCmdBuf + 560;
        pstGopDev->virtPaleAddr = pstGopDev->stGopDev.stRgnDev.pstCmdBuf->virtCmdBuf + 560;
        _HAL_RGN_GOP_VenDoProcess(pstGopDev, u32XiuBase, &stCmdMiu, HAL_RGN_VEN_CmdMiuW4BMSK);
        RGN_DBG(RGN_DBG_GOP, 441, "Cmd:%d", pstGopDev->stGopDev.stRgnDev.pstCmdBuf->u32UsedSize);
    }
    else
    {
        MHAL_RGN_Cmdq_t *pstCmdq = pstGopDev->stGopDev.stRgnDev.pstRgnCmdq;

        pstGopDev->phyPaleAddr = 0;
        pstGopDev->virtPaleAddr = 0;
        _HAL_RGN_GOP_VenDoProcess(pstGopDev, pstGopDev->u32GopRegBase, pstCmdq, HAL_RGN_VEN_CmdCmdqW4BMSK);
    }
}

MS_S32 HAL_RGN_GOP_VenCreate(HAL_RGN_GOP_Dev_t *pstGopDev, const MHAL_RGN_DevAttr_t *pstRgnDevAttr)
{
    MS_U32 u32GopId = pstRgnDevAttr->u32Id;

    pstGopDev->u32GopRegBase = u32GopId == 0 ? 0x1a7300 : 0;
    pstGopDev->u32OsdRegBase = 0;
    pstGopDev->u8GwinNum = HAL_RGN_GOP_VEN_GWIN_NUM;
    pstGopDev->pastGwinInfo = CamOsMemAlloc(pstGopDev->u8GwinNum * sizeof(HAL_RGN_GOP_GwinInfo_t));
    if (!pstGopDev->pastGwinInfo)
    {
        RGN_ERR(467, "Gop Win Alloc.");
        return -1;
    }
    CamOsMemset(pstGopDev->pastGwinInfo, 0, pstGopDev->u8GwinNum * sizeof(HAL_RGN_GOP_GwinInfo_t));
    pstGopDev->stGopOps.fpSetGwinSize = _HAL_RGN_GOP_VenSetGwinAlign;
    pstGopDev->stGopOps.fpProcess = _HAL_RGN_GOP_VenProcess;
    return 0;
}

void HAL_RGN_GOP_VenDestory(HAL_RGN_GOP_Dev_t *pstGopDev)
{
    CamOsMemRelease(pstGopDev->pastGwinInfo);
}
