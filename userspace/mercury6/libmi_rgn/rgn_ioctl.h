#ifndef _RGN_IOCTL_H_
#define _RGN_IOCTL_H_

#include <linux/ioctl.h>
#include "mi_common_datatype.h"
#include "mi_rgn_datatype.h"

typedef enum
{
    E_MI_RGN_CMD_INIT,
    E_MI_RGN_CMD_DEINIT,
    E_MI_RGN_CMD_CREATE,
    E_MI_RGN_CMD_DESTROY,
    E_MI_RGN_CMD_GET_ATTR,
    E_MI_RGN_CMD_SET_BITMAP,
    E_MI_RGN_CMD_ATTACH_TO_CHN,
    E_MI_RGN_CMD_DETACH_FROM_CHN,
    E_MI_RGN_CMD_SET_DISPLAY_ATTR,
    E_MI_RGN_CMD_GET_DISPLAY_ATTR,
    E_MI_RGN_CMD_GET_CANVAS_INFO,
    E_MI_RGN_CMD_UPDATE_CANVAS,
    E_MI_RGN_CMD_SCALE_RECT,
    E_MI_RGN_CMD_MAX,
} MI_RGN_Cmd_e;

struct MI_RGN_CreatePara_s
{
    MI_RGN_HANDLE hHandle;
    MI_RGN_Attr_t stRegion;
};

typedef struct MI_RGN_CreatePara_s MI_RGN_CreatePara_t;

struct MI_RGN_SetBitMapPara_s
{
    MI_RGN_HANDLE hHandle;
    MI_RGN_Bitmap_t stBitmap;
};

typedef struct MI_RGN_SetBitMapPara_s MI_RGN_SetBitMapPara_t;

struct MI_RGN_AttachToChnPara_s
{
    MI_RGN_HANDLE hHandle;
    MI_RGN_ChnPort_t stChnPort;
    MI_RGN_ChnPortParam_t stChnAttr;
};

typedef struct MI_RGN_AttachToChnPara_s MI_RGN_AttachToChnPara_t;

struct MI_RGN_DetachFromChnPara_s
{
    MI_RGN_HANDLE hHandle;
    MI_RGN_ChnPort_t stChnPort;
};

typedef struct MI_RGN_DetachFromChnPara_s MI_RGN_DetachFromChnPara_t;

struct MI_RGN_GetCanvasInfoPara_s
{
    MI_RGN_HANDLE hHandle;
    MI_RGN_CanvasInfo_t stCanvasInfo;
};

typedef struct MI_RGN_GetCanvasInfoPara_s MI_RGN_GetCanvasInfoPara_t;

struct MI_RGN_ScaleRectPara_s
{
    MI_RGN_ChnPort_t stChnPort;
    MI_RGN_Size_t stCanvasSize;
    MI_RGN_Size_t stScreenSize;
};

typedef struct MI_RGN_ScaleRectPara_s MI_RGN_ScaleRectPara_t;

#define MI_RGN_INIT _IOW('i', E_MI_RGN_CMD_INIT, MI_U64)
#define MI_RGN_DEINIT _IO('i', E_MI_RGN_CMD_DEINIT)
#define MI_RGN_CREATE _IOW('i', E_MI_RGN_CMD_CREATE, MI_RGN_CreatePara_t)
#define MI_RGN_DESTROY _IOW('i', E_MI_RGN_CMD_DESTROY, MI_RGN_HANDLE)
#define MI_RGN_GET_ATTR _IOWR('i', E_MI_RGN_CMD_GET_ATTR, MI_RGN_CreatePara_t)
#define MI_RGN_SET_BITMAP _IOW('i', E_MI_RGN_CMD_SET_BITMAP, MI_RGN_SetBitMapPara_t)
#define MI_RGN_ATTACH_TO_CHN _IOW('i', E_MI_RGN_CMD_ATTACH_TO_CHN, MI_RGN_AttachToChnPara_t)
#define MI_RGN_DETACH_FROM_CHN _IOW('i', E_MI_RGN_CMD_DETACH_FROM_CHN, MI_RGN_DetachFromChnPara_t)
#define MI_RGN_SET_DISPLAY_ATTR _IOW('i', E_MI_RGN_CMD_SET_DISPLAY_ATTR, MI_RGN_AttachToChnPara_t)
#define MI_RGN_GET_DISPLAY_ATTR _IOWR('i', E_MI_RGN_CMD_GET_DISPLAY_ATTR, MI_RGN_AttachToChnPara_t)
#define MI_RGN_GET_CANVAS_INFO _IOWR('i', E_MI_RGN_CMD_GET_CANVAS_INFO, MI_RGN_GetCanvasInfoPara_t)
#define MI_RGN_UPDATE_CANVAS _IOW('i', E_MI_RGN_CMD_UPDATE_CANVAS, MI_RGN_HANDLE)
#define MI_RGN_SCALE_RECT _IOW('i', E_MI_RGN_CMD_SCALE_RECT, MI_RGN_ScaleRectPara_t)

#endif
