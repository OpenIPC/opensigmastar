#include "hal_rgn_mff.h"
#include "hal_rgn_mff_ven.h"
#include "rgn_debug.h"
#include "cam_os_wrapper.h"
#include "ge_header.h"
#include "hal_rgn_cmdq.h"
#include "hal_rgn_ven_cmd.h"
#include "rgn_macros.h"

extern void set_default_reg_ge(reg_reg_ge *reg_ge);

struct HAL_RGN_MFF_VenWindowSetItem_s
{
    union
    {
        MHAL_RGN_PointS16_t astInCoord[4];
        MI_U64 au64Rev0[2];
    };
    union
    {
        struct
        {
            MS_U64 Reserved : 21;
            MS_U64 Idx : 4;
            MS_U64 Width : 4;
            MS_U64 Type : 1;
            MS_U64 CosVal : 17;
            MS_U64 SinVal : 17;
            MS_U64 XStart : 16;
            MS_U64 YStart : 16;
            MS_U64 XEnd : 16;
            MS_U64 YEnd : 16;
        } stLineSet;
        MI_U64 au64Rev1[2];
    };
};
typedef struct HAL_RGN_MFF_VenWindowSetItem_s HAL_RGN_MFF_VenWindowSetItem_t;

static void _HAL_RGN_MFF_VenFrameSetPalette(const HAL_RGN_MFF_Dev_t *pstMffDev, MS_U32 u32Base, void *pCmd,
                                            void (*fpWrite4BMask)(MS_U32, MS_U16, MS_U32, MS_U32, void *))
{
    MS_U8 u8Idx;
    MS_U32 u32Val;

    for (u8Idx = 0; u8Idx < 16; u8Idx++)
    {
        u32Val = (pstMffDev->pstFramePalette[u8Idx].u8V << 16) | (pstMffDev->pstFramePalette[u8Idx].u8U << 8) | pstMffDev->pstFramePalette[u8Idx].u8Y;
        fpWrite4BMask(u32Base, 0x3c + u8Idx * 4, u32Val, 0xffffff, pCmd);
    }
}

static void _HAL_RGN_MFF_VenCoverFrameSetDev(HAL_RGN_MFF_Dev_t *pstMffDev, MS_U32 u32Base, void *pCmd,
                                             void (*fpWrite4BMask)(MS_U32, MS_U16, MS_U32, MS_U32, void *))
{
    MS_U32 u32Val;
    MS_U16 u16MiuBus = 16;

    if (pstMffDev->stWinBuffer.phyAddr && pstMffDev->stWinBuffer.pAddr)
    {
        MS_PHY phyAddr = pstMffDev->stWinBuffer.phyAddr;

        u32Val = *pstMffDev->stCoverWinDev.pu32WinEnCnt | 0x200;
        fpWrite4BMask(u32Base, 0x10, u32Val, 0x2ff, pCmd);
        fpWrite4BMask(u32Base, 0x14, phyAddr / u16MiuBus, 0xffffffff, pCmd);
    }
    else
    {
        u32Val = *pstMffDev->stCoverWinDev.pu32WinEnCnt;
        fpWrite4BMask(u32Base, 0x10, u32Val, 0x2ff, pCmd);
    }
}

static void _HAL_RGN_MFF_VenGetCoverFrameWin(const MHAL_RGN_MffWindowConfig_t *pstWin, MHAL_RGN_PointS16_t *pastInCoord,
                                             MHAL_RGN_OutCoordInfo_t *pstOutCoord)
{
    MS_U16 u16XStart;
    MS_U16 u16YStart;
    MS_U16 u16XEnd;
    MS_U16 u16YEnd;

    CamOsMemset(pastInCoord, 0, sizeof(MHAL_RGN_PointS16_t) * 4);
    CamOsMemset(pstOutCoord, 0, sizeof(MHAL_RGN_OutCoordInfo_t));
    if (pstWin->eAreaType == E_MHAL_RGN_AREA_TYPE_LINE)
    {
        GE_HEADER_GetRectCoords(&pstWin->stLine, pastInCoord);
        if (GE_HEADER_CffConvertCoordAlg(pastInCoord, pstOutCoord))
        {
            CamOsPrintf("GE_HEADER_CffConvertCoordAlg failed.\n");
        }
    }
    else
    {
        u16XStart = pstWin->stRect.u32X;
        u16YStart = pstWin->stRect.u32Y;
        u16XEnd = pstWin->stRect.u32X + pstWin->stRect.u32Width;
        u16YEnd = pstWin->stRect.u32Y + pstWin->stRect.u32Height;
        if (u16XEnd)
        {
            u16XEnd--;
        }
        if (u16YEnd)
        {
            u16YEnd--;
        }
        pastInCoord[0].s16X = u16XStart;
        pastInCoord[0].s16Y = u16YStart;
        pastInCoord[1].s16X = u16XEnd;
        pastInCoord[1].s16Y = u16YStart;
        pastInCoord[2].s16X = u16XEnd;
        pastInCoord[2].s16Y = u16YEnd;
        pastInCoord[3].s16X = u16XStart;
        pastInCoord[3].s16Y = u16YEnd;
        pstOutCoord->s32SinVal = 0;
        pstOutCoord->s32CosVal = 0;
        pstOutCoord->stStart.s16X = u16XStart;
        pstOutCoord->stStart.s16Y = u16YStart;
        pstOutCoord->stEnd.s16X = u16XEnd;
        pstOutCoord->stEnd.s16Y = u16YEnd;
    }
}

static void _HAL_RGN_MFF_VenCoverFrameSetWin(const HAL_RGN_MFF_Dev_t *pstMffDev, const MHAL_RGN_MffWindowConfig_t *pstWin, MS_U32 u32Base,
                                             void *pCmd, void (*fpWrite4BMask)(MS_U32, MS_U16, MS_U32, MS_U32, void *))
{
    MS_U16 u16WinIdx = pstWin - pstMffDev->stCoverWinDev.pastWin;
    MHAL_RGN_PointS16_t astInCoord[4];
    MHAL_RGN_OutCoordInfo_t stOutCoord;
    MS_U16 u16MffType = pstWin->eMffType == E_MHAL_RGN_MFF_TYPE_COVER ? 1 : 0;
    MS_U16 u16BorderSize = pstWin->u16BorderSize < 2 ? 2 : pstWin->u16BorderSize;
    MS_U8 u8ColorIdx = pstWin->u8PaletteIdx;
    MS_U32 *pu32Val;

    if (pstWin->eAreaType != E_MHAL_RGN_AREA_TYPE_LINE)
    {
        u16BorderSize = (u16BorderSize & 1) ? ((u16BorderSize + 1) & ~1) : u16BorderSize;
    }
    u16BorderSize = (u16BorderSize & 0xf) - 1;
    _HAL_RGN_MFF_VenGetCoverFrameWin(pstWin, astInCoord, &stOutCoord);
    pu32Val = (MS_U32 *)&stOutCoord.stStart;
    fpWrite4BMask(u32Base, 0x18, *pu32Val, 0xffffffff, pCmd);
    pu32Val = (MS_U32 *)&stOutCoord.stEnd;
    fpWrite4BMask(u32Base, 0x1c, *pu32Val, 0xffffffff, pCmd);
    pu32Val = (MS_U32 *)&astInCoord[0];
    fpWrite4BMask(u32Base, 0x20, *pu32Val, 0xffffffff, pCmd);
    pu32Val = (MS_U32 *)&astInCoord[3];
    fpWrite4BMask(u32Base, 0x24, *pu32Val, 0xffffffff, pCmd);
    pu32Val = (MS_U32 *)&astInCoord[1];
    fpWrite4BMask(u32Base, 0x28, *pu32Val, 0xffffffff, pCmd);
    pu32Val = (MS_U32 *)&astInCoord[2];
    fpWrite4BMask(u32Base, 0x2c, *pu32Val, 0xffffffff, pCmd);
    fpWrite4BMask(u32Base, 0x30, stOutCoord.s32SinVal, 0xffffffff, pCmd);
    fpWrite4BMask(u32Base, 0x34, stOutCoord.s32CosVal, 0xffffffff, pCmd);
    fpWrite4BMask(u32Base, 0x38, u8ColorIdx | (u16BorderSize << 4) | (u16MffType << 8) | (u16WinIdx << 13) | 0x1000, 0x1ff1ff, pCmd);
    RGN_DBG(RGN_DBG_MFF, 231, "[%d] top(%d, %d) left(%d, %d) right(%d, %d) down(%d, %d)", u16WinIdx, astInCoord[0].s16X, astInCoord[0].s16Y,
            astInCoord[3].s16X, astInCoord[3].s16Y, astInCoord[1].s16X, astInCoord[1].s16Y, astInCoord[2].s16X, astInCoord[2].s16Y);
    RGN_DBG(RGN_DBG_MFF, 234, "End(%d, %d) Start(%d, %d)  Sin:%d, Cos:%d, Type:%d, Width:%d, Idx:%d", stOutCoord.stEnd.s16X, stOutCoord.stEnd.s16Y,
            stOutCoord.stStart.s16X, stOutCoord.stStart.s16Y, stOutCoord.s32SinVal, stOutCoord.s32CosVal, u16MffType, u16BorderSize, u8ColorIdx);
}

static void _HAL_RGN_MFF_VenCoverFrameSetWinBuffer(const HAL_RGN_MFF_Dev_t *pstMffDev, const MHAL_RGN_MffWindowConfig_t *pstWin)
{
    void *pWinBuffer = pstMffDev->stWinBuffer.pAddr;
    HAL_RGN_MFF_VenWindowSetItem_t *pstWinLineSetItem = pWinBuffer;
    MS_U16 u16WinIdx = pstWin - pstMffDev->stCoverWinDev.pastWin;
    MHAL_RGN_PointS16_t astInCoord[4];
    MHAL_RGN_OutCoordInfo_t stOutCoord;
    MS_U16 u16MffType = pstWin->eMffType == E_MHAL_RGN_MFF_TYPE_COVER ? 1 : 0;
    MS_U16 u16BorderSize = pstWin->u16BorderSize < 2 ? 2 : pstWin->u16BorderSize;
    MS_U8 u8ColorIdx = pstWin->u8PaletteIdx;

    if (pstWin->eAreaType != E_MHAL_RGN_AREA_TYPE_LINE)
    {
        u16BorderSize = (u16BorderSize & 1) ? ((u16BorderSize + 1) & ~1) : u16BorderSize;
    }
    u16BorderSize = (u16BorderSize & 0xf) - 1;
    _HAL_RGN_MFF_VenGetCoverFrameWin(pstWin, astInCoord, &stOutCoord);
    pstWinLineSetItem[u16WinIdx].astInCoord[0].s16X = astInCoord[2].s16X;
    pstWinLineSetItem[u16WinIdx].astInCoord[0].s16Y = astInCoord[2].s16Y;
    pstWinLineSetItem[u16WinIdx].astInCoord[1].s16X = astInCoord[1].s16X;
    pstWinLineSetItem[u16WinIdx].astInCoord[1].s16Y = astInCoord[1].s16Y;
    pstWinLineSetItem[u16WinIdx].astInCoord[2].s16X = astInCoord[3].s16X;
    pstWinLineSetItem[u16WinIdx].astInCoord[2].s16Y = astInCoord[3].s16Y;
    pstWinLineSetItem[u16WinIdx].astInCoord[3].s16X = astInCoord[0].s16X;
    pstWinLineSetItem[u16WinIdx].astInCoord[3].s16Y = astInCoord[0].s16Y;
    pstWinLineSetItem[u16WinIdx].stLineSet.Reserved = 0;
    pstWinLineSetItem[u16WinIdx].stLineSet.Idx = u8ColorIdx;
    pstWinLineSetItem[u16WinIdx].stLineSet.Width = u16BorderSize;
    pstWinLineSetItem[u16WinIdx].stLineSet.Type = u16MffType;
    pstWinLineSetItem[u16WinIdx].stLineSet.CosVal = stOutCoord.s32CosVal;
    pstWinLineSetItem[u16WinIdx].stLineSet.SinVal = stOutCoord.s32SinVal;
    pstWinLineSetItem[u16WinIdx].stLineSet.XStart = stOutCoord.stStart.s16X;
    pstWinLineSetItem[u16WinIdx].stLineSet.YStart = stOutCoord.stStart.s16Y;
    pstWinLineSetItem[u16WinIdx].stLineSet.XEnd = stOutCoord.stEnd.s16X;
    pstWinLineSetItem[u16WinIdx].stLineSet.YEnd = stOutCoord.stEnd.s16Y;
    RGN_DBG(RGN_DBG_MFF, 293, "[%d]  0x%016llX %016llX %016llX %016llX", u16WinIdx, pstWinLineSetItem[u16WinIdx].au64Rev0[1],
            pstWinLineSetItem[u16WinIdx].au64Rev0[0], pstWinLineSetItem[u16WinIdx].au64Rev1[1], pstWinLineSetItem[u16WinIdx].au64Rev1[0]);
    RGN_DBG(RGN_DBG_MFF, 296, "top(%d, %d) left(%d, %d) right(%d, %d) down(%d, %d)", astInCoord[0].s16X, astInCoord[0].s16Y, astInCoord[3].s16X,
            astInCoord[3].s16Y, astInCoord[1].s16X, astInCoord[1].s16Y, astInCoord[2].s16X, astInCoord[2].s16Y);
    RGN_DBG(RGN_DBG_MFF, 299, "End(%d, %d) Start(%d, %d)  Sin:%d, Cos:%d, Type:%d, Width:%d, Idx:%d", stOutCoord.stEnd.s16X, stOutCoord.stEnd.s16Y,
            stOutCoord.stStart.s16X, stOutCoord.stStart.s16Y, stOutCoord.s32SinVal, stOutCoord.s32CosVal, u16MffType, u16BorderSize, u8ColorIdx);
}

static void _HAL_RGN_MFF_VenSetCoverFrameEnable(MS_BOOL bEn, MS_U32 u32Base, void *pCmd, void (*fpWrite4BMask)(MS_U32, MS_U16, MS_U32, MS_U32, void *))
{
    if (bEn)
    {
        fpWrite4BMask(u32Base, 0x10, 0x800, 0x800, pCmd);
    }
    else
    {
        fpWrite4BMask(u32Base, 0x10, 0, 0x800, pCmd);
    }
}

static void _HAL_RGN_MFF_VenDoProcess(HAL_RGN_MFF_Dev_t *pstMffDev, MS_U32 u32Base, void *pCmd,
                                      void (*fpWrite4BMask)(MS_U32, MS_U16, MS_U32, MS_U32, void *))
{
    MS_U32 i;

    if (*pstMffDev->stCoverWinDev.pu32WinEnCnt)
    {
        _HAL_RGN_MFF_VenSetCoverFrameEnable(1, u32Base, pCmd, fpWrite4BMask);
        _HAL_RGN_MFF_VenCoverFrameSetDev(pstMffDev, u32Base, pCmd, fpWrite4BMask);
        if (pstMffDev->stWinBuffer.pAddr && pstMffDev->stWinBuffer.phyAddr)
        {
            for (i = 0; i < pstMffDev->stCoverWinDev.u32WinNum; i++)
            {
                if (!pstMffDev->stCoverWinDev.pastWin[i].bEn)
                {
                    break;
                }
                _HAL_RGN_MFF_VenCoverFrameSetWinBuffer(pstMffDev, &pstMffDev->stCoverWinDev.pastWin[i]);
            }
        }
        else
        {
            for (i = 0; i < pstMffDev->stCoverWinDev.u32WinNum; i++)
            {
                if (!pstMffDev->stCoverWinDev.pastWin[i].bEn)
                {
                    break;
                }
                _HAL_RGN_MFF_VenCoverFrameSetWin(pstMffDev, &pstMffDev->stCoverWinDev.pastWin[i], u32Base, pCmd, fpWrite4BMask);
            }
        }
        _HAL_RGN_MFF_VenFrameSetPalette(pstMffDev, u32Base, pCmd, fpWrite4BMask);
    }
    else
    {
        _HAL_RGN_MFF_VenSetCoverFrameEnable(0, u32Base, pCmd, fpWrite4BMask);
    }
}

void HAL_RGN_MFF_VenProcess(HAL_RGN_MFF_Dev_t *pstMffDev)
{
    if (pstMffDev->stMffDev.stRgnDev.pstCmdBuf && pstMffDev->stMffDev.stRgnDev.pstCmdBuf->virtCmdBuf && pstMffDev->stMffDev.stRgnDev.pstCmdBuf->phyCmdBuf)
    {
        HAL_RGN_VEN_CmdMiu_t stCmdMiu;
        MS_U32 u32MiuBase = 0xc000;

        CamOsMemset(&stCmdMiu, 0, sizeof(stCmdMiu));
        stCmdMiu.pstCmdBuf = pstMffDev->stMffDev.stRgnDev.pstCmdBuf;
        set_default_reg_ge(&stCmdMiu.stRegGe);
        pstMffDev->stWinBuffer.phyAddr = pstMffDev->stMffDev.stRgnDev.pstCmdBuf->phyCmdBuf + 624;
        pstMffDev->stWinBuffer.pAddr = (void *)(pstMffDev->stMffDev.stRgnDev.pstCmdBuf->virtCmdBuf + 624);
        _HAL_RGN_MFF_VenDoProcess(pstMffDev, u32MiuBase, &stCmdMiu, HAL_RGN_VEN_CmdMiuW4BMSK);
        RGN_DBG(RGN_DBG_MFF, 376, "Cmd:%d", pstMffDev->stMffDev.stRgnDev.pstCmdBuf->u32UsedSize);
    }
    else
    {
        MHAL_RGN_Cmdq_t *pstCmdq = pstMffDev->stMffDev.stRgnDev.pstRgnCmdq;

        _HAL_RGN_MFF_VenDoProcess(pstMffDev, pstMffDev->u32CoverRegBase, pstCmdq, HAL_RGN_VEN_CmdCmdqW4BMSK);
    }
}
