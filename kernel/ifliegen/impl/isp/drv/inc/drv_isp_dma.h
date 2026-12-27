#ifndef _DRV_ISP_DMA_H_
#define _DRV_ISP_DMA_H_


#include "cam_os_wrapper.h"
#include "isp_sys_common.h"
#include "isp_sys_datatype.h"

typedef enum
{
    E_ISP_DMA_STORE_NODE_WDMA = 0,
    E_ISP_DMA_STORE_NODE_ISPOUT = 1,
    E_ISP_DMA_STORE_NODE_RGBIR_IR_ONLY = 2,
} ISP_DmaStoreNode_e;

typedef enum
{
    E_ISP_DMA_FETCH_NODE_RDMA = 0,
} ISP_DmaFetchNode_e;

typedef enum
{
    E_ISP_DMA_TRIGGER_MODE_NONE = 0,
    E_ISP_DMA_TRIGGER_MODE_AUTO = 1,
    E_ISP_DMA_TRIGGER_MODE_SW = 2,
    E_ISP_DMA_TRIGGER_MODE_SYNC1 = 3,
    E_ISP_DMA_TRIGGER_MODE_SYNC2 = 4,
    E_ISP_DMA_TRIGGER_MODE_INVALID = 5,
} ISP_DmaTriggerMode_e;

typedef enum
{
    E_ISP_DMA_FIFO_MODE_NONE = 0,
    E_ISP_DMA_FIFO_MODE_LOOP = 1,
    E_ISP_DMA_FIFO_MODE_ONESHOT = 2,
    E_ISP_DMA_FIFO_MODE_INVALID = 3,
} ISP_DmaFifoMode_e;

typedef enum
{
    E_ISP_DMA_PACK_MODE_NONE = 0,
    E_ISP_DMA_PACK_MODE_8 = 1,
    E_ISP_DMA_PACK_MODE_10 = 2,
    E_ISP_DMA_PACK_MODE_16 = 3,
    E_ISP_DMA_PACK_MODE_12 = 4,
    E_ISP_DMA_PACK_MODE_32 = 5,
    E_ISP_DMA_PACK_MODE_40 = 6,
    E_ISP_DMA_PACK_MODE_64 = 7,
    E_ISP_DMA_PACK_MODE_48 = 8,
    E_ISP_DMA_PACK_MODE_30 = 9,
    E_ISP_DMA_PACK_MODE_36 = 10,
    E_ISP_DMA_PACK_MODE_INVALID = 11,
} ISP_DmaPackMode_e;

typedef enum
{
    E_ISP_DMA_TYPE_TNR = 0,
    E_ISP_DMA_TYPE_DNR = 1,
    E_ISP_DMA_TYPE_WDR = 2,
    E_ISP_DMA_TYPE_ROT = 3,
    E_ISP_DMA_TYPE_IMG = 4,
    E_ISP_DMA_TYPE_WDMA_GRP0 = 5,
    E_ISP_DMA_TYPE_WDMA_GRP1 = 6,
    E_ISP_DMA_TYPE_WDMA_GRP2 = 7,
    E_ISP_DMA_TYPE_WDMA_GRP3 = 8,
    E_ISP_DMA_TYPE_RDMA_GRP0 = 9,
    E_ISP_DMA_TYPE_RDMA_GRP1 = 10,
    E_ISP_DMA_TYPE_RDMA_GRP2 = 11,
    E_ISP_DMA_TYPE_RDMA_GRP3 = 12,
    E_ISP_DMA_TYPE_AI = 13,
} ISP_DmaType_e;

typedef struct
{
    ISP_DmaTriggerMode_e trigger_md;
    ISP_DmaFifoMode_e fifo_mode;
    ISP_CrcMode_e crc_mode;
    u16 reg_fifo_nums;
    u16 reg_fifo_size;
    u16 reg_fifo_start;
    u16 reg_width;
    u16 reg_height;
    u16 reg_pitch;
    u16 reg_width_pixels;
    u32 reg_addr;
} ISP_UdmaBasicAttr_t;

typedef struct
{
    ISP_DmaPackMode_e pack_mode;
    bool pack_lsb;
    u8 reg_sensor_format;
    u16 reg_reqth;
    u16 reg_size;
    u16 reg_qosth;
    u16 reg_size_max;
    u16 reg_reqmax;
    u16 reg_irqlinex;
    u16 reg_startx;
} ISP_UdmaAdvanceAttr_t;

typedef struct
{
    bool enable;
    u16 reg_vs_sel;
    u16 reg_imgwm1;
} ISP_UdmaFbcdAttr_t;

typedef struct
{
    bool enable;
    u16 mode;
    u16 reg_holdext;
    u16 reg_linesm1;
    u16 reg_r2w_mode;
    u16 reg_pitch;
    u16 reg_height;
    u32 reg_addr;
} ISP_UdmaRingModeAttr_t;

typedef struct
{
    bool reset;
    bool resetMiu;
    ISP_DmaType_e dmaType;
    u32 resetFlag;
} ISP_UdmaResetAttr_t;

typedef union
{
    ISP_UdmaFbcdAttr_t fbcd;
} ISP_UdmaCompressAttr_u;

typedef struct
{
    ISP_CompressMode_e compressMode;
    ISP_UdmaBasicAttr_t basicAttr;
    ISP_UdmaAdvanceAttr_t advanceAttr;
    ISP_UdmaCompressAttr_u compressAttr;
    ISP_UdmaRingModeAttr_t ringAttr;
    ISP_UdmaResetAttr_t resetAttr;
} ISP_UdmaAttr_t;

typedef struct
{
    ISP_CompressMode_e compressMode;
    ISP_PixelFormat_e format;
    u32 x;
    u32 y;
    u32 width;
    u32 height;
    bool crop;
    u32 yuvOrder;
    u32 yuvMode;
    bool swapYC;
    bool swapUV;
    u32 stride[3];
} ISP_Dma420Attr_t;

#endif
