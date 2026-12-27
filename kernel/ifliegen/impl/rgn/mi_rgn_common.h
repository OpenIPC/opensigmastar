#ifndef _MI_RGN_COMMON_H_
#define _MI_RGN_COMMON_H_

typedef struct MHAL_CMDQ_CmdqInterface_s MHAL_CMDQ_CmdqInterface_t;
typedef struct MHAL_RGN_CmdBuf_s MHAL_RGN_CmdBuf_t;
typedef struct MI_RGN_COMBINE_ChnPortSwBufInfo_s MI_RGN_COMBINE_ChnPortSwBufInfo_t;
typedef struct MI_RGN_COMMON_ChnPortAttachListHead_s MI_RGN_COMMON_ChnPortAttachListHead_t;
typedef struct MI_RGN_COMMON_ChnPortHeadData_s MI_RGN_COMMON_ChnPortHeadData_t;
typedef struct MI_RGN_COMMON_ChnPortInfoOps_s MI_RGN_COMMON_ChnPortInfoOps_t;
typedef struct MI_RGN_COMMON_CiInfo_s MI_RGN_COMMON_CiInfo_t;
typedef struct MI_RGN_COMMON_HashMapHeadData_s MI_RGN_COMMON_HashMapHeadData_t;
typedef struct MI_RGN_COMMON_MffCoverInfo_s MI_RGN_COMMON_MffCoverInfo_t;
typedef struct MI_RGN_COMMON_MffFrameInfo_s MI_RGN_COMMON_MffFrameInfo_t;
typedef struct MI_RGN_COMMON_MffInfo_s MI_RGN_COMMON_MffInfo_t;
typedef struct MI_RGN_COMMON_MffLineInfo_s MI_RGN_COMMON_MffLineInfo_t;
typedef struct MI_RGN_COMMON_OsdInfo_s MI_RGN_COMMON_OsdInfo_t;
typedef struct MI_RGN_COMMON_WindowOps_s MI_RGN_COMMON_WindowOps_t;
typedef struct MI_RGN_ChnPort_s MI_RGN_ChnPort_t;
typedef struct MI_RGN_ColorInvertAttr_s MI_RGN_ColorInvertAttr_t;
typedef struct MI_RGN_DEBUG_WinInfo_s MI_RGN_DEBUG_WinInfo_t;
typedef struct MI_RGN_HAL_DevCntData_s MI_RGN_HAL_DevCntData_t;
typedef struct MI_RGN_HAL_GwinInfo_s MI_RGN_HAL_GwinInfo_t;
typedef struct MI_RGN_HAL_YUVPaletteEntry_s MI_RGN_HAL_YUVPaletteEntry_t;
typedef struct MI_RGN_PASS_BufManager_s MI_RGN_PASS_BufManager_t;
typedef struct MI_RGN_PASS_BufToRefCntListData_s MI_RGN_PASS_BufToRefCntListData_t;
typedef struct MI_RGN_Size_s MI_RGN_Size_t;
typedef struct mi_rgn_BufInfo_s mi_rgn_BufInfo_t;
typedef struct mi_rgn_BufListHeadData_s mi_rgn_BufListHeadData_t;
typedef struct mi_rgn_DrvModTypeCapability_s mi_rgn_DrvModTypeCapability_t;
typedef struct mi_rgn_ProcessCmdInfo_s mi_rgn_ProcessCmdInfo_t;
typedef struct mi_rgn_TimeCntFifo_s mi_rgn_TimeCntFifo_t;
typedef struct mi_rgn_WindowManger_s mi_rgn_WindowManger_t;
struct CamOsHListNode_t;
struct CamOsListHead_t;

#include "cam_os_wrapper.h"
#include "mhal_rgn_datatype.h"
#include "mi_common_datatype.h"
#include "mi_rgn_combine.h"
#include "mi_rgn_datatype.h"
#include "mi_rgn_datatype_internal.h"
#include "mi_rgn_debug.h"
#include "mi_rgn_hal.h"
#include "mi_rgn_pass.h"

struct MI_RGN_COMMON_ChnPortAttachListHead_s
{
    struct CamOsListHead_t stChnPortList;
    struct CamOsListHead_t *pstConfigListHead;
    void *pDevCntData;
    void *pPaletteEntry;
    MI_U16 u16PaletteNum;
    MI_U8 u8DevGroupId;
};

typedef struct MI_RGN_COMMON_ChnPortAttachListHead_s MI_RGN_COMMON_ChnPortAttachListHead_t;

struct MI_RGN_COMMON_ChnPortInfoOps_s
{
    MI_U32 (*fpReset)(void *);
    void (*fpDestroy)(void *);
};

typedef struct MI_RGN_COMMON_ChnPortInfoOps_s MI_RGN_COMMON_ChnPortInfoOps_t;

struct MI_RGN_COMMON_OsdInfo_s
{
    MI_RGN_COMMON_ChnPortAttachListHead_t stOverlayList;
    MI_RGN_HAL_GwinInfo_t *pastGwinInfo;
    MI_RGN_COMBINE_ChnPortSwBufInfo_t stOsdChnPortSwBufInfo;
    void *pGopHalIns;
    MI_RGN_PixelFormat_e eGopCommonPixelFmt;
    MI_U32 u32ColorKeyVal;
    MI_U8 u8FbUseCnt;
    MI_U8 u8GwinUsedCnt;
    MI_BOOL bUpdatePalette;
    MI_BOOL bOverlay;
    MI_RGN_DEBUG_WinInfo_t *pstDebugInfo;
    const MI_RGN_COMMON_ChnPortInfoOps_t *pstOps;
    MI_BOOL bFlipOsdBuf;
    MI_BOOL bEnableColorKey;
    MI_BOOL bGopSupportDiffFmt;
    MI_U8 u8GopHwGwinCnt;
};

typedef struct MI_RGN_COMMON_OsdInfo_s MI_RGN_COMMON_OsdInfo_t;

struct MI_RGN_COMMON_MffCoverInfo_s
{
    MI_RGN_COMMON_ChnPortAttachListHead_t stCoverList;
    MI_RGN_COMMON_ChnPortAttachListHead_t stMosaicList;
    MI_RGN_COMBINE_ChnPortSwBufInfo_t stCoverChnPortSwBufInfo;
    mi_rgn_BufInfo_t stCoverMapInfo;
    MHAL_RGN_MffMapBlockSize_e eMhalCoverMapBlkSize;
    MI_RGN_BlockSize_e eCoverCommonBlkSize;
    MI_RGN_DEBUG_WinInfo_t *pstDebugInfo;
    const MI_RGN_COMMON_ChnPortInfoOps_t *pstOps;
    MI_BOOL bFlipCoverBuf;
};

typedef struct MI_RGN_COMMON_MffCoverInfo_s MI_RGN_COMMON_MffCoverInfo_t;

struct MI_RGN_COMMON_MffFrameInfo_s
{
    MI_RGN_COMMON_ChnPortAttachListHead_t stFrameList;
    MI_RGN_DEBUG_WinInfo_t *pstDebugInfo;
    const MI_RGN_COMMON_ChnPortInfoOps_t *pstOps;
};

typedef struct MI_RGN_COMMON_MffFrameInfo_s MI_RGN_COMMON_MffFrameInfo_t;

struct MI_RGN_COMMON_MffLineInfo_s
{
    MI_RGN_COMMON_ChnPortAttachListHead_t stCoverLineList;
    MI_RGN_COMMON_ChnPortAttachListHead_t stFrameLineList;
    MI_RGN_DEBUG_WinInfo_t *pstDebugInfo;
    const MI_RGN_COMMON_ChnPortInfoOps_t *pstOps;
};

typedef struct MI_RGN_COMMON_MffLineInfo_s MI_RGN_COMMON_MffLineInfo_t;

struct MI_RGN_COMMON_MffInfo_s
{
    MI_RGN_COMMON_MffCoverInfo_t *pstCoverInfo;
    MI_RGN_COMMON_MffFrameInfo_t *pstFrameInfo;
    MI_RGN_COMMON_MffLineInfo_t *pstLineInfo;
    void *pMffHalIns;
    mi_rgn_BufInfo_t stMffCmdBufInfo;
    mi_rgn_BufListHeadData_t *pstMffCmdBufLhd;
    MI_RGN_DEBUG_WinInfo_t *pstDebugInfo;
    MI_RGN_HAL_DevCntData_t astHalMffCntData[3];
    MI_U16 au16HalMffPaletteNum[3];
    struct CamOsListHead_t astConfigListHead[3];
    MI_RGN_HAL_YUVPaletteEntry_t *pastHalMffPalette[3];
    MI_U8 au8HAlign[3][7];
    MI_U8 au8VAlign[3][7];
    const MI_RGN_COMMON_ChnPortInfoOps_t *pstOps;
};

typedef struct MI_RGN_COMMON_MffInfo_s MI_RGN_COMMON_MffInfo_t;

struct MI_RGN_COMMON_CiInfo_s
{
    mi_rgn_BufListHeadData_t *pstLumaLhd;
    MI_RGN_PASS_BufToRefCntListData_t stLumaBufToRefCntLd;
    mi_rgn_BufListHeadData_t *pstMapLhd;
    void *pMhalIns;
    mi_rgn_BufInfo_t stWriteBuf;
    mi_rgn_BufInfo_t stReadBuf;
    MI_RGN_ColorInvertAttr_t stColorInvertAttr;
    MHAL_RGN_ColorInvertCalMode_e eCalMode;
    MHAL_RGN_ColorInvertStorageMode_e eStorageMode;
    MI_RGN_DEBUG_WinInfo_t *pstDebugInfo;
    const MI_RGN_COMMON_ChnPortInfoOps_t *pstOps;
    MI_BOOL bPreRead;
    MI_U8 u8MapToRefCnt;
};

typedef struct MI_RGN_COMMON_CiInfo_s MI_RGN_COMMON_CiInfo_t;

struct MI_RGN_COMMON_ChnPortHeadData_s
{
    MI_RGN_PASS_BufManager_t stPassBufManager;
    MI_RGN_Size_t stWindowWin;
    MI_RGN_Size_t stScreenWin;
    MI_RGN_COMMON_OsdInfo_t *pstOsdInfo;
    MI_RGN_COMMON_MffInfo_t *pstMffInfo;
    MI_RGN_COMMON_CiInfo_t *pstColorInvertInfo;
    CamOsMutex_t gstBlankinglock;
    mi_rgn_fpVSync fpNotifyVsync;
    void *pVsyncCbPrivateData;
    MI_RGN_DEBUG_WinInfo_t stDebugInfo;
    MHAL_RGN_CmdBuf_t stMhalCmdBuf;
    mi_rgn_TimeCntFifo_t stUpdateCnt;
    mi_rgn_TimeCntFifo_t stDoneCnt;
    MHAL_RGN_TargetType_e eMhalTargetType;
    MI_BOOL abMaskRgn[4];
    mi_rgn_DrvModTypeCapability_t stModCap;
};

typedef struct MI_RGN_COMMON_ChnPortHeadData_s MI_RGN_COMMON_ChnPortHeadData_t;

struct MI_RGN_COMMON_HashMapHeadData_s
{
    struct CamOsHListNode_t stHlistNode;
    MI_RGN_COMMON_ChnPortHeadData_t stChnPortHeadData;
    MI_RGN_ChnPort_t stChnPort;
};

typedef struct MI_RGN_COMMON_HashMapHeadData_s MI_RGN_COMMON_HashMapHeadData_t;

struct MI_RGN_COMMON_WindowOps_s
{
    MI_S32 (*fpWindowUpdate)(MI_RGN_COMMON_ChnPortHeadData_t *, MI_RGN_PASS_BufToRefCntListData_t *, mi_rgn_ProcessCmdInfo_t *, MHAL_CMDQ_CmdqInterface_t *);
    MI_S32 (*fpWindowDone)(MI_RGN_COMMON_ChnPortHeadData_t *);
    void (*fpDisableHalAll)(MI_RGN_COMMON_ChnPortHeadData_t *, MHAL_CMDQ_CmdqInterface_t *);
    MI_S32 (*fpBufDeinit)(MI_RGN_COMMON_ChnPortHeadData_t *);
    MI_S32 (*fpPassDeinit)(MI_RGN_COMMON_ChnPortHeadData_t *, mi_rgn_ProcessCmdInfo_t *);
    void (*fpGetInstance)(mi_rgn_WindowManger_t *);
};

typedef struct MI_RGN_COMMON_WindowOps_s MI_RGN_COMMON_WindowOps_t;

MI_S32 mi_rgn_MemAllocCnt(MI_PHY pAddr, MI_U32 u32Size, mi_rgn_BufType_e eType, MI_U32 u32Line);

MI_S32 mi_rgn_MemFreeCnt(MI_PHY addr, MI_U32 u32Line);

MI_S32 MI_RGN_COMMON_GetChnPortListHead(MI_RGN_ChnPort_t *pstChnPort, MI_RGN_COMMON_ChnPortHeadData_t **ppststChnPortListHead);

MI_S32 MI_RGN_COMMON_ResetChnPortListHead(MI_RGN_COMMON_ChnPortHeadData_t *pstChnPortListHead);

MI_S32 MI_RGN_COMMON_ForEachHashMapHead(MI_S32 (*fpDoHashMapHeadNormal)(MI_RGN_COMMON_HashMapHeadData_t *), MI_S32 (*fpDoHashMapHeadTimeout)(MI_RGN_COMMON_HashMapHeadData_t *));

MI_S32 MI_RGN_COMMON_WindowWaitForBufferReady(MI_RGN_COMMON_ChnPortHeadData_t *pstChnPortListHead, MI_RGN_COMBINE_ChnPortSwBufInfo_t *pstChnPortSwBufInfo);

MI_S32 MI_RGN_COMMON_SetEnv(void);

MI_S32 MI_RGN_COMMON_Rmmod(void);

#endif
