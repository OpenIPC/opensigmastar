#include "../../../common/mhal_common.h"
#include "../pub/mhal_mipitx_csi.h"
#include "../../hal/infinity6e/pub/mipitx_csi_debug.h"
#include "../pub/drv_mipitx_csi.h"
#include "cam_os_wrapper.h"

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
    if (pCtx != NULL)
        return DrvMipiTxCsiIfDestroyInstance(pCtx);
    CamOsPrintf("\x1b[1;31m[MIPITX_CSI_MHAL] %s %d, Ctx is Empty\n\x1b[m", __FUNCTION__, 0x50);
    return 0;
}

MS_BOOL MhalMipiTxCsiSetParamConfig(void *pCtx, MhalMipiTxCsiParamConfig_t *pParamCfg)
{
    if ((pCtx != NULL) && (pParamCfg != NULL))
        return DrvMipiTxCsiIfSetParamConfig(pCtx,pParamCfg);
    CamOsPrintf("\x1b[1;31m[MIPITX_CSI_MHAL] %s %d, Param is Empty\n\x1b[m", __FUNCTION__, 0x60);
    return 0;
}

MS_BOOL MhalMipiTxCsiGetParamConfig(void *pCtx, MhalMipiTxCsiParamConfig_t *pParamCfg)
{
    if ((pCtx != NULL) && (pParamCfg != NULL))
        return DrvMipiTxCsiIfGetParamConfig(pCtx,pParamCfg);
    CamOsPrintf("\x1b[1;31m[MIPITX_CSI_MHAL] %s %d, Param is Empty\n\x1b[m", __FUNCTION__, 0x71);
    return 0;
}

MS_BOOL MhalMipiTxCsiSetMipiTimingConfig(void *pCtx, MhalMipiTxCsiMipiTimingConfig_t *pMipiTimingCfg)
{
    if ((pCtx != NULL) && (pMipiTimingCfg != NULL))
        return DrvMipiTxCsiIfSetMipiTimingConfig(pCtx,pMipiTimingCfg);
    CamOsPrintf("\x1b[1;31m[MIPITX_CSI_MHAL] %s %d, MipiTimingCfg is Empty\n\x1b[m", __FUNCTION__, 0x82);
    return 0;
}

MS_BOOL MhalMipiTxCsiGetMipiTimingConfig(void *pCtx, MhalMipiTxCsiMipiTimingConfig_t *pMipiTimingCfg)
{
    if ((pCtx != NULL) && (pMipiTimingCfg != NULL))
        return DrvMipiTxCsiIfGetMipiTimingConfig(pCtx,pMipiTimingCfg);
    CamOsPrintf("\x1b[1;31m[MIPITX_CSI_MHAL] %s %d, MipiTimingCfg is Empty\n\x1b[m", __FUNCTION__, 0x93);
    return 0;
}

MS_BOOL MhalMipiTxCsiProcess(void *pCtx, MhalMipiTxCsiInputBufConfig_t *pBufCfg)
{
    if ((pCtx != NULL) && (pBufCfg != NULL))
        return DrvMipiTxCsiIfProcess(pCtx,pBufCfg);
    CamOsPrintf("\x1b[1;31m[MIPITX_CSI_MHAL] %s %d, InputBufCfg is Empty\n\x1b[m", __FUNCTION__, 0xa3);
    return 0;
}

MS_BOOL MHalMipiTxCsiGetIrqNum(unsigned int *piIrqNum)
{
    MS_BOOL bRet;
    unsigned long u32IrqNum = 0;

    bRet = DrvMipiTxCsiIfGetIrqNum(&u32IrqNum);
    if (piIrqNum)
        *piIrqNum = u32IrqNum;
    return bRet;
}

MS_BOOL MHalMipiTxCsiEnableIrq(MS_BOOL bEn)
{
    return DrvMipiTxCsiIfEnableIrq(bEn);
}

MHalMipiTxCsiIrqStatus_e MHalMipiTxCsiCheckIrq(void)
{
    return DrvMipiTxCsiIfCheckIrq();
}

MS_BOOL MhalMipiTxCsiSetDebugLevel(void *pDbgLevel)
{
    if (pDbgLevel != NULL)
        return DrvMipiTxCsiIfSetDbgLevel(pDbgLevel);
    CamOsPrintf("\x1b[1;31m[MIPITX_CSI_MHAL] %s %d, DbgLevel is Empty\n\x1b[m", __FUNCTION__, 0xd4);
    return 0;
}

