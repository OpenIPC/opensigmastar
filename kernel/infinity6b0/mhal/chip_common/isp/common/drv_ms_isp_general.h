#ifndef _MHAL_CHIP_COMMON_ISP_COMMON_DRV_MS_ISP_GENERAL_H_
#define _MHAL_CHIP_COMMON_ISP_COMMON_DRV_MS_ISP_GENERAL_H_

#include "../../common/mhal_common.h"

typedef struct
{
    unsigned int x;
    unsigned int y;
    unsigned int width;
    unsigned int height;
} ISP_WDMA_CROP_RANGE;

typedef enum
{
    ISP_COLOR_SPACE_YUV = 0,
    ISP_COLOR_SPACE_BAYER = 1,
} ISP_COLOR_SPACE;

typedef enum
{
    ISP_DATAPRECISION_8 = 0,
    ISP_DATAPRECISION_10 = 1,
    ISP_DATAPRECISION_16 = 2,
    ISP_DATAPRECISION_12 = 3,
    ISP_DATAPRECISION_1T4P_8 = 4,
    ISP_DATAPRECISION_1T4P_10 = 5,
    ISP_DATAPRECISION_1T4P_16 = 6,
    ISP_DATAPRECISION_1T4P_12 = 7,
    ISP_DATAPRECISION_1T4P_8_EXT = 8,
    ISP_DATAPRECISION_FBC_12 = 10,
} ISP_DATAPRECISION;

typedef enum
{
    BAYER_RG = 0,
    BAYER_GR = 1,
    BAYER_BG = 2,
    BAYER_GB = 3,
} SEN_BAYER;

typedef enum
{
    RGBIR_R0 = 0,
    RGBIR_G0 = 1,
    RGBIR_B0 = 2,
    RGBIR_G1 = 3,
    RGBIR_G2 = 4,
    RGBIR_I0 = 5,
    RGBIR_G3 = 6,
    RGBIR_I1 = 7,
    RGBIR_NONE = 8,
} SEN_RGBIR;

typedef enum
{
    YUV422_CY = 0,
    YUV422_YC = 1,
} YUV_ORDER;

typedef enum
{
    IQ_OBC = 0,
    IQ_WBG = 1,
    IQ_WBG0 = 2,
    IQ_WBG1 = 3,
    IQ_LSC = 4,
    IQ_CROSSTALK = 5,
    IQ_AEAWB_STATS = 6,
    IQ_DPC = 7,
    IQ_SPIKE_NR = 8,
    IQ_MEAN_FILTER = 9,
    IQ_NOISE_MASKING = 10,
    IQ_FALSECOLOR = 11,
    IQ_CFAi = 12,
    IQ_CFAi_NR = 13,
    IQ_DNR = 14,
    IQ_DNR_LUM = 15,
    IQ_AF_STATS = 16,
    IQ_CCM = 17,
    IQ_UVCM = 18,
    IQ_GAMMA_RAW_LC = 19,
    IQ_GAMMA_RGB_LC = 20,
    IQ_GAMMA16TO16 = 21,
    IQ_ALSC = 22,
    IQ_MOTION = 23,
    IQ_ROTATE = 24,
    IQ_END = 25,
} ISP_IQ_BLK;

typedef enum
{
    ISP_WDMA_ICP = 0,
    ISP_WDMA_SIF = 1,
    ISP_WDMA_ISP = 2,
    ISP_WDMA_ISPDS = 3,
    ISP_WDMA_ISPSWAPYC = 4,
    ISP_WDMA_VDOS = 5,
    ISP_WDMA_ISP_GREY = 6,
    ISP_WDMA_ISP_OUT = 7,
    ISP_WDMA_RGBIR_IN = 8,
    ISP_WDMA_DEFAULT_SIF = 9,
    ISP_WDMA_DEFAULT_YC = 10,
} WDMA_PATH;

typedef struct
{
    unsigned int nWdmaGenVsyncLineToRdma;
    unsigned int nRdmaVsyncFromLineOrExt;
    unsigned int nRdmaAutoTriggerModeSelect;
} ISP_RAW_FETCH_PIPE_EXT_CONFIG_T;

typedef enum
{
    ISP_DOMAIN_YUV422_PACK = 0,
    ISP_DOMAIN_YUV422_SEMI_PLANNER = 1,
    ISP_DOMAIN_YUV_422_PLANNER = 2,
    ISP_DOMAIN_YUV420_SEMI_PLANNER = 3,
    ISP_DOMAIN_YUV_420_PLANNER = 4,
    ISP_DOMAIN_ARGB444_PACK = 5,
} ISP_EXT_WDMA_FMT_DOMAIN_MODE;

typedef struct
{
    MS_U32 width;
    MS_U32 height;
    MS_U32 x;
    MS_U32 y;
    WDMA_PATH eExtWdmaPath;
    MS_U32 nExtWdmaMiuAddr[2];
    MS_U32 nExtWdmaMiuPitch[2];
    MS_U16 u16DmaEn;
    ISP_EXT_WDMA_FMT_DOMAIN_MODE eExtWdmaFmtDomainMode;
    MS_U16 u16CropEn;
    ISP_WDMA_CROP_RANGE tExtWdmaCrop;
    MS_BOOL bStoreAutoMode;
    MS_U16 u16MiuReqThdY;
    MS_U16 u16MiuReqThdC;
    MS_U16 u16MiuReqMax;
} __attribute__((packed)) ISP_EXT_WDMA_ATTR;

typedef struct
{
    MS_U16 u2BlkSize_x;
    MS_U16 u2BlkSize_y;
    MS_U16 u2BlkNum_x;
    MS_U16 u2BlkNum_y;
    MS_U16 u2BlkOfst_h;
    MS_U16 u2BlkOfst_v;
} ISP_AE_WIN;

typedef struct
{
    MS_U16 Rgbir_stats[256];
} ISP_RGBIR_STATS;

typedef struct
{
    short unsigned int HDR_stats[1024];
} ISP_HDR_STATS;

typedef struct
{
    MS_U8 uAvgR;
    MS_U8 uAvgG;
    MS_U8 uAvgB;
    MS_U8 uAvgY;
} ISP_AE_AVGS;

typedef struct
{
    MS_U16 u2HistR[40];
    MS_U16 u2HistG[40];
    MS_U16 u2HistB[40];
} ISP_AE_HIST0;

typedef struct
{
    MS_U16 u2HistY[128];
} ISP_AE_HISTX;

typedef struct
{
    ISP_AE_HIST0 Hist0;
    ISP_AE_HISTX Hist1;
    ISP_AE_HISTX Hist2;
    ISP_RGBIR_STATS HistIR;
    ISP_AE_AVGS Avgs[1024];
    ISP_AE_AVGS Avgs1[1024];
} ISP_AE_STATIS;

typedef struct
{
    int x_start;
    int y_start;
    int width;
    int height;
} ISP_CROP_WIN;

typedef struct
{
    int x_start;
    int y_start;
    int width;
    int height;
} IspCropWin_t;

typedef struct
{
    MS_U16 u2BlkNum_x;
    MS_U16 u2BlkNum_y;
    MS_U16 u2BlkVaild_x;
    MS_U16 u2BlkVaild_y;
    MS_U16 u2BlkValidLowLux_x;
    MS_U16 u2BlkValidLowLux_y;
    MS_U8 AccEnhanceRatio;
} ISP_AWB_WIN;

typedef struct
{
    MS_U16 u2BlkNum_x;
    MS_U16 u2BlkNum_y;
    MS_U16 u2BlkVaild_x;
    MS_U16 u2BlkVaild_y;
    MS_U16 u2BlkValidLowLux_x;
    MS_U16 u2BlkValidLowLux_y;
    MS_U8 AccEnhanceRatio;
} IspAwbWin_t;

typedef struct
{
    unsigned int x_start;
    unsigned int y_start;
    unsigned int x_end;
    unsigned int y_end;
} IspAfSubWin_t;

typedef struct
{
    unsigned int u32InWidth;
    unsigned int u32InHeight;
    short unsigned int u16AfRoiMode;
    short unsigned int u16VerticalBlockNum;
    IspAfSubWin_t AfSubWin[16];
} IspAfWin_t;

typedef struct
{
    short unsigned int u2Stawin_x_offset;
    short unsigned int u2Stawin_x_size;
    short unsigned int u2Stawin_y_offset;
    short unsigned int u2Stawin_y_size;
} ISP_HISTO_WIN;

typedef struct
{
    unsigned char acc_sft;
    short unsigned int u2BlkSize_x;
    short unsigned int u2BlkSize_y;
    short unsigned int u2BlkNum_x;
    short unsigned int u2BlkNum_y;
    short unsigned int u2Blk_h_offset;
    short unsigned int u2Blk_v_offset;
} ISP_HISTO_ATTR;

typedef struct
{
    short unsigned int nRgain;
    short unsigned int nGrgain;
    short unsigned int nGbgain;
    short unsigned int nBgain;
} IspAwbGain_t;

typedef struct
{
    MS_U8 uAvgR;
    MS_U8 uAvgG;
    MS_U8 uAvgB;
} ISP_AWB_AVGS;

typedef struct
{
    ISP_AWB_AVGS Avgs[11520];
} ISP_AWB_STATIS;

typedef struct
{
    ISP_AWB_AVGS Avgs[11520];
} IspAwbStatis_t;

typedef enum
{
    SIF_BUS_PARL = 0,
    SIF_BUS_MIPI = 1,
} SIF_BUS;

typedef enum
{
    CLK_POL_POS = 0,
    CLK_POL_NEG = 1,
} CLK_POL;

typedef enum
{
    ISP_DNR_PATH_BEFORE_HDR = 0,
    ISP_DNR_PATH_AFTER_HDR = 1,
} ISP_DNR_PATH_SEL;

typedef struct
{
    MS_U32 x;
    MS_U32 y;
    MS_U32 h;
    MS_U32 w;
} RECT_t;

typedef enum
{
    eIspInOutMode_RealTimeModeNoHDR = 0,
    eIspInOutMode_RealTimeModeHDR = 1,
    eIspInOutMode_FrameModeNoHDR = 2,
    eIspInOutMode_FrameModeHDR = 3,
    eIspInOutMode_RealTimeModeYuv = 4,
    eIspInOutMode_FrameModeYuv = 5,
} IspInOutMode_e;

typedef enum
{
    eIspHDRType_OFF = 0,
    eIspHDRType_VC = 1,
    eIspHDRType_DOL = 2,
    eIspHDRType_EMB = 3,
    eIspHDRType_LI = 4,
    eIspHDRType_MAX = 5,
} IspHDRType_e;

typedef enum
{
    eIsp3DNRCompressLevel_0 = 0,
    eIsp3DNRCompressLevel_1 = 1,
    eIsp3DNRCompressLevel_2 = 2,
    eIsp3DNRCompressLevel_3 = 3,
} Isp3DNRCompressLevel_e;

typedef enum
{
    eIspDNRBitDepth_8 = 0,
    eIspDNRBitDepth_12 = 1,
} IspDNRBitDepth_e;

typedef enum
{
    eIspDNRBlockMode = 0,
    eIspDNRLinearMode = 1,
} IspDNRDataArrange_e;

typedef enum
{
    eIspDNRBlock_128 = 0,
    eIspDNRBlock_256 = 1,
} IspDNRBlockWidth_e;

typedef enum
{
    eIspDNRDramRow_2K = 0,
    eIspDNRDramRow_1K = 1,
} IspDNRDramRowMode_e;

typedef enum
{
    E_ISP_DNR_PREHIST_DS_1_1 = 0,
    E_ISP_DNR_PREHIST_DS_1_2 = 1,
    E_ISP_DNR_PREHIST_DS_1_4 = 2,
    E_ISP_DNR_PREHIST_DS_1_8 = 3,
} IspDNRPreHistDS_e;

typedef enum
{
    eIspRotationType_0 = 0,
    eIspRotationType_90 = 1,
    eIspRotationType_180 = 2,
    eIspRotationType_270 = 3,
    eIspRotationType_Mirror = 4,
    eIspRotationType_Flip = 5,
    eIspRotationType_90_Mirror = 6,
    eIspRotationType_270_Mirror = 7,
} IspRotationType_e;

typedef enum
{
    E_ISP_IRQ_WDMA420 = 1,
    E_ISP_IRQ_BUSY_FALLING = 2,
} IspIrqMode_e;

typedef enum
{
    E_ISP_IRQ_NONE = 0,
    E_ISP_IRQ_FRAMEDONE = 1,
    E_ISP_IRQ_FRAMEDROP = 2,
    E_ISP_IRQ_VSYNC = 4,
} IspIrqStatus_e;

typedef enum
{
    E_ISP_CMDQ_IRQ_IDLE = 1,
    E_ISP_CMDQ_IRQ_OUTPUT_DONE = 2,
    E_ISP_CMDQ_IRQ_DMA420_DONE = 4,
    E_ISP_CMDQ_IRQ_DMA420_LINE_HIT = 8,
    E_ISP_CMDQ_IRQ_IDLE_RAW_STATE = 16,
    E_ISP_CMDQ_IRQ_MLOAD_DONE_RAW_STATE = 32,
    E_ISP_CMDQ_IRQ_MLOAD_DONE = 64,
    E_ISP_CMDQ_IRQ_WDMA1_DONE = 128,
    E_ISP_CMDQ_IRQ_RDMA1_DONE = 256,
} IspCmdqIrqEvent_e;

typedef enum
{
    E_ISP_FBC_VSYNC_PIPE0 = 0,
    E_ISP_FBC_VSYNC_PIPE1 = 1,
    E_ISP_FBC_VSYNC_PIPE2 = 2,
    E_ISP_FBC_VSYNC_RIU_CTRL = 3,
} IspWdmaFbcVsyncSelection;

typedef struct
{
    short unsigned int u16InWidth;
    short unsigned int u16InHeight;
    SEN_BAYER eBayerId;
    Isp3DNRCompressLevel_e eBitDepth;
    IspDNRDataArrange_e eDataMode;
    IspDNRBlockWidth_e eBlockWidth;
    IspDNRDramRowMode_e eRowMode;
    unsigned int u32HistBaseAddr;
    unsigned int u32RefBaseRdmaAddr[4];
    unsigned int u32RefBaseWdmaAddr[4];
    MS_BOOL bRingMode;
    IspDNRPreHistDS_e ePreHistDS;
    unsigned char u8RefRdmaReqThrd;
    unsigned char u8RefRdmaReqMax;
    unsigned char u8RefWdmaReqThrd;
    unsigned char u8RefWdmaReqMax;
} IspDNRAttr_t;

typedef struct
{
    IspRotationType_e eRotType;
    short unsigned int u16InWidth;
    short unsigned int u16InHeight;
    IspDNRBitDepth_e eBitDepth;
    IspDNRDataArrange_e eDataMode;
    IspDNRBlockWidth_e eBlockWidth;
    IspDNRDramRowMode_e eRowMode;
    unsigned int u32BaseAddr[4];
    unsigned char u8MiuReqNum;
    unsigned char u8MiuReqCycle;
    MS_BOOL bRingMode;
} IspROTAttr_t;

typedef struct
{
    MS_BOOL bDnrEnable;
    IspRotationType_e eRotType;
    short unsigned int u16InWidth;
    short unsigned int u16InHeight;
    unsigned int u32MotBaseRdmaAddr[4];
    unsigned int u32MotBaseWdmaAddr[4];
    unsigned char u8WdmaMiuReqNum;
    unsigned char u8WdmaMiuReqCycle;
    unsigned char u8RdmaMiuReqNum;
    unsigned char u8RdmaMiuReqCycle;
    MS_BOOL bRingMode;
} IspMotionAttr_t;

typedef struct
{
    IspInOutMode_e eMode;
    IspHDRType_e eHdrType;
    short unsigned int u16InWidth;
    short unsigned int u16InHeight;
    short unsigned int u16IQWidth;
    short unsigned int u16IQHeight;
    RECT_t tCrop;
    RECT_t tAeWinCrop;
    RECT_t tAwbWinCrop;
    RECT_t tAeWinCropMax;
    RECT_t tAwbWinCropMax;
    SEN_BAYER eSnrBayerID;
    SEN_RGBIR eSnrRgbIrId;
    YUV_ORDER eYuvOrder;
    ISP_DATAPRECISION eIspDataPrecision;
    ISP_AE_WIN tAeWin;
    IspAwbWin_t tAwbWin;
    IspAfWin_t tAfWin;
    IspRotationType_e eIspRotType;
    MS_BOOL bIsFrameMode;
    MS_BOOL bIsEnableHdrPipe;
    MS_BOOL bIsPost3DNR;
    MS_BOOL bIsDomainYUV;
    MS_BOOL bForceIspSclAckEnable;
    MS_BOOL bGamma16to12Enable;
    MS_BOOL bAeEnable;
    MS_BOOL bAwbEnable;
    short unsigned int nIspEarlyAeDoneRatio;
} IspInOutAttr_t;

typedef struct
{
    unsigned int u32Width;
    unsigned int u32Height;
    ISP_DATAPRECISION eIspDataPrecision;
    unsigned int nIsHeadTail;
    unsigned int nIsRawStoreAutoMode;
    unsigned char u8MiuReqThrd;
    unsigned char u8MiuReqMax;
} IspWdmaCfg_t;

typedef struct
{
    unsigned int u32Width;
    unsigned int u32Height;
    unsigned int u32Pitch;
    unsigned int u32StartX;
    ISP_DATAPRECISION eIspDataPrecision;
    SEN_BAYER eBayerId;
    YUV_ORDER eYuvOrder;
    unsigned int nIsHeadTail;
    unsigned int nIsRawFetchAutoMode;
    unsigned int nIsRawFetchRingMode;
    ISP_RAW_FETCH_PIPE_EXT_CONFIG_T tPipeExtCfg;
    ISP_COLOR_SPACE eColorSpace;
    unsigned char u8MiuReqThrd;
    unsigned char u8MiuReqMax;
} IspRdmaCfg_t;

#endif
