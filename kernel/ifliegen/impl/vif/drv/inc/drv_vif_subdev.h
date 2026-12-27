#ifndef _DRV_VIF_SUBDEV_H_
#define _DRV_VIF_SUBDEV_H_

typedef struct DRV_VIF_FrameInfo_s DRV_VIF_FrameInfo_t;
typedef struct DRV_VIF_BufConf_s VifBufConf_t;
typedef struct HAL_VIF_CmdqIf_s VifCmdqIf_t;
typedef struct VifDevice_s VifDevice_t;
typedef struct DRV_VIF_FramesInfo_s VifFramesInfo_t;
typedef struct DRV_VIF_OutputFrameAttr_s VifStaAttr_t;
typedef struct VifSubdev_s VifSubdev_t;
struct CamOsListHead_t;
struct DRV_VIF_AfifoOps_s;
struct DRV_VIF_ChnOps_s;
struct DRV_VIF_CoreOps_s;
struct DRV_VIF_IspOps_s;
struct DRV_VIF_PipeOps_s;
struct DRV_VIF_SclOps_s;
struct DRV_VIF_StaOps_s;
struct DRV_VIF_SubdevOps_s;
struct DRV_VIF_WdmaOps_s;

#include "cam_os_wrapper.h"
#include "drv_vif_common.h"
#include "drv_vif_datatype.h"
#include "drv_vif_device.h"
#include "hal_vif_datatype_pub.h"

typedef struct VifDevice_s VifDevice_t;

struct VifSubdev_s
{
    struct CamOsListHead_t list_node;
    CamOsSpinlock_t lock;
    u32 refcnt;
    u32 subdev_cap;
    VifDevice_t *owner;
    struct DRV_VIF_SubdevOps_s *ops;
    VifSubdevState_e state;
    char name[20];
    u32 subdev_id;
    void *subdev_priv;
    u32 grp_id;
};

typedef struct VifSubdev_s VifSubdev_t;

struct DRV_VIF_SubdevOps_s
{
    struct DRV_VIF_CoreOps_s *core;
    union
    {
        struct DRV_VIF_ChnOps_s *chn;
        struct DRV_VIF_AfifoOps_s *afifo;
        struct DRV_VIF_PipeOps_s *pipe;
        struct DRV_VIF_WdmaOps_s *wdma;
        struct DRV_VIF_IspOps_s *isp;
        struct DRV_VIF_SclOps_s *scl;
        struct DRV_VIF_StaOps_s *sta;
    };
};

struct DRV_VIF_CoreOps_s
{
    s32 (*init)(VifSubdev_t *);
    void (*deinit)(VifSubdev_t *);
    s32 (*reset)(VifSubdev_t *);
    s32 (*enable)(VifSubdev_t *);
    void (*disable)(VifSubdev_t *);
};

struct DRV_VIF_ChnOps_s
{
    s32 (*s_source)(VifSubdev_t *, VifIntfMode_e);
    void (*s_source_en)(VifSubdev_t *, u8);
    void (*s_fps)(VifSubdev_t *, u32);
    void (*s_format)(VifSubdev_t *, VifChnFormat_t);
    void (*s_crop)(VifSubdev_t *, u8, WINDOW_RECT);
    void (*s_cnt)(VifSubdev_t *, u32, u32, u32);
    void (*s_stream_sel)(VifSubdev_t *, u8);
    void (*s_stream)(VifSubdev_t *, u8, u8);
    void (*g_stream_state)(VifSubdev_t *, u8 *);
    void (*g_size_info)(VifSubdev_t *, VifInfo_t *);
    void (*g_source)(VifSubdev_t *, VifIntfMode_e *);
};

struct DRV_VIF_AfifoOps_s
{
    s32 (*s_chn_sel)(VifSubdev_t *, VifSubdev_t *, VifCmdqIf_t *, VifCmdqParam_t *);
    s32 (*g_chn_sel)(VifSubdev_t *, u32 *);
    s32 (*s_afifo_trans)(VifSubdev_t *, VifAfifoTransMode_e);
    s32 (*s_grp_buff_size)(VifSubdev_t *, u32);
};

struct DRV_VIF_PipeOps_s
{
    s32 (*s_afifo_chn_sel)(VifSubdev_t *, VifSubdev_t *, u32);
    s32 (*s_sta_chn_set)(VifSubdev_t *, VifStaAttr_t, WINDOW_RECT);
    u32 (*g_sel_chn)(VifSubdev_t *);
    s32 (*s_y2b_en)(VifSubdev_t *, u8);
    s32 (*s_hdn_en)(VifSubdev_t *, u8);
    s32 (*s_crop)(VifSubdev_t *, u8, WINDOW_RECT);
    s32 (*g_out_size)(VifSubdev_t *, WINDOW_SIZE *);
    s32 (*s_cfa_trans)(VifSubdev_t *, u8, u8, u8);
    void (*s_pipe_fmt_set)(VifSubdev_t *, WINDOW_RECT);
};

struct DRV_VIF_WdmaOps_s
{
    s32 (*s_window)(VifSubdev_t *, WINDOW_SIZE, DATA_PRECISION, COMPRESS_MODE);
    s32 (*q_buff)(VifSubdev_t **, VifBufConf_t *);
    s32 (*g_sts_info)(VifSubdev_t *, VifFramesInfo_t *);
    s32 (*g_buff_info)(VifSubdev_t *, DRV_VIF_FrameInfo_t *);
    s32 (*g_size_info)(VifSubdev_t *, VifWdmaInfo_t *);
};

struct DRV_VIF_IspOps_s
{
    s32 (*s_connect)(VifSubdev_t *);
};

struct DRV_VIF_SclOps_s
{
    s32 (*s_connect)(VifSubdev_t *, WINDOW_SIZE);
};

struct DRV_VIF_StaOps_s
{
    s32 (*s_window)(void);
    s32 (*q_buff)(VifBufConf_t *);
};

void DRV_VIF_SubdevCeate(VifSubdev_t *sd);

void DRV_VIF_SubdevRelease(VifSubdev_t *sd);

s32 DRV_VIF_SubdevInit(VifSubdev_t *sd);

void DRV_VIF_SubdevDeInit(VifSubdev_t *sd);

s32 DRV_VIF_SubdevEnable(VifSubdev_t *sd);

void DRV_VIF_SubdevDisable(VifSubdev_t *sd);

s32 DRV_VIF_SubdevReset(VifSubdev_t *sd);


void DRV_VIF_SubdevChnSetFormat(VifSubdev_t *sd, VifChnFormat_t chn_format);

void DRV_VIF_SubdevChnSetCrop(VifSubdev_t *sd, u8 enable, WINDOW_RECT rect);

void DRV_VIF_SubdevChnSetCount(VifSubdev_t *sd, u32 line_cnt0, u32 line_cnt1, u32 total_cnt);

void DRV_VIF_SubdevChnSetStreamSel(VifSubdev_t *sd, u32 sel_chn_id);

void DRV_VIF_SubdevChnSetFps(VifSubdev_t *sd, u32 fps);

void DRV_VIF_SubdevChnGetSource(VifSubdev_t *sd, VifGroupSource_e *group_source);

#endif
