#ifndef _DRV_SCL_H_
#define _DRV_SCL_H_

#include <pthread.h>
#include "mdrv_vip_io_i3_st.h"
#include "iq_struct.h"
#include "drv_scl_typedef.h"
#include "drv_scl_top.h"
#include "MsTypes.h"

struct __scl_hal_handle_t;

typedef enum
{
    MEMSIZE_BACKLIGHT = 0,
    MEMSIZE_SIE = 1,
    MEMSIZE_BRIGHT = 2,
    MEMSIZE_CONTRAST = 3,
    MEMSIZE_PEAK = 4,
    MEMSIZE_BLE = 5,
    MEMSIZE_WLE = 6,
    MEMSIZE_FCC = 7,
    MEMSIZE_IHC = 8,
    MEMSIZE_IBC = 9,
    MEMSIZE_ICC = 10,
    MEMSIZE_DLC = 11,
    MEMSIZE_TOTAL_SPM_OFF = 12,
    MEMSIZE_TOTAL_AUROROW = 13,
    MEMSIZE_TOTAL_MANUAL_ROW = 14,
    MEMSIZE_TOTAL_JPEG_MODE = 15,
    MEMSIZE_TOTAL_VMQ_LINE_MODE = 16,
    MEMSIZE_TOTAL_VMQ_RING_MODE = 17,
    MEMSIZE_TOTAL_SPM_OFF_FIRE_BY_DYNSCL = 18,
    MEMSIZE_COLOR_INIT_BY_TABLE = 19,
    MEMSIZE_COLOR_INIT_BYPASS = 20,
    MEMSIZE_COLOR_INIT_ENABLE = 21,
} SclMemSizeOpt_e;

typedef enum
{
    ONOFF_SCL0 = 0,
    ONOFF_SCL1 = 1,
    ONOFF_MVOP = 2,
    ONOFF_ICP = 3,
    ONOFF_SCLCTRL_FF0 = 4,
    ONOFF_SCLCTRL_FF1 = 5,
    ONOFF_ALL = 6,
} SCL_ONOFF_OPT_e;

typedef enum
{
    SCL_STA_MVOPTOSCL0 = 0,
    SCL_STA_MVOPTOSCL1 = 1,
    SCL_STA_MVOPTOSCL0SCL1 = 2,
    SCL_STA_ICPTOSCL0 = 3,
    SCL_STA_ICPTOSCL1 = 4,
    SCL_STA_ICPTOSCL0SCL1 = 5,
    SCL_STA_DMARTOSCL0 = 6,
    SCL_STA_DMARTOSCL1 = 7,
    SCL_STA_SCL0 = 8,
    SCL_STA_SCL1 = 9,
    SCL_STA_ALL = 10,
} SCL_STATUS_OPT_e;

typedef enum
{
    SCL_0 = 0,
    SCL_1 = 1,
    SCL_0and1 = 2,
} SCL_0or1_e;

typedef enum
{
    SCL_ICP = 0,
    SCL_MVOP = 1,
    SCL_DMAR = 2,
    SCL_DMAR1 = 3,
} SCL_IcporMvop_e;

typedef enum
{
    SCL_NONE = 0,
    SCL_IDLE = 1,
    SCL_USED = 2,
} SCL_Status_e;

struct _SCL_CHECK_DST_ADDR_
{
    SCLDST_FORMAT_e eDSTFormat;
    u32 nDstBaseAddr;
};

typedef struct _SCL_CHECK_DST_ADDR_ SCL_CHECK_DSTADDR_t;
struct _SCL_CHECK_DST_WH_
{
    SCLDST_FORMAT_e eDSTFormat;
    u16 nDST_Width;
    u16 nDST_Height;
};

typedef struct _SCL_CHECK_DST_WH_ SCL_CHECK_DSTWH_t;
struct _SCL_CHECK_SRC_ADDR_
{
    SCLSRC_FORMAT_e eSrcFormat;
    SCLSRC_SpecialMode_e eSpecialMode;
    u32 nSrcBaseAddr[3];
};

typedef struct _SCL_CHECK_SRC_ADDR_ SCL_CHECK_SRCADDR_t;
struct _SCL_CHECK_SRC_PITCH_
{
    SCLSRC_FORMAT_e eSrcFormat;
    SCLSRC_SpecialMode_e eSpecialMode;
    u16 nSrcPitch[3];
};

typedef struct _SCL_CHECK_SRC_PITCH_ SCL_CHECK_SRCPITCH_t;
struct _SCL_CHECK_SRC_WH_
{
    SCLSRC_FORMAT_e eSrcFormat;
    u16 nSRC_Width;
    u16 nSRC_Height;
};

typedef struct _SCL_CHECK_SRC_WH_ SCL_CHECK_SRCWH_t;
typedef enum
{
    SCL_IRQ_SENSORVSYNC = 0,
    SCL_IRQ_SRC_TOSENSORFIFOFULL = 1,
    SCL_IRQ_SRC_BUSYRISINGEDGE = 2,
    SCL_IRQ_SRC_BUSYFALLINGEDGE = 3,
    SCL_IRQ_SRC_SENSORHCNTWRONG = 4,
    SCL_IRQ_SRC_DISABLEFRAME = 5,
    SCL_IRQ_SRC_READFINISHFROMMIU = 6,
    SCL_IRQ_SRC_CLEARBUFFER1 = 7,
    SCL_IRQ_SRC_CLEARBUFFER0 = 8,
    SCL_IRQ_DST0_FRAME_DONE = 9,
    SCL_IRQ_DST1_FRAME_DONE = 10,
    SCL_IRQ_DST0_ALL = 11,
    SCL_IRQ_DST1_ALL = 12,
    SCL_IRQ_DST_ROW_DONE = 13,
    SCL_IRQ_DST_VSTART = 14,
} SCL_IRQ_e;

typedef enum
{
    SCL_SRCISR = 0,
    SCL_DSTISR = 1,
} SCL_ISR_OPT_e;

typedef enum
{
    SCL_STA_READY = 0,
    SCL_STA_BUSY = 1,
} SCL_STATUS_e;

typedef enum
{
    JPD2ICP_NOBUF_VALID = 0,
    JPD2ICP_BUF0_VALID = 2,
    JPD2ICP_BUF0_BUF1_VALID = 3,
    JPD2ICP_STRANGE_VALUE = 4,
} JPD2ICP_STATUS_e;

typedef enum
{
    SCL_CLK_ON = 0,
    SCL_CLK_OFF = 1,
} SCL_CLK_ONOFF_e;

typedef enum
{
    SCL_DST_BURST_L4 = 0,
    SCL_DST_BURST_L8 = 1,
    SCL_DST_BURST_L16 = 2,
} SCL_DST_BURSTMODE_e;

typedef enum
{
    TYPE_THREAD_ID_SclDst0 = 0,
    TYPE_THREAD_ID_SclDst1 = 1,
    TYPE_SCLDST_IRQ_FD_0 = 2,
    TYPE_SCLDST_IRQ_FD_1 = 3,
} SCLIRQ_SAVEVAR_e;

typedef enum
{
    SCL_IRQTHR_STOP = 0,
    SCL_IRQTHR_RUN = 1,
} SCL_IRQ_THR_STA_e;

typedef enum
{
    SRC_ROT_CW0 = 0,
    SRC_ROT_CW90 = 1,
    SRC_ROT_CW180 = 2,
    SRC_ROT_CW270 = 3,
} SCLSRC_ROTATEMODE_e;

typedef enum
{
    SCL_ICP_ROTATE = 0,
    SCL_ICP_YV12_IMI = 1,
    SCL_SCLDMA_LOWBW = 2,
} SCL_IMIUSAGE_e;

struct _SCL_GetBUFFERUSAGE_
{
    SCL_IMIUSAGE_e eIMIUsageMode;
    SCLSRC_FORMAT_e eSRCFormat;
    SCLDST_FORMAT_e eDSTFormat;
    SCL_BURSTMODE_e nBurstlength;
    u16 nHtotal;
};

typedef struct _SCL_GetBUFFERUSAGE_ SclGetBufferUsage_t;
struct _MVOP_GetBUFFERUSAGE_
{
    SCLSRC_ROTATEMODE_e eSRCRotate;
    u8 nSRC_MVOP_Interlace_En;
    u16 nSRC_Width;
    u16 nSRC_Height;
};

typedef struct _MVOP_GetBUFFERUSAGE_ MVOPGetBufferUsage_t;
struct _SCL_USAGE_
{
    SCL_IcporMvop_e eSclSrcType;
    SCL_Status_e eSclStatus;
};

typedef struct _SCL_USAGE_ SCLUsage_t;
struct _SCL_CONFIG_
{
    SCLUsage_t tSCLUsage[2];
    SCL_0or1_e eScl0Or1;
    u16 nSRC_XOff;
    u16 nSRC_YOff;
    u16 nSRC_Width;
    u16 nSRC_Height;
    u16 nSRC_Pitch[3];
    u8 *p8SRC_Addr[3];
    SCLSRC_ROTATEMODE_e eSRC_Rotate;
    u16 nSRC_RowNum;
    u16 nSRC_BlankTime;
    SCLSRC_FORMAT_e eSRCFormat;
    SCLSRC_SpecialMode_e eSpecialMode;
    SCL_MVOP_SRCFORMAT_e eSRC_MVOP_SRCFormat;
    SCL_MVOP_SRCFROM_e eSRC_MVOP_SRCFrom;
    u8 nSRC_MVOP_Interlace_En;
    u8 nSRC_MVOP_field_bottom_En;
    u8 nRangeMapMode_Y_En;
    u8 nRangeMap_scale_y;
    u8 nRangeMapMode_C_En;
    u8 nRangeMap_scale_c;
    u16 nDST_Width;
    u16 nDST_Height;
    u16 nDST_YPitch;
    u16 nDST_CPitch;
    u8 *pDST_Add0[3];
    u8 *pDST_Add1[2];
    SCLDST_FORMAT_e eDSTFormat;
    SCL_OUT_MODE_e eSCLutMode;
    SCL_TOP_ROT_e eSCLutRot;
    SCL_TOP_MIR_e eSCLutMir;
    SCLDST_LBW_FORMAT_e eDST_LBWFormat;
    SCL_ONOFF_e eSCL_OnOff;
    SCLSRC_ROTATEMODE_e eSCL_SRCRotate;
    u8 *pSCL_ICPRotaeBuff;
    SCL_BURSTMODE_e bSCL_ICPRotateBurstLength;
    u8 bSCL_ICPYV12IMI_En;
    u8 *pSCL_ICPYV12IMIBuff;
    u8 bSCLDMA_LowBWMode_En;
    u8 *pSCLDMA_LowBWMode_Buff;
    SCL_BURSTMODE_e eSCLDMA_LowBWBurstLength;
    u8 bSCLDMA_DirectDisp_En;
    u8 bSCLDMA_Block_En;
    u8 bSCLDMA_JPEGRINGMODE_En;
    u8 nSCLDMA_JPEGRINGMODE_Num;
    u8 bSCLDMA_3DMode_En;
    SCLTOP_3D_LR_FRAME_e e3D_LRFrameSelect;
    u8 nDstBufNum;
    SCL_UPDATE_TYPE_e eUpdateType;
    SCL_FIRE_TYPE_e eFireType;
    u32 *pMenu_Addr;
    u16 nMenuMemSize;
    u16 nMenuRegNum;
    u32 nVmqSize;
    u32 VmqHsyncAdj;
    u8 nVmqHsyncAdj;
    u8 *pMVOP_IMI_Buff_Addr;
    u32 nMVOP_IMI_Buff_Size;
    u8 bSCLDMA_Dither_OFF;
    SclDstCfg_t DstCfg[2];
};

typedef struct _SCL_CONFIG_ SCL_CONFIG_t;
struct _SCL_CHECKSIZE_
{
    u16 nMenuMemSize;
    SCLSRC_SpecialMode_e eSpecialMode;
};

typedef struct _SCL_CHECKSIZE_ SCL_CHECKSIZE_t;
struct _SCL_CLK_CTRL_
{
    SCL_CLK_ONOFF_e eOnOff;
    SCL_CLK_OPT_e eOPT;
};

typedef struct _SCL_CLK_CTRL_ SCL_CLK_CTRL_t;
struct _SCL_IRQ_VAR_
{
    pthread_t tTh_SclDstIrq0;
    pthread_t tTh_SclDstIrq1;
    int SCLDST_IRQ_FD_0;
    int SCLDST_IRQ_FD_1;
};

typedef struct _SCL_IRQ_VAR_ SclIrqVar_t;
struct _SCL_3To1_
{
    SCL_OUT_MODE_e eMode;
    SCL_TOP_ROT_e eRot;
    SCL_TOP_MIR_e eMir;
};

typedef struct _SCL_3To1_ SCL_3To1_t;
typedef int (*Hal_IQ_HIST_Cfg)(struct __scl_hal_handle_t *, IQVIP_DLC_CFG);
typedef int (*Hal_IQ_HIST_Get)(struct __scl_hal_handle_t *, ST_IOCTL_VIP_DLC_HISTOGRAM_REPORT *);
typedef int (*Hal_IQ_Get_SensorTemp)(struct __scl_hal_handle_t *, int *);
typedef int (*Hal_IQ_Scl_Init_Cfg)(struct __scl_hal_handle_t *);
typedef int (*Hal_IQ_MCNR_Cfg)(struct __scl_hal_handle_t *, IQ_MCNR_CFG);
typedef int (*Hal_IQ_NLM_Cfg)(struct __scl_hal_handle_t *, IQVIP_NLM_CFG);
typedef int (*Hal_IQ_XNR_Cfg)(struct __scl_hal_handle_t *, IQ_XNR_CFG);
typedef int (*Hal_IQ_LDC_Cfg)(struct __scl_hal_handle_t *, IQVIP_LDC_CFG);
typedef int (*Hal_IQ_GAMA_A2C_SC_Cfg)(struct __scl_hal_handle_t *, IQ_GAMA_A2C_SC_CFG);
typedef int (*Hal_IQ_CCM_Cfg)(struct __scl_hal_handle_t *, IQ_CCM_CFG);
typedef int (*Hal_IQ_HSV_Cfg)(struct __scl_hal_handle_t *, IQ_HSV_CFG);
typedef int (*Hal_IQ_GAMA_C2A_SC_Cfg)(struct __scl_hal_handle_t *, IQ_GAMA_C2A_SC_CFG);
typedef int (*Hal_IQ_R2Y_Cfg)(struct __scl_hal_handle_t *, IQ_R2Y_CFG);
typedef int (*Hal_IQ_TwoDPK_Cfg)(struct __scl_hal_handle_t *, IQVIP_TwoDPK_CFG);
typedef int (*Hal_IQ_LCE_Cfg)(struct __scl_hal_handle_t *, IQVIP_LCE_CFG);
typedef int (*Hal_IQ_DLC_Cfg)(struct __scl_hal_handle_t *, IQVIP_DLC_CFG);
typedef int (*Hal_IQ_UVC_Cfg)(struct __scl_hal_handle_t *, IQVIP_UVC_CFG);
typedef int (*Hal_IQ_IHC_Cfg)(struct __scl_hal_handle_t *, IQVIP_IHC_CFG);
typedef int (*Hal_IQ_ICC_Cfg)(struct __scl_hal_handle_t *, IQVIP_ICC_CFG);
typedef int (*Hal_IQ_IBC_Cfg)(struct __scl_hal_handle_t *, IQVIP_IBC_CFG);
typedef int (*Hal_IQ_FCC_Cfg)(struct __scl_hal_handle_t *, IQVIP_FCC_CFG);
typedef int (*Hal_IQ_ACK_Cfg)(struct __scl_hal_handle_t *, IQVIP_ACK_CFG);
typedef int (*Hal_IQ_YEE_Cfg)(struct __scl_hal_handle_t *, IQ_YEE_CFG);
typedef int (*Hal_IQ_ACLUT_Cfg)(struct __scl_hal_handle_t *, IQ_ACLUT_CFG);
typedef int (*Hal_IQ_WDR_GBL_Cfg)(struct __scl_hal_handle_t *, IQ_WDR_GBL_CFG);
typedef int (*Hal_IQ_WDR_LOC_Cfg)(struct __scl_hal_handle_t *, IQ_WDR_LOC_CFG);
typedef int (*Hal_IQ_ADJUV_Cfg)(struct __scl_hal_handle_t *, IQ_ADJUV_CFG);
typedef int (*Hal_IQ_MXNR_Cfg)(struct __scl_hal_handle_t *, IQ_MXNR_CFG);
typedef int (*Hal_IQ_YUVGAMA_Cfg)(struct __scl_hal_handle_t *, IQ_YUVGAMA_CFG);
typedef int (*Hal_IQ_YCUVM10_Cfg)(struct __scl_hal_handle_t *, IQ_YCUVM10_CFG);
typedef int (*Hal_IQ_COLORTRANS_Cfg)(struct __scl_hal_handle_t *, IQ_COLORTRANS_CFG);
struct __scl_hal_handle_t
{
    int version;
    Hal_IQ_Scl_Init_Cfg pHal_IQ_Scl_Init_Cfg;
    Hal_IQ_MCNR_Cfg pHal_IQ_MCNR_Cfg;
    Hal_IQ_NLM_Cfg pHal_IQ_NLM_Cfg;
    Hal_IQ_XNR_Cfg pHal_IQ_XNR_Cfg;
    Hal_IQ_LDC_Cfg pHal_IQ_LDC_Cfg;
    Hal_IQ_GAMA_A2C_SC_Cfg pHal_IQ_GAMA_A2C_SC_Cfg;
    Hal_IQ_CCM_Cfg pHal_IQ_CCM_Cfg;
    Hal_IQ_HSV_Cfg pHal_IQ_HSV_Cfg;
    Hal_IQ_GAMA_C2A_SC_Cfg pHal_IQ_GAMA_C2A_SC_Cfg;
    Hal_IQ_R2Y_Cfg pHal_IQ_R2Y_Cfg;
    Hal_IQ_TwoDPK_Cfg pHal_IQ_TwoDPK_Cfg;
    Hal_IQ_LCE_Cfg pHal_IQ_LCE_Cfg;
    Hal_IQ_DLC_Cfg pHal_IQ_DLC_Cfg;
    Hal_IQ_UVC_Cfg pHal_IQ_UVC_Cfg;
    Hal_IQ_IHC_Cfg pHal_IQ_IHC_Cfg;
    Hal_IQ_ICC_Cfg pHal_IQ_ICC_Cfg;
    Hal_IQ_IBC_Cfg pHal_IQ_IBC_Cfg;
    Hal_IQ_FCC_Cfg pHal_IQ_FCC_Cfg;
    Hal_IQ_ACK_Cfg pHal_IQ_ACK_Cfg;
    Hal_IQ_YEE_Cfg pHal_IQ_YEE_Cfg;
    Hal_IQ_ACLUT_Cfg pHal_IQ_ACLUT_Cfg;
    Hal_IQ_WDR_GBL_Cfg pHal_IQ_WDR_GBL_Cfg;
    Hal_IQ_WDR_LOC_Cfg pHal_IQ_WDR_LOC_Cfg;
    Hal_IQ_ADJUV_Cfg pHal_IQ_ADJUV_Cfg;
    Hal_IQ_MXNR_Cfg pHal_IQ_MXNR_Cfg;
    Hal_IQ_YUVGAMA_Cfg pHal_IQ_YUVGAMA_Cfg;
    Hal_IQ_YCUVM10_Cfg pHal_IQ_YCUVM10_Cfg;
    Hal_IQ_COLORTRANS_Cfg pHal_IQ_COLORTRANS_Cfg;
    Hal_IQ_HIST_Cfg pHal_IQ_HIST_Cfg;
    Hal_IQ_HIST_Get pHal_IQ_HIST_Get;
    Hal_IQ_Get_SensorTemp pHal_IQ_Get_SensorTemp;
    scl_handle_t *scl_drv;
};

typedef struct __scl_hal_handle_t scl_hal_handle_t;
u32 scl_handle_init(void *handle, scl_hal_handle_t *scl_hal);
u32 scl_handle_release(void *phandle);

#endif
