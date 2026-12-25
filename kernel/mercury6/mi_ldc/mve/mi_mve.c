#include "cam_os_wrapper.h"
#include "mi_mve_internal.h"

MI_MVE_RET MI_MVE_AllocateImage(MVE_HANDLE pMveHandle, MVE_IMAGE_S *pstImage, MVE_IMAGE_TYPE_E enImageType, uint16_t u16Stride, uint16_t u16Width, uint16_t u16Height, const char *pszName, enum _MVE_MEM_ALLOC_TYPE_E enAllocType)
{
    int i;
    int s32Size;

    MVE_HANDLE_CHECK(pMveHandle);

    memset(pstImage, 0, sizeof(MVE_IMAGE_S));
    pstImage->enType = enImageType;
    pstImage->u16Width = u16Width;
    pstImage->u16Height = u16Height;

    s32Size = u16Stride * u16Height;

    switch (enImageType)
    {
        case MVE_IMAGE_TYPE_U8C1:
        case MVE_IMAGE_TYPE_S8C1:
            pstImage->pu8Addr[0] = CamOsMemAlloc(s32Size);
            pstImage->pu32PhyAddr[0] = (uintptr_t)pstImage->pu8Addr[0];
            pstImage->u16Stride[0] = u16Stride;
            if (pstImage->pu8Addr[0] == NULL)
                goto MALLOC_FAIL;
            break;
        case MVE_IMAGE_TYPE_YUV420SP:
            pstImage->pu8Addr[0] = CamOsMemAlloc(s32Size);
            pstImage->pu32PhyAddr[0] = (uintptr_t)pstImage->pu8Addr[0];
            pstImage->pu8Addr[1] = CamOsMemAlloc(s32Size >> 1);
            pstImage->pu32PhyAddr[1] = (uintptr_t)pstImage->pu8Addr[1];
            pstImage->u16Stride[0] = u16Stride;
            pstImage->u16Stride[1] = u16Stride;
            if (pstImage->pu8Addr[0] == NULL || pstImage->pu8Addr[1] == NULL)
                goto MALLOC_FAIL;
            break;
        case MVE_IMAGE_TYPE_YUV422SP:
        case MVE_IMAGE_TYPE_S8C2_PLANAR:
            pstImage->pu8Addr[0] = CamOsMemAlloc(s32Size);
            pstImage->pu32PhyAddr[0] = (uintptr_t)pstImage->pu8Addr[0];
            pstImage->pu8Addr[1] = CamOsMemAlloc(s32Size);
            pstImage->pu32PhyAddr[1] = (uintptr_t)pstImage->pu8Addr[1];
            pstImage->u16Stride[0] = u16Stride;
            pstImage->u16Stride[1] = u16Stride;
            if (pstImage->pu8Addr[0] == NULL || pstImage->pu8Addr[1] == NULL)
                goto MALLOC_FAIL;
            break;
        case MVE_IMAGE_TYPE_YUV420P:
            pstImage->pu8Addr[0] = CamOsMemAlloc(s32Size);
            pstImage->pu32PhyAddr[0] = (uintptr_t)pstImage->pu8Addr[0];
            pstImage->pu8Addr[1] = CamOsMemAlloc(s32Size >> 2);
            pstImage->pu32PhyAddr[1] = (uintptr_t)pstImage->pu8Addr[1];
            pstImage->pu8Addr[2] = CamOsMemAlloc(s32Size >> 2);
            pstImage->pu32PhyAddr[2] = (uintptr_t)pstImage->pu8Addr[2];
            pstImage->u16Stride[0] = u16Stride;
            pstImage->u16Stride[1] = u16Stride >> 1;
            pstImage->u16Stride[2] = u16Stride >> 1;
            if (pstImage->pu8Addr[0] == NULL || pstImage->pu8Addr[1] == NULL || pstImage->pu8Addr[2] == NULL)
                goto MALLOC_FAIL;
            break;
        case MVE_IMAGE_TYPE_YUV422P:
            pstImage->pu8Addr[0] = CamOsMemAlloc(s32Size);
            pstImage->pu32PhyAddr[0] = (uintptr_t)pstImage->pu8Addr[0];
            pstImage->pu8Addr[1] = CamOsMemAlloc(s32Size >> 1);
            pstImage->pu32PhyAddr[1] = (uintptr_t)pstImage->pu8Addr[1];
            pstImage->pu8Addr[2] = CamOsMemAlloc(s32Size >> 1);
            pstImage->pu32PhyAddr[2] = (uintptr_t)pstImage->pu8Addr[2];
            pstImage->u16Stride[0] = u16Stride;
            pstImage->u16Stride[1] = u16Stride >> 1;
            pstImage->u16Stride[2] = u16Stride >> 1;
            if (pstImage->pu8Addr[0] == NULL || pstImage->pu8Addr[1] == NULL || pstImage->pu8Addr[2] == NULL)
                goto MALLOC_FAIL;
            break;
        case MVE_IMAGE_TYPE_S8C2_PACKAGE:
        case MVE_IMAGE_TYPE_S16C1:
        case MVE_IMAGE_TYPE_U16C1:
            pstImage->pu8Addr[0] = CamOsMemAlloc(s32Size * 2);
            pstImage->pu32PhyAddr[0] = (uintptr_t)pstImage->pu8Addr[0];
            pstImage->u16Stride[0] = u16Stride;
            if (pstImage->pu8Addr[0] == NULL)
                goto MALLOC_FAIL;
            break;
        case MVE_IMAGE_TYPE_U8C3_PACKAGE:
            pstImage->pu8Addr[0] = CamOsMemAlloc(s32Size * 3);
            pstImage->pu32PhyAddr[0] = (uintptr_t)pstImage->pu8Addr[0];
            pstImage->u16Stride[0] = u16Stride;
            if (pstImage->pu8Addr[0] == NULL)
                goto MALLOC_FAIL;
            break;
        case MVE_IMAGE_TYPE_U8C3_PLANAR:
            pstImage->pu8Addr[0] = CamOsMemAlloc(s32Size);
            pstImage->pu32PhyAddr[0] = (uintptr_t)pstImage->pu8Addr[0];
            pstImage->pu8Addr[1] = CamOsMemAlloc(s32Size);
            pstImage->pu32PhyAddr[1] = (uintptr_t)pstImage->pu8Addr[1];
            pstImage->pu8Addr[2] = CamOsMemAlloc(s32Size);
            pstImage->pu32PhyAddr[2] = (uintptr_t)pstImage->pu8Addr[2];
            pstImage->u16Stride[0] = u16Stride;
            pstImage->u16Stride[1] = u16Stride;
            pstImage->u16Stride[2] = u16Stride;
            if (pstImage->pu8Addr[0] == NULL || pstImage->pu8Addr[1] == NULL || pstImage->pu8Addr[2] == NULL)
                goto MALLOC_FAIL;
            break;
        case MVE_IMAGE_TYPE_S32C1:
        case MVE_IMAGE_TYPE_U32C1:
            pstImage->pu8Addr[0] = CamOsMemAlloc(s32Size * 4);
            pstImage->pu32PhyAddr[0] = (uintptr_t)pstImage->pu8Addr[0];
            pstImage->u16Stride[0] = u16Stride;
            if (pstImage->pu8Addr[0] == NULL)
                goto MALLOC_FAIL;
            break;
        case MVE_IMAGE_TYPE_S64C1:
        case MVE_IMAGE_TYPE_U64C1:
            pstImage->pu8Addr[0] = CamOsMemAlloc(s32Size * 8);
            pstImage->pu32PhyAddr[0] = (uintptr_t)pstImage->pu8Addr[0];
            pstImage->u16Stride[0] = u16Stride;
            if (pstImage->pu8Addr[0] == NULL)
                goto MALLOC_FAIL;
            break;
        default:
            ALGO_PRINT(ALGO_MSG_ERR, "Format is not support!!\n");
            return MI_MVE_RET_INVALID_PARAMETER;
    }

    return MI_MVE_RET_SUCCESS;

MALLOC_FAIL:
    for (i = 0; i < 3; i++)
    {
        if (pstImage->pu8Addr[i] != NULL)
            CamOsMemRelease(pstImage->pu8Addr[i]);
    }
    memset(pstImage, 0, sizeof(MVE_IMAGE_S));

    return MI_MVE_RET_MALLOC_ERROR;
}

MI_MVE_RET MI_MVE_AllocateBuffer(MVE_HANDLE pMveHandle, MVE_MEM_INFO_S *pstBuffer, int32_t u32Size, const char *pszName, enum _MVE_MEM_ALLOC_TYPE_E enAllocType)
{
    MVE_HANDLE_CHECK(pMveHandle);

    pstBuffer->u32Size = u32Size;
    pstBuffer->pu8VirAddr = CamOsMemAlloc(u32Size);
    pstBuffer->pu32PhyAddr = (uintptr_t)pstBuffer->pu8VirAddr;
    if (pstBuffer->pu8VirAddr == NULL)
        return MI_MVE_RET_MALLOC_ERROR;

    return MI_MVE_RET_SUCCESS;
}

MI_MVE_RET MI_MVE_FreeImage(MVE_HANDLE pMveHandle, MVE_IMAGE_S *pstImage)
{
    MVE_HANDLE_CHECK(pMveHandle);

    switch (pstImage->enType)
    {
        case MVE_IMAGE_TYPE_U8C1:
        case MVE_IMAGE_TYPE_S8C1:
        case MVE_IMAGE_TYPE_S8C2_PACKAGE:
        case MVE_IMAGE_TYPE_S16C1:
        case MVE_IMAGE_TYPE_U16C1:
        case MVE_IMAGE_TYPE_U8C3_PACKAGE:
        case MVE_IMAGE_TYPE_S32C1:
        case MVE_IMAGE_TYPE_U32C1:
        case MVE_IMAGE_TYPE_S64C1:
        case MVE_IMAGE_TYPE_U64C1:
            if (pstImage->pu8Addr[0] == NULL)
                return MI_MVE_RET_INVALID_ADDRESS;
            CamOsMemRelease(pstImage->pu8Addr[0]);
            break;
        case MVE_IMAGE_TYPE_YUV420SP:
        case MVE_IMAGE_TYPE_YUV422SP:
        case MVE_IMAGE_TYPE_S8C2_PLANAR:
            if (pstImage->pu8Addr[0] != NULL)
                CamOsMemRelease(pstImage->pu8Addr[0]);
            if (pstImage->pu8Addr[1] == NULL)
                return MI_MVE_RET_INVALID_ADDRESS;
            CamOsMemRelease(pstImage->pu8Addr[1]);
            break;
        case MVE_IMAGE_TYPE_YUV420P:
        case MVE_IMAGE_TYPE_YUV422P:
        case MVE_IMAGE_TYPE_U8C3_PLANAR:
            if (pstImage->pu8Addr[0] != NULL)
                CamOsMemRelease(pstImage->pu8Addr[0]);
            if (pstImage->pu8Addr[1] != NULL)
                CamOsMemRelease(pstImage->pu8Addr[1]);
            if (pstImage->pu8Addr[2] == NULL)
                return MI_MVE_RET_INVALID_ADDRESS;
            CamOsMemRelease(pstImage->pu8Addr[2]);
            break;
        default:
            ALGO_PRINT(ALGO_MSG_ERR, "Format is not support!!\n");
            return MI_MVE_RET_INVALID_PARAMETER;
    }

    return MI_MVE_RET_SUCCESS;
}

MI_MVE_RET MI_MVE_FreeBuffer(MVE_HANDLE pMveHandle, MVE_MEM_INFO_S *pstBuffer)
{
    MVE_HANDLE_CHECK(pMveHandle);

    if (pstBuffer->pu8VirAddr == NULL)
        return MI_MVE_RET_INVALID_ADDRESS;
    CamOsMemRelease(pstBuffer->pu8VirAddr);

    return MI_MVE_RET_SUCCESS;
}

__attribute__((weak)) MI_MVE_RET MI_MVE_ConfigPadding(MVE_HANDLE pMveHandle, int32_t s32Padding)
{
    MVE_HANDLE_S *pstHandle = (MVE_HANDLE_S *)pMveHandle;

    MVE_HANDLE_CHECK(pMveHandle);

    pstHandle->s32Padding = s32Padding;

    return MI_MVE_RET_SUCCESS;
}

MVE_HANDLE MI_MVE_Init(MVE_IMG_INFO *pstImgInfo)
{
    MVE_HANDLE_S *pstHandle;

    pstHandle = CamOsMemCalloc(1, sizeof(MVE_HANDLE_S));
    if (pstHandle == NULL)
        return NULL;

    pstHandle->u32WorkBufSize = 0;
    pstHandle->pWorkBuf = NULL;
    pstHandle->u32Reserved0 = 0;
    pstHandle->pTmpBuf = NULL;
    pstHandle->s32Padding = 2;
    pstHandle->u32PyramidNum = 0;
    pstHandle->pstPyramid = NULL;

    if (!MVE_CheckPlatform())
    {
        ALGO_PRINT(ALGO_MSG_ERR, "The platform check is incorrect while %s() is called!!\n", __FUNCTION__);
        CamOsMemRelease(pstHandle);
        return NULL;
    }

    MVE_HwInit(pstHandle, __FUNCTION__);

    return pstHandle;
}

MI_MVE_RET MI_MVE_Uninit(MVE_HANDLE pMveHandle)
{
    MVE_HANDLE_S *pstHandle = (MVE_HANDLE_S *)pMveHandle;

    MVE_HANDLE_CHECK(pMveHandle);

    MVE_HwDeinit(pstHandle);

    if (pstHandle->pWorkBuf != NULL)
    {
        CamOsMemRelease(pstHandle->pWorkBuf);
        pstHandle->pWorkBuf = NULL;
        pstHandle->u32WorkBufSize = 0;
    }

    if (pstHandle->pTmpBuf != NULL)
    {
        CamOsMemRelease(pstHandle->pTmpBuf);
        pstHandle->pTmpBuf = NULL;
    }

    if (pstHandle->pstPyramid != NULL)
    {
        CamOsMemRelease(pstHandle->pstPyramid->pBuf0);
        CamOsMemRelease(pstHandle->pstPyramid->pBuf1);
        CamOsMemRelease(pstHandle->pstPyramid);
        pstHandle->pstPyramid = NULL;
        pstHandle->u32PyramidNum = 0;
    }

    CamOsMemRelease(pstHandle);

    return MI_MVE_RET_SUCCESS;
}
