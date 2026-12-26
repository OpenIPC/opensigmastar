#include <linux/module.h>
#include <linux/fs.h>
#include <linux/list.h>
#include <linux/miscdevice.h>
#include <linux/poll.h>
#include <linux/slab.h>
#include <linux/uaccess.h>
#include <linux/wait.h>
#include "cam_os_wrapper.h"
#include "../../inc/isplog.h"
#include "../../../common/mhal_common.h"
#include "../../../cmdq/drv/pub/mhal_cmdq.h"
#include "../../../isp/common/drv_ms_isp_general.h"
#include "../../../mload/hal/infinity6c/inc/hal_mload.h"
#include "../../../isp/drv/pub/drv_isp_shadow.h"
#include "../../pub/libcamera_cus3a.h"
#include "../../../ispalgo/drv/pub/mi_isp_ae_datatype.h"
#include "../../pub/libcamera.h"
#include "../../../cus3a/drv/pub/cus3a_common.h"

typedef struct
{
    u32 u32ChStatus;
    u32 u32ChAeEn;
    u32 u32ChAwbEn;
    u32 u32ChAfEn;
    u32 u32ChReopen;
    u64 u64DbgCmd;
} Cus3A_FrameStart_Priv_Data_t;

typedef struct
{
    struct list_head list;
    wait_queue_head_t waitq;
    Cus3A_FrameStart_Priv_Data_t pdata;
    int ready;
    u32 nDev;
} IspIrqLink_t;

typedef struct
{
    u32 u32HeadSize;
    u32 u32DataLen;
    u32 u32CtrlID;
    u32 u32Channel;
    u32 u32Dir;
    s32 s32Ret;
} IspMid_CusApiHeader_t;

typedef struct
{
    IspMid_CusApiHeader_t stHeader;
    u8 u8Data[0];
} IspMid_CusApiData_t;

typedef struct
{
    struct list_head list;
    wait_queue_head_t waitq;
    int ready;
    IspMid_CusApiData_t pdata;
} IspCusApiLink_t;

extern int CameraIsp_GetStatusCus3A(u32 nDevId, unsigned int nSerialCh, Cus3AEnable_t *pEn);

static inline void IspmidFeLockInit(u32 nDev);
static inline void IspmidFeLockRelease(u32 nDev);
static inline void IspmidFeLock(u32 nDev);
static inline void IspmidFeUnlock(u32 nDev);
static int isp_fe_open(struct inode *inode, struct file *fp);
static int isp_fe_open1(struct inode *inode, struct file *fp);
static int isp_fe_release(struct inode *inode, struct file *fp);
static ssize_t isp_fe_fread(struct file *fp, char *buf, size_t size, loff_t *ppos);
unsigned int isp_fe_poll(struct file *fp, poll_table *wait);
void AddFeNode(void);
void RemoveFeNode(void);
void IspmidFrameEvent(u32 nDev, u32 nCh, u32 nType);
void IspmidReopenEvent(u32 nDev, u32 nCh);
void IspmidAlgoEvent(u32 nDev, u32 nCh, CUS3A_ALGO_TYPE_e eType, u8 bEn);
void IspmidDebugEvent(u32 nDev, u16 uCh, u16 uCtrl, u32 uParam);
static inline void IspmidCusApiLockInit(void);
static inline void IspmidCusApiLockRelease(void);
static inline void IspmidCusApiLock(void);
static inline void IspmidCusApiUnlock(void);
static int IspMid_CusApi_Open(struct inode *inode, struct file *fp);
static int IspMid_CusApi_release(struct inode *inode, struct file *fp);
static ssize_t IspMid_CusApi_fread(struct file *fp, char *buf, size_t size, loff_t *ppos);
static ssize_t IspMid_CusApi_fwrite(struct file *fp, const char *buf, size_t size, loff_t *ppos);
unsigned int IspMid_CusApi_poll(struct file *fp, poll_table *wait);
void AddCusApiNode(void);
void RemoveCusApiNode(void);
void IspmidCusApiEvent(IspMid_CusApiData_t *stIspApiData);
inline s32 IspmidCusApiSet(IspMid_CusApiData_t *stIspApiData);
MS_S32 IspmidCusApiGet(IspMid_CusApiData_t *stIspApiData);
s32 ISPMID_AE_SetAeWinWgtMode(u32 Channel, MI_ISP_AE_WinWeightModeType_e *data);
s32 ISPMID_AE_GetAeWinWgtMode(u32 Channel, MI_ISP_AE_WinWeightModeType_e *data);
void TestIspApiCmd(u32 Channel);

CamOsMutex_t g_IspmidFsLock[2];

static inline void IspmidFeLockInit(u32 nDev)
{
    CamOsMutexInit(&g_IspmidFsLock[nDev]);
}

static inline void IspmidFeLockRelease(u32 nDev)
{
    CamOsMutexDestroy(&g_IspmidFsLock[nDev]);
}

static inline void IspmidFeLock(u32 nDev)
{
    CamOsMutexLock(&g_IspmidFsLock[nDev]);
}

static inline void IspmidFeUnlock(u32 nDev)
{
    CamOsMutexUnlock(&g_IspmidFsLock[nDev]);
}

Cus3A_FrameStart_Priv_Data_t g_Cus3A_ChStatus[2];

static struct list_head gIspFeWqList[2] = {LIST_HEAD_INIT(gIspFeWqList[0]), LIST_HEAD_INIT(gIspFeWqList[1])};

static int isp_fe_open(struct inode *inode, struct file *fp)
{
    IspIrqLink_t *data;

    data = kmalloc(sizeof(IspIrqLink_t), GFP_KERNEL);
    if (!data)
        return -ENOENT;

    memset(data, 0, sizeof(IspIrqLink_t));
    data->nDev = 0;
    init_waitqueue_head(&data->waitq);
    IspmidFeLock(data->nDev);
    list_add(&data->list, &gIspFeWqList[data->nDev]);
    IspmidFeUnlock(data->nDev);
    fp->private_data = data;

    return 0;
}

static int isp_fe_open1(struct inode *inode, struct file *fp)
{
    IspIrqLink_t *data;

    data = kmalloc(sizeof(IspIrqLink_t), GFP_KERNEL);
    if (!data)
        return -ENOENT;

    memset(data, 0, sizeof(IspIrqLink_t));
    data->nDev = 1;
    init_waitqueue_head(&data->waitq);
    IspmidFeLock(data->nDev);
    list_add(&data->list, &gIspFeWqList[data->nDev]);
    IspmidFeUnlock(data->nDev);
    fp->private_data = data;

    return 0;
}

static int isp_fe_release(struct inode *inode, struct file *fp)
{
    IspIrqLink_t *data;

    if (!fp || !fp->private_data)
        return 0;

    data = (IspIrqLink_t *)fp->private_data;
    IspmidFeLock(data->nDev);
    list_del(&data->list);
    IspmidFeUnlock(data->nDev);
    kfree(data);

    return 0;
}

static ssize_t isp_fe_fread(struct file *fp, char *buf, size_t size, loff_t *ppos)
{
    IspIrqLink_t *data;

    if (!fp || !buf || !fp->private_data)
        return 0;

    data = (IspIrqLink_t *)fp->private_data;
    IspmidFeLock(data->nDev);
    data->pdata.u32ChAeEn = g_Cus3A_ChStatus[data->nDev].u32ChAeEn;
    data->pdata.u32ChAwbEn = g_Cus3A_ChStatus[data->nDev].u32ChAwbEn;
    data->pdata.u32ChAfEn = g_Cus3A_ChStatus[data->nDev].u32ChAfEn;
    if (copy_to_user(buf, &data->pdata, size > sizeof(data->pdata) ? sizeof(data->pdata) : size))
        size = 0;
    data->pdata.u32ChStatus = 0;
    data->pdata.u32ChReopen = 0;
    data->pdata.u64DbgCmd = 0;
    IspmidFeUnlock(data->nDev);

    return size;
}

unsigned int isp_fe_poll(struct file *fp, poll_table *wait)
{
    unsigned int mask = 0;
    IspIrqLink_t *data;

    if (!fp || !wait || !fp->private_data)
        return 0;

    data = (IspIrqLink_t *)fp->private_data;
    poll_wait(fp, &data->waitq, wait);
    if (data->ready)
    {
        data->ready = 0;
        mask |= POLLIN | POLLRDNORM;
    }

    return mask;
}

struct file_operations isp_fe_fops =
{
    .owner = THIS_MODULE,
    .read = isp_fe_fread,
    .poll = isp_fe_poll,
    .open = isp_fe_open,
    .release = isp_fe_release,
};

struct file_operations isp_fe_fops_1 =
{
    .owner = THIS_MODULE,
    .read = isp_fe_fread,
    .poll = isp_fe_poll,
    .open = isp_fe_open1,
    .release = isp_fe_release,
};

struct miscdevice g_isp_fe_dev[2];
void AddFeNode(void)
{
    IspmidCusApiLockInit();
    IspmidFeLockInit(0);
    g_isp_fe_dev[0].minor = MISC_DYNAMIC_MINOR;
    g_isp_fe_dev[0].name = "isp_fe";
    g_isp_fe_dev[0].fops = &isp_fe_fops;
    g_isp_fe_dev[0].parent = NULL;
    misc_register(&g_isp_fe_dev[0]);

    IspmidFeLockInit(1);
    g_isp_fe_dev[1].minor = MISC_DYNAMIC_MINOR;
    g_isp_fe_dev[1].name = "isp1_fe";
    g_isp_fe_dev[1].fops = &isp_fe_fops_1;
    g_isp_fe_dev[1].parent = NULL;
    misc_register(&g_isp_fe_dev[1]);
}

void RemoveFeNode(void)
{
    misc_deregister(&g_isp_fe_dev[0]);
    IspmidFeLockRelease(0);
    misc_deregister(&g_isp_fe_dev[1]);
    IspmidFeLockRelease(1);
    IspmidCusApiLockRelease();
}

void IspmidFrameEvent(u32 nDev, u32 nCh, u32 nType)
{
    struct list_head *pos;
    IspIrqLink_t *elm;

    IspmidFeLock(nDev);
    list_for_each(pos, &gIspFeWqList[nDev])
    {
        elm = list_entry(pos, IspIrqLink_t, list);
        elm->ready = 1;
        elm->pdata.u32ChStatus |= (1 << nCh);
        wake_up_interruptible_all(&elm->waitq);
    }
    IspmidFeUnlock(nDev);
}

void IspmidReopenEvent(u32 nDev, u32 nCh)
{
    struct list_head *pos;
    IspIrqLink_t *elm;

    IspmidFeLock(nDev);
    list_for_each(pos, &gIspFeWqList[nDev])
    {
        elm = list_entry(pos, IspIrqLink_t, list);
        elm->pdata.u32ChReopen |= (1 << nCh);
        elm->ready = 1;
        wake_up_interruptible_all(&elm->waitq);
    }
    IspmidFeUnlock(nDev);
}

void IspmidAlgoEvent(u32 nDev, u32 nCh, CUS3A_ALGO_TYPE_e eType, u8 bEn)
{
    struct list_head *pos;
    IspIrqLink_t *elm;
    u32 *pEn;

    IspmidFeLock(nDev);
    if (eType == E_ALGO_TYPE_AE)
        pEn = &g_Cus3A_ChStatus[nDev].u32ChAeEn;
    else if (eType == E_ALGO_TYPE_AWB)
        pEn = &g_Cus3A_ChStatus[nDev].u32ChAwbEn;
    else if (eType == E_ALGO_TYPE_AF)
        pEn = &g_Cus3A_ChStatus[nDev].u32ChAfEn;
    else
    {
        CamOsPrintf("[%s] AlgoType Error %d\n", __FUNCTION__, eType);
        pEn = NULL;
    }

    if (bEn)
        *pEn |= (1 << nCh);
    else
        *pEn &= ~(1 << nCh);

    list_for_each(pos, &gIspFeWqList[nDev])
    {
        elm = list_entry(pos, IspIrqLink_t, list);
        elm->ready = 1;
        wake_up_interruptible_all(&elm->waitq);
    }
    IspmidFeUnlock(nDev);
}

void IspmidDebugEvent(u32 nDev, u16 uCh, u16 uCtrl, u32 uParam)
{
    typedef struct
    {
        u16 uCh;
        u16 uCtrl;
        u32 uParam;
    } Cus3aDbgParam_t;
    struct list_head *pos;
    IspIrqLink_t *elm;

    IspmidFeLock(nDev);
    list_for_each(pos, &gIspFeWqList[nDev])
    {
        Cus3aDbgParam_t *pCus3aParam;

        elm = list_entry(pos, IspIrqLink_t, list);
        pCus3aParam = (Cus3aDbgParam_t *)&elm->pdata.u64DbgCmd;
        pCus3aParam->uCh = uCh;
        pCus3aParam->uCtrl = uCtrl;
        pCus3aParam->uParam = uParam;
        elm->ready = 1;
        wake_up_interruptible_all(&elm->waitq);
    }
    IspmidFeUnlock(nDev);
}

CamOsMutex_t g_IspmidCusApiLock;

static inline void IspmidCusApiLockInit(void)
{
    CamOsMutexInit(&g_IspmidCusApiLock);
}

static inline void IspmidCusApiLockRelease(void)
{
    CamOsMutexDestroy(&g_IspmidCusApiLock);
}

static inline void IspmidCusApiLock(void)
{
    CamOsMutexLock(&g_IspmidCusApiLock);
}

static inline void IspmidCusApiUnlock(void)
{
    CamOsMutexUnlock(&g_IspmidCusApiLock);
}

static LIST_HEAD(gIspCusApiWqList);
static u32 u32SendDone;
static u32 u32RecvDone;

static IspMid_CusApiData_t g_IspApiData;

static int IspMid_CusApi_Open(struct inode *inode, struct file *fp)
{
    IspCusApiLink_t *data;

    data = kmalloc(sizeof(IspCusApiLink_t), GFP_KERNEL);
    if (!data)
        return -ENOENT;

    memset(data, 0, sizeof(IspCusApiLink_t));
    init_waitqueue_head(&data->waitq);
    IspmidCusApiLock();
    list_add(&data->list, &gIspCusApiWqList);
    IspmidCusApiUnlock();
    fp->private_data = data;

    return 0;
}

static int IspMid_CusApi_release(struct inode *inode, struct file *fp)
{
    IspCusApiLink_t *data = (IspCusApiLink_t *)fp->private_data;

    IspmidCusApiLock();
    list_del(&data->list);
    IspmidCusApiUnlock();
    kfree(data);

    return 0;
}

static ssize_t IspMid_CusApi_fread(struct file *fp, char *buf, size_t size, loff_t *ppos)
{
    IspCusApiLink_t *data = (IspCusApiLink_t *)fp->private_data;
    u32 u32ApiLen;

    IspmidCusApiLock();
    u32ApiLen = data->pdata.stHeader.u32HeadSize + data->pdata.stHeader.u32DataLen;
    if (u32ApiLen > sizeof(data->pdata))
        u32ApiLen = sizeof(data->pdata);
    if (copy_to_user(buf, &data->pdata, size > u32ApiLen ? u32ApiLen : size))
        size = 0;
    u32SendDone++;
    IspmidCusApiUnlock();

    return size;
}

static ssize_t IspMid_CusApi_fwrite(struct file *fp, const char *buf, size_t size, loff_t *ppos)
{
    IspCusApiLink_t *data = (IspCusApiLink_t *)fp->private_data;
    u32 u32ApiLen;

    IspmidCusApiLock();
    u32ApiLen = data->pdata.stHeader.u32HeadSize + data->pdata.stHeader.u32DataLen;
    if (u32ApiLen > sizeof(data->pdata))
        u32ApiLen = sizeof(data->pdata);
    if (copy_from_user(&data->pdata, buf, size > u32ApiLen ? u32ApiLen : size))
        size = 0;
    memcpy(&g_IspApiData, &data->pdata, size > u32ApiLen ? u32ApiLen : size);
    IspmidCusApiUnlock();

    return size;
}

unsigned int IspMid_CusApi_poll(struct file *fp, poll_table *wait)
{
    unsigned int mask = 0;
    IspCusApiLink_t *data = (IspCusApiLink_t *)fp->private_data;

    poll_wait(fp, &data->waitq, wait);
    if (data->ready)
    {
        data->ready = 0;
        mask |= POLLIN | POLLRDNORM;
    }

    return mask;
}

struct file_operations ispmid_cusapi_fops =
{
    .owner = THIS_MODULE,
    .read = IspMid_CusApi_fread,
    .write = IspMid_CusApi_fwrite,
    .poll = IspMid_CusApi_poll,
    .open = IspMid_CusApi_Open,
    .release = IspMid_CusApi_release,
};

struct miscdevice g_ispmid_cusapi_dev;
void AddCusApiNode(void)
{
    g_ispmid_cusapi_dev.minor = MISC_DYNAMIC_MINOR;
    g_ispmid_cusapi_dev.name = "ispmid_cusapi";
    g_ispmid_cusapi_dev.fops = &ispmid_cusapi_fops;
    g_ispmid_cusapi_dev.parent = NULL;
    misc_register(&g_ispmid_cusapi_dev);
}

void RemoveCusApiNode(void)
{
    misc_deregister(&g_ispmid_cusapi_dev);
}

void IspmidCusApiEvent(IspMid_CusApiData_t *stIspApiData)
{
    struct list_head *pos;
    IspCusApiLink_t *elm;
    u32 u32ApiLen = stIspApiData->stHeader.u32HeadSize + stIspApiData->stHeader.u32DataLen;

    if (u32ApiLen > sizeof(elm->pdata))
        u32ApiLen = sizeof(elm->pdata);

    IspmidCusApiLock();
    list_for_each(pos, &gIspCusApiWqList)
    {
        elm = list_entry(pos, IspCusApiLink_t, list);
        memcpy(&elm->pdata, stIspApiData, u32ApiLen);
        elm->ready = 1;
        wake_up_interruptible_all(&elm->waitq);
    }
    IspmidCusApiUnlock();
}

inline s32 IspmidCusApiSet(IspMid_CusApiData_t *stIspApiData)
{
    s32 s32Ret = 0;

    u32SendDone = 0;
    IspmidCusApiEvent(stIspApiData);

    return s32Ret;
}

MS_S32 IspmidCusApiGet(IspMid_CusApiData_t *stIspApiData)
{
    s32 s32Ret = 0;

    u32SendDone = 0;
    IspmidCusApiEvent(stIspApiData);

    return s32Ret;
}

s32 ISPMID_AE_SetAeWinWgtMode(u32 Channel, MI_ISP_AE_WinWeightModeType_e *data)
{
    s32 s32Ret = 0;
    IspMid_CusApiData_t *stIspApiData;

    stIspApiData = CamOsMemAlloc(sizeof(IspMid_CusApiHeader_t) + sizeof(MI_ISP_AE_WinWeightModeType_e));
    stIspApiData->stHeader.u32HeadSize = sizeof(IspMid_CusApiHeader_t);
    stIspApiData->stHeader.u32DataLen = sizeof(MI_ISP_AE_WinWeightModeType_e);
    stIspApiData->stHeader.u32CtrlID = 0x140C;
    stIspApiData->stHeader.u32Channel = Channel;
    stIspApiData->stHeader.u32Dir = 1;
    stIspApiData->stHeader.s32Ret = 0;
    memcpy(stIspApiData->u8Data, data, sizeof(MI_ISP_AE_WinWeightModeType_e));
    stIspApiData->stHeader.s32Ret = IspmidCusApiSet(stIspApiData);
    CamOsMemRelease(stIspApiData);

    return s32Ret;
}

s32 ISPMID_AE_GetAeWinWgtMode(u32 Channel, MI_ISP_AE_WinWeightModeType_e *data)
{
    s32 s32Ret = 0;
    IspMid_CusApiData_t *stIspApiData;

    stIspApiData = CamOsMemAlloc(sizeof(IspMid_CusApiHeader_t) + sizeof(MI_ISP_AE_WinWeightModeType_e));
    stIspApiData->stHeader.u32HeadSize = sizeof(IspMid_CusApiHeader_t);
    stIspApiData->stHeader.u32DataLen = sizeof(MI_ISP_AE_WinWeightModeType_e);
    stIspApiData->stHeader.u32CtrlID = 0x140C;
    stIspApiData->stHeader.u32Channel = Channel;
    stIspApiData->stHeader.u32Dir = 2;
    stIspApiData->stHeader.s32Ret = 0;
    stIspApiData->stHeader.s32Ret = IspmidCusApiGet(stIspApiData);
    memcpy(data, stIspApiData->u8Data, sizeof(MI_ISP_AE_WinWeightModeType_e));
    CamOsMemRelease(stIspApiData);

    return s32Ret;
}

void TestIspApiCmd(u32 Channel)
{
    MI_ISP_AE_WinWeightModeType_e eCmd = E_SS_AE_WEIGHT_SPOT;
    MI_ISP_AE_WinWeightModeType_e eRet = E_SS_AE_WEIGHT_AVERAGE;
    Cus3AEnable_t stCus3AStatus;

    CameraIsp_GetStatusCus3A(0, Channel, &stCus3AStatus);
    if (stCus3AStatus.bAE || stCus3AStatus.bAWB || stCus3AStatus.bAF)
    {
        ISPMID_DBG("[Set] Value = %d\n", eCmd);
        ISPMID_AE_SetAeWinWgtMode(Channel, &eCmd);
        ISPMID_AE_GetAeWinWgtMode(Channel, &eRet);
        ISPMID_DBG("[Get] Value = %d\n", eRet);
    }
}
