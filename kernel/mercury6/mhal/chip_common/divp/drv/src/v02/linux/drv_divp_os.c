#include "../../../../../../include/common/mhal_common.h"
#include "../../../inc/v02/linux/divp_dbg.h"
#include "cam_os_wrapper.h"
#include <linux/module.h>
#include <linux/err.h>
#include <linux/of.h>
#include <linux/of_platform.h>
#include <linux/platform_device.h>
#include <linux/clk.h>
#include "cam_clkgen.h"
#include "cam_sysfs.h"
#include "../../../inc/v02/drv_divp_os.h"
#include "../../../../../../include/common/mhal_cmdq.h"
#include "../../../pub/mhal_divp_datatype.h"

MS_S32 MHAL_DIVP_CaptureTiming(void *pCtx, MHAL_DIVP_CaptureInfo_t *pstCaptureInfo, MHAL_CMDQ_CmdqInterface_t *pstCmdQInfo);
MS_S32 MHAL_DIVP_CleanFrameDoneIsr(void);
MS_S32 MHAL_DIVP_CreateInstance(MHAL_DIVP_DeviceId_e eDevId, MS_U16 u16MaxWidth, MS_U16 u16MaxHeight, PfnAlloc pfAlloc, PfnFree pfFree, MS_U8 u8ChannelId, void **ppCtx);
MS_S32 MHAL_DIVP_DeInit(MHAL_DIVP_DeviceId_e eDevId);
MS_S32 MHAL_DIVP_DestroyInstance(void *pCtx);
MS_S32 MHAL_DIVP_EnableFrameDoneIsr(MS_BOOL bEnable);
MS_S32 MHAL_DIVP_GetChipCapbility(MHAL_DIVP_DeviceId_e eDevId, MS_U32 *pu32Caps);
MS_S32 MHAL_DIVP_GetIrqNum(MS_U32 *pu32IrqNum);
MS_S32 MHAL_DIVP_Init(MHAL_DIVP_DeviceId_e eDevId);
MS_S32 MHAL_DIVP_ProcessDramData(void *pCtx, MHAL_DIVP_InputInfo_t *pstDivpInputInfo, MHAL_DIVP_OutPutInfo_t *pstDivpOutputInfo, MHAL_CMDQ_CmdqInterface_t *pstCmdQInfo);
MS_S32 MHAL_DIVP_SetAttr(void *pCtx, MHAL_DIVP_AttrType_e eAttrType, const void *pAttrParam, MHAL_CMDQ_CmdqInterface_t *pstCmdQInfo);
MS_S32 MHAL_DIVP_WaitCmdQFrameDone(MHAL_CMDQ_CmdqInterface_t *pstCmdQInfo, MHAL_CMDQ_EventId_e eEventId);

#ifndef TRUE
#define TRUE 1
#endif
#ifndef FALSE
#define FALSE 0
#endif

#define DIVP_DBG_LV_MSG 0x1

#define DIVP_ERR(fmt, args...) CamOsPrintf("\033[1;31m" fmt "\033[0m", ##args)
#define DIVP_DBG(lv, fmt, args...)            \
    do                                        \
    {                                         \
        if (gDivpDbgLvl & (lv))               \
        {                                     \
            CamOsPrintf(fmt, ##args);         \
        }                                     \
    } while (0)

#define DIVP_OS_CHECK_DEV()                                              \
    do                                                                   \
    {                                                                    \
        if (_gbDivpInit == FALSE)                                        \
            DRV_DIVP_OS_Init();                                          \
        if (_gpDevNode == NULL)                                          \
        {                                                                \
            DIVP_ERR("[%s] _gpDevNode == NULL\n", __FUNCTION__);         \
            return FALSE;                                                \
        }                                                                \
        else if (_gpPlatDev == NULL)                                     \
        {                                                                \
            DIVP_ERR("[%s] _gpPlatDev == NULL\n", __FUNCTION__);         \
            return FALSE;                                                \
        }                                                                \
    } while (0)

inline void DRV_DIVP_OS_Init(void);
void DRV_DIVP_OS_DeInit(void);
MS_BOOL DRV_DIVP_OS_ClkOn(void);
MS_BOOL DRV_DIVP_OS_ClkOff(void);
MS_BOOL DRV_DIVP_OS_GetIrqNum(MS_U32 *pu32IrqNum);

MS_BOOL gbClkRateEn;

unsigned long gDivpClk = 432000000;

module_param(gDivpClk, ulong, 0644);

static MS_BOOL _gbDivpInit;
static struct device_node *_gpDevNode;
static struct platform_device *_gpPlatDev;
static struct device *_gpDev;
static MS_U32 _gu32Irq;

inline void DRV_DIVP_OS_Init(void)
{
    if (_gbDivpInit == FALSE)
    {
        _gbDivpInit = TRUE;
        _gpDevNode = of_find_compatible_node(NULL, NULL, "sstar,dip");
        _gpPlatDev = of_find_device_by_node(_gpDevNode);
        _gpDev = &_gpPlatDev->dev;
        _gu32Irq = CamIrqOfParseAndMap(_gpPlatDev->dev.of_node, 0);
    }
}

void DRV_DIVP_OS_DeInit(void)
{
    if (_gbDivpInit == TRUE)
    {
        _gpDevNode = NULL;
        _gpPlatDev = NULL;
        _gpDev = NULL;
        _gbDivpInit = FALSE;
    }
}

MS_BOOL DRV_DIVP_OS_ClkOn(void)
{
    int iNumParents;
    struct clk **ppstDivpClks;
    const char *pClkori;

    DIVP_OS_CHECK_DEV();

    DIVP_DBG(DIVP_DBG_LV_MSG, "[%s] gDivpClk = %ld\n", __FUNCTION__, gDivpClk);

    iNumParents = CamOfClkGetParentCount(_gpDev->of_node);

    if (iNumParents > 0)
    {
        ppstDivpClks = CamOsMemAlloc(sizeof(struct clk *) * iNumParents);
        pClkori = CamOfClkGetParentName(_gpDev->of_node, 0);
        if (ppstDivpClks == NULL)
        {
            DIVP_ERR("[%s] ppstDivpClks malloc failed!\n", __FUNCTION__);
            return FALSE;
        }

        ppstDivpClks[0] = of_clk_get(_gpDev->of_node, 0);
        if (IS_ERR(ppstDivpClks[0]))
        {
            DIVP_ERR("[%s] Fail to get DIVP clk!\n", __FUNCTION__);
            CamOsMemRelease(ppstDivpClks);
            return FALSE;
        }

        if (gbClkRateEn)
        {
            CamClkSetRate(ppstDivpClks[0], CamClkRoundRate(ppstDivpClks[0], gDivpClk + 1000000));
        }

        DIVP_DBG(DIVP_DBG_LV_MSG, "[%s] iNumParents:%d! %s %ld\n", __FUNCTION__, iNumParents,
                 CamOfClkGetParentName(_gpDev->of_node, 0), CamClkRoundRate(ppstDivpClks[0], gDivpClk + 1000000));

        CamClkPrepareEnable(ppstDivpClks[0]);
        clk_put(ppstDivpClks[0]);
        CamOsMemRelease(ppstDivpClks);
    }

    return TRUE;
}

MS_BOOL DRV_DIVP_OS_ClkOff(void)
{
    int iNumParents, i;
    struct clk **ppstDivpClks;

    DIVP_OS_CHECK_DEV();

    iNumParents = CamOfClkGetParentCount(_gpDev->of_node);
    if (iNumParents > 0)
    {
        ppstDivpClks = CamOsMemAlloc(sizeof(struct clk *) * iNumParents);
        if (ppstDivpClks == NULL)
        {
            DIVP_ERR("[%s] ppstDivpClks malloc failed!\n", __FUNCTION__);
            return FALSE;
        }

        for (i = 0; i < iNumParents; i++)
        {
            ppstDivpClks[i] = of_clk_get(_gpDev->of_node, i);
            if (IS_ERR(ppstDivpClks[i]))
            {
                DIVP_ERR("[%s] Fail to get DIVP clk!\n", __FUNCTION__);
                break;
            }
            CamClkDisableUnprepare(ppstDivpClks[i]);
            clk_put(ppstDivpClks[i]);
        }
        CamOsMemRelease(ppstDivpClks);
    }

    return FALSE;
}

MS_BOOL DRV_DIVP_OS_GetIrqNum(MS_U32 *pu32IrqNum)
{
    DIVP_OS_CHECK_DEV();

    DIVP_DBG(DIVP_DBG_LV_MSG, "[%s] Virtual IRQ: %d\n", _gu32Irq);
    *pu32IrqNum = _gu32Irq;

    return FALSE;
}

EXPORT_SYMBOL(MHAL_DIVP_Init);
EXPORT_SYMBOL(MHAL_DIVP_DeInit);
EXPORT_SYMBOL(MHAL_DIVP_GetChipCapbility);
EXPORT_SYMBOL(MHAL_DIVP_CreateInstance);
EXPORT_SYMBOL(MHAL_DIVP_DestroyInstance);
EXPORT_SYMBOL(MHAL_DIVP_CaptureTiming);
EXPORT_SYMBOL(MHAL_DIVP_ProcessDramData);
EXPORT_SYMBOL(MHAL_DIVP_SetAttr);
EXPORT_SYMBOL(MHAL_DIVP_EnableFrameDoneIsr);
EXPORT_SYMBOL(MHAL_DIVP_CleanFrameDoneIsr);
EXPORT_SYMBOL(MHAL_DIVP_WaitCmdQFrameDone);
EXPORT_SYMBOL(MHAL_DIVP_GetIrqNum);
