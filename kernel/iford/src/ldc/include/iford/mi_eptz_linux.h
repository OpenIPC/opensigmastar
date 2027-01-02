#ifndef _INTERFACE_INCLUDE_LDC_IFORD_MI_EPTZ_LINUX_H_
#define _INTERFACE_INCLUDE_LDC_IFORD_MI_EPTZ_LINUX_H_


enum _mi_eptz_path
{
    PATH_IN_FOLDER = 0,
    PATH_OUT_FOLDER = 1,
    PATH_LDC_BIN = 2,
    PATH_SRC_IMAGE = 3,
    PATH_SRC_IMAGE_STITCH = 4,
    PATH_MAP_X = 5,
    PATH_MAP_Y = 6,
    PATH_MAP_X_STITCH = 7,
    PATH_MAP_Y_STITCH = 8,
    PATH_STITCH_FOLDER = 9,
    PATH_NUM = 10,
};

enum _mi_LDC_MODE
{
    LDC_MODE_INVALID = -1,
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
    LDC_MODE_PERSPECTIVE = 15,
    LDC_MODE_DOORBELL = 16,
};

typedef enum _mi_LDC_MODE mi_LDC_MODE;

enum _mi_TABLE_MODE
{
    TABLE_MODE_42x32_GRID = 0,
    TABLE_MODE_PER_PIXELS = 1,
    TABLE_MODE_PER_2_PIXELS = 2,
    TABLE_MODE_PER_4_PIXELS = 3,
    TABLE_MODE_PER_8_PIXELS = 4,
    TABLE_MODE_PER_16_PIXELS = 5,
    TABLE_MODE_PER_32_PIXELS = 6,
    TABLE_MODE_PER_64_PIXELS = 7,
    TABLE_MODE_NUM = 8,
};

typedef enum _mi_TABLE_MODE mi_TABLE_MODE;

enum _mi_SPLIT_MODE
{
    SPLIT_MODE_DEFAULT = 0,
    SPLIT_MODE_USE_CURVE_POLE = 1,
    SPLIT_MODE_IGNORE_INTERNAL_Y_SHIFT = 2,
};

typedef enum _mi_SPLIT_MODE mi_SPLIT_MODE;

struct _point
{
    short int x;
    short int y;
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

struct _mi_eptz_chnattr_t
{
    void *pConfigAddr;
    unsigned int u32ConfigSize;
    void *pCalibPolyBinAddr;
    unsigned int u32CalibPolyBinSize;
    unsigned int u32FloatXmapSize;
    unsigned int u32FloatYmapSize;
    void *pfloatXmapAddr;
    void *pfloatYmapAddr;
};

typedef struct _mi_eptz_chnattr_t mi_eptz_chnattr_t;

struct _mi_eptz_blk
{
    int x;
    int y;
    int w;
    int h;
};

typedef struct _mi_eptz_blk mi_eptz_blk;

struct _mi_eptz_doorbell
{
    float fx;
    float fy;
    float a;
    float b;
    float scale;
};

typedef struct _mi_eptz_doorbell mi_eptz_doorbell;

struct _mi_eptz_config_param
{
    char path_name[10][512];
    int path_name_len[10];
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
    int frame_cnt;
    int ldc_eis_split;
    int table_width;
    int xBaseBits;
    int yBaseBits;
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
    int stereo_detect_en;
    int stereo_calib_en;
    int stereo_calib_op_mode;
    int stereo_rectify_offset_x;
    int stereo_rectify_offset_y;
    int stereo_rectify_offset_rot;
    int isShowing;
    int l0_percentage;
    int ln_percentage;
    int minBlendStart;
    int output_offset_x;
    int output_offset_y;
    int x_resize_ratio;
    int y_resize_ratio;
    int calib_type;
    mi_eptz_chnattr_t *ptchnattr;
    int crop_en;
    mi_TABLE_MODE table_mode;
    int screen_width;
    int screen_height;
    int out_x;
    int out_y;
    int pixel_size;
    int VerticalNum;
    mi_SPLIT_MODE split_mode;
    int resize_crop_flag;
    int connect_type;
    int tileH_max;
    int bboxH_max;
    int disable_split_map;
    int mask_en;
    int LDC_max_tile_Num;
    int map_ratio;
    int ex_eis_para[32];
};

typedef struct _mi_eptz_config_param mi_eptz_config_param;

struct _zoom_lens_param
{
    float fov_h;
    float fov_v;
};

typedef struct _zoom_lens_param zoom_lens_param;

struct _mi_eptz_para
{
    mi_eptz_config_param tconfig_para;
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
    float m33[9];
    zoom_lens_param zl_param;
    mi_eptz_doorbell doorbell_param;
};

typedef struct _mi_eptz_para mi_eptz_para;

#endif
