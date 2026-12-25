#ifndef _IMPL_ISP_HAL_COMMON_IFADO_HAL_ISP_H_
#define _IMPL_ISP_HAL_COMMON_IFADO_HAL_ISP_H_

#include "../../../common/hal_common/hal_isp_cmdq_if.h"
#include "../../../common/hal_common/mhal_common.h"
#include "../drv_ms_isp_general.h"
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
} ISP_AE_SOURCE_SELECT_e;

typedef enum
{
    E_HISTO_SOURCE_FROM_P0_DECOMP_BF_HDR = 0,
    E_HISTO_SOURCE_FROM_P0_HSY_AF_HDR = 1,
    E_HISTO_SOURCE_FROM_P0_OBC_BF_HDR = 2,
    E_HISTO_SOURCE_FROM_P0_WBG_BF_HDR = 3,
    E_HISTO_SOURCE_FROM_P0_ALSC_AF_HDR = 4,
    E_HISTO_SOURCE_FROM_P0_WBG_AF_HDR = 5,
    E_HISTO_SOURCE_FROM_P1_OBC_BF_HDR = 6,
    E_HISTO_SOURCE_FROM_P1_WBG_BF_HDR = 7,
    E_HISTO_SOURCE_FROM_P0_CT_AF_HDR = 10,
} ISP_HISTO_SOURCE_SELECT_e;

typedef enum
{
    E_AF_SOURCE_BF_3DNR = 0,
    E_AF_SOURCE_INSIDE_CI = 1,
    E_AF_SOURCE_FROM_P0_OBC_BF_HDR = 2,
    E_AF_SOURCE_FROM_P0_WBG_BF_HDR = 3,
    E_AF_SOURCE_FROM_P0_ALSC_AF_HDR = 4,
    E_AF_SOURCE_FROM_P0_WBG_AF_HDR = 5,
    E_AF_SOURCE_FROM_P1_OBC_BF_HDR = 6,
    E_AF_SOURCE_FROM_P1_WBG_BF_HDR = 7,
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
    ISP_DSC_RetCase_Width = 0,
    ISP_DSC_RetCase_Sensor0Vsize = 1,
    ISP_DSC_RetCase_BitsPerPixel = 2,
    ISP_DSC_RetCase_ChunkSize = 3,
} ISP_DSC_RET_e;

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
    E_ISP_DMA_PIPE4 = 4,
    E_ISP_DMA_PIPE5 = 5,
    E_ISP_DMA_PIPE6 = 6,
    E_ISP_DMA_PIPE7 = 7,
    E_ISP_DMA_PIPE8 = 8,
    E_ISP_DMA_PIPE9 = 9,
    E_ISP_DMA_PIPE10 = 10,
    E_ISP_DMA_PIPE11 = 11,
    E_ISP_DMA_PIPE12 = 12,
    E_ISP_DMA_PIPE13 = 13,
    E_ISP_DMA_PIPE14 = 14,
    E_ISP_DMA_PIPE15 = 15,
    E_ISP_DMA_GENERAL = 16,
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

typedef struct
{
    u16 blkSadMin[12];
    u32 sum_noiseMean[12];
    u16 count_noiseMean[12];
    u32 sum_noiseStd[12];
    u16 count_noiseStd[12];
} IspHal_IQNoiseEst_sub_t;

typedef struct
{
    IspHal_IQNoiseEst_sub_t r;
    IspHal_IQNoiseEst_sub_t g;
    IspHal_IQNoiseEst_sub_t b;
    u16 dummy0;
    u16 dummy1;
    u16 dummy2;
    u16 dummy3;
} Isphal_IQNoiseEst_t;

typedef struct
{
    u16 ratioBase1024[16];
} Isphal_IQHdrDynamicEst_t;

typedef enum
{
    E_ISP_MODULE_MIRROR = 0,
    E_ISP_MODULE_HDR = 1,
    E_ISP_MODULE_ROT = 2,
    E_ISP_MODULE_RGBIR = 3,
    E_ISP_MODULE_3DNR = 4,
    E_ISP_MODULE_WDR = 5,
    E_ISP_MODULE_CI = 6,
    E_ISP_MODULE_YUV = 7,
    E_ISP_MODULE_TNR = 8,
    E_ISP_MODULE_DMA420 = 9,
    E_ISP_MODULE_MLOAD = 10,
    E_ISP_MODULE_STATS = 11,
    E_ISP_MODULE_LDC = 12,
    E_ISP_MODULE_CMDQ = 13,
    E_ISP_MODULE_RDMA = 14,
    E_ISP_MODULE_WDMA = 15,
} IspPipeModule_e;

MS_BOOL HalIspIsModuleDomainSupported(IspPipeModule_e eIspModule, MS_BOOL bIsBayerDomain);

MS_BOOL HalIspIsModuleAfterRot(IspPipeModule_e eIspModule);

MS_BOOL HalIspIsRotEngineType(IspRotationType_e eRotDirection);

typedef void *HAL_ISP_HANDLE;

MS_BOOL HalIspIsPreRotMode(IspRotationType_e eRotType);

typedef enum
{
    E_ISP_DMA_RESET_ON = 0x1,
    E_ISP_DMA_RESET_OFF = 0x2,
} IspDmaResetFlag_e;

typedef enum
{
    E_ISP_DBG_REG_LOG_ONCE = 0,
    E_ISP_DBG_REG_LOG = 1,
    E_ISP_DBG_REG_LOG_MAIN_ONCE = 2,
    E_ISP_DBG_REG_LOG_MAIN = 3,
    E_ISP_DBG_REG_FILE_ONCE = 4,
    E_ISP_DBG_REG_FILE = 5,
} IspDbgRegMode_e;

typedef struct
{
    u32 u32Bank;
    u32 au32Reg[128];
} IspHalDbgRegBank_t;

typedef struct
{
    u32 u32Enable;
    u32 u32DumpCnt;
    u32 eMode;
    char szPath[64];
    u32 u32BankNum;
    IspHalDbgRegBank_t *pRegs;
} IspHalDbgRegInfo_t;

int HalIspIsHwPost3DNR(void);

u32 HalIsp3dnrGetHistBufSize(u32 nWidth, u32 nHeight, IspDNRPreHistDS_e ePreHistDS);

int HalIspHwStatisticsMemSize(void);

void HalIspHwStatisticsBuffAddrAssign(HAL_ISP_HANDLE hnd, void *pVirtAddr, ss_miu_addr_t u32PhysAddr);

unsigned int HalIspHwStatisticsGetSizeAE(void);

unsigned int HalIspHwStatisticsGetSizeAWB(void);

unsigned int HalIspHwStatisticsGetSizeHisto(void);

unsigned int HalIspHwStatisticsGetSizeAF(void);

unsigned int HalIspHwStatisticsGetSizeRgbir(void);

unsigned int HalIspHwStatisticsGetSizeNE(void);

void *HalIspHwStatisticsGetBuffInfoAE(HAL_ISP_HANDLE hnd, unsigned int nAeIndex);

void *HalIspHwStatisticsGetBuffInfoAWB(HAL_ISP_HANDLE hnd, unsigned int nAwbIndex);

void *HalIspHwStatisticsGetBuffInfoHisto(HAL_ISP_HANDLE hnd, unsigned int nHistoIndex);

void *HalIspHwStatisticsGetBuffInfoAF(HAL_ISP_HANDLE hnd, unsigned int nAfIndex);

void *HalIspHwStatisticsGetBuffInfoRgbir(HAL_ISP_HANDLE hnd, unsigned int nRgbirIndex);

void *HalIspHwStatisticsGetBuffInfoNE(HAL_ISP_HANDLE hnd, unsigned int nNeIndex);

unsigned int HalIspHwStatisticsGetOffsetAE(unsigned int nAeIndex);

unsigned int HalIspHwStatisticsGetOffsetAWB(unsigned int nAwbIndex);

unsigned int HalIspHwStatisticsGetOffsetHisto(unsigned int nHistoIndex);

unsigned int HalIspHwStatisticsGetOffsetAF(unsigned int nAfIndex);

unsigned int HalIspHwStatisticsGetOffsetRgbir(unsigned int nRgbirIndex);

unsigned int HalIspHwStatisticsGetOffsetNE(unsigned int nNeIndex);

int HalIspAwbStatisticSrcConfig(HAL_ISP_HANDLE hnd, IspInOutAttr_t *ptIspInOutAttr, ISP_AWB_SOURCE_SELECT_e eAwbSrcSel, RECT_t *ptAwbCrop);

int HalIspHistoStatisticSrcConfig(HAL_ISP_HANDLE hnd, IspInOutAttr_t *ptIspInOutAttr, ISP_HISTO_SOURCE_SELECT_e eHistoSrcSel, ISP_HISTO_WIN *ptHistoWin, int idx);

void HalIsp3AStatisticConfig(HAL_ISP_HANDLE hnd, IspInOutAttr_t *ptIspInOutAttr, RECT_t *ptAeCrop, RECT_t *ptAwbCrop, u32 *pu32HistoInWidth, u32 *pu32HistoInHeight, u32 *pu32AfInWidth, u32 *pu32AfInHeight);

int HalIspAfFilterAttrConfig(HAL_ISP_HANDLE hnd, IspInOutAttr_t *ptIspInOutAttr);

int HalIspAfFilterSqConfig(HAL_ISP_HANDLE hnd, IspInOutAttr_t *ptIspInOutAttr);

int HalIspAfBnrConfig(HAL_ISP_HANDLE hnd, IspInOutAttr_t *ptIspInOutAttr);

int HalIspAfYParamConfig(HAL_ISP_HANDLE hnd, IspInOutAttr_t *ptIspInOutAttr);

int HalIspAfPreFilterConfig(HAL_ISP_HANDLE hnd, IspInOutAttr_t *ptIspInOutAttr);

int HalIspAfFirFilterConfig(HAL_ISP_HANDLE hnd, IspInOutAttr_t *ptIspInOutAttr);

int HalIspAfYMapConfig(HAL_ISP_HANDLE hnd, IspInOutAttr_t *ptIspInOutAttr);

int HalIspAfLdgConfig(HAL_ISP_HANDLE hnd, IspInOutAttr_t *ptIspInOutAttr);

int HalIspAfPeakModeConfig(HAL_ISP_HANDLE hnd, IspInOutAttr_t *ptIspInOutAttr);

int HalIspAfGModeConfig(HAL_ISP_HANDLE hnd, IspInOutAttr_t *ptIspInOutAttr);

int HalIspInit(u32 nDevId, HAL_ISP_HANDLE *p_handle);

int HalIspInitReg(HAL_ISP_HANDLE hnd);

int HalIspDeinit(HAL_ISP_HANDLE hnd);

int HalIspInitSwIfWdma(HAL_ISP_HANDLE hnd);

int HalIspDeinitSwIfWdma(HAL_ISP_HANDLE hnd);

int HalIspInitHw(HAL_ISP_HANDLE hnd);

MS_BOOL HalIspIsFrameMode(HAL_ISP_HANDLE hnd);

IspCmdqIf_t *HalIspChangeRegCmdqIf(HAL_ISP_HANDLE *hnd, IspCmdqIf_t *pNew);

void HalIspClrCmdqIrq(HAL_ISP_HANDLE hnd, u32 u32Event);

void HalIspMaskCmdqIrq(HAL_ISP_HANDLE hnd, u32 u32Event, MS_BOOL bEn);

void HalIspForceCmdqIrq(HAL_ISP_HANDLE hnd, u32 u32Event, MS_BOOL bEn);

void HalIspPollCmdqIrq(HAL_ISP_HANDLE hnd, u32 u32Event, u32 u32PollTime);

u32 HalIspGetCmdqBuffSizePerFrame(void);

int HalIspGetIspCmdqTrigBusId(u32 nDevId, HAL_ISP_HANDLE hnd, u32 u32Event);

int HalIspAwbSetWin(HAL_ISP_HANDLE hnd, RECT_t tImgSize, ISP_AWB_WIN win);

int HalIspAwbSourceSelect(HAL_ISP_HANDLE hnd, volatile ISP_AWB_SOURCE_SELECT_e eSource);

int HalIspAwbGetSourceSelect(HAL_ISP_HANDLE hnd, ISP_AWB_SOURCE_SELECT_e *peSource);

int HalIspRdmaEnable(HAL_ISP_HANDLE hnd, IspDmaId_e id, MS_BOOL enable);

int HalIspRdmaAuto(HAL_ISP_HANDLE hnd, IspDmaId_e id, u32 nIsAutoMode);

int HalIspRdmaSwTrig(HAL_ISP_HANDLE hnd, IspDmaId_e id);

int HalIspRdmaReqThd(HAL_ISP_HANDLE hnd, IspDmaId_e id, int thd);

int HalIspRdmaReqBustNum(HAL_ISP_HANDLE hnd, IspDmaId_e id, int num);

int HalIspRdmaBaseAddr(HAL_ISP_HANDLE hnd, IspDmaId_e id, ss_miu_addr_t addr);

int HalIspRdmaReset(HAL_ISP_HANDLE hnd, IspDmaId_e id, u32 eResetFlag);

int HalIspRdmaSetPitch(HAL_ISP_HANDLE hnd, IspDmaId_e id, int width, int height, ISP_DATAPRECISION prec, u32 u32Pitch, u16 u16StartX);

int HalIspRdmaBypassDe(HAL_ISP_HANDLE hnd, IspDmaId_e id, MS_BOOL enable);

int HalIspRdmaSetFifoSize(HAL_ISP_HANDLE hnd, IspDmaId_e id);

int HalIspRdmaSetCrcMode(HAL_ISP_HANDLE hnd, IspDmaId_e id, MHalCrcMode_e eCrcMode);

int HalIspRdma0Y2BEnable(HAL_ISP_HANDLE hnd, MS_BOOL enable);

int HalIspRdma0Y2BDiEnable(HAL_ISP_HANDLE hnd, MS_BOOL enable);

int HalIspRdma0Y2BSwapYC(HAL_ISP_HANDLE hnd, MS_BOOL bYcSwap);

int HalIspRdma0Y2BSwapUV(HAL_ISP_HANDLE hnd, MS_BOOL bUvSwap);

int HalIspRdma0Y2B422to444Mode(HAL_ISP_HANDLE hnd, YUV422_TO_444_MODE eMode);

int HalIspWdmaSetFifoSize(HAL_ISP_HANDLE hnd, IspDmaId_e id);

int HalIspWdrTrigger1stFrame(HAL_ISP_HANDLE hnd);

u32 HalIsp3dnrGetRefBufSizeByLevel(u32 nWidth, u32 nHeight, Isp3dnrCompressLevel_e eDnrCompressLevel);

MS_BOOL HalIspGetRawIspIdle(HAL_ISP_HANDLE hnd);

int HalIspWdmaAuto(HAL_ISP_HANDLE hnd, IspDmaId_e id, u32 nIsAutoMode);

int HalIspWdmaSwTrig(HAL_ISP_HANDLE hnd, IspDmaId_e id);

int HalIspWdmaSetHighPri(HAL_ISP_HANDLE hnd, IspDmaId_e id, MS_BOOL enable);

int HalIspWdmaReqThd(HAL_ISP_HANDLE hnd, IspDmaId_e id, int thd);

int HalIspWdmaReqHighPriThd(HAL_ISP_HANDLE hnd, IspDmaId_e id, int thd);

int HalIspWdmaReqBustNum(HAL_ISP_HANDLE hnd, IspDmaId_e id, int num);

int HalIspWdmaStatusClear(HAL_ISP_HANDLE hnd, IspDmaId_e id);

int HalIspWdmaBaseAddr(HAL_ISP_HANDLE hnd, IspDmaId_e id, ss_miu_addr_t addr);

int HalIspDmaFetchRingBufferEnable(HAL_ISP_HANDLE hnd, IspDmaId_e id, MS_BOOL enable);

int HalIspDmaFetchSetRingBufferSize(HAL_ISP_HANDLE hnd, IspDmaId_e id, int size);

int HalIspDmaRingBufferEnable(HAL_ISP_HANDLE hnd, IspDmaId_e id, MS_BOOL enable);

int HalIspDmaSetRingBufferSize(HAL_ISP_HANDLE hnd, IspDmaId_e id, int size);

int HalIspWdmaSetPitch(HAL_ISP_HANDLE hnd, IspDmaId_e id, int width, int height, ISP_DATAPRECISION pitch);

int HalIspWdmaSetLineCnt(HAL_ISP_HANDLE hnd, IspDmaId_e id, unsigned int iline_cnt);

int HalIspDmaFbcEnable(HAL_ISP_HANDLE hnd, IspDmaId_e id, MS_BOOL enable);

int HalIspDmaFbdEnable(HAL_ISP_HANDLE hnd, IspDmaId_e id, MS_BOOL enable);

int HalIspWdmaFifoConfig(HAL_ISP_HANDLE hnd, MS_BOOL bHdrRtMode);

int HalIspDmaFbcVsyncSelection(HAL_ISP_HANDLE hnd, IspWdmaFbcVsyncSelection eSelection);

int HalIspDmaFbdFrameWidth(HAL_ISP_HANDLE hnd, IspDmaId_e id, int width);

int HalIspDmaDbfEnable(HAL_ISP_HANDLE hnd, IspDmaId_e id, MS_BOOL bEn);

unsigned int HalIspRgbIrDmaGetId(void);

int HalIspIsExtWdma420(void);

MS_BOOL HalIspIsExtWdmaEnable(HAL_ISP_HANDLE hnd);

int HalIspExtWdmaEnable(HAL_ISP_HANDLE hnd, MS_BOOL bEnable, MS_BOOL bForceRiuEn);

int HalIspExtWdmaReset(HAL_ISP_HANDLE hnd, u32 eResetFlag);

u16 HalIspExtWdmaGetLineCnt(HAL_ISP_HANDLE hnd);

int HalIspExtWdmaActConfig(HAL_ISP_HANDLE hnd, ISP_EXT_WDMA_ATTR tIspExtWdmaAttr);

void HalIspDebug(u32 uDevId);

int HalIspIsSegExtDma(void);

int HalIspSenDataType(HAL_ISP_HANDLE hnd, ISP_PIPE_e isp_pipe, SEN_DATATYPE_e type);

int HalIspSenDataPrecision(HAL_ISP_HANDLE hnd, IspDmaId_e eIspDmaId, ISP_DATAPRECISION fmt);

int HalIspSenFmtConv(HAL_ISP_HANDLE hnd, SEN_FMT_CONV_MODE_e method);

int HalIspSenBayerFmt(HAL_ISP_HANDLE hnd, ISP_PIPE_e isp_pipe, SEN_BAYER bayer);

int HalIspSenRgbirFmt(HAL_ISP_HANDLE hnd, SEN_RGBIR RGBIR_ID);

int HalIspSenYcOrder(HAL_ISP_HANDLE hnd, ISP_PIPE_e isp_pipe, SEN_YC_ORDER_e order);

int HalIspGetYuvPipeId(void);

int HalIspWmuxSrc(HAL_ISP_HANDLE hnd, ISP_PIPE_e isp_pipe, ISP_WMUX_e src);

int HalIspIcpAckTieEnable(HAL_ISP_HANDLE hnd, ISP_PIPE_e eIspPipe, MS_BOOL enable);

int HalIspIqEnable(HAL_ISP_HANDLE hnd, ISP_IQ_BLK blk, u8 enable);

int HalIspEnableIsp(HAL_ISP_HANDLE hnd, ISP_PIPE_e isp_pipe, MS_BOOL enable);

int HalIspSwReset(HAL_ISP_HANDLE hnd, ISP_PIPE_e isp_pipe, MS_BOOL enable);

int HalIspIrqResetSwIf(HAL_ISP_HANDLE hnd, ISP_PIPE_e isp_pipe, MS_BOOL enable);

void HalIspIrqResetIp(HAL_ISP_HANDLE hnd, u32 nResetIpFlag);

int HalIspWdmaSwReset(HAL_ISP_HANDLE hnd, IspDmaId_e id, MS_BOOL enable, MS_BOOL bForceRiuEn);

int HalIspDma420SwReset(HAL_ISP_HANDLE hnd, MS_BOOL enable);

int HalIspRotationSwReset(HAL_ISP_HANDLE hnd, MS_BOOL enable);

int HalIspEnableDblBuf(HAL_ISP_HANDLE hnd, ISP_PIPE_e isp_pipe, MS_BOOL enable);

int HalIspIsp2SclEnable(HAL_ISP_HANDLE hnd, u8 enable);

int HalIspIsp12SclEnable(HAL_ISP_HANDLE hnd, u8 enable);

int HalIspDpcClkEnable(HAL_ISP_HANDLE hnd, MS_BOOL enable);

int HalIspWdrClkEnable(HAL_ISP_HANDLE hnd, MS_BOOL enable);

int HalIspInterfaceClkEnable(HAL_ISP_HANDLE hnd, ISP_PIPE_e isp_pipe, MS_BOOL enable);

int HalIspAeSetDgainP0(HAL_ISP_HANDLE hnd, int enable0, int dgain0, int enable1, int dgain1);

int HalIspAeSetDgainP1(HAL_ISP_HANDLE hnd, int enable, int dgain);

int HalIspAeSetDgainPost(HAL_ISP_HANDLE hnd, int enable, int dgain);

int HalIspAwbStatsEnable(HAL_ISP_HANDLE hnd, MS_BOOL enable);

int HalIspAwbGetStatsEnable(HAL_ISP_HANDLE hnd, MS_BOOL *penable);

int HalIspAeAwbStatsMode(HAL_ISP_HANDLE hnd, ISP_AEAWB_STATS_MODE_e mode);

int HalIspAwbSetStatsBuf(HAL_ISP_HANDLE hnd, ss_miu_addr_t miu_addr);

int HalIspAeStatsEnable(HAL_ISP_HANDLE hnd, MS_BOOL enable);

int HalIspAeSetWin(HAL_ISP_HANDLE hnd, ISP_AE_WIN win);

int HalIspAeSourceSelect(HAL_ISP_HANDLE hnd, volatile ISP_AE_SOURCE_SELECT_e eSource);

int HalIspAfStatsEnable(HAL_ISP_HANDLE hnd, MS_BOOL enable);

int HalIspAfSourceSelect(HAL_ISP_HANDLE hnd, volatile ISP_AF_SOURCE_SELECT_e eSource);

int HalIspAfGetSourceSelect(HAL_ISP_HANDLE hnd, u8 *eSource);

int HalIspAfSetRoiMode(HAL_ISP_HANDLE hnd, HAL_ISP_AF_ROI_MODE_e mode, u32 vertical_block_number);

int HalIspAfGetRoiMode(HAL_ISP_HANDLE hnd, volatile HAL_ISP_AF_ROI_MODE_e *pmode, u32 *pvertical_block_number);

int HalIspAfSetBnr(HAL_ISP_HANDLE hnd, const IspAfBnr_t *pData);

int HalIspAfGetBnr(HAL_ISP_HANDLE hnd, volatile IspAfBnr_t *pData);

int HalIspAfSetYParam(HAL_ISP_HANDLE hnd, u8 r, u8 g, u8 b);

int HalIspAfGetYParam(HAL_ISP_HANDLE hnd, u8 *r, u8 *g, u8 *b);

int HalIspAfSetPreFilter(HAL_ISP_HANDLE hnd, const IspAfPreFilter_t *pData);

int HalIspAfGetPreFilter(HAL_ISP_HANDLE hnd, volatile IspAfPreFilter_t *pData);

int HalIspAfSetYMap(HAL_ISP_HANDLE hnd, const IspAfYMap_t *pData);

int HalIspAfGetYMap(HAL_ISP_HANDLE hnd, volatile IspAfYMap_t *pData);

int HalIspAfSetLdg(HAL_ISP_HANDLE hnd, const IspAfLdg_t *pData);

int HalIspAfGetLdg(HAL_ISP_HANDLE hnd, volatile IspAfLdg_t *pData);

int HalIspAfSetPeakMode(HAL_ISP_HANDLE hnd, const IspAfPeakMode_t *pData);

int HalIspAfGetPeakMode(HAL_ISP_HANDLE hnd, volatile IspAfPeakMode_t *pData);

int HalIspAfSetWins(HAL_ISP_HANDLE hnd, ISP_AF_WIN win, int idx, u8 af_src, u8 gmode_en);

int HalIspAfGetWins(HAL_ISP_HANDLE hnd, volatile ISP_AF_WIN *win, int idx);

int HalIspAfSetFilterAttr(HAL_ISP_HANDLE hnd, const IspAfFilterAttr_t *paf_filter_attr);

int HalIspAfGetFilterAttr(HAL_ISP_HANDLE hnd, volatile IspAfFilterAttr_t *paf_filter_attr);

int HalIspAfSetFilterSq(HAL_ISP_HANDLE hnd, const IspAfFilterSq_t *paf_filtersq);

int HalIspAfGetFilterSq(HAL_ISP_HANDLE hnd, volatile IspAfFilterSq_t *paf_filtersq);

int HalIspHistoStatsEnable(HAL_ISP_HANDLE hnd, MS_BOOL enable, int idx);

int HalIspHistoSourceSelect(HAL_ISP_HANDLE hnd, volatile ISP_HISTO_SOURCE_SELECT_e eSource);

int HalIspHistoGetStatsEnable(HAL_ISP_HANDLE hnd, MS_BOOL *penable, int idx);

int HalIspHistoGetSourceSelect(HAL_ISP_HANDLE hnd, ISP_HISTO_SOURCE_SELECT_e *peSource, int idx);

int HalIspHistoSetWins(HAL_ISP_HANDLE hnd, ISP_HISTO_WIN *win, int idx);

int HalIspHistoGetWins(HAL_ISP_HANDLE hnd, volatile ISP_HISTO_WIN *win, int idx);

int HalIspHistoSetAttr(HAL_ISP_HANDLE hnd, ISP_HISTO_ATTR *attr);

int HalIspHistoSetStatsBuf(HAL_ISP_HANDLE hnd, ss_miu_addr_t miu_addr);

int HalIspRgbirStatsEnable(HAL_ISP_HANDLE hnd, MS_BOOL enable);

int HalIspRgbirSetWins(HAL_ISP_HANDLE hnd, IspRgbirWin_t *win);

int HalIspRgbirSetMonitorEnable(HAL_ISP_HANDLE hnd, MS_BOOL enable);

int HalIspLatchMode(HAL_ISP_HANDLE hnd, MS_BOOL enable);

u16 HalIspGetFifoMaxValid(HAL_ISP_HANDLE hnd, IspDmaId_e id);

int HalIspSetIspOutputLineCountInt(HAL_ISP_HANDLE hnd, ISP_PIPE_e isp_pipe, volatile u32 Line);

int HalIspSetLineCountInt0(HAL_ISP_HANDLE hnd, u32 Line);

int HalIspSetHdrBufLineCountY(HAL_ISP_HANDLE hnd, u32 Line);

int HalIspSetHdrCoreLineCountY(HAL_ISP_HANDLE hnd, u32 Line);

u32 HalIspGetDbgInputLineCnt(HAL_ISP_HANDLE hnd);

int HalIspWdmaEnable(HAL_ISP_HANDLE hnd, IspDmaId_e id, MS_BOOL enable, MS_BOOL bForceRiuEn);

int HalIspWdmaReset(HAL_ISP_HANDLE hnd, IspDmaId_e id, u32 eResetFlag);

int HalIspRawStoreMode(HAL_ISP_HANDLE hnd, IspDmaId_e eIspDmaId, ISP_DMA_POSITION_e eIspDmaPos, unsigned int nMode);

int HalIspRawFetchMode(HAL_ISP_HANDLE hnd, IspDmaId_e eIspDmaId, ISP_DMA_POSITION_e eIspDmaPos, u32 nMode);

int HalIsp4PixelDataPakAtMsbToWdma(HAL_ISP_HANDLE hnd, IspDmaId_e eIspDmaId, MS_BOOL enable);

int HalIspGamma16to12Enable(HAL_ISP_HANDLE hnd, u32 id, MS_BOOL enable);

int HalIspHdrEnable(HAL_ISP_HANDLE hnd, MS_BOOL enable);

u16 HalIspGetRdmaFenceID(HAL_ISP_HANDLE hnd, IspDmaId_e id);

int HalIspSetDebugFenceID(HAL_ISP_HANDLE hnd, u16 id, u16 nFenceID);

u16 HalIspGetDebugFenceID(HAL_ISP_HANDLE hnd, u16 id);

void HalIspPollCmdqRegValue(HAL_ISP_HANDLE hnd, u32 u32Event, u32 nValue, u32 nMask, u32 u32PollTime);

int HalIspRdmaMiuSel(HAL_ISP_HANDLE hnd, IspDmaId_e id, u16 rdma_miu_sel);

int HalIspRdmaBaseAddrEx(HAL_ISP_HANDLE hnd, IspDmaId_e id, ss_miu_addr_t addr, u16 frame_index);

int HalIspRdmaSetFrameIndexMode(HAL_ISP_HANDLE hnd, IspDmaId_e id, u16 frame_index_mode);

int HalIspRdmaVsyncFromLineOrExt(HAL_ISP_HANDLE hnd, IspDmaId_e id, u16 ext_or_line_num);

int HalIspRdmaAutoTriggerModeSelect(HAL_ISP_HANDLE hnd, IspDmaId_e id, u16 auto_trigger_mode_sel);

int HalIspWdmaMiuSel(HAL_ISP_HANDLE hnd, IspDmaId_e id, u16 wdma_miu_sel);

int HalIspWdmaBaseAddrEx(HAL_ISP_HANDLE hnd, IspDmaId_e id, ss_miu_addr_t addr, u16 frame_index);

int HalIspWdmaSetFrameIndexMode(HAL_ISP_HANDLE hnd, IspDmaId_e id, u16 frame_index_mode);

int HalIspWdmaGenVsyncLineToRdma(HAL_ISP_HANDLE hnd, IspDmaId_e id, u16 vsync_line);

int HalIspInputImageResolution(HAL_ISP_HANDLE hnd, ISP_PIPE_e isp_pipe, u16 in_width, u16 in_height);

int HalIspDnrPreHistDsSelect(HAL_ISP_HANDLE hnd, u32 dnr_engine, IspDNRPreHistDS_e ePreHistDSMode, u16 u16Width);

int HalIspDnrSetRdmaConfig(HAL_ISP_HANDLE hnd, u32 dnr_engine, u16 u16Width, u16 u16Height, Isp3dnrCompressLevel_e eDnrCompressLevel, IspDNRPreHistDS_e ePreHistDSMode, u8 u8ReqThrd, u8 u8ReqMax);

int HalIspDnrSetWdmaConfig(HAL_ISP_HANDLE hnd, u32 dnr_engine, u16 u16Width, u16 u16Height, Isp3dnrCompressLevel_e eDnrCompressLevel, IspDNRPreHistDS_e ePreHistDSMode, u8 u8ReqThrd, u8 u8ReqMax);

int HalIspDnrSetInputImageResolution(HAL_ISP_HANDLE hnd, u32 dnr_engine, u16 u16Width, u16 u16Height);

int HalIspDnrSetHistoryFrameAddress(HAL_ISP_HANDLE hnd, u32 dnr_engine, ss_miu_addr_t u32Buffer);

int HalIspDnrSetReferenceFrameAddress(HAL_ISP_HANDLE hnd, u32 dnr_engine, ss_miu_addr_t *pRdmaBuf, ss_miu_addr_t *pWdmaBuf, MS_BOOL bRingEn);

int HalIspDnrTrigger1stFrame(HAL_ISP_HANDLE hnd, u32 dnr_engine);

int HalIspDnrEngineClockEnable(HAL_ISP_HANDLE hnd, u32 dnr_engine, MS_BOOL enable);

int HalIspDnrEngineEnable(HAL_ISP_HANDLE hnd, u32 dnr_engine, MS_BOOL enable);

int HalIspDnrEngineReset(HAL_ISP_HANDLE hnd, u32 u32DnrEngine, u32 eResetFlag);

int HalIspDnrReadIqNoiseEst(HAL_ISP_HANDLE hnd, u32 dnr_engine, u16 *pdnr_iq_noise_est, u16 *pSrcNE);

int HalIspDnrCompressBitDepth(HAL_ISP_HANDLE hnd, u32 dnr_engine, Isp3dnrCompressLevel_e eDnrCompressLevel, u16 u16Width);

int HalIspDnrDscConfigPPS(HAL_ISP_HANDLE hnd, u32 dnr_engine, Isp3dnrCompressLevel_e dnr_comp_level, u16 u16Width, u16 u16Height);

u32 HalIspTnrGetBufSize(u32 nWidth, u32 nHeight, Isp3dnrCompressLevel_e eDnrCompressLevel);

MS_BOOL HalIspTnrIsEnablePingPong(u32 u32DnrLevel);

int HalIspTnrSwReset(HAL_ISP_HANDLE hnd, MS_BOOL enable);

int HalIspDnrAfter1stFrame(HAL_ISP_HANDLE hnd, u32 dnr_engine, u32 u32FrameCount, IspInOutAttr_t *ptIspInOutAttr);

int HalIspRotEngineEnable(HAL_ISP_HANDLE hnd, MS_BOOL enable);

int HalIspRotRdmaEnable(HAL_ISP_HANDLE hnd, MS_BOOL enable);

int HalIspRotSetRdmaRingMode(HAL_ISP_HANDLE hnd, MS_BOOL enable, u8 u8BufNum);

int HalIspRotBitDepth(HAL_ISP_HANDLE hnd, IspDNRBitDepth_e rot_bit_depth, u16 u16Width);

MS_BOOL HalIsp3DnrRotEngineIsTrue(IspRotationType_e eRotDirection);

int HalIspRotDirection(HAL_ISP_HANDLE hnd, IspRotationType_e eRotDirection);

int HalIspRotRdmaMiuReqNum(HAL_ISP_HANDLE hnd, u8 u8ReqNum);

int HalIspRotRdmaMiuReqCycle(HAL_ISP_HANDLE hnd, u8 u8ReqCycle);

u16 HalIspRotGetOutputLineCnt(HAL_ISP_HANDLE hnd);

int HalIspMotionEnable(HAL_ISP_HANDLE hnd, MS_BOOL enable);

int HalIspMotionSetBaseAddr(HAL_ISP_HANDLE hnd, ss_miu_addr_t *pu32WdmaAddrBase, ss_miu_addr_t *pu32RdmaAddrBase, MS_BOOL bRingEn);

int HalIspMotionWdmaMiuReqNum(HAL_ISP_HANDLE hnd, u8 u8ReqNum);

int HalIspMotionWdmaMiuReqCycle(HAL_ISP_HANDLE hnd, u8 u8ReqCycle);

int HalIspMotionRdmaMiuReqNum(HAL_ISP_HANDLE hnd, u8 u8ReqNum);

int HalIspHandShake2LDCConfig(HAL_ISP_HANDLE hnd, u32 u32FrameIndex, u32 u32Dma420Height, u8 enable);

int HalIspMotionRdmaMiuReqCycle(HAL_ISP_HANDLE hnd, u8 u8ReqCycle);

u32 HalIspMotionCalRefBufSize(u32 nWidth, u32 nHeight);

MS_BOOL HalIspNeIsSupported(void);

int HalIspNeEnable(HAL_ISP_HANDLE hnd, MS_BOOL enable);

int HalIspTnrEngineEnable(HAL_ISP_HANDLE hnd, MS_BOOL bEn);

int HalIspTnrSetFrameAddress(HAL_ISP_HANDLE hnd, ss_miu_addr_t *pRdmaBuf, ss_miu_addr_t *pWdmaBuf, MS_BOOL bRingEn);

int HalIspTnrEngineConfig(HAL_ISP_HANDLE hnd, Isp3dnrCompressLevel_e eDnrCompressLevel, MS_BOOL bEn);

int HalIspTnrSetWdmaConfig(HAL_ISP_HANDLE hnd, IspMotionAttr_t *pMotionAttr, Isp3dnrCompressLevel_e eDnrCompressLevel);

int HalIspTnrSetRdmaConfig(HAL_ISP_HANDLE hnd, IspMotionAttr_t *pMotionAttr, Isp3dnrCompressLevel_e eDnrCompressLevel);

u32 HalIspNeCalRefBufSize(void);

u32 HalIspWdrGetBigBufSize(void);

u32 HalIspWdrGetSmallLv2BufSize(void);

u32 HalIspWdrGetSmallLv3BufSize(void);

u32 HalIspWdrGetSmallBufSize(void);

void HalIspWdrSetBigBaseAddr(HAL_ISP_HANDLE hnd, ss_miu_addr_t u32Buffer);

void HalIspWdrSetSmallBaseAddr(HAL_ISP_HANDLE hnd, ss_miu_addr_t u32Buffer);

void HalIspWdrSetMloadBuffer(HAL_ISP_HANDLE hnd, ss_miu_addr_t u32Buffer);

void HalIspWdrSetLocalSizeEX(HAL_ISP_HANDLE hnd, u16 u16Width, u16 u16Height, u8 u8BoxNum, u8 u8BoxToWinRatio);

int HalIspWdrMultipleFrameEnable(HAL_ISP_HANDLE hnd, MS_BOOL bEnable);

int HalIspWdrSetWdmaConfig(HAL_ISP_HANDLE hnd, u16 u16WidthM1, u16 u16HeightM1, IspWdrPipe_e eWdrPipe, MS_BOOL bEnable);

int HalIspWdrSetRdmaConfig(HAL_ISP_HANDLE hnd, u16 u16WidthM1, u16 u16HeightM1, IspWdrPipe_e eWdrPipe, MS_BOOL bEnable);

u16 HalIspReadRegWithBankAddr(ss_miu_addr_t u32BankAddr);

unsigned int HalIspVifGetHdrChOffset(void);

unsigned int HalIspVifGetSensorMask(HAL_ISP_HANDLE hnd);

MS_BOOL HalIspVifSensorMask(HAL_ISP_HANDLE hnd, u32 ch, MS_BOOL OnOff);

MS_BOOL HalIspGetInputMask(HAL_ISP_HANDLE hnd, u32 ch);

MS_BOOL HalIspInputMask(HAL_ISP_HANDLE hnd, u32 ch, MS_BOOL OnOff);

void HalIspInputMaskRegShadow(HAL_ISP_HANDLE hnd, u32 ch, MS_BOOL OnOff);

int HalIspHdrReadDynamicAlignEst(HAL_ISP_HANDLE hnd, u32 dnr_engine, u16 *pdnr_iq_dynamic_est);

int HalIspApplyHdrRatio(HAL_ISP_HANDLE hnd, u32 u32HdrRatio);

u16 HalIspReadResolutionId(void);

MS_BOOL HalIspCheckChipCapability(u32 u32Width, u32 u32Height);

int HalIspRotConfig(HAL_ISP_HANDLE hnd, IspRotAttr_t *ptRotAttr, IspRotParam_t *ptIspRotParam_t);

int HalIspRotDmaMiuReqParam(HAL_ISP_HANDLE hnd);

MS_BOOL HalIspRotEngineMode(IspRotationType_e eRotDirection);

u32 HalIspRotCalBufSize(IspRotParam_t *ptIspRotParam_t, u16 u16IsRealTimeMode, u16 u16IsCalClockCost);

void HalIspRotReleaseBufSize(IspRotParam_t *ptIspRotParam_t);

void HalIspRdmaGetMiuReqParam(u32 nWidth, u32 nHeight, u8 *pMiuReqThrd, u8 *pMiuReqMax);

void HalIspWdmaGetMiuReqParam(u16 nNode, u16 nIsRingMode, u16 nIsAutoMode, u8 *pMiuReqThrd, u8 *pMiuReqMax);

u8 HalIspMotionRdmaGetMiuReqNum(void);

int HalIspDatagenConfig(HAL_ISP_HANDLE hnd, u32 u32Pipe, u32 u32Width, u32 u32Height, MS_BOOL bIsSnrYuvIn, MS_BOOL bEnable, u32 u32DataOrder);

int HalIspTnrWdmaSetEn(HAL_ISP_HANDLE hnd, MS_BOOL bEnable);

int HalIspTnrRdmaSetEn(HAL_ISP_HANDLE hnd, MS_BOOL bEnable);

int HalIspTnrEngineUpdate(HAL_ISP_HANDLE hnd, Isp3dnrCompressLevel_e eDnrCompressLevel, u32 u32FrameCount);

int HalIspTnrRingFrameConfig(HAL_ISP_HANDLE hnd, ss_miu_addr_t u32WdmaBaseAddr, ss_miu_addr_t u32WdmaCurAddr, u32 u32WdmaPos, ss_miu_addr_t u32RdmaBaseAddr, ss_miu_addr_t u32RdmaCurAddr, u32 u32RdmaPos, u32 u32DataFramePitch, u32 u32DataFrameHeight);

int HalIspTnrRingGetDataFramePitch(u32 u32Width, u32 u32Height, Isp3dnrCompressLevel_e eDnrCompressLevel);

int HalIspTnrRingGetDataFrameHeight(u32 u32Width, u32 u32Height, Isp3dnrCompressLevel_e eDnrCompressLevel);

int HalIspTnrRingRdmaSetConfig(HAL_ISP_HANDLE hnd, ss_miu_addr_t u32CurAddr, u32 u32RingHeightTotal, u32 u32RingHeightCur, u32 u32DataFramePitch, Isp3dnrCompressLevel_e eDnrCompressLevel);

int HalIspTnrRingWdmaSetConfig(HAL_ISP_HANDLE hnd, ss_miu_addr_t u32CurAddr, u32 u32RingHeightTotal, u32 u32RingHeightCur, u32 u32DataFramePitch, Isp3dnrCompressLevel_e eDnrCompressLevel);

int HalIspTnrRingGetResetFlag(HAL_ISP_HANDLE hnd, MS_BOOL *bReset);

u32 HalIspTnrRingGetExtHeight(void);

int HalIspTnrRingWdmaSetRingEn(HAL_ISP_HANDLE hnd, MS_BOOL bEnable);

int HalIspTnrRingRdmaSetRingEn(HAL_ISP_HANDLE hnd, MS_BOOL bEnable);

MS_BOOL HalIspDscIsUsed(Isp3dnrCompressLevel_e eDnrCompressLevel);

int HalIspAeAwbIntWorkaround(HAL_ISP_HANDLE hnd, IspInOutAttr_t *ptIspInOutAttr);

int HalIspPowerOnOffSram(HAL_ISP_HANDLE hnd, u32 width);

void HalIspWorkingStatus(HAL_ISP_HANDLE hnd, u32 *initCnt, u32 *doneCnt);

void HalIspTnrRingRdmaGetHeight(HAL_ISP_HANDLE hnd, u16 *rHeight);

void HalIspTnrRingWdmaGetHeight(HAL_ISP_HANDLE hnd, u16 *wHeight);

int HalIspMcgGateCtrl(HAL_ISP_HANDLE hnd, MS_U32 u32ModuleId, MS_BOOL bGating);

int HalIspMcgWdmaClkSetEn(HAL_ISP_HANDLE hnd, MS_U32 id, MS_BOOL bEn);

int HalIspMcgRdmaClkSetEn(HAL_ISP_HANDLE hnd, MS_U32 id, MS_BOOL bEn);

int HalIspMcgMoudleClkSetEn(HAL_ISP_HANDLE hnd, MS_U32 u32ModuleId, MS_BOOL bEn);

int HalIspInsideLdcSetEn(HAL_ISP_HANDLE hnd, MS_BOOL bIsEnable);

int HalIspInsideLdcGetInfoSize(HAL_ISP_HANDLE hnd, u32 *u32Size);

int HalIspInsideLdcSetSize(HAL_ISP_HANDLE hnd, IspInsideLdcInfo_t stIspLdcInfo);

int HalIspInsideLdcGetParamCur(HAL_ISP_HANDLE hnd, IspInsideLdcParam_t *pstParam);

int HalIspInsideLdcSetParam(HAL_ISP_HANDLE hnd, IspInsideLdcParam_t stParam);

int HalIspInsideLdcSetCrop(HAL_ISP_HANDLE hnd, IspInsideLdcInfo_t stIspLdcInfo);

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

void HalIspPrintDebugInfo(HAL_ISP_HANDLE hnd);

int IspHalDbgRegtoStr(IspHalDbgRegBank_t *pstBank, char *szStr);

void IspHalDbgRegRelease(IspHalDbgRegInfo_t *pstRegInfo);

int IspHalDbgRegDump(HAL_ISP_HANDLE hnd, u32 u32Mode);

extern u32 g_u32IspHalLogFlag;

extern IspHalDbgRegInfo_t g_stIspDbgRegInfo;

#endif
