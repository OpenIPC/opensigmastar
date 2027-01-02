#ifndef _INTERFACE_SRC_RGN_RGN_IOCTL_H_
#define _INTERFACE_SRC_RGN_RGN_IOCTL_H_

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

struct MI_RGN_GetCanvasVirtAddrPara_s
{
    MI_RGN_HANDLE hHandle;
    MI_VIRT virtAddr;
    MI_U32 u32Length;
};

typedef struct MI_RGN_GetCanvasVirtAddrPara_s MI_RGN_GetCanvasVirtAddrPara_t;

struct MI_RGN_GetLumaVirtAddrPara_s
{
    MI_RGN_ChnPort_t stChnPort;
    MI_VIRT virtAddr;
    MI_U32 u32Length;
};

typedef struct MI_RGN_GetLumaVirtAddrPara_s MI_RGN_GetLumaVirtAddrPara_t;

struct MI_RGN_SetColorInvertAttrPara_s
{
    MI_RGN_ChnPort_t stChnPort;
    MI_RGN_ColorInvertAttr_t stColorInvertAttr;
};

typedef struct MI_RGN_SetColorInvertAttrPara_s MI_RGN_SetColorInvertAttrPara_t;

struct MI_RGN_GetLumaPara_s
{
    MI_RGN_ChnPort_t stChnPort;
    MI_RGN_LumaInfo_t stLuma;
};

typedef struct MI_RGN_GetLumaPara_s MI_RGN_GetLumaPara_t;

#endif
