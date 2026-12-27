#ifndef _HAL_ISP_IP_H_
#define _HAL_ISP_IP_H_

typedef struct HAL_ISP_DscCfg_s HAL_ISP_DscCfg_t;
typedef struct HAL_ISP_DscRangeCfg_s HAL_ISP_DscRangeCfg_t;
typedef struct ISP_CmdqIf_t ISP_CmdqIf_t;

#include "cam_os_wrapper.h"
#include "hal_reg_isp.h"
#include "isp_sys_common.h"

typedef enum
{
    E_ISP_DSC_RET_CASE_WIDTH = 0,
    E_ISP_DSC_RET_CASE_SENSOR_VSIZE = 1,
    E_ISP_DSC_RET_CASE_BITS_PERPIXEL = 2,
    E_ISP_DSC_RET_CASE_CHUNK_SIZE = 3,
} ISP_DscRet_e;

typedef enum
{
    E_ISP_CMDQ_OP_TYPE_MASK = 0,
    E_ISP_CMDQ_OP_TYPE_CLEAR = 1,
    E_ISP_CMDQ_OP_TYPE_FORCE = 2,
    E_ISP_CMDQ_OP_TYPE_POLL = 3,
} ISP_CmdqOpType_e;

typedef struct
{
    volatile hal_reg_isp_sgwgrp *sgwgrp;
    volatile hal_reg_isp_sgwdma *sgwdma[4];
    volatile hal_reg_isp_dmaw *top;
    volatile hal_reg_isp_dmaw *dmaw[4];
} ISP_RegUdmawConfig_t;

typedef struct
{
    volatile hal_reg_isp_sgrgrp *sgrgrp;
    volatile hal_reg_isp_sgrdma *sgrdma[4];
    volatile hal_reg_isp_dmar *top;
    volatile hal_reg_isp_dmar *dmar[4];
} ISP_RegUdmarConfig_t;

typedef struct
{
    volatile ISP_RegUdmawConfig_t wdma;
    volatile hal_reg_isp_wdma420 *wdma420;
} ISP_RegDma420Config_t;

typedef struct
{
    volatile hal_reg_isp_dsc_enc0 *enc0_cfg;
    volatile hal_reg_isp_dsc_enc1 *enc1_cfg;
    volatile hal_reg_isp_dsc_dec0 *dec0_cfg;
    volatile hal_reg_isp_dsc_dec1 *dec1_cfg;
} ISP_RegDscConfig_t;

typedef struct
{
    int event;
    void *mask;
    void *force;
    void *clear;
    void *status;
    u16 bit;
    u16 triggerBusId;
} ISP_CmdqIrq_t;

typedef struct
{
    u32 dev;
    ISP_CmdqIf_t *pHalRegCmdq;
    void *irqHnd;
    int cmdqNum;
    ISP_CmdqIrq_t *cmdqIrq;
    volatile hal_reg_isp0 *isp0_cfg;
    volatile hal_reg_isp1 *isp1_cfg;
    volatile hal_reg_isp2 *isp2_cfg;
    volatile hal_reg_isp_ai *isp_ai_cfg;
    volatile hal_reg_isp_ai_ring *isp_ai_ring_cfg;
    volatile hal_reg_isp_vif *isp_vif_cfg[2];
    volatile hal_reg_isp_xvr *isp_xvr_cfg;
    volatile hal_reg_isp_mload *isp_mload_cfg[4];
    volatile hal_reg_isp_xvr2 *isp_xvr2_cfg;
    volatile hal_reg_isp_rot *isp_rot_cfg;
    volatile hal_reg_isp_decomp *isp_decomp_cfg;
    volatile hal_reg_isp_decomp1 *isp_decomp1_cfg;
    volatile hal_reg_isp_gain0 *isp_gain0_cfg;
    volatile hal_reg_isp_gain1 *isp_gain1_cfg;
    volatile hal_reg_isp_fpn *isp_fpn_cfg;
    volatile hal_reg_isp_dobc *isp_dobc0_cfg;
    volatile hal_reg_isp_dpc *isp_dpc_cfg;
    volatile hal_reg_isp_ct_spk *isp_ct_spk_cfg;
    volatile hal_reg_isp_lsc *isp_lsc_cfg;
    volatile hal_reg_isp_af *isp_af_cfg;
    volatile hal_reg_isp_sta *isp_sta_cfg;
    volatile hal_reg_isp_af1 *isp_af1_cfg;
    volatile hal_reg_isp_alsc *isp_alsc_cfg;
    volatile hal_reg_isp_hdr *isp_hdr_cfg;
    volatile hal_reg_isp_hdr1 *isp_hdr1_cfg;
    volatile hal_reg_isp_log *isp_log_cfg;
    volatile hal_reg_isp_wdr0 *isp_wdr0_cfg;
    volatile hal_reg_isp_wdr1 *isp_wdr1_cfg;
    volatile hal_reg_isp_wdr2 *isp_wdr2_cfg;
    volatile hal_reg_isp_ci *isp_ci_cfg;
    volatile hal_reg_isp_aibnr0 *isp_aibnr0_cfg;
    volatile hal_reg_isp_aibnr1 *isp_aibnr1_cfg;
    volatile hal_reg_isp_dnr00 *isp_dnr00_cfg;
    volatile hal_reg_isp_dnr01 *isp_dnr01_cfg;
    volatile hal_reg_isp_dnr02 *isp_dnr02_cfg;
    volatile hal_reg_isp_dnr03 *isp_dnr03_cfg;
    volatile hal_reg_isp_dnr07 *isp_dnr07_cfg;
    volatile ISP_RegUdmawConfig_t isp_dnr_wdma_cfg;
    volatile ISP_RegUdmarConfig_t isp_dnr_rdma_cfg;
    volatile hal_reg_isp_mlnr0 *isp_mlnr0_cfg;
    volatile hal_reg_isp_mlnr1 *isp_mlnr1_cfg;
    volatile hal_reg_isp_yee0 *isp_yee0_cfg;
    volatile hal_reg_isp_yee1 *isp_yee1_cfg;
    volatile hal_reg_isp_yee2 *isp_yee2_cfg;
    volatile hal_reg_isp_pxl0 *isp_pxl0_cfg;
    volatile hal_reg_isp_pxl1 *isp_pxl1_cfg;
    volatile hal_reg_isp_shp0 *isp_shp0_cfg;
    volatile hal_reg_isp_pxl2 *isp_pxl2_cfg;
    volatile hal_reg_isp_ee *isp_ee_cfg;
    volatile hal_reg_isp_xnr *isp_xnr_cfg;
    volatile hal_reg_isp_yuv0 *isp_yuv0_cfg;
    volatile hal_reg_isp_yee10 *isp_yee10_cfg;
    volatile hal_reg_isp_yee11 *isp_yee11_cfg;
    volatile hal_reg_isp_yee12 *isp_yee12_cfg;
    volatile hal_reg_isp_tnr_log *isp_tnr_log_cfg;
    volatile hal_reg_isp_dobc1 *isp_dobc1_cfg;
    volatile hal_reg_isp_patgen *isp_patgen_cfg[5];
    volatile ISP_RegDma420Config_t isp_dma420_cfg;
    volatile ISP_RegUdmawConfig_t isp_wdma_cfg[1];
    volatile hal_reg_isp_fbcd *isp_fbcd_cfg[1];
    volatile hal_reg_isp_sgwdma *isp_sta_sgwdma_cfg;
    volatile hal_reg_isp_dmaw *isp_sta_dmaw_cfg;
    volatile ISP_RegUdmawConfig_t isp_ai_wdma_cfg;
    volatile ISP_RegUdmarConfig_t isp_ai_rdma_cfg;
    volatile ISP_RegUdmarConfig_t isp_rdma_cfg[1];
    volatile ISP_RegDscConfig_t isp_dsc_cfg[2];
    volatile ISP_RegUdmawConfig_t isp_wdr_wdma_cfg;
    volatile ISP_RegUdmarConfig_t isp_wdr_rdma_cfg;
    volatile hal_reg_isp_tnr *isp_tnr_cfg;
    volatile ISP_RegUdmawConfig_t isp_tnr_wdma_cfg;
    volatile ISP_RegUdmarConfig_t isp_tnr_rdma_cfg;
    volatile hal_reg_isp_ldc *isp_ldc_cfg;
    volatile hal_reg_isp_vif_sta *isp_vif_sta_cfg;
    volatile hal_reg_isp_vif_lsc0 *isp_vif_lsc_cfg;
    volatile hal_reg_isp_vif_gain *isp_vif_gain_cfg;
    volatile hal_reg_isp_vif_ai0 *isp_vif_ai0_cfg;
    volatile hal_reg_isp_vif_ai1 *isp_vif_ai1_cfg;
    volatile hal_reg_isp_vif_af0 *isp_vif_af0_cfg;
    volatile hal_reg_isp_vif_af1 *isp_vif_af1_cfg;
} ISP_HalHandle_t;

typedef enum
{
    E_ISP_AE_SOURCE_FROM_P0_OBC_BF_HDR = 2,
    E_ISP_AE_SOURCE_FROM_P0_WBG_BF_HDR = 3,
    E_ISP_AE_SOURCE_FROM_P0_ALSC_AF_HDR = 4,
    E_ISP_AE_SOURCE_FROM_P0_WBG_AF_HDR = 5,
    E_ISP_AE_SOURCE_FROM_P1_OBC_BF_HDR = 6,
    E_ISP_AE_SOURCE_FROM_P1_WBG_BF_HDR = 7,
    E_ISP_AE_SOURCE_FROM_OBC_VIF = 10,
    E_ISP_AE_SOURCE_FROM_WBG_VIF = 11,
    E_ISP_AE_SOURCE_FROM_ALSC_VIF = 12,
    E_ISP_AE_SOURCE_FROM_OGO_VIF = 13,
    E_ISP_AE_SOURCE_FROM_AEWBG_VIF = 14,
} ISP_AeSourceSelect_e;

typedef enum
{
    E_ISP_HISTO_SOURCE_FROM_P0_DECOMP_BF_HDR = 0,
    E_ISP_HISTO_SOURCE_FROM_P0_HSY_AF_HDR = 1,
    E_ISP_HISTO_SOURCE_FROM_P0_OBC_BF_HDR = 2,
    E_ISP_HISTO_SOURCE_FROM_P0_WBG_BF_HDR = 3,
    E_ISP_HISTO_SOURCE_FROM_P0_ALSC_AF_HDR = 4,
    E_ISP_HISTO_SOURCE_FROM_P0_WBG_AF_HDR = 5,
    E_ISP_HISTO_SOURCE_FROM_P1_OBC_BF_HDR = 6,
    E_ISP_HISTO_SOURCE_FROM_P1_WBG_BF_HDR = 7,
    E_ISP_HISTO_SOURCE_FROM_P1_DECOMP_BF_HDR = 8,
    E_ISP_HISTO_SOURCE_FROM_P0_CT_AF_HDR = 9,
    E_ISP_HISTO_SOURCE_FROM_OBC_VIF = 10,
    E_ISP_HISTO_SOURCE_FROM_WBG_VIF = 11,
    E_ISP_HISTO_SOURCE_FROM_ALSC_VIF = 12,
} ISP_HistoSourceSelect_e;

typedef enum
{
    E_ISP_AWB_SOURCE_P0_OBC_BF_HDR = 2,
    E_ISP_AWB_SOURCE_P0_ALSC_AF_HDR = 4,
    E_ISP_AWB_SOURCE_P1_OBC_BF_HDR = 6,
    E_ISP_AWB_SOURCE_VIF_OBC = 10,
    E_ISP_AWB_SOURCE_VIF_WBG = 11,
    E_ISP_AWB_SOURCE_VIF_ALSC = 12,
} ISP_AwbSourceSelect_e;

typedef enum
{
    E_ISP_AF_SOURCE_BF_3DNR = 0,
    E_ISP_AF_SOURCE_INSIDE_CI = 1,
    E_ISP_AF_SOURCE_FROM_P0_OBC_BF_HDR = 2,
    E_ISP_AF_SOURCE_FROM_P0_ALSC_AF_HDR = 4,
    E_ISP_AF_SOURCE_FROM_P1_OBC_BF_HDR = 6,
    E_ISP_AF_SOURCE_AFTER_VIF_OGO = 13,
    E_ISP_AF_SOURCE_AFTER_VIF_AEG_WBG = 14,
} ISP_AfSourceSelect_e;

typedef struct
{
    char ae[46080] __attribute__((aligned(16)));
    struct
    {
        char awb[69120] __attribute__((aligned(16)));
    } __attribute__((aligned(16))) awb_array[2] __attribute__((aligned(1)));
    struct
    {
        char histo[512] __attribute__((aligned(16)));
    } __attribute__((aligned(16))) histo_arrray[2] __attribute__((aligned(1)));
    char histo1[512] __attribute__((aligned(16)));
    char af[7424] __attribute__((aligned(16)));
} __attribute__((aligned(16))) ISP_StaMemLayout_t;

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
} ISP_RgbirWin_t;

typedef struct
{
    ss_miu_addr_t bg1Read;
    ss_miu_addr_t bg1Write;
    ss_miu_addr_t ly2RgnRead;
    ss_miu_addr_t ly2RgnWrite;
    ss_miu_addr_t ly2TgnRead;
    ss_miu_addr_t ly2TgnWrite;
    ss_miu_addr_t ly3Read;
    ss_miu_addr_t ly3Write;
    ss_miu_addr_t originRead;
    ss_miu_addr_t originWrite;
    ss_miu_addr_t fmapRead;
    ss_miu_addr_t fmapWrite;
    ss_miu_addr_t motRead;
    ss_miu_addr_t motWrite;
} ISP_WdrDmaAddr_t;

typedef struct
{
    u8 bg1Count;
    u8 ly2TgnCount;
    u8 ly2RgnCount;
    u8 ly3Count;
    u8 oriCount;
    u8 fCount;
    u8 motCount;
    u8 sigmaCount;
    u32 bg1Size;
    u32 ly2TgnSize;
    u32 ly2RgnSize;
    u32 ly3Size;
    u32 oriSize;
    u32 fSize;
    u32 motSize;
    u32 sigmaSize;
    ss_miu_addr_t bg1Addr[3];
    ss_miu_addr_t ly2TgnAddr[2];
    ss_miu_addr_t ly2RgnAddr[2];
    ss_miu_addr_t ly3Addr[2];
    ss_miu_addr_t oriAddr[2];
    ss_miu_addr_t fAddr[3];
    ss_miu_addr_t motAddr[3];
    ss_miu_addr_t sigmaAddr[2];
} ISP_WdrBufferLayout_t;

typedef enum
{
    E_ISP_AI_BNR_BUF_TYPE_INPUT = 0,
    E_ISP_AI_BNR_BUF_TYPE_HDRMAP = 1,
    E_ISP_AI_BNR_BUF_TYPE_DENOISED = 2,
    E_ISP_AI_BNR_BUF_TYPE_IIR = 3,
    E_ISP_AI_BNR_BUF_TYPE_PARAM = 4,
    E_ISP_AI_BNR_BUF_TYPE_FOUT = 5,
    E_ISP_AI_BNR_BUF_TYPE_FUSED = 6,
    E_ISP_AI_BNR_BUF_TYPE_IPU1 = 5,
    E_ISP_AI_BNR_BUF_TYPE_IPU2 = 6,
    E_ISP_AI_BNR_BUF_TYPE_ROTHDR = 7,
    E_ISP_AI_BNR_BUF_TYPE_MAX = 8,
} ISP_AiBnrBufType_e;

struct HAL_ISP_DscRangeCfg_s
{
    int range_min_qp;
    int range_max_qp;
    int range_bpg_offset;
};

typedef struct HAL_ISP_DscRangeCfg_s HAL_ISP_DscRangeCfg_t;

struct HAL_ISP_DscCfg_s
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
    HAL_ISP_DscRangeCfg_t rc_range_parameters[15];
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

typedef struct HAL_ISP_DscCfg_s HAL_ISP_DscCfg_t;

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
} HAL_ISP_DscCmdArgs_t;

void HAL_ISP_InitDsc(u16 uWidth, u16 uHeight, u16 uBpp, u16 uIsYuv420, HAL_ISP_DscCmdArgs_t *ptDscCmdArgs, HAL_ISP_DscCfg_t *ptDscCodec);

int HAL_ISP_IntToTwosComplement(int in, int in_unsign, int in_bit, int out_bit);

u32 HAL_ISP_TnrCalReqNum(u32 dnrLevel, u32 width, u32 height);

#endif
