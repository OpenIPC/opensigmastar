#include "cam_os_wrapper.h"
#include "mi_mve_internal.h"

MI_MVE_RET MI_MVE_Resize(MVE_HANDLE pMveHandle, MVE_SRC_IMAGE_S *pstSrc, MVE_DST_IMAGE_S *pstDst, MVE_RESIZE_CTRL_S *pstResizeCtrl, bool bInstant)
{
    MI_MVE_RET ret;
    uint16_t u16SrcWidth = pstSrc->u16Width;
    uint16_t u16SrcHeight = pstSrc->u16Height;
    uint16_t u16SrcStride = pstSrc->u16Stride[0];
    uint16_t u16DstWidth = pstDst->u16Width;
    uint16_t u16DstHeight = pstDst->u16Height;
    uint16_t u16DstStride = pstDst->u16Stride[0];
    int i;

    if (MVE_HwCheckHandle(pMveHandle) != 0)
        return MI_MVE_RET_INIT_ERROR;

    if (pstSrc->u16Width > pstSrc->u16Stride[0] || pstDst->u16Width > pstDst->u16Stride[0])
    {
        ALGO_PRINT(ALGO_MSG_ERR, "Input /output width can't bigger than intput / output stride\n");
        ret = MI_MVE_RET_INVALID_PARAMETER;
        goto EXIT;
    }

    switch (pstResizeCtrl->enMode)
    {
        case MVE_RESIZE_TYPE_U8C1:
            ret = MVE_ResizeBilinearC1(pstSrc->pu8Addr[0], u16SrcStride, u16SrcWidth, u16SrcHeight, pstDst->pu8Addr[0], u16DstStride,
                                       u16DstWidth, u16DstHeight);
            if (ret != MI_MVE_RET_SUCCESS)
                goto MALLOC_FAIL;
            break;
        case MVE_RESIZE_TYPE_U8C3_PLANAR:
            for (i = 0; i < 3; i++)
            {
                ret = MVE_ResizeBilinearC1(pstSrc->pu8Addr[i], u16SrcStride, u16SrcWidth, u16SrcHeight, pstDst->pu8Addr[i], u16DstStride,
                                           u16DstWidth, u16DstHeight);
                if (ret != MI_MVE_RET_SUCCESS)
                    goto MALLOC_FAIL;
            }
            break;
        case MVE_RESIZE_TYPE_U8C3_PACKAGE:
            ret = MVE_ResizeBilinearC3(pstSrc->pu8Addr[0], u16SrcStride * 3, u16SrcWidth, u16SrcHeight, pstDst->pu8Addr[0],
                                       u16DstStride * 3, u16DstWidth, u16DstHeight);
            if (ret != MI_MVE_RET_SUCCESS)
                goto MALLOC_FAIL;
            break;
        case MVE_RESIZE_TYPE_YUV420SP:
            if ((pstSrc->u16Height | pstSrc->u16Width | pstSrc->u16Stride[0]) & 1)
            {
                ALGO_PRINT(ALGO_MSG_ERR, "YUV420SP :  input height , width and stride must be the 2 align\n");
                ret = MI_MVE_RET_INVALID_PARAMETER;
                goto EXIT;
            }
            if ((pstDst->u16Height | pstDst->u16Width | pstDst->u16Stride[0]) & 1)
            {
                ALGO_PRINT(ALGO_MSG_ERR, "YUV420SP : output height , width and stride must be the 2 align\n");
                ret = MI_MVE_RET_INVALID_PARAMETER;
                goto EXIT;
            }
            ret = MVE_ResizeBilinearC1(pstSrc->pu8Addr[0], u16SrcStride, u16SrcWidth, u16SrcHeight, pstDst->pu8Addr[0], u16DstStride,
                                       u16DstWidth, u16DstHeight);
            if (ret != MI_MVE_RET_SUCCESS)
                goto MALLOC_FAIL;
            ret = MVE_ResizeBilinearC2(pstSrc->pu8Addr[1], u16SrcStride, u16SrcWidth >> 1, u16SrcHeight >> 1, pstDst->pu8Addr[1],
                                       u16DstStride, u16DstWidth >> 1, u16DstHeight >> 1);
            if (ret != MI_MVE_RET_SUCCESS)
                goto MALLOC_FAIL;
            break;
        default:
            ALGO_PRINT(ALGO_MSG_ERR, "enMode not supported~\n");
            ret = MI_MVE_RET_INVALID_PARAMETER;
            goto EXIT;
    }

    return ret;

MALLOC_FAIL:
    ALGO_PRINT(ALGO_MSG_ERR, "Buf is NULL \n");
    MVE_HwReport(pMveHandle, __FUNCTION__, MI_MVE_RET_MALLOC_ERROR);
    return ret;

EXIT:
    MVE_HwReport(pMveHandle, __FUNCTION__, ret);
    return ret;
}
