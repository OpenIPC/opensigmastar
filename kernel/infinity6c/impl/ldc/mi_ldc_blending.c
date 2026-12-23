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
#include "mi_ldc_debug.h"

typedef enum
{
    E_MI_LDC_BLENDING_ALPHABLEND = 0,
    E_MI_LDC_BLENDING_MULTIBAND  = 1,
    E_MI_LDC_BLENDING_NUM        = 2,
} MI_LDC_BLENDING_Type_e;

struct MI_LDC_BLENDING_ModInfo_s
{
    MI_BOOL                bInited;
    MI_LDC_BLENDING_Type_e eLibType;
    MI_HANDLE              hLibRes;
};

typedef struct MI_LDC_BLENDING_ModInfo_s MI_LDC_BLENDING_ModInfo_t;

struct MI_LDC_BLENDING_CallBack_s
{
    MI_S32 (*Init)(MI_LDC_IMPL_ChnInfo_t *, MI_HANDLE *, MI_LDC_IMPL_ChnAttr_t *, MI_LDC_BLENDING_Param_t *);
    MI_S32 (*UpdateCfg)(MI_LDC_IMPL_ChnInfo_t *, MI_HANDLE, MI_LDC_IMPL_ChnAttr_t *, MI_LDC_BLENDING_Param_t *);
    MI_S32 (*DeInit)(MI_LDC_IMPL_ChnInfo_t *, MI_HANDLE);
    MI_S32 (*Blend)(MI_LDC_IMPL_ChnInfo_t *, MI_HANDLE, MI_LDC_BLENDING_Info_t *, MI_LDC_BLENDING_DirectBuf_t *, MI_LDC_BLENDING_DirectBuf_t *, MI_U32);
};

typedef struct MI_LDC_BLENDING_CallBack_s MI_LDC_BLENDING_CallBack_t;

static const MI_LDC_BLENDING_CallBack_t g_callbackList[E_MI_LDC_BLENDING_NUM] = {
    [E_MI_LDC_BLENDING_ALPHABLEND] = {NULL, NULL, NULL, NULL},
    [E_MI_LDC_BLENDING_MULTIBAND]  = {NULL, NULL, NULL, NULL},
};

inline MI_S32 MI_LDC_BLENDING_Init(MI_LDC_IMPL_ChnInfo_t *pstChnInfo, MI_LDC_IMPL_ChnAttr_t *pstSetChnAttr, MI_LDC_BLENDING_Param_t *pstParam)
{
    MI_LDC_BLENDING_ModInfo_t *h = (MI_LDC_BLENDING_ModInfo_t *)pstChnInfo->hBlend;

    if (pstSetChnAttr == NULL || pstParam == NULL)
    {
        LDC_IMPL_ERR(81, "Invalid Param:%llx %llx\n", pstSetChnAttr, pstParam);
        return MI_ERR_LDC_ILLEGAL_PARAM;
    }

    if (h != NULL)
    {
        return MI_SUCCESS;
    }

    h = CamOsMemCalloc(1, sizeof(MI_LDC_BLENDING_ModInfo_t));

    LDC_IMPL_WARN(99, "no support alphablend\n");
    LDC_IMPL_WARN(117, "no support multiband lib\n");

    CamOsMemRelease(h);
    return MI_ERR_LDC_FAIL;
}

MI_S32 MI_LDC_BLENDING_DeInit(MI_LDC_IMPL_ChnInfo_t *pstChnInfo)
{
    MI_S32                            s32Ret = MI_SUCCESS;
    MI_LDC_BLENDING_ModInfo_t *       h      = (MI_LDC_BLENDING_ModInfo_t *)pstChnInfo->hBlend;
    const MI_LDC_BLENDING_CallBack_t *pC;

    if (h == NULL || !h->bInited)
    {
        return MI_SUCCESS;
    }

    pC = &g_callbackList[h->eLibType];
    LDC_IMPL_BUGON(155, pC->DeInit == NULL);

    s32Ret = pC->DeInit(pstChnInfo, h->hLibRes);
    CamOsMemRelease(h);
    pstChnInfo->hBlend = 0;

    return s32Ret;
}

MI_S32 MI_LDC_BLENDING_UpdateCfg(MI_LDC_IMPL_ChnInfo_t *pstChnInfo, MI_LDC_IMPL_ChnAttr_t *pstSetChnAttr, MI_LDC_BLENDING_Param_t *pstParam)
{
    MI_S32                            s32Ret = MI_SUCCESS;
    const MI_LDC_BLENDING_CallBack_t *pC;
    MI_LDC_BLENDING_ModInfo_t *       h = (MI_LDC_BLENDING_ModInfo_t *)pstChnInfo->hBlend;

    if (h == NULL || !h->bInited)
    {
        s32Ret = MI_LDC_BLENDING_Init(pstChnInfo, pstSetChnAttr, pstParam);
        if (s32Ret != MI_SUCCESS)
        {
            goto EXIT;
        }
        return MI_SUCCESS;
    }

    pC = &g_callbackList[h->eLibType];
    if (pC->UpdateCfg == NULL)
    {
        goto EXIT;
    }

    s32Ret = pC->UpdateCfg(pstChnInfo, h->hLibRes, pstSetChnAttr, pstParam);
    if (s32Ret != MI_SUCCESS)
    {
        goto EXIT;
    }

    return MI_SUCCESS;

EXIT:
    pstChnInfo->hBlend = 0;
    return s32Ret;
}

MI_S32 MI_LDC_BLENDING_Blend(MI_LDC_IMPL_ChnInfo_t *pstChnInfo, MI_LDC_BLENDING_Info_t *pBlendInfo, MI_LDC_BLENDING_DirectBuf_t *pstFrameBuf, MI_LDC_BLENDING_DirectBuf_t *pstBlendBuf, MI_U32 u32TimeMs)
{
    MI_LDC_BLENDING_ModInfo_t *       h = (MI_LDC_BLENDING_ModInfo_t *)pstChnInfo->hBlend;
    const MI_LDC_BLENDING_CallBack_t *pC;

    if (h == NULL || !h->bInited)
    {
        LDC_IMPL_WARN(219, "not inited\n");
        return MI_SUCCESS;
    }

    pC = &g_callbackList[h->eLibType];
    LDC_IMPL_BUGON(223, pC->Blend == NULL);

    return pC->Blend(pstChnInfo, h->hLibRes, pBlendInfo, pstFrameBuf, pstBlendBuf, u32TimeMs);
}
