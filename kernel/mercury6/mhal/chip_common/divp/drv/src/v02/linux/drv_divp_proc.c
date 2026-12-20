#include "../../../../../../include/common/mhal_common.h"
#include "../../../inc/v02/linux/divp_dbg.h"
#include "../../../../../../include/common/mhal_cmdq.h"
#include "../../../pub/mhal_divp_datatype.h"
#include "../../../inc/v02/drv_divp.h"
#include "../../../../hal/common/v02/hal_divp_common.h"
#include "cam_os_wrapper.h"
#include <linux/module.h>
#include <linux/kernel.h>
#include <linux/string.h>
#include <linux/fs.h>
#include <linux/proc_fs.h>
#include <linux/seq_file.h>
#include <linux/uaccess.h>

#ifndef TRUE
#define TRUE 1
#endif
#ifndef FALSE
#define FALSE 0
#endif

#define DIVP_MAX_CHN_NUM 34

#define DIVP_ERR(fmt, args...) CamOsPrintf("\033[1;31m" fmt "\033[0m", ##args)

#define DIVP_PROC_LINE "--------------------------------------------------------------------------------\n"

#define DIVP_PROC_FMT_STR(fmt)                                  \
    ((fmt) == E_HAL_DIVP_FMT_YUV422_YUYV    ? "YUYV"      :    \
     (fmt) == E_HAL_DIVP_FMT_YUV422_YVYU    ? "YVYU"      :    \
     (fmt) == E_HAL_DIVP_FMT_YUV422_UYVY    ? "UYVY"      :    \
     (fmt) == E_HAL_DIVP_FMT_YUV422_VYUY    ? "VYUY"      :    \
     (fmt) == E_HAL_DIVP_FMT_RGB565         ? "RGB565"    :    \
     (fmt) == E_HAL_DIVP_FMT_ARGB8888       ? "ARGB8888"  :    \
     (fmt) == E_HAL_DIVP_FMT_ABGR8888       ? "ABGR8888"  :    \
     (fmt) == E_HAL_DIVP_FMT_YUV420_SP      ? "YUV420SP"  :    \
     (fmt) == E_HAL_DIVP_FMT_YUV420_SP_VU   ? "YVU420SP"  :    \
     (fmt) == E_HAL_DIVP_FMT_YUV422_SP      ? "YUV422SP"  :    \
     (fmt) == E_HAL_DIVP_FMT_YUV422_SP_VU   ? "YVU422SP"  :    \
     (fmt) == E_HAL_DIVP_FMT_YUV422_PLN     ? "YUV422PLN" :    \
     (fmt) == E_HAL_DIVP_FMT_YUV420_PLN     ? "YUV420PLN" :    \
     (fmt) == E_HAL_DIVP_FMT_YUV420_TILE    ? "TILE"      : "UNKNOWN")

extern HAL_DIVP_InstInfo_t gstHalDivpInst[DIVP_MAX_CHN_NUM];
extern DRV_DIVP_DevInfo_t gstDivpRes[1];
extern MS_BOOL gDivpForceDipr;
extern MS_U32 gDdaOutW;
extern MS_U32 gDdaOutH;
extern MS_BOOL gbClkRateEn;

static int _DRV_DIVP_PROC_DbglvlShow(struct seq_file *m, void *v);
static int _DRV_DIVP_PROC_DbglvlOpen(struct inode *inode, struct file *file);
static ssize_t _DRV_DIVP_PROC_DbglvlWrite(struct file *file, const char *buffer, size_t count, loff_t *pos);
static int _DRV_DIVP_PROC_InfoShow(struct seq_file *m, void *v);
static int _DRV_DIVP_PROC_InfoOpen(struct inode *inode, struct file *file);
static int _DRV_DIVP_PROC_ForceDiprShow(struct seq_file *m, void *v);
static int _DRV_DIVP_PROC_ForceDiprOpen(struct inode *inode, struct file *file);
static ssize_t _DRV_DIVP_PROC_ForceDiprWrite(struct file *file, const char *buffer, size_t count, loff_t *pos);
static int _DRV_DIVP_PROC_DdaOutSizeShow(struct seq_file *m, void *v);
static int _DRV_DIVP_PROC_DdaOutSizeOpen(struct inode *inode, struct file *file);
static ssize_t _DRV_DIVP_PROC_DdaOutSizeWrite(struct file *file, const char *buffer, size_t count, loff_t *pos);
static int _DRV_DIVP_PROC_ClkRateEnShow(struct seq_file *m, void *v);
static int _DRV_DIVP_PROC_ClkRateEnOpen(struct inode *inode, struct file *file);
static ssize_t _DRV_DIVP_PROC_ClkRateEnWrite(struct file *file, const char *buffer, size_t count, loff_t *pos);
void DRV_DIVP_PROC_Init(void);
void DRV_DIVP_PROC_DeInit(void);

static MS_BOOL _gbInit;
static struct proc_dir_entry *_gpRootDir;

static int _DRV_DIVP_PROC_DbglvlShow(struct seq_file *m, void *v)
{
    seq_printf(m, "0: disbale, 1: message 1, 2: register, 7: all\n");
    seq_printf(m, "dbglvl = 0x%04x\n", gDivpDbgLvl);
    return 0;
}

static int _DRV_DIVP_PROC_DbglvlOpen(struct inode *inode, struct file *file)
{
    return single_open(file, _DRV_DIVP_PROC_DbglvlShow, NULL);
}

static ssize_t _DRV_DIVP_PROC_DbglvlWrite(struct file *file, const char *buffer, size_t count, loff_t *pos)
{
    char buf[] = "0x0000\n";
    size_t len = min(sizeof(buf) - 1, count);
    unsigned long val;

    if (copy_from_user(buf, buffer, len))
        return count;

    buf[len] = 0;
    if (sscanf(buf, "%li", &val) != 1)
        DIVP_ERR("[%s] %s is not in hex or decimal form.\n", __FUNCTION__, buf);
    else
        gDivpDbgLvl = val;

    return strnlen(buf, len);
}

static const struct file_operations _DRV_DIVP_PROC_DbglvlOps = {
    .owner = THIS_MODULE,
    .open = _DRV_DIVP_PROC_DbglvlOpen,
    .read = seq_read,
    .write = _DRV_DIVP_PROC_DbglvlWrite,
    .llseek = seq_lseek,
    .release = single_release,
};

static int _DRV_DIVP_PROC_InfoShow(struct seq_file *m, void *v)
{
    HAL_DIVP_InstInfo_t *pstI;
    int chnId;
    const char *line1Hdr = "%-7s%-6s%-5s%-6s%-6s%-8s%-9s%-7s%-5s%-9s\n";
    const char *line1Val = "%-7s%-6d%-5s%-6d%-6d%-8d%-9d%-7d%-5d%-9d\n";
    const char *line2Hdr = "%-7s%-6s%-6s%-7s%-7s%-11s%-9s%-9s%-9s\n";
    const char *line2Val = "%-7s%-6d%-6d%-7d%-7d%-11s%08x %08x %08x\n";
    const char *line3Hdr = "%-7s%-6s%-7s%-6s%-6s%-6s%-6s\n";
    const char *line3Val = "%-7s%-6d%-7d%-6d%-6d%-6d%-6d\n";
    const char *line4Hdr = "%-7s%-6s%-3s%-9s%-3s%-9s%-5s%-5s%-5s%-5s\n";
    const char *line4Val = "%-7s%-6d%-3d%08llx %-3d%08llx %-5d%-5d%-5d%-5d\n";
    const char *line5Hdr = "%-7s%-6s%-9s%-7s%-6s%-6s%-6s%-6s\n";
    const char *line5Val = "%-7s%-6d%08llx %-7d%-6d%-6d%-6d%-6d\n";

    seq_printf(m, DIVP_PROC_LINE);
    seq_printf(m, "%-7s%-11s%-5s%-11s%-12s\n", "", "FinalChnId", "Init", "UpdateHvsp", "ClearIsrCnt");
    seq_printf(m, "%-7s%-11d%-5d%-11d%-12d\n", "", gstDivpRes[0].u8FinalChnId, gstDivpRes[0].bInit,
               gstDivpRes[0].bUpdateHvsp, gstDivpRes[0].u16ClearIsrCnt);

    seq_printf(m, DIVP_PROC_LINE);
    seq_printf(m, line1Hdr, "", "ChnId", "Cmdq", "IrqEn", "RotEn", "RotType", "InputSrc", "Mirror", "Flip", "FrameCnt");
    for (chnId = 0; chnId < DIVP_MAX_CHN_NUM; chnId++)
    {
        pstI = &gstHalDivpInst[chnId];
        if (pstI->bActive)
        {
            seq_printf(m, line1Val, "", chnId, pstI->pstCmdq ? "Y" : "N", pstI->bIrqEn, pstI->stRot.bEn,
                       pstI->stRot.eType, pstI->eInputSrc, pstI->stMir.bH, pstI->stMir.bV, pstI->u16FrameCnt);
        }
    }

    seq_printf(m, DIVP_PROC_LINE);
    seq_printf(m, line2Hdr, "", "ChnId", "Width", "Height", "Stride", "Format", "YAddr", "UAddr", "VAddr");
    for (chnId = 0; chnId < DIVP_MAX_CHN_NUM; chnId++)
    {
        pstI = &gstHalDivpInst[chnId];
        if (pstI->bActive)
        {
            seq_printf(m, line2Val, "Input", chnId, pstI->stDiprInfo.u16Width, pstI->stDiprInfo.u16Height,
                       pstI->stDiprInfo.u16Pitch, DIVP_PROC_FMT_STR(pstI->stDiprInfo.eFmt),
                       pstI->stDiprInfo.u32YAddr, pstI->stDiprInfo.u32UAddr, pstI->stDiprInfo.u32VAddr);
            seq_printf(m, line2Val, "Output", chnId, pstI->stDipwInfo.u16Width, pstI->stDipwInfo.u16Height,
                       pstI->stDipwInfo.u16Pitch, DIVP_PROC_FMT_STR(pstI->stDipwInfo.eFmt),
                       pstI->stDipwInfo.u32YAddr, pstI->stDipwInfo.u32UAddr, pstI->stDipwInfo.u32VAddr);
        }
    }

    seq_printf(m, DIVP_PROC_LINE);
    seq_printf(m, line3Hdr, "", "ChnId", "CropEn", "CropX", "CropY", "CropW", "CropH");
    for (chnId = 0; chnId < DIVP_MAX_CHN_NUM; chnId++)
    {
        pstI = &gstHalDivpInst[chnId];
        if (pstI->bActive)
        {
            seq_printf(m, line3Val, "", chnId, pstI->stCrop.bEn, pstI->stCrop.u16X, pstI->stCrop.u16Y,
                       pstI->stCrop.u16Width, pstI->stCrop.u16Height);
        }
    }

    seq_printf(m, DIVP_PROC_LINE);
    seq_printf(m, line4Hdr, "", "ChnId", "bH", "HRatio", "bV", "VRatio", "InW", "InH", "OutW", "OutH");
    for (chnId = 0; chnId < DIVP_MAX_CHN_NUM; chnId++)
    {
        pstI = &gstHalDivpInst[chnId];
        if (pstI->bActive)
        {
            seq_printf(m, line4Val, "DDA", chnId, pstI->stDda.bH, pstI->stDda.u64HRatio, pstI->stDda.bV,
                       pstI->stDda.u64VRatio, pstI->stDda.u16InWidth, pstI->stDda.u16InHeight,
                       pstI->stDda.u16OutWidth, pstI->stDda.u16OutHeight);
            seq_printf(m, line4Val, "HVSP", chnId, pstI->stHvsp.bH, pstI->stHvsp.u64HRatio, pstI->stHvsp.bV,
                       pstI->stHvsp.u64VRatio, pstI->stHvsp.u16InWidth, pstI->stHvsp.u16InHeight,
                       pstI->stHvsp.u16OutWidth, pstI->stHvsp.u16OutHeight);
        }
    }

    seq_printf(m, DIVP_PROC_LINE);
    seq_printf(m, line5Hdr, "", "ChnId", "RatioThd", "LbMode", "YHoMd", "CHoMd", "YVeMd", "CVeMd");
    for (chnId = 0; chnId < DIVP_MAX_CHN_NUM; chnId++)
    {
        pstI = &gstHalDivpInst[chnId];
        if (pstI->bActive)
        {
            seq_printf(m, line5Val, "", chnId, pstI->stHvsp.u64RatioThd, pstI->stHvsp.bLbMd, pstI->stHvsp.eYHoMd,
                       pstI->stHvsp.eCHoMd, pstI->stHvsp.eYVeMd, pstI->stHvsp.eCVeMd);
        }
    }

    seq_printf(m, DIVP_PROC_LINE);

    return 0;
}

static int _DRV_DIVP_PROC_InfoOpen(struct inode *inode, struct file *file)
{
    return single_open(file, _DRV_DIVP_PROC_InfoShow, NULL);
}

static const struct file_operations _DRV_DIVP_PROC_InfoOps = {
    .owner = THIS_MODULE,
    .open = _DRV_DIVP_PROC_InfoOpen,
    .read = seq_read,
    .llseek = seq_lseek,
    .release = single_release,
};

static int _DRV_DIVP_PROC_ForceDiprShow(struct seq_file *m, void *v)
{
    seq_printf(m, "0: normal, 1: Force Dipr\n");
    seq_printf(m, "forceDipr = 0x%04x\n", gDivpForceDipr);
    return 0;
}

static int _DRV_DIVP_PROC_ForceDiprOpen(struct inode *inode, struct file *file)
{
    return single_open(file, _DRV_DIVP_PROC_ForceDiprShow, NULL);
}

static ssize_t _DRV_DIVP_PROC_ForceDiprWrite(struct file *file, const char *buffer, size_t count, loff_t *pos)
{
    char buf[] = "0x0000\n";
    size_t len = min(sizeof(buf) - 1, count);
    unsigned long val;

    if (copy_from_user(buf, buffer, len))
        return count;

    buf[len] = 0;
    if (sscanf(buf, "%li", &val) != 1)
        DIVP_ERR("[%s] %s is not in hex or decimal form.\n", __FUNCTION__, buf);
    else
        gDivpForceDipr = val;

    if (gDivpForceDipr)
        HAL_DIVP_ForceDipr();

    return strnlen(buf, len);
}

static const struct file_operations _DRV_DIVP_PROC_ForceDiprOps = {
    .owner = THIS_MODULE,
    .open = _DRV_DIVP_PROC_ForceDiprOpen,
    .read = seq_read,
    .write = _DRV_DIVP_PROC_ForceDiprWrite,
    .llseek = seq_lseek,
    .release = single_release,
};

static int _DRV_DIVP_PROC_DdaOutSizeShow(struct seq_file *m, void *v)
{
    seq_printf(m, "Set DDA output size (default=0)\n");
    seq_printf(m, "echo [width] [height]\n");
    seq_printf(m, "Current: %d x %d\n", gDdaOutW, gDdaOutH);
    return 0;
}

static int _DRV_DIVP_PROC_DdaOutSizeOpen(struct inode *inode, struct file *file)
{
    return single_open(file, _DRV_DIVP_PROC_DdaOutSizeShow, NULL);
}

static ssize_t _DRV_DIVP_PROC_DdaOutSizeWrite(struct file *file, const char *buffer, size_t count, loff_t *pos)
{
    char buf[] = "0x0000 0x0000\n";
    size_t len = min(sizeof(buf) - 1, count);
    unsigned long val1, val2;

    if (copy_from_user(buf, buffer, len))
        return count;

    buf[len] = 0;
    if (sscanf(buf, "%li %li", &val1, &val2) != 2)
    {
        DIVP_ERR("[%s] %s is not in hex or decimal form.\n", __FUNCTION__, buf);
    }
    else
    {
        gDdaOutW = val1;
        gDdaOutH = val2;
    }

    return strnlen(buf, len);
}

static const struct file_operations _DRV_DIVP_PROC_DdaOutSizeOps = {
    .owner = THIS_MODULE,
    .open = _DRV_DIVP_PROC_DdaOutSizeOpen,
    .read = seq_read,
    .write = _DRV_DIVP_PROC_DdaOutSizeWrite,
    .llseek = seq_lseek,
    .release = single_release,
};

static int _DRV_DIVP_PROC_ClkRateEnShow(struct seq_file *m, void *v)
{
    seq_printf(m, "0: disable, 1: enable\n");
    seq_printf(m, "gbClkRateEn = 0x%04x\n", gbClkRateEn);
    return 0;
}

static int _DRV_DIVP_PROC_ClkRateEnOpen(struct inode *inode, struct file *file)
{
    return single_open(file, _DRV_DIVP_PROC_ClkRateEnShow, NULL);
}

static ssize_t _DRV_DIVP_PROC_ClkRateEnWrite(struct file *file, const char *buffer, size_t count, loff_t *pos)
{
    char buf[] = "0x0000\n";
    size_t len = min(sizeof(buf) - 1, count);
    unsigned long val;

    if (copy_from_user(buf, buffer, len))
        return count;

    buf[len] = 0;
    if (sscanf(buf, "%li", &val) != 1)
        DIVP_ERR("[%s] %s is not in hex or decimal form.\n", __FUNCTION__, buf);
    else
        gbClkRateEn = val;

    return strnlen(buf, len);
}

static const struct file_operations _DRV_DIVP_PROC_ClkRateEnOps = {
    .owner = THIS_MODULE,
    .open = _DRV_DIVP_PROC_ClkRateEnOpen,
    .read = seq_read,
    .write = _DRV_DIVP_PROC_ClkRateEnWrite,
    .llseek = seq_lseek,
    .release = single_release,
};

void DRV_DIVP_PROC_Init(void)
{
    struct proc_dir_entry *pde;

    if (_gbInit)
        return;

    CamOsPrintf("[%s]\n", __FUNCTION__);
    _gpRootDir = proc_mkdir("divp", NULL);
    if (_gpRootDir == NULL)
    {
        DIVP_ERR("[%s] _gpRootDir == NULL\n", __FUNCTION__);
        return;
    }

    pde = proc_create("dbglvl", S_IRUGO, _gpRootDir, &_DRV_DIVP_PROC_DbglvlOps);
    if (pde == NULL)
        return;

    pde = proc_create("info", S_IRUGO, _gpRootDir, &_DRV_DIVP_PROC_InfoOps);
    if (pde == NULL)
        goto ERR_INFO;

    pde = proc_create("forceDipr", S_IRUGO, _gpRootDir, &_DRV_DIVP_PROC_ForceDiprOps);
    if (pde == NULL)
        goto ERR_FORCEDIPR;

    pde = proc_create("ddaOutSize", S_IRUGO, _gpRootDir, &_DRV_DIVP_PROC_DdaOutSizeOps);
    if (pde == NULL)
        goto ERR_DDAOUTSIZE;

    pde = proc_create("clkRateEn", S_IRUGO, _gpRootDir, &_DRV_DIVP_PROC_ClkRateEnOps);
    if (pde == NULL)
        goto ERR_CLKRATEEN;

    _gbInit = TRUE;
    return;

ERR_CLKRATEEN:
    remove_proc_entry("ddaOutSize", _gpRootDir);
ERR_DDAOUTSIZE:
    remove_proc_entry("forceDipr", _gpRootDir);
ERR_FORCEDIPR:
    remove_proc_entry("info", _gpRootDir);
ERR_INFO:
    remove_proc_entry("dbglvl", _gpRootDir);
}

void DRV_DIVP_PROC_DeInit(void)
{
    if (_gbInit)
    {
        CamOsPrintf("[%s]\n", __FUNCTION__);
        remove_proc_entry("clkRateEn", _gpRootDir);
        remove_proc_entry("ddaOutSize", _gpRootDir);
        remove_proc_entry("forceDipr", _gpRootDir);
        remove_proc_entry("info", _gpRootDir);
        remove_proc_entry("dbglvl", _gpRootDir);
        remove_proc_entry("divp", NULL);
        _gbInit = FALSE;
    }
}
