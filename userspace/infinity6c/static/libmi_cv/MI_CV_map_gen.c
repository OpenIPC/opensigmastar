#include <string.h>
#include "cam_os_wrapper.h"
#include "alg_cv.h"

typedef MI_Header_t ALG_Header_t __attribute__((aligned(4)));

int MI_CV_map_gen_getConf(MI_CV_Handle_t hCv, MI_CV_Map_Gen_Conf *pstConf)
{
    MI_CV_Map_Gen_Conf *pstDst = ((ALG_Handle_t *)hCv)->pstMapGenConf;

    pstDst->moduleType   = pstConf->moduleType;
    pstDst->imgWidth     = pstConf->imgWidth;
    pstDst->imgHeight    = pstConf->imgHeight;
    pstDst->gridSize     = pstConf->gridSize;
    pstDst->rotationtype = pstConf->rotationtype;
    pstDst->crop_En      = pstConf->crop_En;
    pstDst->correctAlpha = pstConf->correctAlpha;
    pstDst->correctBeta  = pstConf->correctBeta;
    pstDst->cropwidth    = pstConf->cropwidth;
    pstDst->cropheight   = pstConf->cropheight;
    pstDst->offx         = pstConf->offx;
    pstDst->offy         = pstConf->offy;
    pstDst->arrIntr[0]   = pstConf->arrIntr[0];
    pstDst->arrExtr[0]   = pstConf->arrExtr[0];
    return 0;
}

MI_CV_RetCode_e MI_CV_ParseStaticPara(MI_CV_BufBlock_t *pstJsonBuf, MI_CV_Map_Gen_Conf *pstConf)
{
    MI_CV_RetCode_e eRet;

    kernel_neon_begin();
    eRet = MI_CV_ParseMapJsBuf(pstJsonBuf, pstConf);
    kernel_neon_end();
    return eRet;
}

MI_CV_RetCode_e MI_CV_GenMap(MI_CV_Handle_t hCv, MI_CV_Map_Gen_Conf *pstConf)
{
    MI_CV_Map_Gen_Conf *pstMapGenConf = ((ALG_Handle_t *)hCv)->pstMapGenConf;
    ALG_MapGenPara_t *  pstMapGenPara = ((ALG_Handle_t *)hCv)->pstMapGenPara;

    ALG_MAP_Release(pstMapGenConf, pstMapGenPara);
    MI_CV_map_gen_getConf(hCv, pstConf);

    kernel_neon_begin();
    ALG_MAP_Prepare(pstMapGenConf, pstMapGenPara);
    kernel_neon_end();

    if (ALG_MAP_Process(pstMapGenConf, pstMapGenPara, 2) != 0)
    {
        return E_MI_CV_ERROR;
    }
    return E_MI_CV_SUCCESS;
}

MI_CV_RetCode_e MI_CV_GenBIN(MI_CV_Handle_t hCv, MI_CV_BufBlock_t *pstBinBuf)
{
    ALG_Handle_t *      pHandle       = (ALG_Handle_t *)hCv;
    MI_CV_Map_Gen_Conf *pstMapGenConf = pHandle->pstMapGenConf;
    ALG_MapGenPara_t *  pstMapGenPara = pHandle->pstMapGenPara;
    int                 s32MapNum     = pstMapGenPara->stMap.s32Width * pstMapGenPara->stMap.s32Height;
    ALG_Header_t *      pstHeader;
    int16_t *           ps16Dst;
    int16_t *           ps16Src;
    int                 i;

    if (pstMapGenPara->stMap.ps16Data == NULL && (s32MapNum || pstMapGenConf->moduleType == ALG_MODULE_SINGLE))
    {
        pstBinBuf->pBufAddr = NULL;
        pstBinBuf->u32BufSz = 0;
        return E_MI_CV_ERROR;
    }

    pstBinBuf->u32BufSz = s32MapNum * sizeof(int16_t) + sizeof(MI_Header_t);
    pstBinBuf->pBufAddr = ALG_MallocBy(&pHandle->stMemCb, pstBinBuf->u32BufSz);
    if (pstBinBuf->pBufAddr == NULL)
    {
        ALG_MAP_Release(pHandle->pstMapGenConf, pHandle->pstMapGenPara);
        return E_MI_CV_ERROR;
    }
    memset(pstBinBuf->pBufAddr, 0, s32MapNum * sizeof(int16_t) + sizeof(MI_Header_t));

    pstHeader        = (ALG_Header_t *)pstBinBuf->pBufAddr;
    pstHeader->cropW = pstMapGenConf->cropwidth;
    pstHeader->cropH = pstMapGenConf->cropheight;
    switch (pstMapGenConf->rotationtype)
    {
        case E_ALG_ROTATE_90:
        case E_ALG_ROTATE_270:
        case E_ALG_ROTATE_90_MIRROR:
        case E_ALG_ROTATE_270_MIRROR:
            pstHeader->ldcInW = pstMapGenConf->cropheight;
            pstHeader->ldcInH = pstMapGenConf->cropwidth;
            break;
        default:
            pstHeader->ldcInW = pstMapGenConf->cropwidth;
            pstHeader->ldcInH = pstMapGenConf->cropheight;
            break;
    }
    pstHeader->u32MapGridBits     = pstMapGenConf->gridSize;
    pstHeader->u32MapFixPointBits = ALG_MAP_FIX_POINT_BITS;

    ps16Dst = (int16_t *)(pstHeader + 1);
    ps16Src = pstMapGenPara->stMap.ps16Data;
    for (i = 0; i < s32MapNum; i++)
    {
        ps16Dst[i] = ps16Src[i];
    }

    ALG_MAP_Release(pHandle->pstMapGenConf, pHandle->pstMapGenPara);
    return E_MI_CV_SUCCESS;
}

void MI_CV_FreeBufBlock(MI_CV_BufBlock_t *pstBufBlock)
{
    if (pstBufBlock)
    {
        if (pstBufBlock->pBufAddr)
        {
            ALG_Free(pstBufBlock->pBufAddr);
        }
        memset(pstBufBlock, 0, sizeof(MI_CV_BufBlock_t));
    }
}
