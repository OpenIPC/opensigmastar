#ifndef _MI_ST_STITCH_H_
#define _MI_ST_STITCH_H_

#include "st_stitch.h"

struct _st_stitch_rect
{
    int x_start;
    int y_start;
    int x_end;
    int y_end;
    int width;
    int height;
    int reserved[6];
};

typedef struct _st_stitch_rect st_stitch_rect;

struct _st_stitch_autocrop
{
    int view_num;
    Q15 *mapx_Q15;
    Q15 *mapy_Q15;
    Q15 *posmapx_Q15;
    Q15 *posmapy_Q15;
    Q15 *dst_mapx_Q15;
    Q15 *dst_mapy_Q15;
    int width;
    int height;
    int src_width;
    int src_height;
    float **ppmapx;
    float **ppmapy;
    st_stitch_rect *pview_rect;
    st_stitch_rect *poverlap_rect;
    st_stitch_rect *pcrop_rect;
};

typedef struct _st_stitch_autocrop st_stitch_autocrop;

EPTZ_DEV_HANDLE mi_st_stitch_runtime_init(unsigned char *pWorkingBuffer, int working_buf_len, mi_eptz_para *apteptz_para, st_stitch_region *aptregion);

int mi_st_stitch_get_buffer_info(st_stitch_region *aptregion);

mi_eptz_err mi_st_stitch_config_parse(mi_eptz_para *ptconfig_para);

int mi_st_stitch_runtime_map_gen(EPTZ_DEV_HANDLE eptz_handle, float **ppmapx, float **ppmapy, st_stitch_out *aptout);

mi_eptz_err mi_st_stitch_buffer_free(st_stitch_out *aptout);

int mi_st_stitch_autocrop(st_stitch_autocrop *aptcrop, int blend_mode);

#endif
