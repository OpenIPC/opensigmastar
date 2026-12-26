#include "cam_os_wrapper.h"
#include "inc/hal_math.h"

uint64 g_u64Remainder;

int64 HalVcodecMathI64Clip3(int64 s64Min, int64 s64Max, int64 S64Value);
uint64 HalVcodecMathU64Clip3(uint64 u64Min, uint64 u64Max, uint64 u64Value);

int HalVcodecMathIntMin(int s32A, int s32B)
{
    return (s32A < s32B) ? s32A : s32B;
}

int HalVcodecMathIntMax(int s32A, int s32B)
{
    return (s32A > s32B) ? s32A : s32B;
}

int HalVcodecMathIntAbs(int s32A)
{
    return (s32A < 0) ? -s32A : s32A;
}

int HalVcodecMathIntClip3(int s32Low, int s32High, int s32Value)
{
    s32Value = HalVcodecMathIntMax(s32Value, s32Low);
    s32Value = HalVcodecMathIntMin(s32Value, s32High);
    return s32Value;
}

uint32 HalVcodecMathUintMin(uint32 u32A, uint32 u32B)
{
    return (u32A < u32B) ? u32A : u32B;
}

uint32 HalVcodecMathUintMax(uint32 u32A, uint32 u32B)
{
    return (u32A > u32B) ? u32A : u32B;
}

uint32 HalVcodecMathUintClip3(uint32 u32Low, uint32 u32High, uint32 u32Value)
{
    u32Value = HalVcodecMathUintMax(u32Value, u32Low);
    u32Value = HalVcodecMathUintMin(u32Value, u32High);
    return u32Value;
}

int64 HalVcodecMathI64Clip3(int64 s64Min, int64 s64Max, int64 S64Value)
{
    return (S64Value > s64Max) ? s64Max : ((S64Value < s64Min) ? s64Min : S64Value);
}

uint64 HalVcodecMathU64Clip3(uint64 u64Min, uint64 u64Max, uint64 u64Value)
{
    return (u64Value > u64Max) ? u64Max : ((u64Value < u64Min) ? u64Min : u64Value);
}

int32 HalVcodecMathCeilLog2(uint32 x)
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
