#ifndef _MI_IVE_INTERNAL_H_
#define _MI_IVE_INTERNAL_H_

#include "mi_common_datatype.h"
#include "mi_ive_datatype.h"

#ifdef __cplusplus
extern "C" {
#endif

typedef enum
{
    E_MI_IVE_DMA_PADDING_MODE_NONE = 0,
    E_MI_IVE_DMA_PADDING_MODE_MIRROR1 = 1,
    E_MI_IVE_DMA_PADDING_MODE_REPLICATE1 = 2,
    E_MI_IVE_DMA_PADDING_MODE_MIRROR2 = 3,
    E_MI_IVE_DMA_PADDING_MODE_REPLICATE2 = 4,
    E_MI_IVE_DMA_PADDING_MODE_MAX = 5,
} MI_IVE_DMAPaddingMode_e;

struct MI_IVE_DMACtrl_s
{
    MI_IVE_DMAPaddingMode_e ePaddingMode;
    MI_U8 u8WidthIntval;
    MI_U8 u8HeightIntval;
    MI_U8 u8CopyLen;
    MI_U8 u8PaddingVal;
    MI_U8 bCopyFromTail;
};

typedef struct MI_IVE_DMACtrl_s MI_IVE_DMACtrl_t;

typedef enum
{
    MI_IVE_PADDING_MODE_INPUT_REFLECT = 1,
    MI_IVE_PADDING_MODE_INPUT_REPLICATE = 2,
    MI_IVE_PADDING_MODE_NONE = 3,
    MI_IVE_PADDING_MODE_OUTPUT = 4,
    MI_IVE_PADDING_MODE_MAX = 255,
} MI_IVE_PaddingMode_e;

typedef enum
{
    E_MI_IVE_ADD_EX_MODE_CONDITION = 0,
    E_MI_IVE_ADD_EX_MODE_MAX = 1,
} MI_IVE_AddExMode_e;

typedef struct MI_IVE_AddExCtrl_s
{
    MI_IVE_AddExMode_e eMode;
    MI_U0Q16 u0q16X;
    MI_U0Q16 u0q16Y;
} MI_IVE_AddExCtrl_t;

typedef enum
{
    E_MI_IVE_MEDIAN_FILTER_MODE_SQUARE = 0,
    E_MI_IVE_MEDIAN_FILTER_MODE_RHOMB = 1,
    E_MI_IVE_MEDIAN_FILTER_MODE_MAX = 2,
} MI_IVE_MedianFilterMode_e;

typedef enum
{
    MI_IVE_MEDIAN_FILTER_KERNEL_SIZE_3X3 = 0,
    MI_IVE_MEDIAN_FILTER_KERNEL_SIZE_5X5 = 1,
    MI_IVE_MEDIAN_FILTER_KERNEL_SIZE_MAX = 2,
} MI_IVE_MedianFilterKernelSize_e;

typedef struct MI_IVE_MedianFilterCtrl_s
{
    MI_IVE_MedianFilterMode_e eMode;
    MI_IVE_MedianFilterKernelSize_e eKernelSize;
} MI_IVE_MedianFilterCtrl_t;

MI_S32 MI_IVE_AllocateImage(MI_IVE_Image_t *pstImage, MI_IVE_ImageType_e eImageType, MI_U16 u16Stride, MI_U16 u16Width,
                            MI_U16 u16Height, char *pBufName);
MI_S32 MI_IVE_FreeImage(MI_IVE_Image_t *pstImage);
MI_S32 MI_IVE_AllocateBuffer(MI_IVE_MemInfo_t *pstBuffer, MI_U32 u32Size, char *pBufName);
MI_S32 MI_IVE_FreeBuffer(MI_IVE_MemInfo_t *pstBuffer);
MI_IVE_HANDLE MI_IVE_CreateEx(MI_IVE_PaddingMode_e ePaddingMode);
MI_S32 MI_IVE_DestroyEx(MI_IVE_HANDLE hHandle);
MI_S32 MI_IVE_MedianFilter(MI_IVE_HANDLE hHandle, MI_IVE_SrcImage_t *pstSrc, MI_IVE_DstImage_t *pstDst,
                           MI_IVE_MedianFilterCtrl_t *pstCtrl);
MI_S32 MI_IVE_AddEx(MI_IVE_HANDLE hHandle, MI_IVE_SrcImage_t *pstSrc1, MI_IVE_SrcImage_t *pstSrc2,
                    MI_IVE_DstImage_t *pstDst, MI_IVE_AddExCtrl_t *pstAddExCtrl, MI_BOOL bInstant);
MI_S32 MI_IVE_DMA(MI_IVE_HANDLE hHandle, MI_IVE_SrcImage_t *pstSrc, MI_IVE_DstImage_t *pstDst, MI_IVE_DMACtrl_t *pstCtrl);

#ifdef __cplusplus
}
#endif

#endif
