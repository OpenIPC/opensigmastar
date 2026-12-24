#ifndef _MI_EPTZ_H_
#define _MI_EPTZ_H_

typedef void *EPTZ_DEV_HANDLE;

typedef void *LDC_BIN_HANDLE;

enum _mi_eptz_err
{
    MI_EPTZ_ERR_NONE = 512,
    MI_EPTZ_ERR_NOT_INIT = 513,
    MI_EPTZ_ERR_NOT_INIT_LUT = 514,
    MI_EPTZ_ERR_NOT_INIT_WORLD2CAM = 515,
    MI_EPTZ_ERR_NOT_INIT_OUT = 516,
    MI_EPTZ_ERR_INVALID_PARAMETER_EPTZ = 517,
    MI_EPTZ_ERR_INVALID_PARAMETER_DONUT = 518,
    MI_EPTZ_ERR_INVALID_PARAMETER_ERP = 519,
    MI_EPTZ_ERR_INVALID_PARAMETER_MAP_DOWNSAMPLE = 520,
    MI_EPTZ_ERR_OUT_OF_MEMORY = 521,
    MI_EPTZ_ERR_OUT_OF_MEMORY_BIN = 522,
    MI_EPTZ_ERR_IC_CHECK = 523,
    MI_EPTZ_ERR_PARSE_LINE_BUFFER = 524,
    MI_EPTZ_ERR_PARSE_FILE_READ = 525,
    MI_EPTZ_ERR_PARSE_LDC_MODE = 526,
    MI_EPTZ_ERR_PARSE_IMAGE_SIZE = 527,
    MI_EPTZ_ERR_PARSE_IMAGE_CENTER = 528,
    MI_EPTZ_ERR_PARSE_GRIDE_SIZE = 529,
    MI_EPTZ_ERR_PARSE_PAN_LIMIT = 530,
    MI_EPTZ_ERR_PARSE_TILT_LIMIT = 531,
    MI_EPTZ_ERR_PARSE_ZOOM_LIMIT = 532,
    MI_EPTZ_ERR_PARSE_ROTATE_LIMIT = 533,
    MI_EPTZ_ERR_PARSE_RADIUS_LIMIT = 534,
    MI_EPTZ_ERR_PARSE_FILE_IN_NONE = 535,
    MI_EPTZ_ERR_BIN_NOT_DONE = 536,
    MI_EPTZ_ERR_BIN_NOT_READY = 537,
    MI_EPTZ_ERR_PARSE_HW_LIMITATION = 538,
    MI_EPTZ_ERR_PARSE_STITCH_FAIL = 539,
    MI_EPTZ_ERR_MEM_ALLOCATE_FAIL = 540,
    MI_EPTZ_ERR_MEM_FREE_FAIL = 541,
    MI_EPTZ_ERR_LDC_SPLIT_ITERATIVE_FIND = 542,
    MI_EPTZ_ERR_LDC_OVER_MAX_TILE_NUMBER = 543,
    MI_EPTZ_ERR_LDC_BIN_OUT_WRITE = 544,
    MI_EPTZ_ERR_LDC_BIN_READ = 545,
    MI_EPTZ_ERR_INVALID_PARAMETER_CYLINDER = 546,
    MI_EPTZ_ERR_INVALID_PARAMETER_STITCH = 547,
    MI_EPTZ_ERR_FRAME_NUMBER = 548,
    MI_EPTZ_ERR_PARSE_FOV_OUT_1P = 549,
    MI_EPTZ_ERR_PARSE_DISPLACEMENT_MAP_SIZE = 550,
    MI_EPTZ_ERR_PARSE_SQUARE_INFORMATION = 551,
};

typedef enum _mi_eptz_err mi_eptz_err;

enum _mi_eptz_path
{
    PATH_IN_FOLDER = 0,
    PATH_OUT_FOLDER = 1,
    PATH_LDC_BIN = 2,
    PATH_SRC_IMAGE = 3,
    PATH_SRC_IMAGE_2 = 4,
    PATH_SRC_IMAGE_3 = 5,
    PATH_SRC_IMAGE_4 = 6,
    PATH_MAP_X = 7,
    PATH_MAP_Y = 8,
    PATH_MAP_X_2 = 9,
    PATH_MAP_Y_2 = 10,
    PATH_NUM = 11,
};

enum _mi_LDC_MODE
{
    LDC_MODE_4R_CM = 0,
    LDC_MODE_4R_WM = 1,
    LDC_MODE_1R = 2,
    LDC_MODE_2P_CM = 3,
    LDC_MODE_1P_CM = 4,
    LDC_MODE_1P_WM = 5,
    LDC_MODE_1O = 6,
    LDC_MODE_1R_WM = 7,
    LDC_MODE_2P_DM = 8,
    LDC_MODE_RSC = 9,
    LDC_MODE_1P_DM = 10,
    LDC_MODE_CYLINDER = 11,
    LDC_MODE_STITCH = 12,
    LDC_MODE_MAP2BIN = 13,
    LDC_MODE_ST_STITCH = 14,
};

typedef enum _mi_LDC_MODE mi_LDC_MODE;

struct _point
{
    int x;
    int y;
};

typedef struct _point point;

struct _mi_stitch_param
{
    int width;
    int height;
    int pan;
    int tilt;
    float zoom_h;
    float zoom_v;
    float fc;
    double matrix_buf[9];
    point b_up;
    point b_bottom;
    point i_up;
    point i_bottom;
    int fs_out_width;
    int fs_out_height;
    int s_out_width;
    int s_out_height;
    int s_out_w_tile;
    int s_out_h_tile;
    int fs_out_w_tile;
    int fs_out_h_tile;
};

typedef struct _mi_stitch_param mi_stitch_param;

struct _mi_eptz_config_param
{
    char path_name[11][512];
    int path_name_len[11];
    mi_LDC_MODE ldc_mode;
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
    int frame_cnt;
    mi_stitch_param s_param[2];
    int fov_out_1p;
    int map_width;
    int map_height;
    int map_width_tile;
    int map_height_tile;
    int square_width;
    int square_height;
    int squar_frame_number;
    int square_size;
};

typedef struct _mi_eptz_config_param mi_eptz_config_param;

struct _mi_eptz_para
{
    mi_eptz_config_param *ptconfig_para;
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
    float cx;
    float cy;
    int fov_out;
};

typedef struct _mi_eptz_para mi_eptz_para;

struct _stitch_info
{
    int x_info;
    int y_info;
    int r_width;
    int r_height;
};

typedef struct _stitch_info stitch_info;

struct _ldc_bin_info
{
    LDC_BIN_HANDLE ldc_bin_ptr[3];
    int ldc_bin_size[3];
    stitch_info region_info[3];
};

typedef struct _ldc_bin_info ldc_bin_info;

mi_eptz_err mi_eptz_config_parse(char *pfile_name, mi_eptz_config_param *tconfig_para);

int mi_eptz_get_buffer_info(mi_eptz_config_param *aptconfig_para);

mi_eptz_err mi_eptz_buffer_free(LDC_BIN_HANDLE pldc_bin);

EPTZ_DEV_HANDLE mi_eptz_runtime_init(unsigned char *pWorkingBuffer, int working_buf_len, mi_eptz_para *apteptz_para);

mi_eptz_err mi_eptz_runtime_map_gen(EPTZ_DEV_HANDLE apteptz_handle, mi_eptz_para *aptmi_eptz_para, LDC_BIN_HANDLE *pldc_bin, int *aplbin_size);

mi_eptz_err mi_donut_runtime_map_gen(EPTZ_DEV_HANDLE apteptz_handle, mi_eptz_para *aptmi_eptz_para, LDC_BIN_HANDLE *pldc_bin, int *aplbin_size);

mi_eptz_err mi_erp_runtime_map_gen(EPTZ_DEV_HANDLE apteptz_handle, mi_eptz_para *aptmi_erp_para, LDC_BIN_HANDLE *pldc_bin, int *aplbin_size);

mi_eptz_err mi_rsc_runtime_map_gen(EPTZ_DEV_HANDLE apteptz_handle, mi_eptz_para *aptmi_rsc_para, LDC_BIN_HANDLE *pldc_bin, int *aplbin_size);

mi_eptz_err mi_bypass_runtime_map_gen(EPTZ_DEV_HANDLE apteptz_handle, mi_eptz_para *aptmi_eptz_para, LDC_BIN_HANDLE *pldc_bin, int *aplbin_size);

mi_eptz_err mi_cylinder_runtime_map_gen(EPTZ_DEV_HANDLE apteptz_handle, mi_eptz_para *aptmi_cylinder_para, LDC_BIN_HANDLE *pldc_bin, int *aplbin_size);

mi_eptz_err mi_stitch_runtime_map_gen(EPTZ_DEV_HANDLE apteptz_handle, ldc_bin_info *ldc_bin_result);

mi_eptz_err mi_map2bin_runtime_map_gen(EPTZ_DEV_HANDLE apteptz_handle, mi_eptz_para *aptmi_map2bin_para, LDC_BIN_HANDLE *pldc_bin, int *aplbin_size);

mi_eptz_err mi_st_stitch_runtime_map_gen(EPTZ_DEV_HANDLE apteptz_handle, ldc_bin_info *ldc_bin_result);

mi_eptz_err mi_stitch_buffer_free(ldc_bin_info ldc_bin_result);

#endif
