#include <linux/module.h>
#include <linux/device.h>
#include <linux/proc_fs.h>
#include <linux/seq_file.h>
#include <linux/uaccess.h>
#include "../../../../../include/common/mhal_common.h"
#include "cam_os_wrapper.h"
#include "../../inc/linux/rgn_debug.h"
#include "../../../hal/common/hal_rgn_if.h"
#include "../../../hal/common/hal_gop_if.h"
#include "../../inc/drv_gop.h"
#include "../../../hal/mercury6/inc/hal_osd.h"
#include "../../inc/drv_osd.h"
#include "../../../hal/mercury6/inc/hal_cover.h"
#include "../../inc/drv_cover.h"
#include "../../inc/rgn_sysfs_st.h"
#include "../../pub/mhal_rgn_datatype.h"
#include "../../pub/mhal_rgn.h"

struct proc_dir_entry *gpRgnProcDir;

#define DrvRgnScnprintf(buf, size, _fmt, _args...) seq_printf(buf, _fmt, ## _args)
#define RGN_PROC_ARGV_NUM 256
#define RGN_GOP_NUM 10
#define RGN_GOP_GWIN_NUM 8

#define PARSING_RGN_PORT(x)     (x == E_DRV_OSD_PORT0     ? "Port0" : \
                                 x == E_DRV_OSD_PORT1     ? "Port1" : \
                                 x == E_DRV_OSD_PORT2     ? "Port2" : \
                                 x == E_DRV_OSD_PORT3     ? "Port3" : \
                                 x == E_DRV_OSD_PORT4     ? "Port4" : \
                                 x == E_DRV_OSD_PORT5     ? "Port5" : \
                                 x == E_DRV_OSD_DIP       ? "DIP" : \
                                 x == E_DRV_OSD_LDC       ? "LDC" : \
                                 x == E_DRV_OSD_DISP0_CUR ? "CUR0" : \
                                 x == E_DRV_OSD_DISP0_UI  ? "UI0" : \
                                 x == E_DRV_OSD_DISP1_CUR ? "CUR1" : \
                                 x == E_DRV_OSD_DISP1_UI  ? "UI1" : \
                                                            "UNKNOWN")
#define PARSING_RGN_BIND(x)     (x == E_DRV_GOP_UNBIND ? "UNBIND" : (char []){'0' + (x), '\0'})
#define PARSING_RGN_GOPFMT(x)   (x == E_DRV_GOP_GWIN_SRC_FMT_ARGB4444   ? "ARGB4444" : \
                                 x == E_DRV_GOP_GWIN_SRC_FMT_ARGB1555   ? "ARGB1555" : \
                                 x == E_DRV_GOP_GWIN_SRC_FMT_I8_PALETTE ? "I8" : \
                                 x == E_DRV_GOP_GWIN_SRC_I4_PALETTE     ? "I4" : \
                                 x == E_DRV_GOP_GWIN_SRC_I2_PALETTE     ? "I2" : \
                                 x == E_DRV_GOP_GWIN_SRC_FMT_ARGB8888   ? "ARGB8888" : \
                                 x == E_DRV_GOP_GWIN_SRC_FMT_RGB565     ? "RGB565" : \
                                 x == E_DRV_GOP_GWIN_SRC_FMT_UV8Y8      ? "UV8Y8" : \
                                                                          "UNKNOWN")

unsigned char _DrvOsdTransId(DrvOsdId_e eOsdId, HalOsdIdType_e *pHalId);

typedef struct
{
    s32 argc;
    u8 *argv[RGN_PROC_ARGV_NUM];
} RgnPorcStrConfig_t;

inline s32 _RgnProcSplit(u8 **arr, u8 *str, u8 *del)
{
    char *cur = (char *)str;
    char *token = NULL;
    int cnt = 0;

    token = strsep(&cur, (const char *)del);
    while (token)
    {
        if (cnt == RGN_PROC_ARGV_NUM)
        {
            DRVRGNERR("%s %d, Out of Size\n", __FUNCTION__, 88);
            break;
        }

        arr[cnt] = (u8 *)token;
        token = strsep(&cur, (const char *)del);
        cnt++;
    }

    return cnt;
}

void _RgnProcParsingCommand(char *str, RgnPorcStrConfig_t *pstStrCfg)
{
    char del[] = " ";
    int len;

    pstStrCfg->argc = _RgnProcSplit(pstStrCfg->argv, (u8 *)str, (u8 *)del);
    len = strlen((char *)pstStrCfg->argv[pstStrCfg->argc - 1]);
    pstStrCfg->argv[pstStrCfg->argc - 1][len - 1] = '\0';
}

inline DrvGopIdType_e RgnGopTransId(DrvOsdId_e eOsdId)
{
    DrvGopIdType_e DrvId;

    DrvId = geGopIdFromOsd[eOsdId];
    return DrvId;
}

DrvOsdId_e RgnOsdTransId(DrvGopIdType_e eGopId)
{
    DrvOsdId_e DrvId;
    DrvGopIdType_e DrvGopId;

    for (DrvId = E_DRV_OSD_PORT0; DrvId < E_DRV_OSD_ID_MAX; DrvId++)
    {
        DrvGopId = geGopIdFromOsd[DrvId];
        if (eGopId == DrvGopId)
        {
            break;
        }
    }

    return DrvId;
}

inline void _RgnPorcGopCsc(RgnPorcStrConfig_t *pStrCfg)
{
    int ret;
    long GopId;
    long Coef;
    MS_U16 au16Coef[10];
    u8 i;
    MHAL_RGN_GopCscConfig_t tCscCfg;
    MHAL_RGN_GopCscType_e eCscType;

    if (pStrCfg->argc == 13)
    {
        ret = kstrtol((const char *)pStrCfg->argv[1], 10, &GopId);

        if (!strcmp((const char *)pStrCfg->argv[2], "r2y"))
        {
            eCscType = E_MHAL_GOP_CSC_R2Y;
        }
        else if (!strcmp((const char *)pStrCfg->argv[2], "y2r"))
        {
            eCscType = E_MHAL_GOP_CSC_Y2R;
        }
        else
        {
            eCscType = E_MHAL_GOP_CSC_OFF;
        }

        for (i = 0; i < 10; i++)
        {
            ret = kstrtol((const char *)pStrCfg->argv[3 + i], 16, &Coef);
            au16Coef[i] = Coef;
        }
    }
    else
    {
        DRVRGNERR("csc [GopId] [Type] [Coef]");
        return;
    }

    tCscCfg.eType = eCscType;
    tCscCfg.u8CoefNum = 10;
    tCscCfg.pu16Coef = au16Coef;
    MHAL_RGN_GopSetCscConfig((MHAL_RGN_GopType_e)GopId, &tCscCfg);
}

void RgnProcGopStore(RgnPorcStrConfig_t *pStrCfg)
{
    if (!strcmp((const char *)pStrCfg->argv[0], "csc"))
    {
        _RgnPorcGopCsc(pStrCfg);
    }
}

int RgnDebugDbglvShow(struct seq_file *buf, void *v)
{
    struct seq_file *str = buf;
    void *end = (void *)buf + PAGE_SIZE;

    DrvRgnScnprintf(str, end - str, "=====================RGN Info=====================\n");
    DrvRgnScnprintf(str, end - str, "dbglv=%hhx\n", gbrgndbglv);
    DrvRgnScnprintf(str, end - str, "=====================RGN Info=====================\n");
    end = end;
    return (str - buf);
}

int RgnDebugCoverShow(struct seq_file *buf, void *v)
{
    struct seq_file *str = buf;
    void *end = (void *)buf + PAGE_SIZE;
    u32 i, j;

    DrvRgnScnprintf(str, end - str, "=====================RGN Info=====================\n");
    for (i = 0; i < E_DRV_COVER_ID_NUM; i++)
    {
        DrvRgnScnprintf(str, end - str, "----------------------COVER_%s----------------------\n", PARSING_RGN_PORT(i));
        DrvRgnScnprintf(str, end - str, "%-8s%-6s%-6s%-6s%-6s%-6s%-6s%-6s\n",
                        "BwinId", "X", "Y", "W", "H", "R", "G", "B");
        for (j = 0; j < E_DRV_COVER_WIN_ID_NUM; j++)
        {
            if (_tCoverLocSettings[i].tCoverWinsSet[j].bBwinEn)
            {
                DrvRgnScnprintf(str, end - str, "%-8d%-6d%-6d%-6d%-6d0x%-4x0x%-4x0x%-4x\n", j,
                                _tCoverLocSettings[i].tCoverWinsSet[j].tWinSet.u16X,
                                _tCoverLocSettings[i].tCoverWinsSet[j].tWinSet.u16Y,
                                _tCoverLocSettings[i].tCoverWinsSet[j].tWinSet.u16Width,
                                _tCoverLocSettings[i].tCoverWinsSet[j].tWinSet.u16Height,
                                _tCoverLocSettings[i].tCoverWinsSet[j].tWinColorSet.u8R,
                                _tCoverLocSettings[i].tCoverWinsSet[j].tWinColorSet.u8G,
                                _tCoverLocSettings[i].tCoverWinsSet[j].tWinColorSet.u8B);
            }
        }
    }
    DrvRgnScnprintf(str, end - str, "=====================RGN Info=====================\n");
    end = end;
    return (str - buf);
}

int RgnDebugOsdShow(struct seq_file *buf, void *v)
{
    struct seq_file *str = buf;
    void *end = (void *)buf + PAGE_SIZE;
    u32 u32DrvOsdId, u32HalOsdId;

    DrvRgnScnprintf(str, end - str, "=====================RGN Info=====================\n");
    DrvRgnScnprintf(str, end - str, "%-7s%-4s%-7s%-8s\n", "OSDId", "En", "bUsed", "BindId");
    for (u32DrvOsdId = 0; u32DrvOsdId < E_DRV_OSD_ID_MAX; u32DrvOsdId++)
    {
        if (_DrvOsdTransId((DrvOsdId_e)u32DrvOsdId, (HalOsdIdType_e *)&u32HalOsdId))
        {
            DrvRgnScnprintf(str, end - str, "%-7s%-4d%-7d%-8s\n", PARSING_RGN_PORT(u32DrvOsdId),
                            _tOsdpLocSettings[u32HalOsdId].bOsdEn,
                            (geGopOsdFlag & (0x1 << u32DrvOsdId)) ? 1 : 0,
                            PARSING_RGN_BIND(RgnGopTransId((DrvOsdId_e)u32DrvOsdId)));
        }
    }
    DrvRgnScnprintf(str, end - str, "=====================RGN Info=====================\n");
    end = end;
    return (str - buf);
}

int RgnDebugGopShow(struct seq_file *buf, void *v)
{
    struct seq_file *str = buf;
    void *end = (void *)buf + PAGE_SIZE;
    u32 i, j;

    DrvRgnScnprintf(str, end - str, "=====================RGN Info=====================\n");
    for (i = 0; i < RGN_GOP_NUM; i++)
    {
        DrvRgnScnprintf(str, end - str, "----------------------GOP_%d----------------------\n", i);
        DrvRgnScnprintf(str, end - str, "%-8s%-8s%-6s%-6s%-6s%-6s%-6s%-6s%-6s%-6s%-6s%-6s%-6s\n",
                        "BindID", "CKeyEn", "R", "G", "B", "SrcX", "SrcY", "SrcW", "SrcH", "DstX", "DstY", "DstW", "DstH");
        DrvRgnScnprintf(str, end - str, "%-8s%-8d0x%-4x0x%-4x0x%-4x%-6d%-6d%-6d%-6d%-6d%-6d%-6d%-6d\n",
                        PARSING_RGN_PORT(RgnOsdTransId((DrvGopIdType_e)i)),
                        _tGopLocSettings[i].tGopColorKeySet.bEn,
                        _tGopLocSettings[i].tGopColorKeySet.u8R,
                        _tGopLocSettings[i].tGopColorKeySet.u8G,
                        _tGopLocSettings[i].tGopColorKeySet.u8B,
                        _tGopLocSettings[i].tGopSrcStrWinSet.u16X,
                        _tGopLocSettings[i].tGopSrcStrWinSet.u16Y,
                        _tGopLocSettings[i].tGopSrcStrWinSet.u16Width,
                        _tGopLocSettings[i].tGopSrcStrWinSet.u16Height,
                        _tGopLocSettings[i].tGopDstStrWinSet.u16X,
                        _tGopLocSettings[i].tGopDstStrWinSet.u16Y,
                        _tGopLocSettings[i].tGopDstStrWinSet.u16Width,
                        _tGopLocSettings[i].tGopDstStrWinSet.u16Height);
        DrvRgnScnprintf(str, end - str, "\n%-8s%-9s%-6s%-12s%-6s%-6s%-6s%-6s%-6s%-6s%-6s%-6s%-6s\n",
                        "GwinId", "Fmt", "MemH", "MemAddr", "XOft", "X", "Y", "W", "H", "AType", "CVal", "AVal0", "AVal1");
        for (j = 0; j < RGN_GOP_GWIN_NUM; j++)
        {
            if (_tGopLocSettings[i].tGwinLocSet[j].bGwinEn)
            {
                DrvRgnScnprintf(str, end - str, "%-8d%-9s%-6d0x%-10x%-6d%-6d%-6d%-6d%-6d%-6d0x%-4x0x%-4x0x%-4x\n", j,
                                PARSING_RGN_GOPFMT(_tGopLocSettings[i].tGwinLocSet[j].tGwinGenSet.eSrcFmt),
                                _tGopLocSettings[i].tGwinLocSet[j].u32MemPitch,
                                _tGopLocSettings[i].tGwinLocSet[j].tGwinGenSet.u32BaseAddr,
                                _tGopLocSettings[i].tGwinLocSet[j].tGwinGenSet.u16Base_XOffset,
                                _tGopLocSettings[i].tGwinLocSet[j].tGwinGenSet.tDisplayWin.u16X,
                                _tGopLocSettings[i].tGwinLocSet[j].tGwinGenSet.tDisplayWin.u16Y,
                                _tGopLocSettings[i].tGwinLocSet[j].tGwinGenSet.tDisplayWin.u16Width,
                                _tGopLocSettings[i].tGwinLocSet[j].tGwinGenSet.tDisplayWin.u16Height,
                                _tGopLocSettings[i].tGwinLocSet[j].tGwinAblSet.eAlphaType,
                                *_tGopLocSettings[i].tGwinLocSet[j].p8ConstantAlphaVal,
                                *_tGopLocSettings[i].tGwinLocSet[j].p8Argb1555Alpha0Val,
                                *_tGopLocSettings[i].tGwinLocSet[j].p8Argb1555Alpha1Val);
            }
        }
    }
    DrvRgnScnprintf(str, end - str, "=====================RGN Info=====================\n");
    end = end;
    return (str - buf);
}

static int rgn_gop_show(struct inode *inode, struct file *file)
{
    return single_open(file, RgnDebugGopShow, NULL);
}

static int rgn_osd_show(struct inode *inode, struct file *file)
{
    return single_open(file, RgnDebugOsdShow, NULL);
}

static int rgn_cover_show(struct inode *inode, struct file *file)
{
    return single_open(file, RgnDebugCoverShow, NULL);
}

static int rgn_dbglv_show(struct inode *inode, struct file *file)
{
    return single_open(file, RgnDebugDbglvShow, NULL);
}

static ssize_t rgn_dbglv_store(struct file *file,
                               const char __user *buffer, size_t count, loff_t *pos)
{
    char buf[16];
    size_t len = min(sizeof(buf) - 1, count);

    if (copy_from_user(buf, buffer, len))
    {
        return count;
    }
    gbrgndbglv = CamOsStrtol(buf, NULL, 16);

    return strnlen(buf, len);
}

static ssize_t rgn_gop_store(struct file *file,
                             const char __user *buffer, size_t count, loff_t *pos)
{
    char *buf;
    RgnPorcStrConfig_t tRgnStringCfg;

    buf = CamOsMemAlloc(count);
    if (buf)
    {
        if (!copy_from_user(buf, buffer, count))
        {
            _RgnProcParsingCommand(buf, &tRgnStringCfg);
            RgnProcGopStore(&tRgnStringCfg);
        }
        CamOsMemRelease(buf);
        return count;
    }

    return 0;
}

unsigned char bRgnInit = 0;
static const struct file_operations RgnDbglvlProcOps =
{
    .owner      = THIS_MODULE,
    .open       = rgn_dbglv_show,
    .read       = seq_read,
    .llseek     = seq_lseek,
    .release    = single_release,
    .write      = rgn_dbglv_store,
};
static const struct file_operations RgnGopProcOps =
{
    .owner      = THIS_MODULE,
    .open       = rgn_gop_show,
    .read       = seq_read,
    .llseek     = seq_lseek,
    .release    = single_release,
    .write      = rgn_gop_store,
};
static const struct file_operations RgnOsdProcOps =
{
    .owner      = THIS_MODULE,
    .open       = rgn_osd_show,
    .read       = seq_read,
    .llseek     = seq_lseek,
    .release    = single_release,
};
static const struct file_operations RgnCoverProcOps =
{
    .owner      = THIS_MODULE,
    .open       = rgn_cover_show,
    .read       = seq_read,
    .llseek     = seq_lseek,
    .release    = single_release,
};

void RgnSysfsInit(void)
{
    struct proc_dir_entry *pde;
    u8 u8GopId;

    if (bRgnInit)
    {
        return;
    }

    bRgnInit = 1;
    gbrgndbglv = 0;
    gpRgnProcDir = proc_mkdir("mrgn", NULL);
    if (!gpRgnProcDir)
    {
        CamOsPrintf("[RGN] Can not create proc\n");
        return;
    }

    for (u8GopId = 0; u8GopId < RGN_GOP_NUM; u8GopId++)
    {
        DrvGopInitCscConfig((DrvGopIdType_e)u8GopId);
    }

    pde = proc_create("dbglv", S_IRUGO, gpRgnProcDir, &RgnDbglvlProcOps);
    if (!pde)
    {
        DRVRGNERR("%s %d, Dbglvl proc create fail\n", __FUNCTION__, 412);
        goto out_dbglvl;
    }
    pde = proc_create("gop", S_IRUGO, gpRgnProcDir, &RgnGopProcOps);
    if (!pde)
        goto out_gop;
    pde = proc_create("osd", S_IRUGO, gpRgnProcDir, &RgnOsdProcOps);
    if (!pde)
        goto out_osd;
    pde = proc_create("cover", S_IRUGO, gpRgnProcDir, &RgnCoverProcOps);
    if (!pde)
        goto out_cover;
    return;
out_cover:
    remove_proc_entry("osd", gpRgnProcDir);
out_osd:
    remove_proc_entry("gop", gpRgnProcDir);
out_gop:
    remove_proc_entry("dbglvl", gpRgnProcDir);
out_dbglvl:
    return;
}

void RgnSysfsDeInit(void)
{
    if (!bRgnInit)
    {
        return;
    }

    bRgnInit = 0;
    gbrgndbglv = 0;
    remove_proc_entry("cover", gpRgnProcDir);
    remove_proc_entry("osd", gpRgnProcDir);
    remove_proc_entry("gop", gpRgnProcDir);
    remove_proc_entry("dbglv", gpRgnProcDir);
    remove_proc_entry("mrgn", NULL);
}
