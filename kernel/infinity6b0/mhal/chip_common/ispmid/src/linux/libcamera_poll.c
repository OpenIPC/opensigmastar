#include <linux/fs.h>
#include <linux/list.h>
#include <linux/miscdevice.h>
#include <linux/poll.h>
#include <linux/slab.h>
#include <linux/uaccess.h>
#include <linux/wait.h>
#include "cam_os_wrapper.h"
#include "../../inc/isplog.h"
#include "../../../cmdq_service/drv/pub/mhal_cmdq.h"
#include "../../../isp/common/drv_ms_isp_general.h"
#include "../../../mload/hal/infinity6b0/inc/hal_mload.h"
#include "../../../isp/drv/pub/drv_isp_shadow.h"
#include "../../pub/libcamera_cus3a.h"
#include "../../../ispalgo/drv/pub/mi_isp_3a_datatype.h"
#include "../../../cus3a/drv/pub/cus3a_common.h"
#include "../../../common/mhal_common.h"

int CameraIsp_GetStatusCus3A(unsigned int nSerialCh, Cus3AEnable_t *pEn);

typedef struct
{
    u32 u32ChStatus;
    u32 u32ChAeEn;
    u32 u32ChAwbEn;
    u32 u32ChAfEn;
} Cus3A_FrameStart_Priv_Data_t;

typedef struct
{
    struct list_head list;
    wait_queue_head_t waitq;
    Cus3A_FrameStart_Priv_Data_t pdata;
    int ready;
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
    unsigned char u8Data[];
} IspMid_CusApiData_t;

typedef struct
{
    struct list_head list;
    wait_queue_head_t waitq;
    int ready;
    IspMid_CusApiData_t pdata;
} IspCusApiLink_t;

static inline void IspmidFeLockInit(void);
static inline void IspmidFeLock(void);
static inline void IspmidFeUnlock(void);
static int isp_fe_open(struct inode *inode, struct file *fp);
static int isp_fe_release(struct inode *inode, struct file *fp);
static ssize_t isp_fe_fread(struct file *fp, char *buf, size_t size, loff_t *ppos);
unsigned int isp_fe_poll(struct file *fp, poll_table *wait);
void AddFeNode(void);
void IspmidFrameEvent(unsigned int nCh, unsigned int nType);
void IspmidAlgoEvent(unsigned int nCh, CUS3A_ALGO_TYPE_e eType, unsigned char bEn);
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
void IspmidCusApiEvent(IspMid_CusApiData_t *stIspApiData);
inline int IspmidCusApiSet(IspMid_CusApiData_t *stIspApiData);
int IspmidCusApiGet(IspMid_CusApiData_t *stIspApiData);
int ISPMID_AE_SetAeWinWgtMode(unsigned int Channel, MI_ISP_AE_WIN_WEIGHT_MODE_TYPE_e *data);
int ISPMID_AE_GetAeWinWgtMode(unsigned int Channel, MI_ISP_AE_WIN_WEIGHT_MODE_TYPE_e *data);
void TestIspApiCmd(unsigned int Channel);

static struct list_head gIspFeWqList = {&gIspFeWqList, &gIspFeWqList};

static struct list_head gIspCusApiWqList = {&gIspCusApiWqList, &gIspCusApiWqList};

CamOsMutex_t g_IspmidFsLock;

static inline void IspmidFeLockInit(void)
{
    CamOsMutexInit(&g_IspmidFsLock);
}

static inline void IspmidFeLock(void)
{
    CamOsMutexLock(&g_IspmidFsLock);
}

static inline void IspmidFeUnlock(void)
{
    CamOsMutexUnlock(&g_IspmidFsLock);
}

static int isp_fe_open(struct inode *inode, struct file *fp)
{
    IspIrqLink_t *data;

    data = kmalloc(sizeof(IspIrqLink_t), GFP_KERNEL);
    if (!data)
        return -ENOENT;

    memset(data, 0, sizeof(IspIrqLink_t));
    init_waitqueue_head(&data->waitq);
    IspmidFeLockInit();
    IspmidFeLock();
    list_add(&data->list, &gIspFeWqList);
    IspmidFeUnlock();
    fp->private_data = data;

    return 0;
}

static int isp_fe_release(struct inode *inode, struct file *fp)
{
    int iVar1;
    int *piVar2;
    int *p0;

    p0 = fp->private_data;
    if ((fp != NULL) && (p0 != NULL))
    {
        CamOsMutexLock(&g_IspmidFsLock);
        iVar1 = *p0;
        piVar2 = (int *)p0[1];
        *(int **)(iVar1 + 4) = piVar2;
        *piVar2 = iVar1;
        *p0 = 0x100;
        p0[1] = 0x200;
        CamOsMutexUnlock(&g_IspmidFsLock);
        CamOsMutexDestroy(&g_IspmidFsLock);
        kfree(p0);
    }
    return 0;
}

static ssize_t isp_fe_fread(struct file *fp, char *buf, size_t size, loff_t *ppos)
{
    size_t p2;
    char *pcVar1;
    void *p1;
    loff_t *plStack_18;

    if (fp != NULL)
    {
        if (buf == NULL)
        {
            return 0;
        }
        if (fp->private_data != NULL)
        {
            p1 = (void *)((int)fp->private_data + 0x20);
            plStack_18 = ppos;
            CamOsMutexLock(&g_IspmidFsLock);
            p2 = size;
            if (0xf < size)
            {
                p2 = 0x10;
            }
            pcVar1 = *(char **)(((u32)&plStack_18 & 0xffffe000) + 8);
            if (!((u32)((u32)buf) + (u32)(p2) < (u32)((u32)buf)) && buf + p2 <= pcVar1)
            {
                pcVar1 = NULL;
            }
            if (pcVar1 == NULL)
            {
                p2 = __copy_to_user(buf,p1,p2);
            }
            if (p2 != 0)
            {
                size = 0;
            }
            __memzero(p1,0x10);
            CamOsMutexUnlock(&g_IspmidFsLock);
            return size;
        }
    }
    return 0;
}

unsigned int isp_fe_poll(struct file *fp, poll_table *wait)
{
    void *pvVar1;

    pvVar1 = fp->private_data;
    if (((fp != NULL) && (wait != NULL)) && (pvVar1 != NULL))
    {
        if (wait->_qproc != (poll_queue_proc)0x0)
        {
            (*wait->_qproc)(fp,(wait_queue_head_t *)((int)pvVar1 + 8),wait);
        }
        if (*(int *)((int)pvVar1 + 0x30) != 0)
        {
            *(u32 *)((int)pvVar1 + 0x30) = 0;
            return 0x41;
        }
    }
    return 0;
}

struct file_operations isp_fe_fops = {NULL, NULL, isp_fe_fread, NULL, NULL, NULL, NULL, NULL, isp_fe_poll, NULL, NULL, NULL, isp_fe_open, NULL, isp_fe_release};

struct miscdevice g_isp_fe_dev;
void AddFeNode(void)
{
    g_isp_fe_dev.minor = MISC_DYNAMIC_MINOR;
    g_isp_fe_dev.name = "isp_fe";
    g_isp_fe_dev.fops = &isp_fe_fops;
    g_isp_fe_dev.parent = NULL;
    misc_register(&g_isp_fe_dev);
}

void IspmidFrameEvent(unsigned int nCh, unsigned int nType)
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

void IspmidAlgoEvent(unsigned int nCh, CUS3A_ALGO_TYPE_e eType, unsigned char bEn)
{
    struct list_head *pos;
    IspIrqLink_t *elm;

    IspmidFeLock();
    list_for_each(pos, &gIspFeWqList)
    {
        u32 *pEn;

        elm = list_entry(pos, IspIrqLink_t, list);
        if (eType == E_ALGO_TYPE_AE)
            pEn = &elm->pdata.u32ChAeEn;
        else if (eType == E_ALGO_TYPE_AWB)
            pEn = &elm->pdata.u32ChAwbEn;
        else if (eType == E_ALGO_TYPE_AF)
            pEn = &elm->pdata.u32ChAfEn;
        else
        {
            CamOsPrintf("[%s] AlgoType Error %d\n", __FUNCTION__, eType);
            pEn = NULL;
        }

        if (bEn)
            *pEn |= (1 << nCh);
        else
            *pEn &= ~(1 << nCh);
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

static unsigned int u32SendDone;
static unsigned int u32RecvDone;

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
    int *p0;
    u32 p1;
    char *pcVar1;
    void *pvVar2;
    size_t p2;
    u32 __n;
    loff_t *plStack_20;

    pvVar2 = fp->private_data;
    plStack_20 = ppos;
    CamOsMutexLock(&g_IspmidCusApiLock);
    p0 = (int *)((int)pvVar2 + 0x24);
    __n = *(int *)((int)pvVar2 + 0x28) + *p0;
    p2 = size;
    if (__n <= size)
    {
        p2 = __n;
    }
    pcVar1 = *(char **)(((u32)&plStack_20 & 0xffffe000) + 8);
    if (!((u32)((u32)buf) + (u32)(p2) < (u32)((u32)buf)) && buf + p2 <= pcVar1)
    {
        pcVar1 = NULL;
    }
    p1 = p2;
    if (pcVar1 == NULL)
    {
        p1 = __copy_from_user(p0,buf,p2);
    }
    if (p1 != 0)
    {
        size = 0;
        __memzero((void *)((p2 - p1) + (int)p0),p1);
    }
    if (size <= __n)
    {
        __n = size;
    }
    memcpy(&g_IspApiData,p0,__n);
    u32RecvDone = 1;
    CamOsMutexUnlock(&g_IspmidCusApiLock);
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

struct file_operations ispmid_cusapi_fops = {
    NULL, NULL, IspMid_CusApi_fread, IspMid_CusApi_fwrite, NULL, NULL, NULL, NULL, IspMid_CusApi_poll, NULL, NULL,
    NULL, IspMid_CusApi_Open, NULL, IspMid_CusApi_release,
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

inline int IspmidCusApiSet(IspMid_CusApiData_t *stIspApiData)
{
    s32 s32Ret = 0;

    u32SendDone = 0;
    IspmidCusApiEvent(stIspApiData);

    return s32Ret;
}

int IspmidCusApiGet(IspMid_CusApiData_t *stIspApiData)
{
    u32SendDone = 0;
    u32RecvDone = 0;
    IspmidCusApiEvent(stIspApiData);
    return 0;
}

int ISPMID_AE_SetAeWinWgtMode(unsigned int Channel, MI_ISP_AE_WIN_WEIGHT_MODE_TYPE_e *data)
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

int ISPMID_AE_GetAeWinWgtMode(unsigned int Channel, MI_ISP_AE_WIN_WEIGHT_MODE_TYPE_e *data)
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

void TestIspApiCmd(unsigned int Channel)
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
