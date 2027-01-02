#ifndef __OD_INTERNAL_H__
#define __OD_INTERNAL_H__

#include "mi_od.h"
#include "od_log.h"
#include "od_mve.h"

#ifndef OD_VERSION
#define OD_VERSION   20200108
#endif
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

    uint32_t frame;
    uint32_t accumulated;
    int      learn;
    int      counter;
    int      featureless;

    struct od_block    block[OD_GRID_MAX * OD_GRID_MAX];
    struct mve_handle *mve;
    uint8_t *          mask;
    uint16_t *         average;

    od_image_t  source;
    od_image_t  frame_copy;
    od_image_t  scratch;
    od_image_t  edges;
    od_image_t  accumulator;
    od_image_t  stored;
    od_image_t  doubled;
    od_image_t  background;
    od_image_t  visible;
    od_memory_t hist;
    uint8_t          increment_table[MI_IVE_MAP_NUM];
    uint8_t          double_table[MI_IVE_MAP_NUM];
};

#pragma GCC visibility push(hidden)

int od_check_ic(void);

struct od_object *od_create(const MI_OD_static_param_t *param, int grid);
void              od_destroy(struct od_object *od);
void              od_set_window(struct od_object *od, int x0, int y0, int x1, int y1);
int               od_run(struct od_object *od, MI_PHY phys, uint8_t *virt);

#pragma GCC visibility pop

#endif
