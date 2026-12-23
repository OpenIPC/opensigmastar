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
#include "../../../cmdq_service/drv/pub/mhal_cmdq.h"
#include "../../../isp/common/drv_ms_isp_general.h"
#include "../../../mload/hal/mercury6/inc/hal_mload.h"
#include "../../../isp/drv/pub/drv_isp_shadow.h"
#include "../../pub/libcamera_cus3a.h"
#include "../../pub/libcamera_iq_struct.h"
#include "../../../ispalgo/drv/pub/mi_isp_3a_datatype.h"
#include "../../../cus3a/drv/pub/cus3a_common.h"

typedef struct
{
    u32 u32ChStatus;
    u32 u32ChAeEn;
    u32 u32ChAwbEn;
    u32 u32ChAfEn;
    u32 u32ChReopen;
    u32 u32ChAlgoBypass[E_ALGO_TYPE_MAX];
} Cus3A_FrameStart_Priv_Data_t;

typedef enum
{
    CUS3A_CMD_FRAME_SYNC = 0,
    CUS3A_CMD_ALGO_ACK = 1,
    CUS3A_CMD_GET_AF_HW_STATS = 2,
    CUS3A_CMD_GET_AF_STATUS = 3,
} CUS3A_CMD_e;

typedef struct
{
    struct list_head list;
    wait_queue_head_t waitq;
    Cus3A_FrameStart_Priv_Data_t pdata;
    int ready;
    CUS3A_CMD_t tApiCtrl;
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

s32 MS_CAM_ISP_GetAfHwStats(u32 nChannel, ISP_AF_HW_STATSISTICS_t *AFInfo);
s32 MS_CAM_ISP_GetAfStatus(u32 nChannel, CusAFInfo_t *pStatus);
static inline void IspmidFeLockInit(void);
static inline void IspmidFeLockRelease(void);
static void IspmidFeLock(void);
static void IspmidFeUnlock(void);
static int isp_fe_open(struct inode *inode, struct file *fp);
static int isp_fe_release(struct inode *inode, struct file *fp);
static ssize_t isp_fe_fread(struct file *fp, char *buf, size_t size, loff_t *ppos);
static ssize_t isp_fe_write(struct file *fp, const char *buf, size_t size, loff_t *ppos);
unsigned int isp_fe_poll(struct file *fp, poll_table *wait);
void AddFeNode(void);
void RemoveFeNode(void);
void IspmidFrameEvent(u32 nCh, u32 nType);
void IspmidConfigFrameEvent(u32 nCh, u32 nBypassAlgo);
void IspmidReopenEvent(u32 nCh);
void IspmidAlgoEvent(u32 nCh, CUS3A_ALGO_TYPE_e eType, u8 bEn);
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
s32 ISPMID_AE_SetAeWinWgtMode(u32 Channel, MI_ISP_AE_WIN_WEIGHT_MODE_TYPE_e *data);
s32 ISPMID_AE_GetAeWinWgtMode(u32 Channel, MI_ISP_AE_WIN_WEIGHT_MODE_TYPE_e *data);
void TestIspApiCmd(u32 Channel);

CamOsMutex_t g_IspmidFsLock;

static inline void IspmidFeLockInit(void)
{
    CamOsMutexInit(&g_IspmidFsLock);
}

static inline void IspmidFeLockRelease(void)
{
    CamOsMutexDestroy(&g_IspmidFsLock);
}

static void IspmidFeLock(void)
{
    CamOsMutexLock(&g_IspmidFsLock);
}

static void IspmidFeUnlock(void)
{
    CamOsMutexUnlock(&g_IspmidFsLock);
}

static LIST_HEAD(gIspFeWqList);
static u32 gIspFeAlgoEn[E_ALGO_TYPE_MAX];
static ISP_AF_HW_STATSISTICS_t gIspFeAfStats;

static int isp_fe_open(struct inode *inode, struct file *fp)
{
    IspIrqLink_t *data;

    data = kmalloc(sizeof(IspIrqLink_t), GFP_KERNEL);
    if (!data)
        return -ENOENT;

    memset(data, 0, sizeof(IspIrqLink_t));
    init_waitqueue_head(&data->waitq);
    IspmidFeLock();
    list_add(&data->list, &gIspFeWqList);
    IspmidFeUnlock();
    fp->private_data = data;

    return 0;
}

static int isp_fe_release(struct inode *inode, struct file *fp)
{
    IspIrqLink_t *data;

    if (!fp || !fp->private_data)
        return 0;

    data = (IspIrqLink_t *)fp->private_data;
    IspmidFeLock();
    list_del(&data->list);
    IspmidFeUnlock();
    kfree(data);

    return 0;
}

static ssize_t isp_fe_fread(struct file *fp, char *buf, size_t size, loff_t *ppos)
{
    IspIrqLink_t *data;
    unsigned long ret;

    if (!fp || !buf || !fp->private_data)
        return 0;

    data = (IspIrqLink_t *)fp->private_data;

    switch (data->tApiCtrl.uCmd)
    {
        case CUS3A_CMD_GET_AF_HW_STATS:
            if (size < sizeof(gIspFeAfStats))
                return -EINVAL;

            IspmidFeLock();
            MS_CAM_ISP_GetAfHwStats(data->tApiCtrl.uCh, &gIspFeAfStats);
            ret = copy_to_user(buf, &gIspFeAfStats, sizeof(gIspFeAfStats));
            IspmidFeUnlock();
            return sizeof(gIspFeAfStats) - ret;

        case CUS3A_CMD_GET_AF_STATUS:
        {
            CusAFInfo_t info;

            if (size < sizeof(info))
                return -EINVAL;

            memset(&info, 0, sizeof(info));
            MS_CAM_ISP_GetAfStatus(data->tApiCtrl.uCh, &info);
            ret = copy_to_user(buf, &info, sizeof(info));
            return sizeof(info) - ret;
        }

        case CUS3A_CMD_FRAME_SYNC:
            break;

        default:
            return 0;
    }

    IspmidFeLock();
    data->pdata.u32ChAeEn = gIspFeAlgoEn[E_ALGO_TYPE_AE];
    data->pdata.u32ChAwbEn = gIspFeAlgoEn[E_ALGO_TYPE_AWB];
    data->pdata.u32ChAfEn = gIspFeAlgoEn[E_ALGO_TYPE_AF];
    ret = copy_to_user(buf, &data->pdata, size > sizeof(data->pdata) ? sizeof(data->pdata) : size);
    data->pdata.u32ChStatus = 0;
    memset(data->pdata.u32ChAlgoBypass, 0, sizeof(data->pdata.u32ChAlgoBypass));
    if (ret)
        size = 0;
    data->pdata.u32ChReopen = 0;
    IspmidFeUnlock();

    return size;
}

static ssize_t isp_fe_write(struct file *fp, const char *buf, size_t size, loff_t *ppos)
{
    IspIrqLink_t *data;
    CUS3A_CMD_t tCmd;

    if (!fp || !buf || !fp->private_data)
        return 0;

    if (size < sizeof(tCmd))
        return -EINVAL;

    if (copy_from_user(&tCmd, buf, sizeof(tCmd)))
        return -EFAULT;

    if (tCmd.uCh >= 32)
        return -EINVAL;

    data = (IspIrqLink_t *)fp->private_data;
    data->tApiCtrl = tCmd;

    return sizeof(tCmd);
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
    .read = isp_fe_fread,
    .write = isp_fe_write,
    .poll = isp_fe_poll,
    .open = isp_fe_open,
    .release = isp_fe_release,
};

struct miscdevice g_isp_fe_dev;
void AddFeNode(void)
{
    IspmidFeLockInit();
    g_isp_fe_dev.minor = MISC_DYNAMIC_MINOR;
    g_isp_fe_dev.name = "isp_fe";
    g_isp_fe_dev.fops = &isp_fe_fops;
    g_isp_fe_dev.parent = NULL;
    misc_register(&g_isp_fe_dev);
}

void RemoveFeNode(void)
{
    misc_deregister(&g_isp_fe_dev);
    IspmidFeLockRelease();
}

void IspmidFrameEvent(u32 nCh, u32 nType)
{
    struct list_head *pos;
    IspIrqLink_t *elm;

    IspmidFeLock();
    list_for_each(pos, &gIspFeWqList)
    {
        elm = list_entry(pos, IspIrqLink_t, list);
        elm->ready = 1;
        elm->pdata.u32ChStatus |= (1 << nCh);
        wake_up_interruptible_all(&elm->waitq);
    }
    IspmidFeUnlock();
}

void IspmidConfigFrameEvent(u32 nCh, u32 nBypassAlgo)
{
    struct list_head *pos;
    IspIrqLink_t *elm;
    u32 i;

    IspmidFeLock();
    list_for_each(pos, &gIspFeWqList)
    {
        elm = list_entry(pos, IspIrqLink_t, list);
        for (i = 0; i < E_ALGO_TYPE_MAX; i++)
        {
            if (nBypassAlgo & (1 << i))
                elm->pdata.u32ChAlgoBypass[i] |= (1 << nCh);
        }
    }
    IspmidFeUnlock();
}

void IspmidReopenEvent(u32 nCh)
{
    struct list_head *pos;
    IspIrqLink_t *elm;

    IspmidFeLock();
    list_for_each(pos, &gIspFeWqList)
    {
        elm = list_entry(pos, IspIrqLink_t, list);
        elm->pdata.u32ChReopen |= (1 << nCh);
        elm->ready = 1;
        wake_up_interruptible_all(&elm->waitq);
    }
    IspmidFeUnlock();
}

void IspmidAlgoEvent(u32 nCh, CUS3A_ALGO_TYPE_e eType, u8 bEn)
{
    struct list_head *pos;
    IspIrqLink_t *elm;

    if (eType >= E_ALGO_TYPE_MAX)
    {
        CamOsPrintf("[%s] AlgoType Error %d\n", __FUNCTION__, eType);
        return;
    }

    IspmidFeLock();
    if (bEn)
        gIspFeAlgoEn[eType] |= (1 << nCh);
    else
        gIspFeAlgoEn[eType] &= ~(1 << nCh);

    list_for_each(pos, &gIspFeWqList)
    {
        elm = list_entry(pos, IspIrqLink_t, list);
        elm->ready = 1;
        wake_up_interruptible_all(&elm->waitq);
    }
    IspmidFeUnlock();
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
    IspmidCusApiLockInit();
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
    IspmidCusApiLockRelease();
    kfree(data);

    return 0;
}

static ssize_t IspMid_CusApi_fread(struct file *fp, char *buf, size_t size, loff_t *ppos)
{
    IspCusApiLink_t *data = (IspCusApiLink_t *)fp->private_data;
    u32 u32ApiLen;

    IspmidCusApiLock();
    u32ApiLen = data->pdata.stHeader.u32HeadSize + data->pdata.stHeader.u32DataLen;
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

    IspmidCusApiLock();
    list_for_each(pos, &gIspCusApiWqList)
    {
        elm = list_entry(pos, IspCusApiLink_t, list);
        memcpy(&elm->pdata, stIspApiData, stIspApiData->stHeader.u32HeadSize + stIspApiData->stHeader.u32DataLen);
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

s32 ISPMID_AE_SetAeWinWgtMode(u32 Channel, MI_ISP_AE_WIN_WEIGHT_MODE_TYPE_e *data)
{
    s32 s32Ret = 0;
    IspMid_CusApiData_t *stIspApiData;

    stIspApiData = CamOsMemAlloc(sizeof(IspMid_CusApiHeader_t) + sizeof(MI_ISP_AE_WIN_WEIGHT_MODE_TYPE_e));
    stIspApiData->stHeader.u32HeadSize = sizeof(IspMid_CusApiHeader_t);
    stIspApiData->stHeader.u32DataLen = sizeof(MI_ISP_AE_WIN_WEIGHT_MODE_TYPE_e);
    stIspApiData->stHeader.u32CtrlID = 0x140C;
    stIspApiData->stHeader.u32Channel = Channel;
    stIspApiData->stHeader.u32Dir = 1;
    stIspApiData->stHeader.s32Ret = 0;
    memcpy(stIspApiData->u8Data, data, sizeof(MI_ISP_AE_WIN_WEIGHT_MODE_TYPE_e));
    stIspApiData->stHeader.s32Ret = IspmidCusApiSet(stIspApiData);
    CamOsMemRelease(stIspApiData);

    return s32Ret;
}

s32 ISPMID_AE_GetAeWinWgtMode(u32 Channel, MI_ISP_AE_WIN_WEIGHT_MODE_TYPE_e *data)
{
    s32 s32Ret = 0;
    IspMid_CusApiData_t *stIspApiData;

    stIspApiData = CamOsMemAlloc(sizeof(IspMid_CusApiHeader_t) + sizeof(MI_ISP_AE_WIN_WEIGHT_MODE_TYPE_e));
    stIspApiData->stHeader.u32HeadSize = sizeof(IspMid_CusApiHeader_t);
    stIspApiData->stHeader.u32DataLen = sizeof(MI_ISP_AE_WIN_WEIGHT_MODE_TYPE_e);
    stIspApiData->stHeader.u32CtrlID = 0x140C;
    stIspApiData->stHeader.u32Channel = Channel;
    stIspApiData->stHeader.u32Dir = 2;
    stIspApiData->stHeader.s32Ret = 0;
    stIspApiData->stHeader.s32Ret = IspmidCusApiGet(stIspApiData);
    memcpy(data, stIspApiData->u8Data, sizeof(MI_ISP_AE_WIN_WEIGHT_MODE_TYPE_e));
    CamOsMemRelease(stIspApiData);

    return s32Ret;
}

void TestIspApiCmd(u32 Channel)
{
    MI_ISP_AE_WIN_WEIGHT_MODE_TYPE_e eCmd = SS_AE_WEIGHT_SPOT;
    MI_ISP_AE_WIN_WEIGHT_MODE_TYPE_e eRet = SS_AE_WEIGHT_AVERAGE;
    Cus3AEnable_t stCus3AStatus;

    CameraIsp_GetStatusCus3A(Channel, &stCus3AStatus);
    if (stCus3AStatus.bAE || stCus3AStatus.bAWB || stCus3AStatus.bAF)
    {
        ISPMID_DBG("[Set] Value = %d\n", eCmd);
        ISPMID_AE_SetAeWinWgtMode(Channel, &eCmd);
        ISPMID_AE_GetAeWinWgtMode(Channel, &eRet);
        ISPMID_DBG("[Get] Value = %d\n", eRet);
    }
}
