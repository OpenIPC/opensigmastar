#include <linux/fs.h>
#include <linux/seq_file.h>
#include <linux/proc_fs.h>
#include <linux/uaccess.h>
#include "cam_os_wrapper.h"
#include "mhal_common.h"
#include "mhal_cmdq.h"
#include "mhal_divp_datatype.h"
#include "mhal_dip.h"
#include "mhal_dip_common.h"
#include "mdrv_divp.h"
#include "dip_dbg.h"
#include "divp_proc.h"

MS_BOOL HAL_XC_HvspSramDump(void *pstCmdQInfo, HalDipHvspSramDumpType_e endump, u32 u32Sram, HalDipHvspSramColorType_e eChromaEn);

#define DIVP_HVSP_NAME_SIZE 256
#define DIVP_HVSP_ARG_NUM   3
#define DIVP_HVSP_SRAM_NUM  640
#define DIVP_HVSP_FILE_MAX  0x10000
#define DIVP_HVSP_IDLE_WAIT 100

typedef struct
{
    int argc;
    char **argv;
} DrvDivpOsStringConfig_t;

static int DivpDbglvlProcShow(struct seq_file *m, void *v);
static int DivpDbglvlProcOpen(struct inode *inode, struct file *file);
static ssize_t DivpDbglvlProcWrite(struct file *file, const char *buffer, size_t count, loff_t *pos);
static ssize_t DivpDevInfoProcWrite(struct file *file, const char *buffer, size_t count, loff_t *pos);
static int DivpDevInfoProcShow(struct seq_file *m, void *v);
static int DivpDevInfoProcOpen(struct inode *inode, struct file *file);
static int DivpShowChanInfoProcShow(struct seq_file *m, void *v);
static int DivpShowChanInfoProcOpen(struct inode *inode, struct file *file);
static ssize_t DivpShowChanInfoProcWrite(struct file *file, const char *buffer, size_t count, loff_t *pos);
static int DivpDumpFinalCmdProcShow(struct seq_file *m, void *v);
static int DivpDumpFinalCmdProcOpen(struct inode *inode, struct file *file);
static int DivpDumpHvspProcShow(struct seq_file *m, void *v);
static int DivpDumpHvspProcOpen(struct inode *inode, struct file *file);
struct file *DrvDivpFsOpenFile(char *path, int flag, int mode);
long unsigned int DrvDivpFsGetSize(struct file *fp);
int DrvDivpFsReadFile(struct file *fp, char *buf, int readlen);
int DrvDivpFsCloseFile(struct file *fp);
int DrvDivpOsStrToL(char *str, u16 u16Base, u32 *pValue);
int _DrvDivpOsSplit(char **arr, char *str, char *del, int max);
void DrvDivpOsSplitString(char *str, DrvDivpOsStringConfig_t *pstStrCfg, int max);
static ssize_t DivpDumpHvspProcWrite(struct file *file, const char *buffer, size_t count, loff_t *pos);
void DivpProcInit(void);
void DivpProcDeInit(void);

static unsigned int gInitDivpProc;

static int g_s32ShowChanInfoId = -1;

static char *pvHvspFilter;

struct proc_dir_entry *gpRootDivpDir;

static int DivpDbglvlProcShow(struct seq_file *m, void *v)
{
    seq_printf(m,"0: disbale, 1: level 1, 2: level 2, 4: level 3, 7: all\n");
    seq_printf(m,"dbglvl = 0x%08x\n",gDipDbgLvl);
    return 0;
}

static int DivpDbglvlProcOpen(struct inode *inode, struct file *file)
{
    return single_open(file, DivpDbglvlProcShow, NULL);
}

static ssize_t DivpDbglvlProcWrite(struct file *file, const char *buffer, size_t count, loff_t *pos)
{
    char buf[12] = "0x00000000\n";
    size_t len = min(sizeof(buf) - 1, count);
    unsigned long val;

    if (copy_from_user(buf, buffer, len))
        return count;
    buf[len] = 0;
    if (sscanf(buf, "%li", &val) != 1)
    {
        CamOsPrintf(": %s is not in hex or decimal form.\n", buf);
    }
    else
    {
        gDipDbgLvl = val;
    }

    return strnlen(buf, len);
}

static const struct file_operations DivpDbglvlProcOps = {
    .open = DivpDbglvlProcOpen,
    .read = seq_read,
    .write = DivpDbglvlProcWrite,
    .llseek = seq_lseek,
    .release = single_release,
};

static ssize_t DivpDevInfoProcWrite(struct file *file, const char *buffer, size_t count, loff_t *pos)
{
    char buf[12] = "0x00000000\n";
    size_t len = min(sizeof(buf) - 1, count);
    unsigned long val;

    if (copy_from_user(buf, buffer, len))
        return count;
    buf[len] = 0;
    if (sscanf(buf, "%li", &val) != 1)
    {
        CamOsPrintf(": %s is not in hex or decimal form.\n", buf);
    }
    else
    {
        gDipDevReport = val;
        HAL_XC_DIP_InitReportSetting(NULL, g_stDipRes[0].devinfo, &g_stDipRes[0].eReport);
    }

    return strnlen(buf, len);
}

static int DivpDevInfoProcShow(struct seq_file *m, void *v)
{
    int i;
    DivpPrivateDevData *dev = &g_stDipRes[0];

    seq_printf(m, "-- Total DIVP channel num : %d ---------------------------------------------\n", dev->u8NumOpening);
    seq_printf(m, " ==========================================================================\n");
    seq_printf(m, "  Channel   InW   InH   InFt InSrc OutW OutH OutFt   FrmCnt  fps time\n");
    seq_printf(m, " --------------------------------------------------------------------------\n");
    for (i = 0; i < 34; i++)
    {
        if (dev->ctx[i])
        {
            seq_printf(m, "   %2d       %4d  %4d  %2d    %2d     %4d %4d %2d    %8d  %2d  %4d\n",
                       dev->ctx[i]->u8ChannelId,
                       dev->ctx[i]->stDiprInfo.u16Width, dev->ctx[i]->stDiprInfo.u16Height, dev->ctx[i]->stDiprInfo.enDataFmt,
                       dev->ctx[i]->stAttr.eInputSrc,
                       dev->ctx[i]->stDipwInfo.u16Width, dev->ctx[i]->stDipwInfo.u16Height, dev->ctx[i]->stDipwInfo.enDataFmt,
                       dev->ctx[i]->u32CurFrameCnt & 0xffff, dev->ctx[i]->fps, dev->ctx[i]->time_elapsed);
        }
    }
    seq_printf(m, "------------------------  Real Time Part ------------------------\n");
    seq_printf(m, "DIP is %s Ch:%hd FC@:%hd\n", HAL_XC_DIP_GetHWIdleStatus() ? "Idle" : "Active", HAL_XC_DIP_GetHWCh(), HAL_XC_DIP_GetHWFrameCnt());
    seq_printf(m, "DIP Done Info Ch:%hd FC:%hd @:%u\n", dev->stBufferInfo.stDoneInfo.u16ChanId, dev->stBufferInfo.stDoneInfo.u16FrameId, dev->stBufferInfo.stDoneInfo.u32DoneTimeStamp);
    if (dev->bIsInit && dev->eReport && dev->devinfo[2])
    {
        seq_printf(m, "-Report:%s- DMA:(%d)\n", dev->eReport == E_DIVP_PROC_REPORT_FRAMESYNC ? "FRAMESYNC" : "IMMEDIATE", (*(u32 *)dev->devinfo[2] & 0xfff) - 1);
    }
    else
    {
        seq_printf(m, "-bIsInit:%hhd- eReport:(%d) devinfo:%x\n", dev->bIsInit, dev->eReport, (u32)dev->devinfo[2]);
    }
    if (dev->bIsInit && dev->eReport && dev->devinfo[0])
    {
        seq_printf(m, "-Report:%s- CROP(H,V)=(%d,%d)\n", dev->eReport == E_DIVP_PROC_REPORT_FRAMESYNC ? "FRAMESYNC" : "IMMEDIATE", *(u32 *)dev->devinfo[0] - 1, *(u32 *)dev->devinfo[1] - 1);
    }
    seq_printf(m, "-- DivpDevInfoProcShow End ------------------------------------------------\n");
    return 0;
}

static int DivpDevInfoProcOpen(struct inode *inode, struct file *file)
{
    return single_open(file, DivpDevInfoProcShow, NULL);
}

static const struct file_operations DivpDevInfoProcOps = {
    .open = DivpDevInfoProcOpen,
    .read = seq_read,
    .write = DivpDevInfoProcWrite,
    .llseek = seq_lseek,
    .release = single_release,
};

static int DivpShowChanInfoProcShow(struct seq_file *m, void *v)
{
    DivpPrivateDevData *dev = &g_stDipRes[0];
    int nChnID = g_s32ShowChanInfoId;

    if (nChnID < 0 || nChnID >= 34)
    {
        seq_printf(m, "Please specify correct channel ID by below command: (0 ~ %d)\n  echo [ChanId] > /proc/divp/chan_info\n", 33);
    }
    else if (!dev->ctx[nChnID])
    {
        seq_printf(m, "!!!!!!!!!! Channel %d was NOT active !!!!!!!!!!\n", nChnID);
    }
    else
    {
        seq_printf(m, "==============================================================\n");
        seq_printf(m, "---------- Show information channel ID: %d  ----------\n", nChnID);
        seq_printf(m, "---------------- Input Information  ----------------\n");
        seq_printf(m, "3DDI=%d, ROT=%d\n", dev->ctx[nChnID]->stAttr.eDiType, dev->ctx[nChnID]->stAttr.eRotateType);
        seq_printf(m, "DIVP Crop (X, Y, W, H) = (%d, %d, %d, %d)\n", dev->ctx[nChnID]->stAttr.stCropWin.u16X, dev->ctx[nChnID]->stAttr.stCropWin.u16Y, dev->ctx[nChnID]->stAttr.stCropWin.u16Width, dev->ctx[nChnID]->stAttr.stCropWin.u16Height);
        seq_printf(m, "Addr0=0x%x, Addr1=0x%x\n", dev->ctx[nChnID]->stDiprInfo.u32YBufAddr, dev->ctx[nChnID]->stDiprInfo.u32CBufAddr);
        seq_printf(m, "    Resolution : %d x %d\n", dev->ctx[nChnID]->stDiprInfo.u16Width, dev->ctx[nChnID]->stDiprInfo.u16Height);
        seq_printf(m, "    Stride=%d, PxlFmt=%d\n", dev->ctx[nChnID]->stDiprInfo.u16Pitch, dev->ctx[nChnID]->stDiprInfo.enDataFmt);
        seq_printf(m, "---------------- Output Information  ----------------\n");
        seq_printf(m, "Addr=0x%x\n", dev->ctx[nChnID]->stDipwInfo.u32YBufAddr);
        seq_printf(m, "    Resolution : %d x %d\n", dev->ctx[nChnID]->stDipwInfo.u16Width, dev->ctx[nChnID]->stDipwInfo.u16Height);
        seq_printf(m, "    Stride=%d, PxlFmt=%d\n", dev->ctx[nChnID]->stDipwInfo.u16Pitch, dev->ctx[nChnID]->stDipwInfo.enDataFmt);
        seq_printf(m, "==============================================================\n");
    }
    return 0;
}

static int DivpShowChanInfoProcOpen(struct inode *inode, struct file *file)
{
    return single_open(file, DivpShowChanInfoProcShow, NULL);
}

static ssize_t DivpShowChanInfoProcWrite(struct file *file, const char *buffer, size_t count, loff_t *pos)
{
    char buf[12] = "0x00000000\n";
    size_t len = min(sizeof(buf) - 1, count);
    unsigned long val;

    if (copy_from_user(buf, buffer, len))
        return count;
    buf[len] = 0;
    if (sscanf(buf, "%li", &val) != 1)
    {
        CamOsPrintf(": %s is not in hex or decimal form.\n", buf);
    }
    else
    {
        g_s32ShowChanInfoId = val;
    }

    return strnlen(buf, len);
}

static const struct file_operations DivpShowChanInfoProcOps = {
    .open = DivpShowChanInfoProcOpen,
    .read = seq_read,
    .write = DivpShowChanInfoProcWrite,
    .llseek = seq_lseek,
    .release = single_release,
};

static int DivpDumpFinalCmdProcShow(struct seq_file *m, void *v)
{
    DivpPrivateDevData *dev = &g_stDipRes[0];
    int nChnID = dev->u8FinalChannelId;

    if (!dev->ctx[nChnID])
    {
        seq_printf(m, "!!!!!!!!!! Final Command %d was NOT active !!!!!!!!!!\n", nChnID);
    }
    else
    {
        seq_printf(m, "==============================================================\n");
        seq_printf(m, "---------- Final information channel ID: %d  ----------\n", nChnID);
        seq_printf(m, "---------------- Input Information  ----------------\n");
        seq_printf(m, "3DDI=%d, ROT=%d\n", dev->ctx[nChnID]->stAttr.eDiType, dev->ctx[nChnID]->stAttr.eRotateType);
        seq_printf(m, "DIVP Crop (X, Y, W, H) = (%d, %d, %d, %d)\n", dev->ctx[nChnID]->stAttr.stCropWin.u16X, dev->ctx[nChnID]->stAttr.stCropWin.u16Y, dev->ctx[nChnID]->stAttr.stCropWin.u16Width, dev->ctx[nChnID]->stAttr.stCropWin.u16Height);
        seq_printf(m, "Addr0=0x%x, Addr1=0x%x\n", dev->ctx[nChnID]->stDiprInfo.u32YBufAddr, dev->ctx[nChnID]->stDiprInfo.u32CBufAddr);
        seq_printf(m, "    Resolution : %d x %d\n", dev->ctx[nChnID]->stDiprInfo.u16Width, dev->ctx[nChnID]->stDiprInfo.u16Height);
        seq_printf(m, "    Stride=%d, PxlFmt=%d\n", dev->ctx[nChnID]->stDiprInfo.u16Pitch, dev->ctx[nChnID]->stDiprInfo.enDataFmt);
        seq_printf(m, "---------------- Output Information  ----------------\n");
        seq_printf(m, "Addr=0x%x\n", dev->ctx[nChnID]->stDipwInfo.u32YBufAddr);
        seq_printf(m, "    Resolution : %d x %d\n", dev->ctx[nChnID]->stDipwInfo.u16Width, dev->ctx[nChnID]->stDipwInfo.u16Height);
        seq_printf(m, "    Stride=%d, PxlFmt=%d\n", dev->ctx[nChnID]->stDipwInfo.u16Pitch, dev->ctx[nChnID]->stDipwInfo.enDataFmt);
        seq_printf(m, "==============================================================\n");
    }
    return 0;
}

static int DivpDumpFinalCmdProcOpen(struct inode *inode, struct file *file)
{
    return single_open(file, DivpDumpFinalCmdProcShow, NULL);
}

static const struct file_operations DivpDumpFinalCmdProcOps = {
    .open = DivpDumpFinalCmdProcOpen,
    .read = seq_read,
    .llseek = seq_lseek,
    .release = single_release,
};

static int DivpDumpHvspProcShow(struct seq_file *m, void *v)
{
    seq_printf(m, "==============================================================\n");
    seq_printf(m, "HVSP TBL NAME:%s\n", pvHvspFilter);
    seq_printf(m, "echo [file] [exec]\n\n");
    seq_printf(m, "==============================================================\n");
    return 0;
}

static int DivpDumpHvspProcOpen(struct inode *inode, struct file *file)
{
    return single_open(file, DivpDumpHvspProcShow, NULL);
}

struct file *DrvDivpFsOpenFile(char *path, int flag, int mode)
{
    struct file *filp = NULL;
    mm_segment_t oldfs;
    int err = 0;

    oldfs = get_fs();
    set_fs(KERNEL_DS);
    filp = filp_open(path, flag, mode);
    set_fs(oldfs);
    if (IS_ERR(filp))
    {
        err = PTR_ERR(filp);
        CamOsPrintf("%s %d, Open File Fail %s err:%d\n", __FUNCTION__, 311, path, err);
        return NULL;
    }
    return filp;
}

long unsigned int DrvDivpFsGetSize(struct file *fp)
{
    loff_t curpos, size;

    if (IS_ERR(fp))
    {
        CamOsPrintf("[%s - %d] NULL PTR_ERR_fp=%ld\n", __FUNCTION__, 324, PTR_ERR(fp));
        return 0;
    }
    curpos = vfs_llseek(fp, 0, SEEK_CUR);
    if (curpos != (long)curpos)
        return 0;
    size = vfs_llseek(fp, 0, SEEK_END);
    vfs_llseek(fp, curpos, SEEK_SET);
    if (size != (long)size)
        return 0;
    return size - curpos;
}

int DrvDivpFsReadFile(struct file *fp, char *buf, int readlen)
{
    mm_segment_t oldfs;
    loff_t pos = 0;
    int ret;

    oldfs = get_fs();
    set_fs(KERNEL_DS);
    ret = vfs_read(fp, buf, readlen, &pos);
    set_fs(oldfs);
    return ret;
}

int DrvDivpFsCloseFile(struct file *fp)
{
    filp_close(fp,0);
    return 0;
}

int DrvDivpOsStrToL(char *str, u16 u16Base, u32 *pValue)
{
    *pValue = CamOsStrtol(str, NULL, u16Base);
    return 1;
}

int _DrvDivpOsSplit(char **arr, char *str, char *del, int max)
{
    char *cur = str;
    char *token;
    int cnt = 0;

    token = strsep(&cur, del);
    while (token && cnt < max)
    {
        arr[cnt] = token;
        cnt++;
        token = strsep(&cur, del);
    }
    return cnt;
}

void DrvDivpOsSplitString(char *str, DrvDivpOsStringConfig_t *pstStrCfg, int max)
{
    char del[] = " ";
    int len;

    pstStrCfg->argc = _DrvDivpOsSplit(pstStrCfg->argv, str, del, max);
    len = strlen(pstStrCfg->argv[pstStrCfg->argc - 1]);
    if (len > 0 && pstStrCfg->argv[pstStrCfg->argc - 1][len - 1] == '\n')
        pstStrCfg->argv[pstStrCfg->argc - 1][len - 1] = '\0';
}

static void _DivpLoadHvspFilter(char *pName)
{
    char *pBuf;
    struct file *pReadFile;
    int FileSize, ReadLen = 0;
    int i;
    u32 u32Value;
    DrvDivpOsStringConfig_t stSramStr;

    pReadFile = DrvDivpFsOpenFile(pName, O_RDONLY, 0);
    if (!pReadFile)
    {
        CamOsPrintf("[%s]Open File Fail %s !! \n", __FUNCTION__, pName);
        return;
    }

    FileSize = min_t(long unsigned int, DrvDivpFsGetSize(pReadFile), DIVP_HVSP_FILE_MAX);
    stSramStr.argv = CamOsMemAlloc(sizeof(char *) * DIVP_HVSP_SRAM_NUM);
    pBuf = CamOsMemAlloc(FileSize + 1);
    if (stSramStr.argv && pBuf)
        ReadLen = DrvDivpFsReadFile(pReadFile, pBuf, FileSize);
    DrvDivpFsCloseFile(pReadFile);

    if (ReadLen > 0)
    {
        pBuf[ReadLen] = '\0';
        DrvDivpOsSplitString(pBuf, &stSramStr, DIVP_HVSP_SRAM_NUM);
        CamOsPrintf("\0017[%s - %d] Cnt=%d\n", __FUNCTION__, 451, stSramStr.argc);
        for (i = 0; i < stSramStr.argc; i++)
        {
            if (!*stSramStr.argv[i])
            {
                CamOsPrintf("NULL Point, %d\n", i);
            }
            else
            {
                DrvDivpOsStrToL(stSramStr.argv[i], 16, &u32Value);
                CamOsPrintf("\0017[%s - %d] Argv_%d=%s\n", __FUNCTION__, 461, i, stSramStr.argv[i]);
                MST_SRAM2_Main_DIP[i] = u32Value;
                CamOsPrintf("\0017[%s - %d] SRAM2=0x%x\n", __FUNCTION__, 464, MST_SRAM2_Main_DIP[i]);
            }
        }
    }
    else
    {
        CamOsPrintf("[%s]Read File Fail %s !! \n", __FUNCTION__, pName);
    }
    if (pBuf)
        CamOsMemRelease(pBuf);
    if (stSramStr.argv)
        CamOsMemRelease(stSramStr.argv);
}

static ssize_t DivpDumpHvspProcWrite(struct file *file, const char *buffer, size_t count, loff_t *pos)
{
    char *apArg[DIVP_HVSP_ARG_NUM];
    DrvDivpOsStringConfig_t stStr;
    u32 u32Exec;
    int wait;

    if (!pvHvspFilter)
    {
        CamOsPrintf("[%s]Error!pvHvspFilter is NULL\n", __FUNCTION__);
        return count;
    }
    if (count >= DIVP_HVSP_NAME_SIZE)
    {
        CamOsPrintf("[%s]More than %d characters\n", __FUNCTION__, DIVP_HVSP_NAME_SIZE - 1);
        return count;
    }
    if (copy_from_user(pvHvspFilter, buffer, count))
    {
        pvHvspFilter[0] = '\0';
        return count;
    }
    pvHvspFilter[count] = '\0';

    stStr.argv = apArg;
    DrvDivpOsSplitString(pvHvspFilter, &stStr, DIVP_HVSP_ARG_NUM);
    if (stStr.argc < 2)
    {
        CamOsPrintf("echo [file] [exec]\n");
        return count;
    }
    CamOsPrintf("File: %s\n", stStr.argv[0]);
    DrvDivpOsStrToL(stStr.argv[1], 10, &u32Exec);
    CamOsPrintf("exec: %d\n", u32Exec);
    _DivpLoadHvspFilter(stStr.argv[0]);
    if (u32Exec)
    {
        if (g_stDipRes[0].pstCmdQInfo)
        {
            HAL_XC_HvspSramDump(g_stDipRes[0].pstCmdQInfo, E_HAL_DIPHVSP_SRAM_DUMP_HVSP, 0, E_HAL_DIPHVSP_SRAM_COLOR_LUMA);
        }
        else
        {
            for (wait = 0; !HAL_XC_DIP_GetHWIdleStatus(); wait++)
            {
                if (wait == DIVP_HVSP_IDLE_WAIT)
                {
                    CamOsPrintf("[%s]DIP is not idle\n", __FUNCTION__);
                    return count;
                }
                CamOsMsSleep(10);
            }
            g_stDipRes[0].bUpdateHvsp = 1;
            HAL_XC_HvspSramDump(NULL, E_HAL_DIPHVSP_SRAM_DUMP_HVSP, 0, E_HAL_DIPHVSP_SRAM_COLOR_LUMA);
            g_stDipRes[0].bUpdateHvsp = 0;
        }
    }
    return count;
}

static const struct file_operations DivpDumpHvspProcOps = {
    .open = DivpDumpHvspProcOpen,
    .read = seq_read,
    .write = DivpDumpHvspProcWrite,
    .llseek = seq_lseek,
    .release = single_release,
};

void DivpProcInit(void)
{
    if (gInitDivpProc)
        return;

    CamOsPrintf("%s %d\n", __FUNCTION__, 514);
    gInitDivpProc = 1;
    if (!pvHvspFilter)
        pvHvspFilter = CamOsMemAlloc(DIVP_HVSP_NAME_SIZE);

    gpRootDivpDir = proc_mkdir("divp", NULL);
    if (!gpRootDivpDir)
    {
        CamOsPrintf("[DIVP] Can not create proc\n");
        goto out_release;
    }
    if (!proc_create("dbglvl", 0444, gpRootDivpDir, &DivpDbglvlProcOps))
        goto out;
    if (!proc_create("dev_info", 0444, gpRootDivpDir, &DivpDevInfoProcOps))
        goto out;
    if (!proc_create("chan_info", 0444, gpRootDivpDir, &DivpShowChanInfoProcOps))
        goto out;
    if (!proc_create("finalcmd", 0444, gpRootDivpDir, &DivpDumpFinalCmdProcOps))
        goto out;
    if (!proc_create("hvsp", 0444, gpRootDivpDir, &DivpDumpHvspProcOps))
        goto out;
    return;

out:
    CamOsPrintf("[DIVP] Can not create proc\n");
    remove_proc_subtree("divp", NULL);
out_release:
    if (pvHvspFilter)
    {
        CamOsMemRelease(pvHvspFilter);
        pvHvspFilter = NULL;
    }
    gInitDivpProc = 0;
}

void DivpProcDeInit(void)
{
    if (!gInitDivpProc)
        return;

    if (pvHvspFilter)
    {
        CamOsMemRelease(pvHvspFilter);
        pvHvspFilter = NULL;
    }
    CamOsPrintf("%s %d\n", __FUNCTION__, 565);
    gInitDivpProc = 0;
    remove_proc_entry("hvsp", gpRootDivpDir);
    remove_proc_entry("dbglvl", gpRootDivpDir);
    remove_proc_entry("dev_info", gpRootDivpDir);
    remove_proc_entry("chan_info", gpRootDivpDir);
    remove_proc_entry("finalcmd", gpRootDivpDir);
    remove_proc_entry("divp", NULL);
}

