#ifndef _EPTZ_H_
#define _EPTZ_H_

#include "file.h"
#include "ldc_bin.h"
#include "ldc_split.h"
#include "mi_eptz_linux.h"
#include "q15.h"
#include "time_log.h"
#include "world2cam.h"

#define EPTZ_STITCH_MAP_NUM 23
#define DEG2RAD_HALF 0.0055555557f
#define EPTZ_CALIB_ZOOM_LENS 3
#define EPTZ_PIXEL_SIZE_VALID(size) ((size) >= 0.9 && (size) <= 10.0f)
#define ALIGN_UP(x, a) (((x) + (a) - 1) & -(a))
#define BUF_ALIGN(x) (((x) + 3) & ~3)
#define EPTZ_FIX_BUF_SIZE (LDC_SPLIT_MAX_TILE * sizeof(ldc_split_tile) + sizeof(file_path_data))
#define EPTZ_TILE_NUM(len, size) (((((len) + (size) - 1) & -(size)) + (size)) / (size))

enum _eptz_bin_state
{
    BIN_READY = 0,
    BIN_RUN = 1,
    BIN_DONE = 2,
};

typedef enum _eptz_bin_state eptz_bin_state;

enum _eptz_project_mode
{
    RECTILINEAR = 1,
    FISHEYE = 2,
    LITTLE_PLANET = 3,
    MIRROR_BALL = 4,
    ORTHOGRAPHIC = 5,
    THOBY_FISHEYE = 6,
};

typedef enum _eptz_project_mode eptz_project_mode;

struct _eptz_image_data
{
    unsigned char *pucdata;
    unsigned int ulwidth;
    unsigned int ulheight;
    unsigned int ulx_start;
    unsigned int uly_start;
    unsigned int ulxc;
    unsigned int ulyc;
};

typedef struct _eptz_image_data eptz_image_data;

struct _eptz_calib_image
{
    unsigned int ulwidth;
    unsigned int ulheight;
    int ulxc;
    int ulyc;
    Q15 rs_ratio_x_Q15;
    Q15 rs_ratio_y_Q15;
};

typedef struct _eptz_calib_image eptz_calib_image;

struct _eptz_out_tile
{
    unsigned int tile_size;
    unsigned int tile_size_h;
    unsigned int x_tile_start;
    unsigned int y_tile_start;
    unsigned int out_width_tile;
    unsigned int out_height_tile;
    unsigned int out_rot;
    unsigned int flip_mode;
    unsigned int out_width_tile_stride;
};

typedef struct _eptz_out_tile eptz_out_tile;

struct _eptz_data
{
    mi_eptz_para para;
    eptz_calib_image calib_img;
    eptz_image_data src_img;
    eptz_image_data dst_img;
    eptz_image_data out_table;
    eptz_image_data crop_table;
    eptz_out_tile out_tile;
    eptz_project_mode project_mode;
    world2cam world2cam_data;
    ldc_split_handle ldc_splitData;
    int error_state;
    file_path_data *pfile_path;
    Q15 *mapx_Q15;
    Q15 *mapy_Q15;
    void *map_yx;
    Q15 *stitch_mapx_Q15[EPTZ_STITCH_MAP_NUM];
    Q15 *stitch_mapy_Q15[EPTZ_STITCH_MAP_NUM];
    Q15 *f_stitch_map_x_Q15;
    Q15 *f_stitch_map_y_Q15;
    float *mapx_float;
    float *mapy_float;
    float *mapx_float_2;
    float *mapy_float_2;
    float *rsc_dst_mapx;
    float *rsc_dst_mapy;
    float *rsc_posmap_x;
    float *rsc_posmap_y;
    eptz_bin_state bin_status;
    void *pstitch_region;
    void *peis_split;
    Q15 *crop_posmap_x_Q15;
    Q15 *crop_posmap_y_Q15;
    Q15 *crop_mapx_Q15;
    Q15 *crop_mapy_Q15;
    time_log_handle_t *ptime_log;
    float *zl_tmp_map_r;
    Q15 *zl_tmp_map_phi_Q15;
};

typedef struct _eptz_data eptz_data;

void kernel_neon_begin(void);

void kernel_neon_end(void);

int eptz_get_buffer_info(mi_eptz_config_param *aptconfig_para);

eptz_data *eptz_get_buffer_ptr(unsigned char *pWorkingBuffer, int working_buf_len, mi_eptz_para *apteptz_para);

int eptz_out_init(eptz_data *apteptzData, mi_eptz_para *apteptz_para);

int eptz_dst_init(eptz_data *apteptzData, mi_eptz_para *apteptz_para);

int eptz_lib_parameter_set(eptz_data *apteptzData, mi_eptz_para *aptmi_erp_para);

int eptz_bin_size_calculate(int tile_num);

int eptz_lib_map_gen(eptz_data *apteptzData, ldc_bin_mi_cfg *aptldc_bin_cfg, LDC_BIN_HANDLE *apldc_bin, int *aplbin_size);

int eptz_lib_bin_size(eptz_data *apteptzData, int *aplbin_size);

int eptz_lib_bin_gen(eptz_data *apteptzData, ldc_bin_mi_cfg *aptldc_bin_cfg, void **ppbin_buf);

eptz_data *eptz_map_init(unsigned char *pWorkingBuffer, int working_buf_len, mi_eptz_para *apteptz_para);

int eptz_align_out(unsigned int *apwidth, unsigned int *apheight, int align_w, int align_h);

int eptz_align_in(unsigned int *apwidth, unsigned int *apheight);

int eptz_init(eptz_data *apteptzData, mi_eptz_para *apteptz_para);

void eptz_geographic2spherical(Q15 phi_Q15, Q15 theta_Q15, pointQ15 *sc_Q15);

void eptz_matrix_Mx_apha(pointQ15 *sc_Q15, Q15 cos_apha_Q15, Q15 sin_apha_Q15, pointQ15 *rrc_Q15);

void eptz_matrix_My_beta(pointQ15 *rc_Q15, Q15 cos_beta_Q15, Q15 sin_beta_Q15, pointQ15 *rrc_Q15);

void eptz_matrix_Mz_gama(pointQ15 *rc_Q15, Q15 cos_gama_Q15, Q15 sin_gama_Q15, pointQ15 *rrc_Q15);

void eptz_spherical2plane(pointQ15 *rc_Q15, Q15 nD1_Q15, pointQ15 *mc_Q15, int calib_type);

int eptz_calculate(int pan, int tilt, int rotate, float zoom, eptz_data *apteptzData);

void zl_tmp_map_generation(eptz_data *apteptzData, mi_eptz_para *apteptz_para);

int zoom_lens_step_calculation(float focal, int *step_l, int *step_h, int poly_num, LDCpoly **ppoly);

int eptz_process(int pan, int tilt, int rotate, float zoom, eptz_data *apteptzData);

int eptz_zoom_lens_calculate(int pan, int tilt, int rotate, float zoom, eptz_data *apteptzData);

int eptz_parameter_set(int view_index, int pan, int tilt, int rotate, float zoom, int out_rot, int distort_intensity, float fov_h, float fov_v, eptz_data *apteptzData);

int eptz_map_gen(eptz_data *apteptzData);

#endif
