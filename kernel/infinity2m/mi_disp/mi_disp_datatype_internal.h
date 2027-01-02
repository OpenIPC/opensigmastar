#ifndef _MI_DISP_DATATYPE_INTERNAL_H_
#define _MI_DISP_DATATYPE_INTERNAL_H_

#include "mi_sys_internal.h"
#include "mi_common_datatype.h"
#include "mi_disp_datatype.h"
#include "mi_sys_datatype.h"
#include "mi_gfx_datatype.h"

struct MI_DISP_LayerRes_s;
struct MI_DISP_DevRes_s;

struct stDispCheckFramePts_s
{
    MI_U64 u64Pts;
    MI_BOOL bCheckFramePts;
    MI_U32 u32CheckFramePtsBufCnt;
};

typedef struct stDispCheckFramePts_s stDispCheckFramePts_t;

struct stDispCheckFrameRate_s
{
    MI_BOOL bstat;
    MI_BOOL bFirstSet;
    MI_U32 u32GetBufCnt;
    MI_U32 u32FlipBufCnt;
    MI_U64 u64LastInputFrameTime;
    MI_U64 u64CurrentInputFrameTime;
    MI_U64 u64InterValTimeMAX[3];
    MI_U64 u64InterValTimeMIN[3];
    MI_U64 u64InterValTimeSum;
};

typedef struct stDispCheckFrameRate_s stDispCheckFrameRate_t;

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

struct MI_DISP_PortRes_s
{
    void *apInputObjs;
    MI_DISP_VidWinRect_t stDispWin;
    MI_DISP_VidWinRect_t stCropWin;
    MI_DISP_InputPortAttr_t stInputPortAttr;
    MI_BOOL bEnable;
    MI_BOOL bClrAllBuff;
    MI_BOOL bClrPendingBuff;
    MI_BOOL bDisabledInside;
    MI_BOOL bCrop;
    MI_BOOL bAttrChanged;
    MI_DISP_SyncMode_e eSyncMode;
    MI_DISP_InputPortStatus_e eStatus;
    MI_DISP_InputPortStatus_e eCurrentStatus;
    MI_U64 u64LastFiredTimeStamp;
    MI_U64 u64LastFramePts;
    MI_U64 u64RecvCurPts;
    MI_U64 u64NextPts;
    MI_U64 u64FiredDiff;
    MI_U64 u64PtsResetCnt;
    MI_BOOL bFramePtsBefore;
    mi_sys_ChnInputTaskInfo_t *pstOnScreenTask;
    /* A picture waits as pending, is fired when its address is in the display,
     * and is on the screen from the next vsync until another one replaces it. */
    mi_sys_ChnInputTaskInfo_t *pstFiredTask;
    mi_sys_ChnInputTaskInfo_t *pstPendingTask;
    struct MI_DISP_LayerRes_s *pstLayerRes;
    mi_sys_BindChnPort_t *pstBindChnPortInfo;
    MI_BOOL bDumpFrame;
    MI_BOOL bStopGetInBuf;
    MI_U8 u8PortFps;
    MI_U8 pu8DumpFramePath[50];
    MI_U32 u32DropTaskCnt;
    MI_U32 u32FinishTaskCnt;
    MI_U32 u32FrameCntJiffies;
    MI_U32 u32StepTaskCnt;
    MI_U32 u32DarkISRNum;
    MI_U32 u32RetryCnt;
    MI_U32 u32RetryCntJiffies;
    MI_U32 u32RetryPerSec;
    MI_U32 u32RetryTotal;
    MI_U32 u32FrcPeriodUs;
    MI_U64 u64FrcNextUs;
    stDispCheckFramePts_t stDispCheckFramePts;
    stDispCheckFrameRate_t stDispCheckFrameRate;
    stDispCheckBuffInfo_t stDispCheckBuffInfo;
    mi_sys_ChnInputTaskInfo_t *LastDropTask;
};

typedef struct MI_DISP_PortRes_s MI_DISP_PortRes_t;

/* 180 degrees: the blitter turns each picture of port 0 into one half of a
 * buffer while the other half is on the screen. */
struct MI_DISP_RotateBuf_s
{
    MI_PHY phyAddr;
    MI_U32 u32HalfSize;
    MI_U8 u8Half;    /* the one last given to the display */
    MI_BOOL bTurned; /* pstTask is ready in the other one */
    mi_sys_ChnInputTaskInfo_t *pstTask;
    MI_S32 (*pfnClose)(void);
    MI_S32 (*pfnBitBlit)(MI_GFX_Surface_t *, MI_GFX_Rect_t *, MI_GFX_Surface_t *, MI_GFX_Rect_t *, MI_GFX_Opt_t *, MI_U16 *);
    MI_S32 (*pfnWaitAllDone)(MI_BOOL, MI_U16);
};

typedef struct MI_DISP_RotateBuf_s MI_DISP_RotateBuf_t;

struct MI_DISP_LayerRes_s
{
    MI_U8 u8LayerID;
    MI_BOOL bCreate;
    MI_BOOL bLayerEnabled;
    MI_U8 u8BindedDevID;
    MI_U32 u32Toleration;
    void *apLayerObjs;
    MI_DISP_VideoLayerAttr_t stVideoLayerAttr;
    MI_DISP_RotateConfig_t stRotateConfig;
    MI_DISP_RotateBuf_t stRotateBuf;
    MI_DISP_PortRes_t astPortRes[16];
    struct list_head stLayerNode;
    struct MI_DISP_DevRes_s *pstDevRes;
};

typedef struct MI_DISP_LayerRes_s MI_DISP_LayerRes_t;

struct MI_DISP_DevPassRes_s
{
    MI_U8 u8PassId;
    mi_sys_DevPassOpsInfo_t stDevPassOpsInfo;
    struct MI_DISP_DevRes_s *pstDevRes;
};

typedef struct MI_DISP_DevPassRes_s MI_DISP_DevPassRes_t;

struct MI_DISP_DevRes_s
{
    MI_BOOL bInit;
    MI_BOOL bDISPEnabled;
    MI_BOOL bIrqEnabled;
    MI_U8 u8DevId;
    MI_SYS_DRV_HANDLE hDevSysHandle;
    void *pstDevObj;
    MI_U32 u32DevIrq;
    MI_U32 u32ISRNum;
    MI_U32 u32MaxChnNum;
    MI_U32 u32BgColor;
    MI_U32 u32Interface;
    MI_U32 u32VsyncInterval;
    MI_DISP_OutputTiming_e eDeviceTiming[10];
    MI_DISP_SyncInfo_t stSyncInfo;
    MI_DISP_ColorTemperature_t stColorTempInfo;
    MI_DISP_GammaParam_t stGammaParam;
    MI_DISP_VgaParam_t stVgaParam;
    MI_DISP_HdmiParam_t stHdmiParam;
    MI_DISP_CvbsParam_t stCvbsParam;
    MI_DISP_LcdParam_t stLcdParam;
    MI_U64 u64LastIntTimeStamp;
    MI_U64 u64CurrentIntTimeStamp;
    MI_U32 u32AccumInterruptCnt;
    MI_U32 u32AccumInterruptTimeStamp;
    struct list_head stBindedLayer;
    struct MI_DISP_ModRes_s *pstModRes;
    MI_DISP_DevPassRes_t stDevPassRes;
};

typedef struct MI_DISP_DevRes_s MI_DISP_DevRes_t;

struct MI_DISP_ModRes_s
{
    MI_BOOL bInit;
    MI_DISP_DevRes_t astDevRes[1];
};

typedef struct MI_DISP_ModRes_s MI_DISP_ModRes_t;

#endif
