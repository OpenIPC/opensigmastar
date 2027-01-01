#ifndef _MI_VDEC_RES_H_
#define _MI_VDEC_RES_H_

#include "cam_os_util_list.h"
#include "mi_sys_internal.h"
#include "mi_vdec_datatype.h"
#include "mi_vdec_internal.h"
#include "mi_divp_datatype_internal.h"
#include "vpuapi.h"

typedef enum
{
    VLC_BUFFER_STATE_FREE = 0,
    VLC_BUFFER_STATE_READY = 1,
    VLC_BUFFER_STATE_USING = 2,
} VLC_BUFFER_STATE;

#define VDEC_FW_TAG_SIZE    31

struct MI_VDEC_Firmware_s
{
    MI_U8 *pu8Addr;
    MI_U32 u32Size;
};

typedef struct MI_VDEC_Firmware_s MI_VDEC_Firmware_t;

typedef enum
{
    DEC_STATE_NONE = 0,
    DEC_STATE_OPEN_DECODER = 1,
    DEC_STATE_INIT_SEQ = 2,
    DEC_STATE_WAIT_INIT_SEQ_DONE = 3,
    DEC_STATE_REGISTER_FB = 4,
    DEC_STATE_DECODING = 5,
    DEC_STATE_CLOSE = 6,
} DecoderState;

struct SequenceMemInfo
{
    Uint32 sequenceNo;
    vpu_buffer_t pFbMem[62];
    vpu_buffer_t vbFbcYTbl[62];
    vpu_buffer_t vbFbcCTbl[62];
};

typedef struct SequenceMemInfo SequenceMemInfo;

typedef enum
{
    E_MI_VDEC_NALLOST_STRATEGY_CONCEAL = 0,
    E_MI_VDEC_NALLOST_STRATEGY_LOST = 1,
    E_MI_VDEC_NALLOST_STRATEGY_MAX = 2,
} MI_VDEC_NalLostStrategy_e;

struct MI_VDEC_FlowChkPoint_s
{
    MI_U32 u32Line;
};

typedef struct MI_VDEC_FlowChkPoint_s MI_VDEC_FlowChkPoint_t;

struct MI_VDEC_FixedChkPoint_s
{
    MI_U32 u32Line;
    MI_U32 u32RunTime;
};

typedef struct MI_VDEC_FixedChkPoint_s MI_VDEC_FixedChkPoint_t;

struct MI_VDEC_DbgChkPoint_s
{
    MI_VDEC_FlowChkPoint_t stFlowPoint[4];
    MI_VDEC_FixedChkPoint_t stFixedPoint[4];
};

typedef struct MI_VDEC_DbgChkPoint_s MI_VDEC_DbgChkPoint_t;

struct MI_VDEC_DbgSemInfo_s
{
    MI_U64 u64SemaphoreTime;
    const MI_U8 *pu8semfunc;
    MI_U32 u32semLine;
};

typedef struct MI_VDEC_DbgSemInfo_s MI_VDEC_DbgSemInfo_t;

struct MI_VDEC_ChnDbgInfo_s
{
    MI_BOOL bEnVpuLog;
    MI_BOOL bDumpBS;
    MI_BOOL bDumpFB;
    MI_U32 u32FrmNum;
    MI_BOOL bDetile;
    MI_BOOL bDumpAll;
    MI_U8 au8DumpPath[128];
};

typedef struct MI_VDEC_ChnDbgInfo_s MI_VDEC_ChnDbgInfo_t;

struct MI_VDEC_Output_Info_s
{
    MI_U32 u32TotalDecFrmCnt;
    long unsigned int u32Timeout;
    MI_U16 u16DecCnt;
    MI_U16 u16FrmRate;
    MI_S32 decPicWidth;
    MI_S32 decPicHeight;
    MI_S32 dispPicWidth;
    MI_S32 dispPicHeight;
    MI_U16 u16OutWidth;
    MI_U16 u16OutHeight;
    MI_U32 u32OutStride;
    MI_SYS_PixelFormat_e ePixelFormat;
    Uint32 frameCycle;
    Uint32 decHostCmdTick;
    Uint32 decSeekStartTick;
    Uint32 decSeekEndTick;
    Uint32 decParseStartTick;
    Uint32 decParseEndTick;
    Uint32 decDecodeStartTick;
    Uint32 decDecodeEndTick;
};

typedef struct MI_VDEC_Output_Info_s MI_VDEC_Output_Info_t;

struct MI_VDEC_Input_Info_s
{
    MI_U32 u32SendCnt;
    MI_U64 u64SendStrmSize;
    MI_U32 u32LeftStrmBytes;
    long unsigned int u32InputTimeout;
    MI_U16 u16InputSendCnt;
    MI_U16 u16InputFrmRate;
};

typedef struct MI_VDEC_Input_Info_s MI_VDEC_Input_Info_t;

struct MI_VDEC_ChnProcInfo_s
{
    MI_VDEC_Input_Info_t stInputInfo;
    MI_VDEC_Output_Info_t stOutputInfo;
    MI_U32 au32TotalCnt[9];
    MI_S32 as32StateMachineTime[5];
};

typedef struct MI_VDEC_ChnProcInfo_s MI_VDEC_ChnProcInfo_t;

typedef enum
{
    MI_VDEC_PRINT_OUTPUT_MODE_KMSG = 0,
    MI_VDEC_PRINT_OUTPUT_MODE_SERIAL = 1,
    MI_VDEC_PRINT_OUTPUT_MODE_MAX = 2,
} MI_VDEC_PrintOutputMode_e;

typedef enum
{
    MI_VDEC_PRINT_LEVEL_ERR = 0,
    MI_VDEC_PRINT_LEVEL_WRN = 1,
    MI_VDEC_PRINT_LEVEL_INFO = 2,
    MI_VDEC_PRINT_LEVEL_MAX = 3,
} MI_VDEC_PrintLevel_e;

struct MI_VDEC_PrintDbgSetting_s
{
    MI_VDEC_PrintOutputMode_e eMode;
    MI_VDEC_PrintLevel_e eLevel;
};

typedef struct MI_VDEC_PrintDbgSetting_s MI_VDEC_PrintDbgSetting_t;

struct MI_VDEC_DbgInfo_s
{
    MI_BOOL bEnCheckPoint;
    MI_BOOL bDropOutBuf;
    MI_BOOL bEnableAnalyzePerformance;
    MI_VDEC_PrintDbgSetting_t stPrintDbgSetting;
    MI_VDEC_DbgChkPoint_t stDbgChkPoint;
    MI_VDEC_DbgSemInfo_t stDbgSemInfo[32];
    MI_VDEC_ChnDbgInfo_t stChnDbgInfo[32];
    MI_VDEC_ChnProcInfo_t stChnProcInfo[32];
};

typedef struct MI_VDEC_DbgInfo_s MI_VDEC_DbgInfo_t;

struct MI_VDEC_ChnStatus_s
{
    MI_U32 u32LeftStreamBytes;
    MI_U32 u32LeftStreamFrames;
    MI_U32 u32LeftPics;
    MI_U32 u32RecvStreamFrames;
    MI_U32 u32DecodeStreamFrames;
    MI_BOOL bChnStart;
    MI_VDEC_ErrCode_e eErrCode;
    MI_U32 u32DropDecodeFrames;
};

typedef struct MI_VDEC_ChnStatus_s MI_VDEC_ChnStatus_t;

struct MI_VDEC_VlcBuffer_s
{
    vpu_buffer_t vb;
    VLC_BUFFER_STATE state;
};

typedef struct MI_VDEC_VlcBuffer_s MI_VDEC_VlcBuffer_t;

struct MI_VDEC_MemBufInfo_s
{
    MI_PHY phyAddr;
    void *pVirAddr;
    MI_U32 u32BufSize;
    MI_U8 u8Miu;
};

typedef struct MI_VDEC_MemBufInfo_s MI_VDEC_MemBufInfo_t;

struct MI_VDEC_PtsInfo_s
{
    MI_U64 u64Pts;
    PhysicalAddress phyStartAddr;
    PhysicalAddress phyEndAddr;
};

typedef struct MI_VDEC_PtsInfo_s MI_VDEC_PtsInfo_t;

struct MI_VDEC_PtsInfoNode_s
{
    struct CamOsListHead_t stPtsList;
    MI_VDEC_PtsInfo_t stPtsInfo;
};

typedef struct MI_VDEC_PtsInfoNode_s MI_VDEC_PtsInfoNode_t;

struct VPU_ChnInfo_s
{
    DecHandle stHandle;
    DecParam decParam;
    DecInitialInfo initialInfo;
    DecoderState eDecState;
    MI_BOOL bWtlEnable;
    MI_BOOL bCustomDisableFlag;
    MI_BOOL bDynamicFbAlloc;
    MI_VDEC_MemBufInfo_t stWorkBuf;
    MI_VDEC_MemBufInfo_t stEsRingMemInfo;
    PhysicalAddress beg_wrPtr;
    PhysicalAddress end_wrPtr;
    PhysicalAddress hw_rdPtr;
    PhysicalAddress hw_wrPtr;
    MI_BOOL bEndBufAvailable;
    MI_BOOL bRetryCopyData;
    PhysicalAddress Old_rdPtr;
    InplaceBufMode eInPlaceBufMode;
    MI_S32 maxVerticalMV;
    MI_BOOL cbcrInterleave;
    MI_BOOL nv21;
    CodStd bitFormat;
    FrameBufferFormat wtlFormat;
    MI_U32 linearNum;
    MI_U32 compressedNum;
    MI_U32 u32framebufStride;
    MI_BOOL fbAllocated;
    FrameBuffer stFrame[62];
    vpu_buffer_t stFbMem[62];
    MI_BOOL doFlush;
    MI_VDEC_VlcBuffer_t *pstVlcBuf;
};

typedef struct VPU_ChnInfo_s VPU_ChnInfo_t;

struct MI_VDEC_OutPortMode_s
{
    MI_BOOL bScaleEnable;
    MI_U16 u16Width;
    MI_U16 u16Height;
};

typedef struct MI_VDEC_OutPortMode_s MI_VDEC_OutPortMode_t;

struct MI_VDEC_NalLostStrategy_s
{
    MI_BOOL bLostErrMBs;
    MI_BOOL bLostUntilNextIdr;
    MI_BOOL bLostErrFrm;
    MI_VDEC_NalLostStrategy_e eNalLostStrategy;
};

typedef struct MI_VDEC_NalLostStrategy_s MI_VDEC_NalLostStrategy_t;

struct MI_VDEC_ErrInfo_s
{
    MI_U32 u32Cnt;
    MI_S32 u32ErrReason;
    long unsigned int lastJiffies;
};

typedef struct MI_VDEC_ErrInfo_s MI_VDEC_ErrInfo_t;

struct MI_VDEC_PortRes_s
{
    MI_BOOL bBind;
    MI_U16 u16OutputPortBufInUsrFIFONum;
    MI_S32 s32BindCnt;
};

typedef struct MI_VDEC_PortRes_s MI_VDEC_PortRes_t;

struct MI_VDEC_SclInfo_s
{
    enum
    {
        TASK_NONE = 0,
        TASK_WORKING = 1,
        TASK_SUCCESS = 2,
        TASK_FAILED = 3,
    } eSCLTaskStatus;
    DIVP_Scaling_Task_t stDVIPScalingTask;
    MI_BOOL bScalingTaskPending;
};

typedef struct MI_VDEC_SclInfo_s MI_VDEC_SclInfo_t;

struct MI_VDEC_OutputInfo_s
{
    MI_U64 u64Pts;
    DecOutputInfo decOutputInfo;
};

typedef struct MI_VDEC_OutputInfo_s MI_VDEC_OutputInfo_t;

struct MI_VDEC_ChnRes_s
{
    MI_BOOL bCreate;
    MI_BOOL bStart;
    MI_BOOL bEnableSys;
    MI_BOOL bInternalForceClose;
    MI_BOOL bSeqChange;
    MI_BOOL bWaitFb;
    MI_BOOL bTaskLost;
    MI_BOOL bHeaderTimeout;
    unsigned long seqChangeJiffies;
    MI_VDEC_PortRes_t astPortRes[2];
    MI_U32 u32ChnId;
    MI_U32 u32InstanceId;
    struct MI_VDEC_DevRes_s *pstDevRes;
    CamOsTsem_t semLock;
    MI_VDEC_ChnAttr_t stChnAttr;
    MI_VDEC_ErrHandlePolicy_t stErrHandlePolicy;
    MI_VDEC_ChnStatus_t stChnStatus;
    MI_VDEC_ChnParam_t stChnParam;
    MI_VDEC_NalLostStrategy_t stNalLostStrategy;
    MI_VDEC_DisplayMode_e eDisplayMode;
    MI_U32 u32InDropCnt;
    MI_U32 u32OutDropCnt;
    MI_U64 u64StartTimeout;
    long unsigned int lastCheckJiffies;
    MI_VDEC_ErrInfo_t astPreErrInfo[32];
    VPU_ChnInfo_t stVpuChnInfo;
    MI_VDEC_OutPortMode_t stOutputPortMode;
    MI_S32 s32EnqueuedDecodeOutBufCnt;
    MI_VDEC_SclInfo_t stSclInfo;
    MI_U64 u64OldPts;
    struct CamOsListHead_t stPtsList;
    MI_U32 u32DisplayedBufCnt;
    MI_VDEC_OutputInfo_t stOutputInfo[32];
    CamOsAtomic_t u32FastChnId;
    long unsigned int lastInitSeqJiffies;
};

typedef struct MI_VDEC_ChnRes_s MI_VDEC_ChnRes_t;

struct MI_VDEC_DevPassRes_s
{
    MI_U8 u8PassId;
    mi_sys_DevPassOpsInfo_t stDevPassOpsInfo;
    struct MI_VDEC_DevRes_s *pstDevRes;
};

typedef struct MI_VDEC_DevPassRes_s MI_VDEC_DevPassRes_t;

struct MI_VDEC_DevRes_s
{
    MI_BOOL bInit;
    MI_U8 u8DevId;
    MI_SYS_DRV_HANDLE hMiDev;
    MI_U32 u32MaxChnNum;
    MI_VDEC_DevPassRes_t stDevPassRes;
    MI_VDEC_ChnRes_t *pastChnRes[32];
    struct MI_VDEC_ModRes_s *pstModRes;
    MI_U32 product_code;
    MI_U16 u16CreateChnNum;
    MI_VDEC_MemBufInfo_t stCodeBuf;
    MI_VDEC_MemBufInfo_t stTempBuf;
    MI_VDEC_MemBufInfo_t stTaskBuf[1];
    MI_VDEC_VlcBuffer_t stVlcBuf[1];
    MI_BOOL bInitDev;
    MI_BOOL bDisableLowLatency;
    MI_BOOL bInitVpu;
    MI_VDEC_Firmware_t stFirmwareInfo;
    MI_BOOL bEnableTilemode;
    MI_BOOL bEnableRotate;
    MI_VDEC_TileMode_Status_e eTileModeStatus;
    MI_VDEC_OutbufLayoutMode_e eBufTileMode;
    MI_S32 s_vpu_irq;
    MI_U32 empty_inst;
    MI_U32 vlc_inst;
    MI_U32 done_inst;
    MI_U32 other_inst;
    MI_S32 s32TotalEnqueuedDecodeOutBufCnt;
    Uint32 cyclePerTick;
    MI_U8 au8Inst2ChnMapping[32];
    MI_U8 u8DecodeTimeoutCnt;
    MI_U32 u32DecodeTimeoutChnBitmap;
    MI_U64 u64Uuid;
    MI_U32 u32fwVersion;
    MI_U8 au8FwTag[VDEC_FW_TAG_SIZE + 1];
    MI_BOOL bUpdateLinearInfo;
    MI_BOOL bRestart;
    MI_U32 u32RestartCnt;
    unsigned long restartFailJiffies;
};

typedef struct MI_VDEC_DevRes_s MI_VDEC_DevRes_t;

struct MI_VDEC_ModRes_s
{
    MI_BOOL bInit;
    MI_VDEC_ChnRes_t astChnRes[32];
    MI_VDEC_DevRes_t astDevRes[1];
};

typedef struct MI_VDEC_ModRes_s MI_VDEC_ModRes_t;

typedef enum
{
    E_MI_VDEC_FRAME_TILE_MODE_NONE = 0,
    E_MI_VDEC_FRAME_TILE_MODE_16x16 = 1,
    E_MI_VDEC_FRAME_TILE_MODE_16x32 = 2,
    E_MI_VDEC_FRAME_TILE_MODE_32x16 = 3,
    E_MI_VDEC_FRAME_TILE_MODE_32x32 = 4,
    E_MI_VDEC_FRAME_TILE_MODE_128x32 = 5,
    E_MI_VDEC_FRAME_TILE_MODE_MAX = 6,
} MI_VDEC_FrameTileMode_e;

#endif
