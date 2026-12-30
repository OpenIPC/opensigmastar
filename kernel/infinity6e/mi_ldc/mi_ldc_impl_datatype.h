#ifndef _MI_LDC_IMPL_DATATYPE_H_
#define _MI_LDC_IMPL_DATATYPE_H_

#include "cam_os_wrapper.h"
#include "mhal_cmdq.h"
#include "mhal_ldc.h"
#include "mi_common_datatype.h"
#include "mi_eptz_linux.h"
#include "mi_ldc_datatype.h"
#include "mi_mve.h"
#include "mi_sys_datatype.h"
#include "mi_sys_internal.h"
#include "mi_ldc_bin_cfg.h"

#define MI_LDC_MAX_VIEW_NUM 12
#define MI_LDC_MAX_BLK_NUM 650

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

struct MI_LDC_IMPL_ViewBinInfo_s
{
    MI_PHY phyAddr;
    MI_LDC_BIN_Config_t *pVirAddr;
    MI_U32 u32Size;
};

typedef struct MI_LDC_IMPL_ViewBinInfo_s MI_LDC_IMPL_ViewBinInfo_t;

struct MI_LDC_IMPL_ViewInfo_s
{
    MI_LDC_IMPL_ViewBinInfo_t stLdcViewBinInfo;
};

typedef struct MI_LDC_IMPL_ViewInfo_s MI_LDC_IMPL_ViewInfo_t;

typedef enum
{
    E_MI_LDC_VIEW_RES_SCORE_INV = 0,
    E_MI_LDC_VIEW_RES_SCORE_1 = 1,
    E_MI_LDC_VIEW_RES_SCORE_2 = 2,
    E_MI_LDC_VIEW_RES_SCORE_MAX = 3,
} MI_LDC_IMPL_ViewResScore_e;

struct MI_LDC_IMPL_ViewRes_s
{
    MI_LDC_IMPL_ViewResScore_e eScore;
    MI_U64 u64Pts;
    MI_U32 u32Ref;
    MI_S32 s32ViewNum;
    mi_eptz_para stEptzPara;
    MI_LDC_IMPL_ViewInfo_t stLdcViewInfo[MI_LDC_MAX_VIEW_NUM];
};

typedef struct MI_LDC_IMPL_ViewRes_s MI_LDC_IMPL_ViewRes_t;

struct MI_LDC_IMPL_TaskInfo_s
{
    MI_U32 u32TaskIsrCnt;
};

typedef struct MI_LDC_IMPL_TaskInfo_s MI_LDC_IMPL_TaskInfo_t;

struct MI_LDC_IMPL_Blending_s
{
    MVE_HANDLE hMve;
    MVE_SRC_IMAGE_S alpha0;
};

typedef struct MI_LDC_IMPL_Blending_s MI_LDC_IMPL_Blending_t;

struct MI_LDC_IMPL_TimeTrace_s
{
    MI_U64 u64TraceStart;
    MI_U64 u64TraceEnd;
};

typedef struct MI_LDC_IMPL_TimeTrace_s MI_LDC_IMPL_TimeTrace_t;

typedef enum
{
    E_MI_LDC_BIN_DEBUG_DISABLE = 0,
    E_MI_LDC_BIN_DEBUG_PASS = 1,
    E_MI_LDC_BIN_DEBUG_SKIP = 2,
} MI_LDC_BinDebugMode_e;

typedef struct
{
    MI_U32 s32DumpOutStrmCnt;
    MI_S8 s8DumpOutStrmPath[128];
    MI_BOOL bUseHardEIS;
    MI_S32 s32LoopBufCnt;
    MI_S32 s32LoopCurCnt;
    MI_PHY phyAddr[3];
    void *pVirAddr[3];
    MI_U32 u32BufSize;
    MI_SYS_BufInfo_t *pstInBufInfo;
    mi_sys_ChnInputTaskInfo_t *pstInputTask;
    CamOsAtomic_t stAtomicLockCnt;
    MI_S32 s32WLockCnt;
    MI_S32 s32VLockCnt;
    MI_U32 u32TraceLevel;
    MI_LDC_BinDebugMode_e eBinDebugMode;
    MI_U32 au32BinDebugMask[(MI_LDC_MAX_VIEW_NUM * MI_LDC_MAX_BLK_NUM + 31) / 32];
    MI_LDC_IMPL_TimeTrace_t stEptzInit;
    MI_LDC_IMPL_TimeTrace_t stOneBincalcSize;
    MI_LDC_IMPL_TimeTrace_t stOneBinGenTime;
    MI_LDC_IMPL_TimeTrace_t stBinGenTotalTime;
    MI_LDC_IMPL_TimeTrace_t stLdcDoneTime;
    MI_LDC_IMPL_TimeTrace_t stFrameDoneTime;
    MI_LDC_IMPL_TimeTrace_t stBlendingTime;
    MI_U64 u64TrigToDoneTime[MI_LDC_MAX_VIEW_NUM][MI_LDC_MAX_BLK_NUM];
    MI_U64 u64ViewTime[MI_LDC_MAX_VIEW_NUM];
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
    E_EPTZ_CONFIG_UNKNOWN = 5,
} MI_LDC_EptzCfgType_e;

struct MI_LDC_IMPL_ViewConfig_s
{
    MI_LDC_EptzCfgType_e eCfgType;
    mi_eptz_chnattr_t *pstEptzChnAttr;
    mi_eptz_para *pstEptzPara;
    MI_LDC_IMPL_MmaBuf_t stLibWorkBuf;
    EPTZ_DEV_HANDLE hEptz;
    CJSON_HANDLE hcjson;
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
    void *hDis;
    CamOsTsem_t stViewResMutex;
    MI_LDC_ChnAttr_t stChnAttr;
    MI_LDC_IMPL_ViewRes_t stLdcViewRes[2];
    MI_LDC_IMPL_ViewConfig_t stViewConfig;
    MI_LDC_IMPL_Blending_t stLdcBlendingInfo;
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
    CamOsTcond_t stCompletion;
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
    MI_S32 as32Projection3x3Matrix[MI_LDC_MAX_VIEW_NUM][LDC_MAXTRIX_NUM];
    MI_U64 u64Pts;
};

typedef struct MI_LDC_IMPL_AlgoParam_s MI_LDC_IMPL_AlgoParam_t;

#define MI_LDC_STITCH_INFO_MODE 0x200
#define MI_LDC_STITCH_MASK_WIDTH 32
#define MI_LDC_STITCH_MASK_HEIGHT 42

struct MI_LDC_IMPL_StitchLayout_s
{
    MI_S32 reserved;
    MI_S32 view_total;
    struct
    {
        MI_S32 x;
        MI_S32 y;
        MI_S32 width;
        MI_S32 height;
    } stView[34];
    MI_S32 total_width;
    MI_S32 total_height;
    MI_S32 reserved1[14];
    MI_U8 au8MaskTbl[MI_LDC_STITCH_MASK_WIDTH * MI_LDC_STITCH_MASK_HEIGHT];
};

typedef struct MI_LDC_IMPL_StitchLayout_s MI_LDC_IMPL_StitchLayout_t;

struct MI_LDC_IMPL_StitchInfo_s
{
    MI_S16 s16Mode;
    MI_U8 au8Reserved[0x5e];
    MI_LDC_IMPL_StitchLayout_t stLayout;
};

typedef struct MI_LDC_IMPL_StitchInfo_s MI_LDC_IMPL_StitchInfo_t;

struct MI_LDC_IMPL_IspAeInfo_s
{
    MI_U32 u32Reserved0[6];
    MI_U32 u32Shutter;
    MI_U32 u32Reserved1[7];
    MI_U8 u8Reserved2;
    MI_U32 u32Fps;
    MI_U32 u32Reserved3;
} __attribute__((packed));

typedef struct MI_LDC_IMPL_IspAeInfo_s MI_LDC_IMPL_IspAeInfo_t;

struct MI_LDC_IMPL_IsrCallBk_s
{
    void (*pfnCallBk)(MI_BOOL);
    MI_U32 u32Param;
};

typedef struct MI_LDC_IMPL_IsrCallBk_s MI_LDC_IMPL_IsrCallBk_t;

struct MI_LDC_IMPL_BlkTask_s
{
    MI_LDC_BIN_Config_t *pstBin;
    MI_LDC_BIN_Header_t *pstBinHead;
    MI_LDC_BIN_BlkConfig_t *pstBlkCfg;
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
