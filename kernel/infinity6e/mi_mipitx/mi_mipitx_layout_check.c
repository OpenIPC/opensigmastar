#include <linux/stddef.h>
#include <linux/module.h>
#include "mi_mipitx_datatype.h"
#include "mhal_mipitx_csi.h"
#include "mi_mipitx_impl_internal.h"
#include "mipitx_ioctl.h"
#define CHECK_SIZE(t, n) typedef char __attribute__((unused)) __CONCAT(sz_, __LINE__)[(sizeof(t) == (n)) ? 1 : -1]
#define CHECK_OFF(t, m, n) typedef char __attribute__((unused)) __CONCAT(of_, __LINE__)[(offsetof(t, m) == (n)) ? 1 : -1]
#undef __CONCAT
#define __CONCAT(a, b) __CONCAT2(a, b)
#define __CONCAT2(a, b) a##b
static inline void __layoutcheck(void)
{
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
    CHECK_SIZE(struct MI_MipiTx_TimingConfig_s, 9);
    CHECK_OFF(struct MI_MipiTx_TimingConfig_s, u8Lpx, 0);
    CHECK_OFF(struct MI_MipiTx_TimingConfig_s, u8ClkHsPrpr, 1);
    CHECK_OFF(struct MI_MipiTx_TimingConfig_s, u8ClkZero, 2);
    CHECK_OFF(struct MI_MipiTx_TimingConfig_s, u8ClkHsPre, 3);
    CHECK_OFF(struct MI_MipiTx_TimingConfig_s, u8ClkHsPost, 4);
    CHECK_OFF(struct MI_MipiTx_TimingConfig_s, u8ClkTrail, 5);
    CHECK_OFF(struct MI_MipiTx_TimingConfig_s, u8HsPrpr, 6);
    CHECK_OFF(struct MI_MipiTx_TimingConfig_s, u8HsZero, 7);
    CHECK_OFF(struct MI_MipiTx_TimingConfig_s, u8HsTrail, 8);
    CHECK_SIZE(MI_MipiTx_TimingConfig_t, 9);
    CHECK_OFF(MI_MipiTx_TimingConfig_t, u8Lpx, 0);
    CHECK_OFF(MI_MipiTx_TimingConfig_t, u8ClkHsPrpr, 1);
    CHECK_OFF(MI_MipiTx_TimingConfig_t, u8ClkZero, 2);
    CHECK_OFF(MI_MipiTx_TimingConfig_t, u8ClkHsPre, 3);
    CHECK_OFF(MI_MipiTx_TimingConfig_t, u8ClkHsPost, 4);
    CHECK_OFF(MI_MipiTx_TimingConfig_t, u8ClkTrail, 5);
    CHECK_OFF(MI_MipiTx_TimingConfig_t, u8HsPrpr, 6);
    CHECK_OFF(MI_MipiTx_TimingConfig_t, u8HsZero, 7);
    CHECK_OFF(MI_MipiTx_TimingConfig_t, u8HsTrail, 8);
    CHECK_SIZE(MI_MipiTx_ChannelAttr_t, 28);
    CHECK_OFF(MI_MipiTx_ChannelAttr_t, u32Width, 0);
    CHECK_OFF(MI_MipiTx_ChannelAttr_t, u32Height, 4);
    CHECK_OFF(MI_MipiTx_ChannelAttr_t, ePixFormat, 8);
    CHECK_OFF(MI_MipiTx_ChannelAttr_t, eLaneNum, 12);
    CHECK_OFF(MI_MipiTx_ChannelAttr_t, u8DCLKDelay, 16);
    CHECK_OFF(MI_MipiTx_ChannelAttr_t, u32Dclk, 20);
    CHECK_OFF(MI_MipiTx_ChannelAttr_t, peChSwapType, 24);
    CHECK_SIZE(struct MI_MipiTx_ChnRes_s, 64);
    CHECK_OFF(struct MI_MipiTx_ChnRes_s, bCreated, 0);
    CHECK_OFF(struct MI_MipiTx_ChnRes_s, pMipiTxCtx, 4);
    CHECK_OFF(struct MI_MipiTx_ChnRes_s, u32ChnId, 8);
    CHECK_OFF(struct MI_MipiTx_ChnRes_s, eChnStatus, 12);
    CHECK_OFF(struct MI_MipiTx_ChnRes_s, stChnParamCfg, 16);
    CHECK_OFF(struct MI_MipiTx_ChnRes_s, bClearBuf, 60);
    CHECK_SIZE(MI_MipiTx_ChnRes_t, 64);
    CHECK_OFF(MI_MipiTx_ChnRes_t, bCreated, 0);
    CHECK_OFF(MI_MipiTx_ChnRes_t, pMipiTxCtx, 4);
    CHECK_OFF(MI_MipiTx_ChnRes_t, u32ChnId, 8);
    CHECK_OFF(MI_MipiTx_ChnRes_t, eChnStatus, 12);
    CHECK_OFF(MI_MipiTx_ChnRes_t, stChnParamCfg, 16);
    CHECK_OFF(MI_MipiTx_ChnRes_t, bClearBuf, 60);
    CHECK_SIZE(struct MI_MipiTx_DevRes_s, 152);
    CHECK_OFF(struct MI_MipiTx_DevRes_s, stChnRes, 0);
    CHECK_OFF(struct MI_MipiTx_DevRes_s, hMiDev, 64);
    CHECK_OFF(struct MI_MipiTx_DevRes_s, u8InitCnt, 68);
    CHECK_OFF(struct MI_MipiTx_DevRes_s, u16CreatedChnNum, 70);
    CHECK_OFF(struct MI_MipiTx_DevRes_s, stAtomTask, 72);
    CHECK_OFF(struct MI_MipiTx_DevRes_s, u32RewindCnt, 76);
    CHECK_OFF(struct MI_MipiTx_DevRes_s, u32IrqNum, 80);
    CHECK_OFF(struct MI_MipiTx_DevRes_s, u32IsrCnt, 84);
    CHECK_OFF(struct MI_MipiTx_DevRes_s, u32SendBufCnt, 88);
    CHECK_OFF(struct MI_MipiTx_DevRes_s, u64ProcessTime, 96);
    CHECK_OFF(struct MI_MipiTx_DevRes_s, u64LastIsrDoneTime, 104);
    CHECK_OFF(struct MI_MipiTx_DevRes_s, u64IsrIntervalTime, 112);
    CHECK_OFF(struct MI_MipiTx_DevRes_s, u64ProToIsrTime, 120);
    CHECK_OFF(struct MI_MipiTx_DevRes_s, u64IsrToProTime, 128);
    CHECK_OFF(struct MI_MipiTx_DevRes_s, u64LastTaskDoneTime, 136);
    CHECK_OFF(struct MI_MipiTx_DevRes_s, u64FinishCnt, 144);
    CHECK_SIZE(MI_MipiTx_DevRes_t, 152);
    CHECK_OFF(MI_MipiTx_DevRes_t, stChnRes, 0);
    CHECK_OFF(MI_MipiTx_DevRes_t, hMiDev, 64);
    CHECK_OFF(MI_MipiTx_DevRes_t, u8InitCnt, 68);
    CHECK_OFF(MI_MipiTx_DevRes_t, u16CreatedChnNum, 70);
    CHECK_OFF(MI_MipiTx_DevRes_t, stAtomTask, 72);
    CHECK_OFF(MI_MipiTx_DevRes_t, u32RewindCnt, 76);
    CHECK_OFF(MI_MipiTx_DevRes_t, u32IrqNum, 80);
    CHECK_OFF(MI_MipiTx_DevRes_t, u32IsrCnt, 84);
    CHECK_OFF(MI_MipiTx_DevRes_t, u32SendBufCnt, 88);
    CHECK_OFF(MI_MipiTx_DevRes_t, u64ProcessTime, 96);
    CHECK_OFF(MI_MipiTx_DevRes_t, u64LastIsrDoneTime, 104);
    CHECK_OFF(MI_MipiTx_DevRes_t, u64IsrIntervalTime, 112);
    CHECK_OFF(MI_MipiTx_DevRes_t, u64ProToIsrTime, 120);
    CHECK_OFF(MI_MipiTx_DevRes_t, u64IsrToProTime, 128);
    CHECK_OFF(MI_MipiTx_DevRes_t, u64LastTaskDoneTime, 136);
    CHECK_OFF(MI_MipiTx_DevRes_t, u64FinishCnt, 144);
    CHECK_SIZE(struct MI_Mipitx_ChannelAttr_s, 32);
    CHECK_OFF(struct MI_Mipitx_ChannelAttr_s, u32Chnid, 0);
    CHECK_OFF(struct MI_Mipitx_ChannelAttr_s, stChnAttr, 4);
    CHECK_SIZE(MI_Mipitx_ChannelAttr_t, 32);
    CHECK_OFF(MI_Mipitx_ChannelAttr_t, u32Chnid, 0);
    CHECK_OFF(MI_Mipitx_ChannelAttr_t, stChnAttr, 4);
    CHECK_SIZE(struct MI_Mipitx_TimingConfig_s, 16);
    CHECK_OFF(struct MI_Mipitx_TimingConfig_s, u32Chnid, 0);
    CHECK_OFF(struct MI_Mipitx_TimingConfig_s, stMipitxTiming, 4);
    CHECK_SIZE(MI_Mipitx_TimingConfig_t, 16);
    CHECK_OFF(MI_Mipitx_TimingConfig_t, u32Chnid, 0);
    CHECK_OFF(MI_Mipitx_TimingConfig_t, stMipitxTiming, 4);
}
