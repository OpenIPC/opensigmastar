#ifndef _MI_RGN_DATATYPE_INTERNAL_H_
#define _MI_RGN_DATATYPE_INTERNAL_H_

typedef struct MHAL_CMDQ_CmdqInterface_s MHAL_CMDQ_CmdqInterface_t;
typedef struct MHAL_RGN_InternalApis_s MHAL_RGN_InternalApis_t;
typedef struct MI_RGN_Attr_s MI_RGN_Attr_t;
typedef struct MI_RGN_ChnPortParam_s MI_RGN_ChnPortParam_t;
typedef struct MI_RGN_ChnPort_s MI_RGN_ChnPort_t;
typedef struct MI_RGN_ColorInvertAttr_s MI_RGN_ColorInvertAttr_t;
typedef struct MI_RGN_LumaInfo_s MI_RGN_LumaInfo_t;
typedef struct MI_RGN_OsdAlphaAttr_s MI_RGN_OsdAlphaAttr_t;
typedef struct MI_RGN_PaletteTable_s MI_RGN_PaletteTable_t;
typedef struct MI_RGN_Point_s MI_RGN_Point_t;
typedef struct MI_RGN_Size_s MI_RGN_Size_t;
typedef struct mi_rgn_BufCntHead_s mi_rgn_BufCntHead_t;
typedef struct mi_rgn_BufInfo_s mi_rgn_BufInfo_t;
typedef struct mi_rgn_BufInitParam_s mi_rgn_BufInitParam_t;
typedef struct mi_rgn_BufListData_s mi_rgn_BufListData_t;
typedef struct mi_rgn_BufListHeadData_s mi_rgn_BufListHeadData_t;
typedef struct mi_rgn_BufListOps_s mi_rgn_BufListOps_t;
typedef struct mi_rgn_CmdBufInfo_s mi_rgn_CmdBufInfo_t;
typedef struct mi_rgn_CmdPortAttr_s mi_rgn_CmdPortAttr_t;
typedef struct mi_rgn_DrvCapability_s mi_rgn_DrvCapability_t;
typedef struct mi_rgn_DrvModTypeCapability_s mi_rgn_DrvModTypeCapability_t;
typedef struct mi_rgn_HandleListData_s mi_rgn_HandleListData_t;
typedef struct mi_rgn_HandleListHead_s mi_rgn_HandleListHead_t;
typedef struct mi_rgn_InternalApis_s mi_rgn_InternalApis_t;
typedef struct mi_rgn_ModRefOpsParam_s mi_rgn_ModRefOpsParam_t;
typedef struct mi_rgn_OperateRefCnt_s mi_rgn_OperateRefCnt_t;
typedef struct mi_rgn_PathContext_s mi_rgn_PathContext_t;
typedef struct mi_rgn_ProcessCmdInfo_s mi_rgn_ProcessCmdInfo_t;
typedef struct mi_rgn_TimeCntData_s mi_rgn_TimeCntData_t;
typedef struct mi_rgn_TimeCntFifo_s mi_rgn_TimeCntFifo_t;
typedef struct mi_rgn_UserBufListData_s mi_rgn_UserBufListData_t;
typedef struct mi_rgn_WindowHandler_s mi_rgn_WindowHandler_t;
typedef struct mi_rgn_WindowManger_s mi_rgn_WindowManger_t;
struct CamOsListHead_t;

#include "cam_os_wrapper.h"
#include "mhal_common.h"
#include "mhal_rgn_datatype.h"
#include "mi_common_datatype.h"
#include "mi_rgn_datatype.h"

typedef MI_VIRT MI_RGN_WIN_HANDLER;

typedef enum
{
    E_MI_RGN_OPS_MASK_ATTACH = 1,
    E_MI_RGN_OPS_MASK_DETACH = 2,
    E_MI_RGN_OPS_MASK_SETATTR = 4,
    E_MI_RGN_OPS_MASK_GETCANVAS = 8,
    E_MI_RGN_OPS_MASK_UPDATECANVAS = 16,
    E_MI_RGN_OPS_MASK_SETBITMAP = 32,
    E_MI_RGN_OPS_MASK_MAX = 65535,
} mi_rgn_OperateMask_e;

struct mi_rgn_DrvCapability_s
{
    MI_U8 u8MaxChannelNum;
    MI_U8 u8AttachedOsdCnt;
    MI_U16 u16MffMinWidth;
    MI_U16 u16MffMinHeight;
    MI_U16 u16MffMaxWidth;
    MI_U16 u16MffMaxHeight;
    MI_U16 u16OsdMinWidth;
    MI_U16 u16OsdMinHeight;
    MI_U16 u16OsdMaxWidth;
    MI_U16 u16OsdMaxHeight;
    MI_U32 u32ColorKeyValue;
    MI_S32 s32LineMinPos;
    MI_S32 s32LineMaxPos;
    MI_U32 u32LineMinWidth;
    MI_U32 u32LineMaxWidth;
};

typedef struct mi_rgn_DrvCapability_s mi_rgn_DrvCapability_t;

struct mi_rgn_DrvModTypeCapability_s
{
    MI_BOOL bSupportOsd;
    MI_BOOL bSupportColorInvert;
    MI_BOOL bSupportCover;
    MI_BOOL bSupportMosaic;
    MI_BOOL bSupportFrame;
    MI_BOOL bSupportHollowLine;
    MI_BOOL bSupportSolidLine;
    MI_BOOL bSupportOverlap;
    MI_BOOL bSupportXPosOverlap;
    MI_BOOL baSupportOsdFmt[7];
    MI_BOOL baSupportColorInvertBlkSize[7];
    MI_BOOL baSupportMosaicBlkSize[7];
    MI_U8 u8OsdHwLayerCnt;
    MI_U8 u8CoverHwLayerCnt;
    MI_U8 u8MosaicHwLayerCnt;
    MI_U8 u8FrameHwLayerCnt;
    MI_U8 u8HollowLineHwLayerCnt;
    MI_U8 u8SolidLineHwLayerCnt;
    MI_BOOL bSupportCoverPoly;
    MI_BOOL bSupportMosaicPoly;
    MI_U8 u8GopXPosAlign;
    MI_U8 u8GopYPosAlign;
    MI_U8 u8GopWidthAlign;
    MI_U8 u8GopHeightAlign;
    MI_U8 u8GopStrideAlign;
    MI_BOOL bGopSupportColorKey;
    MI_BOOL bSupportMosaicDiffBlkSize;
    MI_U16 u16FrameBorderMax;
    MI_U8 u8MffGroupNum;
    MI_U8 au8MffGroupId[3];
    MI_U16 au16MffWinNum[3];
    MI_U32 u32MffWinBufSize;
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
    E_MI_RGN_SRC_TYPE_SCL_ISP0 = 7,
    E_MI_RGN_SRC_TYPE_SCL_ISP1 = 8,
    E_MI_RGN_SRC_TYPE_SCL_RDMA0 = 9,
    E_MI_RGN_SRC_TYPE_SCL_RDMA1 = 10,
    E_MI_RGN_SRC_TYPE_SCL_RDMA2 = 11,
    E_MI_RGN_SRC_TYPE_SCL_RDMA_ROT = 12,
    E_MI_RGN_SRC_TYPE_SCL_RDMA_MAP = 13,
    E_MI_RGN_SRC_TYPE_SCL_VIF0 = 14,
    E_MI_RGN_SRC_TYPE_SCL_VIF1 = 15,
    E_MI_RGN_SRC_TYPE_SCL_HVP0 = 16,
    E_MI_RGN_SRC_TYPE_SCL_VDEC = 17,
    E_MI_RGN_SRC_TYPE_SCL_DISP = 18,
    E_MI_RGN_SRC_TYPE_MAX = 19,
} mi_rgn_ProcessSourceType_e;

typedef enum
{
    E_MI_GOP_ENC_MD_VENC_H265 = 0,
    E_MI_GOP_ENC_MD_VENC_H264 = 1,
    E_MI_GOP_ENC_MD_VENC_AV1 = 2,
    E_MI_GOP_ENC_MD_JPE_420 = 3,
    E_MI_GOP_ENC_MD_JPE_422 = 4,
    E_MI_GOP_ENC_MD_MAX = 5,
} mi_rgn_ProcessEncMode_e;

typedef enum
{
    E_MI_RGN_BUF_FMT_ARGB1555 = 0,
    E_MI_RGN_BUF_FMT_ARGB4444 = 1,
    E_MI_RGN_BUF_FMT_1BPP = 2,
    E_MI_RGN_BUF_FMT_2BPP = 3,
    E_MI_RGN_BUF_FMT_4BPP = 4,
    E_MI_RGN_BUF_FMT_8BPP = 5,
    E_MI_RGN_BUF_FMT_RGB565 = 6,
    E_MI_RGN_BUF_FMT_ARGB8888 = 7,
    E_MI_RGN_BUF_FMT_MAX = 8,
} mi_rgn_BufFmt_e;

typedef enum
{
    E_MI_RGN_BUF_TYPE_GWIN_0 = 0,
    E_MI_RGN_BUF_TYPE_GWIN_1 = 1,
    E_MI_RGN_BUF_TYPE_GWIN_2 = 2,
    E_MI_RGN_BUF_TYPE_GWIN_3 = 3,
    E_MI_RGN_BUF_TYPE_GWIN_4 = 4,
    E_MI_RGN_BUF_TYPE_GWIN_5 = 5,
    E_MI_RGN_BUF_TYPE_GWIN_6 = 6,
    E_MI_RGN_BUF_TYPE_GWIN_7 = 7,
    E_MI_RGN_BUF_TYPE_CI_READ = 8,
    E_MI_RGN_BUF_TYPE_CI_WRITE = 9,
    E_MI_RGN_BUF_TYPE_COVER_MAP = 10,
    E_MI_RGN_BUF_TYPE_MFF_CMDQ = 11,
    E_MI_RGN_BUF_TYPE_OSD = 12,
    E_MI_RGN_BUF_TYPE_MAX = 13,
} mi_rgn_BufType_e;

struct mi_rgn_TimeCntData_s
{
    CamOsTimespec_t stStart;
    CamOsTimespec_t stEnd;
};

typedef struct mi_rgn_TimeCntData_s mi_rgn_TimeCntData_t;

struct mi_rgn_TimeCntFifo_s
{
    mi_rgn_TimeCntData_t astTimeCnt[0];
    MI_S64 s64CostMax;
    MI_S64 s64CostMin;
    MI_S64 s64FpsMax;
    MI_S64 s64FpsMin;
    MI_U32 u32Cnt;
    MI_U8 u8Front;
    MI_U8 u8Rear;
    MI_U8 u8Last;
};

typedef struct mi_rgn_TimeCntFifo_s mi_rgn_TimeCntFifo_t;

struct mi_rgn_CmdPortAttr_s
{
    MI_BOOL bEnable;
    MI_RGN_Size_t stInputSize;
    MI_RGN_Size_t stScreenSize;
    MI_RGN_Size_t stWindowSize;
    MI_RGN_Point_t stWindowPoint;
    mi_rgn_ProcessSourceType_e enType;
    MI_S32 s32ProcessSourceId;
    mi_rgn_ProcessEncMode_e enGopEncMode;
    MI_BOOL bForceUpdate;
    MI_BOOL bReset;
};

typedef struct mi_rgn_CmdPortAttr_s mi_rgn_CmdPortAttr_t;

struct mi_rgn_CmdBufInfo_s
{
    MI_PHY phyAddr;
    MI_VIRT virtAddr;
    MI_U32 u32Size;
    MI_U32 u32UsedSize;
};

typedef struct mi_rgn_CmdBufInfo_s mi_rgn_CmdBufInfo_t;

struct mi_rgn_ProcessCmdInfo_s
{
    MI_RGN_ChnPort_t stChnPort;
    mi_rgn_CmdPortAttr_t stChnPortAttr;
    mi_rgn_CmdBufInfo_t stCmdBufInfo;
};

typedef struct mi_rgn_ProcessCmdInfo_s mi_rgn_ProcessCmdInfo_t;

struct mi_rgn_PathContext_s
{
    void *pTask;
    MI_U8 u8TaskDepth;
};

typedef struct mi_rgn_PathContext_s mi_rgn_PathContext_t;

struct mi_rgn_BufInitParam_s
{
    MI_U32 u32Stride;
    MI_U32 u32InitVal;
    mi_rgn_BufFmt_e eFmt;
    MI_RGN_Size_t stSize;
};

typedef struct mi_rgn_BufInitParam_s mi_rgn_BufInitParam_t;

struct mi_rgn_BufInfo_s
{
    MI_PHY phyAddr;
    MI_VIRT virtAddr;
    MI_RGN_Size_t stSize;
    MI_U32 u32Stride;
    mi_rgn_BufFmt_e eFmt;
    MI_BOOL bMmap;
};

typedef struct mi_rgn_BufInfo_s mi_rgn_BufInfo_t;

struct mi_rgn_BufListData_s
{
    struct CamOsListHead_t stBufList;
    mi_rgn_BufInfo_t stBufInfo;
    MI_U8 u8SwUsingCnt;
    MI_U8 u8HwUsingCnt;
    MI_BOOL bNeedDel;
};

typedef struct mi_rgn_BufListData_s mi_rgn_BufListData_t;

struct mi_rgn_UserBufListData_s
{
    struct CamOsListHead_t stUserBufList;
    mi_rgn_BufListData_t *pstBufLd;
    MI_BOOL bNeedSync;
};

typedef struct mi_rgn_UserBufListData_s mi_rgn_UserBufListData_t;

struct mi_rgn_BufListOps_s
{
    MI_S32 (*fpGetBuf)(struct mi_rgn_BufListHeadData_s *, mi_rgn_BufInitParam_t *, MI_U8 *, mi_rgn_BufListData_t **);
    MI_S32 (*fpDiscardUserBuf)(struct mi_rgn_BufListHeadData_s *);
    MI_S32 (*fpSyncBuf)(struct mi_rgn_BufListHeadData_s *);
    MI_S32 (*fpUpdateBuf)(struct mi_rgn_BufListHeadData_s *);
    MI_S32 (*fpLimitBufNum)(struct mi_rgn_BufListHeadData_s *, MI_U16);
    MI_S32 (*fpDestroyUnusedBuf)(struct mi_rgn_BufListHeadData_s *);
    MI_S32 (*fpDelBufToLimit)(struct mi_rgn_BufListHeadData_s *, MI_U16);
    MI_S32 (*fpIncHwRef)(struct mi_rgn_BufListHeadData_s *);
    MI_S32 (*fpDecHwRef)(struct mi_rgn_BufListHeadData_s *);
    MI_S32 (*fpPreviewBuf)(struct mi_rgn_BufListHeadData_s *, mi_rgn_BufInfo_t *);
    MI_S32 (*fpHoldOnBuf)(struct mi_rgn_BufListHeadData_s *, MI_BOOL, mi_rgn_BufListData_t **);
    MI_S32 (*fpHoldOnTheBuf)(struct mi_rgn_BufListHeadData_s *, mi_rgn_BufListData_t *, MI_BOOL);
    MI_S32 (*fpDecHwUsingCnt)(struct mi_rgn_BufListHeadData_s *, mi_rgn_BufListData_t *);
    MI_S32 (*fpGiveUpBuf)(struct mi_rgn_BufListHeadData_s *, mi_rgn_BufListData_t *);
    MI_S32 (*fpSetWaitEmpty)(struct mi_rgn_BufListHeadData_s *, MI_BOOL, MI_U32);
};

typedef struct mi_rgn_BufListOps_s mi_rgn_BufListOps_t;

struct mi_rgn_BufListHeadData_s
{
    struct CamOsListHead_t stBufList;
    struct CamOsListHead_t stUserBufList;
    CamOsMutex_t stBufListSem;
    const mi_rgn_BufListOps_t *pstBufListOps;
    mi_rgn_BufType_e eBufType;
    MI_U8 u8UserBufCnt;
    MI_U8 u8UserBufDepth;
    CamOsAtomic_t stBufCnt;
    MI_U16 u16MaxBufNum;
    MI_U8 u8HwRefCnt;
    void *pWaitEmpty;
};

typedef struct mi_rgn_BufListHeadData_s mi_rgn_BufListHeadData_t;

typedef void (*mi_rgn_fpVSync)(void *);

struct mi_rgn_WindowManger_s
{
    MI_S32 (*fpSetPalette)(MI_RGN_PaletteTable_t *);
    MI_S32 (*fpGetPalette)(MI_RGN_PaletteTable_t *);
    MI_S32 (*fpGetCapability)(mi_rgn_DrvCapability_t *);
    MI_S32 (*fpGetModTypeCapability)(MI_RGN_ChnPort_t *, mi_rgn_DrvModTypeCapability_t *);
    MI_S32 (*fpCreate)(MI_RGN_WIN_HANDLER *, MI_RGN_ChnPort_t *, MI_RGN_ChnPortParam_t *, MI_RGN_Attr_t *, mi_rgn_BufListHeadData_t *);
    MI_S32 (*fpDestroy)(MI_RGN_WIN_HANDLER);
    MI_S32 (*fpSetAttr)(MI_RGN_WIN_HANDLER, MI_RGN_ChnPortParam_t *);
    MI_S32 (*fpGetAttr)(MI_RGN_WIN_HANDLER, MI_RGN_ChnPortParam_t *);
    MI_S32 (*fpGetChPort)(MI_RGN_WIN_HANDLER, MI_RGN_ChnPort_t *);
    MI_S32 (*fpBlitOsdFrontBuffer)(MI_RGN_WIN_HANDLER);
    MI_S32 (*fpHoldFrontBuffer)(MI_RGN_WIN_HANDLER);
    MI_S32 (*fpUnholdFrontBuffer)(MI_RGN_WIN_HANDLER);
    MI_S32 (*fpGetFrontBuffer)(MI_U8, MI_RGN_ChnPort_t *, mi_rgn_BufInfo_t *, MI_RGN_Point_t *, MI_BOOL *, MI_RGN_OsdAlphaAttr_t *, MI_U8 *, MI_U8 *, MI_U8 *);
    MI_S32 (*fpGetChnPortInfo)(MI_RGN_ChnPort_t *, MI_RGN_Size_t *, MI_BOOL *, MI_U32 *, MI_U32 *, MI_U32 *, MI_U32 *, MI_BOOL *);
    MI_S32 (*fpGetChnportTimeCnt)(MI_RGN_ChnPort_t *, mi_rgn_TimeCntFifo_t *, mi_rgn_TimeCntFifo_t *);
    MI_S32 (*fpGetChnportCmdBuf)(MI_RGN_ChnPort_t *, mi_rgn_BufInfo_t *);
    MI_S32 (*fpGetColorInvertInfo)(MI_RGN_ChnPort_t *, MI_RGN_ColorInvertAttr_t *, MI_U8 *, MI_U8 *, mi_rgn_BufInfo_t *, mi_rgn_BufInfo_t *);
    MI_S32 (*fpDisplayOnOff)(MI_RGN_ChnPort_t *, MI_U8, MI_BOOL);
    MI_S32 (*fpUpdate)(mi_rgn_ProcessCmdInfo_t *, MHAL_CMDQ_CmdqInterface_t *, mi_rgn_PathContext_t *);
    MI_S32 (*fpDone)(mi_rgn_ProcessCmdInfo_t *, mi_rgn_PathContext_t *);
    MI_S32 (*fpSetColorKey)(MI_RGN_ChnPort_t *, MI_BOOL, MI_U32);
    MI_S32 (*fpDebugRgnWin)(MI_RGN_ChnPort_t *, MI_U32, MI_BOOL, MI_U32);
    MI_S32 (*fpSetRealtimeFilp)(MI_RGN_ChnPort_t *, MI_BOOL);
    MI_S32 (*fpSetMaxCanvasNum)(MI_RGN_ChnPort_t *, MI_U16);
    MI_S32 (*fpOnline)(MI_RGN_ChnPort_t *, mi_rgn_ProcessSourceType_e, MI_S32, MHAL_CMDQ_CmdqInterface_t *);
    MI_S32 (*fpOffline)(MI_RGN_ChnPort_t *, mi_rgn_ProcessSourceType_e, MI_S32, MHAL_CMDQ_CmdqInterface_t *);
    MI_S32 (*fpPassDeinit)(mi_rgn_ProcessCmdInfo_t *, MHAL_CMDQ_CmdqInterface_t *);
    MI_S32 (*fpUpdateFbInfo)(MI_U8, MI_RGN_ChnPort_t *, MI_RGN_ChnPortParam_t *, mi_rgn_BufInfo_t *);
    MI_S32 (*fpClearFbInfo)(MI_U8, MI_RGN_ChnPort_t *);
    MI_S32 (*fpNotifyFbVsync)(MI_RGN_ChnPort_t *, void *, mi_rgn_fpVSync);
    MI_BOOL (*fpHasAnyRegion)(MI_RGN_ChnPort_t *);
    MI_U32 (*fpGetCmdqSize)(mi_rgn_ProcessSourceType_e);
    MI_S32 (*fpSetColorInvertAttr)(MI_RGN_ChnPort_t *, MI_RGN_ColorInvertAttr_t *);
    MI_S32 (*fpGetLuma)(MI_RGN_ChnPort_t *, MI_RGN_LumaInfo_t *);
    MI_S32 (*fpFindLuma)(MI_RGN_ChnPort_t *, MI_RGN_LumaInfo_t *);
    MI_S32 (*fpGetColortInvertMap)(MI_RGN_ChnPort_t *, MI_RGN_LumaInfo_t *);
    MI_S32 (*fpSetColorInvertMode)(MI_RGN_ChnPort_t *, MI_U8, MI_U8);
    void (*fpBufferSetColorKeyMask)(MI_U32);
    MI_S32 (*fpHalReset)(mi_rgn_ProcessCmdInfo_t *);
    MI_S32 (*fpSetOverlayBlending)(MI_RGN_ChnPort_t *, MI_BOOL);
    MI_S32 (*fpMaskChnPortRgn)(MI_RGN_ChnPort_t *, MI_RGN_Type_e, MI_BOOL);
    MI_S32 (*fpSetRecorderInfo)(MI_BOOL, MI_BOOL, MI_U32, MI_U32);
    MI_S32 (*fpGetRecorderInfo)(MI_U8 **, MI_U32 *);
};

typedef struct mi_rgn_WindowManger_s mi_rgn_WindowManger_t;

struct mi_rgn_BufCntHead_s
{
    struct CamOsListHead_t listBufCnt;
    MI_U32 u32BufferCntKmalloc;
    MI_U32 u32BufferCntMma;
};

typedef struct mi_rgn_BufCntHead_s mi_rgn_BufCntHead_t;

struct mi_rgn_HandleListHead_s
{
    struct CamOsListHead_t handleList;
    mi_rgn_WindowManger_t stWinManger;
    MI_U16 u16OperateMask;
    MI_BOOL bUsrInitFlag;
    CamOsAtomic_t stInitCnt;
};

typedef struct mi_rgn_HandleListHead_s mi_rgn_HandleListHead_t;

struct mi_rgn_OperateRefCnt_s
{
    MI_U32 u32AttachCnt;
    MI_U32 u32DetachCnt;
    MI_U32 u32GetCanvasCnt;
    MI_U32 u32UpdateCanvasCnt;
    MI_U32 u32SitBitMap;
    MI_U32 u32SetAttrCnt;
};

typedef struct mi_rgn_OperateRefCnt_s mi_rgn_OperateRefCnt_t;

struct mi_rgn_WindowHandler_s
{
    struct CamOsListHead_t handleToWinHandler;
    MI_RGN_WIN_HANDLER hWinHandler;
};

typedef struct mi_rgn_WindowHandler_s mi_rgn_WindowHandler_t;

struct mi_rgn_HandleListData_s
{
    struct CamOsListHead_t handleList;
    struct CamOsListHead_t handleToWinHandler;
    mi_rgn_BufListHeadData_t *pstBufListHeadData;
    mi_rgn_OperateRefCnt_t stOperateRefCnt;
    MI_S32 hHandle;
    mi_rgn_TimeCntFifo_t stUpdateCvs;
    mi_rgn_TimeCntFifo_t stSetDispAttr;
    MI_RGN_Attr_t stRegAttr;
    mi_rgn_BufInfo_t *pstBufInfo;
    CamOsTimespec_t stTempStart;
};

typedef struct mi_rgn_HandleListData_s mi_rgn_HandleListData_t;

struct mi_rgn_ModRefOpsParam_s
{
    mi_rgn_HandleListHead_t *pRegionList;
    MHAL_RGN_InternalApis_t *pstMhalInternalApi;
    mi_rgn_BufCntHead_t *pBufCntHead;
    CamOsMutex_t *pstRgnListSem;
    CamOsMutex_t *pstBufCntSem;
};

typedef struct mi_rgn_ModRefOpsParam_s mi_rgn_ModRefOpsParam_t;

struct mi_rgn_InternalApis_s
{
    MI_S32 (*fpOnline)(MI_RGN_ChnPort_t *, mi_rgn_ProcessSourceType_e, MI_S32, MHAL_CMDQ_CmdqInterface_t *);
    MI_S32 (*fpOffline)(MI_RGN_ChnPort_t *, mi_rgn_ProcessSourceType_e, MI_S32, MHAL_CMDQ_CmdqInterface_t *);
    MI_S32 (*fpProcess)(mi_rgn_ProcessCmdInfo_t *, MHAL_CMDQ_CmdqInterface_t *, mi_rgn_PathContext_t *);
    MI_S32 (*fpNotifyFrameDone)(mi_rgn_ProcessCmdInfo_t *, mi_rgn_PathContext_t *);
    MS_S32 (*fpSuspend)(mi_rgn_ProcessSourceType_e, MI_S32);
    MS_S32 (*fpResume)(mi_rgn_ProcessSourceType_e, MI_S32);
    MI_S32 (*fpPassDeinit)(mi_rgn_ProcessCmdInfo_t *, MHAL_CMDQ_CmdqInterface_t *);
    MI_BOOL (*fpHasAnyRegion)(MI_RGN_ChnPort_t *);
    MI_U32 (*fpGetCmdqSize)(mi_rgn_ProcessSourceType_e);
    MI_S32 (*fpAccessDevice)(void);
    MI_S32 (*fpLeaveDevice)(void);
    MI_S32 (*fpGetWinInstance)(mi_rgn_WindowManger_t *);
    MI_S32 (*fpReset)(mi_rgn_ProcessCmdInfo_t *);
};

typedef struct mi_rgn_InternalApis_s mi_rgn_InternalApis_t;

#endif
