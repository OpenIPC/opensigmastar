#ifndef _IMPL_VENC_MI_VENC_CORE_H_
#define _IMPL_VENC_MI_VENC_CORE_H_

#include "../../interface/include/sys/mi_sys_internal.h"
#include "../../interface/include/sys/mi_sys_internal_rel.h"
#include "../../interface/include/sys/mi_sys_proc_fs_internal.h"
#include "../../interface/include/venc/mi_venc_internal.h"
#include "../common/hal_common/mhal_common.h"
#include "../sys/hal_common/mhal_cmdq.h"
#include "cam_os_wrapper.h"
#include "hal_common/hal/ifado/jpe/inc/hal_jpe_defs.h"
#include "hal_common/hal/ifado/venc/sstar_v5/venc/inc/hal_venc_common.h"
#include "inc/venc_util.h"
#include "mi_common_datatype.h"
#include "mi_sys_datatype.h"
#include "mi_venc_datatype.h"
#include "mi_venc_impl.h"

#define MI_VENC_INFO(line, fmt, args...) MI_PRINT(5, 5, KERN_DEBUG, "", line, fmt, ##args)
#define MI_VENC_KMSG(line, fmt, args...) MI_PRINT(4, 4, KERN_DEBUG, "", line, fmt, ##args)

#define MI_VENC_PARAM_STREAM           (1 << 0)
#define MI_VENC_PARAM_RESOLUTION       (1 << 1)
#define MI_VENC_PARAM_H264_PROFILE     (1 << 2)
#define MI_VENC_PARAM_RESTART_INTERVAL (1 << 3)
#define MI_VENC_PARAM_REF_PARAM        (1 << 4)
#define MI_VENC_PARAM_CROP             (1 << 5)
#define MI_VENC_PARAM_VUI              (1 << 6)
#define MI_VENC_PARAM_ROI_AREA         (1 << 7)
#define MI_VENC_PARAM_ROI_QPMAP        (1 << 8)
#define MI_VENC_PARAM_CUST_MAP         (1 << 9)
#define MI_VENC_PARAM_ROI_BG_FPS       (1 << 10)
#define MI_VENC_PARAM_DBLK             (1 << 11)
#define MI_VENC_PARAM_RC_ATTR          (1 << 12)
#define MI_VENC_PARAM_RC_PARAM         (1 << 13)
#define MI_VENC_PARAM_JPEG_PARAM       (1 << 14)
#define MI_VENC_PARAM_INTRA_REFRESH    (1 << 15)
#define MI_VENC_PARAM_H264_TRANS       (1 << 16)
#define MI_VENC_PARAM_H265_TRANS       (1 << 17)
#define MI_VENC_PARAM_SPLIT            (1 << 18)
#define MI_VENC_PARAM_DEFLICKER        (1 << 19)
#define MI_VENC_PARAM_USER_DATA        (1 << 20)
#define MI_VENC_PARAM_INPUT_COMPRESS   (1 << 21)

struct CamOsListHead_t;
struct MI_VENC_CORE_DevRes_s;
struct MI_VENC_DRVCFG_HalDevCb_s;

typedef struct MI_VENC_DRVCFG_HalDevCb_s MI_VENC_DRVCFG_HalDevCb_t;

typedef enum
{
    E_MI_VENC_BUFSTATE_IDLE = 0,
    E_MI_VENC_BUFSTATE_ENCODE = 1,
    E_MI_VENC_BUFSTATE_DONE = 2,
    E_MI_VENC_BUFSTATE_DROP = 3,
    E_MI_VENC_BUFSTATE_BUF_OVERRIDE = 4,
    E_MI_VENC_BUFSTATE_RECOVER = 5,
    E_MI_VENC_BUFSTATE_BUF_FULL = 6,
    E_MI_VENC_BUFSTATE_MAX = 7,
} MI_VENC_IMPL_BufferState_e;

typedef enum
{
    E_MI_VENC_CUSTOM_MAP_BUFSTATE_IDLE = 0,
    E_MI_VENC_CUSTOM_MAP_BUFSTATE_USER_USE = 1,
    E_MI_VENC_CUSTOM_MAP_BUFSTATE_WAIT_TO_SET = 2,
    E_MI_VENC_CUSTOM_MAP_BUFSTATE_HW_USE = 3,
} MI_VENC_CORE_CustomMapState_e;

struct MI_VENC_DEBUG_ProcSet_s
{
    MI_U8 u8Setflag;
    MI_S8 s8DefloatLevel;
    MHAL_VENC_IMPL_Penalty_t stPenalty;
    MHAL_VENC_IMPL_Scalinglist_t stScalingList;
    MHAL_VENC_ProcDebugParams_t stProcDebugParams;
};

typedef struct MI_VENC_DEBUG_ProcSet_s MI_VENC_DEBUG_ProcSet_t;

struct MI_VENC_CORE_SmoothWindowInfo_s
{
    MI_U32 u32SmoothValue;
    MI_U32 *pau32SmoothWindowValue;
    MI_U32 u32SmoothWindowSum;
    MI_U8 u8CurSmoothWindowId;
    MI_U8 u8SmoothWindowActiveCnt;
    MI_U8 u8SmoothWindowMaxCnt;
};

typedef struct MI_VENC_CORE_SmoothWindowInfo_s MI_VENC_CORE_SmoothWindowInfo_t;

struct MI_VENC_CORE_SmoothWindowEncodeInfo_s
{
    MI_VENC_CORE_SmoothWindowInfo_t stSmoothWindowEncodeTime;
    MI_U32 u32EncodeFireTimeMs;
    MI_U32 u32EncodeDoneTimeMs;
};

typedef struct MI_VENC_CORE_SmoothWindowEncodeInfo_s MI_VENC_CORE_SmoothWindowEncodeInfo_t;

struct MI_VENC_CORE_TaskInfo_s
{
    struct CamOsListHead_t list_entry_task_info;
    struct CamOsListHead_t list_entry_task_info_of_device;
    MI_BOOL bUsed;
    MI_VENC_IMPL_BufferState_e eBufState;
    MI_SYS_RingPool_Record_t stNextFreeSpace;
    MI_SYS_RINGPOOL_HANDLE handle;
    MI_VENC_IMPL_Buffer_t stOutputEsRringBuf;
    MI_U32 u32HasEncodeSize;
    void *pstChnRes;
    MI_U64 phyInputYUVBuf1;
    MI_U32 u32InputYUVSize;
    CamOsTimespec_t stEnqueTime;
    MI_BOOL bOutputEs;
    MI_BOOL bOutputYuv;
    struct CamOsListHead_t list_entry_record_of_bsp_ring;
    MI_BOOL bFakeBufferFull;
};

typedef struct MI_VENC_CORE_TaskInfo_s MI_VENC_CORE_TaskInfo_t;

struct MI_VENC_CORE_BufFullRecord_s
{
    struct CamOsListHead_t list_entry_record_buf_full;
    char *VA_In_Kernel;
    MI_U32 u32Length;
};

typedef struct MI_VENC_CORE_BufFullRecord_s MI_VENC_CORE_BufFullRecord_t;

struct MI_VENC_CORE_BspRingRecord_s
{
    struct CamOsListHead_t record_for_bsp_ring;
    MI_SYS_RingPool_Record_t stFreeSpace;
    MI_BOOL bContentClosed;
};

typedef struct MI_VENC_CORE_BspRingRecord_s MI_VENC_CORE_BspRingRecord_t;

struct MI_VENC_CORE_DevItem_s
{
    MI_BOOL bEnable;
    MI_U32 u32DevType;
    MI_S32 u32DevId;
};

typedef struct MI_VENC_CORE_DevItem_s MI_VENC_CORE_DevItem_t;

struct MI_VENC_CORE_DevArray_s
{
    mi_sys_ChipIdx_e eChipIdx;
    MI_VENC_CORE_DevItem_t dev[10];
};

typedef struct MI_VENC_CORE_DevArray_s MI_VENC_CORE_DevArray_t;

typedef enum
{
    E_MI_VENC_CUSTOME_ROI_QP_TYPE = 0,
    E_MI_VENC_CUSTOME_ROI_LAMDA_TYPE = 1,
} MI_VENC_CUSTOME_MAP_TYPE_e;

struct MI_VENC_CORE_CustMap_s
{
    MI_VENC_CORE_CustomMapState_e eState;
    MI_PHY phyAddr;
    void *pVirAddr;
    MI_U32 u32Size;
    MI_VENC_CUSTOME_MAP_TYPE_e enCustomerMapBufType;
};

typedef struct MI_VENC_CORE_CustMap_s MI_VENC_CORE_CustMap_t;

struct MI_VENC_CORE_FrcStat_s
{
    mi_sys_FrameRate_t stFrmRate;
    MI_U32 u32ContinuousCnt;
};

typedef struct MI_VENC_CORE_FrcStat_s MI_VENC_CORE_FrcStat_t;

struct MI_VENC_CORE_DevSramCfg_s
{
    MI_BOOL bNeedSram;
    MI_BOOL bUsePreDevBuf;
    MI_BOOL bAllowPreemptionSram;
    MI_U32 u32SramSize;
};

typedef struct MI_VENC_CORE_DevSramCfg_s MI_VENC_CORE_DevSramCfg_t;

struct MI_VENC_CORE_CommonBufInfo_s
{
    MI_SYS_BufDataType_e eBufType;
    MI_BOOL bDrop;
    MI_BOOL bEndOfStream;
    MI_U64 u64Pts;
    MI_U32 u32SequenceNumber;
    MI_SYS_PixelFormat_e ePixelFormat;
    MI_SYS_CompressMode_e eCompressMode;
    MI_SYS_FrameData_PhySignalType ePhylayoutType;
    MI_SYS_RAM_e eRam;
    MI_U32 u32RamSize;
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
};

typedef struct MI_VENC_CORE_CommonBufInfo_s MI_VENC_CORE_CommonBufInfo_t;

struct MI_VENC_CORE_UtilStat_s
{
    MI_U32 u32Kbps;
    MI_U16 u16Fps;
    MI_U16 u16FpsFrac;
};

typedef struct MI_VENC_CORE_UtilStat_s MI_VENC_CORE_UtilStat_t;

struct MI_VENC_CORE_RoiAres_s
{
    MI_VENC_RoiCfg_t astRoiCfg[16];
    MI_U8 u8AbsRoi;
    MI_U32 u32RoiIndexNumberTobeSetFlag;
    MI_U32 u32RoiIndexNumberEnableFlag;
};

typedef struct MI_VENC_CORE_RoiAres_s MI_VENC_CORE_RoiAres_t;

struct MI_VENC_CORE_ChnRes_s
{
    MI_BOOL bCreate;
    MI_BOOL bStart;
    MI_BOOL bStreamOn;
    MI_U8 u8PidGetStreamCnt;
    MI_S32 s32Pid[3];
    MI_U32 u32ChnId;
    MI_U8 u8ChnInitCnt;
    CamOsTsem_t semLock;
    struct MI_VENC_CORE_DevRes_s *pstDevRes;
    MI_SYS_RINGPOOL_HANDLE hRingPoolHandle;
    MI_SYS_RINGPOOL_HANDLE htmpRingPoolHandle;
    MI_BOOL b2PoolExistandSwitchedto2nd;
    MI_BOOL b2PoolSwitchto2nd;
    MI_S8 ref_cnt;
    MI_U32 u32RingBufTotalCount;
    MI_U32 u32RingBufUnreadCount;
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
    ST_JpeEncParams stJpeUserParams;
    ST_HalRcParam stVencRcParam;
    MI_VENC_ParamRef_t stRefParam;
    MI_VENC_DeBreathCfg_t stVencDeflicker;
    MI_VENC_RoiBgFrameRate_t stRoiBgFrmRate;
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
    MI_BOOL bUseRingRef;
    MHAL_VENC_INST_HANDLE hInst;
    MI_VENC_CORE_RoiAres_t stRoiAresCfg;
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
        MI_U32 u32IFrmThr;
        MI_U32 u32PFrmThr;
        MI_U32 u32GopFrmCnt;
        MI_U32 u32GopPBytes;
        MI_U32 u32GopIBytes;
        MI_U32 u32LastGopPBytes;
        MI_U32 u32ByteRate;
        MI_U8 u8AbortCnt;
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
        ST_HalIntraRefresh stUserFrameIntraFresh;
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
    MI_U8 u8LastQp;
    MI_VENC_CORE_UtilStat_t stStat1s;
    MI_VENC_CORE_UtilStat_t stStat10s;
    MI_VENC_CORE_UtilStat_t stStatGop;
    MI_VENC_Utilization_t stFps1s;
    MI_VENC_Utilization_t stFps10s;
    MI_VENC_Utilization_t stFpsGop;
    MI_U32 u32UpdateAttrCnt;
    MI_U32 u32QueryCnt;
    MI_U32 u32GetStreamCnt;
    MI_U32 u32RlsStreamCnt;
    MI_U32 u32PollReadyCnt;
    MI_U32 u32PollFailCnt;
    MI_U32 u32InternalRlsCnt;
    mi_sys_TaskStatus_e eLastCheckInTaskStatus;
    mi_sys_TaskStatus_e eLastDequeInTaskStatus;
    MI_BOOL bBind;
    MI_SYS_BindType_e eBindType;
    CamOsTsem_t stPollSemlock;
    MI_COMMON_PollFile_t *pstPollFile;
    MI_U32 u32Gradient;
    MI_VENC_AdvCustRcAttr_t stAdvCustRcAttr;
    MI_U32 u32CustMapEnCnt;
    MI_U32 u32CustMapDeCnt;
    MI_U32 u32PicNumIntra;
    MI_U32 u32PicNumMerge;
    MI_U32 u32PicNumSkip;
    MI_VENC_CORE_CustMap_t stCustMap[3];
    MI_U8 u8MaxTaskCnt;
    CamOsAtomic_t stAtomTaskCnt;
    MI_VENC_CORE_TaskInfo_t *pstTaskInfoPool;
    struct CamOsListHead_t list_head_task_info;
    MI_VENC_CORE_SmoothWindowEncodeInfo_t stSmoothWindowEncodeInfo;
    MI_BOOL bSetSlice;
    MI_VENC_IMPL_ParamSplit_t stSplit;
    MI_U32 u32SliceRowCnt;
    MI_U32 u32MinAllocSize;
    MI_VENC_CORE_FrcStat_t stFrcStat;
    MHAL_CMDQ_CmdqInterface_t *pstRgnMemCmdq;
    MI_U8 u8SclChnId;
    struct MI_VENC_CORE_ChnRes_s *pstPrevChnRes;
    struct MI_VENC_CORE_ChnRes_s *pstNextChnRes;
    MI_VENC_CORE_CommonBufInfo_t stInputBufInfo;
    MI_SYS_CompressMode_e eInputCompressMode;
    MI_VENC_IMPL_InstanceStatus_e eInstanceStatus;
    ST_HalIntraRefresh stCoreFrameIntraFresh;
    MI_U32 u32MhalDropCnt;
    MI_U8 u8SclFrmIdx;
    MI_U8 u8ProcDropInputPos;
    MI_U8 u8ProcDropOutputPos;
    MI_U8 u8ProcRewindPos;
    MI_U8 u8ProcBlockPos;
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
    MI_U32 u32UserFrcNum;
    MI_U32 u32UserFrcDen;
    MI_U32 u32LastFrcNum;
    MI_U32 u32LastFrcDen;
    MI_VENC_IMPL_InternalBuf_t stVencInternalBuf;
    MI_U32 u32LastBufFullCnt;
    CamOsSpinlock_t spinlock_of_bsp_ring_list;
    CamOsMutex_t stJpeRecordMutex;
    struct CamOsListHead_t list_entry_jpe_drop_record;
    MI_VENC_OutPortParam_t stOutPortParam;
    MI_BOOL bOutPortEn;
    MI_BOOL bRgnNeedReset;
    MI_BOOL bRgnAttached;
    MI_BOOL bBlockRcParam;
    CamOsTimer_t monitor_timer;
    MI_BOOL bOwnerExit;
    MI_VENC_CORE_TaskInfo_t stDropTaskInfo;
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
    MI_BOOL bCmdqFree;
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
    MI_VENC_CORE_ChnRes_t *pastChnRes[8];
    MHAL_VENC_DEV_HANDLE hHalDev;
    MI_VENC_DRVCFG_HalDevCb_t *pstHalDevCb;
    MI_BOOL bSetDefaultRc;
    union
    {
        ST_HalRcParam stVencRc;
        ST_JpeRcParams stJpeRc;
    } stDefaultRc;
    MI_VENC_IMPL_ResolutionAlign_t stAlign;
    MI_VENC_IMPL_ResolutionSpec_t astSpec[4];
    MI_VENC_IMPL_EXTRA_CAPABILITY_t stExtraCaps;
    MI_VENC_IMPL_DEV_SW_SPEC_t astSWSpec[4];
    MI_VENC_IMPL_DevSupport_t stDevSupport;
    MHAL_CMDQ_CmdqInterface_t *pstCmdq;
    MI_U32 u32CmdqBufSize;
    MI_VENC_CORE_RgnCmdq_t stRgnCmdq[4];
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
    MI_U32 u32LastEnqChnId;
    MI_U32 u32ContinuousEnqCnt;
    CamOsAtomic_t stAtomNumRealtimeBind;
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
    MI_BOOL bHasReset;
    MI_U32 u32LastResetTime;
    CamOsTimespec_t stResetTimeStart;
    CamOsTimespec_t stResetTimeEnd;
    MI_BOOL bProcessTimeout;
    MI_U32 u32PreResetCount;
    MI_BOOL bWaitSmallReset;
    MI_U32 u32SmallResetCount;
    MI_BOOL bWaitBigReset;
    MI_U32 u32BigResetCount;
    MI_BOOL bRingOverflowForSubStream;
    MI_BOOL bSmallResetForSubStream;
    MI_BOOL bBigResetForSubStream;
    CamOsTsem_t semLock;
    MI_VENC_CORE_DevSramCfg_t stSramCfgInfo;
    struct CamOsListHead_t list_head_task_info_of_device;
    MI_U32 u32DevMaxWidth;
    MI_U32 u32DevMaxHeight;
    mi_sys_BindChnPort_t stChnPeerOutputPort;
    MI_U16 u16SubChannelMaxStride;
    MI_BOOL bBspRingEnable;
    MI_BOOL bStopEnqueue;
    MI_BOOL bUseAntiTamper;
    MI_VENC_IMPL_InOutBuf_t stInOutBuf;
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

extern MI_VENC_UserRcCallback_t g_stVencUserCb;

static inline MI_BOOL MI_VENC_CORE_IsH26xDevice(mi_venc_DevId_e eDevId)
{
    return eDevId <= E_MI_VENC_DEV_ID_H26X_MAX;
}

static inline MI_BOOL MI_VENC_CORE_IsJpegDevice(mi_venc_DevId_e eDevId)
{
    return eDevId >= E_MI_VENC_DEV_ID_JPEG && eDevId <= E_MI_VENC_DEV_ID_JPEG_MAX;
}

MI_BOOL MI_VENC_CORE_IsChipDevice(MI_VENC_DEV VeDev);

void MI_VENC_CORE_InitDropTaskInfo(MI_VENC_CORE_ChnRes_t *pstChnRes);

MI_VENC_CORE_TaskInfo_t *MI_VENC_CORE_GetFirstTaskInfo(MI_VENC_CORE_ChnRes_t *pstChnRes);

MI_S32 MI_VENC_CORE_IsFrameLost(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn, MI_VENC_IMPL_EncResult_t *pstEncResult);

MI_BOOL MI_VENC_CORE_IsSuperFrame(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn, MI_VENC_IMPL_EncResult_t *pstEncResult);

MI_S32 MI_VENC_CORE_CheckChnAttr(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn, MI_VENC_ChnAttr_t *pstAttr);

MI_S32 MI_VENC_CORE_ValidateResolution(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn, MI_VENC_ChnAttr_t *pstAttr);

MI_S32 MI_VENC_CORE_ValidBufferSize(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn, MI_VENC_IMPL_InOutBuf_t *pstInOutBuf);

MI_S32 MI_VENC_CORE_VerifyFps(MI_VENC_ChnAttr_t *pstAttr, MI_U32 *pu32FrmRateNum, MI_U32 *pu32FrmRateDen);

MI_S32 MI_VENC_CORE_CheckYuvOutputBufSize(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn, MI_SYS_BufInfo_t *pstBufInfo);

void MI_VENC_CORE_SetPollState(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn);

MI_S32 MI_VENC_CORE_CreateRingPool(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn);

MI_S32 MI_VENC_CORE_DestroyRingPool(MI_VENC_CORE_ChnRes_t *pstChnRes, MI_SYS_RINGPOOL_HANDLE *phRingPoolHandle);

MS_S32 MI_VENC_CORE_MhalReleaseFrame(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn, MI_VENC_IMPL_Buffer_t *pstBuffer);

void MI_VENC_CORE_ReleaseBspRingBuffer(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn, MI_SYS_RingPool_Record_t *pstRingPoolRecord);

void MI_VENC_CORE_ReleaseRingPoolRecords(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn);

MI_S32 MI_VENC_CORE_FreeCustMap(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn);

MI_S32 MI_VENC_CORE_FreeRingPool(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn);

MI_S32 MI_VENC_CORE_AllocChnMemory(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn, MI_VENC_CORE_ChnRes_t *pstChnRes);

MI_S32 MI_VENC_CORE_FreeChnMemory(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn);

MI_S32 MI_VENC_CORE_GetResolution(MI_VENC_ChnAttr_t *pstAttr, MI_U32 *pu32PicWidth, MI_U32 *pu32PicHeight);

MI_S32 MI_VENC_CORE_ClearInterAttrIfResChange(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn);

MI_S32 MI_VENC_CORE_ClearUserAttrIfResChange(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn);

MI_S32 MI_VENC_CORE_CheckResolution(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn, MI_U16 u16Width, MI_U16 u16Height);

void MI_VENC_CORE_ProcessTaskDone(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn, mi_sys_ChnInputTaskInfo_t *pstInputTask, MI_VENC_IMPL_EncResult_t *pstEncResult);

void MI_VENC_CORE_ResetChnRes(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn);

MI_S32 MI_VENC_CORE_FindChnByInstHandle(MI_VENC_DEV eDevId, MHAL_VENC_INST_HANDLE hInst);

MI_VENC_CORE_TaskInfo_t *MI_VENC_CORE_GetFreeTaskInfo(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn);

void MI_VENC_CORE_PutTaskInfo(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn, MI_VENC_CORE_TaskInfo_t *pstTaskInfo);

void MI_VENC_CORE_AddTaskInfo(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn, MI_VENC_CORE_TaskInfo_t *pstTaskInfo);

void MI_VENC_CORE_EncodeSmoothWindowInit(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn);

void MI_VENC_CORE_EncodeTimeDeinit(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn);

void MI_VENC_CORE_EncodeTimeRecordStart(MI_VENC_CORE_ChnRes_t *pstChnRes);

void MI_VENC_CORE_EncodeTimeRecordEnd(MI_VENC_CORE_ChnRes_t *pstChnRes);

MI_U32 MI_VENC_CORE_GetSmoothEncodeTime(MI_VENC_CORE_ChnRes_t *pstChnRes);

MI_S32 MI_VENC_CORE_SetInputPortSideBindMsg(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn, MI_SYS_BindType_e eBindType);

MI_S32 MI_VENC_CORE_SetInputPortBufExtConf(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn, MI_SYS_BindType_e eBindType);

MI_S32 MI_VENC_CORE_ConfigVeAttr(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn, MI_VENC_ChnAttr_t *pstAttr);

MI_S32 MI_VENC_CORE_ConfigInstance(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn, MI_VENC_ChnAttr_t *pstAttr);

MI_S32 MI_VENC_CORE_EnableSliceIrq(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn);

MI_S32 MI_VENC_CORE_SetRoiCfg(MI_VENC_CORE_ChnRes_t *pstChnRes, MI_U32 u32Index);

MI_S32 MI_VENC_CORE_SetDynamicAttr(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn);

MI_S32 MI_VENC_CORE_ExecUserRcFunc(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn, MI_VENC_CORE_ChnRes_t *pstChnRes);

MI_S32 MI_VENC_CORE_UpdateUserAttr(MI_VENC_ChnAttr_t *pstChnAttr, MI_VENC_UserRcChnAttr_t *pstUserAttr);

MI_S32 MI_VENC_CORE_UpdateUbrParam(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn, MI_VENC_IMPL_InOutBuf_t *pstEncBufs);

MI_S32 MI_VENC_CORE_ConfigFrcPort(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn, MI_U32 u32UserFrcNum, MI_U32 u32UserFrcDen);

MI_S32 MI_VENC_CORE_TransSysInputTaskToCommonBufferInfo(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn, mi_sys_ChnInputTaskInfo_t *pstInputTask, MI_VENC_CORE_CommonBufInfo_t *pstInputBufInfo);

MI_S32 MI_VENC_CORE_PreResetCodec(MI_VENC_CORE_DevRes_t *pstDevRes, MI_VENC_CORE_ChnRes_t *pstChnRes);

void MI_VENC_CORE_StreamOnAllChannel(MI_VENC_CORE_DevRes_t *pstDevRes, MI_VENC_CORE_ChnRes_t *pstLockedChnRes);

void MI_VENC_CORE_StreamOffAllChannel(MI_VENC_CORE_DevRes_t *pstDevRes, MI_VENC_CORE_ChnRes_t *pstLockedChnRes);

void MI_VENC_CORE_InitModRes(void);

MI_BOOL MI_VENC_CORE_FoundChipIdx(mi_sys_ChipIdx_e eChipIdx);

MI_S32 MI_VENC_CORE_CreateDevice(MI_VENC_DEV VeDev);

MI_S32 MI_VENC_CORE_DestroyDevice(MI_VENC_DEV VeDev);

MI_S32 MI_VENC_CORE_DeinitDevInChannel(MI_VENC_DEV u32DevId);

MI_S32 MI_VENC_CORE_EnableChannel(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn);

void MI_VENC_CORE_DisableChannel(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn);

void *MI_VENC_CORE_GetModuleRes(void);

MI_S32 MI_VENC_CORE_AllocChnResHandle(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn);

MI_VENC_CORE_DevRes_t *MI_VENC_CORE_AllocDevResHandle(MI_VENC_DEV VeDev);

MI_S32 MI_VENC_CORE_FreeChnResHandle(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn);

MI_VENC_CORE_DevRes_t *MI_VENC_CORE_GetDevResHandle(MI_VENC_DEV VeDev);

MI_VENC_CORE_DevRes_t *MI_VENC_CORE_GetDevResByHalDev(MHAL_VENC_DEV_HANDLE hHalDev);

MI_VENC_CORE_ChnRes_t *MI_VENC_CORE_GetChnResHandle(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn);

MI_S32 MI_VENC_CORE_GetCustomMapSize(MI_VENC_CORE_ChnRes_t *pstChnRes, MI_VENC_CORE_CustomerMapInfo_t *pstCustMapInfo);

void MI_VENC_CORE_JpeRecordBspRingInfo(MI_VENC_CORE_ChnRes_t *pstChnRes, MI_VENC_CORE_TaskInfo_t *pstTaskInfo, MI_VENC_IMPL_EncResult_t *pstEncResult, MI_VENC_IMPL_Status_t *pstStatus, MI_BOOL bFromISR, MI_BOOL bSuperFrameDrop);

MI_U32 MI_VENC_CORE_GetJpeDropRecordCnt(MI_VENC_CORE_ChnRes_t *pstChnRes);

void MI_VENC_CORE_ReleaseJpeDropRecord(MI_VENC_CORE_ChnRes_t *pstChnRes);

void MI_VENC_CORE_AppendContentTailRecord(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn, MI_VENC_CORE_TaskInfo_t *pstTaskInfo, MI_BOOL bBufferFull);

void MI_VENC_CORE_PmTryWake(MI_VENC_DEV VeDev);

void MI_VENC_CORE_PmTrySleep(MI_VENC_DEV VeDev);

MI_S32 MI_VENC_CORE_SetCustomMap(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn);

MI_S32 _MI_VENC_CORE_CalculateVuiTimingInfo(MI_VENC_CORE_ChnRes_t *pstChnRes);

MI_S32 MI_VENC_CORE_DeInitDev(MI_VENC_DEV VeDev);

MI_BOOL MI_VENC_CORE_GopSupport(MI_VENC_DEV VeDev);

void MI_VENC_CORE_ReportChnFps(MI_VENC_Utilization_t *pstUtil, void *pUser);

MI_S32 MI_VENC_CORE_SetResolution(MI_VENC_ChnAttr_t *pstAttr, MI_U32 u32PicWidth, MI_U32 u32PicHeight);

void MI_VENC_CORE_ReleaseFd(MI_COMMON_PollFile_t *c);

MI_COMMON_PollFlag_e MI_VENC_CORE_PollFdState(MI_COMMON_PollFile_t *c);

MI_VENC_IMPL_Buffer_t *MI_VENC_CORE_GetBspRingBuffer(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn, MI_SYS_RingPool_Record_t *pstRingPoolRecord);

MI_S32 MI_VENC_CORE_SetRestartInterval(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn, MI_VENC_ChnAttr_t *pstAttr);

void MI_VENC_CORE_WorkerThreadTimeoutMonitor(void *data);

MI_S32 MI_VENC_CORE_FreeDevResHandle(MI_VENC_DEV VeDev);

#endif
