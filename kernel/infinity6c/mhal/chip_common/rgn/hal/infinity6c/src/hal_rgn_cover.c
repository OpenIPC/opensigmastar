#include <linux/kernel.h>
#include "../../../../../include/common/mhal_common.h"
#include "../../../../../include/common/mhal_cmdq.h"
#include "../../../drv/pub/mhal_rgn_datatype.h"
#include "../../common/rgn_debug.h"
#include "../../common/hal_rgn_st.h"
#include "../../../drv/inc/drv_rgn_ctx.h"
#include "../inc/hal_rgn_util.h"
#include "../inc/hal_rgn_cover.h"

#define HAL_COVER_MAX_CNT     4
#define HAL_COVER_MAX_WIN_CNT 4

#define REG_COVER_0_BASE 0x121500
#define REG_COVER_1_BASE 0x121600
#define REG_COVER_2_BASE 0x121700
#define REG_COVER_3_BASE 0x121800

#define REG_COVER_WIN_SHIFT(u32LayerId) ((u32LayerId) << 4)

inline void HalCoverWriteDoubleBuffer(DrvRgnCtxConfig_t *pstRgnCtxCfg);

inline void HalCoverWriteDoubleBuffer(DrvRgnCtxConfig_t *pstRgnCtxCfg)
{
}

u32 HalCoverGetBaseAddr(u32 u32CoverId)
{
    u32 u32Base = 0;

    if (u32CoverId >= HAL_COVER_MAX_CNT)
    {
        return 0;
    }
    if (u32CoverId == 0)
    {
        u32Base = REG_COVER_0_BASE;
    }
    else if (u32CoverId == 1)
    {
        u32Base = REG_COVER_1_BASE;
    }
    else if (u32CoverId == 2)
    {
        u32Base = REG_COVER_2_BASE;
    }
    else if (u32CoverId == 3)
    {
        u32Base = REG_COVER_3_BASE;
    }
    return u32Base;
}

u32 HalCoverGetWinBaseAddr(u32 u32CoverId, u32 u32LayerId)
{
    u32 u32Base = 0;

    if (u32CoverId >= HAL_COVER_MAX_CNT || u32LayerId >= HAL_COVER_MAX_WIN_CNT)
    {
        return 0;
    }
    if (u32CoverId == 0)
    {
        u32Base = REG_COVER_0_BASE + REG_COVER_WIN_SHIFT(u32LayerId);
    }
    else if (u32CoverId == 1)
    {
        u32Base = REG_COVER_1_BASE + REG_COVER_WIN_SHIFT(u32LayerId);
    }
    else if (u32CoverId == 2)
    {
        u32Base = REG_COVER_2_BASE + REG_COVER_WIN_SHIFT(u32LayerId);
    }
    else if (u32CoverId == 3)
    {
        u32Base = REG_COVER_3_BASE + REG_COVER_WIN_SHIFT(u32LayerId);
    }
    return u32Base;
}

void HalCoverSetWindowSize(DrvRgnCtxConfig_t *pstRgnCtxCfg, u32 u32WinId, MhalRgnWindowConfig_t *ptWinCfg)
{
    DrvRgnCtxCoverContain_t *   pstCoverContainCfg    = pstRgnCtxCfg->pstCtxContainCfg;
    DrvRgnCtxCoverWinContain_t *pstCoverWinContainCfg = &pstCoverContainCfg->pstWinContain[u32WinId];
    void *                      pvCmdqContainCfg      = &pstRgnCtxCfg->stCmdqContain;

    if (u32WinId >= HAL_COVER_MAX_WIN_CNT)
    {
        return;
    }
    HalRgnUtilWrite2Byte(pstCoverWinContainCfg->u32CoverWinRegBase + 0x42, ptWinCfg->u16X, pvCmdqContainCfg);
    HalRgnUtilWrite2Byte(pstCoverWinContainCfg->u32CoverWinRegBase + 0x44, ptWinCfg->u16X + ptWinCfg->u16Width,
                         pvCmdqContainCfg);
    HalRgnUtilWrite2Byte(pstCoverWinContainCfg->u32CoverWinRegBase + 0x46, ptWinCfg->u16Y, pvCmdqContainCfg);
    HalRgnUtilWrite2Byte(pstCoverWinContainCfg->u32CoverWinRegBase + 0x48, ptWinCfg->u16Y + ptWinCfg->u16Height,
                         pvCmdqContainCfg);
}

void HalCoverSetColor(DrvRgnCtxConfig_t *pstRgnCtxCfg, u32 u32WinId, u8 u8R, u8 u8G, u8 u8B)
{
    DrvRgnCtxCoverContain_t *   pstCoverContainCfg    = pstRgnCtxCfg->pstCtxContainCfg;
    DrvRgnCtxCoverWinContain_t *pstCoverWinContainCfg = &pstCoverContainCfg->pstWinContain[u32WinId];
    void *                      pvCmdqContainCfg      = &pstRgnCtxCfg->stCmdqContain;

    if (u32WinId >= HAL_COVER_MAX_WIN_CNT)
    {
        return;
    }
    HalRgnUtilWrite2ByteMsk(pstCoverWinContainCfg->u32CoverWinRegBase + 0x4a, u8R, 0x00FF, pvCmdqContainCfg);
    HalRgnUtilWrite2ByteMsk(pstCoverWinContainCfg->u32CoverWinRegBase + 0x4a, u8G << 8, 0xFF00, pvCmdqContainCfg);
    HalRgnUtilWrite2ByteMsk(pstCoverWinContainCfg->u32CoverWinRegBase + 0x4c, u8B, 0x00FF, pvCmdqContainCfg);
}

void HalCoverSetEnableWin(DrvRgnCtxConfig_t *pstRgnCtxCfg, u32 u32WinId, u8 bEn)
{
    DrvRgnCtxCoverContain_t *   pstCoverContainCfg    = pstRgnCtxCfg->pstCtxContainCfg;
    DrvRgnCtxCoverWinContain_t *pstCoverWinContainCfg = &pstCoverContainCfg->pstWinContain[u32WinId];
    void *                      pvCmdqContainCfg      = &pstRgnCtxCfg->stCmdqContain;

    if (u32WinId >= HAL_COVER_MAX_WIN_CNT)
    {
        return;
    }
    HalRgnUtilWrite2ByteMsk(pstCoverWinContainCfg->u32CoverWinRegBase + 0x40, bEn ? 0x0001 : 0x0000, 0x0001,
                            pvCmdqContainCfg);
}
