#include "hal_rgn_mff.h"
#include "rgn_debug.h"
#include "cam_os_wrapper.h"
#include <linux/kernel.h>
#include "hal_rgn_cmdq.h"
#include "hal_rgn_mff_sc.h"
#include "hal_rgn_mff_ven.h"
#include "rgn_macros.h"

#define HAL_RGN_MFF_PALETTE_NUM 16

static MS_S32 _HAL_RGN_MFF_Reset(const MHAL_RGN_Dev_t *pstRgnDev, MHAL_RGN_ResetMode_e eRstMode);
static MS_S32 _HAL_RGN_MFF_Process(const MHAL_RGN_Dev_t *pstRgnDev);
static MS_S32 _HAL_RGN_MFF_ProcessForVen(const MHAL_RGN_Dev_t *pstRgnDev);
static MS_S32 _HAL_RGN_MFF_SetPalette(const MHAL_RGN_MffDev_t *pstRgnMffDev, const MHAL_RGN_MffPaletteConfig_t *pstPaletteCfg);
static MS_S32 _HAL_RGN_MFF_SetWindow(const MHAL_RGN_MffDev_t *pstRgnMffDev, const MHAL_RGN_MffWindowConfig_t *pstWinCfg);
static MS_S32 _HAL_RGN_MFF_DisableAllWindow(const struct MHAL_RGN_MffDev_s *pstRgnMffDev, const MI_U8 u8GroupId);
static MS_U32 _HAL_RGN_MFF_GetWinCnt(MHAL_RGN_TargetType_e eTargetType, MS_U32 u32GroupId);
static MS_U32 _HAL_RGN_MFF_GetPaletteNum(MHAL_RGN_TargetType_e eTargetType, MS_U32 u32GroupId);

const MHAL_RGN_DevOps_t g_stSclDevOps = {
    .fpReset = _HAL_RGN_MFF_Reset,
    .fpProcess = _HAL_RGN_MFF_Process,
};

const MHAL_RGN_MffOps_t g_stSclMffOps = {
    .fpSetWindow = _HAL_RGN_MFF_SetWindow,
    .fpDisableAllWindow = _HAL_RGN_MFF_DisableAllWindow,
};

const MHAL_RGN_DevOps_t g_stVencDevOps = {
    .fpReset = _HAL_RGN_MFF_Reset,
    .fpProcess = _HAL_RGN_MFF_ProcessForVen,
};

const MHAL_RGN_MffOps_t g_stVencMffOps = {
    .fpSetPalette = _HAL_RGN_MFF_SetPalette,
    .fpSetWindow = _HAL_RGN_MFF_SetWindow,
    .fpDisableAllWindow = _HAL_RGN_MFF_DisableAllWindow,
};

static void _HAL_RGN_MFF_DataReset(HAL_RGN_MFF_Dev_t *pstMffDev)
{
    MHAL_RGN_DevAttr_t *pstRgnDevAttr = &pstMffDev->stMffDev.stRgnDev.stRgnDevAttr;
    MS_U32 i;

    for (i = 0; i < pstMffDev->u8GroupNum; i++)
    {
        if (pstMffDev->pastPalette[i])
        {
            CamOsMemset(pstMffDev->pastPalette[i], 0, _HAL_RGN_MFF_GetPaletteNum(pstRgnDevAttr->eTargetType, i) * sizeof(MHAL_RGN_YUVPaletteEntry_t));
        }
        if (pstMffDev->pastWin[i])
        {
            CamOsMemset(pstMffDev->pastWin[i], 0, _HAL_RGN_MFF_GetWinCnt(pstRgnDevAttr->eTargetType, i) * sizeof(MHAL_RGN_MffWindowConfig_t));
        }
    }
}

static void _HAL_RGN_MFF_RegReset(const HAL_RGN_MFF_Dev_t *pstMffDev)
{
}

static MS_S32 _HAL_RGN_MFF_Reset(const MHAL_RGN_Dev_t *pstRgnDev, MHAL_RGN_ResetMode_e eRstMode)
{
    MHAL_RGN_MffDev_t *pstRgnMffDev = container_of(pstRgnDev, MHAL_RGN_MffDev_t, stRgnDev);
    HAL_RGN_MFF_Dev_t *pstMffDev = container_of(pstRgnMffDev, HAL_RGN_MFF_Dev_t, stMffDev);

    if (eRstMode & E_MHAL_RESET_MD_SW_INIT)
    {
        _HAL_RGN_MFF_DataReset(pstMffDev);
        RGN_DBG(RGN_DBG_MFF, 140, "SW_INIT");
    }
    if (eRstMode & E_MHAL_RESET_MD_HW_INIT)
    {
        _HAL_RGN_MFF_RegReset(pstMffDev);
        RGN_DBG(RGN_DBG_MFF, 145, "HW_INIT");
    }
    if (eRstMode & E_MHAL_RESET_MD_REG_SYNC)
    {
        RGN_DBG(RGN_DBG_MFF, 149, "REG SYNC");
    }
    if (eRstMode & E_MHAL_RESET_MD_SRAM_SYNC)
    {
        RGN_DBG(RGN_DBG_MFF, 153, "SRAM SYNC");
    }
    return 0;
}

static MS_S32 _HAL_RGN_MFF_Process(const MHAL_RGN_Dev_t *pstRgnDev)
{
    MHAL_RGN_MffDev_t *pstRgnMffDev = container_of(pstRgnDev, MHAL_RGN_MffDev_t, stRgnDev);
    HAL_RGN_MFF_Dev_t *pstMffDev = container_of(pstRgnMffDev, HAL_RGN_MFF_Dev_t, stMffDev);

    HAL_RGN_MFF_ScProcess(pstMffDev);
    return HAL_RGN_CMDQ_RegUpdate(pstRgnDev->pstRgnCmdq);
}

static MS_S32 _HAL_RGN_MFF_ProcessForVen(const MHAL_RGN_Dev_t *pstRgnDev)
{
    MHAL_RGN_MffDev_t *pstRgnMffDev = container_of(pstRgnDev, MHAL_RGN_MffDev_t, stRgnDev);
    HAL_RGN_MFF_Dev_t *pstMffDev = container_of(pstRgnMffDev, HAL_RGN_MFF_Dev_t, stMffDev);

    HAL_RGN_MFF_VenProcess(pstMffDev);
    return HAL_RGN_CMDQ_RegUpdate(pstRgnDev->pstRgnCmdq);
}

static MS_S32 _HAL_RGN_MFF_SetPalette(const MHAL_RGN_MffDev_t *pstRgnMffDev, const MHAL_RGN_MffPaletteConfig_t *pstPaletteCfg)
{
    HAL_RGN_MFF_Dev_t *pstMffDev = container_of(pstRgnMffDev, HAL_RGN_MFF_Dev_t, stMffDev);

    if (pstPaletteCfg->u8GroupId >= pstMffDev->u8GroupNum)
    {
        RGN_ERR(181, "Group id out of range");
        return -1;
    }
    if (pstPaletteCfg->u8Idx >= _HAL_RGN_MFF_GetPaletteNum(pstRgnMffDev->stRgnDev.stRgnDevAttr.eTargetType, pstPaletteCfg->u8GroupId))
    {
        RGN_ERR(182, "Idx out of range");
        return -1;
    }
    pstMffDev->pastPalette[pstPaletteCfg->u8GroupId][pstPaletteCfg->u8Idx] = pstPaletteCfg->stEntry;
    RGN_DBG(RGN_DBG_MFF, 186, "[%d]: ( %x, %x, %x )", pstPaletteCfg->u8Idx, pstPaletteCfg->stEntry.u8Y, pstPaletteCfg->stEntry.u8U,
            pstPaletteCfg->stEntry.u8V);
    return 0;
}

static MS_S32 _HAL_RGN_MFF_SetWindow(const MHAL_RGN_MffDev_t *pstRgnMffDev, const MHAL_RGN_MffWindowConfig_t *pstWinCfg)
{
    HAL_RGN_MFF_Dev_t *pstMffDev = container_of(pstRgnMffDev, HAL_RGN_MFF_Dev_t, stMffDev);
    MHAL_RGN_MffWindowConfig_t stWin;

    stWin = *pstWinCfg;
    if (pstWinCfg->bEn && !pstMffDev->pastWin[pstWinCfg->u8GroupId][pstWinCfg->u16WinId].bEn)
    {
        pstMffDev->au32WinEnCnt[pstWinCfg->u8GroupId]++;
    }
    else if (!pstWinCfg->bEn && pstMffDev->pastWin[pstWinCfg->u8GroupId][pstWinCfg->u16WinId].bEn)
    {
        pstMffDev->au32WinEnCnt[pstWinCfg->u8GroupId]--;
    }
    pstMffDev->pastWin[pstWinCfg->u8GroupId][pstWinCfg->u16WinId] = stWin;
    return 0;
}

static MS_S32 _HAL_RGN_MFF_DisableAllWindow(const struct MHAL_RGN_MffDev_s *pstRgnMffDev, const MI_U8 u8GroupId)
{
    HAL_RGN_MFF_Dev_t *pstMffDev = container_of(pstRgnMffDev, HAL_RGN_MFF_Dev_t, stMffDev);
    MI_U8 u8WinNum = _HAL_RGN_MFF_GetWinCnt(pstRgnMffDev->stRgnDev.stRgnDevAttr.eTargetType, u8GroupId);

    pstMffDev->au32WinEnCnt[u8GroupId] = 0;
    CamOsMemset(pstMffDev->pastWin[u8GroupId], 0, u8WinNum * sizeof(MHAL_RGN_MffWindowConfig_t));
    return 0;
}

static MS_U32 _HAL_RGN_MFF_GetWinCnt(MHAL_RGN_TargetType_e eTargetType, MS_U32 u32GroupId)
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

static MS_U32 _HAL_RGN_MFF_GetWinBufferSize(MHAL_RGN_TargetType_e eTargetType)
{
    return 0;
}

static MS_BOOL _HAL_RGN_MFF_IsSupportMosaicBlockSize(MHAL_RGN_TargetType_e eTargetType, MHAL_RGN_MffBlockSize_e eBlockSize)
{
    return 0;
}

static MS_BOOL _HAL_RGN_MFF_IsSupportMosaicDiffBlock(MHAL_RGN_TargetType_e eTargetType)
{
    return 0;
}

static MS_U32 _HAL_RGN_MFF_GetPaletteNum(MHAL_RGN_TargetType_e eTargetType, MS_U32 u32GroupId)
{
    switch (eTargetType)
    {
        case E_MHAL_RGN_TARGET_TYPE_VENC:
            return u32GroupId == 0 ? HAL_RGN_MFF_PALETTE_NUM : 0;
        default:
            return 0;
    }
}

static MS_U32 _HAL_RGN_MFF_GetMapPitchAlign(void)
{
    return 1;
}

static MS_U32 _HAL_RGN_MFF_GetHAlign(MHAL_RGN_TargetType_e eTargetType, MS_U32 u32GroupId, MHAL_RGN_MffBlockSize_e eBlockSize)
{
    return 1;
}

static MS_U32 _HAL_RGN_MFF_GetVAlign(MHAL_RGN_TargetType_e eTargetType, MS_U32 u32GroupId, MHAL_RGN_MffBlockSize_e eBlockSize)
{
    return 1;
}

static MS_BOOL _HAL_RGN_MFF_IsSupportMap(MHAL_RGN_TargetType_e eTargetType, MI_U32 u32GroupId)
{
    return 0;
}

static MS_BOOL _HAL_RGN_MFF_IsSupportRotate(MHAL_RGN_TargetType_e eTargetType, MS_U32 u32GroupId)
{
    return eTargetType == E_MHAL_RGN_TARGET_TYPE_VENC && u32GroupId == 0;
}

static MS_U32 _HAL_RGN_MFF_GetFrameMaxBorderSize(MHAL_RGN_TargetType_e eTargetType)
{
    return 16;
}

static MS_U32 _HAL_RGN_MFF_GetGroupNum(MHAL_RGN_TargetType_e eTargetType)
{
    switch (eTargetType)
    {
        case E_MHAL_RGN_TARGET_TYPE_SCL:
            return 1;
        case E_MHAL_RGN_TARGET_TYPE_VENC:
            return 1;
        default:
            return 0;
    }
}

static MS_U32 _HAL_RGN_MFF_GetGroupId(MHAL_RGN_TargetType_e eTargetType, MHAL_RGN_MffType_e eMffType)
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

MS_S32 HAL_RGN_MFF_GetCap(MHAL_RGN_ChipCapOps_t *pstChipCapOps)
{
    pstChipCapOps->fpGetMffGroupId = _HAL_RGN_MFF_GetGroupId;
    pstChipCapOps->fpGetMffGroupNum = _HAL_RGN_MFF_GetGroupNum;
    pstChipCapOps->fpGetMffWinCnt = _HAL_RGN_MFF_GetWinCnt;
    pstChipCapOps->fpGetMffWinBufferSize = _HAL_RGN_MFF_GetWinBufferSize;
    pstChipCapOps->fpGetMffPaletteNum = _HAL_RGN_MFF_GetPaletteNum;
    pstChipCapOps->fpGetMffMapPitchAlign = _HAL_RGN_MFF_GetMapPitchAlign;
    pstChipCapOps->fpGetMffHAlign = _HAL_RGN_MFF_GetHAlign;
    pstChipCapOps->fpGetMffVAlign = _HAL_RGN_MFF_GetVAlign;
    pstChipCapOps->fpGetMffFrameMaxBorderSize = _HAL_RGN_MFF_GetFrameMaxBorderSize;
    pstChipCapOps->fpIsSupportMffMosaicBlockSize = _HAL_RGN_MFF_IsSupportMosaicBlockSize;
    pstChipCapOps->fpIsSupportMffMosaicDiffBlock = _HAL_RGN_MFF_IsSupportMosaicDiffBlock;
    pstChipCapOps->fpIsSupportMffMap = _HAL_RGN_MFF_IsSupportMap;
    pstChipCapOps->fpIsSupportMffRotate = _HAL_RGN_MFF_IsSupportRotate;
    return 0;
}

MHAL_RGN_Dev_t *HAL_RGN_MFF_Create(const MHAL_RGN_DevAttr_t *pstRgnDevAttr)
{
    HAL_RGN_MFF_Dev_t *pstMffDev;
    MS_U8 i;
    MS_U8 u8GroupId;

    pstMffDev = CamOsMemAlloc(sizeof(HAL_RGN_MFF_Dev_t));
    if (!pstMffDev)
    {
        RGN_ERR(420, "Cover Dev Alloc.");
        goto EXIT;
    }
    CamOsMemset(pstMffDev, 0, sizeof(HAL_RGN_MFF_Dev_t));
    switch (pstRgnDevAttr->eTargetType)
    {
        case E_MHAL_RGN_TARGET_TYPE_SCL:
            pstMffDev->u32CoverRegBase = pstRgnDevAttr->u32Id == 0 ? 0x121500 : pstRgnDevAttr->u32Id == 1 ? 0x121600 : pstRgnDevAttr->u32Id == 2 ? 0x121700 : 0x121500;
            pstMffDev->stMffDev.stRgnDev.pstOps = &g_stSclDevOps;
            pstMffDev->stMffDev.pstOps = &g_stSclMffOps;
            break;
        case E_MHAL_RGN_TARGET_TYPE_VENC:
            pstMffDev->u32CoverRegBase = 0x1a7300;
            pstMffDev->u32FrameRegBase = 0x1a7300;
            pstMffDev->u32FramePltBase = 0x1a7300;
            pstMffDev->stMffDev.stRgnDev.pstOps = &g_stVencDevOps;
            pstMffDev->stMffDev.pstOps = &g_stVencMffOps;
            break;
        default:
            goto ERROR_DEV;
    }
    pstMffDev->u8GroupNum = _HAL_RGN_MFF_GetGroupNum(pstRgnDevAttr->eTargetType);
    if (pstMffDev->u8GroupNum)
    {
        for (i = 0; i < pstMffDev->u8GroupNum; i++)
        {
            MS_U32 u32WinNum = _HAL_RGN_MFF_GetWinCnt(pstRgnDevAttr->eTargetType, i);
            MS_U32 u32PaletteNum;

            pstMffDev->pastWin[i] = CamOsMemAlloc(u32WinNum * sizeof(MHAL_RGN_MffWindowConfig_t));
            if (!pstMffDev->pastWin[i])
            {
                RGN_ERR(458, "Win Alloc.");
                goto ERROR_CODE;
            }
            CamOsMemset(pstMffDev->pastWin[i], 0, u32WinNum * sizeof(MHAL_RGN_MffWindowConfig_t));
            u32PaletteNum = _HAL_RGN_MFF_GetPaletteNum(pstRgnDevAttr->eTargetType, i);
            if (u32PaletteNum)
            {
                pstMffDev->pastPalette[i] = CamOsMemAlloc(u32PaletteNum * sizeof(MHAL_RGN_YUVPaletteEntry_t));
                if (!pstMffDev->pastPalette[i])
                {
                    RGN_ERR(458, "Palette Alloc.");
                    goto ERROR_CODE;
                }
                CamOsMemset(pstMffDev->pastPalette[i], 0, u32PaletteNum * sizeof(MHAL_RGN_YUVPaletteEntry_t));
            }
        }
        u8GroupId = _HAL_RGN_MFF_GetGroupId(pstRgnDevAttr->eTargetType, E_MHAL_RGN_MFF_TYPE_COVER);
        if (u8GroupId < pstMffDev->u8GroupNum)
        {
            pstMffDev->stCoverWinDev.pu32WinEnCnt = &pstMffDev->au32WinEnCnt[u8GroupId];
            pstMffDev->stCoverWinDev.u32WinNum = _HAL_RGN_MFF_GetWinCnt(pstRgnDevAttr->eTargetType, u8GroupId);
            pstMffDev->stCoverWinDev.pastWin = pstMffDev->pastWin[u8GroupId];
            if (_HAL_RGN_MFF_GetPaletteNum(pstRgnDevAttr->eTargetType, u8GroupId))
            {
                pstMffDev->pstCoverPalette = pstMffDev->pastPalette[u8GroupId];
            }
        }
        u8GroupId = _HAL_RGN_MFF_GetGroupId(pstRgnDevAttr->eTargetType, E_MHAL_RGN_MFF_TYPE_MOSAIC);
        if (u8GroupId < pstMffDev->u8GroupNum)
        {
            pstMffDev->stMosaicWinDev.pu32WinEnCnt = &pstMffDev->au32WinEnCnt[u8GroupId];
            pstMffDev->stMosaicWinDev.u32WinNum = _HAL_RGN_MFF_GetWinCnt(pstRgnDevAttr->eTargetType, u8GroupId);
            pstMffDev->stMosaicWinDev.pastWin = pstMffDev->pastWin[u8GroupId];
        }
        u8GroupId = _HAL_RGN_MFF_GetGroupId(pstRgnDevAttr->eTargetType, E_MHAL_RGN_MFF_TYPE_FRAME);
        if (u8GroupId < pstMffDev->u8GroupNum)
        {
            pstMffDev->stFrameWinDev.pu32WinEnCnt = &pstMffDev->au32WinEnCnt[u8GroupId];
            pstMffDev->stFrameWinDev.u32WinNum = _HAL_RGN_MFF_GetWinCnt(pstRgnDevAttr->eTargetType, u8GroupId);
            pstMffDev->stFrameWinDev.pastWin = pstMffDev->pastWin[u8GroupId];
            if (_HAL_RGN_MFF_GetPaletteNum(pstRgnDevAttr->eTargetType, u8GroupId))
            {
                pstMffDev->pstFramePalette = pstMffDev->pastPalette[u8GroupId];
            }
        }
    }
    goto EXIT;

ERROR_CODE:
    for (i = 0; i < pstMffDev->u8GroupNum; i++)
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
ERROR_DEV:
    CamOsMemRelease(pstMffDev);
    pstMffDev = NULL;
EXIT:
    return (MHAL_RGN_Dev_t *)pstMffDev;
}

void HAL_RGN_MFF_Destory(const MHAL_RGN_Dev_t *pstRgnDev)
{
    MS_U8 i;
    MHAL_RGN_MffDev_t *pstRgnMffDev = container_of(pstRgnDev, MHAL_RGN_MffDev_t, stRgnDev);
    HAL_RGN_MFF_Dev_t *pstMffDev = container_of(pstRgnMffDev, HAL_RGN_MFF_Dev_t, stMffDev);

    for (i = 0; i < pstMffDev->u8GroupNum; i++)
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
