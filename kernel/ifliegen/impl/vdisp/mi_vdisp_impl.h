#ifndef _MI_VDISP_IMPL_H_
#define _MI_VDISP_IMPL_H_

typedef struct MI_COMMON_RGNSUB_CliPrgn_s MI_COMMON_RGNSUB_CliPrgn_t;
typedef struct MI_COMMON_RGNSUB_Handle_s MI_COMMON_RGNSUB_Handle_t;
typedef struct MI_SYS_BufInfo_s MI_SYS_BufInfo_t;
typedef struct MI_SYS_FrameBufExtraConfig_s MI_SYS_FrameBufExtraConfig_t;
typedef struct MI_VDISP_IMPL_ChnInfo_s MI_VDISP_IMPL_ChnInfo_t;
typedef struct MI_VDISP_IMPL_DebugInfo_s MI_VDISP_IMPL_DebugInfo_t;
typedef struct MI_VDISP_IMPL_DevInfo_s MI_VDISP_IMPL_DevInfo_t;
typedef struct MI_VDISP_IMPL_ModDbgParams_s MI_VDISP_IMPL_ModDbgParams_t;
typedef struct MI_VDISP_IMPL_ModRes_s MI_VDISP_IMPL_ModRes_t;
typedef struct MI_VDISP_IMPL_OutPutBufQueue_s MI_VDISP_IMPL_OutBufQueue_t;
typedef struct MI_VDISP_IMPL_OverlayDoneInfo_s MI_VDISP_IMPL_OverlayDoneInfo_t;
typedef struct MI_VDISP_IMPL_ProcfsOps_s MI_VDISP_IMPL_ProcfsOps_t;
typedef struct MI_VDISP_IMPL_RectangleOverlay_s MI_VDISP_IMPL_RectangleOverlay_t;
typedef struct MI_VDISP_IMPL_Rectangle_s MI_VDISP_IMPL_Rectangle_t;
typedef struct MI_VDISP_IMPL_SyncInfo_s MI_VDISP_IMPL_SyncInfo_t;
typedef struct MI_VDISP_IMPL_Timer_s MI_VDISP_IMPL_Timer_t;
typedef struct MI_VDISP_InputPortAttr_s MI_VDISP_InputChnAttr_t;
typedef struct MI_VDISP_BufInfo_s MI_VDISP_OutBufInfo_t;
typedef struct MI_VDISP_OutputPortAttr_s MI_VDISP_OutputPortAttr_t;
typedef struct mi_sys_BindChnPort_s mi_sys_BindChnPort_t;
struct CamOsListHead_t;

#include "cam_fs_wrapper.h"
#include "cam_os_wrapper.h"
#include "mi_common_datatype.h"
#include "mi_common_rgnsub.h"
#include "mi_sys_datatype.h"
#include "mi_sys_internal.h"
#include "mi_sys_internal_rel.h"
#include "mi_vdisp_datatype.h"

extern CamOsTsem_t gp_moduleSem;

typedef enum
{
    E_VDISP_INPUTPORT_UNINIT = 0,
    E_VDISP_INPUTPORT_INIT = 1,
    E_VDISP_INPUTPORT_ENABLED = 2,
    E_VDISP_INPUTPORT_DISABLED = 3,
    E_VDISP_INPUTPORT_PAUSED = 4,
} MI_VDISP_IMPL_ChnStatus_e;

typedef enum
{
    E_VDISP_DEV_NOT_CREATE = 0,
    E_VDISP_DEV_CREATED = 1,
    E_VDISP_DEV_START = 2,
    E_VDISP_DEV_STOP = 3,
    E_VDISP_DEVICE_MAX = 4,
} MI_VDISP_IMPL_DevStatus_e;

struct MI_VDISP_IMPL_DebugInfo_s
{
    MI_U32 u32Cnt;
    MI_U8 u8Path[128];
    MI_PHY phyAddr;
    void *pVaddr;
    CamFsFd fd;
};

typedef struct MI_VDISP_IMPL_DebugInfo_s MI_VDISP_IMPL_DebugInfo_t;

struct MI_VDISP_IMPL_OverlayDoneInfo_s
{
    struct CamOsListHead_t stListNode;
    MI_SYS_BufInfo_t *pstDoneBuf;
};

typedef struct MI_VDISP_IMPL_OverlayDoneInfo_s MI_VDISP_IMPL_OverlayDoneInfo_t;

struct MI_VDISP_IMPL_SyncInfo_s
{
    MI_U32 u32X;
    MI_U32 u32Y;
    MI_U32 u32Width;
    MI_U32 u32Height;
    MI_U32 u32SyncRead;
};

typedef struct MI_VDISP_IMPL_SyncInfo_s MI_VDISP_IMPL_SyncInfo_t;

struct MI_VDISP_IMPL_Timer_s
{
    void *sysHwTimerInputTaskHandle;
    void *sysHwTimerOutputTaskHandle;
    CamOsAtomic_t bTriggered;
    MI_U64 u64OutTickStamp;
};

typedef struct MI_VDISP_IMPL_Timer_s MI_VDISP_IMPL_Timer_t;

struct MI_VDISP_IMPL_Rectangle_s
{
    MI_U32 u32X;
    MI_U32 u32Y;
    MI_U32 u32Width;
    MI_U32 u32Height;
    MI_U32 u32ChnId;
};

typedef struct MI_VDISP_IMPL_Rectangle_s MI_VDISP_IMPL_Rectangle_t;

struct MI_VDISP_IMPL_RectangleOverlay_s
{
    MI_U32 u32RectangleCnt;
    MI_VDISP_IMPL_Rectangle_t stRect[256];
};

typedef struct MI_VDISP_IMPL_RectangleOverlay_s MI_VDISP_IMPL_RectangleOverlay_t;

typedef enum
{
    E_MI_VDISP_NULL = 0,
    E_MI_VDISP_RUNNING = 1,
    E_MI_VDISP_DROP = 2,
    E_MI_VDISP_DONE = 3,
    E_MI_VDISP_MAX = 4,
} MI_VDISP_BufType_e;

struct MI_VDISP_BufInfo_s
{
    MI_VDISP_BufType_e eSubBufStatus[64];
    MI_COMMON_RGNSUB_CliPrgn_t dirtyRGN;
    MI_SYS_BufInfo_t *apstOverlayBufInfo[48];
    MI_SYS_BufInfo_t *pstSysBufInfo;
    MI_BOOL bDrop;
    MI_S64 s64TaskBufContentTimeStampInNS;
    MI_BOOL bAllSubBufDone;
};

typedef struct MI_VDISP_BufInfo_s MI_VDISP_OutBufInfo_t;

struct MI_VDISP_IMPL_OutPutBufQueue_s
{
    CamOsMutex_t stQueueMutex;
    MI_U32 u32Write;
    MI_U32 au32Read[64];
    MI_U32 u32Done;
    MI_VDISP_OutBufInfo_t *pstOutBufInfo;
    MI_U32 u32OutputTaskMax;
};

typedef struct MI_VDISP_IMPL_OutPutBufQueue_s MI_VDISP_IMPL_OutBufQueue_t;

struct MI_VDISP_IMPL_ChnInfo_s
{
    MI_U32 u32ChnId;
    MI_VDISP_IMPL_ChnStatus_e eChnStatus;
    MI_VDISP_IMPL_SyncInfo_t stSyncInfo;
    MI_VDISP_InputChnAttr_t stChnAttr;
    CamOsAtomic_t stAtomSubTask;
    mi_sys_BindChnPort_t stBindPeerInfo;
    MI_VDISP_IMPL_DebugInfo_t stInDebug;
    struct
    {
        MI_U32 u32DoneCnt;
        MI_U32 u32DropCnt;
        MI_U32 u32NullCnt;
    };
    void *private_data;
    struct CamOsListHead_t OverlayDoneListHead;
    MI_BOOL bCanSkipAlloc;
    MI_BOOL bMoveToTop;
    MI_U16 u16HPixelAlignment;
    MI_U16 u16VPixelAlignment;
};

typedef struct MI_VDISP_IMPL_ChnInfo_s MI_VDISP_IMPL_ChnInfo_t;

struct MI_VDISP_IMPL_DevInfo_s
{
    MI_U64 u64EnableChns;
    MI_U32 u32DevId;
    MI_VDISP_IMPL_DevStatus_e eDevStatus;
    MI_VDISP_IMPL_ChnInfo_t astChnInfo[64];
    struct
    {
        MI_U32 u32OutDoneCnt;
        MI_VDISP_OutputPortAttr_t stOutPortAttr;
        MI_S32 s32OutJitterUs;
    };
    MI_SYS_DRV_HANDLE hDevSysHandle;
    CamOsAtomic_t stAllocatorCnt;
    CamOsAtomic_t stAtomOutTask;
    MI_VDISP_IMPL_Timer_t stTimer;
    MI_VDISP_IMPL_DebugInfo_t stOutDebug;
    MI_SYS_BufInfo_t stPrevOutBuf;
    MI_VDISP_IMPL_OutBufQueue_t stOutBufQueue;
    struct
    {
        MI_U32 u32OverlayChnCnt;
        MI_VDISP_IMPL_RectangleOverlay_t stRectangleOverlay;
        MI_U32 au32ChnOrder[48];
        MI_U32 u32Split;
    };
};

typedef struct MI_VDISP_IMPL_DevInfo_s MI_VDISP_IMPL_DevInfo_t;

struct MI_VDISP_IMPL_ModRes_s
{
    MI_BOOL bInit;
    MI_COMMON_RGNSUB_Handle_t stRgnsubHandle[4];
    CamOsRwsem_t stDevLock[4];
    MI_VDISP_IMPL_DevInfo_t astDevInfo[4];
};

typedef struct MI_VDISP_IMPL_ModRes_s MI_VDISP_IMPL_ModRes_t;

struct MI_VDISP_IMPL_ProcfsOps_s
{
    MI_S32 (*MI_VDISP_IMPL_EnableInputChannel)(MI_VDISP_DEV, MI_VDISP_CHN);
    MI_S32 (*MI_VDISP_IMPL_DisableInputChannel)(MI_VDISP_DEV, MI_VDISP_CHN);
    MI_S32 (*MI_VDISP_IMPL_PauseInputChannel)(MI_VDISP_DEV, MI_VDISP_CHN);
    MI_S32 (*MI_VDISP_IMPL_ResumeInputChannel)(MI_VDISP_DEV, MI_VDISP_CHN);
    MI_S32 (*MI_VDISP_IMPL_StartDev)(MI_VDISP_DEV);
    MI_S32 (*MI_VDISP_IMPL_StopDev)(MI_VDISP_DEV);
    MI_S32 (*MI_VDISP_IMPL_MoveToTop)(MI_VDISP_DEV, MI_VDISP_CHN);
};

typedef struct MI_VDISP_IMPL_ProcfsOps_s MI_VDISP_IMPL_ProcfsOps_t;

struct MI_VDISP_IMPL_ModDbgParams_s
{
    MI_VDISP_IMPL_ModRes_t *pstVdispModRes;
    MI_VDISP_IMPL_ProcfsOps_t *pstVdispProcfsOps;
};

typedef struct MI_VDISP_IMPL_ModDbgParams_s MI_VDISP_IMPL_ModDbgParams_t;

void MI_VDISP_IMPL_InitSubBufInfo(MI_SYS_BufInfo_t *pstSubBuf, MI_U64 u64TargetPts, MI_VDISP_InputChnAttr_t *pstChnAttr, MI_SYS_BufInfo_t *pstOutputBuf, MI_SYS_FrameBufExtraConfig_t *pstBufExtraConf);

MI_VDISP_OutBufInfo_t *MI_VDISP_IMPL_FindOutPutBuf(MI_PHY PhyAddr, MI_U32 u32ChnId, MI_VDISP_IMPL_OutBufQueue_t *pstOutBufQueue);

MI_BOOL MI_VDISP_IMPL_CheckInputAlignment(MI_VDISP_IMPL_DevInfo_t *pstDevInfo, MI_U32 u32ChnId);

MI_S32 MI_VDISP_IMPL_Init(void);

MI_S32 MI_VDISP_IMPL_Exit(void);

MI_S32 MI_VDISP_IMPL_CreateDevice(MI_VDISP_DEV DevId);

MI_S32 MI_VDISP_IMPL_DestroyDevice(MI_VDISP_DEV DevId);

MI_S32 MI_VDISP_IMPL_SetOutputPortAttr(MI_VDISP_DEV DevId, MI_VDISP_PORT PortId, MI_VDISP_OutputPortAttr_t *pstOutputPortAttr);

MI_S32 MI_VDISP_IMPL_GetOutputPortAttr(MI_VDISP_DEV DevId, MI_VDISP_PORT PortId, MI_VDISP_OutputPortAttr_t *pstOutputPortAttr);

MI_S32 MI_VDISP_IMPL_SetInputChannelAttr(MI_VDISP_DEV DevId, MI_VDISP_CHN ChnId, MI_VDISP_InputChnAttr_t *pstChnAttr);

MI_S32 MI_VDISP_IMPL_GetInputChannelAttr(MI_VDISP_DEV DevId, MI_VDISP_CHN ChnId, MI_VDISP_InputChnAttr_t *pstInputChnAttr);

MI_S32 MI_VDISP_IMPL_EnableInputChannel(MI_VDISP_DEV DevId, MI_VDISP_CHN ChnId);

MI_S32 MI_VDISP_IMPL_DisableInputChannel(MI_VDISP_DEV DevId, MI_VDISP_CHN ChnId);

MI_S32 MI_VDISP_IMPL_ResumeInputChannel(MI_VDISP_DEV DevId, MI_VDISP_CHN ChnId);

MI_S32 MI_VDISP_IMPL_PauseInputChannel(MI_VDISP_DEV DevId, MI_VDISP_CHN ChnId);

MI_S32 MI_VDISP_IMPL_StartDev(MI_VDISP_DEV DevId);

MI_S32 MI_VDISP_IMPL_StopDev(MI_VDISP_DEV DevId);

MI_S32 MI_VDISP_IMPL_MoveToTop(MI_VDISP_DEV DevId, MI_VDISP_CHN ChnId);

#endif
