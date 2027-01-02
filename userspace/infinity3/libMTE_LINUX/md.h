#ifndef MD_H
#define MD_H

#include "mi_md.h"
#include "mi_mve.h"
#include "mte_common.h"

#pragma GCC visibility push(hidden)

#define MD_REGIONS_MAX 64
#define MD_MODES 3
#define MD_HISTORY 50
#define MD_BACKGROUND_WEIGHT 0x80
#define MD_INITIAL_VARIANCE (0x38400 / 4)
#define MD_MIN_VARIANCE (0xe100 / 4)
#define MD_MAX_VARIANCE 0xffff

/* One Gaussian of a pixel's background model. The mean and the variance have 8 and 6 fraction bits. */
struct md_mode
{
    U8 weight;
    U16 mean;
    U16 variance;
};

/* The quick version works on groups of eight pixels; a cell has all means first, then all variances, then all weights. */
#define MD_GROUP 8
#define MD_QUICK_MODE_SIZE 5

struct md_limits
{
    U32 min_pixels;
    U32 max_pixels;
    U16 speed;
    U16 threshold;
};

/* A window, divided into cells. */
struct md_region
{
    int ready;
    U8 columns;
    U8 rows;
    U16 width;
    U16 height;
    U16 x;
    U16 y;
    MDParamsIn_t *params;
    struct md_limits *limits;
    MDParamsOut_t *results;
    void *model;
};

struct md_memory
{
    const char *name;
    U8 *data;
    U32 size;
    U32 used;
};

struct md_profile_data
{
    char init_status[32];
    U32 working_buffer;
    char input_size[32];
    U32 regions;
    char window_size[32];
    U32 result;
};

struct md
{
    int ready;
    int width;
    int height;
    int frames;
    U32 luma_sum;

    /* The mean time between the last MD_HISTORY frames decides how fast the model learns. */
    U32 time_sum;
    int time_count;
    U16 mean_time;
    U16 last_mean_time;

    int regions;
    struct md_region region[MD_REGIONS_MAX];
    MDBlockInfo_t block[MD_REGIONS_MAX];

    struct md_memory memory;
    struct md_memory region_memory;

    MVE_HANDLE mve;
    MVE_IMAGE_S background;
    MVE_IMAGE_S sad;
};

extern struct md md;

int md_quick(void);
void md_model_start(const U8 *image);
int md_model_run(const U8 *image);
int md_model_run_quick(const U8 *image);
void md_model_background(U8 *out);
void md_sad_free(void);

#pragma GCC visibility pop

#endif
