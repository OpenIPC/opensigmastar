#include <linux/kernel.h>
#include <linux/device.h>
#include "cam_sysfs.h"
#include "../../../../cmdq/drv/pub/mhal_cmdq.h"
#include "../../../common/drv_ms_isp_general.h"
#include "../../../../mload/hal/infinity6c/inc/hal_mload.h"
#include "../../pub/drv_isp_shadow.h"
#include "../../pub/drv_isp.h"
#include "../../../hal/infinity6c/pub/hal_interrupt_handler.h"
#include "cam_os_wrapper.h"

struct IspDevMap_s
{
    struct device *sysfs_dev;
};

typedef struct IspDevMap_s IspDevMap_t;

#define MAX_ISP_DEV_NUM 1

extern ISP_DRV_HANDLE g_pIspDrvHandle[1];
extern IspIsrStatis_t g_stIspInts[1];

u32 DrvIspModuleGetClkRate(u32 nDevId);
void DrvIspModuleSetClkRate(u32 nDevId, struct platform_device *pdev, u32 u32ClkRate);
void DrvIspModuleCloseClk(u32 nDevId, struct platform_device *pdev);
void DrvIspModulePreSetClkRate(u32 nDevId, u32 u32ClockRate);
int DrvIspForceIpReset(u32 nDevId, ISP_DRV_HANDLE handle, u32 u32ResetFlag);

static inline u32 _DrvIspGetDevIdByDeviceNode(struct device *dev);
static ssize_t _DrvIspIntsShow(struct device *dev, struct device_attribute *attr, char *buf);
static ssize_t _DrvIspInfoShow(struct device *dev, struct device_attribute *attr, char *buf);
static ssize_t _DrvIspClkShow(struct device *dev, struct device_attribute *attr, char *buf);
static ssize_t _DrvIspClkStore(struct device *dev, struct device_attribute *attr, const char *buf, size_t count);
static ssize_t _DrvIspResetShow(struct device *dev, struct device_attribute *attr, char *buf);
static ssize_t _DrvIspResetStore(struct device *dev, struct device_attribute *attr, const char *buf, size_t count);
int DrvIspCreateAttrFile(u32 nDevId, struct device *dev);
void DrvIspRemoveBinFile(struct device *dev);

static IspDevMap_t g_stIspDevMap[MAX_ISP_DEV_NUM];

static inline u32 _DrvIspGetDevIdByDeviceNode(struct device *dev)
{
    u32 i, nId = 0;

    for (i = 0; i < MAX_ISP_DEV_NUM; i++)
    {
        if (g_stIspDevMap[i].sysfs_dev == dev)
            nId = i;
    }
    return nId;
}

static ssize_t _DrvIspIntsShow(struct device *dev, struct device_attribute *attr, char *buf)
{
    char *str = buf;
    char *end = buf + PAGE_SIZE;
    u32 nDevId = _DrvIspGetDevIdByDeviceNode(dev);

    str += HalIspShowInts(nDevId, str, end - str);
    return (str - buf);
}

DEVICE_ATTR(isp_ints, 0444, _DrvIspIntsShow, NULL);

static ssize_t _DrvIspInfoShow(struct device *dev, struct device_attribute *attr, char *buf)
{
    char *str = buf;
    char *end = buf + PAGE_SIZE;
    u32 nDevId = _DrvIspGetDevIdByDeviceNode(dev);

    str += DrvIspShowIspInfo(g_pIspDrvHandle[nDevId], str, end - str);
    return (str - buf);
}

DEVICE_ATTR(isp_info, 0444, _DrvIspInfoShow, NULL);

static ssize_t _DrvIspClkShow(struct device *dev, struct device_attribute *attr, char *buf)
{
    char *str = buf;
    u32 nDevId = _DrvIspGetDevIdByDeviceNode(dev);

    str += CamOsSnprintf(str, PAGE_SIZE, "%lu\n", DrvIspModuleGetClkRate(nDevId));
    return (str - buf);
}

static ssize_t _DrvIspClkStore(struct device *dev, struct device_attribute *attr, const char *buf, size_t count)
{
    char *str = (char *)buf;
    char *end = (char *)buf + PAGE_SIZE;
    uint32_t u32AssignedRate;
    u32 nDevId = _DrvIspGetDevIdByDeviceNode(dev);

    if (NULL != buf)
    {
        u32AssignedRate = simple_strtoul(str, &end, 10);
        if (u32AssignedRate)
        {
            DrvIspModuleSetClkRate(nDevId, NULL, u32AssignedRate);
            DrvIspModulePreSetClkRate(nDevId, u32AssignedRate);
        }
        else
        {
            DrvIspModuleCloseClk(nDevId, NULL);
        }
        return count;
    }
    return 0;
}

DEVICE_ATTR(isp_clk, 0600, _DrvIspClkShow, _DrvIspClkStore);

static ssize_t _DrvIspResetShow(struct device *dev, struct device_attribute *attr, char *buf)
{
    return CamOsSnprintf(buf, PAGE_SIZE, "1: ISP All reset\n2: ISP channel 1 reset\n4: ISP 3DNR reset\n8: ISP ROT reset\n");
}

static ssize_t _DrvIspResetStore(struct device *dev, struct device_attribute *attr, const char *buf, size_t count)
{
    char *str = (char *)buf;
    char *end = (char *)buf + PAGE_SIZE;
    uint32_t flag;
    u32 nDevId = _DrvIspGetDevIdByDeviceNode(dev);

    flag = simple_strtoul(str, &end, 10);
    DrvIspForceIpReset(nDevId, g_pIspDrvHandle[nDevId], flag);
    return count;
}

DEVICE_ATTR(isp_reset, 0600, _DrvIspResetShow, _DrvIspResetStore);

int DrvIspCreateAttrFile(u32 nDevId, struct device *dev)
{
    int error = -EINVAL;

    if (dev != NULL && nDevId < MAX_ISP_DEV_NUM)
    {
        g_stIspDevMap[nDevId].sysfs_dev = dev;
        memset(&g_stIspInts[nDevId], 0, sizeof(IspIsrStatis_t));
        error = CamDeviceCreateFile(dev, &dev_attr_isp_ints);
        error = CamDeviceCreateFile(dev, &dev_attr_isp_info);
        error = CamDeviceCreateFile(dev, &dev_attr_isp_clk);
        error = CamDeviceCreateFile(dev, &dev_attr_isp_reset);
    }
    return error;
}

void DrvIspRemoveBinFile(struct device *dev)
{
    CamDeviceRemoveFile(dev, &dev_attr_isp_ints);
    CamDeviceRemoveFile(dev, &dev_attr_isp_clk);
    CamDeviceRemoveFile(dev, &dev_attr_isp_reset);
}
