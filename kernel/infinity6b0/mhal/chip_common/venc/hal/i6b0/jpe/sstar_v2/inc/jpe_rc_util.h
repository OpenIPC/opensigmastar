#ifndef _MHAL_CHIP_COMMON_VENC_HAL_I6B0_JPE_SSTAR_V2_INC_JPE_RC_UTIL_H_
#define _MHAL_CHIP_COMMON_VENC_HAL_I6B0_JPE_SSTAR_V2_INC_JPE_RC_UTIL_H_

#include "../../../common/inc/mhve_def.h"

typedef struct
{
    int16 sig;
    int16 exp;
} FLOAT_T;

typedef struct
{
    uint32 rd_ptr;
    uint32 wr_ptr;
    int32 size;
    int32 msb_rd;
    int32 msb_wr;
    int32 data[16];
} fw_util_queue_t;

int32 fw_util_min(int32 x, int32 y);

int32 fw_util_max(int32 x, int32 y);

int32 fw_util_min_max(int32 min, int32 max, int32 x);

FLOAT_T FINIT(int32 sig, int32 exp);

FLOAT_T FADD(FLOAT_T x, FLOAT_T y);

FLOAT_T FSUB(FLOAT_T x, FLOAT_T y);

FLOAT_T FMUL(FLOAT_T x, FLOAT_T y);

FLOAT_T FDIV(FLOAT_T x, FLOAT_T y);

FLOAT_T FLOG2(FLOAT_T x);

FLOAT_T FPOW2(FLOAT_T x);

int32 FINT(FLOAT_T x);

FLOAT_T FMINMAX(FLOAT_T min, FLOAT_T max, FLOAT_T x);

#endif
