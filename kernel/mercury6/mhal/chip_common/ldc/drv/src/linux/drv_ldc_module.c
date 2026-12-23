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
#include "../../../hal/mercury6/pub/hal_ldc.h"

#define DRV_LDC_DEVICE_NAME     "ldc"
#define DRV_LDC_DEVICE_COUNT    1

typedef struct
{
    dev_t tDevNumber;
    int iRefCnt;
    struct cdev cdev;
    struct file_operations fops;
    struct device *devicenode;
} DrvLdcModuleDevice_t;

static DrvLdcModuleDevice_t m_stLdcDevice =
{
    .tDevNumber = 0,
    .iRefCnt = 0,
    .cdev =
    {
        .kobj = {.name = DRV_LDC_DEVICE_NAME, },
        .owner = THIS_MODULE,
    },
    .fops =
    {
        .owner = THIS_MODULE,
    },
    .devicenode = NULL,
};

static struct class *m_pstLdcClass = NULL;

static uint32 m_u32LdcMaskTblEn = 0;
module_param(m_u32LdcMaskTblEn, int, 0644);

static uint32 m_u32PreSetLdcClkRate = 0;
static int32 m_s32PreSetLdcClkIdx = -1;
module_param(m_u32PreSetLdcClkRate, int, 0644);
module_param(m_s32PreSetLdcClkIdx, int, 0644);

uint32 m_u32LdcOdLevel = 0;

void DRV_LDC_Init_KernelModule(void)
{
    int32 s32Ret;

    if (m_stLdcDevice.iRefCnt == 0)
    {
        m_stLdcDevice.iRefCnt++;

        LDC_MSG(106, "\n");

        s32Ret = alloc_chrdev_region(&m_stLdcDevice.tDevNumber, 0, DRV_LDC_DEVICE_COUNT, DRV_LDC_DEVICE_NAME);
        if (s32Ret < 0)
            LDC_ERR(110, "major number alloc fail\r\n");

        if (!m_pstLdcClass)
        {
            m_pstLdcClass = msys_get_sysfs_class();
        }

        if (IS_ERR(m_pstLdcClass))
        {
            LDC_ERR(122, "class_create() fail. Please exec [mknod] before operate the device\n");
            m_pstLdcClass = NULL;
        }
        else
        {
            cdev_init(&m_stLdcDevice.cdev, &m_stLdcDevice.fops);
            if (0 != cdev_add(&m_stLdcDevice.cdev, m_stLdcDevice.tDevNumber, DRV_LDC_DEVICE_COUNT))
                LDC_ERR(131, "Unable to add a character device\n");
        }

        if (m_stLdcDevice.devicenode == NULL && m_pstLdcClass)
        {
            m_stLdcDevice.devicenode = CamDeviceCreate(m_pstLdcClass, NULL, m_stLdcDevice.tDevNumber, NULL, DRV_LDC_DEVICE_NAME);
            if (NULL == m_stLdcDevice.devicenode)
                LDC_ERR(140, "device_create() fail\n");

            DRV_LDC_Init_Sysfs(m_stLdcDevice.devicenode);
        }
    }
    else
    {
        m_stLdcDevice.iRefCnt++;
    }
}

void DRV_LDC_Init_ClockSetting(void)
{
    uint32 u32DefClkIdx = 0;
    uint32 u32DefClkRate = 0;

    LDC_MSG(157, "\n");

    DRV_LDC_DevClkInit(0);

    if ((m_u32PreSetLdcClkRate == 0) && (m_s32PreSetLdcClkIdx == -1))
        u32DefClkRate = HAL_LDC_GetDefaultClockRateHz(m_u32LdcOdLevel, &u32DefClkIdx);

    if (m_u32PreSetLdcClkRate)
    {
        LDC_MSG(167, " Use Preset Rate [%d]\n", m_u32PreSetLdcClkRate);
        u32DefClkRate = m_u32PreSetLdcClkRate;
    }
    else if (m_s32PreSetLdcClkIdx != -1)
    {
        LDC_MSG(171, " Use Preset Idx [%d]\n", m_s32PreSetLdcClkIdx);
        if ((uint32)m_s32PreSetLdcClkIdx < HAL_LDC_GetSupportClockNum())
            u32DefClkRate = HAL_LDC_GetClockRateByIdx(m_s32PreSetLdcClkIdx);
    }
    else
    {
        LDC_MSG(175, " Use Default Clk [%d]\n", u32DefClkRate);
    }

    DRV_LDC_DevClkSetByRate(u32DefClkRate, 0);
}

void DRV_LDC_DeInit_KernelModule(void)
{
    if (m_stLdcDevice.iRefCnt)
        m_stLdcDevice.iRefCnt--;

    if (m_stLdcDevice.iRefCnt == 0)
    {
        LDC_MSG(188, "\n");

        if (m_stLdcDevice.cdev.count)
        {
            cdev_del(&m_stLdcDevice.cdev);
        }

        CamDeviceDestroy(m_pstLdcClass, m_stLdcDevice.tDevNumber);
        m_stLdcDevice.devicenode = NULL;

        unregister_chrdev_region(m_stLdcDevice.tDevNumber, DRV_LDC_DEVICE_COUNT);

        m_pstLdcClass = NULL;
        m_u32PreSetLdcClkRate = 0;
        m_s32PreSetLdcClkIdx = -1;
    }
}

void DRV_LDC_DeInit_ClockSetting(void)
{
    LDC_MSG(207, "\n");

    DRV_LDC_DevCloseClk(0);
    DRV_LDC_DevClkDeInit(0);
}

void DRV_LDC_ModulePreSetClkRate(uint32 u32ClockRate)
{
    m_u32PreSetLdcClkRate = u32ClockRate;
}

void DRV_LDC_ModulePreSetClkIdx(int32 s32ClockIdx)
{
    m_s32PreSetLdcClkIdx = s32ClockIdx;
}

uint32 DRV_LDC_GetMaskTblEn(void)
{
    return m_u32LdcMaskTblEn;
}
