#ifndef _MI_EPTZ_LINUX_H_
#define _MI_EPTZ_LINUX_H_

typedef void *EPTZ_DEV_HANDLE;

typedef void *CJSON_HANDLE;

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
    MI_EPTZ_ERR_RSC_OUT_INIT = 550,
    MI_EPTZ_ERR_PARSE_DISPLACEMENT_MAP_SIZE = 551,
    MI_EPTZ_ERR_PARSE_SQUARE_INFORMATION = 552,
    MI_EPTZ_ERR_PARSE_BLENDING_INFORMATION = 553,
    MI_EPTZ_ERR_PARSE_OUTPUT_OFFSET = 554,
    MI_EPTZ_ERR_PARSE_RESIZE_RATIO = 555,
    MI_EPTZ_ERR_PARSE_CALIB_TYPE = 556,
    MI_EPTZ_ERR_OUT_SIZE_ALIGN = 557,
    MI_EPTZ_ERR_INPUT_SIZE_ALIGN = 558,
    MI_EPTZ_ERR_PARSE_LDC_EIS = 559,
    MI_EPTZ_ERR_PARSE_HW_LIMIT_TABLE_WITH = 560,
    MI_EPTZ_ERR_PARSE_CROP_EN = 561,
    MI_EPTZ_ERR_CROP_POS_MAP_NULL = 562,
    MI_EPTZ_ERR_INVALID_ROI_FIND = 563,
    MI_EPTZ_ERR_PARSE_TABLE_MODE = 564,
    MI_EPTZ_ERR_BIN_SIZE_CALCULATE = 565,
    MI_EPTZ_ERR_PARSE_JSON_FORMAT = 566,
    MI_EPTZ_ERR_RSC_PROCESS = 567,
    MI_EPTZ_ERR_EIS_SPLIT_TILE_NUM = 568,
    MI_EPTZ_ERR_EIS_SPLIT_FLAG = 569,
    MI_EPTZ_ERR_TIME_LOG_INIT = 570,
    MI_EPTZ_ERR_TIME_LOG_SHOW = 571,
    MI_EPTZ_ERR_RSC_FLOAT_TO_FIX = 572,
    MI_EPTZ_ERR_RSC_FIX_TO_FLOAT = 573,
    MI_EPTZ_ERR_ST_STITCH_AUTOCROP = 574,
    MI_EPTZ_ERR_REGION_FIND_REFINE = 575,
    MI_EPTZ_ERR_MULTIVIEW_CHECK_PARAM = 576,
    MI_EPTZ_ERR_MULTIVIEW_CHECK_SCREEN_SCOPE = 577,
    MI_EPTZ_ERR_MULTIVIEW_CHECK_VIEW_SCOPE = 578,
    MI_EPTZ_ERR_MULTIVIEW_CHECK_LDC_MODE = 579,
    MI_EPTZ_ERR_ZOOM_LENS_INIT = 580,
    MI_EPTZ_ERR_PIXEL_SIZE = 581,
    MI_EPTZ_ERR_PF_OUTCONFIG = 582,
    MI_EPTZ_ERR_PF_INCONFIG = 583,
    MI_EPTZ_ERR_PF_PARA = 584,
    MI_EPTZ_ERR_INVALID_POINTER = 585,
    MI_EPTZ_ERR_CHECK_PARA_FAIL = 586,
};

typedef enum _mi_eptz_err mi_eptz_err;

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

struct _mi_eptz_map_info
{
    int in_width;
    int in_height;
    int out_width;
    int out_height;
    int map_width;
    int map_height;
    int grid_size;
};

typedef struct _mi_eptz_map_info mi_eptz_map_info;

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

struct _camera_intrinsic_para
{
    int xc;
    int yc;
    int focal;
};

typedef struct _camera_intrinsic_para camera_intrinsic_para;

struct _boundary_info
{
    short int max_x;
    short int max_y;
    short int min_x;
    short int min_y;
    short int map_w;
    short int map_h;
    zoom_lens_param zl_data;
    short int outer2undist_w;
    short int outer2undist_h;
    camera_intrinsic_para intr_para;
    int distort_intensity;
};

typedef struct _boundary_info boundary_info;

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

struct _mi_pf_buffer
{
    int pf_inputPointX[4];
    int pf_inputPointY[4];
    int edgeCornerX[4][2];
    int edgeCornerY[4][2];
    int edgePointNum[4];
};

typedef struct _mi_pf_buffer mi_pf_buffer;

struct _mi_pf_para
{
    mi_eptz_para *p_pfmode_para_in;
    mi_eptz_para *p_pfmode_para_out;
    mi_pf_buffer pf_buffer;
};

typedef struct _mi_pf_para mi_pf_para;

mi_eptz_err mi_eptz_config_parse(char *pszFileName, mi_eptz_para *ptconfig_para);

mi_eptz_err mi_eptz_config_set(mi_eptz_chnattr_t *ptchnattr, mi_eptz_para *ptconfig_para);

int mi_eptz_get_buffer_info(mi_eptz_para *ptconfig_para);

EPTZ_DEV_HANDLE mi_eptz_runtime_init(void *pWorkingBuffer, int working_buf_len, mi_eptz_para *ptconfig_para);

mi_eptz_err mi_eptz_runtime_bin_size(EPTZ_DEV_HANDLE eptz_handle, mi_eptz_para *ptconfig_para, int *pbin_size);

mi_eptz_err mi_eptz_runtime_bin_gen(EPTZ_DEV_HANDLE eptz_handle, void **ppbin_buf, int *pbin_size);

mi_eptz_err mi_eptz_cjson_parse(void *pConfigAddr, mi_eptz_para **pptconfig_para, CJSON_HANDLE *pcjson_handle);

mi_eptz_err mi_eptz_cjson_free(CJSON_HANDLE cjson_handle);

CJSON_HANDLE mi_eptz_cjson_parse_mulview(void *pConfigAddr);

mi_eptz_err mi_eptz_cjson_fill_eptzPara(CJSON_HANDLE cjson_handle, int view_index, mi_eptz_para **pptconfig_para);

int mi_eptz_cjson_get_viewNum(CJSON_HANDLE cjson_handle);

int mi_eptz_cjson_get_screenUpdate(CJSON_HANDLE cjson_handle);

int mi_eptz_cjson_get_viewUpdate(CJSON_HANDLE cjson_handle, int view_index);

mi_eptz_err mi_eptz_buffer_free(void **ppbuf);

int mi_eptz_check_para(EPTZ_DEV_HANDLE eptz_handle, mi_eptz_para *ptconfig_para);

int mi_eptz_get_pf_buffer_info(mi_pf_para *ptpf_para);

int mi_eptz_runtime_map_gen(EPTZ_DEV_HANDLE eptz_handle, mi_eptz_para *ptconfig_para, void **pldc_bin, int *pbin_size);

int mi_eptz_runtime_float_map_gen(EPTZ_DEV_HANDLE eptz_handle, float *pmapx, float *pmapy, mi_eptz_map_info *pmap_info);

EPTZ_DEV_HANDLE mi_eptz_runtime_pf_init(void *pWorkingBuffer, int working_buf_len, mi_pf_para *ptpf_para);

mi_eptz_err mi_eptz_runtime_pf_point(EPTZ_DEV_HANDLE eptz_handle, mi_pf_para *ptpf_para, void *ptpoint_out, void *ptpoint_in);

mi_eptz_err mi_get_map_boundary(EPTZ_DEV_HANDLE eptz_handle, boundary_info *ptboundary);

#endif
