#ifndef _EIS_MAP_H_
#define _EIS_MAP_H_

#include <stdio.h>
#include "buffer.h"
#include "ldc_split.h"
#include "mhal_ldc_bin_cfg.h"
#include "mi_eptz_linux.h"
#include "q15.h"
#include "time_log.h"
#include "world2cam.h"

#define EMAP_VERSION 151360977
#define EMAP_MAX_TILE 650
#define EMAP_MODE_PANINI 17
#define EMAP_CALIB_NEW 1
#define EMAP_CALIB_FTHETA 2
#define EMAP_CALIB_ZOOM 3
#define EMAP_CALIB_NONE 4
#define EMAP_CALIB_CAL 5
#define EMAP_TILE_NUM(len, size) (((((len) + (size) - 1) & -(size)) + (size)) / (size))
#define EMAP_NO_CALIB(type) ((unsigned int)(type) - EMAP_CALIB_NONE <= 1)
#define EMAP_PIXEL_SIZE_VALID(size) ((size) >= 0.9 && (size) <= 10.0f)

enum _emap_err
{
    EMAP_ERR_VERSION = 588,
    EMAP_ERR_SCALE = 590,
    EMAP_ERR_POLY_NEW = 593,
    EMAP_ERR_FTHETA = 594,
    EMAP_ERR_POLY_ZOOM = 595,
    EMAP_ERR_CALIB_CAL = 596,
    EMAP_ERR_MAP_RATIO = 597,
    EMAP_ERR_ALIGN_OUT_STRIDE = 598,
    EMAP_ERR_FOCAL = 599,
    EMAP_ERR_DISTORT_FOCAL = 600,
    EMAP_ERR_ROTATION = 602,
};

struct _emap_eis_param
{
    int focal;
    int scale_w;
    int scale_h;
    int inner_boundary;
    int rotation;
    int reserved[27];
};

typedef struct _emap_eis_param emap_eis_param;

struct _emap_config_param
{
    char path_name[11][512];
    int path_name_len[11];
    int ldc_mode;
    int in_width;
    int in_height;
    int out_width;
    int out_height;
    int out_width_tile;
    int out_height_tile;
    int in_xc;
    int in_yc;
    int in_fisheye_radius;
    int grid_size;
    int grid_size_h;
    int pan_min;
    int pan_max;
    int tilt_min;
    int tilt_max;
    int zoom_min;
    int zoom_max;
    int rotate_min;
    int rotate_max;
    int radius_min;
    int radius_max;
    int hw_mode;
    int in_xc_offset;
    int in_yc_offset;
    int ldc_eis_split;
    int table_width;
    int xBaseBits;
    int yBaseBits;
    int fov_out_1p;
    int map_width;
    int map_height;
    int map_width_tile;
    int map_height_tile;
    int output_offset_x;
    int output_offset_y;
    int x_resize_ratio;
    int y_resize_ratio;
    int calib_type;
    mi_eptz_chnattr_t *ptchnattr;
    int crop_en;
    int table_mode;
    int screen_width;
    int screen_height;
    int out_x;
    int out_y;
    int pixel_size;
    int reserved[2];
    int size;
    int version;
    int in_width_stride;
    int in_height_stride;
    int out_width_final;
    int out_height_final;
    int map_ratio;
    emap_eis_param eis;
    int crop_width;
    int crop_height;
    int crop_offset_x;
    int crop_offset_y;
};

typedef struct _emap_config_param emap_config_param;

struct _emap_para
{
    emap_config_param config;
    int view_index;
    int pan;
    int tilt;
    int rotate;
    float zoom;
    float zoom_h;
    float zoom_v;
    float pi;
    float fc;
    float fov;
    int out_rot;
    int r_inside;
    int r_outside;
    int theta_start;
    int theta_end;
    int deb_state;
    int fov_out;
    int distort_intensity;
    mi_eptz_blk rsc_region;
    int m33[9];
    zoom_lens_param zl_param;
    int reserved[21];
};

typedef struct _emap_para emap_para;

struct _emap_file_path
{
    char out_folder_path[512];
    char in_folder_path[512];
    char src_img_path[1024];
    char stitch_src_img_path[6][1024];
    char extra_path[512];
    char ldc_bin_path[512];
    char mapx_path[1024];
    char mapy_path[1024];
    char stitch_map_path[12][1024];
    char tpoly_path[1024];
    char trdu0to180_path[1024];
    char trdu180to220_path[1024];
    char tpoly_new_path[1024];
    char atan_path[1024];
    char matrix_path[1024];
    char calib_cal_path[1024];
};

typedef struct _emap_file_path emap_file_path;

struct _emap_calib_image
{
    int width;
    int height;
    int xc;
    int yc;
    Q15 rs_ratio_x_Q15;
    Q15 rs_ratio_y_Q15;
};

typedef struct _emap_calib_image emap_calib_image;

struct _emap_image
{
    unsigned char *pucdata;
    unsigned int width;
    unsigned int height;
    unsigned int x_start;
    unsigned int y_start;
    unsigned int xc;
    unsigned int yc;
    int reserved[4];
};

typedef struct _emap_image emap_image;

struct _emap_tile
{
    int tile_size;
    int tile_size_h;
    int x_tile;
    int y_tile;
    int width_tile;
    int height_tile;
    unsigned int out_rot;
    unsigned int flip_mode;
    int width_tile_stride;
};

typedef struct _emap_tile emap_tile;

struct _emap_poly
{
    int src_img_width;
    int src_img_height;
    float ru180;
    float rd180;
    float rumax;
    float rdmax;
    float fov;
    LDCcurve trdu0;
    LDCcurve trdu1;
    int src_img_xc;
    int src_img_yc;
    float inv_ru180;
    float radius;
    Q15 ru180_Q15;
    Q15 rd180_Q15;
    Q15 inv_ru180_Q15;
    Q15 rumax_Q15;
    Q15 rdmax_Q15;
    Q15 radius_Q15;
    Q15 fov_Q15;
    mi_eptz_chnattr_t *ptchnattr;
    float focal;
    Q15 inv_rd180_Q15;
};

typedef struct _emap_poly emap_poly;

struct _emap_cal
{
    Q15 center_x_Q15;
    Q15 center_y_Q15;
    Q15 focal_x_Q15;
    Q15 focal_y_Q15;
    float coeff[14];
    short width;
    short height;
};

typedef struct _emap_cal emap_cal;

struct _emap_world2cam
{
    float delta_r[4];
    float delta_r_inv[4];
    unsigned int infinite_r;
    emap_poly ldc_poly;
    int poly_num;
    emap_poly **ppoly;
    float fov_h;
    float fov_v;
    Q15 D1_Q15;
    float distort_intensity;
    float fc;
    float pixel_size;
    emap_cal cal;
    Q15 rs_ratio_x_Q15;
    Q15 rs_ratio_y_Q15;
    Q15 offset_x_Q15;
    Q15 offset_y_Q15;
};

typedef struct _emap_world2cam emap_world2cam;

struct _emap_zoom_step
{
    float focal;
    int step_l;
    int step_h;
    Q15 ratio_l_Q15;
    Q15 ratio_h_Q15;
    float inv_ru180;
    Q15 rd180_Q15;
    Q15 inv_rd180_Q15;
    Q15 ru180_Q15;
};

typedef struct _emap_zoom_step emap_zoom_step;

struct _emap_split_tile
{
    ldc_split_tile_out tile;
    ldc_split_tile_out scale_tile;
    ldc_split_bb bb;
    unsigned char scale_x;
    unsigned char scale_y;
    int max_y_shift;
    Q15 *delta_mapx_Q15;
    Q15 *delta_mapy_Q15;
    unsigned int delta_offset;
    unsigned int delta_size;
    int delta_width;
    int delta_height;
    unsigned int mask_offset;
    unsigned int mask_size;
    unsigned char reserved[512];
};

typedef struct _emap_split_tile emap_split_tile;

struct _emap_split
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
    int BB_ALIGN_X;
    int BB_ALIGN_Y;
    int IN_IMG_ALIGN_X;
    int IN_IMG_ALIGN_Y;
    int IMAGE_FORMAT;
    int xscale;
    int yscale;
    int mask_en;
    int ldc_outcrop_en;
    int OUT_LIMIT_WIDTH;
    int reg_fb_mode;
    int HW_LIMIT_WIDTH;
    int step_shift_x;
    int step_shift_y;
    int reserved[4];
    int srcimg_width;
    int srcimg_height;
    int tile_vertical_section_num;
    int tile_num;
    emap_split_tile *ptile;
    int ldc_mode;
    unsigned int delta_base;
    unsigned int mask_base;
    int deb_state;
    Q15 x_max_Q15;
    Q15 y_max_Q15;
    Q15 x_last_Q15;
    Q15 y_last_Q15;
    unsigned short *pos_x[1];
    unsigned short *pos_y[1];
    Q15 *line_max;
    Q15 *line_min;
};

typedef struct _emap_split emap_split;

struct _emap_edge
{
    int x_start[4];
    int x_end[4];
    int y_start[4];
    int y_end[4];
};

typedef struct _emap_edge emap_edge;

struct _emap_data
{
    emap_para para;
    emap_calib_image calib_img;
    emap_image src_img;
    emap_image dst_img;
    emap_image out_table;
    emap_image crop_table;
    emap_tile out_tile;
    int project_mode;
    emap_world2cam world2cam_data;
    emap_split split;
    int error_state;
    emap_file_path *pfile_path;
    Q15 *mapx_Q15;
    Q15 *mapy_Q15;
    int reserved0;
    Q15 *in_mapx_Q15;
    Q15 *in_mapy_Q15;
    int reserved1[2];
    int bin_status;
    void *peis_split;
    Q15 *posmap_x_Q15;
    Q15 *posmap_y_Q15;
    Q15 *undist_mapx_Q15;
    Q15 *undist_mapy_Q15;
    void *ptime_log;
    boundary_info boundary;
    int undist_xc;
    int undist_yc;
    int undist_width;
    int undist_height;
    int undist_width_tile;
    int undist_height_tile;
    int reserved2[4];
    emap_edge edge;
    int undist_en;
    float scale_x;
    float scale_y;
    Q15 inv_scale_x_Q15;
    Q15 inv_scale_y_Q15;
    int reserved3;
    int scale_en;
    int transpose;
    int rotation;
    int flip;
    int mirror;
    int reserved4[2];
    float sphere_distort;
    int reserved5[5];
};

typedef struct _emap_data emap_data;

struct _emap_undist_calib
{
    int calib_type;
    emap_poly poly;
    emap_eis_param eis;
    int crop_offset_x;
    int crop_offset_y;
    int in_width;
    int in_height;
    Q15 rs_ratio_x_Q15;
    Q15 rs_ratio_y_Q15;
    int poly_width;
    int poly_height;
    int xc;
    int yc;
    float pixel_size;
    int grid_size;
    int grid_size_h;
    int map_width;
    int map_height;
    int map_ratio;
    int undist_en;
};

typedef struct _emap_undist_calib emap_undist_calib;

struct _emap_range
{
    short max_x;
    short max_y;
    short min_x;
    short min_y;
};

typedef struct _emap_range emap_range;

struct _emap_bin
{
    MHAL_MI_LDC_BIN_header_T *pstheader;
    MHAL_LDC_HEADER_T *header;
    MHAL_LDC_BLK_CONFIG_T *blk_config;
    MHAL_LDC_DELTA_TBL_ENTRY_T *delta_tbl;
};

typedef struct _emap_bin emap_bin;

struct _emap_point
{
    float x;
    float y;
    float z;
};

typedef struct _emap_point emap_point;

struct _emap_sphere
{
    int x_offset;
    int y_offset;
    float scale_x;
    float scale_y;
    float inv_focal;
    float distort;
};

typedef struct _emap_sphere emap_sphere;

struct _emap_scan
{
    float cos_rot;
    float sin_rot;
    int row_stride;
    int row_step;
    int row_start;
    int row_end;
    float row_scale;
    int row_offset;
    int col_stride;
    int col_step;
    int col_start;
    int col_end;
    float col_scale;
    int col_offset;
    int transpose;
};

typedef struct _emap_scan emap_scan;

/* eis_map_world2cam.c */
int emap_poly_new_init(emap_poly *poly, emap_file_path *path, int xc, int yc, int radius, int xc_offset, int yc_offset);
int emap_poly_zoom_init(emap_poly **ppoly, int xc, int yc, int radius, int xc_offset, int yc_offset, int poly_num);
int emap_world2cam_init(emap_world2cam *w2c, emap_file_path *path, int xc, int yc, int radius, int xc_offset, int yc_offset, int calib_type);
void emap_fc_set(float fc, emap_world2cam *w2c);
void emap_distort_intensity_set(emap_world2cam *w2c, int distort_intensity);
void emap_world2cam_table(emap_world2cam *w2c, Q15 xc_Q15, Q15 yc_Q15, pointQ15 *m_Q15, pointQ15 *xy_Q15, int calib_type);
void emap_zoom_world2cam_table(emap_world2cam *w2c, Q15 xc_Q15, Q15 yc_Q15, pointQ15 *m_Q15, float len_scale, pointQ15 *xy_Q15, emap_zoom_step step);

/* eis_map_cam2world.c */
void emap_undist_calib_fill(emap_data *data, emap_undist_calib *calib);
int emap_undist_boundary(emap_data *data, emap_zoom_step *step, emap_undist_calib *calib);
void emap_undist_boundary_cal(emap_data *data, float *out);

/* eis_map_sphere.c */
void emap_sphere_parameters(emap_data *data, emap_sphere *sphere);
int emap_sphere_out_size(emap_data *data, boundary_info *boundary);
void emap_sphere_projection(float distort, float *x, float *y, float *inv_focal);

/* eis_map_rs_correct.c */
int emap_focal(emap_data *data);
int emap_rotation_status(emap_data *data, unsigned int rotation);
int emap_rsc_out_init(emap_data *data, emap_para *para);
int emap_rsc_parameter_set(float zoom, float fov_h, float fov_v, int view_index, int *m33, mi_eptz_blk *region, int out_rot, emap_data *data);
int emap_distort_update(emap_data *data);
int emap_boundary_search(emap_data *data, emap_zoom_step *step);
int emap_rsc_map_gen(emap_data *data);
int emap_float_to_fix(float value, int bits);

/* eis_map_eptz.c */
void emap_undist_calib_init(emap_config_param *config, emap_undist_calib *calib, emap_poly *poly);
void emap_limit_set(emap_para *para, emap_data *data);
int emap_init(emap_data *data, emap_para *para);
int emap_zoom_status(emap_data *data, boundary_info *boundary, unsigned int *changed);
int emap_undist_map(int pan, int tilt, int rotate, emap_data *data, Q15 *mapx, Q15 *mapy);
int emap_table_mode(int table_mode, int grid_size);
void emap_state_show(emap_data *data, int state);

/* eis_map_split.c */
void emap_split_init(emap_split *split, emap_data *data);
int emap_split_process(emap_split *split, Q15 *mapx, Q15 *mapy);
int emap_split_delta_map(emap_split *split, Q15 *mapx, Q15 *mapy, emap_split_tile *tile, int index);
int emap_split_delta_map_per_pixel(emap_split *split, Q15 *mapx, Q15 *mapy, emap_split_tile *tile);

/* eis_map_bin.c */
int emap_bin_gen(emap_data *data, emap_bin *bin, void **ppbin_buf);

/* eis_map_debug.c */
void emap_para_show(emap_para *para, int deb_state);
void emap_deb_msg_init(int level, emap_data *data);

/* eis_map_buffer.c */
int emap_buffer_malloc(buf_handle *handle, unsigned int size, void **addr);
int emap_working_buffer_size(emap_config_param *config);
emap_data *emap_working_buffer_set(void *buf, int buf_len, emap_config_param *config);
int emap_delta_Q15_size(emap_split_tile *tile, int tile_num);
int emap_delta_size(emap_split_tile *tile, int tile_num, int eis_split);
int emap_bin_size(emap_split_tile *tile, int tile_num, int eis_split);

/* eis_map_check.c */
int emap_version_check(emap_config_param *config);
int emap_config_check(emap_config_param *config);

/* mi_eis.c */
void emap_file_path_init(emap_file_path *path, emap_para *para);

#endif
