#ifndef _EIS_BASE_DYSHUTTER_H_
#define _EIS_BASE_DYSHUTTER_H_

#include "eis_algo.h"

typedef struct
{
    unsigned int max_shutter;
    unsigned int min_shutter;
    unsigned int interval;
    int reserved0;
    unsigned long long start_pts;
    unsigned int max_gyro;
    unsigned int shutter;
    unsigned int focal_x;
    unsigned int focal_y;
    unsigned int pi;
    int reserved1;
    unsigned long long denominator;
    unsigned int num;
    unsigned int den;
    unsigned short start_ptr;
    unsigned short end_ptr;
    unsigned short logger_size;
    unsigned short blur_pixel;
    unsigned char inited;
    eis_logger_t *logger;
    eis_drift_t *drift;
} eis_dyshutter_t;

void eis_base_dyshutter_param_parsing(eis_handle_t *handle, eis_dyshutter_t *param);

int eis_base_dyshutter_update_curMaxGyro(eis_dyshutter_t *param);

int eis_base_dyshutter_calculate_shutter(eis_dyshutter_t *param, MI_EIS_SHUTTER_OUT_t *out);

#endif
