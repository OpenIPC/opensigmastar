#ifndef _FB_IOCTL_H_
#define _FB_IOCTL_H_

#ifdef __KERNEL__
#include <linux/ioctl.h>
#else
#include <sys/ioctl.h>
#endif

typedef struct MI_FB_ColorKey_s MI_FB_ColorKey_t;
typedef struct MI_FB_CursorAttr_s MI_FB_CursorAttr_t;
typedef struct MI_FB_CursorImage_s MI_FB_CursorImage_t;
typedef struct MI_FB_DisplayLayerAttr_s MI_FB_DisplayLayerAttr_t;
typedef struct MI_FB_GlobalAlpha_s MI_FB_GlobalAlpha_t;
typedef struct MI_FB_Rectangle_s MI_FB_Rectangle_t;

#include "mi_common_datatype.h"
#include "mi_fb_datatype.h"

typedef struct
{
    MI_U8 u8FbId;
    MI_U32 u32Size;
    void *pVirAddr;
} MI_FB_IoctlMmap_t;

typedef struct
{
    MI_U8 u8FbId;
    MI_FB_VarScreenInfo_t stVarScreenInfo;
} MI_FB_IoctlPanDisplay_t;

typedef struct
{
    MI_U8 u8FbId;
    MI_FB_VarScreenInfo_t stVarScreenInfo;
} MI_FB_IoctlVarScreenInfo_t;

typedef struct
{
    MI_U8 u8FbId;
    MI_FB_FixScreenInfo_t stFixScreenInfo;
} MI_FB_IoctlFixScreenInfo_t;

typedef struct
{
    MI_U8 u8FbId;
    MI_U32 u32Size;
    void *pVirAddr;
} MI_FB_IoctlMunmap_t;

typedef struct
{
    MI_U8 u8FbId;
    MI_FB_Rectangle_t stWinRect;
} MI_FB_IoctlWinRect_t;

typedef struct
{
    MI_U8 u8FbId;
    MI_FB_DisplayLayerAttr_t stDisplayLayerAttr;
} MI_FB_IoctlDisplayLayerAttr_t;

typedef struct
{
    MI_U8 u8FbId;
    MI_FB_CursorAttr_t stCursorAttr;
} MI_FB_IoctlCursorAttr_t;

typedef struct
{
    MI_U8 u8FbId;
    MI_FB_CursorImage_t stCursorImage;
    union
    {
        char *data;
        MI_PTR64 _p64Reserved;
    };
} MI_FB_IoctlCursorImageInfo_t;

typedef struct
{
    MI_U8 u8FbId;
    MI_FB_GlobalAlpha_t stAlpha;
} MI_FB_IoctlAlpha_t;

typedef struct
{
    MI_U8 u8FbId;
    MI_FB_ColorKey_t stClrKey;
} MI_FB_IoctlClrKey_t;

typedef struct
{
    MI_U8 u8FbId;
    MI_FB_Cmap_t stCmap;
} MI_FB_IoctlCmap_t;

typedef struct
{
    MI_U8 u8FbId;
    MI_BOOL bShown;
} MI_FB_IoctlShow_t;

typedef struct
{
    MI_U8 u8FbId;
    MI_FB_Compression_t stCompression;
} MI_FB_IoctlCompression_t;

typedef struct
{
    MI_U8 u8FbId;
    MI_BOOL bKernelMode;
} MI_FB_IoctlOpenInfo_t;

typedef enum
{
    E_MI_FB_CMD_INIT = 0,
    E_MI_FB_CMD_DEINIT,
    E_MI_FB_CMD_OPEN,
    E_MI_FB_CMD_CLOSE,
    E_MI_FB_CMD_MMAP,
    E_MI_FB_CMD_PAN_DISPLAY,
    E_MI_FB_CMD_WAIT_FOR_VSYNC,
    E_MI_FB_CMD_GET_VAR_SCREENINFO,
    E_MI_FB_CMD_SET_VAR_SCREENINFO,
    E_MI_FB_CMD_GET_FIX_SCREENINFO,
    E_MI_FB_CMD_MUNMAP,
    E_MI_FB_CMD_GET_SCREEN_LOCATION,
    E_MI_FB_CMD_SET_SCREEN_LOCATION,
    E_MI_FB_CMD_GET_DISPLAYLAYER_ATTR,
    E_MI_FB_CMD_SET_DISPLAYLAYER_ATTR,
    E_MI_FB_CMD_GET_CURSOR_ATTR,
    E_MI_FB_CMD_SET_CURSOR_ATTR,
    E_MI_FB_CMD_GET_ALPHA,
    E_MI_FB_CMD_SET_ALPHA,
    E_MI_FB_CMD_GET_COLORKEY,
    E_MI_FB_CMD_SET_COLORKEY,
    E_MI_FB_CMD_SET_CMAP,
    E_MI_FB_CMD_GET_CMAP,
    E_MI_FB_CMD_GET_SHOW,
    E_MI_FB_CMD_SET_SHOW,
    E_MI_FB_CMD_SET_COMPRESSIONINFO,
    E_MI_FB_CMD_GET_COMPRESSIONINFO,
    E_MI_FB_CMD_GET_CURSOR_IMAGEINFO,
    E_MI_FB_CMD_MAX,
} MI_FB_Cmd_e;

#define MI_FB_IOC_MAGIC ('i')

#define MI_FB_INIT _IOW(MI_FB_IOC_MAGIC, E_MI_FB_CMD_INIT, MI_U32)
#define MI_FB_DEINIT _IOW(MI_FB_IOC_MAGIC, E_MI_FB_CMD_DEINIT, MI_U32)
#ifdef CHIP_IFORD
#define MI_FB_OPEN _IOW(MI_FB_IOC_MAGIC, E_MI_FB_CMD_OPEN, MI_U8)
#else
#define MI_FB_OPEN _IOW(MI_FB_IOC_MAGIC, E_MI_FB_CMD_OPEN, MI_FB_IoctlOpenInfo_t)
#endif
#define MI_FB_CLOSE _IOW(MI_FB_IOC_MAGIC, E_MI_FB_CMD_CLOSE, MI_U8)
#define MI_FB_MMAP _IOWR(MI_FB_IOC_MAGIC, E_MI_FB_CMD_MMAP, MI_FB_IoctlMmap_t)
#define MI_FB_PAN_DISPLAY _IOW(MI_FB_IOC_MAGIC, E_MI_FB_CMD_PAN_DISPLAY, MI_FB_IoctlPanDisplay_t)
#define MI_FB_WAIT_FOR_VSYNC _IOW(MI_FB_IOC_MAGIC, E_MI_FB_CMD_WAIT_FOR_VSYNC, MI_U8)
#define MI_FB_GET_VAR_SCREENINFO _IOWR(MI_FB_IOC_MAGIC, E_MI_FB_CMD_GET_VAR_SCREENINFO, MI_FB_IoctlVarScreenInfo_t)
#define MI_FB_SET_VAR_SCREENINFO _IOW(MI_FB_IOC_MAGIC, E_MI_FB_CMD_SET_VAR_SCREENINFO, MI_FB_IoctlVarScreenInfo_t)
#define MI_FB_GET_FIX_SCREENINFO _IOWR(MI_FB_IOC_MAGIC, E_MI_FB_CMD_GET_FIX_SCREENINFO, MI_FB_IoctlFixScreenInfo_t)
#define MI_FB_MUNMAP _IOW(MI_FB_IOC_MAGIC, E_MI_FB_CMD_MUNMAP, MI_FB_IoctlMunmap_t)
#define MI_FB_GET_SCREEN_LOCATION _IOWR(MI_FB_IOC_MAGIC, E_MI_FB_CMD_GET_SCREEN_LOCATION, MI_FB_IoctlWinRect_t)
#define MI_FB_SET_SCREEN_LOCATION _IOW(MI_FB_IOC_MAGIC, E_MI_FB_CMD_SET_SCREEN_LOCATION, MI_FB_IoctlWinRect_t)
#define MI_FB_GET_DISPLAYLAYER_ATTR _IOWR(MI_FB_IOC_MAGIC, E_MI_FB_CMD_GET_DISPLAYLAYER_ATTR, MI_FB_IoctlDisplayLayerAttr_t)
#define MI_FB_SET_DISPLAYLAYER_ATTR _IOW(MI_FB_IOC_MAGIC, E_MI_FB_CMD_SET_DISPLAYLAYER_ATTR, MI_FB_IoctlDisplayLayerAttr_t)
#define MI_FB_GET_CURSOR_ATTR _IOWR(MI_FB_IOC_MAGIC, E_MI_FB_CMD_GET_CURSOR_ATTR, MI_FB_IoctlCursorAttr_t)
#define MI_FB_SET_CURSOR_ATTR _IOW(MI_FB_IOC_MAGIC, E_MI_FB_CMD_SET_CURSOR_ATTR, MI_FB_IoctlCursorAttr_t)
#define MI_FB_GET_ALPHA _IOWR(MI_FB_IOC_MAGIC, E_MI_FB_CMD_GET_ALPHA, MI_FB_IoctlAlpha_t)
#define MI_FB_SET_ALPHA _IOW(MI_FB_IOC_MAGIC, E_MI_FB_CMD_SET_ALPHA, MI_FB_IoctlAlpha_t)
#define MI_FB_GET_COLORKEY _IOWR(MI_FB_IOC_MAGIC, E_MI_FB_CMD_GET_COLORKEY, MI_FB_IoctlClrKey_t)
#define MI_FB_SET_COLORKEY _IOW(MI_FB_IOC_MAGIC, E_MI_FB_CMD_SET_COLORKEY, MI_FB_IoctlClrKey_t)
#define MI_FB_SET_CMAP _IOW(MI_FB_IOC_MAGIC, E_MI_FB_CMD_SET_CMAP, MI_FB_IoctlCmap_t)
#define MI_FB_GET_CMAP _IOWR(MI_FB_IOC_MAGIC, E_MI_FB_CMD_GET_CMAP, MI_FB_IoctlCmap_t)
#define MI_FB_GET_SHOW _IOWR(MI_FB_IOC_MAGIC, E_MI_FB_CMD_GET_SHOW, MI_FB_IoctlShow_t)
#define MI_FB_SET_SHOW _IOW(MI_FB_IOC_MAGIC, E_MI_FB_CMD_SET_SHOW, MI_FB_IoctlShow_t)
#define MI_FB_SET_COMPRESSIONINFO _IOW(MI_FB_IOC_MAGIC, E_MI_FB_CMD_SET_COMPRESSIONINFO, MI_FB_IoctlCompression_t)
#define MI_FB_GET_COMPRESSIONINFO _IOWR(MI_FB_IOC_MAGIC, E_MI_FB_CMD_GET_COMPRESSIONINFO, MI_FB_IoctlCompression_t)
#define MI_FB_GET_CURSOR_IMAGEINFO _IOWR(MI_FB_IOC_MAGIC, E_MI_FB_CMD_GET_CURSOR_IMAGEINFO, MI_FB_IoctlCursorImageInfo_t)

#endif
