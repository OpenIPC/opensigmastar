#ifndef _IMPL_VENC_HAL_COMMON_HAL_IFADO_VENC_RATE_CONTROL_SOURCE_FRAME_RC_SS_RC_FW_UTIL_H_
#define _IMPL_VENC_HAL_COMMON_HAL_IFADO_VENC_RATE_CONTROL_SOURCE_FRAME_RC_SS_RC_FW_UTIL_H_

#include "cam_os_wrapper.h"
#include "ms_platform.h"

typedef struct
{
    s16 sig;
    s16 exp;
} FLOAT_T;

typedef struct
{
    unsigned int rd_ptr;
    unsigned int wr_ptr;
    unsigned int size;
    int msb_rd;
    int msb_wr;
    int data[16];
} fw_util_queue_t;

void fw_util_queue_init(fw_util_queue_t *queue, int size);

void fw_util_queue_put(fw_util_queue_t *queue, int item);

int fw_util_queue_get(fw_util_queue_t *queue);

int fw_util_queue_read(fw_util_queue_t *queue, int idx);

int fw_util_queue_last_idx(fw_util_queue_t *queue);

int fw_util_queue_empty(fw_util_queue_t *queue);

int fw_util_queue_full(fw_util_queue_t *queue);

int fw_util_queue_valid(fw_util_queue_t *queue);

s32 fw_util_abs(s32 x);

s32 fw_util_min(s32 x, s32 y);

u32 fw_util_umin(u32 x, u32 y);

s32 fw_util_max(s32 x, s32 y);

s32 fw_util_min_max(s32 min, s32 max, s32 x);

s64 fw_util_min_64b(s64 x, s64 y);

s64 fw_util_max_64b(s64 x, s64 y);

s64 fw_util_min_max_64b(s64 min, s64 max, s64 x);

s32 fw_util_round_divide(s32 dividend, s32 divisor);

u32 fw_util_min_max_ui(u32 min, u32 max, u32 x);

s32 fw_util_divide_ceil(s32 x, s32 divisor);

u32 fw_util_sqrt(u32 x);

s32 fw_util_msb(s32 max_bit, s32 input);

s32 fw_util_msb_u64(s32 max_bit, u64 input);

u32 fw_util_ceil_log2(u32 x);

s32 fw_util_align_floor(s32 x, s32 align);

s32 fw_util_align_ceil(s32 x, s32 align);

s32 fw_util_square(s32 x);

FLOAT_T SWFINIT(s32 sig, s32 exp);

FLOAT_T SWFADD(FLOAT_T x, FLOAT_T y);

FLOAT_T SWFSUB(FLOAT_T x, FLOAT_T y);

FLOAT_T SWFMUL(FLOAT_T x, FLOAT_T y);

FLOAT_T SWFDIV(FLOAT_T x, FLOAT_T y);

FLOAT_T SWFLOG2_wPrecision(FLOAT_T x, const int precision);

FLOAT_T SWFPOW2_wPrecision(FLOAT_T x, const int precision);

FLOAT_T SWFSQRT(FLOAT_T x);

int FCONVERTtoI(FLOAT_T x);

char *FCONVERTtoS(FLOAT_T x, char *szFloat);

FLOAT_T FINIT_U64(u64 sig, s32 exp);

s32 SWFINT(FLOAT_T x);

FLOAT_T FMIN(FLOAT_T x, FLOAT_T y);

FLOAT_T FMAX(FLOAT_T x, FLOAT_T y);

FLOAT_T FMINMAX(FLOAT_T min, FLOAT_T max, FLOAT_T x);

FLOAT_T FABS(FLOAT_T x);

int FGE(FLOAT_T x, FLOAT_T y);

int FGT(FLOAT_T x, FLOAT_T y);

int FEQ(FLOAT_T x, FLOAT_T y);

int FSIG(FLOAT_T x);

#endif
