#include <linux/stddef.h>
#include "drv/inc/drv_cover.h"
#include "drv/inc/drv_gop.h"
#include "drv/inc/drv_osd.h"
#include "drv/inc/drv_rgn_common.h"
#include "drv/inc/drv_rgn_os.h"
#include "drv/inc/linux/rgn_debug.h"
#include "drv/inc/rgn_sysfs_st.h"
#include "drv/pub/mhal_rgn_datatype.h"
#include "drv/pub/mhal_rgn.h"
#define CHECK_SIZE(t, n) typedef char __attribute__((unused)) __CONCAT(sz_, __LINE__)[(sizeof(t) == (n)) ? 1 : -1]
#define CHECK_OFF(t, m, n) typedef char __attribute__((unused)) __CONCAT(of_, __LINE__)[(offsetof(t, m) == (n)) ? 1 : -1]
#define __CONCAT(a, b) __CONCAT2(a, b)
#define __CONCAT2(a, b) a##b
static inline void __layoutcheck(void) {
CHECK_SIZE(DrvCoverWindowConfig_t, 8);
CHECK_OFF(DrvCoverWindowConfig_t, u16X, 0);
CHECK_OFF(DrvCoverWindowConfig_t, u16Y, 2);
CHECK_OFF(DrvCoverWindowConfig_t, u16Width, 4);
CHECK_OFF(DrvCoverWindowConfig_t, u16Height, 6);
CHECK_SIZE(DrvCoverColorConfig_t, 3);
CHECK_OFF(DrvCoverColorConfig_t, u8R, 0);
CHECK_OFF(DrvCoverColorConfig_t, u8G, 1);
CHECK_OFF(DrvCoverColorConfig_t, u8B, 2);
CHECK_SIZE(_DrvCoverWinLocalSettingsConfig_t, 14);
CHECK_OFF(_DrvCoverWinLocalSettingsConfig_t, bBwinEn, 0);
CHECK_OFF(_DrvCoverWinLocalSettingsConfig_t, tWinSet, 2);
CHECK_OFF(_DrvCoverWinLocalSettingsConfig_t, tWinColorSet, 10);
CHECK_SIZE(_DrvCoverLocalSettingsConfig_t, 58);
CHECK_OFF(_DrvCoverLocalSettingsConfig_t, bDbEn, 0);
CHECK_OFF(_DrvCoverLocalSettingsConfig_t, tCoverWinsSet, 2);
CHECK_SIZE(DrvGopWindowConfig_t, 8);
CHECK_OFF(DrvGopWindowConfig_t, u16X, 0);
CHECK_OFF(DrvGopWindowConfig_t, u16Y, 2);
CHECK_OFF(DrvGopWindowConfig_t, u16Width, 4);
CHECK_OFF(DrvGopWindowConfig_t, u16Height, 6);
CHECK_SIZE(DrvGopGwinConfig_t, 28);
CHECK_OFF(DrvGopGwinConfig_t, eGwinId, 0);
CHECK_OFF(DrvGopGwinConfig_t, eSrcFmt, 4);
CHECK_OFF(DrvGopGwinConfig_t, tDisplayWin, 8);
CHECK_OFF(DrvGopGwinConfig_t, u32BaseAddr, 16);
CHECK_OFF(DrvGopGwinConfig_t, u16Base_XOffset, 20);
CHECK_OFF(DrvGopGwinConfig_t, u32Base_YOffset, 24);
CHECK_SIZE(DrvGopGwinAlphaConfig_t, 12);
CHECK_OFF(DrvGopGwinAlphaConfig_t, eAlphaType, 0);
CHECK_OFF(DrvGopGwinAlphaConfig_t, ePixelAlphaType, 4);
CHECK_OFF(DrvGopGwinAlphaConfig_t, tAlphaVal, 8);
CHECK_SIZE(DrvGopColorKeyConfig_t, 4);
CHECK_OFF(DrvGopColorKeyConfig_t, bEn, 0);
CHECK_OFF(DrvGopColorKeyConfig_t, u8R, 1);
CHECK_OFF(DrvGopColorKeyConfig_t, u8G, 2);
CHECK_OFF(DrvGopColorKeyConfig_t, u8B, 3);
CHECK_SIZE(DrvGopPaletteConfig_t, 5);
CHECK_OFF(DrvGopPaletteConfig_t, u8Idx, 0);
CHECK_OFF(DrvGopPaletteConfig_t, u8A, 1);
CHECK_OFF(DrvGopPaletteConfig_t, u8R, 2);
CHECK_OFF(DrvGopPaletteConfig_t, u8G, 3);
CHECK_OFF(DrvGopPaletteConfig_t, u8B, 4);
CHECK_SIZE(DrvGopVideoTimingInfoConfig_t, 14);
CHECK_OFF(DrvGopVideoTimingInfoConfig_t, u16Htotal, 0);
CHECK_OFF(DrvGopVideoTimingInfoConfig_t, u16Vtotal, 2);
CHECK_OFF(DrvGopVideoTimingInfoConfig_t, u16HdeStart, 4);
CHECK_OFF(DrvGopVideoTimingInfoConfig_t, u16VdeStart, 6);
CHECK_OFF(DrvGopVideoTimingInfoConfig_t, u16Width, 8);
CHECK_OFF(DrvGopVideoTimingInfoConfig_t, u16Height, 10);
CHECK_OFF(DrvGopVideoTimingInfoConfig_t, bInterlaceMode, 12);
CHECK_OFF(DrvGopVideoTimingInfoConfig_t, bYuvOutput, 13);
CHECK_SIZE(_DrvGopGwinLocalSettingsConfig_t, 60);
CHECK_OFF(_DrvGopGwinLocalSettingsConfig_t, bGwinEn, 0);
CHECK_OFF(_DrvGopGwinLocalSettingsConfig_t, tGwinGenSet, 4);
CHECK_OFF(_DrvGopGwinLocalSettingsConfig_t, tGwinAblSet, 32);
CHECK_OFF(_DrvGopGwinLocalSettingsConfig_t, u32MemPitch, 44);
CHECK_OFF(_DrvGopGwinLocalSettingsConfig_t, p8ConstantAlphaVal, 48);
CHECK_OFF(_DrvGopGwinLocalSettingsConfig_t, p8Argb1555Alpha0Val, 52);
CHECK_OFF(_DrvGopGwinLocalSettingsConfig_t, p8Argb1555Alpha1Val, 56);
CHECK_SIZE(_DrvGopLocalSettingsConfig_t, 536);
CHECK_OFF(_DrvGopLocalSettingsConfig_t, eGopOutFmtSet, 0);
CHECK_OFF(_DrvGopLocalSettingsConfig_t, eGopDispModeSet, 4);
CHECK_OFF(_DrvGopLocalSettingsConfig_t, tGopSrcStrWinSet, 8);
CHECK_OFF(_DrvGopLocalSettingsConfig_t, tGopDstStrWinSet, 16);
CHECK_OFF(_DrvGopLocalSettingsConfig_t, tGopColorKeySet, 24);
CHECK_OFF(_DrvGopLocalSettingsConfig_t, u8GWinNum, 28);
CHECK_OFF(_DrvGopLocalSettingsConfig_t, eSrcFmt, 32);
CHECK_OFF(_DrvGopLocalSettingsConfig_t, bMirror, 36);
CHECK_OFF(_DrvGopLocalSettingsConfig_t, bFlip, 37);
CHECK_OFF(_DrvGopLocalSettingsConfig_t, tGwinLocSet, 40);
CHECK_OFF(_DrvGopLocalSettingsConfig_t, tVideoTiming, 520);
CHECK_SIZE(DrvGopCscConfig_t, 12);
CHECK_OFF(DrvGopCscConfig_t, eType, 0);
CHECK_OFF(DrvGopCscConfig_t, u8CoefNum, 4);
CHECK_OFF(DrvGopCscConfig_t, pu16Coef, 8);
CHECK_SIZE(_DrvGopLocalCscSettingConfig_t, 24);
CHECK_OFF(_DrvGopLocalCscSettingConfig_t, eType, 0);
CHECK_OFF(_DrvGopLocalCscSettingConfig_t, u16Coef, 4);
CHECK_SIZE(DrvOsdColorInvParamConfig_t, 18);
CHECK_OFF(DrvOsdColorInvParamConfig_t, u16Th1, 0);
CHECK_OFF(DrvOsdColorInvParamConfig_t, u16Th2, 2);
CHECK_OFF(DrvOsdColorInvParamConfig_t, u16Th3, 4);
CHECK_OFF(DrvOsdColorInvParamConfig_t, u16X, 6);
CHECK_OFF(DrvOsdColorInvParamConfig_t, u16Y, 8);
CHECK_OFF(DrvOsdColorInvParamConfig_t, u16W, 10);
CHECK_OFF(DrvOsdColorInvParamConfig_t, u16H, 12);
CHECK_OFF(DrvOsdColorInvParamConfig_t, u16BlkNumX, 14);
CHECK_OFF(DrvOsdColorInvParamConfig_t, u16BlkNumY, 16);
CHECK_SIZE(_DrvOsdLocalSettingsConfig_t, 148);
CHECK_OFF(_DrvOsdLocalSettingsConfig_t, bOsdEn, 0);
CHECK_OFF(_DrvOsdLocalSettingsConfig_t, bBypassEn, 1);
CHECK_OFF(_DrvOsdLocalSettingsConfig_t, bColorInv, 2);
CHECK_OFF(_DrvOsdLocalSettingsConfig_t, stColorInvCfg, 4);
CHECK_SIZE(MHAL_RGN_GopColorInvConfig_t, 18);
CHECK_OFF(MHAL_RGN_GopColorInvConfig_t, u16Th1, 0);
CHECK_OFF(MHAL_RGN_GopColorInvConfig_t, u16Th2, 2);
CHECK_OFF(MHAL_RGN_GopColorInvConfig_t, u16Th3, 4);
CHECK_OFF(MHAL_RGN_GopColorInvConfig_t, u16X, 6);
CHECK_OFF(MHAL_RGN_GopColorInvConfig_t, u16Y, 8);
CHECK_OFF(MHAL_RGN_GopColorInvConfig_t, u16W, 10);
CHECK_OFF(MHAL_RGN_GopColorInvConfig_t, u16H, 12);
CHECK_OFF(MHAL_RGN_GopColorInvConfig_t, u16BlkNumX, 14);
CHECK_OFF(MHAL_RGN_GopColorInvConfig_t, u16BlkNumY, 16);
CHECK_SIZE(MHAL_RGN_GopWindowConfig_t, 16);
CHECK_OFF(MHAL_RGN_GopWindowConfig_t, u32X, 0);
CHECK_OFF(MHAL_RGN_GopWindowConfig_t, u32Y, 4);
CHECK_OFF(MHAL_RGN_GopWindowConfig_t, u32Width, 8);
CHECK_OFF(MHAL_RGN_GopWindowConfig_t, u32Height, 12);
CHECK_SIZE(MHAL_RGN_GopVideoTimingInfoConfig_t, 14);
CHECK_OFF(MHAL_RGN_GopVideoTimingInfoConfig_t, u16Htotal, 0);
CHECK_OFF(MHAL_RGN_GopVideoTimingInfoConfig_t, u16Vtotal, 2);
CHECK_OFF(MHAL_RGN_GopVideoTimingInfoConfig_t, u16HdeStart, 4);
CHECK_OFF(MHAL_RGN_GopVideoTimingInfoConfig_t, u16VdeStart, 6);
CHECK_OFF(MHAL_RGN_GopVideoTimingInfoConfig_t, u16Width, 8);
CHECK_OFF(MHAL_RGN_GopVideoTimingInfoConfig_t, u16Height, 10);
CHECK_OFF(MHAL_RGN_GopVideoTimingInfoConfig_t, bInterlaceMode, 12);
CHECK_OFF(MHAL_RGN_GopVideoTimingInfoConfig_t, bYuvOutput, 13);
CHECK_SIZE(MHAL_RGN_GopCscConfig_t, 12);
CHECK_OFF(MHAL_RGN_GopCscConfig_t, eType, 0);
CHECK_OFF(MHAL_RGN_GopCscConfig_t, u8CoefNum, 4);
CHECK_OFF(MHAL_RGN_GopCscConfig_t, pu16Coef, 8);
}
