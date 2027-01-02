#ifndef _EIS_ALGO_H_
#define _EIS_ALGO_H_

#include "mi_eis_algo.h"
#include "eis_base_integraler.h"
#include "eis_base_smoother.h"
#include "quat_cal.h"

#define EIS_MAX_SLICE 30

typedef struct
{
    int running;
    unsigned int duration;
    int reserved;
    unsigned int start_time;
    int status;
    int reserved1;
    long long sum_x;
    long long sum_y;
    long long sum_z;
    long long sum_x2;
    long long sum_y2;
    long long sum_z2;
    long long sum_acc[6];
    long long cnt;
} eis_calib_t;

typedef struct
{
    int x;
    int y;
    int z;
    int x_std;
    int y_std;
    int z_std;
} eis_drift_t;

typedef struct
{
    eis_calib_t calib;
    eis_drift_t drift;
    int phase_delay;
    int gyro_ready;
    unsigned short sample_rate;
    unsigned short reserved0;
    unsigned char reserved1;
    unsigned char rsc_enable;
    unsigned char boundrary_enable;
    unsigned char reserved2;
    quat_fixpt_t quats[EIS_MAX_SLICE + 1];
    int inited;
    int lim_top;
    int lim_bottom;
    int lim_left;
    int lim_right;
    int slice_start[EIS_MAX_SLICE];
    int slice_end[EIS_MAX_SLICE];
    int user_matrix[9];
    unsigned int frame_step;
    int phase_offset;
    int last_gyro[3];
    int last_acc[3];
    int frame_cnt;
    int reserved3;
    unsigned long long frame_pts;
    int reserved4[8];
    int focal_x;
    int focal_y;
    int reserved5[10];
    unsigned short total_lines;
    unsigned short vb_lines;
    unsigned short binning_x;
    unsigned short binning_y;
    unsigned short in_w;
    unsigned short in_h;
    unsigned short out_w;
    unsigned short out_h;
    int reserved6;
    unsigned short user_slice_cnt;
    unsigned short frame_rate;
    unsigned short suspend_matrix;
    unsigned short reserved7;
    int reserved8[2];
    int bound_min_x;
    int bound_max_x;
    int bound_min_y;
    int bound_max_y;
    int row_time;
    unsigned int shutter;
    int frame_interval;
    eis_logger_t logger;
    eis_base_integraler_t *integraler;
    eis_base_smoother_t *smoother;
    int reserved9;
} eis_handle_t;

void eis_algo_set_value(eis_handle_t *handle, MI_EIS_ALGO_INITPARAM_t *param);

void eis_algo_varinit(eis_handle_t *handle);

int eis_algo_buffer_init(eis_handle_t *handle, unsigned int size);

void eis_algo_loggerinit(eis_handle_t *handle);

void eis_algo_gyro_paraminit(eis_handle_t *handle);

void eis_algo_eis_paraminit(eis_handle_t *handle);

int eis_algo_calc_gyro_offset(eis_handle_t *handle);

int eis_algo_static_calibration(eis_handle_t *handle, int x, int y, int z);

int eis_algo_set_singleRegion(eis_handle_t *handle, MI_EIS_ALGO_BLK_t *region, int index);

int eis_algo_set_region(eis_handle_t *handle, MI_EIS_ALGO_BLK_t *regions, int slice_cnt);

void eis_algo_find_rsc_start(eis_handle_t *handle, int *rotm, int *offset);

void eis_algo_cal_slice_st(eis_handle_t *handle, short total_lines, int slice_cnt, short width, short height);

void eis_algo_calc_lim(eis_handle_t *handle, int slice_cnt);

void eis_algo_set_framerate(eis_handle_t *handle, int frame_rate);

void eis_algo_set_calibration_duration(eis_handle_t *handle, int time_ms);

void eis_algo_set_calibration(eis_handle_t *handle, int start, int std_scale, int abort);

void eis_algo_update_logger_2(eis_handle_t *handle, int drop_cnt, int *vsync_offset,
                              MI_EIS_ALGO_RUNTIMEPARAM_t *param);

vec3_fixpt_t eis_algo_gyro2imgcoord(eis_handle_t *handle, vec3_fixpt_t *rod);

int eis_algo_calc_gyrophase(int lines, int row_time, int delay);

int eis_algo_check_gyro_status(eis_handle_t *handle);

void eis_algo_set_intrinsic(eis_handle_t *handle, MI_EIS_ALGO_RUNTIMEPARAM_t *param);

void eis_algo_set_runtimeparam(eis_handle_t *handle, MI_EIS_ALGO_RUNTIMEPARAM_t *param);

int eis_algo_calc_initial_offset(eis_handle_t *handle, int *rsc_start);

int eis_algo_calc_matrix(eis_handle_t *handle, short index, int *m33, short suspend);

int eis_algo_calc_rsc(eis_handle_t *handle, int rsc_start, MI_EIS_ALGO_RUNTIMEOUT_t *out);

#endif
