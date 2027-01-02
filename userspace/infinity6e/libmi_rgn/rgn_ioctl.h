#ifndef _RGN_IOCTL_H_
#define _RGN_IOCTL_H_

#include <sys/ioctl.h>

typedef struct MI_RGN_CreatePara_s
{
    MI_RGN_HANDLE hHandle;
    MI_RGN_Attr_t stRegion;
} MI_RGN_CreatePara_t;

typedef struct MI_RGN_SetBitMapPara_s
{
    MI_RGN_HANDLE hHandle;
    MI_RGN_Bitmap_t stBitmap;
} MI_RGN_SetBitMapPara_t;

typedef struct MI_RGN_AttachToChnPara_s
{
    MI_RGN_HANDLE hHandle;
    MI_RGN_ChnPort_t stChnPort;
    MI_RGN_ChnPortParam_t stChnAttr;
} MI_RGN_AttachToChnPara_t;

typedef struct MI_RGN_DetachFromChnPara_s
{
    MI_RGN_HANDLE hHandle;
    MI_RGN_ChnPort_t stChnPort;
} MI_RGN_DetachFromChnPara_t;

typedef struct MI_RGN_GetCanvasInfoPara_s
{
    MI_RGN_HANDLE hHandle;
    MI_RGN_CanvasInfo_t stCanvasInfo;
} MI_RGN_GetCanvasInfoPara_t;

typedef struct MI_RGN_ScaleRectPara_s
{
    MI_RGN_ChnPort_t stChnPort;
    MI_RGN_Size_t stCanvasSize;
    MI_RGN_Size_t stScreenSize;
} MI_RGN_ScaleRectPara_t;

typedef struct MI_RGN_InitPara_s
{
    MI_RGN_PaletteTable_t *pstPaletteTable;
    MI_U32 u32Reserved;
} MI_RGN_InitPara_t;

#define MI_RGN_INIT             _IOW('i', 0, MI_RGN_InitPara_t)
#define MI_RGN_DEINIT           _IO('i', 1)
#define MI_RGN_CREATE           _IOW('i', 2, MI_RGN_CreatePara_t)
#define MI_RGN_DESTROY          _IOW('i', 3, MI_RGN_HANDLE)
#define MI_RGN_GET_ATTR         _IOWR('i', 4, MI_RGN_CreatePara_t)
#define MI_RGN_SET_BIT_MAP      _IOW('i', 5, MI_RGN_SetBitMapPara_t)
#define MI_RGN_ATTACH_TO_CHN    _IOW('i', 6, MI_RGN_AttachToChnPara_t)
#define MI_RGN_DETACH_FROM_CHN  _IOW('i', 7, MI_RGN_DetachFromChnPara_t)
#define MI_RGN_SET_DISPLAY_ATTR _IOW('i', 8, MI_RGN_AttachToChnPara_t)
#define MI_RGN_GET_DISPLAY_ATTR _IOWR('i', 9, MI_RGN_AttachToChnPara_t)
#define MI_RGN_GET_CANVAS_INFO  _IOWR('i', 10, MI_RGN_GetCanvasInfoPara_t)
#define MI_RGN_UPDATE_CANVAS    _IOW('i', 11, MI_RGN_HANDLE)
#define MI_RGN_SCALE_RECT       _IOW('i', 12, MI_RGN_ScaleRectPara_t)

#endif
