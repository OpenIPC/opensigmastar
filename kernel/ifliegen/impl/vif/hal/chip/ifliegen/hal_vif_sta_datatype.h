#ifndef _HAL_VIF_STA_DATATYPE_H_
#define _HAL_VIF_STA_DATATYPE_H_


#include "cam_os_wrapper.h"
#include "drv_types.h"

typedef struct
{
    u8 ae_obc_en;
    u8 ae_ae_en;
    u8 ae_dither_en;
    u16 ae_obc_r_ofst;
    u16 ae_obc_gr_ofst;
    u16 ae_obc_gb_ofst;
    u16 ae_obc_b_ofst;
    u16 ae_obc_r_gain;
    u16 ae_obc_gr_gain;
    u16 ae_obc_gb_gain;
    u16 ae_obc_b_gain;
    u32 ae_ae_gain;
} VifAeObcGain_t;

typedef struct
{
    u8 af_obc_en;
    u8 af_ae_en;
    u8 af_dither_en;
    u16 af_obc_r_ofst;
    u16 af_obc_gr_ofst;
    u16 af_obc_gb_ofst;
    u16 af_obc_b_ofst;
    u16 af_obc_r_gain;
    u16 af_obc_gr_gain;
    u16 af_obc_gb_gain;
    u16 af_obc_b_gain;
    u32 af_ae_gain;
} VifAfObcGain_t;

typedef enum
{
    E_VIF_AF_ROI_MODE_NORMAL = 0,
    E_VIF_AF_ROI_MODE_MATRIX = 1,
} HAL_VIF_AF_ROI_MODE_e;

typedef struct
{
    u32 startX;
    u32 startY;
    u32 endX;
    u32 endY;
} VIF_Cus3aAfSubWin_t;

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
    u16 iir1_e1_en;
    u16 iir1_e1_a0;
    u16 iir1_e1_a1;
    u16 iir1_e1_a2;
    u16 iir1_e1_b1;
    u16 iir1_e1_b2;
    u16 iir1_e2_en;
    u16 iir1_e2_a0;
    u16 iir1_e2_a1;
    u16 iir1_e2_a2;
    u16 iir1_e2_b1;
    u16 iir1_e2_b2;
    u16 iir2_e1_en;
    u16 iir2_e1_a0;
    u16 iir2_e1_a1;
    u16 iir2_e1_a2;
    u16 iir2_e1_b1;
    u16 iir2_e1_b2;
    u16 iir2_e2_en;
    u16 iir2_e2_a0;
    u16 iir2_e2_a1;
    u16 iir2_e2_a2;
    u16 iir2_e2_b1;
    u16 iir2_e2_b2;
} VifAfFilterAttr_t;

typedef struct
{
    u8 bSobelYSatEn;
    u16 u16SobelYThd;
    u8 bIIRSquareAccEn;
    u8 bSobelSquareAccEn;
    u16 u16IIR1Thd;
    u16 u16IIR2Thd;
    u16 u16SobelHThd;
    u16 u16SobelVThd;
    u8 u8AFTbl1X[12];
    u16 u16AFTbl1Y[13];
    u8 u8AFTbl2X[12];
    u16 u16AFTbl2Y[13];
} VifAfFilterSq_t;

typedef struct
{
    u8 bnr_en;
    u8 filter_str;
} VifAfBnr_t;

typedef struct
{
    u8 r;
    u8 g;
    u8 b;
} VifAfYParam_t;

typedef struct
{
    u8 iir1_en;
    u8 iir1_cor;
    u8 iir1_hor;
    u8 iir1_vert;
    u8 iir1_cent;
    u8 iir1_div;
    u8 iir2_en;
    u8 iir2_cor;
    u8 iir2_hor;
    u8 iir2_vert;
    u8 iir2_cent;
    u8 iir2_div;
} VifAfPreFilter_t;

typedef struct
{
    u8 fir_b0;
    u8 fir_b1;
    u8 fir_b2;
} VifAfFirFilter_t;

typedef struct
{
    u8 ymap_en;
    u8 ymap_filter_source;
    u8 ymap_x[35];
    u16 ymap_y[36];
    u8 luma_source;
} VifAfYMap_t;

typedef struct
{
    u8 iir1_en;
    u8 iir2_en;
    u8 fir1_en;
    u8 fir2_en;
    u16 iir_curve_x[6];
    u8 iir_curve_y[6];
    u16 fir_curve_x[6];
    u8 fir_curve_y[6];
} VifAfLdg_t;

typedef struct
{
    u8 iir1_en;
    u8 iir2_en;
    u8 subsample;
    u8 overlap;
} VifAfPeakMode_t;

typedef struct
{
    u8 gmode_en;
} VifAfGMode_t;

typedef enum
{
    E_ISP_VIF_STA_TYPE_AE = 0,
    E_ISP_VIF_STA_TYPE_AF = 1,
    E_ISP_VIF_STA_TYPE_MAX = 2,
} ISP_VIF_STA_TYPE_SEL;

typedef struct
{
    u16 x;
    u16 y;
    u16 w;
    u16 h;
} VIF_WindowRect_t;

typedef struct
{
    u16 blkSizeX;
    u16 blkSizeY;
    u16 blkNumX;
    u16 blkNumY;
    u16 blkOfstH;
    u16 blkOfstV;
} VIF_Cus3aAeWin_t;

typedef struct
{
    u16 u16Stawin_x_offset;
    u16 u16Stawin_x_size;
    u16 u16Stawin_y_offset;
    u16 u16Stawin_y_size;
} VIF_Cus3aHistoWin_t;

typedef struct
{
    u16 blkNumX;
    u16 blkNumY;
    u16 validX;
    u16 validY;
    u16 validLowLuX;
    u16 validLowLuY;
    u8 accEnhanceRatio;
} VIF_Cus3aAwbWin_t;

typedef struct
{
    u32 startX;
    u32 startY;
    u32 endX;
    u32 endY;
} VifAfSubWin_t;

typedef struct
{
    u16 u16AfRoiMode;
    u16 u16VerticalBlockNum;
    VifAfSubWin_t afSubWin[16];
} VIF_Cus3aAfWin_t;

typedef struct
{
    u8 aeEnable;
    u8 histoEnable;
    u8 awbEnable;
    u8 afEnable;
    u8 aeSrc;
    u8 histoSrc;
    u8 awbSrc;
    u8 afSrc;
    u8 sensorPad;
    VIF_WindowRect_t aeRect;
    VIF_WindowRect_t awbRect;
    VIF_WindowRect_t aeRectMax;
    VIF_WindowRect_t awbRectMax;
    VIF_WindowRect_t histoRect;
    VIF_WindowRect_t afRect;
    VIF_Cus3aAeWin_t aeWin;
    VIF_Cus3aHistoWin_t histoWin;
    VIF_Cus3aAwbWin_t awbWin;
    VIF_Cus3aAfWin_t afWin;
    VifAfFilterAttr_t afFilter;
    VifAfFilterSq_t afFilterSq;
    VifAfBnr_t afBnr;
    VifAfYParam_t afYParam;
    VifAfPreFilter_t afPreFilter;
    VifAfFirFilter_t afFirFilter;
    VifAfYMap_t afYMap;
    VifAfLdg_t afLdg;
    VifAfPeakMode_t afPeakMode;
    VifAfGMode_t afGMode;
} VifCus3aStaParam_t;

#endif
