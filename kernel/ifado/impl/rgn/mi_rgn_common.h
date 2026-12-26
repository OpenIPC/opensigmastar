#ifndef _IMPL_RGN_MI_RGN_COMMON_H_
#define _IMPL_RGN_MI_RGN_COMMON_H_

#include "../../interface/include/rgn/mi_rgn_datatype_internal.h"
#include "cam_os_wrapper.h"
#include "hal_common/mhal_rgn_datatype.h"
#include "mi_common_datatype.h"
#include "mi_rgn_combine.h"
#include "mi_rgn_datatype.h"
#include "mi_rgn_debug.h"
#include "mi_rgn_hal.h"
#include "mi_rgn_pass.h"

struct CamOsHListNode_t;
struct CamOsListHead_t;

struct MI_RGN_COMMON_ChnPortAttachListHead_s
{
    struct CamOsListHead_t stChnPortList;
    MI_U32 u32DevGroupId;
    void *pDevCntData;
    MI_U32 u32PaletteNum;
    void *pPaletteEntry;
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
    MI_BOOL bUpdatePalette;
    MI_RGN_COMMON_ChnPortAttachListHead_t stOverlayList;
    MI_RGN_HAL_GwinInfo_t *pastGwinInfo;
    MI_RGN_COMBINE_ChnPortSwBufInfo_t stOsdChnPortSwBufInfo;
    MI_U8 u8GopHwGwinCnt;
    void *pGopHalIns;
    MI_BOOL bGopSupportDiffFmt;
    MI_RGN_PixelFormat_e eGopCommonPixelFmt;
    MI_BOOL bEnableColorKey;
    MI_U32 u32ColorKeyVal;
    MI_BOOL bFlipOsdBuf;
    MI_U16 u16FbUseCnt;
    MI_BOOL bOverlay;
    MI_RGN_DEBUG_WinInfo_t *pstDebugInfo;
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
    MI_BOOL bFlipCoverBuf;
    MI_RGN_DEBUG_WinInfo_t *pstDebugInfo;
};

typedef struct MI_RGN_COMMON_MffCoverInfo_s MI_RGN_COMMON_MffCoverInfo_t;

struct MI_RGN_COMMON_MffFrameInfo_s
{
    MI_RGN_COMMON_ChnPortAttachListHead_t stFrameList;
    MI_RGN_DEBUG_WinInfo_t *pstDebugInfo;
};

typedef struct MI_RGN_COMMON_MffFrameInfo_s MI_RGN_COMMON_MffFrameInfo_t;

struct MI_RGN_COMMON_MffLineInfo_s
{
    MI_RGN_COMMON_ChnPortAttachListHead_t stSolidLineList;
    MI_RGN_COMMON_ChnPortAttachListHead_t stHollowLineList;
    MI_RGN_DEBUG_WinInfo_t *pstDebugInfo;
};

typedef struct MI_RGN_COMMON_MffLineInfo_s MI_RGN_COMMON_MffLineInfo_t;

struct MI_RGN_COMMON_MffInfo_s
{
    MI_RGN_COMMON_MffCoverInfo_t *pstCoverInfo;
    MI_RGN_COMMON_ChnPortInfoOps_t stCoverInfoOps;
    MI_RGN_COMMON_MffFrameInfo_t *pstFrameInfo;
    MI_RGN_COMMON_ChnPortInfoOps_t stFrameInfoOps;
    MI_RGN_COMMON_MffLineInfo_t *pstLineInfo;
    MI_RGN_COMMON_ChnPortInfoOps_t stLineInfoOps;
    void *pMffHalIns;
    mi_rgn_BufInfo_t stMffCmdBufInfo;
    mi_rgn_BufListHeadData_t *pstMffCmdBufLhd;
    MI_U32 u32HalMffGroupNum;
    MI_U32 u32MffCmdBufSize;
    MI_RGN_DEBUG_WinInfo_t *pstDebugInfo;
    MI_RGN_HAL_DevCntData_t astHalMffCntData[3];
    MI_RGN_HAL_YUVPaletteEntry_t *pastHalMffPalette[3];
};

typedef struct MI_RGN_COMMON_MffInfo_s MI_RGN_COMMON_MffInfo_t;

struct MI_RGN_COMMON_CiInfo_s
{
    MI_U32 u32MapToRefCnt;
    mi_rgn_BufListHeadData_t *pstLumaLhd;
    MI_RGN_PASS_BufToRefCntListData_t stLumaBufToRefCntLd;
    mi_rgn_BufListHeadData_t *pstMapLhd;
    mi_rgn_BufInfo_t stWriteBuf;
    mi_rgn_BufInfo_t stReadBuf;
    MI_RGN_ColorInvertAttr_t stColorInvertAttr;
    MHAL_RGN_ColorInvertCalMode_e eCalMode;
    MHAL_RGN_ColorInvertStorageMode_e eStorageMode;
    void *pMhalIns;
    MI_RGN_DEBUG_WinInfo_t *pstDebugInfo;
    MI_BOOL bPreRead;
};

typedef struct MI_RGN_COMMON_CiInfo_s MI_RGN_COMMON_CiInfo_t;

struct MI_RGN_COMMON_ChnPortHeadData_s
{
    MI_RGN_PASS_BufManager_t stPassBufManager;
    MI_RGN_Size_t stWindowWin;
    MI_RGN_Size_t stScreenWin;
    MI_RGN_COMMON_OsdInfo_t *pstOsdInfo;
    MI_RGN_COMMON_ChnPortInfoOps_t stOsdInfoOps;
    MI_RGN_COMMON_MffInfo_t *pstMffInfo;
    MI_RGN_COMMON_ChnPortInfoOps_t stMffInfoOps;
    MI_RGN_COMMON_CiInfo_t *pstColorInvertInfo;
    MI_RGN_COMMON_ChnPortInfoOps_t stCiInfoOps;
    CamOsMutex_t gstBlankinglock;
    mi_rgn_fpVSync fpNotifyVsync;
    void *pVsyncCbPrivateData;
    MI_RGN_DEBUG_WinInfo_t stDebugInfo;
    mi_rgn_TimeCntFifo_t stUpdateCnt;
    mi_rgn_TimeCntFifo_t stDoneCnt;
    MI_BOOL abMaskRgn[E_MI_RGN_TYPE_MAX];
};

typedef struct MI_RGN_COMMON_ChnPortHeadData_s MI_RGN_COMMON_ChnPortHeadData_t;

struct MI_RGN_COMMON_HashMapHeadData_s
{
    struct CamOsHListNode_t stHlistNode;
    MI_RGN_ChnPort_t stChnPort;
    MI_RGN_COMMON_ChnPortHeadData_t stChnPortHeadData;
};

typedef struct MI_RGN_COMMON_HashMapHeadData_s MI_RGN_COMMON_HashMapHeadData_t;

MI_S32 mi_rgn_MemAllocCnt(MI_PHY pAddr, MI_U32 u32Size, mi_rgn_BufType_e eType, MI_U32 u32Line);

MI_S32 mi_rgn_MemFreeCnt(MI_PHY addr, mi_rgn_BufType_e eType);

MI_S32 MI_RGN_COMMON_GetChnPortListHead(MI_RGN_ChnPort_t *pstChnPort, MI_RGN_COMMON_ChnPortHeadData_t **ppststChnPortListHead);

MI_S32 MI_RGN_COMMON_ResetChnPortListHead(MI_RGN_COMMON_ChnPortHeadData_t *pstChnPortListHead);

MI_S32 MI_RGN_COMMON_ForEachHashMapHead(MI_S32 (*fpDoHashMapHeadNormal)(MI_RGN_COMMON_HashMapHeadData_t *), MI_S32 (*fpDoHashMapHeadTimeout)(MI_RGN_COMMON_HashMapHeadData_t *));

MI_S32 MI_RGN_COMMON_WindowWaitForBufferReady(MI_RGN_COMMON_ChnPortHeadData_t *pstChnPortListHead, MI_RGN_COMBINE_ChnPortSwBufInfo_t *pstChnPortSwBufInfo);

MI_S32 MI_RGN_COMMON_SetEnv(void);

MI_S32 MI_RGN_COMMON_Rmmod(void);

#endif
