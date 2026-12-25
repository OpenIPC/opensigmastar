#ifndef _EPTZ_H_
#define _EPTZ_H_

#include "atan2_lut.h"
#include "file.h"
#include "ldc_bin.h"
#include "ldc_split.h"
#include "mi_eptz.h"
#include "q15.h"
#include "sine_lut.h"
#include "world2cam.h"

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
    int ulwidth;
    int ulheight;
    int ulxc;
    int ulyc;
    Q15 rs_ratio_x_Q15;
    Q15 rs_ratio_y_Q15;
};

typedef struct _eptz_calib_image eptz_calib_image;

struct _eptz_out_tile
{
    unsigned int tile_size;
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
    atan2_handle atan2Handle;
    sine_handle sineHandle;
    ldc_split_handle ldc_splitData;
    int error_state;
    file_path_data *pfile_path;
    Q15 *mapx_Q15;
    Q15 *mapy_Q15;
    void *map_yx;
    Q15 *stitch_mapx_Q15[4];
    Q15 *stitch_mapy_Q15[4];
    Q15 *f_stitch_map_x_Q15;
    Q15 *f_stitch_map_y_Q15;
    float *mapx_float;
    float *mapy_float;
    float *mapx_float_2;
    float *mapy_float_2;
    eptz_bin_state bin_status;
};

typedef struct _eptz_data eptz_data;

int eptz_get_buffer_info(mi_eptz_config_param *aptconfig_para);

eptz_data *eptz_map_init(unsigned char *pWorkingBuffer, int working_buf_len, mi_eptz_para *apteptz_para);

int eptz_lib_map_gen(eptz_data *apteptzData, ldc_bin_mi_cfg *aptldc_bin_cfg, LDC_BIN_HANDLE *apldc_bin, int *aplbin_size);

int eptz_lib_parameter_set(eptz_data *apteptzData, mi_eptz_para *aptmi_erp_para);

void eptz_spherical2plane(pointQ15 *rc_Q15, Q15 fc_inv_Q15, Q15 nD1_Q15, pointQ15 *mc_Q15);

void eptz_geographic2spherical(sine_handle *aptsine_handle, Q15 phi_Q15, Q15 theta_Q15, pointQ15 *sc_Q15);

void eptz_matrix_Mx_apha(pointQ15 *sc_Q15, Q15 cos_apha_Q15, Q15 sin_apha_Q15, pointQ15 *rrc_Q15);

void eptz_matrix_My_beta(pointQ15 *rc_Q15, Q15 cos_beta_Q15, Q15 sin_beta_Q15, pointQ15 *rrc_Q15);

void eptz_matrix_Mz_gama(pointQ15 *rc_Q15, Q15 cos_gama_Q15, Q15 sin_gama_Q15, pointQ15 *rrc_Q15);

eptz_data *eptz_get_buffer_ptr(unsigned char *apucWorking_buf_ptr, int alWorking_buf_len, mi_eptz_config_param *aptconfig_para);

int eptz_LUT_init(short *aps16atan2, short *aps16sine, file_path_data *aptfile_path);

int eptz_out_init(eptz_data *apteptzData, mi_eptz_para *apteptz_para);

int eptz_dst_init(eptz_data *apteptzData, mi_eptz_para *apteptz_para);

int eptz_init(eptz_data *apteptzData, mi_eptz_para *apteptz_para);

int eptz_calculate(int alpan, int altilt, int alrotate, float afzoom, eptz_data *apteptz_data);

void eptz_map_save(Q15 *apfmapx_Q15, Q15 *apfmapy_Q15, unsigned int alwidth, unsigned int alheight, file_path_data *aptpath);

void eptz_map_read(float *apfmapx, float *apfmapy, unsigned int alwidth, unsigned int alheight, file_path_data *aptpath);

int eptz_process(int alpan, int altilt, int alrotate, float afzoom, eptz_data *apteptzData);

int eptz_parameter_set(int view_index, int pan, int tilt, int rotate, float zoom, int out_rot, eptz_data *apteptzData);

int eptz_map_gen(eptz_data *apteptzData);

void ldc_bin_header_set(MHAL_LDC_HEADER_T *apheader, eptz_data *apteptz_data);

#endif
