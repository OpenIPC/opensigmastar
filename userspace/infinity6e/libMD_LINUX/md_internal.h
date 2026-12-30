#ifndef __MD_INTERNAL_H__
#define __MD_INTERNAL_H__

#include <pthread.h>

#include "ive.h"
#ifdef MD_LIGHT_SWITCH
#include "ive_edges.h"
#endif
#include "md_log.h"
#include "mi_md.h"

#define MD_MAGIC          0xbeecafe
#ifdef MD_LIGHT_SWITCH
#define MD_VERSION_STRING "20200902"
#define MD_VERSION_NUMBER 20200902
#else
#define MD_VERSION_STRING "20200210"
#define MD_VERSION_NUMBER 20200210
#endif

#define GMM_GAUSSIANS         3
#define GMM_HISTORY           50
#define GMM_BACKGROUND_WEIGHT 0x80
#define GMM_INIT_VARIANCE     (0x38400 >> 2)
#define GMM_MIN_VARIANCE      (0xe100 >> 2)
#define GMM_MAX_VARIANCE      0xffff

struct md_image
{
    MI_PHY   phys;
    uint8_t *virt;
};

struct gmm_gaussian
{
    uint8_t  weight;
    uint16_t mean;
    uint16_t variance;
};

struct gmm_planes
{
    uint16_t *mean;
    uint16_t *variance;
    uint8_t * weight;
};

struct md_gmm
{
    void *    model;
    uint8_t * used;
    uint8_t * mask;
    uint16_t  alpha;
    uint16_t  variance_thresh;
    uint32_t  low_count;
    uint32_t  high_count;
    float     block_ratio;
    uint32_t  motion_count;
};

struct md_clock
{
    uint32_t time_diff;
    uint32_t frames;
    uint32_t sum;
    uint16_t average;
    uint16_t last_average;
};

#ifdef MD_LIGHT_SWITCH
struct md_lsd
{
    int              ready;
    int              tracking;
    int              has_background;
    uint8_t          open;
    float            level;
    float            last_level;
    struct ive_image current;
    struct ive_image background;
    struct ive_image gradient;
    struct ive_image edges_current;
    struct ive_image edges_background;
    struct ive_image angle_current;
    struct ive_image angle_background;
    struct ive_image edges_sad;
    struct ive_image angle_sad;
    struct ive_image regions;
    struct ive_mem   hist;
};
#endif

struct md_object
{
    uint32_t           magic;
    pthread_mutex_t    lock;
    struct ive_handle *ive;
    uint32_t           width;
    uint32_t           height;
    uint32_t           stride;
    uint32_t           frame;
    MDALG_MODE_e       alg;
    MDMB_MODE_e        mb_size;
    MDSAD_OUT_CTRL_e   sad_out;
    uint16_t           roi_x;
    uint16_t           roi_y;
    uint16_t           roi_w;
    uint16_t           roi_h;
    uint16_t           cols;
    uint16_t           rows;
    uint8_t            deviation;
    uint16_t           learn_rate;
    uint16_t           fast_weight;
    uint16_t           slow_weight;
    uint32_t           md_thr;
    uint32_t           obj_num_max;

    struct ive_image background;
    struct ive_image current;
    struct ive_image difference;
    struct ive_image update;
    struct ive_image sad;
    struct ive_image sad_mask;
    struct ive_image blocks;
    uint32_t         sad_stride;

    struct md_gmm         gmm;
    struct md_clock       clock;
    struct ive_ccl_result ccl;
#ifdef MD_LIGHT_SWITCH
    struct md_lsd         lsd;
#endif
};

MI_S32 MI_SYS_FlushInvCache(void *pVirtualAddress, MI_U32 u32Size);

#pragma GCC visibility push(hidden)

int md_check_ic(void);

struct md_object *md_create(const MI_MD_static_param_t *config, const MI_MD_param_t *param);
void              md_destroy(struct md_object *md);
int               md_set_param(struct md_object *md, const MI_MD_param_t *param);
int               md_get_param(struct md_object *md, MI_MD_param_t *param);
void              md_set_time(struct md_object *md, uint32_t time_diff);
int               md_run(struct md_object *md, const struct md_image *image);
int               md_bad_magic(const struct md_object *md, const char *caller);

int    gmm_run(struct md_object *md, const uint8_t *image);
size_t gmm_model_size(const struct md_object *md);

void md_reset_current(struct md_object *md);
void md_report_objects(const struct md_object *md, MDOBJ_DATA_t *out);
#ifdef MD_LIGHT_SWITCH
int  md_light_switch(struct md_object *md, const struct md_image *image, MDOBJ_DATA_t *out);
void lsd_free(struct md_object *md);
#else
static inline int md_light_switch(struct md_object *md, const struct md_image *image, MDOBJ_DATA_t *out)
{
    return 0;
}
static inline void lsd_free(struct md_object *md)
{
}
#endif
void md_sync_input(const struct md_object *md, const struct md_image *image);

int md_compute_sad(struct md_object *md, const struct md_image *image, MDSAD_DATA_t *out);
int md_ccl(struct md_object *md, const MDCCL_ctrl_t *ctrl, MDOBJ_DATA_t *out);
int md_block_result(struct md_object *md, uint8_t *out, uint32_t *len);
int md_motion_count(struct md_object *md, uint32_t *count);
int md_preprocess(struct md_object *md, const struct md_image *image, const struct md_image *background,
                  const MDPreproc_ctrl_t *ctrl, MDSAD_DATA_t *sad, MDblock_info_t *region);

#pragma GCC visibility pop

#endif
