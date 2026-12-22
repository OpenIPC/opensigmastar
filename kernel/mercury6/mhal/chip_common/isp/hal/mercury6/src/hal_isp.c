#include "../pub/Mercury6_reg_isp_3dnr0.h"
#include "../pub/Mercury6_reg_isp_3dnr1.h"
#include "../pub/Mercury6_reg_isp_3dnr2.h"
#include "../pub/Mercury6_reg_isp_3dnr3.h"
#include "../pub/Mercury6_reg_isp_3dnr4.h"
#include "../pub/Mercury6_reg_isp_3dnr5.h"
#include "../pub/Mercury6_reg_isp_af.h"
#include "../pub/Mercury6_reg_isp_af1.h"
#include "../pub/Mercury6_reg_isp_alsc.h"
#include "../pub/Mercury6_reg_isp_bnr.h"
#include "../pub/Mercury6_reg_isp_bpfc.h"
#include "../pub/Mercury6_reg_isp_ci.h"
#include "../pub/Mercury6_reg_isp_ct_spk.h"
#include "../pub/Mercury6_reg_isp_decomp.h"
#include "../pub/Mercury6_reg_isp_dma_fbc.h"
#include "../pub/Mercury6_reg_isp_dma0.h"
#include "../pub/Mercury6_reg_isp_dma1.h"
#include "../pub/Mercury6_reg_isp_dma420.h"
#include "../pub/Mercury6_reg_isp_dpc.h"
#include "../pub/Mercury6_reg_isp_fbcd.h"
#include "../pub/Mercury6_reg_isp_gain0.h"
#include "../pub/Mercury6_reg_isp_gain1.h"
#include "../pub/Mercury6_reg_isp_hdr.h"
#include "../pub/Mercury6_reg_isp_log.h"
#include "../pub/Mercury6_reg_isp_lsc.h"
#include "../pub/Mercury6_reg_isp_mlnr0.h"
#include "../pub/Mercury6_reg_isp_mlnr1.h"
#include "../pub/Mercury6_reg_isp_mload.h"
#include "../pub/Mercury6_reg_isp_pxl0.h"
#include "../pub/Mercury6_reg_isp_pxl1.h"
#include "../pub/Mercury6_reg_isp_rgbir.h"
#include "../pub/Mercury6_reg_isp_rot.h"
#include "../pub/Mercury6_reg_isp_shp.h"
#include "../pub/Mercury6_reg_isp_sta.h"
#include "../pub/Mercury6_reg_isp_wdr0.h"
#include "../pub/Mercury6_reg_isp_wdr1.h"
#include "../pub/Mercury6_reg_isp_xnr.h"
#include "../pub/Mercury6_reg_isp_xvr.h"
#include "../pub/Mercury6_reg_isp_yee0.h"
#include "../pub/Mercury6_reg_isp_yee1.h"
#include "../pub/Mercury6_reg_isp_yee2.h"
#include "../pub/Mercury6_reg_isp_yuv.h"
#include "../pub/Mercury6_reg_isp0.h"
#include "../pub/Mercury6_reg_isp1.h"
#include "../pub/Mercury6_reg_isp_scl.h"
#include "../pub/Mercury6_reg_isp_yuv2bay.h"
#include "cam_os_wrapper.h"
#include "../../../../common/mhal_common.h"
#include "../../../../../include/common/mhal_cmdq.h"
#include "../pub/hal_isp_af.h"
#include "../../../common/drv_ms_isp_general.h"
#include "../../../../common/hal_isp_cmdq_if.h"
#include "../pub/hal_isp.h"
#include "../inc/hal_isp_private.h"
#include "../inc/hal_clkpad.h"
#include "../inc/hal_reg_rw.h"
#include "../../../drv/inc/isplog.h"
#include "../pub/hal_interrupt_handler.h"
#include "../../../common/isp_mem_api.h"
#include "../pub/hal_isp_shadow.h"

int int_to_twos_complement(int in, int in_unsign, int in_bit, int out_bit);
int twos_complement_to_int(int in, int out_unsign, int in_bit, int out_bit);
static volatile Mercury6_reg_isp_dma0 *ISP_WDMABase(ISP_HAL_HANDLE hnd, IspDmaId_e id);
static inline volatile Mercury6_reg_isp_dma1 *ISP_RDMABase(ISP_HAL_HANDLE hnd, IspDmaId_e id);
int ISP_RDMAEnable(ISP_HAL_HANDLE hnd, IspDmaId_e id, MS_BOOL enable);
int ISP_RDMAisEnable(ISP_HAL_HANDLE hnd, IspDmaId_e id);
int ISP_RDMAAuto(ISP_HAL_HANDLE hnd, IspDmaId_e id, MS_BOOL enable);
int ISP_RDMASwTrig(ISP_HAL_HANDLE hnd, IspDmaId_e id);
int ISP_RDMASetHighPri(ISP_HAL_HANDLE hnd, IspDmaId_e id, MS_BOOL enable);
int ISP_RDMAReqThd(ISP_HAL_HANDLE hnd, IspDmaId_e id, int thd);
int ISP_RDMAReqHighPriThd(ISP_HAL_HANDLE hnd, IspDmaId_e id, int thd);
int ISP_RDMAReqBustNum(ISP_HAL_HANDLE hnd, IspDmaId_e id, int num);
int ISP_RDMAReqBlank(ISP_HAL_HANDLE hnd, IspDmaId_e id, int blank);
int ISP_RDMABaseAddr(ISP_HAL_HANDLE hnd, IspDmaId_e id, unsigned int addr);
MS_BOOL ISP_RDMAisBusy(ISP_HAL_HANDLE hnd, IspDmaId_e id);
int ISP_RDMAReset(ISP_HAL_HANDLE hnd, IspDmaId_e id);
int ISP_RDMADataPrecision(ISP_HAL_HANDLE hnd, IspDmaId_e id, ISP_DATAPRECISION prec);
int ISP_RDMASetPitch(ISP_HAL_HANDLE hnd, IspDmaId_e id, int width, int height, ISP_DATAPRECISION prec, u32 u32Pitch, u16 u16StartX);
int ISP_WDMAisEnable(ISP_HAL_HANDLE hnd, IspDmaId_e id);
int ISP_WDMAAuto(ISP_HAL_HANDLE hnd, IspDmaId_e id, MS_BOOL enable);
int ISP_WDMAisAuto(ISP_HAL_HANDLE hnd, IspDmaId_e id);
int ISP_WDMASwTrig(ISP_HAL_HANDLE hnd, IspDmaId_e id);
int ISP_WDMASetHighPri(ISP_HAL_HANDLE hnd, IspDmaId_e id, MS_BOOL enable);
int ISP_WDMAReqThd(ISP_HAL_HANDLE hnd, IspDmaId_e id, int thd);
int ISP_WDMAReqHighPriThd(ISP_HAL_HANDLE hnd, IspDmaId_e id, int thd);
int ISP_WDMAReqBustNum(ISP_HAL_HANDLE hnd, IspDmaId_e id, int num);
int ISP_WDMAAutoAlign(ISP_HAL_HANDLE hnd, IspDmaId_e id, MS_BOOL enable);
int ISP_WDMACheckLBFull(ISP_HAL_HANDLE hnd, IspDmaId_e id, MS_BOOL *full);
int ISP_WDMAStatusClear(ISP_HAL_HANDLE hnd, IspDmaId_e id);
int ISP_WDMABaseAddr(ISP_HAL_HANDLE hnd, IspDmaId_e id, unsigned int addr);
MS_BOOL ISP_WDMAisBusy(ISP_HAL_HANDLE hnd, IspDmaId_e id);
int ISP_WDMADataPrecision(ISP_HAL_HANDLE hnd, IspDmaId_e id, ISP_DATAPRECISION prec);
int ISP_DMARingBufferEnable(ISP_HAL_HANDLE hnd, IspDmaId_e id, MS_BOOL enable);
int ISP_DMARingBufferIsEnable(ISP_HAL_HANDLE hnd, IspDmaId_e id);
int ISP_DMASetRingBufferSize(ISP_HAL_HANDLE hnd, IspDmaId_e id, int size);
int ISP_WDMASetPitch(ISP_HAL_HANDLE hnd, IspDmaId_e id, int width, int height, ISP_DATAPRECISION pitch);
int ISP_WdmaReset(ISP_HAL_HANDLE hnd, IspDmaId_e id);
int ISP_WDMASetLineCnt(ISP_HAL_HANDLE hnd, IspDmaId_e id, unsigned int iline_cnt);
int ISP_WDMASetLineCnt2(ISP_HAL_HANDLE hnd, IspDmaId_e id, unsigned int iline_cnt);
int ISP_WDMASetDummyConfig(ISP_HAL_HANDLE hnd, IspDmaId_e id, unsigned int nValue);
inline int ISP_DmaCompressEnable(ISP_HAL_HANDLE hnd, MS_BOOL enable);
int ISP_DmaFbcEnable(ISP_HAL_HANDLE hnd, IspDmaId_e id, MS_BOOL enable);
inline int ISP_DmaFbdEnable(ISP_HAL_HANDLE hnd, IspDmaId_e id, MS_BOOL enable);
int ISP_WdmaFifoConfig(ISP_HAL_HANDLE hnd, MS_BOOL bHdrRtMode);
int ISP_DmaFbcVsyncSelection(ISP_HAL_HANDLE hnd, IspWdmaFbcVsyncSelection eSelection);
int ISP_DmaFbdFrameWidth(ISP_HAL_HANDLE hnd, IspDmaId_e id, int width);
int ISP_DMA_DBF_Enable(ISP_HAL_HANDLE hnd, IspDmaId_e id, MS_BOOL bEn);
unsigned int ISP_ExtWdmaGetId(void);
int ISP_IsExtWdam420(void);
inline int ISP_IsExtWdam2(void);
MS_BOOL HalIsp_IsExtWdamEnable(ISP_HAL_HANDLE hnd);
u16 HalIsp_ExtWdmaGetLineCnt(ISP_HAL_HANDLE hnd);
inline int HalIsp_ExtWdmaEnable(ISP_HAL_HANDLE hnd, MS_BOOL bEnable, MS_BOOL bForceRiuEn);
int HalIsp_ExtWdmaMiuConfig(ISP_HAL_HANDLE hnd, ISP_EXT_WDMA_ATTR tIspExtWdmaAttr);
void HalIsp_ExtWdmaGetDomainInfo(ISP_EXT_WDMA_ATTR tIspExtWdmaAttr, unsigned int *pnYUV_Mode);
int HalIsp_ExtWdmaSetModeConfig(ISP_HAL_HANDLE hnd, ISP_EXT_WDMA_ATTR tIspExtWdmaAttr);
void HalIsp_ExtWdmaGetDomainSize(ISP_EXT_WDMA_ATTR tIspExtWdmaAttr, unsigned int *pnY_Size, unsigned int *pnC_Size, unsigned int *pnV_Size);
int HalIsp_ExtWdmaSetBaseAddr(ISP_HAL_HANDLE hnd, ISP_EXT_WDMA_ATTR tIspExtWdmaAttr);
int HalIsp_ExtWdmaGetBaseAddr(ISP_HAL_HANDLE hnd, u32 *u32AddrY, u32 *u32AddrC, u32 *u32AddrV);
int HalIsp_ExtWdmaSetSize(ISP_HAL_HANDLE hnd, ISP_EXT_WDMA_ATTR tIspExtWdmaAttr);
int HalIsp_ExtWdmaSetCrop(ISP_HAL_HANDLE hnd, ISP_EXT_WDMA_ATTR tIspExtWdmaAttr);
int HalIsp_ExtWdmaActConfig(ISP_HAL_HANDLE hnd, ISP_EXT_WDMA_ATTR tIspExtWdmaAttr);
inline int ISP_SetISPCrop(ISP_HAL_HANDLE hnd, ISP_PIPE_e isp_pipe, ISP_CROP_WIN win);
inline int ISP_GetISPCrop(ISP_HAL_HANDLE hnd, ISP_PIPE_e isp_pipe, ISP_CROP_WIN *win);
int ISP_SetBayerScaler(ISP_HAL_HANDLE hnd, ISP_PIPE_e isp_pipe, IspBayerSclCfg_t *pBSCfg);
int ISP_SetWDMACrop(ISP_HAL_HANDLE hnd, ISP_PIPE_e isp_pipe, ISP_CROP_WIN win);
int ISP_GetWDMACrop(ISP_HAL_HANDLE hnd, ISP_PIPE_e isp_pipe, ISP_CROP_WIN *win);
int ISP_ConfigIspPipeSrcMux(ISP_HAL_HANDLE hnd, unsigned int nPipe, unsigned int nAffId, unsigned int nVcCh);
int ISP_ISPMasterEnable(ISP_HAL_HANDLE hnd, MS_BOOL enable);
inline int ISP_SenClkPol(ISP_HAL_HANDLE hnd, CLK_POL pol);
inline int ISP_SenPCLKDelay(ISP_HAL_HANDLE hnd, int delay);
int ISP_SenDataType(ISP_HAL_HANDLE hnd, ISP_PIPE_e isp_pipe, SEN_DATATYPE type);
int ISP_GetSenDataType(ISP_HAL_HANDLE hnd, ISP_PIPE_e isp_pipe, SEN_DATATYPE *type);
int ISP_SenDataPrecision(ISP_HAL_HANDLE hnd, IspDmaId_e eIspDmaId, ISP_DATAPRECISION fmt);
int ISP_GetSenDataPrecision(ISP_HAL_HANDLE hnd, IspDmaId_e eIspDmaId, ISP_DATAPRECISION *fmt);
int ISP_SenFmtConv(ISP_HAL_HANDLE hnd, SEN_FMT_CONV_MODE method);
int ISP_SenBayerFmt(ISP_HAL_HANDLE hnd, ISP_PIPE_e isp_pipe, SEN_BAYER bayer);
int ISP_SenRGBIRFmt(ISP_HAL_HANDLE hnd, SEN_RGBIR RGBIR_ID);
int ISP_SenYCOrder(ISP_HAL_HANDLE hnd, ISP_PIPE_e isp_pipe, SEN_YC_ORDER order);
int ISP_GetYuvPipeId(void);
int ISP_RMUXSrc(ISP_HAL_HANDLE hnd, ISP_PIPE_e isp_pipe, ISP_RMUX src);
int ISP_WMUXSrc(ISP_HAL_HANDLE hnd, ISP_PIPE_e isp_pipe, ISP_WMUX src);
int ISP_RVFSrc(ISP_HAL_HANDLE hnd, SIF_RVF rvf);
int ISP_SensorBus(ISP_HAL_HANDLE hnd, SIF_BUS type);
inline int ISP_GetSensorBus(ISP_HAL_HANDLE hnd, SIF_BUS *type);
int ISP_HsyncPipeDelayYCmode(ISP_HAL_HANDLE hnd, int value);
int ISP_HsyncPipeDelayYCmodeMask(ISP_HAL_HANDLE hnd, int value);
int ISP_ICPASync(ISP_HAL_HANDLE hnd, ISP_PIPE_e eIsp_Pipe, MS_BOOL enable);
int ISP_IQEnable(ISP_HAL_HANDLE hnd, ISP_IQ_BLK blk, u8 enable);
inline int ISP_ClearAEAWBStats(ISP_HAL_HANDLE hnd);
int ISP_EnableISP(ISP_HAL_HANDLE hnd, ISP_PIPE_e isp_pipe, MS_BOOL enable);
int ISP_BypassISP(ISP_HAL_HANDLE hnd, MS_BOOL enable);
int ISP_SWReset(ISP_HAL_HANDLE hnd, ISP_PIPE_e isp_pipe, MS_BOOL enable);
inline int ISP_IrqResetSwIf(ISP_HAL_HANDLE hnd, ISP_PIPE_e isp_pipe, MS_BOOL enable);
void ISP_IrqResetIp(ISP_HAL_HANDLE hnd, u32 nResetIpFlag);
int ISP_AFIFOSWReset(ISP_HAL_HANDLE hnd, MS_BOOL enable);
int ISP_WdmaSwReset(ISP_HAL_HANDLE hnd, MS_BOOL enable);
int ISP_RdmaSwReset(ISP_HAL_HANDLE hnd, MS_BOOL enable);
int ISP_Dma420SwReset(ISP_HAL_HANDLE hnd, MS_BOOL enable);
int ISP_MloadSwReset(ISP_HAL_HANDLE hnd, MS_BOOL enable);
int ISP_RiuSwReset(ISP_HAL_HANDLE hnd, MS_BOOL enable);
int ISP_RotationSWReset(ISP_HAL_HANDLE hnd, MS_BOOL enable);
int ISP_EnableDblBuf(ISP_HAL_HANDLE hnd, ISP_PIPE_e isp_pipe, MS_BOOL enable);
int ISP_TriggerDblBuf(ISP_HAL_HANDLE hnd, ISP_PIPE_e isp_pipe);
inline int ISP_3DSensorReset(ISP_HAL_HANDLE hnd, int idx, MS_BOOL reset);
int ISP_3DSensorPowerOff(ISP_HAL_HANDLE hnd, int idx, MS_BOOL powerdn);
int ISP_InputEnable(ISP_HAL_HANDLE hnd, MS_BOOL en);
int ISP_Isp2SclEnable(ISP_HAL_HANDLE hnd, MS_BOOL enable);
int ISP_BayerTopClkEnable(ISP_HAL_HANDLE hnd, MS_BOOL enable);
int ISP_PixelTopClkEnable(ISP_HAL_HANDLE hnd, MS_BOOL enable);
int ISP_DpcClkEnable(ISP_HAL_HANDLE hnd, MS_BOOL enable);
int ISP_WdrClkEnable(ISP_HAL_HANDLE hnd, MS_BOOL enable);
inline int ISP_InterfaceClkEnable(ISP_HAL_HANDLE hnd, ISP_PIPE_e isp_pipe, MS_BOOL enable);
int ISP_AE_SetIntBlockRowNum(ISP_HAL_HANDLE hnd, volatile u32 u4Num);
int ISP_AE_SetSubWinCfg(ISP_HAL_HANDLE hnd, ISP_AE_SUBWIN_IDX idx, ISP_AE_SUBWIN win);
int ISP_AE_SetDgain(ISP_HAL_HANDLE hnd, int enable0, int dgain0, int enable1, int dgain1);
int ISP_AE_SetDgain_P1(ISP_HAL_HANDLE hnd, int enable, int dgain);
int ISP_AE_SetDgain_Post(ISP_HAL_HANDLE hnd, int enable, int dgain);
int ISP_AE_StatsEnable(ISP_HAL_HANDLE hnd, MS_BOOL enable);
inline int ISP_AE_SourceSelect(ISP_HAL_HANDLE hnd, volatile ISP_AE_SOURCE_SELECT eSource);
int ISP_AE_SetWin(ISP_HAL_HANDLE hnd, ISP_AE_WIN win);
int ISP_AE_GetWin(ISP_HAL_HANDLE hnd, ISP_AEAWB_WIN *win);
int ISP_AE_GetStats(ISP_HAL_HANDLE hnd, ISP_AE_STATIS *stats);
int ISP_AE_SetStatsBuf(ISP_HAL_HANDLE hnd, u32 miu_addr);
int ISP_AWB_StatsEnable(ISP_HAL_HANDLE hnd, MS_BOOL enable);
int ISP_AWB_GetStatsEnable(ISP_HAL_HANDLE hnd, MS_BOOL *penable);
int ISP_AEAWB_StatsMode(ISP_HAL_HANDLE hnd, ISP_AEAWB_STATS_MODE mode);
int ISP_AWB_SetWin(ISP_HAL_HANDLE hnd, RECT_t tImgSize, ISP_AWB_WIN win);
inline int ISP_AWB_SourceSelect(ISP_HAL_HANDLE hnd, volatile ISP_AWB_SOURCE_SELECT eSource);
int ISP_AWB_GetSourceSelect(ISP_HAL_HANDLE hnd, ISP_AWB_SOURCE_SELECT *peSource);
int ISP_AWB_GetStats(ISP_HAL_HANDLE hnd, ISP_AWB_STATIS *stats);
int ISP_AWB_SetStatsBuf(ISP_HAL_HANDLE hnd, u32 miu_addr);
int ISP_AF_StatsEnable(ISP_HAL_HANDLE hnd, MS_BOOL enable, MS_BOOL bInit);
inline int ISP_AF_SourceSelect(ISP_HAL_HANDLE hnd, volatile ISP_AF_SOURCE_SELECT eSource);
int ISP_AF_GetSourceSelect(ISP_HAL_HANDLE hnd, u8 *eSource);
int ISP_AF_SetStatsMode(ISP_HAL_HANDLE hnd, ISP_AF_STATS_MODE mode);
int ISP_AF_SetROIMode(ISP_HAL_HANDLE hnd, ISP_AF_ROI_MODE mode, u32 vertical_block_number);
int ISP_AF_GetROIMode(ISP_HAL_HANDLE hnd, volatile ISP_AF_ROI_MODE *pmode, u32 *pvertical_block_number);
int ISP_AF_SetYParam(ISP_HAL_HANDLE hnd, u8 r, u8 g, u8 b);
int ISP_AF_GetYParam(ISP_HAL_HANDLE hnd, u8 *r, u8 *g, u8 *b);
int ISP_AF_SetPreFilter(ISP_HAL_HANDLE hnd, const ISP_AF_PRE_FILTER *pData);
int ISP_AF_GetPreFilter(ISP_HAL_HANDLE hnd, volatile ISP_AF_PRE_FILTER *pData);
int ISP_AF_SetYMap(ISP_HAL_HANDLE hnd, const ISP_AF_YMAP *pData);
int ISP_AF_GetYMap(ISP_HAL_HANDLE hnd, volatile ISP_AF_YMAP *pData);
int ISP_AF_SetLdg(ISP_HAL_HANDLE hnd, const ISP_AF_LDG *pData);
int ISP_AF_GetLdg(ISP_HAL_HANDLE hnd, volatile ISP_AF_LDG *pData);
int ISP_AF_GetNumWins(ISP_HAL_HANDLE hnd, volatile int *num);
int ISP_AF_SetWins(ISP_HAL_HANDLE hnd, ISP_AF_WIN win, int idx);
int ISP_AF_GetWins(ISP_HAL_HANDLE hnd, volatile ISP_AF_WIN *win, int idx);
int ISP_AF_SetStatsBuf(ISP_HAL_HANDLE hnd, u32 miu_addr);
int ISP_AF_GetStats(ISP_HAL_HANDLE hnd, volatile ISP_AF_STATS *stats, int idx);
int ISP_AF_SetFilterAttr(ISP_HAL_HANDLE hnd, const ISP_AF_FILTER_ATTR *paf_filter_attr);
int ISP_AF_GetFilterAttr(ISP_HAL_HANDLE hnd, volatile ISP_AF_FILTER_ATTR *paf_filter_attr);
int ISP_AF_SetFilterSq(ISP_HAL_HANDLE hnd, const ISP_AF_FILTERSQ *paf_filtersq);
int ISP_AF_GetFilterSq(ISP_HAL_HANDLE hnd, volatile ISP_AF_FILTERSQ *paf_filtersq);
int ISP_MOT_StatsEnable(ISP_HAL_HANDLE hnd, MS_BOOL enable);
int ISP_MOT_SetAttr(ISP_HAL_HANDLE hnd, ISP_MOT_ATTR attr);
int ISP_HISTO_StatsEnable(ISP_HAL_HANDLE hnd, MS_BOOL enable, int idx);
inline int ISP_HISTO_SourceSelect(ISP_HAL_HANDLE hnd, volatile ISP_HISTO_SOURCE_SELECT eSource);
int ISP_HISTO_SetAttr(ISP_HAL_HANDLE hnd, ISP_HISTO_ATTR *attr);
int ISP_HISTO_SetWins(ISP_HAL_HANDLE hnd, ISP_HISTO_WIN *win, int idx);
int ISP_HISTO_GetWins(ISP_HAL_HANDLE hnd, volatile ISP_HISTO_WIN *win, int idx);
int ISP_HISTO_SetStatsBuf(ISP_HAL_HANDLE hnd, u32 miu_addr);
int ISP_RGBIR_StatsEnable(ISP_HAL_HANDLE hnd, MS_BOOL enable);
int ISP_RGBIR_SetAttr(ISP_HAL_HANDLE hnd, ISP_RGBIR_ATTR *attr);
int ISP_RGBIR_SetWins(ISP_HAL_HANDLE hnd, ISP_RGBIR_WIN *win);
int ISP_RGBIR_GetWins(ISP_HAL_HANDLE hnd, ISP_RGBIR_WIN *win);
int ISP_RGBIR_SetStatsBuf(ISP_HAL_HANDLE hnd, u32 miu_addr);
int ISP_RGBIR_SetMonitorEnable(ISP_HAL_HANDLE hnd);
int ISP_HDR_StatsEnable(ISP_HAL_HANDLE hnd, MS_BOOL enable);
int ISP_HDR_SetStatsBUF(ISP_HAL_HANDLE hnd, int addr);
int ISP_ISPDP_GatedClk(ISP_HAL_HANDLE hnd, MS_BOOL enable);
int ISP_Raw_GatedClk(ISP_HAL_HANDLE hnd, MS_BOOL enable);
int ISP_Kernel_GatedClk(ISP_HAL_HANDLE hnd, MS_BOOL enable);
int ISP_LatchMode(ISP_HAL_HANDLE hnd, MS_BOOL enable);
int ISP_DPRstEveryVsync(ISP_HAL_HANDLE hnd, MS_BOOL enable);
int ISP_DisableRawDNClk(ISP_HAL_HANDLE hnd, MS_BOOL enable);
int ISP_DisableISPDPClk(ISP_HAL_HANDLE hnd, MS_BOOL enable);
int ISP_EnableRawDNWDMAClk(ISP_HAL_HANDLE hnd, ISP_PIPE_e isp_pipe, MS_BOOL enable);
int ISP_SetAWBDSPMode(ISP_HAL_HANDLE hnd, ISP_AWBDSP_Mode mode);
int ISP_GetSenLineCnt(ISP_HAL_HANDLE hnd, int *cnt);
int ISP_isISPBusy(ISP_HAL_HANDLE hnd);
int ISP_isFIFOFull(ISP_HAL_HANDLE hnd);
u16 ISP_GetFifoMaxValid(ISP_HAL_HANDLE hnd, IspDmaId_e id);
int ISP_SetIspOutputLineCountInt(ISP_HAL_HANDLE hnd, ISP_PIPE_e isp_pipe, volatile u32 Line);
int ISP_SetLineCountInt0(ISP_HAL_HANDLE hnd, u32 Line);
int ISP_SetLineCountInt1(ISP_HAL_HANDLE hnd, u32 Line);
int ISP_SetLineCountInt2(ISP_HAL_HANDLE hnd, u32 Line);
int ISP_SetHDRBufLineCountY(ISP_HAL_HANDLE hnd, u32 Line);
int ISP_SetHDRCoreLineCountY(ISP_HAL_HANDLE hnd, u32 Line);
u32 ISP_GetDbgOut(ISP_HAL_HANDLE hnd, u32 mode, u32 mux);
u32 ISP_GetDbgOutLineCnt(ISP_HAL_HANDLE hnd);
u32 ISP_GetDbgOutPixelCnt(ISP_HAL_HANDLE hnd);
u32 ISP_GetDbgInputPixelCnt(ISP_HAL_HANDLE hnd);
inline u32 ISP_GetDbgInputLineCnt(ISP_HAL_HANDLE hnd);
u32 ISP_GetDbgSclAck(ISP_HAL_HANDLE hnd);
u32 ISP_GetDbgRotBaseAddr(ISP_HAL_HANDLE hnd);
u32 ISP_GetDbg3DNRRingIndex(ISP_HAL_HANDLE hnd);
u32 ISP_GetDbgMiscDone(ISP_HAL_HANDLE hnd);
int HalIsp_InitReg(ISP_HAL_HANDLE hnd);
int HalIsp_InitSwIfWdma(ISP_HAL_HANDLE hnd);
int HalIsp_DeinitSwIfWdma(ISP_HAL_HANDLE hnd);
MS_BOOL HalIsp_IsFrameMode(ISP_HAL_HANDLE hnd);
int ISP_WdmaEnable(ISP_HAL_HANDLE hnd, IspDmaId_e id, MS_BOOL enable, MS_BOOL bForceRiuEn);
u32 ISP_VDOSInit(ISP_HAL_HANDLE hnd);
int ISP_RAW_Store_Mode(ISP_HAL_HANDLE hnd, IspDmaId_e eIspDmaId, ISP_DMA_POSITION_e eIspDmaPos, unsigned int nMode);
int ISP_RAW_Fetch_Mode(ISP_HAL_HANDLE hnd, IspDmaId_e eIspDmaId, ISP_DMA_POSITION_e eIspDmaPos, u32 nMode);
int ISP_4Pixel_Data_Pak_AtMsb_To_Wdma(ISP_HAL_HANDLE hnd, IspDmaId_e eIspDmaId, MS_BOOL enable);
int ISP_Gamma16to12_Enable(ISP_HAL_HANDLE hnd, MS_BOOL enable);
int ISP_EnableISP_HDR(ISP_HAL_HANDLE hnd, MS_BOOL enable);
int ISP_StatisticsMloadMiuSel(ISP_HAL_HANDLE hnd, u16 statistics_mload_miu_sel);
int ISP_Statistics1MiuSel(ISP_HAL_HANDLE hnd, u16 statistics1_miu_sel);
int ISP_RDMAMiuSel(ISP_HAL_HANDLE hnd, IspDmaId_e id, u16 rdma_miu_sel);
int ISP_RDMABaseAddrEx(ISP_HAL_HANDLE hnd, IspDmaId_e id, unsigned int addr, u16 frame_index);
int ISP_RDMASetCurrentFrameIndex(ISP_HAL_HANDLE hnd, IspDmaId_e id, u16 frame_index);
int ISP_RDMASetFrameIndexMode(ISP_HAL_HANDLE hnd, IspDmaId_e id, u16 frame_index_mode);
int ISP_RDMAStartLineCntThreshold(ISP_HAL_HANDLE hnd, IspDmaId_e id, u16 line_cnt_thres);
int ISP_RdmaVsyncFromLineOrExt(ISP_HAL_HANDLE hnd, IspDmaId_e id, u16 ext_or_line_num);
int ISP_RdmaAutoTriggerModeSelect(ISP_HAL_HANDLE hnd, IspDmaId_e id, u16 auto_trigger_mode_sel);
int ISP_WDMAMiuSel(ISP_HAL_HANDLE hnd, IspDmaId_e id, u16 wdma_miu_sel);
int ISP_WDMABaseAddrEx(ISP_HAL_HANDLE hnd, IspDmaId_e id, unsigned int addr, u16 frame_index);
int ISP_WDMASetCurrentFrameIndex(ISP_HAL_HANDLE hnd, IspDmaId_e id, u16 frame_index);
int ISP_WDMASetFrameIndexMode(ISP_HAL_HANDLE hnd, IspDmaId_e id, u16 frame_index_mode);
int ISP_WDMAStartLineCntThreshold(ISP_HAL_HANDLE hnd, IspDmaId_e id, u16 line_cnt_thres);
int ISP_WdmaGenVsyncLineToRdma(ISP_HAL_HANDLE hnd, IspDmaId_e id, u16 vsync_line);
int ISP_InputImageResolution(ISP_HAL_HANDLE hnd, ISP_PIPE_e isp_pipe, u16 in_width, u16 in_height);
int ISP_DNRPreHistDsSelect(ISP_HAL_HANDLE hnd, u32 dnr_engine, IspDNRPreHistDS_e ePreHistDSMode);
int ISP_DNRSetRdmaConfig(ISP_HAL_HANDLE hnd, u32 dnr_engine, u16 u16Width, u16 u16Height, Isp3DNRCompressLevel_e dnr_comp_level, IspDNRPreHistDS_e ePreHistDSMode, u8 u8ReqThrd, u8 u8ReqMax);
int ISP_DNRSetWdmaConfig(ISP_HAL_HANDLE hnd, u32 dnr_engine, u16 u16Width, u16 u16Height, Isp3DNRCompressLevel_e dnr_comp_level, IspDNRPreHistDS_e ePreHistDSMode, u8 u8ReqThrd, u8 u8ReqMax);
int ISP_DNRSetInputImageResolution(ISP_HAL_HANDLE hnd, u32 dnr_engine, u16 u16Width, u16 u16Height);
int ISP_DNRSetBayerFmt(ISP_HAL_HANDLE hnd, u32 dnr_engine, SEN_BAYER bayer);
int ISP_DNRSetHistoryFrameAddress(ISP_HAL_HANDLE hnd, u32 dnr_engine, u32 u32Buffer);
int ISP_DNRSetReferenceFrameAddress(ISP_HAL_HANDLE hnd, u32 dnr_engine, u32 *pRdmaBuf, u32 *pWdmaBuf, MS_BOOL bRingEn);
int ISP_DNREnable3DNR(ISP_HAL_HANDLE hnd, u32 dnr_engine, MS_BOOL enable);
int ISP_DNREnable2DNR(ISP_HAL_HANDLE hnd, u32 dnr_engine, MS_BOOL enable);
int ISP_DNRTrigger1stFrame(ISP_HAL_HANDLE hnd, u32 dnr_engine);
int ISP_DNREngineParallelMode(ISP_HAL_HANDLE hnd, MS_BOOL enable);
int ISP_DNREngineClockEnable(ISP_HAL_HANDLE hnd, u32 dnr_engine, MS_BOOL enable);
int ISP_DNREngineEnable(ISP_HAL_HANDLE hnd, u32 dnr_engine, MS_BOOL enable);
int ISP_DNREngineSWReset(ISP_HAL_HANDLE hnd, u32 dnr_engine, MS_BOOL reset);
int ISP_DNRReadIQNoiseEst(ISP_HAL_HANDLE hnd, u32 dnr_engine, u16 *pdnr_iq_noise_est, u16 *pSrcNE);
int ISP_HDRReadDynamicAlignEst(ISP_HAL_HANDLE hnd, u32 dnr_engine, u16 *pdnr_iq_dynamic_est);
int ISP_DNRRdmaMiuSel(ISP_HAL_HANDLE hnd, u32 dnr_engine, u16 dnr_rmda_miu_sel);
int ISP_DNRWdmaMiuSel(ISP_HAL_HANDLE hnd, u32 dnr_engine, u16 dnr_wmda_miu_sel);
int ISP_DNRCompressBitDepth(ISP_HAL_HANDLE hnd, u32 dnr_engine, Isp3DNRCompressLevel_e dnr_comp_level, u16 u16Width);
int ISP_DNRSetDMARingMode(ISP_HAL_HANDLE hnd, MS_BOOL enable);
int ISP_DNRDataArrangeMode(ISP_HAL_HANDLE hnd, IspDNRDataArrange_e eArrangeMode);
int ISP_DNRSetBlockWidth(ISP_HAL_HANDLE hnd, IspDNRBlockWidth_e eBlockWidth);
int ISP_DNRDramRowMode(ISP_HAL_HANDLE hnd, IspDNRDramRowMode_e eRowMode);
int ISP_DNRBlockHorizontalCnt(ISP_HAL_HANDLE hnd, u16 u16BlockCnt);
inline int ISP_DNR_SelectPosition(ISP_HAL_HANDLE hnd, MS_BOOL bEnable, ISP_DNR_PATH_SEL eDnrSel);
u32 HalIsp_3DNR_CalRefBufSize(u32 nWidth, u32 nHeight, IspDNRDataArrange_e eDataMode, IspDNRBitDepth_e eBitDepth, IspDNRDramRowMode_e eRowNum, IspDNRBlockWidth_e eBlockWidth);
u32 HalIsp_3DNR_CalHistBufSize(u32 nWidth, u32 nHeight, IspDNRPreHistDS_e ePreHistDS);
int ISP_3DNR_PV_Enable(ISP_HAL_HANDLE hnd);
int ISP_IMI_Enable(ISP_HAL_HANDLE hnd, MS_BOOL bEn, u32 nMiuAddr);
int ISP_IMI_ReservedSize(void);
int ISP_IMI_GetWidthLimit(void);
int ISP_ROTEngineEnable(ISP_HAL_HANDLE hnd, MS_BOOL enable);
int ISP_ROTEngineSWReset(ISP_HAL_HANDLE hnd, MS_BOOL reset);
int ISP_ROTRDMAEnable(ISP_HAL_HANDLE hnd, MS_BOOL enable);
int ISP_ROTSetRDMARingMode(ISP_HAL_HANDLE hnd, MS_BOOL enable, u8 u8BufNum);
int ISP_ROTBitDepth(ISP_HAL_HANDLE hnd, IspDNRBitDepth_e rot_bit_depth, u16 u16Width);
MS_BOOL ISP_RotEngineIsEnable(IspRotationType_e eRotDirection);
int ISP_ROTDirection(ISP_HAL_HANDLE hnd, IspRotationType_e eRotDirection);
int ISP_ROTSetRDMABaseAddr(ISP_HAL_HANDLE hnd, u32 *pu32AddrBase, MS_BOOL bRingEn);
int ISP_ROTRdmaHBlanking(ISP_HAL_HANDLE hnd, u16 u16HBlanking);
int ISP_ROTSetFramePeriod(ISP_HAL_HANDLE hnd, u32 frame_period_by_us, u16 u16InWidth, u16 u16InHeight);
int ISP_ROTSetInputImageResolution(ISP_HAL_HANDLE hnd, u16 u16Width, u16 u16Height);
int ISP_ROTGetInputImageResolution(ISP_HAL_HANDLE hnd, u16 *u16Width, u16 *u16Height);
int ISP_ROTRDMAMiuReqNum(ISP_HAL_HANDLE hnd, u8 u8ReqNum);
int ISP_ROTRDMAMiuReqCycle(ISP_HAL_HANDLE hnd, u8 u8ReqCycle);
u16 ISP_ROTGetOutputLineCnt(ISP_HAL_HANDLE hnd);
int ISP_ROTDataArrangeMode(ISP_HAL_HANDLE hnd, IspDNRDataArrange_e eArrangeMode);
int ISP_ROTSetBlockWidth(ISP_HAL_HANDLE hnd, IspDNRBlockWidth_e eBlockWidth);
int ISP_ROTDramRowMode(ISP_HAL_HANDLE hnd, IspDNRDramRowMode_e eRowMode);
int ISP_MotionEnable(ISP_HAL_HANDLE hnd, MS_BOOL enable);
int ISP_MotionSetBaseAddr(ISP_HAL_HANDLE hnd, u32 *pu32WdmaAddrBase, u32 *pu32RdmaAddrBase, MS_BOOL bRingEn);
int ISP_MotionWdmaMiuReqNum(ISP_HAL_HANDLE hnd, u8 u8ReqNum);
int ISP_MotionWdmaMiuReqCycle(ISP_HAL_HANDLE hnd, u8 u8ReqCycle);
int ISP_MotionRdmaMiuReqNum(ISP_HAL_HANDLE hnd, u8 u8ReqNum);
int ISP_MotionRdmaMiuReqCycle(ISP_HAL_HANDLE hnd, u8 u8ReqCycle);
u32 ISP_MotionCalRefBufSize(u32 nWidth, u32 nHeight);
int ISP_NE_SetStatsBuf(ISP_HAL_HANDLE hnd, u32 miu_addr);
inline MS_BOOL ISP_NE_IsSupported(void);
inline u32 ISP_NE_CalRefBufSize(void);
int ISP_NE_Enable(ISP_HAL_HANDLE hnd, MS_BOOL enable);
void ISP_WDRSetWdrMloadBuffer(ISP_HAL_HANDLE hnd, u32 u32Buffer);
void ISP_WDRSetWdrGlobalSize(ISP_HAL_HANDLE hnd, u16 u16Width, u16 u16Height);
void ISP_WDRSetWdrLocalSize(ISP_HAL_HANDLE hnd, u16 u16Width, u16 u16Height);
void ISP_WDRSetWdrLocalSizeEX(ISP_HAL_HANDLE hnd, u16 u16Width, u16 u16Height, u8 u8BoxNum, u8 u8BoxToWinRatio);
int ISP_WDRReadDefogStatis(ISP_HAL_HANDLE hnd, u16 *pdefog_statis);
int ISP_WDRMultipleFrameEnable(ISP_HAL_HANDLE hnd, MS_BOOL bEnable);
void ISP_SaveDebugValue(ISP_HAL_HANDLE hnd, u16 value);
int HalIspWriteRegWithBankAddr(u32 u32BankAddr, u16 u16Value);
u16 HalIspReadRegWithBankAddr(u32 u32BankAddr);
unsigned int HalIspVif_GetHdrChOffset(void);
unsigned int HalIspVif_GetSensorMask(ISP_HAL_HANDLE hnd);
MS_BOOL HalIspVif_SensorMask(ISP_HAL_HANDLE hnd, u32 ch, MS_BOOL OnOff);
MS_BOOL HalIspGetInputMask(ISP_HAL_HANDLE hnd, u32 ch);
inline MS_BOOL HalIspInputMask(ISP_HAL_HANDLE hnd, u32 ch, MS_BOOL OnOff);
IspCmdqIf_t *HalIsp_ChangeCmdqIF(ISP_HAL_HANDLE *hnd, IspCmdqIf_t *pNew);
void HalIsp_ClrCmdqIrq(ISP_HAL_HANDLE hnd, u32 u32Event);
void HalIsp_MaskCmdqIrq(ISP_HAL_HANDLE hnd, u32 u32Event, MS_BOOL bEn);
void HalIsp_ForceCmdqIrq(ISP_HAL_HANDLE hnd, u32 u32Event, MS_BOOL bEn);
void HalIsp_PollCmdqIrq(ISP_HAL_HANDLE hnd, u32 u32Event, u32 u32PollTime);
void HalIsp_GetMaskCmdqIrq(ISP_HAL_HANDLE hnd, u16 *pu16Mask0, u16 *pu16Mask1);
u32 HalIsp_GetCmdqBuffSizePerFrame(void);
int ISP_GetIpCmdsqTrigBusId(ISP_HAL_HANDLE hnd, u32 u32Event);
int ISP_SetRdmaFenceID(ISP_HAL_HANDLE hnd, IspDmaId_e id, u16 nFenceID);
u16 ISP_GetRdmaFenceID(ISP_HAL_HANDLE hnd, IspDmaId_e id);
int ISP_SetDebugFenceID(ISP_HAL_HANDLE hnd, u16 id, u16 nFenceID);
u16 ISP_GetDebugFenceID(ISP_HAL_HANDLE hnd, u16 id);
inline int ISP_WaitIspInputLineCount(ISP_HAL_HANDLE hnd, u16 nTargetX64);
int HalIsp_IsHwPost3DNR(void);
int HalIsp_HwStatisticsMemSize(void);
void HalIsp_HwStatisticsBuffAddrAssign(ISP_HAL_HANDLE hnd, void *pVirtAddr, u32 u32PhysAddr);
unsigned int HalIsp_HwStatisticsGetSizeAE(void);
unsigned int HalIsp_HwStatisticsGetSizeAWB(void);
inline unsigned int HalIsp_HwStatisticsGetSizeHisto(void);
unsigned int HalIsp_HwStatisticsGetSizeAF(void);
unsigned int HalIsp_HwStatisticsGetSizeRGBIR(void);
unsigned int HalIsp_HwStatisticsGetSizeNE(void);
u32 HalIsp_HwStatisticsGetBuffInfoAE(ISP_HAL_HANDLE hnd, unsigned int nAeIndex);
u32 HalIsp_HwStatisticsGetBuffInfoAWB(ISP_HAL_HANDLE hnd, unsigned int nAwbIndex);
u32 HalIsp_HwStatisticsGetBuffInfoHisto(ISP_HAL_HANDLE hnd, unsigned int nHistoIndex);
u32 HalIsp_HwStatisticsGetBuffInfoAF(ISP_HAL_HANDLE hnd, unsigned int nAfIndex);
u32 HalIsp_HwStatisticsGetBuffInfoRGBIR(ISP_HAL_HANDLE hnd, unsigned int nRgbirIndex);
u32 HalIsp_HwStatisticsGetBuffInfoNE(ISP_HAL_HANDLE hnd, unsigned int nNeIndex);
unsigned int HalIsp_HwStatisticsGetOffsetAE(unsigned int nAeIndex);
unsigned int HalIsp_HwStatisticsGetOffsetAWB(unsigned int nAwbIndex);
unsigned int HalIsp_HwStatisticsGetOffsetHisto(unsigned int nHistoIndex);
unsigned int HalIsp_HwStatisticsGetOffsetAF(unsigned int nAfIndex);
unsigned int HalIsp_HwStatisticsGetOffsetRGBIR(unsigned int nRgbirIndex);
unsigned int HalIsp_HwStatisticsGetOffsetNE(unsigned int nNeIndex);
int HalIsp_AWB_StatisticSrcConfig(ISP_HAL_HANDLE hnd, IspInOutAttr_t *ptIspInOutAttr, ISP_AWB_SOURCE_SELECT eAwbSrcSel, RECT_t *ptAwbCrop);
int ISP_HISTO_GetStatsEnable(ISP_HAL_HANDLE hnd, MS_BOOL *penable, int idx);
int ISP_HISTO_GetSourceSelect(ISP_HAL_HANDLE hnd, ISP_HISTO_SOURCE_SELECT *peSource, int idx);
int HalIsp_Histo_StatisticSrcConfig(ISP_HAL_HANDLE hnd, IspInOutAttr_t *ptIspInOutAttr, ISP_HISTO_SOURCE_SELECT eHistoSrcSel, ISP_HISTO_WIN *ptHistoWin, int idx);
void HalIsp_3A_StatisticConfig(ISP_HAL_HANDLE hnd, IspInOutAttr_t *ptIspInOutAttr, RECT_t *ptAeCrop, RECT_t *ptAwbCrop, u32 *pu32HistoInWidth, u32 *pu32HistoInHeight, u32 *pu32AfInWidth, u32 *pu32AfInHeight);
int HalIsp_AF_FilterAttrConfig(ISP_HAL_HANDLE hnd, IspInOutAttr_t *ptIspInOutAttr);
int HalIsp_AF_FilterSqConfig(ISP_HAL_HANDLE hnd, IspInOutAttr_t *ptIspInOutAttr);
int HalIsp_AF_YParamConfig(ISP_HAL_HANDLE hnd, IspInOutAttr_t *ptIspInOutAttr);
int HalIsp_AF_PreFilterConfig(ISP_HAL_HANDLE hnd, IspInOutAttr_t *ptIspInOutAttr);
int HalIsp_AF_YMapConfig(ISP_HAL_HANDLE hnd, IspInOutAttr_t *ptIspInOutAttr);
int HalIsp_AF_LdgConfig(ISP_HAL_HANDLE hnd, IspInOutAttr_t *ptIspInOutAttr);
u8 HalIsp_ReadDramId(void);
u16 HalIsp_ReadResolutionId(void);
MS_BOOL HalIsp_CheckChipCapability(u32 u32Width, u32 u32Height);
MS_BOOL HalIsp_CheckHdrCapability(void);
MS_BOOL HalIsp_CheckRotationCapability(IspRotationType_e eRotDirection);
MS_BOOL HalIsp_CheckLineBufferCapability(u32 InWidth, u32 *nLimitWidth);
u16 HalIsp_GetVpeCmdqFenceId(void);
u8 HalIsp_ROT_GetMiuReqNum(void);
void HalIsp_RDMA_GetMiuReqParam(u32 nWidth, u32 nHeight, u8 *pMiuReqThrd, u8 *pMiuReqMax);
void HalIsp_WDMA_GetMiuReqParam(u16 nNode, u16 nIsRingMode, u16 nIsAutoMode, u8 *pMiuReqThrd, u8 *pMiuReqMax);
u8 ISP_MotionRdmaGetMiuReqNum(void);
int HalIsp_Init(ISP_HAL_HANDLE *p_handle);
int HalIsp_Deinit(ISP_HAL_HANDLE hnd);
int HalIsp_ShowInfo(ISP_HAL_HANDLE hnd, char *sBuf, unsigned int nStrLen);
void ISP_HAL_Dump_Reg(u16 BankNo);

#define ISP_HND(hnd) ((isp_handle_t *)(hnd))
#define ISP_REG_WM(base, reg, val) ISP_RegWM((void *)(base), reg##_OFFSET, (val), reg##_MASK)
#define ISP_WDMA_PITCH_CLAMP(v) (((u32)(v) > 0xFFF) ? 0xFFF : (v))
#define ISP_HAL_LINE_ERR(line)                                                \
    do                                                                        \
    {                                                                         \
        if (IspLogGetEn() & 0x2)                                              \
            CamOsPrintf("[%s] line:0x%d error.\n", __FUNCTION__, line);       \
    } while (0)
#define AF1_REG_AF_ERODED_MASK                   0x000F
#define AF1_REG_AF_ERODED_OFFSET                 0x0A
#define AF1_REG_AF_FH_GAIN_EN_MASK               0x0100
#define AF1_REG_AF_FH_GAIN_EN_OFFSET             0x08
#define AF1_REG_AF_FLDG_MODE_MASK                0x0010
#define AF1_REG_AF_FLDG_MODE_OFFSET              0x0A
#define AF1_REG_AF_FLDG_SLOPE0_MASK              0x1FFF
#define AF1_REG_AF_FLDG_SLOPE0_OFFSET            0xB2
#define AF1_REG_AF_FLDG_SLOPE1_MASK              0x1FFF
#define AF1_REG_AF_FLDG_SLOPE1_OFFSET            0xB4
#define AF1_REG_AF_FLDG_SLOPE2_MASK              0x1FFF
#define AF1_REG_AF_FLDG_SLOPE2_OFFSET            0xB6
#define AF1_REG_AF_FLDG_SLOPE3_MASK              0x1FFF
#define AF1_REG_AF_FLDG_SLOPE3_OFFSET            0xB8
#define AF1_REG_AF_FLDG_SLOPE4_MASK              0x1FFF
#define AF1_REG_AF_FLDG_SLOPE4_OFFSET            0xBA
#define AF1_REG_AF_FLDG_X0_MASK                  0x03FF
#define AF1_REG_AF_FLDG_X0_OFFSET                0xA0
#define AF1_REG_AF_FLDG_X1_MASK                  0x03FF
#define AF1_REG_AF_FLDG_X1_OFFSET                0xA2
#define AF1_REG_AF_FLDG_X2_MASK                  0x03FF
#define AF1_REG_AF_FLDG_X2_OFFSET                0xA4
#define AF1_REG_AF_FLDG_X3_MASK                  0x03FF
#define AF1_REG_AF_FLDG_X3_OFFSET                0xA6
#define AF1_REG_AF_FLDG_X4_MASK                  0x03FF
#define AF1_REG_AF_FLDG_X4_OFFSET                0xA8
#define AF1_REG_AF_FLDG_X5_MASK                  0x03FF
#define AF1_REG_AF_FLDG_X5_OFFSET                0xAA
#define AF1_REG_AF_FLDG_Y0_MASK                  0x00FF
#define AF1_REG_AF_FLDG_Y0_OFFSET                0xAC
#define AF1_REG_AF_FLDG_Y1_MASK                  0xFF00
#define AF1_REG_AF_FLDG_Y1_OFFSET                0xAC
#define AF1_REG_AF_FLDG_Y2_MASK                  0x00FF
#define AF1_REG_AF_FLDG_Y2_OFFSET                0xAE
#define AF1_REG_AF_FLDG_Y3_MASK                  0xFF00
#define AF1_REG_AF_FLDG_Y3_OFFSET                0xAE
#define AF1_REG_AF_FLDG_Y4_MASK                  0x00FF
#define AF1_REG_AF_FLDG_Y4_OFFSET                0xB0
#define AF1_REG_AF_FLDG_Y5_MASK                  0xFF00
#define AF1_REG_AF_FLDG_Y5_OFFSET                0xB0
#define AF1_REG_AF_FL_GAIN_EN_MASK               0x1000
#define AF1_REG_AF_FL_GAIN_EN_OFFSET             0x08
#define AF1_REG_AF_IH_GAIN_EN_MASK               0x0001
#define AF1_REG_AF_IH_GAIN_EN_OFFSET             0x08
#define AF1_REG_AF_IIRE1_A1_MASK                 0x00FF
#define AF1_REG_AF_IIRE1_A1_OFFSET               0x16
#define AF1_REG_AF_IIRE1_A2_MASK                 0x00FF
#define AF1_REG_AF_IIRE1_A2_OFFSET               0x18
#define AF1_REG_AF_IIRE1_B0_MASK                 0x03FF
#define AF1_REG_AF_IIRE1_B0_OFFSET               0x10
#define AF1_REG_AF_IIRE1_B1_MASK                 0x07FF
#define AF1_REG_AF_IIRE1_B1_OFFSET               0x12
#define AF1_REG_AF_IIRE1_B2_MASK                 0x03FF
#define AF1_REG_AF_IIRE1_B2_OFFSET               0x14
#define AF1_REG_AF_IIRE1_EN_MASK                 0x0001
#define AF1_REG_AF_IIRE1_EN_OFFSET               0x06
#define AF1_REG_AF_IIRE2_A1_MASK                 0x00FF
#define AF1_REG_AF_IIRE2_A1_OFFSET               0x20
#define AF1_REG_AF_IIRE2_A2_MASK                 0x00FF
#define AF1_REG_AF_IIRE2_A2_OFFSET               0x22
#define AF1_REG_AF_IIRE2_B0_MASK                 0x03FF
#define AF1_REG_AF_IIRE2_B0_OFFSET               0x1A
#define AF1_REG_AF_IIRE2_B1_MASK                 0x07FF
#define AF1_REG_AF_IIRE2_B1_OFFSET               0x1C
#define AF1_REG_AF_IIRE2_B2_MASK                 0x03FF
#define AF1_REG_AF_IIRE2_B2_OFFSET               0x1E
#define AF1_REG_AF_IIRE2_EN_MASK                 0x0010
#define AF1_REG_AF_IIRE2_EN_OFFSET               0x06
#define AF1_REG_AF_IIRE3_A1_MASK                 0x00FF
#define AF1_REG_AF_IIRE3_A1_OFFSET               0x2A
#define AF1_REG_AF_IIRE3_A2_MASK                 0x00FF
#define AF1_REG_AF_IIRE3_A2_OFFSET               0x2C
#define AF1_REG_AF_IIRE3_B0_MASK                 0x03FF
#define AF1_REG_AF_IIRE3_B0_OFFSET               0x24
#define AF1_REG_AF_IIRE3_B1_MASK                 0x07FF
#define AF1_REG_AF_IIRE3_B1_OFFSET               0x26
#define AF1_REG_AF_IIRE3_B2_MASK                 0x03FF
#define AF1_REG_AF_IIRE3_B2_OFFSET               0x28
#define AF1_REG_AF_IIRE3_EN_MASK                 0x0100
#define AF1_REG_AF_IIRE3_EN_OFFSET               0x06
#define AF1_REG_AF_IIRE4_A1_MASK                 0x00FF
#define AF1_REG_AF_IIRE4_A1_OFFSET               0x34
#define AF1_REG_AF_IIRE4_A2_MASK                 0x00FF
#define AF1_REG_AF_IIRE4_A2_OFFSET               0x36
#define AF1_REG_AF_IIRE4_B0_MASK                 0x03FF
#define AF1_REG_AF_IIRE4_B0_OFFSET               0x2E
#define AF1_REG_AF_IIRE4_B1_MASK                 0x07FF
#define AF1_REG_AF_IIRE4_B1_OFFSET               0x30
#define AF1_REG_AF_IIRE4_B2_MASK                 0x03FF
#define AF1_REG_AF_IIRE4_B2_OFFSET               0x32
#define AF1_REG_AF_IIRE4_EN_MASK                 0x1000
#define AF1_REG_AF_IIRE4_EN_OFFSET               0x06
#define AF1_REG_AF_ILDG_SLOPE0_MASK              0x1FFF
#define AF1_REG_AF_ILDG_SLOPE0_OFFSET            0x92
#define AF1_REG_AF_ILDG_SLOPE1_MASK              0x1FFF
#define AF1_REG_AF_ILDG_SLOPE1_OFFSET            0x94
#define AF1_REG_AF_ILDG_SLOPE2_MASK              0x1FFF
#define AF1_REG_AF_ILDG_SLOPE2_OFFSET            0x96
#define AF1_REG_AF_ILDG_SLOPE3_MASK              0x1FFF
#define AF1_REG_AF_ILDG_SLOPE3_OFFSET            0x98
#define AF1_REG_AF_ILDG_SLOPE4_MASK              0x1FFF
#define AF1_REG_AF_ILDG_SLOPE4_OFFSET            0x9A
#define AF1_REG_AF_ILDG_X0_MASK                  0x03FF
#define AF1_REG_AF_ILDG_X0_OFFSET                0x80
#define AF1_REG_AF_ILDG_X1_MASK                  0x03FF
#define AF1_REG_AF_ILDG_X1_OFFSET                0x82
#define AF1_REG_AF_ILDG_X2_MASK                  0x03FF
#define AF1_REG_AF_ILDG_X2_OFFSET                0x84
#define AF1_REG_AF_ILDG_X3_MASK                  0x03FF
#define AF1_REG_AF_ILDG_X3_OFFSET                0x86
#define AF1_REG_AF_ILDG_X4_MASK                  0x03FF
#define AF1_REG_AF_ILDG_X4_OFFSET                0x88
#define AF1_REG_AF_ILDG_X5_MASK                  0x03FF
#define AF1_REG_AF_ILDG_X5_OFFSET                0x8A
#define AF1_REG_AF_ILDG_Y0_MASK                  0x00FF
#define AF1_REG_AF_ILDG_Y0_OFFSET                0x8C
#define AF1_REG_AF_ILDG_Y1_MASK                  0xFF00
#define AF1_REG_AF_ILDG_Y1_OFFSET                0x8C
#define AF1_REG_AF_ILDG_Y2_MASK                  0x00FF
#define AF1_REG_AF_ILDG_Y2_OFFSET                0x8E
#define AF1_REG_AF_ILDG_Y3_MASK                  0xFF00
#define AF1_REG_AF_ILDG_Y3_OFFSET                0x8E
#define AF1_REG_AF_ILDG_Y4_MASK                  0x00FF
#define AF1_REG_AF_ILDG_Y4_OFFSET                0x90
#define AF1_REG_AF_ILDG_Y5_MASK                  0xFF00
#define AF1_REG_AF_ILDG_Y5_OFFSET                0x90
#define AF1_REG_AF_IL_GAIN_EN_MASK               0x0010
#define AF1_REG_AF_IL_GAIN_EN_OFFSET             0x08
#define AF1_REG_AF_LDDL_SLOPE0_MASK              0x1FFF
#define AF1_REG_AF_LDDL_SLOPE0_OFFSET            0x70
#define AF1_REG_AF_LDDL_SLOPE1_MASK              0x1FFF
#define AF1_REG_AF_LDDL_SLOPE1_OFFSET            0x72
#define AF1_REG_AF_LDDL_SLOPE2_MASK              0x1FFF
#define AF1_REG_AF_LDDL_SLOPE2_OFFSET            0x74
#define AF1_REG_AF_LDDL_SLOPE3_MASK              0x1FFF
#define AF1_REG_AF_LDDL_SLOPE3_OFFSET            0x76
#define AF1_REG_AF_LDDL_X0_MASK                  0x03FF
#define AF1_REG_AF_LDDL_X0_OFFSET                0x60
#define AF1_REG_AF_LDDL_X1_MASK                  0x03FF
#define AF1_REG_AF_LDDL_X1_OFFSET                0x62
#define AF1_REG_AF_LDDL_X2_MASK                  0x03FF
#define AF1_REG_AF_LDDL_X2_OFFSET                0x64
#define AF1_REG_AF_LDDL_X3_MASK                  0x03FF
#define AF1_REG_AF_LDDL_X3_OFFSET                0x66
#define AF1_REG_AF_LDDL_X4_MASK                  0x03FF
#define AF1_REG_AF_LDDL_X4_OFFSET                0x68
#define AF1_REG_AF_LDDL_Y0_MASK                  0x00FF
#define AF1_REG_AF_LDDL_Y0_OFFSET                0x6A
#define AF1_REG_AF_LDDL_Y1_MASK                  0xFF00
#define AF1_REG_AF_LDDL_Y1_OFFSET                0x6A
#define AF1_REG_AF_LDDL_Y2_MASK                  0x00FF
#define AF1_REG_AF_LDDL_Y2_OFFSET                0x6C
#define AF1_REG_AF_LDDL_Y3_MASK                  0xFF00
#define AF1_REG_AF_LDDL_Y3_OFFSET                0x6C
#define AF1_REG_AF_LDDL_Y4_MASK                  0x00FF
#define AF1_REG_AF_LDDL_Y4_OFFSET                0x6E
#define AF1_REG_AF_PFH_CENT_MASK                 0x3000
#define AF1_REG_AF_PFH_CENT_OFFSET               0x58
#define AF1_REG_AF_PFH_COR_MASK                  0x0003
#define AF1_REG_AF_PFH_COR_OFFSET                0x58
#define AF1_REG_AF_PFH_EN_MASK                   0x0001
#define AF1_REG_AF_PFH_EN_OFFSET                 0x02
#define AF1_REG_AF_PFH_HOR_MASK                  0x0030
#define AF1_REG_AF_PFH_HOR_OFFSET                0x58
#define AF1_REG_AF_PFH_S_MASK                    0x0003
#define AF1_REG_AF_PFH_S_OFFSET                  0x5A
#define AF1_REG_AF_PFH_VERT_MASK                 0x0300
#define AF1_REG_AF_PFH_VERT_OFFSET               0x58
#define AF1_REG_AF_PFL_CENT_MASK                 0x3000
#define AF1_REG_AF_PFL_CENT_OFFSET               0x5C
#define AF1_REG_AF_PFL_COR_MASK                  0x0003
#define AF1_REG_AF_PFL_COR_OFFSET                0x5C
#define AF1_REG_AF_PFL_EN_MASK                   0x0010
#define AF1_REG_AF_PFL_EN_OFFSET                 0x02
#define AF1_REG_AF_PFL_HOR_MASK                  0x0030
#define AF1_REG_AF_PFL_HOR_OFFSET                0x5C
#define AF1_REG_AF_PFL_S_MASK                    0x0003
#define AF1_REG_AF_PFL_S_OFFSET                  0x5E
#define AF1_REG_AF_PFL_VERT_MASK                 0x0300
#define AF1_REG_AF_PFL_VERT_OFFSET               0x5C
#define AF1_REG_AF_YDECAY_S0_MASK                0x000F
#define AF1_REG_AF_YDECAY_S0_OFFSET              0xC2
#define AF1_REG_AF_YDECAY_S1_MASK                0x00F0
#define AF1_REG_AF_YDECAY_S1_OFFSET              0xC2
#define AF1_REG_AF_YDECAY_S2_MASK                0x0F00
#define AF1_REG_AF_YDECAY_S2_OFFSET              0xC2
#define AF1_REG_AF_YDECAY_S3_MASK                0xF000
#define AF1_REG_AF_YDECAY_S3_OFFSET              0xC2
#define AF1_REG_AF_YDECAY_S4_MASK                0x000F
#define AF1_REG_AF_YDECAY_S4_OFFSET              0xC4
#define AF1_REG_AF_YDECAY_S5_MASK                0x00F0
#define AF1_REG_AF_YDECAY_S5_OFFSET              0xC4
#define AF1_REG_AF_YDECAY_S6_MASK                0x0F00
#define AF1_REG_AF_YDECAY_S6_OFFSET              0xC4
#define AF1_REG_AF_YDECAY_S7_MASK                0xF000
#define AF1_REG_AF_YDECAY_S7_OFFSET              0xC4
#define AF1_REG_AF_YDECAY_V0_MASK                0x00FF
#define AF1_REG_AF_YDECAY_V0_OFFSET              0xC6
#define AF1_REG_AF_YDECAY_V1_MASK                0x00FF
#define AF1_REG_AF_YDECAY_V1_OFFSET              0xC8
#define AF1_REG_AF_YDECAY_V2_MASK                0x00FF
#define AF1_REG_AF_YDECAY_V2_OFFSET              0xCA
#define AF1_REG_AF_YDECAY_V3_MASK                0x00FF
#define AF1_REG_AF_YDECAY_V3_OFFSET              0xCC
#define AF1_REG_AF_YDECAY_V4_MASK                0x00FF
#define AF1_REG_AF_YDECAY_V4_OFFSET              0xCE
#define AF1_REG_AF_YDECAY_V5_MASK                0x00FF
#define AF1_REG_AF_YDECAY_V5_OFFSET              0xD0
#define AF1_REG_AF_YDECAY_V6_MASK                0x00FF
#define AF1_REG_AF_YDECAY_V6_OFFSET              0xD2
#define AF1_REG_AF_YDECAY_V7_MASK                0x00FF
#define AF1_REG_AF_YDECAY_V7_OFFSET              0xD4
#define AF1_REG_AF_YDECAY_V8_MASK                0x00FF
#define AF1_REG_AF_YDECAY_V8_OFFSET              0xD6
#define AF1_REG_AF_YMAP_EN_MASK                  0x0001
#define AF1_REG_AF_YMAP_EN_OFFSET                0x00
#define AF1_REG_AF_YMAP_FILTER_MASK              0x0010
#define AF1_REG_AF_YMAP_FILTER_OFFSET            0x00
#define AF1_REG_AF_YMAP_LUM_MASK                 0x0100
#define AF1_REG_AF_YMAP_LUM_OFFSET               0x00
#define AF1_REG_AF_YMAP_S0_MASK                  0x000F
#define AF1_REG_AF_YMAP_S0_OFFSET                0x42
#define AF1_REG_AF_YMAP_S1_MASK                  0x00F0
#define AF1_REG_AF_YMAP_S1_OFFSET                0x42
#define AF1_REG_AF_YMAP_S2_MASK                  0x0F00
#define AF1_REG_AF_YMAP_S2_OFFSET                0x42
#define AF1_REG_AF_YMAP_S3_MASK                  0xF000
#define AF1_REG_AF_YMAP_S3_OFFSET                0x42
#define AF1_REG_AF_YMAP_S4_MASK                  0x000F
#define AF1_REG_AF_YMAP_S4_OFFSET                0x44
#define AF1_REG_AF_YMAP_S5_MASK                  0x00F0
#define AF1_REG_AF_YMAP_S5_OFFSET                0x44
#define AF1_REG_AF_YMAP_S6_MASK                  0x0F00
#define AF1_REG_AF_YMAP_S6_OFFSET                0x44
#define AF1_REG_AF_YMAP_S7_MASK                  0xF000
#define AF1_REG_AF_YMAP_S7_OFFSET                0x44
#define AF1_REG_AF_YMAP_V0_MASK                  0x03FF
#define AF1_REG_AF_YMAP_V0_OFFSET                0x46
#define AF1_REG_AF_YMAP_V1_MASK                  0x03FF
#define AF1_REG_AF_YMAP_V1_OFFSET                0x48
#define AF1_REG_AF_YMAP_V2_MASK                  0x03FF
#define AF1_REG_AF_YMAP_V2_OFFSET                0x4A
#define AF1_REG_AF_YMAP_V3_MASK                  0x03FF
#define AF1_REG_AF_YMAP_V3_OFFSET                0x4C
#define AF1_REG_AF_YMAP_V4_MASK                  0x03FF
#define AF1_REG_AF_YMAP_V4_OFFSET                0x4E
#define AF1_REG_AF_YMAP_V5_MASK                  0x03FF
#define AF1_REG_AF_YMAP_V5_OFFSET                0x50
#define AF1_REG_AF_YMAP_V6_MASK                  0x03FF
#define AF1_REG_AF_YMAP_V6_OFFSET                0x52
#define AF1_REG_AF_YMAP_V7_MASK                  0x03FF
#define AF1_REG_AF_YMAP_V7_OFFSET                0x54
#define AF1_REG_AF_YMAP_V8_MASK                  0x03FF
#define AF1_REG_AF_YMAP_V8_OFFSET                0x56
#define AF_REG_AF_BLK_NUM_V_M1_MASK              0x00F0
#define AF_REG_AF_BLK_NUM_V_M1_OFFSET            0xCE
#define AF_REG_AF_DMA_ADDR_1_MASK                0x0FFF
#define AF_REG_AF_DMA_ADDR_1_OFFSET              0xC4
#define AF_REG_AF_DMA_ADDR_MASK                  0xFFFF
#define AF_REG_AF_DMA_ADDR_OFFSET                0xC2
#define AF_REG_AF_KB_VALUE_MASK                  0xFF00
#define AF_REG_AF_KB_VALUE_OFFSET                0x06
#define AF_REG_AF_KGB_VALUE_MASK                 0x00FF
#define AF_REG_AF_KGB_VALUE_OFFSET               0x06
#define AF_REG_AF_KGR_VALUE_MASK                 0xFF00
#define AF_REG_AF_KGR_VALUE_OFFSET               0x04
#define AF_REG_AF_KR_VALUE_MASK                  0x00FF
#define AF_REG_AF_KR_VALUE_OFFSET                0x04
#define AF_REG_AF_ROI_MODE_MASK                  0x0400
#define AF_REG_AF_ROI_MODE_OFFSET                0x08
#define AF_REG_AF_TBL_FILTER0_MASK               0x1FFF
#define AF_REG_AF_TBL_FILTER0_OFFSET             0xDE
#define AF_REG_AF_TBL_FILTER10_MASK              0x1FFF
#define AF_REG_AF_TBL_FILTER10_OFFSET            0xF2
#define AF_REG_AF_TBL_FILTER11_MASK              0x1FFF
#define AF_REG_AF_TBL_FILTER11_OFFSET            0xF4
#define AF_REG_AF_TBL_FILTER12_MASK              0x1FFF
#define AF_REG_AF_TBL_FILTER12_OFFSET            0xF6
#define AF_REG_AF_TBL_FILTER1_MASK               0x1FFF
#define AF_REG_AF_TBL_FILTER1_OFFSET             0xE0
#define AF_REG_AF_TBL_FILTER2_MASK               0x1FFF
#define AF_REG_AF_TBL_FILTER2_OFFSET             0xE2
#define AF_REG_AF_TBL_FILTER3_MASK               0x1FFF
#define AF_REG_AF_TBL_FILTER3_OFFSET             0xE4
#define AF_REG_AF_TBL_FILTER4_MASK               0x1FFF
#define AF_REG_AF_TBL_FILTER4_OFFSET             0xE6
#define AF_REG_AF_TBL_FILTER5_MASK               0x1FFF
#define AF_REG_AF_TBL_FILTER5_OFFSET             0xE8
#define AF_REG_AF_TBL_FILTER6_MASK               0x1FFF
#define AF_REG_AF_TBL_FILTER6_OFFSET             0xEA
#define AF_REG_AF_TBL_FILTER7_MASK               0x1FFF
#define AF_REG_AF_TBL_FILTER7_OFFSET             0xEC
#define AF_REG_AF_TBL_FILTER8_MASK               0x1FFF
#define AF_REG_AF_TBL_FILTER8_OFFSET             0xEE
#define AF_REG_AF_TBL_FILTER9_MASK               0x1FFF
#define AF_REG_AF_TBL_FILTER9_OFFSET             0xF0
#define AF_REG_AF_TBL_SFT0_MASK                  0x000F
#define AF_REG_AF_TBL_SFT0_OFFSET                0xD8
#define AF_REG_AF_TBL_SFT10_MASK                 0x0F00
#define AF_REG_AF_TBL_SFT10_OFFSET               0xDC
#define AF_REG_AF_TBL_SFT11_MASK                 0xF000
#define AF_REG_AF_TBL_SFT11_OFFSET               0xDC
#define AF_REG_AF_TBL_SFT1_MASK                  0x00F0
#define AF_REG_AF_TBL_SFT1_OFFSET                0xD8
#define AF_REG_AF_TBL_SFT2_MASK                  0x0F00
#define AF_REG_AF_TBL_SFT2_OFFSET                0xD8
#define AF_REG_AF_TBL_SFT3_MASK                  0xF000
#define AF_REG_AF_TBL_SFT3_OFFSET                0xD8
#define AF_REG_AF_TBL_SFT4_MASK                  0x000F
#define AF_REG_AF_TBL_SFT4_OFFSET                0xDA
#define AF_REG_AF_TBL_SFT5_MASK                  0x00F0
#define AF_REG_AF_TBL_SFT5_OFFSET                0xDA
#define AF_REG_AF_TBL_SFT6_MASK                  0x0F00
#define AF_REG_AF_TBL_SFT6_OFFSET                0xDA
#define AF_REG_AF_TBL_SFT7_MASK                  0xF000
#define AF_REG_AF_TBL_SFT7_OFFSET                0xDA
#define AF_REG_AF_TBL_SFT8_MASK                  0x000F
#define AF_REG_AF_TBL_SFT8_OFFSET                0xDC
#define AF_REG_AF_TBL_SFT9_MASK                  0x00F0
#define AF_REG_AF_TBL_SFT9_OFFSET                0xDC
#define AF_REG_HIGH_1ST_HIGH_CLIP_MASK           0x03FF
#define AF_REG_HIGH_1ST_HIGH_CLIP_OFFSET         0x0C
#define AF_REG_HIGH_1ST_LOW_CLIP_MASK            0x03FF
#define AF_REG_HIGH_1ST_LOW_CLIP_OFFSET          0x0A
#define AF_REG_HIGH_2ND_HIGH_CLIP_MASK           0x03FF
#define AF_REG_HIGH_2ND_HIGH_CLIP_OFFSET         0x1A
#define AF_REG_HIGH_2ND_LOW_CLIP_MASK            0x03FF
#define AF_REG_HIGH_2ND_LOW_CLIP_OFFSET          0x18
#define AF_REG_HIGH_IIR_A1_MASK                  0x00FF
#define AF_REG_HIGH_IIR_A1_OFFSET                0x14
#define AF_REG_HIGH_IIR_A2_MASK                  0x00FF
#define AF_REG_HIGH_IIR_A2_OFFSET                0x16
#define AF_REG_HIGH_IIR_B0_MASK                  0x03FF
#define AF_REG_HIGH_IIR_B0_OFFSET                0x0E
#define AF_REG_HIGH_IIR_B1_MASK                  0x07FF
#define AF_REG_HIGH_IIR_B1_OFFSET                0x10
#define AF_REG_HIGH_IIR_B2_MASK                  0x03FF
#define AF_REG_HIGH_IIR_B2_OFFSET                0x12
#define AF_REG_HIGH_IIR_MEM_FRAME_CLR_MASK       0x0001
#define AF_REG_HIGH_IIR_MEM_FRAME_CLR_OFFSET     0x00
#define AF_REG_HIGH_IIR_THRESHOLD_MASK           0x03FF
#define AF_REG_HIGH_IIR_THRESHOLD_OFFSET         0xD0
#define AF_REG_HIGH_IMAGE_PIPE_EN_MASK           0x0001
#define AF_REG_HIGH_IMAGE_PIPE_EN_OFFSET         0x08
#define AF_REG_IIRH_SQUARE_ACC_EN_MASK           0x0100
#define AF_REG_IIRH_SQUARE_ACC_EN_OFFSET         0x08
#define AF_REG_IIRL_SQUARE_ACC_EN_MASK           0x0200
#define AF_REG_IIRL_SQUARE_ACC_EN_OFFSET         0x08
#define AF_REG_ISP_AF_IN_MODE_MASK               0x000F
#define AF_REG_ISP_AF_IN_MODE_OFFSET             0xCE
#define AF_REG_LOW_1ST_HIGH_CLIP_MASK            0x03FF
#define AF_REG_LOW_1ST_HIGH_CLIP_OFFSET          0x9E
#define AF_REG_LOW_1ST_LOW_CLIP_MASK             0x03FF
#define AF_REG_LOW_1ST_LOW_CLIP_OFFSET           0x9C
#define AF_REG_LOW_2ND_HIGH_CLIP_MASK            0x03FF
#define AF_REG_LOW_2ND_HIGH_CLIP_OFFSET          0xAC
#define AF_REG_LOW_2ND_LOW_CLIP_MASK             0x03FF
#define AF_REG_LOW_2ND_LOW_CLIP_OFFSET           0xAA
#define AF_REG_LOW_IIR_A1_MASK                   0x00FF
#define AF_REG_LOW_IIR_A1_OFFSET                 0xA6
#define AF_REG_LOW_IIR_A2_MASK                   0x00FF
#define AF_REG_LOW_IIR_A2_OFFSET                 0xA8
#define AF_REG_LOW_IIR_B0_MASK                   0x03FF
#define AF_REG_LOW_IIR_B0_OFFSET                 0xA0
#define AF_REG_LOW_IIR_B1_MASK                   0x07FF
#define AF_REG_LOW_IIR_B1_OFFSET                 0xA2
#define AF_REG_LOW_IIR_B2_MASK                   0x03FF
#define AF_REG_LOW_IIR_B2_OFFSET                 0xA4
#define AF_REG_LOW_IIR_MEM_FRAME_CLR_MASK        0x0010
#define AF_REG_LOW_IIR_MEM_FRAME_CLR_OFFSET      0x00
#define AF_REG_LOW_IIR_THRESHOLD_MASK            0x03FF
#define AF_REG_LOW_IIR_THRESHOLD_OFFSET          0xD2
#define AF_REG_LOW_IMAGE_PIPE_EN_MASK            0x0002
#define AF_REG_LOW_IMAGE_PIPE_EN_OFFSET          0x08
#define AF_REG_LUMA_HIGH_CLIP_MASK               0x03FF
#define AF_REG_LUMA_HIGH_CLIP_OFFSET             0xB0
#define AF_REG_LUMA_IMAGE_PIPE_EN_MASK           0x0004
#define AF_REG_LUMA_IMAGE_PIPE_EN_OFFSET         0x08
#define AF_REG_LUMA_LOW_CLIP_MASK                0x03FF
#define AF_REG_LUMA_LOW_CLIP_OFFSET              0xAE
#define AF_REG_SOBELH_1ST_HIGH_CLIP_MASK         0x03FF
#define AF_REG_SOBELH_1ST_HIGH_CLIP_OFFSET       0xBC
#define AF_REG_SOBELH_1ST_LOW_CLIP_MASK          0x03FF
#define AF_REG_SOBELH_1ST_LOW_CLIP_OFFSET        0xBA
#define AF_REG_SOBELH_2ND_HIGH_CLIP_MASK         0x03FF
#define AF_REG_SOBELH_2ND_HIGH_CLIP_OFFSET       0xC0
#define AF_REG_SOBELH_2ND_LOW_CLIP_MASK          0x03FF
#define AF_REG_SOBELH_2ND_LOW_CLIP_OFFSET        0xBE
#define AF_REG_SOBELH_EN_MASK                    0x0010
#define AF_REG_SOBELH_EN_OFFSET                  0x08
#define AF_REG_SOBELH_SQUARE_ACC_EN_MASK         0x0800
#define AF_REG_SOBELH_SQUARE_ACC_EN_OFFSET       0x08
#define AF_REG_SOBELH_THRESHOLD_MASK             0x03FF
#define AF_REG_SOBELH_THRESHOLD_OFFSET           0xD4
#define AF_REG_SOBELV_1ST_HIGH_CLIP_MASK         0x03FF
#define AF_REG_SOBELV_1ST_HIGH_CLIP_OFFSET       0xB4
#define AF_REG_SOBELV_1ST_LOW_CLIP_MASK          0x03FF
#define AF_REG_SOBELV_1ST_LOW_CLIP_OFFSET        0xB2
#define AF_REG_SOBELV_2ND_HIGH_CLIP_MASK         0x03FF
#define AF_REG_SOBELV_2ND_HIGH_CLIP_OFFSET       0xB8
#define AF_REG_SOBELV_2ND_LOW_CLIP_MASK          0x03FF
#define AF_REG_SOBELV_2ND_LOW_CLIP_OFFSET        0xB6
#define AF_REG_SOBELV_EN_MASK                    0x0008
#define AF_REG_SOBELV_EN_OFFSET                  0x08
#define AF_REG_SOBELV_SQUARE_ACC_EN_MASK         0x1000
#define AF_REG_SOBELV_SQUARE_ACC_EN_OFFSET       0x08
#define AF_REG_SOBELV_THRESHOLD_MASK             0x03FF
#define AF_REG_SOBELV_THRESHOLD_OFFSET           0xD6
#define AF_REG_SOBEL_YSAT_EN_MASK                0x0080
#define AF_REG_SOBEL_YSAT_EN_OFFSET              0x08
#define AF_REG_SOBEL_YTHRESHOLD_MASK             0x03FF
#define AF_REG_SOBEL_YTHRESHOLD_OFFSET           0xCC
#define ALSC_REG_EN_ALSC_MASK                    0x0001
#define ALSC_REG_EN_ALSC_OFFSET                  0x80
#define BNR_REG_BNR_EN_MASK                      0x0001
#define BNR_REG_BNR_EN_OFFSET                    0x00
#define BNR_REG_BNR_FILTER_STR_MASK              0x003F
#define BNR_REG_BNR_FILTER_STR_OFFSET            0x22
#define CT_SPK_REG_SPIKE_NR_EN_MASK              0x0001
#define CT_SPK_REG_SPIKE_NR_EN_OFFSET            0x40
#define DMA0_REG_ISP_SW_R_FENCE0_MASK            0xFFFF
#define DMA0_REG_ISP_SW_R_FENCE0_OFFSET          0x32
#define DMA0_REG_ISP_SW_R_FENCE1_MASK            0xFFFF
#define DMA0_REG_ISP_SW_R_FENCE1_OFFSET          0x36
#define DMA0_REG_ISP_SW_W_FENCE0_MASK            0xFFFF
#define DMA0_REG_ISP_SW_W_FENCE0_OFFSET          0x30
#define DMA0_REG_ISP_SW_W_FENCE1_MASK            0xFFFF
#define DMA0_REG_ISP_SW_W_FENCE1_OFFSET          0x34
#define DMA0_REG_ISP_WDMA_ALIGN_EN_MASK          0x0100
#define DMA0_REG_ISP_WDMA_ALIGN_EN_OFFSET        0x20
#define DMA0_REG_ISP_WDMA_AUTO_MASK              0x0010
#define DMA0_REG_ISP_WDMA_AUTO_OFFSET            0x00
#define DMA0_REG_ISP_WDMA_BASE0_1_MASK           0x0FFF
#define DMA0_REG_ISP_WDMA_BASE0_1_OFFSET         0x12
#define DMA0_REG_ISP_WDMA_BASE0_MASK             0xFFFF
#define DMA0_REG_ISP_WDMA_BASE0_OFFSET           0x10
#define DMA0_REG_ISP_WDMA_BASE1_1_MASK           0x0FFF
#define DMA0_REG_ISP_WDMA_BASE1_1_OFFSET         0x1E
#define DMA0_REG_ISP_WDMA_BASE1_MASK             0xFFFF
#define DMA0_REG_ISP_WDMA_BASE1_OFFSET           0x1C
#define DMA0_REG_ISP_WDMA_DUMMY_MASK             0xFFFF
#define DMA0_REG_ISP_WDMA_DUMMY_OFFSET           0x24
#define DMA0_REG_ISP_WDMA_EN_MASK                0x0001
#define DMA0_REG_ISP_WDMA_EN_OFFSET              0x00
#define DMA0_REG_ISP_WDMA_FIDX_MASK              0x0001
#define DMA0_REG_ISP_WDMA_FIDX_MD_MASK           0x0030
#define DMA0_REG_ISP_WDMA_FIDX_MD_OFFSET         0x06
#define DMA0_REG_ISP_WDMA_FIDX_OFFSET            0x06
#define DMA0_REG_ISP_WDMA_HEIGHT_EN_MASK         0x8000
#define DMA0_REG_ISP_WDMA_HEIGHT_EN_OFFSET       0x0A
#define DMA0_REG_ISP_WDMA_HEIGHT_M1_MASK         0x1FFF
#define DMA0_REG_ISP_WDMA_HEIGHT_M1_OFFSET       0x0A
#define DMA0_REG_ISP_WDMA_IRQLINEX2_MASK         0x1FFF
#define DMA0_REG_ISP_WDMA_IRQLINEX2_OFFSET       0x16
#define DMA0_REG_ISP_WDMA_IRQLINEX_MASK          0x1FFF
#define DMA0_REG_ISP_WDMA_IRQLINEX_OFFSET        0x04
#define DMA0_REG_ISP_WDMA_MIU_SEL_MASK           0x3000
#define DMA0_REG_ISP_WDMA_MIU_SEL_OFFSET         0x00
#define DMA0_REG_ISP_WDMA_MODE_MASK              0x0F00
#define DMA0_REG_ISP_WDMA_MODE_OFFSET            0x00
#define DMA0_REG_ISP_WDMA_PITCH_MASK             0x1FFF
#define DMA0_REG_ISP_WDMA_PITCH_OFFSET           0x02
#define DMA0_REG_ISP_WDMA_SKIP0_MASK             0x8000
#define DMA0_REG_ISP_WDMA_SKIP0_OFFSET           0x12
#define DMA0_REG_ISP_WDMA_SKIP1_MASK             0x8000
#define DMA0_REG_ISP_WDMA_SKIP1_OFFSET           0x1E
#define DMA0_REG_ISP_WDMA_STATUS_CLR_MASK        0x8000
#define DMA0_REG_ISP_WDMA_STATUS_CLR_OFFSET      0x2C
#define DMA0_REG_ISP_WDMA_TRIGGER_MASK           0x0001
#define DMA0_REG_ISP_WDMA_TRIGGER_MODE_MASK      0x0002
#define DMA0_REG_ISP_WDMA_TRIGGER_MODE_OFFSET    0x20
#define DMA0_REG_ISP_WDMA_TRIGGER_OFFSET         0x20
#define DMA0_REG_ISP_WDMA_VSLINE_MASK            0xFFFF
#define DMA0_REG_ISP_WDMA_VSLINE_OFFSET          0x14
#define DMA0_REG_ISP_WDMA_WIDTH_M1_MASK          0xFFFF
#define DMA0_REG_ISP_WDMA_WIDTH_M1_OFFSET        0x08
#define DMA0_REG_ISP_WDMA_WREQ_HPRI_MASK         0x3F00
#define DMA0_REG_ISP_WDMA_WREQ_HPRI_OFFSET       0x18
#define DMA0_REG_ISP_WDMA_WREQ_HPRI_SET_MASK     0x0080
#define DMA0_REG_ISP_WDMA_WREQ_HPRI_SET_OFFSET   0x00
#define DMA0_REG_ISP_WDMA_WREQ_MAX_MASK          0x00FF
#define DMA0_REG_ISP_WDMA_WREQ_MAX_OFFSET        0x1A
#define DMA0_REG_ISP_WDMA_WREQ_RST_MASK          0x8000
#define DMA0_REG_ISP_WDMA_WREQ_RST_OFFSET        0x00
#define DMA0_REG_ISP_WDMA_WREQ_THRD_MASK         0x00FF
#define DMA0_REG_ISP_WDMA_WREQ_THRD_OFFSET       0x18
#define DMA0_REG_ROLL_WLCNT_TH_MASK              0x0300
#define DMA0_REG_ROLL_WLCNT_TH_OFFSET            0x06
#define DMA1_REG_FBD_IMGW_M1_MASK                0x1FFF
#define DMA1_REG_FBD_IMGW_M1_OFFSET              0x34
#define DMA1_REG_ISP_DMA_RING_BUF_EN_MASK        0x0004
#define DMA1_REG_ISP_DMA_RING_BUF_EN_OFFSET      0x00
#define DMA1_REG_ISP_DMA_RING_BUF_SZ_MASK        0x1FFF
#define DMA1_REG_ISP_DMA_RING_BUF_SZ_OFFSET      0x04
#define DMA1_REG_ISP_RDMA_AUTO_MASK              0x0010
#define DMA1_REG_ISP_RDMA_AUTO_OFFSET            0x00
#define DMA1_REG_ISP_RDMA_BASE0_1_MASK           0x0FFF
#define DMA1_REG_ISP_RDMA_BASE0_1_OFFSET         0x12
#define DMA1_REG_ISP_RDMA_BASE0_MASK             0xFFFF
#define DMA1_REG_ISP_RDMA_BASE0_OFFSET           0x10
#define DMA1_REG_ISP_RDMA_BASE1_1_MASK           0x0FFF
#define DMA1_REG_ISP_RDMA_BASE1_1_OFFSET         0x26
#define DMA1_REG_ISP_RDMA_BASE1_MASK             0xFFFF
#define DMA1_REG_ISP_RDMA_BASE1_OFFSET           0x24
#define DMA1_REG_ISP_RDMA_DUMMY_MASK             0xFFFF
#define DMA1_REG_ISP_RDMA_DUMMY_OFFSET           0x06
#define DMA1_REG_ISP_RDMA_EN_MASK                0x0001
#define DMA1_REG_ISP_RDMA_EN_OFFSET              0x00
#define DMA1_REG_ISP_RDMA_FIDX_MASK              0x0001
#define DMA1_REG_ISP_RDMA_FIDX_MD_MASK           0x0010
#define DMA1_REG_ISP_RDMA_FIDX_MD_OFFSET         0x32
#define DMA1_REG_ISP_RDMA_FIDX_OFFSET            0x32
#define DMA1_REG_ISP_RDMA_HEIGHT_M1_MASK         0x1FFF
#define DMA1_REG_ISP_RDMA_HEIGHT_M1_OFFSET       0x0A
#define DMA1_REG_ISP_RDMA_MIU_SEL_MASK           0x3000
#define DMA1_REG_ISP_RDMA_MIU_SEL_OFFSET         0x00
#define DMA1_REG_ISP_RDMA_MODE_MASK              0x0F00
#define DMA1_REG_ISP_RDMA_MODE_OFFSET            0x00
#define DMA1_REG_ISP_RDMA_PITCH_MASK             0x1FFF
#define DMA1_REG_ISP_RDMA_PITCH_OFFSET           0x02
#define DMA1_REG_ISP_RDMA_RREQ_HPRI_MASK         0x00FF
#define DMA1_REG_ISP_RDMA_RREQ_HPRI_OFFSET       0x1C
#define DMA1_REG_ISP_RDMA_RREQ_HPRI_SET_MASK     0x0080
#define DMA1_REG_ISP_RDMA_RREQ_HPRI_SET_OFFSET   0x00
#define DMA1_REG_ISP_RDMA_RREQ_MAX_MASK          0xFF00
#define DMA1_REG_ISP_RDMA_RREQ_MAX_OFFSET        0x18
#define DMA1_REG_ISP_RDMA_RREQ_RST_MASK          0x8000
#define DMA1_REG_ISP_RDMA_RREQ_RST_OFFSET        0x00
#define DMA1_REG_ISP_RDMA_RREQ_THRD_MASK         0x00FF
#define DMA1_REG_ISP_RDMA_RREQ_THRD_OFFSET       0x18
#define DMA1_REG_ISP_RDMA_STARTX_MASK            0x003F
#define DMA1_REG_ISP_RDMA_STARTX_OFFSET          0x0C
#define DMA1_REG_ISP_RDMA_TG_HBLK_MASK           0x003F
#define DMA1_REG_ISP_RDMA_TG_HBLK_OFFSET         0x1A
#define DMA1_REG_ISP_RDMA_TRIGGER_MASK           0x0001
#define DMA1_REG_ISP_RDMA_TRIGGER_OFFSET         0x20
#define DMA1_REG_ISP_RDMA_WIDTH_M1_MASK          0x1FFF
#define DMA1_REG_ISP_RDMA_WIDTH_M1_OFFSET        0x08
#define DMA1_REG_LOAD_REG_MASK                   0x0040
#define DMA1_REG_LOAD_REG_OFFSET                 0x00
#define DMA1_REG_ROLL_RLCNT_TH_MASK              0x0300
#define DMA1_REG_ROLL_RLCNT_TH_OFFSET            0x32
#define DMA1_REG_VS_SELWDMA_MASK                 0x0002
#define DMA1_REG_VS_SELWDMA_OFFSET               0x00
#define DMA420_REG_420_PLANER_MD_MASK            0x0001
#define DMA420_REG_420_PLANER_MD_OFFSET          0x44
#define DMA420_REG_422_PACK_MASK                 0x4000
#define DMA420_REG_422_PACK_OFFSET               0x40
#define DMA420_REG_422_PLANER_MASK               0x0004
#define DMA420_REG_422_PLANER_OFFSET             0x44
#define DMA420_REG_422_SEP_MASK                  0x0002
#define DMA420_REG_422_SEP_OFFSET                0x44
#define DMA420_REG_444_PACK_MASK                 0x0010
#define DMA420_REG_444_PACK_OFFSET               0xA0
#define DMA420_REG_BASE_C_ADR0_1_MASK            0x1FFF
#define DMA420_REG_BASE_C_ADR0_1_OFFSET          0x4E
#define DMA420_REG_BASE_C_ADR0_MASK              0xFFFF
#define DMA420_REG_BASE_C_ADR0_OFFSET            0x4C
#define DMA420_REG_BASE_V_ADR0_1_MASK            0x1FFF
#define DMA420_REG_BASE_V_ADR0_1_OFFSET          0x52
#define DMA420_REG_BASE_V_ADR0_MASK              0xFFFF
#define DMA420_REG_BASE_V_ADR0_OFFSET            0x50
#define DMA420_REG_BASE_Y_ADR0_1_MASK            0x1FFF
#define DMA420_REG_BASE_Y_ADR0_1_OFFSET          0x4A
#define DMA420_REG_BASE_Y_ADR0_MASK              0xFFFF
#define DMA420_REG_BASE_Y_ADR0_OFFSET            0x48
#define DMA420_REG_DMA_EN_MASK                   0x8000
#define DMA420_REG_DMA_EN_OFFSET                 0x40
#define DMA420_REG_HP_CUT_IN_EN0_MASK            0x0001
#define DMA420_REG_HP_CUT_IN_EN0_OFFSET          0x40
#define DMA420_REG_HP_CUT_IN_EN1_MASK            0x0002
#define DMA420_REG_HP_CUT_IN_EN1_OFFSET          0x40
#define DMA420_REG_HSIZE_MASK                    0xFFFF
#define DMA420_REG_HSIZE_OFFSET                  0x7C
#define DMA420_REG_IDX_MD_MASK                   0x0018
#define DMA420_REG_IDX_MD_OFFSET                 0x78
#define DMA420_REG_LF_EN_MASK                    0x0080
#define DMA420_REG_LF_EN_OFFSET                  0x86
#define DMA420_REG_LINEOFFSET_C_MASK             0xFFFF
#define DMA420_REG_LINEOFFSET_C_OFFSET           0x9A
#define DMA420_REG_LINEOFFSET_Y_MASK             0xFFFF
#define DMA420_REG_LINEOFFSET_Y_OFFSET           0x98
#define DMA420_REG_MATCH_V1_MASK                 0xFFFF
#define DMA420_REG_MATCH_V1_OFFSET               0x94
#define DMA420_REG_MATCH_V2_MASK                 0xFFFF
#define DMA420_REG_MATCH_V2_OFFSET               0x96
#define DMA420_REG_MAX_LENGTH_ALL_MASK           0x00FF
#define DMA420_REG_MAX_LENGTH_ALL_OFFSET         0x82
#define DMA420_REG_MAX_LENGTH_R0_MASK            0x00FF
#define DMA420_REG_MAX_LENGTH_R0_OFFSET          0x80
#define DMA420_REG_MAX_LENGTH_R1_MASK            0xFF00
#define DMA420_REG_MAX_LENGTH_R1_OFFSET          0x80
#define DMA420_REG_REQ_LEN_C_MASK                0x00FF
#define DMA420_REG_REQ_LEN_C_OFFSET              0x46
#define DMA420_REG_REQ_LEN_MASK                  0xFF00
#define DMA420_REG_REQ_LEN_OFFSET                0x7A
#define DMA420_REG_REQ_TH_C_MASK                 0xFF00
#define DMA420_REG_REQ_TH_C_OFFSET               0x46
#define DMA420_REG_REQ_TH_MASK                   0x00FF
#define DMA420_REG_REQ_TH_OFFSET                 0x7A
#define DMA420_REG_VSIZE_MASK                    0xFFFF
#define DMA420_REG_VSIZE_OFFSET                  0x7E
#define DNR0_REG_1ST_FRAME_MASK                  0x0001
#define DNR0_REG_1ST_FRAME_OFFSET                0x08
#define DNR0_REG_3DNR_DEBUG_SEL_MASK             0x003F
#define DNR0_REG_3DNR_DEBUG_SEL_OFFSET           0x3A
#define DNR0_REG_3DNR_LBUF_MODE_MASK             0x0002
#define DNR0_REG_3DNR_LBUF_MODE_OFFSET           0x0A
#define DNR0_REG_BAYER_TYPE_MASK                 0x0003
#define DNR0_REG_BAYER_TYPE_OFFSET               0x04
#define DNR0_REG_DNR_EN_MASK                     0x0001
#define DNR0_REG_DNR_EN_OFFSET                   0x06
#define DNR0_REG_DNR_HBLANK_MASK                 0x00FF
#define DNR0_REG_DNR_HBLANK_OFFSET               0x24
#define DNR0_REG_DS_PREHIST_SEL_MASK             0x0003
#define DNR0_REG_DS_PREHIST_SEL_OFFSET           0x78
#define DNR0_REG_HIST_WFIFO_TH_MASK              0x3F80
#define DNR0_REG_HIST_WFIFO_TH_OFFSET            0x22
#define DNR0_REG_REF_WFIFO_TH_MASK               0x007F
#define DNR0_REG_REF_WFIFO_TH_OFFSET             0x22
#define DNR0_REG_ROT_Z_MODE_MASK                 0x0001
#define DNR0_REG_ROT_Z_MODE_OFFSET               0x0A
#define DNR0_REG_SRC_HEIGHT_MASK                 0x0FFF
#define DNR0_REG_SRC_HEIGHT_OFFSET               0x02
#define DNR0_REG_SRC_WIDTH_MASK                  0x0FFF
#define DNR0_REG_SRC_WIDTH_OFFSET                0x00
#define DNR3_REG_3DNR_PV_P_MASK                  0x0002
#define DNR3_REG_3DNR_PV_P_OFFSET                0x0A
#define DNR3_REG_3DNR_PV_SEL_MASK                0x0001
#define DNR3_REG_3DNR_PV_SEL_OFFSET              0x0A
#define DNR3_REG_COMPRESS_ENABLE_MASK            0x0001
#define DNR3_REG_COMPRESS_ENABLE_OFFSET          0x60
#define DNR3_REG_MIU_HCNT_MASK                   0x01FF
#define DNR3_REG_MIU_HCNT_OFFSET                 0x1A
#define DNR3_REG_PRE_HIS_START_ADDR_1_MASK       0x0FFF
#define DNR3_REG_PRE_HIS_START_ADDR_1_OFFSET     0x0E
#define DNR3_REG_PRE_HIS_START_ADDR_MASK         0xFFFF
#define DNR3_REG_PRE_HIS_START_ADDR_OFFSET       0x0C
#define DNR3_REG_RDMA_MIU_SEL_MASK               0x3000
#define DNR3_REG_RDMA_MIU_SEL_OFFSET             0x02
#define DNR3_REG_REF_START_RADDR_1_MASK          0x0FFF
#define DNR3_REG_REF_START_RADDR_1_OFFSET        0x12
#define DNR3_REG_REF_START_RADDR_MASK            0xFFFF
#define DNR3_REG_REF_START_RADDR_OFFSET          0x10
#define DNR3_REG_REF_START_WADDR_1_MASK          0x0FFF
#define DNR3_REG_REF_START_WADDR_1_OFFSET        0x16
#define DNR3_REG_REF_START_WADDR_MASK            0xFFFF
#define DNR3_REG_REF_START_WADDR_OFFSET          0x14
#define DNR3_REG_WDMA_MIU_SEL_MASK               0xC000
#define DNR3_REG_WDMA_MIU_SEL_OFFSET             0x02
#define DNR4_REG_HIST_RDMA_HEIGHT_M1_MASK        0x1FFF
#define DNR4_REG_HIST_RDMA_HEIGHT_M1_OFFSET      0xC2
#define DNR4_REG_HIST_RDMA_PITCH_MASK            0x1FFF
#define DNR4_REG_HIST_RDMA_PITCH_OFFSET          0xC4
#define DNR4_REG_HIST_RDMA_RREQ_MAX_MASK         0x00FF
#define DNR4_REG_HIST_RDMA_RREQ_MAX_OFFSET       0xC8
#define DNR4_REG_HIST_RDMA_RREQ_NUM_MASK         0x07FF
#define DNR4_REG_HIST_RDMA_RREQ_NUM_OFFSET       0xCC
#define DNR4_REG_HIST_RDMA_RREQ_THRD_MASK        0x00FF
#define DNR4_REG_HIST_RDMA_RREQ_THRD_OFFSET      0xCA
#define DNR4_REG_REF_RDMA_HEIGHT_M1_MASK         0x1FFF
#define DNR4_REG_REF_RDMA_HEIGHT_M1_OFFSET       0xA2
#define DNR4_REG_REF_RDMA_PITCH_MASK             0x1FFF
#define DNR4_REG_REF_RDMA_PITCH_OFFSET           0xA4
#define DNR4_REG_REF_RDMA_RREQ_MAX_MASK          0x00FF
#define DNR4_REG_REF_RDMA_RREQ_MAX_OFFSET        0xA8
#define DNR4_REG_REF_RDMA_RREQ_NUM_MASK          0x07FF
#define DNR4_REG_REF_RDMA_RREQ_NUM_OFFSET        0xAC
#define DNR4_REG_REF_RDMA_RREQ_THRD_MASK         0x00FF
#define DNR4_REG_REF_RDMA_RREQ_THRD_OFFSET       0xAA
#define DNR5_REG_HIST_WDMA_PITCH_MASK            0x1FFF
#define DNR5_REG_HIST_WDMA_PITCH_OFFSET          0xC4
#define DNR5_REG_HIST_WDMA_WREQ_NUM_MASK         0x7FFF
#define DNR5_REG_HIST_WDMA_WREQ_NUM_OFFSET       0xCC
#define DNR5_REG_REF_WDMA_PITCH_MASK             0x1FFF
#define DNR5_REG_REF_WDMA_PITCH_OFFSET           0xA4
#define DNR5_REG_REF_WDMA_WREQ_MAX_MASK          0xFF00
#define DNR5_REG_REF_WDMA_WREQ_MAX_OFFSET        0xA8
#define DNR5_REG_REF_WDMA_WREQ_NUM_MASK          0x7FFF
#define DNR5_REG_REF_WDMA_WREQ_NUM_OFFSET        0xAC
#define DNR5_REG_REF_WDMA_WREQ_THRD_MASK         0x00FF
#define DNR5_REG_REF_WDMA_WREQ_THRD_OFFSET       0xA6
#define DPC_REG_DPC_EN_MASK                      0x0001
#define DPC_REG_DPC_EN_OFFSET                    0x00
#define FBC_REG_CH0_WFF_SIZE_MASK                0x0300
#define FBC_REG_CH0_WFF_SIZE_OFFSET              0x0C
#define FBC_REG_CH0_WFF_START_MASK               0x0003
#define FBC_REG_CH0_WFF_START_OFFSET             0x0C
#define FBC_REG_CH1_WFF_SIZE_MASK                0x0C00
#define FBC_REG_CH1_WFF_SIZE_OFFSET              0x0C
#define FBC_REG_CH1_WFF_START_MASK               0x000C
#define FBC_REG_CH1_WFF_START_OFFSET             0x0C
#define FBC_REG_CH2_WFF_SIZE_MASK                0x3000
#define FBC_REG_CH2_WFF_SIZE_OFFSET              0x0C
#define FBC_REG_CH2_WFF_START_MASK               0x0030
#define FBC_REG_CH2_WFF_START_OFFSET             0x0C
#define FBC_REG_CH3_WFF_SIZE_MASK                0xC000
#define FBC_REG_CH3_WFF_SIZE_OFFSET              0x0C
#define FBC_REG_CH3_WFF_START_MASK               0x00C0
#define FBC_REG_CH3_WFF_START_OFFSET             0x0C
#define FBC_REG_FBC0_ENABLE_MASK                 0x0010
#define FBC_REG_FBC0_ENABLE_OFFSET               0x00
#define FBC_REG_FBC1_ENABLE_MASK                 0x0020
#define FBC_REG_FBC1_ENABLE_OFFSET               0x00
#define FBC_REG_FBC2_ENABLE_MASK                 0x0040
#define FBC_REG_FBC2_ENABLE_OFFSET               0x00
#define FBC_REG_FBC3_ENABLE_MASK                 0x0080
#define FBC_REG_FBC3_ENABLE_OFFSET               0x00
#define FBC_REG_FBC_VS_SEL_MASK                  0x0030
#define FBC_REG_FBC_VS_SEL_OFFSET                0x0E
#define FBC_REG_FBD0_ENABLE_MASK                 0x0100
#define FBC_REG_FBD0_ENABLE_OFFSET               0x00
#define FBC_REG_FBD1_ENABLE_MASK                 0x0200
#define FBC_REG_FBD1_ENABLE_OFFSET               0x00
#define FBC_REG_IMI_MODE_MASK                    0x2000
#define FBC_REG_IMI_MODE_OFFSET                  0x00
#define FBC_REG_ISP_SENSOR0_FORMAT_MASK          0x0003
#define FBC_REG_ISP_SENSOR0_FORMAT_OFFSET        0x02
#define FBC_REG_ISP_SENSOR1_FORMAT_MASK          0x0030
#define FBC_REG_ISP_SENSOR1_FORMAT_OFFSET        0x02
#define FBC_REG_ISP_SENSOR2_FORMAT_MASK          0x0300
#define FBC_REG_ISP_SENSOR2_FORMAT_OFFSET        0x02
#define FBC_REG_ISP_SENSOR3_FORMAT_MASK          0x3000
#define FBC_REG_ISP_SENSOR3_FORMAT_OFFSET        0x02
#define FBC_REG_P0_DMA_PK_MSB_MASK               0x0004
#define FBC_REG_P0_DMA_PK_MSB_OFFSET             0x02
#define FBC_REG_P1_DMA_PK_MSB_MASK               0x0040
#define FBC_REG_P1_DMA_PK_MSB_OFFSET             0x02
#define FBC_REG_P2_DMA_PK_MSB_MASK               0x0400
#define FBC_REG_P2_DMA_PK_MSB_OFFSET             0x02
#define FBC_REG_P3_DMA_PK_MSB_MASK               0x4000
#define FBC_REG_P3_DMA_PK_MSB_OFFSET             0x02
#define GAIN0_REG_ISP_AE0_EN_MASK                0x0001
#define GAIN0_REG_ISP_AE0_EN_OFFSET              0x20
#define GAIN0_REG_ISP_AE0_GAIN_1_MASK            0x0003
#define GAIN0_REG_ISP_AE0_GAIN_1_OFFSET          0x24
#define GAIN0_REG_ISP_AE0_GAIN_MASK              0xFFFF
#define GAIN0_REG_ISP_AE0_GAIN_OFFSET            0x22
#define GAIN0_REG_ISP_AE_EN_MASK                 0x0001
#define GAIN0_REG_ISP_AE_EN_OFFSET               0xC0
#define GAIN0_REG_ISP_AE_GAIN_1_MASK             0x0003
#define GAIN0_REG_ISP_AE_GAIN_1_OFFSET           0xC4
#define GAIN0_REG_ISP_AE_GAIN_MASK               0xFFFF
#define GAIN0_REG_ISP_AE_GAIN_OFFSET             0xC2
#define GAIN0_REG_ISP_OBC0_EN_MASK               0x0001
#define GAIN0_REG_ISP_OBC0_EN_OFFSET             0x00
#define GAIN0_REG_ISP_OBC_LINE_CNT1_MASK         0x1FFF
#define GAIN0_REG_ISP_OBC_LINE_CNT1_OFFSET       0xBA
#define GAIN0_REG_ISP_OBC_LINE_CNT2_MASK         0x1FFF
#define GAIN0_REG_ISP_OBC_LINE_CNT2_OFFSET       0xBC
#define GAIN0_REG_ISP_OBC_LINE_CNT3_MASK         0x1FFF
#define GAIN0_REG_ISP_OBC_LINE_CNT3_OFFSET       0xBE
#define GAIN0_REG_ISP_WBG0_EN_MASK               0x0001
#define GAIN0_REG_ISP_WBG0_EN_OFFSET             0x40
#define GAIN1_REG_ISP_AE1_EN_MASK                0x0001
#define GAIN1_REG_ISP_AE1_EN_OFFSET              0x20
#define GAIN1_REG_ISP_AE1_GAIN_1_MASK            0x0003
#define GAIN1_REG_ISP_AE1_GAIN_1_OFFSET          0x24
#define GAIN1_REG_ISP_AE1_GAIN_MASK              0xFFFF
#define GAIN1_REG_ISP_AE1_GAIN_OFFSET            0x22
#define GAIN1_REG_ISP_OBC1_EN_MASK               0x0001
#define GAIN1_REG_ISP_OBC1_EN_OFFSET             0x00
#define GAIN1_REG_ISP_WBG1_EN_MASK               0x0001
#define GAIN1_REG_ISP_WBG1_EN_OFFSET             0x40
#define HDR_REG_HDR_BUF_LINE_Y_DBG_MASK          0xFFFF
#define HDR_REG_HDR_BUF_LINE_Y_DBG_OFFSET        0xF0
#define HDR_REG_HDR_CORE_LINE_Y_DBG_MASK         0xFFFF
#define HDR_REG_HDR_CORE_LINE_Y_DBG_OFFSET       0xF2
#define HDR_REG_HDR_EN_MASK                      0x0001
#define HDR_REG_HDR_EN_OFFSET                    0x00
#define ISP0_REG_DB_BATCH_DONE_MASK              0x0001
#define ISP0_REG_DB_BATCH_DONE_OFFSET            0x18
#define ISP0_REG_DB_BATCH_MODE_MASK              0x0002
#define ISP0_REG_DB_BATCH_MODE_OFFSET            0x18
#define ISP0_REG_EN_ISP_MASK                     0x0001
#define ISP0_REG_EN_ISP_OFFSET                   0x00
#define ISP0_REG_EN_ISP_P1_MASK                  0x0001
#define ISP0_REG_EN_ISP_P1_OFFSET                0x02
#define ISP0_REG_G0_CMDQ_IRQ_CLR2_MASK           0xFFFF
#define ISP0_REG_G0_CMDQ_IRQ_CLR2_OFFSET         0xAC
#define ISP0_REG_G0_CMDQ_IRQ_CLR_MASK            0xFFFF
#define ISP0_REG_G0_CMDQ_IRQ_CLR_OFFSET          0xA4
#define ISP0_REG_G0_CMDQ_IRQ_FORCE2_MASK         0xFFFF
#define ISP0_REG_G0_CMDQ_IRQ_FORCE2_OFFSET       0xAA
#define ISP0_REG_G0_CMDQ_IRQ_FORCE_MASK          0xFFFF
#define ISP0_REG_G0_CMDQ_IRQ_FORCE_OFFSET        0xA2
#define ISP0_REG_G0_CMDQ_IRQ_MASK2_MASK          0xFFFF
#define ISP0_REG_G0_CMDQ_IRQ_MASK2_OFFSET        0xA8
#define ISP0_REG_G0_CMDQ_IRQ_MASK_MASK           0xFFFF
#define ISP0_REG_G0_CMDQ_IRQ_MASK_OFFSET         0xA0
#define ISP0_REG_ISP12SC_EN_MASK                 0x0002
#define ISP0_REG_ISP12SC_EN_OFFSET               0x06
#define ISP0_REG_ISP1_ICP_ACK_TIE1_MASK          0x0010
#define ISP0_REG_ISP1_ICP_ACK_TIE1_OFFSET        0x2C
#define ISP0_REG_ISP1_SW_SPECIFY_IN_INT_LINE_MASK 0x1FFF
#define ISP0_REG_ISP1_SW_SPECIFY_IN_INT_LINE_OFFSET 0x3C
#define ISP0_REG_ISP1_SW_SPECIFY_OUT_INT_LINE_MASK 0x1FFF
#define ISP0_REG_ISP1_SW_SPECIFY_OUT_INT_LINE_OFFSET 0x3E
#define ISP0_REG_ISP2SC_EN_MASK                  0x0001
#define ISP0_REG_ISP2SC_EN_OFFSET                0x06
#define ISP0_REG_ISP_AFF0_CLK_EN_MASK            0x0100
#define ISP0_REG_ISP_AFF0_CLK_EN_OFFSET          0x0A
#define ISP0_REG_ISP_AFF1_CLK_EN_MASK            0x0200
#define ISP0_REG_ISP_AFF1_CLK_EN_OFFSET          0x0A
#define ISP0_REG_ISP_AFF2_CLK_EN_MASK            0x0400
#define ISP0_REG_ISP_AFF2_CLK_EN_OFFSET          0x0A
#define ISP0_REG_ISP_AFF3_CLK_EN_MASK            0x0800
#define ISP0_REG_ISP_AFF3_CLK_EN_OFFSET          0x0A
#define ISP0_REG_ISP_BAY_CLK_EN_MASK             0x0001
#define ISP0_REG_ISP_BAY_CLK_EN_OFFSET           0x08
#define ISP0_REG_ISP_DNR0_CLK_EN_MASK            0x0008
#define ISP0_REG_ISP_DNR0_CLK_EN_OFFSET          0x08
#define ISP0_REG_ISP_DPC_CLK_EN_MASK             0x0020
#define ISP0_REG_ISP_DPC_CLK_EN_OFFSET           0x08
#define ISP0_REG_ISP_DUMMY0_MASK                 0xFFFF
#define ISP0_REG_ISP_DUMMY0_OFFSET               0xD0
#define ISP0_REG_ISP_DUMMY1_MASK                 0xFFFF
#define ISP0_REG_ISP_DUMMY1_OFFSET               0xD2
#define ISP0_REG_ISP_DUMMY2_MASK                 0xFFFF
#define ISP0_REG_ISP_DUMMY2_OFFSET               0xD4
#define ISP0_REG_ISP_DUMMY3_MASK                 0xFFFF
#define ISP0_REG_ISP_DUMMY3_OFFSET               0xD6
#define ISP0_REG_ISP_HDR_CLK_EN_MASK             0x0004
#define ISP0_REG_ISP_HDR_CLK_EN_OFFSET           0x08
#define ISP0_REG_ISP_HDR_GATED_CLK_EN_MASK       0x0010
#define ISP0_REG_ISP_HDR_GATED_CLK_EN_OFFSET     0x0C
#define ISP0_REG_ISP_ICP_ACK_TIE1_MASK           0x0001
#define ISP0_REG_ISP_ICP_ACK_TIE1_OFFSET         0x2C
#define ISP0_REG_ISP_IF_HS_MODE_EN_MASK          0x0002
#define ISP0_REG_ISP_IF_HS_MODE_EN_OFFSET        0x2C
#define ISP0_REG_ISP_IF_P0_CLK_EN_MASK           0x0001
#define ISP0_REG_ISP_IF_P0_CLK_EN_OFFSET         0x0A
#define ISP0_REG_ISP_IF_P1_CLK_EN_MASK           0x0002
#define ISP0_REG_ISP_IF_P1_CLK_EN_OFFSET         0x0A
#define ISP0_REG_ISP_IF_P2_CLK_EN_MASK           0x0004
#define ISP0_REG_ISP_IF_P2_CLK_EN_OFFSET         0x0A
#define ISP0_REG_ISP_LSC_CLK_EN_MASK             0x0080
#define ISP0_REG_ISP_LSC_CLK_EN_OFFSET           0x08
#define ISP0_REG_ISP_MIRROR_EN_MASK              0x0001
#define ISP0_REG_ISP_MIRROR_EN_OFFSET            0x04
#define ISP0_REG_LOAD_REG_MASK                   0x8000
#define ISP0_REG_LOAD_REG_OFFSET                 0x18
#define ISP0_REG_LOAD_REG_FOR_P0_MASK_MASK       0x2000
#define ISP0_REG_LOAD_REG_FOR_P0_MASK_OFFSET     0x18
#define ISP0_REG_LOAD_REG_FOR_P1_MASK_MASK       0x4000
#define ISP0_REG_LOAD_REG_FOR_P1_MASK_OFFSET     0x18
#define ISP0_REG_ISP_P0_MASK_FRAME_IN_MASK       0x0001
#define ISP0_REG_ISP_P0_MASK_FRAME_IN_OFFSET     0x1C
#define ISP0_REG_ISP_P1_MASK_FRAME_IN_MASK       0x0001
#define ISP0_REG_ISP_P1_MASK_FRAME_IN_OFFSET     0x1E
#define ISP0_REG_ISP_PXL_CLK_EN_MASK             0x0002
#define ISP0_REG_ISP_PXL_CLK_EN_OFFSET           0x08
#define ISP0_REG_ISP_RGBIR_FORMAT_MASK           0xF000
#define ISP0_REG_ISP_RGBIR_FORMAT_OFFSET         0x28
#define ISP0_REG_ISP_ROT_CLK_EN_MASK             0x0010
#define ISP0_REG_ISP_ROT_CLK_EN_OFFSET           0x08
#define ISP0_REG_ISP_SENSOR_ARRAY_MASK           0x0300
#define ISP0_REG_ISP_SENSOR_ARRAY_OFFSET         0x28
#define ISP0_REG_ISP_SENSOR_FORMAT_EXT_MODE_MASK 0x0008
#define ISP0_REG_ISP_SENSOR_FORMAT_EXT_MODE_OFFSET 0x28
#define ISP0_REG_ISP_SENSOR_RGB_IN_MASK          0x0001
#define ISP0_REG_ISP_SENSOR_RGB_IN_OFFSET        0x28
#define ISP0_REG_ISP_SENSOR_YC16BIT_MASK         0x0004
#define ISP0_REG_ISP_SENSOR_YC16BIT_OFFSET       0x28
#define ISP0_REG_ISP_SENSOR_YUV_ORDER_MASK       0x0002
#define ISP0_REG_ISP_SENSOR_YUV_ORDER_OFFSET     0x28
#define ISP0_REG_ISP_SW_420DMA_RSTZ_MASK         0x0010
#define ISP0_REG_ISP_SW_420DMA_RSTZ_OFFSET       0x10
#define ISP0_REG_ISP_SW_AFF0_RSTZ_MASK           0x0100
#define ISP0_REG_ISP_SW_AFF0_RSTZ_OFFSET         0x12
#define ISP0_REG_ISP_SW_AFF1_RSTZ_MASK           0x0200
#define ISP0_REG_ISP_SW_AFF1_RSTZ_OFFSET         0x12
#define ISP0_REG_ISP_SW_AFF2_RSTZ_MASK           0x0400
#define ISP0_REG_ISP_SW_AFF2_RSTZ_OFFSET         0x12
#define ISP0_REG_ISP_SW_AFF3_RSTZ_MASK           0x0800
#define ISP0_REG_ISP_SW_AFF3_RSTZ_OFFSET         0x12
#define ISP0_REG_ISP_SW_DNR0_RSTZ_MASK           0x0002
#define ISP0_REG_ISP_SW_DNR0_RSTZ_OFFSET         0x10
#define ISP0_REG_ISP_SW_IF_P0_RSTZ_MASK          0x0001
#define ISP0_REG_ISP_SW_IF_P0_RSTZ_OFFSET        0x12
#define ISP0_REG_ISP_SW_IF_P1_RSTZ_MASK          0x0002
#define ISP0_REG_ISP_SW_IF_P1_RSTZ_OFFSET        0x12
#define ISP0_REG_ISP_SW_IF_P2_RSTZ_MASK          0x0004
#define ISP0_REG_ISP_SW_IF_P2_RSTZ_OFFSET        0x12
#define ISP0_REG_ISP_SW_RDMA_RSTZ_MASK           0x0008
#define ISP0_REG_ISP_SW_RDMA_RSTZ_OFFSET         0x10
#define ISP0_REG_ISP_SW_RIU_RSTZ_MASK            0x0100
#define ISP0_REG_ISP_SW_RIU_RSTZ_OFFSET          0x10
#define ISP0_REG_ISP_SW_ROT_RSTZ_MASK            0x0004
#define ISP0_REG_ISP_SW_ROT_RSTZ_OFFSET          0x10
#define ISP0_REG_ISP_SW_RSTZ_MASK                0x0001
#define ISP0_REG_ISP_SW_RSTZ_OFFSET              0x10
#define ISP0_REG_ISP_SW_USED0_MASK               0xFFFF
#define ISP0_REG_ISP_SW_USED0_OFFSET             0xE0
#define ISP0_REG_ISP_SW_USED10_MASK              0xFFFF
#define ISP0_REG_ISP_SW_USED10_OFFSET            0xF4
#define ISP0_REG_ISP_SW_USED11_MASK              0xFFFF
#define ISP0_REG_ISP_SW_USED11_OFFSET            0xF6
#define ISP0_REG_ISP_SW_USED1_MASK               0xFFFF
#define ISP0_REG_ISP_SW_USED1_OFFSET             0xE2
#define ISP0_REG_ISP_SW_USED2_MASK               0xFFFF
#define ISP0_REG_ISP_SW_USED2_OFFSET             0xE4
#define ISP0_REG_ISP_SW_USED3_MASK               0xFFFF
#define ISP0_REG_ISP_SW_USED3_OFFSET             0xE6
#define ISP0_REG_ISP_SW_USED4_MASK               0xFFFF
#define ISP0_REG_ISP_SW_USED4_OFFSET             0xE8
#define ISP0_REG_ISP_SW_USED5_MASK               0xFFFF
#define ISP0_REG_ISP_SW_USED5_OFFSET             0xEA
#define ISP0_REG_ISP_SW_USED6_MASK               0xFFFF
#define ISP0_REG_ISP_SW_USED6_OFFSET             0xEC
#define ISP0_REG_ISP_SW_USED7_MASK               0xFFFF
#define ISP0_REG_ISP_SW_USED7_OFFSET             0xEE
#define ISP0_REG_ISP_SW_USED8_MASK               0xFFFF
#define ISP0_REG_ISP_SW_USED8_OFFSET             0xF0
#define ISP0_REG_ISP_SW_USED9_MASK               0xFFFF
#define ISP0_REG_ISP_SW_USED9_OFFSET             0xF2
#define ISP0_REG_ISP_SW_WDMA1_RSTZ_MASK          0x0010
#define ISP0_REG_ISP_SW_WDMA1_RSTZ_OFFSET        0x12
#define ISP0_REG_ISP_SW_WDMA_RSTZ_MASK           0x0008
#define ISP0_REG_ISP_SW_WDMA_RSTZ_OFFSET         0x12
#define ISP0_REG_ISP_SW_YUV2BAY_RSTZ_MASK        0x1000
#define ISP0_REG_ISP_SW_YUV2BAY_RSTZ_OFFSET      0x12
#define ISP0_REG_ISP_WDR_CLK_EN_MASK             0x0040
#define ISP0_REG_ISP_WDR_CLK_EN_OFFSET           0x08
#define ISP0_REG_ISP_YUV2BAY_CLK_EN_MASK         0x1000
#define ISP0_REG_ISP_YUV2BAY_CLK_EN_OFFSET       0x0A
#define ISP0_REG_LATCH_MODE_MASK                 0x0004
#define ISP0_REG_LATCH_MODE_OFFSET               0x18
#define ISP0_REG_LOAD_REG_MASK                   0x8000
#define ISP0_REG_LOAD_REG_OFFSET                 0x18
#define ISP0_REG_MASK_MLOAD_MIF_RST_MASK         0x0020
#define ISP0_REG_MASK_MLOAD_MIF_RST_OFFSET       0x10
#define ISP0_REG_P0H_AUTO_TRIGGER_SEL_MASK       0x000F
#define ISP0_REG_P0H_AUTO_TRIGGER_SEL_OFFSET     0x22
#define ISP0_REG_P0H_RAWFETCH_MODE_MASK          0x0002
#define ISP0_REG_P0H_RAWFETCH_MODE_OFFSET        0x20
#define ISP0_REG_P0H_RAWSTORE_MODE_MASK          0x0001
#define ISP0_REG_P0H_RAWSTORE_MODE_OFFSET        0x20
#define ISP0_REG_P10H_RAWSTORE_MODE_MASK         0x0004
#define ISP0_REG_P10H_RAWSTORE_MODE_OFFSET       0x26
#define ISP0_REG_P11H_RAWSTORE_MODE_MASK         0x0008
#define ISP0_REG_P11H_RAWSTORE_MODE_OFFSET       0x26
#define ISP0_REG_P12H_RAWSTORE_MODE_MASK         0x0010
#define ISP0_REG_P12H_RAWSTORE_MODE_OFFSET       0x26
#define ISP0_REG_P13H_RAWSTORE_MODE_MASK         0x0020
#define ISP0_REG_P13H_RAWSTORE_MODE_OFFSET       0x26
#define ISP0_REG_P14H_RAWSTORE_MODE_MASK         0x0040
#define ISP0_REG_P14H_RAWSTORE_MODE_OFFSET       0x26
#define ISP0_REG_P15H_RAWSTORE_MODE_MASK         0x0080
#define ISP0_REG_P15H_RAWSTORE_MODE_OFFSET       0x26
#define ISP0_REG_P1H_AUTO_TRIGGER_SEL_MASK       0x00F0
#define ISP0_REG_P1H_AUTO_TRIGGER_SEL_OFFSET     0x22
#define ISP0_REG_P1H_RAWFETCH_MODE_MASK          0x0020
#define ISP0_REG_P1H_RAWFETCH_MODE_OFFSET        0x20
#define ISP0_REG_P1H_RAWSTORE_MODE_MASK          0x0010
#define ISP0_REG_P1H_RAWSTORE_MODE_OFFSET        0x20
#define ISP0_REG_P2H_RAWSTORE_MODE_MASK          0x0100
#define ISP0_REG_P2H_RAWSTORE_MODE_OFFSET        0x20
#define ISP0_REG_P3H_RAWSTORE_MODE_MASK          0x1000
#define ISP0_REG_P3H_RAWSTORE_MODE_OFFSET        0x20
#define ISP0_REG_P4H_RAWSTORE_MODE_MASK          0x0001
#define ISP0_REG_P4H_RAWSTORE_MODE_OFFSET        0x24
#define ISP0_REG_P5H_RAWSTORE_MODE_MASK          0x0010
#define ISP0_REG_P5H_RAWSTORE_MODE_OFFSET        0x24
#define ISP0_REG_P6H_RAWSTORE_MODE_MASK          0x0100
#define ISP0_REG_P6H_RAWSTORE_MODE_OFFSET        0x24
#define ISP0_REG_P7H_RAWSTORE_MODE_MASK          0x1000
#define ISP0_REG_P7H_RAWSTORE_MODE_OFFSET        0x24
#define ISP0_REG_P8H_RAWSTORE_MODE_MASK          0x0001
#define ISP0_REG_P8H_RAWSTORE_MODE_OFFSET        0x26
#define ISP0_REG_P9H_RAWSTORE_MODE_MASK          0x0002
#define ISP0_REG_P9H_RAWSTORE_MODE_OFFSET        0x26
#define ISP0_REG_SW_SPECIFY_OUT_INT_LINE_MASK    0x1FFF
#define ISP0_REG_SW_SPECIFY_OUT_INT_LINE_OFFSET  0x3A
#define ISP1_REG_DNR_SHARED_BUF_MASK             0x0001
#define ISP1_REG_DNR_SHARED_BUF_OFFSET           0x80
#define ISP1_REG_G1_CMDQ_IRQ_CLR2_MASK           0xFFFF
#define ISP1_REG_G1_CMDQ_IRQ_CLR2_OFFSET         0xAC
#define ISP1_REG_G1_CMDQ_IRQ_CLR_MASK            0xFFFF
#define ISP1_REG_G1_CMDQ_IRQ_CLR_OFFSET          0xA4
#define ISP1_REG_G1_CMDQ_IRQ_FORCE2_MASK         0xFFFF
#define ISP1_REG_G1_CMDQ_IRQ_FORCE2_OFFSET       0xAA
#define ISP1_REG_G1_CMDQ_IRQ_FORCE_MASK          0xFFFF
#define ISP1_REG_G1_CMDQ_IRQ_FORCE_OFFSET        0xA2
#define ISP1_REG_G1_CMDQ_IRQ_MASK2_MASK          0xFFFF
#define ISP1_REG_G1_CMDQ_IRQ_MASK2_OFFSET        0xA8
#define ISP1_REG_G1_CMDQ_IRQ_MASK_MASK           0xFFFF
#define ISP1_REG_G1_CMDQ_IRQ_MASK_OFFSET         0xA0
#define ISP1_REG_P0_HEIGHT_M1_MASK               0x1FFF
#define ISP1_REG_P0_HEIGHT_M1_OFFSET             0x62
#define ISP1_REG_P0_WIDTH_M1_MASK                0x1FFF
#define ISP1_REG_P0_WIDTH_M1_OFFSET              0x60
#define ISP1_REG_P1_HEIGHT_M1_MASK               0x1FFF
#define ISP1_REG_P1_HEIGHT_M1_OFFSET             0x66
#define ISP1_REG_P1_WIDTH_M1_MASK                0x1FFF
#define ISP1_REG_P1_WIDTH_M1_OFFSET              0x64
#define ISP1_REG_P2_AFIFO_X_SIZE_M1_MASK         0x1FFF
#define ISP1_REG_P2_AFIFO_X_SIZE_M1_OFFSET       0x48
#define ISP1_REG_P2_AFIFO_Y_SIZE_M1_MASK         0x1FFF
#define ISP1_REG_P2_AFIFO_Y_SIZE_M1_OFFSET       0x4A
#define ISP1_REG_RGBIR_WDMA_EN_MASK              0x0001
#define ISP1_REG_RGBIR_WDMA_EN_OFFSET            0x02
#define ISP1_REG_SRCP0_AFF_SEL_MASK              0x0007
#define ISP1_REG_SRCP0_AFF_SEL_OFFSET            0x20
#define ISP1_REG_SRCP0_VC_SEL_MASK               0x0300
#define ISP1_REG_SRCP0_VC_SEL_OFFSET             0x20
#define ISP1_REG_SRCP1_AFF_SEL_MASK              0x0007
#define ISP1_REG_SRCP1_AFF_SEL_OFFSET            0x22
#define ISP1_REG_SRCP1_VC_SEL_MASK               0x0300
#define ISP1_REG_SRCP1_VC_SEL_OFFSET             0x22
#define ISP1_REG_SRCP2_AFF_SEL_MASK              0x0007
#define ISP1_REG_SRCP2_AFF_SEL_OFFSET            0x24
#define ISP1_REG_SRCP2_VC_SEL_MASK               0x0300
#define ISP1_REG_SRCP2_VC_SEL_OFFSET             0x24
#define ISP1_REG_SRCP3_AFF_SEL_MASK              0x0007
#define ISP1_REG_SRCP3_AFF_SEL_OFFSET            0x26
#define ISP1_REG_SRCP3_VC_SEL_MASK               0x0300
#define ISP1_REG_SRCP3_VC_SEL_OFFSET             0x26
#define ISP1_REG_SRCP4_AFF_SEL_MASK              0x0007
#define ISP1_REG_SRCP4_AFF_SEL_OFFSET            0x28
#define ISP1_REG_SRCP4_VC_SEL_MASK               0x0300
#define ISP1_REG_SRCP4_VC_SEL_OFFSET             0x28
#define ISP1_REG_SRCP5_AFF_SEL_MASK              0x0007
#define ISP1_REG_SRCP5_AFF_SEL_OFFSET            0x2A
#define ISP1_REG_SRCP5_VC_SEL_MASK               0x0300
#define ISP1_REG_SRCP5_VC_SEL_OFFSET             0x2A
#define ISP1_REG_SRCP6_AFF_SEL_MASK              0x0007
#define ISP1_REG_SRCP6_AFF_SEL_OFFSET            0x2C
#define ISP1_REG_SRCP6_VC_SEL_MASK               0x0300
#define ISP1_REG_SRCP6_VC_SEL_OFFSET             0x2C
#define ISP1_REG_SRCP7_AFF_SEL_MASK              0x0007
#define ISP1_REG_SRCP7_AFF_SEL_OFFSET            0x2E
#define ISP1_REG_SRCP7_VC_SEL_MASK               0x0300
#define ISP1_REG_SRCP7_VC_SEL_OFFSET             0x2E
#define LOG_REG_GAMMA16TO12_EN_MASK              0x0001
#define LOG_REG_GAMMA16TO12_EN_OFFSET            0x00
#define LSC_REG_LSC_EN_MASK                      0x0001
#define LSC_REG_LSC_EN_OFFSET                    0x00
#define PXL0_REG_ISP_CC_CMC_EN_MASK              0x0001
#define PXL0_REG_ISP_CC_CMC_EN_OFFSET            0x00
#define PXL1_REG_ISP_R2Y_CMC_EN_MASK             0x0001
#define PXL1_REG_ISP_R2Y_CMC_EN_OFFSET           0x20
#define RGBIR_REG_HIST_BLK_HEIGHT_MASK           0xFF00
#define RGBIR_REG_HIST_BLK_HEIGHT_OFFSET         0x48
#define RGBIR_REG_HIST_BLK_WIDTH_MASK            0x00FF
#define RGBIR_REG_HIST_BLK_WIDTH_OFFSET          0x48
#define RGBIR_REG_HIST_IR_EN_MASK                0x0010
#define RGBIR_REG_HIST_IR_EN_OFFSET              0x00
#define RGBIR_REG_HIST_OFFSETX_MASK              0x1FFF
#define RGBIR_REG_HIST_OFFSETX_OFFSET            0x44
#define RGBIR_REG_HIST_OFFSETY_MASK              0x1FFF
#define RGBIR_REG_HIST_OFFSETY_OFFSET            0x46
#define RGBIR_REG_IMONITOR_EN_MASK               0x0020
#define RGBIR_REG_IMONITOR_EN_OFFSET             0x00
#define RGBIR_REG_IR_DIR_SCALER_MASK             0xF000
#define RGBIR_REG_IR_DIR_SCALER_OFFSET           0x32
#define RGBIR_REG_IR_OFFSET_EN_MASK              0x0008
#define RGBIR_REG_IR_OFFSET_EN_OFFSET            0x00
#define RGBIR_REG_IR_OFT_B_RATIO_BY_Y_0_MASK     0x0FFF
#define RGBIR_REG_IR_OFT_B_RATIO_BY_Y_0_OFFSET   0x24
#define RGBIR_REG_IR_OFT_B_RATIO_BY_Y_1_MASK     0x0FFF
#define RGBIR_REG_IR_OFT_B_RATIO_BY_Y_1_OFFSET   0x26
#define RGBIR_REG_IR_OFT_B_RATIO_BY_Y_2_MASK     0x0FFF
#define RGBIR_REG_IR_OFT_B_RATIO_BY_Y_2_OFFSET   0x28
#define RGBIR_REG_IR_OFT_B_RATIO_BY_Y_3_MASK     0x0FFF
#define RGBIR_REG_IR_OFT_B_RATIO_BY_Y_3_OFFSET   0x2A
#define RGBIR_REG_IR_OFT_B_RATIO_BY_Y_4_MASK     0x0FFF
#define RGBIR_REG_IR_OFT_B_RATIO_BY_Y_4_OFFSET   0x2C
#define RGBIR_REG_IR_OFT_B_RATIO_BY_Y_5_MASK     0x0FFF
#define RGBIR_REG_IR_OFT_B_RATIO_BY_Y_5_OFFSET   0x2E
#define RGBIR_REG_IR_OFT_CMP_RATIO_MASK          0x0FFF
#define RGBIR_REG_IR_OFT_CMP_RATIO_OFFSET        0x32
#define RGBIR_REG_IR_OFT_G_RATIO_BY_Y_0_MASK     0x0FFF
#define RGBIR_REG_IR_OFT_G_RATIO_BY_Y_0_OFFSET   0x18
#define RGBIR_REG_IR_OFT_G_RATIO_BY_Y_1_MASK     0x0FFF
#define RGBIR_REG_IR_OFT_G_RATIO_BY_Y_1_OFFSET   0x1A
#define RGBIR_REG_IR_OFT_G_RATIO_BY_Y_2_MASK     0x0FFF
#define RGBIR_REG_IR_OFT_G_RATIO_BY_Y_2_OFFSET   0x1C
#define RGBIR_REG_IR_OFT_G_RATIO_BY_Y_3_MASK     0x0FFF
#define RGBIR_REG_IR_OFT_G_RATIO_BY_Y_3_OFFSET   0x1E
#define RGBIR_REG_IR_OFT_G_RATIO_BY_Y_4_MASK     0x0FFF
#define RGBIR_REG_IR_OFT_G_RATIO_BY_Y_4_OFFSET   0x20
#define RGBIR_REG_IR_OFT_G_RATIO_BY_Y_5_MASK     0x0FFF
#define RGBIR_REG_IR_OFT_G_RATIO_BY_Y_5_OFFSET   0x22
#define RGBIR_REG_IR_OFT_RATIO_BY_Y_SHIFT_0_MASK 0x000F
#define RGBIR_REG_IR_OFT_RATIO_BY_Y_SHIFT_0_OFFSET 0x08
#define RGBIR_REG_IR_OFT_RATIO_BY_Y_SHIFT_1_MASK 0x00F0
#define RGBIR_REG_IR_OFT_RATIO_BY_Y_SHIFT_1_OFFSET 0x08
#define RGBIR_REG_IR_OFT_RATIO_BY_Y_SHIFT_2_MASK 0x0F00
#define RGBIR_REG_IR_OFT_RATIO_BY_Y_SHIFT_2_OFFSET 0x08
#define RGBIR_REG_IR_OFT_RATIO_BY_Y_SHIFT_3_MASK 0xF000
#define RGBIR_REG_IR_OFT_RATIO_BY_Y_SHIFT_3_OFFSET 0x08
#define RGBIR_REG_IR_OFT_RATIO_BY_Y_SHIFT_4_MASK 0x000F
#define RGBIR_REG_IR_OFT_RATIO_BY_Y_SHIFT_4_OFFSET 0x0A
#define RGBIR_REG_IR_OFT_R_RATIO_BY_Y_0_MASK     0x0FFF
#define RGBIR_REG_IR_OFT_R_RATIO_BY_Y_0_OFFSET   0x0C
#define RGBIR_REG_IR_OFT_R_RATIO_BY_Y_1_MASK     0x0FFF
#define RGBIR_REG_IR_OFT_R_RATIO_BY_Y_1_OFFSET   0x0E
#define RGBIR_REG_IR_OFT_R_RATIO_BY_Y_2_MASK     0x0FFF
#define RGBIR_REG_IR_OFT_R_RATIO_BY_Y_2_OFFSET   0x10
#define RGBIR_REG_IR_OFT_R_RATIO_BY_Y_3_MASK     0x0FFF
#define RGBIR_REG_IR_OFT_R_RATIO_BY_Y_3_OFFSET   0x12
#define RGBIR_REG_IR_OFT_R_RATIO_BY_Y_4_MASK     0x0FFF
#define RGBIR_REG_IR_OFT_R_RATIO_BY_Y_4_OFFSET   0x14
#define RGBIR_REG_IR_OFT_R_RATIO_BY_Y_5_MASK     0x0FFF
#define RGBIR_REG_IR_OFT_R_RATIO_BY_Y_5_OFFSET   0x16
#define RGBIR_REG_MIU_BASE_ADDR_1_MASK           0xFFFF
#define RGBIR_REG_MIU_BASE_ADDR_1_OFFSET         0x52
#define RGBIR_REG_MIU_BASE_ADDR_MASK             0xFFFF
#define RGBIR_REG_MIU_BASE_ADDR_OFFSET           0x50
#define RGBIR_REG_MODE4X4_MASK                   0x0002
#define RGBIR_REG_MODE4X4_OFFSET                 0x00
#define RGBIR_REG_RGBIR_EN_MASK                  0x0001
#define RGBIR_REG_RGBIR_EN_OFFSET                0x00
#define RGBIR_REG_ROI_DIV_MASK                   0xFFFF
#define RGBIR_REG_ROI_DIV_OFFSET                 0x4E
#define RGBIR_REG_ROI_OFFSETX_MASK               0x00FF
#define RGBIR_REG_ROI_OFFSETX_OFFSET             0x4A
#define RGBIR_REG_ROI_OFFSETY_MASK               0xFF00
#define RGBIR_REG_ROI_OFFSETY_OFFSET             0x4A
#define RGBIR_REG_ROI_SIZEX_MASK                 0x007F
#define RGBIR_REG_ROI_SIZEX_OFFSET               0x4C
#define RGBIR_REG_ROI_SIZEY_MASK                 0xFF00
#define RGBIR_REG_ROI_SIZEY_OFFSET               0x4C
#define ROT_REG_DMA_REQ_NUM_MASK                 0x007F
#define ROT_REG_DMA_REQ_NUM_OFFSET               0x38
#define ROT_REG_MIU_RD_CNT_MASK                  0x03FF
#define ROT_REG_MIU_RD_CNT_OFFSET                0x26
#define ROT_REG_MIU_REQ_CYCLE_MASK               0xFFFF
#define ROT_REG_MIU_REQ_CYCLE_OFFSET             0x3A
#define ROT_REG_MOT_BASE_ADR_0_1_MASK            0x0FFF
#define ROT_REG_MOT_BASE_ADR_0_1_OFFSET          0x62
#define ROT_REG_MOT_BASE_ADR_0_MASK              0xFFFF
#define ROT_REG_MOT_BASE_ADR_0_OFFSET            0x60
#define ROT_REG_MOT_BASE_ADR_1_1_MASK            0x0FFF
#define ROT_REG_MOT_BASE_ADR_1_1_OFFSET          0x66
#define ROT_REG_MOT_BASE_ADR_1_MASK              0xFFFF
#define ROT_REG_MOT_BASE_ADR_1_OFFSET            0x64
#define ROT_REG_MOT_BASE_ADR_2_1_MASK            0x0FFF
#define ROT_REG_MOT_BASE_ADR_2_1_OFFSET          0x6A
#define ROT_REG_MOT_BASE_ADR_2_MASK              0xFFFF
#define ROT_REG_MOT_BASE_ADR_2_OFFSET            0x68
#define ROT_REG_MOT_BASE_ADR_3_1_MASK            0x0FFF
#define ROT_REG_MOT_BASE_ADR_3_1_OFFSET          0x6E
#define ROT_REG_MOT_BASE_ADR_3_MASK              0xFFFF
#define ROT_REG_MOT_BASE_ADR_3_OFFSET            0x6C
#define ROT_REG_MOT_EN_MASK                      0x0001
#define ROT_REG_MOT_EN_OFFSET                    0x50
#define ROT_REG_MOT_RDMA_REQ_CYCLE_MASK          0xFFFF
#define ROT_REG_MOT_RDMA_REQ_CYCLE_OFFSET        0x78
#define ROT_REG_MOT_RDMA_REQ_NUM_MASK            0x007F
#define ROT_REG_MOT_RDMA_REQ_NUM_OFFSET          0x76
#define ROT_REG_MOT_WDMA_REQ_CYCLE_MASK          0xFFFF
#define ROT_REG_MOT_WDMA_REQ_CYCLE_OFFSET        0x74
#define ROT_REG_MOT_WDMA_REQ_NUM_MASK            0x007F
#define ROT_REG_MOT_WDMA_REQ_NUM_OFFSET          0x72
#define ROT_REG_NE_WDMA_EN_MASK                  0x0010
#define ROT_REG_NE_WDMA_EN_OFFSET                0x50
#define ROT_REG_RDMA_BASE_ADR_0_1_MASK           0x0FFF
#define ROT_REG_RDMA_BASE_ADR_0_1_OFFSET         0x12
#define ROT_REG_RDMA_BASE_ADR_0_MASK             0xFFFF
#define ROT_REG_RDMA_BASE_ADR_0_OFFSET           0x10
#define ROT_REG_RDMA_BASE_ADR_1_1_MASK           0x0FFF
#define ROT_REG_RDMA_BASE_ADR_1_1_OFFSET         0x16
#define ROT_REG_RDMA_BASE_ADR_1_MASK             0xFFFF
#define ROT_REG_RDMA_BASE_ADR_1_OFFSET           0x14
#define ROT_REG_RDMA_BASE_ADR_2_1_MASK           0x0FFF
#define ROT_REG_RDMA_BASE_ADR_2_1_OFFSET         0x1A
#define ROT_REG_RDMA_BASE_ADR_2_MASK             0xFFFF
#define ROT_REG_RDMA_BASE_ADR_2_OFFSET           0x18
#define ROT_REG_RDMA_BASE_ADR_3_1_MASK           0x0FFF
#define ROT_REG_RDMA_BASE_ADR_3_1_OFFSET         0x1E
#define ROT_REG_RDMA_BASE_ADR_3_MASK             0xFFFF
#define ROT_REG_RDMA_BASE_ADR_3_OFFSET           0x1C
#define ROT_REG_RDMA_HBLK_MASK                   0xFFFF
#define ROT_REG_RDMA_HBLK_OFFSET                 0x22
#define ROT_REG_RDMA_IDX_MD_MASK                 0x0070
#define ROT_REG_RDMA_IDX_MD_OFFSET               0x06
#define ROT_REG_RDMA_RING_MD_MASK                0x0001
#define ROT_REG_RDMA_RING_MD_OFFSET              0x06
#define ROT_REG_ROT_DATA_DIR_MASK                0x0003
#define ROT_REG_ROT_DATA_DIR_OFFSET              0x0A
#define ROT_REG_ROT_DATA_TYPE_MASK               0x0003
#define ROT_REG_ROT_DATA_TYPE_OFFSET             0x08
#define ROT_REG_ROT_RDMA_EN_MASK                 0x0001
#define ROT_REG_ROT_RDMA_EN_OFFSET               0x00
#define STA_REG_AE_ACC_SFT_MASK                  0x000F
#define STA_REG_AE_ACC_SFT_OFFSET                0x7C
#define STA_REG_AE_BLK_H_OFFSET_MASK             0x1FFF
#define STA_REG_AE_BLK_H_OFFSET_OFFSET           0x68
#define STA_REG_AE_BLKSIZE_X_M1_MASK             0x00FF
#define STA_REG_AE_BLKSIZE_X_M1_OFFSET           0x60
#define STA_REG_AE_BLKSIZE_Y_M1_MASK             0x00FF
#define STA_REG_AE_BLKSIZE_Y_M1_OFFSET           0x62
#define STA_REG_AE_BLK_V_OFFSET_MASK             0x1FFF
#define STA_REG_AE_BLK_V_OFFSET_OFFSET           0x6A
#define STA_REG_AE_DIV_A_M1_MASK                 0xFFFF
#define STA_REG_AE_DIV_A_M1_OFFSET               0x70
#define STA_REG_AE_DIV_B_M1_MASK                 0xFFFF
#define STA_REG_AE_DIV_B_M1_OFFSET               0x72
#define STA_REG_AE_DIV_C_M1_MASK                 0xFFFF
#define STA_REG_AE_DIV_C_M1_OFFSET               0x74
#define STA_REG_AE_DIV_D_M1_MASK                 0xFFFF
#define STA_REG_AE_DIV_D_M1_OFFSET               0x76
#define STA_REG_AE_DIV_E_M1_MASK                 0xFFFF
#define STA_REG_AE_DIV_E_M1_OFFSET               0x78
#define STA_REG_AE_DIV_F_M1_MASK                 0xFFFF
#define STA_REG_AE_DIV_F_M1_OFFSET               0x7A
#define STA_REG_AE_INT_ROW_NUM_MASK              0x001F
#define STA_REG_AE_INT_ROW_NUM_OFFSET            0x2C
#define STA_REG_AE_STATIS_BASE_1_MASK            0x0FFF
#define STA_REG_AE_STATIS_BASE_1_OFFSET          0x12
#define STA_REG_AE_STATIS_BASE_MASK              0xFFFF
#define STA_REG_AE_STATIS_BASE_OFFSET            0x10
#define STA_REG_AWB_BLK_H_OFFSET_MASK            0x1FFF
#define STA_REG_AWB_BLK_H_OFFSET_OFFSET          0x88
#define STA_REG_AWB_BLKNUM_X_M1_MASK             0x007F
#define STA_REG_AWB_BLKNUM_X_M1_OFFSET           0x84
#define STA_REG_AWB_BLKNUM_Y_M1_MASK             0x007F
#define STA_REG_AWB_BLKNUM_Y_M1_OFFSET           0x86
#define STA_REG_AWB_BLKSIZE_X_M1_MASK            0x07FF
#define STA_REG_AWB_BLKSIZE_X_M1_OFFSET          0x80
#define STA_REG_AWB_BLKSIZE_Y_M1_MASK            0x07FF
#define STA_REG_AWB_BLKSIZE_Y_M1_OFFSET          0x82
#define STA_REG_AWB_BLK_VALID_X_M1_MASK          0x07FF
#define STA_REG_AWB_BLK_VALID_X_M1_OFFSET        0x90
#define STA_REG_AWB_BLK_VALID_Y_M1_MASK          0x07FF
#define STA_REG_AWB_BLK_VALID_Y_M1_OFFSET        0x92
#define STA_REG_AWB_BLK_V_OFFSET_MASK            0x1FFF
#define STA_REG_AWB_BLK_V_OFFSET_OFFSET          0x8A
#define STA_REG_AWB_DIV_A_M1_MASK                0xFFFF
#define STA_REG_AWB_DIV_A_M1_OFFSET              0xA0
#define STA_REG_AWB_DIV_B_M1_MASK                0xFFFF
#define STA_REG_AWB_DIV_B_M1_OFFSET              0xA2
#define STA_REG_AWB_DIV_C_M1_MASK                0xFFFF
#define STA_REG_AWB_DIV_C_M1_OFFSET              0xA4
#define STA_REG_AWB_DIV_D_M1_MASK                0xFFFF
#define STA_REG_AWB_DIV_D_M1_OFFSET              0xA6
#define STA_REG_AWB_DIV_E_M1_MASK                0xFFFF
#define STA_REG_AWB_DIV_E_M1_OFFSET              0xA8
#define STA_REG_AWB_DIV_F_M1_MASK                0xFFFF
#define STA_REG_AWB_DIV_F_M1_OFFSET              0xAA
#define STA_REG_AWB_STATIS_BASE_1_MASK           0x0FFF
#define STA_REG_AWB_STATIS_BASE_1_OFFSET         0x16
#define STA_REG_AWB_STATIS_BASE_MASK             0xFFFF
#define STA_REG_AWB_STATIS_BASE_OFFSET           0x14
#define STA_REG_HISTO_ACC_SFT_MASK               0x000F
#define STA_REG_HISTO_ACC_SFT_OFFSET             0xFC
#define STA_REG_HISTO_BLK_H_OFFSET_MASK          0x1FFF
#define STA_REG_HISTO_BLK_H_OFFSET_OFFSET        0xCA
#define STA_REG_HISTO_BLKNUM_X_M1_MASK           0x007F
#define STA_REG_HISTO_BLKNUM_X_M1_OFFSET         0xC6
#define STA_REG_HISTO_BLKNUM_Y_M1_MASK           0x007F
#define STA_REG_HISTO_BLKNUM_Y_M1_OFFSET         0xC8
#define STA_REG_HISTO_BLKSIZE_X_M1_MASK          0x07FF
#define STA_REG_HISTO_BLKSIZE_X_M1_OFFSET        0xC2
#define STA_REG_HISTO_BLKSIZE_Y_M1_MASK          0x07FF
#define STA_REG_HISTO_BLKSIZE_Y_M1_OFFSET        0xC4
#define STA_REG_HISTO_BLK_V_OFFSET_MASK          0x1FFF
#define STA_REG_HISTO_BLK_V_OFFSET_OFFSET        0xCC
#define STA_REG_HISTO_DIV_A_M1_MASK              0xFFFF
#define STA_REG_HISTO_DIV_A_M1_OFFSET            0xF0
#define STA_REG_HISTO_DIV_B_M1_MASK              0xFFFF
#define STA_REG_HISTO_DIV_B_M1_OFFSET            0xF2
#define STA_REG_HISTO_DIV_C_M1_MASK              0xFFFF
#define STA_REG_HISTO_DIV_C_M1_OFFSET            0xF4
#define STA_REG_HISTO_DIV_D_M1_MASK              0xFFFF
#define STA_REG_HISTO_DIV_D_M1_OFFSET            0xF6
#define STA_REG_HISTO_DIV_E_M1_MASK              0xFFFF
#define STA_REG_HISTO_DIV_E_M1_OFFSET            0xF8
#define STA_REG_HISTO_DIV_F_M1_MASK              0xFFFF
#define STA_REG_HISTO_DIV_F_M1_OFFSET            0xFA
#define STA_REG_HISTO_ROI_0_MODE_MASK            0x0001
#define STA_REG_HISTO_ROI_0_MODE_OFFSET          0xC0
#define STA_REG_HISTO_ROI_1_MODE_MASK            0x0010
#define STA_REG_HISTO_ROI_1_MODE_OFFSET          0xC0
#define STA_REG_HISTO_STATIS_BASE_1_MASK         0x0FFF
#define STA_REG_HISTO_STATIS_BASE_1_OFFSET       0x1A
#define STA_REG_HISTO_STATIS_BASE_MASK           0xFFFF
#define STA_REG_HISTO_STATIS_BASE_OFFSET         0x18
#define STA_REG_HISTO_STAWIN_X_OFFSET_0_MASK     0x007F
#define STA_REG_HISTO_STAWIN_X_OFFSET_0_OFFSET   0xD2
#define STA_REG_HISTO_STAWIN_X_OFFSET_1_MASK     0x007F
#define STA_REG_HISTO_STAWIN_X_OFFSET_1_OFFSET   0xDA
#define STA_REG_HISTO_STAWIN_X_SIZE_M1_0_MASK    0x007F
#define STA_REG_HISTO_STAWIN_X_SIZE_M1_0_OFFSET  0xD4
#define STA_REG_HISTO_STAWIN_X_SIZE_M1_1_MASK    0x007F
#define STA_REG_HISTO_STAWIN_X_SIZE_M1_1_OFFSET  0xDC
#define STA_REG_HISTO_STAWIN_Y_OFFSET_0_MASK     0x007F
#define STA_REG_HISTO_STAWIN_Y_OFFSET_0_OFFSET   0xD6
#define STA_REG_HISTO_STAWIN_Y_OFFSET_1_MASK     0x007F
#define STA_REG_HISTO_STAWIN_Y_OFFSET_1_OFFSET   0xDE
#define STA_REG_HISTO_STAWIN_Y_SIZE_M1_0_MASK    0x007F
#define STA_REG_HISTO_STAWIN_Y_SIZE_M1_0_OFFSET  0xD8
#define STA_REG_HISTO_STAWIN_Y_SIZE_M1_1_MASK    0x007F
#define STA_REG_HISTO_STAWIN_Y_SIZE_M1_1_OFFSET  0xE0
#define STA_REG_HISTO_WIN0_EN_MASK               0x0100
#define STA_REG_HISTO_WIN0_EN_OFFSET             0x04
#define STA_REG_HISTO_WIN1_EN_MASK               0x1000
#define STA_REG_HISTO_WIN1_EN_OFFSET             0x04
#define STA_REG_ISP_AE_IN_MODE_MASK              0x000F
#define STA_REG_ISP_AE_IN_MODE_OFFSET            0x06
#define STA_REG_ISP_AWB_IN_MODE_MASK             0x000F
#define STA_REG_ISP_AWB_IN_MODE_OFFSET           0x08
#define STA_REG_ISP_HISTO_IN_MODE_MASK           0x000F
#define STA_REG_ISP_HISTO_IN_MODE_OFFSET         0x0A
#define STA_REG_ISP_STATIS_AE_EN_MASK            0x0001
#define STA_REG_ISP_STATIS_AE_EN_OFFSET          0x04
#define STA_REG_ISP_STATIS_AWB_EN_MASK           0x0010
#define STA_REG_ISP_STATIS_AWB_EN_OFFSET         0x04
#define STA_REG_ISP_STATIS_P0_EN_MASK            0x0001
#define STA_REG_ISP_STATIS_P0_EN_OFFSET          0x00
#define STA_REG_ISP_STATIS_P1_EN_MASK            0x0010
#define STA_REG_ISP_STATIS_P1_EN_OFFSET          0x00
#define STA_REG_STATIS_P0_ONCE_TRIG_MASK         0x0001
#define STA_REG_STATIS_P0_ONCE_TRIG_OFFSET       0x02
#define WDR0_REG_DUMMY1_MASK                     0xFFFF
#define WDR0_REG_DUMMY1_OFFSET                   0xFE
#define WDR1_REG_WDR_FIR_MIU_ADDR_1_MASK         0x0FFF
#define WDR1_REG_WDR_FIR_MIU_ADDR_1_OFFSET       0xFE
#define WDR1_REG_WDR_FIR_MIU_ADDR_MASK           0xFFFF
#define WDR1_REG_WDR_FIR_MIU_ADDR_OFFSET         0xFC
#define WDR1_REG_WDR_FRAMEH_M1_LOCAL_MASK        0x1FFF
#define WDR1_REG_WDR_FRAMEH_M1_LOCAL_OFFSET      0x18
#define WDR1_REG_WDR_FRAMEW_M1_LOCAL_MASK        0x1FFF
#define WDR1_REG_WDR_FRAMEW_M1_LOCAL_OFFSET      0x16
#define WDR1_REG_WDR_MULTI_FRAME_EN_MASK         0x0020
#define WDR1_REG_WDR_MULTI_FRAME_EN_OFFSET       0x00
#define YUV_REG_CROP_EN_MASK                     0x0001
#define YUV_REG_CROP_EN_OFFSET                   0xA0
#define YUV_REG_CROP_HSIZE_M1_MASK               0x1FFF
#define YUV_REG_CROP_HSIZE_M1_OFFSET             0xA4
#define YUV_REG_CROP_H_ST_MASK                   0x1FFF
#define YUV_REG_CROP_H_ST_OFFSET                 0xA2
#define YUV_REG_CROP_TYPE_MASK                   0x0006
#define YUV_REG_CROP_TYPE_OFFSET                 0xA0
#define YUV_REG_CROP_VSIZE_M1_MASK               0x1FFF
#define YUV_REG_CROP_VSIZE_M1_OFFSET             0xA8
#define YUV_REG_CROP_V_ST_MASK                   0x1FFF
#define YUV_REG_CROP_V_ST_OFFSET                 0xA6
#define YUV_REG_YUVDMA420_SEL_MASK               0x0400
#define YUV_REG_YUVDMA420_SEL_OFFSET             0x20

int int_to_twos_complement(int in, int in_unsign, int in_bit, int out_bit)
{
    int out = in;
    int sign_mask = 1 << (out_bit - 1);
    int mask = sign_mask - 1;
    int unsign_mask;

    if (in_unsign == 1)
    {
        unsign_mask = 1 << (in_bit - 1);
        if (in > unsign_mask)
            out = unsign_mask - in;
    }

    if (out < 0)
    {
        out = out & mask;
        out = out + sign_mask;
    }

    return out;
}

int twos_complement_to_int(int in, int out_unsign, int in_bit, int out_bit)
{
    int out = in;
    int sign_mask = 1 << (out_bit - 1);
    int mask = sign_mask - 1;
    int unsign_mask;

    if (out & sign_mask)
    {
        out = out | ~mask;
    }

    if (out_unsign == 1)
    {
        unsign_mask = 1 << (in_bit - 1);
        if (out < 0)
            out = unsign_mask - out;
    }

    return out;
}

static volatile Mercury6_reg_isp_dma0 *ISP_WDMABase(ISP_HAL_HANDLE hnd, IspDmaId_e id)
{
    switch (id)
    {
    case ISP_DMA_PIPE0:
        return ISP_HND(hnd)->wdma0_cfg;
    case ISP_DMA_PIPE1:
        return ISP_HND(hnd)->wdma1_cfg;
    case ISP_DMA_PIPE2:
        return ISP_HND(hnd)->wdma2_cfg;
    case ISP_DMA_PIPE3:
        return ISP_HND(hnd)->wdma3_cfg;
    case ISP_DMA_PIPE4:
        return ISP_HND(hnd)->wdma4_cfg;
    case ISP_DMA_PIPE5:
        return ISP_HND(hnd)->wdma5_cfg;
    case ISP_DMA_PIPE6:
        return ISP_HND(hnd)->wdma6_cfg;
    case ISP_DMA_PIPE7:
        return ISP_HND(hnd)->wdma7_cfg;
    case ISP_DMA_PIPE8:
        return ISP_HND(hnd)->wdma8_cfg;
    case ISP_DMA_PIPE9:
        return ISP_HND(hnd)->wdma9_cfg;
    case ISP_DMA_PIPE10:
        return ISP_HND(hnd)->wdma10_cfg;
    case ISP_DMA_PIPE11:
        return ISP_HND(hnd)->wdma11_cfg;
    case ISP_DMA_PIPE12:
        return ISP_HND(hnd)->wdma12_cfg;
    case ISP_DMA_PIPE13:
        return ISP_HND(hnd)->wdma13_cfg;
    case ISP_DMA_PIPE14:
        return ISP_HND(hnd)->wdma14_cfg;
    case ISP_DMA_PIPE15:
        return ISP_HND(hnd)->wdma15_cfg;
    default:
        if (IspLogGetEn() & 0x1)
            CamOsPrintf("ISP_WDMA %d does not exist.\n", id);
        return NULL;
    }
}

static inline volatile Mercury6_reg_isp_dma1 *ISP_RDMABase(ISP_HAL_HANDLE hnd, IspDmaId_e id)
{
    switch (id)
    {
    case ISP_DMA_PIPE0:
        return ISP_HND(hnd)->rdma0_cfg;
    case ISP_DMA_PIPE1:
        return ISP_HND(hnd)->rdma1_cfg;
    default:
        if (IspLogGetEn() & 0x1)
            CamOsPrintf("ISP_RDMA %d does not exist.\n", id);
        return NULL;
    }
}

int ISP_RDMAEnable(ISP_HAL_HANDLE hnd, IspDmaId_e id, MS_BOOL enable)
{
    volatile Mercury6_reg_isp_dma1 *dma = ISP_RDMABase(hnd, id);

    ISP_REG_WM(dma, DMA1_REG_ISP_RDMA_EN, enable);

    return 0;
}

int ISP_RDMAisEnable(ISP_HAL_HANDLE hnd, IspDmaId_e id)
{
    volatile Mercury6_reg_isp_dma1 *dma = ISP_RDMABase(hnd, id);

    return dma->reg_isp_rdma_en;
}

int ISP_RDMAAuto(ISP_HAL_HANDLE hnd, IspDmaId_e id, MS_BOOL enable)
{
    volatile Mercury6_reg_isp_dma1 *dma = ISP_RDMABase(hnd, id);

    ISP_REG_WM(dma, DMA1_REG_ISP_RDMA_AUTO, enable);

    return 0;
}

int ISP_RDMASwTrig(ISP_HAL_HANDLE hnd, IspDmaId_e id)
{
    volatile Mercury6_reg_isp_dma1 *dma = ISP_RDMABase(hnd, id);

    ISP_REG_WM(dma, DMA1_REG_ISP_RDMA_TRIGGER, 1);

    return 0;
}

int ISP_RDMASetHighPri(ISP_HAL_HANDLE hnd, IspDmaId_e id, MS_BOOL enable)
{
    volatile Mercury6_reg_isp_dma1 *dma = ISP_RDMABase(hnd, id);

    ISP_REG_WM(dma, DMA1_REG_ISP_RDMA_RREQ_HPRI_SET, enable);

    return 0;
}

int ISP_RDMAReqThd(ISP_HAL_HANDLE hnd, IspDmaId_e id, int thd)
{
    volatile Mercury6_reg_isp_dma1 *dma = ISP_RDMABase(hnd, id);

    ISP_REG_WM(dma, DMA1_REG_ISP_RDMA_RREQ_THRD, (thd >= 0xFF) ? 0xFF : thd);

    return 0;
}

int ISP_RDMAReqHighPriThd(ISP_HAL_HANDLE hnd, IspDmaId_e id, int thd)
{
    volatile Mercury6_reg_isp_dma1 *dma = ISP_RDMABase(hnd, id);

    ISP_REG_WM(dma, DMA1_REG_ISP_RDMA_RREQ_HPRI, (thd >= 0xFF) ? 0xFF : thd);

    return 0;
}

int ISP_RDMAReqBustNum(ISP_HAL_HANDLE hnd, IspDmaId_e id, int num)
{
    volatile Mercury6_reg_isp_dma1 *dma = ISP_RDMABase(hnd, id);

    ISP_REG_WM(dma, DMA1_REG_ISP_RDMA_RREQ_MAX, (num >= 0xFF) ? 0xFF : num);

    return 0;
}

int ISP_RDMAReqBlank(ISP_HAL_HANDLE hnd, IspDmaId_e id, int blank)
{
    volatile Mercury6_reg_isp_dma1 *dma = ISP_RDMABase(hnd, id);

    ISP_REG_WM(dma, DMA1_REG_ISP_RDMA_TG_HBLK, (blank >= 0x3F) ? 0x3F : blank);

    return 0;
}

int ISP_RDMABaseAddr(ISP_HAL_HANDLE hnd, IspDmaId_e id, unsigned int addr)
{
    volatile Mercury6_reg_isp_dma1 *dma = ISP_RDMABase(hnd, id);

    if (addr & 0x80000000)
        return -1;

    ISP_REG_WM(dma, DMA1_REG_ISP_RDMA_BASE0, addr >> 4);
    ISP_REG_WM(dma, DMA1_REG_ISP_RDMA_BASE0_1, addr >> 20);

    return 0;
}

MS_BOOL ISP_RDMAisBusy(ISP_HAL_HANDLE hnd, IspDmaId_e id)
{
    volatile Mercury6_reg_isp_dma1 *dma = ISP_RDMABase(hnd, id);

    return dma->reg_isp_rdma_eof_read;
}

int ISP_RDMAReset(ISP_HAL_HANDLE hnd, IspDmaId_e id)
{
    volatile Mercury6_reg_isp_dma1 *dma = ISP_RDMABase(hnd, id);

    ISP_REG_WM(dma, DMA1_REG_ISP_RDMA_RREQ_RST, 1);

    ISP_REG_WM(ISP_HND(hnd)->isp0_cfg, ISP0_REG_ISP_SW_RDMA_RSTZ, 0);

    ISP_REG_WM(dma, DMA1_REG_ISP_RDMA_RREQ_RST, 0);

    ISP_REG_WM(ISP_HND(hnd)->isp0_cfg, ISP0_REG_ISP_SW_RDMA_RSTZ, 1);

    return 0;
}

int ISP_RDMADataPrecision(ISP_HAL_HANDLE hnd, IspDmaId_e id, ISP_DATAPRECISION prec)
{
    volatile Mercury6_reg_isp_dma1 *dma = ISP_RDMABase(hnd, id);
    u16 mode;

    switch (prec)
    {
    case ISP_DATAPRECISION_8:
    case ISP_DATAPRECISION_1T4P_8:
        mode = 0;
        break;
    case ISP_DATAPRECISION_10:
    case ISP_DATAPRECISION_1T4P_10:
        mode = 1;
        break;
    case ISP_DATAPRECISION_16:
    case ISP_DATAPRECISION_1T4P_16:
        mode = 2;
        break;
    case ISP_DATAPRECISION_12:
    case ISP_DATAPRECISION_1T4P_12:
        mode = 3;
        break;
    case ISP_DATAPRECISION_FBC_12:
        mode = 6;
        break;
    default:
        return -1;
    }

    ISP_REG_WM(dma, DMA1_REG_ISP_RDMA_MODE, mode);
    return 0;
}

int ISP_RDMASetPitch(ISP_HAL_HANDLE hnd, IspDmaId_e id, int width, int height, ISP_DATAPRECISION prec, u32 u32Pitch, u16 u16StartX)
{
    volatile Mercury6_reg_isp_dma1 *dma = ISP_RDMABase(hnd, id);
    ISP_DATAPRECISION isp_data_prec = prec;
    int _1tnp;
    u16 rdma_pitch;

    switch (isp_data_prec)
    {
    case ISP_DATAPRECISION_8:
    case ISP_DATAPRECISION_10:
    case ISP_DATAPRECISION_16:
    case ISP_DATAPRECISION_12:
        _1tnp = 1;
        break;
    case ISP_DATAPRECISION_FBC_12:
        _1tnp = 8;
        break;
    default:
        return -1;
    }

    rdma_pitch = u32Pitch >> 4;
    ISP_REG_WM(dma, DMA1_REG_ISP_RDMA_PITCH, rdma_pitch);

    ISP_RDMADataPrecision(hnd, id, prec);

    ISP_REG_WM(dma, DMA1_REG_ISP_RDMA_WIDTH_M1, ((width + _1tnp - 1) / _1tnp) - 1);
    ISP_REG_WM(dma, DMA1_REG_ISP_RDMA_HEIGHT_M1, height - 1);
    ISP_REG_WM(dma, DMA1_REG_ISP_RDMA_STARTX, u16StartX / _1tnp);

    return 0;
}

int ISP_WDMAisEnable(ISP_HAL_HANDLE hnd, IspDmaId_e id)
{
    volatile Mercury6_reg_isp_dma0 *dma = ISP_WDMABase(hnd, id);

    return dma->reg_isp_wdma_en;
}

int ISP_WDMAAuto(ISP_HAL_HANDLE hnd, IspDmaId_e id, MS_BOOL enable)
{
    volatile Mercury6_reg_isp_dma0 *dma = ISP_WDMABase(hnd, id);

    ISP_REG_WM(dma, DMA0_REG_ISP_WDMA_AUTO, enable);

    return 0;
}

int ISP_WDMAisAuto(ISP_HAL_HANDLE hnd, IspDmaId_e id)
{
    volatile Mercury6_reg_isp_dma0 *dma = ISP_WDMABase(hnd, id);

    return dma->reg_isp_wdma_auto;
}

int ISP_WDMASwTrig(ISP_HAL_HANDLE hnd, IspDmaId_e id)
{
    volatile Mercury6_reg_isp_dma0 *dma = ISP_WDMABase(hnd, id);

    ISP_REG_WM(dma, DMA0_REG_ISP_WDMA_TRIGGER_MODE, 1);
    ISP_REG_WM(dma, DMA0_REG_ISP_WDMA_TRIGGER, 1);

    return 0;
}

int ISP_WDMASetHighPri(ISP_HAL_HANDLE hnd, IspDmaId_e id, MS_BOOL enable)
{
    volatile Mercury6_reg_isp_dma0 *dma = ISP_WDMABase(hnd, id);

    ISP_REG_WM(dma, DMA0_REG_ISP_WDMA_WREQ_HPRI_SET, enable);

    return 0;
}

int ISP_WDMAReqThd(ISP_HAL_HANDLE hnd, IspDmaId_e id, int thd)
{
    volatile Mercury6_reg_isp_dma0 *dma = ISP_WDMABase(hnd, id);

    ISP_REG_WM(dma, DMA0_REG_ISP_WDMA_WREQ_THRD, (thd >= 0x7F) ? 0x7F : thd);

    return 0;
}

int ISP_WDMAReqHighPriThd(ISP_HAL_HANDLE hnd, IspDmaId_e id, int thd)
{
    volatile Mercury6_reg_isp_dma0 *dma = ISP_WDMABase(hnd, id);

    ISP_REG_WM(dma, DMA0_REG_ISP_WDMA_WREQ_HPRI, (thd >= 0x1F) ? 0x1F : thd);

    return 0;
}

int ISP_WDMAReqBustNum(ISP_HAL_HANDLE hnd, IspDmaId_e id, int num)
{
    volatile Mercury6_reg_isp_dma0 *dma = ISP_WDMABase(hnd, id);

    ISP_REG_WM(dma, DMA0_REG_ISP_WDMA_WREQ_MAX, (num >= 0xFF) ? 0xFF : num);

    return 0;
}

int ISP_WDMAAutoAlign(ISP_HAL_HANDLE hnd, IspDmaId_e id, MS_BOOL enable)
{
    volatile Mercury6_reg_isp_dma0 *dma = ISP_WDMABase(hnd, id);

    ISP_REG_WM(dma, DMA0_REG_ISP_WDMA_ALIGN_EN, enable);

    return 0;
}

int ISP_WDMACheckLBFull(ISP_HAL_HANDLE hnd, IspDmaId_e id, MS_BOOL *full)
{
    volatile Mercury6_reg_isp_dma0 *dma = ISP_WDMABase(hnd, id);

    *full = dma->reg_isp_wdma_lb_full_read;

    return 0;
}

int ISP_WDMAStatusClear(ISP_HAL_HANDLE hnd, IspDmaId_e id)
{
    volatile Mercury6_reg_isp_dma0 *dma = ISP_WDMABase(hnd, id);

    ISP_REG_WM(dma, DMA0_REG_ISP_WDMA_STATUS_CLR, 1);

    return 0;
}

int ISP_WDMABaseAddr(ISP_HAL_HANDLE hnd, IspDmaId_e id, unsigned int addr)
{
    volatile Mercury6_reg_isp_dma0 *dma = ISP_WDMABase(hnd, id);

    if (addr & 0x80000000)
        return -1;

    ISP_REG_WM(dma, DMA0_REG_ISP_WDMA_BASE0, addr >> 4);
    ISP_REG_WM(dma, DMA0_REG_ISP_WDMA_BASE0_1, addr >> 20);

    ISP_REG_WM(dma, DMA0_REG_ISP_WDMA_SKIP0, ((addr >> 4) == 0) ? 1 : 0);

    return 0;
}

MS_BOOL ISP_WDMAisBusy(ISP_HAL_HANDLE hnd, IspDmaId_e id)
{
    volatile Mercury6_reg_isp_dma0 *dma = ISP_WDMABase(hnd, id);

    return dma->reg_isp_wdma_eof_read;
}

int ISP_WDMADataPrecision(ISP_HAL_HANDLE hnd, IspDmaId_e id, ISP_DATAPRECISION prec)
{
    volatile Mercury6_reg_isp_dma0 *dma = ISP_WDMABase(hnd, id);
    u16 mode;

    switch (prec)
    {
    case ISP_DATAPRECISION_8:
        mode = 0;
        break;
    case ISP_DATAPRECISION_10:
        mode = 1;
        break;
    case ISP_DATAPRECISION_16:
        mode = 2;
        break;
    case ISP_DATAPRECISION_12:
        mode = 3;
        break;
    case ISP_DATAPRECISION_1T4P_8:
        mode = 4;
        break;
    case ISP_DATAPRECISION_1T4P_10:
        mode = 5;
        break;
    case ISP_DATAPRECISION_1T4P_16:
        mode = 6;
        break;
    case ISP_DATAPRECISION_1T4P_12:
        mode = 7;
        break;
    case ISP_DATAPRECISION_FBC_12:
        mode = 6;
        break;
    default:
        return -1;
    }

    ISP_REG_WM(dma, DMA0_REG_ISP_WDMA_MODE, mode);
    return 0;
}

int ISP_DMARingBufferEnable(ISP_HAL_HANDLE hnd, IspDmaId_e id, MS_BOOL enable)
{
    volatile Mercury6_reg_isp_dma1 *dma = ISP_RDMABase(hnd, id);

    ISP_REG_WM(dma, DMA1_REG_ISP_DMA_RING_BUF_EN, enable);

    return 0;
}

int ISP_DMARingBufferIsEnable(ISP_HAL_HANDLE hnd, IspDmaId_e id)
{
    volatile Mercury6_reg_isp_dma1 *dma = ISP_RDMABase(hnd, id);

    return dma->reg_isp_dma_ring_buf_en;
}

int ISP_DMASetRingBufferSize(ISP_HAL_HANDLE hnd, IspDmaId_e id, int size)
{
    volatile Mercury6_reg_isp_dma1 *dma = ISP_RDMABase(hnd, id);

    ISP_REG_WM(dma, DMA1_REG_ISP_DMA_RING_BUF_SZ, (size >= 0x1FFF) ? 0x1FFF : size);

    return 0;
}

int ISP_WDMASetPitch(ISP_HAL_HANDLE hnd, IspDmaId_e id, int width, int height, ISP_DATAPRECISION pitch)
{
    volatile Mercury6_reg_isp_dma0 *dma = ISP_WDMABase(hnd, id);
    ISP_DATAPRECISION isp_data_prec = pitch;
    int nomt, denomt, _1tnp;
    u16 wdma_pitch;

    switch (isp_data_prec)
    {
    case ISP_DATAPRECISION_16:
        nomt = 16;
        denomt = 128;
        wdma_pitch = ISP_WDMA_PITCH_CLAMP(((width + 7) * nomt) / denomt);
        _1tnp = 1;
        break;
    case ISP_DATAPRECISION_12:
        nomt = 12;
        denomt = 128;
        wdma_pitch = ISP_WDMA_PITCH_CLAMP((width * nomt) / denomt);
        _1tnp = 1;
        break;
    case ISP_DATAPRECISION_10:
        nomt = 10;
        denomt = 128;
        wdma_pitch = ISP_WDMA_PITCH_CLAMP((width * nomt) / denomt);
        _1tnp = 1;
        break;
    case ISP_DATAPRECISION_8:
        nomt = 8;
        denomt = 128;
        wdma_pitch = ISP_WDMA_PITCH_CLAMP(((width + 15) * nomt) / denomt);
        _1tnp = 1;
        break;
    case ISP_DATAPRECISION_1T4P_16:
        wdma_pitch = ISP_WDMA_PITCH_CLAMP((width + 7) / 8);
        _1tnp = 4;
        break;
    case ISP_DATAPRECISION_1T4P_12:
        wdma_pitch = ISP_WDMA_PITCH_CLAMP(((width + 31) / 32) * 3);
        _1tnp = 4;
        break;
    case ISP_DATAPRECISION_1T4P_10:
        wdma_pitch = ISP_WDMA_PITCH_CLAMP(((width + 63) / 64) * 5);
        _1tnp = 4;
        break;
    case ISP_DATAPRECISION_1T4P_8:
        wdma_pitch = ISP_WDMA_PITCH_CLAMP((width + 15) / 16);
        _1tnp = 4;
        break;
    case ISP_DATAPRECISION_FBC_12:
        _1tnp = 8;
        wdma_pitch = ISP_WDMA_PITCH_CLAMP((width + 15) / 16);
        break;
    default:
        return -1;
    }

    ISP_REG_WM(dma, DMA0_REG_ISP_WDMA_PITCH, wdma_pitch);

    ISP_WDMADataPrecision(hnd, id, pitch);

    ISP_REG_WM(dma, DMA0_REG_ISP_WDMA_WIDTH_M1, ((width + _1tnp - 1) / _1tnp) - 1);
    ISP_REG_WM(dma, DMA0_REG_ISP_WDMA_HEIGHT_M1, height - 1);
    ISP_REG_WM(dma, DMA0_REG_ISP_WDMA_HEIGHT_EN, 1);

    if (id < ISP_DMA_GENERAL)
    {
        dma = ISP_WDMABase(hnd, (id & ~0x3) + ISP_DMA_PIPE2);

        switch (id & 0x3)
        {
        case 0:
            ISP_REG_WM(dma, DMA0_REG_ISP_SW_W_FENCE0, width - 1);
            break;
        case 1:
            ISP_REG_WM(dma, DMA0_REG_ISP_SW_R_FENCE0, width - 1);
            break;
        case 2:
            ISP_REG_WM(dma, DMA0_REG_ISP_SW_W_FENCE1, width - 1);
            break;
        case 3:
            ISP_REG_WM(dma, DMA0_REG_ISP_SW_R_FENCE1, width - 1);
            break;
        }
    }

    return 0;
}

int ISP_WdmaReset(ISP_HAL_HANDLE hnd, IspDmaId_e id)
{
    volatile Mercury6_reg_isp_dma0 *dma = ISP_WDMABase(hnd, id);

    ISP_REG_WM(dma, DMA0_REG_ISP_WDMA_WREQ_RST, 1);

    if (id <= ISP_DMA_PIPE3)
        ISP_REG_WM(ISP_HND(hnd)->isp0_cfg, ISP0_REG_ISP_SW_WDMA_RSTZ, 0);
    else
        ISP_REG_WM(ISP_HND(hnd)->isp0_cfg, ISP0_REG_ISP_SW_WDMA1_RSTZ, 0);

    ISP_REG_WM(dma, DMA0_REG_ISP_WDMA_WREQ_RST, 0);

    if (id <= ISP_DMA_PIPE3)
        ISP_REG_WM(ISP_HND(hnd)->isp0_cfg, ISP0_REG_ISP_SW_WDMA_RSTZ, 1);
    else
        ISP_REG_WM(ISP_HND(hnd)->isp0_cfg, ISP0_REG_ISP_SW_WDMA1_RSTZ, 1);

    return 0;
}

int ISP_WDMASetLineCnt(ISP_HAL_HANDLE hnd, IspDmaId_e id, unsigned int iline_cnt)
{
    volatile Mercury6_reg_isp_dma0 *dma = ISP_WDMABase(hnd, id);

    ISP_REG_WM(dma, DMA0_REG_ISP_WDMA_IRQLINEX, (iline_cnt >= 0x1FFF) ? 0x1FFF : iline_cnt);

    return 0;
}

int ISP_WDMASetLineCnt2(ISP_HAL_HANDLE hnd, IspDmaId_e id, unsigned int iline_cnt)
{
    volatile Mercury6_reg_isp_dma0 *dma = ISP_WDMABase(hnd, id);

    ISP_REG_WM(dma, DMA0_REG_ISP_WDMA_IRQLINEX2, (iline_cnt >= 0x1FFF) ? 0x1FFF : iline_cnt);

    return 0;
}

int ISP_WDMASetDummyConfig(ISP_HAL_HANDLE hnd, IspDmaId_e id, unsigned int nValue)
{
    volatile Mercury6_reg_isp_dma0 *dma = ISP_WDMABase(hnd, id);

    ISP_REG_WM(dma, DMA0_REG_ISP_WDMA_DUMMY, (nValue >= 0xFFFF) ? 0xFFFF : nValue);

    return 0;
}

inline int ISP_DmaCompressEnable(ISP_HAL_HANDLE hnd, MS_BOOL enable)
{
    return 0;
}

int ISP_DmaFbcEnable(ISP_HAL_HANDLE hnd, IspDmaId_e id, MS_BOOL enable)
{
    switch (id)
    {
    case ISP_DMA_PIPE0:
        ISP_REG_WM(ISP_HND(hnd)->dma_fbc0_cfg, FBC_REG_FBC0_ENABLE, enable);
        break;
    case ISP_DMA_PIPE1:
        ISP_REG_WM(ISP_HND(hnd)->dma_fbc0_cfg, FBC_REG_FBC1_ENABLE, enable);
        break;
    case ISP_DMA_PIPE2:
        ISP_REG_WM(ISP_HND(hnd)->dma_fbc0_cfg, FBC_REG_FBC2_ENABLE, enable);
        break;
    case ISP_DMA_PIPE3:
        ISP_REG_WM(ISP_HND(hnd)->dma_fbc0_cfg, FBC_REG_FBC3_ENABLE, enable);
        break;
    case ISP_DMA_PIPE4:
        ISP_REG_WM(ISP_HND(hnd)->dma_fbc1_cfg, FBC_REG_FBC0_ENABLE, enable);
        break;
    case ISP_DMA_PIPE5:
        ISP_REG_WM(ISP_HND(hnd)->dma_fbc1_cfg, FBC_REG_FBC1_ENABLE, enable);
        break;
    case ISP_DMA_PIPE6:
        ISP_REG_WM(ISP_HND(hnd)->dma_fbc1_cfg, FBC_REG_FBC2_ENABLE, enable);
        break;
    case ISP_DMA_PIPE7:
        ISP_REG_WM(ISP_HND(hnd)->dma_fbc1_cfg, FBC_REG_FBC3_ENABLE, enable);
        break;
    case ISP_DMA_PIPE8:
        ISP_REG_WM(ISP_HND(hnd)->dma_fbc2_cfg, FBC_REG_FBC0_ENABLE, enable);
        break;
    case ISP_DMA_PIPE9:
        ISP_REG_WM(ISP_HND(hnd)->dma_fbc2_cfg, FBC_REG_FBC1_ENABLE, enable);
        break;
    case ISP_DMA_PIPE10:
        ISP_REG_WM(ISP_HND(hnd)->dma_fbc2_cfg, FBC_REG_FBC2_ENABLE, enable);
        break;
    case ISP_DMA_PIPE11:
        ISP_REG_WM(ISP_HND(hnd)->dma_fbc2_cfg, FBC_REG_FBC3_ENABLE, enable);
        break;
    case ISP_DMA_PIPE12:
        ISP_REG_WM(ISP_HND(hnd)->dma_fbc3_cfg, FBC_REG_FBC0_ENABLE, enable);
        break;
    case ISP_DMA_PIPE13:
        ISP_REG_WM(ISP_HND(hnd)->dma_fbc3_cfg, FBC_REG_FBC1_ENABLE, enable);
        break;
    case ISP_DMA_PIPE14:
        ISP_REG_WM(ISP_HND(hnd)->dma_fbc3_cfg, FBC_REG_FBC2_ENABLE, enable);
        break;
    case ISP_DMA_PIPE15:
        ISP_REG_WM(ISP_HND(hnd)->dma_fbc3_cfg, FBC_REG_FBC3_ENABLE, enable);
        break;
    default:
        return -1;
    }

    return 0;
}

inline int ISP_DmaFbdEnable(ISP_HAL_HANDLE hnd, IspDmaId_e id, MS_BOOL enable)
{
    switch (id)
    {
    case ISP_DMA_PIPE0:
        ISP_REG_WM(ISP_HND(hnd)->dma_fbc0_cfg, FBC_REG_FBD0_ENABLE, enable);
        break;
    case ISP_DMA_PIPE1:
        ISP_REG_WM(ISP_HND(hnd)->dma_fbc0_cfg, FBC_REG_FBD1_ENABLE, enable);
        break;
    default:
        return -1;
    }

    return 0;
}

int ISP_WdmaFifoConfig(ISP_HAL_HANDLE hnd, MS_BOOL bHdrRtMode)
{
    if (bHdrRtMode)
    {
        ISP_REG_WM(ISP_HND(hnd)->dma_fbc0_cfg, FBC_REG_CH0_WFF_START, 0);
        ISP_REG_WM(ISP_HND(hnd)->dma_fbc0_cfg, FBC_REG_CH1_WFF_START, 2);
        ISP_REG_WM(ISP_HND(hnd)->dma_fbc0_cfg, FBC_REG_CH2_WFF_START, 1);
        ISP_REG_WM(ISP_HND(hnd)->dma_fbc0_cfg, FBC_REG_CH3_WFF_START, 3);

        ISP_REG_WM(ISP_HND(hnd)->dma_fbc0_cfg, FBC_REG_CH0_WFF_SIZE, 0);
        ISP_REG_WM(ISP_HND(hnd)->dma_fbc0_cfg, FBC_REG_CH1_WFF_SIZE, 1);
        ISP_REG_WM(ISP_HND(hnd)->dma_fbc0_cfg, FBC_REG_CH2_WFF_SIZE, 0);
        ISP_REG_WM(ISP_HND(hnd)->dma_fbc0_cfg, FBC_REG_CH3_WFF_SIZE, 3);
    }
    else
    {
        ISP_REG_WM(ISP_HND(hnd)->dma_fbc0_cfg, FBC_REG_CH0_WFF_START, 0);
        ISP_REG_WM(ISP_HND(hnd)->dma_fbc0_cfg, FBC_REG_CH1_WFF_START, 1);
        ISP_REG_WM(ISP_HND(hnd)->dma_fbc0_cfg, FBC_REG_CH2_WFF_START, 2);
        ISP_REG_WM(ISP_HND(hnd)->dma_fbc0_cfg, FBC_REG_CH3_WFF_START, 3);

        ISP_REG_WM(ISP_HND(hnd)->dma_fbc0_cfg, FBC_REG_CH0_WFF_SIZE, bHdrRtMode);
        ISP_REG_WM(ISP_HND(hnd)->dma_fbc0_cfg, FBC_REG_CH1_WFF_SIZE, bHdrRtMode);
        ISP_REG_WM(ISP_HND(hnd)->dma_fbc0_cfg, FBC_REG_CH2_WFF_SIZE, bHdrRtMode);
        ISP_REG_WM(ISP_HND(hnd)->dma_fbc0_cfg, FBC_REG_CH3_WFF_SIZE, bHdrRtMode);
    }

    return 0;
}

int ISP_DmaFbcVsyncSelection(ISP_HAL_HANDLE hnd, IspWdmaFbcVsyncSelection eSelection)
{
    switch (eSelection)
    {
    case E_ISP_FBC_VSYNC_PIPE0:
        ISP_REG_WM(ISP_HND(hnd)->dma_fbc0_cfg, FBC_REG_FBC_VS_SEL, 0);
        ISP_REG_WM(ISP_HND(hnd)->dma_fbc1_cfg, FBC_REG_FBC_VS_SEL, 0);
        ISP_REG_WM(ISP_HND(hnd)->dma_fbc2_cfg, FBC_REG_FBC_VS_SEL, 0);
        ISP_REG_WM(ISP_HND(hnd)->dma_fbc3_cfg, FBC_REG_FBC_VS_SEL, 0);
        break;
    case E_ISP_FBC_VSYNC_PIPE1:
        ISP_REG_WM(ISP_HND(hnd)->dma_fbc0_cfg, FBC_REG_FBC_VS_SEL, 1);
        ISP_REG_WM(ISP_HND(hnd)->dma_fbc1_cfg, FBC_REG_FBC_VS_SEL, 1);
        ISP_REG_WM(ISP_HND(hnd)->dma_fbc2_cfg, FBC_REG_FBC_VS_SEL, 1);
        ISP_REG_WM(ISP_HND(hnd)->dma_fbc3_cfg, FBC_REG_FBC_VS_SEL, 1);
        break;
    case E_ISP_FBC_VSYNC_PIPE2:
        ISP_REG_WM(ISP_HND(hnd)->dma_fbc0_cfg, FBC_REG_FBC_VS_SEL, 2);
        ISP_REG_WM(ISP_HND(hnd)->dma_fbc1_cfg, FBC_REG_FBC_VS_SEL, 2);
        ISP_REG_WM(ISP_HND(hnd)->dma_fbc2_cfg, FBC_REG_FBC_VS_SEL, 2);
        ISP_REG_WM(ISP_HND(hnd)->dma_fbc3_cfg, FBC_REG_FBC_VS_SEL, 2);
        break;
    case E_ISP_FBC_VSYNC_RIU_CTRL:
        ISP_REG_WM(ISP_HND(hnd)->dma_fbc0_cfg, FBC_REG_FBC_VS_SEL, 3);
        ISP_REG_WM(ISP_HND(hnd)->dma_fbc1_cfg, FBC_REG_FBC_VS_SEL, 3);
        ISP_REG_WM(ISP_HND(hnd)->dma_fbc2_cfg, FBC_REG_FBC_VS_SEL, 3);
        ISP_REG_WM(ISP_HND(hnd)->dma_fbc3_cfg, FBC_REG_FBC_VS_SEL, 3);
        break;
    default:
        return -1;
    }

    return 0;
}

int ISP_DmaFbdFrameWidth(ISP_HAL_HANDLE hnd, IspDmaId_e id, int width)
{
    volatile Mercury6_reg_isp_dma1 *dma = ISP_RDMABase(hnd, id);

    ISP_REG_WM(dma, DMA1_REG_FBD_IMGW_M1, ((width - 1) >= 0xFFF) ? 0xFFF : (width - 1));

    return 0;
}

int ISP_DMA_DBF_Enable(ISP_HAL_HANDLE hnd, IspDmaId_e id, MS_BOOL bEn)
{
    volatile Mercury6_reg_isp_dma1 *dma;

    dma = ISP_RDMABase(hnd, ISP_DMA_PIPE0);
    ISP_REG_WM(dma, DMA1_REG_LOAD_REG, bEn ? 0 : 1);

    dma = ISP_RDMABase(hnd, ISP_DMA_PIPE1);
    ISP_REG_WM(dma, DMA1_REG_LOAD_REG, bEn ? 0 : 1);

    return 0;
}

unsigned int ISP_ExtWdmaGetId(void)
{
    return 7;
}

int ISP_IsExtWdam420(void)
{
    return (ISP_ExtWdmaGetId() == 7);
}

inline int ISP_IsExtWdam2(void)
{
    return 0;
}

MS_BOOL HalIsp_IsExtWdamEnable(ISP_HAL_HANDLE hnd)
{
    isp_hal_handle *handle = (isp_hal_handle *)hnd;

    return (handle->dma420_cfg->reg_v_cnt_y || handle->dma420_cfg->reg_dma_en);
}

u16 HalIsp_ExtWdmaGetLineCnt(ISP_HAL_HANDLE hnd)
{
    isp_hal_handle *handle = (isp_hal_handle *)hnd;

    return handle->dma420_cfg->reg_v_cnt_y;
}

inline int HalIsp_ExtWdmaEnable(ISP_HAL_HANDLE hnd, MS_BOOL bEnable, MS_BOOL bForceRiuEn)
{
    if (bForceRiuEn)
    {
        if (!bEnable)
            ISP_HND(hnd)->isp_yuv_cfg->reg_yuvdma420_sel = bEnable;
        ISP_HND(hnd)->dma420_cfg->reg_dma_en = bEnable ? 1 : 0;
    }
    else
    {
        if (!bEnable)
            ISP_REG_WM(ISP_HND(hnd)->isp_yuv_cfg, YUV_REG_YUVDMA420_SEL, bEnable);
        ISP_REG_WM(ISP_HND(hnd)->dma420_cfg, DMA420_REG_DMA_EN, bEnable ? 1 : 0);
    }

    return 0;
}

int HalIsp_ExtWdmaMiuConfig(ISP_HAL_HANDLE hnd, ISP_EXT_WDMA_ATTR tIspExtWdmaAttr)
{
    ISP_REG_WM(ISP_HND(hnd)->dma420_cfg, DMA420_REG_HP_CUT_IN_EN0, 0);
    ISP_REG_WM(ISP_HND(hnd)->dma420_cfg, DMA420_REG_HP_CUT_IN_EN1, 0);

    ISP_REG_WM(ISP_HND(hnd)->dma420_cfg, DMA420_REG_REQ_LEN_C, 0x34);
    ISP_REG_WM(ISP_HND(hnd)->dma420_cfg, DMA420_REG_REQ_TH_C, 0x34);
    ISP_REG_WM(ISP_HND(hnd)->dma420_cfg, DMA420_REG_REQ_TH, 0x34);
    ISP_REG_WM(ISP_HND(hnd)->dma420_cfg, DMA420_REG_REQ_LEN, 0x34);
    ISP_REG_WM(ISP_HND(hnd)->dma420_cfg, DMA420_REG_MAX_LENGTH_R0, 0x3C);
    ISP_REG_WM(ISP_HND(hnd)->dma420_cfg, DMA420_REG_MAX_LENGTH_R1, 0x3C);
    ISP_REG_WM(ISP_HND(hnd)->dma420_cfg, DMA420_REG_MAX_LENGTH_ALL, 0x7C);

    return 0;
}

void HalIsp_ExtWdmaGetDomainInfo(ISP_EXT_WDMA_ATTR tIspExtWdmaAttr, unsigned int *pnYUV_Mode)
{
    if (pnYUV_Mode == NULL)
        return;

    switch (tIspExtWdmaAttr.eExtWdmaFmtDomainMode)
    {
    default:
    case ISP_DOMAIN_YUV422_PACK:
        *pnYUV_Mode = 0x01;
        break;
    case ISP_DOMAIN_YUV422_SEMI_PLANNER:
        *pnYUV_Mode = 0x04;
        break;
    case ISP_DOMAIN_YUV_422_PLANNER:
        *pnYUV_Mode = 0x08;
        break;
    case ISP_DOMAIN_YUV420_SEMI_PLANNER:
        *pnYUV_Mode = 0x00;
        break;
    case ISP_DOMAIN_YUV_420_PLANNER:
        *pnYUV_Mode = 0x02;
        break;
    case ISP_DOMAIN_ARGB444_PACK:
        *pnYUV_Mode = 0x10;
        break;
    }
}

int HalIsp_ExtWdmaSetModeConfig(ISP_HAL_HANDLE hnd, ISP_EXT_WDMA_ATTR tIspExtWdmaAttr)
{
    unsigned int nYUV_Mode;

    HalIsp_ExtWdmaGetDomainInfo(tIspExtWdmaAttr, &nYUV_Mode);

    ISP_REG_WM(ISP_HND(hnd)->dma420_cfg, DMA420_REG_422_PACK, (nYUV_Mode >> 0) & 0x1);
    ISP_REG_WM(ISP_HND(hnd)->dma420_cfg, DMA420_REG_420_PLANER_MD, (nYUV_Mode >> 1) & 0x1);
    ISP_REG_WM(ISP_HND(hnd)->dma420_cfg, DMA420_REG_422_SEP, (nYUV_Mode >> 2) & 0x1);
    ISP_REG_WM(ISP_HND(hnd)->dma420_cfg, DMA420_REG_422_PLANER, (nYUV_Mode >> 3) & 0x1);
    ISP_REG_WM(ISP_HND(hnd)->dma420_cfg, DMA420_REG_444_PACK, (nYUV_Mode >> 4) & 0x1);

    return 0;
}

void HalIsp_ExtWdmaGetDomainSize(ISP_EXT_WDMA_ATTR tIspExtWdmaAttr, unsigned int *pnY_Size, unsigned int *pnC_Size, unsigned int *pnV_Size)
{
    if (pnY_Size == NULL || pnC_Size == NULL || pnV_Size == NULL)
        return;

    switch (tIspExtWdmaAttr.eExtWdmaFmtDomainMode)
    {
    default:
    case ISP_DOMAIN_YUV422_PACK:
        *pnY_Size = tIspExtWdmaAttr.width * tIspExtWdmaAttr.height * 2;
        *pnC_Size = 0;
        *pnV_Size = 0;
        break;
    case ISP_DOMAIN_YUV422_SEMI_PLANNER:
        *pnY_Size = tIspExtWdmaAttr.width * tIspExtWdmaAttr.height;
        *pnC_Size = tIspExtWdmaAttr.width * tIspExtWdmaAttr.height;
        *pnV_Size = 0;
        break;
    case ISP_DOMAIN_YUV_422_PLANNER:
        *pnY_Size = tIspExtWdmaAttr.width * tIspExtWdmaAttr.height;
        *pnC_Size = (tIspExtWdmaAttr.width * tIspExtWdmaAttr.height) >> 1;
        *pnV_Size = (tIspExtWdmaAttr.width * tIspExtWdmaAttr.height) >> 1;
        break;
    case ISP_DOMAIN_YUV420_SEMI_PLANNER:
        *pnY_Size = tIspExtWdmaAttr.width * tIspExtWdmaAttr.height;
        *pnC_Size = (tIspExtWdmaAttr.width * tIspExtWdmaAttr.height) >> 1;
        *pnV_Size = 0;
        break;
    case ISP_DOMAIN_YUV_420_PLANNER:
        *pnY_Size = tIspExtWdmaAttr.width * tIspExtWdmaAttr.height;
        *pnC_Size = (tIspExtWdmaAttr.width * tIspExtWdmaAttr.height) >> 2;
        *pnV_Size = (tIspExtWdmaAttr.width * tIspExtWdmaAttr.height) >> 2;
        break;
    case ISP_DOMAIN_ARGB444_PACK:
        *pnY_Size = tIspExtWdmaAttr.width * tIspExtWdmaAttr.height * 4;
        *pnC_Size = 0;
        *pnV_Size = 0;
        break;
    }
}

int HalIsp_ExtWdmaSetBaseAddr(ISP_HAL_HANDLE hnd, ISP_EXT_WDMA_ATTR tIspExtWdmaAttr)
{
    unsigned int nY_Size = 0;
    unsigned int nC_Size = 0;
    unsigned int nV_Size = 0;
    MS_U32 nIspExtBaseAddr;

    HalIsp_ExtWdmaGetDomainSize(tIspExtWdmaAttr, &nY_Size, &nC_Size, &nV_Size);

    nIspExtBaseAddr = tIspExtWdmaAttr.nExtWdmaMiuAddr[0];
    ISP_REG_WM(ISP_HND(hnd)->dma420_cfg, DMA420_REG_BASE_Y_ADR0, (nIspExtBaseAddr >> 3) & 0xFFFF);
    ISP_REG_WM(ISP_HND(hnd)->dma420_cfg, DMA420_REG_BASE_Y_ADR0_1, ((nIspExtBaseAddr >> 3) & 0x0FFFFFFF) >> 16);

    nIspExtBaseAddr = tIspExtWdmaAttr.nExtWdmaMiuAddr[1];
    ISP_REG_WM(ISP_HND(hnd)->dma420_cfg, DMA420_REG_BASE_C_ADR0, (nIspExtBaseAddr >> 3) & 0xFFFF);
    ISP_REG_WM(ISP_HND(hnd)->dma420_cfg, DMA420_REG_BASE_C_ADR0_1, ((nIspExtBaseAddr >> 3) & 0x0FFFFFFF) >> 16);

    nIspExtBaseAddr = tIspExtWdmaAttr.nExtWdmaMiuAddr[1] + nC_Size;
    ISP_REG_WM(ISP_HND(hnd)->dma420_cfg, DMA420_REG_BASE_V_ADR0, (nIspExtBaseAddr >> 3) & 0xFFFF);
    ISP_REG_WM(ISP_HND(hnd)->dma420_cfg, DMA420_REG_BASE_V_ADR0_1, ((nIspExtBaseAddr >> 3) & 0x0FFFFFFF) >> 16);

    ISP_REG_WM(ISP_HND(hnd)->dma420_cfg, DMA420_REG_IDX_MD, 0);

    return 0;
}

int HalIsp_ExtWdmaGetBaseAddr(ISP_HAL_HANDLE hnd, u32 *u32AddrY, u32 *u32AddrC, u32 *u32AddrV)
{
    isp_hal_handle *handle = (isp_hal_handle *)hnd;

    *u32AddrY = handle->dma420_cfg->reg_base_y_adr0;
    *u32AddrY = *u32AddrY + (handle->dma420_cfg->reg_base_y_adr0_1 << 16);
    *u32AddrY = *u32AddrY << 3;

    *u32AddrC = handle->dma420_cfg->reg_base_c_adr0;
    *u32AddrC = *u32AddrC + (handle->dma420_cfg->reg_base_c_adr0_1 << 16);
    *u32AddrC = *u32AddrC << 3;

    *u32AddrV = handle->dma420_cfg->reg_base_v_adr0;
    *u32AddrV = *u32AddrV + (handle->dma420_cfg->reg_base_v_adr0_1 << 16);
    *u32AddrV = *u32AddrV << 3;

    return 0;
}

int HalIsp_ExtWdmaSetSize(ISP_HAL_HANDLE hnd, ISP_EXT_WDMA_ATTR tIspExtWdmaAttr)
{
    switch (tIspExtWdmaAttr.eExtWdmaFmtDomainMode)
    {
    default:
    case ISP_DOMAIN_YUV422_PACK:
        ISP_REG_WM(ISP_HND(hnd)->dma420_cfg, DMA420_REG_LINEOFFSET_Y, tIspExtWdmaAttr.nExtWdmaMiuPitch[0] >> 1);
        ISP_REG_WM(ISP_HND(hnd)->dma420_cfg, DMA420_REG_LINEOFFSET_C, tIspExtWdmaAttr.nExtWdmaMiuPitch[1] >> 1);
        break;
    case ISP_DOMAIN_YUV422_SEMI_PLANNER:
    case ISP_DOMAIN_YUV_422_PLANNER:
    case ISP_DOMAIN_YUV420_SEMI_PLANNER:
    case ISP_DOMAIN_YUV_420_PLANNER:
        ISP_REG_WM(ISP_HND(hnd)->dma420_cfg, DMA420_REG_LINEOFFSET_Y, tIspExtWdmaAttr.nExtWdmaMiuPitch[0]);
        ISP_REG_WM(ISP_HND(hnd)->dma420_cfg, DMA420_REG_LINEOFFSET_C, tIspExtWdmaAttr.nExtWdmaMiuPitch[1]);
        break;
    case ISP_DOMAIN_ARGB444_PACK:
        break;
    }

    ISP_REG_WM(ISP_HND(hnd)->dma420_cfg, DMA420_REG_HSIZE, tIspExtWdmaAttr.width);
    ISP_REG_WM(ISP_HND(hnd)->dma420_cfg, DMA420_REG_VSIZE, tIspExtWdmaAttr.height);

    ISP_REG_WM(ISP_HND(hnd)->dma420_cfg, DMA420_REG_LF_EN, 1);

    ISP_REG_WM(ISP_HND(hnd)->dma420_cfg, DMA420_REG_MATCH_V1, 5);
    ISP_REG_WM(ISP_HND(hnd)->dma420_cfg, DMA420_REG_MATCH_V2, tIspExtWdmaAttr.height);

    return 0;
}

int HalIsp_ExtWdmaSetCrop(ISP_HAL_HANDLE hnd, ISP_EXT_WDMA_ATTR tIspExtWdmaAttr)
{
    if (tIspExtWdmaAttr.tExtWdmaCrop.x == 0 && tIspExtWdmaAttr.tExtWdmaCrop.y == 0 && tIspExtWdmaAttr.tExtWdmaCrop.width == 0 && tIspExtWdmaAttr.tExtWdmaCrop.height == 0)
    {
        ISP_REG_WM(ISP_HND(hnd)->isp_yuv_cfg, YUV_REG_CROP_EN, 0);
    }
    else
    {
        ISP_REG_WM(ISP_HND(hnd)->isp_yuv_cfg, YUV_REG_CROP_H_ST, tIspExtWdmaAttr.tExtWdmaCrop.x);
        ISP_REG_WM(ISP_HND(hnd)->isp_yuv_cfg, YUV_REG_CROP_HSIZE_M1, tIspExtWdmaAttr.tExtWdmaCrop.width - 1);
        ISP_REG_WM(ISP_HND(hnd)->isp_yuv_cfg, YUV_REG_CROP_V_ST, tIspExtWdmaAttr.tExtWdmaCrop.y);
        ISP_REG_WM(ISP_HND(hnd)->isp_yuv_cfg, YUV_REG_CROP_VSIZE_M1, tIspExtWdmaAttr.tExtWdmaCrop.height - 1);

        if (tIspExtWdmaAttr.bIsIsp1)
            ISP_REG_WM(ISP_HND(hnd)->isp_yuv_cfg, YUV_REG_CROP_TYPE, 1);
        else
            ISP_REG_WM(ISP_HND(hnd)->isp_yuv_cfg, YUV_REG_CROP_TYPE, 0);

        ISP_REG_WM(ISP_HND(hnd)->isp_yuv_cfg, YUV_REG_CROP_EN, tIspExtWdmaAttr.u16CropEn ? 1 : 0);
    }

    return 0;
}

int HalIsp_ExtWdmaActConfig(ISP_HAL_HANDLE hnd, ISP_EXT_WDMA_ATTR tIspExtWdmaAttr)
{
    if (tIspExtWdmaAttr.u16DmaEn)
    {
        HalIsp_ExtWdmaEnable(hnd, 0, 0);

        HalIsp_ExtWdmaSetBaseAddr(hnd, tIspExtWdmaAttr);
        HalIsp_ExtWdmaSetModeConfig(hnd, tIspExtWdmaAttr);
        HalIsp_ExtWdmaSetSize(hnd, tIspExtWdmaAttr);
        HalIsp_ExtWdmaSetCrop(hnd, tIspExtWdmaAttr);
        HalIsp_ExtWdmaMiuConfig(hnd, tIspExtWdmaAttr);

        if (tIspExtWdmaAttr.bIsIsp1)
            ISP_REG_WM(ISP_HND(hnd)->isp_yuv_cfg, YUV_REG_YUVDMA420_SEL, 1);
        else
            ISP_REG_WM(ISP_HND(hnd)->isp_yuv_cfg, YUV_REG_YUVDMA420_SEL, 0);
    }

    HalIsp_ExtWdmaEnable(hnd, tIspExtWdmaAttr.u16DmaEn ? 1 : 0, 0);

    return 0;
}

inline int ISP_SetISPCrop(ISP_HAL_HANDLE hnd, ISP_PIPE_e isp_pipe, ISP_CROP_WIN win)
{
    return 0;
}

inline int ISP_GetISPCrop(ISP_HAL_HANDLE hnd, ISP_PIPE_e isp_pipe, ISP_CROP_WIN *win)
{
    return 0;
}

int ISP_SetBayerScaler(ISP_HAL_HANDLE hnd, ISP_PIPE_e isp_pipe, IspBayerSclCfg_t *pBSCfg)
{
    return 0;
}

int ISP_SetWDMACrop(ISP_HAL_HANDLE hnd, ISP_PIPE_e isp_pipe, ISP_CROP_WIN win)
{
    return 0;
}

int ISP_GetWDMACrop(ISP_HAL_HANDLE hnd, ISP_PIPE_e isp_pipe, ISP_CROP_WIN *win)
{
    return 0;
}

int ISP_ConfigIspPipeSrcMux(ISP_HAL_HANDLE hnd, unsigned int nPipe, unsigned int nAffId, unsigned int nVcCh)
{
    if (nAffId >= 4)
        nAffId = 4;
    if (nVcCh >= 3)
        nVcCh = 3;

    switch (nPipe)
    {
    case 0:
        ISP_REG_WM(ISP_HND(hnd)->isp1_cfg, ISP1_REG_SRCP0_AFF_SEL, nAffId);
        ISP_REG_WM(ISP_HND(hnd)->isp1_cfg, ISP1_REG_SRCP0_VC_SEL, nVcCh);
        break;
    case 1:
        ISP_REG_WM(ISP_HND(hnd)->isp1_cfg, ISP1_REG_SRCP1_AFF_SEL, nAffId);
        ISP_REG_WM(ISP_HND(hnd)->isp1_cfg, ISP1_REG_SRCP1_VC_SEL, nVcCh);
        break;
    case 2:
        ISP_REG_WM(ISP_HND(hnd)->isp1_cfg, ISP1_REG_SRCP2_AFF_SEL, nAffId);
        ISP_REG_WM(ISP_HND(hnd)->isp1_cfg, ISP1_REG_SRCP2_VC_SEL, nVcCh);
        break;
    case 3:
        ISP_REG_WM(ISP_HND(hnd)->isp1_cfg, ISP1_REG_SRCP3_AFF_SEL, nAffId);
        ISP_REG_WM(ISP_HND(hnd)->isp1_cfg, ISP1_REG_SRCP3_VC_SEL, nVcCh);
        break;
    case 4:
        ISP_REG_WM(ISP_HND(hnd)->isp1_cfg, ISP1_REG_SRCP4_AFF_SEL, nAffId);
        ISP_REG_WM(ISP_HND(hnd)->isp1_cfg, ISP1_REG_SRCP4_VC_SEL, nVcCh);
        break;
    case 5:
        ISP_REG_WM(ISP_HND(hnd)->isp1_cfg, ISP1_REG_SRCP5_AFF_SEL, nAffId);
        ISP_REG_WM(ISP_HND(hnd)->isp1_cfg, ISP1_REG_SRCP5_VC_SEL, nVcCh);
        break;
    case 6:
        ISP_REG_WM(ISP_HND(hnd)->isp1_cfg, ISP1_REG_SRCP6_AFF_SEL, nAffId);
        ISP_REG_WM(ISP_HND(hnd)->isp1_cfg, ISP1_REG_SRCP6_VC_SEL, nVcCh);
        break;
    case 7:
        ISP_REG_WM(ISP_HND(hnd)->isp1_cfg, ISP1_REG_SRCP7_AFF_SEL, nAffId);
        ISP_REG_WM(ISP_HND(hnd)->isp1_cfg, ISP1_REG_SRCP7_VC_SEL, nVcCh);
        break;
    default:
        break;
    }

    return 0;
}

int ISP_ISPMasterEnable(ISP_HAL_HANDLE hnd, MS_BOOL enable)
{
    return 0;
}

inline int ISP_SenClkPol(ISP_HAL_HANDLE hnd, CLK_POL pol)
{
    return 0;
}

inline int ISP_SenPCLKDelay(ISP_HAL_HANDLE hnd, int delay)
{
    return 0;
}

int ISP_SenDataType(ISP_HAL_HANDLE hnd, ISP_PIPE_e isp_pipe, SEN_DATATYPE type)
{
    u16 nRgb = 0, nYc = 0;

    switch (type)
    {
    case SEN_DATATYPE_BAYER:
        nRgb = 1;
        break;
    case SEN_DATATYPE_YUV:
        nYc = 1;
        break;
    default:
        break;
    }

    if (isp_pipe == ISP_PIPE_0)
    {
        ISP_REG_WM(ISP_HND(hnd)->isp0_cfg, ISP0_REG_ISP_SENSOR_RGB_IN, nRgb);
        ISP_REG_WM(ISP_HND(hnd)->isp0_cfg, ISP0_REG_ISP_SENSOR_YC16BIT, nYc);
    }

    return 0;
}

int ISP_GetSenDataType(ISP_HAL_HANDLE hnd, ISP_PIPE_e isp_pipe, SEN_DATATYPE *type)
{
    if (ISP_HND(hnd)->isp0_cfg->reg_isp_sensor_rgb_in)
        *type = SEN_DATATYPE_BAYER;
    else
        *type = SEN_DATATYPE_YUV;

    return 0;
}

int ISP_SenDataPrecision(ISP_HAL_HANDLE hnd, IspDmaId_e eIspDmaId, ISP_DATAPRECISION fmt)
{
    int nVal;

    nVal = fmt & 0x3;

    switch (eIspDmaId)
    {
    case ISP_DMA_PIPE0:
        ISP_REG_WM(ISP_HND(hnd)->dma_fbc0_cfg, FBC_REG_ISP_SENSOR0_FORMAT, nVal);
        break;
    case ISP_DMA_PIPE1:
        ISP_REG_WM(ISP_HND(hnd)->dma_fbc0_cfg, FBC_REG_ISP_SENSOR1_FORMAT, nVal);
        break;
    case ISP_DMA_PIPE2:
        ISP_REG_WM(ISP_HND(hnd)->dma_fbc0_cfg, FBC_REG_ISP_SENSOR2_FORMAT, nVal);
        break;
    case ISP_DMA_PIPE3:
        ISP_REG_WM(ISP_HND(hnd)->dma_fbc0_cfg, FBC_REG_ISP_SENSOR3_FORMAT, nVal);
        break;
    case ISP_DMA_PIPE4:
        ISP_REG_WM(ISP_HND(hnd)->dma_fbc1_cfg, FBC_REG_ISP_SENSOR0_FORMAT, nVal);
        break;
    case ISP_DMA_PIPE5:
        ISP_REG_WM(ISP_HND(hnd)->dma_fbc1_cfg, FBC_REG_ISP_SENSOR1_FORMAT, nVal);
        break;
    case ISP_DMA_PIPE6:
        ISP_REG_WM(ISP_HND(hnd)->dma_fbc1_cfg, FBC_REG_ISP_SENSOR2_FORMAT, nVal);
        break;
    case ISP_DMA_PIPE7:
        ISP_REG_WM(ISP_HND(hnd)->dma_fbc1_cfg, FBC_REG_ISP_SENSOR3_FORMAT, nVal);
        break;
    case ISP_DMA_PIPE8:
        ISP_REG_WM(ISP_HND(hnd)->dma_fbc2_cfg, FBC_REG_ISP_SENSOR0_FORMAT, nVal);
        break;
    case ISP_DMA_PIPE9:
        ISP_REG_WM(ISP_HND(hnd)->dma_fbc2_cfg, FBC_REG_ISP_SENSOR1_FORMAT, nVal);
        break;
    case ISP_DMA_PIPE10:
        ISP_REG_WM(ISP_HND(hnd)->dma_fbc2_cfg, FBC_REG_ISP_SENSOR2_FORMAT, nVal);
        break;
    case ISP_DMA_PIPE11:
        ISP_REG_WM(ISP_HND(hnd)->dma_fbc2_cfg, FBC_REG_ISP_SENSOR3_FORMAT, nVal);
        break;
    case ISP_DMA_PIPE12:
        ISP_REG_WM(ISP_HND(hnd)->dma_fbc3_cfg, FBC_REG_ISP_SENSOR0_FORMAT, nVal);
        break;
    case ISP_DMA_PIPE13:
        ISP_REG_WM(ISP_HND(hnd)->dma_fbc3_cfg, FBC_REG_ISP_SENSOR1_FORMAT, nVal);
        break;
    case ISP_DMA_PIPE14:
        ISP_REG_WM(ISP_HND(hnd)->dma_fbc3_cfg, FBC_REG_ISP_SENSOR2_FORMAT, nVal);
        break;
    case ISP_DMA_PIPE15:
        ISP_REG_WM(ISP_HND(hnd)->dma_fbc3_cfg, FBC_REG_ISP_SENSOR3_FORMAT, nVal);
        break;
    default:
        break;
    }

    return 0;
}

int ISP_GetSenDataPrecision(ISP_HAL_HANDLE hnd, IspDmaId_e eIspDmaId, ISP_DATAPRECISION *fmt)
{
    switch (eIspDmaId)
    {
    case ISP_DMA_PIPE0:
        *fmt = ISP_HND(hnd)->dma_fbc0_cfg->reg_isp_sensor0_format;
        break;
    case ISP_DMA_PIPE1:
        *fmt = ISP_HND(hnd)->dma_fbc0_cfg->reg_isp_sensor1_format;
        break;
    case ISP_DMA_PIPE2:
        *fmt = ISP_HND(hnd)->dma_fbc0_cfg->reg_isp_sensor2_format;
        break;
    case ISP_DMA_PIPE3:
        *fmt = ISP_HND(hnd)->dma_fbc0_cfg->reg_isp_sensor3_format;
        break;
    case ISP_DMA_PIPE4:
        *fmt = ISP_HND(hnd)->dma_fbc1_cfg->reg_isp_sensor0_format;
        break;
    case ISP_DMA_PIPE5:
        *fmt = ISP_HND(hnd)->dma_fbc1_cfg->reg_isp_sensor1_format;
        break;
    case ISP_DMA_PIPE6:
        *fmt = ISP_HND(hnd)->dma_fbc1_cfg->reg_isp_sensor2_format;
        break;
    case ISP_DMA_PIPE7:
        *fmt = ISP_HND(hnd)->dma_fbc1_cfg->reg_isp_sensor3_format;
        break;
    case ISP_DMA_PIPE8:
        *fmt = ISP_HND(hnd)->dma_fbc2_cfg->reg_isp_sensor0_format;
        break;
    case ISP_DMA_PIPE9:
        *fmt = ISP_HND(hnd)->dma_fbc2_cfg->reg_isp_sensor1_format;
        break;
    case ISP_DMA_PIPE10:
        *fmt = ISP_HND(hnd)->dma_fbc2_cfg->reg_isp_sensor2_format;
        break;
    case ISP_DMA_PIPE11:
        *fmt = ISP_HND(hnd)->dma_fbc2_cfg->reg_isp_sensor3_format;
        break;
    case ISP_DMA_PIPE12:
        *fmt = ISP_HND(hnd)->dma_fbc3_cfg->reg_isp_sensor0_format;
        break;
    case ISP_DMA_PIPE13:
        *fmt = ISP_HND(hnd)->dma_fbc3_cfg->reg_isp_sensor1_format;
        break;
    case ISP_DMA_PIPE14:
        *fmt = ISP_HND(hnd)->dma_fbc3_cfg->reg_isp_sensor2_format;
        break;
    case ISP_DMA_PIPE15:
        *fmt = ISP_HND(hnd)->dma_fbc3_cfg->reg_isp_sensor3_format;
        break;
    default:
        break;
    }

    return 0;
}

int ISP_SenFmtConv(ISP_HAL_HANDLE hnd, SEN_FMT_CONV_MODE method)
{
    u8 mode;

    switch (method)
    {
    case SEN_8TO12_7074:
        mode = 0;
        break;
    case SEN_8TO12_7000:
        mode = 1;
        break;
    case SEN_8TO12_114118:
        mode = 2;
        break;
    case SEN_8TO12_11400:
        mode = 3;
        break;
    case SEN_10TO12_9098:
        mode = 0;
        break;
    case SEN_10TO12_9000:
        mode = 1;
        break;
    case SEN_10TO12_1121110:
        mode = 2;
        break;
    case SEN_10TO12_11200:
        mode = 3;
        break;
    default:
        return -1;
    }

    ISP_REG_WM(ISP_HND(hnd)->isp0_cfg, ISP0_REG_ISP_SENSOR_FORMAT_EXT_MODE, mode & 0x1);

    return 0;
}

int ISP_SenBayerFmt(ISP_HAL_HANDLE hnd, ISP_PIPE_e isp_pipe, SEN_BAYER bayer)
{
    isp_handle_t *handle = (isp_handle_t *)hnd;
    int nVal;

    switch (bayer)
    {
    case BAYER_RG:
        nVal = 0;
        break;
    case BAYER_GR:
        nVal = 1;
        break;
    case BAYER_BG:
        nVal = 3;
        break;
    case BAYER_GB:
        nVal = 2;
        break;
    default:
        return -1;
    }

    if (isp_pipe == ISP_PIPE_0)
        ISP_REG_WM(handle->isp0_cfg, ISP0_REG_ISP_SENSOR_ARRAY, nVal);

    return 0;
}

int ISP_SenRGBIRFmt(ISP_HAL_HANDLE hnd, SEN_RGBIR RGBIR_ID)
{
    isp_handle_t *handle = (isp_handle_t *)hnd;
    u16 nFmt;

    switch (RGBIR_ID)
    {
    case RGBIR_R0:
        nFmt = 0;
        break;
    case RGBIR_G0:
        nFmt = 1;
        break;
    case RGBIR_B0:
        nFmt = 2;
        break;
    case RGBIR_G1:
        nFmt = 3;
        break;
    case RGBIR_G2:
        nFmt = 4;
        break;
    case RGBIR_I0:
        nFmt = 5;
        break;
    case RGBIR_G3:
        nFmt = 6;
        break;
    case RGBIR_I1:
        nFmt = 7;
        break;
    default:
        return -1;
    }

    ISP_REG_WM(handle->isp0_cfg, ISP0_REG_ISP_RGBIR_FORMAT, nFmt);

    return 0;
}

int ISP_SenYCOrder(ISP_HAL_HANDLE hnd, ISP_PIPE_e isp_pipe, SEN_YC_ORDER order)
{
    int nVal;

    switch (order)
    {
    case SEN_YCODR_CY:
        nVal = 0;
        break;
    case SEN_YCODR_YC:
        nVal = 1;
        break;
    default:
        return -1;
    }

    if (isp_pipe == ISP_PIPE_0)
        ISP_REG_WM(ISP_HND(hnd)->isp0_cfg, ISP0_REG_ISP_SENSOR_YUV_ORDER, nVal);

    return 0;
}

int ISP_GetYuvPipeId(void)
{
    return 0;
}

int ISP_RMUXSrc(ISP_HAL_HANDLE hnd, ISP_PIPE_e isp_pipe, ISP_RMUX src)
{
    return 0;
}

int ISP_WMUXSrc(ISP_HAL_HANDLE hnd, ISP_PIPE_e isp_pipe, ISP_WMUX src)
{
    if (src == ISP_WMUX_RGBIR_IN)
        ISP_REG_WM(ISP_HND(hnd)->isp1_cfg, ISP1_REG_RGBIR_WDMA_EN, 1);
    else
        ISP_REG_WM(ISP_HND(hnd)->isp1_cfg, ISP1_REG_RGBIR_WDMA_EN, 0);

    return 0;
}

int ISP_RVFSrc(ISP_HAL_HANDLE hnd, SIF_RVF rvf)
{
    return 0;
}

int ISP_SensorBus(ISP_HAL_HANDLE hnd, SIF_BUS type)
{
    return 0;
}

inline int ISP_GetSensorBus(ISP_HAL_HANDLE hnd, SIF_BUS *type)
{
    return 0;
}

int ISP_HsyncPipeDelayYCmode(ISP_HAL_HANDLE hnd, int value)
{
    return 0;
}

int ISP_HsyncPipeDelayYCmodeMask(ISP_HAL_HANDLE hnd, int value)
{
    return 0;
}

int ISP_ICPASync(ISP_HAL_HANDLE hnd, ISP_PIPE_e eIsp_Pipe, MS_BOOL enable)
{
    if (eIsp_Pipe == ISP_PIPE_0)
        ISP_REG_WM(ISP_HND(hnd)->isp0_cfg, ISP0_REG_ISP_ICP_ACK_TIE1, enable);
    else if (eIsp_Pipe == ISP_PIPE_2)
        ISP_REG_WM(ISP_HND(hnd)->isp0_cfg, ISP0_REG_ISP1_ICP_ACK_TIE1, enable);

    return 0;
}

int ISP_IQEnable(ISP_HAL_HANDLE hnd, ISP_IQ_BLK blk, u8 enable)
{
    isp_handle_t *handle = (isp_handle_t *)hnd;

    switch (blk)
    {
    case IQ_OBC:
        ISP_REG_WM(handle->isp_gain0_cfg, GAIN0_REG_ISP_OBC0_EN, enable);
        ISP_REG_WM(handle->isp_gain1_cfg, GAIN1_REG_ISP_OBC1_EN, enable);
        break;
    case IQ_WBG0:
        ISP_REG_WM(handle->isp_gain0_cfg, GAIN0_REG_ISP_WBG0_EN, enable);
        ISP_REG_WM(handle->isp_gain1_cfg, GAIN1_REG_ISP_WBG1_EN, 0);
        break;
    case IQ_WBG:
    case IQ_WBG1:
        ISP_REG_WM(handle->isp_gain0_cfg, GAIN0_REG_ISP_WBG0_EN, 0);
        ISP_REG_WM(handle->isp_gain1_cfg, GAIN1_REG_ISP_WBG1_EN, enable);
        break;
    case IQ_LSC:
        ISP_REG_WM(handle->isp_lsc_cfg, LSC_REG_LSC_EN, enable);
        break;
    case IQ_CROSSTALK:
        break;
    case IQ_AEAWB_STATS:
        ISP_REG_WM(handle->isp_sta_cfg, STA_REG_ISP_STATIS_P0_EN, enable);
        ISP_REG_WM(handle->isp_sta_cfg, STA_REG_ISP_STATIS_P1_EN, enable);
        break;
    case IQ_DPC:
        ISP_REG_WM(handle->isp_dpc_cfg, DPC_REG_DPC_EN, enable);
        break;
    case IQ_SPIKE_NR:
        ISP_REG_WM(handle->isp_ct_spk_cfg, CT_SPK_REG_SPIKE_NR_EN, enable);
        break;
    case IQ_MEAN_FILTER:
        break;
    case IQ_NOISE_MASKING:
        break;
    case IQ_FALSECOLOR:
        break;
    case IQ_CFAi:
        break;
    case IQ_CFAi_NR:
        break;
    case IQ_AF_STATS:
        break;
    case IQ_CCM:
        ISP_REG_WM(handle->isp_pxl0_cfg, PXL0_REG_ISP_CC_CMC_EN, enable);
        break;
    case IQ_UVCM:
        ISP_REG_WM(handle->isp_pxl1_cfg, PXL1_REG_ISP_R2Y_CMC_EN, enable);
        break;
    case IQ_GAMMA16TO16:
        break;
    case IQ_ALSC:
        ISP_REG_WM(handle->isp_alsc_cfg, ALSC_REG_EN_ALSC, enable);
        break;
    default:
        return -1;
    }

    return 0;
}

inline int ISP_ClearAEAWBStats(ISP_HAL_HANDLE hnd)
{
    return 0;
}

int ISP_EnableISP(ISP_HAL_HANDLE hnd, ISP_PIPE_e isp_pipe, MS_BOOL enable)
{
    isp_hal_handle *handle = (isp_hal_handle *)hnd;

    switch (isp_pipe)
    {
    case ISP_PIPE_0:
        ISP_REG_WM(handle->isp0_cfg, ISP0_REG_EN_ISP, enable);
        break;
    case ISP_PIPE_1:
        ISP_REG_WM(handle->isp0_cfg, ISP0_REG_EN_ISP_P1, enable);
        break;
    case ISP_PIPE_2:
        if (!enable)
            ISP_REG_WM(handle->isp0_cfg, ISP0_REG_ISP1_ICP_ACK_TIE1, 1);
        break;
    default:
        return -1;
    }

    return 0;
}

int ISP_BypassISP(ISP_HAL_HANDLE hnd, MS_BOOL enable)
{
    if (IspLogGetEn() & 0x1)
        CamOsPrintf("%s is deprecated!\n", __FUNCTION__);

    return 0;
}

int ISP_SWReset(ISP_HAL_HANDLE hnd, ISP_PIPE_e isp_pipe, MS_BOOL enable)
{
    switch (isp_pipe)
    {
    case ISP_PIPE_0:
        ISP_REG_WM(ISP_HND(hnd)->isp0_cfg, ISP0_REG_ISP_SW_RSTZ, enable ? 0 : 1);
        break;
    case ISP_PIPE_1:
        ISP_REG_WM(ISP_HND(hnd)->isp0_cfg, ISP0_REG_ISP_SW_RSTZ, enable ? 0 : 1);
        break;
    case ISP_PIPE_2:
        ISP_REG_WM(ISP_HND(hnd)->isp0_cfg, ISP0_REG_ISP_SW_RSTZ, enable ? 0 : 1);
        break;
    default:
        break;
    }

    return 0;
}

inline int ISP_IrqResetSwIf(ISP_HAL_HANDLE hnd, ISP_PIPE_e isp_pipe, MS_BOOL enable)
{
    switch (isp_pipe)
    {
    case ISP_PIPE_0:
        ISP_REG_WM(ISP_HND(hnd)->isp0_cfg, ISP0_REG_ISP_SW_IF_P0_RSTZ, enable ? 0 : 1);
        break;
    case ISP_PIPE_1:
        ISP_REG_WM(ISP_HND(hnd)->isp0_cfg, ISP0_REG_ISP_SW_IF_P1_RSTZ, enable ? 0 : 1);
        break;
    case ISP_PIPE_2:
        ISP_REG_WM(ISP_HND(hnd)->isp0_cfg, ISP0_REG_ISP_SW_IF_P2_RSTZ, enable ? 0 : 1);
        break;
    default:
        break;
    }

    return 0;
}

void ISP_IrqResetIp(ISP_HAL_HANDLE hnd, u32 nResetIpFlag)
{
    isp_hal_handle *handle = (isp_hal_handle *)hnd;
    MS_BOOL bDblBufBackup;

    handle->isp0_cfg->reg_isp_sw_used10 = 0;

    if (nResetIpFlag & 0x1)
    {
        bDblBufBackup = handle->isp0_cfg->reg_load_reg;
        handle->isp0_cfg->reg_load_reg = 1;
        handle->dma420_cfg->reg_dma_en = 0;
        handle->isp0_cfg->reg_load_reg = bDblBufBackup;

        handle->isp0_cfg->reg_isp_sw_rstz = 0;
        handle->isp0_cfg->reg_isp_sw_if_p0_rstz = 0;
        handle->isp0_cfg->reg_isp_sw_rstz = 1;
        handle->isp0_cfg->reg_isp_sw_if_p0_rstz = 1;

        handle->isp1_cfg->reg_g1_cmdq_irq_force = 0x0002;

        handle->isp0_cfg->reg_g0_cmdq_irq_mask2 = 0x7FFF;
        handle->isp0_cfg->reg_g0_cmdq_irq_force2 = 0x8000;
    }

    if (nResetIpFlag & 0x2)
    {
        handle->isp0_cfg->reg_isp_sw_rstz = 0;
        handle->isp0_cfg->reg_isp_sw_if_p1_rstz = 0;
        handle->isp0_cfg->reg_isp_sw_rstz = 1;
        handle->isp0_cfg->reg_isp_sw_if_p1_rstz = 1;
    }

    if (nResetIpFlag & 0x4)
    {
        handle->isp0_cfg->reg_isp_sw_dnr0_rstz = 0;
        handle->isp0_cfg->reg_isp_sw_dnr0_rstz = 1;
    }

    if (nResetIpFlag & 0x8)
    {
        handle->isp0_cfg->reg_isp_sw_rot_rstz = 0;
        handle->isp0_cfg->reg_isp_sw_rot_rstz = 1;
    }

    if (nResetIpFlag & 0x10)
    {
        handle->isp0_cfg->reg_isp_sw_rdma_rstz = 0;
        handle->isp0_cfg->reg_isp_sw_wdma_rstz = 0;
        handle->isp0_cfg->reg_isp_sw_wdma1_rstz = 0;
        handle->isp0_cfg->reg_isp_sw_rdma_rstz = 1;
        handle->isp0_cfg->reg_isp_sw_wdma_rstz = 1;
        handle->isp0_cfg->reg_isp_sw_wdma1_rstz = 1;
    }

    if (nResetIpFlag & 0x20)
    {
        bDblBufBackup = handle->isp0_cfg->reg_load_reg;
        handle->isp0_cfg->reg_load_reg = 1;
        handle->dma420_cfg->reg_dma_en = 0;
        handle->isp0_cfg->reg_load_reg = bDblBufBackup;
    }

    if (nResetIpFlag & 0x80)
    {
        if ((nResetIpFlag & 0xF00) == 0)
        {
            while (handle->isp0_cfg->reg_irq_raw_status & 0x200)
                ;
            handle->isp0_cfg->reg_isp_sw_wdma_rstz = 0;
            handle->isp0_cfg->reg_isp_sw_wdma_rstz = 1;
        }
        else
        {
            u16 nTempWdmaGroup = 0;

            if (!(handle->isp1_cfg->reg_srcp0_aff_sel & 0x4) && (1 << (handle->isp1_cfg->reg_srcp0_aff_sel & 0x3)) == ((nResetIpFlag >> 8) & 0xF))
            {
                nTempWdmaGroup |= 0x1;
                if (handle->isp_yuv2bayer0_cfg->reg_yuv2bayer_en)
                {
                    handle->isp_xvr_cfg->reg_isp_xvr_enc_p0_rstz = 0;
                    handle->isp_xvr_cfg->reg_isp_xvr_enc_p0_rstz = 1;
                }
                if (handle->isp_xvr_cfg->reg_isp_xvr_disp_p0_rstz)
                {
                    nTempWdmaGroup |= 0x4;
                    handle->isp_xvr_cfg->reg_isp_xvr_disp_p0_rstz = 0;
                    handle->isp_xvr_cfg->reg_isp_xvr_disp_p0_rstz = 1;
                }
            }

            if (!(handle->isp1_cfg->reg_srcp1_aff_sel & 0x4) && (1 << (handle->isp1_cfg->reg_srcp1_aff_sel & 0x3)) == ((nResetIpFlag >> 8) & 0xF))
            {
                nTempWdmaGroup |= 0x1;
                if (handle->isp_yuv2bayer1_cfg->reg_yuv2bayer_en)
                {
                    handle->isp_xvr_cfg->reg_isp_xvr_enc_p1_rstz = 0;
                    handle->isp_xvr_cfg->reg_isp_xvr_enc_p1_rstz = 1;
                }
                if (handle->isp_xvr_cfg->reg_isp_xvr_disp_p1_rstz)
                {
                    nTempWdmaGroup |= 0x4;
                    handle->isp_xvr_cfg->reg_isp_xvr_disp_p1_rstz = 0;
                    handle->isp_xvr_cfg->reg_isp_xvr_disp_p1_rstz = 1;
                }
            }

            if (!(handle->isp1_cfg->reg_srcp2_aff_sel & 0x4) && (1 << (handle->isp1_cfg->reg_srcp2_aff_sel & 0x3)) == ((nResetIpFlag >> 8) & 0xF))
            {
                nTempWdmaGroup |= 0x1;
                if (handle->isp_yuv2bayer2_cfg->reg_yuv2bayer_en)
                {
                    handle->isp_xvr_cfg->reg_isp_xvr_enc_p2_rstz = 0;
                    handle->isp_xvr_cfg->reg_isp_xvr_enc_p2_rstz = 1;
                }
                if (handle->isp_xvr_cfg->reg_isp_xvr_disp_p2_rstz)
                {
                    nTempWdmaGroup |= 0x4;
                    handle->isp_xvr_cfg->reg_isp_xvr_disp_p2_rstz = 0;
                    handle->isp_xvr_cfg->reg_isp_xvr_disp_p2_rstz = 1;
                }
            }

            if (!(handle->isp1_cfg->reg_srcp3_aff_sel & 0x4) && (1 << (handle->isp1_cfg->reg_srcp3_aff_sel & 0x3)) == ((nResetIpFlag >> 8) & 0xF))
            {
                nTempWdmaGroup |= 0x1;
                if (handle->isp_yuv2bayer3_cfg->reg_yuv2bayer_en)
                {
                    handle->isp_xvr_cfg->reg_isp_xvr_enc_p3_rstz = 0;
                    handle->isp_xvr_cfg->reg_isp_xvr_enc_p3_rstz = 1;
                }
                if (handle->isp_xvr_cfg->reg_isp_xvr_disp_p3_rstz)
                {
                    nTempWdmaGroup |= 0x4;
                    handle->isp_xvr_cfg->reg_isp_xvr_disp_p3_rstz = 0;
                    handle->isp_xvr_cfg->reg_isp_xvr_disp_p3_rstz = 1;
                }
            }

            if (!(handle->isp1_cfg->reg_srcp4_aff_sel & 0x4) && (1 << (handle->isp1_cfg->reg_srcp4_aff_sel & 0x3)) == ((nResetIpFlag >> 8) & 0xF))
            {
                nTempWdmaGroup |= 0x2;
                if (handle->isp_yuv2bayer4_cfg->reg_yuv2bayer_en)
                {
                    handle->isp_xvr_cfg->reg_isp_xvr_enc_p4_rstz = 0;
                    handle->isp_xvr_cfg->reg_isp_xvr_enc_p4_rstz = 1;
                }
                if (handle->isp_xvr_cfg->reg_isp_xvr_disp_p4_rstz)
                {
                    nTempWdmaGroup |= 0x8;
                    handle->isp_xvr_cfg->reg_isp_xvr_disp_p4_rstz = 0;
                    handle->isp_xvr_cfg->reg_isp_xvr_disp_p4_rstz = 1;
                }
            }

            if (!(handle->isp1_cfg->reg_srcp5_aff_sel & 0x4) && (1 << (handle->isp1_cfg->reg_srcp5_aff_sel & 0x3)) == ((nResetIpFlag >> 8) & 0xF))
            {
                nTempWdmaGroup |= 0x2;
                if (handle->isp_yuv2bayer5_cfg->reg_yuv2bayer_en)
                {
                    handle->isp_xvr_cfg->reg_isp_xvr_enc_p5_rstz = 0;
                    handle->isp_xvr_cfg->reg_isp_xvr_enc_p5_rstz = 1;
                }
                if (handle->isp_xvr_cfg->reg_isp_xvr_disp_p5_rstz)
                {
                    nTempWdmaGroup |= 0x8;
                    handle->isp_xvr_cfg->reg_isp_xvr_disp_p5_rstz = 0;
                    handle->isp_xvr_cfg->reg_isp_xvr_disp_p5_rstz = 1;
                }
            }

            if (!(handle->isp1_cfg->reg_srcp6_aff_sel & 0x4) && (1 << (handle->isp1_cfg->reg_srcp6_aff_sel & 0x3)) == ((nResetIpFlag >> 8) & 0xF))
            {
                nTempWdmaGroup |= 0x2;
                if (handle->isp_yuv2bayer6_cfg->reg_yuv2bayer_en)
                {
                    handle->isp_xvr_cfg->reg_isp_xvr_enc_p6_rstz = 0;
                    handle->isp_xvr_cfg->reg_isp_xvr_enc_p6_rstz = 1;
                }
                if (handle->isp_xvr_cfg->reg_isp_xvr_disp_p6_rstz)
                {
                    nTempWdmaGroup |= 0x8;
                    handle->isp_xvr_cfg->reg_isp_xvr_disp_p6_rstz = 0;
                    handle->isp_xvr_cfg->reg_isp_xvr_disp_p6_rstz = 1;
                }
            }

            if (!(handle->isp1_cfg->reg_srcp7_aff_sel & 0x4) && (1 << (handle->isp1_cfg->reg_srcp7_aff_sel & 0x3)) == ((nResetIpFlag >> 8) & 0xF))
            {
                nTempWdmaGroup |= 0x2;
                if (handle->isp_yuv2bayer7_cfg->reg_yuv2bayer_en)
                {
                    handle->isp_xvr_cfg->reg_isp_xvr_enc_p7_rstz = 0;
                    handle->isp_xvr_cfg->reg_isp_xvr_enc_p7_rstz = 1;
                }
                if (handle->isp_xvr_cfg->reg_isp_xvr_disp_p7_rstz)
                {
                    nTempWdmaGroup |= 0x8;
                    handle->isp_xvr_cfg->reg_isp_xvr_disp_p7_rstz = 0;
                    handle->isp_xvr_cfg->reg_isp_xvr_disp_p7_rstz = 1;
                }
            }

            if (CamOsChipRevision() == 1)
            {
                if (nTempWdmaGroup & 0x1)
                    nTempWdmaGroup = 0xF;
            }

            if (nTempWdmaGroup & 0x1)
            {
                while (handle->isp0_cfg->reg_irq_raw_status & 0x200)
                    ;
                handle->isp0_cfg->reg_isp_sw_wdma_rstz = 0;
                handle->isp0_cfg->reg_isp_sw_wdma_rstz = 1;

                handle->isp0_cfg->reg_isp_sw_used10 = 0x5A5A;

                CamOsPrintf("\n~rw0~");
            }

            if (nTempWdmaGroup & 0x2)
            {
                handle->isp0_cfg->reg_isp_sw_wdma1_rstz = 0;
                handle->isp0_cfg->reg_isp_sw_wdma1_rstz = 1;

                handle->isp0_cfg->reg_isp_sw_used10 = 0x5A5A;

                CamOsPrintf("\n~rw1~");
            }

            if (nTempWdmaGroup & 0x4)
            {
                handle->isp0_cfg->reg_isp_sw_wdma2_rstz = 0;
                handle->isp0_cfg->reg_isp_sw_wdma2_rstz = 1;

                handle->isp0_cfg->reg_isp_sw_used10 = 0x5A5A;

                CamOsPrintf("\n~rw2~");
            }

            if (nTempWdmaGroup & 0x8)
            {
                handle->isp0_cfg->reg_isp_sw_wdma3_rstz = 0;
                handle->isp0_cfg->reg_isp_sw_wdma3_rstz = 1;

                handle->isp0_cfg->reg_isp_sw_used10 = 0x5A5A;

                CamOsPrintf("\n~rw3~");
            }
        }
    }

    if (nResetIpFlag & 0x100)
    {
        handle->isp0_cfg->reg_isp_sw_aff0_rstz = 0;
        handle->isp0_cfg->reg_isp_sw_aff0_rstz = 1;
        handle->isp0_cfg->reg_clr_afifo0_maxvalid = 1;
    }

    if (nResetIpFlag & 0x200)
    {
        handle->isp0_cfg->reg_isp_sw_aff1_rstz = 0;
        handle->isp0_cfg->reg_isp_sw_aff1_rstz = 1;
        handle->isp0_cfg->reg_clr_afifo1_maxvalid = 1;
    }

    if (nResetIpFlag & 0x400)
    {
        handle->isp0_cfg->reg_isp_sw_if_p2_rstz = 0;
        handle->isp0_cfg->reg_isp_sw_aff2_rstz = 0;
        handle->isp0_cfg->reg_isp_sw_if_p2_rstz = 1;
        handle->isp0_cfg->reg_isp_sw_aff2_rstz = 1;
        handle->isp0_cfg->reg_clr_afifo2_maxvalid = 1;
    }

    if (nResetIpFlag & 0x800)
    {
        handle->isp0_cfg->reg_isp_sw_aff3_rstz = 0;
        handle->isp0_cfg->reg_isp_sw_aff3_rstz = 1;
        handle->isp0_cfg->reg_clr_afifo3_maxvalid = 1;
    }

    handle->isp0_cfg->reg_isp_sw_used10 = 0x5A5A;

    CamOsPrintf("\n[rt]0x%x-", nResetIpFlag);
}

int ISP_AFIFOSWReset(ISP_HAL_HANDLE hnd, MS_BOOL enable)
{
    return 0;
}

int ISP_WdmaSwReset(ISP_HAL_HANDLE hnd, MS_BOOL enable)
{
    ISP_REG_WM(ISP_HND(hnd)->isp0_cfg, ISP0_REG_ISP_SW_WDMA_RSTZ, enable ? 0 : 1);
    ISP_REG_WM(ISP_HND(hnd)->isp0_cfg, ISP0_REG_ISP_SW_WDMA1_RSTZ, enable ? 0 : 1);

    return 0;
}

int ISP_RdmaSwReset(ISP_HAL_HANDLE hnd, MS_BOOL enable)
{
    ISP_REG_WM(ISP_HND(hnd)->isp0_cfg, ISP0_REG_ISP_SW_RDMA_RSTZ, enable ? 0 : 1);

    return 0;
}

int ISP_Dma420SwReset(ISP_HAL_HANDLE hnd, MS_BOOL enable)
{
    ISP_REG_WM(ISP_HND(hnd)->isp0_cfg, ISP0_REG_ISP_SW_420DMA_RSTZ, enable ? 0 : 1);
    return 0;
}

int ISP_MloadSwReset(ISP_HAL_HANDLE hnd, MS_BOOL enable)
{
    ISP_REG_WM(ISP_HND(hnd)->isp0_cfg, ISP0_REG_MASK_MLOAD_MIF_RST, enable ? 0 : 1);
    return 0;
}

int ISP_RiuSwReset(ISP_HAL_HANDLE hnd, MS_BOOL enable)
{
    ISP_REG_WM(ISP_HND(hnd)->isp0_cfg, ISP0_REG_ISP_SW_RIU_RSTZ, enable ? 0 : 1);
    return 0;
}

int ISP_RotationSWReset(ISP_HAL_HANDLE hnd, MS_BOOL enable)
{
    ISP_REG_WM(ISP_HND(hnd)->isp0_cfg, ISP0_REG_ISP_SW_ROT_RSTZ, enable ? 0 : 1);
    return 0;
}

int ISP_EnableDblBuf(ISP_HAL_HANDLE hnd, ISP_PIPE_e isp_pipe, MS_BOOL enable)
{
    if (enable)
    {
        ISP_REG_WM(ISP_HND(hnd)->isp0_cfg, ISP0_REG_LOAD_REG, 0);
        ISP_REG_WM(ISP_HND(hnd)->isp0_cfg, ISP0_REG_DB_BATCH_MODE, 0);
    }
    else
    {
        ISP_REG_WM(ISP_HND(hnd)->isp0_cfg, ISP0_REG_LOAD_REG, 1);
        ISP_REG_WM(ISP_HND(hnd)->isp0_cfg, ISP0_REG_DB_BATCH_MODE, enable);
    }

    return 0;
}

int ISP_TriggerDblBuf(ISP_HAL_HANDLE hnd, ISP_PIPE_e isp_pipe)
{
    ISP_REG_WM(ISP_HND(hnd)->isp0_cfg, ISP0_REG_DB_BATCH_DONE, 1);

    return 0;
}

inline int ISP_3DSensorReset(ISP_HAL_HANDLE hnd, int idx, MS_BOOL reset)
{
    return 0;
}

int ISP_3DSensorPowerOff(ISP_HAL_HANDLE hnd, int idx, MS_BOOL powerdn)
{
    return 0;
}

int ISP_InputEnable(ISP_HAL_HANDLE hnd, MS_BOOL en)
{
    return 0;
}

int ISP_Isp2SclEnable(ISP_HAL_HANDLE hnd, MS_BOOL enable)
{
    ISP_REG_WM(ISP_HND(hnd)->isp0_cfg, ISP0_REG_ISP2SC_EN, enable ? 1 : 0);

    ISP_REG_WM(ISP_HND(hnd)->isp0_cfg, ISP0_REG_ISP12SC_EN, enable ? 1 : 0);

    return 0;
}

int ISP_BayerTopClkEnable(ISP_HAL_HANDLE hnd, MS_BOOL enable)
{
    ISP_REG_WM(ISP_HND(hnd)->isp0_cfg, ISP0_REG_ISP_BAY_CLK_EN, enable ? 1 : 0);

    return 0;
}

int ISP_PixelTopClkEnable(ISP_HAL_HANDLE hnd, MS_BOOL enable)
{
    ISP_REG_WM(ISP_HND(hnd)->isp0_cfg, ISP0_REG_ISP_PXL_CLK_EN, enable ? 1 : 0);

    return 0;
}

int ISP_DpcClkEnable(ISP_HAL_HANDLE hnd, MS_BOOL enable)
{
    ISP_REG_WM(ISP_HND(hnd)->isp0_cfg, ISP0_REG_ISP_DPC_CLK_EN, enable ? 1 : 0);

    return 0;
}

int ISP_WdrClkEnable(ISP_HAL_HANDLE hnd, MS_BOOL enable)
{
    ISP_REG_WM(ISP_HND(hnd)->isp0_cfg, ISP0_REG_ISP_WDR_CLK_EN, enable ? 1 : 0);

    return 0;
}

inline int ISP_InterfaceClkEnable(ISP_HAL_HANDLE hnd, ISP_PIPE_e isp_pipe, MS_BOOL enable)
{
    isp_hal_handle *handle = (isp_hal_handle *)hnd;

    switch (isp_pipe)
    {
    case ISP_PIPE_0:
        ISP_REG_WM(handle->isp0_cfg, ISP0_REG_ISP_IF_P0_CLK_EN, enable ? 1 : 0);
        break;
    case ISP_PIPE_1:
        ISP_REG_WM(handle->isp0_cfg, ISP0_REG_ISP_IF_P1_CLK_EN, enable ? 1 : 0);
        break;
    case ISP_PIPE_2:
        ISP_REG_WM(handle->isp0_cfg, ISP0_REG_ISP_IF_P2_CLK_EN, enable ? 1 : 0);
        break;
    default:
        return -1;
    }

    return 0;
}

int ISP_AE_SetIntBlockRowNum(ISP_HAL_HANDLE hnd, volatile u32 u4Num)
{
    ISP_REG_WM(ISP_HND(hnd)->isp_sta_cfg, STA_REG_AE_INT_ROW_NUM, (u4Num > 31) ? 31 : u4Num);

    return 0;
}

int ISP_AE_SetSubWinCfg(ISP_HAL_HANDLE hnd, ISP_AE_SUBWIN_IDX idx, ISP_AE_SUBWIN win)
{
    return 0;
}

int ISP_AE_SetDgain(ISP_HAL_HANDLE hnd, int enable0, int dgain0, int enable1, int dgain1)
{
    ISP_REG_WM(ISP_HND(hnd)->isp_gain0_cfg, GAIN0_REG_ISP_AE0_EN, enable1 ? 1 : 0);
    ISP_REG_WM(ISP_HND(hnd)->isp_gain0_cfg, GAIN0_REG_ISP_AE0_GAIN, dgain1 & 0xFFFF);
    ISP_REG_WM(ISP_HND(hnd)->isp_gain0_cfg, GAIN0_REG_ISP_AE0_GAIN_1, (dgain1 >> 16) & 0x3);

    return 0;
}

int ISP_AE_SetDgain_P1(ISP_HAL_HANDLE hnd, int enable, int dgain)
{
    ISP_REG_WM(ISP_HND(hnd)->isp_gain1_cfg, GAIN1_REG_ISP_AE1_EN, enable ? 1 : 0);
    ISP_REG_WM(ISP_HND(hnd)->isp_gain1_cfg, GAIN1_REG_ISP_AE1_GAIN, dgain & 0xFFFF);
    ISP_REG_WM(ISP_HND(hnd)->isp_gain1_cfg, GAIN1_REG_ISP_AE1_GAIN_1, (dgain >> 16) & 0x3);

    return 0;
}

int ISP_AE_SetDgain_Post(ISP_HAL_HANDLE hnd, int enable, int dgain)
{
    ISP_REG_WM(ISP_HND(hnd)->isp_gain0_cfg, GAIN0_REG_ISP_AE_EN, enable ? 1 : 0);
    ISP_REG_WM(ISP_HND(hnd)->isp_gain0_cfg, GAIN0_REG_ISP_AE_GAIN, dgain & 0xFFFF);
    ISP_REG_WM(ISP_HND(hnd)->isp_gain0_cfg, GAIN0_REG_ISP_AE_GAIN_1, (dgain >> 16) & 0x3);

    return 0;
}

int ISP_AE_StatsEnable(ISP_HAL_HANDLE hnd, MS_BOOL enable)
{
    ISP_REG_WM(ISP_HND(hnd)->isp_sta_cfg, STA_REG_ISP_STATIS_AE_EN, enable);

    return 0;
}

inline int ISP_AE_SourceSelect(ISP_HAL_HANDLE hnd, volatile ISP_AE_SOURCE_SELECT eSource)
{
    isp_hal_handle *handle = (isp_hal_handle *)hnd;

    if (eSource < AE_SOURCE_FROM_P0_OBC_BF_HDR || eSource > AE_SOURCE_FROM_P1_WBG_BF_HDR)
    {
        ISP_HAL_LINE_ERR(2548);
        return -1;
    }

    ISP_REG_WM(handle->isp_sta_cfg, STA_REG_ISP_AE_IN_MODE, eSource);

    return 0;
}

int ISP_AE_SetWin(ISP_HAL_HANDLE hnd, ISP_AE_WIN win)
{
    isp_hal_handle *handle = (isp_hal_handle *)hnd;
    u32 GbR;
    u32 GbG;
    u32 GbB;
    u32 BR;
    u32 BB;
    u32 BG;

    GbR = ((win.u2BlkSize_x + 1) >> 1) * (win.u2BlkSize_y >> 1);
    GbB = ((win.u2BlkSize_y + 1) >> 1) * (win.u2BlkSize_x >> 1);
    GbG = win.u2BlkSize_x * win.u2BlkSize_y - (GbR + GbB);

    BR = (win.u2BlkSize_x >> 1) * (win.u2BlkSize_y >> 1);
    BB = ((win.u2BlkSize_x + 1) >> 1) * ((win.u2BlkSize_y + 1) >> 1);
    BG = win.u2BlkSize_x * win.u2BlkSize_y - BR - BB;

    ISP_REG_WM(handle->isp_sta_cfg, STA_REG_AE_DIV_A_M1, (((0x10000 * 100) / GbR + 50) / 100) - 1);
    ISP_REG_WM(handle->isp_sta_cfg, STA_REG_AE_DIV_B_M1, (((0x10000 * 100) / GbG + 50) / 100) - 1);
    ISP_REG_WM(handle->isp_sta_cfg, STA_REG_AE_DIV_C_M1, (((0x10000 * 100) / GbB + 50) / 100) - 1);
    ISP_REG_WM(handle->isp_sta_cfg, STA_REG_AE_DIV_D_M1, (((0x10000 * 100) / BR + 50) / 100) - 1);
    ISP_REG_WM(handle->isp_sta_cfg, STA_REG_AE_DIV_E_M1, (((0x10000 * 100) / BG + 50) / 100) - 1);
    ISP_REG_WM(handle->isp_sta_cfg, STA_REG_AE_DIV_F_M1, (((0x10000 * 100) / BB + 50) / 100) - 1);

    ISP_REG_WM(handle->isp_sta_cfg, STA_REG_AE_BLKSIZE_X_M1, win.u2BlkSize_x - 1);
    ISP_REG_WM(handle->isp_sta_cfg, STA_REG_AE_BLKSIZE_Y_M1, win.u2BlkSize_y - 1);
    ISP_REG_WM(handle->isp_sta_cfg, STA_REG_AE_BLK_H_OFFSET, win.u2BlkOfst_h);
    ISP_REG_WM(handle->isp_sta_cfg, STA_REG_AE_BLK_V_OFFSET, win.u2BlkOfst_v);
    ISP_REG_WM(handle->isp_sta_cfg, STA_REG_AE_ACC_SFT, 0);

    return 0;
}

int ISP_AE_GetWin(ISP_HAL_HANDLE hnd, ISP_AEAWB_WIN *win)
{
    isp_hal_handle *handle = (isp_hal_handle *)hnd;

    win->u2BlkSize_x = handle->isp_sta_cfg->reg_ae_blksize_x_m1 + 1;
    win->u2BlkSize_y = handle->isp_sta_cfg->reg_ae_blksize_y_m1 + 1;

    return 0;
}

int ISP_AE_GetStats(ISP_HAL_HANDLE hnd, ISP_AE_STATIS *stats)
{
    return 0;
}

int ISP_AE_SetStatsBuf(ISP_HAL_HANDLE hnd, u32 miu_addr)
{
    isp_hal_handle *handle = (isp_hal_handle *)hnd;

    ISP_REG_WM(handle->isp_sta_cfg, STA_REG_AE_STATIS_BASE, (miu_addr >> 4) & 0xFFFF);
    ISP_REG_WM(handle->isp_sta_cfg, STA_REG_AE_STATIS_BASE_1, (miu_addr >> 20) & 0x7FF);

    return 0;
}

int ISP_AWB_StatsEnable(ISP_HAL_HANDLE hnd, MS_BOOL enable)
{
    ISP_REG_WM(ISP_HND(hnd)->isp_sta_cfg, STA_REG_ISP_STATIS_AWB_EN, enable);
    return 0;
}

int ISP_AWB_GetStatsEnable(ISP_HAL_HANDLE hnd, MS_BOOL *penable)
{
    isp_hal_handle *handle = (isp_hal_handle *)hnd;

    *penable = handle->isp_sta_cfg->reg_isp_statis_awb_en;

    return 0;
}

int ISP_AEAWB_StatsMode(ISP_HAL_HANDLE hnd, ISP_AEAWB_STATS_MODE mode)
{
    ISP_REG_WM(ISP_HND(hnd)->isp_sta_cfg, STA_REG_STATIS_P0_ONCE_TRIG, mode);
    return 0;
}

int ISP_AWB_SetWin(ISP_HAL_HANDLE hnd, RECT_t tImgSize, ISP_AWB_WIN win)
{
    isp_hal_handle *handle = (isp_hal_handle *)hnd;
    u32 blksizeX, blksizeY;
    u32 blkvalidX, blkvalidY;
    u32 div_1, div_2;
    u32 pixnumRB, pixnumG;
    u32 imgWidth, imgHeight;
    s32 startX, startY;
    u8 AccEnhanceRatio;

    imgWidth = tImgSize.w + 1;
    imgHeight = tImgSize.h + 1;

    blksizeX = imgWidth / win.u2BlkNum_x;
    blksizeY = imgHeight / win.u2BlkNum_y;

    startX = (imgWidth % win.u2BlkNum_x) / 2;
    startY = (imgHeight % win.u2BlkNum_y) / 2;

    blkvalidX = win.u2BlkVaild_x;
    blkvalidY = win.u2BlkVaild_y;

    blkvalidX = (blkvalidX < 4) ? 4 : ((blkvalidX > blksizeX) ? blksizeX : blkvalidX);
    blkvalidY = (blkvalidY < 2) ? 2 : ((blkvalidY > blksizeY) ? blksizeY : blkvalidY);

    blkvalidX = blkvalidX & ~0x1;
    blkvalidY = blkvalidY & ~0x1;

    pixnumRB = ((blkvalidX * blkvalidY) / 4 > 0) ? (blkvalidX * blkvalidY) / 4 : 1;
    pixnumG = ((blkvalidX * blkvalidY) / 2 > 0) ? (blkvalidX * blkvalidY) / 2 : 1;

    AccEnhanceRatio = win.AccEnhanceRatio;

    div_1 = (0x10000 / pixnumRB) * AccEnhanceRatio - 1;
    div_2 = (0x10000 / pixnumG) * AccEnhanceRatio - 1;

    ISP_REG_WM(handle->isp_sta_cfg, STA_REG_AWB_BLK_H_OFFSET, startX);
    ISP_REG_WM(handle->isp_sta_cfg, STA_REG_AWB_BLK_V_OFFSET, startY);

    ISP_REG_WM(handle->isp_sta_cfg, STA_REG_AWB_BLKNUM_X_M1, win.u2BlkNum_x - 1);
    ISP_REG_WM(handle->isp_sta_cfg, STA_REG_AWB_BLKNUM_Y_M1, win.u2BlkNum_y - 1);
    ISP_REG_WM(handle->isp_sta_cfg, STA_REG_AWB_BLKSIZE_X_M1, blksizeX - 1);
    ISP_REG_WM(handle->isp_sta_cfg, STA_REG_AWB_BLKSIZE_Y_M1, blksizeY - 1);

    ISP_REG_WM(handle->isp_sta_cfg, STA_REG_AWB_DIV_A_M1, div_1);
    ISP_REG_WM(handle->isp_sta_cfg, STA_REG_AWB_DIV_B_M1, div_2);
    ISP_REG_WM(handle->isp_sta_cfg, STA_REG_AWB_DIV_C_M1, div_1);
    ISP_REG_WM(handle->isp_sta_cfg, STA_REG_AWB_DIV_D_M1, div_1);
    ISP_REG_WM(handle->isp_sta_cfg, STA_REG_AWB_DIV_E_M1, div_2);
    ISP_REG_WM(handle->isp_sta_cfg, STA_REG_AWB_DIV_F_M1, div_1);
    ISP_REG_WM(handle->isp_sta_cfg, STA_REG_AWB_BLK_VALID_X_M1, blkvalidX - 1);
    ISP_REG_WM(handle->isp_sta_cfg, STA_REG_AWB_BLK_VALID_Y_M1, blkvalidY - 1);

    return 0;
}

inline int ISP_AWB_SourceSelect(ISP_HAL_HANDLE hnd, volatile ISP_AWB_SOURCE_SELECT eSource)
{
    isp_hal_handle *handle = (isp_hal_handle *)hnd;

    if (eSource < AWB_SOURCE_P0_OBC_BF_HDR || eSource > AWB_SOURCE_P1_OBC_BF_HDR)
    {
        ISP_HAL_LINE_ERR(2758);
        return -1;
    }

    ISP_REG_WM(handle->isp_sta_cfg, STA_REG_ISP_AWB_IN_MODE, (eSource > 8) ? 8 : eSource);

    return 0;
}

int ISP_AWB_GetSourceSelect(ISP_HAL_HANDLE hnd, ISP_AWB_SOURCE_SELECT *peSource)
{
    isp_hal_handle *handle = (isp_hal_handle *)hnd;

    *peSource = handle->isp_sta_cfg->reg_isp_awb_in_mode;

    return 0;
}

int ISP_AWB_GetStats(ISP_HAL_HANDLE hnd, ISP_AWB_STATIS *stats)
{
    return 0;
}

int ISP_AWB_SetStatsBuf(ISP_HAL_HANDLE hnd, u32 miu_addr)
{
    isp_hal_handle *handle = (isp_hal_handle *)hnd;

    ISP_REG_WM(handle->isp_sta_cfg, STA_REG_AWB_STATIS_BASE, (miu_addr >> 4) & 0xFFFF);
    ISP_REG_WM(handle->isp_sta_cfg, STA_REG_AWB_STATIS_BASE_1, (miu_addr >> 20) & 0x7FF);

    return 0;
}

int ISP_AF_StatsEnable(ISP_HAL_HANDLE hnd, MS_BOOL enable, MS_BOOL bInit)
{
    isp_hal_handle *handle = (isp_hal_handle *)hnd;

    ISP_REG_WM(handle->isp_af_cfg, AF_REG_HIGH_IMAGE_PIPE_EN, enable);
    ISP_REG_WM(handle->isp_af_cfg, AF_REG_LOW_IMAGE_PIPE_EN, enable);
    ISP_REG_WM(handle->isp_af_cfg, AF_REG_LUMA_IMAGE_PIPE_EN, enable);
    ISP_REG_WM(handle->isp_af_cfg, AF_REG_SOBELV_EN, enable);
    ISP_REG_WM(handle->isp_af_cfg, AF_REG_SOBELH_EN, enable);
    ISP_REG_WM(handle->isp_af_cfg, AF_REG_SOBEL_YSAT_EN, enable);

    ISP_REG_WM(handle->isp_af_cfg, AF_REG_HIGH_IIR_MEM_FRAME_CLR, 1);
    ISP_REG_WM(handle->isp_af_cfg, AF_REG_LOW_IIR_MEM_FRAME_CLR, 1);

    if (bInit == 1)
    {
        ISP_REG_WM(handle->isp_af_cfg, AF_REG_LUMA_LOW_CLIP, 0);
        ISP_REG_WM(handle->isp_af_cfg, AF_REG_LUMA_HIGH_CLIP, 0x3FF);
        ISP_REG_WM(handle->isp_af_cfg, AF_REG_SOBELV_1ST_LOW_CLIP, 0);
        ISP_REG_WM(handle->isp_af_cfg, AF_REG_SOBELV_1ST_HIGH_CLIP, 0x3FF);
        ISP_REG_WM(handle->isp_af_cfg, AF_REG_SOBELV_2ND_LOW_CLIP, 0);
        ISP_REG_WM(handle->isp_af_cfg, AF_REG_SOBELV_2ND_HIGH_CLIP, 0x3FF);
        ISP_REG_WM(handle->isp_af_cfg, AF_REG_SOBELH_1ST_LOW_CLIP, 0);
        ISP_REG_WM(handle->isp_af_cfg, AF_REG_SOBELH_1ST_HIGH_CLIP, 0x3FF);
        ISP_REG_WM(handle->isp_af_cfg, AF_REG_SOBELH_2ND_LOW_CLIP, 0);
        ISP_REG_WM(handle->isp_af_cfg, AF_REG_SOBELH_2ND_HIGH_CLIP, 0x3FF);

        ISP_REG_WM(handle->isp_af1_cfg, AF1_REG_AF_ERODED, 0xF);
        ISP_REG_WM(handle->isp_af1_cfg, AF1_REG_AF_FLDG_MODE, 0);
        ISP_REG_WM(handle->isp_af1_cfg, AF1_REG_AF_LDDL_X0, 0);
        ISP_REG_WM(handle->isp_af1_cfg, AF1_REG_AF_LDDL_X1, 0x2CC);
        ISP_REG_WM(handle->isp_af1_cfg, AF1_REG_AF_LDDL_X2, 0x3FF);
        ISP_REG_WM(handle->isp_af1_cfg, AF1_REG_AF_LDDL_X3, 0x3FF);
        ISP_REG_WM(handle->isp_af1_cfg, AF1_REG_AF_LDDL_X4, 0x3FF);
        ISP_REG_WM(handle->isp_af1_cfg, AF1_REG_AF_LDDL_Y0, 0);
        ISP_REG_WM(handle->isp_af1_cfg, AF1_REG_AF_LDDL_Y1, 0);
        ISP_REG_WM(handle->isp_af1_cfg, AF1_REG_AF_LDDL_Y2, 0xDC);
        ISP_REG_WM(handle->isp_af1_cfg, AF1_REG_AF_LDDL_Y3, 0xDC);
        ISP_REG_WM(handle->isp_af1_cfg, AF1_REG_AF_LDDL_Y4, 0xDC);
        ISP_REG_WM(handle->isp_af1_cfg, AF1_REG_AF_LDDL_SLOPE0, 0);
        ISP_REG_WM(handle->isp_af1_cfg, AF1_REG_AF_LDDL_SLOPE1, 0xB4);
        ISP_REG_WM(handle->isp_af1_cfg, AF1_REG_AF_LDDL_SLOPE2, 0);
        ISP_REG_WM(handle->isp_af1_cfg, AF1_REG_AF_LDDL_SLOPE3, 0);

        ISP_REG_WM(handle->isp_af1_cfg, AF1_REG_AF_YDECAY_S0, 4);
        ISP_REG_WM(handle->isp_af1_cfg, AF1_REG_AF_YDECAY_S1, 4);
        ISP_REG_WM(handle->isp_af1_cfg, AF1_REG_AF_YDECAY_S2, 4);
        ISP_REG_WM(handle->isp_af1_cfg, AF1_REG_AF_YDECAY_S3, 4);
        ISP_REG_WM(handle->isp_af1_cfg, AF1_REG_AF_YDECAY_S4, 4);
        ISP_REG_WM(handle->isp_af1_cfg, AF1_REG_AF_YDECAY_S5, 7);
        ISP_REG_WM(handle->isp_af1_cfg, AF1_REG_AF_YDECAY_S6, 7);
        ISP_REG_WM(handle->isp_af1_cfg, AF1_REG_AF_YDECAY_S7, 7);
        ISP_REG_WM(handle->isp_af1_cfg, AF1_REG_AF_YDECAY_V0, 0xFF);
        ISP_REG_WM(handle->isp_af1_cfg, AF1_REG_AF_YDECAY_V1, 0xFA);
        ISP_REG_WM(handle->isp_af1_cfg, AF1_REG_AF_YDECAY_V2, 0xF0);
        ISP_REG_WM(handle->isp_af1_cfg, AF1_REG_AF_YDECAY_V3, 0xDC);
        ISP_REG_WM(handle->isp_af1_cfg, AF1_REG_AF_YDECAY_V4, 0x80);
        ISP_REG_WM(handle->isp_af1_cfg, AF1_REG_AF_YDECAY_V5, 0x80);
        ISP_REG_WM(handle->isp_af1_cfg, AF1_REG_AF_YDECAY_V6, 0);
        ISP_REG_WM(handle->isp_af1_cfg, AF1_REG_AF_YDECAY_V7, 0);
        ISP_REG_WM(handle->isp_af1_cfg, AF1_REG_AF_YDECAY_V8, 0);
    }

    return 0;
}

inline int ISP_AF_SourceSelect(ISP_HAL_HANDLE hnd, volatile ISP_AF_SOURCE_SELECT eSource)
{
    isp_hal_handle *handle = (isp_hal_handle *)hnd;

    if (eSource < AF_SOURCE_FROM_P0_OBC_BF_HDR || eSource > AF_SOURCE_FROM_P1_WBG_BF_HDR)
    {
        ISP_HAL_LINE_ERR(2869);
        return -1;
    }

    ISP_REG_WM(handle->isp_af_cfg, AF_REG_ISP_AF_IN_MODE, eSource);

    return 0;
}

int ISP_AF_GetSourceSelect(ISP_HAL_HANDLE hnd, u8 *eSource)
{
    isp_hal_handle *handle = (isp_hal_handle *)hnd;

    *eSource = handle->isp_af_cfg->reg_isp_af_in_mode;

    return 0;
}

int ISP_AF_SetStatsMode(ISP_HAL_HANDLE hnd, ISP_AF_STATS_MODE mode)
{
    return 0;
}

int ISP_AF_SetROIMode(ISP_HAL_HANDLE hnd, ISP_AF_ROI_MODE mode, u32 vertical_block_number)
{
    isp_hal_handle *handle = (isp_hal_handle *)hnd;

    if ((mode == AF_ROI_MODE_MATRIX) && (vertical_block_number == 0))
    {
        ISP_HAL_LINE_ERR(2901);
    }

    switch (mode)
    {
    case AF_ROI_MODE_NORMAL:
        ISP_REG_WM(handle->isp_af_cfg, AF_REG_AF_ROI_MODE, 0);
        ISP_REG_WM(handle->isp_af_cfg, AF_REG_AF_BLK_NUM_V_M1, 0);
        break;
    case AF_ROI_MODE_MATRIX:
        ISP_REG_WM(handle->isp_af_cfg, AF_REG_AF_ROI_MODE, 1);
        ISP_REG_WM(handle->isp_af_cfg, AF_REG_AF_BLK_NUM_V_M1, ((vertical_block_number - 1) > 15) ? 15 : (vertical_block_number - 1));
        break;
    default:
        break;
    }

    return 0;
}

int ISP_AF_GetROIMode(ISP_HAL_HANDLE hnd, volatile ISP_AF_ROI_MODE *pmode, u32 *pvertical_block_number)
{
    isp_hal_handle *handle = (isp_hal_handle *)hnd;

    *pmode = handle->isp_af_cfg->reg_af_roi_mode;
    *pvertical_block_number = handle->isp_af_cfg->reg_af_blk_num_v_m1 + 1;

    return 0;
}

int ISP_AF_SetYParam(ISP_HAL_HANDLE hnd, u8 r, u8 g, u8 b)
{
    isp_hal_handle *handle = (isp_hal_handle *)hnd;

    ISP_REG_WM(handle->isp_af_cfg, AF_REG_AF_KR_VALUE, r);
    ISP_REG_WM(handle->isp_af_cfg, AF_REG_AF_KGR_VALUE, g);
    ISP_REG_WM(handle->isp_af_cfg, AF_REG_AF_KGB_VALUE, g);
    ISP_REG_WM(handle->isp_af_cfg, AF_REG_AF_KB_VALUE, b);

    return 0;
}

int ISP_AF_GetYParam(ISP_HAL_HANDLE hnd, u8 *r, u8 *g, u8 *b)
{
    isp_hal_handle *handle = (isp_hal_handle *)hnd;

    *r = handle->isp_af_cfg->reg_af_kr_value;
    *g = handle->isp_af_cfg->reg_af_kgr_value;
    *b = handle->isp_af_cfg->reg_af_kb_value;

    return 0;
}

int ISP_AF_SetPreFilter(ISP_HAL_HANDLE hnd, const ISP_AF_PRE_FILTER *pData)
{
    isp_hal_handle *handle = (isp_hal_handle *)hnd;

    ISP_REG_WM(handle->isp_af1_cfg, AF1_REG_AF_PFH_EN, pData->iir1_en);
    ISP_REG_WM(handle->isp_af1_cfg, AF1_REG_AF_PFH_COR, pData->iir1_cor);
    ISP_REG_WM(handle->isp_af1_cfg, AF1_REG_AF_PFH_HOR, pData->iir1_hor);
    ISP_REG_WM(handle->isp_af1_cfg, AF1_REG_AF_PFH_VERT, pData->iir1_vert);
    ISP_REG_WM(handle->isp_af1_cfg, AF1_REG_AF_PFH_CENT, pData->iir1_cent);
    ISP_REG_WM(handle->isp_af1_cfg, AF1_REG_AF_PFH_S, pData->iir1_div);

    ISP_REG_WM(handle->isp_af1_cfg, AF1_REG_AF_PFL_EN, pData->iir2_en);
    ISP_REG_WM(handle->isp_af1_cfg, AF1_REG_AF_PFL_COR, pData->iir2_cor);
    ISP_REG_WM(handle->isp_af1_cfg, AF1_REG_AF_PFL_HOR, pData->iir2_hor);
    ISP_REG_WM(handle->isp_af1_cfg, AF1_REG_AF_PFL_VERT, pData->iir2_vert);
    ISP_REG_WM(handle->isp_af1_cfg, AF1_REG_AF_PFL_CENT, pData->iir2_cent);
    ISP_REG_WM(handle->isp_af1_cfg, AF1_REG_AF_PFL_S, pData->iir2_div);

    return 0;
}

int ISP_AF_GetPreFilter(ISP_HAL_HANDLE hnd, volatile ISP_AF_PRE_FILTER *pData)
{
    isp_hal_handle *handle = (isp_hal_handle *)hnd;

    pData->iir1_en = handle->isp_af1_cfg->reg_af_pfh_en;
    pData->iir1_cor = handle->isp_af1_cfg->reg_af_pfh_cor;
    pData->iir1_hor = handle->isp_af1_cfg->reg_af_pfh_hor;
    pData->iir1_vert = handle->isp_af1_cfg->reg_af_pfh_vert;
    pData->iir1_cent = handle->isp_af1_cfg->reg_af_pfh_cent;
    pData->iir1_div = handle->isp_af1_cfg->reg_af_pfh_s;

    pData->iir2_en = handle->isp_af1_cfg->reg_af_pfl_en;
    pData->iir2_cor = handle->isp_af1_cfg->reg_af_pfl_cor;
    pData->iir2_hor = handle->isp_af1_cfg->reg_af_pfl_hor;
    pData->iir2_vert = handle->isp_af1_cfg->reg_af_pfl_vert;
    pData->iir2_cent = handle->isp_af1_cfg->reg_af_pfl_cent;
    pData->iir2_div = handle->isp_af1_cfg->reg_af_pfl_s;

    return 0;
}

int ISP_AF_SetYMap(ISP_HAL_HANDLE hnd, const ISP_AF_YMAP *pData)
{
    isp_hal_handle *handle = (isp_hal_handle *)hnd;

    ISP_REG_WM(handle->isp_af1_cfg, AF1_REG_AF_YMAP_EN, pData->en);
    ISP_REG_WM(handle->isp_af1_cfg, AF1_REG_AF_YMAP_FILTER, pData->en);
    ISP_REG_WM(handle->isp_af1_cfg, AF1_REG_AF_YMAP_LUM, pData->luma_source);

    ISP_REG_WM(handle->isp_af1_cfg, AF1_REG_AF_YMAP_S0, pData->ymap_x[0]);
    ISP_REG_WM(handle->isp_af1_cfg, AF1_REG_AF_YMAP_S1, pData->ymap_x[1]);
    ISP_REG_WM(handle->isp_af1_cfg, AF1_REG_AF_YMAP_S2, pData->ymap_x[2]);
    ISP_REG_WM(handle->isp_af1_cfg, AF1_REG_AF_YMAP_S3, pData->ymap_x[3]);
    ISP_REG_WM(handle->isp_af1_cfg, AF1_REG_AF_YMAP_S4, pData->ymap_x[4]);
    ISP_REG_WM(handle->isp_af1_cfg, AF1_REG_AF_YMAP_S5, pData->ymap_x[5]);
    ISP_REG_WM(handle->isp_af1_cfg, AF1_REG_AF_YMAP_S6, pData->ymap_x[6]);
    ISP_REG_WM(handle->isp_af1_cfg, AF1_REG_AF_YMAP_S7, pData->ymap_x[7]);

    ISP_REG_WM(handle->isp_af1_cfg, AF1_REG_AF_YMAP_V0, pData->ymap_y[0]);
    ISP_REG_WM(handle->isp_af1_cfg, AF1_REG_AF_YMAP_V1, pData->ymap_y[1]);
    ISP_REG_WM(handle->isp_af1_cfg, AF1_REG_AF_YMAP_V2, pData->ymap_y[2]);
    ISP_REG_WM(handle->isp_af1_cfg, AF1_REG_AF_YMAP_V3, pData->ymap_y[3]);
    ISP_REG_WM(handle->isp_af1_cfg, AF1_REG_AF_YMAP_V4, pData->ymap_y[4]);
    ISP_REG_WM(handle->isp_af1_cfg, AF1_REG_AF_YMAP_V5, pData->ymap_y[5]);
    ISP_REG_WM(handle->isp_af1_cfg, AF1_REG_AF_YMAP_V6, pData->ymap_y[6]);
    ISP_REG_WM(handle->isp_af1_cfg, AF1_REG_AF_YMAP_V7, pData->ymap_y[7]);
    ISP_REG_WM(handle->isp_af1_cfg, AF1_REG_AF_YMAP_V8, pData->ymap_y[8]);

    return 0;
}

int ISP_AF_GetYMap(ISP_HAL_HANDLE hnd, volatile ISP_AF_YMAP *pData)
{
    return 0;
}

int ISP_AF_SetLdg(ISP_HAL_HANDLE hnd, const ISP_AF_LDG *pData)
{
    isp_hal_handle *handle = (isp_hal_handle *)hnd;

    ISP_REG_WM(handle->isp_af1_cfg, AF1_REG_AF_IH_GAIN_EN, pData->iir_1_en);
    ISP_REG_WM(handle->isp_af1_cfg, AF1_REG_AF_IL_GAIN_EN, pData->iir_2_en);
    ISP_REG_WM(handle->isp_af1_cfg, AF1_REG_AF_FH_GAIN_EN, pData->fir_h_en);
    ISP_REG_WM(handle->isp_af1_cfg, AF1_REG_AF_FL_GAIN_EN, pData->fir_v_en);

    ISP_REG_WM(handle->isp_af1_cfg, AF1_REG_AF_ILDG_X0, pData->iir_curve_x[0]);
    ISP_REG_WM(handle->isp_af1_cfg, AF1_REG_AF_ILDG_X1, pData->iir_curve_x[1]);
    ISP_REG_WM(handle->isp_af1_cfg, AF1_REG_AF_ILDG_X2, pData->iir_curve_x[2]);
    ISP_REG_WM(handle->isp_af1_cfg, AF1_REG_AF_ILDG_X3, pData->iir_curve_x[3]);
    ISP_REG_WM(handle->isp_af1_cfg, AF1_REG_AF_ILDG_X4, pData->iir_curve_x[4]);
    ISP_REG_WM(handle->isp_af1_cfg, AF1_REG_AF_ILDG_X5, pData->iir_curve_x[5]);
    ISP_REG_WM(handle->isp_af1_cfg, AF1_REG_AF_ILDG_Y0, pData->iir_curve_y[0]);
    ISP_REG_WM(handle->isp_af1_cfg, AF1_REG_AF_ILDG_Y1, pData->iir_curve_y[1]);
    ISP_REG_WM(handle->isp_af1_cfg, AF1_REG_AF_ILDG_Y2, pData->iir_curve_y[2]);
    ISP_REG_WM(handle->isp_af1_cfg, AF1_REG_AF_ILDG_Y3, pData->iir_curve_y[3]);
    ISP_REG_WM(handle->isp_af1_cfg, AF1_REG_AF_ILDG_Y4, pData->iir_curve_y[4]);
    ISP_REG_WM(handle->isp_af1_cfg, AF1_REG_AF_ILDG_Y5, pData->iir_curve_y[5]);

    ISP_REG_WM(handle->isp_af1_cfg, AF1_REG_AF_FLDG_X0, pData->fir_curve_x[0]);
    ISP_REG_WM(handle->isp_af1_cfg, AF1_REG_AF_FLDG_X1, pData->fir_curve_x[1]);
    ISP_REG_WM(handle->isp_af1_cfg, AF1_REG_AF_FLDG_X2, pData->fir_curve_x[2]);
    ISP_REG_WM(handle->isp_af1_cfg, AF1_REG_AF_FLDG_X3, pData->fir_curve_x[3]);
    ISP_REG_WM(handle->isp_af1_cfg, AF1_REG_AF_FLDG_X4, pData->fir_curve_x[4]);
    ISP_REG_WM(handle->isp_af1_cfg, AF1_REG_AF_FLDG_X5, pData->fir_curve_x[5]);
    ISP_REG_WM(handle->isp_af1_cfg, AF1_REG_AF_FLDG_Y0, pData->fir_curve_y[0]);
    ISP_REG_WM(handle->isp_af1_cfg, AF1_REG_AF_FLDG_Y1, pData->fir_curve_y[1]);
    ISP_REG_WM(handle->isp_af1_cfg, AF1_REG_AF_FLDG_Y2, pData->fir_curve_y[2]);
    ISP_REG_WM(handle->isp_af1_cfg, AF1_REG_AF_FLDG_Y3, pData->fir_curve_y[3]);
    ISP_REG_WM(handle->isp_af1_cfg, AF1_REG_AF_FLDG_Y4, pData->fir_curve_y[4]);
    ISP_REG_WM(handle->isp_af1_cfg, AF1_REG_AF_FLDG_Y5, pData->fir_curve_y[5]);

    ISP_REG_WM(handle->isp_af1_cfg, AF1_REG_AF_ILDG_SLOPE0, (((pData->iir_curve_y[1] - pData->iir_curve_y[0]) * 256) / (pData->iir_curve_x[1] - pData->iir_curve_x[0])) & 0xFFF);
    ISP_REG_WM(handle->isp_af1_cfg, AF1_REG_AF_ILDG_SLOPE1, (((pData->iir_curve_y[2] - pData->iir_curve_y[1]) * 256) / (pData->iir_curve_x[2] - pData->iir_curve_x[1])) & 0xFFF);
    ISP_REG_WM(handle->isp_af1_cfg, AF1_REG_AF_ILDG_SLOPE2, (((pData->iir_curve_y[3] - pData->iir_curve_y[2]) * 256) / (pData->iir_curve_x[3] - pData->iir_curve_x[2])) & 0xFFF);
    ISP_REG_WM(handle->isp_af1_cfg, AF1_REG_AF_ILDG_SLOPE3, (((pData->iir_curve_y[4] - pData->iir_curve_y[3]) * 256) / (pData->iir_curve_x[4] - pData->iir_curve_x[3])) & 0xFFF);
    ISP_REG_WM(handle->isp_af1_cfg, AF1_REG_AF_ILDG_SLOPE4, (((pData->iir_curve_y[5] - pData->iir_curve_y[4]) * 256) / (pData->iir_curve_x[5] - pData->iir_curve_x[4])) & 0xFFF);
    ISP_REG_WM(handle->isp_af1_cfg, AF1_REG_AF_FLDG_SLOPE0, (((pData->fir_curve_y[1] - pData->fir_curve_y[0]) * 256) / (pData->fir_curve_x[1] - pData->fir_curve_x[0])) & 0xFFF);
    ISP_REG_WM(handle->isp_af1_cfg, AF1_REG_AF_FLDG_SLOPE1, (((pData->fir_curve_y[2] - pData->fir_curve_y[1]) * 256) / (pData->fir_curve_x[2] - pData->fir_curve_x[1])) & 0xFFF);
    ISP_REG_WM(handle->isp_af1_cfg, AF1_REG_AF_FLDG_SLOPE2, (((pData->fir_curve_y[3] - pData->fir_curve_y[2]) * 256) / (pData->fir_curve_x[3] - pData->fir_curve_x[2])) & 0xFFF);
    ISP_REG_WM(handle->isp_af1_cfg, AF1_REG_AF_FLDG_SLOPE3, (((pData->fir_curve_y[4] - pData->fir_curve_y[3]) * 256) / (pData->fir_curve_x[4] - pData->fir_curve_x[3])) & 0xFFF);
    ISP_REG_WM(handle->isp_af1_cfg, AF1_REG_AF_FLDG_SLOPE4, (((pData->fir_curve_y[5] - pData->fir_curve_y[4]) * 256) / (pData->fir_curve_x[5] - pData->fir_curve_x[4])) & 0xFFF);

    return 0;
}

int ISP_AF_GetLdg(ISP_HAL_HANDLE hnd, volatile ISP_AF_LDG *pData)
{
    return 0;
}

int ISP_AF_GetNumWins(ISP_HAL_HANDLE hnd, volatile int *num)
{
    *num = 5;
    return 0;
}

int ISP_AF_SetWins(ISP_HAL_HANDLE hnd, ISP_AF_WIN win, int idx)
{
    isp_hal_handle *handle = (isp_hal_handle *)hnd;
    u32 af_x_start = win.x_start >> 1;
    u32 af_x_end = win.x_end >> 1;
    u32 af_y_start = win.y_start >> 1;
    u32 af_y_end = win.y_end >> 1;

    if (af_x_end < af_x_start
        || af_y_end < af_y_start)
    {
        if (IspLogGetEn() & 0x2)
            CamOsPrintf("[%s] win:%d x start:%d end:%d, y start:%d end:%d error.\n", __func__, idx, af_x_start, af_x_end, af_y_start, af_y_end);
        return -1;
    }
    else
    {
        static const tIspRegIndexTableWM tAF_SetWins_ISP5_RegTable[64] = {
            {0x1C, 0x1FFF}, {0x20, 0x1FFF}, {0x1E, 0x1FFF}, {0x22, 0x1FFF},
            {0x24, 0x1FFF}, {0x28, 0x1FFF}, {0x26, 0x1FFF}, {0x2A, 0x1FFF},
            {0x2C, 0x1FFF}, {0x30, 0x1FFF}, {0x2E, 0x1FFF}, {0x32, 0x1FFF},
            {0x34, 0x1FFF}, {0x38, 0x1FFF}, {0x36, 0x1FFF}, {0x3A, 0x1FFF},
            {0x3C, 0x1FFF}, {0x40, 0x1FFF}, {0x3E, 0x1FFF}, {0x42, 0x1FFF},
            {0x44, 0x1FFF}, {0x48, 0x1FFF}, {0x46, 0x1FFF}, {0x4A, 0x1FFF},
            {0x4C, 0x1FFF}, {0x50, 0x1FFF}, {0x4E, 0x1FFF}, {0x52, 0x1FFF},
            {0x54, 0x1FFF}, {0x58, 0x1FFF}, {0x56, 0x1FFF}, {0x5A, 0x1FFF},
            {0x5C, 0x1FFF}, {0x60, 0x1FFF}, {0x5E, 0x1FFF}, {0x62, 0x1FFF},
            {0x64, 0x1FFF}, {0x68, 0x1FFF}, {0x66, 0x1FFF}, {0x6A, 0x1FFF},
            {0x6C, 0x1FFF}, {0x70, 0x1FFF}, {0x6E, 0x1FFF}, {0x72, 0x1FFF},
            {0x74, 0x1FFF}, {0x78, 0x1FFF}, {0x76, 0x1FFF}, {0x7A, 0x1FFF},
            {0x7C, 0x1FFF}, {0x80, 0x1FFF}, {0x7E, 0x1FFF}, {0x82, 0x1FFF},
            {0x84, 0x1FFF}, {0x88, 0x1FFF}, {0x86, 0x1FFF}, {0x8A, 0x1FFF},
            {0x8C, 0x1FFF}, {0x90, 0x1FFF}, {0x8E, 0x1FFF}, {0x92, 0x1FFF},
            {0x94, 0x1FFF}, {0x98, 0x1FFF}, {0x96, 0x1FFF}, {0x9A, 0x1FFF},
        };

        ISP_RegWM((void *)handle->isp_af_cfg, tAF_SetWins_ISP5_RegTable[idx * 4 + 0].nOffsetReg, af_x_start, tAF_SetWins_ISP5_RegTable[idx * 4 + 0].nMaskReg);
        ISP_RegWM((void *)handle->isp_af_cfg, tAF_SetWins_ISP5_RegTable[idx * 4 + 1].nOffsetReg, af_y_start, tAF_SetWins_ISP5_RegTable[idx * 4 + 1].nMaskReg);
        ISP_RegWM((void *)handle->isp_af_cfg, tAF_SetWins_ISP5_RegTable[idx * 4 + 2].nOffsetReg, af_x_end, tAF_SetWins_ISP5_RegTable[idx * 4 + 2].nMaskReg);
        ISP_RegWM((void *)handle->isp_af_cfg, tAF_SetWins_ISP5_RegTable[idx * 4 + 3].nOffsetReg, af_y_end, tAF_SetWins_ISP5_RegTable[idx * 4 + 3].nMaskReg);
    }

    return 0;
}

int ISP_AF_GetWins(ISP_HAL_HANDLE hnd, volatile ISP_AF_WIN *win, int idx)
{
    isp_hal_handle *handle = (isp_hal_handle *)hnd;

    switch (idx)
    {
    case 0:
        win->x_start = handle->isp_af_cfg->reg_high_af0_h_start;
        win->y_start = handle->isp_af_cfg->reg_high_af0_v_start;
        win->x_end = handle->isp_af_cfg->reg_high_af0_h_end;
        win->y_end = handle->isp_af_cfg->reg_high_af0_v_end;
        break;
    case 1:
        win->x_start = handle->isp_af_cfg->reg_high_af1_h_start;
        win->y_start = handle->isp_af_cfg->reg_high_af1_v_start;
        win->x_end = handle->isp_af_cfg->reg_high_af1_h_end;
        win->y_end = handle->isp_af_cfg->reg_high_af1_v_end;
        break;
    case 2:
        win->x_start = handle->isp_af_cfg->reg_high_af2_h_start;
        win->y_start = handle->isp_af_cfg->reg_high_af2_v_start;
        win->x_end = handle->isp_af_cfg->reg_high_af2_h_end;
        win->y_end = handle->isp_af_cfg->reg_high_af2_v_end;
        break;
    case 3:
        win->x_start = handle->isp_af_cfg->reg_high_af3_h_start;
        win->y_start = handle->isp_af_cfg->reg_high_af3_v_start;
        win->x_end = handle->isp_af_cfg->reg_high_af3_h_end;
        win->y_end = handle->isp_af_cfg->reg_high_af3_v_end;
        break;
    case 4:
        win->x_start = handle->isp_af_cfg->reg_high_af4_h_start;
        win->y_start = handle->isp_af_cfg->reg_high_af4_v_start;
        win->x_end = handle->isp_af_cfg->reg_high_af4_h_end;
        win->y_end = handle->isp_af_cfg->reg_high_af4_v_end;
        break;
    case 5:
        win->x_start = handle->isp_af_cfg->reg_high_af5_h_start;
        win->y_start = handle->isp_af_cfg->reg_high_af5_v_start;
        win->x_end = handle->isp_af_cfg->reg_high_af5_h_end;
        win->y_end = handle->isp_af_cfg->reg_high_af5_v_end;
        break;
    case 6:
        win->x_start = handle->isp_af_cfg->reg_high_af6_h_start;
        win->y_start = handle->isp_af_cfg->reg_high_af6_v_start;
        win->x_end = handle->isp_af_cfg->reg_high_af6_h_end;
        win->y_end = handle->isp_af_cfg->reg_high_af6_v_end;
        break;
    case 7:
        win->x_start = handle->isp_af_cfg->reg_high_af7_h_start;
        win->y_start = handle->isp_af_cfg->reg_high_af7_v_start;
        win->x_end = handle->isp_af_cfg->reg_high_af7_h_end;
        win->y_end = handle->isp_af_cfg->reg_high_af7_v_end;
        break;
    case 8:
        win->x_start = handle->isp_af_cfg->reg_high_af8_h_start;
        win->y_start = handle->isp_af_cfg->reg_high_af8_v_start;
        win->x_end = handle->isp_af_cfg->reg_high_af8_h_end;
        win->y_end = handle->isp_af_cfg->reg_high_af8_v_end;
        break;
    case 9:
        win->x_start = handle->isp_af_cfg->reg_high_af9_h_start;
        win->y_start = handle->isp_af_cfg->reg_high_af9_v_start;
        win->x_end = handle->isp_af_cfg->reg_high_af9_h_end;
        win->y_end = handle->isp_af_cfg->reg_high_af9_v_end;
        break;
    case 10:
        win->x_start = handle->isp_af_cfg->reg_high_af10_h_start;
        win->y_start = handle->isp_af_cfg->reg_high_af10_v_start;
        win->x_end = handle->isp_af_cfg->reg_high_af10_h_end;
        win->y_end = handle->isp_af_cfg->reg_high_af10_v_end;
        break;
    case 11:
        win->x_start = handle->isp_af_cfg->reg_high_af11_h_start;
        win->y_start = handle->isp_af_cfg->reg_high_af11_v_start;
        win->x_end = handle->isp_af_cfg->reg_high_af11_h_end;
        win->y_end = handle->isp_af_cfg->reg_high_af11_v_end;
        break;
    case 12:
        win->x_start = handle->isp_af_cfg->reg_high_af12_h_start;
        win->y_start = handle->isp_af_cfg->reg_high_af12_v_start;
        win->x_end = handle->isp_af_cfg->reg_high_af12_h_end;
        win->y_end = handle->isp_af_cfg->reg_high_af12_v_end;
        break;
    case 13:
        win->x_start = handle->isp_af_cfg->reg_high_af13_h_start;
        win->y_start = handle->isp_af_cfg->reg_high_af13_v_start;
        win->x_end = handle->isp_af_cfg->reg_high_af13_h_end;
        win->y_end = handle->isp_af_cfg->reg_high_af13_v_end;
        break;
    case 14:
        win->x_start = handle->isp_af_cfg->reg_high_af14_h_start;
        win->y_start = handle->isp_af_cfg->reg_high_af14_v_start;
        win->x_end = handle->isp_af_cfg->reg_high_af14_h_end;
        win->y_end = handle->isp_af_cfg->reg_high_af14_v_end;
        break;
    case 15:
        win->x_start = handle->isp_af_cfg->reg_high_af15_h_start;
        win->y_start = handle->isp_af_cfg->reg_high_af15_v_start;
        win->x_end = handle->isp_af_cfg->reg_high_af15_h_end;
        win->y_end = handle->isp_af_cfg->reg_high_af15_v_end;
        break;
    default:
        break;
    }

    win->x_start = win->x_start << 1;
    win->y_start = win->y_start << 1;
    win->x_end = win->x_end << 1;
    win->y_end = win->y_end << 1;

    return 0;
}

int ISP_AF_SetStatsBuf(ISP_HAL_HANDLE hnd, u32 miu_addr)
{
    isp_hal_handle *handle = (isp_hal_handle *)hnd;

    ISP_REG_WM(handle->isp_af_cfg, AF_REG_AF_DMA_ADDR, (miu_addr >> 4) & 0xFFFF);
    ISP_REG_WM(handle->isp_af_cfg, AF_REG_AF_DMA_ADDR_1, (miu_addr >> 20) & 0x7FF);

    return 0;
}

int ISP_AF_GetStats(ISP_HAL_HANDLE hnd, volatile ISP_AF_STATS *stats, int idx)
{
    return 0;
}

int ISP_AF_SetFilterAttr(ISP_HAL_HANDLE hnd, const ISP_AF_FILTER_ATTR *paf_filter_attr)
{
    isp_hal_handle *handle = (isp_hal_handle *)hnd;

    if (paf_filter_attr)
    {
        ISP_REG_WM(handle->isp_af_cfg, AF_REG_HIGH_IIR_B0, int_to_twos_complement(paf_filter_attr->iir1_a0, 1, 10, 10));
        ISP_REG_WM(handle->isp_af_cfg, AF_REG_HIGH_IIR_B1, int_to_twos_complement(paf_filter_attr->iir1_a1, 1, 11, 11));
        ISP_REG_WM(handle->isp_af_cfg, AF_REG_HIGH_IIR_B2, int_to_twos_complement(paf_filter_attr->iir1_a2, 1, 10, 10));
        ISP_REG_WM(handle->isp_af_cfg, AF_REG_HIGH_IIR_A1, int_to_twos_complement(paf_filter_attr->iir1_b1, 1, 8, 8));
        ISP_REG_WM(handle->isp_af_cfg, AF_REG_HIGH_IIR_A2, int_to_twos_complement(paf_filter_attr->iir1_b2, 1, 8, 8));
        ISP_REG_WM(handle->isp_af_cfg, AF_REG_HIGH_1ST_LOW_CLIP, paf_filter_attr->iir1_1st_low_clip);
        ISP_REG_WM(handle->isp_af_cfg, AF_REG_HIGH_1ST_HIGH_CLIP, paf_filter_attr->iir1_1st_high_clip);
        ISP_REG_WM(handle->isp_af_cfg, AF_REG_HIGH_2ND_LOW_CLIP, paf_filter_attr->iir1_2nd_low_clip);
        ISP_REG_WM(handle->isp_af_cfg, AF_REG_HIGH_2ND_HIGH_CLIP, paf_filter_attr->iir1_2nd_high_clip);

        ISP_REG_WM(handle->isp_af_cfg, AF_REG_LOW_IIR_B0, int_to_twos_complement(paf_filter_attr->iir2_a0, 1, 10, 10));
        ISP_REG_WM(handle->isp_af_cfg, AF_REG_LOW_IIR_B1, int_to_twos_complement(paf_filter_attr->iir2_a1, 1, 11, 11));
        ISP_REG_WM(handle->isp_af_cfg, AF_REG_LOW_IIR_B2, int_to_twos_complement(paf_filter_attr->iir2_a2, 1, 10, 10));
        ISP_REG_WM(handle->isp_af_cfg, AF_REG_LOW_IIR_A1, int_to_twos_complement(paf_filter_attr->iir2_b1, 1, 8, 8));
        ISP_REG_WM(handle->isp_af_cfg, AF_REG_LOW_IIR_A2, int_to_twos_complement(paf_filter_attr->iir2_b2, 1, 8, 8));
        ISP_REG_WM(handle->isp_af_cfg, AF_REG_LOW_1ST_LOW_CLIP, paf_filter_attr->iir2_1st_low_clip);
        ISP_REG_WM(handle->isp_af_cfg, AF_REG_LOW_1ST_HIGH_CLIP, paf_filter_attr->iir2_1st_high_clip);
        ISP_REG_WM(handle->isp_af_cfg, AF_REG_LOW_2ND_LOW_CLIP, paf_filter_attr->iir2_2nd_low_clip);
        ISP_REG_WM(handle->isp_af_cfg, AF_REG_LOW_2ND_HIGH_CLIP, paf_filter_attr->iir2_2nd_high_clip);

        ISP_REG_WM(handle->isp_af1_cfg, AF1_REG_AF_IIRE1_EN, paf_filter_attr->iir1_e1_en);
        ISP_REG_WM(handle->isp_af1_cfg, AF1_REG_AF_IIRE1_B0, int_to_twos_complement(paf_filter_attr->iir1_e1_a0, 1, 10, 10));
        ISP_REG_WM(handle->isp_af1_cfg, AF1_REG_AF_IIRE1_B1, int_to_twos_complement(paf_filter_attr->iir1_e1_a1, 1, 11, 11));
        ISP_REG_WM(handle->isp_af1_cfg, AF1_REG_AF_IIRE1_B2, int_to_twos_complement(paf_filter_attr->iir1_e1_a2, 1, 10, 10));
        ISP_REG_WM(handle->isp_af1_cfg, AF1_REG_AF_IIRE1_A1, int_to_twos_complement(paf_filter_attr->iir1_e1_b1, 1, 8, 8));
        ISP_REG_WM(handle->isp_af1_cfg, AF1_REG_AF_IIRE1_A2, int_to_twos_complement(paf_filter_attr->iir1_e1_b2, 1, 8, 8));

        ISP_REG_WM(handle->isp_af1_cfg, AF1_REG_AF_IIRE2_EN, paf_filter_attr->iir1_e2_en);
        ISP_REG_WM(handle->isp_af1_cfg, AF1_REG_AF_IIRE2_B0, int_to_twos_complement(paf_filter_attr->iir1_e2_a0, 1, 10, 10));
        ISP_REG_WM(handle->isp_af1_cfg, AF1_REG_AF_IIRE2_B1, int_to_twos_complement(paf_filter_attr->iir1_e2_a1, 1, 11, 11));
        ISP_REG_WM(handle->isp_af1_cfg, AF1_REG_AF_IIRE2_B2, int_to_twos_complement(paf_filter_attr->iir1_e2_a2, 1, 10, 10));
        ISP_REG_WM(handle->isp_af1_cfg, AF1_REG_AF_IIRE2_A1, int_to_twos_complement(paf_filter_attr->iir1_e2_b1, 1, 8, 8));
        ISP_REG_WM(handle->isp_af1_cfg, AF1_REG_AF_IIRE2_A2, int_to_twos_complement(paf_filter_attr->iir1_e2_b2, 1, 8, 8));

        ISP_REG_WM(handle->isp_af1_cfg, AF1_REG_AF_IIRE3_EN, paf_filter_attr->iir2_e1_en);
        ISP_REG_WM(handle->isp_af1_cfg, AF1_REG_AF_IIRE3_B0, int_to_twos_complement(paf_filter_attr->iir2_e1_a0, 1, 10, 10));
        ISP_REG_WM(handle->isp_af1_cfg, AF1_REG_AF_IIRE3_B1, int_to_twos_complement(paf_filter_attr->iir2_e1_a1, 1, 11, 11));
        ISP_REG_WM(handle->isp_af1_cfg, AF1_REG_AF_IIRE3_B2, int_to_twos_complement(paf_filter_attr->iir2_e1_a2, 1, 10, 10));
        ISP_REG_WM(handle->isp_af1_cfg, AF1_REG_AF_IIRE3_A1, int_to_twos_complement(paf_filter_attr->iir2_e1_b1, 1, 8, 8));
        ISP_REG_WM(handle->isp_af1_cfg, AF1_REG_AF_IIRE3_A2, int_to_twos_complement(paf_filter_attr->iir2_e1_b2, 1, 8, 8));

        ISP_REG_WM(handle->isp_af1_cfg, AF1_REG_AF_IIRE4_EN, paf_filter_attr->iir2_e2_en);
        ISP_REG_WM(handle->isp_af1_cfg, AF1_REG_AF_IIRE4_B0, int_to_twos_complement(paf_filter_attr->iir2_e2_a0, 1, 10, 10));
        ISP_REG_WM(handle->isp_af1_cfg, AF1_REG_AF_IIRE4_B1, int_to_twos_complement(paf_filter_attr->iir2_e2_a1, 1, 11, 11));
        ISP_REG_WM(handle->isp_af1_cfg, AF1_REG_AF_IIRE4_B2, int_to_twos_complement(paf_filter_attr->iir2_e2_a2, 1, 10, 10));
        ISP_REG_WM(handle->isp_af1_cfg, AF1_REG_AF_IIRE4_A1, int_to_twos_complement(paf_filter_attr->iir2_e2_b1, 1, 8, 8));
        ISP_REG_WM(handle->isp_af1_cfg, AF1_REG_AF_IIRE4_A2, int_to_twos_complement(paf_filter_attr->iir2_e2_b2, 1, 8, 8));
    }
    else
    {
        return -1;
    }

    return 0;
}

int ISP_AF_GetFilterAttr(ISP_HAL_HANDLE hnd, volatile ISP_AF_FILTER_ATTR *paf_filter_attr)
{
    isp_hal_handle *handle = (isp_hal_handle *)hnd;

    if (paf_filter_attr)
    {
        paf_filter_attr->iir1_a0 = twos_complement_to_int(handle->isp_af_cfg->reg_high_iir_b0, 1, 10, 10);
        paf_filter_attr->iir1_a1 = twos_complement_to_int(handle->isp_af_cfg->reg_high_iir_b1, 1, 11, 11);
        paf_filter_attr->iir1_a2 = twos_complement_to_int(handle->isp_af_cfg->reg_high_iir_b2, 1, 10, 10);
        paf_filter_attr->iir1_b1 = twos_complement_to_int(handle->isp_af_cfg->reg_high_iir_a1, 1, 8, 8);
        paf_filter_attr->iir1_b2 = twos_complement_to_int(handle->isp_af_cfg->reg_high_iir_a2, 1, 8, 8);
        paf_filter_attr->iir1_1st_low_clip = handle->isp_af_cfg->reg_high_1st_low_clip;
        paf_filter_attr->iir1_1st_high_clip = handle->isp_af_cfg->reg_high_1st_high_clip;
        paf_filter_attr->iir1_2nd_low_clip = handle->isp_af_cfg->reg_high_2nd_low_clip;
        paf_filter_attr->iir1_2nd_high_clip = handle->isp_af_cfg->reg_high_2nd_high_clip;

        paf_filter_attr->iir2_a0 = twos_complement_to_int(handle->isp_af_cfg->reg_low_iir_b0, 1, 10, 10);
        paf_filter_attr->iir2_a1 = twos_complement_to_int(handle->isp_af_cfg->reg_low_iir_b1, 1, 11, 11);
        paf_filter_attr->iir2_a2 = twos_complement_to_int(handle->isp_af_cfg->reg_low_iir_b2, 1, 10, 10);
        paf_filter_attr->iir2_b1 = twos_complement_to_int(handle->isp_af_cfg->reg_low_iir_a1, 1, 8, 8);
        paf_filter_attr->iir2_b2 = twos_complement_to_int(handle->isp_af_cfg->reg_low_iir_a2, 1, 8, 8);
        paf_filter_attr->iir2_1st_low_clip = handle->isp_af_cfg->reg_low_1st_low_clip;
        paf_filter_attr->iir2_1st_high_clip = handle->isp_af_cfg->reg_low_1st_high_clip;
        paf_filter_attr->iir2_2nd_low_clip = handle->isp_af_cfg->reg_low_2nd_low_clip;
        paf_filter_attr->iir2_2nd_high_clip = handle->isp_af_cfg->reg_low_2nd_high_clip;

        paf_filter_attr->iir1_e1_en = handle->isp_af1_cfg->reg_af_iire1_en;
        paf_filter_attr->iir1_e1_a0 = twos_complement_to_int(handle->isp_af1_cfg->reg_af_iire1_b0, 1, 10, 10);
        paf_filter_attr->iir1_e1_a1 = twos_complement_to_int(handle->isp_af1_cfg->reg_af_iire1_b1, 1, 11, 11);
        paf_filter_attr->iir1_e1_a2 = twos_complement_to_int(handle->isp_af1_cfg->reg_af_iire1_b2, 1, 10, 10);
        paf_filter_attr->iir1_e1_b1 = twos_complement_to_int(handle->isp_af1_cfg->reg_af_iire1_a1, 1, 8, 8);
        paf_filter_attr->iir1_e1_b2 = twos_complement_to_int(handle->isp_af1_cfg->reg_af_iire1_a2, 1, 8, 8);

        paf_filter_attr->iir1_e2_en = handle->isp_af1_cfg->reg_af_iire2_en;
        paf_filter_attr->iir1_e2_a0 = twos_complement_to_int(handle->isp_af1_cfg->reg_af_iire2_b0, 1, 10, 10);
        paf_filter_attr->iir1_e2_a1 = twos_complement_to_int(handle->isp_af1_cfg->reg_af_iire2_b1, 1, 11, 11);
        paf_filter_attr->iir1_e2_a2 = twos_complement_to_int(handle->isp_af1_cfg->reg_af_iire2_b2, 1, 10, 10);
        paf_filter_attr->iir1_e2_b1 = twos_complement_to_int(handle->isp_af1_cfg->reg_af_iire2_a1, 1, 8, 8);
        paf_filter_attr->iir1_e2_b2 = twos_complement_to_int(handle->isp_af1_cfg->reg_af_iire2_a2, 1, 8, 8);

        paf_filter_attr->iir2_e1_en = handle->isp_af1_cfg->reg_af_iire3_en;
        paf_filter_attr->iir2_e1_a0 = twos_complement_to_int(handle->isp_af1_cfg->reg_af_iire3_b0, 1, 10, 10);
        paf_filter_attr->iir2_e1_a1 = twos_complement_to_int(handle->isp_af1_cfg->reg_af_iire3_b1, 1, 11, 11);
        paf_filter_attr->iir2_e1_a2 = twos_complement_to_int(handle->isp_af1_cfg->reg_af_iire3_b2, 1, 10, 10);
        paf_filter_attr->iir2_e1_b1 = twos_complement_to_int(handle->isp_af1_cfg->reg_af_iire3_a1, 1, 8, 8);
        paf_filter_attr->iir2_e1_b2 = twos_complement_to_int(handle->isp_af1_cfg->reg_af_iire3_a2, 1, 8, 8);

        paf_filter_attr->iir2_e2_en = handle->isp_af1_cfg->reg_af_iire4_en;
        paf_filter_attr->iir2_e2_a0 = twos_complement_to_int(handle->isp_af1_cfg->reg_af_iire4_b0, 1, 10, 10);
        paf_filter_attr->iir2_e2_a1 = twos_complement_to_int(handle->isp_af1_cfg->reg_af_iire4_b1, 1, 11, 11);
        paf_filter_attr->iir2_e2_a2 = twos_complement_to_int(handle->isp_af1_cfg->reg_af_iire4_b2, 1, 10, 10);
        paf_filter_attr->iir2_e2_b1 = twos_complement_to_int(handle->isp_af1_cfg->reg_af_iire4_a1, 1, 8, 8);
        paf_filter_attr->iir2_e2_b2 = twos_complement_to_int(handle->isp_af1_cfg->reg_af_iire4_a2, 1, 8, 8);
    }
    else
    {
        return -1;
    }

    return 0;
}

int ISP_AF_SetFilterSq(ISP_HAL_HANDLE hnd, const ISP_AF_FILTERSQ *paf_filtersq)
{
    isp_hal_handle *handle = (isp_hal_handle *)hnd;

    if (paf_filtersq)
    {
        ISP_REG_WM(handle->isp_af_cfg, AF_REG_SOBEL_YSAT_EN, paf_filtersq->bSobelYSatEn ? 1 : 0);
        ISP_REG_WM(handle->isp_af_cfg, AF_REG_SOBEL_YTHRESHOLD, (paf_filtersq->u16SobelYThd > 0x3FF) ? 0x3FF : paf_filtersq->u16SobelYThd);
        ISP_REG_WM(handle->isp_af_cfg, AF_REG_IIRH_SQUARE_ACC_EN, paf_filtersq->bIIRSquareAccEn ? 1 : 0);
        ISP_REG_WM(handle->isp_af_cfg, AF_REG_IIRL_SQUARE_ACC_EN, paf_filtersq->bIIRSquareAccEn ? 1 : 0);
        ISP_REG_WM(handle->isp_af_cfg, AF_REG_SOBELH_SQUARE_ACC_EN, paf_filtersq->bSobelSquareAccEn ? 1 : 0);
        ISP_REG_WM(handle->isp_af_cfg, AF_REG_SOBELV_SQUARE_ACC_EN, paf_filtersq->bSobelSquareAccEn ? 1 : 0);
        ISP_REG_WM(handle->isp_af_cfg, AF_REG_HIGH_IIR_THRESHOLD, (paf_filtersq->u16IIR1Thd > 0x3FF) ? 0x3FF : paf_filtersq->u16IIR1Thd);
        ISP_REG_WM(handle->isp_af_cfg, AF_REG_LOW_IIR_THRESHOLD, (paf_filtersq->u16IIR2Thd > 0x3FF) ? 0x3FF : paf_filtersq->u16IIR2Thd);
        ISP_REG_WM(handle->isp_af_cfg, AF_REG_SOBELH_THRESHOLD, (paf_filtersq->u16SobelHThd > 0x3FF) ? 0x3FF : paf_filtersq->u16SobelHThd);
        ISP_REG_WM(handle->isp_af_cfg, AF_REG_SOBELV_THRESHOLD, (paf_filtersq->u16SobelVThd > 0x3FF) ? 0x3FF : paf_filtersq->u16SobelVThd);
        ISP_REG_WM(handle->isp_af_cfg, AF_REG_AF_TBL_SFT0, (paf_filtersq->u8AFTblX[0] > 0xF) ? 0xF : paf_filtersq->u8AFTblX[0]);
        ISP_REG_WM(handle->isp_af_cfg, AF_REG_AF_TBL_SFT1, (paf_filtersq->u8AFTblX[1] > 0xF) ? 0xF : paf_filtersq->u8AFTblX[1]);
        ISP_REG_WM(handle->isp_af_cfg, AF_REG_AF_TBL_SFT2, (paf_filtersq->u8AFTblX[2] > 0xF) ? 0xF : paf_filtersq->u8AFTblX[2]);
        ISP_REG_WM(handle->isp_af_cfg, AF_REG_AF_TBL_SFT3, (paf_filtersq->u8AFTblX[3] > 0xF) ? 0xF : paf_filtersq->u8AFTblX[3]);
        ISP_REG_WM(handle->isp_af_cfg, AF_REG_AF_TBL_SFT4, (paf_filtersq->u8AFTblX[4] > 0xF) ? 0xF : paf_filtersq->u8AFTblX[4]);
        ISP_REG_WM(handle->isp_af_cfg, AF_REG_AF_TBL_SFT5, (paf_filtersq->u8AFTblX[5] > 0xF) ? 0xF : paf_filtersq->u8AFTblX[5]);
        ISP_REG_WM(handle->isp_af_cfg, AF_REG_AF_TBL_SFT6, (paf_filtersq->u8AFTblX[6] > 0xF) ? 0xF : paf_filtersq->u8AFTblX[6]);
        ISP_REG_WM(handle->isp_af_cfg, AF_REG_AF_TBL_SFT7, (paf_filtersq->u8AFTblX[7] > 0xF) ? 0xF : paf_filtersq->u8AFTblX[7]);
        ISP_REG_WM(handle->isp_af_cfg, AF_REG_AF_TBL_SFT8, (paf_filtersq->u8AFTblX[8] > 0xF) ? 0xF : paf_filtersq->u8AFTblX[8]);
        ISP_REG_WM(handle->isp_af_cfg, AF_REG_AF_TBL_SFT9, (paf_filtersq->u8AFTblX[9] > 0xF) ? 0xF : paf_filtersq->u8AFTblX[9]);
        ISP_REG_WM(handle->isp_af_cfg, AF_REG_AF_TBL_SFT10, (paf_filtersq->u8AFTblX[10] > 0xF) ? 0xF : paf_filtersq->u8AFTblX[10]);
        ISP_REG_WM(handle->isp_af_cfg, AF_REG_AF_TBL_SFT11, (paf_filtersq->u8AFTblX[11] > 0xF) ? 0xF : paf_filtersq->u8AFTblX[11]);
        ISP_REG_WM(handle->isp_af_cfg, AF_REG_AF_TBL_FILTER0, (paf_filtersq->u16AFTblY[0] > 0x1FFF) ? 0x1FFF : paf_filtersq->u16AFTblY[0]);
        ISP_REG_WM(handle->isp_af_cfg, AF_REG_AF_TBL_FILTER1, (paf_filtersq->u16AFTblY[1] > 0x1FFF) ? 0x1FFF : paf_filtersq->u16AFTblY[1]);
        ISP_REG_WM(handle->isp_af_cfg, AF_REG_AF_TBL_FILTER2, (paf_filtersq->u16AFTblY[2] > 0x1FFF) ? 0x1FFF : paf_filtersq->u16AFTblY[2]);
        ISP_REG_WM(handle->isp_af_cfg, AF_REG_AF_TBL_FILTER3, (paf_filtersq->u16AFTblY[3] > 0x1FFF) ? 0x1FFF : paf_filtersq->u16AFTblY[3]);
        ISP_REG_WM(handle->isp_af_cfg, AF_REG_AF_TBL_FILTER4, (paf_filtersq->u16AFTblY[4] > 0x1FFF) ? 0x1FFF : paf_filtersq->u16AFTblY[4]);
        ISP_REG_WM(handle->isp_af_cfg, AF_REG_AF_TBL_FILTER5, (paf_filtersq->u16AFTblY[5] > 0x1FFF) ? 0x1FFF : paf_filtersq->u16AFTblY[5]);
        ISP_REG_WM(handle->isp_af_cfg, AF_REG_AF_TBL_FILTER6, (paf_filtersq->u16AFTblY[6] > 0x1FFF) ? 0x1FFF : paf_filtersq->u16AFTblY[6]);
        ISP_REG_WM(handle->isp_af_cfg, AF_REG_AF_TBL_FILTER7, (paf_filtersq->u16AFTblY[7] > 0x1FFF) ? 0x1FFF : paf_filtersq->u16AFTblY[7]);
        ISP_REG_WM(handle->isp_af_cfg, AF_REG_AF_TBL_FILTER8, (paf_filtersq->u16AFTblY[8] > 0x1FFF) ? 0x1FFF : paf_filtersq->u16AFTblY[8]);
        ISP_REG_WM(handle->isp_af_cfg, AF_REG_AF_TBL_FILTER9, (paf_filtersq->u16AFTblY[9] > 0x1FFF) ? 0x1FFF : paf_filtersq->u16AFTblY[9]);
        ISP_REG_WM(handle->isp_af_cfg, AF_REG_AF_TBL_FILTER10, (paf_filtersq->u16AFTblY[10] > 0x1FFF) ? 0x1FFF : paf_filtersq->u16AFTblY[10]);
        ISP_REG_WM(handle->isp_af_cfg, AF_REG_AF_TBL_FILTER11, (paf_filtersq->u16AFTblY[11] > 0x1FFF) ? 0x1FFF : paf_filtersq->u16AFTblY[11]);
        ISP_REG_WM(handle->isp_af_cfg, AF_REG_AF_TBL_FILTER12, (paf_filtersq->u16AFTblY[12] > 0x1FFF) ? 0x1FFF : paf_filtersq->u16AFTblY[12]);
    }
    else
    {
        return -1;
    }

    return 0;
}

int ISP_AF_GetFilterSq(ISP_HAL_HANDLE hnd, volatile ISP_AF_FILTERSQ *paf_filtersq)
{
    isp_hal_handle *handle = (isp_hal_handle *)hnd;

    if (paf_filtersq)
    {
        paf_filtersq->bSobelYSatEn = handle->isp_af_cfg->reg_sobel_ysat_en;
        paf_filtersq->u16SobelYThd = handle->isp_af_cfg->reg_sobel_ythreshold;
        paf_filtersq->u16IIR1Thd = handle->isp_af_cfg->reg_high_iir_threshold;
        paf_filtersq->u16IIR2Thd = handle->isp_af_cfg->reg_low_iir_threshold;
        paf_filtersq->u16SobelHThd = handle->isp_af_cfg->reg_sobelh_threshold;
        paf_filtersq->u16SobelVThd = handle->isp_af_cfg->reg_sobelv_threshold;
        paf_filtersq->u8AFTblX[0] = handle->isp_af_cfg->reg_af_tbl_sft0;
        paf_filtersq->u8AFTblX[1] = handle->isp_af_cfg->reg_af_tbl_sft1;
        paf_filtersq->u8AFTblX[2] = handle->isp_af_cfg->reg_af_tbl_sft2;
        paf_filtersq->u8AFTblX[3] = handle->isp_af_cfg->reg_af_tbl_sft3;
        paf_filtersq->u8AFTblX[4] = handle->isp_af_cfg->reg_af_tbl_sft4;
        paf_filtersq->u8AFTblX[5] = handle->isp_af_cfg->reg_af_tbl_sft5;
        paf_filtersq->u8AFTblX[6] = handle->isp_af_cfg->reg_af_tbl_sft6;
        paf_filtersq->u8AFTblX[7] = handle->isp_af_cfg->reg_af_tbl_sft7;
        paf_filtersq->u8AFTblX[8] = handle->isp_af_cfg->reg_af_tbl_sft8;
        paf_filtersq->u8AFTblX[9] = handle->isp_af_cfg->reg_af_tbl_sft9;
        paf_filtersq->u8AFTblX[10] = handle->isp_af_cfg->reg_af_tbl_sft10;
        paf_filtersq->u8AFTblX[11] = handle->isp_af_cfg->reg_af_tbl_sft11;
        paf_filtersq->u16AFTblY[0] = handle->isp_af_cfg->reg_af_tbl_filter0;
        paf_filtersq->u16AFTblY[1] = handle->isp_af_cfg->reg_af_tbl_filter1;
        paf_filtersq->u16AFTblY[2] = handle->isp_af_cfg->reg_af_tbl_filter2;
        paf_filtersq->u16AFTblY[3] = handle->isp_af_cfg->reg_af_tbl_filter3;
        paf_filtersq->u16AFTblY[4] = handle->isp_af_cfg->reg_af_tbl_filter4;
        paf_filtersq->u16AFTblY[5] = handle->isp_af_cfg->reg_af_tbl_filter5;
        paf_filtersq->u16AFTblY[6] = handle->isp_af_cfg->reg_af_tbl_filter6;
        paf_filtersq->u16AFTblY[7] = handle->isp_af_cfg->reg_af_tbl_filter7;
        paf_filtersq->u16AFTblY[8] = handle->isp_af_cfg->reg_af_tbl_filter8;
        paf_filtersq->u16AFTblY[9] = handle->isp_af_cfg->reg_af_tbl_filter9;
        paf_filtersq->u16AFTblY[10] = handle->isp_af_cfg->reg_af_tbl_filter10;
        paf_filtersq->u16AFTblY[11] = handle->isp_af_cfg->reg_af_tbl_filter11;
        paf_filtersq->u16AFTblY[12] = handle->isp_af_cfg->reg_af_tbl_filter12;
    }
    else
    {
        return -1;
    }

    return 0;
}

int ISP_MOT_StatsEnable(ISP_HAL_HANDLE hnd, MS_BOOL enable)
{
    return 0;
}

int ISP_MOT_SetAttr(ISP_HAL_HANDLE hnd, ISP_MOT_ATTR attr)
{
    return 0;
}

int ISP_HISTO_StatsEnable(ISP_HAL_HANDLE hnd, MS_BOOL enable, int idx)
{
    isp_hal_handle *handle = (isp_hal_handle *)hnd;

    if (idx == 0)
    {
        ISP_REG_WM(handle->isp_sta_cfg, STA_REG_HISTO_WIN0_EN, enable);
    }
    else if (idx == 1)
    {
        ISP_REG_WM(handle->isp_sta_cfg, STA_REG_HISTO_WIN1_EN, enable);
    }
    else
    {
        return -1;
    }

    return 0;
}

int ISP_HISTO_GetStatsEnable(ISP_HAL_HANDLE hnd, MS_BOOL *penable, int idx)
{
    isp_hal_handle *handle = (isp_hal_handle *)hnd;

    if (idx == 0 || idx == 2)
        *penable = handle->isp_sta_cfg->reg_histo_win0_en;
    else if (idx == 1)
        *penable = handle->isp_sta_cfg->reg_histo_win1_en;
    else
        *penable = 0;

    return 0;
}

int ISP_HISTO_GetSourceSelect(ISP_HAL_HANDLE hnd, ISP_HISTO_SOURCE_SELECT *peSource, int idx)
{
    isp_hal_handle *handle = (isp_hal_handle *)hnd;

    *peSource = handle->isp_sta_cfg->reg_isp_histo_in_mode;

    return 0;
}

inline int ISP_HISTO_SourceSelect(ISP_HAL_HANDLE hnd, volatile ISP_HISTO_SOURCE_SELECT eSource)
{
    isp_hal_handle *handle = (isp_hal_handle *)hnd;

    if (eSource < HISTO_SOURCE_FROM_P0_OBC_BF_HDR || eSource > HISTO_SOURCE_FROM_P1_WBG_BF_HDR)
    {
        ISP_HAL_LINE_ERR(3634);
        return -1;
    }

    ISP_REG_WM(handle->isp_sta_cfg, STA_REG_ISP_HISTO_IN_MODE, eSource);

    return 0;
}

int ISP_HISTO_SetAttr(ISP_HAL_HANDLE hnd, ISP_HISTO_ATTR *attr)
{
    u32 temp1;
    u32 temp2;
    u32 temp3;
    isp_hal_handle *handle = (isp_hal_handle *)hnd;

    ISP_REG_WM(handle->isp_sta_cfg, STA_REG_HISTO_ACC_SFT, attr->acc_sft);
    ISP_REG_WM(handle->isp_sta_cfg, STA_REG_HISTO_BLKSIZE_X_M1, attr->u2BlkSize_x - 1);
    ISP_REG_WM(handle->isp_sta_cfg, STA_REG_HISTO_BLKSIZE_Y_M1, attr->u2BlkSize_y - 1);
    ISP_REG_WM(handle->isp_sta_cfg, STA_REG_HISTO_BLKNUM_X_M1, attr->u2BlkNum_x - 1);
    ISP_REG_WM(handle->isp_sta_cfg, STA_REG_HISTO_BLKNUM_Y_M1, attr->u2BlkNum_y - 1);
    ISP_REG_WM(handle->isp_sta_cfg, STA_REG_HISTO_BLK_H_OFFSET, attr->u2Blk_h_offset);
    ISP_REG_WM(handle->isp_sta_cfg, STA_REG_HISTO_BLK_V_OFFSET, attr->u2Blk_v_offset);

    temp1 = ((attr->u2BlkSize_x + 1) >> 1) * (attr->u2BlkSize_y >> 1);
    temp2 = ((attr->u2BlkSize_y + 1) >> 1) * (attr->u2BlkSize_x >> 1);
    temp3 = attr->u2BlkSize_x * attr->u2BlkSize_y - (temp1 + temp2);
    ISP_REG_WM(handle->isp_sta_cfg, STA_REG_HISTO_DIV_A_M1, ((0x10000 + (temp1 >> 1)) / temp1) - 1);
    ISP_REG_WM(handle->isp_sta_cfg, STA_REG_HISTO_DIV_B_M1, ((0x10000 + (temp3 >> 1)) / temp3) - 1);
    ISP_REG_WM(handle->isp_sta_cfg, STA_REG_HISTO_DIV_C_M1, ((0x10000 + (temp2 >> 1)) / temp2) - 1);

    temp1 = (attr->u2BlkSize_x >> 1) * (attr->u2BlkSize_y >> 1);
    temp2 = ((attr->u2BlkSize_x + 1) >> 1) * ((attr->u2BlkSize_y + 1) >> 1);
    temp3 = attr->u2BlkSize_x * attr->u2BlkSize_y - temp1 - temp2;
    ISP_REG_WM(handle->isp_sta_cfg, STA_REG_HISTO_DIV_D_M1, ((0x10000 + (temp1 >> 1)) / temp1) - 1);
    ISP_REG_WM(handle->isp_sta_cfg, STA_REG_HISTO_DIV_E_M1, ((0x10000 + (temp3 >> 1)) / temp3) - 1);
    ISP_REG_WM(handle->isp_sta_cfg, STA_REG_HISTO_DIV_F_M1, ((0x10000 + (temp2 >> 1)) / temp2) - 1);

    return 0;
}

int ISP_HISTO_SetWins(ISP_HAL_HANDLE hnd, ISP_HISTO_WIN *win, int idx)
{
    isp_hal_handle *handle = (isp_hal_handle *)hnd;

    if (idx == 0)
    {
        ISP_REG_WM(handle->isp_sta_cfg, STA_REG_HISTO_STAWIN_X_OFFSET_0, win->u2Stawin_x_offset);
        ISP_REG_WM(handle->isp_sta_cfg, STA_REG_HISTO_STAWIN_X_SIZE_M1_0, win->u2Stawin_x_size - 1);
        ISP_REG_WM(handle->isp_sta_cfg, STA_REG_HISTO_STAWIN_Y_OFFSET_0, win->u2Stawin_y_offset);
        ISP_REG_WM(handle->isp_sta_cfg, STA_REG_HISTO_STAWIN_Y_SIZE_M1_0, win->u2Stawin_y_size - 1);
        ISP_REG_WM(handle->isp_sta_cfg, STA_REG_HISTO_ROI_0_MODE, 1);
    }
    else if (idx == 1)
    {
        ISP_REG_WM(handle->isp_sta_cfg, STA_REG_HISTO_STAWIN_X_OFFSET_1, win->u2Stawin_x_offset);
        ISP_REG_WM(handle->isp_sta_cfg, STA_REG_HISTO_STAWIN_X_SIZE_M1_1, win->u2Stawin_x_size - 1);
        ISP_REG_WM(handle->isp_sta_cfg, STA_REG_HISTO_STAWIN_Y_OFFSET_1, win->u2Stawin_y_offset);
        ISP_REG_WM(handle->isp_sta_cfg, STA_REG_HISTO_STAWIN_Y_SIZE_M1_1, win->u2Stawin_y_size - 1);
        ISP_REG_WM(handle->isp_sta_cfg, STA_REG_HISTO_ROI_1_MODE, 1);
    }
    else
    {
        return -1;
    }

    return 0;
}

int ISP_HISTO_GetWins(ISP_HAL_HANDLE hnd, volatile ISP_HISTO_WIN *win, int idx)
{
    isp_hal_handle *handle = (isp_hal_handle *)hnd;

    if (idx == 0)
    {
        win->u2Stawin_x_offset = handle->isp_sta_cfg->reg_histo_stawin_x_offset_0;
        win->u2Stawin_x_size = handle->isp_sta_cfg->reg_histo_stawin_x_size_m1_0;
        win->u2Stawin_y_offset = handle->isp_sta_cfg->reg_histo_stawin_y_offset_0;
        win->u2Stawin_y_size = handle->isp_sta_cfg->reg_histo_stawin_y_size_m1_0;
    }
    else if (idx == 1)
    {
        win->u2Stawin_x_offset = handle->isp_sta_cfg->reg_histo_stawin_x_offset_1;
        win->u2Stawin_x_size = handle->isp_sta_cfg->reg_histo_stawin_x_size_m1_1;
        win->u2Stawin_y_offset = handle->isp_sta_cfg->reg_histo_stawin_y_offset_1;
        win->u2Stawin_y_size = handle->isp_sta_cfg->reg_histo_stawin_y_size_m1_1;
    }
    else
    {
        return -1;
    }

    return 0;
}

int ISP_HISTO_SetStatsBuf(ISP_HAL_HANDLE hnd, u32 miu_addr)
{
    isp_hal_handle *handle = (isp_hal_handle *)hnd;

    ISP_REG_WM(handle->isp_sta_cfg, STA_REG_HISTO_STATIS_BASE, (miu_addr >> 4) & 0xFFFF);
    ISP_REG_WM(handle->isp_sta_cfg, STA_REG_HISTO_STATIS_BASE_1, (miu_addr >> 20) & 0x7FF);

    return 0;
}

int ISP_RGBIR_StatsEnable(ISP_HAL_HANDLE hnd, MS_BOOL enable)
{
    ISP_REG_WM(ISP_HND(hnd)->isp_rgbir_cfg, RGBIR_REG_RGBIR_EN, enable);
    ISP_REG_WM(ISP_HND(hnd)->isp_rgbir_cfg, RGBIR_REG_MODE4X4, enable);
    ISP_REG_WM(ISP_HND(hnd)->isp_rgbir_cfg, RGBIR_REG_IR_OFFSET_EN, enable);

    ISP_REG_WM(ISP_HND(hnd)->isp_rgbir_cfg, RGBIR_REG_HIST_IR_EN, enable);

    return 0;
}

int ISP_RGBIR_SetAttr(ISP_HAL_HANDLE hnd, ISP_RGBIR_ATTR *attr)
{
    isp_hal_handle *handle = (isp_hal_handle *)hnd;

    ISP_REG_WM(handle->isp_rgbir_cfg, RGBIR_REG_IR_DIR_SCALER, attr->dir_scaler);
    ISP_REG_WM(handle->isp_rgbir_cfg, RGBIR_REG_IR_OFT_CMP_RATIO, attr->oft_cmp_ratio);

    ISP_REG_WM(handle->isp_rgbir_cfg, RGBIR_REG_IR_OFT_RATIO_BY_Y_SHIFT_0, attr->oft_ratio_by_y_shift_0);
    ISP_REG_WM(handle->isp_rgbir_cfg, RGBIR_REG_IR_OFT_RATIO_BY_Y_SHIFT_1, attr->oft_ratio_by_y_shift_1);
    ISP_REG_WM(handle->isp_rgbir_cfg, RGBIR_REG_IR_OFT_RATIO_BY_Y_SHIFT_2, attr->oft_ratio_by_y_shift_2);
    ISP_REG_WM(handle->isp_rgbir_cfg, RGBIR_REG_IR_OFT_RATIO_BY_Y_SHIFT_3, attr->oft_ratio_by_y_shift_3);
    ISP_REG_WM(handle->isp_rgbir_cfg, RGBIR_REG_IR_OFT_RATIO_BY_Y_SHIFT_4, attr->oft_ratio_by_y_shift_4);

    ISP_REG_WM(handle->isp_rgbir_cfg, RGBIR_REG_IR_OFT_R_RATIO_BY_Y_0, attr->oft_r_ratio_by_y_0);
    ISP_REG_WM(handle->isp_rgbir_cfg, RGBIR_REG_IR_OFT_R_RATIO_BY_Y_1, attr->oft_r_ratio_by_y_1);
    ISP_REG_WM(handle->isp_rgbir_cfg, RGBIR_REG_IR_OFT_R_RATIO_BY_Y_2, attr->oft_r_ratio_by_y_2);
    ISP_REG_WM(handle->isp_rgbir_cfg, RGBIR_REG_IR_OFT_R_RATIO_BY_Y_3, attr->oft_r_ratio_by_y_3);
    ISP_REG_WM(handle->isp_rgbir_cfg, RGBIR_REG_IR_OFT_R_RATIO_BY_Y_4, attr->oft_r_ratio_by_y_4);
    ISP_REG_WM(handle->isp_rgbir_cfg, RGBIR_REG_IR_OFT_R_RATIO_BY_Y_5, attr->oft_r_ratio_by_y_5);

    ISP_REG_WM(handle->isp_rgbir_cfg, RGBIR_REG_IR_OFT_G_RATIO_BY_Y_0, attr->oft_g_ratio_by_y_0);
    ISP_REG_WM(handle->isp_rgbir_cfg, RGBIR_REG_IR_OFT_G_RATIO_BY_Y_1, attr->oft_g_ratio_by_y_1);
    ISP_REG_WM(handle->isp_rgbir_cfg, RGBIR_REG_IR_OFT_G_RATIO_BY_Y_2, attr->oft_g_ratio_by_y_2);
    ISP_REG_WM(handle->isp_rgbir_cfg, RGBIR_REG_IR_OFT_G_RATIO_BY_Y_3, attr->oft_g_ratio_by_y_3);
    ISP_REG_WM(handle->isp_rgbir_cfg, RGBIR_REG_IR_OFT_G_RATIO_BY_Y_4, attr->oft_g_ratio_by_y_4);
    ISP_REG_WM(handle->isp_rgbir_cfg, RGBIR_REG_IR_OFT_G_RATIO_BY_Y_5, attr->oft_g_ratio_by_y_5);

    ISP_REG_WM(handle->isp_rgbir_cfg, RGBIR_REG_IR_OFT_B_RATIO_BY_Y_0, attr->oft_b_ratio_by_y_0);
    ISP_REG_WM(handle->isp_rgbir_cfg, RGBIR_REG_IR_OFT_B_RATIO_BY_Y_1, attr->oft_b_ratio_by_y_1);
    ISP_REG_WM(handle->isp_rgbir_cfg, RGBIR_REG_IR_OFT_B_RATIO_BY_Y_2, attr->oft_b_ratio_by_y_2);
    ISP_REG_WM(handle->isp_rgbir_cfg, RGBIR_REG_IR_OFT_B_RATIO_BY_Y_3, attr->oft_b_ratio_by_y_3);
    ISP_REG_WM(handle->isp_rgbir_cfg, RGBIR_REG_IR_OFT_B_RATIO_BY_Y_4, attr->oft_b_ratio_by_y_4);
    ISP_REG_WM(handle->isp_rgbir_cfg, RGBIR_REG_IR_OFT_B_RATIO_BY_Y_5, attr->oft_b_ratio_by_y_5);

    return 0;
}

int ISP_RGBIR_SetWins(ISP_HAL_HANDLE hnd, ISP_RGBIR_WIN *win)
{
    isp_hal_handle *handle = (isp_hal_handle *)hnd;

    ISP_REG_WM(handle->isp_rgbir_cfg, RGBIR_REG_HIST_OFFSETX, win->blk_x_offset);
    ISP_REG_WM(handle->isp_rgbir_cfg, RGBIR_REG_HIST_OFFSETY, win->blk_y_offset);
    ISP_REG_WM(handle->isp_rgbir_cfg, RGBIR_REG_HIST_BLK_WIDTH, win->blk_width);
    ISP_REG_WM(handle->isp_rgbir_cfg, RGBIR_REG_HIST_BLK_HEIGHT, win->blk_height);
    ISP_REG_WM(handle->isp_rgbir_cfg, RGBIR_REG_ROI_OFFSETX, win->roi_x_offset);
    ISP_REG_WM(handle->isp_rgbir_cfg, RGBIR_REG_ROI_OFFSETY, win->roi_y_offset);
    ISP_REG_WM(handle->isp_rgbir_cfg, RGBIR_REG_ROI_SIZEX, win->roi_x_size);
    ISP_REG_WM(handle->isp_rgbir_cfg, RGBIR_REG_ROI_SIZEY, win->roi_y_size);
    ISP_REG_WM(handle->isp_rgbir_cfg, RGBIR_REG_ROI_DIV, win->roi_div);

    return 0;
}

int ISP_RGBIR_GetWins(ISP_HAL_HANDLE hnd, ISP_RGBIR_WIN *win)
{
    isp_hal_handle *handle = (isp_hal_handle *)hnd;

    win->blk_x_offset = handle->isp_rgbir_cfg->reg_hist_offsetx;
    win->blk_y_offset = handle->isp_rgbir_cfg->reg_hist_offsety;
    win->blk_width = handle->isp_rgbir_cfg->reg_hist_blk_width;
    win->blk_height = handle->isp_rgbir_cfg->reg_hist_blk_height;
    win->roi_x_offset = handle->isp_rgbir_cfg->reg_roi_offsetx;
    win->roi_y_offset = handle->isp_rgbir_cfg->reg_roi_offsety;
    win->roi_x_size = handle->isp_rgbir_cfg->reg_roi_sizex;
    win->roi_y_size = handle->isp_rgbir_cfg->reg_roi_sizey;
    win->roi_div = handle->isp_rgbir_cfg->reg_roi_div;

    return 0;
}

int ISP_RGBIR_SetStatsBuf(ISP_HAL_HANDLE hnd, u32 miu_addr)
{
    isp_hal_handle *handle = (isp_hal_handle *)hnd;

    ISP_REG_WM(handle->isp_rgbir_cfg, RGBIR_REG_MIU_BASE_ADDR, (miu_addr >> 4) & 0xFFFF);
    ISP_REG_WM(handle->isp_rgbir_cfg, RGBIR_REG_MIU_BASE_ADDR_1, (miu_addr >> 20) & 0x7FF);

    return 0;
}

int ISP_RGBIR_SetMonitorEnable(ISP_HAL_HANDLE hnd)
{
    ISP_REG_WM(ISP_HND(hnd)->isp_rgbir_cfg, RGBIR_REG_IMONITOR_EN, 1);
    return 0;
}

int ISP_HDR_StatsEnable(ISP_HAL_HANDLE hnd, MS_BOOL enable)
{
    return 0;
}

int ISP_HDR_SetStatsBUF(ISP_HAL_HANDLE hnd, int addr)
{
    return 0;
}

int ISP_ISPDP_GatedClk(ISP_HAL_HANDLE hnd, MS_BOOL enable)
{
    return 0;
}

int ISP_Raw_GatedClk(ISP_HAL_HANDLE hnd, MS_BOOL enable)
{
    return 0;
}

int ISP_Kernel_GatedClk(ISP_HAL_HANDLE hnd, MS_BOOL enable)
{
    return 0;
}

int ISP_LatchMode(ISP_HAL_HANDLE hnd, MS_BOOL enable)
{
    ISP_REG_WM(ISP_HND(hnd)->isp0_cfg, ISP0_REG_LATCH_MODE, enable);
    return 0;
}

int ISP_DPRstEveryVsync(ISP_HAL_HANDLE hnd, MS_BOOL enable)
{
    return 0;
}

int ISP_DisableRawDNClk(ISP_HAL_HANDLE hnd, MS_BOOL enable)
{
    return 0;
}

int ISP_DisableISPDPClk(ISP_HAL_HANDLE hnd, MS_BOOL enable)
{
    return 0;
}

int ISP_EnableRawDNWDMAClk(ISP_HAL_HANDLE hnd, ISP_PIPE_e isp_pipe, MS_BOOL enable)
{
    return 0;
}

int ISP_SetAWBDSPMode(ISP_HAL_HANDLE hnd, ISP_AWBDSP_Mode mode)
{
    return 0;
}

int ISP_GetSenLineCnt(ISP_HAL_HANDLE hnd, int *cnt)
{
    *cnt = ISP_HND(hnd)->isp0_cfg->reg_isp_sensor_line_cnt;
    return 0;
}

int ISP_isISPBusy(ISP_HAL_HANDLE hnd)
{
    return 0;
}

int ISP_isFIFOFull(ISP_HAL_HANDLE hnd)
{
    return 0;
}

u16 ISP_GetFifoMaxValid(ISP_HAL_HANDLE hnd, IspDmaId_e id)
{
    isp_hal_handle *handle = (isp_hal_handle *)hnd;
    u16 u16FifoMaxCnt = 0;

    switch (id)
    {
    case ISP_DMA_PIPE0:
        u16FifoMaxCnt = handle->isp0_cfg->reg_afifo0_maxvalid;
        break;
    case ISP_DMA_PIPE1:
        u16FifoMaxCnt = handle->isp0_cfg->reg_afifo1_maxvalid;
        break;
    case ISP_DMA_PIPE2:
        u16FifoMaxCnt = handle->isp0_cfg->reg_afifo2_maxvalid;
        break;
    case ISP_DMA_PIPE3:
        u16FifoMaxCnt = handle->isp0_cfg->reg_afifo3_maxvalid;
        break;
    default:
        break;
    }

    return u16FifoMaxCnt;
}

int ISP_SetIspOutputLineCountInt(ISP_HAL_HANDLE hnd, ISP_PIPE_e isp_pipe, volatile u32 Line)
{
    if (isp_pipe == ISP_PIPE_0)
    {
        ISP_REG_WM(ISP_HND(hnd)->isp0_cfg, ISP0_REG_SW_SPECIFY_OUT_INT_LINE, (Line < 0x2000) ? Line : 0x1FFF);
    }
    else if (isp_pipe == ISP_PIPE_2)
    {
        ISP_REG_WM(ISP_HND(hnd)->isp0_cfg, ISP0_REG_ISP1_SW_SPECIFY_IN_INT_LINE, ((Line < 0x2000) ? Line : 0x1FFF) - 1);
        ISP_REG_WM(ISP_HND(hnd)->isp0_cfg, ISP0_REG_ISP1_SW_SPECIFY_OUT_INT_LINE, ((Line < 0x2000) ? Line : 0x1FFF) - 1);
    }

    return 0;
}

int ISP_SetLineCountInt0(ISP_HAL_HANDLE hnd, u32 Line)
{
    isp_hal_handle *handle = (isp_hal_handle *)hnd;

    if (Line > 0x1FFF)
        Line = 0x1FFF;

    ISP_REG_WM(handle->isp_gain0_cfg, GAIN0_REG_ISP_OBC_LINE_CNT1, Line);

    return 0;
}

int ISP_SetLineCountInt1(ISP_HAL_HANDLE hnd, u32 Line)
{
    if (Line > 0x1FFF)
        Line = 0x1FFF;
    ISP_REG_WM(ISP_HND(hnd)->isp_gain0_cfg, GAIN0_REG_ISP_OBC_LINE_CNT2, Line);
    return 0;
}

int ISP_SetLineCountInt2(ISP_HAL_HANDLE hnd, u32 Line)
{
    if (Line > 0x1FFF)
        Line = 0x1FFF;
    ISP_REG_WM(ISP_HND(hnd)->isp_gain0_cfg, GAIN0_REG_ISP_OBC_LINE_CNT3, Line);
    return 0;
}

int ISP_SetHDRBufLineCountY(ISP_HAL_HANDLE hnd, u32 Line)
{
    if (Line > 0xFFFF)
        Line = 0xFFFF;
    ISP_REG_WM(ISP_HND(hnd)->isp_hdr_cfg, HDR_REG_HDR_BUF_LINE_Y_DBG, Line);
    return 0;
}

int ISP_SetHDRCoreLineCountY(ISP_HAL_HANDLE hnd, u32 Line)
{
    isp_hal_handle *handle = (isp_hal_handle *)hnd;

    if (Line > 0xFFFF)
        Line = 0xFFFF;

    ISP_REG_WM(handle->isp_hdr_cfg, HDR_REG_HDR_CORE_LINE_Y_DBG, Line);

    return 0;
}

u32 ISP_GetDbgOut(ISP_HAL_HANDLE hnd, u32 mode, u32 mux)
{
    isp_hal_handle *handle = (isp_hal_handle *)hnd;
    u32 ret;
    u16 old;

    old = handle->isp0_cfg->reg_isp_debug_sel;
    handle->isp0_cfg->reg_isp_debug_sel = mode;
    handle->isp0_cfg->reg_isp_debug_mux = mux;
    ret = handle->isp0_cfg->reg_isp_debug + (handle->isp0_cfg->reg_isp_debug_1 << 16);
    handle->isp0_cfg->reg_isp_debug_sel = old;

    return ret;
}

u32 ISP_GetDbgOutLineCnt(ISP_HAL_HANDLE hnd)
{
    return ISP_GetDbgOut(hnd, 0xF, 0);
}

u32 ISP_GetDbgOutPixelCnt(ISP_HAL_HANDLE hnd)
{
    return ISP_GetDbgOut(hnd, 0xE, 0);
}

u32 ISP_GetDbgInputPixelCnt(ISP_HAL_HANDLE hnd)
{
    return ISP_GetDbgOut(hnd, 0xC, 0);
}

inline u32 ISP_GetDbgInputLineCnt(ISP_HAL_HANDLE hnd)
{
    isp_hal_handle *handle = (isp_hal_handle *)hnd;

    return handle->isp0_cfg->reg_isp_input_line_cnt;
}

u32 ISP_GetDbgSclAck(ISP_HAL_HANDLE hnd)
{
    return (ISP_GetDbgOut(hnd, 3, 0) >> 5) & 0x2;
}

u32 ISP_GetDbgRotBaseAddr(ISP_HAL_HANDLE hnd)
{
    isp_hal_handle *handle = (isp_hal_handle *)hnd;

    handle->rot_cfg->reg_rot_debug_out_sel = 5;

    return ISP_GetDbgOut(hnd, 9, 0);
}

u32 ISP_GetDbg3DNRRingIndex(ISP_HAL_HANDLE hnd)
{
    isp_hal_handle *handle = (isp_hal_handle *)hnd;
    volatile Mercury6_reg_isp_3dnr0 *pdnr0;
    u16 old;
    u32 ret;

    pdnr0 = handle->isp_3dnr0_cfg;
    old = pdnr0->reg_3dnr_debug_sel;
    ISP_REG_WM(pdnr0, DNR0_REG_3DNR_DEBUG_SEL, 0x27);
    ret = pdnr0->reg_3dnr_debug_out_1;
    ISP_REG_WM(handle->isp_3dnr0_cfg, DNR0_REG_3DNR_DEBUG_SEL, old);

    return ret >> 6;
}

u32 ISP_GetDbgMiscDone(ISP_HAL_HANDLE hnd)
{
    return ISP_GetDbgOut(hnd, 0xB, 2);
}

int HalIsp_InitReg(ISP_HAL_HANDLE hnd)
{
    isp_hal_handle *handle = (isp_hal_handle *)hnd;

    ISP_REG_WM(handle->isp0_cfg, ISP0_REG_ISP_ICP_ACK_TIE1, 1);
    ISP_REG_WM(handle->isp0_cfg, ISP0_REG_ISP1_ICP_ACK_TIE1, 1);
    ISP_REG_WM(handle->isp0_cfg, ISP0_REG_ISP_IF_HS_MODE_EN, 1);

    ISP_REG_WM(handle->isp_sta_cfg, STA_REG_ISP_AE_IN_MODE, 2);
    ISP_REG_WM(handle->isp_sta_cfg, STA_REG_ISP_AWB_IN_MODE, 2);
    ISP_REG_WM(handle->isp_sta_cfg, STA_REG_ISP_STATIS_P0_EN, 1);
    ISP_REG_WM(handle->isp_sta_cfg, STA_REG_ISP_STATIS_P1_EN, 1);

    HalIspInputMask(hnd, 0, 1);
    HalIspInputMask(hnd, 1, 1);

    ISP_REG_WM(handle->isp0_cfg, ISP0_REG_ISP_SW_YUV2BAY_RSTZ, 0);
    ISP_REG_WM(handle->isp0_cfg, ISP0_REG_ISP_SW_YUV2BAY_RSTZ, 1);
    ISP_REG_WM(handle->isp0_cfg, ISP0_REG_ISP_YUV2BAY_CLK_EN, 1);
    ISP_REG_WM(handle->isp0_cfg, ISP0_REG_ISP_LSC_CLK_EN, 1);

    ISP_REG_WM(handle->isp0_cfg, ISP0_REG_ISP_SW_USED10, 0x5A5A);

    ISP_REG_WM(handle->dma_fbc0_cfg, FBC_REG_FBD0_ENABLE, 0);
    ISP_DmaFbdEnable(hnd, ISP_DMA_PIPE1, 0);
    ISP_DmaFbcVsyncSelection(hnd, E_ISP_FBC_VSYNC_RIU_CTRL);

    ISP_IQ_Init_Cfg(hnd);

    ISP_REG_WM(handle->isp_3dnr4_cfg, DNR4_REG_HIST_RDMA_RREQ_MAX, 0x16);
    ISP_REG_WM(handle->isp_3dnr4_cfg, DNR4_REG_HIST_RDMA_RREQ_THRD, 0x13);

    ISP_RDMAReqBlank(hnd, ISP_DMA_PIPE0, 0x3F);
    ISP_RDMAReqThd(hnd, ISP_DMA_PIPE0, 0x7F);
    ISP_RDMAReqBustNum(hnd, ISP_DMA_PIPE0, 0x20);

    ISP_REG_WM(handle->isp_3dnr0_cfg, DNR0_REG_DNR_HBLANK, 2);
    ISP_REG_WM(handle->isp_3dnr0_cfg, DNR0_REG_REF_WFIFO_TH, 7);
    ISP_REG_WM(handle->isp_3dnr0_cfg, DNR0_REG_HIST_WFIFO_TH, 2);

    return 0;
}

int HalIsp_InitSwIfWdma(ISP_HAL_HANDLE hnd)
{
    u32 pipe;
    isp_hal_handle *handle = (isp_hal_handle *)hnd;

    HalIspInputMask(hnd, 0, 1);
    HalIspInputMask(hnd, 1, 1);

    ISP_REG_WM(handle->isp0_cfg, ISP0_REG_P0H_RAWFETCH_MODE, 1);
    ISP_REG_WM(handle->isp0_cfg, ISP0_REG_P1H_RAWFETCH_MODE, 1);

    ISP_REG_WM(handle->isp0_cfg, ISP0_REG_ISP_SW_AFF0_RSTZ, 0);
    ISP_REG_WM(handle->isp0_cfg, ISP0_REG_ISP_SW_AFF1_RSTZ, 0);
    ISP_REG_WM(handle->isp0_cfg, ISP0_REG_ISP_SW_AFF2_RSTZ, 0);
    ISP_REG_WM(handle->isp0_cfg, ISP0_REG_ISP_SW_AFF3_RSTZ, 0);

    ISP_REG_WM(handle->isp0_cfg, ISP0_REG_ISP_SW_AFF0_RSTZ, 1);
    ISP_REG_WM(handle->isp0_cfg, ISP0_REG_ISP_SW_AFF1_RSTZ, 1);
    ISP_REG_WM(handle->isp0_cfg, ISP0_REG_ISP_SW_AFF2_RSTZ, 1);
    ISP_REG_WM(handle->isp0_cfg, ISP0_REG_ISP_SW_AFF3_RSTZ, 1);

    ISP_REG_WM(handle->isp0_cfg, ISP0_REG_ISP_AFF0_CLK_EN, 1);
    ISP_REG_WM(handle->isp0_cfg, ISP0_REG_ISP_AFF1_CLK_EN, 1);
    ISP_REG_WM(handle->isp0_cfg, ISP0_REG_ISP_AFF2_CLK_EN, 1);
    ISP_REG_WM(handle->isp0_cfg, ISP0_REG_ISP_AFF3_CLK_EN, 1);

    ISP_REG_WM(handle->isp1_cfg, ISP1_REG_SRCP0_AFF_SEL, 4);
    ISP_REG_WM(handle->isp1_cfg, ISP1_REG_SRCP0_VC_SEL, 3);
    ISP_REG_WM(handle->isp1_cfg, ISP1_REG_SRCP1_AFF_SEL, 4);
    ISP_REG_WM(handle->isp1_cfg, ISP1_REG_SRCP1_VC_SEL, 3);
    ISP_REG_WM(handle->isp1_cfg, ISP1_REG_SRCP2_AFF_SEL, 4);
    ISP_REG_WM(handle->isp1_cfg, ISP1_REG_SRCP2_VC_SEL, 3);
    ISP_REG_WM(handle->isp1_cfg, ISP1_REG_SRCP3_AFF_SEL, 4);
    ISP_REG_WM(handle->isp1_cfg, ISP1_REG_SRCP3_VC_SEL, 3);
    ISP_REG_WM(handle->isp1_cfg, ISP1_REG_SRCP4_AFF_SEL, 4);
    ISP_REG_WM(handle->isp1_cfg, ISP1_REG_SRCP4_VC_SEL, 3);
    ISP_REG_WM(handle->isp1_cfg, ISP1_REG_SRCP5_AFF_SEL, 4);
    ISP_REG_WM(handle->isp1_cfg, ISP1_REG_SRCP5_VC_SEL, 3);
    ISP_REG_WM(handle->isp1_cfg, ISP1_REG_SRCP6_AFF_SEL, 4);
    ISP_REG_WM(handle->isp1_cfg, ISP1_REG_SRCP6_VC_SEL, 3);
    ISP_REG_WM(handle->isp1_cfg, ISP1_REG_SRCP7_AFF_SEL, 4);
    ISP_REG_WM(handle->isp1_cfg, ISP1_REG_SRCP7_VC_SEL, 3);

    ISP_REG_WM(handle->isp0_cfg, ISP0_REG_ISP_DUMMY0, 0x300);
    ISP_REG_WM(handle->isp0_cfg, ISP0_REG_ISP_DUMMY1, 0x1);
    ISP_REG_WM(handle->isp0_cfg, ISP0_REG_ISP_DUMMY2, 0xFF);
    ISP_REG_WM(handle->isp0_cfg, ISP0_REG_ISP_DUMMY3, 0xF);

    ISP_WDMASetDummyConfig(hnd, ISP_DMA_PIPE0, 0x8010);
    ISP_WDMASetDummyConfig(hnd, ISP_DMA_PIPE1, 0x8010);
    ISP_WDMASetDummyConfig(hnd, ISP_DMA_PIPE2, 0x8010);
    ISP_WDMASetDummyConfig(hnd, ISP_DMA_PIPE3, 0x8010);
    ISP_WDMASetDummyConfig(hnd, ISP_DMA_PIPE4, 0x8010);
    ISP_WDMASetDummyConfig(hnd, ISP_DMA_PIPE5, 0x8010);
    ISP_WDMASetDummyConfig(hnd, ISP_DMA_PIPE6, 0x8010);
    ISP_WDMASetDummyConfig(hnd, ISP_DMA_PIPE7, 0x8010);
    ISP_WDMASetDummyConfig(hnd, ISP_DMA_PIPE8, 0x8010);
    ISP_WDMASetDummyConfig(hnd, ISP_DMA_PIPE9, 0x8010);
    ISP_WDMASetDummyConfig(hnd, ISP_DMA_PIPE10, 0x8010);
    ISP_WDMASetDummyConfig(hnd, ISP_DMA_PIPE11, 0x8010);
    ISP_WDMASetDummyConfig(hnd, ISP_DMA_PIPE12, 0x8010);
    ISP_WDMASetDummyConfig(hnd, ISP_DMA_PIPE13, 0x8010);
    ISP_WDMASetDummyConfig(hnd, ISP_DMA_PIPE14, 0x8010);
    ISP_WDMASetDummyConfig(hnd, ISP_DMA_PIPE15, 0x8010);

    ISP_DmaFbcEnable(hnd, ISP_DMA_PIPE0, 0);
    ISP_DmaFbcEnable(hnd, ISP_DMA_PIPE1, 0);
    ISP_DmaFbcEnable(hnd, ISP_DMA_PIPE2, 0);
    ISP_DmaFbcEnable(hnd, ISP_DMA_PIPE3, 0);
    ISP_DmaFbcEnable(hnd, ISP_DMA_PIPE4, 0);
    ISP_DmaFbcEnable(hnd, ISP_DMA_PIPE5, 0);
    ISP_DmaFbcEnable(hnd, ISP_DMA_PIPE6, 0);
    ISP_DmaFbcEnable(hnd, ISP_DMA_PIPE7, 0);
    ISP_DmaFbcEnable(hnd, ISP_DMA_PIPE8, 0);
    ISP_DmaFbcEnable(hnd, ISP_DMA_PIPE9, 0);
    ISP_DmaFbcEnable(hnd, ISP_DMA_PIPE10, 0);
    ISP_DmaFbcEnable(hnd, ISP_DMA_PIPE11, 0);
    ISP_DmaFbcEnable(hnd, ISP_DMA_PIPE12, 0);
    ISP_DmaFbcEnable(hnd, ISP_DMA_PIPE13, 0);
    ISP_DmaFbcEnable(hnd, ISP_DMA_PIPE14, 0);
    ISP_DmaFbcEnable(hnd, ISP_DMA_PIPE15, 0);

    ISP_InterfaceClkEnable(hnd, ISP_PIPE_0, 1);
    ISP_InterfaceClkEnable(hnd, ISP_PIPE_1, 1);
    ISP_InterfaceClkEnable(hnd, ISP_PIPE_2, 1);

    for (pipe = 0; pipe < ISP_PIPE_MAX; pipe++)
    {
        ISP_IrqResetSwIf(hnd, pipe, 1);
        ISP_IrqResetSwIf(hnd, pipe, 0);
    }

    ISP_IrqResetIp(hnd, 0x10);

    return 0;
}

int HalIsp_DeinitSwIfWdma(ISP_HAL_HANDLE hnd)
{
    u32 pipe;

    ISP_IrqResetIp(hnd, 0x10);

    for (pipe = 0; pipe < ISP_PIPE_MAX; pipe++)
    {
        ISP_IrqResetSwIf(hnd, pipe, 1);
        ISP_IrqResetSwIf(hnd, pipe, 0);
    }

    ISP_InterfaceClkEnable(hnd, ISP_PIPE_0, 0);
    ISP_InterfaceClkEnable(hnd, ISP_PIPE_1, 0);
    ISP_InterfaceClkEnable(hnd, ISP_PIPE_2, 0);

    return 0;
}

MS_BOOL HalIsp_IsFrameMode(ISP_HAL_HANDLE hnd)
{
    isp_hal_handle *handle = (isp_hal_handle *)hnd;

    return handle->isp0_cfg->reg_p0h_rawfetch_mode;
}

int ISP_WdmaEnable(ISP_HAL_HANDLE hnd, IspDmaId_e id, MS_BOOL enable, MS_BOOL bForceRiuEn)
{
    volatile Mercury6_reg_isp_dma0 *dma = ISP_WDMABase(hnd, id);

    if (bForceRiuEn)
        dma->reg_isp_wdma_en = enable ? 1 : 0;
    else
        ISP_REG_WM(dma, DMA0_REG_ISP_WDMA_EN, enable);

    return 0;
}

u32 ISP_VDOSInit(ISP_HAL_HANDLE hnd)
{
    return 0;
}

int ISP_RAW_Store_Mode(ISP_HAL_HANDLE hnd, IspDmaId_e eIspDmaId, ISP_DMA_POSITION_e eIspDmaPos, unsigned int nMode)
{
    switch (eIspDmaId)
    {
    case ISP_DMA_PIPE0:
        ISP_REG_WM(ISP_HND(hnd)->isp0_cfg, ISP0_REG_P0H_RAWSTORE_MODE, (eIspDmaPos == ISP_DMA_POSITION_HEAD) ? nMode : 0);
        break;
    case ISP_DMA_PIPE1:
        ISP_REG_WM(ISP_HND(hnd)->isp0_cfg, ISP0_REG_P1H_RAWSTORE_MODE, (eIspDmaPos == ISP_DMA_POSITION_HEAD) ? nMode : 0);
        break;
    case ISP_DMA_PIPE2:
        ISP_REG_WM(ISP_HND(hnd)->isp0_cfg, ISP0_REG_P2H_RAWSTORE_MODE, (eIspDmaPos == ISP_DMA_POSITION_HEAD) ? nMode : 0);
        break;
    case ISP_DMA_PIPE3:
        ISP_REG_WM(ISP_HND(hnd)->isp0_cfg, ISP0_REG_P3H_RAWSTORE_MODE, (eIspDmaPos == ISP_DMA_POSITION_HEAD) ? nMode : 0);
        break;
    case ISP_DMA_PIPE4:
        ISP_REG_WM(ISP_HND(hnd)->isp0_cfg, ISP0_REG_P4H_RAWSTORE_MODE, (eIspDmaPos == ISP_DMA_POSITION_HEAD) ? nMode : 0);
        break;
    case ISP_DMA_PIPE5:
        ISP_REG_WM(ISP_HND(hnd)->isp0_cfg, ISP0_REG_P5H_RAWSTORE_MODE, (eIspDmaPos == ISP_DMA_POSITION_HEAD) ? nMode : 0);
        break;
    case ISP_DMA_PIPE6:
        ISP_REG_WM(ISP_HND(hnd)->isp0_cfg, ISP0_REG_P6H_RAWSTORE_MODE, (eIspDmaPos == ISP_DMA_POSITION_HEAD) ? nMode : 0);
        break;
    case ISP_DMA_PIPE7:
        ISP_REG_WM(ISP_HND(hnd)->isp0_cfg, ISP0_REG_P7H_RAWSTORE_MODE, (eIspDmaPos == ISP_DMA_POSITION_HEAD) ? nMode : 0);
        break;
    case ISP_DMA_PIPE8:
        ISP_REG_WM(ISP_HND(hnd)->isp0_cfg, ISP0_REG_P8H_RAWSTORE_MODE, (eIspDmaPos == ISP_DMA_POSITION_HEAD) ? nMode : 0);
        break;
    case ISP_DMA_PIPE9:
        ISP_REG_WM(ISP_HND(hnd)->isp0_cfg, ISP0_REG_P9H_RAWSTORE_MODE, (eIspDmaPos == ISP_DMA_POSITION_HEAD) ? nMode : 0);
        break;
    case ISP_DMA_PIPE10:
        ISP_REG_WM(ISP_HND(hnd)->isp0_cfg, ISP0_REG_P10H_RAWSTORE_MODE, (eIspDmaPos == ISP_DMA_POSITION_HEAD) ? nMode : 0);
        break;
    case ISP_DMA_PIPE11:
        ISP_REG_WM(ISP_HND(hnd)->isp0_cfg, ISP0_REG_P11H_RAWSTORE_MODE, (eIspDmaPos == ISP_DMA_POSITION_HEAD) ? nMode : 0);
        break;
    case ISP_DMA_PIPE12:
        ISP_REG_WM(ISP_HND(hnd)->isp0_cfg, ISP0_REG_P12H_RAWSTORE_MODE, (eIspDmaPos == ISP_DMA_POSITION_HEAD) ? nMode : 0);
        break;
    case ISP_DMA_PIPE13:
        ISP_REG_WM(ISP_HND(hnd)->isp0_cfg, ISP0_REG_P13H_RAWSTORE_MODE, (eIspDmaPos == ISP_DMA_POSITION_HEAD) ? nMode : 0);
        break;
    case ISP_DMA_PIPE14:
        ISP_REG_WM(ISP_HND(hnd)->isp0_cfg, ISP0_REG_P14H_RAWSTORE_MODE, (eIspDmaPos == ISP_DMA_POSITION_HEAD) ? nMode : 0);
        break;
    case ISP_DMA_PIPE15:
        ISP_REG_WM(ISP_HND(hnd)->isp0_cfg, ISP0_REG_P15H_RAWSTORE_MODE, (eIspDmaPos == ISP_DMA_POSITION_HEAD) ? nMode : 0);
        break;
    default:
        break;
    }

    return 0;
}

int ISP_RAW_Fetch_Mode(ISP_HAL_HANDLE hnd, IspDmaId_e eIspDmaId, ISP_DMA_POSITION_e eIspDmaPos, u32 nMode)
{
    switch (eIspDmaId)
    {
    case ISP_DMA_PIPE0:
        ISP_REG_WM(ISP_HND(hnd)->isp0_cfg, ISP0_REG_P0H_RAWFETCH_MODE, (eIspDmaPos == ISP_DMA_POSITION_HEAD) ? nMode : 0);
        if (nMode)
            ISP_REG_WM(ISP_HND(hnd)->isp0_cfg, ISP0_REG_P1H_RAWFETCH_MODE, (eIspDmaPos == ISP_DMA_POSITION_HEAD) ? nMode : 0);
        break;
    case ISP_DMA_PIPE1:
        ISP_REG_WM(ISP_HND(hnd)->isp0_cfg, ISP0_REG_P1H_RAWFETCH_MODE, (eIspDmaPos == ISP_DMA_POSITION_HEAD) ? nMode : 0);
        break;
    default:
        break;
    }

    return 0;
}

int ISP_4Pixel_Data_Pak_AtMsb_To_Wdma(ISP_HAL_HANDLE hnd, IspDmaId_e eIspDmaId, MS_BOOL enable)
{
    switch (eIspDmaId)
    {
    case ISP_DMA_PIPE0:
        ISP_REG_WM(ISP_HND(hnd)->dma_fbc0_cfg, FBC_REG_P0_DMA_PK_MSB, enable);
        break;
    case ISP_DMA_PIPE1:
        ISP_REG_WM(ISP_HND(hnd)->dma_fbc0_cfg, FBC_REG_P1_DMA_PK_MSB, enable);
        break;
    case ISP_DMA_PIPE2:
        ISP_REG_WM(ISP_HND(hnd)->dma_fbc0_cfg, FBC_REG_P2_DMA_PK_MSB, enable);
        break;
    case ISP_DMA_PIPE3:
        ISP_REG_WM(ISP_HND(hnd)->dma_fbc0_cfg, FBC_REG_P3_DMA_PK_MSB, enable);
        break;
    case ISP_DMA_PIPE4:
        ISP_REG_WM(ISP_HND(hnd)->dma_fbc1_cfg, FBC_REG_P0_DMA_PK_MSB, enable);
        break;
    case ISP_DMA_PIPE5:
        ISP_REG_WM(ISP_HND(hnd)->dma_fbc1_cfg, FBC_REG_P1_DMA_PK_MSB, enable);
        break;
    case ISP_DMA_PIPE6:
        ISP_REG_WM(ISP_HND(hnd)->dma_fbc1_cfg, FBC_REG_P2_DMA_PK_MSB, enable);
        break;
    case ISP_DMA_PIPE7:
        ISP_REG_WM(ISP_HND(hnd)->dma_fbc1_cfg, FBC_REG_P3_DMA_PK_MSB, enable);
        break;
    case ISP_DMA_PIPE8:
        ISP_REG_WM(ISP_HND(hnd)->dma_fbc2_cfg, FBC_REG_P0_DMA_PK_MSB, enable);
        break;
    case ISP_DMA_PIPE9:
        ISP_REG_WM(ISP_HND(hnd)->dma_fbc2_cfg, FBC_REG_P1_DMA_PK_MSB, enable);
        break;
    case ISP_DMA_PIPE10:
        ISP_REG_WM(ISP_HND(hnd)->dma_fbc2_cfg, FBC_REG_P2_DMA_PK_MSB, enable);
        break;
    case ISP_DMA_PIPE11:
        ISP_REG_WM(ISP_HND(hnd)->dma_fbc2_cfg, FBC_REG_P3_DMA_PK_MSB, enable);
        break;
    case ISP_DMA_PIPE12:
        ISP_REG_WM(ISP_HND(hnd)->dma_fbc3_cfg, FBC_REG_P0_DMA_PK_MSB, enable);
        break;
    case ISP_DMA_PIPE13:
        ISP_REG_WM(ISP_HND(hnd)->dma_fbc3_cfg, FBC_REG_P1_DMA_PK_MSB, enable);
        break;
    case ISP_DMA_PIPE14:
        ISP_REG_WM(ISP_HND(hnd)->dma_fbc3_cfg, FBC_REG_P2_DMA_PK_MSB, enable);
        break;
    case ISP_DMA_PIPE15:
        ISP_REG_WM(ISP_HND(hnd)->dma_fbc3_cfg, FBC_REG_P3_DMA_PK_MSB, enable);
        break;
    default:
        break;
    }

    return 0;
}

int ISP_Gamma16to12_Enable(ISP_HAL_HANDLE hnd, MS_BOOL enable)
{
    isp_hal_handle *handle = (isp_hal_handle *)hnd;

    ISP_REG_WM(handle->isp_log_cfg, LOG_REG_GAMMA16TO12_EN, enable);

    return 0;
}

int ISP_EnableISP_HDR(ISP_HAL_HANDLE hnd, MS_BOOL enable)
{
    isp_hal_handle *handle = (isp_hal_handle *)hnd;
    MS_BOOL bDblBufBackup;

    if (enable)
    {
        ISP_REG_WM(handle->isp0_cfg, ISP0_REG_ISP_HDR_CLK_EN, 1);
        ISP_REG_WM(handle->isp0_cfg, ISP0_REG_ISP_HDR_GATED_CLK_EN, 0);

        ISP_REG_WM(handle->isp_hdr_cfg, HDR_REG_HDR_EN, 1);
    }
    else
    {
        bDblBufBackup = handle->isp0_cfg->reg_load_reg;
        ISP_REG_WM(handle->isp0_cfg, ISP0_REG_LOAD_REG, 1);
        ISP_REG_WM(handle->isp_hdr_cfg, HDR_REG_HDR_EN, 0);
        ISP_REG_WM(handle->isp0_cfg, ISP0_REG_LOAD_REG, bDblBufBackup);

        ISP_REG_WM(handle->isp0_cfg, ISP0_REG_ISP_HDR_CLK_EN, 0);
        ISP_REG_WM(handle->isp0_cfg, ISP0_REG_ISP_HDR_GATED_CLK_EN, 1);
    }

    return 0;
}

int ISP_StatisticsMloadMiuSel(ISP_HAL_HANDLE hnd, u16 statistics_mload_miu_sel)
{
    return 0;
}

int ISP_Statistics1MiuSel(ISP_HAL_HANDLE hnd, u16 statistics1_miu_sel)
{
    return 0;
}

int ISP_RDMAMiuSel(ISP_HAL_HANDLE hnd, IspDmaId_e id, u16 rdma_miu_sel)
{
    volatile Mercury6_reg_isp_dma1 *dma = ISP_RDMABase(hnd, id);

    ISP_REG_WM(dma, DMA1_REG_ISP_RDMA_MIU_SEL, (rdma_miu_sel > 3) ? 3 : rdma_miu_sel);

    return 0;
}

int ISP_RDMABaseAddrEx(ISP_HAL_HANDLE hnd, IspDmaId_e id, unsigned int addr, u16 frame_index)
{
    volatile Mercury6_reg_isp_dma1 *dma = ISP_RDMABase(hnd, id);

    if (addr & 0x80000000)
        return -1;

    switch (frame_index)
    {
    case 0:
        ISP_REG_WM(dma, DMA1_REG_ISP_RDMA_BASE0, (addr >> 4) & 0xFFFF);
        ISP_REG_WM(dma, DMA1_REG_ISP_RDMA_BASE0_1, addr >> 20);
        break;
    case 1:
        ISP_REG_WM(dma, DMA1_REG_ISP_RDMA_BASE1, (addr >> 4) & 0xFFFF);
        ISP_REG_WM(dma, DMA1_REG_ISP_RDMA_BASE1_1, addr >> 20);
        break;
    default:
        return -1;
    }

    return 0;
}

int ISP_RDMASetCurrentFrameIndex(ISP_HAL_HANDLE hnd, IspDmaId_e id, u16 frame_index)
{
    volatile Mercury6_reg_isp_dma1 *dma = ISP_RDMABase(hnd, id);

    ISP_REG_WM(dma, DMA1_REG_ISP_RDMA_FIDX, frame_index ? 1 : 0);

    return 0;
}

int ISP_RDMASetFrameIndexMode(ISP_HAL_HANDLE hnd, IspDmaId_e id, u16 frame_index_mode)
{
    volatile Mercury6_reg_isp_dma1 *dma = ISP_RDMABase(hnd, id);

    ISP_REG_WM(dma, DMA1_REG_ISP_RDMA_FIDX_MD, frame_index_mode ? 1 : 0);

    return 0;
}

int ISP_RDMAStartLineCntThreshold(ISP_HAL_HANDLE hnd, IspDmaId_e id, u16 line_cnt_thres)
{
    volatile Mercury6_reg_isp_dma1 *dma = ISP_RDMABase(hnd, id);

    ISP_REG_WM(dma, DMA1_REG_ROLL_RLCNT_TH, (line_cnt_thres > 3) ? 3 : line_cnt_thres);

    return 0;
}

int ISP_RdmaVsyncFromLineOrExt(ISP_HAL_HANDLE hnd, IspDmaId_e id, u16 ext_or_line_num)
{
    volatile Mercury6_reg_isp_dma1 *dma = ISP_RDMABase(hnd, id);

    ISP_REG_WM(dma, DMA1_REG_VS_SELWDMA, ext_or_line_num ? 1 : 0);

    return 0;
}

int ISP_RdmaAutoTriggerModeSelect(ISP_HAL_HANDLE hnd, IspDmaId_e id, u16 auto_trigger_mode_sel)
{
    isp_hal_handle *handle = (isp_hal_handle *)hnd;

    switch (id)
    {
    case ISP_DMA_PIPE0:
        ISP_REG_WM(handle->isp0_cfg, ISP0_REG_P0H_AUTO_TRIGGER_SEL, (auto_trigger_mode_sel > 0xF) ? 0xF : auto_trigger_mode_sel);
        break;
    case ISP_DMA_PIPE1:
        ISP_REG_WM(handle->isp0_cfg, ISP0_REG_P1H_AUTO_TRIGGER_SEL, (auto_trigger_mode_sel > 0xF) ? 0xF : auto_trigger_mode_sel);
        break;
    default:
        if (IspLogGetEn() & 0x1)
            CamOsPrintf("ISP_DMA %d does not exist.\n", id);
        return -1;
    }

    return 0;
}

int ISP_WDMAMiuSel(ISP_HAL_HANDLE hnd, IspDmaId_e id, u16 wdma_miu_sel)
{
    volatile Mercury6_reg_isp_dma0 *dma = ISP_WDMABase(hnd, id);

    ISP_REG_WM(dma, DMA0_REG_ISP_WDMA_MIU_SEL, (wdma_miu_sel > 3) ? 3 : wdma_miu_sel);

    return 0;
}

int ISP_WDMABaseAddrEx(ISP_HAL_HANDLE hnd, IspDmaId_e id, unsigned int addr, u16 frame_index)
{
    volatile Mercury6_reg_isp_dma0 *dma = ISP_WDMABase(hnd, id);

    if (addr & 0x80000000)
        return -1;

    switch (frame_index)
    {
    case 0:
        ISP_REG_WM(dma, DMA0_REG_ISP_WDMA_BASE0, (addr >> 4) & 0xFFFF);
        ISP_REG_WM(dma, DMA0_REG_ISP_WDMA_BASE0_1, addr >> 20);
        ISP_REG_WM(dma, DMA0_REG_ISP_WDMA_SKIP0, ((addr >> 4) == 0) ? 1 : 0);
        break;
    case 1:
        ISP_REG_WM(dma, DMA0_REG_ISP_WDMA_BASE1, (addr >> 4) & 0xFFFF);
        ISP_REG_WM(dma, DMA0_REG_ISP_WDMA_BASE1_1, addr >> 20);
        ISP_REG_WM(dma, DMA0_REG_ISP_WDMA_SKIP1, ((addr >> 4) == 0) ? 1 : 0);
        break;
    default:
        return -1;
    }

    return 0;
}

int ISP_WDMASetCurrentFrameIndex(ISP_HAL_HANDLE hnd, IspDmaId_e id, u16 frame_index)
{
    volatile Mercury6_reg_isp_dma0 *dma = ISP_WDMABase(hnd, id);

    ISP_REG_WM(dma, DMA0_REG_ISP_WDMA_FIDX, frame_index ? 1 : 0);

    return 0;
}

int ISP_WDMASetFrameIndexMode(ISP_HAL_HANDLE hnd, IspDmaId_e id, u16 frame_index_mode)
{
    volatile Mercury6_reg_isp_dma0 *dma = ISP_WDMABase(hnd, id);

    ISP_REG_WM(dma, DMA0_REG_ISP_WDMA_FIDX_MD, frame_index_mode ? 1 : 0);

    return 0;
}

int ISP_WDMAStartLineCntThreshold(ISP_HAL_HANDLE hnd, IspDmaId_e id, u16 line_cnt_thres)
{
    volatile Mercury6_reg_isp_dma0 *dma = ISP_WDMABase(hnd, id);

    ISP_REG_WM(dma, DMA0_REG_ROLL_WLCNT_TH, (line_cnt_thres > 3) ? 3 : line_cnt_thres);

    return 0;
}

int ISP_WdmaGenVsyncLineToRdma(ISP_HAL_HANDLE hnd, IspDmaId_e id, u16 vsync_line)
{
    volatile Mercury6_reg_isp_dma0 *dma = ISP_WDMABase(hnd, id);

    ISP_REG_WM(dma, DMA0_REG_ISP_WDMA_VSLINE, vsync_line);

    return 0;
}

int ISP_InputImageResolution(ISP_HAL_HANDLE hnd, ISP_PIPE_e isp_pipe, u16 in_width, u16 in_height)
{
    isp_handle_t *handle = (isp_handle_t *)hnd;

    switch (isp_pipe)
    {
    case ISP_PIPE_0:
        ISP_REG_WM(handle->isp1_cfg, ISP1_REG_P0_WIDTH_M1, in_width);
        ISP_REG_WM(handle->isp1_cfg, ISP1_REG_P0_HEIGHT_M1, in_height);
        break;
    case ISP_PIPE_1:
        ISP_REG_WM(handle->isp1_cfg, ISP1_REG_P1_WIDTH_M1, in_width);
        ISP_REG_WM(handle->isp1_cfg, ISP1_REG_P1_HEIGHT_M1, in_height);
        break;
    case ISP_PIPE_2:
        ISP_REG_WM(handle->isp1_cfg, ISP1_REG_P2_AFIFO_X_SIZE_M1, in_width);
        ISP_REG_WM(handle->isp1_cfg, ISP1_REG_P2_AFIFO_Y_SIZE_M1, in_height);
        break;
    default:
        break;
    }

    return 0;
}

int ISP_DNRPreHistDsSelect(ISP_HAL_HANDLE hnd, u32 dnr_engine, IspDNRPreHistDS_e ePreHistDSMode)
{
    isp_handle_t *handle = (isp_handle_t *)hnd;
    u8 select;

    switch (ePreHistDSMode)
    {
    case E_ISP_DNR_PREHIST_DS_1_2:
        select = 1;
        break;
    case E_ISP_DNR_PREHIST_DS_1_4:
        select = 2;
        break;
    case E_ISP_DNR_PREHIST_DS_1_8:
        select = 3;
        break;
    case E_ISP_DNR_PREHIST_DS_1_1:
    default:
        select = 0;
        break;
    }

    ISP_REG_WM(handle->isp_3dnr0_cfg, DNR0_REG_DS_PREHIST_SEL, select);

    return 0;
}

int ISP_DNRSetRdmaConfig(ISP_HAL_HANDLE hnd, u32 dnr_engine, u16 u16Width, u16 u16Height, Isp3DNRCompressLevel_e dnr_comp_level, IspDNRPreHistDS_e ePreHistDSMode, u8 u8ReqThrd, u8 u8ReqMax)
{
    isp_handle_t *handle = (isp_handle_t *)hnd;
    u16 u16RefPitch;
    u16 u16HistPitch;
    u16 u16RefReqNum;
    u16 u16HistReqNum;
    u16 u16DSNum = u16Width;

    if (dnr_comp_level == eIsp3DNRCompressLevel_2)
    {
        u16RefPitch = (u16Width + 7) >> 3;
    }
    else
    {
        u16RefPitch = (u16Width + 4) / 5;
    }

    switch (ePreHistDSMode)
    {
    case E_ISP_DNR_PREHIST_DS_1_2:
        u16DSNum = (u16Width >> 1) + 1;
        break;
    case E_ISP_DNR_PREHIST_DS_1_4:
        u16DSNum = ((u16Width + 2) >> 2) + 1;
        break;
    case E_ISP_DNR_PREHIST_DS_1_8:
        u16DSNum = ((u16Width + 6) >> 3) + 1;
        break;
    default:
        break;
    }

    u16HistPitch = (u16DSNum + 31) >> 5;
    u16RefReqNum = u16RefPitch;
    u16HistReqNum = u16HistPitch;

    ISP_REG_WM(handle->isp_3dnr4_cfg, DNR4_REG_REF_RDMA_HEIGHT_M1, (((u16Height >> 1) - 1) > 0x1FFF) ? 0x1FFF : ((u16Height >> 1) - 1));
    ISP_REG_WM(handle->isp_3dnr4_cfg, DNR4_REG_REF_RDMA_PITCH, (u16RefPitch > 0x1FFF) ? 0x1FFF : u16RefPitch);
    ISP_REG_WM(handle->isp_3dnr4_cfg, DNR4_REG_REF_RDMA_RREQ_NUM, (u16RefReqNum > 0x7FF) ? 0x7FF : u16RefReqNum);

    ISP_REG_WM(handle->isp_3dnr4_cfg, DNR4_REG_REF_RDMA_RREQ_THRD, u8ReqThrd);
    ISP_REG_WM(handle->isp_3dnr4_cfg, DNR4_REG_REF_RDMA_RREQ_MAX, u8ReqMax - 2);

    ISP_REG_WM(handle->isp_3dnr4_cfg, DNR4_REG_HIST_RDMA_HEIGHT_M1, ((u16Height - 1) > 0x1FFF) ? 0x1FFF : (u16Height - 1));
    ISP_REG_WM(handle->isp_3dnr4_cfg, DNR4_REG_HIST_RDMA_PITCH, u16HistPitch);
    ISP_REG_WM(handle->isp_3dnr4_cfg, DNR4_REG_HIST_RDMA_RREQ_NUM, (u16HistReqNum > 0x7FF) ? 0x7FF : u16HistReqNum);

    return 0;
}

int ISP_DNRSetWdmaConfig(ISP_HAL_HANDLE hnd, u32 dnr_engine, u16 u16Width, u16 u16Height, Isp3DNRCompressLevel_e dnr_comp_level, IspDNRPreHistDS_e ePreHistDSMode, u8 u8ReqThrd, u8 u8ReqMax)
{
    isp_handle_t *handle = (isp_handle_t *)hnd;
    u16 u16RefPitch;
    u16 u16HistPitch;
    u16 u16RefReqNum;
    u16 u16HistReqNum;
    u16 u16DSNum = u16Width;

    if (dnr_comp_level == eIsp3DNRCompressLevel_2)
    {
        u16RefPitch = (u16Width + 7) >> 3;
    }
    else
    {
        u16RefPitch = (u16Width + 4) / 5;
    }

    switch (ePreHistDSMode)
    {
    case E_ISP_DNR_PREHIST_DS_1_2:
        u16DSNum = (u16Width >> 1) + 1;
        break;
    case E_ISP_DNR_PREHIST_DS_1_4:
        u16DSNum = ((u16Width + 2) >> 2) + 1;
        break;
    case E_ISP_DNR_PREHIST_DS_1_8:
        u16DSNum = ((u16Width + 6) >> 3) + 1;
        break;
    default:
        break;
    }

    u16HistPitch = (u16DSNum + 31) >> 5;
    u16RefReqNum = u16RefPitch;
    u16HistReqNum = u16HistPitch;

    ISP_REG_WM(handle->isp_3dnr5_cfg, DNR5_REG_REF_WDMA_PITCH, (u16RefPitch > 0x1FFF) ? 0x1FFF : u16RefPitch);
    ISP_REG_WM(handle->isp_3dnr5_cfg, DNR5_REG_REF_WDMA_WREQ_NUM, u16RefReqNum);

    ISP_REG_WM(handle->isp_3dnr5_cfg, DNR5_REG_REF_WDMA_WREQ_THRD, u8ReqThrd);
    ISP_REG_WM(handle->isp_3dnr5_cfg, DNR5_REG_REF_WDMA_WREQ_MAX, u8ReqMax - 2);

    ISP_REG_WM(handle->isp_3dnr5_cfg, DNR5_REG_HIST_WDMA_PITCH, u16HistPitch);
    ISP_REG_WM(handle->isp_3dnr5_cfg, DNR5_REG_HIST_WDMA_WREQ_NUM, u16HistReqNum);

    return 0;
}

int ISP_DNRSetInputImageResolution(ISP_HAL_HANDLE hnd, u32 dnr_engine, u16 u16Width, u16 u16Height)
{
    isp_handle_t *handle = (isp_handle_t *)hnd;

    ISP_REG_WM(handle->isp_3dnr0_cfg, DNR0_REG_SRC_WIDTH, (u16Width > 0xFFF) ? 0xFFF : u16Width);
    ISP_REG_WM(handle->isp_3dnr0_cfg, DNR0_REG_SRC_HEIGHT, (u16Height > 0xFFF) ? 0xFFF : u16Height);

    return 0;
}

int ISP_DNRSetBayerFmt(ISP_HAL_HANDLE hnd, u32 dnr_engine, SEN_BAYER bayer)
{
    isp_handle_t *handle = (isp_handle_t *)hnd;
    u8 bayer_type;

    switch (bayer)
    {
    case BAYER_GR:
        bayer_type = 1;
        break;
    case BAYER_BG:
        bayer_type = 3;
        break;
    case BAYER_GB:
        bayer_type = 2;
        break;
    case BAYER_RG:
    default:
        bayer_type = 0;
        break;
    }

    ISP_REG_WM(handle->isp_3dnr0_cfg, DNR0_REG_BAYER_TYPE, bayer_type);

    return 0;
}

int ISP_DNRSetHistoryFrameAddress(ISP_HAL_HANDLE hnd, u32 dnr_engine, u32 u32Buffer)
{
    isp_handle_t *handle = (isp_handle_t *)hnd;
    u32 u32Addr;

    u32Addr = u32Buffer >> 4;
    ISP_REG_WM(handle->isp_3dnr3_cfg, DNR3_REG_PRE_HIS_START_ADDR, u32Addr & 0xFFFF);
    ISP_REG_WM(handle->isp_3dnr3_cfg, DNR3_REG_PRE_HIS_START_ADDR_1, u32Addr >> 16);

    return 0;
}

int ISP_DNRSetReferenceFrameAddress(ISP_HAL_HANDLE hnd, u32 dnr_engine, u32 *pRdmaBuf, u32 *pWdmaBuf, MS_BOOL bRingEn)
{
    isp_handle_t *handle = (isp_handle_t *)hnd;
    u32 u32Addr;

    u32Addr = pRdmaBuf[0] >> 4;
    ISP_REG_WM(handle->isp_3dnr3_cfg, DNR3_REG_REF_START_RADDR, u32Addr & 0xFFFF);
    ISP_REG_WM(handle->isp_3dnr3_cfg, DNR3_REG_REF_START_RADDR_1, u32Addr >> 16);

    u32Addr = pWdmaBuf[0] >> 4;
    ISP_REG_WM(handle->isp_3dnr3_cfg, DNR3_REG_REF_START_WADDR, u32Addr & 0xFFFF);
    ISP_REG_WM(handle->isp_3dnr3_cfg, DNR3_REG_REF_START_WADDR_1, u32Addr >> 16);

    return 0;
}

int ISP_DNREnable3DNR(ISP_HAL_HANDLE hnd, u32 dnr_engine, MS_BOOL enable)
{
    isp_handle_t *handle = (isp_handle_t *)hnd;

    ISP_REG_WM(handle->isp_3dnr0_cfg, DNR0_REG_DNR_EN, enable);

    return 0;
}

int ISP_DNREnable2DNR(ISP_HAL_HANDLE hnd, u32 dnr_engine, MS_BOOL enable)
{
    isp_handle_t *handle = (isp_handle_t *)hnd;

    ISP_REG_WM(handle->isp_bnr_cfg, BNR_REG_BNR_EN, enable);

    return 0;
}

int ISP_DNRTrigger1stFrame(ISP_HAL_HANDLE hnd, u32 dnr_engine)
{
    isp_handle_t *handle = (isp_handle_t *)hnd;

    ISP_REG_WM(handle->isp_3dnr0_cfg, DNR0_REG_1ST_FRAME, 1);
    ISP_REG_WM(handle->rot_cfg, ROT_REG_MOT_EN, 0);

    ISP_REG_WM(handle->isp_bnr_cfg, BNR_REG_BNR_EN, 1);
    ISP_REG_WM(handle->isp_bnr_cfg, BNR_REG_BNR_FILTER_STR, 0);

    return 0;
}

int ISP_DNREngineParallelMode(ISP_HAL_HANDLE hnd, MS_BOOL enable)
{
    return 0;
}

int ISP_DNREngineClockEnable(ISP_HAL_HANDLE hnd, u32 dnr_engine, MS_BOOL enable)
{
    isp_handle_t *handle = (isp_handle_t *)hnd;

    ISP_REG_WM(handle->isp0_cfg, ISP0_REG_ISP_DNR0_CLK_EN, enable);

    return 0;
}

int ISP_DNREngineEnable(ISP_HAL_HANDLE hnd, u32 dnr_engine, MS_BOOL enable)
{
    isp_handle_t *handle = (isp_handle_t *)hnd;

    if (enable)
    {
        ISP_REG_WM(handle->isp_3dnr0_cfg, DNR0_REG_DNR_EN, 1);
        ISP_REG_WM(handle->isp_bnr_cfg, BNR_REG_BNR_EN, 1);
    }
    else
    {
        ISP_REG_WM(handle->isp_bnr_cfg, BNR_REG_BNR_EN, 0);
        ISP_REG_WM(handle->isp_3dnr0_cfg, DNR0_REG_DNR_EN, 0);
    }

    return 0;
}

int ISP_DNREngineSWReset(ISP_HAL_HANDLE hnd, u32 dnr_engine, MS_BOOL reset)
{
    isp_handle_t *handle = (isp_handle_t *)hnd;

    ISP_REG_WM(handle->isp0_cfg, ISP0_REG_ISP_SW_DNR0_RSTZ, reset ? 0 : 1);

    return 0;
}

int ISP_DNRReadIQNoiseEst(ISP_HAL_HANDLE hnd, u32 dnr_engine, u16 *pdnr_iq_noise_est, u16 *pSrcNE)
{
    isp_handle_t *handle = (isp_handle_t *)hnd;
    volatile Mercury6_reg_isp_wdr0 *pSrcDummy = handle->isp_wdr0_cfg;
    Isphal_IQNoiseEst_t *pDst = (Isphal_IQNoiseEst_t *)pdnr_iq_noise_est;

    if (pdnr_iq_noise_est == NULL || pSrcNE == NULL)
    {
        ISP_HAL_LINE_ERR(5062);
        return -1;
    }

    if ((u32)pSrcNE > 0x240)
    {
        u32 ulidx;
        u32 ulloop;

        for (ulloop = 0; ulloop < 12; ulloop++)
        {
            ulidx = ulloop * 24;

            pDst->r.blkSadMin[ulloop] = pSrcNE[ulidx + 0];
            pDst->r.sum_noiseMean[ulloop] = pSrcNE[ulidx + 1];
            pDst->r.sum_noiseMean[ulloop] |= pSrcNE[ulidx + 2] << 16;
            pDst->r.count_noiseMean[ulloop] = pSrcNE[ulidx + 3];
            pDst->r.sum_noiseStd[ulloop] = pSrcNE[ulidx + 4];
            pDst->r.sum_noiseStd[ulloop] |= pSrcNE[ulidx + 5] << 16;
            pDst->r.count_noiseStd[ulloop] = pSrcNE[ulidx + 6];

            pDst->g.blkSadMin[ulloop] = pSrcNE[ulidx + 8];
            pDst->g.sum_noiseMean[ulloop] = pSrcNE[ulidx + 9];
            pDst->g.sum_noiseMean[ulloop] |= pSrcNE[ulidx + 10] << 16;
            pDst->g.count_noiseMean[ulloop] = pSrcNE[ulidx + 11];
            pDst->g.sum_noiseStd[ulloop] = pSrcNE[ulidx + 12];
            pDst->g.sum_noiseStd[ulloop] |= pSrcNE[ulidx + 13] << 16;
            pDst->g.count_noiseStd[ulloop] = pSrcNE[ulidx + 14];

            pDst->b.blkSadMin[ulloop] = pSrcNE[ulidx + 16];
            pDst->b.sum_noiseMean[ulloop] = pSrcNE[ulidx + 17];
            pDst->b.sum_noiseMean[ulloop] |= pSrcNE[ulidx + 18] << 16;
            pDst->b.count_noiseMean[ulloop] = pSrcNE[ulidx + 19];
            pDst->b.sum_noiseStd[ulloop] = pSrcNE[ulidx + 20];
            pDst->b.sum_noiseStd[ulloop] |= pSrcNE[ulidx + 21] << 16;
            pDst->b.count_noiseStd[ulloop] = pSrcNE[ulidx + 22];
        }
    }

    pDst->dummy0 = 0;
    pDst->dummy1 = 0;
    pDst->dummy2 = pSrcDummy->reg_dummy0;
    pDst->dummy3 = pSrcDummy->reg_dummy1;

    return 0;
}

int ISP_HDRReadDynamicAlignEst(ISP_HAL_HANDLE hnd, u32 dnr_engine, u16 *pdnr_iq_dynamic_est)
{
    isp_handle_t *handle = (isp_handle_t *)hnd;
    volatile Mercury6_reg_isp_hdr *pSrc = handle->isp_hdr_cfg;
    Isphal_IQHdrDynamicEst_t *pDst = (Isphal_IQHdrDynamicEst_t *)pdnr_iq_dynamic_est;

    pDst->ratioBase1024[0] = pSrc->reg_sw_hdr_dyn_ratio_tmp0;
    pDst->ratioBase1024[1] = pSrc->reg_sw_hdr_dyn_ratio_tmp1;
    pDst->ratioBase1024[2] = pSrc->reg_sw_hdr_dyn_ratio_tmp2;
    pDst->ratioBase1024[3] = pSrc->reg_sw_hdr_dyn_ratio_tmp3;
    pDst->ratioBase1024[4] = pSrc->reg_sw_hdr_dyn_ratio_tmp4;
    pDst->ratioBase1024[5] = pSrc->reg_sw_hdr_dyn_ratio_tmp5;
    pDst->ratioBase1024[6] = pSrc->reg_sw_hdr_dyn_ratio_tmp6;
    pDst->ratioBase1024[7] = pSrc->reg_sw_hdr_dyn_ratio_tmp7;
    pDst->ratioBase1024[8] = pSrc->reg_sw_hdr_dyn_ratio_tmp8;
    pDst->ratioBase1024[9] = pSrc->reg_sw_hdr_dyn_ratio_tmp9;
    pDst->ratioBase1024[10] = pSrc->reg_sw_hdr_dyn_ratio_tmp10;
    pDst->ratioBase1024[11] = pSrc->reg_sw_hdr_dyn_ratio_tmp11;
    pDst->ratioBase1024[12] = pSrc->reg_sw_hdr_dyn_ratio_tmp12;
    pDst->ratioBase1024[13] = pSrc->reg_sw_hdr_dyn_ratio_tmp13;
    pDst->ratioBase1024[14] = pSrc->reg_sw_hdr_dyn_ratio_tmp14;
    pDst->ratioBase1024[15] = pSrc->reg_sw_hdr_dyn_ratio_tmp15;

    return 0;
}

int ISP_DNRRdmaMiuSel(ISP_HAL_HANDLE hnd, u32 dnr_engine, u16 dnr_rmda_miu_sel)
{
    isp_handle_t *handle = (isp_handle_t *)hnd;

    ISP_REG_WM(handle->isp_3dnr3_cfg, DNR3_REG_RDMA_MIU_SEL, (dnr_rmda_miu_sel > 2) ? 3 : dnr_rmda_miu_sel);

    return 0;
}

int ISP_DNRWdmaMiuSel(ISP_HAL_HANDLE hnd, u32 dnr_engine, u16 dnr_wmda_miu_sel)
{
    isp_handle_t *handle = (isp_handle_t *)hnd;

    ISP_REG_WM(handle->isp_3dnr3_cfg, DNR3_REG_WDMA_MIU_SEL, (dnr_wmda_miu_sel > 2) ? 3 : dnr_wmda_miu_sel);

    return 0;
}

int ISP_DNRCompressBitDepth(ISP_HAL_HANDLE hnd, u32 dnr_engine, Isp3DNRCompressLevel_e dnr_comp_level, u16 u16Width)
{
    isp_handle_t *handle = (isp_handle_t *)hnd;
    u16 u16ReadCnt;

    if (dnr_comp_level == eIsp3DNRCompressLevel_0)
    {
        ISP_REG_WM(handle->isp_3dnr3_cfg, DNR3_REG_COMPRESS_ENABLE, 0);
        u16ReadCnt = (u16Width + 9) / 10;
    }
    else if (dnr_comp_level == eIsp3DNRCompressLevel_2)
    {
        ISP_REG_WM(handle->isp_3dnr3_cfg, DNR3_REG_COMPRESS_ENABLE, 1);
        u16ReadCnt = (u16Width + 15) / 16;
    }
    else
    {
        return -1;
    }

    if (u16ReadCnt > 0x1FF)
        u16ReadCnt = 0x1FF;

    ISP_REG_WM(handle->isp_3dnr3_cfg, DNR3_REG_MIU_HCNT, u16ReadCnt);

    return 0;
}

int ISP_DNRSetDMARingMode(ISP_HAL_HANDLE hnd, MS_BOOL enable)
{
    return 0;
}

int ISP_DNRDataArrangeMode(ISP_HAL_HANDLE hnd, IspDNRDataArrange_e eArrangeMode)
{
    isp_handle_t *handle = (isp_handle_t *)hnd;

    ISP_REG_WM(handle->isp_3dnr0_cfg, DNR0_REG_3DNR_LBUF_MODE, (eArrangeMode == eIspDNRBlockMode) ? 0 : 1);
    ISP_REG_WM(handle->isp_3dnr0_cfg, DNR0_REG_ROT_Z_MODE, (eArrangeMode == eIspDNRBlockMode) ? 1 : 0);

    return 0;
}

int ISP_DNRSetBlockWidth(ISP_HAL_HANDLE hnd, IspDNRBlockWidth_e eBlockWidth)
{
    return 0;
}

int ISP_DNRDramRowMode(ISP_HAL_HANDLE hnd, IspDNRDramRowMode_e eRowMode)
{
    return 0;
}

int ISP_DNRBlockHorizontalCnt(ISP_HAL_HANDLE hnd, u16 u16BlockCnt)
{
    return 0;
}

inline int ISP_DNR_SelectPosition(ISP_HAL_HANDLE hnd, MS_BOOL bEnable, ISP_DNR_PATH_SEL eDnrSel)
{
    return 0;
}

u32 HalIsp_3DNR_CalRefBufSize(u32 nWidth, u32 nHeight, IspDNRDataArrange_e eDataMode, IspDNRBitDepth_e eBitDepth, IspDNRDramRowMode_e eRowNum, IspDNRBlockWidth_e eBlockWidth)
{
    u32 nRetReqSize;

    if (eDataMode == eIspDNRLinearMode)
    {
        if (eBitDepth == eIspDNRBitDepth_8)
            nRetReqSize = (((nWidth + 15) / 16) * 16 * nHeight * 16) / 16;
        else
            nRetReqSize = (((nWidth + 9) / 10) * 16 * nHeight * 10) / 10;
    }
    else
    {
        if (eBitDepth == eIspDNRBitDepth_8)
            nRetReqSize = ((nWidth + 127) / 128) * ((((nHeight + 3) / 4) + 31) / 32) * 0x4000;
        else
            nRetReqSize = ((nWidth + 79) / 80) * ((((nHeight + 3) / 4) + 31) / 32) * 0x4000;
    }

    return nRetReqSize;
}

u32 HalIsp_3DNR_CalHistBufSize(u32 nWidth, u32 nHeight, IspDNRPreHistDS_e ePreHistDS)
{
    u32 nRetReqSize;
    u16 u16DSNum;

    switch (ePreHistDS)
    {
    case E_ISP_DNR_PREHIST_DS_1_2:
        u16DSNum = (nWidth / 2) + 1;
        break;
    case E_ISP_DNR_PREHIST_DS_1_4:
        u16DSNum = ((nWidth + 2) / 4) + 1;
        break;
    case E_ISP_DNR_PREHIST_DS_1_8:
        u16DSNum = ((nWidth + 6) / 8) + 1;
        break;
    default:
        u16DSNum = nWidth;
        break;
    }

    nRetReqSize = ((u16DSNum + 31) / 32) * nHeight * 16;

    return nRetReqSize;
}

int ISP_3DNR_PV_Enable(ISP_HAL_HANDLE hnd)
{
    isp_handle_t *handle = (isp_handle_t *)hnd;

    ISP_REG_WM(handle->isp_3dnr3_cfg, DNR3_REG_3DNR_PV_SEL, 1);
    ISP_REG_WM(handle->isp_3dnr3_cfg, DNR3_REG_3DNR_PV_P, 1);

    return 0;
}

int ISP_IMI_Enable(ISP_HAL_HANDLE hnd, MS_BOOL bEn, u32 nMiuAddr)
{
    isp_handle_t *handle = (isp_handle_t *)hnd;

    if (bEn)
    {
        ISP_REG_WM(handle->dma_fbc0_cfg, FBC_REG_IMI_MODE, (nMiuAddr < 0x100000) ? bEn : 0);
        ISP_REG_WM(handle->isp1_cfg, ISP1_REG_DNR_SHARED_BUF, (nMiuAddr < 0x100000) ? bEn : 0);
        ISP_DNRDataArrangeMode(hnd, eIspDNRLinearMode);
    }
    else
    {
        ISP_REG_WM(handle->dma_fbc0_cfg, FBC_REG_IMI_MODE, bEn);
        ISP_REG_WM(handle->isp1_cfg, ISP1_REG_DNR_SHARED_BUF, bEn);
    }

    return 0;
}

int ISP_IMI_ReservedSize(void)
{
    return 0x16800;
}

int ISP_IMI_GetWidthLimit(void)
{
    return 0xA00;
}

int ISP_ROTEngineEnable(ISP_HAL_HANDLE hnd, MS_BOOL enable)
{
    isp_handle_t *handle = (isp_handle_t *)hnd;

    ISP_REG_WM(handle->isp0_cfg, ISP0_REG_ISP_ROT_CLK_EN, enable);

    return 0;
}

int ISP_ROTEngineSWReset(ISP_HAL_HANDLE hnd, MS_BOOL reset)
{
    return ISP_RotationSWReset(hnd, reset);
}

int ISP_ROTRDMAEnable(ISP_HAL_HANDLE hnd, MS_BOOL enable)
{
    isp_handle_t *handle = (isp_handle_t *)hnd;

    ISP_REG_WM(handle->rot_cfg, ROT_REG_ROT_RDMA_EN, enable);

    return 0;
}

int ISP_ROTSetRDMARingMode(ISP_HAL_HANDLE hnd, MS_BOOL enable, u8 u8BufNum)
{
    isp_handle_t *handle = (isp_handle_t *)hnd;

    ISP_REG_WM(handle->rot_cfg, ROT_REG_RDMA_RING_MD, enable);

    if (u8BufNum == 0)
        u8BufNum = 1;

    ISP_REG_WM(handle->rot_cfg, ROT_REG_RDMA_IDX_MD, ((u8BufNum - 1) > 3) ? 3 : (u8BufNum - 1));

    return 0;
}

int ISP_ROTBitDepth(ISP_HAL_HANDLE hnd, IspDNRBitDepth_e rot_bit_depth, u16 u16Width)
{
    isp_handle_t *handle = (isp_handle_t *)hnd;
    u16 u16ReadCnt;

    if (rot_bit_depth == eIspDNRBitDepth_8)
    {
        ISP_REG_WM(handle->rot_cfg, ROT_REG_ROT_DATA_TYPE, 1);
        u16ReadCnt = (u16Width + 7) / 8;
    }
    else if (rot_bit_depth == eIspDNRBitDepth_12)
    {
        ISP_REG_WM(handle->rot_cfg, ROT_REG_ROT_DATA_TYPE, 0);
        u16ReadCnt = (u16Width + 4) / 5;
    }
    else
    {
        return -1;
    }

    if (u16ReadCnt > 0x3FF)
        u16ReadCnt = 0x3FF;

    ISP_REG_WM(handle->rot_cfg, ROT_REG_MIU_RD_CNT, u16ReadCnt);

    return 0;
}

MS_BOOL ISP_RotEngineIsEnable(IspRotationType_e eRotDirection)
{
    return (eRotDirection == eIspRotationType_0 || eRotDirection == eIspRotationType_Mirror) ? 0 : 1;
}

int ISP_ROTDirection(ISP_HAL_HANDLE hnd, IspRotationType_e eRotDirection)
{
    isp_handle_t *handle = (isp_handle_t *)hnd;

    switch (eRotDirection)
    {
    case eIspRotationType_0:
    case eIspRotationType_90:
        ISP_REG_WM(handle->isp0_cfg, ISP0_REG_ISP_MIRROR_EN, 0);
        ISP_REG_WM(handle->rot_cfg, ROT_REG_ROT_DATA_DIR, 0);
        break;
    case eIspRotationType_180:
        ISP_REG_WM(handle->isp0_cfg, ISP0_REG_ISP_MIRROR_EN, 1);
        ISP_REG_WM(handle->rot_cfg, ROT_REG_ROT_DATA_DIR, 2);
        break;
    case eIspRotationType_270:
        ISP_REG_WM(handle->isp0_cfg, ISP0_REG_ISP_MIRROR_EN, 1);
        ISP_REG_WM(handle->rot_cfg, ROT_REG_ROT_DATA_DIR, 1);
        break;
    case eIspRotationType_Mirror:
    case eIspRotationType_270_Mirror:
        ISP_REG_WM(handle->isp0_cfg, ISP0_REG_ISP_MIRROR_EN, 1);
        ISP_REG_WM(handle->rot_cfg, ROT_REG_ROT_DATA_DIR, 0);
        break;
    case eIspRotationType_Flip:
        ISP_REG_WM(handle->isp0_cfg, ISP0_REG_ISP_MIRROR_EN, 0);
        ISP_REG_WM(handle->rot_cfg, ROT_REG_ROT_DATA_DIR, 2);
        break;
    case eIspRotationType_90_Mirror:
        ISP_REG_WM(handle->isp0_cfg, ISP0_REG_ISP_MIRROR_EN, 0);
        ISP_REG_WM(handle->rot_cfg, ROT_REG_ROT_DATA_DIR, 1);
        break;
    default:
        return -1;
    }

    return 0;
}

int ISP_ROTSetRDMABaseAddr(ISP_HAL_HANDLE hnd, u32 *pu32AddrBase, MS_BOOL bRingEn)
{
    isp_handle_t *handle = (isp_handle_t *)hnd;
    u32 u32Addr = pu32AddrBase[0] >> 4;

    if (bRingEn)
    {
        ISP_REG_WM(handle->rot_cfg, ROT_REG_RDMA_BASE_ADR_0, u32Addr & 0xFFFF);
        ISP_REG_WM(handle->rot_cfg, ROT_REG_RDMA_BASE_ADR_0_1, u32Addr >> 16);
        u32Addr = pu32AddrBase[1] >> 4;
        ISP_REG_WM(handle->rot_cfg, ROT_REG_RDMA_BASE_ADR_1, u32Addr & 0xFFFF);
        ISP_REG_WM(handle->rot_cfg, ROT_REG_RDMA_BASE_ADR_1_1, u32Addr >> 16);
        u32Addr = pu32AddrBase[2] >> 4;
        ISP_REG_WM(handle->rot_cfg, ROT_REG_RDMA_BASE_ADR_2, u32Addr & 0xFFFF);
        ISP_REG_WM(handle->rot_cfg, ROT_REG_RDMA_BASE_ADR_2_1, u32Addr >> 16);
        u32Addr = pu32AddrBase[3] >> 4;
        ISP_REG_WM(handle->rot_cfg, ROT_REG_RDMA_BASE_ADR_3, u32Addr & 0xFFFF);
        ISP_REG_WM(handle->rot_cfg, ROT_REG_RDMA_BASE_ADR_3_1, u32Addr >> 16);
    }
    else
    {
        ISP_REG_WM(handle->rot_cfg, ROT_REG_RDMA_BASE_ADR_0, u32Addr & 0xFFFF);
        ISP_REG_WM(handle->rot_cfg, ROT_REG_RDMA_BASE_ADR_0_1, u32Addr >> 16);
    }

    return 0;
}

int ISP_ROTRdmaHBlanking(ISP_HAL_HANDLE hnd, u16 u16HBlanking)
{
    isp_handle_t *handle = (isp_handle_t *)hnd;

    ISP_REG_WM(handle->rot_cfg, ROT_REG_RDMA_HBLK, (u16HBlanking > 0xFFF) ? 0xFFF : u16HBlanking);

    return 0;
}

int ISP_ROTSetFramePeriod(ISP_HAL_HANDLE hnd, u32 frame_period_by_us, u16 u16InWidth, u16 u16InHeight)
{
    int ret_val = 0;
    int s32HBlank;
    u32 u32Freq = 0;
    u8 u8Enable = 0;

    HalClkgenGetFreq(CLKGEN_ID_ISP_IMG, &u32Freq, &u8Enable);
    if (u8Enable && u32Freq && u16InWidth && u16InHeight)
    {
        s32HBlank = ((int)((u32Freq * frame_period_by_us) / u16InWidth) - u16InHeight) >> 1;
        s32HBlank = (s32HBlank > 0xFFF) ? 0xFFF : ((s32HBlank < 4) ? 4 : s32HBlank);
        ret_val = ISP_ROTRdmaHBlanking(hnd, s32HBlank);
        if (IspLogGetEn() & 0x8)
            CamOsPrintf("[%s] IspFreq = %d, HBlank = %d\n", __FUNCTION__, u32Freq, s32HBlank);
    }

    return ret_val;
}

int ISP_ROTSetInputImageResolution(ISP_HAL_HANDLE hnd, u16 u16Width, u16 u16Height)
{
    return 0;
}

int ISP_ROTGetInputImageResolution(ISP_HAL_HANDLE hnd, u16 *u16Width, u16 *u16Height)
{
    return 0;
}

int ISP_ROTRDMAMiuReqNum(ISP_HAL_HANDLE hnd, u8 u8ReqNum)
{
    isp_handle_t *handle = (isp_handle_t *)hnd;

    u8ReqNum = (u8ReqNum > 64) ? 64 : u8ReqNum;
    u8ReqNum = (u8ReqNum == 0) ? 1 : u8ReqNum;
    ISP_REG_WM(handle->rot_cfg, ROT_REG_DMA_REQ_NUM, u8ReqNum);

    return 0;
}

int ISP_ROTRDMAMiuReqCycle(ISP_HAL_HANDLE hnd, u8 u8ReqCycle)
{
    isp_handle_t *handle = (isp_handle_t *)hnd;

    ISP_REG_WM(handle->rot_cfg, ROT_REG_MIU_REQ_CYCLE, u8ReqCycle);

    return 0;
}

u16 ISP_ROTGetOutputLineCnt(ISP_HAL_HANDLE hnd)
{
    isp_handle_t *handle = (isp_handle_t *)hnd;

    return handle->rot_cfg->reg_line_cnt_rd;
}

int ISP_ROTDataArrangeMode(ISP_HAL_HANDLE hnd, IspDNRDataArrange_e eArrangeMode)
{
    return 0;
}

int ISP_ROTSetBlockWidth(ISP_HAL_HANDLE hnd, IspDNRBlockWidth_e eBlockWidth)
{
    return 0;
}

int ISP_ROTDramRowMode(ISP_HAL_HANDLE hnd, IspDNRDramRowMode_e eRowMode)
{
    return 0;
}

int ISP_MotionEnable(ISP_HAL_HANDLE hnd, MS_BOOL enable)
{
    isp_handle_t *handle = (isp_handle_t *)hnd;

    ISP_REG_WM(handle->rot_cfg, ROT_REG_MOT_EN, enable);

    return 0;
}

int ISP_MotionSetBaseAddr(ISP_HAL_HANDLE hnd, u32 *pu32WdmaAddrBase, u32 *pu32RdmaAddrBase, MS_BOOL bRingEn)
{
    isp_handle_t *handle = (isp_handle_t *)hnd;
    u32 u32Addr = pu32WdmaAddrBase[0] >> 4;

    if (bRingEn)
    {
        ISP_REG_WM(handle->rot_cfg, ROT_REG_MOT_BASE_ADR_0, u32Addr & 0xFFFF);
        ISP_REG_WM(handle->rot_cfg, ROT_REG_MOT_BASE_ADR_0_1, u32Addr >> 16);
        u32Addr = pu32WdmaAddrBase[1] >> 4;
        ISP_REG_WM(handle->rot_cfg, ROT_REG_MOT_BASE_ADR_1, u32Addr & 0xFFFF);
        ISP_REG_WM(handle->rot_cfg, ROT_REG_MOT_BASE_ADR_1_1, u32Addr >> 16);
        u32Addr = pu32WdmaAddrBase[2] >> 4;
        ISP_REG_WM(handle->rot_cfg, ROT_REG_MOT_BASE_ADR_2, u32Addr & 0xFFFF);
        ISP_REG_WM(handle->rot_cfg, ROT_REG_MOT_BASE_ADR_2_1, u32Addr >> 16);
        u32Addr = pu32WdmaAddrBase[3] >> 4;
        ISP_REG_WM(handle->rot_cfg, ROT_REG_MOT_BASE_ADR_3, u32Addr & 0xFFFF);
        ISP_REG_WM(handle->rot_cfg, ROT_REG_MOT_BASE_ADR_3_1, u32Addr >> 16);
    }
    else
    {
        ISP_REG_WM(handle->rot_cfg, ROT_REG_MOT_BASE_ADR_0, u32Addr & 0xFFFF);
        ISP_REG_WM(handle->rot_cfg, ROT_REG_MOT_BASE_ADR_0_1, u32Addr >> 16);
        u32Addr = pu32RdmaAddrBase[0] >> 4;
        ISP_REG_WM(handle->rot_cfg, ROT_REG_MOT_BASE_ADR_1, u32Addr & 0xFFFF);
        ISP_REG_WM(handle->rot_cfg, ROT_REG_MOT_BASE_ADR_1_1, u32Addr >> 16);
    }

    return 0;
}

int ISP_MotionWdmaMiuReqNum(ISP_HAL_HANDLE hnd, u8 u8ReqNum)
{
    isp_handle_t *handle = (isp_handle_t *)hnd;

    u8ReqNum = (u8ReqNum > 64) ? 64 : u8ReqNum;
    u8ReqNum = (u8ReqNum == 0) ? 1 : u8ReqNum;
    ISP_REG_WM(handle->rot_cfg, ROT_REG_MOT_WDMA_REQ_NUM, u8ReqNum);

    return 0;
}

int ISP_MotionWdmaMiuReqCycle(ISP_HAL_HANDLE hnd, u8 u8ReqCycle)
{
    isp_handle_t *handle = (isp_handle_t *)hnd;

    ISP_REG_WM(handle->rot_cfg, ROT_REG_MOT_WDMA_REQ_CYCLE, u8ReqCycle);

    return 0;
}

int ISP_MotionRdmaMiuReqNum(ISP_HAL_HANDLE hnd, u8 u8ReqNum)
{
    isp_handle_t *handle = (isp_handle_t *)hnd;

    u8ReqNum = (u8ReqNum > 64) ? 64 : u8ReqNum;
    u8ReqNum = (u8ReqNum == 0) ? 1 : u8ReqNum;
    ISP_REG_WM(handle->rot_cfg, ROT_REG_MOT_RDMA_REQ_NUM, u8ReqNum);

    return 0;
}

int ISP_MotionRdmaMiuReqCycle(ISP_HAL_HANDLE hnd, u8 u8ReqCycle)
{
    isp_handle_t *handle = (isp_handle_t *)hnd;

    ISP_REG_WM(handle->rot_cfg, ROT_REG_MOT_RDMA_REQ_CYCLE, u8ReqCycle);

    return 0;
}

u32 ISP_MotionCalRefBufSize(u32 nWidth, u32 nHeight)
{
    u32 nRetReqSize;

    nRetReqSize = ((((nWidth / 2) + 8) / 8 + 15) / 16) * (((nHeight + 7) / 8 + 31) / 32) * 0x4000;

    return nRetReqSize;
}

int ISP_NE_SetStatsBuf(ISP_HAL_HANDLE hnd, u32 miu_addr)
{
    isp_hal_handle *handle = (isp_hal_handle *)hnd;

    ISP_REG_WM(handle->rot_cfg, ROT_REG_MOT_BASE_ADR_0, (miu_addr >> 4) & 0xFFFF);
    ISP_REG_WM(handle->rot_cfg, ROT_REG_MOT_BASE_ADR_0_1, miu_addr >> 20);

    return 0;
}

inline MS_BOOL ISP_NE_IsSupported(void)
{
    return 1;
}

inline u32 ISP_NE_CalRefBufSize(void)
{
    return 0x240;
}

int ISP_NE_Enable(ISP_HAL_HANDLE hnd, MS_BOOL enable)
{
    isp_handle_t *handle = (isp_handle_t *)hnd;

    ISP_REG_WM(handle->rot_cfg, ROT_REG_NE_WDMA_EN, enable);

    return 0;
}

void ISP_WDRSetWdrMloadBuffer(ISP_HAL_HANDLE hnd, u32 u32Buffer)
{
    isp_handle_t *handle = (isp_handle_t *)hnd;
    u32 u32Addr = u32Buffer >> 4;

    ISP_REG_WM(handle->isp_wdr1_cfg, WDR1_REG_WDR_FIR_MIU_ADDR, u32Addr & 0xFFFF);
    ISP_REG_WM(handle->isp_wdr1_cfg, WDR1_REG_WDR_FIR_MIU_ADDR_1, (u32Addr >> 16) & 0x7FF);
}

void ISP_WDRSetWdrGlobalSize(ISP_HAL_HANDLE hnd, u16 u16Width, u16 u16Height)
{
    isp_handle_t *handle = (isp_handle_t *)hnd;

    ISP_REG_WM(handle->isp_wdr1_cfg, WDR1_REG_WDR_FRAMEW_M1_LOCAL, u16Width - 1);
    ISP_REG_WM(handle->isp_wdr1_cfg, WDR1_REG_WDR_FRAMEH_M1_LOCAL, u16Height - 1);
}

void ISP_WDRSetWdrLocalSize(ISP_HAL_HANDLE hnd, u16 u16Width, u16 u16Height)
{
}

void ISP_WDRSetWdrLocalSizeEX(ISP_HAL_HANDLE hnd, u16 u16Width, u16 u16Height, u8 u8BoxNum, u8 u8BoxToWinRatio)
{
}

int ISP_WDRReadDefogStatis(ISP_HAL_HANDLE hnd, u16 *pdefog_statis)
{
    if (pdefog_statis == NULL)
    {
        ISP_HAL_LINE_ERR(5952);
        return -1;
    }

    return 0;
}

int ISP_WDRMultipleFrameEnable(ISP_HAL_HANDLE hnd, MS_BOOL bEnable)
{
    isp_handle_t *handle = (isp_handle_t *)hnd;

    ISP_REG_WM(handle->isp_wdr1_cfg, WDR1_REG_WDR_MULTI_FRAME_EN, bEnable ? 1 : 0);

    return 0;
}

void ISP_SaveDebugValue(ISP_HAL_HANDLE hnd, u16 value)
{
    isp_handle_t *handle = (isp_handle_t *)hnd;

    ISP_REG_WM(handle->isp_wdr0_cfg, WDR0_REG_DUMMY1, value);
}

int HalIspWriteRegWithBankAddr(u32 u32BankAddr, u16 u16Value)
{
    u32 ulCurAddr;

    ulCurAddr = (u32BankAddr & 0xFFFFFF) << 1;
    *(volatile u16 *)(IspSysGetRegBase() + ulCurAddr) = u16Value;

    return 0;
}

u16 HalIspReadRegWithBankAddr(u32 u32BankAddr)
{
    u32 ulCurAddr;
    u16 u16Value;

    ulCurAddr = (u32BankAddr & 0xFFFFFF) << 1;
    u16Value = *(volatile u16 *)(IspSysGetRegBase() + ulCurAddr);

    return u16Value;
}

unsigned int HalIspVif_GetHdrChOffset(void)
{
    return 1;
}

unsigned int HalIspVif_GetSensorMask(ISP_HAL_HANDLE hnd)
{
    u32 u32Vif0Bank;
    u32 u32VC0Addr;
    u32 u32VC1Addr;
    u32 u32VC2Addr;
    u32 u32VC3Addr;
    unsigned int nCurVal = 0;
    unsigned int nEn = 1;
    unsigned int i;

    for (i = 0; i < 4; i++)
    {
        if (i == 0)
            u32Vif0Bank = 0x130400;
        else if (i == 1)
            u32Vif0Bank = 0x130500;
        else if (i == 2)
            u32Vif0Bank = 0x130600;
        else
            u32Vif0Bank = 0x130700;

        u32VC0Addr = u32Vif0Bank + 0x10;
        u32VC1Addr = u32Vif0Bank + 0x12;
        u32VC2Addr = u32Vif0Bank + 0x14;
        u32VC3Addr = u32Vif0Bank + 0x16;

        nCurVal |= HalIspReadRegWithBankAddr(u32VC0Addr) ? (nEn << (i * 4 + 0)) : 0;
        nCurVal |= HalIspReadRegWithBankAddr(u32VC1Addr) ? (nEn << (i * 4 + 1)) : 0;
        nCurVal |= HalIspReadRegWithBankAddr(u32VC2Addr) ? (nEn << (i * 4 + 2)) : 0;
        nCurVal |= HalIspReadRegWithBankAddr(u32VC3Addr) ? (nEn << (i * 4 + 3)) : 0;
    }

    return nCurVal;
}

MS_BOOL HalIspVif_SensorMask(ISP_HAL_HANDLE hnd, u32 ch, MS_BOOL OnOff)
{
    MS_BOOL bCurVal = 0;
    u32 u32Vif0Bank;
    u32 u32VC0Addr;
    u32 u32VC1Addr;
    u32 u32VC2Addr;
    u32 u32VC3Addr;
    unsigned int i;

    for (i = 0; i < 4; i++)
    {
        if (i == 0)
            u32Vif0Bank = 0x130400;
        else if (i == 1)
            u32Vif0Bank = 0x130500;
        else if (i == 2)
            u32Vif0Bank = 0x130600;
        else
            u32Vif0Bank = 0x130700;

        u32VC0Addr = u32Vif0Bank + 0x10;
        u32VC1Addr = u32Vif0Bank + 0x12;
        u32VC2Addr = u32Vif0Bank + 0x14;
        u32VC3Addr = u32Vif0Bank + 0x16;

        switch (ch)
        {
        case 0:
            bCurVal = HalIspReadRegWithBankAddr(u32VC0Addr);
            HalIspWriteRegWithBankAddr(u32VC0Addr, OnOff);
            break;
        case 1:
            bCurVal = HalIspReadRegWithBankAddr(u32VC1Addr);
            HalIspWriteRegWithBankAddr(u32VC1Addr, OnOff);
            break;
        case 2:
            bCurVal = HalIspReadRegWithBankAddr(u32VC2Addr);
            HalIspWriteRegWithBankAddr(u32VC2Addr, OnOff);
            break;
        case 3:
            bCurVal = HalIspReadRegWithBankAddr(u32VC3Addr);
            HalIspWriteRegWithBankAddr(u32VC3Addr, OnOff);
            break;
        default:
            if (IspLogGetEn() & 0x8)
                CamOsPrintf("[%s] err, over VIF chanel number \n", __FUNCTION__);
            break;
        }
    }

    return bCurVal;
}

MS_BOOL HalIspGetInputMask(ISP_HAL_HANDLE hnd, u32 ch)
{
    isp_hal_handle *handle = (isp_hal_handle *)hnd;
    MS_BOOL bCurVal = 0;

    if (ch == 0)
    {
        bCurVal = handle->isp0_cfg->reg_isp_p0_mask_status;
    }
    else if (ch == 1)
    {
        bCurVal = handle->isp0_cfg->reg_isp_p1_mask_status;
    }
    else
    {
        if (IspLogGetEn() & 0x8)
            CamOsPrintf("[%s] error, incorrect ISP channel!!!\n", __FUNCTION__);
    }

    return bCurVal;
}

void HalIspInputMask_RegShadow(ISP_HAL_HANDLE hnd, u32 ch, MS_BOOL bShadow)
{
    isp_hal_handle *handle = (isp_hal_handle *)hnd;

    if (ch == 0)
        ISP_REG_WM(handle->isp0_cfg, ISP0_REG_LOAD_REG_FOR_P0_MASK, bShadow ? 0 : 1);
    else if (ch == 1)
        ISP_REG_WM(handle->isp0_cfg, ISP0_REG_LOAD_REG_FOR_P1_MASK, bShadow ? 0 : 1);
}

inline MS_BOOL HalIspInputMask(ISP_HAL_HANDLE hnd, u32 ch, MS_BOOL OnOff)
{
    isp_hal_handle *handle = (isp_hal_handle *)hnd;
    MS_BOOL bCurVal = 0;

    if (ch == 0)
    {
        bCurVal = handle->isp0_cfg->reg_isp_p0_mask_status;
        ISP_REG_WM(handle->isp0_cfg, ISP0_REG_ISP_P0_MASK_FRAME_IN, OnOff ? 1 : 0);
        ISP_REG_WM(handle->isp0_cfg, ISP0_REG_LOAD_REG_FOR_P0_MASK, 0);
    }
    else if (ch == 1)
    {
        bCurVal = handle->isp0_cfg->reg_isp_p1_mask_status;
        ISP_REG_WM(handle->isp0_cfg, ISP0_REG_ISP_P1_MASK_FRAME_IN, OnOff ? 1 : 0);
        ISP_REG_WM(handle->isp0_cfg, ISP0_REG_LOAD_REG_FOR_P1_MASK, 0);
    }
    else
    {
        if (IspLogGetEn() & 0x8)
            CamOsPrintf("[%s] error, incorrect ISP channel!!!\n", __FUNCTION__);
    }

    return bCurVal;
}

IspCmdqIf_t *HalIsp_ChangeCmdqIF(ISP_HAL_HANDLE *hnd, IspCmdqIf_t *pNew)
{
    isp_hal_handle *handle = (isp_hal_handle *)hnd;
    IspCmdqIf_t *pOld = handle->pIspHalRegCmdQ;

    handle->pIspHalRegCmdQ = pNew;

    return pOld;
}

void HalIsp_ClrCmdqIrq(ISP_HAL_HANDLE hnd, u32 u32Event)
{
    isp_hal_handle *handle = (isp_hal_handle *)hnd;
    u32 u32IspCmdqGroup0Event1 = 0;
    u32 u32IspCmdqGroup0Event2 = 0;
    u32 u32IspCmdqGroup1Event1 = 0;
    u32 u32IspCmdqGroup1Event2 = 0;

    if (u32Event & E_ISP_CMDQ_IRQ_IDLE)
        u32IspCmdqGroup1Event1 |= 0x0002;
    if (u32Event & E_ISP_CMDQ_IRQ_OUTPUT_DONE)
        u32IspCmdqGroup1Event1 |= 0x0080;

    if (u32Event & E_ISP_CMDQ_IRQ_DMA420_DONE)
        u32IspCmdqGroup0Event2 |= 0x8000;
    if (u32Event & E_ISP_CMDQ_IRQ_DMA420_LINE_HIT)
        u32IspCmdqGroup0Event2 |= 0x2000;
    if (u32Event & E_ISP_CMDQ_IRQ_MLOAD_DONE)
        u32IspCmdqGroup1Event1 |= 0x8000;

    if (u32Event & E_ISP_CMDQ_IRQ_WDMA1_DONE)
        u32IspCmdqGroup0Event1 |= 0x0020;
    if (u32Event & E_ISP_CMDQ_IRQ_RDMA1_DONE)
        u32IspCmdqGroup0Event1 |= 0x8000;
    if (u32Event & E_ISP_CMDQ_IRQ_RDMA0_DONE)
        u32IspCmdqGroup0Event1 |= 0x4000;

    if (u32IspCmdqGroup0Event1)
        ISP_REG_WM(handle->isp0_cfg, ISP0_REG_G0_CMDQ_IRQ_CLR, u32IspCmdqGroup0Event1);

    if (u32IspCmdqGroup0Event2)
        ISP_REG_WM(handle->isp0_cfg, ISP0_REG_G0_CMDQ_IRQ_CLR2, u32IspCmdqGroup0Event2);

    if (u32IspCmdqGroup1Event1)
        ISP_REG_WM(handle->isp1_cfg, ISP1_REG_G1_CMDQ_IRQ_CLR, u32IspCmdqGroup1Event1);

    if (u32IspCmdqGroup1Event2)
        ISP_REG_WM(handle->isp1_cfg, ISP1_REG_G1_CMDQ_IRQ_CLR2, u32IspCmdqGroup1Event2);
}

void HalIsp_MaskCmdqIrq(ISP_HAL_HANDLE hnd, u32 u32Event, MS_BOOL bEn)
{
    isp_hal_handle *handle = (isp_hal_handle *)hnd;
    u32 u32IspCmdqGroup0Event1 = 0;
    u32 u32IspCmdqGroup0Event2 = 0;
    u32 u32IspCmdqGroup1Event1 = 0;
    u32 u32IspCmdqGroup1Event2 = 0;

    if (u32Event & E_ISP_CMDQ_IRQ_IDLE)
        u32IspCmdqGroup1Event1 |= 0x0002;
    if (u32Event & E_ISP_CMDQ_IRQ_OUTPUT_DONE)
        u32IspCmdqGroup1Event1 |= 0x0080;

    if (u32Event & E_ISP_CMDQ_IRQ_DMA420_DONE)
        u32IspCmdqGroup0Event2 |= 0x8000;
    if (u32Event & E_ISP_CMDQ_IRQ_DMA420_LINE_HIT)
        u32IspCmdqGroup0Event2 |= 0x2000;
    if (u32Event & E_ISP_CMDQ_IRQ_MLOAD_DONE)
        u32IspCmdqGroup1Event1 |= 0x8000;

    if (u32Event & E_ISP_CMDQ_IRQ_WDMA1_DONE)
        u32IspCmdqGroup0Event1 |= 0x0020;
    if (u32Event & E_ISP_CMDQ_IRQ_RDMA1_DONE)
        u32IspCmdqGroup0Event1 |= 0x8000;
    if (u32Event & E_ISP_CMDQ_IRQ_RDMA0_DONE)
        u32IspCmdqGroup0Event1 |= 0x4000;

    if (bEn)
    {
        u32IspCmdqGroup0Event1 = 0xFFFF;
        u32IspCmdqGroup0Event2 = 0xFFFF;
        u32IspCmdqGroup1Event1 = 0xFFFF;
        u32IspCmdqGroup1Event2 = 0xFFFF;
    }
    else
    {
        u32IspCmdqGroup0Event1 = ~u32IspCmdqGroup0Event1;
        u32IspCmdqGroup0Event2 = ~u32IspCmdqGroup0Event2;
        u32IspCmdqGroup1Event1 = ~u32IspCmdqGroup1Event1;
        u32IspCmdqGroup1Event2 = ~u32IspCmdqGroup1Event2;
    }

    ISP_REG_WM(handle->isp0_cfg, ISP0_REG_G0_CMDQ_IRQ_MASK, u32IspCmdqGroup0Event1);
    ISP_REG_WM(handle->isp0_cfg, ISP0_REG_G0_CMDQ_IRQ_MASK2, u32IspCmdqGroup0Event2);
    ISP_REG_WM(handle->isp1_cfg, ISP1_REG_G1_CMDQ_IRQ_MASK, u32IspCmdqGroup1Event1);
    ISP_REG_WM(handle->isp1_cfg, ISP1_REG_G1_CMDQ_IRQ_MASK2, u32IspCmdqGroup1Event2);
}

void HalIsp_ForceCmdqIrq(ISP_HAL_HANDLE hnd, u32 u32Event, MS_BOOL bEn)
{
    isp_hal_handle *handle = (isp_hal_handle *)hnd;
    u32 u32IspCmdqGroup0Event1 = 0;
    u32 u32IspCmdqGroup0Event2 = 0;
    u32 u32IspCmdqGroup1Event1 = 0;
    u32 u32IspCmdqGroup1Event2 = 0;

    if ((u32Event & E_ISP_CMDQ_IRQ_IDLE) && bEn)
        u32IspCmdqGroup1Event1 |= 0x0002;
    if ((u32Event & E_ISP_CMDQ_IRQ_OUTPUT_DONE) && bEn)
        u32IspCmdqGroup1Event1 |= 0x0080;
    if ((u32Event & E_ISP_CMDQ_IRQ_DMA420_DONE) && bEn)
        u32IspCmdqGroup0Event2 |= 0x8000;
    if ((u32Event & E_ISP_CMDQ_IRQ_DMA420_LINE_HIT) && bEn)
        u32IspCmdqGroup0Event2 |= 0x2000;
    if ((u32Event & E_ISP_CMDQ_IRQ_MLOAD_DONE) && bEn)
        u32IspCmdqGroup1Event1 |= 0x8000;
    if ((u32Event & E_ISP_CMDQ_IRQ_WDMA1_DONE) && bEn)
        u32IspCmdqGroup0Event1 |= 0x0020;
    if ((u32Event & E_ISP_CMDQ_IRQ_RDMA1_DONE) && bEn)
        u32IspCmdqGroup0Event1 |= 0x8000;
    if ((u32Event & E_ISP_CMDQ_IRQ_RDMA0_DONE) && bEn)
        u32IspCmdqGroup0Event1 |= 0x4000;

    if (u32Event & (E_ISP_CMDQ_IRQ_WDMA1_DONE | E_ISP_CMDQ_IRQ_RDMA1_DONE | E_ISP_CMDQ_IRQ_RDMA0_DONE))
    {
        ISP_REG_WM(handle->isp0_cfg, ISP0_REG_G0_CMDQ_IRQ_FORCE, u32IspCmdqGroup0Event1);
    }

    if (u32Event & (E_ISP_CMDQ_IRQ_DMA420_DONE | E_ISP_CMDQ_IRQ_DMA420_LINE_HIT))
    {
        ISP_REG_WM(handle->isp0_cfg, ISP0_REG_G0_CMDQ_IRQ_FORCE2, u32IspCmdqGroup0Event2);
    }

    if (u32Event & (E_ISP_CMDQ_IRQ_IDLE | E_ISP_CMDQ_IRQ_OUTPUT_DONE | E_ISP_CMDQ_IRQ_MLOAD_DONE))
    {
        ISP_REG_WM(handle->isp1_cfg, ISP1_REG_G1_CMDQ_IRQ_FORCE, u32IspCmdqGroup1Event1);
    }

    ISP_REG_WM(handle->isp1_cfg, ISP1_REG_G1_CMDQ_IRQ_FORCE2, u32IspCmdqGroup1Event2);
}

void HalIsp_PollCmdqIrq(ISP_HAL_HANDLE hnd, u32 u32Event, u32 u32PollTime)
{
    isp_hal_handle *handle = (isp_hal_handle *)hnd;
    u32 u32PollBit = 0;
    u32 u32PollRegOffset = 0;

    if (u32Event & E_ISP_CMDQ_IRQ_IDLE)
    {
        u32PollBit = 0x0002;
        u32PollRegOffset = 0xA6;
    }
    else if (u32Event & E_ISP_CMDQ_IRQ_OUTPUT_DONE)
    {
        u32PollBit = 0x0080;
        u32PollRegOffset = 0xA6;
    }
    else if (u32Event & E_ISP_CMDQ_IRQ_DMA420_DONE)
    {
        u32PollBit = 0x8000;
        u32PollRegOffset = 0xAE;
    }
    else if (u32Event & E_ISP_CMDQ_IRQ_DMA420_LINE_HIT)
    {
        u32PollBit = 0x2000;
        u32PollRegOffset = 0xAE;
    }
    else if (u32Event & E_ISP_CMDQ_IRQ_IDLE_RAW_STATE)
    {
        u32PollBit = 0x0002;
        u32PollRegOffset = 0xC0;
    }
    else if (u32Event & E_ISP_CMDQ_IRQ_MLOAD_DONE_RAW_STATE)
    {
        u32PollBit = 0x0002;
        u32PollRegOffset = 0x14;
    }
    else if (u32Event & E_ISP_CMDQ_IRQ_WDMA1_DONE)
    {
        u32PollBit = 0x0020;
        u32PollRegOffset = 0xA6;
    }
    else if (u32Event & E_ISP_CMDQ_IRQ_RDMA1_DONE)
    {
        u32PollBit = 0x8000;
        u32PollRegOffset = 0xA6;
    }
    else if (u32Event & E_ISP_CMDQ_IRQ_RDMA0_DONE)
    {
        u32PollBit = 0x4000;
        u32PollRegOffset = 0xA6;
    }

    if (handle->pIspHalRegCmdQ)
    {
        if (u32Event & E_ISP_CMDQ_IRQ_MLOAD_DONE_RAW_STATE)
        {
            handle->pIspHalRegCmdQ->RegPollWait(handle->pIspHalRegCmdQ,
                                                (IspSysRegV2R((void *)handle->mload_cfg) >> 1) + u32PollRegOffset,
                                                0, u32PollBit, u32PollTime);
        }
        else if (u32Event & (E_ISP_CMDQ_IRQ_IDLE | E_ISP_CMDQ_IRQ_OUTPUT_DONE | E_ISP_CMDQ_IRQ_IDLE_RAW_STATE))
        {
            handle->pIspHalRegCmdQ->RegPollWait(handle->pIspHalRegCmdQ,
                                                (IspSysRegV2R((void *)handle->isp1_cfg) >> 1) + u32PollRegOffset,
                                                u32PollBit, u32PollBit, u32PollTime);
        }
        else
        {
            handle->pIspHalRegCmdQ->RegPollWait(handle->pIspHalRegCmdQ,
                                                (IspSysRegV2R((void *)handle->isp0_cfg) >> 1) + u32PollRegOffset,
                                                u32PollBit, u32PollBit, u32PollTime);
        }
    }
}

void HalIsp_GetMaskCmdqIrq(ISP_HAL_HANDLE hnd, u16 *pu16Mask0, u16 *pu16Mask1)
{
    *pu16Mask0 = 0;
    *pu16Mask1 = 0;
}

u32 HalIsp_GetCmdqBuffSizePerFrame(void)
{
    return 0x8000;
}

int ISP_GetIpCmdsqTrigBusId(ISP_HAL_HANDLE hnd, u32 u32Event)
{
    int Ids = E_MHAL_CMDQEVE_ISPVSYNC;

    if (u32Event & (E_ISP_CMDQ_IRQ_IDLE | E_ISP_CMDQ_IRQ_OUTPUT_DONE))
    {
        Ids = E_MHAL_CMDQEVE_ISPVSYNC;
    }
    else if (u32Event & (E_ISP_CMDQ_IRQ_DMA420_DONE | E_ISP_CMDQ_IRQ_DMA420_LINE_HIT))
    {
        Ids = E_MHAL_CMDQEVE_ISP_TRIG;
    }
    else if (u32Event & (E_ISP_CMDQ_IRQ_IDLE_RAW_STATE | E_ISP_CMDQ_IRQ_MLOAD_DONE_RAW_STATE | E_ISP_CMDQ_IRQ_MLOAD_DONE))
    {
        Ids = E_MHAL_CMDQEVE_ISPVSYNC;
    }
    else if (u32Event & (E_ISP_CMDQ_IRQ_WDMA1_DONE | E_ISP_CMDQ_IRQ_RDMA1_DONE | E_ISP_CMDQ_IRQ_RDMA0_DONE))
    {
        Ids = E_MHAL_CMDQEVE_ISP_TRIG;
    }

    return Ids;
}

int ISP_SetRdmaFenceID(ISP_HAL_HANDLE hnd, IspDmaId_e id, u16 nFenceID)
{
    volatile Mercury6_reg_isp_dma1 *dma = ISP_RDMABase(hnd, id);
    u16 nPreFenceID = ISP_GetRdmaFenceID(hnd, id);

    ISP_REG_WM(dma, DMA1_REG_ISP_RDMA_DUMMY, nFenceID);

    return nPreFenceID;
}

u16 ISP_GetRdmaFenceID(ISP_HAL_HANDLE hnd, IspDmaId_e id)
{
    volatile Mercury6_reg_isp_dma1 *dma = ISP_RDMABase(hnd, id);

    if (dma)
        return dma->reg_isp_rdma_dummy;

    return 0;
}

int ISP_SetDebugFenceID(ISP_HAL_HANDLE hnd, u16 id, u16 nFenceID)
{
    isp_hal_handle *handle = (isp_hal_handle *)hnd;
    u16 nPreFenceID = ISP_GetDebugFenceID(hnd, id);

    switch (id)
    {
    case 0:
        ISP_REG_WM(handle->isp0_cfg, ISP0_REG_ISP_SW_USED0, nFenceID);
        break;
    case 1:
        ISP_REG_WM(handle->isp0_cfg, ISP0_REG_ISP_SW_USED1, nFenceID);
        break;
    case 2:
        ISP_REG_WM(handle->isp0_cfg, ISP0_REG_ISP_SW_USED2, nFenceID);
        break;
    case 3:
        ISP_REG_WM(handle->isp0_cfg, ISP0_REG_ISP_SW_USED3, nFenceID);
        break;
    case 4:
        ISP_REG_WM(handle->isp0_cfg, ISP0_REG_ISP_SW_USED4, nFenceID);
        break;
    case 5:
        ISP_REG_WM(handle->isp0_cfg, ISP0_REG_ISP_SW_USED5, nFenceID);
        break;
    case 6:
        ISP_REG_WM(handle->isp0_cfg, ISP0_REG_ISP_SW_USED6, nFenceID);
        break;
    case 7:
        ISP_REG_WM(handle->isp0_cfg, ISP0_REG_ISP_SW_USED7, nFenceID);
        break;
    case 8:
        ISP_REG_WM(handle->isp0_cfg, ISP0_REG_ISP_SW_USED8, nFenceID);
        break;
    case 9:
        ISP_REG_WM(handle->isp0_cfg, ISP0_REG_ISP_SW_USED9, nFenceID);
        break;
    case 11:
        ISP_REG_WM(handle->isp0_cfg, ISP0_REG_ISP_SW_USED11, nFenceID);
        break;
    default:
        break;
    }

    return nPreFenceID;
}

u16 ISP_GetDebugFenceID(ISP_HAL_HANDLE hnd, u16 id)
{
    isp_hal_handle *handle = (isp_hal_handle *)hnd;
    u16 u16FenceID = 0;

    switch (id)
    {
    case 0:
        u16FenceID = handle->isp0_cfg->reg_isp_sw_used0;
        break;
    case 1:
        u16FenceID = handle->isp0_cfg->reg_isp_sw_used1;
        break;
    case 2:
        u16FenceID = handle->isp0_cfg->reg_isp_sw_used2;
        break;
    case 3:
        u16FenceID = handle->isp0_cfg->reg_isp_sw_used3;
        break;
    case 4:
        u16FenceID = handle->isp0_cfg->reg_isp_sw_used4;
        break;
    case 5:
        u16FenceID = handle->isp0_cfg->reg_isp_sw_used5;
        break;
    case 6:
        u16FenceID = handle->isp0_cfg->reg_isp_sw_used6;
        break;
    case 7:
        u16FenceID = handle->isp0_cfg->reg_isp_sw_used7;
        break;
    case 8:
        u16FenceID = handle->isp0_cfg->reg_isp_sw_used8;
        break;
    case 9:
        u16FenceID = handle->isp0_cfg->reg_isp_sw_used9;
        break;
    case 11:
        u16FenceID = handle->isp0_cfg->reg_isp_sw_used11;
        break;
    default:
        break;
    }

    return u16FenceID;
}

inline int ISP_WaitIspInputLineCount(ISP_HAL_HANDLE hnd, u16 nTargetX64)
{
    return 0;
}

int HalIsp_IsHwPost3DNR(void)
{
    return 1;
}

int HalIsp_HwStatisticsMemSize(void)
{
    return 0x14280;
}

void HalIsp_HwStatisticsBuffAddrAssign(ISP_HAL_HANDLE hnd, void *pVirtAddr, u32 u32PhysAddr)
{
    isp_hal_handle *handle = (isp_hal_handle *)hnd;

    if (pVirtAddr == NULL || u32PhysAddr == 0)
        return;

    handle->ptHwStatisticsIpMemLayout = pVirtAddr;
    ISP_AE_SetStatsBuf(hnd, u32PhysAddr + offsetof(HalIspStaticMem_t, ae0));
    ISP_AWB_SetStatsBuf(hnd, u32PhysAddr + offsetof(HalIspStaticMem_t, awb));
    ISP_HISTO_SetStatsBuf(hnd, u32PhysAddr + offsetof(HalIspStaticMem_t, histo0));
    ISP_AF_SetStatsBuf(hnd, u32PhysAddr + offsetof(HalIspStaticMem_t, af));
    ISP_RGBIR_SetStatsBuf(hnd, u32PhysAddr + offsetof(HalIspStaticMem_t, rgbir));
    ISP_NE_SetStatsBuf(hnd, u32PhysAddr + offsetof(HalIspStaticMem_t, ne));
}

unsigned int HalIsp_HwStatisticsGetSizeAE(void)
{
    return 0x1000;
}

unsigned int HalIsp_HwStatisticsGetSizeAWB(void)
{
    return 0x8700;
}

inline unsigned int HalIsp_HwStatisticsGetSizeHisto(void)
{
    return 0x200;
}

unsigned int HalIsp_HwStatisticsGetSizeAF(void)
{
    return 0x1C00;
}

unsigned int HalIsp_HwStatisticsGetSizeRGBIR(void)
{
    return 0x200;
}

unsigned int HalIsp_HwStatisticsGetSizeNE(void)
{
    return 0x240;
}

u32 HalIsp_HwStatisticsGetBuffInfoAE(ISP_HAL_HANDLE hnd, unsigned int nAeIndex)
{
    isp_hal_handle *handle = (isp_hal_handle *)hnd;

    if (handle && handle->ptHwStatisticsIpMemLayout)
    {
        switch (nAeIndex)
        {
        case 0:
        default:
            return (u32)handle->ptHwStatisticsIpMemLayout->ae0;
        case 1:
            return 0;
        }
    }

    return 0;
}

u32 HalIsp_HwStatisticsGetBuffInfoAWB(ISP_HAL_HANDLE hnd, unsigned int nAwbIndex)
{
    isp_hal_handle *handle = (isp_hal_handle *)hnd;

    if (handle && handle->ptHwStatisticsIpMemLayout)
    {
        switch (nAwbIndex)
        {
        case 0:
        default:
            return (u32)handle->ptHwStatisticsIpMemLayout->awb;
        case 1:
            return (u32)handle->ptHwStatisticsIpMemLayout->awb_short_frame;
        }
    }

    return 0;
}

u32 HalIsp_HwStatisticsGetBuffInfoHisto(ISP_HAL_HANDLE hnd, unsigned int nHistoIndex)
{
    isp_hal_handle *handle = (isp_hal_handle *)hnd;

    if (handle && handle->ptHwStatisticsIpMemLayout)
    {
        switch (nHistoIndex)
        {
        case 0:
        default:
            return (u32)handle->ptHwStatisticsIpMemLayout->histo0;
        case 1:
            return (u32)handle->ptHwStatisticsIpMemLayout->histo1;
        case 2:
            return (u32)handle->ptHwStatisticsIpMemLayout->histo0_short_frame;
        }
    }

    return 0;
}

u32 HalIsp_HwStatisticsGetBuffInfoAF(ISP_HAL_HANDLE hnd, unsigned int nAfIndex)
{
    isp_hal_handle *handle = (isp_hal_handle *)hnd;

    if (handle && handle->ptHwStatisticsIpMemLayout)
        return (u32)handle->ptHwStatisticsIpMemLayout->af;

    return 0;
}

u32 HalIsp_HwStatisticsGetBuffInfoRGBIR(ISP_HAL_HANDLE hnd, unsigned int nRgbirIndex)
{
    isp_hal_handle *handle = (isp_hal_handle *)hnd;

    if (handle && handle->ptHwStatisticsIpMemLayout)
        return (u32)handle->ptHwStatisticsIpMemLayout->rgbir;

    return 0;
}

u32 HalIsp_HwStatisticsGetBuffInfoNE(ISP_HAL_HANDLE hnd, unsigned int nNeIndex)
{
    isp_hal_handle *handle = (isp_hal_handle *)hnd;

    if (handle && handle->ptHwStatisticsIpMemLayout)
        return (u32)handle->ptHwStatisticsIpMemLayout->ne;

    return 0;
}

unsigned int HalIsp_HwStatisticsGetOffsetAE(unsigned int nAeIndex)
{
    return offsetof(HalIspStaticMem_t, ae0);
}

unsigned int HalIsp_HwStatisticsGetOffsetAWB(unsigned int nAwbIndex)
{
    if (nAwbIndex == 1)
        return offsetof(HalIspStaticMem_t, awb_short_frame);

    return offsetof(HalIspStaticMem_t, awb);
}

unsigned int HalIsp_HwStatisticsGetOffsetHisto(unsigned int nHistoIndex)
{
    if (nHistoIndex == 1)
        return offsetof(HalIspStaticMem_t, histo1);
    if (nHistoIndex == 2)
        return offsetof(HalIspStaticMem_t, histo0_short_frame);

    return offsetof(HalIspStaticMem_t, histo0);
}

unsigned int HalIsp_HwStatisticsGetOffsetAF(unsigned int nAfIndex)
{
    return offsetof(HalIspStaticMem_t, af);
}

unsigned int HalIsp_HwStatisticsGetOffsetRGBIR(unsigned int nRgbirIndex)
{
    return offsetof(HalIspStaticMem_t, rgbir);
}

unsigned int HalIsp_HwStatisticsGetOffsetNE(unsigned int nNeIndex)
{
    return offsetof(HalIspStaticMem_t, ne);
}

int HalIsp_AWB_StatisticSrcConfig(ISP_HAL_HANDLE hnd, IspInOutAttr_t *ptIspInOutAttr, ISP_AWB_SOURCE_SELECT eAwbSrcSel, RECT_t *ptAwbCrop)
{
    ISP_AWB_SourceSelect(hnd, eAwbSrcSel);

    *ptAwbCrop = ptIspInOutAttr->tAwbWinCrop;

    return 0;
}

int HalIsp_Histo_StatisticSrcConfig(ISP_HAL_HANDLE hnd, IspInOutAttr_t *ptIspInOutAttr, ISP_HISTO_SOURCE_SELECT eHistoSrcSel, ISP_HISTO_WIN *ptHistoWin, int idx)
{
    ISP_HISTO_SourceSelect(hnd, eHistoSrcSel);

    ptHistoWin->u2Stawin_x_offset = ptIspInOutAttr->tAeWinCrop.x;
    ptHistoWin->u2Stawin_x_size = ptIspInOutAttr->tAeWinCrop.w;
    ptHistoWin->u2Stawin_y_offset = ptIspInOutAttr->tAeWinCrop.y;
    ptHistoWin->u2Stawin_y_size = ptIspInOutAttr->tAeWinCrop.h;

    return 0;
}

void HalIsp_3A_StatisticConfig(ISP_HAL_HANDLE hnd, IspInOutAttr_t *ptIspInOutAttr, RECT_t *ptAeCrop, RECT_t *ptAwbCrop, u32 *pu32HistoInWidth, u32 *pu32HistoInHeight, u32 *pu32AfInWidth, u32 *pu32AfInHeight)
{
    ISP_AE_SOURCE_SELECT eAeSrcSel;
    ISP_AWB_SOURCE_SELECT eAwbSrcSel;
    ISP_HISTO_SOURCE_SELECT eHistoSrcSel;
    ISP_AF_SOURCE_SELECT eAfSrcSel;

    ISP_Gamma16to12_Enable(hnd, ptIspInOutAttr->bGamma16to12Enable);

    ISP_AE_SetIntBlockRowNum(hnd, 29);

    eAfSrcSel = (ISP_AF_SOURCE_SELECT)ptIspInOutAttr->u8AfSource;
    if (ptIspInOutAttr->bIsEnableHdrPipe)
    {
        eAeSrcSel = AE_SOURCE_FROM_P1_WBG_BF_HDR;
        eAwbSrcSel = AWB_SOURCE_P1_OBC_BF_HDR;
        eHistoSrcSel = HISTO_SOURCE_FROM_P1_WBG_BF_HDR;
        ISP_IQ_WBG_LSC_ALSC_SrcSel(hnd, 0);
    }
    else
    {
        eAeSrcSel = AE_SOURCE_FROM_P0_WBG_AF_HDR;
        eAwbSrcSel = AWB_SOURCE_P0_ALSC_AF_HDR;
        eHistoSrcSel = HISTO_SOURCE_FROM_P0_WBG_AF_HDR;
        ISP_IQ_WBG_LSC_ALSC_SrcSel(hnd, 1);
    }

    if (ptIspInOutAttr->u8AeSource >= AE_SOURCE_FROM_P0_OBC_BF_HDR && ptIspInOutAttr->u8AeSource <= AE_SOURCE_FROM_P1_WBG_BF_HDR)
        eAeSrcSel = (ISP_AE_SOURCE_SELECT)ptIspInOutAttr->u8AeSource;

    ISP_AE_SourceSelect(hnd, eAeSrcSel);
    ISP_AWB_SourceSelect(hnd, eAwbSrcSel);
    ISP_HISTO_SourceSelect(hnd, eHistoSrcSel);
    ISP_AF_SourceSelect(hnd, eAfSrcSel);

    switch (eAeSrcSel)
    {
    case AE_SOURCE_FROM_P0_OBC_BF_HDR:
    case AE_SOURCE_FROM_P0_WBG_BF_HDR:
    case AE_SOURCE_FROM_P1_OBC_BF_HDR:
    case AE_SOURCE_FROM_P1_WBG_BF_HDR:
        if (ptIspInOutAttr->tAeWinCropMax.w == 0 && ptIspInOutAttr->tAeWinCropMax.h == 0)
        {
            ptIspInOutAttr->tAeWinCropMax.x = 0;
            ptIspInOutAttr->tAeWinCropMax.y = 0;
            ptIspInOutAttr->tAeWinCropMax.w = ptIspInOutAttr->tCrop.w;
            ptIspInOutAttr->tAeWinCropMax.h = ptIspInOutAttr->tCrop.h;
            ptIspInOutAttr->tAeWinCrop = ptIspInOutAttr->tAeWinCropMax;
        }
        break;
    default:
        if (ptIspInOutAttr->tAeWinCropMax.w == 0 && ptIspInOutAttr->tAeWinCropMax.h == 0)
        {
            ptIspInOutAttr->tAeWinCropMax.x = 0;
            ptIspInOutAttr->tAeWinCropMax.y = 0;
            ptIspInOutAttr->tAeWinCropMax.w = ptIspInOutAttr->u16IQWidth;
            ptIspInOutAttr->tAeWinCropMax.h = ptIspInOutAttr->u16IQHeight;
            ptIspInOutAttr->tAeWinCrop = ptIspInOutAttr->tAeWinCropMax;
        }
        break;
    }
    *ptAeCrop = ptIspInOutAttr->tAeWinCrop;

    switch (eAwbSrcSel)
    {
    case AWB_SOURCE_P1_OBC_BF_HDR:
        if (ptIspInOutAttr->tAwbWinCropMax.w == 0 && ptIspInOutAttr->tAwbWinCropMax.h == 0)
        {
            ptIspInOutAttr->tAwbWinCropMax.x = 0;
            ptIspInOutAttr->tAwbWinCropMax.y = 0;
            ptIspInOutAttr->tAwbWinCropMax.w = ptIspInOutAttr->tCrop.w;
            ptIspInOutAttr->tAwbWinCropMax.h = ptIspInOutAttr->tCrop.h;
            ptIspInOutAttr->tAwbWinCrop = ptIspInOutAttr->tAwbWinCropMax;
        }
        break;
    case AWB_SOURCE_P0_ALSC_AF_HDR:
        if (ptIspInOutAttr->tAwbWinCropMax.w == 0 && ptIspInOutAttr->tAwbWinCropMax.h == 0)
        {
            ptIspInOutAttr->tAwbWinCropMax.x = 0;
            ptIspInOutAttr->tAwbWinCropMax.y = 0;
            ptIspInOutAttr->tAwbWinCropMax.w = ptIspInOutAttr->u16IQWidth;
            ptIspInOutAttr->tAwbWinCropMax.h = ptIspInOutAttr->u16IQHeight;
            ptIspInOutAttr->tAwbWinCrop = ptIspInOutAttr->tAwbWinCropMax;
        }
        break;
    default:
        break;
    }
    *ptAwbCrop = ptIspInOutAttr->tAwbWinCrop;

    switch (eHistoSrcSel)
    {
    case HISTO_SOURCE_FROM_P1_OBC_BF_HDR:
    case HISTO_SOURCE_FROM_P1_WBG_BF_HDR:
        *pu32HistoInWidth = ptIspInOutAttr->tCrop.w;
        *pu32HistoInHeight = ptIspInOutAttr->tCrop.h;
        break;
    default:
        *pu32HistoInWidth = ptIspInOutAttr->u16IQWidth;
        *pu32HistoInHeight = ptIspInOutAttr->u16IQHeight;
        break;
    }

    switch (eAfSrcSel)
    {
    case AF_SOURCE_FROM_P0_OBC_BF_HDR:
    case AF_SOURCE_FROM_P0_WBG_BF_HDR:
    case AF_SOURCE_FROM_P1_OBC_BF_HDR:
    case AF_SOURCE_FROM_P1_WBG_BF_HDR:
        *pu32AfInWidth = ptIspInOutAttr->tCrop.w;
        *pu32AfInHeight = ptIspInOutAttr->tCrop.h;
        break;
    case AF_SOURCE_FROM_P0_ALSC_AF_HDR:
    case AF_SOURCE_FROM_P0_WBG_AF_HDR:
        *pu32AfInWidth = ptIspInOutAttr->u16IQWidth;
        *pu32AfInHeight = ptIspInOutAttr->u16IQHeight;
        break;
    default:
        break;
    }
}

static ISP_AF_FILTER_ATTR stAfFilterAttrInit =
{
    37, 0, 549, 235, 49, 0, 1023, 0, 1023,
    19, 0, 531, 250, 59, 0, 1023, 0, 1023,
    1, 37, 0, 549, 25, 28,
    1, 32, 0, 544, 169, 0,
    1, 19, 0, 531, 201, 36,
    1, 17, 0, 529, 219, 30,
};

int HalIsp_AF_FilterAttrConfig(ISP_HAL_HANDLE hnd, IspInOutAttr_t *ptIspInOutAttr)
{
    ISP_AF_FILTER_ATTR *pAfFilterAttr = &ptIspInOutAttr->tAfFilterAttr;

    if (pAfFilterAttr->iir1_a0 == 0 && pAfFilterAttr->iir1_a1 == 0 && pAfFilterAttr->iir1_a2 == 0)
    {
        memcpy(pAfFilterAttr, &stAfFilterAttrInit, sizeof(ISP_AF_FILTER_ATTR));
    }

    return ISP_AF_SetFilterAttr(hnd, pAfFilterAttr);
}

static ISP_AF_FILTERSQ stAfFilterSqInit =
{
    0, 1023, 1, 0, 0, 0, 0, 0,
    {6, 7, 7, 6, 6, 6, 7, 6, 6, 7, 6, 6},
    {0, 32, 288, 800, 1152, 1568, 2048, 3200, 3872, 4607, 6271, 7199, 8191},
};

int HalIsp_AF_FilterSqConfig(ISP_HAL_HANDLE hnd, IspInOutAttr_t *ptIspInOutAttr)
{
    ISP_AF_FILTERSQ *pAfFilterSq = &ptIspInOutAttr->tAfFilterSq;

    if (pAfFilterSq->u8AFTblX[0] == 0 && pAfFilterSq->u8AFTblX[1] == 0 && pAfFilterSq->u8AFTblX[2] == 0)
    {
        *pAfFilterSq = stAfFilterSqInit;
    }

    return ISP_AF_SetFilterSq(hnd, pAfFilterSq);
}

int HalIsp_AF_YParamConfig(ISP_HAL_HANDLE hnd, IspInOutAttr_t *ptIspInOutAttr)
{
    ISP_AF_YPARAM *pAfYParam = &ptIspInOutAttr->tAfYParam;

    if (pAfYParam->r == 0 && pAfYParam->g == 0 && pAfYParam->b == 0)
    {
        pAfYParam->r = 76;
        pAfYParam->g = 75;
        pAfYParam->b = 29;
    }

    return ISP_AF_SetYParam(hnd, pAfYParam->r, pAfYParam->g, pAfYParam->b);
}

int HalIsp_AF_PreFilterConfig(ISP_HAL_HANDLE hnd, IspInOutAttr_t *ptIspInOutAttr)
{
    ISP_AF_PRE_FILTER *pAfPreFilter = &ptIspInOutAttr->tAfPreFilter;

    return ISP_AF_SetPreFilter(hnd, pAfPreFilter);
}

static ISP_AF_YMAP stAfYMapInit =
{
    0, 0,
    {4, 4, 4, 4, 6, 7, 8, 9},
    {0, 72, 135, 183, 222, 340, 501, 722, 1023},
};

int HalIsp_AF_YMapConfig(ISP_HAL_HANDLE hnd, IspInOutAttr_t *ptIspInOutAttr)
{
    ISP_AF_YMAP *pAfYMap = &ptIspInOutAttr->tAfYMap;

    if (pAfYMap->ymap_y[0] == 0 && pAfYMap->ymap_y[1] == 0 && pAfYMap->ymap_y[2] == 0 && pAfYMap->ymap_y[3] == 0 && pAfYMap->ymap_y[4] == 0)
    {
        *pAfYMap = stAfYMapInit;
    }

    return ISP_AF_SetYMap(hnd, pAfYMap);
}

static ISP_AF_LDG stAfLdgInit =
{
    0, 0, 0, 0,
    {0, 300, 1023, 1023, 1023, 1023},
    {255, 255, 40, 40, 40, 40},
    {0, 0, 0, 0, 0, 0},
    {0, 0, 0, 0, 0, 0},
};

int HalIsp_AF_LdgConfig(ISP_HAL_HANDLE hnd, IspInOutAttr_t *ptIspInOutAttr)
{
    ISP_AF_LDG *pAfLdg = &ptIspInOutAttr->tAfLdg;

    if (pAfLdg->iir_curve_y[0] == 0 && pAfLdg->iir_curve_y[1] == 0 && pAfLdg->iir_curve_y[2] == 0 && pAfLdg->iir_curve_y[3] == 0 && pAfLdg->iir_curve_y[4] == 0)
    {
        *pAfLdg = stAfLdgInit;
    }

    return ISP_AF_SetLdg(hnd, pAfLdg);
}

u8 HalIsp_ReadDramId(void)
{
    u16 u16Value;
    u32 u32Addr = 0x101202;
    u16 u16Shift = 2;

    u16Value = HalIspReadRegWithBankAddr(u32Addr);
    u16Value = (u16Value >> u16Shift) & 0x3;

    if (IspLogGetEn() & 0x8)
        CamOsPrintf("DRAM ID = 0x%02x\n", u16Value);

    return u16Value;
}

u16 HalIsp_ReadResolutionId(void)
{
    u16 u16IspID;
    u32 u32Addr = 0x101FE0;

    u16IspID = HalIspReadRegWithBankAddr(u32Addr);
    u16IspID = (u16IspID >> 4) & 0x3;

    if (IspLogGetEn() & 0x8)
        CamOsPrintf("ISP chip ID = 0x%02x\n", u16IspID);

    return u16IspID;
}

MS_BOOL HalIsp_CheckChipCapability(u32 u32Width, u32 u32Height)
{
    MS_BOOL bSupport = 1;
    u16 u16OtpFunChkLv1;
    u16 u16OtpFunChkLv2;
    u16 u16OtpFunChkLv1Max;
    u16 u16OtpFuncChkLv2Max;

    u16OtpFunChkLv1 = HalIspReadRegWithBankAddr(0x101F5C) & 0x3;
    u16OtpFunChkLv1Max = HalIspReadRegWithBankAddr(0x101F4C);

    u16OtpFunChkLv2 = HalIspReadRegWithBankAddr(0x101F5E) & 0x3;
    u16OtpFuncChkLv2Max = HalIspReadRegWithBankAddr(0x101F58);

    if (u16OtpFunChkLv1 == 0)
    {
        bSupport = 1;
    }
    else if (u16OtpFunChkLv1 == 3)
    {
        if (u16OtpFunChkLv2 == 0 || u16OtpFunChkLv2 == 3)
        {
            bSupport = 1;
        }
        else if (u16OtpFuncChkLv2Max & 0x10)
        {
            if (u32Width > 3072)
                bSupport = 0;
            else
                bSupport = 1;
        }
    }
    else
    {
        if (u16OtpFunChkLv1Max & 0x10)
        {
            if (u32Width > 3072)
                bSupport = 0;
            else
                bSupport = 1;
        }
    }

    return bSupport;
}

MS_BOOL HalIsp_CheckHdrCapability(void)
{
    return 1;
}

MS_BOOL HalIsp_CheckRotationCapability(IspRotationType_e eRotDirection)
{
    switch (eRotDirection)
    {
    case eIspRotationType_0:
    case eIspRotationType_90:
    case eIspRotationType_180:
    case eIspRotationType_270:
    case eIspRotationType_Mirror:
    case eIspRotationType_Flip:
    case eIspRotationType_90_Mirror:
    case eIspRotationType_270_Mirror:
        return 1;
    default:
        return 0;
    }
}

MS_BOOL HalIsp_CheckLineBufferCapability(u32 InWidth, u32 *nLimitWidth)
{
    *nLimitWidth = 4208;

    return (InWidth > *nLimitWidth) ? 0 : 1;
}

u16 HalIsp_GetVpeCmdqFenceId(void)
{
    u32 u32Addr = 0x1120F0;
    u16 u16Value;

    u16Value = HalIspReadRegWithBankAddr(u32Addr);

    return u16Value;
}

u8 HalIsp_ROT_GetMiuReqNum(void)
{
    if (HalIsp_ReadDramId() == 1)
        return 64;
    else
        return 32;
}

void HalIsp_RDMA_GetMiuReqParam(u32 nWidth, u32 nHeight, u8 *pMiuReqThrd, u8 *pMiuReqMax)
{
    if (HalIsp_ReadDramId() == 1)
    {
        if (nWidth == 1280 && nHeight == 720)
        {
            *pMiuReqThrd = 40;
            *pMiuReqMax = 40;
        }
        else
        {
            *pMiuReqThrd = 64;
            *pMiuReqMax = 64;
        }
    }
    else
    {
        *pMiuReqThrd = 0;
        *pMiuReqMax = 0;
    }
}

void HalIsp_WDMA_GetMiuReqParam(u16 nNode, u16 nIsRingMode, u16 nIsAutoMode, u8 *pMiuReqThrd, u8 *pMiuReqMax)
{
    if (HalIsp_ReadDramId() == 1)
    {
        *pMiuReqThrd = 30;
        *pMiuReqMax = 64;
    }
    else
    {
        *pMiuReqThrd = 16;
        *pMiuReqMax = 32;
    }
}

u8 ISP_MotionRdmaGetMiuReqNum(void)
{
    if (HalIsp_ReadDramId() == 1)
        return 64;

    return 64;
}

isp_handle_t *g_pIspHalHandler;

int HalIsp_Init(ISP_HAL_HANDLE *p_handle)
{
    isp_handle_t *handle;

    handle = CamOsMemAlloc(sizeof(isp_handle_t));
    if (handle)
    {
        handle->isp0_cfg = (volatile Mercury6_reg_isp0 *)(IspSysGetRegBase() + 0x260400);
        handle->isp1_cfg = (volatile Mercury6_reg_isp1 *)(IspSysGetRegBase() + 0x260600);
        handle->isp_decomp_cfg = (volatile Mercury6_reg_isp_decomp *)(IspSysGetRegBase() + 0x262200);
        handle->isp_gain0_cfg = (volatile Mercury6_reg_isp_gain0 *)(IspSysGetRegBase() + 0x262400);
        handle->isp_gain1_cfg = (volatile Mercury6_reg_isp_gain1 *)(IspSysGetRegBase() + 0x262600);
        handle->isp_dpc_cfg = (volatile Mercury6_reg_isp_dpc *)(IspSysGetRegBase() + 0x262c00);
        handle->isp_ct_spk_cfg = (volatile Mercury6_reg_isp_ct_spk *)(IspSysGetRegBase() + 0x262e00);
        handle->isp_rgbir_cfg = (volatile Mercury6_reg_isp_rgbir *)(IspSysGetRegBase() + 0x263000);
        handle->isp_lsc_cfg = (volatile Mercury6_reg_isp_lsc *)(IspSysGetRegBase() + 0x263200);
        handle->isp_af_cfg = (volatile Mercury6_reg_isp_af *)(IspSysGetRegBase() + 0x263400);
        handle->isp_sta_cfg = (volatile Mercury6_reg_isp_sta *)(IspSysGetRegBase() + 0x263600);
        handle->isp_af1_cfg = (volatile Mercury6_reg_isp_af1 *)(IspSysGetRegBase() + 0x263800);
        handle->isp_alsc_cfg = (volatile Mercury6_reg_isp_alsc *)(IspSysGetRegBase() + 0x263a00);
        handle->isp_hdr_cfg = (volatile Mercury6_reg_isp_hdr *)(IspSysGetRegBase() + 0x263c00);
        handle->isp_log_cfg = (volatile Mercury6_reg_isp_log *)(IspSysGetRegBase() + 0x264000);
        handle->isp_wdr0_cfg = (volatile Mercury6_reg_isp_wdr0 *)(IspSysGetRegBase() + 0x264200);
        handle->isp_wdr1_cfg = (volatile Mercury6_reg_isp_wdr1 *)(IspSysGetRegBase() + 0x264400);
        handle->isp_ci_cfg = (volatile Mercury6_reg_isp_ci *)(IspSysGetRegBase() + 0x264a00);
        handle->isp_bnr_cfg = (volatile Mercury6_reg_isp_bnr *)(IspSysGetRegBase() + 0x264c00);
        handle->isp_bpfc_cfg = (volatile Mercury6_reg_isp_bpfc *)(IspSysGetRegBase() + 0x264e00);
        handle->isp_3dnr0_cfg = (volatile Mercury6_reg_isp_3dnr0 *)(IspSysGetRegBase() + 0x265000);
        handle->isp_3dnr1_cfg = (volatile Mercury6_reg_isp_3dnr1 *)(IspSysGetRegBase() + 0x265200);
        handle->isp_3dnr2_cfg = (volatile Mercury6_reg_isp_3dnr2 *)(IspSysGetRegBase() + 0x265400);
        handle->isp_3dnr3_cfg = (volatile Mercury6_reg_isp_3dnr3 *)(IspSysGetRegBase() + 0x265600);
        handle->isp_3dnr4_cfg = (volatile Mercury6_reg_isp_3dnr4 *)(IspSysGetRegBase() + 0x265800);
        handle->isp_3dnr5_cfg = (volatile Mercury6_reg_isp_3dnr5 *)(IspSysGetRegBase() + 0x265a00);
        handle->isp_mlnr0_cfg = (volatile Mercury6_reg_isp_mlnr0 *)(IspSysGetRegBase() + 0x266000);
        handle->isp_mlnr1_cfg = (volatile Mercury6_reg_isp_mlnr1 *)(IspSysGetRegBase() + 0x266200);
        handle->isp_yee0_cfg = (volatile Mercury6_reg_isp_yee0 *)(IspSysGetRegBase() + 0x266600);
        handle->isp_yee1_cfg = (volatile Mercury6_reg_isp_yee1 *)(IspSysGetRegBase() + 0x266800);
        handle->isp_yee2_cfg = (volatile Mercury6_reg_isp_yee2 *)(IspSysGetRegBase() + 0x266a00);
        handle->isp_pxl0_cfg = (volatile Mercury6_reg_isp_pxl0 *)(IspSysGetRegBase() + 0x267000);
        handle->isp_pxl1_cfg = (volatile Mercury6_reg_isp_pxl1 *)(IspSysGetRegBase() + 0x267200);
        handle->isp_shp_cfg = (volatile Mercury6_reg_isp_shp *)(IspSysGetRegBase() + 0x267400);
        handle->isp_xnr_cfg = (volatile Mercury6_reg_isp_xnr *)(IspSysGetRegBase() + 0x267a00);
        handle->isp_xvr_cfg = (volatile Mercury6_reg_isp_xvr *)(IspSysGetRegBase() + 0x268400);
        handle->isp_yuv_cfg = (volatile Mercury6_reg_isp_yuv *)(IspSysGetRegBase() + 0x267c00);
        handle->wdma0_cfg = (volatile Mercury6_reg_isp_dma0 *)(IspSysGetRegBase() + 0x261000);
        handle->wdma1_cfg = (volatile Mercury6_reg_isp_dma0 *)(IspSysGetRegBase() + 0x261080);
        handle->wdma2_cfg = (volatile Mercury6_reg_isp_dma0 *)(IspSysGetRegBase() + 0x261100);
        handle->wdma3_cfg = (volatile Mercury6_reg_isp_dma0 *)(IspSysGetRegBase() + 0x261180);
        handle->dma_fbc0_cfg = (volatile Mercury6_reg_isp_dma_fbc *)(IspSysGetRegBase() + 0x2611e0);
        handle->rdma0_cfg = (volatile Mercury6_reg_isp_dma1 *)(IspSysGetRegBase() + 0x261400);
        handle->rdma1_cfg = (volatile Mercury6_reg_isp_dma1 *)(IspSysGetRegBase() + 0x261480);
        handle->wdma4_cfg = (volatile Mercury6_reg_isp_dma0 *)(IspSysGetRegBase() + 0x261600);
        handle->wdma5_cfg = (volatile Mercury6_reg_isp_dma0 *)(IspSysGetRegBase() + 0x261680);
        handle->wdma6_cfg = (volatile Mercury6_reg_isp_dma0 *)(IspSysGetRegBase() + 0x261700);
        handle->wdma7_cfg = (volatile Mercury6_reg_isp_dma0 *)(IspSysGetRegBase() + 0x261780);
        handle->dma_fbc1_cfg = (volatile Mercury6_reg_isp_dma_fbc *)(IspSysGetRegBase() + 0x2617e0);
        handle->wdma8_cfg = (volatile Mercury6_reg_isp_dma0 *)(IspSysGetRegBase() + 0x269000);
        handle->wdma9_cfg = (volatile Mercury6_reg_isp_dma0 *)(IspSysGetRegBase() + 0x269080);
        handle->wdma10_cfg = (volatile Mercury6_reg_isp_dma0 *)(IspSysGetRegBase() + 0x269100);
        handle->wdma11_cfg = (volatile Mercury6_reg_isp_dma0 *)(IspSysGetRegBase() + 0x269180);
        handle->dma_fbc2_cfg = (volatile Mercury6_reg_isp_dma_fbc *)(IspSysGetRegBase() + 0x2691e0);
        handle->wdma12_cfg = (volatile Mercury6_reg_isp_dma0 *)(IspSysGetRegBase() + 0x269200);
        handle->wdma13_cfg = (volatile Mercury6_reg_isp_dma0 *)(IspSysGetRegBase() + 0x269280);
        handle->wdma14_cfg = (volatile Mercury6_reg_isp_dma0 *)(IspSysGetRegBase() + 0x269300);
        handle->wdma15_cfg = (volatile Mercury6_reg_isp_dma0 *)(IspSysGetRegBase() + 0x269380);
        handle->dma_fbc3_cfg = (volatile Mercury6_reg_isp_dma_fbc *)(IspSysGetRegBase() + 0x2693e0);
        handle->dma420_cfg = (volatile Mercury6_reg_isp_dma420 *)(IspSysGetRegBase() + 0x261800);
        handle->fbcd0_cfg = (volatile Mercury6_reg_isp_fbcd *)(IspSysGetRegBase() + 0x261c00);
        handle->fbcd1_cfg = (volatile Mercury6_reg_isp_fbcd *)(IspSysGetRegBase() + 0x261e00);
        handle->fbcd2_cfg = (volatile Mercury6_reg_isp_fbcd *)(IspSysGetRegBase() + 0x269400);
        handle->fbcd3_cfg = (volatile Mercury6_reg_isp_fbcd *)(IspSysGetRegBase() + 0x269600);
        handle->mload_cfg = (volatile Mercury6_reg_isp_mload *)(IspSysGetRegBase() + 0x261a00);
        handle->rot_cfg = (volatile Mercury6_reg_isp_rot *)(IspSysGetRegBase() + 0x262000);
        handle->isp_scl0_cfg = (volatile Mercury6_reg_isp_scl *)(IspSysGetRegBase() + 0x269800);
        handle->isp_scl1_cfg = (volatile Mercury6_reg_isp_scl *)(IspSysGetRegBase() + 0x269900);
        handle->isp_scl2_cfg = (volatile Mercury6_reg_isp_scl *)(IspSysGetRegBase() + 0x269a00);
        handle->isp_scl3_cfg = (volatile Mercury6_reg_isp_scl *)(IspSysGetRegBase() + 0x269b00);
        handle->isp_scl4_cfg = (volatile Mercury6_reg_isp_scl *)(IspSysGetRegBase() + 0x269c00);
        handle->isp_scl5_cfg = (volatile Mercury6_reg_isp_scl *)(IspSysGetRegBase() + 0x269d00);
        handle->isp_scl6_cfg = (volatile Mercury6_reg_isp_scl *)(IspSysGetRegBase() + 0x269e00);
        handle->isp_scl7_cfg = (volatile Mercury6_reg_isp_scl *)(IspSysGetRegBase() + 0x269f00);
        handle->isp_yuv2bayer0_cfg = (volatile Mercury6_reg_isp_yuv2bay *)(IspSysGetRegBase() + 0x261200);
        handle->isp_yuv2bayer1_cfg = (volatile Mercury6_reg_isp_yuv2bay *)(IspSysGetRegBase() + 0x261240);
        handle->isp_yuv2bayer2_cfg = (volatile Mercury6_reg_isp_yuv2bay *)(IspSysGetRegBase() + 0x261280);
        handle->isp_yuv2bayer3_cfg = (volatile Mercury6_reg_isp_yuv2bay *)(IspSysGetRegBase() + 0x2612c0);
        handle->isp_yuv2bayer4_cfg = (volatile Mercury6_reg_isp_yuv2bay *)(IspSysGetRegBase() + 0x261300);
        handle->isp_yuv2bayer5_cfg = (volatile Mercury6_reg_isp_yuv2bay *)(IspSysGetRegBase() + 0x261340);
        handle->isp_yuv2bayer6_cfg = (volatile Mercury6_reg_isp_yuv2bay *)(IspSysGetRegBase() + 0x261380);
        handle->isp_yuv2bayer7_cfg = (volatile Mercury6_reg_isp_yuv2bay *)(IspSysGetRegBase() + 0x2613c0);

        if (IspLogGetEn() & 0x1)
            CamOsPrintf("IspSysGetRegBase = 0x%X\n", IspSysGetRegBase());
        if (IspLogGetEn() & 0x1)
            CamOsPrintf("isp0_cfg base = 0x%X\n", handle->isp0_cfg);

        handle->pIspHalRegCmdQ = NULL;
        handle->ptHwStatisticsIpMemLayout = NULL;

        *p_handle = handle;
        g_pIspHalHandler = handle;
    }
    else
    {
        return -1;
    }

    return 0;
}

int HalIsp_Deinit(ISP_HAL_HANDLE hnd)
{
    isp_hal_handle *handle = (isp_hal_handle *)hnd;

    CamOsMemRelease(handle);

    return 0;
}

int HalIsp_ShowInfo(ISP_HAL_HANDLE hnd, char *sBuf, unsigned int nStrLen)
{
    int val;
    char *msg;
    char *sStr = sBuf;
    isp_hal_handle *handle = (isp_hal_handle *)hnd;
    int iFilled = 0;

    iFilled += CamOsSnprintf(sStr + iFilled, nStrLen - iFilled, "PIPE0 ACK TIE:\t %d\n",
                             handle->isp0_cfg->reg_isp_icp_ack_tie1);

    iFilled += CamOsSnprintf(sStr + iFilled, nStrLen - iFilled, "HDR mode:\t %d\n",
                             handle->isp0_cfg->reg_isp_hdr_clk_en);

    switch (handle->dma_fbc0_cfg->reg_isp_sensor0_format)
    {
    case 1:
        val = 10;
        break;
    case 2:
        val = 16;
        break;
    case 3:
        val = 12;
        break;
    default:
        val = 8;
        break;
    }

    if (handle->isp0_cfg->reg_isp_sensor_rgb_in)
        msg = "RGB";
    else
        msg = "YUV422";

    iFilled += CamOsSnprintf(sStr + iFilled, nStrLen - iFilled, "PixelFmt: %s%d", msg, val);

    switch (handle->isp0_cfg->reg_isp_sensor_array)
    {
    case 1:
        msg = "GR";
        break;
    case 2:
        msg = "GB";
        break;
    case 3:
        msg = "BG";
        break;
    default:
        msg = "RG";
        break;
    }

    iFilled += CamOsSnprintf(sStr + iFilled, nStrLen - iFilled, " BayerID:%s\n", msg);

    iFilled += CamOsSnprintf(sStr + iFilled, nStrLen - iFilled, "P0 HS:%d HF:%d\t\n",
                             handle->isp0_cfg->reg_p0h_rawstore_mode,
                             handle->isp0_cfg->reg_p0h_rawfetch_mode);

    iFilled += CamOsSnprintf(sStr + iFilled, nStrLen - iFilled, "P1 HS:%d HF:%d\t\n",
                             handle->isp0_cfg->reg_p1h_rawstore_mode,
                             handle->isp0_cfg->reg_p1h_rawfetch_mode);

    iFilled += CamOsSnprintf(sStr + iFilled, nStrLen - iFilled, "P2 HS:%d, P3 HS:%d, P4 HS:%d, P5 HS:%d, P6 HS:%d, P7 HS:%d\t\n",
                             handle->isp0_cfg->reg_p2h_rawstore_mode,
                             handle->isp0_cfg->reg_p3h_rawstore_mode,
                             handle->isp0_cfg->reg_p4h_rawstore_mode,
                             handle->isp0_cfg->reg_p5h_rawstore_mode,
                             handle->isp0_cfg->reg_p6h_rawstore_mode,
                             handle->isp0_cfg->reg_p7h_rawstore_mode);

    iFilled += CamOsSnprintf(sStr + iFilled, nStrLen - iFilled, "AE Stats: x=%d, y=%d,blk_w=%d, blk_h=%d\n",
                             handle->isp_sta_cfg->reg_ae_blk_h_offset,
                             handle->isp_sta_cfg->reg_ae_blk_v_offset,
                             handle->isp_sta_cfg->reg_ae_blksize_x_m1,
                             handle->isp_sta_cfg->reg_ae_blksize_y_m1);

    iFilled += CamOsSnprintf(sStr + iFilled, nStrLen - iFilled, "AWB Stats: x=%d, y=%d, m=%d, n=%d, blk_w=%d, blk_h=%d\n",
                             handle->isp_sta_cfg->reg_awb_blk_h_offset,
                             handle->isp_sta_cfg->reg_awb_blk_v_offset,
                             handle->isp_sta_cfg->reg_awb_blknum_x_m1,
                             handle->isp_sta_cfg->reg_awb_blknum_y_m1,
                             handle->isp_sta_cfg->reg_awb_blksize_x_m1,
                             handle->isp_sta_cfg->reg_awb_blksize_y_m1);

    iFilled += CamOsSnprintf(sStr + iFilled, nStrLen - iFilled, "AE0 addr: 0x%X\n",
                             ((handle->isp_sta_cfg->reg_ae_statis_base +
                               (handle->isp_sta_cfg->reg_ae_statis_base_1 << 16)) << 4) + 0x20000000);

    iFilled += CamOsSnprintf(sStr + iFilled, nStrLen - iFilled, "Histo0 addr: 0x%X\n",
                             ((handle->isp_sta_cfg->reg_histo_statis_base_1 +
                               (handle->isp_sta_cfg->reg_histo_statis_base_1 << 16)) << 4) + 0x20000000);

    iFilled += CamOsSnprintf(sStr + iFilled, nStrLen - iFilled, "AWB addr: 0x%X\n",
                             ((handle->isp_sta_cfg->reg_awb_statis_base +
                               (handle->isp_sta_cfg->reg_awb_statis_base_1 << 16)) << 4) + 0x20000000);

    iFilled += CamOsSnprintf(sStr + iFilled, nStrLen - iFilled, "AF addr: 0x%X\n",
                             ((handle->isp_af_cfg->reg_af_dma_addr +
                               (handle->isp_af_cfg->reg_af_dma_addr_1 << 16)) << 4) + 0x20000000);

    iFilled += CamOsSnprintf(sStr + iFilled, nStrLen - iFilled, "Output Line Cnt: %d\n", ISP_GetDbgOutLineCnt(hnd));
    iFilled += CamOsSnprintf(sStr + iFilled, nStrLen - iFilled, "Output Pixel Cnt: %d\n", ISP_GetDbgOutPixelCnt(hnd));
    iFilled += CamOsSnprintf(sStr + iFilled, nStrLen - iFilled, "Input Line Cnt: %d\n", ISP_GetDbgInputLineCnt(hnd));
    iFilled += CamOsSnprintf(sStr + iFilled, nStrLen - iFilled, "Input Pixel Cnt: %d\n", ISP_GetDbgInputPixelCnt(hnd));
    iFilled += CamOsSnprintf(sStr + iFilled, nStrLen - iFilled, "SCL ACK: %d\n", ISP_GetDbgSclAck(hnd));
    iFilled += CamOsSnprintf(sStr + iFilled, nStrLen - iFilled, "DNR/ROT Addr: %d/%x\n", ISP_GetDbg3DNRRingIndex(hnd), ISP_GetDbgRotBaseAddr(hnd));
    iFilled += CamOsSnprintf(sStr + iFilled, nStrLen - iFilled, "Misc_Done: 0x%0x\n", ISP_GetDbgMiscDone(hnd));

    sStr[iFilled] = '\0';

    return iFilled;
}

void ISP_HAL_Dump_Reg(u16 BankNo)
{
    u32 addr;
    u32 l_offset = 0;
    u32 start;
    u32 len = 0x100;
    u32 BankAddr;
    char token_buf[8];
    char l_buf[128];

    BankAddr = BankNo << 8;
    start = BankAddr;

    for (addr = start; addr < start + len; addr += 2)
    {
        if ((addr & 0xFF) == 0)
        {
            if (IspLogGetEn() & 0x1)
                CamOsPrintf("BANK x%04X :\n", addr >> 8);
        }

        if ((addr & 0xF) == 0)
        {
            CamOsSnprintf(token_buf, sizeof(token_buf), "%02X:", (addr & 0xFF) >> 1);
            strcpy(l_buf, token_buf);
            l_offset = strlen(token_buf);
        }

        CamOsSnprintf(token_buf, sizeof(token_buf), " %04X", *(volatile u16 *)(IspSysGetRegBase() + addr * 2));
        strcpy(l_buf + l_offset, token_buf);
        l_offset += strlen(token_buf);

        if ((addr & 0xF) == 0xE)
        {
            if (IspLogGetEn() & 0x1)
                CamOsPrintf("%s\n", l_buf);
        }
    }

    if (IspLogGetEn() & 0x1)
        CamOsPrintf("Dump End\n");
}
