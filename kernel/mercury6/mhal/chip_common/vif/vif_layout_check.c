#include <linux/stddef.h>
#include "common/drv_ms_isp_general_vif.h"
#include "common/isp_sys_api_vif.h"
#include "drv/inc/drv_isp_private_vif.h"
#include "drv/inc/drv_vif_file_io.h"
#include "drv/inc/drv_vif_frame_handler.h"
#include "drv/inc/drv_vif.h"
#include "drv/inc/drv_vif_isr.h"
#include "drv/inc/drv_vif_mem_alloc.h"
#include "drv/inc/vif_common.h"
#include "drv/inc/vif_log.h"
#include "drv/inc/vif_ut.h"
#include "drv/pub/bufptr.h"
#include "drv/pub/drv_isp_vif.h"
#include "drv/pub/mdrv_vif_io.h"
#include "drv/pub/mhal_vif_datatype.h"
#include "drv/pub/mhal_vif.h"
#include "hal/mercury6/inc/arch/Mercury6_reg_block.h"
#include "hal/mercury6/inc/arch/Mercury6_reg_chiptop.h"
#include "hal/mercury6/inc/arch/Mercury6_reg_clkgen.h"
#include "hal/mercury6/inc/arch/Mercury6_reg_isp0.h"
#include "hal/mercury6/inc/arch/Mercury6_reg_isp1.h"
#include "hal/mercury6/inc/arch/Mercury6_reg_isp_dma_fbc.h"
#include "hal/mercury6/inc/arch/Mercury6_reg_isp_vif.h"
#include "hal/mercury6/inc/arch/Mercury6_reg_isp_wdma.h"
#include "hal/mercury6/inc/arch/Mercury6_reg_isp_xvr.h"
#include "hal/mercury6/inc/arch/Mercury6_reg_padgpio.h"
#include "hal/mercury6/inc/arch/Mercury6_reg_padtop.h"
#include "hal/mercury6/inc/hal_isp_private_vif.h"
#include "hal/mercury6/pub/drv_ispscl_general.h"
#include "hal/mercury6/pub/hal_ispscl_vif.h"
#include "hal/mercury6/pub/hal_isp_vif.h"
#include "hal/mercury6/pub/hal_vif.h"
#include "hal/mercury6/pub/hal_vif_reg.h"
#include "hal/mercury6/pub/vif_datatype.h"
#define CHECK_SIZE(t, n) typedef char __attribute__((unused)) __CONCAT(sz_, __LINE__)[(sizeof(t) == (n)) ? 1 : -1]
#define CHECK_OFF(t, m, n) typedef char __attribute__((unused)) __CONCAT(of_, __LINE__)[(offsetof(t, m) == (n)) ? 1 : -1]
#define __CONCAT(a, b) __CONCAT2(a, b)
#define __CONCAT2(a, b) a##b
static inline void __layoutcheck(void) {
CHECK_SIZE(VifnPTs, 16);
CHECK_OFF(VifnPTs, count64, 0);
CHECK_OFF(VifnPTs, prev_count, 8);
CHECK_SIZE(VifRingBufElm_mcu, 68);
CHECK_OFF(VifRingBufElm_mcu, nPhyBufAddrY_H, 0);
CHECK_OFF(VifRingBufElm_mcu, nPhyBufAddrY_L, 4);
CHECK_OFF(VifRingBufElm_mcu, nPhyBufAddrC_H, 8);
CHECK_OFF(VifRingBufElm_mcu, nPhyBufAddrC_L, 12);
CHECK_OFF(VifRingBufElm_mcu, PitchY, 16);
CHECK_OFF(VifRingBufElm_mcu, PitchC, 18);
CHECK_OFF(VifRingBufElm_mcu, nCropX, 20);
CHECK_OFF(VifRingBufElm_mcu, nCropY, 22);
CHECK_OFF(VifRingBufElm_mcu, nCropW, 24);
CHECK_OFF(VifRingBufElm_mcu, nCropH, 26);
CHECK_OFF(VifRingBufElm_mcu, nHeightY, 28);
CHECK_OFF(VifRingBufElm_mcu, nHeightC, 30);
CHECK_OFF(VifRingBufElm_mcu, nPixelFormat, 32);
CHECK_OFF(VifRingBufElm_mcu, nDataPrec, 36);
CHECK_OFF(VifRingBufElm_mcu, size, 40);
CHECK_OFF(VifRingBufElm_mcu, nPTS, 44);
CHECK_OFF(VifRingBufElm_mcu, nMiPriv, 52);
CHECK_OFF(VifRingBufElm_mcu, nFrameID, 56);
CHECK_OFF(VifRingBufElm_mcu, nStatus, 64);
CHECK_OFF(VifRingBufElm_mcu, eFieldType, 65);
CHECK_OFF(VifRingBufElm_mcu, tag, 66);
CHECK_OFF(VifRingBufElm_mcu, u8DropFlag, 67);
CHECK_SIZE(VifRingBufShm_t, 604);
CHECK_OFF(VifRingBufShm_t, nEnable, 0);
CHECK_OFF(VifRingBufShm_t, nReadIdx, 1);
CHECK_OFF(VifRingBufShm_t, nWriteIdx, 2);
CHECK_OFF(VifRingBufShm_t, pre_nReadIdx, 3);
CHECK_OFF(VifRingBufShm_t, nFPS_bitMap, 4);
CHECK_OFF(VifRingBufShm_t, nFrameStartCnt, 8);
CHECK_OFF(VifRingBufShm_t, nFrameDoneCnt, 12);
CHECK_OFF(VifRingBufShm_t, nFrameDoneSubCnt, 16);
CHECK_OFF(VifRingBufShm_t, nDropFrameCnt, 20);
CHECK_OFF(VifRingBufShm_t, eFieldIdErr, 24);
CHECK_OFF(VifRingBufShm_t, nSensorCnt, 28);
CHECK_OFF(VifRingBufShm_t, nStartFrame, 36);
CHECK_OFF(VifRingBufShm_t, nField2Combine, 40);
CHECK_OFF(VifRingBufShm_t, data, 48);
CHECK_OFF(VifRingBufShm_t, nDoubleCheckFenceID, 592);
CHECK_OFF(VifRingBufShm_t, RESERVED, 600);
CHECK_SIZE(VifIntInfo_t, 24);
CHECK_OFF(VifIntInfo_t, u32FrameIntervalNs, 0);
CHECK_OFF(VifIntInfo_t, u32RisingCnt, 4);
CHECK_OFF(VifIntInfo_t, u32FallingCnt, 8);
CHECK_OFF(VifIntInfo_t, u32LineCntHit0, 12);
CHECK_OFF(VifIntInfo_t, u32LineCntHit1, 16);
CHECK_OFF(VifIntInfo_t, u32TotalPixCnt, 20);
CHECK_SIZE(struct MHal_VIF_GroupCfg_s, 48);
CHECK_OFF(struct MHal_VIF_GroupCfg_s, eIntfMode, 0);
CHECK_OFF(struct MHal_VIF_GroupCfg_s, eMultiplexMode, 4);
CHECK_OFF(struct MHal_VIF_GroupCfg_s, eHDRMode, 8);
CHECK_OFF(struct MHal_VIF_GroupCfg_s, eClkEdge, 12);
CHECK_OFF(struct MHal_VIF_GroupCfg_s, tSyncAttr, 16);
CHECK_OFF(struct MHal_VIF_GroupCfg_s, eMclk, 40);
CHECK_OFF(struct MHal_VIF_GroupCfg_s, eScanMode, 44);
CHECK_SIZE(MHal_VIF_GroupCfg_t, 48);
CHECK_OFF(MHal_VIF_GroupCfg_t, eIntfMode, 0);
CHECK_OFF(MHal_VIF_GroupCfg_t, eMultiplexMode, 4);
CHECK_OFF(MHal_VIF_GroupCfg_t, eHDRMode, 8);
CHECK_OFF(MHal_VIF_GroupCfg_t, eClkEdge, 12);
CHECK_OFF(MHal_VIF_GroupCfg_t, tSyncAttr, 16);
CHECK_OFF(MHal_VIF_GroupCfg_t, eMclk, 40);
CHECK_OFF(MHal_VIF_GroupCfg_t, eScanMode, 44);
CHECK_SIZE(struct MHal_VIF_PortStat_s, 52);
CHECK_OFF(struct MHal_VIF_PortStat_s, u32VbFail, 0);
CHECK_OFF(struct MHal_VIF_PortStat_s, nReadIdx, 4);
CHECK_OFF(struct MHal_VIF_PortStat_s, nWriteIdx, 5);
CHECK_OFF(struct MHal_VIF_PortStat_s, nDequeueIdx, 6);
CHECK_OFF(struct MHal_VIF_PortStat_s, nFrameStartCnt, 8);
CHECK_OFF(struct MHal_VIF_PortStat_s, nFrameDoneCnt, 12);
CHECK_OFF(struct MHal_VIF_PortStat_s, nDropFrameCnt, 16);
CHECK_OFF(struct MHal_VIF_PortStat_s, nReceiveWidth, 20);
CHECK_OFF(struct MHal_VIF_PortStat_s, nReceiveHeight, 24);
CHECK_OFF(struct MHal_VIF_PortStat_s, nOutputWidth, 28);
CHECK_OFF(struct MHal_VIF_PortStat_s, nOutputHeight, 32);
CHECK_OFF(struct MHal_VIF_PortStat_s, nSubOutputWidth, 36);
CHECK_OFF(struct MHal_VIF_PortStat_s, nSubOutputHeight, 40);
CHECK_OFF(struct MHal_VIF_PortStat_s, eStatus, 44);
CHECK_SIZE(MHal_VIF_PortStat_t, 52);
CHECK_OFF(MHal_VIF_PortStat_t, u32VbFail, 0);
CHECK_OFF(MHal_VIF_PortStat_t, nReadIdx, 4);
CHECK_OFF(MHal_VIF_PortStat_t, nWriteIdx, 5);
CHECK_OFF(MHal_VIF_PortStat_t, nDequeueIdx, 6);
CHECK_OFF(MHal_VIF_PortStat_t, nFrameStartCnt, 8);
CHECK_OFF(MHal_VIF_PortStat_t, nFrameDoneCnt, 12);
CHECK_OFF(MHal_VIF_PortStat_t, nDropFrameCnt, 16);
CHECK_OFF(MHal_VIF_PortStat_t, nReceiveWidth, 20);
CHECK_OFF(MHal_VIF_PortStat_t, nReceiveHeight, 24);
CHECK_OFF(MHal_VIF_PortStat_t, nOutputWidth, 28);
CHECK_OFF(MHal_VIF_PortStat_t, nOutputHeight, 32);
CHECK_OFF(MHal_VIF_PortStat_t, nSubOutputWidth, 36);
CHECK_OFF(MHal_VIF_PortStat_t, nSubOutputHeight, 40);
CHECK_OFF(MHal_VIF_PortStat_t, eStatus, 44);
CHECK_SIZE(struct MHal_VIF_RingBufElm_s, 88);
CHECK_OFF(struct MHal_VIF_RingBufElm_s, u64PhyAddr, 0);
CHECK_OFF(struct MHal_VIF_RingBufElm_s, u64PhyAddr_hdr, 16);
CHECK_OFF(struct MHal_VIF_RingBufElm_s, u32Stride, 32);
CHECK_OFF(struct MHal_VIF_RingBufElm_s, nCropX, 40);
CHECK_OFF(struct MHal_VIF_RingBufElm_s, nCropY, 42);
CHECK_OFF(struct MHal_VIF_RingBufElm_s, nCropW, 44);
CHECK_OFF(struct MHal_VIF_RingBufElm_s, nCropH, 46);
CHECK_OFF(struct MHal_VIF_RingBufElm_s, nPTS, 48);
CHECK_OFF(struct MHal_VIF_RingBufElm_s, nStatus, 56);
CHECK_OFF(struct MHal_VIF_RingBufElm_s, eFieldType, 60);
CHECK_OFF(struct MHal_VIF_RingBufElm_s, nMiPriv, 64);
CHECK_OFF(struct MHal_VIF_RingBufElm_s, ePixelFormat, 68);
CHECK_OFF(struct MHal_VIF_RingBufElm_s, eDataPrec, 72);
CHECK_OFF(struct MHal_VIF_RingBufElm_s, u64MetaInfo, 76);
CHECK_OFF(struct MHal_VIF_RingBufElm_s, u32DropFrame, 84);
CHECK_SIZE(MHal_VIF_RingBufElm_t, 88);
CHECK_OFF(MHal_VIF_RingBufElm_t, u64PhyAddr, 0);
CHECK_OFF(MHal_VIF_RingBufElm_t, u64PhyAddr_hdr, 16);
CHECK_OFF(MHal_VIF_RingBufElm_t, u32Stride, 32);
CHECK_OFF(MHal_VIF_RingBufElm_t, nCropX, 40);
CHECK_OFF(MHal_VIF_RingBufElm_t, nCropY, 42);
CHECK_OFF(MHal_VIF_RingBufElm_t, nCropW, 44);
CHECK_OFF(MHal_VIF_RingBufElm_t, nCropH, 46);
CHECK_OFF(MHal_VIF_RingBufElm_t, nPTS, 48);
CHECK_OFF(MHal_VIF_RingBufElm_t, nStatus, 56);
CHECK_OFF(MHal_VIF_RingBufElm_t, eFieldType, 60);
CHECK_OFF(MHal_VIF_RingBufElm_t, nMiPriv, 64);
CHECK_OFF(MHal_VIF_RingBufElm_t, ePixelFormat, 68);
CHECK_OFF(MHal_VIF_RingBufElm_t, eDataPrec, 72);
CHECK_OFF(MHal_VIF_RingBufElm_t, u64MetaInfo, 76);
CHECK_OFF(MHal_VIF_RingBufElm_t, u32DropFrame, 84);
CHECK_SIZE(MHalAllocPhyMem_t, 20);
CHECK_OFF(MHalAllocPhyMem_t, alloc, 0);
CHECK_OFF(MHalAllocPhyMem_t, free, 4);
CHECK_OFF(MHalAllocPhyMem_t, map, 8);
CHECK_OFF(MHalAllocPhyMem_t, unmap, 12);
CHECK_OFF(MHalAllocPhyMem_t, flush_cache, 16);
CHECK_SIZE(struct MHal_VIF_DevCfg_s, 40);
CHECK_OFF(struct MHal_VIF_DevCfg_s, stCapRect, 0);
CHECK_OFF(struct MHal_VIF_DevCfg_s, ePixFormat, 8);
CHECK_OFF(struct MHal_VIF_DevCfg_s, eDataPrec, 12);
CHECK_OFF(struct MHal_VIF_DevCfg_s, eFrameRate, 16);
CHECK_OFF(struct MHal_VIF_DevCfg_s, u32FrameModeLineCount, 20);
CHECK_OFF(struct MHal_VIF_DevCfg_s, OnFrameStart, 24);
CHECK_OFF(struct MHal_VIF_DevCfg_s, OnFrameLineCount, 28);
CHECK_OFF(struct MHal_VIF_DevCfg_s, OnFrameEnd, 32);
CHECK_OFF(struct MHal_VIF_DevCfg_s, OnFrameDone, 36);
CHECK_SIZE(MHal_VIF_DevCfg_t, 40);
CHECK_OFF(MHal_VIF_DevCfg_t, stCapRect, 0);
CHECK_OFF(MHal_VIF_DevCfg_t, ePixFormat, 8);
CHECK_OFF(MHal_VIF_DevCfg_t, eDataPrec, 12);
CHECK_OFF(MHal_VIF_DevCfg_t, eFrameRate, 16);
CHECK_OFF(MHal_VIF_DevCfg_t, u32FrameModeLineCount, 20);
CHECK_OFF(MHal_VIF_DevCfg_t, OnFrameStart, 24);
CHECK_OFF(MHal_VIF_DevCfg_t, OnFrameLineCount, 28);
CHECK_OFF(MHal_VIF_DevCfg_t, OnFrameEnd, 32);
CHECK_OFF(MHal_VIF_DevCfg_t, OnFrameDone, 36);
CHECK_SIZE(struct MHal_VIF_PipeCfg_s, 8);
CHECK_OFF(struct MHal_VIF_PipeCfg_s, u32PipeEnable, 0);
CHECK_OFF(struct MHal_VIF_PipeCfg_s, u32H_DNSample_EN, 4);
CHECK_SIZE(MHal_VIF_PipeCfg_t, 8);
CHECK_OFF(MHal_VIF_PipeCfg_t, u32PipeEnable, 0);
CHECK_OFF(MHal_VIF_PipeCfg_t, u32H_DNSample_EN, 4);
CHECK_SIZE(struct MHal_VIF_PortCfg_s, 40);
CHECK_OFF(struct MHal_VIF_PortCfg_s, u32Port_EN, 0);
CHECK_OFF(struct MHal_VIF_PortCfg_s, u32DmaFbcEnable, 4);
CHECK_OFF(struct MHal_VIF_PortCfg_s, stInputCropWind, 8);
CHECK_OFF(struct MHal_VIF_PortCfg_s, u32OutputHeight, 16);
CHECK_OFF(struct MHal_VIF_PortCfg_s, u32OutputWidth, 20);
CHECK_OFF(struct MHal_VIF_PortCfg_s, eWorkMode, 24);
CHECK_OFF(struct MHal_VIF_PortCfg_s, eOutPixFormat, 28);
CHECK_OFF(struct MHal_VIF_PortCfg_s, eFrameRate, 32);
CHECK_OFF(struct MHal_VIF_PortCfg_s, u32FieldCombine_En, 36);
CHECK_SIZE(MHal_VIF_PortCfg_t, 40);
CHECK_OFF(MHal_VIF_PortCfg_t, u32Port_EN, 0);
CHECK_OFF(MHal_VIF_PortCfg_t, u32DmaFbcEnable, 4);
CHECK_OFF(MHal_VIF_PortCfg_t, stInputCropWind, 8);
CHECK_OFF(MHal_VIF_PortCfg_t, u32OutputHeight, 16);
CHECK_OFF(MHal_VIF_PortCfg_t, u32OutputWidth, 20);
CHECK_OFF(MHal_VIF_PortCfg_t, eWorkMode, 24);
CHECK_OFF(MHal_VIF_PortCfg_t, eOutPixFormat, 28);
CHECK_OFF(MHal_VIF_PortCfg_t, eFrameRate, 32);
CHECK_OFF(MHal_VIF_PortCfg_t, u32FieldCombine_En, 36);
CHECK_SIZE(struct MHal_VIFDev2SnrPadMux_s, 20);
CHECK_OFF(struct MHal_VIFDev2SnrPadMux_s, eSnrPad, 0);
CHECK_OFF(struct MHal_VIFDev2SnrPadMux_s, nPlaneId, 4);
CHECK_SIZE(MHal_VIFDev2SnrPadMux_t, 20);
CHECK_OFF(MHal_VIFDev2SnrPadMux_t, eSnrPad, 0);
CHECK_OFF(MHal_VIFDev2SnrPadMux_t, nPlaneId, 4);
CHECK_SIZE(WdmaCropParam_t, 16);
CHECK_OFF(WdmaCropParam_t, uX, 0);
CHECK_OFF(WdmaCropParam_t, uY, 4);
CHECK_OFF(WdmaCropParam_t, uW, 8);
CHECK_OFF(WdmaCropParam_t, uH, 12);
CHECK_SIZE(VIF_ISPSCL_CROP_WIN_t, 16);
CHECK_OFF(VIF_ISPSCL_CROP_WIN_t, x_start, 0);
CHECK_OFF(VIF_ISPSCL_CROP_WIN_t, y_start, 4);
CHECK_OFF(VIF_ISPSCL_CROP_WIN_t, width, 8);
CHECK_OFF(VIF_ISPSCL_CROP_WIN_t, height, 12);
CHECK_SIZE(VIF_ISPSCL_CONFIG_t, 40);
CHECK_OFF(VIF_ISPSCL_CONFIG_t, nInWidth, 0);
CHECK_OFF(VIF_ISPSCL_CONFIG_t, nInHeight, 4);
CHECK_OFF(VIF_ISPSCL_CONFIG_t, tInCropWin, 8);
CHECK_OFF(VIF_ISPSCL_CONFIG_t, nOutWidth, 24);
CHECK_OFF(VIF_ISPSCL_CONFIG_t, nOutHeight, 28);
CHECK_OFF(VIF_ISPSCL_CONFIG_t, eBayerId, 32);
CHECK_OFF(VIF_ISPSCL_CONFIG_t, bYC_Swap, 36);
CHECK_OFF(VIF_ISPSCL_CONFIG_t, bUV_Swap, 37);
CHECK_SIZE(struct BufPtr_t, 24);
CHECK_OFF(struct BufPtr_t, pBuf, 0);
CHECK_OFF(struct BufPtr_t, nRefCount, 8);
CHECK_OFF(struct BufPtr_t, _Free, 12);
CHECK_OFF(struct BufPtr_t, Release, 16);
CHECK_OFF(struct BufPtr_t, AddRef, 20);
CHECK_SIZE(BufPtr_t, 24);
CHECK_OFF(BufPtr_t, pBuf, 0);
CHECK_OFF(BufPtr_t, nRefCount, 8);
CHECK_OFF(BufPtr_t, _Free, 12);
CHECK_OFF(BufPtr_t, Release, 16);
CHECK_OFF(BufPtr_t, AddRef, 20);
CHECK_SIZE(WdmaInfo_t, 8);
CHECK_OFF(WdmaInfo_t, uWidth, 0);
CHECK_OFF(WdmaInfo_t, uHeight, 4);
CHECK_SIZE(drv_isp_handle, 4);
CHECK_OFF(drv_isp_handle, hal, 0);
CHECK_SIZE(Dma_idxInfo, 8);
CHECK_OFF(Dma_idxInfo, bitMaskShift, 0);
CHECK_OFF(Dma_idxInfo, bitMask, 4);
CHECK_SIZE(struct VifPatGenCfg_s, 12);
CHECK_OFF(struct VifPatGenCfg_s, nWidth, 0);
CHECK_OFF(struct VifPatGenCfg_s, nHeight, 4);
CHECK_OFF(struct VifPatGenCfg_s, nFps, 8);
CHECK_SIZE(VifPatGenCfg_t, 12);
CHECK_OFF(VifPatGenCfg_t, nWidth, 0);
CHECK_OFF(VifPatGenCfg_t, nHeight, 4);
CHECK_OFF(VifPatGenCfg_t, nFps, 8);
CHECK_SIZE(VifInfo_t, 8);
CHECK_OFF(VifInfo_t, uReceiveWidth, 0);
CHECK_OFF(VifInfo_t, uReceiveHeight, 4);
CHECK_SIZE(VifPadConfig_t, 33);
CHECK_OFF(VifPadConfig_t, nPadConfigMode, 0);
CHECK_OFF(VifPadConfig_t, nPadConfigName, 1);
CHECK_SIZE(HalVifInfo_t, 32);
CHECK_OFF(HalVifInfo_t, bEn, 0);
CHECK_OFF(HalVifInfo_t, nSrc, 1);
CHECK_OFF(HalVifInfo_t, nInputFmt, 2);
CHECK_OFF(HalVifInfo_t, nPixelFmt, 3);
CHECK_OFF(HalVifInfo_t, bHDR, 4);
CHECK_OFF(HalVifInfo_t, nVC, 5);
CHECK_OFF(HalVifInfo_t, bCrop, 6);
CHECK_OFF(HalVifInfo_t, nCropW, 8);
CHECK_OFF(HalVifInfo_t, nCropH, 12);
CHECK_OFF(HalVifInfo_t, nRecvW, 16);
CHECK_OFF(HalVifInfo_t, nRecvH, 20);
CHECK_OFF(HalVifInfo_t, nCropX, 24);
CHECK_OFF(HalVifInfo_t, nCropY, 28);
CHECK_SIZE(VIFChnParam_t, 16);
CHECK_OFF(VIFChnParam_t, uCrop_X, 0);
CHECK_OFF(VIFChnParam_t, uCrop_Y, 4);
CHECK_OFF(VIFChnParam_t, uCrop_W, 8);
CHECK_OFF(VIFChnParam_t, uCrop_H, 12);
CHECK_SIZE(struct vif_isr_para, 4);
CHECK_OFF(struct vif_isr_para, ringbuf, 0);
CHECK_SIZE(union VIF_IOCTL_CMD, 96);
CHECK_SIZE(VIF_CMD_st, 96);
CHECK_SIZE(Mercury6_reg_isp0, 512);
CHECK_SIZE(Mercury6_reg_isp1, 512);
CHECK_SIZE(Mercury6_reg_isp_wdma, 384);
CHECK_SIZE(Mercury6_reg_isp_xvr, 512);
CHECK_SIZE(Mercury6_reg_isp_dma_fbc, 32);
CHECK_SIZE(isp_hal_handle, 92);
CHECK_OFF(isp_hal_handle, isp0_cfg, 0);
CHECK_OFF(isp_hal_handle, isp1_cfg, 4);
CHECK_OFF(isp_hal_handle, isp_xvr_cfg, 8);
CHECK_OFF(isp_hal_handle, wdma0_cfg, 12);
CHECK_OFF(isp_hal_handle, wdma1_cfg, 16);
CHECK_OFF(isp_hal_handle, wdma2_cfg, 20);
CHECK_OFF(isp_hal_handle, wdma3_cfg, 24);
CHECK_OFF(isp_hal_handle, wdma4_cfg, 28);
CHECK_OFF(isp_hal_handle, wdma5_cfg, 32);
CHECK_OFF(isp_hal_handle, wdma6_cfg, 36);
CHECK_OFF(isp_hal_handle, wdma7_cfg, 40);
CHECK_OFF(isp_hal_handle, wdma8_cfg, 44);
CHECK_OFF(isp_hal_handle, wdma9_cfg, 48);
CHECK_OFF(isp_hal_handle, wdma10_cfg, 52);
CHECK_OFF(isp_hal_handle, wdma11_cfg, 56);
CHECK_OFF(isp_hal_handle, wdma12_cfg, 60);
CHECK_OFF(isp_hal_handle, wdma13_cfg, 64);
CHECK_OFF(isp_hal_handle, wdma14_cfg, 68);
CHECK_OFF(isp_hal_handle, wdma15_cfg, 72);
CHECK_OFF(isp_hal_handle, dma_fbc0_cfg, 76);
CHECK_OFF(isp_hal_handle, dma_fbc1_cfg, 80);
CHECK_OFF(isp_hal_handle, dma_fbc2_cfg, 84);
CHECK_OFF(isp_hal_handle, dma_fbc3_cfg, 88);
CHECK_SIZE(isp_handle_t, 92);
CHECK_OFF(isp_handle_t, isp0_cfg, 0);
CHECK_OFF(isp_handle_t, isp1_cfg, 4);
CHECK_OFF(isp_handle_t, isp_xvr_cfg, 8);
CHECK_OFF(isp_handle_t, wdma0_cfg, 12);
CHECK_OFF(isp_handle_t, wdma1_cfg, 16);
CHECK_OFF(isp_handle_t, wdma2_cfg, 20);
CHECK_OFF(isp_handle_t, wdma3_cfg, 24);
CHECK_OFF(isp_handle_t, wdma4_cfg, 28);
CHECK_OFF(isp_handle_t, wdma5_cfg, 32);
CHECK_OFF(isp_handle_t, wdma6_cfg, 36);
CHECK_OFF(isp_handle_t, wdma7_cfg, 40);
CHECK_OFF(isp_handle_t, wdma8_cfg, 44);
CHECK_OFF(isp_handle_t, wdma9_cfg, 48);
CHECK_OFF(isp_handle_t, wdma10_cfg, 52);
CHECK_OFF(isp_handle_t, wdma11_cfg, 56);
CHECK_OFF(isp_handle_t, wdma12_cfg, 60);
CHECK_OFF(isp_handle_t, wdma13_cfg, 64);
CHECK_OFF(isp_handle_t, wdma14_cfg, 68);
CHECK_OFF(isp_handle_t, wdma15_cfg, 72);
CHECK_OFF(isp_handle_t, dma_fbc0_cfg, 76);
CHECK_OFF(isp_handle_t, dma_fbc1_cfg, 80);
CHECK_OFF(isp_handle_t, dma_fbc2_cfg, 84);
CHECK_OFF(isp_handle_t, dma_fbc3_cfg, 88);
CHECK_SIZE(ISPSCL_CROP_WIN_t, 16);
CHECK_OFF(ISPSCL_CROP_WIN_t, x_start, 0);
CHECK_OFF(ISPSCL_CROP_WIN_t, y_start, 4);
CHECK_OFF(ISPSCL_CROP_WIN_t, width, 8);
CHECK_OFF(ISPSCL_CROP_WIN_t, height, 12);
CHECK_SIZE(ISPSCL_CONFIG_t, 40);
CHECK_OFF(ISPSCL_CONFIG_t, nInWidth, 0);
CHECK_OFF(ISPSCL_CONFIG_t, nInHeight, 4);
CHECK_OFF(ISPSCL_CONFIG_t, tInCropWin, 8);
CHECK_OFF(ISPSCL_CONFIG_t, nOutWidth, 24);
CHECK_OFF(ISPSCL_CONFIG_t, nOutHeight, 28);
CHECK_OFF(ISPSCL_CONFIG_t, eBayerId, 32);
CHECK_OFF(ISPSCL_CONFIG_t, bYC_Swap, 36);
CHECK_OFF(ISPSCL_CONFIG_t, bUV_Swap, 37);
CHECK_SIZE(struct VifHandle_s, 12);
CHECK_OFF(struct VifHandle_s, nHandle, 0);
CHECK_OFF(struct VifHandle_s, nBasePA, 4);
CHECK_OFF(struct VifHandle_s, nSize, 8);
CHECK_SIZE(VifHandle_t, 12);
CHECK_OFF(VifHandle_t, nHandle, 0);
CHECK_OFF(VifHandle_t, nBasePA, 4);
CHECK_OFF(VifHandle_t, nSize, 8);
CHECK_SIZE(Mercury6_reg_isp_vif, 512);
CHECK_SIZE(Mercury6_reg_padgpio, 512);
CHECK_SIZE(Mercury6_reg_padtop, 512);
CHECK_SIZE(Mercury6_reg_chiptop, 512);
CHECK_SIZE(Mercury6_reg_clkgen, 512);
CHECK_SIZE(Mercury6_reg_block, 512);
}
