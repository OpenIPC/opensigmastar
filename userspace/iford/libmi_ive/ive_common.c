#include <string.h>

#include "ive_common.h"
#include "mi_sys.h"

#define CHECK(cond, fmt, args...)            \
    do                                       \
    {                                        \
        if (!(cond))                         \
        {                                    \
            DBG_ERR(fmt "\n", ##args);       \
            return MI_IVE_ERR_ILLEGAL_PARAM; \
        }                                    \
    } while (0)

#define CHECK_HANDLE(hHandle)                   \
    do                                          \
    {                                           \
        if (MI_IVE_CheckHandle(hHandle))        \
            return MI_IVE_ERR_ILLEGAL_PARAM;    \
    } while (0)

#define CHECK_SIZE(a, b, name1, name2)                                                                     \
    CHECK((a)->u16Width == (b)->u16Width && (a)->u16Height == (b)->u16Height,                              \
          "err " name1 " w/h=%d/%d and " name2 " w/h=%d/%d", (a)->u16Width, (a)->u16Height, (b)->u16Width, \
          (b)->u16Height)

#define CHECK_HW(result)                     \
    do                                       \
    {                                        \
        if (result)                          \
            return MI_IVE_ERR_ILLEGAL_PARAM; \
    } while (0)

#define IS_TYPE(image, type) ((image)->eType == E_MI_IVE_IMAGE_TYPE_##type)

MI_U8 MI_IVE_DEBUG_GetOpRecordIdx(MI_IVE_HANDLE hHandle, MI_IVE_DEBUG_Op_e eOp)
{
    MI_IVE_UserDebugInfo_t *pstInfo = g_stWrapperData.pDebugInfo[hHandle];
    MI_U8                   u8Next  = pstInfo->u8NextRecoedIdx++;
    MI_U8                   i;

    for (i = 0; i < 8; i++)
    {
        if (pstInfo->u8RecordOpArr[i] == eOp)
            return i;
    }

    i = u8Next % 8;
    pstInfo->u8RecordOpArr[i]      = eOp;
    pstInfo->u32HwCallTimes[i]     = 0;
    pstInfo->u32SwCallTimes[i]     = 0;
    pstInfo->u32HwSwitchSwTimes[i] = 0;
    pstInfo->u32ApiTimeCostNs[i]   = 0;
    return i;
}

void MI_IVE_DEBUG_InitUsrDbgInfo(MI_IVE_HANDLE hHandle, void *pDebugMemUsrVa)
{
    MI_IVE_UserDebugInfo_t *pstInfo = pDebugMemUsrVa;

    g_stWrapperData.pDebugInfo[hHandle] = pstInfo;
    if (pstInfo)
    {
        pstInfo->u8NextRecoedIdx = 0;
        memset(pstInfo->u8RecordOpArr, MI_IVE_DEBUG_OP_MAX, sizeof(pstInfo->u8RecordOpArr));
    }
}

void MI_IVE_DEBUG_DeinitUsrDbgInfo(MI_IVE_HANDLE hHandle)
{
    g_stWrapperData.pDebugInfo[hHandle] = NULL;
}

MI_S32 MI_IVE_API_ENTER(MI_IVE_HANDLE hHandle, MI_IVE_DEBUG_Op_e eOp, MI_U16 u16CurWidth, MI_U16 u16CurHeight)
{
    MI_IVE_UserDebugInfo_t *pstInfo;

    if (CamOsAtomicCompareAndSwap(&g_stWrapperData.stHandleStatus[hHandle], 0, 1))
    {
        DBG_ERR("repeat call\n");
        return MI_IVE_ERR_NOT_PERM;
    }

    pstInfo = g_stWrapperData.pDebugInfo[hHandle];
    if (pstInfo)
    {
        CamOsGetMonotonicTime(&pstInfo->stApiStart);
        pstInfo->eCurOp       = eOp;
        pstInfo->u16CurWidth  = u16CurWidth;
        pstInfo->u16CurHeight = u16CurHeight;
    }
    return MI_SUCCESS;
}

MI_S32 MI_IVE_API_EXIT(MI_IVE_HANDLE hHandle, MI_IVE_DEBUG_Op_e eOp)
{
    MI_IVE_UserDebugInfo_t *pstInfo;
    MI_U8                   u8Idx;

    CamOsAtomicCompareAndSwap(&g_stWrapperData.stHandleStatus[hHandle], 1, 0);

    pstInfo = g_stWrapperData.pDebugInfo[hHandle];
    if (pstInfo)
    {
        u8Idx                 = MI_IVE_DEBUG_GetOpRecordIdx(hHandle, eOp);
        pstInfo->eCurOp       = MI_IVE_DEBUG_OP_MAX;
        pstInfo->u16CurWidth  = 0;
        pstInfo->u16CurHeight = 0;
        CamOsGetMonotonicTime(&pstInfo->stApiEnd);
        pstInfo->u32ApiTimeCostNs[u8Idx] = (pstInfo->stApiEnd.nSec - pstInfo->stApiStart.nSec) * 1000000000U
                                           + (pstInfo->stApiEnd.nNanoSec - pstInfo->stApiStart.nNanoSec);
    }
    return MI_SUCCESS;
}

MI_S32 MI_IVE_ConvertMveReturn(MI_S32 s32MveRet)
{
    MI_S32 s32Ret;

    if (s32MveRet == MVE_OK)
        return MI_SUCCESS;

    switch (s32MveRet)
    {
        case MVE_ERR_NULL_HANDLE:
            s32Ret = MI_IVE_ERR_INVALID_CHNID;
            break;
        case MVE_ERR_ILLEGAL_PARAM:
        case MVE_ERR_NULL_PTR:
            s32Ret = MI_IVE_ERR_ILLEGAL_PARAM;
            break;
        case MVE_ERR_NOT_ALLOCATED:
            s32Ret = MI_IVE_ERR_NULL_PTR;
            break;
        case MVE_ERR_NOT_SUPPORTED:
            s32Ret = MI_IVE_ERR_NOT_SUPPORT;
            break;
        case MVE_ERR_TIMEOUT:
            s32Ret = MI_IVE_ERR_SYS_TIMEOUT;
            break;
        case MVE_ERR_BUSY:
            s32Ret = MI_IVE_ERR_BUSY;
            break;
        case MVE_ERR_NO_MEMORY:
            s32Ret = MI_IVE_ERR_BUF_EMPTY;
            break;
        default:
            s32Ret = MI_IVE_ERR_FAILED;
            break;
    }
    DBG_ERR("mve return=%x\n", s32MveRet);
    return s32Ret;
}

void MI_IVE_AssginMveImage(MI_IVE_Image_t *pstMveImage, MI_IVE_Image_t *pstIveImage)
{
    int i;

    pstMveImage->eType = pstIveImage->eType;
    for (i = 0; i < IVE_PLANE_MAX; i++)
    {
        pstMveImage->aphyPhyAddr[i] = pstIveImage->aphyPhyAddr[i];
        pstMveImage->apu8VirAddr[i] = pstIveImage->apu8VirAddr[i];
        pstMveImage->azu16Stride[i] = pstIveImage->azu16Stride[i];
    }
    pstMveImage->u16Width    = pstIveImage->u16Width;
    pstMveImage->u16Height   = pstIveImage->u16Height;
    pstMveImage->u16Reserved = pstIveImage->u16Reserved;
}

void MI_IVE_AssginMveBuffer(MI_IVE_MemInfo_t *pstMveBuf, MI_IVE_MemInfo_t *pstIveBuf)
{
    pstMveBuf->phyPhyAddr = pstIveBuf->phyPhyAddr;
    pstMveBuf->pu8VirAddr = pstIveBuf->pu8VirAddr;
    pstMveBuf->u32Size    = pstIveBuf->u32Size;
}

MI_S32 MI_IVE_FlushExternalMem(void *pFlushVA, MI_U32 u32FlushSize)
{
    MI_U32 u32Line = (MI_U8)CamOsGetCacheLineSize();
    MI_U32 u32Addr = (MI_U32)pFlushVA;

    u32FlushSize = (u32Addr % u32Line + u32FlushSize + u32Line - 1) / u32Line * u32Line;
    return MI_SYS_FlushInvCache((void *)(u32Addr / u32Line * u32Line), u32FlushSize);
}

MI_S32 _MI_IVE_GetPlaneSize(MI_IVE_Image_t *pstImage, MI_U32 *pu32Size)
{
    MI_U32 u32Size = pstImage->u16Height * pstImage->azu16Stride[0];

    switch (pstImage->eType)
    {
        case E_MI_IVE_IMAGE_TYPE_U8C1:
        case E_MI_IVE_IMAGE_TYPE_S8C1:
            pu32Size[0] = u32Size;
            break;
        case E_MI_IVE_IMAGE_TYPE_YUV420SP:
        case E_MI_IVE_IMAGE_TYPE_YUV420SP_NV21:
            pu32Size[0] = u32Size;
            pu32Size[1] = u32Size / 2;
            break;
        case E_MI_IVE_IMAGE_TYPE_YUV422SP:
        case E_MI_IVE_IMAGE_TYPE_S8C2_PLANAR:
            pu32Size[0] = u32Size;
            pu32Size[1] = u32Size;
            break;
        case E_MI_IVE_IMAGE_TYPE_YUV420P:
            pu32Size[0] = u32Size;
            pu32Size[1] = u32Size / 4;
            pu32Size[2] = u32Size / 4;
            break;
        case E_MI_IVE_IMAGE_TYPE_YUV422P:
            pu32Size[0] = u32Size;
            pu32Size[1] = u32Size / 2;
            pu32Size[2] = u32Size / 2;
            break;
        case E_MI_IVE_IMAGE_TYPE_S8C2_PACKAGE:
        case E_MI_IVE_IMAGE_TYPE_S16C1:
        case E_MI_IVE_IMAGE_TYPE_U16C1:
        case E_MI_IVE_IMAGE_TYPE_YUV422_YUYV:
            pu32Size[0] = u32Size * 2;
            break;
        case E_MI_IVE_IMAGE_TYPE_U8C3_PACKAGE:
            pu32Size[0] = u32Size * 3;
            break;
        case E_MI_IVE_IMAGE_TYPE_U8C3_PLANAR:
            pu32Size[0] = u32Size;
            pu32Size[1] = u32Size;
            pu32Size[2] = u32Size;
            break;
        case E_MI_IVE_IMAGE_TYPE_S32C1:
        case E_MI_IVE_IMAGE_TYPE_U32C1:
            pu32Size[0] = u32Size * 4;
            break;
        case E_MI_IVE_IMAGE_TYPE_S64C1:
        case E_MI_IVE_IMAGE_TYPE_U64C1:
            pu32Size[0] = u32Size * 8;
            break;
        default:
            DBG_ERR("fmt(%d) is not support!\n", pstImage->eType);
            return MI_IVE_ERR_ILLEGAL_PARAM;
    }
    return MI_SUCCESS;
}

MI_S32 MI_IVE_FlushInput(MI_IVE_Image_t *pstImage, MI_S8 bUseHw)
{
    MI_U32 u32Size[IVE_PLANE_MAX] = {0};
    int    i;

    if (!((bUseHw == 0 && pstImage->u16Reserved == IVE_BUF_BY_HW)
          || (bUseHw == 1 && pstImage->u16Reserved == IVE_BUF_BY_CPU)))
        return MI_SUCCESS;

    if (_MI_IVE_GetPlaneSize(pstImage, u32Size))
        return MI_IVE_ERR_ILLEGAL_PARAM;

    for (i = 0; i < IVE_PLANE_MAX; i++)
    {
        /* Always the first plane, as SigmaStar's library does */
        if (u32Size[i] && MI_IVE_FlushExternalMem(pstImage->apu8VirAddr[0], u32Size[i]))
        {
            DBG_ERR("flush and inv cache failed!\n");
            return MI_IVE_ERR_FAILED;
        }
    }
    return MI_SUCCESS;
}

void MI_IVE_FlushSetOutput(MI_IVE_Image_t *pstImage, MI_IVE_Image_t *pstImage1, MI_IVE_Image_t *pstImage2, MI_S8 bUseHw)
{
    MI_U16 u16Owner = bUseHw ? IVE_BUF_BY_HW : IVE_BUF_BY_CPU;

    if (pstImage)
        pstImage->u16Reserved = u16Owner;
    if (pstImage1)
        pstImage1->u16Reserved = u16Owner;
    if (pstImage2)
        pstImage2->u16Reserved = u16Owner;
}

MI_S32 MI_IVE_CheckHandle(MI_IVE_HANDLE hHandle)
{
    if ((MI_U32)hHandle >= IVE_HANDLE_MAX)
    {
        DBG_ERR("err handle=%d.\n", hHandle);
        return MI_IVE_ERR_INVALID_CHNID;
    }
    return MI_SUCCESS;
}

static MI_S32 _MI_IVE_CheckImageAlignSize(MI_IVE_Image_t *pstImage, MI_U16 u16Width, MI_U16 u16Height, MI_U16 u16Stride)
{
    if (pstImage->u16Width % u16Width || pstImage->u16Height % u16Height || pstImage->azu16Stride[0] % u16Stride
        || pstImage->u16Height < 4)
    {
        DBG_INFO("img w/h/s=%d/%d/%d, sugguest align w/h/s to %d/%d/%d for HW usage.\n", pstImage->u16Width,
                 pstImage->u16Height, pstImage->azu16Stride[0], u16Width, u16Height, u16Stride);
        return MI_IVE_ERR_NOT_PERM;
    }
    return MI_SUCCESS;
}

static MI_S32 _MI_IVE_CheckImagePhy(MI_IVE_Image_t *pstImage)
{
    static const MI_U8 au8PlaneNum[E_MI_IVE_IMAGE_TYPE_MAX] = {1, 1, 2, 2, 3, 3, 1, 2, 1, 1, 1, 3, 1, 1, 1, 1, 2, 1};
    MI_PHY             phyAddr;
    int                i;

    CHECK(pstImage->eType < E_MI_IVE_IMAGE_TYPE_MAX, "fmt(%d) is not support!", pstImage->eType);

    for (i = 0; i < au8PlaneNum[pstImage->eType]; i++)
    {
        phyAddr = pstImage->aphyPhyAddr[i];
        if (phyAddr && (phyAddr == (MI_U32)pstImage->apu8VirAddr[i] || phyAddr % 16))
        {
            DBG_INFO("plane(%d) pa/va=%llx/%p, sugguest align pa to %d for HW usage.\n", i, phyAddr,
                     pstImage->apu8VirAddr[i], 16);
            return MI_IVE_ERR_NOT_PERM;
        }
    }
    return MI_SUCCESS;
}

static MI_S32 _MI_IVE_CheckMemPhy(MI_IVE_MemInfo_t *pstMem)
{
    MI_PHY phyAddr = pstMem->phyPhyAddr;

    if (!phyAddr || phyAddr == (MI_U32)pstMem->pu8VirAddr || phyAddr % 16)
    {
        DBG_INFO("buffer pa/va=%llx/%p, sugguest align pa to %d for HW usage.\n", phyAddr, pstMem->pu8VirAddr, 16);
        return MI_IVE_ERR_NOT_PERM;
    }
    return MI_SUCCESS;
}

static MI_S32 _MI_IVE_CheckHwImages(MI_IVE_Image_t *const apstImage[], int count)
{
    int i;

    for (i = 0; i < count; i++)
        CHECK_HW(apstImage[i] && _MI_IVE_CheckImagePhy(apstImage[i]));
    for (i = 0; i < count; i++)
        CHECK_HW(apstImage[i] && _MI_IVE_CheckImageAlignSize(apstImage[i], 16, 2, 16));
    return MI_SUCCESS;
}

#define CHECK_HW_IMAGES(images...)                                 \
    _MI_IVE_CheckHwImages((MI_IVE_Image_t *const[]){images},       \
                          sizeof((MI_IVE_Image_t *const[]){images}) / sizeof(MI_IVE_Image_t *))

MI_S32 MI_IVE_CheckHwFilter(MI_IVE_SrcImage_t *pstSrc, MI_IVE_DstImage_t *pstDst, MI_IVE_FilterCtrl_t *pstCtrl)
{
    return CHECK_HW_IMAGES(pstSrc, pstDst);
}

MI_S32 MI_IVE_CheckFilter(MI_IVE_HANDLE hHandle, MI_IVE_SrcImage_t *pstSrc, MI_IVE_DstImage_t *pstDst,
                          MI_IVE_FilterCtrl_t *pstCtrl)
{
    CHECK_HANDLE(hHandle);
    CHECK(pstCtrl->u8Norm <= 13, "err u8Norm=%d\n, range from 0~13", pstCtrl->u8Norm);
    CHECK_SIZE(pstSrc, pstDst, "src", "dst");
    CHECK(pstSrc->eType == pstDst->eType, "err src type=%d and dst type=%d", pstSrc->eType, pstDst->eType);
    CHECK(IS_TYPE(pstSrc, U8C1) || IS_TYPE(pstSrc, YUV420SP) || IS_TYPE(pstSrc, YUV422SP), "err img type=%d",
          pstSrc->eType);
    return MI_SUCCESS;
}

MI_S32 MI_IVE_CheckHwCSC(MI_IVE_SrcImage_t *pstSrc, MI_IVE_DstImage_t *pstDst, MI_IVE_CscCtrl_t *pstCtrl)
{
    return CHECK_HW_IMAGES(pstSrc, pstDst);
}

MI_S32 MI_IVE_CheckCSC(MI_IVE_HANDLE hHandle, MI_IVE_SrcImage_t *pstSrc, MI_IVE_DstImage_t *pstDst,
                       MI_IVE_CscCtrl_t *pstCtrl)
{
    MI_IVE_CscMode_e eMode;

    CHECK_HANDLE(hHandle);
    eMode = pstCtrl->eMode;
    CHECK(eMode < E_MI_IVE_CSC_MODE_MAX, "err mode(%d)", eMode);
    CHECK_SIZE(pstSrc, pstDst, "src", "dst");
    CHECK(!IS_TYPE(pstSrc, YUV420SP) || eMode <= E_MI_IVE_CSC_MODE_PIC_BT601_YUV2BGR,
          "mode(%d) should be YUV2RGB/YUV2BGR with src type YUV420SP", eMode);
    CHECK(!IS_TYPE(pstSrc, YUV420SP_NV21) || eMode == E_MI_IVE_CSC_MODE_PIC_BT601_NV21_YUV2RGB
              || eMode == E_MI_IVE_CSC_MODE_PIC_BT601_NV21_YUV2BGR,
          "mode(%d) should be NV21YUV2RGB/NV21YUV2BGR with src type YUV420SP_NV21", eMode);
    CHECK(!IS_TYPE(pstDst, YUV420SP) || eMode == E_MI_IVE_CSC_MODE_PIC_BT601_RGB2YUV
              || eMode == E_MI_IVE_CSC_MODE_PIC_BT601_BGR2YUV,
          "mode(%d) should be RGB2YUV/BGR2YUV with dst type YUV420SP", eMode);
    CHECK(!IS_TYPE(pstDst, YUV420SP_NV21) || eMode == E_MI_IVE_CSC_MODE_PIC_BT601_RGB2YUV_NV21
              || eMode == E_MI_IVE_CSC_MODE_PIC_BT601_BGR2YUV_NV21,
          "mode(%d) should be RGB2YUV_NV21/BGR2YUV_NV21 with dst type YUV420SP_NV21", eMode);
    return MI_SUCCESS;
}

MI_S32 MI_IVE_CheckHwFilterAndCSC(MI_IVE_SrcImage_t *pstSrc, MI_IVE_DstImage_t *pstDst,
                                  MI_IVE_FilterAndCscCtrl_t *pstCtrl)
{
    return CHECK_HW_IMAGES(pstSrc, pstDst);
}

MI_S32 MI_IVE_CheckFilterAndCSC(MI_IVE_HANDLE hHandle, MI_IVE_SrcImage_t *pstSrc, MI_IVE_DstImage_t *pstDst,
                                MI_IVE_FilterAndCscCtrl_t *pstCtrl)
{
    CHECK_HANDLE(hHandle);
    CHECK(pstCtrl->u8Norm <= 13, "err u8Norm=%d\n, range from 0~13", pstCtrl->u8Norm);
    CHECK(pstCtrl->eMode < E_MI_IVE_CSC_MODE_PIC_BT601_RGB2YUV, "err eMode=%d", pstCtrl->eMode);
    CHECK_SIZE(pstSrc, pstDst, "src", "dst");
    CHECK(IS_TYPE(pstSrc, YUV420SP) || IS_TYPE(pstSrc, YUV422SP), "err src img type=%d", pstSrc->eType);
    CHECK(IS_TYPE(pstDst, U8C3_PACKAGE) || IS_TYPE(pstDst, U8C3_PLANAR), "err dst img type=%d", pstSrc->eType);
    return MI_SUCCESS;
}

MI_S32 MI_IVE_CheckHwSobel(MI_IVE_SrcImage_t *pstSrc, MI_IVE_DstImage_t *pstDstH, MI_IVE_DstImage_t *pstDstV,
                           MI_IVE_SobelCtrl_t *pstCtrl)
{
    return CHECK_HW_IMAGES(pstSrc, pstCtrl->eOutCtrl != E_MI_IVE_SOBEL_OUT_CTRL_HOR ? pstDstV : NULL,
                           pstCtrl->eOutCtrl != E_MI_IVE_SOBEL_OUT_CTRL_VER ? pstDstH : NULL);
}

MI_S32 MI_IVE_CheckSobel(MI_IVE_HANDLE hHandle, MI_IVE_SrcImage_t *pstSrc, MI_IVE_DstImage_t *pstDstH,
                         MI_IVE_DstImage_t *pstDstV, MI_IVE_SobelCtrl_t *pstCtrl)
{
    CHECK_HANDLE(hHandle);
    CHECK(pstCtrl->eOutCtrl < E_MI_IVE_SOBEL_OUT_CTRL_MAX, "err eOutCtrl=%d", pstCtrl->eOutCtrl);
    CHECK(IS_TYPE(pstSrc, U8C1), "err src img type=%d", pstSrc->eType);
    if (pstCtrl->eOutCtrl != E_MI_IVE_SOBEL_OUT_CTRL_HOR)
    {
        CHECK_SIZE(pstSrc, pstDstV, "src", "dstV");
        CHECK(IS_TYPE(pstDstV, S16C1), "err dst img type, dstV=%d", pstDstV->eType);
    }
    if (pstCtrl->eOutCtrl != E_MI_IVE_SOBEL_OUT_CTRL_VER)
    {
        CHECK(pstSrc->u16Width == pstDstH->u16Width && pstSrc->u16Height == pstDstH->u16Height,
              "err src w/h=%d/%d and dstH w/h=%d/%d", pstSrc->u16Width, pstSrc->u16Height, pstDstH->u16Width,
              pstDstV->u16Height);
        CHECK(IS_TYPE(pstDstH, S16C1), "err dst img type, dstH=%d", pstDstH->eType);
    }
    return MI_SUCCESS;
}

MI_S32 MI_IVE_CheckHwMagAndAng(MI_IVE_SrcImage_t *pstSrc, MI_IVE_DstImage_t *pstDstMag, MI_IVE_DstImage_t *pstDstAng,
                               MI_IVE_MagAndAngCtrl_t *pstCtrl)
{
    CHECK_HW(_MI_IVE_CheckImagePhy(pstSrc));
    return CHECK_HW_IMAGES(pstDstMag,
                           pstCtrl->eOutCtrl == E_MI_IVE_MAG_AND_ANG_OUT_CTRL_MAG_AND_ANG ? pstDstAng : NULL);
}

MI_S32 MI_IVE_CheckMagAndAng(MI_IVE_HANDLE hHandle, MI_IVE_SrcImage_t *pstSrc, MI_IVE_DstImage_t *pstDstMag,
                             MI_IVE_DstImage_t *pstDstAng, MI_IVE_MagAndAngCtrl_t *pstCtrl)
{
    CHECK_HANDLE(hHandle);
    CHECK(pstCtrl->eOutCtrl < E_MI_IVE_MAG_AND_ANG_OUT_CTRL_MAX, "err eOutCtrl=%d", pstCtrl->eOutCtrl);
    CHECK_SIZE(pstSrc, pstDstMag, "src", "dstMag");
    CHECK(IS_TYPE(pstSrc, U8C1) && IS_TYPE(pstDstMag, U16C1), "err src type=%d, dstMag type=%d", pstSrc->eType,
          pstDstMag->eType);
    if (pstCtrl->eOutCtrl == E_MI_IVE_MAG_AND_ANG_OUT_CTRL_MAG_AND_ANG)
    {
        CHECK_SIZE(pstSrc, pstDstAng, "src", "dstAng");
        CHECK(IS_TYPE(pstDstAng, U8C1), "err dstAng type=%d", pstDstAng->eType);
    }
    return MI_SUCCESS;
}

static MI_S32 _MI_IVE_CheckMask(MI_IVE_SrcImage_t *pstSrc, MI_IVE_DstImage_t *pstDst, MI_U8 *pu8Mask)
{
    int i;

    CHECK_SIZE(pstSrc, pstDst, "src", "dst");
    for (i = 0; i < 25; i++)
        CHECK(pu8Mask[i] == 0 || pu8Mask[i] == 0xff, "non binary mask");
    CHECK(IS_TYPE(pstSrc, U8C1) && IS_TYPE(pstDst, U8C1), "err src type=%d, dst type=%d", pstSrc->eType, pstDst->eType);
    return MI_SUCCESS;
}

MI_S32 MI_IVE_CheckHwDilate(MI_IVE_SrcImage_t *pstSrc, MI_IVE_DstImage_t *pstDst, MI_IVE_DilateCtrl_t *pstCtrl)
{
    return CHECK_HW_IMAGES(pstSrc, pstDst);
}

MI_S32 MI_IVE_CheckDilate(MI_IVE_HANDLE hHandle, MI_IVE_SrcImage_t *pstSrc, MI_IVE_DstImage_t *pstDst,
                          MI_IVE_DilateCtrl_t *pstCtrl)
{
    CHECK_HANDLE(hHandle);
    return _MI_IVE_CheckMask(pstSrc, pstDst, pstCtrl->au8Mask);
}

MI_S32 MI_IVE_CheckHwErode(MI_IVE_SrcImage_t *pstSrc, MI_IVE_DstImage_t *pstDst, MI_IVE_ErodeCtrl_t *pstCtrl)
{
    return CHECK_HW_IMAGES(pstSrc, pstDst);
}

MI_S32 MI_IVE_CheckErode(MI_IVE_HANDLE hHandle, MI_IVE_SrcImage_t *pstSrc, MI_IVE_DstImage_t *pstDst,
                         MI_IVE_ErodeCtrl_t *pstCtrl)
{
    CHECK_HANDLE(hHandle);
    return _MI_IVE_CheckMask(pstSrc, pstDst, pstCtrl->au8Mask);
}

MI_S32 MI_IVE_CheckHwThresh(MI_IVE_SrcImage_t *pstSrc, MI_IVE_DstImage_t *pstDst, MI_IVE_ThreshCtrl_t *pstCtrl)
{
    return CHECK_HW_IMAGES(pstSrc, pstDst);
}

MI_S32 MI_IVE_CheckThresh(MI_IVE_HANDLE hHandle, MI_IVE_SrcImage_t *pstSrc, MI_IVE_DstImage_t *pstDst,
                          MI_IVE_ThreshCtrl_t *pstCtrl)
{
    CHECK_HANDLE(hHandle);
    CHECK(pstCtrl->eMode < E_MI_IVE_THRESH_MODE_MAX, "err eMode=%d", pstCtrl->eMode);
    CHECK_SIZE(pstSrc, pstDst, "src", "dst");
    CHECK(IS_TYPE(pstSrc, U8C1) && IS_TYPE(pstDst, U8C1), "err src type=%d, dst type=%d", pstSrc->eType, pstDst->eType);
    return MI_SUCCESS;
}

static MI_S32 _MI_IVE_CheckLogic(MI_IVE_HANDLE hHandle, MI_IVE_SrcImage_t *pstSrc1, MI_IVE_SrcImage_t *pstSrc2,
                                 MI_IVE_DstImage_t *pstDst)
{
    CHECK_HANDLE(hHandle);
    CHECK_SIZE(pstSrc1, pstSrc2, "src1", "src2");
    CHECK_SIZE(pstSrc1, pstDst, "src", "dst");
    CHECK(IS_TYPE(pstSrc1, U8C1) && IS_TYPE(pstSrc2, U8C1) && IS_TYPE(pstDst, U8C1),
          "err src1 type=%d, src2 type=%d dst type=%d", pstSrc1->eType, pstSrc2->eType, pstDst->eType);
    return MI_SUCCESS;
}

MI_S32 MI_IVE_CheckHwAnd(MI_IVE_SrcImage_t *pstSrc1, MI_IVE_SrcImage_t *pstSrc2, MI_IVE_DstImage_t *pstDst)
{
    return CHECK_HW_IMAGES(pstSrc1, pstSrc2, pstDst);
}

MI_S32 MI_IVE_CheckAnd(MI_IVE_HANDLE hHandle, MI_IVE_SrcImage_t *pstSrc1, MI_IVE_SrcImage_t *pstSrc2,
                       MI_IVE_DstImage_t *pstDst)
{
    return _MI_IVE_CheckLogic(hHandle, pstSrc1, pstSrc2, pstDst);
}

MI_S32 MI_IVE_CheckHwSub(MI_IVE_SrcImage_t *pstSrc1, MI_IVE_SrcImage_t *pstSrc2, MI_IVE_DstImage_t *pstDst,
                         MI_IVE_SubCtrl_t *pstCtrl)
{
    return CHECK_HW_IMAGES(pstSrc1, pstSrc2, pstDst);
}

MI_S32 MI_IVE_CheckSub(MI_IVE_HANDLE hHandle, MI_IVE_SrcImage_t *pstSrc1, MI_IVE_SrcImage_t *pstSrc2,
                       MI_IVE_DstImage_t *pstDst, MI_IVE_SubCtrl_t *pstCtrl)
{
    CHECK_HANDLE(hHandle);
    CHECK(pstCtrl->eMode < E_MI_IVE_SUB_MODE_MAX, "err eMode=%d", pstCtrl->eMode);
    CHECK_SIZE(pstSrc1, pstSrc2, "src1", "src2");
    CHECK_SIZE(pstSrc1, pstDst, "src", "dst");
    CHECK(IS_TYPE(pstSrc1, U8C1) && IS_TYPE(pstSrc2, U8C1), "err src1 type=%d, src2 type=%d", pstSrc1->eType,
          pstSrc2->eType);
    CHECK(IS_TYPE(pstDst, U8C1) || IS_TYPE(pstDst, S8C1), "err dst type=%d", pstDst->eType);
    return MI_SUCCESS;
}

MI_S32 MI_IVE_CheckHwOr(MI_IVE_SrcImage_t *pstSrc1, MI_IVE_SrcImage_t *pstSrc2, MI_IVE_DstImage_t *pstDst)
{
    return CHECK_HW_IMAGES(pstSrc1, pstSrc2, pstDst);
}

MI_S32 MI_IVE_CheckOr(MI_IVE_HANDLE hHandle, MI_IVE_SrcImage_t *pstSrc1, MI_IVE_SrcImage_t *pstSrc2,
                      MI_IVE_DstImage_t *pstDst)
{
    return _MI_IVE_CheckLogic(hHandle, pstSrc1, pstSrc2, pstDst);
}

MI_S32 MI_IVE_CheckHwInteg(MI_IVE_SrcImage_t *pstSrc, MI_IVE_DstImage_t *pstDst, MI_IVE_IntegCtrl_t *pstCtrl)
{
    return CHECK_HW_IMAGES(pstSrc, pstDst);
}

MI_S32 MI_IVE_CheckInteg(MI_IVE_HANDLE hHandle, MI_IVE_SrcImage_t *pstSrc, MI_IVE_DstImage_t *pstDst,
                         MI_IVE_IntegCtrl_t *pstCtrl)
{
    CHECK_HANDLE(hHandle);
    CHECK(pstCtrl->eOutCtrl < E_MI_IVE_INTEG_OUT_CTRL_MAX, "err eOutCtrl=%d", pstCtrl->eOutCtrl);
    CHECK_SIZE(pstSrc, pstDst, "src", "dstMag");
    CHECK(IS_TYPE(pstSrc, U8C1), "err src type=%d", pstSrc->eType);
    CHECK(IS_TYPE(pstDst, U32C1) || IS_TYPE(pstDst, U64C1), "err dst type=%d", pstDst->eType);
    return MI_SUCCESS;
}

MI_S32 MI_IVE_CheckHwHist(MI_IVE_SrcImage_t *pstSrc, MI_IVE_DstMemInfo_t *pstDst)
{
    CHECK_HW(_MI_IVE_CheckImagePhy(pstSrc));
    CHECK_HW(_MI_IVE_CheckMemPhy(pstDst));
    CHECK_HW(_MI_IVE_CheckImageAlignSize(pstSrc, 16, 2, 16));
    return MI_SUCCESS;
}

MI_S32 MI_IVE_CheckHist(MI_IVE_HANDLE hHandle, MI_IVE_SrcImage_t *pstSrc, MI_IVE_DstMemInfo_t *pstDst)
{
    CHECK_HANDLE(hHandle);
    CHECK(IS_TYPE(pstSrc, U8C1), "err src type=%d", pstSrc->eType);
    return MI_SUCCESS;
}

MI_S32 MI_IVE_CheckHwThreshS16(MI_IVE_SrcImage_t *pstSrc, MI_IVE_DstImage_t *pstDst, MI_IVE_ThreshS16Ctrl_t *pstCtrl)
{
    return CHECK_HW_IMAGES(pstSrc, pstDst);
}

MI_S32 MI_IVE_CheckThreshS16(MI_IVE_HANDLE hHandle, MI_IVE_SrcImage_t *pstSrc, MI_IVE_DstImage_t *pstDst,
                             MI_IVE_ThreshS16Ctrl_t *pstCtrl)
{
    CHECK_HANDLE(hHandle);
    CHECK(pstCtrl->eMode < E_MI_IVE_THRESH_S16_MODE_MAX, "err eMode=%d", pstCtrl->eMode);
    CHECK(pstCtrl->s16LowThr <= pstCtrl->s16HighThr, "err s16LowThr:%dr>s16HighThr:%d", pstCtrl->s16LowThr,
          pstCtrl->s16HighThr);
    CHECK_SIZE(pstSrc, pstDst, "src", "dst");
    CHECK(IS_TYPE(pstSrc, S16C1), "err src type=%d", pstSrc->eType);
    CHECK(IS_TYPE(pstDst, U8C1) || IS_TYPE(pstDst, S8C1), "err dst type=%d", pstDst->eType);
    return MI_SUCCESS;
}

MI_S32 MI_IVE_CheckHwThreshU16(MI_IVE_SrcImage_t *pstSrc, MI_IVE_DstImage_t *pstDst, MI_IVE_ThreshU16Ctrl_t *pstCtrl)
{
    return CHECK_HW_IMAGES(pstSrc, pstDst);
}

MI_S32 MI_IVE_CheckThreshU16(MI_IVE_HANDLE hHandle, MI_IVE_SrcImage_t *pstSrc, MI_IVE_DstImage_t *pstDst,
                             MI_IVE_ThreshU16Ctrl_t *pstCtrl)
{
    CHECK_HANDLE(hHandle);
    CHECK(pstCtrl->eMode < E_MI_IVE_THRESH_U16_MODE_MAX, "err eMode=%d", pstCtrl->eMode);
    CHECK(pstCtrl->u16LowThr <= pstCtrl->u16HighThr, "err u16LowThr:%dr>u16HighThr:%d", pstCtrl->u16LowThr,
          pstCtrl->u16HighThr);
    CHECK_SIZE(pstSrc, pstDst, "src", "dst");
    CHECK(IS_TYPE(pstSrc, U16C1), "err src type=%d", pstSrc->eType);
    CHECK(IS_TYPE(pstDst, U8C1), "err dst type=%d", pstDst->eType);
    return MI_SUCCESS;
}

MI_S32 MI_IVE_CheckHw16To8Bit(MI_IVE_SrcImage_t *pstSrc, MI_IVE_DstImage_t *pstDst, MI_IVE_16bitTo8BitCtrl_t *pstCtrl)
{
    return CHECK_HW_IMAGES(pstSrc, pstDst);
}

MI_S32 MI_IVE_Check16To8Bit(MI_IVE_HANDLE hHandle, MI_IVE_SrcImage_t *pstSrc, MI_IVE_DstImage_t *pstDst,
                            MI_IVE_16bitTo8BitCtrl_t *pstCtrl)
{
    CHECK_HANDLE(hHandle);
    CHECK(pstCtrl->eMode < E_MI_IVE_16BIT_TO_8BIT_MODE_MAX, "err eMode=%d", pstCtrl->eMode);
    CHECK(pstCtrl->u8Numerator <= pstCtrl->u16Denominator, "err u8Numerator:%dr>u16Denominator:%d",
          pstCtrl->u8Numerator, pstCtrl->u16Denominator);
    CHECK_SIZE(pstSrc, pstDst, "src", "dst");
    CHECK(IS_TYPE(pstSrc, S16C1) || IS_TYPE(pstSrc, U16C1), "err src type=%d", pstSrc->eType);
    CHECK(IS_TYPE(pstDst, U8C1) || IS_TYPE(pstDst, S8C1), "err dst type=%d", pstDst->eType);
    return MI_SUCCESS;
}

MI_S32 MI_IVE_CheckHwOrdStatFilter(MI_IVE_SrcImage_t *pstSrc, MI_IVE_DstImage_t *pstDst,
                                   MI_IVE_OrdStatFilter_t *pstCtrl)
{
    return CHECK_HW_IMAGES(pstSrc, pstDst);
}

MI_S32 MI_IVE_CheckOrdStatFilter(MI_IVE_HANDLE hHandle, MI_IVE_SrcImage_t *pstSrc, MI_IVE_DstImage_t *pstDst,
                                 MI_IVE_OrdStatFilter_t *pstCtrl)
{
    CHECK_HANDLE(hHandle);
    CHECK(pstCtrl->eMode < E_MI_IVE_ORD_STAT_FILTER_MODE_ENUM_MAX, "err eMode=%d", pstCtrl->eMode);
    CHECK_SIZE(pstSrc, pstDst, "src", "dst");
    CHECK(IS_TYPE(pstSrc, U8C1), "err src type=%d", pstSrc->eType);
    return MI_SUCCESS;
}

MI_S32 MI_IVE_CheckHwMap(MI_IVE_SrcImage_t *pstSrc, MI_IVE_SrcMemInfo_t *pstMap, MI_IVE_DstImage_t *pstDst)
{
    CHECK_HW(_MI_IVE_CheckImagePhy(pstSrc));
    CHECK_HW(_MI_IVE_CheckMemPhy(pstMap));
    CHECK_HW(_MI_IVE_CheckImagePhy(pstDst));
    CHECK_HW(_MI_IVE_CheckImageAlignSize(pstSrc, 16, 2, 16));
    CHECK_HW(_MI_IVE_CheckImageAlignSize(pstDst, 16, 2, 16));
    return MI_SUCCESS;
}

MI_S32 MI_IVE_CheckMap(MI_IVE_HANDLE hHandle, MI_IVE_SrcImage_t *pstSrc, MI_IVE_SrcMemInfo_t *pstMap,
                       MI_IVE_DstImage_t *pstDst)
{
    CHECK_HANDLE(hHandle);
    CHECK_SIZE(pstSrc, pstDst, "src", "dst");
    CHECK(IS_TYPE(pstSrc, U8C1) && IS_TYPE(pstDst, U8C1), "err src type=%d, dst type=%d", pstSrc->eType, pstDst->eType);
    return MI_SUCCESS;
}

MI_S32 MI_IVE_CheckEqualizeHist(MI_IVE_HANDLE hHandle, MI_IVE_SrcImage_t *pstSrc, MI_IVE_DstImage_t *pstDst,
                                MI_IVE_EqualizeHistCtrl_t *pstCtrl)
{
    CHECK_HANDLE(hHandle);
    CHECK(pstCtrl->stMem.u32Size >= 0x500, "err mem size=%d, require %d", pstCtrl->stMem.u32Size, 0x500);
    CHECK_SIZE(pstSrc, pstDst, "src", "dst");
    CHECK(IS_TYPE(pstSrc, U8C1) && IS_TYPE(pstDst, U8C1), "err src type=%d, dst type=%d", pstSrc->eType, pstDst->eType);
    return MI_SUCCESS;
}

MI_S32 MI_IVE_CheckHwAdd(MI_IVE_SrcImage_t *pstSrc1, MI_IVE_SrcImage_t *pstSrc2, MI_IVE_DstImage_t *pstDst,
                         MI_IVE_AddCtrl_t *pstCtrl)
{
    return CHECK_HW_IMAGES(pstSrc1, pstSrc2, pstDst);
}

MI_S32 MI_IVE_CheckAdd(MI_IVE_HANDLE hHandle, MI_IVE_SrcImage_t *pstSrc1, MI_IVE_SrcImage_t *pstSrc2,
                       MI_IVE_DstImage_t *pstDst, MI_IVE_AddCtrl_t *pstCtrl)
{
    CHECK_HANDLE(hHandle);
    CHECK(pstCtrl->eMode < E_MI_IVE_ADD_MODE_MAX, "err eMode=%d", pstCtrl->eMode);
    CHECK(pstCtrl->u0q16X + pstCtrl->u0q16Y == 65536, "pstCtrl X+Y != 65536");
    CHECK_SIZE(pstSrc1, pstDst, "src", "dst");
    CHECK_SIZE(pstSrc1, pstSrc2, "src1", "src2");
    CHECK(IS_TYPE(pstSrc1, U8C1) && IS_TYPE(pstSrc2, U8C1) && IS_TYPE(pstDst, U8C1),
          "err src1 type=%d, src2 type=%d, dst type=%d", pstSrc1->eType, pstSrc2->eType, pstDst->eType);
    return MI_SUCCESS;
}

MI_S32 MI_IVE_CheckHwXor(MI_IVE_SrcImage_t *pstSrc1, MI_IVE_SrcImage_t *pstSrc2, MI_IVE_DstImage_t *pstDst)
{
    return CHECK_HW_IMAGES(pstSrc1, pstSrc2, pstDst);
}

MI_S32 MI_IVE_CheckXor(MI_IVE_HANDLE hHandle, MI_IVE_SrcImage_t *pstSrc1, MI_IVE_SrcImage_t *pstSrc2,
                       MI_IVE_DstImage_t *pstDst)
{
    return _MI_IVE_CheckLogic(hHandle, pstSrc1, pstSrc2, pstDst);
}

MI_S32 MI_IVE_CheckHwNcc(MI_IVE_SrcImage_t *pstSrc1, MI_IVE_SrcImage_t *pstSrc2, MI_IVE_DstMemInfo_t *pstDst)
{
    CHECK_HW(_MI_IVE_CheckImagePhy(pstSrc1));
    CHECK_HW(_MI_IVE_CheckImagePhy(pstSrc2));
    CHECK_HW(_MI_IVE_CheckMemPhy(pstDst));
    CHECK_HW(_MI_IVE_CheckImageAlignSize(pstSrc1, 16, 2, 16));
    CHECK_HW(_MI_IVE_CheckImageAlignSize(pstSrc2, 16, 2, 16));
    return MI_SUCCESS;
}

MI_S32 MI_IVE_CheckNcc(MI_IVE_HANDLE hHandle, MI_IVE_SrcImage_t *pstSrc1, MI_IVE_SrcImage_t *pstSrc2,
                       MI_IVE_DstMemInfo_t *pstDst)
{
    CHECK_HANDLE(hHandle);
    CHECK(pstDst->u32Size >= 32, "err dst size=%d, required %d", pstDst->u32Size, 32);
    CHECK_SIZE(pstSrc1, pstSrc2, "src1", "src2");
    CHECK(IS_TYPE(pstSrc1, U8C1) && IS_TYPE(pstSrc2, U8C1), "err src1 type=%d, src2 type=%d", pstSrc1->eType,
          pstSrc2->eType);
    return MI_SUCCESS;
}

MI_S32 MI_IVE_CheckCcl(MI_IVE_HANDLE hHandle, MI_IVE_SrcImage_t *pstSrcDst, MI_IVE_DstMemInfo_t *pstBlob,
                       MI_IVE_CclCtrl_t *pstCtrl)
{
    CHECK_HANDLE(hHandle);
    CHECK(pstBlob->u32Size >= sizeof(MI_IVE_CcBlob_t), "err blob size=%d, required %d", pstBlob->u32Size,
          (int)sizeof(MI_IVE_CcBlob_t));
    CHECK(pstCtrl->u16Step, "err step(%d)", pstCtrl->u16Step);
    CHECK(pstCtrl->eCclMode < E_MI_IVE_CCL_MODE_MAX, "err eCclMode=%d", pstCtrl->eCclMode);
    CHECK(IS_TYPE(pstSrcDst, U8C1), "err src type=%d", pstSrcDst->eType);
    return MI_SUCCESS;
}

MI_S32 MI_IVE_CheckGmm(MI_IVE_HANDLE hHandle, MI_IVE_SrcImage_t *pstSrc, MI_IVE_DstImage_t *pstFg,
                       MI_IVE_DstImage_t *pstBg, MI_IVE_MemInfo_t *pstModel, MI_IVE_GmmCtrl_t *pstCtrl)
{
    CHECK_HANDLE(hHandle);
    CHECK(pstCtrl->u8ModelNum == 3 || pstCtrl->u8ModelNum == 5, "err model num(%d)", pstCtrl->u8ModelNum);
    CHECK(pstCtrl->u0q16LearnRate && pstCtrl->u0q16BgRatio, "err params, learn rate(%d), bg ratio(%d)",
          pstCtrl->u0q16LearnRate, pstCtrl->u0q16BgRatio);
    CHECK(pstSrc->u16Width == pstFg->u16Width && pstSrc->u16Height == pstFg->u16Height
              && pstSrc->u16Width == pstBg->u16Width && pstSrc->u16Height == pstBg->u16Height,
          "src/dst w/h mismatch, Src w/h(%d/%d), Fg w/h(%d/%d), Bg w/h(%d/%d)", pstSrc->u16Width, pstSrc->u16Height,
          pstFg->u16Width, pstFg->u16Height, pstBg->u16Width, pstBg->u16Height);
    CHECK((IS_TYPE(pstSrc, U8C1) || IS_TYPE(pstSrc, U8C3_PACKAGE)) && IS_TYPE(pstFg, U8C1)
              && pstBg->eType == pstSrc->eType,
          "err fmt, src(%d), fg(%d), bg(%d)", pstSrc->eType, pstFg->eType, pstBg->eType);
    return MI_SUCCESS;
}

MI_S32 MI_IVE_CheckCannyHysEdge(MI_IVE_HANDLE hHandle, MI_IVE_SrcImage_t *pstSrc, MI_IVE_DstImage_t *pstEdge,
                                MI_IVE_DstMemInfo_t *pstStack, MI_IVE_CannyHysEdgeCtrl_t *pstCtrl)
{
    CHECK_HANDLE(hHandle);
    CHECK(pstCtrl->u16LowThr <= 255 && pstCtrl->u16LowThr <= pstCtrl->u16HighThr && pstCtrl->u16HighThr <= 255,
          "err u16LowThr=%d, u16HighThr=%d", pstCtrl->u16LowThr, pstCtrl->u16HighThr);
    CHECK_SIZE(pstSrc, pstEdge, "src", "edge");
    CHECK(IS_TYPE(pstSrc, U8C1), "err src type=%d", pstSrc->eType);
    CHECK(IS_TYPE(pstEdge, U8C1), "err edge type=%d", pstEdge->eType);
    return MI_SUCCESS;
}

MI_S32 MI_IVE_CheckCannyEdge(MI_IVE_HANDLE hHandle, MI_IVE_SrcImage_t *pstEdge, MI_IVE_MemInfo_t *pstStack)
{
    CHECK_HANDLE(hHandle);
    CHECK(IS_TYPE(pstEdge, U8C1), "err edge type=%d", pstEdge->eType);
    return MI_SUCCESS;
}

MI_S32 MI_IVE_CheckHwLbp(MI_IVE_SrcImage_t *pstSrc1, MI_IVE_SrcImage_t *pstSrc2, MI_IVE_DstImage_t *pstDst,
                         MI_IVE_LbpCtrrl_t *pstCtrl)
{
    return CHECK_HW_IMAGES(pstSrc1, pstCtrl->chMode == E_MI_IVE_LBP_CHAL_MODE_U8C2 ? pstSrc2 : NULL, pstDst);
}

MI_S32 MI_IVE_CheckLbp(MI_IVE_HANDLE hHandle, MI_IVE_SrcImage_t *pstSrc1, MI_IVE_SrcImage_t *pstSrc2,
                       MI_IVE_DstImage_t *pstDst, MI_IVE_LbpCtrrl_t *pstCtrl)
{
    CHECK_HANDLE(hHandle);
    CHECK(pstCtrl->eMode < E_MI_IVE_LBP_CMP_MODE_MAX, "err eMode=%d", pstCtrl->eMode);
    CHECK(pstCtrl->chMode < E_MI_IVE_LBP_CHAL_MODE_MAX, "err chMode=%d", pstCtrl->chMode);
    CHECK_SIZE(pstSrc1, pstDst, "src", "dst");
    CHECK(IS_TYPE(pstSrc1, U8C1), "err src1 type=%d", pstSrc1->eType);
    if (pstCtrl->chMode == E_MI_IVE_LBP_CHAL_MODE_U8C2)
    {
        CHECK_SIZE(pstSrc1, pstSrc2, "src1", "src2");
        CHECK(IS_TYPE(pstSrc2, U8C1), "err src2 type=%d", pstSrc2->eType);
    }
    CHECK(IS_TYPE(pstDst, U8C1), "err dst type=%d", pstDst->eType);
    return MI_SUCCESS;
}

MI_S32 MI_IVE_CheckNormGrad(MI_IVE_HANDLE hHandle, MI_IVE_SrcImage_t *pstSrc, MI_IVE_DstImage_t *pstDstH,
                            MI_IVE_DstImage_t *pstDstV, MI_IVE_DstImage_t *pstDstHV, MI_IVE_NormGradCtrl_t *pstCtrl)
{
    CHECK_HANDLE(hHandle);
    CHECK(pstCtrl->eOutCtrl < E_MI_IVE_NORM_GRAD_OUT_CTRL_MAX, "err eOutCtrl=%d", pstCtrl->eOutCtrl);
    CHECK(pstCtrl->u8Norm <= 13, "err u8Norm=%d\n, range from 0~13", pstCtrl->u8Norm);
    CHECK(IS_TYPE(pstSrc, U8C1), "Source format must be MVE_IMAGE_TYPE_U8C1.");
    if (pstCtrl->eOutCtrl != E_MI_IVE_NORM_GRAD_OUT_CTRL_VER)
    {
        CHECK(IS_TYPE(pstDstH, S8C1), "dstH should be S8C1 with outctrl=%d.", pstCtrl->eOutCtrl);
        CHECK_SIZE(pstSrc, pstDstH, "src", "dstH");
    }
    if (pstCtrl->eOutCtrl != E_MI_IVE_NORM_GRAD_OUT_CTRL_HOR)
    {
        CHECK(IS_TYPE(pstDstV, S8C1), "dstV should be S8C1 with outctrl=%d.", pstCtrl->eOutCtrl);
        CHECK(pstSrc->u16Width == pstDstV->u16Width && pstSrc->u16Height == pstDstV->u16Height,
              "err src w/h=%d/%d and dstV w/h=%d/%d", pstSrc->u16Width, pstSrc->u16Height, pstDstH->u16Width,
              pstDstH->u16Height);
    }
    if (pstCtrl->eOutCtrl == E_MI_IVE_NORM_GRAD_OUT_CTRL_COMBINE)
        CHECK(IS_TYPE(pstDstHV, S8C2_PACKAGE), "dstHV should be S8C2_PACKAGE with outctrl=%d.", pstCtrl->eOutCtrl);
    return MI_SUCCESS;
}

MI_S32 MI_IVE_CheckLkOpticalFlow(MI_IVE_HANDLE hHandle, MI_IVE_SrcImage_t *pstSrcPre, MI_IVE_SrcImage_t *pstSrcCur,
                                 MI_IVE_SrcMemInfo_t *pstPoint, MI_IVE_MemInfo_t *pstMv,
                                 MI_IVE_LkOpticalFlowCtrl_t *pstLCtrl)
{
    CHECK_HANDLE(hHandle);
    CHECK(pstLCtrl->u16CornerNum >= 1 && pstLCtrl->u16CornerNum <= 200, "err u16CornerNum=%d.", pstLCtrl->u16CornerNum);
    CHECK(pstLCtrl->u0q8MinEigThr, "err u0q8MinEigThr=%d.", pstLCtrl->u0q8MinEigThr);
    CHECK(pstLCtrl->u8IterCount >= 1 && pstLCtrl->u8IterCount <= 20, "err u8IterCount=%d.", pstLCtrl->u8IterCount);
    CHECK(pstLCtrl->u0q8Epsilon, "err u0q8Epsilon=%d.", pstLCtrl->u0q8Epsilon);
    CHECK_SIZE(pstSrcPre, pstSrcCur, "src pre", "src cur");
    CHECK(IS_TYPE(pstSrcPre, U8C1) && IS_TYPE(pstSrcCur, U8C1), "err src pre type=%d src cur type=%d",
          pstSrcPre->eType, pstSrcCur->eType);
    return MI_SUCCESS;
}

MI_S32 MI_IVE_CheckHwSad(MI_IVE_SrcImage_t *pstSrc1, MI_IVE_SrcImage_t *pstSrc2, MI_IVE_DstImage_t *pstSad,
                         MI_IVE_DstImage_t *pstThr, MI_IVE_SadCtrl_t *pstCtrl)
{
    CHECK_HW(_MI_IVE_CheckImagePhy(pstSrc1));
    CHECK_HW(_MI_IVE_CheckImagePhy(pstSrc2));
    if (pstCtrl->eOutCtrl != E_MI_IVE_SAD_OUT_CTRL_THRESH)
        CHECK_HW(_MI_IVE_CheckImagePhy(pstSad));
    CHECK_HW(_MI_IVE_CheckImagePhy(pstThr));
    CHECK_HW(_MI_IVE_CheckImageAlignSize(pstSrc1, 16, 2, 16));
    CHECK_HW(_MI_IVE_CheckImageAlignSize(pstSrc2, 16, 2, 16));
    return MI_SUCCESS;
}

MI_S32 MI_IVE_CheckSad(MI_IVE_HANDLE hHandle, MI_IVE_SrcImage_t *pstSrc1, MI_IVE_SrcImage_t *pstSrc2,
                       MI_IVE_DstImage_t *pstSad, MI_IVE_DstImage_t *pstThr, MI_IVE_SadCtrl_t *pstCtrl)
{
    CHECK_HANDLE(hHandle);
    CHECK(pstCtrl->eOutCtrl < E_MI_IVE_SAD_OUT_CTRL_MAX, "err eOutCtrl=%d", pstCtrl->eOutCtrl);
    CHECK(pstCtrl->eMode < E_MI_IVE_SAD_MODE_MAX, "err eMode=%d", pstCtrl->eMode);
    CHECK_SIZE(pstSrc1, pstSrc2, "src1", "src2");
    CHECK(IS_TYPE(pstSrc1, U8C1) && IS_TYPE(pstSrc2, U8C1), "err src1 type=%d src2 type=%d", pstSrc1->eType,
          pstSrc2->eType);
    CHECK(pstCtrl->eOutCtrl == E_MI_IVE_SAD_OUT_CTRL_THRESH || IS_TYPE(pstSad, U8C1) || IS_TYPE(pstSad, U16C1),
          "err sad type=%d", pstSad->eType);
    CHECK(IS_TYPE(pstThr, U8C1), "err thr type=%d", pstThr->eType);
    return MI_SUCCESS;
}

MI_S32 MI_IVE_CheckResize(MI_IVE_HANDLE hHandle, MI_IVE_SrcImage_t *pstSrc, MI_IVE_DstImage_t *pstDst,
                          MVE_IVE_ResizeCtrl_t *pstCtrl)
{
    CHECK_HANDLE(hHandle);
    CHECK(pstCtrl->eResizeMethod < E_MI_IVE_RESIZE_METHOD_MAX, "err eResizeMethod(%d)", pstCtrl->eResizeMethod);
    CHECK(pstCtrl->eResizeMethod != E_MI_IVE_RESIZE_METHOD_AREA
              || (pstDst->u16Width <= pstSrc->u16Width && pstDst->u16Height <= pstSrc->u16Height),
          "err dst w/h(%d/%d) in area mode, src(%d/%d)", pstDst->u16Width, pstDst->u16Height, pstSrc->u16Width,
          pstSrc->u16Height);
    CHECK(pstSrc->eType == pstDst->eType
              && (IS_TYPE(pstSrc, U8C1) || IS_TYPE(pstSrc, YUV420SP) || IS_TYPE(pstSrc, U8C3_PACKAGE)
                  || IS_TYPE(pstSrc, U8C3_PLANAR)),
          "err src type(%d), dst type(%d)", pstSrc->eType, pstDst->eType);
    return MI_SUCCESS;
}

MI_S32 MI_IVE_CheckHwBernsen(MI_IVE_SrcImage_t *pstSrc, MI_IVE_DstImage_t *pstDst, MVE_IVE_BernsenCtrl_t *pstCtrl)
{
    return CHECK_HW_IMAGES(pstSrc, pstDst);
}

MI_S32 MI_IVE_CheckBernsen(MI_IVE_HANDLE hHandle, MI_IVE_SrcImage_t *pstSrc, MI_IVE_DstImage_t *pstDst,
                           MVE_IVE_BernsenCtrl_t *pstCtrl)
{
    CHECK_HANDLE(hHandle);
    CHECK(pstCtrl->enMode < E_MI_IVE_BERNSEN_MODE_MAX, "err enMode=%d", pstCtrl->enMode);
    CHECK(pstCtrl->u8WinSize == 3 || pstCtrl->u8WinSize == 5, "err u8WinSize=%d", pstCtrl->u8WinSize);
    CHECK_SIZE(pstSrc, pstDst, "src", "dst");
    CHECK(IS_TYPE(pstSrc, U8C1), "err src type=%d dst type=%d", pstSrc->eType, pstDst->eType);
    return MI_SUCCESS;
}

MI_S32 MI_IVE_CheckHwAdpThresh(MI_IVE_SrcImage_t *pstSrc, MI_IVE_SrcImage_t *pstInteg, MI_IVE_DstImage_t *pstDst,
                               MVE_IVE_AdpThreshCtrl_t *pstCtrl)
{
    return CHECK_HW_IMAGES(pstSrc, pstInteg, pstDst);
}

MI_S32 MI_IVE_CheckAdpThresh(MI_IVE_HANDLE hHandle, MI_IVE_SrcImage_t *pstSrc, MI_IVE_SrcImage_t *pstInteg,
                             MI_IVE_DstImage_t *pstDst, MVE_IVE_AdpThreshCtrl_t *pstCtrl)
{
    CHECK_HANDLE(hHandle);
    CHECK(pstCtrl->u8RateThr >= 1 && pstCtrl->u8RateThr <= 20, "err u8RateThr=%d, range from 1~20", pstCtrl->u8RateThr);
    CHECK(pstCtrl->u8HalfMaskx >= 1 && pstCtrl->u8HalfMaskx <= 40, "err u8HalfMaskx=%d, range from 1~40",
          pstCtrl->u8HalfMaskx);
    CHECK(pstCtrl->u8HalfMasky >= 1 && pstCtrl->u8HalfMasky <= 40, "err u8HalfMasky=%d, range from 1~40",
          pstCtrl->u8HalfMasky);
    CHECK(pstCtrl->u8ValueThr, "err u8ValueThr=%d,should > 0", pstCtrl->u8ValueThr);
    CHECK(pstSrc->u16Width >= pstCtrl->u8HalfMaskx * 2 + 2 && pstSrc->u16Height >= pstCtrl->u8HalfMasky * 2 + 2,
          "err w/h=%d/%d, w shoud > u8HalfMaskx*2 + 2, h should > u8HalfMasky*2 + 2", pstSrc->u16Width,
          pstSrc->u16Height);
    CHECK(pstSrc->u16Width + pstCtrl->u8HalfMaskx * 2 <= 2048 && pstSrc->u16Height + pstCtrl->u8HalfMasky * 2 <= 2048,
          "err w/h=%d/%d, w shoud < 2048 - u8HalfMaskx*2, h should < 2048 - u8HalfMasky*2", pstSrc->u16Width,
          pstSrc->u16Height);
    CHECK_SIZE(pstSrc, pstDst, "src", "dst");
    CHECK_SIZE(pstSrc, pstInteg, "src", "integ");
    CHECK(IS_TYPE(pstSrc, U8C1) && IS_TYPE(pstInteg, U32C1) && IS_TYPE(pstDst, U8C1),
          "err src type=%d, integ type=%d, dst type=%d", pstSrc->eType, pstInteg->eType, pstDst->eType);
    return MI_SUCCESS;
}

MI_S32 MI_IVE_CheckLineFilterHor(MI_IVE_HANDLE hHandle, MI_IVE_SrcImage_t *pstSrcDst,
                                 MVE_IVE_LineFilterHorCtrl_t *pstCtrl)
{
    CHECK_HANDLE(hHandle);
    CHECK(pstCtrl->u8GapMinLen >= 1 && pstCtrl->u8GapMinLen <= 20, "err u8GapMinLen=%d, range from 1~20",
          pstCtrl->u8GapMinLen);
    CHECK(pstCtrl->u8DensityThr >= 1 && pstCtrl->u8DensityThr <= 50, "err u8DensityThr=%d, range from 1~50",
          pstCtrl->u8DensityThr);
    CHECK(pstCtrl->u8HorThr >= 1 && pstCtrl->u8HorThr <= 50, "err u8HorThr=%d, range from 1~50", pstCtrl->u8HorThr);
    CHECK(IS_TYPE(pstSrcDst, U8C1), "err type=%d", pstSrcDst->eType);
    return MI_SUCCESS;
}

MI_S32 MI_IVE_CheckLineFilterVer(MI_IVE_HANDLE hHandle, MI_IVE_SrcImage_t *pstSrcDst,
                                 MVE_IVE_LineFilterVerCtrl_t *pstCtrl)
{
    CHECK_HANDLE(hHandle);
    CHECK(pstCtrl->u8VerThr >= 1 && pstCtrl->u8VerThr <= 64, "err u8VerThr=%d, range from 1~64", pstCtrl->u8VerThr);
    CHECK(IS_TYPE(pstSrcDst, U8C1), "err type=%d", pstSrcDst->eType);
    return MI_SUCCESS;
}

MI_S32 MI_IVE_CheckNoiseRemoveHor(MI_IVE_HANDLE hHandle, MI_IVE_SrcImage_t *pstSrcDst,
                                  MVE_IVE_NoiseRemoveHorCtrl_t *pstCtrl)
{
    CHECK_HANDLE(hHandle);
    CHECK(pstCtrl->u8HorThr >= 1 && pstCtrl->u8HorThr <= 100, "err u8HorThr=%d, range from 1~100", pstCtrl->u8HorThr);
    CHECK(pstCtrl->u8HorThrMax >= 1 && pstCtrl->u8HorThrMax <= 100, "err u8HorThrMax=%d, range from 1~100",
          pstCtrl->u8HorThrMax);
    CHECK(IS_TYPE(pstSrcDst, U8C1), "err type=%d", pstSrcDst->eType);
    return MI_SUCCESS;
}

MI_S32 MI_IVE_CheckNoiseRemoveVer(MI_IVE_HANDLE hHandle, MI_IVE_SrcImage_t *pstSrcDst,
                                  MVE_IVE_NoiseRemoveVerCtrl_t *pstCtrl)
{
    CHECK_HANDLE(hHandle);
    CHECK(pstCtrl->u8VerThr >= 1 && pstCtrl->u8VerThr <= 100, "err u8VerThr=%d, range from 1~100", pstCtrl->u8VerThr);
    CHECK(pstCtrl->u8VerThrMax >= 1 && pstCtrl->u8VerThrMax <= 100, "err u8VerThrMax=%d, range from 1~100",
          pstCtrl->u8VerThrMax);
    CHECK(IS_TYPE(pstSrcDst, U8C1), "err type=%d", pstSrcDst->eType);
    return MI_SUCCESS;
}

MI_S32 MI_IVE_CheckAcc(MI_IVE_HANDLE hHandle, MI_IVE_SrcImage_t *pstSrc0, MI_IVE_SrcImage_t *pstSrc1,
                       MI_IVE_DstImage_t *pstDst, MVE_IVE_AccCtrl_t *pstCtrl)
{
    CHECK_HANDLE(hHandle);
    CHECK(pstCtrl->enMode < E_MI_IVE_ACC_MODE_MAX, "err enMode=%d", pstCtrl->enMode);
    CHECK_SIZE(pstSrc0, pstDst, "src", "dst");
    CHECK(IS_TYPE(pstSrc0, U8C1) && IS_TYPE(pstSrc1, U8C1) && IS_TYPE(pstDst, U8C1),
          "err src0 type=%d, src1 type=%d, dst type=%d", pstSrc0->eType, pstSrc1->eType, pstDst->eType);
    return MI_SUCCESS;
}

MI_S32 MI_IVE_CheckHwBat(MI_IVE_SrcImage_t *pstSrc, MI_IVE_DstMemInfo_t *pstDstH, MI_IVE_DstMemInfo_t *pstDstV,
                         MVE_IVE_BatCtrl_t *pstCtrl)
{
    CHECK_HW(_MI_IVE_CheckImagePhy(pstSrc));
    if (pstCtrl->enMode != E_MI_IVE_BAT_OUT_CTRL_VER)
        CHECK_HW(_MI_IVE_CheckMemPhy(pstDstH));
    if (pstCtrl->enMode != E_MI_IVE_BAT_OUT_CTRL_HOR)
        CHECK_HW(_MI_IVE_CheckMemPhy(pstDstV));
    CHECK_HW(_MI_IVE_CheckImageAlignSize(pstSrc, 16, 2, 16));
    return MI_SUCCESS;
}

MI_S32 MI_IVE_CheckBat(MI_IVE_HANDLE hHandle, MI_IVE_SrcImage_t *pstSrc, MI_IVE_DstMemInfo_t *pstDstH,
                       MI_IVE_DstMemInfo_t *pstDstV, MVE_IVE_BatCtrl_t *pstCtrl)
{
    CHECK_HANDLE(hHandle);
    CHECK(pstCtrl->enMode < E_MI_IVE_BAT_OUT_CTRL_MAX, "err enMode=%d", pstCtrl->enMode);
    CHECK(IS_TYPE(pstSrc, U8C1), "err type=%d", pstSrc->eType);
    return MI_SUCCESS;
}

MI_S32 MI_IVE_CheckHwMatrixTransform(MI_IVE_SrcImage_t *pstSrc1, MI_IVE_SrcImage_t *pstSrc2, MI_IVE_SrcImage_t *pstSrc3,
                                     MI_IVE_DstImage_t *pstDst1, MI_IVE_DstImage_t *pstDst2, MI_IVE_DstImage_t *pstDst3,
                                     MI_IVE_MatrTranfCtrl_t *pstCtrl)
{
    int bUse2 = pstCtrl->enMode != E_MI_IVE_MATRIX_TRANSFORM_TYPE_C1;
    int bUse3 = pstCtrl->enMode >= E_MI_IVE_MATRIX_TRANSFORM_TYPE_C3;

    return CHECK_HW_IMAGES(pstSrc1, pstDst1, bUse2 ? pstSrc2 : NULL, bUse2 ? pstDst2 : NULL, bUse3 ? pstSrc3 : NULL,
                           bUse3 ? pstDst3 : NULL);
}

MI_S32 MI_IVE_CheckMatrixTransform(MI_IVE_HANDLE hHandle, MI_IVE_SrcImage_t *pstSrc1, MI_IVE_SrcImage_t *pstSrc2,
                                   MI_IVE_SrcImage_t *pstSrc3, MI_IVE_DstImage_t *pstDst1, MI_IVE_DstImage_t *pstDst2,
                                   MI_IVE_DstImage_t *pstDst3, MI_IVE_MatrTranfCtrl_t *pstCtrl)
{
    CHECK_HANDLE(hHandle);
    CHECK(pstCtrl->enMode < E_MI_IVE_MATRIX_TRANSFORM_TYPE_MAX, "err enMode=%d", pstCtrl->enMode);
    CHECK(pstCtrl->enCtrlMode < E_MI_IVE_MATRIX_TRANSFORM_CTRL_MAX, "err enCtrlMode=%d", pstCtrl->enCtrlMode);
    CHECK_SIZE(pstSrc1, pstDst1, "src1", "dst1");
    CHECK(IS_TYPE(pstSrc1, S32C1) && IS_TYPE(pstDst1, S32C1), "err src1 type=%d, dst1 type=%d", pstSrc1->eType,
          pstDst1->eType);
    if (pstCtrl->enMode != E_MI_IVE_MATRIX_TRANSFORM_TYPE_C1)
    {
        CHECK_SIZE(pstSrc2, pstDst2, "src2", "dst2");
        CHECK(IS_TYPE(pstSrc2, S32C1) && IS_TYPE(pstDst2, S32C1), "err src2 type=%d, dst2 type=%d", pstSrc2->eType,
              pstDst2->eType);
    }
    if (pstCtrl->enMode == E_MI_IVE_MATRIX_TRANSFORM_TYPE_C3)
    {
        CHECK_SIZE(pstSrc3, pstDst3, "src3", "dst3");
        CHECK(IS_TYPE(pstSrc3, S32C1) && IS_TYPE(pstDst3, S32C1), "err src3 type=%d, dst3 type=%d", pstSrc3->eType,
              pstDst3->eType);
    }
    return MI_SUCCESS;
}

MI_S32 MI_IVE_CheckHwImageDot(MI_IVE_SrcImage_t *pstSrc1, MI_IVE_SrcImage_t *pstSrc2, MI_IVE_DstImage_t *pstDst)
{
    return CHECK_HW_IMAGES(pstSrc1, pstSrc2, pstDst);
}

MI_S32 MI_IVE_CheckImageDot(MI_IVE_HANDLE hHandle, MI_IVE_SrcImage_t *pstSrc1, MI_IVE_SrcImage_t *pstSrc2,
                            MI_IVE_DstImage_t *pstDst)
{
    CHECK_HANDLE(hHandle);
    CHECK_SIZE(pstSrc1, pstDst, "src1", "dst");
    CHECK_SIZE(pstSrc1, pstSrc2, "src1", "src2");
    CHECK(IS_TYPE(pstSrc1, S32C1) && IS_TYPE(pstSrc2, S32C1) && IS_TYPE(pstDst, S32C1),
          "err src1 type=%d, src2 type=%d, dst type=%d", pstSrc1->eType, pstSrc2->eType, pstDst->eType);
    return MI_SUCCESS;
}

MI_S32 MI_IVE_CheckHwAlphaBlending(MI_IVE_SrcImage_t *pstSrc1, MI_IVE_SrcImage_t *pstSrc2, MI_IVE_SrcImage_t *pstAlpha,
                                   MI_IVE_DstImage_t *pstDst)
{
    return CHECK_HW_IMAGES(pstSrc1, pstSrc2, pstAlpha, pstDst);
}

MI_S32 MI_IVE_CheckAlphaBlending(MI_IVE_HANDLE hHandle, MI_IVE_SrcImage_t *pstSrc1, MI_IVE_SrcImage_t *pstSrc2,
                                 MI_IVE_SrcImage_t *pstAlpha, MI_IVE_DstImage_t *pstDst)
{
    CHECK_HANDLE(hHandle);
    CHECK_SIZE(pstSrc1, pstDst, "src1", "dst");
    CHECK_SIZE(pstSrc1, pstSrc2, "src1", "src2");
    CHECK_SIZE(pstSrc1, pstAlpha, "src1", "alpha");
    CHECK(IS_TYPE(pstSrc1, U8C1) && IS_TYPE(pstSrc2, U8C1) && IS_TYPE(pstAlpha, U8C1) && IS_TYPE(pstDst, U8C1),
          "err src1 type=%d, src2 type=%d, alpha type=%d dst type=%d", pstSrc1->eType, pstSrc2->eType, pstAlpha->eType,
          pstDst->eType);
    return MI_SUCCESS;
}

MI_S32 MI_IVE_CheckShiftDetector(MI_IVE_HANDLE hHandle, MI_IVE_SrcImage_t *pstSrc1, MI_IVE_SrcImage_t *pstSrc2,
                                 MI_IVE_DstImage_t *pstDstX, MI_IVE_DstImage_t *pstDstY,
                                 MI_IVE_SHIFT_DETECT_CTRL_t *pstCtrl)
{
    CHECK_HANDLE(hHandle);
    CHECK(pstCtrl->enMode < E_MI_IVE_SHIFT_DETECT_MODE_MAX, "err enMode(%d)", pstCtrl->enMode);
    CHECK(pstCtrl->u16Top + pstCtrl->u16Height <= pstSrc1->u16Height
              && pstCtrl->u16Left + pstCtrl->u16Width <= pstSrc1->u16Width,
          "the position of tracking ROI exceeds the image size");
    CHECK_SIZE(pstSrc1, pstSrc2, "src1", "src2");
    CHECK_SIZE(pstDstX, pstDstY, "dstx", "dsty");
    CHECK(IS_TYPE(pstSrc1, U8C1) && IS_TYPE(pstSrc2, U8C1), "err src1 type=%d, src2 type=%d", pstSrc1->eType,
          pstSrc2->eType);
    return MI_SUCCESS;
}

MI_S32 MI_IVE_CheckHwBGBlur(MI_IVE_SrcImage_t *pstSrcYMask, MI_IVE_SrcImage_t *pstSrcUvMask,
                            MI_IVE_SrcImage_t *pstSrcOri, MI_IVE_SrcImage_t *pstSrcRepBg, MI_IVE_DstImage_t *pstDst,
                            MI_IVE_BgBlurCtrl_t *pstCtrl)
{
    CHECK_HW(_MI_IVE_CheckImagePhy(pstSrcYMask));
    CHECK_HW(_MI_IVE_CheckImagePhy(pstSrcUvMask));
    CHECK_HW(_MI_IVE_CheckImagePhy(pstSrcOri));
    CHECK_HW(_MI_IVE_CheckImagePhy(pstSrcRepBg));
    CHECK_HW(_MI_IVE_CheckImagePhy(pstDst));
    CHECK_HW(_MI_IVE_CheckImageAlignSize(pstSrcYMask, 16, 2, 16));
    CHECK_HW(_MI_IVE_CheckImageAlignSize(pstSrcUvMask, 8, 1, 16));
    CHECK_HW(_MI_IVE_CheckImageAlignSize(pstSrcOri, 2, 2, 16));
    CHECK_HW(_MI_IVE_CheckImageAlignSize(pstSrcRepBg, 2, 2, 16));
    CHECK_HW(_MI_IVE_CheckImageAlignSize(pstDst, 2, 2, 16));
    return MI_SUCCESS;
}

static int _MI_IVE_MaskHeight(MI_IVE_SrcImage_t *pstSrcYMask, MI_IVE_SrcImage_t *pstSrcOri)
{
    return (pstSrcOri->u16Height * pstSrcYMask->u16Width / pstSrcOri->u16Width) & ~1;
}

MI_S32 MI_IVE_CheckBGBlur(MI_IVE_HANDLE hHandle, MI_IVE_SrcImage_t *pstSrcYMask, MI_IVE_SrcImage_t *pstSrcUvMask,
                          MI_IVE_SrcImage_t *pstSrcOri, MI_IVE_SrcImage_t *pstSrcRepBg, MI_IVE_DstImage_t *pstDst,
                          MI_IVE_BgBlurCtrl_t *pstCtrl)
{
    MI_IVE_BgBlurMode_e eMode;

    CHECK_HANDLE(hHandle);
    eMode = pstCtrl->eBgBlurMode;
    CHECK(eMode == E_MI_IVE_BGBLUR_MODE_BLUR || eMode == E_MI_IVE_BGBLUR_MODE_MOSAIC
              || eMode == E_MI_IVE_BGBLUR_MODE_BLUR_AND_MOSAIC,
          "err bgblur mode(%d)", eMode);
    CHECK(eMode == E_MI_IVE_BGBLUR_MODE_MOSAIC || (pstCtrl->u8ScalingStage >= 1 && pstCtrl->u8ScalingStage <= 15),
          "err u8ScalingStage(%d), range:1~15!", pstCtrl->u8ScalingStage);
    CHECK(pstCtrl->u8SaturationLv <= 128, "err u8SaturationLv(%d), range:0~128!", pstCtrl->u8SaturationLv);
    CHECK(pstCtrl->eBgBlurMaskOp <= E_MI_IVE_BGBLUR_MASK_OP_ERODE, "err mask op mode(%d)", pstCtrl->eBgBlurMaskOp);
    CHECK(eMode == E_MI_IVE_BGBLUR_MODE_BLUR
              || (pstCtrl->u8MosaicSize >= 2 && pstCtrl->u8MosaicSize <= 10 && pstCtrl->u8MosaicSize % 2 == 0),
          "err u8MosaicSize(%d)!, range:[2,4,6,8,10]", pstCtrl->u8MosaicSize);
    CHECK(pstSrcYMask->u16Width == (pstSrcOri->u16Width < pstSrcOri->u16Height ? 480 : 640),
          "err Ymask w(%d)! fix to %d(%d) when ori w>=h(w<h)", pstSrcYMask->u16Width, 640, 480);
    CHECK(pstSrcYMask->u16Height == _MI_IVE_MaskHeight(pstSrcYMask, pstSrcOri),
          "err Ymask h(%d), expected h(%d) is (Ymask w*ori h/ori w) aligned down to 2.", pstSrcYMask->u16Height,
          _MI_IVE_MaskHeight(pstSrcYMask, pstSrcOri));
    CHECK(pstSrcYMask->u16Width == pstSrcUvMask->u16Width * 2 && pstSrcYMask->u16Height == pstSrcUvMask->u16Height * 2,
          "err Uvmask w:h=%d:%d, expetect w:h is Ymask (w/2):(h/2)=%d:%d)!", pstSrcUvMask->u16Width,
          pstSrcUvMask->u16Height, pstSrcYMask->u16Width / 2, pstSrcYMask->u16Height / 2);
    CHECK(pstSrcRepBg->u16Width == pstSrcYMask->u16Width && pstSrcRepBg->u16Height == pstSrcYMask->u16Height,
          "err RepBg w:h=%d:%d, expetect w:h is Ymask w:h=%d:%d)!", pstSrcRepBg->u16Width, pstSrcRepBg->u16Height,
          pstSrcYMask->u16Width, pstSrcYMask->u16Height);
    CHECK(pstDst->u16Width == pstSrcOri->u16Width && pstSrcOri->u16Width >= 64 && pstSrcOri->u16Width <= 3840
              && pstDst->u16Height == pstSrcOri->u16Height && pstSrcOri->u16Height >= 64
              && pstSrcOri->u16Height <= 2160,
          "err ori w/h=%d/%d, dst w/h=%d/%d, ori and dst w/h must be equal and be in range of (w)%d~%d/(h)%d~%d !",
          pstSrcOri->u16Width, pstSrcOri->u16Height, pstDst->u16Width, pstDst->u16Height, 64, 3840, 64, 2160);
    CHECK(pstDst->eType == pstSrcOri->eType && IS_TYPE(pstSrcOri, YUV420SP),
          "err ori fmt=%d, dst fmt=%d, ori and dst fmt must be equal and be %d", pstSrcOri->eType, pstDst->eType,
          E_MI_IVE_IMAGE_TYPE_YUV420SP);
    return MI_SUCCESS;
}

MI_S32 MI_IVE_CheckMedianFilter(MI_IVE_HANDLE hHandle, MI_IVE_SrcImage_t *pstSrc, MI_IVE_DstImage_t *pstDst,
                                MI_IVE_MedianFilterCtrl_t *pstCtrl)
{
    CHECK_HANDLE(hHandle);
    CHECK(pstCtrl->eMode < E_MI_IVE_MEDIAN_FILTER_MODE_MAX, "err mode=%d", pstCtrl->eMode);
    CHECK(pstCtrl->eKernelSize < MI_IVE_MEDIAN_FILTER_KERNEL_SIZE_MAX, "err kernel size=%d", pstCtrl->eKernelSize);
    CHECK_SIZE(pstSrc, pstDst, "src", "dst");
    CHECK(pstSrc->eType == pstDst->eType, "err src type=%d and dst type=%d", pstSrc->eType, pstDst->eType);
    CHECK(IS_TYPE(pstSrc, U8C1) || IS_TYPE(pstSrc, U8C3_PACKAGE), "err img type=%d", pstSrc->eType);
    return MI_SUCCESS;
}
