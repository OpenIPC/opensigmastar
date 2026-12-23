#ifndef _MHAL_CHIP_COMMON_ISP_DRV_PUB_DRV_ISP_SHADOW_H_
#define _MHAL_CHIP_COMMON_ISP_DRV_PUB_DRV_ISP_SHADOW_H_

#include "../../../mload/hal/infinity6c/inc/hal_mload.h"
#include "../../hal/infinity6c/pub/hal_isp_shadow.h"
#include "cam_os_wrapper.h"

typedef enum
{
    SHAD_DECOMP = 0,
    SHAD_NR3D = 1,
    SHAD_NR3D_P1 = 2,
    SHAD_FPN = 3,
    SHAD_FPN_P1 = 4,
    SHAD_OBC = 5,
    SHAD_OBC_P1 = 6,
    SHAD_GAMA_16to16_ISP = 7,
    SHAD_GAMA_C2C_P1_ISP = 8,
    SHAD_LSC = 9,
    SHAD_LSC_P1 = 10,
    SHAD_ALSC = 11,
    SHAD_ALSC_P1 = 12,
    SHAD_HDR = 13,
    SHAD_DPC = 14,
    SHAD_GE = 15,
    SHAD_ANTICT = 16,
    SHAD_RGBIR = 17,
    SHAD_WDRLOC = 18,
    SHAD_SpikeNR = 19,
    SHAD_SDC = 20,
    SHAD_DM = 21,
    SHAD_CCM = 22,
    SHAD_HSV = 23,
    SHAD_GAMA_C2A_ISP = 24,
    SHAD_R2Y = 25,
    SHAD_WDRTBL = 26,
    SHAD_NR3D_NE = 27,
    SHAD_NR3D_NE_P1 = 28,
    SHAD_NLM = 29,
    SHAD_XNR = 30,
    SHAD_YEE = 31,
    SHAD_SIIR = 32,
    SHAD_ACLUT = 33,
    SHAD_PFC = 34,
    SHAD_WDRGBL = 35,
    SHAD_LCE = 36,
    SHAD_DLC = 37,
    SHAD_UVC = 38,
    SHAD_IXC = 39,
    SHAD_FCC = 40,
    SHAD_ACK = 41,
    SHAD_ADJUV = 42,
    SHAD_MXNR = 43,
    SHAD_YUVGAMA = 44,
    SHAD_YCUVM10 = 45,
    SHAD_COLORTRANS = 46,
    SHAD_Y2R = 47,
    SHAD_GAMA_16to12 = 48,
    SHAD_GAMA_12to16 = 49,
    SHAD_BNR = 50,
    SHAD_GNR = 51,
    SHAD_UVM = 52,
    SHAD_YCLPF = 53,
    SHAD_DARKSHADING = 54,
    SHAD_YEE1 = 55,
    SHAD_YCCT = 56,
    SHAD_ROI = 57,
    E_SHAD_ISP_BLKMAX = 58,
} ISP_SHAD_ENUM;

typedef enum
{
    E_SHAD_SEG0 = 1,
    E_SHAD_SEG1 = 2,
    E_SHAD_SEG2 = 4,
    E_SHAD_SEG3 = 8,
    E_SHAD_SEG4 = 16,
    E_SHAD_SEG_MAX = 17,
} ISP_SEG_ENUM;

typedef struct
{
} SclIqShd_t;

typedef struct
{
    HalIspRegShadow_t Shd __attribute__((aligned(4)));
    HalIspRegShadowPerFrame_t ShdPerFrame __attribute__((aligned(1)));
    u8 dirty[58];
    u8 dirtyShd[58];
} __attribute__((aligned(4))) DrvIspShd_t;

typedef struct
{
    SclIqShd_t Shd;
    u8 dirty[0];
    u8 dirtyShd[0];
} DrvSclShd_t;

typedef struct
{
    MLoadLoayut_t Shd __attribute__((aligned(16)));
    u8 dirty[12];
    u8 dirtyShd[12];
} __attribute__((aligned(16))) DrvMloadShd_t;

#endif
