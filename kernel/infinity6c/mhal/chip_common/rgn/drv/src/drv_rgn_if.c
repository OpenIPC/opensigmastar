#include <linux/kernel.h>
#include <linux/string.h>
#include "../../../../include/common/mhal_common.h"
#include "../../../../include/common/mhal_cmdq.h"
#include "../pub/mhal_rgn_datatype.h"
#include "../../hal/common/rgn_debug.h"
#include "../../hal/common/hal_rgn_st.h"
#include "../inc/drv_rgn_ctx.h"
#include "../inc/drv_rgn_if.h"
#include "../inc/drv_rgn_os.h"
#include "../../hal/common/hal_rgn_if.h"

#define DRV_RGN_CMDQ_BUF_SIZE     0x5000
#define DRV_RGN_COVER_WIN_CNT     4

inline u8 DrvRgnIfExecuteQuery(void *pCtx, HalRgnQueryConfig_t *pstQueryCfg);
u8 DrvRgnIfGopGetGwinNum(MhalRgnGopType_e enGopType, u32 u32GopId, u32 *pu32GwinNum);
u8 DrvRgnIfGopGetCmdqMode(MhalRgnGopType_e enGopType, u32 *pu32CmdqMode);
u8 DrvRgnIfGopGetGopId(MhalRgnGopType_e enGopType, u32 u32DevId, u32 *pu32GopId);
u8 DrvRgnIfGetCtxIdx(MhalRgnGopType_e enGopType, u32 u32DevId, u32 *pu32CtxId);

u32 g_u32RgnDbgLevel = 0;

inline u8 DrvRgnIfExecuteQuery(void *pCtx, HalRgnQueryConfig_t *pstQueryCfg)
{
    u8 bRet;

    bRet = HalRgnIfQuery(pCtx, pstQueryCfg);
    if (bRet)
    {
        if (pstQueryCfg->stOutCfg.enQueryRet == E_HAL_RGN_QUERY_RET_OK
            || pstQueryCfg->stOutCfg.enQueryRet == E_HAL_RGN_QUERY_RET_NONEED)
        {
            if (pstQueryCfg->stOutCfg.pSetFunc && pstQueryCfg->stOutCfg.enQueryRet == E_HAL_RGN_QUERY_RET_OK)
            {
                pstQueryCfg->stOutCfg.pSetFunc(pCtx, pstQueryCfg->stInCfg.pInCfg);
            }
            bRet = 1;
        }
        else
        {
            bRet = 0;
        }
    }
    return bRet;
}

u8 DrvRgnIfGopGetGwinNum(MhalRgnGopType_e enGopType, u32 u32GopId, u32 *pu32GwinNum)
{
    HalRgnQueryConfig_t   stQueryCfg;
    HalRgnGopInfoConfig_t stGopInfoCfg;
    u32                   u32GwinNum = 0;
    u8                    bRet;

    stGopInfoCfg.enInfoType       = E_HAL_RGN_GOP_INFO_TYPE_GWIN_NUM;
    stGopInfoCfg.enType           = enGopType;
    stGopInfoCfg.u32Id            = u32GopId;
    stGopInfoCfg.u16DataSize      = sizeof(u32);
    stGopInfoCfg.pData            = &u32GwinNum;
    stQueryCfg.stInCfg.enQueryType = E_HAL_RGN_QUERY_GOP_INFO;
    stQueryCfg.stInCfg.pInCfg      = &stGopInfoCfg;
    stQueryCfg.stInCfg.u32CfgSize  = sizeof(HalRgnGopInfoConfig_t);
    if (!DrvRgnIfExecuteQuery(NULL, &stQueryCfg))
    {
        *pu32GwinNum = 0;
        bRet  = 0;
    }
    else
    {
        *pu32GwinNum = u32GwinNum;
        bRet  = 1;
    }
    return bRet;
}

u8 DrvRgnIfGopGetCmdqMode(MhalRgnGopType_e enGopType, u32 *pu32CmdqMode)
{
    HalRgnQueryConfig_t   stQueryCfg;
    HalRgnGopInfoConfig_t stGopInfoCfg;
    u32                   u32CmdqMode = 0;
    u8                    bRet;

    stGopInfoCfg.enInfoType       = E_HAL_RGN_GOP_INFO_TYPE_CMDQ_MODE;
    stGopInfoCfg.enType           = enGopType;
    stGopInfoCfg.u32Id            = 0;
    stGopInfoCfg.u16DataSize      = sizeof(u32);
    stGopInfoCfg.pData            = &u32CmdqMode;
    stQueryCfg.stInCfg.enQueryType = E_HAL_RGN_QUERY_GOP_INFO;
    stQueryCfg.stInCfg.pInCfg      = &stGopInfoCfg;
    stQueryCfg.stInCfg.u32CfgSize  = sizeof(HalRgnGopInfoConfig_t);
    if (!DrvRgnIfExecuteQuery(NULL, &stQueryCfg))
    {
        *pu32CmdqMode = E_HAL_RGN_CMDQ_MD_MAX;
        bRet  = 0;
    }
    else
    {
        *pu32CmdqMode = u32CmdqMode;
        bRet  = 1;
    }
    return bRet;
}

u8 DrvRgnIfGopGetGopId(MhalRgnGopType_e enGopType, u32 u32DevId, u32 *pu32GopId)
{
    HalRgnQueryConfig_t   stQueryCfg;
    HalRgnGopInfoConfig_t stGopInfoCfg;
    u32                   u32GopId = 0;
    u8                    bRet;

    stGopInfoCfg.enInfoType       = E_HAL_RGN_GOP_INFO_TYPE_DEVID_TO_GOPID;
    stGopInfoCfg.enType           = enGopType;
    stGopInfoCfg.u32Id            = u32DevId;
    stGopInfoCfg.u16DataSize      = sizeof(u32);
    stGopInfoCfg.pData            = &u32GopId;
    stQueryCfg.stInCfg.enQueryType = E_HAL_RGN_QUERY_GOP_INFO;
    stQueryCfg.stInCfg.pInCfg      = &stGopInfoCfg;
    stQueryCfg.stInCfg.u32CfgSize  = sizeof(HalRgnGopInfoConfig_t);
    if (!DrvRgnIfExecuteQuery(NULL, &stQueryCfg))
    {
        *pu32GopId = 0;
        bRet  = 0;
    }
    else
    {
        *pu32GopId = u32GopId;
        bRet  = 1;
    }
    return bRet;
}

u8 DrvRgnIfGetCtxIdx(MhalRgnGopType_e enGopType, u32 u32DevId, u32 *pu32CtxId)
{
    HalRgnQueryConfig_t   stQueryCfg;
    HalRgnGopInfoConfig_t stGopInfoCfg;
    u32                   u32CtxIdx = 0;
    u8                    bRet;

    stGopInfoCfg.enInfoType       = E_HAL_RGN_GOP_INFO_TYPE_DEVID_TO_CTXIDX;
    stGopInfoCfg.enType           = enGopType;
    stGopInfoCfg.u32Id            = u32DevId;
    stGopInfoCfg.u16DataSize      = sizeof(u32);
    stGopInfoCfg.pData            = &u32CtxIdx;
    stQueryCfg.stInCfg.enQueryType = E_HAL_RGN_QUERY_GOP_INFO;
    stQueryCfg.stInCfg.pInCfg      = &stGopInfoCfg;
    stQueryCfg.stInCfg.u32CfgSize  = sizeof(HalRgnGopInfoConfig_t);
    if (!DrvRgnIfExecuteQuery(NULL, &stQueryCfg))
    {
        *pu32CtxId = 0;
        bRet  = 0;
    }
    else
    {
        *pu32CtxId = u32CtxIdx;
        bRet  = 1;
    }
    return bRet;
}

s32 DrvRgnIfGopCreate(MhalRgnGopType_e enType, u32 u32Id, void **pCtx)
{
    s32                        s32Ret            = 0;
    DrvRgnCtxAllocConfig_t     stAllocCfg;
    DrvRgnCtxConfig_t *        pstRgnCtxCfg      = NULL;
    DrvRgnCtxGopContain_t *    pstGopContainCfg  = NULL;
    DrvRgnCtxGopGwinContain_t *pstGwinContainCfg = NULL;
    void *                     pvCmdqBuf         = NULL;
    HalRgnQueryConfig_t        stQueryCfg;
    u32                        u32CtxIdx, u32GopId, u32GwinNum, u32CmdqMode;
    u32                        u32CmdqBufSize;
    u8                         bRet;

    DrvRgnCtxInit();
    HalRgnIfInit();
    bRet = DrvRgnIfGopGetGopId(enType, u32Id, &u32GopId);
    if (!bRet)
    {
        *pCtx = NULL;
        return -1;
    }
    bRet = DrvRgnIfGopGetGwinNum(enType, u32GopId, &u32GwinNum);
    if (!bRet)
    {
        *pCtx = NULL;
        return -1;
    }
    bRet = DrvRgnIfGetCtxIdx(enType, u32Id, &u32CtxIdx);
    if (!bRet)
    {
        *pCtx = NULL;
        return -1;
    }
    pstGwinContainCfg = DrvRgnOsMemAlloc(sizeof(DrvRgnCtxGopGwinContain_t) * u32GwinNum);
    bRet              = DrvRgnIfGopGetCmdqMode(enType, &u32CmdqMode);
    if (!bRet)
    {
        u32CmdqMode = E_HAL_RGN_CMDQ_MD_NORMAL;
    }
    u32CmdqBufSize = DRV_RGN_CMDQ_BUF_SIZE;
    pvCmdqBuf      = DrvRgnOsMemAlloc(u32CmdqBufSize);
    if (pstGwinContainCfg && pvCmdqBuf)
    {
        stAllocCfg.enType = E_DRV_RGN_CTX_TYPE_GOP;
        stAllocCfg.u32Idx = u32CtxIdx;
        if (DrvRgnCtxAllocate(&stAllocCfg, &pstRgnCtxCfg))
        {
            *pCtx                                  = pstRgnCtxCfg;
            pstGopContainCfg                       = pstRgnCtxCfg->pstCtxContainCfg;
            pstGopContainCfg->enType               = enType;
            pstGopContainCfg->pstGwinContain       = pstGwinContainCfg;
            pstGopContainCfg->s32GopId             = u32GopId;
            pstGopContainCfg->s32DevId             = u32Id;
            pstGopContainCfg->u8GwinNum            = u32GwinNum;
            pstRgnCtxCfg->stCmdqContain.pstCmdqInf = NULL;
            pstRgnCtxCfg->stCmdqContain.pvCmdqBuf  = pvCmdqBuf;
            pstRgnCtxCfg->stCmdqContain.enCmdqMode = u32CmdqMode;
            memset(pvCmdqBuf, 0, u32CmdqBufSize);
            memset(&stQueryCfg, 0, sizeof(stQueryCfg));
            stQueryCfg.stInCfg.enQueryType = E_HAL_RGN_QUERY_GOP_CREATE;
            if (!DrvRgnIfExecuteQuery(pstRgnCtxCfg, &stQueryCfg))
            {
                pstGopContainCfg->pstGwinContain = NULL;
                DrvRgnCtxFree(pstRgnCtxCfg);
                *pCtx  = NULL;
                s32Ret = -1;
            }
        }
        else
        {
            *pCtx  = NULL;
            s32Ret = -1;
        }
    }
    else
    {
        *pCtx  = NULL;
        s32Ret = -1;
    }
    if (s32Ret)
    {
        if (pstGwinContainCfg)
        {
            DrvRgnOsMemRelease(pstGwinContainCfg);
        }
        if (pvCmdqBuf)
        {
            DrvRgnOsMemRelease(pvCmdqBuf);
        }
    }
    return s32Ret;
}

s32 DrvRgnIfGopDestory(void *pCtx)
{
    s32                    s32Ret = 0;
    HalRgnQueryConfig_t    stQueryCfg;
    DrvRgnCtxConfig_t *    pstRgnCtxCfg = pCtx;
    DrvRgnCtxGopContain_t *pstGopContainCfg;

    memset(&stQueryCfg, 0, sizeof(stQueryCfg));
    stQueryCfg.stInCfg.enQueryType = E_HAL_RGN_QUERY_GOP_DESTORY;
    if (DrvRgnIfExecuteQuery(pCtx, &stQueryCfg) == 1)
    {
        pstGopContainCfg = pstRgnCtxCfg->pstCtxContainCfg;
        DrvRgnOsMemRelease(pstGopContainCfg->pstGwinContain);
        pstGopContainCfg->pstGwinContain = NULL;
        DrvRgnOsMemRelease(pstRgnCtxCfg->stCmdqContain.pvCmdqBuf);
        pstRgnCtxCfg->stCmdqContain.pvCmdqBuf = NULL;
        if (!DrvRgnCtxFree(pstRgnCtxCfg))
        {
            s32Ret = -1;
        }
    }
    else
    {
        s32Ret = -1;
    }
    return s32Ret;
}

s32 DrvRgnIfGopSetCmdq(void *pCtx, MhalRgnCmdqConfig_t *pstCmdqCfg)
{
    s32                 s32Ret = 0;
    HalRgnQueryConfig_t stQueryCfg;

    memset(&stQueryCfg, 0, sizeof(stQueryCfg));
    stQueryCfg.stInCfg.enQueryType = E_HAL_RGN_QUERY_GOP_CMDQ;
    stQueryCfg.stInCfg.pInCfg      = (void *)pstCmdqCfg;
    stQueryCfg.stInCfg.u32CfgSize  = sizeof(*pstCmdqCfg);
    if (!DrvRgnIfExecuteQuery(pCtx, &stQueryCfg))
    {
        s32Ret = -1;
    }
    return s32Ret;
}

s32 DrvRgnIfGopActive(void *pCtx)
{
    s32                 s32Ret = 0;
    HalRgnQueryConfig_t stQueryCfg;

    memset(&stQueryCfg, 0, sizeof(stQueryCfg));
    stQueryCfg.stInCfg.enQueryType = E_HAL_RGN_QUERY_GOP_ACTIVE;
    if (!DrvRgnIfExecuteQuery(pCtx, &stQueryCfg))
    {
        s32Ret = -1;
    }
    return s32Ret;
}

s32 DrvRgnIfGopDeActive(void *pCtx)
{
    s32                 s32Ret = 0;
    HalRgnQueryConfig_t stQueryCfg;

    memset(&stQueryCfg, 0, sizeof(stQueryCfg));
    stQueryCfg.stInCfg.enQueryType = E_HAL_RGN_QUERY_GOP_DEACTIVE;
    if (!DrvRgnIfExecuteQuery(pCtx, &stQueryCfg))
    {
        s32Ret = -1;
    }
    return s32Ret;
}

s32 DrvRgnIfGopSetBaseWindow(void *pCtx, MhalRgnGopStretchWinConfig_t *pstStretchWinCfg)
{
    s32                 s32Ret = 0;
    HalRgnQueryConfig_t stQueryCfg;

    memset(&stQueryCfg, 0, sizeof(stQueryCfg));
    stQueryCfg.stInCfg.enQueryType = E_HAL_RGN_QUERY_GOP_STRETCHWINDOW;
    stQueryCfg.stInCfg.pInCfg      = (void *)pstStretchWinCfg;
    stQueryCfg.stInCfg.u32CfgSize  = sizeof(*pstStretchWinCfg);
    if (!DrvRgnIfExecuteQuery(pCtx, &stQueryCfg))
    {
        s32Ret = -1;
    }
    return s32Ret;
}

s32 DrvRgnIfGopGwinSetPixelFormat(void *pCtx, MhalRgnGopGwinPixelFmtConfig_t *pstPixelFmtCfg)
{
    s32                 s32Ret = 0;
    HalRgnQueryConfig_t stQueryCfg;

    memset(&stQueryCfg, 0, sizeof(stQueryCfg));
    stQueryCfg.stInCfg.enQueryType = E_HAL_RGN_QUERY_GOP_GWIN_PIXELFORMAT;
    stQueryCfg.stInCfg.pInCfg      = (void *)pstPixelFmtCfg;
    stQueryCfg.stInCfg.u32CfgSize  = sizeof(*pstPixelFmtCfg);
    if (!DrvRgnIfExecuteQuery(pCtx, &stQueryCfg))
    {
        s32Ret = -1;
    }
    return s32Ret;
}

s32 DrvRgnIfGopGwinSetWindow(void *pCtx, MhalRgnGopGwinWinConfig_t *pstWinCfg)
{
    s32                 s32Ret = 0;
    HalRgnQueryConfig_t stQueryCfg;

    memset(&stQueryCfg, 0, sizeof(stQueryCfg));
    stQueryCfg.stInCfg.enQueryType = E_HAL_RGN_QUERY_GOP_GWIN_WINDOW;
    stQueryCfg.stInCfg.pInCfg      = (void *)pstWinCfg;
    stQueryCfg.stInCfg.u32CfgSize  = sizeof(*pstWinCfg);
    if (!DrvRgnIfExecuteQuery(pCtx, &stQueryCfg))
    {
        s32Ret = -1;
    }
    return s32Ret;
}

s32 DrvRgnIfGopGwinSetBuffer(void *pCtx, MhalRgnGopGwinBufferConfig_t *pstBufferCfg)
{
    s32                 s32Ret = 0;
    HalRgnQueryConfig_t stQueryCfg;

    memset(&stQueryCfg, 0, sizeof(stQueryCfg));
    stQueryCfg.stInCfg.enQueryType = E_HAL_RGN_QUERY_GOP_GWIN_BUFFER;
    stQueryCfg.stInCfg.pInCfg      = (void *)pstBufferCfg;
    stQueryCfg.stInCfg.u32CfgSize  = sizeof(*pstBufferCfg);
    if (!DrvRgnIfExecuteQuery(pCtx, &stQueryCfg))
    {
        s32Ret = -1;
    }
    return s32Ret;
}

s32 DrvRgnIfGopGwinSetOnOff(void *pCtx, MhalRgnGopGwinOnOffConfig_t *pstOnOffCfg)
{
    s32                 s32Ret = 0;
    HalRgnQueryConfig_t stQueryCfg;

    memset(&stQueryCfg, 0, sizeof(stQueryCfg));
    stQueryCfg.stInCfg.enQueryType = E_HAL_RGN_QUERY_GOP_GWIN_ONOFF;
    stQueryCfg.stInCfg.pInCfg      = (void *)pstOnOffCfg;
    stQueryCfg.stInCfg.u32CfgSize  = sizeof(*pstOnOffCfg);
    if (!DrvRgnIfExecuteQuery(pCtx, &stQueryCfg))
    {
        s32Ret = -1;
    }
    return s32Ret;
}

s32 DrvRgnIfGopSetColorKey(void *pCtx, MhalRgnGopColorKeyConfig_t *pstColorKeyCfg)
{
    s32                 s32Ret = 0;
    HalRgnQueryConfig_t stQueryCfg;

    memset(&stQueryCfg, 0, sizeof(stQueryCfg));
    stQueryCfg.stInCfg.enQueryType = E_HAL_RGN_QUERY_GOP_COLORKEY;
    stQueryCfg.stInCfg.pInCfg      = (void *)pstColorKeyCfg;
    stQueryCfg.stInCfg.u32CfgSize  = sizeof(*pstColorKeyCfg);
    if (!DrvRgnIfExecuteQuery(pCtx, &stQueryCfg))
    {
        s32Ret = -1;
    }
    return s32Ret;
}

s32 DrvRgnIfGopGwinSetAlphaType(void *pCtx, MhalRgnGopGwinAlphaConfig_t *pstAlphaCfg)
{
    s32                 s32Ret = 0;
    HalRgnQueryConfig_t stQueryCfg;

    memset(&stQueryCfg, 0, sizeof(stQueryCfg));
    stQueryCfg.stInCfg.enQueryType = E_HAL_RGN_QUERY_GOP_GWIN_ALPHA;
    stQueryCfg.stInCfg.pInCfg      = (void *)pstAlphaCfg;
    stQueryCfg.stInCfg.u32CfgSize  = sizeof(*pstAlphaCfg);
    if (!DrvRgnIfExecuteQuery(pCtx, &stQueryCfg))
    {
        s32Ret = -1;
    }
    return s32Ret;
}

s32 DrvRgnIfGopSetArgb1555AlphaVal(void *pCtx, MhalRgnGopGwinArgb1555AlphaConfig_t *pstAlphaCfg)
{
    s32                 s32Ret = 0;
    HalRgnQueryConfig_t stQueryCfg;

    memset(&stQueryCfg, 0, sizeof(stQueryCfg));
    stQueryCfg.stInCfg.enQueryType = E_HAL_RGN_QUERY_GOP_GWIN_ARGB1555_ALPHA;
    stQueryCfg.stInCfg.pInCfg      = (void *)pstAlphaCfg;
    stQueryCfg.stInCfg.u32CfgSize  = sizeof(*pstAlphaCfg);
    if (!DrvRgnIfExecuteQuery(pCtx, &stQueryCfg))
    {
        s32Ret = -1;
    }
    return s32Ret;
}

s32 DrvRgnIfGopProcess(void *pCtx)
{
    s32                 s32Ret = 0;
    HalRgnQueryConfig_t stQueryCfg;

    memset(&stQueryCfg, 0, sizeof(stQueryCfg));
    stQueryCfg.stInCfg.enQueryType = E_HAL_RGN_QUERY_GOP_PROCESS;
    if (!DrvRgnIfExecuteQuery(pCtx, &stQueryCfg))
    {
        s32Ret = -1;
    }
    return s32Ret;
}

s32 DrvRgnIfGopSetEncMode(void *pCtx, MhalRgnGopEncFormatConfig_t *pstEncFmtCfg)
{
    s32                 s32Ret = 0;
    HalRgnQueryConfig_t stQueryCfg;

    memset(&stQueryCfg, 0, sizeof(stQueryCfg));
    stQueryCfg.stInCfg.enQueryType = E_HAL_RGN_QUERY_GOP_ENC_MODE;
    stQueryCfg.stInCfg.pInCfg      = (void *)pstEncFmtCfg;
    stQueryCfg.stInCfg.u32CfgSize  = sizeof(*pstEncFmtCfg);
    if (!DrvRgnIfExecuteQuery(pCtx, &stQueryCfg))
    {
        s32Ret = -1;
    }
    return s32Ret;
}

s32 DrvRgnIfGopSetPaletteTbl(void *pCtx, MhalRgnGopPaletteTblConfig_t *pstPaletteTblCfg)
{
    s32                 s32Ret = 0;
    HalRgnQueryConfig_t stQueryCfg;

    memset(&stQueryCfg, 0, sizeof(stQueryCfg));
    stQueryCfg.stInCfg.enQueryType = E_HAL_RGN_QUERY_GOP_PALETTE_TBL;
    stQueryCfg.stInCfg.pInCfg      = (void *)pstPaletteTblCfg;
    stQueryCfg.stInCfg.u32CfgSize  = sizeof(*pstPaletteTblCfg);
    if (!DrvRgnIfExecuteQuery(pCtx, &stQueryCfg))
    {
        s32Ret = -1;
    }
    return s32Ret;
}

s32 DrvRgnIfGetChipCapability(MhalRgnChipCapConfig_t *pstChipCapCfg)
{
    s32                     s32Ret = 0;
    HalRgnQueryConfig_t     stQueryCfg;
    HalRgnGopInfoConfig_t   stGopInfoCfg;
    HalRgnCoverInfoConfig_t stCoverInfoCfg;
    DrvRgnCtxConfig_t       stFakeCtxCfg;
    u32                     u32Data       = 0;
    u8                      bParamCorrect = 1;

    HalRgnIfInit();
    if (pstChipCapCfg->eCapType == E_MHAL_RGN_CHIP_COVER_HW_WIN_CNT)
    {
        if (pstChipCapCfg->eGopType == E_MHAL_RGN_GOP_TYPE_SCL)
        {
            stCoverInfoCfg.enInfoType      = E_HAL_RGN_COVER_INFO_TYPE_HW_WIN_COUNT;
            stCoverInfoCfg.u32Id           = 0;
            stCoverInfoCfg.u16DataSize     = sizeof(u32);
            stCoverInfoCfg.pData           = &u32Data;
            stQueryCfg.stInCfg.enQueryType = E_HAL_RGN_QUERY_COVER_INFO;
            stQueryCfg.stInCfg.pInCfg      = &stCoverInfoCfg;
            stQueryCfg.stInCfg.u32CfgSize  = sizeof(HalRgnCoverInfoConfig_t);
        }
        else
        {
            bParamCorrect = 0;
        }
    }
    else
    {
        stQueryCfg.stInCfg.enQueryType = E_HAL_RGN_QUERY_GOP_INFO;
        stQueryCfg.stInCfg.pInCfg      = &stGopInfoCfg;
        stQueryCfg.stInCfg.u32CfgSize  = sizeof(HalRgnGopInfoConfig_t);
        memset(&stGopInfoCfg, 0, sizeof(stGopInfoCfg));
        stGopInfoCfg.enType      = pstChipCapCfg->eGopType;
        stGopInfoCfg.u16DataSize = sizeof(u32);
        stGopInfoCfg.pData       = &u32Data;
        if (pstChipCapCfg->eCapType == E_MHAL_RGN_CHIP_GOP_FMT_SUPPORT)
        {
            stGopInfoCfg.enInfoType = E_HAL_RGN_GOP_INFO_TYPE_GWIN_FMT_SUPPORT;
            u32Data                 = pstChipCapCfg->u32InData;
        }
        else if (pstChipCapCfg->eCapType == E_MHAL_RGN_CHIP_GOP_OVERLAP_SUPPORT)
        {
            stGopInfoCfg.enInfoType = E_HAL_RGN_GOP_INFO_TYPE_GWIN_OVERLAY_SUPPORT;
        }
        else if (pstChipCapCfg->eCapType == E_MHAL_RGN_CHIP_GOP_XPOS_OVERLAP_SUPPORT)
        {
            stGopInfoCfg.enInfoType = E_HAL_RGN_GOP_INFO_TYPE_XPOS_OVERLAP_SUPPORT;
        }
        else if (pstChipCapCfg->eCapType == E_MHAL_RGN_CHIP_GOP_WIDTH_ALIGNMENT)
        {
            stGopInfoCfg.enInfoType = E_HAL_RGN_GOP_INFO_TYPE_WIDTH_ALIGNMENT;
            u32Data                 = pstChipCapCfg->u32InData;
        }
        else if (pstChipCapCfg->eCapType == E_MHAL_RGN_CHIP_GOP_XPOS_ALIGNMENT)
        {
            stGopInfoCfg.enInfoType = E_HAL_RGN_GOP_INFO_TYPE_XPOS_ALIGNMENT;
            u32Data                 = pstChipCapCfg->u32InData;
        }
        else if (pstChipCapCfg->eCapType == E_MHAL_RGN_CHIP_GOP_PITCH_ALIGNMENT)
        {
            stGopInfoCfg.enInfoType = E_HAL_RGN_GOP_INFO_TYPE_PITCH_ALIGNMENT;
        }
        else if (pstChipCapCfg->eCapType == E_MHAL_RGN_CHIP_GOP_HW_GWIN_CNT)
        {
            stGopInfoCfg.enInfoType = E_HAL_RGN_GOP_INFO_TYPE_GWIN_NUM;
        }
        else if (pstChipCapCfg->eCapType == E_MHAL_RGN_CHIP_GOP_COLORKEY_SUPPORT)
        {
            stGopInfoCfg.enInfoType = E_HAL_RGN_GOP_INFO_TYPE_COLORKEY_SUPPORT;
        }
        else if (pstChipCapCfg->eCapType == E_MHAL_RGN_CHIP_GOP_HW_COUNT)
        {
            stGopInfoCfg.enInfoType = E_HAL_RGN_GOP_INFO_TYPE_HW_COUNT;
        }
        else
        {
            bParamCorrect = 0;
        }
    }
    if (bParamCorrect)
    {
        if (DrvRgnIfExecuteQuery(&stFakeCtxCfg, &stQueryCfg))
        {
            pstChipCapCfg->u32OutData = u32Data;
        }
        else
        {
            s32Ret = -1;
        }
    }
    return s32Ret;
}

s32 DrvRgnIfCoverCreate(u32 u32CoverId, void **ppCtx)
{
    s32                         s32Ret                = 0;
    DrvRgnCtxCoverWinContain_t *pstCoerWinContainCfg  = NULL;
    DrvRgnCtxCoverContain_t *   pstCoverContainCfg    = NULL;
    void *                      pvCmdqBuf             = NULL;
    DrvRgnCtxConfig_t *         pstRgnCtxCfg          = NULL;
    DrvRgnCtxAllocConfig_t      stAllocCfg;
    HalRgnQueryConfig_t         stQueryCfg;

    DrvRgnCtxInit();
    HalRgnIfInit();
    pstCoerWinContainCfg = DrvRgnOsMemAlloc(sizeof(DrvRgnCtxCoverWinContain_t) * DRV_RGN_COVER_WIN_CNT);
    pvCmdqBuf            = DrvRgnOsMemAlloc(DRV_RGN_CMDQ_BUF_SIZE);
    if (pstCoerWinContainCfg && pvCmdqBuf)
    {
        stAllocCfg.enType = E_DRV_RGN_CTX_TYPE_COVER;
        stAllocCfg.u32Idx = u32CoverId;
        if (DrvRgnCtxAllocate(&stAllocCfg, &pstRgnCtxCfg))
        {
            *ppCtx                                 = pstRgnCtxCfg;
            pstCoverContainCfg                     = pstRgnCtxCfg->pstCtxContainCfg;
            pstCoverContainCfg->s32CoverId         = u32CoverId;
            pstCoverContainCfg->u8WinNum           = DRV_RGN_COVER_WIN_CNT;
            pstCoverContainCfg->pstWinContain      = pstCoerWinContainCfg;
            pstRgnCtxCfg->stCmdqContain.pstCmdqInf = NULL;
            pstRgnCtxCfg->stCmdqContain.pvCmdqBuf  = pvCmdqBuf;
            pstRgnCtxCfg->stCmdqContain.enCmdqMode = E_HAL_RGN_CMDQ_MD_NORMAL;
            memset(pvCmdqBuf, 0, DRV_RGN_CMDQ_BUF_SIZE);
            memset(&stQueryCfg, 0, sizeof(stQueryCfg));
            stQueryCfg.stInCfg.enQueryType = E_HAL_RGN_QUERY_COVER_INIT;
            if (!DrvRgnIfExecuteQuery(pstRgnCtxCfg, &stQueryCfg))
            {
                pstCoverContainCfg->pstWinContain = NULL;
                DrvRgnCtxFree(pstRgnCtxCfg);
                *ppCtx = NULL;
                s32Ret = -1;
            }
        }
        else
        {
            *ppCtx = NULL;
            s32Ret = -1;
        }
    }
    else
    {
        *ppCtx = NULL;
        s32Ret = -1;
    }
    if (s32Ret)
    {
        if (pstCoerWinContainCfg)
        {
            DrvRgnOsMemRelease(pstCoerWinContainCfg);
        }
        if (pvCmdqBuf)
        {
            DrvRgnOsMemRelease(pvCmdqBuf);
        }
    }
    return s32Ret;
}

s32 DrvRgnIfCoverDestory(void *pCtx)
{
    s32                      s32Ret = 0;
    HalRgnQueryConfig_t      stQueryCfg;
    DrvRgnCtxConfig_t *      pstRgnCtxCfg = pCtx;
    DrvRgnCtxCoverContain_t *pstCoverContainCfg;

    memset(&stQueryCfg, 0, sizeof(stQueryCfg));
    stQueryCfg.stInCfg.enQueryType = E_HAL_RGN_QUERY_COVER_DEINIT;
    if (DrvRgnIfExecuteQuery(pCtx, &stQueryCfg))
    {
        pstCoverContainCfg = pstRgnCtxCfg->pstCtxContainCfg;
        DrvRgnOsMemRelease(pstCoverContainCfg->pstWinContain);
        DrvRgnOsMemRelease(pstRgnCtxCfg->stCmdqContain.pvCmdqBuf);
        if (!DrvRgnCtxFree(pstRgnCtxCfg))
        {
            s32Ret = -1;
        }
    }
    else
    {
        s32Ret = -1;
    }
    return s32Ret;
}

s32 DrvRgnIfCoverSetCmdq(void *pCtx, MhalRgnCmdqConfig_t *pstCmdqCfg)
{
    s32                 s32Ret = 0;
    HalRgnQueryConfig_t stQueryCfg;

    memset(&stQueryCfg, 0, sizeof(stQueryCfg));
    stQueryCfg.stInCfg.enQueryType = E_HAL_RGN_QUERY_COVER_CMDQ;
    stQueryCfg.stInCfg.pInCfg      = (void *)pstCmdqCfg;
    stQueryCfg.stInCfg.u32CfgSize  = sizeof(*pstCmdqCfg);
    if (!DrvRgnIfExecuteQuery(pCtx, &stQueryCfg))
    {
        s32Ret = -1;
    }
    return s32Ret;
}

s32 DrvRgnIfCoverSetColor(void *pCtx, MhalRgnCoverColorConfig_t *ptColorCfg)
{
    s32                 s32Ret = 0;
    HalRgnQueryConfig_t stQueryCfg;

    memset(&stQueryCfg, 0, sizeof(stQueryCfg));
    stQueryCfg.stInCfg.enQueryType = E_HAL_RGN_QUERY_COVER_COLOR;
    stQueryCfg.stInCfg.pInCfg      = (void *)ptColorCfg;
    stQueryCfg.stInCfg.u32CfgSize  = sizeof(*ptColorCfg);
    if (!DrvRgnIfExecuteQuery(pCtx, &stQueryCfg))
    {
        s32Ret = -1;
    }
    return s32Ret;
}

s32 DrvRgnIfCoverSetWindow(void *pCtx, MhalRgnCoverWindowConfig_t *pstWinCfg)
{
    s32                 s32Ret = 0;
    HalRgnQueryConfig_t stQueryCfg;

    memset(&stQueryCfg, 0, sizeof(stQueryCfg));
    stQueryCfg.stInCfg.enQueryType = E_HAL_RGN_QUERY_COVER_WINDOW;
    stQueryCfg.stInCfg.pInCfg      = (void *)pstWinCfg;
    stQueryCfg.stInCfg.u32CfgSize  = sizeof(*pstWinCfg);
    if (!DrvRgnIfExecuteQuery(pCtx, &stQueryCfg))
    {
        s32Ret = -1;
    }
    return s32Ret;
}

s32 DrvRgnIfCoverSetOnOff(void *pCtx, MhalRgnCoverOnOffConfig_t *pstOnOffCfg)
{
    s32                 s32Ret = 0;
    HalRgnQueryConfig_t stQueryCfg;

    memset(&stQueryCfg, 0, sizeof(stQueryCfg));
    stQueryCfg.stInCfg.enQueryType = E_HAL_RGN_QUERY_COVER_ONOFF;
    stQueryCfg.stInCfg.pInCfg      = (void *)pstOnOffCfg;
    stQueryCfg.stInCfg.u32CfgSize  = sizeof(*pstOnOffCfg);
    if (!DrvRgnIfExecuteQuery(pCtx, &stQueryCfg))
    {
        s32Ret = -1;
    }
    return s32Ret;
}

s32 DrvRgnIfCoverProcess(void *pCtx)
{
    s32                 s32Ret = 0;
    HalRgnQueryConfig_t stQueryCfg;

    memset(&stQueryCfg, 0, sizeof(stQueryCfg));
    stQueryCfg.stInCfg.enQueryType = E_HAL_RGN_QUERY_COVER_PROCESS;
    if (!DrvRgnIfExecuteQuery(pCtx, &stQueryCfg))
    {
        s32Ret = -1;
    }
    return s32Ret;
}
