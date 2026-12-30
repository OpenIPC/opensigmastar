#include <linux/kernel.h>
#include <linux/device.h>
#include "../../../../cmdq_service/drv/pub/mhal_cmdq.h"
#include "../../../common/drv_ms_isp_general.h"
#include "../../../../mload/hal/infinity6b0/inc/hal_mload.h"
#include "../../pub/drv_isp_shadow.h"
#include "../../pub/drv_isp.h"
#include "../../../hal/infinity6b0/pub/hal_interrupt_handler.h"
#include "cam_os_wrapper.h"
#include "cam_sysfs.h"

extern ISP_DRV_HANDLE gIspDrvHandle;
extern IspIsrStatis_t gIspInts;

u32 DrvIspModuleGetClkRate(void);
void DrvIspModuleSetClkRate(struct platform_device *pdev, u32 u32ClkRate);
void DrvIspModuleCloseClk(struct platform_device *pdev);
void DrvIspModulePreSetClkRate(u32 u32ClockRate);
int DrvIsp_ForceIpReset(ISP_DRV_HANDLE handle, u32 u32ResetFlag);

static ssize_t isp_ints_show(struct device *dev, struct device_attribute *attr, char *buf);
static ssize_t isp_info_show(struct device *dev, struct device_attribute *attr, char *buf);
static ssize_t isp_clk_show(struct device *dev, struct device_attribute *attr, char *buf);
static ssize_t isp_clk_store(struct device *dev, struct device_attribute *attr, const char *buf, size_t count);
static ssize_t isp_reset_show(struct device *dev, struct device_attribute *attr, char *buf);
static ssize_t isp_reset_store(struct device *dev, struct device_attribute *attr, const char *buf, size_t count);
int isp_create_attr_file(struct device *dev);
void isp_remove_bin_file(struct device *dev);

static ssize_t isp_ints_show(struct device *dev, struct device_attribute *attr, char *buf)
{
    char *str = buf;
    char *end = buf + PAGE_SIZE;

    str += HalIsp_ShowInts(str, end - str);
    return (str - buf);
}

DEVICE_ATTR(isp_ints, 0444, isp_ints_show, NULL);

static ssize_t isp_info_show(struct device *dev, struct device_attribute *attr, char *buf)
{
    char *str = buf;
    char *end = buf + PAGE_SIZE;

    str += DrvIsp_ShowIspInfo(gIspDrvHandle, str, end - str);
    return (str - buf);
}

DEVICE_ATTR(isp_info, 0444, isp_info_show, NULL);

static ssize_t isp_clk_show(struct device *dev, struct device_attribute *attr, char *buf)
{
    char *str = buf;

    str += CamOsSnprintf(str, PAGE_SIZE, "%lu\n", DrvIspModuleGetClkRate());
    return (str - buf);
}

static ssize_t isp_clk_store(struct device *dev, struct device_attribute *attr, const char *buf, size_t count)
{
    char *str = (char *)buf;
    char *end = (char *)buf + PAGE_SIZE;
    uint32_t assigned_rate;

    if (NULL != buf)
    {
        assigned_rate = simple_strtoul(str, &end, 10);
        if (assigned_rate)
        {
            DrvIspModuleSetClkRate(NULL, assigned_rate);
            DrvIspModulePreSetClkRate(assigned_rate);
        }
        else
        {
            DrvIspModuleCloseClk(NULL);
        }
        return count;
    }
    return 0;
}

DEVICE_ATTR(isp_clk, 0600, isp_clk_show, isp_clk_store);

static ssize_t isp_reset_show(struct device *dev, struct device_attribute *attr, char *buf)
{
    return CamOsSnprintf(buf, PAGE_SIZE, "1: ISP All reset\n2: ISP channel 1 reset\n4: ISP 3DNR reset\n8: ISP ROT reset\n");
}

static ssize_t isp_reset_store(struct device *dev, struct device_attribute *attr, const char *buf, size_t count)
{
    char *str = (char *)buf;
    char *end = (char *)buf + PAGE_SIZE;
    uint32_t flag;

    flag = simple_strtoul(str, &end, 10);
    DrvIsp_ForceIpReset(gIspDrvHandle, flag);
    return count;
}

DEVICE_ATTR(isp_reset, 0600, isp_reset_show, isp_reset_store);

int isp_create_attr_file(struct device *dev)
{
    int error = -EINVAL;

    if (dev != NULL)
    {
        memset(&gIspInts, 0, sizeof(IspIsrStatis_t));
        error = CamDeviceCreateFile(dev, &dev_attr_isp_ints);
        error = CamDeviceCreateFile(dev, &dev_attr_isp_info);
        error = CamDeviceCreateFile(dev, &dev_attr_isp_clk);
        error = CamDeviceCreateFile(dev, &dev_attr_isp_reset);
    }
    return error;
}

void isp_remove_bin_file(struct device *dev)
{
    CamDeviceRemoveFile(dev, &dev_attr_isp_ints);
    CamDeviceRemoveFile(dev, &dev_attr_isp_clk);
    CamDeviceRemoveFile(dev, &dev_attr_isp_reset);
}
