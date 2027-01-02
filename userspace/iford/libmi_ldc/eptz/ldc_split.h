#ifndef _LDC_SPLIT_H_
#define _LDC_SPLIT_H_

#include "q15.h"

#define LDC_SPLIT_MAX_TILE 650
#define LDC_SPLIT_MASK_LINE 128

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
    int min_in_line;
    int min_out_line;
    unsigned char inv_y_dir;
};

typedef struct _ldc_split_tile_out ldc_split_tile_out;

struct _ldc_split_mask
{
    unsigned char line_st;
    unsigned char line_len;
};

typedef struct _ldc_split_mask ldc_split_mask;

struct _ldc_split_tile
{
    ldc_split_tile_out tile;
    ldc_split_tile_out scale_tile;
    ldc_split_bb bb;
    float scale_x;
    float scale_y;
    int max_y_shift;
    int reserved;
    Q15 *delta_mapx_Q15;
    Q15 *delta_mapy_Q15;
    unsigned int delta_offset;
    unsigned int delta_size;
    int delta_width;
    int delta_height;
    unsigned int mask_offset;
    unsigned int mask_size;
    unsigned char reserved1[256];
    ldc_split_mask mask[LDC_SPLIT_MASK_LINE];
};

typedef struct _ldc_split_tile ldc_split_tile;

struct _split_point
{
    int x;
    int y;
};

typedef struct _split_point split_point;

struct _split_line
{
    split_point p0;
    split_point p1;
};

typedef struct _split_line split_line;

struct _mask_table
{
    int start;
    int end;
    int len;
};

typedef struct _mask_table mask_table;

struct _hcurve_pole
{
    char state;
    unsigned char num;
    short pos[6];
};

typedef struct _hcurve_pole hcurve_pole;

struct _vcurve_pole
{
    char state;
    unsigned char num;
    short pos[3];
};

typedef struct _vcurve_pole vcurve_pole;

struct _curve_find
{
    Q15 *map;
    int width;
    int height;
    int end;
    int row;
    int col;
    int dir;
    int start_x;
    int start_y;
    union
    {
        hcurve_pole h;
        vcurve_pole v;
    };
};

typedef struct _curve_find curve_find;

struct _recent_find_info
{
    ldc_split_bb bb;
    ldc_split_tile_out tile;
    int y_shift;
};

typedef struct _recent_find_info recent_find_info;

struct _ldc_split_srcimg
{
    int srcimg_width;
    int srcimg_height;
};

typedef struct _ldc_split_srcimg ldc_split_srcimg;

struct _ldc_split_curve
{
    int reserved[2];
    vcurve_pole *pvcurve;
    hcurve_pole *phcurve;
};

typedef struct _ldc_split_curve ldc_split_curve;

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
    int IMAGE_FORMAT;
    int xscale;
    int yscale;
    int mask_en;
    int ldc_outcrop_en;
    int OUT_LIMIT_WIDTH;
    int reg_fb_mode;
    int HW_LIMIT_WIDTH;
    int split_mode;
    int connect_type;
    int tileH_max;
    int bboxH_max;
    int delta_over;
    ldc_split_curve curve;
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
    unsigned int delta_base;
    unsigned int mask_base;
};

typedef struct _ldc_split_handle ldc_split_handle;

struct _line_most
{
    ldc_split_handle *ldc_data;
    Q15 *map;
    int line;
    int start;
    int end;
    Q15 *min;
    Q15 *max;
};

typedef struct _line_most line_most;

typedef void (*ldc_split_bbox_func)(ldc_split_handle *aptldc_split_data, Q15 *disp_mapx_Q15, Q15 *disp_mapy_Q15, ldc_split_tile_out *aptile, ldc_split_bb *bb);

typedef int (*ldc_split_yshift_func)(ldc_split_handle *aptldc_split_data, Q15 *disp_mapx_Q15, Q15 *disp_mapy_Q15, ldc_split_tile_out *aptile, ldc_split_bb *bb, unsigned char *inv_y_dir);

void ldc_split_init(ldc_split_handle *aptldc_split_handle, void *aptldc_data);

int ldc_split_process(ldc_split_handle *ldc_data, Q15 *disp_mapx_Q15, Q15 *disp_mapy_Q15);

void ldc_split_coordination_align(ldc_split_handle *aptldc_split_data, Q15 *x_min_Q15, Q15 *x_max_Q15, Q15 *y_min_Q15, Q15 *y_max_Q15, ldc_split_mxy *mxy);

void ldc_split_scope_protect(ldc_split_handle *aptldc_split_data, ldc_split_mxy *mxy, int *raw_x_len, int *raw_y_len);

int ldc_split_inv_y_direction_check(ldc_split_handle *aptldc_split_data, Q15 *disp_mapx_Q15, Q15 *disp_mapy_Q15, int almapy_width, ldc_split_tile_out *aptile);

void ldc_split_bounding_box(ldc_split_handle *aptldc_split_data, Q15 *disp_mapx_Q15, Q15 *disp_mapy_Q15, ldc_split_tile_out *aptile, ldc_split_bb *bb);

int ldc_split_yshift_rsc_mode(ldc_split_handle *aptldc_split_data, Q15 *disp_mapx_Q15, Q15 *disp_mapy_Q15, ldc_split_tile_out *aptile, ldc_split_bb *bb);

int ldc_split_yshift(ldc_split_handle *aptldc_split_data, Q15 *disp_mapx_Q15, Q15 *disp_mapy_Q15, ldc_split_tile_out *aptile, ldc_split_bb *bb, unsigned char *inv_y_dir);

void ldc_split_crop(int i_start, int i_end, int j_start, int j_end, ldc_split_tile_out *aptile);

split_point PointDel(split_point a, split_point b);

int PointMul(split_point a, split_point b);

int LineInter(split_line a, split_line b);

int LineNotInter(split_line a, split_line b);

int LineSameDirect(split_line a, split_line b);

int LineDiffDirect(split_line a, split_line b);

void MaskTable_init(mask_table *aptmask);

void MaskTable_cal(int x, int y, int w, int h, mask_table *aptmask);

void MaskTable_dump(int w, int h, mask_table *aptmask);

void ldc_split_bounding_box_v1(ldc_split_handle *aptldc_split_data, Q15 *disp_mapx_Q15, Q15 *disp_mapy_Q15, ldc_split_tile_out *aptile, ldc_split_bb *bb);

int ldc_split_yshift_v1(ldc_split_handle *aptldc_split_data, Q15 *disp_mapx_Q15, Q15 *disp_mapy_Q15, ldc_split_tile_out *aptile, ldc_split_bb *bb, unsigned char *inv_y_dir);

int ldc_split_yshift_v2(ldc_split_handle *aptldc_split_data, Q15 *disp_mapx_Q15, Q15 *disp_mapy_Q15, ldc_split_tile_out *aptile, ldc_split_bb *bb, unsigned char *inv_y_dir);

int ldc_split_map_downsample_perPixel(ldc_split_handle *aptldc_split_data, Q15 *disp_mapx_Q15, Q15 *disp_mapy_Q15, ldc_split_tile *aptile);

ldc_split_bbox_func ldc_get_split_bbox_func(int split_mode);

ldc_split_yshift_func ldc_get_split_yshift_func(int split_mode);

void Check_DeltaMap_limit(ldc_split_handle *aptldc_split_data, Q15 *disp_mapx_Q15, Q15 *disp_mapy_Q15, ldc_split_tile_out *aptile, ldc_split_bb *bb);

int ldc_split_map_downsample(ldc_split_handle *aptldc_split_data, Q15 *disp_mapx_Q15, Q15 *disp_mapy_Q15, ldc_split_tile *aptile);

int ldc_split_find_vertical(ldc_split_handle *aptldc_split_data, Q15 *disp_mapx_Q15, Q15 *disp_mapy_Q15, int HW_LIMIT_Y_SHIFT, int VERTICAL_SECTION, ldc_split_tile *aptile, int OUT_GRID_WIDTH_LIMIT);

int ldc_split_iterative_find(ldc_split_handle *aptldc_data, Q15 *disp_mapx_Q15, Q15 *disp_mapy_Q15, int HW_LIMIT_Y_SHIFT, int VERTICAL_SECTION, ldc_split_tile *aptile, int OUT_GRID_WIDTH_LIMIT);

#endif
