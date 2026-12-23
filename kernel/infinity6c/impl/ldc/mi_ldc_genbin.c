#include "mi_common_datatype.h"
#include "cam_os_wrapper.h"
#include "mi_sys_datatype.h"
#include "../../mhal/include/common/mhal_common.h"
#include "../../mhal/include/common/mhal_cmdq.h"
#include "../../interface/include/internal/kernel/mi_print.h"
#include "../../interface/include/sys/mi_sys_internal_rel.h"
#include "../../interface/include/sys/mi_sys_internal.h"
#include "mi_ldc_datatype.h"
#include "../../mhal/include/ldc/mhal_ldc.h"
#include "../../interface/include/ldc/mi_eptz_linux.h"
#include "mi_ldc_impl_datatype.h"
#include "mi_ldc_blending.h"
#include "mi_ldc_pass.h"
#include "mi_ldc_genbin.h"
#include "mi_ldc_debug.h"
#include "inc/ldc_cvlib.h"
#include "inc/ldc_dbin.h"

typedef enum
{
    E_MI_LDC_GENBIN_LIBTYPE_EPTZ = 0,
    E_MI_LDC_GENBIN_LIBTYPE_CV = 1,
    E_MI_LDC_GENBIN_LIBTYPE_DEBUG_BIN = 2,
    E_MI_LDC_GENBIN_LIBTYPE_NUM = 3,
} MI_LDC_GENBIN_LibType_e;

struct MI_LDC_GENBIN_ModInfo_s
{
    MI_BOOL bInited;
    MI_LDC_GENBIN_LibType_e eLibType;
    MI_HANDLE hLibRes;
};

typedef struct MI_LDC_GENBIN_ModInfo_s MI_LDC_GENBIN_ModInfo_t;

struct MI_LDC_GENBIN_CallBack_s
{
    MI_S32 (*Init)(MI_LDC_IMPL_ChnInfo_t *, MI_HANDLE *, MI_LDC_IMPL_ChnAttr_t *, MI_LDC_GENBIN_Param_t *);
    MI_S32 (*DeInit)(MI_LDC_IMPL_ChnInfo_t *, MI_HANDLE);
    MI_S32 (*UpdateCfg)(MI_LDC_IMPL_ChnInfo_t *, MI_HANDLE, MI_LDC_IMPL_ChnAttr_t *, MI_LDC_GENBIN_Param_t *, MI_LDC_GENBIN_Bin_t **, MI_S32 *, MI_BOOL *);
    MI_S32 (*GenBins)(MI_LDC_IMPL_ChnInfo_t *, MI_HANDLE, MI_LDC_GENBIN_Param_t *, MI_LDC_GENBIN_Bin_t **, MI_S32 *);
    MI_S32 (*FreeBins)(MI_LDC_IMPL_ChnInfo_t *, MI_HANDLE, MI_LDC_GENBIN_Bin_t **, MI_S32);
    MI_S32 (*AllocBlendInfo)(MI_LDC_IMPL_ChnInfo_t *, MI_HANDLE, MI_LDC_BLENDING_Info_t **, MI_LDC_IMPL_MmaBuf_t *);
    MI_S32 (*FreeBlendInfo)(MI_LDC_IMPL_ChnInfo_t *, MI_HANDLE, MI_LDC_BLENDING_Info_t *);
    MI_BOOL (*CheckDynamicParam)(MI_LDC_IMPL_ChnInfo_t *, MI_HANDLE, MI_LDC_GENBIN_Param_t *);
};

typedef struct MI_LDC_GENBIN_CallBack_s MI_LDC_GENBIN_CallBack_t;

static const MI_LDC_GENBIN_CallBack_t g_callbackList[E_MI_LDC_GENBIN_LIBTYPE_NUM] = {
    [E_MI_LDC_GENBIN_LIBTYPE_EPTZ] = {NULL},
    [E_MI_LDC_GENBIN_LIBTYPE_CV] =
        {
            .Init              = LDC_CVLIB_Init,
            .DeInit            = LDC_CVLIB_DeInit,
            .UpdateCfg         = LDC_CVLIB_UpdateCfg,
            .GenBins           = LDC_CVLIB_GenBins,
            .FreeBins          = LDC_CVLIB_FreeBins,
            .CheckDynamicParam = LDC_CVLIB_CheckDynamicParam,
        },
    [E_MI_LDC_GENBIN_LIBTYPE_DEBUG_BIN] =
        {
            .Init      = LDC_DBIN_Init,
            .DeInit    = LDC_DBIN_DeInit,
            .UpdateCfg = LDC_DBIN_UpdateCfg,
            .GenBins   = LDC_DBIN_GenBins,
            .FreeBins  = LDC_DBIN_FreeBins,
        },
};

inline MI_S32 MI_LDC_GENBIN_LibInit(MI_LDC_IMPL_ChnInfo_t *pstChnInfo, MI_LDC_IMPL_ChnAttr_t *pstSetChnAttr, MI_LDC_GENBIN_Param_t *pstParam)
{
    MI_S32                    s32Ret = MI_ERR_LDC_FAIL;
    MI_LDC_GENBIN_ModInfo_t * h      = (MI_LDC_GENBIN_ModInfo_t *)pstChnInfo->hBinGen;
    MI_LDC_GENBIN_LibType_e   eType;

    if (pstSetChnAttr == NULL || pstParam == NULL)
    {
        LDC_IMPL_ERR(115, "Invalid Param:%llx %llx\n", pstSetChnAttr, pstParam);
        return MI_ERR_LDC_ILLEGAL_PARAM;
    }

    if (h != NULL)
    {
        LDC_IMPL_WARN(121, "has been init:%llx h->bInited:%d\n", h, h->bInited);
        return MI_SUCCESS;
    }

    h = CamOsMemCalloc(1, sizeof(MI_LDC_GENBIN_ModInfo_t));
    if (h == NULL)
    {
        LDC_IMPL_ERR(127, "failed to alloc mem\n");
        return MI_ERR_LDC_NOMEM;
    }

    for (eType = E_MI_LDC_GENBIN_LIBTYPE_EPTZ; eType < E_MI_LDC_GENBIN_LIBTYPE_NUM; eType++)
    {
        if (g_callbackList[eType].Init == NULL)
        {
            continue;
        }

        s32Ret = g_callbackList[eType].Init(pstChnInfo, &h->hLibRes, pstSetChnAttr, pstParam);
        if (s32Ret == MI_SUCCESS)
        {
            h->eLibType         = eType;
            h->bInited          = TRUE;
            pstChnInfo->hBinGen = (MI_HANDLE)h;
            return MI_SUCCESS;
        }
    }

    CamOsMemRelease(h);
    return s32Ret;
}

inline MI_S32 MI_LDC_GENBIN_LibDeInit(MI_LDC_IMPL_ChnInfo_t *pstChnInfo)
{
    MI_S32                          s32Ret = MI_SUCCESS;
    MI_LDC_GENBIN_ModInfo_t *       h      = (MI_LDC_GENBIN_ModInfo_t *)pstChnInfo->hBinGen;
    const MI_LDC_GENBIN_CallBack_t *pC;

    if (h == NULL || !h->bInited)
    {
        LDC_IMPL_WARN(203, "not inited\n");
        return MI_SUCCESS;
    }

    pC = &g_callbackList[h->eLibType];
    LDC_IMPL_BUGON(207, pC->DeInit == NULL);

    s32Ret = pC->DeInit(pstChnInfo, h->hLibRes);
    CamOsMemRelease(h);
    pstChnInfo->hBinGen = 0;

    return s32Ret;
}

MI_S32 MI_LDC_GENBIN_UpdateCfg(MI_LDC_IMPL_ChnInfo_t *pstChnInfo, MI_LDC_IMPL_ChnAttr_t *pstSetChnAttr, MI_LDC_GENBIN_Param_t *pstParam, MI_LDC_GENBIN_Bin_t **ppstCfg, MI_S32 *ps32CfgNum, MI_BOOL *pbUpdateScreen)
{
    MI_S32                          s32Ret = MI_SUCCESS;
    const MI_LDC_GENBIN_CallBack_t *pC;
    MI_LDC_GENBIN_ModInfo_t *       h = (MI_LDC_GENBIN_ModInfo_t *)pstChnInfo->hBinGen;

    if (h == NULL || !h->bInited)
    {
        s32Ret = MI_LDC_GENBIN_LibInit(pstChnInfo, pstSetChnAttr, pstParam);
        if (s32Ret != MI_SUCCESS)
        {
            goto EXIT;
        }

        h      = (MI_LDC_GENBIN_ModInfo_t *)pstChnInfo->hBinGen;
        s32Ret = g_callbackList[h->eLibType].GenBins(pstChnInfo, h->hLibRes, pstParam, ppstCfg, ps32CfgNum);
        if (s32Ret != MI_SUCCESS)
        {
            MI_LDC_GENBIN_LibDeInit(pstChnInfo);
            goto EXIT;
        }

        *pbUpdateScreen = TRUE;
        return MI_SUCCESS;
    }

    pC = &g_callbackList[h->eLibType];
    if (pC->UpdateCfg == NULL)
    {
        goto EXIT;
    }

    s32Ret = pC->UpdateCfg(pstChnInfo, h->hLibRes, pstSetChnAttr, pstParam, ppstCfg, ps32CfgNum, pbUpdateScreen);
    if (s32Ret != MI_SUCCESS)
    {
        goto EXIT;
    }

    return MI_SUCCESS;

EXIT:
    if (pstChnInfo->hBinGen)
    {
        MI_LDC_GENBIN_LibDeInit(pstChnInfo);
    }
    pstChnInfo->hBinGen = 0;
    return s32Ret;
}

MI_S32 MI_LDC_GENBIN_GetBins(MI_LDC_IMPL_ChnInfo_t *pstChnInfo, MI_LDC_GENBIN_Param_t *pstParam, MI_LDC_GENBIN_Bin_t **ppstCfg, MI_S32 *ps32CfgNum)
{
    MI_LDC_GENBIN_ModInfo_t *       h = (MI_LDC_GENBIN_ModInfo_t *)pstChnInfo->hBinGen;
    const MI_LDC_GENBIN_CallBack_t *pC;

    if (h == NULL || !h->bInited)
    {
        LDC_IMPL_WARN(284, "not inited\n");
        return MI_SUCCESS;
    }

    pC = &g_callbackList[h->eLibType];
    LDC_IMPL_BUGON(288, pC->GenBins == NULL);

    return pC->GenBins(pstChnInfo, h->hLibRes, pstParam, ppstCfg, ps32CfgNum);
}

MI_S32 MI_LDC_GENBIN_PutBins(MI_LDC_IMPL_ChnInfo_t *pstChnInfo, MI_LDC_GENBIN_Bin_t **ppstCfg, MI_S32 s32CfgNum)
{
    MI_LDC_GENBIN_ModInfo_t *       h = (MI_LDC_GENBIN_ModInfo_t *)pstChnInfo->hBinGen;
    const MI_LDC_GENBIN_CallBack_t *pC;

    if (h == NULL || !h->bInited)
    {
        LDC_IMPL_WARN(305, "not inited\n");
        return MI_SUCCESS;
    }

    pC = &g_callbackList[h->eLibType];
    LDC_IMPL_BUGON(309, pC->FreeBins == NULL);

    return pC->FreeBins(pstChnInfo, h->hLibRes, ppstCfg, s32CfgNum);
}

MI_BOOL MI_LDC_GENBIN_CheckDynamicParam(MI_LDC_IMPL_ChnInfo_t *pstChnInfo, MI_LDC_GENBIN_Param_t *pstDynamicParam)
{
    MI_LDC_GENBIN_ModInfo_t *       h = (MI_LDC_GENBIN_ModInfo_t *)pstChnInfo->hBinGen;
    const MI_LDC_GENBIN_CallBack_t *pC;

    if (h == NULL || !h->bInited)
    {
        LDC_IMPL_WARN(325, "not inited\n");
        return TRUE;
    }

    pC = &g_callbackList[h->eLibType];
    if (pC->CheckDynamicParam == NULL)
    {
        return TRUE;
    }

    return pC->CheckDynamicParam(pstChnInfo, h->hLibRes, pstDynamicParam);
}
