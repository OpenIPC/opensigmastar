#include "cam_os_wrapper.h"
#include "hal_math.h"
#include "venc_macros.h"

uint64 g_u64Remainder;

int64 HAL_MATH_I64Clip3(int64 s64Min, int64 s64Max, int64 S64Value);
uint64 HAL_MATH_U64Clip3(uint64 u64Min, uint64 u64Max, uint64 u64Value);

int HAL_MATH_IntMin(int s32A, int s32B)
{
    return (s32A < s32B) ? s32A : s32B;
}

int HAL_MATH_IntMax(int s32A, int s32B)
{
    return (s32A > s32B) ? s32A : s32B;
}

int HAL_MATH_IntAbs(int s32A)
{
    return (s32A < 0) ? -s32A : s32A;
}

int HAL_MATH_IntClip3(int s32Low, int s32High, int s32Value)
{
    s32Value = HAL_MATH_IntMax(s32Value, s32Low);
    s32Value = HAL_MATH_IntMin(s32Value, s32High);
    return s32Value;
}

uint32 HAL_MATH_UintMin(uint32 u32A, uint32 u32B)
{
    return (u32A < u32B) ? u32A : u32B;
}

uint32 HAL_MATH_UintMax(uint32 u32A, uint32 u32B)
{
    return (u32A > u32B) ? u32A : u32B;
}

uint32 HAL_MATH_UintClip3(uint32 u32Low, uint32 u32High, uint32 u32Value)
{
    u32Value = HAL_MATH_UintMax(u32Value, u32Low);
    u32Value = HAL_MATH_UintMin(u32Value, u32High);
    return u32Value;
}

int64 HAL_MATH_I64Clip3(int64 s64Min, int64 s64Max, int64 S64Value)
{
    return (S64Value > s64Max) ? s64Max : ((S64Value < s64Min) ? s64Min : S64Value);
}

uint64 HAL_MATH_U64Clip3(uint64 u64Min, uint64 u64Max, uint64 u64Value)
{
    return (u64Value > u64Max) ? u64Max : ((u64Value < u64Min) ? u64Min : u64Value);
}

int32 HAL_MATH_CeilLog2(uint32 x)
{
    int32 s32Ret = 0;

    if (x == 1)
        return 0;
    x--;
    while (x)
    {
        x >>= 1;
        s32Ret++;
    }
    return s32Ret;
}
