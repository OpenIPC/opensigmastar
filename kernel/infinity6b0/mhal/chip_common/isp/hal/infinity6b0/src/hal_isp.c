#include "../pub/iNfinity6b0_reg_isp_3dnr0.h"
#include "../pub/iNfinity6b0_reg_isp_3dnr2.h"
#include "../pub/iNfinity6b0_reg_isp_3dnr3.h"
#include "../pub/iNfinity6b0_reg_isp_3dnr4.h"
#include "../pub/iNfinity6b0_reg_isp_3dnr5.h"
#include "../pub/iNfinity6b0_reg_isp_af.h"
#include "../pub/iNfinity6b0_reg_isp_af1.h"
#include "../pub/iNfinity6b0_reg_isp_alsc.h"
#include "../pub/iNfinity6b0_reg_isp_bnr.h"
#include "../pub/iNfinity6b0_reg_isp_bpfc.h"
#include "../pub/iNfinity6b0_reg_isp_ci.h"
#include "../pub/iNfinity6b0_reg_isp_ct_spk.h"
#include "../pub/iNfinity6b0_reg_isp_decomp.h"
#include "../pub/iNfinity6b0_reg_isp_dma_fbc.h"
#include "../pub/iNfinity6b0_reg_isp_dma0.h"
#include "../pub/iNfinity6b0_reg_isp_dma1.h"
#include "../pub/iNfinity6b0_reg_isp_dpc.h"
#include "../pub/iNfinity6b0_reg_isp_gain0.h"
#include "../pub/iNfinity6b0_reg_isp_gain1.h"
#include "../pub/iNfinity6b0_reg_isp_gnr0.h"
#include "../pub/iNfinity6b0_reg_isp_gnr1.h"
#include "../pub/iNfinity6b0_reg_isp_hdr.h"
#include "../pub/iNfinity6b0_reg_isp_log.h"
#include "../pub/iNfinity6b0_reg_isp_lsc.h"
#include "../pub/iNfinity6b0_reg_isp_mload.h"
#include "../pub/iNfinity6b0_reg_isp_pxl0.h"
#include "../pub/iNfinity6b0_reg_isp_pxl1.h"
#include "../pub/iNfinity6b0_reg_isp_rgbir.h"
#include "../pub/iNfinity6b0_reg_isp_rot.h"
#include "../pub/iNfinity6b0_reg_isp_shp.h"
#include "../pub/iNfinity6b0_reg_isp_sta.h"
#include "../pub/iNfinity6b0_reg_isp_wdr0.h"
#include "../pub/iNfinity6b0_reg_isp_wdr1.h"
#include "../pub/iNfinity6b0_reg_isp_yee0.h"
#include "../pub/iNfinity6b0_reg_isp_yee1.h"
#include "../pub/iNfinity6b0_reg_isp_yee2.h"
#include "../pub/iNfinity6b0_reg_isp_yuv.h"
#include "../pub/iNfinity6b0_reg_isp0.h"
#include "../../../../common/mhal_common.h"
#include "../../../common/drv_ms_isp_general.h"
#include "../../../../../include/common/mhal_cmdq.h"
#include "../../../../common/hal_isp_cmdq_if.h"
#include "../pub/hal_isp.h"
#include "../inc/hal_isp_private.h"
#include "../inc/hal_clkpad.h"
#include "../inc/hal_reg_rw.h"
#include "../../../drv/inc/isplog.h"
#include "cam_os_wrapper.h"
#include "../../../common/isp_mem_api.h"
#include "../pub/hal_isp_shadow.h"
#include "../pub/hal_interrupt_handler.h"

int int_to_twos_complement(int in, int in_unsign, int in_bit, int out_bit);
int twos_complement_to_int(int in, int out_unsign, int in_bit, int out_bit);
static volatile iNfinity6b0_reg_isp_dma0 *ISP_WDMABase(ISP_HAL_HANDLE hnd, IspDmaId_e id);
static volatile iNfinity6b0_reg_isp_dma1 *ISP_RDMABase(ISP_HAL_HANDLE hnd, IspDmaId_e id);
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
int ISP_RDMASetPitch(ISP_HAL_HANDLE hnd, IspDmaId_e id, int width, int height, ISP_DATAPRECISION prec, unsigned int u32Pitch, short unsigned int u16StartX);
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
int ISP_DmaCompressEnable(ISP_HAL_HANDLE hnd, MS_BOOL enable);
int ISP_DmaFbcEnable(ISP_HAL_HANDLE hnd, IspDmaId_e id, MS_BOOL enable);
int ISP_DmaFbdEnable(ISP_HAL_HANDLE hnd, IspDmaId_e id, MS_BOOL enable);
int ISP_WdmaFifoConfig(ISP_HAL_HANDLE hnd, MS_BOOL bHdrRtMode);
int ISP_DmaFbcVsyncSelection(ISP_HAL_HANDLE hnd, IspWdmaFbcVsyncSelection eSelection);
int ISP_DmaFbdFrameWidth(ISP_HAL_HANDLE hnd, IspDmaId_e id, int width);
unsigned int ISP_ExtWdmaGetId(void);
int ISP_IsExtWdam420(void);
int ISP_IsExtWdam2(void);
MS_BOOL HalIsp_IsExtWdamEnable(ISP_HAL_HANDLE hnd);
short unsigned int HalIsp_ExtWdmaGetLineCnt(ISP_HAL_HANDLE hnd);
int HalIsp_ExtWdmaEnable(ISP_HAL_HANDLE hnd, MS_BOOL bEnable, MS_BOOL bForceRiuEn);
inline int HalIsp_ExtWdmaSetBaseAddr(ISP_HAL_HANDLE hnd, ISP_EXT_WDMA_ATTR tIspExtWdmaAttr);
int HalIsp_ExtWdmaGetBaseAddr(ISP_HAL_HANDLE hnd, unsigned int *u32AddrY, unsigned int *u32AddrC, unsigned int *u32AddrV);
inline int HalIsp_ExtWdmaSetSize(ISP_HAL_HANDLE hnd, ISP_EXT_WDMA_ATTR tIspExtWdmaAttr);
int HalIsp_ExtWdmaActConfig(ISP_HAL_HANDLE hnd, ISP_EXT_WDMA_ATTR tIspExtWdmaAttr);
int ISP_SetISPCrop(ISP_HAL_HANDLE hnd, ISP_PIPE_e isp_pipe, ISP_CROP_WIN win);
int ISP_GetISPCrop(ISP_HAL_HANDLE hnd, ISP_PIPE_e isp_pipe, ISP_CROP_WIN *win);
int ISP_SetBayerScaler(ISP_HAL_HANDLE hnd, ISP_PIPE_e isp_pipe, IspBayerSclCfg_t *pBSCfg);
int ISP_SetWDMACrop(ISP_HAL_HANDLE hnd, ISP_PIPE_e isp_pipe, ISP_CROP_WIN win);
int ISP_GetWDMACrop(ISP_HAL_HANDLE hnd, ISP_PIPE_e isp_pipe, ISP_CROP_WIN *win);
int ISP_ConfigIspPipeSrcMux(ISP_HAL_HANDLE hnd);
int ISP_ISPMasterEnable(ISP_HAL_HANDLE hnd, MS_BOOL enable);
int ISP_SenClkPol(ISP_HAL_HANDLE hnd, CLK_POL pol);
int ISP_SenPCLKDelay(ISP_HAL_HANDLE hnd, int delay);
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
int ISP_GetSensorBus(ISP_HAL_HANDLE hnd, SIF_BUS *type);
int ISP_HsyncPipeDelayYCmode(ISP_HAL_HANDLE hnd, int value);
int ISP_HsyncPipeDelayYCmodeMask(ISP_HAL_HANDLE hnd, int value);
int ISP_ICPASync(ISP_HAL_HANDLE hnd, ISP_PIPE_e eIsp_Pipe, MS_BOOL enable);
int ISP_IQEnable(ISP_HAL_HANDLE hnd, ISP_IQ_BLK blk, unsigned char enable);
int ISP_ClearAEAWBStats(ISP_HAL_HANDLE hnd);
int ISP_EnableISP(ISP_HAL_HANDLE hnd, ISP_PIPE_e isp_pipe, MS_BOOL enable);
int ISP_BypassISP(ISP_HAL_HANDLE hnd, MS_BOOL enable);
int ISP_SWReset(ISP_HAL_HANDLE hnd, ISP_PIPE_e isp_pipe, MS_BOOL enable);
int ISP_IrqResetSwIf(ISP_HAL_HANDLE hnd, ISP_PIPE_e isp_pipe, MS_BOOL enable);
void ISP_IrqResetIp(ISP_HAL_HANDLE hnd, unsigned int nResetIpFlag);
int ISP_AFIFOSWReset(ISP_HAL_HANDLE hnd, MS_BOOL enable);
int ISP_WdmaSwReset(ISP_HAL_HANDLE hnd, MS_BOOL enable);
int ISP_RdmaSwReset(ISP_HAL_HANDLE hnd, MS_BOOL enable);
int ISP_Dma420SwReset(ISP_HAL_HANDLE hnd, MS_BOOL enable);
int ISP_MloadSwReset(ISP_HAL_HANDLE hnd, MS_BOOL enable);
int ISP_RiuSwReset(ISP_HAL_HANDLE hnd, MS_BOOL enable);
int ISP_RotationSWReset(ISP_HAL_HANDLE hnd, MS_BOOL enable);
int ISP_EnableDblBuf(ISP_HAL_HANDLE hnd, ISP_PIPE_e isp_pipe, MS_BOOL enable);
int ISP_TriggerDblBuf(ISP_HAL_HANDLE hnd, ISP_PIPE_e isp_pipe);
int ISP_3DSensorReset(ISP_HAL_HANDLE hnd, int idx, MS_BOOL reset);
int ISP_3DSensorPowerOff(ISP_HAL_HANDLE hnd, int idx, MS_BOOL powerdn);
int ISP_InputEnable(ISP_HAL_HANDLE hnd, MS_BOOL en);
int ISP_Isp2SclEnable(ISP_HAL_HANDLE hnd, MS_BOOL enable);
int ISP_BayerTopClkEnable(ISP_HAL_HANDLE hnd, MS_BOOL enable);
int ISP_PixelTopClkEnable(ISP_HAL_HANDLE hnd, MS_BOOL enable);
int ISP_DpcClkEnable(ISP_HAL_HANDLE hnd, MS_BOOL enable);
int ISP_WdrClkEnable(ISP_HAL_HANDLE hnd, MS_BOOL enable);
int ISP_InterfaceClkEnable(ISP_HAL_HANDLE hnd, ISP_PIPE_e isp_pipe, MS_BOOL enable);
int ISP_AE_SetIntBlockRowNum(ISP_HAL_HANDLE hnd, volatile unsigned int u4Num);
int ISP_AE_SetSubWinCfg(ISP_HAL_HANDLE hnd, ISP_AE_SUBWIN_IDX idx, ISP_AE_SUBWIN win);
int ISP_AE_SetDgain(ISP_HAL_HANDLE hnd, int enable0, int dgain0, int enable1, int dgain1);
int ISP_AE_SetDgain_P1(ISP_HAL_HANDLE hnd, int enable, int dgain);
int ISP_AE_SetDgain_Post(ISP_HAL_HANDLE hnd, int enable, int dgain);
int ISP_AE_StatsEnable(ISP_HAL_HANDLE hnd, MS_BOOL enable);
int ISP_AE_SourceSelect(ISP_HAL_HANDLE hnd, volatile ISP_AE_SOURCE_SELECT eSource);
int ISP_AE_SetWin(ISP_HAL_HANDLE hnd, ISP_AE_WIN win);
int ISP_AE_GetWin(ISP_HAL_HANDLE hnd, ISP_AEAWB_WIN *win);
int ISP_AE_GetStats(ISP_HAL_HANDLE hnd, ISP_AE_STATIS *stats);
int ISP_AE_SetStatsBuf(ISP_HAL_HANDLE hnd, unsigned int miu_addr);
int ISP_AWB_StatsEnable(ISP_HAL_HANDLE hnd, MS_BOOL enable);
int ISP_AWB_GetStatsEnable(ISP_HAL_HANDLE hnd, MS_BOOL *penable);
int ISP_AEAWB_StatsMode(ISP_HAL_HANDLE hnd, ISP_AEAWB_STATS_MODE mode);
int ISP_AWB_SetWin(ISP_HAL_HANDLE hnd, RECT_t tImgSize, ISP_AWB_WIN win);
int ISP_AWB_SourceSelect(ISP_HAL_HANDLE hnd, volatile ISP_AWB_SOURCE_SELECT eSource);
int ISP_AWB_GetSourceSelect(ISP_HAL_HANDLE hnd, ISP_AWB_SOURCE_SELECT *peSource);
int ISP_AWB_GetStats(ISP_HAL_HANDLE hnd, ISP_AWB_STATIS *stats);
int ISP_AWB_SetStatsBuf(ISP_HAL_HANDLE hnd, unsigned int miu_addr);
int ISP_AF_StatsEnable(ISP_HAL_HANDLE hnd, MS_BOOL enable);
int ISP_AF_SourceSelect(ISP_HAL_HANDLE hnd, volatile ISP_AF_SOURCE_SELECT eSource);
int ISP_AF_SetStatsMode(ISP_HAL_HANDLE hnd, ISP_AF_STATS_MODE mode);
int ISP_AF_SetROIMode(ISP_HAL_HANDLE hnd, ISP_AF_ROI_MODE mode, unsigned int vertical_block_number);
int ISP_AF_GetROIMode(ISP_HAL_HANDLE hnd, volatile ISP_AF_ROI_MODE *pmode, unsigned int *pvertical_block_number);
int ISP_AF_GetNumWins(ISP_HAL_HANDLE hnd, volatile int *num);
int ISP_AF_SetWins(ISP_HAL_HANDLE hnd, ISP_AF_WIN win, int idx);
int ISP_AF_GetWins(ISP_HAL_HANDLE hnd, volatile ISP_AF_WIN *win, int idx);
int ISP_AF_SetStatsBuf(ISP_HAL_HANDLE hnd, unsigned int miu_addr);
int ISP_AF_GetStats(ISP_HAL_HANDLE hnd, volatile ISP_AF_STATS *stats, int idx);
int ISP_AF_SetFilterAttr(ISP_HAL_HANDLE hnd, const ISP_AF_FILTER_ATTR *paf_filter_attr);
int ISP_AF_GetFilterAttr(ISP_HAL_HANDLE hnd, volatile ISP_AF_FILTER_ATTR *paf_filter_attr);
int ISP_AF_SetFilterSq(ISP_HAL_HANDLE hnd, const ISP_AF_FILTERSQ *paf_filtersq);
int ISP_AF_GetFilterSq(ISP_HAL_HANDLE hnd, volatile ISP_AF_FILTERSQ *paf_filtersq);
int ISP_MOT_StatsEnable(ISP_HAL_HANDLE hnd, MS_BOOL enable);
int ISP_MOT_SetAttr(ISP_HAL_HANDLE hnd, ISP_MOT_ATTR attr);
int ISP_HISTO_StatsEnable(ISP_HAL_HANDLE hnd, MS_BOOL enable, int idx);
int ISP_HISTO_SourceSelect(ISP_HAL_HANDLE hnd, volatile ISP_HISTO_SOURCE_SELECT eSource);
int ISP_HISTO_SetAttr(ISP_HAL_HANDLE hnd, ISP_HISTO_ATTR *attr);
int ISP_HISTO_SetWins(ISP_HAL_HANDLE hnd, ISP_HISTO_WIN *win, int idx);
int ISP_HISTO_GetWins(ISP_HAL_HANDLE hnd, volatile ISP_HISTO_WIN *win, int idx);
int ISP_HISTO_SetStatsBuf(ISP_HAL_HANDLE hnd, unsigned int miu_addr);
int ISP_RGBIR_StatsEnable(ISP_HAL_HANDLE hnd, MS_BOOL enable);
int ISP_RGBIR_SetAttr(ISP_HAL_HANDLE hnd, ISP_RGBIR_ATTR *attr);
int ISP_RGBIR_SetWins(ISP_HAL_HANDLE hnd, ISP_RGBIR_WIN *win);
int ISP_RGBIR_GetWins(ISP_HAL_HANDLE hnd, ISP_RGBIR_WIN *win);
int ISP_RGBIR_SetStatsBuf(ISP_HAL_HANDLE hnd, unsigned int miu_addr);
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
short unsigned int ISP_GetFifoMaxValid(ISP_HAL_HANDLE hnd, IspDmaId_e id);
int ISP_SetIspOutputLineCountInt(ISP_HAL_HANDLE hnd, ISP_PIPE_e isp_pipe, volatile unsigned int Line);
int ISP_SetLineCountInt0(ISP_HAL_HANDLE hnd, unsigned int Line);
int ISP_SetLineCountInt1(ISP_HAL_HANDLE hnd, unsigned int Line);
int ISP_SetLineCountInt2(ISP_HAL_HANDLE hnd, unsigned int Line);
int ISP_SetHDRBufLineCountY(ISP_HAL_HANDLE hnd, unsigned int Line);
int ISP_SetHDRCoreLineCountY(ISP_HAL_HANDLE hnd, unsigned int Line);
unsigned int ISP_GetDbgOut(ISP_HAL_HANDLE hnd, unsigned int mode, unsigned int mux);
unsigned int ISP_GetDbgOutLineCnt(ISP_HAL_HANDLE hnd);
unsigned int ISP_GetDbgOutPixelCnt(ISP_HAL_HANDLE hnd);
unsigned int ISP_GetDbgInputPixelCnt(ISP_HAL_HANDLE hnd);
inline unsigned int ISP_GetDbgInputLineCnt(ISP_HAL_HANDLE hnd);
unsigned int ISP_GetDbgSclAck(ISP_HAL_HANDLE hnd);
unsigned int ISP_GetDbgRotBaseAddr(ISP_HAL_HANDLE hnd);
unsigned int ISP_GetDbg3DNRRingIndex(ISP_HAL_HANDLE hnd);
int HalIsp_InitReg(ISP_HAL_HANDLE hnd);
int HalIsp_InitSwIfWdma(ISP_HAL_HANDLE hnd);
int HalIsp_DeinitSwIfWdma(ISP_HAL_HANDLE hnd);
int ISP_WdmaEnable(ISP_HAL_HANDLE hnd, IspDmaId_e id, MS_BOOL enable, MS_BOOL bForceRiuEn);
unsigned int ISP_VDOSInit(ISP_HAL_HANDLE hnd);
int ISP_RAW_Store_Mode(ISP_HAL_HANDLE hnd, IspDmaId_e eIspDmaId, ISP_DMA_POSITION_e eIspDmaPos, unsigned int nMode);
MS_BOOL HalIsp_IsFrameMode(ISP_HAL_HANDLE hnd);
int ISP_RAW_Fetch_Mode(ISP_HAL_HANDLE hnd, IspDmaId_e eIspDmaId, ISP_DMA_POSITION_e eIspDmaPos, unsigned int nMode);
int ISP_4Pixel_Data_Pak_AtMsb_To_Wdma(ISP_HAL_HANDLE hnd, IspDmaId_e eIspDmaId, MS_BOOL enable);
int ISP_Gamma16to12_Enable(ISP_HAL_HANDLE hnd, MS_BOOL enable);
int ISP_EnableISP_HDR(ISP_HAL_HANDLE hnd, MS_BOOL enable);
int ISP_StatisticsMloadMiuSel(ISP_HAL_HANDLE hnd, short unsigned int statistics_mload_miu_sel);
int ISP_Statistics1MiuSel(ISP_HAL_HANDLE hnd, short unsigned int statistics1_miu_sel);
int ISP_RDMAMiuSel(ISP_HAL_HANDLE hnd, IspDmaId_e id, short unsigned int rdma_miu_sel);
int ISP_RDMABaseAddrEx(ISP_HAL_HANDLE hnd, IspDmaId_e id, unsigned int addr, short unsigned int frame_index);
int ISP_RDMASetCurrentFrameIndex(ISP_HAL_HANDLE hnd, IspDmaId_e id, short unsigned int frame_index);
int ISP_RDMASetFrameIndexMode(ISP_HAL_HANDLE hnd, IspDmaId_e id, short unsigned int frame_index_mode);
int ISP_RDMAStartLineCntThreshold(ISP_HAL_HANDLE hnd, IspDmaId_e id, short unsigned int line_cnt_thres);
int ISP_RdmaVsyncFromLineOrExt(ISP_HAL_HANDLE hnd, IspDmaId_e id, short unsigned int ext_or_line_num);
int ISP_RdmaAutoTriggerModeSelect(ISP_HAL_HANDLE hnd, IspDmaId_e id, short unsigned int auto_trigger_mode_sel);
int ISP_WDMAMiuSel(ISP_HAL_HANDLE hnd, IspDmaId_e id, short unsigned int wdma_miu_sel);
int ISP_WDMABaseAddrEx(ISP_HAL_HANDLE hnd, IspDmaId_e id, unsigned int addr, short unsigned int frame_index);
int ISP_WDMASetCurrentFrameIndex(ISP_HAL_HANDLE hnd, IspDmaId_e id, short unsigned int frame_index);
int ISP_WDMASetFrameIndexMode(ISP_HAL_HANDLE hnd, IspDmaId_e id, short unsigned int frame_index_mode);
int ISP_WDMAStartLineCntThreshold(ISP_HAL_HANDLE hnd, IspDmaId_e id, short unsigned int line_cnt_thres);
int ISP_WdmaGenVsyncLineToRdma(ISP_HAL_HANDLE hnd, IspDmaId_e id, short unsigned int vsync_line);
int ISP_InputImageResolution(ISP_HAL_HANDLE hnd, ISP_PIPE_e isp_pipe, short unsigned int in_width, short unsigned int in_height);
int ISP_DNRPreHistDsSelect(ISP_HAL_HANDLE hnd, unsigned int dnr_engine, IspDNRPreHistDS_e ePreHistDSMode);
int ISP_DNRSetRdmaConfig(ISP_HAL_HANDLE hnd, unsigned int dnr_engine, short unsigned int u16Width, short unsigned int u16Height, Isp3DNRCompressLevel_e dnr_comp_level, IspDNRPreHistDS_e ePreHistDSMode, unsigned char u8ReqThrd, unsigned char u8ReqMax);
int ISP_DNRSetWdmaConfig(ISP_HAL_HANDLE hnd, unsigned int dnr_engine, short unsigned int u16Width, short unsigned int u16Height, Isp3DNRCompressLevel_e dnr_comp_level, IspDNRPreHistDS_e ePreHistDSMode, unsigned char u8ReqThrd, unsigned char u8ReqMax);
int ISP_DNRSetInputImageResolution(ISP_HAL_HANDLE hnd, unsigned int dnr_engine, short unsigned int u16Width, short unsigned int u16Height);
int ISP_DNRSetBayerFmt(ISP_HAL_HANDLE hnd, unsigned int dnr_engine, SEN_BAYER bayer);
int ISP_DNRSetHistoryFrameAddress(ISP_HAL_HANDLE hnd, unsigned int dnr_engine, unsigned int u32Buffer);
int ISP_DNRSetReferenceFrameAddress(ISP_HAL_HANDLE hnd, unsigned int dnr_engine, unsigned int *pRdmaBuf, unsigned int *pWdmaBuf, MS_BOOL bRingEn);
int ISP_DNREnable3DNR(ISP_HAL_HANDLE hnd, unsigned int dnr_engine, MS_BOOL enable);
int ISP_DNREnable2DNR(ISP_HAL_HANDLE hnd, unsigned int dnr_engine, MS_BOOL enable);
int ISP_DNRTrigger1stFrame(ISP_HAL_HANDLE hnd, unsigned int dnr_engine);
int ISP_DNREngineParallelMode(ISP_HAL_HANDLE hnd, MS_BOOL enable);
int ISP_DNREngineClockEnable(ISP_HAL_HANDLE hnd, unsigned int dnr_engine, MS_BOOL enable);
int ISP_DNREngineEnable(ISP_HAL_HANDLE hnd, unsigned int dnr_engine, MS_BOOL enable);
int ISP_DNREngineSWReset(ISP_HAL_HANDLE hnd, unsigned int dnr_engine, MS_BOOL reset);
int ISP_DNRReadIQNoiseEst(ISP_HAL_HANDLE hnd, unsigned int dnr_engine, short unsigned int *pdnr_iq_noise_est);
int ISP_HDRReadDynamicAlignEst(ISP_HAL_HANDLE hnd, unsigned int dnr_engine, short unsigned int *pdnr_iq_dynamic_est);
int ISP_DNRRdmaMiuSel(ISP_HAL_HANDLE hnd, unsigned int dnr_engine, short unsigned int dnr_rmda_miu_sel);
int ISP_DNRWdmaMiuSel(ISP_HAL_HANDLE hnd, unsigned int dnr_engine, short unsigned int dnr_wmda_miu_sel);
int ISP_DNRCompressBitDepth(ISP_HAL_HANDLE hnd, unsigned int dnr_engine, Isp3DNRCompressLevel_e dnr_comp_level, short unsigned int u16Width);
int ISP_DNRSetDMARingMode(ISP_HAL_HANDLE hnd, MS_BOOL enable);
int ISP_DNRDataArrangeMode(ISP_HAL_HANDLE hnd, IspDNRDataArrange_e eArrangeMode);
int ISP_DNRSetBlockWidth(ISP_HAL_HANDLE hnd, IspDNRBlockWidth_e eBlockWidth);
int ISP_DNRDramRowMode(ISP_HAL_HANDLE hnd, IspDNRDramRowMode_e eRowMode);
int ISP_DNRBlockHorizontalCnt(ISP_HAL_HANDLE hnd, short unsigned int u16BlockCnt);
inline int ISP_DNR_SelectPosition(ISP_HAL_HANDLE hnd, MS_BOOL bEnable, ISP_DNR_PATH_SEL eDnrSel);
unsigned int HalIsp_3DNR_CalRefBufSize(unsigned int nWidth, unsigned int nHeight, IspDNRDataArrange_e eDataMode, IspDNRBitDepth_e eBitDepth, IspDNRDramRowMode_e eRowNum, IspDNRBlockWidth_e eBlockWidth);
unsigned int HalIsp_3DNR_CalHistBufSize(unsigned int nWidth, unsigned int nHeight, IspDNRPreHistDS_e ePreHistDS);
int ISP_IMI_Enable(ISP_HAL_HANDLE hnd, MS_BOOL bEn);
int ISP_IMI_ReservedSize(void);
int ISP_ROTEngineEnable(ISP_HAL_HANDLE hnd, MS_BOOL enable);
int ISP_ROTEngineSWReset(ISP_HAL_HANDLE hnd, MS_BOOL reset);
int ISP_ROTRDMAEnable(ISP_HAL_HANDLE hnd, MS_BOOL enable);
int ISP_ROTSetRDMARingMode(ISP_HAL_HANDLE hnd, MS_BOOL enable, unsigned char u8BufNum);
int ISP_ROTBitDepth(ISP_HAL_HANDLE hnd, IspDNRBitDepth_e rot_bit_depth, short unsigned int u16Width);
MS_BOOL ISP_RotEngineIsEnable(IspRotationType_e eRotDirection);
int ISP_ROTDirection(ISP_HAL_HANDLE hnd, IspRotationType_e eRotDirection);
int ISP_ROTSetRDMABaseAddr(ISP_HAL_HANDLE hnd, unsigned int *pu32AddrBase, MS_BOOL bRingEn);
int ISP_ROTRdmaHBlanking(ISP_HAL_HANDLE hnd, short unsigned int u16HBlanking);
int ISP_ROTSetFramePeriod(ISP_HAL_HANDLE hnd, unsigned int frame_period_by_us, short unsigned int u16InWidth, short unsigned int u16InHeight);
int ISP_ROTSetInputImageResolution(ISP_HAL_HANDLE hnd, short unsigned int u16Width, short unsigned int u16Height);
int ISP_ROTGetInputImageResolution(ISP_HAL_HANDLE hnd, short unsigned int *u16Width, short unsigned int *u16Height);
int ISP_ROTRDMAMiuReqNum(ISP_HAL_HANDLE hnd, unsigned char u8ReqNum);
int ISP_ROTRDMAMiuReqCycle(ISP_HAL_HANDLE hnd, unsigned char u8ReqCycle);
short unsigned int ISP_ROTGetOutputLineCnt(ISP_HAL_HANDLE hnd);
int ISP_ROTDataArrangeMode(ISP_HAL_HANDLE hnd, IspDNRDataArrange_e eArrangeMode);
int ISP_ROTSetBlockWidth(ISP_HAL_HANDLE hnd, IspDNRBlockWidth_e eBlockWidth);
int ISP_ROTDramRowMode(ISP_HAL_HANDLE hnd, IspDNRDramRowMode_e eRowMode);
int ISP_MotionEnable(ISP_HAL_HANDLE hnd, MS_BOOL enable);
int ISP_MotionSetBaseAddr(ISP_HAL_HANDLE hnd, unsigned int *pu32WdmaAddrBase, unsigned int *pu32RdmaAddrBase, MS_BOOL bRingEn);
int ISP_MotionWdmaMiuReqNum(ISP_HAL_HANDLE hnd, unsigned char u8ReqNum);
int ISP_MotionWdmaMiuReqCycle(ISP_HAL_HANDLE hnd, unsigned char u8ReqCycle);
int ISP_MotionRdmaMiuReqNum(ISP_HAL_HANDLE hnd, unsigned char u8ReqNum);
int ISP_MotionRdmaMiuReqCycle(ISP_HAL_HANDLE hnd, unsigned char u8ReqCycle);
unsigned int ISP_MotionCalRefBufSize(unsigned int nWidth, unsigned int nHeight);
MS_BOOL ISP_NE_IsSupported(void);
unsigned int ISP_NE_CalRefBufSize(unsigned int nWidth, unsigned int nHeight);
int ISP_NE_Enable(ISP_HAL_HANDLE hnd, MS_BOOL enable);
void ISP_WDRSetWdrMloadBuffer(ISP_HAL_HANDLE hnd, unsigned int u32Buffer);
void ISP_WDRSetWdrGlobalSize(ISP_HAL_HANDLE hnd, short unsigned int u16Width, short unsigned int u16Height);
void ISP_WDRSetWdrLocalSize(ISP_HAL_HANDLE hnd, short unsigned int u16Width, short unsigned int u16Height);
void ISP_WDRSetWdrLocalSizeEX(ISP_HAL_HANDLE hnd, short unsigned int u16Width, short unsigned int u16Height, unsigned char u8BoxNum, unsigned char u8BoxToWinRatio);
int ISP_WDRReadDefogStatis(ISP_HAL_HANDLE hnd, short unsigned int *pdefog_statis);
int ISP_WDRMultipleFrameEnable(ISP_HAL_HANDLE hnd, MS_BOOL bEnable);
void ISP_SaveDebugValue(ISP_HAL_HANDLE hnd, short unsigned int value);
int HalIspWriteRegWithBankAddr(unsigned int u32BankAddr, short unsigned int u16Value);
short unsigned int HalIspReadRegWithBankAddr(unsigned int u32BankAddr);
unsigned int HalIspVif_GetHdrChOffset(void);
unsigned int HalIspVif_GetSensorMask(ISP_HAL_HANDLE hnd);
MS_BOOL HalIspVif_SensorMask(ISP_HAL_HANDLE hnd, unsigned int ch, MS_BOOL OnOff);
MS_BOOL HalIspGetInputMask(ISP_HAL_HANDLE hnd, unsigned int ch);
MS_BOOL HalIspInputMask(ISP_HAL_HANDLE hnd, unsigned int ch, MS_BOOL OnOff);
IspCmdqIf_t *HalIsp_ChangeCmdqIF(ISP_HAL_HANDLE *hnd, IspCmdqIf_t *pNew);
void HalIsp_ClrCmdqIrq(ISP_HAL_HANDLE hnd, unsigned int u32Event);
void HalIsp_MaskCmdqIrq(ISP_HAL_HANDLE hnd, unsigned int u32Event, MS_BOOL bEn);
void HalIsp_GetMaskCmdqIrq(ISP_HAL_HANDLE hnd, short unsigned int *pu16Mask0, short unsigned int *pu16Mask1);
void HalIsp_ForceCmdqIrq(ISP_HAL_HANDLE hnd, unsigned int u32Event, MS_BOOL bEn);
void HalIsp_PollCmdqIrq(ISP_HAL_HANDLE hnd, unsigned int u32Event, unsigned int u32PollTime);
unsigned int HalIsp_GetCmdqBuffSizePerFrame(void);
int ISP_GetIpCmdsqTrigBusId(ISP_HAL_HANDLE hnd, unsigned int u32Event);
int ISP_SetRdmaFenceID(ISP_HAL_HANDLE hnd, IspDmaId_e id, short unsigned int nFenceID);
short unsigned int ISP_GetRdmaFenceID(ISP_HAL_HANDLE hnd, IspDmaId_e id);
int ISP_SetDebugFenceID(ISP_HAL_HANDLE hnd, short unsigned int id, short unsigned int nFenceID);
short unsigned int ISP_GetDebugFenceID(ISP_HAL_HANDLE hnd, short unsigned int id);
int ISP_WaitIspInputLineCount(ISP_HAL_HANDLE hnd, short unsigned int nTargetX64);
int HalIsp_IsHwPost3DNR(void);
int HalIsp_HwStatisticsMemSize(void);
void HalIsp_HwStatisticsBuffAddrAssign(ISP_HAL_HANDLE hnd, void *pVirtAddr, unsigned int u32PhysAddr);
unsigned int HalIsp_HwStatisticsGetSizeAE(void);
unsigned int HalIsp_HwStatisticsGetSizeAWB(void);
unsigned int HalIsp_HwStatisticsGetSizeHisto(void);
unsigned int HalIsp_HwStatisticsGetSizeAF(void);
unsigned int HalIsp_HwStatisticsGetSizeRGBIR(void);
unsigned int HalIsp_HwStatisticsGetBuffInfoAE(ISP_HAL_HANDLE hnd, unsigned int nAeIndex);
unsigned int HalIsp_HwStatisticsGetBuffInfoAWB(ISP_HAL_HANDLE hnd, unsigned int nAwbIndex);
unsigned int HalIsp_HwStatisticsGetBuffInfoHisto(ISP_HAL_HANDLE hnd, unsigned int nHistoIndex);
unsigned int HalIsp_HwStatisticsGetBuffInfoAF(ISP_HAL_HANDLE hnd, unsigned int nAfIndex);
unsigned int HalIsp_HwStatisticsGetBuffInfoRGBIR(ISP_HAL_HANDLE hnd, unsigned int nRgbirIndex);
unsigned int HalIsp_HwStatisticsGetOffsetAE(unsigned int nAeIndex);
unsigned int HalIsp_HwStatisticsGetOffsetAWB(unsigned int nAwbIndex);
unsigned int HalIsp_HwStatisticsGetOffsetHisto(unsigned int nHistoIndex);
unsigned int HalIsp_HwStatisticsGetOffsetAF(unsigned int nAfIndex);
unsigned int HalIsp_HwStatisticsGetOffsetRGBIR(unsigned int nRgbirIndex);
int HalIsp_AWB_StatisticSrcConfig(ISP_HAL_HANDLE hnd, IspInOutAttr_t *ptIspInOutAttr, ISP_AWB_SOURCE_SELECT eAwbSrcSel, RECT_t *ptAwbCrop);
void HalIsp_3A_StatisticConfig(ISP_HAL_HANDLE hnd, IspInOutAttr_t *ptIspInOutAttr, RECT_t *ptAeCrop, RECT_t *ptAwbCrop, unsigned int *pu32HistoInWidth, unsigned int *pu32HistoInHeight, unsigned int *pu32AfInWidth, unsigned int *pu32AfInHeight);
unsigned char HalIsp_ReadDramId(void);
short unsigned int HalIsp_ReadResolutionId(void);
MS_BOOL HalIsp_CheckChipCapability(unsigned int u32Width, unsigned int u32Height);
MS_BOOL HalIsp_CheckHdrCapability(void);
MS_BOOL HalIsp_CheckRotationCapability(IspRotationType_e eRotDirection);
MS_BOOL HalIsp_CheckLineBufferCapability(unsigned int InWidth, unsigned int *nLimitWidth);
short unsigned int HalIsp_GetVpeCmdqFenceId(void);
unsigned char HalIsp_ROT_GetMiuReqNum(void);
void HalIsp_RDMA_GetMiuReqParam(unsigned char *pMiuReqThrd, unsigned char *pMiuReqMax);
void HalIsp_WDMA_GetMiuReqParam(short unsigned int nNode, short unsigned int nIsRingMode, short unsigned int nIsAutoMode, unsigned char *pMiuReqThrd, unsigned char *pMiuReqMax);
int HalIsp_Init(ISP_HAL_HANDLE *p_handle);
int HalIsp_Deinit(ISP_HAL_HANDLE hnd);
int HalIsp_ShowInfo(ISP_HAL_HANDLE hnd, char *sBuf, unsigned int nStrLen);
void ISP_HAL_Dump_Reg(short unsigned int BankNo);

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
#define AF1_REG_AF_IIRE1_A1_OFFSET               0x28
#define AF1_REG_AF_IIRE1_A2_MASK                 0x00FF
#define AF1_REG_AF_IIRE1_A2_OFFSET               0x2A
#define AF1_REG_AF_IIRE1_B0_MASK                 0x03FF
#define AF1_REG_AF_IIRE1_B0_OFFSET               0x22
#define AF1_REG_AF_IIRE1_B1_MASK                 0x07FF
#define AF1_REG_AF_IIRE1_B1_OFFSET               0x24
#define AF1_REG_AF_IIRE1_B2_MASK                 0x03FF
#define AF1_REG_AF_IIRE1_B2_OFFSET               0x26
#define AF1_REG_AF_IIRE1_EN_MASK                 0x0001
#define AF1_REG_AF_IIRE1_EN_OFFSET               0x20
#define AF1_REG_AF_IIRE2_A1_MASK                 0x00FF
#define AF1_REG_AF_IIRE2_A1_OFFSET               0x48
#define AF1_REG_AF_IIRE2_A2_MASK                 0x00FF
#define AF1_REG_AF_IIRE2_A2_OFFSET               0x4A
#define AF1_REG_AF_IIRE2_B0_MASK                 0x03FF
#define AF1_REG_AF_IIRE2_B0_OFFSET               0x42
#define AF1_REG_AF_IIRE2_B1_MASK                 0x07FF
#define AF1_REG_AF_IIRE2_B1_OFFSET               0x44
#define AF1_REG_AF_IIRE2_B2_MASK                 0x03FF
#define AF1_REG_AF_IIRE2_B2_OFFSET               0x46
#define AF1_REG_AF_IIRE2_EN_MASK                 0x0001
#define AF1_REG_AF_IIRE2_EN_OFFSET               0x40
#define AF1_REG_AF_IIRE3_A1_MASK                 0x00FF
#define AF1_REG_AF_IIRE3_A1_OFFSET               0x68
#define AF1_REG_AF_IIRE3_A2_MASK                 0x00FF
#define AF1_REG_AF_IIRE3_A2_OFFSET               0x6A
#define AF1_REG_AF_IIRE3_B0_MASK                 0x03FF
#define AF1_REG_AF_IIRE3_B0_OFFSET               0x62
#define AF1_REG_AF_IIRE3_B1_MASK                 0x07FF
#define AF1_REG_AF_IIRE3_B1_OFFSET               0x64
#define AF1_REG_AF_IIRE3_B2_MASK                 0x03FF
#define AF1_REG_AF_IIRE3_B2_OFFSET               0x66
#define AF1_REG_AF_IIRE3_EN_MASK                 0x0001
#define AF1_REG_AF_IIRE3_EN_OFFSET               0x60
#define AF1_REG_AF_IIRE4_A1_MASK                 0x00FF
#define AF1_REG_AF_IIRE4_A1_OFFSET               0x88
#define AF1_REG_AF_IIRE4_A2_MASK                 0x00FF
#define AF1_REG_AF_IIRE4_A2_OFFSET               0x8A
#define AF1_REG_AF_IIRE4_B0_MASK                 0x03FF
#define AF1_REG_AF_IIRE4_B0_OFFSET               0x82
#define AF1_REG_AF_IIRE4_B1_MASK                 0x07FF
#define AF1_REG_AF_IIRE4_B1_OFFSET               0x84
#define AF1_REG_AF_IIRE4_B2_MASK                 0x03FF
#define AF1_REG_AF_IIRE4_B2_OFFSET               0x86
#define AF1_REG_AF_IIRE4_EN_MASK                 0x0001
#define AF1_REG_AF_IIRE4_EN_OFFSET               0x80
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
#define AF_REG_AF_DMA_ADDR_1_MASK                0x07FF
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
#define AF_REG_IIR_SQUARE_ACC_EN_MASK            0x0100
#define AF_REG_IIR_SQUARE_ACC_EN_OFFSET          0x08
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
#define AF_REG_LOW_IIR_MEM_FRAME_CLR_MASK        0x0002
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
#define AF_REG_SOBEL_SQUARE_ACC_EN_MASK          0x0200
#define AF_REG_SOBEL_SQUARE_ACC_EN_OFFSET        0x08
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
#define DMA0_REG_ISP_WDMA_BASE0_1_MASK           0x07FF
#define DMA0_REG_ISP_WDMA_BASE0_1_OFFSET         0x12
#define DMA0_REG_ISP_WDMA_BASE0_MASK             0xFFFF
#define DMA0_REG_ISP_WDMA_BASE0_OFFSET           0x10
#define DMA0_REG_ISP_WDMA_BASE1_1_MASK           0x07FF
#define DMA0_REG_ISP_WDMA_BASE1_1_OFFSET         0x1E
#define DMA0_REG_ISP_WDMA_BASE1_MASK             0xFFFF
#define DMA0_REG_ISP_WDMA_BASE1_OFFSET           0x1C
#define DMA0_REG_ISP_WDMA_DUMMY_MASK             0xFFFF
#define DMA0_REG_ISP_WDMA_DUMMY_OFFSET           0x24
#define DMA0_REG_ISP_WDMA_EN_MASK                0x0001
#define DMA0_REG_ISP_WDMA_EN_OFFSET              0x00
#define DMA0_REG_ISP_WDMA_FIDX_MASK              0x0001
#define DMA0_REG_ISP_WDMA_FIDX_MD_MASK           0x0010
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
#define DMA0_REG_ISP_WDMA_WREQ_HPRI_MASK         0x0F80
#define DMA0_REG_ISP_WDMA_WREQ_HPRI_OFFSET       0x18
#define DMA0_REG_ISP_WDMA_WREQ_HPRI_SET_MASK     0x0080
#define DMA0_REG_ISP_WDMA_WREQ_HPRI_SET_OFFSET   0x00
#define DMA0_REG_ISP_WDMA_WREQ_MAX_MASK          0x00FF
#define DMA0_REG_ISP_WDMA_WREQ_MAX_OFFSET        0x1A
#define DMA0_REG_ISP_WDMA_WREQ_RST_MASK          0x8000
#define DMA0_REG_ISP_WDMA_WREQ_RST_OFFSET        0x00
#define DMA0_REG_ISP_WDMA_WREQ_THRD_MASK         0x007F
#define DMA0_REG_ISP_WDMA_WREQ_THRD_OFFSET       0x18
#define DMA0_REG_ROLL_WLCNT_TH_MASK              0x0300
#define DMA0_REG_ROLL_WLCNT_TH_OFFSET            0x06
#define DMA1_REG_FBD_IMGW_M1_MASK                0x0FFF
#define DMA1_REG_FBD_IMGW_M1_OFFSET              0x34
#define DMA1_REG_ISP_DMA_RING_BUF_EN_MASK        0x0004
#define DMA1_REG_ISP_DMA_RING_BUF_EN_OFFSET      0x00
#define DMA1_REG_ISP_DMA_RING_BUF_SZ_MASK        0x1FFF
#define DMA1_REG_ISP_DMA_RING_BUF_SZ_OFFSET      0x04
#define DMA1_REG_ISP_RDMA_AUTO_MASK              0x0010
#define DMA1_REG_ISP_RDMA_AUTO_OFFSET            0x00
#define DMA1_REG_ISP_RDMA_BASE0_1_MASK           0x07FF
#define DMA1_REG_ISP_RDMA_BASE0_1_OFFSET         0x12
#define DMA1_REG_ISP_RDMA_BASE0_MASK             0xFFFF
#define DMA1_REG_ISP_RDMA_BASE0_OFFSET           0x10
#define DMA1_REG_ISP_RDMA_BASE1_1_MASK           0x07FF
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
#define DMA420_REG_BASE_C_ADR0_1_MASK            0x0FFF
#define DMA420_REG_BASE_C_ADR0_1_OFFSET          0x4E
#define DMA420_REG_BASE_C_ADR0_MASK              0xFFFF
#define DMA420_REG_BASE_C_ADR0_OFFSET            0x4C
#define DMA420_REG_BASE_V_ADR0_1_MASK            0x0FFF
#define DMA420_REG_BASE_V_ADR0_1_OFFSET          0x52
#define DMA420_REG_BASE_V_ADR0_MASK              0xFFFF
#define DMA420_REG_BASE_V_ADR0_OFFSET            0x50
#define DMA420_REG_BASE_Y_ADR0_1_MASK            0x0FFF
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
#define DNR0_REG_DS_PREHIST_SEL_MASK             0x0006
#define DNR0_REG_DS_PREHIST_SEL_OFFSET           0x28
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
#define DNR3_REG_PRE_HIS_START_ADDR_1_MASK       0x07FF
#define DNR3_REG_PRE_HIS_START_ADDR_1_OFFSET     0xC2
#define DNR3_REG_PRE_HIS_START_ADDR_MASK         0xFFFF
#define DNR3_REG_PRE_HIS_START_ADDR_OFFSET       0xC0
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
#define ISP0_REG_ISP_SW_USED0_OFFSET             0xD0
#define ISP0_REG_ISP_SW_USED10_MASK              0xFFFF
#define ISP0_REG_ISP_SW_USED10_OFFSET            0xF4
#define ISP0_REG_ISP_SW_USED11_MASK              0xFFFF
#define ISP0_REG_ISP_SW_USED11_OFFSET            0xF6
#define ISP0_REG_ISP_SW_USED1_MASK               0xFFFF
#define ISP0_REG_ISP_SW_USED1_OFFSET             0xD2
#define ISP0_REG_ISP_SW_USED2_MASK               0xFFFF
#define ISP0_REG_ISP_SW_USED2_OFFSET             0xD4
#define ISP0_REG_ISP_SW_USED3_MASK               0xFFFF
#define ISP0_REG_ISP_SW_USED3_OFFSET             0xD6
#define ISP0_REG_ISP_SW_USED4_MASK               0xFFFF
#define ISP0_REG_ISP_SW_USED4_OFFSET             0xD8
#define ISP0_REG_ISP_SW_USED5_MASK               0xFFFF
#define ISP0_REG_ISP_SW_USED5_OFFSET             0xDA
#define ISP0_REG_ISP_SW_USED6_MASK               0xFFFF
#define ISP0_REG_ISP_SW_USED6_OFFSET             0xDC
#define ISP0_REG_ISP_SW_USED7_MASK               0xFFFF
#define ISP0_REG_ISP_SW_USED7_OFFSET             0xDE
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
#define ROT_REG_MIU_REQ_CYCLE_MASK               0x00FF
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
#define ROT_REG_MOT_RDMA_REQ_CYCLE_MASK          0x00FF
#define ROT_REG_MOT_RDMA_REQ_CYCLE_OFFSET        0x78
#define ROT_REG_MOT_RDMA_REQ_NUM_MASK            0x007F
#define ROT_REG_MOT_RDMA_REQ_NUM_OFFSET          0x76
#define ROT_REG_MOT_WDMA_REQ_CYCLE_MASK          0x00FF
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
#define ROT_REG_RDMA_HBLK_MASK                   0x0FFF
#define ROT_REG_RDMA_HBLK_OFFSET                 0x22
#define ROT_REG_RDMA_IDX_MD_MASK                 0x0030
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
#define STA_REG_AE_BLK_H_OFFSET_MASK             0x0FFF
#define STA_REG_AE_BLK_H_OFFSET_OFFSET           0x68
#define STA_REG_AE_BLKSIZE_X_M1_MASK             0x007F
#define STA_REG_AE_BLKSIZE_X_M1_OFFSET           0x60
#define STA_REG_AE_BLKSIZE_Y_M1_MASK             0x007F
#define STA_REG_AE_BLKSIZE_Y_M1_OFFSET           0x62
#define STA_REG_AE_BLK_V_OFFSET_MASK             0x0FFF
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
#define STA_REG_AE_STATIS_BASE_1_MASK            0x07FF
#define STA_REG_AE_STATIS_BASE_1_OFFSET          0x12
#define STA_REG_AE_STATIS_BASE_MASK              0xFFFF
#define STA_REG_AE_STATIS_BASE_OFFSET            0x10
#define STA_REG_AWB_BLK_H_OFFSET_MASK            0x0FFF
#define STA_REG_AWB_BLK_H_OFFSET_OFFSET          0x88
#define STA_REG_AWB_BLKNUM_X_M1_MASK             0x007F
#define STA_REG_AWB_BLKNUM_X_M1_OFFSET           0x84
#define STA_REG_AWB_BLKNUM_Y_M1_MASK             0x007F
#define STA_REG_AWB_BLKNUM_Y_M1_OFFSET           0x86
#define STA_REG_AWB_BLKSIZE_X_M1_MASK            0x03FF
#define STA_REG_AWB_BLKSIZE_X_M1_OFFSET          0x80
#define STA_REG_AWB_BLKSIZE_Y_M1_MASK            0x03FF
#define STA_REG_AWB_BLKSIZE_Y_M1_OFFSET          0x82
#define STA_REG_AWB_BLK_VALID_X_M1_MASK          0x03FF
#define STA_REG_AWB_BLK_VALID_X_M1_OFFSET        0x90
#define STA_REG_AWB_BLK_VALID_Y_M1_MASK          0x03FF
#define STA_REG_AWB_BLK_VALID_Y_M1_OFFSET        0x92
#define STA_REG_AWB_BLK_V_OFFSET_MASK            0x0FFF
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
#define STA_REG_AWB_STATIS_BASE_1_MASK           0x07FF
#define STA_REG_AWB_STATIS_BASE_1_OFFSET         0x16
#define STA_REG_AWB_STATIS_BASE_MASK             0xFFFF
#define STA_REG_AWB_STATIS_BASE_OFFSET           0x14
#define STA_REG_HISTO_ACC_SFT_MASK               0x000F
#define STA_REG_HISTO_ACC_SFT_OFFSET             0xFC
#define STA_REG_HISTO_BLK_H_OFFSET_MASK          0x0FFF
#define STA_REG_HISTO_BLK_H_OFFSET_OFFSET        0xCA
#define STA_REG_HISTO_BLKNUM_X_M1_MASK           0x007F
#define STA_REG_HISTO_BLKNUM_X_M1_OFFSET         0xC6
#define STA_REG_HISTO_BLKNUM_Y_M1_MASK           0x007F
#define STA_REG_HISTO_BLKNUM_Y_M1_OFFSET         0xC8
#define STA_REG_HISTO_BLKSIZE_X_M1_MASK          0x03FF
#define STA_REG_HISTO_BLKSIZE_X_M1_OFFSET        0xC2
#define STA_REG_HISTO_BLKSIZE_Y_M1_MASK          0x03FF
#define STA_REG_HISTO_BLKSIZE_Y_M1_OFFSET        0xC4
#define STA_REG_HISTO_BLK_V_OFFSET_MASK          0x0FFF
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
#define STA_REG_HISTO_STATIS_BASE_1_MASK         0x07FF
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
#define WDR1_REG_WDR_FIR_MIU_ADDR_1_MASK         0x07FF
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

u8 _RegBitShift(u16 nBitmask);

static ISP_AF_FILTER_ATTR stAfFilterAttrInit = {
    37, 0, 549, 235, 49, 0, 1023, 0, 1023, 19, 0, 531, 250, 59, 0, 1023, 0, 1023, 1, 37, 0, 549, 25, 28, 1, 32, 0,
    544, 169, 0, 1, 19, 0, 531, 201, 36, 1, 17, 0, 529, 219, 30,
};
static ISP_AF_FILTERSQ stAfFilterSqInit = {
    0, 1023, 1, 0, 0, 0, 0, 0,
    {6, 7, 7, 6, 6, 6, 7, 6, 6, 7, 6, 6},
    {0, 32, 288, 800, 1152, 1568, 2048, 3200, 3872, 0x11FF, 0x187F, 0x1C1F, 0x1FFF},
};
isp_handle_t *g_pIspHalHandler;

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

static volatile iNfinity6b0_reg_isp_dma0 *ISP_WDMABase(ISP_HAL_HANDLE hnd, IspDmaId_e id)
{
    u32 uVar1;

    switch(id)
    {
        case ISP_DMA_PIPE0:
        return *(volatile iNfinity6b0_reg_isp_dma0 **)((int)hnd + 0x84);
        case ISP_DMA_PIPE1:
        return *(volatile iNfinity6b0_reg_isp_dma0 **)((int)hnd + 0x88);
        case ISP_DMA_PIPE2:
        return *(volatile iNfinity6b0_reg_isp_dma0 **)((int)hnd + 0x8c);
        case ISP_DMA_PIPE3:
        case ISP_DMA_GENERAL:
        goto LAB_00022978;
        default:
        uVar1 = IspLogGetEn();
        if ((uVar1 & 1) == 0)
        {
            return NULL;
        }
        CamOsPrintf("ISP_WDMA %d does not exist.\n",id);
LAB_00022978:
        return NULL;
    }
}

static volatile iNfinity6b0_reg_isp_dma1 *ISP_RDMABase(ISP_HAL_HANDLE hnd, IspDmaId_e id)
{
    switch (id)
    {
    case ISP_DMA_PIPE0:
    case ISP_DMA_GENERAL:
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
    volatile iNfinity6b0_reg_isp_dma1 *dma = ISP_RDMABase(hnd, id);

    ISP_REG_WM(dma, DMA1_REG_ISP_RDMA_EN, enable);

    return 0;
}

int ISP_RDMAisEnable(ISP_HAL_HANDLE hnd, IspDmaId_e id)
{
    volatile iNfinity6b0_reg_isp_dma1 *dma = ISP_RDMABase(hnd, id);

    return dma->reg_isp_rdma_en;
}

int ISP_RDMAAuto(ISP_HAL_HANDLE hnd, IspDmaId_e id, MS_BOOL enable)
{
    volatile iNfinity6b0_reg_isp_dma1 *dma = ISP_RDMABase(hnd, id);

    ISP_REG_WM(dma, DMA1_REG_ISP_RDMA_AUTO, enable);

    return 0;
}

int ISP_RDMASwTrig(ISP_HAL_HANDLE hnd, IspDmaId_e id)
{
    volatile iNfinity6b0_reg_isp_dma1 *dma = ISP_RDMABase(hnd, id);

    ISP_REG_WM(dma, DMA1_REG_ISP_RDMA_TRIGGER, 1);

    return 0;
}

int ISP_RDMASetHighPri(ISP_HAL_HANDLE hnd, IspDmaId_e id, MS_BOOL enable)
{
    volatile iNfinity6b0_reg_isp_dma1 *dma = ISP_RDMABase(hnd, id);

    ISP_REG_WM(dma, DMA1_REG_ISP_RDMA_RREQ_HPRI_SET, enable);

    return 0;
}

int ISP_RDMAReqThd(ISP_HAL_HANDLE hnd, IspDmaId_e id, int thd)
{
    volatile iNfinity6b0_reg_isp_dma1 *dma = ISP_RDMABase(hnd, id);

    ISP_REG_WM(dma, DMA1_REG_ISP_RDMA_RREQ_THRD, (thd >= 0xFF) ? 0xFF : thd);

    return 0;
}

int ISP_RDMAReqHighPriThd(ISP_HAL_HANDLE hnd, IspDmaId_e id, int thd)
{
    volatile iNfinity6b0_reg_isp_dma1 *dma = ISP_RDMABase(hnd, id);

    ISP_REG_WM(dma, DMA1_REG_ISP_RDMA_RREQ_HPRI, (thd >= 0xFF) ? 0xFF : thd);

    return 0;
}

int ISP_RDMAReqBustNum(ISP_HAL_HANDLE hnd, IspDmaId_e id, int num)
{
    volatile iNfinity6b0_reg_isp_dma1 *dma = ISP_RDMABase(hnd, id);

    ISP_REG_WM(dma, DMA1_REG_ISP_RDMA_RREQ_MAX, (num >= 0xFF) ? 0xFF : num);

    return 0;
}

int ISP_RDMAReqBlank(ISP_HAL_HANDLE hnd, IspDmaId_e id, int blank)
{
    volatile iNfinity6b0_reg_isp_dma1 *dma = ISP_RDMABase(hnd, id);

    ISP_REG_WM(dma, DMA1_REG_ISP_RDMA_TG_HBLK, (blank >= 0x3F) ? 0x3F : blank);

    return 0;
}

int ISP_RDMABaseAddr(ISP_HAL_HANDLE hnd, IspDmaId_e id, unsigned int addr)
{
    volatile iNfinity6b0_reg_isp_dma1 *dma = ISP_RDMABase(hnd, id);
    u32 nAddr = addr >> 4;

    if (nAddr != (nAddr > 0x7ffffff ? 0x7ffffff : nAddr))
        return -1;

    ISP_REG_WM(dma, DMA1_REG_ISP_RDMA_BASE0, nAddr & 0xFFFF);
    ISP_REG_WM(dma, DMA1_REG_ISP_RDMA_BASE0_1, nAddr >> 16);

    return 0;
}

MS_BOOL ISP_RDMAisBusy(ISP_HAL_HANDLE hnd, IspDmaId_e id)
{
    volatile iNfinity6b0_reg_isp_dma1 *dma = ISP_RDMABase(hnd, id);

    return dma->reg_isp_rdma_eof_read;
}

int ISP_RDMAReset(ISP_HAL_HANDLE hnd, IspDmaId_e id)
{
    volatile iNfinity6b0_reg_isp_dma1 *dma = ISP_RDMABase(hnd, id);

    ISP_REG_WM(dma, DMA1_REG_ISP_RDMA_RREQ_RST, 1);

    ISP_REG_WM(ISP_HND(hnd)->isp0_cfg, ISP0_REG_ISP_SW_RDMA_RSTZ, 0);

    ISP_REG_WM(dma, DMA1_REG_ISP_RDMA_RREQ_RST, 0);

    ISP_REG_WM(ISP_HND(hnd)->isp0_cfg, ISP0_REG_ISP_SW_RDMA_RSTZ, 1);

    return 0;
}

int ISP_RDMADataPrecision(ISP_HAL_HANDLE hnd, IspDmaId_e id, ISP_DATAPRECISION prec)
{
    volatile iNfinity6b0_reg_isp_dma1 *dma = ISP_RDMABase(hnd, id);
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

int ISP_RDMASetPitch(ISP_HAL_HANDLE hnd, IspDmaId_e id, int width, int height, ISP_DATAPRECISION prec, unsigned int u32Pitch, short unsigned int u16StartX)
{
    volatile iNfinity6b0_reg_isp_dma1 *pVirtBase;
    int iVar1;
    int iVar2;
    ISP_DATAPRECISION prec_00;

    pVirtBase = ISP_RDMABase(hnd,id);
    switch(prec)
    {
        case ISP_DATAPRECISION_8:
        iVar2 = 1;
        prec_00 = ISP_DATAPRECISION_8;
        break;
        case ISP_DATAPRECISION_10:
        iVar2 = 1;
        prec_00 = ISP_DATAPRECISION_10;
        break;
        case ISP_DATAPRECISION_16:
        iVar2 = 1;
        prec_00 = ISP_DATAPRECISION_16;
        break;
        case ISP_DATAPRECISION_12:
        iVar2 = 1;
        prec_00 = ISP_DATAPRECISION_12;
        break;
        default:
        return -1;
        case ISP_DATAPRECISION_FBC_12:
        iVar2 = 8;
        prec_00 = ISP_DATAPRECISION_FBC_12;
    }
    ISP_RegWM(pVirtBase,2,(u16)((u32Pitch << 0xc) >> 0x10),0x1fff);
    ISP_RDMADataPrecision(hnd,id,prec_00);
    iVar1 = ((int)(width + iVar2 + -1) / (int)(iVar2));
    ISP_RegWM(pVirtBase,8,(short)iVar1 - 1,0x1fff);
    ISP_RegWM(pVirtBase,10,(short)height - 1,0x1fff);
    iVar2 = ((int)((u32)u16StartX) / (int)(iVar2));
    ISP_RegWM(pVirtBase,0xc,(u16)iVar2,0x3f);
    return 0;
}

int ISP_WDMAisEnable(ISP_HAL_HANDLE hnd, IspDmaId_e id)
{
    volatile iNfinity6b0_reg_isp_dma0 *dma = ISP_WDMABase(hnd, id);

    return dma->reg_isp_wdma_en;
}

int ISP_WDMAAuto(ISP_HAL_HANDLE hnd, IspDmaId_e id, MS_BOOL enable)
{
    volatile iNfinity6b0_reg_isp_dma0 *dma = ISP_WDMABase(hnd, id);

    ISP_REG_WM(dma, DMA0_REG_ISP_WDMA_AUTO, enable);

    return 0;
}

int ISP_WDMAisAuto(ISP_HAL_HANDLE hnd, IspDmaId_e id)
{
    volatile iNfinity6b0_reg_isp_dma0 *dma = ISP_WDMABase(hnd, id);

    return dma->reg_isp_wdma_auto;
}

int ISP_WDMASwTrig(ISP_HAL_HANDLE hnd, IspDmaId_e id)
{
    volatile iNfinity6b0_reg_isp_dma0 *dma = ISP_WDMABase(hnd, id);

    ISP_REG_WM(dma, DMA0_REG_ISP_WDMA_TRIGGER_MODE, 1);
    ISP_REG_WM(dma, DMA0_REG_ISP_WDMA_TRIGGER, 1);

    return 0;
}

int ISP_WDMASetHighPri(ISP_HAL_HANDLE hnd, IspDmaId_e id, MS_BOOL enable)
{
    volatile iNfinity6b0_reg_isp_dma0 *dma = ISP_WDMABase(hnd, id);

    ISP_REG_WM(dma, DMA0_REG_ISP_WDMA_WREQ_HPRI_SET, enable);

    return 0;
}

int ISP_WDMAReqThd(ISP_HAL_HANDLE hnd, IspDmaId_e id, int thd)
{
    volatile iNfinity6b0_reg_isp_dma0 *pVirtBase;

    pVirtBase = ISP_WDMABase(hnd,id);
    if (0x7e < thd)
    {
        thd = 0x7f;
    }
    ISP_RegWM(pVirtBase,0x18,(u16)thd,0x7f);
    return 0;
}

int ISP_WDMAReqHighPriThd(ISP_HAL_HANDLE hnd, IspDmaId_e id, int thd)
{
    volatile iNfinity6b0_reg_isp_dma0 *pVirtBase;

    pVirtBase = ISP_WDMABase(hnd,id);
    if (0x1e < thd)
    {
        thd = 0x1f;
    }
    ISP_RegWM(pVirtBase,0x18,(u16)thd,0xf80);
    return 0;
}

int ISP_WDMAReqBustNum(ISP_HAL_HANDLE hnd, IspDmaId_e id, int num)
{
    volatile iNfinity6b0_reg_isp_dma0 *dma = ISP_WDMABase(hnd, id);

    ISP_REG_WM(dma, DMA0_REG_ISP_WDMA_WREQ_MAX, (num >= 0xFF) ? 0xFF : num);

    return 0;
}

int ISP_WDMAAutoAlign(ISP_HAL_HANDLE hnd, IspDmaId_e id, MS_BOOL enable)
{
    volatile iNfinity6b0_reg_isp_dma0 *dma = ISP_WDMABase(hnd, id);

    ISP_REG_WM(dma, DMA0_REG_ISP_WDMA_ALIGN_EN, enable);

    return 0;
}

int ISP_WDMACheckLBFull(ISP_HAL_HANDLE hnd, IspDmaId_e id, MS_BOOL *full)
{
    volatile iNfinity6b0_reg_isp_dma0 *dma = ISP_WDMABase(hnd, id);

    *full = dma->reg_isp_wdma_lb_full_read;

    return 0;
}

int ISP_WDMAStatusClear(ISP_HAL_HANDLE hnd, IspDmaId_e id)
{
    volatile iNfinity6b0_reg_isp_dma0 *dma = ISP_WDMABase(hnd, id);

    ISP_REG_WM(dma, DMA0_REG_ISP_WDMA_STATUS_CLR, 1);

    return 0;
}

int ISP_WDMABaseAddr(ISP_HAL_HANDLE hnd, IspDmaId_e id, unsigned int addr)
{
    volatile iNfinity6b0_reg_isp_dma0 *dma = ISP_WDMABase(hnd, id);
    u32 nAddr = addr >> 4;

    if (nAddr != (nAddr > 0x7ffffff ? 0x7ffffff : nAddr))
        return -1;

    ISP_REG_WM(dma, DMA0_REG_ISP_WDMA_BASE0, nAddr & 0xFFFF);
    ISP_REG_WM(dma, DMA0_REG_ISP_WDMA_BASE0_1, nAddr >> 16);

    return 0;
}

MS_BOOL ISP_WDMAisBusy(ISP_HAL_HANDLE hnd, IspDmaId_e id)
{
    volatile iNfinity6b0_reg_isp_dma0 *dma = ISP_WDMABase(hnd, id);

    return dma->reg_isp_wdma_eof_read;
}

int ISP_WDMADataPrecision(ISP_HAL_HANDLE hnd, IspDmaId_e id, ISP_DATAPRECISION prec)
{
    volatile iNfinity6b0_reg_isp_dma0 *pVirtBase;
    u16 nVal;

    pVirtBase = ISP_WDMABase(hnd,id);
    switch(prec)
    {
        case ISP_DATAPRECISION_8:
        nVal = 0;
        break;
        case ISP_DATAPRECISION_10:
        nVal = 1;
        break;
        case ISP_DATAPRECISION_16:
        nVal = 2;
        break;
        case ISP_DATAPRECISION_12:
        nVal = 3;
        break;
        case ISP_DATAPRECISION_1T4P_8:
        case ISP_DATAPRECISION_1T4P_8_EXT:
        nVal = 4;
        break;
        case ISP_DATAPRECISION_1T4P_10:
        nVal = 5;
        break;
        case ISP_DATAPRECISION_1T4P_16:
        case ISP_DATAPRECISION_FBC_12:
        nVal = 6;
        break;
        case ISP_DATAPRECISION_1T4P_12:
        nVal = 7;
        break;
        default:
        return -1;
    }
    ISP_RegWM(pVirtBase,0,nVal,0xf00);
    return 0;
}

int ISP_DMARingBufferEnable(ISP_HAL_HANDLE hnd, IspDmaId_e id, MS_BOOL enable)
{
    volatile iNfinity6b0_reg_isp_dma1 *dma = ISP_RDMABase(hnd, id);

    ISP_REG_WM(dma, DMA1_REG_ISP_DMA_RING_BUF_EN, enable);

    return 0;
}

int ISP_DMARingBufferIsEnable(ISP_HAL_HANDLE hnd, IspDmaId_e id)
{
    volatile iNfinity6b0_reg_isp_dma1 *dma = ISP_RDMABase(hnd, id);

    return dma->reg_isp_dma_ring_buf_en;
}

int ISP_DMASetRingBufferSize(ISP_HAL_HANDLE hnd, IspDmaId_e id, int size)
{
    volatile iNfinity6b0_reg_isp_dma1 *dma = ISP_RDMABase(hnd, id);

    ISP_REG_WM(dma, DMA1_REG_ISP_DMA_RING_BUF_SZ, (size >= 0x1FFF) ? 0x1FFF : size);

    return 0;
}

int ISP_WDMASetPitch(ISP_HAL_HANDLE hnd, IspDmaId_e id, int width, int height, ISP_DATAPRECISION pitch)
{
    volatile iNfinity6b0_reg_isp_dma0 *pVirtBase;
    u16 nVal;
    int iVar1;
    u32 uVar2;
    ISP_DATAPRECISION b;
    ISP_DATAPRECISION prec;

    pVirtBase = ISP_WDMABase(hnd,id);
    if (id != ISP_DMA_PIPE2)
    {
        switch (pitch)
        {
            case ISP_DATAPRECISION_8:
                b = ISP_DATAPRECISION_10;
                iVar1 = (width + 0xf) * 8;
                if (iVar1 < 0)
                    iVar1 = iVar1 + 0x7f;
                uVar2 = iVar1 >> 7;
                if (0xffe < uVar2)
                    uVar2 = 0xfff;
                nVal = uVar2;
                prec = ISP_DATAPRECISION_8;
                break;
            case ISP_DATAPRECISION_10:
                iVar1 = width * 10;
                if (iVar1 < 0)
                    iVar1 = iVar1 + 0x7f;
                b = ISP_DATAPRECISION_10;
                uVar2 = iVar1 >> 7;
                if (0xffe < uVar2)
                    uVar2 = 0xfff;
                nVal = uVar2;
                prec = b;
                break;
            case ISP_DATAPRECISION_16:
                b = ISP_DATAPRECISION_10;
                iVar1 = (width + 7) * 0x10;
                if (iVar1 < 0)
                    iVar1 = iVar1 + 0x7f;
                uVar2 = iVar1 >> 7;
                if (0xffe < uVar2)
                    uVar2 = 0xfff;
                nVal = uVar2;
                prec = ISP_DATAPRECISION_16;
                break;
            case ISP_DATAPRECISION_12:
                iVar1 = width * 0xc;
                if (iVar1 < 0)
                    iVar1 = iVar1 + 0x7f;
                b = ISP_DATAPRECISION_10;
                uVar2 = iVar1 >> 7;
                if (0xffe < uVar2)
                    uVar2 = 0xfff;
                nVal = uVar2;
                prec = ISP_DATAPRECISION_12;
                break;
            case ISP_DATAPRECISION_1T4P_8:
                iVar1 = width + 0xf;
                if (iVar1 < 0)
                    iVar1 = width + 0x1e;
                b = ISP_DATAPRECISION_1T4P_8;
                uVar2 = iVar1 >> 4;
                if (0xffe < uVar2)
                    uVar2 = 0xfff;
                nVal = uVar2;
                prec = b;
                break;
            case ISP_DATAPRECISION_1T4P_10:
                iVar1 = width + 0x3f;
                if (iVar1 < 0)
                    iVar1 = width + 0x7e;
                b = ISP_DATAPRECISION_1T4P_8;
                uVar2 = (iVar1 >> 6) * 5;
                if (0xffe < uVar2)
                    uVar2 = 0xfff;
                nVal = uVar2;
                prec = ISP_DATAPRECISION_1T4P_10;
                break;
            case ISP_DATAPRECISION_1T4P_16:
                iVar1 = width + 7;
                if (iVar1 < 0)
                    iVar1 = width + 0xe;
                b = ISP_DATAPRECISION_1T4P_8;
                uVar2 = iVar1 >> 3;
                if (0xffe < uVar2)
                    uVar2 = 0xfff;
                nVal = uVar2;
                prec = ISP_DATAPRECISION_1T4P_16;
                break;
            case ISP_DATAPRECISION_1T4P_12:
                iVar1 = width + 0x1f;
                if (iVar1 < 0)
                    iVar1 = width + 0x3e;
                b = ISP_DATAPRECISION_1T4P_8;
                uVar2 = (iVar1 >> 5) * 3;
                if (0xffe < uVar2)
                    uVar2 = 0xfff;
                nVal = uVar2;
                prec = ISP_DATAPRECISION_1T4P_12;
                break;
            case ISP_DATAPRECISION_1T4P_8_EXT:
                goto LAB_00022f64;
            case ISP_DATAPRECISION_FBC_12:
                iVar1 = width + 0xf;
                if (iVar1 < 0)
                    iVar1 = width + 0x1e;
                b = ISP_DATAPRECISION_1T4P_8_EXT;
                uVar2 = iVar1 >> 4;
                if (0xffe < uVar2)
                    uVar2 = 0xfff;
                nVal = uVar2;
                prec = ISP_DATAPRECISION_FBC_12;
                break;
            default:
                return -1;
        }
    }
    else
    {
    LAB_00022f64:
        iVar1 = width + 2;
        if (iVar1 < 0)
            iVar1 = width + 5;
        uVar2 = iVar1 >> 2;
        if (0xffe < uVar2)
            uVar2 = 0xfff;
        b = ISP_DATAPRECISION_10;
        nVal = uVar2;
        prec = ISP_DATAPRECISION_1T4P_8;
    }
    ISP_RegWM(pVirtBase,2,nVal,0x1fff);
    ISP_WDMADataPrecision(hnd,id,prec);
    iVar1 = ((int)(width + b + -1) / (int)(b));
    ISP_RegWM(pVirtBase,8,(short)iVar1 - 1,0xffff);
    ISP_RegWM(pVirtBase,10,(short)height - 1,0x1fff);
    ISP_RegWM(pVirtBase,10,1,0x8000);
    return 0;
}

int ISP_WdmaReset(ISP_HAL_HANDLE hnd, IspDmaId_e id)
{
    volatile iNfinity6b0_reg_isp_dma0 *pVirtBase;

    pVirtBase = ISP_WDMABase(hnd,id);
    ISP_RegWM(pVirtBase,0,1,0x8000);
    ISP_RegWM(*(void **)hnd,0x12,0,8);
    ISP_RegWM(pVirtBase,0,0,0x8000);
    ISP_RegWM(*(void **)hnd,0x12,1,8);
    return 0;
}

int ISP_WDMASetLineCnt(ISP_HAL_HANDLE hnd, IspDmaId_e id, unsigned int iline_cnt)
{
    volatile iNfinity6b0_reg_isp_dma0 *dma = ISP_WDMABase(hnd, id);

    ISP_REG_WM(dma, DMA0_REG_ISP_WDMA_IRQLINEX, (iline_cnt >= 0x1FFF) ? 0x1FFF : iline_cnt);

    return 0;
}

int ISP_WDMASetLineCnt2(ISP_HAL_HANDLE hnd, IspDmaId_e id, unsigned int iline_cnt)
{
    volatile iNfinity6b0_reg_isp_dma0 *dma = ISP_WDMABase(hnd, id);

    ISP_REG_WM(dma, DMA0_REG_ISP_WDMA_IRQLINEX2, (iline_cnt >= 0x1FFF) ? 0x1FFF : iline_cnt);

    return 0;
}

int ISP_DmaCompressEnable(ISP_HAL_HANDLE hnd, MS_BOOL enable)
{
    ISP_RegWM(*(void **)((int)hnd + 0x90),0,(u16)enable,1);
    return 0;
}

int ISP_DmaFbcEnable(ISP_HAL_HANDLE hnd, IspDmaId_e id, MS_BOOL enable)
{
    void *pVirtBase;
    u16 nMask;

    switch(id)
    {
        case ISP_DMA_PIPE0:
        pVirtBase = *(void **)((int)hnd + 0x90);
        nMask = 0x10;
        break;
        case ISP_DMA_PIPE1:
        pVirtBase = *(void **)((int)hnd + 0x90);
        nMask = 0x20;
        break;
        case ISP_DMA_PIPE2:
        pVirtBase = *(void **)((int)hnd + 0x90);
        nMask = 0x40;
        break;
        case ISP_DMA_PIPE3:
        pVirtBase = *(void **)((int)hnd + 0x90);
        nMask = 0x80;
        break;
        default:
        return -1;
    }
    ISP_RegWM(pVirtBase,0,(u16)enable,nMask);
    return 0;
}

int ISP_DmaFbdEnable(ISP_HAL_HANDLE hnd, IspDmaId_e id, MS_BOOL enable)
{
    switch (id)
    {
    case ISP_DMA_PIPE0:
        ISP_RegWM(*(void **)((int)hnd + 0x90), 0, enable, 0x100);
        break;
    case ISP_DMA_PIPE1:
        ISP_RegWM(*(void **)((int)hnd + 0x90), 0, enable, 0x200);
        break;
    default:
        return -1;
    }

    return 0;
}

int ISP_WdmaFifoConfig(ISP_HAL_HANDLE hnd, MS_BOOL bHdrRtMode)
{
    void *pVirtBase;
    u16 nVal;

    if (bHdrRtMode != 0)
    {
        ISP_RegWM(*(void **)((int)hnd + 0x90),0xc,0,3);
        ISP_RegWM(*(void **)((int)hnd + 0x90),0xc,2,0xc);
        ISP_RegWM(*(void **)((int)hnd + 0x90),0xc,1,0x30);
        ISP_RegWM(*(void **)((int)hnd + 0x90),0xc,3,0xc0);
        ISP_RegWM(*(void **)((int)hnd + 0x90),0xc,0,0x300);
        ISP_RegWM(*(void **)((int)hnd + 0x90),0xc,1,0xc00);
        ISP_RegWM(*(void **)((int)hnd + 0x90),0xc,0,0x3000);
        pVirtBase = *(void **)((int)hnd + 0x90);
        nVal = 3;
    }
    else
    {
        ISP_RegWM(*(void **)((int)hnd + 0x90),0xc,0,3);
        ISP_RegWM(*(void **)((int)hnd + 0x90),0xc,1,0xc);
        ISP_RegWM(*(void **)((int)hnd + 0x90),0xc,2,0x30);
        ISP_RegWM(*(void **)((int)hnd + 0x90),0xc,3,0xc0);
        ISP_RegWM(*(void **)((int)hnd + 0x90),0xc,0,0x300);
        ISP_RegWM(*(void **)((int)hnd + 0x90),0xc,0,0xc00);
        ISP_RegWM(*(void **)((int)hnd + 0x90),0xc,0,0x3000);
        pVirtBase = *(void **)((int)hnd + 0x90);
        nVal = 0;
    }
    ISP_RegWM(pVirtBase,0xc,nVal,0xc000);
    return 0;
}

int ISP_DmaFbcVsyncSelection(ISP_HAL_HANDLE hnd, IspWdmaFbcVsyncSelection eSelection)
{
    void *pVirtBase;
    u16 nVal;

    switch(eSelection)
    {
        case E_ISP_FBC_VSYNC_PIPE0:
        pVirtBase = *(void **)((int)hnd + 0x90);
        nVal = 0;
        break;
        case E_ISP_FBC_VSYNC_PIPE1:
        pVirtBase = *(void **)((int)hnd + 0x90);
        nVal = 1;
        break;
        case E_ISP_FBC_VSYNC_PIPE2:
        pVirtBase = *(void **)((int)hnd + 0x90);
        nVal = 2;
        break;
        case E_ISP_FBC_VSYNC_RIU_CTRL:
        pVirtBase = *(void **)((int)hnd + 0x90);
        nVal = 3;
        break;
        default:
        return -1;
    }
    ISP_RegWM(pVirtBase,0xe,nVal,0x30);
    return 0;
}

int ISP_DmaFbdFrameWidth(ISP_HAL_HANDLE hnd, IspDmaId_e id, int width)
{
    volatile iNfinity6b0_reg_isp_dma1 *pVirtBase;
    int iVar1;

    pVirtBase = ISP_RDMABase(hnd,id);
    iVar1 = width + -1;
    if (0xffe < iVar1)
    {
        iVar1 = 0xfff;
    }
    ISP_RegWM(pVirtBase,0x34,(u16)iVar1,0xfff);
    return 0;
}

unsigned int ISP_ExtWdmaGetId(void)
{
    return 2;
}

int ISP_IsExtWdam420(void)
{
    return 0;
}

int ISP_IsExtWdam2(void)
{
    return 1;
}

MS_BOOL HalIsp_IsExtWdamEnable(ISP_HAL_HANDLE hnd)
{
    return (u8)*(volatile u32 *)*(u32 **)((int)hnd + 0x8c) & 1;
}

short unsigned int HalIsp_ExtWdmaGetLineCnt(ISP_HAL_HANDLE hnd)
{
    return 0;
}

int HalIsp_ExtWdmaEnable(ISP_HAL_HANDLE hnd, MS_BOOL bEnable, MS_BOOL bForceRiuEn)
{
    u32 uVar1;

    if (bForceRiuEn != 0)
    {
        uVar1 = *(volatile u32 *)*(u32 **)((int)hnd + 0x8c) & 0xfffffffe;
        if (bEnable != 0)
            uVar1 = uVar1 | 1;
        *(volatile u32 *)*(u32 **)((int)hnd + 0x8c) = uVar1;
    }
    else
        ISP_WdmaEnable(hnd,ISP_DMA_PIPE2,bEnable,0);
    return 0;
}

inline int HalIsp_ExtWdmaSetBaseAddr(ISP_HAL_HANDLE hnd, ISP_EXT_WDMA_ATTR tIspExtWdmaAttr)
{
    ISP_WDMABaseAddr(hnd,ISP_DMA_PIPE2,tIspExtWdmaAttr.nExtWdmaMiuAddr[0]);
    return 0;
}

int HalIsp_ExtWdmaGetBaseAddr(ISP_HAL_HANDLE hnd, unsigned int *u32AddrY, unsigned int *u32AddrC, unsigned int *u32AddrV)
{
    return 0;
}

inline int HalIsp_ExtWdmaSetSize(ISP_HAL_HANDLE hnd, ISP_EXT_WDMA_ATTR tIspExtWdmaAttr)
{
    ISP_WDMASetPitch(hnd,ISP_DMA_PIPE2,tIspExtWdmaAttr.width,tIspExtWdmaAttr.height, ISP_DATAPRECISION_1T4P_8_EXT);
    return 0;
}

int HalIsp_ExtWdmaActConfig(ISP_HAL_HANDLE hnd, ISP_EXT_WDMA_ATTR tIspExtWdmaAttr)
{
    if (tIspExtWdmaAttr.u16DmaEn)
    {
        HalIsp_ExtWdmaEnable(hnd,0,0);
        ISP_RAW_Store_Mode(hnd,ISP_DMA_PIPE2,ISP_DMA_POSITION_HEAD,1);
        ISP_WDMAAuto(hnd,ISP_DMA_PIPE2,1);
        HalIsp_ExtWdmaSetBaseAddr(hnd,tIspExtWdmaAttr);
        HalIsp_ExtWdmaSetSize(hnd,tIspExtWdmaAttr);
    }
    HalIsp_ExtWdmaEnable(hnd,tIspExtWdmaAttr.u16DmaEn ? 1 : 0,0);

    return 0;
}

int ISP_SetISPCrop(ISP_HAL_HANDLE hnd, ISP_PIPE_e isp_pipe, ISP_CROP_WIN win)
{
    return 0;
}

int ISP_GetISPCrop(ISP_HAL_HANDLE hnd, ISP_PIPE_e isp_pipe, ISP_CROP_WIN *win)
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

int ISP_ConfigIspPipeSrcMux(ISP_HAL_HANDLE hnd)
{
    return 0;
}

int ISP_ISPMasterEnable(ISP_HAL_HANDLE hnd, MS_BOOL enable)
{
    return 0;
}

int ISP_SenClkPol(ISP_HAL_HANDLE hnd, CLK_POL pol)
{
    return 0;
}

int ISP_SenPCLKDelay(ISP_HAL_HANDLE hnd, int delay)
{
    return 0;
}

int ISP_SenDataType(ISP_HAL_HANDLE hnd, ISP_PIPE_e isp_pipe, SEN_DATATYPE type)
{
    u16 nRgb = 0, nYc = 0;

    if (type == SEN_DATATYPE_YUV)
        nYc = 1;
    else if (type == SEN_DATATYPE_BAYER)
        nRgb = 1;
    ISP_REG_WM(ISP_HND(hnd)->isp0_cfg, ISP0_REG_ISP_SENSOR_RGB_IN, nRgb);
    ISP_REG_WM(ISP_HND(hnd)->isp0_cfg, ISP0_REG_ISP_SENSOR_YC16BIT, nYc);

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
    isp_handle_t *handle = (isp_handle_t *)hnd;
    int nVal = fmt & 3;

    if (eIspDmaId == ISP_DMA_PIPE0)
        ISP_RegWM((void *)handle->isp0_cfg, 0x24, nVal, 0x300);
    else if (eIspDmaId == ISP_DMA_PIPE1)
        ISP_RegWM((void *)handle->isp0_cfg, 0x24, nVal, 0x3000);
    else if (eIspDmaId == ISP_DMA_PIPE2)
        ISP_RegWM((void *)handle->isp0_cfg, 0x26, nVal, 0x300);

    return 0;
}

int ISP_GetSenDataPrecision(ISP_HAL_HANDLE hnd, IspDmaId_e eIspDmaId, ISP_DATAPRECISION *fmt)
{
    int iVar1;
    u32 uVar2;

    if (eIspDmaId != ISP_DMA_PIPE1)
    {
        if (eIspDmaId != ISP_DMA_PIPE0)
        {
            if (eIspDmaId != ISP_DMA_PIPE2)
                return 0;
            iVar1 = *(volatile int *)(*(int *)hnd + 0x4c);
        }
        else
            iVar1 = *(volatile int *)(*(int *)hnd + 0x48);
        uVar2 = iVar1 << 0x16;
    }
    else
        uVar2 = *(volatile int *)(*(int *)hnd + 0x48) << 0x12;
    *fmt = uVar2 >> 0x1e;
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
    if (order == SEN_YCODR_CY)
    {
        ISP_RegWM(*(void **)hnd,0x28,(u16)order,2);
        return 0;
    }
    if (order != SEN_YCODR_YC)
        return -1;
    ISP_RegWM(*(void **)hnd,0x28,(u16)order,2);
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

int ISP_GetSensorBus(ISP_HAL_HANDLE hnd, SIF_BUS *type)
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
    ISP_RegWM(*(void **)hnd,0x2c,(u16)enable,1);
    return 0;
}

int ISP_IQEnable(ISP_HAL_HANDLE hnd, ISP_IQ_BLK blk, unsigned char enable)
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

int ISP_ClearAEAWBStats(ISP_HAL_HANDLE hnd)
{
    return 0;
}

int ISP_EnableISP(ISP_HAL_HANDLE hnd, ISP_PIPE_e isp_pipe, MS_BOOL enable)
{
    u16 nOffset;

    if (isp_pipe == ISP_PIPE_0)
    {
        nOffset = 0;
    }
    else
    {
        if (isp_pipe != ISP_PIPE_1)
        {
            return -1;
        }
        nOffset = 2;
    }
    ISP_RegWM(*(void **)hnd,nOffset,(u16)enable,1);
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
    default:
        break;
    }

    return 0;
}

int ISP_IrqResetSwIf(ISP_HAL_HANDLE hnd, ISP_PIPE_e isp_pipe, MS_BOOL enable)
{
    switch (isp_pipe)
    {
    case ISP_PIPE_0:
        ISP_REG_WM(ISP_HND(hnd)->isp0_cfg, ISP0_REG_ISP_SW_IF_P0_RSTZ, enable ? 0 : 1);
        break;
    case ISP_PIPE_1:
        ISP_REG_WM(ISP_HND(hnd)->isp0_cfg, ISP0_REG_ISP_SW_IF_P1_RSTZ, enable ? 0 : 1);
        break;
    default:
        break;
    }

    return 0;
}

void ISP_IrqResetIp(ISP_HAL_HANDLE hnd, unsigned int nResetIpFlag)
{
    isp_hal_handle *handle = (isp_hal_handle *)hnd;
    MS_BOOL bDblBufBackup;

    if (nResetIpFlag & 0x1)
    {
        bDblBufBackup = handle->isp0_cfg->reg_load_reg;
        handle->isp0_cfg->reg_load_reg = 1;
        handle->isp0_cfg->reg_load_reg = bDblBufBackup;
        handle->isp0_cfg->reg_isp_sw_rstz = 0;
        handle->isp0_cfg->reg_isp_sw_if_p0_rstz = 0;
        handle->isp0_cfg->reg_isp_sw_rstz = 1;
        handle->isp0_cfg->reg_isp_sw_if_p0_rstz = 1;
        handle->isp0_cfg->reg_cmdq_irq_force2 = 2;
        handle->isp0_cfg->reg_cmdq_irq_mask = 0xfbff;
        handle->isp0_cfg->reg_cmdq_irq_force = 0x400;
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
        handle->isp0_cfg->reg_isp_sw_rdma_rstz = 1;
        handle->isp0_cfg->reg_isp_sw_wdma_rstz = 1;
    }
    if (nResetIpFlag & 0x20)
    {
        bDblBufBackup = handle->isp0_cfg->reg_load_reg;
        handle->isp0_cfg->reg_load_reg = 1;
        handle->isp0_cfg->reg_load_reg = bDblBufBackup;
    }
    if (nResetIpFlag & 0x80)
    {
        handle->isp0_cfg->reg_isp_sw_wdma_rstz = 0;
        handle->isp0_cfg->reg_isp_sw_wdma_rstz = 1;
    }
    if (nResetIpFlag & 0x100)
    {
        handle->isp0_cfg->reg_isp_sw_if_p0_rstz = 0;
        handle->isp0_cfg->reg_isp_sw_if_p0_rstz = 1;
    }
    if (nResetIpFlag & 0x200)
    {
        handle->isp0_cfg->reg_isp_sw_if_p1_rstz = 0;
        handle->isp0_cfg->reg_isp_sw_if_p1_rstz = 1;
    }
}

int ISP_AFIFOSWReset(ISP_HAL_HANDLE hnd, MS_BOOL enable)
{
    ISP_RegWM(*(void **)hnd,0x12,(u16)(enable == 0),1);
    return 0;
}

int ISP_WdmaSwReset(ISP_HAL_HANDLE hnd, MS_BOOL enable)
{
    ISP_RegWM(*(void **)hnd,0x12,(u16)(enable == 0),8);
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

int ISP_3DSensorReset(ISP_HAL_HANDLE hnd, int idx, MS_BOOL reset)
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
    u16 nVal;

    nVal = (u16)enable;
    if (enable != 0)
    {
        nVal = 1;
    }
    ISP_RegWM(*(void **)hnd,6,nVal,1);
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

int ISP_InterfaceClkEnable(ISP_HAL_HANDLE hnd, ISP_PIPE_e isp_pipe, MS_BOOL enable)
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

int ISP_AE_SetIntBlockRowNum(ISP_HAL_HANDLE hnd, volatile unsigned int u4Num)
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

int ISP_AE_SourceSelect(ISP_HAL_HANDLE hnd, volatile ISP_AE_SOURCE_SELECT eSource)
{
    isp_hal_handle *handle = (isp_hal_handle *)hnd;

    if (eSource < AE_SOURCE_FROM_P0_OBC_BF_HDR || eSource > AE_SOURCE_FROM_P1_WBG_BF_HDR)
    {
        ISP_HAL_LINE_ERR(1668);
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

int ISP_AE_SetStatsBuf(ISP_HAL_HANDLE hnd, unsigned int miu_addr)
{
    ISP_RegWM(*(void **)((int)hnd + 0x24),0x10,(u16)((miu_addr << 0xc) >> 0x10),0xffff);
    ISP_RegWM(*(void **)((int)hnd + 0x24),0x12,(u16)((miu_addr << 1) >> 0x15),0x7ff);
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
    int startX, startY;
    u8 AccEnhanceRatio = win.AccEnhanceRatio;

    imgWidth = tImgSize.w + 1;
    imgHeight = tImgSize.h + 1;
    blksizeX = imgWidth / win.u2BlkNum_x;
    blksizeY = imgHeight / win.u2BlkNum_y;
    startX = (imgWidth - win.u2BlkNum_x * blksizeX) >> 1;
    startY = (imgHeight - win.u2BlkNum_y * blksizeY) >> 1;
    blkvalidX = (win.u2BlkVaild_x < 4) ? 4 : (win.u2BlkVaild_x > blksizeX) ? blksizeX : win.u2BlkVaild_x;
    blkvalidY = (win.u2BlkVaild_y < 2) ? 2 : (win.u2BlkVaild_y > blksizeY) ? blksizeY : win.u2BlkVaild_y;
    blkvalidX = (blkvalidX >> 1) << 1;
    blkvalidY = (blkvalidY >> 1) << 1;
    pixnumG = (blkvalidX * blkvalidY) >> 1;
    pixnumRB = (blkvalidX * blkvalidY) >> 2;
    div_1 = pixnumRB ? 0x10000 / pixnumRB : 0x10000;
    div_1 = AccEnhanceRatio * div_1 - 1;
    div_2 = pixnumG ? 0x10000 / pixnumG : 0x10000;
    div_2 = AccEnhanceRatio * div_2 - 1;
    ISP_RegWM((void *)handle->isp_sta_cfg, 0x88, startX, 0xfff);
    ISP_RegWM((void *)handle->isp_sta_cfg, 0x8a, startY, 0xfff);
    ISP_RegWM((void *)handle->isp_sta_cfg, 0x84, win.u2BlkNum_x - 1, 0x7f);
    ISP_RegWM((void *)handle->isp_sta_cfg, 0x86, win.u2BlkNum_y - 1, 0x7f);
    ISP_RegWM((void *)handle->isp_sta_cfg, 0x80, blksizeX - 1, 0x3ff);
    ISP_RegWM((void *)handle->isp_sta_cfg, 0x82, blksizeY - 1, 0x3ff);
    ISP_RegWM((void *)handle->isp_sta_cfg, 0xa0, div_1, 0xffff);
    ISP_RegWM((void *)handle->isp_sta_cfg, 0xa2, div_2, 0xffff);
    ISP_RegWM((void *)handle->isp_sta_cfg, 0xa4, div_1, 0xffff);
    ISP_RegWM((void *)handle->isp_sta_cfg, 0xa6, div_1, 0xffff);
    ISP_RegWM((void *)handle->isp_sta_cfg, 0xa8, div_2, 0xffff);
    ISP_RegWM((void *)handle->isp_sta_cfg, 0xaa, div_1, 0xffff);
    ISP_RegWM((void *)handle->isp_sta_cfg, 0x90, blkvalidX - 1, 0x3ff);
    ISP_RegWM((void *)handle->isp_sta_cfg, 0x92, blkvalidY - 1, 0x3ff);

    return 0;
}

int ISP_AWB_SourceSelect(ISP_HAL_HANDLE hnd, volatile ISP_AWB_SOURCE_SELECT eSource)
{
    isp_hal_handle *handle = (isp_hal_handle *)hnd;

    if (eSource < AWB_SOURCE_P0_OBC_BF_HDR || eSource > AWB_SOURCE_P1_OBC_BF_HDR)
    {
        ISP_HAL_LINE_ERR(1869);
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

int ISP_AWB_SetStatsBuf(ISP_HAL_HANDLE hnd, unsigned int miu_addr)
{
    ISP_RegWM(*(void **)((int)hnd + 0x24),0x14,(u16)((miu_addr << 0xc) >> 0x10),0xffff);
    ISP_RegWM(*(void **)((int)hnd + 0x24),0x16,(u16)((miu_addr << 1) >> 0x15),0x7ff);
    return 0;
}

int ISP_AF_StatsEnable(ISP_HAL_HANDLE hnd, MS_BOOL enable)
{
    static tIspRegValueTableWM tAF_StatsEnable_ISP5_RegTable_1[65] = {
        {14, 1023, 37},
        {16, 2047},
        {18, 1023, 987},
        {20, 255, 149},
        {22, 255, 49},
        {10, 1023},
        {12, 1023, 1023},
        {24, 1023},
        {26, 1023, 1023},
        {160, 1023, 19},
        {162, 2047},
        {164, 1023, 1005},
        {166, 255, 134},
        {168, 255, 59},
        {156, 1023},
        {158, 1023, 1023},
        {170, 1023},
        {172, 1023, 1023},
        {174, 1023},
        {176, 1023, 1023},
        {178, 1023},
        {180, 1023, 1023},
        {182, 1023},
        {184, 1023, 1023},
        {186, 1023},
        {188, 1023, 1023},
        {190, 1023},
        {192, 1023, 1023},
        {4, 255, 76},
        {4, 0xFF00, 75},
        {6, 255, 75},
        {6, 0xFF00, 29},
        {8, 128},
        {204, 1023, 1023},
        {8, 256, 1},
        {8, 512},
        {208, 1023},
        {210, 1023},
        {212, 1023},
        {214, 1023},
        {216, 15, 6},
        {216, 240, 7},
        {216, 3840, 7},
        {216, 0xF000, 6},
        {218, 15, 6},
        {218, 240, 6},
        {218, 3840, 7},
        {218, 0xF000, 6},
        {220, 15, 6},
        {220, 240, 7},
        {220, 3840, 6},
        {220, 0xF000, 6},
        {222, 0x1FFF},
        {224, 0x1FFF, 32},
        {226, 0x1FFF, 288},
        {228, 0x1FFF, 800},
        {230, 0x1FFF, 1152},
        {232, 0x1FFF, 1568},
        {234, 0x1FFF, 2048},
        {236, 0x1FFF, 3200},
        {238, 0x1FFF, 3872},
        {240, 0x1FFF, 0x11FF},
        {242, 0x1FFF, 0x187F},
        {244, 0x1FFF, 0x1C1F},
        {246, 0x1FFF, 0x1FFF},
    };
    static tIspRegValueTableWM tAF_StatsEnable_ISP5_RegTable_2[24] = {
        {32, 1, 1},
        {34, 1023, 37},
        {36, 2047},
        {38, 1023, 987},
        {40, 255, 25},
        {42, 255, 28},
        {64, 1, 1},
        {66, 1023, 32},
        {68, 2047},
        {70, 1023, 992},
        {72, 255, 215},
        {74, 255},
        {96, 1, 1},
        {98, 1023, 19},
        {100, 2047},
        {102, 1023, 1005},
        {104, 255, 183},
        {106, 255, 36},
        {128, 1, 1},
        {130, 1023, 17},
        {132, 2047},
        {134, 1023, 1007},
        {136, 255, 165},
        {138, 255, 30},
    };
    ISP_RegWM(*(void **)((int)hnd + 0x20),8,(u16)enable,1);
    ISP_RegWM(*(void **)((int)hnd + 0x20),8,(u16)enable,2);
    ISP_RegWM(*(void **)((int)hnd + 0x20),8,(u16)enable,4);
    ISP_RegWM(*(void **)((int)hnd + 0x20),8,(u16)enable,8);
    ISP_RegWM(*(void **)((int)hnd + 0x20),8,(u16)enable,0x10);
    ISP_RegWM(*(void **)((int)hnd + 0x20),8,(u16)enable,0x80);
    ISP_RegWM(*(void **)((int)hnd + 0x20),0,1,1);
    ISP_RegWM(*(void **)((int)hnd + 0x20),0,1,2);
    if (enable != 0)
    {
        *(volatile u32 *)*(u32 **)((int)hnd + 0x10) = *(volatile u32 *)*(u32 **)((int)hnd + 0x10) | 1;
        ISP_RegValueTableWM(*(void **)((int)hnd + 0x20), tAF_StatsEnable_ISP5_RegTable_1,0x41);
        ISP_RegValueTableWM(*(void **)((int)hnd + 0x28), tAF_StatsEnable_ISP5_RegTable_2,0x18);
    }
    return 0;
}

int ISP_AF_SourceSelect(ISP_HAL_HANDLE hnd, volatile ISP_AF_SOURCE_SELECT eSource)
{
    isp_hal_handle *handle = (isp_hal_handle *)hnd;

    if (eSource < AF_SOURCE_FROM_P0_OBC_BF_HDR || eSource > AF_SOURCE_FROM_P1_WBG_BF_HDR)
    {
        ISP_HAL_LINE_ERR(2043);
        return -1;
    }

    ISP_REG_WM(handle->isp_af_cfg, AF_REG_ISP_AF_IN_MODE, eSource);

    return 0;
}

int ISP_AF_SetStatsMode(ISP_HAL_HANDLE hnd, ISP_AF_STATS_MODE mode)
{
    return 0;
}

int ISP_AF_SetROIMode(ISP_HAL_HANDLE hnd, ISP_AF_ROI_MODE mode, unsigned int vertical_block_number)
{
    u32 uVar1;
    u16 nVal;

    if ((vertical_block_number == 0) && (uVar1 = IspLogGetEn(), (uVar1 & 0x2) != 0))
        CamOsPrintf("[%s] line:0x%d error.\n", __FUNCTION__, 2063);
    if (mode != AF_ROI_MODE_NORMAL)
    {
        if (mode != AF_ROI_MODE_MATRIX)
            return 0;
        ISP_RegWM(*(void **)((int)hnd + 0x20),8,1,0x400);
        uVar1 = vertical_block_number - 1;
        if (0xe < uVar1)
            uVar1 = 0xf;
        nVal = uVar1;
    }
    else
    {
        ISP_RegWM(*(void **)((int)hnd + 0x20),8,0,0x400);
        nVal = 0;
    }
    ISP_RegWM(*(void **)((int)hnd + 0x20),0xce,nVal,0xf0);
    return 0;
}

int ISP_AF_GetROIMode(ISP_HAL_HANDLE hnd, volatile ISP_AF_ROI_MODE *pmode, unsigned int *pvertical_block_number)
{
    isp_hal_handle *handle = (isp_hal_handle *)hnd;

    *pmode = handle->isp_af_cfg->reg_af_roi_mode;
    *pvertical_block_number = handle->isp_af_cfg->reg_af_blk_num_v_m1 + 1;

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
            {0x1C, 0xFFF}, {0x20, 0xFFF}, {0x1E, 0xFFF}, {0x22, 0xFFF},
            {0x24, 0xFFF}, {0x28, 0xFFF}, {0x26, 0xFFF}, {0x2A, 0xFFF},
            {0x2C, 0xFFF}, {0x30, 0xFFF}, {0x2E, 0xFFF}, {0x32, 0xFFF},
            {0x34, 0xFFF}, {0x38, 0xFFF}, {0x36, 0xFFF}, {0x3A, 0xFFF},
            {0x3C, 0xFFF}, {0x40, 0xFFF}, {0x3E, 0xFFF}, {0x42, 0xFFF},
            {0x44, 0xFFF}, {0x48, 0xFFF}, {0x46, 0xFFF}, {0x4A, 0xFFF},
            {0x4C, 0xFFF}, {0x50, 0xFFF}, {0x4E, 0xFFF}, {0x52, 0xFFF},
            {0x54, 0xFFF}, {0x58, 0xFFF}, {0x56, 0xFFF}, {0x5A, 0xFFF},
            {0x5C, 0xFFF}, {0x60, 0xFFF}, {0x5E, 0xFFF}, {0x62, 0xFFF},
            {0x64, 0xFFF}, {0x68, 0xFFF}, {0x66, 0xFFF}, {0x6A, 0xFFF},
            {0x6C, 0xFFF}, {0x70, 0xFFF}, {0x6E, 0xFFF}, {0x72, 0xFFF},
            {0x74, 0xFFF}, {0x78, 0xFFF}, {0x76, 0xFFF}, {0x7A, 0xFFF},
            {0x7C, 0xFFF}, {0x80, 0xFFF}, {0x7E, 0xFFF}, {0x82, 0xFFF},
            {0x84, 0xFFF}, {0x88, 0xFFF}, {0x86, 0xFFF}, {0x8A, 0xFFF},
            {0x8C, 0xFFF}, {0x90, 0xFFF}, {0x8E, 0xFFF}, {0x92, 0xFFF},
            {0x94, 0xFFF}, {0x98, 0xFFF}, {0x96, 0xFFF}, {0x9A, 0xFFF},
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

int ISP_AF_SetStatsBuf(ISP_HAL_HANDLE hnd, unsigned int miu_addr)
{
    ISP_RegWM(*(void **)((int)hnd + 0x20),0xc2,(u16)((miu_addr << 0xc) >> 0x10),0xffff);
    ISP_RegWM(*(void **)((int)hnd + 0x20),0xc4,(u16)((miu_addr << 1) >> 0x15),0x7ff);
    return 0;
}

int ISP_AF_GetStats(ISP_HAL_HANDLE hnd, volatile ISP_AF_STATS *stats, int idx)
{
    return 0;
}

int ISP_AF_SetFilterAttr(ISP_HAL_HANDLE hnd, const ISP_AF_FILTER_ATTR *paf_filter_attr)
{
    int iVar1;

    if (paf_filter_attr == NULL)
    {
        iVar1 = -1;
    }
    else
    {
        iVar1 = int_to_twos_complement((u32)paf_filter_attr->iir1_a0,1,10,10);
        ISP_RegWM(*(void **)((int)hnd + 0x20),0xe,(u16)iVar1,0x3ff);
        iVar1 = int_to_twos_complement((u32)paf_filter_attr->iir1_a1,1,0xb,0xb);
        ISP_RegWM(*(void **)((int)hnd + 0x20),0x10,(u16)iVar1,0x7ff);
        iVar1 = int_to_twos_complement((u32)paf_filter_attr->iir1_a2,1,10,10);
        ISP_RegWM(*(void **)((int)hnd + 0x20),0x12,(u16)iVar1,0x3ff);
        iVar1 = int_to_twos_complement((u32)paf_filter_attr->iir1_b1,1,8,8);
        ISP_RegWM(*(void **)((int)hnd + 0x20),0x14,(u16)iVar1,0xff);
        iVar1 = int_to_twos_complement((u32)paf_filter_attr->iir1_b2,1,8,8);
        ISP_RegWM(*(void **)((int)hnd + 0x20),0x16,(u16)iVar1,0xff);
        ISP_RegWM(*(void **)((int)hnd + 0x20),10,paf_filter_attr->iir1_1st_low_clip,0x3ff);
        ISP_RegWM(*(void **)((int)hnd + 0x20),0xc,paf_filter_attr->iir1_1st_high_clip,0x3ff);
        ISP_RegWM(*(void **)((int)hnd + 0x20),0x18,paf_filter_attr->iir1_2nd_low_clip,0x3ff);
        ISP_RegWM(*(void **)((int)hnd + 0x20),0x1a,paf_filter_attr->iir1_2nd_high_clip,0x3ff);
        iVar1 = int_to_twos_complement((u32)paf_filter_attr->iir2_a0,1,10,10);
        ISP_RegWM(*(void **)((int)hnd + 0x20),0xa0,(u16)iVar1,0x3ff);
        iVar1 = int_to_twos_complement((u32)paf_filter_attr->iir2_a1,1,0xb,0xb);
        ISP_RegWM(*(void **)((int)hnd + 0x20),0xa2,(u16)iVar1,0x7ff);
        iVar1 = int_to_twos_complement((u32)paf_filter_attr->iir2_a2,1,10,10);
        ISP_RegWM(*(void **)((int)hnd + 0x20),0xa4,(u16)iVar1,0x3ff);
        iVar1 = int_to_twos_complement((u32)paf_filter_attr->iir2_b1,1,8,8);
        ISP_RegWM(*(void **)((int)hnd + 0x20),0xa6,(u16)iVar1,0xff);
        iVar1 = int_to_twos_complement((u32)paf_filter_attr->iir2_b2,1,8,8);
        ISP_RegWM(*(void **)((int)hnd + 0x20),0xa8,(u16)iVar1,0xff);
        ISP_RegWM(*(void **)((int)hnd + 0x20),0x9c,paf_filter_attr->iir2_1st_low_clip,0x3ff);
        ISP_RegWM(*(void **)((int)hnd + 0x20),0x9e,paf_filter_attr->iir2_1st_high_clip,0x3ff);
        ISP_RegWM(*(void **)((int)hnd + 0x20),0xaa,paf_filter_attr->iir2_2nd_low_clip,0x3ff);
        ISP_RegWM(*(void **)((int)hnd + 0x20),0xac,paf_filter_attr->iir2_2nd_high_clip,0x3ff);
        ISP_RegWM(*(void **)((int)hnd + 0x28),0x20,paf_filter_attr->iir1_e1_en,1);
        iVar1 = int_to_twos_complement((u32)paf_filter_attr->iir1_e1_a0,1,10,10);
        ISP_RegWM(*(void **)((int)hnd + 0x28),0x22,(u16)iVar1,0x3ff);
        iVar1 = int_to_twos_complement((u32)paf_filter_attr->iir1_e1_a1,1,0xb,0xb);
        ISP_RegWM(*(void **)((int)hnd + 0x28),0x24,(u16)iVar1,0x7ff);
        iVar1 = int_to_twos_complement((u32)paf_filter_attr->iir1_e1_a2,1,10,10);
        ISP_RegWM(*(void **)((int)hnd + 0x28),0x26,(u16)iVar1,0x3ff);
        iVar1 = int_to_twos_complement((u32)paf_filter_attr->iir1_e1_b1,1,8,8);
        ISP_RegWM(*(void **)((int)hnd + 0x28),0x28,(u16)iVar1,0xff);
        iVar1 = int_to_twos_complement((u32)paf_filter_attr->iir1_e1_b2,1,8,8);
        ISP_RegWM(*(void **)((int)hnd + 0x28),0x2a,(u16)iVar1,0xff);
        ISP_RegWM(*(void **)((int)hnd + 0x28),0x40,paf_filter_attr->iir1_e2_en,1);
        iVar1 = int_to_twos_complement((u32)paf_filter_attr->iir1_e2_a0,1,10,10);
        ISP_RegWM(*(void **)((int)hnd + 0x28),0x42,(u16)iVar1,0x3ff);
        iVar1 = int_to_twos_complement((u32)paf_filter_attr->iir1_e2_a1,1,0xb,0xb);
        ISP_RegWM(*(void **)((int)hnd + 0x28),0x44,(u16)iVar1,0x7ff);
        iVar1 = int_to_twos_complement((u32)paf_filter_attr->iir1_e2_a2,1,10,10);
        ISP_RegWM(*(void **)((int)hnd + 0x28),0x46,(u16)iVar1,0x3ff);
        iVar1 = int_to_twos_complement((u32)paf_filter_attr->iir1_e2_b1,1,8,8);
        ISP_RegWM(*(void **)((int)hnd + 0x28),0x48,(u16)iVar1,0xff);
        iVar1 = int_to_twos_complement((u32)paf_filter_attr->iir1_e2_b2,1,8,8);
        ISP_RegWM(*(void **)((int)hnd + 0x28),0x4a,(u16)iVar1,0xff);
        ISP_RegWM(*(void **)((int)hnd + 0x28),0x60,paf_filter_attr->iir2_e1_en,1);
        iVar1 = int_to_twos_complement((u32)paf_filter_attr->iir2_e1_a0,1,10,10);
        ISP_RegWM(*(void **)((int)hnd + 0x28),0x62,(u16)iVar1,0x3ff);
        iVar1 = int_to_twos_complement((u32)paf_filter_attr->iir2_e1_a1,1,0xb,0xb);
        ISP_RegWM(*(void **)((int)hnd + 0x28),100,(u16)iVar1,0x7ff);
        iVar1 = int_to_twos_complement((u32)paf_filter_attr->iir2_e1_a2,1,10,10);
        ISP_RegWM(*(void **)((int)hnd + 0x28),0x66,(u16)iVar1,0x3ff);
        iVar1 = int_to_twos_complement((u32)paf_filter_attr->iir2_e1_b1,1,8,8);
        ISP_RegWM(*(void **)((int)hnd + 0x28),0x68,(u16)iVar1,0xff);
        iVar1 = int_to_twos_complement((u32)paf_filter_attr->iir2_e1_b2,1,8,8);
        ISP_RegWM(*(void **)((int)hnd + 0x28),0x6a,(u16)iVar1,0xff);
        ISP_RegWM(*(void **)((int)hnd + 0x28),0x80,paf_filter_attr->iir2_e2_en,1);
        iVar1 = int_to_twos_complement((u32)paf_filter_attr->iir2_e2_a0,1,10,10);
        ISP_RegWM(*(void **)((int)hnd + 0x28),0x82,(u16)iVar1,0x3ff);
        iVar1 = int_to_twos_complement((u32)paf_filter_attr->iir2_e2_a1,1,0xb,0xb);
        ISP_RegWM(*(void **)((int)hnd + 0x28),0x84,(u16)iVar1,0x7ff);
        iVar1 = int_to_twos_complement((u32)paf_filter_attr->iir2_e2_a2,1,10,10);
        ISP_RegWM(*(void **)((int)hnd + 0x28),0x86,(u16)iVar1,0x3ff);
        iVar1 = int_to_twos_complement((u32)paf_filter_attr->iir2_e2_b1,1,8,8);
        ISP_RegWM(*(void **)((int)hnd + 0x28),0x88,(u16)iVar1,0xff);
        iVar1 = int_to_twos_complement((u32)paf_filter_attr->iir2_e2_b2,1,8,8);
        ISP_RegWM(*(void **)((int)hnd + 0x28),0x8a,(u16)iVar1,0xff);
        iVar1 = 0;
    }
    return iVar1;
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
    u16 uVar1;

    if (paf_filtersq != NULL)
    {
        uVar1 = (u16)paf_filtersq->bSobelYSatEn;
        if (1 < paf_filtersq->bSobelYSatEn)
        {
            uVar1 = 1;
        }
        ISP_RegWM(*(void **)((int)hnd + 0x20),8,uVar1,0x80);
        uVar1 = paf_filtersq->u16SobelYThd;
        if (0x3fe < uVar1)
        {
            uVar1 = 0x3ff;
        }
        ISP_RegWM(*(void **)((int)hnd + 0x20),0xcc,uVar1,0x3ff);
        uVar1 = (u16)paf_filtersq->bIIRSquareAccEn;
        if (1 < paf_filtersq->bIIRSquareAccEn)
        {
            uVar1 = 1;
        }
        ISP_RegWM(*(void **)((int)hnd + 0x20),8,uVar1,0x100);
        uVar1 = (u16)paf_filtersq->bSobelSquareAccEn;
        if (1 < paf_filtersq->bSobelSquareAccEn)
        {
            uVar1 = 1;
        }
        ISP_RegWM(*(void **)((int)hnd + 0x20),8,uVar1,0x200);
        uVar1 = paf_filtersq->u16IIR1Thd;
        if (0x3fe < uVar1)
        {
            uVar1 = 0x3ff;
        }
        ISP_RegWM(*(void **)((int)hnd + 0x20),0xd0,uVar1,0x3ff);
        uVar1 = paf_filtersq->u16IIR2Thd;
        if (0x3fe < uVar1)
        {
            uVar1 = 0x3ff;
        }
        ISP_RegWM(*(void **)((int)hnd + 0x20),0xd2,uVar1,0x3ff);
        uVar1 = paf_filtersq->u16SobelHThd;
        if (0x3fe < uVar1)
        {
            uVar1 = 0x3ff;
        }
        ISP_RegWM(*(void **)((int)hnd + 0x20),0xd4,uVar1,0x3ff);
        uVar1 = paf_filtersq->u16SobelVThd;
        if (0x3fe < uVar1)
        {
            uVar1 = 0x3ff;
        }
        ISP_RegWM(*(void **)((int)hnd + 0x20),0xd6,uVar1,0x3ff);
        uVar1 = (u16)paf_filtersq->u8AFTblX[0];
        if (0xf < paf_filtersq->u8AFTblX[0])
        {
            uVar1 = 0xf;
        }
        ISP_RegWM(*(void **)((int)hnd + 0x20),0xd8,uVar1,0xf);
        uVar1 = (u16)paf_filtersq->u8AFTblX[1];
        if (0xf < paf_filtersq->u8AFTblX[1])
        {
            uVar1 = 0xf;
        }
        ISP_RegWM(*(void **)((int)hnd + 0x20),0xd8,uVar1,0xf0);
        uVar1 = (u16)paf_filtersq->u8AFTblX[2];
        if (0xf < paf_filtersq->u8AFTblX[2])
        {
            uVar1 = 0xf;
        }
        ISP_RegWM(*(void **)((int)hnd + 0x20),0xd8,uVar1,0xf00);
        uVar1 = (u16)paf_filtersq->u8AFTblX[3];
        if (0xf < paf_filtersq->u8AFTblX[3])
        {
            uVar1 = 0xf;
        }
        ISP_RegWM(*(void **)((int)hnd + 0x20),0xd8,uVar1,0xf000);
        uVar1 = (u16)paf_filtersq->u8AFTblX[4];
        if (0xf < paf_filtersq->u8AFTblX[4])
        {
            uVar1 = 0xf;
        }
        ISP_RegWM(*(void **)((int)hnd + 0x20),0xda,uVar1,0xf);
        uVar1 = (u16)paf_filtersq->u8AFTblX[5];
        if (0xf < paf_filtersq->u8AFTblX[5])
        {
            uVar1 = 0xf;
        }
        ISP_RegWM(*(void **)((int)hnd + 0x20),0xda,uVar1,0xf0);
        uVar1 = (u16)paf_filtersq->u8AFTblX[6];
        if (0xf < paf_filtersq->u8AFTblX[6])
        {
            uVar1 = 0xf;
        }
        ISP_RegWM(*(void **)((int)hnd + 0x20),0xda,uVar1,0xf00);
        uVar1 = (u16)paf_filtersq->u8AFTblX[7];
        if (0xf < paf_filtersq->u8AFTblX[7])
        {
            uVar1 = 0xf;
        }
        ISP_RegWM(*(void **)((int)hnd + 0x20),0xda,uVar1,0xf000);
        uVar1 = (u16)paf_filtersq->u8AFTblX[8];
        if (0xf < paf_filtersq->u8AFTblX[8])
        {
            uVar1 = 0xf;
        }
        ISP_RegWM(*(void **)((int)hnd + 0x20),0xdc,uVar1,0xf);
        uVar1 = (u16)paf_filtersq->u8AFTblX[9];
        if (0xf < paf_filtersq->u8AFTblX[9])
        {
            uVar1 = 0xf;
        }
        ISP_RegWM(*(void **)((int)hnd + 0x20),0xdc,uVar1,0xf0);
        uVar1 = (u16)paf_filtersq->u8AFTblX[10];
        if (0xf < paf_filtersq->u8AFTblX[10])
        {
            uVar1 = 0xf;
        }
        ISP_RegWM(*(void **)((int)hnd + 0x20),0xdc,uVar1,0xf00);
        uVar1 = (u16)paf_filtersq->u8AFTblX[0xb];
        if (0xf < paf_filtersq->u8AFTblX[0xb])
        {
            uVar1 = 0xf;
        }
        ISP_RegWM(*(void **)((int)hnd + 0x20),0xdc,uVar1,0xf000);
        uVar1 = paf_filtersq->u16AFTblY[0];
        if (0x1ffe < uVar1)
        {
            uVar1 = 0x1fff;
        }
        ISP_RegWM(*(void **)((int)hnd + 0x20),0xde,uVar1,0x1fff);
        uVar1 = paf_filtersq->u16AFTblY[1];
        if (0x1ffe < uVar1)
        {
            uVar1 = 0x1fff;
        }
        ISP_RegWM(*(void **)((int)hnd + 0x20),0xe0,uVar1,0x1fff);
        uVar1 = paf_filtersq->u16AFTblY[2];
        if (0x1ffe < uVar1)
        {
            uVar1 = 0x1fff;
        }
        ISP_RegWM(*(void **)((int)hnd + 0x20),0xe2,uVar1,0x1fff);
        uVar1 = paf_filtersq->u16AFTblY[3];
        if (0x1ffe < uVar1)
        {
            uVar1 = 0x1fff;
        }
        ISP_RegWM(*(void **)((int)hnd + 0x20),0xe4,uVar1,0x1fff);
        uVar1 = paf_filtersq->u16AFTblY[4];
        if (0x1ffe < uVar1)
        {
            uVar1 = 0x1fff;
        }
        ISP_RegWM(*(void **)((int)hnd + 0x20),0xe6,uVar1,0x1fff);
        uVar1 = paf_filtersq->u16AFTblY[5];
        if (0x1ffe < uVar1)
        {
            uVar1 = 0x1fff;
        }
        ISP_RegWM(*(void **)((int)hnd + 0x20),0xe8,uVar1,0x1fff);
        uVar1 = paf_filtersq->u16AFTblY[6];
        if (0x1ffe < uVar1)
        {
            uVar1 = 0x1fff;
        }
        ISP_RegWM(*(void **)((int)hnd + 0x20),0xea,uVar1,0x1fff);
        uVar1 = paf_filtersq->u16AFTblY[7];
        if (0x1ffe < uVar1)
        {
            uVar1 = 0x1fff;
        }
        ISP_RegWM(*(void **)((int)hnd + 0x20),0xec,uVar1,0x1fff);
        uVar1 = paf_filtersq->u16AFTblY[8];
        if (0x1ffe < uVar1)
        {
            uVar1 = 0x1fff;
        }
        ISP_RegWM(*(void **)((int)hnd + 0x20),0xee,uVar1,0x1fff);
        uVar1 = paf_filtersq->u16AFTblY[9];
        if (0x1ffe < uVar1)
        {
            uVar1 = 0x1fff;
        }
        ISP_RegWM(*(void **)((int)hnd + 0x20),0xf0,uVar1,0x1fff);
        uVar1 = paf_filtersq->u16AFTblY[10];
        if (0x1ffe < uVar1)
        {
            uVar1 = 0x1fff;
        }
        ISP_RegWM(*(void **)((int)hnd + 0x20),0xf2,uVar1,0x1fff);
        uVar1 = paf_filtersq->u16AFTblY[0xb];
        if (0x1ffe < uVar1)
        {
            uVar1 = 0x1fff;
        }
        ISP_RegWM(*(void **)((int)hnd + 0x20),0xf4,uVar1,0x1fff);
        uVar1 = paf_filtersq->u16AFTblY[0xc];
        if (0x1ffe < uVar1)
        {
            uVar1 = 0x1fff;
        }
        ISP_RegWM(*(void **)((int)hnd + 0x20),0xf6,uVar1,0x1fff);
        return 0;
    }
    return -1;
}

int ISP_AF_GetFilterSq(ISP_HAL_HANDLE hnd, volatile ISP_AF_FILTERSQ *paf_filtersq)
{
    isp_hal_handle *handle = (isp_hal_handle *)hnd;

    if (paf_filtersq)
    {
        paf_filtersq->bSobelYSatEn = handle->isp_af_cfg->reg_sobel_ysat_en;
        paf_filtersq->u16SobelYThd = handle->isp_af_cfg->reg_sobel_ythreshold;
        paf_filtersq->bIIRSquareAccEn = handle->isp_af_cfg->reg_iir_square_acc_en;
        paf_filtersq->bSobelSquareAccEn = handle->isp_af_cfg->reg_sobel_square_acc_en;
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

int ISP_HISTO_SourceSelect(ISP_HAL_HANDLE hnd, volatile ISP_HISTO_SOURCE_SELECT eSource)
{
    isp_hal_handle *handle = (isp_hal_handle *)hnd;

    if (eSource < HISTO_SOURCE_FROM_P0_OBC_BF_HDR || eSource > HISTO_SOURCE_FROM_P1_WBG_BF_HDR)
    {
        ISP_HAL_LINE_ERR(2614);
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
    if (idx == 0)
    {
        win->u2Stawin_x_offset = (u16)*(volatile u32 *)(*(int *)((int)hnd + 0x24) + 0x1a4) & 0x7f;
        win->u2Stawin_x_size = (u16)*(volatile u32 *)(*(int *)((int)hnd + 0x24) + 0x1a8) & 0x7f;
        win->u2Stawin_y_offset = (u16)*(volatile u32 *)(*(int *)((int)hnd + 0x24) + 0x1ac) & 0x7f;
        win->u2Stawin_y_size = (u16)*(volatile u32 *)(*(int *)((int)hnd + 0x24) + 0x1b0) & 0x7f;
    }
    else
    {
        if (idx != 1)
        {
            return -1;
        }
        win->u2Stawin_x_offset = (u16)*(volatile u32 *)(*(int *)((int)hnd + 0x24) + 0x1b4) & 0x7f;
        win->u2Stawin_x_size = (u16)*(volatile u32 *)(*(int *)((int)hnd + 0x24) + 0x1b8) & 0x7f;
        win->u2Stawin_y_offset = (u16)*(volatile u32 *)(*(int *)((int)hnd + 0x24) + 0x1bc) & 0x7f;
    }
    return 0;
}

int ISP_HISTO_SetStatsBuf(ISP_HAL_HANDLE hnd, unsigned int miu_addr)
{
    ISP_RegWM(*(void **)((int)hnd + 0x24),0x18,(u16)((miu_addr << 0xc) >> 0x10),0xffff);
    ISP_RegWM(*(void **)((int)hnd + 0x24),0x1a,(u16)((miu_addr << 1) >> 0x15),0x7ff);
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

int ISP_RGBIR_SetStatsBuf(ISP_HAL_HANDLE hnd, unsigned int miu_addr)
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

short unsigned int ISP_GetFifoMaxValid(ISP_HAL_HANDLE hnd, IspDmaId_e id)
{
    isp_hal_handle *handle = (isp_hal_handle *)hnd;
    u16 u16FifoMaxCnt;

    switch (id)
    {
    case ISP_DMA_PIPE0:
        u16FifoMaxCnt = *(volatile u32 *)((u32)handle->isp0_cfg + 0x64);
        break;
    case ISP_DMA_PIPE1:
        u16FifoMaxCnt = *(volatile u32 *)((u32)handle->isp0_cfg + 0x68);
        break;
    case ISP_DMA_PIPE2:
        u16FifoMaxCnt = *(volatile u32 *)((u32)handle->isp0_cfg + 0x6c);
        break;
    default:
        u16FifoMaxCnt = 0;
        break;
    }

    return u16FifoMaxCnt;
}

int ISP_SetIspOutputLineCountInt(ISP_HAL_HANDLE hnd, ISP_PIPE_e isp_pipe, volatile unsigned int Line)
{
    u16 nVal;

    if (isp_pipe == ISP_PIPE_0)
    {
        if (Line < 0x2000)
        {
            nVal = (u16)Line;
        }
        else
        {
            nVal = 0x1fff;
        }
        ISP_RegWM(*(void **)hnd,0x3a,nVal,0x1fff);
    }
    return 0;
}

int ISP_SetLineCountInt0(ISP_HAL_HANDLE hnd, unsigned int Line)
{
    isp_hal_handle *handle = (isp_hal_handle *)hnd;

    if (Line > 0x1FFF)
        Line = 0x1FFF;

    ISP_REG_WM(handle->isp_gain0_cfg, GAIN0_REG_ISP_OBC_LINE_CNT1, Line);

    return 0;
}

int ISP_SetLineCountInt1(ISP_HAL_HANDLE hnd, unsigned int Line)
{
    if (Line > 0x1FFF)
        Line = 0x1FFF;
    ISP_REG_WM(ISP_HND(hnd)->isp_gain0_cfg, GAIN0_REG_ISP_OBC_LINE_CNT2, Line);
    return 0;
}

int ISP_SetLineCountInt2(ISP_HAL_HANDLE hnd, unsigned int Line)
{
    if (Line > 0x1FFF)
        Line = 0x1FFF;
    ISP_REG_WM(ISP_HND(hnd)->isp_gain0_cfg, GAIN0_REG_ISP_OBC_LINE_CNT3, Line);
    return 0;
}

int ISP_SetHDRBufLineCountY(ISP_HAL_HANDLE hnd, unsigned int Line)
{
    if (Line > 0xFFFF)
        Line = 0xFFFF;
    ISP_REG_WM(ISP_HND(hnd)->isp_hdr_cfg, HDR_REG_HDR_BUF_LINE_Y_DBG, Line);
    return 0;
}

int ISP_SetHDRCoreLineCountY(ISP_HAL_HANDLE hnd, unsigned int Line)
{
    isp_hal_handle *handle = (isp_hal_handle *)hnd;

    if (Line > 0xFFFF)
        Line = 0xFFFF;

    ISP_REG_WM(handle->isp_hdr_cfg, HDR_REG_HDR_CORE_LINE_Y_DBG, Line);

    return 0;
}

unsigned int ISP_GetDbgOut(ISP_HAL_HANDLE hnd, unsigned int mode, unsigned int mux)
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

unsigned int ISP_GetDbgOutLineCnt(ISP_HAL_HANDLE hnd)
{
    return ISP_GetDbgOut(hnd, 0xF, 0);
}

unsigned int ISP_GetDbgOutPixelCnt(ISP_HAL_HANDLE hnd)
{
    return ISP_GetDbgOut(hnd, 0xE, 0);
}

unsigned int ISP_GetDbgInputPixelCnt(ISP_HAL_HANDLE hnd)
{
    return ISP_GetDbgOut(hnd, 0xC, 0);
}

inline unsigned int ISP_GetDbgInputLineCnt(ISP_HAL_HANDLE hnd)
{
    isp_hal_handle *handle = (isp_hal_handle *)hnd;

    return handle->isp0_cfg->reg_isp_input_line_cnt;
}

unsigned int ISP_GetDbgSclAck(ISP_HAL_HANDLE hnd)
{
    u32 uVar1;

    uVar1 = ISP_GetDbgOut(hnd,3,0);
    return (uVar1 & 0x40) >> 5;
}

unsigned int ISP_GetDbgRotBaseAddr(ISP_HAL_HANDLE hnd)
{
    isp_hal_handle *handle = (isp_hal_handle *)hnd;

    handle->rot_cfg->reg_rot_debug_out_sel = 5;

    return ISP_GetDbgOut(hnd, 9, 0);
}

unsigned int ISP_GetDbg3DNRRingIndex(ISP_HAL_HANDLE hnd)
{
    isp_hal_handle *handle = (isp_hal_handle *)hnd;
    volatile iNfinity6b0_reg_isp_3dnr0 *pdnr0;
    u16 old;
    u32 ret;

    pdnr0 = handle->isp_3dnr0_cfg;
    old = pdnr0->reg_3dnr_debug_sel;
    ISP_REG_WM(pdnr0, DNR0_REG_3DNR_DEBUG_SEL, 0x27);
    ret = pdnr0->reg_3dnr_debug_out_1;
    ISP_REG_WM(handle->isp_3dnr0_cfg, DNR0_REG_3DNR_DEBUG_SEL, old);

    return ret >> 6;
}

int HalIsp_InitReg(ISP_HAL_HANDLE hnd)
{
    ISP_RegWM(*(void **)hnd,0x2c,1,1);
    ISP_RegWM(*(void **)hnd,0x2c,1,2);
    ISP_RegWM(*(void **)((int)hnd + 0x24),6,2,0xf);
    ISP_RegWM(*(void **)((int)hnd + 0x24),8,2,0xf);
    ISP_RegWM(*(void **)((int)hnd + 0x24),0,1,1);
    ISP_RegWM(*(void **)((int)hnd + 0x24),0,1,0x10);
    ISP_RegWM(*(void **)((int)hnd + 0xa0),0x22,0x300,0xfff);
    HalIspInputMask(hnd,0,1);
    HalIspInputMask(hnd,1,1);
    ISP_RegWM(*(void **)((int)hnd + 0x90),0,0,0x100);
    ISP_DmaFbdEnable(hnd,ISP_DMA_PIPE1,0);
    ISP_DmaFbcVsyncSelection(hnd,E_ISP_FBC_VSYNC_RIU_CTRL);
    ISP_IQ_Init_Cfg(hnd);
    return 0;
}

int HalIsp_InitSwIfWdma(ISP_HAL_HANDLE hnd)
{
    ISP_PIPE_e IVar2;

    ISP_DmaCompressEnable(hnd,0);
    ISP_RegWM(*(void **)((int)hnd + 0x90),0,0,0x10);
    ISP_DmaFbcEnable(hnd,ISP_DMA_PIPE1,0);
    ISP_DmaFbcEnable(hnd,ISP_DMA_PIPE2,0);
    ISP_DmaFbcEnable(hnd,ISP_DMA_PIPE3,0);
    for (IVar2 = ISP_PIPE_0; IVar2 < ISP_PIPE_MAX; IVar2 += ISP_PIPE_1)
        ISP_InterfaceClkEnable(hnd,IVar2,1);
    for (IVar2 = ISP_PIPE_0; IVar2 < ISP_PIPE_MAX; IVar2 += ISP_PIPE_1)
    {
        ISP_IrqResetSwIf(hnd,IVar2,1);
        ISP_IrqResetSwIf(hnd,IVar2,0);
    }
    ISP_IrqResetIp(hnd,0x10);
    return 0;
}

int HalIsp_DeinitSwIfWdma(ISP_HAL_HANDLE hnd)
{
    ISP_PIPE_e IVar2;

    ISP_IrqResetIp(hnd,0x10);
    for (IVar2 = ISP_PIPE_0; IVar2 < ISP_PIPE_MAX; IVar2 += ISP_PIPE_1)
    {
        ISP_IrqResetSwIf(hnd,IVar2,1);
        ISP_IrqResetSwIf(hnd,IVar2,0);
    }
    for (IVar2 = ISP_PIPE_0; IVar2 < ISP_PIPE_MAX; IVar2 += ISP_PIPE_1)
        ISP_InterfaceClkEnable(hnd,IVar2,0);
    return 0;
}

int ISP_WdmaEnable(ISP_HAL_HANDLE hnd, IspDmaId_e id, MS_BOOL enable, MS_BOOL bForceRiuEn)
{
    volatile iNfinity6b0_reg_isp_dma0 *dma = ISP_WDMABase(hnd, id);

    if (bForceRiuEn)
        dma->reg_isp_wdma_en = enable ? 1 : 0;
    else
        ISP_REG_WM(dma, DMA0_REG_ISP_WDMA_EN, enable);

    return 0;
}

unsigned int ISP_VDOSInit(ISP_HAL_HANDLE hnd)
{
    return 0;
}

int ISP_RAW_Store_Mode(ISP_HAL_HANDLE hnd, IspDmaId_e eIspDmaId, ISP_DMA_POSITION_e eIspDmaPos, unsigned int nMode)
{
    switch (eIspDmaId)
    {
    case ISP_DMA_PIPE0:
        ISP_RegWM((void *)ISP_HND(hnd)->isp0_cfg, 0x20, (eIspDmaPos == ISP_DMA_POSITION_HEAD) ? nMode : 0, 1);
        ISP_RegWM((void *)ISP_HND(hnd)->isp0_cfg, 0x20, (eIspDmaPos == ISP_DMA_POSITION_TAIL) ? nMode : 0, 4);
        break;
    case ISP_DMA_PIPE1:
        ISP_RegWM((void *)ISP_HND(hnd)->isp0_cfg, 0x20, (eIspDmaPos == ISP_DMA_POSITION_HEAD) ? nMode : 0, 0x10);
        ISP_RegWM((void *)ISP_HND(hnd)->isp0_cfg, 0x20, (eIspDmaPos == ISP_DMA_POSITION_TAIL) ? nMode : 0, 0x40);
        break;
    case ISP_DMA_PIPE2:
        ISP_RegWM((void *)ISP_HND(hnd)->isp0_cfg, 0x20, (eIspDmaPos == ISP_DMA_POSITION_HEAD) ? nMode : 0, 0x100);
        ISP_RegWM((void *)ISP_HND(hnd)->isp0_cfg, 0x20, (eIspDmaPos == ISP_DMA_POSITION_TAIL) ? nMode : 0, 0x400);
        break;
    default:
        break;
    }

    return 0;
}

MS_BOOL HalIsp_IsFrameMode(ISP_HAL_HANDLE hnd)
{
    isp_hal_handle *handle = (isp_hal_handle *)hnd;

    return handle->isp0_cfg->reg_p0h_rawfetch_mode;
}

int ISP_RAW_Fetch_Mode(ISP_HAL_HANDLE hnd, IspDmaId_e eIspDmaId, ISP_DMA_POSITION_e eIspDmaPos, unsigned int nMode)
{
    switch (eIspDmaId)
    {
    case ISP_DMA_PIPE0:
        ISP_REG_WM(ISP_HND(hnd)->isp0_cfg, ISP0_REG_P0H_RAWFETCH_MODE, (eIspDmaPos == ISP_DMA_POSITION_HEAD) ? nMode : 0);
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
        ISP_RegWM((void *)ISP_HND(hnd)->isp0_cfg, 0x24, enable, 1);
        break;
    case ISP_DMA_PIPE1:
        ISP_RegWM((void *)ISP_HND(hnd)->isp0_cfg, 0x24, enable, 0x10);
        break;
    case ISP_DMA_PIPE2:
        ISP_RegWM((void *)ISP_HND(hnd)->isp0_cfg, 0x26, enable, 1);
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
        handle->isp0_cfg->reg_load_reg = 1;
        ISP_REG_WM(handle->isp_hdr_cfg, HDR_REG_HDR_EN, 0);
        handle->isp0_cfg->reg_load_reg = bDblBufBackup;

        ISP_REG_WM(handle->isp0_cfg, ISP0_REG_ISP_HDR_CLK_EN, 0);
        ISP_REG_WM(handle->isp0_cfg, ISP0_REG_ISP_HDR_GATED_CLK_EN, 1);
    }

    return 0;
}

int ISP_StatisticsMloadMiuSel(ISP_HAL_HANDLE hnd, short unsigned int statistics_mload_miu_sel)
{
    return 0;
}

int ISP_Statistics1MiuSel(ISP_HAL_HANDLE hnd, short unsigned int statistics1_miu_sel)
{
    return 0;
}

int ISP_RDMAMiuSel(ISP_HAL_HANDLE hnd, IspDmaId_e id, short unsigned int rdma_miu_sel)
{
    volatile iNfinity6b0_reg_isp_dma1 *dma = ISP_RDMABase(hnd, id);

    ISP_REG_WM(dma, DMA1_REG_ISP_RDMA_MIU_SEL, (rdma_miu_sel > 3) ? 3 : rdma_miu_sel);

    return 0;
}

int ISP_RDMABaseAddrEx(ISP_HAL_HANDLE hnd, IspDmaId_e id, unsigned int addr, short unsigned int frame_index)
{
    volatile iNfinity6b0_reg_isp_dma1 *dma = ISP_RDMABase(hnd, id);

    addr >>= 4;
    if (addr != (addr > 0x7ffffff ? 0x7ffffff : addr))
        return -1;
    switch (frame_index)
    {
    case 0:
        ISP_REG_WM(dma, DMA1_REG_ISP_RDMA_BASE0, addr & 0xFFFF);
        ISP_REG_WM(dma, DMA1_REG_ISP_RDMA_BASE0_1, addr >> 16);
        break;
    case 1:
        ISP_REG_WM(dma, DMA1_REG_ISP_RDMA_BASE1, addr & 0xFFFF);
        ISP_REG_WM(dma, DMA1_REG_ISP_RDMA_BASE1_1, addr >> 16);
        break;
    default:
        return -1;
    }

    return 0;
}

int ISP_RDMASetCurrentFrameIndex(ISP_HAL_HANDLE hnd, IspDmaId_e id, short unsigned int frame_index)
{
    volatile iNfinity6b0_reg_isp_dma1 *dma = ISP_RDMABase(hnd, id);

    ISP_REG_WM(dma, DMA1_REG_ISP_RDMA_FIDX, frame_index ? 1 : 0);

    return 0;
}

int ISP_RDMASetFrameIndexMode(ISP_HAL_HANDLE hnd, IspDmaId_e id, short unsigned int frame_index_mode)
{
    volatile iNfinity6b0_reg_isp_dma1 *dma = ISP_RDMABase(hnd, id);

    ISP_REG_WM(dma, DMA1_REG_ISP_RDMA_FIDX_MD, frame_index_mode ? 1 : 0);

    return 0;
}

int ISP_RDMAStartLineCntThreshold(ISP_HAL_HANDLE hnd, IspDmaId_e id, short unsigned int line_cnt_thres)
{
    volatile iNfinity6b0_reg_isp_dma1 *dma = ISP_RDMABase(hnd, id);

    ISP_REG_WM(dma, DMA1_REG_ROLL_RLCNT_TH, (line_cnt_thres > 3) ? 3 : line_cnt_thres);

    return 0;
}

int ISP_RdmaVsyncFromLineOrExt(ISP_HAL_HANDLE hnd, IspDmaId_e id, short unsigned int ext_or_line_num)
{
    volatile iNfinity6b0_reg_isp_dma1 *dma = ISP_RDMABase(hnd, id);

    ISP_REG_WM(dma, DMA1_REG_VS_SELWDMA, ext_or_line_num ? 1 : 0);

    return 0;
}

int ISP_RdmaAutoTriggerModeSelect(ISP_HAL_HANDLE hnd, IspDmaId_e id, short unsigned int auto_trigger_mode_sel)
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

int ISP_WDMAMiuSel(ISP_HAL_HANDLE hnd, IspDmaId_e id, short unsigned int wdma_miu_sel)
{
    volatile iNfinity6b0_reg_isp_dma0 *dma = ISP_WDMABase(hnd, id);

    ISP_REG_WM(dma, DMA0_REG_ISP_WDMA_MIU_SEL, (wdma_miu_sel > 3) ? 3 : wdma_miu_sel);

    return 0;
}

int ISP_WDMABaseAddrEx(ISP_HAL_HANDLE hnd, IspDmaId_e id, unsigned int addr, short unsigned int frame_index)
{
    volatile iNfinity6b0_reg_isp_dma0 *dma = ISP_WDMABase(hnd, id);

    addr >>= 4;
    if (addr != (addr > 0x7ffffff ? 0x7ffffff : addr))
        return -1;
    switch (frame_index)
    {
    case 0:
        ISP_REG_WM(dma, DMA0_REG_ISP_WDMA_BASE0, addr & 0xFFFF);
        ISP_REG_WM(dma, DMA0_REG_ISP_WDMA_BASE0_1, addr >> 16);
        break;
    case 1:
        ISP_REG_WM(dma, DMA0_REG_ISP_WDMA_BASE1, addr & 0xFFFF);
        ISP_REG_WM(dma, DMA0_REG_ISP_WDMA_BASE1_1, addr >> 16);
        break;
    default:
        return -1;
    }

    return 0;
}

int ISP_WDMASetCurrentFrameIndex(ISP_HAL_HANDLE hnd, IspDmaId_e id, short unsigned int frame_index)
{
    volatile iNfinity6b0_reg_isp_dma0 *dma = ISP_WDMABase(hnd, id);

    ISP_REG_WM(dma, DMA0_REG_ISP_WDMA_FIDX, frame_index ? 1 : 0);

    return 0;
}

int ISP_WDMASetFrameIndexMode(ISP_HAL_HANDLE hnd, IspDmaId_e id, short unsigned int frame_index_mode)
{
    volatile iNfinity6b0_reg_isp_dma0 *dma = ISP_WDMABase(hnd, id);

    ISP_REG_WM(dma, DMA0_REG_ISP_WDMA_FIDX_MD, frame_index_mode ? 1 : 0);

    return 0;
}

int ISP_WDMAStartLineCntThreshold(ISP_HAL_HANDLE hnd, IspDmaId_e id, short unsigned int line_cnt_thres)
{
    volatile iNfinity6b0_reg_isp_dma0 *dma = ISP_WDMABase(hnd, id);

    ISP_REG_WM(dma, DMA0_REG_ROLL_WLCNT_TH, (line_cnt_thres > 3) ? 3 : line_cnt_thres);

    return 0;
}

int ISP_WdmaGenVsyncLineToRdma(ISP_HAL_HANDLE hnd, IspDmaId_e id, short unsigned int vsync_line)
{
    volatile iNfinity6b0_reg_isp_dma0 *dma = ISP_WDMABase(hnd, id);

    ISP_REG_WM(dma, DMA0_REG_ISP_WDMA_VSLINE, vsync_line);

    return 0;
}

int ISP_InputImageResolution(ISP_HAL_HANDLE hnd, ISP_PIPE_e isp_pipe, short unsigned int in_width, short unsigned int in_height)
{
    return 0;
}

int ISP_DNRPreHistDsSelect(ISP_HAL_HANDLE hnd, unsigned int dnr_engine, IspDNRPreHistDS_e ePreHistDSMode)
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

    ISP_REG_WM(handle->isp_3dnr0_cfg, DNR0_REG_DS_PREHIST_SEL, select > 3 ? 3 : select);

    return 0;
}

int ISP_DNRSetRdmaConfig(ISP_HAL_HANDLE hnd, unsigned int dnr_engine, short unsigned int u16Width, short unsigned int u16Height, Isp3DNRCompressLevel_e dnr_comp_level, IspDNRPreHistDS_e ePreHistDSMode, unsigned char u8ReqThrd, unsigned char u8ReqMax)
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

    ISP_REG_WM(handle->isp_3dnr4_cfg, DNR4_REG_REF_RDMA_RREQ_THRD, 0x40);
    ISP_REG_WM(handle->isp_3dnr4_cfg, DNR4_REG_REF_RDMA_RREQ_MAX, 0x40 - 2);

    ISP_REG_WM(handle->isp_3dnr4_cfg, DNR4_REG_HIST_RDMA_HEIGHT_M1, ((u16Height - 1) > 0x1FFF) ? 0x1FFF : (u16Height - 1));
    ISP_REG_WM(handle->isp_3dnr4_cfg, DNR4_REG_HIST_RDMA_PITCH, (u16HistPitch > 0x1FFF) ? 0x1FFF : u16HistPitch);
    ISP_REG_WM(handle->isp_3dnr4_cfg, DNR4_REG_HIST_RDMA_RREQ_NUM, (u16HistReqNum > 0x7FF) ? 0x7FF : u16HistReqNum);

    return 0;
}

int ISP_DNRSetWdmaConfig(ISP_HAL_HANDLE hnd, unsigned int dnr_engine, short unsigned int u16Width, short unsigned int u16Height, Isp3DNRCompressLevel_e dnr_comp_level, IspDNRPreHistDS_e ePreHistDSMode, unsigned char u8ReqThrd, unsigned char u8ReqMax)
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

    ISP_REG_WM(handle->isp_3dnr5_cfg, DNR5_REG_REF_WDMA_WREQ_THRD, 0x40);
    ISP_REG_WM(handle->isp_3dnr5_cfg, DNR5_REG_REF_WDMA_WREQ_MAX, 0x40 - 2);

    ISP_REG_WM(handle->isp_3dnr5_cfg, DNR5_REG_HIST_WDMA_PITCH, (u16HistPitch > 0x1FFF) ? 0x1FFF : u16HistPitch);
    ISP_REG_WM(handle->isp_3dnr5_cfg, DNR5_REG_HIST_WDMA_WREQ_NUM, u16HistReqNum);

    return 0;
}

int ISP_DNRSetInputImageResolution(ISP_HAL_HANDLE hnd, unsigned int dnr_engine, short unsigned int u16Width, short unsigned int u16Height)
{
    isp_handle_t *handle = (isp_handle_t *)hnd;

    ISP_REG_WM(handle->isp_3dnr0_cfg, DNR0_REG_SRC_WIDTH, (u16Width > 0xFFF) ? 0xFFF : u16Width);
    ISP_REG_WM(handle->isp_3dnr0_cfg, DNR0_REG_SRC_HEIGHT, (u16Height > 0xFFF) ? 0xFFF : u16Height);

    return 0;
}

int ISP_DNRSetBayerFmt(ISP_HAL_HANDLE hnd, unsigned int dnr_engine, SEN_BAYER bayer)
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

int ISP_DNRSetHistoryFrameAddress(ISP_HAL_HANDLE hnd, unsigned int dnr_engine, unsigned int u32Buffer)
{
    isp_handle_t *handle = (isp_handle_t *)hnd;
    u32 u32Addr;

    u32Addr = u32Buffer >> 4;
    ISP_REG_WM(handle->isp_3dnr3_cfg, DNR3_REG_PRE_HIS_START_ADDR, u32Addr & 0xFFFF);
    ISP_REG_WM(handle->isp_3dnr3_cfg, DNR3_REG_PRE_HIS_START_ADDR_1, (u32Addr >> 16) > 0x7FF ? 0x7FF : (u32Addr >> 16));

    return 0;
}

int ISP_DNRSetReferenceFrameAddress(ISP_HAL_HANDLE hnd, unsigned int dnr_engine, unsigned int *pRdmaBuf, unsigned int *pWdmaBuf, MS_BOOL bRingEn)
{
    isp_handle_t *handle = (isp_handle_t *)hnd;
    u32 u32Addr;

    if (bRingEn)
    {
        u32Addr = pRdmaBuf[0] >> 4;
        ISP_RegWM((void *)handle->isp_3dnr3_cfg, 0xc4, u32Addr & 0xffff, 0xffff);
        ISP_RegWM((void *)handle->isp_3dnr3_cfg, 0xc6, (u32Addr >> 16) > 0x7ff ? 0x7ff : (u32Addr >> 16), 0x7ff);
        u32Addr = pRdmaBuf[1] >> 4;
        ISP_RegWM((void *)handle->isp_3dnr3_cfg, 0xc8, u32Addr & 0xffff, 0xffff);
        ISP_RegWM((void *)handle->isp_3dnr3_cfg, 0xca, (u32Addr >> 16) > 0x7ff ? 0x7ff : (u32Addr >> 16), 0x7ff);
        u32Addr = pRdmaBuf[2] >> 4;
        ISP_RegWM((void *)handle->isp_3dnr3_cfg, 0xcc, u32Addr & 0xffff, 0xffff);
        ISP_RegWM((void *)handle->isp_3dnr3_cfg, 0xce, (u32Addr >> 16) > 0x7ff ? 0x7ff : (u32Addr >> 16), 0x7ff);
        u32Addr = pRdmaBuf[3] >> 4;
        ISP_RegWM((void *)handle->isp_3dnr3_cfg, 0xd0, u32Addr & 0xffff, 0xffff);
        ISP_RegWM((void *)handle->isp_3dnr3_cfg, 0xd2, (u32Addr >> 16) > 0x7ff ? 0x7ff : (u32Addr >> 16), 0x7ff);
        u32Addr = pWdmaBuf[0] >> 4;
        ISP_RegWM((void *)handle->isp_3dnr3_cfg, 0xd4, u32Addr & 0xffff, 0xffff);
        ISP_RegWM((void *)handle->isp_3dnr3_cfg, 0xd6, (u32Addr >> 16) > 0x7ff ? 0x7ff : (u32Addr >> 16), 0x7ff);
        u32Addr = pWdmaBuf[1] >> 4;
        ISP_RegWM((void *)handle->isp_3dnr3_cfg, 0xd8, u32Addr & 0xffff, 0xffff);
        ISP_RegWM((void *)handle->isp_3dnr3_cfg, 0xda, (u32Addr >> 16) > 0x7ff ? 0x7ff : (u32Addr >> 16), 0x7ff);
        u32Addr = pWdmaBuf[2] >> 4;
        ISP_RegWM((void *)handle->isp_3dnr3_cfg, 0xdc, u32Addr & 0xffff, 0xffff);
        ISP_RegWM((void *)handle->isp_3dnr3_cfg, 0xde, (u32Addr >> 16) > 0x7ff ? 0x7ff : (u32Addr >> 16), 0x7ff);
        u32Addr = pWdmaBuf[3] >> 4;
        ISP_RegWM((void *)handle->isp_3dnr3_cfg, 0xe0, u32Addr & 0xffff, 0xffff);
        ISP_RegWM((void *)handle->isp_3dnr3_cfg, 0xe2, (u32Addr >> 16) > 0x7ff ? 0x7ff : (u32Addr >> 16), 0x7ff);
    }
    else
    {
        u32Addr = pRdmaBuf[0] >> 4;
        ISP_RegWM((void *)handle->isp_3dnr3_cfg, 0xc4, u32Addr & 0xffff, 0xffff);
        ISP_RegWM((void *)handle->isp_3dnr3_cfg, 0xc6, (u32Addr >> 16) > 0x7ff ? 0x7ff : (u32Addr >> 16), 0x7ff);
        u32Addr = pWdmaBuf[0] >> 4;
        ISP_RegWM((void *)handle->isp_3dnr3_cfg, 0xd4, u32Addr & 0xffff, 0xffff);
        ISP_RegWM((void *)handle->isp_3dnr3_cfg, 0xd6, (u32Addr >> 16) > 0x7ff ? 0x7ff : (u32Addr >> 16), 0x7ff);
    }

    return 0;
}

int ISP_DNREnable3DNR(ISP_HAL_HANDLE hnd, unsigned int dnr_engine, MS_BOOL enable)
{
    isp_handle_t *handle = (isp_handle_t *)hnd;

    ISP_REG_WM(handle->isp_3dnr0_cfg, DNR0_REG_DNR_EN, enable);

    return 0;
}

int ISP_DNREnable2DNR(ISP_HAL_HANDLE hnd, unsigned int dnr_engine, MS_BOOL enable)
{
    isp_handle_t *handle = (isp_handle_t *)hnd;

    ISP_REG_WM(handle->isp_bnr_cfg, BNR_REG_BNR_EN, enable);

    return 0;
}

int ISP_DNRTrigger1stFrame(ISP_HAL_HANDLE hnd, unsigned int dnr_engine)
{
    ISP_RegWM(*(void **)((int)hnd + 0x4c),8,1,1);
    return 0;
}

int ISP_DNREngineParallelMode(ISP_HAL_HANDLE hnd, MS_BOOL enable)
{
    return 0;
}

int ISP_DNREngineClockEnable(ISP_HAL_HANDLE hnd, unsigned int dnr_engine, MS_BOOL enable)
{
    isp_handle_t *handle = (isp_handle_t *)hnd;

    ISP_REG_WM(handle->isp0_cfg, ISP0_REG_ISP_DNR0_CLK_EN, enable);

    return 0;
}

int ISP_DNREngineEnable(ISP_HAL_HANDLE hnd, unsigned int dnr_engine, MS_BOOL enable)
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

int ISP_DNREngineSWReset(ISP_HAL_HANDLE hnd, unsigned int dnr_engine, MS_BOOL reset)
{
    isp_handle_t *handle = (isp_handle_t *)hnd;

    ISP_REG_WM(handle->isp0_cfg, ISP0_REG_ISP_SW_DNR0_RSTZ, reset ? 0 : 1);

    return 0;
}

int ISP_DNRReadIQNoiseEst(ISP_HAL_HANDLE hnd, unsigned int dnr_engine, short unsigned int *pdnr_iq_noise_est)
{
    int iVar2;

    iVar2 = *(int *)((int)hnd + 0x38);
    if (pdnr_iq_noise_est == NULL)
    {
        if ((int)(IspLogGetEn() << 0x1e) < 0)
            CamOsPrintf("[%s] line:0x%d error.\n", __FUNCTION__, 0xe95);
        return -1;
    }
    *pdnr_iq_noise_est = 0;
    pdnr_iq_noise_est[1] = 0;
    pdnr_iq_noise_est[2] = (u16)*(volatile u32 *)(iVar2 + 0x1f8);
    pdnr_iq_noise_est[3] = (u16)*(volatile u32 *)(iVar2 + 0x1fc);
    return 0;
}

int ISP_HDRReadDynamicAlignEst(ISP_HAL_HANDLE hnd, unsigned int dnr_engine, short unsigned int *pdnr_iq_dynamic_est)
{
    isp_handle_t *handle = (isp_handle_t *)hnd;
    volatile iNfinity6b0_reg_isp_hdr *pSrc = handle->isp_hdr_cfg;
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

int ISP_DNRRdmaMiuSel(ISP_HAL_HANDLE hnd, unsigned int dnr_engine, short unsigned int dnr_rmda_miu_sel)
{
    isp_handle_t *handle = (isp_handle_t *)hnd;

    ISP_REG_WM(handle->isp_3dnr3_cfg, DNR3_REG_RDMA_MIU_SEL, (dnr_rmda_miu_sel > 2) ? 3 : dnr_rmda_miu_sel);

    return 0;
}

int ISP_DNRWdmaMiuSel(ISP_HAL_HANDLE hnd, unsigned int dnr_engine, short unsigned int dnr_wmda_miu_sel)
{
    isp_handle_t *handle = (isp_handle_t *)hnd;

    ISP_REG_WM(handle->isp_3dnr3_cfg, DNR3_REG_WDMA_MIU_SEL, (dnr_wmda_miu_sel > 2) ? 3 : dnr_wmda_miu_sel);

    return 0;
}

int ISP_DNRCompressBitDepth(ISP_HAL_HANDLE hnd, unsigned int dnr_engine, Isp3DNRCompressLevel_e dnr_comp_level, short unsigned int u16Width)
{
    isp_handle_t *handle = (isp_handle_t *)hnd;
    u16 u16ReadCnt;

    ISP_RegWM((void *)handle->isp_3dnr3_cfg, 2, 1, 2);
    switch (dnr_comp_level)
    {
    case eIsp3DNRCompressLevel_0:
        ISP_RegWM((void *)handle->isp_3dnr3_cfg, 0xa0, 0, 1);
        ISP_RegWM((void *)handle->isp_3dnr3_cfg, 2, 0, 1);
        u16ReadCnt = (u16Width + 9) / 10;
        break;
    case eIsp3DNRCompressLevel_2:
        ISP_RegWM((void *)handle->isp_3dnr3_cfg, 0xa0, 1, 1);
        ISP_RegWM((void *)handle->isp_3dnr3_cfg, 2, 1, 1);
        u16ReadCnt = (u16Width + 15) >> 4;
        break;
    default:
        return -1;
    }
    ISP_RegWM((void *)handle->isp_3dnr3_cfg, 0x1a, u16ReadCnt > 0x1ff ? 0x1ff : u16ReadCnt, 0x1ff);

    return 0;
}

int ISP_DNRSetDMARingMode(ISP_HAL_HANDLE hnd, MS_BOOL enable)
{
    ISP_RegWM(*(void **)((int)hnd + 0x54),0,(u16)enable,8);
    return 0;
}

int ISP_DNRDataArrangeMode(ISP_HAL_HANDLE hnd, IspDNRDataArrange_e eArrangeMode)
{
    ISP_RegWM(*(void **)((int)hnd + 0x54),0,(u16)(eArrangeMode != eIspDNRBlockMode),1);
    ISP_RegWM(*(void **)((int)hnd + 0x4c),10,(u16)(eArrangeMode == eIspDNRBlockMode),1);
    return 0;
}

int ISP_DNRSetBlockWidth(ISP_HAL_HANDLE hnd, IspDNRBlockWidth_e eBlockWidth)
{
    ISP_RegWM(*(void **)((int)hnd + 0x54),0,(u16)(eBlockWidth != eIspDNRBlock_128),2);
    return 0;
}

int ISP_DNRDramRowMode(ISP_HAL_HANDLE hnd, IspDNRDramRowMode_e eRowMode)
{
    ISP_RegWM(*(void **)((int)hnd + 0x54),0,(u16)(eRowMode != eIspDNRDramRow_2K),4);
    return 0;
}

int ISP_DNRBlockHorizontalCnt(ISP_HAL_HANDLE hnd, short unsigned int u16BlockCnt)
{
    if (0x3e < u16BlockCnt)
    {
        u16BlockCnt = 0x3f;
    }
    ISP_RegWM(*(void **)((int)hnd + 0x54),0x1c,u16BlockCnt,0x3f);
    return 0;
}

inline int ISP_DNR_SelectPosition(ISP_HAL_HANDLE hnd, MS_BOOL bEnable, ISP_DNR_PATH_SEL eDnrSel)
{
    return 0;
}

unsigned int HalIsp_3DNR_CalRefBufSize(unsigned int nWidth, unsigned int nHeight, IspDNRDataArrange_e eDataMode, IspDNRBitDepth_e eBitDepth, IspDNRDramRowMode_e eRowNum, IspDNRBlockWidth_e eBlockWidth)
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
            nRetReqSize = ((nWidth + 63) / 64) * ((((nHeight + 1) / 2) + 31) / 32) * 0x1000;
        else
            nRetReqSize = ((nWidth + 39) / 40) * ((((nHeight + 1) / 2) + 31) / 32) * 0x1000;
    }

    return nRetReqSize;
}

unsigned int HalIsp_3DNR_CalHistBufSize(unsigned int nWidth, unsigned int nHeight, IspDNRPreHistDS_e ePreHistDS)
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

int ISP_IMI_Enable(ISP_HAL_HANDLE hnd, MS_BOOL bEn)
{
    return 0;
}

int ISP_IMI_ReservedSize(void)
{
    return 0;
}

int ISP_ROTEngineEnable(ISP_HAL_HANDLE hnd, MS_BOOL enable)
{
    isp_handle_t *handle = (isp_handle_t *)hnd;

    ISP_REG_WM(handle->isp0_cfg, ISP0_REG_ISP_ROT_CLK_EN, enable);

    return 0;
}

int ISP_ROTEngineSWReset(ISP_HAL_HANDLE hnd, MS_BOOL reset)
{
    ISP_RegWM(*(void **)hnd,0x10,(u16)(reset == 0),4);
    return 0;
}

int ISP_ROTRDMAEnable(ISP_HAL_HANDLE hnd, MS_BOOL enable)
{
    isp_handle_t *handle = (isp_handle_t *)hnd;

    ISP_REG_WM(handle->rot_cfg, ROT_REG_ROT_RDMA_EN, enable);

    return 0;
}

int ISP_ROTSetRDMARingMode(ISP_HAL_HANDLE hnd, MS_BOOL enable, unsigned char u8BufNum)
{
    isp_handle_t *handle = (isp_handle_t *)hnd;

    ISP_REG_WM(handle->rot_cfg, ROT_REG_RDMA_RING_MD, enable);

    if (u8BufNum == 0)
        u8BufNum = 1;

    ISP_REG_WM(handle->rot_cfg, ROT_REG_RDMA_IDX_MD, ((u8BufNum - 1) > 3) ? 3 : (u8BufNum - 1));

    return 0;
}

int ISP_ROTBitDepth(ISP_HAL_HANDLE hnd, IspDNRBitDepth_e rot_bit_depth, short unsigned int u16Width)
{
    isp_handle_t *handle = (isp_handle_t *)hnd;
    u16 u16ReadCnt;

    if (rot_bit_depth != eIspDNRBitDepth_8)
    {
        if (rot_bit_depth != eIspDNRBitDepth_12)
            return -1;
        ISP_REG_WM(handle->rot_cfg, ROT_REG_ROT_DATA_TYPE, 0);
        u16ReadCnt = (u16Width + 4) / 5;
    }
    else
    {
        ISP_REG_WM(handle->rot_cfg, ROT_REG_ROT_DATA_TYPE, 1);
        u16ReadCnt = (u16Width + 7) / 8;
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

int ISP_ROTSetRDMABaseAddr(ISP_HAL_HANDLE hnd, unsigned int *pu32AddrBase, MS_BOOL bRingEn)
{
    isp_handle_t *handle = (isp_handle_t *)hnd;
    u32 u32Addr;

    if (bRingEn)
    {
        u32Addr = pu32AddrBase[0] >> 4;
        ISP_REG_WM(handle->rot_cfg, ROT_REG_RDMA_BASE_ADR_0, u32Addr & 0xFFFF);
        ISP_REG_WM(handle->rot_cfg, ROT_REG_RDMA_BASE_ADR_0_1, (u32Addr >> 16) > 0xFFF ? 0xFFF : (u32Addr >> 16));
        u32Addr = pu32AddrBase[1] >> 4;
        ISP_REG_WM(handle->rot_cfg, ROT_REG_RDMA_BASE_ADR_1, u32Addr & 0xFFFF);
        ISP_REG_WM(handle->rot_cfg, ROT_REG_RDMA_BASE_ADR_1_1, (u32Addr >> 16) > 0xFFF ? 0xFFF : (u32Addr >> 16));
        u32Addr = pu32AddrBase[2] >> 4;
        ISP_REG_WM(handle->rot_cfg, ROT_REG_RDMA_BASE_ADR_2, u32Addr & 0xFFFF);
        ISP_REG_WM(handle->rot_cfg, ROT_REG_RDMA_BASE_ADR_2_1, (u32Addr >> 16) > 0xFFF ? 0xFFF : (u32Addr >> 16));
        u32Addr = pu32AddrBase[3] >> 4;
        ISP_REG_WM(handle->rot_cfg, ROT_REG_RDMA_BASE_ADR_3, u32Addr & 0xFFFF);
        ISP_REG_WM(handle->rot_cfg, ROT_REG_RDMA_BASE_ADR_3_1, (u32Addr >> 16) > 0xFFF ? 0xFFF : (u32Addr >> 16));
    }
    else
    {
        u32Addr = pu32AddrBase[0] >> 4;
        ISP_REG_WM(handle->rot_cfg, ROT_REG_RDMA_BASE_ADR_0, u32Addr & 0xFFFF);
        ISP_REG_WM(handle->rot_cfg, ROT_REG_RDMA_BASE_ADR_0_1, (u32Addr >> 16) > 0xFFF ? 0xFFF : (u32Addr >> 16));
    }

    return 0;
}

int ISP_ROTRdmaHBlanking(ISP_HAL_HANDLE hnd, short unsigned int u16HBlanking)
{
    isp_handle_t *handle = (isp_handle_t *)hnd;

    ISP_REG_WM(handle->rot_cfg, ROT_REG_RDMA_HBLK, (u16HBlanking > 0xFFF) ? 0xFFF : u16HBlanking);

    return 0;
}

int ISP_ROTSetFramePeriod(ISP_HAL_HANDLE hnd, unsigned int frame_period_by_us, short unsigned int u16InWidth, short unsigned int u16InHeight)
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

int ISP_ROTSetInputImageResolution(ISP_HAL_HANDLE hnd, short unsigned int u16Width, short unsigned int u16Height)
{
    ISP_RegWM(*(void **)((int)hnd + 0xa0),0x22, (u16)((u32)((int)((u64)u16Width * 0xcccccccd >> 0x20) << 0xc) >> 0x10),0xfff);
    return 0;
}

int ISP_ROTGetInputImageResolution(ISP_HAL_HANDLE hnd, short unsigned int *u16Width, short unsigned int *u16Height)
{
    u16 uVar1;
    u16 uVar2;

    uVar2 = HalIspReadRegWithBankAddr(0x130438);
    *u16Width = uVar2;
    uVar2 = HalIspReadRegWithBankAddr(0x13043a);
    *u16Height = uVar2;
    if ((*(volatile u32 *)(*(int *)((int)hnd + 0xa0) + 0x14) & 3) == 2)
    {
        uVar1 = *u16Width;
        *u16Width = uVar2;
        *u16Height = uVar1;
    }
    return 0;
}

int ISP_ROTRDMAMiuReqNum(ISP_HAL_HANDLE hnd, unsigned char u8ReqNum)
{
    isp_handle_t *handle = (isp_handle_t *)hnd;

    if (u8ReqNum == 0)
        u8ReqNum = 1;
    else if (u8ReqNum > 0x40)
        u8ReqNum = 0x40;
    ISP_RegWM((void *)handle->rot_cfg, 0x38, u8ReqNum, 0x7f);

    return 0;
}

int ISP_ROTRDMAMiuReqCycle(ISP_HAL_HANDLE hnd, unsigned char u8ReqCycle)
{
    isp_handle_t *handle = (isp_handle_t *)hnd;

    ISP_REG_WM(handle->rot_cfg, ROT_REG_MIU_REQ_CYCLE, u8ReqCycle);

    return 0;
}

short unsigned int ISP_ROTGetOutputLineCnt(ISP_HAL_HANDLE hnd)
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

int ISP_MotionSetBaseAddr(ISP_HAL_HANDLE hnd, unsigned int *pu32WdmaAddrBase, unsigned int *pu32RdmaAddrBase, MS_BOOL bRingEn)
{
    isp_handle_t *handle = (isp_handle_t *)hnd;
    u32 u32Addr;

    if (bRingEn)
    {
        u32Addr = pu32WdmaAddrBase[0] >> 4;        ISP_REG_WM(handle->rot_cfg, ROT_REG_MOT_BASE_ADR_0, u32Addr & 0xFFFF);
        ISP_REG_WM(handle->rot_cfg, ROT_REG_MOT_BASE_ADR_0_1, (u32Addr >> 16) > 0xFFF ? 0xFFF : (u32Addr >> 16));
        u32Addr = pu32WdmaAddrBase[1] >> 4;
        ISP_REG_WM(handle->rot_cfg, ROT_REG_MOT_BASE_ADR_1, u32Addr & 0xFFFF);
        ISP_REG_WM(handle->rot_cfg, ROT_REG_MOT_BASE_ADR_1_1, (u32Addr >> 16) > 0xFFF ? 0xFFF : (u32Addr >> 16));
        u32Addr = pu32WdmaAddrBase[2] >> 4;
        ISP_REG_WM(handle->rot_cfg, ROT_REG_MOT_BASE_ADR_2, u32Addr & 0xFFFF);
        ISP_REG_WM(handle->rot_cfg, ROT_REG_MOT_BASE_ADR_2_1, (u32Addr >> 16) > 0xFFF ? 0xFFF : (u32Addr >> 16));
        u32Addr = pu32WdmaAddrBase[3] >> 4;
        ISP_REG_WM(handle->rot_cfg, ROT_REG_MOT_BASE_ADR_3, u32Addr & 0xFFFF);
        ISP_REG_WM(handle->rot_cfg, ROT_REG_MOT_BASE_ADR_3_1, (u32Addr >> 16) > 0xFFF ? 0xFFF : (u32Addr >> 16));
    }
    else
    {
        u32Addr = pu32WdmaAddrBase[0] >> 4;        ISP_REG_WM(handle->rot_cfg, ROT_REG_MOT_BASE_ADR_0, u32Addr & 0xFFFF);
        ISP_REG_WM(handle->rot_cfg, ROT_REG_MOT_BASE_ADR_0_1, (u32Addr >> 16) > 0xFFF ? 0xFFF : (u32Addr >> 16));
        u32Addr = pu32RdmaAddrBase[0] >> 4;
        ISP_REG_WM(handle->rot_cfg, ROT_REG_MOT_BASE_ADR_1, u32Addr & 0xFFFF);
        ISP_REG_WM(handle->rot_cfg, ROT_REG_MOT_BASE_ADR_1_1, (u32Addr >> 16) > 0xFFF ? 0xFFF : (u32Addr >> 16));
    }

    return 0;
}

int ISP_MotionWdmaMiuReqNum(ISP_HAL_HANDLE hnd, unsigned char u8ReqNum)
{
    isp_handle_t *handle = (isp_handle_t *)hnd;

    if (u8ReqNum == 0)
        u8ReqNum = 1;
    else if (u8ReqNum > 0x40)
        u8ReqNum = 0x40;
    ISP_RegWM((void *)handle->rot_cfg, 0x72, u8ReqNum, 0x7f);

    return 0;
}

int ISP_MotionWdmaMiuReqCycle(ISP_HAL_HANDLE hnd, unsigned char u8ReqCycle)
{
    isp_handle_t *handle = (isp_handle_t *)hnd;

    ISP_REG_WM(handle->rot_cfg, ROT_REG_MOT_WDMA_REQ_CYCLE, u8ReqCycle);

    return 0;
}

int ISP_MotionRdmaMiuReqNum(ISP_HAL_HANDLE hnd, unsigned char u8ReqNum)
{
    isp_handle_t *handle = (isp_handle_t *)hnd;

    if (u8ReqNum == 0)
        u8ReqNum = 1;
    else if (u8ReqNum > 0x40)
        u8ReqNum = 0x40;
    ISP_RegWM((void *)handle->rot_cfg, 0x76, u8ReqNum, 0x7f);

    return 0;
}

int ISP_MotionRdmaMiuReqCycle(ISP_HAL_HANDLE hnd, unsigned char u8ReqCycle)
{
    isp_handle_t *handle = (isp_handle_t *)hnd;

    ISP_REG_WM(handle->rot_cfg, ROT_REG_MOT_RDMA_REQ_CYCLE, u8ReqCycle);

    return 0;
}

unsigned int ISP_MotionCalRefBufSize(unsigned int nWidth, unsigned int nHeight)
{
    return (((nWidth >> 1) + 4 >> 2) + 0xf >> 4) * ((nHeight + 7 >> 3) + 0x1f >> 5) * 0x2000;
}

MS_BOOL ISP_NE_IsSupported(void)
{
    return 0;
}

unsigned int ISP_NE_CalRefBufSize(unsigned int nWidth, unsigned int nHeight)
{
    return 0;
}

int ISP_NE_Enable(ISP_HAL_HANDLE hnd, MS_BOOL enable)
{
    return 0;
}

void ISP_WDRSetWdrMloadBuffer(ISP_HAL_HANDLE hnd, unsigned int u32Buffer)
{
    isp_handle_t *handle = (isp_handle_t *)hnd;
    u32 u32Addr = u32Buffer >> 4;

    ISP_REG_WM(handle->isp_wdr1_cfg, WDR1_REG_WDR_FIR_MIU_ADDR, u32Addr & 0xFFFF);
    ISP_REG_WM(handle->isp_wdr1_cfg, WDR1_REG_WDR_FIR_MIU_ADDR_1, (u32Addr >> 16) & 0x7FF);
}

void ISP_WDRSetWdrGlobalSize(ISP_HAL_HANDLE hnd, short unsigned int u16Width, short unsigned int u16Height)
{
    isp_handle_t *handle = (isp_handle_t *)hnd;

    ISP_REG_WM(handle->isp_wdr1_cfg, WDR1_REG_WDR_FRAMEW_M1_LOCAL, u16Width - 1);
    ISP_REG_WM(handle->isp_wdr1_cfg, WDR1_REG_WDR_FRAMEH_M1_LOCAL, u16Height - 1);
}

void ISP_WDRSetWdrLocalSize(ISP_HAL_HANDLE hnd, short unsigned int u16Width, short unsigned int u16Height)
{
    int iVar1;
    u32 uVar2;
    u32 uVar3;
    int iVar4;

    uVar3 = (u32)u16Height;
    uVar2 = (u32)u16Width;
    ISP_WDRSetWdrGlobalSize(hnd,u16Width,u16Height);
    if (uVar2 < uVar3)
    {
        ISP_RegWM(*(void **)((int)hnd + 0x3c),0x10,0xf,0x1f00);
        iVar1 = (int)(uVar3 + 0xf) >> 4;
        iVar4 = ((int)(uVar2 + iVar1 + -1) / (int)(iVar1));
        uVar3 = iVar4 - 1U & 0xffff;
        if (uVar3 < 8)
        {
            uVar3 = 8;
        }
        else if (0xe < uVar3)
        {
            uVar3 = 0xf;
        }
        ISP_RegWM(*(void **)((int)hnd + 0x3c),0x10,(u16)uVar3,0x1f);
        iVar4 = ((int)(uVar2 + uVar3) / (int)(uVar3 + 1));
        ISP_RegWM(*(void **)((int)hnd + 0x3c),0xc,(u16)iVar4,0xfff);
        ISP_RegWM(*(void **)((int)hnd + 0x3c),0xe,(u16)iVar1,0xfff);
    }
    else
    {
        ISP_RegWM(*(void **)((int)hnd + 0x3c),0x10,0xf,0x1f);
        iVar4 = (int)(uVar2 + 0xf) >> 4;
        iVar1 = ((int)(uVar3 + iVar4 + -1) / (int)(iVar4));
        uVar2 = iVar1 - 1U & 0xffff;
        if (uVar2 < 8)
        {
            uVar2 = 8;
        }
        else if (0xe < uVar2)
        {
            uVar2 = 0xf;
        }
        ISP_RegWM(*(void **)((int)hnd + 0x3c),0x10,(u16)uVar2,0x1f00);
        ISP_RegWM(*(void **)((int)hnd + 0x3c),0xc,(u16)iVar4,0xfff);
        iVar1 = ((int)(uVar3 + uVar2) / (int)(uVar2 + 1));
        ISP_RegWM(*(void **)((int)hnd + 0x3c),0xe,(u16)iVar1,0xfff);
    }
    iVar4 = ((int)(0x10000) / (int)(iVar4));
    ISP_RegWM(*(void **)((int)hnd + 0x3c),0x12,(u16)iVar4,0x1fff);
    iVar1 = ((int)(0x10000) / (int)(iVar1));
    ISP_RegWM(*(void **)((int)hnd + 0x3c),0x14,(u16)iVar1,0x1fff);
}

void ISP_WDRSetWdrLocalSizeEX(ISP_HAL_HANDLE hnd, short unsigned int u16Width, short unsigned int u16Height, unsigned char u8BoxNum, unsigned char u8BoxToWinRatio)
{
    isp_handle_t *handle = (isp_handle_t *)hnd;
    u16 u16temp;
    u8 u8Mode;
    u8 u8BoxNumSet[3][4][2] = {{{8, 5}, {16, 9}, {24, 14}, {30, 17}}, {{4, 3}, {8, 6}, {16, 12}, {24, 18}}, {{4, 4}, {8, 8}, {16, 16}, {24, 24}}};

    u8BoxNum = (u8BoxNum == 0) ? 0 : (u8BoxNum > 4) ? 3 : u8BoxNum - 1;
    ISP_WDRSetWdrGlobalSize(hnd,u16Width,u16Height);
    if (u16Width >= u16Height)
    {
        u16temp = (u16Height + ((u16Width + 15) >> 4) - 1) / ((u16Width + 15) >> 4) - 1;
        u8Mode = (u16temp < 8) ? 0 : (u16temp > 15) ? 1 : 2;
        ISP_RegWM((void *)handle->isp_wdr1_cfg, 0x10, u8BoxNumSet[u8Mode][u8BoxNum][0] - 1, 0x1f);
        ISP_RegWM((void *)handle->isp_wdr1_cfg, 0xc, (u16Width + u8BoxNumSet[u8Mode][u8BoxNum][0] - 1) / u8BoxNumSet[u8Mode][u8BoxNum][0], 0xfff);
        ISP_RegWM((void *)handle->isp_wdr1_cfg, 0xe, handle->isp_wdr1_cfg->reg_wdr_boxw, 0xfff);
        ISP_RegWM((void *)handle->isp_wdr1_cfg, 0x10, (u16Height + (handle->isp_wdr1_cfg->reg_wdr_boxh >> 1)) / handle->isp_wdr1_cfg->reg_wdr_boxh - 1, 0x1f00);
    }
    else
    {
        u16temp = (u16Width + ((u16Height + 15) >> 4) - 1) / ((u16Height + 15) >> 4) - 1;
        u8Mode = (u16temp < 8) ? 0 : (u16temp > 15) ? 1 : 2;
        ISP_RegWM((void *)handle->isp_wdr1_cfg, 0x10, u8BoxNumSet[u8Mode][u8BoxNum][0] - 1, 0x1f00);
        ISP_RegWM((void *)handle->isp_wdr1_cfg, 0xe, (u16Height + u8BoxNumSet[u8Mode][u8BoxNum][0] - 1) / u8BoxNumSet[u8Mode][u8BoxNum][0], 0xfff);
        ISP_RegWM((void *)handle->isp_wdr1_cfg, 0xc, handle->isp_wdr1_cfg->reg_wdr_boxh, 0xfff);
        ISP_RegWM((void *)handle->isp_wdr1_cfg, 0x10, (u16Width + (handle->isp_wdr1_cfg->reg_wdr_boxw >> 1)) / handle->isp_wdr1_cfg->reg_wdr_boxw - 1, 0x1f);
    }
    ISP_RegWM((void *)handle->isp_wdr1_cfg, 0x12, 0x10000 / handle->isp_wdr1_cfg->reg_wdr_boxw, 0x1fff);
    ISP_RegWM((void *)handle->isp_wdr1_cfg, 0x14, 0x10000 / handle->isp_wdr1_cfg->reg_wdr_boxh, 0x1fff);
    ISP_RegWM((void *)handle->isp_wdr0_cfg, 0, handle->isp_wdr1_cfg->reg_wdr_boxw / u8BoxToWinRatio, 0x1ff);
    ISP_RegWM((void *)handle->isp_wdr0_cfg, 2, handle->isp_wdr1_cfg->reg_wdr_boxh / u8BoxToWinRatio, 0x1ff);
    ISP_RegWM((void *)handle->isp_wdr0_cfg, 4, 0x3fff / handle->isp_wdr0_cfg->reg_wdr_winw, 0xfff);
    ISP_RegWM((void *)handle->isp_wdr0_cfg, 6, 0x3fff / handle->isp_wdr0_cfg->reg_wdr_winh, 0xfff);
}

int ISP_WDRReadDefogStatis(ISP_HAL_HANDLE hnd, short unsigned int *pdefog_statis)
{
    u32 uVar1;
    int iVar2;

    if (pdefog_statis == NULL)
    {
        uVar1 = IspLogGetEn();
        if (uVar1 & 0x2)
        {
            CamOsPrintf("[%s] line:0x%d error.\n",__FUNCTION__,4513);
        }
        iVar2 = -1;
    }
    else
    {
        iVar2 = 0;
    }
    return iVar2;
}

int ISP_WDRMultipleFrameEnable(ISP_HAL_HANDLE hnd, MS_BOOL bEnable)
{
    u16 in_r2;

    if (bEnable < 2)
    {
        in_r2 = (u16)bEnable;
    }
    if (1 < bEnable)
    {
        in_r2 = 1;
    }
    ISP_RegWM(*(void **)((int)hnd + 0x3c),0,in_r2,0x20);
    return 0;
}

void ISP_SaveDebugValue(ISP_HAL_HANDLE hnd, short unsigned int value)
{
    isp_handle_t *handle = (isp_handle_t *)hnd;

    ISP_REG_WM(handle->isp_wdr0_cfg, WDR0_REG_DUMMY1, value);
}

int HalIspWriteRegWithBankAddr(unsigned int u32BankAddr, short unsigned int u16Value)
{
    u32 ulCurAddr;

    ulCurAddr = (u32BankAddr & 0xFFFFFF) << 1;
    *(volatile u16 *)(IspSysGetRegBase() + ulCurAddr) = u16Value;

    return 0;
}

short unsigned int HalIspReadRegWithBankAddr(unsigned int u32BankAddr)
{
    u32 ulCurAddr;
    u16 u16Value;

    ulCurAddr = (u32BankAddr & 0xFFFFFF) << 1;
    u16Value = *(volatile u16 *)(IspSysGetRegBase() + ulCurAddr);

    return u16Value;
}

unsigned int HalIspVif_GetHdrChOffset(void)
{
    return 4;
}

unsigned int HalIspVif_GetSensorMask(ISP_HAL_HANDLE hnd)
{
    u16 uVar1;
    u32 uVar2;

    uVar1 = HalIspReadRegWithBankAddr(0x130410);
    uVar2 = (u32)(uVar1 != 0);
    uVar1 = HalIspReadRegWithBankAddr(0x130490);
    if (uVar1 != 0)
    {
        uVar2 = uVar2 | 2;
    }
    return uVar2;
}

MS_BOOL HalIspVif_SensorMask(ISP_HAL_HANDLE hnd, unsigned int ch, MS_BOOL OnOff)
{
    MS_BOOL MVar1;
    u16 uVar2;
    u32 u32BankAddr;

    if (ch != 0)
    {
        if (ch != 1)
        {
            if ((IspLogGetEn() & 8) == 0)
                return 0;
            CamOsPrintf("[%s] err, over VIF chanel number \n", __FUNCTION__);
            return 0;
        }
        uVar2 = HalIspReadRegWithBankAddr(0x130490);
        MVar1 = (MS_BOOL)uVar2;
        u32BankAddr = 0x130490;
    }
    else
    {
        uVar2 = HalIspReadRegWithBankAddr(0x130410);
        MVar1 = (MS_BOOL)uVar2;
        u32BankAddr = 0x130410;
    }
    HalIspWriteRegWithBankAddr(u32BankAddr,OnOff);
    return MVar1;
}

MS_BOOL HalIspGetInputMask(ISP_HAL_HANDLE hnd, unsigned int ch)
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
            CamOsPrintf("[%s] error, incorrect ISP channel!!!\n", __func__);
    }

    return bCurVal;
}

MS_BOOL HalIspInputMask(ISP_HAL_HANDLE hnd, unsigned int ch, MS_BOOL OnOff)
{
    isp_hal_handle *handle = (isp_hal_handle *)hnd;
    MS_BOOL bCurVal = 0;

    if (ch == 0)
    {
        bCurVal = handle->isp0_cfg->reg_isp_p0_mask_status;
        ISP_REG_WM(handle->isp0_cfg, ISP0_REG_ISP_P0_MASK_FRAME_IN, OnOff > 1 ? 1 : OnOff);
    }
    else if (ch == 1)
    {
        bCurVal = handle->isp0_cfg->reg_isp_p1_mask_status;
        ISP_REG_WM(handle->isp0_cfg, ISP0_REG_ISP_P1_MASK_FRAME_IN, OnOff > 1 ? 1 : OnOff);
    }
    else
    {
        if (IspLogGetEn() & 0x8)
            CamOsPrintf("[%s] error, incorrect ISP channel!!!\n", __func__);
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

void HalIsp_ClrCmdqIrq(ISP_HAL_HANDLE hnd, unsigned int u32Event)
{
    isp_hal_handle *handle = (isp_hal_handle *)hnd;
    u32 u32ClearBit0 = 0;
    u32 u32ClearBit1 = 0;

    if (u32Event & 0x1)
        u32ClearBit0 |= 2;
    if (u32Event & 0x2)
        u32ClearBit0 |= 0x80;
    if (u32Event & 0x4)
        u32ClearBit1 |= 0x400;
    if (u32Event & 0x8)
        u32ClearBit1 |= 0x100;
    if (u32Event & 0x40)
        u32ClearBit0 |= 0x8000;
    if (u32Event & 0x80)
        u32ClearBit1 |= 0x40;
    if (u32Event & 0x100)
        u32ClearBit1 |= 0x80;
    if (u32ClearBit1)
        ISP_RegWM((void *)handle->isp0_cfg, 0xa4, u32ClearBit1, 0xffff);
    if (u32ClearBit0)
        ISP_RegWM((void *)handle->isp0_cfg, 0xac, u32ClearBit0, 0xffff);
}

void HalIsp_MaskCmdqIrq(ISP_HAL_HANDLE hnd, unsigned int u32Event, MS_BOOL bEn)
{
    u16 uVar1;
    u16 uVar2;

    if ((u32Event & 1) == 0)
    {
        uVar2 = 0;
    }
    else
    {
        uVar2 = 2;
    }
    if ((int)(u32Event << 0x1e) < 0)
    {
        uVar2 = uVar2 | 0x80;
    }
    if ((u32Event & 4) == 0)
    {
        uVar1 = 0;
    }
    else
    {
        uVar1 = 0x400;
    }
    if ((int)(u32Event << 0x1c) < 0)
    {
        uVar1 = uVar1 | 0x100;
    }
    if ((int)(u32Event << 0x19) < 0)
    {
        uVar2 = uVar2 | 0x8000;
    }
    if ((int)(u32Event << 0x18) < 0)
    {
        uVar1 = uVar1 | 0x40;
    }
    if ((int)(u32Event << 0x17) < 0)
    {
        uVar1 = uVar1 | 0x80;
    }
    if (bEn == 0)
    {
        uVar1 = ~uVar1;
        uVar2 = ~uVar2;
    }
    else
    {
        uVar2 = 0xffff;
        uVar1 = 0xffff;
    }
    ISP_RegWM(*(void **)hnd,0xa0,uVar1,0xffff);
    ISP_RegWM(*(void **)hnd,0xa8,uVar2,0xffff);
}

void HalIsp_GetMaskCmdqIrq(ISP_HAL_HANDLE hnd, short unsigned int *pu16Mask0, short unsigned int *pu16Mask1)
{
    *pu16Mask0 = (u16)*(volatile u32 *)(*(int *)hnd + 0x140);
    *pu16Mask1 = (u16)*(volatile u32 *)(*(int *)hnd + 0x150);
}

void HalIsp_ForceCmdqIrq(ISP_HAL_HANDLE hnd, unsigned int u32Event, MS_BOOL bEn)
{
    isp_hal_handle *handle = (isp_hal_handle *)hnd;
    u32 u32ForceBit0 = 0;
    u32 u32ForceBit1 = 0;

    if (u32Event & 0x1)
        u32ForceBit0 |= bEn ? 2 : 0;
    if (u32Event & 0x2)
        u32ForceBit0 |= bEn ? 0x80 : 0;
    if (u32Event & 0x4)
        u32ForceBit1 |= bEn ? 0x400 : 0;
    if (u32Event & 0x8)
        u32ForceBit1 |= bEn ? 0x100 : 0;
    if (u32Event & 0x40)
        u32ForceBit0 |= bEn ? 0x8000 : 0;
    if (u32Event & 0x80)
        u32ForceBit1 |= bEn ? 0x40 : 0;
    if (u32Event & 0x100)
        u32ForceBit1 |= bEn ? 0x80 : 0;
    if (u32Event & 0x18c)
        ISP_RegWM((void *)handle->isp0_cfg, 0xa2, u32ForceBit1, 0xffff);
    if (u32Event & 0x43)
        ISP_RegWM((void *)handle->isp0_cfg, 0xaa, u32ForceBit0, 0xffff);
}

void HalIsp_PollCmdqIrq(ISP_HAL_HANDLE hnd, unsigned int u32Event, unsigned int u32PollTime)
{
    isp_hal_handle *handle = (isp_hal_handle *)hnd;
    u32 u32PollBit = 0;
    u32 u32PollRegOffset = 0;

    if (u32Event & 0x1)
    {
        u32PollRegOffset = 0xae;
        u32PollBit = 2;
    }
    else if (u32Event & 0x2)
    {
        u32PollRegOffset = 0xae;
        u32PollBit = 0x80;
    }
    else if (u32Event & 0x4)
    {
        u32PollRegOffset = 0xa6;
        u32PollBit = 0x400;
    }
    else if (u32Event & 0x8)
    {
        u32PollRegOffset = 0xa6;
        u32PollBit = 0x100;
    }
    else if (u32Event & 0x10)
    {
        u32PollRegOffset = 0xba;
        u32PollBit = 2;
    }
    else if (u32Event & 0x20)
    {
        u32PollRegOffset = 0x14;
        u32PollBit = 2;
    }
    else if (u32Event & 0x80)
    {
        u32PollRegOffset = 0xa6;
        u32PollBit = 0x40;
    }
    else if (u32Event & 0x100)
    {
        u32PollRegOffset = 0xa6;
        u32PollBit = 0x80;
    }
    if (handle->pIspHalRegCmdQ)
    {
        if (u32Event & 0x20)
            handle->pIspHalRegCmdQ->RegPollWait(handle->pIspHalRegCmdQ, u32PollRegOffset + (IspSysRegV2R((void *)handle->mload_cfg) >> 1), 0, u32PollBit, u32PollTime);
        else
            handle->pIspHalRegCmdQ->RegPollWait(handle->pIspHalRegCmdQ, u32PollRegOffset + (IspSysRegV2R((void *)handle->isp0_cfg) >> 1), u32PollBit, u32PollBit, u32PollTime);
    }
}

unsigned int HalIsp_GetCmdqBuffSizePerFrame(void)
{
    return 0x7000;
}

int ISP_GetIpCmdsqTrigBusId(ISP_HAL_HANDLE hnd, unsigned int u32Event)
{
    return -1;
}

int ISP_SetRdmaFenceID(ISP_HAL_HANDLE hnd, IspDmaId_e id, short unsigned int nFenceID)
{
    volatile iNfinity6b0_reg_isp_dma1 *dma = ISP_RDMABase(hnd, id);
    u16 nPreFenceID = ISP_GetRdmaFenceID(hnd, id);

    ISP_REG_WM(dma, DMA1_REG_ISP_RDMA_DUMMY, nFenceID);

    return nPreFenceID;
}

short unsigned int ISP_GetRdmaFenceID(ISP_HAL_HANDLE hnd, IspDmaId_e id)
{
    volatile iNfinity6b0_reg_isp_dma1 *dma = ISP_RDMABase(hnd, id);

    if (dma)
        return dma->reg_isp_rdma_dummy;

    return 0;
}

int ISP_SetDebugFenceID(ISP_HAL_HANDLE hnd, short unsigned int id, short unsigned int nFenceID)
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
    default:
        break;
    }

    return nPreFenceID;
}

short unsigned int ISP_GetDebugFenceID(ISP_HAL_HANDLE hnd, short unsigned int id)
{
    isp_hal_handle *handle = (isp_hal_handle *)hnd;
    u16 u16FenceID = 0;

    switch (id)
    {
        case 0:
            u16FenceID = handle->isp0_cfg->reg_isp_dummy0;
            break;
        case 1:
            u16FenceID = handle->isp0_cfg->reg_isp_dummy1;
            break;
        case 2:
            u16FenceID = handle->isp0_cfg->reg_isp_dummy2;
            break;
        case 3:
            u16FenceID = handle->isp0_cfg->reg_isp_dummy3;
            break;
        case 4:
            u16FenceID = handle->isp0_cfg->reg_isp_dummy4;
            break;
        case 5:
            u16FenceID = handle->isp0_cfg->reg_isp_dummy5;
            break;
        case 6:
            u16FenceID = handle->isp0_cfg->reg_isp_dummy6;
            break;
        case 7:
            u16FenceID = handle->isp0_cfg->reg_isp_dummy7;
            break;
        default:
            break;
    }
    return u16FenceID;
}

int ISP_WaitIspInputLineCount(ISP_HAL_HANDLE hnd, short unsigned int nTargetX64)
{
    return 0;
}

int HalIsp_IsHwPost3DNR(void)
{
    return 1;
}

int HalIsp_HwStatisticsMemSize(void)
{
    return 81216;
}

void HalIsp_HwStatisticsBuffAddrAssign(ISP_HAL_HANDLE hnd, void *pVirtAddr, unsigned int u32PhysAddr)
{
    if ((pVirtAddr != NULL) && (u32PhysAddr != 0))
    {
        *(void **)((int)hnd + 0xa8) = pVirtAddr;
        ISP_AE_SetStatsBuf(hnd,u32PhysAddr);
        ISP_AWB_SetStatsBuf(hnd,u32PhysAddr + 0x1000);
        ISP_HISTO_SetStatsBuf(hnd,u32PhysAddr + 0x9700);
        ISP_AF_SetStatsBuf(hnd,u32PhysAddr + 0x9900);
        ISP_RGBIR_SetStatsBuf(hnd,u32PhysAddr + 0x13b00);
        return;
    }
}

unsigned int HalIsp_HwStatisticsGetSizeAE(void)
{
    return 0x1000;
}

unsigned int HalIsp_HwStatisticsGetSizeAWB(void)
{
    return 0x8700;
}

unsigned int HalIsp_HwStatisticsGetSizeHisto(void)
{
    return 0x200;
}

unsigned int HalIsp_HwStatisticsGetSizeAF(void)
{
    return 0x1b00;
}

unsigned int HalIsp_HwStatisticsGetSizeRGBIR(void)
{
    return 0x200;
}

unsigned int HalIsp_HwStatisticsGetBuffInfoAE(ISP_HAL_HANDLE hnd, unsigned int nAeIndex)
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

unsigned int HalIsp_HwStatisticsGetBuffInfoAWB(ISP_HAL_HANDLE hnd, unsigned int nAwbIndex)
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

unsigned int HalIsp_HwStatisticsGetBuffInfoHisto(ISP_HAL_HANDLE hnd, unsigned int nHistoIndex)
{
    if (((hnd != (ISP_HAL_HANDLE)0x0) && (*(int *)((int)hnd + 0xa8) != 0)) && (nHistoIndex != 1))
    {
        return *(int *)((int)hnd + 0xa8) + 0x9700;
    }
    return 0;
}

unsigned int HalIsp_HwStatisticsGetBuffInfoAF(ISP_HAL_HANDLE hnd, unsigned int nAfIndex)
{
    isp_hal_handle *handle = (isp_hal_handle *)hnd;

    if (handle && handle->ptHwStatisticsIpMemLayout)
        return (u32)handle->ptHwStatisticsIpMemLayout->af;

    return 0;
}

unsigned int HalIsp_HwStatisticsGetBuffInfoRGBIR(ISP_HAL_HANDLE hnd, unsigned int nRgbirIndex)
{
    isp_hal_handle *handle = (isp_hal_handle *)hnd;

    if (handle && handle->ptHwStatisticsIpMemLayout)
        return (u32)handle->ptHwStatisticsIpMemLayout->rgbir;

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
    return 0x9700;
}

unsigned int HalIsp_HwStatisticsGetOffsetAF(unsigned int nAfIndex)
{
    return offsetof(HalIspStaticMem_t, af);
}

unsigned int HalIsp_HwStatisticsGetOffsetRGBIR(unsigned int nRgbirIndex)
{
    return offsetof(HalIspStaticMem_t, rgbir);
}

int HalIsp_AWB_StatisticSrcConfig(ISP_HAL_HANDLE hnd, IspInOutAttr_t *ptIspInOutAttr, ISP_AWB_SOURCE_SELECT eAwbSrcSel, RECT_t *ptAwbCrop)
{
    RECT_t *pRVar1;
    MS_U32 *pMVar2;

    ISP_AWB_SourceSelect(hnd,eAwbSrcSel);
    pRVar1 = &ptIspInOutAttr->tAwbWinCrop;
    do
    {
        pMVar2 = &pRVar1->y;
        ptAwbCrop->x = pRVar1->x;
        pRVar1 = (RECT_t *)pMVar2;
        ptAwbCrop = (RECT_t *)&ptAwbCrop->y;
    } while ((RECT_t *)pMVar2 != &ptIspInOutAttr->tAeWinCropMax);
    return 0;
}

void HalIsp_3A_StatisticConfig(ISP_HAL_HANDLE hnd, IspInOutAttr_t *ptIspInOutAttr, RECT_t *ptAeCrop, RECT_t *ptAwbCrop, unsigned int *pu32HistoInWidth, unsigned int *pu32HistoInHeight, unsigned int *pu32AfInWidth, unsigned int *pu32AfInHeight)
{
    MS_U32 *pMVar2;
    RECT_t *pRVar3;
    RECT_t *pRVar4;
    u32 uVar5;
    MS_U32 MVar6;
    RECT_t *pRVar7;
    ISP_AF_SOURCE_SELECT eSource;
    ISP_AWB_SOURCE_SELECT eSource_00;
    ISP_AE_SOURCE_SELECT eSource_01;

    ISP_Gamma16to12_Enable(hnd,ptIspInOutAttr->bGamma16to12Enable);
    ISP_AE_SetIntBlockRowNum(hnd,0x1d);
    if (ptIspInOutAttr->bIsEnableHdrPipe != 0)
    {
        eSource = AF_SOURCE_FROM_P1_OBC_BF_HDR;
        ISP_IQ_WBG_LSC_ALSC_SrcSel(hnd,0);
        eSource_01 = AE_SOURCE_FROM_P1_WBG_BF_HDR;
        eSource_00 = AWB_SOURCE_P1_OBC_BF_HDR;
    }
    else
    {
        eSource = AF_SOURCE_FROM_P0_OBC_BF_HDR;
        ISP_IQ_WBG_LSC_ALSC_SrcSel(hnd,1);
        eSource_00 = AWB_SOURCE_P0_ALSC_AF_HDR;
        eSource_01 = AE_SOURCE_FROM_P0_WBG_AF_HDR;
    }
    ISP_AE_SourceSelect(hnd,eSource_01);
    ISP_AWB_SourceSelect(hnd,eSource_00);
    ISP_HISTO_SourceSelect(hnd,eSource_01);
    ISP_AF_SourceSelect(hnd,eSource);
    uVar5 = 1 << (eSource_01 - AE_SOURCE_FROM_P0_OBC_BF_HDR & 0xff);
    if ((uVar5 & 0x33) != 0)
    {
        if (((ptIspInOutAttr->tAeWinCropMax).w == 0) && ((ptIspInOutAttr->tAeWinCropMax).h == 0))
        {
            (ptIspInOutAttr->tAeWinCropMax).x = 0;
            (ptIspInOutAttr->tAeWinCropMax).y = 0;
            (ptIspInOutAttr->tAeWinCropMax).w = (ptIspInOutAttr->tCrop).w;
            (ptIspInOutAttr->tAeWinCropMax).h = (ptIspInOutAttr->tCrop).h;
            pRVar3 = &ptIspInOutAttr->tAeWinCropMax;
            pRVar4 = &ptIspInOutAttr->tAeWinCrop;
            do
            {
                pMVar2 = &pRVar3->y;
                pRVar4->x = pRVar3->x;
                pRVar3 = (RECT_t *)pMVar2;
                pRVar4 = (RECT_t *)&pRVar4->y;
            } while ((RECT_t *)pMVar2 != &ptIspInOutAttr->tAwbWinCropMax);
        }
    }
    else if ((((uVar5 & 0xc) != 0) && ((ptIspInOutAttr->tAeWinCropMax).w == 0)) && ((ptIspInOutAttr->tAeWinCropMax).h == 0))
    {
        (ptIspInOutAttr->tAeWinCropMax).x = 0;
        (ptIspInOutAttr->tAeWinCropMax).y = 0;
        (ptIspInOutAttr->tAeWinCropMax).w = ptIspInOutAttr->u16IQWidth;
        (ptIspInOutAttr->tAeWinCropMax).h = ptIspInOutAttr->u16IQHeight;
        pRVar3 = &ptIspInOutAttr->tAeWinCropMax;
        pRVar4 = &ptIspInOutAttr->tAeWinCrop;
        do
        {
            pMVar2 = &pRVar3->y;
            pRVar4->x = pRVar3->x;
            pRVar3 = (RECT_t *)pMVar2;
            pRVar4 = (RECT_t *)&pRVar4->y;
        } while ((RECT_t *)pMVar2 != &ptIspInOutAttr->tAwbWinCropMax);
    }
    pRVar3 = &ptIspInOutAttr->tAwbWinCrop;
    pRVar4 = &ptIspInOutAttr->tAeWinCrop;
    do
    {
        pMVar2 = &pRVar4->y;
        ptAeCrop->x = pRVar4->x;
        pRVar4 = (RECT_t *)pMVar2;
        ptAeCrop = (RECT_t *)&ptAeCrop->y;
    } while ((RECT_t *)pMVar2 != pRVar3);
    if (eSource_00 != AWB_SOURCE_P0_ALSC_AF_HDR)
    {
        if (((eSource_00 == AWB_SOURCE_P1_OBC_BF_HDR) && ((ptIspInOutAttr->tAwbWinCropMax).w == 0)) && ((ptIspInOutAttr->tAwbWinCropMax).h == 0))
        {
            (ptIspInOutAttr->tAwbWinCropMax).x = 0;
            (ptIspInOutAttr->tAwbWinCropMax).y = 0;
            (ptIspInOutAttr->tAwbWinCropMax).w = (ptIspInOutAttr->tCrop).w;
            (ptIspInOutAttr->tAwbWinCropMax).h = (ptIspInOutAttr->tCrop).h;
            pRVar4 = &ptIspInOutAttr->tAwbWinCropMax;
            pRVar7 = pRVar3;
            do
            {
                pMVar2 = &pRVar4->y;
                pRVar7->x = pRVar4->x;
                pRVar4 = (RECT_t *)pMVar2;
                pRVar7 = (RECT_t *)&pRVar7->y;
            } while (pMVar2 != &ptIspInOutAttr->eSnrBayerID);
        }
    }
    else if (((ptIspInOutAttr->tAwbWinCropMax).w == 0) && ((ptIspInOutAttr->tAwbWinCropMax).h == 0))
    {
        (ptIspInOutAttr->tAwbWinCropMax).x = 0;
        (ptIspInOutAttr->tAwbWinCropMax).y = 0;
        (ptIspInOutAttr->tAwbWinCropMax).w = ptIspInOutAttr->u16IQWidth;
        (ptIspInOutAttr->tAwbWinCropMax).h = ptIspInOutAttr->u16IQHeight;
        pRVar4 = &ptIspInOutAttr->tAwbWinCropMax;
        pRVar7 = pRVar3;
        do
        {
            pMVar2 = &pRVar4->y;
            pRVar7->x = pRVar4->x;
            pRVar4 = (RECT_t *)pMVar2;
            pRVar7 = (RECT_t *)&pRVar7->y;
        } while (pMVar2 != &ptIspInOutAttr->eSnrBayerID);
    }
    do
    {
        pMVar2 = &pRVar3->y;
        ptAwbCrop->x = pRVar3->x;
        pRVar3 = (RECT_t *)pMVar2;
        ptAwbCrop = (RECT_t *)&ptAwbCrop->y;
    } while ((RECT_t *)pMVar2 != &ptIspInOutAttr->tAeWinCropMax);
    if ((uVar5 & 0x33) == 0)
    {
        if ((uVar5 & 0xc) == 0)
            goto LAB_0002738c;
        *pu32HistoInWidth = ptIspInOutAttr->u16IQWidth;
        MVar6 = (MS_U32)ptIspInOutAttr->u16IQHeight;
    }
    else
    {
        *pu32HistoInWidth = (ptIspInOutAttr->tCrop).w;
        MVar6 = (ptIspInOutAttr->tCrop).h;
    }
    *pu32HistoInHeight = MVar6;
LAB_0002738c:
    uVar5 = 1 << (eSource - AF_SOURCE_FROM_P0_OBC_BF_HDR & 0xff);
    if ((uVar5 & 0x33) != 0)
    {
        *pu32AfInWidth = (ptIspInOutAttr->tCrop).w;
        MVar6 = (ptIspInOutAttr->tCrop).h;
    }
    else
    {
        if ((uVar5 & 0xc) == 0)
            return;
        *pu32AfInWidth = ptIspInOutAttr->u16IQWidth;
        MVar6 = (MS_U32)ptIspInOutAttr->u16IQHeight;
    }
    *pu32AfInHeight = MVar6;
}

unsigned char HalIsp_ReadDramId(void)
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

short unsigned int HalIsp_ReadResolutionId(void)
{
    u16 u16IspID;
    u32 u32Addr = 0x2008;

    u16IspID = HalIspReadRegWithBankAddr(u32Addr);
    u16IspID = (u16IspID >> 12) & 0x3;

    if (IspLogGetEn() & 0x8)
        CamOsPrintf("ISP chip ID = 0x%02x\n", u16IspID);

    return u16IspID;
}

MS_BOOL HalIsp_CheckChipCapability(unsigned int u32Width, unsigned int u32Height)
{
    u16 uVar1;

    uVar1 = HalIsp_ReadResolutionId();
    if ((uVar1 != 0) && (uVar1 != 3))
    {
        if (0x910 < u32Width)
        {
            return 0;
        }
        return u32Height < 0x911;
    }
    return 1;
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

MS_BOOL HalIsp_CheckLineBufferCapability(unsigned int InWidth, unsigned int *nLimitWidth)
{
    *nLimitWidth = 0xa80;
    return InWidth < 0xa81;
}

short unsigned int HalIsp_GetVpeCmdqFenceId(void)
{
    u32 u32Addr = 0x1120F0;
    u16 u16Value;

    u16Value = HalIspReadRegWithBankAddr(u32Addr);

    return u16Value;
}

unsigned char HalIsp_ROT_GetMiuReqNum(void)
{
    u8 uVar1;

    uVar1 = HalIsp_ReadDramId();
    if (uVar1 == 1)
    {
        uVar1 = '8';
    }
    else
    {
        uVar1 = ' ';
    }
    return uVar1;
}

void HalIsp_RDMA_GetMiuReqParam(unsigned char *pMiuReqThrd, unsigned char *pMiuReqMax)
{
    u8 uVar1;

    uVar1 = HalIsp_ReadDramId();
    if (uVar1 == 1)
    {
        *pMiuReqThrd = '/';
        uVar1 = '>';
    }
    else
    {
        uVar1 = ' ';
        *pMiuReqThrd = ' ';
    }
    *pMiuReqMax = uVar1;
}

void HalIsp_WDMA_GetMiuReqParam(short unsigned int nNode, short unsigned int nIsRingMode, short unsigned int nIsAutoMode, unsigned char *pMiuReqThrd, unsigned char *pMiuReqMax)
{
    u8 uVar1;

    uVar1 = HalIsp_ReadDramId();
    if (uVar1 == 1)
    {
        if (((nNode == 1) && (nIsRingMode != 0)) && (nIsAutoMode != 0))
        {
            uVar1 = ' ';
        }
        else
        {
            uVar1 = 17;
        }
        *pMiuReqThrd = uVar1;
        uVar1 = '>';
    }
    else
    {
        *pMiuReqThrd = 16;
        uVar1 = ' ';
    }
    *pMiuReqMax = uVar1;
}

int HalIsp_Init(ISP_HAL_HANDLE *p_handle)
{
    isp_handle_t *piVar1;
    void *pvVar2;

    piVar1 = CamOsMemAlloc(0xac);
    if (piVar1 != NULL)
    {
        pvVar2 = IspSysGetRegBase();
        piVar1->isp0_cfg = (volatile iNfinity6b0_reg_isp0 *)((int)pvVar2 + 0x260400);
        pvVar2 = IspSysGetRegBase();
        piVar1->isp_decomp_cfg = (volatile iNfinity6b0_reg_isp_decomp *)((int)pvVar2 + 0x262200);
        pvVar2 = IspSysGetRegBase();
        piVar1->isp_gain0_cfg = (volatile iNfinity6b0_reg_isp_gain0 *)((int)pvVar2 + 0x262400);
        pvVar2 = IspSysGetRegBase();
        piVar1->isp_gain1_cfg = (volatile iNfinity6b0_reg_isp_gain1 *)((int)pvVar2 + 0x262600);
        pvVar2 = IspSysGetRegBase();
        piVar1->isp_dpc_cfg = (volatile iNfinity6b0_reg_isp_dpc *)((int)pvVar2 + 0x262c00);
        pvVar2 = IspSysGetRegBase();
        piVar1->isp_ct_spk_cfg = (volatile iNfinity6b0_reg_isp_ct_spk *)((int)pvVar2 + 0x262e00);
        pvVar2 = IspSysGetRegBase();
        piVar1->isp_rgbir_cfg = (volatile iNfinity6b0_reg_isp_rgbir *)((int)pvVar2 + 0x263000);
        pvVar2 = IspSysGetRegBase();
        piVar1->isp_lsc_cfg = (volatile iNfinity6b0_reg_isp_lsc *)((int)pvVar2 + 0x263200);
        pvVar2 = IspSysGetRegBase();
        piVar1->isp_af_cfg = (volatile iNfinity6b0_reg_isp_af *)((int)pvVar2 + 0x263400);
        pvVar2 = IspSysGetRegBase();
        piVar1->isp_sta_cfg = (volatile iNfinity6b0_reg_isp_sta *)((int)pvVar2 + 0x263600);
        pvVar2 = IspSysGetRegBase();
        piVar1->isp_af1_cfg = (volatile iNfinity6b0_reg_isp_af1 *)((int)pvVar2 + 0x263800);
        pvVar2 = IspSysGetRegBase();
        piVar1->isp_alsc_cfg = (volatile iNfinity6b0_reg_isp_alsc *)((int)pvVar2 + 0x263a00);
        pvVar2 = IspSysGetRegBase();
        piVar1->isp_hdr_cfg = (volatile iNfinity6b0_reg_isp_hdr *)((int)pvVar2 + 0x263c00);
        pvVar2 = IspSysGetRegBase();
        piVar1->isp_log_cfg = (volatile iNfinity6b0_reg_isp_log *)((int)pvVar2 + 0x264000);
        pvVar2 = IspSysGetRegBase();
        piVar1->isp_wdr0_cfg = (volatile iNfinity6b0_reg_isp_wdr0 *)((int)pvVar2 + 0x264200);
        pvVar2 = IspSysGetRegBase();
        piVar1->isp_wdr1_cfg = (volatile iNfinity6b0_reg_isp_wdr1 *)((int)pvVar2 + 0x264400);
        pvVar2 = IspSysGetRegBase();
        piVar1->isp_ci_cfg = (volatile iNfinity6b0_reg_isp_ci *)((int)pvVar2 + 0x264a00);
        pvVar2 = IspSysGetRegBase();
        piVar1->isp_bnr_cfg = (volatile iNfinity6b0_reg_isp_bnr *)((int)pvVar2 + 0x264c00);
        pvVar2 = IspSysGetRegBase();
        piVar1->isp_bpfc_cfg = (volatile iNfinity6b0_reg_isp_bpfc *)((int)pvVar2 + 0x264e00);
        pvVar2 = IspSysGetRegBase();
        piVar1->isp_3dnr0_cfg = (volatile iNfinity6b0_reg_isp_3dnr0 *)((int)pvVar2 + 0x265000);
        pvVar2 = IspSysGetRegBase();
        piVar1->isp_3dnr2_cfg = (volatile iNfinity6b0_reg_isp_3dnr2 *)((int)pvVar2 + 0x265400);
        pvVar2 = IspSysGetRegBase();
        piVar1->isp_3dnr3_cfg = (volatile iNfinity6b0_reg_isp_3dnr3 *)((int)pvVar2 + 0x265600);
        pvVar2 = IspSysGetRegBase();
        piVar1->isp_3dnr4_cfg = (volatile iNfinity6b0_reg_isp_3dnr4 *)((int)pvVar2 + 0x265800);
        pvVar2 = IspSysGetRegBase();
        piVar1->isp_3dnr5_cfg = (volatile iNfinity6b0_reg_isp_3dnr5 *)((int)pvVar2 + 0x265a00);
        pvVar2 = IspSysGetRegBase();
        piVar1->isp_gnr0_cfg = (volatile iNfinity6b0_reg_isp_gnr0 *)((int)pvVar2 + 0x266000);
        pvVar2 = IspSysGetRegBase();
        piVar1->isp_gnr1_cfg = (volatile iNfinity6b0_reg_isp_gnr1 *)((int)pvVar2 + 0x266200);
        pvVar2 = IspSysGetRegBase();
        piVar1->isp_yee0_cfg = (volatile iNfinity6b0_reg_isp_yee0 *)((int)pvVar2 + 0x266600);
        pvVar2 = IspSysGetRegBase();
        piVar1->isp_yee1_cfg = (volatile iNfinity6b0_reg_isp_yee1 *)((int)pvVar2 + 0x266800);
        pvVar2 = IspSysGetRegBase();
        piVar1->isp_yee2_cfg = (volatile iNfinity6b0_reg_isp_yee2 *)((int)pvVar2 + 0x266a00);
        pvVar2 = IspSysGetRegBase();
        piVar1->isp_pxl0_cfg = (volatile iNfinity6b0_reg_isp_pxl0 *)((int)pvVar2 + 0x267000);
        pvVar2 = IspSysGetRegBase();
        piVar1->isp_pxl1_cfg = (volatile iNfinity6b0_reg_isp_pxl1 *)((int)pvVar2 + 0x267200);
        pvVar2 = IspSysGetRegBase();
        piVar1->isp_shp_cfg = (volatile iNfinity6b0_reg_isp_shp *)((int)pvVar2 + 0x267400);
        pvVar2 = IspSysGetRegBase();
        piVar1->isp_yuv_cfg = (volatile iNfinity6b0_reg_isp_yuv *)((int)pvVar2 + 0x267c00);
        pvVar2 = IspSysGetRegBase();
        piVar1->wdma0_cfg = (volatile iNfinity6b0_reg_isp_dma0 *)((int)pvVar2 + 0x261000);
        pvVar2 = IspSysGetRegBase();
        piVar1->wdma1_cfg = (volatile iNfinity6b0_reg_isp_dma0 *)((int)pvVar2 + 0x261080);
        pvVar2 = IspSysGetRegBase();
        piVar1->wdma2_cfg = (volatile iNfinity6b0_reg_isp_dma0 *)((int)pvVar2 + 0x261100);
        pvVar2 = IspSysGetRegBase();
        piVar1->dma_fbc_cfg = (volatile iNfinity6b0_reg_isp_dma_fbc *)((int)pvVar2 + 0x2611e0);
        pvVar2 = IspSysGetRegBase();
        piVar1->rdma0_cfg = (volatile iNfinity6b0_reg_isp_dma1 *)((int)pvVar2 + 0x261400);
        pvVar2 = IspSysGetRegBase();
        piVar1->rdma1_cfg = (volatile iNfinity6b0_reg_isp_dma1 *)((int)pvVar2 + 0x261480);
        pvVar2 = IspSysGetRegBase();
        piVar1->mload_cfg = (volatile iNfinity6b0_reg_isp_mload *)((int)pvVar2 + 0x261a00);
        pvVar2 = IspSysGetRegBase();
        piVar1->pIspHalRegCmdQ = NULL;
        piVar1->ptHwStatisticsIpMemLayout = NULL;
        piVar1->rot_cfg = (volatile iNfinity6b0_reg_isp_rot *)((int)pvVar2 + 0x262000);
        *p_handle = piVar1;
        g_pIspHalHandler = piVar1;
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
    char *sStr;
    isp_hal_handle *handle = (isp_hal_handle *)hnd;
    int iFilled = 0;

    iFilled += CamOsSnprintf(sBuf + iFilled, nStrLen - iFilled, "PIPE0 ACK TIE:\t %d\n", handle->isp0_cfg->reg_isp_icp_ack_tie1);
    iFilled += CamOsSnprintf(sBuf + iFilled, nStrLen - iFilled, "HDR mode:\t %d\n", handle->isp0_cfg->reg_isp_hdr_clk_en);
    switch (handle->isp0_cfg->reg_p0_sensor_format)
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
    iFilled += CamOsSnprintf(sBuf + iFilled, nStrLen - iFilled, "PixelFmt: %s%d", handle->isp0_cfg->reg_isp_sensor_rgb_in ? "RGB" : "YUV422", val);
    switch (handle->isp0_cfg->reg_isp_sensor_array)
    {
        case 1:
            sStr = "GR";
            break;
        case 2:
            sStr = "GB";
            break;
        case 3:
            sStr = "BG";
            break;
        default:
            sStr = "RG";
            break;
    }
    iFilled += CamOsSnprintf(sBuf + iFilled, nStrLen - iFilled, " BayerID:%s\n", sStr);
    iFilled += CamOsSnprintf(sBuf + iFilled, nStrLen - iFilled, "P0 HS:%d HF:%d: TS:%d\t\n", handle->isp0_cfg->reg_p0h_rawstore_mode, handle->isp0_cfg->reg_p0h_rawfetch_mode, handle->isp0_cfg->reg_p0t_rawstore_mode);
    iFilled += CamOsSnprintf(sBuf + iFilled, nStrLen - iFilled, "P1 HS:%d HF:%d: TS:%d\t\n", handle->isp0_cfg->reg_p1h_rawstore_mode, handle->isp0_cfg->reg_p1h_rawfetch_mode, handle->isp0_cfg->reg_p1t_rawstore_mode);
    iFilled += CamOsSnprintf(sBuf + iFilled, nStrLen - iFilled, "P2 HS:%d TS:%d\t\n", handle->isp0_cfg->reg_p2h_rawstore_mode, handle->isp0_cfg->reg_p2t_rawstore_mode);
    iFilled += CamOsSnprintf(sBuf + iFilled, nStrLen - iFilled, "AE Stats: x=%d, y=%d,blk_w=%d, blk_h=%d\n", handle->isp_sta_cfg->reg_ae_blk_h_offset, handle->isp_sta_cfg->reg_ae_blk_v_offset, handle->isp_sta_cfg->reg_ae_blksize_x_m1, handle->isp_sta_cfg->reg_ae_blksize_y_m1);
    iFilled += CamOsSnprintf(sBuf + iFilled, nStrLen - iFilled, "AWB Stats: x=%d, y=%d, m=%d, n=%d, blk_w=%d, blk_h=%d\n", handle->isp_sta_cfg->reg_awb_blk_h_offset, handle->isp_sta_cfg->reg_awb_blk_v_offset, handle->isp_sta_cfg->reg_awb_blknum_x_m1, handle->isp_sta_cfg->reg_awb_blknum_y_m1, handle->isp_sta_cfg->reg_awb_blksize_x_m1, handle->isp_sta_cfg->reg_awb_blksize_y_m1);
    iFilled += CamOsSnprintf(sBuf + iFilled, nStrLen - iFilled, "AE0 addr: 0x%X\n", 0x20000000 + (((handle->isp_sta_cfg->reg_ae_statis_base_1 << 16) + handle->isp_sta_cfg->reg_ae_statis_base) << 4));
    iFilled += CamOsSnprintf(sBuf + iFilled, nStrLen - iFilled, "Histo0 addr: 0x%X\n", 0x20000000 + (((handle->isp_sta_cfg->reg_histo_statis_base_1 << 16) + handle->isp_sta_cfg->reg_histo_statis_base_1) << 4));
    iFilled += CamOsSnprintf(sBuf + iFilled, nStrLen - iFilled, "AWB addr: 0x%X\n", 0x20000000 + (((handle->isp_sta_cfg->reg_awb_statis_base_1 << 16) + handle->isp_sta_cfg->reg_awb_statis_base) << 4));
    iFilled += CamOsSnprintf(sBuf + iFilled, nStrLen - iFilled, "AF addr: 0x%X\n", 0x20000000 + (((handle->isp_af_cfg->reg_af_dma_addr_1 << 16) + handle->isp_af_cfg->reg_af_dma_addr) << 4));
    iFilled += CamOsSnprintf(sBuf + iFilled, nStrLen - iFilled, "Output Line Cnt: %d\n", ISP_GetDbgOutLineCnt(hnd));
    iFilled += CamOsSnprintf(sBuf + iFilled, nStrLen - iFilled, "Output Pixel Cnt: %d\n", ISP_GetDbgOutPixelCnt(hnd));
    iFilled += CamOsSnprintf(sBuf + iFilled, nStrLen - iFilled, "Input Line Cnt: %d\n", ISP_GetDbgInputLineCnt(hnd));
    iFilled += CamOsSnprintf(sBuf + iFilled, nStrLen - iFilled, "Input Pixel Cnt: %d\n", ISP_GetDbgInputPixelCnt(hnd));
    iFilled += CamOsSnprintf(sBuf + iFilled, nStrLen - iFilled, "SCL ACK: %d\n", ISP_GetDbgSclAck(hnd));
    iFilled += CamOsSnprintf(sBuf + iFilled, nStrLen - iFilled, "DNR/ROT Addr: %d/%x\n", ISP_GetDbg3DNRRingIndex(hnd), ISP_GetDbgRotBaseAddr(hnd));
    msg = sBuf + iFilled;
    *msg = 0;

    return iFilled;
}

void ISP_HAL_Dump_Reg(short unsigned int BankNo)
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
