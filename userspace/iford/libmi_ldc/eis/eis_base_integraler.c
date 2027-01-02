#include "eis_base_integraler.h"

int eis_base_integraler_get_info(int type)
{
    return eis_integraler_trapezoid_get_info();
}

void eis_base_integraler_init(eis_base_integraler_t *integraler, MI_EIS_ALGO_INITPARAM_t *param, int type)
{
    integraler->pi = 0xc90f;
    integraler->den = param->m_gyro_info.u16Den;
    integraler->denominator = 180LL * 1000 * 16384;
    integraler->num = param->m_gyro_info.u16Num;
    integraler->sample_rate = param->m_gyro_info.u16Sample_rate;
    integraler->accum = eis_integraler_trapezoid_accum;
}
