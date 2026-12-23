#include "cam_os_wrapper.h"
#include "../../../../hal/common/inc/mhve_def.h"
#include "../../../common/inc/drv_venc_sys.h"
#include "../../../common/inc/drv_vcodec_common.h"
#include "../../sstar_v3/inc/drv_jpe_dev.h"
#include "../inc/drv_jpe_module.h"
#include <linux/kernel.h>
#include <linux/string.h>
#include <linux/sysfs.h>
#include <linux/clk.h>
#include <linux/clk-provider.h>
#include "cam_clkgen.h"
#include "cam_sysfs.h"

#define VEN_ERR(fmt, args...) CamOsPrintf("[ven-e][%s] " fmt, g_stVenLogFilters[ven_log_tag].tagStr, ##args)

#define JPE_MAX_DEVICE_NUM 1
#define JPE_CLK_MAX_PARENT 6

static const ven_tag_e ven_log_tag = VEN_LOG_TAG_JPE_DEFAULT;

static ssize_t _DrvJpeSysGetClock(struct device *pstDev, struct device_attribute *pstDevAttr, char *pu8Buf)
{
    struct JpeDeviceNode *pstJpeDeviceNode = (struct JpeDeviceNode *)pstDev->platform_data;
    JpeDev_t *            pstJpeDev;
    struct clk_hw *       pstClkHw;
    struct clk_hw *       pstParentHw;
    struct clk *          pstCkgClock;
    ssize_t               s32Ret = 0;
    int                   s32Len;
    int                   s32ClkIdx;
    uint32                u32MaxClk;
    unsigned int          u32ClkRate;
    u32                   u32DevId;

    for (u32DevId = 0; u32DevId < JPE_MAX_DEVICE_NUM; u32DevId++)
    {
        pstJpeDev = pstJpeDeviceNode->pstJpeDev[u32DevId];
        if (!pstJpeDev)
            continue;

        u32MaxClk   = pstJpeDev->s32MaxClk;
        pstCkgClock = pstJpeDev->pClock[0];
        if (!pstCkgClock)
        {
            VEN_ERR("venclk= NULL\n");
            return 0;
        }

        pstClkHw = __CamClkGetHw(pstCkgClock);
        if (!pstClkHw)
        {
            VEN_ERR("pstClkHw = NULL\n");
            return 0;
        }

        s32Len = sprintf(pu8Buf, "-------Device %d---------\n", u32DevId);
        s32Ret += s32Len;
        pu8Buf += s32Len;

        CamOsMutexLock(&pstJpeDev->stStreamMutex);
        s32ClkIdx = 0;
        while (1)
        {
            char u8CurlMark[8] = {0};

            pstParentHw = CamClkGetParentByIndex(pstClkHw, s32ClkIdx++);
            if (!pstParentHw || !pstParentHw->clk)
                break;

            u32ClkRate = CamClkGetRate(pstParentHw->clk);
            if (u32ClkRate <= 1 || DrvVcodecClockSpecialSourceDisable(u32ClkRate))
                continue;

            if (u32ClkRate <= u32MaxClk)
            {
                if (pstJpeDev->u32ClockRate == u32ClkRate
                    || (pstJpeDev->u32ClockRate == 0 && DrvJpeClkGetClock(u32DevId) == u32ClkRate))
                    CamOsSnprintf(u8CurlMark, sizeof(u8CurlMark), " <--");

                s32Len = sprintf(pu8Buf, " %d%s\n", u32ClkRate, u8CurlMark);
                s32Ret += s32Len;
                pu8Buf += s32Len;
            }
        }
        CamOsMutexUnlock(&pstJpeDev->stStreamMutex);
    }

    return s32Ret;
}

static inline uint32 _DrvJpeSysGetClkRate(struct clk *pstCkgClock, uint32 u32Rate)
{
    int         i;
    uint32      u32Best = 0, u32ClkRate;
    struct clk *pstClock;

    for (i = 0; i < JPE_CLK_MAX_PARENT; i++)
    {
        pstClock = CamClkGetParentByIndex(__CamClkGetHw(pstCkgClock), i)->clk;
        if (!pstClock)
            break;

        u32ClkRate = CamClkGetRate(pstClock);
        if (DrvVcodecClockSpecialSourceDisable(u32ClkRate))
            continue;

        if (u32Best < u32Rate && u32ClkRate > u32Best)
            u32Best = u32ClkRate;
        if (u32Best > u32Rate && u32ClkRate >= u32Rate && u32ClkRate <= u32Best)
            u32Best = u32ClkRate;
    }

    return u32Best;
}

static ssize_t _DrvJpeSysSetClock(struct device *pstDev, struct device_attribute *pstDevAttr, const char *pu8Buf,
                                  size_t count)
{
    struct JpeDeviceNode *pstJpeDeviceNode = (struct JpeDeviceNode *)pstDev->platform_data;
    JpeDev_t *            pstJpeDev;
    struct clk *          pstCkgClock;
    u32                   u32Rate  = 0;
    u32                   u32DevId = 0;

    if (DrvVcodecClockStringParser(pu8Buf, count, &u32Rate, &u32DevId))
        return count;

    if (u32DevId >= JPE_MAX_DEVICE_NUM)
    {
        VEN_ERR("invalid device Id %d\n", u32DevId);
        return count;
    }

    pstJpeDev   = pstJpeDeviceNode->pstJpeDev[u32DevId];
    pstCkgClock = pstJpeDev->pClock[0];

    CamOsMutexLock(&pstJpeDev->stStreamMutex);
    if (u32Rate == 0)
        u32Rate = 1;
    else if (u32Rate > pstJpeDev->s32MaxClk)
        u32Rate = pstJpeDev->s32MaxClk;

    u32Rate = _DrvJpeSysGetClkRate(pstCkgClock, u32Rate);
    if (!CamClkSetRate(pstCkgClock, u32Rate))
    {
        pstJpeDev->u32ClockRate = u32Rate;
        DrvJpeClkSetClock(u32DevId, u32Rate);
        DrvJpeClkSetCycle(pstJpeDev, u32Rate);
    }
    CamOsMutexUnlock(&pstJpeDev->stStreamMutex);

    return count;
}

DEVICE_ATTR(jpe_clock, 0600, _DrvJpeSysGetClock, _DrvJpeSysSetClock);

void DrvJpeSysInit(void *pDev, const char *u8Type)
{
    struct JpeDeviceNode *pstJpeDeviceNode = (struct JpeDeviceNode *)pDev;

    if (!pstJpeDeviceNode->dev)
        return;

    if (CamSysfsCreateLink(&pstJpeDeviceNode->pstPlatformDevice->dev.parent->kobj, &pstJpeDeviceNode->dev->kobj, "jpe"))
    {
        VEN_ERR("jpe CamSysfsCreateLink fail\n");
        return;
    }

    CamDeviceCreateFile(pstJpeDeviceNode->dev, &dev_attr_jpe_clock);
}

void DrvJpeSysDeinit(void *pDev, const char *u8Type)
{
    struct JpeDeviceNode *pstJpeDeviceNode = (struct JpeDeviceNode *)pDev;

    CamDeviceRemoveFile(pstJpeDeviceNode->dev, &dev_attr_jpe_clock);
    CamSysfsDeleteLink(&pstJpeDeviceNode->pstPlatformDevice->dev.parent->kobj, &pstJpeDeviceNode->dev->kobj, "jpe");
}
