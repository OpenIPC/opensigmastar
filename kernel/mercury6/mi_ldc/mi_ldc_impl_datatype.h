#ifndef _MI_LDC_IMPL_DATATYPE_H_
#define _MI_LDC_IMPL_DATATYPE_H_

#include "cam_os_wrapper.h"
#include "mhal_cmdq.h"
#include "mhal_ldc.h"
#include "mi_common_datatype.h"
#include "mi_ldc_datatype.h"
#include "mi_mve.h"
#include "mi_sys_datatype.h"
#include "mi_sys_internal.h"

typedef enum
{
    E_MI_LDC_CHANNEL_STATUS_INITED = 0,
    E_MI_LDC_CHANNEL_STATUS_START = 1,
    E_MI_LDC_CHANNEL_STATUS_STOP = 2,
    E_MI_LDC_CHANNEL_STATUS_DESTROYED = 3,
    E_MI_LDC_CHANNEL_STATUS_NUM = 4,
} MI_LDC_IMPL_ChannelStatus_e;

struct MI_LDC_IMPL_MmaBuf_s
{
    MI_PHY phyAddr;
    MI_U32 u32BufSize;
    void *pVirAddr;
};

typedef struct MI_LDC_IMPL_MmaBuf_s MI_LDC_IMPL_MmaBuf_t;

struct MI_LDC_IMPL_OutPortInfo_s
{
    MI_BOOL bEnable;
    MI_BOOL bYuyvOutput;
    MI_LDC_OutputPortAttr_t stPortMode;
    MI_U64 u64GetOutputBufferCnt;
    MI_U64 u64GetOutputBuffFailCnt;
    MI_U64 u64FinishOutputBufferCnt;
    MI_U32 u32FrameCntpers;
    MI_U32 u32FrameCntJiffies;
    MI_U8 u8PortFps;
    MI_U64 u64OverTimeCnt;
};

typedef struct MI_LDC_IMPL_OutPortInfo_s MI_LDC_IMPL_OutPortInfo_t;

struct MI_LDC_IMPL_InBuffInfo_s
{
    MI_SYS_PixelFormat_e ePixelFormat;
    MI_U16 u16Width;
    MI_U16 u16Height;
    void *pVirAddr[3];
    MI_PHY phyAddr[3];
    MI_U32 u32Stride[3];
};

typedef struct MI_LDC_IMPL_InBuffInfo_s MI_LDC_IMPL_InBuffInfo_t;

struct MI_LDC_IMPL_ViewInfo_s
{
    MI_LDC_IMPL_MmaBuf_t stLdcViewBinInfo;
};

typedef struct MI_LDC_IMPL_ViewInfo_s MI_LDC_IMPL_ViewInfo_t;

typedef enum
{
    E_MI_LDC_VIEW_RES_SCORE_INV = 0,
    E_MI_LDC_VIEW_RES_SCORE_1 = 1,
    E_MI_LDC_VIEW_RES_SCORE_2 = 2,
    E_MI_LDC_VIEW_RES_SCORE_MAX = 3,
} MI_LDC_IMPL_ViewResScore_e;

typedef enum
{
    E_MI_LDC_BLENDING_STATUS_NONE = 0,
    E_MI_LDC_BLENDING_STATUS_READY = 1,
    E_MI_LDC_BLENDING_STATUS_FAIL = 2,
} MI_LDC_IMPL_BlendingStatus_e;

struct MI_LDC_IMPL_Blending_s
{
    MI_LDC_IMPL_BlendingStatus_e eStatus;
    MI_U32 eMode;
    MVE_HANDLE hMve;
    MVE_SRC_IMAGE_S alpha0;
    MVE_SRC_IMAGE_S stAlphaLow;
    MVE_SRC_IMAGE_S stStrip[2];
    MI_LDC_IMPL_MmaBuf_t stStripBuf[2];
    void *pWorkBuf;
    MI_U32 u32Width;
    MI_U32 u32Height;
    MI_U32 u32SrcX;
    MI_U32 u32DstX;
    MI_U32 u32RestWidth;
};

typedef struct MI_LDC_IMPL_Blending_s MI_LDC_IMPL_Blending_t;

struct MI_LDC_IMPL_ViewRes_s
{
    MI_LDC_IMPL_ViewResScore_e eScore;
    MI_U64 u64Pts;
    MI_U32 u32Ref;
    MI_S32 s32ViewNum;
    MI_LDC_IMPL_Blending_t stBlending;
    MI_LDC_IMPL_ViewInfo_t stLdcViewInfo[100];
};

typedef struct MI_LDC_IMPL_ViewRes_s MI_LDC_IMPL_ViewRes_t;

struct MI_LDC_IMPL_ChnAttr_s
{
    MI_LDC_WorkMode_e eMode;
    MI_BOOL bUseProjection3x3Matrix;
    MI_S32 as32Projection3x3Matrix[9];
    MI_U16 u16UserSliceNum;
    MI_BOOL bBypass;
    MI_U32 u32FocalLengthX;
    MI_U32 u32FocalLengthY;
    MI_LDC_IMPL_MmaBuf_t stConfigBuf;
    MI_LDC_MapInfoType_e eInfoType;
    MI_LDC_IMPL_MmaBuf_t stCalibInfo;
    MI_LDC_IMPL_MmaBuf_t stDispMapInfo_X;
    MI_LDC_IMPL_MmaBuf_t stDispMapInfo_Y;
};

typedef struct MI_LDC_IMPL_ChnAttr_s MI_LDC_IMPL_ChnAttr_t;

struct MI_LDC_IMPL_TaskInfo_s
{
    MI_U32 u32TaskIsrCnt;
};

typedef struct MI_LDC_IMPL_TaskInfo_s MI_LDC_IMPL_TaskInfo_t;

struct MI_LDC_IMPL_TimeTrace_s
{
    MI_U64 u64TraceStart;
    MI_U64 u64TraceEnd;
};

typedef struct MI_LDC_IMPL_TimeTrace_s MI_LDC_IMPL_TimeTrace_t;

#define LDC_TRACE_BLK_NUM 650

typedef struct
{
    MI_U32 s32DumpOutStrmCnt;
    MI_S8 s8DumpOutStrmPath[128];
    MI_BOOL bUseHardEIS;
    MI_S32 s32LoopBufCnt;
    MI_S32 s32LoopCurCnt;
    MI_LDC_IMPL_MmaBuf_t stBufInfo;
    MI_PHY phyAddr[3];
    void *pVirAddr[3];
    MI_SYS_BufInfo_t *pstInBufInfo;
    mi_sys_ChnInputTaskInfo_t *pstInputTask;
    CamOsAtomic_t stAtomicLockCnt;
    MI_S32 s32WLockCnt;
    MI_S32 s32VLockCnt;
    MI_U32 u32TraceLevel;
    MI_U64 u64IgnView;
    MI_U64 u64IgnBlk;
    MI_LDC_IMPL_TimeTrace_t stEptzInit;
    MI_LDC_IMPL_TimeTrace_t stOneBincalcSize;
    MI_LDC_IMPL_TimeTrace_t stOneBinGenTime;
    MI_LDC_IMPL_TimeTrace_t stBinGenTotalTime;
    MI_LDC_IMPL_TimeTrace_t stLdcDoneTime;
    MI_LDC_IMPL_TimeTrace_t stFrameDoneTime;
    MI_LDC_IMPL_TimeTrace_t stBlendingTime;
    MI_LDC_IMPL_TimeTrace_t stTrigToDoneTime[100][LDC_TRACE_BLK_NUM];
    MI_LDC_IMPL_TimeTrace_t stViewTime[100];
} MI_LDC_ChnDebug_t;

struct MI_LDC_IMPL_EptzCfgBinHeader_s
{
    MI_U32 u32MagicNumber;
    MI_U32 u32BinType;
    MI_U32 u32BufSize;
    MI_U16 u16BinCount;
    MI_U16 u16BinIndex;
};

typedef struct MI_LDC_IMPL_EptzCfgBinHeader_s MI_LDC_IMPL_EptzCfgBinHeader_t;

typedef enum
{
    E_EPTZ_CONFIG_MIN = 0,
    E_EPTZ_CONFIG_JSON = 1,
    E_EPTZ_CONFIG_NORMAL = 2,
    E_EPTZ_CONFIG_FILE_PATH = 3,
    E_EPTZ_CONFIG_BIN_DEBUG = 4,
    E_EPTZ_CONFIG_JSON_MULTI_VIEW = 5,
    E_EPTZ_CONFIG_UNKNOWN = 6,
} MI_LDC_EptzCfgType_e;

struct MI_LDC_IMPL_EPTZ_Res_s
{
    void *pstLibChnAttr;
    void *pstLibParamAddr;
    void *pstLibParamList;
    void *hLib;
    void *hcjson;
    MI_LDC_IMPL_MmaBuf_t stLibWorkBuf;
};

typedef struct MI_LDC_IMPL_EPTZ_Res_s MI_LDC_IMPL_EPTZ_Res_t;

struct MI_LDC_IMPL_StaleBin_s
{
    MI_LDC_IMPL_MmaBuf_t stBin;
    MI_U64 u64Pts;
    struct CamOsListHead_t node;
};

typedef struct MI_LDC_IMPL_StaleBin_s MI_LDC_IMPL_StaleBin_t;

struct MI_LDC_IMPL_ViewConfig_s
{
    MI_LDC_EptzCfgType_e eCfgType;
    MI_LDC_IMPL_EPTZ_Res_t stEptzCfg;
};

typedef struct MI_LDC_IMPL_ViewConfig_s MI_LDC_IMPL_ViewConfig_t;

struct MI_LDC_IMPL_ChnInfo_s
{
    MI_BOOL bCreated;
    MI_U32 u32ChnId;
    MI_U32 u32MagicNumber;
    MI_LDC_IMPL_ChannelStatus_e eStatus;
    MI_LDC_IMPL_InBuffInfo_t stSrcWin;
    MI_LDC_IMPL_OutPortInfo_t stOutPortInfo[1];
    CamOsRwsem_t stChnRwLock;
    CamOsAtomic_t stAtomTask;
    MI_U64 u64GetInputBufferCnt;
    MI_U64 u64GetInputBufferTodoCnt;
    MI_U8 u8HoldBufferCnt;
    MHAL_LDC_INST_HANDLE hLdcInst;
    CamOsTsem_t stViewResMutex;
    CamOsTsem_t stCfgMutex;
    MI_LDC_IMPL_ChnAttr_t stInternalChnAttr;
    MI_LDC_IMPL_ViewRes_t stLdcViewRes[2];
    struct CamOsListHead_t listStaleBin;
    MI_LDC_IMPL_ViewConfig_t stViewConfig;
    MI_U8 u8LdcChnViewNum;
    MI_U32 last_jiffies;
    MI_BOOL bNeedDropTask;
    MI_U64 u64ReTrigTime;
    MI_LDC_ChnDebug_t stDebug;
    void *private_data;
    struct CamOsListHead_t node;
};

typedef struct MI_LDC_IMPL_ChnInfo_s MI_LDC_IMPL_ChnInfo_t;

struct MI_LDC_IMPL_DevInfo_s
{
    MI_BOOL bCreated;
    MI_U32 u32DevId;
    MI_U32 u32MagicNumber;
    MI_SYS_DRV_HANDLE hDevSysHandle;
    MI_U32 u32ChannelCreatedNum;
    MI_BOOL bEnbaleIrq;
    MI_U32 u32LdcIrqNum;
    MHAL_LDC_DEV_HANDLE hLdcHandle;
    MHAL_CMDQ_CmdqInterface_t *pstLdcCmdQInf;
    MI_U32 u32LdcTotalBlkNum;
    MI_U32 u32IsrCnt;
    MI_U32 u32BlockDoneCnt;
    MI_U32 u32FrameDoneCnt;
    MI_BOOL bIsrTrigger;
    CamOsCondition_t stCompletion;
    CamOsMemCache_t stTaskInfoMemCach;
    MI_U64 u64IsrDoneTime;
    CamOsTsem_t stDevLock;
    struct CamOsListHead_t listChnHead;
    struct CamOsListHead_t node;
};

typedef struct MI_LDC_IMPL_DevInfo_s MI_LDC_IMPL_DevInfo_t;

struct MI_LDC_IMPL_ModRes_s
{
    MI_U32 u32InitCnt;
    MI_U32 u32MagicNumber;
    struct CamOsListHead_t listDevHead;
    CamOsTsem_t stModLock;
};

typedef struct MI_LDC_IMPL_ModRes_s MI_LDC_IMPL_ModRes_t;

struct MI_LDC_IMPL_AlgoParam_s
{
    MI_U16 u16UserSliceNum;
    MI_S32 as32Projection3x3Matrix[900];
    MI_U64 u64Pts;
};

typedef struct MI_LDC_IMPL_AlgoParam_s MI_LDC_IMPL_AlgoParam_t;

struct MI_LDC_IMPL_BlkTask_s
{
    void *pstBin;
    void *pstBinHead;
    void *pstBlkCfg;
    MI_U32 u32BlockIndex;
    union
    {
        struct
        {
            void *pVirTableX;
            void *pVirTableY;
            void *pVirTableWeight;
        } LutTask;
        struct
        {
            MI_PHY phyTBlBaseAddr;
        } OtTask;
        struct
        {
            MI_S32 *ps32Matrix;
        } EisTask;
    };
    MHAL_CMDQ_CmdqInterface_t *pCmdqIntf;
    MI_SYS_FrameData_t *pstInputFrame;
    MI_SYS_FrameData_t *pstOutputFrame;
};

typedef struct MI_LDC_IMPL_BlkTask_s MI_LDC_IMPL_BlkTask_t;

#endif
