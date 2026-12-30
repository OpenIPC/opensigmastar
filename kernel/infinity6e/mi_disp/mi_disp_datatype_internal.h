#ifndef _MI_DISP_DATATYPE_INTERNAL_H_
#define _MI_DISP_DATATYPE_INTERNAL_H_

#include "cam_os_wrapper.h"
#include "mi_common_datatype.h"
#include "mi_disp_datatype.h"
#include "mi_sys_datatype.h"
#include "mi_sys_internal.h"

struct MI_DISP_LayerRes_s;
struct CamOsListHead_t;
struct MI_DISP_DevRes_s;

struct stDispCheckFramePts_s
{
    MI_BOOL bCheckFramePts;
    MI_U64 u64Pts;
    MI_U32 u32CheckFramePtsBufCnt;
};

typedef struct stDispCheckFramePts_s stDispCheckFramePts_t;

struct stDispCheckBuffInfo_s
{
    MI_U32 u32InportRecvBufCnt;
    MI_U32 u32RecvBufWidth;
    MI_U32 u32RecvBufHeight;
    MI_U32 u32ContentWidth;
    MI_U32 u32ContentHeight;
    MI_U32 u32RecvBufStride;
    MI_SYS_PixelFormat_e ePixFormat;
};

typedef struct stDispCheckBuffInfo_s stDispCheckBuffInfo_t;

typedef enum
{
    E_MI_DISP_FRAME_NORMAL = 0,
    E_MI_DISP_FRAME_WAIT = 1,
    E_MI_DISP_FRAME_DROP = 2,
    E_MI_DISP_FRAME_SHOW_LAST = 3,
} MI_DISP_HandleFrame_e;

struct MI_DISP_PortRes_s
{
    void *pInputPortObj;
    MI_BOOL bEnable;
    MI_BOOL bClrAllBuff;
    MI_BOOL bClrPendingBuff;
    MI_BOOL bDisabledInside;
    MI_BOOL bCrop;
    MI_BOOL bFirstShowFrame;
    MI_BOOL bFramePtsBefore;
    MI_U64 u64LastFiredTimeStamp;
    MI_U64 u64FiredDiff;
    MI_U64 u64PtsResetCnt;
    MI_DISP_SyncMode_e eSyncMode;
    MI_DISP_InputPortStatus_e eStatus;
    MI_DISP_InputPortStatus_e eCurrentStatus;
    MI_DISP_VidWinRect_t stDispWin;
    MI_DISP_VidWinRect_t stCropWin;
    MI_DISP_InputPortAttr_t stInputPortAttr;
    struct MI_DISP_LayerRes_s *pstLayerRes;
    mi_sys_BindChnPort_t *pstBindChnPortInfo;
    mi_sys_ChnInputTaskInfo_t *pstFiredTask;
    mi_sys_ChnInputTaskInfo_t *pstOnScreenTask;
    CamOsTsem_t stPortResSem;
    MI_BOOL bDumpFrame;
    MI_BOOL bStopGetInBuf;
    MI_U8 u8PortFps;
    MI_U8 pu8DumpFramePath[50];
    MI_U32 u32DropTaskCnt;
    MI_U32 u32FinishTaskCnt;
    MI_U32 u32FrameCntJiffies;
    MI_U32 u32StepTaskCnt;
    stDispCheckFramePts_t stDispCheckFramePts;
    stDispCheckBuffInfo_t stDispCheckBuffInfo;
    mi_sys_ChnInputTaskInfo_t *LastDropTask;
};

typedef struct MI_DISP_PortRes_s MI_DISP_PortRes_t;

struct MI_DISP_LayerRes_s
{
    MI_U8 u8LayerID;
    MI_U8 u8BindedDevID;
    MI_BOOL bCreate;
    MI_BOOL bLayerEnabled;
    MI_U32 u32Toleration;
    struct CamOsListHead_t stLayerNode;
    MI_DISP_VideoLayerAttr_t stVideoLayerAttr;
    MI_DISP_RotateConfig_t stRotateConfig;
    MI_DISP_PortRes_t astPortRes[1];
    void *pVideoLayerObj;
    struct MI_DISP_DevRes_s *pstDevRes;
    CamOsTsem_t stLayerResSem;
};

typedef struct MI_DISP_LayerRes_s MI_DISP_LayerRes_t;

struct MI_DISP_DmaRes_s
{
    MI_U32 u32BindMode;
    void *pDmaObj;
    MI_U32 u32InputWidth;
    MI_U32 u32InputHeight;
    MI_U32 u32OutputWidth;
    MI_U32 u32OutputHeight;
};

typedef struct MI_DISP_DmaRes_s MI_DISP_DmaRes_t;

struct MI_DISP_DevPassRes_s
{
    MI_U8 u8PassId;
    mi_sys_DevPassOpsInfo_t stDevPassOpsInfo;
};

typedef struct MI_DISP_DevPassRes_s MI_DISP_DevPassRes_t;

struct MI_DISP_DevRes_s
{
    void *pDispDevObj;
    MI_SYS_DRV_HANDLE hDevSysHandle;
    MI_BOOL bInit;
    MI_BOOL bDISPEnabled;
    MI_BOOL bIrqEnabled;
    MI_U8 u8DevId;
    MI_U32 u32DevIrq;
    MI_U32 u32ISRNum;
    MI_U32 u32BgColor;
    MI_U32 u32Interface;
    MI_U64 u64LastIntTimeStamp;
    MI_U64 u64CurrentIntTimeStamp;
    MI_U32 u32AccumInterruptCnt;
    MI_U32 u32AccumInterruptTimeStamp;
    MI_U32 u32VsyncInterval;
    MI_DISP_OutputTiming_e eDeviceTiming[13];
    MI_DISP_SyncInfo_t stSyncInfo;
    MI_DISP_ColorTemperature_t stColorTempInfo;
    MI_DISP_GammaParam_t stGammaParam;
    MI_DISP_VgaParam_t stVgaParam;
    MI_DISP_HdmiParam_t stHdmiParam;
    MI_DISP_CvbsParam_t stCvbsParam;
    MI_DISP_LcdParam_t stLcdParam;
    struct CamOsListHead_t stBindedLayer;
    MI_DISP_DevPassRes_t stDevPassRes;
    CamOsTsem_t stDevResSem;
    MI_DISP_DmaRes_t stDmaRes;
};

typedef struct MI_DISP_DevRes_s MI_DISP_DevRes_t;

struct MI_DISP_ModRes_s
{
    MI_U8 u8InitCnt;
    MI_DISP_DevRes_t astDevRes[1];
    MI_DISP_LayerRes_t astLayerRes[1];
};

typedef struct MI_DISP_ModRes_s MI_DISP_ModRes_t;

#endif
