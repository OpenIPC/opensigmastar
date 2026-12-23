#include <linux/kernel.h>
#include <linux/string.h>
#include "../../../../../include/common/mhal_common.h"
#include "../../../../../include/common/mhal_cmdq.h"
#include "../../../drv/pub/mhal_rgn_datatype.h"
#include "../../common/rgn_debug.h"
#include "../../common/hal_rgn_st.h"
#include "../../common/hal_rgn_if.h"
#include "../../../drv/inc/drv_rgn_ctx.h"
#include "../inc/hal_rgn_util.h"
#include "../inc/hal_rgn_cover.h"
#include "../../../drv/inc/drv_rgn_os.h"
#include "../inc/hal_rgn_gop.h"

#define HAL_RGN_GWIN_MAX_CNT      8
#define HAL_RGN_COVER_MAX_CNT     4
#define HAL_RGN_COVER_WIN_MAX_CNT 4
#define HAL_RGN_PITCH_ALIGNMENT   16
#define HAL_RGN_DMA_THRD          0x40

typedef struct
{
    HalRgnQueryRet_e (*pGetFunc)(void *, void *);
    void (*pSetFunc)(void *, void *);
    u16 u16CfgSize;
} HalRgnQueryCallBackFunc_t;

typedef struct
{
    u8                 u8Cnt;
    DrvRgnCtxConfig_t *pCtxCfg;
} HalRgnIfGopProcCtxItem_t;

typedef struct
{
    HalRgnIfGopProcCtxItem_t astSclProcCtx[1];
    HalRgnIfGopProcCtxItem_t astVencProcCtx[1];
    HalRgnIfGopProcCtxItem_t astJpeProcCtx[1];
} HalRgnIfGopProcCtxConfit_t;

    HalRgnQueryRet_e (*pGetFunc)(void *, void *);
    void (*pSetFunc)(void *, void *);
u8 HalRgnIfGopMapDevIdToCtxIdx(HalRgnGopInfoConfig_t *pstInfoCfg);
u8 HalRgnIfGopMapDevIdToGopId(HalRgnGopInfoConfig_t *pstInfoCfg);
inline u8 HalRgnIfGopGetGwinNum(HalRgnGopInfoConfig_t *pstInfoCfg);
u8 HalRgnIfGopGetGwinEnableCount(DrvRgnCtxGopContain_t *pstGopContainCfg, u32 *pu32GwinId);
void HalRgnIfGopGetPixelFmtSupport(HalRgnGopInfoConfig_t *pstInfoCfg);
inline void HalRgnIfGetGwinOverlaySupport(HalRgnGopInfoConfig_t *pstInfoCfg);
inline void HalRgnIfGetGwinXPosOverlaySupport(HalRgnGopInfoConfig_t *pstInfoCfg);
void HalRgnIfGopGetWidthAlighment(HalRgnGopInfoConfig_t *pstInfoCfg);
void HalRgnIfGopGetXPosAlignment(HalRgnGopInfoConfig_t *pstInfoCfg);
inline void HalRgnIfGopGetPitchAlignment(HalRgnGopInfoConfig_t *pstInfoCfg);
inline void HalRgnIfGopGetCmdqMode(HalRgnGopInfoConfig_t *pstInfoCfg);
inline void HalRgnIfGopGetColorKeySupport(HalRgnGopInfoConfig_t *pstInfoCfg);
inline void HalRgnIfCoverGetHwCount(HalRgnCoverInfoConfig_t *pstInfoCfg);
inline void HalRgnIfCoverGetHwWinCount(HalRgnCoverInfoConfig_t *pstInfoCfg);
void HalRgnIfCoverInitVariable(DrvRgnCtxCoverContain_t *pstCoverContainCfg);
void HalRgnIfCoverInitHw(DrvRgnCtxConfig_t *pstRgnCtxCfg);
inline u8 HalRgnIfGopIncProcCtxCnt(MhalRgnGopType_e enGopType, s32 s32GopId);
inline u8 HalRgnIfGopDecProcCtxCnt(MhalRgnGopType_e enGopType, s32 s32GopId);
inline u8 HalRgnIfGopGetProcCtxCnt(MhalRgnGopType_e enGopType, s32 s32GopId, u8 *pu8Cnt);
inline u8 HalRgnIfGopGetProcCtx(MhalRgnGopType_e enGopType, s32 s32GopId, DrvRgnCtxConfig_t **ppstGopProcCtxCfg);
inline u8 HalRgnIfGopSetProcCtx(MhalRgnGopType_e enGopType, s32 s32GopId, DrvRgnCtxConfig_t *pstGopProcCtxCfg);
u8 HalRgnIfGopCheckProcCtxChange(DrvRgnCtxConfig_t *pstRgnCtxCfg);
u8 HalRgnIfGetCallBack(void *pstRgnCfg, HalRgnQueryConfig_t *pstQueryCfg);
HalRgnQueryRet_e HalRgnIfGetGopInfo(void *pCtx, void *pCfg);
inline void HalRgnIfSetGopInfo(void *pCtx, void *pCfg);
HalRgnQueryRet_e HalRgnIfGetGopCreate(void *pCtx, void *pCfg);
void HalRgnIfSetGopCreate(void *pCtx, void *pCfg);
HalRgnQueryRet_e HalRgnIfGetGopDestory(void *pCtx, void *pCfg);
void HalRgnIfSetGopDestory(void *pCtx, void *pCfg);
HalRgnQueryRet_e HalRgnIfGetGopActive(void *pCtx, void *pCfg);
void HalRgnIfSetGopActive(void *pCtx, void *pCfg);
HalRgnQueryRet_e HalRgnIfGetGopDeActive(void *pCtx, void *pCfg);
void HalRgnIfSetGopDeActive(void *pCtx, void *pCfg);
inline HalRgnQueryRet_e HalRgnIfGetGopCmdq(void *pCtx, void *pCfg);
void HalRgnIfSetGopCmdq(void *pCtx, void *pCfg);
HalRgnQueryRet_e HalRgnIfGetGopColorKey(void *pCtx, void *pCfg);
void HalRgnIfSetGopColorKey(void *pCtx, void *pCfg);
HalRgnQueryRet_e HalRgnIfGetGopStretchWidnow(void *pCtx, void *pCfg);
void HalRgnIfSetGopStretchWindow(void *pCtx, void *pCfg);
HalRgnQueryRet_e HalRgnIfGetGopGwinPixelFormat(void *pCtx, void *pCfg);
void HalRgnIfSetGopGwinPixelFormat(void *pCtx, void *pCfg);
HalRgnQueryRet_e HalRgnIfGetGopGwinWidnow(void *pCtx, void *pCfg);
void HalRgnIfSetGopGwinWidnow(void *pCtx, void *pCfg);
HalRgnQueryRet_e HalRgnIfGetGopGwinBuffer(void *pCtx, void *pCfg);
inline void HalRgnIfSetGopGwinBuffer(void *pCtx, void *pCfg);
HalRgnQueryRet_e HalRgnIfGetGopGwinOnOff(void *pCtx, void *pCfg);
inline void HalRgnIfSetGopGwinOnOff(void *pCtx, void *pCfg);
HalRgnQueryRet_e HalRgnIfGetGopGwinAlpha(void *pCtx, void *pCfg);
void HalRgnIfSetGopGwinAlpha(void *pCtx, void *pCfg);
HalRgnQueryRet_e HalRgnIfGetGopGwinArgb1555Alpha(void *pCtx, void *pCfg);
void HalRgnIfSetGopGwinArgb1555Alpha(void *pCtx, void *pCfg);
inline HalRgnQueryRet_e HalRgnIfGetGopProcess(void *pCtx, void *pCfg);
void HalRgnIfSetGopProcess(void *pCtx, void *pCfg);
HalRgnQueryRet_e HalRgnIfGetGopEncMode(void *pCtx, void *pCfg);
void HalRgnIfSetGopEncMode(void *pCtx, void *pCfg);
HalRgnQueryRet_e HalRgnIfGetGopPaletteTbl(void *pCtx, void *pCfg);
void HalRgnIfSetGopPaletteTbl(void *pCtx, void *pCfg);
inline HalRgnQueryRet_e HalRgnIfGetCoverInit(void *pCtx, void *pCfg);
inline void HalRgnIfSetCoverInit(void *pCtx, void *pCfg);
HalRgnQueryRet_e HalRgnIfGetCoverDeInit(void *pCtx, void *pCfg);
void HalRgnIfSetCoverDeInit(void *pCtx, void *pCfg);
HalRgnQueryRet_e HalRgnIfGetCoverCmdq(void *pCtx, void *pCfg);
void HalRgnIfSetCoverCmdq(void *pCtx, void *pCfg);
HalRgnQueryRet_e HalRgnIfGetCoverColor(void *pCtx, void *pCfg);
void HalRgnIfSetCoverColor(void *pCtx, void *pCfg);
HalRgnQueryRet_e HalRgnIfGetCoverWindow(void *pCtx, void *pCfg);
void HalRgnIfSetCoverWindow(void *pCtx, void *pCfg);
HalRgnQueryRet_e HalRgnIfGetCoverOnOff(void *pCtx, void *pCfg);
void HalRgnIfSetCoverOnOff(void *pCtx, void *pCfg);
HalRgnQueryRet_e HalRgnIfGetCoverProcess(void *pCtx, void *pCfg);
void HalRgnIfSetCoverProcess(void *pCtx, void *pCfg);
HalRgnQueryRet_e HalRgnIfGetCoverInfo(void *pCtx, void *pCfg);
void HalRgnIfSetCoverInfo(void *pCtx, void *pCfg);
u8 HalRgnIfInit(void);
u8 HalRgnIfQuery(void *pCtx, void *pCfg);

HalRgnQueryCallBackFunc_t g_astRgnCbTbl[E_HAL_RGN_QUERY_MAX];

HalRgnIfGopProcCtxConfit_t g_stRgnGopProcCtxCfg;

u8 HalRgnIfGopMapDevIdToCtxIdx(HalRgnGopInfoConfig_t *pstInfoCfg)
{
    u8  bRet      = 0;
    u32 u32CtxIdx = 0;

    if (pstInfoCfg->u16DataSize != sizeof(u32) || !pstInfoCfg->pData)
    {
        return 0;
    }
    if (pstInfoCfg->enType == E_MHAL_RGN_GOP_TYPE_SCL)
    {
        if (pstInfoCfg->u32Id < 4)
        {
            u32CtxIdx = pstInfoCfg->u32Id;
            bRet      = 1;
        }
    }
    else if (pstInfoCfg->enType == E_MHAL_RGN_GOP_TYPE_DISP_CUR_0)
    {
        if (pstInfoCfg->u32Id == 0)
        {
            u32CtxIdx = 4;
            bRet      = 1;
        }
    }
    else if (pstInfoCfg->enType == E_MHAL_RGN_GOP_TYPE_VENC)
    {
        if (pstInfoCfg->u32Id == 0)
        {
            u32CtxIdx = 5;
            bRet      = 1;
        }
    }
    else if (pstInfoCfg->enType == E_MHAL_RGN_GOP_TYPE_JPE)
    {
        if (pstInfoCfg->u32Id == 0)
        {
            u32CtxIdx = 6;
            bRet      = 1;
        }
    }
    *(u32 *)pstInfoCfg->pData = u32CtxIdx;
    return bRet;
}

u8 HalRgnIfGopMapDevIdToGopId(HalRgnGopInfoConfig_t *pstInfoCfg)
{
    u8  bRet     = 0;
    u32 u32GopId = 0;

    if (pstInfoCfg->u16DataSize != sizeof(u32) || !pstInfoCfg->pData)
    {
        return 0;
    }
    if (pstInfoCfg->enType == E_MHAL_RGN_GOP_TYPE_SCL)
    {
        if (pstInfoCfg->u32Id < 4)
        {
            bRet = 1;
        }
    }
    else if (pstInfoCfg->enType == E_MHAL_RGN_GOP_TYPE_DISP_CUR_0)
    {
        if (pstInfoCfg->u32Id == 0)
        {
            bRet = 1;
        }
    }
    else if (pstInfoCfg->enType == E_MHAL_RGN_GOP_TYPE_VENC)
    {
        if (pstInfoCfg->u32Id == 0)
        {
            bRet = 1;
        }
    }
    else if (pstInfoCfg->enType == E_MHAL_RGN_GOP_TYPE_JPE)
    {
        if (pstInfoCfg->u32Id == 0)
        {
            bRet = 1;
        }
    }
    *(u32 *)pstInfoCfg->pData = u32GopId;
    return bRet;
}

inline u8 HalRgnIfGopGetGwinNum(HalRgnGopInfoConfig_t *pstInfoCfg)
{
    u8  bRet       = 0;
    u32 u32GwinNum = 0;

    if (pstInfoCfg->u16DataSize != sizeof(u32) || !pstInfoCfg->pData)
    {
        return 0;
    }
    switch (pstInfoCfg->enType)
    {
        case E_MHAL_RGN_GOP_TYPE_SCL:
        case E_MHAL_RGN_GOP_TYPE_DISP_CUR_0:
        case E_MHAL_RGN_GOP_TYPE_DISP_CUR_1:
        case E_MHAL_RGN_GOP_TYPE_VENC:
        case E_MHAL_RGN_GOP_TYPE_JPE:
            u32GwinNum = HAL_RGN_GWIN_MAX_CNT;
            bRet       = 1;
            break;
        case E_MHAL_RGN_GOP_TYPE_DISP_UI:
        case E_MHAL_RGN_GOP_TYPE_LDC:
            u32GwinNum = 0;
            bRet       = 1;
            break;
        default:
            break;
    }
    *(u32 *)pstInfoCfg->pData = u32GwinNum;
    return bRet;
}

u8 HalRgnIfGopGetGwinEnableCount(DrvRgnCtxGopContain_t *pstGopContainCfg, u32 *pu32GwinId)
{
    u8 i;
    u8 u8Cnt = 0;

    for (i = 0; i < pstGopContainCfg->u8GwinNum; i++)
    {
        if (pstGopContainCfg->pstGwinContain[i].bEn)
        {
            u8Cnt++;
            *pu32GwinId = i;
        }
    }
    return u8Cnt;
}

void HalRgnIfGopGetPixelFmtSupport(HalRgnGopInfoConfig_t *pstInfoCfg)
{
    MhalRgnGopPixelFormat_e ePixelFormat = *(u32 *)pstInfoCfg->pData;

    if (pstInfoCfg->enType == E_MHAL_RGN_GOP_TYPE_VENC || pstInfoCfg->enType == E_MHAL_RGN_GOP_TYPE_JPE)
    {
        *(u32 *)pstInfoCfg->pData = ePixelFormat <= E_MHAL_GOP_PIXEL_FORMAT_I8 ? 1 : 0;
    }
    else if (pstInfoCfg->enType == E_MHAL_RGN_GOP_TYPE_SCL || pstInfoCfg->enType == E_MHAL_RGN_GOP_TYPE_DISP_CUR_0)
    {
        *(u32 *)pstInfoCfg->pData = ePixelFormat <= E_MHAL_GOP_PIXEL_FORMAT_ARGB8888 ? 1 : 0;
    }
    else
    {
        *(u32 *)pstInfoCfg->pData = 0;
    }
}

inline void HalRgnIfGetGwinOverlaySupport(HalRgnGopInfoConfig_t *pstInfoCfg)
{
    *(u32 *)pstInfoCfg->pData = 1;
}

inline void HalRgnIfGetGwinXPosOverlaySupport(HalRgnGopInfoConfig_t *pstInfoCfg)
{
    *(u32 *)pstInfoCfg->pData = 1;
}

void HalRgnIfGopGetWidthAlighment(HalRgnGopInfoConfig_t *pstInfoCfg)
{
    MhalRgnGopPixelFormat_e ePixelFormat = *(u32 *)pstInfoCfg->pData;

    *(u32 *)pstInfoCfg->pData = ePixelFormat <= E_MHAL_GOP_PIXEL_FORMAT_I8 ? 1 : 0;
}

void HalRgnIfGopGetXPosAlignment(HalRgnGopInfoConfig_t *pstInfoCfg)
{
    MhalRgnGopPixelFormat_e ePixelFormat = *(u32 *)pstInfoCfg->pData;

    *(u32 *)pstInfoCfg->pData = ePixelFormat <= E_MHAL_GOP_PIXEL_FORMAT_I8 ? 1 : 0;
}

inline void HalRgnIfGopGetPitchAlignment(HalRgnGopInfoConfig_t *pstInfoCfg)
{
    *(u32 *)pstInfoCfg->pData = HAL_RGN_PITCH_ALIGNMENT;
}

inline void HalRgnIfGopGetCmdqMode(HalRgnGopInfoConfig_t *pstInfoCfg)
{
    *(u32 *)pstInfoCfg->pData = E_HAL_RGN_CMDQ_MD_NORMAL;
}

inline void HalRgnIfGopGetColorKeySupport(HalRgnGopInfoConfig_t *pstInfoCfg)
{
    *(u32 *)pstInfoCfg->pData = 1;
}

inline void HalRgnIfCoverGetHwCount(HalRgnCoverInfoConfig_t *pstInfoCfg)
{
    *(u32 *)pstInfoCfg->pData = HAL_RGN_COVER_MAX_CNT;
}

inline void HalRgnIfCoverGetHwWinCount(HalRgnCoverInfoConfig_t *pstInfoCfg)
{
    *(u32 *)pstInfoCfg->pData = HAL_RGN_COVER_WIN_MAX_CNT;
}

void HalRgnIfCoverInitVariable(DrvRgnCtxCoverContain_t *pstCoverContainCfg)
{
    u8 i;

    pstCoverContainCfg->u32CoverRegBase = HalCoverGetBaseAddr(pstCoverContainCfg->s32CoverId);
    for (i = 0; i < pstCoverContainCfg->u8WinNum; i++)
    {
        pstCoverContainCfg->pstWinContain[i].u32CoverWinRegBase =
            HalCoverGetWinBaseAddr(pstCoverContainCfg->s32CoverId, i);
        pstCoverContainCfg->pstWinContain[i].u32Color           = 0;
        pstCoverContainCfg->pstWinContain[i].stWinCfg.u16X      = 0;
        pstCoverContainCfg->pstWinContain[i].stWinCfg.u16Y      = 0;
        pstCoverContainCfg->pstWinContain[i].stWinCfg.u16Width  = 0;
        pstCoverContainCfg->pstWinContain[i].stWinCfg.u16Height = 0;
        pstCoverContainCfg->pstWinContain[i].bEn                = 0;
    }
}

void HalRgnIfCoverInitHw(DrvRgnCtxConfig_t *pstRgnCtxCfg)
{
    DrvRgnCtxCoverContain_t *pstCoverContainCfg = pstRgnCtxCfg->pstCtxContainCfg;
    u8                       i, u8R, u8G, u8B;

    for (i = 0; i < pstCoverContainCfg->u8WinNum; i++)
    {
        HalCoverSetWindowSize(pstRgnCtxCfg, i, &pstCoverContainCfg->pstWinContain[i].stWinCfg);
        u8R = pstCoverContainCfg->pstWinContain[i].u32Color >> 16;
        u8G = pstCoverContainCfg->pstWinContain[i].u32Color >> 8;
        u8B = pstCoverContainCfg->pstWinContain[i].u32Color;
        HalCoverSetColor(pstRgnCtxCfg, i, u8R, u8G, u8B);
        HalCoverSetEnableWin(pstRgnCtxCfg, i, pstCoverContainCfg->pstWinContain[i].bEn);
    }
}

inline u8 HalRgnIfGopIncProcCtxCnt(MhalRgnGopType_e enGopType, s32 s32GopId)
{
    u8 bRet = 0;

    if (enGopType == E_MHAL_RGN_GOP_TYPE_SCL || enGopType == E_MHAL_RGN_GOP_TYPE_DISP_CUR_0)
    {
        if (s32GopId < 1)
        {
            g_stRgnGopProcCtxCfg.astSclProcCtx[s32GopId].u8Cnt++;
            bRet = 1;
        }
    }
    else if (enGopType == E_MHAL_RGN_GOP_TYPE_VENC)
    {
        if (s32GopId < 1)
        {
            g_stRgnGopProcCtxCfg.astVencProcCtx[s32GopId].u8Cnt++;
            bRet = 1;
        }
    }
    else if (enGopType == E_MHAL_RGN_GOP_TYPE_JPE)
    {
        if (s32GopId < 1)
        {
            g_stRgnGopProcCtxCfg.astJpeProcCtx[s32GopId].u8Cnt++;
            bRet = 1;
        }
    }
    return bRet;
}

inline u8 HalRgnIfGopDecProcCtxCnt(MhalRgnGopType_e enGopType, s32 s32GopId)
{
    u8 bRet = 0;

    if (enGopType == E_MHAL_RGN_GOP_TYPE_SCL || enGopType == E_MHAL_RGN_GOP_TYPE_DISP_CUR_0)
    {
        if (s32GopId < 1)
        {
            if (g_stRgnGopProcCtxCfg.astSclProcCtx[s32GopId].u8Cnt)
            {
                g_stRgnGopProcCtxCfg.astSclProcCtx[s32GopId].u8Cnt--;
                bRet = 1;
            }
        }
    }
    else if (enGopType == E_MHAL_RGN_GOP_TYPE_VENC)
    {
        if (s32GopId < 1)
        {
            if (g_stRgnGopProcCtxCfg.astVencProcCtx[s32GopId].u8Cnt)
            {
                g_stRgnGopProcCtxCfg.astVencProcCtx[s32GopId].u8Cnt--;
                bRet = 1;
            }
        }
    }
    else if (enGopType == E_MHAL_RGN_GOP_TYPE_JPE)
    {
        if (s32GopId < 1)
        {
            if (g_stRgnGopProcCtxCfg.astJpeProcCtx[s32GopId].u8Cnt)
            {
                g_stRgnGopProcCtxCfg.astJpeProcCtx[s32GopId].u8Cnt--;
                bRet = 1;
            }
        }
    }
    else if (enGopType == E_MHAL_RGN_GOP_TYPE_DISP_UI || enGopType == E_MHAL_RGN_GOP_TYPE_DISP_CUR_1)
    {
        if (s32GopId < 0)
        {
            bRet = 1;
        }
    }
    return bRet;
}

inline u8 HalRgnIfGopGetProcCtxCnt(MhalRgnGopType_e enGopType, s32 s32GopId, u8 *pu8Cnt)
{
    u8 bRet = 0;

    if (enGopType == E_MHAL_RGN_GOP_TYPE_SCL || enGopType == E_MHAL_RGN_GOP_TYPE_DISP_CUR_0)
    {
        if (s32GopId < 1)
        {
            *pu8Cnt = g_stRgnGopProcCtxCfg.astSclProcCtx[s32GopId].u8Cnt;
            bRet    = 1;
        }
    }
    else if (enGopType == E_MHAL_RGN_GOP_TYPE_VENC)
    {
        if (s32GopId < 1)
        {
            *pu8Cnt = g_stRgnGopProcCtxCfg.astVencProcCtx[s32GopId].u8Cnt;
            bRet    = 1;
        }
    }
    else if (enGopType == E_MHAL_RGN_GOP_TYPE_JPE)
    {
        if (s32GopId < 1)
        {
            *pu8Cnt = g_stRgnGopProcCtxCfg.astJpeProcCtx[s32GopId].u8Cnt;
            bRet    = 1;
        }
    }
    if (!bRet)
    {
        *pu8Cnt = 0;
    }
    return bRet;
}

inline u8 HalRgnIfGopGetProcCtx(MhalRgnGopType_e enGopType, s32 s32GopId, DrvRgnCtxConfig_t **ppstGopProcCtxCfg)
{
    u8 bRet = 0;

    if (enGopType == E_MHAL_RGN_GOP_TYPE_SCL || enGopType == E_MHAL_RGN_GOP_TYPE_DISP_CUR_0)
    {
        if (s32GopId < 1)
        {
            *ppstGopProcCtxCfg = g_stRgnGopProcCtxCfg.astSclProcCtx[s32GopId].pCtxCfg;
            bRet               = 1;
        }
    }
    else if (enGopType == E_MHAL_RGN_GOP_TYPE_VENC)
    {
        if (s32GopId < 1)
        {
            *ppstGopProcCtxCfg = g_stRgnGopProcCtxCfg.astVencProcCtx[s32GopId].pCtxCfg;
            bRet               = 1;
        }
    }
    else if (enGopType == E_MHAL_RGN_GOP_TYPE_JPE)
    {
        if (s32GopId < 1)
        {
            *ppstGopProcCtxCfg = g_stRgnGopProcCtxCfg.astJpeProcCtx[s32GopId].pCtxCfg;
            bRet               = 1;
        }
    }
    if (!bRet)
    {
        *ppstGopProcCtxCfg = NULL;
    }
    return bRet;
}

inline u8 HalRgnIfGopSetProcCtx(MhalRgnGopType_e enGopType, s32 s32GopId, DrvRgnCtxConfig_t *pstGopProcCtxCfg)
{
    u8 bRet = 0;

    if (enGopType == E_MHAL_RGN_GOP_TYPE_SCL || enGopType == E_MHAL_RGN_GOP_TYPE_DISP_CUR_0)
    {
        if (s32GopId < 1)
        {
            g_stRgnGopProcCtxCfg.astSclProcCtx[s32GopId].pCtxCfg = pstGopProcCtxCfg;
            bRet = 1;
        }
    }
    else if (enGopType == E_MHAL_RGN_GOP_TYPE_VENC)
    {
        if (s32GopId < 1)
        {
            g_stRgnGopProcCtxCfg.astVencProcCtx[s32GopId].pCtxCfg = pstGopProcCtxCfg;
            bRet = 1;
        }
    }
    else if (enGopType == E_MHAL_RGN_GOP_TYPE_JPE)
    {
        if (s32GopId < 1)
        {
            g_stRgnGopProcCtxCfg.astJpeProcCtx[s32GopId].pCtxCfg = pstGopProcCtxCfg;
            bRet = 1;
        }
    }
    return bRet;
}

u8 HalRgnIfGopCheckProcCtxChange(DrvRgnCtxConfig_t *pstRgnCtxCfg)
{
    u8                         bRet             = 0;
    DrvRgnCtxConfig_t *        pstCtxProcCfg    = NULL;
    DrvRgnCtxGopContain_t *    pstGopContainCfg = pstRgnCtxCfg->pstCtxContainCfg;
    DrvRgnCtxGopContain_t *    pstGopProcCfg;
    DrvRgnCtxGopGwinContain_t *pstGwinCfg, *pstGwinProcCfg;
    u32                        u32GwinId;
    u32                        i;

    if (HalRgnIfGopGetProcCtx(pstGopContainCfg->enType, pstGopContainCfg->s32GopId, &pstCtxProcCfg) && pstCtxProcCfg)
    {
        pstGopProcCfg = pstCtxProcCfg->pstCtxContainCfg;
        if (pstGopContainCfg != pstGopProcCfg)
        {
            if (pstGopContainCfg->enType == E_MHAL_RGN_GOP_TYPE_SCL)
            {
                HalGopOsdEnable(pstCtxProcCfg, 0);
            }
            if (pstGopProcCfg->bColorKeyEn != pstGopContainCfg->bColorKeyEn
                || pstGopProcCfg->u8ColorKeyR != pstGopContainCfg->u8ColorKeyR
                || pstGopProcCfg->u8ColorKeyG != pstGopContainCfg->u8ColorKeyG
                || pstGopProcCfg->u8ColorKeyB != pstGopContainCfg->u8ColorKeyB)
            {
                HalGopSetColorKey(pstRgnCtxCfg, pstGopContainCfg->bColorKeyEn, pstGopContainCfg->u8ColorKeyR,
                                  pstGopContainCfg->u8ColorKeyG, pstGopContainCfg->u8ColorKeyB, 0);
            }
            if (pstGopProcCfg->stStretchSrcWinCfg.u16X != pstGopContainCfg->stStretchSrcWinCfg.u16X
                || pstGopProcCfg->stStretchSrcWinCfg.u16Y != pstGopContainCfg->stStretchSrcWinCfg.u16Y
                || pstGopProcCfg->stStretchSrcWinCfg.u16Width != pstGopContainCfg->stStretchSrcWinCfg.u16Width
                || pstGopProcCfg->stStretchSrcWinCfg.u16Height != pstGopContainCfg->stStretchSrcWinCfg.u16Height
                || pstGopProcCfg->stStretchDestWinCfg.u16X != pstGopContainCfg->stStretchDestWinCfg.u16X
                || pstGopProcCfg->stStretchDestWinCfg.u16Y != pstGopContainCfg->stStretchDestWinCfg.u16Y
                || pstGopProcCfg->stStretchDestWinCfg.u16Width != pstGopContainCfg->stStretchDestWinCfg.u16Width
                || pstGopProcCfg->stStretchDestWinCfg.u16Height != pstGopContainCfg->stStretchDestWinCfg.u16Height)
            {
                HalGopSetStretchWindowSize(pstRgnCtxCfg, &pstGopContainCfg->stStretchSrcWinCfg,
                                           &pstGopContainCfg->stStretchDestWinCfg);
            }
            for (i = 0; i < pstGopContainCfg->u8GwinNum; i++)
            {
                pstGwinCfg     = &pstGopContainCfg->pstGwinContain[i];
                pstGwinProcCfg = &pstGopProcCfg->pstGwinContain[i];
                if (pstGwinProcCfg->enPixelFormat != pstGwinCfg->enPixelFormat)
                {
                    HalGopSetGwinSrcFmt(pstRgnCtxCfg, i, pstGwinCfg->enPixelFormat);
                }
                if (pstGwinProcCfg->stWinCfg.u16X != pstGwinCfg->stWinCfg.u16X
                    || pstGwinProcCfg->stWinCfg.u16Y != pstGwinCfg->stWinCfg.u16Y
                    || pstGwinProcCfg->stWinCfg.u16Width != pstGwinCfg->stWinCfg.u16Width
                    || pstGwinProcCfg->stWinCfg.u16Height != pstGwinCfg->stWinCfg.u16Height)
                {
                    HalGopSetGwinSize(pstRgnCtxCfg, i, &pstGwinCfg->stWinCfg, pstGwinCfg->enPixelFormat);
                }
                if (pstGwinProcCfg->u32Stride != pstGwinCfg->u32Stride)
                {
                    HalGopSetGwinMemPitch(pstRgnCtxCfg, i, pstGwinCfg->u32Stride);
                }
                if (pstGwinProcCfg->enAlphaType != pstGwinCfg->enAlphaType
                    || pstGwinProcCfg->u8ConstAlphaVal != pstGwinCfg->u8ConstAlphaVal)
                {
                    HalGopSetAlphaBlending(pstRgnCtxCfg, i, pstGwinCfg->enAlphaType, pstGwinCfg->u8ConstAlphaVal);
                }
                if (pstGwinProcCfg->au8Argb1555AlphaVal[0] != pstGwinCfg->au8Argb1555AlphaVal[0])
                {
                    HalGopSetArgb1555Alpha(pstRgnCtxCfg, i, E_MHAL_GOP_GWIN_ARGB1555_ALPHA0,
                                           pstGwinCfg->au8Argb1555AlphaVal[0]);
                }
                if (pstGwinProcCfg->au8Argb1555AlphaVal[1] != pstGwinCfg->au8Argb1555AlphaVal[1])
                {
                    HalGopSetArgb1555Alpha(pstRgnCtxCfg, i, E_MHAL_GOP_GWIN_ARGB1555_ALPHA1,
                                           pstGwinCfg->au8Argb1555AlphaVal[1]);
                }
                if (pstGwinProcCfg->u64PhyAddr != pstGwinCfg->u64PhyAddr)
                {
                    HalGopUpdateBase(pstRgnCtxCfg, i, pstGwinCfg->u64PhyAddr);
                }
                if (pstGopContainCfg->enType != E_MHAL_RGN_GOP_TYPE_DISP_UI
                    && pstGwinProcCfg->u16XOffset != pstGwinCfg->u16XOffset)
                {
                    HalGopUpdateBaseXoffset(pstRgnCtxCfg, i, pstGwinCfg->u16XOffset);
                }
                if (pstGwinCfg->bEn)
                {
                    HalGopSetEnableGwin(pstRgnCtxCfg, i, 1);
                    if (pstGopContainCfg->enType == E_MHAL_RGN_GOP_TYPE_SCL)
                    {
                        HalGopOsdEnable(pstRgnCtxCfg, 1);
                    }
                }
                else
                {
                    if (HalRgnIfGopGetGwinEnableCount(pstGopContainCfg, &u32GwinId) == 1 && u32GwinId == i
                        && pstGopContainCfg->enType == E_MHAL_RGN_GOP_TYPE_SCL)
                    {
                        HalGopOsdEnable(pstRgnCtxCfg, 0);
                    }
                    HalGopSetEnableGwin(pstRgnCtxCfg, i, 0);
                }
            }
            HalRgnIfGopSetProcCtx(pstGopContainCfg->enType, pstGopContainCfg->s32GopId, pstRgnCtxCfg);
            bRet = 1;
        }
    }
    return bRet;
}

u8 HalRgnIfGetCallBack(void *pstRgnCfg, HalRgnQueryConfig_t *pstQueryCfg)
{
    pstQueryCfg->stOutCfg.enQueryRet = E_HAL_RGN_QUERY_RET_OK;
    pstQueryCfg->stOutCfg.pSetFunc   = NULL;
    if (g_astRgnCbTbl[pstQueryCfg->stInCfg.enQueryType].u16CfgSize != pstQueryCfg->stInCfg.u32CfgSize)
    {
        pstQueryCfg->stOutCfg.enQueryRet = E_HAL_RGN_QUERY_RET_CFGERR;
        return 1;
    }
    pstQueryCfg->stOutCfg.pSetFunc = g_astRgnCbTbl[pstQueryCfg->stInCfg.enQueryType].pSetFunc;
    if (pstQueryCfg->stOutCfg.pSetFunc)
    {
        pstQueryCfg->stOutCfg.enQueryRet =
            g_astRgnCbTbl[pstQueryCfg->stInCfg.enQueryType].pGetFunc(pstRgnCfg, pstQueryCfg->stInCfg.pInCfg);
    }
    else
    {
        pstQueryCfg->stOutCfg.enQueryRet = E_HAL_RGN_QUERY_RET_NOTSUPPORT;
    }
    return 1;
}

HalRgnQueryRet_e HalRgnIfGetGopInfo(void *pCtx, void *pCfg)
{
    HalRgnQueryRet_e       enRet      = E_HAL_RGN_QUERY_RET_OK;
    HalRgnGopInfoConfig_t *pstInfoCfg = pCfg;

    switch (pstInfoCfg->enInfoType)
    {
        case E_HAL_RGN_GOP_INFO_TYPE_DEVID_TO_CTXIDX:
            enRet = HalRgnIfGopMapDevIdToCtxIdx(pstInfoCfg) ? E_HAL_RGN_QUERY_RET_OK : E_HAL_RGN_QUERY_RET_CFGERR;
            break;
        case E_HAL_RGN_GOP_INFO_TYPE_DEVID_TO_GOPID:
            enRet = HalRgnIfGopMapDevIdToGopId(pstInfoCfg) ? E_HAL_RGN_QUERY_RET_OK : E_HAL_RGN_QUERY_RET_CFGERR;
            break;
        case E_HAL_RGN_GOP_INFO_TYPE_GWIN_NUM:
            enRet = HalRgnIfGopGetGwinNum(pstInfoCfg) ? E_HAL_RGN_QUERY_RET_OK : E_HAL_RGN_QUERY_RET_CFGERR;
            break;
        case E_HAL_RGN_GOP_INFO_TYPE_GWIN_FMT_SUPPORT:
            HalRgnIfGopGetPixelFmtSupport(pstInfoCfg);
            break;
        case E_HAL_RGN_GOP_INFO_TYPE_GWIN_OVERLAY_SUPPORT:
            HalRgnIfGetGwinOverlaySupport(pstInfoCfg);
            break;
        case E_HAL_RGN_GOP_INFO_TYPE_XPOS_OVERLAP_SUPPORT:
            HalRgnIfGetGwinXPosOverlaySupport(pstInfoCfg);
            break;
        case E_HAL_RGN_GOP_INFO_TYPE_WIDTH_ALIGNMENT:
            HalRgnIfGopGetWidthAlighment(pstInfoCfg);
            break;
        case E_HAL_RGN_GOP_INFO_TYPE_XPOS_ALIGNMENT:
            HalRgnIfGopGetXPosAlignment(pstInfoCfg);
            break;
        case E_HAL_RGN_GOP_INFO_TYPE_PITCH_ALIGNMENT:
            HalRgnIfGopGetPitchAlignment(pstInfoCfg);
            break;
        case E_HAL_RGN_GOP_INFO_TYPE_CMDQ_MODE:
            HalRgnIfGopGetCmdqMode(pstInfoCfg);
            break;
        case E_HAL_RGN_GOP_INFO_TYPE_COLORKEY_SUPPORT:
            HalRgnIfGopGetColorKeySupport(pstInfoCfg);
            break;
        default:
            enRet = E_HAL_RGN_QUERY_RET_CFGERR;
            break;
    }
    return enRet;
}

inline void HalRgnIfSetGopInfo(void *pCtx, void *pCfg)
{
}

HalRgnQueryRet_e HalRgnIfGetGopCreate(void *pCtx, void *pCfg)
{
    HalRgnQueryRet_e           enRet = E_HAL_RGN_QUERY_RET_OK;
    DrvRgnCtxConfig_t *        pstRgnCtxCfg = pCtx;
    DrvRgnCtxGopContain_t *    pstGopContainCfg = pstRgnCtxCfg->pstCtxContainCfg;
    u8                         i;

    pstGopContainCfg->u32GopRegBase = HalGopGetRegBaseAddr(pstGopContainCfg);
    if (pstGopContainCfg->enType == E_MHAL_RGN_GOP_TYPE_SCL || pstGopContainCfg->enType == E_MHAL_RGN_GOP_TYPE_DISP_CUR_0)
    {
        pstGopContainCfg->u32OsdRegBase = HalGopGetOsdRegBaseAddr(pstGopContainCfg);
    }
    pstGopContainCfg->u32DmaThrd = HAL_RGN_DMA_THRD;
    pstGopContainCfg->enWrRegType = E_HAL_GOP_WREG_ALLBANK_DOUBLE;
    pstGopContainCfg->enEncMode = E_MHAL_GOP_ENC_MD_VENC_H265_MODE0;
    if (pstGopContainCfg->enType == E_MHAL_RGN_GOP_TYPE_DISP_UI || pstGopContainCfg->enType == E_MHAL_RGN_GOP_TYPE_DISP_CUR_0
        || pstGopContainCfg->enType == E_MHAL_RGN_GOP_TYPE_DISP_CUR_1)
    {
        pstGopContainCfg->enOutputFmt = E_MHAL_GOP_OUT_FMT_RGB;
    }
    else
    {
        pstGopContainCfg->enOutputFmt = E_MHAL_GOP_OUT_FMT_YUV;
    }
    for (i = 0; i < pstGopContainCfg->u8GwinNum; i++)
    {
        pstGopContainCfg->pstGwinContain[i].u32GwinBaseAddr = HalGopGetGwinRegBaseAddr(pstGopContainCfg, i);
        pstGopContainCfg->pstGwinContain[i].bEn = 0;
        pstGopContainCfg->pstGwinContain[i].stWinCfg.u16X = 0;
        pstGopContainCfg->pstGwinContain[i].stWinCfg.u16Y = 0;
        pstGopContainCfg->pstGwinContain[i].stWinCfg.u16Width = 0;
        pstGopContainCfg->pstGwinContain[i].stWinCfg.u16Height = 0;
        pstGopContainCfg->pstGwinContain[i].u32Stride = 0;
        pstGopContainCfg->pstGwinContain[i].u16XOffset = 0;
        pstGopContainCfg->pstGwinContain[i].u64PhyAddr = 0;
        pstGopContainCfg->pstGwinContain[i].enPixelFormat = E_MHAL_GOP_PIXEL_FORMAT_I8;
        pstGopContainCfg->pstGwinContain[i].enAlphaType = E_MHAL_GOP_GWIN_ALPHA_CONSTANT;
        pstGopContainCfg->pstGwinContain[i].u8ConstAlphaVal = 0xff;
        pstGopContainCfg->pstGwinContain[i].au8Argb1555AlphaVal[0] = 0xff;
        pstGopContainCfg->pstGwinContain[i].au8Argb1555AlphaVal[1] = 0xff;
    }
    return enRet;
}

void HalRgnIfSetGopCreate(void *pCtx, void *pCfg)
{
    DrvRgnCtxConfig_t *        pstRgnCtxCfg     = pCtx;
    DrvRgnCtxGopContain_t *    pstGopContainCfg = pstRgnCtxCfg->pstCtxContainCfg;
    DrvRgnCtxConfig_t *        pstCtxProcCfg    = NULL;
    DrvRgnCtxGopGwinContain_t *pstGwinContainCfg;
    u8                         i;

    if (HalRgnIfGopGetProcCtx(pstGopContainCfg->enType, pstGopContainCfg->s32GopId, &pstCtxProcCfg) && !pstCtxProcCfg)
    {
        HalGopInit(pstRgnCtxCfg);
        HalGopOsdInit(pstRgnCtxCfg);
        HalGopSetColorKey(pstRgnCtxCfg, pstGopContainCfg->bColorKeyEn, pstGopContainCfg->u8ColorKeyR,
                          pstGopContainCfg->u8ColorKeyG, pstGopContainCfg->u8ColorKeyB, 1);
        HalGopSetColorKey(pstRgnCtxCfg, pstGopContainCfg->bColorKeyEn, pstGopContainCfg->u8ColorKeyR,
                          pstGopContainCfg->u8ColorKeyG, pstGopContainCfg->u8ColorKeyB, 0);
        HalGopSetForceNonGate(pstRgnCtxCfg);
        for (i = 0; i < pstGopContainCfg->u8GwinNum; i++)
        {
            pstGwinContainCfg = &pstGopContainCfg->pstGwinContain[i];
            HalGopSetEnableGwin(pstRgnCtxCfg, i, pstGwinContainCfg->bEn);
            HalGopInitGwin(pstRgnCtxCfg, i);
            HalGopSetGwinSrcFmt(pstRgnCtxCfg, i, pstGwinContainCfg->enPixelFormat);
            if (pstGopContainCfg->enType != E_MHAL_RGN_GOP_TYPE_DISP_UI)
            {
                HalGopSetArgb1555Alpha(pstRgnCtxCfg, i, E_MHAL_GOP_GWIN_ARGB1555_ALPHA0,
                                       pstGwinContainCfg->au8Argb1555AlphaVal[0]);
                HalGopSetArgb1555Alpha(pstRgnCtxCfg, i, E_MHAL_GOP_GWIN_ARGB1555_ALPHA1,
                                       pstGwinContainCfg->au8Argb1555AlphaVal[1]);
            }
            if (pstGopContainCfg->enType == E_MHAL_RGN_GOP_TYPE_VENC
                || pstGopContainCfg->enType == E_MHAL_RGN_GOP_TYPE_JPE)
            {
                HalGopSetEncMode(pstRgnCtxCfg, pstGopContainCfg->enEncMode);
            }
            HalGopSetAlphaBlending(pstRgnCtxCfg, i, pstGwinContainCfg->enAlphaType, pstGwinContainCfg->u8ConstAlphaVal);
        }
    }
}

HalRgnQueryRet_e HalRgnIfGetGopDestory(void *pCtx, void *pCfg)
{
    HalRgnQueryRet_e       enRet            = E_HAL_RGN_QUERY_RET_OK;
    DrvRgnCtxConfig_t *    pstRgnCtxCfg     = pCtx;
    DrvRgnCtxGopContain_t *pstGopContainCfg = pstRgnCtxCfg->pstCtxContainCfg;
    u8                     u8Cnt = 0;

    if (HalRgnIfGopGetProcCtxCnt(pstGopContainCfg->enType, pstGopContainCfg->s32GopId, &u8Cnt))
    {
        if (u8Cnt)
        {
            enRet = E_HAL_RGN_QUERY_RET_CFGERR;
        }
        else
        {
            HalRgnIfGopSetProcCtx(pstGopContainCfg->enType, pstGopContainCfg->s32GopId, NULL);
        }
    }
    return enRet;
}

void HalRgnIfSetGopDestory(void *pCtx, void *pCfg)
{
    DrvRgnCtxConfig_t *    pstRgnCtxCfg     = pCtx;
    DrvRgnCtxGopContain_t *pstGopContainCfg = pstRgnCtxCfg->pstCtxContainCfg;
    u8                     i;

    HalGopOsdEnable(pstRgnCtxCfg, 0);
    for (i = 0; i < pstGopContainCfg->u8GwinNum; i++)
    {
        pstGopContainCfg->pstGwinContain[i].bEn = 0;
        HalGopSetEnableGwin(pstRgnCtxCfg, i, 0);
    }
}

HalRgnQueryRet_e HalRgnIfGetGopActive(void *pCtx, void *pCfg)
{
    HalRgnQueryRet_e       enRet            = E_HAL_RGN_QUERY_RET_OK;
    DrvRgnCtxConfig_t *    pstRgnCtxCfg     = pCtx;
    DrvRgnCtxGopContain_t *pstGopContainCfg = pstRgnCtxCfg->pstCtxContainCfg;
    DrvRgnCtxConfig_t *    pstCtxProcCfg    = NULL;
    u8                     u8Cnt = 0;

    if (!HalRgnIfGopGetProcCtx(pstGopContainCfg->enType, pstGopContainCfg->s32GopId, &pstCtxProcCfg)
        || !HalRgnIfGopGetProcCtxCnt(pstGopContainCfg->enType, pstGopContainCfg->s32GopId, &u8Cnt))
    {
        return E_HAL_RGN_QUERY_RET_CFGERR;
    }
    if (!pstCtxProcCfg)
    {
        HalRgnIfGopSetProcCtx(pstGopContainCfg->enType, pstGopContainCfg->s32GopId, pstRgnCtxCfg);
    }
    else
    {
        if (u8Cnt)
        {
            return E_HAL_RGN_QUERY_RET_IMPLICIT_ERR;
        }
        HalRgnIfGopCheckProcCtxChange(pstRgnCtxCfg);
    }
    HalRgnIfGopIncProcCtxCnt(pstGopContainCfg->enType, pstGopContainCfg->s32GopId);
    return enRet;
}

void HalRgnIfSetGopActive(void *pCtx, void *pCfg)
{
    DrvRgnCtxConfig_t *    pstRgnCtxCfg     = pCtx;
    DrvRgnCtxGopContain_t *pstGopContainCfg = pstRgnCtxCfg->pstCtxContainCfg;
    u32                    u32GwinId;

    if (pstGopContainCfg->enType == E_MHAL_RGN_GOP_TYPE_SCL || pstGopContainCfg->enType == E_MHAL_RGN_GOP_TYPE_DISP_CUR_0)
    {
        if (HalRgnIfGopGetGwinEnableCount(pstGopContainCfg, &u32GwinId))
        {
            HalGopOsdEnable(pstRgnCtxCfg, 1);
        }
        HalGopSetSlowThdSel(pstRgnCtxCfg);
    }
}

HalRgnQueryRet_e HalRgnIfGetGopDeActive(void *pCtx, void *pCfg)
{
    HalRgnQueryRet_e       enRet            = E_HAL_RGN_QUERY_RET_OK;
    DrvRgnCtxConfig_t *    pstRgnCtxCfg     = pCtx;
    DrvRgnCtxGopContain_t *pstGopContainCfg = pstRgnCtxCfg->pstCtxContainCfg;
    DrvRgnCtxConfig_t *    pstCtxProcCfg    = NULL;
    u8                     u8Cnt = 0;

    if (HalRgnIfGopGetProcCtx(pstGopContainCfg->enType, pstGopContainCfg->s32GopId, &pstCtxProcCfg) && pstCtxProcCfg)
    {
        HalRgnIfGopDecProcCtxCnt(pstGopContainCfg->enType, pstGopContainCfg->s32GopId);
        if (HalRgnIfGopGetProcCtxCnt(pstGopContainCfg->enType, pstGopContainCfg->s32GopId, &u8Cnt))
        {
            enRet = u8Cnt ? E_HAL_RGN_QUERY_RET_CFGERR : E_HAL_RGN_QUERY_RET_OK;
        }
    }
    else
    {
        enRet = E_HAL_RGN_QUERY_RET_CFGERR;
    }
    return enRet;
}

void HalRgnIfSetGopDeActive(void *pCtx, void *pCfg)
{
    DrvRgnCtxConfig_t *    pstRgnCtxCfg     = pCtx;
    DrvRgnCtxGopContain_t *pstGopContainCfg = pstRgnCtxCfg->pstCtxContainCfg;

    if (pstGopContainCfg->enType == E_MHAL_RGN_GOP_TYPE_SCL || pstGopContainCfg->enType == E_MHAL_RGN_GOP_TYPE_DISP_CUR_0)
    {
        HalGopOsdEnable(pstRgnCtxCfg, 0);
    }
}

inline HalRgnQueryRet_e HalRgnIfGetGopCmdq(void *pCtx, void *pCfg)
{
    DrvRgnCtxConfig_t *  pstRgnCtxCfg = pCtx;
    MhalRgnCmdqConfig_t *pstCmdqCfg   = pCfg;

    pstRgnCtxCfg->stCmdqContain.pstCmdqInf = pstCmdqCfg->ptCmdqInf;
    return E_HAL_RGN_QUERY_RET_OK;
}

void HalRgnIfSetGopCmdq(void *pCtx, void *pCfg)
{
}

HalRgnQueryRet_e HalRgnIfGetGopColorKey(void *pCtx, void *pCfg)
{
    HalRgnQueryRet_e           enRet             = E_HAL_RGN_QUERY_RET_OK;
    DrvRgnCtxConfig_t *        pstRgnCtxCfg      = pCtx;
    DrvRgnCtxGopContain_t *    pstGopContainCfg  = pstRgnCtxCfg->pstCtxContainCfg;
    MhalRgnGopColorKeyConfig_t *pstCfg = pCfg;

    pstGopContainCfg->bColorKeyEn = pstCfg->bEn;
    pstGopContainCfg->u8ColorKeyR = pstCfg->u8R;
    pstGopContainCfg->u8ColorKeyG = pstCfg->u8G;
    pstGopContainCfg->u8ColorKeyB = pstCfg->u8B;
    if (HalRgnIfGopCheckProcCtxChange(pstRgnCtxCfg))
    {
        enRet = E_HAL_RGN_QUERY_RET_NONEED;
    }
    return enRet;
}

void HalRgnIfSetGopColorKey(void *pCtx, void *pCfg)
{
    DrvRgnCtxConfig_t *pstRgnCtxCfg = pCtx;
    DrvRgnCtxGopContain_t *pstGopContainCfg = pstRgnCtxCfg->pstCtxContainCfg;

    HalGopSetColorKey(pstRgnCtxCfg, pstGopContainCfg->bColorKeyEn, pstGopContainCfg->u8ColorKeyR,
                      pstGopContainCfg->u8ColorKeyG, pstGopContainCfg->u8ColorKeyB, 0);
}

HalRgnQueryRet_e HalRgnIfGetGopStretchWidnow(void *pCtx, void *pCfg)
{
    HalRgnQueryRet_e           enRet             = E_HAL_RGN_QUERY_RET_OK;
    DrvRgnCtxConfig_t *        pstRgnCtxCfg      = pCtx;
    DrvRgnCtxGopContain_t *    pstGopContainCfg  = pstRgnCtxCfg->pstCtxContainCfg;
    MhalRgnGopStretchWinConfig_t *pstCfg = pCfg;

    memcpy(&pstGopContainCfg->stStretchDestWinCfg, &pstCfg->tDestWinCfg, sizeof(MhalRgnWindowConfig_t));
    memcpy(&pstGopContainCfg->stStretchSrcWinCfg, &pstCfg->tSrcWinCfg, sizeof(MhalRgnWindowConfig_t));
    if (HalRgnIfGopCheckProcCtxChange(pstRgnCtxCfg))
    {
        enRet = E_HAL_RGN_QUERY_RET_NONEED;
    }
    return enRet;
}

void HalRgnIfSetGopStretchWindow(void *pCtx, void *pCfg)
{
    DrvRgnCtxConfig_t *pstRgnCtxCfg = pCtx;
    DrvRgnCtxGopContain_t *pstGopContainCfg = pstRgnCtxCfg->pstCtxContainCfg;

    HalGopSetStretchWindowSize(pstRgnCtxCfg, &pstGopContainCfg->stStretchSrcWinCfg,
                               &pstGopContainCfg->stStretchDestWinCfg);
}

HalRgnQueryRet_e HalRgnIfGetGopGwinPixelFormat(void *pCtx, void *pCfg)
{
    HalRgnQueryRet_e           enRet             = E_HAL_RGN_QUERY_RET_OK;
    DrvRgnCtxConfig_t *        pstRgnCtxCfg      = pCtx;
    DrvRgnCtxGopContain_t *    pstGopContainCfg  = pstRgnCtxCfg->pstCtxContainCfg;
    MhalRgnGopGwinPixelFmtConfig_t *pstCfg = pCfg;
    DrvRgnCtxGopGwinContain_t *pstGwinContainCfg = &pstGopContainCfg->pstGwinContain[pstCfg->u32GwinId];

    pstGwinContainCfg->enPixelFormat = pstCfg->ePixelFormat;
    if (HalRgnIfGopCheckProcCtxChange(pstRgnCtxCfg))
    {
        enRet = E_HAL_RGN_QUERY_RET_NONEED;
    }
    return enRet;
}

void HalRgnIfSetGopGwinPixelFormat(void *pCtx, void *pCfg)
{
    DrvRgnCtxConfig_t *pstRgnCtxCfg = pCtx;
    MhalRgnGopGwinPixelFmtConfig_t *pstCfg = pCfg;

    HalGopSetGwinSrcFmt(pstRgnCtxCfg, pstCfg->u32GwinId, pstCfg->ePixelFormat);
}

HalRgnQueryRet_e HalRgnIfGetGopGwinWidnow(void *pCtx, void *pCfg)
{
    HalRgnQueryRet_e           enRet             = E_HAL_RGN_QUERY_RET_OK;
    DrvRgnCtxConfig_t *        pstRgnCtxCfg      = pCtx;
    DrvRgnCtxGopContain_t *    pstGopContainCfg  = pstRgnCtxCfg->pstCtxContainCfg;
    MhalRgnGopGwinWinConfig_t *pstCfg = pCfg;
    DrvRgnCtxGopGwinContain_t *pstGwinContainCfg = &pstGopContainCfg->pstGwinContain[pstCfg->u32GwinId];

    pstGwinContainCfg->u32Stride = pstCfg->u32Stride;
    memcpy(&pstGwinContainCfg->stWinCfg, &pstCfg->tWinCfg, sizeof(MhalRgnWindowConfig_t));
    if (HalRgnIfGopCheckProcCtxChange(pstRgnCtxCfg))
    {
        enRet = E_HAL_RGN_QUERY_RET_NONEED;
    }
    return enRet;
}

void HalRgnIfSetGopGwinWidnow(void *pCtx, void *pCfg)
{
    DrvRgnCtxConfig_t *pstRgnCtxCfg = pCtx;
    DrvRgnCtxGopContain_t *pstGopContainCfg = pstRgnCtxCfg->pstCtxContainCfg;
    MhalRgnGopGwinWinConfig_t *pstCfg = pCfg;
    DrvRgnCtxGopGwinContain_t *pstGwinContainCfg = &pstGopContainCfg->pstGwinContain[pstCfg->u32GwinId];

    HalGopSetGwinSize(pstRgnCtxCfg, pstCfg->u32GwinId, &pstCfg->tWinCfg, pstGwinContainCfg->enPixelFormat);
    HalGopSetGwinMemPitch(pstRgnCtxCfg, pstCfg->u32GwinId, pstCfg->u32Stride);
}

HalRgnQueryRet_e HalRgnIfGetGopGwinBuffer(void *pCtx, void *pCfg)
{
    HalRgnQueryRet_e           enRet             = E_HAL_RGN_QUERY_RET_OK;
    DrvRgnCtxConfig_t *        pstRgnCtxCfg      = pCtx;
    DrvRgnCtxGopContain_t *    pstGopContainCfg  = pstRgnCtxCfg->pstCtxContainCfg;
    MhalRgnGopGwinBufferConfig_t *pstCfg = pCfg;
    DrvRgnCtxGopGwinContain_t *pstGwinContainCfg = &pstGopContainCfg->pstGwinContain[pstCfg->u32GwinId];

    pstGwinContainCfg->u64PhyAddr = pstCfg->phyAddr;
    pstGwinContainCfg->u16XOffset = pstCfg->u16Xoffset;
    if (HalRgnIfGopCheckProcCtxChange(pstRgnCtxCfg))
    {
        enRet = E_HAL_RGN_QUERY_RET_NONEED;
    }
    return enRet;
}

inline void HalRgnIfSetGopGwinBuffer(void *pCtx, void *pCfg)
{
    DrvRgnCtxConfig_t *pstRgnCtxCfg = pCtx;
    DrvRgnCtxGopContain_t *pstGopContainCfg = pstRgnCtxCfg->pstCtxContainCfg;
    MhalRgnGopGwinBufferConfig_t *pstCfg = pCfg;

    HalGopUpdateBase(pstRgnCtxCfg, pstCfg->u32GwinId, pstCfg->phyAddr);
    if (pstGopContainCfg->enType != E_MHAL_RGN_GOP_TYPE_DISP_UI)
    {
        HalGopUpdateBaseXoffset(pstRgnCtxCfg, pstCfg->u32GwinId, pstCfg->u16Xoffset);
    }
}

HalRgnQueryRet_e HalRgnIfGetGopGwinOnOff(void *pCtx, void *pCfg)
{
    HalRgnQueryRet_e           enRet             = E_HAL_RGN_QUERY_RET_OK;
    DrvRgnCtxConfig_t *        pstRgnCtxCfg      = pCtx;
    DrvRgnCtxGopContain_t *    pstGopContainCfg  = pstRgnCtxCfg->pstCtxContainCfg;
    MhalRgnGopGwinOnOffConfig_t *pstCfg = pCfg;
    DrvRgnCtxGopGwinContain_t *pstGwinContainCfg = &pstGopContainCfg->pstGwinContain[pstCfg->u32GwinId];

    pstGwinContainCfg->bEn = pstCfg->bEn;
    if (pstCfg->bEn)
    {
        pstGopContainCfg->u8GwinEnCnt |= 1 << pstCfg->u32GwinId;
    }
    else
    {
        pstGopContainCfg->u8GwinEnCnt &= ~(1 << pstCfg->u32GwinId);
    }
    if (HalRgnIfGopCheckProcCtxChange(pstRgnCtxCfg))
    {
        enRet = E_HAL_RGN_QUERY_RET_NONEED;
    }
    return enRet;
}

inline void HalRgnIfSetGopGwinOnOff(void *pCtx, void *pCfg)
{
    DrvRgnCtxConfig_t *pstRgnCtxCfg = pCtx;
    DrvRgnCtxGopContain_t *pstGopContainCfg = pstRgnCtxCfg->pstCtxContainCfg;
    MhalRgnGopGwinOnOffConfig_t *pstCfg = pCfg;

    if (pstCfg->bEn)
    {
        HalGopSetEnableGwin(pstRgnCtxCfg, pstCfg->u32GwinId, 1);
        if (pstGopContainCfg->u8GwinEnCnt)
        {
            HalGopOsdEnable(pstRgnCtxCfg, 1);
        }
    }
    else
    {
        if (!pstGopContainCfg->u8GwinEnCnt)
        {
            HalGopOsdEnable(pstRgnCtxCfg, 0);
        }
        HalGopSetEnableGwin(pstRgnCtxCfg, pstCfg->u32GwinId, 0);
    }
}

HalRgnQueryRet_e HalRgnIfGetGopGwinAlpha(void *pCtx, void *pCfg)
{
    HalRgnQueryRet_e           enRet             = E_HAL_RGN_QUERY_RET_OK;
    DrvRgnCtxConfig_t *        pstRgnCtxCfg      = pCtx;
    DrvRgnCtxGopContain_t *    pstGopContainCfg  = pstRgnCtxCfg->pstCtxContainCfg;
    MhalRgnGopGwinAlphaConfig_t *pstCfg = pCfg;
    DrvRgnCtxGopGwinContain_t *pstGwinContainCfg = &pstGopContainCfg->pstGwinContain[pstCfg->u32GwinId];

    pstGwinContainCfg->enAlphaType     = pstCfg->eAlphaType;
    pstGwinContainCfg->u8ConstAlphaVal = pstCfg->u8ConstAlphaVal;
    if (HalRgnIfGopCheckProcCtxChange(pstRgnCtxCfg))
    {
        enRet = E_HAL_RGN_QUERY_RET_NONEED;
    }
    return enRet;
}

void HalRgnIfSetGopGwinAlpha(void *pCtx, void *pCfg)
{
    DrvRgnCtxConfig_t *pstRgnCtxCfg = pCtx;
    MhalRgnGopGwinAlphaConfig_t *pstCfg = pCfg;

    HalGopSetAlphaBlending(pstRgnCtxCfg, pstCfg->u32GwinId, pstCfg->eAlphaType,
                           pstCfg->u8ConstAlphaVal);
}

HalRgnQueryRet_e HalRgnIfGetGopGwinArgb1555Alpha(void *pCtx, void *pCfg)
{
    HalRgnQueryRet_e           enRet             = E_HAL_RGN_QUERY_RET_OK;
    DrvRgnCtxConfig_t *        pstRgnCtxCfg      = pCtx;
    DrvRgnCtxGopContain_t *    pstGopContainCfg  = pstRgnCtxCfg->pstCtxContainCfg;
    MhalRgnGopGwinArgb1555AlphaConfig_t *pstCfg = pCfg;
    DrvRgnCtxGopGwinContain_t *pstGwinContainCfg = &pstGopContainCfg->pstGwinContain[pstCfg->u32GwinId];

    if (pstGopContainCfg->enType == E_MHAL_RGN_GOP_TYPE_DISP_UI)
    {
        return E_HAL_RGN_QUERY_RET_CFGERR;
    }
    pstGwinContainCfg->au8Argb1555AlphaVal[pstCfg->eAlphaType] = pstCfg->u8AlphaVal;
    if (HalRgnIfGopCheckProcCtxChange(pstRgnCtxCfg))
    {
        enRet = E_HAL_RGN_QUERY_RET_NONEED;
    }
    return enRet;
}

void HalRgnIfSetGopGwinArgb1555Alpha(void *pCtx, void *pCfg)
{
    DrvRgnCtxConfig_t *pstRgnCtxCfg = pCtx;
    MhalRgnGopGwinArgb1555AlphaConfig_t *pstCfg = pCfg;

    HalGopSetArgb1555Alpha(pstRgnCtxCfg, pstCfg->u32GwinId, pstCfg->eAlphaType,
                           pstCfg->u8AlphaVal);
}

inline HalRgnQueryRet_e HalRgnIfGetGopProcess(void *pCtx, void *pCfg)
{
    return E_HAL_RGN_QUERY_RET_OK;
}

void HalRgnIfSetGopProcess(void *pCtx, void *pCfg)
{
    DrvRgnCtxConfig_t *pstRgnCtxCfg = pCtx;
    DrvRgnCtxGopContain_t *pstGopContainCfg = pstRgnCtxCfg->pstCtxContainCfg;

    HalGopWriteDoubleBuffer(pstRgnCtxCfg);
    if (pstGopContainCfg->enType == E_MHAL_RGN_GOP_TYPE_VENC || pstGopContainCfg->enType == E_MHAL_RGN_GOP_TYPE_JPE)
    {
        HalGopSetSwReset(pstRgnCtxCfg, 1);
        HalGopSetSwReset(pstRgnCtxCfg, 0);
        HalGopSetEncVsTrig(pstRgnCtxCfg);
    }
    HalRgnUtilRegisterUpdate(&pstRgnCtxCfg->stCmdqContain);
}

HalRgnQueryRet_e HalRgnIfGetGopEncMode(void *pCtx, void *pCfg)
{
    HalRgnQueryRet_e           enRet             = E_HAL_RGN_QUERY_RET_OK;
    DrvRgnCtxConfig_t *        pstRgnCtxCfg      = pCtx;
    DrvRgnCtxGopContain_t *    pstGopContainCfg  = pstRgnCtxCfg->pstCtxContainCfg;
    MhalRgnGopEncFormatConfig_t *pstCfg = pCfg;

    if (pstGopContainCfg->enType != E_MHAL_RGN_GOP_TYPE_VENC && pstGopContainCfg->enType != E_MHAL_RGN_GOP_TYPE_JPE)
    {
        return E_HAL_RGN_QUERY_RET_CFGERR;
    }
    pstGopContainCfg->enEncMode = pstCfg->eEncMode;
    if (HalRgnIfGopCheckProcCtxChange(pstRgnCtxCfg))
    {
        enRet = E_HAL_RGN_QUERY_RET_NONEED;
    }
    return enRet;
}

void HalRgnIfSetGopEncMode(void *pCtx, void *pCfg)
{
    DrvRgnCtxConfig_t *pstRgnCtxCfg = pCtx;
    DrvRgnCtxGopContain_t *pstGopContainCfg = pstRgnCtxCfg->pstCtxContainCfg;

    HalGopSetEncMode(pstRgnCtxCfg, pstGopContainCfg->enEncMode);
}

HalRgnQueryRet_e HalRgnIfGetGopPaletteTbl(void *pCtx, void *pCfg)
{
    return E_HAL_RGN_QUERY_RET_OK;
}

void HalRgnIfSetGopPaletteTbl(void *pCtx, void *pCfg)
{
    DrvRgnCtxConfig_t *           pstRgnCtxCfg     = pCtx;
    MhalRgnGopPaletteTblConfig_t *pstPaletteTblCfg = pCfg;
    u8                            bEn;

    bEn = DrvRgnOsSetGopClkEnable(pstRgnCtxCfg);
    HalGopSetPaletteTbl(pstRgnCtxCfg, pstPaletteTblCfg);
    DrvRgnOsSetGopClkDisable(pstRgnCtxCfg, bEn);
}

inline HalRgnQueryRet_e HalRgnIfGetCoverInit(void *pCtx, void *pCfg)
{
    DrvRgnCtxConfig_t *      pstRgnCtxCfg       = pCtx;
    DrvRgnCtxCoverContain_t *pstCoverContainCfg = pstRgnCtxCfg->pstCtxContainCfg;

    HalRgnIfCoverInitVariable(pstCoverContainCfg);
    return E_HAL_RGN_QUERY_RET_OK;
}

inline void HalRgnIfSetCoverInit(void *pCtx, void *pCfg)
{
    HalRgnIfCoverInitHw(pCtx);
}

HalRgnQueryRet_e HalRgnIfGetCoverDeInit(void *pCtx, void *pCfg)
{
    DrvRgnCtxConfig_t *      pstRgnCtxCfg       = pCtx;
    DrvRgnCtxCoverContain_t *pstCoverContainCfg = pstRgnCtxCfg->pstCtxContainCfg;

    HalRgnIfCoverInitVariable(pstCoverContainCfg);
    return E_HAL_RGN_QUERY_RET_OK;
}

void HalRgnIfSetCoverDeInit(void *pCtx, void *pCfg)
{
    HalRgnIfCoverInitHw(pCtx);
}

HalRgnQueryRet_e HalRgnIfGetCoverCmdq(void *pCtx, void *pCfg)
{
    DrvRgnCtxConfig_t *  pstRgnCtxCfg = pCtx;
    MhalRgnCmdqConfig_t *pstCmdqCfg   = pCfg;

    pstRgnCtxCfg->stCmdqContain.pstCmdqInf = pstCmdqCfg->ptCmdqInf;
    return E_HAL_RGN_QUERY_RET_OK;
}

void HalRgnIfSetCoverCmdq(void *pCtx, void *pCfg)
{
}

HalRgnQueryRet_e HalRgnIfGetCoverColor(void *pCtx, void *pCfg)
{
    HalRgnQueryRet_e          enRet              = E_HAL_RGN_QUERY_RET_OK;
    DrvRgnCtxConfig_t *       pstRgnCtxCfg       = pCtx;
    DrvRgnCtxCoverContain_t * pstCoverContainCfg = pstRgnCtxCfg->pstCtxContainCfg;
    MhalRgnCoverColorConfig_t *pstColorCfg       = pCfg;

    if (pstCoverContainCfg->pstWinContain[pstColorCfg->u32WinId].u32Color == pstColorCfg->u32Color)
    {
        enRet = E_HAL_RGN_QUERY_RET_NONEED;
    }
    else
    {
        pstCoverContainCfg->pstWinContain[pstColorCfg->u32WinId].u32Color = pstColorCfg->u32Color;
    }
    return enRet;
}

void HalRgnIfSetCoverColor(void *pCtx, void *pCfg)
{
    DrvRgnCtxConfig_t *        pstRgnCtxCfg = pCtx;
    MhalRgnCoverColorConfig_t *pstColorCfg  = pCfg;
    u8                         u8R, u8G, u8B;

    u8R = pstColorCfg->u32Color >> 16;
    u8G = pstColorCfg->u32Color >> 8;
    u8B = pstColorCfg->u32Color;
    HalCoverSetColor(pstRgnCtxCfg, pstColorCfg->u32WinId, u8R, u8G, u8B);
}

HalRgnQueryRet_e HalRgnIfGetCoverWindow(void *pCtx, void *pCfg)
{
    HalRgnQueryRet_e            enRet              = E_HAL_RGN_QUERY_RET_OK;
    DrvRgnCtxConfig_t *         pstRgnCtxCfg       = pCtx;
    DrvRgnCtxCoverContain_t *   pstCoverContainCfg = pstRgnCtxCfg->pstCtxContainCfg;
    MhalRgnCoverWindowConfig_t *pstWinCfg          = pCfg;
    DrvRgnCtxCoverWinContain_t *pstWinContain      = &pstCoverContainCfg->pstWinContain[pstWinCfg->u32WinId];

    if (pstWinContain->stWinCfg.u16X == pstWinCfg->tWinCfg.u16X && pstWinContain->stWinCfg.u16Y == pstWinCfg->tWinCfg.u16Y
        && pstWinContain->stWinCfg.u16Width == pstWinCfg->tWinCfg.u16Width
        && pstWinContain->stWinCfg.u16Height == pstWinCfg->tWinCfg.u16Height)
    {
        enRet = E_HAL_RGN_QUERY_RET_NONEED;
    }
    else
    {
        pstWinContain->stWinCfg.u16X      = pstWinCfg->tWinCfg.u16X;
        pstWinContain->stWinCfg.u16Y      = pstWinCfg->tWinCfg.u16Y;
        pstWinContain->stWinCfg.u16Width  = pstWinCfg->tWinCfg.u16Width;
        pstWinContain->stWinCfg.u16Height = pstWinCfg->tWinCfg.u16Height;
    }
    return enRet;
}

void HalRgnIfSetCoverWindow(void *pCtx, void *pCfg)
{
    DrvRgnCtxConfig_t *         pstRgnCtxCfg = pCtx;
    MhalRgnCoverWindowConfig_t *pstWinCfg    = pCfg;

    HalCoverSetWindowSize(pstRgnCtxCfg, pstWinCfg->u32WinId, &pstWinCfg->tWinCfg);
}

HalRgnQueryRet_e HalRgnIfGetCoverOnOff(void *pCtx, void *pCfg)
{
    HalRgnQueryRet_e           enRet              = E_HAL_RGN_QUERY_RET_OK;
    DrvRgnCtxConfig_t *        pstRgnCtxCfg       = pCtx;
    DrvRgnCtxCoverContain_t *  pstCoverContainCfg = pstRgnCtxCfg->pstCtxContainCfg;
    MhalRgnCoverOnOffConfig_t *pstOnOffCfg        = pCfg;

    if (pstCoverContainCfg->pstWinContain[pstOnOffCfg->u32WinId].bEn == pstOnOffCfg->bEn)
    {
        enRet = E_HAL_RGN_QUERY_RET_NONEED;
    }
    else
    {
        pstCoverContainCfg->pstWinContain[pstOnOffCfg->u32WinId].bEn = pstOnOffCfg->bEn;
    }
    return enRet;
}

void HalRgnIfSetCoverOnOff(void *pCtx, void *pCfg)
{
    DrvRgnCtxConfig_t *        pstRgnCtxCfg = pCtx;
    MhalRgnCoverOnOffConfig_t *pstOnOffCfg  = pCfg;

    HalCoverSetEnableWin(pstRgnCtxCfg, pstOnOffCfg->u32WinId, pstOnOffCfg->bEn);
}

HalRgnQueryRet_e HalRgnIfGetCoverProcess(void *pCtx, void *pCfg)
{
    return E_HAL_RGN_QUERY_RET_OK;
}

void HalRgnIfSetCoverProcess(void *pCtx, void *pCfg)
{
    DrvRgnCtxConfig_t *pstRgnCtxCfg = pCtx;

    HalRgnUtilRegisterUpdate(&pstRgnCtxCfg->stCmdqContain);
}

HalRgnQueryRet_e HalRgnIfGetCoverInfo(void *pCtx, void *pCfg)
{
    HalRgnQueryRet_e         enRet      = E_HAL_RGN_QUERY_RET_OK;
    HalRgnCoverInfoConfig_t *pstInfoCfg = pCfg;

    switch (pstInfoCfg->enInfoType)
    {
        case E_HAL_RGN_COVER_INFO_TYPE_HW_COUNT:
            HalRgnIfCoverGetHwCount(pstInfoCfg);
            break;
        case E_HAL_RGN_COVER_INFO_TYPE_HW_WIN_COUNT:
            HalRgnIfCoverGetHwWinCount(pstInfoCfg);
            break;
        default:
            enRet = E_HAL_RGN_QUERY_RET_CFGERR;
            break;
    }
    return enRet;
}

void HalRgnIfSetCoverInfo(void *pCtx, void *pCfg)
{
}

u8 HalRgnIfInit(void)
{
    static u8 sbInit = 0;

    if (!sbInit)
    {
        memset(g_astRgnCbTbl, 0, sizeof(g_astRgnCbTbl));
        sbInit = 1;
    }
    g_astRgnCbTbl[E_HAL_RGN_QUERY_GOP_INFO].pGetFunc = HalRgnIfGetGopInfo;
    g_astRgnCbTbl[E_HAL_RGN_QUERY_GOP_INFO].pSetFunc = HalRgnIfSetGopInfo;
    g_astRgnCbTbl[E_HAL_RGN_QUERY_GOP_INFO].u16CfgSize = sizeof(HalRgnGopInfoConfig_t);
    g_astRgnCbTbl[E_HAL_RGN_QUERY_GOP_CREATE].pGetFunc = HalRgnIfGetGopCreate;
    g_astRgnCbTbl[E_HAL_RGN_QUERY_GOP_CREATE].pSetFunc = HalRgnIfSetGopCreate;
    g_astRgnCbTbl[E_HAL_RGN_QUERY_GOP_CREATE].u16CfgSize = 0;
    g_astRgnCbTbl[E_HAL_RGN_QUERY_GOP_DESTORY].pGetFunc = HalRgnIfGetGopDestory;
    g_astRgnCbTbl[E_HAL_RGN_QUERY_GOP_DESTORY].pSetFunc = HalRgnIfSetGopDestory;
    g_astRgnCbTbl[E_HAL_RGN_QUERY_GOP_DESTORY].u16CfgSize = 0;
    g_astRgnCbTbl[E_HAL_RGN_QUERY_GOP_ACTIVE].pGetFunc = HalRgnIfGetGopActive;
    g_astRgnCbTbl[E_HAL_RGN_QUERY_GOP_ACTIVE].pSetFunc = HalRgnIfSetGopActive;
    g_astRgnCbTbl[E_HAL_RGN_QUERY_GOP_ACTIVE].u16CfgSize = 0;
    g_astRgnCbTbl[E_HAL_RGN_QUERY_GOP_DEACTIVE].pGetFunc = HalRgnIfGetGopDeActive;
    g_astRgnCbTbl[E_HAL_RGN_QUERY_GOP_DEACTIVE].pSetFunc = HalRgnIfSetGopDeActive;
    g_astRgnCbTbl[E_HAL_RGN_QUERY_GOP_DEACTIVE].u16CfgSize = 0;
    g_astRgnCbTbl[E_HAL_RGN_QUERY_GOP_CMDQ].pGetFunc = HalRgnIfGetGopCmdq;
    g_astRgnCbTbl[E_HAL_RGN_QUERY_GOP_CMDQ].pSetFunc = HalRgnIfSetGopCmdq;
    g_astRgnCbTbl[E_HAL_RGN_QUERY_GOP_CMDQ].u16CfgSize = sizeof(MhalRgnCmdqConfig_t);
    g_astRgnCbTbl[E_HAL_RGN_QUERY_GOP_COLORKEY].pGetFunc = HalRgnIfGetGopColorKey;
    g_astRgnCbTbl[E_HAL_RGN_QUERY_GOP_COLORKEY].pSetFunc = HalRgnIfSetGopColorKey;
    g_astRgnCbTbl[E_HAL_RGN_QUERY_GOP_COLORKEY].u16CfgSize = sizeof(MhalRgnGopColorKeyConfig_t);
    g_astRgnCbTbl[E_HAL_RGN_QUERY_GOP_STRETCHWINDOW].pGetFunc = HalRgnIfGetGopStretchWidnow;
    g_astRgnCbTbl[E_HAL_RGN_QUERY_GOP_STRETCHWINDOW].pSetFunc = HalRgnIfSetGopStretchWindow;
    g_astRgnCbTbl[E_HAL_RGN_QUERY_GOP_STRETCHWINDOW].u16CfgSize = sizeof(MhalRgnGopStretchWinConfig_t);
    g_astRgnCbTbl[E_HAL_RGN_QUERY_GOP_GWIN_PIXELFORMAT].pGetFunc = HalRgnIfGetGopGwinPixelFormat;
    g_astRgnCbTbl[E_HAL_RGN_QUERY_GOP_GWIN_PIXELFORMAT].pSetFunc = HalRgnIfSetGopGwinPixelFormat;
    g_astRgnCbTbl[E_HAL_RGN_QUERY_GOP_GWIN_PIXELFORMAT].u16CfgSize = sizeof(MhalRgnGopGwinPixelFmtConfig_t);
    g_astRgnCbTbl[E_HAL_RGN_QUERY_GOP_GWIN_WINDOW].pGetFunc = HalRgnIfGetGopGwinWidnow;
    g_astRgnCbTbl[E_HAL_RGN_QUERY_GOP_GWIN_WINDOW].pSetFunc = HalRgnIfSetGopGwinWidnow;
    g_astRgnCbTbl[E_HAL_RGN_QUERY_GOP_GWIN_WINDOW].u16CfgSize = sizeof(MhalRgnGopGwinWinConfig_t);
    g_astRgnCbTbl[E_HAL_RGN_QUERY_GOP_GWIN_BUFFER].pGetFunc = HalRgnIfGetGopGwinBuffer;
    g_astRgnCbTbl[E_HAL_RGN_QUERY_GOP_GWIN_BUFFER].pSetFunc = HalRgnIfSetGopGwinBuffer;
    g_astRgnCbTbl[E_HAL_RGN_QUERY_GOP_GWIN_BUFFER].u16CfgSize = sizeof(MhalRgnGopGwinBufferConfig_t);
    g_astRgnCbTbl[E_HAL_RGN_QUERY_GOP_GWIN_ONOFF].pGetFunc = HalRgnIfGetGopGwinOnOff;
    g_astRgnCbTbl[E_HAL_RGN_QUERY_GOP_GWIN_ONOFF].pSetFunc = HalRgnIfSetGopGwinOnOff;
    g_astRgnCbTbl[E_HAL_RGN_QUERY_GOP_GWIN_ONOFF].u16CfgSize = sizeof(MhalRgnGopGwinOnOffConfig_t);
    g_astRgnCbTbl[E_HAL_RGN_QUERY_GOP_GWIN_ALPHA].pGetFunc = HalRgnIfGetGopGwinAlpha;
    g_astRgnCbTbl[E_HAL_RGN_QUERY_GOP_GWIN_ALPHA].pSetFunc = HalRgnIfSetGopGwinAlpha;
    g_astRgnCbTbl[E_HAL_RGN_QUERY_GOP_GWIN_ALPHA].u16CfgSize = sizeof(MhalRgnGopGwinAlphaConfig_t);
    g_astRgnCbTbl[E_HAL_RGN_QUERY_GOP_GWIN_ARGB1555_ALPHA].pGetFunc = HalRgnIfGetGopGwinArgb1555Alpha;
    g_astRgnCbTbl[E_HAL_RGN_QUERY_GOP_GWIN_ARGB1555_ALPHA].pSetFunc = HalRgnIfSetGopGwinArgb1555Alpha;
    g_astRgnCbTbl[E_HAL_RGN_QUERY_GOP_GWIN_ARGB1555_ALPHA].u16CfgSize = sizeof(MhalRgnGopGwinArgb1555AlphaConfig_t);
    g_astRgnCbTbl[E_HAL_RGN_QUERY_GOP_PROCESS].pGetFunc = HalRgnIfGetGopProcess;
    g_astRgnCbTbl[E_HAL_RGN_QUERY_GOP_PROCESS].pSetFunc = HalRgnIfSetGopProcess;
    g_astRgnCbTbl[E_HAL_RGN_QUERY_GOP_PROCESS].u16CfgSize = 0;
    g_astRgnCbTbl[E_HAL_RGN_QUERY_GOP_ENC_MODE].pGetFunc = HalRgnIfGetGopEncMode;
    g_astRgnCbTbl[E_HAL_RGN_QUERY_GOP_ENC_MODE].pSetFunc = HalRgnIfSetGopEncMode;
    g_astRgnCbTbl[E_HAL_RGN_QUERY_GOP_ENC_MODE].u16CfgSize = sizeof(MhalRgnGopEncFormatConfig_t);
    g_astRgnCbTbl[E_HAL_RGN_QUERY_GOP_PALETTE_TBL].pGetFunc = HalRgnIfGetGopPaletteTbl;
    g_astRgnCbTbl[E_HAL_RGN_QUERY_GOP_PALETTE_TBL].pSetFunc = HalRgnIfSetGopPaletteTbl;
    g_astRgnCbTbl[E_HAL_RGN_QUERY_GOP_PALETTE_TBL].u16CfgSize = sizeof(MhalRgnGopPaletteTblConfig_t);
    g_astRgnCbTbl[E_HAL_RGN_QUERY_COVER_INIT].pGetFunc = HalRgnIfGetCoverInit;
    g_astRgnCbTbl[E_HAL_RGN_QUERY_COVER_INIT].pSetFunc = HalRgnIfSetCoverInit;
    g_astRgnCbTbl[E_HAL_RGN_QUERY_COVER_INIT].u16CfgSize = 0;
    g_astRgnCbTbl[E_HAL_RGN_QUERY_COVER_DEINIT].pGetFunc = HalRgnIfGetCoverDeInit;
    g_astRgnCbTbl[E_HAL_RGN_QUERY_COVER_DEINIT].pSetFunc = HalRgnIfSetCoverDeInit;
    g_astRgnCbTbl[E_HAL_RGN_QUERY_COVER_DEINIT].u16CfgSize = 0;
    g_astRgnCbTbl[E_HAL_RGN_QUERY_COVER_CMDQ].pGetFunc = HalRgnIfGetCoverCmdq;
    g_astRgnCbTbl[E_HAL_RGN_QUERY_COVER_CMDQ].pSetFunc = HalRgnIfSetCoverCmdq;
    g_astRgnCbTbl[E_HAL_RGN_QUERY_COVER_CMDQ].u16CfgSize = sizeof(MhalRgnCmdqConfig_t);
    g_astRgnCbTbl[E_HAL_RGN_QUERY_COVER_COLOR].pGetFunc = HalRgnIfGetCoverColor;
    g_astRgnCbTbl[E_HAL_RGN_QUERY_COVER_COLOR].pSetFunc = HalRgnIfSetCoverColor;
    g_astRgnCbTbl[E_HAL_RGN_QUERY_COVER_COLOR].u16CfgSize = sizeof(MhalRgnCoverColorConfig_t);
    g_astRgnCbTbl[E_HAL_RGN_QUERY_COVER_WINDOW].pGetFunc = HalRgnIfGetCoverWindow;
    g_astRgnCbTbl[E_HAL_RGN_QUERY_COVER_WINDOW].pSetFunc = HalRgnIfSetCoverWindow;
    g_astRgnCbTbl[E_HAL_RGN_QUERY_COVER_WINDOW].u16CfgSize = sizeof(MhalRgnCoverWindowConfig_t);
    g_astRgnCbTbl[E_HAL_RGN_QUERY_COVER_ONOFF].pGetFunc = HalRgnIfGetCoverOnOff;
    g_astRgnCbTbl[E_HAL_RGN_QUERY_COVER_ONOFF].pSetFunc = HalRgnIfSetCoverOnOff;
    g_astRgnCbTbl[E_HAL_RGN_QUERY_COVER_ONOFF].u16CfgSize = sizeof(MhalRgnCoverOnOffConfig_t);
    g_astRgnCbTbl[E_HAL_RGN_QUERY_COVER_PROCESS].pGetFunc = HalRgnIfGetCoverProcess;
    g_astRgnCbTbl[E_HAL_RGN_QUERY_COVER_PROCESS].pSetFunc = HalRgnIfSetCoverProcess;
    g_astRgnCbTbl[E_HAL_RGN_QUERY_COVER_PROCESS].u16CfgSize = 0;
    g_astRgnCbTbl[E_HAL_RGN_QUERY_COVER_INFO].pGetFunc = HalRgnIfGetCoverInfo;
    g_astRgnCbTbl[E_HAL_RGN_QUERY_COVER_INFO].pSetFunc = HalRgnIfSetCoverInfo;
    g_astRgnCbTbl[E_HAL_RGN_QUERY_COVER_INFO].u16CfgSize = sizeof(HalRgnCoverInfoConfig_t);
    return 1;
}

u8 HalRgnIfQuery(void *pCtx, void *pCfg)
{
    u8 bRet = 0;

    if (pCfg)
    {
        bRet = HalRgnIfGetCallBack(pCtx, pCfg);
    }
    return bRet;
}
