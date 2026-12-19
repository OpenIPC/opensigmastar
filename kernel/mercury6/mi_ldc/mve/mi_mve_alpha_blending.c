#include "cam_os_wrapper.h"
#include "mi_mve_internal.h"

static char __attribute__((used)) s_szMveVersion[] = "MVX1##M6######3d07e60#MVE##########XVM";

void MVE_CopyImage(uint8_t *pu8Src, uint32_t u32Width, uint32_t u32Height, uint32_t u32SrcStride, uint8_t *pu8Dst, uint32_t u32DstStride)
{
    uint32_t i;

    for (i = 0; i < u32Height; i++)
    {
        memcpy(pu8Dst, pu8Src, u32Width);
        pu8Src += u32SrcStride;
        pu8Dst += u32DstStride;
    }
}

static void MVE_BlendPlane(MVE_SRC_IMAGE_S *pstSrc1, MVE_SRC_IMAGE_S *pstSrc2, MVE_SRC_IMAGE_S *pstAlpha, MVE_DST_IMAGE_S *pstDst,
                           int s32Plane, int s32AlphaPlane, uint32_t u32Width, uint32_t u32Height)
{
    if (pstSrc2->pu8Addr[s32Plane] != pstDst->pu8Addr[s32Plane])
        MVE_CopyImage(pstSrc2->pu8Addr[s32Plane], u32Width, u32Height, pstSrc2->u16Stride[s32Plane], pstDst->pu8Addr[s32Plane],
                      pstDst->u16Stride[s32Plane]);

    SimdAlphaBlending(pstSrc1->pu8Addr[s32Plane], pstSrc1->u16Stride[s32Plane], u32Width, u32Height, 1, pstAlpha->pu8Addr[s32AlphaPlane],
                      pstAlpha->u16Stride[s32AlphaPlane], pstDst->pu8Addr[s32Plane], pstDst->u16Stride[s32Plane]);
}

MI_MVE_RET MI_MVE_AlphaBlending(MVE_HANDLE pMveHandle, MVE_SRC_IMAGE_S *pstSrc1, MVE_SRC_IMAGE_S *pstSrc2, MVE_SRC_IMAGE_S *pstAlpha, MVE_DST_IMAGE_S *pstDst, bool bInstant)
{
    MI_MVE_RET ret;
    uint16_t u16Width = pstSrc1->u16Width;
    uint16_t u16Height = pstSrc1->u16Height;
    int i;
    int s32PlaneNum;

    ret = MVE_HwCheckHandle(pMveHandle);
    if (ret != MI_MVE_RET_SUCCESS)
        return MI_MVE_RET_INIT_ERROR;

    if (pstSrc2->u16Width != pstSrc1->u16Width || pstAlpha->u16Width != pstSrc2->u16Width || pstDst->u16Width != pstAlpha->u16Width
        || pstSrc2->u16Height != pstSrc1->u16Height || pstAlpha->u16Height != pstSrc2->u16Height
        || pstDst->u16Height != pstAlpha->u16Height)
    {
        ALGO_PRINT(ALGO_MSG_ERR, "Width/height of src1/src2/alpha/destination images must be the same\n");
        ret = MI_MVE_RET_INVALID_PARAMETER;
        goto EXIT;
    }

    if (pstSrc1->enType != pstSrc2->enType || pstSrc1->enType != pstDst->enType)
    {
        ALGO_PRINT(ALGO_MSG_ERR, "Src1/src2/destination image format must be the same\n");
        ret = MI_MVE_RET_INVALID_PARAMETER;
        goto EXIT;
    }

    if (pstSrc1->enType != pstAlpha->enType)
    {
        ALGO_PRINT(ALGO_MSG_ERR, "Source/alpha image format must be the same\n");
        ret = MI_MVE_RET_INVALID_PARAMETER;
        goto EXIT;
    }

    switch (pstSrc1->enType)
    {
        case MVE_IMAGE_TYPE_U8C1:
        case MVE_IMAGE_TYPE_U8C3_PLANAR:
            s32PlaneNum = (pstSrc1->enType == MVE_IMAGE_TYPE_U8C1) ? 1 : 3;
            for (i = 0; i < s32PlaneNum; i++)
                MVE_BlendPlane(pstSrc1, pstSrc2, pstAlpha, pstDst, i, 0, u16Width, u16Height);
            break;
        case MVE_IMAGE_TYPE_YUV420SP:
            MVE_BlendPlane(pstSrc1, pstSrc2, pstAlpha, pstDst, 0, 0, u16Width, u16Height);
            MVE_BlendPlane(pstSrc1, pstSrc2, pstAlpha, pstDst, 1, 1, u16Width, u16Height >> 1);
            break;
        case MVE_IMAGE_TYPE_YUV422SP:
            MVE_BlendPlane(pstSrc1, pstSrc2, pstAlpha, pstDst, 0, 0, u16Width, u16Height);
            MVE_BlendPlane(pstSrc1, pstSrc2, pstAlpha, pstDst, 1, 1, u16Width, u16Height);
            break;
        case MVE_IMAGE_TYPE_YUV420P:
            MVE_BlendPlane(pstSrc1, pstSrc2, pstAlpha, pstDst, 0, 0, u16Width, u16Height);
            MVE_BlendPlane(pstSrc1, pstSrc2, pstAlpha, pstDst, 1, 1, u16Width >> 1, u16Height >> 1);
            MVE_BlendPlane(pstSrc1, pstSrc2, pstAlpha, pstDst, 2, 2, u16Width >> 1, u16Height >> 1);
            break;
        case MVE_IMAGE_TYPE_YUV422P:
            MVE_BlendPlane(pstSrc1, pstSrc2, pstAlpha, pstDst, 0, 0, u16Width, u16Height);
            MVE_BlendPlane(pstSrc1, pstSrc2, pstAlpha, pstDst, 1, 1, u16Width >> 1, u16Height);
            MVE_BlendPlane(pstSrc1, pstSrc2, pstAlpha, pstDst, 2, 2, u16Width >> 1, u16Height);
            break;
        case MVE_IMAGE_TYPE_U8C3_PACKAGE:
            if (pstSrc2->pu8Addr[0] != pstDst->pu8Addr[0])
                MVE_CopyImage(pstSrc2->pu8Addr[0], u16Width * 3, u16Height, pstSrc2->u16Stride[0] * 3, pstDst->pu8Addr[0],
                              pstDst->u16Stride[0] * 3);
            SimdAlphaBlending(pstSrc1->pu8Addr[0], pstSrc1->u16Stride[0] * 3, u16Width, u16Height, 3, pstAlpha->pu8Addr[0],
                              pstAlpha->u16Stride[0], pstDst->pu8Addr[0], pstDst->u16Stride[0] * 3);
            break;
        default:
            ALGO_PRINT(ALGO_MSG_ERR, "Input image format is not supported!!!\n");
            ret = MI_MVE_RET_INVALID_PARAMETER;
            goto EXIT;
    }

    return ret;

EXIT:
    MVE_HwReport(pMveHandle, __FUNCTION__, ret);
    return ret;
}
