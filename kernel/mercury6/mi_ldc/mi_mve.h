#ifndef _MI_MVE_H_
#define _MI_MVE_H_

#ifdef __KERNEL__
#include <linux/types.h>
#else
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#endif

#ifdef MVE_PHY_ADDR_64
typedef uint64_t MVE_PHY_ADDR;
#else
typedef uint32_t MVE_PHY_ADDR;
#endif

typedef void *MVE_HANDLE;

enum _MI_MVE_RET
{
    MI_MVE_RET_SUCCESS = 0,
    MI_MVE_RET_INIT_ERROR = 268435713,
    MI_MVE_RET_IC_CHECK_ERROR = 268435714,
    MI_MVE_RET_INVALID_HANDLE = 268435715,
    MI_MVE_RET_INVALID_PARAMETER = 268435716,
    MI_MVE_RET_INVALID_ADDRESS = 268435717,
    MI_MVE_RET_NOT_SUPPORT = 268435718,
    MI_MVE_RET_HARDWARE_TIMEOUT = 268435719,
    MI_MVE_RET_HARDWARE_ERROR = 268435720,
    MI_MVE_RET_HARDWARE_BUSY = 268435721,
    MI_MVE_RET_INVALID_BUFFER_NAME = 268435722,
    MI_MVE_RET_MALLOC_ERROR = 268435723,
};

typedef enum _MI_MVE_RET MI_MVE_RET;

enum _MVE_IMAGE_TYPE_E
{
    MVE_IMAGE_TYPE_U8C1 = 0,
    MVE_IMAGE_TYPE_S8C1 = 1,
    MVE_IMAGE_TYPE_YUV420SP = 2,
    MVE_IMAGE_TYPE_YUV422SP = 3,
    MVE_IMAGE_TYPE_YUV420P = 4,
    MVE_IMAGE_TYPE_YUV422P = 5,
    MVE_IMAGE_TYPE_S8C2_PACKAGE = 6,
    MVE_IMAGE_TYPE_S8C2_PLANAR = 7,
    MVE_IMAGE_TYPE_S16C1 = 8,
    MVE_IMAGE_TYPE_U16C1 = 9,
    MVE_IMAGE_TYPE_U8C3_PACKAGE = 10,
    MVE_IMAGE_TYPE_U8C3_PLANAR = 11,
    MVE_IMAGE_TYPE_S32C1 = 12,
    MVE_IMAGE_TYPE_U32C1 = 13,
    MVE_IMAGE_TYPE_S64C1 = 14,
    MVE_IMAGE_TYPE_U64C1 = 15,
    MVE_IMAGE_TYPE_BUTT = 255,
};

typedef enum _MVE_IMAGE_TYPE_E MVE_IMAGE_TYPE_E;

enum _MVE_MEM_ALLOC_TYPE_E
{
    MVE_MEM_ALLOC_TYPE_VIRTUAL = 0,
    MVE_MEM_ALLOC_TYPE_PHYSICAL = 1,
};

struct _MVE_IMG_INFO
{
    int16_t width;
    int16_t height;
};

typedef struct _MVE_IMG_INFO MVE_IMG_INFO;

struct _MVE_IMAGE_S
{
    MVE_IMAGE_TYPE_E enType;
    MVE_PHY_ADDR pu32PhyAddr[3];
    uint8_t *pu8Addr[3];
    uint16_t u16Stride[3];
    uint16_t u16Width;
    uint16_t u16Height;
    uint16_t u16Reserved;
};

typedef struct _MVE_IMAGE_S MVE_IMAGE_S;

typedef MVE_IMAGE_S MVE_SRC_IMAGE_S;

typedef MVE_IMAGE_S MVE_DST_IMAGE_S;

enum _MVE_RESIZE_MODE_E
{
    MVE_RESIZE_TYPE_U8C1 = 0,
    MVE_RESIZE_TYPE_U8C3_PLANAR = 1,
    MVE_RESIZE_TYPE_U8C3_PACKAGE = 2,
    MVE_RESIZE_TYPE_YUV420SP = 3,
    MVE_RESIZE_TYPE_BUTT = 255,
};

typedef enum _MVE_RESIZE_MODE_E MVE_RESIZE_MODE_E;

struct _MVE_RESIZE_CTRL_S
{
    MVE_RESIZE_MODE_E enMode;
};

typedef struct _MVE_RESIZE_CTRL_S MVE_RESIZE_CTRL_S;

MVE_HANDLE MI_MVE_Init(MVE_IMG_INFO *pstImgInfo);

MI_MVE_RET MI_MVE_Uninit(MVE_HANDLE pMveHandle);

MI_MVE_RET MI_MVE_AllocateImage(MVE_HANDLE pMveHandle, MVE_IMAGE_S *pstImage, MVE_IMAGE_TYPE_E enImageType, uint16_t u16Stride, uint16_t u16Width, uint16_t u16Height, const char *pszName, enum _MVE_MEM_ALLOC_TYPE_E enAllocType);

MI_MVE_RET MI_MVE_FreeImage(MVE_HANDLE pMveHandle, MVE_IMAGE_S *pstImage);

MI_MVE_RET MI_MVE_Resize(MVE_HANDLE pMveHandle, MVE_SRC_IMAGE_S *pstSrc, MVE_DST_IMAGE_S *pstDst, MVE_RESIZE_CTRL_S *pstResizeCtrl, bool bInstant);

uint32_t MI_MVE_MultibandWorkSize(uint16_t u16Width, uint16_t u16Height);

MI_MVE_RET MI_MVE_MultibandBlending(MVE_HANDLE pMveHandle, MVE_SRC_IMAGE_S *pstSrc1, MVE_SRC_IMAGE_S *pstSrc2, MVE_SRC_IMAGE_S *pstAlpha,
                                    MVE_SRC_IMAGE_S *pstAlphaLow, MVE_DST_IMAGE_S *pstDst, void *pWorkBuf);

MI_MVE_RET MI_MVE_AlphaBlending(MVE_HANDLE pMveHandle, MVE_SRC_IMAGE_S *pstSrc1, MVE_SRC_IMAGE_S *pstSrc2, MVE_SRC_IMAGE_S *pstAlpha, MVE_DST_IMAGE_S *pstDst, bool bInstant);

#endif
