#ifndef _MHAL_CHIP_COMMON_ISP_DRV_PUB_DRV_ISP_IOCTLS_H_
#define _MHAL_CHIP_COMMON_ISP_DRV_PUB_DRV_ISP_IOCTLS_H_


typedef struct
{
    unsigned int nX;
    unsigned int nY;
    unsigned int nH;
    unsigned int nW;
    unsigned int nBufMiuAddr;
} IspRawCaptureCfg_t;

typedef struct
{
    unsigned int nX;
    unsigned int nY;
    unsigned int nH;
    unsigned int nW;
    unsigned int nSrcMiuAddr;
    unsigned int nDestMiuAddr;
} IspRawFetchCfg_t;

#endif
