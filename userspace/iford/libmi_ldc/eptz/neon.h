#ifndef _NEON_H_
#define _NEON_H_

#include "q15.h"

void map2bin_map_float2Q15_neon(float *mapx, float *mapy, Q15 *mapx_Q15, Q15 *mapy_Q15, int size);

#endif
