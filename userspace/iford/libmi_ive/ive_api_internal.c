#include <stdio.h>

#include "ive_common.h"
#include "mi_sys.h"

static MI_S32 _MI_IVE_AllocateMemory(char *pBufName, MI_U32 u32Size, MI_PHY *pphyAddr, MI_U8 **ppu8VirAddr)
{
    char   u8HeapName[32];
    MI_PHY phyAddr        = 0;
    MI_S32 s32Ret;

    if (!pBufName)
        return MI_IVE_ERR_NOMEM;

    snprintf(u8HeapName, sizeof(u8HeapName), "mma_heap_name0#%s", pBufName);
    s32Ret = MI_SYS_MMA_Alloc(0, (MI_U8 *)u8HeapName, u32Size, &phyAddr);
    if (s32Ret)
    {
        DBG_ERR("can't allocate from MI SYS (size: %d, ret: %x)\n", u32Size, s32Ret);
        return MI_IVE_ERR_NOMEM;
    }

    s32Ret = MI_SYS_Mmap(phyAddr, u32Size, (void **)ppu8VirAddr, TRUE);
    if (s32Ret)
    {
        DBG_ERR("can't map memory from MI SYS (phys: 0x%llx, size: %d, ret: %x)\n", phyAddr, u32Size, s32Ret);
        MI_SYS_MMA_Free(0, phyAddr);
        return MI_IVE_ERR_NOMEM;
    }

    *pphyAddr = phyAddr;
    CamOsMemset(*ppu8VirAddr, 0, u32Size);
    MI_IVE_FlushExternalMem(*ppu8VirAddr, u32Size);
    return MI_SUCCESS;
}

static void _MI_IVE_FreeMemory(MI_PHY phyAddr, MI_U8 *pu8VirAddr, MI_U32 u32Size)
{
    MI_S32 s32Ret;

    MI_IVE_FlushExternalMem(pu8VirAddr, u32Size);
    s32Ret = MI_SYS_Munmap(pu8VirAddr, u32Size);
    if (s32Ret)
        DBG_ERR("can't unmap %p from MI SYS (size: %d, ret: %x)\n", pu8VirAddr, u32Size, s32Ret);
    s32Ret = MI_SYS_MMA_Free(0, phyAddr);
    if (s32Ret)
        DBG_ERR("can't free %llx from MI SYS, ret: %x\n", phyAddr, s32Ret);
}

MI_S32 MI_IVE_AllocateImage(MI_IVE_Image_t *pstImage, MI_IVE_ImageType_e eImageType, MI_U16 u16Stride, MI_U16 u16Width,
                            MI_U16 u16Height, char *pBufName)
{
    MI_U32 u32Size[IVE_PLANE_MAX] = {0};
    int    i;

    CamOsMemset(pstImage, 0, sizeof(*pstImage));
    pstImage->eType          = eImageType;
    pstImage->u16Width       = u16Width;
    pstImage->u16Height      = u16Height;
    pstImage->azu16Stride[0] = u16Stride;
    if (_MI_IVE_GetPlaneSize(pstImage, u32Size))
    {
        pstImage->azu16Stride[0] = 0;
        return MI_IVE_ERR_ILLEGAL_PARAM;
    }

    switch (eImageType)
    {
        case E_MI_IVE_IMAGE_TYPE_YUV420P:
        case E_MI_IVE_IMAGE_TYPE_YUV422P:
        case E_MI_IVE_IMAGE_TYPE_U8C3_PLANAR:
            pstImage->azu16Stride[2] = u16Stride;
            /* fall through */
        case E_MI_IVE_IMAGE_TYPE_YUV420SP:
        case E_MI_IVE_IMAGE_TYPE_YUV420SP_NV21:
        case E_MI_IVE_IMAGE_TYPE_YUV422SP:
        case E_MI_IVE_IMAGE_TYPE_S8C2_PLANAR:
            pstImage->azu16Stride[1] = u16Stride;
            break;
        default:
            break;
    }

    for (i = 0; i < IVE_PLANE_MAX; i++)
    {
        if (u32Size[i]
            && _MI_IVE_AllocateMemory(pBufName, u32Size[i], &pstImage->aphyPhyAddr[i], &pstImage->apu8VirAddr[i]))
            goto FAIL;
    }
    return MI_SUCCESS;

FAIL:
    for (i = 0; i < IVE_PLANE_MAX; i++)
    {
        if (pstImage->apu8VirAddr[i])
            _MI_IVE_FreeMemory(pstImage->aphyPhyAddr[i], pstImage->apu8VirAddr[i], u32Size[i]);
    }
    CamOsMemset(pstImage, 0, sizeof(*pstImage));
    return MI_IVE_ERR_NOMEM;
}

MI_S32 MI_IVE_FreeImage(MI_IVE_Image_t *pstImage)
{
    MI_U32 u32Size[IVE_PLANE_MAX] = {0};
    MI_S32 s32Ret                 = _MI_IVE_GetPlaneSize(pstImage, u32Size);
    int    i;

    for (i = 0; i < IVE_PLANE_MAX; i++)
    {
        if (u32Size[i] && pstImage->apu8VirAddr[i])
            _MI_IVE_FreeMemory(pstImage->aphyPhyAddr[i], pstImage->apu8VirAddr[i], u32Size[i]);
    }
    CamOsMemset(pstImage, 0, sizeof(*pstImage));
    return s32Ret;
}

MI_S32 MI_IVE_AllocateBuffer(MI_IVE_MemInfo_t *pstBuffer, MI_U32 u32Size, char *pBufName)
{
    CamOsMemset(pstBuffer, 0, sizeof(*pstBuffer));
    pstBuffer->u32Size = u32Size;
    _MI_IVE_AllocateMemory(pBufName, u32Size, &pstBuffer->phyPhyAddr, &pstBuffer->pu8VirAddr);
    return pstBuffer->pu8VirAddr ? MI_SUCCESS : MI_IVE_ERR_NOMEM;
}

MI_S32 MI_IVE_FreeBuffer(MI_IVE_MemInfo_t *pstBuffer)
{
    if (pstBuffer->pu8VirAddr)
        _MI_IVE_FreeMemory(pstBuffer->phyPhyAddr, pstBuffer->pu8VirAddr, pstBuffer->u32Size);
    CamOsMemset(pstBuffer, 0, sizeof(*pstBuffer));
    return MI_SUCCESS;
}

MI_IVE_HANDLE MI_IVE_CreateEx(MI_IVE_PaddingMode_e ePaddingMode)
{
    MI_IVE_HANDLE hHandle;
    MI_S32        s32Ret;

    pthread_mutex_lock(&g_stHandleMutex);
    for (hHandle = MI_IVE_HANDLE_MAX; hHandle < IVE_HANDLE_MAX; hHandle++)
    {
        if (!g_stWrapperData.pstMveHandle[hHandle])
            break;
    }
    if (hHandle == IVE_HANDLE_MAX)
    {
        DBG_ERR("no idle handle\n");
        goto EXIT;
    }

    s32Ret = _MI_IVE_CreateInit(hHandle);
    if (s32Ret)
    {
        DBG_ERR("create init failed, ret=%x\n", s32Ret);
        hHandle = MI_IVE_HANDLE_MAX;
        goto EXIT;
    }

    if (MI_MVE_ConfigPadding(g_stWrapperData.pstMveHandle[hHandle], ePaddingMode))
    {
        DBG_ERR("config pading mode failed\n");
        s32Ret = MI_IVE_Destroy(hHandle);
        if (s32Ret)
            DBG_ERR("destroy handle %d failed\n", hHandle);
        hHandle = IVE_HANDLE_MAX;
    }

EXIT:
    pthread_mutex_unlock(&g_stHandleMutex);
    return hHandle;
}

MI_S32 MI_IVE_DestroyEx(MI_IVE_HANDLE hHandle)
{
    return MI_IVE_Destroy(hHandle);
}

MI_S32 MI_IVE_MedianFilter(MI_IVE_HANDLE hHandle, MI_IVE_SrcImage_t *pstSrc, MI_IVE_DstImage_t *pstDst,
                           MI_IVE_MedianFilterCtrl_t *pstCtrl)
{
    MI_IVE_Image_t            stSrc = {0}, stDst = {0};
    MI_IVE_MedianFilterCtrl_t stCtrl;
    MI_S32                    s32Ret;

    s32Ret = MI_IVE_CheckMedianFilter(hHandle, pstSrc, pstDst, pstCtrl);
    if (s32Ret)
        goto EXIT;
    s32Ret = MI_IVE_API_ENTER(hHandle, MI_IVE_DEBUG_OP_MEDIAN_FILTER, pstSrc->u16Width, pstSrc->u16Height);
    if (s32Ret)
        return s32Ret;

    MI_IVE_AssginMveImage(&stSrc, pstSrc);
    MI_IVE_AssginMveImage(&stDst, pstDst);
    stCtrl = *pstCtrl;
    IVE_COUNT(hHandle, MEDIAN_FILTER, u32SwCallTimes);
    MI_IVE_FlushInput(pstSrc, 0);
    s32Ret = MI_IVE_ConvertMveReturn(
        MI_MVE_Median_Filter(g_stWrapperData.pstMveHandle[hHandle], &stSrc, &stDst, &stCtrl, TRUE));
    if (!s32Ret)
        MI_IVE_FlushSetOutput(pstDst, NULL, NULL, 0);

EXIT:
    MI_IVE_API_EXIT(hHandle, MI_IVE_DEBUG_OP_MEDIAN_FILTER);
    return s32Ret;
}

MI_S32 MI_IVE_AddEx(MI_IVE_HANDLE hHandle, MI_IVE_SrcImage_t *pstSrc1, MI_IVE_SrcImage_t *pstSrc2,
                    MI_IVE_DstImage_t *pstDst, MI_IVE_AddExCtrl_t *pstAddExCtrl, MI_BOOL bInstant)
{
    MI_IVE_Image_t   stSrc1 = {0}, stSrc2 = {0}, stDst = {0};
    MI_IVE_AddCtrl_t stCtrl;
    MI_S32           s32Ret = MI_SUCCESS;

    stCtrl.eMode  = E_MI_IVE_ADD_MODE_ROUNDING;
    stCtrl.u0q16X = pstAddExCtrl->u0q16X;
    stCtrl.u0q16Y = pstAddExCtrl->u0q16Y;
    if (pstAddExCtrl->eMode != E_MI_IVE_ADD_EX_MODE_CONDITION)
    {
        DBG_ERR("err eMode=%d.\n", pstAddExCtrl->eMode);
        goto EXIT;
    }
    s32Ret = MI_IVE_CheckAdd(hHandle, pstSrc1, pstSrc2, pstDst, &stCtrl);
    if (s32Ret)
        goto EXIT;
    s32Ret = MI_IVE_API_ENTER(hHandle, MI_IVE_DEBUG_OP_ADD, pstSrc1->u16Width, pstSrc1->u16Height);
    if (s32Ret)
        return s32Ret;

    MI_IVE_AssginMveImage(&stSrc1, pstSrc1);
    MI_IVE_AssginMveImage(&stSrc2, pstSrc2);
    MI_IVE_AssginMveImage(&stDst, pstDst);
    stCtrl.eMode = MVE_ADD_MODE_CONDITION;
    MI_IVE_FlushInput(pstSrc1, 0);
    MI_IVE_FlushInput(pstSrc2, 0);
    IVE_COUNT(hHandle, ADD, u32SwCallTimes);
    s32Ret = MI_IVE_ConvertMveReturn(
        MI_MVE_Add(g_stWrapperData.pstMveHandle[hHandle], &stSrc1, &stSrc2, &stDst, &stCtrl, TRUE));
    if (!s32Ret)
        MI_IVE_FlushSetOutput(pstDst, NULL, NULL, 0);

EXIT:
    MI_IVE_API_EXIT(hHandle, MI_IVE_DEBUG_OP_ADD);
    return s32Ret;
}
