#ifndef _IMPL_ISP_HAL_COMMON_DRV_MS_ISP_GENERAL_H_
#define _IMPL_ISP_HAL_COMMON_DRV_MS_ISP_GENERAL_H_

#include "../../../interface/include/isp/mhal_vpe_isp.h"
#include "mi_sys_datatype.h"
#include "../../common/hal_common/mhal_common.h"
#include "cam_os_wrapper.h"
#include "ifado/hal_isp_af.h"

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
    ISP_DATAPRECISION_12 = 2,
    ISP_DATAPRECISION_14 = 3,
    ISP_DATAPRECISION_16 = 4,
    ISP_DATAPRECISION_1T4P_8 = 5,
    ISP_DATAPRECISION_1T4P_10 = 6,
    ISP_DATAPRECISION_1T4P_16 = 7,
    ISP_DATAPRECISION_1T4P_12 = 8,
    ISP_DATAPRECISION_1T4P_8_EXT = 9,
    ISP_DATAPRECISION_FBC_12 = 10,
    ISP_DATAPRECISION_16_MODE2 = 12,
    ISP_DATAPRECISION_ARGB8888 = 13,
    ISP_DATAPRECISION_ARGB101010 = 14,
    ISP_DATAPRECISION_CE_6 = 15,
    ISP_DATAPRECISION_48 = 16,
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
    YUV422_TO_444_DUPLICATE = 0,
    YUV422_TO_444_AVG = 1,
    YUV422_TO_444_LPF7x3 = 2,
} YUV422_TO_444_MODE;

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
    ISP_HDROUT_LEFTSHIFT4 = 0,
    ISP_HDROUT_NO_SHIFT = 1,
    ISP_HDROUT_SHIFT_DATA_LEFTSHIFT4 = 2,
    ISP_HDROUT_SHIFT_DATA_NO_SHIFT = 3,
} ISP_HDROUT_DATA_MODE;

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
    ISP_WDMA_HDROUT = 11,
    ISP_WDMA_BF_3DNR = 12,
    ISP_WDMA_BF_WDR = 13,
    ISP_WDMA_BF_RGB2YUV = 14,
} WDMA_PATH;

typedef enum
{
    ISP_RDMA_SEG_DISABLE = 0,
    ISP_RDMA_SEG0 = 1,
    ISP_RDMA_SEG1 = 2,
    ISP_RDMA_SEG2 = 3,
    ISP_RDMA_SEG3 = 4,
    ISP_RDMA_SEG4 = 5,
} EXTRDMA_PATH;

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
    ISP_DOMAIN_YUV422_PLANNER = 2,
    ISP_DOMAIN_YUV420_SEMI_PLANNER = 3,
    ISP_DOMAIN_YUV420_PLANNER = 4,
    ISP_DOMAIN_ARGB444_PACK = 5,
    ISP_DOMAIN_ARGB8888_PACK = 6,
    ISP_DOMAIN_RGB101010_PACK = 7,
    ISP_DOMAIN_BAYER_16_MODE1 = 8,
    ISP_DOMAIN_BAYER_16_MODE2 = 9,
    ISP_DOMAIN_BAYER_12 = 10,
    ISP_DOMAIN_BAYER_10 = 11,
    ISP_DOMAIN_BAYER_8 = 12,
    ISP_DOMAIN_ABGR8888_PACK = 13,
    ISP_DOMAIN_BGRA8888_PACK = 14,
    ISP_DOMAIN_GRAY_8 = 15,
} ISP_EXT_WDMA_FMT_DOMAIN_MODE;

typedef enum
{
    E_ISP_WDMA_TYPE_NORMAL = 0,
    E_ISP_WDMA_TYPE_HANDSHAKE_HW_AUTOSYNC = 1,
    E_ISP_WDMA_TYPE_MAX = 2,
} ISP_Ext_WDMA_Type_e;

typedef struct
{
    MS_U32 width;
    MS_U32 height;
    MS_U32 x;
    MS_U32 y;
    WDMA_PATH eExtWdmaPath;
    ss_miu_addr_t nExtWdmaMiuAddr[3];
    MS_U32 nExtWdmaMiuPitch[3];
    MS_U16 u16DmaEn;
    ISP_EXT_WDMA_FMT_DOMAIN_MODE eExtWdmaFmtDomainMode;
    MS_U16 u16CropEn;
    ISP_WDMA_CROP_RANGE tExtWdmaCrop;
    MS_BOOL bStoreAutoMode;
    MS_U16 u16MiuReqThdY;
    MS_U16 u16MiuReqThdC;
    MS_U16 u16MiuReqMax;
    MS_BOOL bIsIsp1;
    ISP_HDROUT_DATA_MODE eHdrOutDataMode;
    MS_BOOL bSwapYC;
    MS_BOOL bSwapUV;
    MI_SYS_CompressMode_e eCompressMode;
    MHalVpeIspCrcMode_e eCrcMode;
    MS_U32 u32FrameIdx;
    ISP_Ext_WDMA_Type_e eWdmaType;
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
    MS_U16 HDR_stats[1024];
} ISP_HDR_STATS;

typedef struct
{
    int x_start;
    int y_start;
    int width;
    int height;
} IspCropWin_t;

typedef struct
{
    int x_start;
    int y_start;
    int width;
    int height;
} ISP_CROP_WIN;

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
    u32 x_start;
    u32 y_start;
    u32 x_end;
    u32 y_end;
} IspAfSubWin_t;

typedef struct
{
    u32 u32InWidth;
    u32 u32InHeight;
    u16 u16AfRoiMode;
    u16 u16VerticalBlockNum;
    IspAfSubWin_t AfSubWin[16];
} IspAfWin_t;

typedef struct
{
    u16 u2Stawin_x_offset;
    u16 u2Stawin_x_size;
    u16 u2Stawin_y_offset;
    u16 u2Stawin_y_size;
} ISP_HISTO_WIN;

typedef struct
{
    u8 acc_sft;
    u16 u2BlkSize_x;
    u16 u2BlkSize_y;
    u16 u2BlkNum_x;
    u16 u2BlkNum_y;
    u16 u2Blk_h_offset;
    u16 u2Blk_v_offset;
} ISP_HISTO_ATTR;

typedef struct
{
    MS_U16 nRgain;
    MS_U16 nGrgain;
    MS_U16 nGbgain;
    MS_U16 nBgain;
} IspAwbGain_t;

typedef struct
{
    MS_U8 uAvgR;
    MS_U8 uAvgG;
    MS_U8 uAvgB;
} __attribute__((aligned(1))) ISP_AWB_AVGS;

typedef struct
{
    ISP_AWB_AVGS Avgs[11520] __attribute__((aligned(1)));
} __attribute__((aligned(16))) IspAwbStatis_t;

typedef struct
{
    MS_U32 x;
    MS_U32 y;
    MS_U32 h;
    MS_U32 w;
} RECT_t;

typedef enum
{
    eIspRunMode_RealTimeModeNoHDR = 0,
    eIspRunMode_RealTimeModeHDR = 1,
    eIspRunMode_FrameModeNoHDR = 2,
    eIspRunMode_FrameModeHDR = 3,
    eIspRunMode_RealTimeModeYuv = 4,
    eIspRunMode_FrameModeYuv = 5,
    eIspRunMode_DspModeNoHDR = 6,
    eIspRunMode_DspModeHDR = 7,
} IspRunMode_e;

typedef enum
{
    eIspHdrType_OFF = 0,
    eIspHdrType_VC = 1,
    eIspHdrType_DOL = 2,
    eIspHdrType_EMB = 3,
    eIspHdrType_LI = 4,
    eIspHdrType_DCG = 5,
    eIspHdrType_MAX = 6,
} IspHdrType_e;

typedef struct
{
    IspHdrType_e eHDRMode;
} IspHdrCfg_t;

typedef enum
{
    eIsp3DNRCompressLevel_0 = 0,
    eIsp3DNRCompressLevel_1 = 1,
    eIsp3DNRCompressLevel_2 = 2,
    eIsp3DNRCompressLevel_3 = 3,
    eIsp3DNRCompressLevel_4 = 4,
    eIsp3DNRCompressLevel_5 = 5,
    eIsp3DNRCompressLevel_6 = 6,
    eIsp3DNRCompressLevel_7 = 7,
} Isp3dnrCompressLevel_e;

typedef enum
{
    eIspDNRBitDepth_12 = 0,
    eIspDNRBitDepth_10 = 1,
    eIspDNRBitDepth_8 = 2,
    eIspDNRBitDepth_6 = 3,
    eIspDNRBitDepth_dsc_0 = 4,
    eIspDNRBitDepth_dsc_1 = 5,
    eIspDNRBitDepth_dsc_2 = 6,
    eIspDNRBitDepth_dsc_3 = 7,
    eIspDNRBitDepth_dsc_4 = 8,
} IspDNRBitDepth_e;

typedef enum
{
    eIspYuvCompress_None = 0,
    eIspYuvCompress_10to6 = 1,
    eIspYuvCompress_Dsc = 2,
    eIspYuvCompress_10to8 = 3,
} IspYuvCompressMode_e;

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
    E_ISP_WDR_PIPE_LY2 = 0,
    E_ISP_WDR_PIPE_LY3 = 1,
    E_ISP_WDR_PIPE_BIG = 2,
} IspWdrPipe_e;

typedef enum
{
    E_ISP_DNR_ROUNDER_FBC = 1,
    E_ISP_DNR_ROUNDER_CE = 2,
    E_ISP_DNR_ROUNDER_DSC = 4,
} IspDnrCompRounder_e;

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
    eIspRotationType_Max = 8,
} IspRotationType_e;

typedef enum
{
    E_ISP_IRQ_WDMA420 = 1,
    E_ISP_IRQ_DSP_SEG1 = 2,
    E_ISP_IRQ_DSP_SEG2 = 4,
    E_ISP_IRQ_DSP_SEG3 = 8,
    E_ISP_IRQ_DSP_SEG4 = 16,
} IspIrqMode_e;

typedef enum
{
    E_ISP_IRQ_NONE = 0,
    E_ISP_IRQ_FRAMEDONE = 1,
    E_ISP_IRQ_FRAMEDROP = 2,
    E_ISP_IRQ_VSYNC = 4,
    E_ISP_IRQ_ISPIF_VSYNC = 8,
    E_ISP_IRQ_CRC_FAIL = 16,
    E_ISP_IRQ_RDMADSC_FAIL = 32,
    E_ISP_IRQ_3DNRDSC_FAIL = 64,
    E_ISP_IRQ_FIFOFULL = 128,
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
    E_ISP_CMDQ_IRQ_RDMA2_DONE = 256,
    E_ISP_CMDQ_IRQ_RDMA1_DONE = 512,
    E_ISP_CMDQ_IRQ_RDMA0_DONE = 1024,
    E_ISP_CMDQ_IRQ_IDLE0 = 2048,
    E_ISP_CMDQ_IRQ_IDLE1 = 4096,
    E_ISP_CMDQ_IRQ_IDLE2 = 8192,
    E_ISP_CMDQ_IRQ_IDLE3 = 16384,
    E_ISP_CMDQ_IRQ_IDLE0_RAW = 32768,
    E_ISP_CMDQ_IRQ_IDLE1_RAW = 65536,
    E_ISP_CMDQ_IRQ_IDLE2_RAW = 131072,
    E_ISP_CMDQ_IRQ_IDLE3_RAW = 262144,
    E_ISP_CMDQ_IRQ_IR_WDMA_DONE = 524288,
    E_ISP_CMDQ_IRQ_ISP_BUSY_RISING = 1048576,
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
    u16 u16InWidth;
    u16 u16InHeight;
    Isp3dnrCompressLevel_e eCompressLevel;
    IspDNRPreHistDS_e ePreHistDS;
    ss_miu_addr_t u32HistBaseAddr;
    ss_miu_addr_t u32RefBaseRdmaAddr[4];
    ss_miu_addr_t u32RefBaseWdmaAddr[4];
} IspDnrAttr_t;

typedef struct
{
    IspRotationType_e eRotType;
    u16 u16InWidth;
    u16 u16InHeight;
    IspDNRBitDepth_e eBitDepth;
    ss_miu_addr_t u32BaseAddr[4];
    u8 u8MiuReqNum;
    u8 u8MiuReqCycle;
} IspRotAttr_t;

typedef struct
{
    IspRotationType_e eRotType;
    u16 u16FrameWidth;
    u16 u16FrameHeight;
    u16 u16Fps;
    u16 u16ExtraEn;
    u16 u16SliceRatio;
    u16 u16ClockRatioBeta;
    u16 u16IsMultiMode;
    u16 u16RotFrameCount;
    u32 u32RotAction;
    ss_miu_addr_t u32RotBaseAddr;
    u16 u16_reg_rot_ofs_w_00;
    u16 u16_reg_rot_ofs_w_01;
    u16 u16_reg_rot_ofs_w_10;
    u16 u16_reg_rot_ofs_w_11;
    u64 u64RetFrameClockAfterRot;
    u16 u16RetSliceNumM1;
    u16 u16RetIsPingPong;
    u16 u16RetMiuRdCnt;
    u16 u16RetExtra0;
    u16 u16RetWidth0;
    u16 u16RetPitch00;
    u16 u16RetPitch01;
    u32 u32RetAddr00Size;
    u32 u32RetAddr01Size;
    u16 u16RetExtra1;
    u16 u16RetWidth1;
    u16 u16RetPitch10;
    u16 u16RetPitch11;
    u32 u32RetAddr10Size;
    u32 u32RetAddr11Size;
} IspRotParam_t;

typedef struct
{
    MS_BOOL bDnrEnable;
    IspRotationType_e eRotType;
    u16 u16InWidth;
    u16 u16InHeight;
    ss_miu_addr_t u32MotBaseRdmaAddr[4];
    ss_miu_addr_t u32MotBaseWdmaAddr[4];
    u8 u8WdmaMiuReqNum;
    u8 u8WdmaMiuReqCycle;
    u8 u8RdmaMiuReqNum;
    u8 u8RdmaMiuReqCycle;
    MS_BOOL bRingMode;
} IspMotionAttr_t;

typedef struct
{
    u8 select : 7;
    u8 dirty : 1;
} Isp3aSource_t;

typedef struct
{
    u16 ratio : 15;
    u16 dirty : 1;
} IspEarly3aDone_t;

typedef struct
{
    u16 u16InWidth;
    u16 u16InHeight;
    u16 u16IQWidth;
    u16 u16IQHeight;
    u16 u16PdafMode;
    RECT_t tCrop;
    RECT_t tAeWinCrop;
    RECT_t tAwbWinCrop;
    RECT_t tAeWinCropMax;
    RECT_t tAwbWinCropMax;
    SEN_BAYER eSnrBayerID;
    SEN_RGBIR eSnrRgbIrId;
    YUV_ORDER eYuvOrder;
    u8 u8ThermalIrMode;
    u32 u32SensorId;
    ISP_DATAPRECISION eIspDataPrecision;
    ISP_AE_WIN tAeWin;
    IspAwbWin_t tAwbWin;
    Isp3aSource_t aeSource;
    Isp3aSource_t histoSource;
    Isp3aSource_t awbSource;
    IspAfWin_t tAfWin;
    IspAfFilterAttr_t tAfFilterAttr;
    IspAfFilterSq_t tAfFilterSq;
    IspAfBnr_t tAfBNR;
    IspAfYParam_t tAfYParam;
    u8 u8AfSource;
    IspAfPreFilter_t tAfPreFilter;
    IspAfFirFilter_t tAfFirFilter;
    IspAfYMap_t tAfYMap;
    IspAfLdg_t tAfLdg;
    IspAfPeakMode_t tAfPeakMode;
    IspAfGMode_t tAfGMode;
    MS_BOOL bAeEnable;
    MS_BOOL bAwbEnable;
    MS_BOOL bAfEnable;
    MS_U8 u8IspAckTie1Mask;
    MS_BOOL _bIsDomainYUV;
} IspInOutAttr_t;

typedef struct
{
    u32 u32Width;
    u32 u32Height;
    ISP_DATAPRECISION eIspDataPrecision;
    u32 nIsHeadTail;
    u32 nIsRawStoreAutoMode;
    u8 u8MiuReqThrd;
    u8 u8MiuReqMax;
} IspWdmaCfg_t;

typedef struct
{
    MS_BOOL bY2bEnable;
    MS_BOOL bDiEnable;
    MS_BOOL bSwapYC;
    MS_BOOL bSwapUV;
    YUV422_TO_444_MODE eMode;
} IspRdma0Y2bCfg_t;

typedef struct
{
    u32 u32Width;
    u32 u32Height;
    u32 u32Pitch;
    u32 u32StartX;
    ISP_DATAPRECISION eIspDataPrecision;
    SEN_BAYER eBayerId;
    YUV_ORDER eYuvOrder;
    u32 nIsHeadTail;
    u32 nIsRawFetchAutoMode;
    u32 nIsRawFetchRingMode;
    ISP_RAW_FETCH_PIPE_EXT_CONFIG_T tPipeExtCfg;
    ISP_COLOR_SPACE eColorSpace;
    u8 u8MiuReqThrd;
    u8 u8MiuReqMax;
    IspRdma0Y2bCfg_t tY2bCfg;
    MI_SYS_CompressMode_e eCompressMode;
    MHalVpeIspCrcMode_e eCrcMode;
} IspRdmaCfg_t;

struct _IspInsideLdcParam
{
    u32 u0;
    u32 v0;
    s32 alpha;
    s32 beta;
};

typedef struct _IspInsideLdcParam IspInsideLdcParam_t;

struct _IspInsideLdcInfo
{
    IspInsideLdcParam_t stParam;
    MS_BOOL bEnable;
    u32 u32Width;
    u32 u32Height;
    u32 u32CropLeft;
    u32 u32CropRight;
    void *IspLdcPrivData;
};

typedef struct _IspInsideLdcInfo IspInsideLdcInfo_t;

#define ISP_PART(var, type, off) (*(type *)((u8 *)&(var) + (off)))
#define ISP_REG_BYTE(cfg, off) (*((volatile u8 *)(cfg) + (off)))

#endif
