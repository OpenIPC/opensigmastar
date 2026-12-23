#include "mi_common_datatype.h"
#include "../../interface/include/internal/kernel/mi_print.h"
#include "cam_os_wrapper.h"
#include "mi_sys_datatype.h"
#include "../../mhal/include/common/mhal_common.h"
#include "../../mhal/include/common/mhal_cmdq.h"
#include "../../interface/include/sys/mi_sys_internal_rel.h"
#include "../../interface/include/sys/mi_sys_internal.h"
#include "mi_ldc_impl_datatype.h"
#include "mi_ldc_pass.h"
#include "mi_ldc_debug.h"
#include "mi_ldc_common.h"

#define LDC_MODPARAM_SHOW(fmt, args...)                                                                       \
    do                                                                                                        \
    {                                                                                                         \
        if (IS_PRINT_MATCH_ldc(4, "", ""))                                                                    \
        {                                                                                                     \
            MI_SYS_Proc_Print(4, 0, "\001c\0017", NULL, fmt, IS_PRINT_MATCH_ldc, "", "", "", ##args); \
        }                                                                                                     \
    } while (0)

static inline void _MI_LDC_MODPARAM_DefaultModparam(MI_LDC_IMPL_ModParam_t *pstModParam)
{
    MI_U32 u32PassNum = sizeof(pstModParam->bByPassMode) / sizeof(pstModParam->bByPassMode[0]);
    MI_U32 u32Index;

    LDC_IMPL_BUGON(24, pstModParam == NULL);

    for (u32Index = 0; u32Index < u32PassNum; u32Index++)
    {
        pstModParam->bByPassMode[u32Index] = FALSE;
    }

    pstModParam->bPatternGenEn = FALSE;
}

static inline void _MI_LDC_MODPARAM_ShowModparam(MI_LDC_IMPL_ModParam_t *pstModParam)
{
    LDC_MODPARAM_SHOW("\r\n-------------------------- start dump LDC modparam info --------------------------------\n");
    LDC_MODPARAM_SHOW("%13s%15s\n", "bByPassMode", "bPatternGenEn");
    LDC_MODPARAM_SHOW("%11d,%1d%15d\n", pstModParam->bByPassMode[0], pstModParam->bByPassMode[1], pstModParam->bPatternGenEn);
    LDC_MODPARAM_SHOW("-------------------------- end dump LDC modparam info ----------------------------------\n");
}

MI_S32 MI_LDC_MODPARAM_ModparamInit(void)
{
    MI_LDC_IMPL_ModRes_t *  pstModRes = MI_LDC_COMMON_GetLdcModRes();
    MI_LDC_IMPL_ModParam_t *pstModParam;

    pstModParam            = CamOsMemAlloc(sizeof(MI_LDC_IMPL_ModParam_t));
    pstModRes->pstModParam = pstModParam;
    if (pstModParam == NULL)
    {
        LDC_IMPL_ERR(96, "alloc module Param fail.\n\n");
        return MI_ERR_LDC_NOMEM;
    }

    memset(pstModParam, 0, sizeof(MI_LDC_IMPL_ModParam_t));

    _MI_LDC_MODPARAM_DefaultModparam(pstModRes->pstModParam);
    _MI_LDC_MODPARAM_ShowModparam(pstModRes->pstModParam);

    return MI_SUCCESS;
}

MI_S32 MI_LDC_MODPARAM_ModparamDeinit(void)
{
    MI_LDC_IMPL_ModRes_t *pstModRes = MI_LDC_COMMON_GetLdcModRes();

    if (pstModRes->pstModParam)
    {
        CamOsMemRelease(pstModRes->pstModParam);
        pstModRes->pstModParam = NULL;
    }

    return MI_SUCCESS;
}
