#include <linux/string.h>
#include "../../../hal/pub/hal_pnl_st.h"
#include "../inc/drv_pnl_ctx.h"
#include "../../../hal/pub/pnl_debug.h"
#include "../inc/drv_pnl_os.h"
#include "cam_os_wrapper.h"
#define _DRV_PNL_CTX_C_

#define HAL_PNL_CTX_INST_MAX 2

unsigned char DrvPnlCtxInit(void);
unsigned char DrvPnlCtxDeInit(void);
unsigned char DrvPnlCtxIsAllFree(void);
unsigned char DrvPnlCtxGet(DrvPnlCtxAllocConfig_t *pAllocCfg, DrvPnlCtxConfig_t **pCtx);
unsigned char DrvPnlCtxAllocate(DrvPnlCtxAllocConfig_t *pAllocCfg, DrvPnlCtxConfig_t **pCtx);
unsigned char DrvPnlCtxFree(DrvPnlCtxConfig_t *pCtx);

DrvPnlCtxConfig_t gstPnlCtxTbl[2];
unsigned char gbPnlCtxInit;

unsigned char DrvPnlCtxInit(void)
{
    DrvPnlCtxHalContain_t *pDVar1;
    u8 *puVar2;
    DrvPnlCtxHwContain_t *pDVar3;
    DrvPnlUnifiedParamConfig_t *pDVar4;
    u32 uVar5;
    DrvPnlCtxConfig_t *pDVar6;
    int iVar8;

    if (gbPnlCtxInit == 0)
    {
        pDVar6 = gstPnlCtxTbl;
        gbPnlCtxInit = 1;
        iVar8 = 0;
        while ( true )
        {
            pDVar6->bUsed = 0;
            pDVar6->s16CtxId = -1;
            pDVar1 = DrvPnlOsMemAlloc(300);
            pDVar6->pstHalCtx = pDVar1;
            if (pDVar1 == NULL)
                break;
            pDVar3 = DrvPnlOsMemAlloc(0x48);
            pDVar6->pstHwCtx = pDVar3;
            if (pDVar3 == NULL)
            {
                DrvPnlOsMemRelease(gstPnlCtxTbl[iVar8].pstHalCtx);
                uVar5 = 0x54;
                puVar2 = "\x1b[1;31m[PNLCTX] %s %d, Allocate Hal Ctx Fail\n\x1b[m";
                CamOsPrintf(puVar2,__FUNCTION__,uVar5);
                return 0;
            }
            pDVar4 = DrvPnlOsMemAlloc(0xa0);
            pDVar6->pstHalUnfdCtx = pDVar4;
            if (pDVar4 == NULL)
            {
                DrvPnlOsMemRelease(NULL);
                uVar5 = 0x5f;
                puVar2 = "\x1b[1;31m[PNLCTX] %s %d, Allocate Hal New Unified Ctx Fail\n\x1b[m";
                CamOsPrintf(puVar2,__FUNCTION__,uVar5);
                return 0;
            }
            pDVar6 = pDVar6 + 1;
            if (iVar8 != 0)
                return 1;
            iVar8 = 1;
        }
        uVar5 = 0x49;
        puVar2 = "\x1b[1;31m[PNLCTX] %s %d, Allocate Mhal Ctx Fail\n\x1b[m";
        CamOsPrintf(puVar2,__FUNCTION__,uVar5);
        return 0;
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
                    __FUNCTION__, 172, gstPnlCtxTbl[i].u16Id);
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
    DrvPnlCtxHalContain_t *p0;
    int iVar1;

    if (pAllocCfg == NULL)
    {
        CamOsPrintf("\x1b[1;31m[PNLCTX] %40s %d, CtxConfig is Empty\n\x1b[m",__FUNCTION__,0xc5);
    }
    else
    {
        *pCtx = NULL;
        iVar1 = 0;
        if (gstPnlCtxTbl[0].bUsed != 0)
        {
            if (gstPnlCtxTbl[1].bUsed != 0) goto LAB_0007890e;
            iVar1 = 1;
        }
        gstPnlCtxTbl[iVar1].bUsed = 1;
        p0 = gstPnlCtxTbl[iVar1].pstHalCtx;
        gstPnlCtxTbl[iVar1].s16CtxId = pAllocCfg->s16CtxId;
        __memzero(p0,300);
        __memzero(gstPnlCtxTbl[iVar1].pstHwCtx,0x48);
        __memzero(gstPnlCtxTbl[iVar1].pstHalUnfdCtx,0xa0);
        *pCtx = gstPnlCtxTbl + iVar1;
        if ((int)(_gu32PnlDbgLevel << 0x1c) < 0)
        {
            CamOsPrintf("[PNLCTX] %40s %d, Ctx Allocated, Id=%d\n",__FUNCTION__,0xd9, (u32)gstPnlCtxTbl[iVar1].u16Id);
        }
    }
LAB_0007890e:
    return *pCtx != NULL;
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
