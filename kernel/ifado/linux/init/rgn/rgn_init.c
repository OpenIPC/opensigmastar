#include <linux/kernel.h>
#include <linux/of.h>
#include <linux/platform_device.h>
#include "../../../impl/common/hal_common/mhal_common.h"
#include "../common/mi_common_internal.h"
#include "cam_os_wrapper.h"
#include "cam_sysfs.h"
#include "mi_common_datatype.h"

struct DRV_RGN_MODULE_Device_s
{
    int refCnt;
};

typedef struct DRV_RGN_MODULE_Device_s DRV_RGN_MODULE_Device_t;

int  rgn__module_init(void) __attribute__((weak));
void rgn__module_exit(void) __attribute__((weak));
MS_U32 MHAL_RGN_GetTargetMax(void);
MS_U32 MHAL_RGN_GetGopNumByType(MS_U32 eTargetType);
MS_S32 MHAL_RGN_SetIrqNum(MS_U32 eTargetType, MI_U8 u8Id, MI_U32 u32IrqNum);
void DRV_RGN_MoudleDeviceInit(void);
void DRV_RGN_ModuleDeviceDeinit(void);

static DRV_RGN_MODULE_Device_t g_tRgnDevice;

static struct platform_device g_stDrvRgnPlatformDevice = {
    .name = "rgn",
    .id   = 0,
};

void DRV_RGN_MoudleDeviceInit(void)
{
    int s32IrqIndex = 0;
    int s32IrqNum;
    MI_U8 i;
    MI_U8 j;

    if (g_tRgnDevice.refCnt == 0 && g_stDrvRgnPlatformDevice.dev.of_node == NULL)
    {
        g_stDrvRgnPlatformDevice.dev.of_node = of_find_compatible_node(NULL, NULL, "sstar,rgn");
        if (g_stDrvRgnPlatformDevice.dev.of_node == NULL)
        {
            return;
        }
    }
    g_tRgnDevice.refCnt++;
    for (i = 0; i < MHAL_RGN_GetTargetMax(); i++)
    {
        for (j = 0; j < MHAL_RGN_GetGopNumByType(i); j++)
        {
            s32IrqNum = CamOfIrqToResource(g_stDrvRgnPlatformDevice.dev.of_node, s32IrqIndex, NULL);
            if (s32IrqNum == 0)
            {
                CamOsPrintf("[RGN MODULE] Can't Get GOP_IRQ\n");
                return;
            }
            if (MHAL_RGN_SetIrqNum(i, j, s32IrqNum) == 0)
            {
                s32IrqIndex++;
            }
        }
    }
}

void DRV_RGN_ModuleDeviceDeinit(void)
{
    if (g_tRgnDevice.refCnt)
    {
        g_tRgnDevice.refCnt--;
    }
    if (g_tRgnDevice.refCnt == 0)
    {
        g_stDrvRgnPlatformDevice.dev.of_node = NULL;
    }
}

MI_MODULE_DEFINE(rgn, rgn__module_init, rgn__module_exit);
