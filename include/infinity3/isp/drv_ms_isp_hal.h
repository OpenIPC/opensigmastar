#ifndef _DRV_MS_ISP_HAL_H_
#define _DRV_MS_ISP_HAL_H_

#include <pthread.h>
#include "thpool.h"
#include "msiomap.h"
#include "mdrv_isp_io_st.h"
#include "iq_struct.h"
#include "hal_ms_isp.h"
#include "drv_ms_isp_general.h"
#include "MsTypes.h"

struct __isp_hal_handle_t;

typedef struct
{
    unsigned long u4BaseAddr;
    u32 u4Size;
} FRAMEINFO_MEM;

typedef enum
{
    IQ_PARA_VER_PASS = 0,
    IQ_PARA_VER_ERROR = 1,
    IQ_PARA_CFG_MISS = 2,
    IQ_PARA_MAX = 3,
} IQ_PARA_MSG;

typedef enum
{
    OUTPUT_SIZE_YUV = 0,
    OUTPUT_SIZE_YUV_RAW8 = 1,
    OUTPUT_SIZE_YUV_RAW10 = 2,
    OUTPUT_SIZE_YUV_RAW16 = 3,
    OUTPUT_SIZE_BAYER8 = 4,
    OUTPUT_SIZE_BAYER10 = 5,
    OUTPUT_SIZE_BAYER16 = 6,
} OUTPUT_SIZE;

typedef int (*Hal_CalOutputDataSize)(struct __isp_hal_handle_t *, OUTPUT_SIZE, int, int);
typedef int (*Hal_StopPreviewLineMode)(struct __isp_hal_handle_t *);
typedef int (*Hal_PreviewLineMode)(struct __isp_hal_handle_t *, ISP_COLOR_SPACE, ISP_DATAPRECISION, ISP_CROP_RANGE, ISP_CROP_RANGE);
typedef int (*Hal_RawSavePath)(struct __isp_hal_handle_t *, ISP_COLOR_SPACE, ISP_DATAPRECISION, ISP_DATAPRECISION, ISP_CROP_RANGE, ISP_CROP_RANGE, unsigned int, ISP_DATAPRECISION);
typedef int (*Hal_RawProcessPath)(struct __isp_hal_handle_t *, ISP_COLOR_SPACE, ISP_COLOR_SPACE, ISP_DATAPRECISION, ISP_DATAPRECISION, ISP_CROP_RANGE, ISP_CROP_RANGE, unsigned int, ISP_DATAPRECISION);
typedef int (*Hal_ContRawProcessPath)(struct __isp_hal_handle_t *, ISP_COLOR_SPACE, ISP_COLOR_SPACE, ISP_DATAPRECISION, ISP_DATAPRECISION, ISP_CROP_RANGE, ISP_CROP_RANGE, ISP_DATA_SRCDST, unsigned int, unsigned int, ISP_DATAPRECISION);
typedef int (*Hal_SetDataMux)(struct __isp_hal_handle_t *, ISP_INOUT_CONFIG, ISP_INOUT_CONFIG, unsigned int, unsigned int, bool, bool, ISP_DATAPRECISION);
typedef int (*Hal_SetupRMux)(struct __isp_hal_handle_t *, ISP_INOUT_CONFIG, bool, unsigned int, ISP_DATAPRECISION);
typedef int (*Hal_SetupWMux)(struct __isp_hal_handle_t *, ISP_INOUT_CONFIG, bool, unsigned int);
typedef enum
{
    ISP_CB_AE = 0,
    ISP_CB_AWB = 1,
    ISP_CB_AF = 2,
    ISP_CB_VS = 3,
    ISP_CB_VE = 4,
    ISP_CB_IDLE = 5,
    ISP_CB_STB = 6,
    ISP_CB_SR_FIFOFULL = 7,
    ISP_CB_WDMAFULL = 8,
    ISP_CB_VDOS = 9,
    ISP_CB_AE_ROW = 10,
    ISP_CB_END = 11,
} ISP_CALLBACK_POINT;

typedef enum
{
    ISP_CB_FUNC = 0,
    ISP_CB_THREAD = 1,
} ISP_CALLBACK_TYPE;

typedef enum
{
    INT_TASK_AE = 1,
    INT_TASK_AWB = 2,
    INT_TASK_AF = 4,
    INT_TASK_VS = 8,
    INT_TASK_VDOS = 16,
    INT_TASK_WDMA = 32,
    INT_TASK_RDMA = 64,
    INT_TASK_ISP_FIFO_FULL = 128,
    INT_TASK_AE_ROW = 256,
    INT_TASK_WDMA_FIFO_FULL = 512,
    INT_TASK_VE = 1024,
    INT_TASK_IDLE = 2048,
} INT_TASK_TYPE;

typedef struct
{
    unsigned char RunLength;
    unsigned char Orders[16];
    unsigned char CurTaskType;
} INT_TASK_ORDER;

typedef struct
{
    u16 alsc_r[4209];
    u16 alsc_g[4209] __attribute__((aligned(16)));
    u16 alsc_b[4209] __attribute__((aligned(16)));
    u16 gamma12to10_r[256] __attribute__((aligned(16)));
    u16 gamma12to10_g[256];
    u16 gamma12to10_b[256];
    u16 dpc[512];
    u16 gamma10to10_r[256];
    u16 gamma10to10_g[256];
    u16 gamma10to10_b[256];
    u16 fpn[2816];
    char dummy[16];
} MLoadLayout;

typedef struct
{
    DMA_MEM_INFO base_dmem;
    void *pVirAddr;
    u8 uBufferIdx;
    unsigned int : 24;
    u32 u4Base[2];
    bool bDirty[15];
    u32 tblOffset[15];
    u32 tblRealSize[15];
} __attribute__((packed, aligned(4))) MLOAD_IQ_MEM;

typedef int (*Hal_AlgoAFCB)(struct __isp_hal_handle_t *, void *);
typedef int (*Hal_AlgoAECB)(void *);
typedef int (*Hal_AeRowCB)(void *);
typedef int (*Hal_AlgoAWBCB)(void *);
typedef int (*Hal_VsyncStartCB)(void *);
typedef int (*Hal_VsyncEndCB)(void *);
typedef int (*Hal_SenFIFOFullCB)(struct __isp_hal_handle_t *, void *);
typedef int (*Hal_WDMAFIFOFullCB)(struct __isp_hal_handle_t *, void *);
typedef int (*Hal_VDOSCB)(void *);
typedef int (*Hal_SetTaskOrder)(struct __isp_hal_handle_t *, INT_TASK_ORDER);
typedef int (*Hal_GetTaskOrder)(struct __isp_hal_handle_t *, INT_TASK_ORDER *);
typedef int (*Hal_GetFPS)(struct __isp_hal_handle_t *, int *);
typedef int (*Hal_GetFrameCount)(struct __isp_hal_handle_t *, unsigned int *);
typedef int (*Hal_PowerOn)(struct __isp_hal_handle_t *);
typedef int (*Hal_PowerOff)(struct __isp_hal_handle_t *);
typedef int (*Hal_Suspend)(struct __isp_hal_handle_t *);
typedef int (*Hal_Resume)(struct __isp_hal_handle_t *);
typedef int (*Hal_Reset)(struct __isp_hal_handle_t *);
typedef int (*Hal_OutputSuspend)(struct __isp_hal_handle_t *);
typedef int (*Hal_OutputResume)(struct __isp_hal_handle_t *);
typedef int (*Hal_POLLEVENT)(struct __isp_hal_handle_t *);
typedef int (*Hal_CMDQUEUE)(struct __isp_hal_handle_t *);
typedef int (*Hal_WaitVStartSR)(struct __isp_hal_handle_t *, long);
typedef int (*Hal_WaitVEndISP)(struct __isp_hal_handle_t *, long);
typedef int (*Hal_WaitVEndSR)(struct __isp_hal_handle_t *, long);
typedef int (*Hal_WaitWDMADone)(struct __isp_hal_handle_t *, long);
typedef int (*Hal_WaitRDMADone)(struct __isp_hal_handle_t *, long);
typedef int (*Hal_WaitAE)(struct __isp_hal_handle_t *, long);
typedef int (*Hal_WaitAWB)(struct __isp_hal_handle_t *, long);
typedef int (*Hal_WaitAF)(struct __isp_hal_handle_t *, long);
typedef int (*Hal_WaitVDOS)(struct __isp_hal_handle_t *, long);
typedef int (*Hal_WaitMloadDone)(struct __isp_hal_handle_t *, long);
typedef bool (*Hal_Check3ATrigger)(struct __isp_hal_handle_t *, INT_TASK_TYPE);
typedef int (*Hal_AF_StatsEnable)(struct __isp_hal_handle_t *, bool);
typedef int (*Hal_AF_SetStatsMode)(struct __isp_hal_handle_t *, ISP_AF_STATS_MODE);
typedef int (*Hal_AF_GetNumWins)(struct __isp_hal_handle_t *, volatile int *);
typedef int (*Hal_AF_SetWins)(struct __isp_hal_handle_t *, ISP_AF_WIN, int);
typedef int (*Hal_AF_GetWins)(struct __isp_hal_handle_t *, volatile ISP_AF_WIN *, int);
typedef int (*Hal_AF_GetStats)(struct __isp_hal_handle_t *, volatile ISP_AF_STATS *, int);
typedef int (*Hal_AF_SetFilterAttr)(struct __isp_hal_handle_t *, ISP_AF_FILTER_ATTR);
typedef int (*Hal_AF_GetFilterAttr)(struct __isp_hal_handle_t *, ISP_AF_FILTER_ATTR *);
typedef int (*Hal_AEAWB_StatsEnable)(struct __isp_hal_handle_t *, bool);
typedef int (*Hal_AEAWB_StatsMode)(struct __isp_hal_handle_t *, ISP_AEAWB_STATS_MODE);
typedef int (*Hal_AWB_GetStats)(struct __isp_hal_handle_t *, ISP_AWB_AVGS *, int);
typedef int (*Hal_AWB_SetWin)(struct __isp_hal_handle_t *, ISP_AWB_WIN);
typedef int (*Hal_AWB_SourceSelection)(struct __isp_hal_handle_t *, ISP_AWB_SOURCE_SELECTION);
typedef int (*Hal_AE_SetWin)(struct __isp_hal_handle_t *, ISP_AEAWB_WIN);
typedef int (*Hal_AE_GetWin)(struct __isp_hal_handle_t *, ISP_AEAWB_WIN *);
typedef int (*Hal_AE_SetISPDigitalGain)(struct __isp_hal_handle_t *, u32);
typedef int (*Hal_AE_SetIntLine)(struct __isp_hal_handle_t *, int);
typedef int (*Hal_AE_SetSubWinCfg)(struct __isp_hal_handle_t *, ISP_AE_SUBWIN_IDX, ISP_AE_SUBWIN);
typedef int (*Hal_AE_SetRGBIRWin)(struct __isp_hal_handle_t *, ISP_AE_SUBWIN);
typedef int (*Hal_MOT_StatsEnable)(struct __isp_hal_handle_t *, bool);
typedef int (*Hal_MOT_BackupStats)(struct __isp_hal_handle_t *);
typedef int (*Hal_MOT_GetStats)(struct __isp_hal_handle_t *, volatile ISP_MOT_STATS *, int);
typedef int (*Hal_MOT_SetAttr)(struct __isp_hal_handle_t *, ISP_MOT_ATTR);
typedef int (*Hal_RGBIR_StatsEnable)(struct __isp_hal_handle_t *, bool);
typedef int (*Hal_RGBIR_BackupStats)(struct __isp_hal_handle_t *);
typedef int (*Hal_RGBIR_GetStats)(struct __isp_hal_handle_t *, volatile ISP_RGBIR_STATS *);
typedef int (*Hal_RGBIR_GetWins)(struct __isp_hal_handle_t *, ISP_RGBIR_WIN *);
typedef int (*Hal_RGBIR_SetWins)(struct __isp_hal_handle_t *, ISP_RGBIR_WIN *);
typedef int (*Hal_RGBIR_SetAttr)(struct __isp_hal_handle_t *, ISP_RGBIR_ATTR *);
typedef int (*Hal_EIS_Enable)(struct __isp_hal_handle_t *, bool);
typedef int (*Hal_EIS_GetStatus)(struct __isp_hal_handle_t *, bool *);
typedef int (*Hal_EIS_Config)(struct __isp_hal_handle_t *, EIS_CFG);
typedef int (*Hal_ClearAEAWBStats)(struct __isp_hal_handle_t *);
typedef int (*Hal_EnableISP)(struct __isp_hal_handle_t *, bool);
typedef int (*Hal_BypassISP)(struct __isp_hal_handle_t *, bool);
typedef int (*Hal_EnableSensor)(struct __isp_hal_handle_t *, bool);
typedef int (*Hal_SWReset)(struct __isp_hal_handle_t *, bool);
typedef int (*Hal_SensorSWReset)(struct __isp_hal_handle_t *, bool);
typedef int (*Hal_SensorPowerDown)(struct __isp_hal_handle_t *, bool);
typedef int (*Hal_SensorEnableMCLK)(struct __isp_hal_handle_t *, bool);
typedef int (*Hal_3DSensorReset)(struct __isp_hal_handle_t *, int, bool);
typedef int (*Hal_3DSensorPowerOff)(struct __isp_hal_handle_t *, int, bool);
typedef int (*Hal_InputEnable)(struct __isp_hal_handle_t *, bool);
typedef int (*Hal_IQEnable)(struct __isp_hal_handle_t *, ISP_IQ_BLK, u8);
typedef int (*Hal_GetIQEnable)(struct __isp_hal_handle_t *, ISP_IQ_BLK);
typedef int (*Hal_IQ_CFAI_NR_Enable)(struct __isp_hal_handle_t *, bool);
typedef int (*Hal_IQ_Init_Cfg)(struct __isp_hal_handle_t *);
typedef int (*Hal_IQ_DECOMP_Cfg)(struct __isp_hal_handle_t *, IQ_DECOMP_CFG);
typedef int (*Hal_IQ_HDR16to12_Cfg)(struct __isp_hal_handle_t *, IQ_HDR16to12_CFG);
typedef int (*Hal_IQ_FPN_Cfg)(struct __isp_hal_handle_t *, IQ_FPN_CFG);
typedef int (*Hal_IQ_SDC_Cfg)(struct __isp_hal_handle_t *, IQ_SDC_CFG);
typedef int (*Hal_IQ_DPC_Cfg)(struct __isp_hal_handle_t *, IQ_DPC_CFG);
typedef int (*Hal_IQ_GE_Cfg)(struct __isp_hal_handle_t *, IQ_GE_CFG);
typedef int (*Hal_IQ_ANTICT_Cfg)(struct __isp_hal_handle_t *, IQ_ANTICT_CFG);
typedef int (*Hal_IQ_RGBIR_Cfg)(struct __isp_hal_handle_t *, IQ_RGBIR_CFG);
typedef int (*Hal_IQ_OBC_Cfg)(struct __isp_hal_handle_t *, IQ_OBC_CFG);
typedef int (*Hal_IQ_GAMA_C2A_ISP_Cfg)(struct __isp_hal_handle_t *, IQ_GAMA_C2A_ISP_CFG);
typedef int (*Hal_IQ_LSC_Cfg)(struct __isp_hal_handle_t *, IQ_LSC_CFG);
typedef int (*Hal_IQ_ALSC_Cfg)(struct __isp_hal_handle_t *, IQ_ALSC_CFG);
typedef int (*Hal_IQ_BDNR_Cfg)(struct __isp_hal_handle_t *, IQ_BDNR_CFG);
typedef int (*Hal_IQ_SpikeNR_Cfg)(struct __isp_hal_handle_t *, IQ_SpikeNR_CFG);
typedef int (*Hal_IQ_BSNR_Cfg)(struct __isp_hal_handle_t *, IQ_BSNR_CFG);
typedef int (*Hal_IQ_NM_Cfg)(struct __isp_hal_handle_t *, IQ_NM_CFG);
typedef int (*Hal_IQ_DM_Cfg)(struct __isp_hal_handle_t *, IQ_DM_CFG);
typedef int (*Hal_IQ_PostDN_Cfg)(struct __isp_hal_handle_t *, IQ_PostDN_CFG);
typedef int (*Hal_IQ_FalseColor_Cfg)(struct __isp_hal_handle_t *, IQ_FalseColor_CFG);
typedef int (*Hal_IQ_GAMA_A2A_ISP_Cfg)(struct __isp_hal_handle_t *, IQ_GAMA_A2A_ISP_CFG);
typedef int (*Hal_IQ_WBG_Cfg)(struct __isp_hal_handle_t *, IQ_WBG_CFG);
typedef int (*Hal_IQ_CsTk_Cfg)(struct __isp_hal_handle_t *, IQ_CSTK_CFG);
typedef int (*Hal_IQ_DN_Spike_Cfg)(struct __isp_hal_handle_t *, IQ_DENOISE_CFG);
typedef int (*Hal_IQ_DN_BSNR_Cfg)(struct __isp_hal_handle_t *, IQ_DENOISE_CFG);
typedef int (*Hal_IQ_DN_NM_Cfg)(struct __isp_hal_handle_t *, IQ_DENOISE_CFG);
typedef int (*Hal_IQ_DN_DNR_Cfg)(struct __isp_hal_handle_t *, IQ_DENOISE_CFG);
typedef int (*Hal_IQ_CFAi_Cfg)(struct __isp_hal_handle_t *, IQ_CFAI_CFG);
typedef int (*Hal_IQ_CFAi_NR_Cfg)(struct __isp_hal_handle_t *, IQ_CFAI_NR_CFG);
typedef int (*Hal_IQ_Gamma_Cfg)(struct __isp_hal_handle_t *, ISP_GAMMA_CFG);
typedef int (*Hal_CaliOBC_Update)(struct __isp_hal_handle_t *, IQ_OBC_CFG *);
typedef int (*Hal_CaliLSC_Update)(struct __isp_hal_handle_t *, IQ_LSC_CFG);
typedef int (*Hal_CaliALSC_Update)(struct __isp_hal_handle_t *, IQ_ALSC_CFG *, u8);
typedef int (*Hal_SetDebugInfoByItem)(struct __isp_hal_handle_t *, void *, u32);
typedef int (*Hal_GetDebugInfoByItem)(struct __isp_hal_handle_t *, void *, u32);
typedef int (*Hal_GetParamFromCfg)(struct __isp_hal_handle_t *);
typedef int (*Hal_SetParamToCfg)(struct __isp_hal_handle_t *);
typedef enum
{
    SENIF_BUS_PARL = 0,
    SENIF_BUS_MIPI = 1,
} SENIF_BUS;

typedef int (*Hal_SensorBus)(struct __isp_hal_handle_t *, SENIF_BUS);
typedef int (*Hal_GetSensorBus)(struct __isp_hal_handle_t *, SENIF_BUS *);
typedef int (*Hal_HsyncPipeDelayYCmode)(struct __isp_hal_handle_t *, int);
typedef int (*Hal_ISPMasterEnable)(struct __isp_hal_handle_t *, bool);
typedef int (*Hal_SenClkPol)(struct __isp_hal_handle_t *, CLK_POL);
typedef int (*Hal_SenPCLKDelay)(struct __isp_hal_handle_t *, int);
typedef int (*Hal_SenHsyncPol)(struct __isp_hal_handle_t *, CLK_POL);
typedef int (*Hal_SenVsyncPol)(struct __isp_hal_handle_t *, CLK_POL);
typedef int (*Hal_GetSenHsyncPol)(struct __isp_hal_handle_t *, CLK_POL *);
typedef int (*Hal_GetSenVsyncPol)(struct __isp_hal_handle_t *, CLK_POL *);
typedef int (*Hal_SenDataType)(struct __isp_hal_handle_t *, SEN_DATATYPE);
typedef int (*Hal_SenDataPrecision)(struct __isp_hal_handle_t *, ISP_DATAPRECISION);
typedef int (*Hal_GetSenDataType)(struct __isp_hal_handle_t *, SEN_DATATYPE *);
typedef int (*Hal_GetSenDataPrecision)(struct __isp_hal_handle_t *, ISP_DATAPRECISION *);
typedef int (*Hal_SenFmtConv)(struct __isp_hal_handle_t *, SEN_FMT_CONV_MODE);
typedef int (*Hal_SenLeftShift)(struct __isp_hal_handle_t *, SEN_LEFT_SHIFT);
typedef int (*Hal_SenBayerFmt)(struct __isp_hal_handle_t *, SEN_BAYER);
typedef int (*Hal_SenRGBIRFmt)(struct __isp_hal_handle_t *, SEN_RGBIR);
typedef int (*Hal_SenYCOrder)(struct __isp_hal_handle_t *, SEN_YC_ORDER);
typedef int (*Hal_SenVsyncDly)(struct __isp_hal_handle_t *, SEN_VSYNC_DLY);
typedef int (*Hal_SenHsyncDly)(struct __isp_hal_handle_t *, SEN_HSYNC_DLY);
typedef int (*Hal_SetISPCrop)(struct __isp_hal_handle_t *, ISP_CROP_WIN);
typedef int (*Hal_GetISPCrop)(struct __isp_hal_handle_t *, ISP_CROP_WIN *);
typedef int (*Hal_SetWDMACrop)(struct __isp_hal_handle_t *, ISP_CROP_WIN);
typedef int (*Hal_GetWDMACrop)(struct __isp_hal_handle_t *, ISP_CROP_WIN *);
typedef int (*Hal_GetSenLineCnt)(struct __isp_hal_handle_t *, int *);
typedef int (*Hal_isISPBusy)(struct __isp_hal_handle_t *);
typedef int (*Hal_isFIFOFull)(struct __isp_hal_handle_t *);
typedef int (*Hal_SetCCMCfg)(struct __isp_hal_handle_t *, ISP_CCM_CFG);
typedef int (*Hal_GetCCMCfg)(struct __isp_hal_handle_t *, ISP_CCM_CFG *);
typedef int (*Hal_EdgeEnable)(struct __isp_hal_handle_t *, bool);
typedef int (*Hal_CFAIEnable)(struct __isp_hal_handle_t *, bool);
typedef int (*Hal_CFAIParams)(struct __isp_hal_handle_t *, ISP_CFAI_PARAM);
typedef int (*Hal_RDMAEnable)(struct __isp_hal_handle_t *, bool);
typedef int (*Hal_RDMAAuto)(struct __isp_hal_handle_t *, bool);
typedef int (*Hal_RDMACfg)(struct __isp_hal_handle_t *, DMA_CFG);
typedef int (*Hal_RDMASwTrig)(struct __isp_hal_handle_t *, bool, u32);
typedef int (*Hal_WDMAEnable)(struct __isp_hal_handle_t *, bool);
typedef int (*Hal_WDMAAuto)(struct __isp_hal_handle_t *, bool);
typedef int (*Hal_WDMACfg)(struct __isp_hal_handle_t *, DMA_CFG);
typedef int (*Hal_WDMASwTrig)(struct __isp_hal_handle_t *, bool, u32);
typedef int (*Hal_WDMAReset)(struct __isp_hal_handle_t *);
typedef int (*Hal_RingBuffEnable)(struct __isp_hal_handle_t *, bool);
typedef int (*Hal_RingBuffCfg)(struct __isp_hal_handle_t *, ISP_CROP_WIN, int, int);
typedef int (*Hal_DMAClkForceActive)(struct __isp_hal_handle_t *, bool);
typedef int (*Hal_DMAClkForceOff)(struct __isp_hal_handle_t *, bool);
typedef int (*Hal_DMAClkWDMAMode)(struct __isp_hal_handle_t *, bool);
typedef int (*Hal_MLoadApply)(struct __isp_hal_handle_t *);
typedef int (*Hal_MLoadInitBuffer)(struct __isp_hal_handle_t *);
typedef int (*Hal_MLoadFreeBuffer)(struct __isp_hal_handle_t *);
struct __isp_hal_handle_t
{
    int version;
    int (*pHal_RegCallback)(struct __isp_hal_handle_t *, ISP_CALLBACK_POINT, ISP_CALLBACK_TYPE, void *, void *);
    int (*pHal_UnRegCallback)(struct __isp_hal_handle_t *, ISP_CALLBACK_POINT, void *);
    Hal_POLLEVENT pHal_POLLEVENT;
    Hal_CMDQUEUE pHal_CMDQUEUE;
    int (*pHal_SclVEndISR)(struct __isp_hal_handle_t *);
    Hal_WaitVStartSR pHal_WaitVStartSR;
    Hal_WaitVEndISP pHal_WaitVEndISP;
    Hal_WaitVEndSR pHal_WaitVEndSR;
    Hal_WaitWDMADone pHal_WaitWDMADone;
    Hal_WaitRDMADone pHal_WaitRDMADone;
    Hal_WaitAE pHal_WaitAE;
    Hal_WaitAF pHal_WaitAF;
    Hal_WaitAWB pHal_WaitAWB;
    Hal_WaitVDOS pHal_WaitVDOS;
    Hal_WaitMloadDone pHal_WaitMloadDone;
    Hal_SetTaskOrder pHal_SetTaskOrder;
    Hal_GetTaskOrder pHal_GetTaskOrder;
    Hal_PowerOn pHal_PowerOn;
    Hal_PowerOff pHal_PowerOff;
    Hal_Suspend pHal_Suspend;
    Hal_Resume pHal_Resume;
    Hal_Reset pHal_Reset;
    Hal_OutputSuspend pHal_OutputSuspend;
    Hal_OutputResume pHal_OutputResume;
    Hal_StopPreviewLineMode pHal_StopPreviewLineMode;
    Hal_PreviewLineMode pHal_PreviewLineMode;
    Hal_CalOutputDataSize pHal_CalOutputDataSize;
    Hal_RawSavePath pHal_RawSavePath;
    Hal_RawSavePath pHal_STSSavePath;
    Hal_RawProcessPath pHal_RawProcessPath;
    Hal_ContRawProcessPath pHal_ContRawProcessPath;
    Hal_SetDataMux pHal_SetDataMux;
    Hal_SetupRMux pHal_SetupRMux;
    Hal_SetupWMux pHal_SetupWMux;
    Hal_GetFPS pHal_GetFPS;
    Hal_GetFrameCount pHal_GetFrameCount;
    Hal_Check3ATrigger pHal_Check3ATrigger;
    Hal_AF_StatsEnable pHal_AF_StatsEnable;
    Hal_AF_SetStatsMode pHal_AF_SetStatsMode;
    Hal_AF_GetNumWins pHal_AF_GetNumWins;
    Hal_AF_SetWins pHal_AF_SetWins;
    Hal_AF_GetWins pHal_AF_GetWins;
    Hal_AF_GetStats pHal_AF_GetStats;
    Hal_AF_SetFilterAttr pHal_AF_SetFilterAttr;
    Hal_AF_GetFilterAttr pHal_AF_GetFilterAttr;
    Hal_AE_SetISPDigitalGain pHal_AE_SetISPDigitalGain;
    Hal_AEAWB_StatsEnable pHal_AEAWB_StatsEnable;
    Hal_AEAWB_StatsMode pHal_AEAWB_StatsMode;
    Hal_AWB_GetStats pHal_AWB_GetStats;
    Hal_AWB_SetWin pHal_AWB_SetWin;
    Hal_AWB_SourceSelection pHal_AWB_SourceSelection;
    int (*pHal_AWB_GetStatsPtr)(struct __isp_hal_handle_t *, ISP_AWB_AVGS **, u32 *, u32 *);
    Hal_AE_SetWin pHal_AE_SetWin;
    Hal_AE_GetWin pHal_AE_GetWin;
    Hal_AE_SetIntLine pHal_AE_SetIntLine;
    Hal_AE_SetSubWinCfg pHal_AE_SetSubWinCfg;
    Hal_AE_SetRGBIRWin pHal_AE_SetRGBIRWin;
    int (*pHal_AE_GetStatsAddr)(struct __isp_hal_handle_t *, ISP_AE_AVGS **);
    int (*pHal_AE_GetStatsPtr)(struct __isp_hal_handle_t *, ISP_AE_AVGS **, u32 *, u32 *);
    Hal_MOT_StatsEnable pHal_MOT_StatsEnable;
    Hal_MOT_BackupStats pHal_MOT_BackupStats;
    Hal_MOT_GetStats pHal_MOT_GetStats;
    Hal_MOT_SetAttr pHal_MOT_SetAttr;
    int (*pHal_HISTO_StatsEnable)(struct __isp_hal_handle_t *, bool, int);
    int (*pHal_HISTO_BackupStats)(struct __isp_hal_handle_t *);
    int (*pHal_HISTO_GetStats)(struct __isp_hal_handle_t *, volatile ISP_AE_HISTX *, int);
    int (*pHal_HISTO_GetWins)(struct __isp_hal_handle_t *, ISP_HISTO_WIN *, int);
    int (*pHal_HISTO_SetWins)(struct __isp_hal_handle_t *, const ISP_HISTO_WIN *, int);
    int (*pHal_HISTO_SetAttr)(struct __isp_hal_handle_t *, const ISP_HISTO_ATTR *);
    int (*pHal_HISTO_GetStatsPtr)(struct __isp_hal_handle_t *, ISP_AE_HISTX **, int);
    Hal_RGBIR_StatsEnable pHal_RGBIR_StatsEnable;
    Hal_RGBIR_BackupStats pHal_RGBIR_BackupStats;
    Hal_RGBIR_GetStats pHal_RGBIR_GetStats;
    Hal_RGBIR_SetAttr pHal_RGBIR_SetAttr;
    Hal_RGBIR_SetWins pHal_RGBIR_SetWins;
    Hal_RGBIR_GetWins pHal_RGBIR_GetWins;
    Hal_EIS_Enable pHal_EIS_Enable;
    Hal_EIS_GetStatus pHal_EIS_GetStatus;
    Hal_EIS_Config pHal_EIS_Config;
    Hal_ClearAEAWBStats pHal_ClearAEAWBStats;
    Hal_EnableISP pHal_EnableISP;
    Hal_BypassISP pHal_BypassISP;
    Hal_EnableSensor pHal_EnableSensor;
    Hal_SWReset pHal_SWReset;
    Hal_SensorSWReset pHal_SensorSWReset;
    Hal_SensorPowerDown pHal_SensorPowerDown;
    Hal_SensorEnableMCLK pHal_SensorEnableMCLK;
    Hal_3DSensorReset pHal_3DSensorReset;
    Hal_3DSensorPowerOff pHal_3DSensorPowerOff;
    Hal_InputEnable pHal_InputEnable;
    IQ_OBC_CFG cali_obc;
    IQ_ALSC_CFG cali_alsc;
    Hal_CaliOBC_Update pHal_CaliOBC_Update;
    Hal_CaliLSC_Update pHal_CaliLSC_Update;
    Hal_CaliALSC_Update pHal_CaliALSC_Update;
    Hal_GetDebugInfoByItem pHal_GetDebugInfoByItem;
    Hal_SetDebugInfoByItem pHal_SetDebugInfoByItem;
    Hal_GetParamFromCfg pHal_GetParamFromCfg;
    Hal_SetParamToCfg pHal_SetParamToCfg;
    Hal_IQEnable pHal_IQEnable;
    Hal_GetIQEnable pHal_GetIQEnable;
    Hal_IQ_Init_Cfg pHal_IQ_Init_Cfg;
    Hal_IQ_DECOMP_Cfg pHal_IQ_DECOMP_Cfg;
    Hal_IQ_HDR16to12_Cfg pHal_IQ_HDR16to12_Cfg;
    Hal_IQ_FPN_Cfg pHal_IQ_FPN_Cfg;
    Hal_IQ_SDC_Cfg pHal_IQ_SDC_Cfg;
    Hal_IQ_DPC_Cfg pHal_IQ_DPC_Cfg;
    Hal_IQ_GE_Cfg pHal_IQ_GE_Cfg;
    Hal_IQ_ANTICT_Cfg pHal_IQ_ANTICT_Cfg;
    Hal_IQ_RGBIR_Cfg pHal_IQ_RGBIR_Cfg;
    Hal_IQ_OBC_Cfg pHal_IQ_OBC_Cfg;
    Hal_IQ_GAMA_C2A_ISP_Cfg pHal_IQ_GAMA_C2A_ISP_Cfg;
    Hal_IQ_LSC_Cfg pHal_IQ_LSC_Cfg;
    Hal_IQ_ALSC_Cfg pHal_IQ_ALSC_Cfg;
    Hal_IQ_BDNR_Cfg pHal_IQ_BDNR_Cfg;
    Hal_IQ_SpikeNR_Cfg pHal_IQ_SpikeNR_Cfg;
    Hal_IQ_BSNR_Cfg pHal_IQ_BSNR_Cfg;
    Hal_IQ_NM_Cfg pHal_IQ_NM_Cfg;
    Hal_IQ_DM_Cfg pHal_IQ_DM_Cfg;
    Hal_IQ_PostDN_Cfg pHal_IQ_PostDN_Cfg;
    Hal_IQ_FalseColor_Cfg pHal_IQ_FalseColor_Cfg;
    Hal_IQ_GAMA_A2A_ISP_Cfg pHal_IQ_GAMA_A2A_ISP_Cfg;
    Hal_IQ_WBG_Cfg pHal_IQ_WBG_Cfg;
    Hal_IQ_CsTk_Cfg pHal_IQ_CsTk_Cfg;
    Hal_IQ_DN_Spike_Cfg pHal_IQ_DN_Spike_Cfg;
    Hal_IQ_DN_BSNR_Cfg pHal_IQ_DN_BSNR_Cfg;
    Hal_IQ_DN_NM_Cfg pHal_IQ_DN_NM_Cfg;
    Hal_IQ_DN_DNR_Cfg pHal_IQ_DN_DNR_Cfg;
    Hal_IQ_CFAi_Cfg pHal_IQ_CFAi_Cfg;
    Hal_IQ_CFAi_NR_Cfg pHal_IQ_CFAi_NR_Cfg;
    Hal_IQ_Gamma_Cfg pHal_IQ_Gamma_Cfg;
    Hal_IQ_CFAI_NR_Enable pHal_IQ_CFAI_NR_Enable;
    Hal_ISPMasterEnable pHal_ISPMasterEnable;
    Hal_SenClkPol pHal_SenClkPol;
    Hal_SenPCLKDelay pHal_SenPCLKDelay;
    Hal_SenHsyncPol pHal_SenHsyncPol;
    Hal_SenVsyncPol pHal_SenVsyncPol;
    Hal_GetSenHsyncPol pHal_GetSenHsyncPol;
    Hal_GetSenVsyncPol pHal_GetSenVsyncPol;
    Hal_SenDataType pHal_SenDataType;
    Hal_SenDataPrecision pHal_SenDataPrecision;
    Hal_GetSenDataType pHal_GetSenDataType;
    Hal_GetSenDataPrecision pHal_GetSenDataPrecision;
    Hal_SenLeftShift pHal_SenLeftShift;
    Hal_SenFmtConv pHal_SenFmtConv;
    Hal_SenBayerFmt pHal_SenBayerFmt;
    Hal_SenRGBIRFmt pHal_SenRGBIRFmt;
    Hal_SenYCOrder pHal_SenYCOrder;
    Hal_SenVsyncDly pHal_SenVsyncDly;
    Hal_SenHsyncDly pHal_SenHsyncDly;
    Hal_SensorBus pHal_SensorBus;
    Hal_GetSensorBus pHal_GetSensorBus;
    Hal_HsyncPipeDelayYCmode pHal_HsyncPipeDelayYCmode;
    Hal_SetISPCrop pHal_SetISPCrop;
    Hal_GetISPCrop pHal_GetISPCrop;
    Hal_SetWDMACrop pHal_SetWDMACrop;
    Hal_GetWDMACrop pHal_GetWDMACrop;
    Hal_GetSenLineCnt pHal_GetSenLineCnt;
    Hal_isISPBusy pHal_isISPBusy;
    Hal_isFIFOFull pHal_isFIFOFull;
    Hal_SetCCMCfg pHal_SetCCMCfg;
    Hal_GetCCMCfg pHal_GetCCMCfg;
    Hal_EdgeEnable pHal_EdgeEnable;
    Hal_CFAIEnable pHal_CFAIEnable;
    Hal_CFAIParams pHal_CFAIParams;
    Hal_RDMAEnable pHal_RDMAEnable;
    Hal_RDMAAuto pHal_RDMAAuto;
    Hal_RDMACfg pHal_RDMACfg;
    Hal_RDMASwTrig pHal_RDMASwTrig;
    Hal_WDMAReset pHal_RDMAReset;
    Hal_WDMACfg pHal_WDMACfg;
    Hal_WDMASwTrig pHal_WDMASwTrig;
    Hal_WDMAEnable pHal_WDMAEnable;
    Hal_WDMAAuto pHal_WDMAAuto;
    Hal_WDMAReset pHal_WDMAReset;
    Hal_RingBuffEnable pHal_RingBuffEnable;
    Hal_RingBuffCfg pHal_RingBuffCfg;
    Hal_DMAClkForceActive pHal_DMAClkForceActive;
    Hal_DMAClkForceOff pHal_DMAClkForceOff;
    Hal_DMAClkWDMAMode pHal_DMAClkWDMAMode;
    Hal_MLoadApply pHal_MLoadApply;
    Hal_MLoadInitBuffer pHal_MLoadInitBuffer;
    Hal_MLoadFreeBuffer pHal_MLoadFreeBuffer;
    int (*pHal_MLoadTableSet)(struct __isp_hal_handle_t *, ISP_MLOAD_ID, const u16 *);
    int (*pHal_MLoadTableGet)(struct __isp_hal_handle_t *, ISP_MLOAD_ID, u16 *);
    int (*pHal_SetTranspose)(struct __isp_hal_handle_t *, bool);
    pthread_mutex_t MutexAFDone;
    pthread_mutex_t MutexAEDone;
    pthread_mutex_t MutexAEStatsDone;
    pthread_mutex_t MutexAeRowDone;
    pthread_mutex_t MutexAWBDone;
    pthread_mutex_t MutexVSSRDone;
    pthread_mutex_t MutexVEISPDone;
    pthread_mutex_t MutexVESRDone;
    pthread_mutex_t MutexRDMADone;
    pthread_mutex_t MutexWDMADone;
    pthread_mutex_t MutexStrobeDone;
    pthread_mutex_t MutexGeneralISR;
    pthread_mutex_t MutexMLoadDone;
    pthread_mutex_t MutexVDOSDone[4];
    pthread_cond_t CondAFDone;
    pthread_cond_t CondAEDone;
    pthread_cond_t CondAeRowDone;
    pthread_cond_t CondAWBDone;
    pthread_cond_t CondVSSRDone;
    pthread_cond_t CondVEISPDone;
    pthread_cond_t CondVESRDone;
    pthread_cond_t CondRDMADone;
    pthread_cond_t CondWDMADone;
    pthread_cond_t CondStrobeDone;
    pthread_cond_t CondVDOSDone[4];
    pthread_t ThreadPollEvent;
    pthread_t ThreadCmdQueue;
    thpool_t *workQueue;
    int nAlgoAFCBNum;
    int nAlgoAECBNum;
    int nAeRowCBNum;
    int nAlgoAWBCBNum;
    int nAlgoEISCBNum;
    int nVsyncStartCBNum;
    int nVsyncEndCBNum;
    int nVsyncEndISPCBNum;
    int isp_fd;
    int isp_mem_fd;
    int isp_mem_cacheable_fd;
    void *isp_mem_addr;
    void *isp_mem_cacheable_addr;
    ISP_KERNEL_MEM isp_mem_cfg;
    FRAMEINFO_MEM frameinfo_mem_cfg;
    MLOAD_IQ_MEM mload_mem_cfg;
    pthread_t ThreadAF[2];
    Hal_AlgoAFCB pAlgoAFCB[2];
    void *pAFCBData[2];
    ISP_CALLBACK_TYPE eAlgoAFCBType[2];
    pthread_t ThreadAE[2];
    Hal_AlgoAECB pAlgoAECB[2];
    void *pAECBData[2];
    ISP_CALLBACK_TYPE eAlgoAECBType[2];
    Hal_AeRowCB pAeRowCB[2];
    void *AeRowCBData[2];
    pthread_t ThreadAWB[2];
    Hal_AlgoAWBCB pAlgoAWBCB[2];
    void *pAWBCBData[2];
    ISP_CALLBACK_TYPE eAlgoAWBCBType[2];
    pthread_t VsyncStartCBThread[8];
    Hal_VsyncStartCB pHal_VsyncStartCB[8];
    void *pHal_VsyncStartCBData[8];
    ISP_CALLBACK_TYPE eVsyncStartCBType[8];
    bool VsyncStartCBExit[8];
    pthread_t VsyncEndCBThread[4];
    Hal_VsyncEndCB pHal_VsyncEndCB[4];
    void *pHal_VsyncEndCBData[4];
    ISP_CALLBACK_TYPE eVsyncEndCBType[4];
    bool VsyncEndCBExit[4];
    pthread_t VsyncEndISPCBThread[4];
    Hal_VsyncEndCB pHal_VsyncEndISPCB[4];
    void *pHal_VsyncEndISPCBData[4];
    ISP_CALLBACK_TYPE eVsyncEndISPCBType[4];
    Hal_SenFIFOFullCB pHal_SenFIFOFullCB;
    void *pHal_SenFIFOFullCBData;
    Hal_WDMAFIFOFullCB pHal_WDMAFIFOFullCB;
    void *pHal_WDMAFIFOFullCBData;
    pthread_t ThreadVDOS[4];
    Hal_VDOSCB pHal_VDOSCB[4];
    void *pHal_VDOSCBData[4];
    ISP_CALLBACK_TYPE eVDOSCBType[4];
    volatile FRAME_STATE *FrameState;
    volatile ISP_INTERRUPTS_STATE *ISPIntsState;
    unsigned char *FrameStateMmapBase;
    u32 FrameStateMmapAlignPhysAddr;
    u32 FrameStateMmapOffset;
    volatile bool bInActive;
    int nSensorFPS;
    int b3DEnable;
    volatile INT_TASK_ORDER strTaskOrder;
    u32 u4ISPDigitalGain;
    IQ_OBC_CFG strOBC[4];
    u32 isp_flag;
    isp_handle_t *isp_drv;
    int exit;
    u8 sensor_type;
};

typedef struct __isp_hal_handle_t isp_hal_handle_t;
int isp_hal_probe(void *, void *);
int isp_hal_release(isp_hal_handle_t *);

#endif
