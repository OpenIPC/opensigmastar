#include <linux/kernel.h>
#include <linux/export.h>
#include "../../../../include/common/mhal_common.h"
#include "../../../../include/common/mhal_cmdq.h"
#include "../pub/mhal_rgn_datatype.h"
#include "../../hal/common/rgn_debug.h"
#include "../inc/drv_rgn_if.h"

s32 MhalRgnGopCreate(MhalRgnGopType_e enType, u32 u32Id, void **pCtx)
{
    u32 u32MappId = u32Id;

    if (enType == E_MHAL_RGN_GOP_TYPE_DISP_UI || enType == E_MHAL_RGN_GOP_TYPE_DISP_CUR_1)
    {
        if (u32Id == 0)
        {
            u32MappId = 1;
        }
        else if (u32Id == 1)
        {
            u32MappId = 0;
        }
    }
    return DrvRgnIfGopCreate(enType, u32MappId, pCtx);
}
EXPORT_SYMBOL(MhalRgnGopCreate);

s32 MhalRgnGopDestory(void *pCtx)
{
    if (!pCtx)
    {
        return -1;
    }
    return DrvRgnIfGopDestory(pCtx);
}
EXPORT_SYMBOL(MhalRgnGopDestory);

s32 MhalRgnGopActive(void *pCtx)
{
    if (!pCtx)
    {
        return -1;
    }
    return DrvRgnIfGopActive(pCtx);
}
EXPORT_SYMBOL(MhalRgnGopActive);

s32 MhalRgnGopDeActive(void *pCtx)
{
    if (!pCtx)
    {
        return -1;
    }
    return DrvRgnIfGopDeActive(pCtx);
}
EXPORT_SYMBOL(MhalRgnGopDeActive);

s32 MhalRgnGopSetCmdq(void *pCtx, MhalRgnCmdqConfig_t *ptCmdqCfg)
{
    if (!pCtx || !ptCmdqCfg)
    {
        return -1;
    }
    return DrvRgnIfGopSetCmdq(pCtx, ptCmdqCfg);
}
EXPORT_SYMBOL(MhalRgnGopSetCmdq);

inline s32 MhalRgnGopSetPalette(void *pCtx, MHalRgnGopPaletteConfig_t *ptPaletteCfg)
{
    return -1;
}
EXPORT_SYMBOL(MhalRgnGopSetPalette);

s32 MhalRgnGopSetBaseWindow(void *pCtx, MhalRgnGopStretchWinConfig_t *ptStretchWinCfg)
{
    if (!pCtx || !ptStretchWinCfg)
    {
        return -1;
    }
    return DrvRgnIfGopSetBaseWindow(pCtx, ptStretchWinCfg);
}
EXPORT_SYMBOL(MhalRgnGopSetBaseWindow);

s32 MhalRgnGopGwinSetPixelFormat(void *pCtx, MhalRgnGopGwinPixelFmtConfig_t *ptPixelFmtCfg)
{
    if (!pCtx || !ptPixelFmtCfg)
    {
        return -1;
    }
    return DrvRgnIfGopGwinSetPixelFormat(pCtx, ptPixelFmtCfg);
}
EXPORT_SYMBOL(MhalRgnGopGwinSetPixelFormat);

s32 MhalRgnGopGwinSetWindow(void *pCtx, MhalRgnGopGwinWinConfig_t *ptWinCfg)
{
    if (!pCtx || !ptWinCfg)
    {
        return -1;
    }
    return DrvRgnIfGopGwinSetWindow(pCtx, ptWinCfg);
}
EXPORT_SYMBOL(MhalRgnGopGwinSetWindow);

s32 MhalRgnGopGwinSetBuffer(void *pCtx, MhalRgnGopGwinBufferConfig_t *ptBufferCfg)
{
    if (!pCtx || !ptBufferCfg)
    {
        return -1;
    }
    return DrvRgnIfGopGwinSetBuffer(pCtx, ptBufferCfg);
}
EXPORT_SYMBOL(MhalRgnGopGwinSetBuffer);

s32 MhalRgnGopGwinSetOnOff(void *pCtx, MhalRgnGopGwinOnOffConfig_t *ptOnOffCfg)
{
    if (!pCtx || !ptOnOffCfg)
    {
        return -1;
    }
    return DrvRgnIfGopGwinSetOnOff(pCtx, ptOnOffCfg);
}
EXPORT_SYMBOL(MhalRgnGopGwinSetOnOff);

s32 MhalRgnGopSetColorKey(void *pCtx, MhalRgnGopColorKeyConfig_t *ptColorKeyCfg)
{
    if (!pCtx || !ptColorKeyCfg)
    {
        return -1;
    }
    return DrvRgnIfGopSetColorKey(pCtx, ptColorKeyCfg);
}
EXPORT_SYMBOL(MhalRgnGopSetColorKey);

s32 MhalRgnGopGwinSetAlphaType(void *pCtx, MhalRgnGopGwinAlphaConfig_t *ptAlphaCfg)
{
    if (!pCtx || !ptAlphaCfg)
    {
        return -1;
    }
    return DrvRgnIfGopGwinSetAlphaType(pCtx, ptAlphaCfg);
}
EXPORT_SYMBOL(MhalRgnGopGwinSetAlphaType);

s32 MhalRgnGopSetArgb1555AlphaVal(void *pCtx, MhalRgnGopGwinArgb1555AlphaConfig_t *ptAlphaCfg)
{
    if (!pCtx || !ptAlphaCfg)
    {
        return -1;
    }
    return DrvRgnIfGopSetArgb1555AlphaVal(pCtx, ptAlphaCfg);
}
EXPORT_SYMBOL(MhalRgnGopSetArgb1555AlphaVal);

s32 MhalRgnGopSetAlphaZeroOpaque(void *pCtx, MhalRgnGopAlphaZeroOpaqueConfig_t *ptAlphaZeroOpaqueCfg)
{
    return -1;
}
EXPORT_SYMBOL(MhalRgnGopSetAlphaZeroOpaque);

s32 MhalRgnGopSetOutputFormat(void *pCtx, MhalRgnGopOutputFmtConfig_t *ptFmtCfg)
{
    return -1;
}
EXPORT_SYMBOL(MhalRgnGopSetOutputFormat);

s32 MhalRgnGopSetTimingInfo(void *pCtx, MhalRgnGopTimingInfoConfig_t *ptTimingCfg)
{
    return -1;
}

s32 MhalRgnGopProcess(void *pCtx)
{
    if (!pCtx)
    {
        return -1;
    }
    return DrvRgnIfGopProcess(pCtx);
}
EXPORT_SYMBOL(MhalRgnGopProcess);

s32 MhalRgnGopSetEncMode(void *pCtx, MhalRgnGopEncFormatConfig_t *ptEncFmtCfg)
{
    if (!pCtx || !ptEncFmtCfg)
    {
        return -1;
    }
    return DrvRgnIfGopSetEncMode(pCtx, ptEncFmtCfg);
}

s32 MhalRgnGopSetPaletteTbl(void *pCtx, MhalRgnGopPaletteTblConfig_t *ptPaletteTblCfg)
{
    if (!pCtx || !ptPaletteTblCfg)
    {
        return -1;
    }
    return DrvRgnIfGopSetPaletteTbl(pCtx, ptPaletteTblCfg);
}

s32 MhalRgnGetChipCapability(MhalRgnChipCapConfig_t *ptChipCapCfg)
{
    if (!ptChipCapCfg)
    {
        return -1;
    }
    return DrvRgnIfGetChipCapability(ptChipCapCfg);
}
EXPORT_SYMBOL(MhalRgnGetChipCapability);

s32 MhalRgnCoverCreate(u32 u32CoverId, void **pCtx)
{
    return DrvRgnIfCoverCreate(u32CoverId, pCtx);
}

s32 MhalRgnCoverDestory(void *pCtx)
{
    if (!pCtx)
    {
        return -1;
    }
    return DrvRgnIfCoverDestory(pCtx);
}

s32 MhalRgnCoverSetCmdq(void *pCtx, MhalRgnCmdqConfig_t *ptCmdqCfg)
{
    if (!pCtx || !ptCmdqCfg)
    {
        return -1;
    }
    return DrvRgnIfCoverSetCmdq(pCtx, ptCmdqCfg);
}

s32 MhalRgnCoverSetColor(void *pCtx, MhalRgnCoverColorConfig_t *ptColorCfg)
{
    if (!pCtx || !ptColorCfg)
    {
        return -1;
    }
    return DrvRgnIfCoverSetColor(pCtx, ptColorCfg);
}

s32 MhalRgnCoverSetWindow(void *pCtx, MhalRgnCoverWindowConfig_t *ptWinCfg)
{
    if (!pCtx || !ptWinCfg)
    {
        return -1;
    }
    return DrvRgnIfCoverSetWindow(pCtx, ptWinCfg);
}

s32 MhalRgnCoverSetOnOff(void *pCtx, MhalRgnCoverOnOffConfig_t *ptOnOffCfg)
{
    if (!pCtx || !ptOnOffCfg)
    {
        return -1;
    }
    return DrvRgnIfCoverSetOnOff(pCtx, ptOnOffCfg);
}

s32 MhalRgnCoverProcess(void *pCtx)
{
    if (!pCtx)
    {
        return -1;
    }
    return DrvRgnIfCoverProcess(pCtx);
}
