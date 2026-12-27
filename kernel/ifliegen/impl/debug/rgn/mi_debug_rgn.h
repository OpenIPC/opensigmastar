#ifndef _MI_DEBUG_RGN_H_
#define _MI_DEBUG_RGN_H_

typedef struct MI_RGN_Attr_s MI_RGN_Attr_t;
typedef struct MI_RGN_CanvasInfo_s MI_RGN_CanvasInfo_t;
typedef struct MI_RGN_ChnPortParam_s MI_RGN_ChnPortParam_t;
typedef struct MI_RGN_ChnPort_s MI_RGN_ChnPort_t;
typedef struct MI_RGN_ColorInvertAttr_s MI_RGN_ColorInvertAttr_t;
typedef struct MI_RGN_Debug_DumpChnPortListHead_s MI_RGN_Debug_DumpChnPortListHead_t;
typedef struct MI_RGN_Debug_DumpChnPort_s MI_RGN_Debug_DumpChnPort_t;
typedef struct MI_RGN_Debug_DumpColorInvertInfo_s MI_RGN_Debug_DumpColorInvertInfo_t;
typedef struct MI_RGN_Debug_DumpFrontBufferInfo_s MI_RGN_Debug_DumpFrontBufferInfo_t;
typedef struct MI_RGN_OsdAlphaAttr_s MI_RGN_OsdAlphaAttr_t;
typedef struct MI_RGN_Point_s MI_RGN_Point_t;
typedef struct MI_RGN_Size_s MI_RGN_Size_t;
typedef struct mi_rgn_BufInfo_s mi_rgn_BufInfo_t;
typedef struct mi_rgn_DrvCapability_s mi_rgn_DrvCapability_t;
typedef struct mi_rgn_ModRefOpsParam_s mi_rgn_ModRefOpsParam_t;
typedef struct mi_rgn_TimeCntFifo_s mi_rgn_TimeCntFifo_t;
struct CamOsListHead_t;

#include "cam_os_wrapper.h"
#include "mi_common_datatype.h"
#include "mi_rgn_datatype.h"
#include "mi_rgn_datatype_internal.h"

struct MI_RGN_Debug_DumpFrontBufferInfo_s
{
    MI_BOOL bShow;
    mi_rgn_BufInfo_t stFrontBuf;
    MI_RGN_OsdAlphaAttr_t stOsdAlphaAttr;
    MI_RGN_Point_t stPoint;
    MI_U8 u8PaletteIdx;
    MI_U8 u8MulListCnt;
    MI_U8 u8OsdCnt;
};

typedef struct MI_RGN_Debug_DumpFrontBufferInfo_s MI_RGN_Debug_DumpFrontBufferInfo_t;

struct MI_RGN_Debug_DumpColorInvertInfo_s
{
    MI_RGN_ColorInvertAttr_t stColorInvertAttr;
    mi_rgn_BufInfo_t stWriteBuf;
    mi_rgn_BufInfo_t stReadBuf;
    MI_U8 u8StorageMode;
    MI_U8 u8CalMode;
};

typedef struct MI_RGN_Debug_DumpColorInvertInfo_s MI_RGN_Debug_DumpColorInvertInfo_t;

struct MI_RGN_Debug_DumpChnPortListHead_s
{
    struct CamOsListHead_t stListHead;
    struct CamOsListHead_t stDumpList;
    MI_RGN_ChnPort_t stChnPort;
    MI_RGN_Debug_DumpFrontBufferInfo_t *pstFrontBuffer;
    MI_RGN_Debug_DumpColorInvertInfo_t stColorInvertInfo;
    MI_RGN_Size_t stScreenWindow;
    MI_U8 u8FrontBufferCount;
    MI_BOOL bRealtimeFlip;
    mi_rgn_TimeCntFifo_t stEnqueue;
    mi_rgn_TimeCntFifo_t stDequeue;
    MI_U32 u32EnqueueCnt;
    MI_U32 u32DequeueCnt;
    MI_U32 u32OsdRewind;
    MI_U32 u32MapRewind;
    MI_BOOL abMaskInfo[4];
};

typedef struct MI_RGN_Debug_DumpChnPortListHead_s MI_RGN_Debug_DumpChnPortListHead_t;

struct MI_RGN_Debug_DumpChnPort_s
{
    struct CamOsListHead_t stDumpList;
    MI_S32 hHandle;
    MI_RGN_Attr_t stRgnAttr;
    MI_RGN_CanvasInfo_t stBackgroundBuf;
    MI_RGN_ChnPortParam_t stChnPortPara;
};

typedef struct MI_RGN_Debug_DumpChnPort_s MI_RGN_Debug_DumpChnPort_t;

extern mi_rgn_ModRefOpsParam_t **gp_stRgnModRefDbgParam;

extern mi_rgn_DrvCapability_t g_stRgnCapablity;

#endif
