#include "cam_os_wrapper.h"
#include "../../hal/mercury6/pub/hal_mipitx_csi_st.h"
#include "../../hal/common/mipitx_csi_debug.h"
#include "../inc/drv_mipitx_csi_ctx.h"

unsigned char DrvMipiTxCsiCtxInit(void);
unsigned char DrvMipiTxCsiCtxDeInit(void);
unsigned char DrvMipiTxCsiCtxAllocate(DrvMipiTxCsiCtxConfig_t **pCtx);
unsigned char DrvMipiTxCsiCtxIsAllFree(void);
unsigned char DrvMipiTxCsiCtxFree(DrvMipiTxCsiCtxConfig_t *pCtx);

DrvMipiTxCsiCtxConfig_t gstMipiTxCsiCtxTbl;
unsigned char           gbMipiTxCsiCtxInit;

unsigned char DrvMipiTxCsiCtxInit(void)
{
    unsigned char bRet;

    if (gbMipiTxCsiCtxInit)
    {
        bRet = TRUE;
    }
    else
    {
        gstMipiTxCsiCtxTbl.bUsed = FALSE;

        gstMipiTxCsiCtxTbl.pstHalCtx = CamOsMemAlloc(sizeof(DrvMipiTxCsiHalCtxContain_t));

        if (gstMipiTxCsiCtxTbl.pstHalCtx == NULL)
        {
            MIPITX_CSI_ERR("[MIPITX_CSI_CTX] %s %d, Allocate Mhal Ctx Fail\n", __FUNCTION__, 70);
            bRet = FALSE;
        }
        else
        {
            gstMipiTxCsiCtxTbl.pstHwCtx = CamOsMemAlloc(sizeof(HalMipiTxCsiHwCtxContain_t));

            if (gstMipiTxCsiCtxTbl.pstHwCtx == NULL)
            {
                CamOsMemRelease(gstMipiTxCsiCtxTbl.pstHalCtx);
                gstMipiTxCsiCtxTbl.pstHalCtx = NULL;
                MIPITX_CSI_ERR("[MIPITX_CSI_CTX] %s %d, Allocate Hal Ctx Fail\n", __FUNCTION__, 80);
                bRet = FALSE;
            }
            else
            {
                gbMipiTxCsiCtxInit = TRUE;
                bRet = TRUE;
            }
        }
    }

    return bRet;
}

unsigned char DrvMipiTxCsiCtxDeInit(void)
{
    if (gbMipiTxCsiCtxInit == 0)
    {
        MIPITX_CSI_ERR("[MIPITX_CSI_CTX] %s %d, MipiTxCsi Ctx does not initiate\n", __FUNCTION__, 91);
        return FALSE;
    }

    gstMipiTxCsiCtxTbl.bUsed = FALSE;
    CamOsMemRelease(gstMipiTxCsiCtxTbl.pstHalCtx);
    CamOsMemRelease(gstMipiTxCsiCtxTbl.pstHwCtx);
    gstMipiTxCsiCtxTbl.pstHalCtx = NULL;
    gstMipiTxCsiCtxTbl.pstHwCtx  = NULL;
    gbMipiTxCsiCtxInit           = FALSE;

    return TRUE;
}

unsigned char DrvMipiTxCsiCtxAllocate(DrvMipiTxCsiCtxConfig_t **pCtx)
{
    unsigned char bRet;

    if (gstMipiTxCsiCtxTbl.bUsed == TRUE)
    {
        MIPITX_CSI_ERR("[MIPITX_CSI_CTX] %s %d, CtxConfig is Empty\n", __FUNCTION__, 112);
    }
    else
    {
        *pCtx = NULL;

        if (gbMipiTxCsiCtxInit && gstMipiTxCsiCtxTbl.bUsed == FALSE)
        {
            gstMipiTxCsiCtxTbl.bUsed = TRUE;
            memset(gstMipiTxCsiCtxTbl.pstHalCtx, 0, sizeof(DrvMipiTxCsiHalCtxContain_t));
            memset(gstMipiTxCsiCtxTbl.pstHwCtx, 0, sizeof(HalMipiTxCsiHwCtxContain_t));

            *pCtx = &gstMipiTxCsiCtxTbl;
            MIPITX_CSI_DBG(MIPITX_CSI_DBG_LEVEL_CTX, "[MIPITX_CSI_CTX] %s %d, Ctx Allocated\n", __FUNCTION__, 126);
        }
    }

    bRet = *pCtx == NULL ? FALSE : TRUE;

    return bRet;
}

unsigned char DrvMipiTxCsiCtxIsAllFree(void)
{
    unsigned char bFree = TRUE;

    if (gstMipiTxCsiCtxTbl.bUsed)
    {
        bFree = FALSE;
    }

    return bFree;
}

unsigned char DrvMipiTxCsiCtxFree(DrvMipiTxCsiCtxConfig_t *pCtx)
{
    unsigned char bRet = TRUE;

    if (pCtx == NULL)
    {
        bRet = FALSE;
        MIPITX_CSI_ERR("[MIPITX_CSI_CTX] %s %d, CtxConfig is Empty\n", __FUNCTION__, 162);
    }
    else
    {
        pCtx->bUsed = FALSE;
        memset(pCtx->pstHalCtx, 0, sizeof(DrvMipiTxCsiHalCtxContain_t));
        memset(pCtx->pstHwCtx, 0, sizeof(HalMipiTxCsiHwCtxContain_t));
    }

    return bRet;
}
