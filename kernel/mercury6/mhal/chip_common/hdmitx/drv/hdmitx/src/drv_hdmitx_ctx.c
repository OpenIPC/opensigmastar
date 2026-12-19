#include "../../../hal/pub/hdmitx_debug.h"
#include "../../../hal/pub/hal_hdmitx_st.h"
#include "../inc/drv_hdmitx_ctx.h"
#include "cam_os_wrapper.h"
#include "../inc/drv_hdmitx_os.h"

#define HAL_HDMITX_CTX_INST_MAX 2

#define HDMITX_DBG_LEVEL_CTX 0x00040000

#define PRINT_NONE "\33[m"
#define PRINT_RED  "\33[1;31m"

#define HDMITX_MSG(dbglv, _fmt, _args...)     \
    do                                        \
        if (_gu32HdmitxDbgLevel & dbglv)      \
        {                                     \
            CamOsPrintf(_fmt, ##_args);       \
        }                                     \
    while (0)

#define HDMITX_ERR(_fmt, _args...)                          \
    do                                                      \
    {                                                       \
        CamOsPrintf(PRINT_RED _fmt PRINT_NONE, ##_args);    \
    } while (0)

DrvHdmitxCtxConfig_t gstHdmitxCtxTbl[HAL_HDMITX_CTX_INST_MAX];
bool                 gbHdmitxCtxInit = 0;

bool DrvHdmitxCtxInit(void)
{
    u16  i;
    bool bRet = 1;

    if (gbHdmitxCtxInit)
    {
        return 1;
    }

    gbHdmitxCtxInit = 1;

    for (i = 0; i < HAL_HDMITX_CTX_INST_MAX; i++)
    {
        gstHdmitxCtxTbl[i].bUsed    = 0;
        gstHdmitxCtxTbl[i].s32CtxId = -1;

        gstHdmitxCtxTbl[i].pstHalCtx = DrvHdmitxOsMemAlloc(sizeof(DrvHdmitxCtxHalContain_t));

        if (gstHdmitxCtxTbl[i].pstHalCtx == NULL)
        {
            bRet = 0;
            HDMITX_ERR("[HdmitxCTX] %s %d, Allocate Mhal Ctx Fail\n", __FUNCTION__, 72);
            break;
        }
        memset(gstHdmitxCtxTbl[i].pstHalCtx, 0, sizeof(DrvHdmitxCtxHalContain_t));
    }

    return bRet;
}

bool DrvHdmitxCtxDeInit(void)
{
    u16 i;

    if (gbHdmitxCtxInit == 0)
    {
        HDMITX_ERR("%s %d, Hdmitx Ctx not Inited\n", __FUNCTION__, 88);
        return 0;
    }

    for (i = 0; i < HAL_HDMITX_CTX_INST_MAX; i++)
    {
        gstHdmitxCtxTbl[i].bUsed    = 0;
        gstHdmitxCtxTbl[i].s32CtxId = -1;
        DrvHdmitxOsMemRelease(gstHdmitxCtxTbl[i].pstHalCtx);
        gstHdmitxCtxTbl[i].pstHalCtx = NULL;
    }
    gbHdmitxCtxInit = 0;

    return 1;
}

bool DrvHdmitxCtxIsAllFree(void)
{
    u16  i;
    bool bFree = 1;

    for (i = 0; i < HAL_HDMITX_CTX_INST_MAX; i++)
    {
        if (gstHdmitxCtxTbl[i].bUsed)
        {
            bFree = 0;
            break;
        }
    }
    return bFree;
}

bool DrvHdmitxCtxAllocate(DrvHdmitxCtxAllocConfig_t *pAllocCfg, DrvHdmitxCtxConfig_t **pCtx)
{
    u16  i    = 0;
    bool bRet = 1;

    if (pAllocCfg == NULL)
    {
        HDMITX_ERR("[HdmitxCTX] %40s %d, CtxConfig is Empty\n", __FUNCTION__, 128);
        *pCtx = NULL;
        bRet  = 0;
    }
    else
    {
        *pCtx = NULL;
        for (i = 0; i < HAL_HDMITX_CTX_INST_MAX; i++)
        {
            if (gstHdmitxCtxTbl[i].bUsed == 0)
            {
                gstHdmitxCtxTbl[i].bUsed    = 1;
                gstHdmitxCtxTbl[i].s32CtxId = pAllocCfg->s32CtxId;
                *pCtx                       = &gstHdmitxCtxTbl[i];
                break;
            }
        }
    }

    if (*pCtx == NULL)
    {
        bRet = 0;
        HDMITX_ERR("%s %d, Alloc Ctx Fail\n", __FUNCTION__, 150);
    }
    else
    {
        bRet = 1;
        HDMITX_MSG(HDMITX_DBG_LEVEL_CTX, "%s %d, Ctx Id:%d\n", __FUNCTION__, 155, i);
    }

    return bRet;
}

bool DrvHdmitxCtxGet(DrvHdmitxCtxAllocConfig_t *pAllocCfg, DrvHdmitxCtxConfig_t **pCtx)
{
    u16  i    = 0;
    bool bRet = 1;

    if (pAllocCfg == NULL)
    {
        HDMITX_ERR("[HdmitxCTX] %40s %d, CtxConfig is Empty\n", __FUNCTION__, 169);
        *pCtx = NULL;
        bRet  = 0;
    }
    else
    {
        *pCtx = NULL;
        for (i = 0; i < HAL_HDMITX_CTX_INST_MAX; i++)
        {
            if (gstHdmitxCtxTbl[i].bUsed == 1 && gstHdmitxCtxTbl[i].s32CtxId == pAllocCfg->s32CtxId)
            {
                *pCtx = &gstHdmitxCtxTbl[i];
                break;
            }
        }
    }

    if (*pCtx == NULL)
    {
        bRet = 0;
        HDMITX_ERR("%s %d, Get Ctx is NULL\n", __FUNCTION__, 189);
    }
    else
    {
        bRet = 1;
        HDMITX_MSG(HDMITX_DBG_LEVEL_CTX, "%s %d, Ctx Id:%d\n", __FUNCTION__, 194, i);
    }

    return bRet;
}

bool DrvHdmitxCtxFree(DrvHdmitxCtxConfig_t *pCtx)
{
    bool bRet = 1;

    if (pCtx == NULL)
    {
        bRet = 0;
        HDMITX_ERR("[HdmitxCTX] %40s %d, CtxConfig is Empty\n", __FUNCTION__, 209);
    }
    else
    {
        pCtx->bUsed    = 0;
        pCtx->s32CtxId = -1;
        memset(pCtx->pstHalCtx, 0, sizeof(DrvHdmitxCtxHalContain_t));
    }
    return bRet;
}
