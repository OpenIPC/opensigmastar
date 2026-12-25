#ifndef _IMPL_VIF_DRV_INC_DRV_VIF_SUBDEV_H_
#define _IMPL_VIF_DRV_INC_DRV_VIF_SUBDEV_H_

#include "../../hal/pub/hal_vif_datatype_pub.h"
#include "../pub/drv_vif_datatype.h"
#include "cam_os_wrapper.h"
#include "drv_vif_common.h"

struct CamOsListHead_t;
struct afifo_ops;
struct chn_ops;
struct core_ops;
struct isp_ops;
struct pipe_ops;
struct scl_ops;
struct vif_subdev_ops;
struct wdma_ops;

struct VifDevice_s;
struct VifSubdev_s;

typedef struct VifDevice_s VifDevice_t;

struct VifSubdev_s
{
    struct CamOsListHead_t list_node;
    CamOsSpinlock_t lock;
    u32 refcnt;
    u32 subdev_cap;
    struct VifDevice_s *owner;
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
    s32 (*init)(struct VifSubdev_s *);
    void (*deinit)(struct VifSubdev_s *);
    s32 (*reset)(struct VifSubdev_s *);
    s32 (*enable)(struct VifSubdev_s *);
    void (*disable)(struct VifSubdev_s *);
};

struct chn_ops
{
    s32 (*s_source)(struct VifSubdev_s *, DRV_VIF_IntfMode_e);
    void (*s_source_en)(struct VifSubdev_s *, u8);
    void (*s_fps)(struct VifSubdev_s *, u32);
    void (*s_format)(struct VifSubdev_s *, chn_format_t);
    void (*s_crop)(struct VifSubdev_s *, u8, window_rect);
    void (*s_cnt)(struct VifSubdev_s *, u32, u32, u32);
    void (*s_stream_sel)(struct VifSubdev_s *, u8);
    void (*s_stream)(struct VifSubdev_s *, u8, u8);
    void (*g_stream_state)(struct VifSubdev_s *, u8 *);
    void (*g_size_info)(struct VifSubdev_s *, VifInfo_t *);
};

struct afifo_ops
{
    s32 (*s_chn_sel)(struct VifSubdev_s *, struct VifSubdev_s *, VifCmdqIf_t *, VifCmdqParam_t *);
    s32 (*g_chn_sel)(struct VifSubdev_s *, u32 *);
    s32 (*s_afifo_trans)(struct VifSubdev_s *, VifAfifoTransMode_e);
    s32 (*s_grp_buff_size)(struct VifSubdev_s *, u32);
};

struct pipe_ops
{
    s32 (*s_afifo_chn_sel)(struct VifSubdev_s *, struct VifSubdev_s *, u32);
    u32 (*g_sel_chn)(struct VifSubdev_s *);
    s32 (*s_y2b_en)(struct VifSubdev_s *, u8);
    s32 (*s_hdn_en)(struct VifSubdev_s *, u8);
    s32 (*s_crop)(struct VifSubdev_s *, u8, window_rect);
    s32 (*g_out_size)(struct VifSubdev_s *, window_size *);
};

struct wdma_ops
{
    s32 (*s_window)(struct VifSubdev_s *, window_size, data_precision, compress_mode);
    s32 (*q_buff)(struct VifSubdev_s *, DRV_VIF_BufConf_t *);
    s32 (*g_buff_info)(struct VifSubdev_s *, DRV_VIF_FrameInfo_t *);
    s32 (*g_size_info)(struct VifSubdev_s *, WdmaInfo_t *);
};

struct isp_ops
{
    void (*s_connect)(struct VifSubdev_s *);
};

struct scl_ops
{
    void (*s_connect)(struct VifSubdev_s *);
};

void DRV_VIF_SubdevCeate(struct VifSubdev_s *sd);

void DRV_VIF_SubdevRelease(struct VifSubdev_s *sd);

s32 DRV_VIF_SUBDEV_Init(struct VifSubdev_s *sd);

void DRV_VIF_SUBDEV_DeInit(struct VifSubdev_s *sd);

s32 DRV_VIF_SUBDEV_Enable(struct VifSubdev_s *sd);

void DRV_VIF_SUBDEV_Disable(struct VifSubdev_s *sd);

s32 DRV_VIF_SUBDEV_Reset(struct VifSubdev_s *sd);

void DRV_VIF_SUBDEV_ChnSetFormat(struct VifSubdev_s *sd, chn_format_t chn_format);

void DRV_VIF_SUBDEV_ChnSetCrop(struct VifSubdev_s *sd, u8 enable, window_rect rect);

void DRV_VIF_SUBDEV_ChnSetCount(struct VifSubdev_s *sd, u32 line_cnt0, u32 line_cnt1, u32 total_cnt);

void DRV_VIF_SUBDEV_ChnSetStreamSel(struct VifSubdev_s *sd, u32 sel_chn_id);

void DRV_VIF_SUBDEV_ChnSetFps(struct VifSubdev_s *sd, u32 fps);

void DRV_VIF_SUBDEV_ChnGetSource(struct VifSubdev_s *sd, VifGroupSource_e *group_source);

#endif
