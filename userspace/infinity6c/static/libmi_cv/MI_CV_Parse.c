#include <string.h>
#include "cam_os_wrapper.h"
#include "alg_cv.h"

MI_CV_RetCode_e MI_CV_Init(MI_CV_Handle_t *phCv, MI_CV_InitPara_t *pstInitPara)
{
    ALG_Handle_t *   pHandle = NULL;
    MI_CV_CallBack_t stMemCb = g_memCallBacks;

    if (*phCv)
    {
        ALG_WRN(23, "AlgHandle is not null, this may lead to memory leak.\n");
    }

    if (pstInitPara)
    {
        if (pstInitPara->stCVCb.CVMalloc)
        {
            stMemCb.CVMalloc = pstInitPara->stCVCb.CVMalloc;
        }
        if (pstInitPara->stCVCb.CVFree)
        {
            stMemCb.CVFree = pstInitPara->stCVCb.CVFree;
        }
        if (pstInitPara->stCVCb.CVFlush)
        {
            stMemCb.CVFlush = pstInitPara->stCVCb.CVFlush;
        }
    }

    pHandle = ALG_MallocBy(&stMemCb, sizeof(ALG_Handle_t));
    if (pHandle == NULL)
    {
        ALG_ERR(26, "Malloc %s failed.\n", "pTmpHandle");
        return E_MI_CV_ERROR;
    }
    pHandle->pstMapGenConf = NULL;
    pHandle->pstMapGenPara = NULL;
    pHandle->stMemCb       = stMemCb;

    pHandle->pstMapGenConf = ALG_MallocBy(&stMemCb, sizeof(MI_CV_Map_Gen_Conf));
    if (pHandle->pstMapGenConf == NULL)
    {
        ALG_ERR(30, "Malloc %s failed.\n", "pHandle->pstMapGenConf");
        goto FAIL;
    }
    memset(pHandle->pstMapGenConf, 0, sizeof(MI_CV_Map_Gen_Conf));

    pHandle->pstMapGenPara = ALG_MallocBy(&stMemCb, sizeof(ALG_MapGenPara_t));
    if (pHandle->pstMapGenPara == NULL)
    {
        ALG_ERR(34, "Malloc %s failed.\n", "pHandle->pstMapGenPara");
        goto FAIL;
    }
    memset(pHandle->pstMapGenPara, 0, sizeof(ALG_MapGenPara_t));
    pHandle->pstMapGenPara->stMap.pstMemCb = &pHandle->stMemCb;

    *phCv = pHandle;
    return E_MI_CV_SUCCESS;

FAIL:
    if (pHandle->pstMapGenPara)
    {
        ALG_Free(pHandle->pstMapGenPara);
    }
    if (pHandle->pstMapGenConf)
    {
        ALG_Free(pHandle->pstMapGenConf);
    }
    ALG_Free(pHandle);
    return E_MI_CV_ERROR;
}

MI_CV_RetCode_e MI_CV_Deinit(MI_CV_Handle_t hCv)
{
    ALG_Handle_t *pHandle = (ALG_Handle_t *)hCv;

    if (pHandle)
    {
        if (pHandle->pstMapGenPara)
        {
            ALG_Free(pHandle->pstMapGenPara->stMap.ps16Data);
            ALG_Free(pHandle->pstMapGenPara);
        }
        if (pHandle->pstMapGenConf)
        {
            ALG_Free(pHandle->pstMapGenConf);
        }
        ALG_Free(pHandle);
    }
    return E_MI_CV_SUCCESS;
}
