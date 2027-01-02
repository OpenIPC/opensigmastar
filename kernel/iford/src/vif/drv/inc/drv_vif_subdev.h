#ifndef _IMPL_VIF_DRV_INC_DRV_VIF_SUBDEV_H_
#define _IMPL_VIF_DRV_INC_DRV_VIF_SUBDEV_H_

#include "../../hal/pub/hal_vif_datatype_pub.h"
#include "../pub/drv_vif_datatype.h"
#include "cam_os_wrapper.h"
#include "drv_vif_common.h"
#include "drv_vif_device.h"

typedef struct VifDevice_s VifDevice_t;

struct VifSubdev_s
{
    struct CamOsListHead_t list_node;
    CamOsSpinlock_t lock;
    u32 refcnt;
    u32 subdev_cap;
    VifDevice_t *owner;
    struct vif_subdev_ops *ops;
    VifSubdevState_e state;
    char name[20];
    u32 subdev_id;
    void *subdev_priv;
    u32 grp_id;
};

typedef struct VifSubdev_s VifSubdev_t;

struct vif_subdev_ops
{
    struct core_ops *core;
    union
    {
        struct chn_ops *chn;
        struct afifo_ops *afifo;
        struct pipe_ops *pipe;
        struct wdma_ops *wdma;
        struct isp_ops *isp;
        struct scl_ops *scl;
    };
};

struct core_ops
{
    s32 (*init)(VifSubdev_t *);
    void (*deinit)(VifSubdev_t *);
    s32 (*reset)(VifSubdev_t *);
    s32 (*enable)(VifSubdev_t *);
    void (*disable)(VifSubdev_t *);
};

struct chn_ops
{
    s32 (*s_source)(VifSubdev_t *, DRV_VIF_IntfMode_e);
    void (*s_source_en)(VifSubdev_t *, u8);
    void (*s_fps)(VifSubdev_t *, u32);
    void (*s_format)(VifSubdev_t *, chn_format_t);
    void (*s_crop)(VifSubdev_t *, u8, window_rect);
    void (*s_cnt)(VifSubdev_t *, u32, u32, u32);
    void (*s_stream_sel)(VifSubdev_t *, u8);
    void (*s_stream)(VifSubdev_t *, u8, u8);
    void (*g_stream_state)(VifSubdev_t *, u8 *);
    void (*g_size_info)(VifSubdev_t *, VifInfo_t *);
};

struct afifo_ops
{
    s32 (*s_chn_sel)(VifSubdev_t *, VifSubdev_t *, VifCmdqIf_t *, VifCmdqParam_t *);
    s32 (*g_chn_sel)(VifSubdev_t *, u32 *);
    s32 (*s_afifo_trans)(VifSubdev_t *, VifAfifoTransMode_e);
    s32 (*s_grp_buff_size)(VifSubdev_t *, u32);
};

struct pipe_ops
{
    s32 (*s_afifo_chn_sel)(VifSubdev_t *, VifSubdev_t *, u32);
    u32 (*g_sel_chn)(VifSubdev_t *);
    s32 (*s_y2b_en)(VifSubdev_t *, u8);
    s32 (*s_hdn_en)(VifSubdev_t *, u8);
    s32 (*s_crop)(VifSubdev_t *, u8, window_rect);
    s32 (*g_out_size)(VifSubdev_t *, window_size *);
};

struct wdma_ops
{
    s32 (*s_window)(VifSubdev_t *, window_size, data_precision, compress_mode);
    s32 (*q_buff)(VifSubdev_t *, DRV_VIF_BufConf_t *);
    s32 (*g_buff_info)(VifSubdev_t *, DRV_VIF_FrameInfo_t *);
    s32 (*g_size_info)(VifSubdev_t *, WdmaInfo_t *);
};

struct isp_ops
{
    void (*s_connect)(VifSubdev_t *);
};

struct scl_ops
{
    void (*s_connect)(VifSubdev_t *);
};

void DRV_VIF_SubdevCeate(VifSubdev_t *sd);

void DRV_VIF_SubdevRelease(VifSubdev_t *sd);

s32 DRV_VIF_SUBDEV_Init(VifSubdev_t *sd);

void DRV_VIF_SUBDEV_DeInit(VifSubdev_t *sd);

s32 DRV_VIF_SUBDEV_Enable(VifSubdev_t *sd);

void DRV_VIF_SUBDEV_Disable(VifSubdev_t *sd);

s32 DRV_VIF_SUBDEV_Reset(VifSubdev_t *sd);

void DRV_VIF_SUBDEV_ChnSetFormat(VifSubdev_t *sd, chn_format_t format);

void DRV_VIF_SUBDEV_ChnSetCrop(VifSubdev_t *sd, u8 enable, window_rect rect);

void DRV_VIF_SUBDEV_ChnSetCount(VifSubdev_t *sd, u32 line_cnt0, u32 line_cnt1, u32 pixel_cnt);

void DRV_VIF_SUBDEV_ChnSetStreamSel(VifSubdev_t *sd, u32 sel_chn_id);

void DRV_VIF_SUBDEV_ChnSetFps(VifSubdev_t *sd, u32 fps);

void DRV_VIF_SUBDEV_ChnGetSource(VifSubdev_t *sd, VifGroupSource_e *group_source);

#endif
