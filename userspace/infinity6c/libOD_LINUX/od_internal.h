#ifndef __OD_INTERNAL_H__
#define __OD_INTERNAL_H__

#include "mi_od.h"
#include "od_log.h"
#include "od_mve.h"

#define OD_VERSION   20230815
#define OD_BUILD     (OD_VERSION + 1234)
#define OD_GRID_MAX  3
#define OD_LONG_TERM 0x80

enum od_block_state
{
    OD_BLOCK_NO_FEATURE = -1,
    OD_BLOCK_VISIBLE    = 0,
    OD_BLOCK_COVERED    = 1,
};

struct od_block
{
    int state;
    int visible;
    int background;
    int expected;
};

struct od_scene
{
    int              enable;
    MI_OD_sc_param_t param;
    int8_t           counter;
    uint8_t *        direction;
    uint32_t         frames;
    int              moved;
};

struct od_object
{
    int      width;
    int      height;
    uint32_t stride;
    uint8_t  alpha;
    uint16_t period;
    int      noise_margin;

    int      grid_width;
    int      grid_height;
    uint16_t window_x;
    uint16_t window_y;
    uint16_t block_width;
    uint16_t block_height;

    uint8_t tamper_thd;
    uint8_t tamper_blocks;
    uint8_t duration;
    int     feature_percent;

    int     alarm_reset;
    int     alarm_reset_duration;
    int     doorbell;
    uint8_t doorbell_level;

    uint32_t frame;
    uint32_t accumulated;
    int      learn;
    int8_t   counter;
    int      featureless;

    struct od_scene    scene;
    struct od_block    block[OD_GRID_MAX * OD_GRID_MAX];
    struct mve_handle *mve;
    uint8_t *          mask;
    uint16_t *         average;

    MI_IVE_Image_t   source;
    MI_IVE_Image_t   previous;
    MI_IVE_Image_t   scratch;
    MI_IVE_Image_t   filtered;
    MI_IVE_Image_t   edges;
    MI_IVE_Image_t   accumulator;
    MI_IVE_Image_t   stored;
    MI_IVE_Image_t   doubled;
    MI_IVE_Image_t   background;
    MI_IVE_Image_t   visible;
    MI_IVE_MemInfo_t hist;
    uint8_t          increment_table[MI_IVE_MAP_NUM];
    uint8_t          double_table[MI_IVE_MAP_NUM];
};

#pragma GCC visibility push(hidden)

int od_check_ic(void);

struct od_object *od_create(const MI_OD_static_param_t *param, int grid);
void              od_destroy(struct od_object *od);
void              od_set_window(struct od_object *od, int x0, int y0, int x1, int y1);
int               od_run(struct od_object *od, MI_PHY phys, uint8_t *virt);

int  od_scene_change(struct od_object *od);
int  od_copy_image(struct od_object *od, MI_IVE_Image_t *src, MI_IVE_Image_t *dst);
void od_flush_image(MI_IVE_Image_t *image);

#pragma GCC visibility pop

#endif
