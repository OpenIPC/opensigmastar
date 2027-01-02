#include "eis_base_integraler.h"

int eis_integraler_trapezoid_get_info(void)
{
    return sizeof(eis_base_integraler_t);
}

vec3_fixpt_t eis_integraler_trapezoid_accum(eis_base_integraler_t *integraler, int start, int end,
                                            eis_logger_t *logger)
{
    vec3_fixpt_t rod = {0, 0, 0};
    long long *out;
    int *gyro, *drift;
    int cnt, axis, i, cur, next;

    cnt = end - start;
    if (end < start)
        cnt += logger->size;
    for (axis = 0; axis < 3; axis++)
    {
        switch (axis)
        {
            case 1:
                gyro = logger->buffer[1];
                drift = logger->buffer[11];
                out = &rod.y;
                break;
            case 2:
                gyro = logger->buffer[2];
                drift = logger->buffer[12];
                out = &rod.z;
                break;
            default:
                gyro = logger->buffer[0];
                drift = logger->buffer[10];
                out = &rod.x;
                break;
        }
        for (i = start; i < start + cnt; i++)
        {
            cur = i >= logger->size ? i - logger->size : i;
            next = cur + 1 >= logger->size ? cur + 1 - logger->size : cur + 1;
            *out += (gyro[cur] - drift[cur] + (gyro[next] - drift[next])) >> 1;
        }
        *out = *out * integraler->den / integraler->sample_rate / integraler->num * integraler->pi * 16384000
               / integraler->denominator;
    }
    return rod;
}
