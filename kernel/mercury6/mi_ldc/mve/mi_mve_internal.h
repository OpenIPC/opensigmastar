#ifndef _MI_MVE_INTERNAL_H_
#define _MI_MVE_INTERNAL_H_

#include "mi_mve.h"
#include "mi_mve_debug.h"

#define MVE_HANDLE_CHECK(handle)                                                                         \
    do                                                                                                   \
    {                                                                                                    \
        if (handle == NULL)                                                                              \
        {                                                                                                \
            ALGO_PRINT(ALGO_MSG_ERR, "The input handle is NULL while %s() is called!!\n", __FUNCTION__); \
            return MI_MVE_RET_INVALID_HANDLE;                                                            \
        }                                                                                                \
    } while (0)

typedef struct _MVE_MEM_INFO_S
{
    MVE_PHY_ADDR pu32PhyAddr;
    uint8_t *pu8VirAddr;
    uint32_t u32Size;
} MVE_MEM_INFO_S;

typedef struct _MVE_PYRAMID_BUF_S
{
    void *pBuf0;
    void *pBuf1;
} MVE_PYRAMID_BUF_S;

typedef struct _MVE_HANDLE_S
{
    uint32_t u32WorkBufSize;
    void *pWorkBuf;
    uint32_t u32Reserved0;
    void *pTmpBuf;
    int32_t s32Padding;
    uint32_t u32PyramidNum;
    MVE_PYRAMID_BUF_S *pstPyramid;
    uint32_t au32Reserved[13];
} MVE_HANDLE_S;

MI_MVE_RET MI_MVE_AllocateBuffer(MVE_HANDLE pMveHandle, MVE_MEM_INFO_S *pstBuffer, int32_t u32Size, const char *pszName, enum _MVE_MEM_ALLOC_TYPE_E enAllocType);
MI_MVE_RET MI_MVE_FreeBuffer(MVE_HANDLE pMveHandle, MVE_MEM_INFO_S *pstBuffer);
MI_MVE_RET MI_MVE_ConfigPadding(MVE_HANDLE pMveHandle, int32_t s32Padding);

MI_MVE_RET MI_MVE_MemPhysInit(void);
MI_MVE_RET MI_MVE_MemPhysRelease(void);
MI_MVE_RET MI_MVE_MemPhysAllocate(void);
MI_MVE_RET MI_MVE_MemPhysFree(void);

void MVE_HwReset(void);
void MVE_HwReport(MVE_HANDLE pMveHandle, const char *pszFunc, MI_MVE_RET ret);
int MVE_HwCheckHandle(MVE_HANDLE pMveHandle);
MI_MVE_RET MVE_HwInit(MVE_HANDLE pMveHandle, const char *pszFunc);
MI_MVE_RET MVE_HwDeinit(MVE_HANDLE pMveHandle);

int MVE_CheckPlatform(void);

void MVE_CopyImage(uint8_t *pu8Src, uint32_t u32Width, uint32_t u32Height, uint32_t u32SrcStride, uint8_t *pu8Dst, uint32_t u32DstStride);

void MVE_MulF32(const float *pf32Src0, const float *pf32Src1, float *pf32Dst, int32_t s32Len);
void MVE_ScaleF32(const float *pf32Src, float f32Scale, float *pf32Dst, int32_t s32Len);
void *MVE_Memcpy(void *pDst, const void *pSrc, uint32_t u32Size);

int MVE_ResizeBilinearC3(const uint8_t *src, int srcstride, int srcw, int srch, uint8_t *dst, int stride, int w, int h);
int MVE_ResizeBilinearC2(const uint8_t *src, int srcstride, int srcw, int srch, uint8_t *dst, int stride, int w, int h);
int MVE_ResizeBilinearC1(const uint8_t *src, int srcstride, int srcw, int srch, uint8_t *dst, int stride, int w, int h);

void SimdAlphaBlending(const uint8_t *src, size_t srcStride, size_t width, size_t height, size_t channelCount,
                       const uint8_t *alpha, size_t alphaStride, uint8_t *dst, size_t dstStride);

#endif
