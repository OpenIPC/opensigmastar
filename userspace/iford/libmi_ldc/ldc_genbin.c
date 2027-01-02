#include "ldc_print.h"

#include "cam_os_wrapper.h"
#include "ldc_cvlib.h"
#include "ldc_eptz.h"
#include "ldc_genbin.h"

typedef enum
{
    E_LDC_GENBIN_LIBTYPE_EPTZ = 0,
    E_LDC_GENBIN_LIBTYPE_CV = 1,
    E_LDC_GENBIN_LIBTYPE_DEBUG_BIN = 2,
    E_LDC_GENBIN_LIBTYPE_NUM = 3,
} LDC_GENBIN_LibType_e;

typedef struct LDC_GENBIN_ModInfo_s
{
    MI_BOOL bInited;
    LDC_GENBIN_LibType_e eLibType;
    MI_VIRT hLibRes;
} LDC_GENBIN_ModInfo_t;

typedef struct LDC_GENBIN_CallBack_s
{
    MI_S32 (*Init)(mi_ldc_ChnInfo_t *, MI_VIRT *, LDC_GENBIN_ChnAttr_t *, LDC_GENBIN_Param_t *);
    MI_S32 (*DeInit)(mi_ldc_ChnInfo_t *, MI_VIRT);
    MI_S32 (*UpdateCfg)(mi_ldc_ChnInfo_t *, MI_VIRT, LDC_GENBIN_ChnAttr_t *, LDC_GENBIN_Param_t *, LDC_GENBIN_Bin_t **, MI_S32 *, MI_BOOL *);
    MI_S32 (*GenBins)(mi_ldc_ChnInfo_t *, MI_VIRT, LDC_GENBIN_ChnAttr_t *, LDC_GENBIN_Param_t *, LDC_GENBIN_Bin_t **, MI_S32 *);
    MI_S32 (*FreeBins)(mi_ldc_ChnInfo_t *, MI_VIRT, LDC_GENBIN_Bin_t **, MI_S32);
    MI_S32 (*GetDispMapSize)(mi_ldc_ChnInfo_t *, MI_VIRT, MI_LDC_DispMapConf_t *, MI_LDC_DispMapSize_t *);
    MI_S32 (*GetDispMapInfo)(mi_ldc_ChnInfo_t *, MI_VIRT, MI_LDC_DispMapConf_t *, MI_LDC_DispMapInfo_t *);
    MI_S32 (*QueryMapPoint)(mi_ldc_ChnInfo_t *, MI_VIRT, MI_LDC_DispMapSize_t *, MI_LDC_DispMapInfo_t *, MI_LDC_Point_t *, MI_LDC_Point_t *);
    MI_S32 (*MapBorderInit)(mi_ldc_ChnInfo_t *, MI_VIRT);
    MI_S32 (*MapBorderGetSize)(mi_ldc_ChnInfo_t *, MI_VIRT, MI_U32, MI_U32 *);
    MI_S32 (*MapBorderGetData)(mi_ldc_ChnInfo_t *, MI_VIRT, MI_U32, MI_LDC_Point_t *);
    MI_S32 (*MapBorderDeInit)(mi_ldc_ChnInfo_t *, MI_VIRT);
    MI_S32 (*GetBoundaryParam)(mi_ldc_ChnInfo_t *, MI_VIRT, MI_LDC_BoundaryParam_t *);
} LDC_GENBIN_CallBack_t;

static LDC_GENBIN_CallBack_t g_callbackList[E_LDC_GENBIN_LIBTYPE_NUM] = {
    [E_LDC_GENBIN_LIBTYPE_EPTZ] =
        {
            .Init = LDC_EPTZ_Init,
            .DeInit = LDC_EPTZ_DeInit,
            .UpdateCfg = LDC_EPTZ_UpdateCfg,
            .GenBins = LDC_EPTZ_GenBins,
            .FreeBins = LDC_EPTZ_FreeBins,
            .MapBorderInit = LDC_EPTZ_MapBorderInit,
            .MapBorderGetSize = LDC_EPTZ_GetMapBorderSize,
            .MapBorderGetData = LDC_EPTZ_GenMapBorderData,
            .MapBorderDeInit = LDC_EPTZ_MapBorderDeInit,
            .GetBoundaryParam = LDC_EPTZ_GetBoundaryParam,
        },
    [E_LDC_GENBIN_LIBTYPE_CV] =
        {
            .Init = LDC_CVLIB_Init,
            .DeInit = LDC_CVLIB_DeInit,
            .UpdateCfg = LDC_CVLIB_UpdateCfg,
            .GenBins = LDC_CVLIB_GenBins,
            .FreeBins = LDC_CVLIB_FreeBins,
            .GetDispMapSize = LDC_CVLIB_GetDispMapSize,
            .GetDispMapInfo = LDC_CVLIB_GetDispMapInfo,
            .QueryMapPoint = LDC_CVLIB_QueryMapPoint,
        },
};

MI_S32 LDC_GENBIN_LibInit(mi_ldc_ChnInfo_t *pstChnInfo, LDC_GENBIN_ChnAttr_t *pstSetChnAttr, LDC_GENBIN_Param_t *pstParam)
{
    MI_S32 s32Ret = MI_ERR_LDC_FAIL;
    LDC_GENBIN_ModInfo_t *h = (LDC_GENBIN_ModInfo_t *)pstChnInfo->hBinGen;

    DBG_ENTER();
    if (pstSetChnAttr == NULL || pstParam == NULL)
    {
        DBG_ERR("Invalid Param:%px %px\n", pstSetChnAttr, pstParam);
        return MI_ERR_LDC_ILLEGAL_PARAM;
    }
    if (h != NULL)
    {
        DBG_WRN("has been init:%px h->bInited:%d\n", h, h->bInited);
        return MI_SUCCESS;
    }

    h = CamOsMemCalloc(1, sizeof(LDC_GENBIN_ModInfo_t));
    switch (pstSetChnAttr->pstChnParam->eWorkMode)
    {
    case MI_LDC_WORKMODE_LDC:
    case MI_LDC_WORKMODE_DIS:
    case MI_LDC_WORKMODE_DIS_LDC:
    case MI_LDC_WORKMODE_PMF:
        s32Ret = LDC_EPTZ_Init(pstChnInfo, &h->hLibRes, pstSetChnAttr, pstParam);
        if (s32Ret != MI_SUCCESS)
        {
            goto EXIT;
        }
        h->eLibType = E_LDC_GENBIN_LIBTYPE_EPTZ;
        break;
    case MI_LDC_WORKMODE_STITCH:
    case MI_LDC_WORKMODE_NIR:
    case MI_LDC_WORKMODE_DPU:
    case MI_LDC_WORKMODE_LDC_HORIZONTAL:
        if (LDC_CVLIB_Init == NULL)
        {
            goto EXIT;
        }
        s32Ret = LDC_CVLIB_Init(pstChnInfo, &h->hLibRes, pstSetChnAttr, pstParam);
        if (s32Ret != MI_SUCCESS)
        {
            goto EXIT;
        }
        h->eLibType = E_LDC_GENBIN_LIBTYPE_CV;
        break;
    default:
        goto EXIT;
    }
    h->bInited = TRUE;
    pstChnInfo->hBinGen = (MI_VIRT)h;
    DBG_EXIT();
    return MI_SUCCESS;

EXIT:
    DBG_ERR("unexpect workmode:%d\n", pstSetChnAttr->pstChnParam->eWorkMode);
    CamOsMemRelease(h);
    return s32Ret;
}

MI_S32 LDC_GENBIN_LibDeInit(mi_ldc_ChnInfo_t *pstChnInfo)
{
    MI_S32 s32Ret;
    LDC_GENBIN_ModInfo_t *h = (LDC_GENBIN_ModInfo_t *)pstChnInfo->hBinGen;
    LDC_GENBIN_CallBack_t *pC;

    DBG_ENTER();
    if (h == NULL || !h->bInited)
    {
        DBG_INFO("not inited");
        return MI_SUCCESS;
    }
    pC = &g_callbackList[h->eLibType];
    LDC_GENBIN_MapBorderDeInit(pstChnInfo);
    s32Ret = pC->DeInit(pstChnInfo, h->hLibRes);
    CamOsMemRelease(h);
    pstChnInfo->hBinGen = 0;
    DBG_EXIT();
    return s32Ret;
}

MI_S32 LDC_GENBIN_UpdateCfg(mi_ldc_ChnInfo_t *pstChnInfo, LDC_GENBIN_ChnAttr_t *pstSetChnAttr, LDC_GENBIN_Param_t *pstParam,
                            LDC_GENBIN_Bin_t **ppstCfg, MI_S32 *ps32CfgNum, MI_BOOL *pbUpdateScreen)
{
    MI_S32 s32Ret = MI_SUCCESS;
    LDC_GENBIN_CallBack_t *pC;
    LDC_GENBIN_ModInfo_t *h = (LDC_GENBIN_ModInfo_t *)pstChnInfo->hBinGen;

    DBG_ENTER();
    if (h != NULL && h->bInited)
    {
        pC = &g_callbackList[h->eLibType];
        if (pC->UpdateCfg == NULL)
        {
            DBG_INFO("not UpdateCfg callback\n");
            goto EXIT;
        }
        s32Ret = pC->UpdateCfg(pstChnInfo, h->hLibRes, pstSetChnAttr, pstParam, ppstCfg, ps32CfgNum, pbUpdateScreen);
        if (s32Ret != MI_SUCCESS)
        {
            goto EXIT;
        }
    }
    else
    {
        s32Ret = LDC_GENBIN_LibInit(pstChnInfo, pstSetChnAttr, pstParam);
        if (s32Ret != MI_SUCCESS)
        {
            goto EXIT;
        }
        h = (LDC_GENBIN_ModInfo_t *)pstChnInfo->hBinGen;
        pC = &g_callbackList[h->eLibType];
        s32Ret = pC->GenBins(pstChnInfo, h->hLibRes, pstSetChnAttr, pstParam, ppstCfg, ps32CfgNum);
        if (s32Ret != MI_SUCCESS)
        {
            LDC_GENBIN_LibDeInit(pstChnInfo);
            goto EXIT;
        }
        *pbUpdateScreen = TRUE;
    }
    DBG_EXIT();
    return MI_SUCCESS;

EXIT:
    DBG_EXIT();
    return s32Ret;
}

MI_S32 LDC_GENBIN_GetBins(mi_ldc_ChnInfo_t *pstChnInfo, LDC_GENBIN_ChnAttr_t *pstSetChnAttr, LDC_GENBIN_Param_t *pstParam,
                          LDC_GENBIN_Bin_t **ppstCfg, MI_S32 *ps32CfgNum)
{
    MI_S32 s32Ret;
    LDC_GENBIN_ModInfo_t *h = (LDC_GENBIN_ModInfo_t *)pstChnInfo->hBinGen;
    LDC_GENBIN_CallBack_t *pC;

    DBG_ENTER();
    if (h == NULL || !h->bInited)
    {
        DBG_WRN("not inited\n");
        return MI_SUCCESS;
    }
    pC = &g_callbackList[h->eLibType];
    s32Ret = pC->GenBins(pstChnInfo, h->hLibRes, pstSetChnAttr, pstParam, ppstCfg, ps32CfgNum);
    DBG_EXIT();
    return s32Ret;
}

MI_S32 LDC_GENBIN_PutBins(mi_ldc_ChnInfo_t *pstChnInfo, LDC_GENBIN_Bin_t **ppstCfg, MI_S32 s32CfgNum)
{
    MI_S32 s32Ret;
    LDC_GENBIN_ModInfo_t *h = (LDC_GENBIN_ModInfo_t *)pstChnInfo->hBinGen;
    LDC_GENBIN_CallBack_t *pC;

    DBG_ENTER();
    if (h == NULL || !h->bInited)
    {
        DBG_WRN("not inited\n");
        return MI_SUCCESS;
    }
    pC = &g_callbackList[h->eLibType];
    s32Ret = pC->FreeBins(pstChnInfo, h->hLibRes, ppstCfg, s32CfgNum);
    DBG_EXIT();
    return s32Ret;
}

MI_S32 MI_LDC_GENBIN_GetDispMapSize(mi_ldc_ChnInfo_t *pstChnInfo, MI_LDC_DispMapConf_t *pstMapConf,
                                    MI_LDC_DispMapSize_t *pstMapSize)
{
    LDC_GENBIN_ModInfo_t *h = (LDC_GENBIN_ModInfo_t *)pstChnInfo->hBinGen;
    LDC_GENBIN_CallBack_t *pC;

    if (h == NULL || !h->bInited)
    {
        DBG_WRN("not inited");
        return MI_SUCCESS;
    }
    pC = &g_callbackList[h->eLibType];
    if (pC->GetDispMapSize == NULL)
    {
        return MI_ERR_LDC_FAIL;
    }
    return pC->GetDispMapSize(pstChnInfo, h->hLibRes, pstMapConf, pstMapSize);
}

MI_S32 MI_LDC_GENBIN_GetDispMapInfo(mi_ldc_ChnInfo_t *pstChnInfo, MI_LDC_DispMapConf_t *pstMapConf,
                                    MI_LDC_DispMapInfo_t *pstMapInfo)
{
    LDC_GENBIN_ModInfo_t *h = (LDC_GENBIN_ModInfo_t *)pstChnInfo->hBinGen;
    LDC_GENBIN_CallBack_t *pC;

    if (h == NULL || !h->bInited)
    {
        DBG_WRN("not inited");
        return MI_SUCCESS;
    }
    pC = &g_callbackList[h->eLibType];
    if (pC->GetDispMapInfo == NULL)
    {
        return MI_ERR_LDC_FAIL;
    }
    return pC->GetDispMapInfo(pstChnInfo, h->hLibRes, pstMapConf, pstMapInfo);
}

MI_S32 MI_LDC_GENBIN_QueryMapPoint(mi_ldc_ChnInfo_t *pstChnInfo, MI_LDC_DispMapSize_t *pstMapSize,
                                   MI_LDC_DispMapInfo_t *pstMapInfo, MI_LDC_Point_t *pstOriPoint, MI_LDC_Point_t *pstMapPoint)
{
    LDC_GENBIN_ModInfo_t *h = (LDC_GENBIN_ModInfo_t *)pstChnInfo->hBinGen;
    LDC_GENBIN_CallBack_t *pC;

    if (h == NULL || !h->bInited)
    {
        DBG_WRN("not inited");
        return MI_SUCCESS;
    }
    pC = &g_callbackList[h->eLibType];
    if (pC->QueryMapPoint == NULL)
    {
        return MI_ERR_LDC_FAIL;
    }
    return pC->QueryMapPoint(pstChnInfo, h->hLibRes, pstMapSize, pstMapInfo, pstOriPoint, pstMapPoint);
}

MI_S32 LDC_GENBIN_MapBorderInit(mi_ldc_ChnInfo_t *pstChnInfo)
{
    LDC_GENBIN_ModInfo_t *h = (LDC_GENBIN_ModInfo_t *)pstChnInfo->hBinGen;
    LDC_GENBIN_CallBack_t *pC;

    if (h == NULL || !h->bInited)
    {
        DBG_WRN("not inited");
        return MI_ERR_LDC_FAIL;
    }
    pC = &g_callbackList[h->eLibType];
    if (pC->MapBorderInit == NULL)
    {
        return MI_ERR_LDC_FAIL;
    }
    return pC->MapBorderInit(pstChnInfo, h->hLibRes);
}

MI_S32 LDC_GENBIN_MapBorderDeInit(mi_ldc_ChnInfo_t *pstChnInfo)
{
    LDC_GENBIN_ModInfo_t *h = (LDC_GENBIN_ModInfo_t *)pstChnInfo->hBinGen;
    LDC_GENBIN_CallBack_t *pC;

    if (h == NULL || !h->bInited)
    {
        DBG_INFO("not inited");
        return MI_SUCCESS;
    }
    pC = &g_callbackList[h->eLibType];
    if (pC->MapBorderDeInit == NULL)
    {
        return MI_ERR_LDC_FAIL;
    }
    return pC->MapBorderDeInit(pstChnInfo, h->hLibRes);
}

MI_S32 LDC_GENBIN_MapBorderGetSize(mi_ldc_ChnInfo_t *pstChnInfo, MI_U32 u32RegionId, MI_U32 *pu32MapBorderSize)
{
    LDC_GENBIN_ModInfo_t *h = (LDC_GENBIN_ModInfo_t *)pstChnInfo->hBinGen;
    LDC_GENBIN_CallBack_t *pC;

    if (h == NULL || !h->bInited)
    {
        DBG_WRN("not inited");
        return MI_ERR_LDC_FAIL;
    }
    pC = &g_callbackList[h->eLibType];
    if (pC->MapBorderGetSize == NULL)
    {
        return MI_ERR_LDC_FAIL;
    }
    return pC->MapBorderGetSize(pstChnInfo, h->hLibRes, u32RegionId, pu32MapBorderSize);
}

MI_S32 LDC_GENBIN_MapBorderGetData(mi_ldc_ChnInfo_t *pstChnInfo, MI_U32 u32RegionId, MI_LDC_Point_t *pMapBorderData)
{
    LDC_GENBIN_ModInfo_t *h = (LDC_GENBIN_ModInfo_t *)pstChnInfo->hBinGen;
    LDC_GENBIN_CallBack_t *pC;

    if (h == NULL || !h->bInited)
    {
        DBG_WRN("not inited");
        return MI_ERR_LDC_FAIL;
    }
    pC = &g_callbackList[h->eLibType];
    if (pC->MapBorderGetData == NULL)
    {
        return MI_ERR_LDC_FAIL;
    }
    return pC->MapBorderGetData(pstChnInfo, h->hLibRes, u32RegionId, pMapBorderData);
}

MI_S32 LDC_GENBIN_GetBoundaryParam(mi_ldc_ChnInfo_t *pstChnInfo, MI_LDC_BoundaryParam_t *pstBoundaryParam)
{
    LDC_GENBIN_ModInfo_t *h;
    LDC_GENBIN_CallBack_t *pC;

    if (pstChnInfo == NULL || pstBoundaryParam == NULL)
    {
        DBG_ERR("param is null pointer:\n");
        return MI_ERR_LDC_NULL_PTR;
    }
    h = (LDC_GENBIN_ModInfo_t *)pstChnInfo->hBinGen;
    if (h == NULL || !h->bInited)
    {
        DBG_ERR("not inited\n");
        return MI_ERR_LDC_FAIL;
    }
    pC = &g_callbackList[h->eLibType];
    if (pC->GetBoundaryParam == NULL)
    {
        return MI_SUCCESS;
    }
    return pC->GetBoundaryParam(pstChnInfo, h->hLibRes, pstBoundaryParam);
}
