#include <linux/string.h>
#include "../../../../include/common/mhal_common.h"
#include "mi_common_datatype.h"
#include "../pub/mhal_vpe_common.h"
#include "../pub/mhal_vpe.h"
#include "../inc/hal_scl_common.h"
#include "../inc/hal_scl_ctx.h"
#include "cam_os_wrapper.h"
#include "../inc/hal_scl_debug.h"

#define HAL_SCL_CTX_INST_MAX      50
#define HAL_SCL_CTX_INQUIRE_CNT   1000
#define HAL_SCL_CTX_SRAM_TBL_CNT  336
#define HAL_SCL_CTX_SRAM_PORT_MAX 4
#define HAL_SCL_CTX_CMD_SIZE      8

HAL_SCL_CTX_Config_t *g_astCtxTbl;
MI_U16 g_u16CtxCnt;
CamOsTsem_t g_stSemaphore;

HAL_SCL_CTX_Config_t *HAL_SCL_CTX_Allocate(void)
{
    HAL_SCL_CTX_Config_t *pstCtx = NULL;
    MI_BOOL bRet = true;
    MI_BOOL bEmpty = false;
    MI_U32 u32InstId;
    MI_U32 u32SramTblSize = HAL_SCL_CTX_SRAM_TBL_CNT * HAL_SCL_CTX_CMD_SIZE;
    MHalVpeDmaPort_e enPortId;

    for (u32InstId = 0; u32InstId < HAL_SCL_CTX_INST_MAX; u32InstId++)
    {
        if (!g_astCtxTbl[u32InstId].bUsed)
        {
            pstCtx = &g_astCtxTbl[u32InstId];
            pstCtx->bUsed = true;
            bEmpty = true;
            break;
        }
    }

    if (!bEmpty)
    {
        HAL_SCL_ERR("[%s @ %d] Can't find empty inst\n", __FUNCTION__, 110);
        return NULL;
    }

    pstCtx->u32TblCnt = 0;
    pstCtx->pvInquireTbl = CamOsMemAlloc(HAL_SCL_CTX_INQUIRE_CNT * HAL_SCL_CTX_CMD_SIZE);
    if (!pstCtx->pvInquireTbl)
    {
        HAL_SCL_ERR("[%s @ %d] Null pointer fail!\n", __FUNCTION__, 61);
        pstCtx->bUsed = false;
        return NULL;
    }

    for (enPortId = E_MHAL_SCL_OUTPUT_PORT0; enPortId < HAL_SCL_CTX_SRAM_PORT_MAX; enPortId++)
    {
        pstCtx->apvSramTbl[enPortId] = CamOsMemAlloc(u32SramTblSize);
        pstCtx->au32SramTblCnt[enPortId] = 0;
        if (!pstCtx->apvSramTbl[enPortId])
        {
            HAL_SCL_ERR("[%s @ %d] Null pointer fail!\n", __FUNCTION__, 74);
            bRet = false;
        }
    }

    if (!bRet)
    {
        CamOsMemRelease(pstCtx->pvInquireTbl);
        pstCtx->pvInquireTbl = NULL;
        for (enPortId = E_MHAL_SCL_OUTPUT_PORT0; enPortId < HAL_SCL_CTX_SRAM_PORT_MAX; enPortId++)
        {
            if (pstCtx->apvSramTbl[enPortId])
            {
                CamOsMemRelease(pstCtx->apvSramTbl[enPortId]);
                pstCtx->apvSramTbl[enPortId] = NULL;
                pstCtx->au32SramTblCnt[enPortId] = 0;
            }
        }
        pstCtx->bUsed = false;
        return NULL;
    }

    memset(pstCtx->pvInquireTbl, 0, HAL_SCL_CTX_INQUIRE_CNT * HAL_SCL_CTX_CMD_SIZE);
    for (enPortId = E_MHAL_SCL_OUTPUT_PORT0; enPortId < HAL_SCL_CTX_SRAM_PORT_MAX; enPortId++)
    {
        memset(pstCtx->apvSramTbl[enPortId], 0, u32SramTblSize);
    }
    g_u16CtxCnt++;

    return pstCtx;
}

MI_BOOL HAL_SCL_CTX_Free(HAL_SCL_CTX_Config_t *pstCtx)
{
    MHalVpeDmaPort_e enPortId;

    pstCtx->bUsed = false;
    if (pstCtx->pvInquireTbl)
    {
        CamOsMemRelease(pstCtx->pvInquireTbl);
        pstCtx->pvInquireTbl = NULL;
    }

    for (enPortId = E_MHAL_SCL_OUTPUT_PORT0; enPortId < HAL_SCL_CTX_SRAM_PORT_MAX; enPortId++)
    {
        if (pstCtx->apvSramTbl[enPortId])
        {
            CamOsMemRelease(pstCtx->apvSramTbl[enPortId]);
            pstCtx->apvSramTbl[enPortId] = NULL;
            pstCtx->au32SramTblCnt[enPortId] = 0;
        }
    }
    g_u16CtxCnt--;

    return true;
}

HAL_SCL_CTX_LastType_e HAL_SCL_CTX_IsLastInst(HAL_SCL_CTX_Config_t *pstCtx)
{
    MI_U32 u32InstId;
    MI_U16 au16LastCnt = 0;

    if (g_u16CtxCnt == 1)
    {
        return E_HAL_SCL_CTX_LAST_TYPE_ALL;
    }

    for (u32InstId = 0; u32InstId < HAL_SCL_CTX_INST_MAX; u32InstId++)
    {
        if (g_astCtxTbl[u32InstId].bUsed && pstCtx->enHalInMode == g_astCtxTbl[u32InstId].enHalInMode)
        {
            au16LastCnt++;
        }
    }

    return (au16LastCnt == 1) ? E_HAL_SCL_CTX_LAST_TYPE_ONE : E_HAL_SCL_CTX_LAST_TYPE_NONE;
}

void HAL_SCL_CTX_Clear(HAL_SCL_CTX_Config_t *pstCtx)
{
    MHalVpeDmaPort_e enPortId;
    MI_U32 u32SramTblSize = HAL_SCL_CTX_SRAM_TBL_CNT * HAL_SCL_CTX_CMD_SIZE;

    memset(pstCtx->pvInquireTbl, 0, HAL_SCL_CTX_INQUIRE_CNT * HAL_SCL_CTX_CMD_SIZE);
    pstCtx->u32TblCnt = 0;
    for (enPortId = E_MHAL_SCL_OUTPUT_PORT0; enPortId < HAL_SCL_CTX_SRAM_PORT_MAX; enPortId++)
    {
        memset(pstCtx->apvSramTbl[enPortId], 0, u32SramTblSize);
        pstCtx->au32SramTblCnt[enPortId] = 0;
    }
}

void HAL_SCL_CTX_SetLockSemaphore(MI_BOOL bLock)
{
    if (bLock)
    {
        CamOsTsemDown(&g_stSemaphore);
    }
    else
    {
        CamOsTsemUp(&g_stSemaphore);
    }
}

void HAL_SCL_CTX_Init(void)
{
    g_astCtxTbl = CamOsMemAlloc(sizeof(HAL_SCL_CTX_Config_t) * HAL_SCL_CTX_INST_MAX);
    memset(g_astCtxTbl, 0, sizeof(HAL_SCL_CTX_Config_t) * HAL_SCL_CTX_INST_MAX);
    g_u16CtxCnt = 0;
    memset(&g_stSemaphore, 0, sizeof(g_stSemaphore));
    CamOsTsemInit(&g_stSemaphore, 1);
}

void HAL_SCL_CTX_Deinit(void)
{
    CamOsMemRelease(g_astCtxTbl);
    g_u16CtxCnt = 0;
    CamOsTsemDeinit(&g_stSemaphore);
    memset(&g_stSemaphore, 0, sizeof(g_stSemaphore));
}
