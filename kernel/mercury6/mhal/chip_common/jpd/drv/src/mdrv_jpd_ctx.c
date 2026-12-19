#include "../../../../include/common/mhal_common.h"
#include "cam_os_wrapper.h"
#include "../../hal/common/inc/njpeg_def.h"
#include "../inc/mdrv_jpd_st.h"
#include <linux/string.h>

void JpdCtxRelease(void *pCtxIn);
JPD_Ctx_t *JPD_AllocCtx(JPD_Dev_t *pDev);

void JpdCtxRelease(void *pCtxIn)
{
    JPD_Ctx_t *pCtx = (JPD_Ctx_t *)pCtxIn;

    CamOsTsemDeinit(&pCtx->m_Sem);
    CamOsMemRelease(pCtx);
}

JPD_Ctx_t *JPD_AllocCtx(JPD_Dev_t *pDev)
{
    JPD_Ctx_t *pCtx;

    pCtx = CamOsMemCalloc(1, sizeof(JPD_Ctx_t));
    if (!pDev || !pCtx)
    {
        CamOsPrintf("> CamOsMemCalloc Fail \n");
        if (pCtx)
        {
            CamOsMemRelease(pCtx);
            pCtx = NULL;
        }
        return NULL;
    }

    memset(pCtx, 0, sizeof(JPD_Ctx_t));

    pCtx->CtxRelease = JpdCtxRelease;

    return pCtx;
}
