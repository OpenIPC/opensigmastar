#ifndef _CHIP_COMMON_ISP_HAL_MERCURY6_PUB_HAL_ISP_H_
#define _CHIP_COMMON_ISP_HAL_MERCURY6_PUB_HAL_ISP_H_

#include "../../../../common/hal_isp_cmdq_if.h"
#include "../../../../common/mhal_common.h"
#include "../../../common/drv_ms_isp_general.h"
#include "cam_os_wrapper.h"
#include "hal_isp_af.h"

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

typedef struct
{
    u16 burst_cnt;
    u16 thrd;
} ISP_MOT_ATTR;

typedef struct
{
    u16 roi_x_offset;
    u16 roi_x_size;
    u16 roi_y_offset;
    u16 roi_y_size;
    u16 blk_x_offset;
    u16 blk_y_offset;
    u16 blk_width;
    u16 blk_height;
    u32 roi_div;
} ISP_RGBIR_WIN;

typedef struct
{
    u8 ir_mode;
    u8 mode4x4;
    u8 ir_offset_en;
    u8 dir_scaler;
    u16 oft_cmp_ratio;
    u8 oft_ratio_by_y_shift_0;
    u8 oft_ratio_by_y_shift_1;
    u8 oft_ratio_by_y_shift_2;
    u8 oft_ratio_by_y_shift_3;
    u8 oft_ratio_by_y_shift_4;
    u16 oft_r_ratio_by_y_0;
    u16 oft_r_ratio_by_y_1;
    u16 oft_r_ratio_by_y_2;
    u16 oft_r_ratio_by_y_3;
    u16 oft_r_ratio_by_y_4;
    u16 oft_r_ratio_by_y_5;
    u16 oft_g_ratio_by_y_0;
    u16 oft_g_ratio_by_y_1;
    u16 oft_g_ratio_by_y_2;
    u16 oft_g_ratio_by_y_3;
    u16 oft_g_ratio_by_y_4;
    u16 oft_g_ratio_by_y_5;
    u16 oft_b_ratio_by_y_0;
    u16 oft_b_ratio_by_y_1;
    u16 oft_b_ratio_by_y_2;
    u16 oft_b_ratio_by_y_3;
    u16 oft_b_ratio_by_y_4;
    u16 oft_b_ratio_by_y_5;
} ISP_RGBIR_ATTR;

typedef struct
{
    u16 u2BlkSize_x;
    u16 u2BlkSize_y;
    u16 u2BlkNum_x;
    u16 u2BlkNum_y;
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
    u8 bEnable;
    u16 u2Stawin_x_offset;
    u16 u2Stawin_x_size;
    u16 u2Stawin_y_offset;
    u16 u2Stawin_y_size;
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
    u8 bWbgIsHdrMode;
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
    ISP_DMA_PIPE4 = 4,
    ISP_DMA_PIPE5 = 5,
    ISP_DMA_PIPE6 = 6,
    ISP_DMA_PIPE7 = 7,
    ISP_DMA_PIPE8 = 8,
    ISP_DMA_PIPE9 = 9,
    ISP_DMA_PIPE10 = 10,
    ISP_DMA_PIPE11 = 11,
    ISP_DMA_PIPE12 = 12,
    ISP_DMA_PIPE13 = 13,
    ISP_DMA_PIPE14 = 14,
    ISP_DMA_PIPE15 = 15,
    ISP_DMA_GENERAL = 16,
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
    u32 nXFactorM;
    u32 nXFactorN;
    u32 nYFactorM;
    u32 nYFactorN;
} IspBayerSclCfg_t;

typedef struct
{
    u16 blkSadMin[12];
    u32 sum_noiseMean[12];
    u16 count_noiseMean[12];
    u32 sum_noiseStd[12];
    u16 count_noiseStd[12];
} IspHal_IQNoiseEst_sub;

typedef struct
{
    IspHal_IQNoiseEst_sub r;
    IspHal_IQNoiseEst_sub g;
    IspHal_IQNoiseEst_sub b;
    u16 dummy0;
    u16 dummy1;
    u16 dummy2;
    u16 dummy3;
} Isphal_IQNoiseEst_t;

typedef struct
{
    u16 ratioBase1024[16];
} Isphal_IQHdrDynamicEst_t;

typedef void *ISP_HAL_HANDLE;

int HalIsp_IsHwPost3DNR(void);

u32 HalIsp_3DNR_CalRefBufSize(u32 nWidth, u32 nHeight, IspDNRDataArrange_e eDataMode, IspDNRBitDepth_e eBitDepth, IspDNRDramRowMode_e eRowNum, IspDNRBlockWidth_e eBlockWidth);

u32 HalIsp_3DNR_CalHistBufSize(u32 nWidth, u32 nHeight, IspDNRPreHistDS_e ePreHistDS);

int HalIsp_HwStatisticsMemSize(void);

void HalIsp_HwStatisticsBuffAddrAssign(ISP_HAL_HANDLE hnd, void *pVirtAddr, u32 u32PhysAddr);

unsigned int HalIsp_HwStatisticsGetSizeAE(void);

unsigned int HalIsp_HwStatisticsGetSizeAWB(void);

unsigned int HalIsp_HwStatisticsGetSizeHisto(void);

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

int HalIsp_Init(ISP_HAL_HANDLE *p_handle);

int HalIsp_InitReg(ISP_HAL_HANDLE hnd);

int HalIsp_Deinit(ISP_HAL_HANDLE hnd);

int HalIsp_InitSwIfWdma(ISP_HAL_HANDLE hnd);

int HalIsp_DeinitSwIfWdma(ISP_HAL_HANDLE hnd);

int HalIsp_ShowInfo(ISP_HAL_HANDLE hnd, char *sBuf, unsigned int nStrLen);

u32 ISP_GetDbgRotBaseAddr(ISP_HAL_HANDLE hnd);

u32 ISP_GetDbgMiscDone(ISP_HAL_HANDLE hnd);

IspCmdqIf_t *HalIsp_ChangeCmdqIF(ISP_HAL_HANDLE *hnd, IspCmdqIf_t *pNew);

void HalIsp_ClrCmdqIrq(ISP_HAL_HANDLE hnd, u32 u32Event);

void HalIsp_MaskCmdqIrq(ISP_HAL_HANDLE hnd, u32 u32Event, MS_BOOL bEn);

void HalIsp_ForceCmdqIrq(ISP_HAL_HANDLE hnd, u32 u32Event, MS_BOOL bEn);

void HalIsp_PollCmdqIrq(ISP_HAL_HANDLE hnd, u32 u32Event, u32 u32PollTime);

u32 HalIsp_GetCmdqBuffSizePerFrame(void);

int ISP_GetIpCmdsqTrigBusId(ISP_HAL_HANDLE hnd, u32 u32Event);

int ISP_AWB_SetWin(ISP_HAL_HANDLE hnd, RECT_t tImgSize, ISP_AWB_WIN win);

int ISP_AWB_SourceSelect(ISP_HAL_HANDLE hnd, volatile ISP_AWB_SOURCE_SELECT eSource);

int ISP_AWB_GetSourceSelect(ISP_HAL_HANDLE hnd, ISP_AWB_SOURCE_SELECT *peSource);

int ISP_RDMAEnable(ISP_HAL_HANDLE hnd, IspDmaId_e id, MS_BOOL enable);

int ISP_RDMAAuto(ISP_HAL_HANDLE hnd, IspDmaId_e id, MS_BOOL enable);

int ISP_RDMASwTrig(ISP_HAL_HANDLE hnd, IspDmaId_e id);

int ISP_RDMAReqThd(ISP_HAL_HANDLE hnd, IspDmaId_e id, int thd);

int ISP_RDMAReqBustNum(ISP_HAL_HANDLE hnd, IspDmaId_e id, int num);

int ISP_RDMABaseAddr(ISP_HAL_HANDLE hnd, IspDmaId_e id, unsigned int addr);

int ISP_RDMAReset(ISP_HAL_HANDLE hnd, IspDmaId_e id);

int ISP_RDMASetPitch(ISP_HAL_HANDLE hnd, IspDmaId_e id, int width, int height, ISP_DATAPRECISION prec, u32 u32Pitch, u16 u16StartX);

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

int ISP_DMA_DBF_Enable(ISP_HAL_HANDLE hnd, IspDmaId_e id, MS_BOOL bEn);

unsigned int ISP_ExtWdmaGetId(void);

int ISP_IsExtWdam420(void);

int ISP_IsExtWdam2(void);

MS_BOOL HalIsp_IsExtWdamEnable(ISP_HAL_HANDLE hnd);

int HalIsp_ExtWdmaEnable(ISP_HAL_HANDLE hnd, MS_BOOL bEnable, MS_BOOL bForceRiuEn);

u16 HalIsp_ExtWdmaGetLineCnt(ISP_HAL_HANDLE hnd);

int HalIsp_ExtWdmaActConfig(ISP_HAL_HANDLE hnd, ISP_EXT_WDMA_ATTR tIspExtWdmaAttr);

int ISP_SetISPCrop(ISP_HAL_HANDLE hnd, ISP_PIPE_e isp_pipe, ISP_CROP_WIN win);

int ISP_GetISPCrop(ISP_HAL_HANDLE hnd, ISP_PIPE_e isp_pipe, ISP_CROP_WIN *win);

int ISP_SetWDMACrop(ISP_HAL_HANDLE hnd, ISP_PIPE_e isp_pipe, ISP_CROP_WIN win);

int ISP_SetBayerScaler(ISP_HAL_HANDLE hnd, ISP_PIPE_e isp_pipe, IspBayerSclCfg_t *pBSCfg);

int ISP_ConfigIspPipeSrcMux(ISP_HAL_HANDLE hnd, unsigned int nPipe, unsigned int nAffId, unsigned int nVcCh);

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

int ISP_IQEnable(ISP_HAL_HANDLE hnd, ISP_IQ_BLK blk, u8 enable);

int ISP_EnableISP(ISP_HAL_HANDLE hnd, ISP_PIPE_e isp_pipe, MS_BOOL enable);

int ISP_SWReset(ISP_HAL_HANDLE hnd, ISP_PIPE_e isp_pipe, MS_BOOL enable);

void ISP_IrqResetIp(ISP_HAL_HANDLE hnd, u32 nResetIpFlag);

int ISP_Dma420SwReset(ISP_HAL_HANDLE hnd, MS_BOOL enable);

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

int ISP_AWB_SetStatsBuf(ISP_HAL_HANDLE hnd, u32 miu_addr);

int ISP_HISTO_SetStatsBuf(ISP_HAL_HANDLE hnd, u32 miu_addr);

int ISP_AE_StatsEnable(ISP_HAL_HANDLE hnd, MS_BOOL enable);

int ISP_AE_SetWin(ISP_HAL_HANDLE hnd, ISP_AE_WIN win);

int ISP_AF_StatsEnable(ISP_HAL_HANDLE hnd, MS_BOOL enable, MS_BOOL bInit);

int ISP_AF_SourceSelect(ISP_HAL_HANDLE hnd, volatile ISP_AF_SOURCE_SELECT eSource);

int ISP_AF_GetSourceSelect(ISP_HAL_HANDLE hnd, u8 *eSource);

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

u16 ISP_GetFifoMaxValid(ISP_HAL_HANDLE hnd, IspDmaId_e id);

int ISP_SetIspOutputLineCountInt(ISP_HAL_HANDLE hnd, ISP_PIPE_e isp_pipe, volatile u32 Line);

int ISP_SetLineCountInt0(ISP_HAL_HANDLE hnd, u32 Line);

int ISP_SetHDRBufLineCountY(ISP_HAL_HANDLE hnd, u32 Line);

int ISP_SetHDRCoreLineCountY(ISP_HAL_HANDLE hnd, u32 Line);

u32 ISP_GetDbgInputLineCnt(ISP_HAL_HANDLE hnd);

int ISP_WdmaEnable(ISP_HAL_HANDLE hnd, IspDmaId_e id, MS_BOOL enable, MS_BOOL bForceRiuEn);

int ISP_WdmaReset(ISP_HAL_HANDLE hnd, IspDmaId_e id);

int ISP_RAW_Store_Mode(ISP_HAL_HANDLE hnd, IspDmaId_e eIspDmaId, ISP_DMA_POSITION_e eIspDmaPos, unsigned int nMode);

int ISP_RAW_Fetch_Mode(ISP_HAL_HANDLE hnd, IspDmaId_e eIspDmaId, ISP_DMA_POSITION_e eIspDmaPos, u32 nMode);

int ISP_4Pixel_Data_Pak_AtMsb_To_Wdma(ISP_HAL_HANDLE hnd, IspDmaId_e eIspDmaId, MS_BOOL enable);

int ISP_EnableISP_HDR(ISP_HAL_HANDLE hnd, MS_BOOL enable);

int ISP_SetRdmaFenceID(ISP_HAL_HANDLE hnd, IspDmaId_e id, u16 nFenceID);

u16 ISP_GetRdmaFenceID(ISP_HAL_HANDLE hnd, IspDmaId_e id);

int ISP_SetDebugFenceID(ISP_HAL_HANDLE hnd, u16 id, u16 nFenceID);

u16 ISP_GetDebugFenceID(ISP_HAL_HANDLE hnd, u16 id);

int ISP_StatisticsMloadMiuSel(ISP_HAL_HANDLE hnd, u16 statistics_mload_miu_sel);

int ISP_Statistics1MiuSel(ISP_HAL_HANDLE hnd, u16 statistics1_miu_sel);

int ISP_RDMAMiuSel(ISP_HAL_HANDLE hnd, IspDmaId_e id, u16 rdma_miu_sel);

int ISP_RDMABaseAddrEx(ISP_HAL_HANDLE hnd, IspDmaId_e id, unsigned int addr, u16 frame_index);

int ISP_RDMASetFrameIndexMode(ISP_HAL_HANDLE hnd, IspDmaId_e id, u16 frame_index_mode);

int ISP_RdmaVsyncFromLineOrExt(ISP_HAL_HANDLE hnd, IspDmaId_e id, u16 ext_or_line_num);

int ISP_RdmaAutoTriggerModeSelect(ISP_HAL_HANDLE hnd, IspDmaId_e id, u16 auto_trigger_mode_sel);

int ISP_WDMAMiuSel(ISP_HAL_HANDLE hnd, IspDmaId_e id, u16 wdma_miu_sel);

int ISP_WDMABaseAddrEx(ISP_HAL_HANDLE hnd, IspDmaId_e id, unsigned int addr, u16 frame_index);

int ISP_WDMASetFrameIndexMode(ISP_HAL_HANDLE hnd, IspDmaId_e id, u16 frame_index_mode);

int ISP_WdmaGenVsyncLineToRdma(ISP_HAL_HANDLE hnd, IspDmaId_e id, u16 vsync_line);

int ISP_InputImageResolution(ISP_HAL_HANDLE hnd, ISP_PIPE_e isp_pipe, u16 in_width, u16 in_height);

int ISP_DNRPreHistDsSelect(ISP_HAL_HANDLE hnd, u32 dnr_engine, IspDNRPreHistDS_e ePreHistDSMode);

int ISP_DNRSetRdmaConfig(ISP_HAL_HANDLE hnd, u32 dnr_engine, u16 u16Width, u16 u16Height, Isp3DNRCompressLevel_e dnr_comp_level, IspDNRPreHistDS_e ePreHistDSMode, u8 u8ReqThrd, u8 u8ReqMax);

int ISP_DNRSetWdmaConfig(ISP_HAL_HANDLE hnd, u32 dnr_engine, u16 u16Width, u16 u16Height, Isp3DNRCompressLevel_e dnr_comp_level, IspDNRPreHistDS_e ePreHistDSMode, u8 u8ReqThrd, u8 u8ReqMax);

int ISP_DNRSetInputImageResolution(ISP_HAL_HANDLE hnd, u32 dnr_engine, u16 u16Width, u16 u16Height);

int ISP_DNRSetBayerFmt(ISP_HAL_HANDLE hnd, u32 dnr_engine, SEN_BAYER bayer);

int ISP_DNRSetHistoryFrameAddress(ISP_HAL_HANDLE hnd, u32 dnr_engine, u32 u32Buffer);

int ISP_DNRSetReferenceFrameAddress(ISP_HAL_HANDLE hnd, u32 dnr_engine, u32 *pRdmaBuf, u32 *pWdmaBuf, MS_BOOL bRingEn);

int ISP_DNRTrigger1stFrame(ISP_HAL_HANDLE hnd, u32 dnr_engine);

int ISP_DNREngineParallelMode(ISP_HAL_HANDLE hnd, MS_BOOL enable);

int ISP_DNREngineClockEnable(ISP_HAL_HANDLE hnd, u32 dnr_engine, MS_BOOL enable);

int ISP_DNREngineEnable(ISP_HAL_HANDLE hnd, u32 dnr_engine, MS_BOOL enable);

int ISP_DNREngineSWReset(ISP_HAL_HANDLE hnd, u32 dnr_engine, MS_BOOL reset);

int ISP_DNRReadIQNoiseEst(ISP_HAL_HANDLE hnd, u32 dnr_engine, u16 *pdnr_iq_noise_est, u16 *pSrcNE);

int ISP_DNRRdmaMiuSel(ISP_HAL_HANDLE hnd, u32 dnr_engine, u16 dnr_rmda_miu_sel);

int ISP_DNRWdmaMiuSel(ISP_HAL_HANDLE hnd, u32 dnr_engine, u16 dnr_wmda_miu_sel);

int ISP_DNRCompressBitDepth(ISP_HAL_HANDLE hnd, u32 dnr_engine, Isp3DNRCompressLevel_e dnr_comp_level, u16 u16Width);

int ISP_DNRSetDMARingMode(ISP_HAL_HANDLE hnd, MS_BOOL enable);

int ISP_DNRDataArrangeMode(ISP_HAL_HANDLE hnd, IspDNRDataArrange_e eArrangeMode);

int ISP_DNRSetBlockWidth(ISP_HAL_HANDLE hnd, IspDNRBlockWidth_e eBlockWidth);

int ISP_DNRDramRowMode(ISP_HAL_HANDLE hnd, IspDNRDramRowMode_e eRowMode);

int ISP_DNRBlockHorizontalCnt(ISP_HAL_HANDLE hnd, u16 u16BlockCnt);

int ISP_3DNR_PV_Enable(ISP_HAL_HANDLE hnd);

int ISP_IMI_Enable(ISP_HAL_HANDLE hnd, MS_BOOL bEn, u32 nMiuAddr);

int ISP_IMI_ReservedSize(void);

int ISP_IMI_GetWidthLimit(void);

int ISP_ROTEngineEnable(ISP_HAL_HANDLE hnd, MS_BOOL enable);

int ISP_ROTRDMAEnable(ISP_HAL_HANDLE hnd, MS_BOOL enable);

int ISP_ROTSetRDMARingMode(ISP_HAL_HANDLE hnd, MS_BOOL enable, u8 u8BufNum);

int ISP_ROTBitDepth(ISP_HAL_HANDLE hnd, IspDNRBitDepth_e rot_bit_depth, u16 u16Width);

MS_BOOL ISP_RotEngineIsEnable(IspRotationType_e eRotDirection);

int ISP_ROTDirection(ISP_HAL_HANDLE hnd, IspRotationType_e eRotDirection);

int ISP_ROTSetRDMABaseAddr(ISP_HAL_HANDLE hnd, u32 *pu32AddrBase, MS_BOOL bRingEn);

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

MS_BOOL ISP_NE_IsSupported(void);

int ISP_NE_Enable(ISP_HAL_HANDLE hnd, MS_BOOL enable);

u32 ISP_NE_CalRefBufSize(void);

void ISP_WDRSetWdrMloadBuffer(ISP_HAL_HANDLE hnd, u32 u32Buffer);

void ISP_WDRSetWdrGlobalSize(ISP_HAL_HANDLE hnd, u16 u16Width, u16 u16Height);

void ISP_WDRSetWdrLocalSize(ISP_HAL_HANDLE hnd, u16 u16Width, u16 u16Height);

void ISP_WDRSetWdrLocalSizeEX(ISP_HAL_HANDLE hnd, u16 u16Width, u16 u16Height, u8 u8BoxNum, u8 u8BoxToWinRatio);

int ISP_WDRReadDefogStatis(ISP_HAL_HANDLE hnd, u16 *pdefog_statis);

int ISP_WDRMultipleFrameEnable(ISP_HAL_HANDLE hnd, MS_BOOL bEnable);

void ISP_SaveDebugValue(ISP_HAL_HANDLE hnd, u16 value);

unsigned int HalIspVif_GetHdrChOffset(void);

unsigned int HalIspVif_GetSensorMask(ISP_HAL_HANDLE hnd);

MS_BOOL HalIspVif_SensorMask(ISP_HAL_HANDLE hnd, u32 ch, MS_BOOL OnOff);

MS_BOOL HalIspGetInputMask(ISP_HAL_HANDLE hnd, u32 ch);

MS_BOOL HalIspInputMask(ISP_HAL_HANDLE hnd, u32 ch, MS_BOOL OnOff);
void HalIspInputMask_RegShadow(ISP_HAL_HANDLE hnd, u32 ch, MS_BOOL bShadow);

int ISP_HDRReadDynamicAlignEst(ISP_HAL_HANDLE hnd, u32 dnr_engine, u16 *pdnr_iq_dynamic_est);

void ISP_HAL_Dump_Reg(u16 BankNo);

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

#endif
