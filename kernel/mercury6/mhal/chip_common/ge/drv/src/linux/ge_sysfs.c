#include "cam_os_wrapper.h"
#include "../../inc/drv_ge_os.h"
#include <linux/device.h>
#include <linux/string.h>
#include "cam_sysfs.h"
#include "../../inc/ge_sysfs.h"

ssize_t check_geclk_store(struct device *dev, struct device_attribute *attr, const char *buf, size_t n);
ssize_t check_geclk_show(struct device *dev, struct device_attribute *attr, char *buf);
void DrvGeSysfsInit(struct device *device);

static int g_clk_Msg = 0;

ssize_t check_geclk_store(struct device *dev, struct device_attribute *attr, const char *buf, size_t n)
{
    if (NULL != buf)
    {
        char *pBuf = (char *)buf;
        char *p_val;
        char *pName;
        int num;

        pName = strsep(&pBuf, " ");
        if (pName != NULL)
        {
            num = CamOsStrtol(pName, NULL, 10);

            pName = strsep(&pBuf, "=");
            if ((pName != NULL) && (strncmp(pName, "clk", 3) == 0))
            {
                p_val = strsep(&pBuf, " ");
                if (p_val != NULL)
                {
                    num = CamOsStrtol(p_val, NULL, 10);
                    if (num)
                    {
                        g_clk_Msg = num;
                        DrvDeOsSetClk(num);
                        CamOsPrintf("Geclk %d success \n", num);
                    }
                }
                return n;
            }
        }

        CamOsPrintf("echo [id] [clk=xxx] >geclk\n");
        CamOsPrintf("clk=\n");
        CamOsPrintf(" 0 (->clk_miu)\n");
        CamOsPrintf(" 216000000\n");
        CamOsPrintf(" 172800000\n");
        CamOsPrintf(" 144000000\n");
        CamOsPrintf(" 320000000\n");
        CamOsPrintf(" 384000000\n");
        CamOsPrintf(" 432000000\n");
        CamOsPrintf(" 240000000\n");
        CamOsPrintf(" 172800000\n");
    }

    return n;
}

ssize_t check_geclk_show(struct device *dev, struct device_attribute *attr, char *buf)
{
    char *str = buf;
    char *end = buf + PAGE_SIZE * 2;

    if (g_clk_Msg == 0)
        str += CamOsSnprintf(str, end - str, "GE Now_clk equal miu clk\n");
    else
        str += CamOsSnprintf(str, end - str, "GE Now_clk %d\n", g_clk_Msg);

    str += CamOsSnprintf(str, end - str, "======================== GE Clk Msg ========================\n");
    str += CamOsSnprintf(str, end - str, "  216000000\n");
    str += CamOsSnprintf(str, end - str, "  172800000\n");
    str += CamOsSnprintf(str, end - str, "  144000000\n");
    str += CamOsSnprintf(str, end - str, "  320000000\n");
    str += CamOsSnprintf(str, end - str, "  384000000\n");
    str += CamOsSnprintf(str, end - str, "  432000000\n");
    str += CamOsSnprintf(str, end - str, "  240000000\n");

    return (str - buf);
}

static DEVICE_ATTR(geclk, 0644, check_geclk_show, check_geclk_store);

void DrvGeSysfsInit(struct device *device)
{
    CamDeviceCreateFile(device, &dev_attr_geclk);
}
