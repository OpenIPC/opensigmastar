#ifndef _HAL_MS_ISP_H_
#define _HAL_MS_ISP_H_

#include "iq_struct.h"
#include "infinity3e_reg_isp9.h"
#include "infinity3e_reg_isp8.h"
#include "infinity3e_reg_isp7.h"
#include "infinity3e_reg_isp6.h"
#include "infinity3e_reg_isp5.h"
#include "infinity3e_reg_isp4.h"
#include "infinity3e_reg_isp3.h"
#include "infinity3e_reg_isp2.h"
#include "infinity3e_reg_isp1.h"
#include "infinity3e_reg_isp0.h"
#include "hal_kernel_isp.h"
#include "drv_ms_isp_general.h"
#include "MsTypes.h"

typedef enum
{
    eDBG_BOUNDARY_CHECK = 1,
    eDBG_LSC = 2,
    eDBG_AEAWB_GAIN = 4,
    eDBG_DEFPIX = 8,
    eDBG_GREENEQ = 16,
    eDBG_DENOISE = 32,
    eDBG_CFAI = 64,
    eDBG_GAMMA = 128,
    eDBG_CCM = 256,
    eDBG_EDGE = 512,
    eDBG_AE_STATISTICS = 1024,
    eDBG_AWB_STATISTICS = 2048,
    eDBG_AF_STATISTICS = 4096,
    eDBG_MOT_STATISTICS = 8192,
    eDBG_EIS_STATISTICS = 16384,
    eDBG_DMA = 32768,
    eDBG_MIU = 65536,
    eDBG_ALL = 0xffffffff,
} ISP_DBG_LEVEL;

typedef struct
{
    u16 u2HistR[40];
    u16 u2HistG[40];
    u16 u2HistB[40];
} ISP_AE_HIST0;

typedef struct
{
    u16 u2HistY[128];
} ISP_AE_HISTX;

typedef struct
{
    u16 Rgbir_stats[256];
} ISP_RGBIR_STATS;

typedef struct
{
    u8 uAvgR;
    u8 uAvgG;
    u8 uAvgB;
    u8 uAvgY;
} ISP_AE_AVGS;

typedef struct
{
    ISP_AE_HIST0 Hist0;
    ISP_AE_HISTX Hist1;
    ISP_AE_HISTX Hist2;
    ISP_RGBIR_STATS HistIR;
    ISP_AE_AVGS Avgs[10240];
} ISP_AE_STATIS;

typedef struct
{
    u8 uAvgR;
    u8 uAvgG;
    u8 uAvgB;
} ISP_AWB_AVGS;

typedef struct
{
    ISP_AWB_AVGS Avgs[128];
} ISP_AWB_ROW_STATIS;

typedef struct
{
    ISP_AWB_ROW_STATIS uRow[90];
} ISP_AWB_STATIS;

typedef enum
{
    CLK_POL_POS = 0,
    CLK_POL_NEG = 1,
} CLK_POL;

typedef enum
{
    AF_MODE_CONT = 0,
    AF_MODE_ONCE = 1,
} ISP_AF_STATS_MODE;

typedef struct
{
    int x_start;
    int y_start;
    int x_end;
    int y_end;
} ISP_AF_WIN;

typedef struct
{
    u32 high_iir[10];
    unsigned int : 32;
    unsigned int : 32;
    u32 low_iir[10];
    unsigned int : 32;
    unsigned int : 32;
    u32 luma_iir[10];
    unsigned int : 32;
    unsigned int : 32;
    u32 sobelv[10];
    unsigned int : 32;
    unsigned int : 32;
    u32 sobelh[10];
    unsigned int : 32;
    unsigned int : 32;
} ISP_AF_STATS;

typedef struct
{
    u16 iir1_a0;
    u16 iir1_a1;
    u16 iir1_a2;
    u16 iir1_b1;
    u16 iir1_b2;
    u16 iir1_1st_low_clip;
    u16 iir1_1st_high_clip;
    u16 iir1_2nd_low_clip;
    u16 iir1_2nd_high_clip;
    u16 iir2_a0;
    u16 iir2_a1;
    u16 iir2_a2;
    u16 iir2_b1;
    u16 iir2_b2;
    u16 iir2_1st_low_clip;
    u16 iir2_1st_high_clip;
    u16 iir2_2nd_low_clip;
    u16 iir2_2nd_high_clip;
} ISP_AF_FILTER_ATTR;

typedef struct
{
    u8 mot_block[28224];
} ISP_MOT_STATS;

typedef struct
{
    u16 burst_cnt;
    u16 thrd;
} ISP_MOT_ATTR;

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
    u8 rgbir_format;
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

typedef struct
{
    u16 u2BlkVaild_x;
    u16 u2BlkVaild_y;
    u16 u2BlkNum_x;
    u16 u2BlkNum_y;
} ISP_AWB_WIN;

typedef enum
{
    AWB_SOURCE_BEFORE_DNR_WITH_LSC = 1,
    AWB_SOURCE_BEFORE_DNR_WITH_ALSC = 2,
    AWB_SOURCE_BEFORE_DNR_WITH_LSC_ALSC = 3,
    AWB_SOURCE_AFTER_DNR_WITH_LSC_ALSC = 8,
} ISP_AWB_SOURCE_SELECTION;

typedef enum
{
    AEAWB_MODE_CONT = 0,
    AEAWB_MODE_ONCE = 1,
} ISP_AEAWB_STATS_MODE;

typedef struct
{
    bool bEnable;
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

typedef struct
{
    u16 eis_en;
    u16 eis_data_fmt;
    u16 eis_sblock_blk;
    u16 eis_dummy;
    u16 eis_x_st;
    u16 eis_y_st;
    u16 eis_sblock_width;
    u16 eis_sblock_height;
} EIS_CFG;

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
    IQ_GAMMA = 21,
    IQ_ALSC = 22,
    IQ_MOTION = 23,
    IQ_ROTATE = 24,
    IQ_END = 25,
} ISP_IQ_BLK;

typedef enum
{
    FRAME_WHOLE = 0,
    FRAME_1_4 = 1,
    FRAME_1_16 = 2,
    FRAME_1_64 = 3,
    FRAME_1_256 = 4,
    FRAMETBL_END = 5,
} ISP_AWBDSP_Mode;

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

typedef struct
{
    bool dnr_en;
    bool dnr_lum_en;
    bool dnr_lum_sh;
    bool dnr_filter_en;
    u8 dnr_filter_mode;
    u8 dnr_filter_div0;
    u8 dnr_filter_div1;
    u8 dnr_lum_table[8];
    bool dnr_table_sel;
    bool dnr_nondither_method;
    bool dnr_nondither_method_mode;
    u8 round_mode;
    u8 sticky_solver_th;
    bool sticky_solver_en;
    u8 dnr_tabley[16];
    u8 dnr_ofrm_sel;
    bool spike_nr_en;
    u8 spike_nr_coef;
    u8 p_thrd;
    u8 p_thrd_1;
    u8 p_thrd_2;
    u8 p_thrd_3;
    u8 d_11_21_step;
    u8 d_31_step;
    u8 yp_22_step;
    bool snr_en;
    u8 snr_std_low_thrd;
    u8 snr_strength_gain;
    u8 snr_alpha_step;
    u8 snr_table[16];
    u8 r_snr_std_low_thrd;
    u8 r_snr_strength_gain;
    u8 r_snr_alpha_step;
    u8 r_snr_table[16];
    u8 b_snr_std_low_thrd;
    u8 b_snr_strength_gain;
    u8 b_snr_alpha_step;
    u8 b_snr_table[16];
    bool snr_nm_filter_en;
    u8 snr_nm_gain;
    u8 snr_nm_max_thrd;
    u8 snr_nm_min_thrd;
    u8 r_snr_nm_gain;
    u8 r_snr_nm_max_thrd;
    u8 r_snr_nm_min_thrd;
    u8 b_snr_nm_gain;
    u8 b_snr_nm_max_thrd;
    u8 b_snr_nm_min_thrd;
} IQ_DENOISE_CFG;

typedef struct
{
    bool bEnable;
    u8 uAbsShift;
    u8 uTh;
    u8 uThStat;
    u16 u2MaxCnt;
    u8 uMaxGroup;
} IQ_CSTK_CFG;

typedef struct
{
    u32 cfai_en : 1;
    u32 cfai_bypass : 1;
    u32 cfai_dnr_gavg_ref_en : 1;
    u32 cfai_dnr_en : 1;
    u32 rb_ratio : 3;
    u32 g_ratio : 3;
    u32 dvh_slope : 4;
    u32 dvh_thd : 4;
    u32 cpx_slope : 4;
    u32 cpx_thd : 8;
    u32 nb_slope_m : 4;
    u32 nb_slope_s : 4;
} __attribute__((packed, aligned(4))) ISP_CFAI_PARAM;

typedef struct
{
    u32 cfai_en;
    u32 cfai_bypass;
    u32 dvh_slope;
    u32 dvh_thd;
    u32 cpx_slope;
    u32 cpx_thd;
    u32 nb_slope_m;
    u32 nb_slope_s;
} IQ_CFAI_CFG;

typedef struct
{
    u32 cfai_dnr_en;
    u32 cfai_dnr_gavg_ref_en;
    u32 rb_ratio;
    u32 g_ratio;
} IQ_CFAI_NR_CFG;

typedef struct
{
    bool bEnable;
    u16 u2MotionThd;
} ISP_MOTION_CFG;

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
    SIF_BUS_PARL = 0,
    SIF_BUS_MIPI = 1,
} SIF_BUS;

typedef enum
{
    ISP_WMUX_SIF = 0,
    ISP_WMUX_ISP = 1,
    ISP_WMUX_ISPDS = 2,
    ISP_WMUX_ISPSWAPYC = 3,
    ISP_WMUX_VDOS = 4,
} ISP_WMUX;

typedef enum
{
    SEN_DATATYPE_YUV = 0,
    SEN_DATATYPE_BAYER = 1,
    SEN_DATATYPE_JPEG = 2,
} SEN_DATATYPE;

typedef enum
{
    SEN_NO_SHIFT = 0,
    SEN_SHIFT_2BIT = 1,
    SEN_SHIFT_4BIT = 2,
    SEN_SHIFT_6BIT = 3,
} SEN_LEFT_SHIFT;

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

typedef enum
{
    SEN_VSYNC_DLY_VF = 0,
    SEN_VSYNC_DLY_VR2 = 1,
    SEN_VSYNC_DLY_VR1 = 2,
    SEN_VSYNC_DLY_VR = 3,
} SEN_VSYNC_DLY;

typedef enum
{
    SEN_HSYNC_DLY_HR = 0,
    SEN_HSYNC_DLY_HF = 1,
} SEN_HSYNC_DLY;

typedef struct
{
    int x_start;
    int y_start;
    int width;
    int height;
} ISP_CROP_WIN;

typedef enum
{
    eCCM_RGB = 0,
    eCCM_YUV = 1,
} ISP_CCM_IP;

typedef struct
{
    ISP_CCM_IP eID;
    bool bEnable;
    bool bDitherEnable;
    s16 i2CCM[9];
    bool by_sub_16_en;
    bool br_sub_16_en;
    bool bb_sub_16_en;
    bool by_add_16_post_en;
    bool br_add_16_post_en;
    bool bb_add_16_post_en;
    bool bcb_add_128_post_en;
    bool bcr_add_128_post_en;
    u32 urran;
    u32 ugran;
    u32 ubran;
} ISP_CCM_CFG;

typedef enum
{
    eGAMMA_RAW_LC = 0,
    eGAMMA_RGB_LC = 1,
    eGAMMA_CCM = 2,
} ISP_GAMMA_IP;

typedef struct
{
    ISP_GAMMA_IP eID;
    bool bEnable;
    bool bLimitMax;
    u32 u4BoundMax;
    bool bDither;
} ISP_GAMMA_CFG;

typedef enum
{
    eMLOAD_ID_ALSC_R_TBL = 0,
    eMLOAD_ID_ALSC_G_TBL = 1,
    eMLOAD_ID_ALSC_B_TBL = 2,
    eMLOAD_ID_LN_GMA12TO10_R = 3,
    eMLOAD_ID_LN_GMA12TO10_G = 4,
    eMLOAD_ID_LN_GMA12TO10_B = 5,
    eMLOAD_ID_DP_TBL = 6,
    eMLOAD_ID_LN_GMA10TO10_R = 10,
    eMLOAD_ID_LN_GMA10TO10_G = 11,
    eMLOAD_ID_LN_GMA10TO10_B = 12,
    eMLOAD_ID_FPN_OFFSET = 14,
    eMLOAD_ID_NUM = 15,
} ISP_MLOAD_ID;

typedef struct
{
    ISP_MLOAD_ID uID;
    u32 u4SrcPhyAddr;
    u32 u4LengthIn2Bytes;
    u32 u4DstAddrOffset;
} ISP_MLOAD;

typedef struct
{
    unsigned int total_size;
    void *base;
    void *ae;
    void *awb;
    void *af;
    void *mot;
    void *histo;
    void *rgbir;
} ISP_KERNEL_MEM;

typedef enum
{
    PITCH_16BITS = 0,
    PITCH_12BITS = 1,
    PITCH_10BITS = 2,
    PITCH_8BITS = 3,
} DATA_PITCH;

typedef struct
{
    DATA_PITCH pitch;
    unsigned int addr;
    ISP_CROP_WIN crop_win;
    int auto_mode;
    union
    {
        ISP_RMUX rmux;
        ISP_WMUX wmux;
    } mux;
} DMA_CFG;

typedef struct
{
    isp0_cfg_t isp0_cfg;
    isp1_cfg_t isp1_cfg;
    isp3_stats_t stats_alsc_dnr_cfg;
    isp4_miu_mload_t miu;
    isp5_af_cfg_t af_cfg;
    isp6_dma_cfg_t dma_cfg;
    isp7_i2c_cfg_t i2c_cfg;
} isp_regs_t;

struct __isp_handle_t
{
    int version;
    isp_regs_t suspend_regs;
    volatile infinity3e_reg_isp0 *isp0_cfg;
    volatile infinity3e_reg_isp1 *isp1_cfg;
    volatile infinity3e_reg_isp2 *isp2_cfg;
    volatile infinity3e_reg_isp3 *isp3_cfg;
    volatile infinity3e_reg_isp3 *stats_alsc_dnr_cfg;
    volatile infinity3e_reg_isp4 *miu;
    volatile infinity3e_reg_isp4 *isp4_cfg;
    volatile infinity3e_reg_isp5 *isp5_cfg;
    volatile infinity3e_reg_isp6 *isp6_cfg;
    volatile isp6_dma_cfg_t *dma_cfg;
    volatile infinity3e_reg_isp7 *isp7_cfg;
    volatile isp7_i2c_cfg_t *i2c_cfg;
    volatile isp7_pgen_cfg_t *pgen_cfg;
    volatile infinity3e_reg_isp8 *isp8_cfg;
    volatile infinity3e_reg_isp9 *isp9_cfg;
    ISP_CROP_WIN ImgRect;
    ISP_AWB_WIN AwbWin;
    ISP_DBG_LEVEL eDbgLevel;
    int isp_dev;
    int sensor_bit;
};

typedef struct __isp_handle_t isp_handle_t;
int isp_probe(void *, volatile void *);
int isp_release(isp_handle_t *);
int ISP_AWB_SetWin(isp_handle_t *, ISP_CROP_WIN, ISP_AWB_WIN);
int ISP_AWB_SourceSelection(isp_handle_t *, volatile ISP_AWB_SOURCE_SELECTION);
int ISP_MloadReadTable(isp_handle_t *, ISP_MLOAD_ID, unsigned short *, unsigned int);
int ISP_MloadDone(isp_handle_t *);
int ISP_RDMAEnable(isp_handle_t *, bool);
int ISP_RDMAisEnable(isp_handle_t *);
int ISP_RDMAAuto(isp_handle_t *, bool);
int ISP_RDMASwTrig(isp_handle_t *);
int ISP_RDMABaseAddr(isp_handle_t *, unsigned int);
bool ISP_RDMAisBusy(isp_handle_t *);
int ISP_RDMAReset(isp_handle_t *);
int ISP_WDMAEnable(isp_handle_t *, bool);
int ISP_WDMAisEnable(isp_handle_t *);
int ISP_WDMAAuto(isp_handle_t *, bool);
int ISP_WDMASwTrig(isp_handle_t *);
int ISP_WDMASetHighPri(isp_handle_t *, bool);
int ISP_WDMAReqThd(isp_handle_t *, int);
int ISP_WDMAReqHighPriThd(isp_handle_t *, int);
int ISP_WDMAReqBustNum(isp_handle_t *, int);
int ISP_WDMABaseAddr(isp_handle_t *, unsigned int);
bool ISP_WDMAisBusy(isp_handle_t *);
int ISP_RDMASetPitch(isp_handle_t *, DATA_PITCH);
int ISP_WDMASetPitch(isp_handle_t *, DATA_PITCH);
int ISP_WDMAReset(isp_handle_t *);
int ISP_SetCCMCfg(isp_handle_t *, ISP_CCM_CFG);
int ISP_GetCCMCfg(isp_handle_t *, ISP_CCM_CFG *);
int ISP_GammaCfg(isp_handle_t *, ISP_GAMMA_CFG);
int ISP_EdgeEnable(isp_handle_t *, bool);
int ISP_SetISPCrop(isp_handle_t *, ISP_CROP_WIN);
int ISP_GetISPCrop(isp_handle_t *, ISP_CROP_WIN *);
int ISP_SetWDMACrop(isp_handle_t *, ISP_CROP_WIN);
int ISP_GetWDMACrop(isp_handle_t *, ISP_CROP_WIN *);
int ISP_ISPMasterEnable(isp_handle_t *, bool);
int ISP_SenClkPol(isp_handle_t *, CLK_POL);
int ISP_SenPCLKDelay(isp_handle_t *, int);
int ISP_SenHsyncPol(isp_handle_t *, CLK_POL);
int ISP_SenVsyncPol(isp_handle_t *, CLK_POL);
int ISP_GetSenHsyncPol(isp_handle_t *, CLK_POL *);
int ISP_GetSenVsyncPol(isp_handle_t *, CLK_POL *);
int ISP_SenDataType(isp_handle_t *, SEN_DATATYPE);
int ISP_GetSenDataType(isp_handle_t *, SEN_DATATYPE *);
int ISP_SenDataPrecision(isp_handle_t *, ISP_DATAPRECISION);
int ISP_GetSenDataPrecision(isp_handle_t *, ISP_DATAPRECISION *);
int ISP_SenLeftShift(isp_handle_t *, SEN_LEFT_SHIFT);
int ISP_SenFmtConv(isp_handle_t *, SEN_FMT_CONV_MODE);
int ISP_SenBayerFmt(isp_handle_t *, SEN_BAYER);
int ISP_SenRGBIRFmt(isp_handle_t *, SEN_RGBIR);
int ISP_SenYCOrder(isp_handle_t *, SEN_YC_ORDER);
int ISP_SenVsyncDly(isp_handle_t *, SEN_VSYNC_DLY);
int ISP_SenHsyncDly(isp_handle_t *, SEN_HSYNC_DLY);
int ISP_RMUXSrc(isp_handle_t *, ISP_RMUX);
int ISP_WMUXSrc(isp_handle_t *, ISP_WMUX);
int ISP_SensorBus(isp_handle_t *, SIF_BUS);
int ISP_GetSensorBus(isp_handle_t *, SIF_BUS *);
int ISP_HsyncPipeDelayYCmode(isp_handle_t *, int);
int ISP_ICPASync(isp_handle_t *, bool);
int ISP_IQ_Init_Cfg(isp_handle_t *);
int ISP_IQ_DECOMP_Cfg(isp_handle_t *, IQ_DECOMP_CFG);
int ISP_IQ_HDR16to12_Cfg(isp_handle_t *, IQ_HDR16to12_CFG);
int ISP_IQ_FPN_Cfg(isp_handle_t *, IQ_FPN_CFG);
int ISP_IQ_SDC_Cfg(isp_handle_t *, IQ_SDC_CFG);
int ISP_IQ_DPC_Cfg(isp_handle_t *, IQ_DPC_CFG);
int ISP_IQ_GE_Cfg(isp_handle_t *, IQ_GE_CFG);
int ISP_IQ_ANTICT_Cfg(isp_handle_t *, IQ_ANTICT_CFG);
int ISP_IQ_RGBIR_Cfg(isp_handle_t *, IQ_RGBIR_CFG);
int ISP_IQ_OBC_Cfg(isp_handle_t *, IQ_OBC_CFG);
int ISP_IQ_GAMA_C2A_ISP_Cfg(isp_handle_t *, IQ_GAMA_C2A_ISP_CFG);
int ISP_IQ_LSC_Cfg(isp_handle_t *, IQ_LSC_CFG);
int ISP_IQ_ALSC_Cfg(isp_handle_t *, IQ_ALSC_CFG);
int ISP_IQ_BDNR_Cfg(isp_handle_t *, IQ_BDNR_CFG);
int ISP_IQ_SpikeNR_Cfg(isp_handle_t *, IQ_SpikeNR_CFG);
int ISP_IQ_BSNR_Cfg(isp_handle_t *, IQ_BSNR_CFG);
int ISP_IQ_NM_Cfg(isp_handle_t *, IQ_NM_CFG);
int ISP_IQ_DM_Cfg(isp_handle_t *, IQ_DM_CFG);
int ISP_IQ_PostDN_Cfg(isp_handle_t *, IQ_PostDN_CFG);
int ISP_IQ_FalseColor_Cfg(isp_handle_t *, IQ_FalseColor_CFG);
int ISP_IQ_GAMA_A2A_ISP_Cfg(isp_handle_t *, IQ_GAMA_A2A_ISP_CFG);
int ISP_IQ_CsTk_Cfg(isp_handle_t *, IQ_CSTK_CFG);
int ISP_IQ_WBG_Cfg(isp_handle_t *, IQ_WBG_CFG);
int ISP_IQ_DN_Spike_Cfg(isp_handle_t *, IQ_DENOISE_CFG);
int ISP_IQ_DN_BSNR_Cfg(isp_handle_t *, IQ_DENOISE_CFG);
int ISP_IQ_DN_NM_Cfg(isp_handle_t *, IQ_DENOISE_CFG);
int ISP_IQ_DN_DNR_Cfg(isp_handle_t *, IQ_DENOISE_CFG);
int ISP_IQ_CFAI_Cfg(isp_handle_t *, IQ_CFAI_CFG);
int ISP_IQ_CFAI_NR_Cfg(isp_handle_t *, IQ_CFAI_NR_CFG);
int ISP_TransposeCfg(isp_handle_t *, bool);
int ISP_IQEnable(isp_handle_t *, ISP_IQ_BLK, u8);
int ISP_GetIQEnable(isp_handle_t *, ISP_IQ_BLK);
int ISP_ClearAEAWBStats(isp_handle_t *);
int ISP_EnableISP(isp_handle_t *, bool);
int ISP_BypassISP(isp_handle_t *, bool);
int ISP_EnableSensor(isp_handle_t *, bool);
int ISP_SWReset(isp_handle_t *, bool);
int ISP_SensorSWReset(isp_handle_t *, bool);
int ISP_SensorPowerDown(isp_handle_t *, bool);
int ISP_SensorEnableMCLK(isp_handle_t *, bool);
int ISP_EnableDblBuf(isp_handle_t *, bool);
int ISP_TriggerDblBuf(isp_handle_t *);
int ISP_3DSensorReset(isp_handle_t *, int, bool);
int ISP_3DSensorPowerOff(isp_handle_t *, int, bool);
int ISP_InputEnable(isp_handle_t *, bool);
int ISP_EIS_Enable(isp_handle_t *, bool);
int ISP_EIS_GetStatus(isp_handle_t *, bool *);
int ISP_EIS_Config(isp_handle_t *, EIS_CFG);
int ISP_AE_SetIntBlockRowNum(isp_handle_t *, volatile u32);
int ISP_AE_SetDgain(isp_handle_t *, int, int);
int ISP_AEAWB_StatsEnable(isp_handle_t *, bool);
int ISP_AEAWB_StatsMode(isp_handle_t *, ISP_AEAWB_STATS_MODE);
int ISP_AE_SetWin(isp_handle_t *, ISP_AEAWB_WIN);
int ISP_AE_GetWin(isp_handle_t *, ISP_AEAWB_WIN *);
int ISP_AF_StatsEnable(isp_handle_t *, bool);
int ISP_AF_SetStatsMode(isp_handle_t *, ISP_AF_STATS_MODE);
int ISP_AF_GetNumWins(isp_handle_t *, volatile int *);
int ISP_AF_SetWins(isp_handle_t *, ISP_AF_WIN, int);
int ISP_AF_GetWins(isp_handle_t *, volatile ISP_AF_WIN *, int);
int ISP_AF_SetFilterAttr(isp_handle_t *, volatile ISP_AF_FILTER_ATTR);
int ISP_AF_GetFilterAttr(isp_handle_t *, volatile ISP_AF_FILTER_ATTR *);
int ISP_MOT_StatsEnable(isp_handle_t *, bool);
int ISP_MOT_SetAttr(isp_handle_t *, ISP_MOT_ATTR);
int ISP_HISTO_StatsEnable(isp_handle_t *, bool, int);
int ISP_HISTO_SetWins(isp_handle_t *, const ISP_HISTO_WIN *, int);
int ISP_HISTO_GetWins(isp_handle_t *, volatile ISP_HISTO_WIN *, int);
int ISP_HISTO_SetAttr(isp_handle_t *, const ISP_HISTO_ATTR *);
int ISP_RGBIR_StatsEnable(isp_handle_t *, bool);
int ISP_RGBIR_SetWins(isp_handle_t *, ISP_RGBIR_WIN *);
int ISP_RGBIR_GetWins(isp_handle_t *, ISP_RGBIR_WIN *);
int ISP_RGBIR_SetAttr(isp_handle_t *, ISP_RGBIR_ATTR *);
int ISP_ISPDP_GatedClk(isp_handle_t *, bool);
int ISP_Raw_GatedClk(isp_handle_t *, bool);
int ISP_Kernel_GatedClk(isp_handle_t *, bool);
int ISP_LatchMode(isp_handle_t *, bool);
int ISP_DPRstEveryVsync(isp_handle_t *, bool);
int ISP_DisableRawDNClk(isp_handle_t *, bool);
int ISP_DisableISPDPClk(isp_handle_t *, bool);
int ISP_EnableRawDNWDMAClk(isp_handle_t *, bool);
int ISP_GetSenLineCnt(isp_handle_t *, int *);
int ISP_isISPBusy(isp_handle_t *);
int ISP_isFIFOFull(isp_handle_t *);
int ISP_SetIspOutputLineCountInt(isp_handle_t *, u32);
typedef enum
{
    INPUT_PIXEL_COUNT = 12,
    INPUT_LIINE_COUNT = 13,
    OUTPUT_LINE_COUNT = 15,
} ISP_DBG_SEL;

void ISP_SelDbgOut(isp_handle_t *, ISP_DBG_SEL);
int ISP_Suspend(isp_handle_t *);
int ISP_Resume(isp_handle_t *);

#endif
