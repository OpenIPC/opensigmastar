#ifndef _RGN_IOCTL_H_
#define _RGN_IOCTL_H_

#include "mi_common_datatype.h"
#include "mi_rgn_datatype.h"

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

#endif
