#ifndef _CHIP_COMMON_ISPALGO_HAL_INFINITY6E_INC_CAMALGO_IQ_STRUCT_H_
#define _CHIP_COMMON_ISPALGO_HAL_INFINITY6E_INC_CAMALGO_IQ_STRUCT_H_

#include "../../../../drv/common/ispalgo_types.h"

typedef struct
{
    MS_U8 data[1];
} IQ_NR3D_P1_CFG;

typedef struct
{
    MS_U8 data[1];
} IQ_FPN_CFG;

typedef struct
{
    MS_U8 data[1];
} IQ_FPN_P1_CFG;

typedef struct
{
    MS_U8 data[1];
} IQ_GAMA_16to16_ISP_CFG;

typedef struct
{
    MS_U8 data[1];
} IQ_GAMA_C2C_P1_ISP_CFG;

typedef struct
{
    MS_U8 data[1];
} IQ_LSC_P1_CFG;

typedef struct
{
    MS_U8 data[1];
} IQ_ALSC_P1_CFG;

typedef struct
{
    MS_U8 data[1];
} IQ_GE_CFG;

typedef struct
{
    MS_U8 data[1];
} IQ_NLM_CFG;

typedef struct
{
    MS_U8 data[1];
} IQ_XNR_CFG;

typedef struct
{
    MS_U8 data[1];
} IQ_ACLUT_CFG;

typedef struct
{
    MS_U8 data[1];
} IQ_WDRGBL_CFG;

static char nameINIT[71][48];

static short unsigned int iq_INIT_offset[72];

typedef struct
{
    MS_U8 data[250];
} IQ_INIT_CFG;

static char nameDECOMP[17][48];

static short unsigned int iq_DECOMP_offset[18];

typedef struct
{
    MS_U8 data[36];
} IQ_DECOMP_CFG;

static char nameBNR[10][48];

static short unsigned int iq_BNR_offset[11];

typedef struct
{
    MS_U8 data[56];
} IQ_BNR_CFG;

static char nameNR3D[54][48];

static short unsigned int iq_NR3D_offset[55];

typedef struct
{
    MS_U8 data[590];
} IQ_NR3D_CFG;

static char nameOBC[10][48];

static short unsigned int iq_OBC_offset[11];

typedef struct
{
    MS_U8 data[22];
} IQ_OBC_CFG;

static char nameOBC_P1[10][48];

static short unsigned int iq_OBC_P1_offset[11];

typedef struct
{
    MS_U8 data[22];
} IQ_OBC_P1_CFG;

static char nameLSC[9][48];

static short unsigned int iq_LSC_offset[10];

typedef struct
{
    MS_U8 data[206];
} IQ_LSC_CFG;

static char nameALSC[16][48];

static short unsigned int iq_ALSC_offset[17];

typedef struct
{
    MS_U8 data[2830];
} IQ_ALSC_CFG;

static char nameHDR[67][48];

static short unsigned int iq_HDR_offset[68];

typedef struct
{
    MS_U8 data[236];
} IQ_HDR_CFG;

static char nameGAMA_16to12[5][48];

static short unsigned int iq_GAMA_16to12_offset[6];

typedef struct
{
    MS_U8 data[160];
} IQ_GAMA_16to12_CFG;

static char nameDPC[40][48];

static short unsigned int iq_DPC_offset[41];

typedef struct
{
    MS_U8 data[176];
} IQ_DPC_CFG;

static char nameANTICT[8][48];

static short unsigned int iq_ANTICT_offset[9];

typedef struct
{
    MS_U8 data[32];
} IQ_ANTICT_CFG;

static char nameRGBIR[12][48];

static short unsigned int iq_RGBIR_offset[13];

typedef struct
{
    MS_U8 data[60];
} IQ_RGBIR_CFG;

static char nameWDRLOC[32][48];

static short unsigned int iq_WDRLOC_offset[33];

typedef struct
{
    MS_U8 data[1278];
} IQ_WDRLOC_CFG;

static char nameSpikeNR[15][48];

static short unsigned int iq_SpikeNR_offset[16];

typedef struct
{
    MS_U8 data[72];
} IQ_SpikeNR_CFG;

static char nameSDC[7][48];

static short unsigned int iq_SDC_offset[8];

typedef struct
{
    MS_U8 data[1038];
} IQ_SDC_CFG;

static char nameDM[14][48];

static short unsigned int iq_DM_offset[15];

typedef struct
{
    MS_U8 data[30];
} IQ_DM_CFG;

static char nameCCM[6][48];

static short unsigned int iq_CCM_offset[7];

typedef struct
{
    MS_U8 data[60];
} IQ_CCM_CFG;

static char nameHSV[3][48];

static short unsigned int iq_HSV_offset[4];

typedef struct
{
    MS_U8 data[52];
} IQ_HSV_CFG;

static char nameGAMA_C2A_ISP[6][48];

static short unsigned int iq_GAMA_C2A_ISP_offset[7];

typedef struct
{
    MS_U8 data[1544];
} IQ_GAMA_C2A_ISP_CFG;

static char nameR2Y[3][48];

static short unsigned int iq_R2Y_offset[4];

typedef struct
{
    MS_U8 data[24];
} IQ_R2Y_CFG;

static char nameYEE[65][48];

static short unsigned int iq_YEE_offset[66];

typedef struct
{
    MS_U8 data[308];
} IQ_YEE_CFG;

static char nameSIIR[15][48];

static short unsigned int iq_SIIR_offset[16];

typedef struct
{
    MS_U8 data[76];
} IQ_SIIR_CFG;

static char namePFC[31][48];

static short unsigned int iq_PFC_offset[32];

typedef struct
{
    MS_U8 data[102];
} IQ_PFC_CFG;

static char nameGNR[18][48];

static short unsigned int iq_GNR_offset[19];

typedef struct
{
    MS_U8 data[168];
} IQ_GNR_CFG;

static char nameUVM[3][48];

static short unsigned int iq_UVM_offset[4];

typedef struct
{
    MS_U8 data[22];
} IQ_UVM_CFG;

static char nameADJUV[17][48];

static short unsigned int iq_ADJUV_offset[18];

typedef struct
{
    MS_U8 data[80];
} IQ_ADJUV_CFG;

static char nameMXNR[7][48];

static short unsigned int iq_MXNR_offset[8];

typedef struct
{
    MS_U8 data[26];
} IQ_MXNR_CFG;

static char nameYUVGAMA[9][48];

static short unsigned int iq_YUVGAMA_offset[10];

typedef struct
{
    MS_U8 data[1038];
} IQ_YUVGAMA_CFG;

static char nameYCUVM10[5][48];

static short unsigned int iq_YCUVM10_offset[6];

typedef struct
{
    MS_U8 data[14];
} IQ_YCUVM10_CFG;

static char nameCOLORTRANS[7][48];

static short unsigned int iq_COLORTRANS_offset[8];

typedef struct
{
    MS_U8 data[32];
} IQ_COLORTRANS_CFG;

static char nameITP[30][48];

static short unsigned int iq_ITP_offset[31];

typedef struct
{
    MS_U8 data[566];
} IQ_ITP_CFG;

#endif
