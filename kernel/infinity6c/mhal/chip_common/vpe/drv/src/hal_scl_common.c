#include <linux/string.h>
#include "../../../../include/common/mhal_common.h"
#include "../../../../include/common/mhal_cmdq.h"
#include "mi_common_datatype.h"
#include "../pub/mhal_vpe_common.h"
#include "../pub/mhal_vpe.h"
#include "../inc/hal_scl_common.h"
#include "cam_os_wrapper.h"
#include "../inc/hal_scl_debug.h"
#include "../inc/hal_scl_ctx.h"
#include "../inc/hal_scl_module.h"
#include "../../hal/infinity6c/inc/hal_scl_utility.h"
#include "../../hal/infinity6c/inc/hal_scl_irq.h"
#include "../../hal/infinity6c/inc/hal_scl_chip.h"

#define HAL_SCL_COMMON_SIZE_MAX      0x2000
#define HAL_SCL_COMMON_SIZE_CLIP(x)  (((x) < HAL_SCL_COMMON_SIZE_MAX) ? (x) : HAL_SCL_COMMON_SIZE_MAX)
#define HAL_SCL_COMMON_NULL_ERR(line) HAL_SCL_ERR("[%s @ %d] Null pointer fail!\n", __FUNCTION__, line)

extern HAL_SCL_IRQ_Stastic_t g_astIrqSt[4];

MI_BOOL MHalVpeSclDbgLevel(void *p);
MI_BOOL MHalVpeSclRotationConfig(void *pvCtx, const MHalVpeSclRotationConfig_t *pstRotCfg);
MI_BOOL MHalVpeSclMapConfig(void *pvCtx, const MHalVpeSclMapConfig_t *pstMapCfg);
MI_BOOL MHalVpeSclSendSwMessage(void *pvCtx, MHalVpeSclMessage_t *pCfg);
MI_BOOL MHalVpeSclReceiveSwMessage(void *pvCtx, MHalVpeSclMessage_t *pCfg);

MI_BOOL g_bInit = false;

static inline void _HAL_SCL_COMMON_FillUpInstance(HAL_SCL_CTX_Config_t *pstCtx, const MHalVpeSclAttach_t *pstCreateCfg)
{
    u32 u32PortId;

    pstCtx->enInMode = pstCreateCfg->enInputPortMode;
    pstCtx->enInDev = pstCreateCfg->enInputDevNum;
    pstCtx->enOutMode = pstCreateCfg->enOutmode;
    pstCtx->enHalInMode = HAL_SCL_COMMON_GET_INMODE(pstCtx->enInMode, pstCtx->enInDev);
    if (pstCtx->enHalInMode == E_HAL_SCL_COMMON_INMODE_RDMA || pstCtx->enHalInMode == E_HAL_SCL_COMMON_INMODE_RDMA1)
    {
        pstCtx->enOutMode |= (1 << E_MHAL_SCL_INPUT_PORT);
    }

    memset(pstCtx->astPreCrop, 0, sizeof(pstCtx->astPreCrop));
    memset(pstCtx->astSize, 0, sizeof(pstCtx->astSize));
    memset(pstCtx->astMirFlip, 0, sizeof(pstCtx->astMirFlip));
    memset(pstCtx->astDma, 0, sizeof(pstCtx->astDma));
    memset(pstCtx->astBuf, 0, sizeof(pstCtx->astBuf));

    for (u32PortId = 0; u32PortId < E_MHAL_SCL_PORT_MAX; u32PortId++)
    {
        pstCtx->astPreCrop[u32PortId].stCropInfo.stCropWin.u16Height =
            HAL_SCL_COMMON_SIZE_CLIP(pstCreateCfg->stDefaultSize.u16Width);
        pstCtx->astPreCrop[u32PortId].stCropInfo.stCropWin.u16Width =
            HAL_SCL_COMMON_SIZE_CLIP(pstCreateCfg->stDefaultSize.u16Width);
        pstCtx->astSize[u32PortId].u16Width = HAL_SCL_COMMON_SIZE_CLIP(pstCreateCfg->stDefaultSize.u16Width);
        pstCtx->astSize[u32PortId].u16Height = HAL_SCL_COMMON_SIZE_CLIP(pstCreateCfg->stDefaultSize.u16Height);
        pstCtx->astDma[u32PortId].enFormat = E_MHAL_PIXEL_FRAME_YUV_SEMIPLANAR_422;
    }
}

MI_BOOL MHalVpeCreateSclInstance(void **ppvCtx)
{
    HAL_SCL_CTX_Config_t *pstCtx = HAL_SCL_CTX_Allocate();

    *ppvCtx = pstCtx;

    return pstCtx ? true : false;
}
EXPORT_SYMBOL(MHalVpeCreateSclInstance);

inline MI_BOOL MHalVpeDestroySclInstance(void *pvCtx)
{
    MI_BOOL bRet;

    if (!pvCtx)
    {
        HAL_SCL_COMMON_NULL_ERR(127);
        return false;
    }
    bRet = HAL_SCL_CTX_Free((HAL_SCL_CTX_Config_t *)pvCtx);

    return bRet;
}
EXPORT_SYMBOL(MHalVpeDestroySclInstance);

inline MI_BOOL MHalVpeSclInstanceAttach(void *pvCtx, const MHalVpeSclAttach_t *pstCreateCfg)
{
    HAL_SCL_CTX_Config_t *pstCtx = (HAL_SCL_CTX_Config_t *)pvCtx;

    if (!pvCtx)
    {
        HAL_SCL_COMMON_NULL_ERR(145);
        return false;
    }
    _HAL_SCL_COMMON_FillUpInstance(pstCtx, pstCreateCfg);
    HAL_SCL_CHIP_CreateChannel(pstCtx);

    return true;
}
EXPORT_SYMBOL(MHalVpeSclInstanceAttach);

inline MI_BOOL MHalVpeSclInstanceDetach(void *pvCtx)
{
    HAL_SCL_CTX_Config_t *pstCtx = (HAL_SCL_CTX_Config_t *)pvCtx;
    HAL_SCL_CTX_LastType_e enLast;

    if (!pvCtx)
    {
        HAL_SCL_COMMON_NULL_ERR(173);
        return false;
    }

    enLast = HAL_SCL_CTX_IsLastInst(pstCtx);
    if (enLast == E_HAL_SCL_CTX_LAST_TYPE_ONE || enLast == E_HAL_SCL_CTX_LAST_TYPE_ALL)
    {
        HAL_SCL_IRQ_ForceCmdqIrqEn(true, pstCtx, E_HAL_SCL_UTILITY_REG_MODE_DIRECT_RIU);
        HAL_SCL_CHIP_WaitCmdqIdle(pstCtx);
        HAL_SCL_IRQ_ForceCmdqIrqEn(false, pstCtx, E_HAL_SCL_UTILITY_REG_MODE_DIRECT_RIU);
        HAL_SCL_CHIP_HwClose(pstCtx);
        if (enLast == E_HAL_SCL_CTX_LAST_TYPE_ALL)
        {
            HAL_SCL_CHIP_SwReset(true, pstCtx, E_HAL_SCL_UTILITY_REG_MODE_DIRECT_RIU);
        }
    }
    HAL_SCL_CTX_Clear(pstCtx);

    return true;
}
EXPORT_SYMBOL(MHalVpeSclInstanceDetach);

inline MI_BOOL MHalVpeSclDbgLevel(void *p)
{
    return true;
}
EXPORT_SYMBOL(MHalVpeSclDbgLevel);

inline MI_BOOL MHalVpeSclPreCropConfig(void *pvCtx, const MHalVpeSclPreCropConfig_t *pstPreCropCfg)
{
    HAL_SCL_CTX_Config_t *pstCtx = (HAL_SCL_CTX_Config_t *)pvCtx;
    MHalVpeDmaPort_e enPort;

    if (!pvCtx)
    {
        HAL_SCL_COMMON_NULL_ERR(214);
        return false;
    }

    enPort = pstPreCropCfg->enPort;
    HAL_SCL_CTX_SetLockSemaphore(true);
    if (pstCtx->astPreCrop[enPort].stCropInfo.bCropEn != pstPreCropCfg->stCropInfo.bCropEn
        || pstCtx->astPreCrop[enPort].stCropInfo.stCropWin.u16X != pstPreCropCfg->stCropInfo.stCropWin.u16X
        || pstCtx->astPreCrop[enPort].stCropInfo.stCropWin.u16Y != pstPreCropCfg->stCropInfo.stCropWin.u16Y
        || pstCtx->astPreCrop[enPort].stCropInfo.stCropWin.u16Width != pstPreCropCfg->stCropInfo.stCropWin.u16Width
        || pstCtx->astPreCrop[enPort].stCropInfo.stCropWin.u16Height != pstPreCropCfg->stCropInfo.stCropWin.u16Height)
    {
        pstCtx->abChange[enPort] = true;
        pstCtx->astPreCrop[enPort] = *pstPreCropCfg;
    }
    HAL_SCL_CTX_SetLockSemaphore(false);

    return true;
}
EXPORT_SYMBOL(MHalVpeSclPreCropConfig);

inline MI_BOOL MHalVpeSclPortSizeConfig(void *pvCtx, const MHalVpeSclPortSizeConfig_t *pstSizeCfg)
{
    HAL_SCL_CTX_Config_t *pstCtx = (HAL_SCL_CTX_Config_t *)pvCtx;
    MHalVpeDmaPort_e enPort;

    if (!pvCtx)
    {
        HAL_SCL_COMMON_NULL_ERR(244);
        return false;
    }

    enPort = pstSizeCfg->enPort;
    HAL_SCL_CTX_SetLockSemaphore(true);
    if (pstCtx->astSize[enPort].stCfg.enType != pstSizeCfg->stCfg.enType
        || pstCtx->astSize[enPort].u16Width != pstSizeCfg->u16Width
        || pstCtx->astSize[enPort].u16Height != pstSizeCfg->u16Height
        || pstCtx->astSize[enPort].bByteWriteEn != pstSizeCfg->bByteWriteEn
        || pstCtx->astSize[enPort].u16HStart != pstSizeCfg->u16HStart)
    {
        pstCtx->abChange[enPort] = true;
        pstCtx->astSize[enPort] = *pstSizeCfg;
    }
    HAL_SCL_CTX_SetLockSemaphore(false);

    return true;
}
EXPORT_SYMBOL(MHalVpeSclPortSizeConfig);

MI_BOOL MHalVpeSclRotationConfig(void *pvCtx, const MHalVpeSclRotationConfig_t *pstRotCfg)
{
    return true;
}
EXPORT_SYMBOL(MHalVpeSclRotationConfig);

MI_BOOL MHalVpeSclMapConfig(void *pvCtx, const MHalVpeSclMapConfig_t *pstMapCfg)
{
    return true;
}
EXPORT_SYMBOL(MHalVpeSclMapConfig);

inline MI_BOOL MHalVpeSclPortMirrorFlipConfig(void *pvCtx, const MHalVpeSclPortMirrorFlipConfig_t *pstMFCfg)
{
    HAL_SCL_CTX_Config_t *pstCtx = (HAL_SCL_CTX_Config_t *)pvCtx;
    MHalVpeDmaPort_e enPort;

    if (!pvCtx)
    {
        HAL_SCL_COMMON_NULL_ERR(285);
        return false;
    }

    enPort = pstMFCfg->enOutPort;
    HAL_SCL_CTX_SetLockSemaphore(true);
    if (pstCtx->astMirFlip[enPort].bMirror != pstMFCfg->bMirror || pstCtx->astMirFlip[enPort].bFlip != pstMFCfg->bFlip)
    {
        pstCtx->abChange[enPort] = true;
        pstCtx->astMirFlip[enPort] = *pstMFCfg;
    }
    HAL_SCL_CTX_SetLockSemaphore(false);

    return true;
}
EXPORT_SYMBOL(MHalVpeSclPortMirrorFlipConfig);

inline MI_BOOL MHalVpeSclDmaPortConfig(void *pvCtx, const MHalVpeSclDmaConfig_t *pstDmaCfg)
{
    HAL_SCL_CTX_Config_t *pstCtx = (HAL_SCL_CTX_Config_t *)pvCtx;
    MHalVpeDmaPort_e enPort;

    if (!pvCtx)
    {
        HAL_SCL_COMMON_NULL_ERR(312);
        return false;
    }

    enPort = pstDmaCfg->enPort;
    HAL_SCL_CTX_SetLockSemaphore(true);
    if (pstCtx->astDma[enPort].enFormat != pstDmaCfg->enFormat
        || pstCtx->astDma[enPort].enCompress != pstDmaCfg->enCompress
        || pstCtx->astDma[enPort].enWdmaType != pstDmaCfg->enWdmaType
        || pstCtx->astDma[enPort].enEncDevNum != pstDmaCfg->enEncDevNum
        || pstCtx->astDma[enPort].enCrc != pstDmaCfg->enCrc
        || pstCtx->astDma[enPort].u16MatchLine != pstDmaCfg->u16MatchLine)
    {
        pstCtx->abChange[enPort] = true;
        pstCtx->astDma[enPort] = *pstDmaCfg;
    }
    HAL_SCL_CTX_SetLockSemaphore(false);

    return true;
}
EXPORT_SYMBOL(MHalVpeSclDmaPortConfig);

MI_BOOL MHalVpeSclProcess(void *pvCtx, MHAL_CMDQ_CmdqInterface_t *pstCmdQInf, const MHalVpeSclOutputBufferConfig_t *pstBuffer)
{
    HAL_SCL_CTX_Config_t *pstCtx = (HAL_SCL_CTX_Config_t *)pvCtx;
    MHalVpeDmaPort_e enPort;
    MI_U64 u64Time;

    if (!pvCtx)
    {
        HAL_SCL_COMMON_NULL_ERR(344);
        return false;
    }

    HAL_SCL_CTX_SetLockSemaphore(true);
    u64Time = HAL_SCL_UTILITY_GetTimeStamp();
    for (enPort = E_MHAL_SCL_OUTPUT_PORT0; enPort < E_MHAL_SCL_PORT_MAX; enPort++)
    {
        if ((pstCtx->enOutMode & (1 << enPort)) && pstCtx->abChange[enPort])
        {
            HAL_SCL_CHIP_MirFlip(enPort, pstCtx);
            HAL_SCL_CHIP_Dma(enPort, pstCtx);
            HAL_SCL_CHIP_Size(enPort, pstCtx);
            pstCtx->abChange[enPort] = false;
        }
    }

    pstCtx->pvCmdqHandler = pstCmdQInf;
    memcpy(pstCtx->astBuf, pstBuffer, sizeof(pstCtx->astBuf));
    g_astIrqSt[pstCtx->enHalInMode].u16ProcCnt++;
    HAL_SCL_CHIP_Process(pstCtx, true);
    if (g_astIrqSt[pstCtx->enHalInMode].u16ProcCnt > 1)
    {
        HAL_SCL_IRQ_CalcProcDiffProcTime(&g_astIrqSt[pstCtx->enHalInMode], u64Time);
    }
    g_astIrqSt[pstCtx->enHalInMode].u64ProcTime = u64Time;
    HAL_SCL_CTX_SetLockSemaphore(false);

    return true;
}
EXPORT_SYMBOL(MHalVpeSclProcess);

MI_BOOL MHalVpeSclSetWaitDone(void *pvCtx, MHAL_CMDQ_CmdqInterface_t *pstCmdQInf, MHalVpeWaitDoneType_e enWait)
{
    MI_BOOL bRet;
    HAL_SCL_CTX_Config_t *pstCtx = (HAL_SCL_CTX_Config_t *)pvCtx;

    HAL_SCL_CTX_SetLockSemaphore(true);
    pstCtx->pvCmdqHandler = pstCmdQInf;
    if (!pstCtx->bExec)
    {
        HAL_SCL_ERR("[%s @ %d] Ctx is NOT trigger, so skip wait done.\n", __FUNCTION__, 402);
        bRet = false;
    }
    else
    {
        bRet = HAL_SCL_CHIP_WaitDone(enWait, pstCtx);
        pstCtx->bExec = false;
    }
    HAL_SCL_CTX_SetLockSemaphore(false);

    return bRet;
}
EXPORT_SYMBOL(MHalVpeSclSetWaitDone);

MI_BOOL MHalVpeSclGetQpHistogram(void *pvCtx, MHalVpeDmaPort_e enMhalPortId, u32 *pu32QpHistogram)
{
    HAL_SCL_CTX_Config_t *pstCtx = (HAL_SCL_CTX_Config_t *)pvCtx;

    HAL_SCL_CTX_SetLockSemaphore(true);
    HAL_SCL_CHIP_GetQpHistogram(enMhalPortId, pu32QpHistogram, pstCtx);
    HAL_SCL_CTX_SetLockSemaphore(false);

    return true;
}
EXPORT_SYMBOL(MHalVpeSclGetQpHistogram);

MI_BOOL MHalVpeSclGetIrqNum(u32 *piIrqNum, MHalVpeSclIrq_t *pCfg)
{
    *piIrqNum = HAL_SCL_IRQ_GetIrqId(pCfg);

    return true;
}
EXPORT_SYMBOL(MHalVpeSclGetIrqNum);

MI_BOOL MHalVpeSclEnableIrq(MHalVpeSclIrq_t *pCfg)
{
    HAL_SCL_IRQ_EnableIrq(pCfg);

    return true;
}
EXPORT_SYMBOL(MHalVpeSclEnableIrq);

MI_BOOL MHalVpeSclClearIrq(u32 u32MhalIrqMode)
{
    return true;
}
EXPORT_SYMBOL(MHalVpeSclClearIrq);

MHalVpeIrqStatus_e MHalVpeSclCheckIrq(MHalVpeSclIrq_t *pCfg)
{
    MHalVpeIrqStatus_e eIrqStat;
    MI_U64 u64Time;

    u64Time = HAL_SCL_UTILITY_GetTimeStamp();
    eIrqStat = HAL_SCL_IRQ_IsrHandler(pCfg);

    return eIrqStat;
}
EXPORT_SYMBOL(MHalVpeSclCheckIrq);

MI_BOOL MHalVpeSclGetActiveBuf(MHalVpeSclOutputBufferConfig_t *pstBuffer)
{
    return true;
}
EXPORT_SYMBOL(MHalVpeSclGetActiveBuf);

inline MI_BOOL MHalVpeSclInit(const MHalAllocPhyMem_t *pstAlloc, MHAL_CMDQ_CmdqInterface_t *pstCmdQInf)
{
    if (g_bInit == true)
    {
        HAL_SCL_ERR("[%s @ %d] SCL is already init!\n", __FUNCTION__, 480);
        return false;
    }

    g_bInit = true;
    HAL_SCL_UTILITY_Init();
    HAL_SCL_CTX_Init();
    HAL_SCL_IRQ_Init();
    HAL_SCL_MODULE_ClkInit();
    HAL_SCL_CHIP_HwInit();

    return true;
}
EXPORT_SYMBOL(MHalVpeSclInit);

inline MI_BOOL MHalVpeSclDeInit(void)
{
    if (g_bInit == false)
    {
        HAL_SCL_ERR("[%s @ %d] SCL is not init!\n", __FUNCTION__, 498);
        return false;
    }

    HAL_SCL_CHIP_HwDeinit();
    HAL_SCL_MODULE_ClkDeinit();
    HAL_SCL_IRQ_Deinit();
    HAL_SCL_CTX_Deinit();
    HAL_SCL_UTILITY_Deinit();
    g_bInit = false;

    return true;
}
EXPORT_SYMBOL(MHalVpeSclDeInit);

MI_BOOL MHalVpeSclReset(void *pvCtx)
{
    HAL_SCL_CTX_SetLockSemaphore(true);
    HAL_SCL_CHIP_SwReset(false, (HAL_SCL_CTX_Config_t *)pvCtx, E_HAL_SCL_UTILITY_REG_MODE_INQUIRE_BUF);
    HAL_SCL_CTX_SetLockSemaphore(false);

    return true;
}
EXPORT_SYMBOL(MHalVpeSclReset);

inline MI_BOOL MHalVpeSclSendSwMessage(void *pvCtx, MHalVpeSclMessage_t *pCfg)
{
    return true;
}
EXPORT_SYMBOL(MHalVpeSclSendSwMessage);

MI_BOOL MHalVpeSclReceiveSwMessage(void *pvCtx, MHalVpeSclMessage_t *pCfg)
{
    return true;
}
EXPORT_SYMBOL(MHalVpeSclReceiveSwMessage);

MI_BOOL MHalVpeSclPatgenConfig(void *pCtx, const MHalVpeSclPatgenConfig_t *pPtgenCfg)
{
    HAL_SCL_CTX_SetLockSemaphore(true);
    HAL_SCL_CHIP_SetPatGen((HAL_SCL_CTX_Config_t *)pCtx, pPtgenCfg);
    HAL_SCL_CTX_SetLockSemaphore(false);

    return true;
}
EXPORT_SYMBOL(MHalVpeSclPatgenConfig);
