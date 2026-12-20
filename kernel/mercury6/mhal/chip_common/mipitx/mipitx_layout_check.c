#include <linux/stddef.h>
#include "drv/inc/drv_mipitx_csi_ctx.h"
#include "drv/inc/linux/drv_mipitx_csi_os.h"
#include "drv/pub/drv_mipitx_csi.h"
#include "drv/pub/mhal_mipitx_csi.h"
#include "hal/common/mipitx_csi_debug.h"
#include "hal/mercury6/inc/hal_mipitx_csi.h"
#include "hal/mercury6/pub/hal_mipitx_csi_if.h"
#include "hal/mercury6/pub/hal_mipitx_csi_irq.h"
#include "hal/mercury6/pub/hal_mipitx_csi_st.h"
#define CHECK_SIZE(t, n) typedef char __attribute__((unused)) __CONCAT(sz_, __LINE__)[(sizeof(t) == (n)) ? 1 : -1]
#define CHECK_OFF(t, m, n) typedef char __attribute__((unused)) __CONCAT(of_, __LINE__)[(offsetof(t, m) == (n)) ? 1 : -1]
#define __CONCAT(a, b) __CONCAT2(a, b)
#define __CONCAT2(a, b) a##b
static inline void __layoutcheck(void) {
CHECK_SIZE(MhalMipiTxCsiParamConfig_t, 44);
CHECK_OFF(MhalMipiTxCsiParamConfig_t, u32Width, 0);
CHECK_OFF(MhalMipiTxCsiParamConfig_t, u32Height, 4);
CHECK_OFF(MhalMipiTxCsiParamConfig_t, enOutDataType, 8);
CHECK_OFF(MhalMipiTxCsiParamConfig_t, enLaneNum, 12);
CHECK_OFF(MhalMipiTxCsiParamConfig_t, u8DCLKDelay, 16);
CHECK_OFF(MhalMipiTxCsiParamConfig_t, u32Dclk, 20);
CHECK_OFF(MhalMipiTxCsiParamConfig_t, eCh0, 24);
CHECK_OFF(MhalMipiTxCsiParamConfig_t, eCh1, 28);
CHECK_OFF(MhalMipiTxCsiParamConfig_t, eCh2, 32);
CHECK_OFF(MhalMipiTxCsiParamConfig_t, eCh3, 36);
CHECK_OFF(MhalMipiTxCsiParamConfig_t, eCh4, 40);
CHECK_SIZE(MhalMipiTxCsiMipiTimingConfig_t, 9);
CHECK_OFF(MhalMipiTxCsiMipiTimingConfig_t, u8Lpx, 0);
CHECK_OFF(MhalMipiTxCsiMipiTimingConfig_t, u8ClkHsPrpr, 1);
CHECK_OFF(MhalMipiTxCsiMipiTimingConfig_t, u8ClkZero, 2);
CHECK_OFF(MhalMipiTxCsiMipiTimingConfig_t, u8ClkHsPre, 3);
CHECK_OFF(MhalMipiTxCsiMipiTimingConfig_t, u8ClkHsPost, 4);
CHECK_OFF(MhalMipiTxCsiMipiTimingConfig_t, u8ClkTrail, 5);
CHECK_OFF(MhalMipiTxCsiMipiTimingConfig_t, u8HsPrpr, 6);
CHECK_OFF(MhalMipiTxCsiMipiTimingConfig_t, u8HsZero, 7);
CHECK_OFF(MhalMipiTxCsiMipiTimingConfig_t, u8HsTrail, 8);
CHECK_SIZE(MhalMipiTxCsiInputBufConfig_t, 16);
CHECK_OFF(MhalMipiTxCsiInputBufConfig_t, bEn, 0);
CHECK_OFF(MhalMipiTxCsiInputBufConfig_t, u32TotalPixel, 4);
CHECK_OFF(MhalMipiTxCsiInputBufConfig_t, u32PhyStartAddr, 8);
CHECK_OFF(MhalMipiTxCsiInputBufConfig_t, enOutDataType, 12);
CHECK_SIZE(HalMipiTxCsiHwDphyTimingConfig_t, 9);
CHECK_OFF(HalMipiTxCsiHwDphyTimingConfig_t, u8HsTrail, 0);
CHECK_OFF(HalMipiTxCsiHwDphyTimingConfig_t, u8HsPrpr, 1);
CHECK_OFF(HalMipiTxCsiHwDphyTimingConfig_t, u8HsZero, 2);
CHECK_OFF(HalMipiTxCsiHwDphyTimingConfig_t, u8ClkHsPrpr, 3);
CHECK_OFF(HalMipiTxCsiHwDphyTimingConfig_t, u8ClkHsPre, 4);
CHECK_OFF(HalMipiTxCsiHwDphyTimingConfig_t, u8ClkTrail, 5);
CHECK_OFF(HalMipiTxCsiHwDphyTimingConfig_t, u8ClkZero, 6);
CHECK_OFF(HalMipiTxCsiHwDphyTimingConfig_t, u8ClkHsPost, 7);
CHECK_OFF(HalMipiTxCsiHwDphyTimingConfig_t, u8Lpx, 8);
CHECK_SIZE(HalMipiTxCsiHwLpllConfig_t, 16);
CHECK_OFF(HalMipiTxCsiHwLpllConfig_t, u16LpllLoopDiv, 0);
CHECK_OFF(HalMipiTxCsiHwLpllConfig_t, u32Dclk, 4);
CHECK_OFF(HalMipiTxCsiHwLpllConfig_t, u32DclkKbps, 8);
CHECK_OFF(HalMipiTxCsiHwLpllConfig_t, u32Fps, 12);
CHECK_SIZE(HalMipiTxCsiHwPolarityConfig_t, 28);
CHECK_OFF(HalMipiTxCsiHwPolarityConfig_t, bHsMlSwap, 0);
CHECK_OFF(HalMipiTxCsiHwPolarityConfig_t, enPolCh0, 8);
CHECK_OFF(HalMipiTxCsiHwPolarityConfig_t, enPolCh1, 12);
CHECK_OFF(HalMipiTxCsiHwPolarityConfig_t, enPolCh2, 16);
CHECK_OFF(HalMipiTxCsiHwPolarityConfig_t, enPolCh3, 20);
CHECK_OFF(HalMipiTxCsiHwPolarityConfig_t, enPolCh4, 24);
CHECK_SIZE(HalMipiTxCsiHwCtxContain_t, 56);
CHECK_OFF(HalMipiTxCsiHwCtxContain_t, stDphyTimingCfg, 0);
CHECK_OFF(HalMipiTxCsiHwCtxContain_t, stLpllConfig, 12);
CHECK_OFF(HalMipiTxCsiHwCtxContain_t, stPolarityConfig, 28);
CHECK_SIZE(HalMipiTxCsiQueryInConfig_t, 12);
CHECK_OFF(HalMipiTxCsiQueryInConfig_t, enQueryType, 0);
CHECK_OFF(HalMipiTxCsiQueryInConfig_t, pInCfg, 4);
CHECK_OFF(HalMipiTxCsiQueryInConfig_t, u32CfgSize, 8);
CHECK_SIZE(HalMipiTxCsiQueryOutConfig_t, 8);
CHECK_OFF(HalMipiTxCsiQueryOutConfig_t, enQueryRet, 0);
CHECK_OFF(HalMipiTxCsiQueryOutConfig_t, pSetFunc, 4);
CHECK_SIZE(HalMipiTxCsiQueryConfig_t, 20);
CHECK_OFF(HalMipiTxCsiQueryConfig_t, stInCfg, 0);
CHECK_OFF(HalMipiTxCsiQueryConfig_t, stOutCfg, 12);
CHECK_SIZE(HalMipiTxCsiParamConfig_t, 64);
CHECK_OFF(HalMipiTxCsiParamConfig_t, u32Width, 0);
CHECK_OFF(HalMipiTxCsiParamConfig_t, u32Height, 4);
CHECK_OFF(HalMipiTxCsiParamConfig_t, enOutDataType, 8);
CHECK_OFF(HalMipiTxCsiParamConfig_t, enLaneNum, 12);
CHECK_OFF(HalMipiTxCsiParamConfig_t, u8DCLKDelay, 16);
CHECK_OFF(HalMipiTxCsiParamConfig_t, u32Dclk, 20);
CHECK_OFF(HalMipiTxCsiParamConfig_t, enCh, 24);
CHECK_OFF(HalMipiTxCsiParamConfig_t, eCh0, 44);
CHECK_OFF(HalMipiTxCsiParamConfig_t, eCh1, 48);
CHECK_OFF(HalMipiTxCsiParamConfig_t, eCh2, 52);
CHECK_OFF(HalMipiTxCsiParamConfig_t, eCh3, 56);
CHECK_OFF(HalMipiTxCsiParamConfig_t, eCh4, 60);
CHECK_SIZE(HalMipiTxCsiMipiTimingConfig_t, 9);
CHECK_OFF(HalMipiTxCsiMipiTimingConfig_t, u8Lpx, 0);
CHECK_OFF(HalMipiTxCsiMipiTimingConfig_t, u8ClkHsPrpr, 1);
CHECK_OFF(HalMipiTxCsiMipiTimingConfig_t, u8ClkZero, 2);
CHECK_OFF(HalMipiTxCsiMipiTimingConfig_t, u8ClkHsPre, 3);
CHECK_OFF(HalMipiTxCsiMipiTimingConfig_t, u8ClkHsPost, 4);
CHECK_OFF(HalMipiTxCsiMipiTimingConfig_t, u8ClkTrail, 5);
CHECK_OFF(HalMipiTxCsiMipiTimingConfig_t, u8HsPrpr, 6);
CHECK_OFF(HalMipiTxCsiMipiTimingConfig_t, u8HsZero, 7);
CHECK_OFF(HalMipiTxCsiMipiTimingConfig_t, u8HsTrail, 8);
CHECK_SIZE(HalMipiTxCsiInputBufConfig_t, 16);
CHECK_OFF(HalMipiTxCsiInputBufConfig_t, bEn, 0);
CHECK_OFF(HalMipiTxCsiInputBufConfig_t, u32TotalPixel, 4);
CHECK_OFF(HalMipiTxCsiInputBufConfig_t, u32PhyStartAddr, 8);
CHECK_OFF(HalMipiTxCsiInputBufConfig_t, enOutDataType, 12);
CHECK_SIZE(DrvMipiTxCsiHalCtxContain_t, 92);
CHECK_OFF(DrvMipiTxCsiHalCtxContain_t, stParamCfg, 0);
CHECK_OFF(DrvMipiTxCsiHalCtxContain_t, stMipiTimingCfg, 64);
CHECK_OFF(DrvMipiTxCsiHalCtxContain_t, stBufCfg, 76);
CHECK_SIZE(DrvMipiTxCsiCtxConfig_t, 12);
CHECK_OFF(DrvMipiTxCsiCtxConfig_t, bUsed, 0);
CHECK_OFF(DrvMipiTxCsiCtxConfig_t, pstHalCtx, 4);
CHECK_OFF(DrvMipiTxCsiCtxConfig_t, pstHwCtx, 8);
CHECK_SIZE(DrvMipiTxCsiOsStrConfig_t, 8);
CHECK_OFF(DrvMipiTxCsiOsStrConfig_t, argc, 0);
CHECK_OFF(DrvMipiTxCsiOsStrConfig_t, argv, 4);
}
