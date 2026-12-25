#include <linux/fs.h>
#include <linux/io.h>
#include <linux/miscdevice.h>
#include <linux/poll.h>
#include <linux/slab.h>
#include <linux/wait.h>
#include "cam_fs_wrapper.h"
#include "cam_os_wrapper.h"
#include "mi_common_datatype.h"
#include "../../../impl/isp/hal_common/libcamera_module.h"

typedef struct
{
    u32 u32ChStatus;
    u32 u32ChAeEn;
    u32 u32ChAwbEn;
    u32 u32ChAfEn;
    u32 u32ChReopen;
    u32 u32ChResume;
    u64 u64DbgCmd;
    u32 u32Ch3aMask[3];
} Cus3A_FrameStart_Priv_Data_t;

typedef struct
{
    struct list_head list;
    wait_queue_head_t waitq;
    Cus3A_FrameStart_Priv_Data_t pdata;
    int ready;
    u32 nDev;
} IspIrqLink_t;

extern char g_IspRoot[128];
static Cus3A_FrameStart_Priv_Data_t g_stCus3aChStatus[2];
static struct miscdevice g_stIspFeDev[2];
static struct list_head g_stIspFeWqList[2] = {LIST_HEAD_INIT(g_stIspFeWqList[0]), LIST_HEAD_INIT(g_stIspFeWqList[1])};

unsigned long LIBCAMERA_MODULE_IspGetRiuAddrBase(void)
{
    static void __iomem *pBase;

    if (!pBase)
        pBase = ioremap(0x1F000000, 0x400000);
    return (unsigned long)pBase;
}

u32 LIBCAMERA_MODULE_GetMiuSelBoundry(void)
{
    return 0x80000000;
}

const char *LIBCAMERA_MODULE_GetIspRootPath(void)
{
    return g_IspRoot;
}

int LIBCAMERA_MODULE_CameraReadIqData(int nCh, void *pBuf, unsigned int nBufSize)
{
    CamFsFd fd = NULL;
    char szPath[sizeof(g_IspRoot) + 24];
    int nSize;

    CamOsPrintf("[%s] isp root is %s, nCh = %d\n", __FUNCTION__, g_IspRoot, nCh);
    CamOsSnprintf(szPath, sizeof(szPath), "%s/iqfile%d.bin", g_IspRoot, nCh);
    CamFsOpen(&fd, szPath, CAM_FS_O_RDONLY, 0);
    if (!fd)
    {
        CamOsPrintf("*** failed to open iq file %s ****\n", szPath);
        return 0;
    }
    nSize = CamFsRead(fd, pBuf, nBufSize);
    CamFsClose(fd);
    return nSize;
}

int LIBCAMERA_MODULE_DriverInit(void)
{
    LIBCAMERA_PROXY_DriverInit();
    CamOsStrncpy(g_IspRoot, "/config/iqfile", CamOsStrlen("/config/iqfile") + 1);
    LIBCAMERA_POLL_IspAddFeNode();
    return 0;
}

void LIBCAMERA_MODULE_DriverExit(void)
{
    LIBCAMERA_PROXY_DriverExit();
    LIBCAMERA_POLL_IspRemoveFeNode();
    CamOsPrintf("[%s]\n", __FUNCTION__);
}

static int _LIBCAMERA_POLL_IspFeOpenDev(struct file *fp, u32 nDev)
{
    IspIrqLink_t *pLink = kmalloc(sizeof(IspIrqLink_t), GFP_KERNEL);

    if (!pLink)
    {
        return -ENOENT;
    }
    CamOsMemset(pLink, 0, sizeof(IspIrqLink_t));
    pLink->nDev = nDev;
    init_waitqueue_head(&pLink->waitq);
    _LIBCAMERA_POLL_IspmidFeLock(pLink->nDev);
    list_add(&pLink->list, &g_stIspFeWqList[pLink->nDev]);
    _LIBCAMERA_POLL_IspmidFeUnlock(pLink->nDev);
    fp->private_data = pLink;
    return 0;
}

static int _LIBCAMERA_POLL_IspFeOpen(struct inode *inode, struct file *fp)
{
    return _LIBCAMERA_POLL_IspFeOpenDev(fp, 0);
}

static int _LIBCAMERA_POLL_IspFeOpen1(struct inode *inode, struct file *fp)
{
    return _LIBCAMERA_POLL_IspFeOpenDev(fp, 1);
}

static int _LIBCAMERA_POLL_IspFeRelease(struct inode *inode, struct file *fp)
{
    IspIrqLink_t *pLink;

    if (fp && fp->private_data)
    {
        pLink = fp->private_data;
        _LIBCAMERA_POLL_IspmidFeLock(pLink->nDev);
        list_del(&pLink->list);
        _LIBCAMERA_POLL_IspmidFeUnlock(pLink->nDev);
        kfree(pLink);
    }
    return 0;
}

static ssize_t _LIBCAMERA_POLL_IspFeFread(struct file *fp, char *buf, size_t size, loff_t *ppos)
{
    IspIrqLink_t *pLink;
    ssize_t nRet;

    if (!fp || !buf || !fp->private_data)
    {
        return 0;
    }
    pLink = fp->private_data;
    _LIBCAMERA_POLL_IspmidFeLock(pLink->nDev);
    pLink->pdata.u32ChAeEn = g_stCus3aChStatus[pLink->nDev].u32ChAeEn;
    pLink->pdata.u32ChAwbEn = g_stCus3aChStatus[pLink->nDev].u32ChAwbEn;
    pLink->pdata.u32ChAfEn = g_stCus3aChStatus[pLink->nDev].u32ChAfEn;
    nRet = CamOsCopyToUpperLayer(buf, &pLink->pdata, min(size, sizeof(Cus3A_FrameStart_Priv_Data_t))) ? 0 : size;
    pLink->pdata.u32ChStatus = 0;
    pLink->pdata.u32ChReopen = 0;
    pLink->pdata.u32ChResume = 0;
    pLink->pdata.u64DbgCmd = 0;
    _LIBCAMERA_POLL_IspmidFeUnlock(pLink->nDev);
    return nRet;
}

static unsigned int _LIBCAMERA_POLL_IspFePoll(struct file *fp, poll_table *wait)
{
    IspIrqLink_t *pLink;

    if (!fp || !wait || !fp->private_data)
    {
        return 0;
    }
    pLink = fp->private_data;
    poll_wait(fp, &pLink->waitq, wait);
    if (!pLink->ready)
    {
        return 0;
    }
    pLink->ready = 0;
    return POLLIN | POLLRDNORM;
}

static const struct file_operations g_stIspFeFops = {
    .owner = THIS_MODULE,
    .open = _LIBCAMERA_POLL_IspFeOpen,
    .release = _LIBCAMERA_POLL_IspFeRelease,
    .read = _LIBCAMERA_POLL_IspFeFread,
    .poll = _LIBCAMERA_POLL_IspFePoll,
};

static const struct file_operations g_stIspFeFops1 = {
    .owner = THIS_MODULE,
    .open = _LIBCAMERA_POLL_IspFeOpen1,
    .release = _LIBCAMERA_POLL_IspFeRelease,
    .read = _LIBCAMERA_POLL_IspFeFread,
    .poll = _LIBCAMERA_POLL_IspFePoll,
};

void LIBCAMERA_POLL_IspAddFeNode(void)
{
    _LIBCAMERA_POLL_IspmidFeLockInit(0);
    g_stIspFeDev[0].minor = MISC_DYNAMIC_MINOR;
    g_stIspFeDev[0].name = "isp_fe";
    g_stIspFeDev[0].fops = &g_stIspFeFops;
    g_stIspFeDev[0].parent = NULL;
    if (misc_register(&g_stIspFeDev[0]))
    {
        CamOsPrintf("[%s] register isp_fe fail\n", __FUNCTION__);
    }
    _LIBCAMERA_POLL_IspmidFeLockInit(1);
    g_stIspFeDev[1].minor = MISC_DYNAMIC_MINOR;
    g_stIspFeDev[1].name = "isp1_fe";
    g_stIspFeDev[1].fops = &g_stIspFeFops1;
    g_stIspFeDev[1].parent = NULL;
    if (misc_register(&g_stIspFeDev[1]))
    {
        CamOsPrintf("[%s] register isp1_fe fail\n", __FUNCTION__);
    }
}

void LIBCAMERA_POLL_IspRemoveFeNode(void)
{
    misc_deregister(&g_stIspFeDev[0]);
    _LIBCAMERA_POLL_IspmidFeLockRelease(0);
    misc_deregister(&g_stIspFeDev[1]);
    _LIBCAMERA_POLL_IspmidFeLockRelease(1);
}

void LIBCAMERA_POLL_IspmidConfigFrameEvent(u32 nDev, u32 nCh, u32 u3aMask)
{
    IspIrqLink_t *pLink;
    int i;

    _LIBCAMERA_POLL_IspmidFeLock(nDev);
    list_for_each_entry(pLink, &g_stIspFeWqList[nDev], list)
    {
        pLink->pdata.u32ChStatus |= 1 << nCh;
        for (i = 0; i < 3; i++)
        {
            pLink->pdata.u32Ch3aMask[i] |= (((1 << i) & u3aMask) >> i) << nCh;
        }
    }
    _LIBCAMERA_POLL_IspmidFeUnlock(nDev);
}

void LIBCAMERA_POLL_IspmidFrameEvent(u32 nDev, u32 nCh, u32 u3aMask)
{
    IspIrqLink_t *pLink;
    int i;

    _LIBCAMERA_POLL_IspmidFeLock(nDev);
    list_for_each_entry(pLink, &g_stIspFeWqList[nDev], list)
    {
        pLink->pdata.u32ChStatus |= 1 << nCh;
        for (i = 0; i < 3; i++)
        {
            pLink->pdata.u32Ch3aMask[i] |= (((1 << i) & u3aMask) >> i) << nCh;
        }
        pLink->ready = 1;
        wake_up_interruptible_all(&pLink->waitq);
    }
    _LIBCAMERA_POLL_IspmidFeUnlock(nDev);
}

void LIBCAMERA_POLL_IspmidReopenEvent(u32 nDev, u32 nCh)
{
    IspIrqLink_t *pLink;

    _LIBCAMERA_POLL_IspmidFeLock(nDev);
    list_for_each_entry(pLink, &g_stIspFeWqList[nDev], list)
    {
        pLink->pdata.u32ChReopen |= 1 << nCh;
        pLink->ready = 1;
        wake_up_interruptible_all(&pLink->waitq);
    }
    _LIBCAMERA_POLL_IspmidFeUnlock(nDev);
}

void LIBCAMERA_POLL_IspmidResumeEvent(u32 nDev, u32 nCh)
{
    IspIrqLink_t *pLink;

    _LIBCAMERA_POLL_IspmidFeLock(nDev);
    list_for_each_entry(pLink, &g_stIspFeWqList[nDev], list)
    {
        pLink->pdata.u32ChResume |= 1 << nCh;
        pLink->ready = 1;
        wake_up_interruptible_all(&pLink->waitq);
    }
    _LIBCAMERA_POLL_IspmidFeUnlock(nDev);
}

void LIBCAMERA_POLL_IspmidAlgoEvent(u32 nDev, u32 nCh, CUS3A_ALGO_TYPE_e eType, u8 bEn)
{
    IspIrqLink_t *pLink;
    u32 *pu32ChEn = NULL;

    _LIBCAMERA_POLL_IspmidFeLock(nDev);
    switch (eType)
    {
    case E_ALGO_TYPE_AE:
        pu32ChEn = &g_stCus3aChStatus[nDev].u32ChAeEn;
        break;
    case E_ALGO_TYPE_AWB:
        pu32ChEn = &g_stCus3aChStatus[nDev].u32ChAwbEn;
        break;
    case E_ALGO_TYPE_AF:
        pu32ChEn = &g_stCus3aChStatus[nDev].u32ChAfEn;
        break;
    default:
        _LIBCAMERA_POLL_IspmidFeUnlock(nDev);
        CamOsPrintf("[%s] AlgoType Error %d\n", __FUNCTION__, eType);
        return;
    }
    if (bEn)
    {
        *pu32ChEn |= 1 << nCh;
    }
    else
    {
        *pu32ChEn &= ~(1 << nCh);
    }
    list_for_each_entry(pLink, &g_stIspFeWqList[nDev], list)
    {
        pLink->ready = 1;
        wake_up_interruptible_all(&pLink->waitq);
    }
    _LIBCAMERA_POLL_IspmidFeUnlock(nDev);
}
