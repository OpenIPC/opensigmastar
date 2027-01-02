#include <linux/string.h>
#include "../../../hal/pub/pnl_debug.h"
#include "../../../hal/pub/hal_pnl_st.h"
#include "../inc/drv_pnl_ctx.h"
#include "cam_os_wrapper.h"
#include "../inc/drv_pnl_os.h"
#define _DRV_PNL_CTX_C_

#define HAL_PNL_CTX_INST_MAX 2

unsigned char DrvPnlCtxInit(void);
unsigned char DrvPnlCtxDeInit(void);
unsigned char DrvPnlCtxIsAllFree(void);
unsigned char DrvPnlCtxGet(DrvPnlCtxAllocConfig_t *pAllocCfg, DrvPnlCtxConfig_t **pCtx);
unsigned char DrvPnlCtxAllocate(DrvPnlCtxAllocConfig_t *pAllocCfg, DrvPnlCtxConfig_t **pCtx);
unsigned char DrvPnlCtxFree(DrvPnlCtxConfig_t *pCtx);

DrvPnlCtxConfig_t gstPnlCtxTbl[HAL_PNL_CTX_INST_MAX];
unsigned char gbPnlCtxInit = 0;

unsigned char DrvPnlCtxInit(void)
{
    u16 i;

    if (gbPnlCtxInit)
        return 1;
    gbPnlCtxInit = 1;
    for (i = 0; i < HAL_PNL_CTX_INST_MAX; i++)
    {
        gstPnlCtxTbl[i].bUsed = 0;
        gstPnlCtxTbl[i].s16CtxId = -1;
        gstPnlCtxTbl[i].pstHalCtx = DrvPnlOsMemAlloc(sizeof(DrvPnlCtxHalContain_t));
        gstPnlCtxTbl[i].pstHwCtx = DrvPnlOsMemAlloc(sizeof(DrvPnlCtxHwContain_t));
        gstPnlCtxTbl[i].pstHalUnfdCtx = DrvPnlOsMemAlloc(sizeof(DrvPnlUnifiedParamConfig_t));
        if (!gstPnlCtxTbl[i].pstHalCtx || !gstPnlCtxTbl[i].pstHwCtx || !gstPnlCtxTbl[i].pstHalUnfdCtx)
        {
            PNL_ERR("[PNLCTX] %s %d, Allocate Ctx Fail\n", __FUNCTION__, __LINE__);
            DrvPnlCtxDeInit();
            return 0;
        }
    }
    return 1;
}

unsigned char DrvPnlCtxDeInit(void)
{
    u16 i;

    if (gbPnlCtxInit == 0)
    {
        PNL_ERR("%s %d, Pnl Ctx not Inited\n", __FUNCTION__, 111);
        return 0;
    }
    for (i = 0; i < HAL_PNL_CTX_INST_MAX; i++)
    {
        gstPnlCtxTbl[i].bUsed = 0;
        gstPnlCtxTbl[i].s16CtxId = -1;
        gstPnlCtxTbl[i].u16Id = i;
        DrvPnlOsMemRelease(gstPnlCtxTbl[i].pstHalCtx);
        DrvPnlOsMemRelease(gstPnlCtxTbl[i].pstHwCtx);
        DrvPnlOsMemRelease(gstPnlCtxTbl[i].pstHalUnfdCtx);
        gstPnlCtxTbl[i].pstHalUnfdCtx = NULL;
        gstPnlCtxTbl[i].pstHalCtx = NULL;
        gstPnlCtxTbl[i].pstHwCtx = NULL;
    }
    gbPnlCtxInit = 0;
    return 1;
}

unsigned char DrvPnlCtxIsAllFree(void)
{
    u16 i;
    unsigned char bFree = 1;

    for (i = 0; i < HAL_PNL_CTX_INST_MAX; i++)
    {
        if (gstPnlCtxTbl[i].bUsed)
        {
            bFree = 0;
            break;
        }
    }
    return bFree;
}

unsigned char DrvPnlCtxGet(DrvPnlCtxAllocConfig_t *pAllocCfg, DrvPnlCtxConfig_t **pCtx)
{
    u16 i;
    bool bRet = 1;

    if(pAllocCfg == NULL)
    {
        PNL_ERR("[PNLCTX] %40s %d, CtxConfig is Empty\n", __FUNCTION__, 159);
        bRet = 0;
    }
    else
    {
        *pCtx = NULL;

        for(i=0; i<HAL_PNL_CTX_INST_MAX; i++)
        {
            if(gstPnlCtxTbl[i].bUsed == 1 && gstPnlCtxTbl[i].s16CtxId == pAllocCfg->s16CtxId)
            {
                *pCtx = &gstPnlCtxTbl[i];
                PNL_DBG(PNL_DBG_LEVEL_CTX, "[PNLCTX] %40s %d, Ctx Allocated, Id=%d\n",
                    __FUNCTION__, 171, gstPnlCtxTbl[i].u16Id);
                break;
            }
        }
    }

    if(*pCtx == NULL)
    {
        bRet = 0;
    }
    else
    {
        bRet = 1;
    }

    return bRet;
}

unsigned char DrvPnlCtxAllocate(DrvPnlCtxAllocConfig_t *pAllocCfg, DrvPnlCtxConfig_t **pCtx)
{
    u16 i;

    if (pAllocCfg == NULL)
    {
        PNL_ERR("[PNLCTX] %40s %d, CtxConfig is Empty\n", __FUNCTION__, 197);
    }
    else
    {
        *pCtx = NULL;
        for (i = 0; gbPnlCtxInit && i < HAL_PNL_CTX_INST_MAX; i++)
        {
            if (gstPnlCtxTbl[i].bUsed == 0)
            {
                gstPnlCtxTbl[i].bUsed = 1;
                gstPnlCtxTbl[i].s16CtxId = pAllocCfg->s16CtxId;
                memset(gstPnlCtxTbl[i].pstHalCtx, 0, sizeof(DrvPnlCtxHalContain_t));
                memset(gstPnlCtxTbl[i].pstHwCtx, 0, sizeof(DrvPnlCtxHwContain_t));
                memset(gstPnlCtxTbl[i].pstHalUnfdCtx, 0, sizeof(DrvPnlUnifiedParamConfig_t));
                *pCtx = &gstPnlCtxTbl[i];
                PNL_DBG(PNL_DBG_LEVEL_CTX, "[PNLCTX] %40s %d, Ctx Allocated, Id=%d\n", __FUNCTION__, 216, gstPnlCtxTbl[i].u16Id);
                break;
            }
        }
    }
    return *pCtx ? 1 : 0;
}

unsigned char DrvPnlCtxFree(DrvPnlCtxConfig_t *pCtx)
{
    unsigned char bRet = 1;

    if (pCtx == NULL)
    {
        bRet = 0;
        PNL_ERR("[PNLCTX] %40s %d, CtxConfig is Empty\n", __FUNCTION__, 242);
    }
    else
    {
        pCtx->bUsed = 0;
        pCtx->s16CtxId = -1;
        memset(pCtx->pstHalCtx, 0, sizeof(DrvPnlCtxHalContain_t));
        memset(pCtx->pstHwCtx, 0, sizeof(DrvPnlCtxHwContain_t));
        memset(pCtx->pstHalUnfdCtx, 0, sizeof(DrvPnlCtxHwContain_t));
    }
    return bRet;
}
