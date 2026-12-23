#ifndef _MHAL_CHIP_COMMON_ISP_HAL_INFINITY6C_PUB_HAL_ISP_H_
#define _MHAL_CHIP_COMMON_ISP_HAL_INFINITY6C_PUB_HAL_ISP_H_

#include "../../../../common/hal_isp_cmdq_if.h"
#include "../../../../common/mhal_common.h"
#include "../../../common/drv_ms_isp_general.h"
#include "cam_os_wrapper.h"
#include "hal_isp_af.h"
#include "ms_platform.h"

typedef enum
{
    E_AE_SOURCE_FROM_P0_OBC_BF_HDR = 2,
    E_AE_SOURCE_FROM_P0_WBG_BF_HDR = 3,
    E_AE_SOURCE_FROM_P0_ALSC_AF_HDR = 4,
    E_AE_SOURCE_FROM_P0_WBG_AF_HDR = 5,
    E_AE_SOURCE_FROM_P1_OBC_BF_HDR = 6,
    E_AE_SOURCE_FROM_P1_WBG_BF_HDR = 7,
    E_AE_SOURCE_RDMA_OUT = 8,
} ISP_AE_SOURCE_SELECT_e;

typedef enum
{
    E_HISTO_SOURCE_FROM_P0_OBC_BF_HDR = 2,
    E_HISTO_SOURCE_FROM_P0_WBG_BF_HDR = 3,
    E_HISTO_SOURCE_FROM_P0_ALSC_AF_HDR = 4,
    E_HISTO_SOURCE_FROM_P0_WBG_AF_HDR = 5,
    E_HISTO_SOURCE_FROM_P1_OBC_BF_HDR = 6,
    E_HISTO_SOURCE_FROM_P1_WBG_BF_HDR = 7,
    E_HISTO_SOURCE_RDMA_OUT = 8,
} ISP_HISTO_SOURCE_SELECT_e;

typedef enum
{
    E_AF_SOURCE_BF_3DNR = 0,
    E_AF_SOURCE_FROM_P0_OBC_BF_HDR = 2,
    E_AF_SOURCE_FROM_P0_WBG_BF_HDR = 3,
    E_AF_SOURCE_FROM_P0_ALSC_AF_HDR = 4,
    E_AF_SOURCE_FROM_P0_WBG_AF_HDR = 5,
    E_AF_SOURCE_FROM_P1_OBC_BF_HDR = 6,
    E_AF_SOURCE_FROM_P1_WBG_BF_HDR = 7,
    E_AF_SOURCE_RDMA_OUT = 8,
} ISP_AF_SOURCE_SELECT_e;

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
} IspRgbirWin_t;

typedef enum
{
    E_AWB_SOURCE_P0_OBC_BF_HDR = 2,
    E_AWB_SOURCE_P0_ALSC_AF_HDR = 4,
    E_AWB_SOURCE_P1_OBC_BF_HDR = 6,
    E_AWB_SOURCE_RDMA_OUT = 8,
} ISP_AWB_SOURCE_SELECT_e;

typedef enum
{
    E_AEAWB_MODE_CONT = 0,
    E_AEAWB_MODE_ONCE = 1,
} ISP_AEAWB_STATS_MODE_e;

typedef enum
{
    E_ISP_WMUX_SIF = 0,
    E_ISP_WMUX_ISP = 1,
    E_ISP_WMUX_ISPDS = 2,
    E_ISP_WMUX_ISPSWAPYC = 3,
    E_ISP_WMUX_VDOS = 4,
    E_ISP_WMUX_ISP_GREY = 5,
    E_ISP_WMUX_ISP_OUT = 6,
    E_ISP_WMUX_RGBIR_IN = 7,
} ISP_WMUX_e;

typedef enum
{
    E_SEN_DATATYPE_YUV = 0,
    E_SEN_DATATYPE_BAYER = 1,
} SEN_DATATYPE_e;

typedef enum
{
    E_SEN_10TO12_1121110 = 0,
    E_SEN_10TO12_11200 = 1,
} SEN_FMT_CONV_MODE_e;

typedef enum
{
    E_SEN_YCODR_CY = 0,
    E_SEN_YCODR_YC = 1,
} SEN_YC_ORDER_e;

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
} IqWbgCfg_t;

typedef enum
{
    E_ISP_PIPE_0 = 0,
    E_ISP_PIPE_1 = 1,
    E_ISP_PIPE_2 = 2,
    E_ISP_PIPE_MAX = 3,
} ISP_PIPE_e;

typedef enum
{
    E_ISP_DMA_PIPE0 = 0,
    E_ISP_DMA_PIPE1 = 1,
    E_ISP_DMA_PIPE2 = 2,
    E_ISP_DMA_PIPE3 = 3,
    E_ISP_DMA_GENERAL = 4,
    E_ISP_DMA_EXT_PIPE0 = 8,
    E_ISP_DMA_EXT_PIPE1 = 9,
    E_ISP_DMA_EXT_PIPE2 = 10,
} IspDmaId_e;

typedef enum
{
    E_ISP_SEG_0 = 0,
    E_ISP_SEG_1 = 1,
    E_ISP_SEG_2 = 2,
    E_ISP_SEG_3 = 3,
    E_ISP_SEG_4 = 4,
    E_ISP_SEG_MAX = 5,
} ISP_SEG_e;

typedef enum
{
    E_ISP_EXTWDMA_HDROUT = 0,
    E_ISP_EXTWDMA_BF_3DNR = 1,
    E_ISP_EXTWDMA_BF_WDR = 2,
    E_ISP_EXTWDMA_BF_RGB2YUV = 3,
} IspSegExtWdmaId_e;

typedef enum
{
    E_ISP_DMA_POSITION_HEAD = 0,
    E_ISP_DMA_POSITION_TAIL = 1,
} ISP_DMA_POSITION_e;

typedef enum
{
    ISP_DSC_RetCase_Width = 0,
    ISP_DSC_RetCase_Sensor0Vsize = 1,
    ISP_DSC_RetCase_BitsPerPixel = 2,
    ISP_DSC_RetCase_ChunkSize = 3,
} ISP_DSC_RET_e;

typedef void *ISP_HAL_HANDLE;

void IspHalDbgWdrSetParam(u32 uBg1X, u32 uBg1Y, u32 uBg2Ly2S, u32 uBg3Ly3S);

MS_BOOL HalIspIsPreRotMode(IspRotationType_e eRotType);

MS_BOOL HalIspIsHwPreRotSupported(void);

int HalIspIsHwPost3DNR(void);

u32 HalIsp3dnrGetRefBufSizeByLevel(u32 nWidth, u32 nHeight, Isp3DNRCompressLevel_e eDnrCompressLevel);

u32 HalIsp3dnrGetHistBufSize(u32 nWidth, u32 nHeight, IspDNRPreHistDS_e ePreHistDS);

int HalIspHwStatisticsMemSize(void);

void HalIspHwStatisticsBuffAddrAssign(ISP_HAL_HANDLE hnd, void *pVirtAddr, ss_miu_addr_t u32PhysAddr);

unsigned int HalIspHwStatisticsGetSizeAE(void);

unsigned int HalIspHwStatisticsGetSizeAWB(void);

unsigned int HalIspHwStatisticsGetSizeHisto(void);

unsigned int HalIspHwStatisticsGetSizeAF(void);

unsigned int HalIspHwStatisticsGetSizeRgbir(void);

unsigned int HalIspHwStatisticsGetSizeNE(void);

void *HalIspHwStatisticsGetBuffInfoAE(ISP_HAL_HANDLE hnd, unsigned int nAeIndex);

void *HalIspHwStatisticsGetBuffInfoAWB(ISP_HAL_HANDLE hnd, unsigned int nAwbIndex);

void *HalIspHwStatisticsGetBuffInfoHisto(ISP_HAL_HANDLE hnd, unsigned int nHistoIndex);

void *HalIspHwStatisticsGetBuffInfoAF(ISP_HAL_HANDLE hnd, unsigned int nAfIndex);

void *HalIspHwStatisticsGetBuffInfoRgbir(ISP_HAL_HANDLE hnd, unsigned int nRgbirIndex);

void *HalIspHwStatisticsGetBuffInfoNE(ISP_HAL_HANDLE hnd, unsigned int nNeIndex);

unsigned int HalIspHwStatisticsGetOffsetAE(unsigned int nAeIndex);

unsigned int HalIspHwStatisticsGetOffsetAWB(unsigned int nAwbIndex);

unsigned int HalIspHwStatisticsGetOffsetHisto(unsigned int nHistoIndex);

unsigned int HalIspHwStatisticsGetOffsetAF(unsigned int nAfIndex);

unsigned int HalIspHwStatisticsGetOffsetRgbir(unsigned int nRgbirIndex);

unsigned int HalIspHwStatisticsGetOffsetNE(unsigned int nNeIndex);

int HalIspAwbStatisticSrcConfig(ISP_HAL_HANDLE hnd, IspInOutAttr_t *ptIspInOutAttr, ISP_AWB_SOURCE_SELECT_e eAwbSrcSel, RECT_t *ptAwbCrop);

int HalIspHistoStatisticSrcConfig(ISP_HAL_HANDLE hnd, IspInOutAttr_t *ptIspInOutAttr, ISP_HISTO_SOURCE_SELECT_e eHistoSrcSel, ISP_HISTO_WIN *ptHistoWin, int idx);

void HalIsp3AStatisticConfig(ISP_HAL_HANDLE hnd, IspInOutAttr_t *ptIspInOutAttr, RECT_t *ptAeCrop, RECT_t *ptAwbCrop, u32 *pu32HistoInWidth, u32 *pu32HistoInHeight, u32 *pu32AfInWidth, u32 *pu32AfInHeight);

int HalIspAfFilterAttrConfig(ISP_HAL_HANDLE hnd, IspInOutAttr_t *ptIspInOutAttr);

int HalIspAfFilterSqConfig(ISP_HAL_HANDLE hnd, IspInOutAttr_t *ptIspInOutAttr);

int HalIspAfBnrConfig(ISP_HAL_HANDLE hnd, IspInOutAttr_t *ptIspInOutAttr);

int HalIspAfYParamConfig(ISP_HAL_HANDLE hnd, IspInOutAttr_t *ptIspInOutAttr);

int HalIspAfPreFilterConfig(ISP_HAL_HANDLE hnd, IspInOutAttr_t *ptIspInOutAttr);

int HalIspAfFirFilterConfig(ISP_HAL_HANDLE hnd, IspInOutAttr_t *ptIspInOutAttr);

int HalIspAfYMapConfig(ISP_HAL_HANDLE hnd, IspInOutAttr_t *ptIspInOutAttr);

int HalIspAfLdgConfig(ISP_HAL_HANDLE hnd, IspInOutAttr_t *ptIspInOutAttr);

int HalIspAfPeakModeConfig(ISP_HAL_HANDLE hnd, IspInOutAttr_t *ptIspInOutAttr);

int HalIspAfGModeConfig(ISP_HAL_HANDLE hnd, IspInOutAttr_t *ptIspInOutAttr);

int HalIspInit(u32 nDevId, ISP_HAL_HANDLE *p_handle);

int HalIspInitReg(ISP_HAL_HANDLE hnd);

int HalIspDeinit(ISP_HAL_HANDLE hnd);

int HalIspInitSwIfWdma(ISP_HAL_HANDLE hnd);

int HalIspDeinitSwIfWdma(ISP_HAL_HANDLE hnd);

int HalIspShowInfo(ISP_HAL_HANDLE hnd, char *sBuf, unsigned int nStrLen);

MS_BOOL HalIspIsFrameMode(ISP_HAL_HANDLE hnd);

u32 HalIspGetDbgRotBaseAddr(ISP_HAL_HANDLE hnd);

IspCmdqIf_t *HalIspChangeCmdqIF(ISP_HAL_HANDLE *hnd, IspCmdqIf_t *pNew);

void HalIspClrCmdqIrq(ISP_HAL_HANDLE hnd, u32 u32Event);

void HalIspMaskCmdqIrq(ISP_HAL_HANDLE hnd, u32 u32Event, MS_BOOL bEn);

void HalIspForceCmdqIrq(ISP_HAL_HANDLE hnd, u32 u32Event, MS_BOOL bEn);

void HalIspPollCmdqIrq(ISP_HAL_HANDLE hnd, u32 u32Event, u32 u32PollTime);

u32 HalIspGetCmdqBuffSizePerFrame(void);

int HalIspGetIpCmdsqTrigBusId(u32 nDevId, ISP_HAL_HANDLE hnd, u32 u32Event);

int HalIspAwbSetWin(ISP_HAL_HANDLE hnd, RECT_t tImgSize, ISP_AWB_WIN win);

int HalIspAwbSourceSelect(ISP_HAL_HANDLE hnd, volatile ISP_AWB_SOURCE_SELECT_e eSource);

int HalIspAwbGetSourceSelect(ISP_HAL_HANDLE hnd, ISP_AWB_SOURCE_SELECT_e *peSource);

int HalIspRdmaEnable(ISP_HAL_HANDLE hnd, IspDmaId_e id, MS_BOOL enable);

int HalIspRdmaAuto(ISP_HAL_HANDLE hnd, IspDmaId_e id, MS_BOOL enable);

int HalIspRdmaSwTrig(ISP_HAL_HANDLE hnd, IspDmaId_e id);

int HalIspRdmaReqThd(ISP_HAL_HANDLE hnd, IspDmaId_e id, int thd);

int HalIspRdmaReqBustNum(ISP_HAL_HANDLE hnd, IspDmaId_e id, int num);

int HalIspRdmaBaseAddr(ISP_HAL_HANDLE hnd, IspDmaId_e id, ss_miu_addr_t addr);

int HalIspRdmaReset(ISP_HAL_HANDLE hnd, IspDmaId_e id);

int HalIspRdmaSetPitch(ISP_HAL_HANDLE hnd, IspDmaId_e id, int width, int height, ISP_DATAPRECISION prec, u32 u32Pitch, u16 u16StartX);

int HalIspRdmaBypassDe(ISP_HAL_HANDLE hnd, IspDmaId_e id, MS_BOOL enable);

int HalIspRdmaSetFifoSize(ISP_HAL_HANDLE hnd, IspDmaId_e id, u16 u16Size);

int HalIspWdmaSetFifoSize(ISP_HAL_HANDLE hnd, IspDmaId_e id, u16 u16Size);

int HalIspRdmaSetCrcMode(ISP_HAL_HANDLE hnd, IspDmaId_e id, MHalCrcMode_e eCrcMode);

int HalIspDmaFetchRingBufferEnable(ISP_HAL_HANDLE hnd, IspDmaId_e id, MS_BOOL enable);

int HalIspDmaFetchSetRingBufferSize(ISP_HAL_HANDLE hnd, IspDmaId_e id, int size);

int HalIspRdma0Y2BEnable(ISP_HAL_HANDLE hnd, MS_BOOL enable);

int HalIspRdma0Y2BDiEnable(ISP_HAL_HANDLE hnd, MS_BOOL enable);

int HalIspRdma0Y2BSwapYC(ISP_HAL_HANDLE hnd, MS_BOOL bYcSwap);

int HalIspRdma0Y2BSwapUV(ISP_HAL_HANDLE hnd, MS_BOOL bUvSwap);

int HalIspRdma0Y2B422to444Mode(ISP_HAL_HANDLE hnd, YUV422_TO_444_MODE eMode);

int HalIspWdmaAuto(ISP_HAL_HANDLE hnd, IspDmaId_e id, MS_BOOL enable);

int HalIspWdmaSwTrig(ISP_HAL_HANDLE hnd, IspDmaId_e id);

int HalIspWdmaSetHighPri(ISP_HAL_HANDLE hnd, IspDmaId_e id, MS_BOOL enable);

int HalIspWdmaReqThd(ISP_HAL_HANDLE hnd, IspDmaId_e id, int thd);

int HalIspWdmaReqHighPriThd(ISP_HAL_HANDLE hnd, IspDmaId_e id, int thd);

int HalIspWdmaReqBustNum(ISP_HAL_HANDLE hnd, IspDmaId_e id, int num);

int HalIspWdmaStatusClear(ISP_HAL_HANDLE hnd, IspDmaId_e id);

int HalIspWdmaBaseAddr(ISP_HAL_HANDLE hnd, IspDmaId_e id, ss_miu_addr_t addr);

int HalIspDmaRingBufferEnable(ISP_HAL_HANDLE hnd, IspDmaId_e id, MS_BOOL enable);

int HalIspDmaSetRingBufferSize(ISP_HAL_HANDLE hnd, IspDmaId_e id, int size);

int HalIspWdmaSetPitch(ISP_HAL_HANDLE hnd, IspDmaId_e id, int width, int height, ISP_DATAPRECISION pitch);

int HalIspWdmaSetLineCnt(ISP_HAL_HANDLE hnd, IspDmaId_e id, unsigned int iline_cnt);

int HalIspDmaFbcEnable(ISP_HAL_HANDLE hnd, IspDmaId_e id, MS_BOOL enable);

int HalIspDmaFbdEnable(ISP_HAL_HANDLE hnd, IspDmaId_e id, MS_BOOL enable);

int HalIspWdmaFifoConfig(ISP_HAL_HANDLE hnd, MS_BOOL bHdrRtMode);

int HalIspDmaFbcVsyncSelection(ISP_HAL_HANDLE hnd, IspWdmaFbcVsyncSelection eSelection);

int HalIspDmaFbdFrameWidth(ISP_HAL_HANDLE hnd, IspDmaId_e id, int width);

int HalIspDmaDbfEnable(ISP_HAL_HANDLE hnd, IspDmaId_e id, MS_BOOL bEn);

unsigned int HalIspRgbIrDmaGetId(void);

int HalIspIsExtWdma420(void);

MS_BOOL HalIspIsExtWdmaEnable(ISP_HAL_HANDLE hnd);

int HalIspExtWdmaEnable(ISP_HAL_HANDLE hnd, MS_BOOL bEnable, MS_BOOL bForceRiuEn);

u16 HalIspExtWdmaGetLineCnt(ISP_HAL_HANDLE hnd);

int HalIspExtWdmaActConfig(ISP_HAL_HANDLE hnd, ISP_EXT_WDMA_ATTR tIspExtWdmaAttr);

int HalIspIsSegExtDma(void);

int HalIspConfigIspPipeSrcMux(ISP_HAL_HANDLE hnd, unsigned int nPipe, unsigned int nAffId, unsigned int nVcCh);

int HalIspSenDataType(ISP_HAL_HANDLE hnd, ISP_PIPE_e isp_pipe, SEN_DATATYPE_e type);

int HalIspSenDataPrecision(ISP_HAL_HANDLE hnd, IspDmaId_e eIspDmaId, ISP_DATAPRECISION fmt);

int HalIspSenFmtConv(ISP_HAL_HANDLE hnd, SEN_FMT_CONV_MODE_e method);

int HalIspSenBayerFmt(ISP_HAL_HANDLE hnd, ISP_PIPE_e isp_pipe, SEN_BAYER bayer);

int HalIspSenRgbirFmt(ISP_HAL_HANDLE hnd, SEN_RGBIR RGBIR_ID);

int HalIspSenYcOrder(ISP_HAL_HANDLE hnd, ISP_PIPE_e isp_pipe, SEN_YC_ORDER_e order);

int HalIspGetYuvPipeId(void);

int HalIspWmuxSrc(ISP_HAL_HANDLE hnd, ISP_PIPE_e isp_pipe, ISP_WMUX_e src);

int HalIspIcpAckTieEnable(ISP_HAL_HANDLE hnd, ISP_PIPE_e eIsp_Pipe, MS_BOOL enable);

int HalIspIqEnable(ISP_HAL_HANDLE hnd, ISP_IQ_BLK blk, u8 enable);

int HalIspEnableIsp(ISP_HAL_HANDLE hnd, ISP_PIPE_e isp_pipe, MS_BOOL enable);

int HalIspSwReset(ISP_HAL_HANDLE hnd, ISP_PIPE_e isp_pipe, MS_BOOL enable);

int HalIspIrqResetSwIf(ISP_HAL_HANDLE hnd, ISP_PIPE_e isp_pipe, MS_BOOL enable);

void HalIspIrqResetIp(ISP_HAL_HANDLE hnd, u32 nResetIpFlag);

int HalIspWdmaSwReset(ISP_HAL_HANDLE hnd, IspDmaId_e id, MS_BOOL enable, MS_BOOL bForceRiuEn);

int HalIspDma420SwReset(ISP_HAL_HANDLE hnd, MS_BOOL enable);

int HalIspRotationSwReset(ISP_HAL_HANDLE hnd, MS_BOOL enable);

int HalIspTnrSwReset(ISP_HAL_HANDLE hnd, MS_BOOL enable);

int HalIspEnableDblBuf(ISP_HAL_HANDLE hnd, ISP_PIPE_e isp_pipe, MS_BOOL enable);

int HalIspIsp2SclEnable(ISP_HAL_HANDLE hnd, MS_BOOL enable);

int HalIspDpcClkEnable(ISP_HAL_HANDLE hnd, MS_BOOL enable);

int HalIspWdrClkEnable(ISP_HAL_HANDLE hnd, MS_BOOL enable);

int HalIspInterfaceClkEnable(ISP_HAL_HANDLE hnd, ISP_PIPE_e isp_pipe, MS_BOOL enable);

int HalIspAeSetDgainP0(ISP_HAL_HANDLE hnd, int enable0, int dgain0, int enable1, int dgain1);

int HalIspAeSetDgainP1(ISP_HAL_HANDLE hnd, int enable, int dgain);

int HalIspAeSetDgainPost(ISP_HAL_HANDLE hnd, int enable, int dgain);

int HalIspAwbStatsEnable(ISP_HAL_HANDLE hnd, MS_BOOL enable);

int HalIspAwbGetStatsEnable(ISP_HAL_HANDLE hnd, MS_BOOL *penable);

int HalIspAeAwbStatsMode(ISP_HAL_HANDLE hnd, ISP_AEAWB_STATS_MODE_e mode);

int HalIspAwbSetStatsBuf(ISP_HAL_HANDLE hnd, ss_miu_addr_t miu_addr);

int HalIspAeStatsEnable(ISP_HAL_HANDLE hnd, MS_BOOL enable);

int HalIspAeSetWin(ISP_HAL_HANDLE hnd, ISP_AE_WIN win);

int HalIspAeSourceSelect(ISP_HAL_HANDLE hnd, volatile ISP_AE_SOURCE_SELECT_e eSource);

int HalIspAfStatsEnable(ISP_HAL_HANDLE hnd, MS_BOOL enable, MS_BOOL bInit);

int HalIspAfSourceSelect(ISP_HAL_HANDLE hnd, volatile ISP_AF_SOURCE_SELECT_e eSource);

int HalIspAfGetSourceSelect(ISP_HAL_HANDLE hnd, u8 *eSource);

int HalIspAfSetRoiMode(ISP_HAL_HANDLE hnd, ISP_AF_ROI_MODE_e mode, u32 vertical_block_number);

int HalIspAfGetRoiMode(ISP_HAL_HANDLE hnd, volatile ISP_AF_ROI_MODE_e *pmode, u32 *pvertical_block_number);

int HalIspAfSetBnr(ISP_HAL_HANDLE hnd, const IspAfBnr_t *pData);

int HalIspAfGetBnr(ISP_HAL_HANDLE hnd, volatile IspAfBnr_t *pData);

int HalIspAfSetYParam(ISP_HAL_HANDLE hnd, u8 r, u8 g, u8 b);

int HalIspAfGetYParam(ISP_HAL_HANDLE hnd, u8 *r, u8 *g, u8 *b);

int HalIspAfSetPreFilter(ISP_HAL_HANDLE hnd, const IspAfPreFilter_t *pData);

int HalIspAfGetPreFilter(ISP_HAL_HANDLE hnd, volatile IspAfPreFilter_t *pData);

int HalIspAfSetFirFilter(ISP_HAL_HANDLE hnd, const IspAfFirFilter_t *pData);

int HalIspAfGetFirFilter(ISP_HAL_HANDLE hnd, volatile IspAfFirFilter_t *pData);

int HalIspAfSetYMap(ISP_HAL_HANDLE hnd, const IspAfYMap_t *pData);

int HalIspAfGetYMap(ISP_HAL_HANDLE hnd, volatile IspAfYMap_t *pData);

int HalIspAfSetLdg(ISP_HAL_HANDLE hnd, const IspAfLdg_t *pData);

int HalIspAfGetLdg(ISP_HAL_HANDLE hnd, volatile IspAfLdg_t *pData);

int HalIspAfSetPeakMode(ISP_HAL_HANDLE hnd, const IspAfPeakMode_t *pData);

int HalIspAfGetPeakMode(ISP_HAL_HANDLE hnd, volatile IspAfPeakMode_t *pData);

int HalIspAfSetGMode(ISP_HAL_HANDLE hnd, const IspAfGMode_t *pData);

int HalIspAfGetGMode(ISP_HAL_HANDLE hnd, volatile IspAfGMode_t *pData);

int HalIspAfSetWins(ISP_HAL_HANDLE hnd, ISP_AF_WIN win, int idx, u8 af_src, u8 gmode_en);

int HalIspAfGetWins(ISP_HAL_HANDLE hnd, volatile ISP_AF_WIN *win, int idx);

int HalIspAfSetFilterAttr(ISP_HAL_HANDLE hnd, const IspAfFilterAttr_t *paf_filter_attr);

int HalIspAfGetFilterAttr(ISP_HAL_HANDLE hnd, volatile IspAfFilterAttr_t *paf_filter_attr);

int HalIspAfSetFilterSq(ISP_HAL_HANDLE hnd, const IspAfFilterSq_t *paf_filtersq);

int HalIspAfGetFilterSq(ISP_HAL_HANDLE hnd, volatile IspAfFilterSq_t *paf_filtersq);

int HalIspHistoStatsEnable(ISP_HAL_HANDLE hnd, MS_BOOL enable, int idx);

int HalIspHistoGetStatsEnable(ISP_HAL_HANDLE hnd, MS_BOOL *penable, int idx);

int HalIspHistoGetSourceSelect(ISP_HAL_HANDLE hnd, ISP_HISTO_SOURCE_SELECT_e *peSource, int idx);

int HalIspHistoSetWins(ISP_HAL_HANDLE hnd, ISP_HISTO_WIN *win, int idx);

int HalIspHistoGetWins(ISP_HAL_HANDLE hnd, volatile ISP_HISTO_WIN *win, int idx);

int HalIspHistoSetAttr(ISP_HAL_HANDLE hnd, ISP_HISTO_ATTR *attr);

int HalIspHistoSetStatsBuf(ISP_HAL_HANDLE hnd, ss_miu_addr_t miu_addr);

int HalIspRgbirStatsEnable(ISP_HAL_HANDLE hnd, MS_BOOL enable);

int HalIspRgbirSetWins(ISP_HAL_HANDLE hnd, IspRgbirWin_t *win);

int HalIspRgbirSetMonitorEnable(ISP_HAL_HANDLE hnd);

int HalIspLatchMode(ISP_HAL_HANDLE hnd, MS_BOOL enable);

u16 HalIspGetFifoMaxValid(ISP_HAL_HANDLE hnd, IspDmaId_e id);

int HalIspSetIspOutputLineCountInt(ISP_HAL_HANDLE hnd, ISP_PIPE_e isp_pipe, volatile u32 Line);

int HalIspSetLineCountInt0(ISP_HAL_HANDLE hnd, u32 Line);

int HalIspSetHdrBufLineCountY(ISP_HAL_HANDLE hnd, u32 Line);

int HalIspSetHdrCoreLineCountY(ISP_HAL_HANDLE hnd, u32 Line);

u32 HalIspGetDbgInputLineCnt(ISP_HAL_HANDLE hnd);

int HalIspWdmaEnable(ISP_HAL_HANDLE hnd, IspDmaId_e id, MS_BOOL enable, MS_BOOL bForceRiuEn);

int HalIspWdmaReset(ISP_HAL_HANDLE hnd, IspDmaId_e id);

int HalIspRawStoreMode(ISP_HAL_HANDLE hnd, IspDmaId_e eIspDmaId, ISP_DMA_POSITION_e eIspDmaPos, unsigned int nMode);

int HalIspRawFetchMode(ISP_HAL_HANDLE hnd, IspDmaId_e eIspDmaId, ISP_DMA_POSITION_e eIspDmaPos, u32 nMode);

int HalIsp4PixelDataPakAtMsbToWdma(ISP_HAL_HANDLE hnd, IspDmaId_e eIspDmaId, MS_BOOL enable);

int HalIspGamma16to12Enable(ISP_HAL_HANDLE hnd, u32 id, MS_BOOL enable);

int HalIspHdrEnable(ISP_HAL_HANDLE hnd, MS_BOOL enable);

int HalIspSetRdmaFenceID(ISP_HAL_HANDLE hnd, IspDmaId_e id, u16 nFenceID);

u16 HalIspGetRdmaFenceID(ISP_HAL_HANDLE hnd, IspDmaId_e id);

int HalIspSetDebugFenceID(ISP_HAL_HANDLE hnd, u16 id, u16 nFenceID);

u16 HalIspGetDebugFenceID(ISP_HAL_HANDLE hnd, u16 id);

void HalIspPollCmdqRegValue(ISP_HAL_HANDLE hnd, u32 u32Event, u32 nValue, u32 nMask, u32 u32PollTime);

int HalIspRdmaMiuSel(ISP_HAL_HANDLE hnd, IspDmaId_e id, u16 rdma_miu_sel);

int HalIspRdmaBaseAddrEx(ISP_HAL_HANDLE hnd, IspDmaId_e id, ss_miu_addr_t addr, u16 frame_index);

int HalIspRdmaSetFrameIndexMode(ISP_HAL_HANDLE hnd, IspDmaId_e id, u16 frame_index_mode);

int HalIspRdmaVsyncFromLineOrExt(ISP_HAL_HANDLE hnd, IspDmaId_e id, u16 ext_or_line_num);

int HalIspRdmaAutoTriggerModeSelect(ISP_HAL_HANDLE hnd, IspDmaId_e id, u16 auto_trigger_mode_sel);

int HalIspWdmaMiuSel(ISP_HAL_HANDLE hnd, IspDmaId_e id, u16 wdma_miu_sel);

int HalIspWdmaBaseAddrEx(ISP_HAL_HANDLE hnd, IspDmaId_e id, ss_miu_addr_t addr, u16 frame_index);

int HalIspWdmaSetFrameIndexMode(ISP_HAL_HANDLE hnd, IspDmaId_e id, u16 frame_index_mode);

int HalIspWdmaGenVsyncLineToRdma(ISP_HAL_HANDLE hnd, IspDmaId_e id, u16 vsync_line);

int HalIspInputImageResolution(ISP_HAL_HANDLE hnd, ISP_PIPE_e isp_pipe, u16 in_width, u16 in_height);

int HalIspDnrPreHistDsSelect(ISP_HAL_HANDLE hnd, u32 dnr_engine, IspDNRPreHistDS_e ePreHistDSMode, u16 u16Width);

int HalIspDnrSetRdmaConfig(ISP_HAL_HANDLE hnd, u32 dnr_engine, u16 u16Width, u16 u16Height, Isp3DNRCompressLevel_e eDnrCompressLevel, IspDNRPreHistDS_e ePreHistDSMode, u8 u8ReqThrd, u8 u8ReqMax);

int HalIspDnrSetWdmaConfig(ISP_HAL_HANDLE hnd, u32 dnr_engine, u16 u16Width, u16 u16Height, Isp3DNRCompressLevel_e eDnrCompressLevel, IspDNRPreHistDS_e ePreHistDSMode, u8 u8ReqThrd, u8 u8ReqMax);

int HalIspDnrSetInputImageResolution(ISP_HAL_HANDLE hnd, u32 dnr_engine, u16 u16Width, u16 u16Height);

int HalIspDnrSetBayerFmt(ISP_HAL_HANDLE hnd, u32 dnr_engine, SEN_BAYER bayer);

int HalIspDnrSetHistoryFrameAddress(ISP_HAL_HANDLE hnd, u32 dnr_engine, ss_miu_addr_t u32Buffer);

int HalIspDnrSetReferenceFrameAddress(ISP_HAL_HANDLE hnd, u32 dnr_engine, ss_miu_addr_t *pRdmaBuf, ss_miu_addr_t *pWdmaBuf, MS_BOOL bRingEn);

int HalIspDnrTrigger1stFrame(ISP_HAL_HANDLE hnd, u32 dnr_engine);

int HalIspDnrAfter1stFrame(ISP_HAL_HANDLE hnd, u32 dnr_engine, u32 u32FrameCount, IspInOutAttr_t *ptIspInOutAttr);

int HalIspDnrEngineClockEnable(ISP_HAL_HANDLE hnd, u32 dnr_engine, MS_BOOL enable);

int HalIspDnrEngineEnable(ISP_HAL_HANDLE hnd, u32 dnr_engine, MS_BOOL enable);

int HalIspDnrEngineSwReset(ISP_HAL_HANDLE hnd, u32 dnr_engine, MS_BOOL reset);

int HalIspDnrReadIqNoiseEst(ISP_HAL_HANDLE hnd, u32 dnr_engine, u16 *pdnr_iq_noise_est, u16 *pSrcNE);

int HalIspDnrRdmaMiuSel(ISP_HAL_HANDLE hnd, u32 dnr_engine, u16 dnr_rmda_miu_sel);

int HalIspDnrWdmaMiuSel(ISP_HAL_HANDLE hnd, u32 dnr_engine, u16 dnr_wmda_miu_sel);

int HalIspDnrCompressBitDepth(ISP_HAL_HANDLE hnd, u32 dnr_engine, Isp3DNRCompressLevel_e eDnrCompressLevel, u16 u16Width);

int HalIspDnrDataArrangeMode(ISP_HAL_HANDLE hnd, IspDNRDataArrange_e eArrangeMode);

int HalIsp3dnrPvEnable(ISP_HAL_HANDLE hnd);

int HalIspDnrSetCompressRounder(ISP_HAL_HANDLE hnd, Isp3DNRCompressLevel_e dnr_comp_level, IspDnrCompRounder_e eRounderSwingEn, u8 u8Rounder);

int HalIspDnrDscConfigPPS(ISP_HAL_HANDLE hnd, u32 dnr_engine, Isp3DNRCompressLevel_e dnr_comp_level, u16 u16Width, u16 u16Height);

u32 HalIspTnrGetBufSize(u32 nWidth, u32 nHeight, Isp3DNRCompressLevel_e eDnrCompressLevel);

int HalIspTnrSetFrameAddress(ISP_HAL_HANDLE hnd, ss_miu_addr_t *pRdmaBuf, ss_miu_addr_t *pWdmaBuf, MS_BOOL bRingEn);

int HalIspTnrSetRdmaConfig(ISP_HAL_HANDLE hnd, u16 u16Width, u16 u16Height, Isp3DNRCompressLevel_e eDnrCompressLevel, MS_BOOL bEn);

int HalIspTnrSetWdmaConfig(ISP_HAL_HANDLE hnd, u16 u16Width, u16 u16Height, Isp3DNRCompressLevel_e eDnrCompressLevel, MS_BOOL bEn);

int HalIspTnrEngineConfig(ISP_HAL_HANDLE hnd, Isp3DNRCompressLevel_e eDnrCompressLevel, MS_BOOL bEn);

int HalIspTnrEngineEnable(ISP_HAL_HANDLE hnd, MS_BOOL bEn);

int HalIspTnrEngineUpdate(ISP_HAL_HANDLE hnd, Isp3DNRCompressLevel_e eDnrCompressLevel, u32 u32FrameCount);

int HalIspImiEnable(ISP_HAL_HANDLE hnd, MS_BOOL bEn, ss_miu_addr_t nMiuAddr);

int HalIspImiReservedSize(void);

int HalIspImiGetWidthLimit(void);

int HalIspRotEngineEnable(ISP_HAL_HANDLE hnd, MS_BOOL enable);

int HalIspRotRdmaEnable(ISP_HAL_HANDLE hnd, MS_BOOL enable);

int HalIspRotSetRdmaRingMode(ISP_HAL_HANDLE hnd, MS_BOOL enable, u8 u8BufNum);

int HalIspRotBitDepth(ISP_HAL_HANDLE hnd, IspDNRBitDepth_e rot_bit_depth, u16 u16Width);

MS_BOOL HalIsp3DnrRotEngineIsTrue(IspRotationType_e eRotDirection);

int HalIspRotDirection(ISP_HAL_HANDLE hnd, IspRotationType_e eRotDirection);

int HalIspRotSetRdmaBaseAddr(ISP_HAL_HANDLE hnd, ss_miu_addr_t *pu32AddrBase, MS_BOOL bRingEn);

int HalIspRotSetFramePeriod(u32 nDevId, ISP_HAL_HANDLE hnd, u32 frame_period_by_us, u16 u16InWidth, u16 u16InHeight);

int HalIspRotRdmaMiuReqNum(ISP_HAL_HANDLE hnd, u8 u8ReqNum);

int HalIspRotRdmaMiuReqCycle(ISP_HAL_HANDLE hnd, u8 u8ReqCycle);

u16 HalIspRotGetOutputLineCnt(ISP_HAL_HANDLE hnd);

int HalIspRotConfig(ISP_HAL_HANDLE hnd, IspROTAttr_t *ptRotAttr, IspRotParam_t *ptIspRotParam_t);

MS_BOOL HalIspRotEngineMode(IspRotationType_e eRotDirection);

u32 HalIspRotCalBufSize(IspRotParam_t *ptIspRotParam_t, u16 u16IsRealTimeMode, u16 u16IsCalClockCost);

void HalIspRotReleaseBufSize(IspRotParam_t *ptIspRotParam_t);

int HalIspMotionEnable(ISP_HAL_HANDLE hnd, MS_BOOL enable);

int HalIspMotionSetBaseAddr(ISP_HAL_HANDLE hnd, ss_miu_addr_t *pu32WdmaAddrBase, ss_miu_addr_t *pu32RdmaAddrBase, MS_BOOL bRingEn);

int HalIspMotionWdmaMiuReqNum(ISP_HAL_HANDLE hnd, u8 u8ReqNum);

int HalIspMotionWdmaMiuReqCycle(ISP_HAL_HANDLE hnd, u8 u8ReqCycle);

int HalIspMotionRdmaMiuReqNum(ISP_HAL_HANDLE hnd, u8 u8ReqNum);

int HalIspMotionRdmaMiuReqCycle(ISP_HAL_HANDLE hnd, u8 u8ReqCycle);

u32 HalIspMotionCalRefBufSize(u32 nWidth, u32 nHeight);

MS_BOOL HalIspNeIsSupported(void);

int HalIspNeEnable(ISP_HAL_HANDLE hnd, MS_BOOL enable);

u32 HalIspNeCalRefBufSize(void);

u32 HalIspWdrGetBigBufSize(void);

u32 HalIspWdrGetSmallBufSize(void);

void HalIspWdrSetBigBaseAddr(ISP_HAL_HANDLE hnd, ss_miu_addr_t u32Buffer);

void HalIspWdrSetSmallBaseAddr(ISP_HAL_HANDLE hnd, ss_miu_addr_t u32Buffer);

void HalIspWdrSetMloadBuffer(ISP_HAL_HANDLE hnd, ss_miu_addr_t u32Buffer);

void HalIspWdrSetLocalSizeEX(ISP_HAL_HANDLE hnd, u16 u16Width, u16 u16Height, u8 u8BoxNum, u8 u8BoxToWinRatio);

int HalIspWdrMultipleFrameEnable(ISP_HAL_HANDLE hnd, MS_BOOL bEnable);

int HalIspWdrTrigger1stFrame(ISP_HAL_HANDLE hnd);

int HalIspWdrSetWdmaConfig(ISP_HAL_HANDLE hnd, u16 u16WidthM1, u16 u16HeightM1, IspWdrPipe_e eWdrPipe, MS_BOOL bEnable);

int HalIspWdrSetRdmaConfig(ISP_HAL_HANDLE hnd, u16 u16WidthM1, u16 u16HeightM1, IspWdrPipe_e eWdrPipe, MS_BOOL bEnable);

void HalIspSaveDebugValue(ISP_HAL_HANDLE hnd, u16 value);

u16 HalIspReadRegWithBankAddr(ss_miu_addr_t u32BankAddr);

unsigned int HalIspVifGetHdrChOffset(void);

unsigned int HalIspVifGetSensorMask(ISP_HAL_HANDLE hnd);

MS_BOOL HalIspVifSensorMask(ISP_HAL_HANDLE hnd, u32 ch, MS_BOOL OnOff);

int HalIspVifVcMux2PipeSelect(ISP_HAL_HANDLE hnd, u32 nPipe, MS_BOOL bOnOff, u32 nFifoSel);

int HalIspVifVcMuxGetAfifoSelect(ISP_HAL_HANDLE hnd, u32 nPipe);

MS_BOOL HalIspGetRawIspIdle(ISP_HAL_HANDLE hnd);

MS_BOOL HalIspGetInputMask(ISP_HAL_HANDLE hnd, u32 ch);

MS_BOOL HalIspInputMask(ISP_HAL_HANDLE hnd, u32 ch, MS_BOOL OnOff);

void HalIspInputMaskRegShadow(ISP_HAL_HANDLE hnd, u32 ch, MS_BOOL OnOff);

int HalIspHdrReadDynamicAlignEst(ISP_HAL_HANDLE hnd, u32 dnr_engine, u16 *pdnr_iq_dynamic_est);

void HalIspDumpReg(u16 BankNo);

u8 HalIspReadDramId(void);

u16 HalIspReadResolutionId(void);

MS_BOOL HalIspCheckChipCapability(u32 u32Width, u32 u32Height);

MS_BOOL HalIspCheckHdrCapability(void);

MS_BOOL HalIspCheckRotationCapability(IspRotationType_e eRotDirection);

MS_BOOL HalIspCheckLineBufferCapability(u32 InWidth, u32 *nLimitWidth);

u16 HalIspGetVpeCmdqFenceId(void);

u8 HalIspRotGetMiuReqNum(void);

void HalIspRdmaGetMiuReqParam(u32 nWidth, u32 nHeight, u8 *pMiuReqThrd, u8 *pMiuReqMax);

void HalIspWdmaGetMiuReqParam(u16 nNode, u16 nIsRingMode, u16 nIsAutoMode, u8 *pMiuReqThrd, u8 *pMiuReqMax);

u8 HalIspMotionRdmaGetMiuReqNum(void);

struct dsc_range_cfg_s
{
    int range_min_qp;
    int range_max_qp;
    int range_bpg_offset;
};

typedef struct dsc_range_cfg_s dsc_range_cfg_t;

struct dsc_cfg_s
{
    int linebuf_depth;
    int rcb_bits;
    int bits_per_component;
    int convert_rgb;
    int slice_width;
    int slice_height;
    int simple_422;
    int native_422;
    int native_420;
    int pic_width;
    int pic_height;
    int rc_tgt_offset_hi;
    int rc_tgt_offset_lo;
    int bits_per_pixel;
    int rc_edge_factor;
    int rc_quant_incr_limit1;
    int rc_quant_incr_limit0;
    int initial_xmit_delay;
    int initial_dec_delay;
    int block_pred_enable;
    int first_line_bpg_ofs;
    int second_line_bpg_ofs;
    int initial_offset;
    int xstart;
    int ystart;
    int rc_buf_thresh[14];
    dsc_range_cfg_t rc_range_parameters[15];
    int rc_model_size;
    int flatness_min_qp;
    int flatness_max_qp;
    int flatness_det_thresh;
    int flatness_mod;
    int initial_scale_value;
    int scale_decrement_interval;
    int scale_increment_interval;
    int nfl_bpg_offset;
    int nsl_bpg_offset;
    int slice_bpg_offset;
    int final_offset;
    int vbr_enable;
    int mux_word_size;
    int chunk_size;
    int pps_identifier;
    int very_flat_qp;
    int somewhat_flat_qp_delta;
    int somewhat_flat_qp_thresh;
    int second_line_ofs_adj;
    int dsc_version_minor;
    int full_ich_err_precision;
};

typedef struct dsc_cfg_s dsc_cfg_t;

typedef struct
{
    int rcModelSize;
    int bitsPerPixel;
    int bitsPerComponent;
    int enable422;
    int simple422;
    int native422;
    int native420;
    int lineBufferBpc;
    int bpEnable;
    int initialDelay;
    int sliceWidth;
    int sliceHeight;
    int firstLineBpgOfs;
    int secondLineBpgOfs;
    int secondLineOfsAdj;
    int initialFullnessOfs;
    int useYuvInput;
    int function;
    int rcOffset[15];
    int rcMinQp[15];
    int rcMaxQp[15];
    int rcBufThresh[14];
    int tgtOffsetHi;
    int tgtOffsetLo;
    int rcEdgeFactor;
    int quantIncrLimit0;
    int quantIncrLimit1;
    int rbSwap;
    int rbSwapOut;
    int flatnessMinQp;
    int flatnessMaxQp;
    int flatnessDetThresh;
    int enableVbr;
    int fullIchErrPrecision;
    int muxWordSize;
    int picWidth;
    int picHeight;
    int dscVersionMinor;
    int dpxRForceBe;
    int dpxRDatumOrder;
    int dpxRPadEnds;
    int dpxWPadEnds;
    int dpxWDatumOrder;
    int dpxWForcePacking;
    int dpxWByteSwap;
} dsc_cmd_args_t;

#endif
