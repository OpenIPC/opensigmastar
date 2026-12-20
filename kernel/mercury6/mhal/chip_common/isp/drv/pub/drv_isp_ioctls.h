#ifndef _CHIP_COMMON_ISP_DRV_PUB_DRV_ISP_IOCTLS_H_
#define _CHIP_COMMON_ISP_DRV_PUB_DRV_ISP_IOCTLS_H_

#include <asm-generic/int-ll64.h>

typedef struct
{
    u32 nX;
    u32 nY;
    u32 nH;
    u32 nW;
    u32 nBufMiuAddr;
} IspRawCaptureCfg_t;

typedef struct
{
    u32 nX;
    u32 nY;
    u32 nH;
    u32 nW;
    u32 nSrcMiuAddr;
    u32 nDestMiuAddr;
} IspRawFetchCfg_t;

#endif
