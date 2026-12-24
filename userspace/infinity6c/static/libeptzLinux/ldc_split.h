#ifndef _LDC_SPLIT_H_
#define _LDC_SPLIT_H_

#include "q15.h"

#define LDC_SPLIT_MAX_TILE 650

struct _ldc_split_mxy
{
    int x_min;
    int x_max;
    int y_min;
    int y_max;
};

typedef struct _ldc_split_mxy ldc_split_mxy;

struct _ldc_split_bb
{
    int x;
    int y;
    int w;
    int h;
};

typedef struct _ldc_split_bb ldc_split_bb;

struct _ldc_split_tile_out
{
    int x0;
    int y0;
    int x1;
    int y1;
    int w;
    int h;
};

typedef struct _ldc_split_tile_out ldc_split_tile_out;

struct _ldc_split_tile
{
    ldc_split_tile_out tile;
    ldc_split_tile_out scale_tile;
    ldc_split_bb bb;
    float scale_x;
    float scale_y;
    int max_y_shift;
    short unsigned int posi_mapx[42];
    short unsigned int posi_mapy[32];
    Q15 delta_mapx_Q15[1344];
    Q15 delta_mapy_Q15[1344];
};

typedef struct _ldc_split_tile ldc_split_tile;

struct _ldc_split_srcimg
{
    int srcimg_width;
    int srcimg_height;
};

typedef struct _ldc_split_srcimg ldc_split_srcimg;

struct _ldc_split_var
{
    int TABLE_WIDTH;
    int TABLE_HEIGHT;
    int TABLE_WIDTH_SUBSAMPLE;
    int TABLE_HEIGHT_SUBSAMPLE;
    int TILE_WIDTH;
    int TILE_HEIGHT;
    int X_SHIFTTABLEORI_LEN;
    int Y_SHIFTTABLEORI_LEN;
    int STEPMODNUM;
    int OUT_IMG_ALIGN_X;
    int OUT_IMG_ALIGN_Y;
    int STEPMODNUM_H;
    int xOutCropStart;
    int yOutCropStart;
    int reg_vga_fb;
    int reg_720_fb;
    int reg_in_buf_deep;
    int DeltaX_base;
    int DeltaY_base;
    int Extent_Pixel;
    int ALIGN_OFFSET_X;
    int ALIGN_OFFSET_Y;
    int SRC_IMG_ALIGN_X;
    int SRC_IMG_ALIGN_Y;
    int IMAGE_FORMAT;
    int xscale;
    int yscale;
    int mask_en;
    int ldc_outcrop_en;
    int OUT_LIMIT_WIDTH;
    int reg_fb_mode;
    int HW_LIMIT_WIDTH;
};

typedef struct _ldc_split_var ldc_split_var;

struct _ldc_split_handle
{
    ldc_split_var var;
    ldc_split_srcimg src_img;
    int tile_vertical_section_num;
    int tile_num;
    ldc_split_tile *ptile;
    int ldc_mode;
};

typedef struct _ldc_split_handle ldc_split_handle;

void ldc_split_init(ldc_split_handle *aptldc_split_handle, void *aptldc_data);

int ldc_split_process(ldc_split_handle *ldc_data, Q15 *disp_mapx_Q15, Q15 *disp_mapy_Q15);

void ldc_split_coordination_align(ldc_split_handle *aptldc_split_data, Q15 x_min_Q15, Q15 x_max_Q15, Q15 y_min_Q15, Q15 y_max_Q15, ldc_split_mxy *mxy);

void ldc_split_scope_protect(ldc_split_handle *aptldc_split_data, ldc_split_mxy *mxy, int *raw_x_len, int *raw_y_len);

int ldc_split_inv_y_direction_check(ldc_split_handle *aptldc_split_data, Q15 *disp_mapy_Q15, int almapy_width, ldc_split_tile_out *aptile);

void ldc_split_bounding_box(ldc_split_handle *aptldc_split_data, Q15 *disp_mapx_Q15, Q15 *disp_mapy_Q15, ldc_split_tile_out *aptile, ldc_split_bb *bb);

int ldc_split_yshift_rsc_mode(ldc_split_handle *aptldc_split_data, Q15 *disp_mapx_Q15, Q15 *disp_mapy_Q15, ldc_split_tile_out *aptile, ldc_split_bb *bb);

int ldc_split_yshift(ldc_split_handle *aptldc_split_data, Q15 *disp_mapx_Q15, Q15 *disp_mapy_Q15, ldc_split_tile_out *aptile, ldc_split_bb *bb);

void ldc_split_crop(int i_start, int i_end, int j_start, int j_end, ldc_split_tile_out *aptile);

int ldc_split_map_downsample(ldc_split_handle *aptldc_split_data, Q15 *disp_mapx_Q15, Q15 *disp_mapy_Q15, ldc_split_tile *aptile);

int ldc_split_find_vertical(ldc_split_handle *aptldc_split_data, Q15 *disp_mapx_Q15, Q15 *disp_mapy_Q15, int HW_LIMIT_Y_SHIFT, int VERTICAL_SECTION, ldc_split_tile *aptile, int OUT_GRID_WIDTH_LIMIT);

int ldc_split_iterative_find(ldc_split_handle *aptldc_data, Q15 *disp_mapx_Q15, Q15 *disp_mapy_Q15, int HW_LIMIT_Y_SHIFT, int VERTICAL_SECTION, ldc_split_tile *aptile, int OUT_GRID_WIDTH_LIMIT);

#endif
