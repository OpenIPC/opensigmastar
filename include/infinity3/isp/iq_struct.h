#ifndef _IQ_STRUCT_H_
#define _IQ_STRUCT_H_

#include "MsTypes.h"

typedef struct
{
    u8 data[34];
} IQ_DECOMP_CFG;

typedef struct
{
    u8 data[60];
} IQ_HDR16to12_CFG;

typedef struct
{
    u8 data[5658];
} IQ_FPN_CFG;

typedef struct
{
    u8 data[1028];
} IQ_SDC_CFG;

typedef struct
{
    u8 data[288];
} IQ_DPC_CFG;

typedef struct
{
    u8 data[14];
} IQ_GE_CFG;

typedef struct
{
    u8 data[8];
} IQ_ANTICT_CFG;

typedef struct
{
    u8 data[68];
} IQ_RGBIR_CFG;

typedef struct
{
    u8 data[22];
} IQ_OBC_CFG;

typedef struct
{
    u8 data[1544];
} IQ_GAMA_C2A_ISP_CFG;

typedef struct
{
    u8 data[206];
} IQ_LSC_CFG;

typedef struct
{
    u8 data[25278];
} IQ_ALSC_CFG;

typedef struct
{
    u8 data[124];
} IQ_BDNR_CFG;

typedef struct
{
    u8 data[20];
} IQ_SpikeNR_CFG;

typedef struct
{
    u8 data[118];
} IQ_BSNR_CFG;

typedef struct
{
    u8 data[22];
} IQ_NM_CFG;

typedef struct
{
    u8 data[18];
} IQ_DM_CFG;

typedef struct
{
    u8 data[10];
} IQ_PostDN_CFG;

typedef struct
{
    u8 data[10];
} IQ_FalseColor_CFG;

typedef struct
{
    u8 data[1544];
} IQ_GAMA_A2A_ISP_CFG;

typedef struct
{
    u8 data[186];
} IQ_MCNR_CFG;

typedef struct
{
    u8 data[374];
} IQ_NLM_CFG;

typedef struct
{
    u8 data[38];
} IQ_XNR_CFG;

typedef struct
{
    u8 data[8];
} IQ_LDC_CFG;

typedef struct
{
    u8 data[1544];
} IQ_GAMA_A2C_SC_CFG;

typedef struct
{
    u8 data[60];
} IQ_CCM_CFG;

typedef struct
{
    u8 data[148];
} IQ_HSV_CFG;

typedef struct
{
    u8 data[1544];
} IQ_GAMA_C2A_SC_CFG;

typedef struct
{
    u8 data[22];
} IQ_R2Y_CFG;

typedef struct
{
    u8 data[414];
} IQ_TwoDPK_CFG;

typedef struct
{
    u8 data[162];
} IQ_LCE_CFG;

typedef struct
{
    u8 data[288];
} IQ_DLC_CFG;

typedef struct
{
    u8 data[54];
} IQ_UVC_CFG;

typedef struct
{
    u8 data[138];
} IQ_IHC_CFG;

typedef struct
{
    u8 data[150];
} IQ_ICC_CFG;

typedef struct
{
    u8 data[44];
} IQ_IBC_CFG;

typedef struct
{
    u8 data[138];
} IQ_IHCICC_CFG;

typedef struct
{
    u8 data[328];
} IQ_FCC_CFG;

typedef struct
{
    u8 data[38];
} IQ_ACK_CFG;

typedef struct
{
    u8 data[290];
} IQ_YEE_CFG;

typedef struct
{
    u8 data[72];
} IQ_ACLUT_CFG;

typedef struct
{
    u8 data[166];
} IQ_WDR_GBL_CFG;

typedef struct
{
    u8 data[2776];
} IQ_WDR_LOC_CFG;

typedef struct
{
    u8 data[138];
} IQ_ADJUV_CFG;

typedef struct
{
    u8 data[26];
} IQ_MXNR_CFG;

typedef struct
{
    u8 data[1038];
} IQ_YUVGAMA_CFG;

typedef struct
{
    u8 data[18];
} IQ_YCUVM10_CFG;

typedef struct
{
    u8 data[30];
} IQ_COLORTRANS_CFG;

typedef struct
{
    u8 data[1398];
} IQ_ITP_CFG;

#endif
