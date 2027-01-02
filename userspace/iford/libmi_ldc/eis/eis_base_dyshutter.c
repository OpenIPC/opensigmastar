#include <stdlib.h>
#include "eis_base_dyshutter.h"
#include "eis_debug.h"

#define MAX(a, b) ((a) > (b) ? (a) : (b))
#define MIN(a, b) ((a) < (b) ? (a) : (b))

void eis_base_dyshutter_param_parsing(eis_handle_t *handle, eis_dyshutter_t *param)
{
    param->num = handle->integraler->num;
    param->den = handle->integraler->den;
    param->pi = handle->integraler->pi;
    param->denominator = handle->integraler->denominator;
    param->max_shutter = 1000000 / handle->frame_rate;
    param->min_shutter = 1000;
    param->interval = 5000000 / handle->frame_rate;
    param->focal_x = handle->focal_x;
    param->focal_y = handle->focal_y;
    param->blur_pixel = 5;
    param->start_ptr = handle->logger.old_vsync;
    param->end_ptr = handle->logger.pre_vsync;
    param->logger = &handle->logger;
    param->drift = &handle->drift;
}

int eis_base_dyshutter_update_curMaxGyro(eis_dyshutter_t *param)
{
    int max = param->max_gyro;
    int start = param->start_ptr;
    int end = param->end_ptr;
    int *gyro_x, *gyro_y, *drift;
    int i, gx, gy;

    if (param->logger == NULL)
    {
        EIS_LOG(mi_EIS_DEB_LEVL_ERR, "[%s %d] Failed, aptMotionBlurInterParam meets wrong parameters\n", __func__,
                36);
        return MI_EIS_ERR_SHUTTER_ERR_PARAMS;
    }
    if (start > end)
        end += param->logger_size;
    gyro_x = param->logger->buffer[0];
    gyro_y = param->logger->buffer[1];
    drift = (int *)param->drift;
    for (i = start; i < end; i++)
    {
        if (i < param->logger_size)
        {
            gx = gyro_x[i] - drift[0];
            gy = gyro_y[i] - drift[0];
        }
        else
        {
            gx = gyro_x[i - param->logger_size] - drift[0];
            gy = gyro_y[i - param->logger_size] - drift[1];
        }
        max = MAX(max, abs(gx));
        max = MAX(max, abs(gy));
    }
    param->max_gyro = max;
    return MI_EIS_ERR_NONE;
}

int eis_base_dyshutter_calculate_shutter(eis_dyshutter_t *param, MI_EIS_SHUTTER_OUT_t *out)
{
    unsigned long long speed, shutter;

    if (param->den == 0 || param->num == 0 || param->denominator == 0 || param->focal_x == 0)
    {
        EIS_LOG(mi_EIS_DEB_LEVL_ERR, "[%s %d] Failed, aptMotionBlurInterParam meets wrong parameters\n", __func__,
                77);
        out->u8Valid = 0;
        out->u32Shutter = 0;
        param->shutter = 0;
        return MI_EIS_ERR_SHUTTER_ERR_PARAMS;
    }
    /* image speed in pixels per second */
    speed = (unsigned long long)param->max_gyro * param->den / param->num / 1000;
    speed = speed * param->pi * 16384000 / param->denominator;
    speed = (speed * param->focal_x / 100) >> 14;
    if (speed == 0)
        param->shutter = param->max_shutter;
    else
    {
        shutter = param->blur_pixel * 16384000 / speed;
        shutter = MIN(shutter, param->max_shutter);
        shutter = MAX(shutter, param->min_shutter);
        param->shutter = shutter / 1000 * 1000;
    }
    out->u32Shutter = param->shutter;
    out->u8Valid = 1;
    return MI_EIS_ERR_NONE;
}
