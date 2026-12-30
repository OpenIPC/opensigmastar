#include <linux/string.h>
#include <linux/of.h>
#include "../../inc/linux/drv_mipitx_csi_os.h"
#include "../../../hal/infinity6e/pub/mipitx_csi_debug.h"
#include "cam_os_wrapper.h"
#include "cam_sysfs.h"
#include "common/mhal_common.h"
#include "../../pub/mhal_mipitx_csi.h"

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

int DrvMipiTxCsiOsGetIrqID(void);
void DrvMipiTxCsiOsSetIrqID(MSOS_ST_PLATFORMDEVICE *pDev, u8 u8Idx);

MS_BOOL MhalMipiTxCsiSetParamConfig(void *pCtx, MhalMipiTxCsiParamConfig_t *pParamCfg);
MS_BOOL MhalMipiTxCsiGetParamConfig(void *pCtx, MhalMipiTxCsiParamConfig_t *pParamCfg);
MS_BOOL MhalMipiTxCsiSetMipiTimingConfig(void *pCtx, MhalMipiTxCsiMipiTimingConfig_t *pMipiTimingCfg);
MS_BOOL MhalMipiTxCsiGetMipiTimingConfig(void *pCtx, MhalMipiTxCsiMipiTimingConfig_t *pMipiTimingCfg);
MS_BOOL MhalMipiTxCsiProcess(void *pCtx, MhalMipiTxCsiInputBufConfig_t *pBufCfg);
MS_BOOL MHalMipiTxCsiEnableIrq(MS_BOOL bEn);

static u32 m_u32MipiTxCsiIrqID;

int DrvMipiTxCsiOsGetIrqID(void)
{
    return m_u32MipiTxCsiIrqID;
}

void DrvMipiTxCsiOsSetIrqID(MSOS_ST_PLATFORMDEVICE *pDev, u8 u8Idx)
{
    u32 uVar1;

    uVar1 = CamOfIrqToResource((pDev->dev).of_node,u8Idx,0);
    if (uVar1 == 0)
    {
        CamOsPrintf("\x1b[1;31m[MIPITX_CSI_OS] %s %d, Can't Get MIPITX_CSI_IRQ, Idx=%d\n\x1b[m", __FUNCTION__, 0x29, u8Idx);
        return;
    }
    if (_gu32MipiTxCsiDbgLevel & 0x4)
        CamOsPrintf("[MIPITX_CSI_OS] %s %d, Get Mipitx Irq number = 0x%x\n", __FUNCTION__, 0x2d, uVar1);
    m_u32MipiTxCsiIrqID = uVar1;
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
