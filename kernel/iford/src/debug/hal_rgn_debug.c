#include <linux/string.h>
#include <linux/kernel.h>
#include "cam_fs_wrapper.h"
#include "cam_os_wrapper.h"
#include "mi_common_datatype.h"
#include "mi_sys_datatype.h"
#include "mi_debug.h"
#include "mhal_common.h"
#include "mhal_cmdq.h"
#include "sys/mi_sys_internal_rel.h"
#include "sys/mi_sys_internal.h"
#include "mi_rgn_datatype.h"
#include "../rgn/hal_common/mhal_rgn_datatype.h"
#include "rgn/mi_rgn_datatype_internal.h"
#include "internal/kernel/mi_common_internal.h"
#include "hal_debug.h"

extern mi_rgn_ModRefOpsParam_t **gp_stRgnModRefDbgParam;

typedef struct
{
    struct CamOsListHead_t stIrqList;
    MHAL_RGN_TargetType_e eTargetType;
    MI_U8 u8Id;
    MI_U32 u32IrqId;
    MI_U8 au8IrqName[128];
    void *pDevId;
    MHAL_RGN_GopIrqConfig_t stGopIrqCfg;
    CamOsAtomic_t stIrqCnt;
} HAL_RGN_DebugGopIrqListData_t;

typedef struct
{
    struct CamOsListHead_t stPatgenList;
    MHAL_RGN_TargetType_e eTargetType;
    MI_U8 u8Id;
    MHAL_RGN_PatternGenConfig_t stGopPatgenCfg;
} HAL_RGN_DebugPatgenListData_t;

typedef struct
{
    MI_U32 argc;
    MI_U8 *argv[8];
} HAL_RGN_DebugStrConfig_t;

static MI_BOOL g_bInitFlag;

static CamProcEntry_t *g_pstRootDir;

static struct CamOsListHead_t g_stGopIrqListHead = {.pNext = &g_stGopIrqListHead, .pPrev = &g_stGopIrqListHead};

static struct CamOsListHead_t g_stGopPatgenListHead = {.pNext = &g_stGopPatgenListHead, .pPrev = &g_stGopPatgenListHead};

static void _HAL_RGN_Debug_LevelWrite(char *pProcBuf, int nLen, void *pPrivData)
{
    char *pcEnd = NULL;

    (*gp_stRgnModRefDbgParam)->pstMhalInternalApi->fpSetDebugLevel(CamOsStrtoul(pProcBuf, &pcEnd, 16));
}

static void _HAL_RGN_Debug_GopIrqHandler(MI_U32 u32IntNum, void *priv)
{
    HAL_RGN_DebugGopIrqListData_t *pstData;
    MHAL_RGN_ChipCapOps_t stCapOps;

    CamOsMemset(&stCapOps, 0, sizeof(stCapOps));
    (*gp_stRgnModRefDbgParam)->pstMhalInternalApi->fpGetChipCapOps(&stCapOps);
    CAM_OS_LIST_FOR_EACH_ENTRY(pstData, &g_stGopIrqListHead, stIrqList)
    {
        if (pstData->u32IrqId == u32IntNum)
        {
            stCapOps.fpClearGopIrq(pstData->eTargetType, pstData->u8Id, pstData->stGopIrqCfg.eType);
            if (pstData->stGopIrqCfg.eType == 2)
            {
                CamOsPrintf("[RGN-WRN] Target:%d id:%d error irq\n", pstData->eTargetType, pstData->u8Id);
            }
            CamOsAtomicIncReturn(&pstData->stIrqCnt);
            return;
        }
    }
}

static MI_U32 _HAL_RGN_DEBUG_Split(MI_U8 **ppArr, MI_U8 *pStr, MI_U8 *pDel)
{
    MI_U32 u32Cnt = 0;
    MI_U8 *pToken;

    while ((pToken = (MI_U8 *)CamOsStrsep((char **)&pStr, (char *)pDel)) != NULL)
    {
        ppArr[u32Cnt] = pToken;
        u32Cnt++;
    }
    return u32Cnt;
}

static void _HAL_RGN_DEBUG_SplitString(MI_U8 *pStr, HAL_RGN_DebugStrConfig_t *pstStrCfg)
{
    MI_U8 au8Del[] = " ";

    pstStrCfg->argc = _HAL_RGN_DEBUG_Split(pstStrCfg->argv, pStr, au8Del);
    if (pstStrCfg->argc != 0)
    {
        pstStrCfg->argv[pstStrCfg->argc - 1][CamOsStrlen((char *)pstStrCfg->argv[pstStrCfg->argc - 1])] = 0;
    }
}

static void _HAL_RGN_Debug_LevelShow(CamProcSeqFile_t *pstProcBuf, void *pPrivData)
{
    MS_U32 stMSU32;

    CamProcSeqPrintf(pstProcBuf, "------------------- RGN DBGMG ------------------- \n");
    stMSU32 = (*gp_stRgnModRefDbgParam)->pstMhalInternalApi->fpGetDebugLevel();
    CamProcSeqPrintf(pstProcBuf, "  Debug Level: 0x%08x\n", stMSU32);
    CamProcSeqPrintf(pstProcBuf, "    %20s: 0x%08x\n", "NONE", 0);
    CamProcSeqPrintf(pstProcBuf, "    %20s: 0x%08x\n", "HAL_MHAL", 1);
    CamProcSeqPrintf(pstProcBuf, "    %20s: 0x%08x\n", "HAL_IF", 2);
    CamProcSeqPrintf(pstProcBuf, "    %20s: 0x%08x\n", "HAL_GOP", 4);
    CamProcSeqPrintf(pstProcBuf, "    %20s: 0x%08x\n", "HAL_MFF", 8);
    CamProcSeqPrintf(pstProcBuf, "    %20s: 0x%08x\n", "HAL_CI", 0x20);
    CamProcSeqPrintf(pstProcBuf, "    %20s: 0x%08x\n", "HAL_REG", 0x80);
}

static __always_inline char *_HAL_RGN_DEBUG_TargetName(MHAL_RGN_TargetType_e eTargetType)
{
    switch (eTargetType)
    {
        case E_MHAL_RGN_TARGET_TYPE_SCL:
            return "SCL";
        case E_MHAL_RGN_TARGET_TYPE_SCL_RDMA:
            return "SCL_RDMA";
        case E_MHAL_RGN_TARGET_TYPE_SCL_ISP:
            return "SCL_ISP";
        case E_MHAL_RGN_TARGET_TYPE_DISP_UI:
            return "DISP_UI";
        case E_MHAL_RGN_TARGET_TYPE_DISP_CUR_0:
            return "DISP_CUR_0";
        case E_MHAL_RGN_TARGET_TYPE_DISP_CUR_1:
            return "DISP_CUR_1";
        case E_MHAL_RGN_TARGET_TYPE_LDC:
            return "LDC";
        case E_MHAL_RGN_TARGET_TYPE_VENC:
            return "VENC";
        case E_MHAL_RGN_TARGET_TYPE_JPE:
            return "JPE";
        default:
            return "INVALID";
    }
}

static void _HAL_RGN_Debug_GopIrqShow(CamProcSeqFile_t *pstProcBuf, void *pPrivData)
{
    MHAL_RGN_ChipCapOps_t         stMhalChipCapOps = {0};
    HAL_RGN_DebugGopIrqListData_t *pstData;
    MHAL_RGN_TargetType_e         eTargetType;

    if (!gp_stRgnModRefDbgParam || !(*gp_stRgnModRefDbgParam)->pstMhalInternalApi || !(*gp_stRgnModRefDbgParam)->pstMhalInternalApi->fpGetChipCapOps)
    {
        CamOsPrintf("[RGN-ERR] fail to get chip cap.\n");
        return;
    }
    (*gp_stRgnModRefDbgParam)->pstMhalInternalApi->fpGetChipCapOps(&stMhalChipCapOps);
    CamProcSeqPrintf(pstProcBuf, "------------------- GOP IRQ ------------------- \n");
    if (!stMhalChipCapOps.fpIsSupportGopIrq)
    {
        CamProcSeqPrintf(pstProcBuf, "[RGN-ERR] RGN Unsupport Gop\n");
        return;
    }
    CamProcSeqPrintf(pstProcBuf, "%10s | %10s | %10s\n", "TARGET", "VALUE", "IS SUPPORT?");
    for (eTargetType = E_MHAL_RGN_TARGET_TYPE_SCL; eTargetType <= E_MHAL_RGN_TARGET_TYPE_JPE; eTargetType++)
    {
        CamProcSeqPrintf(pstProcBuf, "%10s | %10d | %10s\n", _HAL_RGN_DEBUG_TargetName(eTargetType), eTargetType,
                         stMhalChipCapOps.fpIsSupportGopIrq(eTargetType) ? "SUPPORT" : "UNSUPPORT");
    }
    CamProcSeqPrintf(pstProcBuf, "--------------- GOP IRQ ENABLE INFO ------------ \n");
    CamProcSeqPrintf(pstProcBuf, "%10s | %10s | %10s | %10s | %10s | %10s | %10s \n", "TARGET", "ID", "IRQNUM", "ENABLE", "IRQ TYPE", "TIMEOUT CNT",
                     "IRQ CNt");
    CAM_OS_LIST_FOR_EACH_ENTRY(pstData, &g_stGopIrqListHead, stIrqList)
    {
        CamProcSeqPrintf(pstProcBuf, "%10s | %10d | %10d | %10d | 0x%08x | %10d | %10d \n", _HAL_RGN_DEBUG_TargetName(pstData->eTargetType),
                         pstData->u8Id, pstData->u32IrqId, pstData->stGopIrqCfg.bEn, pstData->stGopIrqCfg.eType,
                         pstData->stGopIrqCfg.u16TimeoutCnt, CamOsAtomicRead(&pstData->stIrqCnt));
    }
}

static void _HAL_RGN_Debug_GopIrqWrite(char *pProcBuf, int nLen, void *pPrivData)
{
    char *pcEnd = NULL;
    MHAL_RGN_ChipCapOps_t stCapOps = {0};
    HAL_RGN_DebugStrConfig_t stStrCfg;
    MHAL_RGN_GopIrqConfig_t stIrqCfg;
    HAL_RGN_DebugGopIrqListData_t *pstData;
    MHAL_RGN_TargetType_e eTargetType;
    MI_U32 u32IrqNum;
    MI_U8 u8Id;

    if (!gp_stRgnModRefDbgParam || !(*gp_stRgnModRefDbgParam)->pstMhalInternalApi || !(*gp_stRgnModRefDbgParam)->pstMhalInternalApi->fpGetChipCapOps)
    {
        CamOsPrintf("[RGN-ERR] fail to get chip cap.\n");
        return;
    }
    (*gp_stRgnModRefDbgParam)->pstMhalInternalApi->fpGetChipCapOps(&stCapOps);
    if (!stCapOps.fpIsSupportGopIrq)
    {
        CamOsPrintf("[RGN-ERR] unsupport gop\n");
        return;
    }
    CamOsMemset(&stStrCfg, 0, sizeof(stStrCfg));
    CamOsMemset(&stIrqCfg, 0, sizeof(stIrqCfg));
    _HAL_RGN_DEBUG_SplitString((MI_U8 *)pProcBuf, &stStrCfg);
    if (stStrCfg.argc != 5)
    {
        CamOsPrintf("[RGN-ERR] arg count don't match\n");
        return;
    }
    eTargetType = CamOsStrtoul((char *)stStrCfg.argv[0], &pcEnd, 10);
    u8Id = CamOsStrtoul((char *)stStrCfg.argv[1], &pcEnd, 10);
    stIrqCfg.bEn = CamOsStrtoul((char *)stStrCfg.argv[2], &pcEnd, 10);
    stIrqCfg.eType = CamOsStrtoul((char *)stStrCfg.argv[3], &pcEnd, 16);
    stIrqCfg.u16TimeoutCnt = CamOsStrtoul((char *)stStrCfg.argv[4], &pcEnd, 10);
    if (!stCapOps.fpIsSupportGopIrq(eTargetType))
    {
        CamOsPrintf("[RGN-ERR] This gop unsupport irq\n");
        return;
    }
    u32IrqNum = stCapOps.fpGetGopIrqNum(eTargetType, u8Id);
    CAM_OS_LIST_FOR_EACH_ENTRY(pstData, &g_stGopIrqListHead, stIrqList)
    {
        if (pstData->eTargetType == eTargetType && pstData->u8Id == u8Id)
        {
            break;
        }
    }
    if (!stIrqCfg.bEn)
    {
        if (&pstData->stIrqList == &g_stGopIrqListHead)
        {
            return;
        }
        stCapOps.fpSetGopIrq(eTargetType, u8Id, &stIrqCfg);
        CamOsIrqFree(u32IrqNum, pstData->pDevId);
        CAM_OS_LIST_DEL(&pstData->stIrqList);
        CamOsMemRelease(pstData);
        return;
    }
    if (&pstData->stIrqList == &g_stGopIrqListHead)
    {
        pstData = CamOsMemAlloc(sizeof(*pstData));
        pstData->eTargetType = eTargetType;
        pstData->u8Id = u8Id;
        pstData->u32IrqId = u32IrqNum;
        CamOsAtomicSet(&pstData->stIrqCnt, 0);
        CAM_OS_LIST_ADD_TAIL(&pstData->stIrqList, &g_stGopIrqListHead);
        CamOsSprintf((char *)pstData->au8IrqName, "gop_%d_%d_irq", eTargetType, u8Id);
    }
    if (pstData->pDevId)
    {
        CamOsIrqFree(u32IrqNum, pstData->pDevId);
    }
    if (stCapOps.fpSetGopIrq(eTargetType, u8Id, &stIrqCfg) != 0)
    {
        CAM_OS_LIST_DEL(&pstData->stIrqList);
        CamOsMemRelease(pstData);
        CamOsPrintf("[RGN-ERR] Gop irq set failed!\n");
        return;
    }
    CamOsAtomicSet(&pstData->stIrqCnt, 0);
    pstData->stGopIrqCfg = stIrqCfg;
    pstData->pDevId = pstData;
    if (CamOsIrqRequest(u32IrqNum, _HAL_RGN_Debug_GopIrqHandler, (char *)pstData->au8IrqName, pstData) != CAM_OS_OK)
    {
        CAM_OS_LIST_DEL(&pstData->stIrqList);
        CamOsMemRelease(pstData);
        CamOsPrintf("[RGN-ERR] Gop irq request failed!\n");
    }
}

static void _HAL_RGN_Debug_GopPatgenShow(CamProcSeqFile_t *pstProcBuf, void *pPrivData)
{
    MHAL_RGN_ChipCapOps_t         stMhalChipCapOps = {0};
    HAL_RGN_DebugPatgenListData_t *pstData;
    MHAL_RGN_TargetType_e         eTargetType;

    (*gp_stRgnModRefDbgParam)->pstMhalInternalApi->fpGetChipCapOps(&stMhalChipCapOps);
    if (!stMhalChipCapOps.fpIsSupportGopPatgen || !stMhalChipCapOps.fpSetGopPatgen)
    {
        CamOsPrintf("[RGN-ERR] unsupport gop patgen\n");
        return;
    }
    CamProcSeqPrintf(pstProcBuf, "------------------- GOP PATTERN ------------------- \n");
    CamProcSeqPrintf(pstProcBuf, "%10s | %10s | %10s\n", "TARGET", "VALUE", "IS SUPPORT?");
    for (eTargetType = E_MHAL_RGN_TARGET_TYPE_SCL; eTargetType <= E_MHAL_RGN_TARGET_TYPE_JPE; eTargetType++)
    {
        CamProcSeqPrintf(pstProcBuf, "%10s | %10d | %10s\n", _HAL_RGN_DEBUG_TargetName(eTargetType), eTargetType,
                         stMhalChipCapOps.fpIsSupportGopPatgen(eTargetType) ? "SUPPORT" : "UNSUPPORT");
    }
    CamProcSeqPrintf(pstProcBuf, "--------------- GOP PATTERN ENABLE INFO ------------ \n");
    CamProcSeqPrintf(pstProcBuf, "%10s | %10s | %10s | %10s | %10s | %10s \n", "TARGET", "ID", "ENABLE", "MODE", "SELECT", "ALPHA_VALUE");
    CAM_OS_LIST_FOR_EACH_ENTRY(pstData, &g_stGopPatgenListHead, stPatgenList)
    {
        CamProcSeqPrintf(pstProcBuf, "%10s | %10d | %10d | %10d | %10d | %10x\n", _HAL_RGN_DEBUG_TargetName(pstData->eTargetType), pstData->u8Id,
                         pstData->stGopPatgenCfg.bEn, pstData->stGopPatgenCfg.u16Mode, pstData->stGopPatgenCfg.u16Select,
                         pstData->stGopPatgenCfg.u16ConstAlphaValue);
    }
}

static void _HAL_RGN_Debug_GopPatgenWrite(char *pProcBuf, int nLen, void *pPrivData)
{
    char *                         ps8After    = NULL;
    MHAL_RGN_PatternGenConfig_t    stPatgenCfg = {0};
    MHAL_RGN_ChipCapOps_t          stMhalChipCapOps = {0};
    HAL_RGN_DebugStrConfig_t       stStrCfg         = {0};
    HAL_RGN_DebugPatgenListData_t *pstData, *pstNext;
    MHAL_RGN_TargetType_e          eTargetType;
    MI_U8                          u8Id;

    (*gp_stRgnModRefDbgParam)->pstMhalInternalApi->fpGetChipCapOps(&stMhalChipCapOps);
    if (!stMhalChipCapOps.fpIsSupportGopPatgen || !stMhalChipCapOps.fpSetGopPatgen)
    {
        CamOsPrintf("[RGN-ERR] unsupport gop patgen\n");
        return;
    }
    _HAL_RGN_DEBUG_SplitString((MI_U8 *)pProcBuf, &stStrCfg);
    if (stStrCfg.argc != 6)
    {
        CamOsPrintf("[RGN-ERR] arg count don't match\n");
        return;
    }
    eTargetType                    = CamOsStrtoul((char *)stStrCfg.argv[0], &ps8After, 10);
    u8Id                           = CamOsStrtoul((char *)stStrCfg.argv[1], &ps8After, 10);
    stPatgenCfg.bEn                = CamOsStrtoul((char *)stStrCfg.argv[2], &ps8After, 10);
    stPatgenCfg.u16Mode            = CamOsStrtoul((char *)stStrCfg.argv[3], &ps8After, 10);
    stPatgenCfg.u16Select          = CamOsStrtoul((char *)stStrCfg.argv[4], &ps8After, 16);
    stPatgenCfg.u16ConstAlphaValue = CamOsStrtoul((char *)stStrCfg.argv[5], &ps8After, 16);
    if (!stPatgenCfg.bEn)
    {
        CAM_OS_LIST_FOR_EACH_ENTRY_SAFE(pstData, pstNext, &g_stGopPatgenListHead, stPatgenList)
        {
            if (pstData->eTargetType == eTargetType)
            {
                stMhalChipCapOps.fpSetGopPatgen(eTargetType, pstData->u8Id, &stPatgenCfg);
                CAM_OS_LIST_DEL(&pstData->stPatgenList);
                CamOsMemRelease(pstData);
            }
        }
        return;
    }
    CAM_OS_LIST_FOR_EACH_ENTRY(pstData, &g_stGopPatgenListHead, stPatgenList)
    {
        if (pstData->eTargetType == eTargetType && pstData->u8Id == u8Id)
        {
            goto set;
        }
    }
    pstData              = CamOsMemAlloc(sizeof(HAL_RGN_DebugPatgenListData_t));
    pstData->eTargetType = eTargetType;
    pstData->u8Id        = u8Id;
    CAM_OS_LIST_ADD_TAIL(&pstData->stPatgenList, &g_stGopPatgenListHead);

set:
    if (stMhalChipCapOps.fpSetGopPatgen(eTargetType, u8Id, &stPatgenCfg))
    {
        CAM_OS_LIST_DEL(&pstData->stPatgenList);
        CamOsMemRelease(pstData);
        CamOsPrintf("[RGN-ERR] Gop patgen set failed!\n");
        return;
    }
    pstData->stGopPatgenCfg = stPatgenCfg;
}

void HAL_RGN_Debug_Init(void)
{
    if (g_bInitFlag)
    {
        return;
    }
    g_pstRootDir = MI_DEVICE_GetProcHalDir_Tag(E_MI_MODULE_ID_RGN);
    if (!g_pstRootDir)
    {
        CamOsPrintf("[RGN-ERR] Hal rgn debug get proc dir failed!\n");
        return;
    }
    g_bInitFlag = 1;
    if (!CamProcCreate("dbg", g_pstRootDir, _HAL_RGN_Debug_LevelShow, _HAL_RGN_Debug_LevelWrite, NULL))
    {
        CamOsPrintf("[RGN-ERR] Create node \"dbg\" failed!\n");
    }
    if (!CamProcCreate("gop_irq", g_pstRootDir, _HAL_RGN_Debug_GopIrqShow, _HAL_RGN_Debug_GopIrqWrite, NULL))
    {
        CamOsPrintf("[RGN-ERR] Create node \"gop_irq\" failed!\n");
    }
    if (!CamProcCreate("gop_patgen", g_pstRootDir, _HAL_RGN_Debug_GopPatgenShow, _HAL_RGN_Debug_GopPatgenWrite, NULL))
    {
        CamOsPrintf("[RGN-ERR] Create node \"gop_patgen\" failed!\n");
    }
}

void HAL_RGN_Debug_Deinit(void)
{
    if (g_bInitFlag == 0)
    {
        CamOsPrintf("[RGN-ERR] Have not init.");
        return;
    }
    CamProcRemoveEntry("gop_irq",g_pstRootDir);
    CamProcRemoveEntry("dbg",g_pstRootDir);
    CamProcRemoveEntry("gop_patgen",g_pstRootDir);
    g_pstRootDir = NULL;
    g_bInitFlag = 0;
}
