#ifndef _MDRV_ISP_IO_ST_H_
#define _MDRV_ISP_IO_ST_H_

#include "MsTypes.h"

typedef struct
{
    unsigned int id;
    unsigned int rate;
    unsigned int enable;
} isp_ioctl_clock_ctl;

typedef struct
{
    s16 ccm[9];
} __attribute__((packed, aligned(1))) isp_ioctl_ccm_coeff;

typedef struct
{
    u32 flag;
} __attribute__((packed, aligned(1))) isp_ioctl_isp_flag;

typedef struct
{
    u32 mem_id;
    u32 phy_addr;
    u32 blk_offset;
    u32 blk_size;
} __attribute__((packed, aligned(1))) isp_ioctl_mem_info;

typedef struct
{
    u32 img_w;
    u32 img_h;
    u32 blk_w;
    u32 blk_h;
    u32 rot;
} __attribute__((packed, aligned(1))) isp_isr_ae_img_info;

typedef struct
{
    u32 enable;
    u32 dgain;
} __attribute__((packed, aligned(1))) isp_ioctl_ae_dgian;

typedef struct
{
    u32 enable;
} __attribute__((packed, aligned(1))) isp_ioctl_fifo_mask;

typedef struct
{
    u32 skip_cnt;
} __attribute__((packed, aligned(1))) isp_ioctl_trigger_skip_attr;

typedef struct
{
    u32 nSize;
    u32 nRawX;
    u32 nRawY;
    u32 nRawW;
    u32 nRawH;
    u32 nDnrFlag;
} __attribute__((packed, aligned(1))) isp_ioctl_isp_init;

typedef enum
{
    WDMA_SRC_BAYER_RAW = 0,
    WDMA_SRC_ISP_OUTPUT_0 = 1,
    WDMA_SRC_ISP_OUTPUT_1 = 2,
    WDMA_SRC_ISP_VIDEO_STABILIZATION = 3,
} WDMA_SRC;

typedef struct
{
    u32 uSourceSel;
    u32 uBufferPhysAddr;
    WDMA_SRC uReqStatus;
} __attribute__((packed, aligned(1))) WDMA_CFG;

typedef struct
{
    u32 bActive;
    u32 u4FrameCnt;
    u32 bIspInputEnable;
    u32 u4OBCInValid;
    u32 u4OBC_a;
    u32 u4OBC_b;
    u32 uIspStatusSet;
    u32 uIspStatusReport;
    WDMA_CFG wdma_cfg;
} __attribute__((packed, aligned(1))) FRAME_STATE;

typedef struct
{
    u32 u32IspInt1;
    u32 u32IspInt2;
    u32 u32IspInt3;
} __attribute__((packed, aligned(1))) ISP_INTERRUPTS_STATE;

#endif
