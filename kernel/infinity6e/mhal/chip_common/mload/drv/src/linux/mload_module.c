#include <linux/module.h>
#include <linux/kernel.h>
#include <linux/fs.h>
#include <linux/cdev.h>
#include <linux/device.h>
#include <linux/uaccess.h>
#include <linux/vmalloc.h>
#include <linux/string.h>
#include <linux/io.h>
#include "cam_os_wrapper.h"
#include "../../../../common/hal_isp_cmdq_if.h"
#include "../../inc/mload_common.h"
#include "../../../hal/infinity6e/inc/hal_mload.h"
#include "../../pub/mdrv_mload.h"
#include "../../inc/drv_mload.h"
#include "cam_fs_wrapper.h"
#include "cam_sysfs.h"

MloadCmdqIf_t *IspMLoadChangeCmdqIF(MLOAD_HANDLE handle, MloadCmdqIf_t *pNew);
int IspMLoadTableSet(MLOAD_HANDLE handle, int id, void *table);
int IspMLoadApply(MLOAD_HANDLE handle, int nReserved);
int SclMLoadApply(MLOAD_HANDLE handle);

void MloadWarperInit(void);
void MloadWarperDeInit(void);
static ssize_t mload_combie_call_store(struct device *dev, struct device_attribute *attr, const char *buf, size_t n);
static ssize_t mload_combie_call_show(struct device *dev, struct device_attribute *attr, char *buf);
static ssize_t mload_info_call_store(struct device *dev, struct device_attribute *attr, const char *buf, size_t n);
static ssize_t mload_info_call_show(struct device *dev, struct device_attribute *attr, char *buf);
static ssize_t mload_sram_call_store(struct device *dev, struct device_attribute *attr, const char *buf, size_t n);
static ssize_t mload_sram_call_show(struct device *dev, struct device_attribute *attr, char *buf);
static ssize_t mload_fread(struct file *fp, char *buf, size_t size, loff_t *ppos);
static ssize_t mload_fwrite(struct file *fp, const char *buf, size_t size, loff_t *ppos);
static long int mload_ioctl(struct file *filp, unsigned int cmd, long unsigned int arg);
int mload_open(struct inode *inode, struct file *filp);
int mload_release(struct inode *inode, struct file *filp);
int mload_init(void);
void mload_cleanup(void);

#define MLOAD_MAX_HANDLE 4
#define SYSFS_MLOAD_BUFF_SIZE 4096
#define SYSFS_COMBIE_STATUS_NUM 60
#define MLOAD_DOMAIN_SCL 0x1
#define MLOAD_DOMAIN_ISP 0x2
#define MLOAD_DOMAIN_UT 0x80

static int Major;
static dev_t dev_no;
static dev_t dev;
struct cdev *kernel_cdev;
static struct class *c1;

struct device *pDev;

int g_iSysfsMloadBuffSize = 0;
char *g_ptSysfsMloadBuff = NULL;

typedef struct
{
    MLOAD_HANDLE handle;
    void *pMloadShd;
    int iTypes;
    int IDs[15];
} SYSFS_COMBIE_STATUS_T;

SYSFS_COMBIE_STATUS_T g_tSysfsCombieStatus[SYSFS_COMBIE_STATUS_NUM];
int g_iSysfsCombieStatusIndex = 0;
int g_iSysfsCombieFlag = 1;

int g_iIoctl_Mload_Domain = MLOAD_DOMAIN_SCL | MLOAD_DOMAIN_ISP;

MLOAD_HANDLE g_MloadUT_hnd = NULL;
void *g_pMloadUT_Shd = NULL;

extern void *gpIoBase;
extern MLOAD_HANDLE g_tBakMloadHandle[MLOAD_MAX_HANDLE];

void IspMLoadReleaseModule(void);

void MloadWarperInit(void)
{
    if (gpIoBase == NULL)
    {
        gpIoBase = ioremap(0x1F000000, 0x400000);
    }
}
EXPORT_SYMBOL(MloadWarperInit);

void MloadWarperDeInit(void)
{
    if (gpIoBase)
    {
        iounmap(gpIoBase);
    }
}

static ssize_t mload_combie_call_store(struct device *dev, struct device_attribute *attr, const char *buf, size_t n)
{
    if (NULL != buf)
    {
        return n;
    }

    return 0;
}

static ssize_t mload_combie_call_show(struct device *dev, struct device_attribute *attr, char *buf)
{
    char *sStr = buf;
    char *end = buf + PAGE_SIZE;
    int i, j;

    g_iSysfsCombieFlag = 0;

    sStr += scnprintf(sStr, end - sStr, "\n[Mload]Combie...Work=%d", g_iSysfsCombieStatusIndex);

    for (i = 0; i < SYSFS_COMBIE_STATUS_NUM; i++)
    {
        sStr += scnprintf(sStr, end - sStr, "\n[%d],hnd=%X,Shd=%X,Types=0x%x", i, (u32)g_tSysfsCombieStatus[i].handle,
                        (u32)g_tSysfsCombieStatus[i].pMloadShd, g_tSysfsCombieStatus[i].iTypes);
        for (j = 0; j < 15; j++)
        {
            sStr += scnprintf(sStr, end - sStr, "\n=%d", g_tSysfsCombieStatus[i].IDs[j]);
            if (g_tSysfsCombieStatus[i].IDs[j] == -1)
                break;
        }
    }

    return (sStr - buf);
}

static DEVICE_ATTR(combie, 0644, mload_combie_call_show, mload_combie_call_store);

static ssize_t mload_info_call_store(struct device *dev, struct device_attribute *attr, const char *buf, size_t n)
{
    if (NULL != buf)
    {
        return n;
    }

    return 0;
}

static ssize_t mload_info_call_show(struct device *dev, struct device_attribute *attr, char *buf)
{
    char *sStr = buf;
    int i;

    for (i = 0; i < MLOAD_MAX_HANDLE; i++)
    {
        if (g_tBakMloadHandle[i])
        {
            mload_handle *ptTempHandle = (mload_handle *)g_tBakMloadHandle[i];

            sStr += sprintf(sStr, "\n[Mload] Index = %d, handle = %d", i, (int)ptTempHandle);
            sStr += sprintf(sStr, "\nWorking = %d", ptTempHandle->iMloadWorkingQueueIndex);
            sStr += sprintf(sStr, "\nAvailable = %d", ptTempHandle->iMloadAvailableCounter);
            sStr += sprintf(sStr, "\nAllocated = %d", ptTempHandle->iMloadAllocatedCounter);
            sStr += sprintf(sStr, "\niDbgMaxAllocated = %d", ptTempHandle->iDbgMaxAllocated);
            sStr += sprintf(sStr, "\niDbgErrorFlag = 0x%x\n", ptTempHandle->iDbgErrorFlag);
        }
    }

    return (sStr - buf);
}

static DEVICE_ATTR(info, 0644, mload_info_call_show, mload_info_call_store);

static ssize_t mload_sram_call_store(struct device *dev, struct device_attribute *attr, const char *buf, size_t n)
{
    if (NULL != buf)
    {
        return n;
    }

    return 0;
}

static ssize_t mload_sram_call_show(struct device *dev, struct device_attribute *attr, char *buf)
{
    int i = 0;

    if (g_ptSysfsMloadBuff)
    {
        for (i = 0; i < SYSFS_MLOAD_BUFF_SIZE && i < g_iSysfsMloadBuffSize; i++)
            buf[i] = g_ptSysfsMloadBuff[i];
    }
    return i;
}

static DEVICE_ATTR(sram, 0644, mload_sram_call_show, mload_sram_call_store);

static ssize_t mload_fread(struct file *fp, char *buf, size_t size, loff_t *ppos)
{
    return 0;
}

static ssize_t mload_fwrite(struct file *fp, const char *buf, size_t size, loff_t *ppos)
{
    char cmd[64] = "";
    int param[4] = {0};
    char *k_buf;

    k_buf = vzalloc(size + 1);
    if (!k_buf)
        return -ENOMEM;
    if (!copy_from_user(k_buf, buf, size))
    {
        sscanf(k_buf, "%63s %d %d %d %d", cmd, &param[0], &param[1], &param[2], &param[3]);
        printk(KERN_INFO "mload CMD:%s PARAM:%d,%d,%d,%d\n", cmd, param[0], param[1], param[2], param[3]);
        vfree(k_buf);
        g_iSysfsMloadBuffSize = 0;
        if (g_ptSysfsMloadBuff == NULL)
            g_ptSysfsMloadBuff = MloadMalloc(SYSFS_MLOAD_BUFF_SIZE);
        if (strcmp(cmd, "isp_read") == 0)
        {
            int n;
            int id;
            int nNumData;
            int nDataWidthInBytes;
            ISP_MLOAD_OUTPUT data;
            nNumData = param[1];
            id = param[2];
            nDataWidthInBytes = param[0];
            printk(KERN_INFO "isp_read fmt=%dBytes, size=%d, id=%d\n", nDataWidthInBytes, nNumData, id);
            for (n = 0; n < nNumData; n++)
            {
                if (DrvIsp_MLoadRead(nDataWidthInBytes, id, n, &data) == 0)
                {
                    printk(KERN_INFO "%d:%.5u,%.5u,%.5u\n", n, data.mload_rdata[0], data.mload_rdata[1], data.mload_rdata[2]);
                    if (g_ptSysfsMloadBuff && g_iSysfsMloadBuffSize < (SYSFS_MLOAD_BUFF_SIZE - sizeof(ISP_MLOAD_OUTPUT)))
                    {
                        memcpy(g_ptSysfsMloadBuff + g_iSysfsMloadBuffSize, &data, sizeof(ISP_MLOAD_OUTPUT));
                        g_iSysfsMloadBuffSize += sizeof(ISP_MLOAD_OUTPUT);
                    }
                }
                else
                    printk(KERN_INFO "\nDrvIsp_MLoadRead FAIL\n");
            }
        }
        else if (strcmp(cmd, "scl_read") == 0)
        {
            int n;
            int id;
            int nNumData;
            int nDataWidthInBytes;
            ISP_MLOAD_OUTPUT data;
            nNumData = param[1];
            id = param[2];
            nDataWidthInBytes = param[0];
            printk(KERN_INFO "scl_read fmt=%dBytes, size=%d, id=%d\n", (nDataWidthInBytes + 1) * 2, nNumData, id);
            for (n = 0; n < nNumData; n++)
            {
                if (DrvScl_MLoadRead(nDataWidthInBytes, id, n, &data) == 0)
                {
                    printk(KERN_INFO "%d:%.5u,%.5u,%.5u\n", n, data.mload_rdata[0], data.mload_rdata[1], data.mload_rdata[2]);
                    if (g_ptSysfsMloadBuff && g_iSysfsMloadBuffSize < (SYSFS_MLOAD_BUFF_SIZE - sizeof(ISP_MLOAD_OUTPUT)))
                    {
                        memcpy(g_ptSysfsMloadBuff + g_iSysfsMloadBuffSize, &data, sizeof(ISP_MLOAD_OUTPUT));
                        g_iSysfsMloadBuffSize += sizeof(ISP_MLOAD_OUTPUT);
                    }
                }
                else
                    printk(KERN_INFO "\nDrvScl_MLoadRead FAIL\n");
            }
        }
        else if (strcmp(cmd, "mload_scl_domain") == 0)
        {
            if (param[0] == 0)
            {
                printk(KERN_INFO "\nscl_domain off\n");
                g_iIoctl_Mload_Domain &= ~MLOAD_DOMAIN_SCL;
            }
            else if (param[0] == 1)
            {
                printk(KERN_INFO "\nscl_domain on\n");
                g_iIoctl_Mload_Domain |= MLOAD_DOMAIN_SCL;
            }
        }
        else if (strcmp(cmd, "mload_isp_domain") == 0)
        {
            if (param[0] == 0)
            {
                printk(KERN_INFO "\nisp_domain off\n");
                g_iIoctl_Mload_Domain &= ~MLOAD_DOMAIN_ISP;
            }
            else if (param[0] == 1)
            {
                printk(KERN_INFO "\nisp_domain on\n");
                g_iIoctl_Mload_Domain |= MLOAD_DOMAIN_ISP;
            }
        }
        else if (strcmp(cmd, "write") != 0)
        {
            if (strcmp(cmd, "mload_ut_set") == 0)
            {
                MLOAD_ID_ACT_ENUM eTempMloadIdActType;
                if (param[0] == 0)
                {
                    eTempMloadIdActType = MLOAD_ID_ACT_FRAME_ACTIVE;
                    printk(KERN_INFO "\n[m] ut frame start\n");
                }
                else
                {
                    eTempMloadIdActType = MLOAD_ID_ACT_FRAME_BLANK;
                    printk(KERN_INFO "\n[m] ut frame end\n");
                }
                g_iIoctl_Mload_Domain |= MLOAD_DOMAIN_UT;
                if (g_MloadUT_hnd && g_pMloadUT_Shd)
                {
                    printk(KERN_INFO "\n[m]ut go exec\n");
                    if (IspMloadCombieSet(g_MloadUT_hnd, g_pMloadUT_Shd, NULL, eTempMloadIdActType) == 0)
                    {
                        printk(KERN_INFO "\n[m]ut SET OK\n");
                    }
                    else
                        printk(KERN_INFO "\n[m]ut SET NG\n");
                }
                else
                    printk(KERN_INFO "\n[m]ut not exec\n");
            }
            else if (strcmp(cmd, "mload_ut_init") == 0)
            {
                if (g_pMloadUT_Shd)
                {
                    if (DrvMloadUT_InitShdContent(g_pMloadUT_Shd, param[0]) == 0)
                    {
                        printk(KERN_INFO "\n~~~ DrvMloadUT_InitShdContent Init Good ~~~\n");
                    }
                    else
                        printk(KERN_INFO "\n!!! DrvMloadUT_InitShdContent Init NG !!!\n");
                }
            }
            else if (strcmp(cmd, "mload_ut_auto") == 0)
            {
                if (g_MloadUT_hnd && g_pMloadUT_Shd)
                {
                    printk(KERN_INFO "\n~~~ mload_auto_ut ready to start ~~~\n");
                    if (DrvMloadUT_InitShdContent(g_pMloadUT_Shd, 1) == 0)
                    {
                        printk(KERN_INFO "\n~~~ mload_auto_ut InitShdContent good\n");
                        g_iIoctl_Mload_Domain |= MLOAD_DOMAIN_UT;
                        if (IspMloadCombieSet(g_MloadUT_hnd, g_pMloadUT_Shd, NULL, MLOAD_ID_ACT_FRAME_ACTIVE) == 0)
                        {
                            char tMload_UT_Data_Buf[128] = {0};
                            char tMload_UT_Report_Buf[128] = {0};
                            CamFsFd fMload_UT_Data_File = NULL;
                            CamFsFd fMload_UT_Report_File = NULL;
                            IspMloadCombieSet(g_MloadUT_hnd, g_pMloadUT_Shd, NULL, MLOAD_ID_ACT_FRAME_BLANK);
                            printk(KERN_INFO "\n~~~ mload_auto_ut CombieSet good\n");
                            if (CamFsOpen(&fMload_UT_Data_File, "mload_ut_data.txt", O_RDWR | O_CREAT, 0) != CAM_FS_OK || CamFsOpen(&fMload_UT_Report_File, "unittest.report", O_RDWR | O_CREAT, 0) != CAM_FS_OK)
                                printk(KERN_INFO "\n!!! 333 mload_auto_ut file open fail~~~~~~\n");
                            {
                                ISP_MLOAD_OUTPUT data;
                                int i, j;
                                for (i = 0; i < 20; i++)
                                {
                                    if (DrvIsp_MLoadRead(8, i, 0, &data) == 0)
                                    {
                                        sprintf(tMload_UT_Data_Buf, "------------ id = %d, data = %d ------------\n", i, data.mload_rdata[0]);
                                        printk(KERN_INFO "%s", tMload_UT_Data_Buf);
                                        if (fMload_UT_Data_File)
                                            CamFsWrite(fMload_UT_Data_File, tMload_UT_Data_Buf, strlen(tMload_UT_Data_Buf));
                                        if (data.mload_rdata[0] == 0x0101)
                                        {
                                            sprintf(tMload_UT_Report_Buf, "Mload_ID_%d PASS\n", i);
                                        }
                                        else
                                            sprintf(tMload_UT_Report_Buf, "Mload_ID_%d FAIL\n", i);
                                        printk(KERN_INFO "%s", tMload_UT_Report_Buf);
                                        if (fMload_UT_Report_File)
                                            CamFsWrite(fMload_UT_Report_File, tMload_UT_Report_Buf, strlen(tMload_UT_Report_Buf));
                                        if (DrvMloadGetIdTableAmount(g_MloadUT_hnd, i) != -1)
                                        {
                                            printk(KERN_INFO "Mload ID = %d, amount = %d\n", i, DrvMloadGetIdTableAmount(g_MloadUT_hnd, i));
                                            for (j = 0; j < DrvMloadGetIdTableAmount(g_MloadUT_hnd, i); j++)
                                            {
                                                if (DrvIsp_MLoadRead(8, i, j, &data) == 0)
                                                    printk(KERN_INFO "[%d]: %d, %d, %d,", j, data.mload_rdata[0], data.mload_rdata[1], data.mload_rdata[2]);
                                            }
                                            printk(KERN_INFO "\n");
                                        }
                                    }
                                }
                                for (i = 20; i < 61; i++)
                                {
                                    if (DrvScl_MLoadRead(8, i, 0, &data) == 0)
                                    {
                                        sprintf(tMload_UT_Data_Buf, "------------ id = %d, data = %d ------------\n", i, data.mload_rdata[0]);
                                        printk(KERN_INFO "%s", tMload_UT_Data_Buf);
                                        if (fMload_UT_Data_File)
                                            CamFsWrite(fMload_UT_Data_File, tMload_UT_Data_Buf, strlen(tMload_UT_Data_Buf));
                                        if (data.mload_rdata[0] == 0x0101)
                                        {
                                            sprintf(tMload_UT_Report_Buf, "Mload_ID_%d PASS\n", i);
                                        }
                                        else
                                            sprintf(tMload_UT_Report_Buf, "Mload_ID_%d FAIL\n", i);
                                        printk(KERN_INFO "%s", tMload_UT_Report_Buf);
                                        if (fMload_UT_Report_File)
                                            CamFsWrite(fMload_UT_Report_File, tMload_UT_Report_Buf, strlen(tMload_UT_Report_Buf));
                                        if (DrvMloadGetIdTableAmount(g_MloadUT_hnd, i) != -1)
                                        {
                                            printk(KERN_INFO "Mload ID = %d, amount = %d\n", i, DrvMloadGetIdTableAmount(g_MloadUT_hnd, i));
                                            for (j = 0; j < DrvMloadGetIdTableAmount(g_MloadUT_hnd, i); j++)
                                            {
                                                if (DrvScl_MLoadRead(8, i, j, &data) == 0)
                                                    printk(KERN_INFO "[%d]: %d, %d, %d,", j, data.mload_rdata[0], data.mload_rdata[1], data.mload_rdata[2]);
                                            }
                                            printk(KERN_INFO "\n");
                                        }
                                    }
                                }
                            }
                            CamFsClose(fMload_UT_Report_File);
                            CamFsClose(fMload_UT_Data_File);
                        }
                        else
                            printk(KERN_INFO "\n!!! mload_auto_ut CombieSet NG\n");
                    }
                    else
                        printk(KERN_INFO "\n!!! mload_auto_ut InitShdContent NG\n");
                }
                else
                    printk(KERN_INFO "\n!!! mload_auto_ut Fail due to UT handle NULL\n");
            }
            else
                printk(KERN_ERR "Invalid command %s!!\n", cmd);
        }
        return size;
    }
    printk(KERN_ERR "copy user data failed.\n");
    vfree(k_buf);
    return 0;
}

static long int mload_ioctl(struct file *filp, unsigned int cmd, long unsigned int arg)
{
    return 0;
}

int mload_open(struct inode *inode, struct file *filp)
{
    if (g_MloadUT_hnd == NULL)
    {
        printk(KERN_INFO "\n~~~ mload fops open to Init Mload UT handle ~~~\n");

        g_MloadUT_hnd = IspMLoadInit();

        if (g_MloadUT_hnd)
        {
            if (IspMLoadNextFrame(g_MloadUT_hnd) == -1)
            {
                if (g_MloadUT_hnd)
                    IspMLoadDeInit(g_MloadUT_hnd);
                g_MloadUT_hnd = NULL;
            }
            else if (g_pMloadUT_Shd == NULL)
            {
                g_pMloadUT_Shd = MloadMalloc(sizeof(I6E_tDrvMloadShd_t));
                if (g_pMloadUT_Shd)
                {
                    printk(KERN_INFO "\n~~~ g_pMloadUT_Shd MloadMalloc OK ~~~\n");
                    if (DrvMloadUT_InitShdContent(g_pMloadUT_Shd, 0) == 0)
                    {
                        printk(KERN_INFO "\n~~~ DrvMloadUT_InitShdContent Init Good ~~~\n");
                    }
                    else
                    {
                        printk(KERN_INFO "\n!!! DrvMloadUT_InitShdContent Init NG !!!\n");
                        MloadFree(g_pMloadUT_Shd);
                        g_pMloadUT_Shd = NULL;
                    }
                }
                else
                {
                    printk(KERN_INFO "\n!!! g_pMloadUT_Shd MloadMalloc MLOAD_FAIL  !!!\n");
                }
            }
        }
    }

    return 0;
}

int mload_release(struct inode *inode, struct file *filp)
{
    return 0;
}

struct file_operations fops = {
    .read = mload_fread,
    .write = mload_fwrite,
    .unlocked_ioctl = mload_ioctl,
    .open = mload_open,
    .release = mload_release,
};

int mload_init(void)
{
    int ret;

    kernel_cdev = cdev_alloc();
    kernel_cdev->ops = &fops;
    kernel_cdev->owner = NULL;
    printk(KERN_INFO " ~~~~~~~~~~~ Mload Inside init module ~~~~~~~~~~~~~~~\n");

    ret = alloc_chrdev_region(&dev_no, 0, 1, "chr_arr_dev");

    Major = MAJOR(dev_no);
    dev = MKDEV(Major, 0);

    ret = cdev_add(kernel_cdev, dev, 1);

    c1 = CamClassCreate(NULL, "chardrv");
    if (IS_ERR(c1))
    {
        return ret;
    }

    pDev = CamDeviceCreate(c1, NULL, dev, NULL, "mload");

    CamDeviceCreateFile(pDev, &dev_attr_sram);
    CamDeviceCreateFile(pDev, &dev_attr_info);
    CamDeviceCreateFile(pDev, &dev_attr_combie);

    return ret;
}

void mload_cleanup(void)
{
    if (g_pMloadUT_Shd)
        MloadFree(g_pMloadUT_Shd);
    if (g_MloadUT_hnd)
        IspMLoadDeInit(g_MloadUT_hnd);
    g_pMloadUT_Shd = NULL;
    g_MloadUT_hnd = NULL;

    if (g_ptSysfsMloadBuff)
        MloadFree(g_ptSysfsMloadBuff);

    IspMLoadReleaseModule();

    cdev_del(kernel_cdev);

    if (c1)
    {
        CamDeviceDestroy(c1, dev);
        CamClassDestroy(c1);
    }

    unregister_chrdev_region(dev, 1);
}

module_init(mload_init);
module_exit(mload_cleanup);
EXPORT_SYMBOL(IspMLoadInit);
EXPORT_SYMBOL(IspMLoadDeInit);
EXPORT_SYMBOL(IspMLoadReleaseModule);
EXPORT_SYMBOL(IspMLoadNextFrame);
EXPORT_SYMBOL(IspMLoadFreeFrame);
EXPORT_SYMBOL(IspMLoadSetMemAllocator);
EXPORT_SYMBOL(IspMLoadChangeCmdqIF);
EXPORT_SYMBOL(IspMLoadTableSet);
EXPORT_SYMBOL(IspMLoadTableGet);
EXPORT_SYMBOL(IspMLoadApply);
EXPORT_SYMBOL(SclMLoadApply);
EXPORT_SYMBOL(IspMLoadGetWdrSize);
EXPORT_SYMBOL(IspMLoadGetMaxShdId);
EXPORT_SYMBOL(IspMLoadGetSize);
EXPORT_SYMBOL(IspMLoadConvertIDs);
EXPORT_SYMBOL(IspMLoadConvertBuffAddr);
EXPORT_SYMBOL(IspMloadCombieSet);
EXPORT_SYMBOL(MloadRegW);
