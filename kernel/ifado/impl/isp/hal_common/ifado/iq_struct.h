#ifndef _IMPL_ISP_HAL_COMMON_IFORD_IQ_STRUCT_H_
#define _IMPL_ISP_HAL_COMMON_IFORD_IQ_STRUCT_H_

#include "../../../common/hal_common/mhal_common.h"
#include "../ispalgo_types.h"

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
} IQ_GAMA_12to16_CFG;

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
} IQ_ACLUT_CFG;

typedef struct
{
    MS_U8 data[1];
} IQ_WDRGBL_CFG;

typedef struct
{
    MS_U8 data[1];
} IQ_LCE_CFG;

typedef struct
{
    MS_U8 data[1];
} IQ_DLC_CFG;

typedef struct
{
    MS_U8 data[1];
} IQ_UVC_CFG;

typedef struct
{
    MS_U8 data[1];
} IQ_IXC_CFG;

typedef struct
{
    MS_U8 data[1];
} IQ_FCC_CFG;

typedef struct
{
    MS_U8 data[1];
} IQ_ACK_CFG;

typedef struct
{
    MS_U8 data[1];
} IQ_MXNR_CFG;

typedef struct
{
    MS_U8 data[1];
} IQ_UVM_CFG;

typedef struct
{
    MS_U8 data[1];
} IQ_BNR_CFG;

typedef struct
{
    MS_U8 data[1];
} IQ_SDC_CFG;

typedef struct
{
    MS_U8 data[1];
} IQ_LOG_CFG;

typedef struct
{
    MS_U8 data[1];
} IQ_OBC_P2_CFG;

static char nameINIT[91][48];

static short unsigned int iq_INIT_offset[92];

typedef struct
{
    MS_U8 data[188];
} IQ_INIT_CFG;

static char nameDECOMP[61][48];

static short unsigned int iq_DECOMP_offset[62];

typedef struct
{
    MS_U8 data[122];
} IQ_DECOMP_CFG;

static char nameNR3D[70][48];

static short unsigned int iq_NR3D_offset[71];

typedef struct
{
    MS_U8 data[1032];
} IQ_NR3D_CFG;

static char nameDOBC[17][48];

static short unsigned int iq_DOBC_offset[18];

typedef struct
{
    MS_U8 data[90];
} IQ_DOBC_CFG;

static char nameOBC_P1[10][48];

static short unsigned int iq_OBC_P1_offset[11];

typedef struct
{
    MS_U8 data[20];
} IQ_OBC_P1_CFG;

static char nameLSC[11][48];

static short unsigned int iq_LSC_offset[12];

typedef struct
{
    MS_U8 data[206];
} IQ_LSC_CFG;

static char nameALSC[16][48];

static short unsigned int iq_ALSC_offset[17];

typedef struct
{
    MS_U8 data[2824];
} IQ_ALSC_CFG;

static char nameHDR[90][48];

static short unsigned int iq_HDR_offset[91];

typedef struct
{
    MS_U8 data[340];
} IQ_HDR_CFG;

static char nameGAMA_16to12[5][48];

static short unsigned int iq_GAMA_16to12_offset[6];

typedef struct
{
    MS_U8 data[159];
} IQ_GAMA_16to12_CFG;

static char nameDPC[40][48];

static short unsigned int iq_DPC_offset[41];

typedef struct
{
    MS_U8 data[161];
} IQ_DPC_CFG;

static char nameANTICT[9][48];

static short unsigned int iq_ANTICT_offset[10];

typedef struct
{
    MS_U8 data[26];
} IQ_ANTICT_CFG;

static char nameRGBIR[12][48];

static short unsigned int iq_RGBIR_offset[13];

typedef struct
{
    MS_U8 data[52];
} IQ_RGBIR_CFG;

static char nameWDRLOC[124][48];

static short unsigned int iq_WDRLOC_offset[125];

typedef struct
{
    MS_U8 data[1031];
} IQ_WDRLOC_CFG;

static char nameDEFOG[8][48];

static short unsigned int iq_DEFOG_offset[9];

typedef struct
{
    MS_U8 data[33];
} IQ_DEFOG_CFG;

static char nameSpikeNR[15][48];

static short unsigned int iq_SpikeNR_offset[16];

typedef struct
{
    MS_U8 data[63];
} IQ_SpikeNR_CFG;

static char nameDM[25][48];

static short unsigned int iq_DM_offset[26];

typedef struct
{
    MS_U8 data[46];
} IQ_DM_CFG;

static char nameCCM[7][48];

static short unsigned int iq_CCM_offset[8];

typedef struct
{
    MS_U8 data[61];
} IQ_CCM_CFG;

static char nameHSV[66][48];

static short unsigned int iq_HSV_offset[67];

typedef struct
{
    MS_U8 data[427];
} IQ_HSV_CFG;

static char nameGAMA_C2A_ISP[6][48];

static short unsigned int iq_GAMA_C2A_ISP_offset[7];

typedef struct
{
    MS_U8 data[1542];
} IQ_GAMA_C2A_ISP_CFG;

static char nameR2Y[3][48];

static short unsigned int iq_R2Y_offset[4];

typedef struct
{
    MS_U8 data[22];
} IQ_R2Y_CFG;

static char nameYEE[84][48];

static short unsigned int iq_YEE_offset[85];

typedef struct
{
    MS_U8 data[517];
} IQ_YEE_CFG;

static char nameXNR[21][48];

static short unsigned int iq_XNR_offset[22];

typedef struct
{
    MS_U8 data[50];
} IQ_XNR_CFG;

static char nameSIIR[18][48];

static short unsigned int iq_SIIR_offset[19];

typedef struct
{
    MS_U8 data[86];
} IQ_SIIR_CFG;

static char namePFC[28][48];

static short unsigned int iq_PFC_offset[29];

typedef struct
{
    MS_U8 data[206];
} IQ_PFC_CFG;

static char nameGNR[57][48];

static short unsigned int iq_GNR_offset[58];

typedef struct
{
    MS_U8 data[294];
} IQ_GNR_CFG;

static char nameYEE1[56][48];

static short unsigned int iq_YEE1_offset[57];

typedef struct
{
    MS_U8 data[337];
} IQ_YEE1_CFG;

static char nameDARK_SHADING[10][48];

static short unsigned int iq_DARK_SHADING_offset[11];

typedef struct
{
    MS_U8 data[20];
} IQ_DARK_SHADING_CFG;

static char nameADJUV[10][48];

static short unsigned int iq_ADJUV_offset[11];

typedef struct
{
    MS_U8 data[45];
} IQ_ADJUV_CFG;

static char nameYUVGAMA[10][48];

static short unsigned int iq_YUVGAMA_offset[11];

typedef struct
{
    MS_U8 data[1036];
} IQ_YUVGAMA_CFG;

static char nameYCUVM10[5][48];

static short unsigned int iq_YCUVM10_offset[6];

typedef struct
{
    MS_U8 data[10];
} IQ_YCUVM10_CFG;

static char nameCOLORTRANS[11][48];

static short unsigned int iq_COLORTRANS_offset[12];

typedef struct
{
    MS_U8 data[37];
} IQ_COLORTRANS_CFG;

static char nameYC_CT[16][48];

static short unsigned int iq_YC_CT_offset[17];

typedef struct
{
    MS_U8 data[33];
} IQ_YC_CT_CFG;

static char nameITP[31][48];

static short unsigned int iq_ITP_offset[32];

typedef struct
{
    MS_U8 data[954];
} IQ_ITP_CFG;

#endif
