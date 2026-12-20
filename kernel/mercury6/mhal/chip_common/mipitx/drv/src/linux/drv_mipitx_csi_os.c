#include <linux/string.h>
#include <linux/of.h>
#include "../../inc/linux/drv_mipitx_csi_os.h"
#include "../../../hal/common/mipitx_csi_debug.h"
#include "cam_os_wrapper.h"
#include "cam_sysfs.h"

void *DrvMipiTxCsiOsMemalloc(u32 size, u32 flags);
void  DrvMipiTxCsiOsMemFree(void *pVirAddr);
u32   _DrvMipiTxCsiOsSplit(u8 **arr, u8 *str, u8 *del);
void  DrvMipiTxCsiOsSplitString(u8 *str, DrvMipiTxCsiOsStrConfig_t *pstStrCfg);
u32   DrvMipiTxCsiOsStrToL(u8 *str, u16 u16Base, u32 *pValue);
int   DrvMipiTxCsiOsGetIrqID(void);
void  DrvMipiTxCsiOsSetIrqID(MSOS_ST_PLATFORMDEVICE *pDev, u8 u8Idx);

static u32 m_u32MipiTxCsiIrqID;

void *DrvMipiTxCsiOsMemalloc(u32 size, u32 flags)
{
    return CamOsMemAlloc(size);
}

void DrvMipiTxCsiOsMemFree(void *pVirAddr)
{
    CamOsMemRelease(pVirAddr);
}

u32 _DrvMipiTxCsiOsSplit(u8 **arr, u8 *str, u8 *del)
{
    u8 *cur   = str;
    u8 *token = NULL;
    u32 cnt   = 0;

    token = (u8 *)strsep((char **)&cur, (const char *)del);
    while (token)
    {
        arr[cnt] = token;
        token    = (u8 *)strsep((char **)&cur, (const char *)del);
        cnt++;
    }

    return cnt;
}

void DrvMipiTxCsiOsSplitString(u8 *str, DrvMipiTxCsiOsStrConfig_t *pstStrCfg)
{
    u8  del[2] = " ";
    u32 len;

    pstStrCfg->argc = _DrvMipiTxCsiOsSplit(pstStrCfg->argv, str, del);
    len             = strlen((char *)pstStrCfg->argv[pstStrCfg->argc - 1]);
    pstStrCfg->argv[pstStrCfg->argc - 1][len - 1] = '\0';
}

u32 DrvMipiTxCsiOsStrToL(u8 *str, u16 u16Base, u32 *pValue)
{
    *pValue = CamOsStrtol((const char *)str, NULL, u16Base);

    return 1;
}

int DrvMipiTxCsiOsGetIrqID(void)
{
    return m_u32MipiTxCsiIrqID;
}

void DrvMipiTxCsiOsSetIrqID(MSOS_ST_PLATFORMDEVICE *pDev, u8 u8Idx)
{
    unsigned int iMipiTxCsiIrqId = 0;

    iMipiTxCsiIrqId = CamOfIrqToResource(pDev->dev.of_node, u8Idx, NULL);

    if (!iMipiTxCsiIrqId)
    {
        MIPITX_CSI_ERR("[MIPITX_CSI_OS] %s %d, Can't Get MIPITX_CSI_IRQ, Idx=%d\n", __FUNCTION__, 97, u8Idx);
    }
    else
    {
        MIPITX_CSI_DBG(MIPITX_CSI_DBG_LEVEL_MODULE, "[MIPITX_CSI_OS] %s %d, Get Mipitx Irq number = 0x%x\n", __FUNCTION__, 101,
                       iMipiTxCsiIrqId);
        m_u32MipiTxCsiIrqID = iMipiTxCsiIrqId;
    }
}
