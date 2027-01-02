#include <linux/module.h>
#include <linux/fs.h>
#include <linux/cdev.h>
#include <linux/device.h>
#include <linux/err.h>
#include "../../pub/drv_dis.h"
#include "ms_msys.h"
#include "cam_sysfs.h"

#define DRV_DIS_DEVICE_NAME     "dis"
#define DRV_DIS_DEVICE_COUNT    1

typedef struct
{
    dev_t tDevNumber;
    int iRefCnt;
    struct cdev cdev;
    struct file_operations fops;
    struct device *devicenode;
} DrvDisModuleDevice_t;

static DrvDisModuleDevice_t m_stDisDevice =
{
    .tDevNumber = 0,
    .iRefCnt = 0,
    .cdev =
    {
        .kobj = {.name = DRV_DIS_DEVICE_NAME, },
        .owner = THIS_MODULE,
    },
    .fops =
    {
        .owner = THIS_MODULE,
    },
    .devicenode = NULL,
};

static struct class *m_pstDisClass = NULL;

void DRV_DIS_Init_KernelModule(void)
{
    if (m_stDisDevice.iRefCnt == 0)
    {
        m_stDisDevice.iRefCnt++;
        if (alloc_chrdev_region(&m_stDisDevice.tDevNumber, 0, DRV_DIS_DEVICE_COUNT, DRV_DIS_DEVICE_NAME) < 0)
            DIS_ERR(97, "major number alloc fail\r\n");
        if (!m_pstDisClass)
            m_pstDisClass = msys_get_sysfs_class();
        if (IS_ERR(m_pstDisClass))
        {
            DIS_ERR(109, "class_create() fail. Please exec [mknod] before operate the device\n");
        }
        else
        {
            cdev_init(&m_stDisDevice.cdev, &m_stDisDevice.fops);
            if (0 != cdev_add(&m_stDisDevice.cdev, m_stDisDevice.tDevNumber, DRV_DIS_DEVICE_COUNT))
                DIS_ERR(118, "Unable to add a character device\n");
        }
        if (m_stDisDevice.devicenode == NULL && m_pstDisClass)
        {
            m_stDisDevice.devicenode = CamDeviceCreate(m_pstDisClass, NULL, m_stDisDevice.tDevNumber, NULL, DRV_DIS_DEVICE_NAME);
            if (NULL == m_stDisDevice.devicenode)
                DIS_ERR(127, "device_create() fail\n");
            DRV_DIS_Init_Sysfs(m_stDisDevice.devicenode);
        }
    }
    else
        m_stDisDevice.iRefCnt++;
}

void DRV_DIS_DeInit_KernelModule(void)
{
    if (m_stDisDevice.iRefCnt)
        m_stDisDevice.iRefCnt--;
    if (m_stDisDevice.iRefCnt == 0)
    {
        if (m_stDisDevice.cdev.count)
            cdev_del(&m_stDisDevice.cdev);
        CamDeviceDestroy(m_pstDisClass, m_stDisDevice.tDevNumber);
        unregister_chrdev_region(m_stDisDevice.tDevNumber, DRV_DIS_DEVICE_COUNT);
        m_pstDisClass = NULL;
        m_stDisDevice.devicenode = NULL;
    }
}
