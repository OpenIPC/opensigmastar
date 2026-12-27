#include "isp_macros.h"

int DRV_ISP_SplitImage(ISP_ChnData_t *pChnData, ISP_ChnConfig_t *pChnCfg)
{
    return -1;
}

int DRV_ISP_SliceBuffUpdate(ISP_ChnData_t *pChnData)
{
    return 0;
}

int DRV_ISP_CalcInDmaBuff(ISP_ChnData_t *pChnData, ISP_ChnConfig_t *pChnCfg, ISP_InBufConfig_t *pInBufCfg)
{
    if (pInBufCfg == NULL)
    {
        return -1;
    }
    CamOsMemcpy(pInBufCfg, &pChnCfg->inBufCfg, sizeof(ISP_InBufConfig_t));
    pInBufCfg->rect.x = pChnData->inData.rect.x;
    pInBufCfg->rect.y = pChnData->inData.rect.y;
    pInBufCfg->rect.w = pChnData->inData.rect.w;
    pInBufCfg->rect.h = pChnData->inData.rect.h;
    return 0;
}

int DRV_ISP_CalcOutDmaBuff(ISP_ChnData_t *pChnData, ISP_ChnConfig_t *pChnCfg, ISP_OutConfig_t *pOutCfg)
{
    if (pChnData == NULL || pOutCfg == NULL)
    {
        return -1;
    }
    CamOsMemcpy(pOutCfg, pChnCfg->outCfg, sizeof(pChnCfg->outCfg));
    return 0;
}

int DRV_ISP_SliceProcessPostSta(ISP_ChnData_t *pChnData)
{
    return 0;
}
