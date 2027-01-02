#ifndef _MHAL_CHIP_COMMON_ISP_HAL_INFINITY6B0_PUB_HAL_ISP_H_
#define _MHAL_CHIP_COMMON_ISP_HAL_INFINITY6B0_PUB_HAL_ISP_H_

#include "../../../../common/hal_isp_cmdq_if.h"
#include "../../../../common/mhal_common.h"
#include "../../../common/drv_ms_isp_general.h"

typedef enum
{
    AE_SOURCE_FROM_P0_OBC_BF_HDR = 2,
    AE_SOURCE_FROM_P0_WBG_BF_HDR = 3,
    AE_SOURCE_FROM_P0_ALSC_AF_HDR = 4,
    AE_SOURCE_FROM_P0_WBG_AF_HDR = 5,
    AE_SOURCE_FROM_P1_OBC_BF_HDR = 6,
    AE_SOURCE_FROM_P1_WBG_BF_HDR = 7,
} ISP_AE_SOURCE_SELECT;

typedef enum
{
    HISTO_SOURCE_FROM_P0_OBC_BF_HDR = 2,
    HISTO_SOURCE_FROM_P0_WBG_BF_HDR = 3,
    HISTO_SOURCE_FROM_P0_ALSC_AF_HDR = 4,
    HISTO_SOURCE_FROM_P0_WBG_AF_HDR = 5,
    HISTO_SOURCE_FROM_P1_OBC_BF_HDR = 6,
    HISTO_SOURCE_FROM_P1_WBG_BF_HDR = 7,
} ISP_HISTO_SOURCE_SELECT;

typedef enum
{
    AF_SOURCE_FROM_P0_OBC_BF_HDR = 2,
    AF_SOURCE_FROM_P0_WBG_BF_HDR = 3,
    AF_SOURCE_FROM_P0_ALSC_AF_HDR = 4,
    AF_SOURCE_FROM_P0_WBG_AF_HDR = 5,
    AF_SOURCE_FROM_P1_OBC_BF_HDR = 6,
    AF_SOURCE_FROM_P1_WBG_BF_HDR = 7,
} ISP_AF_SOURCE_SELECT;

typedef enum
{
    AF_MODE_CONT = 0,
    AF_MODE_ONCE = 1,
} ISP_AF_STATS_MODE;

typedef enum
{
    AF_ROI_MODE_NORMAL = 0,
    AF_ROI_MODE_MATRIX = 1,
} ISP_AF_ROI_MODE;

typedef struct
{
    int x_start;
    int y_start;
    int x_end;
    int y_end;
} ISP_AF_WIN;

typedef struct
{
    unsigned char high_iir[80];
    unsigned char low_iir[80];
    unsigned char luma_iir[64];
    unsigned char sobel_v[80];
    unsigned char sobel_h[80];
    unsigned char ysat[48];
} ISP_AF_STATS;

typedef struct
{
    short unsigned int iir1_a0;
    short unsigned int iir1_a1;
    short unsigned int iir1_a2;
    short unsigned int iir1_b1;
    short unsigned int iir1_b2;
    short unsigned int iir1_1st_low_clip;
    short unsigned int iir1_1st_high_clip;
    short unsigned int iir1_2nd_low_clip;
    short unsigned int iir1_2nd_high_clip;
    short unsigned int iir2_a0;
    short unsigned int iir2_a1;
    short unsigned int iir2_a2;
    short unsigned int iir2_b1;
    short unsigned int iir2_b2;
    short unsigned int iir2_1st_low_clip;
    short unsigned int iir2_1st_high_clip;
    short unsigned int iir2_2nd_low_clip;
    short unsigned int iir2_2nd_high_clip;
    short unsigned int iir1_e1_en;
    short unsigned int iir1_e1_a0;
    short unsigned int iir1_e1_a1;
    short unsigned int iir1_e1_a2;
    short unsigned int iir1_e1_b1;
    short unsigned int iir1_e1_b2;
    short unsigned int iir1_e2_en;
    short unsigned int iir1_e2_a0;
    short unsigned int iir1_e2_a1;
    short unsigned int iir1_e2_a2;
    short unsigned int iir1_e2_b1;
    short unsigned int iir1_e2_b2;
    short unsigned int iir2_e1_en;
    short unsigned int iir2_e1_a0;
    short unsigned int iir2_e1_a1;
    short unsigned int iir2_e1_a2;
    short unsigned int iir2_e1_b1;
    short unsigned int iir2_e1_b2;
    short unsigned int iir2_e2_en;
    short unsigned int iir2_e2_a0;
    short unsigned int iir2_e2_a1;
    short unsigned int iir2_e2_a2;
    short unsigned int iir2_e2_b1;
    short unsigned int iir2_e2_b2;
} ISP_AF_FILTER_ATTR;

typedef struct
{
    unsigned char bSobelYSatEn;
    short unsigned int u16SobelYThd;
    unsigned char bIIRSquareAccEn;
    unsigned char bSobelSquareAccEn;
    short unsigned int u16IIR1Thd;
    short unsigned int u16IIR2Thd;
    short unsigned int u16SobelHThd;
    short unsigned int u16SobelVThd;
    unsigned char u8AFTblX[12];
    short unsigned int u16AFTblY[13];
} ISP_AF_FILTERSQ;

typedef struct
{
    short unsigned int burst_cnt;
    short unsigned int thrd;
} ISP_MOT_ATTR;

typedef struct
{
    short unsigned int roi_x_offset;
    short unsigned int roi_x_size;
    short unsigned int roi_y_offset;
    short unsigned int roi_y_size;
    short unsigned int blk_x_offset;
    short unsigned int blk_y_offset;
    short unsigned int blk_width;
    short unsigned int blk_height;
    unsigned int roi_div;
} ISP_RGBIR_WIN;

typedef struct
{
    unsigned char ir_mode;
    unsigned char mode4x4;
    unsigned char ir_offset_en;
    unsigned char dir_scaler;
    short unsigned int oft_cmp_ratio;
    unsigned char oft_ratio_by_y_shift_0;
    unsigned char oft_ratio_by_y_shift_1;
    unsigned char oft_ratio_by_y_shift_2;
    unsigned char oft_ratio_by_y_shift_3;
    unsigned char oft_ratio_by_y_shift_4;
    short unsigned int oft_r_ratio_by_y_0;
    short unsigned int oft_r_ratio_by_y_1;
    short unsigned int oft_r_ratio_by_y_2;
    short unsigned int oft_r_ratio_by_y_3;
    short unsigned int oft_r_ratio_by_y_4;
    short unsigned int oft_r_ratio_by_y_5;
    short unsigned int oft_g_ratio_by_y_0;
    short unsigned int oft_g_ratio_by_y_1;
    short unsigned int oft_g_ratio_by_y_2;
    short unsigned int oft_g_ratio_by_y_3;
    short unsigned int oft_g_ratio_by_y_4;
    short unsigned int oft_g_ratio_by_y_5;
    short unsigned int oft_b_ratio_by_y_0;
    short unsigned int oft_b_ratio_by_y_1;
    short unsigned int oft_b_ratio_by_y_2;
    short unsigned int oft_b_ratio_by_y_3;
    short unsigned int oft_b_ratio_by_y_4;
    short unsigned int oft_b_ratio_by_y_5;
} ISP_RGBIR_ATTR;

typedef struct
{
    short unsigned int u2BlkSize_x;
    short unsigned int u2BlkSize_y;
    short unsigned int u2BlkNum_x;
    short unsigned int u2BlkNum_y;
} ISP_AEAWB_WIN;

typedef enum
{
    AWB_SOURCE_P0_OBC_BF_HDR = 2,
    AWB_SOURCE_P0_ALSC_AF_HDR = 4,
    AWB_SOURCE_P1_OBC_BF_HDR = 6,
} ISP_AWB_SOURCE_SELECT;

typedef enum
{
    AEAWB_MODE_CONT = 0,
    AEAWB_MODE_ONCE = 1,
} ISP_AEAWB_STATS_MODE;

typedef struct
{
    unsigned char bEnable;
    short unsigned int u2Stawin_x_offset;
    short unsigned int u2Stawin_x_size;
    short unsigned int u2Stawin_y_offset;
    short unsigned int u2Stawin_y_size;
} ISP_AE_SUBWIN;

typedef enum
{
    eSUBWIN_0 = 0,
    eSUBWIN_1 = 1,
} ISP_AE_SUBWIN_IDX;

typedef enum
{
    ISP_RMUX_SIF = 0,
    ISP_RMUX_RDMA = 1,
} ISP_RMUX;

typedef enum
{
    SIF_MUX_RMUX = 0,
    SIF_MUX_SENSOR = 1,
} SIF_RVF;

typedef enum
{
    ISP_WMUX_SIF = 0,
    ISP_WMUX_ISP = 1,
    ISP_WMUX_ISPDS = 2,
    ISP_WMUX_ISPSWAPYC = 3,
    ISP_WMUX_VDOS = 4,
    ISP_WMUX_ISP_GREY = 5,
    ISP_WMUX_ISP_OUT = 6,
    ISP_WMUX_RGBIR_IN = 7,
} ISP_WMUX;

typedef enum
{
    SEN_DATATYPE_YUV = 0,
    SEN_DATATYPE_BAYER = 1,
} SEN_DATATYPE;

typedef enum
{
    SEN_8TO12_7074 = 0,
    SEN_8TO12_7000 = 1,
    SEN_8TO12_114118 = 2,
    SEN_8TO12_11400 = 3,
    SEN_10TO12_9098 = 4,
    SEN_10TO12_9000 = 5,
    SEN_10TO12_1121110 = 6,
    SEN_10TO12_11200 = 7,
} SEN_FMT_CONV_MODE;

typedef enum
{
    SEN_YCODR_CY = 0,
    SEN_YCODR_YC = 1,
} SEN_YC_ORDER;

typedef struct
{
    int dither;
    int before_denoise;
    int r_gain;
    int r_offset;
    int gr_gain;
    int gr_offset;
    int b_gain;
    int b_offset;
    int gb_gain;
    int gb_offset;
} IQ_WBG_CFG;

typedef enum
{
    FRAME_WHOLE = 0,
    FRAME_1_4 = 1,
    FRAME_1_16 = 2,
    FRAME_1_64 = 3,
    FRAME_1_256 = 4,
    FRAMETBL_END = 5,
} ISP_AWBDSP_Mode;

typedef enum
{
    ISP_PIPE_0 = 0,
    ISP_PIPE_1 = 1,
    ISP_PIPE_2 = 2,
    ISP_PIPE_MAX = 3,
} ISP_PIPE_e;

typedef enum
{
    ISP_DMA_PIPE0 = 0,
    ISP_DMA_PIPE1 = 1,
    ISP_DMA_PIPE2 = 2,
    ISP_DMA_PIPE3 = 3,
    ISP_DMA_GENERAL = 4,
} IspDmaId_e;

typedef enum
{
    ISP_DMA_POSITION_HEAD = 0,
    ISP_DMA_POSITION_TAIL = 1,
} ISP_DMA_POSITION_e;

typedef struct
{
    MS_BOOL bEn;
    RECT_t tInputCropRange;
    RECT_t tOutputCropRange;
    unsigned int nXFactorM;
    unsigned int nXFactorN;
    unsigned int nYFactorM;
    unsigned int nYFactorN;
} IspBayerSclCfg_t;

typedef struct
{
    short unsigned int dummy0;
    short unsigned int dummy1;
    short unsigned int dummy2;
    short unsigned int dummy3;
} Isphal_IQNoiseEst_t;

typedef struct
{
    short unsigned int ratioBase1024[16];
} Isphal_IQHdrDynamicEst_t;

typedef void *ISP_HAL_HANDLE;

int HalIsp_IsHwPost3DNR(void);

unsigned int HalIsp_3DNR_CalRefBufSize(unsigned int nWidth, unsigned int nHeight, IspDNRDataArrange_e eDataMode, IspDNRBitDepth_e eBitDepth, IspDNRDramRowMode_e eRowNum, IspDNRBlockWidth_e eBlockWidth);

unsigned int HalIsp_3DNR_CalHistBufSize(unsigned int nWidth, unsigned int nHeight, IspDNRPreHistDS_e ePreHistDS);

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

int HalIsp_Init(ISP_HAL_HANDLE *p_handle);

int HalIsp_InitReg(ISP_HAL_HANDLE hnd);

int HalIsp_Deinit(ISP_HAL_HANDLE hnd);

int HalIsp_InitSwIfWdma(ISP_HAL_HANDLE hnd);

int HalIsp_DeinitSwIfWdma(ISP_HAL_HANDLE hnd);

int HalIsp_ShowInfo(ISP_HAL_HANDLE hnd, char *sBuf, unsigned int nStrLen);

unsigned int ISP_GetDbgRotBaseAddr(ISP_HAL_HANDLE hnd);

IspCmdqIf_t *HalIsp_ChangeCmdqIF(ISP_HAL_HANDLE *hnd, IspCmdqIf_t *pNew);

void HalIsp_ClrCmdqIrq(ISP_HAL_HANDLE hnd, unsigned int u32Event);

void HalIsp_MaskCmdqIrq(ISP_HAL_HANDLE hnd, unsigned int u32Event, MS_BOOL bEn);

void HalIsp_ForceCmdqIrq(ISP_HAL_HANDLE hnd, unsigned int u32Event, MS_BOOL bEn);

void HalIsp_PollCmdqIrq(ISP_HAL_HANDLE hnd, unsigned int u32Event, unsigned int u32PollTime);

unsigned int HalIsp_GetCmdqBuffSizePerFrame(void);

int ISP_GetIpCmdsqTrigBusId(ISP_HAL_HANDLE hnd, unsigned int u32Event);

int ISP_AWB_SetWin(ISP_HAL_HANDLE hnd, RECT_t tImgSize, ISP_AWB_WIN win);

int ISP_AWB_SourceSelect(ISP_HAL_HANDLE hnd, volatile ISP_AWB_SOURCE_SELECT eSource);

int ISP_AWB_GetSourceSelect(ISP_HAL_HANDLE hnd, ISP_AWB_SOURCE_SELECT *peSource);

int ISP_RDMAEnable(ISP_HAL_HANDLE hnd, IspDmaId_e id, MS_BOOL enable);

int ISP_RDMAAuto(ISP_HAL_HANDLE hnd, IspDmaId_e id, MS_BOOL enable);

int ISP_RDMASwTrig(ISP_HAL_HANDLE hnd, IspDmaId_e id);

int ISP_RDMAReqThd(ISP_HAL_HANDLE hnd, IspDmaId_e id, int thd);

int ISP_RDMAReqBustNum(ISP_HAL_HANDLE hnd, IspDmaId_e id, int num);

int ISP_RDMABaseAddr(ISP_HAL_HANDLE hnd, IspDmaId_e id, unsigned int addr);

int ISP_RDMASetPitch(ISP_HAL_HANDLE hnd, IspDmaId_e id, int width, int height, ISP_DATAPRECISION prec, unsigned int u32Pitch, short unsigned int u16StartX);

int ISP_WDMAAuto(ISP_HAL_HANDLE hnd, IspDmaId_e id, MS_BOOL enable);

int ISP_WDMASwTrig(ISP_HAL_HANDLE hnd, IspDmaId_e id);

int ISP_WDMASetHighPri(ISP_HAL_HANDLE hnd, IspDmaId_e id, MS_BOOL enable);

int ISP_WDMAReqThd(ISP_HAL_HANDLE hnd, IspDmaId_e id, int thd);

int ISP_WDMAReqHighPriThd(ISP_HAL_HANDLE hnd, IspDmaId_e id, int thd);

int ISP_WDMAReqBustNum(ISP_HAL_HANDLE hnd, IspDmaId_e id, int num);

int ISP_WDMAStatusClear(ISP_HAL_HANDLE hnd, IspDmaId_e id);

int ISP_WDMABaseAddr(ISP_HAL_HANDLE hnd, IspDmaId_e id, unsigned int addr);

int ISP_DMARingBufferEnable(ISP_HAL_HANDLE hnd, IspDmaId_e id, MS_BOOL enable);

int ISP_DMASetRingBufferSize(ISP_HAL_HANDLE hnd, IspDmaId_e id, int size);

int ISP_WDMASetPitch(ISP_HAL_HANDLE hnd, IspDmaId_e id, int width, int height, ISP_DATAPRECISION pitch);

int ISP_WDMASetLineCnt(ISP_HAL_HANDLE hnd, IspDmaId_e id, unsigned int iline_cnt);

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

int HalIsp_ExtWdmaEnable(ISP_HAL_HANDLE hnd, MS_BOOL bEnable, MS_BOOL bForceRiuEn);

short unsigned int HalIsp_ExtWdmaGetLineCnt(ISP_HAL_HANDLE hnd);

int HalIsp_ExtWdmaActConfig(ISP_HAL_HANDLE hnd, ISP_EXT_WDMA_ATTR tIspExtWdmaAttr);

int ISP_SetISPCrop(ISP_HAL_HANDLE hnd, ISP_PIPE_e isp_pipe, ISP_CROP_WIN win);

int ISP_GetISPCrop(ISP_HAL_HANDLE hnd, ISP_PIPE_e isp_pipe, ISP_CROP_WIN *win);

int ISP_SetWDMACrop(ISP_HAL_HANDLE hnd, ISP_PIPE_e isp_pipe, ISP_CROP_WIN win);

int ISP_SetBayerScaler(ISP_HAL_HANDLE hnd, ISP_PIPE_e isp_pipe, IspBayerSclCfg_t *pBSCfg);

int ISP_ConfigIspPipeSrcMux(ISP_HAL_HANDLE hnd);

int ISP_SenDataType(ISP_HAL_HANDLE hnd, ISP_PIPE_e isp_pipe, SEN_DATATYPE type);

int ISP_SenDataPrecision(ISP_HAL_HANDLE hnd, IspDmaId_e eIspDmaId, ISP_DATAPRECISION fmt);

int ISP_SenFmtConv(ISP_HAL_HANDLE hnd, SEN_FMT_CONV_MODE method);

int ISP_SenBayerFmt(ISP_HAL_HANDLE hnd, ISP_PIPE_e isp_pipe, SEN_BAYER bayer);

int ISP_SenRGBIRFmt(ISP_HAL_HANDLE hnd, SEN_RGBIR RGBIR_ID);

int ISP_SenYCOrder(ISP_HAL_HANDLE hnd, ISP_PIPE_e isp_pipe, SEN_YC_ORDER order);

int ISP_GetYuvPipeId(void);

int ISP_RMUXSrc(ISP_HAL_HANDLE hnd, ISP_PIPE_e isp_pipe, ISP_RMUX src);

int ISP_WMUXSrc(ISP_HAL_HANDLE hnd, ISP_PIPE_e isp_pipe, ISP_WMUX src);

int ISP_ICPASync(ISP_HAL_HANDLE hnd, ISP_PIPE_e eIsp_Pipe, MS_BOOL enable);

int ISP_IQEnable(ISP_HAL_HANDLE hnd, ISP_IQ_BLK blk, unsigned char enable);

int ISP_EnableISP(ISP_HAL_HANDLE hnd, ISP_PIPE_e isp_pipe, MS_BOOL enable);

int ISP_SWReset(ISP_HAL_HANDLE hnd, ISP_PIPE_e isp_pipe, MS_BOOL enable);

void ISP_IrqResetIp(ISP_HAL_HANDLE hnd, unsigned int nResetIpFlag);

int ISP_RotationSWReset(ISP_HAL_HANDLE hnd, MS_BOOL enable);

int ISP_EnableDblBuf(ISP_HAL_HANDLE hnd, ISP_PIPE_e isp_pipe, MS_BOOL enable);

int ISP_Isp2SclEnable(ISP_HAL_HANDLE hnd, MS_BOOL enable);

int ISP_BayerTopClkEnable(ISP_HAL_HANDLE hnd, MS_BOOL enable);

int ISP_PixelTopClkEnable(ISP_HAL_HANDLE hnd, MS_BOOL enable);

int ISP_DpcClkEnable(ISP_HAL_HANDLE hnd, MS_BOOL enable);

int ISP_WdrClkEnable(ISP_HAL_HANDLE hnd, MS_BOOL enable);

int ISP_InterfaceClkEnable(ISP_HAL_HANDLE hnd, ISP_PIPE_e isp_pipe, MS_BOOL enable);

int ISP_AE_SetDgain(ISP_HAL_HANDLE hnd, int enable0, int dgain0, int enable1, int dgain1);

int ISP_AE_SetDgain_P1(ISP_HAL_HANDLE hnd, int enable, int dgain);

int ISP_AE_SetDgain_Post(ISP_HAL_HANDLE hnd, int enable, int dgain);

int ISP_AWB_StatsEnable(ISP_HAL_HANDLE hnd, MS_BOOL enable);

int ISP_AWB_GetStatsEnable(ISP_HAL_HANDLE hnd, MS_BOOL *penable);

int ISP_AEAWB_StatsMode(ISP_HAL_HANDLE hnd, ISP_AEAWB_STATS_MODE mode);

int ISP_AWB_SetStatsBuf(ISP_HAL_HANDLE hnd, unsigned int miu_addr);

int ISP_AE_StatsEnable(ISP_HAL_HANDLE hnd, MS_BOOL enable);

int ISP_AE_SetWin(ISP_HAL_HANDLE hnd, ISP_AE_WIN win);

int ISP_AF_StatsEnable(ISP_HAL_HANDLE hnd, MS_BOOL enable);

int ISP_AF_SetROIMode(ISP_HAL_HANDLE hnd, ISP_AF_ROI_MODE mode, unsigned int vertical_block_number);

int ISP_AF_GetROIMode(ISP_HAL_HANDLE hnd, volatile ISP_AF_ROI_MODE *pmode, unsigned int *pvertical_block_number);

int ISP_AF_SetWins(ISP_HAL_HANDLE hnd, ISP_AF_WIN win, int idx);

int ISP_AF_GetWins(ISP_HAL_HANDLE hnd, volatile ISP_AF_WIN *win, int idx);

int ISP_AF_SetFilterAttr(ISP_HAL_HANDLE hnd, const ISP_AF_FILTER_ATTR *paf_filter_attr);

int ISP_AF_GetFilterAttr(ISP_HAL_HANDLE hnd, volatile ISP_AF_FILTER_ATTR *paf_filter_attr);

int ISP_AF_SetFilterSq(ISP_HAL_HANDLE hnd, const ISP_AF_FILTERSQ *paf_filtersq);

int ISP_AF_GetFilterSq(ISP_HAL_HANDLE hnd, volatile ISP_AF_FILTERSQ *paf_filtersq);

int ISP_HISTO_StatsEnable(ISP_HAL_HANDLE hnd, MS_BOOL enable, int idx);

int ISP_HISTO_SetWins(ISP_HAL_HANDLE hnd, ISP_HISTO_WIN *win, int idx);

int ISP_HISTO_GetWins(ISP_HAL_HANDLE hnd, volatile ISP_HISTO_WIN *win, int idx);

int ISP_HISTO_SetAttr(ISP_HAL_HANDLE hnd, ISP_HISTO_ATTR *attr);

int ISP_RGBIR_StatsEnable(ISP_HAL_HANDLE hnd, MS_BOOL enable);

int ISP_RGBIR_SetWins(ISP_HAL_HANDLE hnd, ISP_RGBIR_WIN *win);

int ISP_RGBIR_SetMonitorEnable(ISP_HAL_HANDLE hnd);

int ISP_ISPDP_GatedClk(ISP_HAL_HANDLE hnd, MS_BOOL enable);

int ISP_Raw_GatedClk(ISP_HAL_HANDLE hnd, MS_BOOL enable);

int ISP_Kernel_GatedClk(ISP_HAL_HANDLE hnd, MS_BOOL enable);

int ISP_LatchMode(ISP_HAL_HANDLE hnd, MS_BOOL enable);

int ISP_DisableRawDNClk(ISP_HAL_HANDLE hnd, MS_BOOL enable);

int ISP_DisableISPDPClk(ISP_HAL_HANDLE hnd, MS_BOOL enable);

int ISP_EnableRawDNWDMAClk(ISP_HAL_HANDLE hnd, ISP_PIPE_e isp_pipe, MS_BOOL enable);

short unsigned int ISP_GetFifoMaxValid(ISP_HAL_HANDLE hnd, IspDmaId_e id);

int ISP_SetIspOutputLineCountInt(ISP_HAL_HANDLE hnd, ISP_PIPE_e isp_pipe, volatile unsigned int Line);

int ISP_SetLineCountInt0(ISP_HAL_HANDLE hnd, unsigned int Line);

int ISP_SetHDRBufLineCountY(ISP_HAL_HANDLE hnd, unsigned int Line);

int ISP_SetHDRCoreLineCountY(ISP_HAL_HANDLE hnd, unsigned int Line);

unsigned int ISP_GetDbgInputLineCnt(ISP_HAL_HANDLE hnd);

int ISP_WdmaEnable(ISP_HAL_HANDLE hnd, IspDmaId_e id, MS_BOOL enable, MS_BOOL bForceRiuEn);

int ISP_WdmaReset(ISP_HAL_HANDLE hnd, IspDmaId_e id);

int ISP_RAW_Store_Mode(ISP_HAL_HANDLE hnd, IspDmaId_e eIspDmaId, ISP_DMA_POSITION_e eIspDmaPos, unsigned int nMode);

int ISP_RAW_Fetch_Mode(ISP_HAL_HANDLE hnd, IspDmaId_e eIspDmaId, ISP_DMA_POSITION_e eIspDmaPos, unsigned int nMode);

int ISP_4Pixel_Data_Pak_AtMsb_To_Wdma(ISP_HAL_HANDLE hnd, IspDmaId_e eIspDmaId, MS_BOOL enable);

int ISP_EnableISP_HDR(ISP_HAL_HANDLE hnd, MS_BOOL enable);

int ISP_SetRdmaFenceID(ISP_HAL_HANDLE hnd, IspDmaId_e id, short unsigned int nFenceID);

short unsigned int ISP_GetRdmaFenceID(ISP_HAL_HANDLE hnd, IspDmaId_e id);

int ISP_SetDebugFenceID(ISP_HAL_HANDLE hnd, short unsigned int id, short unsigned int nFenceID);

short unsigned int ISP_GetDebugFenceID(ISP_HAL_HANDLE hnd, short unsigned int id);

int ISP_StatisticsMloadMiuSel(ISP_HAL_HANDLE hnd, short unsigned int statistics_mload_miu_sel);

int ISP_Statistics1MiuSel(ISP_HAL_HANDLE hnd, short unsigned int statistics1_miu_sel);

int ISP_RDMAMiuSel(ISP_HAL_HANDLE hnd, IspDmaId_e id, short unsigned int rdma_miu_sel);

int ISP_RDMABaseAddrEx(ISP_HAL_HANDLE hnd, IspDmaId_e id, unsigned int addr, short unsigned int frame_index);

int ISP_RDMASetFrameIndexMode(ISP_HAL_HANDLE hnd, IspDmaId_e id, short unsigned int frame_index_mode);

int ISP_RdmaVsyncFromLineOrExt(ISP_HAL_HANDLE hnd, IspDmaId_e id, short unsigned int ext_or_line_num);

int ISP_RdmaAutoTriggerModeSelect(ISP_HAL_HANDLE hnd, IspDmaId_e id, short unsigned int auto_trigger_mode_sel);

int ISP_WDMAMiuSel(ISP_HAL_HANDLE hnd, IspDmaId_e id, short unsigned int wdma_miu_sel);

int ISP_WDMABaseAddrEx(ISP_HAL_HANDLE hnd, IspDmaId_e id, unsigned int addr, short unsigned int frame_index);

int ISP_WDMASetFrameIndexMode(ISP_HAL_HANDLE hnd, IspDmaId_e id, short unsigned int frame_index_mode);

int ISP_WdmaGenVsyncLineToRdma(ISP_HAL_HANDLE hnd, IspDmaId_e id, short unsigned int vsync_line);

int ISP_InputImageResolution(ISP_HAL_HANDLE hnd, ISP_PIPE_e isp_pipe, short unsigned int in_width, short unsigned int in_height);

int ISP_DNRPreHistDsSelect(ISP_HAL_HANDLE hnd, unsigned int dnr_engine, IspDNRPreHistDS_e ePreHistDSMode);

int ISP_DNRSetRdmaConfig(ISP_HAL_HANDLE hnd, unsigned int dnr_engine, short unsigned int u16Width, short unsigned int u16Height, Isp3DNRCompressLevel_e dnr_comp_level, IspDNRPreHistDS_e ePreHistDSMode, unsigned char u8ReqThrd, unsigned char u8ReqMax);

int ISP_DNRSetWdmaConfig(ISP_HAL_HANDLE hnd, unsigned int dnr_engine, short unsigned int u16Width, short unsigned int u16Height, Isp3DNRCompressLevel_e dnr_comp_level, IspDNRPreHistDS_e ePreHistDSMode, unsigned char u8ReqThrd, unsigned char u8ReqMax);

int ISP_DNRSetInputImageResolution(ISP_HAL_HANDLE hnd, unsigned int dnr_engine, short unsigned int u16Width, short unsigned int u16Height);

int ISP_DNRSetBayerFmt(ISP_HAL_HANDLE hnd, unsigned int dnr_engine, SEN_BAYER bayer);

int ISP_DNRSetHistoryFrameAddress(ISP_HAL_HANDLE hnd, unsigned int dnr_engine, unsigned int u32Buffer);

int ISP_DNRSetReferenceFrameAddress(ISP_HAL_HANDLE hnd, unsigned int dnr_engine, unsigned int *pRdmaBuf, unsigned int *pWdmaBuf, MS_BOOL bRingEn);

int ISP_DNRTrigger1stFrame(ISP_HAL_HANDLE hnd, unsigned int dnr_engine);

int ISP_DNREngineParallelMode(ISP_HAL_HANDLE hnd, MS_BOOL enable);

int ISP_DNREngineClockEnable(ISP_HAL_HANDLE hnd, unsigned int dnr_engine, MS_BOOL enable);

int ISP_DNREngineEnable(ISP_HAL_HANDLE hnd, unsigned int dnr_engine, MS_BOOL enable);

int ISP_DNREngineSWReset(ISP_HAL_HANDLE hnd, unsigned int dnr_engine, MS_BOOL reset);

int ISP_DNRReadIQNoiseEst(ISP_HAL_HANDLE hnd, unsigned int dnr_engine, short unsigned int *pdnr_iq_noise_est);

int ISP_DNRRdmaMiuSel(ISP_HAL_HANDLE hnd, unsigned int dnr_engine, short unsigned int dnr_rmda_miu_sel);

int ISP_DNRWdmaMiuSel(ISP_HAL_HANDLE hnd, unsigned int dnr_engine, short unsigned int dnr_wmda_miu_sel);

int ISP_DNRCompressBitDepth(ISP_HAL_HANDLE hnd, unsigned int dnr_engine, Isp3DNRCompressLevel_e dnr_comp_level, short unsigned int u16Width);

int ISP_DNRSetDMARingMode(ISP_HAL_HANDLE hnd, MS_BOOL enable);

int ISP_DNRDataArrangeMode(ISP_HAL_HANDLE hnd, IspDNRDataArrange_e eArrangeMode);

int ISP_DNRSetBlockWidth(ISP_HAL_HANDLE hnd, IspDNRBlockWidth_e eBlockWidth);

int ISP_DNRDramRowMode(ISP_HAL_HANDLE hnd, IspDNRDramRowMode_e eRowMode);

int ISP_DNRBlockHorizontalCnt(ISP_HAL_HANDLE hnd, short unsigned int u16BlockCnt);

int ISP_IMI_Enable(ISP_HAL_HANDLE hnd, MS_BOOL bEn);

int ISP_IMI_ReservedSize(void);

int ISP_ROTEngineEnable(ISP_HAL_HANDLE hnd, MS_BOOL enable);

int ISP_ROTRDMAEnable(ISP_HAL_HANDLE hnd, MS_BOOL enable);

int ISP_ROTSetRDMARingMode(ISP_HAL_HANDLE hnd, MS_BOOL enable, unsigned char u8BufNum);

int ISP_ROTBitDepth(ISP_HAL_HANDLE hnd, IspDNRBitDepth_e rot_bit_depth, short unsigned int u16Width);

MS_BOOL ISP_RotEngineIsEnable(IspRotationType_e eRotDirection);

int ISP_ROTDirection(ISP_HAL_HANDLE hnd, IspRotationType_e eRotDirection);

int ISP_ROTSetRDMABaseAddr(ISP_HAL_HANDLE hnd, unsigned int *pu32AddrBase, MS_BOOL bRingEn);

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

unsigned int HalIspVif_GetHdrChOffset(void);

unsigned int HalIspVif_GetSensorMask(ISP_HAL_HANDLE hnd);

MS_BOOL HalIspVif_SensorMask(ISP_HAL_HANDLE hnd, unsigned int ch, MS_BOOL OnOff);

MS_BOOL HalIspGetInputMask(ISP_HAL_HANDLE hnd, unsigned int ch);

MS_BOOL HalIspInputMask(ISP_HAL_HANDLE hnd, unsigned int ch, MS_BOOL OnOff);

int ISP_HDRReadDynamicAlignEst(ISP_HAL_HANDLE hnd, unsigned int dnr_engine, short unsigned int *pdnr_iq_dynamic_est);

void ISP_HAL_Dump_Reg(short unsigned int BankNo);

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

#endif
