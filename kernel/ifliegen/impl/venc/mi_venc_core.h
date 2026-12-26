#ifndef _MI_VENC_CORE_H_
#define _MI_VENC_CORE_H_

typedef struct HAL_JPE_DEFS_EncParams_s HAL_JPE_DEFS_EncParams_t;
typedef struct HAL_JPE_DEFS_RcParams_s HAL_JPE_DEFS_RcParams_t;
typedef struct HAL_VENC_COMMON_IntraRefresh_s HAL_VENC_COMMON_IntraRefresh_t;
typedef struct HAL_VENC_COMMON_RcParam_s HAL_VENC_COMMON_RcParam_t;
typedef struct MHAL_CMDQ_CmdqInterface_s MHAL_CMDQ_CmdqInterface_t;
typedef struct MI_SYS_BufInfo_s MI_SYS_BufInfo_t;
typedef struct MI_SYS_FrameIspInfo_s MI_SYS_FrameIspInfo_t;
typedef struct MI_SYS_WindowRect_s MI_SYS_WindowRect_t;
typedef struct MI_VENC_AdvCustRcAttr_s MI_VENC_AdvCustRcAttr_t;
typedef struct MI_VENC_CORE_BufFullRecord_s MI_VENC_CORE_BufFullRecord_t;
typedef struct MI_VENC_CORE_ChnRes_s MI_VENC_CORE_ChnRes_t;
typedef struct MI_VENC_CORE_CommonBufInfo_s MI_VENC_CORE_CommonBufInfo_t;
typedef struct MI_VENC_CORE_CustomerMapInfo_s MI_VENC_CORE_CustomerMapInfo_t;
typedef struct MI_VENC_CORE_DevPassRes_s MI_VENC_CORE_DevPassRes_t;
typedef struct MI_VENC_CORE_DevRes_s MI_VENC_CORE_DevRes_t;
typedef struct MI_VENC_CORE_DevSramCfg_s MI_VENC_CORE_DevSramCfg_t;
typedef struct MI_VENC_CORE_FrcStat_s MI_VENC_CORE_FrcStat_t;
typedef struct MI_VENC_CORE_JpeRoiAres_s MI_VENC_CORE_JpeRoiAres_t;
typedef struct MI_VENC_CORE_MapInfo_s MI_VENC_CORE_MapInfo_t;
typedef struct MI_VENC_CORE_ModRes_s MI_VENC_CORE_ModRes_t;
typedef struct MI_VENC_CORE_RgnCmdq_s MI_VENC_CORE_RgnCmdq_t;
typedef struct MI_VENC_CORE_RoiAres_s MI_VENC_CORE_RoiAres_t;
typedef struct MI_VENC_CORE_TaskInfo_s MI_VENC_CORE_TaskInfo_t;
typedef struct MI_VENC_CORE_UtilStat_s MI_VENC_CORE_UtilStat_t;
typedef struct MI_VENC_CORE_VencRoiAres_s MI_VENC_CORE_VencRoiAres_t;
typedef struct MI_VENC_ChnAttr_s MI_VENC_ChnAttr_t;
typedef struct MI_VENC_CropCfg_s MI_VENC_CropCfg_t;
typedef struct MI_VENC_DRVCFG_HalDevCb_s MI_VENC_DRVCFG_HalDevCb_t;
typedef struct MI_VENC_DeBreathCfg_s MI_VENC_DeBreathCfg_t;
typedef struct MI_VENC_FrameMapAttr_s MI_VENC_FrameMapAttr_t;
typedef struct MI_VENC_IMPL_Buffer_s MI_VENC_IMPL_Buffer_t;
typedef struct MI_VENC_IMPL_CustMap_s MI_VENC_IMPL_CustMap_t;
typedef struct MI_VENC_IMPL_DecSwSpec_s MI_VENC_IMPL_DEV_SW_SPEC_t;
typedef struct MI_VENC_IMPL_ExtraCapability_s MI_VENC_IMPL_EXTRA_CAPABILITY_t;
typedef struct MI_VENC_IMPL_EncResult_s MI_VENC_IMPL_EncResult_t;
typedef struct MI_VENC_IMPL_InOutBuf_s MI_VENC_IMPL_InOutBuf_t;
typedef struct MI_VENC_IMPL_InternalBuf_s MI_VENC_IMPL_InternalBuf_t;
typedef struct MI_VENC_IMPL_MapInfoBuf_s MI_VENC_IMPL_MapInfoBuf_t;
typedef struct MI_VENC_IMPL_ParamSplit_s MI_VENC_IMPL_ParamSplit_t;
typedef struct MI_VENC_IMPL_ResolutionAlign_s MI_VENC_IMPL_ResolutionAlign_t;
typedef struct MI_VENC_IMPL_ResolutionSpec_s MI_VENC_IMPL_ResolutionSpec_t;
typedef struct MI_VENC_IMPL_Status_s MI_VENC_IMPL_Status_t;
typedef struct MI_VENC_IMPL_UserData_s MI_VENC_IMPL_UserData_t;
typedef struct MI_VENC_JpegRoiCfg_s MI_VENC_JpegRoiCfg_t;
typedef struct MI_VENC_OutPortParam_s MI_VENC_OutPortParam_t;
typedef struct MI_VENC_ParamFrameLost_s MI_VENC_ParamFrameLost_t;
typedef struct MI_VENC_ParamH264Dblk_s MI_VENC_ParamH264Dblk_t;
typedef struct MI_VENC_ParamH264Trans_s MI_VENC_ParamH264Trans_t;
typedef struct MI_VENC_ParamH264Vui_s MI_VENC_ParamH264Vui_t;
typedef struct MI_VENC_ParamH265Dblk_s MI_VENC_ParamH265Dblk_t;
typedef struct MI_VENC_ParamH265Trans_s MI_VENC_ParamH265Trans_t;
typedef struct MI_VENC_ParamH265Vui_s MI_VENC_ParamH265Vui_t;
typedef struct MI_VENC_ParamRef_s MI_VENC_ParamRef_t;
typedef struct MI_VENC_RoiBgFrameRate_s MI_VENC_RoiBgFrameRate_t;
typedef struct MI_VENC_RoiCfg_s MI_VENC_RoiCfg_t;
typedef struct MI_VENC_SmartVideoCoding_s MI_VENC_SmartVideoCoding_t;
typedef struct MI_VENC_SuperFrameCfg_s MI_VENC_SuperFrameCfg_t;
typedef struct MI_VENC_UTIL_Info_s MI_VENC_UTIL_Info_t;
typedef struct MI_VENC_UserRcChnAttr_s MI_VENC_UserRcChnAttr_t;
typedef struct MI_VENC_UserRcEncParam_s MI_VENC_UserRcEncParam_t;
typedef struct mi_sys_BindChnPort_s mi_sys_BindChnPort_t;
typedef struct mi_sys_ChnInputTaskInfo_s mi_sys_ChnInputTaskInfo_t;
typedef struct mi_sys_DevPassOpsInfo_s mi_sys_DevPassOpsInfo_t;
typedef struct mi_sys_FrameRate_s mi_sys_FrameRate_t;
typedef struct mi_sys_PollFile_s mi_sys_PollFile_t;
typedef struct mi_sys_RingPoolRecord_s mi_sys_RingPoolRecord_t;
struct CamOsListHead_t;

#include "cam_os_wrapper.h"
#include "hal_jpe_defs.h"
#include "hal_venc_common.h"
#include "mhal_common.h"
#include "mhve_def.h"
#include "mi_common_datatype.h"
#include "mi_sys_datatype.h"
#include "mi_sys_internal.h"
#include "mi_sys_internal_rel.h"
#include "mi_venc_datatype.h"
#include "mi_venc_impl.h"
#include "mi_venc_internal.h"
#include "mi_venc_util.h"

typedef enum
{
    E_MI_VENC_BUFSTATE_IDLE = 0,
    E_MI_VENC_BUFSTATE_ENCODE = 1,
    E_MI_VENC_BUFSTATE_DONE = 2,
    E_MI_VENC_BUFSTATE_DROP = 3,
    E_MI_VENC_BUFSTATE_BUF_OVERRIDE = 4,
    E_MI_VENC_BUFSTATE_RECOVER = 5,
    E_MI_VENC_BUFSTATE_BUF_FULL = 6,
    E_MI_VENC_BUFSTATE_BSP_OVERFLOW = 7,
    E_MI_VENC_BUFSTATE_MAX = 8,
} MI_VENC_IMPL_BufferState_e;

struct MI_VENC_CORE_TaskInfo_s
{
    struct CamOsListHead_t list_entry_task_info;
    struct CamOsListHead_t list_entry_task_info_of_device;
    MI_BOOL bUsed;
    MI_BOOL bFlushCmd;
    MI_U8 u8EntryIdx;
    MI_S8 s8CurMapInfoBufIdx;
    MI_VENC_IMPL_BufferState_e eBufState;
    mi_sys_RingPoolRecord_t stNextFreeSpace;
    MI_SYS_RINGPOOL_HANDLE handle;
    MI_VENC_IMPL_Buffer_t stOutputEsRringBuf;
    MI_U32 u32HasEncodeSize;
    void *pstChnRes;
    MI_U64 phyInputYUVBuf1;
    MI_U32 u32InputYUVSize;
    CamOsTimespec_t stEnqueTime;
    MI_U64 u64Pts;
    MI_VENC_IMPL_CustMap_t *pstLastCustMapHwUse;
    MI_BOOL bOutputEs;
    MI_BOOL bOutputYuv;
    MI_U32 u32InoutPortGlobalSeqNum;
    MI_U32 u32OutputYuvSequenceNumber;
    mi_sys_ChnInputTaskInfo_t *pstInputTask;
    MI_VENC_IMPL_Buffer_t *pstRgnRegInitBuf;
};

typedef struct MI_VENC_CORE_TaskInfo_s MI_VENC_CORE_TaskInfo_t;

struct MI_VENC_CORE_BufFullRecord_s
{
    struct CamOsListHead_t list_entry_record_buf_full;
    char *VA_In_Kernel;
    MI_U32 u32Length;
};

typedef struct MI_VENC_CORE_BufFullRecord_s MI_VENC_CORE_BufFullRecord_t;

struct MI_VENC_CORE_FrcStat_s
{
    mi_sys_FrameRate_t stFrmRate;
};

typedef struct MI_VENC_CORE_FrcStat_s MI_VENC_CORE_FrcStat_t;

struct MI_VENC_CORE_DevSramCfg_s
{
    MI_BOOL bNeedSramInModule;
    MI_U64 u64phyAddress;
    MI_U32 u32SramSize;
};

typedef struct MI_VENC_CORE_DevSramCfg_s MI_VENC_CORE_DevSramCfg_t;

struct MI_VENC_CORE_CommonBufInfo_s
{
    MI_SYS_BufDataType_e eBufType;
    MI_BOOL bDrop;
    MI_U64 u64Pts;
    MI_U32 u32SequenceNumber;
    MI_SYS_PixelFormat_e ePixelFormat;
    MI_SYS_CompressMode_e eCompressMode;
    MI_SYS_FrameData_PhySignalType ePhylayoutType;
    MI_U16 u16Width;
    MI_U16 u16Height;
    void *pVirAddr[3];
    MI_PHY phyAddr[3];
    MI_U32 u32Stride[3];
    MI_U32 u32YBufSize;
    MI_U32 u32BufSize;
    MI_U16 u16RingBufRealTotalHeight;
    MI_U16 u16RingHeapTotalLines;
    MI_PHY phyFbcTableAddr[2];
    MI_U32 u32FbcTableSize[2];
    MI_U32 u32IspIsoLevel;
    MI_SYS_FrameIspInfo_t stFrameIspInfo;
    MI_SYS_WindowRect_t stContentCropWindow;
    MI_U16 u16FrameIdx;
    MI_U32 u32GlobalSequenceNum;
};

typedef struct MI_VENC_CORE_CommonBufInfo_s MI_VENC_CORE_CommonBufInfo_t;

struct MI_VENC_CORE_UtilStat_s
{
    MI_U32 u32Kbps;
    MI_U16 u16Fps;
    MI_U16 u16FpsFrac;
};

typedef struct MI_VENC_CORE_UtilStat_s MI_VENC_CORE_UtilStat_t;

struct MI_VENC_CORE_VencRoiAres_s
{
    MI_U8 u8QpMapEn;
    MI_U8 u8ModeMapEn;
    MI_U8 u8AbsRoi;
    MI_U8 u8BgSkip;
    MI_U32 u32RoiEnBitFlag;
    MI_VENC_RoiBgFrameRate_t stRoiBgFrmRate;
    MI_U8 u8SmartVcEn;
    MI_U8 u8CustomerQpMapEn;
    MI_U8 u8CustomerModeMapEn;
    union
    {
        MI_VENC_AdvCustRcAttr_t stAdvCustRcAttr;
        MI_VENC_RoiCfg_t astRoiCfg[16];
        MI_VENC_SmartVideoCoding_t stSmartVC[3];
    };
};

typedef struct MI_VENC_CORE_VencRoiAres_s MI_VENC_CORE_VencRoiAres_t;

struct MI_VENC_CORE_JpeRoiAres_s
{
    MI_VENC_JpegRoiCfg_t astRoiCfg[16];
    MI_U32 u32RoiIndexNumberTobeSetFlag;
    MI_U32 u32RoiIndexNumberEnableFlag;
};

typedef struct MI_VENC_CORE_JpeRoiAres_s MI_VENC_CORE_JpeRoiAres_t;

struct MI_VENC_CORE_RoiAres_s
{
    union
    {
        MI_VENC_CORE_VencRoiAres_t stVencRoiAres;
        MI_VENC_CORE_JpeRoiAres_t stJpeRoiAres;
    };
};

typedef struct MI_VENC_CORE_RoiAres_s MI_VENC_CORE_RoiAres_t;

struct MI_VENC_CORE_MapInfo_s
{
    MI_U8 bEnableBitMap;
    MI_S8 s8LastEnqedBufIdx;
    MI_S8 s8LockBufIdxByUsr;
    MI_S8 s8BufIdxForUsr;
    MI_S32 s32LockBufProccessPid;
    MI_PHY PhyAddrBase;
    MI_U32 u32PhyAddrSize;
    MI_VENC_IMPL_MapInfoBuf_t stBufArr[4];
    MI_VENC_FrameMapAttr_t stMapInfoAttr;
};

typedef struct MI_VENC_CORE_MapInfo_s MI_VENC_CORE_MapInfo_t;

struct MI_VENC_CORE_ChnRes_s
{
    MI_BOOL bCreate;
    MI_BOOL bStart;
    MI_BOOL bStreamOn;
    MI_BOOL bRingPoolLocked;
    MI_U8 u8PidGetStreamCnt;
    MI_U8 u8ChnInitCnt;
    MI_U8 u8LastFrameHskMode;
    MI_S32 s32Pid[3];
    MI_U32 u32ChnId;
    CamOsMutex_t stMutexLock;
    struct MI_VENC_CORE_DevRes_s *pstDevRes;
    MI_SYS_RINGPOOL_HANDLE hRingPoolHandle;
    MI_SYS_RINGPOOL_HANDLE htmpRingPoolHandle;
    MI_BOOL b2PoolExistandSwitchedto2nd;
    MI_BOOL bPreLoadPoolIdle;
    MI_U32 u32NextPoolMaxStrmCnt;
    MI_U32 u32MaxStrmCnt;
    MI_U32 u32MaxStrmCntPreload;
    CamOsAtomic_t StreamRefCnt;
    MI_BOOL bRequestIdr;
    MI_BOOL bRequestIdrInstant;
    MI_VENC_IMPL_UserData_t stUserData;
    MI_VENC_IMPL_UserData_t stVatUserData;
    MI_U8 u8AlignBufW;
    MI_U8 u8AlignBufH;
    MI_U64 u64BuffAlign;
    MI_SYS_PixelFormat_e eInputFormat;
    MI_VENC_IMPL_Dev_e eDevType;
    MI_U8 u8ParamKeepCnt;
    MI_U32 u32SetParam;
    MI_VENC_ChnAttr_t stChnAttr;
    HAL_JPE_DEFS_EncParams_t stJpeUserParams;
    HAL_VENC_COMMON_RcParam_t stVencRcParam;
    MI_VENC_ParamRef_t stRefParam;
    MI_VENC_DeBreathCfg_t stVencDeflicker;
    union
    {
        MI_VENC_ParamH264Trans_t stH264Trans;
        MI_VENC_ParamH265Trans_t stH265Trans;
    };
    union
    {
        MI_VENC_ParamH264Dblk_t stH264Dblk;
        MI_VENC_ParamH265Dblk_t stH265Dblk;
    };
    MI_U32 u32BufSize;
    MI_U32 u32LeftStreamBytes;
    MI_U32 u32PrevSize;
    MI_BOOL bAllocBuffer;
    MHAL_VENC_INST_HANDLE hInst;
    union
    {
        MI_VENC_ParamH264Vui_t stH264Vui;
        MI_VENC_ParamH265Vui_t stH265Vui;
    };
    MI_VENC_CropCfg_t stCrop;
    MI_VENC_SuperFrameCfg_t stSuperFrame;
    MI_VENC_ParamFrameLost_t stFrameLost;
    MI_BOOL bForceSkip;
    MI_VENC_UserRcChnAttr_t stUserChnAttr;
    MI_VENC_UserRcEncParam_t stUserEncParam;
    MI_U32 u32UbrFlag;
    struct
    {
        MI_U32 u32PFrmThr;
        MI_U32 u32GopFrmCnt;
        MI_U32 u32GopPBytes;
        MI_U32 u32LastGopPBytes;
        MI_U8 u8AbortCnt;
        MI_U8 u8FrmLostWin;
        MI_U32 u32FrmBytes[32];
        MI_U32 u32WindowBytes;
        MI_U16 u16Idx;
        MI_S16 s16DropGap;
    } stFLCtx;
    struct
    {
        MI_BOOL bByFrame;
        MI_U32 u32Gop;
        MI_U32 u32TargetBitrate;
        MI_U32 u32SrcFrmRateNum;
        MI_U32 u32SrcFrmRateDen;
        MI_U32 *pu32W;
        MI_U32 *pu32H;
        MI_U32 *pu32MaxW;
        MI_U32 *pu32MaxH;
        MI_U32 u32EncW;
        MI_U32 u32EncH;
        MI_U32 u32YuvContentW;
        MI_U32 u32YuvContentH;
    } stCtx;
    struct
    {
        MI_BOOL bSetRes;
        MI_U32 u32SourceW;
        MI_U32 u32SourceH;
        MI_VENC_CropCfg_t stUserCrop;
        MI_VENC_IMPL_ParamSplit_t stUserSplit;
        HAL_VENC_COMMON_IntraRefresh_t stUserFrameIntraFresh;
        MI_VENC_CORE_RoiAres_t stUserRoi;
    } stUserDynamicParam;
    MI_VENC_RcPriority_e eRcPriority;
    MI_U64 u64SeqNum;
    MI_U32 u32InFrameCnt;
    MI_U32 u32InYuvCnt;
    MI_U32 u32InTotalCnt;
    MI_U32 u32InDropCnt;
    MI_U32 u32InBlockCnt;
    MI_U32 u32OutFrameCnt;
    MI_U32 u32OutYuvCnt;
    MI_U32 u32OutTotalCnt;
    MI_U32 u32OutDropCnt;
    MI_U32 u32ReEncCnt;
    MI_U32 u32ReceiveFrameCnt;
    MI_BOOL bUseReceiveFrameCnt;
    MI_U32 u32BindFrameCnt;
    MI_U32 u32BufFullIsrCnt;
    MI_U32 u32SliceDoneIsrCnt;
    MI_U32 u32ReEncIsrCnt;
    MI_U32 u32BspOverflowIsrCnt;
    MI_U8 u8LastQp;
    MI_VENC_CORE_UtilStat_t stStat1s;
    MI_VENC_CORE_UtilStat_t stStat10s;
    MI_VENC_CORE_UtilStat_t stStatGop;
    MI_VENC_UTIL_Info_t stFps1s;
    MI_VENC_UTIL_Info_t stFps10s;
    MI_VENC_UTIL_Info_t stFpsGop;
    MI_U32 u32UpdateAttrCnt;
    MI_U32 u32QueryCnt;
    MI_U32 u32GetStreamCnt;
    MI_U32 u32RlsStreamCnt;
    MI_U32 u32PollReadyCnt;
    MI_U32 u32PollFailCnt;
    MI_U32 u32InternalRlsCnt;
    MI_U32 u32RequestIDRInternalRlsCnt;
    mi_sys_TaskStatus_e eLastCheckInTaskStatus[2];
    MI_U32 u32LastCheckInTaskStatusSeqNumber[2];
    mi_sys_TaskStatus_e eLastDequeInTaskStatus[2];
    MI_U32 u32LastDequeInTaskStatusSeqNumber[2];
    mi_sys_PollFile_t *pstPollFile;
    MI_VENC_CORE_RoiAres_t stRoiAresCfg;
    MI_U8 u8BufReset;
    uint32 u32OriginBitRate;
    uint32 u32OriginLongTermMaxBitRate;
    uint32 u32OriginLongTermMinBitRate;
    MI_VENC_IMPL_CustMap_t stCustMap[4];
    MI_VENC_IMPL_CustMap_t *pstLastCustMapHwUse[2];
    MI_U32 u32PicNumIntra;
    MI_U32 u32PicNumMerge;
    MI_U32 u32PicNumSkip;
    MI_BOOL bBind;
    MI_SYS_BindType_e eBindType;
    MI_U8 u8BindChnCnt;
    MI_U8 u8MaxTaskCnt;
    CamOsAtomic_t stAtomTaskCnt;
    CamOsAtomic_t stAtomPreTaskCnt;
    MI_VENC_CORE_TaskInfo_t *pstTaskInfoPool;
    struct CamOsListHead_t list_head_task_info;
    MI_BOOL bSetSlice;
    MI_VENC_IMPL_ParamSplit_t stSplit;
    MI_U32 u32SliceRowCnt;
    MI_U32 u32MinAllocSize;
    MI_VENC_CORE_FrcStat_t stFrcStat;
    MHAL_CMDQ_CmdqInterface_t *pstRgnMemCmdq;
    MI_U8 u8SclChnId;
    struct MI_VENC_CORE_ChnRes_s *pstPrevChnRes;
    struct MI_VENC_CORE_ChnRes_s *pstNextChnRes;
    MI_VENC_IMPL_Buffer_t stRealtimeOutputYuvBuf[2];
    MI_VENC_CORE_CommonBufInfo_t stInputBufInfo;
    MI_SYS_CompressMode_e eInputCompressMode;
    HAL_VENC_COMMON_IntraRefresh_t stCoreFrameIntraFresh;
    MI_U32 u32MhalDropCnt;
    MI_U16 u16MhalRingLastEncEntryGlobalSeqIdxFromScl;
    MI_U8 u8SclFrmIdx;
    MI_U8 u8JpeIfbcEnable;
    MI_BOOL bFlushCmd;
    MI_BOOL bSeqIdxDropEnable;
    void *pstDumpOutFd;
    MI_U8 u8ProcDropInputPos;
    MI_U8 u8ProcDropOutputPos;
    MI_U8 u8ProcRewindPos;
    MI_U32 u32ExceptionFlag;
    MI_U32 u32DropForOflow;
    MI_U32 u32DropForBufFull;
    MI_U32 u32DropForFrc;
    MI_U32 u32DropForNoEs;
    MI_U32 u32DropForNoYuv;
    MI_U32 u32DropForDebug;
    MI_U32 u32DropForUserFlow;
    MI_U32 u32DropForDrvFlow;
    MI_U32 u32DropForTaskInfo;
    MI_U32 u32BindFrcNum;
    MI_U32 u32BindFrcDen;
    MI_U32 u32LastFrcNum;
    MI_U32 u32LastFrcDen;
    MI_VENC_IMPL_InternalBuf_t stVencInternalBuf;
    MI_BOOL bLastTaskBspRingOverflow;
    MI_U32 u32LastBufFullCnt;
    MI_U64 u64LastBspRingEndPhyAddr;
    MI_VENC_OutPortParam_t stOutPortParam;
    MI_BOOL bOutPortEn;
    MI_BOOL bRgnNeedReset;
    MI_BOOL bRgnAttached;
    MI_U32 u32RgnBufUsedSize;
    CamOsTimer_t monitor_timer;
    MI_VENC_CORE_MapInfo_t stMapInfo;
    MI_VENC_IMPL_InOutBuf_t stEncBuf;
    MI_U64 u64LastFramePts;
    MI_BOOL bOwnerExit;
    MI_BOOL bPortsOff;
};

typedef struct MI_VENC_CORE_ChnRes_s MI_VENC_CORE_ChnRes_t;

struct MI_VENC_CORE_DevPassRes_s
{
    MI_U8 u8PassId;
    MI_BOOL bRejectCmdq;
    mi_sys_DevPassOpsInfo_t stDevPassOpsInfo;
    struct MI_VENC_CORE_DevRes_s *pstDevRes;
};

typedef struct MI_VENC_CORE_DevPassRes_s MI_VENC_CORE_DevPassRes_t;

struct MI_VENC_CORE_RgnCmdq_s
{
    MHAL_CMDQ_CmdqInterface_t *pstCmdq;
    MI_BOOL bCmdqIdle;
};

typedef struct MI_VENC_CORE_RgnCmdq_s MI_VENC_CORE_RgnCmdq_t;

struct MI_VENC_CORE_DevRes_s
{
    MI_BOOL bInit;
    MI_BOOL bInitMhal;
    MI_BOOL bStart;
    MI_U8 u8UserCnt;
    MI_U32 u32DevId;
    MI_SYS_DRV_HANDLE hMiDev;
    MI_U32 u32MaxChnNum;
    MI_VENC_CORE_DevPassRes_t stDevPassRes;
    MI_VENC_CORE_ChnRes_t *pastChnRes[64];
    MHAL_VENC_DEV_HANDLE hHalDev;
    MI_VENC_DRVCFG_HalDevCb_t *pstHalDevCb;
    MI_BOOL bInitRcParam;
    union
    {
        HAL_VENC_COMMON_RcParam_t stDefaultVencRcParam;
        HAL_JPE_DEFS_RcParams_t stDefaultJpeRcParams;
    };
    MI_VENC_IMPL_ResolutionAlign_t stAlign;
    MI_VENC_IMPL_ResolutionSpec_t astSpec[4];
    MI_VENC_IMPL_EXTRA_CAPABILITY_t stExtraCaps;
    MI_VENC_IMPL_DEV_SW_SPEC_t astSWSpec[4];
    MHAL_CMDQ_CmdqInterface_t *pstCmdq;
    MI_U32 u32CmdqBufSize;
    MI_VENC_CORE_RgnCmdq_t stRgnCmdq[6];
    MS_U32 u32MaxSramSize;
    MI_S32 s32PreloadChnFlag;
    MI_U32 u32Chn0PreloadBufSize;
    MI_U32 u32Chn1PreloadBufSize;
    MI_U32 u32Chn2PreloadBufSize;
    MI_U32 u32IsrCnt;
    MI_U32 u32FrmDoneIsrCnt;
    MI_U32 u32BufFullIsrCnt;
    MI_U32 u32SliceDoneIsrCnt;
    MI_U32 u32RingFullIsrCnt;
    MI_U32 u32ReEncIsrCnt;
    MI_U32 u32HwTimeoutIsrCnt;
    MI_U32 u32OtherIsrCnt;
    MI_U32 u32DuringJpeResetIsrCnt;
    MI_U32 u32BspOverflowIsrCnt;
    MI_U32 u32PreEncChnId;
    MI_U32 u32NonParallelEnqCnt;
    CamOsAtomic_t stAtomNumRealtimeBind;
    CamOsAtomic_t stAtomNumExtraRealtimeBind;
    CamOsAtomic_t stAtomNumExtraHwRingBind;
    CamOsAtomic_t stAtomNumInternalRealtimeBind;
    CamOsAtomic_t stAtomNumInternalHwRingBind;
    MI_U32 u32RealtimeBindDevId;
    MI_U32 u32RealtimeBindPortId;
    CamOsAtomic_t stAtomRingMode;
    CamOsAtomic_t stAtomNumFrameBaseMode;
    MI_U64 u64VencIfcRingChnBitmap;
    MI_U64 u64SclRingChnBitmap;
    MI_S32 s32CacheMmaChn;
    MI_U64 last_wakeup_event_US;
    MI_U8 u8MaxTaskCnt;
    CamOsAtomic_t stAtomTaskCnt;
    CamOsAtomic_t stAtomDevPreTaskCnt;
    MI_BOOL bHasReset;
    MI_U32 u32LastResetTime;
    CamOsTimespec_t stResetTimeStart;
    CamOsTimespec_t stResetTimeEnd;
    MI_BOOL bBigReset;
    MI_U32 u32BigResetCount;
    MI_BOOL bSmallReset;
    MI_U32 u32SmallResetCount;
    MI_BOOL bCmdqReset;
    MI_U32 u32CmdqResetCount;
    MI_BOOL bRingOverflowForSubStream;
    MI_BOOL bSmallResetForSubStream;
    MI_BOOL bBigResetForSubStream;
    CamOsMutex_t stMutexLock;
    MI_VENC_CORE_DevSramCfg_t stSramCfgInfo;
    struct CamOsListHead_t list_head_task_info_of_device;
    MI_U32 u32DevMaxWidth;
    MI_U32 u32DevMaxHeight;
    mi_sys_BindChnPort_t stChnPeerOutputPort;
    MI_U16 u16SubChannelMaxStride;
    MI_BOOL bBspRingEnable;
    MI_BOOL bStopEnqueue;
    MI_BOOL bUseAntiTamper;
};

typedef struct MI_VENC_CORE_DevRes_s MI_VENC_CORE_DevRes_t;

struct MI_VENC_CORE_ModRes_s
{
    MI_U32 u32InitCnt;
    CamOsTsem_t semLock;
    MI_BOOL bQuit;
    MI_U8 u8InitDev[10];
    MI_VENC_CORE_DevRes_t *pastDevRes[10];
    MI_BOOL bCreateDevInChannel[10];
    MI_BOOL bModuleHeld;
};

typedef struct MI_VENC_CORE_ModRes_s MI_VENC_CORE_ModRes_t;

struct MI_VENC_CORE_CustomerMapInfo_s
{
    MI_U32 u32PicWidth;
    MI_U32 u32PicHeight;
    MI_U32 u32CustmapSize;
};

typedef struct MI_VENC_CORE_CustomerMapInfo_s MI_VENC_CORE_CustomerMapInfo_t;

static inline MI_BOOL _MI_VENC_CORE_IsH26xDev(mi_venc_DevId_e eDevId)
{
    return eDevId >= E_MI_VENC_DEV_ID_H26X && eDevId <= E_MI_VENC_DEV_ID_H26X_MAX;
}

int MI_VENC_CORE_CompareData(unsigned int u32Base, unsigned int u32Ref, unsigned int u32Bit);

MI_BOOL MI_VENC_CORE_IsFrameLost(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn, MI_VENC_IMPL_EncResult_t *pstEncResult);

MI_BOOL MI_VENC_CORE_IsSuperFrame(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn, MI_VENC_IMPL_EncResult_t *pstEncResult);

MI_S32 MI_VENC_CORE_CheckChnAttr(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn, MI_VENC_ChnAttr_t *pstAttr);

MI_S32 MI_VENC_CORE_ValidateResolution(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn, MI_VENC_ChnAttr_t *pstAttr);

MI_S32 MI_VENC_CORE_ValidBufferSize(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn, MI_VENC_IMPL_InOutBuf_t *pstInOutBuf);

MI_S32 MI_VENC_CORE_VerifyFps(MI_VENC_ChnAttr_t *pstAttr, MI_U32 *pu32FrmRateNum, MI_U32 *pu32FrmRateDen);

MI_S32 MI_VENC_CORE_CheckYuvOutputBufSize(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn, MI_SYS_BufInfo_t *pstBufInfo);

void MI_VENC_CORE_SetPollState(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn);

MI_S32 MI_VENC_CORE_CreateRingPool(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn);

void MI_VENC_CORE_ReleaseBspRingBuffer(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn, mi_sys_RingPoolRecord_t *pstRingPoolRecord);

void MI_VENC_CORE_ModifyAllUnreadRecordDrop(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn);

void MI_VENC_CORE_ClearRingPoolRecords(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn, MI_U8 u8OnlyDropFlag);

MI_S32 MI_VENC_CORE_AllocCustMap(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn, MI_VENC_CORE_ChnRes_t *pstChnRes, MI_U8 u8AllocCustomerMap);

MI_S32 MI_VENC_CORE_FreeCustMap(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn);

MI_S32 MI_VENC_CORE_FreeRingPool(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn);

MI_S32 MI_VENC_CORE_PeekFreeTempRingPool(MI_VENC_CORE_ChnRes_t *pstChnRes);

MI_S32 MI_VENC_CORE_AllocChnMemory(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn, MI_VENC_CORE_ChnRes_t *pstChnRes);

MI_S32 MI_VENC_CORE_FreeChnMemory(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn);

MI_S32 MI_VENC_CORE_ClearAttrIfResChange(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn, MI_BOOL bInternal);

MI_S32 MI_VENC_CORE_CheckResolution(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn, MI_U16 u16Width, MI_U16 u16Height);

void MI_VENC_CORE_ProcessTaskDone(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn, mi_sys_ChnInputTaskInfo_t *pstInputTask, MI_VENC_IMPL_EncResult_t *pstEncResult);

void MI_VENC_CORE_ResetChnRes(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn);

MI_VENC_CORE_TaskInfo_t *MI_VENC_CORE_GetFreeTaskInfo(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn);

void MI_VENC_CORE_PutTaskInfo(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn, MI_VENC_CORE_TaskInfo_t *pstTaskInfo);

void MI_VENC_CORE_AddTaskInfo(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn, MI_VENC_CORE_TaskInfo_t *pstTaskInfo);

MI_S32 MI_VENC_CORE_SetInputPortSideBindMsg(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn, MI_SYS_BindType_e eBindType);

MI_S32 MI_VENC_CORE_SetInputPortBufExtConf(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn, MI_SYS_BindType_e eBindType);

MI_S32 MI_VENC_CORE_ConfigVeAttr(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn, MI_VENC_ChnAttr_t *pstAttr);

void MI_VENC_CORE_UpdateSmartVCBitrate(MI_VENC_CORE_ChnRes_t *pstChnRes);

MI_S32 MI_VENC_CORE_ConfigInstance(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn, MI_VENC_ChnAttr_t *pstAttr);

MI_S32 MI_VENC_CORE_EnableSliceIrq(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn);

MI_S32 MI_VENC_CORE_SetJpeRoiCfg(MI_VENC_CORE_ChnRes_t *pstChnRes);

MI_S32 MI_VENC_CORE_SetDynamicAttr(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn, MI_BOOL bOutputEs);

MI_S32 MI_VENC_CORE_ExecUserRcFunc(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn, MI_VENC_CORE_ChnRes_t *pstChnRes);

MI_S32 MI_VENC_CORE_UpdateUserAttr(MI_VENC_ChnAttr_t *pstChnAttr, MI_VENC_UserRcChnAttr_t *pstUserAttr);

MI_S32 MI_VENC_CORE_UpdateUbrParam(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn, MI_VENC_IMPL_InOutBuf_t *pstEncBufs);

MI_S32 MI_VENC_CORE_ConfigFrcPort(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn, MI_U32 u32UserFrcNum, MI_U32 u32UserFrcDen, MI_BOOL bInit);

MI_S32 MI_VENC_CORE_TransSysInputTaskToCommonBufferInfo(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn, mi_sys_ChnInputTaskInfo_t *pstInputTask, MI_VENC_CORE_CommonBufInfo_t *pstInputBufInfo);

MI_S32 MI_VENC_CORE_PreResetCodec(MI_VENC_CORE_DevRes_t *pstDevRes, MI_VENC_CORE_ChnRes_t *pstChnRes);

void MI_VENC_CORE_RequestJpegReset(MI_VENC_CORE_DevRes_t *pstDevRes, MI_U32 u32IntervalMs);

void MI_VENC_CORE_StreamOnAllChannel(MI_VENC_CORE_DevRes_t *pstDevRes, MI_VENC_CORE_ChnRes_t *pstChnRes);

void MI_VENC_CORE_StreamOffAllChannel(MI_VENC_CORE_DevRes_t *pstDevRes, MI_VENC_CORE_ChnRes_t *pstChnRes);

void MI_VENC_CORE_InitModRes(void);

MI_S32 MI_VENC_CORE_CreateDevice(MI_VENC_DEV VeDev);

MI_S32 MI_VENC_CORE_DestroyDevice(MI_VENC_DEV VeDev);

MI_S32 MI_VENC_CORE_DeinitDevInChannel(MI_VENC_DEV u32DevId);

MI_S32 MI_VENC_CORE_EnableChannel(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn);

void MI_VENC_CORE_DisableChannel(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn);

void *MI_VENC_CORE_GetModuleRes(void);

MI_S32 MI_VENC_CORE_AllocChnResHandle(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn);

MI_VENC_CORE_DevRes_t *MI_VENC_CORE_AllocDevResHandle(MI_VENC_DEV VeDev);
MI_S32 MI_VENC_CORE_FreeDevResHandle(MI_VENC_DEV VeDev);

MI_S32 MI_VENC_CORE_FreeChnResHandle(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn);

MI_VENC_CORE_DevRes_t *MI_VENC_CORE_GetDevResHandle(MI_VENC_DEV VeDev);

MI_VENC_CORE_DevRes_t *MI_VENC_CORE_GetDevResByHalDev(MHAL_VENC_DEV_HANDLE hHalDev);

MI_VENC_CORE_ChnRes_t *MI_VENC_CORE_GetChnResHandle(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn);

void MI_VENC_CORE_RecordBspRingInfo(MI_VENC_CORE_ChnRes_t *pstChnRes, MI_VENC_CORE_TaskInfo_t *pstTaskInfo, MI_VENC_IMPL_EncResult_t *pstEncResult, MI_VENC_IMPL_Status_t *pstStatus, MI_BOOL bFromISR, MI_BOOL bSliceClose, MI_BOOL bDrop);

void MI_VENC_CORE_DropBspRingRecord(MI_VENC_CORE_DevRes_t *pstDevRes, MI_VENC_CORE_ChnRes_t *pstChnRes, MI_VENC_CORE_TaskInfo_t *pstTaskInfo, MI_VENC_IMPL_EncResult_t *pstEncResult);

void MI_VENC_CORE_PmTryWake(MI_VENC_DEV VeDev);

void MI_VENC_CORE_PmTrySleep(MI_VENC_DEV VeDev);
void MI_VENC_CORE_ReleaseBindCount(MI_VENC_CORE_DevRes_t *pstDevRes, MI_SYS_BindType_e eBindType, MI_BOOL bSclPeer, MI_U8 u8SclChnId);

MI_S32 MI_VENC_CORE_SetCustomMap(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn);

MI_S32 MI_VENC_CORE_CalculateVuiTimingInfo(MI_VENC_CORE_ChnRes_t *pstChnRes);

MI_S32 MI_VENC_CORE_DeInitDev(MI_VENC_DEV VeDev);

MI_S32 MI_VENC_CORE_GopSupport(MI_VENC_DEV VeDev);

MI_U32 MI_VENC_CORE_AllocAndSplitMapInfoBuf(MI_VENC_CORE_ChnRes_t *pstChnRes, MI_PHY *pPhyAddr);

MI_S32 MI_VENC_CORE_EncodeSetMapInfo(MI_VENC_CORE_ChnRes_t *pstChnRes, MI_VENC_CORE_TaskInfo_t *pstTaskInfo, MI_VENC_IMPL_MapInfoBuf_t *pstMapInfoBuf);

MI_S32 MI_VENC_CORE_GetCustomMapSize(MI_VENC_CORE_ChnRes_t *pstChnRes, MI_VENC_CORE_CustomerMapInfo_t *pstCustMapInfo);

void MI_VENC_CORE_ReportChnFps(MI_VENC_UTIL_Info_t *pstUtil, void *pUser);
void MI_VENC_CORE_WorkerThreadTimeoutMonitor(void *data);
void MI_VENC_CORE_ReleaseFd(mi_sys_PollFile_t *c);
mi_sys_PollFlag_e MI_VENC_CORE_PollFdState(mi_sys_PollFile_t *c);

#endif
