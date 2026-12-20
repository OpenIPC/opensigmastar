#include "cam_os_wrapper.h"
#include "../../../common/mhal_common.h"
#include "../pub/mhal_mipitx_csi.h"
#include "../../hal/common/mipitx_csi_debug.h"
#include "../pub/drv_mipitx_csi.h"

MS_BOOL MhalMipiTxCsiCreateInstance(void **pCtx);
MS_BOOL MhalMipiTxCsiDestroyInstance(void *pCtx);
MS_BOOL MhalMipiTxCsiSetParamConfig(void *pCtx, MhalMipiTxCsiParamConfig_t *pParamCfg);
MS_BOOL MhalMipiTxCsiGetParamConfig(void *pCtx, MhalMipiTxCsiParamConfig_t *pParamCfg);
MS_BOOL MhalMipiTxCsiSetMipiTimingConfig(void *pCtx, MhalMipiTxCsiMipiTimingConfig_t *pMipiTimingCfg);
MS_BOOL MhalMipiTxCsiGetMipiTimingConfig(void *pCtx, MhalMipiTxCsiMipiTimingConfig_t *pMipiTimingCfg);
MS_BOOL MhalMipiTxCsiProcess(void *pCtx, MhalMipiTxCsiInputBufConfig_t *pBufCfg);
MS_BOOL MHalMipiTxCsiGetIrqNum(unsigned int *piIrqNum);
MS_BOOL MHalMipiTxCsiEnableIrq(MS_BOOL bEn);
MHalMipiTxCsiIrqStatus_e MHalMipiTxCsiCheckIrq(void);
MS_BOOL MhalMipiTxCsiSetDebugLevel(void *pDbgLevel);

MS_BOOL MhalMipiTxCsiCreateInstance(void **pCtx)
{
    return DrvMipiTxCsiIfCreateInstance(pCtx);
}

MS_BOOL MhalMipiTxCsiDestroyInstance(void *pCtx)
{
    MS_BOOL bRet;

    if (pCtx == NULL)
    {
        MIPITX_CSI_ERR("[MIPITX_CSI_MHAL] %s %d, Ctx is Empty\n", __FUNCTION__, 81);
        bRet = FALSE;
    }
    else
    {
        bRet = DrvMipiTxCsiIfDestroyInstance(pCtx);
    }

    return bRet;
}

MS_BOOL MhalMipiTxCsiSetParamConfig(void *pCtx, MhalMipiTxCsiParamConfig_t *pParamCfg)
{
    MS_BOOL bRet;

    if (pCtx == NULL || pParamCfg == NULL)
    {
        MIPITX_CSI_ERR("[MIPITX_CSI_MHAL] %s %d, Param is Empty\n", __FUNCTION__, 97);
        bRet = FALSE;
    }
    else
    {
        bRet = DrvMipiTxCsiIfSetParamConfig(pCtx, pParamCfg);
    }

    return bRet;
}

MS_BOOL MhalMipiTxCsiGetParamConfig(void *pCtx, MhalMipiTxCsiParamConfig_t *pParamCfg)
{
    MS_BOOL bRet;

    if (pCtx == NULL || pParamCfg == NULL)
    {
        MIPITX_CSI_ERR("[MIPITX_CSI_MHAL] %s %d, Param is Empty\n", __FUNCTION__, 114);
        bRet = FALSE;
    }
    else
    {
        bRet = DrvMipiTxCsiIfGetParamConfig(pCtx, pParamCfg);
    }

    return bRet;
}

MS_BOOL MhalMipiTxCsiSetMipiTimingConfig(void *pCtx, MhalMipiTxCsiMipiTimingConfig_t *pMipiTimingCfg)
{
    MS_BOOL bRet;

    if (pCtx == NULL || pMipiTimingCfg == NULL)
    {
        MIPITX_CSI_ERR("[MIPITX_CSI_MHAL] %s %d, MipiTimingCfg is Empty\n", __FUNCTION__, 131);
        bRet = FALSE;
    }
    else
    {
        bRet = DrvMipiTxCsiIfSetMipiTimingConfig(pCtx, pMipiTimingCfg);
    }

    return bRet;
}

MS_BOOL MhalMipiTxCsiGetMipiTimingConfig(void *pCtx, MhalMipiTxCsiMipiTimingConfig_t *pMipiTimingCfg)
{
    MS_BOOL bRet;

    if (pCtx == NULL || pMipiTimingCfg == NULL)
    {
        MIPITX_CSI_ERR("[MIPITX_CSI_MHAL] %s %d, MipiTimingCfg is Empty\n", __FUNCTION__, 148);
        bRet = FALSE;
    }
    else
    {
        bRet = DrvMipiTxCsiIfGetMipiTimingConfig(pCtx, pMipiTimingCfg);
    }

    return bRet;
}

MS_BOOL MhalMipiTxCsiProcess(void *pCtx, MhalMipiTxCsiInputBufConfig_t *pBufCfg)
{
    MS_BOOL bRet;

    if (pCtx == NULL || pBufCfg == NULL)
    {
        MIPITX_CSI_ERR("[MIPITX_CSI_MHAL] %s %d, InputBufCfg is Empty\n", __FUNCTION__, 164);
        bRet = FALSE;
    }
    else
    {
        bRet = DrvMipiTxCsiIfProcess(pCtx, pBufCfg);
    }

    MIPITX_CSI_DBG(MIPITX_CSI_DBG_LEVEL_MHAL, "[MIPITX_CSI_MHAL][%s @ %d], InstCtx: %p, Ret: %hhd\n", __FUNCTION__, 172, pCtx, bRet);

    return bRet;
}

MS_BOOL MHalMipiTxCsiGetIrqNum(unsigned int *piIrqNum)
{
    MS_BOOL bRet;
    MS_U32  u32IrqNum = 0;

    bRet = DrvMipiTxCsiIfGetIrqNum(&u32IrqNum);

    if (piIrqNum)
    {
        *piIrqNum = u32IrqNum;
    }

    return bRet;
}

MS_BOOL MHalMipiTxCsiEnableIrq(MS_BOOL bEn)
{
    MS_BOOL bRet;

    bRet = DrvMipiTxCsiIfEnableIrq(bEn);

    MIPITX_CSI_DBG(MIPITX_CSI_DBG_LEVEL_MHAL, "[MIPITX_CSI_MHAL][%s @%d], bEn: %d\n", __FUNCTION__, 198, bEn);

    return bRet;
}

MHalMipiTxCsiIrqStatus_e MHalMipiTxCsiCheckIrq(void)
{
    MHalMipiTxCsiIrqStatus_e eMhalIrqStat;

    eMhalIrqStat = DrvMipiTxCsiIfCheckIrq();

    MIPITX_CSI_DBG(MIPITX_CSI_DBG_LEVEL_MHAL, "[MIPITX_CSI_MHAL][%s @%d], Irq: 0x%x\n", __FUNCTION__, 209, eMhalIrqStat);

    return eMhalIrqStat;
}

MS_BOOL MhalMipiTxCsiSetDebugLevel(void *pDbgLevel)
{
    MS_BOOL bRet;

    if (pDbgLevel == NULL)
    {
        MIPITX_CSI_ERR("[MIPITX_CSI_MHAL] %s %d, DbgLevel is Empty\n", __FUNCTION__, 220);
        bRet = FALSE;
    }
    else
    {
        bRet = DrvMipiTxCsiIfSetDbgLevel(pDbgLevel);
    }

    return bRet;
}

EXPORT_SYMBOL(MhalMipiTxCsiCreateInstance);
EXPORT_SYMBOL(MhalMipiTxCsiDestroyInstance);
EXPORT_SYMBOL(MhalMipiTxCsiSetParamConfig);
EXPORT_SYMBOL(MhalMipiTxCsiGetParamConfig);
EXPORT_SYMBOL(MhalMipiTxCsiSetMipiTimingConfig);
EXPORT_SYMBOL(MhalMipiTxCsiGetMipiTimingConfig);
EXPORT_SYMBOL(MhalMipiTxCsiProcess);
EXPORT_SYMBOL(MHalMipiTxCsiGetIrqNum);
EXPORT_SYMBOL(MHalMipiTxCsiEnableIrq);
EXPORT_SYMBOL(MHalMipiTxCsiCheckIrq);
EXPORT_SYMBOL(MhalMipiTxCsiSetDebugLevel);
