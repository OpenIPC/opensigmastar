#ifndef _MI_EIS_ALGO_H_
#define _MI_EIS_ALGO_H_

typedef void *MI_EIS_ALGO_HANDLE;

enum _MI_EIS_ALGO_ERR
{
    MI_EIS_ERR_NONE = 512,
    MI_EIS_ERR_FILE_READ = 513,
    MI_EIS_ERR_IMG_READ = 514,
    MI_EIS_ERR_IMGLIST_FORMAT = 515,
    MI_EIS_ERR_TIME_ALIGN = 516,
    MI_EIS_ERR_USER_MATRIX_FORMAT = 517,
    MI_EIS_ERR_USER_SLICE_NUM = 518,
    MI_EIS_ERR_USER_SLICE_MATCH = 519,
    MI_EIS_ERR_EPTZ_PARA = 520,
    MI_EIS_ERR_EPTZ_BIN_EMPTY = 521,
    MI_EIS_ERR_EPTZ_CALIB_TYPE_ERR = 522,
    MI_EIS_ERR_MEM_ACCESS = 523,
    MI_EIS_ERR_SHUTTER_ERR_PARAMS = 524,
    MI_EIS_ERR_DROP_TOOMANY_FRAME = 525,
};

typedef enum _MI_EIS_ALGO_ERR MI_EIS_ALGO_ERR;

enum _MI_EIS_DEB_LEVEL
{
    mi_EIS_DEB_LEVL_ERR = 1,
    mi_EIS_DEB_LEVL_DEB_FUN = 2,
    mi_EIS_DEB_LEVL_DEB_PARAM = 4,
    mi_EIS_DEB_LEVL_DEB_INIT = 8,
    mi_EIS_DEB_LEVL_DEB_SIM_FSYNC = 16,
    mi_EIS_DEB_LEVL_DEB_UPDATE_LOGGER = 32,
    mi_EIS_DEB_LEVL_DEB_CAL_LIM = 64,
    mi_EIS_DEB_LEVL_DEB_ROT_VET = 128,
    mi_EIS_DEB_LEVL_DEB_CAL_SLICE_H = 256,
    mi_EIS_DEB_LEVL_DEB_INIT_OFFSET = 512,
    mi_EIS_DEB_LEVL_DEB_RSC = 1024,
    mi_EIS_DEB_LEVL_DEB_CAL_MAT = 2048,
    mi_EIS_DEB_LEVL_DEB_CALIB = 4096,
    mi_EIS_DEB_LEVL_DEB_EPTZ = 8192,
    mi_EIS_DEB_LEVL_DEB_UT = 16384,
    mi_EIS_DEB_LEVL_DEB_TIME = 32768,
    mi_EIS_DEB_LEVL_DEB_SMOOTHER = 65536,
    mi_EIS_DEB_LEVL_ALL = -1,
};

typedef enum _MI_EIS_DEB_LEVEL MI_EIS_DEB_LEVEL;

struct MI_EIS_ALGO_BLK_s
{
    int s32x;
    int s32y;
    int s32w;
    int s32h;
};

typedef struct MI_EIS_ALGO_BLK_s MI_EIS_ALGO_BLK_t;

struct MI_EIS_ALGO_BOUND_INFO_s
{
    short int max_x;
    short int max_y;
    short int min_x;
    short int min_y;
    short int map_w;
    short int map_h;
};

typedef struct MI_EIS_ALGO_BOUND_INFO_s MI_EIS_ALGO_BOUND_INFO_t;

struct MI_EIS_ALGO_MATRIX_s
{
    unsigned int u32eisMatrix[9];
};

typedef struct MI_EIS_ALGO_MATRIX_s MI_EIS_ALGO_MATRIX_t;

struct MI_EIS_ALGO_GYRO_ARG_FIFO_INFO_s
{
    unsigned char u8Gx_start;
    unsigned char u8Gx_end;
    unsigned char u8Gy_start;
    unsigned char u8Gy_end;
    unsigned char u8Gz_start;
    unsigned char u8Gz_end;
    unsigned char u8Ax_start;
    unsigned char u8Ax_end;
    unsigned char u8Ay_start;
    unsigned char u8Ay_end;
    unsigned char u8Az_start;
    unsigned char u8Az_end;
    unsigned char u8Temp_start;
    unsigned char u8Temp_end;
    unsigned char u8Bytes_pre_data;
    unsigned char u8Is_big_endian;
    short unsigned int u16Max_fifo_cnt;
};

typedef struct MI_EIS_ALGO_GYRO_ARG_FIFO_INFO_s MI_EIS_ALGO_GYRO_ARG_FIFO_INFO_t;

struct MI_EIS_ALGO_GYRO_INFO_s
{
    short unsigned int u16Num;
    short unsigned int u16Den;
    short unsigned int u16Sample_rate;
    short unsigned int u16Phs_dly;
};

typedef struct MI_EIS_ALGO_GYRO_INFO_s MI_EIS_ALGO_GYRO_INFO_t;

struct MI_EIS_GYRO_DRIFT_s
{
    int Offset_gx;
    int Offset_gy;
    int Offset_gz;
    int Offset_gx_std;
    int Offset_gy_std;
    int Offset_gz_std;
    int Offset_ax;
    int Offset_ay;
    int Offset_az;
    int Offset_ax_std;
    int Offset_ay_std;
    int Offset_az_std;
};

typedef struct MI_EIS_GYRO_DRIFT_s MI_EIS_GYRO_DRIFT_t;

struct MI_EIS_ALGO_INITPARAM_s
{
    MI_EIS_ALGO_GYRO_INFO_t m_gyro_info;
    MI_EIS_ALGO_BOUND_INFO_t m_boundrary_info;
    MI_EIS_DEB_LEVEL eDebug_lv;
    short unsigned int u16TotalLines;
    short unsigned int u16VbLines;
    short unsigned int u16UserSliceCnt;
    short unsigned int u16InputWidth;
    short unsigned int u16InputHeight;
    short unsigned int u16OutputWidth;
    short unsigned int u16OutputHeight;
    unsigned int u32RowTime;
    short unsigned int u16BinningX;
    short unsigned int u16BinningY;
};

typedef struct MI_EIS_ALGO_INITPARAM_s MI_EIS_ALGO_INITPARAM_t;

struct MI_EIS_ALGO_RUNTIMEPARAM_s
{
    MI_EIS_DEB_LEVEL eDebug_lv;
    unsigned char *u8input_buf;
    long long unsigned int u64frame_pts;
    long long unsigned int u64last_frame_pts;
    long long unsigned int u64gyro_pts;
    short unsigned int u16fifo_cnt_get;
    short unsigned int u16SuspendMatrix;
    short unsigned int u16FrameRate;
    short unsigned int u16GyroIsReady;
    unsigned int u32FocalLengthX_pix;
    unsigned int u32FocalLengthY_pix;
    unsigned int u32ShutterDuration;
    int s32UserMatrix[9];
    MI_EIS_ALGO_GYRO_ARG_FIFO_INFO_t *m_gyro_fifo_info;
};

typedef struct MI_EIS_ALGO_RUNTIMEPARAM_s MI_EIS_ALGO_RUNTIMEPARAM_t;

struct MI_EIS_ALGO_RUNTIMEOUT_s
{
    short unsigned int u16RealSliceCnt;
    MI_EIS_ALGO_MATRIX_t (*steisMatrixs_ptr)[12];
    MI_EIS_ALGO_BLK_t (*strsc_regions_ptr)[12];
};

typedef struct MI_EIS_ALGO_RUNTIMEOUT_s MI_EIS_ALGO_RUNTIMEOUT_t;

typedef enum _MI_EIS_ALGO_FIFO_STATE
{
    MI_EIS_FIFO_NORMAL = 0,
    MI_EIS_FIFO_FULL = 1,
} MI_EIS_ALGO_FIFO_STATE;

struct MI_EIS_SHUTTER_OUT_s
{
    unsigned int u32Shutter;
    unsigned char u8Valid;
};

typedef struct MI_EIS_SHUTTER_OUT_s MI_EIS_SHUTTER_OUT_t;

unsigned int MI_EIS_ALGO_GetInfo(MI_EIS_ALGO_INITPARAM_t *pstInitParam);

MI_EIS_ALGO_HANDLE MI_EIS_ALGO_Init(unsigned char *pBuf, unsigned int u32BufSize, MI_EIS_ALGO_INITPARAM_t *pstInitParam);

MI_EIS_ALGO_FIFO_STATE MI_EIS_CHECK_FIFO(MI_EIS_ALGO_HANDLE handle, MI_EIS_ALGO_RUNTIMEPARAM_t *pstRunParam);

MI_EIS_ALGO_ERR MI_EIS_UPDATE_GYRO(MI_EIS_ALGO_HANDLE handle, MI_EIS_ALGO_RUNTIMEPARAM_t *pstRunParam);

MI_EIS_ALGO_ERR MI_EIS_ALGO_Run(MI_EIS_ALGO_HANDLE handle, MI_EIS_ALGO_RUNTIMEOUT_t *pstRunOut);

MI_EIS_ALGO_ERR MI_EIS_GET_GYRODRIFT(MI_EIS_ALGO_HANDLE handle, MI_EIS_GYRO_DRIFT_t *pstDrift);

MI_EIS_ALGO_ERR MI_EIS_SET_GYRODRIFT(MI_EIS_ALGO_HANDLE handle, MI_EIS_GYRO_DRIFT_t *pstDrift);

int MI_EIS_GET_CALIB_STATUS(MI_EIS_ALGO_HANDLE handle);

MI_EIS_ALGO_ERR MI_EIS_START_CALIB(MI_EIS_ALGO_HANDLE handle, int time_ms);

MI_EIS_ALGO_ERR MI_EIS_ABORT_CALIB(MI_EIS_ALGO_HANDLE handle);

MI_EIS_ALGO_ERR MI_EIS_CALCULATE_SHUTTER(MI_EIS_ALGO_HANDLE handle, unsigned int *pu32Interval,
                                         MI_EIS_SHUTTER_OUT_t *pstOut);

#endif
