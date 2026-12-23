#include <linux/string.h>
#include "../../../../include/common/mhal_common.h"
#include "../../../../include/common/mhal_cmdq.h"
#include "../pub/mhal_rgn_datatype.h"
#include "../../hal/common/rgn_debug.h"
#include "../../hal/common/hal_rgn_st.h"
#include "../inc/drv_rgn_ctx.h"
#include "../inc/drv_rgn_os.h"

#define DRV_RGN_CTX_MAX_CNT       1
#define DRV_RGN_CTX_MAX_GOP_CNT   7
#define DRV_RGN_CTX_MAX_COVER_CNT 4

DrvRgnCtxGopConfig_t   g_tRgnGopCtxTbl[DRV_RGN_CTX_MAX_CNT];
DrvRgnCtxCoverConfig_t g_tRgnCoverCtxTbl[DRV_RGN_CTX_MAX_CNT];

u8 g_bRgnCtxInit = 0;

void DrvRgnCtxInitGopCtx(u32 u32CtxId)
{
    u8 j;

    for (j = 0; j < DRV_RGN_CTX_MAX_GOP_CNT; j++)
    {
        g_tRgnGopCtxTbl[u32CtxId].astContain[j].enType   = E_MHAL_RGN_GOP_TYPE_MAX;
        g_tRgnGopCtxTbl[u32CtxId].astContain[j].u32CtxId = u32CtxId;
        g_tRgnGopCtxTbl[u32CtxId].astContain[j].s32GopId = -1;
        g_tRgnGopCtxTbl[u32CtxId].astContain[j].s32DevId = -1;
    }
}

void DrvRgnCtxInitCoverCtx(u32 u32CtxId)
{
    u8 j;

    for (j = 0; j < DRV_RGN_CTX_MAX_COVER_CNT; j++)
    {
        g_tRgnCoverCtxTbl[u32CtxId].astContain[j].u32CtxId   = u32CtxId;
        g_tRgnCoverCtxTbl[u32CtxId].astContain[j].s32CoverId = -1;
    }
}

u8 DrvRgnCtxAllocGopCtx(u32 u32Id, DrvRgnCtxConfig_t **ppstCtx)
{
    u8                     i             = 0;
    u8                     bRet          = 0;
    DrvRgnCtxGopContain_t *pstGopContain = NULL;
    DrvRgnCtxConfig_t *    pstRgnCtxCfg  = NULL;

    if (g_tRgnGopCtxTbl[i].abUsed[u32Id] == 0)
    {
        g_tRgnGopCtxTbl[i].abUsed[u32Id] = 1;
        pstGopContain                    = &g_tRgnGopCtxTbl[i].astContain[u32Id];
        pstRgnCtxCfg                     = DrvRgnOsMemAlloc(sizeof(DrvRgnCtxConfig_t));
        if (pstRgnCtxCfg)
        {
            pstRgnCtxCfg->enType           = E_DRV_RGN_CTX_TYPE_GOP;
            pstRgnCtxCfg->u32Idx           = u32Id;
            pstRgnCtxCfg->pstCtxContainCfg = pstGopContain;
            *ppstCtx                       = pstRgnCtxCfg;
            bRet                           = 1;
        }
        else
        {
            g_tRgnGopCtxTbl[i].abUsed[u32Id] = 0;
        }
    }
    if (!bRet)
    {
        *ppstCtx = NULL;
    }
    return bRet;
}

u8 DrvRgnCtxAllocCoverCtx(u32 u32Id, DrvRgnCtxConfig_t **ppstCtx)
{
    u8                       i               = 0;
    u8                       bRet            = 0;
    DrvRgnCtxCoverContain_t *pstCoverContain = NULL;
    DrvRgnCtxConfig_t *      pstRgnCtxCfg    = NULL;

    if (g_tRgnCoverCtxTbl[i].abUsed[u32Id] == 0)
    {
        g_tRgnCoverCtxTbl[i].abUsed[u32Id] = 1;
        pstCoverContain                    = &g_tRgnCoverCtxTbl[i].astContain[u32Id];
        pstRgnCtxCfg                       = DrvRgnOsMemAlloc(sizeof(DrvRgnCtxConfig_t));
        if (pstRgnCtxCfg)
        {
            pstRgnCtxCfg->enType           = E_DRV_RGN_CTX_TYPE_COVER;
            pstRgnCtxCfg->u32Idx           = u32Id;
            pstRgnCtxCfg->pstCtxContainCfg = pstCoverContain;
            *ppstCtx                       = pstRgnCtxCfg;
            bRet                           = 1;
        }
        else
        {
            g_tRgnCoverCtxTbl[i].abUsed[u32Id] = 0;
        }
    }
    if (!bRet)
    {
        *ppstCtx = NULL;
    }
    return bRet;
}

u8 DrvRgnGopCtxIsAllFree(u32 u32CtxId)
{
    u8 i;
    u8 bRet = 1;

    for (i = 0; i < DRV_RGN_CTX_MAX_GOP_CNT; i++)
    {
        if (g_tRgnGopCtxTbl[u32CtxId].abUsed[i])
        {
            bRet = 0;
            break;
        }
    }
    return bRet;
}

u8 DrvRgnCoverCtxIsAllFree(u32 u32CtxId)
{
    u8 i;
    u8 bRet = 1;

    for (i = 0; i < DRV_RGN_CTX_MAX_COVER_CNT; i++)
    {
        if (g_tRgnCoverCtxTbl[u32CtxId].abUsed[i])
        {
            bRet = 0;
            break;
        }
    }
    return bRet;
}

u8 DrvRgnCtxFreeGopCtx(DrvRgnCtxConfig_t *pstRgnCtxCfg)
{
    u8                     bRet          = 0;
    DrvRgnCtxGopContain_t *pstGopContain = pstRgnCtxCfg->pstCtxContainCfg;

    if (g_tRgnGopCtxTbl[pstGopContain->u32CtxId].abUsed[pstRgnCtxCfg->u32Idx])
    {
        g_tRgnGopCtxTbl[pstGopContain->u32CtxId].abUsed[pstRgnCtxCfg->u32Idx] = 0;
        if (DrvRgnGopCtxIsAllFree(pstGopContain->u32CtxId))
        {
            DrvRgnCtxInitGopCtx(pstGopContain->u32CtxId);
        }
        DrvRgnOsMemRelease(pstRgnCtxCfg);
        bRet = 1;
    }
    return bRet;
}

u8 DrvRgnCtxFreeCoverCtx(DrvRgnCtxConfig_t *pstRgnCtxCfg)
{
    u8                       bRet            = 0;
    DrvRgnCtxCoverContain_t *pstCoverContain = pstRgnCtxCfg->pstCtxContainCfg;

    if (g_tRgnCoverCtxTbl[pstCoverContain->u32CtxId].abUsed[pstRgnCtxCfg->u32Idx])
    {
        g_tRgnCoverCtxTbl[pstCoverContain->u32CtxId].abUsed[pstRgnCtxCfg->u32Idx] = 0;
        if (DrvRgnCoverCtxIsAllFree(pstCoverContain->u32CtxId))
        {
            DrvRgnCtxInitCoverCtx(pstCoverContain->u32CtxId);
        }
        DrvRgnOsMemRelease(pstRgnCtxCfg);
        bRet = 1;
    }
    return bRet;
}

u8 DrvRgnCtxInit(void)
{
    u8 bRet = 1;
    u8 i;

    if (g_bRgnCtxInit == 0)
    {
        memset(g_tRgnGopCtxTbl, 0, sizeof(g_tRgnGopCtxTbl));
        memset(g_tRgnCoverCtxTbl, 0, sizeof(g_tRgnCoverCtxTbl));
        for (i = 0; i < DRV_RGN_CTX_MAX_CNT; i++)
        {
            DrvRgnCtxInitGopCtx(i);
            DrvRgnCtxInitCoverCtx(i);
        }
        g_bRgnCtxInit = 1;
    }
    return bRet;
}

u8 DrvRgnCtxDeInit(void)
{
    u8 bRet = 0;
    u8 i;

    if (g_bRgnCtxInit)
    {
        for (i = 0; i < DRV_RGN_CTX_MAX_CNT; i++)
        {
            DrvRgnCtxInitGopCtx(i);
            DrvRgnCtxInitCoverCtx(i);
        }
        g_bRgnCtxInit = 0;
        bRet          = 1;
    }
    return bRet;
}

u8 DrvRgnCtxAllocate(DrvRgnCtxAllocConfig_t *ptAllocCfg, DrvRgnCtxConfig_t **ppstRgnCtxCfg)
{
    u8 bRet = 0;

    if (ptAllocCfg->enType == E_DRV_RGN_CTX_TYPE_GOP)
    {
        bRet = DrvRgnCtxAllocGopCtx(ptAllocCfg->u32Idx, ppstRgnCtxCfg);
    }
    else if (ptAllocCfg->enType == E_DRV_RGN_CTX_TYPE_COVER)
    {
        bRet = DrvRgnCtxAllocCoverCtx(ptAllocCfg->u32Idx, ppstRgnCtxCfg);
    }
    return bRet;
}

u8 DrvRgnCtxFree(DrvRgnCtxConfig_t *pstRgnCtxCfg)
{
    u8 bRet = 0;

    if (pstRgnCtxCfg->enType == E_DRV_RGN_CTX_TYPE_GOP)
    {
        bRet = DrvRgnCtxFreeGopCtx(pstRgnCtxCfg);
    }
    else if (pstRgnCtxCfg->enType == E_DRV_RGN_CTX_TYPE_COVER)
    {
        bRet = DrvRgnCtxFreeCoverCtx(pstRgnCtxCfg);
    }
    return bRet;
}
