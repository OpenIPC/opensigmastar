#include <linux/module.h>
#include <linux/fs.h>
#include <linux/cdev.h>
#include <linux/device.h>
#include <linux/err.h>
#include "ms_msys.h"
#include "cam_sysfs.h"
#include "../../../hal/common/pub/hal_ldc_def_all.h"
#include "cam_os_wrapper.h"
#include "../../pub/drv_ldc.h"

#define DRV_LDC_DEVICE_NAME  "ldc"
#define DRV_LDC_DEVICE_NAME1 "ldc1"
#define DRV_LDC_DEVICE_COUNT 1

typedef struct
{
    dev_t tDevNumber;
    int iRefCnt;
    struct cdev cdev;
    struct file_operations fops;
    struct device *devicenode;
} DrvLdcModuleDevice_t;

static DrvLdcModuleDevice_t g_stLdcDevice[2] = {
    {
        .tDevNumber = 0,
        .iRefCnt    = 0,
        .cdev =
            {
                .kobj  = {.name = DRV_LDC_DEVICE_NAME},
            },
        .devicenode = NULL,
    },
    {
        .tDevNumber = 1,
        .iRefCnt    = 0,
        .cdev =
            {
                .kobj  = {.name = DRV_LDC_DEVICE_NAME1},
            },
        .devicenode = NULL,
    },
};

static struct class *g_pstLdcClass[1];

static UINT32 g_u32LdcMaskTblEn = 0;
module_param(g_u32LdcMaskTblEn, int, 0644);

static UINT32 g_u32PreSetLdcClkRate = 0;
static INT32  g_s32PreSetLdcClkIdx  = -1;
module_param(g_u32PreSetLdcClkRate, int, 0644);
module_param(g_s32PreSetLdcClkIdx, int, 0644);

void DRV_LDC_Init_KernelModule(void)
{
    INT32  s32Ret;
    UINT32 id = 0;

    if (g_stLdcDevice[id].iRefCnt == 0)
    {
        g_stLdcDevice[id].iRefCnt++;

        LDC_MSG(128, "\n");

        s32Ret = alloc_chrdev_region(&g_stLdcDevice[id].tDevNumber, 0, DRV_LDC_DEVICE_COUNT, DRV_LDC_DEVICE_NAME);
        if (s32Ret < 0)
            LDC_ERR(133, "major number alloc fail\r\n");

        if (!g_pstLdcClass[id])
        {
            g_pstLdcClass[id] = msys_get_sysfs_class();
        }

        if (IS_ERR(g_pstLdcClass[id]))
        {
            LDC_ERR(148, "class_create() fail. Please exec [mknod] before operate the device\n");
        }
        else
        {
            cdev_init(&g_stLdcDevice[id].cdev, &g_stLdcDevice[id].fops);
            if (0 != cdev_add(&g_stLdcDevice[id].cdev, g_stLdcDevice[id].tDevNumber, DRV_LDC_DEVICE_COUNT))
                LDC_ERR(159, "Unable to add a character device\n");
        }

        if (g_stLdcDevice[id].devicenode == NULL && g_pstLdcClass[id])
        {
            g_stLdcDevice[id].devicenode =
                CamDeviceCreate(g_pstLdcClass[id], NULL, g_stLdcDevice[id].tDevNumber, NULL, DRV_LDC_DEVICE_NAME);
            if (NULL == g_stLdcDevice[id].devicenode)
                LDC_ERR(171, "device_create() fail\n");

            g_stLdcDevice[id].devicenode->id = id;
            DrvLdcInitializeSysfs(g_stLdcDevice[id].devicenode);
        }
    }
    else
    {
        g_stLdcDevice[id].iRefCnt++;
    }
}

void DRV_LDC_DeInit_KernelModule(void)
{
    INT32 id = 0;

    if (g_stLdcDevice[id].iRefCnt)
        g_stLdcDevice[id].iRefCnt--;

    if (g_stLdcDevice[id].iRefCnt == 0)
    {
        LDC_MSG(236, "\n");

        if (g_stLdcDevice[id].cdev.count)
        {
            cdev_del(&g_stLdcDevice[id].cdev);
        }

        CamDeviceDestroy(g_pstLdcClass[id], g_stLdcDevice[id].tDevNumber);

        unregister_chrdev_region(g_stLdcDevice[id].tDevNumber, DRV_LDC_DEVICE_COUNT);

        g_pstLdcClass[id]     = NULL;
        g_u32PreSetLdcClkRate = 0;
        g_s32PreSetLdcClkIdx  = -1;
    }
}

UINT32 DrvLdcGetMaskTableEnable(void)
{
    return g_u32LdcMaskTblEn;
}
