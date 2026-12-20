#define _DRV_PNL_CTX_C_

#include <linux/string.h>
#include "../../../hal/pub/pnl_debug.h"
#include "../../../hal/pub/hal_pnl_st.h"
#include "../inc/drv_pnl_ctx.h"
#include "cam_os_wrapper.h"
#include "../inc/drv_pnl_os.h"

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
    unsigned char bRet = 1;

    if (gbPnlCtxInit)
    {
        return 1;
    }

    for (i = 0; i < HAL_PNL_CTX_INST_MAX; i++)
    {
        gstPnlCtxTbl[i].bUsed = 0;
        gstPnlCtxTbl[i].s16CtxId = -1;

        gstPnlCtxTbl[i].pstHalCtx = DrvPnlOsMemAlloc(sizeof(DrvPnlCtxHalContain_t));

        if (gstPnlCtxTbl[i].pstHalCtx == NULL)
        {
            bRet = 0;
            PNL_ERR("[PNLCTX] %s %d, Allocate Mhal Ctx Fail\n", __FUNCTION__, 73);
            break;
        }

        gstPnlCtxTbl[i].pstHwCtx = DrvPnlOsMemAlloc(sizeof(DrvPnlCtxHwContain_t));

        if (gstPnlCtxTbl[i].pstHwCtx == NULL)
        {
            DrvPnlOsMemRelease(gstPnlCtxTbl[i].pstHalCtx);
            gstPnlCtxTbl[i].pstHalCtx = NULL;
            bRet = 0;
            PNL_ERR("[PNLCTX] %s %d, Allocate Hal Ctx Fail\n", __FUNCTION__, 84);
            break;
        }

        gstPnlCtxTbl[i].pstHalUnfdCtx = DrvPnlOsMemAlloc(sizeof(DrvPnlUnifiedParamConfig_t));
        if (gstPnlCtxTbl[i].pstHalUnfdCtx == NULL)
        {
            DrvPnlOsMemRelease(gstPnlCtxTbl[i].pstHwCtx);
            DrvPnlOsMemRelease(gstPnlCtxTbl[i].pstHalCtx);
            gstPnlCtxTbl[i].pstHwCtx = NULL;
            gstPnlCtxTbl[i].pstHalCtx = NULL;
            bRet = 0;
            PNL_ERR("[PNLCTX] %s %d, Allocate Hal Unified Ctx Fail\n", __FUNCTION__, 95);
            break;
        }
    }

    if (bRet)
    {
        gbPnlCtxInit = 1;
    }
    else
    {
        while (i--)
        {
            DrvPnlOsMemRelease(gstPnlCtxTbl[i].pstHalUnfdCtx);
            DrvPnlOsMemRelease(gstPnlCtxTbl[i].pstHwCtx);
            DrvPnlOsMemRelease(gstPnlCtxTbl[i].pstHalCtx);
            gstPnlCtxTbl[i].pstHalUnfdCtx = NULL;
            gstPnlCtxTbl[i].pstHwCtx = NULL;
            gstPnlCtxTbl[i].pstHalCtx = NULL;
        }
    }

    return bRet;
}

unsigned char DrvPnlCtxDeInit(void)
{
    u16 i;

    if (gbPnlCtxInit == 0)
    {
        PNL_ERR("%s %d, Pnl Ctx not Inited\n", __FUNCTION__, 110);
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
    unsigned char bRet = 1;

    if (pAllocCfg == NULL)
    {
        PNL_ERR("[PNLCTX] %40s %d, CtxConfig is Empty\n", __FUNCTION__, 158);
        return 0;
    }
    else
    {
        *pCtx = NULL;

        for (i = 0; i < HAL_PNL_CTX_INST_MAX; i++)
        {
            if (gstPnlCtxTbl[i].bUsed == 1 && gstPnlCtxTbl[i].s16CtxId == pAllocCfg->s16CtxId)
            {
                *pCtx = &gstPnlCtxTbl[i];
                PNL_DBG(PNL_DBG_LEVEL_CTX, "[PNLCTX] %40s %d, Ctx Allocated, Id=%d\n", __FUNCTION__, 170,
                        gstPnlCtxTbl[i].s16CtxId);
                break;
            }
        }
    }

    if (*pCtx == NULL)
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
    unsigned char bRet = 1;

    if (pAllocCfg == NULL)
    {
        PNL_ERR("[PNLCTX] %40s %d, CtxConfig is Empty\n", __FUNCTION__, 196);
        return 0;
    }
    else if (gbPnlCtxInit == 0)
    {
        *pCtx = NULL;
    }
    else
    {
        *pCtx = NULL;

        for (i = 0; i < HAL_PNL_CTX_INST_MAX; i++)
        {
            if (gstPnlCtxTbl[i].bUsed == 0)
            {
                gstPnlCtxTbl[i].bUsed = 1;
                gstPnlCtxTbl[i].s16CtxId = pAllocCfg->s16CtxId;
                memset(gstPnlCtxTbl[i].pstHalCtx, 0, sizeof(DrvPnlCtxHalContain_t));
                memset(gstPnlCtxTbl[i].pstHwCtx, 0, sizeof(DrvPnlCtxHwContain_t));

                memset(gstPnlCtxTbl[i].pstHalUnfdCtx, 0, sizeof(DrvPnlUnifiedParamConfig_t));

                *pCtx = &gstPnlCtxTbl[i];
                PNL_DBG(PNL_DBG_LEVEL_CTX, "[PNLCTX] %40s %d, Ctx Allocated, Id=%d\n", __FUNCTION__, 215,
                        gstPnlCtxTbl[i].s16CtxId);
                break;
            }
        }
    }

    if (*pCtx == NULL)
    {
        bRet = 0;
    }
    else
    {
        bRet = 1;
    }

    return bRet;
}

unsigned char DrvPnlCtxFree(DrvPnlCtxConfig_t *pCtx)
{
    unsigned char bRet = 1;

    if (pCtx == NULL)
    {
        bRet = 0;
        PNL_ERR("[PNLCTX] %40s %d, CtxConfig is Empty\n", __FUNCTION__, 241);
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
