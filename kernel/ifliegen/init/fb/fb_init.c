#include <linux/fb.h>
#include <linux/mm.h>
#include <linux/proc_fs.h>
#include <linux/uaccess.h>
#include "cam_os_wrapper.h"
#include "cam_proc_wrapper.h"
#include "mi_fb.h"
#include "mi_module.h"

#define FB_LAYERS_MAX 16
#define FB_CMAP_LEN   256
#define FB_PROC_DIR   "sgs_fb"

#define fb_debug(fmt, args...)                                             \
    do                                                                     \
    {                                                                      \
        if (fb_debug_switch)                                               \
            printk(KERN_DEBUG "%s[%d] " fmt, __func__, __LINE__, ##args);  \
    } while (0)

void MI_FB_IOCTL_Insmod(const char *name);
void MI_FB_IOCTL_Rmmod(const char *name);

union fb_attr
{
    MI_FB_Rectangle_t        location;
    MI_BOOL                  shown;
    MI_FB_GlobalAlpha_t      alpha;
    MI_FB_ColorKey_t         key;
    MI_FB_DisplayLayerAttr_t layer;
    MI_FB_CursorAttr_t       cursor;
    MI_FB_Compression_t      compression;
};

static struct fb_info *fb_layers[FB_LAYERS_MAX];
static int             fb_layer_count;
static int             fb_first_node;
static int             fb_debug_switch;

static MI_U8 fb_id(const struct fb_info *info)
{
    return info->node - fb_first_node;
}

static void fb_field_to_mi(MI_FB_BitField_t *to, const struct fb_bitfield *from)
{
    to->u32Offset   = from->offset;
    to->u32Length   = from->length;
    to->u32MsbRight = from->msb_right;
}

static void fb_field_from_mi(struct fb_bitfield *to, const MI_FB_BitField_t *from)
{
    to->offset    = from->u32Offset;
    to->length    = from->u32Length;
    to->msb_right = from->u32MsbRight;
}

static void fb_var_to_mi(MI_FB_VarScreenInfo_t *to, const struct fb_var_screeninfo *from)
{
    memset(to, 0, sizeof(*to));
    to->u32Xres         = from->xres;
    to->u32Yres         = from->yres;
    to->u32Xres_virtual = from->xres_virtual;
    to->u32Yres_virtual = from->yres_virtual;
    to->u32Xoffset      = from->xoffset;
    to->u32Yoffset      = from->yoffset;
    to->u32BitsPerPixel = from->bits_per_pixel;
    to->u32Grayscale    = from->grayscale;
    to->u32Nonstd       = from->nonstd;
    to->u32Rotate       = from->rotate;
    fb_field_to_mi(&to->stBitFieldRed, &from->red);
    fb_field_to_mi(&to->stBitFieldGreen, &from->green);
    fb_field_to_mi(&to->stBitFieldBlue, &from->blue);
    fb_field_to_mi(&to->stBitFieldTransp, &from->transp);
}

static void fb_var_from_mi(struct fb_var_screeninfo *to, const MI_FB_VarScreenInfo_t *from)
{
    to->xres           = from->u32Xres;
    to->yres           = from->u32Yres;
    to->xres_virtual   = from->u32Xres_virtual;
    to->yres_virtual   = from->u32Yres_virtual;
    to->xoffset        = from->u32Xoffset;
    to->yoffset        = from->u32Yoffset;
    to->bits_per_pixel = from->u32BitsPerPixel;
    to->grayscale      = from->u32Grayscale;
    to->nonstd         = from->u32Nonstd;
    to->rotate         = from->u32Rotate;
    fb_field_from_mi(&to->red, &from->stBitFieldRed);
    fb_field_from_mi(&to->green, &from->stBitFieldGreen);
    fb_field_from_mi(&to->blue, &from->stBitFieldBlue);
    fb_field_from_mi(&to->transp, &from->stBitFieldTransp);
}

static void fb_fix_from_mi(struct fb_fix_screeninfo *to, const MI_FB_FixScreenInfo_t *from)
{
    strlcpy(to->id, (const char *)from->u8Id, sizeof(to->id));
    to->smem_start  = from->phySmemStart;
    to->smem_len    = from->u32SmemLen;
    to->type        = from->u32Type;
    to->type_aux    = from->u32TypeAux;
    to->visual      = from->u32Visual;
    to->xpanstep    = from->u16XpanStep;
    to->ypanstep    = from->u16YpanStep;
    to->ywrapstep   = from->u16YwrapStep;
    to->line_length = from->u32LineLength;
    to->mmio_start  = from->phyMmioStart;
    to->mmio_len    = from->u32MmioLen;
    to->accel       = from->u32Accel;
}

static int fb_read_screen(MI_U8 id, struct fb_info *info)
{
    MI_FB_VarScreenInfo_t var;
    MI_FB_FixScreenInfo_t fix;

    memset(&var, 0, sizeof(var));
    memset(&fix, 0, sizeof(fix));
    if (MI_FB_GetVarScreenInfo(id, &var) || MI_FB_GetFixScreenInfo(id, &fix))
        return -EINVAL;
    fb_var_from_mi(&info->var, &var);
    fb_fix_from_mi(&info->fix, &fix);
    return 0;
}

static int fb_layer_open(struct fb_info *info, int user)
{
    MI_U8 id = fb_id(info);

    if (MI_FB_Open(id))
        return -EINVAL;
    if (!fb_read_screen(id, info) && info->fix.smem_start && info->fix.smem_len && !info->screen_base)
        info->screen_base =
            CamOsMemMap(CamOsMemMiuToPhys(info->fix.smem_start), PAGE_ALIGN(info->fix.smem_len), FALSE);
    fb_debug("[fb:%d] open\n", id);
    return 0;
}

static int fb_layer_release(struct fb_info *info, int user)
{
    fb_debug("[fb:%d] release\n", fb_id(info));
    return MI_FB_Close(fb_id(info)) ? -EINVAL : 0;
}

static void fb_layer_destroy(struct fb_info *info)
{
    if (info->screen_base)
        CamOsMemUnmap(info->screen_base, info->fix.smem_len);
    info->screen_base = NULL;
}

static int fb_layer_check_var(struct fb_var_screeninfo *var, struct fb_info *info)
{
    return 0;
}

static int fb_layer_set_par(struct fb_info *info)
{
    MI_FB_VarScreenInfo_t var;

    fb_var_to_mi(&var, &info->var);
    if (MI_FB_SetVarScreenInfo(fb_id(info), &var))
        return -EINVAL;
    return fb_read_screen(fb_id(info), info);
}

static int fb_layer_pan(struct fb_var_screeninfo *var, struct fb_info *info)
{
    MI_FB_VarScreenInfo_t mi_var;

    fb_debug("[fb:%d] pan %ux%u of %ux%u at %u,%u, %u bpp\n", fb_id(info), var->xres, var->yres, var->xres_virtual,
             var->yres_virtual, var->xoffset, var->yoffset, var->bits_per_pixel);
    fb_var_to_mi(&mi_var, var);
    return MI_FB_PanDisplay(fb_id(info), &mi_var) ? -EINVAL : 0;
}

static int fb_layer_set_cmap(struct fb_cmap *cmap, struct fb_info *info)
{
    MI_FB_Cmap_t mi_cmap = {
        .u32Start   = cmap->start,
        .u32Len     = cmap->len,
        .pu16Red    = cmap->red,
        .pu16Green  = cmap->green,
        .pu16Blue   = cmap->blue,
        .pu16Transp = cmap->transp,
    };

    fb_debug("[fb:%d] cmap %u+%u\n", fb_id(info), cmap->start, cmap->len);
    if (!MI_FB_SetCmap(fb_id(info), &mi_cmap))
        return 0;
    printk(KERN_ERR "mi_fb: [fb:%d] set cmap failed\n", fb_id(info));
    return -EINVAL;
}

static int fb_layer_mmap(struct fb_info *info, struct vm_area_struct *vma)
{
    if (!info->fix.smem_start)
        return -ENOTTY;
    fb_debug("[fb:%d] mmap %lx-%lx page %lx\n", fb_id(info), vma->vm_start, vma->vm_end, vma->vm_pgoff);
    vma->vm_page_prot = pgprot_noncached(vma->vm_page_prot);
    return vm_iomap_memory(vma, CamOsMemMiuToPhys(info->fix.smem_start), info->fix.smem_len);
}

static void fb_layer_fillrect(struct fb_info *info, const struct fb_fillrect *rect)
{
#ifdef CONFIG_FB_VIRTUAL
    sys_fillrect(info, rect);
#endif
}

static void fb_layer_copyarea(struct fb_info *info, const struct fb_copyarea *area)
{
#ifdef CONFIG_FB_VIRTUAL
    sys_copyarea(info, area);
#endif
}

static void fb_layer_imageblit(struct fb_info *info, const struct fb_image *image)
{
#ifdef CONFIG_FB_VIRTUAL
    sys_imageblit(info, image);
#endif
}

static void fb_print_attr(MI_U8 id, unsigned int cmd, const union fb_attr *attr)
{
    const char *op = (_IOC_DIR(cmd) & _IOC_WRITE) ? "set" : "get";

    switch (cmd)
    {
        case FBIOGET_SCREEN_LOCATION:
        case FBIOSET_SCREEN_LOCATION:
            fb_debug("[fb:%d] %s location %ux%u at %u,%u\n", id, op, attr->location.u16Width,
                     attr->location.u16Height, attr->location.u16Xpos, attr->location.u16Ypos);
            break;
        case FBIOGET_SHOW:
        case FBIOSET_SHOW:
            fb_debug("[fb:%d] %s show %d\n", id, op, attr->shown);
            break;
        case FBIOGET_GLOBAL_ALPHA:
        case FBIOSET_GLOBAL_ALPHA:
            fb_debug("[fb:%d] %s alpha mode %u alpha0 %u alpha1 %u global %u plane %u\n", id, op,
                     attr->alpha.u8AlphaMode, attr->alpha.u8Alpha0, attr->alpha.u8Alpha1, attr->alpha.u8GlobalAlpha,
                     attr->alpha.u16PlaneAlpha);
            break;
        case FBIOGET_COLORKEY:
        case FBIOSET_COLORKEY:
            fb_debug("[fb:%d] %s color key %d rgb %u,%u,%u\n", id, op, attr->key.bKeyEnable, attr->key.u8Red,
                     attr->key.u8Green, attr->key.u8Blue);
            break;
        case FBIOGET_DISPLAYLAYER_ATTRIBUTES:
        case FBIOSET_DISPLAYLAYER_ATTRIBUTES:
            fb_debug("[fb:%d] %s layer %ux%u at %u,%u buffer %ux%u screen %ux%u\n", id, op, attr->layer.u32dstWidth,
                     attr->layer.u32dstHeight, attr->layer.u32Xpos, attr->layer.u32YPos, attr->layer.u32DisplayWidth,
                     attr->layer.u32DisplayHeight, attr->layer.u32ScreenWidth, attr->layer.u32ScreenHeight);
            fb_debug("[fb:%d] %s layer premul %d format %d output %d plane %d mask 0x%x\n", id, op,
                     attr->layer.bPreMul, attr->layer.eFbColorFmt, attr->layer.eFbOutputColorSpace,
                     attr->layer.eFbDestDisplayPlane, attr->layer.u32SetAttrMask);
            break;
        case FBIOGET_CURSOR_ATTRIBUTE:
        case FBIOSET_CURSOR_ATTRIBUTE:
            fb_debug("[fb:%d] %s cursor at %u,%u hot spot %u,%u shown %d mask 0x%x\n", id, op, attr->cursor.u32XPos,
                     attr->cursor.u32YPos, attr->cursor.u32HotSpotX, attr->cursor.u32HotSpotY, attr->cursor.bShown,
                     attr->cursor.u16CursorAttrMask);
            fb_debug("[fb:%d] %s cursor image %ux%u pitch %u format %d\n", id, op,
                     attr->cursor.stCursorImageInfo.u32Width, attr->cursor.stCursorImageInfo.u32Height,
                     attr->cursor.stCursorImageInfo.u32Pitch, attr->cursor.stCursorImageInfo.eColorFmt);
            break;
        case FBIOGET_COMPRESSIONINFO:
        case FBIOSET_COMPRESSIONINFO:
            fb_debug("[fb:%d] %s compression %d split %d transform %d format %d %ux%u\n", id, op,
                     attr->compression.bEnable, attr->compression.bBlockSplit, attr->compression.bColorTransform,
                     attr->compression.eColorFmt, attr->compression.u16Width, attr->compression.u16Height);
            break;
    }
}

static MI_S32 fb_get_attr(MI_U8 id, unsigned int cmd, union fb_attr *attr)
{
    switch (cmd)
    {
        case FBIOGET_SCREEN_LOCATION:
            return MI_FB_GetScreenLocation(id, &attr->location);
        case FBIOGET_SHOW:
            return MI_FB_GetShow(id, &attr->shown);
        case FBIOGET_GLOBAL_ALPHA:
            return MI_FB_GetAlpha(id, &attr->alpha);
        case FBIOGET_COLORKEY:
            return MI_FB_GetColorKey(id, &attr->key);
        case FBIOGET_DISPLAYLAYER_ATTRIBUTES:
            return MI_FB_GetDisplayLayerAttr(id, &attr->layer);
        case FBIOGET_CURSOR_ATTRIBUTE:
            return MI_FB_GetCursorAttr(id, &attr->cursor);
        case FBIOGET_COMPRESSIONINFO:
            return MI_FB_GetCompressionInfo(id, &attr->compression);
    }
    return MI_ERR_FB_NOT_SUPPORT;
}

static MI_S32 fb_set_layer(struct fb_info *info, MI_FB_DisplayLayerAttr_t *layer)
{
    const MI_U32 screen = E_MI_FB_DISPLAYLAYER_ATTR_MASK_BUFFER_SIZE | E_MI_FB_DISPLAYLAYER_ATTR_MASK_COLOR_FMB;

    if (!MI_FB_SetDisplayLayerAttr(fb_id(info), layer) && (layer->u32SetAttrMask & screen))
        fb_read_screen(fb_id(info), info);
    return MI_SUCCESS;
}

static MI_S32 fb_set_attr(struct fb_info *info, unsigned int cmd, union fb_attr *attr)
{
    switch (cmd)
    {
        case FBIOSET_SCREEN_LOCATION:
            return MI_FB_SetScreenLocation(fb_id(info), &attr->location);
        case FBIOSET_SHOW:
            return MI_FB_SetShow(fb_id(info), attr->shown);
        case FBIOSET_GLOBAL_ALPHA:
            return MI_FB_SetAlpha(fb_id(info), &attr->alpha);
        case FBIOSET_COLORKEY:
            return MI_FB_SetColorKey(fb_id(info), &attr->key);
        case FBIOSET_DISPLAYLAYER_ATTRIBUTES:
            return fb_set_layer(info, &attr->layer);
        case FBIOSET_CURSOR_ATTRIBUTE:
            return MI_FB_SetCursorAttr(fb_id(info), &attr->cursor);
        case FBIOSET_COMPRESSIONINFO:
            return MI_FB_SetCompressionInfo(fb_id(info), &attr->compression);
    }
    return MI_ERR_FB_NOT_SUPPORT;
}

static int fb_layer_ioctl(struct fb_info *info, unsigned int cmd, unsigned long arg)
{
    union fb_attr attr;
    void __user * user = (void __user *)arg;

    if (cmd == FBIO_WAITFORVSYNC)
        return MI_FB_WaitForVsync(fb_id(info)) ? -EINVAL : 0;
    if (_IOC_TYPE(cmd) != FB_IOC_MAGIC)
        return -ENOTTY;
    if (_IOC_SIZE(cmd) > sizeof(attr))
        return -EINVAL;
    memset(&attr, 0, sizeof(attr));
    if (_IOC_DIR(cmd) & _IOC_WRITE)
    {
        if (copy_from_user(&attr, user, _IOC_SIZE(cmd)))
            return -EFAULT;
        fb_print_attr(fb_id(info), cmd, &attr);
        return fb_set_attr(info, cmd, &attr) ? -EINVAL : 0;
    }
    if (fb_get_attr(fb_id(info), cmd, &attr))
        return -EINVAL;
    fb_print_attr(fb_id(info), cmd, &attr);
    return copy_to_user(user, &attr, _IOC_SIZE(cmd)) ? -EFAULT : 0;
}

static struct fb_ops fb_layer_ops = {
    .owner           = THIS_MODULE,
    .fb_open         = fb_layer_open,
    .fb_release      = fb_layer_release,
    .fb_destroy      = fb_layer_destroy,
    .fb_check_var    = fb_layer_check_var,
    .fb_set_par      = fb_layer_set_par,
    .fb_pan_display  = fb_layer_pan,
    .fb_setcmap      = fb_layer_set_cmap,
    .fb_mmap         = fb_layer_mmap,
    .fb_fillrect     = fb_layer_fillrect,
    .fb_copyarea     = fb_layer_copyarea,
    .fb_imageblit    = fb_layer_imageblit,
    .fb_ioctl        = fb_layer_ioctl,
    .fb_compat_ioctl = fb_layer_ioctl,
};

static void fb_debug_show(CamProcSeqFile_t *file, void *data)
{
    CamProcSeqPrintf(file,
                     "debug_switch=%d\n"
                     "Please input `echo 1/0 > /proc/" FB_PROC_DIR "/debug_switch` to on/off debug.\n",
                     fb_debug_switch);
}

static void fb_debug_write(char __user *buf, int len, void *data)
{
    if (buf)
        fb_debug_switch = CamOsStrtoul(buf, NULL, 10) != 0;
}

static int fb_add_layer(MI_U8 id)
{
    struct fb_info *info = framebuffer_alloc(0, NULL);
    int             ret;

    if (!info)
        return -ENOMEM;
    info->fbops = &fb_layer_ops;
    info->flags = FBINFO_FLAG_DEFAULT;
    ret         = fb_read_screen(id, info);
    if (ret)
        goto release;
    ret = fb_alloc_cmap(&info->cmap, FB_CMAP_LEN, 0);
    if (ret)
        goto release;
    ret = register_framebuffer(info);
    if (ret)
        goto free_cmap;
    if (id == 0)
        fb_first_node = info->node;
    fb_layers[id] = info;
    return 0;

free_cmap:
    fb_dealloc_cmap(&info->cmap);
release:
    framebuffer_release(info);
    return ret;
}

void MI_FB_IOCTL_Insmod(const char *name)
{
    struct proc_dir_entry *dir;
    int                    ret = 0;

    CamOsPrintf("module [%s] init\n", name);
    if (MI_FB_Init())
    {
        printk(KERN_ERR "mi_fb: init failed\n");
        return;
    }
    while (!ret && fb_layer_count < FB_LAYERS_MAX)
    {
        ret = fb_add_layer(fb_layer_count);
        if (!ret)
            fb_layer_count++;
    }
    if (!fb_layer_count)
    {
        printk(KERN_ERR "mi_fb: no layer: %d\n", ret);
        return;
    }
    dir = CamProcMkdir(FB_PROC_DIR, NULL);
    if (!dir || !CamProcCreate("debug_switch", dir, fb_debug_show, fb_debug_write, NULL))
        printk(KERN_ERR "mi_fb: no /proc/" FB_PROC_DIR "/debug_switch\n");
}

void MI_FB_IOCTL_Rmmod(const char *name)
{
    struct fb_info *info;

    CamOsPrintf("module [%s] deinit\n", name);
    remove_proc_subtree(FB_PROC_DIR, NULL);
    while (fb_layer_count)
    {
        info = fb_layers[--fb_layer_count];
        unregister_framebuffer(info);
        fb_dealloc_cmap(&info->cmap);
        framebuffer_release(info);
    }
    MI_FB_DeInit();
}

EXPORT_SYMBOL(MI_FB_Init);
EXPORT_SYMBOL(MI_FB_DeInit);
EXPORT_SYMBOL(MI_FB_Open);
EXPORT_SYMBOL(MI_FB_Close);
EXPORT_SYMBOL(MI_FB_Mmap);
EXPORT_SYMBOL(MI_FB_Munmap);
EXPORT_SYMBOL(MI_FB_PanDisplay);
EXPORT_SYMBOL(MI_FB_WaitForVsync);
EXPORT_SYMBOL(MI_FB_GetVarScreenInfo);
EXPORT_SYMBOL(MI_FB_SetVarScreenInfo);
EXPORT_SYMBOL(MI_FB_GetFixScreenInfo);
EXPORT_SYMBOL(MI_FB_GetScreenLocation);
EXPORT_SYMBOL(MI_FB_SetScreenLocation);
EXPORT_SYMBOL(MI_FB_GetDisplayLayerAttr);
EXPORT_SYMBOL(MI_FB_SetDisplayLayerAttr);
EXPORT_SYMBOL(MI_FB_GetCursorAttr);
EXPORT_SYMBOL(MI_FB_SetCursorAttr);
EXPORT_SYMBOL(MI_FB_GetAlpha);
EXPORT_SYMBOL(MI_FB_SetAlpha);
EXPORT_SYMBOL(MI_FB_GetColorKey);
EXPORT_SYMBOL(MI_FB_SetColorKey);
EXPORT_SYMBOL(MI_FB_GetCmap);
EXPORT_SYMBOL(MI_FB_SetCmap);
EXPORT_SYMBOL(MI_FB_GetShow);
EXPORT_SYMBOL(MI_FB_SetShow);
EXPORT_SYMBOL(MI_FB_GetCompressionInfo);
EXPORT_SYMBOL(MI_FB_SetCompressionInfo);

MI_MODULE(fb);
