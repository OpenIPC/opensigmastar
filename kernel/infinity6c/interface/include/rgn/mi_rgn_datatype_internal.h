#ifndef _INTERFACE_INCLUDE_RGN_MI_RGN_DATATYPE_INTERNAL_H_
#define _INTERFACE_INCLUDE_RGN_MI_RGN_DATATYPE_INTERNAL_H_

#include "../../../mhal/include/common/mhal_cmdq.h"
#include "cam_os_wrapper.h"
#include "mi_common_datatype.h"
#include "mi_rgn_datatype.h"

typedef MI_VIRT MI_RGN_WIN_HANDLER;

struct mi_rgn_DrvCapability_s
{
    MI_U8 u8MaxChannelNum;
    MI_U8 u8AttachedOsdCnt;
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

struct mi_rgn_DrvModTypeCapability_s
{
    MI_BOOL bSupportOsd;
    MI_BOOL bSupportCover;
    MI_BOOL bSupportOverlap;
    MI_BOOL bSupportXPosOverlap;
    MI_BOOL bSupportOsdFmt[7];
    MI_U8 u8OsdHwLayerCnt;
    MI_U8 u8CoverHwLayerCnt;
};

typedef struct mi_rgn_DrvModTypeCapability_s mi_rgn_DrvModTypeCapability_t;

typedef enum
{
    E_MI_RGN_SCL0 = 0,
    E_MI_RGN_SCL1 = 1,
    E_MI_RGN_SCL2 = 2,
    E_MI_RGN_SCL3 = 3,
    E_MI_RGN_SCL4 = 4,
    E_MI_RGN_SCL5 = 5,
    E_MI_RGN_SCL6 = 6,
    E_MI_RGN_SCL7 = 7,
    E_MI_RGN_SCL8 = 8,
    E_MI_RGN_SCL_MAX = 9,
} mi_rgn_ProcessSclId_e;

typedef enum
{
    E_MI_RGN_SRC_TYPE_SCL = 0,
    E_MI_RGN_SRC_TYPE_DISP_UI = 1,
    E_MI_RGN_SRC_TYPE_DISP_CUSR_0 = 2,
    E_MI_RGN_SRC_TYPE_DISP_CUSR_1 = 3,
    E_MI_RGN_SRC_TYPE_LDC = 4,
    E_MI_RGN_SRC_TYPE_VENC = 5,
    E_MI_RGN_SRC_TYPE_JPE = 6,
    E_MI_RGN_SRC_TYPE_MAX = 7,
} mi_rgn_ProcessSourceType_e;

typedef enum
{
    E_MI_GOP_ENC_MD_VENC_H265_MODE0 = 0,
    E_MI_GOP_ENC_MD_VENC_H265_MODE1 = 1,
    E_MI_GOP_ENC_MD_VENC_H264 = 2,
    E_MI_GOP_ENC_MD_JPE_420 = 3,
    E_MI_GOP_ENC_MD_JPE_422 = 4,
    E_MI_GOP_ENC_MD_MAX = 5,
} mi_rgn_ProcessEncMode_e;

struct mi_rgn_CmdPortAttr_s
{
    MI_BOOL bEnable;
    MI_RGN_Size_t stScreenSize;
    MI_RGN_Size_t stWindowSize;
    MI_RGN_Point_t stWindowPoint;
    mi_rgn_ProcessSourceType_e enType;
    MI_S32 s32ProcessSourceId;
    mi_rgn_ProcessEncMode_e enGopEncMode;
    MI_BOOL bForceUpdate;
};

typedef struct mi_rgn_CmdPortAttr_s mi_rgn_CmdPortAttr_t;

struct mi_rgn_ProcessCmdInfo_s
{
    MI_RGN_ChnPort_t stChnPort;
    mi_rgn_CmdPortAttr_t stChnPortAttr;
};

typedef struct mi_rgn_ProcessCmdInfo_s mi_rgn_ProcessCmdInfo_t;

struct mi_rgn_PathContext_s
{
    void *pTask;
    MI_U8 u8TaskDepth;
};

typedef struct mi_rgn_PathContext_s mi_rgn_PathContext_t;

struct mi_rgn_CanvasListData_s
{
    struct CamOsListHead_t canvasList;
    MI_RGN_CanvasInfo_t stCanvasInfo;
    MI_U16 u16HwUsingCnt;
    MI_U16 u16SwUsingCnt;
    MI_BOOL bNeedDel;
};

typedef struct mi_rgn_CanvasListData_s mi_rgn_CanvasListData_t;

struct mi_rgn_CanvasListHeadData_s
{
    struct CamOsListHead_t canvasList;
    mi_rgn_CanvasListData_t *pstUserCanvasData;
    CamOsTsem_t stCanvasListSem;
    MI_U16 u16CanvasCnt;
    MI_U16 u16MaxCanvasNum;
    MI_U16 u16GwInRefCnt;
    MI_BOOL bNeedSync;
};

typedef struct mi_rgn_CanvasListHeadData_s mi_rgn_CanvasListHeadData_t;

typedef void (*mi_rgn_fpVSync)(void *);

struct mi_rgn_WindowManger_s
{
    MI_S32 (*fpSetPalette)(MI_RGN_PaletteTable_t *);
    MI_S32 (*fpGetPalette)(MI_RGN_PaletteTable_t *);
    MI_S32 (*fpGetCapability)(mi_rgn_DrvCapability_t *);
    MI_S32 (*fpGetModTypeCapability)(MI_ModuleId_e, mi_rgn_DrvModTypeCapability_t *);
    MI_S32 (*fpCreate)(MI_RGN_WIN_HANDLER *, MI_RGN_ChnPort_t *, MI_RGN_ChnPortParam_t *, MI_RGN_Attr_t *, mi_rgn_CanvasListHeadData_t *);
    MI_S32 (*fpDestroy)(MI_RGN_WIN_HANDLER);
    MI_S32 (*fpSetAttr)(MI_RGN_WIN_HANDLER, MI_RGN_ChnPortParam_t *);
    MI_S32 (*fpGetAttr)(MI_RGN_WIN_HANDLER, MI_RGN_ChnPortParam_t *);
    MI_S32 (*fpGetChPort)(MI_RGN_WIN_HANDLER, MI_RGN_ChnPort_t *);
    MI_S32 (*fpBlitOsdFrontBuffer)(MI_RGN_WIN_HANDLER);
    MI_S32 (*fpCheckFrontBufferBusy)(MI_RGN_WIN_HANDLER);
    MI_S32 (*fpGetFrontBuffer)(MI_U8, MI_RGN_ChnPort_t *, MI_RGN_CanvasInfo_t *, MI_RGN_Point_t *, MI_BOOL *, MI_RGN_OsdAlphaAttr_t *, MI_U8 *, MI_U8 *);
    MI_S32 (*fpGetChnPortInfo)(MI_RGN_ChnPort_t *, MI_RGN_Size_t *, MI_BOOL *, MI_U32 *);
    MI_S32 (*fpDisplayOnOff)(MI_RGN_ChnPort_t *, MI_U8, MI_BOOL);
    MI_S32 (*fpUpdate)(mi_rgn_ProcessCmdInfo_t *, MHAL_CMDQ_CmdqInterface_t *, mi_rgn_PathContext_t *);
    MI_S32 (*fpDone)(MI_RGN_ChnPort_t *, mi_rgn_PathContext_t *);
    MI_S32 (*fpSetColorKey)(MI_RGN_ChnPort_t *, MI_BOOL, MI_U32);
    MI_S32 (*fpDebugRgnWin)(MI_RGN_ChnPort_t *);
    MI_S32 (*fpSetRealtimeFilp)(MI_RGN_ChnPort_t *, MI_BOOL);
    MI_S32 (*fpSetMaxCanvasNum)(MI_RGN_ChnPort_t *, MI_U16);
    MI_S32 (*fpOnline)(MI_RGN_ChnPort_t *, mi_rgn_ProcessSourceType_e, MI_S32, MHAL_CMDQ_CmdqInterface_t *);
    MI_S32 (*fpOffline)(MI_RGN_ChnPort_t *, mi_rgn_ProcessSourceType_e, MI_S32, MHAL_CMDQ_CmdqInterface_t *);
    MI_S32 (*fpUpdateFbInfo)(MI_U8, MI_RGN_ChnPort_t *, MI_RGN_ChnPortParam_t *, MI_RGN_CanvasInfo_t *);
    MI_S32 (*fpClearFbInfo)(MI_U8, MI_RGN_ChnPort_t *);
    MI_S32 (*fpNotifyFbVsync)(MI_RGN_ChnPort_t *, void *, mi_rgn_fpVSync);
    MI_S32 (*fpCloseGwin)(MI_RGN_ChnPort_t *, mi_rgn_ProcessSourceType_e, MI_S32, MHAL_CMDQ_CmdqInterface_t *);
    MI_U32 (*fpGetCmdqSize)(mi_rgn_ProcessSourceType_e);
};

typedef struct mi_rgn_WindowManger_s mi_rgn_WindowManger_t;

struct mi_rgn_BufferManager_s
{
    MI_S32 (*fpBufferAlloc)(MI_RGN_CanvasInfo_t *, MI_U8 *, MI_U8 *, MI_BOOL);
    MI_S32 (*fpBufferDel)(MI_RGN_CanvasInfo_t *);
    MI_U32 (*fpCalStride)(MI_RGN_PixelFormat_e, MI_RGN_Size_t *);
    MI_S32 (*fpBlitBuffer)(MI_RGN_CanvasInfo_t *, MI_RGN_CanvasInfo_t *, MI_RGN_Point_t *);
    MI_S32 (*fpInitBuffer)(MI_RGN_CanvasInfo_t *);
    void (*fpBufferSetColorKeyMask)(MI_U32);
};

typedef struct mi_rgn_BufferManager_s mi_rgn_BufferManager_t;

struct mi_rgn_CanvasManager_s
{
    mi_rgn_CanvasListHeadData_t *(*fpCreateCanvasHead)(void);
    void (*fpDestroyCanvasHead)(mi_rgn_CanvasListHeadData_t *);
    MI_S32 (*fpGetCanvas)(mi_rgn_CanvasListHeadData_t *, MI_RGN_OsdInitParam_t, MI_U8 *, mi_rgn_CanvasListData_t **);
    MI_S32 (*fpDiscardUserCanvas)(mi_rgn_CanvasListHeadData_t *);
    MI_S32 (*fpSyncCanvas)(mi_rgn_CanvasListHeadData_t *);
    MI_S32 (*fpUpdateCanvas)(mi_rgn_CanvasListHeadData_t *);
    MI_S32 (*fpLimitCanvasNum)(mi_rgn_CanvasListHeadData_t *, MI_U16);
    MI_S32 (*fpDestroyUnusedCanvas)(mi_rgn_CanvasListHeadData_t *);
};

typedef struct mi_rgn_CanvasManager_s mi_rgn_CanvasManager_t;

#endif
