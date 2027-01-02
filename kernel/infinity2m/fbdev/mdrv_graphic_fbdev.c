#include <linux/delay.h>
#include <linux/device.h>
#include <linux/err.h>
#include <linux/fb.h>
#include <linux/fs.h>
#include <linux/kernel.h>
#include <linux/mm.h>
#include <linux/module.h>
#include <linux/mutex.h>
#include <linux/proc_fs.h>
#include <linux/slab.h>
#include <linux/string.h>
#include <linux/uaccess.h>

#include "cam_sysfs.h"
#include "mi_common_datatype.h"
#include "mhal_common.h"
#include "mhal_cmdq.h"
#include "mi_sys_internal.h"
#include "mi_syscfg_datatype.h"
#include "mi_syscfg.h"
#include "sstarFb.h"
#include "iniparser.h"
#include "misc_version.h"
#include "mdrv_graphic_type.h"
#include "mdrv_graphic_adapter.h"

#ifndef ALIGN_DOWN
#define ALIGN_DOWN(x, a) ((x) & ~((a)-1))
#endif

/* bytes missing to the next multiple of a */
#define ALIGN_PAD(x, a) (-((x) & ((a)-1)) & ((a)-1))

#define DEVICE_NAME "sstarfb"
#define CLASS_NAME  "fbdev"

#define FB_DBG(fmt, args...)               \
    do                                     \
    {                                      \
        printk(KERN_DEBUG "\033[1;36m");   \
        printk(KERN_DEBUG fmt, ##args);    \
        printk(KERN_DEBUG "\033[0m");      \
    } while (0)

#define FB_WARN(fmt, args...)              \
    do                                     \
    {                                      \
        printk(KERN_WARNING "\033[1;36m"); \
        printk(KERN_WARNING fmt, ##args);  \
        printk(KERN_WARNING "\033[0m");    \
    } while (0)

#define FB_MIU1_BUS_BASE     0x20000000
#define FB_BUFFER_LEN_DFT    0x400000
#define FB_MAX_BUFFER_COUNT  3
#define FB_MAX_GOP_COUNT     5
#define HWCURSOR_ICON_MAX    128
#define HWCURSOR_PITCH       512
#define HWCURSOR_BUF_LEN     0x10000
#define HWCURSOR_BUF_COUNT   2

/* Later programs send one byte more, in the middle. The size tells them apart. */
typedef struct
{
    MI_BOOL bAlphaEnable;
    MI_BOOL bAlphaChannel;
    MI_BOOL bAlphaInvert;
    MI_U8 u8Alpha0;
    MI_U8 u8Alpha1;
    MI_U8 u8GlobalAlpha;
    MI_U8 u8Reserved;
} __packed MI_FB_GlobalAlphaInvert_t;

#define FBIOGET_GLOBAL_ALPHA_INVERT _IOR(FB_IOC_MAGIC, 0x64, MI_FB_GlobalAlphaInvert_t)
#define FBIOSET_GLOBAL_ALPHA_INVERT _IOW(FB_IOC_MAGIC, 0x65, MI_FB_GlobalAlphaInvert_t)

#define DISPLAYLAYER_WIN_MASK (E_MI_FB_DISPLAYLAYER_ATTR_MASK_DISP_POS | E_MI_FB_DISPLAYLAYER_ATTR_MASK_DISP_SIZE | E_MI_FB_DISPLAYLAYER_ATTR_MASK_BUFFER_SIZE | E_MI_FB_DISPLAYLAYER_ATTR_MASK_COLOR_FMB)

extern struct proc_dir_entry *MI_DEVICE_GetProcModuleDir(void);
extern struct proc_dir_entry *MI_COMMON_RealGetSelfDir(struct proc_dir_entry *proc_dir_entry);

typedef struct
{
    MS_U8 u8GopIdx;
    MS_U8 u8GwinId;
    DRV_FB_GOP_MiuSel_e eMiuSel;
    DRV_FB_GOP_DstType_e eGopDst;
    DRV_FB_OutputColorSpace_e eOutputColorSpace;
    MS_PHYADDR phyAddr;
    DRV_FB_GwinInfo_t stGwinInfo;
    DRV_FB_StretchWinInfo_t stStretchWinInfo;
    MI_FB_GlobalAlpha_t stAlpha;
    MI_FB_ColorKey_t stColorKey;
    MS_BOOL bShown;
    MS_BOOL bPremultiply;
    MS_BOOL bAlphaInvert;
    MS_U32 u32Hstart;
    unsigned int ref_count;
    u32 pseudo_palette[16];
    MS_BOOL bMmaAlloc;
} HwLayerInfo_t;

typedef struct
{
    MS_U8 u8GopIdx;
    MS_U8 u8GwinId;
    DRV_FB_GOP_MiuSel_e eMiuSel;
    DRV_FB_GOP_DstType_e eGopDst;
    DRV_FB_OutputColorSpace_e eOutputColorSpace;
    DRV_FB_GwinInfo_t stGwinInfo;
    DRV_FB_StretchWinInfo_t stStretchWinInfo;
    MS_U16 u16PositionX;
    MS_U16 u16PositionY;
    MS_U16 u16HotSpotX;
    MS_U16 u16HotSpotY;
    MS_U16 u16IconWidth;
    MS_U16 u16IconHeight;
    MI_FB_GlobalAlpha_t stAlpha;
    MI_FB_ColorKey_t stColorKey;
    MS_PHYADDR hwCursorAddr[HWCURSOR_BUF_COUNT];
    MS_VIRT hwCursorVaddr[HWCURSOR_BUF_COUNT];
    MS_U8 u8DstbufIdx;
    MS_BOOL bInitialized;
    MS_BOOL bShown;
} HwCursorInfo_t;

static int sstar_fb_set_par(struct fb_info *pinfo);
static int sstar_fb_check_var(struct fb_var_screeninfo *var, struct fb_info *info);
static int sstar_fb_blank(int blank, struct fb_info *info);
static int sstar_fb_pan_display(struct fb_var_screeninfo *var, struct fb_info *pinfo);
static int sstar_fb_setcolreg(unsigned regno, unsigned red, unsigned green, unsigned blue, unsigned transp, struct fb_info *info);
static void sstar_fb_fillrect(struct fb_info *p, const struct fb_fillrect *rect);
static void sstar_fb_copyarea(struct fb_info *p, const struct fb_copyarea *area);
static void sstar_fb_imageblit(struct fb_info *p, const struct fb_image *image);
static void sstar_fb_destroy(struct fb_info *info);
static int sstar_fb_open(struct fb_info *info, int user);
static int sstar_fb_release(struct fb_info *info, int user);
static int sstar_fb_mmap(struct fb_info *pinfo, struct vm_area_struct *vma);
static int sstar_fb_ioctl(struct fb_info *pinfo, MS_U32 u32Cmd, unsigned long u32Arg);
static DRV_FB_GOP_ColorFmt_e get_color_fmt(struct fb_var_screeninfo *var);
static void _fb_strewin_update(struct fb_var_screeninfo *var, MS_U8 u8GopId, MS_U16 dstX, MS_U16 dstY, MS_U16 u16DstWidth, MS_U16 u16DstHeight);

static int majorNumber;
static struct class *sstarFbClass = NULL;
static struct device *sstarFbDevice = NULL;

static struct proc_dir_entry *gFbdevProcDir;

struct proc_dir_entry *MI_DEVICE_GetSelfDir(void)
{
    if (!gFbdevProcDir)
        gFbdevProcDir = proc_mkdir("fb", MI_DEVICE_GetProcModuleDir());
    return gFbdevProcDir;
}

static struct fb_ops sstar_fb_ops = {
    .owner = THIS_MODULE,
    .fb_open = sstar_fb_open,
    .fb_release = sstar_fb_release,
    .fb_check_var = sstar_fb_check_var,
    .fb_set_par = sstar_fb_set_par,
    .fb_setcolreg = sstar_fb_setcolreg,
    .fb_blank = sstar_fb_blank,
    .fb_pan_display = sstar_fb_pan_display,
    .fb_fillrect = sstar_fb_fillrect,
    .fb_copyarea = sstar_fb_copyarea,
    .fb_imageblit = sstar_fb_imageblit,
    .fb_ioctl = sstar_fb_ioctl,
    .fb_mmap = sstar_fb_mmap,
    .fb_destroy = sstar_fb_destroy,
};

char *default_config_path_file = "/config/fbdev.ini";
module_param(default_config_path_file, charp, 0644);
MODULE_PARM_DESC(default_config_path, "set config file path");

char *default_reserved_mem_name = "fb";
module_param(default_reserved_mem_name, charp, 0644);
MODULE_PARM_DESC(default_reserved_mem_name, "Set the reserved memory name.");

static const char *hwlayer_section_name = "FB_DEVICE";
static HwLayerInfo_t *fbHwlayerInfos = NULL;
static HwCursorInfo_t *fbHwCursorInfo = NULL;
static struct fb_fix_screeninfo *sstar_fb_fix_infos = NULL;
static struct fb_var_screeninfo *sstar_fb_var_infos = NULL;
static int numFbHwlayer = 0;
static int first_fb_node;
static MS_U32 hwlayer_gopIdx[FB_MAX_GOP_COUNT];
static MS_U32 hwlayer_layerIdx[FB_MAX_GOP_COUNT];

static DEFINE_MUTEX(s_cursor_proc_mutex_lock);
static MI_SYS_DRV_HANDLE gFbdevHdl;
static MS_BOOL gbReservedMemFreed;

static inline const char *outputColorSpace2String(DRV_FB_OutputColorSpace_e eOutputColSpace)
{
    switch (eOutputColSpace)
    {
        case E_DRV_FB_GOPOUT_RGB:
            return "RGB";
        case E_DRV_FB_GOPOUT_YUV:
            return "YUV";
        default:
            return "COLORSPACE_UNKNOW";
    }
}

static inline const char *colorFormat2String(DRV_FB_GOP_ColorFmt_e eClrFmt)
{
    switch (eClrFmt)
    {
        case E_DRV_FB_GOP_COLOR_RGB565:
            return "RGB565";
        case E_DRV_FB_GOP_COLOR_ARGB4444:
            return "ARGB4444";
        case E_DRV_FB_GOP_COLOR_ARGB8888:
            return "ARGB8888";
        case E_DRV_FB_GOP_COLOR_ARGB1555:
            return "ARGB1555";
        case E_DRV_FB_GOP_COLOR_YUV422:
            return "YUV422";
        default:
            return "COLORFORMAT_UNKNOW";
    }
}

static MI_S32 _MI_Fbdev_IMPL_DumpOsdAttr(MI_SYS_DEBUG_HANDLE_t handle, MI_U32 u32DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData)
{
    int i;
    struct fb_info *pFbInfo = NULL;
    HwLayerInfo_t *par = NULL;
    int curTimingWidth = 1920;
    int curTimingHeight = 1080;
    int hstart = 192;

    handle.OnPrintOut(handle, "############################OnDumpOSDAttr####################################\n");
    for (i = first_fb_node; i < first_fb_node + numFbHwlayer; i++)
    {
        pFbInfo = registered_fb[i];
        if (!pFbInfo)
            continue;
        if (!lock_fb_info(pFbInfo))
            return -ENODEV;
        par = (HwLayerInfo_t *)pFbInfo->par;
        if (par)
        {
            if (par->ref_count)
                sstar_FB_getCurOPTiming(&curTimingWidth, &curTimingHeight, &hstart);
            handle.OnPrintOut(handle, "Framebuffer id = %s \n", pFbInfo->fix.id);
            handle.OnPrintOut(handle, "xres=%d, yres=%d\n", pFbInfo->var.xres, pFbInfo->var.yres);
            handle.OnPrintOut(handle, "xres_virtual=%d, yres_virtual=%d\n", pFbInfo->var.xres_virtual, pFbInfo->var.yres_virtual);
            handle.OnPrintOut(handle, "xoffset=%d,yoffset=%d\n", pFbInfo->var.xoffset, pFbInfo->var.yoffset);
            handle.OnPrintOut(handle, "fix.line_length=0x%x Bytes\n", pFbInfo->fix.line_length);
            handle.OnPrintOut(handle, "fix.smem_start=0x%lx\n", pFbInfo->fix.smem_start);
            handle.OnPrintOut(handle, "Memory Size=0x%x Bytes\n", pFbInfo->fix.smem_len);
            handle.OnPrintOut(handle, "Gop ID=%u\n", par->u8GopIdx);
            handle.OnPrintOut(handle, "Gwin ID=%u\n", par->u8GwinId);
            handle.OnPrintOut(handle, "Open Count=%d\n", par->ref_count);
            handle.OnPrintOut(handle, "Visible State=%d\n", par->bShown);
            handle.OnPrintOut(handle, "MIU Sel=%d\n", par->eMiuSel);
            handle.OnPrintOut(handle, "ColorSpace=%s\n", outputColorSpace2String(par->eOutputColorSpace));
            handle.OnPrintOut(handle, "ColorFomrmat=%s\n", colorFormat2String(par->stGwinInfo.clrType));
            handle.OnPrintOut(handle, "StretchWindow Pos[%d,%d]\n", par->stStretchWinInfo.u16Xpos, par->stStretchWinInfo.u16Ypos);
            handle.OnPrintOut(handle, "StretchWindow Src[%d,%d],StretchWindow Dst[%d,%d]\n", par->stStretchWinInfo.u16SrcWidth, par->stStretchWinInfo.u16SrcHeight,
                              par->stStretchWinInfo.u16DstWidth, par->stStretchWinInfo.u16DstHeight);
            handle.OnPrintOut(handle, "Gwin Pos[%d,%d]\n", par->stGwinInfo.u16HStart, par->stGwinInfo.u16VStart);
            handle.OnPrintOut(handle, "Gwin Size[%d,%d]\n", par->stGwinInfo.u16HEnd - par->stGwinInfo.u16HStart, par->stGwinInfo.u16VEnd - par->stGwinInfo.u16VStart);
            handle.OnPrintOut(handle, "Gwin PhyAddr=0x%x\n", par->stGwinInfo.u32Addr);
            handle.OnPrintOut(handle, "ColorKey Enable=%d\n", par->stColorKey.bKeyEnable);
            handle.OnPrintOut(handle, "ColorKey Val=[%x,%x,%x]\n", par->stColorKey.u8Red, par->stColorKey.u8Green, par->stColorKey.u8Blue);
            handle.OnPrintOut(handle, "Enable Alpha Blend=%d\n", par->stAlpha.bAlphaEnable);
            handle.OnPrintOut(handle, "Enalbe Multi Alpha=%d\n", par->stAlpha.bAlphaChannel);
            handle.OnPrintOut(handle, "Global Alpha Val=0x%x\n", par->stAlpha.u8GlobalAlpha);
            handle.OnPrintOut(handle, "Alpha0=0x%x,Alpha1=0x%x,(Only for ARGB1555)\n", par->stAlpha.u8Alpha0, par->stAlpha.u8Alpha1);
            if (sstar_FB_SupportSetArgb1555Alpha(par->u8GopIdx))
                handle.OnPrintOut(handle, "Support Set pixel alha val for ARGB1555=1\n");
            else
                handle.OnPrintOut(handle, "Support Set pixel alha val for ARGB1555=0\n");
            handle.OnPrintOut(handle, "GOP Hstart=%d\n", par->u32Hstart);
            if (par->ref_count)
                handle.OnPrintOut(handle, "Current TimingWidth=%d,TimingWidth=%d,hstar=%d\n", curTimingWidth, curTimingHeight, hstart);
        }
        unlock_fb_info(pFbInfo);
    }
    handle.OnPrintOut(handle, "##################################end#######################################\n");
    return MI_SUCCESS;
}

static MI_S32 _MI_Fbdev_IMPL_DumpHwcursorAttr(MI_SYS_DEBUG_HANDLE_t handle, MI_U32 u32DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData)
{
    handle.OnPrintOut(handle, "############################OnDumpHwcursorAttr####################################\n");
    if (fbHwCursorInfo && fbHwCursorInfo->bInitialized)
    {
        mutex_lock(&s_cursor_proc_mutex_lock);
        handle.OnPrintOut(handle, "Cursor Gop ID=%d\n", fbHwCursorInfo->u8GopIdx);
        handle.OnPrintOut(handle, "Cursor Gwin ID=%d\n", fbHwCursorInfo->u8GwinId);
        handle.OnPrintOut(handle, "Cursor MIU Sel=%d\n", fbHwCursorInfo->eMiuSel);
        handle.OnPrintOut(handle, "Cursor PhyAddr=0x%x\n", fbHwCursorInfo->stGwinInfo.u32Addr);
        handle.OnPrintOut(handle, "Cursor ColorFmt=%s\n", colorFormat2String(fbHwCursorInfo->stGwinInfo.clrType));
        handle.OnPrintOut(handle, "Cursor Icon Width=%d,Height=%d\n", fbHwCursorInfo->u16IconWidth, fbHwCursorInfo->u16IconHeight);
        handle.OnPrintOut(handle, "Cursor HotSpot[%d,%d]\n", fbHwCursorInfo->u16HotSpotX, fbHwCursorInfo->u16HotSpotY);
        handle.OnPrintOut(handle, "Cursor request pos[%d,%d]\n", fbHwCursorInfo->u16PositionX, fbHwCursorInfo->u16PositionY);
        handle.OnPrintOut(handle, "Cursor Visible=%d\n", fbHwCursorInfo->bShown);
        handle.OnPrintOut(handle, "Cursor Gwin Pos[%d,%d]\n", fbHwCursorInfo->stGwinInfo.u16HStart, fbHwCursorInfo->stGwinInfo.u16VStart);
        handle.OnPrintOut(handle, "Cursor Gwin Size[%d,%d]\n", fbHwCursorInfo->stGwinInfo.u16HEnd - fbHwCursorInfo->stGwinInfo.u16HStart,
                          fbHwCursorInfo->stGwinInfo.u16VEnd - fbHwCursorInfo->stGwinInfo.u16VStart);
        handle.OnPrintOut(handle, "Cursor Gwin Pitch=0x%x Bytes\n", fbHwCursorInfo->stGwinInfo.u16Pitch);
        handle.OnPrintOut(handle, "Curosr StretchWindow pos[%d,%d]\n", fbHwCursorInfo->stStretchWinInfo.u16Xpos, fbHwCursorInfo->stStretchWinInfo.u16Ypos);
        handle.OnPrintOut(handle, "Cursor StretchWin Src[%d,%d],Dst[%d,%d]\n", fbHwCursorInfo->stStretchWinInfo.u16SrcWidth, fbHwCursorInfo->stStretchWinInfo.u16SrcHeight,
                          fbHwCursorInfo->stStretchWinInfo.u16DstWidth, fbHwCursorInfo->stStretchWinInfo.u16DstHeight);
        handle.OnPrintOut(handle, "Cursor ColorKey Enable=%d\n", fbHwCursorInfo->stColorKey.bKeyEnable);
        handle.OnPrintOut(handle, "Cursor ColorKey Value=[0x%x,0x%x,0x%x]\n", fbHwCursorInfo->stColorKey.u8Red, fbHwCursorInfo->stColorKey.u8Green, fbHwCursorInfo->stColorKey.u8Blue);
        handle.OnPrintOut(handle, "Cursor AlphaBlend Enable=%d\n", fbHwCursorInfo->stAlpha.bAlphaEnable);
        handle.OnPrintOut(handle, "Cursor MultiAlpha Enable=%d\n", fbHwCursorInfo->stAlpha.bAlphaChannel);
        handle.OnPrintOut(handle, "Cursor Global Alpha Val=0x%x\n", fbHwCursorInfo->stAlpha.u8GlobalAlpha);
        handle.OnPrintOut(handle, "Cursor Alpha0=0x%x,Alpha1=0x%x,(Only for ARGB1555)\n", fbHwCursorInfo->stAlpha.u8Alpha0, fbHwCursorInfo->stAlpha.u8Alpha1);
        if (sstar_FB_SupportSetArgb1555Alpha(fbHwCursorInfo->u8GopIdx))
            handle.OnPrintOut(handle, "Support Set pixel alha val for ARGB1555=1\n");
        else
            handle.OnPrintOut(handle, "Support Set pixel alha val for ARGB1555=0\n");
        mutex_unlock(&s_cursor_proc_mutex_lock);
    }
    handle.OnPrintOut(handle, "############################OnDumpHwcursorAttr####################################\n");
    return MI_SUCCESS;
}

static MI_S32 _MI_FBDEV_IMPL_OnDumpDevAttr(MI_SYS_DEBUG_HANDLE_t handle, MI_U32 u32DevID, void *pUsrData)
{
    _MI_Fbdev_IMPL_DumpOsdAttr(handle, u32DevID, 0, NULL, pUsrData);
    _MI_Fbdev_IMPL_DumpHwcursorAttr(handle, u32DevID, 0, NULL, pUsrData);
    return MI_SUCCESS;
}

static MI_S32 _MI_FBDEV_IMPL_OnHelp(MI_SYS_DEBUG_HANDLE_t handle, MI_U32 u32DevID, void *pUsrData)
{
    return MI_SUCCESS;
}

static MI_S32 _MI_Fbdev_IMPL_ShowOSD(MI_SYS_DEBUG_HANDLE_t handle, MI_U32 u32DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData)
{
    struct fb_info *pFbInfo = NULL;
    HwLayerInfo_t *par = NULL;
    MS_U8 u8GopId;
    MS_U8 u8GwinId;
    u8 u8Fbidx = 0;

    if (argc < 3)
        return -EINVAL;
    FB_DBG("%s invokded argc=%d,argv[0]=%s,argv[1]=%s,argv[2]=%s\n", __FUNCTION__, argc, argv[0], argv[1], argv[2]);
    if (kstrtou8(argv[1], 10, &u8Fbidx))
        return -EINVAL;
    if (u8Fbidx < first_fb_node || u8Fbidx >= first_fb_node + numFbHwlayer)
    {
        FB_DBG("argv[1]=%d is not invalid, the valid range of argv[1] from %d to %d\n", u8Fbidx, first_fb_node, first_fb_node + numFbHwlayer - 1);
        return -EINVAL;
    }
    if (!strcmp(argv[2], "on"))
    {
        pFbInfo = registered_fb[u8Fbidx];
        if (pFbInfo)
        {
            if (!lock_fb_info(pFbInfo))
                return -ENODEV;
            par = (HwLayerInfo_t *)pFbInfo->par;
            if (par)
            {
                u8GopId = par->u8GopIdx;
                u8GwinId = par->u8GwinId;
                sstar_FB_BeginTransaction(u8GopId);
                sstar_FB_EnableGwin(u8GopId, u8GwinId, TRUE);
                sstar_FB_EndTransaction(u8GopId);
            }
            unlock_fb_info(pFbInfo);
        }
    }
    else if (!strcmp(argv[2], "off"))
    {
        pFbInfo = registered_fb[u8Fbidx];
        if (pFbInfo)
        {
            if (!lock_fb_info(pFbInfo))
                return -ENODEV;
            par = (HwLayerInfo_t *)pFbInfo->par;
            if (par)
            {
                u8GopId = par->u8GopIdx;
                u8GwinId = par->u8GwinId;
                sstar_FB_BeginTransaction(u8GopId);
                sstar_FB_EnableGwin(u8GopId, u8GwinId, FALSE);
                sstar_FB_EndTransaction(u8GopId);
            }
            unlock_fb_info(pFbInfo);
        }
    }
    else
        FB_DBG("argv[2]=%s is invalid should set on or off!\n", argv[2]);
    return MI_SUCCESS;
}

static MI_S32 _MI_Fbdev_IMPL_ShowCursor(MI_SYS_DEBUG_HANDLE_t handle, MI_U32 u32DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData)
{
    MS_U8 u8GopId;
    MS_U8 u8GwinId;

    if (argc < 2)
        return -EINVAL;
    FB_DBG("%s invokded argc=%d,argv[0]=%s,argv[1]=%s\n", __FUNCTION__, argc, argv[0], argv[1]);
    if (fbHwCursorInfo && fbHwCursorInfo->bInitialized)
    {
        u8GopId = fbHwCursorInfo->u8GopIdx;
        u8GwinId = fbHwCursorInfo->u8GwinId;
        mutex_lock(&s_cursor_proc_mutex_lock);
        if (!strcmp(argv[1], "on"))
        {
            sstar_FB_BeginTransaction(u8GopId);
            sstar_FB_EnableGwin(u8GopId, u8GwinId, TRUE);
            sstar_FB_EndTransaction(u8GopId);
        }
        else if (!strcmp(argv[1], "off"))
        {
            sstar_FB_BeginTransaction(u8GopId);
            sstar_FB_EnableGwin(u8GopId, u8GwinId, FALSE);
            sstar_FB_EndTransaction(u8GopId);
        }
        else
            FB_DBG("argv[1]=%s is invalid should set on or off!\n", argv[1]);
        mutex_unlock(&s_cursor_proc_mutex_lock);
    }
    else
        FB_DBG("The Hwcurosr did not initialize yet!!\n");
    return MI_SUCCESS;
}

static MI_S32 _MI_Fbdev_IMPL_SetClrKey(MI_SYS_DEBUG_HANDLE_t handle, MI_U32 u32DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData)
{
    struct fb_info *pFbInfo = NULL;
    HwLayerInfo_t *par = NULL;
    MS_U8 u8GopId;
    MS_U8 u8GwinId;
    u8 u8Fbidx = 0;
    u8 u8Red = 0;
    u8 u8Green = 0;
    u8 u8Blue = 0;

    if (argc < 5)
        return -EINVAL;
    FB_DBG("%s invokded argc=%d,argv[0]=%s,argv[1]=%s,argv[2]=%s,argv[3]=%s,argv[4]=%s\n", __FUNCTION__, argc, argv[0], argv[1], argv[2], argv[3], argv[4]);
    if (kstrtou8(argv[1], 10, &u8Fbidx))
        return -EINVAL;
    if (u8Fbidx < first_fb_node || u8Fbidx >= first_fb_node + numFbHwlayer)
    {
        FB_DBG("argv[1]=%d is not invalid, the valid range of argv[1] from %d to %d\n", u8Fbidx, first_fb_node, first_fb_node + numFbHwlayer - 1);
        return -EINVAL;
    }
    if (kstrtou8(argv[2], 16, &u8Red))
        return -EINVAL;
    if (kstrtou8(argv[3], 16, &u8Green))
        return -EINVAL;
    if (kstrtou8(argv[4], 16, &u8Blue))
        return -EINVAL;
    pFbInfo = registered_fb[u8Fbidx];
    if (pFbInfo)
    {
        if (!lock_fb_info(pFbInfo))
            return -ENODEV;
        par = (HwLayerInfo_t *)pFbInfo->par;
        if (par)
        {
            u8GopId = par->u8GopIdx;
            u8GwinId = par->u8GwinId;
            sstar_FB_BeginTransaction(u8GopId);
            sstar_FB_EnableTransClr_EX(u8GopId, E_DRV_FB_GOPTRANSCLR_FMT0, TRUE);
            sstar_FB_SetTransClr_8888(u8GopId, (0xFF << 24) | (u8Red << 16) | (u8Green << 8) | u8Blue, 0);
            sstar_FB_EndTransaction(u8GopId);
        }
        unlock_fb_info(pFbInfo);
    }
    return MI_SUCCESS;
}

static MI_S32 _MI_Fbdev_IMPL_DisableClrKey(MI_SYS_DEBUG_HANDLE_t handle, MI_U32 u32DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData)
{
    struct fb_info *pFbInfo = NULL;
    HwLayerInfo_t *par = NULL;
    MS_U8 u8GopId;
    MS_U8 u8GwinId;
    u8 u8Fbidx = 0;

    if (argc < 2)
        return -EINVAL;
    FB_DBG("%s invokded argc=%d,argv[0]=%s,argv[1]=%s\n", __FUNCTION__, argc, argv[0], argv[1]);
    if (kstrtou8(argv[1], 10, &u8Fbidx))
        return -EINVAL;
    if (u8Fbidx < first_fb_node || u8Fbidx >= first_fb_node + numFbHwlayer)
    {
        FB_DBG("argv[1]=%d is not invalid, the valid range of argv[1] from %d to %d\n", u8Fbidx, first_fb_node, first_fb_node + numFbHwlayer - 1);
        return -EINVAL;
    }
    pFbInfo = registered_fb[u8Fbidx];
    if (pFbInfo)
    {
        if (!lock_fb_info(pFbInfo))
            return -ENODEV;
        par = (HwLayerInfo_t *)pFbInfo->par;
        if (par)
        {
            u8GopId = par->u8GopIdx;
            u8GwinId = par->u8GwinId;
            sstar_FB_BeginTransaction(u8GopId);
            sstar_FB_EnableTransClr_EX(u8GopId, E_DRV_FB_GOPTRANSCLR_FMT0, FALSE);
            sstar_FB_EndTransaction(u8GopId);
        }
        unlock_fb_info(pFbInfo);
    }
    return MI_SUCCESS;
}

static MI_S32 _MI_Fbdev_IMPL_SetAlpha(MI_SYS_DEBUG_HANDLE_t handle, MI_U32 u32DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData)
{
    return MI_SUCCESS;
}

static MI_S32 _MI_Fbdev_IMPL_DumpCursor(MI_SYS_DEBUG_HANDLE_t handle, MI_U32 u32DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData)
{
    struct file *fp = NULL;
    char path_file_name_buf[256] = {0};
    MI_S32 current_name_length = 0;
    const char *fileName = "CursorData.raw";
    mm_segment_t old_fs;
    int dumpbufIdx = 0;
    MS_U32 buflength = 0;
    int nSize = 0;

    if (argc < 2)
        return -EINVAL;
    FB_DBG("%s invokded argc=%d,argv[0]=%s,argv[1]=%s\n", __FUNCTION__, argc, argv[0], argv[1]);
    if (fbHwCursorInfo && fbHwCursorInfo->bInitialized)
    {
        current_name_length = strlen(argv[1]);
        if (current_name_length + 1 + strlen(fileName) >= sizeof(path_file_name_buf))
            return -EINVAL;
        strncpy(path_file_name_buf, argv[1], current_name_length);
        if (path_file_name_buf[current_name_length - 1] != '/')
        {
            path_file_name_buf[current_name_length] = '/';
            current_name_length += 1;
        }
        strncpy(&path_file_name_buf[current_name_length], fileName, strlen(fileName));
        old_fs = get_fs();
        set_fs(KERNEL_DS);
        fp = filp_open(path_file_name_buf, O_CREAT | O_WRONLY | O_TRUNC, 0777);
        if (IS_ERR(fp))
        {
            FB_DBG("filp_open fail   PTR_ERR_fp = %lx\n", PTR_ERR(fp));
            set_fs(old_fs);
            return E_MI_ERR_FAILED;
        }
        mutex_lock(&s_cursor_proc_mutex_lock);
        buflength = HWCURSOR_BUF_LEN;
        for (dumpbufIdx = 0; dumpbufIdx < HWCURSOR_BUF_COUNT; dumpbufIdx++)
        {
            if (fbHwCursorInfo->stGwinInfo.u32Addr >= fbHwCursorInfo->hwCursorAddr[dumpbufIdx] && fbHwCursorInfo->stGwinInfo.u32Addr < fbHwCursorInfo->hwCursorAddr[dumpbufIdx] + buflength)
            {
                nSize = vfs_write(fp, (char *)(unsigned long)fbHwCursorInfo->hwCursorVaddr[dumpbufIdx], buflength, &fp->f_pos);
                break;
            }
        }
        mutex_unlock(&s_cursor_proc_mutex_lock);
        filp_close(fp, NULL);
        set_fs(old_fs);
        if (nSize != buflength)
        {
            FB_DBG("DumpCursor write faile write size=0x%x,BufSize=0x%x", nSize, buflength);
            return E_MI_ERR_FAILED;
        }
    }
    else
        FB_DBG("The Hwcurosr did not initialize yet!!\n");
    return MI_SUCCESS;
}

static MI_U32 MI_Moduledev_RegisterDev(void)
{
    mi_sys_ModuleDevInfo_t stModInfo;
    mi_sys_ModuleDevProcfsOps_t pstModuleProcfsOps;

    FB_DBG("MI_Moduledev_RegisterDev Enter\n");
    memset(&stModInfo, 0, sizeof(mi_sys_ModuleDevInfo_t));
    stModInfo.eModuleId = E_MI_MODULE_ID_FB;
    stModInfo.u32DevId = 0;
    stModInfo.u32DevChnNum = 0;

    memset(&pstModuleProcfsOps, 0, sizeof(mi_sys_ModuleDevProcfsOps_t));
    pstModuleProcfsOps.OnDumpDevAttr = _MI_FBDEV_IMPL_OnDumpDevAttr;
    pstModuleProcfsOps.OnDumpChannelAttr = NULL;
    pstModuleProcfsOps.OnDumpInputPortAttr = NULL;
    pstModuleProcfsOps.OnDumpOutPortAttr = NULL;
    pstModuleProcfsOps.OnHelp = _MI_FBDEV_IMPL_OnHelp;
    gFbdevHdl = mi_sys_RegisterDev(&stModInfo, NULL, &pstModuleProcfsOps, MI_COMMON_RealGetSelfDir(MI_DEVICE_GetSelfDir()));
    if (!gFbdevHdl)
    {
        printk(KERN_ERR "fbdev: mi_sys_RegisterDev failed, no proc commands\n");
        return E_MI_ERR_FAILED;
    }
    FB_DBG("gGfxDevHdl = %p.\n", gFbdevHdl);
    mi_sys_RegistCommand("GUI_SHOW", 2, _MI_Fbdev_IMPL_ShowOSD, gFbdevHdl);
    mi_sys_RegistCommand("CURSOR_SHOW", 1, _MI_Fbdev_IMPL_ShowCursor, gFbdevHdl);
    mi_sys_RegistCommand("GUI_SET_CLRKEY", 4, _MI_Fbdev_IMPL_SetClrKey, gFbdevHdl);
    mi_sys_RegistCommand("GUI_DISABLE_CLRKEY", 1, _MI_Fbdev_IMPL_DisableClrKey, gFbdevHdl);
    mi_sys_RegistCommand("GUI_SETALPHA_ARGB1555", 3, _MI_Fbdev_IMPL_SetAlpha, gFbdevHdl);
    mi_sys_RegistCommand("CURSOR_DUMP", 1, _MI_Fbdev_IMPL_DumpCursor, gFbdevHdl);
    return MI_SUCCESS;
}

static void MI_Moduledev_UnRegisterDev(void)
{
    if (gFbdevHdl)
        mi_sys_UnRegisterDev(gFbdevHdl);
    gFbdevHdl = NULL;
    proc_remove(gFbdevProcDir);
    gFbdevProcDir = NULL;
}

static void _fb_gwin_update(struct fb_var_screeninfo *fbvar, struct fb_info *pinfo, DRV_FB_GwinInfo_t *winInfo)
{
    MS_U32 bytes_per_pixel = 1;
    HwLayerInfo_t *par = (HwLayerInfo_t *)pinfo->par;
    MS_U8 u8GopIdx = par->u8GopIdx;
    MS_U8 u8GwinIdx = par->u8GwinId;
    MS_U16 u16HorStart = 0;
    MS_U16 u16HorEnd = fbvar->xres;
    MS_U16 u16VerStart = 0;
    MS_U16 u16VerEnd = fbvar->yres;

    if (fbvar->bits_per_pixel != 1)
        bytes_per_pixel = fbvar->bits_per_pixel / 8;

    winInfo->u32Addr = pinfo->fix.smem_start;
    if (fbvar->xoffset != 0 || fbvar->yoffset != 0)
        winInfo->u32Addr += fbvar->yoffset * pinfo->fix.line_length + fbvar->xoffset * bytes_per_pixel;
    winInfo->clrType = get_color_fmt(fbvar);
    winInfo->u16HStart = u16HorStart;
    winInfo->u16HEnd = u16HorEnd;
    winInfo->u16VStart = u16VerStart;
    winInfo->u16VEnd = u16VerEnd;
    winInfo->u16Pitch = pinfo->fix.line_length;
    sstar_FB_SetGwinInfo(u8GopIdx, u8GwinIdx, *winInfo);
}

static int sstar_fb_set_par(struct fb_info *pinfo)
{
    struct fb_var_screeninfo *var = &pinfo->var;
    MS_U32 bits_per_pixel = var->bits_per_pixel;

    switch (bits_per_pixel)
    {
        case 1:
            pinfo->fix.visual = FB_VISUAL_MONO01;
            bits_per_pixel = 8;
            break;
        case 16:
        case 32:
            pinfo->fix.visual = FB_VISUAL_TRUECOLOR;
            break;
        default:
            pinfo->fix.visual = FB_VISUAL_PSEUDOCOLOR;
            bits_per_pixel = 8;
            break;
    }
    pinfo->fix.line_length = var->xres_virtual * bits_per_pixel / 8;
    pinfo->fix.xpanstep = 1;
    return 0;
}

static int sstar_fb_check_var(struct fb_var_screeninfo *var, struct fb_info *info)
{
    MS_U32 line_length, bits_per_pixel;
    DRV_FB_GOP_ColorFmt_e ColorFmt;
    MI_U8 alignPitch = 8;
    MI_U8 alignWidth = 1;

    if (var->vmode & FB_VMODE_CONUPDATE)
    {
        var->vmode |= FB_VMODE_YWRAP;
        var->xoffset = info->var.xoffset;
        var->yoffset = info->var.yoffset;
    }
    ColorFmt = get_color_fmt(var);
    if (ColorFmt == E_DRV_FB_GOP_COLOR_INVALID)
        return -EINVAL;
    if (var->bits_per_pixel <= 1)
    {
        var->bits_per_pixel = 1;
        bits_per_pixel = 8;
    }
    else if (var->bits_per_pixel <= 8)
        bits_per_pixel = var->bits_per_pixel = 8;
    else if (var->bits_per_pixel <= 16)
        bits_per_pixel = var->bits_per_pixel = 16;
    else if (var->bits_per_pixel <= 32)
        bits_per_pixel = var->bits_per_pixel = 32;
    else
        return -EINVAL;
    if (sstar_FB_GetAlignment(E_DR_FB_ALIGN_WIDTH, ColorFmt, &alignWidth))
    {
        if (ALIGN_PAD(var->xres, alignWidth))
        {
            FB_WARN("xres alignment err,require %d", alignWidth);
            return -EINVAL;
        }
    }
    if (sstar_FB_GetAlignment(E_DR_FB_ALIGN_PITCH, ColorFmt, &alignPitch))
    {
        if (ALIGN_PAD(var->xres, alignPitch / (bits_per_pixel / 8)))
        {
            FB_WARN("xres alignment err,require %d", alignPitch / 8);
            return -EINVAL;
        }
    }
    if (!var->xres)
        var->xres = info->var.xres;
    if (!var->yres)
        var->yres = info->var.xres;
    if (var->xres > var->xres_virtual)
        var->xres_virtual = var->xres;
    if (var->yres > var->yres_virtual)
        var->yres_virtual = var->yres;
    if (var->xres_virtual < var->xoffset + var->xres)
        var->xres_virtual = var->xoffset + var->xres;
    if (var->yres_virtual < var->yoffset + var->yres)
        var->yres_virtual = var->yoffset + var->yres;
    line_length = ((var->xres_virtual * bits_per_pixel + 31) & ~31) >> 3;
    if (line_length * var->yres_virtual > info->fix.smem_len)
        return -ENOMEM;
    return 0;
}

static int sstar_fb_blank(int blank, struct fb_info *info)
{
    return 0;
}

/* The boot loader's picture lies in memory that the kernel does not use. Once a
 * picture of ours is on the screen, the kernel gets it.
 */
static void _fb_free_reserved_mem(void)
{
    typeof(mi_sys_FreeMMAPReservedArea) *pfnFree;

    if (gbReservedMemFreed)
        return;
    gbReservedMemFreed = TRUE;
    pfnFree = symbol_get(mi_sys_FreeMMAPReservedArea); /* not in mi_sys of March 2020 */
    if (!pfnFree)
        return;
    if (default_reserved_mem_name && *default_reserved_mem_name)
        pfnFree((MI_U8 *)default_reserved_mem_name);
    symbol_put(mi_sys_FreeMMAPReservedArea);
}

static int sstar_fb_pan_display(struct fb_var_screeninfo *var, struct fb_info *pinfo)
{
    HwLayerInfo_t *par = (HwLayerInfo_t *)pinfo->par;
    MS_U8 u8GopId = par->u8GopIdx;
    MS_U8 u8GwinId = par->u8GwinId;
    MS_U16 u16DstX = par->stStretchWinInfo.u16Xpos;
    MS_U16 u16DstY = par->stStretchWinInfo.u16Ypos;
    MS_U16 u16Width = par->stStretchWinInfo.u16DstWidth;
    MS_U16 u16Height = par->stStretchWinInfo.u16DstHeight;
    MS_U16 u16FbWidth = par->stStretchWinInfo.u16SrcWidth;
    MS_U16 u16FbHeight = par->stStretchWinInfo.u16SrcHeight;
    MS_BOOL bShown = par->bShown;
    MS_BOOL bNeedRecrateFB = FALSE;
    DRV_FB_GOP_ColorFmt_e eclrfmt = get_color_fmt(var);
    DRV_FB_GwinInfo_t gwinInfo;

    if (par->ref_count == 0)
    {
        FB_DBG("fb:%d sstar_fb_pan_display invoked by fbcon notify do nothing\n", pinfo->node);
        return 0;
    }
    sstar_FB_BeginTransaction(u8GopId);
    if (u16FbWidth != var->xres || u16FbHeight != var->yres)
        _fb_strewin_update(var, u8GopId, u16DstX, u16DstY, u16Width, u16Height);
    bNeedRecrateFB = (var->xres != par->stGwinInfo.u16HEnd - par->stGwinInfo.u16HStart || var->yres != par->stGwinInfo.u16VEnd - par->stGwinInfo.u16VStart || par->stGwinInfo.clrType != eclrfmt || pinfo->fix.line_length != par->stGwinInfo.u16Pitch);
    if (bNeedRecrateFB)
    {
        sstar_FB_DestroyFBInfo(par->u8GwinId);
        sstar_FB_CreateFBInfo(par->u8GopIdx, par->u8GwinId, var->xres, var->yres, eclrfmt, pinfo->fix.line_length, pinfo->fix.smem_start);
    }
    _fb_gwin_update(var, pinfo, &gwinInfo);
    if (!bShown)
    {
        sstar_FB_EnableGwin(u8GopId, u8GwinId, TRUE);
        par->bShown = TRUE;
    }
    par->stStretchWinInfo.u16SrcWidth = pinfo->var.xres;
    par->stStretchWinInfo.u16SrcHeight = pinfo->var.yres;
    memcpy(&par->stGwinInfo, &gwinInfo, sizeof(DRV_FB_GwinInfo_t));
    sstar_FB_EndTransaction(u8GopId);
    _fb_free_reserved_mem();
    return 0;
}

/* Linux counts colours in 16 bits, programs for SigmaStar's module in 8. */
static inline MS_U8 _fb_color8(unsigned color)
{
    return color > 0xFF ? color >> 8 : color;
}

static int sstar_fb_setcolreg(unsigned regno, unsigned red, unsigned green, unsigned blue, unsigned transp, struct fb_info *info)
{
    if (info->var.grayscale)
        red = green = blue = (red * 77 + green * 151 + blue * 28) >> 8;
    if (info->fix.visual == FB_VISUAL_TRUECOLOR || info->fix.visual == FB_VISUAL_DIRECTCOLOR)
    {
        if (regno >= 16)
            return -EINVAL;
        ((u32 *)info->pseudo_palette)[regno] = (red << info->var.red.offset) | (green << info->var.green.offset) | (blue << info->var.blue.offset) | (transp << info->var.transp.offset);
    }
    else if (info->fix.visual == FB_VISUAL_PSEUDOCOLOR)
    {
        HwLayerInfo_t *par = (HwLayerInfo_t *)info->par;

        if (regno > 0xFF)
            return -EINVAL;
        sstar_FB_SetPalette(par->u8GopIdx, _fb_color8(transp), _fb_color8(red), _fb_color8(green), _fb_color8(blue), regno);
    }
    return 0;
}

static void sstar_fb_fillrect(struct fb_info *p, const struct fb_fillrect *rect)
{
}

static void sstar_fb_copyarea(struct fb_info *p, const struct fb_copyarea *area)
{
}

static void sstar_fb_imageblit(struct fb_info *p, const struct fb_image *image)
{
}

static void sstar_fb_destroy(struct fb_info *info)
{
    FB_DBG("fb%d sstar_fb_destroy was invoked!\n", info->node);
    sstar_FB_DeInit();
    if (info->screen_base)
    {
        mi_sys_UnVmap(info->screen_base);
        info->screen_base = NULL;
    }
}

static DRV_FB_GOP_ColorFmt_e get_color_fmt(struct fb_var_screeninfo *var)
{
    DRV_FB_GOP_ColorFmt_e colorFmt = E_DRV_FB_GOP_COLOR_INVALID;

    switch (var->bits_per_pixel)
    {
        case 1:
        case 8:
            var->red.offset = 0;
            var->red.length = 8;
            var->green.offset = 0;
            var->green.length = 8;
            var->blue.offset = 0;
            var->blue.length = 8;
            var->transp.offset = 0;
            var->transp.length = 0;
            colorFmt = E_DRV_FB_GOP_COLOR_I8;
            break;
        case 16:
            if (var->transp.length)
            {
                if (var->transp.offset == 15)
                {
                    var->blue.offset = 0;
                    var->blue.length = 5;
                    var->green.offset = 5;
                    var->green.length = 5;
                    var->red.offset = 10;
                    var->red.length = 5;
                    var->transp.offset = 15;
                    var->transp.length = 1;
                    colorFmt = E_DRV_FB_GOP_COLOR_ARGB1555;
                    break;
                }
                else if (var->transp.offset == 12)
                {
                    var->blue.offset = 0;
                    var->blue.length = 4;
                    var->green.offset = 4;
                    var->green.length = 4;
                    var->red.offset = 8;
                    var->red.length = 4;
                    var->transp.offset = 12;
                    var->transp.length = 4;
                    colorFmt = E_DRV_FB_GOP_COLOR_ARGB4444;
                    break;
                }
                else if (var->transp.offset == 0)
                {
                    var->transp.offset = 0;
                    var->transp.length = 1;
                    var->blue.offset = 1;
                    var->blue.length = 5;
                    var->green.offset = 6;
                    var->green.length = 5;
                    var->red.offset = 11;
                    var->red.length = 5;
                    colorFmt = E_DRV_FB_GOP_COLOR_RGBA5551;
                    break;
                }
            }
            var->blue.offset = 0;
            var->blue.length = 5;
            var->green.offset = 5;
            var->green.length = 6;
            var->red.offset = 11;
            var->red.length = 5;
            var->transp.offset = 0;
            var->transp.length = 0;
            colorFmt = E_DRV_FB_GOP_COLOR_RGB565;
            break;
        case 32:
            var->green.offset = 8;
            var->green.length = 8;
            var->red.offset = 16;
            var->red.length = 8;
            var->blue.offset = 0;
            var->blue.length = 8;
            var->transp.offset = 24;
            var->transp.length = 8;
            colorFmt = E_DRV_FB_GOP_COLOR_ARGB8888;
            break;
        default:
            break;
    }
    var->red.msb_right = 0;
    var->green.msb_right = 0;
    var->blue.msb_right = 0;
    var->transp.msb_right = 0;
    return colorFmt;
}

static void _fb_buf_init(struct fb_info *pinfo, unsigned long pa)
{
    HwLayerInfo_t *par = (HwLayerInfo_t *)pinfo->par;
    DRV_FB_GOP_MiuSel_e miuSel = par->eMiuSel;

    if (miuSel == E_DRV_FB_GOP_SEL_MIU0)
        pinfo->screen_base = mi_sys_Vmap(pa, pinfo->fix.smem_len, FALSE);
    else if (miuSel == E_DRV_FB_GOP_SEL_MIU1)
        pinfo->screen_base = mi_sys_Vmap(pa, pinfo->fix.smem_len, FALSE);
    else if (miuSel == E_DRV_FB_GOP_SEL_MIU2)
        pinfo->screen_base = mi_sys_Vmap(pa, pinfo->fix.smem_len, FALSE);
    FB_DBG("screen_base:%p\n", pinfo->screen_base);
    if (pinfo->screen_base)
        memset(pinfo->screen_base, 0, pinfo->fix.smem_len);
}

static void _fb_gwin_init(struct fb_info *pinfo)
{
    HwLayerInfo_t *par = (HwLayerInfo_t *)pinfo->par;
    MS_U8 u8GopIdx = par->u8GopIdx;
    MS_U8 u8GwinIdx = par->u8GwinId;
    DRV_FB_OutputColorSpace_e eOutputColorSpace = par->eOutputColorSpace;
    DRV_FB_GOP_MiuSel_e eMiuSel = par->eMiuSel;
    DRV_FB_GOP_DstType_e eGopDst = par->eGopDst;
    int curTimingWidth = par->stStretchWinInfo.u16DstWidth;
    int curTimingHeight = par->stStretchWinInfo.u16DstHeight;
    int hstart = 192;

    sstar_FB_getCurOPTiming(&curTimingWidth, &curTimingHeight, &hstart);
    sstar_FB_Init(u8GopIdx, curTimingWidth, curTimingHeight, hstart);
    sstar_FB_SetHMirror(u8GopIdx, FALSE);
    sstar_FB_SetVMirror(u8GopIdx, FALSE);
    sstar_FB_OutputColor_EX(u8GopIdx, eOutputColorSpace);
    sstar_FB_MIUSel(u8GopIdx, eMiuSel);
    sstar_FB_InitLayerSetting(hwlayer_gopIdx, hwlayer_layerIdx, FB_MAX_GOP_COUNT);
    sstar_FB_EnableTransClr_EX(u8GopIdx, E_DRV_FB_GOPTRANSCLR_FMT0, FALSE);
    sstar_FB_SetBlending(u8GopIdx, u8GwinIdx, TRUE, 0xFF);
    if (sstar_FB_SupportSetArgb1555Alpha(u8GopIdx) && par->stGwinInfo.clrType == E_DRV_FB_GOP_COLOR_ARGB1555)
    {
        sstar_FB_SetAlpha0(par->u8GopIdx, par->u8GwinId, 0xFF);
        sstar_FB_SetAlpha1(par->u8GopIdx, par->u8GwinId, 0xFF);
        par->stAlpha.u8Alpha0 = 0xFF;
        par->stAlpha.u8Alpha1 = 0xFF;
    }
    sstar_FB_EnableMultiAlpha(u8GopIdx, FALSE);
    sstar_FB_SetDst(u8GopIdx, eGopDst, FALSE);
    par->stStretchWinInfo.u16DstWidth = curTimingWidth;
    par->stStretchWinInfo.u16DstHeight = curTimingHeight;
    par->u32Hstart = hstart;
    sstar_FB_AutoSyncOPTimingON(u8GopIdx, &par->stStretchWinInfo);
}

static inline void _fb_gwin_enable(MS_U8 u8GopIdx, MS_U8 u8GwinIdx, MS_BOOL bEnable)
{
    sstar_FB_EnableGwin(u8GopIdx, u8GwinIdx, bEnable);
}

static void _fb_strewin_update(struct fb_var_screeninfo *var, MS_U8 u8GopId, MS_U16 dstX, MS_U16 dstY, MS_U16 u16DstWidth, MS_U16 u16DstHeight)
{
    sstar_FB_SetStretchWin(u8GopId, dstX, dstY, var->xres, var->yres);
    sstar_FB_SetHScale(u8GopId, TRUE, var->xres, u16DstWidth);
    sstar_FB_SetVScale(u8GopId, TRUE, var->yres, u16DstHeight);
}

static void _fb_hwcursor_init(MS_U16 timingWidth, MS_U16 timingHeight, MS_U16 hstart)
{
    MS_U8 u8GopIdx = fbHwCursorInfo->u8GopIdx;
    MS_U8 u8GwinIdx = fbHwCursorInfo->u8GwinId;
    DRV_FB_OutputColorSpace_e eOutputColorSpace = fbHwCursorInfo->eOutputColorSpace;
    DRV_FB_GOP_MiuSel_e eMiuSel = fbHwCursorInfo->eMiuSel;
    DRV_FB_GOP_DstType_e eGopDst = fbHwCursorInfo->eGopDst;
    unsigned long pa = fbHwCursorInfo->hwCursorAddr[0];
    MS_U32 length = HWCURSOR_BUF_LEN * HWCURSOR_BUF_COUNT;
    char *virAddr = NULL;

    sstar_FB_Init(u8GopIdx, timingWidth, timingHeight, hstart);
    sstar_FB_SetHMirror(u8GopIdx, FALSE);
    sstar_FB_SetVMirror(u8GopIdx, FALSE);
    sstar_FB_OutputColor_EX(u8GopIdx, eOutputColorSpace);
    sstar_FB_MIUSel(u8GopIdx, eMiuSel);
    sstar_FB_SetDst(u8GopIdx, eGopDst, FALSE);
    sstar_FB_EnableTransClr_EX(u8GopIdx, E_DRV_FB_GOPTRANSCLR_FMT0, FALSE);
    sstar_FB_SetBlending(u8GopIdx, u8GwinIdx, TRUE, 0xFF);
    sstar_FB_EnableMultiAlpha(u8GopIdx, FALSE);
    fbHwCursorInfo->stColorKey.bKeyEnable = FALSE;
    fbHwCursorInfo->stAlpha.bAlphaEnable = TRUE;
    fbHwCursorInfo->stAlpha.bAlphaChannel = FALSE;
    if (sstar_FB_SupportSetArgb1555Alpha(fbHwCursorInfo->u8GopIdx) && fbHwCursorInfo->stGwinInfo.clrType == E_DRV_FB_GOP_COLOR_ARGB1555)
    {
        sstar_FB_SetAlpha0(u8GopIdx, u8GwinIdx, 0xFF);
        sstar_FB_SetAlpha1(u8GopIdx, u8GwinIdx, 0xFF);
        fbHwCursorInfo->stAlpha.u8Alpha0 = 0xFF;
        fbHwCursorInfo->stAlpha.u8Alpha1 = 0xFF;
    }
    FB_DBG("%s:%d pa=0x%lx\n", __FUNCTION__, 1142, pa);
    if (eMiuSel == E_DRV_FB_GOP_SEL_MIU0)
        virAddr = mi_sys_Vmap(pa, length, FALSE);
    else if (eMiuSel == E_DRV_FB_GOP_SEL_MIU1)
        virAddr = mi_sys_Vmap(pa, length, FALSE);
    else if (eMiuSel == E_DRV_FB_GOP_SEL_MIU2)
        virAddr = mi_sys_Vmap(pa, length, FALSE);
    fbHwCursorInfo->hwCursorVaddr[0] = (unsigned long)virAddr;
    fbHwCursorInfo->hwCursorVaddr[1] = fbHwCursorInfo->hwCursorVaddr[0] + HWCURSOR_BUF_LEN;
    memset(virAddr, 0, length);
}

static void _fb_hwcursor_show(MS_BOOL bShow)
{
    mutex_lock(&s_cursor_proc_mutex_lock);
    if (fbHwCursorInfo && fbHwCursorInfo->bInitialized && fbHwCursorInfo->bShown)
        sstar_FB_EnableGwin(fbHwCursorInfo->u8GopIdx, fbHwCursorInfo->u8GwinId, bShow);
    mutex_unlock(&s_cursor_proc_mutex_lock);
}

static void _fb_hwcursor_deinit(void)
{
    char *virAddr = (char *)(unsigned long)fbHwCursorInfo->hwCursorVaddr[0];

    fbHwCursorInfo->bInitialized = FALSE;
    fbHwCursorInfo->u8DstbufIdx = 0;
    fbHwCursorInfo->bShown = FALSE;
    if (fbHwCursorInfo->hwCursorVaddr[0])
    {
        mi_sys_UnVmap(virAddr);
        fbHwCursorInfo->hwCursorVaddr[0] = 0;
        fbHwCursorInfo->hwCursorVaddr[1] = 0;
    }
    fbHwCursorInfo->u16HotSpotX = 0;
    fbHwCursorInfo->u16HotSpotY = 0;
    fbHwCursorInfo->u16IconHeight = 0;
    fbHwCursorInfo->u16IconWidth = 0;
    fbHwCursorInfo->u16PositionX = 0;
    fbHwCursorInfo->u16PositionY = 0;
    sstar_FB_DestroyFBInfo(fbHwCursorInfo->u8GwinId);
    memset(&fbHwCursorInfo->stStretchWinInfo, 0, sizeof(DRV_FB_StretchWinInfo_t));
    fbHwCursorInfo->stGwinInfo.u16HStart = 0;
    fbHwCursorInfo->stGwinInfo.u16HEnd = 0;
    fbHwCursorInfo->stGwinInfo.u16VStart = 0;
    fbHwCursorInfo->stGwinInfo.u16VEnd = 0;
    fbHwCursorInfo->stGwinInfo.u32Addr = 0;
    memset(&fbHwCursorInfo->stColorKey, 0, sizeof(MI_FB_ColorKey_t));
    memset(&fbHwCursorInfo->stAlpha, 0, sizeof(MI_FB_GlobalAlpha_t));
}

/* The part of the icon that lies inside the picture, and where it goes. */
static void calHwcursorInfo(MS_U16 iconWidth, MS_U16 iconHeight, MS_U16 hotSpotX, MS_U16 hotSpotY, MS_U16 positionX, MS_U16 positionY, MS_U16 osdWidth, MS_U16 osdHeight,
                            MS_U16 *retCropX, MS_U16 *retCropY, MS_U16 *retCropWidth, MS_U16 *retCropHeight, MS_U16 *gwinposX, MS_U16 *gwinposY)
{
    MS_BOOL leftEdge = (hotSpotX > positionX) ? TRUE : FALSE;
    MS_BOOL rightEdge = (hotSpotX - positionX + osdWidth < iconWidth) ? TRUE : FALSE;
    MS_BOOL topEdge = (hotSpotY > positionY) ? TRUE : FALSE;
    MS_BOOL bottomEdge = (hotSpotY - positionY + osdHeight < iconHeight) ? TRUE : FALSE;
    MS_BOOL bNeedCalCrop = leftEdge || rightEdge || topEdge || bottomEdge;

    *retCropX = 0;
    *retCropY = 0;
    *retCropWidth = ALIGN_DOWN(iconWidth, 2);
    *retCropHeight = iconHeight;
    *gwinposX = positionX - hotSpotX;
    *gwinposY = positionY - hotSpotY;
    if (bNeedCalCrop)
    {
        if (leftEdge)
        {
            *retCropX = hotSpotX - positionX;
            *retCropWidth = ALIGN_DOWN(iconWidth - (hotSpotX - positionX), 2);
            *gwinposX = 0;
        }
        if (topEdge)
        {
            *retCropY = hotSpotY - positionY;
            *retCropHeight = iconHeight - (hotSpotY - positionY);
            *gwinposY = 0;
        }
        if (rightEdge)
        {
            *retCropX = 0;
            *retCropWidth = ALIGN_DOWN(hotSpotX - positionX + osdWidth, 2);
            *gwinposX = osdWidth - *retCropWidth;
        }
        if (bottomEdge)
        {
            *retCropY = 0;
            *retCropHeight = hotSpotY - positionY + osdHeight;
            *gwinposY = osdHeight - *retCropHeight;
        }
    }
}

static int readConfile(char **data)
{
    struct file *filp;
    mm_segment_t fs;
    loff_t size;
    ssize_t ret;
    int result = 0;

    filp = filp_open(default_config_path_file, O_RDONLY, 0644);
    if (IS_ERR_OR_NULL(filp))
    {
        printk(KERN_ERR "\033[0;36m read /config/fbdev.ini failed!\n");
        return -1;
    }
    fs = get_fs();
    set_fs(KERNEL_DS);
    size = filp->f_op->llseek(filp, 0, SEEK_END);
    *data = kzalloc(size + 1, GFP_KERNEL);
if (IS_ERR_OR_NULL(*data))
{
printk(KERN_ERR "Can not allocate buffer for conf file!\n");
if (*data)
kfree(*data);
result = -1;
goto out;
}
filp->f_op->llseek(filp, 0, SEEK_SET);
ret = vfs_read(filp, *data, size, &filp->f_pos);
if (ret != size)
{
printk(KERN_ERR "fs_read return ret=%zu, But real size=%lld\n", ret, size);
if (*data)
kfree(*data);
result = -1;
goto out;
}
out:
set_fs(fs);
filp_close(filp, NULL);
return result;
}

static void set_fb_bitfield(MI_FB_ColorFmt_e eColorFmt, struct fb_var_screeninfo *var)
{
    switch (eColorFmt)
    {
        case E_MI_FB_COLOR_FMT_RGB565:
            var->blue.offset = 0;
            var->blue.length = 5;
            var->green.offset = 5;
            var->green.length = 6;
            var->red.offset = 11;
            var->red.length = 5;
            var->transp.offset = 0;
            var->transp.length = 0;
            break;
        case E_MI_FB_COLOR_FMT_ARGB4444:
            var->blue.offset = 0;
            var->blue.length = 4;
            var->green.offset = 4;
            var->green.length = 4;
            var->red.offset = 8;
            var->red.length = 4;
            var->transp.offset = 12;
            var->transp.length = 4;
            break;
        case E_MI_FB_COLOR_FMT_I8:
        case E_MI_FB_COLOR_FMT_YUV422:
            var->blue.offset = 0;
            var->blue.length = eColorFmt == E_MI_FB_COLOR_FMT_I8 ? 8 : 16;
            var->green.offset = 0;
            var->green.length = var->blue.length;
            var->red.offset = 0;
            var->red.length = var->blue.length;
            var->transp.offset = 0;
            var->transp.length = 0;
            break;
        case E_MI_FB_COLOR_FMT_ARGB8888:
            var->red.offset = 16;
            var->red.length = 8;
            var->green.offset = 8;
            var->green.length = 8;
            var->blue.offset = 0;
            var->blue.length = 8;
            var->transp.offset = 24;
            var->transp.length = 8;
            break;
        case E_MI_FB_COLOR_FMT_ARGB1555:
            var->blue.offset = 0;
            var->blue.length = 5;
            var->green.offset = 5;
            var->green.length = 5;
            var->red.offset = 10;
            var->red.length = 5;
            var->transp.offset = 15;
            var->transp.length = 1;
            break;
        default:
            FB_DBG("set_fb_bitfield colorFmt=%d \n", eColorFmt);
            break;
    }
}

static inline u16 getBufferCount(u32 fbLength, u16 width, u16 height, u16 bpx)
{
    u16 bufferCount = 0;
    u32 bufferSize = width * height * bpx;

    bufferCount = min_t(u32, fbLength / bufferSize, FB_MAX_BUFFER_COUNT);
    return bufferCount;
}

static void restoreFbInfo(struct fb_info *pinfo)
{
    HwLayerInfo_t *par = (HwLayerInfo_t *)pinfo->par;
    int fbIdx = pinfo->node - first_fb_node;
    MS_U16 bpx;
    u16 bufferCount;

    memcpy(par, &fbHwlayerInfos[fbIdx], sizeof(HwLayerInfo_t));
    pinfo->var.xres = par->stGwinInfo.u16HEnd;
    pinfo->var.yres = par->stGwinInfo.u16VEnd;
    pinfo->var.xres_virtual = pinfo->var.xres;
    bpx = sstar_FB_GetBpp(par->stGwinInfo.clrType);
    bufferCount = getBufferCount(pinfo->fix.smem_len, pinfo->var.xres, pinfo->var.yres, bpx);
    pinfo->var.yres_virtual = pinfo->var.yres * bufferCount;
    pinfo->var.xoffset = 0;
    pinfo->var.yoffset = 0;
    pinfo->var.activate = FB_ACTIVATE_NOW;
    pinfo->var.bits_per_pixel = bpx * 8;
    set_fb_bitfield((MI_FB_ColorFmt_e)par->stGwinInfo.clrType, &pinfo->var);
    pinfo->var.height = -1;
    pinfo->var.width = -1;
    pinfo->var.grayscale = 0;
    pinfo->var.pixclock = 8037;
    pinfo->var.left_margin = 64;
    pinfo->var.right_margin = 64;
    pinfo->var.upper_margin = 32;
    pinfo->var.lower_margin = 32;
    pinfo->var.hsync_len = 64;
    pinfo->var.vsync_len = 2;
    pinfo->var.vmode = FB_VMODE_NONINTERLACED;
    pinfo->fix.line_length = par->stGwinInfo.u16Pitch;
    pinfo->fix.visual = par->stGwinInfo.clrType == E_DRV_FB_GOP_COLOR_I8 ? FB_VISUAL_PSEUDOCOLOR : FB_VISUAL_TRUECOLOR;
}

/* An empty text for a missing key: the number parsers refuse it. */
static const char *required_key_value(IniSectionNode *section, const char *name)
{
    const char *value = get_key_value(section, name);

    if (!value)
    {
        printk(KERN_ERR "fbdev.ini: %s is missing\n", name);
        value = "";
    }
    return value;
}

static int parse_hwcursorInfo(IniSectionNode *fbCursorSection)
{
    const char *gopId;
    const char *gwinId;
    const char *gopDst;
    const char *gwinFmt;
    const char *outputColorSpace;
    u8 u8GopDst, u8GwinFmt, u8OutputColor;
    const MI_SYSCFG_MmapInfo_t *pstMmapInfo = NULL;
    const char *mmapName;

    gopId = required_key_value(fbCursorSection, "FB_HWLAYER_ID");
    if (kstrtou8(gopId, 10, &fbHwCursorInfo->u8GopIdx))
        return -1;
    gwinId = required_key_value(fbCursorSection, "FB_HWWIN_ID");
    if (kstrtou8(gwinId, 10, &fbHwCursorInfo->u8GwinId))
        return -1;
    gopDst = required_key_value(fbCursorSection, "FB_HWLAYER_DST");
    if (kstrtou8(gopDst, 10, &u8GopDst))
        return -1;
    fbHwCursorInfo->eGopDst = u8GopDst;
    gwinFmt = required_key_value(fbCursorSection, "FB_HWWIN_FORMAT");
    if (kstrtou8(gwinFmt, 10, &u8GwinFmt))
        return -1;
    fbHwCursorInfo->stGwinInfo.clrType = u8GwinFmt;
    mmapName = get_key_value(fbCursorSection, "FB_MMAP_NAME");
    if (mmapName)
    {
        MI_SYSCFG_GetMmapInfo(mmapName, &pstMmapInfo);
        if (pstMmapInfo)
        {
            fbHwCursorInfo->hwCursorAddr[0] = pstMmapInfo->u32Addr;
            fbHwCursorInfo->hwCursorAddr[1] = pstMmapInfo->u32Addr + HWCURSOR_BUF_LEN;
            fbHwCursorInfo->eMiuSel = pstMmapInfo->u8MiuNo;
            FB_DBG("parse_hwcursorInfo use %s in mmap.ini to store cursor icon!\n", mmapName);
        }
        else
            FB_DBG("Can not find %s section in mmap.ini,use default setting\n", mmapName);
    }
    else
        FB_DBG("\033[0;36m parse_hwcursorInfo did not config memory in fbdev.ini,Use OSD Bottom to store cursor Icon! \033[m \n");
    fbHwCursorInfo->stGwinInfo.u16Pitch = HWCURSOR_PITCH;
    outputColorSpace = required_key_value(fbCursorSection, "FB_HWLAYER_OUTPUTCOLOR");
    if (kstrtou8(outputColorSpace, 10, &u8OutputColor))
        return -1;
    fbHwCursorInfo->eOutputColorSpace = u8OutputColor;
    fbHwCursorInfo->u8DstbufIdx = 0;
    fbHwCursorInfo->bInitialized = FALSE;
    fbHwCursorInfo->bShown = FALSE;
    fbHwCursorInfo->stColorKey.bKeyEnable = FALSE;
    fbHwCursorInfo->stAlpha.bAlphaEnable = TRUE;
    fbHwCursorInfo->stAlpha.bAlphaChannel = FALSE;
    return 0;
}

static void setHwcursrPhyAddr(void)
{
    u32 u32PhyAddr;

    if (fbHwCursorInfo->hwCursorAddr[0] == 0)
    {
        if (sstar_fb_fix_infos)
        {
            u32PhyAddr = sstar_fb_fix_infos[0].smem_start + sstar_fb_fix_infos[0].smem_len;
            fbHwCursorInfo->hwCursorAddr[0] = u32PhyAddr - HWCURSOR_BUF_LEN * HWCURSOR_BUF_COUNT;
            fbHwCursorInfo->hwCursorAddr[1] = u32PhyAddr - HWCURSOR_BUF_LEN;
            if (fbHwCursorInfo->hwCursorAddr[0] > 0x80000000)
                fbHwCursorInfo->eMiuSel = E_DRV_FB_GOP_SEL_MIU1;
            else
                fbHwCursorInfo->eMiuSel = E_DRV_FB_GOP_SEL_MIU0;
        }
        else
            FB_DBG("setHwcursrPhyAddr failed because did not init osdinfo yet!\n");
    }
    else
        FB_DBG("setHwcursrPhyAddr hwcursor phyaddr has been set!\n");
}

static int parse_hwLayerInfo(IniSectionNode *hwLayerInfo, int seq, MI_BOOL bSupportHwCursor)
{
    const char *gopId;
    const char *gwinId;
    const char *gopDst;
    const char *gwinFmt;
    const char *outputColorSpace;
    const char *fbWidth;
    const char *fbHeight;
    const char *timingWidth;
    const char *timingHeight;
    const char *fbLen;
    u8 u8GopDst, u8GwinFmt, u8OutputColor;
    u16 u16FbWidth, u16FbHeight;
    u16 u16TimingWidth, u16TimingHeight;
    MS_U16 bpx;
    const MI_SYSCFG_MmapInfo_t *pstMmapInfo = NULL;
    const char *mmapName;
    char strId[16] = {0};
    u16 bufferCount;

    snprintf(strId, sizeof(strId), "MStar FB%d", seq);
    gopId = required_key_value(hwLayerInfo, "FB_HWLAYER_ID");
    if (kstrtou8(gopId, 10, &fbHwlayerInfos[seq].u8GopIdx))
        return -1;
    gwinId = required_key_value(hwLayerInfo, "FB_HWWIN_ID");
    if (kstrtou8(gwinId, 10, &fbHwlayerInfos[seq].u8GwinId))
        return -1;
    gopDst = required_key_value(hwLayerInfo, "FB_HWLAYER_DST");
    if (kstrtou8(gopDst, 10, &u8GopDst))
        return -1;
    fbHwlayerInfos[seq].eGopDst = u8GopDst;
    gwinFmt = required_key_value(hwLayerInfo, "FB_HWWIN_FORMAT");
    if (kstrtou8(gwinFmt, 10, &u8GwinFmt))
        return -1;
    fbHwlayerInfos[seq].stGwinInfo.clrType = u8GwinFmt;
    bpx = sstar_FB_GetBpp(u8GwinFmt);
    outputColorSpace = required_key_value(hwLayerInfo, "FB_HWLAYER_OUTPUTCOLOR");
    if (kstrtou8(outputColorSpace, 10, &u8OutputColor))
        return -1;
    fbHwlayerInfos[seq].eOutputColorSpace = u8OutputColor;
    fbWidth = required_key_value(hwLayerInfo, "FB_WIDTH");
    if (kstrtou16(fbWidth, 10, &u16FbWidth))
        return -1;
    u16FbWidth = (u16FbWidth >> 1) << 1;
    fbHwlayerInfos[seq].stGwinInfo.u16HStart = 0;
    fbHwlayerInfos[seq].stGwinInfo.u16HEnd = u16FbWidth;
    fbHeight = required_key_value(hwLayerInfo, "FB_HEIGHT");
    if (kstrtou16(fbHeight, 10, &u16FbHeight))
        return -1;
    fbHwlayerInfos[seq].stGwinInfo.u16VEnd = u16FbHeight;
    fbHwlayerInfos[seq].stGwinInfo.u16Pitch = u16FbWidth * bpx;
    fbLen = get_key_value(hwLayerInfo, "FB_BUFFER_LEN");
    fbHwlayerInfos[seq].stStretchWinInfo.u16Xpos = 0;
    fbHwlayerInfos[seq].stStretchWinInfo.u16Ypos = 0;
    fbHwlayerInfos[seq].stStretchWinInfo.u16SrcWidth = u16FbWidth;
    fbHwlayerInfos[seq].stStretchWinInfo.u16SrcHeight = u16FbHeight;
    timingWidth = required_key_value(hwLayerInfo, "FB_TIMMING_WIDTH");
    if (kstrtou16(timingWidth, 10, &u16TimingWidth))
        return -1;
    fbHwlayerInfos[seq].stStretchWinInfo.u16DstWidth = u16TimingWidth;
    timingHeight = required_key_value(hwLayerInfo, "FB_TIMMING_HEIGHT");
    if (kstrtou16(timingHeight, 10, &u16TimingHeight))
        return -1;
    fbHwlayerInfos[seq].stStretchWinInfo.u16DstHeight = u16TimingHeight;
    mmapName = get_key_value(hwLayerInfo, "FB_MMAP_NAME");
    if (mmapName)
        MI_SYSCFG_GetMmapInfo(mmapName, &pstMmapInfo);
    if (pstMmapInfo)
    {
        fbHwlayerInfos[seq].phyAddr = pstMmapInfo->u32Addr;
        fbHwlayerInfos[seq].eMiuSel = pstMmapInfo->u8MiuNo;
        sstar_fb_fix_infos[seq].smem_len = pstMmapInfo->u32Size;
    }
    else
    {
        if (fbLen)
        {
            if (kstrtouint(fbLen, 10, &sstar_fb_fix_infos[seq].smem_len))
                return -1;
            sstar_fb_fix_infos[seq].smem_len *= 1024;
        }
        else
            sstar_fb_fix_infos[seq].smem_len = FB_BUFFER_LEN_DFT;
        if (seq == 0)
            sstar_fb_fix_infos[seq].smem_len += bSupportHwCursor * HWCURSOR_BUF_LEN * HWCURSOR_BUF_COUNT;
        FB_DBG("fb%d parse_hwLayerInfo can not find mmap %s, alloc fb buffer from mma = %d\n", seq, mmapName, sstar_fb_fix_infos[seq].smem_len);
        if (mi_sys_MMA_Alloc(NULL, "fb_device", sstar_fb_fix_infos[seq].smem_len, &fbHwlayerInfos[seq].phyAddr))
        {
            FB_DBG("fb%d parse_hwLayerInfo fail can not allocate memory\n", seq);
            return -1;
        }
        fbHwlayerInfos[seq].bMmaAlloc = TRUE;
        fbHwlayerInfos[seq].eMiuSel = fbHwlayerInfos[seq].phyAddr >= 0x80000000 ? E_DRV_FB_GOP_SEL_MIU1 : E_DRV_FB_GOP_SEL_MIU0;
    }
    fbHwlayerInfos[seq].bShown = FALSE;
    fbHwlayerInfos[seq].stColorKey.bKeyEnable = FALSE;
    fbHwlayerInfos[seq].stAlpha.bAlphaEnable = TRUE;
    fbHwlayerInfos[seq].stAlpha.bAlphaChannel = FALSE;

    memcpy(sstar_fb_fix_infos[seq].id, strId, strlen(strId));
    sstar_fb_fix_infos[seq].type = FB_TYPE_PACKED_PIXELS;
    sstar_fb_fix_infos[seq].visual = FB_VISUAL_TRUECOLOR;
    sstar_fb_fix_infos[seq].xpanstep = 1;
    sstar_fb_fix_infos[seq].ypanstep = 1;
    sstar_fb_fix_infos[seq].ywrapstep = 1;
    sstar_fb_fix_infos[seq].line_length = fbHwlayerInfos[seq].stGwinInfo.u16Pitch;
    sstar_fb_fix_infos[seq].accel = FB_ACCEL_NONE;
    sstar_fb_fix_infos[seq].mmio_start = 0x8000000;
    sstar_fb_fix_infos[seq].mmio_len = 0x10000000;
    sstar_fb_fix_infos[seq].smem_start = fbHwlayerInfos[seq].phyAddr;

    sstar_fb_var_infos[seq].xres = u16FbWidth;
    sstar_fb_var_infos[seq].yres = u16FbHeight;
    sstar_fb_var_infos[seq].xres_virtual = sstar_fb_var_infos[seq].xres;
    bufferCount = getBufferCount(sstar_fb_fix_infos[seq].smem_len, u16FbWidth, u16FbHeight, bpx);
    sstar_fb_var_infos[seq].yres_virtual = u16FbHeight * bufferCount;
    FB_DBG("fb%d parse_hwLayerInfo buffercount=%d,sstar_fb_var_infos[seq].yres_virtual=%d\n", seq, bufferCount, sstar_fb_var_infos[seq].yres_virtual);
    sstar_fb_var_infos[seq].activate = FB_ACTIVATE_NOW;
    sstar_fb_var_infos[seq].bits_per_pixel = bpx * 8;
    set_fb_bitfield(u8GwinFmt, &sstar_fb_var_infos[seq]);
    sstar_fb_var_infos[seq].height = -1;
    sstar_fb_var_infos[seq].width = -1;
    sstar_fb_var_infos[seq].grayscale = 0;
    sstar_fb_var_infos[seq].pixclock = 8037;
    sstar_fb_var_infos[seq].left_margin = 64;
    sstar_fb_var_infos[seq].right_margin = 64;
    sstar_fb_var_infos[seq].upper_margin = 32;
    sstar_fb_var_infos[seq].lower_margin = 32;
    sstar_fb_var_infos[seq].hsync_len = 64;
    sstar_fb_var_infos[seq].vsync_len = 2;
    sstar_fb_var_infos[seq].vmode = FB_VMODE_NONINTERLACED;
    return 0;
}

static void _fb_free_mem(void)
{
    int i;

    for (i = 0; i < numFbHwlayer; i++)
    {
        if (fbHwlayerInfos[i].bMmaAlloc)
            mi_sys_MMA_Free(fbHwlayerInfos[i].phyAddr);
    }
}

static void calHwLayerCount(IniSectionNode *root, IniSectionNode *node, const char *name)
{
    if (!strcmp(name, hwlayer_section_name))
        numFbHwlayer++;
}

static int parse_hwLayerZorder(IniSectionNode *fbLayerZorderSection)
{
    const char *gopIdx;
    u32 u32GopIdx = 0;
    int i;
    char layerId[14] = {0};

    for (i = 0; i < FB_MAX_GOP_COUNT; i++)
    {
        snprintf(layerId, sizeof(layerId), "LAYER_ZORDER%d", i);
        gopIdx = required_key_value(fbLayerZorderSection, layerId);
        if (kstrtouint(gopIdx, 10, &u32GopIdx))
            return -1;
        hwlayer_gopIdx[i] = u32GopIdx;
        hwlayer_layerIdx[i] = i;
        FB_DBG("%s:%d hwlayer_gopIdx[%d]=%d,hwlayer_layerIdx[%d]=%d\n", __FUNCTION__, 1668, i, hwlayer_gopIdx[i], i, hwlayer_layerIdx[i]);
    }
    return 0;
}

static int sstar_fb_probe(struct device *dev)
{
    struct fb_info *pinfo = NULL;
    struct fb_info **pFbInfos = NULL;
    struct fb_info *pCurrentFbInfo = NULL;
    int retval = 0;
    IniSectionNode *root = NULL;
    IniSectionNode *fbCursorSection = NULL;
    IniSectionNode *fbDevSection = NULL;
    IniSectionNode *fbLayerZorderSection = NULL;
    char *contents;
    int i, j;
    int ret;
    MI_BOOL bSupportHwCursor = FALSE;

    if (!dev)
    {
        printk("ERROR: in sstar_fb_prob: dev is NULL pointer \r\n");
        return -ENOTTY;
    }
    ret = readConfile(&contents);
    if (ret < 0)
    {
        printk(KERN_ERR "ERROR: in sstar_fb_prob: read fbdev.ini failed\n");
        return -1;
    }
    ret = alloc_and_init_ini_tree(&root, contents);
    if (ret)
    {
        retval = -1;
        goto failed;
    }
    dump_ini(root);
    fbCursorSection = get_section(root, "FB_CURSOR");
    if (fbCursorSection)
    {
        fbHwCursorInfo = kzalloc(sizeof(HwCursorInfo_t), GFP_KERNEL);
        if (IS_ERR_OR_NULL(fbHwCursorInfo))
        {
            printk(KERN_ERR "allocate memroy for HwCursorInfo_t failed!\n");
            retval = -1;
            goto failed;
        }
        parse_hwcursorInfo(fbCursorSection);
        bSupportHwCursor = TRUE;
    }
    fbLayerZorderSection = get_section(root, "LAYER_ZORDER");
    if (fbLayerZorderSection)
        parse_hwLayerZorder(fbLayerZorderSection);
    foreach_section(root, calHwLayerCount);
    FB_DBG("Mstar frame buffer device,numFbHwlayer:%d\n", numFbHwlayer);
    if (numFbHwlayer > 0)
    {
        fbHwlayerInfos = kzalloc(sizeof(HwLayerInfo_t) * numFbHwlayer, GFP_KERNEL);
        if (IS_ERR_OR_NULL(fbHwlayerInfos))
        {
            printk(KERN_ERR "allocate memory for HwLayerInfo_t failed!\n");
            retval = -1;
            goto failed;
        }
        sstar_fb_fix_infos = kzalloc(sizeof(struct fb_fix_screeninfo) * numFbHwlayer, GFP_KERNEL);
        if (IS_ERR_OR_NULL(sstar_fb_fix_infos))
        {
            printk(KERN_ERR "allocate memory for sstar_fb_fix_infos failed!\n");
            retval = -1;
            goto failed;
        }
        sstar_fb_var_infos = kzalloc(sizeof(struct fb_var_screeninfo) * numFbHwlayer, GFP_KERNEL);
        if (IS_ERR_OR_NULL(sstar_fb_var_infos))
        {
            printk(KERN_ERR "allocate memory for sstar_fb_var_infos failed!\n");
            retval = -1;
            goto failed;
        }
        pFbInfos = kzalloc(sizeof(struct fb_info *) * numFbHwlayer, GFP_KERNEL);
        if (IS_ERR_OR_NULL(pFbInfos))
        {
            printk(KERN_ERR "allocate memory for pFbInfos failed!\n");
            retval = -1;
            goto failed;
        }
        fbDevSection = get_section(root, hwlayer_section_name);
        for (i = 0; i < numFbHwlayer; i++)
        {
            ret = parse_hwLayerInfo(fbDevSection, i, bSupportHwCursor);
            if (ret)
            {
                retval = -1;
                goto failed;
            }
            fbDevSection = fbDevSection->next;
        }
        if (fbHwCursorInfo)
            setHwcursrPhyAddr();
        for (i = 0; i < numFbHwlayer; i++)
        {
            pinfo = framebuffer_alloc(sizeof(HwLayerInfo_t), dev);
            if (!pinfo)
            {
                printk(KERN_ERR "framebuffer_alloc:%d failed!\n", i);
                retval = -1;
                break;
            }
            pinfo->fbops = &sstar_fb_ops;
            pinfo->var = sstar_fb_var_infos[i];
            pinfo->fix = sstar_fb_fix_infos[i];
            pinfo->pseudo_palette = fbHwlayerInfos[i].pseudo_palette;
            memcpy(pinfo->par, &fbHwlayerInfos[i], sizeof(HwLayerInfo_t));
            pinfo->flags = FBINFO_DEFAULT;
            pFbInfos[i] = pinfo;
        }
        if (i < numFbHwlayer)
        {
            for (j = 0; j < i; j++)
                framebuffer_release(pFbInfos[j]);
            goto failed;
        }
        for (i = 0; i < numFbHwlayer; i++)
        {
            retval = fb_alloc_cmap(&pFbInfos[i]->cmap, 256, 0);
            if (retval < 0)
            {
                printk(KERN_ERR "fb_alloc_cmap:%d failed!\n", i);
                break;
            }
        }
        if (i < numFbHwlayer)
        {
            for (j = 0; j < i; j++)
                fb_dealloc_cmap(&pFbInfos[j]->cmap);
            for (j = 0; j < numFbHwlayer; j++)
                framebuffer_release(pFbInfos[j]);
            goto failed;
        }
        for (i = 0; i < numFbHwlayer; i++)
        {
            retval = register_framebuffer(pFbInfos[i]);
            if (retval < 0)
            {
                printk(KERN_ERR "register_framebuffer:%d failed!\n", i);
                break;
            }
        }
        if (i < numFbHwlayer)
        {
            for (j = 0; j < i; j++)
                unregister_framebuffer(pFbInfos[j]);
            for (j = 0; j < numFbHwlayer; j++)
            {
                pCurrentFbInfo = pFbInfos[j];
                fb_dealloc_cmap(&pCurrentFbInfo->cmap);
                framebuffer_release(pCurrentFbInfo);
            }
            goto failed;
        }
        dev_set_drvdata(dev, pFbInfos);
        first_fb_node = pFbInfos[0]->node;
        sstar_FB_InitContext();
        MI_Moduledev_RegisterDev();
        FB_DBG("fb%d: Mstar frame buffer device\n", pFbInfos[0]->node);
    }
failed:
    if (retval < 0)
    {
        if (fbHwCursorInfo)
        {
            kfree(fbHwCursorInfo);
            fbHwCursorInfo = NULL;
        }
        if (fbHwlayerInfos)
        {
            _fb_free_mem();
            kfree(fbHwlayerInfos);
            fbHwlayerInfos = NULL;
        }
        if (pFbInfos)
            kfree(pFbInfos);
    }
    if (sstar_fb_fix_infos)
    {
        kfree(sstar_fb_fix_infos);
        sstar_fb_fix_infos = NULL;
    }
    if (sstar_fb_var_infos)
    {
        kfree(sstar_fb_var_infos);
        sstar_fb_var_infos = NULL;
    }
    release_ini_tree(root);
    kfree(contents);
    return retval;
}

static int sstar_fb_remove(struct device *dev)
{
    struct fb_info **pinfo;
    int i;

    if (!dev)
    {
        printk("ERROR: sstar_fb_remove: dev is NULL pointer \n");
        return -ENOTTY;
    }
    for (i = 0; i < numFbHwlayer; i++)
    {
        _fb_gwin_enable(fbHwlayerInfos[i].u8GopIdx, fbHwlayerInfos[i].u8GwinId, FALSE);
        fbHwlayerInfos[i].bShown = FALSE;
    }
    pinfo = dev_get_drvdata(dev);
    for (i = 0; i < numFbHwlayer; i++)
    {
        FB_DBG("%s:%d unregister and release fb:%d\n", __FUNCTION__, 1885, pinfo[i]->node);
        unregister_framebuffer(pinfo[i]);
        fb_dealloc_cmap(&pinfo[i]->cmap);
        framebuffer_release(pinfo[i]);
    }
    if (fbHwCursorInfo)
    {
        _fb_hwcursor_show(FALSE);
        _fb_hwcursor_deinit();
        kfree(fbHwCursorInfo);
        fbHwCursorInfo = NULL;
    }
    if (fbHwlayerInfos)
    {
        _fb_free_mem();
        kfree(fbHwlayerInfos);
        fbHwlayerInfos = NULL;
    }
    if (sstar_fb_fix_infos)
    {
        kfree(sstar_fb_fix_infos);
        sstar_fb_fix_infos = NULL;
    }
    if (sstar_fb_var_infos)
    {
        kfree(sstar_fb_var_infos);
        sstar_fb_var_infos = NULL;
    }
    if (pinfo)
        kfree(pinfo);
    dev_set_drvdata(dev, NULL);
    if (gFbdevHdl)
        mi_sys_UnRegisterDev(gFbdevHdl);
    return 0;
}

static int sstar_fb_open(struct fb_info *info, int user)
{
    HwLayerInfo_t *par = (HwLayerInfo_t *)info->par;

    if (user)
    {
        if (par->ref_count == 0 && info->fix.smem_start)
        {
            FB_DBG("sstar_fb_open fb:%d info->fix.smem_start = 0x%lx,user=%d\n", info->node, info->fix.smem_start, user);
            restoreFbInfo(info);
            _fb_buf_init(info, info->fix.smem_start);
            _fb_gwin_init(info);
            if (sstar_fb_check_var(&info->var, info))
                return -1;
            _fb_strewin_update(&info->var, par->u8GopIdx, 0, 0, par->stStretchWinInfo.u16DstWidth, par->stStretchWinInfo.u16DstHeight);
            sstar_FB_CreateFBInfo(par->u8GopIdx, par->u8GwinId, info->var.xres, info->var.yres, par->stGwinInfo.clrType, info->fix.line_length, info->fix.smem_start);
            _fb_gwin_enable(par->u8GopIdx, par->u8GwinId, TRUE);
            _fb_hwcursor_show(TRUE);
            par->bShown = TRUE;
        }
        par->ref_count++;
    }
    else
        FB_DBG("sstar_fb_open fb:%d user=%d\n", info->node, user);
    return 0;
}

static int sstar_fb_release(struct fb_info *info, int user)
{
    HwLayerInfo_t *par = (HwLayerInfo_t *)info->par;

    if (user)
    {
        FB_DBG("sstar_fb_release fb:%d user=%d,par->ref_count=%d\n", info->node, user, par->ref_count);
        if (par->ref_count == 0)
            return -EINVAL;
        if (par->ref_count == 1)
        {
            if (info->screen_base)
            {
                mi_sys_UnVmap(info->screen_base);
                info->screen_base = NULL;
            }
            sstar_FB_AutoSyncOPTimingOFF(par->u8GopIdx);
            _fb_hwcursor_show(FALSE);
        }
        par->ref_count--;
    }
    else
        FB_DBG("sstar_fb_release fb:%d user=%d", info->node, user);
    return 0;
}

static int sstar_fb_mmap(struct fb_info *pinfo, struct vm_area_struct *vma)
{
    size_t size;
    HwLayerInfo_t *par;
    DRV_FB_GOP_MiuSel_e emiuSel;

    if (!pinfo)
    {
        printk("ERROR: sstar_fb_mmap, pinfo is NULL pointer !\n");
        return -ENOTTY;
    }
    if (!vma)
    {
        printk("ERROR: sstar_fb_mmap, vma is NULL pointer !\n");
        return -ENOTTY;
    }
    if (!pinfo->fix.smem_start)
    {
        printk("ERROR: sstar_fb_mmap, physical addr is NULL pointer !\n");
        return -ENOTTY;
    }
    size = vma->vm_end - vma->vm_start;
    if (size > PAGE_ALIGN(pinfo->fix.smem_len))
        return -EINVAL;
    par = (HwLayerInfo_t *)pinfo->par;
    emiuSel = par->eMiuSel;
    if (emiuSel == E_DRV_FB_GOP_SEL_MIU0)
        vma->vm_pgoff = (pinfo->fix.smem_start + FB_MIU1_BUS_BASE) >> PAGE_SHIFT;
    else if (emiuSel == E_DRV_FB_GOP_SEL_MIU1)
        vma->vm_pgoff = (pinfo->fix.smem_start + FB_MIU1_BUS_BASE) >> PAGE_SHIFT;
    FB_DBG("sstar_fb_mmap vma->vm_start=%x\n vma->vm_end=%x\n vma->vm_pgoff =%x\n", (unsigned int)vma->vm_start, (unsigned int)vma->vm_end, (unsigned int)vma->vm_pgoff);
    vma->vm_page_prot = pgprot_noncached(vma->vm_page_prot);
    if (remap_pfn_range(vma, vma->vm_start, vma->vm_pgoff, size, vma->vm_page_prot))
        return -EAGAIN;
    return 0;
}

static int sstar_fb_ioctl(struct fb_info *pinfo, MS_U32 u32Cmd, unsigned long u32Arg)
{
    int retval = 0;
    unsigned int dir;
    HwLayerInfo_t *par = (HwLayerInfo_t *)pinfo->par;
    int curTimingWidth = 1920;
    int curTimingHeight = 1080;
    int hstart = 192;
    MS_U8 gopId = par->u8GopIdx;
    MS_U8 gwinId = par->u8GwinId;
    DRV_FB_GOP_ColorFmt_e currentFmt = par->stGwinInfo.clrType;
    MS_U16 stretchWinXpos = par->stStretchWinInfo.u16Xpos;
    MS_U16 stretchWinYpos = par->stStretchWinInfo.u16Ypos;
    MS_U16 stretchWinSrcWidth = par->stStretchWinInfo.u16SrcWidth;
    MS_U16 stretchWinSrcHeight = par->stStretchWinInfo.u16SrcHeight;
    MS_U16 stretchWinDstWidth = par->stStretchWinInfo.u16DstWidth;
    MS_U16 stretchWinDstHeight = par->stStretchWinInfo.u16DstHeight;
    int i;
    MS_U16 bpx;
    MS_U32 lineLength;
    union
    {
        MI_FB_Rectangle_t dispRegion;
        MI_FB_GlobalAlpha_t alpahInfo;
        MI_FB_GlobalAlphaInvert_t alphaInvInfo;
        MI_FB_ColorKey_t colorKeyInfo;
        MI_FB_DisplayLayerAttr_t dispLayerAttr;
        MI_FB_CursorAttr_t hwcursorAttr;
        MS_BOOL bShown;
    } data;
    MS_BOOL bAlphaInvert = FALSE;
    MS_U8 u8SetAlpha;

    sstar_FB_getCurOPTiming(&curTimingWidth, &curTimingHeight, &hstart);
    if (_IOC_TYPE(u32Cmd) != FB_IOC_MAGIC)
        return -ENOTTY;
    if (_IOC_SIZE(u32Cmd) > sizeof(data))
        return -EINVAL;
    dir = _IOC_DIR(u32Cmd);
    if ((dir & _IOC_WRITE) && u32Cmd != FBIO_WAITFORVSYNC)
    {
        if (copy_from_user(&data, (void __user *)u32Arg, _IOC_SIZE(u32Cmd)))
            return -EFAULT;
    }
    if (!fbHwCursorInfo && (u32Cmd == FBIOGET_CURSOR_ATTRIBUTE || u32Cmd == FBIOSET_CURSOR_ATTRIBUTE))
        return -EINVAL;
    switch (u32Cmd)
    {
        case FBIO_WAITFORVSYNC:
        {
            typeof(sstar_FB_WaitForVsync) *pfnWaitForVsync = sstar_FB_WaitForVsync;

            if (pfnWaitForVsync)
                pfnWaitForVsync();
            else
                retval = -1;
            break;
        }
        case FBIOGET_SCREEN_LOCATION:
        {
            data.dispRegion.u16Xpos = stretchWinXpos;
            data.dispRegion.u16Ypos = stretchWinYpos;
            data.dispRegion.u16Width = stretchWinDstWidth;
            data.dispRegion.u16Height = stretchWinDstHeight;
            retval = copy_to_user((void __user *)u32Arg, &data, sizeof(MI_FB_Rectangle_t));
            break;
        }
        case FBIOSET_SCREEN_LOCATION:
        {
            MS_BOOL xPosEqual = data.dispRegion.u16Xpos == stretchWinXpos ? TRUE : FALSE;
            MS_BOOL yPosEqual = data.dispRegion.u16Ypos == stretchWinYpos ? TRUE : FALSE;
            MS_BOOL widthEqual = data.dispRegion.u16Width == stretchWinDstWidth ? TRUE : FALSE;
            MS_BOOL heightEqual = data.dispRegion.u16Height == stretchWinDstHeight ? TRUE : FALSE;

            if (xPosEqual && yPosEqual && widthEqual && heightEqual)
                return 0;
            if (stretchWinSrcWidth > data.dispRegion.u16Width || stretchWinSrcHeight > data.dispRegion.u16Height)
            {
                FB_DBG("fb%d FBIOSET_SCREEN_LOCATION parameter is invalid srcSize[%d,%d] is larger than destSize[%d,%d]\n", pinfo->node, stretchWinSrcWidth, stretchWinSrcHeight,
                       data.dispRegion.u16Width, data.dispRegion.u16Height);
                return -EINVAL;
            }
            if (data.dispRegion.u16Xpos + data.dispRegion.u16Width > curTimingWidth)
            {
                FB_DBG("fb%d FBIOSET_SCREEN_LOCATION param is invalid the sum of xpos and width: %d should not  larger than current timming width: %d\n", pinfo->node,
                       data.dispRegion.u16Xpos + data.dispRegion.u16Width, curTimingWidth);
                return -EINVAL;
            }
            if (data.dispRegion.u16Ypos + data.dispRegion.u16Height > curTimingHeight)
            {
                FB_DBG("fb%d FBIOSET_SCREEN_LOCATION param is invalid the sum of ypos and height: %d should not  larger than current timming height: %d\n", pinfo->node,
                       data.dispRegion.u16Ypos + data.dispRegion.u16Height, curTimingHeight);
                return -EINVAL;
            }
            sstar_FB_AutoSyncOPTimingOFF(gopId); /* or the next vsync takes the window back */
            sstar_FB_BeginTransaction(gopId);
            _fb_strewin_update(&pinfo->var, gopId, data.dispRegion.u16Xpos, data.dispRegion.u16Ypos, data.dispRegion.u16Width, data.dispRegion.u16Height);
            sstar_FB_EndTransaction(gopId);
            par->stStretchWinInfo.u16Xpos = data.dispRegion.u16Xpos;
            par->stStretchWinInfo.u16Ypos = data.dispRegion.u16Ypos;
            par->stStretchWinInfo.u16DstWidth = data.dispRegion.u16Width;
            par->stStretchWinInfo.u16DstHeight = data.dispRegion.u16Height;
            break;
        }
        case FBIOGET_SHOW:
        {
            retval = __put_user(par->bShown, (MS_BOOL __user *)u32Arg);
            break;
        }
        case FBIOSET_SHOW:
        {
            MS_BOOL bNeedShow = data.bShown;

            if (par->bShown == bNeedShow)
                return 0;
            sstar_FB_BeginTransaction(gopId);
            _fb_gwin_enable(gopId, gwinId, bNeedShow);
            sstar_FB_EndTransaction(gopId);
            par->bShown = bNeedShow;
            break;
        }
        case FBIOGET_GLOBAL_ALPHA:
        {
            retval = copy_to_user((void __user *)u32Arg, &par->stAlpha, sizeof(MI_FB_GlobalAlpha_t));
            break;
        }
        case FBIOGET_GLOBAL_ALPHA_INVERT:
        {
            data.alphaInvInfo.bAlphaEnable = par->stAlpha.bAlphaEnable;
            data.alphaInvInfo.bAlphaChannel = par->stAlpha.bAlphaChannel;
            data.alphaInvInfo.bAlphaInvert = par->bAlphaInvert;
            data.alphaInvInfo.u8Alpha0 = par->stAlpha.u8Alpha0;
            data.alphaInvInfo.u8Alpha1 = par->stAlpha.u8Alpha1;
            data.alphaInvInfo.u8GlobalAlpha = par->stAlpha.u8GlobalAlpha;
            data.alphaInvInfo.u8Reserved = par->stAlpha.u8Reserved;
            retval = copy_to_user((void __user *)u32Arg, &data, sizeof(MI_FB_GlobalAlphaInvert_t)) ? -EFAULT : 0;
            break;
        }
        case FBIOSET_GLOBAL_ALPHA_INVERT:
            bAlphaInvert = data.alphaInvInfo.bAlphaInvert;
            memmove(&data.alpahInfo.u8Alpha0, &data.alphaInvInfo.u8Alpha0, 4);
            /* fall through */
        case FBIOSET_GLOBAL_ALPHA:
        {
            if (!memcmp(&par->stAlpha, &data.alpahInfo, sizeof(MI_FB_GlobalAlpha_t)) && par->bAlphaInvert == bAlphaInvert)
                return 0;
            if (!data.alpahInfo.bAlphaEnable)
            {
                sstar_FB_BeginTransaction(gopId);
                sstar_FB_SetBlending(gopId, gwinId, FALSE, 0xFF);
                sstar_FB_EndTransaction(gopId);
            }
            else
            {
                sstar_FB_BeginTransaction(gopId);
                if (currentFmt == E_DRV_FB_GOP_COLOR_ARGB1555)
                {
                    if (sstar_FB_SupportSetArgb1555Alpha(gopId))
                    {
                        sstar_FB_SetAlpha0(gopId, gwinId, data.alpahInfo.u8Alpha0);
                        sstar_FB_SetAlpha1(gopId, gwinId, data.alpahInfo.u8Alpha1);
                    }
                    else
                    {
                        sstar_FB_SetBlending(gopId, gwinId, FALSE, data.alpahInfo.u8GlobalAlpha);
                        FB_DBG("This GOP use const alpha as pixel alpha for ARGB1555");
                    }
                }
                if (data.alpahInfo.bAlphaChannel)
                {
                    if (sstar_FB_SupportSetArgb1555Alpha(gopId))
                    {
                        sstar_FB_SetBlending(gopId, gwinId, TRUE, data.alpahInfo.u8GlobalAlpha);
                        if (sstar_FB_IsSupportMultiAlpha(gopId))
                            sstar_FB_EnableMultiAlpha(gopId, TRUE);
                    }
                    else if (currentFmt == E_DRV_FB_GOP_COLOR_ARGB1555)
                    {
                        u8SetAlpha = data.alpahInfo.u8Alpha1;
                        sstar_FB_SetAlphaOpaque(gopId, bAlphaInvert);
                        if (bAlphaInvert)
                            u8SetAlpha = ~u8SetAlpha;
                        sstar_FB_SetBlending(gopId, gwinId, FALSE, u8SetAlpha);
                        sstar_FB_SetBlending(gopId, gwinId, TRUE, u8SetAlpha);
                    }
                    else
                    {
                        sstar_FB_SetBlending(gopId, gwinId, TRUE, data.alpahInfo.u8GlobalAlpha);
                        if (sstar_FB_IsSupportMultiAlpha(gopId))
                            sstar_FB_EnableMultiAlpha(gopId, TRUE);
                    }
                }
                else
                {
                    sstar_FB_SetBlending(gopId, gwinId, FALSE, data.alpahInfo.u8GlobalAlpha);
                    if (par->stAlpha.bAlphaChannel)
                    {
                        if (sstar_FB_IsSupportMultiAlpha(gopId))
                            sstar_FB_EnableMultiAlpha(gopId, FALSE);
                    }
                }
                sstar_FB_EndTransaction(gopId);
            }
            memcpy(&par->stAlpha, &data.alpahInfo, sizeof(MI_FB_GlobalAlpha_t));
            par->bAlphaInvert = bAlphaInvert;
            break;
        }
        case FBIOGET_COLORKEY:
        {
            retval = copy_to_user((void __user *)u32Arg, &par->stColorKey, sizeof(MI_FB_ColorKey_t));
            break;
        }
        case FBIOSET_COLORKEY:
        {
            MS_U32 fullclr;

            if (!memcmp(&par->stColorKey, &data.colorKeyInfo, sizeof(MI_FB_ColorKey_t)))
                return 0;
            if (currentFmt == E_DRV_FB_GOP_COLOR_YUV422 || currentFmt == E_DRV_FB_GOP_COLOR_INVALID)
            {
                FB_DBG("fb%d can not set colorkey prop for clrFmt:%d\n", pinfo->node, currentFmt);
                return -EINVAL;
            }
            sstar_FB_BeginTransaction(gopId);
            if (!data.colorKeyInfo.bKeyEnable)
                sstar_FB_EnableTransClr_EX(gopId, E_DRV_FB_GOPTRANSCLR_FMT0, FALSE);
            else
            {
                sstar_FB_EnableTransClr_EX(gopId, E_DRV_FB_GOPTRANSCLR_FMT0, TRUE);
                fullclr = (0xFF << 24) | (data.colorKeyInfo.u8Red << 16) | (data.colorKeyInfo.u8Green << 8) | data.colorKeyInfo.u8Blue;
                sstar_FB_SetTransClr_8888(gopId, fullclr, 0);
            }
            sstar_FB_EndTransaction(gopId);
            memcpy(&par->stColorKey, &data.colorKeyInfo, sizeof(MI_FB_ColorKey_t));
            break;
        }
        case FBIOGET_DISPLAYLAYER_ATTRIBUTES:
        {
            data.dispLayerAttr.u32Xpos = stretchWinXpos;
            data.dispLayerAttr.u32YPos = stretchWinYpos;
            data.dispLayerAttr.u32dstWidth = stretchWinDstWidth;
            data.dispLayerAttr.u32dstHeight = stretchWinDstHeight;
            data.dispLayerAttr.u32DisplayWidth = stretchWinSrcWidth;
            data.dispLayerAttr.u32DisplayHeight = stretchWinSrcHeight;
            data.dispLayerAttr.u32ScreenWidth = curTimingWidth;
            data.dispLayerAttr.u32ScreenHeight = curTimingHeight;
            data.dispLayerAttr.eFbColorFmt = (MI_FB_ColorFmt_e)currentFmt;
            data.dispLayerAttr.eFbOutputColorSpace = (MI_FB_OutputColorSpace_e)par->eOutputColorSpace;
            data.dispLayerAttr.eFbDestDisplayPlane = (MI_FB_DstDisplayplane_e)par->eGopDst;
            data.dispLayerAttr.bPreMul = par->bPremultiply;
            data.dispLayerAttr.u32SetAttrMask = 0;
            retval = copy_to_user((void __user *)u32Arg, &data, sizeof(MI_FB_DisplayLayerAttr_t));
            break;
        }
        case FBIOSET_DISPLAYLAYER_ATTRIBUTES:
        {
            MS_U16 dispXpos = stretchWinXpos;
            MS_U16 dispYpos = stretchWinYpos;
            MS_U16 dispWidth = stretchWinDstWidth;
            MS_U16 dispHeight = stretchWinDstHeight;
            MS_U16 fbWidth = pinfo->var.xres;
            MS_U16 fbHeight = pinfo->var.yres;
            MS_U16 timingWidth = curTimingWidth;
            MS_U16 timingHeight = curTimingHeight;
            DRV_FB_GOP_ColorFmt_e colorFmt = currentFmt;
            DRV_FB_GwinInfo_t gwinInfo = par->stGwinInfo;
            DRV_FB_StretchWinInfo_t stretchWinInfo = par->stStretchWinInfo;
            MS_BOOL bCurPremul = par->bPremultiply;
            MS_U8 dispMask = DISPLAYLAYER_WIN_MASK;
            MS_BOOL bNeedUpdateGwinInfo = FALSE;
            MS_BOOL bNeedUpdateStretchWin = FALSE;
            MS_BOOL bNeedUpdateHstart = FALSE;
            MS_BOOL bNeedUpdateColorSpace = FALSE;
            MS_BOOL bNeedUpdateGopDst = FALSE;
            MS_BOOL bNeedUpdatePremul = FALSE;
            MS_U8 surfaceCnt;

            if (data.dispLayerAttr.u32SetAttrMask & E_MI_FB_DISPLAYLAYER_ATTR_MASK_DISP_POS)
            {
                dispXpos = data.dispLayerAttr.u32Xpos;
                dispYpos = data.dispLayerAttr.u32YPos;
                FB_DBG("E_MI_FB_DISPLAYLAYER_ATTR_MASK_DISP_POS dispPos[%d,%d]\n", dispXpos, dispYpos);
            }
            if (data.dispLayerAttr.u32SetAttrMask & E_MI_FB_DISPLAYLAYER_ATTR_MASK_DISP_SIZE)
            {
                dispWidth = data.dispLayerAttr.u32dstWidth;
                dispHeight = data.dispLayerAttr.u32dstHeight;
                FB_DBG("E_MI_FB_DISPLAYLAYER_ATTR_MASK_DISP_SIZE dispSize[%d,%d]\n", dispWidth, dispHeight);
            }
            if (data.dispLayerAttr.u32SetAttrMask & E_MI_FB_DISPLAYLAYER_ATTR_MASK_BUFFER_SIZE)
            {
                fbWidth = ALIGN_DOWN(data.dispLayerAttr.u32DisplayWidth, 2);
                fbHeight = data.dispLayerAttr.u32DisplayHeight;
                FB_DBG("E_MI_FB_DISPLAYLAYER_ATTR_MASK_BUFFER_SIZE fb size[%d,%d]\n", fbWidth, fbHeight);
            }
            if (fbWidth == 0 || fbWidth > curTimingWidth || fbHeight == 0 || fbHeight > curTimingHeight)
            {
                FB_DBG("fbWidth:%d,fbHeight:%d is not invalid,CurrentTiming[%d,%d]\n", fbWidth, fbHeight, curTimingWidth, curTimingHeight);
                return -EINVAL;
            }
            if (data.dispLayerAttr.u32SetAttrMask & E_MI_FB_DISPLAYLAYER_ATTR_MASK_COLOR_FMB)
            {
                colorFmt = (DRV_FB_GOP_ColorFmt_e)data.dispLayerAttr.eFbColorFmt;
                if (colorFmt == E_DRV_FB_GOP_COLOR_INVALID || colorFmt == E_DRV_FB_GOP_COLOR_YUV422)
                {
                    FB_DBG("The request colorfmt : %d is not support!\n", colorFmt);
                    return -EINVAL;
                }
            }
            if (data.dispLayerAttr.u32SetAttrMask & E_MI_FB_DISPLAYLAYER_ATTR_MASK_DST_DISP)
            {
                if (data.dispLayerAttr.eFbDestDisplayPlane != E_MI_FB_DST_OP0 && data.dispLayerAttr.eFbDestDisplayPlane != E_MI_FB_DST_OP1)
                    FB_DBG("The DestDisplayPlane only support OP0 or OP1\n");
                return -EINVAL;
            }
            sstar_FB_BeginTransaction(gopId);
            if (data.dispLayerAttr.u32SetAttrMask & dispMask)
            {
                if (fbWidth > dispWidth || fbHeight > dispHeight)
                {
                    FB_DBG("The framebuffer Rect can not larger than StretchWin Dst!\n");
                    retval = -EINVAL;
                    goto UPDATE_ATTR;
                }
                if (timingWidth < dispXpos + dispWidth || timingHeight < dispYpos + dispHeight)
                {
                    FB_DBG("The StretchWindow display rect can not beyond scrren!\n");
                    retval = -EINVAL;
                    goto UPDATE_ATTR;
                }
                bpx = sstar_FB_GetBpp(colorFmt);
                lineLength = fbWidth * bpx;
                if (lineLength * fbHeight > pinfo->fix.smem_len)
                {
                    retval = -ENOMEM;
                    goto UPDATE_ATTR;
                }
                gwinInfo.u16HStart = 0;
                gwinInfo.u16HEnd = fbWidth;
                gwinInfo.u16VStart = 0;
                gwinInfo.u16VEnd = fbHeight;
                gwinInfo.clrType = colorFmt;
                if (memcmp(&gwinInfo, &par->stGwinInfo, sizeof(DRV_FB_GwinInfo_t)))
                {
                    bNeedUpdateGwinInfo = TRUE;
                    sstar_FB_DestroyFBInfo(par->u8GwinId);
                    sstar_FB_CreateFBInfo(par->u8GopIdx, par->u8GwinId, fbWidth, fbHeight, colorFmt, lineLength, pinfo->fix.smem_start);
                    gwinInfo.u32Addr = pinfo->fix.smem_start;
                    sstar_FB_SetGwinInfo(gopId, gwinId, gwinInfo);
                    if (currentFmt == E_DRV_FB_GOP_COLOR_ARGB1555 && colorFmt != currentFmt && !sstar_FB_SupportSetArgb1555Alpha(gopId))
                    {
                        /* this layer keeps the constant alpha inverted for ARGB1555 */
                        sstar_FB_SetBlending(gopId, gwinId, FALSE, 0xFF);
                        sstar_FB_SetBlending(gopId, gwinId, TRUE, 0xFF);
                        par->bAlphaInvert = FALSE;
                    }
                    FB_DBG("Process E_MI_FB_DISPLAYLAYER_ATTR_MASK_BUFFER_SIZE process\n");
                }
                stretchWinInfo.u16Xpos = dispXpos;
                stretchWinInfo.u16Ypos = dispYpos;
                stretchWinInfo.u16SrcWidth = fbWidth;
                stretchWinInfo.u16SrcHeight = fbHeight;
                stretchWinInfo.u16DstWidth = dispWidth;
                stretchWinInfo.u16DstHeight = dispHeight;
                if (memcmp(&stretchWinInfo, &par->stStretchWinInfo, sizeof(DRV_FB_StretchWinInfo_t)))
                {
                    bNeedUpdateStretchWin = TRUE;
                    sstar_FB_SetStretchWin(gopId, dispXpos, dispYpos, fbWidth, fbHeight);
                    sstar_FB_SetHScale(gopId, TRUE, fbWidth, dispWidth);
                    sstar_FB_SetVScale(gopId, TRUE, fbHeight, dispHeight);
                    FB_DBG("Process E_MI_FB_DISPLAYLAYER_ATTR_MASK_DISP_SIZE and POS process\n");
                }
            }
            if (data.dispLayerAttr.u32SetAttrMask & E_MI_FB_DISPLAYLAYER_ATTR_MASK_PREMUL)
            {
                if (data.dispLayerAttr.bPreMul != bCurPremul)
                {
                    bNeedUpdatePremul = TRUE;
                    sstar_FB_SetNewAlphaMode(gopId, gwinId, data.dispLayerAttr.bPreMul);
                    sstar_FB_SetOSDBlendingFormula(gopId, data.dispLayerAttr.bPreMul);
                    sstar_FB_EnableAlphaInverse(gopId, !data.dispLayerAttr.bPreMul);
                }
            }
            if (data.dispLayerAttr.u32SetAttrMask & E_MI_FB_DISPLAYLAYER_ATTR_MASK_OUTPUT_COLORSPACE)
            {
                if (par->eOutputColorSpace != (DRV_FB_OutputColorSpace_e)data.dispLayerAttr.eFbOutputColorSpace)
                {
                    bNeedUpdateColorSpace = TRUE;
                    sstar_FB_OutputColor_EX(gopId, (DRV_FB_OutputColorSpace_e)data.dispLayerAttr.eFbOutputColorSpace);
                }
            }
            if (data.dispLayerAttr.u32SetAttrMask & E_MI_FB_DISPLAYLAYER_ATTR_MASK_SCREEN_SIZE)
            {
                bNeedUpdateHstart = TRUE;
                sstar_FB_setHstart(gopId, hstart);
                FB_DBG("Process E_MI_FB_DISPLAYLAYER_ATTR_MASK_SCREEN_SIZE request!\n");
            }
            if (data.dispLayerAttr.u32SetAttrMask & E_MI_FB_DISPLAYLAYER_ATTR_MASK_DST_DISP)
            {
                if (par->eGopDst != (DRV_FB_GOP_DstType_e)data.dispLayerAttr.eFbDestDisplayPlane)
                {
                    bNeedUpdateGopDst = TRUE;
                    sstar_FB_SetDst(gopId, (DRV_FB_GOP_DstType_e)data.dispLayerAttr.eFbDestDisplayPlane, FALSE);
                }
            }
UPDATE_ATTR:
            sstar_FB_EndTransaction(gopId);
            if (bNeedUpdateGopDst)
                par->eGopDst = (DRV_FB_GOP_DstType_e)data.dispLayerAttr.eFbDestDisplayPlane;
            if (bNeedUpdateHstart)
                par->u32Hstart = hstart;
            if (bNeedUpdateColorSpace)
                par->eOutputColorSpace = (DRV_FB_OutputColorSpace_e)data.dispLayerAttr.eFbOutputColorSpace;
            if (bNeedUpdatePremul)
                par->bPremultiply = data.dispLayerAttr.bPreMul;
            if (bNeedUpdateStretchWin)
                memcpy(&par->stStretchWinInfo, &stretchWinInfo, sizeof(DRV_FB_StretchWinInfo_t));
            if (bNeedUpdateGwinInfo)
            {
                memcpy(&par->stGwinInfo, &gwinInfo, sizeof(DRV_FB_GwinInfo_t));
                if (data.dispLayerAttr.u32SetAttrMask & (E_MI_FB_DISPLAYLAYER_ATTR_MASK_BUFFER_SIZE | E_MI_FB_DISPLAYLAYER_ATTR_MASK_COLOR_FMB))
                {
                    pinfo->var.xres = fbWidth;
                    pinfo->var.yres = fbHeight;
                    set_fb_bitfield((MI_FB_ColorFmt_e)colorFmt, &pinfo->var);
                    bpx = sstar_FB_GetBpp(colorFmt);
                    pinfo->var.bits_per_pixel = bpx * 8;
                    surfaceCnt = min_t(u32, pinfo->fix.smem_len / (fbWidth * bpx * fbHeight), FB_MAX_BUFFER_COUNT);
                    pinfo->var.xres_virtual = pinfo->var.xres;
                    pinfo->var.yres_virtual = pinfo->var.yres * surfaceCnt;
                    pinfo->var.xoffset = 0;
                    pinfo->var.yoffset = 0;
                    pinfo->fix.line_length = pinfo->var.xres * bpx;
                    pinfo->fix.visual = colorFmt == E_DRV_FB_GOP_COLOR_I8 ? FB_VISUAL_PSEUDOCOLOR : FB_VISUAL_TRUECOLOR;
                }
            }
            FB_DBG("FBIOSET_DISPLAYLAYER_ATTRIBUTES finish!!\n");
            break;
        }
        case FBIOGET_CURSOR_ATTRIBUTE:
        {
            if (!fbHwCursorInfo->bInitialized)
            {
                FB_DBG("fb%d hwcursor has not been initialized!\n", pinfo->node);
                return -EINVAL;
            }
            data.hwcursorAttr.u32XPos = fbHwCursorInfo->stGwinInfo.u16HStart;
            data.hwcursorAttr.u32YPos = fbHwCursorInfo->stGwinInfo.u16VStart;
            data.hwcursorAttr.u32HotSpotX = fbHwCursorInfo->u16HotSpotX;
            data.hwcursorAttr.u32HotSpotY = fbHwCursorInfo->u16HotSpotY;
            memcpy(&data.hwcursorAttr.stAlpha, &fbHwCursorInfo->stAlpha, sizeof(MI_FB_GlobalAlpha_t));
            memcpy(&data.hwcursorAttr.stColorKey, &fbHwCursorInfo->stColorKey, sizeof(MI_FB_ColorKey_t));
            data.hwcursorAttr.bShown = fbHwCursorInfo->bShown;
            data.hwcursorAttr.stCursorImageInfo.u32Width = fbHwCursorInfo->u16IconWidth;
            data.hwcursorAttr.stCursorImageInfo.u32Height = fbHwCursorInfo->u16IconHeight;
            data.hwcursorAttr.stCursorImageInfo.u32Pitch = fbHwCursorInfo->stGwinInfo.u16Pitch;
            data.hwcursorAttr.stCursorImageInfo.eColorFmt = (MI_FB_ColorFmt_e)fbHwCursorInfo->stGwinInfo.clrType;
            data.hwcursorAttr.stCursorImageInfo.data = NULL;
            data.hwcursorAttr.u16CursorAttrMask = 0;
            retval = copy_to_user((void __user *)u32Arg, &data, sizeof(MI_FB_CursorAttr_t));
            break;
        }
        case FBIOSET_CURSOR_ATTRIBUTE:
        {
            MS_U16 iconWidth = fbHwCursorInfo->u16IconWidth;
            MS_U16 iconHeight = fbHwCursorInfo->u16IconHeight;
            MS_U16 hotSpotX = fbHwCursorInfo->u16HotSpotX;
            MS_U16 hotSpotY = fbHwCursorInfo->u16HotSpotY;
            MS_U16 positionX = fbHwCursorInfo->u16PositionX;
            MS_U16 positionY = fbHwCursorInfo->u16PositionY;
            MS_U16 osdWidth = stretchWinSrcWidth;
            MS_U16 osdHeight = stretchWinSrcHeight;
            MS_U16 retCropX = 0;
            MS_U16 retCropY = 0;
            MS_U16 retCropWidth = ALIGN_DOWN(iconWidth, 2);
            MS_U16 retCropHeight = iconHeight;
            DRV_FB_GwinInfo_t cursorGwinInfo = fbHwCursorInfo->stGwinInfo;
            MS_BOOL bNeedUpdateIconInfo = FALSE;
            MS_BOOL bNeedUpdateCursorPos = FALSE;
            MS_U8 dstAddrIdx = fbHwCursorInfo->u8DstbufIdx;
            MS_U16 retGwinPosX = positionX - hotSpotX;
            MS_U16 retGwinPosY = positionY - hotSpotY;
            MI_FB_ColorKey_t cursorClrKeyInfo = fbHwCursorInfo->stColorKey;
            MI_FB_GlobalAlpha_t cursorAlphaInfo = fbHwCursorInfo->stAlpha;
            MS_BOOL bNeedUpdateClrKeyInfo = FALSE;
            MS_U32 fullclr_cursor;
            MS_BOOL bNeedUpdateAlphaInfo = FALSE;

            if (!(data.hwcursorAttr.u16CursorAttrMask & E_MI_FB_CURSOR_ATTR_MASK))
                return 0;
            if (data.hwcursorAttr.u16CursorAttrMask & E_MI_FB_CURSOR_ATTR_MASK_ICON)
            {
                if (data.hwcursorAttr.stCursorImageInfo.u32Width > HWCURSOR_ICON_MAX || data.hwcursorAttr.stCursorImageInfo.u32Height > HWCURSOR_ICON_MAX)
                {
                    FB_DBG("fb%d hwcursor setIcon, Icon size[%d,%d] is larger than max size[%d,%d]\n", pinfo->node, data.hwcursorAttr.stCursorImageInfo.u32Width,
                           data.hwcursorAttr.stCursorImageInfo.u32Height, HWCURSOR_ICON_MAX, HWCURSOR_ICON_MAX);
                    return -EINVAL;
                }
            }
            if (curTimingWidth > 1920)
                curTimingWidth >>= 1; /* as the OSD, see the vsync handler */
            mutex_lock(&s_cursor_proc_mutex_lock);
            if (!fbHwCursorInfo->bInitialized)
            {
                _fb_hwcursor_init(curTimingWidth, curTimingHeight, hstart);
                fbHwCursorInfo->bInitialized = TRUE;
            }
            sstar_FB_BeginTransaction(fbHwCursorInfo->u8GopIdx);
            if (sstar_FB_SupportScaleUp(fbHwCursorInfo->u8GopIdx))
            {
                if (fbHwCursorInfo->stStretchWinInfo.u16SrcWidth != osdWidth || fbHwCursorInfo->stStretchWinInfo.u16SrcHeight != osdHeight
                    || fbHwCursorInfo->stStretchWinInfo.u16DstWidth != curTimingWidth || fbHwCursorInfo->stStretchWinInfo.u16DstHeight != curTimingHeight)
                {
                    sstar_FB_SetStretchWin(fbHwCursorInfo->u8GopIdx, 0, 0, osdWidth, osdHeight);
                    sstar_FB_SetHScale(fbHwCursorInfo->u8GopIdx, TRUE, osdWidth, curTimingWidth);
                    sstar_FB_SetVScale(fbHwCursorInfo->u8GopIdx, TRUE, osdHeight, curTimingHeight);
                    sstar_FB_setHstart(fbHwCursorInfo->u8GopIdx, hstart);
                    fbHwCursorInfo->stStretchWinInfo.u16SrcWidth = osdWidth;
                    fbHwCursorInfo->stStretchWinInfo.u16SrcHeight = osdHeight;
                    fbHwCursorInfo->stStretchWinInfo.u16DstWidth = curTimingWidth;
                    fbHwCursorInfo->stStretchWinInfo.u16DstHeight = curTimingHeight;
                }
            }
            else
            {
                if (fbHwCursorInfo->stStretchWinInfo.u16SrcWidth != curTimingWidth || fbHwCursorInfo->stStretchWinInfo.u16SrcHeight != curTimingHeight
                    || fbHwCursorInfo->stStretchWinInfo.u16DstWidth != curTimingWidth || fbHwCursorInfo->stStretchWinInfo.u16DstHeight != curTimingHeight)
                {
                    sstar_FB_SetStretchWin(fbHwCursorInfo->u8GopIdx, 0, 0, curTimingWidth, curTimingHeight);
                    sstar_FB_SetHScale(fbHwCursorInfo->u8GopIdx, TRUE, curTimingWidth, curTimingWidth);
                    sstar_FB_SetVScale(fbHwCursorInfo->u8GopIdx, TRUE, curTimingHeight, curTimingHeight);
                    sstar_FB_setHstart(fbHwCursorInfo->u8GopIdx, hstart);
                    fbHwCursorInfo->stStretchWinInfo.u16SrcWidth = curTimingWidth;
                    fbHwCursorInfo->stStretchWinInfo.u16SrcHeight = curTimingHeight;
                    fbHwCursorInfo->stStretchWinInfo.u16DstWidth = curTimingWidth;
                    fbHwCursorInfo->stStretchWinInfo.u16DstHeight = curTimingHeight;
                }
            }
            if (data.hwcursorAttr.u16CursorAttrMask & E_MI_FB_CURSOR_ATTR_MASK_HIDE)
            {
                if (fbHwCursorInfo->bShown)
                {
                    sstar_FB_EnableGwin(fbHwCursorInfo->u8GopIdx, fbHwCursorInfo->u8GwinId, FALSE);
                    fbHwCursorInfo->bShown = FALSE;
                }
            }
            if (data.hwcursorAttr.u16CursorAttrMask & E_MI_FB_CURSOR_ATTR_MASK_ICON)
            {
                MS_BOOL iconWidthEqual = fbHwCursorInfo->u16IconWidth == data.hwcursorAttr.stCursorImageInfo.u32Width ? TRUE : FALSE;
                MS_BOOL iconHeightEqual = fbHwCursorInfo->u16IconHeight == data.hwcursorAttr.stCursorImageInfo.u32Height ? TRUE : FALSE;
                MS_BOOL clrFmtEqual = fbHwCursorInfo->stGwinInfo.clrType == (DRV_FB_GOP_ColorFmt_e)data.hwcursorAttr.stCursorImageInfo.eColorFmt ? TRUE : FALSE;
                MS_BOOL bRecrateFB = (iconWidthEqual && iconHeightEqual && clrFmtEqual) ? FALSE : TRUE;
                const u8 __user *u8Src;
                u8 *u8Dst;
                u32 u32SrcStride;

                bpx = sstar_FB_GetBpp((DRV_FB_GOP_ColorFmt_e)data.hwcursorAttr.stCursorImageInfo.eColorFmt);
                if (bRecrateFB)
                {
                    sstar_FB_DestroyFBInfo(fbHwCursorInfo->u8GwinId);
                    sstar_FB_CreateFBInfo(fbHwCursorInfo->u8GopIdx, fbHwCursorInfo->u8GwinId, ALIGN_DOWN(data.hwcursorAttr.stCursorImageInfo.u32Width, 2),
                                          data.hwcursorAttr.stCursorImageInfo.u32Height, (DRV_FB_GOP_ColorFmt_e)data.hwcursorAttr.stCursorImageInfo.eColorFmt,
                                          fbHwCursorInfo->stGwinInfo.u16Pitch, fbHwCursorInfo->hwCursorAddr[dstAddrIdx]);
                    fbHwCursorInfo->stGwinInfo.clrType = (DRV_FB_GOP_ColorFmt_e)data.hwcursorAttr.stCursorImageInfo.eColorFmt;
                }
                u8Src = (const u8 __user *)data.hwcursorAttr.stCursorImageInfo.data;
                u8Dst = (u8 *)(unsigned long)fbHwCursorInfo->hwCursorVaddr[dstAddrIdx];
                u32SrcStride = data.hwcursorAttr.stCursorImageInfo.u32Pitch * bpx;
                for (i = 0; i < data.hwcursorAttr.stCursorImageInfo.u32Height; i++)
                {
                    if (copy_from_user(u8Dst, u8Src, min_t(u32, u32SrcStride, fbHwCursorInfo->stGwinInfo.u16Pitch)))
                    {
                        retval = -EFAULT;
                        goto UPDATE_CURSOR;
                    }
                    u8Src += u32SrcStride;
                    u8Dst += fbHwCursorInfo->stGwinInfo.u16Pitch;
                }
                bNeedUpdateIconInfo = TRUE;
                iconWidth = data.hwcursorAttr.stCursorImageInfo.u32Width;
                iconHeight = data.hwcursorAttr.stCursorImageInfo.u32Height;
                hotSpotX = data.hwcursorAttr.u32HotSpotX;
                hotSpotY = data.hwcursorAttr.u32HotSpotY;
                if (data.hwcursorAttr.u16CursorAttrMask & E_MI_FB_CURSOR_ATTR_MASK_POS)
                {
                    positionX = data.hwcursorAttr.u32XPos;
                    positionY = data.hwcursorAttr.u32YPos;
                }
                if (sstar_FB_SupportScaleUp(fbHwCursorInfo->u8GopIdx))
                    calHwcursorInfo(iconWidth, iconHeight, hotSpotX, hotSpotY, positionX, positionY, osdWidth, osdHeight, &retCropX, &retCropY, &retCropWidth, &retCropHeight, &retGwinPosX,
                                    &retGwinPosY);
                else
                    calHwcursorInfo(iconWidth, iconHeight, hotSpotX, hotSpotY, positionX, positionY, curTimingWidth, curTimingHeight, &retCropX, &retCropY, &retCropWidth, &retCropHeight,
                                    &retGwinPosX, &retGwinPosY);
                cursorGwinInfo.u16HStart = retGwinPosX;
                cursorGwinInfo.u16HEnd = retGwinPosX + retCropWidth;
                cursorGwinInfo.u16VStart = retGwinPosY;
                cursorGwinInfo.u16VEnd = retGwinPosY + retCropHeight;
                cursorGwinInfo.clrType = (DRV_FB_GOP_ColorFmt_e)data.hwcursorAttr.stCursorImageInfo.eColorFmt;
                cursorGwinInfo.u32Addr = fbHwCursorInfo->hwCursorAddr[dstAddrIdx] + retCropY * cursorGwinInfo.u16Pitch + retCropX * bpx;
                fbHwCursorInfo->u8DstbufIdx = (dstAddrIdx + 1) % HWCURSOR_BUF_COUNT;
            }
            if (data.hwcursorAttr.u16CursorAttrMask & E_MI_FB_CURSOR_ATTR_MASK_POS)
            {
                bNeedUpdateCursorPos = TRUE;
                positionX = data.hwcursorAttr.u32XPos;
                positionY = data.hwcursorAttr.u32YPos;
                bpx = sstar_FB_GetBpp(fbHwCursorInfo->stGwinInfo.clrType);
                if (data.hwcursorAttr.u16CursorAttrMask & E_MI_FB_CURSOR_ATTR_MASK_ICON)
                {
                    iconWidth = data.hwcursorAttr.stCursorImageInfo.u32Width;
                    iconHeight = data.hwcursorAttr.stCursorImageInfo.u32Height;
                    hotSpotX = data.hwcursorAttr.u32HotSpotX;
                    hotSpotY = data.hwcursorAttr.u32HotSpotY;
                }
                else
                    dstAddrIdx = (dstAddrIdx + 1) % HWCURSOR_BUF_COUNT;
                if (sstar_FB_SupportScaleUp(fbHwCursorInfo->u8GopIdx))
                    calHwcursorInfo(iconWidth, iconHeight, hotSpotX, hotSpotY, positionX, positionY, osdWidth, osdHeight, &retCropX, &retCropY, &retCropWidth, &retCropHeight, &retGwinPosX,
                                    &retGwinPosY);
                else
                    calHwcursorInfo(iconWidth, iconHeight, hotSpotX, hotSpotY, positionX, positionY, curTimingWidth, curTimingHeight, &retCropX, &retCropY, &retCropWidth, &retCropHeight,
                                    &retGwinPosX, &retGwinPosY);
                cursorGwinInfo.u16HStart = retGwinPosX;
                cursorGwinInfo.u16HEnd = retGwinPosX + retCropWidth;
                cursorGwinInfo.u16VStart = retGwinPosY;
                cursorGwinInfo.u16VEnd = retGwinPosY + retCropHeight;
                cursorGwinInfo.u32Addr = fbHwCursorInfo->hwCursorAddr[dstAddrIdx] + retCropY * cursorGwinInfo.u16Pitch + retCropX * bpx;
            }
            if (data.hwcursorAttr.u16CursorAttrMask & E_MI_FB_CURSOR_ATTR_MASK_SHOW)
            {
                if (!fbHwCursorInfo->bShown)
                {
                    sstar_FB_EnableGwin(fbHwCursorInfo->u8GopIdx, fbHwCursorInfo->u8GwinId, TRUE);
                    fbHwCursorInfo->bShown = TRUE;
                }
            }
            if (data.hwcursorAttr.u16CursorAttrMask & E_MI_FB_CURSOR_ATTR_MASK_COLORKEY)
            {
                if (memcmp(&cursorClrKeyInfo, &data.hwcursorAttr.stColorKey, sizeof(MI_FB_ColorKey_t)))
                {
                    bNeedUpdateClrKeyInfo = TRUE;
                    if (data.hwcursorAttr.stColorKey.bKeyEnable)
                    {
                        sstar_FB_EnableTransClr_EX(fbHwCursorInfo->u8GopIdx, E_DRV_FB_GOPTRANSCLR_FMT0, TRUE);
                        fullclr_cursor = (0xFF << 24) | (data.hwcursorAttr.stColorKey.u8Red << 16) | (data.hwcursorAttr.stColorKey.u8Green << 8) | data.hwcursorAttr.stColorKey.u8Blue;
                        sstar_FB_SetTransClr_8888(fbHwCursorInfo->u8GopIdx, fullclr_cursor, 0);
                    }
                    else
                        sstar_FB_EnableTransClr_EX(fbHwCursorInfo->u8GopIdx, E_DRV_FB_GOPTRANSCLR_FMT0, FALSE);
                }
            }
            if (data.hwcursorAttr.u16CursorAttrMask & E_MI_FB_CURSOR_ATTR_MASK_ALPHA)
            {
                if (memcmp(&cursorAlphaInfo, &data.hwcursorAttr.stAlpha, sizeof(MI_FB_GlobalAlpha_t)))
                {
                    if (!data.hwcursorAttr.stAlpha.bAlphaEnable)
                        sstar_FB_SetBlending(fbHwCursorInfo->u8GopIdx, fbHwCursorInfo->u8GwinId, FALSE, 0xFF);
                    else
                    {
                        bNeedUpdateAlphaInfo = TRUE;
                        if (cursorGwinInfo.clrType == E_DRV_FB_GOP_COLOR_ARGB1555)
                        {
                            if (sstar_FB_SupportSetArgb1555Alpha(fbHwCursorInfo->u8GopIdx))
                            {
                                sstar_FB_SetAlpha0(fbHwCursorInfo->u8GopIdx, fbHwCursorInfo->u8GwinId, data.hwcursorAttr.stAlpha.u8Alpha0);
                                sstar_FB_SetAlpha1(fbHwCursorInfo->u8GopIdx, fbHwCursorInfo->u8GwinId, data.hwcursorAttr.stAlpha.u8Alpha1);
                            }
                            else
                                FB_DBG("This platform can not support set pixel alpha for ARGB1555!\n");
                        }
                        if (data.hwcursorAttr.stAlpha.bAlphaChannel)
                        {
                            if (sstar_FB_SupportSetArgb1555Alpha(fbHwCursorInfo->u8GopIdx))
                            {
                                sstar_FB_SetBlending(fbHwCursorInfo->u8GopIdx, fbHwCursorInfo->u8GwinId, TRUE, data.hwcursorAttr.stAlpha.u8GlobalAlpha);
                                if (sstar_FB_IsSupportMultiAlpha(fbHwCursorInfo->u8GopIdx))
                                    sstar_FB_EnableMultiAlpha(fbHwCursorInfo->u8GopIdx, TRUE);
                            }
                            else if (cursorGwinInfo.clrType == E_DRV_FB_GOP_COLOR_ARGB1555)
                                sstar_FB_SetBlending(fbHwCursorInfo->u8GopIdx, fbHwCursorInfo->u8GwinId, FALSE, data.hwcursorAttr.stAlpha.u8GlobalAlpha);
                            else
                            {
                                sstar_FB_SetBlending(fbHwCursorInfo->u8GopIdx, fbHwCursorInfo->u8GwinId, TRUE, data.hwcursorAttr.stAlpha.u8GlobalAlpha);
                                if (sstar_FB_IsSupportMultiAlpha(fbHwCursorInfo->u8GopIdx))
                                    sstar_FB_EnableMultiAlpha(fbHwCursorInfo->u8GopIdx, TRUE);
                            }
                        }
                        else
                        {
                            if (fbHwCursorInfo->stAlpha.bAlphaChannel)
                            {
                                sstar_FB_SetBlending(fbHwCursorInfo->u8GopIdx, fbHwCursorInfo->u8GwinId, TRUE, 0xFF);
                                if (sstar_FB_IsSupportMultiAlpha(fbHwCursorInfo->u8GopIdx))
                                    sstar_FB_EnableMultiAlpha(fbHwCursorInfo->u8GopIdx, FALSE);
                            }
                        }
                    }
                }
            }
            if (memcmp(&cursorGwinInfo, &fbHwCursorInfo->stGwinInfo, sizeof(DRV_FB_GwinInfo_t)))
            {
                sstar_FB_SetGwinInfo(fbHwCursorInfo->u8GopIdx, fbHwCursorInfo->u8GwinId, cursorGwinInfo);
                memcpy(&fbHwCursorInfo->stGwinInfo, &cursorGwinInfo, sizeof(DRV_FB_GwinInfo_t));
            }
UPDATE_CURSOR:
            sstar_FB_EndTransaction(fbHwCursorInfo->u8GopIdx);
            if (bNeedUpdateIconInfo)
            {
                fbHwCursorInfo->u16IconWidth = iconWidth;
                fbHwCursorInfo->u16IconHeight = iconHeight;
                fbHwCursorInfo->u16HotSpotX = hotSpotX;
                fbHwCursorInfo->u16HotSpotY = hotSpotY;
            }
            if (bNeedUpdateCursorPos)
            {
                fbHwCursorInfo->u16PositionX = positionX;
                fbHwCursorInfo->u16PositionY = positionY;
            }
            if (bNeedUpdateClrKeyInfo)
                memcpy(&fbHwCursorInfo->stColorKey, &data.hwcursorAttr.stColorKey, sizeof(MI_FB_ColorKey_t));
            if (bNeedUpdateAlphaInfo)
                memcpy(&fbHwCursorInfo->stAlpha, &data.hwcursorAttr.stAlpha, sizeof(MI_FB_GlobalAlpha_t));
            mutex_unlock(&s_cursor_proc_mutex_lock);
            break;
        }
        default:
            break;
    }
    return retval;
}

static struct file_operations fops;

static int __init sstarfb_init(void)
{
    int ret;

    majorNumber = register_chrdev(0, DEVICE_NAME, &fops);
    if (majorNumber < 0)
        return majorNumber;
    sstarFbClass = CamClassCreate(THIS_MODULE, CLASS_NAME);
    if (IS_ERR(sstarFbClass))
    {
        unregister_chrdev(majorNumber, DEVICE_NAME);
        printk(KERN_ALERT "Failed to register device class\n");
        return PTR_ERR(sstarFbClass);
    }
    sstarFbDevice = CamDeviceCreate(sstarFbClass, NULL, MKDEV(majorNumber, 0), NULL, DEVICE_NAME);
    if (IS_ERR(sstarFbDevice))
    {
        CamClassDestroy(sstarFbClass);
        unregister_chrdev(majorNumber, DEVICE_NAME);
        printk(KERN_ALERT "Failed to create the device\n");
        return PTR_ERR(sstarFbDevice);
    }
    ret = sstar_fb_probe(sstarFbDevice);
    if (ret < 0)
    {
        CamDeviceDestroy(sstarFbClass, MKDEV(majorNumber, 0));
        CamClassDestroy(sstarFbClass);
        unregister_chrdev(majorNumber, DEVICE_NAME);
    }
    return ret;
}

static void __exit sstarfb_exit(void)
{
    MI_Moduledev_UnRegisterDev(); /* its commands use what goes now */
    sstar_fb_remove(sstarFbDevice);
    CamDeviceDestroy(sstarFbClass, MKDEV(majorNumber, 0));
    CamClassDestroy(sstarFbClass);
    unregister_chrdev(majorNumber, DEVICE_NAME);
}

module_init(sstarfb_init);
module_exit(sstarfb_exit);
MISC_MODULE_VERSION("20200312152025");
MODULE_LICENSE("GPL");
MODULE_AUTHOR("SigmaStar");
MODULE_DESCRIPTION("GRAPHIC ioctrl driver");
