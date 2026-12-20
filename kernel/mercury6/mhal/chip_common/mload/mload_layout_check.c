#include <linux/stddef.h>
#include "drv/inc/drv_mload.h"
#include "drv/inc/mload_common.h"
#include "drv/pub/mdrv_mload.h"
#include "hal/mercury6/inc/hal_mload.h"
#define CHECK_SIZE(t, n) typedef char __attribute__((unused)) __CONCAT(sz_, __LINE__)[(sizeof(t) == (n)) ? 1 : -1]
#define CHECK_OFF(t, m, n) typedef char __attribute__((unused)) __CONCAT(of_, __LINE__)[(offsetof(t, m) == (n)) ? 1 : -1]
#define __CONCAT(a, b) __CONCAT2(a, b)
#define __CONCAT2(a, b) a##b
static inline void __layoutcheck(void) {
CHECK_SIZE(M6_MLoadLayout, 14512);
CHECK_OFF(M6_MLoadLayout, m6_alsc_h, 0);
CHECK_OFF(M6_MLoadLayout, m6_alsc_v, 528);
CHECK_OFF(M6_MLoadLayout, m6_alsc_p0, 1056);
CHECK_OFF(M6_MLoadLayout, m6_yuv_gm, 4736);
CHECK_OFF(M6_MLoadLayout, m6_roi_gm, 6800);
CHECK_OFF(M6_MLoadLayout, m6_def, 8864);
CHECK_OFF(M6_MLoadLayout, m6_non_linear, 9904);
CHECK_OFF(M6_MLoadLayout, m6_linear, 9984);
CHECK_OFF(M6_MLoadLayout, m6_wdr_lpf, 10064);
CHECK_OFF(M6_MLoadLayout, m6_wdr_fmap_back, 12128);
CHECK_OFF(M6_MLoadLayout, m6_wdr_fmap_fore, 12208);
CHECK_OFF(M6_MLoadLayout, m6_wdr_alpha, 12288);
CHECK_OFF(M6_MLoadLayout, m6_wdr_sat, 12368);
CHECK_OFF(M6_MLoadLayout, m6_gm12to10, 12448);
CHECK_SIZE(M6_MLoadLayout_t, 14512);
CHECK_OFF(M6_MLoadLayout_t, m6_alsc_h, 0);
CHECK_OFF(M6_MLoadLayout_t, m6_alsc_v, 528);
CHECK_OFF(M6_MLoadLayout_t, m6_alsc_p0, 1056);
CHECK_OFF(M6_MLoadLayout_t, m6_yuv_gm, 4736);
CHECK_OFF(M6_MLoadLayout_t, m6_roi_gm, 6800);
CHECK_OFF(M6_MLoadLayout_t, m6_def, 8864);
CHECK_OFF(M6_MLoadLayout_t, m6_non_linear, 9904);
CHECK_OFF(M6_MLoadLayout_t, m6_linear, 9984);
CHECK_OFF(M6_MLoadLayout_t, m6_wdr_lpf, 10064);
CHECK_OFF(M6_MLoadLayout_t, m6_wdr_fmap_back, 12128);
CHECK_OFF(M6_MLoadLayout_t, m6_wdr_fmap_fore, 12208);
CHECK_OFF(M6_MLoadLayout_t, m6_wdr_alpha, 12288);
CHECK_OFF(M6_MLoadLayout_t, m6_wdr_sat, 12368);
CHECK_OFF(M6_MLoadLayout_t, m6_gm12to10, 12448);
CHECK_SIZE(M6_tDrvMloadShd_t, 14528);
CHECK_OFF(M6_tDrvMloadShd_t, tShd, 0);
CHECK_OFF(M6_tDrvMloadShd_t, iDirty, 14512);
CHECK_SIZE(tDrvMloadShd_t, 14528);
CHECK_OFF(tDrvMloadShd_t, tShd, 0);
CHECK_OFF(tDrvMloadShd_t, iDirty, 14512);
CHECK_SIZE(MLOAD_IQ_MEM, 304);
CHECK_OFF(MLOAD_IQ_MEM, bSkipWaitHwNotBusy, 0);
CHECK_OFF(MLOAD_IQ_MEM, length, 4);
CHECK_OFF(MLOAD_IQ_MEM, pVirAddr, 8);
CHECK_OFF(MLOAD_IQ_MEM, u32physAddr, 12);
CHECK_OFF(MLOAD_IQ_MEM, bDirty, 16);
CHECK_OFF(MLOAD_IQ_MEM, tblOffset, 88);
CHECK_OFF(MLOAD_IQ_MEM, tblRealSize, 160);
CHECK_OFF(MLOAD_IQ_MEM, tblSramWidth, 232);
CHECK_SIZE(ISP_MLOAD_OUTPUT, 6);
CHECK_OFF(ISP_MLOAD_OUTPUT, mload_rdata, 0);
CHECK_SIZE(MloadMemAllocator_t, 20);
CHECK_OFF(MloadMemAllocator_t, alloc, 0);
CHECK_OFF(MloadMemAllocator_t, free, 4);
CHECK_OFF(MloadMemAllocator_t, map, 8);
CHECK_OFF(MloadMemAllocator_t, unmap, 12);
CHECK_OFF(MloadMemAllocator_t, flush_cache, 16);
CHECK_SIZE(mload_handle, 112);
CHECK_OFF(mload_handle, nDevId, 0);
CHECK_OFF(mload_handle, mload_mem_cfg, 4);
CHECK_OFF(mload_handle, pCmqInterface_t, 8);
CHECK_OFF(mload_handle, ptMload_mem_cfg, 12);
CHECK_OFF(mload_handle, iMloadWorkingQueueIndex, 44);
CHECK_OFF(mload_handle, iMloadAvailableCounter, 48);
CHECK_OFF(mload_handle, iMloadAllocatedCounter, 52);
CHECK_OFF(mload_handle, tMloadLock, 56);
CHECK_OFF(mload_handle, iDbgTempCounter, 96);
CHECK_OFF(mload_handle, iDbgMaxAllocated, 100);
CHECK_OFF(mload_handle, iDbgIsSetOrApply, 104);
CHECK_OFF(mload_handle, iDbgErrorFlag, 108);
}
