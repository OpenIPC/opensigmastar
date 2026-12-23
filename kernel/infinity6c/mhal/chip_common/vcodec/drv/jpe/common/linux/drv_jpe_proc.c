#include <linux/fs.h>
#include <linux/module.h>
#include <linux/proc_fs.h>
#include <linux/seq_file.h>
#include <linux/string.h>
#include "cam_os_wrapper.h"
#include "../../../../hal/common/inc/mhve_def.h"
#include "../../sstar_v3/inc/drv_jpe_dev.h"
#include "../inc/drv_jpe_proc.h"

#define VEN_ERR(fmt, args...) CamOsPrintf("[ven-e][%s] " fmt, g_stVenLogFilters[ven_log_tag].tagStr, ##args)

int  DrvJpeProcCoreShowDevInfo(void *pstSeqFile, void *pVoid);
int  DrvJpeProcCoreShowCtxInfo(void *pstSeqFile, void *pVoid);
void DrvJpeProcCoreWriteCtxInfo(u32 s32DevId, u32 s32CtxId);
int  DrvJpeProcCoreProcRegister(JpeDev_t *pstJpeDev);
int  DrvJpeProcCoreProcUnRegister(JpeDev_t *pstJpeDev);

static const ven_tag_e ven_log_tag = VEN_LOG_TAG_JPE_DEFAULT;

static struct proc_dir_entry *g_pstRootJpeDir;
CamOsMutex_t                  g_stJpeProcInitMutex;

static int _DrvJpeProcShowDevInfo(struct seq_file *pstSeqFile, void *pVoid)
{
    return DrvJpeProcCoreShowDevInfo(pstSeqFile, pVoid);
}

static int _DrvJpeProcOpenDevInfo(struct inode *pstInode, struct file *pstFile)
{
    return single_open(pstFile, _DrvJpeProcShowDevInfo, NULL);
}

static const struct proc_ops g_stJpeProcDevInfo = {
    .proc_open    = _DrvJpeProcOpenDevInfo,
    .proc_read    = seq_read,
    .proc_lseek   = seq_lseek,
    .proc_release = single_release,
};

static int _DrvJpeProcShowCtxInfo(struct seq_file *pstSeqFile, void *pVoid)
{
    return DrvJpeProcCoreShowCtxInfo(pstSeqFile, pVoid);
}

static int _DrvJpeProcOpenCtxInfo(struct inode *pstInode, struct file *pstFile)
{
    return single_open(pstFile, _DrvJpeProcShowCtxInfo, NULL);
}

static ssize_t _DrvJpeProcWriteCtxInfo(struct file *pstFile, const char *pu8Buffer, size_t count, loff_t *pos)
{
    char   u8Buf[12] = "0x00000000\n";
    size_t len       = min(count, sizeof(u8Buf) - 1);
    u32    u32Val[2] = {0};

    if (CamOsCopyFromUpperLayer(u8Buf, (void *)pu8Buffer, len))
        return count;

    u8Buf[len] = '\0';
    if (sscanf(u8Buf, "%d %d", &u32Val[0], &u32Val[1]) == 2)
        DrvJpeProcCoreWriteCtxInfo(u32Val[0], u32Val[1]);

    return strnlen(u8Buf, len);
}

static const struct proc_ops g_stJpeProcCtxInfo = {
    .proc_open    = _DrvJpeProcOpenCtxInfo,
    .proc_read    = seq_read,
    .proc_write   = _DrvJpeProcWriteCtxInfo,
    .proc_lseek   = seq_lseek,
    .proc_release = single_release,
};

void DrvJpeProcInit(void *pstJpeDev)
{
    CamOsMutexLock(&g_stJpeProcInitMutex);
    if (DrvJpeProcCoreProcRegister((JpeDev_t *)pstJpeDev) == 1)
    {
        g_pstRootJpeDir = proc_mkdir("jpe", NULL);
        if (!g_pstRootJpeDir)
        {
            VEN_ERR("can not create proc\n");
        }
        else
        {
            proc_create("dev_info", S_IRUGO, g_pstRootJpeDir, &g_stJpeProcDevInfo);
            proc_create("ctx_info", S_IRUGO, g_pstRootJpeDir, &g_stJpeProcCtxInfo);
        }
    }
    CamOsMutexUnlock(&g_stJpeProcInitMutex);
}

void DrvJpeProcDeInit(void *pstJpeDev)
{
    CamOsMutexLock(&g_stJpeProcInitMutex);
    if (DrvJpeProcCoreProcUnRegister((JpeDev_t *)pstJpeDev) == 0 && g_pstRootJpeDir)
    {
        remove_proc_entry("dev_info", g_pstRootJpeDir);
        remove_proc_entry("ctx_info", g_pstRootJpeDir);
        remove_proc_entry("jpe", NULL);
        g_pstRootJpeDir = NULL;
    }
    CamOsMutexUnlock(&g_stJpeProcInitMutex);
}
