#include <linux/module.h>
#include <linux/device.h>
#include <linux/proc_fs.h>
#include <linux/seq_file.h>
#include <linux/uaccess.h>
#include "../../../hal/common/hal_gop_if.h"
#include "../../inc/drv_gop.h"
#include "../../../hal/infinity6b0/inc/hal_osd.h"
#include "../../inc/drv_osd.h"
#include "../../../hal/infinity6b0/inc/hal_cover.h"
#include "../../inc/drv_cover.h"
#include "../../inc/linux/rgn_debug.h"
#include "../../inc/rgn_sysfs_st.h"
#include "cam_os_wrapper.h"
#include "../../../hal/common/hal_rgn_if.h"
#include "../../../../../include/common/mhal_common.h"
#include "../../pub/mhal_rgn_datatype.h"

DrvGopIdType_e RgnGopTransId(DrvOsdId_e eOsdId);
DrvOsdId_e RgnOsdTransId(DrvGopIdType_e eGopId);
int RgnDebugDbglvShow(struct seq_file *buf, void *v);
int RgnDebugCoverShow(struct seq_file *buf, void *v);
int RgnDebugOsdShow(struct seq_file *buf, void *v);
int RgnDebugGopShow(struct seq_file *buf, void *v);
static int rgn_gop_show(struct inode *inode, struct file *file);
static int rgn_osd_show(struct inode *inode, struct file *file);
static int rgn_cover_show(struct inode *inode, struct file *file);
static int rgn_dbglv_show(struct inode *inode, struct file *file);
static ssize_t rgn_dbglv_store(struct file *file, const char *buffer, size_t count, loff_t *pos);
void RgnSysfsInit(void);
void RgnSysfsDeInit(void);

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

DrvGopIdType_e RgnGopTransId(DrvOsdId_e eOsdId)
{
    return (0xf << (eOsdId << 2 & 0xff) & geGopIdFromOsd) >> (eOsdId << 2 & 0xff);
}

DrvOsdId_e RgnOsdTransId(DrvGopIdType_e eGopId)
{
    DrvOsdId_e DVar1;

    DVar1 = E_DRV_OSD_PORT0;
    do
    {
        if (eGopId == (0xf << (DVar1 << 2 & 0xff) & geGopIdFromOsd) >> (DVar1 << 2 & 0xff))
        {
            return DVar1;
        }
        DVar1 = DVar1 + E_DRV_OSD_PORT1;
    } while (DVar1 != E_DRV_OSD_ID_MAX);
    return E_DRV_OSD_ID_MAX;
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
    char *pcVar1;
    _DrvCoverLocalSettingsConfig_t *p_Var2;
    int iVar3;
    _DrvCoverLocalSettingsConfig_t *p_Var4;
    int iVar5;

    iVar3 = 0;
    seq_printf(buf, "=====================RGN Info=====================\n");
    p_Var4 = _tCoverLocSettings;
    pcVar1 = "Port0";
    while ( true )
    {
        seq_printf(buf, "----------------------COVER_%s----------------------\n", pcVar1);
        seq_printf(buf, "%-8s%-6s%-6s%-6s%-6s%-6s%-6s%-6s\n", "BwinId", "X", "Y", "W", "H", "R", "G", "B");
        p_Var2 = p_Var4;
        for (iVar5 = 0; iVar5 < 4; iVar5++)
        {
            if (p_Var2->tCoverWinsSet[0].bBwinEn != 0)
                seq_printf(buf, "%-8d%-6d%-6d%-6d%-6d0x%-4x0x%-4x0x%-4x\n", iVar5, p_Var2->tCoverWinsSet[0].tWinSet.u16X, p_Var2->tCoverWinsSet[0].tWinSet.u16Y, p_Var2->tCoverWinsSet[0].tWinSet.u16Width, p_Var2->tCoverWinsSet[0].tWinSet.u16Height, p_Var2->tCoverWinsSet[0].tWinColorSet.u8R, p_Var2->tCoverWinsSet[0].tWinColorSet.u8G, p_Var2->tCoverWinsSet[0].tWinColorSet.u8B);
            p_Var2 = (_DrvCoverLocalSettingsConfig_t *)&p_Var2->tCoverWinsSet[0].tWinColorSet.u8B;
        }
        iVar3 = iVar3 + 1;
        if (iVar3 == 4)
            break;
        if (iVar3 != 1)
        {
            pcVar1 = "Port2";
            if (iVar3 != 2)
                pcVar1 = "Port3";
        }
        else
            pcVar1 = "Port1";
        p_Var4 = p_Var4 + 1;
    }
    seq_printf(buf, "=====================RGN Info=====================\n");
    return 0;
}

int RgnDebugOsdShow(struct seq_file *buf, void *v)
{
    u8 bVar1;
    u32 uVar2;
    u8 uVar3;
    DrvGopIdType_e DVar4;
    char *a5;
    DrvOsdId_e eOsdId;
    char *a2;
    char szBind[2];
    u32 u32HalOsdId;

    eOsdId = E_DRV_OSD_PORT0;
    seq_printf(buf,"=====================RGN Info=====================\n");
    seq_printf(buf,"%-7s%-4s%-7s%-8s\n","OSDId","En","bUsed","BindId");
    do
    {
        uVar3 = _DrvOsdTransId(eOsdId,&u32HalOsdId);
        if (uVar3 != 0)
        {
            if (eOsdId == E_DRV_OSD_PORT0)
            {
                a2 = "Port0";
            }
            else if (eOsdId == E_DRV_OSD_PORT1)
            {
                a2 = "Port1";
            }
            else if (eOsdId == E_DRV_OSD_PORT2)
            {
                a2 = "Port2";
            }
            else if (eOsdId == E_DRV_OSD_PORT3)
            {
                a2 = "Port3";
            }
            else
            {
                a2 = "LDC";
                if (eOsdId == E_DRV_OSD_DIP)
                {
                    a2 = "DIP";
                }
            }
            bVar1 = _tOsdpLocSettings[u32HalOsdId].bOsdEn;
            uVar2 = 1 << (eOsdId & 0xff) & geGopOsdFlag;
            DVar4 = RgnGopTransId(eOsdId);
            if (DVar4 == E_DRV_GOP_UNBIND)
            {
                a5 = "UNBIND";
            }
            else
            {
                szBind[0] = DVar4 + '0';
                szBind[1] = '\0';
                a5 = szBind;
            }
            seq_printf(buf,"%-7s%-4d%-7d%-8s\n",a2,(u32)bVar1,(u32)(uVar2 != 0),a5);
        }
        eOsdId = eOsdId + E_DRV_OSD_PORT1;
    } while (eOsdId != E_DRV_OSD_ID_MAX);
    seq_printf(buf,"=====================RGN Info=====================\n");
    return 0;
}

int RgnDebugGopShow(struct seq_file *buf, void *v)
{
    DrvOsdId_e DVar1;
    DrvGopGwinSrcFmtType_e DVar2;
    char *pcVar3;
    _DrvGopLocalSettingsConfig_t *p_Var4;
    _DrvGopLocalSettingsConfig_t *p_Var5;
    DrvGopIdType_e eGopId;
    int iVar6;

    seq_printf(buf,"=====================RGN Info=====================\n");
    p_Var4 = _tGopLocSettings;
    eGopId = E_DRV_GOP_ID_0;
    do
    {
        seq_printf(buf,"----------------------GOP_%d----------------------\n",eGopId);
        seq_printf(buf,"%-8s%-8s%-6s%-6s%-6s%-6s%-6s%-6s%-6s%-6s%-6s%-6s%-6s\n","BindID","CKeyEn", "R","G","B","SrcX","SrcY","SrcW", "SrcH","DstX","DstY","DstW","DstH");
        DVar1 = RgnOsdTransId(eGopId);
        if (DVar1 == E_DRV_OSD_PORT0)
        {
            pcVar3 = "Port0";
        }
        else if (DVar1 == E_DRV_OSD_PORT1)
        {
            pcVar3 = "Port1";
        }
        else if (DVar1 == E_DRV_OSD_PORT2)
        {
            pcVar3 = "Port2";
        }
        else if (DVar1 == E_DRV_OSD_PORT3)
        {
            pcVar3 = "Port3";
        }
        else if (DVar1 == E_DRV_OSD_DIP)
        {
            pcVar3 = "DIP";
        }
        else
        {
            pcVar3 = "LDC";
            if (DVar1 != E_DRV_OSD_LDC)
            {
                pcVar3 = "UNKNOWN";
            }
        }
        iVar6 = 0;
        seq_printf(buf,"%-8s%-8d0x%-4x0x%-4x0x%-4x%-6d%-6d%-6d%-6d%-6d%-6d%-6d%-6d\n",pcVar3, (p_Var4->tGopColorKeySet).bEn,(p_Var4->tGopColorKeySet).u8R, (p_Var4->tGopColorKeySet).u8G,(p_Var4->tGopColorKeySet).u8B, (p_Var4->tGopSrcStrWinSet).u16X,(p_Var4->tGopSrcStrWinSet).u16Y, (p_Var4->tGopSrcStrWinSet).u16Width,(p_Var4->tGopSrcStrWinSet).u16Height, (p_Var4->tGopDstStrWinSet).u16X,(p_Var4->tGopDstStrWinSet).u16Y, (p_Var4->tGopDstStrWinSet).u16Width,(p_Var4->tGopDstStrWinSet).u16Height);
        seq_printf(buf,"\n%-8s%-8s%-6s%-12s%-6s%-6s%-6s%-6s%-6s%-6s%-6s%-6s%-6s\n","GwinId", "Fmt","MemH","MemAddr","XOft","X","Y", "W","H","AType","CVal","AVal0","AVal1");
        p_Var5 = p_Var4;
        do
        {
            if (p_Var5->tGwinLocSet[0].bGwinEn != 0)
            {
                DVar2 = p_Var5->tGwinLocSet[0].tGwinGenSet.eSrcFmt;
                if (DVar2 == E_DRV_GOP_GWIN_SRC_FMT_ARGB4444)
                {
                    pcVar3 = "ARGB4444";
                }
                else if (DVar2 == E_DRV_GOP_GWIN_SRC_FMT_ARGB1555)
                {
                    pcVar3 = "ARGB1555";
                }
                else if (DVar2 == E_DRV_GOP_GWIN_SRC_FMT_I8_PALETTE)
                {
                    pcVar3 = "I8";
                }
                else if (DVar2 == E_DRV_GOP_GWIN_SRC_I4_PALETTE)
                {
                    pcVar3 = "I4";
                }
                else
                {
                    pcVar3 = "UNKNOWN";
                    if (DVar2 == E_DRV_GOP_GWIN_SRC_I2_PALETTE)
                    {
                        pcVar3 = "I2";
                    }
                }
                seq_printf(buf,"%-8d%-8s%-6d0x%-10x%-6d%-6d%-6d%-6d%-6d%-6d0x%-4x0x%-4x0x%-4x\n",iVar6, pcVar3,p_Var5->tGwinLocSet[0].u32MemPitch, p_Var5->tGwinLocSet[0].tGwinGenSet.u32BaseAddr, p_Var5->tGwinLocSet[0].tGwinGenSet.u16Base_XOffset, p_Var5->tGwinLocSet[0].tGwinGenSet.tDisplayWin.u16X, p_Var5->tGwinLocSet[0].tGwinGenSet.tDisplayWin.u16Y, p_Var5->tGwinLocSet[0].tGwinGenSet.tDisplayWin.u16Width, p_Var5->tGwinLocSet[0].tGwinGenSet.tDisplayWin.u16Height, p_Var5->tGwinLocSet[0].tGwinAblSet.eAlphaType, *p_Var5->tGwinLocSet[0].p8ConstantAlphaVal, *p_Var5->tGwinLocSet[0].p8Argb1555Alpha0Val, *p_Var5->tGwinLocSet[0].p8Argb1555Alpha1Val);
            }
            iVar6 = iVar6 + 1;
            p_Var5 = (_DrvGopLocalSettingsConfig_t *)&p_Var5->tGwinLocSet[0].tGwinGenSet.u32BaseAddr;
        } while (iVar6 != 4);
        eGopId = eGopId + E_DRV_GOP_ID_1;
        p_Var4 = p_Var4 + 1;
    } while (eGopId != E_DRV_GOP_ID_4);
    seq_printf(buf,"=====================RGN Info=====================\n");
    return 0;
}

static int rgn_gop_show(struct inode *inode, struct file *file)
{
    int iVar1;

    iVar1 = single_open(file,RgnDebugGopShow,0);
    return iVar1;
}

static int rgn_osd_show(struct inode *inode, struct file *file)
{
    int iVar1;

    iVar1 = single_open(file,RgnDebugOsdShow,0);
    return iVar1;
}

static int rgn_cover_show(struct inode *inode, struct file *file)
{
    int iVar1;

    iVar1 = single_open(file,RgnDebugCoverShow,0);
    return iVar1;
}

static int rgn_dbglv_show(struct inode *inode, struct file *file)
{
    int iVar1;

    iVar1 = single_open(file,RgnDebugDbglvShow,0);
    return iVar1;
}

static ssize_t rgn_dbglv_store(struct file *file, const char *buffer, size_t count, loff_t *pos)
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

unsigned char bRgnInit;
static const struct file_operations RgnDbglvlProcOps = {NULL, seq_lseek, seq_read, rgn_dbglv_store, NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL, rgn_dbglv_show, NULL, single_release};
static const struct file_operations RgnGopProcOps = {NULL, seq_lseek, seq_read, NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL, rgn_gop_show, NULL, single_release};
static const struct file_operations RgnOsdProcOps = {NULL, seq_lseek, seq_read, NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL, rgn_osd_show, NULL, single_release};
static const struct file_operations RgnCoverProcOps = {NULL, seq_lseek, seq_read, NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL, rgn_cover_show, NULL, single_release};

void RgnSysfsInit(void)
{
    u8 uVar1;
    int iVar2;

    uVar1 = bRgnInit;
    if (bRgnInit == 0)
    {
        bRgnInit = 1;
        gbrgndbglv = uVar1;
        gpRgnProcDir = (struct proc_dir_entry *)proc_mkdir("mrgn",0);
        if (gpRgnProcDir == NULL)
        {
            CamOsPrintf("[RGN] Can not create proc\n");
            return;
        }
        iVar2 = proc_create_data("dbglv",0x124,gpRgnProcDir,&RgnDbglvlProcOps,0);
        if (iVar2 != 0)
        {
            iVar2 = proc_create_data("gop",0x124,gpRgnProcDir,&RgnGopProcOps,0);
            if (iVar2 != 0)
            {
                iVar2 = proc_create_data("osd",0x124,gpRgnProcDir,&RgnOsdProcOps,0);
                if (iVar2 != 0)
                {
                    iVar2 = proc_create_data("cover",0x124,gpRgnProcDir,&RgnCoverProcOps,0);
                    if (iVar2 != 0)
                    {
                        return;
                    }
                    remove_proc_entry("osd",gpRgnProcDir);
                }
                remove_proc_entry("gop",gpRgnProcDir);
            }
            remove_proc_entry("dbglvl",gpRgnProcDir);
            return;
        }
    }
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
