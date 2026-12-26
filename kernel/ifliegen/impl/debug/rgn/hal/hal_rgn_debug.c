#include <linux/kernel.h>
#include "cam_os_wrapper.h"
#include "mi_sys_datatype.h"
#include "mi_rgn_datatype.h"
#include "mi_sys_internal.h"
#include "mi_common_internal.h"
#include "mi_rgn_datatype_internal.h"
#include "mhal_rgn_datatype.h"
#include "mi_debug.h"
#include "mi_debug_util.h"
#include "hal_debug.h"

#define GOP_LINE_LEN     64
#define GOP_IRQ_NAME_LEN 32

extern mi_rgn_ModRefOpsParam_t **gp_stRgnModRefDbgParam;

typedef struct
{
    struct CamOsListHead_t stList;
    MHAL_RGN_TargetType_e eTargetType;
    MI_U8 u8Id;
    MI_U32 u32IrqNum;
    char szIrqName[GOP_IRQ_NAME_LEN];
    MHAL_RGN_GopIrqConfig_t stIrqCfg;
    CamOsAtomic_t stIrqCnt;
} HAL_RGN_DebugGopIrq_t;

static struct CamOsListHead_t g_stGopIrqList = {&g_stGopIrqList, &g_stGopIrqList};
static CamOsTsem_t g_stGopIrqSem;

static const char *const g_apcTargetName[] = {
    [E_MHAL_RGN_TARGET_TYPE_SCL]        = "SCL",
    [E_MHAL_RGN_TARGET_TYPE_SCL_RDMA]   = "SCL_RDMA",
    [E_MHAL_RGN_TARGET_TYPE_SCL_ISP]    = "SCL_ISP",
    [E_MHAL_RGN_TARGET_TYPE_DISP_UI]    = "DISP_UI",
    [E_MHAL_RGN_TARGET_TYPE_DISP_CUR_0] = "DISP_CUR_0",
    [E_MHAL_RGN_TARGET_TYPE_DISP_CUR_1] = "DISP_CUR_1",
    [E_MHAL_RGN_TARGET_TYPE_LDC]        = "LDC",
    [E_MHAL_RGN_TARGET_TYPE_VENC]       = "VENC",
    [E_MHAL_RGN_TARGET_TYPE_JPE]        = "JPE",
    [E_MHAL_RGN_TARGET_TYPE_SCL_VEDC]   = "SCL_VDEC",
    [E_MHAL_RGN_TARGET_TYPE_SCL_DISP]   = "SCL_DISP",
};

static const struct
{
    const char *szName;
    MI_U32 u32Level;
} g_astLevel[] = {
    {"NONE", 0},      {"HAL_MHAL", 0x01}, {"HAL_IF", 0x02},  {"HAL_GOP", 0x04},
    {"HAL_MFF", 0x08}, {"HAL_CI", 0x20},   {"HAL_REG", 0x80},
};

static void _HAL_RGN_DEBUG_LevelShow(CamProcSeqFile_t *m, void *pPrivData)
{
    MI_U32 i;

    CamProcSeqPrintf(m, "------------------- RGN DBGMG ------------------- \n");
    CamProcSeqPrintf(m, "  Debug Level: 0x%08x\n", (*gp_stRgnModRefDbgParam)->pstMhalInternalApi->fpGetDebugLevel());
    for (i = 0; i < ARRAY_SIZE(g_astLevel); i++)
    {
        CamProcSeqPrintf(m, "    %20s: 0x%08x\n", g_astLevel[i].szName, g_astLevel[i].u32Level);
    }
}

static void _HAL_RGN_DEBUG_LevelWrite(char *pBuf, int nLen, void *pPrivData)
{
    char szLine[GOP_LINE_LEN];
    char *szArg = NULL;
    MI_U32 u32Level;

    MI_DEBUG_CopyLine(szLine, sizeof(szLine), pBuf, nLen);
    if (MI_DEBUG_SplitLine(szLine, &szArg, 1) != 1 || !MI_DEBUG_ParseHex(szArg, U32_MAX, &u32Level))
    {
        CamOsPrintf("[RGN-ERR] need a level in hex\n");
        return;
    }
    (*gp_stRgnModRefDbgParam)->pstMhalInternalApi->fpSetDebugLevel(u32Level);
}

static void _HAL_RGN_DEBUG_GetCap(MHAL_RGN_ChipCapOps_t *pstCapOps)
{
    CamOsMemset(pstCapOps, 0, sizeof(*pstCapOps));
    (*gp_stRgnModRefDbgParam)->pstMhalInternalApi->fpGetChipCapOps(pstCapOps);
}

static void _HAL_RGN_DEBUG_GopIrqHandler(MI_U32 u32IrqNum, void *pDevId)
{
    HAL_RGN_DebugGopIrq_t *pstIrq = pDevId;
    MHAL_RGN_ChipCapOps_t stCapOps;

    _HAL_RGN_DEBUG_GetCap(&stCapOps);
    stCapOps.fpClearGopIrq(pstIrq->eTargetType, pstIrq->u8Id, pstIrq->stIrqCfg.eType);
    if (pstIrq->stIrqCfg.eType == E_MHAL_RGN_GOP_IRQ_TYPE_ERROR)
    {
        CamOsPrintf("[RGN-WRN] Target:%d id:%d error irq\n", pstIrq->eTargetType, pstIrq->u8Id);
    }
    CamOsAtomicIncReturn(&pstIrq->stIrqCnt);
}

static void _HAL_RGN_DEBUG_MaskShow(CamProcSeqFile_t *m, void *pPrivData)
{
    CamProcSeqPrintf(m, "%s\n", (*gp_stRgnModRefDbgParam)->pstMhalInternalApi->fpGetMask() ? "true" : "false");
}

static void _HAL_RGN_DEBUG_MaskWrite(char *pBuf, int nLen, void *pPrivData)
{
    MI_U32 u32Mask;

    if (!MI_DEBUG_ReadNum(pBuf, nLen, 1, &u32Mask))
    {
        CamOsPrintf("[RGN-ERR] need 0 or 1\n");
        return;
    }
    (*gp_stRgnModRefDbgParam)->pstMhalInternalApi->fpSetMask(u32Mask);
}

static void _HAL_RGN_DEBUG_GopIrqShow(CamProcSeqFile_t *m, void *pPrivData)
{
    HAL_RGN_DebugGopIrq_t *pstIrq;
    MHAL_RGN_ChipCapOps_t stCapOps;
    MHAL_RGN_TargetType_e eType;

    _HAL_RGN_DEBUG_GetCap(&stCapOps);
    CamProcSeqPrintf(m, "------------------- GOP IRQ ------------------- \n");
    if (!stCapOps.fpIsSupportGopIrq)
    {
        CamProcSeqPrintf(m, "[RGN-ERR] RGN Unsupport Gop\n");
        return;
    }
    CamProcSeqPrintf(m, "%10s | %10s | %10s\n", "TARGET", "VALUE", "IS SUPPORT?");
    for (eType = 0; eType < E_MHAL_RGN_TARGET_TYPE_MAX; eType++)
    {
        CamProcSeqPrintf(m, "%10s | %10d | %10s\n", g_apcTargetName[eType], eType, stCapOps.fpIsSupportGopIrq(eType) ? "SUPPORT" : "UNSUPPORT");
    }
    CamProcSeqPrintf(m, "--------------- GOP IRQ ENABLE INFO ------------ \n");
    CamProcSeqPrintf(m, "%10s | %10s | %10s | %10s | %10s | %10s | %10s \n", "TARGET", "ID", "IRQNUM", "ENABLE", "IRQ TYPE", "TIMEOUT CNT", "IRQ CNt");
    CamOsTsemDown(&g_stGopIrqSem);
    CAM_OS_LIST_FOR_EACH_ENTRY(pstIrq, &g_stGopIrqList, stList)
    {
        CamProcSeqPrintf(m, "%10s | %10d | %10d | %10d | 0x%08x | %10d | %10d \n", g_apcTargetName[pstIrq->eTargetType], pstIrq->u8Id,
                         pstIrq->u32IrqNum, pstIrq->stIrqCfg.bEn, pstIrq->stIrqCfg.eType, pstIrq->stIrqCfg.u16TimeoutCnt,
                         CamOsAtomicRead(&pstIrq->stIrqCnt));
    }
    CamOsTsemUp(&g_stGopIrqSem);
}

static MI_BOOL _HAL_RGN_DEBUG_ParseGopIrq(const char *pBuf, int nLen, MHAL_RGN_TargetType_e *peTarget, MI_U8 *pu8Id, MHAL_RGN_GopIrqConfig_t *pstCfg)
{
    static const MI_U32 au32Max[] = {E_MHAL_RGN_TARGET_TYPE_MAX - 1, U8_MAX, 1, E_MHAL_RGN_GOP_IRQ_TYPE_MAX - 1, U16_MAX};
    MI_U32 au32Val[ARRAY_SIZE(au32Max)];
    char *apcArg[ARRAY_SIZE(au32Max)];
    char szLine[GOP_LINE_LEN];
    MI_U32 i;

    MI_DEBUG_CopyLine(szLine, sizeof(szLine), pBuf, nLen);
    if (MI_DEBUG_SplitLine(szLine, apcArg, ARRAY_SIZE(apcArg)) != ARRAY_SIZE(apcArg))
    {
        CamOsPrintf("[RGN-ERR] arg count don't match\n");
        return FALSE;
    }
    for (i = 0; i < ARRAY_SIZE(au32Max); i++)
    {
        if (!MI_DEBUG_ParseNum(apcArg[i], au32Max[i], &au32Val[i]))
        {
            CamOsPrintf("[RGN-ERR] %s must be a number from 0 to %u\n", apcArg[i], au32Max[i]);
            return FALSE;
        }
    }
    *peTarget              = au32Val[0];
    *pu8Id                 = au32Val[1];
    pstCfg->bEn            = au32Val[2];
    pstCfg->eType          = au32Val[3];
    pstCfg->u16TimeoutCnt  = au32Val[4];
    return TRUE;
}

static void _HAL_RGN_DEBUG_StopGopIrq(const MHAL_RGN_ChipCapOps_t *pstCapOps, HAL_RGN_DebugGopIrq_t *pstIrq)
{
    pstIrq->stIrqCfg.bEn = FALSE;
    pstCapOps->fpSetGopIrq(pstIrq->eTargetType, pstIrq->u8Id, &pstIrq->stIrqCfg);
    CamOsIrqFree(pstIrq->u32IrqNum, pstIrq);
    CAM_OS_LIST_DEL(&pstIrq->stList);
    CamOsMemRelease(pstIrq);
}

static void _HAL_RGN_DEBUG_StartGopIrq(const MHAL_RGN_ChipCapOps_t *pstCapOps, MHAL_RGN_TargetType_e eTarget, MI_U8 u8Id,
                                       MHAL_RGN_GopIrqConfig_t *pstCfg)
{
    MI_U32 u32IrqNum = pstCapOps->fpGetGopIrqNum(eTarget, u8Id);
    HAL_RGN_DebugGopIrq_t *pstIrq;

    if (!u32IrqNum)
    {
        CamOsPrintf("[RGN-ERR] Irq id %d is unavailable!\n", u32IrqNum);
        return;
    }
    pstIrq = CamOsMemCalloc(1, sizeof(*pstIrq));
    if (!pstIrq)
    {
        CamOsPrintf("[RGN-ERR] no memory\n");
        return;
    }
    pstIrq->eTargetType = eTarget;
    pstIrq->u8Id        = u8Id;
    pstIrq->u32IrqNum   = u32IrqNum;
    pstIrq->stIrqCfg    = *pstCfg;
    CamOsAtomicSet(&pstIrq->stIrqCnt, 0);
    CamOsSnprintf(pstIrq->szIrqName, sizeof(pstIrq->szIrqName), "gop_%d_%d_irq", eTarget, u8Id);
    if (CamOsIrqRequest(pstIrq->u32IrqNum, _HAL_RGN_DEBUG_GopIrqHandler, pstIrq->szIrqName, pstIrq) != CAM_OS_OK)
    {
        CamOsPrintf("[RGN-ERR] Gop irq request failed!\n");
        CamOsMemRelease(pstIrq);
        return;
    }
    CAM_OS_LIST_ADD_TAIL(&pstIrq->stList, &g_stGopIrqList);
    if (pstCapOps->fpSetGopIrq(eTarget, u8Id, pstCfg))
    {
        CamOsPrintf("[RGN-ERR] Gop irq set failed!\n");
        _HAL_RGN_DEBUG_StopGopIrq(pstCapOps, pstIrq);
    }
}

static void _HAL_RGN_DEBUG_GopIrqWrite(char *pBuf, int nLen, void *pPrivData)
{
    HAL_RGN_DebugGopIrq_t *pstIrq;
    MHAL_RGN_ChipCapOps_t stCapOps;
    MHAL_RGN_GopIrqConfig_t stCfg;
    MHAL_RGN_TargetType_e eTarget;
    MI_U8 u8Id;

    _HAL_RGN_DEBUG_GetCap(&stCapOps);
    if (!stCapOps.fpIsSupportGopIrq)
    {
        CamOsPrintf("[RGN-ERR] unsupport gop\n");
        return;
    }
    if (!_HAL_RGN_DEBUG_ParseGopIrq(pBuf, nLen, &eTarget, &u8Id, &stCfg))
    {
        return;
    }
    if (!stCapOps.fpIsSupportGopIrq(eTarget))
    {
        CamOsPrintf("[RGN-ERR] This gop does not support irq\n");
        return;
    }
    CamOsTsemDown(&g_stGopIrqSem);
    CAM_OS_LIST_FOR_EACH_ENTRY(pstIrq, &g_stGopIrqList, stList)
    {
        if (pstIrq->eTargetType == eTarget && pstIrq->u8Id == u8Id)
        {
            _HAL_RGN_DEBUG_StopGopIrq(&stCapOps, pstIrq);
            break;
        }
    }
    if (stCfg.bEn)
    {
        _HAL_RGN_DEBUG_StartGopIrq(&stCapOps, eTarget, u8Id, &stCfg);
    }
    CamOsTsemUp(&g_stGopIrqSem);
}

static const MI_DEBUG_ProcFile_t g_astRgnFile[] = {
    {"dbg", _HAL_RGN_DEBUG_LevelShow, _HAL_RGN_DEBUG_LevelWrite},
    {"gop_irq", _HAL_RGN_DEBUG_GopIrqShow, _HAL_RGN_DEBUG_GopIrqWrite},
    {"mask", _HAL_RGN_DEBUG_MaskShow, _HAL_RGN_DEBUG_MaskWrite},
};

static MI_DEBUG_ProcDir_t g_stRgnDir = MI_DEBUG_PROC_DIR(g_astRgnFile);

void HAL_RGN_Debug_Init(void)
{
    if (g_stRgnDir.pstDir)
    {
        return;
    }
    CamOsTsemInit(&g_stGopIrqSem, 1);
    MI_DEBUG_CreateFiles(&g_stRgnDir, MI_DEVICE_GetProcHalDir_Tag(E_MI_MODULE_ID_RGN));
}

void HAL_RGN_Debug_Deinit(void)
{
    HAL_RGN_DebugGopIrq_t *pstIrq;
    HAL_RGN_DebugGopIrq_t *pstNext;
    MHAL_RGN_ChipCapOps_t stCapOps;

    if (!g_stRgnDir.pstDir)
    {
        return;
    }
    MI_DEBUG_RemoveFiles(&g_stRgnDir);
    _HAL_RGN_DEBUG_GetCap(&stCapOps);
    CAM_OS_LIST_FOR_EACH_ENTRY_SAFE(pstIrq, pstNext, &g_stGopIrqList, stList)
    {
        _HAL_RGN_DEBUG_StopGopIrq(&stCapOps, pstIrq);
    }
    CamOsTsemDeinit(&g_stGopIrqSem);
}
