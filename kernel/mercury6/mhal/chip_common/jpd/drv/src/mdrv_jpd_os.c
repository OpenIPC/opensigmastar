#include "../../../../include/common/mhal_common.h"
#include "cam_os_wrapper.h"
#include "../../hal/common/inc/njpeg_def.h"
#include "../inc/mdrv_jpd_st.h"
#include "../../hal/common/inc/MapiJPD.h"
#include <linux/kernel.h>
#include <linux/err.h>
#include <linux/string.h>
#include <linux/device.h>
#include <linux/of.h>
#include <linux/clk.h>
#include <linux/clk-provider.h>
#include <linux/platform_device.h>
#include "cam_sysfs.h"
#include "cam_clkgen.h"

#undef inline
#define inline inline __attribute__((unused)) notrace

#ifndef TRUE
#define TRUE                        1
#endif
#ifndef FALSE
#define FALSE                       0
#endif

int JpdDevClkRate(JPD_Dev_t *pJpdDev, int rate);
int JpdDevClkInit(JPD_Dev_t *pJpdDev, u32 uDevId, u32 clk_rate);
inline int JpdDevClkOn(JPD_Dev_t *pJpdDev, int bOn);
int JpdDevClkDeinit(JPD_Dev_t *pJpdDev);
MS_S32 JPD_OS_GetResourceBank(MS_S32 u32DevId, void **ppvLdcBase, MS_S32 *pu32Size);
MS_S32 JPD_OS_InitRegBase(int u32DevId, void *pJDDBase);
int DrvJpdOsSetClk(MS_U32 GE_Clk);
ssize_t check_jpdclk_store(struct device *dev, struct device_attribute *attr, const char *buf, size_t n);
ssize_t check_jpdclk_show(struct device *dev, struct device_attribute *attr, char *buf);
void DrvJPDSysfsInit(struct device *device);
MS_BOOL DrvJPDOsSetDeviceNode(void *pPlatFormDev);

unsigned int jpd_clock = JPD_CLKGEN_384MHZ;

int JpdDevClkRate(JPD_Dev_t *pJpdDev, int rate)
{
    int i, best = 0, r;
    struct clk *clock = pJpdDev->pClock[0];
    struct clk *clk;

    for (i = 0; i < 2; i++)
    {
        clk = CamClkGetParentByIndex(__CamClkGetHw(clock), i)->clk;
        if (!clk)
            break;

        r = CamClkGetRate(clk);

        if (best < rate && r > best)
            best = r;
        if (best > rate && r >= rate && r <= best)
            best = r;
    }

    return best;
}

int JpdDevClkInit(JPD_Dev_t *pJpdDev, u32 uDevId, u32 clk_rate)
{
    struct device_node *np;
    int clkrate;
    int i __maybe_unused;
    struct clk *clock;

    np = of_find_compatible_node(NULL, NULL, "sstar,njpd");

    clock = of_clk_get_by_name(np, "CKG_jpd");
    if (IS_ERR(clock))
    {
        CamOsPrintf("clock error\n");
    }
    else
    {
        pJpdDev->pClock[0] = clock;

        pJpdDev->nClkSelect = CamClkGetRate(clock);

        clock = of_clk_get(np, 1);
        if (!IS_ERR(clock))
        {
            pJpdDev->pClock[1] = clock;
        }

        clkrate = JpdDevClkRate(pJpdDev, clk_rate);

        if (CamClkSetRate(pJpdDev->pClock[0], clkrate) == 0)
        {
            pJpdDev->nClkSelect = clkrate;
            jpd_clock = clkrate;
        }
    }

    return 0;
}

inline int JpdDevClkOn(JPD_Dev_t *pJpdDev, int bOn)
{
    int i;
    struct clk *parent;
    struct clk *clk;

    if (!pJpdDev->pClock[0])
    {
        CamOsPrintf("invalid clk handle!\n");
        return -1;
    }

    if (!bOn)
    {
        for (i = 0; i < 2; i++)
        {
            clk = pJpdDev->pClock[i];
            if (!clk)
                break;

            parent = CamClkGetParentByIndex(__CamClkGetHw(clk), 0)->clk;
            CamClkSetParent(clk, parent);
            CamClkDisableUnprepare(clk);
        }
        pJpdDev->uClkEnabled = 0;
        return 0;
    }

    clk = pJpdDev->pClock[1];
    if (clk)
    {
        CamClkPrepareEnable(clk);
    }

    CamOsPrintf("enable clock[0] @%d(hz)\n", pJpdDev->nClkSelect);

    clk = pJpdDev->pClock[0];
    CamClkSetRate(clk, pJpdDev->nClkSelect);
    CamClkPrepareEnable(clk);

    pJpdDev->uClkEnabled = 1;
    return 0;
}

int JpdDevClkDeinit(JPD_Dev_t *pJpdDev)
{
    struct clk *clock __maybe_unused;

    if (!pJpdDev->pClock[0])
        return -1;
    if (pJpdDev->uClkEnabled)
        JpdDevClkOn(pJpdDev, 0);

    {
        int i;

        for (i = 0; i < 2 && pJpdDev->pClock[i]; i++)
            clk_put(pJpdDev->pClock[i]);
    }

    return 0;
}

MS_S32 JPD_OS_GetResourceBank(MS_S32 u32DevId, void **ppvLdcBase, MS_S32 *pu32Size)
{
    struct device_node *dev_node;
    struct resource res;
    char compatible[16];

    if (ppvLdcBase && pu32Size)
    {
        if (u32DevId == 0)
            CamOsSnprintf(compatible, sizeof(compatible), "sstar,njpd");
        else
            CamOsSnprintf(compatible, sizeof(compatible), "sstar,njpd%d", u32DevId);

        dev_node = of_find_compatible_node(NULL, NULL, compatible);

        if (!dev_node || CamOfAddressToResource(dev_node, 0, &res))
        {
            CamOsPrintf("Can't find dts node\n");
        }
        else
        {
            *ppvLdcBase = (void *)(unsigned long)(res.start - 0x1F000000 + 0xFD000000);
            *pu32Size = res.end - res.start;
            return 0;
        }
    }

    return -1;
}

MS_S32 JPD_OS_InitRegBase(int u32DevId, void *pJDDBase)
{
    MDrv_NJPD_InitRegBase(u32DevId, (MS_U64)(long)pJDDBase);

    return 0;
}

struct device_node *gpJPDDeviceNode = NULL;

int DrvJpdOsSetClk(MS_U32 GE_Clk)
{
    int ret;
    int num_parents, i;
    struct clk **Jpd_clks;

    if (gpJPDDeviceNode)
    {
        num_parents = CamOfClkGetParentCount(gpJPDDeviceNode);
        if (num_parents < 0)
        {
            printk("[%s] Fail to get parent count! Error Number : %d\n", __func__, num_parents);
        }
        else
        {
            Jpd_clks = (struct clk **)CamOsMemAlloc((sizeof(struct clk *) * num_parents));
            if (Jpd_clks == NULL)
            {
                return 0;
            }

            for (i = 0; i < num_parents; i++)
            {
                Jpd_clks[i] = of_clk_get(gpJPDDeviceNode, i);
                if (IS_ERR(Jpd_clks[i]))
                {
                    printk("[%s] Fail to get clk!\n", __func__);
                }

                ret = CamClkSetRate(Jpd_clks[i], GE_Clk);
                CamClkPrepareEnable(Jpd_clks[i]);
                clk_put(Jpd_clks[i]);
            }

            CamOsMemRelease(Jpd_clks);
        }
    }

    return 0;
}

static int Jpdclk[2] = {JPD_CLKGEN_432MHZ, JPD_CLKGEN_432MHZ};

ssize_t check_jpdclk_store(struct device *dev, struct device_attribute *attr, const char *buf, size_t n)
{
    if (NULL != buf)
    {
        char *pBuf = (char *)buf;
        char *p_val;
        char *pName;
        int id, num;

        pName = strsep(&pBuf, " ");
        if (pName != NULL)
        {
            id = CamOsStrtol(pName, NULL, 10);
            if (id == 0)
            {
                pName = strsep(&pBuf, "=");
                if ((pName != NULL) && (strncmp(pName, "clk", 3) == 0))
                {
                    p_val = strsep(&pBuf, " ");
                    if (p_val != NULL)
                    {
                        num = CamOsStrtol(p_val, NULL, 10);
                        if (num)
                        {
                            Jpdclk[id] = num;
                            DrvJpdOsSetClk(num);
                            printk("[JPDMODULE] jpd set %d clk success.\n", num);
                        }
                        return n;
                    }
                }
            }
        }

        CamOsPrintf("echo [id] [clk=xxx] >jpdclk\n");
        CamOsPrintf("clk=\n");
        CamOsPrintf(" %d\n", JPD_CLKGEN_432MHZ);
        CamOsPrintf(" %d\n", JPD_CLKGEN_384MHZ);
        CamOsPrintf(" %d\n", JPD_CLKGEN_320MHZ);
        CamOsPrintf(" %d\n", JPD_CLKGEN_288MHZ);
        CamOsPrintf(" %d\n", JPD_CLKGEN_172P8MHZ);
        CamOsPrintf(" %d\n", JPD_CLKGEN_240MHZ);
    }

    return n;
}

ssize_t check_jpdclk_show(struct device *dev, struct device_attribute *attr, char *buf)
{
    char *str = buf;
    char *end = buf + PAGE_SIZE * 2;

    CamOsPrintf("Now JPDclk = %d\n", Jpdclk[0]);

    str += CamOsSnprintf(str, end - str, "======================== JPD All Clk Msg ========================\n");
    str += CamOsSnprintf(str, end - str, " %d\n", JPD_CLKGEN_432MHZ);
    str += CamOsSnprintf(str, end - str, " %d\n", JPD_CLKGEN_384MHZ);
    str += CamOsSnprintf(str, end - str, " %d\n", JPD_CLKGEN_320MHZ);
    str += CamOsSnprintf(str, end - str, " %d\n", JPD_CLKGEN_288MHZ);
    str += CamOsSnprintf(str, end - str, " %d\n", JPD_CLKGEN_172P8MHZ);
    str += CamOsSnprintf(str, end - str, " %d\n", JPD_CLKGEN_240MHZ);

    return (str - buf);
}

static DEVICE_ATTR(jpdclk, 0644, check_jpdclk_show, check_jpdclk_store);

void DrvJPDSysfsInit(struct device *device)
{
    CamDeviceCreateFile(device, &dev_attr_jpdclk);
}

MS_BOOL DrvJPDOsSetDeviceNode(void *pPlatFormDev)
{
    gpJPDDeviceNode = ((struct platform_device *)pPlatFormDev)->dev.of_node;

    if (gpJPDDeviceNode)
    {
        return TRUE;
    }
    else
    {
        return FALSE;
    }
}
