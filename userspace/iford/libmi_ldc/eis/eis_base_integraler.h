#ifndef _EIS_BASE_INTEGRALER_H_
#define _EIS_BASE_INTEGRALER_H_

#include "mi_eis_algo.h"
#include "quat_cal.h"

#define EIS_LOGGER_CNT  16
#define EIS_LOGGER_SIZE 256

/* ring buffers: 0-2 gyro samples, 10-12 the drift that belongs to each sample */
typedef struct
{
    int buffer_cnt;
    int *buffer[EIS_LOGGER_CNT];
    int size;
    int write_ptr;
    int last_ptr;
    int next_vsync;
    int last_high;
    int cur_vsync;
    int pre_vsync;
    int old_vsync;
    int drop_cnt;
    int drop_left;
} eis_logger_t;

typedef struct eis_base_integraler_s
{
    vec3_fixpt_t (*accum)(struct eis_base_integraler_s *integraler, int start, int end, eis_logger_t *logger);
    int reserved;
    long long denominator;
    int pi;
    int den;
    int num;
    int sample_rate;
} eis_base_integraler_t;

int eis_integraler_trapezoid_get_info(void);

vec3_fixpt_t eis_integraler_trapezoid_accum(eis_base_integraler_t *integraler, int start, int end,
                                            eis_logger_t *logger);

int eis_base_integraler_get_info(int type);

void eis_base_integraler_init(eis_base_integraler_t *integraler, MI_EIS_ALGO_INITPARAM_t *param, int type);

#endif
