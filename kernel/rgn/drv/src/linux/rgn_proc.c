/* Copyright (c) 2018-2019 Sigmastar Technology Corp.
 All rights reserved.

 Unless otherwise stipulated in writing, any and all information contained
herein regardless in any format shall remain the sole proprietary of
Sigmastar Technology Corp. and be kept in strict confidence
(Sigmastar Confidential Information) by the recipient.
Any unauthorized act including without limitation unauthorized disclosure,
copying, use, reproduction, sale, distribution, modification, disassembling,
reverse engineering and compiling of the contents of Sigmastar Confidential
Information is unlawful and strictly prohibited. Sigmastar hereby reserves the
rights to any and all damages, losses, costs and expenses resulting therefrom.
*/

#define RGN_SYSFS_C
#include "drv_gop.h"
#include "drv_osd.h"
#include "drv_cover.h"
#include "hal_osd.h"
#include "hal_cover.h"

typedef struct
{
    bool bGwinEn;
    DrvGopGwinConfig_t tGwinGenSet;
    DrvGopGwinAlphaConfig_t tGwinAblSet;
    u32 u32MemPitch;
    u8 *p8ConstantAlphaVal;
    u8 *p8Argb1555Alpha0Val;
    u8 *p8Argb1555Alpha1Val;
} _DrvGopGwinLocalSettingsConfig_t;

typedef struct
{
    DrvGopOutFmtType_e      eGopOutFmtSet;
    DrvGopDisplayModeType_e eGopDispModeSet;
    DrvGopWindowConfig_t    tGopSrcStrWinSet;
    DrvGopWindowConfig_t    tGopDstStrWinSet;
    DrvGopColorKeyConfig_t tGopColorKeySet;
    u8  u8GWinNum;
    DrvGopGwinSrcFmtType_e eSrcFmt;
    bool bMirror;
    bool bFlip;
    _DrvGopGwinLocalSettingsConfig_t tGwinLocSet[HAL_RGN_GOP_GWIN_NUM];
    DrvGopVideoTimingInfoConfig_t tVideoTiming;
} _DrvGopLocalSettingsConfig_t;
typedef struct
{
    bool bOsdEn;
    bool bBypassEn;
    bool bColorInv;
    DrvOsdColorInvParamConfig_t stColorInvCfg[E_DRV_OSD_AE_MAX];
 } _DrvOsdLocalSettingsConfig_t;
 
 typedef struct
 {
     bool bBwinEn;
     DrvCoverWindowConfig_t tWinSet;
     DrvCoverColorConfig_t tWinColorSet;
 } _DrvCoverWinLocalSettingsConfig_t;
 
 typedef struct
 {
     bool bDbEn;
     _DrvCoverWinLocalSettingsConfig_t tCoverWinsSet[E_DRV_COVER_WIN_ID_NUM];
 } _DrvCoverLocalSettingsConfig_t;


#include <linux/device.h>
#include <linux/proc_fs.h>
#include <linux/seq_file.h>
#include <asm/uaccess.h>
#include "rgn_sysfs_st.h"
#include "ms_msys.h"
#include "cam_os_wrapper.h"
struct proc_dir_entry *gpRgnProcDir;
bool _DrvOsdTransId(DrvOsdId_e eOsdId, HalOsdIdType_e *pHalId);
#define DRV_RGN_DEVICE_MAJOR    0x87
#define DRV_RGN_DEVICE_MINOR    0x66
#define RGN_GOP_ID_SHIFTBIT 4
#define RGN_INFO_LINE       "=====================RGN Info=====================\n"
#define PARSING_RGN_PORT(x)         (x == E_DRV_OSD_PORT0 ? "Port0" : \
                                     x == E_DRV_OSD_PORT1 ? "Port1" : \
                                     x == E_DRV_OSD_PORT2 ? "Port2" : \
                                     x == E_DRV_OSD_PORT3 ? "Port3" : \
                                     x == E_DRV_OSD_DIP   ? "DIP"   : \
                                     x == E_DRV_OSD_LDC   ? "LDC"   : \
                                                            "UNKNOWN")
#define PARSING_RGN_GOPFMT(x)       (x == E_DRV_GOP_GWIN_SRC_FMT_ARGB4444   ? "ARGB4444" : \
                                     x == E_DRV_GOP_GWIN_SRC_FMT_ARGB1555   ? "ARGB1555" : \
                                     x == E_DRV_GOP_GWIN_SRC_FMT_I8_PALETTE ? "I8" : \
                                     x == E_DRV_GOP_GWIN_SRC_I4_PALETTE     ? "I4" : \
                                     x == E_DRV_GOP_GWIN_SRC_I2_PALETTE     ? "I2" : \
                                                                              "UNKNOWN")

//-------------------------------------------------------------------------------------------------
// internal function
//-------------------------------------------------------------------------------------------------
DrvGopIdType_e RgnGopTransId(DrvOsdId_e eOsdId)
{
    DrvGopIdType_e DrvId;
    DrvId = ((geGopIdFromOsd &(0xF<<(eOsdId*RGN_GOP_ID_SHIFTBIT)))>>(eOsdId*RGN_GOP_ID_SHIFTBIT));
    return DrvId;
}
DrvOsdId_e RgnOsdTransId(DrvGopIdType_e eGopId)
{
    DrvOsdId_e DrvId;
    DrvGopIdType_e DrvGopId;
    for(DrvId = E_DRV_OSD_PORT0;DrvId<E_DRV_OSD_ID_MAX;DrvId++)
    {
        DrvGopId = ((geGopIdFromOsd &(0xF<<(DrvId*RGN_GOP_ID_SHIFTBIT)))>>(DrvId*RGN_GOP_ID_SHIFTBIT));
        if(eGopId == DrvGopId)
        {
            break;
        }
    }
    return DrvId;
}
int RgnDebugDbglvShow(struct seq_file *buf, void *v)
{
    seq_printf(buf, RGN_INFO_LINE);
    seq_printf(buf, "dbglv=%hhx\n", gbrgndbglv);
    seq_printf(buf, RGN_INFO_LINE);
    return 0;
}
int RgnDebugCoverShow(struct seq_file *buf, void *v)
{
    u32 i, j;

    seq_printf(buf, RGN_INFO_LINE);
    for(i=0; i<E_HAL_COVER_ID_NUM; i++)
    {
        seq_printf(buf, "----------------------COVER_%s----------------------\n", PARSING_RGN_PORT(i));
        seq_printf(buf, "%-8s%-6s%-6s%-6s%-6s%-6s%-6s%-6s\n", "BwinId", "X", "Y", "W", "H", "R", "G", "B");
        for(j=0; j<E_DRV_COVER_WIN_ID_NUM; j++)
        {
            _DrvCoverWinLocalSettingsConfig_t *pstWin = &_tCoverLocSettings[i].tCoverWinsSet[j];

            if(pstWin->bBwinEn)
            {
                seq_printf(buf, "%-8d%-6d%-6d%-6d%-6d0x%-4x0x%-4x0x%-4x\n", j,
                    pstWin->tWinSet.u16X, pstWin->tWinSet.u16Y,
                    pstWin->tWinSet.u16Width, pstWin->tWinSet.u16Height,
                    pstWin->tWinColorSet.u8R, pstWin->tWinColorSet.u8G, pstWin->tWinColorSet.u8B);
            }
        }
    }
    seq_printf(buf, RGN_INFO_LINE);
    return 0;
}
int RgnDebugOsdShow(struct seq_file *buf, void *v)
{
    u32 i;
    HalOsdIdType_e eHalOsdId;

    seq_printf(buf, RGN_INFO_LINE);
    seq_printf(buf, "%-7s%-4s%-7s%-8s\n", "OSDId", "En", "bUsed", "BindId");
    for(i=0; i<E_DRV_OSD_ID_MAX; i++)
    {
        if(_DrvOsdTransId(i, &eHalOsdId))
        {
            DrvGopIdType_e eGopId = RgnGopTransId(i);
            char acId[2] = {eGopId + '0', 0};

            seq_printf(buf, "%-7s%-4d%-7d%-8s\n", PARSING_RGN_PORT(i),
                _tOsdpLocSettings[eHalOsdId].bOsdEn,
                (geGopOsdFlag & (0x1 << i)) ? 1 : 0,
                eGopId == E_DRV_GOP_UNBIND ? "UNBIND" : acId);
        }
    }
    seq_printf(buf, RGN_INFO_LINE);
    return 0;
}
int RgnDebugGopShow(struct seq_file *buf, void *v)
{
    u32 i, j;

    seq_printf(buf, RGN_INFO_LINE);
    for(i=0; i<HAL_RGN_GOP_NUM; i++)
    {
        _DrvGopLocalSettingsConfig_t *pstGop = &_tGopLocSettings[i];
        DrvOsdId_e eOsdId;

        seq_printf(buf, "----------------------GOP_%d----------------------\n", i);
        seq_printf(buf, "%-8s%-8s%-6s%-6s%-6s%-6s%-6s%-6s%-6s%-6s%-6s%-6s%-6s\n",
            "BindID", "CKeyEn", "R", "G", "B", "SrcX", "SrcY", "SrcW", "SrcH", "DstX", "DstY", "DstW", "DstH");
        eOsdId = RgnOsdTransId(i);
        seq_printf(buf, "%-8s%-8d0x%-4x0x%-4x0x%-4x%-6d%-6d%-6d%-6d%-6d%-6d%-6d%-6d\n",
            PARSING_RGN_PORT(eOsdId),
            pstGop->tGopColorKeySet.bEn, pstGop->tGopColorKeySet.u8R,
            pstGop->tGopColorKeySet.u8G, pstGop->tGopColorKeySet.u8B,
            pstGop->tGopSrcStrWinSet.u16X, pstGop->tGopSrcStrWinSet.u16Y,
            pstGop->tGopSrcStrWinSet.u16Width, pstGop->tGopSrcStrWinSet.u16Height,
            pstGop->tGopDstStrWinSet.u16X, pstGop->tGopDstStrWinSet.u16Y,
            pstGop->tGopDstStrWinSet.u16Width, pstGop->tGopDstStrWinSet.u16Height);
        seq_printf(buf, "\n%-8s%-8s%-6s%-12s%-6s%-6s%-6s%-6s%-6s%-6s%-6s%-6s%-6s\n",
            "GwinId", "Fmt", "MemH", "MemAddr", "XOft", "X", "Y", "W", "H", "AType", "CVal", "AVal0", "AVal1");
        for(j=0; j<HAL_RGN_GOP_GWIN_NUM; j++)
        {
            _DrvGopGwinLocalSettingsConfig_t *pstGwin = &pstGop->tGwinLocSet[j];

            if(pstGwin->bGwinEn)
            {
                seq_printf(buf, "%-8d%-8s%-6d0x%-10x%-6d%-6d%-6d%-6d%-6d%-6d0x%-4x0x%-4x0x%-4x\n", j,
                    PARSING_RGN_GOPFMT(pstGwin->tGwinGenSet.eSrcFmt),
                    pstGwin->u32MemPitch, pstGwin->tGwinGenSet.u32BaseAddr, pstGwin->tGwinGenSet.u16Base_XOffset,
                    pstGwin->tGwinGenSet.tDisplayWin.u16X, pstGwin->tGwinGenSet.tDisplayWin.u16Y,
                    pstGwin->tGwinGenSet.tDisplayWin.u16Width, pstGwin->tGwinGenSet.tDisplayWin.u16Height,
                    pstGwin->tGwinAblSet.eAlphaType, *pstGwin->p8ConstantAlphaVal,
                    *pstGwin->p8Argb1555Alpha0Val, *pstGwin->p8Argb1555Alpha1Val);
            }
        }
    }
    seq_printf(buf, RGN_INFO_LINE);
    return 0;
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

static ssize_t rgn_dbglv_store (struct file *file,
        const char __user *buffer, size_t count, loff_t *pos)
{
    char buf[16];
    size_t len = min(sizeof(buf) - 1, count);

    if (copy_from_user(buf, buffer, len))
        return count;
    buf[len] = '\0';
    gbrgndbglv = CamOsStrtol(buf, NULL,16);

    return strnlen(buf, len);
}
bool bRgnInit =0;
static const struct file_operations RgnDbglvlProcOps =
{
    .owner		= THIS_MODULE,
    .open		= rgn_dbglv_show,
    .read		= seq_read,
    .llseek		= seq_lseek,
    .release	= single_release,
    .write		= rgn_dbglv_store,
};
static const struct file_operations RgnGopProcOps =
{
    .owner      = THIS_MODULE,
    .open       = rgn_gop_show,
    .read       = seq_read,
    .llseek     = seq_lseek,
    .release    = single_release,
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

    if(bRgnInit)
        return;
        
    bRgnInit = 1;
    gbrgndbglv = 0;
    gpRgnProcDir = proc_mkdir("mrgn", NULL);
    if (!gpRgnProcDir)
    {
        CamOsPrintf("[RGN] Can not create proc\n");
        return;
    }

    pde = proc_create("dbglv", S_IRUGO, gpRgnProcDir, &RgnDbglvlProcOps);
    if (!pde)
        goto out_dbglvl;
    pde = proc_create("gop", S_IRUGO, gpRgnProcDir, &RgnGopProcOps);
    if (!pde)
        goto out_gop;
    pde = proc_create("osd", S_IRUGO, gpRgnProcDir, &RgnOsdProcOps);
    if (!pde)
        goto out_osd;
    pde = proc_create("cover", S_IRUGO, gpRgnProcDir, &RgnCoverProcOps);
    if (!pde)
        goto out_cover;
    return ;
out_cover:
    remove_proc_entry("osd", gpRgnProcDir);
out_osd:
    remove_proc_entry("gop", gpRgnProcDir);
out_gop:
    remove_proc_entry("dbglvl", gpRgnProcDir);
out_dbglvl:
    return ;
}
void RgnSysfsDeInit(void)
{
    if(!bRgnInit)
        return;
    //ToDo
    bRgnInit = 0;
    gbrgndbglv = 0;
    remove_proc_entry("cover", gpRgnProcDir);
    remove_proc_entry("osd", gpRgnProcDir);
    remove_proc_entry("gop", gpRgnProcDir);
    remove_proc_entry("dbglv", gpRgnProcDir);
    remove_proc_entry("mrgn", NULL);
}
#undef RGN_SYSFS_C
