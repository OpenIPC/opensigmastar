#ifndef _DRV_VIF_COMMON_H_
#define _DRV_VIF_COMMON_H_

typedef struct MI_SYS_WindowRect_s MI_SYS_WindowRect_t;
typedef struct MI_SYS_WindowSize_s MI_SYS_WindowSize_t;
typedef struct DRV_VIF_FramesInfo_s VifFramesInfo_t;

#include "cam_os_wrapper.h"
#include "drv_vif_datatype.h"
#include "drv_vif_virt.h"
#include "hal_vif_datatype_pub.h"
#include "mi_sys_datatype.h"

typedef MI_SYS_WindowRect_t WINDOW_RECT;

typedef MI_SYS_WindowSize_t WINDOW_SIZE;

typedef MI_SYS_CompressMode_e COMPRESS_MODE;

typedef MI_SYS_DataPrecision_e DATA_PRECISION;

typedef struct
{
    VifSensorPixelBitShift_e pixel_shift;
    VifSensorBitMode_e bit_mode;
    DATA_PRECISION pixel_width;
} VifChnFormat_t;

typedef struct
{
    VifChnFormat_t format;
    u32 maskChnBit;
    WINDOW_RECT crop_rect;
    u32 fps;
    u64 data_rate;
    u8 li_ch_en;
    VifGroupSource_e source;
    VifSubdevIsrStat_t chn_stat;
    switch_cmds_t mux_check_list;
} VifChnParams_t;

typedef struct
{
    VifAFifoType_e afifo_type;
    VifAfifoTransMode_e transfer_mode;
    u32 src_grp_id;
    u32 src_chn_id;
    u32 merge_en;
    u64 ffcnt;
    u64 ffTimeStamp;
} VifAfifoParams_t;

typedef struct
{
    WINDOW_RECT crop_rect;
    u32 src_afifo_id;
    u32 src_chn_id;
    u8 y2b_en;
    u8 h_down_en;
    u32 grp_buff_size;
} VifPipeParams_t;

typedef struct
{
    u32 src_pipe_id;
    u32 src_fifo_id;
    COMPRESS_MODE compress;
    WINDOW_SIZE size;
    VifSensorFormat_e data_presion;
    VifWdmaFifoBuffInfo_t *grp_wff_info;
    VifSubdevIsrStat_t wdma_stat;
    u32 fifo_num;
    VifFramesInfo_t info_fifo;
} VifWdmaParams_t;

typedef struct
{
    u32 vif_pipe_id;
} VifIspParams_t;

typedef struct
{
    u32 vif_pipe_id;
} VifSclParams_t;

typedef struct
{
    u32 vif_pipe_id;
    VifSubdevIsrStat_t sta_stat;
} VifStaParams_t;

#endif
