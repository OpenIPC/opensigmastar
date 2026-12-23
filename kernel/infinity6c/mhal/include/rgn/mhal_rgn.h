#ifndef _MHAL_INCLUDE_RGN_MHAL_RGN_H_
#define _MHAL_INCLUDE_RGN_MHAL_RGN_H_

#include "../../chip_common/rgn/drv/pub/mhal_rgn_datatype.h"
#include <linux/types.h>

s32 MhalRgnGopCreate(MhalRgnGopType_e enType, u32 u32Id, void **pCtx);

s32 MhalRgnGopDestory(void *pCtx);

s32 MhalRgnGopActive(void *pCtx);

s32 MhalRgnGopDeActive(void *pCtx);

s32 MhalRgnGopSetCmdq(void *pCtx, MhalRgnCmdqConfig_t *ptCmdqCfg);

s32 MhalRgnGopSetBaseWindow(void *pCtx, MhalRgnGopStretchWinConfig_t *ptStretchWinCfg);

s32 MhalRgnGopGwinSetPixelFormat(void *pCtx, MhalRgnGopGwinPixelFmtConfig_t *ptPixelFmtCfg);

s32 MhalRgnGopGwinSetWindow(void *pCtx, MhalRgnGopGwinWinConfig_t *ptWinCfg);

s32 MhalRgnGopGwinSetBuffer(void *pCtx, MhalRgnGopGwinBufferConfig_t *ptBufferCfg);

s32 MhalRgnGopGwinSetOnOff(void *pCtx, MhalRgnGopGwinOnOffConfig_t *ptOnOffCfg);

s32 MhalRgnGopSetColorKey(void *pCtx, MhalRgnGopColorKeyConfig_t *ptColorKeyCfg);

s32 MhalRgnGopGwinSetAlphaType(void *pCtx, MhalRgnGopGwinAlphaConfig_t *ptAlphaCfg);

s32 MhalRgnGopSetArgb1555AlphaVal(void *pCtx, MhalRgnGopGwinArgb1555AlphaConfig_t *ptAlphaCfg);

s32 MhalRgnGetChipCapability(MhalRgnChipCapConfig_t *ptChipCapCfg);

s32 MhalRgnGopProcess(void *pCtx);

s32 MhalRgnGopSetEncMode(void *pCtx, MhalRgnGopEncFormatConfig_t *ptEncFmtCfg);

s32 MhalRgnGopSetPaletteTbl(void *pCtx, MhalRgnGopPaletteTblConfig_t *ptPaletteTblCfg);

s32 MhalRgnCoverCreate(u32 u32CoverId, void **pCtx);

s32 MhalRgnCoverDestory(void *pCtx);

s32 MhalRgnCoverSetCmdq(void *pCtx, MhalRgnCmdqConfig_t *ptCmdqCfg);

s32 MhalRgnCoverSetColor(void *pCtx, MhalRgnCoverColorConfig_t *ptColorCfg);

s32 MhalRgnCoverSetWindow(void *pCtx, MhalRgnCoverWindowConfig_t *ptWinCfg);

s32 MhalRgnCoverSetOnOff(void *pCtx, MhalRgnCoverOnOffConfig_t *ptOnOffCfg);

s32 MhalRgnCoverProcess(void *pCtx);

#endif
