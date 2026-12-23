#ifndef _MHAL_CHIP_COMMON_RGN_DRV_INC_DRV_RGN_IF_H_
#define _MHAL_CHIP_COMMON_RGN_DRV_INC_DRV_RGN_IF_H_

#include "../pub/mhal_rgn_datatype.h"
#include <linux/types.h>

s32 DrvRgnIfGopCreate(MhalRgnGopType_e enType, u32 u32Id, void **pCtx);

s32 DrvRgnIfGopDestory(void *pCtx);

s32 DrvRgnIfGopSetCmdq(void *pCtx, MhalRgnCmdqConfig_t *pstCmdqCfg);

s32 DrvRgnIfGopActive(void *pCtx);

s32 DrvRgnIfGopDeActive(void *pCtx);

s32 DrvRgnIfGopSetBaseWindow(void *pCtx, MhalRgnGopStretchWinConfig_t *pstStretchWinCfg);

s32 DrvRgnIfGopGwinSetPixelFormat(void *pCtx, MhalRgnGopGwinPixelFmtConfig_t *pstPixelFmtCfg);

s32 DrvRgnIfGopGwinSetWindow(void *pCtx, MhalRgnGopGwinWinConfig_t *pstWinCfg);

s32 DrvRgnIfGopGwinSetBuffer(void *pCtx, MhalRgnGopGwinBufferConfig_t *pstBufferCfg);

s32 DrvRgnIfGopGwinSetOnOff(void *pCtx, MhalRgnGopGwinOnOffConfig_t *pstOnOffCfg);

s32 DrvRgnIfGopSetColorKey(void *pCtx, MhalRgnGopColorKeyConfig_t *pstColorKeyCfg);

s32 DrvRgnIfGopGwinSetAlphaType(void *pCtx, MhalRgnGopGwinAlphaConfig_t *pstAlphaCfg);

s32 DrvRgnIfGopSetArgb1555AlphaVal(void *pCtx, MhalRgnGopGwinArgb1555AlphaConfig_t *pstAlphaCfg);

s32 DrvRgnIfGetChipCapability(MhalRgnChipCapConfig_t *pstChipCapCfg);

s32 DrvRgnIfGopProcess(void *pCtx);

s32 DrvRgnIfGopSetEncMode(void *pCtx, MhalRgnGopEncFormatConfig_t *pstEncFmtCfg);

s32 DrvRgnIfGopSetPaletteTbl(void *pCtx, MhalRgnGopPaletteTblConfig_t *pstPaletteTblCfg);

s32 DrvRgnIfCoverCreate(u32 u32CoverId, void **ppCtx);

s32 DrvRgnIfCoverDestory(void *pCtx);

s32 DrvRgnIfCoverSetCmdq(void *pCtx, MhalRgnCmdqConfig_t *pstCmdqCfg);

s32 DrvRgnIfCoverSetColor(void *pCtx, MhalRgnCoverColorConfig_t *ptColorCfg);

s32 DrvRgnIfCoverSetWindow(void *pCtx, MhalRgnCoverWindowConfig_t *pstWinCfg);

s32 DrvRgnIfCoverSetOnOff(void *pCtx, MhalRgnCoverOnOffConfig_t *pstOnOffCfg);

s32 DrvRgnIfCoverProcess(void *pCtx);

#endif
