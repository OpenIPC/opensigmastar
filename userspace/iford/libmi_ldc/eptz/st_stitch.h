#ifndef _ST_STITCH_H_
#define _ST_STITCH_H_

#include "eptz.h"

#define ST_STITCH_MAX_OVERLAP 11
#define ST_STITCH_MAX_VIEW (ST_STITCH_MAX_OVERLAP + 1)
#define ST_STITCH_MAX_BIN EPTZ_STITCH_MAP_NUM

struct _st_stitch_view
{
    int width;
    int height;
    int x_start;
    int y_start;
    int x_end;
    int y_end;
    int table_width;
    int table_height;
    int reserved[4];
};

typedef struct _st_stitch_view st_stitch_view;

struct _st_stitch_region
{
    int overlap_num;
    int src_width;
    int src_height;
    int map_width;
    int map_height;
    int reserved0[4];
    int base_width;
    int out_height;
    int reserved1[4];
    int stitch_map_width;
    int stitch_map_height;
    int reserved2[4];
    st_stitch_view overlap[ST_STITCH_MAX_OVERLAP];
    st_stitch_view view[ST_STITCH_MAX_VIEW];
};

typedef struct _st_stitch_region st_stitch_region;

struct _st_stitch_view_info
{
    int x;
    int y;
    int width;
    int height;
};

typedef struct _st_stitch_view_info st_stitch_view_info;

#define ST_STITCH_MASK_WIDTH 32
#define ST_STITCH_MASK_HEIGHT 42
#define ST_STITCH_MASK_LEVEL 2

struct _st_stitch_mask
{
    int level[ST_STITCH_MASK_LEVEL];
    unsigned char table[ST_STITCH_MASK_LEVEL][ST_STITCH_MASK_WIDTH * ST_STITCH_MASK_HEIGHT];
};

typedef struct _st_stitch_mask st_stitch_mask;

#define ST_STITCH_BLEND_ALPHA 512
#define ST_STITCH_BLEND_MULTI_BAND 513

struct _st_stitch_layout
{
    short blend_mode;
    short reserved[15];
    int view_total;
    int overlap_num;
    st_stitch_view_info view[ST_STITCH_MAX_BIN];
    st_stitch_view_info mask_view[ST_STITCH_MAX_OVERLAP];
    int mask_width[ST_STITCH_MAX_OVERLAP];
    int total_width;
    int height;
    unsigned char level_num;
    st_stitch_mask mask[ST_STITCH_MAX_OVERLAP];
};

typedef struct _st_stitch_layout st_stitch_layout;

struct _st_stitch_out
{
    int bin_num;
    void *pbin[ST_STITCH_MAX_BIN];
    int bin_size[ST_STITCH_MAX_BIN];
    st_stitch_layout *layout;
};

typedef struct _st_stitch_out st_stitch_out;

int st_stitch_get_buffer_info(st_stitch_region *aptregion);

eptz_data *st_stitch_get_buffer_ptr(unsigned char *pWorkingBuffer, int working_buf_len, st_stitch_region *aptregion);

eptz_data *st_stitch_map_init(unsigned char *pWorkingBuffer, int working_buf_len, mi_eptz_para *apteptz_para, st_stitch_region *aptregion);

int st_stitch_out_init(eptz_data *apterpData, mi_eptz_para *apterp_para);

int st_stitch_parameter_set(int view_index, eptz_data *StStitchData);

int st_stitch_map_read(eptz_data *StStitchData, int index);

int st_stitch_map_float2Q15(float *mapx, float *mapy, Q15 *mapx_Q15, Q15 *mapy_Q15, eptz_data *StStitchData);

int st_stitch_map_selection(int view_index, eptz_data *StStitchData, int x_start, int x_end, int width, int y_start, int y_end, int height);

int st_stitch_process(int view_index, eptz_data *StStitchData, int x_start, int x_end, int width, int y_start, int y_end, int height);

int st_stitch_map_gen(eptz_data *StStitchData, float **ppmapx, float **ppmapy, ldc_bin_mi_cfg *aptldc_bin_cfg, st_stitch_out *aptout);

int st_stitch_region_infor(st_stitch_region *aptregion, st_stitch_out *aptout);

#endif
