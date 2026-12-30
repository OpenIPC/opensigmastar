#include "../../hal/infinity6e/pub/hal_mipitx_csi_st.h"
#include "../../hal/infinity6e/pub/mipitx_csi_debug.h"
#include "../inc/drv_mipitx_csi_ctx.h"
#include "cam_os_wrapper.h"

unsigned char DrvMipiTxCsiCtxInit(void);
unsigned char DrvMipiTxCsiCtxDeInit(void);
unsigned char DrvMipiTxCsiCtxAllocate(DrvMipiTxCsiCtxConfig_t **pCtx);
unsigned char DrvMipiTxCsiCtxIsAllFree(void);
unsigned char DrvMipiTxCsiCtxFree(DrvMipiTxCsiCtxConfig_t *pCtx);

DrvMipiTxCsiCtxConfig_t gstMipiTxCsiCtxTbl;
unsigned char           gbMipiTxCsiCtxInit;

unsigned char DrvMipiTxCsiCtxInit(void)
{
    u8 *puVar1;
    u32 uVar2;
    u8 uVar3;

    uVar3 = gbMipiTxCsiCtxInit;
    if (gbMipiTxCsiCtxInit == 0)
    {
        gbMipiTxCsiCtxInit = 1;
        gstMipiTxCsiCtxTbl.bUsed = uVar3;
        gstMipiTxCsiCtxTbl.pstHalCtx = (DrvMipiTxCsiHalCtxContain_t *)CamOsMemAlloc(0x5c);
        if (gstMipiTxCsiCtxTbl.pstHalCtx == NULL)
        {
            uVar2 = 0x45;
            puVar1 = "\x1b[1;31m[MIPITX_CSI_CTX] %s %d, Allocate Mhal Ctx Fail\n\x1b[m";
        }
        else
        {
            gstMipiTxCsiCtxTbl.pstHwCtx = (HalMipiTxCsiHwCtxContain_t *)CamOsMemAlloc(0x38);
            if (gstMipiTxCsiCtxTbl.pstHwCtx != NULL)
                return 1;
            CamOsMemRelease(gstMipiTxCsiCtxTbl.pstHalCtx);
            uVar2 = 0x4f;
            puVar1 = "\x1b[1;31m[MIPITX_CSI_CTX] %s %d, Allocate Hal Ctx Fail\n\x1b[m";
        }
        CamOsPrintf(puVar1,__FUNCTION__,uVar2);
        return 0;
    }
    return 1;
}

unsigned char DrvMipiTxCsiCtxDeInit(void)
{
    bool bVar1;

    bVar1 = gbMipiTxCsiCtxInit != 0;
    if (!bVar1)
    {
        CamOsPrintf("\x1b[1;31m[MIPITX_CSI_CTX] %s %d, MipiTxCsi Ctx does not initiate\n\x1b[m", __FUNCTION__, 0x5a);
    }
    else
    {
        gstMipiTxCsiCtxTbl.bUsed = 0;
        CamOsMemRelease(gstMipiTxCsiCtxTbl.pstHalCtx);
        CamOsMemRelease(gstMipiTxCsiCtxTbl.pstHwCtx);
        gstMipiTxCsiCtxTbl.pstHalCtx = NULL;
        gstMipiTxCsiCtxTbl.pstHwCtx = NULL;
        gbMipiTxCsiCtxInit = 0;
    }
    return bVar1;
}

unsigned char DrvMipiTxCsiCtxAllocate(DrvMipiTxCsiCtxConfig_t **pCtx)
{
    char *pcVar1;
    u32 uVar2;

    if (gstMipiTxCsiCtxTbl.bUsed == 1)
    {
        uVar2 = 0x6f;
        pcVar1 = "\x1b[1;31m[MIPITX_CSI_CTX] %s %d, CtxConfig is Empty\n\x1b[m";
    }
    else
    {
        *pCtx = NULL;
        if (gstMipiTxCsiCtxTbl.bUsed != 0)
            goto LAB_00081f02;
        gstMipiTxCsiCtxTbl.bUsed = 1;
        memset(gstMipiTxCsiCtxTbl.pstHalCtx,0,0x5c);
        memset(gstMipiTxCsiCtxTbl.pstHwCtx,0,0x38);
        *pCtx = &gstMipiTxCsiCtxTbl;
        if (!(_gu32MipiTxCsiDbgLevel & 0x8))
            goto LAB_00081f02;
        uVar2 = 0x7d;
        pcVar1 = "[MIPITX_CSI_CTX] %s %d, Ctx Allocated\n";
    }
    CamOsPrintf(pcVar1,__FUNCTION__,uVar2);
LAB_00081f02:
    return *pCtx != NULL;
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
    if (pCtx == NULL)
    {
        CamOsPrintf("\x1b[1;31m[MIPITX_CSI_CTX] %s %d, CtxConfig is Empty\n\x1b[m", __FUNCTION__, 0xa1);
    }
    else
    {
        pCtx->bUsed = 0;
        memset(pCtx->pstHalCtx,0,0x5c);
        memset(pCtx->pstHwCtx,0,0x38);
    }
    return pCtx != NULL;
}
