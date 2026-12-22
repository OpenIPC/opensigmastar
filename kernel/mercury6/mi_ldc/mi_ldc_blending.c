#include <linux/kernel.h>
#include <linux/module.h>
#include <linux/string.h>
#include <linux/wait.h>
#include <linux/sched.h>
#include <asm/neon.h>

#include "mi_sys_internal.h"
#include "cam_os_util_list.h"
#include "mi_common_datatype.h"
#include "cam_os_wrapper.h"
#include "cam_os_condition.h"
#include "mi_sys_datatype.h"
#include "mhal_common.h"
#include "mhal_cmdq.h"
#include "mi_ldc_datatype.h"
#include "mi_ldc_bin_cfg.h"
#include "mhal_ldc.h"
#include "mi_mve.h"
#include "mi_eptz_linux.h"
#include "mi_ldc_impl_datatype.h"
#include "mi_print.h"
#include "mi_ldc_impl.h"
#include "mi_ldc_blending.h"
#include "ms_msys.h"

#define LDC_BLEND_RAMP_WIDTH 40
#define LDC_BLEND_MIN_SIZE 32

static uint8_t G_gaussian_array_36[36] = {0,   1,   2,   4,   7,   10,  14,  19,  24,  30,  37,  44,  52,  60,  69,  79,  89,  100,
                                          112, 124, 137, 151, 164, 177, 189, 200, 210, 219, 227, 234, 240, 245, 249, 252, 254, 255};

static MI_LDC_BIN_Config_t *_MI_LDC_BLENDING_GetBin(MI_LDC_IMPL_ViewRes_t *pstViewRes, MI_U32 u32ViewId)
{
    return pstViewRes->stLdcViewInfo[u32ViewId].stLdcViewBinInfo.pVirAddr;
}

MI_BOOL MI_LDC_BLENDING_IsBlendBin(MI_LDC_BIN_Config_t *pstBin)
{
    return pstBin->stHeader.stPreHeader.mode >= E_MI_LDC_BIN_BLEND_ALPHA;
}

MI_BOOL MI_LDC_BLENDING_NeedBlend(MI_LDC_IMPL_ViewRes_t *pstViewRes)
{
    MI_LDC_BIN_Config_t *pstBin = _MI_LDC_BLENDING_GetBin(pstViewRes, 0);

    if (!pstBin || !_MI_LDC_BLENDING_GetBin(pstViewRes, 1) || !_MI_LDC_BLENDING_GetBin(pstViewRes, 2))
        return FALSE;

    return pstBin->stHeader.stPreHeader.mode == LDC_MODE_STITCH || pstBin->stHeader.stPreHeader.mode == LDC_MODE_ST_STITCH;
}

static MI_LDC_BIN_BlendConfig_t *_MI_LDC_BLENDING_GetConfig(MI_LDC_IMPL_ViewRes_t *pstViewRes)
{
    MI_LDC_BIN_Config_t *pstBin = _MI_LDC_BLENDING_GetBin(pstViewRes, 3);

    if (!pstBin || !MI_LDC_BLENDING_IsBlendBin(pstBin)
        || pstViewRes->stLdcViewInfo[3].stLdcViewBinInfo.u32BufSize < sizeof(MI_LDC_BIN_BlendConfig_t))
        return NULL;

    return (MI_LDC_BIN_BlendConfig_t *)pstBin;
}

static void _MI_LDC_BLENDING_SetImage(MVE_SRC_IMAGE_S *pstImage, MVE_IMAGE_TYPE_E enType, uint8_t *pu8Addr, MI_U16 u16Width, MI_U16 u16Height)
{
    memset(pstImage, 0, sizeof(MVE_SRC_IMAGE_S));
    pstImage->enType = enType;
    pstImage->pu8Addr[0] = pu8Addr;
    pstImage->u16Stride[0] = u16Width;
    pstImage->u16Width = u16Width;
    pstImage->u16Height = u16Height;
}

static MI_MVE_RET _MI_LDC_BLENDING_Resize(MVE_HANDLE hMve, MVE_SRC_IMAGE_S *pstSrc, MVE_DST_IMAGE_S *pstDst)
{
    MI_MVE_RET ret;
    MVE_RESIZE_CTRL_S ctrl;

    ctrl.enMode = MVE_RESIZE_TYPE_U8C1;
    MVE_SAFE_CALL(ret = MI_MVE_Resize(hMve, pstSrc, pstDst, &ctrl, 1));

    return ret;
}

static MI_MVE_RET _MI_LDC_BLENDING_SetRamp(MVE_HANDLE hMve, MVE_SRC_IMAGE_S *pstMap, MI_U32 u32RampWidth)
{
    MI_MVE_RET ret;
    MI_U32 u32Row;
    MI_U32 u32Width = pstMap->u16Width;
    MI_U32 u32Left;
    uint8_t *pu8Ramp;
    MVE_SRC_IMAGE_S stGaussian;
    MVE_SRC_IMAGE_S stRamp;

    if (u32RampWidth > u32Width)
        u32RampWidth = u32Width;

    pu8Ramp = CamOsMemAlloc(u32RampWidth);
    if (!pu8Ramp)
        return MI_MVE_RET_MALLOC_ERROR;

    _MI_LDC_BLENDING_SetImage(&stGaussian, MVE_IMAGE_TYPE_U8C1, G_gaussian_array_36, sizeof(G_gaussian_array_36), 1);
    _MI_LDC_BLENDING_SetImage(&stRamp, MVE_IMAGE_TYPE_U8C1, pu8Ramp, u32RampWidth, 1);
    ret = _MI_LDC_BLENDING_Resize(hMve, &stGaussian, &stRamp);
    if (ret != MI_MVE_RET_SUCCESS)
    {
        CamOsMemRelease(pu8Ramp);
        return ret;
    }

    u32Left = (u32Width - u32RampWidth) / 2;
    memset(pstMap->pu8Addr[0], 0, u32Left);
    memcpy(pstMap->pu8Addr[0] + u32Left, pu8Ramp, u32RampWidth);
    memset(pstMap->pu8Addr[0] + u32Left + u32RampWidth, 0xff, u32Width - u32Left - u32RampWidth);
    for (u32Row = 1; u32Row < pstMap->u16Height; u32Row++)
        memcpy(pstMap->pu8Addr[0] + u32Row * pstMap->u16Stride[0], pstMap->pu8Addr[0], u32Width);

    CamOsMemRelease(pu8Ramp);

    return MI_MVE_RET_SUCCESS;
}

static void _MI_LDC_BLENDING_SetChromaMap(MVE_SRC_IMAGE_S *pstMap)
{
    MI_U32 u32Row, u32Col;

    for (u32Row = 0; u32Row < pstMap->u16Height / 2; u32Row++)
    {
        uint8_t *pu8Src = pstMap->pu8Addr[0] + u32Row * 2 * pstMap->u16Stride[0];
        uint8_t *pu8Dst = pstMap->pu8Addr[1] + u32Row * pstMap->u16Stride[1];

        for (u32Col = 0; u32Col + 1 < pstMap->u16Width; u32Col += 2)
            pu8Dst[u32Col] = pu8Dst[u32Col + 1] = pu8Src[u32Col];
    }
}

static MI_S32 _MI_LDC_BLENDING_AllocStrip(MI_LDC_IMPL_ChnInfo_t *pstChnInfo, MI_LDC_IMPL_Blending_t *pstBlend, MI_U32 u32Index)
{
    MI_U32 u32LumaSize = pstBlend->u32Width * pstBlend->u32Height;
    MVE_SRC_IMAGE_S *pstImage = &pstBlend->stStrip[u32Index];
    MI_LDC_IMPL_MmaBuf_t *pstBuf = &pstBlend->stStripBuf[u32Index];
    MI_S32 s32Ret;

    s32Ret = MI_LDC_IMPL_MemAlloc(pstChnInfo, u32Index ? "ldc-blend-dst" : "ldc-blend-src", pstBuf, u32LumaSize * 3 / 2, TRUE);
    if (s32Ret != MI_SUCCESS)
        return s32Ret;

    _MI_LDC_BLENDING_SetImage(pstImage, MVE_IMAGE_TYPE_YUV420SP, pstBuf->pVirAddr, pstBlend->u32Width, pstBlend->u32Height);
    pstImage->pu8Addr[1] = pstImage->pu8Addr[0] + u32LumaSize;
    pstImage->u16Stride[1] = pstBlend->u32Width;

    return MI_SUCCESS;
}

static MI_S32 _MI_LDC_BLENDING_InitMultiband(MI_LDC_IMPL_Blending_t *pstBlend, MI_LDC_BIN_BlendConfig_t *pstCfg)
{
    MVE_SRC_IMAGE_S stFull;
    MI_MVE_RET ret;

    pstBlend->pWorkBuf = CamOsMemAlloc(MI_MVE_MultibandWorkSize(pstBlend->u32Width, pstBlend->u32Height));
    if (!pstBlend->pWorkBuf)
        return MI_ERR_LDC_NOMEM;

    if (_MI_LDC_BLENDING_SetRamp(pstBlend->hMve, &pstBlend->alpha0, pstCfg->s32AlphaWidth) != MI_MVE_RET_SUCCESS)
        return MI_ERR_LDC_FAIL;

    if (MI_MVE_AllocateImage(pstBlend->hMve, &pstBlend->stAlphaLow, MVE_IMAGE_TYPE_U8C1, (pstBlend->u32Width + 15) / 16,
                             (pstBlend->u32Width + 15) / 16, (pstBlend->u32Height + 15) / 16, "MVE_Input2", MVE_MEM_ALLOC_TYPE_VIRTUAL)
        != MI_MVE_RET_SUCCESS)
        return MI_ERR_LDC_NOMEM;

    if (MI_MVE_AllocateImage(pstBlend->hMve, &stFull, MVE_IMAGE_TYPE_U8C1, pstBlend->u32Width, pstBlend->u32Width, pstBlend->u32Height,
                             "MVE_Input3", MVE_MEM_ALLOC_TYPE_VIRTUAL)
        != MI_MVE_RET_SUCCESS)
        return MI_ERR_LDC_NOMEM;

    ret = _MI_LDC_BLENDING_SetRamp(pstBlend->hMve, &stFull, pstBlend->u32Width);
    if (ret == MI_MVE_RET_SUCCESS)
        ret = _MI_LDC_BLENDING_Resize(pstBlend->hMve, &stFull, &pstBlend->stAlphaLow);
    MI_MVE_FreeImage(pstBlend->hMve, &stFull);

    return (ret == MI_MVE_RET_SUCCESS) ? MI_SUCCESS : MI_ERR_LDC_FAIL;
}

static MI_S32 _MI_LDC_BLENDING_InitConfig(MI_LDC_IMPL_Blending_t *pstBlend, MI_LDC_BIN_BlendConfig_t *pstCfg, MI_LDC_BIN_ImageDesc_t *pstOverlap)
{
    const MI_LDC_BIN_BlendRect_t *pstLeft = &pstCfg->astBlock[0];
    const MI_LDC_BIN_BlendRect_t *pstRight = &pstCfg->astBlock[1];
    const MI_LDC_BIN_BlendRect_t *pstStrip = &pstCfg->astBlock[2];
    const MI_LDC_BIN_BlendRect_t *pstRect = &pstCfg->astRect[0];
    MI_S32 s32Ofs;

    pstBlend->eMode = pstCfg->stHeader.stPreHeader.mode;
    if (pstBlend->eMode == E_MI_LDC_BIN_BLEND_ALPHA)
    {
        pstBlend->u32Width = pstCfg->s32AlphaWidth;
        s32Ofs = pstRect->s32X - (pstLeft->s32X + pstLeft->s32Width) + pstStrip->s32Width + (pstRect->s32Width - pstCfg->s32AlphaWidth) / 2;
    }
    else if (pstBlend->eMode == E_MI_LDC_BIN_BLEND_MULTIBAND)
    {
        pstBlend->u32Width = pstCfg->s32MultibandWidth;
        s32Ofs = (pstStrip->s32Width - pstCfg->s32MultibandWidth) / 2;
        if ((pstBlend->u32Width & 15) || pstBlend->u32Width < LDC_BLEND_MIN_SIZE || pstOverlap->u16Height < LDC_BLEND_MIN_SIZE
            || pstCfg->s32AlphaWidth > pstCfg->s32MultibandWidth)
            return MI_ERR_LDC_ILLEGAL_PARAM;
    }
    else
    {
        return MI_ERR_LDC_ILLEGAL_PARAM;
    }

    pstBlend->u32Height = pstOverlap->u16Height;
    pstBlend->u32SrcX = pstStrip->s32X + s32Ofs;
    pstBlend->u32DstX = pstRight->s32X - pstStrip->s32Width + s32Ofs;
    pstBlend->u32RestWidth = pstStrip->s32Width - s32Ofs - pstBlend->u32Width;

    if (pstCfg->s32AlphaWidth < 2 || (pstCfg->s32AlphaWidth & 1) || pstStrip->s32X < 0 || pstStrip->s32Width <= 0
        || pstStrip->s32Width > 0xffff || pstRight->s32X < pstStrip->s32Width || pstRight->s32X > 0xffff || pstStrip->s32X > 0xffff
        || s32Ofs < 0 || s32Ofs > pstStrip->s32Width || pstBlend->u32Width > pstStrip->s32Width - s32Ofs)
        return MI_ERR_LDC_ILLEGAL_PARAM;

    return MI_SUCCESS;
}

static MI_S32 _MI_LDC_BLENDING_InitWithConfig(MI_LDC_IMPL_ChnInfo_t *pstChnInfo, MI_LDC_IMPL_Blending_t *pstBlend, MI_LDC_BIN_BlendConfig_t *pstCfg)
{
    MVE_SRC_IMAGE_S stMap;
    MI_S32 s32Ret;

    s32Ret = _MI_LDC_BLENDING_AllocStrip(pstChnInfo, pstBlend, 0);
    if (s32Ret == MI_SUCCESS)
        s32Ret = _MI_LDC_BLENDING_AllocStrip(pstChnInfo, pstBlend, 1);
    if (s32Ret != MI_SUCCESS)
        return s32Ret;

    if (pstBlend->eMode == E_MI_LDC_BIN_BLEND_MULTIBAND)
        return _MI_LDC_BLENDING_InitMultiband(pstBlend, pstCfg);

    _MI_LDC_BLENDING_SetImage(&stMap, MVE_IMAGE_TYPE_U8C1, pstCfg->au8Map[1], LDC_BLEND_MAP_WIDTH, LDC_BLEND_MAP_HEIGHT);

    return (_MI_LDC_BLENDING_Resize(pstBlend->hMve, &stMap, &pstBlend->alpha0) == MI_MVE_RET_SUCCESS) ? MI_SUCCESS : MI_ERR_LDC_FAIL;
}

MI_S32 MI_LDC_BLENDING_Init(MI_LDC_IMPL_ChnInfo_t *pstChnInfo, MI_LDC_IMPL_ViewRes_t *pstViewRes)
{
    MI_LDC_IMPL_Blending_t *pstBlend = &pstViewRes->stBlending;
    MI_LDC_BIN_ImageDesc_t *pstOverlap = &_MI_LDC_BLENDING_GetBin(pstViewRes, 2)->stHeader.stLdcOutputImage;
    MI_LDC_BIN_BlendConfig_t *pstCfg = _MI_LDC_BLENDING_GetConfig(pstViewRes);
    MVE_IMG_INFO info;
    MI_S32 s32Ret = MI_SUCCESS;

    memset(pstBlend, 0, sizeof(MI_LDC_IMPL_Blending_t));
    pstBlend->eStatus = E_MI_LDC_BLENDING_STATUS_FAIL;
    pstBlend->u32Width = pstOverlap->u16Width;
    pstBlend->u32Height = pstOverlap->u16Height;

    if (pstCfg)
        s32Ret = _MI_LDC_BLENDING_InitConfig(pstBlend, pstCfg, pstOverlap);
    if (s32Ret != MI_SUCCESS || !pstBlend->u32Width || !pstBlend->u32Height)
    {
        DBG_ERR(__LINE__, "invalid blending config, width %d height %d\n", pstBlend->u32Width, pstBlend->u32Height);
        return MI_ERR_LDC_ILLEGAL_PARAM;
    }

    info.width = pstBlend->u32Width;
    info.height = pstBlend->u32Height;
    pstBlend->hMve = MI_MVE_Init(&info);
    if (!pstBlend->hMve)
    {
        DBG_ERR(__LINE__, "Get MVE handle fail \n");
        return MI_ERR_LDC_FAIL;
    }

    if (MI_MVE_AllocateImage(pstBlend->hMve, &pstBlend->alpha0, MVE_IMAGE_TYPE_YUV420SP, pstBlend->u32Width, pstBlend->u32Width,
                             pstBlend->u32Height, "MVE_Input1", MVE_MEM_ALLOC_TYPE_VIRTUAL)
        != MI_MVE_RET_SUCCESS)
        s32Ret = MI_ERR_LDC_NOMEM;
    else if (pstCfg)
        s32Ret = _MI_LDC_BLENDING_InitWithConfig(pstChnInfo, pstBlend, pstCfg);
    else if (_MI_LDC_BLENDING_SetRamp(pstBlend->hMve, &pstBlend->alpha0, LDC_BLEND_RAMP_WIDTH) != MI_MVE_RET_SUCCESS)
        s32Ret = MI_ERR_LDC_FAIL;

    if (s32Ret != MI_SUCCESS)
    {
        DBG_ERR(__LINE__, "blending init fail, mode 0x%x ret 0x%x\n", pstBlend->eMode, s32Ret);
        MI_LDC_BLENDING_DeInit(pstChnInfo, pstViewRes);
        pstBlend->eStatus = E_MI_LDC_BLENDING_STATUS_FAIL;
        return s32Ret;
    }

    _MI_LDC_BLENDING_SetChromaMap(&pstBlend->alpha0);
    pstBlend->eStatus = E_MI_LDC_BLENDING_STATUS_READY;

    return MI_SUCCESS;
}

void MI_LDC_BLENDING_DeInit(MI_LDC_IMPL_ChnInfo_t *pstChnInfo, MI_LDC_IMPL_ViewRes_t *pstViewRes)
{
    MI_LDC_IMPL_Blending_t *pstBlend = &pstViewRes->stBlending;
    MI_U32 u32Index;

    for (u32Index = 0; u32Index < 2; u32Index++)
    {
        if (pstBlend->stStripBuf[u32Index].phyAddr)
            MI_LDC_IMPL_MemFree(pstChnInfo, &pstBlend->stStripBuf[u32Index], TRUE);
    }

    if (pstBlend->alpha0.u16Width)
        MI_MVE_FreeImage(pstBlend->hMve, &pstBlend->alpha0);

    if (pstBlend->stAlphaLow.u16Width)
        MI_MVE_FreeImage(pstBlend->hMve, &pstBlend->stAlphaLow);

    if (pstBlend->pWorkBuf)
        CamOsMemRelease(pstBlend->pWorkBuf);

    if (pstBlend->hMve)
        MI_MVE_Uninit(pstBlend->hMve);

    memset(pstBlend, 0, sizeof(MI_LDC_IMPL_Blending_t));
}

static MI_S32 _MI_LDC_BLENDING_BdmaCopy(MI_PHY phySrc, MI_U32 u32SrcStride, MI_PHY phyDst, MI_U32 u32DstStride, MI_U32 u32Width, MI_U32 u32Height)
{
    MSYS_DMA_BLIT stCfg;

    if (!u32Width)
        return MI_SUCCESS;

    memset(&stCfg, 0, sizeof(stCfg));
    stCfg.phyaddr_src = phySrc;
    stCfg.phyaddr_dst = phyDst;
    stCfg.lineofst_src = u32SrcStride;
    stCfg.lineofst_dst = u32DstStride;
    stCfg.width_src = u32Width;
    stCfg.width_dst = u32Width;
    stCfg.length = u32Width * u32Height;

    if (msys_dma_blit(&stCfg))
    {
        DBG_ERR(__LINE__, "bdma copy fail, width %d height %d\n", u32Width, u32Height);
        return MI_ERR_LDC_FAIL;
    }

    return MI_SUCCESS;
}

static MI_S32 _MI_LDC_BLENDING_CopyStrip(MI_LDC_IMPL_Blending_t *pstBlend, MI_U32 u32Index, MI_SYS_FrameData_t *pstFrame, MI_U32 u32X, MI_BOOL bToFrame)
{
    MI_U32 u32Plane;
    MI_S32 s32Ret = MI_SUCCESS;

    for (u32Plane = 0; u32Plane < 2 && s32Ret == MI_SUCCESS; u32Plane++)
    {
        MI_PHY phyFrame = pstFrame->phyAddr[u32Plane] + u32X;
        MI_PHY phyStrip = pstBlend->stStripBuf[u32Index].phyAddr + (u32Plane ? pstBlend->u32Width * pstBlend->u32Height : 0);
        MI_U32 u32Height = pstBlend->u32Height >> u32Plane;

        if (bToFrame)
            s32Ret = _MI_LDC_BLENDING_BdmaCopy(phyStrip, pstBlend->u32Width, phyFrame, pstFrame->u32Stride[u32Plane], pstBlend->u32Width, u32Height);
        else
            s32Ret = _MI_LDC_BLENDING_BdmaCopy(phyFrame, pstFrame->u32Stride[u32Plane], phyStrip, pstBlend->u32Width, pstBlend->u32Width, u32Height);
    }

    return s32Ret;
}

static MI_S32 _MI_LDC_BLENDING_BlendStrip(MI_LDC_IMPL_Blending_t *pstBlend, MI_SYS_FrameData_t *pstFrame)
{
    MVE_SRC_IMAGE_S *pstSrc = &pstBlend->stStrip[0];
    MVE_SRC_IMAGE_S *pstDst = &pstBlend->stStrip[1];
    MI_MVE_RET ret;
    MI_S32 s32Ret;
    MI_U32 u32Plane;
    MI_U32 u32End = pstBlend->u32SrcX + pstBlend->u32Width + pstBlend->u32RestWidth;

    if (u32End > pstFrame->u32Stride[0] || pstBlend->u32DstX + pstBlend->u32Width + pstBlend->u32RestWidth > pstBlend->u32SrcX + pstBlend->u32Width
        || pstBlend->u32Height > pstFrame->u16Height)
    {
        DBG_ERR(__LINE__, "blending area outside of the frame, src %d dst %d width %d\n", pstBlend->u32SrcX, pstBlend->u32DstX, pstBlend->u32Width);
        return MI_ERR_LDC_ILLEGAL_PARAM;
    }

    s32Ret = _MI_LDC_BLENDING_CopyStrip(pstBlend, 0, pstFrame, pstBlend->u32SrcX, FALSE);
    if (s32Ret == MI_SUCCESS)
        s32Ret = _MI_LDC_BLENDING_CopyStrip(pstBlend, 1, pstFrame, pstBlend->u32DstX, FALSE);
    if (s32Ret != MI_SUCCESS)
        return s32Ret;

    MI_LDC_IMPL_FlushCache(pstBlend->stStripBuf[0].pVirAddr, pstBlend->stStripBuf[0].u32BufSize);
    MI_LDC_IMPL_FlushCache(pstBlend->stStripBuf[1].pVirAddr, pstBlend->stStripBuf[1].u32BufSize);

    if (pstBlend->eMode == E_MI_LDC_BIN_BLEND_MULTIBAND)
        MVE_SAFE_CALL(ret = MI_MVE_MultibandBlending(pstBlend->hMve, pstSrc, pstDst, &pstBlend->alpha0, &pstBlend->stAlphaLow, pstDst, pstBlend->pWorkBuf));
    else
        MVE_SAFE_CALL(ret = MI_MVE_AlphaBlending(pstBlend->hMve, pstSrc, pstDst, &pstBlend->alpha0, pstDst, 1));

    if (ret != MI_MVE_RET_SUCCESS)
        DBG_ERR(__LINE__, "blending mode 0x%x return ERROR 0x%X\n", pstBlend->eMode, ret);

    MI_LDC_IMPL_FlushCache(pstBlend->stStripBuf[1].pVirAddr, pstBlend->stStripBuf[1].u32BufSize);

    s32Ret = _MI_LDC_BLENDING_CopyStrip(pstBlend, 1, pstFrame, pstBlend->u32DstX, TRUE);
    for (u32Plane = 0; u32Plane < 2 && s32Ret == MI_SUCCESS; u32Plane++)
        s32Ret = _MI_LDC_BLENDING_BdmaCopy(pstFrame->phyAddr[u32Plane] + pstBlend->u32SrcX + pstBlend->u32Width, pstFrame->u32Stride[u32Plane],
                                           pstFrame->phyAddr[u32Plane] + pstBlend->u32DstX + pstBlend->u32Width, pstFrame->u32Stride[u32Plane],
                                           pstBlend->u32RestWidth, pstBlend->u32Height >> u32Plane);

    return s32Ret;
}

static MI_S32 _MI_LDC_BLENDING_BlendInPlace(MI_LDC_IMPL_ViewRes_t *pstViewRes, MI_SYS_FrameData_t *pstFrame)
{
    MI_LDC_IMPL_Blending_t *pstBlend = &pstViewRes->stBlending;
    MI_LDC_BIN_ImageDesc_t *pstRight = &_MI_LDC_BLENDING_GetBin(pstViewRes, 1)->stHeader.stLdcOutputImage;
    MI_LDC_BIN_ImageDesc_t *pstOverlap = &_MI_LDC_BLENDING_GetBin(pstViewRes, 2)->stHeader.stLdcOutputImage;
    MVE_SRC_IMAGE_S src0;
    MVE_DST_IMAGE_S dst0;
    MI_MVE_RET ret;
    uint8_t *pu8Vir;

    if (pstRight->u16StartX < pstOverlap->u16Width || pstOverlap->u16StartX + pstOverlap->u16Width > pstFrame->u32Stride[0]
        || pstOverlap->u16Height > pstFrame->u16Height)
        return MI_ERR_LDC_ILLEGAL_PARAM;

    pu8Vir = MI_LDC_IMPL_Vmap(pstFrame->phyAddr[0], pstFrame->u32BufSize, TRUE);
    if (!pu8Vir)
        return MI_ERR_LDC_FAIL;

    _MI_LDC_BLENDING_SetImage(&src0, MVE_IMAGE_TYPE_YUV420SP, pu8Vir + pstOverlap->u16StartX, pstOverlap->u16Width, pstOverlap->u16Height);
    src0.pu8Addr[1] = src0.pu8Addr[0] + pstFrame->u32Stride[0] * pstFrame->u16Height;
    src0.u16Stride[0] = src0.u16Stride[1] = pstFrame->u32Stride[0];

    dst0 = src0;
    dst0.pu8Addr[0] = pu8Vir + (pstRight->u16StartX - pstOverlap->u16Width);
    dst0.pu8Addr[1] = dst0.pu8Addr[0] + pstFrame->u32Stride[0] * pstFrame->u16Height;

    MVE_SAFE_CALL(ret = MI_MVE_AlphaBlending(pstBlend->hMve, &src0, &dst0, &pstBlend->alpha0, &dst0, 1));
    if (ret != MI_MVE_RET_SUCCESS)
        DBG_ERR(__LINE__, "MI_MVE_AlphaBlending() return ERROR 0x%X\n", ret);

    MI_LDC_IMPL_UnVmap(pu8Vir, pstFrame->u32BufSize);

    return (ret == MI_MVE_RET_SUCCESS) ? MI_SUCCESS : MI_ERR_LDC_FAIL;
}

MI_S32 MI_LDC_BLENDING_Blend(MI_LDC_IMPL_ChnInfo_t *pstChnInfo, MI_LDC_IMPL_ViewRes_t *pstViewRes, MI_SYS_FrameData_t *pstFrame)
{
    MI_LDC_BIN_BlendConfig_t *pstCfg = _MI_LDC_BLENDING_GetConfig(pstViewRes);
    MI_LDC_BIN_ImageDesc_t *pstLeft = &_MI_LDC_BLENDING_GetBin(pstViewRes, 0)->stHeader.stLdcOutputImage;
    MI_LDC_BIN_ImageDesc_t *pstRight = &_MI_LDC_BLENDING_GetBin(pstViewRes, 1)->stHeader.stLdcOutputImage;
    MI_S32 s32Ret;

    if (pstFrame->ePixelFormat != E_MI_SYS_PIXEL_FRAME_YUV_SEMIPLANAR_420)
    {
        DBG_ERR(__LINE__, "output pixel %d no support, only support yuv420nv12 blending\n", pstFrame->ePixelFormat);
        return MI_ERR_LDC_ILLEGAL_PARAM;
    }

    if (pstViewRes->stBlending.eStatus != E_MI_LDC_BLENDING_STATUS_READY)
        return MI_ERR_LDC_FAIL;

    s32Ret = pstCfg ? _MI_LDC_BLENDING_BlendStrip(&pstViewRes->stBlending, pstFrame) : _MI_LDC_BLENDING_BlendInPlace(pstViewRes, pstFrame);

    pstFrame->stContentCropWindow.u16X = 0;
    pstFrame->stContentCropWindow.u16Y = 0;
    pstFrame->stContentCropWindow.u16Width = (pstCfg && pstCfg->u32CropWidth) ? pstCfg->u32CropWidth : pstLeft->u16Width + pstRight->u16Width;
    pstFrame->stContentCropWindow.u16Height = (pstCfg && pstCfg->u32CropHeight) ? pstCfg->u32CropHeight : pstRight->u16Height;

    return s32Ret;
}
