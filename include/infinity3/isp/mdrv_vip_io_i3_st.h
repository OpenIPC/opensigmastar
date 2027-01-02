#ifndef _MDRV_VIP_IO_I3_ST_H_
#define _MDRV_VIP_IO_I3_ST_H_

typedef enum
{
    EN_VIP_LCE_Y_AVE_5X11 = 0,
    EN_VIP_LCE_Y_AVE_5X7 = 16,
} __attribute__((__packed__)) EN_VIP_LCE_Y_AVE_SEL_TYPE;

typedef enum
{
    E_VIP_UVC_ADP_Y_INPUT_SEL_UVC_LOCATE = 0,
    E_VIP_UVC_ADP_Y_INPUT_SEL_RGB_Y_OUTPUT = 64,
    E_VIP_UVC_ADP_Y_INPUT_SEL_DLC_Y_INPUT = 128,
    E_VIP_UVC_ADP_Y_INPUT_SEL_RGB_Y_INPUT = 192,
} __attribute__((__packed__)) EN_VIP_UVC_ADP_Y_INPUT_SEL_TYPE;

typedef enum
{
    EN_VIP_LDCLCBANKMODE_64 = 0,
    EN_VIP_LDCLCBANKMODE_128 = 1,
} __attribute__((__packed__)) EN_VIP_LDCLCBANKMODE_TYPE;

typedef enum
{
    E_VIP_LDC_422_444_DUPLICATE = 1,
    E_VIP_LDC_422_444_QUARTER = 2,
    E_VIP_LDC_422_444_AVERAGE = 3,
} __attribute__((__packed__)) EN_VIP_LDC_422_444_TYPE;

typedef enum
{
    E_VIP_LDC_444_422_DROP = 0,
    E_VIP_LDC_444_422_AVERAGE = 4,
} __attribute__((__packed__)) EN_VIP_LDC_444_422_TYPE;

typedef enum
{
    E_VIP_NLM_Average_3x3_mode = 0,
    E_VIP_NLM_Average_5x5_mode = 2,
} __attribute__((__packed__)) EN_VIP_NLM_Average_TYPE;

typedef enum
{
    E_VIP_NLM_DSW_16x8_mode = 0,
    E_VIP_NLM_DSW_32x16_mode = 32,
} __attribute__((__packed__)) EN_VIP_NLM_DSW_TYPE;

typedef enum
{
    EN_VIP_IOCTL_AIP_YEE = 0,
    EN_VIP_IOCTL_AIP_YEE_AC_LUT = 1,
    EN_VIP_IOCTL_AIP_WDR_GLOB = 2,
    EN_VIP_IOCTL_AIP_WDR_LOC = 3,
    EN_VIP_IOCTL_AIP_MXNR = 4,
    EN_VIP_IOCTL_AIP_UVADJ = 5,
    EN_VIP_IOCTL_AIP_XNR = 6,
    EN_VIP_IOCTL_AIP_YCUVM = 7,
    EN_VIP_IOCTL_AIP_COLORTRAN = 8,
    EN_VIP_IOCTL_AIP_GAMMA = 9,
    EN_VIP_IOCTL_AIP_422TO444 = 10,
    EN_VIP_IOCTL_AIP_YUVTORGB = 11,
    EN_VIP_IOCTL_AIP_GM10TO12 = 12,
    EN_VIP_IOCTL_AIP_CCM = 13,
    EN_VIP_IOCTL_AIP_HSV = 14,
    EN_VIP_IOCTL_AIP_GM12TO10 = 15,
    EN_VIP_IOCTL_AIP_RGBTOYUV = 16,
    EN_VIP_IOCTL_AIP_444TO422 = 17,
    EN_VIP_IOCTL_AIP_NUM = 18,
} EN_VIP_IOCTL_AIP_TYPE;

typedef enum
{
    EN_VIP_IOCTL_AIP_SRAM_GAMMA_Y = 0,
    EN_VIP_IOCTL_AIP_SRAM_GAMMA_U = 1,
    EN_VIP_IOCTL_AIP_SRAM_GAMMA_V = 2,
    EN_VIP_IOCTL_AIP_SRAM_GM10to12_R = 3,
    EN_VIP_IOCTL_AIP_SRAM_GM10to12_G = 4,
    EN_VIP_IOCTL_AIP_SRAM_GM10to12_B = 5,
    EN_VIP_IOCTL_AIP_SRAM_GM12to10_R = 6,
    EN_VIP_IOCTL_AIP_SRAM_GM12to10_G = 7,
    EN_VIP_IOCTL_AIP_SRAM_GM12to10_B = 8,
    EN_VIP_IOCTL_AIP_SRAM_WDR = 9,
    EN_VIP_IOCTL_AIP_SRAM_NUM = 10,
} EN_VIP_IOCTL_AIP_SRAM_TYPE;

typedef struct
{
    unsigned char bEn;
    unsigned char u8framecnt;
} ST_IOCTL_VIP_FC_CONFIG;

typedef struct
{
    unsigned int VerChk_Version;
    ST_IOCTL_VIP_FC_CONFIG stFCfg;
    unsigned long u32Viraddr;
    EN_VIP_IOCTL_AIP_TYPE enAIPType;
    unsigned int VerChk_Size;
} __attribute__((packed, aligned(2))) ST_IOCTL_VIP_AIP_CONFIG;

typedef struct
{
    unsigned int VerChk_Version;
    unsigned long u32Viraddr;
    EN_VIP_IOCTL_AIP_SRAM_TYPE enAIPType;
    unsigned int VerChk_Size;
} ST_IOCTL_VIP_AIP_SRAM_CONFIG;

typedef struct
{
    unsigned int VerChk_Version;
    ST_IOCTL_VIP_FC_CONFIG stFCfg;
    unsigned char bEnMCNR;
    unsigned char bEnCIIR;
    unsigned long u32Viraddr;
    unsigned int VerChk_Size;
} ST_IOCTL_VIP_MCNR_CONFIG;

typedef struct
{
    unsigned char bLdc_path_sel;
    unsigned char bEn_ldc;
} ST_IOCTL_VIP_LDC_OnOffCONFIG;

typedef struct
{
    EN_VIP_LDC_422_444_TYPE en422to444;
    EN_VIP_LDC_444_422_TYPE en444to422;
} ST_IOCTL_VIP_LDC_422_444_CONFIG;

typedef struct
{
    unsigned int VerChk_Version;
    ST_IOCTL_VIP_FC_CONFIG stFCfg;
    ST_IOCTL_VIP_LDC_OnOffCONFIG stEn;
    ST_IOCTL_VIP_LDC_422_444_CONFIG stmd;
    EN_VIP_LDCLCBANKMODE_TYPE enLDCType;
    unsigned int VerChk_Size;
} __attribute__((packed)) ST_IOCTL_VIP_LDC_CONFIG;

typedef struct
{
    unsigned int VerChk_Version;
    ST_IOCTL_VIP_FC_CONFIG stFCfg;
    unsigned long u32DMAPaddr;
    unsigned short u16DMAPWidth;
    unsigned char u8DMAPoffset;
    unsigned char bEnPowerSave;
    unsigned int VerChk_Size;
} __attribute__((packed, aligned(2))) ST_IOCTL_VIP_LDC_DMAP_CONFIG;

typedef struct
{
    unsigned int VerChk_Version;
    ST_IOCTL_VIP_FC_CONFIG stFCfg;
    unsigned long u32loadhoraddr;
    unsigned short u16SRAMhorstr;
    unsigned short u16SRAMhoramount;
    unsigned long u32loadveraddr;
    unsigned short u16SRAMverstr;
    unsigned short u16SRAMveramount;
    unsigned int VerChk_Size;
} __attribute__((packed, aligned(2))) ST_IOCTL_VIP_LDC_SRAM_CONFIG;

typedef struct
{
    unsigned char bNlm_en;
    EN_VIP_NLM_Average_TYPE enAvgmode;
    unsigned char bnlm_bdry_en;
    unsigned char bnlm_post_luma_adap_en;
    unsigned char bnlm_luma_adap_en;
    unsigned char bnlm_dsw_adap_en;
    unsigned char bnlmdsw_lpf_en;
    unsigned char bnlm_region_adap_en;
    EN_VIP_NLM_DSW_TYPE u8nlm_region_adap_size_config;
    unsigned char bnlm_histIIR_en;
    unsigned char bnlm_bypass_en;
    unsigned char u8nlm_fin_gain;
    unsigned char u8nlm_histIIR;
    unsigned char u8nlm_sad_shift;
    unsigned char u8nlm_sad_gain;
    unsigned char u8nlm_dsw_ratio;
    unsigned char u8nlm_dsw_offset;
    unsigned char u8nlm_dsw_shift;
    unsigned char u8nlm_weight_lut[32];
    unsigned char u8nlm_luma_adap_gain_lut[64];
    unsigned char u8nlm_post_luma_adap_gain_lut[16];
    unsigned char u8nlm_dist_weight_7x7_lut[9];
    unsigned char u8nlm_main_snr_lut[16];
    unsigned char u8nlm_wb_snr_lut[16];
} ST_IOCTL_VIP_NLM_MAIN_CONFIG;

typedef struct
{
    unsigned char bEn;
    unsigned long u32Baseadr;
    unsigned long u32viradr;
} __attribute__((packed)) ST_IOCTL_VIP_NLM_SRAM_CONFIG;

typedef struct
{
    unsigned int VerChk_Version;
    ST_IOCTL_VIP_FC_CONFIG stFCfg;
    ST_IOCTL_VIP_NLM_MAIN_CONFIG stNLM;
    ST_IOCTL_VIP_NLM_SRAM_CONFIG stSRAM;
    unsigned int VerChk_Size;
} __attribute__((packed, aligned(2))) ST_IOCTL_VIP_NLM_CONFIG;

typedef struct
{
    unsigned char u8main_y_lpf_coef;
} ST_IOCTL_VIP_HLPF_CONFIG;

typedef struct
{
    unsigned char hlpf_dither_en;
} ST_IOCTL_VIP_HLPF_DITHER_CONFIG;

typedef struct
{
    unsigned char main_v_lpf_coef;
} ST_IOCTL_VIP_VLPF_COEF_CONFIG;

typedef struct
{
    unsigned char vlpf_dither_en;
} ST_IOCTL_VIP_VLPF_DITHER_CONFIG;

typedef struct
{
    unsigned char bpost_peaking_en;
    unsigned char u8vps_sram_act;
    unsigned char u8band6_dia_filter_sel;
    unsigned char u8peaking_ac_yee_mode;
} ST_IOCTL_VIP_PEAKING_ONOFFCONFIG;

typedef struct
{
    unsigned char bBand_En[8];
    unsigned char u8Band_COEF_STEP[8];
    unsigned char u8Band_COEF[8];
    unsigned char u8peaking_term[16];
    unsigned char u8Band_Over[8];
    unsigned char u8Band_Under[8];
    unsigned char u8Band_coring_thrd[8];
    unsigned char u8alpha_thrd;
} ST_IOCTL_VIP_PEAKING_BAND_CONFIG;

typedef struct
{
    unsigned char badaptive_en[8];
    unsigned char u8hor_lut[16];
    unsigned char u8ver_lut[16];
    unsigned char u8low_diff_thrd_and_adaptive_gain_step[16];
    unsigned char u8dia_lut[16];
} ST_IOCTL_VIP_PEAKING_ADPTIVE_CONFIG;

typedef struct
{
    unsigned char u8coring_thrd_1;
    unsigned char u8coring_thrd_2;
    unsigned char u8coring_thrd_step;
} ST_IOCTL_VIP_PEAKING_PCORING_CONFIG;

typedef struct
{
    unsigned char bcoring_adp_y_en;
    unsigned char bcoring_adp_y_alpha_lpf_en;
    unsigned char u8coring_y_low_thrd;
    unsigned char u8coring_adp_y_step;
    unsigned char u8coring_adp_y_alpha_lut[8];
} ST_IOCTL_VIP_PEAKING_ADP_Y_CONFIG;

typedef struct
{
    unsigned char u8osd_sharpness_ctrl;
    unsigned char bosd_sharpness_sep_hv_en;
    unsigned char u8osd_sharpness_ctrl_h;
    unsigned char u8osd_sharpness_ctrl_v;
} ST_IOCTL_VIP_PEAKING_GAIN_CONFIG;

typedef struct
{
    unsigned char bpk_adp_y_en;
    unsigned char bpk_adp_y_alpha_lpf_en;
    unsigned char u8pk_y_low_thrd;
    unsigned char u8pk_adp_y_step;
    unsigned char u8pk_adp_y_alpha_lut[8];
} ST_IOCTL_VIP_PEAKING_GAIN_ADP_Y_CONFIG;

typedef struct
{
    unsigned short u16Dlc_in_y_gain;
    unsigned short u16Dlc_in_y_offset;
    unsigned short u16Dlc_in_c_gain;
    unsigned short u16Dlc_in_c_offset;
    unsigned short u16Dlc_out_y_gain;
    unsigned short u16Dlc_out_y_offset;
    unsigned short u16Dlc_out_c_gain;
    unsigned short u16Dlc_out_c_offset;
} ST_IOCTL_VIP_YC_GAIN_OFFSET_CONFIG;

typedef struct
{
    unsigned int VerChk_Version;
    ST_IOCTL_VIP_FC_CONFIG stFCfg;
    ST_IOCTL_VIP_HLPF_CONFIG stHLPF;
    ST_IOCTL_VIP_HLPF_DITHER_CONFIG stHLPFDith;
    ST_IOCTL_VIP_VLPF_COEF_CONFIG stVLPFcoef1;
    ST_IOCTL_VIP_VLPF_COEF_CONFIG stVLPFcoef2;
    ST_IOCTL_VIP_VLPF_DITHER_CONFIG stVLPFDith;
    ST_IOCTL_VIP_PEAKING_ONOFFCONFIG stOnOff;
    ST_IOCTL_VIP_PEAKING_BAND_CONFIG stBand;
    ST_IOCTL_VIP_PEAKING_ADPTIVE_CONFIG stAdp;
    ST_IOCTL_VIP_PEAKING_PCORING_CONFIG stPcor;
    ST_IOCTL_VIP_PEAKING_ADP_Y_CONFIG stAdpY;
    ST_IOCTL_VIP_PEAKING_GAIN_CONFIG stGain;
    ST_IOCTL_VIP_PEAKING_GAIN_ADP_Y_CONFIG stGainAdpY;
    unsigned int VerChk_Size;
} __attribute__((packed)) ST_IOCTL_VIP_PEAKING_CONFIG;

typedef struct
{
    unsigned char bLCE_En;
    unsigned char u8ControlNum;
} ST_IOCTL_VIP_LCE_ONOFF_CONFIG;

typedef struct
{
    unsigned char bLCE_Dither_En;
} ST_IOCTL_VIP_LCE_DITHER_CONFIG;

typedef struct
{
    unsigned char bLCE_sodc_alpha_en;
    unsigned char bLce_dering_alpha_en;
    EN_VIP_LCE_Y_AVE_SEL_TYPE enLce_y_ave_sel;
    unsigned char bLce_3curve_en;
    unsigned char u8Lce_std_slop1;
    unsigned char u8Lce_std_slop2;
    unsigned char u8Lce_std_th1;
    unsigned char u8Lce_std_th2;
    unsigned char u8Lce_gain_min;
    unsigned char u8Lce_gain_max;
    unsigned char u8Lce_sodc_low_alpha;
    unsigned char u8Lce_sodc_low_th;
    unsigned char u8Lce_sodc_slop;
    unsigned char u8Lce_diff_gain;
    unsigned char u8Lce_gain_complex;
    unsigned char u8Lce_dsw_minsadgain;
    unsigned char u8Lce_dsw_gain;
    unsigned char u8LCE_dsw_thrd;
} ST_IOCTL_VIP_LCE_SETTING_CONFIG;

typedef struct
{
    unsigned char u8Curve_Thread[4];
    unsigned short u16Curve1[16];
    unsigned short u16Curve2[16];
    unsigned short u16Curve3[16];
} ST_IOCTL_VIP_LCE_CRUVE_CONFIG;

typedef struct
{
    unsigned int VerChk_Version;
    ST_IOCTL_VIP_FC_CONFIG stFCfg;
    ST_IOCTL_VIP_LCE_ONOFF_CONFIG stOnOff;
    ST_IOCTL_VIP_LCE_DITHER_CONFIG stDITHER;
    ST_IOCTL_VIP_LCE_SETTING_CONFIG stSet;
    ST_IOCTL_VIP_LCE_CRUVE_CONFIG stCurve;
    unsigned int VerChk_Size;
} __attribute__((packed)) ST_IOCTL_VIP_LCE_CONFIG;

typedef struct
{
    unsigned char u8VARCP[64];
    unsigned char u8Tbln0;
    unsigned char u8Tbln0LSB;
    unsigned char u8Tbln0sign;
    unsigned short u16Tbl64;
    unsigned char u8Tbl64LSB;
} __attribute__((packed)) ST_IOCTL_VIP_DLC_PROG_CONFIG;

typedef struct
{
    unsigned char u8InLuma[64];
    unsigned char u8InLumaLSB[64];
    ST_IOCTL_VIP_DLC_PROG_CONFIG ProgCfg;
} ST_IOCTL_VIP_DLC_CURVE_CONFIG;

typedef struct
{
    unsigned char bcurve_fit_var_pw_en;
    ST_IOCTL_VIP_DLC_CURVE_CONFIG stCurve;
    unsigned char bcurve_fit_en;
    unsigned char bstatistic_en;
} ST_IOCTL_VIP_DLC_ENABLE_CONFIG;

typedef struct
{
    unsigned char bDLCdither_en;
} ST_IOCTL_VIP_DLC_DITHER_CONFIG;

typedef struct
{
    unsigned char u8brange_en;
} ST_IOCTL_VIP_DLC_HISTOGRAM_EN_CONFIG;

typedef struct
{
    unsigned short u16statistic_h_start;
    unsigned short u16statistic_h_end;
} ST_IOCTL_VIP_DLC_HISTOGRAM_H_CONFIG;

typedef struct
{
    unsigned short u16statistic_v_start;
    unsigned short u16statistic_v_end;
} ST_IOCTL_VIP_DLC_HISTOGRAM_V_CONFIG;

typedef struct
{
    unsigned char bhis_y_rgb_mode_en;
    unsigned char bcurve_fit_rgb_en;
} ST_IOCTL_VIP_DLC_PC_CONFIG;

typedef struct
{
    unsigned int VerChk_Version;
    ST_IOCTL_VIP_FC_CONFIG stFCfg;
    ST_IOCTL_VIP_YC_GAIN_OFFSET_CONFIG stGainOffset;
    ST_IOCTL_VIP_DLC_ENABLE_CONFIG stEn;
    ST_IOCTL_VIP_DLC_DITHER_CONFIG stDither;
    ST_IOCTL_VIP_DLC_HISTOGRAM_EN_CONFIG sthist;
    ST_IOCTL_VIP_DLC_HISTOGRAM_H_CONFIG stHistH;
    ST_IOCTL_VIP_DLC_HISTOGRAM_V_CONFIG stHistV;
    ST_IOCTL_VIP_DLC_PC_CONFIG stPC;
    unsigned int VerChk_Size;
} __attribute__((packed)) ST_IOCTL_VIP_DLC_CONFIG;

typedef struct
{
    unsigned int VerChk_Version;
    ST_IOCTL_VIP_FC_CONFIG stFCfg;
    unsigned char bVariable_Section;
    unsigned char bstatic;
    unsigned char bcurve_fit_en;
    unsigned char bhis_y_rgb_mode_en;
    unsigned char bcurve_fit_rgb_en;
    unsigned char bDLCdither_en;
    unsigned char bstat_MIU;
    unsigned char bRange;
    unsigned short u16Vst;
    unsigned short u16Vnd;
    unsigned short u16Hst;
    unsigned short u16Hnd;
    unsigned char u8HistSft;
    unsigned char u8trig_ref_mode;
    unsigned long u32StatBase[2];
    unsigned char u8Histogram_Range[7];
    unsigned int VerChk_Size;
} __attribute__((packed)) ST_IOCTL_VIP_DLC_HISTOGRAM_CONFIG;

typedef struct
{
    unsigned long u32Histogram[8];
    unsigned long u32PixelWeight;
    unsigned long u32PixelCount;
    unsigned char u8MinPixel;
    unsigned char u8MaxPixel;
    unsigned char u8Baseidx;
} __attribute__((packed)) ST_IOCTL_VIP_DLC_HISTOGRAM_REPORT;

typedef struct
{
    unsigned char buvc_en;
    unsigned char u8uvc_locate;
    unsigned char u8uvc_gain_high_limit_lsb;
    unsigned char u8uvc_gain_high_limit_msb;
    unsigned char u8uvc_gain_low_limit_lsb;
    unsigned char u8uvc_gain_low_limit_msb;
    unsigned char buvc_adaptive_luma_en;
    unsigned char u8uvc_adaptive_luma_y_input;
    unsigned char u8uvc_adaptive_luma_black_step;
    unsigned char u8uvc_adaptive_luma_white_step;
    unsigned char u8uvc_adaptive_luma_black_th;
    unsigned char u8uvc_adaptive_luma_white_th;
    unsigned char u8uvc_adaptive_luma_gain_low;
    unsigned char u8uvc_adaptive_luma_gain_med;
    unsigned char u8uvc_adaptive_luma_gain_high;
    unsigned char buvc_rgb_en;
    unsigned char buvc_dlc_fullrange_en;
    unsigned char u8uvc_low_sat_prot_thrd;
    unsigned char u8uvc_low_sat_min_strength;
    unsigned char buvc_low_y_sat_prot_en;
    unsigned char buvc_lpf_en;
    unsigned char buvc_low_sat_prot_en;
    unsigned char buvc_low_y_prot_en;
    unsigned char u8uvc_low_sat_prot_slope;
    unsigned char u8uvc_low_y_prot_slope;
    EN_VIP_UVC_ADP_Y_INPUT_SEL_TYPE enAdp_Ysel;
    unsigned char u8uvc_low_y_prot_thrd;
    unsigned char u8uvc_low_y_min_strength;
} ST_IOCTL_VIP_UVC_MAIN_CONFIG;

typedef struct
{
    unsigned int VerChk_Version;
    ST_IOCTL_VIP_FC_CONFIG stFCfg;
    ST_IOCTL_VIP_UVC_MAIN_CONFIG stUVC;
    unsigned int VerChk_Size;
} __attribute__((packed, aligned(2))) ST_IOCTL_VIP_UVC_CONFIG;

typedef struct
{
    unsigned char u8fcc_adp_Y_LUT[17];
} ST_IOCTL_VIP_FCC_ADP_YLUT_CONFIG;

typedef struct
{
    unsigned char bfcc_fr_en;
    unsigned char bEn[4];
    unsigned char u8YWinNum[4];
    ST_IOCTL_VIP_FCC_ADP_YLUT_CONFIG u8Ywin_LUT[4];
} ST_IOCTL_VIP_FCC_FULLRANGE_CONFIG;

typedef struct
{
    unsigned char bEn;
    unsigned char u8Cb;
    unsigned char u8Cr;
    unsigned char u8K;
    unsigned char u8Range[4];
    unsigned char u8LSB_Cb;
    unsigned char u8LSB_Cr;
    unsigned short u16FullRange[4];
} ST_IOCTL_VIP_FCC_T_CONFIG;

typedef struct
{
    unsigned char bEn;
    unsigned char u8K;
    unsigned char u8Cr;
    unsigned char u8Cb;
    unsigned char bfirstEn;
    unsigned char u8frCb;
    unsigned char u8LSB_Cb;
    unsigned char u8frCr;
    unsigned char u8LSB_Cr;
    unsigned short u16FullRange[4];
} __attribute__((packed)) ST_IOCTL_VIP_FCC_T9_CONFIG;

typedef struct
{
    unsigned int VerChk_Version;
    ST_IOCTL_VIP_FC_CONFIG stFCfg;
    ST_IOCTL_VIP_FCC_FULLRANGE_CONFIG stfr;
    ST_IOCTL_VIP_FCC_T_CONFIG stT[8];
    ST_IOCTL_VIP_FCC_T9_CONFIG stT9;
    unsigned int VerChk_Size;
} __attribute__((packed)) ST_IOCTL_VIP_FCC_CONFIG;

typedef struct
{
    unsigned char bIHC_en;
} ST_IOCTL_VIP_IHC_ONOFF_CONFIG;

typedef struct
{
    unsigned char bIHC_y_mode_en;
    unsigned char bIHC_y_mode_diff_color_en;
} ST_IOCTL_VIP_IHC_Ymode_CONFIG;

typedef struct
{
    unsigned char bIHC_dither_en;
} ST_IOCTL_VIP_IHC_DITHER_CONFIG;

typedef struct
{
    unsigned char u8hue_user_color;
    unsigned char u8hue_user_color_sec0;
    unsigned char u8hue_user_color_sec1;
    unsigned char u8hue_user_color_sec2;
} ST_IOCTL_VIP_IHC_USER_CONFIG;

typedef struct
{
    ST_IOCTL_VIP_IHC_USER_CONFIG stIHC_color[16];
} ST_IOCTL_VIP_IHC_SETTING_CONFIG;

typedef struct
{
    unsigned int VerChk_Version;
    ST_IOCTL_VIP_FC_CONFIG stFCfg;
    ST_IOCTL_VIP_IHC_ONOFF_CONFIG stOnOff;
    ST_IOCTL_VIP_IHC_Ymode_CONFIG stYmd;
    ST_IOCTL_VIP_IHC_DITHER_CONFIG stDither;
    ST_IOCTL_VIP_IHC_SETTING_CONFIG stset;
    unsigned int VerChk_Size;
} __attribute__((packed, aligned(2))) ST_IOCTL_VIP_IHC_CONFIG;

typedef struct
{
    unsigned char bICC_en;
    unsigned char bcbcr_to_uv_en;
    unsigned char u8common_minus_gain;
    unsigned char u8sa_min;
    unsigned short u16step_sa_user;
} ST_IOCTL_VIP_ICC_ENABLE_CONFIG;

typedef struct
{
    unsigned char u8sa_user_color_sec0;
    unsigned char u8sign_sa_user_color_sec0;
    unsigned char u8sa_user_color_sec1;
    unsigned char u8sign_sa_user_color_sec1;
    unsigned char u8sa_user_color_sec2;
    unsigned char u8sign_sa_user_color_sec2;
} ST_IOCTL_VIP_ICC_Ymodein_CONFIG;

typedef struct
{
    unsigned char icc_y_mode_en;
    unsigned char icc_y_mode_diff_color_en;
    ST_IOCTL_VIP_ICC_Ymodein_CONFIG stICC_color[16];
} ST_IOCTL_VIP_ICC_Ymode_CONFIG;

typedef struct
{
    unsigned char bICC_dither_en;
} ST_IOCTL_VIP_ICC_DITHER_CONFIG;

typedef struct
{
    unsigned char u8sa_user_color;
    unsigned char u8sign_sa_user_color;
} ST_IOCTL_VIP_ICC_USER_CONFIG;

typedef struct
{
    ST_IOCTL_VIP_ICC_USER_CONFIG stICC_color[16];
} ST_IOCTL_VIP_ICC_SETTING_CONFIG;

typedef struct
{
    unsigned int VerChk_Version;
    ST_IOCTL_VIP_FC_CONFIG stFCfg;
    ST_IOCTL_VIP_ICC_ENABLE_CONFIG stEn;
    ST_IOCTL_VIP_ICC_Ymode_CONFIG stYmd;
    ST_IOCTL_VIP_ICC_DITHER_CONFIG stDither;
    ST_IOCTL_VIP_ICC_SETTING_CONFIG stSet;
    unsigned int VerChk_Size;
} __attribute__((packed)) ST_IOCTL_VIP_ICC_CONFIG;

typedef struct
{
    unsigned char u8ihc_icc_y[4];
} ST_IOCTL_VIP_Ymode_Yvalue_ALL_CONFIG;

typedef struct
{
    unsigned char u8ihc_icc_color_sec0;
    unsigned char u8ihc_icc_color_sec1;
    unsigned char u8ihc_icc_color_sec2;
    unsigned char u8ihc_icc_color_sec3;
} ST_IOCTL_VIP_Yvalue_USER_CONFIG;

typedef struct
{
    ST_IOCTL_VIP_Yvalue_USER_CONFIG stYmode_Yvalue_color[16];
} ST_IOCTL_VIP_Ymode_Yvalue_SETTING_CONFIG;

typedef struct
{
    unsigned int VerChk_Version;
    ST_IOCTL_VIP_FC_CONFIG stFCfg;
    ST_IOCTL_VIP_Ymode_Yvalue_ALL_CONFIG stYmdall;
    ST_IOCTL_VIP_Ymode_Yvalue_SETTING_CONFIG stYmdset;
    unsigned int VerChk_Size;
} __attribute__((packed, aligned(2))) ST_IOCTL_VIP_IHCICC_CONFIG;

typedef struct
{
    unsigned char bIBC_en;
    unsigned char u8IBC_coring_thrd;
    unsigned char bIBC_y_adjust_lpf_en;
} ST_IOCTL_VIP_IBC_ENABLE_CONFIG;

typedef struct
{
    unsigned char bIBC_dither_en;
} ST_IOCTL_VIP_IBC_DITHER_CONFIG;

typedef struct
{
    unsigned char u8ycolor_adj[16];
    unsigned char u8weightcminlimit;
    unsigned char u8weightcmaxlimit;
} ST_IOCTL_VIP_IBC_SETTING_CONFIG;

typedef struct
{
    unsigned int VerChk_Version;
    ST_IOCTL_VIP_FC_CONFIG stFCfg;
    ST_IOCTL_VIP_IBC_ENABLE_CONFIG stEn;
    ST_IOCTL_VIP_IBC_DITHER_CONFIG stDither;
    ST_IOCTL_VIP_IBC_SETTING_CONFIG stSet;
    unsigned int VerChk_Size;
} ST_IOCTL_VIP_IBC_CONFIG;

typedef struct
{
    unsigned char backen;
    unsigned char bYswitch_dithen;
    unsigned char bYswitchen;
    unsigned char u8Uswitch;
    unsigned char u8Vswitch;
    unsigned char u8Ythrd;
    unsigned char u8offset;
    unsigned char u8yslot;
    unsigned char u8limit;
    unsigned char bCcompen;
    unsigned char u8Cthrd;
    unsigned char u8Crange;
} ST_IOCTL_VIP_ACK_MAIN_CONFIG;

typedef struct
{
    unsigned char bclamp_en;
    unsigned short u16y_max_clamp;
    unsigned short u16y_min_clamp;
    unsigned short u16cb_max_clamp;
    unsigned short u16cb_min_clamp;
    unsigned short u16cr_max_clamp;
    unsigned short u16cr_min_clamp;
} __attribute__((packed)) ST_IOCTL_VIP_YCbCr_Clip_MAIN_CONFIG;

typedef struct
{
    unsigned int VerChk_Version;
    ST_IOCTL_VIP_FC_CONFIG stFCfg;
    ST_IOCTL_VIP_ACK_MAIN_CONFIG stACK;
    ST_IOCTL_VIP_YCbCr_Clip_MAIN_CONFIG stclip;
    unsigned int VerChk_Size;
} __attribute__((packed)) ST_IOCTL_VIP_ACK_CONFIG;

#endif
