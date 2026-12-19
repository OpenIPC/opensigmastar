#ifndef _MI_RGN_DATATYPE_INTERNAL_H_
#define _MI_RGN_DATATYPE_INTERNAL_H_

#include "mhal_cmdq.h"
#include "mi_common_datatype.h"
#include "mi_rgn_datatype.h"

typedef MI_VIRT MI_RGN_WIN_HANDLER;

struct mi_rgn_DrvCapability_s
{
    MI_BOOL bSupportFormat[7];
    MI_BOOL bSupportOverlap;
    MI_BOOL bSupportXposOverlap;
    MI_U8 u8MaxChannelNum;
    MI_U8 u8AttachedCoverCnt;
    MI_U8 u8AttachedOsdCnt;
    MI_U8 u8OsdHwModeCnt;
    MI_U16 u16CoverMinWidth;
    MI_U16 u16CoverMinHeight;
    MI_U16 u16CoverMaxWidth;
    MI_U16 u16CoverMaxHeight;
    MI_U16 u16OsdMinWidth;
    MI_U16 u16OsdMinHeight;
    MI_U16 u16OsdMaxWidth;
    MI_U16 u16OsdMaxHeight;
    MI_U32 u32ColorKeyValue;
};

typedef struct mi_rgn_DrvCapability_s mi_rgn_DrvCapability_t;

typedef enum
{
    E_MI_RGN_MIRFLIP_NONE = 0,
    E_MI_RGN_MIRFLIP_MIRROR = 1,
    E_MI_RGN_MIRFLIP_FLIP = 2,
    E_MI_RGN_MIRFLIP_MIRROR_FLIP = 3,
    E_MI_RGN_MIRFLIP_MAX = 4,
} mi_rgn_MirFlip_e;

typedef enum
{
    E_MI_RGN_SRC_TYPE_SCL = 0,
    E_MI_RGN_SRC_TYPE_LDC = 1,
    E_MI_RGN_SRC_TYPE_DISP_CUSR = 2,
    E_MI_RGN_SRC_TYPE_DISP_UI = 3,
    E_MI_RGN_SRC_TYPE_VENC = 4,
    E_MI_RGN_SRC_TYPE_JPE = 5,
    E_MI_RGN_SRC_TYPE_MAX = 6,
} mi_rgn_ProcessSourceType_e;

struct mi_rgn_CmdPortAttr_s
{
    MI_BOOL bEnable;
    MI_BOOL bPpBuf;
    MI_U8 u8ProcessQNum;
    MI_RGN_Size_t stSize;
    MI_RGN_Point_t stPoint;
    mi_rgn_MirFlip_e eMirFlipMode;
    mi_rgn_ProcessSourceType_e enType;
    MI_S32 s32ProcessSourceId;
};

typedef struct mi_rgn_CmdPortAttr_s mi_rgn_CmdPortAttr_t;

struct mi_rgn_ProcessCmdInfo_s
{
    MI_RGN_ChnPort_t stChnPort;
    mi_rgn_CmdPortAttr_t stChnPortAttr;
};

typedef struct mi_rgn_ProcessCmdInfo_s mi_rgn_ProcessCmdInfo_t;

struct mi_rgn_DrawWorkPts_s
{
    MI_U64 u64BlitStartPts;
    MI_U64 u64BlitEndPts;
    MI_U64 u64EnqDrawWorkPts;
};

typedef struct mi_rgn_DrawWorkPts_s mi_rgn_DrawWorkPts_t;

struct mi_rgn_DrawWorkInfo_s
{
    MI_RGN_ChnPort_t stChnPort;
    mi_rgn_DrawWorkPts_t stDrawWorkPts;
};

typedef struct mi_rgn_DrawWorkInfo_s mi_rgn_DrawWorkInfo_t;

typedef void (*mi_rgn_fpVSync)(void *);

struct mi_rgn_WindowManger_s
{
    MI_S32 (*fpSetPalette)(MI_RGN_PaletteTable_t *);
    MI_S32 (*fpGetPalette)(MI_RGN_PaletteTable_t *);
    MI_S32 (*fpGetCapability)(mi_rgn_DrvCapability_t *);
    MI_S32 (*fpCreate)(MI_RGN_WIN_HANDLER *, MI_RGN_ChnPort_t *, MI_RGN_ChnPortParam_t *, MI_RGN_Attr_t *, MI_RGN_CanvasInfo_t *);
    MI_S32 (*fpDestroy)(MI_RGN_WIN_HANDLER);
    MI_S32 (*fpSetAttr)(MI_RGN_WIN_HANDLER, MI_RGN_ChnPortParam_t *);
    MI_S32 (*fpGetAttr)(MI_RGN_WIN_HANDLER, MI_RGN_ChnPortParam_t *);
    MI_S32 (*fpGetChPort)(MI_RGN_WIN_HANDLER, MI_RGN_ChnPort_t *);
    MI_S32 (*fpBlitOsdFrontBuffer)(MI_RGN_WIN_HANDLER);
    MI_S32 (*fpCheckFrontBufferBusy)(MI_RGN_WIN_HANDLER);
    MI_S32 (*fpGetFrontBuffer)(MI_U8, MI_RGN_ChnPort_t *, MI_RGN_CanvasInfo_t *, MI_RGN_Point_t *, MI_BOOL *, MI_RGN_OsdAlphaAttr_t *, MI_U8 *, MI_U8 *);
    MI_S32 (*fpGetChnPortInfo)(MI_RGN_ChnPort_t *, MI_RGN_Size_t *, MI_RGN_Size_t *, MI_U16 *, MI_BOOL *);
    MI_S32 (*fpDisplayOnOff)(MI_RGN_ChnPort_t *, MI_U8, MI_BOOL);
    MI_S32 (*fpSetFbListCnt)(MI_RGN_ChnPort_t *, MI_BOOL, MI_U8);
    MI_S32 (*fpScaleRect)(MI_RGN_ChnPort_t *, MI_RGN_Size_t *, MI_RGN_Point_t *, MI_RGN_Size_t *, MI_RGN_Point_t *);
    MI_S32 (*fpUpdate)(mi_rgn_ProcessCmdInfo_t *, MHAL_CMDQ_CmdqInterface_t *);
    MI_S32 (*fpDone)(MI_RGN_ChnPort_t *);
    MI_S32 (*fpSetColorKey)(MI_RGN_ChnPort_t *, MI_BOOL, MI_U32);
    MI_S32 (*fpDebugRgnWin)(MI_RGN_ChnPort_t *);
    MI_S32 (*fpGetDrawWorkPts)(mi_rgn_DrawWorkInfo_t *);
    MI_S32 (*fpSetRealtimeFilp)(MI_RGN_ChnPort_t *, MI_BOOL);
    MI_S32 (*fpUpdateFbInfo)(MI_U8, MI_RGN_ChnPort_t *, MI_RGN_ChnPortParam_t *, MI_RGN_CanvasInfo_t *);
    MI_S32 (*fpClearFbInfo)(MI_U8, MI_RGN_ChnPort_t *);
    MI_S32 (*fpNotifyFbVsync)(MI_RGN_ChnPort_t *, void *, mi_rgn_fpVSync);
};

typedef struct mi_rgn_WindowManger_s mi_rgn_WindowManger_t;

struct MI_RGN_BufferManager_s
{
    MI_S32 (*fpBufferAlloc)(MI_RGN_CanvasInfo_t *, MI_U8 *, MI_U8 *, MI_BOOL);
    MI_S32 (*fpBufferDel)(MI_RGN_CanvasInfo_t *);
    MI_U32 (*fpCalStride)(MI_RGN_PixelFormat_e, MI_RGN_Size_t *);
    void (*fpBufferSetColorKeyMask)(MI_U32);
};

typedef struct MI_RGN_BufferManager_s mi_rgn_BufferManager_t;

#endif
