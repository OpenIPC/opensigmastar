#ifndef _IMPL_VIF_DRV_INC_DRV_VIF_COMMON_H_
#define _IMPL_VIF_DRV_INC_DRV_VIF_COMMON_H_

#include "../../hal/chip/iford/hal_vif_datatype.h"
#include "../../hal/pub/hal_vif_datatype_pub.h"
#include "cam_os_wrapper.h"
#include "mi_sys_datatype.h"

typedef MI_SYS_WindowRect_t window_rect;

typedef MI_SYS_WindowSize_t window_size;

typedef MI_SYS_CompressMode_e compress_mode;

typedef MI_SYS_DataPrecision_e data_precision;

typedef struct
{
    VifSensorPixelBitShift_e pixel_shift;
    VifSensorBitMode_e bit_mode;
    data_precision pixel_width;
} chn_format_t;

typedef struct
{
    struct CamOsListHead_t check_list;
    u64 check_key;
} vif_virt_list_t;

typedef struct
{
    chn_format_t format;
    window_rect crop_rect;
    u32 fps;
    u64 data_rate;
    u8 li_ch_en;
    VifGroupSource_e source;
    subdev_isr_stat_t chn_stat;
} chn_params;

typedef struct
{
    VifAFifoType_e afifo_type;
    VifAfifoTransMode_e transfer_mode;
    u32 src_grp_id;
    u32 src_chn_id;
    u32 merge_en;
    u64 ffcnt;
    u64 ffTimeStamp;
} afifo_params;

typedef struct
{
    window_rect crop_rect;
    u32 src_afifo_id;
    u32 src_chn_id;
    u8 y2b_en;
    u8 h_down_en;
    u32 grp_buff_size;
} pipe_params;

typedef struct
{
    u32 src_pipe_id;
    u32 src_fifo_id;
    compress_mode compress;
    window_size size;
    VifSensorFormat_e data_presion;
    WdmaFifoBuffInfo_t *grp_wff_info;
    VifFramePts_t vifPtsCalc;
    subdev_isr_stat_t wdma_stat;
    u32 fifo_num;
} wdma_params;

typedef struct
{
    u32 vif_pipe_id;
} isp_params;

#endif
