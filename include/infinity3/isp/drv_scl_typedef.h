#ifndef _DRV_SCL_TYPEDEF_H_
#define _DRV_SCL_TYPEDEF_H_

#include "mdrv_vip_io_i3_st.h"
#include "iq_struct.h"
#include "MsTypes.h"

struct __scl_handle_t;

typedef enum
{
    ICP_FROM_MEM = 0,
    ICP_FROM_SENSOR = 1,
    MVOP_FROM_MEM = 2,
} SCLSRC_SEL_e;

typedef enum
{
    MVOP_MVD = 0,
    MVOP_HVD = 1,
} MVOP_SEL_e;

typedef enum
{
    MVOP_FM_YC420_PLANNAR = 0,
    MVOP_FM_YUV422 = 1,
} SCL_MVOP_SRCFORMAT_e;

typedef enum
{
    MVOP_SRC_MVD = 0,
    MVOP_SRC_HVD = 1,
} SCL_MVOP_SRCFROM_e;

typedef enum
{
    SCLSRC_MVD = 0,
    SCLSRC_HVD = 1,
    SCLSRC_NO_HW = 2,
} SCLSRC_FROM_e;

typedef enum
{
    SCLSRC_YUV422_SENSOR = 0,
    SCLSRC_YUV422 = 1,
    SCLSRC_YUV422_SWAPYC = 2,
    SCLSRC_YUV422_SWAPUV = 3,
    SCLSRC_YUV422_YV12 = 4,
    SCLSRC_YUV422_PACKED = 5,
    SCLSRC_YUV420_MVOP = 6,
    SCLSRC_YUV420_YV12 = 7,
    SCLSRC_YUV420_NV12 = 8,
    SCLSRC_YUV420_NV12_SWAPUV = 9,
    SCLSRC_RGB565 = 10,
    SCLSRC_RGB888 = 11,
    SCLSRC_RGB888_SWAP = 12,
    SCLSRC_ARGB8888_RGB = 13,
    SCLSRC_ARGB8888_RGB_SWAP = 14,
    SCLSRC_ARGB8888_A = 15,
    SCLSRC_A8 = 16,
    SCLSRC_ARGB8888_A_SWAP = 17,
    SCLSRC_NOT_SUPPORT = 18,
} SCLSRC_FORMAT_e;

typedef enum
{
    ROT_ANGLE_0 = 0,
    ROT_ANGLE_90 = 1,
    ROT_ANGLE_180 = 2,
    ROT_ANGLE_270 = 3,
} ROTATEANGLE_e;

typedef enum
{
    SCLDST_RGB565 = 0,
    SCLDST_RGB888 = 1,
    SCLDST_A8 = 2,
    SCLDST_DYUV422 = 3,
    SCLDST_HWYUV420_FRAME = 4,
    SCLDST_HWYUV420_ROW = 5,
    SCLDST_JPEYUV422_FRAME = 6,
    SCLDST_JPEYUV422_ROW = 7,
    SCLDST_SWYUV420 = 8,
    SCLDST_3D_PANEL_RGB565 = 9,
    NOT_SUPPORT = 10,
} SCLDST_FMT_TYPEe;

typedef enum
{
    LBW_OFF = 0,
    LBW_ON = 1,
} LBW_ONOFF_e;

typedef enum
{
    SPM_OFF = 0,
    SPM_AUTO_ROW = 1,
    SPM_VMQ_LINE = 2,
    SPM_VMQ_RING = 3,
    SPM_JPEG = 4,
    SPM_SKIP_ALWAYS = 5,
    SPM_MANUAL_ROW = 6,
    SPM_OFF_FIRE_BY_DYNSCL = 7,
} SCLSRC_SpecialMode_e;

typedef enum
{
    SCL_BURST_L4 = 0,
    SCL_BURST_L8 = 1,
    SCL_BURST_L16 = 2,
} SCL_BURSTMODE_e;

typedef struct
{
    ST_IOCTL_VIP_LDC_CONFIG vip_ldc;
    char *dmappath;
    char *horpath;
    char *verpath;
} IQVIP_LDC_CFG;

typedef struct
{
    ST_IOCTL_VIP_NLM_CONFIG vip_nlm;
    ST_IOCTL_VIP_NLM_SRAM_CONFIG stSRAM;
} __attribute__((packed)) IQVIP_NLM_CFG;

typedef struct
{
    ST_IOCTL_VIP_FCC_CONFIG vip_fcc;
} IQVIP_FCC_CFG;

typedef struct
{
    ST_IOCTL_VIP_IHC_CONFIG vip_ihc;
    ST_IOCTL_VIP_IHCICC_CONFIG vip_ihcicc;
} __attribute__((packed)) IQVIP_IHC_CFG;

typedef struct
{
    ST_IOCTL_VIP_ICC_CONFIG vip_icc;
} IQVIP_ICC_CFG;

typedef struct
{
    ST_IOCTL_VIP_IBC_CONFIG vip_ibc;
} __attribute__((packed)) IQVIP_IBC_CFG;

typedef struct
{
    ST_IOCTL_VIP_ACK_CONFIG vip_ack;
} IQVIP_ACK_CFG;

typedef struct
{
    ST_IOCTL_VIP_UVC_CONFIG vip_uvc;
} __attribute__((packed)) IQVIP_UVC_CFG;

typedef struct
{
    ST_IOCTL_VIP_LCE_CONFIG vip_lce;
} IQVIP_LCE_CFG;

typedef struct
{
    ST_IOCTL_VIP_DLC_HISTOGRAM_CONFIG vip_hist_cfg;
    ST_IOCTL_VIP_DLC_HISTOGRAM_REPORT vip_hist_repo;
    ST_IOCTL_VIP_DLC_CONFIG vip_dlc_cfg;
} IQVIP_DLC_CFG;

typedef struct
{
    ST_IOCTL_VIP_PEAKING_CONFIG vip_dpk;
} IQVIP_TwoDPK_CFG;

typedef int (*VIP_IQ_Init_Cfg)(struct __scl_handle_t *);
typedef int (*VIP_IQ_MCNR_Cfg)(struct __scl_handle_t *, IQ_MCNR_CFG);
typedef int (*VIP_IQ_NLM_Cfg)(struct __scl_handle_t *, IQVIP_NLM_CFG);
typedef int (*VIP_IQ_XNR_Cfg)(struct __scl_handle_t *, IQ_XNR_CFG);
typedef int (*VIP_IQ_LDC_Cfg)(struct __scl_handle_t *, IQVIP_LDC_CFG);
typedef int (*VIP_IQ_GAMA_A2C_SC_Cfg)(struct __scl_handle_t *, IQ_GAMA_A2C_SC_CFG);
typedef int (*VIP_IQ_CCM_Cfg)(struct __scl_handle_t *, IQ_CCM_CFG);
typedef int (*VIP_IQ_HSV_Cfg)(struct __scl_handle_t *, IQ_HSV_CFG);
typedef int (*VIP_IQ_GAMA_C2A_SC_Cfg)(struct __scl_handle_t *, IQ_GAMA_C2A_SC_CFG);
typedef int (*VIP_IQ_R2Y_Cfg)(struct __scl_handle_t *, IQ_R2Y_CFG);
typedef int (*VIP_IQ_TwoDPK_Cfg)(struct __scl_handle_t *, IQVIP_TwoDPK_CFG);
typedef int (*VIP_IQ_LCE_Cfg)(struct __scl_handle_t *, IQVIP_LCE_CFG);
typedef int (*VIP_IQ_DLC_Cfg)(struct __scl_handle_t *, IQVIP_DLC_CFG);
typedef int (*VIP_IQ_UVC_Cfg)(struct __scl_handle_t *, IQVIP_UVC_CFG);
typedef int (*VIP_IQ_IHC_Cfg)(struct __scl_handle_t *, IQVIP_IHC_CFG);
typedef int (*VIP_IQ_ICC_Cfg)(struct __scl_handle_t *, IQVIP_ICC_CFG);
typedef int (*VIP_IQ_IBC_Cfg)(struct __scl_handle_t *, IQVIP_IBC_CFG);
typedef int (*VIP_IQ_FCC_Cfg)(struct __scl_handle_t *, IQVIP_FCC_CFG);
typedef int (*VIP_IQ_ACK_Cfg)(struct __scl_handle_t *, IQVIP_ACK_CFG);
typedef int (*VIP_IQ_YEE_Cfg)(struct __scl_handle_t *, IQ_YEE_CFG);
typedef int (*VIP_IQ_ACLUT_Cfg)(struct __scl_handle_t *, IQ_ACLUT_CFG);
typedef int (*VIP_IQ_WDR_GBL_Cfg)(struct __scl_handle_t *, IQ_WDR_GBL_CFG);
typedef int (*VIP_IQ_WDR_LOC_Cfg)(struct __scl_handle_t *, IQ_WDR_LOC_CFG);
typedef int (*VIP_IQ_ADJUV_Cfg)(struct __scl_handle_t *, IQ_ADJUV_CFG);
typedef int (*VIP_IQ_MXNR_Cfg)(struct __scl_handle_t *, IQ_MXNR_CFG);
typedef int (*VIP_IQ_YUVGAMA_Cfg)(struct __scl_handle_t *, IQ_YUVGAMA_CFG);
typedef int (*VIP_IQ_YCUVM10_Cfg)(struct __scl_handle_t *, IQ_YCUVM10_CFG);
typedef int (*VIP_IQ_COLORTRANS_Cfg)(struct __scl_handle_t *, IQ_COLORTRANS_CFG);
typedef int (*VIP_IQ_HIST_Cfg)(struct __scl_handle_t *, IQVIP_DLC_CFG);
typedef int (*VIP_IQ_HIST_Get)(struct __scl_handle_t *, ST_IOCTL_VIP_DLC_HISTOGRAM_REPORT *);
typedef int (*SYS_IQ_Get_SensorTemp)(struct __scl_handle_t *, int *);
typedef enum
{
    E_DRV_ID_HVSP1 = 0,
    E_DRV_ID_HVSP2 = 1,
    E_DRV_ID_HVSP3 = 2,
    E_DRV_ID_SCLDMA1 = 3,
    E_DRV_ID_SCLDMA2 = 4,
    E_DRV_ID_SCLDMA3 = 5,
    E_DRV_ID_SCLDMA4 = 6,
    E_DRV_ID_VIP = 7,
    E_DRV_ID_PNL = 8,
    E_DRV_ID_MSYS = 9,
    E_DRV_ID_MEM = 10,
    E_DRV_ID_NUM = 11,
} EN_DRV_ID_TYPE;

struct __scl_handle_t
{
    int version;
    int g_FD[11];
    u32 addr;
    u32 length;
    VIP_IQ_Init_Cfg pVIP_IQ_Init_Cfg;
    VIP_IQ_MCNR_Cfg pVIP_IQ_MCNR_Cfg;
    VIP_IQ_NLM_Cfg pVIP_IQ_NLM_Cfg;
    VIP_IQ_XNR_Cfg pVIP_IQ_XNR_Cfg;
    VIP_IQ_LDC_Cfg pVIP_IQ_LDC_Cfg;
    VIP_IQ_GAMA_A2C_SC_Cfg pVIP_IQ_GAMA_A2C_SC_Cfg;
    VIP_IQ_CCM_Cfg pVIP_IQ_CCM_Cfg;
    VIP_IQ_HSV_Cfg pVIP_IQ_HSV_Cfg;
    VIP_IQ_GAMA_C2A_SC_Cfg pVIP_IQ_GAMA_C2A_SC_Cfg;
    VIP_IQ_R2Y_Cfg pVIP_IQ_R2Y_Cfg;
    VIP_IQ_TwoDPK_Cfg pVIP_IQ_TwoDPK_Cfg;
    VIP_IQ_LCE_Cfg pVIP_IQ_LCE_Cfg;
    VIP_IQ_DLC_Cfg pVIP_IQ_DLC_Cfg;
    VIP_IQ_UVC_Cfg pVIP_IQ_UVC_Cfg;
    VIP_IQ_IHC_Cfg pVIP_IQ_IHC_Cfg;
    VIP_IQ_ICC_Cfg pVIP_IQ_ICC_Cfg;
    VIP_IQ_IBC_Cfg pVIP_IQ_IBC_Cfg;
    VIP_IQ_FCC_Cfg pVIP_IQ_FCC_Cfg;
    VIP_IQ_ACK_Cfg pVIP_IQ_ACK_Cfg;
    VIP_IQ_YEE_Cfg pVIP_IQ_YEE_Cfg;
    VIP_IQ_ACLUT_Cfg pVIP_IQ_ACLUT_Cfg;
    VIP_IQ_WDR_GBL_Cfg pVIP_IQ_WDR_GBL_Cfg;
    VIP_IQ_WDR_LOC_Cfg pVIP_IQ_WDR_LOC_Cfg;
    VIP_IQ_ADJUV_Cfg pVIP_IQ_ADJUV_Cfg;
    VIP_IQ_MXNR_Cfg pVIP_IQ_MXNR_Cfg;
    VIP_IQ_YUVGAMA_Cfg pVIP_IQ_YUVGAMA_Cfg;
    VIP_IQ_YCUVM10_Cfg pVIP_IQ_YCUVM10_Cfg;
    VIP_IQ_COLORTRANS_Cfg pVIP_IQ_COLORTRANS_Cfg;
    VIP_IQ_HIST_Cfg pVIP_IQ_HIST_Cfg;
    VIP_IQ_HIST_Get pVIP_IQ_HIST_Get;
    SYS_IQ_Get_SensorTemp pSYS_IQ_Get_SensorTemp;
};

typedef struct __scl_handle_t scl_handle_t;
typedef struct
{
    SCLSRC_SEL_e eSrcSel;
    u16 SrcWidth;
    u16 SrcHeight;
    u16 SrcPitch[3];
    u8 *pSrcAddr[3];
    u16 SrcRowNum;
    u16 SrcBlankTime;
    SCLSRC_FORMAT_e eSrcFormat;
    MVOP_SEL_e eMVOPSel;
    SCLSRC_SpecialMode_e SMode;
    u8 bSrcUvSwap;
    u8 bSrcYcSwap;
    u8 bSrcRgbSwap;
    u8 bSrcArgbSwap;
    SCLSRC_FROM_e eSRCFrom;
    SCL_MVOP_SRCFORMAT_e eSRC_MVOP_SRCFormat;
    SCL_MVOP_SRCFROM_e eSRC_MVOP_SRCFrom;
    u16 nMVOPStartXOff;
    u16 nMVOPStartYOff;
    u8 nSRC_MVOP_Interlace_En;
    u8 nRangeMapMode_Y_En;
    u8 nRangeMap_scale_y;
    u8 nRangeMapMode_C_En;
    u8 nRangeMap_scale_c;
    u32 nVmqSize;
    u32 VmqHsyncAdj;
    u8 nVmqHsyncAdj;
    u8 *pMVOP_IMI_Buff_Addr;
    u32 nMVOP_IMI_Buff_Size;
} SclSrcCfg_t;

typedef struct
{
    u16 DstWidth;
    u16 DstHeight;
    u16 DstYPitch;
    u8 *pDstAddr0[2];
    u8 *pDstAddr1[2];
    SCLDST_FMT_TYPEe eDstFormat;
    LBW_ONOFF_e eDstLBWFormat;
    u8 SclOnOff;
    u8 nDstBufNum;
    ROTATEANGLE_e SrcRotate;
    u8 *pSclICPRotaeBuff;
    SCL_BURSTMODE_e bSclICPRotateBurstLength;
    u8 bSclICPYV12IMI_En;
    u8 *pSclICPYV12IMIBuff;
    ROTATEANGLE_e DstRotate;
    u8 MirrorEn;
    SCL_BURSTMODE_e eSclDmaLowBWBurstLength;
    u8 bSclDmaLowBWMode_En;
    u8 *pSclDmaLowBWMode_Buff;
    u8 bSclDmaDirectDisp_En;
    u8 bSclDmaBlock_En;
    u8 bSclDmaJPEGRINGMODE_En;
    u8 nSclDmaJPEGRINGMODE_Num;
} SclDstCfg_t;

#endif
