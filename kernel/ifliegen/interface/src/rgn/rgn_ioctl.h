#ifndef _RGN_IOCTL_H_
#define _RGN_IOCTL_H_

typedef struct MI_RGN_AttachToChnPara_s MI_RGN_AttachToChnPara_t;
typedef struct MI_RGN_Attr_s MI_RGN_Attr_t;
typedef struct MI_RGN_Bitmap_s MI_RGN_Bitmap_t;
typedef struct MI_RGN_CanvasInfo_s MI_RGN_CanvasInfo_t;
typedef struct MI_RGN_ChnPortParam_s MI_RGN_ChnPortParam_t;
typedef struct MI_RGN_ChnPort_s MI_RGN_ChnPort_t;
typedef struct MI_RGN_ColorInvertAttr_s MI_RGN_ColorInvertAttr_t;
typedef struct MI_RGN_CreatePara_s MI_RGN_CreatePara_t;
typedef struct MI_RGN_DetachFromChnPara_s MI_RGN_DetachFromChnPara_t;
typedef struct MI_RGN_GetCanvasInfoPara_s MI_RGN_GetCanvasInfoPara_t;
typedef struct MI_RGN_GetCanvasVirtAddrPara_s MI_RGN_GetCanvasVirtAddrPara_t;
typedef struct MI_RGN_GetLumaPara_s MI_RGN_GetLumaPara_t;
typedef struct MI_RGN_GetLumaVirtAddrPara_s MI_RGN_GetLumaVirtAddrPara_t;
typedef struct MI_RGN_LumaInfo_s MI_RGN_LumaInfo_t;
typedef struct MI_RGN_SetBitMapPara_s MI_RGN_SetBitMapPara_t;
typedef struct MI_RGN_SetColorInvertAttrPara_s MI_RGN_SetColorInvertAttrPara_t;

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
