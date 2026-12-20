#include <linux/stddef.h>
#include "hal/common/hal_cover_if.h"
#include "hal/common/hal_gop_if.h"
#include "hal/common/hal_osd_if.h"
#include "hal/common/hal_rgn_if.h"
#include "hal/mercury6/inc/hal_cover.h"
#include "hal/mercury6/inc/hal_gop.h"
#include "hal/mercury6/inc/hal_osd.h"
#include "hal/mercury6/inc/hal_rgn_common.h"
#include "hal/mercury6/inc/rgn_capdef.h"
#define CHECK_SIZE(t, n) typedef char __attribute__((unused)) __CONCAT(sz_, __LINE__)[(sizeof(t) == (n)) ? 1 : -1]
#define CHECK_OFF(t, m, n) typedef char __attribute__((unused)) __CONCAT(of_, __LINE__)[(offsetof(t, m) == (n)) ? 1 : -1]
#define __CONCAT(a, b) __CONCAT2(a, b)
#define __CONCAT2(a, b) a##b
static inline void __layoutcheck(void) {
CHECK_SIZE(HalRgnQueryInputConfig_t, 16);
CHECK_OFF(HalRgnQueryInputConfig_t, enQF, 0);
CHECK_OFF(HalRgnQueryInputConfig_t, eRgnId, 4);
CHECK_OFF(HalRgnQueryInputConfig_t, pCfg, 8);
CHECK_OFF(HalRgnQueryInputConfig_t, u32CfgSize, 12);
CHECK_SIZE(HalRgnQueryOutputConfig_t, 16);
CHECK_OFF(HalRgnQueryOutputConfig_t, enQueryRet, 0);
CHECK_OFF(HalRgnQueryOutputConfig_t, pfForSet, 4);
CHECK_OFF(HalRgnQueryOutputConfig_t, pPatch, 8);
CHECK_OFF(HalRgnQueryOutputConfig_t, pfForPatch, 12);
CHECK_SIZE(HalRgnQueryFuncConfig_t, 32);
CHECK_OFF(HalRgnQueryFuncConfig_t, stInQ, 0);
CHECK_OFF(HalRgnQueryFuncConfig_t, stOutQ, 16);
CHECK_SIZE(HalCovQueryInputConfig_t, 16);
CHECK_OFF(HalCovQueryInputConfig_t, enQF, 0);
CHECK_OFF(HalCovQueryInputConfig_t, eCovId, 4);
CHECK_OFF(HalCovQueryInputConfig_t, pCfg, 8);
CHECK_OFF(HalCovQueryInputConfig_t, u32CfgSize, 12);
CHECK_SIZE(HalCovQueryOutputConfig_t, 16);
CHECK_OFF(HalCovQueryOutputConfig_t, enQueryRet, 0);
CHECK_OFF(HalCovQueryOutputConfig_t, pfForSet, 4);
CHECK_OFF(HalCovQueryOutputConfig_t, pPatch, 8);
CHECK_OFF(HalCovQueryOutputConfig_t, pfForPatch, 12);
CHECK_SIZE(HalCovQueryFuncConfig_t, 32);
CHECK_OFF(HalCovQueryFuncConfig_t, stInQ, 0);
CHECK_OFF(HalCovQueryFuncConfig_t, stOutQ, 16);
CHECK_SIZE(HalCoverWindowType_t, 8);
CHECK_OFF(HalCoverWindowType_t, u16X, 0);
CHECK_OFF(HalCoverWindowType_t, u16Y, 2);
CHECK_OFF(HalCoverWindowType_t, u16Width, 4);
CHECK_OFF(HalCoverWindowType_t, u16Height, 6);
CHECK_SIZE(HalCoverColorType_t, 3);
CHECK_OFF(HalCoverColorType_t, u8R, 0);
CHECK_OFF(HalCoverColorType_t, u8G, 1);
CHECK_OFF(HalCoverColorType_t, u8B, 2);
CHECK_SIZE(HalGopVideoTimingInfoConfig_t, 14);
CHECK_OFF(HalGopVideoTimingInfoConfig_t, u16Htotal, 0);
CHECK_OFF(HalGopVideoTimingInfoConfig_t, u16Vtotal, 2);
CHECK_OFF(HalGopVideoTimingInfoConfig_t, u16HdeStart, 4);
CHECK_OFF(HalGopVideoTimingInfoConfig_t, u16VdeStart, 6);
CHECK_OFF(HalGopVideoTimingInfoConfig_t, u16Width, 8);
CHECK_OFF(HalGopVideoTimingInfoConfig_t, u16Height, 10);
CHECK_OFF(HalGopVideoTimingInfoConfig_t, bInterlaceMode, 12);
CHECK_OFF(HalGopVideoTimingInfoConfig_t, bYuvOutput, 13);
CHECK_SIZE(HalGopQueryInputConfig_t, 16);
CHECK_OFF(HalGopQueryInputConfig_t, enQF, 0);
CHECK_OFF(HalGopQueryInputConfig_t, eGopId, 4);
CHECK_OFF(HalGopQueryInputConfig_t, pCfg, 8);
CHECK_OFF(HalGopQueryInputConfig_t, u32CfgSize, 12);
CHECK_SIZE(HalGopQueryOutputConfig_t, 16);
CHECK_OFF(HalGopQueryOutputConfig_t, enQueryRet, 0);
CHECK_OFF(HalGopQueryOutputConfig_t, pfForSet, 4);
CHECK_OFF(HalGopQueryOutputConfig_t, pPatch, 8);
CHECK_OFF(HalGopQueryOutputConfig_t, pfForPatch, 12);
CHECK_SIZE(HalGopQueryFuncConfig_t, 32);
CHECK_OFF(HalGopQueryFuncConfig_t, stInQ, 0);
CHECK_OFF(HalGopQueryFuncConfig_t, stOutQ, 16);
CHECK_SIZE(HalGopWindowType_t, 8);
CHECK_OFF(HalGopWindowType_t, u16X, 0);
CHECK_OFF(HalGopWindowType_t, u16Y, 2);
CHECK_OFF(HalGopWindowType_t, u16Width, 4);
CHECK_OFF(HalGopWindowType_t, u16Height, 6);
CHECK_SIZE(HalGopGwinAlphaVal_t, 3);
CHECK_OFF(HalGopGwinAlphaVal_t, u8ConstantAlpahValue, 0);
CHECK_OFF(HalGopGwinAlphaVal_t, u8Argb1555Alpha0Val, 1);
CHECK_OFF(HalGopGwinAlphaVal_t, u8Argb1555Alpha1Val, 2);
CHECK_SIZE(HalGopParamConfig_t, 16);
CHECK_OFF(HalGopParamConfig_t, eDisplayMode, 0);
CHECK_OFF(HalGopParamConfig_t, eOutFormat, 4);
CHECK_OFF(HalGopParamConfig_t, tStretchWindow, 8);
CHECK_SIZE(HalGopGwinParamConfig_t, 24);
CHECK_OFF(HalGopGwinParamConfig_t, eSrcFmt, 0);
CHECK_OFF(HalGopGwinParamConfig_t, tDispWindow, 4);
CHECK_OFF(HalGopGwinParamConfig_t, u32BaseAddr, 12);
CHECK_OFF(HalGopGwinParamConfig_t, u16Base_XOffset, 16);
CHECK_OFF(HalGopGwinParamConfig_t, u32Base_YOffset, 20);
CHECK_SIZE(HalGopPaletteConfig_t, 5);
CHECK_OFF(HalGopPaletteConfig_t, u8Idx, 0);
CHECK_OFF(HalGopPaletteConfig_t, u8A, 1);
CHECK_OFF(HalGopPaletteConfig_t, u8R, 2);
CHECK_OFF(HalGopPaletteConfig_t, u8G, 3);
CHECK_OFF(HalGopPaletteConfig_t, u8B, 4);
CHECK_SIZE(HalGopColorKeyConfig_t, 4);
CHECK_OFF(HalGopColorKeyConfig_t, bEn, 0);
CHECK_OFF(HalGopColorKeyConfig_t, u8R, 1);
CHECK_OFF(HalGopColorKeyConfig_t, u8G, 2);
CHECK_OFF(HalGopColorKeyConfig_t, u8B, 3);
CHECK_SIZE(HalGopCscConfig_t, 12);
CHECK_OFF(HalGopCscConfig_t, eType, 0);
CHECK_OFF(HalGopCscConfig_t, u8CoefNum, 4);
CHECK_OFF(HalGopCscConfig_t, pu16Coef, 8);
CHECK_SIZE(HalGopForceUpdateConfig_t, 1);
CHECK_OFF(HalGopForceUpdateConfig_t, bEn, 0);
CHECK_SIZE(HalOsdQueryInputConfig_t, 16);
CHECK_OFF(HalOsdQueryInputConfig_t, enQF, 0);
CHECK_OFF(HalOsdQueryInputConfig_t, eOsdId, 4);
CHECK_OFF(HalOsdQueryInputConfig_t, pCfg, 8);
CHECK_OFF(HalOsdQueryInputConfig_t, u32CfgSize, 12);
CHECK_SIZE(HalOsdQueryOutputConfig_t, 16);
CHECK_OFF(HalOsdQueryOutputConfig_t, enQueryRet, 0);
CHECK_OFF(HalOsdQueryOutputConfig_t, pfForSet, 4);
CHECK_OFF(HalOsdQueryOutputConfig_t, pPatch, 8);
CHECK_OFF(HalOsdQueryOutputConfig_t, pfForPatch, 12);
CHECK_SIZE(HalOsdQueryFuncConfig_t, 32);
CHECK_OFF(HalOsdQueryFuncConfig_t, stInQ, 0);
CHECK_OFF(HalOsdQueryFuncConfig_t, stOutQ, 16);
CHECK_SIZE(HalOsdColorInvRWConfig_t, 12);
CHECK_OFF(HalOsdColorInvRWConfig_t, addr, 0);
CHECK_OFF(HalOsdColorInvRWConfig_t, wdata, 4);
CHECK_OFF(HalOsdColorInvRWConfig_t, rdata, 8);
CHECK_SIZE(HalOsdColorInvParamConfig_t, 24);
CHECK_OFF(HalOsdColorInvParamConfig_t, u16Th1, 0);
CHECK_OFF(HalOsdColorInvParamConfig_t, u16Th2, 2);
CHECK_OFF(HalOsdColorInvParamConfig_t, u16Th3, 4);
CHECK_OFF(HalOsdColorInvParamConfig_t, u16X, 6);
CHECK_OFF(HalOsdColorInvParamConfig_t, u16Y, 8);
CHECK_OFF(HalOsdColorInvParamConfig_t, u16W, 10);
CHECK_OFF(HalOsdColorInvParamConfig_t, u16H, 12);
CHECK_OFF(HalOsdColorInvParamConfig_t, u16BlkNumX, 14);
CHECK_OFF(HalOsdColorInvParamConfig_t, u16BlkNumY, 16);
CHECK_OFF(HalOsdColorInvParamConfig_t, enCiWin, 20);
}
