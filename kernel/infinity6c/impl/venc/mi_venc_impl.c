#include <linux/module.h>
#include <linux/moduleparam.h>
#include <linux/interrupt.h>

#include "../../interface/include/sys/mi_sys_internal.h"
#include "cam_os_wrapper.h"
#include "mi_common_datatype.h"
#include "../../interface/include/internal/kernel/mi_print.h"
#include "mi_sys_datatype.h"
#include "../../mhal/include/common/mhal_common.h"
#include "../../mhal/include/common/mhal_cmdq.h"
#include "../../interface/include/sys/mi_sys_internal_rel.h"
#include "../../interface/include/sys/mi_sys_proc_fs_internal.h"
#include "mi_rgn_datatype.h"
#include "../../interface/include/rgn/mi_rgn_datatype_internal.h"
#include "mi_venc_datatype.h"
#include "mi_venc_impl.h"
#include "../../mhal/include/vcodec/mhal_venc.h"
#include "mi_venc_internal.h"
#include "inc/venc_util.h"
#include "../sys/mi_sys_mprotect.h"
#include "inc/mi_venc_modparam.h"
#include "../../interface/include/rgn/mi_rgn_internal.h"
#include "inc/file_access.h"
#include "inc/video_anti_tamper.h"

MI_S32 MI_SYS_Poll_CreatePoll(MI_COMMON_PollFile_t **ppstPollFile, MI_COMMON_PollFlag_e (*fState)(MI_COMMON_PollFile_t *), void (*fRelease)(MI_COMMON_PollFile_t *));
int MI_SYS_Poll_PollRelease(MI_COMMON_PollFile_t **ppstPollFile);
MS_S32 MHAL_JPE_BarrierOneFrame(MHAL_VENC_INST_HANDLE pstInstHandle);
MS_S32 MHAL_JPE_CheckInstanceStatus(MHAL_VENC_INST_HANDLE pstInstHandle, MHAL_VENC_InstanceStatus_e *peEnStatus);
MS_S32 MHAL_JPE_CreateDevice(MS_U32 u32DevId, MHAL_VENC_DEV_HANDLE *ppstDevHandle);
MS_S32 MHAL_JPE_CreateInstance(MHAL_VENC_DEV_HANDLE pstDevHandle, MHAL_VENC_INST_HANDLE *ppstInstHandle);
MS_S32 MHAL_JPE_DestroyDevice(MHAL_VENC_DEV_HANDLE pstDevHandle);
MS_S32 MHAL_JPE_DestroyInstance(MHAL_VENC_INST_HANDLE pstInstHandle);
MS_S32 MHAL_JPE_EncodeAddOutBuff(MHAL_VENC_DEV_HANDLE pstDevHandle, MHAL_VENC_AddOutBuf_t *pstAddOutBuf);
MS_S32 MHAL_JPE_EncodeCancel(MHAL_VENC_INST_HANDLE pstInstHandle);
MS_S32 MHAL_JPE_EncodeFrameDone(MHAL_VENC_INST_HANDLE pstInstHandle, MHAL_VENC_EncResult_t *pstEncRet);
MS_S32 MHAL_JPE_EncodeOneFrame(MHAL_VENC_INST_HANDLE pstInstHandle, MHAL_VENC_InOutBuf_t *pstInOutBuf);
MS_S32 MHAL_JPE_GetDevConfig(MHAL_VENC_DEV_HANDLE pstDevHandle, MHAL_VENC_IDX eType, MHAL_VENC_Param_t *pstParam);
MS_S32 MHAL_JPE_GetEngStatus(MHAL_VENC_DEV_HANDLE pstDevHandle, MHAL_VENC_EncStatus_t *pstParam);
MS_S32 MHAL_JPE_GetParam(MHAL_VENC_INST_HANDLE pstInstHandle, MHAL_VENC_IDX eType, MHAL_VENC_Param_t *pstParam);
MS_S32 MHAL_JPE_QueryBufSize(MHAL_VENC_INST_HANDLE pstInstHandle, MHAL_VENC_InternalBuf_t *pstParam);
MS_S32 MHAL_JPE_SetDevConfig(MHAL_VENC_DEV_HANDLE pstDevHandle, MHAL_VENC_IDX eType, MHAL_VENC_Param_t *pstParam);
MS_S32 MHAL_JPE_SetParam(MHAL_VENC_INST_HANDLE pstInstHandle, MHAL_VENC_IDX eType, MHAL_VENC_Param_t *pstParam);
MS_S32 MHAL_MFE_CheckInstanceStatus(MHAL_VENC_INST_HANDLE pstInstHandle, MHAL_VENC_InstanceStatus_e *penStatus);
MS_S32 MHAL_MFE_CreateDevice(MS_U32 u32DevId, MHAL_VENC_DEV_HANDLE *ppstDevHandle);
MS_S32 MHAL_MFE_CreateInstance(MHAL_VENC_DEV_HANDLE pstDevHandle, MHAL_VENC_INST_HANDLE *ppstInstHandle);
MS_S32 MHAL_MFE_DestroyDevice(MHAL_VENC_DEV_HANDLE pstDevHandle);
MS_S32 MHAL_MFE_DestroyInstance(MHAL_VENC_INST_HANDLE pstInstHandle);
MS_S32 MHAL_MFE_EncodeAddOutBuff(MHAL_VENC_DEV_HANDLE pstDevHandle, MHAL_VENC_AddOutBuf_t *pstAddOutBuf);
MS_S32 MHAL_MFE_EncodeFrameDone(MHAL_VENC_INST_HANDLE pstInstHandle, MHAL_VENC_EncResult_t *pstEncRet);
MS_S32 MHAL_MFE_EncodeOneFrame(MHAL_VENC_INST_HANDLE pstInstHandle, MHAL_VENC_InOutBuf_t *pstInOutBuf);
MS_S32 MHAL_MFE_GetDevConfig(MHAL_VENC_DEV_HANDLE pstDevHandle, MHAL_VENC_IDX eType, MHAL_VENC_Param_t *pstParam);
MS_S32 MHAL_MFE_GetEngStatus(MHAL_VENC_DEV_HANDLE pstDevHandle, MHAL_VENC_EncStatus_t *pstParam);
MS_S32 MHAL_MFE_GetParam(MHAL_VENC_INST_HANDLE pstInstHandle, MHAL_VENC_IDX eType, MHAL_VENC_Param_t *pstParam);
MS_S32 MHAL_MFE_QueryBufSize(MHAL_VENC_INST_HANDLE hInst, MHAL_VENC_InternalBuf_t *pstParam);
MS_S32 MHAL_MFE_SetDevConfig(MHAL_VENC_DEV_HANDLE pstDevHandle, MHAL_VENC_IDX eType, MHAL_VENC_Param_t *pstParam);
MS_S32 MHAL_MFE_SetParam(MHAL_VENC_INST_HANDLE pstInstHandle, MHAL_VENC_IDX eType, MHAL_VENC_Param_t *pstParam);
MS_S32 MHAL_MHE_CheckInstanceStatus(MHAL_VENC_INST_HANDLE pstInstHandle, MHAL_VENC_InstanceStatus_e *penStatus);
MS_S32 MHAL_MHE_CreateDevice(MS_U32 u32DevId, MHAL_VENC_DEV_HANDLE *ppstDevHandle);
MS_S32 MHAL_MHE_CreateInstance(MHAL_VENC_DEV_HANDLE pstDevHandle, MHAL_VENC_INST_HANDLE *ppstInstHandle);
MS_S32 MHAL_MHE_DestroyDevice(MHAL_VENC_DEV_HANDLE pstDevHandle);
MS_S32 MHAL_MHE_DestroyInstance(MHAL_VENC_INST_HANDLE pstInstHandle);
MS_S32 MHAL_MHE_EncodeAddOutBuff(MHAL_VENC_DEV_HANDLE pstDevHandle, MHAL_VENC_AddOutBuf_t *pstAddOutBuf);
MS_S32 MHAL_MHE_EncodeFrameDone(MHAL_VENC_INST_HANDLE pstInstHandle, MHAL_VENC_EncResult_t *pstEncRet);
MS_S32 MHAL_MHE_EncodeOneFrame(MHAL_VENC_INST_HANDLE pstInstHandle, MHAL_VENC_InOutBuf_t *pstInOutBuf);
MS_S32 MHAL_MHE_GetDevConfig(MHAL_VENC_DEV_HANDLE pstDevHandle, MHAL_VENC_IDX eType, MHAL_VENC_Param_t *pstParam);
MS_S32 MHAL_MHE_GetEngStatus(MHAL_VENC_DEV_HANDLE pstDevHandle, MHAL_VENC_EncStatus_t *pstParam);
MS_S32 MHAL_MHE_GetParam(MHAL_VENC_INST_HANDLE pstInstHandle, MHAL_VENC_IDX eType, MHAL_VENC_Param_t *pstParam);
MS_S32 MHAL_MHE_QueryBufSize(MHAL_VENC_INST_HANDLE pstInstHandle, MHAL_VENC_InternalBuf_t *pstParam);
MS_S32 MHAL_MHE_SetDevConfig(MHAL_VENC_DEV_HANDLE pstDevHandle, MHAL_VENC_IDX eType, MHAL_VENC_Param_t *pstParam);
MS_S32 MHAL_MHE_SetParam(MHAL_VENC_INST_HANDLE pstInstHandle, MHAL_VENC_IDX eType, MHAL_VENC_Param_t *pstParam);

#define DBG_PRINT(level, color, line, fmt, args...) \
    MI_SYS_Proc_Print(level, level, "", color, fmt, IS_PRINT_MATCH_venc, "", "", line, ##args)
#define DBG_ERR(line, fmt, args...) DBG_PRINT(MI_DBG_ERR, ASCII_COLOR_RED, line, fmt, ##args)
#define DBG_WRN(line, fmt, args...) DBG_PRINT(MI_DBG_WRN, ASCII_COLOR_YELLOW, line, fmt, ##args)
#define DBG_ENTER(line, fmt, args...) \
    MI_SYS_Proc_Print(MI_DBG_API, 8, KERN_DEBUG, ASCII_COLOR_BLUE, "ms[%lld] " fmt, IS_PRINT_MATCH_venc, "", "", line, \
                      mi_sys_get_boot_time_in_ns() / 1000000, ##args)
#define DBG_EXIT(line, fmt, args...) \
    MI_SYS_Proc_Print(MI_DBG_API, 9, KERN_DEBUG, ASCII_COLOR_BLUE, "ms[%lld] " fmt, IS_PRINT_MATCH_venc, "", "", line, \
                      mi_sys_get_boot_time_in_ns() / 1000000, ##args)

#define MI_VENC_BUG_ON(line, exp) \
    do { \
        if (exp) \
        { \
            CamOsPrintf("[%d] BUGON!\n", line); \
            BUG(); \
        } \
    } while (0)

#define VENC_CHECK_NULL(line, ptr) \
    do { \
        if (!(ptr)) \
        { \
            DBG_ERR(line, "%s null ptr\n", #ptr); \
            return MI_ERR_VENC_NULL_PTR; \
        } \
    } while (0)

#define VENC_CHECK_DEV(line, VeDev) \
    do { \
        if ((VeDev) < 0 || (VeDev) >= E_MI_VENC_DEV_ID_MAX) \
        { \
            DBG_ERR(line, "dev%d invalid\n", VeDev); \
            return MI_ERR_VENC_INVALID_DEVID; \
        } \
    } while (0)

#define VENC_CHECK_CHN_ID(line, VeChn) \
    do { \
        if ((VeChn) < 0 || (VeChn) >= VENC_MAX_CHN_NUM) \
        { \
            DBG_ERR(line, "chn%u invalid\n", VeChn); \
            return MI_ERR_VENC_INVALID_CHNID; \
        } \
    } while (0)

#define VENC_CHECK_CHN_PTR(line, VeDev, VeChn, ptr) \
    do { \
        if ((VeDev) < 0 || (VeDev) >= E_MI_VENC_DEV_ID_MAX || (VeChn) < 0 || (VeChn) >= VENC_MAX_CHN_NUM || !(ptr)) \
        { \
            DBG_ERR(line, "dev%u chn%u %s invalid\n", VeDev, VeChn, #ptr); \
            return MI_ERR_VENC_ILLEGAL_PARAM; \
        } \
    } while (0)

#define MHAL_VENC_INIT_PARAM(STRUCT, stParam, ver) \
    do { \
        memset(&(stParam), 0, sizeof(STRUCT)); \
        (stParam).stVerCtl.u32Size = sizeof(STRUCT); \
        (stParam).stVerCtl.u32Version = (ver); \
    } while (0)

#define MI_VENC_FLOW_STAT_START(pstChnRes, eFlowId) \
    do { \
        if ((pstChnRes)->bCreate) \
            _MI_VENC_StartRecordStatTimeIntvl((pstChnRes)->stDbgFsChnInfo.bEnableFlowStat, \
                                              &(pstChnRes)->stDbgFsChnInfo.astFlowStatTimeIntvl[eFlowId]); \
    } while (0)
#define MI_VENC_FLOW_STAT_END(pstChnRes, eFlowId) \
    do { \
        if ((pstChnRes)->bCreate) \
            _MI_VENC_EndRecordStatTimeIntvl((pstChnRes)->stDbgFsChnInfo.bEnableFlowStat, \
                                            &(pstChnRes)->stDbgFsChnInfo.astFlowStatTimeIntvl[eFlowId]); \
    } while (0)
#define MI_VENC_FLOW_STAT_AUTO(pstChnRes, eFlowId) \
    do { \
        if ((pstChnRes)->bCreate) \
            _MI_VENC_AutoUpdateStatTimeIntvl((pstChnRes)->stDbgFsChnInfo.bEnableFlowStat, \
                                             &(pstChnRes)->stDbgFsChnInfo.astFlowStatTimeIntvl[eFlowId]); \
    } while (0)

#define MI_VENC_UBR_SAVE_PREV(u32Flag) \
    do { \
        if (!((u32Flag) & 4)) \
            (u32Flag) >>= 1; \
    } while (0)
#define MI_VENC_UBR_SET_ENABLE(u32Flag) \
    do { \
        MI_VENC_UBR_SAVE_PREV(u32Flag); \
        (u32Flag) |= 2; \
        (u32Flag) |= 4; \
    } while (0)
#define MI_VENC_UBR_SET_DISABLE(u32Flag) \
    do { \
        MI_VENC_UBR_SAVE_PREV(u32Flag); \
        (u32Flag) &= ~2; \
        (u32Flag) |= 4; \
    } while (0)

#define MI_VENC_W_ALIGN(IsYUYV, u32BuffAlign) ((IsYUYV) ? (((u32BuffAlign) >> 24) & 0xFF) : (((u32BuffAlign) >> 8) & 0xFF))
#define MI_VENC_H_ALIGN(IsYUYV, u32BuffAlign) ((IsYUYV) ? (((u32BuffAlign) >> 16) & 0xFF) : ((u32BuffAlign) & 0xFF))

#define VENC_MAX_CHN_NUM (64)
#define MI_VENC_MAX_TASK_PER_CHN (4)
#define MI_VENC_MAX_USER_DATA_LEN (1024)
#define MAX_ROI_AREA (16)


typedef irqreturn_t MI_VENC_Irqreturn_t;

typedef int INT_IRQ;

typedef MI_VENC_Irqreturn_t (*MI_VENC_PFN_IRQ)(int, void *);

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
    E_MI_VENC_FLOW_ID_START = 0,
    E_MI_VENC_FLOW_ID_STOP = 1,
    E_MI_VENC_FLOW_ID_QUERY = 2,
    E_MI_VENC_FLOW_ID_GET_STREAM = 3,
    E_MI_VENC_FLOW_ID_RELEASE_STREAM = 4,
    E_MI_VENC_FLOW_ID_START_TO_FIRST_FRAME_IN = 5,
    E_MI_VENC_FLOW_ID_START_TO_FIRST_FRAME_OUT = 6,
    E_MI_VENC_FLOW_ID_START_TO_FIRST_FRAME_QUERY = 7,
    E_MI_VENC_FLOW_ID_START_TO_FIRST_FRAME_GET_STREAM = 8,
    E_MI_VENC_FLOW_ID_START_TO_FIRST_FRAME_RELEASE_STREAM = 9,
    E_MI_VENC_FLOW_ID_START_TO_STOP = 10,
    E_MI_VENC_FLOW_ID_STOP_TO_START = 11,
    E_MI_VENC_FLOW_ID_START_TO_START = 12,
    E_MI_VENC_FLOW_ID_STOP_TO_STOP = 13,
    E_MI_VENC_FLOW_ID_QUERY_TO_QUERY = 14,
    E_MI_VENC_FLOW_ID_GET_STREAM_TO_GET_STREAM = 15,
    E_MI_VENC_FLOW_ID_RELEASE_STREAM_TO_RELEASE_STREAM = 16,
    E_MI_VENC_FLOW_ID_PREPARE = 17,
    E_MI_VENC_FLOW_ID_ENQUEUE = 18,
    E_MI_VENC_FLOW_ID_BARRIER = 19,
    E_MI_VENC_FLOW_ID_CHECK = 20,
    E_MI_VENC_FLOW_ID_DEQUEUE = 21,
    E_MI_VENC_FLOW_ID_PREPARE_TO_ENQUEUE = 22,
    E_MI_VENC_FLOW_ID_ENQUEUE_TO_BARRIER = 23,
    E_MI_VENC_FLOW_ID_BARRIER_TO_CHECK = 24,
    E_MI_VENC_FLOW_ID_CHECK_TO_DEQUEUE = 25,
    E_MI_VENC_FLOW_ID_DEQUEUE_TO_PREPARE = 26,
    E_MI_VENC_FLOW_ID_PREPARE_TO_DEQUEUE = 27,
    E_MI_VENC_FLOW_ID_PREPARE_TO_PREPARE = 28,
    E_MI_VENC_FLOW_ID_ENQUEUE_TO_ENQUEUE = 29,
    E_MI_VENC_FLOW_ID_BARRIER_TO_BARRIER = 30,
    E_MI_VENC_FLOW_ID_CHECK_TO_CHECK = 31,
    E_MI_VENC_FLOW_ID_DEQUEUE_TO_DEQUEUE = 32,
    E_MI_VENC_FLOW_ID_MAX = 33,
} MI_VENC_IMPL_FlowId_e;

typedef enum
{
    E_MI_VENC_SUB_STREAM_IDLE = 0,
    E_MI_VENC_SUB_STREAM_HEAD = 1,
    E_MI_VENC_SUB_STREAM_MIDDLE = 2,
    E_MI_VENC_SUB_STREAM_TAIL = 3,
} MI_VENC_IMPL_SubStreamIdx_e;

struct MI_VENC_IMPL_FlowInfo_s
{
    MI_VENC_IMPL_FlowId_e eFlowId;
    char *szName;
};

typedef struct MI_VENC_IMPL_FlowInfo_s MI_VENC_IMPL_FlowInfo_t;

struct MI_VENC_IMPL_MemBufInfo_s
{
    MI_PHY phyAddr;
    void *pVirAddr;
    MI_U32 u32BufSize;
};

typedef struct MI_VENC_IMPL_MemBufInfo_s MI_VENC_IMPL_MemBufInfo_t;

struct MI_VENC_IMPL_UtilStat_s
{
    MI_U32 u32Kbps;
    MI_U16 u16Fps;
    MI_U16 u16FpsFrac;
};

typedef struct MI_VENC_IMPL_UtilStat_s MI_VENC_IMPL_UtilStat_t;

struct MI_VENC_IMPL_StatTimeInfo_s
{
    MI_U64 u64StatCnt;
    MI_U64 u64PreTimeInUS;
    MI_U64 u64CurTimeInUS;
    MI_U64 u64DiffTimeInUS;
    MI_U64 u64MinTimeInUS;
    MI_U64 u64MaxTimeInUS;
    MI_U64 u64SumTimeInUS;
    MI_U64 u64AvgTimeInUS;
    MI_BOOL bStartRecord;
};

typedef struct MI_VENC_IMPL_StatTimeInfo_s MI_VENC_IMPL_StatTimeInfo_t;

struct MI_VENC_IMPL_DbgFsChnInfo_s
{
    MI_S32 s32DumpIn;
    char szDumpInPath[128];
    MI_S32 s32DumpOut;
    char szDumpOutPath[128];
    MI_S32 s32DumpBigIn;
    char szDumpBigInPath[128];
    MI_U32 u32DumpBigInEncSize;
    MI_S32 s32DbgSupFrm;
    MI_S32 s32DbgFrmLost;
    MI_S32 s32DbgLevelGetStream;
    MI_S32 s32DumpCustMap;
    char szDumpCustMapPath[128];
    MI_S32 s32SedType;
    MI_VENC_IMPL_StatTimeInfo_t astContentPipeDelayInUS[1];
    MI_VENC_IMPL_StatTimeInfo_t astFlowStatTimeIntvl[33];
    MI_U32 u32ForceResetCriticalCount;
    MI_U32 u32ForceResetTotalCount;
    MI_BOOL bSedInfo;
    MI_BOOL bSramInfo;
    MI_BOOL bDropOutputTask;
    MI_BOOL bDropInputTask;
    MI_BOOL bEnableFlowStat;
    MI_BOOL bStartDumpOut;
    MI_BOOL bForceReset;
    MI_BOOL bEnableDumpRecordInfo;
    MI_BOOL bEnableDebugMode;
};

typedef struct MI_VENC_IMPL_DbgFsChnInfo_s MI_VENC_IMPL_DbgFsChnInfo_t;

struct MI_VENC_IMPL_CustMap_s
{
    MI_PHY phyAddr;
    void *pVirAddr;
    MI_BOOL bAvailable;
    CamOsAtomic_t u32RefCnt;
    MI_U32 u32FailCnt;
};

typedef struct MI_VENC_IMPL_CustMap_s MI_VENC_IMPL_CustMap_t;

struct MI_VENC_IMPL_BufFullRecord_s
{
    struct CamOsListHead_t list_entry_record_buf_full;
    char *VA_In_Kernel;
    MI_U32 u32Length;
};

typedef struct MI_VENC_IMPL_BufFullRecord_s MI_VENC_IMPL_BufFullRecord_t;

struct MI_VENC_IMPL_SmoothWindowInfo_s
{
    MI_U32 u32SmoothValue;
    MI_U32 *pau32SmoothWindowValue;
    MI_U32 u32SmoothWindowSum;
    MI_U8 u8CurSmoothWindowId;
    MI_U8 u8SmoothWindowActiveCnt;
    MI_U8 u8SmoothWindowMaxCnt;
};

typedef struct MI_VENC_IMPL_SmoothWindowInfo_s MI_VENC_IMPL_SmoothWindowInfo_t;

struct MI_VENC_IMPL_SmoothWindowEncodeInfo_s
{
    MI_VENC_IMPL_SmoothWindowInfo_t stSmmothWindowRingMinAllocSize;
    MI_VENC_IMPL_SmoothWindowInfo_t stSmmothWindowRingIFrameMinAllocSize;
    MI_VENC_IMPL_SmoothWindowInfo_t stSmoothWindowEncodeTime;
    MI_U32 u32EncodeFireTimeMs;
    MI_U32 u32EncodeDoneTimeMs;
};

typedef struct MI_VENC_IMPL_SmoothWindowEncodeInfo_s MI_VENC_IMPL_SmoothWindowEncodeInfo_t;

struct MI_VENC_IMPL_TaskInfo_s
{
    struct CamOsListHead_t list_entry_task_info;
    struct CamOsListHead_t list_entry_task_info_of_device;
    MI_VENC_IMPL_BufferState_e eBufState;
    MI_SYS_RingPool_Record_t stNextFreeSpace;
    MI_SYS_RINGPOOL_HANDLE handle;
    MI_U32 u32HasEncodeSize;
    MI_U64 phyInputYUVBuf1;
    MI_U32 u32InputYUVSize;
    CamOsTimer_t monitor_timer;
    CamOsTimespec_t stEnqueTime;
    MI_VENC_IMPL_SmoothWindowEncodeInfo_t stSmoothWindowEncodeInfo;
    MI_BOOL bUsed;
    MI_BOOL bOutputEs;
};

typedef struct MI_VENC_IMPL_TaskInfo_s MI_VENC_IMPL_TaskInfo_t;

struct MI_VENC_IMPL_FrcStat_s
{
    mi_sys_FrameRate_t stFrmRate;
    MI_U32 u32ContinuousCnt;
};

typedef struct MI_VENC_IMPL_FrcStat_s MI_VENC_IMPL_FrcStat_t;

struct MI_VENC_IMPL_DevSramCfg_s
{
    MI_BOOL bNeedSram;
    MI_BOOL bUsePreDevBuf;
    MI_BOOL bAllowPreemptionSram;
    MI_U32 u32SramSize;
};

typedef struct MI_VENC_IMPL_DevSramCfg_s MI_VENC_IMPL_DevSramCfg_t;

struct MI_VENC_IMPL_CommonBufInfo_s
{
    MI_SYS_BufDataType_e eBufType;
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
    MI_U16 u16RingBufStartLine;
    MI_U16 u16RingBufRealTotalHeight;
    MI_U16 u16RingBufEndLine;
    MI_U16 u16RingHeapTotalLines;
    MI_PHY phyFbcTableAddr[2];
    MI_U32 u32FbcTableSize[2];
    MI_SYS_FrameIspInfo_t stFrameIspInfo;
    MI_SYS_WindowRect_t stContentCropWindow;
    MI_U16 u16FrameIdx;
    MI_BOOL bDrop;
    MI_BOOL bEndOfStream;
};

typedef struct MI_VENC_IMPL_CommonBufInfo_s MI_VENC_IMPL_CommonBufInfo_t;

struct MI_VENC_IMPL_ChnRes_s
{
    MI_BOOL bCreate;
    MI_BOOL bStart;
    MI_BOOL bStreamOn;
    MI_BOOL bNextFreehtmpRingPoolHandle;
    MI_U32 u32ChnId;
    CamOsRtMutex_t stRtMutexLock;
    struct MI_VENC_IMPL_DevRes_s *pstDevRes;
    MI_VENC_IMPL_MemBufInfo_t stRefMemInfo;
    MI_VENC_IMPL_MemBufInfo_t stAlMemInfo;
    MI_VENC_IMPL_MemBufInfo_t stRefMemSplitInfo[6];
    MI_VENC_IMPL_MemBufInfo_t stMfCodecInfo;
    MI_SYS_RINGPOOL_HANDLE hRingPoolHandle;
    MI_SYS_RINGPOOL_HANDLE htmpRingPoolHandle;
    MI_U32 u32RingBufTotalCount;
    MI_U32 u32RingBufUnreadCount;
    MI_U32 u32MaxStrmCnt;
    CamOsAtomic_t StreamRefCnt;
    MI_BOOL bRequestIdr;
    MI_BOOL bEnableIdr;
    MI_BOOL bRequestEnableIdr;
    MI_BOOL bRequestIdrInstant;
    MI_U8 *pu8UserData;
    MI_U32 u32UserDataLen;
    MI_U8 *pu8VatData;
    MI_U32 u32VatDataLen;
    MI_U32 u32BuffAlign;
    MI_SYS_PixelFormat_e eInputFormat;
    mi_venc_Dev_e eDevType;
    MI_VENC_ChnAttr_t stChnAttr;
    MI_VENC_RcParam_t stRcParam;
    MI_VENC_ParamRef_t stRefParam;
    MI_VENC_ParamJpeg_t stJpegParam;
    MI_BOOL bSetConfig;
    MI_BOOL bSetVeAttr;
    MI_BOOL bSetRcAttr;
    MI_BOOL bSetRcParam;
    MI_BOOL bSetJpegParam;
    MI_BOOL bSetVui;
    MI_BOOL bSetInputCompressMode;
    MI_BOOL bSetRefParam;
    MI_BOOL bSetCrop;
    MI_BOOL bSetCusMap;
    MI_BOOL bForceSkip;
    MI_U32 u32BufSize;
    MI_U32 u32RefBufNum;
    MI_U32 u32LeftStreamBytes;
    MI_U32 u32PrevSize;
    MI_U32 u32BuffOverrideCnt;
    MI_BOOL bAllocBuffer;
    MI_BOOL bUseRingRef;
    MI_BOOL bSetRoi;
    MI_U8 ref_cnt;
    MHAL_VENC_INST_HANDLE hInst;
    MHAL_VENC_InternalBuf_t stVencInternalBuf;
    MHAL_VENC_RoiCfg_t astRoiCfg[16];
    MI_U32 u32RoiFlag;
    MHAL_VENC_ParamH264Vui_t stH264Vui;
    MHAL_VENC_ParamH265Vui_t stH265Vui;
    MI_VENC_CropCfg_t stCrop;
    MI_VENC_SuperFrameCfg_t stSuperFrame;
    MI_VENC_ParamFrameLost_t stFrameLost;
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
        MI_U32 u32FrmBytes[32];
        MI_U32 u32WindowBytes;
        MI_U16 u16Idx;
        MI_S16 s16DropGap;
        MI_U8 u8AbortCnt;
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
    } stCtx;
    MI_VENC_RcPriority_e eRcPriority;
    MI_U64 u64SeqNum;
    MI_U32 u32InFrameCnt;
    MI_U32 u32InDropCnt;
    MI_U32 u32InBlockCnt;
    MI_U32 u32OutFrameCnt;
    MI_U32 u32OutDropCnt;
    MI_U32 u32ReEncCnt;
    MI_U32 u32ReceiveFrameCnt;
    MI_BOOL bUseReceiveFrameCnt;
    MI_U32 u32BufFullIsrCnt;
    MI_U32 u32FakeBufFullIsrCnt;
    MI_U32 u32SliceDoneIsrCnt;
    MI_U32 u32ReEncIsrCnt;
    MI_U32 u32MbRate;
    MI_VENC_IMPL_UtilStat_t stStat1s;
    MI_VENC_IMPL_UtilStat_t stStat10s;
    MI_VENC_Utilization_t stFps1s;
    MI_VENC_Utilization_t stFps10s;
    MI_U32 u32UpdateAttrCnt;
    MI_U32 u32QueryCnt;
    MI_U32 u32GetStreamCnt;
    MI_U32 u32RlsStreamCnt;
    MI_U32 u32PollReadyCnt;
    MI_U32 u32PollFailCnt;
    MI_U32 u32InternalRlsCnt;
    MI_SYS_BindType_e eBindType;
    MI_U32 u32RingLineCnt;
    CamOsTsem_t stPollSemlock;
    MI_COMMON_PollFile_t *pstPollFile;
    MI_S32 s32NeedDropCnt;
    MI_U32 u32Gradient;
    MI_VENC_InputSourceConfig_t stInputSourceConfig;
    struct CamOsListHead_t list_head_record_buf_full;
    MI_VENC_IMPL_DbgFsChnInfo_t stDbgFsChnInfo;
    MI_BOOL bEnabelHistoStaticInfo;
    MI_BOOL bEnableQpMap;
    MI_BOOL bAbsQp;
    MI_BOOL bEnableModeMap;
    MI_U32 u32CustMapEnCnt;
    MI_U32 u32CustMapDeCnt;
    MI_U32 u32PicNumIntra;
    MI_U32 u32PicNumMerge;
    MI_U32 u32PicNumSkip;
    MI_VENC_IMPL_CustMap_t stCustMap[2];
    CamOsCondition_t CustMapWaitqueue;
    MI_U16 u16InputSource;
    MI_BOOL bBind;
    MI_U8 u8MaxTaskCnt;
    CamOsAtomic_t stAtomTaskCnt;
    CamOsAtomic_t stAtomRingMode;
    MI_VENC_IMPL_TaskInfo_t *pstTaskInfoPool;
    struct CamOsListHead_t list_head_task_info;
    CamOsSpinlock_t spinlock_of_task_info_list;
    MI_BOOL bTaskTimeout;
    MI_BOOL bStopping;
    MI_BOOL bPortsOff;
    MI_BOOL bSetSlice;
    MI_U8 u8SclFrmIdx;
    MI_U8 u8SclChnId;
    MHAL_VENC_ParamSplit_t stSplit;
    MI_U32 u32SliceRowCnt;
    MI_U32 u32MinAllocSize;
    MI_U32 u32SmoothCountGop;
    MI_U32 u32DefaultMinSize;
    MI_VENC_IMPL_FrcStat_t stFrcStat;
    MHAL_CMDQ_CmdqInterface_t *pstRgnMemCmdq;
    struct MI_VENC_IMPL_ChnRes_s *pstPrevChnRes;
    struct MI_VENC_IMPL_ChnRes_s *pstNextChnRes;
    MI_VENC_IMPL_CommonBufInfo_t stInputBufInfo;
    MI_SYS_CompressMode_e eInputCompressMode;
    MHAL_VENC_InstanceStatus_e eInstanceStatus;
    MHAL_VENC_IntraRefresh_t stFrameInterFresh;
    MI_U32 u32MhalDropCnt;
    MI_U32 u32DropForOflow;
    MI_U32 u32DropForBufFull;
    MI_U32 u32DropForFrc;
    MI_U32 u32DropForUser;
    MI_U32 u32DropForDebug;
    MI_U32 u32StreamIdxErrorCnt;
    MI_U32 u32ProcDropInputPos;
    MI_U32 u32ProcDropOutputPos;
    MI_U32 u32ProcRewindFrameType;
    MI_U32 u32LastFrcNum;
    MI_U32 u32LastFrcDen;
};

typedef struct MI_VENC_IMPL_ChnRes_s MI_VENC_IMPL_ChnRes_t;

struct MI_VENC_IMPL_DevPassRes_s
{
    MI_U8 u8PassId;
    MI_BOOL bRejectCmdq;
    mi_sys_DevPassOpsInfo_t stDevPassOpsInfo;
    struct MI_VENC_IMPL_DevRes_s *pstDevRes;
};

typedef struct MI_VENC_IMPL_DevPassRes_s MI_VENC_IMPL_DevPassRes_t;

struct MI_VENC_IMPL_RgnCmdq_s
{
    MHAL_CMDQ_CmdqInterface_t *pstCmdq;
    MI_BOOL bCmdqFree;
};

typedef struct MI_VENC_IMPL_RgnCmdq_s MI_VENC_IMPL_RgnCmdq_t;

struct MI_VENC_IMPL_DevRes_s
{
    MI_BOOL bInit;
    MI_BOOL bInitMhal;
    MI_BOOL bStart;
    MI_U8 u8RequestIrqCnt;
    MI_U32 u32DevId;
    MI_SYS_DRV_HANDLE hMiDev;
    mi_venc_Dev_e aeMiDevType[3];
    MI_U32 u32MbRate;
    MI_U32 u32MaxChnNum;
    MI_VENC_IMPL_DevPassRes_t stDevPassRes;
    MI_VENC_IMPL_ChnRes_t *pastSlotChnRes[64];
    MI_VENC_IMPL_ChnRes_t *pastChnRes[64];
    struct MI_VENC_IMPL_ModRes_s *pstModRes;
    MHAL_VENC_DEV_HANDLE ahHalDev[3];
    MS_U32 au32IrqNum[3];
    MHAL_VENC_Drv_t *apstDrv[3];
    MHAL_VENC_ResolutionAlign_t astAlign[3];
    MHAL_VENC_ResolutionSpec_t astSpec[3];
    MHAL_VENC_EXTRA_CAPABILITY_t astExtraCaps[3];
    MHAL_VENC_DEV_SW_SPEC_t astSWSpec[3];
    MHAL_VENC_DevSupport_t astDevSupport[3];
    MHAL_CMDQ_CmdqInterface_t *pstCmdq;
    MHAL_VENC_ParamInt_t stParamIntCmdqBufSize;
    MI_VENC_IMPL_RgnCmdq_t stRgnCmdq[2];
    MI_VENC_Utilization_t stUtil;
    MI_VENC_Utilization_t stFps;
    struct
    {
        MI_U16 u16Fps;
        MI_U16 u16FpsFrac;
        MI_U16 au16Util[3];
        MI_U16 au16PeakUtil[3];
    } _stStat;
    MI_U32 u32IsrCnt;
    MI_U32 u32FrmDoneIsrCnt;
    MI_U32 u32BufFullIsrCnt;
    MI_U32 u32SliceDoneIsrCnt;
    MI_U32 u32FakeBufFullIsrCnt;
    MI_U32 u32RingFullIsrCnt;
    MI_U32 u32ReEncIsrCnt;
    MI_U32 u32HwTimeoutIsrCnt;
    MI_U32 u32OtherIsrCnt;
    MI_U32 u32DuringJpeResetIsrCnt;
    CamOsAtomic_t stAtomNumImiBind;
    MI_U32 u32ImiBindDevId;
    MI_U32 u32ImiBindPortId;
    CamOsAtomic_t stAtomRingMode;
    MI_U32 u32RingChnBitmap;
    MI_S32 s32CacheMmaChn;
    MI_U64 last_wakeup_event_US;
    MI_U32 u32LastResetTime;
    CamOsTimespec_t stResetTimeStart;
    CamOsTimespec_t stResetTimeEnd;
    CamOsAtomic_t stAtomTaskCnt;
    MI_BOOL bHasReset;
    MI_U8 u8MaxTaskCnt;
    MI_BOOL bProcessTimeout;
    MI_BOOL bWaitSmallReset;
    MI_U32 u32SmallResetCount;
    MI_BOOL bDevHangNoHandshakeWithVdec;
    MI_BOOL bDevHangHandshakeWithVdec;
    MI_BOOL bWaitVCodecPreReset;
    MI_BOOL bWaitBigReset;
    CamOsCondition_t MiTimeoutWaitqueue;
    MI_U32 u32BigResetCount;
    MI_U32 u32CmdqResetCount;
    MI_BOOL bWaitCmdqReset;
    MI_BOOL bRingOverflowForSubStream;
    MI_BOOL bSmallResetForSubStream;
    MI_BOOL bBigResetForSubStream;
    CamOsRtMutex_t stRtMutexLock;
    MI_VENC_IMPL_DevSramCfg_t stSramCfgInfo;
    struct CamOsListHead_t list_head_task_info_of_device;
    MI_U32 u32DevMaxWidth;
    MI_U32 u32DevMaxHeight;
    struct CamOsListHead_t list_head_cache_input_task;
    MI_BOOL bEnableCacheTask;
    MI_BOOL bStartCacheTask;
    MI_U16 u16SubChannelMaxStride;
    mi_sys_BindChnPort_t stChnPeerOutputPort;
    MI_VENC_IMPL_SubStreamIdx_e eSubStreamIdx;
};

typedef struct MI_VENC_IMPL_DevRes_s MI_VENC_IMPL_DevRes_t;

struct MI_VENC_IMPL_ModRes_s
{
    MI_U32 u32InitCnt;
    CamOsTsem_t semLock;
    MI_U32 u32InitDev[10];
    MI_VENC_IMPL_DevRes_t *pastDevRes[10];
    MI_BOOL bCreateDevInChannel[10];
    MI_BOOL bLeftOver[10];
    MI_BOOL bModuleHeld;
};

typedef struct MI_VENC_IMPL_ModRes_s MI_VENC_IMPL_ModRes_t;

struct MI_VENC_IMPL_MhalVencDevConfig_s
{
    MHAL_VENC_Drv_t *pstDrv;
    char *szName;
};

typedef struct MI_VENC_IMPL_MhalVencDevConfig_s MHAL_VENC_DevConfig_t;

struct MI_VENC_IMPL_MhalVencModuleConfig_s
{
    char *szName;
    MS_U32 u32RoiBlock;
    MHAL_VENC_IDX eCrop;
};

typedef struct MI_VENC_IMPL_MhalVencModuleConfig_s MHAL_VENC_ModuleConfig_t;

struct MI_VENC_IMPL_DevConfig_s
{
    MS_U32 u32MhalDevId;
    MI_U32 u32MbRate;
    MI_VENC_PFN_IRQ IRQ;
    void (*IsrCB)(int, void *);
    void (*ResetCB)(int, void *);
    MS_S32 (*AllocMma)(MHAL_VENC_INST_HANDLE, MS_U8 *, MS_U8 *, MS_U32, MS_PHYADDR *);
    MS_S32 (*FreeMma)(MHAL_VENC_INST_HANDLE, MS_PHYADDR);
    void *(*Map)(MS_PHYADDR, MS_U32, MS_BOOL);
    void (*Unmap)(void *);
    MS_S32 (*Flush)(void *, MS_U32);
    MS_S32 (*GetMMaHeapName)(MS_U8 *, MS_U32, MS_U32, MS_U32);
    MS_S32 (*SetMiuProtectMMa)(MS_U8 *, MS_U32 *, MS_U32, MS_BOOL);
};

typedef struct MI_VENC_IMPL_DevConfig_s MI_VENC_IMPL_DevConfig_t;

struct MI_VENC_IMPL_DbgFsGlobalInfo_s
{
    MI_S32 s32ShowAllDev;
};

typedef struct MI_VENC_IMPL_DbgFsGlobalInfo_s MI_VENC_IMPL_DbgFsGlobalInfo_t;

struct MI_VENC_IMPL_DbgFsInfo_s
{
    MI_S32 s32EnableRunShellScriptWhenHang;
    char szShellScriptAbsolutePath[128];
    MI_S32 s32EnableRecover;
    MI_S32 s32EnableShowStat;
};

typedef struct MI_VENC_IMPL_DbgFsInfo_s MI_VENC_IMPL_DbgFsInfo_t;

struct MI_VENC_IMPL_DbgFsCmd_s
{
    char *szName;
    MI_U8 u8MaxArgc;
    MI_S32 (*fpExecCmd)(MI_SYS_DEBUG_HANDLE_t, MI_U32, MI_U8, MI_U8 **, void *);
    struct MI_VENC_IMPL_DbgFsCmd_s **ppstSelf;
};

typedef struct MI_VENC_IMPL_DbgFsCmd_s MI_VENC_IMPL_DbgFsCmd_t;

struct MI_VENC_IMPL_DevItem_s
{
    MI_BOOL bEnable;
    mi_venc_Dev_e eDev;
    MI_S32 u32DevId;
};

typedef struct MI_VENC_IMPL_DevItem_s MI_VENC_IMPL_DevItem_t;

struct MI_VENC_IMPL_DevArray_s
{
    mi_sys_ChipIdx_e eChipIdx;
    MI_VENC_IMPL_DevItem_t dev[10];
};

typedef struct MI_VENC_IMPL_DevArray_s MI_VENC_IMPL_DevArray_t;

struct MI_VENC_IMPL_CacheInputTask_s
{
    struct CamOsListHead_t list_head_node_of_cache_input_task;
    MHAL_CMDQ_CmdqInterface_t *pstMHALCMDQ;
    mi_sys_ChnInputTaskInfo_t *pstInputTask;
    void *pUsrData;
};

typedef struct MI_VENC_IMPL_CacheInputTask_s MI_VENC_IMPL_CacheInputTask_t;

static inline MI_S32 _MI_VENC_IMPL_KernelRequestIrq(MI_U32 u32IrqNum, MI_VENC_PFN_IRQ pfnIsr, char *szName, void *pUserData);
static inline MI_S32 _MI_VENC_IMPL_KernelFreeIrq(MI_U32 u32IrqNum, void *pUserData);
static inline MI_BOOL _MI_VENC_IMPL_IsH26xDevice(mi_venc_DevId_e eDevId);
static inline MI_BOOL _MI_VENC_IMPL_IsJpegDevice(mi_venc_DevId_e eDevId);
static inline MI_BOOL _MI_VENC_IMPL_IsChipV3(void);
static inline MI_BOOL _MI_VENC_IMPL_IsChipV4(void);
static inline MI_BOOL _MI_VENC_IMPL_IsChipV5(void);
static inline MI_BOOL _MI_VENC_IMPL_IsChipV6(void);
static MI_BOOL _MI_VENC_IMPL_IsAfterChipV4(void);
static MI_BOOL _MI_VENC_IMPL_IsAfterChipV3(void);
static MI_BOOL _MI_VENC_IMPL_IsMiTimeout(MI_VENC_IMPL_DevRes_t *pstDevRes);
static inline MI_BOOL _MI_VENC_IMPL_IsJpegTimeout(MI_VENC_IMPL_DevRes_t *pstDevRes);
static MI_BOOL _MI_VENC_IMPL_IsHwTimeout(MI_VENC_IMPL_DevRes_t *pstDevRes);
static inline MI_S32 _MI_VENC_IMPL_CheckRcMode(MI_VENC_ChnAttr_t *pstAttr);
static inline void _MI_VENC_IMPL_ReleaseFd(MI_COMMON_PollFile_t *c);
static MI_COMMON_PollFlag_e _MI_VENC_IMPL_PollFdState(MI_COMMON_PollFile_t *c);
static void _MI_VENC_IMPL_SetPollState(MI_VENC_IMPL_ChnRes_t *pstChnRes);
static inline void _MI_VENC_IMPL_InitStatTimeIntvl(MI_VENC_IMPL_StatTimeInfo_t *pstStatTimeIntvl);
static inline void _MI_VENC_AutoUpdateStatTimeIntvl(MI_BOOL bEnable, MI_VENC_IMPL_StatTimeInfo_t *pstStatTimeIntvl);
static inline void _MI_VENC_StartRecordStatTimeIntvl(MI_BOOL bEnable, MI_VENC_IMPL_StatTimeInfo_t *pstStatTimeIntvl);
static inline void _MI_VENC_EndRecordStatTimeIntvl(MI_BOOL bEnable, MI_VENC_IMPL_StatTimeInfo_t *pstStatTimeIntvl);
static inline void _MI_VENC_IMPL_InitFlowStatTimeIntvl(MI_VENC_IMPL_ChnRes_t *pstChnRes);
static inline const char *_MI_VENC_IMPL_GetFlowNameById(MI_VENC_IMPL_FlowId_e eFlowId);
static MS_S32 _MI_VENC_IMPL_DumpInputBufIfOutputRaised(MI_VENC_IMPL_ChnRes_t *pstChnRes, MHAL_VENC_EncResult_t *pstEncResult);
static MI_S32 _MI_VENC_IMPL_DumpInputBuf(MI_VENC_IMPL_ChnRes_t *pstChnRes);
static MI_S32 _MI_VENC_IMPL_DumpOutputBuf(MI_VENC_IMPL_ChnRes_t *pstChnRes, void *pVir, MI_U32 u32Size);
static MI_S32 _MI_VENC_IMPL_DumpCustMap(MI_VENC_IMPL_ChnRes_t *pstChnRes);
static void _MI_VENC_IMPL_ReportDevFps(MI_VENC_Utilization_t *pstUtil, void *pUser);
static void _MI_VENC_IMPL_ReportChnFps(MI_VENC_Utilization_t *pstUtil, void *pUser);
static void _MI_VENC_IMPL_ReportDevUtil(MI_VENC_Utilization_t *pstUtil, void *pUser);
MS_S32 MI_VENC_IMPL_InsertAntiTamperData(MI_VENC_IMPL_ChnRes_t *pstChnRes);
static MI_S32 _MI_VENC_IMPL_TransSysInputTaskToCommonBufferInfo(mi_sys_ChnInputTaskInfo_t *pstInputTask, MI_VENC_IMPL_CommonBufInfo_t *pstInputBufInfo, MI_VENC_IMPL_ChnRes_t *pstChnRes);
static inline MS_S32 _MI_VENC_IMPL_InsertUserData(MI_VENC_IMPL_ChnRes_t *pstChnRes);
static MI_S32 _MI_VENC_IMPL_ConvertRc(MI_VENC_IMPL_ChnRes_t *pstChnRes, MI_VENC_RcAttr_t *pstMiRc, MHAL_VENC_RcInfo_t *pstMhalRc);
static MI_S32 _MI_VENC_IMPL_GetRcIdx(MI_VENC_RcAttr_t *pstMiRc, MHAL_VENC_Idx_e *peMhalIdx);
static MI_S32 _MI_VENC_IMPL_UpdateUbrParam(MI_VENC_IMPL_ChnRes_t *pstChnRes, MHAL_VENC_InOutBuf_t *pstEncBufs);
static MI_S32 _MI_VENC_IMPL_SetMhalMaxResolution(MI_VENC_IMPL_ChnRes_t *pstChnRes, MI_VENC_ChnAttr_t *pstAttr);
static MI_S32 _MI_VENC_IMPL_SetProfile(MI_VENC_IMPL_ChnRes_t *pstChnRes, MI_VENC_ChnAttr_t *pstAttr);
static MI_S32 _MI_VENC_IMPL_UpdateRecordMinAllocSize(MI_VENC_IMPL_ChnRes_t *pstChnRes, MI_VENC_IMPL_TaskInfo_t *pstTaskInfo, MI_BOOL bIFrame);
static MI_S32 _MI_VENC_IMPL_SetRestartInterval(MI_VENC_IMPL_ChnRes_t *pstChnRes, MI_VENC_ChnAttr_t *pstAttr);
static inline MI_S32 _MI_VENC_IMPL_SetSadConfig(MI_VENC_IMPL_ChnRes_t *pstChnRes);
static MI_S32 _MI_VENC_IMPL_ConfigVeAttr(MI_VENC_IMPL_ChnRes_t *pstChnRes, MI_VENC_ChnAttr_t *pstAttr);
static MI_S32 _MI_VENC_IMPL_ConfigRcAttr(MI_VENC_IMPL_ChnRes_t *pstChnRes, MI_VENC_ChnAttr_t *pstAttr);
static MI_S32 _MI_VENC_IMPL_ConfigInstance(MI_VENC_IMPL_ChnRes_t *pstChnRes, MI_VENC_ChnAttr_t *pstAttr);
static inline MI_S32 _MI_VENC_IMPL_CalChnStdBufsize(MI_VENC_IMPL_ChnRes_t *pstChnRes, MI_U32 *pu32BufSize);
static inline MI_S32 _MI_VENC_IMPL_CalChnBufsize(MI_VENC_IMPL_ChnRes_t *pstChnRes);
static inline MI_S32 _MI_VENC_IMPL_CalcMinAllocSize(MI_VENC_IMPL_ChnRes_t *pstChnRes, MI_U32 *pu32MinAllocSize);
static MI_S32 _MI_VENC_IMPL_FreeCustMap(MI_VENC_IMPL_ChnRes_t *pstChnRes);
static MI_S32 _MI_VENC_IMPL_FreeChnMemory(MI_VENC_IMPL_ChnRes_t *pstChnRes);
static inline MI_S32 _MI_VENC_IMPL_FreeRingPool(MI_VENC_IMPL_ChnRes_t *pstChnRes);
static MI_S32 _MI_VENC_IMPL_CreateRingPool(MI_VENC_IMPL_ChnRes_t *pstChnRes);
static MI_S32 _MI_VENC_IMPL_AllocBuf(MI_VENC_IMPL_ChnRes_t *pstChnRes);
static inline MI_S32 _MI_VENC_IMPL_CreateMemCmdq(MI_VENC_IMPL_DevRes_t *pstDevRes);
static inline MI_S32 _MI_VENC_IMPL_DestroyMemCmdq(MI_VENC_IMPL_DevRes_t *pstDevRes);
static MI_S32 _MI_VENC_IMPL_SetVui(MI_VENC_IMPL_ChnRes_t *pstChnRes);
static inline MI_S32 _MI_VENC_IMPL_SetRefParam(MI_VENC_IMPL_ChnRes_t *pstChnRes, MI_VENC_ParamRef_t *pstRefParam);
static MI_S32 _MI_VENC_IMPL_SetRcParam(MI_VENC_IMPL_ChnRes_t *pstChnRes, MI_VENC_RcParam_t *pstRcParam);
static MI_S32 _MI_VENC_IMPL_SetJpegParam(MI_VENC_IMPL_ChnRes_t *pstChnRes, MI_VENC_ParamJpeg_t *pstJpegParam);
static inline MI_S32 _MI_VENC_IMPL_EnableIdr(MI_VENC_IMPL_ChnRes_t *pstChnRes);
static inline MI_S32 _MI_VENC_IMPL_EnableSliceIrq(MI_VENC_IMPL_ChnRes_t *pstChnRes);
static MI_S32 _MI_VENC_IMPL_SetRoiCfg(MI_VENC_IMPL_ChnRes_t *pstChnRes, MI_U32 u32Index);
static inline MI_S32 _MI_VENC_IMPL_SetCustomMap(MI_VENC_IMPL_ChnRes_t *pstChnRes);
static inline MI_S32 _MI_VENC_IMPL_SetCrop(MI_VENC_IMPL_ChnRes_t *pstChnRes);
static MI_S32 _MI_VENC_IMPL_SetInputCompressMode(MI_VENC_IMPL_ChnRes_t *pstChnRes);
static inline MI_S32 _MI_VENC_IMPL_SetIntraFresh(MI_VENC_IMPL_ChnRes_t *pstChnRes);
static inline MI_S32 _MI_VENC_IMPL_SetSliceSplit(MI_VENC_IMPL_ChnRes_t *pstChnRes);
static MI_S32 _MI_VENC_IMPL_SetChnConfig(MI_VENC_IMPL_ChnRes_t *pstChnRes);
static MI_S32 _MI_VENC_IMPL_GetResolution(MI_VENC_ChnAttr_t *pstAttr, MI_U32 *pu32PicWidth, MI_U32 *pu32PicHeight);
static inline MI_S32 _MI_VENC_IMPL_SetResolution(MI_VENC_ChnAttr_t *pstAttr, MI_U32 u32PicWidth, MI_U32 u32PicHeight);
static MI_S32 _MI_VENC_IMPL_GetMaxResolution(MI_VENC_ChnAttr_t *pstAttr, MI_U32 *pu32PicWidth, MI_U32 *pu32PicHeight);
static inline MI_U32 _MI_VENC_IMPL_GetMaxAlignWidth(MI_U32 u32Width, mi_venc_Dev_e eDevType, MI_VENC_IMPL_DevRes_t *pstDevRes, MI_BOOL bNeedAlign);
static inline MI_U32 _MI_VENC_IMPL_GetMaxAlignHeight(MI_U32 u32Height, mi_venc_Dev_e eDevType, MI_VENC_IMPL_DevRes_t *pstDevRes, MI_BOOL bNeedAlign);
static MI_S32 _MI_VENC_IMPL_GetMhalResolution(MI_VENC_IMPL_ChnRes_t *pstChnRes, MI_U32 *pu32PicWidth, MI_U32 *pu32PicHeight);
static inline void _MI_VENC_IMPL_ProcessTaskDone(MI_VENC_IMPL_ChnRes_t *pstChnRes, mi_sys_ChnInputTaskInfo_t *pstInputTask, MHAL_VENC_EncResult_t *pstEncResult);
static MI_S32 _MI_VENC_IMPL_VerifyFps(MI_VENC_ChnAttr_t *pstAttr, MI_U32 *pu32FrmRateNum, MI_U32 *pu32FrmRateDen);
static inline void _MI_VENC_IMPL_CalcChnMbRate(MI_VENC_IMPL_ChnRes_t *pstChnRes, MI_VENC_ChnAttr_t *pstAttr);
static MI_S32 _MI_VENC_IMPL_ValidateResolution(MI_VENC_ChnAttr_t *pstAttr, MI_VENC_IMPL_ChnRes_t *pstChnRes);
static inline MI_S32 _MI_VENC_IMPL_ValidBufferSize(MI_VENC_IMPL_ChnRes_t *pstChnRes, mi_sys_ChnInputTaskInfo_t *pstInputTask);
static inline MI_S32 _MI_VENC_IMPL_ValidBufferSizeRealtimeMode(MI_VENC_IMPL_ChnRes_t *pstChnRes, mi_sys_ChnInputTaskInfo_t *pstInputTask);
static inline MI_S32 _MI_VENC_IMPL_ClearRoiAttrIfResChange(MI_U32 u32OriWidth, MI_U32 u32OriHeight, MI_VENC_IMPL_ChnRes_t *pstChnRes);
static inline MI_S32 _MI_VENC_IMPL_UpdateResolution(MI_VENC_IMPL_ChnRes_t *pstChnRes, MI_U16 u16Width, MI_U16 u16Height);
static inline MI_S32 _MI_VENC_IMPL_ConfigureEarlyTerminate(MI_VENC_IMPL_ChnRes_t *pstChnRes, MI_BOOL bEnable);
static MI_S32 _MI_VENC_IMPL_GetRoiCfg(MI_VENC_IMPL_ChnRes_t *pstChnRes, MHAL_VENC_RoiMode_e eRoiMode, MHAL_VENC_RoiCfg_t *pstMhalRoiCfg);
static inline MI_S32 _MI_VENC_IMPL_RestoreChn(MI_VENC_IMPL_ChnRes_t *pstChnRes);
static inline MI_S32 _MI_VENC_IMPL_IsFrameLost(MI_VENC_IMPL_ChnRes_t *pstChnRes, MHAL_VENC_EncResult_t *pstEncResult);
static inline MI_BOOL _MI_VENC_IMPL_IsSuperFrame(MI_VENC_IMPL_ChnRes_t *pstChnRes, MHAL_VENC_EncResult_t *pstEncResult);
static inline MI_S32 _MI_VENC_IMPL_AbortFrame(MI_VENC_IMPL_ChnRes_t *pstChnRes, MHAL_VENC_EncResult_t *pstEncResult, MI_BOOL *bReencode);
static MI_S32 _MI_VENC_IMPL_SetRefMemRingMode(MI_VENC_IMPL_ChnRes_t *pstChnRes, MI_BOOL bEnable);
static inline void _MI_VENC_IMPL_ResetChnRes(MI_VENC_IMPL_ChnRes_t *pstChnRes);
static inline MI_BOOL _MI_VENC_IMPL_IsInputFrameMode(MI_VENC_InputSrcBufferMode_e eInputSrcBufferMode);
static inline MI_BOOL _MI_VENC_IMPL_IsInputRingBufMode(MI_VENC_InputSrcBufferMode_e eInputSrcBufferMode);
static inline MI_BOOL _MI_VENC_IMPL_IsInputHwAutoSyncMode(MI_VENC_InputSrcBufferMode_e eInputSrcBufferMode);
static inline MI_BOOL _MI_VENC_IMPL_IsInputUnifiedBufMode(MI_VENC_InputSrcBufferMode_e eInputSrcBufferMode);
static inline MI_BOOL _MI_VENC_IMPL_CoherenceCheckRingMode(MI_U32 u32PicHDivideRingH, MI_VENC_InputSrcBufferMode_e eInputSrcBufferMode);
static inline MHAL_VENC_RingBufferMode_e _MI_VENC_IMPL_MapInputRingModeMi2Mhal(MI_VENC_InputSrcBufferMode_e eInputSrcBufferMode);
static inline MI_S32 _MI_VENC_IMPL_SetInputPortSideBindMsg(MI_VENC_IMPL_ChnRes_t *pstChnRes);
static MI_S32 _MI_VENC_IMPL_SetInputPortBufExtConf(MI_VENC_IMPL_ChnRes_t *pstChnRes);
static void _MI_VENC_IMPL_WorkerThreadTimeoutMonitor(void *data);
static inline MI_VENC_IMPL_DevRes_t *_MI_VENC_IMPL_AllocDevResHandle(MI_VENC_DEV VeDev);
static inline MI_VENC_IMPL_DevRes_t *_MI_VENC_IMPL_GetDevResHandle(MI_VENC_DEV VeDev);
static inline MI_S32 _MI_VENC_IMPL_FreeDevResHandle(MI_VENC_DEV VeDev);
static inline void _MI_VENC_IMPL_InitChnOsRes(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn);
static inline void _MI_VENC_IMPL_DeInitChnOsRes(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn);
static inline MI_VENC_IMPL_ChnRes_t *_MI_VENC_IMPL_AllocChnResHandle(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn);
static inline MI_S32 _MI_VENC_IMPL_FreeChnResHandle(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn);
static inline MI_VENC_IMPL_ChnRes_t *_MI_VENC_IMPL_GetChnResHandle(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn);
static MI_S32 _MI_VENC_IMPL_FindChnIdByInOutAddr(MI_VENC_IMPL_DevRes_t *pstDevRes, MS_U64 phyCurrInBuf, MS_U64 phyCurrOutBuf);
static MI_VENC_IMPL_TaskInfo_t *_MI_VENC_IMPL_FindTaskInfoByInOutAddr(MI_VENC_IMPL_ChnRes_t *pstChnRes, MS_U64 phyCurrInBuf, MS_U64 phyCurrOutBuf);
static MI_S32 _MI_VENC_IMPL_FindChnByInstHandle(mi_venc_DevId_e eDevId, MHAL_VENC_INST_HANDLE hInst);
static void _MI_VENC_IMPL_ReleaseRingPoolRecords(MI_VENC_IMPL_ChnRes_t *pstChnRes);
static void _MI_VENC_IMPL_StreamOnAllChannel(MI_VENC_IMPL_DevRes_t *pstDevRes);
static void _MI_VENC_IMPL_StreamOffAllChannel(MI_VENC_IMPL_DevRes_t *pstDevRes);
static MI_VENC_IMPL_TaskInfo_t *_MI_VENC_IMPL_GetFreeTaskInfo(MI_VENC_IMPL_ChnRes_t *pstChnRes);
static inline void _MI_VENC_IMPL_PutTaskInfo(MI_VENC_IMPL_ChnRes_t *pstChnRes, MI_VENC_IMPL_TaskInfo_t *pstTaskInfo);
static inline void _MI_VENC_IMPL_AddTaskInfo(MI_VENC_IMPL_ChnRes_t *pstChnRes, MI_VENC_IMPL_TaskInfo_t *pstTaskInfo);
static inline void _MI_VENC_IMPL_PrintIsrInfo(MI_VENC_IMPL_DevRes_t *pstDevRes, MI_VENC_IMPL_ChnRes_t *pstChnRes);
static inline void _MI_VENC_IMPL_AllocSmoothWindowInfo(MI_VENC_IMPL_SmoothWindowInfo_t *pstSmoothWindowInfo, MI_U8 u8SmoothWindowMaxCnt);
static inline void _MI_VENC_IMPL_FreeSmoothWindowInfo(MI_VENC_IMPL_SmoothWindowInfo_t *pstSmoothWindowInfo);
static void _MI_VENC_IMPL_AppendSmoothWindowValue(MI_VENC_IMPL_SmoothWindowInfo_t *pstSmoothWindowInfo, MI_U32 u32Value);
static inline void _MI_VENC_IMPL_EncodeTimeInit(MI_VENC_IMPL_ChnRes_t *pstChnRes);
static inline void _MI_VENC_IMPL_EncodeTimeDeinit(MI_VENC_IMPL_ChnRes_t *pstChnRes);
static inline void _MI_VENC_IMPL_EncodeTimeRecordStart(MI_VENC_IMPL_TaskInfo_t *pstTaskInfo);
static inline void _MI_VENC_IMPL_EncodeTimeRecordEnd(MI_VENC_IMPL_TaskInfo_t *pstTaskInfo);
static inline MI_U32 _MI_VENC_IMPL_GetSmoothEncodeTime(MI_VENC_IMPL_TaskInfo_t *pstTaskInfo);
static inline void _MI_VENC_IMPL_RingPoolAllocMinBufferInit(MI_VENC_IMPL_ChnRes_t *pstChnRes);
static inline void _MI_VENC_IMPL_RingPoolAllocMinBufferDeinit(MI_VENC_IMPL_ChnRes_t *pstChnRes);
static inline void _MI_VENC_IMPL_UpdateRingPoolMinAllocBufferSize(MI_VENC_IMPL_TaskInfo_t *pstTaskInfo, MI_U32 u32RingPoolMinAllocSize);
static inline MI_U32 _MI_VENC_IMPL_GetRingPoolMinAllocBufferSize(MI_VENC_IMPL_TaskInfo_t *pstTaskInfo);
static inline void _MI_VENC_IMPL_RingPoolAllocIFrameMinBufferInit(MI_VENC_IMPL_ChnRes_t *pstChnRes);
static inline void _MI_VENC_IMPL_RingPoolAllocIFrameMinBufferDeinit(MI_VENC_IMPL_ChnRes_t *pstChnRes);
static inline void _MI_VENC_IMPL_UpdateRingPoolIFrameMinAllocBufferSize(MI_VENC_IMPL_TaskInfo_t *pstTaskInfo, MI_U32 u32RingPoolMinAllocSize);
static inline MI_U32 _MI_VENC_IMPL_GetRingPoolIFrameMinAllocBufferSize(MI_VENC_IMPL_TaskInfo_t *pstTaskInfo);
static inline void _MI_VENC_IMPL_UpdateForceResetFrameCount(MI_VENC_IMPL_ChnRes_t *pstChnRes);
static inline MI_BOOL _MI_VENC_IMPL_NeedForceReset(MI_VENC_IMPL_ChnRes_t *pstChnRes);
static inline void _MI_VENC_IMPL_ShowOutInfo(MI_VENC_IMPL_ChnRes_t *pstChnRes);
static inline MI_S32 _MI_VENC_IMPL_PreResetCodec(MI_VENC_IMPL_DevRes_t *pstDevRes);
static inline MI_S32 _MI_VENC_IMPL_CheckYuvOutputBufSize(MI_VENC_IMPL_ChnRes_t *pstChnRes, MI_SYS_BufInfo_t *pstBufInfo);
static inline void _MI_VENC_IMPL_AllocateRgnCmdq(MI_VENC_IMPL_ChnRes_t *pstChnRes, MI_BOOL bStatus);
static inline MI_S32 _MI_VENC_IMPL_CheckChnAttr(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn, MI_VENC_ChnAttr_t *pstAttr);
static MI_S32 _MI_VENC_IMPL_GetRgnSrcId(MI_VENC_IMPL_DevRes_t *pstDevRes);
static inline MI_S32 _MI_VENC_IMPL_GetGopEncMode(MI_VENC_IMPL_ChnRes_t *pstChnRes);
static inline MI_S32 _MI_VENC_IMPL_RgnNotifyFrameDone(MI_VENC_IMPL_ChnRes_t *pstChnRes, mi_sys_ChnInputTaskInfo_t *pstInputTask);
static inline MI_S32 _MI_VENC_IMPL_SetDynamicAttr(MI_VENC_IMPL_ChnRes_t *pstChnRes);
static MI_S32 _MI_VENC_IMPL_ConfigFrcPort(MI_VENC_IMPL_ChnRes_t *pstChnRes, MI_U32 u32UserFrcNum, MI_U32 u32UserFrcDen);
static inline MI_S32 _MI_VENC_IMPL_UpdateUserAttr(MI_VENC_ChnAttr_t *pstChnAttr, MI_VENC_UserRcChnAttr_t *pstUserAttr);
static MI_S32 _MI_VENC_IMPL_ExecUserRcFunc(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn, MI_VENC_IMPL_ChnRes_t *pstChnRes);
static MI_VENC_Irqreturn_t _MI_VENC_IMPL_IsrJpeg0(INT_IRQ irq, void *data);
MI_S32 MI_VENC_IMPL_HandleIsr(MI_VENC_IMPL_DevRes_t *pstDevRes, mi_venc_Dev_e eDevType, MHAL_VENC_EncStatus_t *pEngStatus);
static inline MI_VENC_Irqreturn_t _MI_VENC_IMPL_IpIsr(INT_IRQ irq, void *data, MI_U32 u32DevId);
static inline void _MI_VENC_IMPL_ResetCb(int irq, void *data, MI_U32 u32DevId);
static void _MI_VENC_IMPL_ResetCbH26x0(int irq, void *data);
MI_S32 MI_VENC_IMPL_VencCodecIsrHandle(MI_VENC_IMPL_DevRes_t *pstDevRes, mi_venc_Dev_e eDevType, MHAL_VENC_Status_t *pEngStatus);
static void _MI_VENC_IMPL_IsrCbH26x0(int irq, void *data);
void _MI_VENC_IMPL_SetDevStreamIdx(MI_VENC_IMPL_ChnRes_t *pstChnRes);
static inline void _MI_VENC_IMPL_VCodecIsr(int irq, void *data, MI_U32 u32DevId);
static mi_sys_TaskPrepareRes_e _MI_VENC_IMPL_OnPreProcessInputTask(MHAL_CMDQ_CmdqInterface_t *pstMHALCMDQ, mi_sys_ChnInputTaskInfo_t *pstInputTask, mi_sys_ChnTaskOutBufConfig_t *pstBufConfig, void *pUsrData);
static mi_sys_TaskStatus_e _MI_VENC_IMPL_EnqueueInputTask(MHAL_CMDQ_CmdqInterface_t *pstMHALCMDQ, mi_sys_ChnInputTaskInfo_t *pstInputTask, mi_sys_ChnOutputTaskInfo_t *pstOutputTask, void *pUsrData);
static MI_S32 _MI_VENC_IMPL_BarrierInputTask(MHAL_CMDQ_CmdqInterface_t *pstMHALCMDQ, mi_sys_ChnInputTaskInfo_t *pstInputTask, mi_sys_ChnOutputTaskInfo_t *pstOutputTask, void *pUsrData);
static mi_sys_TaskStatus_e _MI_VENC_IMPL_CheckInputTaskStatus(MHAL_CMDQ_CmdqInterface_t *pstMHALCMDQ, mi_sys_ChnInputTaskInfo_t *pstInputTask, MI_U32 u32MillsecAfterTaskEnqueued, void *pUsrData);
static mi_sys_TaskStatus_e _MI_VENC_IMPL_DequeueInputTask(MHAL_CMDQ_CmdqInterface_t *pstMHALCMDQ, mi_sys_ChnInputTaskInfo_t *pstInputTask, void *pUsrData);
static mi_sys_TaskStatus_e _MI_VENC_IMPL_CheckOutputTaskStatus(MHAL_CMDQ_CmdqInterface_t *pstMHALCMDQ, mi_sys_ChnOutputTaskInfo_t *pstOutputTask, MI_U32 u32MillsecAfterTaskEnqueued, void *pUsrData);
static inline mi_sys_TaskStatus_e _MI_VENC_IMPL_DequeueOutputTask(MHAL_CMDQ_CmdqInterface_t *pstMHALCMDQ, mi_sys_ChnOutputTaskInfo_t *pstOutputTask, void *pUsrData);
MI_BOOL MI_VENC_IMPL_NeedIndividualWorkThread(MI_SYS_DRV_HANDLE hDrvHandle, MI_U32 *pu32DummySyncRegAddr, void *pUsrData);
static MI_S32 _MI_VENC_IMPL_OnGetInputPortBindCapability(MI_SYS_DRV_HANDLE hDrvHandle, mi_sys_BindChnPort_t *pstChnCurInputPort, mi_sys_BindChnPort_t *pstChnPeerOutputPort, mi_sys_PortBindCaps_t *pstPortBindCaps, void *pUsrData);
MI_S32 MI_VENC_IMPL_OnGetOutputPortBindCapability(MI_SYS_DRV_HANDLE hDrvHandle, mi_sys_BindChnPort_t *pstChnCurOutputPort, mi_sys_BindChnPort_t *pstChnPeerInputPort, mi_sys_PortBindCaps_t *pstPortBindCaps, void *pUsrData);
MI_S32 MI_VENC_IMPL_OnBindInputPort(MI_SYS_DRV_HANDLE hDrvHandle, mi_sys_BindChnPort_t *pstChnCurInputPort, mi_sys_BindChnPort_t *pstChnPeerOutputPort, mi_sys_BindSetting_t *pstBindSetting, void *pUsrData);
MI_S32 MI_VENC_IMPL_OnUnBindInputPortPost(MI_SYS_DRV_HANDLE hDrvHandle, mi_sys_BindChnPort_t *pstChnCurInputPort, mi_sys_BindChnPort_t *pstChnPeerOutputPort, void *pUsrData);
MI_S32 MI_VENC_IMPL_OnBindOutputPort(MI_SYS_DRV_HANDLE hDrvHandle, mi_sys_BindChnPort_t *pstChnCurOutputPort, mi_sys_BindChnPort_t *pstChnPeerInputPort, mi_sys_BindSetting_t *pstBindSetting, void *pUsrData);
MI_S32 MI_VENC_IMPL_OnUnBindOutputPort(MI_SYS_DRV_HANDLE hDrvHandle, mi_sys_BindChnPort_t *pstChnCurOutputPort, mi_sys_BindChnPort_t *pstChnPeerInputPort, void *pUsrData);
MI_U32 MI_VENC_IMPL_OnInputPortFrcChanged(MI_SYS_DRV_HANDLE hDrvHandle, mi_sys_BindChnPort_t *pstChnCurInputPort, mi_sys_FrameRate_t *pstFRC);
MI_BOOL MI_VENC_IMPL_RejectCmdq(MI_SYS_DRV_HANDLE hDrvHandle, MI_U32 u32PassId, MI_U32 *pu32CmdqSize, void *pUsrData);
MI_U32 MI_VENC_IMPL_ResetDevPass(MI_SYS_DRV_HANDLE hDrvHandle, struct MHAL_CMDQ_CmdqInterface_s *pstMHALCMDQ, void *pUsrData);
static MI_S32 _MI_VENC_IMPL_OnDumpDevAttr(MI_SYS_DEBUG_HANDLE_t handle, MI_U32 u32DevId, void *pUsrData);
static MI_S32 _MI_VENC_IMPL_OnDumpChannelAttr(MI_SYS_DEBUG_HANDLE_t handle, MI_U32 u32DevId, void *pUsrData);
static MI_S32 _MI_VENC_IMPL_OnDumpInputPortAttr(MI_SYS_DEBUG_HANDLE_t handle, MI_U32 u32DevId, void *pUsrData);
static MI_S32 _MI_VENC_IMPL_OnDumpOutPortAttr(MI_SYS_DEBUG_HANDLE_t handle, MI_U32 u32DevId, void *pUsrData);
static MI_BOOL _MI_VENC_IMPL_IsHelp(MI_U8 *szArg1);
static inline MI_S32 _MI_VENC_IMPL_ProcDbgfsInt(MI_SYS_DEBUG_HANDLE_t handle, MI_U32 u32DevId, MI_U8 argc, MI_U8 **argv, MI_VENC_IMPL_DbgFsCmd_t *const pstDbgFsCmd, MI_S32 *ps32Value, MI_S32 s32Min, MI_S32 s32Max, char *szHelp);
static MI_S32 _MI_VENC_IMPL_ProcDumpIn(MI_SYS_DEBUG_HANDLE_t handle, MI_U32 u32DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData);
static MI_S32 _MI_VENC_IMPL_ProcDumpOut(MI_SYS_DEBUG_HANDLE_t handle, MI_U32 u32DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData);
static MI_S32 _MI_VENC_IMPL_ProcDumpInBig(MI_SYS_DEBUG_HANDLE_t handle, MI_U32 u32DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData);
static MI_S32 _MI_VENC_IMPL_ProcDumpDram(MI_SYS_DEBUG_HANDLE_t handle, MI_U32 u32DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData);
static MI_S32 _MI_VENC_IMPL_ProcDumpCustMap(MI_SYS_DEBUG_HANDLE_t handle, MI_U32 u32DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData);
static MI_S32 _MI_VENC_IMPL_ProcDropOut(MI_SYS_DEBUG_HANDLE_t handle, MI_U32 u32DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData);
static MI_S32 _MI_VENC_IMPL_ProcDropIn(MI_SYS_DEBUG_HANDLE_t handle, MI_U32 u32DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData);
static MI_S32 _MI_VENC_IMPL_ProcDbgSupFrm(MI_SYS_DEBUG_HANDLE_t handle, MI_U32 u32DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData);
static MI_S32 _MI_VENC_IMPL_ProcDbgFrmLost(MI_SYS_DEBUG_HANDLE_t handle, MI_U32 u32DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData);
static MI_S32 _MI_VENC_IMPL_ProcDbgGetStream(MI_SYS_DEBUG_HANDLE_t handle, MI_U32 u32DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData);
static MI_S32 _MI_VENC_IMPL_ProcSetSrchWin(MI_SYS_DEBUG_HANDLE_t handle, MI_U32 u32DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData);
static inline MI_S32 _MI_VENC_IMPL_ProcEnableRunSh(MI_SYS_DEBUG_HANDLE_t handle, MI_U32 u32DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData);
static inline MI_S32 _MI_VENC_IMPL_ProcEnableRecover(MI_SYS_DEBUG_HANDLE_t handle, MI_U32 u32DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData);
static MI_S32 _MI_VENC_IMPL_ProcForceReset(MI_SYS_DEBUG_HANDLE_t handle, MI_U32 u32DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData);
static MI_S32 _MI_VENC_IMPL_ProcUseRingRef(MI_SYS_DEBUG_HANDLE_t handle, MI_U32 u32DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData);
static MI_S32 _MI_VENC_IMPL_ProcCacheTask(MI_SYS_DEBUG_HANDLE_t handle, MI_U32 u32DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData);
static MI_S32 _MI_VENC_IMPL_ProcShowAll(MI_SYS_DEBUG_HANDLE_t handle, MI_U32 u32DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData);
static MI_S32 _MI_VENC_IMPL_ProcFrameCnt(MI_SYS_DEBUG_HANDLE_t handle, MI_U32 u32DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData);
static MI_S32 _MI_VENC_IMPL_ProcShowOutInfo(MI_SYS_DEBUG_HANDLE_t handle, MI_U32 u32DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData);
static MI_S32 _MI_VENC_IMPL_DebugSedInfo(MI_SYS_DEBUG_HANDLE_t handle, MI_U32 u32DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData);
static MI_S32 _MI_VENC_IMPL_DebugSramInfo(MI_SYS_DEBUG_HANDLE_t handle, MI_U32 u32DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData);
static MI_S32 _MI_VENC_IMPL_ProcFlowStat(MI_SYS_DEBUG_HANDLE_t handle, MI_U32 u32DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData);
static inline MI_S32 _MI_VENC_IMPL_ProcDebugMode(MI_SYS_DEBUG_HANDLE_t handle, MI_U32 u32DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData);
static MI_S32 _MI_VENC_IMPL_OnHelp(MI_SYS_DEBUG_HANDLE_t handle, MI_U32 u32DevId, void *pUsrData);
static MI_S32 _MI_VENC_IMPL_OnExecCmd(MI_SYS_DEBUG_HANDLE_t handle, MI_U32 u32DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData);
static inline mi_venc_Dev_e _MI_VENC_IMPL_MappingModType(MI_VENC_ModType_e eModType);
static inline const char *_MI_VENC_IMPL_ActionName(MI_VENC_IMPL_CHNOPS_e eOps);
static inline void _MI_VENC_IMPL_InitStatTimeInfo(MI_VENC_IMPL_ChnRes_t *pstChnRes);
static inline void _MI_VENC_IMPL_UpdateStatTimeInfo(MI_VENC_IMPL_StatTimeInfo_t *pstStatTimeInfo, MI_U32 u32PipelinelatencyInUS);
void MI_VENC_IMPL_UpdateStatTimeInfo(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn, MI_VENC_IMPL_CHNOPS_e eOps, MI_U32 u32PipelinelatencyInUS);
static inline MI_S32 _MI_VENC_IMPL_RequestIrq(MI_VENC_IMPL_DevRes_t *pstDevRes, mi_venc_Dev_e eDevType);
static inline MS_S32 _MI_VENC_IMPL_MiSysAlloc(MHAL_VENC_INST_HANDLE hInst, MS_U8 *pu8MMAHeapName, MS_U8 *pu8Name, MS_U32 u32Size, MS_PHYADDR *phyAddr);
static inline MS_S32 _MI_VENC_IMPL_MiSysFree(MHAL_VENC_INST_HANDLE hInst, MS_PHYADDR phyAddr);
static void *_MI_VENC_IMPL_MiSysMap(MS_PHYADDR u64PhyAddr, MS_U32 u32Size, MS_BOOL bCache);
static inline void _MI_VENC_IMPL_MiSysUnMap(void *pVirtAddr);
static inline MS_S32 _MI_VENC_IMPL_MiSysVFlushInvCache(void *pVirtAddr, MI_U32 u32Size);
static inline MS_S32 _MI_VENC_IMPL_MiSysGetModuleMMaHeapName(MS_U8 *pu8MmaHeapName, MS_U32 u32BufferSize, MHAL_VENC_HEAP_TYPE_e eHeapType, MI_U32 u32MmaSize);
static MS_S32 _MI_VENC_IMPL_MiSysSetMiuProtectMMa(MS_U8 *pu8MmaHeapName, MS_U32 *pu32ProtectId, MS_U32 u32ClientIdNum, MS_BOOL bEnable);
static MI_S32 _MI_VENC_IMPL_OnConfigSramBuf(MI_SYS_DRV_HANDLE hDrvHandle, MI_U32 u32DevId, MI_BOOL *pbNeedSram, MI_U32 *pu32SramSize, MI_BOOL *pUsePreDevBuf);
MI_BOOL MI_VENC_IMPL_AllowPreemptionSram(MI_SYS_DRV_HANDLE hDrvHandle, MI_U32 u32DevId);
static inline MI_S32 _MI_VENC_IMPL_CreateMiDevice(MI_U32 u32DevId, mi_venc_Dev_e eDevType);
static MI_S32 _MI_VENC_IMPL_CreateMhalDevice(MI_U32 u32DevId, mi_venc_Dev_e eDevType);
static inline MI_S32 _MI_VENC_IMPL_CreateDevice(MI_VENC_DEV VeDev);
static inline void _MI_VENC_IMPL_InitModRes(void);
void MI_VENC_ModParam_Init(void);
void MI_VENC_IMPL_Insmod(void);
void MI_VENC_IMPL_Rmmod(void);
void MI_VENC_IMPL_Init(void);
static inline MI_S32 _MI_VENC_IMPL_StopMiDevice(MI_U32 u32DevId, MI_BOOL bBlock);
static inline MI_S32 _MI_VENC_IMPL_DestroyMiDevice(MI_U32 u32DevId);
static inline MI_S32 _MI_VENC_IMPL_DestroyMhalDevice(MI_U32 u32DevId, mi_venc_Dev_e eDevType);
static MI_S32 _MI_VENC_IMPL_DestroyDevice(MI_VENC_DEV VeDev, MI_BOOL bBlock);
static inline MI_S32 _MI_VENC_IMPL_DeinitDevInChannel(MI_U32 u32DevId);
void MI_VENC_IMPL_DeInit(void);
static inline MS_S32 _MI_VENC_IMPL_MhalVencCreateDevice(MI_VENC_IMPL_DevRes_t *pstDevRes, mi_venc_Dev_e eDevType, MHAL_VENC_DEV_HANDLE *phDev);
static MS_S32 _MI_VENC_IMPL_MhalVencDestroyDevice(MI_VENC_IMPL_DevRes_t *pstDevRes, mi_venc_Dev_e eDevType);
static MS_S32 _MI_VENC_IMPL_MhalVencSetDevConfig(MI_VENC_IMPL_DevRes_t *pstDevRes, mi_venc_Dev_e eDevType, MHAL_VENC_IDX eIdx, MHAL_VENC_Param_t *pstParam);
static MS_S32 _MI_VENC_IMPL_MhalVencGetDevConfig(MI_VENC_IMPL_DevRes_t *pstDevRes, mi_venc_Dev_e eDevType, MHAL_VENC_IDX eIdx, MHAL_VENC_Param_t *pstParam);
static inline MS_S32 _MI_VENC_IMPL_MhalVencCreateInstance(MI_VENC_IMPL_DevRes_t *pstDevRes, mi_venc_Dev_e eDevType, MHAL_VENC_INST_HANDLE *phInst);
static MS_S32 _MI_VENC_IMPL_MhalVencDestroyInstance(MI_VENC_IMPL_ChnRes_t *pstChnRes);
static inline MS_S32 _MI_VENC_IMPL_MhalVencQueryBufSize(MI_VENC_IMPL_ChnRes_t *pstChnRes, MHAL_VENC_InternalBuf_t *pstSize);
static MS_S32 _MI_VENC_IMPL_MhalVencSetParam(MI_VENC_IMPL_ChnRes_t *pstChnRes, MHAL_VENC_IDX eType, MHAL_VENC_Param_t *pstParam);
static MS_S32 _MI_VENC_IMPL_MhalVencGetParam(MI_VENC_IMPL_ChnRes_t *pstChnRes, MHAL_VENC_IDX eType, MHAL_VENC_Param_t *pstParam);
static inline MS_S32 _MI_VENC_IMPL_MhalVencGetEngStatus(MI_VENC_IMPL_DevRes_t *pstDevRes, mi_venc_Dev_e eDevType, MHAL_VENC_EncStatus_t *pstEncStatus);
static inline MS_S32 _MI_VENC_IMPL_MhalVencCheckInstanceStatus(MI_VENC_IMPL_ChnRes_t *pstChnRes, MHAL_VENC_InstanceStatus_e *penStatus);
static MS_S32 _MI_VENC_IMPL_MhalVencEncodeCancel(MI_VENC_IMPL_ChnRes_t *pstChnRes);
static inline MS_S32 _MI_VENC_IMPL_MhalVencEncodeOneFrame(MI_VENC_IMPL_ChnRes_t *pstChnRes, MHAL_VENC_InOutBuf_t *pInOutBuf);
static MS_S32 _MI_VENC_IMPL_MhalVencEncodeAddOutBuff(MI_VENC_IMPL_DevRes_t *pstDevRes, mi_venc_Dev_e eDevType, MHAL_VENC_AddOutBuf_t *pstAddOutBuf);
static inline MS_S32 _MI_VENC_IMPL_MhalVencBarrierOneFrame(MI_VENC_IMPL_ChnRes_t *pstChnRes, void *pCmdQ);
static inline MS_S32 _MI_VENC_IMPL_MhalVencEncDone(MI_VENC_IMPL_ChnRes_t *pstChnRes, MHAL_VENC_EncResult_t *pstEncRet);
MI_S32 MI_VENC_IMPL_CreateChn(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn, MI_VENC_ChnAttr_t *pstAttr);
MI_S32 MI_VENC_IMPL_DestroyChn(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn, MI_BOOL bBlock);
MI_S32 MI_VENC_IMPL_ResetChn(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn);
MI_S32 MI_VENC_IMPL_StartRecvPic(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn);
MI_S32 MI_VENC_IMPL_StartRecvPicEx(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn, MI_VENC_RecvPicParam_t *pstRecvParam);
static MI_S32 _MI_VENC_IMPL_StopRecvPic(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn, MI_BOOL bBlock, MI_BOOL bIgnoreHeld);
MI_S32 MI_VENC_IMPL_StopRecvPic(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn, MI_BOOL bBlock);
MI_S32 MI_VENC_IMPL_Query(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn, MI_VENC_ChnStat_t *pstStat);
MI_S32 MI_VENC_IMPL_SetChnAttr(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn, MI_VENC_ChnAttr_t *pstAttr);
MI_S32 MI_VENC_IMPL_GetChnAttr(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn, MI_VENC_ChnAttr_t *pstAttr);
MI_S32 MI_VENC_IMPL_GetStream(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn, MI_VENC_Stream_t *pstStream, MI_S32 s32MilliSec);
MI_S32 MI_VENC_IMPL_ReleaseStream(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn, MI_VENC_Stream_t *pstStream);
MI_S32 MI_VENC_IMPL_InsertUserData(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn, MI_U8 *pu8Data, MI_U32 u32Len);
MI_S32 MI_VENC_IMPL_SetMaxStreamCnt(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn, MI_U32 u32MaxStrmCnt);
MI_S32 MI_VENC_IMPL_GetMaxStreamCnt(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn, MI_U32 *pu32MaxStrmCnt);
MI_S32 MI_VENC_IMPL_RequestIdr(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn, MI_BOOL bInstant);
MI_S32 MI_VENC_IMPL_EnableIdr(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn, MI_BOOL bEnableIdr);
MI_S32 MI_VENC_IMPL_SetH264IdrPicId(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn, MI_VENC_H264IdrPicIdCfg_t *pstH264eIdrPicIdCfg);
MI_S32 MI_VENC_IMPL_GetH264IdrPicId(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn, MI_VENC_H264IdrPicIdCfg_t *pstH264eIdrPicIdCfg);
MI_S32 MI_VENC_IMPL_GetPollData(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn, void **pPrivate);
MI_S32 MI_VENC_IMPL_PutPollData(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn);
MI_S32 MI_VENC_IMPL_GetRingPoolHandle(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn, MI_HANDLE *pHandle);
MI_S32 MI_VENC_IMPL_SetRoiCfg(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn, MI_VENC_RoiCfg_t *pstVencRoiCfg);
MI_S32 MI_VENC_IMPL_GetRoiCfg(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn, MI_U32 u32Index, MI_VENC_RoiCfg_t *pstVencRoiCfg);
MI_S32 MI_VENC_IMPL_SetSmartVideoCoding(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn, MI_VENC_SmartVideoCoding_t *pstSmartVideoCoding);
MI_S32 MI_VENC_IMPL_GetSmartVideoCoding(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn, MI_VENC_SmartVideoCoding_t *pstSmartVideoCoding);
MI_S32 MI_VENC_IMPL_SetRoiBgFrameRate(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn, MI_VENC_RoiBgFrameRate_t *pstRoiBgFrmRate);
MI_S32 MI_VENC_IMPL_GetRoiBgFrameRate(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn, MI_VENC_RoiBgFrameRate_t *pstRoiBgFrmRate);
MI_S32 MI_VENC_IMPL_SetH264SliceSplit(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn, MI_VENC_ParamH264SliceSplit_t *pstSliceSplit);
MI_S32 MI_VENC_IMPL_GetH264SliceSplit(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn, MI_VENC_ParamH264SliceSplit_t *pstSliceSplit);
inline MI_S32 MI_VENC_IMPL_SetH264InterPred(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn, MI_VENC_ParamH264InterPred_t *pstH264InterPred);
MI_S32 MI_VENC_IMPL_GetH264InterPred(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn, MI_VENC_ParamH264InterPred_t *pstH264InterPred);
MI_S32 MI_VENC_IMPL_SetH264IntraPred(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn, MI_VENC_ParamH264IntraPred_t *pstH264IntraPred);
MI_S32 MI_VENC_IMPL_GetH264IntraPred(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn, MI_VENC_ParamH264IntraPred_t *pstH264IntraPred);
MI_S32 MI_VENC_IMPL_SetH264Trans(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn, MI_VENC_ParamH264Trans_t *pstH264Trans);
MI_S32 MI_VENC_IMPL_GetH264Trans(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn, MI_VENC_ParamH264Trans_t *pstH264Trans);
MI_S32 MI_VENC_IMPL_SetH264Entropy(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn, MI_VENC_ParamH264Entropy_t *pstH264EntropyEnc);
MI_S32 MI_VENC_IMPL_GetH264Entropy(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn, MI_VENC_ParamH264Entropy_t *pstH264EntropyEnc);
MI_S32 MI_VENC_IMPL_SetH264Dblk(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn, MI_VENC_ParamH264Dblk_t *pstH264Dblk);
MI_S32 MI_VENC_IMPL_GetH264Dblk(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn, MI_VENC_ParamH264Dblk_t *pstH264Dblk);
MI_S32 MI_VENC_IMPL_SetH264Vui(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn, MI_VENC_ParamH264Vui_t *pstH264Vui);
MI_S32 MI_VENC_IMPL_GetH264Vui(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn, MI_VENC_ParamH264Vui_t *pstH264Vui);
MI_S32 MI_VENC_IMPL_SetH265SliceSplit(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn, MI_VENC_ParamH265SliceSplit_t *pstSliceSplit);
MI_S32 MI_VENC_IMPL_GetH265SliceSplit(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn, MI_VENC_ParamH265SliceSplit_t *pstSliceSplit);
MI_S32 MI_VENC_IMPL_SetH265InterPred(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn, MI_VENC_ParamH265InterPred_t *pstH265InterPred);
MI_S32 MI_VENC_IMPL_GetH265InterPred(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn, MI_VENC_ParamH265InterPred_t *pstH265InterPred);
MI_S32 MI_VENC_IMPL_SetH265IntraPred(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn, MI_VENC_ParamH265IntraPred_t *pstH265IntraPred);
MI_S32 MI_VENC_IMPL_GetH265IntraPred(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn, MI_VENC_ParamH265IntraPred_t *pstH265IntraPred);
MI_S32 MI_VENC_IMPL_SetH265Trans(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn, MI_VENC_ParamH265Trans_t *pstH265Trans);
MI_S32 MI_VENC_IMPL_GetH265Trans(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn, MI_VENC_ParamH265Trans_t *pstH265Trans);
MI_S32 MI_VENC_IMPL_SetH265Dblk(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn, MI_VENC_ParamH265Dblk_t *pstH265Dblk);
MI_S32 MI_VENC_IMPL_GetH265Dblk(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn, MI_VENC_ParamH265Dblk_t *pstH265Dblk);
MI_S32 MI_VENC_IMPL_SetH265Vui(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn, MI_VENC_ParamH265Vui_t *pstH265Vui);
MI_S32 MI_VENC_IMPL_GetH265Vui(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn, MI_VENC_ParamH265Vui_t *pstH265Vui);
MI_S32 MI_VENC_IMPL_SetJpegParam(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn, MI_VENC_ParamJpeg_t *pstJpegParam);
MI_S32 MI_VENC_IMPL_GetJpegParam(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn, MI_VENC_ParamJpeg_t *pstJpegParam);
MI_S32 MI_VENC_IMPL_SetRcParam(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn, MI_VENC_RcParam_t *pstRcParam);
MI_S32 MI_VENC_IMPL_GetRcParam(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn, MI_VENC_RcParam_t *pstRcParam);
inline MI_S32 MI_VENC_IMPL_SetModParam(MI_VENC_ModParam_t *pstModParam);
MI_S32 MI_VENC_IMPL_GetModParam(MI_VENC_ModParam_t *pstModParam);
MI_S32 MI_VENC_IMPL_SetRefParam(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn, MI_VENC_ParamRef_t *pstRefParam);
MI_S32 MI_VENC_IMPL_GetRefParam(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn, MI_VENC_ParamRef_t *pstRefParam);
MI_S32 MI_VENC_IMPL_SetCrop(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn, MI_VENC_CropCfg_t *pstCropCfg);
MI_S32 MI_VENC_IMPL_GetCrop(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn, MI_VENC_CropCfg_t *pstCropCfg);
MI_S32 MI_VENC_IMPL_SetFrameLostStrategy(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn, MI_VENC_ParamFrameLost_t *pstFrmLostParam);
MI_S32 MI_VENC_IMPL_GetFrameLostStrategy(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn, MI_VENC_ParamFrameLost_t *pstFrmLostParam);
MI_S32 MI_VENC_IMPL_SetSuperFrameCfg(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn, MI_VENC_SuperFrameCfg_t *pstSuperFrmParam);
MI_S32 MI_VENC_IMPL_GetSuperFrameCfg(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn, MI_VENC_SuperFrameCfg_t *pstSuperFrmParam);
MI_S32 MI_VENC_IMPL_SetRcPriority(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn, MI_VENC_RcPriority_e *peRcPriority);
MI_S32 MI_VENC_IMPL_GetRcPriority(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn, MI_VENC_RcPriority_e *peRcPriority);
MI_S32 MI_VENC_IMPL_SetInputSourceConfig(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn, MI_VENC_InputSourceConfig_t *pstInputSourceConfig);
MI_S32 MI_VENC_IMPL_GetAvailableCustomMap(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn, MI_PHY *pPhyAddr);
MI_S32 MI_VENC_IMPL_ApplyCustomMap(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn, MI_PHY phyAddr);
MI_S32 MI_VENC_IMPL_GetLastHistoStaticInfo(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn, MI_VENC_FrameHistoStaticInfo_t *pFrameHistoStaticInfo);
MI_S32 MI_VENC_IMPL_AllocCustomMaps(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn, MI_PHY *pPhyAddr, MI_U32 *pu32MaxSize);
MI_S32 MI_VENC_IMPL_SetAdvCustRcAttr(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn, MI_VENC_AdvCustRcAttr_t *pstAdvCustRcAttr);
MI_S32 MI_VENC_IMPL_FreeCustMap(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn);
MI_S32 MI_VENC_IMPL_SetSmartDetInfo(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn, MI_VENC_SmartDetInfo_t *pstSmartDetInfo);
MI_S32 MI_VENC_IMPL_SetIntraRefresh(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn, MI_VENC_IntraRefresh_t *pstIntraRefresh);
MI_S32 MI_VENC_IMPL_GetIntraRefresh(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn, MI_VENC_IntraRefresh_t *pstIntraRefresh);
MI_S32 MI_VENC_IMPL_InitDev(MI_VENC_DEV VeDev, MI_VENC_InitParam_t *pstInitParam);
MI_S32 MI_VENC_IMPL_DeInitDev(MI_VENC_DEV VeDev, MI_BOOL bBlock);

int reencode_dqf = 8;
module_param(reencode_dqf, int, 0644);
int reencode_dqp = 4;
module_param(reencode_dqp, int, 0644);
int reencode_max_cnt = 4;
module_param(reencode_max_cnt, int, 0644);
int discard_dqf = 8;
module_param(discard_dqf, int, 0644);
int discard_dqp = 4;
module_param(discard_dqp, int, 0644);
int discard_max_cnt = 4;
module_param(discard_max_cnt, int, 0644);
int frm_lost_win = 6;
module_param(frm_lost_win, int, 0644);
char mock_in[64];
module_param_string(mock_in, mock_in, sizeof(mock_in), 0644);
char mock_out[64];
module_param_string(mock_out, mock_out, sizeof(mock_out), 0644);
bool use_anti_tamper;
module_param(use_anti_tamper, bool, 0644);
bool h264_height_16x;
module_param(h264_height_16x, bool, 0644);
int use_ring_ref = 1;
module_param(use_ring_ref, int, 0644);
int max_h26x_width = 3840;
module_param(max_h26x_width, int, 0644);
int max_h26x_height = 2176;
module_param(max_h26x_height, int, 0644);
int max_jpe_width = 8192;
module_param(max_jpe_width, int, 0644);
int max_jpe_height = 6480;
module_param(max_jpe_height, int, 0644);
int max_h26x_task = 2;
module_param(max_h26x_task, int, 0644);
int max_jpe_task = 2;
module_param(max_jpe_task, int, 0644);
char fw_path[128];
module_param_string(fw_path, fw_path, sizeof(fw_path), 0644);
bool mi_timeout_reset;
module_param(mi_timeout_reset, bool, 0644);
bool jpeg_timeout_reset = 1;
module_param(jpeg_timeout_reset, bool, 0644);
int max_ring_pool_size;
module_param(max_ring_pool_size, int, 0644);
int thread_priority = 99;
module_param(thread_priority, int, 0644);
bool enable_mem_cmdq = 1;
module_param(enable_mem_cmdq, bool, 0644);
int compress_mode = 6;
module_param(compress_mode, int, 0644);
int max_chn_num = 6;
module_param(max_chn_num, int, 0644);

static MI_VENC_IMPL_DbgFsCmd_t *gp_stProcDumpIn;
static MI_VENC_IMPL_DbgFsCmd_t *gp_stProcDumpInBig;
static MI_VENC_IMPL_DbgFsCmd_t *gp_stProcDumpOut;
static MI_VENC_IMPL_DbgFsCmd_t *gp_stProcShowAll;
static MI_VENC_IMPL_DbgFsCmd_t *gp_stProcFrameCnt;
static MI_VENC_IMPL_DbgFsCmd_t *gp_stProcDropOut;
static MI_VENC_IMPL_DbgFsCmd_t *gp_stProcDbgSupFrm;
static MI_VENC_IMPL_DbgFsCmd_t *gp_stProcDbgFrmLost;
static MI_VENC_IMPL_DbgFsCmd_t *gp_stProcDumpDram;
static MI_VENC_IMPL_DbgFsCmd_t *gp_stProcDumpCustMap;
static MI_VENC_IMPL_DbgFsCmd_t *gp_stProcEnableRunShellScirpt;
static MI_VENC_IMPL_DbgFsCmd_t *gp_stProcEnableRecover;
static MI_VENC_IMPL_DbgFsCmd_t *gp_stProcShowOutInfo;
static MI_VENC_IMPL_DbgFsCmd_t *gp_stProcDbgGetStream;
static MI_VENC_IMPL_DbgFsCmd_t *gp_stProcDropIn;
static MI_VENC_IMPL_DbgFsCmd_t *gp_stProcSrchWin;
static MI_VENC_IMPL_DbgFsCmd_t *gp_stProcDebugSedInfo;
static MI_VENC_IMPL_DbgFsCmd_t *gp_stProcDebugSramInfo;
static MI_VENC_IMPL_DbgFsCmd_t *gp_stProcFlowStat;
static MI_VENC_IMPL_DbgFsCmd_t *gp_stProcForceReset;
static MI_VENC_IMPL_DbgFsCmd_t *gp_stProcUseRingRef;
static MI_VENC_IMPL_DbgFsCmd_t *gp_stProcCacheTask;
static MI_VENC_IMPL_DbgFsCmd_t *gp_stProcDebugMode;

static MI_VENC_IMPL_ModRes_t g_stModRes;

static MHAL_VENC_Drv_t g_stDrvMhe = {
    .CreateDevice = MHAL_MHE_CreateDevice,
    .DestroyDevice = MHAL_MHE_DestroyDevice,
    .SetDevConfig = MHAL_MHE_SetDevConfig,
    .GetDevConfig = MHAL_MHE_GetDevConfig,
    .CreateInstance = MHAL_MHE_CreateInstance,
    .DestroyInstance = MHAL_MHE_DestroyInstance,
    .SetParam = MHAL_MHE_SetParam,
    .GetParam = MHAL_MHE_GetParam,
    .EncodeOneFrame = MHAL_MHE_EncodeOneFrame,
    .EncodeDone = MHAL_MHE_EncodeFrameDone,
    .EncodeAddOutBuff = MHAL_MHE_EncodeAddOutBuff,
    .QueryBufSize = MHAL_MHE_QueryBufSize,
    .GetEngStatus = MHAL_MHE_GetEngStatus,
    .CheckInstanceStatus = MHAL_MHE_CheckInstanceStatus,
};

static MHAL_VENC_Drv_t g_stDrvMfe = {
    .CreateDevice = MHAL_MFE_CreateDevice,
    .DestroyDevice = MHAL_MFE_DestroyDevice,
    .SetDevConfig = MHAL_MFE_SetDevConfig,
    .GetDevConfig = MHAL_MFE_GetDevConfig,
    .CreateInstance = MHAL_MFE_CreateInstance,
    .DestroyInstance = MHAL_MFE_DestroyInstance,
    .SetParam = MHAL_MFE_SetParam,
    .GetParam = MHAL_MFE_GetParam,
    .EncodeOneFrame = MHAL_MFE_EncodeOneFrame,
    .EncodeDone = MHAL_MFE_EncodeFrameDone,
    .EncodeAddOutBuff = MHAL_MFE_EncodeAddOutBuff,
    .QueryBufSize = MHAL_MFE_QueryBufSize,
    .GetEngStatus = MHAL_MFE_GetEngStatus,
    .CheckInstanceStatus = MHAL_MFE_CheckInstanceStatus,
};

static MHAL_VENC_Drv_t g_stDrvJpe = {
    .CreateDevice = MHAL_JPE_CreateDevice,
    .DestroyDevice = MHAL_JPE_DestroyDevice,
    .SetDevConfig = MHAL_JPE_SetDevConfig,
    .GetDevConfig = MHAL_JPE_GetDevConfig,
    .CreateInstance = MHAL_JPE_CreateInstance,
    .DestroyInstance = MHAL_JPE_DestroyInstance,
    .SetParam = MHAL_JPE_SetParam,
    .GetParam = MHAL_JPE_GetParam,
    .EncodeOneFrame = MHAL_JPE_EncodeOneFrame,
    .EncodeDone = MHAL_JPE_EncodeFrameDone,
    .EncodeCancel = MHAL_JPE_EncodeCancel,
    .EncodeAddOutBuff = MHAL_JPE_EncodeAddOutBuff,
    .QueryBufSize = MHAL_JPE_QueryBufSize,
    .GetEngStatus = MHAL_JPE_GetEngStatus,
    .CheckInstanceStatus = MHAL_JPE_CheckInstanceStatus,
    .BarrierOneFrame = MHAL_JPE_BarrierOneFrame,
};

static MHAL_VENC_DevConfig_t g_astMHalDevConfig[E_MI_VENC_DEV_MAX] = {
    [E_MI_VENC_DEV_H264] = {&g_stDrvMfe, "mfe"},
    [E_MI_VENC_DEV_H265] = {&g_stDrvMhe, "mhe"},
    [E_MI_VENC_DEV_JPEG] = {&g_stDrvJpe, "jpeg"},
};

static MHAL_VENC_ModuleConfig_t g_astMhalModuleCfg[E_MI_VENC_MODTYPE_MAX] = {
    [E_MI_VENC_MODTYPE_H264E] = {"H264", 16, E_MHAL_VENC_264_CROP},
    [E_MI_VENC_MODTYPE_H265E] = {"H265", 16, E_MHAL_VENC_265_CROP},
    [E_MI_VENC_MODTYPE_JPEGE] = {"JPGE", 16, E_MHAL_VENC_JPEG_CROP},
};

static MI_VENC_IMPL_DevConfig_t g_astMiDeviceConfig[E_MI_VENC_DEV_ID_MAX] = {
    [E_MI_VENC_DEV_ID_H26X] = {
        .u32MhalDevId = 0,
        .u32MbRate = 664062,
        .IsrCB = _MI_VENC_IMPL_IsrCbH26x0,
        .ResetCB = _MI_VENC_IMPL_ResetCbH26x0,
        .AllocMma = _MI_VENC_IMPL_MiSysAlloc,
        .FreeMma = _MI_VENC_IMPL_MiSysFree,
        .Map = _MI_VENC_IMPL_MiSysMap,
        .Unmap = _MI_VENC_IMPL_MiSysUnMap,
        .Flush = _MI_VENC_IMPL_MiSysVFlushInvCache,
        .GetMMaHeapName = _MI_VENC_IMPL_MiSysGetModuleMMaHeapName,
        .SetMiuProtectMMa = _MI_VENC_IMPL_MiSysSetMiuProtectMMa,
    },
    [E_MI_VENC_DEV_ID_JPEG] = {
        .u32MhalDevId = 0,
        .u32MbRate = 489600,
        .IRQ = _MI_VENC_IMPL_IsrJpeg0,
        .Map = _MI_VENC_IMPL_MiSysMap,
        .Unmap = _MI_VENC_IMPL_MiSysUnMap,
        .Flush = _MI_VENC_IMPL_MiSysVFlushInvCache,
    },
};

static MI_VENC_IMPL_DbgFsGlobalInfo_t g_stDbgFsGlobal = {
    .s32ShowAllDev = 1,
};

static MI_VENC_IMPL_DbgFsInfo_t g_stDbgFsInfo[E_MI_VENC_DEV_ID_MAX] = {
    [E_MI_VENC_DEV_ID_H26X] = {.s32EnableRecover = 1},
    [E_MI_VENC_DEV_ID_H26X_1] = {.s32EnableRecover = 1},
    [E_MI_VENC_DEV_ID_JPEG] = {.s32EnableRecover = 1},
    [E_MI_VENC_DEV_ID_JPEG_1] = {.s32EnableRecover = 1},
};

static MI_VENC_IMPL_DevArray_t g_stDevArray[E_MI_SYS_CHIP_IDX_MAX] = {
    {E_MI_SYS_CHIP_IDX_I5, {{1, E_MI_VENC_DEV_H264, 0}, {1, E_MI_VENC_DEV_H265, 0}, {1, E_MI_VENC_DEV_JPEG, 8}}},
    {E_MI_SYS_CHIP_IDX_I6, {{1, E_MI_VENC_DEV_H264, 0}, {1, E_MI_VENC_DEV_H265, 0}, {1, E_MI_VENC_DEV_JPEG, 8}}},
    {E_MI_SYS_CHIP_IDX_I2M, {{1, E_MI_VENC_DEV_JPEG, 8}}},
    {E_MI_SYS_CHIP_IDX_I6E, {{1, E_MI_VENC_DEV_H264, 0}, {1, E_MI_VENC_DEV_H265, 0}, {1, E_MI_VENC_DEV_JPEG, 8}}},
    {E_MI_SYS_CHIP_IDX_I6B0, {{1, E_MI_VENC_DEV_H264, 0}, {1, E_MI_VENC_DEV_H265, 0}, {1, E_MI_VENC_DEV_JPEG, 8}}},
    {E_MI_SYS_CHIP_IDX_M6, {{1, E_MI_VENC_DEV_H264, 0}, {1, E_MI_VENC_DEV_H265, 0}, {1, E_MI_VENC_DEV_JPEG, 8}}},
    {E_MI_SYS_CHIP_IDX_P3, {{1, E_MI_VENC_DEV_JPEG, 8}}},
    {E_MI_SYS_CHIP_IDX_I7,
     {{1, E_MI_VENC_DEV_H264, 0},
      {1, E_MI_VENC_DEV_H265, 0},
      {1, E_MI_VENC_DEV_H264, 1},
      {1, E_MI_VENC_DEV_H265, 1},
      {1, E_MI_VENC_DEV_JPEG, 8},
      {1, E_MI_VENC_DEV_JPEG, 9}}},
    {E_MI_SYS_CHIP_IDX_M6P,
     {{1, E_MI_VENC_DEV_H264, 0}, {1, E_MI_VENC_DEV_H265, 0}, {1, E_MI_VENC_DEV_JPEG, 8}, {1, E_MI_VENC_DEV_JPEG, 9}}},
    {E_MI_SYS_CHIP_IDX_I6C, {{1, E_MI_VENC_DEV_H264, 0}, {1, E_MI_VENC_DEV_H265, 0}, {1, E_MI_VENC_DEV_JPEG, 8}}},
};

static const MI_VENC_IMPL_FlowInfo_t g_astFlowInfo[E_MI_VENC_FLOW_ID_MAX] = {
    {E_MI_VENC_FLOW_ID_START, "MI_VENC_IMPL_StartRecvPic"},
    {E_MI_VENC_FLOW_ID_STOP, "MI_VENC_IMPL_StopRecvPic"},
    {E_MI_VENC_FLOW_ID_QUERY, "MI_VENC_IMPL_Query"},
    {E_MI_VENC_FLOW_ID_GET_STREAM, "MI_VENC_IMPL_GetStream"},
    {E_MI_VENC_FLOW_ID_RELEASE_STREAM, "MI_VENC_IMPL_ReleaseStream"},
    {E_MI_VENC_FLOW_ID_START_TO_FIRST_FRAME_IN, "START_TO_FIRST_FRAME_IN"},
    {E_MI_VENC_FLOW_ID_START_TO_FIRST_FRAME_OUT, "START_TO_FIRST_FRAME_OUT"},
    {E_MI_VENC_FLOW_ID_START_TO_FIRST_FRAME_QUERY, "START_TO_FIRST_FRAME_QUERY"},
    {E_MI_VENC_FLOW_ID_START_TO_FIRST_FRAME_GET_STREAM, "START_TO_FIRST_FRAME_GET_STREAM"},
    {E_MI_VENC_FLOW_ID_START_TO_FIRST_FRAME_RELEASE_STREAM, "START_TO_FIRST_FRAME_RELEASE_STREAM"},
    {E_MI_VENC_FLOW_ID_START_TO_STOP, "START_TO_STOP"},
    {E_MI_VENC_FLOW_ID_STOP_TO_START, "STOP_TO_START"},
    {E_MI_VENC_FLOW_ID_START_TO_START, "START_TO_START"},
    {E_MI_VENC_FLOW_ID_STOP_TO_STOP, "STOP_TO_STOP"},
    {E_MI_VENC_FLOW_ID_QUERY_TO_QUERY, "QUERY_TO_QUERY"},
    {E_MI_VENC_FLOW_ID_GET_STREAM_TO_GET_STREAM, "GET_STREAM_TO_GET_STREAM"},
    {E_MI_VENC_FLOW_ID_RELEASE_STREAM_TO_RELEASE_STREAM, "RELEASE_STREAM_TO_RELEASE_STREAM"},
    {E_MI_VENC_FLOW_ID_PREPARE, "PREPARE"},
    {E_MI_VENC_FLOW_ID_ENQUEUE, "ENQUEUE"},
    {E_MI_VENC_FLOW_ID_BARRIER, "BARRIER"},
    {E_MI_VENC_FLOW_ID_CHECK, "CHECK"},
    {E_MI_VENC_FLOW_ID_DEQUEUE, "DEQUEUE"},
    {E_MI_VENC_FLOW_ID_PREPARE_TO_ENQUEUE, "PREPARE_TO_ENQUEUE"},
    {E_MI_VENC_FLOW_ID_ENQUEUE_TO_BARRIER, "ENQUEUE_TO_BARRIER"},
    {E_MI_VENC_FLOW_ID_BARRIER_TO_CHECK, "BARRIER_TO_CHECK"},
    {E_MI_VENC_FLOW_ID_CHECK_TO_DEQUEUE, "CHECK_TO_DEQUEUE"},
    {E_MI_VENC_FLOW_ID_DEQUEUE_TO_PREPARE, "DEQUEUE_TO_PREPARE"},
    {E_MI_VENC_FLOW_ID_PREPARE_TO_DEQUEUE, "PREPARE_TO_DEQUEUE"},
    {E_MI_VENC_FLOW_ID_PREPARE_TO_PREPARE, "PREPARE_TO_PREPARE"},
    {E_MI_VENC_FLOW_ID_ENQUEUE_TO_ENQUEUE, "ENQUEUE_TO_ENQUEUE"},
    {E_MI_VENC_FLOW_ID_BARRIER_TO_BARRIER, "BARRIER_TO_BARRIER"},
    {E_MI_VENC_FLOW_ID_CHECK_TO_CHECK, "CHECK_TO_CHECK"},
    {E_MI_VENC_FLOW_ID_DEQUEUE_TO_DEQUEUE, "DEQUEUE_TO_DEQUEUE"},
};

static mi_sys_ChipIdx_e g_eCurrChipIdx = E_MI_SYS_CHIP_IDX_MAX;

MI_VENC_UserRcCallback_t g_stVencUrCb;
EXPORT_SYMBOL(g_stVencUrCb);

static inline MI_S32 _MI_VENC_IMPL_KernelRequestIrq(MI_U32 u32IrqNum, MI_VENC_PFN_IRQ pfnIsr, char *szName, void *pUserData)
{
    int ret;

    ret = request_irq(u32IrqNum, pfnIsr, IRQF_SHARED, szName, pUserData);
    return ret;
}

static inline MI_S32 _MI_VENC_IMPL_KernelFreeIrq(MI_U32 u32IrqNum, void *pUserData)
{
    free_irq(u32IrqNum, pUserData);
    return 0;
}

static inline MI_BOOL _MI_VENC_IMPL_IsH26xDevice(mi_venc_DevId_e eDevId)
{
    return eDevId <= E_MI_VENC_DEV_ID_H26X_MAX;
}

static inline MI_BOOL _MI_VENC_IMPL_IsJpegDevice(mi_venc_DevId_e eDevId)
{
    return eDevId >= E_MI_VENC_DEV_ID_JPEG && eDevId <= E_MI_VENC_DEV_ID_JPEG_MAX;
}

static inline MI_BOOL _MI_VENC_IMPL_IsChipV3(void)
{
    return g_eCurrChipIdx == E_MI_SYS_CHIP_IDX_I6E || g_eCurrChipIdx == E_MI_SYS_CHIP_IDX_I6B0
           || g_eCurrChipIdx == E_MI_SYS_CHIP_IDX_P3;
}

static inline MI_BOOL _MI_VENC_IMPL_IsChipV4(void)
{
    return g_eCurrChipIdx == E_MI_SYS_CHIP_IDX_M6;
}

static inline MI_BOOL _MI_VENC_IMPL_IsChipV5(void)
{
    return g_eCurrChipIdx >= E_MI_SYS_CHIP_IDX_I7;
}

static inline MI_BOOL _MI_VENC_IMPL_IsChipV6(void)
{
    return g_eCurrChipIdx >= E_MI_SYS_CHIP_IDX_I6C;
}

static MI_BOOL _MI_VENC_IMPL_IsAfterChipV4(void)
{
    return _MI_VENC_IMPL_IsChipV4() || _MI_VENC_IMPL_IsChipV5();
}

static MI_BOOL _MI_VENC_IMPL_IsAfterChipV3(void)
{
    return _MI_VENC_IMPL_IsChipV3() || _MI_VENC_IMPL_IsAfterChipV4();
}

static MI_BOOL _MI_VENC_IMPL_IsMiTimeout(MI_VENC_IMPL_DevRes_t *pstDevRes)
{
    return TRUE == pstDevRes->bWaitBigReset || TRUE == pstDevRes->bDevHangNoHandshakeWithVdec
           || TRUE == pstDevRes->bDevHangHandshakeWithVdec || TRUE == pstDevRes->bWaitVCodecPreReset;
}

static inline MI_BOOL _MI_VENC_IMPL_IsJpegTimeout(MI_VENC_IMPL_DevRes_t *pstDevRes)
{
    return TRUE == pstDevRes->bWaitCmdqReset;
}

static MI_BOOL _MI_VENC_IMPL_IsHwTimeout(MI_VENC_IMPL_DevRes_t *pstDevRes)
{
    return TRUE == pstDevRes->bProcessTimeout || TRUE == pstDevRes->bWaitSmallReset;
}

static inline MI_S32 _MI_VENC_IMPL_CheckRcMode(MI_VENC_ChnAttr_t *pstAttr)
{
    switch (pstAttr->stVeAttr.eType)
    {
        case E_MI_VENC_MODTYPE_H264E:
            if (pstAttr->stRcAttr.eRcMode < E_MI_VENC_RC_MODE_H264CBR || pstAttr->stRcAttr.eRcMode > E_MI_VENC_RC_MODE_H264AVBR)
            {
                DBG_ERR(1692, "eType:%d unsupport rc mode:%d\n", pstAttr->stVeAttr.eType, pstAttr->stRcAttr.eRcMode);
                return MI_ERR_VENC_ILLEGAL_PARAM;
            }
            break;
        case E_MI_VENC_MODTYPE_H265E:
            if (pstAttr->stRcAttr.eRcMode < E_MI_VENC_RC_MODE_H265CBR || pstAttr->stRcAttr.eRcMode > E_MI_VENC_RC_MODE_H265AVBR)
            {
                DBG_ERR(1701, "eType:%d unsupport rc mode:%d\n", pstAttr->stVeAttr.eType, pstAttr->stRcAttr.eRcMode);
                return MI_ERR_VENC_ILLEGAL_PARAM;
            }
            break;
        case E_MI_VENC_MODTYPE_JPEGE:
            if (pstAttr->stRcAttr.eRcMode < E_MI_VENC_RC_MODE_MJPEGCBR || pstAttr->stRcAttr.eRcMode > E_MI_VENC_RC_MODE_MJPEGFIXQP)
            {
                DBG_ERR(1710, "eType:%d unsupport rc mode:%d\n", pstAttr->stVeAttr.eType, pstAttr->stRcAttr.eRcMode);
                return MI_ERR_VENC_ILLEGAL_PARAM;
            }
            break;
        default:
            DBG_ERR(1716, "Unsupport eType:%d\n", pstAttr->stVeAttr.eType);
            return MI_ERR_VENC_ILLEGAL_PARAM;
    }
    return MI_SUCCESS;
}

static inline MI_BOOL _MI_VENC_IMPL_IsUserRcReady(MI_VENC_RcMode_e eRcMode)
{
    if (eRcMode != E_MI_VENC_RC_MODE_H264UBR && eRcMode != E_MI_VENC_RC_MODE_H265UBR)
    {
        return TRUE;
    }
    return g_stVencUrCb.rc_init && g_stVencUrCb.rc_deinit && g_stVencUrCb.rc_attr_change && g_stVencUrCb.rc_calc;
}

static inline void _MI_VENC_IMPL_ReleaseFd(MI_COMMON_PollFile_t *c)
{
    MI_VENC_IMPL_ChnRes_t *pstChnRes;

    MI_VENC_BUG_ON(1726, !c);
    pstChnRes = (MI_VENC_IMPL_ChnRes_t *)c->private;

    if (pstChnRes)
    {
        if (pstChnRes->pstPollFile)
        {
            pstChnRes->pstPollFile = NULL;
        }
    }
}

static MI_COMMON_PollFlag_e _MI_VENC_IMPL_PollFdState(MI_COMMON_PollFile_t *c)
{
    MI_COMMON_PollFlag_e ePollFlag = E_MI_COMMON_POLL_NOT_READY;
    MI_VENC_IMPL_ChnRes_t *pstChnRes;

    if (!c)
    {
        return ePollFlag;
    }
    pstChnRes = (MI_VENC_IMPL_ChnRes_t *)c->private;
    if (!pstChnRes || !pstChnRes->pstPollFile || !pstChnRes->hRingPoolHandle)
    {
        return ePollFlag;
    }

    if (pstChnRes->bNextFreehtmpRingPoolHandle && pstChnRes->htmpRingPoolHandle)
    {
        mi_sys_Ringpool_GetRecordUnreadNum(pstChnRes->htmpRingPoolHandle, pstChnRes->u32ChnId, FALSE,
                                           &pstChnRes->u32RingBufUnreadCount);
    }
    else
    {
        mi_sys_Ringpool_GetRecordUnreadNum(pstChnRes->hRingPoolHandle, pstChnRes->u32ChnId, FALSE,
                                           &pstChnRes->u32RingBufUnreadCount);
    }

    if (pstChnRes->stDbgFsChnInfo.s32DbgLevelGetStream > 1)
    {
        CamOsPrintf("[%s %d]dev%u chn%u u32RingBufUnreadCount%u\n", "", 1763, pstChnRes->pstDevRes->u32DevId,
                    pstChnRes->u32ChnId, pstChnRes->u32RingBufUnreadCount);
    }

    if (pstChnRes->u32RingBufUnreadCount)
    {
        ePollFlag = E_MI_COMMON_FRAME_READY_FOR_READ;
        pstChnRes->u32PollReadyCnt++;
    }
    else
    {
        pstChnRes->u32PollFailCnt++;
    }

    return ePollFlag;
}

static void _MI_VENC_IMPL_SetPollState(MI_VENC_IMPL_ChnRes_t *pstChnRes)
{
    if (pstChnRes && pstChnRes->pstPollFile)
    {
        MI_COMMON_WakeUpClient(pstChnRes->pstPollFile);
    }
}

static inline void _MI_VENC_IMPL_InitStatTimeIntvl(MI_VENC_IMPL_StatTimeInfo_t *pstStatTimeIntvl)
{
    memset(pstStatTimeIntvl, 0, sizeof(MI_VENC_IMPL_StatTimeInfo_t));
    pstStatTimeIntvl->u64MinTimeInUS = (MI_U64)-1;
}

static inline void _MI_VENC_AutoUpdateStatTimeIntvl(MI_BOOL bEnable, MI_VENC_IMPL_StatTimeInfo_t *pstStatTimeIntvl)
{
    if (bEnable)
    {
        pstStatTimeIntvl->u64CurTimeInUS = mi_sys_get_boot_time_in_ns() / 1000;
        if (pstStatTimeIntvl->u64CurTimeInUS > pstStatTimeIntvl->u64PreTimeInUS && pstStatTimeIntvl->u64PreTimeInUS)
        {
            pstStatTimeIntvl->u64DiffTimeInUS = pstStatTimeIntvl->u64CurTimeInUS - pstStatTimeIntvl->u64PreTimeInUS;
            pstStatTimeIntvl->u64MinTimeInUS = pstStatTimeIntvl->u64DiffTimeInUS < pstStatTimeIntvl->u64MinTimeInUS
                                                   ? pstStatTimeIntvl->u64DiffTimeInUS
                                                   : pstStatTimeIntvl->u64MinTimeInUS;
            pstStatTimeIntvl->u64MaxTimeInUS = pstStatTimeIntvl->u64DiffTimeInUS > pstStatTimeIntvl->u64MaxTimeInUS
                                                   ? pstStatTimeIntvl->u64DiffTimeInUS
                                                   : pstStatTimeIntvl->u64MaxTimeInUS;
            pstStatTimeIntvl->u64SumTimeInUS += pstStatTimeIntvl->u64DiffTimeInUS;
            pstStatTimeIntvl->u64StatCnt++;
            pstStatTimeIntvl->u64AvgTimeInUS = pstStatTimeIntvl->u64SumTimeInUS / pstStatTimeIntvl->u64StatCnt;
        }
        pstStatTimeIntvl->u64PreTimeInUS = pstStatTimeIntvl->u64CurTimeInUS;
    }
}

static inline void _MI_VENC_StartRecordStatTimeIntvl(MI_BOOL bEnable, MI_VENC_IMPL_StatTimeInfo_t *pstStatTimeIntvl)
{
    if (bEnable)
    {
        pstStatTimeIntvl->u64PreTimeInUS = mi_sys_get_boot_time_in_ns() / 1000;
        pstStatTimeIntvl->bStartRecord = TRUE;
    }
}

static inline void _MI_VENC_EndRecordStatTimeIntvl(MI_BOOL bEnable, MI_VENC_IMPL_StatTimeInfo_t *pstStatTimeIntvl)
{
    if (bEnable && pstStatTimeIntvl->bStartRecord)
    {
        pstStatTimeIntvl->u64CurTimeInUS = mi_sys_get_boot_time_in_ns() / 1000;
        if (pstStatTimeIntvl->u64CurTimeInUS > pstStatTimeIntvl->u64PreTimeInUS && pstStatTimeIntvl->u64PreTimeInUS)
        {
            pstStatTimeIntvl->u64DiffTimeInUS = pstStatTimeIntvl->u64CurTimeInUS - pstStatTimeIntvl->u64PreTimeInUS;
            pstStatTimeIntvl->u64MinTimeInUS = pstStatTimeIntvl->u64DiffTimeInUS < pstStatTimeIntvl->u64MinTimeInUS
                                                   ? pstStatTimeIntvl->u64DiffTimeInUS
                                                   : pstStatTimeIntvl->u64MinTimeInUS;
            pstStatTimeIntvl->u64MaxTimeInUS = pstStatTimeIntvl->u64DiffTimeInUS > pstStatTimeIntvl->u64MaxTimeInUS
                                                   ? pstStatTimeIntvl->u64DiffTimeInUS
                                                   : pstStatTimeIntvl->u64MaxTimeInUS;
            pstStatTimeIntvl->u64SumTimeInUS += pstStatTimeIntvl->u64DiffTimeInUS;
            pstStatTimeIntvl->u64StatCnt++;
            pstStatTimeIntvl->u64AvgTimeInUS = pstStatTimeIntvl->u64SumTimeInUS / pstStatTimeIntvl->u64StatCnt;
        }
        pstStatTimeIntvl->bStartRecord = FALSE;
    }
}

static inline void _MI_VENC_IMPL_InitFlowStatTimeIntvl(MI_VENC_IMPL_ChnRes_t *pstChnRes)
{
    int i;

    for (i = 0; i < E_MI_VENC_FLOW_ID_MAX; i++)
    {
        _MI_VENC_IMPL_InitStatTimeIntvl(&pstChnRes->stDbgFsChnInfo.astFlowStatTimeIntvl[i]);
    }
}

static inline const char *_MI_VENC_IMPL_GetFlowNameById(MI_VENC_IMPL_FlowId_e eFlowId)
{
    int i;

    for (i = 0; i < E_MI_VENC_FLOW_ID_MAX; i++)
    {
        if (g_astFlowInfo[i].eFlowId == eFlowId)
        {
            return g_astFlowInfo[i].szName;
        }
    }

    DBG_ERR(1887, "invalid flow id:%d\n", eFlowId);
    MI_VENC_BUG_ON(1888, 1);
    return NULL;
}

static MS_S32 _MI_VENC_IMPL_DumpInputBufIfOutputRaised(MI_VENC_IMPL_ChnRes_t *pstChnRes, MHAL_VENC_EncResult_t *pstEncResult)
{
    MI_VENC_IMPL_DevRes_t *pstDevRes = pstChnRes->pstDevRes;

    if ((pstEncResult->u32OutputBufUsed >= pstChnRes->u32PrevSize * 2
         && E_MHAL_VENC_REF_TYPE_BASE_IDR != pstEncResult->stFrameInfo.eRefType)
        || (pstChnRes->stDbgFsChnInfo.u32DumpBigInEncSize
            && pstEncResult->u32OutputBufUsed >= pstChnRes->stDbgFsChnInfo.u32DumpBigInEncSize))
    {
        if (pstChnRes->stDbgFsChnInfo.s32DumpBigIn > 0)
        {
            char szFn[128] = {0};
            MI_U64 u64Pts = 0;

            mi_sys_GetCurPts(&u64Pts);
            CamOsSnprintf(szFn, sizeof(szFn), "%s/input_big_res%dx%d_dev%dchn%02d_seq%03d_pixelFormat%u_pts%llu.yuv",
                          pstChnRes->stDbgFsChnInfo.szDumpBigInPath, pstChnRes->stInputBufInfo.u16Width,
                          pstChnRes->stInputBufInfo.u16Height, pstDevRes->u32DevId, pstChnRes->u32ChnId,
                          (MI_S32)pstChnRes->u64SeqNum, pstChnRes->stInputBufInfo.ePixelFormat, u64Pts);

            pstChnRes->stInputBufInfo.pVirAddr[0] =
                mi_sys_Vmap(pstChnRes->stInputBufInfo.phyAddr[0], pstChnRes->stInputBufInfo.u32BufSize, TRUE);
            _MI_VENC_MapMemToFile(szFn, pstChnRes->stInputBufInfo.pVirAddr[0], pstChnRes->stInputBufInfo.u32BufSize);
            mi_sys_VFlushInvCache(pstChnRes->stInputBufInfo.pVirAddr[0], pstChnRes->stInputBufInfo.u32BufSize);
            mi_sys_UnVmap(pstChnRes->stInputBufInfo.pVirAddr[0]);
            pstChnRes->stInputBufInfo.pVirAddr[0] = NULL;
            pstChnRes->stDbgFsChnInfo.s32DumpBigIn--;
        }
    }
    pstChnRes->u32PrevSize = pstEncResult->u32OutputBufUsed;

    return MI_SUCCESS;
}

static MI_S32 _MI_VENC_IMPL_DumpInputBuf(MI_VENC_IMPL_ChnRes_t *pstChnRes)
{
    MI_VENC_IMPL_DevRes_t *pstDevRes = pstChnRes->pstDevRes;

    if (pstChnRes->stDbgFsChnInfo.s32DumpIn > 0)
    {
        char szFn[128] = {0};
        MI_U64 u64Pts = 0;

        mi_sys_GetCurPts(&u64Pts);
        if (E_MI_SYS_BUFDATA_FRAME == pstChnRes->stInputBufInfo.eBufType)
        {
            CamOsSnprintf(szFn, sizeof(szFn), "%s/input_res%dx%d_dev%dchn%02d_seq%03d_pixelFormat%u_pts%llu.yuv",
                          pstChnRes->stDbgFsChnInfo.szDumpInPath, pstChnRes->stInputBufInfo.u16Width,
                          pstChnRes->stInputBufInfo.u16Height, pstDevRes->u32DevId, pstChnRes->u32ChnId,
                          (MI_S32)pstChnRes->u64SeqNum, pstChnRes->stInputBufInfo.ePixelFormat, u64Pts);

            pstChnRes->stInputBufInfo.pVirAddr[0] =
                mi_sys_Vmap(pstChnRes->stInputBufInfo.phyAddr[0], pstChnRes->stInputBufInfo.u32BufSize, TRUE);
            _MI_VENC_MapMemToFile(szFn, pstChnRes->stInputBufInfo.pVirAddr[0], pstChnRes->stInputBufInfo.u32BufSize);
            mi_sys_VFlushInvCache(pstChnRes->stInputBufInfo.pVirAddr[0], pstChnRes->stInputBufInfo.u32BufSize);
            mi_sys_UnVmap(pstChnRes->stInputBufInfo.pVirAddr[0]);
            pstChnRes->stInputBufInfo.pVirAddr[0] = NULL;
        }
        else if (E_MI_SYS_BUFDATA_FBC == pstChnRes->stInputBufInfo.eBufType)
        {
            MI_PHY phyYPayload;
            void *pVirYPayload;
            MI_U32 u32SizeYPayload;
            MI_PHY phyUvPayload;
            void *pVirUvPayload;
            MI_U32 u32SizeUvPayload;
            MI_PHY phyYHeader;
            void *pVirYHeader;
            MI_U32 u32SizeYHeader;
            MI_PHY phyUvHeader;
            void *pVirUvHeader;
            MI_U32 u32SizeUvHeader;

            CamOsPrintf("[%s %d]dev%u chn%u phyAddr(0x%llx 0x%llx) u32BufSize:0x%x phyFbcTableAddr(0x%llx 0x%llx) u32FbcTableSize(0x%x 0x%x)\n",
                        "", 1970, pstChnRes->pstDevRes->u32DevId, pstChnRes->u32ChnId, pstChnRes->stInputBufInfo.phyAddr[0],
                        pstChnRes->stInputBufInfo.phyAddr[1], pstChnRes->stInputBufInfo.u32BufSize,
                        pstChnRes->stInputBufInfo.phyFbcTableAddr[0], pstChnRes->stInputBufInfo.phyFbcTableAddr[1],
                        pstChnRes->stInputBufInfo.u32FbcTableSize[0], pstChnRes->stInputBufInfo.u32FbcTableSize[1]);

            phyYPayload = pstChnRes->stInputBufInfo.phyAddr[0];
            u32SizeYPayload = pstChnRes->stInputBufInfo.phyAddr[1] - pstChnRes->stInputBufInfo.phyAddr[0];
            phyUvPayload = pstChnRes->stInputBufInfo.phyAddr[1];
            u32SizeUvPayload = pstChnRes->stInputBufInfo.phyAddr[0] + pstChnRes->stInputBufInfo.u32BufSize
                               - pstChnRes->stInputBufInfo.phyAddr[1];
            phyYHeader = pstChnRes->stInputBufInfo.phyFbcTableAddr[0];
            u32SizeYHeader = pstChnRes->stInputBufInfo.u32FbcTableSize[0];
            phyUvHeader = pstChnRes->stInputBufInfo.phyFbcTableAddr[1];
            u32SizeUvHeader = pstChnRes->stInputBufInfo.u32FbcTableSize[1];

            CamOsPrintf("[%s %d]dev%u chn%u YPayload(0x%llx 0x%x) UvPayload(0x%llx 0x%x) YHeader(0x%llx 0x%x) UvHeader(0x%llx 0x%x)\n",
                        "", 1987, pstChnRes->pstDevRes->u32DevId, pstChnRes->u32ChnId, phyYPayload, u32SizeYPayload,
                        phyUvPayload, u32SizeUvPayload, phyYHeader, u32SizeYHeader, phyUvHeader, u32SizeUvHeader);

            CamOsSnprintf(szFn, sizeof(szFn), "%s/y_payload_input_res%dx%d_dev%dchn%02d_seq%03d_pixelFormat%u_pts%llu.bin",
                          pstChnRes->stDbgFsChnInfo.szDumpInPath, pstChnRes->stInputBufInfo.u16Width,
                          pstChnRes->stInputBufInfo.u16Height, pstDevRes->u32DevId, pstChnRes->u32ChnId,
                          (MI_S32)pstChnRes->u64SeqNum, pstChnRes->stInputBufInfo.ePixelFormat, u64Pts);
            pVirYPayload = mi_sys_Vmap(phyYPayload, u32SizeYPayload, TRUE);
            _MI_VENC_MapMemToFile(szFn, pVirYPayload, u32SizeYPayload);
            mi_sys_VFlushInvCache(pVirYPayload, u32SizeYPayload);
            mi_sys_UnVmap(pVirYPayload);

            CamOsSnprintf(szFn, sizeof(szFn), "%s/uv_payload_input_res%dx%d_dev%dchn%02d_seq%03d_pixelFormat%u_pts%llu.bin",
                          pstChnRes->stDbgFsChnInfo.szDumpInPath, pstChnRes->stInputBufInfo.u16Width,
                          pstChnRes->stInputBufInfo.u16Height, pstDevRes->u32DevId, pstChnRes->u32ChnId,
                          (MI_S32)pstChnRes->u64SeqNum, pstChnRes->stInputBufInfo.ePixelFormat, u64Pts);
            pVirUvPayload = mi_sys_Vmap(phyUvPayload, u32SizeUvPayload, TRUE);
            _MI_VENC_MapMemToFile(szFn, pVirUvPayload, u32SizeUvPayload);
            mi_sys_VFlushInvCache(pVirUvPayload, u32SizeUvPayload);
            mi_sys_UnVmap(pVirUvPayload);

            CamOsSnprintf(szFn, sizeof(szFn), "%s/y_header_input_res%dx%d_dev%dchn%02d_seq%03d_pixelFormat%u_pts%llu.bin",
                          pstChnRes->stDbgFsChnInfo.szDumpInPath, pstChnRes->stInputBufInfo.u16Width,
                          pstChnRes->stInputBufInfo.u16Height, pstDevRes->u32DevId, pstChnRes->u32ChnId,
                          (MI_S32)pstChnRes->u64SeqNum, pstChnRes->stInputBufInfo.ePixelFormat, u64Pts);
            pVirYHeader = mi_sys_Vmap(phyYHeader, u32SizeYHeader, TRUE);
            _MI_VENC_MapMemToFile(szFn, pVirYHeader, u32SizeYHeader);
            mi_sys_VFlushInvCache(pVirYHeader, u32SizeYHeader);
            mi_sys_UnVmap(pVirYHeader);

            CamOsSnprintf(szFn, sizeof(szFn), "%s/uv_header_input_res%dx%d_dev%dchn%02d_seq%03d_pixelFormat%u_pts%llu.bin",
                          pstChnRes->stDbgFsChnInfo.szDumpInPath, pstChnRes->stInputBufInfo.u16Width,
                          pstChnRes->stInputBufInfo.u16Height, pstDevRes->u32DevId, pstChnRes->u32ChnId,
                          (MI_S32)pstChnRes->u64SeqNum, pstChnRes->stInputBufInfo.ePixelFormat, u64Pts);
            pVirUvHeader = mi_sys_Vmap(phyUvHeader, u32SizeUvHeader, TRUE);
            _MI_VENC_MapMemToFile(szFn, pVirUvHeader, u32SizeUvHeader);
            mi_sys_VFlushInvCache(pVirUvHeader, u32SizeUvHeader);
            mi_sys_UnVmap(pVirUvHeader);
        }
        pstChnRes->stDbgFsChnInfo.s32DumpIn--;
    }

    return MI_SUCCESS;
}

static MI_S32 _MI_VENC_IMPL_DumpOutputBuf(MI_VENC_IMPL_ChnRes_t *pstChnRes, void *pVir, MI_U32 u32Size)
{
    if (pstChnRes->stDbgFsChnInfo.s32DumpOut > 0)
    {
        char szFn[128] = {0};
        MI_VENC_IMPL_BufFullRecord_t *pstRecord;
        MI_VENC_IMPL_BufFullRecord_t *pstTmpRecord;

        CamOsSnprintf(szFn, sizeof(szFn), "%s", pstChnRes->stDbgFsChnInfo.szDumpOutPath);

        CAM_OS_LIST_FOR_EACH_ENTRY_SAFE(pstRecord, pstTmpRecord, &pstChnRes->list_head_record_buf_full, list_entry_record_buf_full)
        {
            CAM_OS_LIST_DEL_INIT(&pstRecord->list_entry_record_buf_full);
            _MI_VENC_MapMemToFile(szFn, pstRecord->VA_In_Kernel, pstRecord->u32Length);
            CamOsMemRelease(pstRecord);
        }

        if (u32Size)
        {
            _MI_VENC_MapMemToFile(szFn, pVir, u32Size);
        }
        pstChnRes->stDbgFsChnInfo.s32DumpOut--;
        if (!pstChnRes->stDbgFsChnInfo.s32DumpOut)
        {
            pstChnRes->stDbgFsChnInfo.bStartDumpOut = FALSE;
            CamOsPrintf("[%s %d]dev%u chn%u finish to dump output\n", "", 2073, pstChnRes->pstDevRes->u32DevId,
                        pstChnRes->u32ChnId);
        }
    }

    return MI_SUCCESS;
}

static MI_S32 _MI_VENC_IMPL_DumpCustMap(MI_VENC_IMPL_ChnRes_t *pstChnRes)
{
    MI_U32 index;
    MI_U64 u64pts = 0;
    MI_PHY phyAddr;
    MI_U32 u32BufSize;
    MI_U32 u32PicWidth, u32PicHeight;
    char szFn[128];
    void *pVirAddr;

    for (index = 0; index < 2; index++)
    {
        if (pstChnRes->stCustMap[index].bAvailable == TRUE)
        {
            break;
        }
    }
    if (index >= 2)
    {
        DBG_WRN(2100, "can't find available map\n");
        return MI_ERR_VENC_NOTREADY;
    }

    u32PicWidth = *pstChnRes->stCtx.pu32W;
    u32PicHeight = *pstChnRes->stCtx.pu32H;

    mi_sys_GetCurPts(&u64pts);

    phyAddr = pstChnRes->stCustMap[index].phyAddr;
    u32BufSize = (E_MI_VENC_DEV_H264 == pstChnRes->eDevType)
                     ? ((u32PicWidth + 15) / 16) * ((u32PicHeight + 15) / 16)
                     : ((E_MI_VENC_DEV_H265 == pstChnRes->eDevType) ? ((u32PicWidth + 63) / 64) * ((u32PicHeight + 63) / 64) * 4 : 0);
    pVirAddr = pstChnRes->stCustMap[index].pVirAddr;

    if (!pVirAddr)
    {
        DBG_ERR(2116, "Chn%d cust map:%d un-maped\n", pstChnRes->u32ChnId, index);
        return MI_ERR_VENC_UNEXIST;
    }

    CamOsSnprintf(szFn, sizeof(szFn), "%s/cust_map_dev%02d_chn%02d_seq%03d_pts%x_%d.bin",
                  pstChnRes->stDbgFsChnInfo.szDumpCustMapPath, pstChnRes->pstDevRes->u32DevId, pstChnRes->u32ChnId,
                  (MI_S32)pstChnRes->u64SeqNum, (MI_U32)u64pts, index);

    CamOsPrintf("[%s %d]dump CustMap%d phy[0x%llx] virt[0x%px] size[0x%x]\n", "", 2124, index, phyAddr, pVirAddr, u32BufSize);

    _MI_VENC_MapMemToFile(szFn, pVirAddr, u32BufSize);

    return MI_SUCCESS;
}

static void _MI_VENC_IMPL_ReportDevFps(MI_VENC_Utilization_t *pstUtil, void *pUser)
{
    MI_VENC_IMPL_DevRes_t *pstDevRes = (MI_VENC_IMPL_DevRes_t *)pUser;
    MI_U32 u32Divisor;

    if (!pstDevRes)
    {
        return;
    }
    u32Divisor = pstUtil->d.u32DiffUs;
    if (!u32Divisor)
    {
        return;
    }
    pstDevRes->_stStat.u16Fps = (MI_U64)(pstUtil->d.u32Cnt - 1) * 1000000 / u32Divisor;
    pstDevRes->_stStat.u16FpsFrac = (pstUtil->d.u32Cnt - 1) * 100000000 / u32Divisor % 100;
}

static void _MI_VENC_IMPL_ReportChnFps(MI_VENC_Utilization_t *pstUtil, void *pUser)
{
    MI_VENC_IMPL_ChnRes_t *pstChnRes = (MI_VENC_IMPL_ChnRes_t *)pUser;
    MI_U64 u64Divisor;
    MI_VENC_IMPL_UtilStat_t *pstStat;

    if (pstUtil->cfg.u32ReportTime == 9995000)
    {
        pstStat = &pstChnRes->stStat10s;
    }
    else
    {
        pstStat = &pstChnRes->stStat1s;
    }

    u64Divisor = pstUtil->d.u64TimeSum;
    if (u64Divisor)
    {
        pstStat->u16Fps = (MI_U64)pstUtil->d.u32Cnt * 1000000 / u64Divisor;
        pstStat->u16FpsFrac = (MI_U32)((MI_U64)pstUtil->d.u32Cnt * 100000000 / u64Divisor) % 100;
        pstStat->u32Kbps = (MI_U64)pstUtil->d.u32ValueSum * 8000 / u64Divisor;
    }
}

static void _MI_VENC_IMPL_ReportDevUtil(MI_VENC_Utilization_t *pstUtil, void *pUser)
{
    MI_S32 i;
    MI_VENC_IMPL_DevRes_t *pstDevRes = (MI_VENC_IMPL_DevRes_t *)pUser;
    MI_U64 u64Divisor;

    if (pstDevRes)
    {
        u64Divisor = pstUtil->d.u64TimeSum;
        for (i = 0; i < E_MI_VENC_DEV_MAX; i++)
        {
            if (u64Divisor)
            {
                pstDevRes->_stStat.au16Util[i] = pstUtil->d.au64SumDiff[i] * 100 / u64Divisor;
            }
            if (pstDevRes->_stStat.au16Util[i] > pstDevRes->_stStat.au16PeakUtil[i])
            {
                pstDevRes->_stStat.au16PeakUtil[i] = pstDevRes->_stStat.au16Util[i];
            }
        }
    }
}

MS_S32 MI_VENC_IMPL_InsertAntiTamperData(MI_VENC_IMPL_ChnRes_t *pstChnRes)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MHAL_VENC_UserData_t stUserData;
    MHAL_VENC_IDX eType;

    if (E_MI_VENC_MODTYPE_H264E != pstChnRes->stChnAttr.stVeAttr.eType
        && E_MI_VENC_MODTYPE_H265E != pstChnRes->stChnAttr.stVeAttr.eType)
    {
        return MI_SUCCESS;
    }

    if (!pstChnRes->u32VatDataLen)
    {
        return MI_SUCCESS;
    }

    MHAL_VENC_INIT_PARAM(MHAL_VENC_UserData_t, stUserData, 1);
    stUserData.pu8Data = pstChnRes->pu8VatData;
    stUserData.u32Len = pstChnRes->u32VatDataLen;
    pstChnRes->u32VatDataLen = 0;

    if (E_MI_VENC_MODTYPE_H264E == pstChnRes->stChnAttr.stVeAttr.eType)
    {
        eType = E_MHAL_VENC_264_USER_DATA;
    }
    else
    {
        eType = E_MHAL_VENC_265_USER_DATA;
    }

    s32Ret = _MI_VENC_IMPL_MhalVencSetParam(pstChnRes, eType, &stUserData);
    if (MI_SUCCESS != s32Ret)
    {
        DBG_ERR(2250, "dev%u chn%u set param err:0x%x\n", pstChnRes->pstDevRes->u32DevId, pstChnRes->u32ChnId, s32Ret);
        return MI_ERR_VENC_UNDEFINED;
    }

    return MI_SUCCESS;
}

static MI_S32 _MI_VENC_IMPL_TransSysInputTaskToCommonBufferInfo(mi_sys_ChnInputTaskInfo_t *pstInputTask,
                                                               MI_VENC_IMPL_CommonBufInfo_t *pstInputBufInfo,
                                                               MI_VENC_IMPL_ChnRes_t *pstChnRes)
{
    MI_SYS_BufInfo_t *pstInBuf = pstInputTask->pastInputPortBufInfo[0];
    int i;

    MI_VENC_BUG_ON(2266, !pstInBuf);

    if (E_MI_SYS_BUFDATA_FRAME == pstInBuf->eBufType)
    {
        pstInputBufInfo->eBufType = E_MI_SYS_BUFDATA_FRAME;
        pstInputBufInfo->ePixelFormat = pstInBuf->stFrameData.ePixelFormat;
        pstInputBufInfo->eCompressMode = pstInBuf->stFrameData.eCompressMode;
        pstInputBufInfo->ePhylayoutType = pstInBuf->stFrameData.ePhylayoutType;
        pstInputBufInfo->u16Width = pstInBuf->stFrameData.u16Width;
        pstInputBufInfo->u16Height = pstInBuf->stFrameData.u16Height;
        memcpy(pstInputBufInfo->pVirAddr, pstInBuf->stFrameData.pVirAddr, sizeof(pstInputBufInfo->pVirAddr));
        memcpy(pstInputBufInfo->phyAddr, pstInBuf->stFrameData.phyAddr, sizeof(pstInputBufInfo->phyAddr));
        memcpy(pstInputBufInfo->u32Stride, pstInBuf->stFrameData.u32Stride, sizeof(pstInputBufInfo->u32Stride));
        pstInputBufInfo->u32BufSize = pstInBuf->stFrameData.u32BufSize;
        pstInputBufInfo->u32YBufSize = pstInputBufInfo->phyAddr[1] - pstInputBufInfo->phyAddr[0];
        pstInputBufInfo->u16RingBufStartLine = pstInBuf->stFrameData.u16RingBufStartLine;
        pstInputBufInfo->u16RingBufRealTotalHeight = pstInBuf->stFrameData.u16RingBufRealTotalHeight;
        pstInputBufInfo->stFrameIspInfo = pstInBuf->stFrameData.stFrameIspInfo;
        pstInputBufInfo->stContentCropWindow = pstInBuf->stFrameData.stContentCropWindow;
    }
    else if (E_MI_SYS_BUFDATA_FBC == pstInBuf->eBufType)
    {
        pstInputBufInfo->eBufType = E_MI_SYS_BUFDATA_FBC;
        pstInputBufInfo->ePixelFormat = pstInBuf->stFbcData.ePixelFormat;
        pstInputBufInfo->eCompressMode = pstInBuf->stFbcData.eCompressMode;
        pstInputBufInfo->ePhylayoutType = pstInBuf->stFbcData.ePhylayoutType;
        pstInputBufInfo->u16Width = pstInBuf->stFbcData.u16Width;
        pstInputBufInfo->u16Height = pstInBuf->stFbcData.u16Height;
        memcpy(pstInputBufInfo->pVirAddr, pstInBuf->stFbcData.pVirAddr, sizeof(pstInBuf->stFbcData.pVirAddr));
        memcpy(pstInputBufInfo->phyAddr, pstInBuf->stFbcData.phyAddr, sizeof(pstInBuf->stFbcData.phyAddr));
        memcpy(pstInputBufInfo->u32Stride, pstInBuf->stFbcData.u32Stride, sizeof(pstInBuf->stFbcData.u32Stride));
        pstInputBufInfo->u32BufSize = pstInBuf->stFbcData.u32BufSize;
        pstInputBufInfo->u16RingBufStartLine = pstInBuf->stFbcData.u16RingBufStartLine;
        pstInputBufInfo->u16RingBufEndLine = pstInBuf->stFbcData.u16RingBufEndLine;
        pstInputBufInfo->u16RingHeapTotalLines = pstInBuf->stFbcData.u16RingHeapTotalLines;
        memcpy(pstInputBufInfo->phyFbcTableAddr, pstInBuf->stFbcData.phyFbcTableAddr, sizeof(pstInputBufInfo->phyFbcTableAddr));
        for (i = 0; i < 2; i++)
        {
            pstInputBufInfo->u32FbcTableSize[i] = pstInBuf->stFbcData.u32FbcTableSize[i];
        }
    }
    else
    {
        DBG_ERR(2355, "dev%u chn%u unsupport buf type:%d\n", pstChnRes->pstDevRes->u32DevId, pstChnRes->u32ChnId,
                pstInBuf->eBufType);
        return MI_ERR_VENC_NOT_SUPPORT;
    }

    pstInputBufInfo->bDrop = pstInBuf->bDrop;
    pstInputBufInfo->bEndOfStream = pstInBuf->bEndOfStream;
    pstInputBufInfo->u64Pts = pstInBuf->u64Pts;
    pstInputBufInfo->u32SequenceNumber = pstInBuf->u32SequenceNumber;

    return MI_SUCCESS;
}

static inline MS_S32 _MI_VENC_IMPL_InsertUserData(MI_VENC_IMPL_ChnRes_t *pstChnRes)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MHAL_VENC_UserData_t stUserData;
    MHAL_VENC_IDX eType;

    if (E_MI_VENC_MODTYPE_H264E != pstChnRes->stChnAttr.stVeAttr.eType
        && E_MI_VENC_MODTYPE_H265E != pstChnRes->stChnAttr.stVeAttr.eType)
    {
        return MI_SUCCESS;
    }

    if (!pstChnRes->u32UserDataLen)
    {
        return MI_SUCCESS;
    }

    MHAL_VENC_INIT_PARAM(MHAL_VENC_UserData_t, stUserData, 1);
    stUserData.pu8Data = pstChnRes->pu8UserData;
    stUserData.u32Len = pstChnRes->u32UserDataLen;
    pstChnRes->u32UserDataLen = 0;

    if (E_MI_VENC_MODTYPE_H264E == pstChnRes->stChnAttr.stVeAttr.eType)
    {
        eType = E_MHAL_VENC_264_USER_DATA;
    }
    else
    {
        eType = E_MHAL_VENC_265_USER_DATA;
    }

    s32Ret = _MI_VENC_IMPL_MhalVencSetParam(pstChnRes, eType, &stUserData);
    if (MI_SUCCESS != s32Ret)
    {
        DBG_ERR(2405, "dev%u chn%u set param err:0x%x\n", pstChnRes->pstDevRes->u32DevId, pstChnRes->u32ChnId, s32Ret);
        return MI_ERR_VENC_UNDEFINED;
    }

    return MI_SUCCESS;
}

static MI_S32 _MI_VENC_IMPL_ConvertRc(MI_VENC_IMPL_ChnRes_t *pstChnRes, MI_VENC_RcAttr_t *pstMiRc, MHAL_VENC_RcInfo_t *pstMhalRc)
{
    MI_S32 s32Ret = MI_SUCCESS;

    VENC_CHECK_NULL(2423, pstChnRes);
    VENC_CHECK_NULL(2424, pstMiRc);

    MHAL_VENC_INIT_PARAM(MHAL_VENC_RcInfo_t, *pstMhalRc, 3);

    switch (pstChnRes->stChnAttr.stVeAttr.eType)
    {
        case E_MI_VENC_MODTYPE_H264E:
            switch (pstMiRc->eRcMode)
            {
                case E_MI_VENC_RC_MODE_H264CBR:
                    pstMhalRc->eRcMode = E_MHAL_VENC_RC_MODE_H264CBR;
                    pstMhalRc->stAttrH264Cbr.u32SrcFrmRateNum = pstMiRc->stAttrH264Cbr.u32SrcFrmRateNum;
                    pstMhalRc->stAttrH264Cbr.u32SrcFrmRateDen = pstMiRc->stAttrH264Cbr.u32SrcFrmRateDen;
                    pstMhalRc->stAttrH264Cbr.u32Gop = pstMiRc->stAttrH264Cbr.u32Gop;
                    pstMhalRc->stAttrH264Cbr.u32StatTime = pstMiRc->stAttrH264Cbr.u32StatTime;
                    pstMhalRc->stAttrH264Cbr.u32BitRate = pstMiRc->stAttrH264Cbr.u32BitRate;
                    pstMhalRc->stAttrH264Cbr.u32FluctuateLevel = pstMiRc->stAttrH264Cbr.u32FluctuateLevel;
                    pstChnRes->stCtx.u32Gop = pstMiRc->stAttrH264Cbr.u32Gop;
                    pstChnRes->stCtx.u32TargetBitrate = pstMiRc->stAttrH264Cbr.u32BitRate;
                    pstChnRes->stCtx.u32SrcFrmRateNum = pstMiRc->stAttrH264Cbr.u32SrcFrmRateNum;
                    pstChnRes->stCtx.u32SrcFrmRateDen = pstMiRc->stAttrH264Cbr.u32SrcFrmRateDen;
                    break;
                case E_MI_VENC_RC_MODE_H264VBR:
                    pstMhalRc->eRcMode = E_MHAL_VENC_RC_MODE_H264VBR;
                    pstMhalRc->stAttrH264Vbr.u32SrcFrmRateNum = pstMiRc->stAttrH264Vbr.u32SrcFrmRateNum;
                    pstMhalRc->stAttrH264Vbr.u32SrcFrmRateDen = pstMiRc->stAttrH264Vbr.u32SrcFrmRateDen;
                    pstMhalRc->stAttrH264Vbr.u32Gop = pstMiRc->stAttrH264Vbr.u32Gop;
                    pstMhalRc->stAttrH264Vbr.u32MaxBitRate = pstMiRc->stAttrH264Vbr.u32MaxBitRate;
                    pstMhalRc->stAttrH264Vbr.u32MaxQp = pstMiRc->stAttrH264Vbr.u32MaxQp;
                    pstMhalRc->stAttrH264Vbr.u32MinQp = pstMiRc->stAttrH264Vbr.u32MinQp;
                    pstChnRes->stCtx.u32Gop = pstMiRc->stAttrH264Vbr.u32Gop;
                    pstChnRes->stCtx.u32TargetBitrate = pstMiRc->stAttrH264Vbr.u32MaxBitRate;
                    pstChnRes->stCtx.u32SrcFrmRateNum = pstMiRc->stAttrH264Vbr.u32SrcFrmRateNum;
                    pstChnRes->stCtx.u32SrcFrmRateDen = pstMiRc->stAttrH264Vbr.u32SrcFrmRateDen;
                    break;
                case E_MI_VENC_RC_MODE_H264UBR:
                    pstMhalRc->eRcMode = E_MHAL_VENC_RC_MODE_H264UBR;
                    pstMhalRc->stAttrH264Ubr.u32Gop = pstMiRc->stAttrH264Ubr.u32Gop;
                    pstMhalRc->stAttrH264Ubr.u32StatTime = pstMiRc->stAttrH264Ubr.u32StatTime;
                    pstMhalRc->stAttrH264Ubr.u32SrcFrmRateNum = pstMiRc->stAttrH264Ubr.u32SrcFrmRateNum;
                    pstMhalRc->stAttrH264Ubr.u32SrcFrmRateDen = pstMiRc->stAttrH264Ubr.u32SrcFrmRateDen;
                    pstMhalRc->stAttrH264Ubr.u32MaxBitRate = pstMiRc->stAttrH264Ubr.u32MaxBitRate;
                    pstMhalRc->stAttrH264Ubr.u32MaxQp = pstMiRc->stAttrH264Ubr.u32MaxQp;
                    pstMhalRc->stAttrH264Ubr.u32MinQp = pstMiRc->stAttrH264Ubr.u32MinQp;
                    pstChnRes->stCtx.u32Gop = pstMiRc->stAttrH264Ubr.u32Gop;
                    pstChnRes->stCtx.u32TargetBitrate = pstMiRc->stAttrH264Ubr.u32MaxBitRate;
                    pstChnRes->stCtx.u32SrcFrmRateNum = pstMiRc->stAttrH264Ubr.u32SrcFrmRateNum;
                    pstChnRes->stCtx.u32SrcFrmRateDen = pstMiRc->stAttrH264Ubr.u32SrcFrmRateDen;
                    break;
                case E_MI_VENC_RC_MODE_H264FIXQP:
                    pstMhalRc->eRcMode = E_MHAL_VENC_RC_MODE_H264FIXQP;
                    pstMhalRc->stAttrH264FixQp.u32SrcFrmRateNum = pstMiRc->stAttrH264FixQp.u32SrcFrmRateNum;
                    pstMhalRc->stAttrH264FixQp.u32SrcFrmRateDen = pstMiRc->stAttrH264FixQp.u32SrcFrmRateDen;
                    pstMhalRc->stAttrH264FixQp.u32Gop = pstMiRc->stAttrH264FixQp.u32Gop;
                    pstMhalRc->stAttrH264FixQp.u32IQp = pstMiRc->stAttrH264FixQp.u32IQp;
                    pstMhalRc->stAttrH264FixQp.u32PQp = pstMiRc->stAttrH264FixQp.u32PQp;
                    pstChnRes->stCtx.u32Gop = pstMiRc->stAttrH264FixQp.u32Gop;
                    pstChnRes->stCtx.u32TargetBitrate = 0;
                    pstChnRes->stCtx.u32SrcFrmRateNum = pstMiRc->stAttrH264FixQp.u32SrcFrmRateNum;
                    pstChnRes->stCtx.u32SrcFrmRateDen = pstMiRc->stAttrH264FixQp.u32SrcFrmRateDen;
                    break;
                case E_MI_VENC_RC_MODE_H264AVBR:
                    pstMhalRc->eRcMode = E_MHAL_VENC_RC_MODE_H264AVBR;
                    pstMhalRc->stAttrH264Avbr.u32Gop = pstMiRc->stAttrH264Avbr.u32Gop;
                    pstMhalRc->stAttrH264Avbr.u32StatTime = pstMiRc->stAttrH264Avbr.u32StatTime;
                    pstMhalRc->stAttrH264Avbr.u32SrcFrmRateNum = pstMiRc->stAttrH264Avbr.u32SrcFrmRateNum;
                    pstMhalRc->stAttrH264Avbr.u32SrcFrmRateDen = pstMiRc->stAttrH264Avbr.u32SrcFrmRateDen;
                    pstMhalRc->stAttrH264Avbr.u32MaxBitRate = pstMiRc->stAttrH264Avbr.u32MaxBitRate;
                    pstMhalRc->stAttrH264Avbr.u32MaxQp = pstMiRc->stAttrH264Avbr.u32MaxQp;
                    pstMhalRc->stAttrH264Avbr.u32MinQp = pstMiRc->stAttrH264Avbr.u32MinQp;
                    pstChnRes->stCtx.u32Gop = pstMiRc->stAttrH264Avbr.u32Gop;
                    pstChnRes->stCtx.u32TargetBitrate = pstMiRc->stAttrH264Avbr.u32MaxBitRate;
                    pstChnRes->stCtx.u32SrcFrmRateNum = pstMiRc->stAttrH264Avbr.u32SrcFrmRateNum;
                    pstChnRes->stCtx.u32SrcFrmRateDen = pstMiRc->stAttrH264Avbr.u32SrcFrmRateDen;
                    break;
                default:
                    DBG_WRN(2505, "dev%u chn%u encode type:%d unsupported RC mode %d\n", pstChnRes->pstDevRes->u32DevId,
                            pstChnRes->u32ChnId, pstChnRes->stChnAttr.stVeAttr.eType, pstMiRc->eRcMode);
                    return MI_ERR_VENC_ILLEGAL_PARAM;
            }
            break;
        case E_MI_VENC_MODTYPE_H265E:
            switch (pstMiRc->eRcMode)
            {
                case E_MI_VENC_RC_MODE_H265CBR:
                    pstMhalRc->eRcMode = E_MHAL_VENC_RC_MODE_H265CBR;
                    pstMhalRc->stAttrH265Cbr.u32SrcFrmRateNum = pstMiRc->stAttrH265Cbr.u32SrcFrmRateNum;
                    pstMhalRc->stAttrH265Cbr.u32SrcFrmRateDen = pstMiRc->stAttrH265Cbr.u32SrcFrmRateDen;
                    pstMhalRc->stAttrH265Cbr.u32Gop = pstMiRc->stAttrH265Cbr.u32Gop;
                    pstMhalRc->stAttrH265Cbr.u32StatTime = pstMiRc->stAttrH265Cbr.u32StatTime;
                    pstMhalRc->stAttrH265Cbr.u32BitRate = pstMiRc->stAttrH265Cbr.u32BitRate;
                    pstMhalRc->stAttrH265Cbr.u32FluctuateLevel = pstMiRc->stAttrH265Cbr.u32FluctuateLevel;
                    pstChnRes->stCtx.u32Gop = pstMiRc->stAttrH265Cbr.u32Gop;
                    pstChnRes->stCtx.u32TargetBitrate = pstMiRc->stAttrH265Cbr.u32BitRate;
                    pstChnRes->stCtx.u32SrcFrmRateNum = pstMiRc->stAttrH265Cbr.u32SrcFrmRateNum;
                    pstChnRes->stCtx.u32SrcFrmRateDen = pstMiRc->stAttrH265Cbr.u32SrcFrmRateDen;
                    break;
                case E_MI_VENC_RC_MODE_H265VBR:
                    pstMhalRc->eRcMode = E_MHAL_VENC_RC_MODE_H265VBR;
                    pstMhalRc->stAttrH265Vbr.u32SrcFrmRateNum = pstMiRc->stAttrH265Vbr.u32SrcFrmRateNum;
                    pstMhalRc->stAttrH265Vbr.u32SrcFrmRateDen = pstMiRc->stAttrH265Vbr.u32SrcFrmRateDen;
                    pstMhalRc->stAttrH265Vbr.u32Gop = pstMiRc->stAttrH265Vbr.u32Gop;
                    pstMhalRc->stAttrH265Vbr.u32MaxBitRate = pstMiRc->stAttrH265Vbr.u32MaxBitRate;
                    pstMhalRc->stAttrH265Vbr.u32MaxQp = pstMiRc->stAttrH265Vbr.u32MaxQp;
                    pstMhalRc->stAttrH265Vbr.u32MinQp = pstMiRc->stAttrH265Vbr.u32MinQp;
                    pstChnRes->stCtx.u32Gop = pstMiRc->stAttrH265Vbr.u32Gop;
                    pstChnRes->stCtx.u32TargetBitrate = pstMiRc->stAttrH265Vbr.u32MaxBitRate;
                    pstChnRes->stCtx.u32SrcFrmRateNum = pstMiRc->stAttrH265Vbr.u32SrcFrmRateNum;
                    pstChnRes->stCtx.u32SrcFrmRateDen = pstMiRc->stAttrH265Vbr.u32SrcFrmRateDen;
                    break;
                case E_MI_VENC_RC_MODE_H265UBR:
                    pstMhalRc->eRcMode = E_MHAL_VENC_RC_MODE_H265UBR;
                    pstMhalRc->stAttrH265Ubr.u32Gop = pstMiRc->stAttrH265Ubr.u32Gop;
                    pstMhalRc->stAttrH265Ubr.u32StatTime = pstMiRc->stAttrH265Ubr.u32StatTime;
                    pstMhalRc->stAttrH265Ubr.u32SrcFrmRateNum = pstMiRc->stAttrH265Ubr.u32SrcFrmRateNum;
                    pstMhalRc->stAttrH265Ubr.u32SrcFrmRateDen = pstMiRc->stAttrH265Ubr.u32SrcFrmRateDen;
                    pstMhalRc->stAttrH265Ubr.u32MaxBitRate = pstMiRc->stAttrH265Ubr.u32MaxBitRate;
                    pstMhalRc->stAttrH265Ubr.u32MaxQp = pstMiRc->stAttrH265Ubr.u32MaxQp;
                    pstMhalRc->stAttrH265Ubr.u32MinQp = pstMiRc->stAttrH265Ubr.u32MinQp;
                    pstChnRes->stCtx.u32Gop = pstMiRc->stAttrH265Ubr.u32Gop;
                    pstChnRes->stCtx.u32TargetBitrate = pstMiRc->stAttrH265Ubr.u32MaxBitRate;
                    pstChnRes->stCtx.u32SrcFrmRateNum = pstMiRc->stAttrH265Ubr.u32SrcFrmRateNum;
                    pstChnRes->stCtx.u32SrcFrmRateDen = pstMiRc->stAttrH265Ubr.u32SrcFrmRateDen;
                    break;
                case E_MI_VENC_RC_MODE_H265FIXQP:
                    pstMhalRc->eRcMode = E_MHAL_VENC_RC_MODE_H265FIXQP;
                    pstMhalRc->stAttrH265FixQp.u32SrcFrmRateNum = pstMiRc->stAttrH265FixQp.u32SrcFrmRateNum;
                    pstMhalRc->stAttrH265FixQp.u32SrcFrmRateDen = pstMiRc->stAttrH265FixQp.u32SrcFrmRateDen;
                    pstMhalRc->stAttrH265FixQp.u32Gop = pstMiRc->stAttrH265FixQp.u32Gop;
                    pstMhalRc->stAttrH265FixQp.u32IQp = pstMiRc->stAttrH265FixQp.u32IQp;
                    pstMhalRc->stAttrH265FixQp.u32PQp = pstMiRc->stAttrH265FixQp.u32PQp;
                    pstChnRes->stCtx.u32Gop = pstMiRc->stAttrH265FixQp.u32Gop;
                    pstChnRes->stCtx.u32TargetBitrate = 0;
                    pstChnRes->stCtx.u32SrcFrmRateNum = pstMiRc->stAttrH265FixQp.u32SrcFrmRateNum;
                    pstChnRes->stCtx.u32SrcFrmRateDen = pstMiRc->stAttrH265FixQp.u32SrcFrmRateDen;
                    break;
                case E_MI_VENC_RC_MODE_H265AVBR:
                    pstMhalRc->eRcMode = E_MHAL_VENC_RC_MODE_H265AVBR;
                    pstMhalRc->stAttrH265Avbr.u32Gop = pstMiRc->stAttrH265Avbr.u32Gop;
                    pstMhalRc->stAttrH265Avbr.u32StatTime = pstMiRc->stAttrH265Avbr.u32StatTime;
                    pstMhalRc->stAttrH265Avbr.u32SrcFrmRateNum = pstMiRc->stAttrH265Avbr.u32SrcFrmRateNum;
                    pstMhalRc->stAttrH265Avbr.u32SrcFrmRateDen = pstMiRc->stAttrH265Avbr.u32SrcFrmRateDen;
                    pstMhalRc->stAttrH265Avbr.u32MaxBitRate = pstMiRc->stAttrH265Avbr.u32MaxBitRate;
                    pstMhalRc->stAttrH265Avbr.u32MaxQp = pstMiRc->stAttrH265Avbr.u32MaxQp;
                    pstMhalRc->stAttrH265Avbr.u32MinQp = pstMiRc->stAttrH265Avbr.u32MinQp;
                    pstChnRes->stCtx.u32Gop = pstMiRc->stAttrH265Avbr.u32Gop;
                    pstChnRes->stCtx.u32TargetBitrate = pstMiRc->stAttrH265Avbr.u32MaxBitRate;
                    pstChnRes->stCtx.u32SrcFrmRateNum = pstMiRc->stAttrH265Avbr.u32SrcFrmRateNum;
                    pstChnRes->stCtx.u32SrcFrmRateDen = pstMiRc->stAttrH265Avbr.u32SrcFrmRateDen;
                    break;
                default:
                    DBG_WRN(2585, "dev%u chn%u encode type:%d unsupported RC mode %d\n", pstChnRes->pstDevRes->u32DevId,
                            pstChnRes->u32ChnId, pstChnRes->stChnAttr.stVeAttr.eType, pstMiRc->eRcMode);
                    return MI_ERR_VENC_ILLEGAL_PARAM;
            }
            break;
        case E_MI_VENC_MODTYPE_JPEGE:
            switch (pstMiRc->eRcMode)
            {
                case E_MI_VENC_RC_MODE_MJPEGFIXQP:
                {
                    MHAL_VENC_RcInfo_t stRc;
                    int i;

                    MHAL_VENC_INIT_PARAM(MHAL_VENC_RcInfo_t, stRc, 3);
                    s32Ret = _MI_VENC_IMPL_MhalVencGetParam(pstChnRes, E_MHAL_VENC_JPEG_RC, &stRc);
                    if (MI_SUCCESS != s32Ret)
                    {
                        DBG_ERR(2603, "dev%u chn%u get param err:0x%x\n", pstChnRes->pstDevRes->u32DevId, pstChnRes->u32ChnId, s32Ret);
                        return MI_ERR_VENC_UNDEFINED;
                    }

                    for (i = 0; i < 64; i++)
                    {
                        pstMhalRc->stAttrMJPGFixQp.u8YQt[i] = stRc.stAttrMJPGFixQp.u8YQt[i];
                        pstMhalRc->stAttrMJPGFixQp.u8CbCrQt[i] = stRc.stAttrMJPGFixQp.u8CbCrQt[i];
                    }

                    pstMhalRc->eRcMode = E_MHAL_VENC_RC_MODE_JPEGFIXQP;
                    pstMhalRc->stAttrMJPGFixQp.u32Qfactor = pstMiRc->stAttrMjpegFixQp.u32Qfactor;
                    pstMhalRc->stAttrMJPGFixQp.u32SrcFrmRateNum = pstMiRc->stAttrMjpegFixQp.u32SrcFrmRateNum;
                    pstMhalRc->stAttrMJPGFixQp.u32SrcFrmRateDen = pstMiRc->stAttrMjpegFixQp.u32SrcFrmRateDen;
                    pstChnRes->stCtx.u32Gop = 0;
                    pstChnRes->stCtx.u32TargetBitrate = 0;
                    pstChnRes->stCtx.u32SrcFrmRateNum = pstMiRc->stAttrMjpegFixQp.u32SrcFrmRateNum;
                    pstChnRes->stCtx.u32SrcFrmRateDen = pstMiRc->stAttrMjpegFixQp.u32SrcFrmRateDen;
                    break;
                }
                case E_MI_VENC_RC_MODE_MJPEGCBR:
                {
                    MHAL_VENC_RcInfo_t stRc;
                    int i;

                    MHAL_VENC_INIT_PARAM(MHAL_VENC_RcInfo_t, stRc, 3);
                    s32Ret = _MI_VENC_IMPL_MhalVencGetParam(pstChnRes, E_MHAL_VENC_JPEG_RC, &stRc);
                    if (MI_SUCCESS != s32Ret)
                    {
                        DBG_ERR(2634, "dev%u chn%u get param err:0x%x\n", pstChnRes->pstDevRes->u32DevId, pstChnRes->u32ChnId, s32Ret);
                        return MI_ERR_VENC_UNDEFINED;
                    }

                    for (i = 0; i < 64; i++)
                    {
                        pstMhalRc->stAttrMJPGCbr.u8YQt[i] = stRc.stAttrMJPGCbr.u8YQt[i];
                        pstMhalRc->stAttrMJPGCbr.u8CbCrQt[i] = stRc.stAttrMJPGCbr.u8CbCrQt[i];
                    }

                    pstMhalRc->eRcMode = E_MHAL_VENC_RC_MODE_JPEGCBR;
                    pstMhalRc->stAttrMJPGCbr.u32BitRate = pstMiRc->stAttrMjpegCbr.u32BitRate;
                    pstMhalRc->stAttrMJPGCbr.u32MaxQfactor = 90;
                    pstMhalRc->stAttrMJPGCbr.u32MinQfactor = 20;
                    pstMhalRc->stAttrMJPGCbr.u32SrcFrmRateNum = pstMiRc->stAttrMjpegCbr.u32SrcFrmRateNum;
                    pstMhalRc->stAttrMJPGCbr.u32SrcFrmRateDen = pstMiRc->stAttrMjpegCbr.u32SrcFrmRateDen;
                    pstChnRes->stCtx.u32Gop = 0;
                    pstChnRes->stCtx.u32TargetBitrate = pstMiRc->stAttrMjpegCbr.u32BitRate;
                    pstChnRes->stCtx.u32SrcFrmRateNum = pstMiRc->stAttrMjpegCbr.u32SrcFrmRateNum;
                    pstChnRes->stCtx.u32SrcFrmRateDen = pstMiRc->stAttrMjpegCbr.u32SrcFrmRateDen;
                    break;
                }
                case E_MI_VENC_RC_MODE_MJPEGVBR:
                {
                    MHAL_VENC_RcInfo_t stRc;
                    int i;

                    MHAL_VENC_INIT_PARAM(MHAL_VENC_RcInfo_t, stRc, 3);
                    s32Ret = _MI_VENC_IMPL_MhalVencGetParam(pstChnRes, E_MHAL_VENC_JPEG_RC, &stRc);
                    if (MI_SUCCESS != s32Ret)
                    {
                        DBG_ERR(2667, "dev%u chn%u get param err:0x%x\n", pstChnRes->pstDevRes->u32DevId, pstChnRes->u32ChnId, s32Ret);
                        return MI_ERR_VENC_UNDEFINED;
                    }

                    for (i = 0; i < 64; i++)
                    {
                        pstMhalRc->stAttrMJPGVbr.u8YQt[i] = stRc.stAttrMJPGVbr.u8YQt[i];
                        pstMhalRc->stAttrMJPGVbr.u8CbCrQt[i] = stRc.stAttrMJPGVbr.u8CbCrQt[i];
                    }

                    pstMhalRc->eRcMode = E_MHAL_VENC_RC_MODE_JPEGVBR;
                    pstMhalRc->stAttrMJPGVbr.u32MaxBitRate = pstMiRc->stAttrMjpegVbr.u32MaxBitRate;
                    pstMhalRc->stAttrMJPGVbr.u32MaxQfactor = 75;
                    pstMhalRc->stAttrMJPGVbr.u32MinQfactor = 20;
                    pstMhalRc->stAttrMJPGVbr.s32ChangePos = 80;
                    pstMhalRc->stAttrMJPGVbr.u32SrcFrmRateNum = pstMiRc->stAttrMjpegVbr.u32SrcFrmRateNum;
                    pstMhalRc->stAttrMJPGVbr.u32SrcFrmRateDen = pstMiRc->stAttrMjpegVbr.u32SrcFrmRateDen;
                    pstChnRes->stCtx.u32Gop = 0;
                    pstChnRes->stCtx.u32TargetBitrate = pstMiRc->stAttrMjpegVbr.u32MaxBitRate;
                    pstChnRes->stCtx.u32SrcFrmRateNum = pstMiRc->stAttrMjpegVbr.u32SrcFrmRateNum;
                    pstChnRes->stCtx.u32SrcFrmRateDen = pstMiRc->stAttrMjpegVbr.u32SrcFrmRateDen;
                    break;
                }
                default:
                    DBG_WRN(2693, "dev%u chn%u encode type:%d unsupported RC mode %d\n", pstChnRes->pstDevRes->u32DevId,
                            pstChnRes->u32ChnId, pstChnRes->stChnAttr.stVeAttr.eType, pstMiRc->eRcMode);
                    return MI_ERR_VENC_ILLEGAL_PARAM;
            }
            break;
        default:
            DBG_WRN(2700, "dev%u chn%u encode type:%d unsupported\n", pstChnRes->pstDevRes->u32DevId, pstChnRes->u32ChnId,
                    pstChnRes->stChnAttr.stVeAttr.eType);
            return MI_ERR_VENC_ILLEGAL_PARAM;
    }

    return MI_SUCCESS;
}

static MI_S32 _MI_VENC_IMPL_GetRcIdx(MI_VENC_RcAttr_t *pstMiRc, MHAL_VENC_Idx_e *peMhalIdx)
{
    VENC_CHECK_NULL(2710, pstMiRc);

    switch (pstMiRc->eRcMode)
    {
        case E_MI_VENC_RC_MODE_H264CBR:
        case E_MI_VENC_RC_MODE_H264VBR:
        case E_MI_VENC_RC_MODE_H264ABR:
        case E_MI_VENC_RC_MODE_H264FIXQP:
        case E_MI_VENC_RC_MODE_H264AVBR:
        case E_MI_VENC_RC_MODE_H264UBR:
            *peMhalIdx = E_MHAL_VENC_264_RC;
            break;
        case E_MI_VENC_RC_MODE_MJPEGCBR:
        case E_MI_VENC_RC_MODE_MJPEGVBR:
        case E_MI_VENC_RC_MODE_MJPEGFIXQP:
            *peMhalIdx = E_MHAL_VENC_JPEG_RC;
            break;
        case E_MI_VENC_RC_MODE_H265CBR:
        case E_MI_VENC_RC_MODE_H265VBR:
        case E_MI_VENC_RC_MODE_H265FIXQP:
        case E_MI_VENC_RC_MODE_H265AVBR:
        case E_MI_VENC_RC_MODE_H265UBR:
            *peMhalIdx = E_MHAL_VENC_265_RC;
            break;
        default:
            DBG_WRN(2739, "Unsupported RC mode %d\n", pstMiRc->eRcMode);
            return MI_ERR_VENC_ILLEGAL_PARAM;
    }

    return MI_SUCCESS;
}

static MI_S32 _MI_VENC_IMPL_UpdateUbrParam(MI_VENC_IMPL_ChnRes_t *pstChnRes, MHAL_VENC_InOutBuf_t *pstEncBufs)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_VENC_UserRcFrameAttr_t stFrameAttr;
    MI_VENC_UserRcEncParam_t stUserEncParam;
    MHAL_VENC_NextFrameAttr_t stMhalFrameAttr;

    MHAL_VENC_INIT_PARAM(MHAL_VENC_NextFrameAttr_t, stMhalFrameAttr, 1);
    s32Ret = _MI_VENC_IMPL_MhalVencGetParam(pstChnRes, E_MHAL_VENC_NEXT_FRAME_ATTR, &stMhalFrameAttr);
    if (MI_SUCCESS != s32Ret)
    {
        DBG_ERR(2757, "dev%u chn%u get next frame attr failed, %d\n", pstChnRes->pstDevRes->u32DevId, pstChnRes->u32ChnId, s32Ret);
        return MI_ERR_VENC_UNDEFINED;
    }

    stFrameAttr.bLtrFrame = stMhalFrameAttr.bLTRFrame;
    stFrameAttr.eRefType = pstEncBufs->bRequestI ? E_MHAL_VENC_REF_TYPE_BASE_IDR : stMhalFrameAttr.eFrameType;
    stFrameAttr.u32FrameIdx = stMhalFrameAttr.u32FrameIdx;
    stFrameAttr.u32PreFrameBits = pstChnRes->u32PrevSize * 8;
    memset(&stUserEncParam, 0, sizeof(stUserEncParam));

    s32Ret = g_stVencUrCb.rc_calc(pstChnRes->pstDevRes->u32DevId, pstChnRes->u32ChnId, &stFrameAttr, &stUserEncParam);
    if (MI_SUCCESS != s32Ret)
    {
        DBG_ERR(2777, "dev%u chn%u ubr callback return failed, %d\n", pstChnRes->pstDevRes->u32DevId, pstChnRes->u32ChnId, s32Ret);
        return MI_ERR_VENC_UNDEFINED;
    }

    if (stUserEncParam.u8FrameQp > pstChnRes->stUserChnAttr.u32MaxQp || stUserEncParam.u8FrameQp < pstChnRes->stUserChnAttr.u32MinQp)
    {
        DBG_ERR(2785, "dev%u chn%u ubr return Qp[%u] out of range[%u~%u]\n", pstChnRes->pstDevRes->u32DevId, pstChnRes->u32ChnId,
                stUserEncParam.u8FrameQp, pstChnRes->stUserChnAttr.u32MinQp, pstChnRes->stUserChnAttr.u32MaxQp);
        return MI_ERR_VENC_ILLEGAL_PARAM;
    }

    pstChnRes->stUserEncParam.u8FrameQp = stUserEncParam.u8FrameQp;
    pstChnRes->stUserEncParam.u32PicTargetBits = stUserEncParam.u32PicTargetBits;
    pstEncBufs->stUserRcFrame.u8FrameQP = stUserEncParam.u8FrameQp;
    pstEncBufs->stUserRcFrame.u32PicTargetBits = stUserEncParam.u32PicTargetBits;

    return MI_SUCCESS;
}

static MI_S32 _MI_VENC_IMPL_SetMhalMaxResolution(MI_VENC_IMPL_ChnRes_t *pstChnRes, MI_VENC_ChnAttr_t *pstAttr)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MHAL_VENC_IDX eIdxRes;
    mi_venc_Dev_e eDevType;
    MHAL_VENC_Resoluton_t stMHalResolution;
    MI_VENC_IMPL_DevRes_t *pstDevRes = pstChnRes->pstDevRes;

    MHAL_VENC_INIT_PARAM(MHAL_VENC_Resoluton_t, stMHalResolution, 1);

    s32Ret = _MI_VENC_IMPL_GetMaxResolution(pstAttr, &stMHalResolution.u32Width, &stMHalResolution.u32Height);
    if (MI_SUCCESS != s32Ret)
    {
        DBG_ERR(2824, "dev%u chn%u get channel max resolution\n", pstDevRes->u32DevId, pstChnRes->u32ChnId);
        return MI_ERR_VENC_ILLEGAL_PARAM;
    }

    switch (pstAttr->stVeAttr.eType)
    {
        case E_MI_VENC_MODTYPE_H264E:
            eIdxRes = E_MHAL_VENC_264_RESOLUTION;
            break;
        case E_MI_VENC_MODTYPE_H265E:
            eIdxRes = E_MHAL_VENC_265_RESOLUTION;
            break;
        case E_MI_VENC_MODTYPE_JPEGE:
            eIdxRes = E_MHAL_VENC_JPEG_RESOLUTION;
            break;
        default:
            return MI_ERR_VENC_NOT_SUPPORT;
    }

    eDevType = _MI_VENC_IMPL_MappingModType(pstAttr->stVeAttr.eType);
    if (eDevType >= E_MI_VENC_DEV_MAX)
    {
        DBG_ERR(2849, "Dev type:%u error\n", eDevType);
        return MI_ERR_VENC_ILLEGAL_PARAM;
    }

    if (stMHalResolution.u32Width * stMHalResolution.u32Height > pstDevRes->u32DevMaxWidth * pstDevRes->u32DevMaxHeight)
    {
        DBG_ERR(2855, "dev%u chn%u channel max pixel(%d=%dx%d) is over than device max pixel(%d=%dx%d)\n", pstDevRes->u32DevId,
                pstChnRes->u32ChnId, stMHalResolution.u32Width * stMHalResolution.u32Height, stMHalResolution.u32Width,
                stMHalResolution.u32Height, pstDevRes->u32DevMaxWidth * pstDevRes->u32DevMaxHeight, pstDevRes->u32DevMaxWidth,
                pstDevRes->u32DevMaxHeight);
        if (pstDevRes->astSpec[eDevType].u32MaxPixel > pstDevRes->u32DevMaxWidth * pstDevRes->u32DevMaxHeight)
        {
            DBG_WRN(2862, "Please use MI_VENC_CreateDev to set device%d max width&height, max pixel(%d=%dx%d)\n", pstDevRes->u32DevId,
                    pstDevRes->astSpec[eDevType].u32MaxPixel, pstDevRes->astSpec[eDevType].u32MaxWidth,
                    pstDevRes->astSpec[eDevType].u32MaxPixel / pstDevRes->astSpec[eDevType].u32MaxWidth);
        }
        return MI_ERR_VENC_ILLEGAL_PARAM;
    }

    if (stMHalResolution.u32Width > pstDevRes->u32DevMaxWidth)
    {
        DBG_ERR(2873, "dev%u chn%u channel max width(%d) is over than device max width(%d)\n", pstDevRes->u32DevId,
                pstChnRes->u32ChnId, stMHalResolution.u32Width, pstDevRes->u32DevMaxWidth);
        if (pstDevRes->astSpec[eDevType].u32MaxWidth > pstDevRes->u32DevMaxWidth)
        {
            DBG_WRN(2878, "Please use MI_VENC_CreateDev to set device%d max width, max width(%d)\n", pstDevRes->u32DevId,
                    pstDevRes->astSpec[eDevType].u32MaxWidth);
        }
        return MI_ERR_VENC_ILLEGAL_PARAM;
    }

    s32Ret = _MI_VENC_IMPL_MhalVencSetParam(pstChnRes, eIdxRes, &stMHalResolution);
    if (MI_SUCCESS != s32Ret)
    {
        DBG_ERR(2888, "dev%u chn%u err:0x%x\n", pstDevRes->u32DevId, pstChnRes->u32ChnId, s32Ret);
        return MI_ERR_VENC_ILLEGAL_PARAM;
    }

    return s32Ret;
}

static MI_S32 _MI_VENC_IMPL_SetProfile(MI_VENC_IMPL_ChnRes_t *pstChnRes, MI_VENC_ChnAttr_t *pstAttr)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MHAL_VENC_ParamH264Profile_t stH264Profile;

    MHAL_VENC_INIT_PARAM(MHAL_VENC_ParamH264Profile_t, stH264Profile, 1);

    if (E_MI_VENC_MODTYPE_H264E == pstAttr->stVeAttr.eType)
    {
        switch (pstAttr->stVeAttr.stAttrH264e.u32Profile)
        {
            case 0:
                stH264Profile.eProfile = E_MHAL_VENC_264_PROFILE_BP;
                break;
            case 1:
                stH264Profile.eProfile = E_MHAL_VENC_264_PROFILE_MP;
                break;
            case 2:
                stH264Profile.eProfile = E_MHAL_VENC_264_PROFILE_HP;
                break;
            default:
                stH264Profile.eProfile = E_MHAL_VENC_264_PROFILE_HP;
                DBG_WRN(2921, "dev%u chn%u profile:%d is Unsupport, set high profile as default\n", pstChnRes->pstDevRes->u32DevId, pstChnRes->u32ChnId,
                        pstAttr->stVeAttr.stAttrH264e.u32Profile);
                break;
        }

        s32Ret = _MI_VENC_IMPL_MhalVencSetParam(pstChnRes, E_MHAL_VENC_264_PROFILE, &stH264Profile);
        if (MI_SUCCESS != s32Ret)
        {
            DBG_ERR(2928, "dev%u chn%u set profile err\n", pstChnRes->pstDevRes->u32DevId, pstChnRes->u32ChnId);
            return MI_ERR_VENC_ILLEGAL_PARAM;
        }
    }

    return s32Ret;
}

static MI_S32 _MI_VENC_IMPL_UpdateRecordMinAllocSize(MI_VENC_IMPL_ChnRes_t *pstChnRes, MI_VENC_IMPL_TaskInfo_t *pstTaskInfo, MI_BOOL bIFrame)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_U32 u32HeightInBlock;
    MI_U32 u32BlockHeight = 0;
    MI_U32 u32SliceTotalCnt;

    if (bIFrame)
    {
        pstChnRes->u32MinAllocSize = _MI_VENC_IMPL_GetRingPoolIFrameMinAllocBufferSize(pstTaskInfo);
    }
    else
    {
        pstChnRes->u32MinAllocSize = _MI_VENC_IMPL_GetRingPoolMinAllocBufferSize(pstTaskInfo);
    }

    if (!pstChnRes->u32MinAllocSize)
    {
        pstChnRes->u32MinAllocSize = pstChnRes->u32DefaultMinSize;
    }

    s32Ret = mi_sys_RingPool_SetRecordMinAllocSize(pstChnRes->hRingPoolHandle, pstChnRes->u32MinAllocSize);
    if (MI_SUCCESS != s32Ret)
    {
        DBG_ERR(2966, "dev%u chn%u set mini size err:0x%x\n", pstChnRes->pstDevRes->u32DevId, pstChnRes->u32ChnId, s32Ret);
        return MI_ERR_VENC_UNDEFINED;
    }

    if (pstChnRes->bSetSlice && pstChnRes->hRingPoolHandle && !pstChnRes->stCtx.bByFrame
        && !pstChnRes->htmpRingPoolHandle)
    {
        if (pstChnRes->u32SliceRowCnt)
        {
            if (E_MI_VENC_MODTYPE_JPEGE == pstChnRes->stChnAttr.stVeAttr.eType
                || E_MI_VENC_MODTYPE_H264E == pstChnRes->stChnAttr.stVeAttr.eType)
            {
                u32BlockHeight = 16;
            }
            else if (E_MI_VENC_MODTYPE_H265E == pstChnRes->stChnAttr.stVeAttr.eType)
            {
                u32BlockHeight = 32;
            }

            u32HeightInBlock = (*pstChnRes->stCtx.pu32H + u32BlockHeight - 1) / u32BlockHeight;
            u32SliceTotalCnt = ALIGN(u32HeightInBlock, pstChnRes->u32SliceRowCnt) / pstChnRes->u32SliceRowCnt;
            pstChnRes->u32MinAllocSize = pstChnRes->u32MinAllocSize / u32SliceTotalCnt;
        }

        s32Ret = mi_sys_RingPool_SetRecordMinAllocSize(pstChnRes->hRingPoolHandle, pstChnRes->u32MinAllocSize);
        if (MI_SUCCESS != s32Ret)
        {
            DBG_ERR(2993, "dev%u chn%u set mini size err:0x%x\n", pstChnRes->pstDevRes->u32DevId, pstChnRes->u32ChnId, s32Ret);
            return MI_ERR_VENC_UNDEFINED;
        }

        pstChnRes->bSetSlice = FALSE;
    }

    return s32Ret;
}

static MI_S32 _MI_VENC_IMPL_SetRestartInterval(MI_VENC_IMPL_ChnRes_t *pstChnRes, MI_VENC_ChnAttr_t *pstAttr)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MHAL_VENC_RestartInterval_t stRestartInterval;

    MHAL_VENC_INIT_PARAM(MHAL_VENC_RestartInterval_t, stRestartInterval, 2);

    if (E_MI_VENC_MODTYPE_JPEGE == pstAttr->stVeAttr.eType)
    {
        stRestartInterval.u32RestartIntervalRowCount = pstAttr->stVeAttr.stAttrJpeg.u32RestartMakerPerRowCnt;

        if (stRestartInterval.u32RestartIntervalRowCount
            && stRestartInterval.u32RestartIntervalRowCount < ALIGN(pstAttr->stVeAttr.stAttrJpeg.u32PicHeight, 16) / 16
            && !pstChnRes->stCtx.bByFrame)
        {
            stRestartInterval.bRstIrqEnable = TRUE;
        }

        s32Ret = _MI_VENC_IMPL_MhalVencSetParam(pstChnRes, E_MHAL_VENC_JPEG_RESTART_INTERVAL, &stRestartInterval);
        if (MI_SUCCESS != s32Ret)
        {
            DBG_ERR(3027, "dev%u chn%u set jpeg restart interval err:0x%x\n", pstChnRes->pstDevRes->u32DevId, pstChnRes->u32ChnId, s32Ret);
            return MI_ERR_VENC_ILLEGAL_PARAM;
        }

        pstChnRes->u32SliceRowCnt = stRestartInterval.u32RestartIntervalRowCount;
        pstChnRes->bSetSlice = TRUE;
    }

    return s32Ret;
}

static inline MI_S32 _MI_VENC_IMPL_SetSadConfig(MI_VENC_IMPL_ChnRes_t *pstChnRes)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_U16 u16HSclDownRatio = 0;
    MI_U16 u16VSclDownRatio = 0;

    if (_MI_VENC_IMPL_IsChipV5())
    {
        MHAL_VENC_SAD_CFG_t stSadCfg;

        MHAL_VENC_INIT_PARAM(MHAL_VENC_SAD_CFG_t, stSadCfg, 1);
        if (E_MI_VENC_RC_MODE_H264AVBR == pstChnRes->stChnAttr.stRcAttr.eRcMode
            || E_MI_VENC_RC_MODE_H265AVBR == pstChnRes->stChnAttr.stRcAttr.eRcMode)
        {
            stSadCfg.bEnable = TRUE;
        }

        while ((*pstChnRes->stCtx.pu32W >> u16HSclDownRatio) > 1024)
        {
            u16HSclDownRatio++;
        }
        while ((*pstChnRes->stCtx.pu32H >> u16VSclDownRatio) > 1024)
        {
            u16VSclDownRatio++;
        }
        if (!u16HSclDownRatio)
        {
            u16HSclDownRatio = 1;
        }
        stSadCfg.eHScaleDownRatio = (MHAL_VENC_Scale_Down_Ratio_e)u16HSclDownRatio;
        stSadCfg.eVScaleDownRatio = (MHAL_VENC_Scale_Down_Ratio_e)u16VSclDownRatio;

        s32Ret = _MI_VENC_IMPL_MhalVencSetParam(pstChnRes, E_MHAL_VENC_SAD_CFG, &stSadCfg);
    }

    return s32Ret;
}

static MI_S32 _MI_VENC_IMPL_ConfigVeAttr(MI_VENC_IMPL_ChnRes_t *pstChnRes, MI_VENC_ChnAttr_t *pstAttr)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MHAL_VENC_IDX eIdxRes;
    MHAL_VENC_Resoluton_t stMHalResolution;

    VENC_CHECK_NULL(3090, pstChnRes);
    VENC_CHECK_NULL(3091, pstAttr);

    MHAL_VENC_INIT_PARAM(MHAL_VENC_Resoluton_t, stMHalResolution, 1);

    if (E_MI_SYS_PIXEL_FRAME_YUV_SEMIPLANAR_420 == pstChnRes->eInputFormat)
    {
        stMHalResolution.eFmt = E_MHAL_VENC_FMT_NV12;
    }
    else if (E_MI_VENC_MODTYPE_JPEGE == pstAttr->stVeAttr.eType && E_MI_SYS_PIXEL_FRAME_YUV422_YUYV == pstChnRes->eInputFormat)
    {
        stMHalResolution.eFmt = E_MHAL_VENC_FMT_YUYV;
    }
    else if (E_MI_VENC_MODTYPE_JPEGE == pstAttr->stVeAttr.eType && E_MI_SYS_PIXEL_FRAME_YUV_SEMIPLANAR_420_NV21 == pstChnRes->eInputFormat)
    {
        stMHalResolution.eFmt = E_MHAL_VENC_FMT_NV21;
    }
    else
    {
        DBG_ERR(3111, "dev%u chn%u YUV Format not support, use NV12 by default\n", pstChnRes->pstDevRes->u32DevId, pstChnRes->u32ChnId);
    }

    switch (pstAttr->stVeAttr.eType)
    {
        case E_MI_VENC_MODTYPE_H264E:
            eIdxRes = E_MHAL_VENC_264_RESOLUTION;
            break;
        case E_MI_VENC_MODTYPE_H265E:
            eIdxRes = E_MHAL_VENC_265_RESOLUTION;
            break;
        case E_MI_VENC_MODTYPE_JPEGE:
            eIdxRes = E_MHAL_VENC_JPEG_RESOLUTION;
            break;
        default:
            DBG_ERR(3130, "dev%u chn%u unsupport eType:%u\n", pstChnRes->pstDevRes->u32DevId, pstChnRes->u32ChnId, pstAttr->stVeAttr.eType);
            return MI_ERR_VENC_NOT_SUPPORT;
    }

    s32Ret = _MI_VENC_IMPL_GetResolution(pstAttr, &stMHalResolution.u32Width, &stMHalResolution.u32Height);
    if (MI_SUCCESS != s32Ret)
    {
        DBG_ERR(3138, "dev%u chn%u get resolution err:0x%x\n", pstChnRes->pstDevRes->u32DevId, pstChnRes->u32ChnId, s32Ret);
        return MI_ERR_VENC_ILLEGAL_PARAM;
    }

    s32Ret = _MI_VENC_IMPL_MhalVencSetParam(pstChnRes, eIdxRes, &stMHalResolution);
    if (MI_SUCCESS != s32Ret)
    {
        DBG_ERR(3145, "dev%u chn%u set resolution err:0x%x\n", pstChnRes->pstDevRes->u32DevId, pstChnRes->u32ChnId, s32Ret);
        return MI_ERR_VENC_ILLEGAL_PARAM;
    }

    s32Ret = _MI_VENC_IMPL_SetProfile(pstChnRes, pstAttr);
    if (MI_SUCCESS != s32Ret)
    {
        DBG_ERR(3152, "dev%u chn%u set profile err:0x%x\n", pstChnRes->pstDevRes->u32DevId, pstChnRes->u32ChnId, s32Ret);
        return MI_ERR_VENC_ILLEGAL_PARAM;
    }

    s32Ret = _MI_VENC_IMPL_SetRestartInterval(pstChnRes, pstAttr);
    if (MI_SUCCESS != s32Ret)
    {
        DBG_ERR(3159, "dev%u chn%u set jpeg restart interval err:0x%x\n", pstChnRes->pstDevRes->u32DevId, pstChnRes->u32ChnId, s32Ret);
        return MI_ERR_VENC_ILLEGAL_PARAM;
    }

    return s32Ret;
}

static MI_S32 _MI_VENC_IMPL_ConfigRcAttr(MI_VENC_IMPL_ChnRes_t *pstChnRes, MI_VENC_ChnAttr_t *pstAttr)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MHAL_VENC_IDX eIdxRcExpected;
    MHAL_VENC_IDX eIdxRcIn;
    MHAL_VENC_RcInfo_t stMhalRcInfo;

    VENC_CHECK_NULL(3174, pstChnRes);
    VENC_CHECK_NULL(3175, pstAttr);

    MHAL_VENC_INIT_PARAM(MHAL_VENC_RcInfo_t, stMhalRcInfo, 3);

    switch (pstAttr->stVeAttr.eType)
    {
        case E_MI_VENC_MODTYPE_H264E:
            eIdxRcExpected = E_MHAL_VENC_264_RC;
            break;
        case E_MI_VENC_MODTYPE_H265E:
            eIdxRcExpected = E_MHAL_VENC_265_RC;
            break;
        case E_MI_VENC_MODTYPE_JPEGE:
            eIdxRcExpected = E_MHAL_VENC_JPEG_RC;
            break;
        default:
            DBG_ERR(3194, "dev%u chn%u not support eType:%u\n", pstChnRes->pstDevRes->u32DevId, pstChnRes->u32ChnId, pstAttr->stVeAttr.eType);
            return MI_ERR_VENC_NOT_SUPPORT;
    }

    s32Ret = _MI_VENC_IMPL_ConvertRc(pstChnRes, &pstAttr->stRcAttr, &stMhalRcInfo);
    if (MI_SUCCESS == s32Ret)
    {
        s32Ret = _MI_VENC_IMPL_GetRcIdx(&pstAttr->stRcAttr, (MHAL_VENC_Idx_e *)&eIdxRcIn);
        if (MI_SUCCESS == s32Ret)
        {
            if (eIdxRcIn != eIdxRcExpected)
            {
                DBG_ERR(3207, "dev%u chn%u input RC attr type:%d does not match with expected type:%d\n", pstChnRes->pstDevRes->u32DevId, pstChnRes->u32ChnId,
                        eIdxRcIn, eIdxRcExpected);
                return MI_ERR_VENC_ILLEGAL_PARAM;
            }

            s32Ret = _MI_VENC_IMPL_MhalVencSetParam(pstChnRes, eIdxRcExpected, &stMhalRcInfo);
            if (MI_SUCCESS != s32Ret)
            {
                DBG_ERR(3215, "dev%u chn%u set RC err:0x%x\n", pstChnRes->pstDevRes->u32DevId, pstChnRes->u32ChnId, s32Ret);
                return MI_ERR_VENC_ILLEGAL_PARAM;
            }
        }
    }

    s32Ret = _MI_VENC_IMPL_SetSadConfig(pstChnRes);
    if (MI_SUCCESS != s32Ret)
    {
        DBG_ERR(3224, "dev%u chn%u set Sad err:0x%x\n", pstChnRes->pstDevRes->u32DevId, pstChnRes->u32ChnId, s32Ret);
        return s32Ret;
    }

    return s32Ret;
}

static MI_S32 _MI_VENC_IMPL_ConfigInstance(MI_VENC_IMPL_ChnRes_t *pstChnRes, MI_VENC_ChnAttr_t *pstAttr)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MHAL_VENC_IDX eIdxRes;
    MHAL_VENC_IDX eIdxRcExpected;
    MHAL_VENC_IDX eIdxRcIn;
    MHAL_VENC_Resoluton_t stMHalResolution;
    MHAL_VENC_RcInfo_t stMhalRcInfo;

    VENC_CHECK_NULL(3238, pstChnRes);
    VENC_CHECK_NULL(3239, pstAttr);

    MHAL_VENC_INIT_PARAM(MHAL_VENC_Resoluton_t, stMHalResolution, 1);
    MHAL_VENC_INIT_PARAM(MHAL_VENC_RcInfo_t, stMhalRcInfo, 3);

    if (E_MI_SYS_PIXEL_FRAME_YUV_SEMIPLANAR_420 == pstChnRes->eInputFormat)
    {
        stMHalResolution.eFmt = E_MHAL_VENC_FMT_NV12;
    }
    else if (E_MI_VENC_MODTYPE_JPEGE == pstAttr->stVeAttr.eType && E_MI_SYS_PIXEL_FRAME_YUV422_YUYV == pstChnRes->eInputFormat)
    {
        stMHalResolution.eFmt = E_MHAL_VENC_FMT_YUYV;
    }
    else if (E_MI_VENC_MODTYPE_JPEGE == pstAttr->stVeAttr.eType && E_MI_SYS_PIXEL_FRAME_YUV_SEMIPLANAR_420_NV21 == pstChnRes->eInputFormat)
    {
        stMHalResolution.eFmt = E_MHAL_VENC_FMT_NV21;
    }
    else
    {
        DBG_WRN(3260, "dev%u chn%u YUV Format not support, use NV12 by default\n", pstChnRes->pstDevRes->u32DevId, pstChnRes->u32ChnId);
    }

    s32Ret = _MI_VENC_IMPL_GetResolution(pstAttr, &stMHalResolution.u32Width, &stMHalResolution.u32Height);
    if (MI_SUCCESS != s32Ret)
    {
        DBG_ERR(3267, "dev%u chn%u get resolution err:0x%x\n", pstChnRes->pstDevRes->u32DevId, pstChnRes->u32ChnId, s32Ret);
        return MI_ERR_VENC_ILLEGAL_PARAM;
    }

    switch (pstAttr->stVeAttr.eType)
    {
        case E_MI_VENC_MODTYPE_H264E:
            eIdxRes = E_MHAL_VENC_264_RESOLUTION;
            eIdxRcExpected = E_MHAL_VENC_264_RC;
            break;
        case E_MI_VENC_MODTYPE_H265E:
            eIdxRes = E_MHAL_VENC_265_RESOLUTION;
            eIdxRcExpected = E_MHAL_VENC_265_RC;
            break;
        case E_MI_VENC_MODTYPE_JPEGE:
            eIdxRes = E_MHAL_VENC_JPEG_RESOLUTION;
            eIdxRcExpected = E_MHAL_VENC_JPEG_RC;
            break;
        default:
            DBG_ERR(3289, "dev%u chn%u unsupport eType:%u\n", pstChnRes->pstDevRes->u32DevId, pstChnRes->u32ChnId, pstAttr->stVeAttr.eType);
            return MI_ERR_VENC_NOT_SUPPORT;
    }

    s32Ret = _MI_VENC_IMPL_ConvertRc(pstChnRes, &pstAttr->stRcAttr, &stMhalRcInfo);
    if (MI_SUCCESS == s32Ret)
    {
        s32Ret = _MI_VENC_IMPL_GetRcIdx(&pstAttr->stRcAttr, (MHAL_VENC_Idx_e *)&eIdxRcIn);
        if (MI_SUCCESS == s32Ret)
        {
            if (eIdxRcIn != eIdxRcExpected)
            {
                DBG_ERR(3302, "dev%u chn%u input RC attr type:%d does not match with expected type:%d\n", pstChnRes->pstDevRes->u32DevId, pstChnRes->u32ChnId,
                        eIdxRcIn, eIdxRcExpected);
                return MI_ERR_VENC_ILLEGAL_PARAM;
            }

            s32Ret = _MI_VENC_IMPL_MhalVencSetParam(pstChnRes, eIdxRes, &stMHalResolution);
            if (MI_SUCCESS != s32Ret)
            {
                DBG_ERR(3310, "dev%u chn%u set resolution err:0x%x\n", pstChnRes->pstDevRes->u32DevId, pstChnRes->u32ChnId, s32Ret);
                return MI_ERR_VENC_ILLEGAL_PARAM;
            }

            s32Ret = _MI_VENC_IMPL_MhalVencSetParam(pstChnRes, eIdxRcExpected, &stMhalRcInfo);
            if (MI_SUCCESS != s32Ret)
            {
                DBG_ERR(3318, "dev%u chn%u set RC err:0x%x\n", pstChnRes->pstDevRes->u32DevId, pstChnRes->u32ChnId, s32Ret);
                return MI_ERR_VENC_ILLEGAL_PARAM;
            }
        }
    }

    s32Ret = _MI_VENC_IMPL_SetProfile(pstChnRes, pstAttr);
    if (MI_SUCCESS != s32Ret)
    {
        DBG_ERR(3327, "dev%u chn%u set profile err:0x%x\n", pstChnRes->pstDevRes->u32DevId, pstChnRes->u32ChnId, s32Ret);
        return MI_ERR_VENC_ILLEGAL_PARAM;
    }

    s32Ret = _MI_VENC_IMPL_SetRestartInterval(pstChnRes, pstAttr);
    if (MI_SUCCESS != s32Ret)
    {
        DBG_ERR(3334, "dev%u chn%u set jpeg restart interval err:0x%x\n", pstChnRes->pstDevRes->u32DevId, pstChnRes->u32ChnId, s32Ret);
        return MI_ERR_VENC_ILLEGAL_PARAM;
    }

    return s32Ret;
}

static inline MI_S32 _MI_VENC_IMPL_CalChnStdBufsize(MI_VENC_IMPL_ChnRes_t *pstChnRes, MI_U32 *pu32BufSize)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_U32 u32Ratio;
    MI_U32 u32PicWidth;
    MI_U32 u32PicHeight;

    MI_VENC_BUG_ON(3351, !pu32BufSize);

    s32Ret = _MI_VENC_IMPL_GetMaxResolution(&pstChnRes->stChnAttr, &u32PicWidth, &u32PicHeight);
    if (MI_SUCCESS != s32Ret)
    {
        DBG_ERR(3356, "dev%u chn%u get resolution err:0x%x\n", pstChnRes->pstDevRes->u32DevId, pstChnRes->u32ChnId, s32Ret);
        return MI_ERR_VENC_ILLEGAL_PARAM;
    }

    u32Ratio = 2;
    *pu32BufSize = u32PicWidth * u32PicHeight / u32Ratio;
    if (*pu32BufSize <= 153600)
    {
        *pu32BufSize = *pu32BufSize * u32Ratio;
    }

    return s32Ret;
}

static inline MI_S32 _MI_VENC_IMPL_CalChnBufsize(MI_VENC_IMPL_ChnRes_t *pstChnRes)
{
    MI_S32 s32Ret = MI_SUCCESS;

    MI_VENC_BUG_ON(3378, !pstChnRes);

    if (!pstChnRes->u32BufSize)
    {
        s32Ret = _MI_VENC_IMPL_CalChnStdBufsize(pstChnRes, &pstChnRes->u32BufSize);
    }
    if (g_stMiVencModParam.max_ring_pool_size > 0)
    {
        pstChnRes->u32BufSize = g_stMiVencModParam.max_ring_pool_size;
    }

    return s32Ret;
}

static inline MI_S32 _MI_VENC_IMPL_CalcMinAllocSize(MI_VENC_IMPL_ChnRes_t *pstChnRes, MI_U32 *pu32MinAllocSize)
{
    MI_S32 s32Ret = MI_SUCCESS;

    MI_VENC_BUG_ON(3500, !pstChnRes->u32BufSize);
    MI_VENC_BUG_ON(3502, pstChnRes->u32MaxStrmCnt == 0);
    *pu32MinAllocSize = (pstChnRes->u32BufSize / pstChnRes->u32MaxStrmCnt < pstChnRes->u32BufSize / 9)
                            ? pstChnRes->u32BufSize / pstChnRes->u32MaxStrmCnt
                            : pstChnRes->u32BufSize / 9;
    pstChnRes->u32DefaultMinSize = *pu32MinAllocSize;

    return s32Ret;
}

static MI_S32 _MI_VENC_IMPL_FreeCustMap(MI_VENC_IMPL_ChnRes_t *pstChnRes)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_U32 u32CustMapIndex;

    for (u32CustMapIndex = 0; u32CustMapIndex < 2; u32CustMapIndex++)
    {
        if (pstChnRes->stCustMap[u32CustMapIndex].pVirAddr)
        {
            mi_sys_UnVmap(pstChnRes->stCustMap[u32CustMapIndex].pVirAddr);
        }

        if (pstChnRes->stCustMap[u32CustMapIndex].phyAddr)
        {
            s32Ret = mi_sys_PrivateDevChnHeapFree(pstChnRes->pstDevRes->hMiDev, pstChnRes->u32ChnId,
                                                  pstChnRes->stCustMap[u32CustMapIndex].phyAddr);
            if (MI_SUCCESS != s32Ret)
            {
                DBG_ERR(3529, "dev%u chn%u FreeChnHeap err:0x%x\n", pstChnRes->pstDevRes->u32DevId, pstChnRes->u32ChnId, s32Ret);
                return s32Ret;
            }
        }

        pstChnRes->stCustMap[u32CustMapIndex].phyAddr = 0;
        pstChnRes->stCustMap[u32CustMapIndex].pVirAddr = NULL;
        CamOsAtomicSet(&pstChnRes->stCustMap[u32CustMapIndex].u32RefCnt, 0);
    }

    return s32Ret;
}

static MI_S32 _MI_VENC_IMPL_FreeChnMemory(MI_VENC_IMPL_ChnRes_t *pstChnRes)
{
    MI_S32 s32Ret = MI_ERR_VENC_NULL_PTR;
    int index;

    if (pstChnRes)
    {

        if (pstChnRes->stAlMemInfo.pVirAddr)
        {
            mi_sys_VFlushInvCache(pstChnRes->stAlMemInfo.pVirAddr, pstChnRes->stAlMemInfo.u32BufSize);
            mi_sys_UnVmap(pstChnRes->stAlMemInfo.pVirAddr);
            pstChnRes->stAlMemInfo.pVirAddr = NULL;
        }

        if (pstChnRes->stAlMemInfo.phyAddr)
        {
            mi_sys_PrivateDevChnHeapFree(pstChnRes->pstDevRes->hMiDev, pstChnRes->u32ChnId, pstChnRes->stAlMemInfo.phyAddr);
            pstChnRes->stAlMemInfo.phyAddr = 0;
        }

        if (pstChnRes->stRefMemInfo.phyAddr)
        {
            mi_sys_PrivateDevChnHeapFree(pstChnRes->pstDevRes->hMiDev, pstChnRes->u32ChnId, pstChnRes->stRefMemInfo.phyAddr);
            pstChnRes->stRefMemInfo.phyAddr = 0;
        }

        if (pstChnRes->stMfCodecInfo.phyAddr)
        {
            mi_sys_PrivateDevChnHeapFree(pstChnRes->pstDevRes->hMiDev, pstChnRes->u32ChnId, pstChnRes->stMfCodecInfo.phyAddr);
            pstChnRes->stMfCodecInfo.phyAddr = 0;
        }

        for (index = 0; index < pstChnRes->u32RefBufNum; index++)
        {
            if (pstChnRes->stRefMemSplitInfo[index].phyAddr)
            {
                mi_sys_PrivateDevChnHeapFree(pstChnRes->pstDevRes->hMiDev, pstChnRes->u32ChnId,
                                             pstChnRes->stRefMemSplitInfo[index].phyAddr);
                pstChnRes->stRefMemSplitInfo[index].phyAddr = 0;
            }
        }

        s32Ret = MI_SUCCESS;
    }

    return s32Ret;
}

static inline MI_S32 _MI_VENC_IMPL_FreeRingPool(MI_VENC_IMPL_ChnRes_t *pstChnRes)
{
    MI_S32 s32Ret = MI_SUCCESS;

    if (pstChnRes)
    {
        if (pstChnRes->hRingPoolHandle)
        {
            CamOsTsemDown(&pstChnRes->stPollSemlock);
            MI_VENC_BUG_ON(3611, mi_sys_RingPool_Destroy(pstChnRes->pstDevRes->hMiDev, pstChnRes->u32ChnId, pstChnRes->hRingPoolHandle));
            pstChnRes->hRingPoolHandle = NULL;
            CamOsTsemUp(&pstChnRes->stPollSemlock);
        }

        if (pstChnRes->htmpRingPoolHandle)
        {
            MI_VENC_BUG_ON(3619, mi_sys_RingPool_Destroy(pstChnRes->pstDevRes->hMiDev, pstChnRes->u32ChnId, pstChnRes->htmpRingPoolHandle));
            pstChnRes->htmpRingPoolHandle = NULL;
            pstChnRes->bNextFreehtmpRingPoolHandle = FALSE;
        }
    }

    return s32Ret;
}

static MI_S32 _MI_VENC_IMPL_CreateRingPool(MI_VENC_IMPL_ChnRes_t *pstChnRes)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_SYS_RingPool_Config_t stRingPoolConfig;
    MI_U8 u8MMAHeapName[32];
    MI_U8 *pu8MMAHeapName = u8MMAHeapName;
    char szBufName[32] = {0};

    memset(u8MMAHeapName, 0, sizeof(u8MMAHeapName));
    s32Ret = mi_sys_GetChnMMAConf(E_MI_MODULE_ID_VENC, pstChnRes->pstDevRes->u32DevId, pstChnRes->u32ChnId, u8MMAHeapName,
                                  sizeof(u8MMAHeapName));
    if (MI_SUCCESS != s32Ret)
    {
        DBG_ERR(3665, "dev%u chn%u GetChnMMAConf err:0x%x\n", pstChnRes->pstDevRes->u32DevId, pstChnRes->u32ChnId, s32Ret);
        return s32Ret;
    }

    if (u8MMAHeapName[0] == 0)
    {
        pu8MMAHeapName = NULL;
    }

    if (!pstChnRes->hRingPoolHandle)
    {
        _MI_VENC_IMPL_CalChnBufsize(pstChnRes);
        stRingPoolConfig.u32SizeOfPool = pstChnRes->u32BufSize;
        _MI_VENC_IMPL_CalcMinAllocSize(pstChnRes, &stRingPoolConfig.u32MinAllocSize);

        stRingPoolConfig.u32Alignment = 32;
        stRingPoolConfig.OnContentAvailable = NULL;
        stRingPoolConfig.OnFreeSpaceAvailable = NULL;
        stRingPoolConfig.pDrvPrivateData = NULL;
        stRingPoolConfig.bNonIsrUsageOnly = FALSE;
        stRingPoolConfig.u32RingPoolNum = pstChnRes->u8MaxTaskCnt;
        stRingPoolConfig.bByFrame = pstChnRes->stCtx.bByFrame;
        CamOsSnprintf(szBufName, sizeof(szBufName), "venc-ring-mem%d", pstChnRes->u32ChnId);

        CamOsTsemDown(&pstChnRes->stPollSemlock);
        s32Ret = mi_sys_RingPool_Create(pstChnRes->pstDevRes->hMiDev, pstChnRes->u32ChnId, pu8MMAHeapName, (MI_U8 *)szBufName,
                                        &stRingPoolConfig, &pstChnRes->hRingPoolHandle);
        CamOsTsemUp(&pstChnRes->stPollSemlock);

        pstChnRes->u32BufSize = stRingPoolConfig.u32SizeOfPool;
        pstChnRes->u32MinAllocSize = stRingPoolConfig.u32MinAllocSize;
    }

    return s32Ret;
}

static MI_S32 _MI_VENC_IMPL_AllocBuf(MI_VENC_IMPL_ChnRes_t *pstChnRes)
{
    MI_S32 s32Ret = MI_SUCCESS;
    char szBufName[32] = {0};
    MI_U8 index;

    MHAL_VENC_INIT_PARAM(MHAL_VENC_InternalBuf_t, pstChnRes->stVencInternalBuf, 2);

    s32Ret = _MI_VENC_IMPL_MhalVencQueryBufSize(pstChnRes, &pstChnRes->stVencInternalBuf);
    if (MI_SUCCESS != s32Ret)
    {
        DBG_ERR(3740, "dev%u chn%u QueryBufSize err:0x%x\n", pstChnRes->pstDevRes->u32DevId, pstChnRes->u32ChnId, s32Ret);
        return MI_ERR_VENC_NOTREADY;
    }

    pstChnRes->stAlMemInfo.u32BufSize = pstChnRes->stVencInternalBuf.u32IntrAlBufSize;
    pstChnRes->stRefMemInfo.u32BufSize = pstChnRes->stVencInternalBuf.u32IntrRefBufSize;

    if (pstChnRes->stVencInternalBuf.u32IntrAlBufSize)
    {
        if (!pstChnRes->stAlMemInfo.phyAddr && !pstChnRes->stAlMemInfo.pVirAddr)
        {
            CamOsSnprintf(szBufName, sizeof(szBufName), "venc-algo-mem%d", pstChnRes->u32ChnId);
            s32Ret = mi_sys_PrivateDevChnHeapAlloc(pstChnRes->pstDevRes->hMiDev, pstChnRes->u32ChnId, NULL, (MI_U8 *)szBufName,
                                                   pstChnRes->stVencInternalBuf.u32IntrAlBufSize,
                                                   &pstChnRes->stAlMemInfo.phyAddr, FALSE);
            if (MI_SUCCESS != s32Ret)
            {
                DBG_ERR(3758, "dev%u chn%u AllocChnHeap %s err:0x%x\n", pstChnRes->pstDevRes->u32DevId, pstChnRes->u32ChnId, szBufName, s32Ret);
                return MI_ERR_VENC_NOTREADY;
            }

            pstChnRes->stAlMemInfo.pVirAddr =
                mi_sys_Vmap(pstChnRes->stAlMemInfo.phyAddr, pstChnRes->stAlMemInfo.u32BufSize, TRUE);
            if (!pstChnRes->stAlMemInfo.pVirAddr)
            {
                mi_sys_PrivateDevChnHeapFree(pstChnRes->pstDevRes->hMiDev, pstChnRes->u32ChnId, pstChnRes->stAlMemInfo.phyAddr);
                pstChnRes->stAlMemInfo.phyAddr = 0;
                DBG_ERR(3771, "dev%u chn%u null stAlMemInfo.pVirAddr\n", pstChnRes->pstDevRes->u32DevId, pstChnRes->u32ChnId);
                return MI_ERR_VENC_NOTREADY;
            }

        }
    }

    if (pstChnRes->stVencInternalBuf.u32IntrRefBufSize)
    {
        if (!pstChnRes->stVencInternalBuf.u32RefBufNum)
        {
            DBG_ERR(3787, "dev%u chn%u split u32RefBufNum %u must > 0 \n", pstChnRes->pstDevRes->u32DevId, pstChnRes->u32ChnId,
                    pstChnRes->stVencInternalBuf.u32RefBufNum);
            return MI_ERR_VENC_NOTREADY;
        }

        pstChnRes->u32RefBufNum = pstChnRes->stVencInternalBuf.u32RefBufNum;

        if (!pstChnRes->stMfCodecInfo.phyAddr)
        {
            CamOsSnprintf(szBufName, sizeof(szBufName), "venc-mfc-mem%d", pstChnRes->u32ChnId);
            s32Ret = mi_sys_PrivateDevChnHeapAlloc(pstChnRes->pstDevRes->hMiDev, pstChnRes->u32ChnId, NULL, (MI_U8 *)szBufName,
                                                   pstChnRes->stVencInternalBuf.stMfcodec.u32Size,
                                                   &pstChnRes->stMfCodecInfo.phyAddr, FALSE);
            if (MI_SUCCESS != s32Ret)
            {
                goto ALLOC_FAIL;
            }
            pstChnRes->stVencInternalBuf.stMfcodec.u64phyAddress = pstChnRes->stMfCodecInfo.phyAddr;
        }

        for (index = 0; index < pstChnRes->stVencInternalBuf.u32RefBufNum; index++)
        {
            CamOsSnprintf(szBufName, sizeof(szBufName), "venc-ref-mem%d-%d", pstChnRes->u32ChnId, index);
            s32Ret = mi_sys_PrivateDevChnHeapAlloc(pstChnRes->pstDevRes->hMiDev, pstChnRes->u32ChnId, NULL, (MI_U8 *)szBufName,
                                                   pstChnRes->stVencInternalBuf.stRefBuf[index].u32Size,
                                                   &pstChnRes->stRefMemSplitInfo[index].phyAddr, FALSE);
            if (MI_SUCCESS != s32Ret)
            {
                goto ALLOC_FAIL;
            }
            pstChnRes->stVencInternalBuf.stRefBuf[index].u64phyAddress = pstChnRes->stRefMemSplitInfo[index].phyAddr;
        }
    }

    pstChnRes->stVencInternalBuf.phyIntrAlPhyBuf = pstChnRes->stAlMemInfo.phyAddr;
    pstChnRes->stVencInternalBuf.pIntrAlVirBuf = pstChnRes->stAlMemInfo.pVirAddr;

    return MI_SUCCESS;

ALLOC_FAIL:
    _MI_VENC_IMPL_FreeChnMemory(pstChnRes);
    DBG_ERR(3852, "dev%u chn%u buf:%s err:0x%x\n", pstChnRes->pstDevRes->u32DevId, pstChnRes->u32ChnId, szBufName, s32Ret);
    return MI_ERR_VENC_NOTREADY;
}

static inline MI_S32 _MI_VENC_IMPL_CreateMemCmdq(MI_VENC_IMPL_DevRes_t *pstDevRes)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_U8 u8RgnCmdqIdx;

    if (pstDevRes == NULL || !_MI_VENC_IMPL_IsH26xDevice(pstDevRes->u32DevId) || !g_stMiVencModParam.enable_mem_cmdq)
    {
        return s32Ret;
    }

    for (u8RgnCmdqIdx = 0; u8RgnCmdqIdx < ARRAY_SIZE(pstDevRes->stRgnCmdq); u8RgnCmdqIdx++)
    {
        MHAL_CMDQ_BufDescript_t stBufDescript;
        MHAL_VENC_ParamInt_t stParamInit;

        if (pstDevRes->stRgnCmdq[u8RgnCmdqIdx].pstCmdq)
        {
            continue;
        }
        MHAL_VENC_INIT_PARAM(MHAL_VENC_ParamInt_t, stParamInit, 1);
        s32Ret = _MI_VENC_IMPL_MhalVencGetDevConfig(pstDevRes, E_MI_VENC_DEV_H264, E_MHAL_VENC_HW_CMDQ_BUF_LEN,
                                                    (MHAL_VENC_Param_t *)&stParamInit);
        if (s32Ret != MI_SUCCESS)
        {
            DBG_ERR(3876, "Unable to get cmdq buffer size err:0x%x\n", s32Ret);
            MI_VENC_BUG_ON(3877, 1);
        }
        memset(&stBufDescript, 0, sizeof(stBufDescript));
        stBufDescript.u32CmdqBufSize = stParamInit.u32Val;
        stBufDescript.u32CmdqBufSize += mi_rgn_GetCmdqSize(E_MI_RGN_SRC_TYPE_VENC);
        stBufDescript.u32CmdqBufSizeAlign = 8;
        pstDevRes->stRgnCmdq[u8RgnCmdqIdx].pstCmdq = MHAL_CMDQ_CreateMemoryScriptCmdq(&stBufDescript);
        pstDevRes->stRgnCmdq[u8RgnCmdqIdx].bCmdqFree = TRUE;
    }

    return s32Ret;
}

static inline MI_S32 _MI_VENC_IMPL_DestroyMemCmdq(MI_VENC_IMPL_DevRes_t *pstDevRes)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_U8 u8RgnCmdqIdx;

    if (pstDevRes == NULL || !_MI_VENC_IMPL_IsH26xDevice(pstDevRes->u32DevId) || !g_stMiVencModParam.enable_mem_cmdq)
    {
        return s32Ret;
    }

    for (u8RgnCmdqIdx = 0; u8RgnCmdqIdx < ARRAY_SIZE(pstDevRes->stRgnCmdq); u8RgnCmdqIdx++)
    {
        if (pstDevRes->stRgnCmdq[u8RgnCmdqIdx].pstCmdq)
        {
            MHAL_CMDQ_DestoryMemoryScriptCmdq(pstDevRes->stRgnCmdq[u8RgnCmdqIdx].pstCmdq);
            pstDevRes->stRgnCmdq[u8RgnCmdqIdx].pstCmdq = NULL;
            pstDevRes->stRgnCmdq[u8RgnCmdqIdx].bCmdqFree = FALSE;
        }
    }

    return s32Ret;
}

static MI_S32 _MI_VENC_IMPL_SetVui(MI_VENC_IMPL_ChnRes_t *pstChnRes)
{
    MI_S32 s32Ret = MI_SUCCESS;

    if (E_MI_VENC_MODTYPE_H264E == pstChnRes->stChnAttr.stVeAttr.eType)
        s32Ret = _MI_VENC_IMPL_MhalVencSetParam(pstChnRes, E_MHAL_VENC_264_VUI, &pstChnRes->stH264Vui);
    else if (E_MI_VENC_MODTYPE_H265E == pstChnRes->stChnAttr.stVeAttr.eType)
        s32Ret = _MI_VENC_IMPL_MhalVencSetParam(pstChnRes, E_MHAL_VENC_265_VUI, &pstChnRes->stH265Vui);
    else
    {
        DBG_ERR(3935, "dev%u chn%u not support eType:%u\n", pstChnRes->pstDevRes->u32DevId, pstChnRes->u32ChnId, pstChnRes->stChnAttr.stVeAttr.eType);
        return MI_ERR_VENC_NOT_SUPPORT;
    }

    if (MI_SUCCESS != s32Ret)
    {
        DBG_ERR(3942, "dev%u chn%u set param err:0x%x\n", pstChnRes->pstDevRes->u32DevId, pstChnRes->u32ChnId, s32Ret);
        return MI_ERR_VENC_UNDEFINED;
    }

    return s32Ret;
}

static inline MI_S32 _MI_VENC_IMPL_SetRefParam(MI_VENC_IMPL_ChnRes_t *pstChnRes, MI_VENC_ParamRef_t *pstRefParam)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MHAL_VENC_IDX eMhalIndex;
    MHAL_VENC_ParamRef_t stRefParam;

    switch (pstChnRes->stChnAttr.stVeAttr.eType)
    {
        case E_MI_VENC_MODTYPE_H264E:
            eMhalIndex = E_MHAL_VENC_264_REF;
            break;
        case E_MI_VENC_MODTYPE_H265E:
            eMhalIndex = E_MHAL_VENC_265_REF;
            break;
        default:
            DBG_ERR(3966, "dev%u chn%u not support eType:%u\n", pstChnRes->pstDevRes->u32DevId, pstChnRes->u32ChnId, pstChnRes->stChnAttr.stVeAttr.eType);
            return MI_ERR_VENC_NOT_SUPPORT;
    }

    MHAL_VENC_INIT_PARAM(MHAL_VENC_ParamRef_t, stRefParam, 1);
    stRefParam.u32Base = pstRefParam->u32Base;
    stRefParam.u32Enhance = pstRefParam->u32Enhance;
    stRefParam.bEnablePred = pstRefParam->bEnablePred;

    s32Ret = _MI_VENC_IMPL_MhalVencSetParam(pstChnRes, eMhalIndex, &stRefParam);
    if (MI_SUCCESS != s32Ret)
    {
        DBG_ERR(3980, "dev%u chn%u set param err:0x%x\n", pstChnRes->pstDevRes->u32DevId, pstChnRes->u32ChnId, s32Ret);
        s32Ret = MI_ERR_VENC_ILLEGAL_PARAM;
    }
    else
    {
        s32Ret = _MI_VENC_IMPL_SetMhalMaxResolution(pstChnRes, &pstChnRes->stChnAttr);
        if (MI_SUCCESS != s32Ret)
        {
            DBG_ERR(3988, "dev%u chn%u set max resolution err:0x%x\n", pstChnRes->pstDevRes->u32DevId, pstChnRes->u32ChnId, s32Ret);
            s32Ret = MI_ERR_VENC_ILLEGAL_PARAM;
        }
        else
        {
            _MI_VENC_IMPL_FreeChnMemory(pstChnRes);

            s32Ret = _MI_VENC_IMPL_AllocBuf(pstChnRes);
            if (MI_SUCCESS != s32Ret)
            {
                _MI_VENC_IMPL_FreeChnMemory(pstChnRes);
                DBG_ERR(4001, "dev%u chn%u failed to re-allocate err:0x%x\n", pstChnRes->pstDevRes->u32DevId, pstChnRes->u32ChnId, s32Ret);
                s32Ret = MI_ERR_VENC_NOMEM;
            }
            else
            {
                s32Ret = _MI_VENC_IMPL_ConfigInstance(pstChnRes, &pstChnRes->stChnAttr);
                pstChnRes->bAllocBuffer = FALSE;
            }
        }
    }

    if (MI_SUCCESS != s32Ret)
    {
        DBG_ERR(4016, "dev%u chn%u err:0x%x\n", pstChnRes->pstDevRes->u32DevId, pstChnRes->u32ChnId, s32Ret);
        CamOsRtMutexUnlock(&pstChnRes->stRtMutexLock);
        s32Ret = MI_VENC_IMPL_DestroyChn(pstChnRes->pstDevRes->u32DevId, pstChnRes->u32ChnId, FALSE);
        CamOsRtMutexLock(&pstChnRes->stRtMutexLock);
    }

    return s32Ret;
}

static MI_S32 _MI_VENC_IMPL_SetRcParam(MI_VENC_IMPL_ChnRes_t *pstChnRes, MI_VENC_RcParam_t *pstRcParam)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MHAL_VENC_ParamRcInfo_t stParamRcInfo;

    MHAL_VENC_INIT_PARAM(MHAL_VENC_ParamRcInfo_t, stParamRcInfo, 1);

    switch (pstChnRes->stChnAttr.stVeAttr.eType)
    {
        case E_MI_VENC_MODTYPE_H264E:
            switch (pstChnRes->stChnAttr.stRcAttr.eRcMode)
            {
                case E_MI_VENC_RC_MODE_H264CBR:
                    stParamRcInfo.eRcMode = E_MHAL_VENC_RC_PARAM_H264CBR;
                    break;
                case E_MI_VENC_RC_MODE_H264VBR:
                    stParamRcInfo.eRcMode = E_MHAL_VENC_RC_PARAM_H264VBR;
                    break;
                case E_MI_VENC_RC_MODE_H264AVBR:
                    stParamRcInfo.eRcMode = E_MHAL_VENC_RC_PARAM_H264AVBR;
                    break;
                default:
                    DBG_WRN(4052, "dev%u chn%u eType:%d Rc Mode:%d is not support GetRcParam\n", pstChnRes->pstDevRes->u32DevId, pstChnRes->u32ChnId,
                            pstChnRes->pstDevRes->u32DevId, pstChnRes->stChnAttr.stVeAttr.eType,
                            pstChnRes->stChnAttr.stRcAttr.eRcMode);
                    return MI_ERR_VENC_NOT_SUPPORT;
            }

            s32Ret = _MI_VENC_IMPL_MhalVencGetParam(pstChnRes, E_MHAL_VENC_264_RC_ADVANCE, &stParamRcInfo);
            if (MI_SUCCESS != s32Ret)
            {
                DBG_ERR(4061, "dev%u chn%u Get RC_Advance Param err 0x%x.\n", pstChnRes->pstDevRes->u32DevId, pstChnRes->u32ChnId, s32Ret);
                return MI_ERR_VENC_UNDEFINED;
            }

            switch (pstChnRes->stChnAttr.stRcAttr.eRcMode)
            {
                case E_MI_VENC_RC_MODE_H264CBR:
                    stParamRcInfo.eRcMode = E_MHAL_VENC_RC_PARAM_H264CBR;
                    stParamRcInfo.stParamH264Cbr.u32MaxQp = pstRcParam->stParamH264Cbr.u32MaxQp;
                    stParamRcInfo.stParamH264Cbr.u32MinQp = pstRcParam->stParamH264Cbr.u32MinQp;
                    stParamRcInfo.stParamH264Cbr.s32IPQPDelta = pstRcParam->stParamH264Cbr.s32IPQPDelta;
                    stParamRcInfo.stParamH264Cbr.u32MaxIQp = pstRcParam->stParamH264Cbr.u32MaxIQp;
                    stParamRcInfo.stParamH264Cbr.u32MinIQp = pstRcParam->stParamH264Cbr.u32MinIQp;
                    stParamRcInfo.stParamH264Cbr.u32MaxIPProp = pstRcParam->stParamH264Cbr.u32MaxIPProp;
                    stParamRcInfo.stParamH264Cbr.u32MaxISize = pstRcParam->stParamH264Cbr.u32MaxISize;
                    stParamRcInfo.stParamH264Cbr.u32MaxPSize = pstRcParam->stParamH264Cbr.u32MaxPSize;
                    break;
                case E_MI_VENC_RC_MODE_H264VBR:
                    stParamRcInfo.eRcMode = E_MHAL_VENC_RC_PARAM_H264VBR;
                    stParamRcInfo.stParamH264Vbr.s32IPQPDelta = pstRcParam->stParamH264VBR.s32IPQPDelta;
                    stParamRcInfo.stParamH264Vbr.s32ChangePos = pstRcParam->stParamH264VBR.s32ChangePos;
                    stParamRcInfo.stParamH264Vbr.u32MinIQP = pstRcParam->stParamH264VBR.u32MinIQp;
                    stParamRcInfo.stParamH264Vbr.u32MaxIQP = pstRcParam->stParamH264VBR.u32MaxIQp;
                    stParamRcInfo.stParamH264Vbr.u32MaxIPProp = pstRcParam->stParamH264VBR.u32MaxIPProp;
                    stParamRcInfo.stParamH264Vbr.u32MaxISize = pstRcParam->stParamH264VBR.u32MaxISize;
                    stParamRcInfo.stParamH264Vbr.u32MaxPSize = pstRcParam->stParamH264VBR.u32MaxPSize;
                    break;
                case E_MI_VENC_RC_MODE_H264AVBR:
                    stParamRcInfo.eRcMode = E_MHAL_VENC_RC_PARAM_H264AVBR;
                    stParamRcInfo.stParamH264Avbr.s32IPQPDelta = pstRcParam->stParamH264Avbr.s32IPQPDelta;
                    stParamRcInfo.stParamH264Avbr.s32ChangePos = pstRcParam->stParamH264Avbr.s32ChangePos;
                    stParamRcInfo.stParamH264Avbr.u32MinIQP = pstRcParam->stParamH264Avbr.u32MinIQp;
                    stParamRcInfo.stParamH264Avbr.u32MaxIPProp = pstRcParam->stParamH264Avbr.u32MaxIPProp;
                    stParamRcInfo.stParamH264Avbr.u32MaxIQP = pstRcParam->stParamH264Avbr.u32MaxIQp;
                    stParamRcInfo.stParamH264Avbr.u32MaxISize = pstRcParam->stParamH264Avbr.u32MaxISize;
                    stParamRcInfo.stParamH264Avbr.u32MaxPSize = pstRcParam->stParamH264Avbr.u32MaxPSize;
                    stParamRcInfo.stParamH264Avbr.u32MinStillPercent = pstRcParam->stParamH264Avbr.u32MinStillPercent;
                    stParamRcInfo.stParamH264Avbr.u32MaxStillQp = pstRcParam->stParamH264Avbr.u32MaxStillQp;
                    stParamRcInfo.stParamH264Avbr.u32MotionSensitivity = pstRcParam->stParamH264Avbr.u32MotionSensitivity;
                    break;
                default:
                    DBG_WRN(4106, "dev%u chn%u eType:%d Rc Mode:%d is not support SetRcParam\n", pstChnRes->pstDevRes->u32DevId, pstChnRes->u32ChnId,
                            pstChnRes->stChnAttr.stVeAttr.eType, pstChnRes->stChnAttr.stRcAttr.eRcMode);
                    return MI_ERR_VENC_NOT_SUPPORT;
            }

            s32Ret = _MI_VENC_IMPL_MhalVencSetParam(pstChnRes, E_MHAL_VENC_264_RC_ADVANCE, &stParamRcInfo);
            if (MI_SUCCESS != s32Ret)
            {
                DBG_ERR(4115, "dev%u chn%u set param err:0x%x\n", pstChnRes->pstDevRes->u32DevId, pstChnRes->u32ChnId, s32Ret);
                return MI_ERR_VENC_UNDEFINED;
            }
            break;
        case E_MI_VENC_MODTYPE_H265E:
            switch (pstChnRes->stChnAttr.stRcAttr.eRcMode)
            {
                case E_MI_VENC_RC_MODE_H265CBR:
                    stParamRcInfo.eRcMode = E_MHAL_VENC_RC_PARAM_H265CBR;
                    break;
                case E_MI_VENC_RC_MODE_H265VBR:
                    stParamRcInfo.eRcMode = E_MHAL_VENC_RC_PARAM_H265VBR;
                    break;
                case E_MI_VENC_RC_MODE_H265AVBR:
                    stParamRcInfo.eRcMode = E_MHAL_VENC_RC_PARAM_H265AVBR;
                    break;
                default:
                    DBG_WRN(4138, "dev%u chn%u eType:%d Rc Mode:%d is not support GetRcParam\n", pstChnRes->pstDevRes->u32DevId, pstChnRes->u32ChnId,
                            pstChnRes->pstDevRes->u32DevId, pstChnRes->stChnAttr.stVeAttr.eType,
                            pstChnRes->stChnAttr.stRcAttr.eRcMode);
                    return MI_ERR_VENC_NOT_SUPPORT;
            }

            s32Ret = _MI_VENC_IMPL_MhalVencGetParam(pstChnRes, E_MHAL_VENC_265_RC_ADVANCE, &stParamRcInfo);
            if (MI_SUCCESS != s32Ret)
            {
                DBG_ERR(4147, "dev%u chn%u Get RC_Advance Param err 0x%x.\n", pstChnRes->pstDevRes->u32DevId, pstChnRes->u32ChnId, s32Ret);
                return MI_ERR_VENC_UNDEFINED;
            }

            switch (pstChnRes->stChnAttr.stRcAttr.eRcMode)
            {
                case E_MI_VENC_RC_MODE_H265CBR:
                    stParamRcInfo.eRcMode = E_MHAL_VENC_RC_PARAM_H265CBR;
                    stParamRcInfo.stParamH265Cbr.u32MaxQp = pstRcParam->stParamH265Cbr.u32MaxQp;
                    stParamRcInfo.stParamH265Cbr.u32MinQp = pstRcParam->stParamH265Cbr.u32MinQp;
                    stParamRcInfo.stParamH265Cbr.s32IPQPDelta = pstRcParam->stParamH265Cbr.s32IPQPDelta;
                    stParamRcInfo.stParamH265Cbr.u32MaxIQp = pstRcParam->stParamH265Cbr.u32MaxIQp;
                    stParamRcInfo.stParamH265Cbr.u32MinIQp = pstRcParam->stParamH265Cbr.u32MinIQp;
                    stParamRcInfo.stParamH265Cbr.u32MaxIPProp = pstRcParam->stParamH265Cbr.u32MaxIPProp;
                    stParamRcInfo.stParamH265Cbr.u32MaxISize = pstRcParam->stParamH265Cbr.u32MaxISize;
                    stParamRcInfo.stParamH265Cbr.u32MaxPSize = pstRcParam->stParamH265Cbr.u32MaxPSize;
                    break;
                case E_MI_VENC_RC_MODE_H265VBR:
                    stParamRcInfo.eRcMode = E_MHAL_VENC_RC_PARAM_H265VBR;
                    stParamRcInfo.stParamH265Vbr.s32IPQPDelta = pstRcParam->stParamH265Vbr.s32IPQPDelta;
                    stParamRcInfo.stParamH265Vbr.s32ChangePos = pstRcParam->stParamH265Vbr.s32ChangePos;
                    stParamRcInfo.stParamH265Vbr.u32MinIQP = pstRcParam->stParamH265Vbr.u32MinIQp;
                    stParamRcInfo.stParamH265Vbr.u32MaxIQP = pstRcParam->stParamH265Vbr.u32MaxIQp;
                    stParamRcInfo.stParamH265Vbr.u32MaxIPProp = pstRcParam->stParamH265Vbr.u32MaxIPProp;
                    stParamRcInfo.stParamH265Vbr.u32MaxISize = pstRcParam->stParamH265Vbr.u32MaxISize;
                    stParamRcInfo.stParamH265Vbr.u32MaxPSize = pstRcParam->stParamH265Vbr.u32MaxPSize;
                    break;
                case E_MI_VENC_RC_MODE_H265AVBR:
                    stParamRcInfo.eRcMode = E_MHAL_VENC_RC_PARAM_H265AVBR;
                    stParamRcInfo.stParamH265Avbr.s32IPQPDelta = pstRcParam->stParamH265Avbr.s32IPQPDelta;
                    stParamRcInfo.stParamH265Avbr.s32ChangePos = pstRcParam->stParamH265Avbr.s32ChangePos;
                    stParamRcInfo.stParamH265Avbr.u32MinIQP = pstRcParam->stParamH265Avbr.u32MinIQp;
                    stParamRcInfo.stParamH265Avbr.u32MaxIPProp = pstRcParam->stParamH265Avbr.u32MaxIPProp;
                    stParamRcInfo.stParamH265Avbr.u32MaxIQP = pstRcParam->stParamH265Avbr.u32MaxIQp;
                    stParamRcInfo.stParamH265Avbr.u32MaxISize = pstRcParam->stParamH265Avbr.u32MaxISize;
                    stParamRcInfo.stParamH265Avbr.u32MaxPSize = pstRcParam->stParamH265Avbr.u32MaxPSize;
                    stParamRcInfo.stParamH265Avbr.u32MinStillPercent = pstRcParam->stParamH265Avbr.u32MinStillPercent;
                    stParamRcInfo.stParamH265Avbr.u32MaxStillQp = pstRcParam->stParamH265Avbr.u32MaxStillQp;
                    stParamRcInfo.stParamH265Avbr.u32MotionSensitivity = pstRcParam->stParamH265Avbr.u32MotionSensitivity;
                    break;
                default:
                    DBG_WRN(4192, "dev%u chn%u eType:%d Rc Mode:%d is not support SetRcParam\n", pstChnRes->pstDevRes->u32DevId, pstChnRes->u32ChnId,
                            pstChnRes->stChnAttr.stVeAttr.eType, pstChnRes->stChnAttr.stRcAttr.eRcMode);
                    return MI_ERR_VENC_NOT_SUPPORT;
            }

            s32Ret = _MI_VENC_IMPL_MhalVencSetParam(pstChnRes, E_MHAL_VENC_265_RC_ADVANCE, &stParamRcInfo);
            if (MI_SUCCESS != s32Ret)
            {
                DBG_ERR(4201, "dev%u chn%u set param err:0x%x\n", pstChnRes->pstDevRes->u32DevId, pstChnRes->u32ChnId, s32Ret);
                return MI_ERR_VENC_UNDEFINED;
            }
            break;
        case E_MI_VENC_MODTYPE_JPEGE:
            switch (pstChnRes->stChnAttr.stRcAttr.eRcMode)
            {
                case E_MI_VENC_RC_MODE_MJPEGCBR:
                {
                    MHAL_VENC_RcInfo_t stRcInfo;

                    MHAL_VENC_INIT_PARAM(MHAL_VENC_RcInfo_t, stRcInfo, 3);
                    s32Ret = _MI_VENC_IMPL_MhalVencGetParam(pstChnRes, E_MHAL_VENC_JPEG_RC, &stRcInfo);
                    if (MI_SUCCESS != s32Ret)
                    {
                        DBG_ERR(4217, "dev%u chn%u get param err:0x%x\n", pstChnRes->pstDevRes->u32DevId, pstChnRes->u32ChnId, s32Ret);
                        return MI_ERR_VENC_UNDEFINED;
                    }

                    stRcInfo.stAttrMJPGCbr.u32MaxQfactor = pstRcParam->stParamMjpegCbr.u32MaxQfactor;
                    stRcInfo.stAttrMJPGCbr.u32MinQfactor = pstRcParam->stParamMjpegCbr.u32MinQfactor;

                    s32Ret = _MI_VENC_IMPL_MhalVencSetParam(pstChnRes, E_MHAL_VENC_JPEG_RC, &stRcInfo);
                    if (MI_SUCCESS != s32Ret)
                    {
                        DBG_ERR(4228, "dev%u chn%u get param err:0x%x\n", pstChnRes->pstDevRes->u32DevId, pstChnRes->u32ChnId, s32Ret);
                        return MI_ERR_VENC_UNDEFINED;
                    }
                    break;
                }
                case E_MI_VENC_RC_MODE_MJPEGVBR:
                {
                    MHAL_VENC_RcInfo_t stRcInfo;

                    MHAL_VENC_INIT_PARAM(MHAL_VENC_RcInfo_t, stRcInfo, 3);
                    s32Ret = _MI_VENC_IMPL_MhalVencGetParam(pstChnRes, E_MHAL_VENC_JPEG_RC, &stRcInfo);
                    if (MI_SUCCESS != s32Ret)
                    {
                        DBG_ERR(4241, "dev%u chn%u get param err:0x%x\n", pstChnRes->pstDevRes->u32DevId, pstChnRes->u32ChnId, s32Ret);
                        return MI_ERR_VENC_UNDEFINED;
                    }

                    stRcInfo.stAttrMJPGVbr.u32MaxQfactor = pstRcParam->stParamMjpegVbr.u32MaxQfactor;
                    stRcInfo.stAttrMJPGVbr.u32MinQfactor = pstRcParam->stParamMjpegVbr.u32MinQfactor;
                    stRcInfo.stAttrMJPGVbr.s32ChangePos = pstRcParam->stParamMjpegVbr.s32ChangePos;

                    s32Ret = _MI_VENC_IMPL_MhalVencSetParam(pstChnRes, E_MHAL_VENC_JPEG_RC, &stRcInfo);
                    if (MI_SUCCESS != s32Ret)
                    {
                        DBG_ERR(4253, "dev%u chn%u get param err:0x%x\n", pstChnRes->pstDevRes->u32DevId, pstChnRes->u32ChnId, s32Ret);
                        return MI_ERR_VENC_UNDEFINED;
                    }
                    break;
                }
                default:
                    DBG_WRN(4260, "dev%u chn%u Rc Mode %d is not support\n", pstChnRes->pstDevRes->u32DevId, pstChnRes->u32ChnId,
                            pstChnRes->stChnAttr.stRcAttr.eRcMode);
                    return MI_ERR_VENC_UNDEFINED;
            }
            break;
        default:
            DBG_ERR(4267, "dev%u chn%u unsupport eType:%u\n", pstChnRes->pstDevRes->u32DevId, pstChnRes->u32ChnId,
                    pstChnRes->stChnAttr.stVeAttr.eType);
            return MI_ERR_VENC_NOT_SUPPORT;
    }

    return s32Ret;
}

static MI_S32 _MI_VENC_IMPL_SetJpegParam(MI_VENC_IMPL_ChnRes_t *pstChnRes, MI_VENC_ParamJpeg_t *pstJpegParam)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MHAL_VENC_RcInfo_t stRc;
    int i;

    MHAL_VENC_INIT_PARAM(MHAL_VENC_RcInfo_t, stRc, 3);
    s32Ret = _MI_VENC_IMPL_MhalVencGetParam(pstChnRes, E_MHAL_VENC_JPEG_RC, &stRc);
    if (s32Ret != MI_SUCCESS)
    {
        DBG_ERR(4286, "dev%u chn%u get param err:0x%x.\n", pstChnRes->pstDevRes->u32DevId, pstChnRes->u32ChnId, s32Ret);
        return MI_ERR_VENC_UNDEFINED;
    }

    if (stRc.eRcMode == E_MHAL_VENC_RC_MODE_JPEGFIXQP)
    {
        stRc.stAttrMJPGFixQp.u32Qfactor = pstJpegParam->u32Qfactor;
        for (i = 0; i < 64; i++)
        {
            stRc.stAttrMJPGFixQp.u8YQt[i] = pstJpegParam->au8YQt[i];
            stRc.stAttrMJPGFixQp.u8CbCrQt[i] = pstJpegParam->au8CbCrQt[i];
        }
    }
    else if (stRc.eRcMode == E_MHAL_VENC_RC_MODE_JPEGCBR)
    {
        for (i = 0; i < 64; i++)
        {
            stRc.stAttrMJPGCbr.u8YQt[i] = pstJpegParam->au8YQt[i];
            stRc.stAttrMJPGCbr.u8CbCrQt[i] = pstJpegParam->au8CbCrQt[i];
        }
    }
    else if (stRc.eRcMode == E_MHAL_VENC_RC_MODE_JPEGVBR)
    {
        for (i = 0; i < 64; i++)
        {
            stRc.stAttrMJPGVbr.u8YQt[i] = pstJpegParam->au8YQt[i];
            stRc.stAttrMJPGVbr.u8CbCrQt[i] = pstJpegParam->au8CbCrQt[i];
        }
    }
    else
    {
        DBG_ERR(4318, "dev%u chn%u RcMode:%d not support GetJpegParam\n", pstChnRes->pstDevRes->u32DevId, pstChnRes->u32ChnId, stRc.eRcMode);
        return MI_ERR_VENC_NOT_SUPPORT;
    }

    s32Ret = _MI_VENC_IMPL_MhalVencSetParam(pstChnRes, E_MHAL_VENC_JPEG_RC, &stRc);
    if (s32Ret != MI_SUCCESS)
    {
        DBG_ERR(4327, "dev%u chn%u set param err:0x%x.\n", pstChnRes->pstDevRes->u32DevId, pstChnRes->u32ChnId, s32Ret);
        return MI_ERR_VENC_UNDEFINED;
    }

    if (stRc.eRcMode == E_MHAL_VENC_RC_MODE_JPEGFIXQP)
    {
        pstChnRes->stChnAttr.stRcAttr.stAttrMjpegFixQp.u32Qfactor = pstJpegParam->u32Qfactor;
    }

    return MI_SUCCESS;
}

static inline MI_S32 _MI_VENC_IMPL_EnableIdr(MI_VENC_IMPL_ChnRes_t *pstChnRes)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MHAL_VENC_EnableIdr_t stEnableIdr;

    MHAL_VENC_INIT_PARAM(MHAL_VENC_EnableIdr_t, stEnableIdr, 1);
    stEnableIdr.bEnable = pstChnRes->bEnableIdr;

    s32Ret = _MI_VENC_IMPL_MhalVencSetParam(pstChnRes, E_MHAL_VENC_ENABLE_IDR, &stEnableIdr);
    if (MI_SUCCESS != s32Ret)
    {
        DBG_ERR(4351, "dev%u chn%u set param err:0x%x\n", pstChnRes->pstDevRes->u32DevId, pstChnRes->u32ChnId, s32Ret);
        return MI_ERR_VENC_UNDEFINED;
    }

    return s32Ret;
}

static inline MI_S32 _MI_VENC_IMPL_EnableSliceIrq(MI_VENC_IMPL_ChnRes_t *pstChnRes)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MHAL_VENC_IDX eIdx;
    MHAL_VENC_ParamSplit_t stSplit;

    MHAL_VENC_INIT_PARAM(MHAL_VENC_ParamSplit_t, stSplit, 2);

    if (E_MI_VENC_MODTYPE_H264E == pstChnRes->stChnAttr.stVeAttr.eType)
    {
        eIdx = E_MHAL_VENC_264_I_SPLIT_CTL;
        stSplit.u32SliceRowCount = ALIGN(pstChnRes->stChnAttr.stVeAttr.stAttrH264e.u32PicHeight, 16) / 16 / 2;
    }
    else
    {
        eIdx = E_MHAL_VENC_265_I_SPLIT_CTL;
        stSplit.u32SliceRowCount = ALIGN(pstChnRes->stChnAttr.stVeAttr.stAttrH265e.u32PicHeight, 32) / 32 / 2;
    }

    stSplit.bSliceIrqEnable = TRUE;
    stSplit.bSplitEnable = TRUE;
    s32Ret = _MI_VENC_IMPL_MhalVencSetParam(pstChnRes, eIdx, &stSplit);
    if (MI_SUCCESS != s32Ret)
    {
        DBG_ERR(4398, "dev%u chn%u set param err:0x%x\n", pstChnRes->pstDevRes->u32DevId, pstChnRes->u32ChnId, s32Ret);
        return MI_ERR_VENC_UNDEFINED;
    }
    pstChnRes->stSplit = stSplit;

    return s32Ret;
}

static MI_S32 _MI_VENC_IMPL_SetRoiCfg(MI_VENC_IMPL_ChnRes_t *pstChnRes, MI_U32 u32Index)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MHAL_VENC_IDX eMhalIndex;

    MI_VENC_BUG_ON(4412, pstChnRes == NULL || u32Index == MAX_ROI_AREA);

    if (pstChnRes->u32RoiFlag & (1 << u32Index))
    {
        switch (pstChnRes->stChnAttr.stVeAttr.eType)
        {
            case E_MI_VENC_MODTYPE_H264E:
                eMhalIndex = E_MHAL_VENC_264_ROI;
                break;
            case E_MI_VENC_MODTYPE_H265E:
                eMhalIndex = E_MHAL_VENC_265_ROI;
                break;
            default:
                DBG_ERR(4426, "dev%u chn%u not support eType:%u\n", pstChnRes->pstDevRes->u32DevId, pstChnRes->u32ChnId, pstChnRes->stChnAttr.stVeAttr.eType);
                return MI_ERR_VENC_NOT_SUPPORT;
        }

        s32Ret = _MI_VENC_IMPL_MhalVencSetParam(pstChnRes, eMhalIndex, &pstChnRes->astRoiCfg[u32Index]);
        if (MI_SUCCESS != s32Ret)
        {
            memset(&pstChnRes->astRoiCfg[u32Index], 0, sizeof(MHAL_VENC_RoiCfg_t));
            DBG_ERR(4435, "dev%u chn%u set param err 0x%x.\n", pstChnRes->pstDevRes->u32DevId, pstChnRes->u32ChnId, s32Ret);
            return MI_ERR_VENC_UNDEFINED;
        }

        if (!pstChnRes->astRoiCfg[u32Index].stAttrRoiArea.bEnable)
        {
            pstChnRes->u32RoiFlag &= ~(1 << u32Index);
        }

        if ((0 == pstChnRes->stDbgFsChnInfo.s32SedType || 1 == pstChnRes->stDbgFsChnInfo.s32SedType)
            && pstChnRes->stDbgFsChnInfo.bSedInfo)
        {
            DBG_ERR(4447, "dev%u chn%u,\n{roi[0].x=%d, roi[0].y=%d}\n{roi[0].w=%d, roi[0].h=%d}\n", pstChnRes->pstDevRes->u32DevId, pstChnRes->u32ChnId,
                    pstChnRes->astRoiCfg[0].stAttrRoiArea.stRect.u32X, pstChnRes->astRoiCfg[0].stAttrRoiArea.stRect.u32Y,
                    pstChnRes->astRoiCfg[0].stAttrRoiArea.stRect.u32W, pstChnRes->astRoiCfg[0].stAttrRoiArea.stRect.u32H);
        }
    }

    return s32Ret;
}

static inline MI_S32 _MI_VENC_IMPL_SetCustomMap(MI_VENC_IMPL_ChnRes_t *pstChnRes)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MHAL_VENC_CustomerMapBuf_t stCustomerMapBuf;
    MI_U32 u32PicWidth, u32PicHeight;
    MI_U32 index;

    u32PicWidth = *pstChnRes->stCtx.pu32W;
    u32PicHeight = *pstChnRes->stCtx.pu32H;

    for (index = 0; index < 2; index++)
    {
        if (pstChnRes->stCustMap[index].bAvailable == TRUE)
        {
            CamOsAtomicIncReturn(&pstChnRes->stCustMap[index].u32RefCnt);
            break;
        }
    }

    MHAL_VENC_INIT_PARAM(MHAL_VENC_CustomerMapBuf_t, stCustomerMapBuf, 1);
    if (index < 2)
    {
        stCustomerMapBuf.tCustomerMap.u64phyAddress = pstChnRes->stCustMap[index].phyAddr;
        stCustomerMapBuf.tCustomerMap.u32Size =
            (E_MI_VENC_DEV_H264 == pstChnRes->eDevType)
                ? ((u32PicWidth + 15) / 16) * ((u32PicHeight + 15) / 16)
                : ((E_MI_VENC_DEV_H265 == pstChnRes->eDevType) ? ((u32PicWidth + 63) / 64) * ((u32PicHeight + 63) / 64) * 4 : 0);
        stCustomerMapBuf.tCustomerMap.pVirtualAddress = pstChnRes->stCustMap[index].pVirAddr;
    }

    s32Ret = _MI_VENC_IMPL_MhalVencSetParam(pstChnRes, E_MHAL_VENC_CUSTOMER_MAP_BUF, &stCustomerMapBuf);
    if (MI_SUCCESS != s32Ret)
    {
        DBG_ERR(4498, "dev%u chn%u set param err:0x%x\n", pstChnRes->pstDevRes->u32DevId, pstChnRes->u32ChnId, s32Ret);
        return MI_ERR_VENC_UNDEFINED;
    }

    return s32Ret;
}

static inline MI_S32 _MI_VENC_IMPL_SetCrop(MI_VENC_IMPL_ChnRes_t *pstChnRes)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MHAL_VENC_CropCfg_t stCropCfg;
    MHAL_VENC_IDX eType;

    eType = g_astMhalModuleCfg[pstChnRes->stChnAttr.stVeAttr.eType].eCrop;

    MHAL_VENC_INIT_PARAM(MHAL_VENC_CropCfg_t, stCropCfg, 1);
    stCropCfg.bEnable = pstChnRes->stCrop.bEnable;
    stCropCfg.stRect.u32X = pstChnRes->stCrop.stRect.u32Left;
    stCropCfg.stRect.u32Y = pstChnRes->stCrop.stRect.u32Top;
    stCropCfg.stRect.u32W = pstChnRes->stCrop.stRect.u32Width;
    stCropCfg.stRect.u32H = pstChnRes->stCrop.stRect.u32Height;

    s32Ret = _MI_VENC_IMPL_MhalVencSetParam(pstChnRes, eType, &stCropCfg);
    if (MI_SUCCESS != s32Ret)
    {
        DBG_ERR(4525, "dev%u chn%u set param err:0x%x. en:%d (%d,%d %dx%d)\n", pstChnRes->pstDevRes->u32DevId, pstChnRes->u32ChnId, s32Ret, stCropCfg.bEnable,
                stCropCfg.stRect.u32X, stCropCfg.stRect.u32Y, stCropCfg.stRect.u32W, stCropCfg.stRect.u32H);
        return MI_ERR_VENC_UNDEFINED;
    }

    return s32Ret;
}

static MI_S32 _MI_VENC_IMPL_SetInputCompressMode(MI_VENC_IMPL_ChnRes_t *pstChnRes)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MHAL_VENC_CompressMode_t stInputCompressMode;

    MHAL_VENC_INIT_PARAM(MHAL_VENC_CompressMode_t, stInputCompressMode, 1);
    stInputCompressMode.eCompressMode = pstChnRes->eInputCompressMode;
    s32Ret = _MI_VENC_IMPL_MhalVencSetParam(pstChnRes, E_MHAL_VENC_INPUT_COMPRESS, &stInputCompressMode);
    if (MI_SUCCESS != s32Ret)
    {
        DBG_ERR(4546, "dev%u chn%u set input compress mode%u err:0x%x\n", pstChnRes->pstDevRes->u32DevId, pstChnRes->u32ChnId,
                pstChnRes->eInputCompressMode, s32Ret);
        return MI_ERR_VENC_ILLEGAL_PARAM;
    }

    return MI_SUCCESS;
}

static inline MI_S32 _MI_VENC_IMPL_SetIntraFresh(MI_VENC_IMPL_ChnRes_t *pstChnRes)
{
    MI_S32 s32Ret = MI_SUCCESS;

    if (pstChnRes->stFrameInterFresh.bEnable)
    {
        s32Ret = _MI_VENC_IMPL_MhalVencSetParam(pstChnRes, E_MHAL_VENC_INTRA_REFRESH, (MHAL_VENC_Param_t *)&pstChnRes->stFrameInterFresh);
        if (MI_SUCCESS != s32Ret)
        {
            DBG_ERR(4569, "dev%u chn%u set intra refresh err:0x%x\n", pstChnRes->pstDevRes->u32DevId, pstChnRes->u32ChnId, s32Ret);
        }
    }

    return s32Ret;
}

static inline MI_S32 _MI_VENC_IMPL_SetSliceSplit(MI_VENC_IMPL_ChnRes_t *pstChnRes)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MHAL_VENC_IDX eType;

    if (pstChnRes->stSplit.bSplitEnable)
    {
        switch (pstChnRes->stChnAttr.stVeAttr.eType)
        {
            case E_MI_VENC_MODTYPE_H264E:
                eType = E_MHAL_VENC_264_I_SPLIT_CTL;
                break;
            case E_MI_VENC_MODTYPE_H265E:
                eType = E_MHAL_VENC_265_I_SPLIT_CTL;
                break;
            default:
                DBG_ERR(4596, "dev%u chn%u unsupport eType:%u\n", pstChnRes->pstDevRes->u32DevId, pstChnRes->u32ChnId,
                        pstChnRes->stChnAttr.stVeAttr.eType);
                return MI_ERR_VENC_NOT_SUPPORT;
        }

        s32Ret = _MI_VENC_IMPL_MhalVencSetParam(pstChnRes, eType, &pstChnRes->stSplit);
        if (MI_SUCCESS != s32Ret)
        {
            DBG_ERR(4608, "dev%u chn%u set slice err:0x%x\n", pstChnRes->pstDevRes->u32DevId, pstChnRes->u32ChnId, s32Ret);
        }
    }

    return s32Ret;
}

static MI_S32 _MI_VENC_IMPL_SetChnConfig(MI_VENC_IMPL_ChnRes_t *pstChnRes)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_U32 i;

    if (pstChnRes->bStart)
    {
        MI_S32 s32MhalRet;
        MHAL_VENC_ParamInt_t stDummy;

        MHAL_VENC_INIT_PARAM(MHAL_VENC_ParamInt_t, stDummy, 1);
        s32MhalRet = _MI_VENC_IMPL_MhalVencSetParam(pstChnRes, E_MHAL_VENC_IDX_STREAM_OFF, &stDummy);
        if (MI_SUCCESS != s32MhalRet)
        {
            DBG_ERR(4632, "dev%u chn%u STREAM OFF err:0x%x\n", pstChnRes->pstDevRes->u32DevId, pstChnRes->u32ChnId, s32MhalRet);
            return MI_ERR_VENC_UNDEFINED;
        }
        pstChnRes->bStreamOn = FALSE;
    }

    if (pstChnRes->bSetVeAttr)
    {
        s32Ret = _MI_VENC_IMPL_ConfigVeAttr(pstChnRes, &pstChnRes->stChnAttr);
        if (MI_SUCCESS != s32Ret)
        {
            DBG_ERR(4648, "dev%u chn%u ConfigVeAttr err:0x%x\n", pstChnRes->pstDevRes->u32DevId, pstChnRes->u32ChnId);
            return MI_ERR_VENC_UNDEFINED;
        }
        pstChnRes->bSetVeAttr = FALSE;
    }

    if (pstChnRes->bSetRefParam)
    {
        s32Ret = _MI_VENC_IMPL_SetRefParam(pstChnRes, &pstChnRes->stRefParam);
        if (MI_SUCCESS != s32Ret)
        {
            DBG_ERR(4661, "dev%u chn%u SetRefParam err:0x%x\n", pstChnRes->pstDevRes->u32DevId, pstChnRes->u32ChnId, s32Ret);
            return MI_ERR_VENC_UNDEFINED;
        }
        pstChnRes->bSetRefParam = FALSE;
    }

    if (pstChnRes->bSetCrop)
    {
        s32Ret = _MI_VENC_IMPL_SetCrop(pstChnRes);
        if (MI_SUCCESS != s32Ret)
        {
            DBG_ERR(4674, "dev%u chn%u SetCrop err:0x%x\n", pstChnRes->pstDevRes->u32DevId, pstChnRes->u32ChnId, s32Ret);
            return MI_ERR_VENC_UNDEFINED;
        }
        pstChnRes->bSetCrop = FALSE;
    }

    if (pstChnRes->bSetVui)
    {
        s32Ret = _MI_VENC_IMPL_SetVui(pstChnRes);
        if (MI_SUCCESS != s32Ret)
        {
            DBG_ERR(4687, "dev%u chn%u SetVui err:0x%x\n", pstChnRes->pstDevRes->u32DevId, pstChnRes->u32ChnId, s32Ret);
        }
    }

    if (TRUE == pstChnRes->bSetInputCompressMode)
    {
        s32Ret = _MI_VENC_IMPL_SetInputCompressMode(pstChnRes);
        if (MI_SUCCESS != s32Ret)
        {
            DBG_ERR(4696, "dev%u chn%u set input compress mode:%u, err:0x%x\n", pstChnRes->pstDevRes->u32DevId, pstChnRes->u32ChnId,
                    pstChnRes->eInputCompressMode, s32Ret);
        }
        pstChnRes->bSetInputCompressMode = FALSE;
    }

    if (pstChnRes->bStart)
    {
        s32Ret = _MI_VENC_IMPL_MhalVencSetParam(pstChnRes, E_MHAL_VENC_IDX_STREAM_ON, &pstChnRes->stVencInternalBuf);
        if (MI_SUCCESS != s32Ret)
        {
            DBG_ERR(4708, "dev%u chn%u STREAM_ON err:0x%x\n", pstChnRes->pstDevRes->u32DevId, pstChnRes->u32ChnId, s32Ret);
            return MI_ERR_VENC_UNDEFINED;
        }
        pstChnRes->bStreamOn = TRUE;

        for (i = 0; i < MAX_ROI_AREA; i++)
        {
            s32Ret = _MI_VENC_IMPL_SetRoiCfg(pstChnRes, i);
            if (MI_SUCCESS != s32Ret)
            {
                DBG_ERR(4722, "dev%u chn%u SetRoiCfg err:0x%x\n", pstChnRes->pstDevRes->u32DevId, pstChnRes->u32ChnId, s32Ret);
                return MI_ERR_VENC_UNDEFINED;
            }
        }
        if (pstChnRes->bSetRoi)
        {
            pstChnRes->bSetRoi = FALSE;
        }

        s32Ret = _MI_VENC_IMPL_SetSadConfig(pstChnRes);
        if (MI_SUCCESS != s32Ret)
        {
            DBG_ERR(4736, "dev%u chn%u SetSadConfig err:0x%x\n", pstChnRes->pstDevRes->u32DevId, pstChnRes->u32ChnId, s32Ret);
            return MI_ERR_VENC_UNDEFINED;
        }

        _MI_VENC_IMPL_SetIntraFresh(pstChnRes);
        _MI_VENC_IMPL_SetSliceSplit(pstChnRes);
    }

    return s32Ret;
}

static MI_S32 _MI_VENC_IMPL_GetResolution(MI_VENC_ChnAttr_t *pstAttr, MI_U32 *pu32PicWidth, MI_U32 *pu32PicHeight)
{
    MI_S32 s32Ret = MI_SUCCESS;

    MI_VENC_BUG_ON(4754, pstAttr == NULL);

    switch (pstAttr->stVeAttr.eType)
    {
        case E_MI_VENC_MODTYPE_H264E:
            *pu32PicWidth = pstAttr->stVeAttr.stAttrH264e.u32PicWidth;
            *pu32PicHeight = pstAttr->stVeAttr.stAttrH264e.u32PicHeight;
            break;
        case E_MI_VENC_MODTYPE_H265E:
            *pu32PicWidth = pstAttr->stVeAttr.stAttrH265e.u32PicWidth;
            *pu32PicHeight = pstAttr->stVeAttr.stAttrH265e.u32PicHeight;
            break;
        case E_MI_VENC_MODTYPE_JPEGE:
            *pu32PicWidth = pstAttr->stVeAttr.stAttrJpeg.u32PicWidth;
            *pu32PicHeight = pstAttr->stVeAttr.stAttrJpeg.u32PicHeight;
            break;
        default:
            DBG_ERR(4775, "Unsupport eType:%u\n", pstAttr->stVeAttr.eType);
            return MI_ERR_VENC_NOT_SUPPORT;
    }

    return s32Ret;
}

static inline MI_S32 _MI_VENC_IMPL_SetResolution(MI_VENC_ChnAttr_t *pstAttr, MI_U32 u32PicWidth, MI_U32 u32PicHeight)
{
    MI_S32 s32Ret = MI_SUCCESS;

    MI_VENC_BUG_ON(4786, pstAttr == NULL);

    switch (pstAttr->stVeAttr.eType)
    {
        case E_MI_VENC_MODTYPE_H264E:
            pstAttr->stVeAttr.stAttrH264e.u32PicWidth = u32PicWidth;
            pstAttr->stVeAttr.stAttrH264e.u32PicHeight = u32PicHeight;
            break;
        case E_MI_VENC_MODTYPE_H265E:
            pstAttr->stVeAttr.stAttrH265e.u32PicWidth = u32PicWidth;
            pstAttr->stVeAttr.stAttrH265e.u32PicHeight = u32PicHeight;
            break;
        case E_MI_VENC_MODTYPE_JPEGE:
            pstAttr->stVeAttr.stAttrJpeg.u32PicWidth = u32PicWidth;
            pstAttr->stVeAttr.stAttrJpeg.u32PicHeight = u32PicHeight;
            break;
        default:
            DBG_ERR(4807, "Unsupport eType:%u\n", pstAttr->stVeAttr.eType);
            return MI_ERR_VENC_NOT_SUPPORT;
    }

    return s32Ret;
}

static MI_S32 _MI_VENC_IMPL_GetMaxResolution(MI_VENC_ChnAttr_t *pstAttr, MI_U32 *pu32PicWidth, MI_U32 *pu32PicHeight)
{
    MI_S32 s32Ret = MI_SUCCESS;

    MI_VENC_BUG_ON(4819, pstAttr == NULL);

    switch (pstAttr->stVeAttr.eType)
    {
        case E_MI_VENC_MODTYPE_H264E:
            *pu32PicWidth = pstAttr->stVeAttr.stAttrH264e.u32MaxPicWidth;
            *pu32PicHeight = pstAttr->stVeAttr.stAttrH264e.u32MaxPicHeight;
            break;
        case E_MI_VENC_MODTYPE_H265E:
            *pu32PicWidth = pstAttr->stVeAttr.stAttrH265e.u32MaxPicWidth;
            *pu32PicHeight = pstAttr->stVeAttr.stAttrH265e.u32MaxPicHeight;
            break;
        case E_MI_VENC_MODTYPE_JPEGE:
            *pu32PicWidth = pstAttr->stVeAttr.stAttrJpeg.u32MaxPicWidth;
            *pu32PicHeight = pstAttr->stVeAttr.stAttrJpeg.u32MaxPicHeight;
            break;
        default:
            DBG_ERR(4840, "Unsupport eType:%u\n", pstAttr->stVeAttr.eType);
            return MI_ERR_VENC_NOT_SUPPORT;
    }

    return s32Ret;
}

static inline MI_U32 _MI_VENC_IMPL_GetMaxAlignWidth(MI_U32 u32Width, mi_venc_Dev_e eDevType,
                                                    MI_VENC_IMPL_DevRes_t *pstDevRes, MI_BOOL bNeedAlign)
{
    MI_U32 u32MaxAlignBufW;

    u32MaxAlignBufW = max_t(MI_U32, pstDevRes->astAlign[eDevType].u32AlignBufW,
                            pstDevRes->astAlign[eDevType].tInputNormal.u32AlignBufW);
    u32MaxAlignBufW = max_t(MI_U32, u32MaxAlignBufW, 1);
    u32MaxAlignBufW = max_t(MI_U32, u32MaxAlignBufW, pstDevRes->astAlign[eDevType].tInputRing.u32AlignBufW);
    u32MaxAlignBufW = max_t(MI_U32, u32MaxAlignBufW, pstDevRes->astAlign[eDevType].tInputIMI.u32AlignBufW);
    u32MaxAlignBufW = max_t(MI_U32, u32MaxAlignBufW, pstDevRes->astAlign[eDevType].tInputRing422.u32AlignBufW);
    u32MaxAlignBufW = max_t(MI_U32, u32MaxAlignBufW, pstDevRes->astAlign[eDevType].tInputIMI422.u32AlignBufW);

    return ALIGN(u32Width, u32MaxAlignBufW);
}

static inline MI_U32 _MI_VENC_IMPL_GetMaxAlignHeight(MI_U32 u32Height, mi_venc_Dev_e eDevType,
                                                     MI_VENC_IMPL_DevRes_t *pstDevRes, MI_BOOL bNeedAlign)
{
    MI_U32 u32MaxAlignBufH;

    u32MaxAlignBufH = max_t(MI_U32, pstDevRes->astAlign[eDevType].u32AlignBufH,
                            pstDevRes->astAlign[eDevType].tInputNormal.u32AlignBufH);
    u32MaxAlignBufH = max_t(MI_U32, u32MaxAlignBufH, 1);
    u32MaxAlignBufH = max_t(MI_U32, u32MaxAlignBufH, pstDevRes->astAlign[eDevType].tInputRing.u32AlignBufH);
    u32MaxAlignBufH = max_t(MI_U32, u32MaxAlignBufH, pstDevRes->astAlign[eDevType].tInputIMI.u32AlignBufH);
    u32MaxAlignBufH = max_t(MI_U32, u32MaxAlignBufH, pstDevRes->astAlign[eDevType].tInputRing422.u32AlignBufH);
    u32MaxAlignBufH = max_t(MI_U32, u32MaxAlignBufH, pstDevRes->astAlign[eDevType].tInputIMI422.u32AlignBufH);

    return ALIGN(u32Height, u32MaxAlignBufH);
}

static MI_S32 _MI_VENC_IMPL_GetMhalResolution(MI_VENC_IMPL_ChnRes_t *pstChnRes, MI_U32 *pu32PicWidth,
                                              MI_U32 *pu32PicHeight)
{
    MHAL_VENC_Resoluton_t stResolution;
    MHAL_VENC_IDX eMhalIndex;

    VENC_CHECK_NULL(4913, pstChnRes);
    VENC_CHECK_NULL(4914, pstChnRes->pstDevRes);

    MHAL_VENC_INIT_PARAM(MHAL_VENC_Resoluton_t, stResolution, 1);
    switch (pstChnRes->stChnAttr.stVeAttr.eType)
    {
        case E_MI_VENC_MODTYPE_H264E:
            eMhalIndex = E_MHAL_VENC_264_RESOLUTION;
            break;
        case E_MI_VENC_MODTYPE_H265E:
            eMhalIndex = E_MHAL_VENC_265_RESOLUTION;
            break;
        default:
            DBG_ERR(4930, "Unsupport eType:%u\n", pstChnRes->stChnAttr.stVeAttr.eType);
            return MI_ERR_VENC_NOT_SUPPORT;
    }

    if (_MI_VENC_IMPL_MhalVencGetParam(pstChnRes, eMhalIndex, (MHAL_VENC_Param_t *)&stResolution) != MI_SUCCESS)
    {
        DBG_ERR(4937, "Get mhal resolution err\n");
        return MI_ERR_VENC_ILLEGAL_PARAM;
    }

    *pu32PicWidth = stResolution.u32Width;
    *pu32PicHeight = stResolution.u32Height;
    DBG_EXIT(4944, "dev%u chn%u get mhal resolution: %ux%u\n", pstChnRes->pstDevRes->u32DevId, pstChnRes->u32ChnId,
             stResolution.u32Width, stResolution.u32Height);

    return MI_SUCCESS;
}

static inline void _MI_VENC_IMPL_ProcessTaskDone(MI_VENC_IMPL_ChnRes_t *pstChnRes, mi_sys_ChnInputTaskInfo_t *pstInputTask,
                                                 MHAL_VENC_EncResult_t *pstEncResult)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_VENC_IMPL_DevRes_t *pstDevRes = pstChnRes->pstDevRes;
    MI_U32 u32CurEncodeSize;
    MI_VENC_IMPL_TaskInfo_t *pstTaskInfo;

    pstTaskInfo = CAM_OS_LIST_FIRST_ENTRY(&pstChnRes->list_head_task_info, MI_VENC_IMPL_TaskInfo_t, list_entry_task_info);

    if (pstEncResult->u32OutputBufUsed <= pstTaskInfo->u32HasEncodeSize)
    {
        pstTaskInfo->u32HasEncodeSize = pstEncResult->u32OutputBufUsed;
    }

    u32CurEncodeSize = pstEncResult->u32OutputBufUsed - pstTaskInfo->u32HasEncodeSize;
    if (u32CurEncodeSize && u32CurEncodeSize > pstTaskInfo->stNextFreeSpace.u32Length)
    {
        DBG_ERR(4991, "dev%u chn%u SeqNum[%llu] OutputBufUsed[0x%x] HasEncodeSize[0x%x] CurEncodeSize[0x%x] BufSize[0x%x]\n",
                pstDevRes->u32DevId, pstChnRes->u32ChnId, pstChnRes->u64SeqNum, pstEncResult->u32OutputBufUsed,
                pstTaskInfo->u32HasEncodeSize, u32CurEncodeSize, pstTaskInfo->stNextFreeSpace.u32Length);
        MI_VENC_BUG_ON(4996, 1);
    }

    pstTaskInfo->stNextFreeSpace.u64ExtFlags |= (pstEncResult->stFrameInfo.eRefType << 4) | 1;
    pstTaskInfo->stNextFreeSpace.u32Length = u32CurEncodeSize;
    if (pstChnRes->stInputBufInfo.u64Pts == (MI_U64)-1)
    {
        pstTaskInfo->stNextFreeSpace.u64Pts = pstDevRes->last_wakeup_event_US;
    }
    else
    {
        pstTaskInfo->stNextFreeSpace.u64Pts = pstChnRes->stInputBufInfo.u64Pts;
    }
    pstTaskInfo->stNextFreeSpace.u8PicQP = pstEncResult->stFrameInfo.u8PicQp;
    pstTaskInfo->stNextFreeSpace.s32PocNum = pstEncResult->stFrameInfo.s32Poc;

    if (pstChnRes->stDbgFsChnInfo.s32DumpOut > 0 && pstEncResult->stFrameInfo.eRefType == E_MHAL_VENC_REF_TYPE_BASE_IDR)
    {
        pstChnRes->stDbgFsChnInfo.bStartDumpOut = TRUE;
    }
    if (pstChnRes->stDbgFsChnInfo.bStartDumpOut)
    {
        _MI_VENC_IMPL_DumpOutputBuf(pstChnRes, pstTaskInfo->stNextFreeSpace.VA_In_Kernel,
                                    pstTaskInfo->stNextFreeSpace.u32Length);
    }

    if (pstTaskInfo->bOutputEs)
    {
        s32Ret = mi_sys_RingPool_AppendTailContentTailRecord(pstTaskInfo->handle, pstChnRes->u32ChnId, FALSE, TRUE,
                                                            &pstTaskInfo->stNextFreeSpace);
        MI_VENC_BUG_ON(5030, MI_SUCCESS != s32Ret);
    }
    _MI_VENC_IMPL_SetPollState(pstChnRes);
    pstTaskInfo->u32HasEncodeSize = 0;
    pstChnRes->u64SeqNum++;
    pstChnRes->u32LeftStreamBytes += pstEncResult->u32OutputBufUsed;
}

static MI_S32 _MI_VENC_IMPL_VerifyFps(MI_VENC_ChnAttr_t *pstAttr, MI_U32 *pu32FrmRateNum, MI_U32 *pu32FrmRateDen)
{
    MI_U32 *pu32SrcFrmRateNum, *pu32SrcFrmRateDen;

    switch (pstAttr->stRcAttr.eRcMode)
    {
        case E_MI_VENC_RC_MODE_H264CBR:
        case E_MI_VENC_RC_MODE_H264VBR:
        case E_MI_VENC_RC_MODE_H264ABR:
        case E_MI_VENC_RC_MODE_H264UBR:
        case E_MI_VENC_RC_MODE_H264AVBR:
        case E_MI_VENC_RC_MODE_H265CBR:
        case E_MI_VENC_RC_MODE_H265VBR:
        case E_MI_VENC_RC_MODE_H265UBR:
        case E_MI_VENC_RC_MODE_H265AVBR:
            pu32SrcFrmRateNum = &pstAttr->stRcAttr.stAttrH264Cbr.u32SrcFrmRateNum;
            pu32SrcFrmRateDen = &pstAttr->stRcAttr.stAttrH264Cbr.u32SrcFrmRateDen;
            break;
        case E_MI_VENC_RC_MODE_H264FIXQP:
        case E_MI_VENC_RC_MODE_MJPEGCBR:
        case E_MI_VENC_RC_MODE_MJPEGVBR:
        case E_MI_VENC_RC_MODE_H265FIXQP:
            pu32SrcFrmRateNum = &pstAttr->stRcAttr.stAttrH264FixQp.u32SrcFrmRateNum;
            pu32SrcFrmRateDen = &pstAttr->stRcAttr.stAttrH264FixQp.u32SrcFrmRateDen;
            break;
        case E_MI_VENC_RC_MODE_MJPEGFIXQP:
            pu32SrcFrmRateNum = &pstAttr->stRcAttr.stAttrMjpegFixQp.u32SrcFrmRateNum;
            pu32SrcFrmRateDen = &pstAttr->stRcAttr.stAttrMjpegFixQp.u32SrcFrmRateDen;
            break;
        default:
            DBG_ERR(5119, "Rc mode:%u unsupport\n", pstAttr->stRcAttr.eRcMode);
            return MI_ERR_VENC_ILLEGAL_PARAM;
    }

    if (*pu32SrcFrmRateDen == 0)
    {
        DBG_ERR(5125, "Invalid SrcFrmRateDen:%d. Set to 1\n", *pu32SrcFrmRateDen);
        *pu32SrcFrmRateDen = 1;
    }

    if (*pu32SrcFrmRateNum == 0)
    {
        DBG_ERR(5131, "Invalid SrcFrmRateNum:%d. Set to 30\n", *pu32SrcFrmRateNum);
        *pu32SrcFrmRateNum = 30;
    }

    if (*pu32SrcFrmRateNum / *pu32SrcFrmRateDen > 120)
    {
        DBG_ERR(5137, "Invalid FPS:%d/%d is over %d, set 30/1 by default\n", *pu32SrcFrmRateNum, *pu32SrcFrmRateDen,
                120);
        *pu32SrcFrmRateNum = 30;
        *pu32SrcFrmRateDen = 1;
    }

    *pu32FrmRateNum = *pu32SrcFrmRateNum;
    *pu32FrmRateDen = *pu32SrcFrmRateDen;

    return MI_SUCCESS;
}

static inline void _MI_VENC_IMPL_CalcChnMbRate(MI_VENC_IMPL_ChnRes_t *pstChnRes, MI_VENC_ChnAttr_t *pstAttr)
{
    MI_U32 u32MbCurChn = 0;

    switch (pstAttr->stVeAttr.eType)
    {
        case E_MI_VENC_MODTYPE_H264E:
            u32MbCurChn = ((pstAttr->stVeAttr.stAttrH264e.u32MaxPicWidth + 15) / 16)
                          * ((pstAttr->stVeAttr.stAttrH264e.u32MaxPicHeight + 15) / 16);
            switch (pstAttr->stRcAttr.eRcMode)
            {
                case E_MI_VENC_RC_MODE_H264CBR:
                case E_MI_VENC_RC_MODE_H264VBR:
                case E_MI_VENC_RC_MODE_H264ABR:
                case E_MI_VENC_RC_MODE_H264UBR:
                case E_MI_VENC_RC_MODE_H264AVBR:
                    u32MbCurChn = u32MbCurChn * pstAttr->stRcAttr.stAttrH264Cbr.u32SrcFrmRateNum
                                  / pstAttr->stRcAttr.stAttrH264Cbr.u32SrcFrmRateDen;
                    break;
                case E_MI_VENC_RC_MODE_H264FIXQP:
                    u32MbCurChn = u32MbCurChn * pstAttr->stRcAttr.stAttrH264FixQp.u32SrcFrmRateNum
                                  / pstAttr->stRcAttr.stAttrH264FixQp.u32SrcFrmRateDen;
                    break;
                default:
                    DBG_ERR(5194, "dev%u chn%u eType[%d] and eRcMode[%d] dismatched\n", pstChnRes->pstDevRes->u32DevId,
                            pstChnRes->u32ChnId, pstAttr->stVeAttr.eType, pstAttr->stRcAttr.eRcMode);
                    return;
            }
            break;
        case E_MI_VENC_MODTYPE_H265E:
            u32MbCurChn = ((pstAttr->stVeAttr.stAttrH265e.u32MaxPicWidth + 15) / 16)
                          * ((pstAttr->stVeAttr.stAttrH265e.u32MaxPicHeight + 15) / 16);
            switch (pstAttr->stRcAttr.eRcMode)
            {
                case E_MI_VENC_RC_MODE_H265CBR:
                case E_MI_VENC_RC_MODE_H265VBR:
                case E_MI_VENC_RC_MODE_H265UBR:
                case E_MI_VENC_RC_MODE_H265AVBR:
                    u32MbCurChn = u32MbCurChn * pstAttr->stRcAttr.stAttrH265Cbr.u32SrcFrmRateNum
                                  / pstAttr->stRcAttr.stAttrH265Cbr.u32SrcFrmRateDen;
                    break;
                case E_MI_VENC_RC_MODE_H265FIXQP:
                    u32MbCurChn = u32MbCurChn * pstAttr->stRcAttr.stAttrH265FixQp.u32SrcFrmRateNum
                                  / pstAttr->stRcAttr.stAttrH265FixQp.u32SrcFrmRateDen;
                    break;
                default:
                    DBG_ERR(5232, "dev%u chn%u eType[%d] and eRcMode[%d] dismatched\n", pstChnRes->pstDevRes->u32DevId,
                            pstChnRes->u32ChnId, pstAttr->stVeAttr.eType, pstAttr->stRcAttr.eRcMode);
                    return;
            }
            break;
        default:
            return;
    }

    pstChnRes->u32MbRate = u32MbCurChn;
}

static MI_S32 _MI_VENC_IMPL_ValidateResolution(MI_VENC_ChnAttr_t *pstAttr, MI_VENC_IMPL_ChnRes_t *pstChnRes)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_U32 u32W = 0, u32H = 0;
    MI_U32 u32MaxW = 0, u32MaxH = 0;
    MI_U32 u32WAligned, u32HAligned;
    MI_U32 u32MhalWidth, u32MhalHeight;
    mi_venc_Dev_e eDevType;
    MI_VENC_IMPL_DevRes_t *pstDevRes;

    VENC_CHECK_NULL(5367, pstAttr);
    VENC_CHECK_NULL(5368, pstChnRes);
    pstDevRes = pstChnRes->pstDevRes;

    s32Ret = _MI_VENC_IMPL_GetResolution(pstAttr, &u32W, &u32H);
    if (s32Ret != MI_SUCCESS)
    {
        DBG_ERR(5375, "Unable to get channel resolution\n");
        return MI_ERR_VENC_ILLEGAL_PARAM;
    }

    s32Ret = _MI_VENC_IMPL_GetMaxResolution(pstAttr, &u32MaxW, &u32MaxH);
    if (s32Ret != MI_SUCCESS)
    {
        DBG_ERR(5382, "Unable to get channel max resolution\n");
        return MI_ERR_VENC_ILLEGAL_PARAM;
    }

    eDevType = _MI_VENC_IMPL_MappingModType(pstAttr->stVeAttr.eType);
    if (eDevType >= E_MI_VENC_DEV_MAX)
    {
        DBG_ERR(5389, "Dev type:%u error\n", eDevType);
        return MI_ERR_VENC_ILLEGAL_PARAM;
    }

    u32MaxW = _MI_VENC_IMPL_GetMaxAlignWidth(u32MaxW, eDevType, pstDevRes, FALSE);
    u32MaxH = _MI_VENC_IMPL_GetMaxAlignHeight(u32MaxH, eDevType, pstDevRes, FALSE);
    if (u32W > u32MaxW)
    {
        DBG_ERR(5398, "Channel width:%d exceeds max channel width:%d\n", u32W, u32MaxW);
        return MI_ERR_VENC_ILLEGAL_PARAM;
    }

    if (u32MaxW * u32MaxH > _MI_VENC_IMPL_GetMaxAlignWidth(pstDevRes->u32DevMaxWidth, eDevType, pstDevRes, FALSE) * _MI_VENC_IMPL_GetMaxAlignHeight(pstDevRes->u32DevMaxHeight, eDevType, pstDevRes, FALSE))
    {
        DBG_ERR(5406, "Channel max resolution(%dx%d) exceeds device max resolution(%dx%d, %dx%d)\n", u32MaxW, u32MaxH,
                pstDevRes->u32DevMaxWidth, pstDevRes->u32DevMaxHeight, _MI_VENC_IMPL_GetMaxAlignWidth(pstDevRes->u32DevMaxWidth, eDevType, pstDevRes, FALSE),
                _MI_VENC_IMPL_GetMaxAlignHeight(pstDevRes->u32DevMaxHeight, eDevType, pstDevRes, FALSE));
        if (pstDevRes->astSpec[eDevType].u32MaxPixel > pstDevRes->u32DevMaxWidth * pstDevRes->u32DevMaxHeight)
        {
            DBG_WRN(5413, "Please use MI_VENC_CreateDev to set device%d max width&height, max pixel(%d=%dx%d)\n",
                    pstDevRes->u32DevId, pstDevRes->astSpec[eDevType].u32MaxPixel, pstDevRes->astSpec[eDevType].u32MaxWidth,
                    pstDevRes->astSpec[eDevType].u32MaxPixel / pstDevRes->astSpec[eDevType].u32MaxWidth);
        }
        return MI_ERR_VENC_ILLEGAL_PARAM;
    }

    u32WAligned = ALIGN(u32W, pstDevRes->astAlign[eDevType].u32AlignW);
    u32HAligned = ALIGN(u32H, pstDevRes->astAlign[eDevType].u32AlignH);
    if (u32WAligned != u32W || u32HAligned != u32H)
    {
        DBG_ERR(5426, "Invalid Resolution %dx%d, which should align with %dx%d\n", u32W, u32H,
                pstDevRes->astAlign[eDevType].u32AlignW, pstDevRes->astAlign[eDevType].u32AlignH);
        return MI_ERR_VENC_ILLEGAL_PARAM;
    }

    if (u32W < pstDevRes->astSpec[eDevType].u32MinWidth || u32H < pstDevRes->astSpec[eDevType].u32MinHeight)
    {
        DBG_ERR(5433, "Invalid Resolution %dx%d, MinWidth is %d and MinHeight is %d\n", u32W, u32H,
                pstDevRes->astSpec[eDevType].u32MinWidth, pstDevRes->astSpec[eDevType].u32MinHeight);
        return MI_ERR_VENC_ILLEGAL_PARAM;
    }

    if (u32W > pstDevRes->astSpec[eDevType].u32MaxWidth || u32W * u32H > pstDevRes->astSpec[eDevType].u32MaxPixel)
    {
        DBG_ERR(5440, "Invalid Resolution %dx%d, MaxWidth is %d and MaxPixel is %d\n", u32W, u32H,
                pstDevRes->astSpec[eDevType].u32MaxWidth, pstDevRes->astSpec[eDevType].u32MaxPixel);
        return MI_ERR_VENC_ILLEGAL_PARAM;
    }

    if (pstChnRes->pstPrevChnRes)
    {
        if (u32W > *pstChnRes->pstPrevChnRes->stCtx.pu32W || u32H > *pstChnRes->pstPrevChnRes->stCtx.pu32H)
        {
            DBG_ERR(5450, "cur chn %ux%u is bigger than prev chn %ux%u\n", u32W, u32H,
                    *pstChnRes->pstPrevChnRes->stCtx.pu32W, *pstChnRes->pstPrevChnRes->stCtx.pu32H);
            return MI_ERR_VENC_ILLEGAL_PARAM;
        }
        if (pstChnRes->pstPrevChnRes->bCreate)
        {
            s32Ret = _MI_VENC_IMPL_GetMhalResolution(pstChnRes->pstPrevChnRes, &u32MhalWidth, &u32MhalHeight);
            if (s32Ret != MI_SUCCESS)
            {
                DBG_ERR(5460, "dev%u chn%u get prev channel mhal resolution failed!\n", pstDevRes->u32DevId,
                        pstChnRes->u32ChnId);
                return MI_ERR_VENC_ILLEGAL_PARAM;
            }
            if (u32W > u32MhalWidth || u32H > u32MhalHeight)
            {
                DBG_ERR(5467, "cur chn %ux%u is bigger than prev chn %ux%u\n", u32W, u32H, u32MhalWidth, u32MhalHeight);
                return MI_ERR_VENC_ILLEGAL_PARAM;
            }
        }
    }

    if (pstChnRes->pstNextChnRes)
    {
        if (u32W < *pstChnRes->pstNextChnRes->stCtx.pu32W || u32H < *pstChnRes->pstNextChnRes->stCtx.pu32H)
        {
            DBG_ERR(5478, "cur chn %ux%u is smaller than next chn %ux%u\n", u32W, u32H,
                    *pstChnRes->pstNextChnRes->stCtx.pu32W, *pstChnRes->pstNextChnRes->stCtx.pu32H);
            return MI_ERR_VENC_ILLEGAL_PARAM;
        }
        if (pstChnRes->pstNextChnRes->bCreate)
        {
            s32Ret = _MI_VENC_IMPL_GetMhalResolution(pstChnRes->pstNextChnRes, &u32MhalWidth, &u32MhalHeight);
            if (s32Ret != MI_SUCCESS)
            {
                DBG_ERR(5488, "dev%u chn%u get next channel mhal resolution failed!\n", pstDevRes->u32DevId,
                        pstChnRes->u32ChnId);
                return MI_ERR_VENC_ILLEGAL_PARAM;
            }
            if (u32W < u32MhalWidth || u32H < u32MhalHeight)
            {
                DBG_ERR(5495, "cur chn %ux%u is smaller than next chn %ux%u\n", u32W, u32H, u32MhalWidth, u32MhalHeight);
                return MI_ERR_VENC_ILLEGAL_PARAM;
            }
        }
    }

    return s32Ret;
}

static inline MI_S32 _MI_VENC_IMPL_ValidBufferSize(MI_VENC_IMPL_ChnRes_t *pstChnRes, mi_sys_ChnInputTaskInfo_t *pstInputTask)
{
    MI_U32 u32InputYUVBuf1Size;
    MI_U32 u32InputYUVBuf1Stride;
    MI_U32 u32YuvBufHeight;
    MI_U32 u32PicHeight;
    MI_U8 u8AlignBuffH = 0;
    MI_U8 u8AlignBuff422H = 0;
    MI_SYS_BufInfo_t *pstBufInfo = pstInputTask->pastInputPortBufInfo[0];
    MHAL_VENC_ResolutionAlign_t *pstAlign = &pstChnRes->pstDevRes->astAlign[pstChnRes->eDevType];

    u32InputYUVBuf1Stride = pstBufInfo->stFrameData.u32Stride[0];
    u32InputYUVBuf1Size = pstBufInfo->stFrameData.phyAddr[1] - pstBufInfo->stFrameData.phyAddr[0];
    if (pstBufInfo->stFrameData.ePhylayoutType == RINGBUF_FRAME_DATA)
    {
        u32InputYUVBuf1Stride = ALIGN(pstBufInfo->stFrameData.u16Width, pstAlign->u32AlignBufW);
        if (pstBufInfo->stFrameData.ePixelFormat == E_MI_SYS_PIXEL_FRAME_YUV422_YUYV)
        {
            u32InputYUVBuf1Stride *= 2;
        }
    }

    if (pstBufInfo->stFrameData.stContentCropWindow.u16Width && pstBufInfo->stFrameData.stContentCropWindow.u16Height)
    {
        u32PicHeight = pstBufInfo->stFrameData.stContentCropWindow.u16Height;
    }
    else
    {
        u32PicHeight = pstBufInfo->stFrameData.u16Height;
    }
    if (pstBufInfo->stFrameData.ePhylayoutType == RINGBUF_FRAME_DATA)
    {
        u32PicHeight = pstChnRes->u32RingLineCnt;
    }

    if (pstChnRes->eBindType == E_MI_SYS_BIND_TYPE_HW_RING)
    {
        u8AlignBuffH = pstAlign->tInputRing.u32AlignBufH;
        u8AlignBuff422H = pstAlign->tInputRing422.u32AlignBufH;
    }
    else if (pstChnRes->eBindType == E_MI_SYS_BIND_TYPE_FRAME_BASE)
    {
        u8AlignBuffH = pstAlign->tInputNormal.u32AlignBufH;
        u8AlignBuff422H = pstAlign->tInputNormal422.u32AlignBufH;
    }

    if (pstBufInfo->stFrameData.ePixelFormat == E_MI_SYS_PIXEL_FRAME_YUV422_YUYV)
    {
        u32YuvBufHeight = ALIGN(u32PicHeight, (MI_U32)u8AlignBuff422H);
    }
    else
    {
        u32YuvBufHeight = ALIGN(u32PicHeight, (MI_U32)u8AlignBuffH);
    }

    if (u32InputYUVBuf1Size < u32InputYUVBuf1Stride * u32YuvBufHeight)
    {
        DBG_WRN(5568, "dev%d chn%d InputYUVBufSize %d is smaller than min buf size (%d * %d)\n",
                pstChnRes->pstDevRes->u32DevId, pstChnRes->u32ChnId, u32InputYUVBuf1Size, u32InputYUVBuf1Stride,
                u32YuvBufHeight);
        return MI_ERR_VENC_ILLEGAL_PARAM;
    }

    return MI_SUCCESS;
}

static inline MI_S32 _MI_VENC_IMPL_ValidBufferSizeRealtimeMode(MI_VENC_IMPL_ChnRes_t *pstChnRes,
                                                               mi_sys_ChnInputTaskInfo_t *pstInputTask)
{
    MI_U32 u32InputYUVBuf1Size = 0;
    MI_U32 u32InputYUVBuf1Stride;
    MI_U32 u32YuvBufHeight;
    MI_U32 u32PicHeight = 0;
    MI_U8 u8AlignBuffH;
    MI_U8 u8AlignBuff422H;
    MI_SYS_BufInfo_t *pstBufInfo = pstInputTask->pastInputPortBufInfo[0];
    MHAL_VENC_ResolutionAlign_t *pstAlign = &pstChnRes->pstDevRes->astAlign[pstChnRes->eDevType];

    u32InputYUVBuf1Stride = ALIGN(pstBufInfo->stFrameData.u16Width, pstAlign->u32AlignBufW);
    if (pstBufInfo->stFrameData.ePixelFormat == E_MI_SYS_PIXEL_FRAME_YUV422_YUYV)
    {
        u32InputYUVBuf1Stride *= 2;
    }

    if (pstInputTask->eRam == E_MI_SYS_SRAM)
    {
        if (_MI_VENC_IMPL_IsAfterChipV4())
        {
            u32InputYUVBuf1Size = pstBufInfo->stFrameData.ePixelFormat == E_MI_SYS_PIXEL_FRAME_YUV422_YUYV
                                      ? pstInputTask->u32RamSize
                                      : pstInputTask->u32RamSize * 2 / 3;
        }
        u32PicHeight = pstBufInfo->stFrameData.u16RingBufRealTotalHeight;
    }
    else if (pstInputTask->eRam == E_MI_SYS_DRAM)
    {
        DBG_WRN(5622, "dev%d chn%d not support realtime EMI mode\n", pstChnRes->pstDevRes->u32DevId, pstChnRes->u32ChnId);
        return MI_ERR_VENC_ILLEGAL_PARAM;
    }
    else
    {
        u32InputYUVBuf1Size = pstBufInfo->stFrameData.phyAddr[1] - pstBufInfo->stFrameData.phyAddr[0];
    }

    u8AlignBuffH = pstAlign->tInputIMI.u32AlignBufH;
    u8AlignBuff422H = pstAlign->tInputIMI422.u32AlignBufH;
    if (pstBufInfo->stFrameData.ePixelFormat == E_MI_SYS_PIXEL_FRAME_YUV422_YUYV)
    {
        u32YuvBufHeight = ALIGN(u32PicHeight, (MI_U32)u8AlignBuff422H);
    }
    else
    {
        u32YuvBufHeight = ALIGN(u32PicHeight, (MI_U32)u8AlignBuffH);
    }

    if (u32InputYUVBuf1Size < u32InputYUVBuf1Stride * u32YuvBufHeight)
    {
        DBG_WRN(5635, "dev%d chn%d InputYUVBufSize %d is smaller than min buf size (%d * %d)\n",
                pstChnRes->pstDevRes->u32DevId, pstChnRes->u32ChnId, u32InputYUVBuf1Size, u32InputYUVBuf1Stride,
                u32YuvBufHeight);
        return MI_ERR_VENC_ILLEGAL_PARAM;
    }

    return MI_SUCCESS;
}

static inline MI_S32 _MI_VENC_IMPL_ClearRoiAttrIfResChange(MI_U32 u32OriWidth, MI_U32 u32OriHeight, MI_VENC_IMPL_ChnRes_t *pstChnRes)
{
    MI_S32 s32Ret;
    MI_U32 u32Width;
    MI_U32 u32Height;

    s32Ret = _MI_VENC_IMPL_GetResolution(&pstChnRes->stChnAttr, &u32Width, &u32Height);
    if (s32Ret != MI_SUCCESS)
    {
        DBG_ERR(5655, "dev%u chn%u get resolution\n", pstChnRes->pstDevRes->u32DevId, pstChnRes->u32ChnId);
        return MI_ERR_VENC_ILLEGAL_PARAM;
    }

    if ((u32OriWidth != u32Width || u32OriHeight != u32Height)
        && (pstChnRes->stCustMap[0].bAvailable == TRUE || pstChnRes->stCustMap[1].bAvailable == TRUE))
    {
        pstChnRes->bSetCusMap = TRUE;
    }

    if ((u32OriWidth != u32Width || u32OriHeight != u32Height) && pstChnRes->bSetRoi)
    {
        int i;

        for (i = 0; i < 16; i++)
        {
            memset(&pstChnRes->astRoiCfg[i], 0, sizeof(MHAL_VENC_RoiCfg_t));
            pstChnRes->astRoiCfg[i].stVerCtl.u32Size = sizeof(MHAL_VENC_RoiCfg_t);
            pstChnRes->astRoiCfg[i].stVerCtl.u32Version = 2;
        }
        pstChnRes->bSetRoi = FALSE;
        DBG_WRN(5682, "dev%u chn%u resolution (%u %u) has been changed to (%u %u), clear the ROI area\n", pstChnRes->pstDevRes->u32DevId, pstChnRes->u32ChnId,
                u32OriWidth, u32OriHeight, u32Width, u32Height);
    }

    return s32Ret;
}

static inline MI_S32 _MI_VENC_IMPL_UpdateResolution(MI_VENC_IMPL_ChnRes_t *pstChnRes, MI_U16 u16Width, MI_U16 u16Height)
{
    MI_S32 s32Ret;
    MI_U32 u32OriWidth;
    MI_U32 u32OriHeight;
    MI_VENC_ChnAttr_t *pstAttr = &pstChnRes->stChnAttr;

    s32Ret = _MI_VENC_IMPL_GetResolution(pstAttr, &u32OriWidth, &u32OriHeight);
    if (s32Ret != MI_SUCCESS)
    {
        DBG_ERR(5699, "dev%u chn%u unable to get resolution\n", pstChnRes->pstDevRes->u32DevId, pstChnRes->u32ChnId);
        return s32Ret;
    }

    s32Ret = _MI_VENC_IMPL_SetResolution(pstAttr, u16Width, u16Height);
    if (s32Ret != MI_SUCCESS)
    {
        DBG_ERR(5706, "dev%u chn%u unable to set resolution\n", pstChnRes->pstDevRes->u32DevId, pstChnRes->u32ChnId);
        return s32Ret;
    }

    s32Ret = _MI_VENC_IMPL_ValidateResolution(pstAttr, pstChnRes);
    if (s32Ret != MI_SUCCESS)
    {
        if (_MI_VENC_IMPL_SetResolution(pstAttr, u32OriWidth, u32OriHeight) != MI_SUCCESS)
        {
            DBG_ERR(5716, "dev%u chn%u unable to set resolution\n", pstChnRes->pstDevRes->u32DevId, pstChnRes->u32ChnId);
        }
        return s32Ret;
    }

    DBG_WRN(5722, "dev%u chn%u auto change resolution from [%dx%d] to [%dx%d]\n", pstChnRes->pstDevRes->u32DevId, pstChnRes->u32ChnId, u32OriWidth, u32OriHeight,
            u16Width, u16Height);
    _MI_VENC_IMPL_ClearRoiAttrIfResChange(u32OriWidth, u32OriHeight, pstChnRes);
    pstChnRes->bSetConfig = TRUE;
    pstChnRes->bSetVeAttr = TRUE;

    return s32Ret;
}

static inline MI_S32 _MI_VENC_IMPL_ConfigureEarlyTerminate(MI_VENC_IMPL_ChnRes_t *pstChnRes, MI_BOOL bEnable)
{
    MI_S32 s32Ret = MI_SUCCESS;

    if (pstChnRes->stChnAttr.stVeAttr.eType == E_MI_VENC_MODTYPE_H265E)
    {
        MHAL_VENC_EarlyTerminate_t stEarlyTerm;

        memset(&stEarlyTerm, 0, sizeof(stEarlyTerm));
        stEarlyTerm.stVerCtl.u32Size = sizeof(stEarlyTerm);
        stEarlyTerm.stVerCtl.u32Version = 1;
        stEarlyTerm.bEnable = bEnable;
        if (_MI_VENC_IMPL_MhalVencSetParam(pstChnRes, E_MHAL_VENC_265_EARLY_TERMINATE, (MHAL_VENC_Param_t *)&stEarlyTerm) != MI_SUCCESS)
        {
            DBG_ERR(5746, "dev%u chn%u unable to open early terminate\n", pstChnRes->pstDevRes->u32DevId, pstChnRes->u32ChnId);
            return MI_ERR_VENC_ILLEGAL_PARAM;
        }
    }

    return s32Ret;
}

static MI_S32 _MI_VENC_IMPL_GetRoiCfg(MI_VENC_IMPL_ChnRes_t *pstChnRes, MHAL_VENC_RoiMode_e eRoiMode, MHAL_VENC_RoiCfg_t *pstMhalRoiCfg)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MHAL_VENC_IDX eMhalIndex;

    if (pstChnRes == NULL)
    {
        DBG_ERR(5762, "%s null ptr\n", "pstChnRes");
        return MI_ERR_VENC_NULL_PTR;
    }
    if (!pstChnRes->bCreate)
    {
        return MI_ERR_VENC_UNEXIST;
    }

    memset(pstMhalRoiCfg, 0, sizeof(MHAL_VENC_RoiCfg_t));
    pstMhalRoiCfg->stVerCtl.u32Size = sizeof(MHAL_VENC_RoiCfg_t);
    pstMhalRoiCfg->stVerCtl.u32Version = 2;
    switch (pstChnRes->stChnAttr.stVeAttr.eType)
    {
        case E_MI_VENC_MODTYPE_H264E:
            eMhalIndex = E_MHAL_VENC_264_ROI;
            break;
        case E_MI_VENC_MODTYPE_H265E:
            eMhalIndex = E_MHAL_VENC_265_ROI;
            break;
        default:
            DBG_ERR(5782, "dev%u chn%u unsupport eType:%u\n", pstChnRes->pstDevRes->u32DevId, pstChnRes->u32ChnId, pstChnRes->stChnAttr.stVeAttr.eType);
            return MI_ERR_VENC_NOT_SUPPORT;
    }
    pstMhalRoiCfg->eRoiMode = eRoiMode;

    s32Ret = _MI_VENC_IMPL_MhalVencGetParam(pstChnRes, eMhalIndex, (MHAL_VENC_Param_t *)pstMhalRoiCfg);
    if (s32Ret != MI_SUCCESS)
    {
        DBG_ERR(5791, "dev%u chn%u get param err:0x%x\n", pstChnRes->pstDevRes->u32DevId, pstChnRes->u32ChnId, s32Ret);
        return MI_ERR_VENC_UNDEFINED;
    }

    return s32Ret;
}

static inline MI_S32 _MI_VENC_IMPL_RestoreChn(MI_VENC_IMPL_ChnRes_t *pstChnRes)
{
    MI_S32 s32Ret;
    MHAL_VENC_ParamInt_t stInt;

    stInt.stVerCtl.u32Size = sizeof(stInt);
    stInt.stVerCtl.u32Version = 1;
    stInt.u32Val = g_stMiVencModParam.use_ring_ref;
    s32Ret = _MI_VENC_IMPL_MhalVencSetParam(pstChnRes, E_MHAL_VENC_RESTORE, (MHAL_VENC_Param_t *)&stInt);
    if (s32Ret != MI_SUCCESS)
    {
        DBG_ERR(5808, "dev%u chn%u restore err:0x%x\n", pstChnRes->pstDevRes->u32DevId, pstChnRes->u32ChnId, s32Ret);
        return s32Ret;
    }

    return s32Ret;
}

static inline MI_S32 _MI_VENC_IMPL_IsFrameLost(MI_VENC_IMPL_ChnRes_t *pstChnRes, MHAL_VENC_EncResult_t *pstEncResult)
{
    MI_BOOL bDropFrame = FALSE;

    if (pstChnRes->stDbgFsChnInfo.s32DbgFrmLost > 1)
    {
        if (pstEncResult->stFrameInfo.eRefType == E_MHAL_VENC_REF_TYPE_BASE_IDR)
        {
            CamOsPrintf("[%s %d]dev%u chn%u I:%d\n", "", 5824, pstChnRes->pstDevRes->u32DevId, pstChnRes->u32ChnId, pstEncResult->u32OutputBufUsed);
        }
        else
        {
            CamOsPrintf("[%s %d]dev%u chn%u P:%d\n", "", 5829, pstChnRes->pstDevRes->u32DevId, pstChnRes->u32ChnId, pstEncResult->u32OutputBufUsed);
        }
    }

    if (pstChnRes->stFrameLost.bFrmLostOpen && _MI_VENC_IMPL_IsH26xDevice(pstChnRes->pstDevRes->u32DevId))
    {
        if (pstChnRes->stFLCtx.s16DropGap < 0)
        {
            MI_U32 u32FrmThr = pstChnRes->stFLCtx.u32PFrmThr;

            if (pstEncResult->stFrameInfo.eRefType != E_MHAL_VENC_REF_TYPE_BASE_IDR)
            {
                MI_U32 u32CurFrameBytes;


                u32CurFrameBytes = (pstChnRes->stFLCtx.u32WindowBytes + pstEncResult->u32OutputBufUsed
                                    - pstChnRes->stFLCtx.u32FrmBytes[pstChnRes->stFLCtx.u16Idx])
                                   / g_stMiVencModParam.frm_lost_win;
                if (u32CurFrameBytes > u32FrmThr)
                {
                    pstChnRes->stFLCtx.s16DropGap = pstChnRes->stFrameLost.u32EncFrmGaps - 1;
                    if (pstChnRes->stDbgFsChnInfo.s32DbgFrmLost > 0)
                    {
                        DBG_WRN(5870, "dev%u chn%u Frame Lost\n", pstChnRes->pstDevRes->u32DevId, pstChnRes->u32ChnId);
                    }
                    pstChnRes->stFLCtx.u32WindowBytes -= pstChnRes->stFLCtx.u32FrmBytes[pstChnRes->stFLCtx.u16Idx];
                    pstChnRes->stFLCtx.u32FrmBytes[pstChnRes->stFLCtx.u16Idx] = 0;
                    pstChnRes->stFLCtx.u16Idx++;
                    if (pstChnRes->stFLCtx.u16Idx >= g_stMiVencModParam.frm_lost_win)
                    {
                        pstChnRes->stFLCtx.u16Idx = 0;
                    }
                    pstChnRes->stFLCtx.u32GopFrmCnt++;
                    bDropFrame = TRUE;
                    return bDropFrame;
                }
            }
        }
        else
        {
            pstChnRes->stFLCtx.s16DropGap--;
            if (pstChnRes->stDbgFsChnInfo.s32DbgFrmLost > 1)
            {
                CamOsPrintf("[%s %d]--\n", "", 5892);
            }
        }

        if (pstEncResult->stFrameInfo.eRefType == E_MHAL_VENC_REF_TYPE_BASE_IDR)
        {
            MI_U32 u32ByteRate;

            if (pstChnRes->stFLCtx.u32GopPBytes)
            {
                if (pstChnRes->stFLCtx.u32LastGopPBytes)
                {
                    pstChnRes->stFLCtx.u32LastGopPBytes =
                        (pstChnRes->stFLCtx.u32LastGopPBytes * 3 + pstChnRes->stFLCtx.u32GopPBytes) / 4;
                }
                else
                {
                    pstChnRes->stFLCtx.u32LastGopPBytes = pstChnRes->stFLCtx.u32GopPBytes;
                }
            }

            if (pstChnRes->stFLCtx.u32LastGopPBytes == 0)
            {
                if (pstChnRes->stCtx.u32TargetBitrate)
                {
                    u32ByteRate = pstChnRes->stCtx.u32TargetBitrate / 8;
                }
                else
                {
                    u32ByteRate = pstChnRes->stFrameLost.u32FrmLostBpsThr / 16;
                }
            }
            else
            {
                u32ByteRate = pstChnRes->stFLCtx.u32LastGopPBytes / pstChnRes->stFLCtx.u32GopFrmCnt
                              * pstChnRes->stCtx.u32SrcFrmRateNum / pstChnRes->stCtx.u32SrcFrmRateDen;
            }

            if (u32ByteRate == 0)
            {
                DBG_ERR(5933, "0 byte rate\n");
                u32ByteRate = 1;
            }
            pstChnRes->stFLCtx.u32ByteRate = u32ByteRate;

            pstChnRes->stFLCtx.u32IFrmThr =
                (MI_U64)(pstChnRes->stFrameLost.u32FrmLostBpsThr / 8) * pstEncResult->u32OutputBufUsed / u32ByteRate;
            if (pstChnRes->stDbgFsChnInfo.s32DbgFrmLost > 1)
            {
                CamOsPrintf("[%s %d]u32ByteRate:%d (bps:%d)\n", "", 5943, u32ByteRate, u32ByteRate * 8);
                CamOsPrintf("[%s %d]New I.thr:%d  (%d/%d)\n", "", 5944, pstChnRes->stFLCtx.u32IFrmThr, u32ByteRate * 8,
                       pstChnRes->stFrameLost.u32FrmLostBpsThr);
            }

            if (pstChnRes->stFLCtx.u32LastGopPBytes && pstChnRes->stFLCtx.u32GopFrmCnt)
            {
                pstChnRes->stFLCtx.u32PFrmThr = (MI_U64)(pstChnRes->stFrameLost.u32FrmLostBpsThr / 8)
                                                * pstChnRes->stFLCtx.u32LastGopPBytes / u32ByteRate
                                                / pstChnRes->stFLCtx.u32GopFrmCnt;
                if (pstChnRes->stDbgFsChnInfo.s32DbgFrmLost > 1)
                {
                    CamOsPrintf("[%s %d]GopBytes:%d Last:%d cnt:%d\n", "", 5959, pstChnRes->stFLCtx.u32GopPBytes,
                           pstChnRes->stFLCtx.u32LastGopPBytes, pstChnRes->stFLCtx.u32GopFrmCnt);
                    CamOsPrintf("[%s %d]New P.thr:%d\n", "", 5961, pstChnRes->stFLCtx.u32PFrmThr);
                }
            }
            pstChnRes->stFLCtx.u32GopFrmCnt = 0;
            pstChnRes->stFLCtx.u32GopPBytes = 0;
        }
        else
        {
            pstChnRes->stFLCtx.u32WindowBytes = pstChnRes->stFLCtx.u32WindowBytes + pstEncResult->u32OutputBufUsed
                                                - pstChnRes->stFLCtx.u32FrmBytes[pstChnRes->stFLCtx.u16Idx];
            pstChnRes->stFLCtx.u32FrmBytes[pstChnRes->stFLCtx.u16Idx] = pstEncResult->u32OutputBufUsed;
            pstChnRes->stFLCtx.u16Idx++;
            if (pstChnRes->stFLCtx.u16Idx >= g_stMiVencModParam.frm_lost_win)
            {
                pstChnRes->stFLCtx.u16Idx = 0;
            }
            pstChnRes->stFLCtx.u32GopPBytes += pstEncResult->u32OutputBufUsed;
            pstChnRes->stFLCtx.u32GopFrmCnt++;
        }
    }

    return bDropFrame;
}

static inline MI_BOOL _MI_VENC_IMPL_IsSuperFrame(MI_VENC_IMPL_ChnRes_t *pstChnRes, MHAL_VENC_EncResult_t *pstEncResult)
{
    MI_BOOL bDrop = FALSE;

    if (pstChnRes->stSuperFrame.eSuperFrmMode != E_MI_VENC_SUPERFRM_NONE
        && !(pstChnRes->eRcPriority == E_MI_VENC_RC_PRIORITY_BITRATE_FIRST
             && pstChnRes->stStat1s.u32Kbps * 1000 < pstChnRes->stCtx.u32TargetBitrate))
    {
        MI_BOOL bSuperFrame = FALSE;

        if (_MI_VENC_IMPL_IsJpegDevice(pstChnRes->pstDevRes->u32DevId)
            || pstEncResult->stFrameInfo.eRefType == E_MHAL_VENC_REF_TYPE_BASE_IDR)
        {
            if (pstChnRes->stDbgFsChnInfo.s32DbgSupFrm > 1)
            {
                CamOsPrintf("[%s %d]dev%u chn%u I_bit:%d\n", "", 6013, pstChnRes->pstDevRes->u32DevId, pstChnRes->u32ChnId,
                   pstEncResult->u32OutputBufUsed * 8);
            }
            if (pstEncResult->u32OutputBufUsed * 8 >= pstChnRes->stSuperFrame.u32SuperIFrmBitsThr
                && pstChnRes->stSuperFrame.u32SuperIFrmBitsThr != 0)
            {
                if (pstChnRes->stDbgFsChnInfo.s32DbgSupFrm > 0)
                {
                    CamOsPrintf("[%s %d]Super I Frame: dev%u chn%u bits:%d, thr:%d, times:%d\n", "", 6024,
                                pstChnRes->pstDevRes->u32DevId, pstChnRes->u32ChnId, pstEncResult->u32OutputBufUsed * 8, pstChnRes->stSuperFrame.u32SuperIFrmBitsThr,
                       pstChnRes->stFLCtx.u8AbortCnt);
                }
                bSuperFrame = TRUE;
            }
        }
        else
        {
            if (pstChnRes->stDbgFsChnInfo.s32DbgSupFrm > 1)
            {
                CamOsPrintf("[%s %d]dev%u chn%u P_bit:%d\n", "", 6039, pstChnRes->pstDevRes->u32DevId, pstChnRes->u32ChnId,
                   pstEncResult->u32OutputBufUsed * 8);
            }
            if (pstEncResult->u32OutputBufUsed * 8 >= pstChnRes->stSuperFrame.u32SuperPFrmBitsThr
                && pstChnRes->stSuperFrame.u32SuperPFrmBitsThr != 0)
            {
                if (pstChnRes->stDbgFsChnInfo.s32DbgSupFrm > 0)
                {
                    DBG_WRN(6050, "Super P Frame: dev%u chn%u bits:%d, thr:%d, times:%d\n", pstChnRes->pstDevRes->u32DevId, pstChnRes->u32ChnId,
                            pstEncResult->u32OutputBufUsed * 8, pstChnRes->stSuperFrame.u32SuperPFrmBitsThr,
                            pstChnRes->stFLCtx.u8AbortCnt);
                }
                bSuperFrame = TRUE;
            }
        }
        bDrop = bSuperFrame;
    }

    return bDrop;
}

static inline MI_S32 _MI_VENC_IMPL_AbortFrame(MI_VENC_IMPL_ChnRes_t *pstChnRes, MHAL_VENC_EncResult_t *pstEncResult, MI_BOOL *bReencode)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MS_S32 s32MhalRet;
    MI_BOOL bShrinkNextFrame;

    if (_MI_VENC_IMPL_IsH26xDevice(pstChnRes->pstDevRes->u32DevId))
    {
        if (_MI_VENC_IMPL_IsAfterChipV3())
        {
            DBG_WRN(6086, "dev%u chn%u fail to re-encode/discard, generate next GOP.SuperFrmMode:%u IFrmBitsThr:%u PFrmBitsThr:%u\n", pstChnRes->pstDevRes->u32DevId,
                    pstChnRes->u32ChnId, pstChnRes->stSuperFrame.eSuperFrmMode, pstChnRes->stSuperFrame.u32SuperIFrmBitsThr,
                    pstChnRes->stSuperFrame.u32SuperPFrmBitsThr);
            pstChnRes->bRequestIdr = TRUE;
            bShrinkNextFrame = (pstChnRes->stSuperFrame.eSuperFrmMode == E_MI_VENC_SUPERFRM_DISCARD);
            if (bShrinkNextFrame)
            {
                MHAL_VENC_FrameCfg_t stFrame;

                memset(&stFrame, 0, sizeof(stFrame));
                stFrame.stVerCtl.u32Size = sizeof(stFrame);
                stFrame.stVerCtl.u32Version = 1;
                if (pstChnRes->stFLCtx.u8AbortCnt < g_stMiVencModParam.discard_max_cnt)
                {
                    pstChnRes->stFLCtx.u8AbortCnt++;
                }
                stFrame.s8QpOffset = pstChnRes->stFLCtx.u8AbortCnt * g_stMiVencModParam.discard_dqp;
                stFrame.u32IFrmSizeThr = 0;
                stFrame.u32PFrmSizeThr = 0;
                s32MhalRet = _MI_VENC_IMPL_MhalVencSetParam(pstChnRes, E_MHAL_VENC_FRAME_CFG, (MHAL_VENC_Param_t *)&stFrame);
                if (s32MhalRet != MI_SUCCESS)
                {
                    DBG_ERR(6110, "dev%u chn%u set frame cfg err:0x%x\n", pstChnRes->pstDevRes->u32DevId, pstChnRes->u32ChnId, s32MhalRet);
                }
            }
            *bReencode = FALSE;
            return s32Ret;
        }
        _MI_VENC_IMPL_RestoreChn(pstChnRes);
    }

    if ((pstChnRes->stFLCtx.u8AbortCnt == g_stMiVencModParam.reencode_max_cnt && pstChnRes->stSuperFrame.eSuperFrmMode == E_MI_VENC_SUPERFRM_REENCODE)
        || (pstChnRes->stFLCtx.u8AbortCnt == g_stMiVencModParam.discard_max_cnt && pstChnRes->stSuperFrame.eSuperFrmMode != E_MI_VENC_SUPERFRM_REENCODE))
    {
        pstChnRes->stFLCtx.u8AbortCnt--;
        DBG_WRN(6125, "dev%u chn%u fail to re-encode/discard, generate next GOP\n", pstChnRes->pstDevRes->u32DevId, pstChnRes->u32ChnId);
        *bReencode = FALSE;
        pstChnRes->bRequestIdr = TRUE;
    }
    else
    {
        MHAL_VENC_FrameCfg_t stFrame;

        pstChnRes->stFLCtx.u8AbortCnt++;
        memset(&stFrame, 0, sizeof(stFrame));
        stFrame.stVerCtl.u32Size = sizeof(stFrame);
        stFrame.stVerCtl.u32Version = 1;
        if (pstChnRes->stSuperFrame.eSuperFrmMode == E_MI_VENC_SUPERFRM_REENCODE)
        {
            stFrame.s8QpOffset = pstChnRes->stFLCtx.u8AbortCnt * g_stMiVencModParam.reencode_dqp;
        }
        else
        {
            stFrame.s8QpOffset = pstChnRes->stFLCtx.u8AbortCnt * g_stMiVencModParam.discard_dqp;
        }
        stFrame.u32IFrmSizeThr = pstChnRes->stSuperFrame.u32SuperIFrmBitsThr * 9 / 10;
        stFrame.u32PFrmSizeThr = pstChnRes->stSuperFrame.u32SuperPFrmBitsThr * 9 / 10;
        s32MhalRet = _MI_VENC_IMPL_MhalVencSetParam(pstChnRes, E_MHAL_VENC_FRAME_CFG, (MHAL_VENC_Param_t *)&stFrame);
        if (s32MhalRet != MI_SUCCESS)
        {
            DBG_ERR(6157, "dev%u chn%u FRAME_CFG err:0x%x\n", pstChnRes->pstDevRes->u32DevId, pstChnRes->u32ChnId, s32MhalRet);
        }
        *bReencode = (pstChnRes->stSuperFrame.eSuperFrmMode == E_MI_VENC_SUPERFRM_REENCODE);
    }

    return s32Ret;
}

static MI_S32 _MI_VENC_IMPL_SetRefMemRingMode(MI_VENC_IMPL_ChnRes_t *pstChnRes, MI_BOOL bEnable)
{
    MI_S32 s32Ret;
    MHAL_VENC_RecRefRing_t stRecRefRing;

    MHAL_VENC_INIT_PARAM(MHAL_VENC_RecRefRing_t, stRecRefRing, 1);
    stRecRefRing.bEnable = bEnable;
    s32Ret = _MI_VENC_IMPL_MhalVencSetParam(pstChnRes, E_MHAL_VENC_REC_REF_RING_ENABLE, (MHAL_VENC_Param_t *)&stRecRefRing);
    if (s32Ret != MI_SUCCESS)
    {
        DBG_ERR(6176, "dev%u chn%u set param err:0x%x\n", pstChnRes->pstDevRes->u32DevId, pstChnRes->u32ChnId, s32Ret);
        return MI_ERR_VENC_UNDEFINED;
    }

    return s32Ret;
}

static inline void _MI_VENC_IMPL_ResetChnRes(MI_VENC_IMPL_ChnRes_t *pstChnRes)
{
    pstChnRes->bCreate = FALSE;
}

static inline MI_BOOL _MI_VENC_IMPL_IsInputFrameMode(MI_VENC_InputSrcBufferMode_e eInputSrcBufferMode)
{
    return (eInputSrcBufferMode == E_MI_VENC_INPUT_MODE_NORMAL_FRMBASE);
}

static inline MI_BOOL _MI_VENC_IMPL_IsInputRingBufMode(MI_VENC_InputSrcBufferMode_e eInputSrcBufferMode)
{
    return (eInputSrcBufferMode == E_MI_VENC_INPUT_MODE_RING_ONE_FRM
            || eInputSrcBufferMode == E_MI_VENC_INPUT_MODE_RING_HALF_FRM);
}

static inline MI_BOOL _MI_VENC_IMPL_IsInputHwAutoSyncMode(MI_VENC_InputSrcBufferMode_e eInputSrcBufferMode)
{
    return (eInputSrcBufferMode == E_MI_VENC_INPUT_MODE_HW_AUTO_SYNC);
}

static inline MI_BOOL _MI_VENC_IMPL_IsInputUnifiedBufMode(MI_VENC_InputSrcBufferMode_e eInputSrcBufferMode)
{
    return (eInputSrcBufferMode == E_MI_VENC_INPUT_MODE_RING_UNIFIED_DMA);
}

static inline MI_BOOL _MI_VENC_IMPL_CoherenceCheckRingMode(MI_U32 u32PicHDivideRingH, MI_VENC_InputSrcBufferMode_e eInputSrcBufferMode)
{
    if (u32PicHDivideRingH == 1)
    {
        if (eInputSrcBufferMode != E_MI_VENC_INPUT_MODE_RING_ONE_FRM)
        {
            DBG_ERR(6228, "eInputRingBufferMode:%u is wrong value\n", eInputSrcBufferMode);
            return FALSE;
        }
    }
    else if (u32PicHDivideRingH == 2)
    {
        if (eInputSrcBufferMode != E_MI_VENC_INPUT_MODE_RING_HALF_FRM)
        {
            DBG_ERR(6239, "eInputRingBufferMode:%u is wrong value\n", eInputSrcBufferMode);
            return FALSE;
        }
    }
    else
    {
        DBG_ERR(6246, "only support one and half buffer mode, wrong value:%u\n", u32PicHDivideRingH);
        return FALSE;
    }

    return TRUE;
}

static inline MHAL_VENC_RingBufferMode_e _MI_VENC_IMPL_MapInputRingModeMi2Mhal(MI_VENC_InputSrcBufferMode_e eInputSrcBufferMode)
{
    MHAL_VENC_RingBufferMode_e eMhalRingBufferMode = E_MHAL_VENC_RING_BUFFER_ONE;

    switch (eInputSrcBufferMode)
    {
        case E_MI_VENC_INPUT_MODE_NORMAL_FRMBASE:
        case E_MI_VENC_INPUT_MODE_RING_ONE_FRM:
            eMhalRingBufferMode = E_MHAL_VENC_RING_BUFFER_ONE;
            break;
        case E_MI_VENC_INPUT_MODE_RING_HALF_FRM:
            eMhalRingBufferMode = E_MHAL_VENC_RING_BUFFER_HALF;
            break;
        case E_MI_VENC_INPUT_MODE_HW_AUTO_SYNC:
            eMhalRingBufferMode = E_MHAL_VENC_RING_BUFFER_AUTO;
            break;
        case E_MI_VENC_INPUT_MODE_RING_UNIFIED_DMA:
            eMhalRingBufferMode = E_MHAL_VENC_RING_BUFFER_UDMA;
            break;
        default:
            DBG_ERR(6280, "cannot support this input ring mode:%u\n", eInputSrcBufferMode);
            break;
    }

    return eMhalRingBufferMode;
}

static inline MI_S32 _MI_VENC_IMPL_SetInputPortSideBindMsg(MI_VENC_IMPL_ChnRes_t *pstChnRes)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_U64 u64Msg = 0;
    MI_U8 u8AlignBuff422W, u8AlignBuff422H;
    MI_U8 u8AlignBuffW, u8AlignBuffH;
    MI_VENC_IMPL_DevRes_t *pstDevRes;

    if (pstChnRes == NULL || pstChnRes->pstDevRes == NULL)
    {
        DBG_ERR(6297, "null pointer error, pstChnRes:%px\n", pstChnRes);
        return MI_ERR_VENC_NULL_PTR;
    }
    pstDevRes = pstChnRes->pstDevRes;

    if (_MI_VENC_IMPL_IsJpegDevice(pstDevRes->u32DevId))
    {
        if (pstChnRes->eBindType == E_MI_SYS_BIND_TYPE_REALTIME)
        {
            u8AlignBuffW = pstDevRes->astAlign[pstChnRes->eDevType].tInputIMI.u32AlignBufW;
            u8AlignBuffH = pstDevRes->astAlign[pstChnRes->eDevType].tInputIMI.u32AlignBufH;
            u8AlignBuff422W = pstDevRes->astAlign[pstChnRes->eDevType].tInputIMI422.u32AlignBufW;
            u8AlignBuff422H = pstDevRes->astAlign[pstChnRes->eDevType].tInputIMI422.u32AlignBufH;
        }
        else if (pstChnRes->eBindType == E_MI_SYS_BIND_TYPE_HW_RING)
        {
            u8AlignBuffW = pstDevRes->astAlign[pstChnRes->eDevType].tInputRing.u32AlignBufW;
            u8AlignBuffH = pstDevRes->astAlign[pstChnRes->eDevType].tInputRing.u32AlignBufH;
            u8AlignBuff422W = pstDevRes->astAlign[pstChnRes->eDevType].tInputRing422.u32AlignBufW;
            u8AlignBuff422H = pstDevRes->astAlign[pstChnRes->eDevType].tInputRing422.u32AlignBufH;
        }
        else
        {
            u8AlignBuffW = pstDevRes->astAlign[pstChnRes->eDevType].tInputNormal.u32AlignBufW;
            u8AlignBuffH = pstDevRes->astAlign[pstChnRes->eDevType].tInputNormal.u32AlignBufH;
            u8AlignBuff422W = pstDevRes->astAlign[pstChnRes->eDevType].tInputNormal422.u32AlignBufW;
            u8AlignBuff422H = pstDevRes->astAlign[pstChnRes->eDevType].tInputNormal422.u32AlignBufH;
        }
    }
    else
    {
        u8AlignBuffW = pstDevRes->astAlign[pstChnRes->eDevType].u32AlignW;
        u8AlignBuffH = pstDevRes->astAlign[pstChnRes->eDevType].u32AlignH;
        u8AlignBuff422W = pstDevRes->astAlign[pstChnRes->eDevType].u32AlignW;
        u8AlignBuff422H = pstDevRes->astAlign[pstChnRes->eDevType].u32AlignH;
    }

    pstChnRes->u32BuffAlign = (u8AlignBuff422W << 24) | (u8AlignBuff422H << 16) | (u8AlignBuffW << 8) | u8AlignBuffH;
    u64Msg = ((MI_U64)0x60000000 << 32) | pstChnRes->u32BuffAlign;
    s32Ret = mi_sys_SetInputPortSidebandMsg(pstDevRes->hMiDev, pstChnRes->u32ChnId, 0, 0, u64Msg);

    return s32Ret;
}

static MI_S32 _MI_VENC_IMPL_SetInputPortBufExtConf(MI_VENC_IMPL_ChnRes_t *pstChnRes)
{
    MI_S32 s32Ret;
    MI_VENC_IMPL_DevRes_t *pstDevRes;
    MI_SYS_FrameBufExtraConfig_t stVencInputAlignment;

    if (pstChnRes == NULL || pstChnRes->pstDevRes == NULL)
    {
        DBG_ERR(6352, "null pointer error, pstChnRes:%px\n", pstChnRes);
        return MI_ERR_VENC_NULL_PTR;
    }
    pstDevRes = pstChnRes->pstDevRes;

    memset(&stVencInputAlignment, 0, sizeof(stVencInputAlignment));
    if (_MI_VENC_IMPL_IsJpegDevice(pstDevRes->u32DevId))
    {
        if (pstChnRes->eBindType == E_MI_SYS_BIND_TYPE_REALTIME)
        {
            stVencInputAlignment.u16BufHAlignment =
                max_t(MI_U32, pstDevRes->astAlign[pstChnRes->eDevType].tInputIMI.u32AlignBufW,
                      pstDevRes->astAlign[pstChnRes->eDevType].tInputIMI422.u32AlignBufW * 2);
            stVencInputAlignment.u16BufVAlignment =
                max_t(MI_U32, pstDevRes->astAlign[pstChnRes->eDevType].tInputIMI.u32AlignBufH,
                      pstDevRes->astAlign[pstChnRes->eDevType].tInputIMI422.u32AlignBufH);
        }
        else if (pstChnRes->eBindType == E_MI_SYS_BIND_TYPE_HW_RING)
        {
            stVencInputAlignment.u16BufHAlignment =
                max_t(MI_U32, pstDevRes->astAlign[pstChnRes->eDevType].tInputRing.u32AlignBufW,
                      pstDevRes->astAlign[pstChnRes->eDevType].tInputRing422.u32AlignBufW * 2);
            stVencInputAlignment.u16BufVAlignment =
                max_t(MI_U32, pstDevRes->astAlign[pstChnRes->eDevType].tInputRing.u32AlignBufH,
                      pstDevRes->astAlign[pstChnRes->eDevType].tInputRing422.u32AlignBufH);
        }
        else
        {
            stVencInputAlignment.u16BufHAlignment =
                max_t(MI_U32, pstDevRes->astAlign[pstChnRes->eDevType].tInputNormal.u32AlignBufW,
                      pstDevRes->astAlign[pstChnRes->eDevType].tInputNormal422.u32AlignBufW * 2);
            stVencInputAlignment.u16BufVAlignment =
                max_t(MI_U32, pstDevRes->astAlign[pstChnRes->eDevType].tInputNormal.u32AlignBufH,
                      pstDevRes->astAlign[pstChnRes->eDevType].tInputNormal422.u32AlignBufH);
        }
    }
    else if (pstChnRes->eBindType == E_MI_SYS_BIND_TYPE_HW_RING && pstChnRes->pstPrevChnRes == NULL)
    {
        stVencInputAlignment.u16BufHAlignment = pstDevRes->astAlign[pstChnRes->eDevType].tInputRing.u32AlignBufW;
        stVencInputAlignment.u16BufVAlignment = pstDevRes->astAlign[pstChnRes->eDevType].tInputRing.u32AlignBufH;
    }
    else
    {
        stVencInputAlignment.u16BufHAlignment = pstDevRes->astAlign[pstChnRes->eDevType].tInputNormal.u32AlignBufW;
        stVencInputAlignment.u16BufVAlignment = pstDevRes->astAlign[pstChnRes->eDevType].tInputNormal.u32AlignBufH;
    }
    stVencInputAlignment.u16BufCompressAlignment = stVencInputAlignment.u16BufHAlignment;
    stVencInputAlignment.bClearPadding = pstDevRes->astExtraCaps[pstChnRes->eDevType].bNeedPadding;
    if (_MI_VENC_IMPL_IsAfterChipV3() && _MI_VENC_IMPL_IsH26xDevice(pstDevRes->u32DevId)
        && (*pstChnRes->stCtx.pu32H % 8) != 0)
    {
        stVencInputAlignment.bClearPadding = TRUE;
    }
    stVencInputAlignment.u16BufChromaAlignment = 1;

    s32Ret = mi_sys_SetInputPortBufExtConf(pstDevRes->hMiDev, pstChnRes->u32ChnId, 0, 0, &stVencInputAlignment);
    if (s32Ret != MI_SUCCESS)
    {
        DBG_ERR(6435, "dev%u chn%u set BufExtConf err:0x%x\n", pstChnRes->pstDevRes->u32DevId, pstChnRes->u32ChnId, s32Ret);
    }

    return s32Ret;
}

static void _MI_VENC_IMPL_WorkerThreadTimeoutMonitor(void *data)
{
    MI_VENC_IMPL_DevRes_t *pstDevRes = (MI_VENC_IMPL_DevRes_t *)data;

    mi_sys_NotifyWakeupISREvent(pstDevRes->hMiDev, 0);
}

static inline MI_VENC_IMPL_DevRes_t *_MI_VENC_IMPL_AllocDevResHandle(MI_VENC_DEV VeDev)
{
    if (VeDev < 0 || VeDev >= E_MI_VENC_DEV_ID_MAX)
    {
        DBG_ERR(6456, "Invalid device id:%d\n", VeDev);
        MI_VENC_BUG_ON(6457, 1);
    }

    if (g_stModRes.pastDevRes[VeDev] == NULL)
    {
        g_stModRes.pastDevRes[VeDev] = CamOsMemAlloc(sizeof(MI_VENC_IMPL_DevRes_t));
        if (g_stModRes.pastDevRes[VeDev] == NULL)
        {
            DBG_WRN(6465, "dev%u CamOsMemAlloc failed\n", VeDev);
            return NULL;
        }
    }

    return g_stModRes.pastDevRes[VeDev];
}

static inline MI_VENC_IMPL_DevRes_t *_MI_VENC_IMPL_GetDevResHandle(MI_VENC_DEV VeDev)
{
    if (VeDev < 0 || VeDev >= E_MI_VENC_DEV_ID_MAX)
    {
        DBG_ERR(6477, "Invalid device id:%d\n", VeDev);
        MI_VENC_BUG_ON(6478, 1);
    }

    return g_stModRes.pastDevRes[VeDev];
}

static inline MI_S32 _MI_VENC_IMPL_FreeDevResHandle(MI_VENC_DEV VeDev)
{
    MI_S32 s32Ret = MI_SUCCESS;

    if (VeDev < 0 || VeDev >= E_MI_VENC_DEV_ID_MAX)
    {
        DBG_ERR(6490, "Invalid device id:%d\n", VeDev);
        MI_VENC_BUG_ON(6491, 1);
    }

    if (g_stModRes.pastDevRes[VeDev])
    {
        CamOsMemRelease(g_stModRes.pastDevRes[VeDev]);
        g_stModRes.pastDevRes[VeDev] = NULL;
    }

    return s32Ret;
}

static inline void _MI_VENC_IMPL_InitChnOsRes(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn)
{
    MI_VENC_IMPL_DevRes_t *pstDevRes = _MI_VENC_IMPL_GetDevResHandle(VeDev);

    if (pstDevRes == NULL)
    {
        DBG_ERR(6510, "dev%u is not created.\n", VeDev);
        return;
    }

    MI_VENC_BUG_ON(6514, !pstDevRes->pastChnRes[VeChn]);
    CamOsConditionInit(&pstDevRes->pastChnRes[VeChn]->CustMapWaitqueue);
    CamOsRtMutexInit(&pstDevRes->pastChnRes[VeChn]->stRtMutexLock);
    CamOsTsemInit(&pstDevRes->pastChnRes[VeChn]->stPollSemlock, 1);
}

static inline void _MI_VENC_IMPL_DeInitChnOsRes(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn)
{
    MI_VENC_IMPL_DevRes_t *pstDevRes = _MI_VENC_IMPL_GetDevResHandle(VeDev);

    if (pstDevRes == NULL)
    {
        DBG_ERR(6527, "dev%u is not created.\n", VeDev);
        return;
    }

    MI_VENC_BUG_ON(6531, !pstDevRes->pastChnRes[VeChn]);
    CamOsRtMutexDestroy(&pstDevRes->pastChnRes[VeChn]->stRtMutexLock);
    CamOsTsemDeinit(&pstDevRes->pastChnRes[VeChn]->stPollSemlock);
    CamOsConditionDeinit(&pstDevRes->pastChnRes[VeChn]->CustMapWaitqueue);
}

static inline MI_VENC_IMPL_ChnRes_t *_MI_VENC_IMPL_AllocChnResHandle(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn)
{
    MI_VENC_IMPL_DevRes_t *pstDevRes = _MI_VENC_IMPL_GetDevResHandle(VeDev);
    MI_COMMON_PollFile_t *pstPollFile = NULL;

    if (pstDevRes->pastChnRes[VeChn] == NULL)
    {
        pstDevRes->pastChnRes[VeChn] = CamOsMemAlloc(sizeof(MI_VENC_IMPL_ChnRes_t));
        if (pstDevRes->pastChnRes[VeChn] == NULL)
        {
            DBG_WRN(6562, "dev%u chn%u CamOsMemAlloc failed.\n", VeDev, VeChn);
            return NULL;
        }
    }
    else if (!pstDevRes->pastChnRes[VeChn]->bCreate)
    {
        _MI_VENC_IMPL_DeInitChnOsRes(VeDev, VeChn);
        pstPollFile = pstDevRes->pastChnRes[VeChn]->pstPollFile;
    }
    else
    {
        DBG_WRN(6570, "dev%u chn%u is already created.\n", VeDev, VeChn);
        return NULL;
    }

    memset(pstDevRes->pastChnRes[VeChn], 0, sizeof(MI_VENC_IMPL_ChnRes_t));
    _MI_VENC_IMPL_InitChnOsRes(VeDev, VeChn);
    pstDevRes->pastChnRes[VeChn]->pstPollFile = pstPollFile;
    pstDevRes->pastChnRes[VeChn]->u32ChnId = VeChn;
    pstDevRes->pastChnRes[VeChn]->pstDevRes = pstDevRes;

    return pstDevRes->pastChnRes[VeChn];
}

static inline MI_S32 _MI_VENC_IMPL_FreeChnResHandle(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_VENC_IMPL_DevRes_t *pstDevRes;

    if (VeChn < 0 || VeChn >= VENC_MAX_CHN_NUM)
    {
        DBG_ERR(6594, "Invalid channel id:%d\n", VeChn);
        MI_VENC_BUG_ON(6595, 1);
    }

    pstDevRes = _MI_VENC_IMPL_GetDevResHandle(VeDev);
    if (pstDevRes == NULL)
    {
        DBG_ERR(6601, "dev%u is not created.\n", VeDev);
        return MI_ERR_VENC_UNEXIST;
    }

    if (pstDevRes->pastChnRes[VeChn])
    {
        if (pstDevRes->pastChnRes[VeChn]->pstPollFile)
        {
            MI_VENC_IMPL_PutPollData(VeDev, VeChn);
        }
        _MI_VENC_IMPL_DeInitChnOsRes(VeDev, VeChn);
        CamOsMemRelease(pstDevRes->pastChnRes[VeChn]);
        pstDevRes->pastChnRes[VeChn] = NULL;
    }

    return s32Ret;
}

static inline MI_VENC_IMPL_ChnRes_t *_MI_VENC_IMPL_GetChnResHandle(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn)
{
    if (VeDev < 0 || VeDev >= E_MI_VENC_DEV_ID_MAX)
    {
        DBG_ERR(6625, "Invalid device id:%d\n", VeDev);
        MI_VENC_BUG_ON(6626, 1);
    }

    if (VeChn < 0 || VeChn >= VENC_MAX_CHN_NUM)
    {
        DBG_ERR(6631, "Invalid channel id:%d\n", VeChn);
        MI_VENC_BUG_ON(6632, 1);
    }

    if (g_stModRes.pastDevRes[VeDev] == NULL)
    {
        DBG_ERR(6637, "dev%u is not created.\n", VeDev);
        return NULL;
    }

    return g_stModRes.pastDevRes[VeDev]->pastChnRes[VeChn];
}

static MI_S32 _MI_VENC_IMPL_FindChnIdByInOutAddr(MI_VENC_IMPL_DevRes_t *pstDevRes, MS_U64 phyCurrInBuf, MS_U64 phyCurrOutBuf)
{
    MI_S32 s32ChnId;
    MI_VENC_IMPL_ChnRes_t *pstChnRes;
    MI_VENC_IMPL_TaskInfo_t *pstTaskInfo;

    if (phyCurrOutBuf == 0)
    {
        DBG_ERR(6654, "output addr is zero!!!\n");
    }
    else
    {
        for (s32ChnId = 0; s32ChnId < VENC_MAX_CHN_NUM; s32ChnId++)
        {
            pstChnRes = _MI_VENC_IMPL_GetChnResHandle(pstDevRes->u32DevId, s32ChnId);
            if (pstChnRes && pstChnRes->bCreate && pstChnRes->pstDevRes == pstDevRes)
            {
                CamOsSpinLock(&pstChnRes->spinlock_of_task_info_list);
                CAM_OS_LIST_FOR_EACH_ENTRY(pstTaskInfo, &pstChnRes->list_head_task_info, list_entry_task_info)
                {
                    if (phyCurrInBuf == pstTaskInfo->phyInputYUVBuf1 && phyCurrOutBuf == pstTaskInfo->stNextFreeSpace.PA)
                    {
                        CamOsSpinUnlock(&pstChnRes->spinlock_of_task_info_list);
                        return s32ChnId;
                    }
                }
                CamOsSpinUnlock(&pstChnRes->spinlock_of_task_info_list);
            }
        }
    }

    DBG_ERR(6682, "phyCurrInBuf:0x%llx phyCurrOutBuf:0x%llx\n", phyCurrInBuf, phyCurrOutBuf);
    for (s32ChnId = 0; s32ChnId < VENC_MAX_CHN_NUM; s32ChnId++)
    {
        pstChnRes = _MI_VENC_IMPL_GetChnResHandle(pstDevRes->u32DevId, s32ChnId);
        if (pstChnRes && pstChnRes->bCreate && pstChnRes->pstDevRes == pstDevRes)
        {
            CamOsSpinLock(&pstChnRes->spinlock_of_task_info_list);
            CAM_OS_LIST_FOR_EACH_ENTRY(pstTaskInfo, &pstChnRes->list_head_task_info, list_entry_task_info)
            {
                DBG_ERR(6695, "phyInputYUVBuf1:0x%llx PA:0x%llx\n", pstTaskInfo->phyInputYUVBuf1,
                        pstTaskInfo->stNextFreeSpace.PA);
            }
            CamOsSpinUnlock(&pstChnRes->spinlock_of_task_info_list);
        }
    }
    MI_VENC_BUG_ON(6701, 1);

    return -1;
}

static MI_VENC_IMPL_TaskInfo_t *_MI_VENC_IMPL_FindTaskInfoByInOutAddr(MI_VENC_IMPL_ChnRes_t *pstChnRes, MS_U64 phyCurrInBuf,
                                                                      MS_U64 phyCurrOutBuf)
{
    MI_VENC_IMPL_TaskInfo_t *pstTaskInfo;

    MI_VENC_BUG_ON(6711, NULL == pstChnRes);
    CamOsSpinLock(&pstChnRes->spinlock_of_task_info_list);
    CAM_OS_LIST_FOR_EACH_ENTRY(pstTaskInfo, &pstChnRes->list_head_task_info, list_entry_task_info)
    {
        if ((phyCurrInBuf == pstTaskInfo->phyInputYUVBuf1 || pstChnRes->stCrop.bEnable)
            && phyCurrOutBuf == pstTaskInfo->stNextFreeSpace.PA)
        {
            CamOsSpinUnlock(&pstChnRes->spinlock_of_task_info_list);
            return pstTaskInfo;
        }
    }
    CamOsSpinUnlock(&pstChnRes->spinlock_of_task_info_list);

    DBG_ERR(6726, "dev%u chn%u can't find task info\n", pstChnRes->pstDevRes->u32DevId, pstChnRes->u32ChnId);
    MI_VENC_BUG_ON(6727, 1);
    return NULL;
}

static MI_S32 _MI_VENC_IMPL_FindChnByInstHandle(mi_venc_DevId_e eDevId, MHAL_VENC_INST_HANDLE hInst)
{
    MI_VENC_IMPL_DevRes_t *pstDevRes;
    MI_VENC_IMPL_ChnRes_t *pstChnRes;
    MI_S32 s32ChnId = -1;
    int i;

    pstDevRes = _MI_VENC_IMPL_GetDevResHandle(eDevId);
    if (pstDevRes == NULL)
    {
        DBG_ERR(6743, "dev%u is not created.\n", eDevId);
        MI_VENC_BUG_ON(6744, 1);
    }

    if (hInst != NULL)
    {
        if (pstDevRes->s32CacheMmaChn >= 0 && pstDevRes->s32CacheMmaChn < VENC_MAX_CHN_NUM)
        {
            pstChnRes = _MI_VENC_IMPL_GetChnResHandle(pstDevRes->u32DevId, pstDevRes->s32CacheMmaChn);
            if (pstChnRes && pstChnRes->hInst == hInst)
            {
                s32ChnId = pstDevRes->s32CacheMmaChn;
            }
        }

        if (s32ChnId < 0)
        {
            for (i = 0; i < ARRAY_SIZE(pstDevRes->pastSlotChnRes); i++)
            {
                pstChnRes = pstDevRes->pastSlotChnRes[i];
                if (pstChnRes && pstChnRes->hInst == hInst)
                {
                    s32ChnId = pstChnRes->u32ChnId;
                    break;
                }
            }
            if (i == ARRAY_SIZE(pstDevRes->pastSlotChnRes))
            {
                DBG_ERR(6777, "dev%u cannot find available channel by inst handle:0x%px\n", pstDevRes->u32DevId, hInst);
            }
        }
    }

    pstDevRes->s32CacheMmaChn = s32ChnId;
    return s32ChnId;
}

static void _MI_VENC_IMPL_ReleaseRingPoolRecords(MI_VENC_IMPL_ChnRes_t *pstChnRes)
{
    MI_S32 s32Ret;
    MI_SYS_RingPool_Record_t stRingPoolRecord;

    if (pstChnRes->hRingPoolHandle == NULL)
    {
        return;
    }

    s32Ret = mi_sys_RingPool_GetHeadRecordTimeout(pstChnRes->hRingPoolHandle, pstChnRes->u32ChnId, &stRingPoolRecord, TRUE, 0);
    while (s32Ret == MI_SUCCESS)
    {
        if (stRingPoolRecord.u64ExtFlags & 1)
        {
            pstChnRes->u32InternalRlsCnt++;
        }
        mi_sys_RingPool_ReleaseHeadRecord(pstChnRes->hRingPoolHandle, pstChnRes->u32ChnId, FALSE);
        s32Ret =
            mi_sys_RingPool_GetHeadRecordTimeout(pstChnRes->hRingPoolHandle, pstChnRes->u32ChnId, &stRingPoolRecord, TRUE, 0);
    }
}

static void _MI_VENC_IMPL_StreamOnAllChannel(MI_VENC_IMPL_DevRes_t *pstDevRes)
{
    MI_S32 s32Ret;
    MI_VENC_IMPL_ChnRes_t *pstChnRes;
    MI_U32 u32ChnId;
    MI_U32 i;

    for (u32ChnId = 0; u32ChnId < VENC_MAX_CHN_NUM; u32ChnId++)
    {
        pstChnRes = _MI_VENC_IMPL_GetChnResHandle(pstDevRes->u32DevId, u32ChnId);
        if (!pstChnRes || !pstChnRes->bCreate || pstChnRes->pstDevRes != pstDevRes)
        {
            continue;
        }

        CamOsRtMutexLock(&pstChnRes->stRtMutexLock);
        if (pstChnRes->bStart)
        {
            s32Ret = _MI_VENC_IMPL_MhalVencSetParam(pstChnRes, E_MHAL_VENC_IDX_STREAM_ON,
                                                    (MHAL_VENC_Param_t *)&pstChnRes->stVencInternalBuf);
            if (s32Ret != MI_SUCCESS)
            {
                DBG_ERR(6830, "dev%u chn%u temp STREAM on err:0x%x\n", pstDevRes->u32DevId, pstChnRes->u32ChnId, s32Ret);
            }
            else
            {
                pstChnRes->bStreamOn = TRUE;
                pstChnRes->u32SmoothCountGop = 0;
                for (i = 0; i < MAX_ROI_AREA; i++)
                {
                    s32Ret = _MI_VENC_IMPL_SetRoiCfg(pstChnRes, i);
                    if (s32Ret != MI_SUCCESS)
                    {
                        DBG_ERR(6847, "dev%u chn%u SetRoiCfg err:0x%x\n", pstDevRes->u32DevId, pstChnRes->u32ChnId, s32Ret);
                    }
                }
                _MI_VENC_IMPL_SetIntraFresh(pstChnRes);
                _MI_VENC_IMPL_SetSliceSplit(pstChnRes);
            }
        }
        CamOsRtMutexUnlock(&pstChnRes->stRtMutexLock);
    }
}

static void _MI_VENC_IMPL_StreamOffAllChannel(MI_VENC_IMPL_DevRes_t *pstDevRes)
{
    MI_S32 s32Ret;
    MI_VENC_IMPL_ChnRes_t *pstChnRes;
    MI_U32 u32ChnId;
    MHAL_VENC_ParamInt_t stDummy;

    for (u32ChnId = 0; u32ChnId < VENC_MAX_CHN_NUM; u32ChnId++)
    {
        pstChnRes = _MI_VENC_IMPL_GetChnResHandle(pstDevRes->u32DevId, u32ChnId);
        if (!pstChnRes || !pstChnRes->bCreate || pstChnRes->pstDevRes != pstDevRes)
        {
            continue;
        }

        CamOsRtMutexLock(&pstChnRes->stRtMutexLock);
        if (pstChnRes->bStart)
        {
            MHAL_VENC_INIT_PARAM(MHAL_VENC_ParamInt_t, stDummy, 1);
            s32Ret = _MI_VENC_IMPL_MhalVencSetParam(pstChnRes, E_MHAL_VENC_IDX_STREAM_OFF, (MHAL_VENC_Param_t *)&stDummy);
            if (s32Ret != MI_SUCCESS)
            {
                DBG_ERR(6884, "dev%u chn%u temp STREAM off err:0x%x\n", pstDevRes->u32DevId, pstChnRes->u32ChnId, s32Ret);
            }
            else
            {
                pstChnRes->bStreamOn = FALSE;
            }
        }
        CamOsRtMutexUnlock(&pstChnRes->stRtMutexLock);
    }
}

static MI_VENC_IMPL_TaskInfo_t *_MI_VENC_IMPL_GetFreeTaskInfo(MI_VENC_IMPL_ChnRes_t *pstChnRes)
{
    MI_U32 u32TaskIndex;
    MI_VENC_IMPL_TaskInfo_t *pstTaskInfo = NULL;

    for (u32TaskIndex = 0; u32TaskIndex < pstChnRes->u8MaxTaskCnt; u32TaskIndex++)
    {
        pstTaskInfo = &pstChnRes->pstTaskInfoPool[u32TaskIndex];
        if (!pstTaskInfo->bUsed)
        {
            MI_VENC_IMPL_SmoothWindowEncodeInfo_t stTmpEncodeInfo;

            stTmpEncodeInfo = pstTaskInfo->stSmoothWindowEncodeInfo;
            memset(pstTaskInfo, 0, sizeof(MI_VENC_IMPL_TaskInfo_t));
            pstTaskInfo->stSmoothWindowEncodeInfo = stTmpEncodeInfo;
            CamOsSpinLockIrqSave(&pstChnRes->spinlock_of_task_info_list);
            CAM_OS_INIT_LIST_HEAD(&pstTaskInfo->list_entry_task_info);
            CAM_OS_INIT_LIST_HEAD(&pstTaskInfo->list_entry_task_info_of_device);
            CamOsSpinUnlockIrqRestore(&pstChnRes->spinlock_of_task_info_list);
            pstTaskInfo->bUsed = TRUE;
            break;
        }
    }
    MI_VENC_BUG_ON(6922, u32TaskIndex == pstChnRes->u8MaxTaskCnt);

    return pstTaskInfo;
}

static inline void _MI_VENC_IMPL_PutTaskInfo(MI_VENC_IMPL_ChnRes_t *pstChnRes, MI_VENC_IMPL_TaskInfo_t *pstTaskInfo)
{
    if (pstTaskInfo)
    {
        MI_VENC_IMPL_SmoothWindowEncodeInfo_t stTmpEncodeInfo;

        CamOsSpinLockIrqSave(&pstChnRes->spinlock_of_task_info_list);
        CAM_OS_LIST_DEL(&pstTaskInfo->list_entry_task_info);
        CAM_OS_LIST_DEL(&pstTaskInfo->list_entry_task_info_of_device);
        CamOsSpinUnlockIrqRestore(&pstChnRes->spinlock_of_task_info_list);
        stTmpEncodeInfo = pstTaskInfo->stSmoothWindowEncodeInfo;
        memset(pstTaskInfo, 0, sizeof(MI_VENC_IMPL_TaskInfo_t));
        pstTaskInfo->stSmoothWindowEncodeInfo = stTmpEncodeInfo;
    }
}

static inline void _MI_VENC_IMPL_AddTaskInfo(MI_VENC_IMPL_ChnRes_t *pstChnRes, MI_VENC_IMPL_TaskInfo_t *pstTaskInfo)
{
    CamOsSpinLockIrqSave(&pstChnRes->spinlock_of_task_info_list);
    CAM_OS_LIST_ADD_TAIL(&pstTaskInfo->list_entry_task_info, &pstChnRes->list_head_task_info);
    CAM_OS_LIST_ADD_TAIL(&pstTaskInfo->list_entry_task_info_of_device, &pstChnRes->pstDevRes->list_head_task_info_of_device);
    CamOsSpinUnlockIrqRestore(&pstChnRes->spinlock_of_task_info_list);
}

static inline void _MI_VENC_IMPL_PrintIsrInfo(MI_VENC_IMPL_DevRes_t *pstDevRes, MI_VENC_IMPL_ChnRes_t *pstChnRes)
{
    if (pstDevRes)
    {
        DBG_WRN(6962, "dev%u chn%u InFrameCnt:%u OutFrameCnt:%u IsrCnt:[frmDone%u bufFull(%u %u) sliceDone%u ringFull%u reenc:%u timeout%u duringJpeReset%u other%u total%u]\n", pstChnRes->pstDevRes->u32DevId,
                pstChnRes->u32ChnId, pstChnRes->u32InFrameCnt, pstChnRes->u32OutFrameCnt, pstDevRes->u32FrmDoneIsrCnt,
                pstDevRes->u32BufFullIsrCnt, pstDevRes->u32FakeBufFullIsrCnt, pstDevRes->u32SliceDoneIsrCnt,
                pstDevRes->u32RingFullIsrCnt, pstDevRes->u32ReEncIsrCnt, pstDevRes->u32HwTimeoutIsrCnt, pstDevRes->u32DuringJpeResetIsrCnt,
                pstDevRes->u32OtherIsrCnt, pstDevRes->u32IsrCnt);
    }
}

static inline void _MI_VENC_IMPL_AllocSmoothWindowInfo(MI_VENC_IMPL_SmoothWindowInfo_t *pstSmoothWindowInfo, MI_U8 u8SmoothWindowMaxCnt)
{
    MI_VENC_BUG_ON(6975, !pstSmoothWindowInfo);
    memset(pstSmoothWindowInfo, 0, sizeof(MI_VENC_IMPL_SmoothWindowInfo_t));
    pstSmoothWindowInfo->u8SmoothWindowMaxCnt = u8SmoothWindowMaxCnt;
    pstSmoothWindowInfo->pau32SmoothWindowValue = CamOsMemAlloc(sizeof(MI_U32) * u8SmoothWindowMaxCnt);
    memset(pstSmoothWindowInfo->pau32SmoothWindowValue, 0, sizeof(MI_U32) * u8SmoothWindowMaxCnt);
}

static inline void _MI_VENC_IMPL_FreeSmoothWindowInfo(MI_VENC_IMPL_SmoothWindowInfo_t *pstSmoothWindowInfo)
{
    MI_VENC_BUG_ON(6985, !pstSmoothWindowInfo);
    MI_VENC_BUG_ON(6986, !pstSmoothWindowInfo->pau32SmoothWindowValue);
    CamOsMemRelease(pstSmoothWindowInfo->pau32SmoothWindowValue);
}

static void _MI_VENC_IMPL_AppendSmoothWindowValue(MI_VENC_IMPL_SmoothWindowInfo_t *pstSmoothWindowInfo, MI_U32 u32Value)
{
    MI_VENC_BUG_ON(6992, !pstSmoothWindowInfo);
    MI_VENC_BUG_ON(6993, !pstSmoothWindowInfo->pau32SmoothWindowValue);

    pstSmoothWindowInfo->u32SmoothWindowSum -= pstSmoothWindowInfo->pau32SmoothWindowValue[pstSmoothWindowInfo->u8CurSmoothWindowId];
    pstSmoothWindowInfo->pau32SmoothWindowValue[pstSmoothWindowInfo->u8CurSmoothWindowId] = u32Value;
    pstSmoothWindowInfo->u8CurSmoothWindowId++;
    pstSmoothWindowInfo->u32SmoothWindowSum += u32Value;
    if (pstSmoothWindowInfo->u8CurSmoothWindowId >= pstSmoothWindowInfo->u8SmoothWindowMaxCnt)
    {
        pstSmoothWindowInfo->u8CurSmoothWindowId = 0;
    }
    if (pstSmoothWindowInfo->u8SmoothWindowActiveCnt < pstSmoothWindowInfo->u8SmoothWindowMaxCnt)
    {
        pstSmoothWindowInfo->u8SmoothWindowActiveCnt++;
    }
    pstSmoothWindowInfo->u32SmoothValue = pstSmoothWindowInfo->u32SmoothWindowSum / pstSmoothWindowInfo->u8SmoothWindowActiveCnt;

}

static inline void _MI_VENC_IMPL_EncodeTimeInit(MI_VENC_IMPL_ChnRes_t *pstChnRes)
{
    MI_U32 u32TaskIndex;
    MI_VENC_IMPL_TaskInfo_t *pstTaskInfo;

    MI_VENC_BUG_ON(7023, !pstChnRes);
    for (u32TaskIndex = 0; u32TaskIndex < pstChnRes->u8MaxTaskCnt; u32TaskIndex++)
    {
        pstTaskInfo = &pstChnRes->pstTaskInfoPool[u32TaskIndex];
        MI_VENC_BUG_ON(7027, !pstTaskInfo);
        _MI_VENC_IMPL_AllocSmoothWindowInfo(&pstTaskInfo->stSmoothWindowEncodeInfo.stSmoothWindowEncodeTime, 8);
    }
}

static inline void _MI_VENC_IMPL_EncodeTimeDeinit(MI_VENC_IMPL_ChnRes_t *pstChnRes)
{
    MI_U32 u32TaskIndex;
    MI_VENC_IMPL_TaskInfo_t *pstTaskInfo;

    MI_VENC_BUG_ON(7038, !pstChnRes);
    for (u32TaskIndex = 0; u32TaskIndex < pstChnRes->u8MaxTaskCnt; u32TaskIndex++)
    {
        pstTaskInfo = &pstChnRes->pstTaskInfoPool[u32TaskIndex];
        MI_VENC_BUG_ON(7042, !pstTaskInfo);
        _MI_VENC_IMPL_FreeSmoothWindowInfo(&pstTaskInfo->stSmoothWindowEncodeInfo.stSmoothWindowEncodeTime);
    }
}

static inline void _MI_VENC_IMPL_EncodeTimeRecordStart(MI_VENC_IMPL_TaskInfo_t *pstTaskInfo)
{
    MI_VENC_BUG_ON(7049, !pstTaskInfo);
    pstTaskInfo->stSmoothWindowEncodeInfo.u32EncodeFireTimeMs = mi_sys_get_boot_time_in_ns() / 1000000;
}

static inline void _MI_VENC_IMPL_EncodeTimeRecordEnd(MI_VENC_IMPL_TaskInfo_t *pstTaskInfo)
{
    MI_U32 u32EncodeTime;

    MI_VENC_BUG_ON(7057, !pstTaskInfo);
    pstTaskInfo->stSmoothWindowEncodeInfo.u32EncodeDoneTimeMs = mi_sys_get_boot_time_in_ns() / 1000000;
    if (pstTaskInfo->stSmoothWindowEncodeInfo.u32EncodeDoneTimeMs > pstTaskInfo->stSmoothWindowEncodeInfo.u32EncodeFireTimeMs)
    {
        u32EncodeTime = pstTaskInfo->stSmoothWindowEncodeInfo.u32EncodeDoneTimeMs
                        - pstTaskInfo->stSmoothWindowEncodeInfo.u32EncodeFireTimeMs;
        _MI_VENC_IMPL_AppendSmoothWindowValue(&pstTaskInfo->stSmoothWindowEncodeInfo.stSmoothWindowEncodeTime, u32EncodeTime);
    }
}

static inline MI_U32 _MI_VENC_IMPL_GetSmoothEncodeTime(MI_VENC_IMPL_TaskInfo_t *pstTaskInfo)
{
    MI_U32 u32SmoothEncodeTime;

    MI_VENC_BUG_ON(7073, !pstTaskInfo);
    u32SmoothEncodeTime = pstTaskInfo->stSmoothWindowEncodeInfo.stSmoothWindowEncodeTime.u32SmoothValue;
    return u32SmoothEncodeTime;
}

static inline void _MI_VENC_IMPL_RingPoolAllocMinBufferInit(MI_VENC_IMPL_ChnRes_t *pstChnRes)
{
    MI_U32 u32TaskIndex;
    MI_VENC_IMPL_TaskInfo_t *pstTaskInfo;

    MI_VENC_BUG_ON(7084, !pstChnRes);
    for (u32TaskIndex = 0; u32TaskIndex < pstChnRes->u8MaxTaskCnt; u32TaskIndex++)
    {
        pstTaskInfo = &pstChnRes->pstTaskInfoPool[u32TaskIndex];
        MI_VENC_BUG_ON(7088, !pstTaskInfo);
        _MI_VENC_IMPL_AllocSmoothWindowInfo(&pstTaskInfo->stSmoothWindowEncodeInfo.stSmmothWindowRingMinAllocSize, 8);
    }
}

static inline void _MI_VENC_IMPL_RingPoolAllocMinBufferDeinit(MI_VENC_IMPL_ChnRes_t *pstChnRes)
{
    MI_U32 u32TaskIndex;
    MI_VENC_IMPL_TaskInfo_t *pstTaskInfo;

    MI_VENC_BUG_ON(7099, !pstChnRes);
    for (u32TaskIndex = 0; u32TaskIndex < pstChnRes->u8MaxTaskCnt; u32TaskIndex++)
    {
        pstTaskInfo = &pstChnRes->pstTaskInfoPool[u32TaskIndex];
        MI_VENC_BUG_ON(7103, !pstTaskInfo);
        _MI_VENC_IMPL_FreeSmoothWindowInfo(&pstTaskInfo->stSmoothWindowEncodeInfo.stSmmothWindowRingMinAllocSize);
    }
}

static inline void _MI_VENC_IMPL_UpdateRingPoolMinAllocBufferSize(MI_VENC_IMPL_TaskInfo_t *pstTaskInfo, MI_U32 u32RingPoolMinAllocSize)
{
    MI_U32 u32AllocBufferSize = u32RingPoolMinAllocSize;

    MI_VENC_BUG_ON(7112, !pstTaskInfo);
    _MI_VENC_IMPL_AppendSmoothWindowValue(&pstTaskInfo->stSmoothWindowEncodeInfo.stSmmothWindowRingMinAllocSize, u32AllocBufferSize);
}

static inline MI_U32 _MI_VENC_IMPL_GetRingPoolMinAllocBufferSize(MI_VENC_IMPL_TaskInfo_t *pstTaskInfo)
{
    MI_U32 u32RingPooMinAllocSize;

    MI_VENC_BUG_ON(7121, !pstTaskInfo);
    u32RingPooMinAllocSize = pstTaskInfo->stSmoothWindowEncodeInfo.stSmmothWindowRingMinAllocSize.u32SmoothValue;
    return u32RingPooMinAllocSize;
}

static inline void _MI_VENC_IMPL_RingPoolAllocIFrameMinBufferInit(MI_VENC_IMPL_ChnRes_t *pstChnRes)
{
    MI_U32 u32TaskIndex;
    MI_VENC_IMPL_TaskInfo_t *pstTaskInfo;

    MI_VENC_BUG_ON(7131, !pstChnRes);
    for (u32TaskIndex = 0; u32TaskIndex < pstChnRes->u8MaxTaskCnt; u32TaskIndex++)
    {
        pstTaskInfo = &pstChnRes->pstTaskInfoPool[u32TaskIndex];
        MI_VENC_BUG_ON(7135, !pstTaskInfo);
        _MI_VENC_IMPL_AllocSmoothWindowInfo(&pstTaskInfo->stSmoothWindowEncodeInfo.stSmmothWindowRingIFrameMinAllocSize, 8);
    }
}

static inline void _MI_VENC_IMPL_RingPoolAllocIFrameMinBufferDeinit(MI_VENC_IMPL_ChnRes_t *pstChnRes)
{
    MI_U32 u32TaskIndex;
    MI_VENC_IMPL_TaskInfo_t *pstTaskInfo;

    MI_VENC_BUG_ON(7146, !pstChnRes);
    for (u32TaskIndex = 0; u32TaskIndex < pstChnRes->u8MaxTaskCnt; u32TaskIndex++)
    {
        pstTaskInfo = &pstChnRes->pstTaskInfoPool[u32TaskIndex];
        MI_VENC_BUG_ON(7150, !pstTaskInfo);
        _MI_VENC_IMPL_FreeSmoothWindowInfo(&pstTaskInfo->stSmoothWindowEncodeInfo.stSmmothWindowRingIFrameMinAllocSize);
    }
}

static inline void _MI_VENC_IMPL_UpdateRingPoolIFrameMinAllocBufferSize(MI_VENC_IMPL_TaskInfo_t *pstTaskInfo, MI_U32 u32RingPoolMinAllocSize)
{
    MI_U32 u32AllocBufferSize = u32RingPoolMinAllocSize;

    MI_VENC_BUG_ON(7159, !pstTaskInfo);
    _MI_VENC_IMPL_AppendSmoothWindowValue(&pstTaskInfo->stSmoothWindowEncodeInfo.stSmmothWindowRingIFrameMinAllocSize,
                                     u32AllocBufferSize);
}

static inline MI_U32 _MI_VENC_IMPL_GetRingPoolIFrameMinAllocBufferSize(MI_VENC_IMPL_TaskInfo_t *pstTaskInfo)
{
    MI_U32 u32RingPooMinAllocSize;

    MI_VENC_BUG_ON(7168, !pstTaskInfo);
    u32RingPooMinAllocSize = pstTaskInfo->stSmoothWindowEncodeInfo.stSmmothWindowRingIFrameMinAllocSize.u32SmoothValue;
    return u32RingPooMinAllocSize;
}

static inline void _MI_VENC_IMPL_UpdateForceResetFrameCount(MI_VENC_IMPL_ChnRes_t *pstChnRes)
{
    if (pstChnRes->stDbgFsChnInfo.bForceReset)
    {
        pstChnRes->stDbgFsChnInfo.u32ForceResetTotalCount++;
    }
}

static inline MI_BOOL _MI_VENC_IMPL_NeedForceReset(MI_VENC_IMPL_ChnRes_t *pstChnRes)
{
    MI_VENC_IMPL_TaskInfo_t *pstTaskInfo;
    MI_VENC_IMPL_TaskInfo_t *pstDevTaskInfo;

    pstTaskInfo = CAM_OS_LIST_FIRST_ENTRY(&pstChnRes->list_head_task_info, MI_VENC_IMPL_TaskInfo_t, list_entry_task_info);
    pstDevTaskInfo = CAM_OS_LIST_FIRST_ENTRY(&pstChnRes->pstDevRes->list_head_task_info_of_device, MI_VENC_IMPL_TaskInfo_t,
                                             list_entry_task_info_of_device);
    if (pstTaskInfo != pstDevTaskInfo)
    {
        return FALSE;
    }

    if (pstChnRes->stDbgFsChnInfo.bForceReset)
    {
        return (pstChnRes->stDbgFsChnInfo.u32ForceResetTotalCount % pstChnRes->stDbgFsChnInfo.u32ForceResetCriticalCount) == 0;
    }

    return FALSE;
}

static inline void _MI_VENC_IMPL_ShowOutInfo(MI_VENC_IMPL_ChnRes_t *pstChnRes)
{
    if (pstChnRes->stDbgFsChnInfo.bEnableDumpRecordInfo)
    {
        CamOsPrintf("dev%u chn%u show output record info\n", pstChnRes->pstDevRes->u32DevId, pstChnRes->u32ChnId);
        mi_sys_RingPool_DumpRecordInfo(pstChnRes->hRingPoolHandle);
    }
}

static inline MI_S32 _MI_VENC_IMPL_PreResetCodec(MI_VENC_IMPL_DevRes_t *pstDevRes)
{
    MI_S32 s32Ret;
    MHAL_VENC_DevPreReset_t stDevPreReset;

    MHAL_VENC_INIT_PARAM(MHAL_VENC_DevPreReset_t, stDevPreReset, 1);
    stDevPreReset.ePreResetResult = E_MHAL_VENC_PRE_RESET_FAIL;
    s32Ret = _MI_VENC_IMPL_MhalVencSetDevConfig(pstDevRes, E_MI_VENC_DEV_H264, E_MHAL_VENC_DEV_HW_PRERESET,
                                                (MHAL_VENC_Param_t *)&stDevPreReset);
    if (s32Ret != MI_SUCCESS)
    {
        DBG_ERR(7223, "unable to pre reset\n");
        return s32Ret;
    }

    if (stDevPreReset.ePreResetResult == E_MHAL_VENC_PRE_RESET_WAIT_CB)
    {
        pstDevRes->bWaitVCodecPreReset = TRUE;
    }
    DBG_WRN(7231, "bWaitVCodecPreReset:%u ePreResetResult:%u\n", pstDevRes->bWaitVCodecPreReset, stDevPreReset.ePreResetResult);
    pstDevRes->bDevHangHandshakeWithVdec = FALSE;

    return MI_SUCCESS;
}

static inline MI_S32 _MI_VENC_IMPL_CheckYuvOutputBufSize(MI_VENC_IMPL_ChnRes_t *pstChnRes, MI_SYS_BufInfo_t *pstBufInfo)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_U32 u32YuvStride;
    MI_U32 u32YuvHeight;
    MI_U32 u32YuvBufSize;
    MI_U32 u32OriWidth;
    MI_U32 u32OriHeight;
    MI_SYS_FrameBufExtraConfig_t stVencAlignment;
    MI_VENC_IMPL_DevRes_t *pstDevRes = pstChnRes->pstDevRes;

    stVencAlignment.u16BufHAlignment = pstDevRes->astAlign[pstChnRes->eDevType].tInputNormal.u32AlignBufW;
    stVencAlignment.u16BufVAlignment = pstDevRes->astAlign[pstChnRes->eDevType].tInputNormal.u32AlignBufH;
    u32YuvStride = ALIGN((MI_U32)pstBufInfo->stFrameData.u16Width, (MI_U32)stVencAlignment.u16BufHAlignment);
    u32YuvHeight = ALIGN((MI_U32)pstBufInfo->stFrameData.u16Height, (MI_U32)stVencAlignment.u16BufVAlignment);
    u32YuvBufSize = u32YuvStride * (u32YuvHeight + u32YuvHeight / 2);
    if (u32YuvBufSize > pstBufInfo->stFrameData.u32BufSize)
    {
        DBG_ERR(7264, "dev%u chn%u yuv output size: %ux%u over than private pool size: %u, please refine private pool!\n",
                pstDevRes->u32DevId, pstChnRes->u32ChnId, pstBufInfo->stFrameData.u16Width, pstBufInfo->stFrameData.u16Height,
                pstBufInfo->stFrameData.u32BufSize);
        s32Ret = _MI_VENC_IMPL_GetMhalResolution(pstChnRes->pstNextChnRes, &u32OriWidth, &u32OriHeight);
        if (s32Ret != MI_SUCCESS)
        {
            DBG_ERR(7271, "dev%u chn%u unable to get mhal resolution\n", pstDevRes->u32DevId, pstChnRes->pstNextChnRes->u32ChnId);
            return MI_ERR_VENC_ILLEGAL_PARAM;
        }
        if (u32OriWidth < pstBufInfo->stFrameData.u16Width || u32OriHeight < pstBufInfo->stFrameData.u16Height)
        {
            s32Ret = _MI_VENC_IMPL_SetResolution(&pstChnRes->pstNextChnRes->stChnAttr, u32OriWidth, u32OriHeight);
            if (s32Ret != MI_SUCCESS)
            {
                DBG_ERR(7281, "dev%u chn%u unable to set resolution\n", pstDevRes->u32DevId, pstChnRes->pstNextChnRes->u32ChnId);
            }
        }
        return MI_ERR_VENC_ILLEGAL_PARAM;
    }

    return MI_SUCCESS;
}

static inline void _MI_VENC_IMPL_AllocateRgnCmdq(MI_VENC_IMPL_ChnRes_t *pstChnRes, MI_BOOL bStatus)
{
    MI_U32 u32CmdqIdx;

    if (!_MI_VENC_IMPL_IsH26xDevice(pstChnRes->pstDevRes->u32DevId))
    {
        return;
    }

    for (u32CmdqIdx = 0; u32CmdqIdx < ARRAY_SIZE(pstChnRes->pstDevRes->stRgnCmdq); u32CmdqIdx++)
    {
        if (bStatus)
        {
            if (pstChnRes->pstDevRes->stRgnCmdq[u32CmdqIdx].bCmdqFree && pstChnRes->pstDevRes->stRgnCmdq[u32CmdqIdx].pstCmdq)
            {
                pstChnRes->pstRgnMemCmdq = pstChnRes->pstDevRes->stRgnCmdq[u32CmdqIdx].pstCmdq;
                pstChnRes->pstDevRes->stRgnCmdq[u32CmdqIdx].bCmdqFree = FALSE;
                break;
            }
        }
        else if (pstChnRes->pstRgnMemCmdq && pstChnRes->pstRgnMemCmdq == pstChnRes->pstDevRes->stRgnCmdq[u32CmdqIdx].pstCmdq)
        {
            pstChnRes->pstRgnMemCmdq = NULL;
            pstChnRes->pstDevRes->stRgnCmdq[u32CmdqIdx].bCmdqFree = TRUE;
        }
    }

    if (bStatus && !pstChnRes->pstRgnMemCmdq)
    {
        DBG_ERR(7325, "dev%u chn%u not find rgn cmdq\n", pstChnRes->pstDevRes->u32DevId, pstChnRes->u32ChnId);
    }
}

static inline MI_S32 _MI_VENC_IMPL_CheckChnAttr(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn, MI_VENC_ChnAttr_t *pstAttr)
{
    if ((_MI_VENC_IMPL_IsJpegDevice(VeDev) && pstAttr->stVeAttr.eType != E_MI_VENC_MODTYPE_JPEGE)
        || (_MI_VENC_IMPL_IsH26xDevice(VeDev) && pstAttr->stVeAttr.eType == E_MI_VENC_MODTYPE_JPEGE))
    {
        DBG_ERR(7337, "dev%u not match stVeAttr.eType: %d\n", VeDev, pstAttr->stVeAttr.eType);
        return MI_ERR_VENC_ILLEGAL_PARAM;
    }

    return MI_SUCCESS;
}

static MI_S32 _MI_VENC_IMPL_GetRgnSrcId(MI_VENC_IMPL_DevRes_t *pstDevRes)
{
    MI_S32 s32RgnSrcId = -1;

    switch (pstDevRes->u32DevId)
    {
        case MI_VENC_DEV_ID_H264_H265_0:
        case MI_VENC_DEV_ID_JPEG_0:
            s32RgnSrcId = 0;
            break;
        case MI_VENC_DEV_ID_H264_H265_1:
        case MI_VENC_DEV_ID_JPEG_1:
            s32RgnSrcId = 1;
            break;
        default:
            DBG_WRN(7363, "Unknow dev id:%d\n", pstDevRes->u32DevId);
            break;
    }

    return s32RgnSrcId;
}

static inline MI_S32 _MI_VENC_IMPL_GetGopEncMode(MI_VENC_IMPL_ChnRes_t *pstChnRes)
{
    MI_S32 s32GopEncMode = -1;

    switch (pstChnRes->stChnAttr.stVeAttr.eType)
    {
        case E_MI_VENC_MODTYPE_H264E:
            s32GopEncMode = E_MI_GOP_ENC_MD_VENC_H264;
            break;
        case E_MI_VENC_MODTYPE_H265E:
            s32GopEncMode = E_MI_GOP_ENC_MD_VENC_H265_MODE1;
            break;
        case E_MI_VENC_MODTYPE_JPEGE:
            s32GopEncMode = pstChnRes->eInputFormat == E_MI_SYS_PIXEL_FRAME_YUV422_YUYV ? E_MI_GOP_ENC_MD_JPE_422
                                                                                      : E_MI_GOP_ENC_MD_JPE_420;
            break;
        default:
            break;
    }

    return s32GopEncMode;
}

static inline MI_S32 _MI_VENC_IMPL_RgnNotifyFrameDone(MI_VENC_IMPL_ChnRes_t *pstChnRes, mi_sys_ChnInputTaskInfo_t *pstInputTask)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_RGN_ChnPort_t stRgnChnPort;
    mi_rgn_PathContext_t stRgnPathCtx = {0};

    stRgnChnPort.eModId = E_MI_MODULE_ID_VENC;
    stRgnChnPort.s32DevId = pstChnRes->pstDevRes->u32DevId;
    stRgnChnPort.s32ChnId = pstChnRes->u32ChnId;
    stRgnChnPort.s32PortId = 0;
    stRgnPathCtx.pTask = pstInputTask;
    if (mi_rgn_NotifyFrameDone(&stRgnChnPort, &stRgnPathCtx) != MI_SUCCESS)
    {
        DBG_ERR(7411, " mi_rgn_NotifyFenceDone failed.\n");
    }

    return s32Ret;
}

static inline MI_S32 _MI_VENC_IMPL_SetDynamicAttr(MI_VENC_IMPL_ChnRes_t *pstChnRes)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_U32 i;
    MI_U32 u32ChnId = pstChnRes->u32ChnId;
    MI_VENC_IMPL_DevRes_t *pstDevRes = pstChnRes->pstDevRes;

    s32Ret = _MI_VENC_IMPL_InsertUserData(pstChnRes);
    if (s32Ret != MI_SUCCESS)
    {
        DBG_ERR(7429, "dev%u chn%u InsertUserData err:0x%x\n", pstDevRes->u32DevId, u32ChnId, s32Ret);
    }

    s32Ret = MI_VENC_IMPL_InsertAntiTamperData(pstChnRes);
    if (s32Ret != MI_SUCCESS)
    {
        DBG_ERR(7435, "dev%u chn%u InsertAntiTamperData err:0x%x\n", pstDevRes->u32DevId, u32ChnId, s32Ret);
    }

    if (pstChnRes->bSetConfig)
    {
        if (!CAM_OS_LIST_EMPTY(&pstChnRes->list_head_task_info))
        {
            return MI_ERR_VENC_BUSY;
        }
        s32Ret = _MI_VENC_IMPL_SetChnConfig(pstChnRes);
        if (s32Ret != MI_SUCCESS)
        {
            DBG_ERR(7450, "dev%u chn%u SetChnConfig err:0x%x\n", pstDevRes->u32DevId, u32ChnId, s32Ret);
        }
        pstChnRes->bSetConfig = FALSE;
    }

    if (pstChnRes->bSetRoi)
    {
        for (i = 0; i < MAX_ROI_AREA; i++)
        {
            s32Ret = _MI_VENC_IMPL_SetRoiCfg(pstChnRes, i);
            if (s32Ret != MI_SUCCESS)
            {
                DBG_ERR(7463, "dev%u chn%u SetRoiCfg err:0x%x\n", pstDevRes->u32DevId, u32ChnId, s32Ret);
                break;
            }
        }
        pstChnRes->bSetRoi = FALSE;
    }

    if (pstChnRes->bRequestEnableIdr)
    {
        s32Ret = _MI_VENC_IMPL_EnableIdr(pstChnRes);
        if (s32Ret != MI_SUCCESS)
        {
            DBG_ERR(7475, "dev%u chn%u EnableIdr err:0x%x\n", pstDevRes->u32DevId, u32ChnId, s32Ret);
        }
        pstChnRes->bRequestEnableIdr = FALSE;
    }

    if (pstChnRes->bSetRcAttr)
    {
        s32Ret = _MI_VENC_IMPL_ConfigRcAttr(pstChnRes, &pstChnRes->stChnAttr);
        if (s32Ret != MI_SUCCESS)
        {
            DBG_ERR(7486, "dev%u chn%u ConfigRcAttr err:0x%x\n", pstDevRes->u32DevId, u32ChnId, s32Ret);
        }
        pstChnRes->bSetRcAttr = FALSE;
    }

    if (pstChnRes->bSetRcParam)
    {
        s32Ret = _MI_VENC_IMPL_SetRcParam(pstChnRes, &pstChnRes->stRcParam);
        if (s32Ret != MI_SUCCESS)
        {
            DBG_ERR(7497, "dev%u chn%u SetRcParam err:0x%x\n", pstDevRes->u32DevId, u32ChnId, s32Ret);
        }
        pstChnRes->bSetRcParam = FALSE;
    }

    if (pstChnRes->bSetJpegParam)
    {
        s32Ret = _MI_VENC_IMPL_SetJpegParam(pstChnRes, &pstChnRes->stJpegParam);
        if (s32Ret != MI_SUCCESS)
        {
            DBG_ERR(7508, "dev%u chn%u SetJpegParam err:0x%x\n", pstDevRes->u32DevId, u32ChnId, s32Ret);
        }
        pstChnRes->bSetJpegParam = FALSE;
    }

    if (pstChnRes->bSetCusMap)
    {
        s32Ret = _MI_VENC_IMPL_SetCustomMap(pstChnRes);
        if (s32Ret != MI_SUCCESS)
        {
            DBG_ERR(7519, "dev%u chn%u SetCustomMap err:0x%x\n", pstDevRes->u32DevId, u32ChnId, s32Ret);
        }
        if (pstChnRes->stDbgFsChnInfo.s32DumpCustMap)
        {
            _MI_VENC_IMPL_DumpCustMap(pstChnRes);
            pstChnRes->stDbgFsChnInfo.s32DumpCustMap--;
        }
        pstChnRes->bSetCusMap = FALSE;
        CamOsConditionWakeUpAll(&pstChnRes->CustMapWaitqueue);
    }

    return s32Ret;
}

static MI_S32 _MI_VENC_IMPL_ConfigFrcPort(MI_VENC_IMPL_ChnRes_t *pstChnRes, MI_U32 u32UserFrcNum, MI_U32 u32UserFrcDen)
{
    MI_S32 s32Ret;
    MI_SYS_ChnPort_t stUserPort;
    MI_SYS_ChnPortFrcAttr_t stFrcAttr;

    stUserPort.eModId = E_MI_MODULE_ID_VENC;
    stUserPort.u32DevId = pstChnRes->pstDevRes->u32DevId;
    stUserPort.u32ChnId = pstChnRes->u32ChnId;
    stUserPort.u32PortId = 1;
    stFrcAttr.eType = E_MI_SYS_FRC_TYPE_PIPELINE;
    stFrcAttr.eStrategy = E_MI_SYS_FRC_STRATEGY_BY_PERIOD;
    stFrcAttr.u32SrcFrameRate = ((u32UserFrcNum - 1) & 0xFFFF) | (u32UserFrcDen << 16);
    stFrcAttr.u32DstFrameRate = (u32UserFrcNum & 0xFFFF) | (u32UserFrcDen << 16);
    s32Ret = mi_sys_SetChnOutputPortUserFrc(&stUserPort, &stFrcAttr);
    if (s32Ret != MI_SUCCESS)
    {
        DBG_ERR(7554, "dev%u chn%u SetUserFrc err:0x%x\n", pstChnRes->pstDevRes->u32DevId, pstChnRes->u32ChnId, s32Ret);
        return E_MI_ERR_FAILED;
    }

    s32Ret = mi_sys_SetChnOutputPortDepth(&stUserPort, 2, 4);
    if (s32Ret != MI_SUCCESS)
    {
        DBG_ERR(7561, "dev%u chn%u SetPortDepth err:0x%x\n", pstChnRes->pstDevRes->u32DevId, pstChnRes->u32ChnId, s32Ret);
        return E_MI_ERR_FAILED;
    }

    return MI_SUCCESS;
}

static inline MI_S32 _MI_VENC_IMPL_UpdateUserAttr(MI_VENC_ChnAttr_t *pstChnAttr, MI_VENC_UserRcChnAttr_t *pstUserAttr)
{
    switch (pstChnAttr->stVeAttr.eType)
    {
        case E_MI_VENC_MODTYPE_H264E:
            pstUserAttr->u32Gop = pstChnAttr->stRcAttr.stAttrH264Ubr.u32Gop;
            pstUserAttr->u32PicWidth = pstChnAttr->stVeAttr.stAttrH264e.u32PicWidth;
            pstUserAttr->u32PicHeight = pstChnAttr->stVeAttr.stAttrH264e.u32PicHeight;
            pstUserAttr->u32SrcFrmRateNum = pstChnAttr->stRcAttr.stAttrH264Ubr.u32SrcFrmRateNum;
            pstUserAttr->u32SrcFrmRateDen = pstChnAttr->stRcAttr.stAttrH264Ubr.u32SrcFrmRateDen;
            pstUserAttr->u32Bitrate = pstChnAttr->stRcAttr.stAttrH264Ubr.u32MaxBitRate;
            pstUserAttr->u32MaxQp = pstChnAttr->stRcAttr.stAttrH264Ubr.u32MaxQp;
            pstUserAttr->u32MinQp = pstChnAttr->stRcAttr.stAttrH264Ubr.u32MinQp;
            break;
        case E_MI_VENC_MODTYPE_H265E:
            pstUserAttr->u32Gop = pstChnAttr->stRcAttr.stAttrH265Ubr.u32Gop;
            pstUserAttr->u32PicWidth = pstChnAttr->stVeAttr.stAttrH265e.u32PicWidth;
            pstUserAttr->u32PicHeight = pstChnAttr->stVeAttr.stAttrH265e.u32PicHeight;
            pstUserAttr->u32SrcFrmRateNum = pstChnAttr->stRcAttr.stAttrH265Ubr.u32SrcFrmRateNum;
            pstUserAttr->u32SrcFrmRateDen = pstChnAttr->stRcAttr.stAttrH265Ubr.u32SrcFrmRateDen;
            pstUserAttr->u32Bitrate = pstChnAttr->stRcAttr.stAttrH265Ubr.u32MaxBitRate;
            pstUserAttr->u32MaxQp = pstChnAttr->stRcAttr.stAttrH265Ubr.u32MaxQp;
            pstUserAttr->u32MinQp = pstChnAttr->stRcAttr.stAttrH265Ubr.u32MinQp;
            break;
        default:
            return MI_ERR_VENC_ILLEGAL_PARAM;
    }

    return MI_SUCCESS;
}

static MI_S32 _MI_VENC_IMPL_ExecUserRcFunc(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn, MI_VENC_IMPL_ChnRes_t *pstChnRes)
{
    MI_S32 s32Ret = MI_SUCCESS;

    if (!(pstChnRes->u32UbrFlag & 4))
    {
        return s32Ret;
    }

    switch (pstChnRes->u32UbrFlag & 3)
    {
        case 1:
            s32Ret = g_stVencUrCb.rc_deinit(VeDev, VeChn);
            memset(&pstChnRes->stUserChnAttr, 0, sizeof(pstChnRes->stUserChnAttr));
            break;
        case 2:
            s32Ret = g_stVencUrCb.rc_init(VeDev, VeChn, &pstChnRes->stUserChnAttr);
            break;
        case 3:
            s32Ret = g_stVencUrCb.rc_attr_change(VeDev, VeChn, &pstChnRes->stUserChnAttr);
            break;
        default:
            break;
    }
    pstChnRes->u32UbrFlag &= 3;

    return s32Ret;
}

static MI_VENC_Irqreturn_t _MI_VENC_IMPL_IsrJpeg0(INT_IRQ irq, void *data)
{
    return _MI_VENC_IMPL_IpIsr(irq, data, E_MI_VENC_DEV_ID_JPEG);
}

MI_S32 MI_VENC_IMPL_HandleIsr(MI_VENC_IMPL_DevRes_t *pstDevRes, mi_venc_Dev_e eDevType, MHAL_VENC_EncStatus_t *pEngStatus)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MHAL_VENC_AddOutBuf_t addOutBuf;
    MI_S32 s32FoundChnId;
    MI_VENC_IMPL_ChnRes_t *pstChnRes;
    MI_VENC_IMPL_TaskInfo_t *pstTaskInfo;
    MI_U32 u32TempBufSize;
    MI_U64 u64CurrentPtsUs = 0;

    s32FoundChnId = _MI_VENC_IMPL_FindChnByInstHandle(pstDevRes->u32DevId, pEngStatus->phInst);
    if (s32FoundChnId < 0)
    {
        s32FoundChnId = _MI_VENC_IMPL_FindChnIdByInOutAddr(pstDevRes, pEngStatus->phyCurrInBuf, pEngStatus->phyCurrOutBuf);
        MI_VENC_BUG_ON(7674, s32FoundChnId < 0);
    }

    pstChnRes = _MI_VENC_IMPL_GetChnResHandle(pstDevRes->u32DevId, s32FoundChnId);
    if (!pstChnRes || !pstChnRes->bCreate)
    {
        DBG_ERR(7679, "dev%u chn%u is not created.\n", pstDevRes->u32DevId, s32FoundChnId);
        return MI_ERR_VENC_UNEXIST;
    }
    pstTaskInfo = _MI_VENC_IMPL_FindTaskInfoByInOutAddr(pstChnRes, pEngStatus->phyCurrInBuf, pEngStatus->phyCurrOutBuf);
    u32TempBufSize = pstTaskInfo->stNextFreeSpace.u32Length;
    CamOsTimerModify(&pstTaskInfo->monitor_timer, 60);

    if (pEngStatus->eEncSts == E_MHAL_VENC_BUF_RDY_UNDER_RUN || pEngStatus->eEncSts == E_MHAL_VENC_SLICE_DONE)
    {
        if (pstChnRes->stDbgFsChnInfo.s32DumpOut > 0 && pstTaskInfo->eBufState != E_MI_VENC_BUFSTATE_BUF_OVERRIDE)
        {
            MI_VENC_IMPL_BufFullRecord_t *pstRecord;

            pstRecord = CamOsMemAlloc(sizeof(MI_VENC_IMPL_BufFullRecord_t));
            pstRecord->VA_In_Kernel = pstTaskInfo->stNextFreeSpace.VA_In_Kernel;
            pstRecord->u32Length = pstTaskInfo->stNextFreeSpace.u32Length;
            CAM_OS_LIST_ADD_TAIL(&pstRecord->list_entry_record_buf_full, &pstChnRes->list_head_record_buf_full);
        }

        if (pEngStatus->eEncSts == E_MHAL_VENC_BUF_RDY_UNDER_RUN)
        {
            if (pstTaskInfo->stNextFreeSpace.u32Length > pEngStatus->u32CurrOutBufSize)
            {
                if (pEngStatus->u32CurrOutBufSize == 0)
                {
                    DBG_ERR(7711, "dev%u chn%u stNextFreeSpace.u32Length:0x%x > engStatus.u32CurrOutBufSize:0x%x\n",
                            pstChnRes->pstDevRes->u32DevId, pstChnRes->u32ChnId, pstTaskInfo->stNextFreeSpace.u32Length,
                            pEngStatus->u32CurrOutBufSize);
                    MI_VENC_BUG_ON(7715, 1);
                }
                pstChnRes->u32FakeBufFullIsrCnt++;
                pstDevRes->u32FakeBufFullIsrCnt++;
                pstTaskInfo->stNextFreeSpace.u32Length = pEngStatus->u32CurrOutBufSize;
            }
            else if (pstTaskInfo->stNextFreeSpace.u32Length < pEngStatus->u32CurrOutBufSize)
            {
                DBG_ERR(7727, "dev%u chn%u stNextFreeSpace.u32Length:0x%x < engStatus.u32CurrOutBufSize:0x%x\n",
                        pstChnRes->pstDevRes->u32DevId, pstChnRes->u32ChnId, pstTaskInfo->stNextFreeSpace.u32Length,
                        pEngStatus->u32CurrOutBufSize);
                MI_VENC_BUG_ON(7731, 1);
            }
            else
            {
                pstChnRes->u32BufFullIsrCnt++;
            }
        }
        else
        {
            if (pstTaskInfo->stNextFreeSpace.u32Length < pEngStatus->u32CurrOutBufSize)
            {
                DBG_ERR(7744, "dev%u chn%u stNextFreeSpace.u32Length:0x%x < engStatus.u32CurrOutBufSize:0x%x\n",
                        pstChnRes->pstDevRes->u32DevId, pstChnRes->u32ChnId, pstTaskInfo->stNextFreeSpace.u32Length,
                        pEngStatus->u32CurrOutBufSize);
                MI_VENC_BUG_ON(7748, 1);
            }
            pstChnRes->u32SliceDoneIsrCnt++;
            if (pEngStatus->u32CurrOutBufSize == 0)
            {
                goto add_out_buf;
            }
            pstTaskInfo->stNextFreeSpace.u32Length = pEngStatus->u32CurrOutBufSize;
        }

        pstTaskInfo->u32HasEncodeSize += pstTaskInfo->stNextFreeSpace.u32Length;
        if (pstTaskInfo->eBufState != E_MI_VENC_BUFSTATE_BUF_OVERRIDE)
        {
            pstTaskInfo->stNextFreeSpace.bEndOfStream = 0;
            if (pEngStatus->eEncSts == E_MHAL_VENC_BUF_RDY_UNDER_RUN)
            {
                pstTaskInfo->eBufState = E_MI_VENC_BUFSTATE_BUF_FULL;
            }
            pstTaskInfo->stNextFreeSpace.u8PicQP = pEngStatus->u8PicQp;
            MI_VENC_BUG_ON(7779, pstTaskInfo->stNextFreeSpace.u32Length == 0);
            mi_sys_GetCurPts(&u64CurrentPtsUs);
            pstTaskInfo->stNextFreeSpace.u64Pts =
                pstTaskInfo->stNextFreeSpace.u64Pts == MI_SYS_INVALID_PTS ? u64CurrentPtsUs : pstTaskInfo->stNextFreeSpace.u64Pts;

            if (pstTaskInfo->bOutputEs)
            {
                s32Ret = mi_sys_RingPool_AppendTailContentTailRecord(pstTaskInfo->handle, pstChnRes->u32ChnId, TRUE, FALSE,
                                                                     &pstTaskInfo->stNextFreeSpace);
                if (s32Ret != MI_SUCCESS)
                {
                    DBG_ERR(7791, "dev%u chn%u eDevType[%u] AppendTailRecord err:0x%x\n", pstChnRes->pstDevRes->u32DevId,
                            pstChnRes->u32ChnId, eDevType, s32Ret);
                    MI_VENC_BUG_ON(7793, 1);
                }
            }

            if (pEngStatus->eEncSts == E_MHAL_VENC_SLICE_DONE)
            {
                _MI_VENC_IMPL_SetPollState(pstChnRes);
            }

            s32Ret = mi_sys_RingPool_EnsureTailSpaceInISR(pstTaskInfo->handle, &pstTaskInfo->stNextFreeSpace,
                                                          &pstTaskInfo->stNextFreeSpace, TRUE);
            if (s32Ret != MI_SUCCESS)
            {
                pstTaskInfo->eBufState = E_MI_VENC_BUFSTATE_BUF_OVERRIDE;
            }
            _MI_VENC_IMPL_ShowOutInfo(pstChnRes);
        }

        if (pstTaskInfo->eBufState == E_MI_VENC_BUFSTATE_BUF_OVERRIDE)
        {
            pstTaskInfo->stNextFreeSpace.u32Length = u32TempBufSize;
        }

    add_out_buf:
        memset(&addOutBuf, 0, sizeof(addOutBuf));
        addOutBuf.phyOutBuff = pstTaskInfo->stNextFreeSpace.PA;
        addOutBuf.u32OutBuffSize = pstTaskInfo->stNextFreeSpace.u32Length;
        _MI_VENC_IMPL_MhalVencEncodeAddOutBuff(pstDevRes, eDevType, &addOutBuf);
    }
    else
    {
        DBG_ERR(7834, "eDevType[%u] status[%u]!\n", eDevType, pEngStatus->eEncSts);
    }

    return s32Ret;
}

static inline MI_VENC_Irqreturn_t _MI_VENC_IMPL_IpIsr(INT_IRQ irq, void *data, MI_U32 u32DevId)
{
    MI_S32 s32Ret;
    mi_venc_Dev_e eDevType = E_MI_VENC_DEV_JPEG;
    MHAL_VENC_EncStatus_t engStatus;
    MI_VENC_IMPL_DevRes_t *pstDevRes;
    MI_VENC_IMPL_ChnRes_t *pstChnRes;

    pstDevRes = _MI_VENC_IMPL_GetDevResHandle(u32DevId);
    if (pstDevRes == NULL)
    {
        DBG_ERR(7854, "dev%u is not created.\n", u32DevId);
        MI_VENC_BUG_ON(7855, 1);
    }
    if (pstDevRes->aeMiDevType[eDevType] >= E_MI_VENC_DEV_MAX)
    {
        DBG_ERR(7860, "Invalid eMiDevType %d\n", pstDevRes->aeMiDevType[eDevType]);
        return IRQ_HANDLED;
    }

    pstDevRes->u32IsrCnt++;
    if (pstDevRes->bWaitCmdqReset == TRUE)
    {
        pstDevRes->u32DuringJpeResetIsrCnt++;
        return IRQ_HANDLED;
    }

    s32Ret = _MI_VENC_IMPL_MhalVencGetEngStatus(pstDevRes, eDevType, &engStatus);
    if (s32Ret == MI_ERR_VENC_UNDEFINED)
    {
        goto EXIT;
    }

    switch (engStatus.eEncSts)
    {
        case E_MHAL_VENC_FRM_DONE:
            pstDevRes->u32FrmDoneIsrCnt++;
            break;
        case E_MHAL_VENC_BUF_RDY_UNDER_RUN:
            MI_VENC_IMPL_HandleIsr(pstDevRes, eDevType, &engStatus);
            pstDevRes->u32BufFullIsrCnt++;
            break;
        case E_MHAL_VENC_SLICE_DONE:
            MI_VENC_IMPL_HandleIsr(pstDevRes, eDevType, &engStatus);
            pstDevRes->u32SliceDoneIsrCnt++;
            break;
        case E_MHAL_VENC_RING_FULL:
            pstDevRes->u32RingFullIsrCnt++;
            break;
        case E_MHAL_VENC_RE_ENCODE:
        {
            MI_S32 s32FoundChnId;

            s32FoundChnId = _MI_VENC_IMPL_FindChnByInstHandle(u32DevId, engStatus.phInst);
            if (s32FoundChnId < 0)
            {
                s32FoundChnId = _MI_VENC_IMPL_FindChnIdByInOutAddr(pstDevRes, engStatus.phyCurrInBuf, engStatus.phyCurrOutBuf);
            }
            pstChnRes = _MI_VENC_IMPL_GetChnResHandle(pstDevRes->u32DevId, s32FoundChnId);
            if (!pstChnRes || !pstChnRes->bCreate)
            {
                DBG_ERR(7916, "dev%u chn%u is not created.\n", pstDevRes->u32DevId, s32FoundChnId);
                MI_VENC_BUG_ON(7917, 1);
            }
            DBG_ERR(7945, "dev%u chn%u reencode in jpeg mode\n", pstChnRes->pstDevRes->u32DevId, pstChnRes->u32ChnId);
            MI_VENC_BUG_ON(7946, 1);
            break;
        }
        case E_MHAL_VENC_HW_TIMEOUT:
            CamOsGetMonotonicTime(&pstDevRes->stResetTimeStart);
            pstDevRes->bProcessTimeout = TRUE;
            pstDevRes->u32HwTimeoutIsrCnt++;
            break;
        default:
            pstDevRes->u32OtherIsrCnt++;
            break;
    }

EXIT:
    mi_sys_NotifyWakeupISREventByForce(pstDevRes->hMiDev, 0);
    mi_sys_GetCurPts(&pstDevRes->last_wakeup_event_US);

    return IRQ_HANDLED;
}

static inline void _MI_VENC_IMPL_ResetCb(int irq, void *data, MI_U32 u32DevId)
{
    MI_S32 s32FoundChnId;
    MI_VENC_IMPL_DevRes_t *pstDevRes;
    MI_VENC_IMPL_ChnRes_t *pstChnRes;
    MHAL_VENC_Reset_Status_t *pstStatus = (MHAL_VENC_Reset_Status_t *)data;
    MI_S32 s32DevTaskCnt;

    pstDevRes = _MI_VENC_IMPL_GetDevResHandle(u32DevId);
    if (pstDevRes == NULL)
    {
        DBG_ERR(7996, "dev%u is not created.\n", u32DevId);
        MI_VENC_BUG_ON(7997, 1);
    }

    DBG_WRN(8000, "eResetSts:%u\n", pstStatus->eResetSts);
    switch (pstStatus->eResetSts)
    {
        case E_MHAL_VENC_TASK_NORMAL:
            pstDevRes->bWaitSmallReset = FALSE;
            DBG_WRN(8005, "dev%u reset done\n", pstDevRes->u32DevId);
            break;
        case E_MHAL_VENC_TASK_TIMEOUT:
            pstDevRes->bWaitSmallReset = TRUE;
            pstDevRes->u32SmallResetCount++;
            CamOsGetMonotonicTime(&pstDevRes->stResetTimeStart);
            DBG_WRN(8013, "dev%u need wait reset\n", pstDevRes->u32DevId);
            break;
        case E_MHAL_VENC_TASK_RESET:
            s32FoundChnId = _MI_VENC_IMPL_FindChnByInstHandle(u32DevId, pstStatus->phInst);
            if (s32FoundChnId < 0)
            {
                DBG_ERR(8021, "dev%u found chn id(%d) error by hInst:0x%px\n", pstDevRes->u32DevId, s32FoundChnId,
                        pstStatus->phInst);
                MI_VENC_BUG_ON(8023, 1);
            }
            pstChnRes = _MI_VENC_IMPL_GetChnResHandle(pstDevRes->u32DevId, s32FoundChnId);
            if (!pstChnRes || !pstChnRes->bCreate)
            {
                DBG_ERR(8029, "dev%u chn%u is not created.\n", pstDevRes->u32DevId, s32FoundChnId);
                return;
            }
            pstChnRes->bTaskTimeout = TRUE;
            pstDevRes->bWaitSmallReset = TRUE;
            pstDevRes->u32SmallResetCount++;
            CamOsGetMonotonicTime(&pstDevRes->stResetTimeStart);
            if (g_eCurrChipIdx > E_MI_SYS_CHIP_IDX_M6P)
            {
                pstDevRes->bSmallResetForSubStream = TRUE;
            }
            DBG_WRN(8040, "dev%u chn%u need to reset\n", pstDevRes->u32DevId, s32FoundChnId);
            break;
        case E_MHAL_VENC_DEV_HANG:
            CamOsRtMutexLock(&pstDevRes->stRtMutexLock);
            s32DevTaskCnt = CamOsAtomicRead(&pstDevRes->stAtomTaskCnt);
            if (s32DevTaskCnt == 0)
            {
                pstStatus->eResetSts = E_MHAL_VENC_DEV_PRE_RESET_SUCCEED;
                pstDevRes->bDevHangNoHandshakeWithVdec = TRUE;
                DBG_WRN(8050, "dev%u don't need do handshake for reset\n", pstDevRes->u32DevId);
            }
            else
            {
                pstDevRes->bDevHangHandshakeWithVdec = TRUE;
                pstDevRes->bWaitBigReset = TRUE;
                pstDevRes->u32BigResetCount++;
                CamOsGetMonotonicTime(&pstDevRes->stResetTimeStart);
                DBG_WRN(8059, "dev%u need enter reset flow\n", pstDevRes->u32DevId);
            }
            CamOsRtMutexUnlock(&pstDevRes->stRtMutexLock);
            break;
        case E_MHAL_VENC_DEV_PRE_RESET_SUCCEED:
            CamOsRtMutexLock(&pstDevRes->stRtMutexLock);
            pstDevRes->bWaitVCodecPreReset = FALSE;
            if (pstDevRes->bDevHangNoHandshakeWithVdec)
            {
                _MI_VENC_IMPL_StreamOffAllChannel(pstDevRes);
                DBG_WRN(8075, "dev%u stream off channel done\n", pstDevRes->u32DevId);
            }
            CamOsRtMutexUnlock(&pstDevRes->stRtMutexLock);
            break;
        case E_MHAL_VENC_DEV_RESET_SUCCEED:
            CamOsRtMutexLock(&pstDevRes->stRtMutexLock);
            _MI_VENC_IMPL_StreamOnAllChannel(pstDevRes);
            DBG_WRN(8087, "dev%u stream on channel done\n", pstDevRes->u32DevId);
            if (!pstDevRes->bDevHangNoHandshakeWithVdec)
            {
                pstDevRes->bWaitBigReset = FALSE;
            }
            else
            {
                pstDevRes->bDevHangNoHandshakeWithVdec = FALSE;
            }
            CamOsRtMutexUnlock(&pstDevRes->stRtMutexLock);
            break;
        default:
            DBG_ERR(8099, "error reset status:%d\n", pstStatus->eResetSts);
            MI_VENC_BUG_ON(8100, 1);
            break;
    }

    mi_sys_NotifyWakeupISREvent(pstDevRes->hMiDev, 0);
}

static void _MI_VENC_IMPL_ResetCbH26x0(int irq, void *data)
{
    _MI_VENC_IMPL_ResetCb(irq, data, E_MI_VENC_DEV_ID_H26X);
}

MI_S32 MI_VENC_IMPL_VencCodecIsrHandle(MI_VENC_IMPL_DevRes_t *pstDevRes, mi_venc_Dev_e eDevType, MHAL_VENC_Status_t *pEngStatus)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MHAL_VENC_AddOutBuf_t addOutBuf;
    MI_S32 s32FoundChnId;
    MI_VENC_IMPL_ChnRes_t *pstChnRes;
    MI_VENC_IMPL_TaskInfo_t *pstTaskInfo;
    MI_U32 u32TempBufSize;
    MI_U64 u64CurrentPtsUs = 0;

    s32FoundChnId = _MI_VENC_IMPL_FindChnByInstHandle(pstDevRes->u32DevId, pEngStatus->phInst);
    if (s32FoundChnId < 0)
    {
        s32FoundChnId = _MI_VENC_IMPL_FindChnIdByInOutAddr(pstDevRes, pEngStatus->phyCurrInBuf, pEngStatus->phyCurrOutBuf);
        MI_VENC_BUG_ON(8141, s32FoundChnId < 0);
    }

    pstChnRes = _MI_VENC_IMPL_GetChnResHandle(pstDevRes->u32DevId, s32FoundChnId);
    if (!pstChnRes || !pstChnRes->bCreate)
    {
        DBG_ERR(8146, "dev%u chn%u is not created.\n", pstDevRes->u32DevId, s32FoundChnId);
        return MI_ERR_VENC_UNEXIST;
    }
    pstTaskInfo = _MI_VENC_IMPL_FindTaskInfoByInOutAddr(pstChnRes, pEngStatus->phyCurrInBuf, pEngStatus->phyCurrOutBuf);
    u32TempBufSize = pstTaskInfo->stNextFreeSpace.u32Length;
    CamOsTimerModify(&pstTaskInfo->monitor_timer, 60);

    if (pEngStatus->eIrqSts == E_MHAL_VENC_BUF_RDY_UNDER_RUN || pEngStatus->eIrqSts == E_MHAL_VENC_SLICE_DONE)
    {
        if (pstChnRes->stDbgFsChnInfo.s32DumpOut > 0 && pstTaskInfo->eBufState != E_MI_VENC_BUFSTATE_BUF_OVERRIDE)
        {
            MI_VENC_IMPL_BufFullRecord_t *pstRecord;

            pstRecord = CamOsMemAlloc(sizeof(MI_VENC_IMPL_BufFullRecord_t));
            pstRecord->VA_In_Kernel = pstTaskInfo->stNextFreeSpace.VA_In_Kernel;
            pstRecord->u32Length = pstTaskInfo->stNextFreeSpace.u32Length;
            CAM_OS_LIST_ADD_TAIL(&pstRecord->list_entry_record_buf_full, &pstChnRes->list_head_record_buf_full);
        }

        if (pEngStatus->eIrqSts == E_MHAL_VENC_BUF_RDY_UNDER_RUN)
        {
            if (pstTaskInfo->stNextFreeSpace.u32Length > pEngStatus->u32CurrOutBufSize)
            {
                if (pEngStatus->u32CurrOutBufSize == 0)
                {
                    DBG_ERR(8178, "dev%u chn%u stNextFreeSpace.u32Length:0x%x > engStatus.u32CurrOutBufSize:0x%x\n",
                            pstChnRes->pstDevRes->u32DevId, pstChnRes->u32ChnId, pstTaskInfo->stNextFreeSpace.u32Length,
                            pEngStatus->u32CurrOutBufSize);
                    MI_VENC_BUG_ON(8182, 1);
                }
                pstChnRes->u32FakeBufFullIsrCnt++;
                pstDevRes->u32FakeBufFullIsrCnt++;
                pstTaskInfo->stNextFreeSpace.u32Length = pEngStatus->u32CurrOutBufSize;
            }
            else if (pstTaskInfo->stNextFreeSpace.u32Length < pEngStatus->u32CurrOutBufSize)
            {
                DBG_ERR(8194, "dev%u chn%u stNextFreeSpace.u32Length:0x%x < engStatus.u32CurrOutBufSize:0x%x\n",
                        pstChnRes->pstDevRes->u32DevId, pstChnRes->u32ChnId, pstTaskInfo->stNextFreeSpace.u32Length,
                        pEngStatus->u32CurrOutBufSize);
                MI_VENC_BUG_ON(8198, 1);
            }
            else
            {
                pstChnRes->u32BufFullIsrCnt++;
            }
        }
        else
        {
            if (pstTaskInfo->stNextFreeSpace.u32Length < pEngStatus->u32CurrOutBufSize)
            {
                DBG_ERR(8211, "dev%u chn%u stNextFreeSpace.u32Length:0x%x < engStatus.u32CurrOutBufSize:0x%x\n",
                        pstChnRes->pstDevRes->u32DevId, pstChnRes->u32ChnId, pstTaskInfo->stNextFreeSpace.u32Length,
                        pEngStatus->u32CurrOutBufSize);
                MI_VENC_BUG_ON(8215, 1);
            }
            pstChnRes->u32SliceDoneIsrCnt++;
            if (pEngStatus->u32CurrOutBufSize == 0)
            {
                goto add_out_buf;
            }
            pstTaskInfo->stNextFreeSpace.u32Length = pEngStatus->u32CurrOutBufSize;
        }

        pstTaskInfo->u32HasEncodeSize += pstTaskInfo->stNextFreeSpace.u32Length;
        if (pstTaskInfo->eBufState != E_MI_VENC_BUFSTATE_BUF_OVERRIDE)
        {
            pstTaskInfo->stNextFreeSpace.bEndOfStream = 0;
            if (pEngStatus->eIrqSts == E_MHAL_VENC_BUF_RDY_UNDER_RUN)
            {
                pstTaskInfo->eBufState = E_MI_VENC_BUFSTATE_BUF_FULL;
            }
            mi_sys_GetCurPts(&u64CurrentPtsUs);
            pstTaskInfo->stNextFreeSpace.u64Pts =
                pstTaskInfo->stNextFreeSpace.u64Pts == MI_SYS_INVALID_PTS ? u64CurrentPtsUs : pstTaskInfo->stNextFreeSpace.u64Pts;
            MI_VENC_BUG_ON(8251, pstTaskInfo->stNextFreeSpace.u32Length == 0);

            s32Ret = mi_sys_RingPool_AppendTailContentTailRecord(pstChnRes->hRingPoolHandle, pstChnRes->u32ChnId, TRUE, FALSE,
                                                                 &pstTaskInfo->stNextFreeSpace);
            if (s32Ret != MI_SUCCESS)
            {
                DBG_ERR(8257, "dev%u chn%u eDevType[%u] AppendTailRecord err:0x%x\n", pstChnRes->pstDevRes->u32DevId,
                        pstChnRes->u32ChnId, eDevType, s32Ret);
                MI_VENC_BUG_ON(8259, 1);
            }

            if (pEngStatus->eIrqSts == E_MHAL_VENC_SLICE_DONE)
            {
                _MI_VENC_IMPL_SetPollState(pstChnRes);
            }

            s32Ret = mi_sys_RingPool_EnsureTailSpaceInISR(pstChnRes->hRingPoolHandle, &pstTaskInfo->stNextFreeSpace,
                                                          &pstTaskInfo->stNextFreeSpace, TRUE);
            if (s32Ret != MI_SUCCESS)
            {
                pstTaskInfo->eBufState = E_MI_VENC_BUFSTATE_BUF_OVERRIDE;
            }
            _MI_VENC_IMPL_ShowOutInfo(pstChnRes);
        }

        if (pstTaskInfo->eBufState == E_MI_VENC_BUFSTATE_BUF_OVERRIDE)
        {
            pstTaskInfo->stNextFreeSpace.u32Length = u32TempBufSize;
        }

    add_out_buf:
        memset(&addOutBuf, 0, sizeof(addOutBuf));
        addOutBuf.phyOutBuff = pstTaskInfo->stNextFreeSpace.PA;
        addOutBuf.u32OutBuffSize = pstTaskInfo->stNextFreeSpace.u32Length;
        _MI_VENC_IMPL_MhalVencEncodeAddOutBuff(pstDevRes, eDevType, &addOutBuf);
    }
    else
    {
        DBG_ERR(8300, "dev%u eDevType[%u] status[%u]!\n", pstDevRes->u32DevId, eDevType, pEngStatus->eIrqSts);
    }

    return s32Ret;
}

static void _MI_VENC_IMPL_IsrCbH26x0(int irq, void *data)
{
    _MI_VENC_IMPL_VCodecIsr(irq, data, E_MI_VENC_DEV_ID_H26X);
}

void _MI_VENC_IMPL_SetDevStreamIdx(MI_VENC_IMPL_ChnRes_t *pstChnRes)
{
    MI_VENC_IMPL_DevRes_t *pstDevRes = pstChnRes->pstDevRes;

    if (pstChnRes->pstPrevChnRes == NULL && pstChnRes->pstNextChnRes != NULL)
    {
        if (!pstChnRes->pstNextChnRes->bStart)
        {
            return;
        }
        if ((pstDevRes->eSubStreamIdx == E_MI_VENC_SUB_STREAM_HEAD || pstDevRes->eSubStreamIdx == E_MI_VENC_SUB_STREAM_MIDDLE)
            && pstChnRes->pstNextChnRes->eBindType == E_MI_SYS_BIND_TYPE_HW_RING)
        {
            pstChnRes->u32StreamIdxErrorCnt++;
        }
        pstDevRes->eSubStreamIdx = E_MI_VENC_SUB_STREAM_HEAD;
    }
    else if (pstChnRes->pstPrevChnRes != NULL && pstChnRes->pstNextChnRes == NULL)
    {
        if (!pstChnRes->pstPrevChnRes->bStart)
        {
            return;
        }
        if (pstDevRes->eSubStreamIdx == E_MI_VENC_SUB_STREAM_TAIL
            && pstChnRes->pstPrevChnRes->eBindType == E_MI_SYS_BIND_TYPE_HW_RING)
        {
            pstChnRes->u32StreamIdxErrorCnt++;
        }
        pstDevRes->eSubStreamIdx = E_MI_VENC_SUB_STREAM_TAIL;
    }
    else if (pstChnRes->pstPrevChnRes != NULL && pstChnRes->pstNextChnRes != NULL)
    {
        if (!pstChnRes->pstNextChnRes->bStart)
        {
            return;
        }
        if (pstDevRes->eSubStreamIdx == E_MI_VENC_SUB_STREAM_TAIL
            && pstChnRes->pstNextChnRes->eBindType == E_MI_SYS_BIND_TYPE_HW_RING)
        {
            pstChnRes->u32StreamIdxErrorCnt++;
        }
        pstDevRes->eSubStreamIdx = E_MI_VENC_SUB_STREAM_MIDDLE;
    }
}

static inline void _MI_VENC_IMPL_VCodecIsr(int irq, void *data, MI_U32 u32DevId)
{
    MI_S32 s32Ret;
    mi_venc_Dev_e eDevType = E_MI_VENC_DEV_H264;
    MHAL_VENC_Status_t engStatus;
    MI_VENC_IMPL_DevRes_t *pstDevRes;
    MI_VENC_IMPL_ChnRes_t *pstChnRes;

    pstDevRes = _MI_VENC_IMPL_GetDevResHandle(u32DevId);
    if (pstDevRes == NULL)
    {
        DBG_ERR(8379, "dev%u is not created.\n", u32DevId);
        MI_VENC_BUG_ON(8380, 1);
    }
    if (pstDevRes->aeMiDevType[eDevType] >= E_MI_VENC_DEV_MAX)
    {
        DBG_ERR(8385, "Invalid eMiDevType %d\n", pstDevRes->aeMiDevType[eDevType]);
        return;
    }

    pstDevRes->u32IsrCnt++;
    engStatus = *(MHAL_VENC_Status_t *)data;
    switch (engStatus.eIrqSts)
    {
        case E_MHAL_VENC_FRM_DONE:
            pstDevRes->u32FrmDoneIsrCnt++;
            break;
        case E_MHAL_VENC_BUF_RDY_UNDER_RUN:
            MI_VENC_IMPL_VencCodecIsrHandle(pstDevRes, eDevType, &engStatus);
            pstDevRes->u32BufFullIsrCnt++;
            break;
        case E_MHAL_VENC_SLICE_DONE:
            MI_VENC_IMPL_VencCodecIsrHandle(pstDevRes, eDevType, &engStatus);
            pstDevRes->u32SliceDoneIsrCnt++;
            break;
        case E_MHAL_VENC_RING_FULL:
            pstDevRes->u32RingFullIsrCnt++;
            if (g_eCurrChipIdx > E_MI_SYS_CHIP_IDX_M6P)
            {
                pstDevRes->bRingOverflowForSubStream = TRUE;
            }
            break;
        case E_MHAL_VENC_RE_ENCODE:
        {
            MI_S32 s32FoundChnId;
            MI_VENC_IMPL_TaskInfo_t *pstTaskInfo;

            s32FoundChnId = _MI_VENC_IMPL_FindChnByInstHandle(u32DevId, engStatus.phInst);
            if (s32FoundChnId < 0)
            {
                s32FoundChnId = _MI_VENC_IMPL_FindChnIdByInOutAddr(pstDevRes, engStatus.phyCurrInBuf, engStatus.phyCurrOutBuf);
            }
            pstChnRes = _MI_VENC_IMPL_GetChnResHandle(u32DevId, s32FoundChnId);
            if (!pstChnRes || !pstChnRes->bCreate)
            {
                DBG_ERR(8434, "dev%u chn%u is not created.\n", pstDevRes->u32DevId, s32FoundChnId);
                MI_VENC_BUG_ON(8435, 1);
            }
            pstTaskInfo =
                CAM_OS_LIST_FIRST_ENTRY(&pstChnRes->list_head_task_info, MI_VENC_IMPL_TaskInfo_t, list_entry_task_info);
            CamOsTimerModify(&pstTaskInfo->monitor_timer, 60);
            if (pstTaskInfo->eBufState == E_MI_VENC_BUFSTATE_BUF_FULL || pstTaskInfo->eBufState == E_MI_VENC_BUFSTATE_DROP)
            {
                s32Ret = mi_sys_RingPool_CancelUnFinishedTailRecord(pstChnRes->hRingPoolHandle, &pstTaskInfo->stNextFreeSpace,
                                                                    TRUE, TRUE);
                if (s32Ret != MI_SUCCESS)
                {
                    DBG_ERR(8449, "dev%u chn%u CannelTailRecord ret=%d\n", pstChnRes->pstDevRes->u32DevId, pstChnRes->u32ChnId,
                            s32Ret);
                    MI_VENC_BUG_ON(8451, 1);
                }
            }
            pstTaskInfo->eBufState = E_MI_VENC_BUFSTATE_ENCODE;
            pstTaskInfo->u32HasEncodeSize = 0;
            pstChnRes->u32ReEncIsrCnt++;
            pstDevRes->u32ReEncIsrCnt++;
            break;
        }
        case E_MHAL_VENC_HW_TIMEOUT:
            DBG_ERR(8471, "dev%u eDevType[%u] timeout\n", pstDevRes->u32DevId, eDevType);
            pstDevRes->u32HwTimeoutIsrCnt++;
            pstDevRes->u32SmallResetCount++;
            CamOsGetMonotonicTime(&pstDevRes->stResetTimeStart);
            break;
        default:
            pstDevRes->u32OtherIsrCnt++;
            break;
    }

    mi_sys_NotifyWakeupISREvent(pstDevRes->hMiDev, 0);
    mi_sys_GetCurPts(&pstDevRes->last_wakeup_event_US);
}

static mi_sys_TaskPrepareRes_e _MI_VENC_IMPL_OnPreProcessInputTask(MHAL_CMDQ_CmdqInterface_t *pstMHALCMDQ,
                                                                   mi_sys_ChnInputTaskInfo_t *pstInputTask,
                                                                   mi_sys_ChnTaskOutBufConfig_t *pstBufConfig, void *pUsrData)
{
    mi_sys_TaskPrepareRes_e eTaskPrepareRes;
    MI_U32 u32ChnId;
    MI_VENC_IMPL_DevRes_t *pstDevRes = (MI_VENC_IMPL_DevRes_t *)pUsrData;
    MI_VENC_IMPL_ChnRes_t *pstChnRes;
    MI_U32 u32PicWidth;
    MI_U32 u32PicHeight;
    MI_U32 u32OriWidth = 0;
    MI_U32 u32OriHeight = 0;
    MI_S32 s32DevTaskCnt;
    MI_S32 s32ChnTaskCnt;
    MI_S32 s32Ret;
    MI_BOOL bAddCacheInputTask = FALSE;
    MI_BOOL bNeedUpdateResolution = FALSE;

    MI_VENC_BUG_ON(8509, !pstBufConfig);
    MI_VENC_BUG_ON(8510, !pstInputTask);

    u32ChnId = pstInputTask->u32ChnId;
    if (u32ChnId >= VENC_MAX_CHN_NUM)
    {
        DBG_ERR(8517, "invalid chn%u\n", u32ChnId);
        MI_VENC_BUG_ON(8518, 1);
    }

    pstChnRes = _MI_VENC_IMPL_GetChnResHandle(pstDevRes->u32DevId, u32ChnId);
    if (!pstChnRes || !pstChnRes->bCreate)
    {
        DBG_WRN(8524, "dev%u chn%u is not created.\n", pstDevRes->u32DevId, u32ChnId);
        if (pstChnRes)
        {
            pstChnRes->u32ProcDropInputPos = 1;
        }
        return E_MI_SYS_TASK_PREPARE_DROP;
    }
    MI_VENC_BUG_ON(8528, pstChnRes->pstDevRes != pstDevRes);

    MI_VENC_FLOW_STAT_END(pstChnRes, E_MI_VENC_FLOW_ID_START_TO_FIRST_FRAME_IN);
    MI_VENC_FLOW_STAT_END(pstChnRes, E_MI_VENC_FLOW_ID_DEQUEUE_TO_PREPARE);
    MI_VENC_FLOW_STAT_START(pstChnRes, E_MI_VENC_FLOW_ID_PREPARE_TO_DEQUEUE);
    MI_VENC_FLOW_STAT_AUTO(pstChnRes, E_MI_VENC_FLOW_ID_PREPARE_TO_PREPARE);
    MI_VENC_FLOW_STAT_START(pstChnRes, E_MI_VENC_FLOW_ID_PREPARE);

    if (pstDevRes)
    {
        CamOsRtMutexLock(&pstDevRes->stRtMutexLock);
    }
    CamOsRtMutexLock(&pstChnRes->stRtMutexLock);

    if (TRUE != pstChnRes->bStart)
    {
        DBG_WRN(8545, "dev%u chn%u stop\n", pstDevRes->u32DevId, u32ChnId);
        pstChnRes->u32ProcDropInputPos = 2;
        goto DROP;
    }

    if (pstChnRes->stInputSourceConfig.eInputSrcBufferMode == E_MI_VENC_INPUT_MODE_RING_UNIFIED_DMA && pstChnRes->u32MhalDropCnt)
    {
        pstChnRes->u32DropForOflow++;
        pstChnRes->u32MhalDropCnt--;
        pstChnRes->u32ProcDropInputPos = 3;
        goto DROP;
    }

    MI_VENC_BUG_ON(8562, !((!pstDevRes->stDevPassRes.bRejectCmdq) ^ (NULL == pstMHALCMDQ)));
    pstDevRes->pstCmdq = pstMHALCMDQ;

    if (pstChnRes->u32ReceiveFrameCnt == 0 && pstChnRes->bUseReceiveFrameCnt)
    {
        pstChnRes->u32DropForUser++;
        pstChnRes->u32ProcDropInputPos = 4;
        goto DROP;
    }

    s32Ret = _MI_VENC_IMPL_TransSysInputTaskToCommonBufferInfo(pstInputTask, &pstChnRes->stInputBufInfo, pstChnRes);
    if (s32Ret != MI_SUCCESS)
    {
        DBG_ERR(8576, "dev%u chn%u trans bufinfo err:0x%x\n", pstDevRes->u32DevId, u32ChnId, s32Ret);
        pstChnRes->u32ProcDropInputPos = 5;
        goto DROP;
    }

    if (pstChnRes->stInputBufInfo.eBufType == E_MI_SYS_BUFDATA_FRAME && pstChnRes->eBindType != E_MI_SYS_BIND_TYPE_REALTIME)
    {
        s32Ret = _MI_VENC_IMPL_ValidBufferSize(pstChnRes, pstInputTask);
        if (s32Ret != MI_SUCCESS)
        {
            DBG_ERR(8586, "dev%d chn%d valid bufsize err:0x%x\n", pstDevRes->u32DevId, pstChnRes->u32ChnId, s32Ret);
            pstChnRes->u32ProcDropInputPos = 6;
            goto DROP;
        }
    }

    if (pstChnRes->stInputBufInfo.bDrop)
    {
        if (pstChnRes->s32NeedDropCnt > 0)
        {
            pstChnRes->s32NeedDropCnt--;
        }
        pstChnRes->u32ProcDropInputPos = 7;
        goto DROP;
    }

    if (TRUE == pstChnRes->stDbgFsChnInfo.bDropInputTask)
    {
        pstChnRes->u32DropForDebug++;
        pstChnRes->u32ProcDropInputPos = 8;
        goto DROP;
    }

    s32DevTaskCnt = CamOsAtomicRead(&pstDevRes->stAtomTaskCnt);
    MI_VENC_BUG_ON(8613, s32DevTaskCnt < 0 || (s32DevTaskCnt > pstDevRes->u8MaxTaskCnt));
    s32ChnTaskCnt = CamOsAtomicRead(&pstChnRes->stAtomTaskCnt);
    MI_VENC_BUG_ON(8616, s32ChnTaskCnt < 0 || (s32ChnTaskCnt > pstChnRes->u8MaxTaskCnt));
    MI_VENC_BUG_ON(8617, s32ChnTaskCnt > s32DevTaskCnt);

    if (pstDevRes->u8MaxTaskCnt == s32DevTaskCnt || pstChnRes->u8MaxTaskCnt == s32ChnTaskCnt
        || _MI_VENC_IMPL_IsHwTimeout(pstDevRes) || _MI_VENC_IMPL_IsMiTimeout(pstDevRes) || TRUE == pstDevRes->bWaitCmdqReset
        || (_MI_VENC_IMPL_IsJpegDevice(pstDevRes->u32DevId) && NULL == pstDevRes->pstCmdq && s32DevTaskCnt))
    {
        if (REALTIME_FRAME_DATA == pstChnRes->stInputBufInfo.ePhylayoutType
            || (RINGBUF_FRAME_DATA == pstChnRes->stInputBufInfo.ePhylayoutType
                && _MI_VENC_IMPL_IsJpegDevice(pstDevRes->u32DevId)))
        {
            pstChnRes->u32ProcDropInputPos = 9;
            goto DROP;
        }
        if (TRUE == pstDevRes->bEnableCacheTask && TRUE == pstDevRes->bStartCacheTask
            && (pstDevRes->u8MaxTaskCnt == s32DevTaskCnt || pstChnRes->u8MaxTaskCnt == s32ChnTaskCnt))
        {
            bAddCacheInputTask = TRUE;
        }
        else
        {
            pstChnRes->u32ProcRewindFrameType = 1;
            pstChnRes->u32InBlockCnt++;
            eTaskPrepareRes = E_MI_SYS_TASK_PREPARE_BUSY;
            goto EXIT;
        }
    }

    if (pstDevRes->bRingOverflowForSubStream)
    {
        if (pstChnRes->pstPrevChnRes && pstChnRes->eBindType == E_MI_SYS_BIND_TYPE_HW_RING)
        {
            pstChnRes->u32ProcDropInputPos = 10;
            goto DROP;
        }
        pstDevRes->bRingOverflowForSubStream = FALSE;
    }
    if (pstDevRes->bSmallResetForSubStream)
    {
        if (pstChnRes->pstPrevChnRes && pstChnRes->eBindType == E_MI_SYS_BIND_TYPE_HW_RING)
        {
            pstChnRes->u32ProcDropInputPos = 11;
            goto DROP;
        }
        pstDevRes->bSmallResetForSubStream = FALSE;
    }
    if (pstDevRes->bBigResetForSubStream)
    {
        if (pstChnRes->pstPrevChnRes && pstChnRes->eBindType == E_MI_SYS_BIND_TYPE_HW_RING)
        {
            pstChnRes->u32ProcDropInputPos = 12;
            goto DROP;
        }
        pstDevRes->bBigResetForSubStream = FALSE;
    }

    if (E_MI_SYS_PIXEL_FRAME_YUV_SEMIPLANAR_420 != pstChnRes->stInputBufInfo.ePixelFormat
        && E_MI_SYS_PIXEL_FRAME_YUV422_YUYV != pstChnRes->stInputBufInfo.ePixelFormat
        && E_MI_SYS_PIXEL_FRAME_YUV_SEMIPLANAR_420_NV21 != pstChnRes->stInputBufInfo.ePixelFormat)
    {
        DBG_ERR(8702, "dev%u chn%u don't support pix type %d, please check!!!\n", pstDevRes->u32DevId, u32ChnId,
                pstChnRes->stInputBufInfo.ePixelFormat);
        pstChnRes->u32ProcDropInputPos = 15;
        goto DROP;
    }
    if (E_MI_SYS_PIXEL_FRAME_YUV_SEMIPLANAR_420 != pstChnRes->stInputBufInfo.ePixelFormat
        && _MI_VENC_IMPL_IsH26xDevice(pstDevRes->u32DevId))
    {
        DBG_ERR(8712, "dev%u chn%u don't support pix type %d, please check!!!\n", pstDevRes->u32DevId, u32ChnId,
                pstChnRes->stInputBufInfo.ePixelFormat);
        pstChnRes->u32ProcDropInputPos = 16;
        goto DROP;
    }

    if (pstChnRes->stInputBufInfo.stContentCropWindow.u16Width && pstChnRes->stInputBufInfo.stContentCropWindow.u16Height)
    {
        u32PicWidth = pstChnRes->stInputBufInfo.stContentCropWindow.u16Width;
        u32PicHeight = pstChnRes->stInputBufInfo.stContentCropWindow.u16Height;
    }
    else
    {
        u32PicWidth = pstChnRes->stInputBufInfo.u16Width;
        u32PicHeight = pstChnRes->stInputBufInfo.u16Height;
    }
    if (RINGBUF_FRAME_DATA == pstChnRes->stInputBufInfo.ePhylayoutType
        && !_MI_VENC_IMPL_IsInputUnifiedBufMode(pstChnRes->stInputSourceConfig.eInputSrcBufferMode)
        && pstChnRes->pstPrevChnRes == NULL)
    {
        u32PicHeight = pstChnRes->stInputBufInfo.u16RingBufRealTotalHeight;
    }

    s32Ret = _MI_VENC_IMPL_GetResolution(&pstChnRes->stChnAttr, &u32OriWidth, &u32OriHeight);
    if (MI_SUCCESS != s32Ret)
    {
        DBG_ERR(8740, "dev%u chn%u get resolution err:0x%x\n", pstDevRes->u32DevId, pstChnRes->u32ChnId, s32Ret);
        pstChnRes->u32ProcDropInputPos = 17;
        goto DROP;
    }

    if (u32OriWidth != u32PicWidth || u32OriHeight != u32PicHeight)
    {
        MI_U32 u32AlignWidth, u32AlignHeight;

        if (E_MI_SYS_PIXEL_FRAME_YUV422_YUYV == pstChnRes->stInputBufInfo.ePixelFormat)
        {
            u32AlignWidth = ALIGN(u32OriWidth, MI_VENC_W_ALIGN(TRUE, pstChnRes->u32BuffAlign));
            u32AlignHeight = ALIGN(u32OriHeight, MI_VENC_H_ALIGN(TRUE, pstChnRes->u32BuffAlign));
        }
        else
        {
            u32AlignWidth = ALIGN(u32OriWidth, MI_VENC_W_ALIGN(FALSE, pstChnRes->u32BuffAlign));
            u32AlignHeight = ALIGN(u32OriHeight, MI_VENC_H_ALIGN(FALSE, pstChnRes->u32BuffAlign));
        }

        bNeedUpdateResolution = TRUE;
        if (RINGBUF_FRAME_DATA == pstChnRes->stInputBufInfo.ePhylayoutType)
        {
            if (u32PicWidth == u32AlignWidth && u32PicHeight == u32AlignHeight)
            {
                if (_MI_VENC_IMPL_IsH26xDevice(pstDevRes->u32DevId))
                {
                    DBG_WRN(8768, "dev%u chn%u RINGBUF_FRAME_DATA change resolution in dynamic, res[%dx%d]->[%dx%d]\n",
                            pstDevRes->u32DevId, pstChnRes->u32ChnId, u32OriWidth, u32OriHeight, u32PicWidth, u32PicHeight);
                }
                else if (_MI_VENC_IMPL_IsJpegDevice(pstDevRes->u32DevId))
                {
                    bNeedUpdateResolution = FALSE;
                }
            }
            else if (g_eCurrChipIdx >= E_MI_SYS_CHIP_IDX_I6C)
            {
                if (pstChnRes->pstPrevChnRes)
                {
                    if (pstChnRes->bSetVeAttr)
                    {
                        DBG_WRN(8785, "ring bind sub stream chn%u %ux%u is not same with input %ux%u\n", pstChnRes->u32ChnId,
                                u32OriWidth, u32OriHeight, u32PicWidth, u32PicHeight);
                        pstChnRes->u32ProcDropInputPos = 18;
                        goto DROP;
                    }
                }
                else
                {
                    MI_U32 u32NextChnWidth = 0, u32NextChnHeight = 0;
                    MI_U32 u32RingStride = 0, u32RingYSize = 0, u32PicYSize = 0;

                    if (pstChnRes->pstNextChnRes)
                    {
                        s32Ret = _MI_VENC_IMPL_GetMhalResolution(pstChnRes->pstNextChnRes, &u32NextChnWidth, &u32NextChnHeight);
                        if (s32Ret != MI_SUCCESS)
                        {
                            DBG_ERR(8803, "dev%u chn%u get resolution err:0x%x\n", pstDevRes->u32DevId,
                                    pstChnRes->pstNextChnRes->u32ChnId, s32Ret);
                            pstChnRes->u32ProcDropInputPos = 19;
                            goto DROP;
                        }
                        if (u32PicWidth < u32NextChnWidth || u32PicHeight < u32NextChnHeight)
                        {
                            DBG_WRN(8811, "ring bind main stream chn%u %ux%u is smaller than next chn%u %ux%u\n",
                                    pstChnRes->u32ChnId, u32PicWidth, u32PicHeight, pstChnRes->pstNextChnRes->u32ChnId,
                                    u32NextChnWidth, u32NextChnHeight);
                            pstChnRes->u32ProcDropInputPos = 20;
                            goto DROP;
                        }
                    }

                    if (pstChnRes->stInputBufInfo.eBufType == E_MI_SYS_BUFDATA_FBC)
                    {
                        u32RingStride = pstChnRes->stInputBufInfo.u32Stride[0];
                        u32RingYSize = pstChnRes->stInputBufInfo.phyAddr[1] - pstChnRes->stInputBufInfo.phyAddr[0];
                        u32PicYSize = ALIGN(ALIGN(u32PicWidth, 128) * ALIGN(u32PicHeight, 32) / 8, 4096) * 2;
                    }
                    else if (pstChnRes->stInputBufInfo.eBufType == E_MI_SYS_BUFDATA_FRAME)
                    {
                        u32RingStride = pstChnRes->stInputBufInfo.u32Stride[0];
                        u32RingYSize = pstChnRes->stInputBufInfo.u32YBufSize;
                        u32PicYSize =
                            ALIGN(u32PicWidth, pstDevRes->astAlign[pstChnRes->eDevType].tInputRing.u32AlignBufW)
                            * ALIGN(_MI_VENC_IMPL_IsH26xDevice(pstDevRes->u32DevId) ? u32PicHeight / 2 : u32PicHeight,
                                    pstDevRes->astAlign[pstChnRes->eDevType].tInputRing.u32AlignBufH);
                    }
                    if (u32PicWidth > u32RingStride || u32PicYSize > u32RingYSize || u32PicHeight > pstDevRes->u32DevMaxHeight)
                    {
                        DBG_ERR(8855, "dev%u chn%u input %ux%u over than ring pool size\n", pstDevRes->u32DevId,
                                pstChnRes->u32ChnId, u32PicWidth, u32PicHeight);
                        pstChnRes->u32ProcDropInputPos = 21;
                        goto DROP;
                    }
                }
            }
            else
            {
                DBG_ERR(8864,
                        "dev%u chn%u RINGBUF_FRAME_DATA do not support change resolution in dynamic, res[%dx%d]->[%dx%d]\n",
                        pstDevRes->u32DevId, pstChnRes->u32ChnId, u32OriWidth, u32OriHeight, u32PicWidth, u32PicHeight);
                pstChnRes->u32ProcDropInputPos = 22;
                goto DROP;
            }
        }
        else if (REALTIME_FRAME_DATA == pstChnRes->stInputBufInfo.ePhylayoutType && u32PicWidth == u32AlignWidth
                 && u32PicHeight == u32AlignHeight && _MI_VENC_IMPL_IsJpegDevice(pstDevRes->u32DevId))
        {
            bNeedUpdateResolution = FALSE;
        }

        if (bNeedUpdateResolution)
        {
            if (MI_SUCCESS != _MI_VENC_IMPL_UpdateResolution(pstChnRes, u32PicWidth, u32PicHeight))
            {
                pstChnRes->u32ProcDropInputPos = 23;
                goto DROP;
            }
        }
    }

    if (pstChnRes->pstPrevChnRes && pstChnRes->bSetConfig)
    {
        MI_U32 u32MhalWidth = 0, u32MhalHeight = 0;

        s32Ret = _MI_VENC_IMPL_GetResolution(&pstChnRes->stChnAttr, &u32OriWidth, &u32OriHeight);
        if (s32Ret != MI_SUCCESS)
        {
            DBG_ERR(8903, "dev%u chn%u get mi resolution err:0x%x\n", pstDevRes->u32DevId, pstChnRes->u32ChnId, s32Ret);
            pstChnRes->bSetConfig = FALSE;
            pstChnRes->u32ProcDropInputPos = 24;
            goto DROP;
        }
        s32Ret = _MI_VENC_IMPL_GetMhalResolution(pstChnRes, &u32MhalWidth, &u32MhalHeight);
        if (s32Ret != MI_SUCCESS)
        {
            DBG_ERR(8912, "dev%u chn%u get mhal resolution err:0x%x\n", pstDevRes->u32DevId, pstChnRes->u32ChnId, s32Ret);
            pstChnRes->bSetConfig = FALSE;
            pstChnRes->u32ProcDropInputPos = 25;
            goto DROP;
        }
        if (u32MhalWidth != u32OriWidth || u32MhalHeight != u32OriHeight)
        {
            DBG_WRN(8920, "venc sub stream chn%u mhal size %ux%u is not same with input %ux%u\n", pstChnRes->u32ChnId,
                    u32MhalWidth, u32MhalHeight, u32OriWidth, u32OriHeight);
            _MI_VENC_IMPL_SetChnConfig(pstChnRes);
            pstChnRes->bSetConfig = FALSE;
            pstChnRes->u32ProcDropInputPos = 26;
            goto DROP;
        }
    }

    if (_MI_VENC_IMPL_IsAfterChipV4() && _MI_VENC_IMPL_IsJpegDevice(pstDevRes->u32DevId))
    {
        if (NORMAL_FRAME_DATA == pstChnRes->stInputBufInfo.ePhylayoutType)
        {
            pstDevRes->stSramCfgInfo.bNeedSram = FALSE;
            pstDevRes->stSramCfgInfo.bUsePreDevBuf = FALSE;
            pstDevRes->stSramCfgInfo.bAllowPreemptionSram = FALSE;
        }
        else if (REALTIME_FRAME_DATA == pstChnRes->stInputBufInfo.ePhylayoutType)
        {
            pstDevRes->stSramCfgInfo.bNeedSram = FALSE;
            pstDevRes->stSramCfgInfo.bUsePreDevBuf = TRUE;
            pstDevRes->stSramCfgInfo.bAllowPreemptionSram = FALSE;
        }
    }

    if (pstChnRes->s32NeedDropCnt > 0 && E_MI_SYS_BIND_TYPE_HW_RING == pstChnRes->eBindType)
    {
        pstChnRes->s32NeedDropCnt--;
        pstChnRes->u32ProcDropInputPos = 27;
        goto DROP;
    }

    pstInputTask->u32MaxValidInputPortNum = 1;
    if (pstChnRes->pstNextChnRes && pstChnRes->pstNextChnRes->bStart)
    {
        pstBufConfig->bNeedAllocOutputBuf[0] = TRUE;
        pstBufConfig->astOutputPortPerfBufConfig[0].eBufType = E_MI_SYS_BUFDATA_FRAME;
        pstBufConfig->astOutputPortPerfBufConfig[0].u64TargetPts = pstChnRes->stInputBufInfo.u64Pts;
        pstBufConfig->astOutputPortPerfBufConfig[0].stFrameCfg.eFrameScanMode = E_MI_SYS_FRAME_SCAN_MODE_PROGRESSIVE;
        pstBufConfig->astOutputPortPerfBufConfig[0].stFrameCfg.eFormat = pstChnRes->stInputBufInfo.ePixelFormat;
        pstBufConfig->astOutputPortPerfBufConfig[0].stFrameCfg.u16Width = *pstChnRes->pstNextChnRes->stCtx.pu32W;
        pstBufConfig->astOutputPortPerfBufConfig[0].stFrameCfg.u16Height = *pstChnRes->pstNextChnRes->stCtx.pu32H;
    }
    else
    {
        pstBufConfig->bNeedAllocOutputBuf[0] = FALSE;
    }
    if (g_eCurrChipIdx > E_MI_SYS_CHIP_IDX_M6P && _MI_VENC_IMPL_IsH26xDevice(pstDevRes->u32DevId)
        && (RINGBUF_FRAME_DATA == pstChnRes->stInputBufInfo.ePhylayoutType || pstChnRes->pstNextChnRes))
    {
        pstBufConfig->bNeedAllocOutputBuf[1] = TRUE;
        pstBufConfig->astOutputPortPerfBufConfig[1].eBufType = E_MI_SYS_BUFDATA_META;
        pstBufConfig->astOutputPortPerfBufConfig[1].stMetaCfg.u32Size = 4;
    }

    if (bAddCacheInputTask)
    {
        MI_VENC_IMPL_CacheInputTask_t *pstCacheInputTask;

        pstCacheInputTask = CamOsMemAlloc(sizeof(MI_VENC_IMPL_CacheInputTask_t));
        if (pstCacheInputTask == NULL)
        {
            DBG_ERR(9008, "dev%d chn%d alloc pstCacheInputTask mem failed\n", pstDevRes->u32DevId, pstInputTask->u32ChnId);
            pstChnRes->u32ProcDropInputPos = 28;
            goto DROP;
        }
        CAM_OS_INIT_LIST_HEAD(&pstCacheInputTask->list_head_node_of_cache_input_task);
        pstCacheInputTask->pstMHALCMDQ = pstMHALCMDQ;
        pstCacheInputTask->pstInputTask = pstInputTask;
        pstCacheInputTask->pUsrData = pUsrData;
        CAM_OS_LIST_ADD_TAIL(&pstCacheInputTask->list_head_node_of_cache_input_task, &pstDevRes->list_head_cache_input_task);
    }
    eTaskPrepareRes = E_MI_SYS_TASK_PREPARE_SUCCESS;

EXIT:
    CamOsRtMutexUnlock(&pstChnRes->stRtMutexLock);
    if (pstDevRes)
    {
        CamOsRtMutexUnlock(&pstDevRes->stRtMutexLock);
    }

    MI_VENC_FLOW_STAT_END(pstChnRes, E_MI_VENC_FLOW_ID_PREPARE);
    MI_VENC_FLOW_STAT_START(pstChnRes, E_MI_VENC_FLOW_ID_PREPARE_TO_ENQUEUE);

    return eTaskPrepareRes;

DROP:
    pstDevRes->eSubStreamIdx = E_MI_VENC_SUB_STREAM_IDLE;
    pstChnRes->u32InDropCnt++;
    eTaskPrepareRes = E_MI_SYS_TASK_PREPARE_DROP;
    goto EXIT;
}

static mi_sys_TaskStatus_e _MI_VENC_IMPL_EnqueueInputTask(MHAL_CMDQ_CmdqInterface_t *pstMHALCMDQ,
                                                          mi_sys_ChnInputTaskInfo_t *pstInputTask,
                                                          mi_sys_ChnOutputTaskInfo_t *pstOutputTask, void *pUsrData)
{
    mi_sys_TaskStatus_e eTaskStatus;
    MI_S32 s32Ret;
    MI_U32 u32ChnId;
    MI_VENC_IMPL_DevRes_t *pstDevRes = (MI_VENC_IMPL_DevRes_t *)pUsrData;
    MI_VENC_IMPL_ChnRes_t *pstChnRes;
    MHAL_VENC_InOutBuf_t *pstEncBufs = NULL;
    MI_SYS_BufInfo_t *pstOutBufForYuv = NULL;
    MI_SYS_BufInfo_t *pstOutBufForEs = NULL;
    MI_U16 u16FrmIdx;
    MI_VENC_IMPL_TaskInfo_t *pstTaskInfo = NULL;
    MI_U32 index;
    MI_BOOL bNeedCancelRecord = FALSE;
    MI_U8 u8AlignBuffH = 0;
    MI_U8 u8AlignBuff422H = 0;
    MI_U32 u32YuvBufHeight;
    MI_U32 u32YBufferSize;
    MI_U32 u32UVBufferSize;
    MI_BOOL bCallRgnProcess = FALSE;

    MI_VENC_BUG_ON(9064, !pstInputTask);

    u32ChnId = pstInputTask->u32ChnId;
    if (u32ChnId >= VENC_MAX_CHN_NUM)
    {
        DBG_ERR(9071, "invalid chn%u\n", u32ChnId);
        MI_VENC_BUG_ON(9072, 1);
    }

    pstChnRes = _MI_VENC_IMPL_GetChnResHandle(pstDevRes->u32DevId, u32ChnId);
    if (!pstChnRes || !pstChnRes->bCreate)
    {
        DBG_WRN(9078, "dev%u chn%u is not created.\n", pstDevRes->u32DevId, u32ChnId);
        if (pstChnRes)
        {
            pstChnRes->u32ProcDropInputPos = 29;
        }
        return E_MI_SYS_TASK_DROP;
    }
    MI_VENC_BUG_ON(9082, pstChnRes->pstDevRes != pstDevRes);

    MI_VENC_FLOW_STAT_END(pstChnRes, E_MI_VENC_FLOW_ID_PREPARE_TO_ENQUEUE);
    MI_VENC_FLOW_STAT_AUTO(pstChnRes, E_MI_VENC_FLOW_ID_ENQUEUE_TO_ENQUEUE);
    MI_VENC_FLOW_STAT_START(pstChnRes, E_MI_VENC_FLOW_ID_ENQUEUE);

    if (pstDevRes)
    {
        CamOsRtMutexLock(&pstDevRes->stRtMutexLock);
    }
    CamOsRtMutexLock(&pstChnRes->stRtMutexLock);

    if (TRUE != pstChnRes->bStart || TRUE != pstChnRes->bBind)
    {
        pstChnRes->u32ProcDropInputPos = 30;
        goto DROP;
    }

    if (pstChnRes->u32ReceiveFrameCnt == 0 && pstChnRes->bUseReceiveFrameCnt)
    {
        pstChnRes->u32DropForUser++;
        pstChnRes->u32ProcDropInputPos = 31;
        goto DROP;
    }

    if (TRUE == pstDevRes->bEnableCacheTask && !CAM_OS_LIST_EMPTY(&pstDevRes->list_head_cache_input_task))
    {
        MI_VENC_IMPL_CacheInputTask_t *pstCacheInputTask;

        pstCacheInputTask = CAM_OS_LIST_LAST_ENTRY(&pstDevRes->list_head_cache_input_task, MI_VENC_IMPL_CacheInputTask_t,
                                                   list_head_node_of_cache_input_task);
        if (pstCacheInputTask->pstInputTask == pstInputTask && pstCacheInputTask->pstMHALCMDQ == pstMHALCMDQ
            && pstCacheInputTask->pUsrData == pUsrData)
        {
            eTaskStatus = E_MI_SYS_TASK_RUNING;
            goto EXIT;
        }
    }

    s32Ret = _MI_VENC_IMPL_TransSysInputTaskToCommonBufferInfo(pstInputTask, &pstChnRes->stInputBufInfo, pstChnRes);
    if (s32Ret != MI_SUCCESS)
    {
        DBG_ERR(9128, "dev%u chn%u trans bufinfo err:0x%x\n", pstDevRes->u32DevId, u32ChnId, s32Ret);
        pstChnRes->u32ProcDropInputPos = 32;
        goto DROP;
    }

    if (pstChnRes->stInputBufInfo.eBufType == E_MI_SYS_BUFDATA_FRAME && pstChnRes->eBindType == E_MI_SYS_BIND_TYPE_REALTIME)
    {
        s32Ret = _MI_VENC_IMPL_ValidBufferSizeRealtimeMode(pstChnRes, pstInputTask);
        if (s32Ret != MI_SUCCESS)
        {
            DBG_WRN(9137, "dev%d chn%d invalid buffer size\n", pstDevRes->u32DevId, pstChnRes->u32ChnId);
            pstChnRes->u32ProcDropInputPos = 33;
            goto DROP;
        }
    }

    if (_MI_VENC_IMPL_IsHwTimeout(pstDevRes) || _MI_VENC_IMPL_IsMiTimeout(pstDevRes) || TRUE == pstDevRes->bWaitCmdqReset)
    {
        pstChnRes->u32ProcDropInputPos = 34;
        goto DROP;
    }

    if (!_MI_VENC_IMPL_IsAfterChipV3())
    {
        u16FrmIdx = (pstChnRes->stInputBufInfo.u32SequenceNumber & 0x3) + 1;
    }
    else if (g_eCurrChipIdx >= E_MI_SYS_CHIP_IDX_I6C && _MI_VENC_IMPL_IsH26xDevice(pstDevRes->u32DevId)
             && _MI_VENC_IMPL_IsInputUnifiedBufMode(pstChnRes->stInputSourceConfig.eInputSrcBufferMode))
    {
        u16FrmIdx = (pstChnRes->u8SclChnId << 8) | (pstChnRes->stInputBufInfo.u32SequenceNumber & 0xFF);
    }
    else
    {
        u16FrmIdx = 1 << (pstChnRes->stInputBufInfo.u32SequenceNumber % 3);
    }
    pstChnRes->stInputBufInfo.u16FrameIdx = u16FrmIdx;

    pstTaskInfo = _MI_VENC_IMPL_GetFreeTaskInfo(pstChnRes);
    pstTaskInfo->handle = pstChnRes->hRingPoolHandle;
    pstTaskInfo->bOutputEs = TRUE;
    if (pstOutputTask)
    {
        pstOutBufForYuv = pstOutputTask->pastOutputPortBufInfo[0];
        pstOutBufForEs = pstOutputTask->pastOutputPortBufInfo[1];
        if (pstChnRes->pstNextChnRes || pstChnRes->pstPrevChnRes)
        {
            pstTaskInfo->bOutputEs = pstOutBufForEs ? TRUE : FALSE;
        }
    }

    if (g_eCurrChipIdx > E_MI_SYS_CHIP_IDX_M6P && _MI_VENC_IMPL_IsH26xDevice(pstDevRes->u32DevId)
        && RINGBUF_FRAME_DATA == pstChnRes->stInputBufInfo.ePhylayoutType && !pstOutBufForYuv && !pstTaskInfo->bOutputEs)
    {
        pstChnRes->u32DropForFrc++;
        pstChnRes->u32ProcDropInputPos = 35;
        goto DROP;
    }

    if (pstOutBufForYuv && pstChnRes->pstNextChnRes)
    {
        s32Ret = _MI_VENC_IMPL_CheckYuvOutputBufSize(pstChnRes, pstOutBufForYuv);
        if (s32Ret != MI_SUCCESS)
        {
            pstChnRes->u32ProcDropInputPos = 36;
            goto DROP;
        }
    }

    mi_sys_Ringpool_GetRecordUnreadNum(pstChnRes->hRingPoolHandle, pstChnRes->u32ChnId, FALSE, &pstChnRes->u32RingBufUnreadCount);
    if (pstChnRes->u32RingBufUnreadCount)
    {
        _MI_VENC_IMPL_SetPollState(pstChnRes);
    }
    mi_sys_Ringpool_GetRecordTotalNum(pstChnRes->hRingPoolHandle, pstChnRes->u32ChnId, FALSE, &pstChnRes->u32RingBufTotalCount);
    if (pstChnRes->u32RingBufTotalCount >= pstChnRes->u32MaxStrmCnt)
    {
        if (!pstOutBufForYuv)
        {
            pstChnRes->u32DropForBufFull++;
            pstChnRes->u32ProcDropInputPos = 37;
            goto DROP;
        }
        pstTaskInfo->bOutputEs = FALSE;
    }

    if (0 == pstChnRes->u32SmoothCountGop || (pstChnRes->bRequestEnableIdr && pstChnRes->bEnableIdr) || pstChnRes->bRequestIdr
        || _MI_VENC_IMPL_IsJpegDevice(pstDevRes->u32DevId) || pstChnRes->bSetConfig)
    {
        _MI_VENC_IMPL_UpdateRecordMinAllocSize(pstChnRes, pstTaskInfo, TRUE);
        pstChnRes->u32SmoothCountGop = 0;
    }
    else
    {
        _MI_VENC_IMPL_UpdateRecordMinAllocSize(pstChnRes, pstTaskInfo, FALSE);
    }

    if (pstTaskInfo->bOutputEs)
    {
        s32Ret = mi_sys_RingPool_EnsureTailSpaceTimeout(pstTaskInfo->handle, 0, &pstTaskInfo->stNextFreeSpace, NULL, TRUE);
        if (MI_SUCCESS != s32Ret)
        {
            _MI_VENC_IMPL_ShowOutInfo(pstChnRes);
            if (pstOutBufForYuv)
            {
                pstTaskInfo->bOutputEs = FALSE;
            }
            else if (MI_ERR_SYS_NOMEM == s32Ret)
            {
                pstChnRes->u32DropForBufFull++;
                pstChnRes->u32ProcDropInputPos = 38;
                goto DROP;
            }
        }
    }

    if (pstChnRes->eBindType == E_MI_SYS_BIND_TYPE_FRAME_BASE || pstChnRes->pstPrevChnRes)
    {
        u8AlignBuffH = pstChnRes->pstDevRes->astAlign[pstChnRes->eDevType].tInputNormal.u32AlignBufH;
        u8AlignBuff422H = pstChnRes->pstDevRes->astAlign[pstChnRes->eDevType].tInputNormal.u32AlignBufH;
    }
    else if (pstChnRes->eBindType == E_MI_SYS_BIND_TYPE_HW_RING)
    {
        u8AlignBuffH = pstChnRes->pstDevRes->astAlign[pstChnRes->eDevType].tInputRing.u32AlignBufH;
        u8AlignBuff422H = pstChnRes->pstDevRes->astAlign[pstChnRes->eDevType].tInputRing422.u32AlignBufH;
    }

    if (E_MI_SYS_PIXEL_FRAME_YUV422_YUYV == pstChnRes->stInputBufInfo.ePixelFormat)
    {
        u32YuvBufHeight = ALIGN((MI_U32)pstChnRes->stInputBufInfo.u16Height, (MI_U32)u8AlignBuff422H);
        u32YBufferSize = pstChnRes->stInputBufInfo.u32Stride[0] * u32YuvBufHeight;
        u32UVBufferSize = u32YBufferSize;
    }
    else
    {
        u32YuvBufHeight = ALIGN((MI_U32)pstChnRes->stInputBufInfo.u16Height, (MI_U32)u8AlignBuffH);
        u32YBufferSize = pstChnRes->stInputBufInfo.u32Stride[0] * u32YuvBufHeight;
        u32UVBufferSize = u32YBufferSize / 2;
    }

    pstEncBufs = CamOsMemAlloc(sizeof(MHAL_VENC_InOutBuf_t));
    if (!pstEncBufs)
    {
        DBG_ERR(9330, "dev%u chn%u alloc pstEncBufs err\n", pstDevRes->u32DevId, pstChnRes->u32ChnId);
        pstChnRes->u32ProcDropInputPos = 40;
        goto DROP;
    }
    bNeedCancelRecord = TRUE;

    MHAL_VENC_INIT_PARAM(MHAL_VENC_InOutBuf_t, *pstEncBufs, 10);
    pstEncBufs->phyInputYUVBuf1 = pstChnRes->stInputBufInfo.phyAddr[0];
    pstEncBufs->phyInputYUVBuf2 = pstChnRes->stInputBufInfo.phyAddr[1];
    pstEncBufs->u32InputYUVBuf1Size = u32YBufferSize;
    pstEncBufs->u32InputYUVBuf2Size = u32UVBufferSize;
    pstEncBufs->pCmdQ = pstMHALCMDQ;
    pstEncBufs->u32InputYUVBuf1Stride = pstChnRes->stInputBufInfo.u32Stride[0];
    pstEncBufs->u32InputYUVBuf2Stride = pstChnRes->stInputBufInfo.u32Stride[1];
    pstEncBufs->phyOutputBuf = pstTaskInfo->stNextFreeSpace.PA;
    pstEncBufs->pVirtOutputBuf = pstTaskInfo->stNextFreeSpace.VA_In_Kernel;
    pstEncBufs->u32OutputBufSize = pstTaskInfo->stNextFreeSpace.u32Length;
    pstEncBufs->u16FrameIdx = u16FrmIdx;
    pstEncBufs->u16InputSource = pstChnRes->u16InputSource;
    if (E_MI_SYS_FRAME_ISP_INFO_TYPE_GLOBAL_GRADIENT == pstChnRes->stInputBufInfo.stFrameIspInfo.eType)
    {
        pstEncBufs->u32Gradient = pstChnRes->stInputBufInfo.stFrameIspInfo.uIspInfo.u32GlobalGradient;
    }
    else
    {
        pstEncBufs->u32Gradient = _MI_VENC_IMPL_IsAfterChipV3() ? 0x40000 : 0;
    }

    if (E_MI_SYS_BIND_TYPE_HW_AUTOSYNC == pstChnRes->eBindType && _MI_VENC_IMPL_IsAfterChipV4())
    {
        pstEncBufs->u32SourceSeqNum = pstChnRes->stInputBufInfo.u32SequenceNumber;
    }

    if (_MI_VENC_IMPL_IsAfterChipV4() && pstDevRes->stSramCfgInfo.bNeedSram)
    {
        pstEncBufs->stImiInfo.eImiMode = E_MHAL_VENC_IMI_MODE_DYNAMIC;
        pstEncBufs->stImiInfo.stImiBuffer.u64phyAddress = pstOutputTask ? pstOutputTask->phyRamAddr : pstInputTask->phyRamAddr;
        pstEncBufs->stImiInfo.stImiBuffer.u32Size = pstOutputTask ? pstOutputTask->u32RamSize : pstInputTask->u32RamSize;
        pstEncBufs->stImiInfo.stImiBuffer.u32Srtide = 256;
        if (TRUE == pstChnRes->stDbgFsChnInfo.bSramInfo)
        {
            DBG_WRN(9368,
                    "dev%u chn%u sram type=%u, imibuffer phy addr=%llx, imi buffer size=%x, imi buffer stride=%d\n",
                    pstDevRes->u32DevId, pstChnRes->u32ChnId, pstInputTask->eRam,
                    pstEncBufs->stImiInfo.stImiBuffer.u64phyAddress, pstEncBufs->stImiInfo.stImiBuffer.u32Size,
                    pstEncBufs->stImiInfo.stImiBuffer.u32Srtide);
        }
    }

    if (RINGBUF_FRAME_DATA == pstChnRes->stInputBufInfo.ePhylayoutType && !pstChnRes->pstPrevChnRes)
    {
        if (E_MI_VENC_INPUT_MODE_RING_ONE_FRM == pstChnRes->stInputSourceConfig.eInputSrcBufferMode)
        {
            pstEncBufs->eInputMode = E_MHAL_VENC_INPUT_RING;
            pstEncBufs->u16InputSource = pstChnRes->u16InputSource;
            pstEncBufs->u16RingBufStartline = 0;
            pstEncBufs->u16RingBufHeight = pstChnRes->stInputBufInfo.u16Height;
            pstEncBufs->u32InputYUVBuf2Size =
                E_MI_SYS_PIXEL_FRAME_YUV422_YUYV == pstChnRes->stInputBufInfo.ePixelFormat ? 0
                                                                                            : pstEncBufs->u32InputYUVBuf1Size / 2;
        }
        else
        {
            pstEncBufs->eInputMode = E_MHAL_VENC_INPUT_RING;
            pstEncBufs->u16InputSource = pstChnRes->u16InputSource;
            pstEncBufs->u16RingBufStartline = pstChnRes->stInputBufInfo.u16RingBufStartLine;
            pstEncBufs->u16RingBufHeight = pstChnRes->stInputBufInfo.u16Height;
        }

        pstEncBufs->u64phyInputYUVBuf1End =
            pstEncBufs->phyInputYUVBuf1 + pstEncBufs->u16RingBufHeight * pstChnRes->stInputBufInfo.u32Stride[0] - 1;
        pstEncBufs->u64phyInputYUVBuf2End =
            E_MI_SYS_PIXEL_FRAME_YUV422_YUYV == pstChnRes->stInputBufInfo.ePixelFormat
                ? 0
                : pstEncBufs->phyInputYUVBuf2 + pstEncBufs->u16RingBufHeight * pstChnRes->stInputBufInfo.u32Stride[0] / 2 - 1;

        if (_MI_VENC_IMPL_IsInputUnifiedBufMode(pstChnRes->stInputSourceConfig.eInputSrcBufferMode))
        {
            pstEncBufs->u64phyInputYUVBuf1End = pstEncBufs->phyInputYUVBuf2 - 1;
            pstEncBufs->u32InputYUVBuf1Size = pstEncBufs->phyInputYUVBuf2 - pstEncBufs->phyInputYUVBuf1;
            pstEncBufs->u64phyInputYUVBuf2End = pstEncBufs->phyInputYUVBuf1 + pstChnRes->stInputBufInfo.u32BufSize - 1;
            pstEncBufs->u32InputYUVBuf2Size =
                pstEncBufs->phyInputYUVBuf1 + pstChnRes->stInputBufInfo.u32BufSize - pstEncBufs->phyInputYUVBuf2;
        }
    }
    else if (REALTIME_FRAME_DATA == pstChnRes->stInputBufInfo.ePhylayoutType)
    {
        pstEncBufs->u32InputYUVBuf1Stride = ALIGN((MI_U32)pstChnRes->stInputBufInfo.u16Width,
                                                  pstChnRes->pstDevRes->astAlign[pstChnRes->eDevType].u32AlignBufW);
        if (E_MI_SYS_PIXEL_FRAME_YUV422_YUYV == pstChnRes->stInputBufInfo.ePixelFormat)
        {
            pstEncBufs->u32InputYUVBuf1Stride = pstEncBufs->u32InputYUVBuf1Stride * 2;
        }
        if (TRUE == pstChnRes->stDbgFsChnInfo.bSramInfo)
        {
            DBG_ERR(9456, "dev%u chn%u ePhylayoutType=%d,ePixelFormat=%d, InputYUVBuf1Stride=%d", pstDevRes->u32DevId,
                    pstChnRes->u32ChnId, pstChnRes->stInputBufInfo.ePhylayoutType, pstChnRes->stInputBufInfo.ePixelFormat,
                    pstEncBufs->u32InputYUVBuf1Stride);
        }

        if (pstInputTask->eRam == E_MI_SYS_SRAM)
        {
            u32YBufferSize = E_MI_SYS_PIXEL_FRAME_YUV422_YUYV == pstChnRes->stInputBufInfo.ePixelFormat
                                 ? pstInputTask->u32RamSize
                                 : pstInputTask->u32RamSize * 2 / 3;
            pstEncBufs->eInputMode = E_MHAL_VENC_INPUT_IMI;
            pstEncBufs->u32InputYUVBuf1Size = 0;
            pstEncBufs->u32InputYUVBuf2Size = 0;
            pstEncBufs->u32InputYUVBuf2Stride = 0;
            if (_MI_VENC_IMPL_IsAfterChipV4())
            {
                pstEncBufs->stImiInfo.eImiMode = E_MHAL_VENC_IMI_MODE_DYNAMIC;
                pstEncBufs->stImiInfo.stImiBuffer.u32Size =
                    pstOutputTask ? pstOutputTask->u32RamSize : pstInputTask->u32RamSize;
                pstEncBufs->phyInputYUVBuf1 = pstInputTask->phyRamAddr;
                pstEncBufs->phyInputYUVBuf2 = E_MI_SYS_PIXEL_FRAME_YUV422_YUYV == pstChnRes->stInputBufInfo.ePixelFormat
                                                  ? 0
                                                  : pstEncBufs->phyInputYUVBuf1 + u32YBufferSize;
                pstEncBufs->u32InputYUVBuf1Size = E_MI_SYS_PIXEL_FRAME_YUV422_YUYV == pstChnRes->stInputBufInfo.ePixelFormat
                                                      ? pstInputTask->u32RamSize
                                                      : pstInputTask->u32RamSize * 2 / 3;
                pstEncBufs->u32InputYUVBuf2Size = E_MI_SYS_PIXEL_FRAME_YUV422_YUYV == pstChnRes->stInputBufInfo.ePixelFormat
                                                      ? 0
                                                      : pstInputTask->u32RamSize / 3;
                if (TRUE == pstChnRes->stDbgFsChnInfo.bSramInfo)
                {
                    DBG_ERR(9491, "dev%u chn%u Chrome buffer=%lld, Luma Buffer=%lld, sramSize=%d\n", pstDevRes->u32DevId,
                            pstChnRes->u32ChnId, pstEncBufs->phyInputYUVBuf1, pstEncBufs->phyInputYUVBuf2,
                            pstInputTask->u32RamSize);
                }
            }
            else
            {
                pstEncBufs->phyInputYUVBuf1 = 0;
                pstEncBufs->phyInputYUVBuf2 = 0;
                pstEncBufs->stImiInfo.eImiMode = E_MHAL_VENC_IMI_MODE_STATIC;
            }
        }
        else if (pstInputTask->eRam == E_MI_SYS_DRAM)
        {
            DBG_ERR(9505, "dev%u chn%u not support realtime mode EMI\n", pstDevRes->u32DevId, pstChnRes->u32ChnId);
            pstChnRes->u32ProcDropInputPos = 41;
            goto DROP;
        }
        else
        {
            MI_VENC_BUG_ON(9512, 1);
        }
    }

    if (_MI_VENC_IMPL_IsJpegDevice(pstDevRes->u32DevId))
    {
        pstEncBufs->u8HskMode = pstInputTask->pastInputPortBufInfo[0]->u64SidebandMsg == ((((MI_U64)0xA0000000) << 32) | 1);
    }

    pstEncBufs->stInputCompressHeaderBuf[0].u64phyAddress = pstChnRes->stInputBufInfo.phyFbcTableAddr[0];
    pstEncBufs->stInputCompressHeaderBuf[0].u32Size = pstChnRes->stInputBufInfo.u32FbcTableSize[0];
    pstEncBufs->stInputCompressHeaderBuf[1].u64phyAddress = pstChnRes->stInputBufInfo.phyFbcTableAddr[1];
    pstEncBufs->stInputCompressHeaderBuf[1].u32Size = pstChnRes->stInputBufInfo.u32FbcTableSize[1];

    if (RINGBUF_FRAME_DATA == pstChnRes->stInputBufInfo.ePhylayoutType && pstChnRes->pstPrevChnRes)
    {
        pstEncBufs->u32InputYUVBuf1Stride = pstDevRes->u16SubChannelMaxStride;
        pstEncBufs->u32InputYUVBuf2Stride = pstDevRes->u16SubChannelMaxStride;
        pstEncBufs->u32InputYUVBuf1Size = pstEncBufs->u32InputYUVBuf1Stride * u32YuvBufHeight;
        pstEncBufs->u32InputYUVBuf2Size = pstEncBufs->u32InputYUVBuf1Size / 2;
    }

    if (pstOutBufForYuv)
    {
        if (pstChnRes->pstNextChnRes && pstChnRes->pstNextChnRes->eBindType == E_MI_SYS_BIND_TYPE_HW_RING)
        {
            if (!pstChnRes->pstPrevChnRes)
            {
                pstDevRes->u16SubChannelMaxStride = pstOutBufForYuv->stFrameData.u32Stride[0];
            }
            pstEncBufs->stOutputYuvBuf[0].u32Srtide = pstDevRes->u16SubChannelMaxStride;
            pstEncBufs->stOutputYuvBuf[1].u32Srtide = pstDevRes->u16SubChannelMaxStride;
        }
        else
        {
            pstEncBufs->stOutputYuvBuf[0].u32Srtide = pstOutBufForYuv->stFrameData.u32Stride[0];
            pstEncBufs->stOutputYuvBuf[1].u32Srtide = pstOutBufForYuv->stFrameData.u32Stride[1];
        }
        pstEncBufs->stOutputYuvBuf[0].u64phyAddress = pstOutBufForYuv->stFrameData.phyAddr[0];
        pstEncBufs->stOutputYuvBuf[0].pVirtualAddress = pstOutBufForYuv->stFrameData.pVirAddr[0];
        pstEncBufs->stOutputYuvBuf[0].u32Size = pstOutBufForYuv->stFrameData.phyAddr[1] - pstOutBufForYuv->stFrameData.phyAddr[0];
        pstEncBufs->stOutputYuvBuf[1].u64phyAddress = pstOutBufForYuv->stFrameData.phyAddr[1];
        pstEncBufs->stOutputYuvBuf[1].pVirtualAddress = pstOutBufForYuv->stFrameData.pVirAddr[1];
        pstEncBufs->stOutputYuvBuf[1].u32Size = pstOutBufForYuv->stFrameData.phyAddr[0] + pstOutBufForYuv->stFrameData.u32BufSize
                                                - pstOutBufForYuv->stFrameData.phyAddr[1];
    }
    else
    {
        pstDevRes->u16SubChannelMaxStride = 0;
    }

    if (pstTaskInfo->bOutputEs)
    {
        pstEncBufs->bRequestI = pstChnRes->bRequestIdr;
        pstChnRes->bRequestIdr = FALSE;
        pstChnRes->bRequestIdrInstant = FALSE;
        pstEncBufs->bForceSkip = pstChnRes->bForceSkip;
        pstChnRes->bForceSkip = FALSE;
    }

    if (pstChnRes->eInputFormat != pstChnRes->stInputBufInfo.ePixelFormat)
    {
        if (_MI_VENC_IMPL_IsH26xDevice(pstDevRes->u32DevId))
        {
            DBG_ERR(9593, "dev%u chn%u yuv format(%d) not support\n", pstDevRes->u32DevId, pstChnRes->u32ChnId,
                    pstChnRes->stInputBufInfo.ePixelFormat);
            pstChnRes->u32ProcDropInputPos = 42;
            goto DROP;
        }
        pstChnRes->eInputFormat = pstChnRes->stInputBufInfo.ePixelFormat;
        _MI_VENC_IMPL_SetInputPortBufExtConf(pstChnRes);
        pstChnRes->bSetConfig = TRUE;
        pstChnRes->bSetVeAttr = TRUE;
    }

    if (pstChnRes->eInputCompressMode != pstChnRes->stInputBufInfo.eCompressMode)
    {
        pstChnRes->eInputCompressMode = pstChnRes->stInputBufInfo.eCompressMode;
        pstChnRes->bSetConfig = TRUE;
        pstChnRes->bSetInputCompressMode = TRUE;
    }

    s32Ret = _MI_VENC_IMPL_DumpInputBuf(pstChnRes);
    if (MI_SUCCESS != s32Ret)
    {
        DBG_ERR(9611, "dev%u chn%u _MI_VENC_DumpInputBuf err:0x%x\n", pstDevRes->u32DevId, u32ChnId, s32Ret);
        pstChnRes->u32ProcDropInputPos = 43;
        goto DROP;
    }

    s32Ret = _MI_VENC_IMPL_SetDynamicAttr(pstChnRes);
    if (MI_ERR_VENC_BUSY == s32Ret)
    {
        pstChnRes->u32ProcRewindFrameType = 4;
        goto REWIND;
    }

    if ((pstChnRes->stChnAttr.stRcAttr.eRcMode == E_MI_VENC_RC_MODE_H264UBR
         || pstChnRes->stChnAttr.stRcAttr.eRcMode == E_MI_VENC_RC_MODE_H265UBR)
        && TRUE == pstTaskInfo->bOutputEs)
    {
        _MI_VENC_IMPL_UpdateUbrParam(pstChnRes, pstEncBufs);
    }

    if (pstTaskInfo->bOutputEs)
    {
        mi_venc_RecSwStart(&pstChnRes->pstDevRes->stFps, 0);
        mi_venc_RecSwEnd(&pstChnRes->pstDevRes->stFps, 0, 0);
    }
    pstChnRes->u32CustMapEnCnt++;

    _MI_VENC_IMPL_AllocateRgnCmdq(pstChnRes, TRUE);
    if (((pstMHALCMDQ && !_MI_VENC_IMPL_IsH26xDevice(pstDevRes->u32DevId))
         || (pstChnRes->pstRgnMemCmdq && _MI_VENC_IMPL_IsH26xDevice(pstDevRes->u32DevId)))
        && g_eCurrChipIdx > E_MI_SYS_CHIP_IDX_P3 && pstDevRes->astExtraCaps[pstChnRes->eDevType].bGopSupport)
    {
        MI_U32 u32StretchWidth, u32StretchHeight;
        MHAL_CMDQ_CmdqInterface_t *pstRgnCmdq;
        mi_rgn_ProcessCmdInfo_t stRgnCmd;
        mi_rgn_PathContext_t stRgnPathCtx = {0};

        memset(&stRgnCmd, 0, sizeof(stRgnCmd));
        stRgnCmd.stChnPortAttr.bEnable = TRUE;
        stRgnCmd.stChnPortAttr.bForceUpdate = TRUE;
        u32StretchWidth = pstChnRes->stInputBufInfo.u16Width;
        u32StretchHeight = pstChnRes->stInputBufInfo.u16Height;
        if (_MI_VENC_IMPL_IsJpegDevice(pstDevRes->u32DevId))
        {
            pstRgnCmdq = pstMHALCMDQ;
            if (pstChnRes->stInputBufInfo.ePixelFormat == E_MI_SYS_PIXEL_FRAME_YUV_SEMIPLANAR_420)
            {
                u32StretchWidth = ALIGN(u32StretchWidth, 16);
                u32StretchHeight = ALIGN(u32StretchHeight, 16);
            }
            else
            {
                u32StretchWidth = ALIGN(u32StretchWidth, 8);
                u32StretchHeight = ALIGN(u32StretchHeight, 8);
            }
        }
        else
        {
            pstChnRes->pstRgnMemCmdq->MHAL_CMDQ_MemCmdqAbortBuf(pstChnRes->pstRgnMemCmdq);
            pstRgnCmdq = pstChnRes->pstRgnMemCmdq;
        }
        if (_MI_VENC_IMPL_IsJpegDevice(pstDevRes->u32DevId))
        {
            stRgnCmd.stChnPortAttr.enType = E_MI_RGN_SRC_TYPE_JPE;
        }
        else
        {
            stRgnCmd.stChnPortAttr.enType = E_MI_RGN_SRC_TYPE_VENC;
        }
        stRgnCmd.stChnPortAttr.stWindowPoint.u32X = 0;
        stRgnCmd.stChnPortAttr.stWindowPoint.u32Y = 0;
        stRgnCmd.stChnPortAttr.stWindowSize.u32Width = u32StretchWidth;
        stRgnCmd.stChnPortAttr.stWindowSize.u32Height = u32StretchHeight;
        stRgnCmd.stChnPortAttr.stScreenSize.u32Width = u32StretchWidth;
        stRgnCmd.stChnPortAttr.stScreenSize.u32Height = u32StretchHeight;
        stRgnCmd.stChnPortAttr.enGopEncMode = _MI_VENC_IMPL_GetGopEncMode(pstChnRes);
        stRgnCmd.stChnPortAttr.s32ProcessSourceId = _MI_VENC_IMPL_GetRgnSrcId(pstDevRes);
        stRgnCmd.stChnPort.eModId = E_MI_MODULE_ID_VENC;
        stRgnCmd.stChnPort.s32DevId = pstDevRes->u32DevId;
        stRgnCmd.stChnPort.s32ChnId = pstChnRes->u32ChnId;
        stRgnCmd.stChnPort.s32PortId = 0;
        stRgnPathCtx.pTask = pstInputTask;
        s32Ret = mi_rgn_Process(&stRgnCmd, pstRgnCmdq, &stRgnPathCtx);
        if (s32Ret != MI_SUCCESS)
        {
            DBG_ERR(9716, "mi_rgn_Process failed.\n");
        }
        else
        {
            bCallRgnProcess = TRUE;
        }
        if (_MI_VENC_IMPL_IsH26xDevice(pstDevRes->u32DevId))
        {
            pstEncBufs->pCmdQ = pstChnRes->pstRgnMemCmdq;
        }
    }

    pstTaskInfo->u32HasEncodeSize = 0;
    pstTaskInfo->stNextFreeSpace.u64Pts = pstChnRes->stInputBufInfo.u64Pts;
    pstTaskInfo->stNextFreeSpace.u64SeqNum = pstChnRes->u64SeqNum;
    pstTaskInfo->stNextFreeSpace.u64ExtFlags = 0;
    pstTaskInfo->stNextFreeSpace.u64ExtFlags |= (pstChnRes->stChnAttr.stVeAttr.eType << 1);
    pstTaskInfo->stNextFreeSpace.bEndOfStream = pstChnRes->stInputBufInfo.bEndOfStream;
    pstTaskInfo->stNextFreeSpace.u32Gradient = pstEncBufs->u32Gradient;
    pstTaskInfo->stNextFreeSpace.u32ChnId = pstChnRes->u32ChnId;
    pstTaskInfo->phyInputYUVBuf1 = pstEncBufs->phyInputYUVBuf1;
    pstTaskInfo->u32InputYUVSize = pstChnRes->stInputBufInfo.u32BufSize;
    pstTaskInfo->eBufState = E_MI_VENC_BUFSTATE_ENCODE;
    _MI_VENC_IMPL_AddTaskInfo(pstChnRes, pstTaskInfo);

    CamOsTimerInit(&pstTaskInfo->monitor_timer);
    CamOsTimerAdd(&pstTaskInfo->monitor_timer, 60, (void *)pstDevRes, _MI_VENC_IMPL_WorkerThreadTimeoutMonitor);

    if (!pstChnRes->bStreamOn)
    {
        if (pstTaskInfo)
        {
            CamOsTimerDeleteSync(&pstTaskInfo->monitor_timer);
        }
        pstChnRes->u32ProcDropInputPos = 45;
        goto DROP;
    }

    s32Ret = _MI_VENC_IMPL_MhalVencEncodeOneFrame(pstChnRes, pstEncBufs);
    if (MI_SUCCESS != s32Ret)
    {
        if (pstTaskInfo)
        {
            CamOsTimerDeleteSync(&pstTaskInfo->monitor_timer);
        }
        DBG_ERR(9793, "dev%u chn%u EncodeOneFrame s32Ret:0x%x\n", pstDevRes->u32DevId, u32ChnId, s32Ret);
        if (E_MHAL_ERR_BUSY == s32Ret)
        {
            pstChnRes->u32ProcRewindFrameType = 5;
            goto REWIND;
        }
        pstChnRes->u32ProcDropInputPos = 44;
        goto DROP;
    }

    _MI_VENC_IMPL_SetDevStreamIdx(pstChnRes);
    _MI_VENC_IMPL_EncodeTimeRecordStart(pstTaskInfo);

    if (pstDevRes->bHasReset)
    {
        CamOsGetMonotonicTime(&pstDevRes->stResetTimeEnd);
        pstDevRes->u32LastResetTime = CamOsTimeDiff(&pstDevRes->stResetTimeStart, &pstDevRes->stResetTimeEnd, CAM_OS_TIME_DIFF_MS);
        pstDevRes->bHasReset = FALSE;
    }

    CamOsGetMonotonicTime(&pstTaskInfo->stEnqueTime);
    CamOsAtomicIncReturn(&pstChnRes->stAtomTaskCnt);
    CamOsAtomicIncReturn(&pstDevRes->stAtomTaskCnt);

    if (!pstChnRes->bNextFreehtmpRingPoolHandle && pstChnRes->htmpRingPoolHandle)
    {
        pstChnRes->ref_cnt++;
    }
    if (pstChnRes->u32ReceiveFrameCnt)
    {
        pstChnRes->u32ReceiveFrameCnt--;
    }
    pstChnRes->u32InFrameCnt++;
    pstChnRes->eInstanceStatus = E_MHAL_VENC_TASK_IDLE;
    eTaskStatus = E_MI_SYS_TASK_RUNING;

EXIT:
    CamOsRtMutexUnlock(&pstChnRes->stRtMutexLock);
    if (pstDevRes)
    {
        CamOsRtMutexUnlock(&pstDevRes->stRtMutexLock);
    }
    if (pstEncBufs)
    {
        CamOsMemRelease(pstEncBufs);
    }

    MI_VENC_FLOW_STAT_END(pstChnRes, E_MI_VENC_FLOW_ID_ENQUEUE);
    MI_VENC_FLOW_STAT_START(pstChnRes, E_MI_VENC_FLOW_ID_ENQUEUE_TO_BARRIER);

    return eTaskStatus;

DROP:
    if (bNeedCancelRecord && pstTaskInfo->bOutputEs)
    {
        s32Ret = mi_sys_RingPool_CancelUnFinishedTailRecord(pstTaskInfo->handle, &pstTaskInfo->stNextFreeSpace, FALSE, FALSE);
        if (s32Ret != MI_SUCCESS)
        {
            DBG_ERR(9877, "dev%u chn%u CannelTailRecord ret=%d\n", pstDevRes->u32DevId, u32ChnId, s32Ret);
            MI_VENC_BUG_ON(9878, 1);
        }
    }

    for (index = 0; index < VENC_CUST_MAP_NUM; index++)
    {
        if (TRUE == pstChnRes->stCustMap[index].bAvailable && CamOsAtomicRead(&pstChnRes->stCustMap[index].u32RefCnt) > 0)
        {
            CamOsAtomicDecReturn(&pstChnRes->stCustMap[index].u32RefCnt);
            pstChnRes->bSetCusMap = FALSE;
            CamOsConditionWakeUpAll(&pstChnRes->CustMapWaitqueue);
            break;
        }
    }

    _MI_VENC_IMPL_PutTaskInfo(pstChnRes, pstTaskInfo);
    if (TRUE == pstChnRes->stDbgFsChnInfo.bDropOutputTask)
    {
        _MI_VENC_IMPL_ReleaseRingPoolRecords(pstChnRes);
    }
    if (bCallRgnProcess)
    {
        _MI_VENC_IMPL_RgnNotifyFrameDone(pstChnRes, pstInputTask);
    }
    _MI_VENC_IMPL_AllocateRgnCmdq(pstChnRes, FALSE);
    pstChnRes->u32InDropCnt++;
    eTaskStatus = E_MI_SYS_TASK_DROP;
    goto EXIT;

REWIND:
    if (pstTaskInfo->bOutputEs)
    {
        s32Ret = mi_sys_RingPool_CancelUnFinishedTailRecord(pstTaskInfo->handle, &pstTaskInfo->stNextFreeSpace, FALSE, FALSE);
        if (s32Ret != MI_SUCCESS)
        {
            DBG_ERR(9924, "dev%u chn%u CannelTailRecord ret=%d\n", pstDevRes->u32DevId, u32ChnId, s32Ret);
            MI_VENC_BUG_ON(9925, 1);
        }
    }
    _MI_VENC_IMPL_PutTaskInfo(pstChnRes, pstTaskInfo);
    if (bCallRgnProcess)
    {
        _MI_VENC_IMPL_RgnNotifyFrameDone(pstChnRes, pstInputTask);
    }
    _MI_VENC_IMPL_AllocateRgnCmdq(pstChnRes, FALSE);
    pstDevRes->eSubStreamIdx = E_MI_VENC_SUB_STREAM_IDLE;
    pstChnRes->u32InBlockCnt++;
    eTaskStatus = E_MI_SYS_TASK_RETRY_LATER;
    goto EXIT;
}

static MI_S32 _MI_VENC_IMPL_BarrierInputTask(MHAL_CMDQ_CmdqInterface_t *pstMHALCMDQ,
                                             mi_sys_ChnInputTaskInfo_t *pstInputTask,
                                             mi_sys_ChnOutputTaskInfo_t *pstOutputTask, void *pUsrData)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_VENC_IMPL_ChnRes_t *pstChnRes;
    MI_VENC_IMPL_DevRes_t *pstDevRes = (MI_VENC_IMPL_DevRes_t *)pUsrData;
    MI_S32 s32ChnTaskCnt;
    MI_U32 u32ChnId = pstInputTask->u32ChnId;

    VENC_CHECK_DEV(9960, pstDevRes->u32DevId);
    VENC_CHECK_CHN_ID(9961, u32ChnId);

    pstChnRes = _MI_VENC_IMPL_GetChnResHandle(pstDevRes->u32DevId, u32ChnId);
    if (!pstChnRes || !pstChnRes->bCreate)
    {
        DBG_WRN(9966, "dev%u chn%u is not created.\n", pstDevRes->u32DevId, u32ChnId);
        return E_MI_ERR_FAILED;
    }
    MI_VENC_BUG_ON(9969, pstChnRes->pstDevRes != pstDevRes);

    MI_VENC_FLOW_STAT_END(pstChnRes, E_MI_VENC_FLOW_ID_ENQUEUE_TO_BARRIER);
    MI_VENC_FLOW_STAT_AUTO(pstChnRes, E_MI_VENC_FLOW_ID_BARRIER_TO_BARRIER);
    MI_VENC_FLOW_STAT_START(pstChnRes, E_MI_VENC_FLOW_ID_BARRIER);

    if (pstDevRes)
    {
        CamOsRtMutexLock(&pstDevRes->stRtMutexLock);
    }
    CamOsRtMutexLock(&pstChnRes->stRtMutexLock);

    if (TRUE != pstChnRes->bStart)
    {
        DBG_ERR(9982, "dev%u chn%u stop\n", pstDevRes->u32DevId, pstChnRes->u32ChnId);
        s32Ret = E_MI_ERR_CHN_NOT_STARTED;
        goto EXIT;
    }

    MI_VENC_BUG_ON(9987, (pstDevRes->stDevPassRes.bRejectCmdq != FALSE) != (pstMHALCMDQ == NULL));

    s32ChnTaskCnt = CamOsAtomicRead(&pstChnRes->stAtomTaskCnt);
    if (s32ChnTaskCnt == 0 || s32ChnTaskCnt > pstChnRes->u8MaxTaskCnt)
    {
        DBG_ERR(9993, "dev%u chn%u s32ChnTaskCnt[%u] is wrong, please check\n", pstDevRes->u32DevId, u32ChnId, s32ChnTaskCnt);
        s32Ret = E_MI_ERR_FAILED;
        goto EXIT;
    }

    if (_MI_VENC_IMPL_IsAfterChipV3())
    {
        _MI_VENC_IMPL_MhalVencBarrierOneFrame(pstChnRes, pstMHALCMDQ);
    }

EXIT:
    CamOsRtMutexUnlock(&pstChnRes->stRtMutexLock);
    if (pstDevRes)
    {
        CamOsRtMutexUnlock(&pstDevRes->stRtMutexLock);
    }

    MI_VENC_FLOW_STAT_END(pstChnRes, E_MI_VENC_FLOW_ID_BARRIER);
    MI_VENC_FLOW_STAT_START(pstChnRes, E_MI_VENC_FLOW_ID_BARRIER_TO_CHECK);

    return s32Ret;
}

static mi_sys_TaskStatus_e _MI_VENC_IMPL_CheckInputTaskStatus(MHAL_CMDQ_CmdqInterface_t *pstMHALCMDQ,
                                                              mi_sys_ChnInputTaskInfo_t *pstInputTask,
                                                              MI_U32 u32MillsecAfterTaskEnqueued, void *pUsrData)
{
    mi_sys_TaskStatus_e eTaskStatus;
    MI_S32 s32Ret;
    MI_U32 u32ChnId = pstInputTask->u32ChnId;
    MI_VENC_IMPL_ChnRes_t *pstChnRes;
    MI_VENC_IMPL_DevRes_t *pstDevRes = (MI_VENC_IMPL_DevRes_t *)pUsrData;
    MI_U32 u32InputTaskTimeOutMS;
    MI_VENC_IMPL_TaskInfo_t *pstTaskInfo;
    CamOsTimespec_t stCheckTime;
    MI_U32 u32RunningMillsec;
    MI_U32 u32SmoothTimeoutMS;

    if (pstDevRes->u32DevId >= E_MI_VENC_DEV_ID_MAX || u32ChnId >= VENC_MAX_CHN_NUM)
    {
        DBG_ERR(10036, "invalid dev%u chn%u\n", pstDevRes->u32DevId, u32ChnId);
        MI_VENC_BUG_ON(10037, 1);
    }

    pstChnRes = _MI_VENC_IMPL_GetChnResHandle(pstDevRes->u32DevId, u32ChnId);
    if (!pstChnRes || !pstChnRes->bCreate)
    {
        DBG_WRN(10043, "dev%u chn%u is not created.\n", pstDevRes->u32DevId, u32ChnId);
        return E_MI_SYS_TASK_DROP;
    }
    MI_VENC_BUG_ON(10046, pstChnRes->pstDevRes != pstDevRes);

    MI_VENC_FLOW_STAT_END(pstChnRes, E_MI_VENC_FLOW_ID_BARRIER_TO_CHECK);
    MI_VENC_FLOW_STAT_AUTO(pstChnRes, E_MI_VENC_FLOW_ID_CHECK_TO_CHECK);
    MI_VENC_FLOW_STAT_START(pstChnRes, E_MI_VENC_FLOW_ID_CHECK);

    if (pstDevRes)
    {
        CamOsRtMutexLock(&pstDevRes->stRtMutexLock);
    }
    CamOsRtMutexLock(&pstChnRes->stRtMutexLock);

    pstTaskInfo = CAM_OS_LIST_EMPTY(&pstChnRes->list_head_task_info)
                      ? NULL
                      : CAM_OS_LIST_FIRST_ENTRY(&pstChnRes->list_head_task_info, MI_VENC_IMPL_TaskInfo_t, list_entry_task_info);

    if (TRUE != pstChnRes->bStart)
    {
        goto DROP;
    }

    if (TRUE == pstDevRes->bEnableCacheTask && !CAM_OS_LIST_EMPTY(&pstDevRes->list_head_cache_input_task))
    {
        MI_VENC_IMPL_CacheInputTask_t *pstCacheInputTask;

        CAM_OS_LIST_FOR_EACH_ENTRY(pstCacheInputTask, &pstDevRes->list_head_cache_input_task, list_head_node_of_cache_input_task)
        {
            if (pstCacheInputTask->pstInputTask == pstInputTask && pstCacheInputTask->pstMHALCMDQ == pstMHALCMDQ
                && pstCacheInputTask->pUsrData == pUsrData)
            {
                eTaskStatus = E_MI_SYS_TASK_RUNING;
                goto EXIT;
            }
        }
    }

    if (!pstTaskInfo)
    {
        goto DROP;
    }

    if (pstDevRes->bDevHangHandshakeWithVdec)
    {
        DBG_WRN(10085, "pre reset\n");
        CamOsRtMutexUnlock(&pstChnRes->stRtMutexLock);
        if (pstDevRes)
        {
            CamOsRtMutexUnlock(&pstDevRes->stRtMutexLock);
        }
        _MI_VENC_IMPL_PreResetCodec(pstDevRes);
        if (pstDevRes)
        {
            CamOsRtMutexLock(&pstDevRes->stRtMutexLock);
        }
        CamOsRtMutexLock(&pstChnRes->stRtMutexLock);
    }

    if (pstDevRes->bWaitVCodecPreReset)
    {
        goto RUNNING;
    }

    if (_MI_VENC_IMPL_IsMiTimeout(pstDevRes) || _MI_VENC_IMPL_IsJpegTimeout(pstDevRes))
    {
        DBG_WRN(10102, "dev%u chn%u drop frame\n", pstDevRes->u32DevId, u32ChnId);
        goto DROP;
    }

    u32InputTaskTimeOutMS = _MI_VENC_IMPL_IsH26xDevice(pstDevRes->u32DevId) ? 1000 : 500;
    u32SmoothTimeoutMS = _MI_VENC_IMPL_GetSmoothEncodeTime(pstTaskInfo);
    u32SmoothTimeoutMS = u32SmoothTimeoutMS ? u32SmoothTimeoutMS * 2 : u32InputTaskTimeOutMS;

    CamOsGetMonotonicTime(&stCheckTime);
    u32RunningMillsec = CamOsTimeDiff(&pstTaskInfo->stEnqueTime, &stCheckTime, CAM_OS_TIME_DIFF_MS);
    u32RunningMillsec = (u32RunningMillsec < u32MillsecAfterTaskEnqueued) ? u32RunningMillsec : u32MillsecAfterTaskEnqueued;

    s32Ret = _MI_VENC_IMPL_MhalVencCheckInstanceStatus(pstChnRes, &pstChnRes->eInstanceStatus);
    if (MI_SUCCESS == s32Ret)
    {
        switch (pstChnRes->eInstanceStatus)
        {
            case E_MHAL_VENC_TASK_IDLE:
                goto RUNNING;

            case E_MHAL_VENC_TASK_DONE:
                if (E_MI_VENC_BUFSTATE_BUF_OVERRIDE == pstTaskInfo->eBufState)
                {
                    goto CANCEL;
                }

                _MI_VENC_IMPL_UpdateForceResetFrameCount(pstChnRes);
                if (_MI_VENC_IMPL_NeedForceReset(pstChnRes))
                {
                    if (_MI_VENC_IMPL_IsAfterChipV3() && _MI_VENC_IMPL_IsH26xDevice(pstDevRes->u32DevId))
                    {
                        if (g_stMiVencModParam.mi_timeout_reset && !_MI_VENC_IMPL_IsMiTimeout(pstDevRes))
                        {
                            CamOsRtMutexUnlock(&pstChnRes->stRtMutexLock);
                            if (pstDevRes)
                            {
                                CamOsRtMutexUnlock(&pstDevRes->stRtMutexLock);
                            }
                            _MI_VENC_IMPL_PreResetCodec(pstDevRes);
                            if (pstDevRes)
                            {
                                CamOsRtMutexLock(&pstDevRes->stRtMutexLock);
                            }
                            CamOsRtMutexLock(&pstChnRes->stRtMutexLock);
                            pstDevRes->bWaitBigReset = TRUE;
                            pstDevRes->u32BigResetCount++;
                            CamOsGetMonotonicTime(&pstDevRes->stResetTimeStart);
                            if (!pstDevRes->bWaitVCodecPreReset)
                            {
                                goto DONE;
                            }
                        }
                        goto RUNNING;
                    }
                    else if (!_MI_VENC_IMPL_IsH26xDevice(pstDevRes->u32DevId))
                    {
                        if (g_stMiVencModParam.jpeg_timeout_reset)
                        {
                            _MI_VENC_IMPL_MhalVencEncodeCancel(pstChnRes);
                            pstDevRes->u32BigResetCount++;
                            CamOsGetMonotonicTime(&pstDevRes->stResetTimeStart);
                        }
                        goto RUNNING;
                    }
                }
                goto DONE;

            case E_MHAL_VENC_TASK_BUSY:
                if ((u32RunningMillsec >= max(u32InputTaskTimeOutMS, u32SmoothTimeoutMS)
                     && NORMAL_FRAME_DATA == pstChnRes->stInputBufInfo.ePhylayoutType)
                    || u32RunningMillsec >= max(max(u32InputTaskTimeOutMS, u32SmoothTimeoutMS),
                                                pstChnRes->stFrcStat.stFrmRate.u32Den * 10000
                                                    / pstChnRes->stFrcStat.stFrmRate.u32Num)
                    || _MI_VENC_IMPL_NeedForceReset(pstChnRes))
                {
                    DBG_WRN(10188,
                            "dev%u chn%u process data[%u] exceed timeout MillsecAfterTaskEnqueued[%u, %u, %u, %u] status:%u\n",
                            pstDevRes->u32DevId, u32ChnId, pstChnRes->stInputBufInfo.ePhylayoutType, u32RunningMillsec,
                            u32MillsecAfterTaskEnqueued, u32InputTaskTimeOutMS, u32SmoothTimeoutMS, pstChnRes->eInstanceStatus);

                    _MI_VENC_IMPL_UpdateForceResetFrameCount(pstChnRes);
                    if (_MI_VENC_IMPL_IsChipV6())
                    {
                        pstDevRes->bBigResetForSubStream = TRUE;
                    }

                    if (_MI_VENC_IMPL_IsAfterChipV3() && _MI_VENC_IMPL_IsH26xDevice(pstDevRes->u32DevId))
                    {
                        if ((g_stMiVencModParam.mi_timeout_reset || pstChnRes->bStopping)
                            && !_MI_VENC_IMPL_IsMiTimeout(pstDevRes))
                        {
                            CamOsRtMutexUnlock(&pstChnRes->stRtMutexLock);
                            if (pstDevRes)
                            {
                                CamOsRtMutexUnlock(&pstDevRes->stRtMutexLock);
                            }
                            _MI_VENC_IMPL_PreResetCodec(pstDevRes);
                            if (pstDevRes)
                            {
                                CamOsRtMutexLock(&pstDevRes->stRtMutexLock);
                            }
                            CamOsRtMutexLock(&pstChnRes->stRtMutexLock);
                            pstDevRes->bWaitBigReset = TRUE;
                            pstDevRes->u32BigResetCount++;
                            CamOsGetMonotonicTime(&pstDevRes->stResetTimeStart);
                            if (!pstDevRes->bWaitVCodecPreReset)
                            {
                                goto RECOVER;
                            }
                        }
                        goto RUNNING;
                    }
                    else if (!_MI_VENC_IMPL_IsH26xDevice(pstDevRes->u32DevId))
                    {
                        if (g_stMiVencModParam.jpeg_timeout_reset)
                        {
                            _MI_VENC_IMPL_MhalVencEncodeCancel(pstChnRes);
                            pstDevRes->u32BigResetCount++;
                            CamOsGetMonotonicTime(&pstDevRes->stResetTimeStart);
                        }
                        goto RUNNING;
                    }
                    goto RECOVER;
                }
                goto RUNNING;

            case E_MHAL_VENC_TASK_HW_TIMEOUT:
                DBG_WRN(10259, "dev%u chn%u process data[%u] exceed timeout MillsecAfterTaskEnqueued[%u, %u, %u, %u]\n",
                        pstDevRes->u32DevId, u32ChnId, pstChnRes->stInputBufInfo.ePhylayoutType, u32RunningMillsec,
                        u32MillsecAfterTaskEnqueued, u32InputTaskTimeOutMS, u32SmoothTimeoutMS);
                if (!_MI_VENC_IMPL_IsH26xDevice(pstDevRes->u32DevId))
                {
                    if (g_stMiVencModParam.jpeg_timeout_reset)
                    {
                        _MI_VENC_IMPL_MhalVencEncodeCancel(pstChnRes);
                    }
                    goto RUNNING;
                }
                goto RECOVER;

            case E_MHAL_VENC_TASK_DROP:
                _MI_VENC_IMPL_MhalVencEncodeCancel(pstChnRes);
                goto DROP;

            default:
                DBG_ERR(10290, "dev%u chn%u CheckInstanceStatus[%u]\n", pstDevRes->u32DevId, u32ChnId,
                        pstChnRes->eInstanceStatus);
                goto DROP;
        }
    }
    else
    {
        DBG_ERR(10300, "dev%u chn%u CheckInstanceStatus err:0x%x\n", pstDevRes->u32DevId, u32ChnId, s32Ret);
        goto DROP;
    }

RECOVER:
    if (!g_stDbgFsInfo[pstDevRes->u32DevId].s32EnableRecover)
    {
        DBG_WRN(10308, "dev%u chn%u wait process done MillsecAfterTaskEnqueued[%u, %u]\n", pstDevRes->u32DevId, u32ChnId,
                u32RunningMillsec, u32MillsecAfterTaskEnqueued);
        goto RUNNING;
    }

    if (g_stDbgFsInfo[pstDevRes->u32DevId].s32EnableRunShellScriptWhenHang)
    {
        char szShellScriptAbsolutePath[128] = {0};
        char *argv[] = {"/bin/sh", "-c", szShellScriptAbsolutePath, NULL};
        char *envp[] = {"HOME=/", "PATH=/sbin:/usr/sbin:/bin:/usr/bin", "LD_LIBRARY_PATH=/lib", NULL};

        memcpy(szShellScriptAbsolutePath, g_stDbgFsInfo[pstDevRes->u32DevId].szShellScriptAbsolutePath,
               strlen(g_stDbgFsInfo[pstDevRes->u32DevId].szShellScriptAbsolutePath) + 1);
        s32Ret = call_usermodehelper(argv[0], argv, envp, UMH_WAIT_PROC);
    }

    pstTaskInfo->eBufState = E_MI_VENC_BUFSTATE_RECOVER;
    goto CANCEL;

DROP:
    if (!pstTaskInfo)
    {
        eTaskStatus = E_MI_SYS_TASK_DROP;
        goto EXIT;
    }
    pstTaskInfo->eBufState = E_MI_VENC_BUFSTATE_DROP;

CANCEL:
    if (pstTaskInfo->bOutputEs)
    {
        s32Ret = mi_sys_RingPool_CancelUnFinishedTailRecord(pstTaskInfo->handle, &pstTaskInfo->stNextFreeSpace, FALSE, FALSE);
        if (MI_SUCCESS != s32Ret)
        {
            DBG_ERR(10337, "dev%u chn%u CannelTailRecord ret=%d\n", pstDevRes->u32DevId, u32ChnId, s32Ret);
            MI_VENC_BUG_ON(10338, 1);
        }
    }

    if (pstChnRes->stDbgFsChnInfo.s32DumpOut > 0)
    {
        MI_VENC_IMPL_BufFullRecord_t *pstRecord;
        MI_VENC_IMPL_BufFullRecord_t *pstTmpRecord;

        CAM_OS_LIST_FOR_EACH_ENTRY_SAFE(pstRecord, pstTmpRecord, &pstChnRes->list_head_record_buf_full, list_entry_record_buf_full)
        {
            CAM_OS_LIST_DEL_INIT(&pstRecord->list_entry_record_buf_full);
            CamOsMemRelease(pstRecord);
        }
    }
    eTaskStatus = E_MI_SYS_TASK_DROP;
    goto EXIT;

RUNNING:
    CamOsTimerModify(&pstTaskInfo->monitor_timer, 10);
    eTaskStatus = E_MI_SYS_TASK_RUNING;
    goto EXIT;

DONE:
    pstTaskInfo->eBufState = E_MI_VENC_BUFSTATE_DONE;
    eTaskStatus = E_MI_SYS_TASK_DONE;

EXIT:
    CamOsRtMutexUnlock(&pstChnRes->stRtMutexLock);
    if (pstDevRes)
    {
        CamOsRtMutexUnlock(&pstDevRes->stRtMutexLock);
    }

    MI_VENC_FLOW_STAT_END(pstChnRes, E_MI_VENC_FLOW_ID_CHECK);
    MI_VENC_FLOW_STAT_START(pstChnRes, E_MI_VENC_FLOW_ID_CHECK_TO_DEQUEUE);

    return eTaskStatus;
}

static mi_sys_TaskStatus_e _MI_VENC_IMPL_DequeueInputTask(MHAL_CMDQ_CmdqInterface_t *pstMHALCMDQ,
                                                          mi_sys_ChnInputTaskInfo_t *pstInputTask, void *pUsrData)
{
    mi_sys_TaskStatus_e eTaskStatus = E_MI_SYS_TASK_DONE;
    MI_S32 s32Ret;
    MI_U32 u32ChnId;
    MI_VENC_IMPL_ChnRes_t *pstChnRes;
    MI_VENC_IMPL_DevRes_t *pstDevRes = (MI_VENC_IMPL_DevRes_t *)pUsrData;
    MHAL_VENC_EncResult_t stEncResult;
    MI_VENC_IMPL_TaskInfo_t *pstTaskInfo = NULL;
    MI_S32 s32DevTaskCnt;
    MI_U32 index;

    MI_VENC_BUG_ON(10391, !pstInputTask);

    u32ChnId = pstInputTask->u32ChnId;
    if (pstDevRes->u32DevId >= E_MI_VENC_DEV_ID_MAX || u32ChnId >= VENC_MAX_CHN_NUM)
    {
        DBG_ERR(10398, "invalid dev%u chn%u\n", pstDevRes->u32DevId, u32ChnId);
        MI_VENC_BUG_ON(10399, 1);
    }

    pstChnRes = _MI_VENC_IMPL_GetChnResHandle(pstDevRes->u32DevId, u32ChnId);
    if (!pstChnRes || !pstChnRes->bCreate)
    {
        DBG_WRN(10405, "dev%u chn%u is not created.\n", pstDevRes->u32DevId, u32ChnId);
        return E_MI_SYS_TASK_DROP;
    }
    MI_VENC_BUG_ON(10408, pstChnRes->pstDevRes != pstDevRes);

    MI_VENC_FLOW_STAT_END(pstChnRes, E_MI_VENC_FLOW_ID_CHECK_TO_DEQUEUE);
    MI_VENC_FLOW_STAT_AUTO(pstChnRes, E_MI_VENC_FLOW_ID_DEQUEUE_TO_DEQUEUE);
    MI_VENC_FLOW_STAT_START(pstChnRes, E_MI_VENC_FLOW_ID_DEQUEUE);

    if (pstDevRes)
    {
        CamOsRtMutexLock(&pstDevRes->stRtMutexLock);
    }
    CamOsRtMutexLock(&pstChnRes->stRtMutexLock);

    if (!CAM_OS_LIST_EMPTY(&pstChnRes->list_head_task_info))
    {
        pstTaskInfo = CAM_OS_LIST_FIRST_ENTRY(&pstChnRes->list_head_task_info, MI_VENC_IMPL_TaskInfo_t, list_entry_task_info);
    }

    if (TRUE != pstChnRes->bStart || !pstTaskInfo)
    {
        pstChnRes->u32ProcDropOutputPos = 1;
        goto DROP;
    }

    s32Ret = _MI_VENC_IMPL_TransSysInputTaskToCommonBufferInfo(pstInputTask, &pstChnRes->stInputBufInfo, pstChnRes);
    if (MI_SUCCESS != s32Ret)
    {
        DBG_ERR(10428, "dev%u chn%u _MI_VENC_IMPL_TransSysInputTaskToCommonBufferInfo err:0x%x\n", pstDevRes->u32DevId,
                u32ChnId, s32Ret);
        pstChnRes->u32ProcDropOutputPos = 2;
        goto DROP;
    }

    if (E_MI_VENC_BUFSTATE_RECOVER == pstTaskInfo->eBufState || _MI_VENC_IMPL_IsHwTimeout(pstDevRes)
        || _MI_VENC_IMPL_IsMiTimeout(pstDevRes) || _MI_VENC_IMPL_IsJpegTimeout(pstDevRes))
    {
        _MI_VENC_IMPL_PrintIsrInfo(pstDevRes, pstChnRes);

        if (_MI_VENC_IMPL_IsAfterChipV3() && _MI_VENC_IMPL_IsH26xDevice(pstDevRes->u32DevId))
        {
            if (_MI_VENC_IMPL_IsMiTimeout(pstDevRes))
            {
                pstChnRes->u32ProcDropOutputPos = 3;
                goto DROP;
            }
        }
        else
        {
            if (_MI_VENC_IMPL_IsH26xDevice(pstDevRes->u32DevId))
            {
                _MI_VENC_IMPL_MhalVencEncodeCancel(pstChnRes);
                if (pstMHALCMDQ)
                {
                    pstMHALCMDQ->MHAL_CMDQ_CmdqResetEngine(pstMHALCMDQ);
                }
            }

            if (_MI_VENC_IMPL_IsJpegTimeout(pstDevRes))
            {
                MI_VENC_IMPL_TaskInfo_t *pstTaskInfoTmp;

                pstTaskInfoTmp = CAM_OS_LIST_LAST_ENTRY(&pstDevRes->list_head_task_info_of_device, MI_VENC_IMPL_TaskInfo_t,
                                                        list_entry_task_info_of_device);
                if (pstTaskInfo == pstTaskInfoTmp)
                {
                    pstDevRes->bWaitCmdqReset = FALSE;
                }
                pstChnRes->u32ProcDropOutputPos = 4;
                goto DROP;
            }
        }
    }

    {
        MI_VENC_IMPL_TaskInfo_t *pos, *n;
        MI_BOOL bAfterCurrentTask = FALSE;

        CAM_OS_LIST_FOR_EACH_ENTRY_SAFE(pos, n, &pstDevRes->list_head_task_info_of_device, list_entry_task_info_of_device)
        {
            if (pos == pstTaskInfo)
            {
                bAfterCurrentTask = TRUE;
            }
            else if (bAfterCurrentTask)
            {
                CamOsTimerModify(&pos->monitor_timer, 60);
                CamOsGetMonotonicTime(&pos->stEnqueTime);
            }
        }
    }

    memset(&stEncResult, 0, sizeof(stEncResult));
    s32Ret = _MI_VENC_IMPL_MhalVencEncDone(pstChnRes, &stEncResult);
    pstChnRes->u32PicNumIntra = stEncResult.stFrameInfo.u32IntraCount;
    pstChnRes->u32PicNumMerge = stEncResult.stFrameInfo.u32MergeCount;
    pstChnRes->u32PicNumSkip = stEncResult.stFrameInfo.u32SkipCount;
    if (E_MI_VENC_BUFSTATE_BUF_OVERRIDE == pstTaskInfo->eBufState)
    {
        MHAL_VENC_FrameCfg_t stFrame;

        MHAL_VENC_INIT_PARAM(MHAL_VENC_FrameCfg_t, stFrame, 1);
        _MI_VENC_IMPL_MhalVencGetParam(pstChnRes, E_MHAL_VENC_FRAME_CFG, (MHAL_VENC_Param_t *)&stFrame);
        stFrame.s8QpOffset = pstChnRes->u32BuffOverrideCnt * g_stMiVencModParam.discard_dqp;
        s32Ret = _MI_VENC_IMPL_MhalVencSetParam(pstChnRes, E_MHAL_VENC_FRAME_CFG, (MHAL_VENC_Param_t *)&stFrame);
        if (MI_SUCCESS != s32Ret)
        {
            DBG_ERR(10524, "Unable to set frame cfg at dev%u chn%u err:0x%x\n", pstDevRes->u32DevId, pstChnRes->u32ChnId, s32Ret);
        }
        pstChnRes->u32BuffOverrideCnt = (pstChnRes->u32BuffOverrideCnt + 1 > 6) ? 6 : pstChnRes->u32BuffOverrideCnt + 1;
    }

    if (_MI_VENC_IMPL_IsInputUnifiedBufMode(pstChnRes->stInputSourceConfig.eInputSrcBufferMode) && stEncResult.stFrameInfo.u32DropCnt)
    {
        pstChnRes->u8SclFrmIdx = stEncResult.stFrameInfo.u8SclFrmIdx;
        pstChnRes->u32MhalDropCnt = stEncResult.stFrameInfo.u32DropCnt;
    }

    if (MI_SUCCESS != s32Ret || E_MI_VENC_BUFSTATE_DROP == pstTaskInfo->eBufState
        || E_MI_VENC_BUFSTATE_BUF_OVERRIDE == pstTaskInfo->eBufState || E_MI_VENC_BUFSTATE_RECOVER == pstTaskInfo->eBufState
        || E_MHAL_VENC_Result_INPUT_RING_OVERFLOW == stEncResult.eStatus || E_MHAL_VENC_Result_Requset_I == stEncResult.eStatus
        || _MI_VENC_IMPL_IsHwTimeout(pstDevRes))
    {
        if (_MI_VENC_IMPL_IsH26xDevice(pstDevRes->u32DevId))
        {
            pstChnRes->bRequestIdr = TRUE;
        }
        if (_MI_VENC_IMPL_IsChipV6() && E_MHAL_VENC_Result_INPUT_RING_OVERFLOW == stEncResult.eStatus)
        {
            pstDevRes->bRingOverflowForSubStream = TRUE;
        }
        pstChnRes->u32ProcDropOutputPos = 5;
        goto DROP;
    }

    if (!pstTaskInfo->bOutputEs)
    {
        goto RELEASE;
    }

    if (TRUE == pstChnRes->bRequestIdrInstant)
    {
        pstChnRes->bRequestIdrInstant = FALSE;
        if (E_MI_SYS_BIND_TYPE_FRAME_BASE != pstChnRes->eBindType)
        {
            pstChnRes->u32ProcDropOutputPos = 6;
            goto DROP;
        }
        goto RETRY;
    }

    pstChnRes->u32SmoothCountGop = pstChnRes->stCtx.u32Gop ? (pstChnRes->u32SmoothCountGop + 1) % pstChnRes->stCtx.u32Gop : 0;
    if (E_MHAL_VENC_REF_TYPE_BASE_IDR == stEncResult.stFrameInfo.eRefType)
    {
        _MI_VENC_IMPL_UpdateRingPoolIFrameMinAllocBufferSize(pstTaskInfo, stEncResult.u32OutputBufUsed);
        pstChnRes->u32SmoothCountGop = 1;
    }
    else
    {
        _MI_VENC_IMPL_UpdateRingPoolMinAllocBufferSize(pstTaskInfo, stEncResult.u32OutputBufUsed);
    }

    {
        MI_BOOL bReencode = FALSE;

        if (_MI_VENC_IMPL_IsSuperFrame(pstChnRes, &stEncResult))
        {
            if (g_stMiVencModParam.use_ring_ref)
            {
                MHAL_VENC_FrameCfg_t stFrame;

                MHAL_VENC_INIT_PARAM(MHAL_VENC_FrameCfg_t, stFrame, 1);
                if (pstChnRes->stFLCtx.u8AbortCnt < g_stMiVencModParam.discard_max_cnt)
                {
                    pstChnRes->stFLCtx.u8AbortCnt++;
                }
                if (!_MI_VENC_IMPL_IsAfterChipV3() || E_MI_VENC_SUPERFRM_DISCARD == pstChnRes->stSuperFrame.eSuperFrmMode)
                {
                    stFrame.s8QpOffset = pstChnRes->stFLCtx.u8AbortCnt * g_stMiVencModParam.discard_dqp;
                }
                stFrame.u32IFrmSizeThr = pstChnRes->stSuperFrame.u32SuperIFrmBitsThr * 9 / 10;
                stFrame.u32PFrmSizeThr = pstChnRes->stSuperFrame.u32SuperPFrmBitsThr * 9 / 10;
                s32Ret = _MI_VENC_IMPL_MhalVencSetParam(pstChnRes, E_MHAL_VENC_FRAME_CFG, (MHAL_VENC_Param_t *)&stFrame);
                if (MI_SUCCESS != s32Ret)
                {
                    DBG_ERR(10634, "dev%u chn%u set frame cfg err:0x%x\n", pstDevRes->u32DevId, pstChnRes->u32ChnId, s32Ret);
                }
                pstChnRes->bRequestIdr = TRUE;
                pstChnRes->u32ProcDropOutputPos = 7;
                goto DROP;
            }

            _MI_VENC_IMPL_AbortFrame(pstChnRes, &stEncResult, &bReencode);
            if (bReencode)
            {
                goto RETRY;
            }
            pstChnRes->u32ProcDropOutputPos = 8;
            goto DROP;
        }
        else if (_MI_VENC_IMPL_IsFrameLost(pstChnRes, &stEncResult))
        {
            if (E_MI_VENC_FRMLOST_NORMAL == pstChnRes->stFrameLost.eFrmLostMode)
            {
                pstChnRes->bRequestIdr = TRUE;
                pstChnRes->u32ProcDropOutputPos = 9;
                goto DROP;
            }
            else if (E_MI_VENC_FRMLOST_PSKIP == pstChnRes->stFrameLost.eFrmLostMode)
            {
                pstChnRes->bForceSkip = TRUE;
            }
        }
        else
        {
            pstChnRes->stFLCtx.u8AbortCnt = 0;
        }
    }

    if (g_stMiVencModParam.use_anti_tamper && 0 == pstTaskInfo->u32HasEncodeSize)
    {
        MI_U32 cfdOffset;

        if (!pstChnRes->pu8VatData)
        {
            pstChnRes->pu8VatData = CamOsMemAlloc(44);
        }

        if (pstChnRes->pu8VatData)
        {
            cfdOffset = MI_VENC_VAT_GetCFDOffset((MI_U8 *)pstTaskInfo->stNextFreeSpace.VA_In_Kernel, stEncResult.u32OutputBufUsed);
            if (MI_ERR_VENC_UNEXIST != cfdOffset)
            {
                MI_VENC_VAT_GetAntiTamperBytes(pstTaskInfo->stNextFreeSpace.PA + cfdOffset,
                                               stEncResult.u32OutputBufUsed - cfdOffset, pstChnRes->pu8VatData);
                pstChnRes->u32VatDataLen = 44;
            }
        }
    }

    _MI_VENC_IMPL_ProcessTaskDone(pstChnRes, pstInputTask, &stEncResult);

    if (TRUE == pstChnRes->stDbgFsChnInfo.bDropOutputTask)
    {
        _MI_VENC_IMPL_ReleaseRingPoolRecords(pstChnRes);
        pstChnRes->u32ProcDropOutputPos = 10;
        goto DROP;
    }

    pstChnRes->u32OutFrameCnt++;
    if (1 == pstChnRes->u32OutFrameCnt)
    {
        mi_sys_RecodeTimeStamp(10708, "VENC_FirstFrameDone");
    }
    pstChnRes->u32CustMapDeCnt++;

    s32Ret = _MI_VENC_IMPL_DumpInputBufIfOutputRaised(pstChnRes, &stEncResult);
    if (MI_SUCCESS != s32Ret)
    {
        DBG_ERR(10716, "dev%u chn%u _MI_VENC_DumpInputBigBuf err:0x%x\n", pstDevRes->u32DevId, u32ChnId, s32Ret);
    }

RELEASE:
    if ((pstMHALCMDQ || _MI_VENC_IMPL_IsH26xDevice(pstDevRes->u32DevId)) && _MI_VENC_IMPL_IsChipV5()
        && pstDevRes->astExtraCaps[pstChnRes->eDevType].bGopSupport)
    {
        _MI_VENC_IMPL_RgnNotifyFrameDone(pstChnRes, pstInputTask);
    }
    _MI_VENC_IMPL_AllocateRgnCmdq(pstChnRes, FALSE);

    if (pstChnRes->hRingPoolHandle != pstTaskInfo->handle || !pstChnRes->bNextFreehtmpRingPoolHandle)
    {
        pstChnRes->ref_cnt--;
    }

    if (pstChnRes->u32OutFrameCnt >= pstChnRes->u32MaxStrmCnt && pstChnRes->hRingPoolHandle && pstChnRes->htmpRingPoolHandle
        && !pstChnRes->bNextFreehtmpRingPoolHandle)
    {
        MI_SYS_RINGPOOL_HANDLE hRingPoolHandle;

        CamOsTsemDown(&pstChnRes->stPollSemlock);
        hRingPoolHandle = pstChnRes->hRingPoolHandle;
        pstChnRes->hRingPoolHandle = pstChnRes->htmpRingPoolHandle;
        pstChnRes->htmpRingPoolHandle = hRingPoolHandle;
        pstChnRes->bNextFreehtmpRingPoolHandle = TRUE;
        pstChnRes->u32MaxStrmCnt = 3;
        CamOsTsemUp(&pstChnRes->stPollSemlock);
    }

    pstChnRes->u32BuffOverrideCnt = 0;
    CamOsAtomicDecReturn(&pstChnRes->stAtomTaskCnt);
    CamOsAtomicDecReturn(&pstDevRes->stAtomTaskCnt);
    CamOsTimerDeleteSync(&pstTaskInfo->monitor_timer);
    if (E_MI_VENC_BUFSTATE_DONE == pstTaskInfo->eBufState)
    {
        _MI_VENC_IMPL_EncodeTimeRecordEnd(pstTaskInfo);
    }
    _MI_VENC_IMPL_PutTaskInfo(pstChnRes, pstTaskInfo);

    for (index = 0; index < VENC_CUST_MAP_NUM; index++)
    {
        if (TRUE == pstChnRes->stCustMap[index].bAvailable && CamOsAtomicRead(&pstChnRes->stCustMap[index].u32RefCnt) > 0)
        {
            CamOsAtomicDecReturn(&pstChnRes->stCustMap[index].u32RefCnt);
            pstChnRes->bSetCusMap = FALSE;
            CamOsConditionWakeUpAll(&pstChnRes->CustMapWaitqueue);
            break;
        }
    }

    if (TRUE == pstDevRes->bEnableCacheTask && !CAM_OS_LIST_EMPTY(&pstDevRes->list_head_cache_input_task))
    {
        MI_VENC_IMPL_CacheInputTask_t *pstCacheInputTask;
        MI_VENC_IMPL_CacheInputTask_t *pstCacheInputNextTask;

        CAM_OS_LIST_FOR_EACH_ENTRY_SAFE(pstCacheInputTask, pstCacheInputNextTask, &pstDevRes->list_head_cache_input_task,
                                        list_head_node_of_cache_input_task)
        {
            MI_S32 s32ChnTaskCnt;
            MI_U32 u32NextFrameChnId;
            MI_VENC_IMPL_DevRes_t *pstNextFrameDevRes;
            MI_VENC_IMPL_ChnRes_t *pstNextFrameChnRes;
            mi_sys_TaskStatus_e eEnqueueTaskStatus;

            u32NextFrameChnId = pstCacheInputTask->pstInputTask->u32ChnId;
            if (u32NextFrameChnId >= VENC_MAX_CHN_NUM)
            {
                DBG_ERR(10791, "invalid chn%u\n", u32NextFrameChnId);
                MI_VENC_BUG_ON(10792, 1);
            }

            pstNextFrameDevRes = (MI_VENC_IMPL_DevRes_t *)pstCacheInputTask->pUsrData;
            pstNextFrameChnRes = _MI_VENC_IMPL_GetChnResHandle(pstNextFrameDevRes->u32DevId, u32NextFrameChnId);
            if (!pstNextFrameChnRes || !pstNextFrameChnRes->bCreate)
            {
                DBG_WRN(10799, "dev%u chn%u is not created.\n", pstNextFrameDevRes->u32DevId, u32NextFrameChnId);
                MI_VENC_BUG_ON(10800, 1);
            }

            CamOsRtMutexUnlock(&pstChnRes->stRtMutexLock);
            if (pstDevRes)
            {
                CamOsRtMutexUnlock(&pstDevRes->stRtMutexLock);
            }

            s32DevTaskCnt = CamOsAtomicRead(&pstNextFrameDevRes->stAtomTaskCnt);
            s32ChnTaskCnt = CamOsAtomicRead(&pstNextFrameChnRes->stAtomTaskCnt);
            if (s32DevTaskCnt < pstNextFrameDevRes->u8MaxTaskCnt && s32ChnTaskCnt < pstNextFrameChnRes->u8MaxTaskCnt)
            {
                CAM_OS_LIST_DEL(&pstCacheInputTask->list_head_node_of_cache_input_task);
                eEnqueueTaskStatus = _MI_VENC_IMPL_EnqueueInputTask(pstCacheInputTask->pstMHALCMDQ,
                                                                    pstCacheInputTask->pstInputTask, NULL,
                                                                    pstCacheInputTask->pUsrData);
                if (E_MI_SYS_TASK_RUNING != eEnqueueTaskStatus)
                {
                    DBG_WRN(10816, "dev%d chn%d enqueue return %d\n", pstNextFrameDevRes->u32DevId, u32NextFrameChnId,
                            eEnqueueTaskStatus);
                }
                CamOsMemRelease(pstCacheInputTask);
            }

            if (pstDevRes)
            {
                CamOsRtMutexLock(&pstDevRes->stRtMutexLock);
            }
            CamOsRtMutexLock(&pstChnRes->stRtMutexLock);
        }

        if (!pstDevRes->bStartCacheTask && CAM_OS_LIST_EMPTY(&pstDevRes->list_head_cache_input_task))
        {
            pstDevRes->bEnableCacheTask = FALSE;
        }
    }

EXIT:
    CamOsRtMutexUnlock(&pstChnRes->stRtMutexLock);
    if (pstDevRes)
    {
        CamOsRtMutexUnlock(&pstDevRes->stRtMutexLock);
    }

    MI_VENC_FLOW_STAT_END(pstChnRes, E_MI_VENC_FLOW_ID_DEQUEUE);
    MI_VENC_FLOW_STAT_END(pstChnRes, E_MI_VENC_FLOW_ID_START_TO_FIRST_FRAME_OUT);
    MI_VENC_FLOW_STAT_END(pstChnRes, E_MI_VENC_FLOW_ID_PREPARE_TO_DEQUEUE);
    MI_VENC_FLOW_STAT_START(pstChnRes, E_MI_VENC_FLOW_ID_DEQUEUE_TO_PREPARE);

    return eTaskStatus;

DROP:
    if (!pstTaskInfo)
    {
        pstChnRes->u32OutDropCnt++;
        eTaskStatus = E_MI_SYS_TASK_DROP;
        goto EXIT;
    }

    CamOsTimerModify(&pstTaskInfo->monitor_timer, 60);

    if (pstTaskInfo->bOutputEs)
    {
        s32Ret = mi_sys_RingPool_CancelUnFinishedTailRecord(pstTaskInfo->handle, &pstTaskInfo->stNextFreeSpace, FALSE, FALSE);
        if (MI_SUCCESS != s32Ret)
        {
            DBG_ERR(10861, "dev%u chn%u CannelTailRecord err:0x%x\n", pstDevRes->u32DevId, u32ChnId, s32Ret);
            MI_VENC_BUG_ON(10862, 1);
        }
    }

RESET:
    s32DevTaskCnt = CamOsAtomicRead(&pstDevRes->stAtomTaskCnt);
    if ((1 == s32DevTaskCnt && (_MI_VENC_IMPL_IsHwTimeout(pstDevRes) || _MI_VENC_IMPL_IsMiTimeout(pstDevRes)))
        || (s32DevTaskCnt > 0 && TRUE == pstChnRes->bTaskTimeout))
    {
        if (_MI_VENC_IMPL_IsH26xDevice(pstDevRes->u32DevId))
        {
            MHAL_VENC_DevReset_t stParamInt;

            MHAL_VENC_INIT_PARAM(MHAL_VENC_DevReset_t, stParamInt, 1);
            if (pstDevRes->bDevHangHandshakeWithVdec)
            {
                DBG_WRN(10878, "pre reset\n");
                CamOsRtMutexUnlock(&pstChnRes->stRtMutexLock);
                if (pstDevRes)
                {
                    CamOsRtMutexUnlock(&pstDevRes->stRtMutexLock);
                }
                _MI_VENC_IMPL_PreResetCodec(pstDevRes);
                MI_VENC_BUG_ON(10883, pstDevRes->bWaitVCodecPreReset == TRUE);
                if (pstDevRes)
                {
                    CamOsRtMutexLock(&pstDevRes->stRtMutexLock);
                }
                CamOsRtMutexLock(&pstChnRes->stRtMutexLock);
            }

            if (!pstChnRes->bTaskTimeout && _MI_VENC_IMPL_IsMiTimeout(pstDevRes))
            {
                CamOsRtMutexUnlock(&pstChnRes->stRtMutexLock);
                _MI_VENC_IMPL_StreamOffAllChannel(pstDevRes);
                DBG_WRN(10893, "stream off channel done\n");
                CamOsRtMutexLock(&pstChnRes->stRtMutexLock);
            }

            CamOsRtMutexUnlock(&pstChnRes->stRtMutexLock);
            if (pstDevRes)
            {
                CamOsRtMutexUnlock(&pstDevRes->stRtMutexLock);
            }
            s32Ret = _MI_VENC_IMPL_MhalVencSetDevConfig(pstDevRes, pstChnRes->eDevType, E_MHAL_VENC_HW_RESET,
                                                        (MHAL_VENC_Param_t *)&stParamInt);
            if (pstDevRes)
            {
                CamOsRtMutexLock(&pstDevRes->stRtMutexLock);
            }
            CamOsRtMutexLock(&pstChnRes->stRtMutexLock);
            if (MI_SUCCESS != s32Ret)
            {
                DBG_ERR(10906, "unable to reset HW, error code:0x%x, try again\n", s32Ret);
                CamOsMsSleepInterruptible(500);
                goto RESET;
            }

            if (!pstChnRes->bTaskTimeout && _MI_VENC_IMPL_IsMiTimeout(pstDevRes))
            {
                if (E_MHAL_VENC_RESET_SUCCEED == stParamInt.eResetResult)
                {
                    CamOsRtMutexUnlock(&pstChnRes->stRtMutexLock);
                    _MI_VENC_IMPL_StreamOnAllChannel(pstDevRes);
                    pstDevRes->bWaitBigReset = FALSE;
                    CamOsConditionWakeUpAll(&pstDevRes->MiTimeoutWaitqueue);
                    DBG_WRN(10919, "stream on channel done\n");
                    CamOsRtMutexLock(&pstChnRes->stRtMutexLock);
                }
                else if (E_MHAL_VENC_RESET_WAIT_CB == stParamInt.eResetResult)
                {
                    DBG_WRN(10924, "reset wait cb\n");
                }
                else
                {
                    DBG_ERR(10928, "vcodec reset failed!!!\n");
                    MI_VENC_BUG_ON(10929, 1);
                }
            }
            else
            {
                CamOsConditionWakeUpAll(&pstDevRes->MiTimeoutWaitqueue);
            }
        }

        pstDevRes->bProcessTimeout = FALSE;
        pstChnRes->bTaskTimeout = FALSE;
        pstDevRes->bHasReset = TRUE;
    }

    pstChnRes->u32OutDropCnt++;
    pstChnRes->eInstanceStatus = E_MHAL_VENC_TASK_DROP;
    eTaskStatus = E_MI_SYS_TASK_DROP;
    goto RELEASE;

RETRY:
    if (pstTaskInfo->bOutputEs)
    {
        s32Ret = mi_sys_RingPool_CancelUnFinishedTailRecord(pstTaskInfo->handle, &pstTaskInfo->stNextFreeSpace, FALSE, FALSE);
        if (MI_SUCCESS != s32Ret)
        {
            DBG_ERR(10955, "dev%u chn%u CannelTailRecord err:0x%x\n", pstDevRes->u32DevId, u32ChnId, s32Ret);
            MI_VENC_BUG_ON(10956, 1);
        }
    }
    pstChnRes->u32ReEncCnt++;
    eTaskStatus = E_MI_SYS_TASK_RETRY_LATER;
    goto RELEASE;
}

static mi_sys_TaskStatus_e _MI_VENC_IMPL_CheckOutputTaskStatus(MHAL_CMDQ_CmdqInterface_t *pstMHALCMDQ,
                                                               mi_sys_ChnOutputTaskInfo_t *pstOutputTask,
                                                               MI_U32 u32MillsecAfterTaskEnqueued, void *pUsrData)
{
    mi_sys_TaskStatus_e eTaskStatus;
    MI_U32 u32ChnId;
    MI_VENC_IMPL_ChnRes_t *pstChnRes;
    MI_VENC_IMPL_DevRes_t *pstDevRes = (MI_VENC_IMPL_DevRes_t *)pUsrData;

    MI_VENC_BUG_ON(10976, !pstOutputTask);

    u32ChnId = pstOutputTask->u32ChnId;
    if (pstDevRes->u32DevId >= E_MI_VENC_DEV_ID_MAX || u32ChnId >= VENC_MAX_CHN_NUM)
    {
        DBG_ERR(10983, "invalid dev%u chn%u\n", pstDevRes->u32DevId, u32ChnId);
        MI_VENC_BUG_ON(10984, 1);
    }

    pstChnRes = _MI_VENC_IMPL_GetChnResHandle(pstDevRes->u32DevId, u32ChnId);
    if (!pstChnRes || !pstChnRes->bCreate)
    {
        DBG_WRN(10990, "dev%u chn%u is not created.\n", pstDevRes->u32DevId, u32ChnId);
        return E_MI_SYS_TASK_DROP;
    }
    MI_VENC_BUG_ON(10993, pstChnRes->pstDevRes != pstDevRes);

    if (pstDevRes)
    {
        CamOsRtMutexLock(&pstDevRes->stRtMutexLock);
    }
    CamOsRtMutexLock(&pstChnRes->stRtMutexLock);

    if (pstDevRes->bWaitVCodecPreReset)
    {
        goto RUNNING;
    }

    if (_MI_VENC_IMPL_IsMiTimeout(pstDevRes))
    {
        DBG_WRN(11006, "dev%u chn%u drop frame\n", pstDevRes->u32DevId, u32ChnId);
        goto DROP;
    }

    switch (pstChnRes->eInstanceStatus)
    {
        case E_MHAL_VENC_TASK_IDLE:
        case E_MHAL_VENC_TASK_BUSY:
        case E_MHAL_VENC_TASK_HW_TIMEOUT:
            goto RUNNING;

        case E_MHAL_VENC_TASK_DONE:
            eTaskStatus = E_MI_SYS_TASK_DONE;
            goto EXIT;

        case E_MHAL_VENC_TASK_DROP:
            goto DROP;

        default:
            DBG_ERR(11039, "dev%u chn%u CheckInstanceStatus[%u]\n", pstDevRes->u32DevId, u32ChnId, pstChnRes->eInstanceStatus);
            goto DROP;
    }

RUNNING:
    eTaskStatus = E_MI_SYS_TASK_RUNING;
    goto EXIT;

DROP:
    eTaskStatus = E_MI_SYS_TASK_DROP;

EXIT:
    CamOsRtMutexUnlock(&pstChnRes->stRtMutexLock);
    if (pstDevRes)
    {
        CamOsRtMutexUnlock(&pstDevRes->stRtMutexLock);
    }
    return eTaskStatus;
}

static inline mi_sys_TaskStatus_e _MI_VENC_IMPL_DequeueOutputTask(MHAL_CMDQ_CmdqInterface_t *pstMHALCMDQ,
                                                                  mi_sys_ChnOutputTaskInfo_t *pstOutputTask, void *pUsrData)
{
    MI_VENC_BUG_ON(11070, !pstOutputTask);

    return E_MI_SYS_TASK_DONE;
}

MI_BOOL MI_VENC_IMPL_NeedIndividualWorkThread(MI_SYS_DRV_HANDLE hDrvHandle, MI_U32 *pu32DummySyncRegAddr, void *pUsrData)
{
    MI_BOOL bRet;
    MI_VENC_IMPL_DevRes_t *pstDevRes = (MI_VENC_IMPL_DevRes_t *)pUsrData;

    DBG_ENTER(11083, "");
    if (_MI_VENC_IMPL_IsH26xDevice(pstDevRes->u32DevId))
    {
        bRet = TRUE;
    }
    else
    {
        bRet = CamOsAtomicRead(&pstDevRes->stAtomNumImiBind) == 0 && CamOsAtomicRead(&pstDevRes->stAtomRingMode) == 0;
    }
    DBG_EXIT(11095, "bRet:%u\n", bRet);
    return bRet;
}

static MI_S32 _MI_VENC_IMPL_OnGetInputPortBindCapability(MI_SYS_DRV_HANDLE hDrvHandle,
                                                         mi_sys_BindChnPort_t *pstChnCurInputPort,
                                                         mi_sys_BindChnPort_t *pstChnPeerOutputPort,
                                                         mi_sys_PortBindCaps_t *pstPortBindCaps, void *pUsrData)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_VENC_IMPL_ChnRes_t *pstChnRes;
    MI_S32 s32NumImiBind;

    MI_VENC_BUG_ON(11110, pstPortBindCaps == NULL);
    pstPortBindCaps->u32ExtSupportedBindMode = E_MI_SYS_BIND_TYPE_FRAME_BASE;

    DBG_ENTER(11113, "pstChnCurInputPort:(%u %u %u %u %u) pstChnPeerOutputPort:(%u %u %u %u %u)\n",
              pstChnCurInputPort->eModId, pstChnCurInputPort->u32DevId, pstChnCurInputPort->u32ChnId,
              pstChnCurInputPort->u32PassId, pstChnCurInputPort->u32PortId, pstChnPeerOutputPort->eModId,
              pstChnPeerOutputPort->u32DevId, pstChnPeerOutputPort->u32ChnId, pstChnPeerOutputPort->u32PassId,
              pstChnPeerOutputPort->u32PortId);
    VENC_CHECK_CHN_ID(11119, pstChnCurInputPort->u32ChnId);

    pstChnRes = _MI_VENC_IMPL_GetChnResHandle(pstChnCurInputPort->u32DevId, pstChnCurInputPort->u32ChnId);
    if (!pstChnRes || !pstChnRes->bCreate)
    {
        DBG_WRN(11124, "dev%u chn%u is not created\n", pstChnCurInputPort->u32DevId, pstChnCurInputPort->u32ChnId);
        return MI_ERR_VENC_UNEXIST;
    }

    CamOsRtMutexLock(&pstChnRes->stRtMutexLock);

    if (pstChnRes->pstDevRes->astExtraCaps[pstChnRes->eDevType].bExternalRingSupport
        && (E_MI_MODULE_ID_SCL == pstChnPeerOutputPort->eModId || E_MI_MODULE_ID_VENC == pstChnPeerOutputPort->eModId))
    {
        pstPortBindCaps->u32ExtSupportedBindMode |= E_MI_SYS_BIND_TYPE_HW_RING;
        if (_MI_VENC_IMPL_IsAfterChipV4())
        {
            pstPortBindCaps->u32ExtSupportedBindMode |= E_MI_SYS_BIND_TYPE_HW_AUTOSYNC;
        }
    }

    if (pstChnRes->pstDevRes->astExtraCaps[pstChnRes->eDevType].bImiSupport && E_MI_MODULE_ID_SCL == pstChnPeerOutputPort->eModId)
    {
        s32NumImiBind = CamOsAtomicRead(&pstChnRes->pstDevRes->stAtomNumImiBind);
        if (s32NumImiBind == 0)
        {
            pstPortBindCaps->u32ExtSupportedBindMode |= E_MI_SYS_BIND_TYPE_REALTIME;
        }
        else if (s32NumImiBind > 0 && pstChnPeerOutputPort->u32DevId == pstChnRes->pstDevRes->u32ImiBindDevId
                 && pstChnPeerOutputPort->u32PortId == pstChnRes->pstDevRes->u32ImiBindPortId)
        {
            pstPortBindCaps->u32ExtSupportedBindMode |= E_MI_SYS_BIND_TYPE_REALTIME;
        }
        else
        {
            DBG_ERR(11155, "dev%u has been bind dev%u port%d realtime mode before, cannot bind another port\n",
                    pstChnRes->pstDevRes->u32DevId, pstChnRes->pstDevRes->u32ImiBindDevId,
                    pstChnRes->pstDevRes->u32ImiBindPortId);
        }
    }

    CamOsRtMutexUnlock(&pstChnRes->stRtMutexLock);
    DBG_EXIT(11163, "bExternalRingSupport:%d bImiSupport:%d u32ExtSupportedBindMode:%08x s32Ret:0x%x\n",
             pstChnRes->pstDevRes->astExtraCaps[pstChnRes->eDevType].bExternalRingSupport,
             pstChnRes->pstDevRes->astExtraCaps[pstChnRes->eDevType].bImiSupport, pstPortBindCaps->u32ExtSupportedBindMode, s32Ret);
    return s32Ret;
}

MI_S32 MI_VENC_IMPL_OnGetOutputPortBindCapability(MI_SYS_DRV_HANDLE hDrvHandle, mi_sys_BindChnPort_t *pstChnCurOutputPort, mi_sys_BindChnPort_t *pstChnPeerInputPort, mi_sys_PortBindCaps_t *pstPortBindCaps, void *pUsrData)
{
    MI_S32 s32Ret = MI_SUCCESS;

    DBG_ENTER(11183, "pstChnCurOutputPort:(%u %u %u %u %u) pstChnPeerInputPort:(%u %u %u %u %u)\n",
              pstChnCurOutputPort->eModId, pstChnCurOutputPort->u32DevId, pstChnCurOutputPort->u32ChnId,
              pstChnCurOutputPort->u32PassId, pstChnCurOutputPort->u32PortId,
              pstChnPeerInputPort->eModId, pstChnPeerInputPort->u32DevId, pstChnPeerInputPort->u32ChnId,
              pstChnPeerInputPort->u32PassId, pstChnPeerInputPort->u32PortId);
    MI_VENC_BUG_ON(11189, pstPortBindCaps == NULL);
    pstPortBindCaps->u32ExtSupportedBindMode = E_MI_SYS_BIND_TYPE_HW_RING;
    DBG_EXIT(11192, "u32ExtSupportedBindMode:%08x s32Ret:0x%x\n", pstPortBindCaps->u32ExtSupportedBindMode, s32Ret);
    return s32Ret;
}

MI_S32 MI_VENC_IMPL_OnBindInputPort(MI_SYS_DRV_HANDLE hDrvHandle, mi_sys_BindChnPort_t *pstChnCurInputPort,
                                    mi_sys_BindChnPort_t *pstChnPeerOutputPort, mi_sys_BindSetting_t *pstBindSetting,
                                    void *pUsrData)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_VENC_IMPL_ChnRes_t *pstChnRes;
    MI_S32 s32NumImiBind;
    MI_SYS_BindType_e eBindType;
    MI_VENC_IMPL_DevRes_t *pstDevRes;
    MI_VENC_IMPL_ChnRes_t *pstPrevChnRes;

    DBG_ENTER(11209, "pstChnCurInputPort:(%u %u %u %u %u) pstChnPeerOutputPort:(%u %u %u %u %u) pstBindSetting:(%u %u %u %u %u)\n",
              pstChnCurInputPort->eModId, pstChnCurInputPort->u32DevId, pstChnCurInputPort->u32ChnId,
              pstChnCurInputPort->u32PassId, pstChnCurInputPort->u32PortId, pstChnPeerOutputPort->eModId,
              pstChnPeerOutputPort->u32DevId, pstChnPeerOutputPort->u32ChnId, pstChnPeerOutputPort->u32PassId,
              pstChnPeerOutputPort->u32PortId, pstBindSetting->u32PitchAlignment, pstBindSetting->u32HPixelAlignment,
              pstBindSetting->u32VPixelAlignment, pstBindSetting->u32BindMode, pstBindSetting->u32RingLineCnt);
    VENC_CHECK_CHN_ID(11218, pstChnCurInputPort->u32ChnId);

    pstChnRes = _MI_VENC_IMPL_GetChnResHandle(pstChnCurInputPort->u32DevId, pstChnCurInputPort->u32ChnId);
    if (!pstChnRes || !pstChnRes->bCreate)
    {
        DBG_WRN(11223, "dev%u chn%u is not created\n", pstChnCurInputPort->u32DevId, pstChnCurInputPort->u32ChnId);
        return MI_ERR_VENC_UNEXIST;
    }
    pstDevRes = pstChnRes->pstDevRes;

    CamOsRtMutexLock(&pstChnRes->stRtMutexLock);

    if (E_MI_MODULE_ID_SCL == pstChnPeerOutputPort->eModId)
    {
        pstChnRes->u16InputSource = pstChnPeerOutputPort->u32PortId;
    }

    eBindType = pstBindSetting->u32BindMode;
    s32NumImiBind = CamOsAtomicRead(&pstChnRes->pstDevRes->stAtomNumImiBind);
    if (s32NumImiBind == 0)
    {
        if (E_MI_SYS_BIND_TYPE_REALTIME == eBindType)
        {
            pstChnRes->pstDevRes->u32ImiBindDevId = pstChnPeerOutputPort->u32DevId;
            pstChnRes->pstDevRes->u32ImiBindPortId = pstChnPeerOutputPort->u32PortId;
            CamOsAtomicIncReturn(&pstChnRes->pstDevRes->stAtomNumImiBind);
        }
    }
    else if (s32NumImiBind > 0)
    {
        if (E_MI_SYS_BIND_TYPE_REALTIME == eBindType)
        {
            CamOsAtomicIncReturn(&pstChnRes->pstDevRes->stAtomNumImiBind);
        }
    }
    pstChnRes->eBindType = eBindType;

    if (_MI_VENC_IMPL_IsAfterChipV3() && E_MI_SYS_BIND_TYPE_HW_RING == eBindType)
    {
        if (g_eCurrChipIdx >= E_MI_SYS_CHIP_IDX_I6C)
        {
            if (E_MI_MODULE_ID_SCL == pstChnPeerOutputPort->eModId)
            {
                if (_MI_VENC_IMPL_IsJpegDevice(pstDevRes->u32DevId))
                {
                    DBG_ERR(11266, "dev%u chn%u is jpeg coding, unsupport hw ring bind\n", pstDevRes->u32DevId, pstChnRes->u32ChnId);
                    goto FAILED;
                }

                if (CamOsAtomicRead(&pstChnRes->stAtomRingMode)
                    && (pstChnPeerOutputPort->eModId != pstDevRes->stChnPeerOutputPort.eModId
                        || pstChnPeerOutputPort->u32DevId != pstDevRes->stChnPeerOutputPort.u32DevId
                        || pstChnPeerOutputPort->u32ChnId == pstDevRes->stChnPeerOutputPort.u32ChnId
                        || pstChnPeerOutputPort->u32PassId != pstDevRes->stChnPeerOutputPort.u32PassId
                        || pstChnPeerOutputPort->u32PortId != pstDevRes->stChnPeerOutputPort.u32PortId))
                {
                    DBG_ERR(11279,
                            "need to hw ring with same device, cur:mod%u dev%u chn%u pass%u port%u prev:mod%u dev%u chn%u pass%u port%u\n",
                            pstChnPeerOutputPort->eModId, pstChnPeerOutputPort->u32DevId, pstChnPeerOutputPort->u32ChnId,
                            pstChnPeerOutputPort->u32PassId, pstChnPeerOutputPort->u32PortId,
                            pstDevRes->stChnPeerOutputPort.eModId, pstDevRes->stChnPeerOutputPort.u32DevId,
                            pstDevRes->stChnPeerOutputPort.u32ChnId, pstDevRes->stChnPeerOutputPort.u32PassId,
                            pstDevRes->stChnPeerOutputPort.u32PortId);
                    goto FAILED;
                }

                if (TRUE == pstChnRes->bStart
                    && !_MI_VENC_IMPL_IsInputUnifiedBufMode(pstChnRes->stInputSourceConfig.eInputSrcBufferMode))
                {
                    DBG_ERR(11296,
                            "Please call MI_VENC_SetInputSourceConfig to set E_MI_VENC_INPUT_MODE_RING_UNIFIED_DMA for dev%u chn%u, current eInputSrcBufferMode is:%u\n",
                            pstChnRes->pstDevRes->u32DevId, pstChnRes->u32ChnId,
                            pstChnRes->stInputSourceConfig.eInputSrcBufferMode);
                    goto FAILED;
                }

                pstChnRes->u8SclChnId = pstChnPeerOutputPort->u32ChnId;
                pstDevRes->stChnPeerOutputPort = *pstChnPeerOutputPort;
                if (CamOsAtomicRead(&pstChnRes->stAtomRingMode) == 0)
                {
                    CamOsAtomicIncReturn(&pstChnRes->stAtomRingMode);
                }
            }
            else if (E_MI_MODULE_ID_VENC == pstChnPeerOutputPort->eModId)
            {
                MHAL_VENC_FrameCfg_t stFrame;

                if (_MI_VENC_IMPL_IsJpegDevice(pstChnPeerOutputPort->u32DevId)
                    || _MI_VENC_IMPL_IsJpegDevice(pstChnCurInputPort->u32DevId))
                {
                    DBG_ERR(11321, "jpeg device multiple channels don't support sub ring bind\n");
                    goto FAILED;
                }

                if (pstChnPeerOutputPort->u32DevId != pstChnCurInputPort->u32DevId
                    || pstChnPeerOutputPort->u32ChnId == pstChnCurInputPort->u32ChnId || pstChnPeerOutputPort->u32PassId != 0
                    || pstChnPeerOutputPort->u32PortId != 0)
                {
                    DBG_ERR(11330,
                            "multiple venc chn bind with hw ring wrong, pstChnPeerOutputPort:dev%u chn%u pass%u port%u InputPort:dev%u chn%u\n",
                            pstChnPeerOutputPort->u32DevId, pstChnPeerOutputPort->u32ChnId, pstChnPeerOutputPort->u32PassId,
                            pstChnPeerOutputPort->u32PortId, pstChnCurInputPort->u32DevId, pstChnCurInputPort->u32ChnId);
                    goto FAILED;
                }

                if (TRUE == pstChnRes->bStart
                    && (_MI_VENC_IMPL_IsInputRingBufMode(pstChnRes->stInputSourceConfig.eInputSrcBufferMode)
                        || _MI_VENC_IMPL_IsInputUnifiedBufMode(pstChnRes->stInputSourceConfig.eInputSrcBufferMode)))
                {
                    DBG_ERR(11344,
                            "dev%u chn%u is sub channel, but set eInputSrcBufferMode:%u by call MI_VENC_SetInputSourceConfig,\nonly main channel which bind with scl need call MI_VENC_SetInputSourceConfig \nto set E_MI_VENC_INPUT_MODE_RING_UNIFIED_DMA in ring mode!!!\n",
                            pstChnRes->pstDevRes->u32DevId, pstChnRes->u32ChnId,
                            pstChnRes->stInputSourceConfig.eInputSrcBufferMode);
                    goto FAILED;
                }

                pstPrevChnRes = _MI_VENC_IMPL_GetChnResHandle(pstChnPeerOutputPort->u32DevId, pstChnPeerOutputPort->u32ChnId);
                if (!pstPrevChnRes || !pstPrevChnRes->bCreate)
                {
                    DBG_ERR(11360, "dev%u chn%u has not created\n", pstChnPeerOutputPort->u32DevId, pstChnPeerOutputPort->u32ChnId);
                    goto FAILED;
                }

                if (*pstPrevChnRes->stCtx.pu32W < *pstChnRes->stCtx.pu32W || *pstPrevChnRes->stCtx.pu32H < *pstChnRes->stCtx.pu32H)
                {
                    DBG_ERR(11368, "dev%u prev chn%u %ux%u is lower than next chn%u %ux%u\n", pstDevRes->u32DevId,
                            pstPrevChnRes->u32ChnId, *pstPrevChnRes->stCtx.pu32W, *pstPrevChnRes->stCtx.pu32H,
                            pstChnRes->u32ChnId, *pstChnRes->stCtx.pu32W, *pstChnRes->stCtx.pu32H);
                    goto FAILED;
                }

                CamOsRtMutexUnlock(&pstChnRes->stRtMutexLock);
                CamOsRtMutexLock(&pstPrevChnRes->stRtMutexLock);
                CamOsRtMutexLock(&pstChnRes->stRtMutexLock);
                if (pstPrevChnRes->bSetCrop)
                {
                    pstPrevChnRes->bSetCrop = FALSE;
                }
                if (pstChnRes->bSetCrop)
                {
                    pstChnRes->bSetCrop = FALSE;
                }

                MHAL_VENC_INIT_PARAM(MHAL_VENC_FrameCfg_t, stFrame, 1);
                if (pstPrevChnRes->stSuperFrame.eSuperFrmMode != E_MI_VENC_SUPERFRM_NONE)
                {
                    s32Ret = _MI_VENC_IMPL_MhalVencSetParam(pstPrevChnRes, E_MHAL_VENC_FRAME_CFG, (MHAL_VENC_Param_t *)&stFrame);
                    if (MI_SUCCESS != s32Ret)
                    {
                        DBG_ERR(11397, "Unable to set frame cfg at dev%u chn%u err:0x%x\n", pstDevRes->u32DevId,
                                pstPrevChnRes->u32ChnId, s32Ret);
                    }
                    else
                    {
                        memset(&pstPrevChnRes->stSuperFrame, 0, sizeof(pstPrevChnRes->stSuperFrame));
                    }
                }

                MHAL_VENC_INIT_PARAM(MHAL_VENC_FrameCfg_t, stFrame, 1);
                if (pstChnRes->stSuperFrame.eSuperFrmMode != E_MI_VENC_SUPERFRM_NONE)
                {
                    s32Ret = _MI_VENC_IMPL_MhalVencSetParam(pstChnRes, E_MHAL_VENC_FRAME_CFG, (MHAL_VENC_Param_t *)&stFrame);
                    if (MI_SUCCESS != s32Ret)
                    {
                        DBG_ERR(11413, "Unable to set frame cfg at dev%u chn%u err:0x%x\n", pstDevRes->u32DevId,
                                pstChnRes->u32ChnId, s32Ret);
                    }
                    else
                    {
                        memset(&pstChnRes->stSuperFrame, 0, sizeof(pstChnRes->stSuperFrame));
                    }
                }
                CamOsRtMutexUnlock(&pstPrevChnRes->stRtMutexLock);
            }
            else
            {
                DBG_ERR(11426, "don't support hw ring with mod%u\n", pstChnPeerOutputPort->eModId);
                goto FAILED;
            }

            if (E_MI_VENC_SUPERFRM_REENCODE == pstChnRes->stSuperFrame.eSuperFrmMode)
            {
                DBG_ERR(11433, "don't support super frame re-encode in hw ring mdoe\n");
                goto FAILED;
            }
        }

        pstChnRes->u32RingLineCnt = pstBindSetting->u32RingLineCnt;
        if (!_MI_VENC_IMPL_IsChipV6()
            && _MI_VENC_IMPL_IsInputRingBufMode(pstChnRes->stInputSourceConfig.eInputSrcBufferMode))
        {
            if (!pstChnRes->u32RingLineCnt)
            {
                DBG_ERR(11445, "dev%u chn%u ring height is zero\n", pstChnRes->pstDevRes->u32DevId, pstChnRes->u32ChnId);
                goto FAILED;
            }

            if (TRUE == pstChnRes->bStart)
            {
                MI_U32 u32PicHDivideRingH = *pstChnRes->stCtx.pu32H / pstChnRes->u32RingLineCnt;

                if (!_MI_VENC_IMPL_CoherenceCheckRingMode(u32PicHDivideRingH, pstChnRes->stInputSourceConfig.eInputSrcBufferMode))
                {
                    DBG_ERR(11470, "dev%u chn%u PicHDivideRingH:%u InputSrcBufferMode:%u\n", pstChnRes->pstDevRes->u32DevId,
                            pstChnRes->u32ChnId, u32PicHDivideRingH, pstChnRes->stInputSourceConfig.eInputSrcBufferMode);
                    goto FAILED;
                }
            }
            CamOsAtomicIncReturn(&pstChnRes->pstDevRes->stAtomRingMode);
        }
    }

    if (_MI_VENC_IMPL_IsChipV6() && E_MI_MODULE_ID_VENC == pstChnPeerOutputPort->eModId)
    {
        MHAL_VENC_BindChnInfo_t stBindChnInfo;

        pstPrevChnRes = _MI_VENC_IMPL_GetChnResHandle(pstChnPeerOutputPort->u32DevId, pstChnPeerOutputPort->u32ChnId);
        if (!pstPrevChnRes || !pstPrevChnRes->bCreate)
        {
            DBG_ERR(11491, "dev%u chn%u has not created\n", pstChnPeerOutputPort->u32DevId, pstChnPeerOutputPort->u32ChnId);
            goto FAILED;
        }

        CamOsRtMutexUnlock(&pstChnRes->stRtMutexLock);
        CamOsRtMutexLock(&pstPrevChnRes->stRtMutexLock);
        CamOsRtMutexLock(&pstChnRes->stRtMutexLock);
        pstChnRes->pstPrevChnRes = pstPrevChnRes;
        pstPrevChnRes->pstNextChnRes = pstChnRes;
        MHAL_VENC_INIT_PARAM(MHAL_VENC_BindChnInfo_t, stBindChnInfo, 1);
        stBindChnInfo.bBind = TRUE;
        stBindChnInfo.phNextInst = pstChnRes->hInst;
        _MI_VENC_IMPL_MhalVencSetParam(pstPrevChnRes, E_MHAL_VENC_BIND_INSTANCE, (MHAL_VENC_Param_t *)&stBindChnInfo);
        CamOsRtMutexUnlock(&pstPrevChnRes->stRtMutexLock);
    }

    if (_MI_VENC_IMPL_IsAfterChipV3() && E_MI_SYS_BIND_TYPE_HW_RING != pstChnRes->eBindType && TRUE == pstChnRes->bStart
        && (_MI_VENC_IMPL_IsInputRingBufMode(pstChnRes->stInputSourceConfig.eInputSrcBufferMode)
            || _MI_VENC_IMPL_IsInputUnifiedBufMode(pstChnRes->stInputSourceConfig.eInputSrcBufferMode)))
    {
        DBG_ERR(11520,
                "Please set bind type: E_MI_SYS_BIND_TYPE_HW_RING when call MI_VENC_SetInputSourceConfig as RING[%d] for dev%u chn%u\n",
                pstChnRes->stInputSourceConfig.eInputSrcBufferMode, pstChnRes->pstDevRes->u32DevId, pstChnRes->u32ChnId);
        goto FAILED;
    }

    if ((E_MI_SYS_BIND_TYPE_REALTIME == pstChnRes->eBindType || E_MI_SYS_BIND_TYPE_HW_RING == pstChnRes->eBindType)
        && E_MI_MODULE_ID_SCL == pstChnPeerOutputPort->eModId)
    {
        _MI_VENC_IMPL_SetInputPortSideBindMsg(pstChnRes);
    }
    _MI_VENC_IMPL_SetInputPortBufExtConf(pstChnRes);

    pstChnRes->s32NeedDropCnt = 0;
    pstChnRes->bBind = TRUE;
    CamOsRtMutexUnlock(&pstChnRes->stRtMutexLock);

    DBG_EXIT(11545, "dev%u chn%u bBind:%u eBindType:%u s32Ret:0x%x\n", pstChnRes->pstDevRes->u32DevId, pstChnRes->u32ChnId,
             pstChnRes->bBind, pstChnRes->eBindType, s32Ret);
    return s32Ret;

FAILED:
    CamOsRtMutexUnlock(&pstChnRes->stRtMutexLock);
    return E_MI_ERR_FAILED;
}

static MI_S32 _MI_VENC_IMPL_OnUnBindInputPort(MI_SYS_DRV_HANDLE hDrvHandle, mi_sys_BindChnPort_t *pstChnCurInputPort,
                                             mi_sys_BindChnPort_t *pstChnPeerOutputPort, void *pUsrData)
{
    MI_VENC_IMPL_ChnRes_t *pstChnRes;

    VENC_CHECK_CHN_ID(11569, pstChnCurInputPort->u32ChnId);
    pstChnRes = _MI_VENC_IMPL_GetChnResHandle(pstChnCurInputPort->u32DevId, pstChnCurInputPort->u32ChnId);
    if (!pstChnRes || !pstChnRes->bCreate)
    {
        return MI_ERR_VENC_UNEXIST;
    }
    pstChnRes->bStopping = TRUE;
    return MI_SUCCESS;
}

MI_S32 MI_VENC_IMPL_OnUnBindInputPortPost(MI_SYS_DRV_HANDLE hDrvHandle, mi_sys_BindChnPort_t *pstChnCurInputPort,
                                          mi_sys_BindChnPort_t *pstChnPeerOutputPort, void *pUsrData)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_VENC_IMPL_ChnRes_t *pstChnRes;
    MI_VENC_IMPL_DevRes_t *pstDevRes;

    DBG_ENTER(11563, "pstChnCurInputPort:(%u %u %u %u %u) pstChnPeerOutputPort:(%u %u %u %u %u)\n",
              pstChnCurInputPort->eModId, pstChnCurInputPort->u32DevId, pstChnCurInputPort->u32ChnId,
              pstChnCurInputPort->u32PassId, pstChnCurInputPort->u32PortId, pstChnPeerOutputPort->eModId,
              pstChnPeerOutputPort->u32DevId, pstChnPeerOutputPort->u32ChnId, pstChnPeerOutputPort->u32PassId,
              pstChnPeerOutputPort->u32PortId);
    VENC_CHECK_CHN_ID(11569, pstChnCurInputPort->u32ChnId);

    pstChnRes = _MI_VENC_IMPL_GetChnResHandle(pstChnCurInputPort->u32DevId, pstChnCurInputPort->u32ChnId);
    if (!pstChnRes || !pstChnRes->bCreate)
    {
        DBG_WRN(11574, "dev%u chn%u is not created\n", pstChnCurInputPort->u32DevId, pstChnCurInputPort->u32ChnId);
        return MI_ERR_VENC_UNEXIST;
    }
    pstDevRes = pstChnRes->pstDevRes;

    CamOsRtMutexLock(&pstChnRes->stRtMutexLock);

    if (E_MI_SYS_BIND_TYPE_REALTIME == pstChnRes->eBindType)
    {
        CamOsAtomicDecReturn(&pstChnRes->pstDevRes->stAtomNumImiBind);
    }
    else if (E_MI_SYS_BIND_TYPE_HW_RING == pstChnRes->eBindType)
    {
        if (!_MI_VENC_IMPL_IsChipV6())
        {
            CamOsAtomicDecReturn(&pstDevRes->stAtomRingMode);
        }
        else if (E_MI_MODULE_ID_SCL == pstChnPeerOutputPort->eModId && CamOsAtomicRead(&pstChnRes->stAtomRingMode))
        {
            CamOsAtomicDecReturn(&pstChnRes->stAtomRingMode);
        }
    }

    if (E_MI_MODULE_ID_VENC == pstChnPeerOutputPort->eModId)
    {
        MI_VENC_IMPL_ChnRes_t *pstPrevChnRes;
        MHAL_VENC_BindChnInfo_t stBindChnInfo;

        if (pstDevRes)
        {
            pstDevRes->eSubStreamIdx = E_MI_VENC_SUB_STREAM_IDLE;
        }

        pstPrevChnRes = _MI_VENC_IMPL_GetChnResHandle(pstChnPeerOutputPort->u32DevId, pstChnPeerOutputPort->u32ChnId);
        if (!pstPrevChnRes || !pstPrevChnRes->bCreate)
        {
            DBG_ERR(11618, "dev%u chn%u has not created\n", pstChnPeerOutputPort->u32DevId, pstChnPeerOutputPort->u32ChnId);
            goto EXIT;
        }

        CamOsRtMutexUnlock(&pstChnRes->stRtMutexLock);
        CamOsRtMutexLock(&pstPrevChnRes->stRtMutexLock);
        CamOsRtMutexLock(&pstChnRes->stRtMutexLock);
        pstChnRes->pstPrevChnRes = NULL;
        pstPrevChnRes->pstNextChnRes = NULL;
        MHAL_VENC_INIT_PARAM(MHAL_VENC_BindChnInfo_t, stBindChnInfo, 1);
        stBindChnInfo.bBind = FALSE;
        stBindChnInfo.phNextInst = pstChnRes->hInst;
        _MI_VENC_IMPL_MhalVencSetParam(pstPrevChnRes, E_MHAL_VENC_BIND_INSTANCE, (MHAL_VENC_Param_t *)&stBindChnInfo);
        CamOsRtMutexUnlock(&pstPrevChnRes->stRtMutexLock);
    }
    pstChnRes->bBind = FALSE;
    pstChnRes->bStopping = FALSE;

EXIT:
    CamOsRtMutexUnlock(&pstChnRes->stRtMutexLock);
    DBG_EXIT(11640, "dev%u chn%u bBind:%u eBindType:%u s32Ret:0x%x\n", pstChnRes->pstDevRes->u32DevId, pstChnRes->u32ChnId,
             pstChnRes->bBind, pstChnRes->eBindType, s32Ret);
    return s32Ret;
}

MI_S32 MI_VENC_IMPL_OnBindOutputPort(MI_SYS_DRV_HANDLE hDrvHandle, mi_sys_BindChnPort_t *pstChnCurOutputPort, mi_sys_BindChnPort_t *pstChnPeerInputPort, mi_sys_BindSetting_t *pstBindSetting, void *pUsrData)
{
    MI_S32 s32Ret = MI_SUCCESS;

    DBG_ENTER(11658, "pstChnCurOutputPort:(%u %u %u %u %u) pstChnPeerInputPort:(%u %u %u %u %u) pstBindSetting:(%u %u %u %u %u)\n",
              pstChnCurOutputPort->eModId, pstChnCurOutputPort->u32DevId, pstChnCurOutputPort->u32ChnId,
              pstChnCurOutputPort->u32PassId, pstChnCurOutputPort->u32PortId,
              pstChnPeerInputPort->eModId, pstChnPeerInputPort->u32DevId, pstChnPeerInputPort->u32ChnId,
              pstChnPeerInputPort->u32PassId, pstChnPeerInputPort->u32PortId,
              pstBindSetting->u32PitchAlignment, pstBindSetting->u32HPixelAlignment, pstBindSetting->u32VPixelAlignment,
              pstBindSetting->u32BindMode, pstBindSetting->u32RingLineCnt);
    DBG_EXIT(11667, "s32Ret:0x%x\n", s32Ret);
    return s32Ret;
}

MI_S32 MI_VENC_IMPL_OnUnBindOutputPort(MI_SYS_DRV_HANDLE hDrvHandle, mi_sys_BindChnPort_t *pstChnCurOutputPort, mi_sys_BindChnPort_t *pstChnPeerInputPort, void *pUsrData)
{
    MI_S32 s32Ret = MI_SUCCESS;

    DBG_ENTER(11682, "pstChnCurOutputPort:(%u %u %u %u %u) pstChnPeerInputPort:(%u %u %u %u %u)\n",
              pstChnCurOutputPort->eModId, pstChnCurOutputPort->u32DevId, pstChnCurOutputPort->u32ChnId,
              pstChnCurOutputPort->u32PassId, pstChnCurOutputPort->u32PortId,
              pstChnPeerInputPort->eModId, pstChnPeerInputPort->u32DevId, pstChnPeerInputPort->u32ChnId,
              pstChnPeerInputPort->u32PassId, pstChnPeerInputPort->u32PortId);
    DBG_EXIT(11688, "s32Ret:0x%x\n", s32Ret);
    return s32Ret;
}

MI_U32 MI_VENC_IMPL_OnInputPortFrcChanged(MI_SYS_DRV_HANDLE hDrvHandle, mi_sys_BindChnPort_t *pstChnCurInputPort,
                                          mi_sys_FrameRate_t *pstFRC)
{
    MI_VENC_IMPL_ChnRes_t *pstChnRes;
    MI_U32 u32RoundFrcFps;
    MI_U32 u32RoundOrigFps;

    if (pstChnCurInputPort->u32ChnId >= VENC_MAX_CHN_NUM)
    {
        return E_MI_ERR_FAILED;
    }

    pstChnRes = _MI_VENC_IMPL_GetChnResHandle(pstChnCurInputPort->u32DevId, pstChnCurInputPort->u32ChnId);
    if (!pstChnRes || !pstChnRes->bCreate)
    {
        DBG_WRN(11707, "dev%u chn%u is not created\n", pstChnCurInputPort->u32DevId, pstChnCurInputPort->u32ChnId);
        return MI_ERR_VENC_UNEXIST;
    }

    CamOsRtMutexLock(&pstChnRes->stRtMutexLock);

    if (pstChnRes->stDbgFsChnInfo.s32DumpIn > 0 || pstChnRes->stDbgFsChnInfo.s32DumpOut > 0
        || pstChnRes->stDbgFsChnInfo.s32DumpBigIn > 0 || pstChnRes->stDbgFsChnInfo.s32DumpCustMap > 0)
    {
        goto EXIT;
    }

    if (!pstFRC->u32Den || !pstFRC->u32Num)
    {
        pstChnRes->stFrcStat.u32ContinuousCnt = 0;
        goto EXIT;
    }

    u32RoundFrcFps = (pstFRC->u32Num + pstFRC->u32Den / 2) / pstFRC->u32Den;
    u32RoundOrigFps = (pstChnRes->stCtx.u32SrcFrmRateNum + pstChnRes->stCtx.u32SrcFrmRateDen / 2) / pstChnRes->stCtx.u32SrcFrmRateDen;
    if (u32RoundFrcFps <= 1 && u32RoundOrigFps <= 1)
    {
        pstChnRes->stFrcStat.u32ContinuousCnt = 0;
        goto EXIT;
    }

    if (pstFRC->u32Num / pstFRC->u32Den == pstChnRes->stFrcStat.stFrmRate.u32Num / pstChnRes->stFrcStat.stFrmRate.u32Den)
    {
        pstChnRes->stFrcStat.u32ContinuousCnt++;
    }
    else
    {
        pstChnRes->stFrcStat.u32ContinuousCnt = 0;
    }
    pstChnRes->stFrcStat.stFrmRate.u32Num = pstFRC->u32Num;
    pstChnRes->stFrcStat.stFrmRate.u32Den = pstFRC->u32Den;

    if (u32RoundFrcFps * 2 <= u32RoundOrigFps || u32RoundOrigFps * 2 <= u32RoundFrcFps
        || (u32RoundFrcFps != u32RoundOrigFps && pstChnRes->stFrcStat.u32ContinuousCnt > 4))
    {
        MHAL_VENC_ParamInt_t stRealTimeFramrate;

        MHAL_VENC_INIT_PARAM(MHAL_VENC_ParamInt_t, stRealTimeFramrate, 1);
        stRealTimeFramrate.u32Val = u32RoundFrcFps;
        _MI_VENC_IMPL_MhalVencSetParam(pstChnRes, E_MHAL_VENC_REALTIME_FPS, (MHAL_VENC_Param_t *)&stRealTimeFramrate);
    }

EXIT:
    CamOsRtMutexUnlock(&pstChnRes->stRtMutexLock);
    return MI_SUCCESS;
}

MI_BOOL MI_VENC_IMPL_RejectCmdq(MI_SYS_DRV_HANDLE hDrvHandle, MI_U32 u32PassId, MI_U32 *pu32CmdqSize, void *pUsrData)
{
    MI_S32 s32Ret;
    MI_BOOL bRejectCmdq = FALSE;
    MI_VENC_IMPL_DevRes_t *pstDevRes = (MI_VENC_IMPL_DevRes_t *)pUsrData;

    if (_MI_VENC_IMPL_IsAfterChipV3() && _MI_VENC_IMPL_IsH26xDevice(pstDevRes->u32DevId))
    {
        bRejectCmdq = TRUE;
    }

    if (g_eCurrChipIdx >= E_MI_SYS_CHIP_IDX_I6E && g_eCurrChipIdx <= E_MI_SYS_CHIP_IDX_P3
        && !CamOsAtomicRead(&pstDevRes->stAtomNumImiBind))
    {
        bRejectCmdq = TRUE;
    }

    if (_MI_VENC_IMPL_IsAfterChipV4() && !_MI_VENC_IMPL_IsH26xDevice(pstDevRes->u32DevId)
        && CamOsAtomicRead(&pstDevRes->stAtomRingMode))
    {
        bRejectCmdq = FALSE;
    }

    if (!_MI_VENC_IMPL_IsH26xDevice(pstDevRes->u32DevId) && !pstDevRes->apstDrv[E_MI_VENC_DEV_JPEG])
    {
        bRejectCmdq = TRUE;
    }
    else if (!bRejectCmdq)
    {
        MHAL_VENC_INIT_PARAM(MHAL_VENC_ParamInt_t, pstDevRes->stParamIntCmdqBufSize, 1);
        s32Ret = _MI_VENC_IMPL_MhalVencGetDevConfig(pstDevRes, E_MI_VENC_DEV_JPEG, E_MHAL_VENC_HW_CMDQ_BUF_LEN,
                                                    (MHAL_VENC_Param_t *)&pstDevRes->stParamIntCmdqBufSize);
        if (MI_SUCCESS != s32Ret)
        {
            DBG_ERR(11816, "Unable to get cmdq buffer size err:0x%x\n", s32Ret);
            return TRUE;
        }
        pstDevRes->stParamIntCmdqBufSize.u32Val =
            (pstDevRes->stParamIntCmdqBufSize.u32Val + mi_rgn_GetCmdqSize(E_MI_RGN_SRC_TYPE_JPE)) * pstDevRes->u8MaxTaskCnt;
        *pu32CmdqSize = pstDevRes->stParamIntCmdqBufSize.u32Val;
    }

    pstDevRes->stDevPassRes.bRejectCmdq = bRejectCmdq;
    return bRejectCmdq;
}

MI_U32 MI_VENC_IMPL_ResetDevPass(MI_SYS_DRV_HANDLE hDrvHandle, struct MHAL_CMDQ_CmdqInterface_s *pstMHALCMDQ, void *pUsrData)
{
    MI_VENC_IMPL_DevRes_t *pstDevRes = (MI_VENC_IMPL_DevRes_t *)pUsrData;
    MI_VENC_IMPL_ChnRes_t *pstChnRes;
    MI_VENC_IMPL_TaskInfo_t *pstTaskInfo;
    MI_U32 u32ChnId;
    MI_S32 s32Ret = MI_SUCCESS;
    MHAL_VENC_DevReset_t stParamInt;

    pstTaskInfo = CAM_OS_LIST_FIRST_ENTRY(&pstDevRes->list_head_task_info_of_device, MI_VENC_IMPL_TaskInfo_t,
                                          list_entry_task_info_of_device);
    u32ChnId = pstTaskInfo->stNextFreeSpace.u32ChnId;

    pstChnRes = _MI_VENC_IMPL_GetChnResHandle(pstDevRes->u32DevId, u32ChnId);
    if (!pstChnRes || !pstChnRes->bCreate)
    {
        DBG_WRN(11849, "dev%u chn%u is not created.\n", pstDevRes->u32DevId, u32ChnId);
        return MI_ERR_VENC_UNEXIST;
    }
    MI_VENC_BUG_ON(11852, pstChnRes->pstDevRes != pstDevRes);

    if (E_MI_VENC_DEV_JPEG == pstChnRes->eDevType)
    {
        MHAL_VENC_INIT_PARAM(MHAL_VENC_DevReset_t, stParamInt, 1);
        if (pstDevRes)
        {
            CamOsRtMutexLock(&pstDevRes->stRtMutexLock);
        }
        CamOsRtMutexLock(&pstChnRes->stRtMutexLock);
        pstDevRes->bWaitCmdqReset = TRUE;
        s32Ret = _MI_VENC_IMPL_MhalVencSetDevConfig(pstDevRes, pstChnRes->eDevType, E_MHAL_VENC_HW_RESET,
                                                    (MHAL_VENC_Param_t *)&stParamInt);
        pstDevRes->u32CmdqResetCount++;
        CamOsRtMutexUnlock(&pstChnRes->stRtMutexLock);
        if (pstDevRes)
        {
            CamOsRtMutexUnlock(&pstDevRes->stRtMutexLock);
        }
    }
    return s32Ret;
}

static MI_S32 _MI_VENC_IMPL_OnDumpDevAttr(MI_SYS_DEBUG_HANDLE_t handle, MI_U32 u32DevId, void *pUsrData)
{
    MI_VENC_IMPL_DevRes_t *pstDevRes;
    MI_U32 u32MinDevId = u32DevId;
    MI_U32 u32MaxDevId = u32DevId;
    MI_U32 i;
    MI_BOOL bUsed[E_MI_VENC_DEV_ID_MAX];
    MI_U32 u32ChnNum;
    MI_VENC_IMPL_ChnRes_t *pstChnRes;

    for (i = 0; i < E_MI_VENC_DEV_ID_MAX; i++)
    {
        bUsed[i] = FALSE;
        if (!g_stDbgFsGlobal.s32ShowAllDev || !_MI_VENC_IMPL_GetDevResHandle(i))
        {
            continue;
        }
        for (u32ChnNum = 0; u32ChnNum < VENC_MAX_CHN_NUM; u32ChnNum++)
        {
            pstChnRes = _MI_VENC_IMPL_GetChnResHandle(i, u32ChnNum);
            if (pstChnRes && pstChnRes->bCreate && pstChnRes->pstDevRes)
            {
                bUsed[i] = TRUE;
            }
        }
    }

    if (g_stDbgFsGlobal.s32ShowAllDev)
    {
        u32MinDevId = 0;
        u32MaxDevId = E_MI_VENC_DEV_ID_MAX - 1;
        handle.OnPrintOut(handle, "\n------------------------------ All VENC Dev info ------------------------------");
    }

    handle.OnPrintOut(handle, "\n------------------------------- VENC%2d Dev info -------------------------------\n", u32DevId);

    handle.OnPrintOut(handle, "%7s%8s%12s%15s%15s%16s%15s%12s%15s%21s%12s\n", "DevId", "IrqNum", "IsrTotalCnt",
                      "IsrFrmDoneCnt", "IsrBufFullCnt", "IsrSliceDoneCnt", "IsrRingFullCnt", "IsrReEncCnt",
                      "IsrTimeoutCnt", "IsrDuringJpeResetCnt", "IsrOtherCnt");
    for (i = u32MinDevId; i <= u32MaxDevId; i++)
    {
        if (!bUsed[i])
        {
            continue;
        }
        pstDevRes = _MI_VENC_IMPL_GetDevResHandle(i);
        if (!pstDevRes)
        {
            continue;
        }
        handle.OnPrintOut(handle, "%7d", pstDevRes->u32DevId);
        if (i == MI_VENC_DEV_ID_H264_H265_0)
        {
            handle.OnPrintOut(handle, "%4d/%3d", pstDevRes->au32IrqNum[E_MI_VENC_DEV_H264],
                              pstDevRes->au32IrqNum[E_MI_VENC_DEV_H265]);
        }
        else
        {
            handle.OnPrintOut(handle, "%8d", pstDevRes->au32IrqNum[E_MI_VENC_DEV_JPEG]);
        }
        handle.OnPrintOut(handle, "%12d", pstDevRes->u32IsrCnt);
        handle.OnPrintOut(handle, "%15d", pstDevRes->u32FrmDoneIsrCnt);
        handle.OnPrintOut(handle, "%9d,", pstDevRes->u32BufFullIsrCnt);
        handle.OnPrintOut(handle, "%4d", pstDevRes->u32FakeBufFullIsrCnt);
        handle.OnPrintOut(handle, "%16d", pstDevRes->u32SliceDoneIsrCnt);
        handle.OnPrintOut(handle, "%15d", pstDevRes->u32RingFullIsrCnt);
        handle.OnPrintOut(handle, "%12d", pstDevRes->u32ReEncIsrCnt);
        handle.OnPrintOut(handle, "%15d", pstDevRes->u32HwTimeoutIsrCnt);
        handle.OnPrintOut(handle, "%21d", pstDevRes->u32DuringJpeResetIsrCnt);
        handle.OnPrintOut(handle, "%12d\n", pstDevRes->u32OtherIsrCnt);
    }

    handle.OnPrintOut(handle, "%7s%12s%18s%8s%13s\n", "DevId", "MaxTaskCnt", "WorkingTaskCnt", "FPS", "MaxChnNum");
    for (i = u32MinDevId; i <= u32MaxDevId; i++)
    {
        if (!bUsed[i])
        {
            continue;
        }
        pstDevRes = _MI_VENC_IMPL_GetDevResHandle(i);
        if (!pstDevRes)
        {
            continue;
        }
        handle.OnPrintOut(handle, "%7d%12d%18d%5d.%02d%13u\n", pstDevRes->u32DevId, pstDevRes->u8MaxTaskCnt,
                          CamOsAtomicRead(&pstDevRes->stAtomTaskCnt), pstDevRes->_stStat.u16Fps, pstDevRes->_stStat.u16FpsFrac,
                          pstDevRes->u32MaxChnNum);
    }

    handle.OnPrintOut(handle, "%7s%13s%12s%13s%12s%13s%14s%11s%10s%6s%6s\n", "DevId", "SupportRing", "SupportImi",
                      "NeedPadding", "CmdqHandle", "CmdqBufSize", "CmdqResetCnt", "ResetTime", "ResetCnt", "MaxW", "MaxH");
    for (i = u32MinDevId; i <= u32MaxDevId; i++)
    {
        mi_venc_Dev_e eDevType;

        if (!bUsed[i])
        {
            continue;
        }
        eDevType = _MI_VENC_IMPL_IsH26xDevice(i) ? E_MI_VENC_DEV_H264 : E_MI_VENC_DEV_JPEG;
        pstDevRes = _MI_VENC_IMPL_GetDevResHandle(i);
        if (!pstDevRes)
        {
            continue;
        }
        handle.OnPrintOut(handle, "%7d%13d%12d%13d%12p%13x%14d%11d%5d,%4d%6d%6d\n", pstDevRes->u32DevId,
                          pstDevRes->astExtraCaps[eDevType].bExternalRingSupport, pstDevRes->astExtraCaps[eDevType].bImiSupport,
                          pstDevRes->astExtraCaps[eDevType].bNeedPadding, pstDevRes->pstCmdq,
                          pstDevRes->stParamIntCmdqBufSize.u32Val, pstDevRes->u32CmdqResetCount, pstDevRes->u32LastResetTime,
                          pstDevRes->u32SmallResetCount, pstDevRes->u32BigResetCount, pstDevRes->u32DevMaxWidth,
                          pstDevRes->u32DevMaxHeight);
    }

    return MI_SUCCESS;
}

static MI_S32 _MI_VENC_IMPL_OnDumpChannelAttr(MI_SYS_DEBUG_HANDLE_t handle, MI_U32 u32DevId, void *pUsrData)
{
    MI_VENC_IMPL_DevRes_t *pstDevRes;
    MI_VENC_IMPL_ChnRes_t *pstChnRes;
    MI_U32 u32ChnNum;
    MI_U32 u32RoiNum;
    MI_BOOL bRoiInfoFlag = TRUE;
    MI_BOOL bSuperFrmFlag = TRUE;

    pstDevRes = _MI_VENC_IMPL_GetDevResHandle(u32DevId);
    if (!pstDevRes)
    {
        DBG_ERR(12034, "dev%u is not created.\n", u32DevId);
        return MI_ERR_VENC_UNEXIST;
    }

    handle.OnPrintOut(handle, "\n------------------------------- VENC%2d CHN info -------------------------------\n", u32DevId);

    handle.OnPrintOut(handle, "%5s%15s%15s%15s%15s%15s%15s\n", "ChnId", "IsrBufFullCnt", "IsrRingFullCnt", "IsrReEncCnt",
                      "DropInputPos", "DropOutputPos", "RewindType");
    for (u32ChnNum = 0; u32ChnNum < VENC_MAX_CHN_NUM; u32ChnNum++)
    {
        pstChnRes = _MI_VENC_IMPL_GetChnResHandle(u32DevId, u32ChnNum);
        if (!pstChnRes || !pstChnRes->bCreate || !pstChnRes->pstDevRes)
        {
            continue;
        }
        if (!g_stDbgFsGlobal.s32ShowAllDev && pstChnRes->pstDevRes != pstDevRes)
        {
            continue;
        }
        CamOsRtMutexLock(&pstChnRes->stRtMutexLock);
        handle.OnPrintOut(handle, "%5d%9d,%4d%15d%15d%15d%15d%15d\n", u32ChnNum, pstChnRes->u32BufFullIsrCnt,
                          pstChnRes->u32FakeBufFullIsrCnt, pstChnRes->u32SliceDoneIsrCnt, pstChnRes->u32ReEncIsrCnt,
                          pstChnRes->u32ProcDropInputPos, pstChnRes->u32ProcDropOutputPos, pstChnRes->u32ProcRewindFrameType);
        CamOsRtMutexUnlock(&pstChnRes->stRtMutexLock);
    }

    handle.OnPrintOut(handle, "%5s%7s%8s%16s%17s%10s%12s%9s%9s%11s\n", "ChnId", "DevId", "bStart", "bUseReceiveCnt",
                      "ReceiveFrameCnt", "RefMemPA", "RefMemSize", "AlMemPA", "AlMemVA", "AlMemSize");
    for (u32ChnNum = 0; u32ChnNum < VENC_MAX_CHN_NUM; u32ChnNum++)
    {
        pstChnRes = _MI_VENC_IMPL_GetChnResHandle(u32DevId, u32ChnNum);
        if (!pstChnRes || !pstChnRes->bCreate || !pstChnRes->pstDevRes)
        {
            continue;
        }
        if (!g_stDbgFsGlobal.s32ShowAllDev && pstChnRes->pstDevRes != pstDevRes)
        {
            continue;
        }
        CamOsRtMutexLock(&pstChnRes->stRtMutexLock);
        handle.OnPrintOut(handle, "%5d%7d%8d%16d%17d%10llX%12d%9llX%9p%11d\n", u32ChnNum, pstChnRes->pstDevRes->u32DevId,
                          pstChnRes->bStart, pstChnRes->bUseReceiveFrameCnt, pstChnRes->u32ReceiveFrameCnt,
                          pstChnRes->stRefMemInfo.phyAddr, pstChnRes->stRefMemInfo.u32BufSize, pstChnRes->stAlMemInfo.phyAddr,
                          pstChnRes->stAlMemInfo.pVirAddr, pstChnRes->stAlMemInfo.u32BufSize);
        CamOsRtMutexUnlock(&pstChnRes->stRtMutexLock);
    }

    handle.OnPrintOut(handle, "%5s%7s%8s%6s%9s%13s%8s%10s%8s%11s\n", "ChnId", "State", "EnPred", "base", "enhance",
                      "MaxStreamCnt", "Fps_1s", "kbps1s", "Fps10s", "kbps10s");
    for (u32ChnNum = 0; u32ChnNum < VENC_MAX_CHN_NUM; u32ChnNum++)
    {
        pstChnRes = _MI_VENC_IMPL_GetChnResHandle(u32DevId, u32ChnNum);
        if (!pstChnRes || !pstChnRes->bCreate || !pstChnRes->pstDevRes)
        {
            continue;
        }
        if (!g_stDbgFsGlobal.s32ShowAllDev && pstChnRes->pstDevRes != pstDevRes)
        {
            continue;
        }
        CamOsRtMutexLock(&pstChnRes->stRtMutexLock);
        handle.OnPrintOut(handle, "%5d%7d%8d%6d%9d%13d%5d.%02d%10d%5d.%02d%11d\n", u32ChnNum, 0,
                          pstChnRes->stRefParam.bEnablePred, pstChnRes->stRefParam.u32Base, pstChnRes->stRefParam.u32Enhance,
                          pstChnRes->u32MaxStrmCnt, pstChnRes->stStat1s.u16Fps, pstChnRes->stStat1s.u16FpsFrac,
                          pstChnRes->stStat1s.u32Kbps, pstChnRes->stStat10s.u16Fps, pstChnRes->stStat10s.u16FpsFrac,
                          pstChnRes->stStat10s.u32Kbps);
        CamOsRtMutexUnlock(&pstChnRes->stRtMutexLock);
    }

    handle.OnPrintOut(handle, "%5s%9s%15s%15s%15s%15s%19s\n", "ChnId", "QueryCnt", "GetStreamCnt", "RlsStreamCnt",
                      "PollReadyCnt", "PollFailCnt", "InternalRlsCnt");
    for (u32ChnNum = 0; u32ChnNum < VENC_MAX_CHN_NUM; u32ChnNum++)
    {
        pstChnRes = _MI_VENC_IMPL_GetChnResHandle(u32DevId, u32ChnNum);
        if (!pstChnRes || !pstChnRes->bCreate || !pstChnRes->pstDevRes)
        {
            continue;
        }
        if (!g_stDbgFsGlobal.s32ShowAllDev && pstChnRes->pstDevRes != pstDevRes)
        {
            continue;
        }
        CamOsRtMutexLock(&pstChnRes->stRtMutexLock);
        handle.OnPrintOut(handle, "%5d%9d%15d%15d%15d%15d%19d\n", u32ChnNum, pstChnRes->u32QueryCnt, pstChnRes->u32GetStreamCnt,
                          pstChnRes->u32RlsStreamCnt, pstChnRes->u32PollReadyCnt, pstChnRes->u32PollFailCnt,
                          pstChnRes->u32InternalRlsCnt);
        CamOsRtMutexUnlock(&pstChnRes->stRtMutexLock);
    }

    handle.OnPrintOut(handle, "%5s%7s%7s%7s%7s%10s%10s%15s%20s%10s%10s%10s\n", "ChnId", "FrmIdx", "BufW", "BufH", "Stride",
                      "ContentW", "ContentH", "RingStartLine", "RingRealTotalHeight", "YBufSize", "BufSize", "Gradient");
    for (u32ChnNum = 0; u32ChnNum < VENC_MAX_CHN_NUM; u32ChnNum++)
    {
        pstChnRes = _MI_VENC_IMPL_GetChnResHandle(u32DevId, u32ChnNum);
        if (!pstChnRes || !pstChnRes->bCreate || !pstChnRes->pstDevRes)
        {
            continue;
        }
        if (!g_stDbgFsGlobal.s32ShowAllDev && pstChnRes->pstDevRes != pstDevRes)
        {
            continue;
        }
        CamOsRtMutexLock(&pstChnRes->stRtMutexLock);
        handle.OnPrintOut(handle, "%5d%7d%7d%7d%7d%10d%10d%15d%20d%10d%10d%10d\n", u32ChnNum,
                          pstChnRes->stInputBufInfo.u16FrameIdx, pstChnRes->stInputBufInfo.u16Width,
                          pstChnRes->stInputBufInfo.u16Height, pstChnRes->stInputBufInfo.u32Stride[0],
                          pstChnRes->stInputBufInfo.stContentCropWindow.u16Width,
                          pstChnRes->stInputBufInfo.stContentCropWindow.u16Height,
                          pstChnRes->stInputBufInfo.u16RingBufStartLine, pstChnRes->stInputBufInfo.u16RingBufRealTotalHeight,
                          pstChnRes->stInputBufInfo.u32YBufSize, pstChnRes->stInputBufInfo.u32BufSize,
                          pstChnRes->stInputBufInfo.stFrameIspInfo.uIspInfo.u32GlobalGradient);
        CamOsRtMutexUnlock(&pstChnRes->stRtMutexLock);
    }

    for (u32ChnNum = 0; u32ChnNum < VENC_MAX_CHN_NUM; u32ChnNum++)
    {
        pstChnRes = _MI_VENC_IMPL_GetChnResHandle(u32DevId, u32ChnNum);
        if (!pstChnRes || !pstChnRes->bCreate || !pstChnRes->pstDevRes)
        {
            continue;
        }
        if (!g_stDbgFsGlobal.s32ShowAllDev && pstChnRes->pstDevRes != pstDevRes)
        {
            continue;
        }
        CamOsRtMutexLock(&pstChnRes->stRtMutexLock);
        if (pstChnRes->stSuperFrame.eSuperFrmMode != E_MI_VENC_SUPERFRM_NONE)
        {
            if (bSuperFrmFlag)
            {
                handle.OnPrintOut(handle, "%5s%17s%18s%18s%18s\n", "ChnId", "SuperFrmCfgMode", "SuperIFrmBitsThr",
                                  "SuperPFrmBitsThr", "SuperBFrmBitsThr");
                bSuperFrmFlag = FALSE;
            }
            handle.OnPrintOut(handle, "%5d%17d%18d%18d%18d\n", u32ChnNum, pstChnRes->stSuperFrame.eSuperFrmMode,
                              pstChnRes->stSuperFrame.u32SuperIFrmBitsThr, pstChnRes->stSuperFrame.u32SuperPFrmBitsThr,
                              pstChnRes->stSuperFrame.u32SuperBFrmBitsThr);
        }
        CamOsRtMutexUnlock(&pstChnRes->stRtMutexLock);
    }

    for (u32ChnNum = 0; u32ChnNum < VENC_MAX_CHN_NUM; u32ChnNum++)
    {
        pstChnRes = _MI_VENC_IMPL_GetChnResHandle(u32DevId, u32ChnNum);
        if (!pstChnRes || !pstChnRes->bCreate || !pstChnRes->pstDevRes)
        {
            continue;
        }
        if (!g_stDbgFsGlobal.s32ShowAllDev && pstChnRes->pstDevRes != pstDevRes)
        {
            continue;
        }
        CamOsRtMutexLock(&pstChnRes->stRtMutexLock);
        for (u32RoiNum = 0; u32RoiNum < 16; u32RoiNum++)
        {
            if (pstChnRes->astRoiCfg[u32RoiNum].stAttrRoiArea.bEnable == TRUE
                && pstChnRes->astRoiCfg[u32RoiNum].stAttrRoiArea.stRect.u32W)
            {
                if (bRoiInfoFlag)
                {
                    handle.OnPrintOut(handle, "%5s%10s%10s%10s%10s%10s\n", "ChnId", "RoiIdx", "RoiX", "RoiY", "RoiW", "RoiH");
                    bRoiInfoFlag = FALSE;
                }
                handle.OnPrintOut(handle, "%5d%10d%10d%10d%10d%10d\n", u32ChnNum, u32RoiNum,
                                  pstChnRes->astRoiCfg[u32RoiNum].stAttrRoiArea.stRect.u32X,
                                  pstChnRes->astRoiCfg[u32RoiNum].stAttrRoiArea.stRect.u32Y,
                                  pstChnRes->astRoiCfg[u32RoiNum].stAttrRoiArea.stRect.u32W,
                                  pstChnRes->astRoiCfg[u32RoiNum].stAttrRoiArea.stRect.u32H);
            }
        }
        CamOsRtMutexUnlock(&pstChnRes->stRtMutexLock);
    }

    for (u32ChnNum = 0; u32ChnNum < VENC_MAX_CHN_NUM; u32ChnNum++)
    {
        pstChnRes = _MI_VENC_IMPL_GetChnResHandle(u32DevId, u32ChnNum);
        if (!pstChnRes || !pstChnRes->bCreate || !pstChnRes->pstDevRes)
        {
            continue;
        }
        if (!g_stDbgFsGlobal.s32ShowAllDev && pstChnRes->pstDevRes != pstDevRes)
        {
            continue;
        }
        {
            MI_VENC_IMPL_CHNOPS_e eOps;

            CamOsRtMutexLock(&pstChnRes->stRtMutexLock);
            handle.OnPrintOut(handle, "----------------------------chn%u pipeline delay in us----------------------------\n",
                              u32ChnNum);
            handle.OnPrintOut(handle, "%20s%15s%15s%15s%15s\n", "Flow", "Min", "Max", "Avg", "Diff");
            for (eOps = E_MI_VENC_CHNOPS_GET_STREAM; eOps < E_MI_VENC_CHNOPS_MAX; eOps++)
            {
                handle.OnPrintOut(handle, "%20s%15lld%15lld%15lld%15lld\n", _MI_VENC_IMPL_ActionName(eOps),
                                  pstChnRes->stDbgFsChnInfo.astContentPipeDelayInUS[eOps].u64MinTimeInUS,
                                  pstChnRes->stDbgFsChnInfo.astContentPipeDelayInUS[eOps].u64MaxTimeInUS,
                                  pstChnRes->stDbgFsChnInfo.astContentPipeDelayInUS[eOps].u64AvgTimeInUS,
                                  pstChnRes->stDbgFsChnInfo.astContentPipeDelayInUS[eOps].u64DiffTimeInUS);
            }
            CamOsRtMutexUnlock(&pstChnRes->stRtMutexLock);
        }
    }

    for (u32ChnNum = 0; u32ChnNum < VENC_MAX_CHN_NUM; u32ChnNum++)
    {
        pstChnRes = _MI_VENC_IMPL_GetChnResHandle(u32DevId, u32ChnNum);
        if (!pstChnRes || !pstChnRes->bCreate || !pstChnRes->pstDevRes)
        {
            continue;
        }
        if (!g_stDbgFsGlobal.s32ShowAllDev && pstChnRes->pstDevRes != pstDevRes)
        {
            continue;
        }
        CamOsRtMutexLock(&pstChnRes->stRtMutexLock);
        if (pstChnRes->stDbgFsChnInfo.bEnableFlowStat)
        {
            MI_VENC_IMPL_FlowId_e eFlowId;

            handle.OnPrintOut(handle, "------------------chn%d flow stat time interval in us---------------------\n",
                              pstChnRes->u32ChnId);
            handle.OnPrintOut(handle, "%50s%13s%13s%13s%13s%13s\n", "Flow", "Min", "Max", "Avg", "Cur", "StatCnt");
            for (eFlowId = E_MI_VENC_FLOW_ID_START; eFlowId < E_MI_VENC_FLOW_ID_MAX; eFlowId++)
            {
                handle.OnPrintOut(handle, "%50s%13lld%13lld%13lld%13lld%13lld\n", _MI_VENC_IMPL_GetFlowNameById(eFlowId),
                                  pstChnRes->stDbgFsChnInfo.astFlowStatTimeIntvl[eFlowId].u64MinTimeInUS,
                                  pstChnRes->stDbgFsChnInfo.astFlowStatTimeIntvl[eFlowId].u64MaxTimeInUS,
                                  pstChnRes->stDbgFsChnInfo.astFlowStatTimeIntvl[eFlowId].u64AvgTimeInUS,
                                  pstChnRes->stDbgFsChnInfo.astFlowStatTimeIntvl[eFlowId].u64DiffTimeInUS,
                                  pstChnRes->stDbgFsChnInfo.astFlowStatTimeIntvl[eFlowId].u64StatCnt);
            }
        }
        CamOsRtMutexUnlock(&pstChnRes->stRtMutexLock);
    }

    return MI_SUCCESS;
}

static MI_S32 _MI_VENC_IMPL_OnDumpInputPortAttr(MI_SYS_DEBUG_HANDLE_t handle, MI_U32 u32DevId, void *pUsrData)
{
    MI_BOOL bPrintHeader = TRUE;
    MI_VENC_IMPL_ChnRes_t *pstChnRes;
    MI_VENC_IMPL_DevRes_t *pstDevRes;
    MI_U32 u32ChnNum;

    pstDevRes = _MI_VENC_IMPL_GetDevResHandle(u32DevId);
    if (!pstDevRes)
    {
        DBG_ERR(12354, "dev%u is not created.\n", u32DevId);
        return MI_ERR_VENC_UNEXIST;
    }

    handle.OnPrintOut(handle, "----------------------------- InputPort of dev:%2d -----------------------------\n", u32DevId);

    for (u32ChnNum = 0; u32ChnNum < VENC_MAX_CHN_NUM; u32ChnNum++)
    {
        pstChnRes = _MI_VENC_IMPL_GetChnResHandle(u32DevId, u32ChnNum);
        if (!pstChnRes || !pstChnRes->bCreate || !pstChnRes->pstDevRes)
        {
            continue;
        }
        if (!g_stDbgFsGlobal.s32ShowAllDev && pstChnRes->pstDevRes != pstDevRes)
        {
            continue;
        }
        CamOsRtMutexLock(&pstChnRes->stRtMutexLock);
        if (pstChnRes->stChnAttr.stVeAttr.eType >= E_MI_VENC_MODTYPE_MAX)
        {
            CamOsRtMutexUnlock(&pstChnRes->stRtMutexLock);
            return MI_ERR_VENC_ILLEGAL_PARAM;
        }

        if (bPrintHeader)
        {
            if (pstChnRes->stDbgFsChnInfo.bEnableDebugMode)
            {
                handle.OnPrintOut(handle, "%5s%7s%8s%12s%6s%6s%10s%9s%11s%13s%9s%10s%11s%10s%17s\n", "ChnId", "Width", "Height",
                                  "SrcFrmRate", "MaxW", "MaxH", "FrameCnt", "DropCnt", "OflowDrop", "BufFullDrop", "FrcDrop",
                                  "UserDrop", "DebugDrop", "BlockCnt", "StreamIdxErrCnt");
            }
            else
            {
                handle.OnPrintOut(handle, "%5s%7s%8s%12s%6s%6s%10s%9s%10s\n", "ChnId", "Width", "Height", "SrcFrmRate", "MaxW",
                                  "MaxH", "FrameCnt", "DropCnt", "BlockCnt");
            }
            bPrintHeader = FALSE;
        }

        if (pstChnRes->stDbgFsChnInfo.bEnableDebugMode)
        {
            handle.OnPrintOut(handle, "%5d%7d%8d%6d/%-5d%6d%6d%10d%9d%11d%13d%9d%10d%11d%10d%17d\n", u32ChnNum,
                              *pstChnRes->stCtx.pu32W, *pstChnRes->stCtx.pu32H, pstChnRes->stCtx.u32SrcFrmRateNum,
                              pstChnRes->stCtx.u32SrcFrmRateDen, *pstChnRes->stCtx.pu32MaxW, *pstChnRes->stCtx.pu32MaxH,
                              pstChnRes->u32InFrameCnt, pstChnRes->u32InDropCnt, pstChnRes->u32DropForOflow,
                              pstChnRes->u32DropForBufFull, pstChnRes->u32DropForFrc, pstChnRes->u32DropForUser,
                              pstChnRes->u32DropForDebug, pstChnRes->u32InBlockCnt, pstChnRes->u32StreamIdxErrorCnt);
        }
        else
        {
            handle.OnPrintOut(handle, "%5d%7d%8d%6d/%-5d%6d%6d%10d%9d%10d\n", u32ChnNum, *pstChnRes->stCtx.pu32W,
                              *pstChnRes->stCtx.pu32H, pstChnRes->stCtx.u32SrcFrmRateNum, pstChnRes->stCtx.u32SrcFrmRateDen,
                              *pstChnRes->stCtx.pu32MaxW, *pstChnRes->stCtx.pu32MaxH, pstChnRes->u32InFrameCnt,
                              pstChnRes->u32InDropCnt, pstChnRes->u32InBlockCnt);
        }
        CamOsRtMutexUnlock(&pstChnRes->stRtMutexLock);
    }

    return MI_SUCCESS;
}

static MI_S32 _MI_VENC_IMPL_OnDumpOutPortAttr(MI_SYS_DEBUG_HANDLE_t handle, MI_U32 u32DevId, void *pUsrData)
{
    MI_BOOL bPrintHeader = TRUE;
    MI_VENC_IMPL_ChnRes_t *pstChnRes;
    MI_VENC_IMPL_DevRes_t *pstDevRes;
    MI_U32 u32ChnNum;
    MI_U32 u32Grp, u32GrpIdx;
    char *szType;

    pstDevRes = _MI_VENC_IMPL_GetDevResHandle(u32DevId);
    if (!pstDevRes)
    {
        DBG_ERR(12447, "dev%u is not created.\n", u32DevId);
        return MI_ERR_VENC_UNEXIST;
    }

    handle.OnPrintOut(handle, "---------------------------- OutputPort of dev:%2d -----------------------------\n", u32DevId);

    for (u32ChnNum = 0; u32ChnNum < VENC_MAX_CHN_NUM; u32ChnNum++)
    {
        MI_VENC_Attr_t *pstVeAttr;
        MI_U32 u32BufSize;
        MI_U32 u32Profile = 0;
        MI_BOOL bByFrame;
        MI_U32 u32RefNum = 0;

        pstChnRes = _MI_VENC_IMPL_GetChnResHandle(u32DevId, u32ChnNum);
        if (!pstChnRes || !pstChnRes->bCreate || !pstChnRes->pstDevRes)
        {
            continue;
        }
        if (!g_stDbgFsGlobal.s32ShowAllDev && pstChnRes->pstDevRes != pstDevRes)
        {
            continue;
        }

        CamOsRtMutexLock(&pstChnRes->stRtMutexLock);
        pstVeAttr = &pstChnRes->stChnAttr.stVeAttr;
        switch (pstVeAttr->eType)
        {
            case E_MI_VENC_MODTYPE_H264E:
                szType = "H264";
                u32Profile = pstVeAttr->stAttrH264e.u32Profile;
                u32RefNum = pstVeAttr->stAttrH264e.u32RefNum;
                break;
            case E_MI_VENC_MODTYPE_H265E:
                szType = "H265";
                u32Profile = pstVeAttr->stAttrH265e.u32Profile;
                u32RefNum = pstVeAttr->stAttrH265e.u32RefNum;
                break;
            case E_MI_VENC_MODTYPE_JPEGE:
                szType = "JPEG";
                break;
            default:
                szType = "????";
                break;
        }
        u32BufSize = pstChnRes->u32BufSize;
        bByFrame = pstChnRes->stCtx.bByFrame;

        if (pstChnRes->hRingPoolHandle)
        {
            mi_sys_Ringpool_GetRecordUnreadNum(pstChnRes->hRingPoolHandle, pstChnRes->u32ChnId, 0,
                                               &pstChnRes->u32RingBufUnreadCount);
            mi_sys_Ringpool_GetRecordTotalNum(pstChnRes->hRingPoolHandle, pstChnRes->u32ChnId, 0,
                                              &pstChnRes->u32RingBufTotalCount);
        }

        if (bPrintHeader)
        {
            handle.OnPrintOut(handle, "%5s%7s%9s %9s%13s%8s%10s%10s%9s%10s%15s%14s%15s\n", "ChnId", "CODEC", "Profile",
                              "BufSize", "MinAllocSize", "RefNum", "bByFrame", "FrameCnt", "DropCnt", "ReEncCnt",
                              "RingUnreadCnt", "RingTotalCnt", "UsrLockedCnt");
        }
        handle.OnPrintOut(handle, "%5d%7s%9d %9d%13d%8d%10d%10d%9d%10d%15d%14d%15d\n", u32ChnNum, szType, u32Profile,
                          u32BufSize, pstChnRes->u32MinAllocSize, u32RefNum, bByFrame, pstChnRes->u32OutFrameCnt,
                          pstChnRes->u32OutDropCnt, pstChnRes->u32ReEncCnt, pstChnRes->u32RingBufUnreadCount,
                          pstChnRes->u32RingBufTotalCount, CamOsAtomicRead(&pstChnRes->StreamRefCnt));
        bPrintHeader = FALSE;
        CamOsRtMutexUnlock(&pstChnRes->stRtMutexLock);
    }

    for (u32GrpIdx = 0; u32GrpIdx < 8; u32GrpIdx++)
    {
        bPrintHeader = TRUE;
        for (u32ChnNum = 0; u32ChnNum < VENC_MAX_CHN_NUM; u32ChnNum++)
        {
            MI_VENC_RcAttr_t *pstRcAttr;
            MHAL_VENC_ParamRcInfo_t stParamRcInfo;
            MHAL_VENC_RcInfo_t stRc;
            MI_S32 s32Ret;
            char *szRc;
            MI_U32 u32Gop = 0;
            MI_S32 s32IPQPDelta = 0;
            MI_U32 u32MaxBitRate = 0;
            MI_U32 u32ChangePos = 0;
            MI_U32 u32MaxQp = 0;
            MI_U32 u32MinQp = 0;
            MI_U32 u32MaxIQp = 0;
            MI_U32 u32MinIQp = 0;
            MI_U32 u32IQp = 0;
            MI_U32 u32PQp = 0;
            MI_U32 u32MinStillPercent = 0;
            MI_U32 u32MaxStillQp = 0;
            MI_U32 u32MotionSensitivity = 0;
            MI_U32 u32MaxISize = 0;
            MI_U32 u32MaxPSize = 0;
            MI_U32 u32MaxIPProp = 0;
            MI_BOOL bEnableQpMap;
            MI_BOOL bAbsQp;
            MI_BOOL bEnableModeMap;
            MI_U32 u32TargetBits = 0;

            pstChnRes = _MI_VENC_IMPL_GetChnResHandle(u32DevId, u32ChnNum);
            if (!pstChnRes || !pstChnRes->bCreate || !pstChnRes->pstDevRes)
            {
                continue;
            }
            if (!g_stDbgFsGlobal.s32ShowAllDev && pstChnRes->pstDevRes != pstDevRes)
            {
                continue;
            }

            CamOsRtMutexLock(&pstChnRes->stRtMutexLock);
            pstRcAttr = &pstChnRes->stChnAttr.stRcAttr;
            switch (pstRcAttr->eRcMode)
            {
                case E_MI_VENC_RC_MODE_H264FIXQP:
                case E_MI_VENC_RC_MODE_H265FIXQP:
                    u32Grp = 0;
                    break;
                case E_MI_VENC_RC_MODE_H264CBR:
                case E_MI_VENC_RC_MODE_H265CBR:
                    u32Grp = 1;
                    break;
                case E_MI_VENC_RC_MODE_H264VBR:
                case E_MI_VENC_RC_MODE_H265VBR:
                    u32Grp = 2;
                    break;
                case E_MI_VENC_RC_MODE_MJPEGFIXQP:
                    u32Grp = 3;
                    break;
                case E_MI_VENC_RC_MODE_MJPEGCBR:
                    u32Grp = 4;
                    break;
                case E_MI_VENC_RC_MODE_H264AVBR:
                case E_MI_VENC_RC_MODE_H265AVBR:
                    u32Grp = 5;
                    break;
                case E_MI_VENC_RC_MODE_MJPEGVBR:
                    u32Grp = 6;
                    break;
                case E_MI_VENC_RC_MODE_H264UBR:
                case E_MI_VENC_RC_MODE_H265UBR:
                    u32Grp = 7;
                    break;
                default:
                    u32Grp = 100;
                    break;
            }
            if (u32Grp != u32GrpIdx)
            {
                CamOsRtMutexUnlock(&pstChnRes->stRtMutexLock);
                continue;
            }

            switch (pstRcAttr->eRcMode)
            {
                case E_MI_VENC_RC_MODE_H264CBR:
                    u32Gop = pstRcAttr->stAttrH264Cbr.u32Gop;
                    u32MaxBitRate = pstRcAttr->stAttrH264Cbr.u32BitRate;
                    MHAL_VENC_INIT_PARAM(MHAL_VENC_ParamRcInfo_t, stParamRcInfo, 1);
                    stParamRcInfo.eRcMode = E_MHAL_VENC_RC_PARAM_H264CBR;
                    s32Ret = _MI_VENC_IMPL_MhalVencGetParam(pstChnRes, E_MHAL_VENC_264_RC_ADVANCE,
                    (MHAL_VENC_Param_t *)&stParamRcInfo);
                    if (MI_SUCCESS != s32Ret)
                    {
                        DBG_ERR(12647, "dev%u chn%u get param err:0x%x\n", pstChnRes->pstDevRes->u32DevId, pstChnRes->u32ChnId,
                                s32Ret);
                    }
                    s32IPQPDelta = stParamRcInfo.stParamH264Cbr.s32IPQPDelta;
                    u32MaxQp = stParamRcInfo.stParamH264Cbr.u32MaxQp;
                    u32MinQp = stParamRcInfo.stParamH264Cbr.u32MinQp;
                    u32MaxIQp = stParamRcInfo.stParamH264Cbr.u32MaxIQp;
                    u32MinIQp = stParamRcInfo.stParamH264Cbr.u32MinIQp;
                    u32MaxISize = stParamRcInfo.stParamH264Cbr.u32MaxISize;
                    u32MaxPSize = stParamRcInfo.stParamH264Cbr.u32MaxPSize;
                    u32MaxIPProp = stParamRcInfo.stParamH264Cbr.u32MaxIPProp;
                    break;
                case E_MI_VENC_RC_MODE_H264VBR:
                    u32Gop = pstRcAttr->stAttrH264Vbr.u32Gop;
                    u32MaxBitRate = pstRcAttr->stAttrH264Vbr.u32MaxBitRate;
                    u32MaxQp = pstRcAttr->stAttrH264Vbr.u32MaxQp;
                    u32MinQp = pstRcAttr->stAttrH264Vbr.u32MinQp;
                    MHAL_VENC_INIT_PARAM(MHAL_VENC_ParamRcInfo_t, stParamRcInfo, 1);
                    stParamRcInfo.eRcMode = E_MHAL_VENC_RC_PARAM_H264VBR;
                    s32Ret = _MI_VENC_IMPL_MhalVencGetParam(pstChnRes, E_MHAL_VENC_264_RC_ADVANCE,
                    (MHAL_VENC_Param_t *)&stParamRcInfo);
                    if (MI_SUCCESS != s32Ret)
                    {
                        DBG_ERR(12671, "dev%u chn%u get param err:0x%x\n", pstChnRes->pstDevRes->u32DevId, pstChnRes->u32ChnId,
                                s32Ret);
                    }
                    s32IPQPDelta = stParamRcInfo.stParamH264Vbr.s32IPQPDelta;
                    u32ChangePos = stParamRcInfo.stParamH264Vbr.s32ChangePos;
                    u32MaxIQp = stParamRcInfo.stParamH264Vbr.u32MaxIQP;
                    u32MinIQp = stParamRcInfo.stParamH264Vbr.u32MinIQP;
                    u32MaxISize = stParamRcInfo.stParamH264Vbr.u32MaxISize;
                    u32MaxPSize = stParamRcInfo.stParamH264Vbr.u32MaxPSize;
                    u32MaxIPProp = stParamRcInfo.stParamH264Vbr.u32MaxIPProp;
                    break;
                case E_MI_VENC_RC_MODE_H264AVBR:
                    u32Gop = pstRcAttr->stAttrH264Avbr.u32Gop;
                    u32MaxBitRate = pstRcAttr->stAttrH264Avbr.u32MaxBitRate;
                    u32MaxQp = pstRcAttr->stAttrH264Avbr.u32MaxQp;
                    u32MinQp = pstRcAttr->stAttrH264Avbr.u32MinQp;
                    MHAL_VENC_INIT_PARAM(MHAL_VENC_ParamRcInfo_t, stParamRcInfo, 1);
                    stParamRcInfo.eRcMode = E_MHAL_VENC_RC_PARAM_H264AVBR;
                    s32Ret = _MI_VENC_IMPL_MhalVencGetParam(pstChnRes, E_MHAL_VENC_264_RC_ADVANCE,
                    (MHAL_VENC_Param_t *)&stParamRcInfo);
                    if (MI_SUCCESS != s32Ret)
                    {
                        DBG_ERR(12694, "dev%u chn%u get param err:0x%x\n", pstChnRes->pstDevRes->u32DevId, pstChnRes->u32ChnId,
                                s32Ret);
                    }
                    s32IPQPDelta = stParamRcInfo.stParamH264Avbr.s32IPQPDelta;
                    u32ChangePos = stParamRcInfo.stParamH264Avbr.s32ChangePos;
                    u32MaxIQp = stParamRcInfo.stParamH264Avbr.u32MaxIQP;
                    u32MinIQp = stParamRcInfo.stParamH264Avbr.u32MinIQP;
                    u32MinStillPercent = stParamRcInfo.stParamH264Avbr.u32MinStillPercent;
                    u32MaxStillQp = stParamRcInfo.stParamH264Avbr.u32MaxStillQp;
                    u32MotionSensitivity = stParamRcInfo.stParamH264Avbr.u32MotionSensitivity;
                    u32MaxISize = stParamRcInfo.stParamH264Avbr.u32MaxISize;
                    u32MaxPSize = stParamRcInfo.stParamH264Avbr.u32MaxPSize;
                    u32MaxIPProp = stParamRcInfo.stParamH264Avbr.u32MaxIPProp;
                    break;
                case E_MI_VENC_RC_MODE_H264UBR:
                    u32Gop = pstRcAttr->stAttrH264Ubr.u32Gop;
                    u32MaxBitRate = pstRcAttr->stAttrH264Ubr.u32MaxBitRate;
                    u32MaxQp = pstRcAttr->stAttrH264Ubr.u32MaxQp;
                    u32MinQp = pstRcAttr->stAttrH264Ubr.u32MinQp;
                    u32IQp = pstChnRes->stUserEncParam.u8FrameQp;
                    u32TargetBits = pstChnRes->stUserEncParam.u32PicTargetBits;
                    break;
                case E_MI_VENC_RC_MODE_H264FIXQP:
                    u32Gop = pstRcAttr->stAttrH264FixQp.u32Gop;
                    u32IQp = pstRcAttr->stAttrH264FixQp.u32IQp;
                    u32PQp = pstRcAttr->stAttrH264FixQp.u32PQp;
                    break;
                case E_MI_VENC_RC_MODE_H265CBR:
                    u32Gop = pstRcAttr->stAttrH265Cbr.u32Gop;
                    u32MaxBitRate = pstRcAttr->stAttrH265Cbr.u32BitRate;
                    MHAL_VENC_INIT_PARAM(MHAL_VENC_ParamRcInfo_t, stParamRcInfo, 1);
                    stParamRcInfo.eRcMode = E_MHAL_VENC_RC_PARAM_H265CBR;
                    s32Ret = _MI_VENC_IMPL_MhalVencGetParam(pstChnRes, E_MHAL_VENC_265_RC_ADVANCE,
                    (MHAL_VENC_Param_t *)&stParamRcInfo);
                    if (MI_SUCCESS != s32Ret)
                    {
                        DBG_ERR(12733, "dev%u chn%u get param err:0x%x\n", pstChnRes->pstDevRes->u32DevId, pstChnRes->u32ChnId,
                                s32Ret);
                    }
                    s32IPQPDelta = stParamRcInfo.stParamH265Cbr.s32IPQPDelta;
                    u32MaxQp = stParamRcInfo.stParamH265Cbr.u32MaxQp;
                    u32MinQp = stParamRcInfo.stParamH265Cbr.u32MinQp;
                    u32MaxIQp = stParamRcInfo.stParamH265Cbr.u32MaxIQp;
                    u32MinIQp = stParamRcInfo.stParamH265Cbr.u32MinIQp;
                    u32MaxISize = stParamRcInfo.stParamH265Cbr.u32MaxISize;
                    u32MaxPSize = stParamRcInfo.stParamH265Cbr.u32MaxPSize;
                    u32MaxIPProp = stParamRcInfo.stParamH265Cbr.u32MaxIPProp;
                    break;
                case E_MI_VENC_RC_MODE_H265VBR:
                    u32Gop = pstRcAttr->stAttrH265Vbr.u32Gop;
                    u32MaxBitRate = pstRcAttr->stAttrH265Vbr.u32MaxBitRate;
                    u32MaxQp = pstRcAttr->stAttrH265Vbr.u32MaxQp;
                    u32MinQp = pstRcAttr->stAttrH265Vbr.u32MinQp;
                    MHAL_VENC_INIT_PARAM(MHAL_VENC_ParamRcInfo_t, stParamRcInfo, 1);
                    stParamRcInfo.eRcMode = E_MHAL_VENC_RC_PARAM_H265VBR;
                    s32Ret = _MI_VENC_IMPL_MhalVencGetParam(pstChnRes, E_MHAL_VENC_265_RC_ADVANCE,
                    (MHAL_VENC_Param_t *)&stParamRcInfo);
                    if (MI_SUCCESS != s32Ret)
                    {
                        DBG_ERR(12757, "dev%u chn%u get param err:0x%x\n", pstChnRes->pstDevRes->u32DevId, pstChnRes->u32ChnId,
                                s32Ret);
                    }
                    s32IPQPDelta = stParamRcInfo.stParamH265Vbr.s32IPQPDelta;
                    u32ChangePos = stParamRcInfo.stParamH265Vbr.s32ChangePos;
                    u32MaxIQp = stParamRcInfo.stParamH265Vbr.u32MaxIQP;
                    u32MinIQp = stParamRcInfo.stParamH265Vbr.u32MinIQP;
                    u32MaxISize = stParamRcInfo.stParamH265Vbr.u32MaxISize;
                    u32MaxPSize = stParamRcInfo.stParamH265Vbr.u32MaxPSize;
                    u32MaxIPProp = stParamRcInfo.stParamH265Vbr.u32MaxIPProp;
                    break;
                case E_MI_VENC_RC_MODE_H265AVBR:
                    u32Gop = pstRcAttr->stAttrH265Avbr.u32Gop;
                    u32MaxBitRate = pstRcAttr->stAttrH265Avbr.u32MaxBitRate;
                    u32MaxQp = pstRcAttr->stAttrH265Avbr.u32MaxQp;
                    u32MinQp = pstRcAttr->stAttrH265Avbr.u32MinQp;
                    MHAL_VENC_INIT_PARAM(MHAL_VENC_ParamRcInfo_t, stParamRcInfo, 1);
                    stParamRcInfo.eRcMode = E_MHAL_VENC_RC_PARAM_H265AVBR;
                    s32Ret = _MI_VENC_IMPL_MhalVencGetParam(pstChnRes, E_MHAL_VENC_265_RC_ADVANCE,
                    (MHAL_VENC_Param_t *)&stParamRcInfo);
                    if (MI_SUCCESS != s32Ret)
                    {
                        DBG_ERR(12780, "dev%u chn%u get param err:0x%x\n", pstChnRes->pstDevRes->u32DevId, pstChnRes->u32ChnId,
                                s32Ret);
                    }
                    s32IPQPDelta = stParamRcInfo.stParamH265Avbr.s32IPQPDelta;
                    u32ChangePos = stParamRcInfo.stParamH265Avbr.s32ChangePos;
                    u32MaxIQp = stParamRcInfo.stParamH265Avbr.u32MaxIQP;
                    u32MinIQp = stParamRcInfo.stParamH265Avbr.u32MinIQP;
                    u32MinStillPercent = stParamRcInfo.stParamH265Avbr.u32MinStillPercent;
                    u32MaxStillQp = stParamRcInfo.stParamH265Avbr.u32MaxStillQp;
                    u32MotionSensitivity = stParamRcInfo.stParamH265Avbr.u32MotionSensitivity;
                    u32MaxISize = stParamRcInfo.stParamH265Avbr.u32MaxISize;
                    u32MaxPSize = stParamRcInfo.stParamH265Avbr.u32MaxPSize;
                    u32MaxIPProp = stParamRcInfo.stParamH265Avbr.u32MaxIPProp;
                    break;
                case E_MI_VENC_RC_MODE_H265UBR:
                    u32Gop = pstRcAttr->stAttrH265Ubr.u32Gop;
                    u32MaxBitRate = pstRcAttr->stAttrH265Ubr.u32MaxBitRate;
                    u32MaxQp = pstRcAttr->stAttrH265Ubr.u32MaxQp;
                    u32MinQp = pstRcAttr->stAttrH265Ubr.u32MinQp;
                    u32IQp = pstChnRes->stUserEncParam.u8FrameQp;
                    u32TargetBits = pstChnRes->stUserEncParam.u32PicTargetBits;
                    break;
                case E_MI_VENC_RC_MODE_H265FIXQP:
                    u32Gop = pstRcAttr->stAttrH265FixQp.u32Gop;
                    u32IQp = pstRcAttr->stAttrH265FixQp.u32IQp;
                    u32PQp = pstRcAttr->stAttrH265FixQp.u32PQp;
                    break;
                case E_MI_VENC_RC_MODE_MJPEGFIXQP:
                    MHAL_VENC_INIT_PARAM(MHAL_VENC_RcInfo_t, stRc, 3);
                    s32Ret = _MI_VENC_IMPL_MhalVencGetParam(pstChnRes, E_MHAL_VENC_JPEG_RC, (MHAL_VENC_Param_t *)&stRc);
                    if (MI_SUCCESS != s32Ret)
                    {
                        DBG_ERR(12816, "dev%u chn%u get param err:0x%x\n", pstChnRes->pstDevRes->u32DevId, pstChnRes->u32ChnId,
                                s32Ret);
                    }
                    u32IQp = stRc.stAttrMJPGFixQp.u32Qfactor;
                    break;
                case E_MI_VENC_RC_MODE_MJPEGCBR:
                    MHAL_VENC_INIT_PARAM(MHAL_VENC_RcInfo_t, stRc, 3);
                    s32Ret = _MI_VENC_IMPL_MhalVencGetParam(pstChnRes, E_MHAL_VENC_JPEG_RC, (MHAL_VENC_Param_t *)&stRc);
                    if (MI_SUCCESS != s32Ret)
                    {
                        DBG_ERR(12828, "dev%u chn%u get param err:0x%x\n", pstChnRes->pstDevRes->u32DevId, pstChnRes->u32ChnId,
                                s32Ret);
                    }
                    u32MaxBitRate = stRc.stAttrMJPGCbr.u32BitRate;
                    u32MaxIQp = stRc.stAttrMJPGCbr.u32MaxQfactor;
                    u32MinIQp = stRc.stAttrMJPGCbr.u32MinQfactor;
                    break;
                case E_MI_VENC_RC_MODE_MJPEGVBR:
                    MHAL_VENC_INIT_PARAM(MHAL_VENC_RcInfo_t, stRc, 3);
                    s32Ret = _MI_VENC_IMPL_MhalVencGetParam(pstChnRes, E_MHAL_VENC_JPEG_RC, (MHAL_VENC_Param_t *)&stRc);
                    if (MI_SUCCESS != s32Ret)
                    {
                        DBG_ERR(12842, "dev%u chn%u get param err:0x%x\n", pstChnRes->pstDevRes->u32DevId, pstChnRes->u32ChnId,
                                s32Ret);
                    }
                    u32MaxBitRate = stRc.stAttrMJPGVbr.u32MaxBitRate;
                    u32MaxIQp = stRc.stAttrMJPGVbr.u32MaxQfactor;
                    u32MinIQp = stRc.stAttrMJPGVbr.u32MinQfactor;
                    u32ChangePos = stRc.stAttrMJPGVbr.s32ChangePos;
                    break;
                default:
                    break;
            }

            bEnableQpMap = pstChnRes->bEnableQpMap;
            bAbsQp = pstChnRes->bAbsQp;
            bEnableModeMap = pstChnRes->bEnableModeMap;

            switch (pstRcAttr->eRcMode)
            {
                case E_MI_VENC_RC_MODE_H264CBR:
                case E_MI_VENC_RC_MODE_H265CBR:
                    szRc = "CBR";
                    if (bPrintHeader)
                    {
                        handle.OnPrintOut(handle, "%5s%8s%5s%11s%11s%7s%7s%8s%8s%10s%10s%10s%7s%7s%9s\n", "ChnId", "RateCtl",
                                          "GOP", "MaxBitrate", "IPQPDelta", "MaxQp", "MinQp", "MaxIQp", "MinIQp", "MaxISize",
                                          "MaxPSize", "MaxIPProp", "QpMap", "AbsQp", "ModeMap");
                    }
                    handle.OnPrintOut(handle, "%5d%8s%5d%11d%11d%7d%7d%8d%8d%10d%10d%10d%7d%7d%9d\n", u32ChnNum, szRc, u32Gop,
                                      u32MaxBitRate, s32IPQPDelta, u32MaxQp, u32MinQp, u32MaxIQp, u32MinIQp, u32MaxISize,
                                      u32MaxPSize, u32MaxIPProp, bEnableQpMap, bAbsQp, bEnableModeMap);
                    break;
                case E_MI_VENC_RC_MODE_H264VBR:
                case E_MI_VENC_RC_MODE_H265VBR:
                    szRc = "VBR";
                    if (bPrintHeader)
                    {
                        handle.OnPrintOut(handle, "%5s%8s%5s%11s%11s%7s%7s%8s%8s%10s%10s%10s%11s%7s%7s%9s\n", "ChnId",
                                          "RateCtl", "GOP", "MaxBitrate", "IPQPDelta", "MaxQp", "MinQp", "MaxIQp", "MinIQp",
                                          "MaxISize", "MaxPSize", "MaxIPProp", "ChangePos", "QpMap", "AbsQp", "ModeMap");
                    }
                    handle.OnPrintOut(handle, "%5d%8s%5d%11d%11d%7d%7d%8d%8d%10d%10d%10d%11d%7d%7d%9d\n", u32ChnNum, szRc,
                                      u32Gop, u32MaxBitRate, s32IPQPDelta, u32MaxQp, u32MinQp, u32MaxIQp, u32MinIQp,
                                      u32MaxISize, u32MaxPSize, u32MaxIPProp, u32ChangePos, bEnableQpMap, bAbsQp, bEnableModeMap);
                    break;
                case E_MI_VENC_RC_MODE_H264FIXQP:
                case E_MI_VENC_RC_MODE_H265FIXQP:
                    szRc = "FixQP";
                    if (bPrintHeader)
                    {
                        handle.OnPrintOut(handle, "%5s%8s%5s%6s%6s%7s%7s%9s\n", "ChnId", "RateCtl", "GOP", "QP.I", "QP.P",
                                          "QpMap", "AbsQp", "ModeMap");
                    }
                    handle.OnPrintOut(handle, "%5d%8s%5d%6d%6d%7d%7d%9d\n", u32ChnNum, szRc, u32Gop, u32IQp, u32PQp,
                                      bEnableQpMap, bAbsQp, bEnableModeMap);
                    break;
                case E_MI_VENC_RC_MODE_H264AVBR:
                case E_MI_VENC_RC_MODE_H265AVBR:
                    szRc = "AVBR";
                    if (bPrintHeader)
                    {
                        handle.OnPrintOut(handle, "%5s%8s%5s%11s%11s%7s%7s%8s%8s%11s%10s%12s%12s%9s%9s%10s%7s%7s%9s\n", "ChnId",
                                          "RateCtl", "GOP", "MaxBitrate", "IPQPDelta", "MaxQp", "MinQp", "MaxIQp", "MinIQp",
                                          "ChangePos", "MinStPct", "MaxStillQp", "MotionSens", "MaxISize", "MaxPSize",
                                          "MaxIPProp", "QpMap", "AbsQp", "ModeMap");
                    }
                    handle.OnPrintOut(handle, "%5d%8s%5d%11d%11d%7d%7d%8d%8d%11d%10d%12d%12d%9d%9d%10d%7d%7d%9d\n", u32ChnNum,
                                      szRc, u32Gop, u32MaxBitRate, s32IPQPDelta, u32MaxQp, u32MinQp, u32MaxIQp, u32MinIQp,
                                      u32ChangePos, u32MinStillPercent, u32MaxStillQp, u32MotionSensitivity, u32MaxISize,
                                      u32MaxPSize, u32MaxIPProp, bEnableQpMap, bAbsQp, bEnableModeMap);
                    break;
                case E_MI_VENC_RC_MODE_H264UBR:
                case E_MI_VENC_RC_MODE_H265UBR:
                    szRc = "UBR";
                    if (bPrintHeader)
                    {
                        handle.OnPrintOut(handle, "%5s%8s%5s%11s%7s%7s%9s%12s\n", "ChnId", "RateCtl", "GOP", "MaxBitrate",
                                          "MaxQp", "MinQp", "FrameQp", "TargetBits");
                    }
                    handle.OnPrintOut(handle, "%5d%8s%5d%11d%7d%7d%9d%12d\n", u32ChnNum, szRc, u32Gop, u32MaxBitRate, u32MaxQp,
                                      u32MinQp, u32IQp, u32TargetBits);
                    break;
                case E_MI_VENC_RC_MODE_MJPEGFIXQP:
                    szRc = "FixQP";
                    if (bPrintHeader)
                    {
                        handle.OnPrintOut(handle, "%5s%9s%9s\n", "ChnId", "RateCtl", "Qfactor");
                    }
                    handle.OnPrintOut(handle, "%5d%9s%9d\n", u32ChnNum, szRc, u32IQp);
                    break;
                case E_MI_VENC_RC_MODE_MJPEGCBR:
                    szRc = "CBR";
                    if (bPrintHeader)
                    {
                        handle.OnPrintOut(handle, "%5s%9s%9s%12s%12s\n", "ChnId", "RateCtl", "Bitrate", "MaxQfactor", "MinQfactor");
                    }
                    handle.OnPrintOut(handle, "%5d%9s%9d%12d%12d\n", u32ChnNum, szRc, u32MaxBitRate, u32MaxIQp, u32MinIQp);
                    break;
                case E_MI_VENC_RC_MODE_MJPEGVBR:
                    szRc = "VBR";
                    if (bPrintHeader)
                    {
                        handle.OnPrintOut(handle, "%5s%9s%9s%12s%12s%11s\n", "ChnId", "RateCtl", "Bitrate", "MaxQfactor",
                                          "MinQfactor", "ChangePos");
                    }
                    handle.OnPrintOut(handle, "%5d%9s%9d%12d%12d%11d\n", u32ChnNum, szRc, u32MaxBitRate, u32MaxIQp, u32MinIQp,
                                      u32ChangePos);
                    break;
                default:
                    if (bPrintHeader)
                    {
                        handle.OnPrintOut(handle, "%5s\n", "ChnId");
                    }
                    handle.OnPrintOut(handle, "%5d\n", u32ChnNum);
                    break;
            }
            bPrintHeader = FALSE;
            CamOsRtMutexUnlock(&pstChnRes->stRtMutexLock);
        }
    }

    return MI_SUCCESS;
}

static MI_BOOL _MI_VENC_IMPL_IsHelp(MI_U8 *szArg1)
{
    if (szArg1 && (strcmp("-h", (char *)szArg1) == 0 || strcmp("help", (char *)szArg1) == 0))
    {
        return TRUE;
    }
    return FALSE;
}

static inline MI_S32 _MI_VENC_IMPL_ProcDbgfsInt(MI_SYS_DEBUG_HANDLE_t handle, MI_U32 u32DevId, MI_U8 argc, MI_U8 **argv,
                                                MI_VENC_IMPL_DbgFsCmd_t *const pstDbgFsCmd, MI_S32 *ps32Value, MI_S32 s32Min,
                                                MI_S32 s32Max, char *szHelp)
{
    MI_S32 s32;

    if (!pstDbgFsCmd)
    {
        return MI_ERR_VENC_NULL_PTR;
    }

    if (argc != pstDbgFsCmd->u8MaxArgc || (argc >= 2 && _MI_VENC_IMPL_IsHelp(argv[1])))
    {
        handle.OnPrintOut(handle, "\n%s %s", pstDbgFsCmd->szName, szHelp);
        return MI_ERR_VENC_UNDEFINED;
    }

    if (strcmp("-g", (char *)argv[1]) == 0 || strcmp("get", (char *)argv[1]) == 0)
    {
        handle.OnPrintOut(handle, "dev:%d %s=%d\n", u32DevId, pstDbgFsCmd->szName, *ps32Value);
        return MI_SUCCESS;
    }

    if (sscanf((char *)argv[1], "%d", &s32) != 1)
    {
        handle.OnPrintOut(handle, "[ERROR] dev:%d argc:%d, argument error\n", u32DevId, argc);
        return MI_SUCCESS;
    }

    if (s32 < s32Min)
    {
        s32 = s32Min;
    }
    else if (s32 > s32Max)
    {
        s32 = s32Max;
    }
    *ps32Value = s32;
    handle.OnPrintOut(handle, "dev:%d set %s to %d\n", u32DevId, pstDbgFsCmd->szName, s32);
    return MI_SUCCESS;
}

static MI_S32 _MI_VENC_IMPL_ProcDumpIn(MI_SYS_DEBUG_HANDLE_t handle, MI_U32 u32DevId, MI_U8 argc, MI_U8 **argv,
                                       void *pUsrData)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_VENC_IMPL_DbgFsCmd_t *const pstDbgFsCmd = gp_stProcDumpIn;
    MI_U8 u8Argc = pstDbgFsCmd ? pstDbgFsCmd->u8MaxArgc : 1;
    MI_S32 s32ChnId;
    MI_VENC_IMPL_ChnRes_t *pstChnRes;

    if (argc != u8Argc || (argc >= 2 && _MI_VENC_IMPL_IsHelp(argv[1])))
    {
        handle.OnPrintOut(handle, "\n"
                                  "dump input buffer\n"
                                  "param:dump_in $channel_num $frame_num $dump_path\n"
                                  "For example:\n"
                                  "echo dump_in 0 10 /mnt > /proc/mi_modules/mi_venc/mi_venc0\n");
        return s32Ret;
    }

    sscanf((char *)argv[1], "%d", &s32ChnId);
    if (s32ChnId < 0 || s32ChnId >= VENC_MAX_CHN_NUM)
    {
        handle.OnPrintOut(handle, "[ERROR] chn:%d error\n", s32ChnId);
        return MI_ERR_VENC_ILLEGAL_PARAM;
    }

    pstChnRes = _MI_VENC_IMPL_GetChnResHandle(u32DevId, s32ChnId);
    if (!pstChnRes || !pstChnRes->bCreate)
    {
        handle.OnPrintOut(handle, "[ERROR] dev:%d chn:%d not created error\n", u32DevId, s32ChnId);
        return MI_ERR_VENC_UNEXIST;
    }

    sscanf((char *)argv[2], "%d", &pstChnRes->stDbgFsChnInfo.s32DumpIn);
    if (pstChnRes->stDbgFsChnInfo.s32DumpIn > 0)
    {
        CamOsPrintf("[%s %d]dump chn%d %d input frames\n", "", 13110, s32ChnId, pstChnRes->stDbgFsChnInfo.s32DumpIn);
    }

    memset(pstChnRes->stDbgFsChnInfo.szDumpInPath, 0, sizeof(pstChnRes->stDbgFsChnInfo.szDumpInPath));
    CamOsSnprintf(pstChnRes->stDbgFsChnInfo.szDumpInPath, sizeof(pstChnRes->stDbgFsChnInfo.szDumpInPath), "%s", argv[3]);
    CamOsPrintf("[%s %d]dump dev%d chn%d output path[%s]\n", "", 13115, u32DevId, s32ChnId, pstChnRes->stDbgFsChnInfo.szDumpInPath);

    return s32Ret;
}

static MI_S32 _MI_VENC_IMPL_ProcDumpOut(MI_SYS_DEBUG_HANDLE_t handle, MI_U32 u32DevId, MI_U8 argc, MI_U8 **argv,
                                        void *pUsrData)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_S32 s32ChnId;
    MI_VENC_IMPL_ChnRes_t *pstChnRes;
    MI_U64 u64Pts = 0;
    MI_BOOL bDumpFromIdr = FALSE;
    MI_VENC_IMPL_DbgFsCmd_t *const pstDbgFsCmd = gp_stProcDumpOut;
    MI_U8 u8Argc = pstDbgFsCmd ? pstDbgFsCmd->u8MaxArgc : 1;

    if ((argc != u8Argc && argc != u8Argc - 1) || (argc >= 2 && _MI_VENC_IMPL_IsHelp(argv[1])))
    {
        handle.OnPrintOut(handle, "\n"
                                  "dump output stream\n"
                                  "param:dump_out $channel_num $frame_num $dump_path [$dump_from_idr]\n"
                                  "For example:\n"
                                  "h264/h265:echo dump_out 0 100 /mnt > /proc/mi_modules/mi_venc/mi_venc0\n"
                                  "jpeg:echo dump_out 0 100 /mnt > /proc/mi_modules/mi_venc/mi_venc8\n"
                                  "h264/h265 dump from IDR:echo dump_out 0 100 /mnt 1 > /proc/mi_modules/mi_venc/mi_venc0\n");
        return s32Ret;
    }

    sscanf((char *)argv[1], "%d", &s32ChnId);
    if (s32ChnId < 0 || s32ChnId >= VENC_MAX_CHN_NUM)
    {
        handle.OnPrintOut(handle, "[ERROR] chn:%d error\n", s32ChnId);
        return MI_ERR_VENC_ILLEGAL_PARAM;
    }

    pstChnRes = _MI_VENC_IMPL_GetChnResHandle(u32DevId, s32ChnId);
    if (!pstChnRes || !pstChnRes->bCreate)
    {
        handle.OnPrintOut(handle, "[ERROR] dev:%d chn:%d not created error\n", u32DevId, s32ChnId);
        return MI_ERR_VENC_UNEXIST;
    }

    sscanf((char *)argv[2], "%d", &pstChnRes->stDbgFsChnInfo.s32DumpOut);
    if (pstChnRes->stDbgFsChnInfo.s32DumpOut > 0)
    {
        CamOsPrintf("[%s %d]dev%u chn%d dump %d output frames\n", "", 13162, u32DevId, s32ChnId, pstChnRes->stDbgFsChnInfo.s32DumpOut);
    }

    memset(pstChnRes->stDbgFsChnInfo.szDumpOutPath, 0, sizeof(pstChnRes->stDbgFsChnInfo.szDumpOutPath));
    mi_sys_GetCurPts(&u64Pts);
    if (_MI_VENC_IMPL_IsH26xDevice(u32DevId))
    {
        CamOsSnprintf(pstChnRes->stDbgFsChnInfo.szDumpOutPath, sizeof(pstChnRes->stDbgFsChnInfo.szDumpOutPath),
                      "%s/output_dev%dchn%02d_fmt%u_pts%llu.es", argv[3], u32DevId, s32ChnId, pstChnRes->eInputFormat, u64Pts);
    }
    else
    {
        CamOsSnprintf(pstChnRes->stDbgFsChnInfo.szDumpOutPath, sizeof(pstChnRes->stDbgFsChnInfo.szDumpOutPath),
                      "%s/output_dev%dchn%02d_fmt%u_pts%llu.jpg", argv[3], u32DevId, s32ChnId, pstChnRes->eInputFormat, u64Pts);
    }
    CamOsPrintf("[%s %d]dev%u chn%d dump output path:%s\n", "", 13179, u32DevId, s32ChnId, pstChnRes->stDbgFsChnInfo.szDumpOutPath);

    if (argc >= 5)
    {
        sscanf((char *)argv[4], "%hhd", &bDumpFromIdr);
    }
    if (bDumpFromIdr)
    {
        CamOsPrintf("[%s %d]dev%u chn%u start to dump output until meet IDR\n", "", 13188, u32DevId, s32ChnId);
    }
    else
    {
        CamOsPrintf("[%s %d]dev%u chn%u start to dump output now\n", "", 13192, u32DevId, s32ChnId);
        pstChnRes->stDbgFsChnInfo.bStartDumpOut = TRUE;
    }

    return s32Ret;
}

static MI_S32 _MI_VENC_IMPL_ProcDumpInBig(MI_SYS_DEBUG_HANDLE_t handle, MI_U32 u32DevId, MI_U8 argc, MI_U8 **argv,
                                          void *pUsrData)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_S32 s32ChnId;
    MI_VENC_IMPL_ChnRes_t *pstChnRes;
    MI_VENC_IMPL_DbgFsCmd_t *const pstDbgFsCmd = gp_stProcDumpInBig;
    MI_U8 u8Argc = pstDbgFsCmd ? pstDbgFsCmd->u8MaxArgc : 1;

    if ((argc != u8Argc && argc != u8Argc - 1) || (argc >= 2 && _MI_VENC_IMPL_IsHelp(argv[1])))
    {
        handle.OnPrintOut(handle, "\n"
                                  "param:dump_in_big $channel_num $frame_num $dump_path [$enc_size_threshold]\n"
                                  "For example:\n"
                                  "echo dump_in_big 0 10 /mnt > /proc/mi_modules/mi_venc/mi_venc0\n"
                                  "or echo dump_in_big 0 10 /mnt 100000 > /proc/mi_modules/mi_venc/mi_venc0\n");
        return s32Ret;
    }

    sscanf((char *)argv[1], "%d", &s32ChnId);
    if (s32ChnId < 0 || s32ChnId >= VENC_MAX_CHN_NUM)
    {
        handle.OnPrintOut(handle, "[ERROR] chn:%d error\n", s32ChnId);
        return MI_ERR_VENC_ILLEGAL_PARAM;
    }

    pstChnRes = _MI_VENC_IMPL_GetChnResHandle(u32DevId, s32ChnId);
    if (!pstChnRes || !pstChnRes->bCreate)
    {
        handle.OnPrintOut(handle, "[ERROR] dev:%d chn:%d not created error\n", u32DevId, s32ChnId);
        return MI_ERR_VENC_UNEXIST;
    }

    if (argc >= 3)
    {
        sscanf((char *)argv[2], "%d", &pstChnRes->stDbgFsChnInfo.s32DumpBigIn);
        if (pstChnRes->stDbgFsChnInfo.s32DumpBigIn > 0)
        {
            CamOsPrintf("[%s %d]dump chn%d %d big input frames\n", "", 13239, s32ChnId, pstChnRes->stDbgFsChnInfo.s32DumpBigIn);
        }

        if (argc >= 4)
        {
            memset(pstChnRes->stDbgFsChnInfo.szDumpBigInPath, 0, sizeof(pstChnRes->stDbgFsChnInfo.szDumpBigInPath));
            CamOsSnprintf(pstChnRes->stDbgFsChnInfo.szDumpBigInPath, sizeof(pstChnRes->stDbgFsChnInfo.szDumpBigInPath), "%s",
                          argv[3]);
            CamOsPrintf("[%s %d]dump chn%d output path:%s\n", "", 13247, s32ChnId, pstChnRes->stDbgFsChnInfo.szDumpBigInPath);

            if (argc >= 5)
            {
                sscanf((char *)argv[4], "%d", &pstChnRes->stDbgFsChnInfo.u32DumpBigInEncSize);
                CamOsPrintf("[%s %d]dump chn%d big input enc size:%d\n", "", 13253, s32ChnId,
                            pstChnRes->stDbgFsChnInfo.u32DumpBigInEncSize);
            }
        }
    }

    return s32Ret;
}

static MI_S32 _MI_VENC_IMPL_ProcDumpDram(MI_SYS_DEBUG_HANDLE_t handle, MI_U32 u32DevId, MI_U8 argc, MI_U8 **argv,
                                         void *pUsrData)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_VENC_IMPL_DbgFsCmd_t *const pstDbgFsCmd = gp_stProcDumpDram;
    MI_U8 u8Argc = pstDbgFsCmd ? pstDbgFsCmd->u8MaxArgc : 1;
    MI_S32 s32ChnId;
    char szDumpInPath[128] = {0};
    char szFn[128] = {0};
    MI_VENC_IMPL_DevRes_t *pstDevRes;
    MI_VENC_IMPL_ChnRes_t *pstChnRes;
    MI_U64 u64pts = 0;
    void *pVirAddr;
    MI_U64 phyAddr;
    MI_U32 u32BufSize;
    int index;

    if (argc != u8Argc || (argc >= 2 && _MI_VENC_IMPL_IsHelp(argv[1])))
    {
        handle.OnPrintOut(handle, "\n"
                                  "param:dump_dram $channel_num $dump_path\n"
                                  "For example:\n"
                                  "echo dump_dram 0 /mnt > /proc/mi_modules/mi_venc/mi_venc0\n");
        return s32Ret;
    }

    sscanf((char *)argv[1], "%d", &s32ChnId);
    if (s32ChnId < 0 || s32ChnId >= VENC_MAX_CHN_NUM)
    {
        handle.OnPrintOut(handle, "[ERROR] chn:%d error\n", s32ChnId);
        return MI_ERR_VENC_ILLEGAL_PARAM;
    }

    pstDevRes = _MI_VENC_IMPL_GetDevResHandle(u32DevId);
    if (!pstDevRes)
    {
        handle.OnPrintOut(handle, "[ERROR] dev:%d is not created.\n", u32DevId);
        return MI_ERR_VENC_UNEXIST;
    }

    pstChnRes = _MI_VENC_IMPL_GetChnResHandle(u32DevId, s32ChnId);
    if (!pstChnRes || !pstChnRes->bCreate)
    {
        handle.OnPrintOut(handle, "[ERROR] dev:%d chn:%d not created error\n", u32DevId, s32ChnId);
        return MI_ERR_VENC_UNEXIST;
    }

    CamOsSnprintf(szDumpInPath, sizeof(szDumpInPath), "%s", argv[2]);
    CamOsPrintf("[%s %d]dump dev%u chn%u path:%s\n", "", 13309, u32DevId, s32ChnId, szDumpInPath);

    mi_sys_GetCurPts(&u64pts);
    CamOsRtMutexLock(&pstChnRes->stRtMutexLock);

    for (index = 0; index < pstChnRes->stVencInternalBuf.u32RefBufNum; index++)
    {
        phyAddr = pstChnRes->stVencInternalBuf.stRefBuf[index].u64phyAddress;
        u32BufSize = pstChnRes->stVencInternalBuf.stRefBuf[index].u32Size;
        CamOsSnprintf(szFn, sizeof(szFn), "%s/ref_dram_splict%d_dev%dchn%02d_seq%03d_pts%x.bin", szDumpInPath, index,
                      pstDevRes->u32DevId, pstChnRes->u32ChnId, (MI_U32)pstChnRes->u64SeqNum, (MI_U32)u64pts);
        pVirAddr = pstChnRes->stVencInternalBuf.stRefBuf[index].pVirtualAddress;
        if (!pVirAddr)
        {
            pVirAddr = mi_sys_Vmap(phyAddr, u32BufSize, FALSE);
        }
        CamOsPrintf("[%s %d]dev%u chn%u dump ref dram splict%d phy[0x%llx] virt[0x%px] size[0x%x]\n", "", 13335, u32DevId,
                    pstChnRes->u32ChnId, index, phyAddr, pVirAddr, u32BufSize);
        _MI_VENC_MapMemToFile(szFn, pVirAddr, u32BufSize);
        if (!pstChnRes->stVencInternalBuf.stRefBuf[index].pVirtualAddress)
        {
            mi_sys_UnVmap(pVirAddr);
        }
    }

    phyAddr = pstChnRes->stVencInternalBuf.phyIntrAlPhyBuf;
    u32BufSize = pstChnRes->stVencInternalBuf.u32IntrAlBufSize;
    CamOsSnprintf(szFn, sizeof(szFn), "%s/al_dram_dev%dchn%02d_seq%03d_pts%x.bin", szDumpInPath, pstDevRes->u32DevId,
                  pstChnRes->u32ChnId, (MI_U32)pstChnRes->u64SeqNum, (MI_U32)u64pts);
    pVirAddr = pstChnRes->stVencInternalBuf.pIntrAlVirBuf;
    if (!pVirAddr)
    {
        pVirAddr = mi_sys_Vmap(phyAddr, u32BufSize, FALSE);
    }
    CamOsPrintf("[%s %d]dev%u chn%u dump al dram phy[0x%llx] virt[0x%px] size[0x%x]\n", "", 13364, u32DevId,
                pstChnRes->u32ChnId, phyAddr, pVirAddr, u32BufSize);
    _MI_VENC_MapMemToFile(szFn, pVirAddr, u32BufSize);
    if (!pstChnRes->stVencInternalBuf.pIntrAlVirBuf)
    {
        mi_sys_UnVmap(pVirAddr);
    }

    phyAddr = pstChnRes->stVencInternalBuf.stMfcodec.u64phyAddress;
    u32BufSize = pstChnRes->stVencInternalBuf.stMfcodec.u32Size;
    CamOsSnprintf(szFn, sizeof(szFn), "%s/mfc_dram_dev%dchn%02d_seq%03d_pts%x.bin", szDumpInPath, pstDevRes->u32DevId,
                  pstChnRes->u32ChnId, (MI_U32)pstChnRes->u64SeqNum, (MI_U32)u64pts);
    pVirAddr = pstChnRes->stVencInternalBuf.stMfcodec.pVirtualAddress;
    if (!pVirAddr)
    {
        pVirAddr = mi_sys_Vmap(phyAddr, u32BufSize, FALSE);
    }
    CamOsPrintf("[%s %d]dev%u chn%u dump mfc dram phy[0x%llx] virt[0x%px] size[0x%x]\n", "", 13392, u32DevId,
                pstChnRes->u32ChnId, phyAddr, pVirAddr, u32BufSize);
    _MI_VENC_MapMemToFile(szFn, pVirAddr, u32BufSize);
    if (!pstChnRes->stVencInternalBuf.stMfcodec.pVirtualAddress)
    {
        mi_sys_UnVmap(pVirAddr);
    }

    if (CamOsAtomicRead(&pstChnRes->stAtomTaskCnt) == 0)
    {
        DBG_ERR(13410, "dump fail because dev%u chn%u is not working\n", u32DevId, pstChnRes->u32ChnId);
    }
    else
    {
        CamOsSnprintf(szFn, sizeof(szFn), "%s/input_dev%dchn%02d_seq%03d_pts%x.yuv", szDumpInPath, pstDevRes->u32DevId,
                      pstChnRes->u32ChnId, (MI_U32)pstChnRes->u64SeqNum, (MI_U32)u64pts);
        phyAddr = 0;
        u32BufSize = 0;
        pVirAddr = mi_sys_Vmap(phyAddr, u32BufSize, FALSE);
        CamOsPrintf("[%s %d]dev%u chn%u dump input yuv phy[0x%llx] virt[0x%px] size[0x%x]\n", "", 13419, u32DevId,
                    pstChnRes->u32ChnId, phyAddr, pVirAddr, u32BufSize);
        _MI_VENC_MapMemToFile(szFn, pVirAddr, u32BufSize);
        mi_sys_UnVmap(pVirAddr);
    }

    CamOsRtMutexUnlock(&pstChnRes->stRtMutexLock);

    return s32Ret;
}

static MI_S32 _MI_VENC_IMPL_ProcDumpCustMap(MI_SYS_DEBUG_HANDLE_t handle, MI_U32 u32DevId, MI_U8 argc, MI_U8 **argv,
                                            void *pUsrData)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_VENC_IMPL_DbgFsCmd_t *const pstDbgFsCmd = gp_stProcDumpCustMap;
    MI_U8 u8Argc = pstDbgFsCmd ? pstDbgFsCmd->u8MaxArgc : 1;
    MI_S32 s32ChnId;
    MI_S32 s32DumpCnt;
    MI_VENC_IMPL_ChnRes_t *pstChnRes;

    if (argc != u8Argc || (argc >= 2 && _MI_VENC_IMPL_IsHelp(argv[1])))
    {
        handle.OnPrintOut(handle, "\n"
                                  "param:dump_map $channel_num $dump_times $dump_path\n"
                                  "For example:\n"
                                  "echo dump_map 0 1 /mnt > /proc/mi_modules/mi_venc/mi_venc0\n");
        return s32Ret;
    }

    sscanf((char *)argv[1], "%d", &s32ChnId);
    if (s32ChnId < 0 || s32ChnId >= VENC_MAX_CHN_NUM)
    {
        handle.OnPrintOut(handle, "[ERROR] dev:%d chn:%d error\n", u32DevId, s32ChnId);
        return MI_ERR_VENC_ILLEGAL_PARAM;
    }

    pstChnRes = _MI_VENC_IMPL_GetChnResHandle(u32DevId, s32ChnId);
    if (!pstChnRes || !pstChnRes->bCreate)
    {
        handle.OnPrintOut(handle, "[ERROR] dev:%d chn:%d not created error\n", u32DevId, s32ChnId);
        return MI_ERR_VENC_UNEXIST;
    }

    if (!_MI_VENC_IMPL_IsH26xDevice(u32DevId))
    {
        handle.OnPrintOut(handle, "[ERROR] u32DevId:%d is not support QpMap\n", u32DevId);
        return MI_ERR_VENC_NOT_SUPPORT;
    }

    sscanf((char *)argv[2], "%d", &s32DumpCnt);
    if (s32DumpCnt <= 0)
    {
        handle.OnPrintOut(handle, "[ERROR] s32DumpCnt:%d is not support for dump QpMap\n", s32DumpCnt);
        return MI_ERR_VENC_NOT_SUPPORT;
    }

    CamOsSnprintf(pstChnRes->stDbgFsChnInfo.szDumpCustMapPath, sizeof(pstChnRes->stDbgFsChnInfo.szDumpCustMapPath), "%s", argv[3]);
    pstChnRes->stDbgFsChnInfo.s32DumpCustMap = s32DumpCnt;
    CamOsPrintf("[%s %d]dump chn[%u] QpMap path[%s], times:%d\n", "", 13482, s32ChnId, pstChnRes->stDbgFsChnInfo.szDumpCustMapPath,
                s32DumpCnt);

    return s32Ret;
}

static MI_S32 _MI_VENC_IMPL_ProcDropOut(MI_SYS_DEBUG_HANDLE_t handle, MI_U32 u32DevId, MI_U8 argc, MI_U8 **argv,
                                        void *pUsrData)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_VENC_IMPL_DbgFsCmd_t *const pstDbgFsCmd = gp_stProcDropOut;
    MI_U8 u8Argc = pstDbgFsCmd ? pstDbgFsCmd->u8MaxArgc : 1;
    MI_S32 s32ChnId;
    MI_VENC_IMPL_ChnRes_t *pstChnRes;
    MI_BOOL bDrop;
    int i;

    if (argc != u8Argc || (argc >= 2 && _MI_VENC_IMPL_IsHelp(argv[1])))
    {
        handle.OnPrintOut(handle, "\n"
                                  "drop the corresponding channel output task: drop_stream $channel_num d\n"
                                  "For example:echo drop_out 0 d > /proc/mi_modules/mi_venc/mi_venc0\n\n"
                                  "release the corresponding channel output task: drop_out $channel_num r\n"
                                  "For example:echo drop_out 0 r > /proc/mi_modules/mi_venc/mi_venc0\n\n"
                                  "drop the whole channel output task: drop_out a d\n"
                                  "For example:echo drop_out a d > /proc/mi_modules/mi_venc/mi_venc0\n\n"
                                  "release the whole channel output task: drop_out a r\n"
                                  "For example:echo drop_out a r > /proc/mi_modules/mi_venc/mi_venc0\n");
        return s32Ret;
    }

    bDrop = argv[2][0] == 'd';
    if (argv[1][0] == 'a')
    {
        for (i = 0; i < VENC_MAX_CHN_NUM; i++)
        {
            pstChnRes = _MI_VENC_IMPL_GetChnResHandle(u32DevId, i);
            if (pstChnRes && pstChnRes->bCreate)
            {
                pstChnRes->stDbgFsChnInfo.bDropOutputTask = bDrop;
            }
        }
        CamOsPrintf("[%s %d]All channel stream %s \n", "", 13532, bDrop ? "droped" : "released");
    }
    else
    {
        sscanf((char *)argv[1], "%d", &s32ChnId);
        if (s32ChnId < 0 || s32ChnId >= VENC_MAX_CHN_NUM)
        {
            handle.OnPrintOut(handle, "[ERROR] chn:%d error\n", s32ChnId);
            return MI_ERR_VENC_ILLEGAL_PARAM;
        }

        pstChnRes = _MI_VENC_IMPL_GetChnResHandle(u32DevId, s32ChnId);
        if (!pstChnRes || !pstChnRes->bCreate)
        {
            handle.OnPrintOut(handle, "[ERROR] dev:%d chn:%d not created error\n", u32DevId, s32ChnId);
            return MI_ERR_VENC_UNEXIST;
        }

        pstChnRes->stDbgFsChnInfo.bDropOutputTask = bDrop;
        CamOsPrintf("[%s %d]chn%d stream %s \n", "", 13551, s32ChnId, bDrop ? "droped" : "released");
    }

    return s32Ret;
}

static MI_S32 _MI_VENC_IMPL_ProcDropIn(MI_SYS_DEBUG_HANDLE_t handle, MI_U32 u32DevId, MI_U8 argc, MI_U8 **argv,
                                       void *pUsrData)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_VENC_IMPL_DbgFsCmd_t *const pstDbgFsCmd = gp_stProcDropIn;
    MI_U8 u8Argc = pstDbgFsCmd ? pstDbgFsCmd->u8MaxArgc : 1;
    MI_S32 s32ChnId;
    MI_VENC_IMPL_ChnRes_t *pstChnRes;
    MI_BOOL bDrop;
    int i;

    if (argc != u8Argc || (argc >= 2 && _MI_VENC_IMPL_IsHelp(argv[1])))
    {
        handle.OnPrintOut(handle, "\n"
                                  "drop the corresponding channel input task: drop_in $channel_num d\n"
                                  "For example:echo drop_in 0 d > /proc/mi_modules/mi_venc/mi_venc0\n\n"
                                  "release the corresponding channel input task: drop_in $channel_num r\n"
                                  "For example:echo drop_in 0 r > /proc/mi_modules/mi_venc/mi_venc0\n\n"
                                  "drop the whole channel input task: drop_in a d\n"
                                  "For example:echo drop_in a d > /proc/mi_modules/mi_venc/mi_venc0\n\n"
                                  "release the whole channel input task: drop_in a r\n"
                                  "For example:echo drop_in a r > /proc/mi_modules/mi_venc/mi_venc0\n");
        return s32Ret;
    }

    bDrop = argv[2][0] == 'd';
    if (argv[1][0] == 'a')
    {
        for (i = 0; i < VENC_MAX_CHN_NUM; i++)
        {
            pstChnRes = _MI_VENC_IMPL_GetChnResHandle(u32DevId, i);
            if (pstChnRes && pstChnRes->bCreate)
            {
                pstChnRes->stDbgFsChnInfo.bDropInputTask = bDrop;
            }
        }
        CamOsPrintf("[%s %d]All channel input %s\n", "", 13601, bDrop ? "droped" : "released");
    }
    else
    {
        sscanf((char *)argv[1], "%d", &s32ChnId);
        if (s32ChnId < 0 || s32ChnId >= VENC_MAX_CHN_NUM)
        {
            handle.OnPrintOut(handle, "[ERROR] chn:%d error\n", s32ChnId);
            return MI_ERR_VENC_ILLEGAL_PARAM;
        }

        pstChnRes = _MI_VENC_IMPL_GetChnResHandle(u32DevId, s32ChnId);
        if (!pstChnRes || !pstChnRes->bCreate)
        {
            handle.OnPrintOut(handle, "[ERROR] dev:%d chn:%d not created error\n", u32DevId, s32ChnId);
            return MI_ERR_VENC_UNEXIST;
        }

        pstChnRes->stDbgFsChnInfo.bDropInputTask = bDrop;
        CamOsPrintf("[%s %d]chn%d stream %s \n", "", 13620, s32ChnId, bDrop ? "droped" : "released");
    }

    return s32Ret;
}

static MI_S32 _MI_VENC_IMPL_ProcDbgSupFrm(MI_SYS_DEBUG_HANDLE_t handle, MI_U32 u32DevId, MI_U8 argc, MI_U8 **argv,
                                          void *pUsrData)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_VENC_IMPL_DbgFsCmd_t *const pstDbgFsCmd = gp_stProcDbgSupFrm;
    MI_U8 u8Argc = pstDbgFsCmd ? pstDbgFsCmd->u8MaxArgc : 1;
    MI_S32 s32ChnId = 0;
    MI_VENC_IMPL_ChnRes_t *pstChnRes;

    if (argc != u8Argc || (argc >= 2 && _MI_VENC_IMPL_IsHelp(argv[1])))
    {
        handle.OnPrintOut(handle, "\n"
                                  "Set debug level for super frame flow\n"
                                  "param: dbg_supfrm $channel_num $debug_level\n"
                                  "$debug_level range:0.none 1.warn 2.info\n"
                                  "For example:\n"
                                  "echo dbg_supfrm 0 2 > /proc/mi_modules/mi_venc/mi_venc0\n");
        return s32Ret;
    }

    sscanf((char *)argv[1], "%d", &s32ChnId);
    if (s32ChnId < 0 || s32ChnId >= VENC_MAX_CHN_NUM)
    {
        handle.OnPrintOut(handle, "[ERROR] chn:%d error\n", s32ChnId);
        return MI_ERR_VENC_ILLEGAL_PARAM;
    }

    pstChnRes = _MI_VENC_IMPL_GetChnResHandle(u32DevId, s32ChnId);
    if (!pstChnRes || !pstChnRes->bCreate)
    {
        handle.OnPrintOut(handle, "[ERROR] dev:%d chn:%d not created error\n", u32DevId, s32ChnId);
        return MI_ERR_VENC_UNEXIST;
    }

    sscanf((char *)argv[2], "%d", &pstChnRes->stDbgFsChnInfo.s32DbgSupFrm);
    CamOsPrintf("[%s %d]chn%d set super frame debug level: %d\n", "", 13663, s32ChnId, pstChnRes->stDbgFsChnInfo.s32DbgSupFrm);

    return s32Ret;
}

static MI_S32 _MI_VENC_IMPL_ProcDbgFrmLost(MI_SYS_DEBUG_HANDLE_t handle, MI_U32 u32DevId, MI_U8 argc, MI_U8 **argv,
                                           void *pUsrData)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_VENC_IMPL_DbgFsCmd_t *const pstDbgFsCmd = gp_stProcDbgFrmLost;
    MI_U8 u8Argc = pstDbgFsCmd ? pstDbgFsCmd->u8MaxArgc : 1;
    MI_S32 s32ChnId = 0;
    MI_VENC_IMPL_ChnRes_t *pstChnRes;

    if (argc != u8Argc || (argc >= 2 && _MI_VENC_IMPL_IsHelp(argv[1])))
    {
        handle.OnPrintOut(handle, "\n"
                                  "Set debug level for frame lost flow\n"
                                  "param: dbg_frmlost $channel_num $debug_level\n"
                                  "$debug_level range:0.none 1.warn 2.info\n"
                                  "For example:\n"
                                  "echo dbg_frmlost 0 2 > /proc/mi_modules/mi_venc/mi_venc0\n");
        return s32Ret;
    }

    sscanf((char *)argv[1], "%d", &s32ChnId);
    if (s32ChnId < 0 || s32ChnId >= VENC_MAX_CHN_NUM)
    {
        handle.OnPrintOut(handle, "[ERROR] chn:%d error\n", s32ChnId);
        return MI_ERR_VENC_ILLEGAL_PARAM;
    }

    pstChnRes = _MI_VENC_IMPL_GetChnResHandle(u32DevId, s32ChnId);
    if (!pstChnRes || !pstChnRes->bCreate)
    {
        handle.OnPrintOut(handle, "[ERROR] dev:%d chn:%d not created error\n", u32DevId, s32ChnId);
        return MI_ERR_VENC_UNEXIST;
    }

    sscanf((char *)argv[2], "%d", &pstChnRes->stDbgFsChnInfo.s32DbgFrmLost);
    CamOsPrintf("[%s %d]chn%d set frame lost debug level: %d\n", "", 13705, s32ChnId, pstChnRes->stDbgFsChnInfo.s32DbgFrmLost);

    return s32Ret;
}

static MI_S32 _MI_VENC_IMPL_ProcDbgGetStream(MI_SYS_DEBUG_HANDLE_t handle, MI_U32 u32DevId, MI_U8 argc, MI_U8 **argv,
                                             void *pUsrData)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_VENC_IMPL_DbgFsCmd_t *const pstDbgFsCmd = gp_stProcDbgGetStream;
    MI_U8 u8Argc = pstDbgFsCmd ? pstDbgFsCmd->u8MaxArgc : 1;
    MI_S32 s32ChnId = 0;
    MI_VENC_IMPL_ChnRes_t *pstChnRes;

    if (argc != u8Argc || (argc >= 2 && _MI_VENC_IMPL_IsHelp(argv[1])))
    {
        handle.OnPrintOut(handle, "\n"
                                  "Set debug level for get stream flow\n"
                                  "param: dbg_getout $channel_num $debug_level\n"
                                  "$debug_level range:0.none 1.warn 2.info\n"
                                  "For example:\n"
                                  "echo dbg_getout 0 2 > /proc/mi_modules/mi_venc/mi_venc0\n");
        return s32Ret;
    }

    sscanf((char *)argv[1], "%d", &s32ChnId);
    if (s32ChnId < 0 || s32ChnId >= VENC_MAX_CHN_NUM)
    {
        handle.OnPrintOut(handle, "[ERROR] chn:%d error\n", s32ChnId);
        return MI_ERR_VENC_ILLEGAL_PARAM;
    }

    pstChnRes = _MI_VENC_IMPL_GetChnResHandle(u32DevId, s32ChnId);
    if (!pstChnRes || !pstChnRes->bCreate)
    {
        handle.OnPrintOut(handle, "[ERROR] dev:%d chn:%d not created error\n", u32DevId, s32ChnId);
        return MI_ERR_VENC_UNEXIST;
    }

    sscanf((char *)argv[2], "%d", &pstChnRes->stDbgFsChnInfo.s32DbgLevelGetStream);
    CamOsPrintf("[%s %d]chn%d set get stream debug level: %d\n", "", 13747, s32ChnId, pstChnRes->stDbgFsChnInfo.s32DbgLevelGetStream);

    return s32Ret;
}

static MI_S32 _MI_VENC_IMPL_ProcSetSrchWin(MI_SYS_DEBUG_HANDLE_t handle, MI_U32 u32DevId, MI_U8 argc, MI_U8 **argv,
                                           void *pUsrData)
{
    return MI_ERR_VENC_NOT_SUPPORT;
}

static inline MI_S32 _MI_VENC_IMPL_ProcEnableRunSh(MI_SYS_DEBUG_HANDLE_t handle, MI_U32 u32DevId, MI_U8 argc, MI_U8 **argv,
                                                   void *pUsrData)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_VENC_IMPL_DbgFsCmd_t *const pstDbgFsCmd = gp_stProcEnableRunShellScirpt;
    MI_U8 u8Argc = pstDbgFsCmd ? pstDbgFsCmd->u8MaxArgc : 1;

    if (argc != u8Argc || (argc >= 2 && _MI_VENC_IMPL_IsHelp(argv[1])))
    {
        handle.OnPrintOut(handle, "\n"
                                  "Enable to run shell scripts when hang\n"
                                  "param: run_sh $is_enable $sh_path\n"
                                  "For example:\n"
                                  "enable:echo run_sh 1 /mnt/dump_mhal_venc_status_hook.sh > /proc/mi_modules/mi_venc/mi_venc0\n"
                                  "disable:echo run_sh 0 /mnt/dump_mhal_venc_status_hook.sh > /proc/mi_modules/mi_venc/mi_venc0\n");
        return s32Ret;
    }

    sscanf((char *)argv[1], "%d", &g_stDbgFsInfo[u32DevId].s32EnableRunShellScriptWhenHang);
    CamOsPrintf("[%s %d]s32EnableRunShellScriptWhenHang[%u]\n", "", 13900, 
                g_stDbgFsInfo[u32DevId].s32EnableRunShellScriptWhenHang);
    if (g_stDbgFsInfo[u32DevId].s32EnableRunShellScriptWhenHang)
    {
        CamOsSnprintf(g_stDbgFsInfo[u32DevId].szShellScriptAbsolutePath,
                      sizeof(g_stDbgFsInfo[u32DevId].szShellScriptAbsolutePath), "%s", argv[2]);
        CamOsPrintf("[%s %d]shell script absolute path[%s]\n", "", 13905, g_stDbgFsInfo[u32DevId].szShellScriptAbsolutePath);
    }

    return s32Ret;
}

static inline MI_S32 _MI_VENC_IMPL_ProcEnableRecover(MI_SYS_DEBUG_HANDLE_t handle, MI_U32 u32DevId, MI_U8 argc, MI_U8 **argv,
                                                     void *pUsrData)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_S32 s32Value = 0;
    MI_VENC_IMPL_DbgFsCmd_t *const pstDbgFsCmd = gp_stProcEnableRecover;
    MI_U8 u8Argc = pstDbgFsCmd ? pstDbgFsCmd->u8MaxArgc : 1;

    if (argc != u8Argc || (argc >= 2 && _MI_VENC_IMPL_IsHelp(argv[1])))
    {
        handle.OnPrintOut(handle, "\n"
                                  "Enable to recover when hang\n"
                                  "param: en_recover $is_enable\n"
                                  "For example:\n"
                                  "enable:echo en_recover 1 > /proc/mi_modules/mi_venc/mi_venc0\n"
                                  "disable:echo en_recover 0 > /proc/mi_modules/mi_venc/mi_venc0\n"
                                  "show:echo en_recover 2 > /proc/mi_modules/mi_venc/mi_venc0\n");
        return s32Ret;
    }

    sscanf((char *)argv[1], "%d", &s32Value);
    if (s32Value <= 1)
    {
        g_stDbgFsInfo[u32DevId].s32EnableRecover = s32Value;
    }
    CamOsPrintf("[%s %d]s32EnableRecover[%u]\n", "", 13940, g_stDbgFsInfo[u32DevId].s32EnableRecover);

    return s32Ret;
}

static MI_S32 _MI_VENC_IMPL_ProcForceReset(MI_SYS_DEBUG_HANDLE_t handle, MI_U32 u32DevId, MI_U8 argc, MI_U8 **argv,
                                           void *pUsrData)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_S32 s32ChnId = 0;
    MI_VENC_IMPL_ChnRes_t *pstChnRes;
    MI_S32 s32Value;
    MI_VENC_IMPL_DbgFsCmd_t *const pstDbgFsCmd = gp_stProcForceReset;
    MI_U8 u8Argc = pstDbgFsCmd ? pstDbgFsCmd->u8MaxArgc : 1;

    if ((argc != u8Argc && argc != u8Argc - 1) || (argc >= 2 && _MI_VENC_IMPL_IsHelp(argv[1])))
    {
        handle.OnPrintOut(handle, "\n"
                                  "force to reset for trigger mi timeout reset flow each specified frame count\n"
                                  "param: force_reset $channel $enable $frame_cnt\n"
                                  "For example:\n"
                                  "enable:echo force_reset 0 1 30 > /proc/mi_modules/mi_venc/mi_venc0\n"
                                  "disable:echo force_reset 0 0 > /proc/mi_modules/mi_venc/mi_venc0\n");
        return s32Ret;
    }

    if (argc >= 2)
    {
        sscanf((char *)argv[1], "%d", &s32ChnId);
        if (s32ChnId < 0 || s32ChnId >= VENC_MAX_CHN_NUM)
        {
            handle.OnPrintOut(handle, "[ERROR] dev:%d chn:%d error\n", u32DevId, s32ChnId);
            return MI_ERR_VENC_ILLEGAL_PARAM;
        }

        pstChnRes = _MI_VENC_IMPL_GetChnResHandle(u32DevId, s32ChnId);
        if (!pstChnRes || !pstChnRes->bCreate)
        {
            handle.OnPrintOut(handle, "[ERROR] dev:%d chn:%d not created error\n", u32DevId, s32ChnId);
            return MI_ERR_VENC_UNEXIST;
        }

        if (argc >= 3)
        {
            sscanf((char *)argv[2], "%d", &s32Value);
            if (s32Value <= 1)
            {
                pstChnRes->stDbgFsChnInfo.bForceReset = s32Value;
            }
            CamOsPrintf("[%s %d]dev%u chn%u force_reset:%u\n", "", 13992, u32DevId, pstChnRes->u32ChnId,
                        pstChnRes->stDbgFsChnInfo.bForceReset);

            if (argc >= 4)
            {
                sscanf((char *)argv[3], "%d", &s32Value);
                if (s32Value <= 0)
                {
                    s32Value = 30;
                }
                pstChnRes->stDbgFsChnInfo.u32ForceResetCriticalCount = s32Value;
                CamOsPrintf("[%s %d]dev%u chn%u frame_cnt:%u\n", "", 14004, u32DevId, pstChnRes->u32ChnId,
                            pstChnRes->stDbgFsChnInfo.u32ForceResetCriticalCount);
            }
        }
    }

    return s32Ret;
}

static MI_S32 _MI_VENC_IMPL_ProcUseRingRef(MI_SYS_DEBUG_HANDLE_t handle, MI_U32 u32DevId, MI_U8 argc, MI_U8 **argv,
                                           void *pUsrData)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_VENC_IMPL_DbgFsCmd_t *const pstDbgFsCmd = gp_stProcUseRingRef;
    MI_U8 u8Argc = pstDbgFsCmd ? pstDbgFsCmd->u8MaxArgc : 1;

    if (argc != u8Argc || (argc >= 2 && _MI_VENC_IMPL_IsHelp(argv[1])))
    {
        handle.OnPrintOut(handle, "\n"
                                  "use to set on/off mhal inplace mode\n"
                                  "param: use_ring_ref on/off\n"
                                  "For example:\n"
                                  "enable:echo use_ring_ref on > /proc/mi_modules/mi_venc/mi_venc0\n"
                                  "disable:echo use_ring_ref off > /proc/mi_modules/mi_venc/mi_venc0\n");
        return s32Ret;
    }

    if (argc >= 2)
    {
        if (strcmp("on", (char *)argv[1]) == 0)
        {
            g_stMiVencModParam.use_ring_ref = TRUE;
        }
        else if (strcmp("off", (char *)argv[1]) == 0)
        {
            g_stMiVencModParam.use_ring_ref = FALSE;
        }
        else
        {
            handle.OnPrintOut(handle, "[ERROR] unsupport use_ring_ref param:%s\n", argv[1]);
            return MI_ERR_VENC_ILLEGAL_PARAM;
        }
    }

    return s32Ret;
}

static MI_S32 _MI_VENC_IMPL_ProcCacheTask(MI_SYS_DEBUG_HANDLE_t handle, MI_U32 u32DevId, MI_U8 argc, MI_U8 **argv,
                                          void *pUsrData)
{
    MI_VENC_IMPL_DevRes_t *pstDevRes;
    MI_S32 s32Ret = MI_SUCCESS;
    MI_VENC_IMPL_DbgFsCmd_t *const pstDbgFsCmd = gp_stProcCacheTask;
    MI_U8 u8Argc = pstDbgFsCmd ? pstDbgFsCmd->u8MaxArgc : 1;

    if (argc != u8Argc || (argc >= 2 && _MI_VENC_IMPL_IsHelp(argv[1])))
    {
        handle.OnPrintOut(handle, "\n"
                                  "use to enable/disbale cache_task\n"
                                  "param: cache_task 1/0\n"
                                  "For example:\n"
                                  "enable:echo cache_task 1 > /proc/mi_modules/mi_venc/mi_venc0\n"
                                  "disable:echo cache_task 0 > /proc/mi_modules/mi_venc/mi_venc0\n");
        return s32Ret;
    }

    if (argc >= 2)
    {
        if (strcmp("1", (char *)argv[1]) == 0)
        {
            pstDevRes = _MI_VENC_IMPL_GetDevResHandle(u32DevId);
            if (pstDevRes)
            {
                pstDevRes->bEnableCacheTask = TRUE;
                pstDevRes->bStartCacheTask = TRUE;
                handle.OnPrintOut(handle, "enable cache_task success\n");
            }
        }
        else if (strcmp("0", (char *)argv[1]) == 0)
        {
            pstDevRes = _MI_VENC_IMPL_GetDevResHandle(u32DevId);
            if (pstDevRes)
            {
                pstDevRes->bStartCacheTask = FALSE;
                handle.OnPrintOut(handle, "disable cache_task success\n");
            }
        }
        else
        {
            handle.OnPrintOut(handle, "[ERROR] unsupport cache_task param:%s\n", argv[1]);
            return MI_ERR_VENC_ILLEGAL_PARAM;
        }
    }

    return s32Ret;
}

static MI_S32 _MI_VENC_IMPL_ProcShowAll(MI_SYS_DEBUG_HANDLE_t handle, MI_U32 u32DevId, MI_U8 argc, MI_U8 **argv,
                                        void *pUsrData)
{
    return _MI_VENC_IMPL_ProcDbgfsInt(handle, u32DevId, argc, argv, gp_stProcShowAll, &g_stDbgFsGlobal.s32ShowAllDev, 0, 1,
                                      "param:show_all [0-1]\n"
                                      "\t 0:Show only requested device info.\n"
                                      "\t 1:Show all used device info. (with created channels)\n"
                                      "For example:\n"
                                      "echo show_all 1 > /proc/mi_modules/mi_venc/mi_venc0\n");
}

static MI_S32 _MI_VENC_IMPL_ProcFrameCnt(MI_SYS_DEBUG_HANDLE_t handle, MI_U32 u32DevId, MI_U8 argc, MI_U8 **argv,
                                         void *pUsrData)
{
    MI_S32 s32Ret;
    MI_S32 s32ChnId = 0;
    MI_VENC_IMPL_ChnRes_t *pstChnRes;

    s32Ret = _MI_VENC_IMPL_ProcDbgfsInt(handle, u32DevId, argc, argv, gp_stProcFrameCnt, &s32ChnId, 0, VENC_MAX_CHN_NUM - 1,
                                        "show output frame count\n"
                                        "param:frame_cnt $channel_num\n"
                                        "For example:\n"
                                        "echo frame_cnt 0 > /proc/mi_modules/mi_venc/mi_venc0\n");
    if (s32ChnId < 0 || s32ChnId >= VENC_MAX_CHN_NUM)
    {
        handle.OnPrintOut(handle, "[ERROR] chn:%d error\n", s32ChnId);
        return MI_ERR_VENC_ILLEGAL_PARAM;
    }

    pstChnRes = _MI_VENC_IMPL_GetChnResHandle(u32DevId, s32ChnId);
    if (!pstChnRes || !pstChnRes->bCreate)
    {
        handle.OnPrintOut(handle, "[ERROR] dev:%d chn:%d not created error\n", u32DevId, s32ChnId);
        return MI_ERR_VENC_UNEXIST;
    }

    CamOsPrintf("[%s %d]dev%u chn%u u32OutFrameCnt %d\n", "", 14168, u32DevId, s32ChnId, pstChnRes->u32OutFrameCnt);

    return s32Ret;
}

static MI_S32 _MI_VENC_IMPL_ProcShowOutInfo(MI_SYS_DEBUG_HANDLE_t handle, MI_U32 u32DevId, MI_U8 argc, MI_U8 **argv,
                                            void *pUsrData)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_S32 s32ChnId;
    MI_VENC_IMPL_ChnRes_t *pstChnRes;
    MI_VENC_IMPL_DbgFsCmd_t *const pstDbgFsCmd = gp_stProcShowOutInfo;
    MI_U8 u8Argc = pstDbgFsCmd ? pstDbgFsCmd->u8MaxArgc : 1;

    if ((argc != u8Argc && argc != u8Argc - 1) || (argc >= 2 && _MI_VENC_IMPL_IsHelp(argv[1])))
    {
        handle.OnPrintOut(handle, "\n"
                                  "show output stream info\n"
                                  "param:show_out $channel_num [$enable]\n"
                                  "For example:\n"
                                  "echo show_out 0 > /proc/mi_modules/mi_venc/mi_venc0\n"
                                  "echo show_out 0 1 > /proc/mi_modules/mi_venc/mi_venc0\n");
        return s32Ret;
    }

    sscanf((char *)argv[1], "%d", &s32ChnId);
    if (s32ChnId < 0 || s32ChnId >= VENC_MAX_CHN_NUM)
    {
        handle.OnPrintOut(handle, "[ERROR] chn:%d error\n", s32ChnId);
        return MI_ERR_VENC_ILLEGAL_PARAM;
    }

    pstChnRes = _MI_VENC_IMPL_GetChnResHandle(u32DevId, s32ChnId);
    if (!pstChnRes || !pstChnRes->bCreate)
    {
        handle.OnPrintOut(handle, "[ERROR] dev:%d chn:%d not created error\n", u32DevId, s32ChnId);
        return MI_ERR_VENC_UNEXIST;
    }

    if (argc >= 3)
    {
        sscanf((char *)argv[2], "%hhd", &pstChnRes->stDbgFsChnInfo.bEnableDumpRecordInfo);
    }
    CamOsPrintf("[%s %d]show dev%u chn%u bEnableDumpRecordInfo:%u output stream info\n", "", 14215, u32DevId,
                pstChnRes->u32ChnId, pstChnRes->stDbgFsChnInfo.bEnableDumpRecordInfo);
    if (pstChnRes->hRingPoolHandle)
    {
        mi_sys_RingPool_DumpRecordInfo(pstChnRes->hRingPoolHandle);
    }

    return s32Ret;
}

static MI_S32 _MI_VENC_IMPL_DebugSedInfo(MI_SYS_DEBUG_HANDLE_t handle, MI_U32 u32DevId, MI_U8 argc, MI_U8 **argv,
                                         void *pUsrData)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_S32 s32ChnId = 0;
    MI_VENC_IMPL_ChnRes_t *pstChnRes;
    MI_VENC_IMPL_DbgFsCmd_t *const pstDbgFsCmd = gp_stProcDebugSedInfo;
    MI_U8 u8Argc = pstDbgFsCmd ? pstDbgFsCmd->u8MaxArgc : 1;

    if (argc != u8Argc || (argc >= 2 && _MI_VENC_IMPL_IsHelp(argv[1])))
    {
        handle.OnPrintOut(handle, "\n"
                                  "show the corresponding channel sed info: debug_sed $channel_num $algorithm_type $enable\n"
                                  "For example:echo debug_sed 0 0 true > /proc/mi_modules/mi_venc/mi_venc0\n\n"
                                  "show ive detector algorithm roi info : debug_sed $channel_num 0 true\n\n"
                                  "disable ive detector algorithm roi info : debug_sed $channel_num 0 false\n"
                                  "For example:echo debug_sed 0 1 true > /proc/mi_modules/mi_venc/mi_venc0\n\n"
                                  "show cnn detector algorithm roi info : debug_sed $channel_num 1 true\n\n"
                                  "disable cnn detector algorithm roi info : debug_sed $channel_num 1 false\n"
                                  "For echo debug_sed 0 2 true > /proc/mi_modules/mi_venc/mi_venc0\n\n"
                                  "show motion detector algorithm roi info : debug_sed $channel_num 2 true\n\n"
                                  "disable motion detector algorithm roi info : debug_sed $channel_num 2 false\n");
        return s32Ret;
    }

    sscanf((char *)argv[1], "%d", &s32ChnId);
    if (s32ChnId < 0 || s32ChnId >= VENC_MAX_CHN_NUM)
    {
        handle.OnPrintOut(handle, "[ERROR] chn:%d error\n", s32ChnId);
        return MI_ERR_VENC_ILLEGAL_PARAM;
    }

    pstChnRes = _MI_VENC_IMPL_GetChnResHandle(u32DevId, s32ChnId);
    if (!pstChnRes || !pstChnRes->bCreate)
    {
        handle.OnPrintOut(handle, "[ERROR] dev:%d chn:%d not created error\n", u32DevId, s32ChnId);
        return MI_ERR_VENC_UNEXIST;
    }

    sscanf((char *)argv[2], "%d", &pstChnRes->stDbgFsChnInfo.s32SedType);
    if (strcmp("true", (char *)argv[3]) == 0)
    {
        pstChnRes->stDbgFsChnInfo.bSedInfo = TRUE;
    }
    else
    {
        pstChnRes->stDbgFsChnInfo.bSedInfo = FALSE;
    }

    return s32Ret;
}

static MI_S32 _MI_VENC_IMPL_DebugSramInfo(MI_SYS_DEBUG_HANDLE_t handle, MI_U32 u32DevId, MI_U8 argc, MI_U8 **argv,
                                          void *pUsrData)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_S32 s32ChnId = 0;
    MI_VENC_IMPL_ChnRes_t *pstChnRes;
    MI_VENC_IMPL_DbgFsCmd_t *const pstDbgFsCmd = gp_stProcDebugSramInfo;
    MI_U8 u8Argc = pstDbgFsCmd ? pstDbgFsCmd->u8MaxArgc : 1;

    if (argc != u8Argc || (argc >= 2 && _MI_VENC_IMPL_IsHelp(argv[1])))
    {
        handle.OnPrintOut(handle, "\n"
                                  "show the corresponding channel sram info: debug_sram $channel_num $enable\n"
                                  "For example:echo debug_sram 0 true > /proc/mi_modules/mi_venc/mi_venc0\n\n"
                                  "enable show sram info : debug_sram $channel_num true\n\n"
                                  "disable show sram info: debug_sram $channel_num false\n"
                                  "For example:echo debug_sram 0 false > /proc/mi_modules/mi_venc/mi_venc0\n");
    }

    sscanf((char *)argv[1], "%d", &s32ChnId);
    if (s32ChnId < 0 || s32ChnId >= VENC_MAX_CHN_NUM)
    {
        handle.OnPrintOut(handle, "[ERROR] chn:%d error\n", s32ChnId);
        return MI_ERR_VENC_ILLEGAL_PARAM;
    }

    pstChnRes = _MI_VENC_IMPL_GetChnResHandle(u32DevId, s32ChnId);
    if (!pstChnRes || !pstChnRes->bCreate)
    {
        handle.OnPrintOut(handle, "[ERROR] dev:%d chn:%d not created error\n", u32DevId, s32ChnId);
        return MI_ERR_VENC_UNEXIST;
    }

    if (strcmp("true", (char *)argv[2]) == 0)
    {
        pstChnRes->stDbgFsChnInfo.bSramInfo = TRUE;
    }
    else
    {
        pstChnRes->stDbgFsChnInfo.bSramInfo = FALSE;
    }

    return s32Ret;
}

static MI_S32 _MI_VENC_IMPL_ProcFlowStat(MI_SYS_DEBUG_HANDLE_t handle, MI_U32 u32DevId, MI_U8 argc, MI_U8 **argv,
                                         void *pUsrData)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_VENC_IMPL_DbgFsCmd_t *const pstDbgFsCmd = gp_stProcFlowStat;
    MI_U8 u8Argc = pstDbgFsCmd ? pstDbgFsCmd->u8MaxArgc : 1;
    MI_S32 s32ChnId = 0;
    MI_S32 s32EnableFlowStat;
    MI_VENC_IMPL_ChnRes_t *pstChnRes;

    if (argc != u8Argc || (argc >= 2 && _MI_VENC_IMPL_IsHelp(argv[1])))
    {
        handle.OnPrintOut(handle, "\n"
                                  "control channel function stat info\n"
                                  "param: flow_stat $channel_num $enable\n"
                                  "$enable range:0->disable 1->enable\n"
                                  "For example:\n"
                                  "echo flow_stat 0 1 > /proc/mi_modules/mi_venc/mi_venc0\n");
        return s32Ret;
    }

    sscanf((char *)argv[1], "%d", &s32ChnId);
    if (s32ChnId < 0 || s32ChnId >= VENC_MAX_CHN_NUM)
    {
        handle.OnPrintOut(handle, "[ERROR] chn:%d error\n", s32ChnId);
        return MI_ERR_VENC_ILLEGAL_PARAM;
    }

    pstChnRes = _MI_VENC_IMPL_GetChnResHandle(u32DevId, s32ChnId);
    if (!pstChnRes || !pstChnRes->bCreate)
    {
        handle.OnPrintOut(handle, "[ERROR] dev:%d chn:%d not created error\n", u32DevId, s32ChnId);
        return MI_ERR_VENC_UNEXIST;
    }

    sscanf((char *)argv[2], "%d", &s32EnableFlowStat);
    pstChnRes->stDbgFsChnInfo.bEnableFlowStat = s32EnableFlowStat;
    CamOsPrintf("[%s %d]chn%d set flow stat:%d\n", "", 14365, s32ChnId, pstChnRes->stDbgFsChnInfo.bEnableFlowStat);

    return s32Ret;
}

static inline MI_S32 _MI_VENC_IMPL_ProcDebugMode(MI_SYS_DEBUG_HANDLE_t handle, MI_U32 u32DevId, MI_U8 argc, MI_U8 **argv,
                                                 void *pUsrData)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_BOOL bDebugMode;
    MI_VENC_IMPL_ChnRes_t *pstChnRes;
    MI_VENC_IMPL_DbgFsCmd_t *const pstDbgFsCmd = gp_stProcDebugMode;
    MI_U8 u8Argc = pstDbgFsCmd ? pstDbgFsCmd->u8MaxArgc : 1;
    int i;

    if (argc != u8Argc || (argc >= 2 && _MI_VENC_IMPL_IsHelp(argv[1])))
    {
        handle.OnPrintOut(handle, "enable or disable debug mode\n"
                                  "param: debug_mode bool\n"
                                  "For example:\n"
                                  "echo debug_mode on > /proc/mi_modules/mi_venc/mi_venc0\n"
                                  "echo debug_mode off > /proc/mi_modules/mi_venc/mi_venc0\n");
        return s32Ret;
    }

    if (strncmp("on", (char *)argv[1], 2) == 0)
    {
        bDebugMode = TRUE;
    }
    else if (strncmp("off", (char *)argv[1], 3) == 0)
    {
        bDebugMode = FALSE;
    }
    else
    {
        DBG_WRN(14404, "Invalid paramter: %s, must be on/off\n", argv[1]);
        return MI_ERR_VENC_ILLEGAL_PARAM;
    }

    for (i = 0; i < VENC_MAX_CHN_NUM; i++)
    {
        pstChnRes = _MI_VENC_IMPL_GetChnResHandle(u32DevId, i);
        if (pstChnRes && pstChnRes->bCreate)
        {
            pstChnRes->stDbgFsChnInfo.bEnableDebugMode = bDebugMode;
        }
    }

    return s32Ret;
}

static const MI_VENC_IMPL_DbgFsCmd_t g_astDbgFsCmds[] = {
    {"dump_in", 4, _MI_VENC_IMPL_ProcDumpIn, &gp_stProcDumpIn},
    {"dump_in_big", 5, _MI_VENC_IMPL_ProcDumpInBig, &gp_stProcDumpInBig},
    {"dump_out", 5, _MI_VENC_IMPL_ProcDumpOut, &gp_stProcDumpOut},
    {"show_all", 2, _MI_VENC_IMPL_ProcShowAll, &gp_stProcShowAll},
    {"frame_cnt", 2, _MI_VENC_IMPL_ProcFrameCnt, &gp_stProcFrameCnt},
    {"drop_out", 3, _MI_VENC_IMPL_ProcDropOut, &gp_stProcDropOut},
    {"drop_in", 3, _MI_VENC_IMPL_ProcDropIn, &gp_stProcDropIn},
    {"dbg_supfrm", 3, _MI_VENC_IMPL_ProcDbgSupFrm, &gp_stProcDbgSupFrm},
    {"dbg_frmlost", 3, _MI_VENC_IMPL_ProcDbgFrmLost, &gp_stProcDbgFrmLost},
    {"dump_dram", 3, _MI_VENC_IMPL_ProcDumpDram, &gp_stProcDumpDram},
    {"dump_map", 4, _MI_VENC_IMPL_ProcDumpCustMap, &gp_stProcDumpCustMap},
    {"run_sh", 3, _MI_VENC_IMPL_ProcEnableRunSh, &gp_stProcEnableRunShellScirpt},
    {"en_recover", 2, _MI_VENC_IMPL_ProcEnableRecover, &gp_stProcEnableRecover},
    {"show_out", 3, _MI_VENC_IMPL_ProcShowOutInfo, &gp_stProcShowOutInfo},
    {"dbg_getout", 3, _MI_VENC_IMPL_ProcDbgGetStream, &gp_stProcDbgGetStream},
    {"search_window", 4, _MI_VENC_IMPL_ProcSetSrchWin, &gp_stProcSrchWin},
    {"debug_sed", 4, _MI_VENC_IMPL_DebugSedInfo, &gp_stProcDebugSedInfo},
    {"debug_sram", 3, _MI_VENC_IMPL_DebugSramInfo, &gp_stProcDebugSramInfo},
    {"flow_stat", 3, _MI_VENC_IMPL_ProcFlowStat, &gp_stProcFlowStat},
    {"force_reset", 4, _MI_VENC_IMPL_ProcForceReset, &gp_stProcForceReset},
    {"use_ring_ref", 2, _MI_VENC_IMPL_ProcUseRingRef, &gp_stProcUseRingRef},
    {"cache_task", 2, _MI_VENC_IMPL_ProcCacheTask, &gp_stProcCacheTask},
    {"debug_mode", 2, _MI_VENC_IMPL_ProcDebugMode, &gp_stProcDebugMode},
};

static MI_S32 _MI_VENC_IMPL_OnHelp(MI_SYS_DEBUG_HANDLE_t handle, MI_U32 u32DevId, void *pUsrData)
{
    MI_U32 i;
    MI_U8 *argv[4] = {NULL, (MI_U8 *)"-h", NULL, NULL};

    handle.OnPrintOut(handle, "\n====================== MI_VENC Help =====================\n");
    for (i = 0; i < sizeof(g_astDbgFsCmds) / sizeof(g_astDbgFsCmds[0]); i++)
    {
        if (g_astDbgFsCmds[i].fpExecCmd)
        {
            argv[0] = (MI_U8 *)g_astDbgFsCmds[i].szName;
            handle.OnPrintOut(handle, "\n\x1b[1;33m%s\x1b[0m usage: ", g_astDbgFsCmds[i].szName);
            g_astDbgFsCmds[i].fpExecCmd(handle, u32DevId, 4, argv, pUsrData);
        }
    }
    return MI_SUCCESS;
}

static MI_S32 _MI_VENC_IMPL_OnExecCmd(MI_SYS_DEBUG_HANDLE_t handle, MI_U32 u32DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData)
{
    MI_U32 i;

    for (i = 0; i < sizeof(g_astDbgFsCmds) / sizeof(g_astDbgFsCmds[0]); i++)
    {
        if (g_astDbgFsCmds[i].fpExecCmd && strcmp((char *)argv[0], g_astDbgFsCmds[i].szName) == 0)
        {
            g_astDbgFsCmds[i].fpExecCmd(handle, u32DevId, argc, argv, pUsrData);
        }
    }
    return MI_SUCCESS;
}

static inline mi_venc_Dev_e _MI_VENC_IMPL_MappingModType(MI_VENC_ModType_e eModType)
{
    mi_venc_Dev_e eDevType;

    switch (eModType)
    {
        case E_MI_VENC_MODTYPE_H264E:
            eDevType = E_MI_VENC_DEV_H264;
            break;
        case E_MI_VENC_MODTYPE_H265E:
            eDevType = E_MI_VENC_DEV_H265;
            break;
        case E_MI_VENC_MODTYPE_JPEGE:
            eDevType = E_MI_VENC_DEV_JPEG;
            break;
        default:
            DBG_ERR(14511, "venc type[%u] is not support!!!\n", eModType);
            eDevType = E_MI_VENC_DEV_MAX;
            break;
    }
    return eDevType;
}

static inline const char *_MI_VENC_IMPL_ActionName(MI_VENC_IMPL_CHNOPS_e eOps)
{
    switch (eOps)
    {
        case E_MI_VENC_CHNOPS_GET_STREAM:
            return "GetStream";
        default:
            return "Unknown";
    }
}

static inline void _MI_VENC_IMPL_InitStatTimeInfo(MI_VENC_IMPL_ChnRes_t *pstChnRes)
{
    MI_VENC_IMPL_CHNOPS_e eOps;

    for (eOps = E_MI_VENC_CHNOPS_GET_STREAM; eOps < E_MI_VENC_CHNOPS_MAX; eOps++)
    {
        memset(&pstChnRes->stDbgFsChnInfo.astContentPipeDelayInUS[eOps], 0, sizeof(MI_VENC_IMPL_StatTimeInfo_t));
        pstChnRes->stDbgFsChnInfo.astContentPipeDelayInUS[eOps].u64MinTimeInUS = (MI_U64)-1;
    }
}

static inline void _MI_VENC_IMPL_UpdateStatTimeInfo(MI_VENC_IMPL_StatTimeInfo_t *pstStatTimeInfo, MI_U32 u32PipelinelatencyInUS)
{
    pstStatTimeInfo->u64StatCnt++;
    pstStatTimeInfo->u64DiffTimeInUS = u32PipelinelatencyInUS;
    if (pstStatTimeInfo->u64DiffTimeInUS < pstStatTimeInfo->u64MinTimeInUS)
    {
        pstStatTimeInfo->u64MinTimeInUS = pstStatTimeInfo->u64DiffTimeInUS;
    }
    if (pstStatTimeInfo->u64DiffTimeInUS > pstStatTimeInfo->u64MaxTimeInUS)
    {
        pstStatTimeInfo->u64MaxTimeInUS = pstStatTimeInfo->u64DiffTimeInUS;
    }
    pstStatTimeInfo->u64SumTimeInUS += pstStatTimeInfo->u64DiffTimeInUS;
    pstStatTimeInfo->u64AvgTimeInUS = pstStatTimeInfo->u64SumTimeInUS / pstStatTimeInfo->u64StatCnt;
}

void MI_VENC_IMPL_UpdateStatTimeInfo(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn, MI_VENC_IMPL_CHNOPS_e eOps,
                                     MI_U32 u32PipelinelatencyInUS)
{
    MI_VENC_IMPL_ChnRes_t *pstChnRes;

    if (eOps >= E_MI_VENC_CHNOPS_MAX || VeChn < 0 || VeChn >= VENC_MAX_CHN_NUM)
    {
        return;
    }

    pstChnRes = _MI_VENC_IMPL_GetChnResHandle(VeDev, VeChn);
    if (!pstChnRes || !pstChnRes->bCreate)
    {
        DBG_ERR(14572, "dev%u chn%u is not created.\n", VeDev, VeChn);
        return;
    }

    CamOsRtMutexLock(&pstChnRes->stRtMutexLock);
    _MI_VENC_IMPL_UpdateStatTimeInfo(&pstChnRes->stDbgFsChnInfo.astContentPipeDelayInUS[eOps], u32PipelinelatencyInUS);
    CamOsRtMutexUnlock(&pstChnRes->stRtMutexLock);
}

static inline MI_S32 _MI_VENC_IMPL_RequestIrq(MI_VENC_IMPL_DevRes_t *pstDevRes, mi_venc_Dev_e eDevType)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MHAL_VENC_ParamInt_t stParamInt;

    if (_MI_VENC_IMPL_IsAfterChipV3() && pstDevRes->u8RequestIrqCnt)
    {
        return s32Ret;
    }

    MHAL_VENC_INIT_PARAM(MHAL_VENC_ParamInt_t, stParamInt, 1);
    s32Ret = _MI_VENC_IMPL_MhalVencGetDevConfig(pstDevRes, eDevType, E_MHAL_VENC_HW_IRQ_NUM, (MHAL_VENC_Param_t *)&stParamInt);
    if (s32Ret != MI_SUCCESS)
    {
        DBG_ERR(14603, "Unable to config IRQ :%X\n", s32Ret);
        return s32Ret;
    }

    pstDevRes->au32IrqNum[eDevType] = stParamInt.u32Val;
    if (stParamInt.u32Val == 10000)
    {
        return s32Ret;
    }

    s32Ret = _MI_VENC_IMPL_KernelRequestIrq(pstDevRes->au32IrqNum[eDevType], g_astMiDeviceConfig[pstDevRes->u32DevId].IRQ,
                                            "VENC-ISR", &pstDevRes->aeMiDevType[eDevType]);
    if (s32Ret != MI_SUCCESS)
    {
        DBG_ERR(14616, "irq:%d err:0x%x\n", pstDevRes->au32IrqNum[eDevType], s32Ret);
        return s32Ret;
    }
    pstDevRes->u8RequestIrqCnt++;

    return s32Ret;
}

static inline MS_S32 _MI_VENC_IMPL_MiSysAlloc(MHAL_VENC_INST_HANDLE hInst, MS_U8 *pu8MMAHeapName, MS_U8 *pu8Name, MS_U32 u32Size, MS_PHYADDR *phyAddr)
{
    MS_S32 ret;
    mi_venc_DevId_e eDevId = E_MI_VENC_DEV_ID_H26X;
    MI_S32 s32ChnId;

    MI_VENC_BUG_ON(14635, NULL == phyAddr || (u32Size == 0));
    s32ChnId = _MI_VENC_IMPL_FindChnByInstHandle(eDevId, hInst);
    if (g_stModRes.pastDevRes[eDevId] == NULL)
    {
        DBG_ERR(14641, "dev%u is not created.\n", eDevId);
        return MI_ERR_VENC_UNEXIST;
    }
    ret = mi_sys_PrivateDevChnHeapAlloc(g_stModRes.pastDevRes[eDevId]->hMiDev, s32ChnId, pu8MMAHeapName, pu8Name, u32Size,
                                        phyAddr, FALSE);

    return ret;
}

static inline MS_S32 _MI_VENC_IMPL_MiSysFree(MHAL_VENC_INST_HANDLE hInst, MS_PHYADDR phyAddr)
{
    mi_venc_DevId_e eDevId = E_MI_VENC_DEV_ID_H26X;
    MI_S32 s32ChnId;

    s32ChnId = _MI_VENC_IMPL_FindChnByInstHandle(eDevId, hInst);
    if (g_stModRes.pastDevRes[eDevId] == NULL)
    {
        DBG_ERR(14685, "dev%u is not created.\n", eDevId);
        return MI_ERR_VENC_UNEXIST;
    }

    return mi_sys_PrivateDevChnHeapFree(g_stModRes.pastDevRes[eDevId]->hMiDev, s32ChnId, phyAddr);
}

static void *_MI_VENC_IMPL_MiSysMap(MS_PHYADDR u64PhyAddr, MS_U32 u32Size, MS_BOOL bCache)
{
    return mi_sys_Vmap(u64PhyAddr, u32Size, bCache);
}

static inline void _MI_VENC_IMPL_MiSysUnMap(void *pVirtAddr)
{
    MI_VENC_BUG_ON(14717, NULL == pVirtAddr);
    mi_sys_UnVmap(pVirtAddr);
}

static inline MS_S32 _MI_VENC_IMPL_MiSysVFlushInvCache(void *pVirtAddr, MI_U32 u32Size)
{
    MI_VENC_BUG_ON(14723, NULL == pVirtAddr);
    return mi_sys_VFlushInvCache(pVirtAddr, u32Size);
}

static inline MS_S32 _MI_VENC_IMPL_MiSysGetModuleMMaHeapName(MS_U8 *pu8MmaHeapName, MS_U32 u32BufferSize, MHAL_VENC_HEAP_TYPE_e eHeapType, MI_U32 u32MmaSize)
{
    MS_S32 ret;
    MI_VENC_IMPL_DevRes_t *pstDevRes = g_stModRes.pastDevRes[E_MI_VENC_DEV_ID_H26X];

    if (pstDevRes == NULL)
    {
        DBG_ERR(14738, "dev%u is not created.\n", E_MI_VENC_DEV_ID_H26X);
        return MI_ERR_VENC_UNEXIST;
    }
    ret = mi_sys_GetModuleMMaHeapName(pstDevRes->hMiDev, pu8MmaHeapName, u32BufferSize, u32MmaSize);

    return ret;
}

static MS_S32 _MI_VENC_IMPL_MiSysSetMiuProtectMMa(MS_U8 *pu8MmaHeapName, MS_U32 *pu32ProtectId, MS_U32 u32ClientIdNum, MS_BOOL bEnable)
{
    CamOsPrintf("heap_name %s  bEnable=%d \n", pu8MmaHeapName, bEnable);
    return mi_sys_setMiuProtectMMa(pu8MmaHeapName, pu32ProtectId, u32ClientIdNum, bEnable);
}

static MI_S32 _MI_VENC_IMPL_OnConfigSramBuf(MI_SYS_DRV_HANDLE hDrvHandle, MI_U32 u32DevId, MI_BOOL *pbNeedSram, MI_U32 *pu32SramSize, MI_BOOL *pUsePreDevBuf)
{
    MI_VENC_IMPL_DevRes_t *pstDevRes = _MI_VENC_IMPL_GetDevResHandle(u32DevId);

    if (pstDevRes == NULL || !pstDevRes->bInitMhal)
    {
        *pbNeedSram = FALSE;
        *pu32SramSize = 0;
        *pUsePreDevBuf = FALSE;
        return MI_SUCCESS;
    }

    *pbNeedSram = pstDevRes->stSramCfgInfo.bNeedSram;
    *pu32SramSize = pstDevRes->stSramCfgInfo.u32SramSize;
    *pUsePreDevBuf = pstDevRes->stSramCfgInfo.bUsePreDevBuf;

    return MI_SUCCESS;
}

MI_BOOL MI_VENC_IMPL_AllowPreemptionSram(MI_SYS_DRV_HANDLE hDrvHandle, MI_U32 u32DevId)
{
    MI_VENC_IMPL_DevRes_t *pstDevRes = _MI_VENC_IMPL_GetDevResHandle(u32DevId);

    if (pstDevRes == NULL || !pstDevRes->bInitMhal)
    {
        return FALSE;
    }

    return pstDevRes->stSramCfgInfo.bAllowPreemptionSram;
}

static inline MI_S32 _MI_VENC_IMPL_CreateMiDevice(MI_U32 u32DevId, mi_venc_Dev_e eDevType)
{
    extern CamProcEntry_t *MI_DEVICE_GetSelfDir_venc(void);
    extern CamProcEntry_t *MI_SYS_Proc_CommonRealGetSelfDir(CamProcEntry_t *proc_dir_entry);
    MI_S32 s32Ret = MI_SUCCESS;
    mi_sys_ModuleDevInfo_t *pstModInfo;
    mi_sys_ModuleDevProcfsOps_t stModuleProcfsOps;
    MI_VENC_IMPL_DevRes_t *pstDevRes;
    MI_VENC_IMPL_DevPassRes_t *pstDevPassRes;
    MI_BOOL bMmuMma = FALSE;
    MI_U32 u32MaxTask;

    DBG_ENTER(14826, "dev%u dev_type%u\n", u32DevId, eDevType);

    pstDevRes = _MI_VENC_IMPL_GetDevResHandle(u32DevId);
    if (pstDevRes == NULL)
    {
        DBG_ERR(14831, "dev%u dev_type%u is not created.\n", u32DevId, eDevType);
        return MI_ERR_VENC_UNEXIST;
    }
    pstDevPassRes = &pstDevRes->stDevPassRes;

    pstDevRes->u32DevId = u32DevId;
    pstDevRes->aeMiDevType[eDevType] = eDevType;
    pstDevRes->apstDrv[eDevType] = g_astMHalDevConfig[eDevType].pstDrv;

    MHAL_VENC_INIT_PARAM(MHAL_VENC_DevSupport_t, pstDevRes->astDevSupport[eDevType], 1);
    s32Ret = _MI_VENC_IMPL_MhalVencGetDevConfig(pstDevRes, eDevType, E_MHAL_VENC_DEV_SUPPORT,
                                                (MHAL_VENC_Param_t *)&pstDevRes->astDevSupport[eDevType]);
    if (s32Ret != MI_SUCCESS)
    {
        DBG_ERR(14844, "dev%u dev_type%u get device support. s32Ret:0x%x\n", u32DevId, eDevType, s32Ret);
        return s32Ret;
    }
    if (!pstDevRes->astDevSupport[eDevType].bDevSupport)
    {
        CamOsPrintf("dev%u dev_type%u unsupported\n", u32DevId, eDevType);
        return s32Ret;
    }
    if (pstDevRes->bInit)
    {
        return s32Ret;
    }

    pstDevPassRes->u8PassId = 0;
    pstDevPassRes->stDevPassOpsInfo.OnPreProcessInputTask = _MI_VENC_IMPL_OnPreProcessInputTask;
    pstDevPassRes->stDevPassOpsInfo.EnqueueInputTask = _MI_VENC_IMPL_EnqueueInputTask;
    pstDevPassRes->stDevPassOpsInfo.BarrierInputTask = _MI_VENC_IMPL_BarrierInputTask;
    pstDevPassRes->stDevPassOpsInfo.CheckInputTaskStatus = _MI_VENC_IMPL_CheckInputTaskStatus;
    pstDevPassRes->stDevPassOpsInfo.DequeueInputTask = _MI_VENC_IMPL_DequeueInputTask;
    pstDevPassRes->stDevPassOpsInfo.CheckOutputTaskStatus = _MI_VENC_IMPL_CheckOutputTaskStatus;
    pstDevPassRes->stDevPassOpsInfo.DequeueOutputTask = _MI_VENC_IMPL_DequeueOutputTask;
    pstDevPassRes->stDevPassOpsInfo.OnGetInputPortBindCapability = _MI_VENC_IMPL_OnGetInputPortBindCapability;
    pstDevPassRes->stDevPassOpsInfo.OnGetOutputPortBindCapability = MI_VENC_IMPL_OnGetOutputPortBindCapability;
    pstDevPassRes->stDevPassOpsInfo.NeedIndividualWorkThread = MI_VENC_IMPL_NeedIndividualWorkThread;
    pstDevPassRes->stDevPassOpsInfo.OnBindInputPort = MI_VENC_IMPL_OnBindInputPort;
    pstDevPassRes->stDevPassOpsInfo.OnUnBindInputPort = _MI_VENC_IMPL_OnUnBindInputPort;
    pstDevPassRes->stDevPassOpsInfo.OnUnBindInputPortPost = MI_VENC_IMPL_OnUnBindInputPortPost;
    pstDevPassRes->stDevPassOpsInfo.OnBindOutputPort = MI_VENC_IMPL_OnBindOutputPort;
    pstDevPassRes->stDevPassOpsInfo.OnUnBindOutputPort = MI_VENC_IMPL_OnUnBindOutputPort;
    pstDevPassRes->stDevPassOpsInfo.OnInputPortFrcChanged = MI_VENC_IMPL_OnInputPortFrcChanged;
    pstDevPassRes->stDevPassOpsInfo.RejectCmdq = MI_VENC_IMPL_RejectCmdq;
    pstDevPassRes->stDevPassOpsInfo.OnResetDevPass = MI_VENC_IMPL_ResetDevPass;

    if (_MI_VENC_IMPL_IsH26xDevice(u32DevId))
    {
        u32MaxTask = g_stMiVencModParam.max_h26x_task;
    }
    else
    {
        u32MaxTask = g_stMiVencModParam.max_jpe_task;
    }
    if (u32MaxTask < 1 || u32MaxTask > 4)
    {
        DBG_WRN(14884, "dev%u dev_type%u module param max_xxx_task:(%d) should be [1,%d], set to 1 as default\n", u32DevId,
                eDevType, u32MaxTask, 4);
        u32MaxTask = 1;
    }

    MHAL_VENC_INIT_PARAM(MHAL_VENC_EXTRA_CAPABILITY_t, pstDevRes->astExtraCaps[eDevType], 7);
    s32Ret = _MI_VENC_IMPL_MhalVencGetDevConfig(pstDevRes, eDevType, E_MHAL_VENC_EXTRA_CAPABILITY,
                                                (MHAL_VENC_Param_t *)&pstDevRes->astExtraCaps[eDevType]);
    if (s32Ret != MI_SUCCESS)
    {
        DBG_ERR(14896, "dev%u dev_type%u get extra capabilities. s32Ret:0x%x\n", u32DevId, eDevType, s32Ret);
        return s32Ret;
    }

    if (!pstDevRes->astExtraCaps[eDevType].bParallelChannelInqueue)
    {
        pstDevPassRes->stDevPassOpsInfo.force_accept_multi_inputtsk_count =
            min3(u32MaxTask, (MI_U32)pstDevRes->astExtraCaps[eDevType].u8MaxCountPerChn,
                 (MI_U32)pstDevRes->astExtraCaps[eDevType].u8MaxCountPerDev);
    }
    else
    {
        pstDevPassRes->stDevPassOpsInfo.force_accept_multi_inputtsk_count =
            min3(u32MaxTask, (MI_U32)pstDevRes->astExtraCaps[eDevType].u8MaxCountPerChn * VENC_MAX_CHN_NUM,
                 (MI_U32)pstDevRes->astExtraCaps[eDevType].u8MaxCountPerDev);
    }
    if (pstDevPassRes->stDevPassOpsInfo.force_accept_multi_inputtsk_count == 0)
    {
        DBG_ERR(14914, "dev%u dev_type%u force_accept_multi_inputtsk_count is 0, need check!!!\n", u32DevId, eDevType);
        pstDevPassRes->stDevPassOpsInfo.force_accept_multi_inputtsk_count = 1;
    }
    pstDevPassRes->stDevPassOpsInfo.u16InputTaskTimeoutMS = _MI_VENC_IMPL_IsH26xDevice(u32DevId) ? 1000 : 500;
    pstDevPassRes->pstDevRes = pstDevRes;

    pstModInfo = CamOsMemAlloc(sizeof(mi_sys_ModuleDevInfo_t));
    if (pstModInfo == NULL)
    {
        DBG_ERR(14927, "dev%u dev_type%u CamOsMemAlloc pstModInfo Faild\n", u32DevId, eDevType);
        return MI_ERR_VENC_NOMEM;
    }
    memset(pstModInfo, 0, sizeof(mi_sys_ModuleDevInfo_t));
    pstModInfo->eModuleId = E_MI_MODULE_ID_VENC;
    pstModInfo->u32DevId = u32DevId;
    pstModInfo->u32DevInputPortNum = 1;
    if (g_eCurrChipIdx > E_MI_SYS_CHIP_IDX_M6P && _MI_VENC_IMPL_IsH26xDevice(u32DevId))
    {
        pstModInfo->u32DevOutputPortNum = 2;
    }
    pstModInfo->u32DevChnNum = min(g_stMiVencModParam.max_chn_num, VENC_MAX_CHN_NUM);
    pstModInfo->u32DevPassNum = 1;
    pstModInfo->u64DevAddrRange = 0x100000000ULL;
    pstModInfo->u32ThreadPriority = g_stMiVencModParam.thread_priority;
    if (eDevType == E_MI_VENC_DEV_JPEG)
    {
        pstModInfo->u32ThreadPriority = g_stMiVencModParam.jpeg_thread_priority;
    }
    mi_sys_IsMmuMma(&bMmuMma);
    if (bMmuMma && !_MI_VENC_IMPL_IsH26xDevice(u32DevId))
    {
        pstModInfo->bEnableMmu = TRUE;
    }
    memcpy(&pstModInfo->astDevPassOps[0], &pstDevPassRes->stDevPassOpsInfo, sizeof(mi_sys_DevPassOpsInfo_t));
    pstModInfo->astModuleDevOps.onConfigSramBuf = _MI_VENC_IMPL_OnConfigSramBuf;
    pstModInfo->astModuleDevOps.AllowPreemptionSram = MI_VENC_IMPL_AllowPreemptionSram;

    stModuleProcfsOps.OnDumpDevAttr = _MI_VENC_IMPL_OnDumpDevAttr;
    stModuleProcfsOps.OnDumpChannelAttr = _MI_VENC_IMPL_OnDumpChannelAttr;
    stModuleProcfsOps.OnDumpInputPortAttr = _MI_VENC_IMPL_OnDumpInputPortAttr;
    stModuleProcfsOps.OnDumpOutPortAttr = _MI_VENC_IMPL_OnDumpOutPortAttr;
    stModuleProcfsOps.OnHelp = _MI_VENC_IMPL_OnHelp;
    stModuleProcfsOps.OnExecCmd = _MI_VENC_IMPL_OnExecCmd;

    pstDevRes->hMiDev = mi_sys_RegisterDev(pstModInfo, pstDevRes, &stModuleProcfsOps,
                                           MI_SYS_Proc_CommonRealGetSelfDir(MI_DEVICE_GetSelfDir_venc()));
    CamOsMemRelease(pstModInfo);
    if (!pstDevRes->hMiDev)
    {
        DBG_ERR(14988, "dev%u dev_type%u fail to register device", u32DevId, eDevType);
        return MI_ERR_VENC_NOT_CONFIG;
    }

    pstDevRes->u32MaxChnNum = min(g_stMiVencModParam.max_chn_num, VENC_MAX_CHN_NUM);
    pstDevRes->u8MaxTaskCnt = pstDevPassRes->stDevPassOpsInfo.force_accept_multi_inputtsk_count;
    CamOsAtomicSet(&pstDevRes->stAtomTaskCnt, 0);
    CamOsAtomicSet(&pstDevRes->stAtomNumImiBind, 0);
    CamOsAtomicSet(&pstDevRes->stAtomRingMode, 0);
    mi_venc_InitSw(&pstDevRes->stFps, 30, 0, _MI_VENC_IMPL_ReportDevFps, pstDevRes);
    mi_venc_InitSw(&pstDevRes->stUtil, 50, 0, _MI_VENC_IMPL_ReportDevUtil, pstDevRes);
    CamOsRtMutexInit(&pstDevRes->stRtMutexLock);
    CamOsConditionInit(&pstDevRes->MiTimeoutWaitqueue);
    CAM_OS_INIT_LIST_HEAD(&pstDevRes->list_head_task_info_of_device);
    CAM_OS_INIT_LIST_HEAD(&pstDevRes->list_head_cache_input_task);
    pstDevRes->bInit = TRUE;
    pstDevRes->bStart = TRUE;

    DBG_EXIT(15007, "dev%u dev_type%u\n", u32DevId, eDevType);
    return s32Ret;
}

static MI_S32 _MI_VENC_IMPL_CreateMhalDevice(MI_U32 u32DevId, mi_venc_Dev_e eDevType)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_VENC_IMPL_DevRes_t *pstDevRes;
    MHAL_VENC_ISR_CB_t stIsrCB;
    MHAL_VENC_RESET_CB_t stResetCB;
    MHAL_VENC_DEV_HANDLE hHalDev = NULL;

    DBG_ENTER(15020, "dev%u dev_type%u\n", u32DevId, eDevType);

    pstDevRes = _MI_VENC_IMPL_GetDevResHandle(u32DevId);
    if (pstDevRes == NULL)
    {
        DBG_ERR(15025, "dev%u dev_type%u is not created.\n", u32DevId, eDevType);
        return MI_ERR_VENC_UNEXIST;
    }
    if (!pstDevRes->astDevSupport[eDevType].bDevSupport)
    {
        return MI_SUCCESS;
    }
    if (!pstDevRes->bInit)
    {
        DBG_ERR(15036, "dev%u dev_type%u has not been inited\n", u32DevId, eDevType);
        return MI_ERR_VENC_NOT_CONFIG;
    }

    MHAL_VENC_INIT_PARAM(MHAL_VENC_ResolutionAlign_t, pstDevRes->astAlign[eDevType], 2);
    s32Ret = _MI_VENC_IMPL_MhalVencGetDevConfig(pstDevRes, eDevType, E_MHAL_VENC_HW_RESOLUTION_ALIGN,
                                                (MHAL_VENC_Param_t *)&pstDevRes->astAlign[eDevType]);
    if (s32Ret != MI_SUCCESS)
    {
        DBG_ERR(15045, "dev%u dev_type%u config alignment, s32Ret:0x%x\n", u32DevId, eDevType, s32Ret);
        return MI_ERR_VENC_NOT_CONFIG;
    }

    MHAL_VENC_INIT_PARAM(MHAL_VENC_ResolutionSpec_t, pstDevRes->astSpec[eDevType], 1);
    s32Ret = _MI_VENC_IMPL_MhalVencGetDevConfig(pstDevRes, eDevType, E_MHAL_VENC_HW_RESOLUTION_SPEC,
                                                (MHAL_VENC_Param_t *)&pstDevRes->astSpec[eDevType]);
    if (s32Ret != MI_SUCCESS)
    {
        DBG_ERR(15054, "dev%u dev_type%u config Spec, s32Ret:0x%x\n", u32DevId, eDevType, s32Ret);
        return MI_ERR_VENC_NOT_CONFIG;
    }

    if (pstDevRes->u32DevMaxWidth < pstDevRes->astSpec[eDevType].u32MinWidth
        || pstDevRes->u32DevMaxHeight < pstDevRes->astSpec[eDevType].u32MinHeight)
    {
        DBG_ERR(15071, "dev%u dev_type%u max_width:%u or max_height:%u is lower than device min_width:%u or min_height:%u\n",
                u32DevId, eDevType, pstDevRes->u32DevMaxWidth, pstDevRes->u32DevMaxHeight,
                pstDevRes->astSpec[eDevType].u32MinWidth, pstDevRes->astSpec[eDevType].u32MinHeight);
        return MI_ERR_VENC_ILLEGAL_PARAM;
    }
    if (pstDevRes->u32DevMaxWidth > pstDevRes->astSpec[eDevType].u32MaxWidth
        || pstDevRes->u32DevMaxWidth * pstDevRes->u32DevMaxHeight > pstDevRes->astSpec[eDevType].u32MaxPixel)
    {
        DBG_ERR(15086, "dev%u dev_type%u max_width:%u x max_height:%u is higer than max_pixel:%u\n", u32DevId, eDevType,
                pstDevRes->u32DevMaxWidth, pstDevRes->u32DevMaxHeight, pstDevRes->astSpec[eDevType].u32MaxPixel);
        return MI_ERR_VENC_ILLEGAL_PARAM;
    }

    if (g_eCurrChipIdx > E_MI_SYS_CHIP_IDX_P3 && !pstDevRes->bInitMhal)
    {
        MHAL_VENC_BaseAddr_t stBaseAddr;

        MHAL_VENC_INIT_PARAM(MHAL_VENC_BaseAddr_t, stBaseAddr, 1);
        mi_sys_GetDeviceBaseAddr(pstDevRes->hMiDev, &stBaseAddr.u64BaseAddr);
        s32Ret =
            _MI_VENC_IMPL_MhalVencSetDevConfig(pstDevRes, eDevType, E_MHAL_VENC_DEV_BASE_ADDR, (MHAL_VENC_Param_t *)&stBaseAddr);
        if (s32Ret != MI_SUCCESS)
        {
            DBG_ERR(15103, "dev%u dev_type%u config memory base address, s32Ret:0x%x\n", u32DevId, eDevType, s32Ret);
            return MI_ERR_VENC_NOT_CONFIG;
        }
        CamOsPrintf("dev%u dev_type%u config memory base address:0x%llx\n", u32DevId, eDevType, stBaseAddr.u64BaseAddr);
    }

    if (_MI_VENC_IMPL_IsAfterChipV3() && _MI_VENC_IMPL_IsH26xDevice(u32DevId) && !pstDevRes->bInitMhal)
    {
        MHAL_VENC_Resoluton_t stMHalResolution;
        MHAL_VENC_MMA_CB_t stMmaCB;

        memset(&stMmaCB, 0, sizeof(stMmaCB));
        stMmaCB.AllocMma = g_astMiDeviceConfig[u32DevId].AllocMma;
        stMmaCB.FreeMma = g_astMiDeviceConfig[u32DevId].FreeMma;
        stMmaCB.Map = g_astMiDeviceConfig[u32DevId].Map;
        stMmaCB.Unmap = g_astMiDeviceConfig[u32DevId].Unmap;
        stMmaCB.Flush = g_astMiDeviceConfig[u32DevId].Flush;
        stMmaCB.GetMMaHeapName = g_astMiDeviceConfig[u32DevId].GetMMaHeapName;
        stMmaCB.SetMiuProtectMMa = g_astMiDeviceConfig[u32DevId].SetMiuProtectMMa;
        s32Ret = _MI_VENC_IMPL_MhalVencSetDevConfig(pstDevRes, eDevType, E_MHAL_VENC_MMA_CB, (MHAL_VENC_Param_t *)&stMmaCB);
        if (s32Ret != MI_SUCCESS)
        {
            DBG_ERR(15126, "dev%u dev_type%u config memory callback, s32Ret:0x%x\n", u32DevId, eDevType, s32Ret);
            return MI_ERR_VENC_NOT_CONFIG;
        }

        MHAL_VENC_INIT_PARAM(MHAL_VENC_Resoluton_t, stMHalResolution, 1);
        stMHalResolution.u32Width = _MI_VENC_IMPL_GetMaxAlignWidth(pstDevRes->u32DevMaxWidth, eDevType, pstDevRes, TRUE);
        stMHalResolution.u32Height = _MI_VENC_IMPL_GetMaxAlignHeight(pstDevRes->u32DevMaxHeight, eDevType, pstDevRes, TRUE);
        if (stMHalResolution.u32Width > pstDevRes->astSpec[eDevType].u32MaxWidth
            || stMHalResolution.u32Width * stMHalResolution.u32Height > pstDevRes->astSpec[eDevType].u32MaxPixel)
        {
            DBG_WRN(15139, "dev%u dev_type%u max resolution align to %ux%u over than hw max resolution %ux%u\n", u32DevId,
                    eDevType, stMHalResolution.u32Width, stMHalResolution.u32Height, pstDevRes->astSpec[eDevType].u32MaxWidth,
                    pstDevRes->astSpec[eDevType].u32MaxPixel / pstDevRes->astSpec[eDevType].u32MaxWidth);
            stMHalResolution.u32Width = pstDevRes->astSpec[eDevType].u32MaxWidth;
            stMHalResolution.u32Height = pstDevRes->astSpec[eDevType].u32MaxPixel / pstDevRes->astSpec[eDevType].u32MaxWidth;
        }
        s32Ret = _MI_VENC_IMPL_MhalVencSetDevConfig(pstDevRes, eDevType, E_MHAL_VENC_MAX_ENCODE_RESOLUTION,
                                                    (MHAL_VENC_Param_t *)&stMHalResolution);
        if (s32Ret != MI_SUCCESS)
        {
            DBG_ERR(15152, "dev%u dev_type%u set max resolution, s32Ret:0x%x\n", u32DevId, eDevType, s32Ret);
            return MI_ERR_VENC_NOT_CONFIG;
        }

        s32Ret = _MI_VENC_IMPL_MhalVencSetDevConfig(pstDevRes, eDevType, E_MHAL_VENC_SET_FW_PATH,
                                                    (MHAL_VENC_Param_t *)g_stMiVencModParam.fw_path);
        if (s32Ret != MI_SUCCESS)
        {
            DBG_ERR(15160, "dev%u dev_type%u set fw path, s32Ret:0x%x\n", u32DevId, eDevType, s32Ret);
            return MI_ERR_VENC_NOT_CONFIG;
        }
    }

    s32Ret = _MI_VENC_IMPL_MhalVencCreateDevice(pstDevRes, eDevType, &hHalDev);
    if (s32Ret != MI_SUCCESS)
    {
        DBG_ERR(15168, "dev%u dev_type%u create device s32Ret:0x%x\n", u32DevId, eDevType, s32Ret);
        return MI_ERR_VENC_INVALID_DEVID;
    }
    pstDevRes->ahHalDev[eDevType] = hHalDev;

    if (_MI_VENC_IMPL_IsAfterChipV4())
    {
        if (eDevType != E_MI_VENC_DEV_JPEG)
        {
            MHAL_VENC_ParamInt_t stSramCfg;

            MHAL_VENC_INIT_PARAM(MHAL_VENC_ParamInt_t, stSramCfg, 1);
            s32Ret = _MI_VENC_IMPL_MhalVencGetDevConfig(pstDevRes, eDevType, E_MHAL_VENC_DEV_MAX_SRAM_SIZE,
                                                        (MHAL_VENC_Param_t *)&stSramCfg);
            if (s32Ret != MI_SUCCESS)
            {
                DBG_ERR(15182, "dev%u dev_type%u get sram size s32Ret:0x%x\n", u32DevId, eDevType, s32Ret);
                return s32Ret;
            }
            pstDevRes->stSramCfgInfo.bNeedSram = TRUE;
            pstDevRes->stSramCfgInfo.bUsePreDevBuf = FALSE;
            pstDevRes->stSramCfgInfo.bAllowPreemptionSram = FALSE;
            pstDevRes->stSramCfgInfo.u32SramSize = stSramCfg.u32Val;
        }
        else
        {
            pstDevRes->stSramCfgInfo.bNeedSram = FALSE;
            pstDevRes->stSramCfgInfo.bUsePreDevBuf = TRUE;
            pstDevRes->stSramCfgInfo.bAllowPreemptionSram = FALSE;
            pstDevRes->stSramCfgInfo.u32SramSize = 0;
        }
        CamOsPrintf("dev%u dev_type%u bAllowPreemptionSram:%u bNeedSram:%u bUsePreDevBuf:%u u32SramSize:%x\n", u32DevId, eDevType,
                    pstDevRes->stSramCfgInfo.bAllowPreemptionSram, pstDevRes->stSramCfgInfo.bNeedSram,
                    pstDevRes->stSramCfgInfo.bUsePreDevBuf, pstDevRes->stSramCfgInfo.u32SramSize);
    }

    MHAL_VENC_INIT_PARAM(MHAL_VENC_EXTRA_CAPABILITY_t, pstDevRes->astExtraCaps[eDevType], 7);
    s32Ret = _MI_VENC_IMPL_MhalVencGetDevConfig(pstDevRes, eDevType, E_MHAL_VENC_EXTRA_CAPABILITY,
                                                (MHAL_VENC_Param_t *)&pstDevRes->astExtraCaps[eDevType]);
    if (s32Ret != MI_SUCCESS)
    {
        DBG_ERR(15207, "dev%u dev_type%u get extra capabilities, s32Ret:0x%x\n", u32DevId, eDevType, s32Ret);
        goto EXIT;
    }

    if (eDevType != E_MI_VENC_DEV_JPEG)
    {
        MHAL_VENC_INIT_PARAM(MHAL_VENC_DEV_SW_SPEC_t, pstDevRes->astSWSpec[eDevType], 1);
        s32Ret = _MI_VENC_IMPL_MhalVencGetDevConfig(pstDevRes, eDevType, E_MHAL_VENC_DEV_SW_SPEC,
                                                    (MHAL_VENC_Param_t *)&pstDevRes->astSWSpec[eDevType]);
        if (s32Ret != MI_SUCCESS)
        {
            DBG_ERR(15218, "dev%u dev_type%u get software Spec, s32Ret:0x%x\n", u32DevId, eDevType, s32Ret);
            goto EXIT;
        }

        if (_MI_VENC_IMPL_IsAfterChipV4())
        {
            MHAL_VENC_INIT_PARAM(MHAL_VENC_ISR_CB_t, stIsrCB, 1);
            stIsrCB.IsrCB = g_astMiDeviceConfig[pstDevRes->u32DevId].IsrCB;
            s32Ret = _MI_VENC_IMPL_MhalVencSetDevConfig(pstDevRes, eDevType, E_MHAL_VENC_ISR_CB, (MHAL_VENC_Param_t *)&stIsrCB);
            if (s32Ret != MI_SUCCESS)
            {
                DBG_ERR(15231, "Unable to set isr callback.\n");
                return MI_ERR_VENC_NOT_CONFIG;
            }

            MHAL_VENC_INIT_PARAM(MHAL_VENC_RESET_CB_t, stResetCB, 1);
            stResetCB.ResetCB = g_astMiDeviceConfig[pstDevRes->u32DevId].ResetCB;
            s32Ret =
                _MI_VENC_IMPL_MhalVencSetDevConfig(pstDevRes, eDevType, E_MHAL_VENC_RESET_CB, (MHAL_VENC_Param_t *)&stResetCB);
            if (s32Ret != MI_SUCCESS)
            {
                DBG_ERR(15241, "dev%u dev_type%u set reset callback, s32Ret:0x%x\n", u32DevId, eDevType, s32Ret);
                goto EXIT;
            }
        }
    }

    if (!_MI_VENC_IMPL_IsAfterChipV4() || eDevType == E_MI_VENC_DEV_JPEG)
    {
        _MI_VENC_IMPL_RequestIrq(pstDevRes, eDevType);
    }
    pstDevRes->bInitMhal = TRUE;

    DBG_EXIT(15253, "dev%u dev_type%u\n", u32DevId, eDevType);
    return MI_SUCCESS;

EXIT:
    if (pstDevRes->ahHalDev[eDevType])
    {
        s32Ret = _MI_VENC_IMPL_MhalVencDestroyDevice(pstDevRes, eDevType);
        if (s32Ret != MI_SUCCESS)
        {
            DBG_ERR(15262, "dev%u dev_type%u destroy device, s32Ret:0x%x\n", u32DevId, eDevType, s32Ret);
        }
        pstDevRes->ahHalDev[eDevType] = NULL;
    }

    return MI_ERR_VENC_NOT_CONFIG;
}

static inline MI_S32 _MI_VENC_IMPL_CreateDevice(MI_VENC_DEV VeDev)
{
    MI_S32 s32Ret = MI_SUCCESS;
    int i;

    for (i = 0; i < E_MI_VENC_DEV_ID_MAX; i++)
    {
        if (!g_stDevArray[g_eCurrChipIdx].dev[i].bEnable || g_stDevArray[g_eCurrChipIdx].dev[i].u32DevId != VeDev)
        {
            continue;
        }
        CamOsPrintf("Create mi dev%u dev_type%u\n", VeDev, g_stDevArray[g_eCurrChipIdx].dev[i].eDev);
        s32Ret = _MI_VENC_IMPL_CreateMiDevice(g_stDevArray[g_eCurrChipIdx].dev[i].u32DevId,
                                              g_stDevArray[g_eCurrChipIdx].dev[i].eDev);
        if (s32Ret != MI_SUCCESS)
        {
            DBG_ERR(15290, "Unable to Create mi dev%u dev_type%u\n", g_stDevArray[g_eCurrChipIdx].dev[i].u32DevId,
                    g_stDevArray[g_eCurrChipIdx].dev[i].eDev);
            goto EXIT;
        }
    }

    for (i = 0; i < E_MI_VENC_DEV_ID_MAX; i++)
    {
        if (!g_stDevArray[g_eCurrChipIdx].dev[i].bEnable || g_stDevArray[g_eCurrChipIdx].dev[i].u32DevId != VeDev)
        {
            continue;
        }
        CamOsPrintf("Create mhal dev%u dev_type%u\n", VeDev, g_stDevArray[g_eCurrChipIdx].dev[i].eDev);
        s32Ret = _MI_VENC_IMPL_CreateMhalDevice(g_stDevArray[g_eCurrChipIdx].dev[i].u32DevId,
                                                g_stDevArray[g_eCurrChipIdx].dev[i].eDev);
        if (s32Ret != MI_SUCCESS)
        {
            DBG_ERR(15310, "Unable to Create mhal dev%u dev_type%u\n", g_stDevArray[g_eCurrChipIdx].dev[i].u32DevId,
                    g_stDevArray[g_eCurrChipIdx].dev[i].eDev);
            goto EXIT;
        }
    }

    return MI_SUCCESS;

EXIT:
    _MI_VENC_IMPL_DestroyDevice(VeDev, FALSE);
    return MI_ERR_VENC_NOT_CONFIG;
}

static inline void _MI_VENC_IMPL_InitModRes(void)
{
    memset(&g_stModRes, 0, sizeof(MI_VENC_IMPL_ModRes_t));
    CamOsTsemInit(&g_stModRes.semLock, 1);
}

void MI_VENC_ModParam_Init(void)
{
    g_stMiVencModParam.reencode_dqf = reencode_dqf;
    g_stMiVencModParam.reencode_dqp = reencode_dqp;
    g_stMiVencModParam.reencode_max_cnt = reencode_max_cnt;
    g_stMiVencModParam.discard_dqf = discard_dqf;
    g_stMiVencModParam.discard_dqp = discard_dqp;
    g_stMiVencModParam.discard_max_cnt = discard_max_cnt;
    g_stMiVencModParam.frm_lost_win = frm_lost_win;
    strncpy(g_stMiVencModParam.mock_in, mock_in, sizeof(g_stMiVencModParam.mock_in));
    strncpy(g_stMiVencModParam.mock_out, mock_out, sizeof(g_stMiVencModParam.mock_out));
    g_stMiVencModParam.use_anti_tamper = use_anti_tamper;
    g_stMiVencModParam.h264_height_16x = h264_height_16x;
    g_stMiVencModParam.use_ring_ref = use_ring_ref;
    g_stMiVencModParam.max_h26x_width = max_h26x_width;
    g_stMiVencModParam.max_h26x_height = max_h26x_height;
    g_stMiVencModParam.max_jpe_width = max_jpe_width;
    g_stMiVencModParam.max_jpe_height = max_jpe_height;
    g_stMiVencModParam.max_h26x_task = max_h26x_task;
    g_stMiVencModParam.max_jpe_task = max_jpe_task;
    strncpy(g_stMiVencModParam.fw_path, fw_path, sizeof(g_stMiVencModParam.fw_path));
    g_stMiVencModParam.mi_timeout_reset = mi_timeout_reset;
    g_stMiVencModParam.jpeg_timeout_reset = jpeg_timeout_reset;
    g_stMiVencModParam.max_ring_pool_size = max_ring_pool_size;
    g_stMiVencModParam.thread_priority = thread_priority;
    g_stMiVencModParam.enable_mem_cmdq = enable_mem_cmdq;
    g_stMiVencModParam.compress_mode = compress_mode;
    g_stMiVencModParam.max_chn_num = max_chn_num;
}

void MI_VENC_IMPL_Insmod(void)
{
    MI_VENC_ModParam_Init();
    _MI_VENC_IMPL_InitModRes();
}

void MI_VENC_IMPL_Rmmod(void)
{
    CamOsTsemDeinit(&g_stModRes.semLock);
}

void MI_VENC_IMPL_Init(void)
{
    MI_U32 i;
    MI_BOOL bFoundChip = FALSE;
    mi_sys_ChipIdx_e eChipIdx;

    DBG_ENTER(15383, "\n");
    mi_sys_RecodeTimeStamp(15384, "MI_VENC_IMPL_Init");

    CamOsTsemDown(&g_stModRes.semLock);
    if (g_stModRes.u32InitCnt++)
    {
        CamOsTsemUp(&g_stModRes.semLock);
        return;
    }

    eChipIdx = mi_sys_GetPlatFormIdx();
    for (i = 0; i < E_MI_SYS_CHIP_IDX_MAX; i++)
    {
        if (g_stDevArray[i].eChipIdx == eChipIdx)
        {
            g_eCurrChipIdx = eChipIdx;
            bFoundChip = TRUE;
            break;
        }
    }
    if (!bFoundChip)
    {
        DBG_ERR(15406, "This platform is not support, %d\n", eChipIdx);
        CamOsTsemUp(&g_stModRes.semLock);
        return;
    }
    CamOsTsemUp(&g_stModRes.semLock);
    DBG_EXIT(15412, "\n");
}

static inline MI_S32 _MI_VENC_IMPL_StopMiDevice(MI_U32 u32DevId, MI_BOOL bBlock)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_VENC_IMPL_DevRes_t *pstDevRes;

    DBG_ENTER(15420, "dev%u\n", u32DevId);

    pstDevRes = _MI_VENC_IMPL_GetDevResHandle(u32DevId);
    if (pstDevRes == NULL)
    {
        DBG_ERR(15425, "dev%u is not created.\n", u32DevId);
        return MI_ERR_VENC_UNEXIST;
    }

    if (pstDevRes->bStart)
    {
        int i, retry = 5;
        MI_BOOL bAllClear;

        while (--retry)
        {
            bAllClear = TRUE;
            for (i = 0; i < pstDevRes->u32MaxChnNum; i++)
            {
                MI_VENC_IMPL_ChnRes_t *pstChnRes = pstDevRes->pastSlotChnRes[i];
                MI_U32 u32ChnId;

                if (!pstChnRes)
                {
                    continue;
                }
                u32ChnId = pstChnRes->u32ChnId;
                if (pstChnRes->bStart)
                {
                    DBG_WRN(15453, "dev%u chn%u is still running!\n", u32DevId, u32ChnId);
                    s32Ret = MI_VENC_IMPL_StopRecvPic(u32DevId, u32ChnId, bBlock);
                    if (s32Ret != MI_SUCCESS)
                    {
                        DBG_ERR(15457, "Unable to stop dev%u chn%u\n", u32DevId, u32ChnId);
                        bAllClear = FALSE;
                    }
                }
                if (pstChnRes->bCreate)
                {
                    DBG_WRN(15464, "dev%u chn%u is still created!\n", u32DevId, u32ChnId);
                    s32Ret = MI_VENC_IMPL_DestroyChn(u32DevId, u32ChnId, bBlock);
                    if (s32Ret != MI_SUCCESS)
                    {
                        DBG_ERR(15468, "Unable to destroy dev%u chu%u\n", u32DevId, u32ChnId);
                        bAllClear = FALSE;
                    }
                }
            }
            if (bAllClear)
            {
                break;
            }
            DBG_ERR(15480, "Sleep 1000\n");
            CamOsMsSleep(1000);
        }
        if (!bAllClear)
        {
            return MI_ERR_VENC_CHN_NOT_STOPPED;
        }
    }
    pstDevRes->bStart = FALSE;

    DBG_EXIT(15487, "dev%u\n", u32DevId);
    return s32Ret;
}

static inline MI_S32 _MI_VENC_IMPL_DestroyMiDevice(MI_U32 u32DevId)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_VENC_IMPL_DevRes_t *pstDevRes;
    int i;

    DBG_ENTER(15497, "dev%u\n", u32DevId);

    pstDevRes = _MI_VENC_IMPL_GetDevResHandle(u32DevId);
    if (pstDevRes && pstDevRes->bInit)
    {
        CamOsRtMutexDestroy(&pstDevRes->stRtMutexLock);
        s32Ret = mi_sys_UnRegisterDev(pstDevRes->hMiDev);
        if (s32Ret != MI_SUCCESS)
        {
            DBG_ERR(15508, "dev%u mi_sys_UnRegisterDev, s32Ret:0x%x\n", u32DevId, s32Ret);
            return s32Ret;
        }
        for (i = 0; i < VENC_MAX_CHN_NUM; i++)
        {
            _MI_VENC_IMPL_FreeChnResHandle(u32DevId, i);
        }
        pstDevRes->bInit = FALSE;
        _MI_VENC_IMPL_FreeDevResHandle(u32DevId);
    }

    DBG_EXIT(15522, "dev%u\n", u32DevId);
    return s32Ret;
}

static inline MI_S32 _MI_VENC_IMPL_DestroyMhalDevice(MI_U32 u32DevId, mi_venc_Dev_e eDevType)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_VENC_IMPL_DevRes_t *pstDevRes;

    DBG_ENTER(15531, "dev%u dev_type%u\n", u32DevId, eDevType);

    pstDevRes = _MI_VENC_IMPL_GetDevResHandle(u32DevId);
    if (pstDevRes == NULL)
    {
        DBG_ERR(15536, "dev%u dev_type%u is not created.\n", u32DevId, eDevType);
        return MI_ERR_VENC_UNEXIST;
    }

    if (pstDevRes->au32IrqNum[eDevType] && pstDevRes->au32IrqNum[eDevType] != 10000)
    {
        _MI_VENC_IMPL_KernelFreeIrq(pstDevRes->au32IrqNum[eDevType], &pstDevRes->aeMiDevType[eDevType]);
        pstDevRes->au32IrqNum[eDevType] = 0;
        pstDevRes->u8RequestIrqCnt--;
    }

    if (pstDevRes->ahHalDev[eDevType])
    {
        s32Ret = _MI_VENC_IMPL_MhalVencDestroyDevice(pstDevRes, eDevType);
        if (s32Ret != MI_SUCCESS)
        {
            DBG_ERR(15552, "Unable to destroy dev%u dev_type%u, s32Ret:0x%x\n", u32DevId, eDevType, s32Ret);
        }
        pstDevRes->ahHalDev[eDevType] = NULL;
        pstDevRes->bInitMhal = FALSE;
    }

    DBG_EXIT(15559, "dev%u dev_type%u\n", u32DevId, eDevType);
    return s32Ret;
}

static MI_S32 _MI_VENC_IMPL_DestroyDevice(MI_VENC_DEV VeDev, MI_BOOL bBlock)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_U8 i;

    for (i = 0; i < E_MI_VENC_DEV_ID_MAX; i++)
    {
        if (g_stDevArray[g_eCurrChipIdx].dev[i].bEnable && g_stDevArray[g_eCurrChipIdx].dev[i].u32DevId == VeDev)
        {
            CamOsPrintf("stop mi dev%u dev_type%u\n", VeDev, g_stDevArray[g_eCurrChipIdx].dev[i].eDev);
            s32Ret = _MI_VENC_IMPL_StopMiDevice(g_stDevArray[g_eCurrChipIdx].dev[i].u32DevId, bBlock);
            if (s32Ret != MI_SUCCESS)
            {
                DBG_ERR(15581, "Unable to stop mi dev%u dev_type%u\n", g_stDevArray[g_eCurrChipIdx].dev[i].u32DevId,
                        g_stDevArray[g_eCurrChipIdx].dev[i].eDev);
                return MI_ERR_VENC_NOT_CONFIG;
            }
            else
            {
                MI_U32 u32DevId = g_stDevArray[g_eCurrChipIdx].dev[i].u32DevId;
                MI_VENC_IMPL_DevRes_t *pstDevRes = _MI_VENC_IMPL_GetDevResHandle(u32DevId);
                mi_rgn_ProcessCmdInfo_t stCmdInfo;

                memset(&stCmdInfo, 0, sizeof(stCmdInfo));
                stCmdInfo.stChnPort.eModId = E_MI_MODULE_ID_VENC;
                stCmdInfo.stChnPort.s32DevId = u32DevId;
                if (_MI_VENC_IMPL_IsJpegDevice(u32DevId))
                {
                    stCmdInfo.stChnPortAttr.enType = E_MI_RGN_SRC_TYPE_JPE;
                }
                else
                {
                    stCmdInfo.stChnPortAttr.enType = E_MI_RGN_SRC_TYPE_VENC;
                }
                stCmdInfo.stChnPortAttr.s32ProcessSourceId = _MI_VENC_IMPL_GetRgnSrcId(pstDevRes);
                mi_rgn_CloseGwin(&stCmdInfo, NULL);
            }
        }
    }

    for (i = 0; i < E_MI_VENC_DEV_ID_MAX; i++)
    {
        if (g_stDevArray[g_eCurrChipIdx].dev[i].bEnable && g_stDevArray[g_eCurrChipIdx].dev[i].u32DevId == VeDev)
        {
            CamOsPrintf("destroy mhal dev%u dev_type%u\n", VeDev, g_stDevArray[g_eCurrChipIdx].dev[i].eDev);
            s32Ret = _MI_VENC_IMPL_DestroyMhalDevice(g_stDevArray[g_eCurrChipIdx].dev[i].u32DevId,
                                                     g_stDevArray[g_eCurrChipIdx].dev[i].eDev);
            if (s32Ret != MI_SUCCESS)
            {
                DBG_ERR(15619, "Unable to destroy mhal dev%u dev_type%u\n", g_stDevArray[g_eCurrChipIdx].dev[i].u32DevId,
                        g_stDevArray[g_eCurrChipIdx].dev[i].eDev);
                return MI_ERR_VENC_NOT_CONFIG;
            }
        }
    }

    for (i = 0; i < E_MI_VENC_DEV_ID_MAX; i++)
    {
        if (g_stDevArray[g_eCurrChipIdx].dev[i].bEnable && g_stDevArray[g_eCurrChipIdx].dev[i].u32DevId == VeDev)
        {
            CamOsPrintf("destroy mi dev%u dev_type%u\n", VeDev, g_stDevArray[g_eCurrChipIdx].dev[i].eDev);
            s32Ret = _MI_VENC_IMPL_DestroyMiDevice(g_stDevArray[g_eCurrChipIdx].dev[i].u32DevId);
            if (s32Ret != MI_SUCCESS)
            {
                DBG_ERR(15638, "Unable to destroy mi dev%u dev_type%u\n", g_stDevArray[g_eCurrChipIdx].dev[i].u32DevId,
                        g_stDevArray[g_eCurrChipIdx].dev[i].eDev);
                return MI_ERR_VENC_NOT_CONFIG;
            }
        }
    }

    return MI_SUCCESS;
}

static inline MI_S32 _MI_VENC_IMPL_DeinitDevInChannel(MI_U32 u32DevId)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_VENC_IMPL_DevRes_t *pstDevRes;
    MI_U32 i;

    if (!g_stModRes.bCreateDevInChannel[u32DevId] || !g_stModRes.u32InitDev[u32DevId])
    {
        return MI_SUCCESS;
    }

    pstDevRes = _MI_VENC_IMPL_GetDevResHandle(u32DevId);
    if (pstDevRes == NULL)
    {
        DBG_ERR(15661, "Dev%u pstDevRes is null\n", u32DevId);
        return MI_ERR_VENC_UNDEFINED;
    }

    for (i = 0; i < pstDevRes->u32MaxChnNum; i++)
    {
        if (pstDevRes->pastSlotChnRes[i])
        {
            return MI_SUCCESS;
        }
    }

    s32Ret = MI_VENC_IMPL_DeInitDev(u32DevId, FALSE);
    if (s32Ret != MI_SUCCESS)
    {
        DBG_ERR(15678, "Deinit dev%u err:0x%x\n", u32DevId, s32Ret);
        return s32Ret;
    }
    g_stModRes.bCreateDevInChannel[u32DevId] = FALSE;

    return s32Ret;
}

void MI_VENC_IMPL_DeInit(void)
{
    MI_U32 i;
    MI_BOOL bLive = FALSE;

    DBG_ENTER(15689, "\n");

    CamOsTsemDown(&g_stModRes.semLock);
    g_stModRes.u32InitCnt--;
    if (g_stModRes.u32InitCnt)
    {
        CamOsTsemUp(&g_stModRes.semLock);
        return;
    }
    for (i = 0; i < E_MI_VENC_DEV_ID_MAX; i++)
    {
        if (g_stModRes.u32InitDev[i])
        {
            DBG_ERR(15697, "dev%u is still in use, the module stays loaded\n", i);
            g_stModRes.bLeftOver[i] = TRUE;
            bLive = TRUE;
        }
    }
    if (bLive && !g_stModRes.bModuleHeld)
    {
        __module_get(THIS_MODULE);
    }
    else if (!bLive && g_stModRes.bModuleHeld)
    {
        module_put(THIS_MODULE);
    }
    g_stModRes.bModuleHeld = bLive;
    CamOsTsemUp(&g_stModRes.semLock);
    printk(KERN_NOTICE "[MI_VENC] DeInit\n");

    DBG_EXIT(15700, "\n");
}

static inline MS_S32 _MI_VENC_IMPL_MhalVencCreateDevice(MI_VENC_IMPL_DevRes_t *pstDevRes, mi_venc_Dev_e eDevType,
                                                        MHAL_VENC_DEV_HANDLE *phDev)
{
    MI_S32 s32Ret = MI_SUCCESS;

    switch (eDevType)
    {
        case E_MI_VENC_DEV_H264:
        case E_MI_VENC_DEV_H265:
        case E_MI_VENC_DEV_JPEG:
            break;
        default:
            DBG_ERR(15716, "Unsupported device%u type:%d\n", pstDevRes->u32DevId, eDevType);
            return MI_ERR_VENC_NOT_SUPPORT;
    }

    if (pstDevRes->apstDrv[eDevType]->CreateDevice)
    {
        s32Ret = pstDevRes->apstDrv[eDevType]->CreateDevice(g_astMiDeviceConfig[pstDevRes->u32DevId].u32MhalDevId, phDev);
    }

    return s32Ret;
}

static MS_S32 _MI_VENC_IMPL_MhalVencDestroyDevice(MI_VENC_IMPL_DevRes_t *pstDevRes, mi_venc_Dev_e eDevType)
{
    MI_S32 s32Ret = MI_SUCCESS;

    if (eDevType >= E_MI_VENC_DEV_MAX)
    {
        DBG_ERR(15750, "dev%u type:%u error\n", pstDevRes->u32DevId, eDevType);
        return MI_ERR_VENC_ILLEGAL_PARAM;
    }
    VENC_CHECK_NULL(15754, pstDevRes);
    VENC_CHECK_NULL(15755, pstDevRes->apstDrv[eDevType]);

    if (pstDevRes->apstDrv[eDevType]->DestroyDevice)
    {
        s32Ret = pstDevRes->apstDrv[eDevType]->DestroyDevice(pstDevRes->ahHalDev[eDevType]);
    }

    pstDevRes->aeMiDevType[eDevType] = E_MI_VENC_DEV_MAX;
    pstDevRes->ahHalDev[eDevType] = NULL;
    pstDevRes->apstDrv[eDevType] = NULL;

    return s32Ret;
}

static MS_S32 _MI_VENC_IMPL_MhalVencSetDevConfig(MI_VENC_IMPL_DevRes_t *pstDevRes, mi_venc_Dev_e eDevType,
                                                 MHAL_VENC_IDX eIdx, MHAL_VENC_Param_t *pstParam)
{
    MHAL_VENC_DEV_HANDLE hDev;

    if (eDevType >= E_MI_VENC_DEV_MAX)
    {
        DBG_ERR(15788, "dev%u type:%u error\n", pstDevRes->u32DevId, eDevType);
        return MI_ERR_VENC_ILLEGAL_PARAM;
    }
    VENC_CHECK_NULL(15792, pstDevRes);
    VENC_CHECK_NULL(15793, pstDevRes->apstDrv[eDevType]);
    VENC_CHECK_NULL(15794, pstParam);

    if (!pstDevRes->apstDrv[eDevType]->SetDevConfig)
    {
        return MI_SUCCESS;
    }

    hDev = pstDevRes->ahHalDev[eDevType];
    if (!hDev)
    {
        hDev = (MHAL_VENC_DEV_HANDLE)&g_astMiDeviceConfig[pstDevRes->u32DevId];
    }
    return pstDevRes->apstDrv[eDevType]->SetDevConfig(hDev, eIdx, pstParam);
}

static MS_S32 _MI_VENC_IMPL_MhalVencGetDevConfig(MI_VENC_IMPL_DevRes_t *pstDevRes, mi_venc_Dev_e eDevType,
                                                 MHAL_VENC_IDX eIdx, MHAL_VENC_Param_t *pstParam)
{
    MHAL_VENC_DEV_HANDLE hDev;

    if (eDevType >= E_MI_VENC_DEV_MAX)
    {
        DBG_ERR(15818, "dev%u type:%u error\n", pstDevRes->u32DevId, eDevType);
        return MI_ERR_VENC_ILLEGAL_PARAM;
    }
    VENC_CHECK_NULL(15822, pstDevRes);
    VENC_CHECK_NULL(15823, pstDevRes->apstDrv[eDevType]);
    VENC_CHECK_NULL(15824, pstParam);

    if (!pstDevRes->apstDrv[eDevType]->GetDevConfig)
    {
        return MI_SUCCESS;
    }

    hDev = pstDevRes->ahHalDev[eDevType];
    if (!hDev)
    {
        hDev = (MHAL_VENC_DEV_HANDLE)&g_astMiDeviceConfig[pstDevRes->u32DevId];
    }
    return pstDevRes->apstDrv[eDevType]->GetDevConfig(hDev, eIdx, pstParam);
}

static inline MS_S32 _MI_VENC_IMPL_MhalVencCreateInstance(MI_VENC_IMPL_DevRes_t *pstDevRes, mi_venc_Dev_e eDevType,
                                                          MHAL_VENC_INST_HANDLE *phInst)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MHAL_VENC_Drv_t *pstDrv;
    MHAL_VENC_DEV_HANDLE hDev;

    VENC_CHECK_NULL(15848, phInst);

    if (*phInst)
    {
        DBG_ERR(15858, "MHAL driver channel has already initialized.\n");
        return MI_ERR_VENC_NOT_PERM;
    }

    pstDrv = pstDevRes->apstDrv[eDevType];
    hDev = pstDevRes->ahHalDev[eDevType];
    VENC_CHECK_NULL(15865, pstDrv);
    VENC_CHECK_NULL(15866, hDev);

    if (pstDrv->CreateInstance)
    {
        s32Ret = pstDrv->CreateInstance(hDev, phInst);
        if (s32Ret)
        {
            DBG_ERR(15873, "CreateInstance err:0x%x\n", s32Ret);
            return s32Ret;
        }
    }

    if (!*phInst)
    {
        DBG_ERR(15880, "No Instance Ptr\n");
        return MI_ERR_VENC_NULL_PTR;
    }

    return s32Ret;
}

static MS_S32 _MI_VENC_IMPL_MhalVencDestroyInstance(MI_VENC_IMPL_ChnRes_t *pstChnRes)
{
    MI_S32 s32Ret = MI_SUCCESS;
    mi_venc_Dev_e eDevType;

    VENC_CHECK_NULL(15893, pstChnRes);
    VENC_CHECK_NULL(15894, pstChnRes->pstDevRes);

    eDevType = pstChnRes->eDevType;
    if (eDevType >= E_MI_VENC_DEV_MAX)
    {
        DBG_ERR(15900, "dev%u chn%u type:%u error\n", pstChnRes->pstDevRes->u32DevId, pstChnRes->u32ChnId, eDevType);
        return MI_ERR_VENC_ILLEGAL_PARAM;
    }
    VENC_CHECK_NULL(15904, pstChnRes->pstDevRes->apstDrv[eDevType]);

    if (pstChnRes->hInst && pstChnRes->pstDevRes->apstDrv[eDevType]->DestroyInstance)
    {
        s32Ret = pstChnRes->pstDevRes->apstDrv[eDevType]->DestroyInstance(pstChnRes->hInst);
        pstChnRes->hInst = NULL;
    }

    return s32Ret;
}

static inline MS_S32 _MI_VENC_IMPL_MhalVencQueryBufSize(MI_VENC_IMPL_ChnRes_t *pstChnRes, MHAL_VENC_InternalBuf_t *pstSize)
{
    mi_venc_Dev_e eDevType;

    VENC_CHECK_NULL(15928, pstChnRes);
    VENC_CHECK_NULL(15929, pstChnRes->pstDevRes);
    VENC_CHECK_NULL(15930, pstSize);

    eDevType = pstChnRes->eDevType;
    if (eDevType >= E_MI_VENC_DEV_MAX)
    {
        DBG_ERR(15936, "dev%u chn%u type:%u error\n", pstChnRes->pstDevRes->u32DevId, pstChnRes->u32ChnId, eDevType);
        return MI_ERR_VENC_ILLEGAL_PARAM;
    }
    VENC_CHECK_NULL(15940, pstChnRes->pstDevRes->apstDrv[eDevType]);

    if (!pstChnRes->pstDevRes->apstDrv[eDevType]->QueryBufSize)
    {
        return MI_SUCCESS;
    }
    return pstChnRes->pstDevRes->apstDrv[eDevType]->QueryBufSize(pstChnRes->hInst, pstSize);
}

static MS_S32 _MI_VENC_IMPL_MhalVencSetParam(MI_VENC_IMPL_ChnRes_t *pstChnRes, MHAL_VENC_IDX eType, MHAL_VENC_Param_t *pstParam)
{
    mi_venc_Dev_e eDevType;

    VENC_CHECK_NULL(15959, pstChnRes);
    VENC_CHECK_NULL(15960, pstChnRes->pstDevRes);
    VENC_CHECK_NULL(15961, pstParam);

    eDevType = pstChnRes->eDevType;
    if (eDevType >= E_MI_VENC_DEV_MAX)
    {
        DBG_ERR(15967, "dev%u chn%u type:%u error\n", pstChnRes->pstDevRes->u32DevId, pstChnRes->u32ChnId, eDevType);
        return MI_ERR_VENC_ILLEGAL_PARAM;
    }
    VENC_CHECK_NULL(15971, pstChnRes->pstDevRes->apstDrv[eDevType]);

    if (!pstChnRes->pstDevRes->apstDrv[eDevType]->SetParam)
    {
        return MI_SUCCESS;
    }
    return pstChnRes->pstDevRes->apstDrv[eDevType]->SetParam(pstChnRes->hInst, eType, pstParam);
}

static MS_S32 _MI_VENC_IMPL_MhalVencGetParam(MI_VENC_IMPL_ChnRes_t *pstChnRes, MHAL_VENC_IDX eType, MHAL_VENC_Param_t *pstParam)
{
    mi_venc_Dev_e eDevType;

    VENC_CHECK_NULL(15990, pstChnRes);
    VENC_CHECK_NULL(15991, pstChnRes->pstDevRes);

    eDevType = pstChnRes->eDevType;
    if (eDevType >= E_MI_VENC_DEV_MAX)
    {
        DBG_ERR(15998, "dev%u chn%u type:%u error\n", pstChnRes->pstDevRes->u32DevId, pstChnRes->u32ChnId, eDevType);
        return MI_ERR_VENC_ILLEGAL_PARAM;
    }
    VENC_CHECK_NULL(16002, pstChnRes->pstDevRes->apstDrv[eDevType]);

    if (!pstChnRes->pstDevRes->apstDrv[eDevType]->GetParam)
    {
        return MI_SUCCESS;
    }
    return pstChnRes->pstDevRes->apstDrv[eDevType]->GetParam(pstChnRes->hInst, eType, pstParam);
}

static inline MS_S32 _MI_VENC_IMPL_MhalVencGetEngStatus(MI_VENC_IMPL_DevRes_t *pstDevRes, mi_venc_Dev_e eDevType,
                                                        MHAL_VENC_EncStatus_t *pstEncStatus)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MHAL_VENC_Drv_t *pstDrv;

    if (!pstDevRes || eDevType >= E_MI_VENC_DEV_MAX)
    {
        return MI_ERR_VENC_ILLEGAL_PARAM;
    }

    VENC_CHECK_NULL(16029, pstDevRes->apstDrv[eDevType]);
    pstDrv = pstDevRes->apstDrv[eDevType];

    if (pstDrv->GetEngStatus)
    {
        s32Ret = pstDrv->GetEngStatus(pstDevRes->ahHalDev[eDevType], pstEncStatus);
    }

    return s32Ret;
}

static inline MS_S32 _MI_VENC_IMPL_MhalVencCheckInstanceStatus(MI_VENC_IMPL_ChnRes_t *pstChnRes,
                                                               MHAL_VENC_InstanceStatus_e *penStatus)
{
    MI_S32 s32Ret = MI_SUCCESS;
    mi_venc_Dev_e eDevType;

    VENC_CHECK_NULL(16049, pstChnRes->pstDevRes);
    VENC_CHECK_NULL(16050, penStatus);

    eDevType = pstChnRes->eDevType;
    if (eDevType >= E_MI_VENC_DEV_MAX)
    {
        DBG_ERR(16056, "dev%u chn%u type:%u error\n", pstChnRes->pstDevRes->u32DevId, pstChnRes->u32ChnId, eDevType);
        return MI_ERR_VENC_ILLEGAL_PARAM;
    }
    VENC_CHECK_NULL(16060, pstChnRes->pstDevRes->apstDrv[eDevType]);

    if (pstChnRes->pstDevRes->apstDrv[eDevType]->CheckInstanceStatus)
    {
        s32Ret = pstChnRes->pstDevRes->apstDrv[eDevType]->CheckInstanceStatus(pstChnRes->hInst, penStatus);
        if (s32Ret)
        {
            DBG_ERR(16069, "err:0x%x\n", s32Ret);
        }
    }

    return s32Ret;
}

static MS_S32 _MI_VENC_IMPL_MhalVencEncodeCancel(MI_VENC_IMPL_ChnRes_t *pstChnRes)
{
    mi_venc_Dev_e eDevType;

    VENC_CHECK_NULL(16082, pstChnRes);
    VENC_CHECK_NULL(16083, pstChnRes->pstDevRes);

    eDevType = pstChnRes->eDevType;
    if (eDevType >= E_MI_VENC_DEV_MAX)
    {
        DBG_ERR(16089, "dev%u chn%u type:%u error\n", pstChnRes->pstDevRes->u32DevId, pstChnRes->u32ChnId, eDevType);
        return MI_ERR_VENC_ILLEGAL_PARAM;
    }
    VENC_CHECK_NULL(16093, pstChnRes->pstDevRes->apstDrv[eDevType]);

    if (!pstChnRes->pstDevRes->apstDrv[eDevType]->EncodeCancel)
    {
        return MI_SUCCESS;
    }
    return pstChnRes->pstDevRes->apstDrv[eDevType]->EncodeCancel(pstChnRes->hInst);
}

static inline MS_S32 _MI_VENC_IMPL_MhalVencEncodeOneFrame(MI_VENC_IMPL_ChnRes_t *pstChnRes, MHAL_VENC_InOutBuf_t *pInOutBuf)
{
    MI_S32 s32Ret = MI_SUCCESS;
    mi_venc_Dev_e eDevType;

    VENC_CHECK_NULL(16112, pstChnRes->pstDevRes);

    eDevType = pstChnRes->eDevType;
    if (eDevType >= E_MI_VENC_DEV_MAX)
    {
        DBG_ERR(16119, "dev%u chn%u type:%u error\n", pstChnRes->pstDevRes->u32DevId, pstChnRes->u32ChnId, eDevType);
        return MI_ERR_VENC_ILLEGAL_PARAM;
    }
    VENC_CHECK_NULL(16123, pstChnRes->pstDevRes->apstDrv[eDevType]);

    if (pstChnRes->pstDevRes->apstDrv[eDevType]->EncodeOneFrame)
    {
        s32Ret = pstChnRes->pstDevRes->apstDrv[eDevType]->EncodeOneFrame(pstChnRes->hInst, pInOutBuf);
        if (s32Ret)
        {
            DBG_ERR(16132, "err:0x%x\n", s32Ret);
        }
    }

    return s32Ret;
}

static MS_S32 _MI_VENC_IMPL_MhalVencEncodeAddOutBuff(MI_VENC_IMPL_DevRes_t *pstDevRes, mi_venc_Dev_e eDevType,
                                                     MHAL_VENC_AddOutBuf_t *pstAddOutBuf)
{
    VENC_CHECK_NULL(16145, pstDevRes);

    if (eDevType >= E_MI_VENC_DEV_MAX)
    {
        DBG_ERR(16150, "dev%u type:%u error\n", pstDevRes->u32DevId, eDevType);
        return MI_ERR_VENC_ILLEGAL_PARAM;
    }
    VENC_CHECK_NULL(16154, pstDevRes->apstDrv[eDevType]);

    if (!pstDevRes->apstDrv[eDevType]->EncodeAddOutBuff)
    {
        return MI_SUCCESS;
    }
    return pstDevRes->apstDrv[eDevType]->EncodeAddOutBuff(pstDevRes->ahHalDev[eDevType], pstAddOutBuf);
}

static inline MS_S32 _MI_VENC_IMPL_MhalVencBarrierOneFrame(MI_VENC_IMPL_ChnRes_t *pstChnRes, void *pCmdQ)
{
    MI_S32 s32Ret = MI_SUCCESS;
    mi_venc_Dev_e eDevType;

    VENC_CHECK_NULL(16175, pstChnRes->pstDevRes);

    eDevType = pstChnRes->eDevType;
    if (eDevType >= E_MI_VENC_DEV_MAX)
    {
        DBG_ERR(16181, "dev%u chn%u type:%u error\n", pstChnRes->pstDevRes->u32DevId, pstChnRes->u32ChnId, eDevType);
        return MI_ERR_VENC_ILLEGAL_PARAM;
    }
    VENC_CHECK_NULL(16185, pstChnRes->pstDevRes->apstDrv[eDevType]);

    if (pstChnRes->pstDevRes->apstDrv[eDevType]->BarrierOneFrame)
    {
        s32Ret = pstChnRes->pstDevRes->apstDrv[eDevType]->BarrierOneFrame(pstChnRes->hInst);
        if (s32Ret)
        {
            DBG_ERR(16194, "err:0x%x\n", s32Ret);
        }
    }

    return s32Ret;
}

static inline MS_S32 _MI_VENC_IMPL_MhalVencEncDone(MI_VENC_IMPL_ChnRes_t *pstChnRes, MHAL_VENC_EncResult_t *pstEncRet)
{
    MI_S32 s32Ret = MI_SUCCESS;
    mi_venc_Dev_e eDevType;
    MI_VENC_IMPL_TaskInfo_t *pstTaskInfo;

    VENC_CHECK_NULL(16209, pstChnRes->pstDevRes);

    eDevType = pstChnRes->eDevType;
    if (eDevType >= E_MI_VENC_DEV_MAX)
    {
        DBG_ERR(16216, "dev%u chn%u type:%u error\n", pstChnRes->pstDevRes->u32DevId, pstChnRes->u32ChnId, eDevType);
        return MI_ERR_VENC_ILLEGAL_PARAM;
    }
    VENC_CHECK_NULL(16220, pstChnRes->pstDevRes->apstDrv[eDevType]);

    if (pstChnRes->pstDevRes->apstDrv[eDevType]->EncodeDone)
    {
        s32Ret = pstChnRes->pstDevRes->apstDrv[eDevType]->EncodeDone(pstChnRes->hInst, pstEncRet);
        if (s32Ret)
        {
            DBG_ERR(16229, "err:0x%x\n", s32Ret);
        }
    }

    pstTaskInfo = CAM_OS_CONTAINER_OF(pstChnRes->list_head_task_info.pNext, MI_VENC_IMPL_TaskInfo_t, list_entry_task_info);
    if (pstTaskInfo->bOutputEs)
    {
        mi_venc_RecSwEnd(&pstChnRes->pstDevRes->stUtil, 1, 0);
        mi_venc_RecSwStart(&pstChnRes->stFps1s, 0);
        mi_venc_RecSwEnd(&pstChnRes->stFps1s, 0, pstEncRet->u32OutputBufUsed);
        mi_venc_RecSwStart(&pstChnRes->stFps10s, 0);
        mi_venc_RecSwEnd(&pstChnRes->stFps10s, 0, pstEncRet->u32OutputBufUsed);
    }

    return s32Ret;
}

MI_S32 MI_VENC_IMPL_CreateChn(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn, MI_VENC_ChnAttr_t *pstAttr)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_VENC_IMPL_DevRes_t *pstDevRes = NULL;
    MI_VENC_IMPL_ChnRes_t *pstChnRes = NULL;
    mi_venc_Dev_e eDevType;
    MI_S32 u32DevChn;
    MI_U32 u32UserFrcNum;
    MI_U32 u32UserFrcDen;

    VENC_CHECK_CHN_PTR(16258, VeDev, VeChn, pstAttr);
    DBG_ENTER(16259, "dev%u chn%u eType:%u eRcMode:%u\n", VeDev, VeChn, pstAttr->stVeAttr.eType, pstAttr->stRcAttr.eRcMode);

    eDevType = _MI_VENC_IMPL_MappingModType(pstAttr->stVeAttr.eType);
    if (eDevType >= E_MI_VENC_DEV_MAX)
    {
        DBG_ERR(16265, "dev%u type:%u error\n", VeDev, eDevType);
        return MI_ERR_VENC_ILLEGAL_PARAM;
    }

    if (_MI_VENC_IMPL_CheckRcMode(pstAttr) != MI_SUCCESS)
    {
        DBG_ERR(16272, "dev%u chn%u CheckRcMode err\n", VeDev, VeChn);
        return MI_ERR_VENC_ILLEGAL_PARAM;
    }

    if (!_MI_VENC_IMPL_IsUserRcReady(pstAttr->stRcAttr.eRcMode))
    {
        DBG_ERR(16272, "dev%u chn%u no user rc callback\n", VeDev, VeChn);
        return MI_ERR_VENC_NOT_SUPPORT;
    }

    s32Ret = _MI_VENC_IMPL_CheckChnAttr(VeDev, VeChn, pstAttr);
    if (s32Ret != MI_SUCCESS)
    {
        return s32Ret;
    }

    if (!g_stModRes.u32InitDev[VeDev] || g_stModRes.bLeftOver[VeDev])
    {
        MI_VENC_InitParam_t stInitParam;

        if (_MI_VENC_IMPL_IsH26xDevice(VeDev))
        {
            stInitParam.u32MaxWidth = g_stMiVencModParam.max_h26x_width;
            stInitParam.u32MaxHeight = g_stMiVencModParam.max_h26x_height;
        }
        else
        {
            stInitParam.u32MaxWidth = g_stMiVencModParam.max_jpe_width;
            stInitParam.u32MaxHeight = g_stMiVencModParam.max_jpe_height;
        }
        DBG_WRN(16297,
                "The user does not call MI_VENC_CreateDev to create the device defore using MI_VENC_CreateChn.\nBy default, (%dx%d) is used to as the maximum encoding width and height of the device%d\n",
                stInitParam.u32MaxWidth, stInitParam.u32MaxHeight, VeDev);
        s32Ret = MI_VENC_IMPL_InitDev(VeDev, &stInitParam);
        if (s32Ret != MI_SUCCESS)
        {
            DBG_ERR(16304, "Init dev%u err:0x%x\n", VeDev, s32Ret);
            return s32Ret;
        }
        g_stModRes.bCreateDevInChannel[VeDev] = TRUE;
    }

    pstDevRes = _MI_VENC_IMPL_GetDevResHandle(VeDev);
    if (!pstDevRes)
    {
        DBG_ERR(16313, "dev%u is not created.\n", VeDev);
        return MI_ERR_VENC_UNEXIST;
    }

    pstChnRes = _MI_VENC_IMPL_AllocChnResHandle(VeDev, VeChn);
    if (!pstChnRes)
    {
        _MI_VENC_IMPL_DeinitDevInChannel(VeDev);
        return MI_ERR_VENC_EXIST;
    }

    s32Ret = _MI_VENC_IMPL_VerifyFps(pstAttr, &u32UserFrcNum, &u32UserFrcDen);
    if (s32Ret != MI_SUCCESS)
    {
        DBG_ERR(16327, "dev%u chn%u VerifyFps fail\n", VeDev, VeChn);
        goto free_chn;
    }

    switch (pstAttr->stVeAttr.eType)
    {
        case E_MI_VENC_MODTYPE_H264E:
        case E_MI_VENC_MODTYPE_H265E:
            _MI_VENC_IMPL_CalcChnMbRate(pstChnRes, pstAttr);
            break;
        case E_MI_VENC_MODTYPE_JPEGE:
            break;
        default:
            DBG_ERR(16341, "Unsupported mod type %d\n", pstAttr->stVeAttr.eType);
            goto free_chn;
    }

    s32Ret = _MI_VENC_IMPL_ValidateResolution(pstAttr, pstChnRes);
    if (s32Ret != MI_SUCCESS)
    {
        DBG_ERR(16348, "dev%d chn%d resolution verificaton err\n", VeDev, VeChn);
        goto free_chn;
    }

    for (u32DevChn = 0; u32DevChn < pstDevRes->u32MaxChnNum; u32DevChn++)
    {
        if (!pstDevRes->pastSlotChnRes[u32DevChn])
        {
            pstDevRes->pastSlotChnRes[u32DevChn] = pstChnRes;
            break;
        }
    }
    if (u32DevChn == pstDevRes->u32MaxChnNum)
    {
        DBG_ERR(16364, "dev:%d already has too much %d channel\n", VeDev, pstDevRes->u32MaxChnNum);
        goto free_chn;
    }

    s32Ret = _MI_VENC_IMPL_MhalVencCreateInstance(pstDevRes, eDevType, &pstChnRes->hInst);
    if (s32Ret != MI_SUCCESS)
    {
        DBG_ERR(16371, "CreateInstance failed for dev%u chn%u\n", VeDev, VeChn);
        goto free_slot;
    }

    memcpy(&pstChnRes->stChnAttr, pstAttr, sizeof(MI_VENC_ChnAttr_t));
    pstChnRes->eInputFormat = E_MI_SYS_PIXEL_FRAME_YUV_SEMIPLANAR_420;
    pstChnRes->eDevType = eDevType;

    if (pstAttr->stVeAttr.eType == E_MI_VENC_MODTYPE_H265E)
    {
        pstChnRes->u32BufSize = pstAttr->stVeAttr.stAttrH265e.u32BufSize;
        pstChnRes->stCtx.bByFrame = pstAttr->stVeAttr.stAttrH265e.bByFrame;
        pstChnRes->stCtx.pu32W = &pstChnRes->stChnAttr.stVeAttr.stAttrH265e.u32PicWidth;
        pstChnRes->stCtx.pu32H = &pstChnRes->stChnAttr.stVeAttr.stAttrH265e.u32PicHeight;
        pstChnRes->stCtx.pu32MaxW = &pstChnRes->stChnAttr.stVeAttr.stAttrH265e.u32MaxPicWidth;
        pstChnRes->stCtx.pu32MaxH = &pstChnRes->stChnAttr.stVeAttr.stAttrH265e.u32MaxPicHeight;
    }
    else if (pstAttr->stVeAttr.eType == E_MI_VENC_MODTYPE_JPEGE)
    {
        pstChnRes->u32BufSize = pstAttr->stVeAttr.stAttrJpeg.u32BufSize;
        pstChnRes->stCtx.bByFrame = pstAttr->stVeAttr.stAttrJpeg.bByFrame;
        pstChnRes->stCtx.pu32W = &pstChnRes->stChnAttr.stVeAttr.stAttrJpeg.u32PicWidth;
        pstChnRes->stCtx.pu32H = &pstChnRes->stChnAttr.stVeAttr.stAttrJpeg.u32PicHeight;
        pstChnRes->stCtx.pu32MaxW = &pstChnRes->stChnAttr.stVeAttr.stAttrJpeg.u32MaxPicWidth;
        pstChnRes->stCtx.pu32MaxH = &pstChnRes->stChnAttr.stVeAttr.stAttrJpeg.u32MaxPicHeight;
    }
    else
    {
        pstChnRes->u32BufSize = pstAttr->stVeAttr.stAttrH264e.u32BufSize;
        pstChnRes->stCtx.bByFrame = pstAttr->stVeAttr.stAttrH264e.bByFrame;
        pstChnRes->stCtx.pu32W = &pstChnRes->stChnAttr.stVeAttr.stAttrH264e.u32PicWidth;
        pstChnRes->stCtx.pu32H = &pstChnRes->stChnAttr.stVeAttr.stAttrH264e.u32PicHeight;
        pstChnRes->stCtx.pu32MaxW = &pstChnRes->stChnAttr.stVeAttr.stAttrH264e.u32MaxPicWidth;
        pstChnRes->stCtx.pu32MaxH = &pstChnRes->stChnAttr.stVeAttr.stAttrH264e.u32MaxPicHeight;
    }

    s32Ret = _MI_VENC_IMPL_ConfigVeAttr(pstChnRes, &pstChnRes->stChnAttr);
    if (s32Ret != MI_SUCCESS)
    {
        DBG_ERR(16421, "dev%u chn%u failed to config attr, err:0x%x\n", VeDev, VeChn, s32Ret);
        goto destroy_inst;
    }

    if (pstChnRes->stChnAttr.stRcAttr.eRcMode == E_MI_VENC_RC_MODE_H264UBR
        || pstChnRes->stChnAttr.stRcAttr.eRcMode == E_MI_VENC_RC_MODE_H265UBR)
    {
        _MI_VENC_IMPL_UpdateUserAttr(&pstChnRes->stChnAttr, &pstChnRes->stUserChnAttr);
        MI_VENC_UBR_SET_ENABLE(pstChnRes->u32UbrFlag);
    }

    if (_MI_VENC_IMPL_IsChipV6() && _MI_VENC_IMPL_IsH26xDevice(pstDevRes->u32DevId))
    {
        s32Ret = _MI_VENC_IMPL_ConfigFrcPort(pstChnRes, u32UserFrcNum, u32UserFrcDen);
        if (s32Ret != MI_SUCCESS)
        {
            DBG_ERR(16438, "dev%u chn%u ConfigFrcPort err\n", VeDev, VeChn);
        }
        pstChnRes->u32LastFrcNum = u32UserFrcNum;
        pstChnRes->u32LastFrcDen = u32UserFrcDen;
    }

    if (!pstChnRes->stCtx.bByFrame
        && (pstChnRes->stChnAttr.stVeAttr.eType == E_MI_VENC_MODTYPE_H264E
            || pstChnRes->stChnAttr.stVeAttr.eType == E_MI_VENC_MODTYPE_H265E))
    {
        _MI_VENC_IMPL_EnableSliceIrq(pstChnRes);
    }

    pstDevRes->u32MbRate += pstChnRes->u32MbRate;
    pstChnRes->u32UpdateAttrCnt = 1;
    pstChnRes->u64SeqNum = 0;
    pstChnRes->u32MaxStrmCnt = 3;
    pstChnRes->bAllocBuffer = TRUE;

    pstChnRes->u32RingBufTotalCount = 0;
    pstChnRes->u32RingBufUnreadCount = 0;
    pstChnRes->hRingPoolHandle = NULL;

    pstChnRes->pu8UserData = NULL;
    pstChnRes->pu8VatData = NULL;

    pstChnRes->bSetConfig = FALSE;
    pstChnRes->bSetRcParam = FALSE;
    CamOsAtomicSet(&pstChnRes->StreamRefCnt, 0);

    memset(&pstChnRes->stFLCtx, 0, sizeof(pstChnRes->stFLCtx));
    mi_venc_InitSw(&pstChnRes->stFps1s, 0, 997000, _MI_VENC_IMPL_ReportChnFps, pstChnRes);
    mi_venc_InitSw(&pstChnRes->stFps10s, 0, 9995000, _MI_VENC_IMPL_ReportChnFps, pstChnRes);

    CAM_OS_INIT_LIST_HEAD(&pstChnRes->list_head_record_buf_full);

    pstChnRes->u8MaxTaskCnt = pstDevRes->astExtraCaps[eDevType].u8MaxCountPerChn < pstDevRes->u8MaxTaskCnt
                                  ? pstDevRes->astExtraCaps[eDevType].u8MaxCountPerChn
                                  : pstDevRes->u8MaxTaskCnt;
    pstChnRes->pstTaskInfoPool = CamOsMemAlloc(sizeof(MI_VENC_IMPL_TaskInfo_t) * pstChnRes->u8MaxTaskCnt);
    if (!pstChnRes->pstTaskInfoPool)
    {
        DBG_ERR(16472, "dev%u chn%u alloc task info pool failed\n", VeDev, VeChn);
        pstDevRes->u32MbRate -= pstChnRes->u32MbRate;
        goto destroy_inst;
    }
    memset(pstChnRes->pstTaskInfoPool, 0, sizeof(MI_VENC_IMPL_TaskInfo_t) * pstChnRes->u8MaxTaskCnt);
    _MI_VENC_IMPL_EncodeTimeInit(pstChnRes);
    _MI_VENC_IMPL_RingPoolAllocMinBufferInit(pstChnRes);
    _MI_VENC_IMPL_RingPoolAllocIFrameMinBufferInit(pstChnRes);
    CAM_OS_INIT_LIST_HEAD(&pstChnRes->list_head_task_info);
    CamOsSpinInit(&pstChnRes->spinlock_of_task_info_list);
    CamOsAtomicSet(&pstChnRes->stAtomTaskCnt, 0);
    if (_MI_VENC_IMPL_IsChipV6())
    {
        CamOsAtomicSet(&pstChnRes->stAtomRingMode, 0);
    }

    _MI_VENC_IMPL_InitStatTimeInfo(pstChnRes);
    _MI_VENC_IMPL_InitFlowStatTimeIntvl(pstChnRes);

    pstChnRes->bCreate = TRUE;

    DBG_EXIT(16497, "dev%u chn%u s32Ret:0x%x\n", VeDev, VeChn, s32Ret);
    return s32Ret;

destroy_inst:
    s32Ret = _MI_VENC_IMPL_MhalVencDestroyInstance(pstChnRes);
    if (s32Ret != MI_SUCCESS)
    {
        DBG_ERR(16504, "Unable to destroy instance err:0x%x\n", s32Ret);
    }
free_slot:
    pstDevRes->pastSlotChnRes[u32DevChn] = NULL;
free_chn:
    _MI_VENC_IMPL_FreeChnResHandle(VeDev, VeChn);
    _MI_VENC_IMPL_DeinitDevInChannel(VeDev);
    DBG_ERR(16514, "[NG] Create Encode dev%u chn%u err:0x%x\n", VeDev, VeChn, s32Ret);
    return MI_ERR_VENC_NOTREADY;
}

MI_S32 MI_VENC_IMPL_DestroyChn(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn, MI_BOOL bBlock)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_VENC_IMPL_ChnRes_t *pstChnRes = NULL;
    MI_VENC_IMPL_ChnRes_t *pstNextChnRes = NULL;
    MI_VENC_IMPL_ChnRes_t *pstPrevChnRes = NULL;
    MI_U32 u32TryCnt = 101;

    DBG_ENTER(16526, "dev%u chn%u\n", VeDev, VeChn);

    do
    {
        s32Ret = _MI_VENC_IMPL_StopRecvPic(VeDev, VeChn, bBlock, TRUE);
        if (s32Ret != MI_ERR_VENC_BUSY)
        {
            break;
        }
        CamOsMsSleep(10);
    } while (--u32TryCnt);

    if (s32Ret != MI_SUCCESS)
    {
        DBG_ERR(16544, "dev%u chn%u stop err:0x%x\n", VeDev, VeChn, s32Ret);
        return s32Ret;
    }

    pstChnRes = _MI_VENC_IMPL_GetChnResHandle(VeDev, VeChn);
    if (pstChnRes)
    {
        int i;

        CamOsRtMutexLock(&pstChnRes->stRtMutexLock);
        if (pstChnRes->pstDevRes)
        {
            pstChnRes->pstDevRes->u32MbRate -= pstChnRes->u32MbRate;
            for (i = 0; i < pstChnRes->pstDevRes->u32MaxChnNum; i++)
            {
                if (pstChnRes->pstDevRes->pastSlotChnRes[i] == pstChnRes)
                {
                    pstChnRes->pstDevRes->pastSlotChnRes[i] = NULL;
                    break;
                }
            }
            if (i == pstChnRes->pstDevRes->u32MaxChnNum)
            {
                DBG_ERR(16569, "Unable to find dev%u chn%u to be destroyed\n", VeDev, VeChn);
            }
        }

        pstNextChnRes = pstChnRes->pstNextChnRes;
        if (pstNextChnRes)
        {
            MHAL_VENC_BindChnInfo_t stBindChnInfo;

            CamOsRtMutexLock(&pstNextChnRes->stRtMutexLock);
            pstChnRes->pstNextChnRes = NULL;
            pstNextChnRes->pstPrevChnRes = NULL;
            MHAL_VENC_INIT_PARAM(MHAL_VENC_BindChnInfo_t, stBindChnInfo, 1);
            stBindChnInfo.bBind = FALSE;
            stBindChnInfo.phNextInst = pstNextChnRes->hInst;
            _MI_VENC_IMPL_MhalVencSetParam(pstChnRes, E_MHAL_VENC_BIND_INSTANCE, (MHAL_VENC_Param_t *)&stBindChnInfo);
            CamOsRtMutexUnlock(&pstNextChnRes->stRtMutexLock);
            DBG_WRN(16589, "dev%u chn%u need unbind dev%u chn%u before destroy, please call api unbind first!\n",
                    pstChnRes->pstDevRes->u32DevId, pstChnRes->u32ChnId, pstNextChnRes->pstDevRes->u32DevId,
                    pstNextChnRes->u32ChnId);
        }

        pstPrevChnRes = pstChnRes->pstPrevChnRes;
        if (pstPrevChnRes)
        {
            MHAL_VENC_BindChnInfo_t stBindChnInfo;

            CamOsRtMutexLock(&pstPrevChnRes->stRtMutexLock);
            pstChnRes->pstPrevChnRes = NULL;
            pstPrevChnRes->pstNextChnRes = NULL;
            MHAL_VENC_INIT_PARAM(MHAL_VENC_BindChnInfo_t, stBindChnInfo, 1);
            stBindChnInfo.bBind = FALSE;
            stBindChnInfo.phNextInst = pstChnRes->hInst;
            _MI_VENC_IMPL_MhalVencSetParam(pstPrevChnRes, E_MHAL_VENC_BIND_INSTANCE, (MHAL_VENC_Param_t *)&stBindChnInfo);
            CamOsRtMutexUnlock(&pstPrevChnRes->stRtMutexLock);
            DBG_WRN(16609, "dev%u chn%u need unbind dev%u chn%u before destroy, please call api unbind first!\n",
                    pstChnRes->pstDevRes->u32DevId, pstChnRes->u32ChnId, pstPrevChnRes->pstDevRes->u32DevId,
                    pstPrevChnRes->u32ChnId);
        }

        if (pstChnRes->u32UbrFlag & 2)
        {
            g_stVencUrCb.rc_deinit(VeDev, VeChn);
        }

        s32Ret = _MI_VENC_IMPL_MhalVencDestroyInstance(pstChnRes);
        if (s32Ret != MI_SUCCESS)
        {
            DBG_ERR(16621, "Unable to destroy dev%u chn%u instance err:0x%x\n", VeDev, VeChn, s32Ret);
            goto exit;
        }

        if (pstChnRes->pu8UserData)
        {
            CamOsMemRelease(pstChnRes->pu8UserData);
        }
        pstChnRes->u32UserDataLen = 0;
        pstChnRes->bSetVui = FALSE;

        if (pstChnRes->pu8VatData)
        {
            CamOsMemRelease(pstChnRes->pu8VatData);
        }

        _MI_VENC_IMPL_FreeCustMap(pstChnRes);
        _MI_VENC_IMPL_EncodeTimeDeinit(pstChnRes);
        _MI_VENC_IMPL_RingPoolAllocMinBufferDeinit(pstChnRes);
        _MI_VENC_IMPL_RingPoolAllocIFrameMinBufferDeinit(pstChnRes);
        CamOsMemRelease(pstChnRes->pstTaskInfoPool);
        _MI_VENC_IMPL_FreeChnMemory(pstChnRes);
        _MI_VENC_IMPL_FreeRingPool(pstChnRes);
        CamOsSpinDeinit(&pstChnRes->spinlock_of_task_info_list);
        _MI_VENC_IMPL_ResetChnRes(pstChnRes);
        CamOsRtMutexUnlock(&pstChnRes->stRtMutexLock);

        _MI_VENC_IMPL_DeinitDevInChannel(VeDev);
        DBG_EXIT(16650, "dev%u chn%u s32Ret:0x%x\n", VeDev, VeChn, s32Ret);
        return MI_SUCCESS;
    }

    DBG_ERR(16654, "Unable to stop dev%u chn%u err:0x%x\n", VeDev, VeChn, s32Ret);
    return MI_ERR_VENC_CHN_NOT_STOPPED;

exit:
    DBG_ERR(16658, "Unable to stop dev%u chn%u err:0x%x\n", VeDev, VeChn, s32Ret);
    CamOsRtMutexUnlock(&pstChnRes->stRtMutexLock);
    return MI_ERR_VENC_CHN_NOT_STOPPED;
}

MI_S32 MI_VENC_IMPL_ResetChn(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_VENC_IMPL_ChnRes_t *pstChnRes = NULL;

    DBG_ENTER(16668, "dev%u chn%u\n", VeDev, VeChn);
    VENC_CHECK_DEV(16670, VeDev);
    VENC_CHECK_CHN_ID(16671, VeChn);

    pstChnRes = _MI_VENC_IMPL_GetChnResHandle(VeDev, VeChn);
    if (!pstChnRes || !pstChnRes->bCreate)
    {
        DBG_WRN(16676, "dev%u chn%u is not created.\n", VeDev, VeChn);
        return MI_ERR_VENC_UNEXIST;
    }

    CamOsRtMutexLock(&pstChnRes->stRtMutexLock);
    if (pstChnRes->bStart)
    {
        DBG_ERR(16684, "dev%u chn%u is started, please stop firstly\n", VeDev, VeChn);
        s32Ret = MI_ERR_VENC_UNDEFINED;
        goto exit;
    }

    _MI_VENC_IMPL_ReleaseRingPoolRecords(pstChnRes);

    if (pstChnRes->htmpRingPoolHandle)
    {
        MI_SYS_RingPool_Record_t stRingPoolRecord;

        while (mi_sys_RingPool_GetHeadRecordTimeout(pstChnRes->htmpRingPoolHandle, pstChnRes->u32ChnId, &stRingPoolRecord, TRUE, 0)
               == MI_SUCCESS)
        {
            mi_sys_RingPool_ReleaseHeadRecord(pstChnRes->htmpRingPoolHandle, pstChnRes->u32ChnId, FALSE);
        }
        MI_VENC_BUG_ON(16703, mi_sys_RingPool_Destroy(pstChnRes->pstDevRes->hMiDev, pstChnRes->u32ChnId, pstChnRes->htmpRingPoolHandle)
                                  != MI_SUCCESS);
        pstChnRes->htmpRingPoolHandle = NULL;
        pstChnRes->bNextFreehtmpRingPoolHandle = FALSE;
    }

exit:
    CamOsRtMutexUnlock(&pstChnRes->stRtMutexLock);
    DBG_EXIT(16711, "dev%u chn%u s32Ret:0x%x\n", VeDev, VeChn, s32Ret);
    return s32Ret;
}

MI_S32 MI_VENC_IMPL_StartRecvPic(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn)
{
    MI_S32 s32Ret;
    MI_VENC_RecvPicParam_t stRecvPicParam;

    DBG_ENTER(16720, "dev%u chn%u\n", VeDev, VeChn);

    stRecvPicParam.s32RecvPicNum = 0;
    s32Ret = MI_VENC_IMPL_StartRecvPicEx(VeDev, VeChn, &stRecvPicParam);

    DBG_EXIT(16725, "dev%u chn%u s32Ret:0x%x\n", VeDev, VeChn, s32Ret);
    return s32Ret;
}

static MI_S32 _MI_VENC_IMPL_EnablePorts(MI_VENC_IMPL_ChnRes_t *pstChnRes, MI_VENC_DEV VeDev, MI_VENC_CHN VeChn)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_BOOL bPort0Off = FALSE;

    if (pstChnRes->pstDevRes && pstChnRes->pstDevRes->hMiDev)
    {
        s32Ret = mi_sys_EnableInputPort(pstChnRes->pstDevRes->hMiDev, VeChn, 0, 0);
        if (s32Ret != MI_SUCCESS)
        {
            DBG_WRN(17027, "dev%u chn%u unable enable input port err:0x%x\n", VeDev, VeChn, s32Ret);
            goto port_done;
        }

        if (_MI_VENC_IMPL_IsChipV6() && _MI_VENC_IMPL_IsH26xDevice(VeDev))
        {
            s32Ret = mi_sys_EnableOutputPort(pstChnRes->pstDevRes->hMiDev, VeChn, 0, 0);
            if (s32Ret != MI_SUCCESS)
            {
                DBG_WRN(17037, "dev%u chn%u unable enable output port err:0x%x", VeDev, VeChn, s32Ret);
                bPort0Off = TRUE;
            }

            s32Ret = mi_sys_EnableOutputPort(pstChnRes->pstDevRes->hMiDev, VeChn, 0, 1);
            if (s32Ret != MI_SUCCESS)
            {
                DBG_WRN(17044, "dev%u chn%u unable enable output port err:0x%x", VeDev, VeChn, s32Ret);
                goto port_done;
            }
        }

        s32Ret = mi_sys_EnableChannel(pstChnRes->pstDevRes->hMiDev, VeChn);
        if (s32Ret != MI_SUCCESS)
        {
            DBG_WRN(17054, "dev%u chn%u unable enable output err:0x%x", VeDev, VeChn, s32Ret);
        }

    port_done:
        if (s32Ret != MI_SUCCESS)
        {
            DBG_WRN(17060, "Unable to enable ports for dev%u chn%u err:0x%x\n", VeDev, VeChn, s32Ret);
        }
    }
    pstChnRes->bPortsOff = bPort0Off || s32Ret != MI_SUCCESS;

    return s32Ret;
}

MI_S32 MI_VENC_IMPL_StartRecvPicEx(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn, MI_VENC_RecvPicParam_t *pstRecvParam)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_VENC_IMPL_ChnRes_t *pstChnRes = NULL;
    MHAL_VENC_FlushCacheCfg_t stFlushCacheCfgT;
    MI_BOOL bAllocTruely = FALSE;

    DBG_ENTER(16736, "dev%u chn%u\n", VeDev, VeChn);
    VENC_CHECK_CHN_PTR(16738, VeDev, VeChn, pstRecvParam);

    if (pstRecvParam->s32RecvPicNum < 0)
    {
        DBG_ERR(16742, "dev%u chn%u s32RecvPicNum %d is illegal.\n", VeDev, VeChn, pstRecvParam->s32RecvPicNum);
        return MI_ERR_VENC_ILLEGAL_PARAM;
    }

    pstChnRes = _MI_VENC_IMPL_GetChnResHandle(VeDev, VeChn);
    if (!pstChnRes || !pstChnRes->bCreate)
    {
        DBG_WRN(16749, "dev%u chn%u is not created.\n", VeDev, VeChn);
        return MI_ERR_VENC_UNEXIST;
    }

    MI_VENC_FLOW_STAT_END(pstChnRes, E_MI_VENC_FLOW_ID_STOP_TO_START);
    MI_VENC_FLOW_STAT_AUTO(pstChnRes, E_MI_VENC_FLOW_ID_START_TO_START);
    MI_VENC_FLOW_STAT_START(pstChnRes, E_MI_VENC_FLOW_ID_START);

    if (pstChnRes->pstDevRes)
        CamOsRtMutexLock(&pstChnRes->pstDevRes->stRtMutexLock);
    CamOsRtMutexLock(&pstChnRes->stRtMutexLock);
    pstChnRes->bStopping = FALSE;

    if (TRUE == pstChnRes->bStart)
    {
        if (pstChnRes->u32ReceiveFrameCnt)
        {
            DBG_WRN(16766, "dev%u chn%u still need receive %d frame.\n", VeDev, VeChn, pstChnRes->u32ReceiveFrameCnt);
        }
        else if (pstRecvParam->s32RecvPicNum)
        {
            pstChnRes->u32ReceiveFrameCnt = pstRecvParam->s32RecvPicNum;
            pstChnRes->bUseReceiveFrameCnt = TRUE;
        }
        else
        {
            pstChnRes->bUseReceiveFrameCnt = FALSE;
            DBG_WRN(16776, "dev%u chn%u is already started.\n", VeDev, VeChn);
        }
        if (pstChnRes->bPortsOff)
        {
            s32Ret = _MI_VENC_IMPL_EnablePorts(pstChnRes, VeDev, VeChn);
            if (s32Ret == MI_SUCCESS && pstChnRes->bPortsOff)
            {
                s32Ret = MI_ERR_VENC_NOTREADY;
            }
        }
        goto exit;
    }

    if (pstChnRes->pstDevRes && _MI_VENC_IMPL_IsMiTimeout(pstChnRes->pstDevRes))
    {
        CamOsRtMutexUnlock(&pstChnRes->stRtMutexLock);
        if (pstChnRes->pstDevRes)
            CamOsRtMutexUnlock(&pstChnRes->pstDevRes->stRtMutexLock);
        CamOsConditionTimedWait(&pstChnRes->pstDevRes->MiTimeoutWaitqueue, !pstChnRes->pstDevRes->bWaitBigReset, 10000);
        if (pstChnRes->pstDevRes)
            CamOsRtMutexLock(&pstChnRes->pstDevRes->stRtMutexLock);
        CamOsRtMutexLock(&pstChnRes->stRtMutexLock);
        if (_MI_VENC_IMPL_IsMiTimeout(pstChnRes->pstDevRes))
        {
            DBG_ERR(16795, "dev%u chn%u wait event timeout\n", VeDev, VeChn);
        }
    }

    if (TRUE == pstChnRes->bAllocBuffer)
    {
        s32Ret = _MI_VENC_IMPL_SetMhalMaxResolution(pstChnRes, &pstChnRes->stChnAttr);
        if (s32Ret != MI_SUCCESS)
        {
            DBG_ERR(16805, "dev%u chn%u SetMhalMaxResolution err:0x%x\n", VeDev, VeChn, s32Ret);
            goto exit;
        }

        _MI_VENC_IMPL_SetRefMemRingMode(pstChnRes, g_stMiVencModParam.use_ring_ref);

        s32Ret = _MI_VENC_IMPL_AllocBuf(pstChnRes);
        if (s32Ret != MI_SUCCESS)
        {
            DBG_ERR(16814, "dev%u chn%u AllocBuf err:0x%x\n", VeDev, VeChn, s32Ret);
            goto exit;
        }

        s32Ret = _MI_VENC_IMPL_CreateRingPool(pstChnRes);
        if (s32Ret != MI_SUCCESS)
        {
            DBG_ERR(16821, "dev%u chn%u CreateRingPool err:0x%x\n", VeDev, VeChn, s32Ret);
            goto free_mem;
        }

        s32Ret = _MI_VENC_IMPL_ConfigInstance(pstChnRes, &pstChnRes->stChnAttr);
        if (s32Ret != MI_SUCCESS)
        {
            DBG_ERR(16828, "dev%u chn%u ConfigInstance err:0x%x\n", VeDev, VeChn, s32Ret);
            goto free_ringpool;
        }

        if (pstChnRes->stChnAttr.stRcAttr.eRcMode == E_MI_VENC_RC_MODE_H264UBR
            || pstChnRes->stChnAttr.stRcAttr.eRcMode == E_MI_VENC_RC_MODE_H265UBR)
        {
            _MI_VENC_IMPL_ExecUserRcFunc(VeDev, VeChn, pstChnRes);
        }

        if (g_stMiVencModParam.h264_height_16x && pstChnRes->stChnAttr.stVeAttr.eType == E_MI_VENC_MODTYPE_H264E)
        {
            MHAL_VENC_ParamCustomer_t stParamCustom;

            MHAL_VENC_INIT_PARAM(MHAL_VENC_ParamCustomer_t, stParamCustom, 1);
            stParamCustom.eCustomerCmd = E_MHAL_VENC_CUSTOMER_HEADER_FORCE_16;
            stParamCustom.bHeaderForce16Align = TRUE;
            _MI_VENC_IMPL_MhalVencSetParam(pstChnRes, E_MHAL_VENC_CUSTOMER_CMD, (MHAL_VENC_Param_t *)&stParamCustom);
        }

        pstChnRes->bAllocBuffer = FALSE;
        bAllocTruely = TRUE;
    }

    MHAL_VENC_INIT_PARAM(MHAL_VENC_FlushCacheCfg_t, stFlushCacheCfgT, 1);
    stFlushCacheCfgT.pFlushCacheCb = (void *)mi_sys_VFlushInvCache;
    s32Ret = _MI_VENC_IMPL_MhalVencSetParam(pstChnRes, E_MHAL_VENC_FLUSH_FUNC, (MHAL_VENC_Param_t *)&stFlushCacheCfgT);
    if (s32Ret != MI_SUCCESS)
    {
        DBG_ERR(16855, "dev%u chn%u FLUSH_FUNC err:0x%x\n", VeDev, VeChn, s32Ret);
        goto fail;
    }

    if (_MI_VENC_IMPL_IsAfterChipV3()
        && ((pstChnRes->bBind && pstChnRes->eBindType == E_MI_SYS_BIND_TYPE_HW_RING
             && pstChnRes->stInputSourceConfig.eInputSrcBufferMode != E_MI_VENC_INPUT_MODE_NORMAL_FRMBASE)
            || _MI_VENC_IMPL_IsInputRingBufMode(pstChnRes->stInputSourceConfig.eInputSrcBufferMode)
            || _MI_VENC_IMPL_IsInputHwAutoSyncMode(pstChnRes->stInputSourceConfig.eInputSrcBufferMode)
            || _MI_VENC_IMPL_IsInputUnifiedBufMode(pstChnRes->stInputSourceConfig.eInputSrcBufferMode)))
    {
        MHAL_VENC_InPutMode_t inputMode;
        MI_U32 u32PicHDivideRingH;

        if (!_MI_VENC_IMPL_IsInputRingBufMode(pstChnRes->stInputSourceConfig.eInputSrcBufferMode)
            && !_MI_VENC_IMPL_IsInputHwAutoSyncMode(pstChnRes->stInputSourceConfig.eInputSrcBufferMode)
            && !_MI_VENC_IMPL_IsInputUnifiedBufMode(pstChnRes->stInputSourceConfig.eInputSrcBufferMode))
        {
            DBG_ERR(16889, "Please call MI_VENC_SetInputSourceConfig to set input source for dev%u chn%u\n", VeDev, VeChn);
            s32Ret = MI_ERR_VENC_NOTREADY;
            goto fail;
        }

        if (pstChnRes->bBind && pstChnRes->eBindType == E_MI_SYS_BIND_TYPE_HW_RING
            && _MI_VENC_IMPL_IsInputRingBufMode(pstChnRes->stInputSourceConfig.eInputSrcBufferMode))
        {
            if (!pstChnRes->u32RingLineCnt)
            {
                DBG_ERR(16908, "dev%u chn%u ring height is zero\n", VeDev, VeChn);
                s32Ret = MI_ERR_VENC_NOTREADY;
                goto fail;
            }

            u32PicHDivideRingH = *pstChnRes->stCtx.pu32H / pstChnRes->u32RingLineCnt;
            if (!_MI_VENC_IMPL_CoherenceCheckRingMode(u32PicHDivideRingH, pstChnRes->stInputSourceConfig.eInputSrcBufferMode))
            {
                s32Ret = MI_ERR_VENC_NOTREADY;
                goto fail;
            }
        }

        MHAL_VENC_INIT_PARAM(MHAL_VENC_InPutMode_t, inputMode, 1);
        inputMode.eInputMode = E_MHAL_VENC_INPUT_RING;
        inputMode.eBufMode = _MI_VENC_IMPL_MapInputRingModeMi2Mhal(pstChnRes->stInputSourceConfig.eInputSrcBufferMode);
        _MI_VENC_IMPL_MhalVencSetParam(pstChnRes, E_MHAL_VENC_INPUT_MODE, (MHAL_VENC_Param_t *)&inputMode);

        if (_MI_VENC_IMPL_IsChipV6())
        {
            pstChnRes->eInputCompressMode = g_stMiVencModParam.compress_mode;
            _MI_VENC_IMPL_SetInputCompressMode(pstChnRes);
        }
    }

    s32Ret = _MI_VENC_IMPL_MhalVencSetParam(pstChnRes, E_MHAL_VENC_IDX_STREAM_ON, (MHAL_VENC_Param_t *)&pstChnRes->stVencInternalBuf);
    if (s32Ret != MI_SUCCESS)
    {
        DBG_ERR(16959, "dev%u chn%u STREAM_ON err:0x%x\n", VeDev, VeChn, s32Ret);
        goto fail;
    }

    pstChnRes->bStreamOn = TRUE;
    pstChnRes->u32SmoothCountGop = 0;

    if (!pstChnRes->bSetRoi)
    {
        pstChnRes->bSetRoi = TRUE;
    }
    _MI_VENC_IMPL_SetIntraFresh(pstChnRes);
    _MI_VENC_IMPL_SetSliceSplit(pstChnRes);

    if (!pstChnRes->bSetConfig)
    {
        s32Ret = _MI_VENC_IMPL_SetSadConfig(pstChnRes);
        if (s32Ret != MI_SUCCESS)
        {
            goto fail;
        }
    }

    if (!_MI_VENC_IMPL_IsAfterChipV3())
    {
        s32Ret = _MI_VENC_IMPL_ConfigureEarlyTerminate(pstChnRes, TRUE);
        if (s32Ret != MI_SUCCESS)
        {
            goto fail;
        }
    }

    s32Ret = _MI_VENC_IMPL_EnablePorts(pstChnRes, VeDev, VeChn);

    if (!pstChnRes->bBind && pstChnRes->stInputSourceConfig.eInputSrcBufferMode == E_MI_VENC_INPUT_MODE_NORMAL_FRMBASE)
    {
        pstChnRes->bBind = TRUE;
        pstChnRes->eBindType = E_MI_SYS_BIND_TYPE_FRAME_BASE;
        _MI_VENC_IMPL_SetInputPortBufExtConf(pstChnRes);
    }

    pstChnRes->bStart = TRUE;
    pstChnRes->bUseReceiveFrameCnt = pstRecvParam->s32RecvPicNum ? TRUE : FALSE;
    pstChnRes->u32ReceiveFrameCnt = pstRecvParam->s32RecvPicNum;
    goto exit;

fail:
    if (pstChnRes->bStreamOn)
    {
        MHAL_VENC_ParamInt_t stDummy;

        MHAL_VENC_INIT_PARAM(MHAL_VENC_ParamInt_t, stDummy, 1);
        _MI_VENC_IMPL_MhalVencSetParam(pstChnRes, E_MHAL_VENC_IDX_STREAM_OFF, (MHAL_VENC_Param_t *)&stDummy);
        pstChnRes->bStreamOn = FALSE;
    }
    if (!bAllocTruely)
    {
        goto exit;
    }
    pstChnRes->bAllocBuffer = TRUE;
free_ringpool:
    _MI_VENC_IMPL_FreeRingPool(pstChnRes);
free_mem:
    _MI_VENC_IMPL_FreeChnMemory(pstChnRes);
exit:
    CamOsRtMutexUnlock(&pstChnRes->stRtMutexLock);
    if (pstChnRes->pstDevRes)
        CamOsRtMutexUnlock(&pstChnRes->pstDevRes->stRtMutexLock);

    MI_VENC_FLOW_STAT_END(pstChnRes, E_MI_VENC_FLOW_ID_START);
    MI_VENC_FLOW_STAT_START(pstChnRes, E_MI_VENC_FLOW_ID_START_TO_FIRST_FRAME_IN);
    MI_VENC_FLOW_STAT_START(pstChnRes, E_MI_VENC_FLOW_ID_START_TO_FIRST_FRAME_OUT);
    MI_VENC_FLOW_STAT_START(pstChnRes, E_MI_VENC_FLOW_ID_START_TO_FIRST_FRAME_QUERY);
    MI_VENC_FLOW_STAT_START(pstChnRes, E_MI_VENC_FLOW_ID_START_TO_FIRST_FRAME_GET_STREAM);
    MI_VENC_FLOW_STAT_START(pstChnRes, E_MI_VENC_FLOW_ID_START_TO_FIRST_FRAME_RELEASE_STREAM);
    MI_VENC_FLOW_STAT_START(pstChnRes, E_MI_VENC_FLOW_ID_START_TO_STOP);
    DBG_EXIT(17100, "dev%u chn%u s32Ret:0x%x\n", VeDev, VeChn, s32Ret);
    return s32Ret;
}

static MI_S32 _MI_VENC_IMPL_StopRecvPic(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn, MI_BOOL bBlock, MI_BOOL bIgnoreHeld)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_VENC_IMPL_ChnRes_t *pstChnRes = NULL;
    MHAL_VENC_ParamInt_t stDummy;
    MI_U32 u32CheckTime = 0;
    MI_S32 refCnt;

    DBG_ENTER(17112, "dev%u chn%u\n", VeDev, VeChn);
    VENC_CHECK_DEV(17114, VeDev);
    VENC_CHECK_CHN_ID(17115, VeChn);

    pstChnRes = _MI_VENC_IMPL_GetChnResHandle(VeDev, VeChn);
    if (!pstChnRes || !pstChnRes->bCreate)
    {
        DBG_WRN(17120, "dev%u chn%u is not created.\n", VeDev, VeChn);
        return MI_ERR_VENC_UNEXIST;
    }

    if (!pstChnRes->bStart)
    {
        return MI_SUCCESS;
    }

    MI_VENC_FLOW_STAT_END(pstChnRes, E_MI_VENC_FLOW_ID_START_TO_STOP);
    MI_VENC_FLOW_STAT_AUTO(pstChnRes, E_MI_VENC_FLOW_ID_STOP_TO_STOP);
    MI_VENC_FLOW_STAT_START(pstChnRes, E_MI_VENC_FLOW_ID_STOP);
    pstChnRes->bStopping = TRUE;
    pstChnRes->bPortsOff = TRUE;

    if (pstChnRes->pstDevRes && pstChnRes->pstDevRes->hMiDev)
    {
        s32Ret = mi_sys_DisableChannel(pstChnRes->pstDevRes->hMiDev, VeChn);
        if (s32Ret != MI_SUCCESS)
        {
            DBG_WRN(17141, "Unable disable dev%u chn%u err:0x%x\n", VeDev, VeChn, s32Ret);
        }

        s32Ret = mi_sys_DisableInputPort(pstChnRes->pstDevRes->hMiDev, VeChn, 0, 0);
        if (s32Ret != MI_SUCCESS)
        {
            DBG_WRN(17147, "Unable disable dev%u chn%u input port err:0x%x\n", VeDev, VeChn, s32Ret);
        }

        if (_MI_VENC_IMPL_IsChipV6() && _MI_VENC_IMPL_IsH26xDevice(VeDev))
        {
            s32Ret = mi_sys_DisableOutputPort(pstChnRes->pstDevRes->hMiDev, VeChn, 0, 0);
            if (s32Ret != MI_SUCCESS)
            {
                DBG_WRN(17155, "Unable disable dev%u chn%u output port err:0x%x\n", VeDev, VeChn, s32Ret);
            }

            s32Ret = mi_sys_DisableOutputPort(pstChnRes->pstDevRes->hMiDev, VeChn, 0, 1);
            if (s32Ret != MI_SUCCESS)
            {
                DBG_WRN(17162, "Unable disable dev%u chn%u output port err:0x%x\n", VeDev, VeChn, s32Ret);
            }
        }

    CHECK_AGAIN:
        do
        {
            mi_sys_ChnBufInfo_t stChnBufInfo;

            s32Ret = mi_sys_GetChnBufInfo(pstChnRes->pstDevRes->hMiDev, VeChn, 0, &stChnBufInfo);
            if (s32Ret != MI_SUCCESS)
            {
                DBG_ERR(17175, "dev%u chn%u get ChnBufInfo err:0x%x\n", VeDev, VeChn, s32Ret);
                return MI_ERR_VENC_NOTREADY;
            }

            refCnt = CamOsAtomicRead(&pstChnRes->StreamRefCnt);
            if ((bIgnoreHeld || refCnt <= 0)
                && !(stChnBufInfo.au16InputPortBindConnectBufPendingCnt[0] + stChnBufInfo.au16InputPortUserBufPendingCnt[0]
                      + stChnBufInfo.au16InputPortBufHoldByDrv[0])
                && !CamOsAtomicRead(&pstChnRes->stAtomTaskCnt))
            {
                break;
            }

            if (!bBlock)
            {
                return MI_ERR_VENC_BUSY;
            }

            u32CheckTime += 100;
            CamOsMsSleep(100);
        } while (u32CheckTime < 1000);
    }

    if (pstChnRes->pstDevRes)
        CamOsRtMutexLock(&pstChnRes->pstDevRes->stRtMutexLock);
    CamOsRtMutexLock(&pstChnRes->stRtMutexLock);

    if (CamOsAtomicRead(&pstChnRes->stAtomTaskCnt))
    {
        CamOsRtMutexUnlock(&pstChnRes->stRtMutexLock);
        if (pstChnRes->pstDevRes)
            CamOsRtMutexUnlock(&pstChnRes->pstDevRes->stRtMutexLock);
        if (u32CheckTime >= 10000)
        {
            DBG_ERR(17205, "dev%u chn%u task is not finished\n", VeDev, VeChn);
            return MI_ERR_VENC_NOTREADY;
        }
        goto CHECK_AGAIN;
    }

    if (pstChnRes->pstDevRes && _MI_VENC_IMPL_IsMiTimeout(pstChnRes->pstDevRes))
    {
        CamOsRtMutexUnlock(&pstChnRes->stRtMutexLock);
        if (pstChnRes->pstDevRes)
            CamOsRtMutexUnlock(&pstChnRes->pstDevRes->stRtMutexLock);
        CamOsConditionTimedWait(&pstChnRes->pstDevRes->MiTimeoutWaitqueue, !pstChnRes->pstDevRes->bWaitBigReset, 10000);
        if (pstChnRes->pstDevRes)
            CamOsRtMutexLock(&pstChnRes->pstDevRes->stRtMutexLock);
        CamOsRtMutexLock(&pstChnRes->stRtMutexLock);
        if (_MI_VENC_IMPL_IsMiTimeout(pstChnRes->pstDevRes))
        {
            DBG_ERR(17245, "dev%u chn%u wait event timeout\n", VeDev, VeChn);
        }
    }

    MHAL_VENC_INIT_PARAM(MHAL_VENC_ParamInt_t, stDummy, 1);
    s32Ret = _MI_VENC_IMPL_MhalVencSetParam(pstChnRes, E_MHAL_VENC_IDX_STREAM_OFF, (MHAL_VENC_Param_t *)&stDummy);
    if (s32Ret != MI_SUCCESS)
    {
        DBG_ERR(17254, "dev%u chn%u STREAM_OFF err:0x%x\n", VeDev, VeChn, s32Ret);
        goto exit;
    }

    pstChnRes->bStreamOn = FALSE;
    if ((pstChnRes->pstPrevChnRes || pstChnRes->pstNextChnRes) && pstChnRes->pstDevRes)
    {
        pstChnRes->pstDevRes->eSubStreamIdx = E_MI_VENC_SUB_STREAM_IDLE;
    }
    pstChnRes->pstDevRes->u32RingChnBitmap &= ~(1 << VeChn);
    pstChnRes->bStart = FALSE;
    pstChnRes->bUseReceiveFrameCnt = FALSE;
    pstChnRes->u32ReceiveFrameCnt = 0;

exit:
    CamOsRtMutexUnlock(&pstChnRes->stRtMutexLock);
    if (pstChnRes->pstDevRes)
        CamOsRtMutexUnlock(&pstChnRes->pstDevRes->stRtMutexLock);

    MI_VENC_FLOW_STAT_END(pstChnRes, E_MI_VENC_FLOW_ID_STOP);
    MI_VENC_FLOW_STAT_START(pstChnRes, E_MI_VENC_FLOW_ID_STOP_TO_START);
    DBG_EXIT(17281, "dev%u chn%u s32Ret:0x%x\n", VeDev, VeChn, s32Ret);
    return s32Ret;
}

MI_S32 MI_VENC_IMPL_StopRecvPic(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn, MI_BOOL bBlock)
{
    return _MI_VENC_IMPL_StopRecvPic(VeDev, VeChn, bBlock, FALSE);
}

MI_S32 MI_VENC_IMPL_Query(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn, MI_VENC_ChnStat_t *pstStat)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_VENC_IMPL_ChnRes_t *pstChnRes = NULL;
    mi_sys_ChnBufInfo_t stChnBufInfo;

    DBG_ENTER(17292, "dev%u chn%u\n", VeDev, VeChn);
    VENC_CHECK_CHN_PTR(17294, VeDev, VeChn, pstStat);

    pstChnRes = _MI_VENC_IMPL_GetChnResHandle(VeDev, VeChn);
    if (!pstChnRes || !pstChnRes->bCreate)
    {
        DBG_WRN(17299, "dev%u chn%u is not created.\n", VeDev, VeChn);
        return MI_ERR_VENC_UNEXIST;
    }

    MI_VENC_FLOW_STAT_END(pstChnRes, E_MI_VENC_FLOW_ID_START_TO_FIRST_FRAME_QUERY);
    MI_VENC_FLOW_STAT_AUTO(pstChnRes, E_MI_VENC_FLOW_ID_QUERY_TO_QUERY);
    MI_VENC_FLOW_STAT_START(pstChnRes, E_MI_VENC_FLOW_ID_QUERY);

    CamOsRtMutexLock(&pstChnRes->stRtMutexLock);

    if (!pstChnRes->hRingPoolHandle)
    {
        DBG_ERR(17313, "dev%u chn%u ring pool handle is NULL\n", VeDev, VeChn);
        s32Ret = MI_ERR_VENC_NOTREADY;
        goto exit;
    }

    s32Ret = mi_sys_GetChnBufInfo(pstChnRes->pstDevRes->hMiDev, VeChn, 0, &stChnBufInfo);
    if (s32Ret != MI_SUCCESS)
    {
        DBG_ERR(17321, "dev%u chn%u unable to get ChnBufInfo\n", VeDev, VeChn);
        s32Ret = MI_ERR_VENC_NOTREADY;
        goto exit;
    }

    if (pstChnRes->hRingPoolHandle)
    {
        mi_sys_Ringpool_GetRecordUnreadNum(pstChnRes->hRingPoolHandle, pstChnRes->u32ChnId, FALSE,
                                           &pstChnRes->u32RingBufUnreadCount);
    }
    if (pstChnRes->htmpRingPoolHandle && !pstChnRes->u32RingBufUnreadCount)
    {
        mi_sys_Ringpool_GetRecordUnreadNum(pstChnRes->htmpRingPoolHandle, pstChnRes->u32ChnId, FALSE,
                                           &pstChnRes->u32RingBufUnreadCount);
    }

    pstStat->u32LeftStreamFrames = pstChnRes->u32RingBufUnreadCount;
    pstStat->u32LeftPics =
        stChnBufInfo.au16InputPortBindConnectBufPendingCnt[0] + stChnBufInfo.au16InputPortUserBufPendingCnt[0];

    if (pstChnRes->hRingPoolHandle)
    {
        mi_sys_Ringpool_GetHeadRecordTotalNum(pstChnRes->hRingPoolHandle, pstChnRes->u32ChnId, FALSE, &pstStat->u32CurPacks);
    }
    if (pstChnRes->htmpRingPoolHandle && !pstStat->u32CurPacks)
    {
        mi_sys_Ringpool_GetHeadRecordTotalNum(pstChnRes->htmpRingPoolHandle, pstChnRes->u32ChnId, FALSE,
                                              &pstStat->u32CurPacks);
    }

    if (pstChnRes->stDbgFsChnInfo.s32DbgLevelGetStream > 1)
    {
        CamOsPrintf("[%s %d]dev%u chn%u u32CurPacks%u\n", "", 17354, VeDev, VeChn, pstStat->u32CurPacks);
    }

    pstStat->u32LeftRecvPics = 0;
    pstStat->u32LeftEncPics = 0;
    pstStat->u32LeftStreamBytes = pstChnRes->u32LeftStreamBytes;
    pstStat->u32LeftStreamMillisec = pstStat->u32LeftStreamFrames * pstChnRes->stCtx.u32SrcFrmRateDen * 1000
                                     / pstChnRes->stCtx.u32SrcFrmRateNum;
    pstStat->u32FrmRateNum = pstChnRes->stStat1s.u16Fps * 65537 + pstChnRes->stStat1s.u16FpsFrac * 65537 / 100;
    pstStat->u32FrmRateDen = 65537;
    pstStat->u32BitRate = pstChnRes->stStat1s.u32Kbps;

    pstChnRes->u32QueryCnt++;

exit:
    CamOsRtMutexUnlock(&pstChnRes->stRtMutexLock);
    MI_VENC_FLOW_STAT_END(pstChnRes, E_MI_VENC_FLOW_ID_QUERY);
    DBG_EXIT(17374,
             "dev%u chn%u u32LeftPics:%u u32LeftStreamBytes:%u u32LeftStreamFrames:%u u32LeftStreamMillisec:%u u32CurPacks:%u u32LeftRecvPics:%u u32LeftEncPics:%u u32FrmRateNum:%u u32FrmRateDen:%u u32BitRate:%u s32Ret:0x%x\n",
             VeDev, VeChn, pstStat->u32LeftPics, pstStat->u32LeftStreamBytes, pstStat->u32LeftStreamFrames,
             pstStat->u32LeftStreamMillisec, pstStat->u32CurPacks, pstStat->u32LeftRecvPics, pstStat->u32LeftEncPics,
             pstStat->u32FrmRateNum, pstStat->u32FrmRateDen, pstStat->u32BitRate, s32Ret);
    return s32Ret;
}

MI_S32 MI_VENC_IMPL_SetChnAttr(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn, MI_VENC_ChnAttr_t *pstAttr)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_VENC_IMPL_ChnRes_t *pstChnRes = NULL;
    MI_VENC_Attr_t stTmpAttr;
    MI_VENC_RcAttr_t stRcAttr;
    MI_U32 u32OriWidth = 0;
    MI_U32 u32OriHeight = 0;
    MI_U32 u32UserFrcNum;
    MI_U32 u32UserFrcDen;

    VENC_CHECK_CHN_PTR(17395, VeDev, VeChn, pstAttr);
    DBG_ENTER(17397, "dev%u chn%u eType:%u eRcMode:%u\n", VeDev, VeChn, pstAttr->stVeAttr.eType, pstAttr->stRcAttr.eRcMode);

    pstChnRes = _MI_VENC_IMPL_GetChnResHandle(VeDev, VeChn);
    if (!pstChnRes || !pstChnRes->bCreate)
    {
        DBG_WRN(17403, "dev%u chn%u is not created.\n", VeDev, VeChn);
        return MI_ERR_VENC_UNEXIST;
    }

    if (!_MI_VENC_IMPL_IsUserRcReady(pstAttr->stRcAttr.eRcMode))
    {
        DBG_ERR(17404, "dev%u chn%u no user rc callback\n", VeDev, VeChn);
        return MI_ERR_VENC_NOT_SUPPORT;
    }

    CamOsRtMutexLock(&pstChnRes->stRtMutexLock);

    s32Ret = _MI_VENC_IMPL_ValidateResolution(pstAttr, pstChnRes);
    if (s32Ret != MI_SUCCESS)
    {
        DBG_ERR(17412, "dev%u chn%u invalid video resolution\n", VeDev, VeChn);
        goto exit;
    }

    stTmpAttr = pstAttr->stVeAttr;
    if (memcmp(&stTmpAttr, &pstChnRes->stChnAttr.stVeAttr, sizeof(MI_VENC_Attr_t)))
    {
        switch (pstAttr->stVeAttr.eType)
        {
            case E_MI_VENC_MODTYPE_H264E:
                stTmpAttr.stAttrH264e.u32PicWidth = pstChnRes->stChnAttr.stVeAttr.stAttrH264e.u32PicWidth;
                stTmpAttr.stAttrH264e.u32PicHeight = pstChnRes->stChnAttr.stVeAttr.stAttrH264e.u32PicHeight;
                stTmpAttr.stAttrH264e.u32Profile = pstChnRes->stChnAttr.stVeAttr.stAttrH264e.u32Profile;
                break;
            case E_MI_VENC_MODTYPE_H265E:
                stTmpAttr.stAttrH265e.u32PicWidth = pstChnRes->stChnAttr.stVeAttr.stAttrH265e.u32PicWidth;
                stTmpAttr.stAttrH265e.u32PicHeight = pstChnRes->stChnAttr.stVeAttr.stAttrH265e.u32PicHeight;
                stTmpAttr.stAttrH265e.u32Profile = pstChnRes->stChnAttr.stVeAttr.stAttrH265e.u32Profile;
                break;
            case E_MI_VENC_MODTYPE_JPEGE:
                stTmpAttr.stAttrJpeg.u32PicWidth = pstChnRes->stChnAttr.stVeAttr.stAttrJpeg.u32PicWidth;
                stTmpAttr.stAttrJpeg.u32PicHeight = pstChnRes->stChnAttr.stVeAttr.stAttrJpeg.u32PicHeight;
                break;
            default:
                s32Ret = MI_ERR_VENC_NOT_SUPPORT;
                goto exit;
        }

        if (memcmp(&stTmpAttr, &pstChnRes->stChnAttr.stVeAttr, sizeof(MI_VENC_Attr_t)))
        {
            DBG_ERR(17447, "dev%u chn%u stVeAttr allows only PicWidth/PicHeight/Profile change\n", VeDev, VeChn);
            s32Ret = MI_ERR_VENC_ILLEGAL_PARAM;
            goto exit;
        }
        pstChnRes->bSetConfig = TRUE;
        pstChnRes->bSetVeAttr = TRUE;
    }
    else if (!pstChnRes->bSetConfig)
    {
        pstChnRes->bSetVeAttr = FALSE;
    }

    if (_MI_VENC_IMPL_GetResolution(&pstChnRes->stChnAttr, &u32OriWidth, &u32OriHeight) != MI_SUCCESS)
    {
        DBG_ERR(17468, "dev%u chn%u unable to get resolution\n", VeDev, VeChn);
        s32Ret = MI_ERR_VENC_ILLEGAL_PARAM;
        goto exit;
    }

    stRcAttr = pstAttr->stRcAttr;
    if (memcmp(&stRcAttr, &pstChnRes->stChnAttr.stRcAttr, sizeof(MI_VENC_RcAttr_t)))
    {
        pstChnRes->bSetRcAttr = TRUE;
        pstChnRes->bSetRcParam = FALSE;
    }

    if (TRUE == pstChnRes->bSetRcAttr || TRUE == pstChnRes->bSetVeAttr)
    {
        if (stRcAttr.eRcMode == E_MI_VENC_RC_MODE_H264UBR || stRcAttr.eRcMode == E_MI_VENC_RC_MODE_H265UBR)
        {
            MI_VENC_UserRcChnAttr_t stUserAttr;

            memset(&stUserAttr, 0, sizeof(stUserAttr));
            s32Ret = _MI_VENC_IMPL_UpdateUserAttr(pstAttr, &stUserAttr);
            if (s32Ret != MI_SUCCESS)
            {
                DBG_ERR(17493, "dev%u chn %u unsupport ubr modtype %d\n", VeDev, VeChn, pstAttr->stVeAttr.eType);
                goto exit;
            }

            if (memcmp(&stUserAttr, &pstChnRes->stUserChnAttr, sizeof(stUserAttr)))
            {
                pstChnRes->stUserChnAttr = stUserAttr;
                MI_VENC_UBR_SET_ENABLE(pstChnRes->u32UbrFlag);
            }
        }
        else
        {
            MI_VENC_UBR_SET_DISABLE(pstChnRes->u32UbrFlag);
        }
    }
    _MI_VENC_IMPL_ExecUserRcFunc(VeDev, VeChn, pstChnRes);

    s32Ret = _MI_VENC_IMPL_VerifyFps(pstAttr, &u32UserFrcNum, &u32UserFrcDen);
    if (s32Ret != MI_SUCCESS)
    {
        DBG_ERR(17515, "dev%u chn%u VerifyFps failed\n", VeDev, VeChn);
        goto exit;
    }

    if (_MI_VENC_IMPL_IsChipV6() && _MI_VENC_IMPL_IsH26xDevice(VeDev) && pstChnRes->bSetRcAttr
        && pstChnRes->u32LastFrcNum * u32UserFrcDen != u32UserFrcNum * pstChnRes->u32LastFrcDen)
    {
        s32Ret = _MI_VENC_IMPL_ConfigFrcPort(pstChnRes, u32UserFrcNum, u32UserFrcDen);
        if (s32Ret != MI_SUCCESS)
        {
            DBG_ERR(17526, "dev%u chn%u ConfigFrcPort failed\n", VeDev, VeChn);
            goto exit;
        }
        pstChnRes->u32LastFrcNum = u32UserFrcNum;
        pstChnRes->u32LastFrcDen = u32UserFrcDen;
    }

    memcpy(&pstChnRes->stChnAttr, pstAttr, sizeof(MI_VENC_ChnAttr_t));
    _MI_VENC_IMPL_ClearRoiAttrIfResChange(u32OriWidth, u32OriHeight, pstChnRes);
    pstChnRes->u32UpdateAttrCnt++;

exit:
    CamOsRtMutexUnlock(&pstChnRes->stRtMutexLock);
    DBG_EXIT(17545, "dev%u chn%u s32Ret:0x%x\n", VeDev, VeChn, s32Ret);
    return s32Ret;
}

MI_S32 MI_VENC_IMPL_GetChnAttr(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn, MI_VENC_ChnAttr_t *pstAttr)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_VENC_IMPL_ChnRes_t *pstChnRes = NULL;

    DBG_ENTER(17554, "dev%u chn%u\n", VeDev, VeChn);
    VENC_CHECK_CHN_PTR(17556, VeDev, VeChn, pstAttr);

    pstChnRes = _MI_VENC_IMPL_GetChnResHandle(VeDev, VeChn);
    if (!pstChnRes || !pstChnRes->bCreate)
    {
        DBG_WRN(17561, "dev%u chn%u is not created.\n", VeDev, VeChn);
        return MI_ERR_VENC_UNEXIST;
    }

    CamOsRtMutexLock(&pstChnRes->stRtMutexLock);
    memcpy(pstAttr, &pstChnRes->stChnAttr, sizeof(MI_VENC_ChnAttr_t));
    CamOsRtMutexUnlock(&pstChnRes->stRtMutexLock);

    DBG_EXIT(17570, "dev%u chn%u eType:%u eRcMode:%u s32Ret:0x%x\n", VeDev, VeChn, pstAttr->stVeAttr.eType,
             pstAttr->stRcAttr.eRcMode, s32Ret);
    return s32Ret;
}

MI_S32 MI_VENC_IMPL_GetStream(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn, MI_VENC_Stream_t *pstStream, MI_S32 s32MilliSec)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_VENC_IMPL_ChnRes_t *pstChnRes = NULL;

    VENC_CHECK_CHN_PTR(17583, VeDev, VeChn, pstStream);
    DBG_ENTER(17585, "dev%u chn%u u32PackCount:%u u32Seq:%u s32MilliSec:%d\n", VeDev, VeChn, pstStream->u32PackCount,
              pstStream->u32Seq, s32MilliSec);

    pstChnRes = _MI_VENC_IMPL_GetChnResHandle(VeDev, VeChn);
    if (!pstChnRes || !pstChnRes->bCreate)
    {
        DBG_WRN(17591, "dev%u chn%u is not created.\n", VeDev, VeChn);
        return MI_ERR_VENC_UNEXIST;
    }

    MI_VENC_FLOW_STAT_END(pstChnRes, E_MI_VENC_FLOW_ID_START_TO_FIRST_FRAME_GET_STREAM);
    MI_VENC_FLOW_STAT_AUTO(pstChnRes, E_MI_VENC_FLOW_ID_GET_STREAM_TO_GET_STREAM);
    MI_VENC_FLOW_STAT_START(pstChnRes, E_MI_VENC_FLOW_ID_GET_STREAM);

    CamOsRtMutexLock(&pstChnRes->stRtMutexLock);

    switch (pstChnRes->stChnAttr.stVeAttr.eType)
    {
        case E_MI_VENC_MODTYPE_H264E:
            pstStream->stH264Info.u32UpdateAttrCnt = pstChnRes->u32UpdateAttrCnt;
            break;
        case E_MI_VENC_MODTYPE_H265E:
            pstStream->stH265Info.u32UpdateAttrCnt = pstChnRes->u32UpdateAttrCnt;
            break;
        case E_MI_VENC_MODTYPE_JPEGE:
            pstStream->stJpegInfo.u32UpdateAttrCnt = pstChnRes->u32UpdateAttrCnt;
            break;
        case E_MI_VENC_MODTYPE_MAX:
            break;
        default:
            DBG_ERR(17629, "dev%u chn%u unknown module type %d\n", VeDev, VeChn, pstChnRes->stChnAttr.stVeAttr.eType);
            s32Ret = MI_ERR_VENC_NOT_CONFIG;
            goto exit;
    }

    CamOsAtomicIncReturn(&pstChnRes->StreamRefCnt);
    if (pstChnRes->stDbgFsChnInfo.s32DbgLevelGetStream > 1)
    {
        CamOsPrintf("[%s %d]dev%u chn%u StreamRefCnt%u\n", "", 17638, VeDev, VeChn, CamOsAtomicRead(&pstChnRes->StreamRefCnt));
    }

    pstChnRes->u32GetStreamCnt++;

exit:
    CamOsRtMutexUnlock(&pstChnRes->stRtMutexLock);
    MI_VENC_FLOW_STAT_END(pstChnRes, E_MI_VENC_FLOW_ID_GET_STREAM);
    DBG_EXIT(17659, "dev%u chn%u s32Ret:0x%x\n", VeDev, VeChn, s32Ret);
    return s32Ret;
}

MI_S32 MI_VENC_IMPL_ReleaseStream(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn, MI_VENC_Stream_t *pstStream)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_VENC_IMPL_ChnRes_t *pstChnRes = NULL;
    MI_S32 refCnt;

    VENC_CHECK_CHN_PTR(17670, VeDev, VeChn, pstStream);

    DBG_ENTER(17672, "dev%u chn%u u32PackCount:%u u32Seq:%u\n", VeDev, VeChn, pstStream->u32PackCount, pstStream->u32Seq);

    pstChnRes = _MI_VENC_IMPL_GetChnResHandle(VeDev, VeChn);
    if (!pstChnRes || !pstChnRes->bCreate)
    {
        DBG_WRN(17677, "dev%u chn%u is not created.\n", VeDev, VeChn);
        return MI_ERR_VENC_UNEXIST;
    }

    MI_VENC_FLOW_STAT_END(pstChnRes, E_MI_VENC_FLOW_ID_START_TO_FIRST_FRAME_RELEASE_STREAM);
    MI_VENC_FLOW_STAT_AUTO(pstChnRes, E_MI_VENC_FLOW_ID_RELEASE_STREAM_TO_RELEASE_STREAM);
    MI_VENC_FLOW_STAT_START(pstChnRes, E_MI_VENC_FLOW_ID_RELEASE_STREAM);

    CamOsRtMutexLock(&pstChnRes->stRtMutexLock);

    refCnt = CamOsAtomicRead(&pstChnRes->StreamRefCnt);
    if (refCnt == 0)
    {
        DBG_WRN(17693, "dev%u chn%u pstRingPoolInfo->refCnt:%d\n", VeDev, VeChn, refCnt);
        s32Ret = MI_ERR_VENC_NOBUF;
        goto exit;
    }

    CamOsAtomicDecReturn(&pstChnRes->StreamRefCnt);

    if (!pstChnRes->bNextFreehtmpRingPoolHandle)
        mi_sys_Ringpool_GetRecordTotalNum(pstChnRes->hRingPoolHandle, pstChnRes->u32ChnId, FALSE,
                                          &pstChnRes->u32RingBufTotalCount);
    else
        mi_sys_Ringpool_GetRecordTotalNum(pstChnRes->htmpRingPoolHandle, pstChnRes->u32ChnId, FALSE,
                                          &pstChnRes->u32RingBufTotalCount);

    if (!pstChnRes->u32RingBufTotalCount && pstChnRes->htmpRingPoolHandle && pstChnRes->bNextFreehtmpRingPoolHandle
        && !pstChnRes->ref_cnt)
    {
        MI_VENC_BUG_ON(17721, mi_sys_RingPool_Destroy(pstChnRes->pstDevRes->hMiDev, pstChnRes->u32ChnId, pstChnRes->htmpRingPoolHandle));
        CamOsTsemDown(&pstChnRes->stPollSemlock);
        pstChnRes->bNextFreehtmpRingPoolHandle = FALSE;
        pstChnRes->htmpRingPoolHandle = NULL;
        CamOsTsemUp(&pstChnRes->stPollSemlock);
    }

    pstChnRes->u32RlsStreamCnt++;

exit:
    CamOsRtMutexUnlock(&pstChnRes->stRtMutexLock);

    MI_VENC_FLOW_STAT_END(pstChnRes, E_MI_VENC_FLOW_ID_RELEASE_STREAM);

    DBG_EXIT(17737, "dev%u chn%u s32Ret:0x%x\n", VeDev, VeChn, s32Ret);
    return s32Ret;
}

MI_S32 MI_VENC_IMPL_InsertUserData(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn, MI_U8 *pu8Data, MI_U32 u32Len)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_VENC_IMPL_ChnRes_t *pstChnRes = NULL;

    VENC_CHECK_CHN_PTR(17747, VeDev, VeChn, pu8Data);

    DBG_ENTER(17749, "dev%u chn%u u32Len:%u\n", VeDev, VeChn, u32Len);

    if (u32Len > MI_VENC_MAX_USER_DATA_LEN)
    {
        DBG_ERR(17753, "u32Len:%u > max length:%u\n", u32Len, MI_VENC_MAX_USER_DATA_LEN);
        return MI_ERR_VENC_ILLEGAL_PARAM;
    }

    pstChnRes = _MI_VENC_IMPL_GetChnResHandle(VeDev, VeChn);
    if (!pstChnRes || !pstChnRes->bCreate)
    {
        DBG_WRN(17760, "dev%u chn%u is not created.\n", VeDev, VeChn);
        return MI_ERR_VENC_UNEXIST;
    }

    CamOsRtMutexLock(&pstChnRes->stRtMutexLock);

    if (pstChnRes->stChnAttr.stVeAttr.eType != E_MI_VENC_MODTYPE_H264E
        && pstChnRes->stChnAttr.stVeAttr.eType != E_MI_VENC_MODTYPE_H265E)
    {
        DBG_ERR(17769, "dev%u chn%u unsupported type:%u\n", VeDev, VeChn, pstChnRes->stChnAttr.stVeAttr.eType);
        s32Ret = MI_ERR_VENC_NOT_SUPPORT;
        goto exit;
    }

    if (!pstChnRes->pu8UserData)
    {
        pstChnRes->pu8UserData = CamOsMemAlloc(MI_VENC_MAX_USER_DATA_LEN);
        if (!pstChnRes->pu8UserData)
        {
            DBG_ERR(17780, "dev%u chn%u kmalloc fail\n", VeDev, VeChn);
            s32Ret = MI_ERR_VENC_NOBUF;
            goto exit;
        }
    }

    CamOsCopyFromUpperLayer(pstChnRes->pu8UserData, pu8Data, u32Len);
    pstChnRes->u32UserDataLen = u32Len;

exit:
    CamOsRtMutexUnlock(&pstChnRes->stRtMutexLock);
    DBG_EXIT(17794, "dev%u chn%u s32Ret:0x%x\n", VeDev, VeChn, s32Ret);
    return s32Ret;
}

MI_S32 MI_VENC_IMPL_SetMaxStreamCnt(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn, MI_U32 u32MaxStrmCnt)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_VENC_IMPL_ChnRes_t *pstChnRes = NULL;

    DBG_ENTER(17803, "dev%u chn%u u32MaxStrmCnt:%u\n", VeDev, VeChn, u32MaxStrmCnt);
    VENC_CHECK_DEV(17805, VeDev);
    VENC_CHECK_CHN_ID(17806, VeChn);

    pstChnRes = _MI_VENC_IMPL_GetChnResHandle(VeDev, VeChn);
    if (!pstChnRes || !pstChnRes->bCreate)
    {
        DBG_WRN(17811, "dev%u chn%u is not created.\n", VeDev, VeChn);
        return MI_ERR_VENC_UNEXIST;
    }

    if (u32MaxStrmCnt == 0)
    {
        return MI_ERR_VENC_ILLEGAL_PARAM;
    }

    CamOsRtMutexLock(&pstChnRes->stRtMutexLock);
    pstChnRes->u32MaxStrmCnt = u32MaxStrmCnt;
    CamOsRtMutexUnlock(&pstChnRes->stRtMutexLock);

    DBG_EXIT(17820, "dev%u chn%u s32Ret:0x%x\n", VeDev, VeChn, s32Ret);
    return s32Ret;
}


MI_S32 MI_VENC_IMPL_GetMaxStreamCnt(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn, MI_U32 *pu32MaxStrmCnt)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_VENC_IMPL_ChnRes_t *pstChnRes = NULL;

    VENC_CHECK_CHN_PTR(17829, VeDev, VeChn, pu32MaxStrmCnt);

    DBG_ENTER(17831, "dev%u chn%u\n", VeDev, VeChn);

    pstChnRes = _MI_VENC_IMPL_GetChnResHandle(VeDev, VeChn);
    if (!pstChnRes || !pstChnRes->bCreate)
    {
        DBG_WRN(17836, "dev%u chn%u is not created.\n", VeDev, VeChn);
        return MI_ERR_VENC_UNEXIST;
    }

    CamOsRtMutexLock(&pstChnRes->stRtMutexLock);
    *pu32MaxStrmCnt = pstChnRes->u32MaxStrmCnt;
    CamOsRtMutexUnlock(&pstChnRes->stRtMutexLock);

    DBG_EXIT(17846, "dev%u chn%u s32Ret:0x%x\n", VeDev, VeChn, s32Ret);
    return s32Ret;
}

MI_S32 MI_VENC_IMPL_RequestIdr(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn, MI_BOOL bInstant)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_VENC_IMPL_ChnRes_t *pstChnRes = NULL;

    DBG_ENTER(17855, "dev%u chn%u bInstant:%u\n", VeDev, VeChn, bInstant);
    VENC_CHECK_DEV(17857, VeDev);
    VENC_CHECK_CHN_ID(17858, VeChn);

    pstChnRes = _MI_VENC_IMPL_GetChnResHandle(VeDev, VeChn);
    if (!pstChnRes || !pstChnRes->bCreate)
    {
        DBG_WRN(17863, "dev%u chn%u is not created.\n", VeDev, VeChn);
        return MI_ERR_VENC_UNEXIST;
    }

    CamOsRtMutexLock(&pstChnRes->stRtMutexLock);

    if (!pstChnRes->bStart)
    {
        DBG_ERR(17871, "dev%u chn%u not start\n", VeDev, VeChn);
        s32Ret = MI_ERR_VENC_CHN_NOT_STARTED;
        goto exit;
    }

    if (pstChnRes->stChnAttr.stVeAttr.eType != E_MI_VENC_MODTYPE_H264E
        && pstChnRes->stChnAttr.stVeAttr.eType != E_MI_VENC_MODTYPE_H265E)
    {
        DBG_ERR(17879, "dev%u chn%u unsupported type:%u\n", VeDev, VeChn, pstChnRes->stChnAttr.stVeAttr.eType);
        s32Ret = MI_ERR_VENC_NOT_SUPPORT;
        goto exit;
    }

    pstChnRes->bRequestIdr = TRUE;
    pstChnRes->bRequestIdrInstant = bInstant;
    if (bInstant)
        _MI_VENC_IMPL_ReleaseRingPoolRecords(pstChnRes);

exit:
    CamOsRtMutexUnlock(&pstChnRes->stRtMutexLock);
    DBG_EXIT(17893, "dev%u chn%u s32Ret:0x%x\n", VeDev, VeChn, s32Ret);
    return s32Ret;
}


MI_S32 MI_VENC_IMPL_EnableIdr(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn, MI_BOOL bEnableIdr)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_VENC_IMPL_ChnRes_t *pstChnRes = NULL;

    DBG_ENTER(17902, "dev%u chn%u bEnableIdr:%u\n", VeDev, VeChn, bEnableIdr);
    VENC_CHECK_DEV(17904, VeDev);
    VENC_CHECK_CHN_ID(17905, VeChn);

    pstChnRes = _MI_VENC_IMPL_GetChnResHandle(VeDev, VeChn);
    if (!pstChnRes || !pstChnRes->bCreate)
    {
        DBG_WRN(17910, "dev%u chn%u is not created.\n", VeDev, VeChn);
        return MI_ERR_VENC_UNEXIST;
    }

    CamOsRtMutexLock(&pstChnRes->stRtMutexLock);
    pstChnRes->bRequestEnableIdr = TRUE;
    pstChnRes->bEnableIdr = bEnableIdr;
    CamOsRtMutexUnlock(&pstChnRes->stRtMutexLock);

    DBG_EXIT(17921, "dev%u chn%u s32Ret:0x%x\n", VeDev, VeChn, s32Ret);
    return s32Ret;
}


MI_S32 MI_VENC_IMPL_SetH264IdrPicId(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn, MI_VENC_H264IdrPicIdCfg_t *pstH264eIdrPicIdCfg)
{
    DBG_ENTER(17933, "dev%u chn%u\n", VeDev, VeChn);
    return MI_ERR_VENC_NOT_SUPPORT;
}

MI_S32 MI_VENC_IMPL_GetH264IdrPicId(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn, MI_VENC_H264IdrPicIdCfg_t *pstH264eIdrPicIdCfg)
{
    DBG_ENTER(17945, "dev%u chn%u\n", VeDev, VeChn);
    return MI_ERR_VENC_NOT_SUPPORT;
}

MI_S32 MI_VENC_IMPL_GetPollData(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn, void **pPrivate)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_VENC_IMPL_ChnRes_t *pstChnRes = NULL;

    VENC_CHECK_DEV(17954, VeDev);
    VENC_CHECK_CHN_ID(17955, VeChn);

    pstChnRes = _MI_VENC_IMPL_GetChnResHandle(VeDev, VeChn);
    if (!pstChnRes || !pstChnRes->bCreate)
    {
        DBG_WRN(17960, "dev%u chn%u is not created.\n", VeDev, VeChn);
        return MI_ERR_VENC_UNEXIST;
    }

    CamOsRtMutexLock(&pstChnRes->stRtMutexLock);
    if (!pstChnRes->pstPollFile)
    {
        MI_SYS_Poll_CreatePoll(&pstChnRes->pstPollFile, _MI_VENC_IMPL_PollFdState, _MI_VENC_IMPL_ReleaseFd);
        pstChnRes->pstPollFile->private = pstChnRes;
    }
    *pPrivate = pstChnRes->pstPollFile;
    CamOsRtMutexUnlock(&pstChnRes->stRtMutexLock);

    return s32Ret;
}

MI_S32 MI_VENC_IMPL_PutPollData(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_VENC_IMPL_ChnRes_t *pstChnRes = NULL;

    VENC_CHECK_DEV(17983, VeDev);
    VENC_CHECK_CHN_ID(17984, VeChn);

    pstChnRes = _MI_VENC_IMPL_GetChnResHandle(VeDev, VeChn);
    if (!pstChnRes)
    {
        DBG_WRN(17990, "dev%u chn%u is not created.\n", VeDev, VeChn);
        return MI_ERR_VENC_UNEXIST;
    }

    CamOsRtMutexLock(&pstChnRes->stRtMutexLock);
    if (pstChnRes->pstPollFile)
    {
        MI_SYS_Poll_PollRelease(&pstChnRes->pstPollFile);
        pstChnRes->pstPollFile = NULL;
    }
    CamOsRtMutexUnlock(&pstChnRes->stRtMutexLock);

    return s32Ret;
}

MI_S32 MI_VENC_IMPL_GetRingPoolHandle(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn, MI_HANDLE *pHandle)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_VENC_IMPL_ChnRes_t *pstChnRes = NULL;

    VENC_CHECK_CHN_PTR(18012, VeDev, VeChn, pHandle);

    pstChnRes = _MI_VENC_IMPL_GetChnResHandle(VeDev, VeChn);
    if (!pstChnRes || !pstChnRes->bCreate)
    {
        DBG_WRN(18017, "dev%u chn%u is not created.\n", VeDev, VeChn);
        return MI_ERR_VENC_UNEXIST;
    }

    CamOsRtMutexLock(&pstChnRes->stRtMutexLock);
    if (!pstChnRes->bNextFreehtmpRingPoolHandle)
        *pHandle = (MI_HANDLE)pstChnRes->hRingPoolHandle;
    else
        *pHandle = (MI_HANDLE)pstChnRes->htmpRingPoolHandle;

    if (!*pHandle)
    {
        DBG_ERR(18034, "dev%u chn%u ring pool handle is NULL\n", VeDev, VeChn);
        s32Ret = MI_ERR_VENC_NULL_PTR;
    }
    CamOsRtMutexUnlock(&pstChnRes->stRtMutexLock);

    return s32Ret;
}

MI_BOOL MI_VENC_IMPL_IsRingPoolHandle(MI_HANDLE hHandle)
{
    MI_BOOL bFound = FALSE;
    MI_U32 u32DevId;
    MI_U32 u32ChnId;

    if (!hHandle)
    {
        return FALSE;
    }

    for (u32DevId = 0; u32DevId < E_MI_VENC_DEV_ID_MAX && !bFound; u32DevId++)
    {
        if (!g_stModRes.pastDevRes[u32DevId])
        {
            continue;
        }
        for (u32ChnId = 0; u32ChnId < VENC_MAX_CHN_NUM && !bFound; u32ChnId++)
        {
            MI_VENC_IMPL_ChnRes_t *pstChnRes = g_stModRes.pastDevRes[u32DevId]->pastChnRes[u32ChnId];

            if (!pstChnRes || !pstChnRes->bCreate)
            {
                continue;
            }
            CamOsTsemDown(&pstChnRes->stPollSemlock);
            bFound = hHandle == (MI_HANDLE)pstChnRes->hRingPoolHandle || hHandle == (MI_HANDLE)pstChnRes->htmpRingPoolHandle;
            CamOsTsemUp(&pstChnRes->stPollSemlock);
        }
    }

    return bFound;
}

MI_S32 MI_VENC_IMPL_SetRoiCfg(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn, MI_VENC_RoiCfg_t *pstVencRoiCfg)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_VENC_IMPL_ChnRes_t *pstChnRes = NULL;
    MHAL_VENC_RoiCfg_t *pstMhalRoi = NULL;
    MI_PHY phyAddr = 0;
    char szBufName[32] = {0};
    MI_U32 u32PicWidth = 0, u32PicHeight = 0;
    MI_U32 u32MaxSize;
    mi_venc_Dev_e eDevType;
    MI_VENC_IMPL_DevRes_t *pstDevRes;

    VENC_CHECK_CHN_PTR(18056, VeDev, VeChn, pstVencRoiCfg);

    DBG_ENTER(18058, "dev%u chn%u u32Index:%u bEnable:%u bAbsQp:%u s32Qp:%d stRect:(%u %u %u %u)\n", VeDev, VeChn,
              pstVencRoiCfg->u32Index, pstVencRoiCfg->bEnable, pstVencRoiCfg->bAbsQp, pstVencRoiCfg->s32Qp,
              pstVencRoiCfg->stRect.u32Left, pstVencRoiCfg->stRect.u32Top, pstVencRoiCfg->stRect.u32Width,
              pstVencRoiCfg->stRect.u32Height);

    pstChnRes = _MI_VENC_IMPL_GetChnResHandle(VeDev, VeChn);
    if (!pstChnRes || !pstChnRes->bCreate)
    {
        DBG_WRN(18066, "dev%u chn%u is not created.\n", VeDev, VeChn);
        return MI_ERR_VENC_UNEXIST;
    }

    CamOsRtMutexLock(&pstChnRes->stRtMutexLock);

    if (pstVencRoiCfg->u32Index >= ARRAY_SIZE(pstChnRes->astRoiCfg))
    {
        DBG_ERR(18074, "dev%u chn%u wrong index:%u\n", VeDev, VeChn, pstVencRoiCfg->u32Index);
        s32Ret = MI_ERR_VENC_ILLEGAL_PARAM;
        goto exit;
    }

    pstDevRes = pstChnRes->pstDevRes;
    if (!pstDevRes)
    {
        DBG_ERR(18082, "dev%u chn%u dev is NULL\n", VeDev, VeChn);
        s32Ret = MI_ERR_VENC_NOTREADY;
        goto exit;
    }

    eDevType = _MI_VENC_IMPL_MappingModType(pstChnRes->stChnAttr.stVeAttr.eType);
    if (eDevType == E_MI_VENC_DEV_MAX)
    {
        DBG_ERR(18090, "dev%u chn%u dev type error.\n", VeDev, VeChn);
        s32Ret = MI_ERR_VENC_ILLEGAL_PARAM;
        goto exit;
    }

    s32Ret = _MI_VENC_IMPL_GetResolution(&pstChnRes->stChnAttr, &u32PicWidth, &u32PicHeight);
    if (s32Ret != MI_SUCCESS)
    {
        DBG_ERR(18098, "dev%u chn%u unable to get resolution\n", VeDev, VeChn);
        s32Ret = MI_ERR_VENC_ILLEGAL_PARAM;
        goto exit;
    }

    if (pstVencRoiCfg->stRect.u32Left > u32PicWidth || pstVencRoiCfg->stRect.u32Top > u32PicHeight
        || pstVencRoiCfg->stRect.u32Left + pstVencRoiCfg->stRect.u32Width > u32PicWidth
        || pstVencRoiCfg->stRect.u32Top + pstVencRoiCfg->stRect.u32Height > u32PicHeight)
    {
        DBG_ERR(18107, "dev%u chn%u ROI(x:%u, y:%u, w:%u, h:%u) out range of picture resolution(%ux%u)\n", VeDev, VeChn, pstVencRoiCfg->stRect.u32Left, pstVencRoiCfg->stRect.u32Top,
                pstVencRoiCfg->stRect.u32Width, pstVencRoiCfg->stRect.u32Height, u32PicWidth, u32PicHeight);
        s32Ret = MI_ERR_VENC_ILLEGAL_PARAM;
        goto exit;
    }

    if (pstChnRes->stChnAttr.stVeAttr.eType == E_MI_VENC_MODTYPE_H264E)
    {
        if ((pstVencRoiCfg->stRect.u32Top & 0xF) && (pstVencRoiCfg->stRect.u32Left & 0xF)
            && (pstVencRoiCfg->stRect.u32Width & 0xF) && (pstVencRoiCfg->stRect.u32Height & 0xF))
        {
            DBG_ERR(18119, "dev%u chn%u all members in H.264 ROI Rect(x:%u, y:%u, w:%u, h:%u) must be 16-aligned\n",
                    VeDev, VeChn, pstVencRoiCfg->stRect.u32Left, pstVencRoiCfg->stRect.u32Top,
                    pstVencRoiCfg->stRect.u32Width, pstVencRoiCfg->stRect.u32Height);
            s32Ret = MI_ERR_VENC_ILLEGAL_PARAM;
            goto exit;
        }
    }
    else if (pstChnRes->stChnAttr.stVeAttr.eType == E_MI_VENC_MODTYPE_H265E)
    {
        if ((pstVencRoiCfg->stRect.u32Top & 0x1F) && (pstVencRoiCfg->stRect.u32Left & 0x1F)
            && (pstVencRoiCfg->stRect.u32Width & 0x1F) && (pstVencRoiCfg->stRect.u32Height & 0x1F))
        {
            DBG_ERR(18131, "dev%u chn%u all members in H.265 ROI Rect(x:%u, y:%u, w:%u, h:%u) must be 32-aligned\n",
                    VeDev, VeChn, pstVencRoiCfg->stRect.u32Left, pstVencRoiCfg->stRect.u32Top,
                    pstVencRoiCfg->stRect.u32Width, pstVencRoiCfg->stRect.u32Height);
            s32Ret = MI_ERR_VENC_ILLEGAL_PARAM;
            goto exit;
        }
    }
    else
    {
        DBG_ERR(18140, "dev%u chn%u unsupported type:%u\n", VeDev, VeChn, pstChnRes->stChnAttr.stVeAttr.eType);
        s32Ret = MI_ERR_VENC_NOT_SUPPORT;
        goto exit;
    }

    if (_MI_VENC_IMPL_IsAfterChipV3())
    {
        if (pstVencRoiCfg->bAbsQp == TRUE)
        {
            DBG_ERR(18149, "the current chip does not support absolute qp\n");
            s32Ret = MI_ERR_VENC_ILLEGAL_PARAM;
            goto exit;
        }

        if (pstVencRoiCfg->s32Qp > pstDevRes->astSWSpec[eDevType].s32RelativeQpMax
            || pstVencRoiCfg->s32Qp < pstDevRes->astSWSpec[eDevType].s32RelativeQpMin)
        {
            DBG_ERR(18157, "the relative qp must be in the range of [%d, %d]\n",
                    pstDevRes->astSWSpec[eDevType].s32RelativeQpMin, pstDevRes->astSWSpec[eDevType].s32RelativeQpMax);
            s32Ret = MI_ERR_VENC_ILLEGAL_PARAM;
            goto exit;
        }
    }
    else
    {
        if (pstVencRoiCfg->bAbsQp == TRUE)
        {
            if ((MI_U32)pstVencRoiCfg->s32Qp > pstDevRes->astSWSpec[eDevType].u32MaxQp
                || (MI_U32)pstVencRoiCfg->s32Qp < pstDevRes->astSWSpec[eDevType].u32MinQp)
            {
                DBG_ERR(18170, "the relative qp must be in the range of [%d, %d]\n",
                        pstDevRes->astSWSpec[eDevType].s32RelativeQpMin,
                        pstDevRes->astSWSpec[eDevType].s32RelativeQpMax);
                s32Ret = MI_ERR_VENC_ILLEGAL_PARAM;
                goto exit;
            }
        }
        else
        {
            if (pstVencRoiCfg->s32Qp > pstDevRes->astSWSpec[eDevType].s32RelativeQpMax
                || pstVencRoiCfg->s32Qp < pstDevRes->astSWSpec[eDevType].s32RelativeQpMin)
            {
                DBG_ERR(18182, "the absolute qp must be in the range of [%d, %d]\n",
                        pstDevRes->astSWSpec[eDevType].u32MinQp, pstDevRes->astSWSpec[eDevType].u32MaxQp);
                s32Ret = MI_ERR_VENC_ILLEGAL_PARAM;
                goto exit;
            }
        }
    }

    pstMhalRoi = &pstChnRes->astRoiCfg[pstVencRoiCfg->u32Index];
    MHAL_VENC_INIT_PARAM(MHAL_VENC_RoiCfg_t, *pstMhalRoi, 2);
    pstMhalRoi->eRoiMode = E_MHAL_VENC_ROI_MODE_ROIAREA;
    pstMhalRoi->stAttrRoiArea.u32Index = pstVencRoiCfg->u32Index;
    pstMhalRoi->stAttrRoiArea.bEnable = pstVencRoiCfg->bEnable;
    pstMhalRoi->stAttrRoiArea.bAbsQp = pstVencRoiCfg->bAbsQp;
    pstMhalRoi->stAttrRoiArea.s32Qp = pstVencRoiCfg->s32Qp;
    pstMhalRoi->stAttrRoiArea.stRect.u32H = pstVencRoiCfg->stRect.u32Height;
    pstMhalRoi->stAttrRoiArea.stRect.u32W = pstVencRoiCfg->stRect.u32Width;
    pstMhalRoi->stAttrRoiArea.stRect.u32X = pstVencRoiCfg->stRect.u32Left;
    pstMhalRoi->stAttrRoiArea.stRect.u32Y = pstVencRoiCfg->stRect.u32Top;

    pstChnRes->u32RoiFlag |= 1 << pstVencRoiCfg->u32Index;
    pstChnRes->bSetRoi = TRUE;

    if (!pstChnRes->stCustMap[0].phyAddr)
    {
        u32MaxSize = (pstChnRes->eDevType == E_MI_VENC_DEV_H264)
                         ? ((*pstChnRes->stCtx.pu32MaxW + 15) >> 4) * ((*pstChnRes->stCtx.pu32MaxH + 15) >> 4)
                         : ((pstChnRes->eDevType == E_MI_VENC_DEV_H265)
                                ? ((*pstChnRes->stCtx.pu32MaxW + 63) >> 6) * ((*pstChnRes->stCtx.pu32MaxH + 63) >> 6) * 4
                                : 0);
        if (!u32MaxSize)
        {
            DBG_ERR(18211, "dev%u chn%u type[%d] Get cust map size error\n", VeDev, VeChn, pstChnRes->eDevType);
            s32Ret = MI_ERR_VENC_ILLEGAL_PARAM;
            goto exit;
        }

        CamOsSnprintf(szBufName, sizeof(szBufName), "venc-map-%d-%d", pstChnRes->u32ChnId, 0);
        s32Ret = mi_sys_PrivateDevChnHeapAlloc(pstChnRes->pstDevRes->hMiDev, VeChn, NULL, (MI_U8 *)szBufName,
                                               u32MaxSize, &phyAddr, TRUE);
        if (s32Ret == MI_SUCCESS)
        {
            pstChnRes->stCustMap[0].phyAddr = phyAddr;
            pstChnRes->stCustMap[0].pVirAddr = mi_sys_Vmap(phyAddr, u32MaxSize, FALSE);
            pstChnRes->stCustMap[0].bAvailable = TRUE;
            CamOsAtomicSet(&pstChnRes->stCustMap[0].u32RefCnt, 0);
            memset(pstChnRes->stCustMap[0].pVirAddr, 0x20, u32MaxSize);
        }
        else
        {
            DBG_ERR(18229, "dev%u chn%u AllocChnHeap err:0x%x\n", VeDev, VeChn, s32Ret);
            s32Ret = MI_ERR_VENC_ILLEGAL_PARAM;
            goto exit;
        }

        pstChnRes->bSetCusMap = TRUE;
        CamOsRtMutexUnlock(&pstChnRes->stRtMutexLock);
        CamOsConditionTimedWait(&pstChnRes->CustMapWaitqueue, !pstChnRes->bSetCusMap, 100);
        CamOsRtMutexLock(&pstChnRes->stRtMutexLock);
    }

exit:
    CamOsRtMutexUnlock(&pstChnRes->stRtMutexLock);
    DBG_EXIT(18244, "dev%u chn%u s32Ret:0x%x\n", VeDev, VeChn, s32Ret);
    return s32Ret;
}


MI_S32 MI_VENC_IMPL_GetRoiCfg(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn, MI_U32 u32Index, MI_VENC_RoiCfg_t *pstVencRoiCfg)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_VENC_IMPL_ChnRes_t *pstChnRes = NULL;

    DBG_ENTER(18253, "dev%u chn%u\n", VeDev, VeChn);
    VENC_CHECK_CHN_PTR(18255, VeDev, VeChn, pstVencRoiCfg);

    pstChnRes = _MI_VENC_IMPL_GetChnResHandle(VeDev, VeChn);
    if (!pstChnRes || !pstChnRes->bCreate)
    {
        DBG_WRN(18260, "dev%u chn%u is not created.\n", VeDev, VeChn);
        return MI_ERR_VENC_UNEXIST;
    }

    CamOsRtMutexLock(&pstChnRes->stRtMutexLock);

    if (u32Index >= ARRAY_SIZE(pstChnRes->astRoiCfg))
    {
        DBG_ERR(18268, "dev%u chn%u wrong index:%u\n", VeDev, VeChn, u32Index);
        s32Ret = MI_ERR_VENC_ILLEGAL_PARAM;
        goto exit;
    }

    pstVencRoiCfg->u32Index = u32Index;
    pstVencRoiCfg->bEnable = pstChnRes->astRoiCfg[u32Index].stAttrRoiArea.bEnable;
    pstVencRoiCfg->s32Qp = pstChnRes->astRoiCfg[u32Index].stAttrRoiArea.s32Qp;
    pstVencRoiCfg->bAbsQp = pstChnRes->astRoiCfg[u32Index].stAttrRoiArea.bAbsQp;
    pstVencRoiCfg->stRect.u32Height = pstChnRes->astRoiCfg[u32Index].stAttrRoiArea.stRect.u32H;
    pstVencRoiCfg->stRect.u32Width = pstChnRes->astRoiCfg[u32Index].stAttrRoiArea.stRect.u32W;
    pstVencRoiCfg->stRect.u32Left = pstChnRes->astRoiCfg[u32Index].stAttrRoiArea.stRect.u32X;
    pstVencRoiCfg->stRect.u32Top = pstChnRes->astRoiCfg[u32Index].stAttrRoiArea.stRect.u32Y;

exit:
    CamOsRtMutexUnlock(&pstChnRes->stRtMutexLock);
    DBG_EXIT(18284, "dev%u chn%u u32Index:%u bEnable:%u bAbsQp:%u s32Qp:%d stRect:(%u %u %u %u) s32Ret:0x%x\n", VeDev, VeChn,
             pstVencRoiCfg->u32Index, pstVencRoiCfg->bEnable, pstVencRoiCfg->bAbsQp, pstVencRoiCfg->s32Qp,
             pstVencRoiCfg->stRect.u32Left, pstVencRoiCfg->stRect.u32Top, pstVencRoiCfg->stRect.u32Width,
             pstVencRoiCfg->stRect.u32Height, s32Ret);
    return s32Ret;
}

MI_S32 MI_VENC_IMPL_SetSmartVideoCoding(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn, MI_VENC_SmartVideoCoding_t *pstSmartVideoCoding)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_VENC_IMPL_ChnRes_t *pstChnRes = NULL;
    MHAL_VENC_RoiCfg_t *pstMhalRoi;
    MI_PHY phyAddr = 0;
    char szBufName[32] = {0};
    MI_U32 u32PicWidth = 0, u32PicHeight = 0;
    MI_U32 u32MaxSize;
    mi_venc_Dev_e eDevType;
    MI_VENC_IMPL_DevRes_t *pstDevRes;
    int i;

    VENC_CHECK_CHN_PTR(18304, VeDev, VeChn, pstSmartVideoCoding);
    DBG_ENTER(18306, "dev%u chn%u bEnable:%u u32RectCount%u)\n", VeDev, VeChn, pstSmartVideoCoding->bEnable,
              pstSmartVideoCoding->u32RectCount);

    pstChnRes = _MI_VENC_IMPL_GetChnResHandle(VeDev, VeChn);
    if (!pstChnRes || !pstChnRes->bCreate)
    {
        DBG_WRN(18312, "dev%u chn%u is not created.\n", VeDev, VeChn);
        return MI_ERR_VENC_UNEXIST;
    }

    CamOsRtMutexLock(&pstChnRes->stRtMutexLock);

    if (!pstSmartVideoCoding->bEnable && pstSmartVideoCoding->u32RectCount > 16)
    {
        pstSmartVideoCoding->u32RectCount = 0;
    }

    if (pstSmartVideoCoding->bEnable && (pstSmartVideoCoding->u32RectCount < 1 || pstSmartVideoCoding->u32RectCount > 16))
    {
        DBG_ERR(18322, "dev%u chn%u wrong index:%u\n", VeDev, VeChn, pstSmartVideoCoding->u32RectCount);
        s32Ret = MI_ERR_VENC_ILLEGAL_PARAM;
        goto exit;
    }

    pstDevRes = pstChnRes->pstDevRes;
    if (!pstDevRes)
    {
        DBG_ERR(18330, "dev%u chn%u dev is NULL\n", VeDev, VeChn);
        s32Ret = MI_ERR_VENC_NOTREADY;
        goto exit;
    }

    eDevType = _MI_VENC_IMPL_MappingModType(pstChnRes->stChnAttr.stVeAttr.eType);
    if (eDevType == E_MI_VENC_DEV_MAX)
    {
        DBG_ERR(18338, "dev%u chn%u dev type error.\n", VeDev, VeChn);
        s32Ret = MI_ERR_VENC_ILLEGAL_PARAM;
        goto exit;
    }

    if (_MI_VENC_IMPL_GetResolution(&pstChnRes->stChnAttr, &u32PicWidth, &u32PicHeight) != MI_SUCCESS)
    {
        DBG_ERR(18346, "dev%u chn%u unable to get resolution\n", VeDev, VeChn);
        s32Ret = MI_ERR_VENC_ILLEGAL_PARAM;
        goto exit;
    }

    pstChnRes->u32RoiFlag = 1;
    pstChnRes->bSetRoi = TRUE;
    pstMhalRoi = &pstChnRes->astRoiCfg[0];
    MHAL_VENC_INIT_PARAM(MHAL_VENC_RoiCfg_t, *pstMhalRoi, 2);
    pstMhalRoi->eRoiMode = E_MHAL_VENC_ROI_MODE_SMARTVC;
    pstMhalRoi->stSmartVideoCoding.bEnable = pstSmartVideoCoding->bEnable;
    pstMhalRoi->stSmartVideoCoding.u8RectCount = pstSmartVideoCoding->bEnable ? pstSmartVideoCoding->u32RectCount : 0;
    pstMhalRoi->stSmartVideoCoding.u8StrengthI = pstSmartVideoCoding->u8StrengthI;
    pstMhalRoi->stSmartVideoCoding.u8StrengthP = pstSmartVideoCoding->u8StrengthP;

    for (i = 0; i < pstSmartVideoCoding->u32RectCount; i++)
    {
        MI_VENC_Rect_t *pstRect = &pstSmartVideoCoding->stRect[i];
        MHAL_VENC_Rect_t *pstMhalRect = &pstMhalRoi->stSmartVideoCoding.stRect[i];

        if (pstRect->u32Left > u32PicWidth || pstRect->u32Top > u32PicHeight
            || pstRect->u32Left + pstRect->u32Width > u32PicWidth || pstRect->u32Top + pstRect->u32Height > u32PicHeight)
        {
            DBG_ERR(18371, "dev%u chn%u Smartvc(x:%u, y:%u, w:%u, h:%u) out range of picture resolution(%ux%u)\n", VeDev,
                    VeChn, pstRect->u32Left, pstRect->u32Top, pstRect->u32Width, pstRect->u32Height, u32PicWidth,
                    u32PicHeight);
            s32Ret = MI_ERR_VENC_ILLEGAL_PARAM;
            goto exit;
        }

        if (pstChnRes->stChnAttr.stVeAttr.eType == E_MI_VENC_MODTYPE_H264E)
        {
            pstMhalRect->u32X = pstRect->u32Left & ~15;
            pstMhalRect->u32Y = pstRect->u32Top & ~15;
            pstMhalRect->u32W = (pstRect->u32Left + pstRect->u32Width + 15 - pstMhalRect->u32X) & ~15;
            pstMhalRect->u32H = (pstRect->u32Top + pstRect->u32Height + 15 - pstMhalRect->u32Y) & ~15;
        }
        else if (pstChnRes->stChnAttr.stVeAttr.eType == E_MI_VENC_MODTYPE_H265E)
        {
            pstMhalRect->u32X = pstRect->u32Left & ~63;
            pstMhalRect->u32Y = pstRect->u32Top & ~63;
            pstMhalRect->u32W = (pstRect->u32Left + pstRect->u32Width + 63 - pstMhalRect->u32X) & ~63;
            pstMhalRect->u32H = (pstRect->u32Top + pstRect->u32Height + 63 - pstMhalRect->u32Y) & ~63;
        }
        else
        {
            DBG_ERR(18394, "dev%u chn%u unsupported type:%u\n", VeDev, VeChn, pstChnRes->stChnAttr.stVeAttr.eType);
            s32Ret = MI_ERR_VENC_NOT_SUPPORT;
            goto exit;
        }
    }

    if (pstSmartVideoCoding->bEnable && !pstChnRes->stCustMap[0].phyAddr)
    {
        u32MaxSize = (pstChnRes->eDevType == E_MI_VENC_DEV_H264)
                         ? ((*pstChnRes->stCtx.pu32MaxW + 15) >> 4) * ((*pstChnRes->stCtx.pu32MaxH + 15) >> 4)
                         : ((pstChnRes->eDevType == E_MI_VENC_DEV_H265)
                                ? ((*pstChnRes->stCtx.pu32MaxW + 63) >> 6) * ((*pstChnRes->stCtx.pu32MaxH + 63) >> 6) * 4
                                : 0);
        if (u32MaxSize == 0)
        {
            DBG_ERR(18406, "dev%u chn%u type[%d] Get cust map size error\n", VeDev, VeChn, pstChnRes->eDevType);
            s32Ret = MI_ERR_VENC_ILLEGAL_PARAM;
            goto exit;
        }

        CamOsSnprintf(szBufName, sizeof(szBufName), "venc-map-%d-%d", pstChnRes->u32ChnId, 0);
        s32Ret = mi_sys_PrivateDevChnHeapAlloc(pstChnRes->pstDevRes->hMiDev, VeChn, NULL, (MI_U8 *)szBufName, u32MaxSize,
                                               &phyAddr, FALSE);
        if (s32Ret == MI_SUCCESS)
        {
            pstChnRes->stCustMap[0].phyAddr = phyAddr;
            pstChnRes->stCustMap[0].pVirAddr = mi_sys_Vmap(phyAddr, u32MaxSize, TRUE);
            if (!pstChnRes->stCustMap[0].pVirAddr)
            {
                DBG_ERR(18418, "dev%u chn%u Vmap cust map failed\n", VeDev, VeChn);
                mi_sys_PrivateDevChnHeapFree(pstChnRes->pstDevRes->hMiDev, VeChn, phyAddr);
                pstChnRes->stCustMap[0].phyAddr = 0;
                s32Ret = MI_ERR_VENC_NOMEM;
                goto exit;
            }
            pstChnRes->stCustMap[0].bAvailable = TRUE;
            CamOsAtomicSet(&pstChnRes->stCustMap[0].u32RefCnt, 0);
            memset(pstChnRes->stCustMap[0].pVirAddr, 0x20, u32MaxSize);
        }
        else
        {
            DBG_ERR(18424, "dev%u chn%u AllocChnHeap err:0x%x\n", VeDev, VeChn, s32Ret);
            s32Ret = MI_ERR_VENC_ILLEGAL_PARAM;
            goto exit;
        }

        pstChnRes->bSetCusMap = TRUE;
        CamOsRtMutexUnlock(&pstChnRes->stRtMutexLock);
        CamOsConditionTimedWait(&pstChnRes->CustMapWaitqueue, !pstChnRes->bSetCusMap, 100);
        CamOsRtMutexLock(&pstChnRes->stRtMutexLock);
    }

exit:
    CamOsRtMutexUnlock(&pstChnRes->stRtMutexLock);
    DBG_EXIT(18439, "dev%u chn%u s32Ret:0x%x\n", VeDev, VeChn, s32Ret);
    return s32Ret;
}

MI_S32 MI_VENC_IMPL_GetSmartVideoCoding(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn, MI_VENC_SmartVideoCoding_t *pstSmartVideoCoding)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_VENC_IMPL_ChnRes_t *pstChnRes = NULL;
    MHAL_VENC_RoiCfg_t stVencRoiCfg;
    int i;

    DBG_ENTER(18450, "dev%u chn%u\n", VeDev, VeChn);
    VENC_CHECK_CHN_PTR(18452, VeDev, VeChn, pstSmartVideoCoding);

    pstChnRes = _MI_VENC_IMPL_GetChnResHandle(VeDev, VeChn);
    if (!pstChnRes || !pstChnRes->bCreate)
    {
        DBG_WRN(18457, "dev%u chn%u is not created.\n", VeDev, VeChn);
        return MI_ERR_VENC_UNEXIST;
    }

    CamOsRtMutexLock(&pstChnRes->stRtMutexLock);
    s32Ret = _MI_VENC_IMPL_GetRoiCfg(pstChnRes, E_MHAL_VENC_ROI_MODE_SMARTVC, &stVencRoiCfg);
    if (s32Ret != MI_SUCCESS)
    {
        DBG_ERR(18466, "dev%u chn%u get RoiCfg err:0x%x\n", VeDev, VeChn, s32Ret);
        goto exit;
    }

    pstSmartVideoCoding->bEnable = stVencRoiCfg.stSmartVideoCoding.bEnable;
    pstSmartVideoCoding->u32RectCount = stVencRoiCfg.stSmartVideoCoding.u8RectCount;
    pstSmartVideoCoding->u8StrengthI = stVencRoiCfg.stSmartVideoCoding.u8StrengthI;
    pstSmartVideoCoding->u8StrengthP = stVencRoiCfg.stSmartVideoCoding.u8StrengthP;
    for (i = 0; i < stVencRoiCfg.stSmartVideoCoding.u8RectCount; i++)
    {
        pstSmartVideoCoding->stRect[i].u32Left = stVencRoiCfg.stSmartVideoCoding.stRect[i].u32X;
        pstSmartVideoCoding->stRect[i].u32Top = stVencRoiCfg.stSmartVideoCoding.stRect[i].u32Y;
        pstSmartVideoCoding->stRect[i].u32Width = stVencRoiCfg.stSmartVideoCoding.stRect[i].u32W;
        pstSmartVideoCoding->stRect[i].u32Height = stVencRoiCfg.stSmartVideoCoding.stRect[i].u32H;
    }

exit:
    CamOsRtMutexUnlock(&pstChnRes->stRtMutexLock);
    DBG_EXIT(18483, "dev%u chn%u bEnable:%u u32RectCount:%u s32Ret:0x%x\n", VeDev, VeChn, pstSmartVideoCoding->bEnable,
             pstSmartVideoCoding->u32RectCount, s32Ret);
    return s32Ret;
}

MI_S32 MI_VENC_IMPL_SetRoiBgFrameRate(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn, MI_VENC_RoiBgFrameRate_t *pstRoiBgFrmRate)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_VENC_IMPL_ChnRes_t *pstChnRes = NULL;
    MHAL_VENC_RoiCfg_t stVencRoiCfg;
    MHAL_VENC_IDX eMhalIndex;

    VENC_CHECK_CHN_PTR(18495, VeDev, VeChn, pstRoiBgFrmRate);

    DBG_ENTER(18497, "dev%u chn%u s32SrcFrmRate:%d s32DstFrmRate:%d\n", VeDev, VeChn, pstRoiBgFrmRate->s32SrcFrmRate,
              pstRoiBgFrmRate->s32DstFrmRate);

    pstChnRes = _MI_VENC_IMPL_GetChnResHandle(VeDev, VeChn);
    if (!pstChnRes || !pstChnRes->bCreate)
    {
        DBG_WRN(18503, "dev%u chn%u is not created.\n", VeDev, VeChn);
        return MI_ERR_VENC_UNEXIST;
    }

    CamOsRtMutexLock(&pstChnRes->stRtMutexLock);

    s32Ret = _MI_VENC_IMPL_GetRoiCfg(pstChnRes, E_MHAL_VENC_ROI_MODE_BGFPS, &stVencRoiCfg);
    if (s32Ret != MI_SUCCESS)
    {
        DBG_ERR(18511, "dev%u chn%u get RoiCfg err:0x%x\n", VeDev, VeChn, s32Ret);
        goto exit;
    }

    if (!pstChnRes->bStart)
    {
        DBG_ERR(18517, "dev%u chn%u not start\n", VeDev, VeChn);
        s32Ret = MI_ERR_VENC_CHN_NOT_STARTED;
        goto exit;
    }

    if (pstChnRes->stChnAttr.stVeAttr.eType == E_MI_VENC_MODTYPE_H264E)
    {
        eMhalIndex = E_MHAL_VENC_264_ROI;
    }
    else if (pstChnRes->stChnAttr.stVeAttr.eType == E_MI_VENC_MODTYPE_H265E)
    {
        eMhalIndex = E_MHAL_VENC_265_ROI;
    }
    else
    {
        DBG_ERR(18532, "dev%u chn%u only H.264/H.265 are supported.\n", VeDev, VeChn);
        s32Ret = MI_ERR_VENC_NOT_PERM;
        goto exit;
    }

    stVencRoiCfg.RoiBgCtl.u32SrcFrmRate = pstRoiBgFrmRate->s32SrcFrmRate;
    stVencRoiCfg.RoiBgCtl.u32DstFrmRate = pstRoiBgFrmRate->s32DstFrmRate;
    s32Ret = _MI_VENC_IMPL_MhalVencSetParam(pstChnRes, eMhalIndex, &stVencRoiCfg);
    if (s32Ret != MI_SUCCESS)
    {
        DBG_ERR(18542, "dev%u chn%u set param err:0x%x.\n", VeDev, VeChn, s32Ret);
        s32Ret = MI_ERR_VENC_UNDEFINED;
    }

exit:
    CamOsRtMutexUnlock(&pstChnRes->stRtMutexLock);
    DBG_EXIT(18549, "dev%u chn%u s32Ret:0x%x\n", VeDev, VeChn, s32Ret);
    return s32Ret;
}

MI_S32 MI_VENC_IMPL_GetRoiBgFrameRate(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn, MI_VENC_RoiBgFrameRate_t *pstRoiBgFrmRate)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_VENC_IMPL_ChnRes_t *pstChnRes = NULL;
    MHAL_VENC_RoiCfg_t stVencRoiCfg;

    DBG_ENTER(18559, "dev%u chn%u\n", VeDev, VeChn);
    VENC_CHECK_CHN_PTR(18561, VeDev, VeChn, pstRoiBgFrmRate);

    pstChnRes = _MI_VENC_IMPL_GetChnResHandle(VeDev, VeChn);
    if (!pstChnRes || !pstChnRes->bCreate)
    {
        DBG_WRN(18566, "dev%u chn%u is not created.\n", VeDev, VeChn);
        return MI_ERR_VENC_UNEXIST;
    }

    CamOsRtMutexLock(&pstChnRes->stRtMutexLock);

    s32Ret = _MI_VENC_IMPL_GetRoiCfg(pstChnRes, E_MHAL_VENC_ROI_MODE_BGFPS, &stVencRoiCfg);
    if (s32Ret != MI_SUCCESS)
    {
        DBG_ERR(18574, "dev%u chn%u get RoiCfg err:0x%x\n", VeDev, VeChn, s32Ret);
        goto exit;
    }

    pstRoiBgFrmRate->s32SrcFrmRate = stVencRoiCfg.RoiBgCtl.u32SrcFrmRate;
    pstRoiBgFrmRate->s32DstFrmRate = stVencRoiCfg.RoiBgCtl.u32DstFrmRate;

exit:
    CamOsRtMutexUnlock(&pstChnRes->stRtMutexLock);
    DBG_EXIT(18583, "dev%u chn%u s32SrcFrmRate:%d s32DstFrmRate:%d s32Ret:0x%x\n", VeDev, VeChn, pstRoiBgFrmRate->s32SrcFrmRate,
             pstRoiBgFrmRate->s32DstFrmRate, s32Ret);
    return s32Ret;
}

MI_S32 MI_VENC_IMPL_SetH264SliceSplit(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn, MI_VENC_ParamH264SliceSplit_t *pstSliceSplit)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_VENC_IMPL_ChnRes_t *pstChnRes = NULL;
    MHAL_VENC_ParamSplit_t stH264ParamSplit;

    VENC_CHECK_CHN_PTR(18595, VeDev, VeChn, pstSliceSplit);

    DBG_ENTER(18597, "dev%u chn%u bSplitEnable:%u u32SliceRowCount:%u\n", VeDev, VeChn, pstSliceSplit->bSplitEnable, pstSliceSplit->u32SliceRowCount);

    pstChnRes = _MI_VENC_IMPL_GetChnResHandle(VeDev, VeChn);
    if (!pstChnRes || !pstChnRes->bCreate)
    {
        DBG_WRN(18603, "dev%u chn%u is not created.\n", VeDev, VeChn);
        return MI_ERR_VENC_UNEXIST;
    }

    if ((pstChnRes->pstDevRes->u32RingChnBitmap & (1 << pstChnRes->u32ChnId)) && TRUE == pstSliceSplit->bSplitEnable
        && !pstChnRes->stCtx.bByFrame)
    {
        DBG_WRN(18609, "dev%u chn%u is ringmode, can not set SplitEnable! u32RingChnBitmap:0x%x\n", VeDev, VeChn,
                pstChnRes->pstDevRes->u32RingChnBitmap);
        return MI_ERR_VENC_NOT_SUPPORT;
    }

    CamOsRtMutexLock(&pstChnRes->stRtMutexLock);

    MHAL_VENC_INIT_PARAM(MHAL_VENC_ParamSplit_t, stH264ParamSplit, 2);
    stH264ParamSplit.bSplitEnable = pstSliceSplit->bSplitEnable;
    stH264ParamSplit.u32SliceRowCount = pstSliceSplit->u32SliceRowCount;
    stH264ParamSplit.bSliceIrqEnable = !pstChnRes->stCtx.bByFrame;
    s32Ret = _MI_VENC_IMPL_MhalVencSetParam(pstChnRes, E_MHAL_VENC_264_I_SPLIT_CTL, &stH264ParamSplit);
    if (s32Ret != MI_SUCCESS)
    {
        DBG_ERR(18624, "dev%u chn%u set param err:0x%x.\n", VeDev, VeChn, s32Ret);
        s32Ret = MI_ERR_VENC_UNDEFINED;
    }
    else
    {
        pstChnRes->stSplit = stH264ParamSplit;
        pstChnRes->bSetSlice = TRUE;
    }
    CamOsRtMutexUnlock(&pstChnRes->stRtMutexLock);
    DBG_EXIT(18634, "dev%u chn%u s32Ret:0x%x\n", VeDev, VeChn, s32Ret);
    return s32Ret;
}


MI_S32 MI_VENC_IMPL_GetH264SliceSplit(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn, MI_VENC_ParamH264SliceSplit_t *pstSliceSplit)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_VENC_IMPL_ChnRes_t *pstChnRes = NULL;
    MHAL_VENC_ParamSplit_t stH264ParamSplit;

    DBG_ENTER(18645, "dev%u chn%u\n", VeDev, VeChn);
    VENC_CHECK_CHN_PTR(18647, VeDev, VeChn, pstSliceSplit);

    pstChnRes = _MI_VENC_IMPL_GetChnResHandle(VeDev, VeChn);
    if (!pstChnRes || !pstChnRes->bCreate)
    {
        DBG_WRN(18652, "dev%u chn%u is not created.\n", VeDev, VeChn);
        return MI_ERR_VENC_UNEXIST;
    }

    CamOsRtMutexLock(&pstChnRes->stRtMutexLock);

    MHAL_VENC_INIT_PARAM(MHAL_VENC_ParamSplit_t, stH264ParamSplit, 2);
    s32Ret = _MI_VENC_IMPL_MhalVencGetParam(pstChnRes, E_MHAL_VENC_264_I_SPLIT_CTL, &stH264ParamSplit);
    if (s32Ret != MI_SUCCESS)
    {
        DBG_ERR(18662, "dev%u chn%u get param err:0x%x.\n", VeDev, VeChn, s32Ret);
        s32Ret = MI_ERR_VENC_UNDEFINED;
    }
    else
    {
        pstSliceSplit->bSplitEnable = stH264ParamSplit.bSplitEnable;
        pstSliceSplit->u32SliceRowCount = stH264ParamSplit.u32SliceRowCount;
        pstChnRes->stSplit.bSplitEnable = pstSliceSplit->bSplitEnable;
    }
    CamOsRtMutexUnlock(&pstChnRes->stRtMutexLock);
    DBG_EXIT(18673, "dev%u chn%u bSplitEnable:%u u32SliceRowCount:%u s32Ret:0x%x\n", VeDev, VeChn, pstSliceSplit->bSplitEnable,
             pstSliceSplit->u32SliceRowCount, s32Ret);
    return s32Ret;
}

inline MI_S32 MI_VENC_IMPL_SetH264InterPred(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn, MI_VENC_ParamH264InterPred_t *pstH264InterPred)
{
    return MI_ERR_VENC_NOT_SUPPORT;
}

MI_S32 MI_VENC_IMPL_GetH264InterPred(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn, MI_VENC_ParamH264InterPred_t *pstH264InterPred)
{
    return MI_ERR_VENC_NOT_SUPPORT;
}

MI_S32 MI_VENC_IMPL_SetH264IntraPred(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn, MI_VENC_ParamH264IntraPred_t *pstH264IntraPred)
{
    return MI_ERR_VENC_NOT_SUPPORT;
}

MI_S32 MI_VENC_IMPL_GetH264IntraPred(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn, MI_VENC_ParamH264IntraPred_t *pstH264IntraPred)
{
    return MI_ERR_VENC_NOT_SUPPORT;
}

MI_S32 MI_VENC_IMPL_SetH264Trans(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn, MI_VENC_ParamH264Trans_t *pstH264Trans)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MHAL_VENC_ParamH264Trans_t stH264Trans;
    MI_VENC_IMPL_ChnRes_t *pstChnRes = NULL;

    VENC_CHECK_CHN_PTR(18913, VeDev, VeChn, pstH264Trans);

    DBG_ENTER(18914, "dev%u chn%u u32IntraTransMode:%u u32InterTransMode:%u s32ChromaQpIndexOffset:%d\n", VeDev, VeChn,
              pstH264Trans->u32IntraTransMode, pstH264Trans->u32InterTransMode, pstH264Trans->s32ChromaQpIndexOffset);

    pstChnRes = _MI_VENC_IMPL_GetChnResHandle(VeDev, VeChn);
    if (!pstChnRes || !pstChnRes->bCreate)
    {
        DBG_WRN(18921, "dev%u chn%u is not created.\n", VeDev, VeChn);
        return MI_ERR_VENC_UNEXIST;
    }

    CamOsRtMutexLock(&pstChnRes->stRtMutexLock);
    MHAL_VENC_INIT_PARAM(MHAL_VENC_ParamH264Trans_t, stH264Trans, 1);
    stH264Trans.u32IntraTransMode = pstH264Trans->u32IntraTransMode;
    stH264Trans.u32InterTransMode = pstH264Trans->u32InterTransMode;
    stH264Trans.s32ChromaQpIndexOffset = pstH264Trans->s32ChromaQpIndexOffset;
    s32Ret = _MI_VENC_IMPL_MhalVencSetParam(pstChnRes, E_MHAL_VENC_264_TRANS, &stH264Trans);
    if (s32Ret != MI_SUCCESS)
    {
        DBG_ERR(18936, "dev%u chn%u set param err:0x%x.\n", VeDev, VeChn, s32Ret);
        s32Ret = MI_ERR_VENC_UNDEFINED;
    }
    CamOsRtMutexUnlock(&pstChnRes->stRtMutexLock);

    DBG_EXIT(18943, "dev%u chn%u s32Ret:0x%x\n", VeDev, VeChn, s32Ret);
    return s32Ret;
}

MI_S32 MI_VENC_IMPL_GetH264Trans(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn, MI_VENC_ParamH264Trans_t *pstH264Trans)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MHAL_VENC_ParamH264Trans_t stH264Trans;
    MI_VENC_IMPL_ChnRes_t *pstChnRes = NULL;

    VENC_CHECK_CHN_PTR(18953, VeDev, VeChn, pstH264Trans);

    DBG_ENTER(18954, "dev%u chn%u\n", VeDev, VeChn);

    pstChnRes = _MI_VENC_IMPL_GetChnResHandle(VeDev, VeChn);
    if (!pstChnRes || !pstChnRes->bCreate)
    {
        DBG_WRN(18959, "dev%u chn%u is not created.\n", VeDev, VeChn);
        return MI_ERR_VENC_UNEXIST;
    }

    CamOsRtMutexLock(&pstChnRes->stRtMutexLock);
    MHAL_VENC_INIT_PARAM(MHAL_VENC_ParamH264Trans_t, stH264Trans, 1);
    s32Ret = _MI_VENC_IMPL_MhalVencGetParam(pstChnRes, E_MHAL_VENC_264_TRANS, &stH264Trans);
    if (s32Ret != MI_SUCCESS)
    {
        DBG_ERR(18969, "dev%u chn%u get param err:0x%x.\n", VeDev, VeChn, s32Ret);
        s32Ret = MI_ERR_VENC_UNDEFINED;
    }
    else
    {
        pstH264Trans->u32IntraTransMode = stH264Trans.u32IntraTransMode;
        pstH264Trans->u32InterTransMode = stH264Trans.u32InterTransMode;
        pstH264Trans->s32ChromaQpIndexOffset = stH264Trans.s32ChromaQpIndexOffset;
    }
    CamOsRtMutexUnlock(&pstChnRes->stRtMutexLock);

    DBG_EXIT(18980, "dev%u chn%u u32IntraTransMode:%u u32InterTransMode:%u s32ChromaQpIndexOffset:%d s32Ret:0x%x\n", VeDev, VeChn,
             pstH264Trans->u32IntraTransMode, pstH264Trans->u32InterTransMode, pstH264Trans->s32ChromaQpIndexOffset,
             s32Ret);
    return s32Ret;
}

MI_S32 MI_VENC_IMPL_SetH264Entropy(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn, MI_VENC_ParamH264Entropy_t *pstH264EntropyEnc)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MHAL_VENC_ParamH264Entropy_t stH264Entropy;
    MI_VENC_IMPL_ChnRes_t *pstChnRes = NULL;

    VENC_CHECK_CHN_PTR(18992, VeDev, VeChn, pstH264EntropyEnc);

    DBG_ENTER(18993, "dev%u chn%u u32EntropyEncModeI:%u u32EntropyEncModeP:%u\n", VeDev, VeChn,
              pstH264EntropyEnc->u32EntropyEncModeI, pstH264EntropyEnc->u32EntropyEncModeP);

    pstChnRes = _MI_VENC_IMPL_GetChnResHandle(VeDev, VeChn);
    if (!pstChnRes || !pstChnRes->bCreate)
    {
        DBG_WRN(18999, "dev%u chn%u is not created.\n", VeDev, VeChn);
        return MI_ERR_VENC_UNEXIST;
    }

    CamOsRtMutexLock(&pstChnRes->stRtMutexLock);
    MHAL_VENC_INIT_PARAM(MHAL_VENC_ParamH264Entropy_t, stH264Entropy, 1);
    stH264Entropy.u32EntropyEncModeI = pstH264EntropyEnc->u32EntropyEncModeI;
    stH264Entropy.u32EntropyEncModeP = pstH264EntropyEnc->u32EntropyEncModeP;
    s32Ret = _MI_VENC_IMPL_MhalVencSetParam(pstChnRes, E_MHAL_VENC_264_ENTROPY, &stH264Entropy);
    if (s32Ret != MI_SUCCESS)
    {
        DBG_ERR(19012, "dev%u chn%u set param err:0x%x.\n", VeDev, VeChn, s32Ret);
        s32Ret = MI_ERR_VENC_UNDEFINED;
    }
    CamOsRtMutexUnlock(&pstChnRes->stRtMutexLock);

    DBG_EXIT(19019, "dev%u chn%u s32Ret:0x%x\n", VeDev, VeChn, s32Ret);
    return s32Ret;
}

MI_S32 MI_VENC_IMPL_GetH264Entropy(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn, MI_VENC_ParamH264Entropy_t *pstH264EntropyEnc)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MHAL_VENC_ParamH264Entropy_t stH264Entropy;
    MI_VENC_IMPL_ChnRes_t *pstChnRes = NULL;

    VENC_CHECK_CHN_PTR(19029, VeDev, VeChn, pstH264EntropyEnc);

    DBG_ENTER(19030, "dev%u chn%u\n", VeDev, VeChn);

    pstChnRes = _MI_VENC_IMPL_GetChnResHandle(VeDev, VeChn);
    if (!pstChnRes || !pstChnRes->bCreate)
    {
        DBG_WRN(19035, "dev%u chn%u is not created.\n", VeDev, VeChn);
        return MI_ERR_VENC_UNEXIST;
    }

    CamOsRtMutexLock(&pstChnRes->stRtMutexLock);
    MHAL_VENC_INIT_PARAM(MHAL_VENC_ParamH264Entropy_t, stH264Entropy, 1);
    s32Ret = _MI_VENC_IMPL_MhalVencGetParam(pstChnRes, E_MHAL_VENC_264_ENTROPY, &stH264Entropy);
    if (s32Ret != MI_SUCCESS)
    {
        DBG_ERR(19045, "dev%u chn%u get param err:0x%x.\n", VeDev, VeChn, s32Ret);
        s32Ret = MI_ERR_VENC_UNDEFINED;
    }
    else
    {
        pstH264EntropyEnc->u32EntropyEncModeI = stH264Entropy.u32EntropyEncModeI;
        pstH264EntropyEnc->u32EntropyEncModeP = stH264Entropy.u32EntropyEncModeP;
    }
    CamOsRtMutexUnlock(&pstChnRes->stRtMutexLock);

    DBG_EXIT(19055, "dev%u chn%u u32EntropyEncModeI:%u u32EntropyEncModeP:%u\n", VeDev, VeChn, pstH264EntropyEnc->u32EntropyEncModeI,
             pstH264EntropyEnc->u32EntropyEncModeP);
    return s32Ret;
}

MI_S32 MI_VENC_IMPL_SetH264Dblk(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn, MI_VENC_ParamH264Dblk_t *pstH264Dblk)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MHAL_VENC_ParamH264Dblk_t stH264Dblk;
    MI_VENC_IMPL_ChnRes_t *pstChnRes = NULL;

    VENC_CHECK_CHN_PTR(19066, VeDev, VeChn, pstH264Dblk);

    DBG_ENTER(19067, "dev%u chn%u disable_deblocking_filter_idc:%u slice_alpha_c0_offset_div2:%u slice_beta_offset_div2:%u\n", VeDev,
              VeChn, pstH264Dblk->disable_deblocking_filter_idc, pstH264Dblk->slice_alpha_c0_offset_div2,
              pstH264Dblk->slice_beta_offset_div2);

    pstChnRes = _MI_VENC_IMPL_GetChnResHandle(VeDev, VeChn);
    if (!pstChnRes || !pstChnRes->bCreate)
    {
        DBG_WRN(19076, "dev%u chn%u is not created.\n", VeDev, VeChn);
        return MI_ERR_VENC_UNEXIST;
    }

    CamOsRtMutexLock(&pstChnRes->stRtMutexLock);
    MHAL_VENC_INIT_PARAM(MHAL_VENC_ParamH264Dblk_t, stH264Dblk, 1);
    stH264Dblk.disable_deblocking_filter_idc = pstH264Dblk->disable_deblocking_filter_idc;
    stH264Dblk.slice_alpha_c0_offset_div2 = pstH264Dblk->slice_alpha_c0_offset_div2;
    stH264Dblk.slice_beta_offset_div2 = pstH264Dblk->slice_beta_offset_div2;
    s32Ret = _MI_VENC_IMPL_MhalVencSetParam(pstChnRes, E_MHAL_VENC_264_DBLK, &stH264Dblk);
    if (s32Ret != MI_SUCCESS)
    {
        DBG_ERR(19091, "dev%u chn%u set param err:0x%x.\n", VeDev, VeChn, s32Ret);
        s32Ret = MI_ERR_VENC_UNDEFINED;
    }
    CamOsRtMutexUnlock(&pstChnRes->stRtMutexLock);

    DBG_EXIT(19098, "dev%u chn%u s32Ret:0x%x\n", VeDev, VeChn, s32Ret);
    return s32Ret;
}

MI_S32 MI_VENC_IMPL_GetH264Dblk(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn, MI_VENC_ParamH264Dblk_t *pstH264Dblk)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MHAL_VENC_ParamH264Dblk_t stH264Dblk;
    MI_VENC_IMPL_ChnRes_t *pstChnRes = NULL;

    VENC_CHECK_CHN_PTR(19108, VeDev, VeChn, pstH264Dblk);

    DBG_ENTER(19109, "dev%u chn%u\n", VeDev, VeChn);

    pstChnRes = _MI_VENC_IMPL_GetChnResHandle(VeDev, VeChn);
    if (!pstChnRes || !pstChnRes->bCreate)
    {
        DBG_WRN(19114, "dev%u chn%u is not created.\n", VeDev, VeChn);
        return MI_ERR_VENC_UNEXIST;
    }

    CamOsRtMutexLock(&pstChnRes->stRtMutexLock);
    MHAL_VENC_INIT_PARAM(MHAL_VENC_ParamH264Dblk_t, stH264Dblk, 1);
    s32Ret = _MI_VENC_IMPL_MhalVencGetParam(pstChnRes, E_MHAL_VENC_264_DBLK, &stH264Dblk);
    if (s32Ret != MI_SUCCESS)
    {
        DBG_ERR(19124, "dev%u chn%u get param err:0x%x.\n", VeDev, VeChn, s32Ret);
        s32Ret = MI_ERR_VENC_UNDEFINED;
    }
    else
    {
        pstH264Dblk->disable_deblocking_filter_idc = stH264Dblk.disable_deblocking_filter_idc;
        pstH264Dblk->slice_alpha_c0_offset_div2 = stH264Dblk.slice_alpha_c0_offset_div2;
        pstH264Dblk->slice_beta_offset_div2 = stH264Dblk.slice_beta_offset_div2;
    }
    CamOsRtMutexUnlock(&pstChnRes->stRtMutexLock);

    DBG_EXIT(19135, "dev%u chn%u disable_deblocking_filter_idc:%u slice_alpha_c0_offset_div2:%u slice_beta_offset_div2:%u s32Ret:0x%x\n", VeDev,
             VeChn, pstH264Dblk->disable_deblocking_filter_idc, pstH264Dblk->slice_alpha_c0_offset_div2,
             pstH264Dblk->slice_beta_offset_div2, s32Ret);
    return s32Ret;
}

MI_S32 MI_VENC_IMPL_SetH264Vui(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn, MI_VENC_ParamH264Vui_t *pstH264Vui)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MHAL_VENC_ParamH264Vui_t *pstParamH264Vui = NULL;
    MI_VENC_IMPL_ChnRes_t *pstChnRes = NULL;

    VENC_CHECK_CHN_PTR(19149, VeDev, VeChn, pstH264Vui);

    DBG_ENTER(19150, "dev%u chn%u stVuiAspectRatio:(%u %u %u %u %u %u) stVuiTimeInfo:(%u %u %u %u) stVuiVideoSignal:(%u %u %u %u %u %u %u)\n", VeDev,
              VeChn, pstH264Vui->stVuiAspectRatio.u8AspectRatioInfoPresentFlag,
              pstH264Vui->stVuiAspectRatio.u8AspectRatioIdc, pstH264Vui->stVuiAspectRatio.u8OverscanInfoPresentFlag,
              pstH264Vui->stVuiAspectRatio.u8OverscanAppropriateFlag, pstH264Vui->stVuiAspectRatio.u16SarWidth,
              pstH264Vui->stVuiAspectRatio.u16SarHeight, pstH264Vui->stVuiTimeInfo.u8TimingInfoPresentFlag,
              pstH264Vui->stVuiTimeInfo.u8FixedFrameRateFlag, pstH264Vui->stVuiTimeInfo.u32NumUnitsInTick,
              pstH264Vui->stVuiTimeInfo.u32TimeScale, pstH264Vui->stVuiVideoSignal.u8VideoSignalTypePresentFlag,
              pstH264Vui->stVuiVideoSignal.u8VideoFormat, pstH264Vui->stVuiVideoSignal.u8VideoFullRangeFlag,
              pstH264Vui->stVuiVideoSignal.u8ColourDescriptionPresentFlag, pstH264Vui->stVuiVideoSignal.u8ColourPrimaries,
              pstH264Vui->stVuiVideoSignal.u8TransferCharacteristics, pstH264Vui->stVuiVideoSignal.u8MatrixCoefficients);

    pstChnRes = _MI_VENC_IMPL_GetChnResHandle(VeDev, VeChn);
    if (!pstChnRes || !pstChnRes->bCreate)
    {
        DBG_WRN(19166, "dev%u chn%u is not created.\n", VeDev, VeChn);
        return MI_ERR_VENC_UNEXIST;
    }

    CamOsRtMutexLock(&pstChnRes->stRtMutexLock);
    if (pstChnRes->stChnAttr.stVeAttr.eType != E_MI_VENC_MODTYPE_H264E)
    {
        DBG_ERR(19174, "dev%u chn%u wrong type:%u\n", VeDev, VeChn, pstChnRes->stChnAttr.stVeAttr.eType);
        s32Ret = MI_ERR_VENC_NOT_SUPPORT;
        goto EXIT;
    }

    pstParamH264Vui = &pstChnRes->stH264Vui;
    MHAL_VENC_INIT_PARAM(MHAL_VENC_ParamH264Vui_t, *pstParamH264Vui, 2);
    pstParamH264Vui->stVuiAspectRatio.u16SarHeight = pstH264Vui->stVuiAspectRatio.u16SarHeight;
    pstParamH264Vui->stVuiAspectRatio.u16SarWidth = pstH264Vui->stVuiAspectRatio.u16SarWidth;
    pstParamH264Vui->stVuiAspectRatio.u8AspectRatioIdc = pstH264Vui->stVuiAspectRatio.u8AspectRatioIdc;
    pstParamH264Vui->stVuiAspectRatio.u8AspectRatioInfoPresentFlag =
        pstH264Vui->stVuiAspectRatio.u8AspectRatioInfoPresentFlag;
    pstParamH264Vui->stVuiAspectRatio.u8OverscanAppropriateFlag = pstH264Vui->stVuiAspectRatio.u8OverscanAppropriateFlag;
    pstParamH264Vui->stVuiAspectRatio.u8OverscanInfoPresentFlag = pstH264Vui->stVuiAspectRatio.u8OverscanInfoPresentFlag;
    pstParamH264Vui->stVuiTimeInfo.u32NumUnitsInTick = pstH264Vui->stVuiTimeInfo.u32NumUnitsInTick;
    pstParamH264Vui->stVuiTimeInfo.u32TimeScale = pstH264Vui->stVuiTimeInfo.u32TimeScale;
    pstParamH264Vui->stVuiTimeInfo.u8FixedFrameRateFlag = pstH264Vui->stVuiTimeInfo.u8FixedFrameRateFlag;
    pstParamH264Vui->stVuiTimeInfo.u8TimingInfoPresentFlag = pstH264Vui->stVuiTimeInfo.u8TimingInfoPresentFlag;
    pstParamH264Vui->stVuiVideoSignal.u8VideoSignalTypePresentFlag =
        pstH264Vui->stVuiVideoSignal.u8VideoSignalTypePresentFlag;
    pstParamH264Vui->stVuiVideoSignal.u8VideoFormat = pstH264Vui->stVuiVideoSignal.u8VideoFormat;
    pstParamH264Vui->stVuiVideoSignal.u8VideoFullRangeFlag = pstH264Vui->stVuiVideoSignal.u8VideoFullRangeFlag;
    pstParamH264Vui->stVuiVideoSignal.u8ColourDescriptionPresentFlag =
        pstH264Vui->stVuiVideoSignal.u8ColourDescriptionPresentFlag;
    pstParamH264Vui->stVuiVideoSignal.u8ColourPrimaries = pstH264Vui->stVuiVideoSignal.u8ColourPrimaries;
    pstParamH264Vui->stVuiVideoSignal.u8TransferCharacteristics = pstH264Vui->stVuiVideoSignal.u8TransferCharacteristics;
    pstParamH264Vui->stVuiVideoSignal.u8MatrixCoefficients = pstH264Vui->stVuiVideoSignal.u8MatrixCoefficients;
    pstChnRes->bSetVui = TRUE;

    s32Ret = _MI_VENC_IMPL_SetVui(pstChnRes);
    if (s32Ret != MI_SUCCESS)
    {
        DBG_ERR(19212, "dev%u chn%u SetVui err:0x%x\n", VeDev, VeChn, s32Ret);
    }

EXIT:
    CamOsRtMutexUnlock(&pstChnRes->stRtMutexLock);
    DBG_EXIT(19216, "dev%u chn%u s32Ret:0x%x\n", VeDev, VeChn, s32Ret);
    return s32Ret;
}

MI_S32 MI_VENC_IMPL_GetH264Vui(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn, MI_VENC_ParamH264Vui_t *pstH264Vui)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MHAL_VENC_ParamH264Vui_t stH264Vui;
    MI_VENC_IMPL_ChnRes_t *pstChnRes = NULL;

    VENC_CHECK_CHN_PTR(19226, VeDev, VeChn, pstH264Vui);

    DBG_ENTER(19227, "dev%u chn%u\n", VeDev, VeChn);

    pstChnRes = _MI_VENC_IMPL_GetChnResHandle(VeDev, VeChn);
    if (!pstChnRes || !pstChnRes->bCreate)
    {
        DBG_WRN(19232, "dev%u chn%u is not created.\n", VeDev, VeChn);
        return MI_ERR_VENC_UNEXIST;
    }

    CamOsRtMutexLock(&pstChnRes->stRtMutexLock);
    MHAL_VENC_INIT_PARAM(MHAL_VENC_ParamH264Vui_t, stH264Vui, 2);
    s32Ret = _MI_VENC_IMPL_MhalVencGetParam(pstChnRes, E_MHAL_VENC_264_VUI, &stH264Vui);
    if (s32Ret != MI_SUCCESS)
    {
        DBG_ERR(19242, "dev%u chn%u get param err:0x%x.\n", VeDev, VeChn, s32Ret);
        s32Ret = MI_ERR_VENC_UNDEFINED;
    }
    else
    {
        pstH264Vui->stVuiAspectRatio.u8AspectRatioInfoPresentFlag = stH264Vui.stVuiAspectRatio.u8AspectRatioInfoPresentFlag;
        pstH264Vui->stVuiAspectRatio.u8AspectRatioIdc = stH264Vui.stVuiAspectRatio.u8AspectRatioIdc;
        pstH264Vui->stVuiAspectRatio.u8OverscanInfoPresentFlag = stH264Vui.stVuiAspectRatio.u8OverscanInfoPresentFlag;
        pstH264Vui->stVuiAspectRatio.u8OverscanAppropriateFlag = stH264Vui.stVuiAspectRatio.u8OverscanAppropriateFlag;
        pstH264Vui->stVuiAspectRatio.u16SarWidth = stH264Vui.stVuiAspectRatio.u16SarWidth;
        pstH264Vui->stVuiAspectRatio.u16SarHeight = stH264Vui.stVuiAspectRatio.u16SarHeight;
        pstH264Vui->stVuiTimeInfo.u8TimingInfoPresentFlag = stH264Vui.stVuiTimeInfo.u8TimingInfoPresentFlag;
        pstH264Vui->stVuiTimeInfo.u8FixedFrameRateFlag = stH264Vui.stVuiTimeInfo.u8FixedFrameRateFlag;
        pstH264Vui->stVuiTimeInfo.u32NumUnitsInTick = stH264Vui.stVuiTimeInfo.u32NumUnitsInTick;
        pstH264Vui->stVuiTimeInfo.u32TimeScale = stH264Vui.stVuiTimeInfo.u32TimeScale;
        pstH264Vui->stVuiVideoSignal.u8VideoSignalTypePresentFlag = stH264Vui.stVuiVideoSignal.u8VideoSignalTypePresentFlag;
        pstH264Vui->stVuiVideoSignal.u8VideoFormat = stH264Vui.stVuiVideoSignal.u8VideoFormat;
        pstH264Vui->stVuiVideoSignal.u8VideoFullRangeFlag = stH264Vui.stVuiVideoSignal.u8VideoFullRangeFlag;
        pstH264Vui->stVuiVideoSignal.u8ColourDescriptionPresentFlag =
            stH264Vui.stVuiVideoSignal.u8ColourDescriptionPresentFlag;
        pstH264Vui->stVuiVideoSignal.u8ColourPrimaries = stH264Vui.stVuiVideoSignal.u8ColourPrimaries;
        pstH264Vui->stVuiVideoSignal.u8TransferCharacteristics = stH264Vui.stVuiVideoSignal.u8TransferCharacteristics;
        pstH264Vui->stVuiVideoSignal.u8MatrixCoefficients = stH264Vui.stVuiVideoSignal.u8MatrixCoefficients;
    }
    CamOsRtMutexUnlock(&pstChnRes->stRtMutexLock);

    DBG_EXIT(
        19270,
        "dev%u chn%u stVuiAspectRatio:(%u %u %u %u %u %u) stVuiTimeInfo:(%u %u %u %u) stVuiVideoSignal:(%u %u %u %u %u %u %u) s32Ret:0x%x\n",
        VeDev, VeChn, pstH264Vui->stVuiAspectRatio.u8AspectRatioInfoPresentFlag, pstH264Vui->stVuiAspectRatio.u8AspectRatioIdc,
        pstH264Vui->stVuiAspectRatio.u8OverscanInfoPresentFlag, pstH264Vui->stVuiAspectRatio.u8OverscanAppropriateFlag,
        pstH264Vui->stVuiAspectRatio.u16SarWidth, pstH264Vui->stVuiAspectRatio.u16SarHeight,
        pstH264Vui->stVuiTimeInfo.u8TimingInfoPresentFlag, pstH264Vui->stVuiTimeInfo.u8FixedFrameRateFlag,
        pstH264Vui->stVuiTimeInfo.u32NumUnitsInTick, pstH264Vui->stVuiTimeInfo.u32TimeScale,
        pstH264Vui->stVuiVideoSignal.u8VideoSignalTypePresentFlag, pstH264Vui->stVuiVideoSignal.u8VideoFormat,
        pstH264Vui->stVuiVideoSignal.u8VideoFullRangeFlag, pstH264Vui->stVuiVideoSignal.u8ColourDescriptionPresentFlag,
        pstH264Vui->stVuiVideoSignal.u8ColourPrimaries, pstH264Vui->stVuiVideoSignal.u8TransferCharacteristics,
        pstH264Vui->stVuiVideoSignal.u8MatrixCoefficients, s32Ret);
    return s32Ret;
}


MI_S32 MI_VENC_IMPL_SetH265SliceSplit(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn, MI_VENC_ParamH265SliceSplit_t *pstSliceSplit)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MHAL_VENC_ParamSplit_t stH265ParamSplit;
    MI_VENC_IMPL_ChnRes_t *pstChnRes = NULL;

    VENC_CHECK_CHN_PTR(19293, VeDev, VeChn, pstSliceSplit);

    DBG_ENTER(19294, "dev%u chn%u bSplitEnable:%u u32SliceRowCount:%u\n", VeDev, VeChn, pstSliceSplit->bSplitEnable,
              pstSliceSplit->u32SliceRowCount);

    pstChnRes = _MI_VENC_IMPL_GetChnResHandle(VeDev, VeChn);
    if (!pstChnRes || !pstChnRes->bCreate)
    {
        DBG_WRN(19300, "dev%u chn%u is not created.\n", VeDev, VeChn);
        return MI_ERR_VENC_UNEXIST;
    }

    if ((pstChnRes->pstDevRes->u32RingChnBitmap & (1 << pstChnRes->u32ChnId)) && TRUE == pstSliceSplit->bSplitEnable
        && !pstChnRes->stCtx.bByFrame)
    {
        DBG_WRN(19306, "dev%u chn%u is ringmode, can not set SplitEnable! u32RingChnBitmap:0x%x\n", VeDev, VeChn,
                pstChnRes->pstDevRes->u32RingChnBitmap);
        return MI_ERR_VENC_NOT_SUPPORT;
    }

    CamOsRtMutexLock(&pstChnRes->stRtMutexLock);
    MHAL_VENC_INIT_PARAM(MHAL_VENC_ParamSplit_t, stH265ParamSplit, 2);
    stH265ParamSplit.bSplitEnable = pstSliceSplit->bSplitEnable;
    stH265ParamSplit.u32SliceRowCount = pstSliceSplit->u32SliceRowCount;
    stH265ParamSplit.bSliceIrqEnable = pstChnRes->stCtx.bByFrame ? FALSE : TRUE;
    s32Ret = _MI_VENC_IMPL_MhalVencSetParam(pstChnRes, E_MHAL_VENC_265_I_SPLIT_CTL, &stH265ParamSplit);
    if (s32Ret != MI_SUCCESS)
    {
        DBG_ERR(19321, "dev%u chn%u set param err:0x%x.\n", VeDev, VeChn, s32Ret);
        s32Ret = MI_ERR_VENC_UNDEFINED;
    }
    else
    {
        pstChnRes->stSplit = stH265ParamSplit;
        pstChnRes->bSetSlice = TRUE;
    }
    CamOsRtMutexUnlock(&pstChnRes->stRtMutexLock);

    DBG_EXIT(19331, "dev%u chn%u s32Ret:0x%x\n", VeDev, VeChn, s32Ret);
    return s32Ret;
}


MI_S32 MI_VENC_IMPL_GetH265SliceSplit(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn, MI_VENC_ParamH265SliceSplit_t *pstSliceSplit)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MHAL_VENC_ParamSplit_t stH265ParamSplit;
    MI_VENC_IMPL_ChnRes_t *pstChnRes = NULL;

    VENC_CHECK_CHN_PTR(19342, VeDev, VeChn, pstSliceSplit);

    DBG_ENTER(19343, "dev%u chn%u\n", VeDev, VeChn);

    pstChnRes = _MI_VENC_IMPL_GetChnResHandle(VeDev, VeChn);
    if (!pstChnRes || !pstChnRes->bCreate)
    {
        DBG_WRN(19348, "dev%u chn%u is not created.\n", VeDev, VeChn);
        return MI_ERR_VENC_UNEXIST;
    }

    CamOsRtMutexLock(&pstChnRes->stRtMutexLock);
    MHAL_VENC_INIT_PARAM(MHAL_VENC_ParamSplit_t, stH265ParamSplit, 2);
    s32Ret = _MI_VENC_IMPL_MhalVencGetParam(pstChnRes, E_MHAL_VENC_265_I_SPLIT_CTL, &stH265ParamSplit);
    if (s32Ret != MI_SUCCESS)
    {
        DBG_ERR(19358, "dev%u chn%u get param err:0x%x.\n", VeDev, VeChn, s32Ret);
        s32Ret = MI_ERR_VENC_UNDEFINED;
    }
    else
    {
        pstSliceSplit->bSplitEnable = stH265ParamSplit.bSplitEnable;
        pstSliceSplit->u32SliceRowCount = stH265ParamSplit.u32SliceRowCount;
        pstChnRes->stSplit.bSplitEnable = pstSliceSplit->bSplitEnable;
    }
    CamOsRtMutexUnlock(&pstChnRes->stRtMutexLock);

    DBG_EXIT(19369, "dev%u chn%u bSplitEnable:%u u32SliceRowCount:%u s32Ret:0x%x\n", VeDev, VeChn, pstSliceSplit->bSplitEnable,
             pstSliceSplit->u32SliceRowCount, s32Ret);
    return s32Ret;
}

MI_S32 MI_VENC_IMPL_SetH265InterPred(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn, MI_VENC_ParamH265InterPred_t *pstH265InterPred)
{
    return MI_ERR_VENC_NOT_SUPPORT;
}

MI_S32 MI_VENC_IMPL_GetH265InterPred(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn, MI_VENC_ParamH265InterPred_t *pstH265InterPred)
{
    return MI_ERR_VENC_NOT_SUPPORT;
}

MI_S32 MI_VENC_IMPL_SetH265IntraPred(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn, MI_VENC_ParamH265IntraPred_t *pstH265IntraPred)
{
    return MI_ERR_VENC_NOT_SUPPORT;
}

MI_S32 MI_VENC_IMPL_GetH265IntraPred(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn, MI_VENC_ParamH265IntraPred_t *pstH265IntraPred)
{
    return MI_ERR_VENC_NOT_SUPPORT;
}

MI_S32 MI_VENC_IMPL_SetH265Trans(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn, MI_VENC_ParamH265Trans_t *pstH265Trans)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MHAL_VENC_ParamH265Trans_t stH265Trans;
    MI_VENC_IMPL_ChnRes_t *pstChnRes = NULL;

    VENC_CHECK_CHN_PTR(19621, VeDev, VeChn, pstH265Trans);

    DBG_ENTER(19622, "dev%u chn%u u32IntraTransMode:%u u32InterTransMode:%u s32ChromaQpIndexOffset:%u\n", VeDev, VeChn,
              pstH265Trans->u32IntraTransMode, pstH265Trans->u32InterTransMode, pstH265Trans->s32ChromaQpIndexOffset);

    pstChnRes = _MI_VENC_IMPL_GetChnResHandle(VeDev, VeChn);
    if (!pstChnRes || !pstChnRes->bCreate)
    {
        DBG_WRN(19629, "dev%u chn%u is not created.\n", VeDev, VeChn);
        return MI_ERR_VENC_UNEXIST;
    }

    CamOsRtMutexLock(&pstChnRes->stRtMutexLock);
    MHAL_VENC_INIT_PARAM(MHAL_VENC_ParamH265Trans_t, stH265Trans, 1);
    stH265Trans.u32IntraTransMode = pstH265Trans->u32IntraTransMode;
    stH265Trans.u32InterTransMode = pstH265Trans->u32InterTransMode;
    stH265Trans.s32ChromaQpIndexOffset = pstH265Trans->s32ChromaQpIndexOffset;
    stH265Trans.s32CbQpOffset = stH265Trans.s32ChromaQpIndexOffset;
    stH265Trans.s32CrQpOffset = stH265Trans.s32ChromaQpIndexOffset;
    s32Ret = _MI_VENC_IMPL_MhalVencSetParam(pstChnRes, E_MHAL_VENC_265_TRANS, &stH265Trans);
    if (s32Ret != MI_SUCCESS)
    {
        DBG_ERR(19645, "dev%u chn%u set param err:0x%x.\n", VeDev, VeChn, s32Ret);
        s32Ret = MI_ERR_VENC_UNDEFINED;
    }
    CamOsRtMutexUnlock(&pstChnRes->stRtMutexLock);

    DBG_EXIT(19652, "dev%u chn%u s32Ret:0x%x\n", VeDev, VeChn, s32Ret);
    return s32Ret;
}

MI_S32 MI_VENC_IMPL_GetH265Trans(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn, MI_VENC_ParamH265Trans_t *pstH265Trans)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MHAL_VENC_ParamH265Trans_t stH265Trans;
    MI_VENC_IMPL_ChnRes_t *pstChnRes = NULL;

    VENC_CHECK_CHN_PTR(19662, VeDev, VeChn, pstH265Trans);

    DBG_ENTER(19663, "dev%u chn%u\n", VeDev, VeChn);

    pstChnRes = _MI_VENC_IMPL_GetChnResHandle(VeDev, VeChn);
    if (!pstChnRes || !pstChnRes->bCreate)
    {
        DBG_WRN(19668, "dev%u chn%u is not created.\n", VeDev, VeChn);
        return MI_ERR_VENC_UNEXIST;
    }

    CamOsRtMutexLock(&pstChnRes->stRtMutexLock);
    MHAL_VENC_INIT_PARAM(MHAL_VENC_ParamH265Trans_t, stH265Trans, 1);
    s32Ret = _MI_VENC_IMPL_MhalVencGetParam(pstChnRes, E_MHAL_VENC_265_TRANS, &stH265Trans);
    if (s32Ret != MI_SUCCESS)
    {
        DBG_ERR(19678, "dev%u chn%u get param err:0x%x.\n", VeDev, VeChn, s32Ret);
        s32Ret = MI_ERR_VENC_UNDEFINED;
    }
    else
    {
        pstH265Trans->u32IntraTransMode = stH265Trans.u32IntraTransMode;
        pstH265Trans->u32InterTransMode = stH265Trans.u32InterTransMode;
        pstH265Trans->s32ChromaQpIndexOffset = stH265Trans.s32CbQpOffset;
    }
    CamOsRtMutexUnlock(&pstChnRes->stRtMutexLock);

    DBG_EXIT(19689, "dev%u chn%u u32IntraTransMode:%u u32InterTransMode:%u s32ChromaQpIndexOffset:%u s32Ret:0x%x\n", VeDev, VeChn,
             pstH265Trans->u32IntraTransMode, pstH265Trans->u32InterTransMode, pstH265Trans->s32ChromaQpIndexOffset,
             s32Ret);
    return s32Ret;
}

MI_S32 MI_VENC_IMPL_SetH265Dblk(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn, MI_VENC_ParamH265Dblk_t *pstH265Dblk)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MHAL_VENC_ParamH265Dblk_t stH265Dblk;
    MI_VENC_IMPL_ChnRes_t *pstChnRes = NULL;

    VENC_CHECK_CHN_PTR(19701, VeDev, VeChn, pstH265Dblk);

    DBG_ENTER(19702, "dev%u chn%u disable_deblocking_filter_idc:%u slice_tc_offset_div2:%u slice_beta_offset_div2:%u\n", VeDev,
              VeChn, pstH265Dblk->disable_deblocking_filter_idc, pstH265Dblk->slice_tc_offset_div2,
              pstH265Dblk->slice_beta_offset_div2);

    pstChnRes = _MI_VENC_IMPL_GetChnResHandle(VeDev, VeChn);
    if (!pstChnRes || !pstChnRes->bCreate)
    {
        DBG_WRN(19709, "dev%u chn%u is not created.\n", VeDev, VeChn);
        return MI_ERR_VENC_UNEXIST;
    }

    CamOsRtMutexLock(&pstChnRes->stRtMutexLock);
    MHAL_VENC_INIT_PARAM(MHAL_VENC_ParamH265Dblk_t, stH265Dblk, 1);
    stH265Dblk.disable_deblocking_filter_idc = pstH265Dblk->disable_deblocking_filter_idc;
    stH265Dblk.slice_tc_offset_div2 = pstH265Dblk->slice_tc_offset_div2;
    stH265Dblk.slice_beta_offset_div2 = pstH265Dblk->slice_beta_offset_div2;
    s32Ret = _MI_VENC_IMPL_MhalVencSetParam(pstChnRes, E_MHAL_VENC_265_DBLK, &stH265Dblk);
    if (s32Ret != MI_SUCCESS)
    {
        DBG_ERR(19724, "dev%u chn%u set param err:0x%x.\n", VeDev, VeChn, s32Ret);
        s32Ret = MI_ERR_VENC_UNDEFINED;
    }
    CamOsRtMutexUnlock(&pstChnRes->stRtMutexLock);

    DBG_EXIT(19731, "dev%u chn%u s32Ret:0x%x\n", VeDev, VeChn, s32Ret);
    return s32Ret;
}

MI_S32 MI_VENC_IMPL_GetH265Dblk(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn, MI_VENC_ParamH265Dblk_t *pstH265Dblk)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MHAL_VENC_ParamH265Dblk_t stH265Dblk;
    MI_VENC_IMPL_ChnRes_t *pstChnRes = NULL;

    VENC_CHECK_CHN_PTR(19741, VeDev, VeChn, pstH265Dblk);

    DBG_ENTER(19742, "dev%u chn%u\n", VeDev, VeChn);

    pstChnRes = _MI_VENC_IMPL_GetChnResHandle(VeDev, VeChn);
    if (!pstChnRes || !pstChnRes->bCreate)
    {
        DBG_WRN(19747, "dev%u chn%u is not created.\n", VeDev, VeChn);
        return MI_ERR_VENC_UNEXIST;
    }

    CamOsRtMutexLock(&pstChnRes->stRtMutexLock);
    MHAL_VENC_INIT_PARAM(MHAL_VENC_ParamH265Dblk_t, stH265Dblk, 1);
    s32Ret = _MI_VENC_IMPL_MhalVencGetParam(pstChnRes, E_MHAL_VENC_265_DBLK, &stH265Dblk);
    if (s32Ret != MI_SUCCESS)
    {
        DBG_ERR(19757, "dev%u chn%u get param err:0x%x.\n", VeDev, VeChn, s32Ret);
        s32Ret = MI_ERR_VENC_UNDEFINED;
    }
    else
    {
        pstH265Dblk->disable_deblocking_filter_idc = stH265Dblk.disable_deblocking_filter_idc;
        pstH265Dblk->slice_tc_offset_div2 = stH265Dblk.slice_tc_offset_div2;
        pstH265Dblk->slice_beta_offset_div2 = stH265Dblk.slice_beta_offset_div2;
    }
    CamOsRtMutexUnlock(&pstChnRes->stRtMutexLock);

    DBG_EXIT(19768, "dev%u chn%u disable_deblocking_filter_idc:%u slice_tc_offset_div2:%u slice_beta_offset_div2:%u s32Ret:0x%x\n", VeDev,
             VeChn, pstH265Dblk->disable_deblocking_filter_idc, pstH265Dblk->slice_tc_offset_div2,
             pstH265Dblk->slice_beta_offset_div2, s32Ret);
    return s32Ret;
}

MI_S32 MI_VENC_IMPL_SetH265Vui(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn, MI_VENC_ParamH265Vui_t *pstH265Vui)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MHAL_VENC_ParamH265Vui_t *pstParamH265Vui = NULL;
    MI_VENC_IMPL_ChnRes_t *pstChnRes = NULL;

    VENC_CHECK_CHN_PTR(19782, VeDev, VeChn, pstH265Vui);

    DBG_ENTER(19783, "dev%u chn%u stVuiAspectRatio:(%u %u %u %u %u %u) stVuiTimeInfo:(%u %u %u) stVuiVideoSignal:(%u %u %u %u %u %u %u)\n", VeDev,
              VeChn, pstH265Vui->stVuiAspectRatio.u8AspectRatioInfoPresentFlag,
              pstH265Vui->stVuiAspectRatio.u8AspectRatioIdc, pstH265Vui->stVuiAspectRatio.u8OverscanInfoPresentFlag,
              pstH265Vui->stVuiAspectRatio.u8OverscanAppropriateFlag, pstH265Vui->stVuiAspectRatio.u16SarWidth,
              pstH265Vui->stVuiAspectRatio.u16SarHeight, pstH265Vui->stVuiTimeInfo.u8TimingInfoPresentFlag,
              pstH265Vui->stVuiTimeInfo.u32NumUnitsInTick, pstH265Vui->stVuiTimeInfo.u32TimeScale,
              pstH265Vui->stVuiVideoSignal.u8VideoSignalTypePresentFlag, pstH265Vui->stVuiVideoSignal.u8VideoFormat,
              pstH265Vui->stVuiVideoSignal.u8VideoFullRangeFlag, pstH265Vui->stVuiVideoSignal.u8ColourDescriptionPresentFlag,
              pstH265Vui->stVuiVideoSignal.u8ColourPrimaries, pstH265Vui->stVuiVideoSignal.u8TransferCharacteristics,
              pstH265Vui->stVuiVideoSignal.u8MatrixCoefficients);

    pstChnRes = _MI_VENC_IMPL_GetChnResHandle(VeDev, VeChn);
    if (!pstChnRes || !pstChnRes->bCreate)
    {
        DBG_WRN(19799, "dev%u chn%u is not created.\n", VeDev, VeChn);
        return MI_ERR_VENC_UNEXIST;
    }

    CamOsRtMutexLock(&pstChnRes->stRtMutexLock);
    if (pstChnRes->stChnAttr.stVeAttr.eType != E_MI_VENC_MODTYPE_H265E)
    {
        DBG_ERR(19807, "dev%u chn%u wrong type:%u\n", VeDev, VeChn, pstChnRes->stChnAttr.stVeAttr.eType);
        s32Ret = MI_ERR_VENC_NOT_SUPPORT;
        goto EXIT;
    }

    pstParamH265Vui = &pstChnRes->stH265Vui;
    MHAL_VENC_INIT_PARAM(MHAL_VENC_ParamH265Vui_t, *pstParamH265Vui, 1);
    pstParamH265Vui->stVuiAspectRatio.u16SarHeight = pstH265Vui->stVuiAspectRatio.u16SarHeight;
    pstParamH265Vui->stVuiAspectRatio.u16SarWidth = pstH265Vui->stVuiAspectRatio.u16SarWidth;
    pstParamH265Vui->stVuiAspectRatio.u8AspectRatioInfoPresentFlag =
        pstH265Vui->stVuiAspectRatio.u8AspectRatioInfoPresentFlag;
    pstParamH265Vui->stVuiAspectRatio.u8AspectRatioIdc = pstH265Vui->stVuiAspectRatio.u8AspectRatioIdc;
    pstParamH265Vui->stVuiAspectRatio.u8OverscanInfoPresentFlag = pstH265Vui->stVuiAspectRatio.u8OverscanInfoPresentFlag;
    pstParamH265Vui->stVuiAspectRatio.u8OverscanAppropriateFlag = pstH265Vui->stVuiAspectRatio.u8OverscanAppropriateFlag;
    pstParamH265Vui->stVuiTimeInfo.u8TimingInfoPresentFlag = pstH265Vui->stVuiTimeInfo.u8TimingInfoPresentFlag;
    pstParamH265Vui->stVuiTimeInfo.u32NumUnitsInTick = pstH265Vui->stVuiTimeInfo.u32NumUnitsInTick;
    pstParamH265Vui->stVuiTimeInfo.u32TimeScale = pstH265Vui->stVuiTimeInfo.u32TimeScale;
    pstParamH265Vui->stVuiVideoSignal.u8VideoSignalTypePresentFlag =
        pstH265Vui->stVuiVideoSignal.u8VideoSignalTypePresentFlag;
    pstParamH265Vui->stVuiVideoSignal.u8VideoFormat = pstH265Vui->stVuiVideoSignal.u8VideoFormat;
    pstParamH265Vui->stVuiVideoSignal.u8VideoFullRangeFlag = pstH265Vui->stVuiVideoSignal.u8VideoFullRangeFlag;
    pstParamH265Vui->stVuiVideoSignal.u8ColourDescriptionPresentFlag =
        pstH265Vui->stVuiVideoSignal.u8ColourDescriptionPresentFlag;
    pstParamH265Vui->stVuiVideoSignal.u8ColourPrimaries = pstH265Vui->stVuiVideoSignal.u8ColourPrimaries;
    pstParamH265Vui->stVuiVideoSignal.u8TransferCharacteristics = pstH265Vui->stVuiVideoSignal.u8TransferCharacteristics;
    pstParamH265Vui->stVuiVideoSignal.u8MatrixCoefficients = pstH265Vui->stVuiVideoSignal.u8MatrixCoefficients;
    pstChnRes->bSetVui = TRUE;

    s32Ret = _MI_VENC_IMPL_SetVui(pstChnRes);
    if (s32Ret != MI_SUCCESS)
    {
        DBG_ERR(19844, "dev%u chn%u SetVui err:0x%x\n", VeDev, VeChn, s32Ret);
    }

EXIT:
    CamOsRtMutexUnlock(&pstChnRes->stRtMutexLock);
    DBG_EXIT(19848, "dev%u chn%u s32Ret:0x%x\n", VeDev, VeChn, s32Ret);
    return s32Ret;
}

MI_S32 MI_VENC_IMPL_GetH265Vui(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn, MI_VENC_ParamH265Vui_t *pstH265Vui)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MHAL_VENC_ParamH265Vui_t stH265Vui;
    MI_VENC_IMPL_ChnRes_t *pstChnRes = NULL;

    VENC_CHECK_CHN_PTR(19858, VeDev, VeChn, pstH265Vui);

    DBG_ENTER(19859, "dev%u chn%u\n", VeDev, VeChn);

    pstChnRes = _MI_VENC_IMPL_GetChnResHandle(VeDev, VeChn);
    if (!pstChnRes || !pstChnRes->bCreate)
    {
        DBG_WRN(19864, "dev%u chn%u is not created.\n", VeDev, VeChn);
        return MI_ERR_VENC_UNEXIST;
    }

    CamOsRtMutexLock(&pstChnRes->stRtMutexLock);
    MHAL_VENC_INIT_PARAM(MHAL_VENC_ParamH265Vui_t, stH265Vui, 1);
    s32Ret = _MI_VENC_IMPL_MhalVencGetParam(pstChnRes, E_MHAL_VENC_265_VUI, &stH265Vui);
    if (s32Ret != MI_SUCCESS)
    {
        DBG_ERR(19874, "dev%u chn%u get param err:0x%x.\n", VeDev, VeChn, s32Ret);
        s32Ret = MI_ERR_VENC_UNDEFINED;
    }
    else
    {
        pstH265Vui->stVuiAspectRatio.u8AspectRatioInfoPresentFlag = stH265Vui.stVuiAspectRatio.u8AspectRatioInfoPresentFlag;
        pstH265Vui->stVuiAspectRatio.u8AspectRatioIdc = stH265Vui.stVuiAspectRatio.u8AspectRatioIdc;
        pstH265Vui->stVuiAspectRatio.u8OverscanInfoPresentFlag = stH265Vui.stVuiAspectRatio.u8OverscanInfoPresentFlag;
        pstH265Vui->stVuiAspectRatio.u8OverscanAppropriateFlag = stH265Vui.stVuiAspectRatio.u8OverscanAppropriateFlag;
        pstH265Vui->stVuiAspectRatio.u16SarWidth = stH265Vui.stVuiAspectRatio.u16SarWidth;
        pstH265Vui->stVuiAspectRatio.u16SarHeight = stH265Vui.stVuiAspectRatio.u16SarHeight;
        pstH265Vui->stVuiTimeInfo.u8TimingInfoPresentFlag = stH265Vui.stVuiTimeInfo.u8TimingInfoPresentFlag;
        pstH265Vui->stVuiTimeInfo.u32NumUnitsInTick = stH265Vui.stVuiTimeInfo.u32NumUnitsInTick;
        pstH265Vui->stVuiTimeInfo.u32TimeScale = stH265Vui.stVuiTimeInfo.u32TimeScale;
        pstH265Vui->stVuiVideoSignal.u8VideoSignalTypePresentFlag = stH265Vui.stVuiVideoSignal.u8VideoSignalTypePresentFlag;
        pstH265Vui->stVuiVideoSignal.u8VideoFormat = stH265Vui.stVuiVideoSignal.u8VideoFormat;
        pstH265Vui->stVuiVideoSignal.u8VideoFullRangeFlag = stH265Vui.stVuiVideoSignal.u8VideoFullRangeFlag;
        pstH265Vui->stVuiVideoSignal.u8ColourDescriptionPresentFlag =
            stH265Vui.stVuiVideoSignal.u8ColourDescriptionPresentFlag;
        pstH265Vui->stVuiVideoSignal.u8ColourPrimaries = stH265Vui.stVuiVideoSignal.u8ColourPrimaries;
        pstH265Vui->stVuiVideoSignal.u8TransferCharacteristics = stH265Vui.stVuiVideoSignal.u8TransferCharacteristics;
        pstH265Vui->stVuiVideoSignal.u8MatrixCoefficients = stH265Vui.stVuiVideoSignal.u8MatrixCoefficients;
    }
    CamOsRtMutexUnlock(&pstChnRes->stRtMutexLock);

    DBG_EXIT(
        19901,
        "dev%u chn%u stVuiAspectRatio:(%u %u %u %u %u %u) stVuiTimeInfo:(%u %u %u) stVuiVideoSignal:(%u %u %u %u %u %u %u) s32Ret:0x%x\n",
        VeDev, VeChn, pstH265Vui->stVuiAspectRatio.u8AspectRatioInfoPresentFlag, pstH265Vui->stVuiAspectRatio.u8AspectRatioIdc,
        pstH265Vui->stVuiAspectRatio.u8OverscanInfoPresentFlag, pstH265Vui->stVuiAspectRatio.u8OverscanAppropriateFlag,
        pstH265Vui->stVuiAspectRatio.u16SarWidth, pstH265Vui->stVuiAspectRatio.u16SarHeight,
        pstH265Vui->stVuiTimeInfo.u8TimingInfoPresentFlag, pstH265Vui->stVuiTimeInfo.u32NumUnitsInTick,
        pstH265Vui->stVuiTimeInfo.u32TimeScale, pstH265Vui->stVuiVideoSignal.u8VideoSignalTypePresentFlag,
        pstH265Vui->stVuiVideoSignal.u8VideoFormat, pstH265Vui->stVuiVideoSignal.u8VideoFullRangeFlag,
        pstH265Vui->stVuiVideoSignal.u8ColourDescriptionPresentFlag, pstH265Vui->stVuiVideoSignal.u8ColourPrimaries,
        pstH265Vui->stVuiVideoSignal.u8TransferCharacteristics, pstH265Vui->stVuiVideoSignal.u8MatrixCoefficients,
        s32Ret);
    return s32Ret;
}


MI_S32 MI_VENC_IMPL_SetJpegParam(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn, MI_VENC_ParamJpeg_t *pstJpegParam)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_VENC_IMPL_ChnRes_t *pstChnRes = NULL;

    VENC_CHECK_CHN_PTR(19921, VeDev, VeChn, pstJpegParam);

    DBG_ENTER(19922, "dev%u chn%u u32Qfactor:%u u32McuPerEcs:%u\n", VeDev, VeChn, pstJpegParam->u32Qfactor,
              pstJpegParam->u32McuPerEcs);

    pstChnRes = _MI_VENC_IMPL_GetChnResHandle(VeDev, VeChn);
    if (!pstChnRes || !pstChnRes->bCreate)
    {
        DBG_WRN(19928, "dev%u chn%u is not created.\n", VeDev, VeChn);
        return MI_ERR_VENC_UNEXIST;
    }

    CamOsRtMutexLock(&pstChnRes->stRtMutexLock);
    if (pstChnRes->stChnAttr.stVeAttr.eType != E_MI_VENC_MODTYPE_JPEGE)
    {
        DBG_ERR(19936, "dev%u chn%u eType:%d not support SetJpegParam\n", VeDev, VeChn, pstChnRes->stChnAttr.stVeAttr.eType);
        s32Ret = MI_ERR_VENC_NOT_SUPPORT;
        goto EXIT;
    }

    memcpy(&pstChnRes->stJpegParam, pstJpegParam, sizeof(MI_VENC_ParamJpeg_t));
    pstChnRes->bSetJpegParam = TRUE;

EXIT:
    CamOsRtMutexUnlock(&pstChnRes->stRtMutexLock);
    DBG_EXIT(19946, "dev%u chn%u s32Ret:0x%x\n", VeDev, VeChn, s32Ret);
    return s32Ret;
}

MI_S32 MI_VENC_IMPL_GetJpegParam(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn, MI_VENC_ParamJpeg_t *pstJpegParam)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MHAL_VENC_RcInfo_t stRc;
    int i;
    MI_VENC_IMPL_ChnRes_t *pstChnRes = NULL;

    VENC_CHECK_CHN_PTR(19957, VeDev, VeChn, pstJpegParam);

    DBG_ENTER(19958, "dev%u chn%u\n", VeDev, VeChn);

    pstChnRes = _MI_VENC_IMPL_GetChnResHandle(VeDev, VeChn);
    if (!pstChnRes || !pstChnRes->bCreate)
    {
        DBG_WRN(19963, "dev%u chn%u is not created.\n", VeDev, VeChn);
        return MI_ERR_VENC_UNEXIST;
    }

    CamOsRtMutexLock(&pstChnRes->stRtMutexLock);
    MHAL_VENC_INIT_PARAM(MHAL_VENC_RcInfo_t, stRc, 3);
    s32Ret = _MI_VENC_IMPL_MhalVencGetParam(pstChnRes, E_MHAL_VENC_JPEG_RC, &stRc);
    if (s32Ret != MI_SUCCESS)
    {
        DBG_ERR(19973, "dev%u chn%u get param err:0x%x.\n", VeDev, VeChn, s32Ret);
        s32Ret = MI_ERR_VENC_UNDEFINED;
    }
    else if (stRc.eRcMode == E_MHAL_VENC_RC_MODE_JPEGFIXQP)
    {
        pstJpegParam->u32Qfactor = stRc.stAttrMJPGFixQp.u32Qfactor;
        pstJpegParam->u32McuPerEcs = 0;
        for (i = 0; i < 64; i++)
        {
            pstJpegParam->au8YQt[i] = stRc.stAttrMJPGFixQp.u8YQt[i];
            pstJpegParam->au8CbCrQt[i] = stRc.stAttrMJPGFixQp.u8CbCrQt[i];
        }
    }
    else if (stRc.eRcMode == E_MHAL_VENC_RC_MODE_JPEGCBR)
    {
        pstJpegParam->u32Qfactor = pstChnRes->stJpegParam.u32Qfactor ? pstChnRes->stJpegParam.u32Qfactor : 70;
        pstJpegParam->u32McuPerEcs = 0;
        for (i = 0; i < 64; i++)
        {
            pstJpegParam->au8YQt[i] = stRc.stAttrMJPGCbr.u8YQt[i];
            pstJpegParam->au8CbCrQt[i] = stRc.stAttrMJPGCbr.u8CbCrQt[i];
        }
    }
    else if (stRc.eRcMode == E_MHAL_VENC_RC_MODE_JPEGVBR)
    {
        pstJpegParam->u32Qfactor = pstChnRes->stJpegParam.u32Qfactor ? pstChnRes->stJpegParam.u32Qfactor : 70;
        pstJpegParam->u32McuPerEcs = 0;
        for (i = 0; i < 64; i++)
        {
            pstJpegParam->au8YQt[i] = stRc.stAttrMJPGVbr.u8YQt[i];
            pstJpegParam->au8CbCrQt[i] = stRc.stAttrMJPGVbr.u8CbCrQt[i];
        }
    }
    else
    {
        DBG_ERR(20013, "dev%u chn%u mhal eRcMode%d err\n", VeDev, VeChn, stRc.eRcMode);
        s32Ret = MI_ERR_VENC_UNDEFINED;
    }
    CamOsRtMutexUnlock(&pstChnRes->stRtMutexLock);

    DBG_EXIT(20019, "dev%u chn%u u32Qfactor:%u u32McuPerEcs:%u s32Ret:0x%x\n", VeDev, VeChn, pstJpegParam->u32Qfactor,
             pstJpegParam->u32McuPerEcs, s32Ret);
    return s32Ret;
}


MI_S32 MI_VENC_IMPL_SetRcParam(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn, MI_VENC_RcParam_t *pstRcParam)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_VENC_IMPL_ChnRes_t *pstChnRes = NULL;

    VENC_CHECK_CHN_PTR(20029, VeDev, VeChn, pstRcParam);

    DBG_ENTER(20030, "dev%u chn%u u32RowQpDelta:%u\n", VeDev, VeChn, pstRcParam->u32RowQpDelta);

    pstChnRes = _MI_VENC_IMPL_GetChnResHandle(VeDev, VeChn);
    if (!pstChnRes || !pstChnRes->bCreate)
    {
        DBG_WRN(20035, "dev%u chn%u is not created.\n", VeDev, VeChn);
        return MI_ERR_VENC_UNEXIST;
    }

    CamOsRtMutexLock(&pstChnRes->stRtMutexLock);
    if (pstChnRes->stChnAttr.stVeAttr.eType == E_MI_VENC_MODTYPE_H264E
        || pstChnRes->stChnAttr.stVeAttr.eType == E_MI_VENC_MODTYPE_H265E
        || pstChnRes->stChnAttr.stVeAttr.eType == E_MI_VENC_MODTYPE_JPEGE)
    {
        pstChnRes->stRcParam = *pstRcParam;
        pstChnRes->bSetRcParam = TRUE;
    }
    else
    {
        DBG_WRN(20045, "dev%u chn%u ModType:%d is not support SetRcParam\n", VeDev, VeChn,
                pstChnRes->stChnAttr.stVeAttr.eType);
        s32Ret = MI_ERR_VENC_NOT_SUPPORT;
    }
    CamOsRtMutexUnlock(&pstChnRes->stRtMutexLock);

    DBG_EXIT(20056, "dev%u chn%u s32Ret:0x%x\n", VeDev, VeChn, s32Ret);
    return s32Ret;
}

MI_S32 MI_VENC_IMPL_GetRcParam(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn, MI_VENC_RcParam_t *pstRcParam)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MHAL_VENC_ParamRcInfo_t stParamRcInfo;
    MHAL_VENC_RcInfo_t stRcInfo;
    MI_VENC_IMPL_ChnRes_t *pstChnRes = NULL;

    VENC_CHECK_CHN_PTR(20067, VeDev, VeChn, pstRcParam);

    DBG_ENTER(20068, "dev%u chn%u\n", VeDev, VeChn);

    pstChnRes = _MI_VENC_IMPL_GetChnResHandle(VeDev, VeChn);
    if (!pstChnRes || !pstChnRes->bCreate)
    {
        DBG_WRN(20073, "dev%u chn%u is not created.\n", VeDev, VeChn);
        return MI_ERR_VENC_UNEXIST;
    }

    CamOsRtMutexLock(&pstChnRes->stRtMutexLock);
    switch (pstChnRes->stChnAttr.stVeAttr.eType)
    {
        case E_MI_VENC_MODTYPE_H264E:
            MHAL_VENC_INIT_PARAM(MHAL_VENC_ParamRcInfo_t, stParamRcInfo, 1);
            switch (pstChnRes->stChnAttr.stRcAttr.eRcMode)
            {
                case E_MI_VENC_RC_MODE_H264CBR:
                    stParamRcInfo.eRcMode = E_MHAL_VENC_RC_PARAM_H264CBR;
                    break;
                case E_MI_VENC_RC_MODE_H264VBR:
                    stParamRcInfo.eRcMode = E_MHAL_VENC_RC_PARAM_H264VBR;
                    break;
                case E_MI_VENC_RC_MODE_H264AVBR:
                    stParamRcInfo.eRcMode = E_MHAL_VENC_RC_PARAM_H264AVBR;
                    break;
                default:
                    DBG_WRN(20099, "dev%u chn%u eType:%d RcMode:%d is not support GetRcParam\n", VeDev, VeChn,
                            pstChnRes->stChnAttr.stVeAttr.eType, pstChnRes->stChnAttr.stRcAttr.eRcMode);
                    s32Ret = MI_ERR_VENC_NOT_SUPPORT;
                    goto EXIT;
            }

            s32Ret = _MI_VENC_IMPL_MhalVencGetParam(pstChnRes, E_MHAL_VENC_264_RC_ADVANCE, &stParamRcInfo);
            if (s32Ret != MI_SUCCESS)
            {
                DBG_ERR(20108, "dev%u chn%u get param err:0x%x.\n", VeDev, VeChn, s32Ret);
                s32Ret = MI_ERR_VENC_UNDEFINED;
                goto EXIT;
            }

            switch (pstChnRes->stChnAttr.stRcAttr.eRcMode)
            {
                case E_MI_VENC_RC_MODE_H264CBR:
                    pstRcParam->stParamH264Cbr.u32MaxQp = stParamRcInfo.stParamH264Cbr.u32MaxQp;
                    pstRcParam->stParamH264Cbr.u32MinQp = stParamRcInfo.stParamH264Cbr.u32MinQp;
                    pstRcParam->stParamH264Cbr.s32IPQPDelta = stParamRcInfo.stParamH264Cbr.s32IPQPDelta;
                    pstRcParam->stParamH264Cbr.u32MaxIQp = stParamRcInfo.stParamH264Cbr.u32MaxIQp;
                    pstRcParam->stParamH264Cbr.u32MinIQp = stParamRcInfo.stParamH264Cbr.u32MinIQp;
                    pstRcParam->stParamH264Cbr.u32MaxIPProp = stParamRcInfo.stParamH264Cbr.u32MaxIPProp;
                        break;
                case E_MI_VENC_RC_MODE_H264VBR:
                    pstRcParam->stParamH264VBR.s32IPQPDelta = stParamRcInfo.stParamH264Vbr.s32IPQPDelta;
                    pstRcParam->stParamH264VBR.s32ChangePos = stParamRcInfo.stParamH264Vbr.s32ChangePos;
                    pstRcParam->stParamH264VBR.u32MaxIQp = stParamRcInfo.stParamH264Vbr.u32MaxIQP;
                    pstRcParam->stParamH264VBR.u32MinIQp = stParamRcInfo.stParamH264Vbr.u32MinIQP;
                    pstRcParam->stParamH264VBR.u32MaxIPProp = stParamRcInfo.stParamH264Vbr.u32MaxIPProp;
                        break;
                case E_MI_VENC_RC_MODE_H264AVBR:
                    pstRcParam->stParamH264Avbr.s32IPQPDelta = stParamRcInfo.stParamH264Avbr.s32IPQPDelta;
                    pstRcParam->stParamH264Avbr.s32ChangePos = stParamRcInfo.stParamH264Avbr.s32ChangePos;
                    pstRcParam->stParamH264Avbr.u32MaxIQp = stParamRcInfo.stParamH264Avbr.u32MaxIQP;
                    pstRcParam->stParamH264Avbr.u32MinIQp = stParamRcInfo.stParamH264Avbr.u32MinIQP;
                    pstRcParam->stParamH264Avbr.u32MaxIPProp = stParamRcInfo.stParamH264Avbr.u32MaxIPProp;
                    pstRcParam->stParamH264Avbr.u32MinStillPercent = stParamRcInfo.stParamH264Avbr.u32MinStillPercent;
                    pstRcParam->stParamH264Avbr.u32MaxISize = stParamRcInfo.stParamH264Avbr.u32MaxISize;
                    pstRcParam->stParamH264Avbr.u32MaxPSize = stParamRcInfo.stParamH264Avbr.u32MaxPSize;
                    pstRcParam->stParamH264Avbr.u32MaxStillQp = stParamRcInfo.stParamH264Avbr.u32MaxStillQp;
                    pstRcParam->stParamH264Avbr.u32MotionSensitivity = stParamRcInfo.stParamH264Avbr.u32MotionSensitivity;
                        break;
                default:
                    DBG_WRN(20146, "dev%u chn%u eType:%d Rc Mode:%d is not support GetRcParam\n", VeDev, VeChn,
                            pstChnRes->stChnAttr.stVeAttr.eType, pstChnRes->stChnAttr.stRcAttr.eRcMode);
                    s32Ret = MI_ERR_VENC_NOT_SUPPORT;
                    goto EXIT;
            }
            break;
        case E_MI_VENC_MODTYPE_H265E:
            MHAL_VENC_INIT_PARAM(MHAL_VENC_ParamRcInfo_t, stParamRcInfo, 1);
            switch (pstChnRes->stChnAttr.stRcAttr.eRcMode)
            {
                case E_MI_VENC_RC_MODE_H265CBR:
                    stParamRcInfo.eRcMode = E_MHAL_VENC_RC_PARAM_H265CBR;
                    break;
                case E_MI_VENC_RC_MODE_H265VBR:
                    stParamRcInfo.eRcMode = E_MHAL_VENC_RC_PARAM_H265VBR;
                    break;
                case E_MI_VENC_RC_MODE_H265AVBR:
                    stParamRcInfo.eRcMode = E_MHAL_VENC_RC_PARAM_H265AVBR;
                    break;
                default:
                    DBG_WRN(20172, "dev%u chn%u eType:%d RcMode:%d is not support GetRcParam\n", VeDev, VeChn,
                            pstChnRes->stChnAttr.stVeAttr.eType, pstChnRes->stChnAttr.stRcAttr.eRcMode);
                    s32Ret = MI_ERR_VENC_NOT_SUPPORT;
                    goto EXIT;
            }

            s32Ret = _MI_VENC_IMPL_MhalVencGetParam(pstChnRes, E_MHAL_VENC_265_RC_ADVANCE, &stParamRcInfo);
            if (s32Ret != MI_SUCCESS)
            {
                DBG_ERR(20181, "dev%u chn%u get param err:0x%x.\n", VeDev, VeChn, s32Ret);
                s32Ret = MI_ERR_VENC_UNDEFINED;
                goto EXIT;
            }

            switch (pstChnRes->stChnAttr.stRcAttr.eRcMode)
            {
                case E_MI_VENC_RC_MODE_H265CBR:
                    pstRcParam->stParamH265Cbr.u32MaxQp = stParamRcInfo.stParamH265Cbr.u32MaxQp;
                    pstRcParam->stParamH265Cbr.u32MinQp = stParamRcInfo.stParamH265Cbr.u32MinQp;
                    pstRcParam->stParamH265Cbr.s32IPQPDelta = stParamRcInfo.stParamH265Cbr.s32IPQPDelta;
                    pstRcParam->stParamH265Cbr.u32MaxIQp = stParamRcInfo.stParamH265Cbr.u32MaxIQp;
                    pstRcParam->stParamH265Cbr.u32MinIQp = stParamRcInfo.stParamH265Cbr.u32MinIQp;
                    pstRcParam->stParamH265Cbr.u32MaxIPProp = stParamRcInfo.stParamH265Cbr.u32MaxIPProp;
                        break;
                case E_MI_VENC_RC_MODE_H265VBR:
                    pstRcParam->stParamH265Vbr.s32IPQPDelta = stParamRcInfo.stParamH265Vbr.s32IPQPDelta;
                    pstRcParam->stParamH265Vbr.s32ChangePos = stParamRcInfo.stParamH265Vbr.s32ChangePos;
                    pstRcParam->stParamH265Vbr.u32MaxIQp = stParamRcInfo.stParamH265Vbr.u32MaxIQP;
                    pstRcParam->stParamH265Vbr.u32MinIQp = stParamRcInfo.stParamH265Vbr.u32MinIQP;
                    pstRcParam->stParamH265Vbr.u32MaxIPProp = stParamRcInfo.stParamH265Vbr.u32MaxIPProp;
                        break;
                case E_MI_VENC_RC_MODE_H265AVBR:
                    pstRcParam->stParamH265Avbr.s32IPQPDelta = stParamRcInfo.stParamH265Avbr.s32IPQPDelta;
                    pstRcParam->stParamH265Avbr.s32ChangePos = stParamRcInfo.stParamH265Avbr.s32ChangePos;
                    pstRcParam->stParamH265Avbr.u32MaxIQp = stParamRcInfo.stParamH265Avbr.u32MaxIQP;
                    pstRcParam->stParamH265Avbr.u32MinIQp = stParamRcInfo.stParamH265Avbr.u32MinIQP;
                    pstRcParam->stParamH265Avbr.u32MaxIPProp = stParamRcInfo.stParamH265Avbr.u32MaxIPProp;
                    pstRcParam->stParamH265Avbr.u32MinStillPercent = stParamRcInfo.stParamH265Avbr.u32MinStillPercent;
                    pstRcParam->stParamH265Avbr.u32MaxISize = stParamRcInfo.stParamH265Avbr.u32MaxISize;
                    pstRcParam->stParamH265Avbr.u32MaxPSize = stParamRcInfo.stParamH265Avbr.u32MaxPSize;
                    pstRcParam->stParamH265Avbr.u32MaxStillQp = stParamRcInfo.stParamH265Avbr.u32MaxStillQp;
                    pstRcParam->stParamH265Avbr.u32MotionSensitivity = stParamRcInfo.stParamH265Avbr.u32MotionSensitivity;
                        break;
                default:
                    DBG_WRN(20219, "dev%u chn%u eType:%d Rc Mode:%d is not support GetRcParam\n", VeDev, VeChn,
                            pstChnRes->stChnAttr.stVeAttr.eType, pstChnRes->stChnAttr.stRcAttr.eRcMode);
                    s32Ret = MI_ERR_VENC_NOT_SUPPORT;
                    goto EXIT;
            }
            break;
        case E_MI_VENC_MODTYPE_JPEGE:
            if (pstChnRes->stChnAttr.stRcAttr.eRcMode == E_MI_VENC_RC_MODE_MJPEGCBR)
            {
                MHAL_VENC_INIT_PARAM(MHAL_VENC_RcInfo_t, stRcInfo, 3);
                s32Ret = _MI_VENC_IMPL_MhalVencGetParam(pstChnRes, E_MHAL_VENC_JPEG_RC, &stRcInfo);
                if (s32Ret != MI_SUCCESS)
                {
                    DBG_ERR(20237, "dev%u chn%u get param err:0x%x.\n", VeDev, VeChn, s32Ret);
                    s32Ret = MI_ERR_VENC_UNDEFINED;
                    goto EXIT;
                }
                pstRcParam->stParamMjpegCbr.u32MaxQfactor = stRcInfo.stAttrMJPGCbr.u32MaxQfactor;
                pstRcParam->stParamMjpegCbr.u32MinQfactor = stRcInfo.stAttrMJPGCbr.u32MinQfactor;
            }
            else if (pstChnRes->stChnAttr.stRcAttr.eRcMode == E_MI_VENC_RC_MODE_MJPEGVBR)
            {
                MHAL_VENC_INIT_PARAM(MHAL_VENC_RcInfo_t, stRcInfo, 3);
                s32Ret = _MI_VENC_IMPL_MhalVencGetParam(pstChnRes, E_MHAL_VENC_JPEG_RC, &stRcInfo);
                if (s32Ret != MI_SUCCESS)
                {
                    DBG_ERR(20254, "dev%u chn%u get param err:0x%x.\n", VeDev, VeChn, s32Ret);
                    s32Ret = MI_ERR_VENC_UNDEFINED;
                    goto EXIT;
                }
                pstRcParam->stParamMjpegVbr.u32MaxQfactor = stRcInfo.stAttrMJPGVbr.u32MaxQfactor;
                pstRcParam->stParamMjpegVbr.u32MinQfactor = stRcInfo.stAttrMJPGVbr.u32MinQfactor;
                pstRcParam->stParamMjpegVbr.s32ChangePos = stRcInfo.stAttrMJPGVbr.s32ChangePos;
            }
            else
            {
                DBG_WRN(20266, "dev%u chn%u Rc Mode %d is not support\n", VeDev, VeChn, pstChnRes->stChnAttr.stRcAttr.eRcMode);
                s32Ret = MI_ERR_VENC_UNDEFINED;
                goto EXIT;
            }
            break;
        default:
            DBG_WRN(20273, "dev%u chn%u ModType:%d is not support GetRcParam\n", VeDev, VeChn,
                    pstChnRes->stChnAttr.stVeAttr.eType);
            s32Ret = MI_ERR_VENC_NOT_SUPPORT;
            break;
    }

EXIT:
    CamOsRtMutexUnlock(&pstChnRes->stRtMutexLock);
    DBG_EXIT(20281, "dev%u chn%u u32RowQpDelta:%u s32Ret:0x%x\n", VeDev, VeChn, pstRcParam->u32RowQpDelta, s32Ret);
    return s32Ret;
}


inline MI_S32 MI_VENC_IMPL_SetModParam(MI_VENC_ModParam_t *pstModParam)
{
    return MI_ERR_VENC_NOT_SUPPORT;
}

MI_S32 MI_VENC_IMPL_GetModParam(MI_VENC_ModParam_t *pstModParam)
{
    return MI_ERR_VENC_NOT_SUPPORT;
}

MI_S32 MI_VENC_IMPL_SetRefParam(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn, MI_VENC_ParamRef_t *pstRefParam)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_VENC_IMPL_ChnRes_t *pstChnRes = NULL;

    VENC_CHECK_CHN_PTR(20302, VeDev, VeChn, pstRefParam);

    DBG_ENTER(20303, "dev%u chn%u u32Base:%u u32Enhance:%u bEnablePred:%u\n", VeDev, VeChn, pstRefParam->u32Base,
              pstRefParam->u32Enhance, pstRefParam->bEnablePred);

    pstChnRes = _MI_VENC_IMPL_GetChnResHandle(VeDev, VeChn);
    if (!pstChnRes || !pstChnRes->bCreate)
    {
        DBG_WRN(20309, "dev%u chn%u is not created.\n", VeDev, VeChn);
        return MI_ERR_VENC_UNEXIST;
    }

    CamOsRtMutexLock(&pstChnRes->stRtMutexLock);
    if (pstChnRes->stChnAttr.stVeAttr.eType == E_MI_VENC_MODTYPE_H264E
        || pstChnRes->stChnAttr.stVeAttr.eType == E_MI_VENC_MODTYPE_H265E)
    {
        pstChnRes->stRefParam = *pstRefParam;
        pstChnRes->bSetRefParam = TRUE;
        pstChnRes->bSetConfig = TRUE;
    }
    else
    {
        DBG_ERR(20318, "dev%u chn%u wrong type:%u\n", VeDev, VeChn, pstChnRes->stChnAttr.stVeAttr.eType);
        s32Ret = MI_ERR_VENC_NOT_SUPPORT;
    }
    CamOsRtMutexUnlock(&pstChnRes->stRtMutexLock);

    DBG_EXIT(20329, "dev%u chn%u s32Ret:0x%x\n", VeDev, VeChn, s32Ret);
    return s32Ret;
}

MI_S32 MI_VENC_IMPL_GetRefParam(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn, MI_VENC_ParamRef_t *pstRefParam)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_VENC_IMPL_ChnRes_t *pstChnRes = NULL;

    VENC_CHECK_CHN_PTR(20338, VeDev, VeChn, pstRefParam);

    DBG_ENTER(20339, "dev%u chn%u\n", VeDev, VeChn);

    pstChnRes = _MI_VENC_IMPL_GetChnResHandle(VeDev, VeChn);
    if (!pstChnRes || !pstChnRes->bCreate)
    {
        DBG_WRN(20344, "dev%u chn%u is not created.\n", VeDev, VeChn);
        return MI_ERR_VENC_UNEXIST;
    }

    CamOsRtMutexLock(&pstChnRes->stRtMutexLock);
    if (pstChnRes->stChnAttr.stVeAttr.eType == E_MI_VENC_MODTYPE_H264E
        || pstChnRes->stChnAttr.stVeAttr.eType == E_MI_VENC_MODTYPE_H265E)
    {
        pstRefParam->u32Base = pstChnRes->stRefParam.u32Base;
        pstRefParam->u32Enhance = pstChnRes->stRefParam.u32Enhance;
        pstRefParam->bEnablePred = pstChnRes->stRefParam.bEnablePred;
    }
    else
    {
        DBG_ERR(20353, "dev%u chn%u wrong type:%u\n", VeDev, VeChn, pstChnRes->stChnAttr.stVeAttr.eType);
        s32Ret = MI_ERR_VENC_NOT_SUPPORT;
    }
    CamOsRtMutexUnlock(&pstChnRes->stRtMutexLock);

    DBG_EXIT(20364, "dev%u chn%u u32Base:%u u32Enhance:%u bEnablePred:%u s32Ret:0x%x\n", VeDev, VeChn, pstRefParam->u32Base,
             pstRefParam->u32Enhance, pstRefParam->bEnablePred, s32Ret);
    return s32Ret;
}

MI_S32 MI_VENC_IMPL_SetCrop(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn, MI_VENC_CropCfg_t *pstCropCfg)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_VENC_Rect_t stRect;
    MI_VENC_IMPL_DevRes_t *pstDevRes = NULL;
    mi_venc_Dev_e eDevType;
    MI_VENC_IMPL_ChnRes_t *pstChnRes = NULL;

    VENC_CHECK_CHN_PTR(20377, VeDev, VeChn, pstCropCfg);

    DBG_ENTER(20378, "dev%u chn%u bEnable:%u stRect:(%u %u %u %u)\n", VeDev, VeChn, pstCropCfg->bEnable, pstCropCfg->stRect.u32Left,
              pstCropCfg->stRect.u32Top, pstCropCfg->stRect.u32Width, pstCropCfg->stRect.u32Height);

    pstChnRes = _MI_VENC_IMPL_GetChnResHandle(VeDev, VeChn);
    if (!pstChnRes || !pstChnRes->bCreate)
    {
        DBG_WRN(20385, "dev%u chn%u is not created.\n", VeDev, VeChn);
        return MI_ERR_VENC_UNEXIST;
    }

    CamOsRtMutexLock(&pstChnRes->stRtMutexLock);
    pstDevRes = pstChnRes->pstDevRes;
    if (!pstDevRes)
    {
        DBG_ERR(20394, "dev%u chn%u dev is NULL\n", VeDev, VeChn);
        s32Ret = MI_ERR_VENC_NOTREADY;
        goto EXIT;
    }

    if (pstChnRes->eBindType == E_MI_SYS_BIND_TYPE_REALTIME || pstChnRes->eBindType == E_MI_SYS_BIND_TYPE_HW_AUTOSYNC
        || pstChnRes->eBindType == E_MI_SYS_BIND_TYPE_HW_RING)
    {
        DBG_ERR(20402, "dev%u don't support crop in such bind type:%u\n", VeDev, pstChnRes->eBindType);
        s32Ret = MI_ERR_VENC_NOT_SUPPORT;
        goto EXIT;
    }

    eDevType = _MI_VENC_IMPL_MappingModType(pstChnRes->stChnAttr.stVeAttr.eType);
    if (eDevType == E_MI_VENC_DEV_MAX)
    {
        DBG_ERR(20410, "dev%u chn%u dev type:%u error.\n", VeDev, VeChn, eDevType);
        s32Ret = MI_ERR_VENC_ILLEGAL_PARAM;
        goto EXIT;
    }

    if (pstCropCfg->bEnable)
    {
        stRect = pstCropCfg->stRect;
    }
    else
    {
        stRect.u32Left = 0;
        stRect.u32Top = 0;
        stRect.u32Width = *pstChnRes->stCtx.pu32W;
        stRect.u32Height = *pstChnRes->stCtx.pu32H;
    }

    if (!pstDevRes->astAlign[eDevType].u32AlignCropW || !pstDevRes->astAlign[eDevType].u32AlignCropH
        || !pstDevRes->astAlign[eDevType].u32AlignCropX || !pstDevRes->astAlign[eDevType].u32AlignCropY)
    {
        DBG_ERR(20430, "The crop of this dev%u chn%u is not set\n", VeDev, VeChn);
        s32Ret = MI_ERR_VENC_NOT_SUPPORT;
        goto EXIT;
    }

    if (stRect.u32Width & (pstDevRes->astAlign[eDevType].u32AlignCropW - 1))
    {
        DBG_ERR(20437, "dev%u chn%u u32Width:%u should be a multiple of %d.\n", VeDev, VeChn, stRect.u32Width,
                pstDevRes->astAlign[eDevType].u32AlignCropW);
        s32Ret = MI_ERR_VENC_ILLEGAL_PARAM;
        goto EXIT;
    }
    if (stRect.u32Height & (pstDevRes->astAlign[eDevType].u32AlignCropH - 1))
    {
        DBG_ERR(20445, "dev%u chn%u u32Height:%u should be a multiple of %d.\n", VeDev, VeChn, stRect.u32Height,
                pstDevRes->astAlign[eDevType].u32AlignCropH);
        s32Ret = MI_ERR_VENC_ILLEGAL_PARAM;
        goto EXIT;
    }
    if (stRect.u32Left & (pstDevRes->astAlign[eDevType].u32AlignCropX - 1))
    {
        DBG_ERR(20453, "dev%u chn%u u32Left:%u should be a multiple of %d.\n", VeDev, VeChn, stRect.u32Left,
                pstDevRes->astAlign[eDevType].u32AlignCropX);
        s32Ret = MI_ERR_VENC_ILLEGAL_PARAM;
        goto EXIT;
    }
    if (stRect.u32Top & (pstDevRes->astAlign[eDevType].u32AlignCropY - 1))
    {
        DBG_ERR(20461, "dev%u chn%u u32Top:%u should be a multiple of %d.\n", VeDev, VeChn, stRect.u32Top,
                pstDevRes->astAlign[eDevType].u32AlignCropY);
        s32Ret = MI_ERR_VENC_ILLEGAL_PARAM;
        goto EXIT;
    }

    if (stRect.u32Width < pstDevRes->astSpec[eDevType].u32MinWidth
        || stRect.u32Left + stRect.u32Width > *pstChnRes->stCtx.pu32W)
    {
        DBG_ERR(20470, "dev%u chn%u set crop param illegal.u32Width:%d u32Left:%d u32MinWidth:%d PicWidth:%d\n", VeDev, VeChn,
                stRect.u32Width, stRect.u32Left, pstDevRes->astSpec[eDevType].u32MinWidth, *pstChnRes->stCtx.pu32W);
        s32Ret = MI_ERR_VENC_ILLEGAL_PARAM;
        goto EXIT;
    }
    if (stRect.u32Height < pstDevRes->astSpec[eDevType].u32MinHeight
        || stRect.u32Top + stRect.u32Height > *pstChnRes->stCtx.pu32H)
    {
        DBG_ERR(20479, "dev%u chn%u set crop param illegal.u32Height:%d u32Top:%d u32MinHeight:%d PicHeight:%d\n", VeDev, VeChn,
                stRect.u32Height, stRect.u32Top, pstDevRes->astSpec[eDevType].u32MinHeight, *pstChnRes->stCtx.pu32H);
        s32Ret = MI_ERR_VENC_ILLEGAL_PARAM;
        goto EXIT;
    }

    pstChnRes->stCrop.bEnable = pstCropCfg->bEnable;
    pstChnRes->stCrop.stRect = stRect;
    pstChnRes->bSetCrop = TRUE;
    pstChnRes->bSetConfig = TRUE;

EXIT:
    CamOsRtMutexUnlock(&pstChnRes->stRtMutexLock);
    DBG_EXIT(20493, "dev%u chn%u s32Ret:0x%x\n", VeDev, VeChn, s32Ret);
    return s32Ret;
}


MI_S32 MI_VENC_IMPL_GetCrop(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn, MI_VENC_CropCfg_t *pstCropCfg)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MHAL_VENC_CropCfg_t stCropCfg;
    MHAL_VENC_IDX eType;
    MI_VENC_IMPL_ChnRes_t *pstChnRes = NULL;

    VENC_CHECK_CHN_PTR(20504, VeDev, VeChn, pstCropCfg);

    DBG_ENTER(20505, "dev%u chn%u\n", VeDev, VeChn);

    pstChnRes = _MI_VENC_IMPL_GetChnResHandle(VeDev, VeChn);
    if (!pstChnRes || !pstChnRes->bCreate)
    {
        DBG_WRN(20510, "dev%u chn%u is not created.\n", VeDev, VeChn);
        return MI_ERR_VENC_UNEXIST;
    }

    CamOsRtMutexLock(&pstChnRes->stRtMutexLock);
    eType = g_astMhalModuleCfg[pstChnRes->stChnAttr.stVeAttr.eType].eCrop;
    MHAL_VENC_INIT_PARAM(MHAL_VENC_CropCfg_t, stCropCfg, 1);
    s32Ret = _MI_VENC_IMPL_MhalVencGetParam(pstChnRes, eType, &stCropCfg);
    if (s32Ret != MI_SUCCESS)
    {
        DBG_ERR(20522, "dev%u chn%u get param err:0x%x.\n", VeDev, VeChn, s32Ret);
        s32Ret = MI_ERR_VENC_UNDEFINED;
    }
    else
    {
        pstCropCfg->bEnable = TRUE;
        if (stCropCfg.stRect.u32X == 0 && stCropCfg.stRect.u32Y == 0 && stCropCfg.stRect.u32W == *pstChnRes->stCtx.pu32W
            && stCropCfg.stRect.u32H == *pstChnRes->stCtx.pu32H)
        {
            pstCropCfg->bEnable = FALSE;
        }
        pstCropCfg->stRect.u32Left = stCropCfg.stRect.u32X;
        pstCropCfg->stRect.u32Top = stCropCfg.stRect.u32Y;
        pstCropCfg->stRect.u32Width = stCropCfg.stRect.u32W;
        pstCropCfg->stRect.u32Height = stCropCfg.stRect.u32H;
    }
    CamOsRtMutexUnlock(&pstChnRes->stRtMutexLock);

    DBG_EXIT(20542, "dev%u chn%u bEnable:%u stRect:(%u %u %u %u) s32Ret:0x%x\n", VeDev, VeChn, pstCropCfg->bEnable,
             pstCropCfg->stRect.u32Left, pstCropCfg->stRect.u32Top, pstCropCfg->stRect.u32Width,
             pstCropCfg->stRect.u32Height, s32Ret);
    return s32Ret;
}

MI_S32 MI_VENC_IMPL_SetFrameLostStrategy(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn, MI_VENC_ParamFrameLost_t *pstFrmLostParam)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_VENC_IMPL_ChnRes_t *pstChnRes = NULL;

    VENC_CHECK_CHN_PTR(20554, VeDev, VeChn, pstFrmLostParam);

    DBG_ENTER(20555, "dev%u chn%u bFrmLostOpen:%u u32FrmLostBpsThr:%u eFrmLostMode:%u u32EncFrmGaps:%u\n", VeDev, VeChn,
              pstFrmLostParam->bFrmLostOpen, pstFrmLostParam->u32FrmLostBpsThr, pstFrmLostParam->eFrmLostMode,
              pstFrmLostParam->u32EncFrmGaps);

    pstChnRes = _MI_VENC_IMPL_GetChnResHandle(VeDev, VeChn);
    if (!pstChnRes || !pstChnRes->bCreate)
    {
        DBG_WRN(20562, "dev%u chn%u is not created.\n", VeDev, VeChn);
        return MI_ERR_VENC_UNEXIST;
    }

    CamOsRtMutexLock(&pstChnRes->stRtMutexLock);
    if (pstChnRes->stChnAttr.stVeAttr.eType != E_MI_VENC_MODTYPE_H264E
        && pstChnRes->stChnAttr.stVeAttr.eType != E_MI_VENC_MODTYPE_H265E)
    {
        DBG_ERR(20571, "Only H264/H265 support Frame Lost Strategy, dev%u chn%u eType:%d\n", VeDev, VeChn,
                pstChnRes->stChnAttr.stVeAttr.eType);
        s32Ret = MI_ERR_VENC_NOT_SUPPORT;
        goto EXIT;
    }
    if (pstFrmLostParam->eFrmLostMode >= E_MI_VENC_FRMLOST_MAX)
    {
        DBG_ERR(20582, "dev%u chn%u eFrmLostMode is unsupported, mode:%u\n", VeDev, VeChn,
                pstFrmLostParam->eFrmLostMode);
        s32Ret = MI_ERR_VENC_NOT_SUPPORT;
        goto EXIT;
    }

    pstChnRes->stFrameLost = *pstFrmLostParam;
    memset(&pstChnRes->stFLCtx, 0, sizeof(pstChnRes->stFLCtx));
    pstChnRes->stFLCtx.u32IFrmThr = 0xFFFFFFFF;
    pstChnRes->stFLCtx.u32PFrmThr = 0xFFFFFFFF;
    {
        int i;
        MI_U32 u32MaxBytes = 0xFFFFFFFF / (g_stMiVencModParam.frm_lost_win * 2);

        for (i = 0; i < g_stMiVencModParam.frm_lost_win; i++)
        {
            pstChnRes->stFLCtx.u32FrmBytes[i] = u32MaxBytes;
            pstChnRes->stFLCtx.u32WindowBytes += u32MaxBytes;
        }
    }

EXIT:
    CamOsRtMutexUnlock(&pstChnRes->stRtMutexLock);
    DBG_EXIT(20605, "dev%u chn%u s32Ret:0x%x\n", VeDev, VeChn, s32Ret);
    return s32Ret;
}


MI_S32 MI_VENC_IMPL_GetFrameLostStrategy(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn, MI_VENC_ParamFrameLost_t *pstFrmLostParam)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_VENC_IMPL_ChnRes_t *pstChnRes = NULL;

    VENC_CHECK_CHN_PTR(20615, VeDev, VeChn, pstFrmLostParam);

    DBG_ENTER(20616, "dev%u chn%u\n", VeDev, VeChn);

    pstChnRes = _MI_VENC_IMPL_GetChnResHandle(VeDev, VeChn);
    if (!pstChnRes || !pstChnRes->bCreate)
    {
        DBG_WRN(20621, "dev%u chn%u is not created.\n", VeDev, VeChn);
        return MI_ERR_VENC_UNEXIST;
    }

    CamOsRtMutexLock(&pstChnRes->stRtMutexLock);
    *pstFrmLostParam = pstChnRes->stFrameLost;
    CamOsRtMutexUnlock(&pstChnRes->stRtMutexLock);

    DBG_EXIT(20630, "dev%u chn%u bFrmLostOpen:%u u32FrmLostBpsThr:%u eFrmLostMode:%u u32EncFrmGaps:%u s32Ret:0x%x\n", VeDev, VeChn,
             pstFrmLostParam->bFrmLostOpen, pstFrmLostParam->u32FrmLostBpsThr, pstFrmLostParam->eFrmLostMode,
             pstFrmLostParam->u32EncFrmGaps, s32Ret);
    return s32Ret;
}

MI_S32 MI_VENC_IMPL_SetSuperFrameCfg(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn, MI_VENC_SuperFrameCfg_t *pstSuperFrmParam)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_VENC_IMPL_ChnRes_t *pstChnRes = NULL;
    MHAL_VENC_FrameCfg_t stFrame;

    VENC_CHECK_CHN_PTR(20642, VeDev, VeChn, pstSuperFrmParam);

    DBG_ENTER(20643, "dev%u chn%u eSuperFrmMode:%u u32SuperIFrmBitsThr:%u u32SuperPFrmBitsThr:%u u32SuperBFrmBitsThr:%u\n", VeDev,
              VeChn, pstSuperFrmParam->eSuperFrmMode, pstSuperFrmParam->u32SuperIFrmBitsThr,
              pstSuperFrmParam->u32SuperPFrmBitsThr, pstSuperFrmParam->u32SuperBFrmBitsThr);

    pstChnRes = _MI_VENC_IMPL_GetChnResHandle(VeDev, VeChn);
    if (!pstChnRes || !pstChnRes->bCreate)
    {
        DBG_WRN(20650, "dev%u chn%u is not created.\n", VeDev, VeChn);
        return MI_ERR_VENC_UNEXIST;
    }

    CamOsRtMutexLock(&pstChnRes->stRtMutexLock);
    if (pstSuperFrmParam->eSuperFrmMode >= E_MI_VENC_SUPERFRM_MAX)
    {
        DBG_ERR(20658, "dev%u chn%u unsupported mode:%u\n", VeDev, VeChn, pstSuperFrmParam->eSuperFrmMode);
        s32Ret = MI_ERR_VENC_NOT_SUPPORT;
        goto EXIT;
    }

    if ((pstChnRes->eBindType == E_MI_SYS_BIND_TYPE_HW_RING && pstSuperFrmParam->eSuperFrmMode == E_MI_VENC_SUPERFRM_REENCODE)
        || pstChnRes->eBindType == E_MI_SYS_BIND_TYPE_HW_AUTOSYNC || pstChnRes->eBindType == E_MI_SYS_BIND_TYPE_REALTIME)
    {
        DBG_ERR(20668, "dev%u don't support super frame in such bind type:%u\n", VeDev, pstChnRes->eBindType);
        s32Ret = MI_ERR_VENC_NOT_SUPPORT;
        goto EXIT;
    }

    if (pstSuperFrmParam->eSuperFrmMode != E_MI_VENC_SUPERFRM_NONE && !pstSuperFrmParam->u32SuperIFrmBitsThr
        && !pstSuperFrmParam->u32SuperPFrmBitsThr)
    {
        DBG_ERR(20676, "dev%u illegal param u32IFrmBitsThr: %u u32PFrmBitsThr: %u\n", VeDev,
                pstSuperFrmParam->u32SuperIFrmBitsThr, pstSuperFrmParam->u32SuperPFrmBitsThr);
        s32Ret = MI_ERR_VENC_ILLEGAL_PARAM;
        goto EXIT;
    }

    pstChnRes->stSuperFrame = *pstSuperFrmParam;
    MHAL_VENC_INIT_PARAM(MHAL_VENC_FrameCfg_t, stFrame, 1);
    if (_MI_VENC_IMPL_IsAfterChipV3())
    {
        if (!pstChnRes->bStart && !g_stMiVencModParam.use_ring_ref)
        {
            _MI_VENC_IMPL_SetRefMemRingMode(pstChnRes, FALSE);
        }

        switch (pstChnRes->stSuperFrame.eSuperFrmMode)
        {
            case E_MI_VENC_SUPERFRM_REENCODE:
                stFrame.s8QpOffset = 0;
                stFrame.u32IFrmSizeThr = pstChnRes->stSuperFrame.u32SuperIFrmBitsThr * 9 / 10;
                stFrame.u32PFrmSizeThr = pstChnRes->stSuperFrame.u32SuperPFrmBitsThr * 9 / 10;
                s32Ret = _MI_VENC_IMPL_MhalVencSetParam(pstChnRes, E_MHAL_VENC_FRAME_CFG, &stFrame);
                if (s32Ret != MI_SUCCESS)
                {
                    DBG_ERR(20703, "Unable to set frame cfg at dev%u chn%u err:0x%x\n", VeDev, VeChn, s32Ret);
                    s32Ret = MI_ERR_VENC_UNDEFINED;
                    goto EXIT;
                }
                break;
            case E_MI_VENC_SUPERFRM_DISCARD:
                break;
            case E_MI_VENC_SUPERFRM_NONE:
                s32Ret = _MI_VENC_IMPL_MhalVencSetParam(pstChnRes, E_MHAL_VENC_FRAME_CFG, &stFrame);
                if (s32Ret != MI_SUCCESS)
                {
                    DBG_ERR(20723, "Unable to set frame cfg at dev%u chn%u err:0x%x\n", VeDev, VeChn, s32Ret);
                    s32Ret = MI_ERR_VENC_UNDEFINED;
                    goto EXIT;
                }
                break;
            default:
                DBG_ERR(20731, "Unsupported mode:%u at dev%u chn%u\n", pstChnRes->stSuperFrame.eSuperFrmMode, VeDev, VeChn);
                s32Ret = MI_ERR_VENC_NOT_SUPPORT;
                goto EXIT;
        }
    }

EXIT:
    CamOsRtMutexUnlock(&pstChnRes->stRtMutexLock);
    DBG_EXIT(20739, "dev%u chn%u s32Ret:0x%x\n", VeDev, VeChn, s32Ret);
    return s32Ret;
}


MI_S32 MI_VENC_IMPL_GetSuperFrameCfg(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn, MI_VENC_SuperFrameCfg_t *pstSuperFrmParam)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_VENC_IMPL_ChnRes_t *pstChnRes = NULL;

    VENC_CHECK_CHN_PTR(20748, VeDev, VeChn, pstSuperFrmParam);

    DBG_ENTER(20749, "dev%u chn%u\n", VeDev, VeChn);

    pstChnRes = _MI_VENC_IMPL_GetChnResHandle(VeDev, VeChn);
    if (!pstChnRes || !pstChnRes->bCreate)
    {
        DBG_WRN(20754, "dev%u chn%u is not created.\n", VeDev, VeChn);
        return MI_ERR_VENC_UNEXIST;
    }

    CamOsRtMutexLock(&pstChnRes->stRtMutexLock);
    *pstSuperFrmParam = pstChnRes->stSuperFrame;
    CamOsRtMutexUnlock(&pstChnRes->stRtMutexLock);

    DBG_EXIT(20764, "dev%u chn%u eSuperFrmMode:%u u32SuperIFrmBitsThr:%u u32SuperPFrmBitsThr:%u u32SuperBFrmBitsThr:%u s32Ret:0x%x\n", VeDev,
             VeChn, pstSuperFrmParam->eSuperFrmMode, pstSuperFrmParam->u32SuperIFrmBitsThr,
             pstSuperFrmParam->u32SuperPFrmBitsThr, pstSuperFrmParam->u32SuperBFrmBitsThr, s32Ret);
    return s32Ret;
}

MI_S32 MI_VENC_IMPL_SetRcPriority(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn, MI_VENC_RcPriority_e *peRcPriority)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_VENC_IMPL_ChnRes_t *pstChnRes = NULL;

    VENC_CHECK_CHN_PTR(20777, VeDev, VeChn, peRcPriority);

    DBG_ENTER(20778, "dev%u chn%u eRcPriority:%u\n", VeDev, VeChn, *peRcPriority);

    pstChnRes = _MI_VENC_IMPL_GetChnResHandle(VeDev, VeChn);
    if (!pstChnRes || !pstChnRes->bCreate)
    {
        DBG_WRN(20783, "dev%u chn%u is not created.\n", VeDev, VeChn);
        return MI_ERR_VENC_UNEXIST;
    }

    CamOsRtMutexLock(&pstChnRes->stRtMutexLock);
    if (*peRcPriority != E_MI_VENC_RC_PRIORITY_BITRATE_FIRST && *peRcPriority != E_MI_VENC_RC_PRIORITY_FRAMEBITS_FIRST)
    {
        DBG_ERR(20791, "dev%u chn%u wrong priority:%u\n", VeDev, VeChn, *peRcPriority);
        s32Ret = MI_ERR_VENC_ILLEGAL_PARAM;
    }
    else
    {
        if (pstChnRes->stCtx.u32TargetBitrate == 0)
        {
            DBG_WRN(20799, "Set RC priority under Fixed QP!\n");
        }
        pstChnRes->eRcPriority = *peRcPriority;
    }
    CamOsRtMutexUnlock(&pstChnRes->stRtMutexLock);

    DBG_EXIT(20806, "dev%u chn%u s32Ret:0x%x\n", VeDev, VeChn, s32Ret);
    return s32Ret;
}

MI_S32 MI_VENC_IMPL_GetRcPriority(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn, MI_VENC_RcPriority_e *peRcPriority)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_VENC_IMPL_ChnRes_t *pstChnRes = NULL;

    VENC_CHECK_CHN_PTR(20815, VeDev, VeChn, peRcPriority);

    DBG_EXIT(20816, "dev%u chn%u\n", VeDev, VeChn);

    pstChnRes = _MI_VENC_IMPL_GetChnResHandle(VeDev, VeChn);
    if (!pstChnRes || !pstChnRes->bCreate)
    {
        DBG_WRN(20821, "dev%u chn%u is not created.\n", VeDev, VeChn);
        return MI_ERR_VENC_UNEXIST;
    }

    CamOsRtMutexLock(&pstChnRes->stRtMutexLock);
    *peRcPriority = pstChnRes->eRcPriority;
    CamOsRtMutexUnlock(&pstChnRes->stRtMutexLock);

    DBG_EXIT(20831, "dev%u chn%u eRcPriority:%u s32Ret:0x%x\n", VeDev, VeChn, *peRcPriority, s32Ret);
    return s32Ret;
}

MI_S32 MI_VENC_IMPL_SetInputSourceConfig(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn, MI_VENC_InputSourceConfig_t *pstInputSourceConfig)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_VENC_IMPL_ChnRes_t *pstChnRes = NULL;

    VENC_CHECK_CHN_PTR(20841, VeDev, VeChn, pstInputSourceConfig);

    DBG_ENTER(20842, "dev%u chn%u eInputSrcBufferMode:%u\n", VeDev, VeChn, pstInputSourceConfig->eInputSrcBufferMode);

    pstChnRes = _MI_VENC_IMPL_GetChnResHandle(VeDev, VeChn);
    if (!pstChnRes || !pstChnRes->bCreate)
    {
        DBG_WRN(20847, "dev%u chn%u is not created.\n", VeDev, VeChn);
        return MI_ERR_VENC_UNEXIST;
    }

    CamOsRtMutexLock(&pstChnRes->stRtMutexLock);
    if (pstChnRes->bStart)
    {
        DBG_ERR(20855, "Please call this api before MI_VENC_StartRecvPic/MI_VENC_StartRecvPicEx for dev%u chn%u\n",
                VeDev, VeChn);
        s32Ret = MI_ERR_VENC_NOT_CONFIG;
        goto EXIT;
    }

    if (pstInputSourceConfig->eInputSrcBufferMode >= E_MI_VENC_INPUT_MODE_MAX)
    {
        DBG_ERR(20863, "dev%u chn%u unsupported mode:%u\n", VeDev, VeChn, pstInputSourceConfig->eInputSrcBufferMode);
        s32Ret = MI_ERR_VENC_NOT_SUPPORT;
        goto EXIT;
    }

    if (!_MI_VENC_IMPL_IsInputHwAutoSyncMode(pstInputSourceConfig->eInputSrcBufferMode))
    {
        if (_MI_VENC_IMPL_IsInputRingBufMode(pstInputSourceConfig->eInputSrcBufferMode)
            || _MI_VENC_IMPL_IsInputUnifiedBufMode(pstChnRes->stInputSourceConfig.eInputSrcBufferMode))
        {
            if (_MI_VENC_IMPL_IsChipV6())
            {
                if (pstChnRes->pstPrevChnRes)
                {
                    DBG_WRN(20879, "dev%u chn%u sub ring don't need to set input mode\n", VeDev, VeChn);
                    goto EXIT;
                }
                else if (_MI_VENC_IMPL_IsInputRingBufMode(pstInputSourceConfig->eInputSrcBufferMode))
                {
                    DBG_WRN(20885,
                            "dev%u chn%u only support E_MI_VENC_INPUT_MODE_RING_UNIFIED_DMA, but eInputSrcBufferMode:%d\n",
                            VeDev, VeChn, pstInputSourceConfig->eInputSrcBufferMode);
                    s32Ret = MI_ERR_VENC_NOT_SUPPORT;
                    goto EXIT;
                }
            }
            else if (pstChnRes->pstDevRes->u32RingChnBitmap && pstChnRes->pstDevRes->u32RingChnBitmap != (1 << VeChn))
            {
                DBG_ERR(20896, "Cannot create more than one ring channel\n");
                s32Ret = MI_ERR_VENC_NOT_SUPPORT;
                goto EXIT;
            }
        }

        if (!pstChnRes->stCtx.bByFrame && TRUE == pstChnRes->stSplit.bSplitEnable
            && pstInputSourceConfig->eInputSrcBufferMode != E_MI_VENC_INPUT_MODE_NORMAL_FRMBASE)
        {
            DBG_ERR(20906, "dev%u chn%d is slice mode, can not set Ringmode!\n", VeDev, VeChn);
            s32Ret = MI_ERR_VENC_NOT_SUPPORT;
            goto EXIT;
        }

        if (pstChnRes->stChnAttr.stVeAttr.eType == E_MI_VENC_MODTYPE_JPEGE
            && pstInputSourceConfig->eInputSrcBufferMode == E_MI_VENC_INPUT_MODE_RING_HALF_FRM)
        {
            DBG_ERR(20914, "dev%u chn%d is jpeg coding, can not set half ring mode\n", VeDev, pstChnRes->u32ChnId);
            s32Ret = MI_ERR_VENC_NOT_SUPPORT;
            goto EXIT;
        }

        if (!_MI_VENC_IMPL_IsChipV6() && _MI_VENC_IMPL_IsInputRingBufMode(pstInputSourceConfig->eInputSrcBufferMode)
            && pstChnRes->pstDevRes->u32RingChnBitmap != (1 << VeChn))
        {
            pstChnRes->pstDevRes->u32RingChnBitmap |= (1 << VeChn);
        }
    }

    pstChnRes->stInputSourceConfig.eInputSrcBufferMode = pstInputSourceConfig->eInputSrcBufferMode;

EXIT:
    CamOsRtMutexUnlock(&pstChnRes->stRtMutexLock);
    DBG_EXIT(20933, "dev%u chn%u s32Ret:0x%x\n", VeDev, VeChn, s32Ret);
    return s32Ret;
}


MI_S32 MI_VENC_IMPL_GetAvailableCustomMap(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn, MI_PHY *pPhyAddr)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_U32 u32RetryCnt = 1;
    MI_VENC_IMPL_ChnRes_t *pstChnRes = NULL;

    DBG_ENTER(20942, "dev%u chn%u\n", VeDev, VeChn);
    VENC_CHECK_CHN_PTR(20944, VeDev, VeChn, pPhyAddr);

    pstChnRes = _MI_VENC_IMPL_GetChnResHandle(VeDev, VeChn);
    if (!pstChnRes || !pstChnRes->bCreate)
    {
        DBG_WRN(20948, "dev%u chn%u is not created.\n", VeDev, VeChn);
        return MI_ERR_VENC_UNEXIST;
    }

    CamOsRtMutexLock(&pstChnRes->stRtMutexLock);
    while (pstChnRes->bCreate)
    {
        if (!CamOsAtomicRead(&pstChnRes->stCustMap[0].u32RefCnt))
        {
            *pPhyAddr = pstChnRes->stCustMap[0].phyAddr;
            break;
        }
        else if (!CamOsAtomicRead(&pstChnRes->stCustMap[1].u32RefCnt))
        {
            *pPhyAddr = pstChnRes->stCustMap[1].phyAddr;
            break;
        }

        if (!u32RetryCnt)
        {
            DBG_ERR(20972, "dev%u chn%u error phyAddr=0x%llx,%llx u32RefCnt=%u,%u\n", VeDev, VeChn,
                    pstChnRes->stCustMap[0].phyAddr, pstChnRes->stCustMap[1].phyAddr,
                    CamOsAtomicRead(&pstChnRes->stCustMap[0].u32RefCnt), CamOsAtomicRead(&pstChnRes->stCustMap[1].u32RefCnt));
            s32Ret = MI_ERR_VENC_NOTREADY;
            break;
        }
        u32RetryCnt--;
        pstChnRes->bSetCusMap = TRUE;
        CamOsRtMutexUnlock(&pstChnRes->stRtMutexLock);
        CamOsConditionTimedWait(&pstChnRes->CustMapWaitqueue, !pstChnRes->bSetCusMap, 100);
        CamOsRtMutexLock(&pstChnRes->stRtMutexLock);
    }
    if (!pstChnRes->bCreate)
    {
        s32Ret = MI_ERR_VENC_UNEXIST;
    }
    CamOsRtMutexUnlock(&pstChnRes->stRtMutexLock);

    DBG_EXIT(20988, "dev%u chn%u s32Ret:0x%x\n", VeDev, VeChn, s32Ret);
    return s32Ret;
}

MI_S32 MI_VENC_IMPL_ApplyCustomMap(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn, MI_PHY phyAddr)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_VENC_IMPL_ChnRes_t *pstChnRes = NULL;

    DBG_ENTER(20997, "dev%u chn%u phyAddr:0x%llx\n", VeDev, VeChn, phyAddr);

    VENC_CHECK_DEV(20999, VeDev);
    VENC_CHECK_CHN_ID(21000, VeChn);

    pstChnRes = _MI_VENC_IMPL_GetChnResHandle(VeDev, VeChn);
    if (!pstChnRes || !pstChnRes->bCreate)
    {
        DBG_WRN(21005, "dev%u chn%u is not created.\n", VeDev, VeChn);
        return MI_ERR_VENC_UNEXIST;
    }

    CamOsRtMutexLock(&pstChnRes->stRtMutexLock);
    if (phyAddr == pstChnRes->stCustMap[0].phyAddr)
    {
        pstChnRes->stCustMap[1].bAvailable = FALSE;
        pstChnRes->stCustMap[0].bAvailable = TRUE;
        pstChnRes->bSetCusMap = TRUE;
    }
    else if (phyAddr == pstChnRes->stCustMap[1].phyAddr)
    {
        pstChnRes->stCustMap[0].bAvailable = FALSE;
        pstChnRes->stCustMap[1].bAvailable = TRUE;
        pstChnRes->bSetCusMap = TRUE;
    }
    else
    {
        DBG_ERR(21030, "dev%u chn%u apply addr invalid:%llx, cust map (0):%llx, (1):%llx\n", VeDev, VeChn, phyAddr,
                pstChnRes->stCustMap[0].phyAddr, pstChnRes->stCustMap[1].phyAddr);
    }
    CamOsRtMutexUnlock(&pstChnRes->stRtMutexLock);

    DBG_EXIT(21035, "dev%u chn%u s32Ret:0x%x\n", VeDev, VeChn, s32Ret);
    return s32Ret;
}


MI_S32 MI_VENC_IMPL_GetLastHistoStaticInfo(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn, MI_VENC_FrameHistoStaticInfo_t *pFrameHistoStaticInfo)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_VENC_IMPL_ChnRes_t *pstChnRes = NULL;

    VENC_CHECK_CHN_PTR(21045, VeDev, VeChn, pFrameHistoStaticInfo);

    DBG_ENTER(21046, "dev%u chn%u\n", VeDev, VeChn);

    pstChnRes = _MI_VENC_IMPL_GetChnResHandle(VeDev, VeChn);
    if (!pstChnRes || !pstChnRes->bCreate)
    {
        DBG_WRN(21051, "dev%u chn%u is not created.\n", VeDev, VeChn);
        return MI_ERR_VENC_UNEXIST;
    }

    CamOsRtMutexLock(&pstChnRes->stRtMutexLock);
    pFrameHistoStaticInfo->u8PicSkip = 0;
    pFrameHistoStaticInfo->u16PicType = 0;
    pFrameHistoStaticInfo->u32PicPoc = 0;
    pFrameHistoStaticInfo->u32PicSliNum = 0;
    pFrameHistoStaticInfo->u32PicNumIntra = pstChnRes->u32PicNumIntra;
    pFrameHistoStaticInfo->u32PicNumMerge = pstChnRes->u32PicNumMerge;
    pFrameHistoStaticInfo->u32PicNumSkip = pstChnRes->u32PicNumSkip;
    pFrameHistoStaticInfo->u32PicAvgCtuQp = 0;
    pFrameHistoStaticInfo->u32PicByte = 0;
    pFrameHistoStaticInfo->u32GopPicIdx = 0;
    pFrameHistoStaticInfo->u32PicNum = 0;
    pFrameHistoStaticInfo->u32PicDistLow = 0;
    pFrameHistoStaticInfo->u32PicDistHigh = 0;
    CamOsRtMutexUnlock(&pstChnRes->stRtMutexLock);

    DBG_EXIT(21074, "dev%u chn%u u32PicNumIntra:%u u32PicNumMerge:%u u32PicNumSkip:%u s32Ret:0x%x\n", VeDev, VeChn,
             pFrameHistoStaticInfo->u32PicNumIntra, pFrameHistoStaticInfo->u32PicNumMerge,
             pFrameHistoStaticInfo->u32PicNumSkip, s32Ret);
    return s32Ret;
}

MI_S32 MI_VENC_IMPL_AllocCustomMaps(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn, MI_PHY *pPhyAddr, MI_U32 *pu32MaxSize)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_VENC_IMPL_ChnRes_t *pstChnRes = NULL;
    MI_U32 u32MaxSize;
    MI_U32 u32CustMapIndex;
    MI_PHY phyAddr = 0;
    char szBufName[32] = {0};

    VENC_CHECK_NULL(21089, pPhyAddr);
    VENC_CHECK_NULL(21090, pu32MaxSize);
    DBG_ENTER(21091, "dev%u chn%u\n", VeDev, VeChn);
    VENC_CHECK_DEV(21093, VeDev);
    VENC_CHECK_CHN_ID(21094, VeChn);

    pstChnRes = _MI_VENC_IMPL_GetChnResHandle(VeDev, VeChn);
    if (!pstChnRes || !pstChnRes->bCreate)
    {
        DBG_WRN(21099, "dev%u chn%u is not created.\n", VeDev, VeChn);
        return MI_ERR_VENC_UNEXIST;
    }

    CamOsRtMutexLock(&pstChnRes->stRtMutexLock);
    u32MaxSize = (pstChnRes->eDevType == E_MI_VENC_DEV_H264)
                     ? ((*pstChnRes->stCtx.pu32MaxW + 15) >> 4) * ((*pstChnRes->stCtx.pu32MaxH + 15) >> 4)
                     : ((pstChnRes->eDevType == E_MI_VENC_DEV_H265)
                            ? ((*pstChnRes->stCtx.pu32MaxW + 63) >> 6) * ((*pstChnRes->stCtx.pu32MaxH + 63) >> 6) * 4
                            : 0);
    if (u32MaxSize == 0)
    {
        DBG_ERR(21111, "dev%u chn%u type[%d] Get cust map size error\n", VeDev, VeChn, pstChnRes->eDevType);
        s32Ret = MI_ERR_VENC_ILLEGAL_PARAM;
        goto EXIT;
    }

    for (u32CustMapIndex = 0; u32CustMapIndex < 2; u32CustMapIndex++)
    {
        if (pstChnRes->stCustMap[u32CustMapIndex].phyAddr == 0)
        {
            CamOsSnprintf(szBufName, sizeof(szBufName), "venc-map-%d-%d", pstChnRes->u32ChnId, u32CustMapIndex);
            s32Ret = mi_sys_PrivateDevChnHeapAlloc(pstChnRes->pstDevRes->hMiDev, VeChn, NULL, (MI_U8 *)szBufName,
                                                   u32MaxSize, &phyAddr, TRUE);
            if (s32Ret == MI_SUCCESS)
            {
                pstChnRes->stCustMap[u32CustMapIndex].phyAddr = phyAddr;
                pstChnRes->stCustMap[u32CustMapIndex].pVirAddr = mi_sys_Vmap(phyAddr, u32MaxSize, FALSE);
                pstChnRes->stCustMap[u32CustMapIndex].bAvailable = FALSE;
                CamOsAtomicSet(&pstChnRes->stCustMap[u32CustMapIndex].u32RefCnt, 0);
                pPhyAddr[u32CustMapIndex] = phyAddr;
                memset(pstChnRes->stCustMap[u32CustMapIndex].pVirAddr, 0x20, u32MaxSize);
            }
            else
            {
                DBG_ERR(21136, "dev%u chn%u mi_sys_PrivateDevChnHeapAlloc err:0x%x\n", VeDev, VeChn, s32Ret);
                s32Ret = MI_ERR_VENC_NOT_CONFIG;
                goto EXIT;
            }
        }
        else
        {
            pPhyAddr[u32CustMapIndex] = pstChnRes->stCustMap[u32CustMapIndex].phyAddr;
        }
    }
    *pu32MaxSize = u32MaxSize;

EXIT:
    CamOsRtMutexUnlock(&pstChnRes->stRtMutexLock);
    DBG_EXIT(21151, "dev%u chn%u u32MaxSize:0x%x s32Ret:0x%x\n", VeDev, VeChn, *pu32MaxSize, s32Ret);
    return s32Ret;
}


MI_S32 MI_VENC_IMPL_SetAdvCustRcAttr(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn, MI_VENC_AdvCustRcAttr_t *pstAdvCustRcAttr)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_VENC_ChnAttr_t *pstAttr = NULL;
    MI_VENC_IMPL_ChnRes_t *pstChnRes = NULL;
    MHAL_VENC_IDX eMhalIndex;
    MHAL_VENC_RoiCfg_t stRoiCfg;

    VENC_CHECK_CHN_PTR(21163, VeDev, VeChn, pstAdvCustRcAttr);

    DBG_ENTER(21164, "dev%u chn%u bEnableQPMap:%u bAbsQP:%u bEnableModeMap:%u bEnabelHistoStaticInfo:%u\n", VeDev, VeChn,
              pstAdvCustRcAttr->bEnableQPMap, pstAdvCustRcAttr->bAbsQP, pstAdvCustRcAttr->bEnableModeMap,
              pstAdvCustRcAttr->bEnabelHistoStaticInfo);

    pstChnRes = _MI_VENC_IMPL_GetChnResHandle(VeDev, VeChn);
    if (!pstChnRes || !pstChnRes->bCreate)
    {
        DBG_WRN(21171, "dev%u chn%u is not created.\n", VeDev, VeChn);
        return MI_ERR_VENC_UNEXIST;
    }

    CamOsRtMutexLock(&pstChnRes->stRtMutexLock);
    MHAL_VENC_INIT_PARAM(MHAL_VENC_RoiCfg_t, stRoiCfg, 2);
    pstAttr = &pstChnRes->stChnAttr;

    if (pstChnRes->bEnableQpMap != pstAdvCustRcAttr->bEnableQPMap
        || pstChnRes->bEnableModeMap != pstAdvCustRcAttr->bEnableModeMap)
    {
        stRoiCfg.eRoiMode = E_MHAL_VENC_ROI_MODE_QPMAP;
        stRoiCfg.stAttrQpMap.bEnable = pstAdvCustRcAttr->bEnableQPMap;
        stRoiCfg.stAttrQpMap.bAbsQp = pstAdvCustRcAttr->bAbsQP;
        stRoiCfg.stAttrQpMap.bEnableMode = pstAdvCustRcAttr->bEnableModeMap;

        if (pstAttr->stVeAttr.eType == E_MI_VENC_MODTYPE_H264E)
        {
            eMhalIndex = E_MHAL_VENC_264_ROI;
        }
        else if (pstAttr->stVeAttr.eType == E_MI_VENC_MODTYPE_H265E)
        {
            eMhalIndex = E_MHAL_VENC_265_ROI;
        }
        else
        {
            DBG_ERR(21201, "Only H.264/H.265 are supported.\n");
            s32Ret = MI_ERR_VENC_NOT_PERM;
            goto EXIT;
        }

        s32Ret = _MI_VENC_IMPL_MhalVencSetParam(pstChnRes, eMhalIndex, &stRoiCfg);
        if (s32Ret != MI_SUCCESS)
        {
            DBG_ERR(21209, "dev%u chn%u set param err:0x%x.\n", VeDev, VeChn, s32Ret);
            s32Ret = MI_ERR_VENC_UNDEFINED;
            goto EXIT;
        }

        pstChnRes->bEnabelHistoStaticInfo = pstAdvCustRcAttr->bEnabelHistoStaticInfo;
        pstChnRes->bEnableQpMap = pstAdvCustRcAttr->bEnableQPMap;
        pstChnRes->bAbsQp = pstAdvCustRcAttr->bAbsQP;
        pstChnRes->bEnableModeMap = pstAdvCustRcAttr->bEnableModeMap;
    }

EXIT:
    CamOsRtMutexUnlock(&pstChnRes->stRtMutexLock);
    DBG_EXIT(21226, "dev%u chn%u s32Ret:0x%x\n", VeDev, VeChn, s32Ret);
    return s32Ret;
}

MI_S32 MI_VENC_IMPL_FreeCustMap(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_VENC_IMPL_ChnRes_t *pstChnRes = NULL;
    MI_U32 u32CustMapIndex;

    DBG_ENTER(21236, "dev%u chn%u\n", VeDev, VeChn);

    VENC_CHECK_DEV(21238, VeDev);
    VENC_CHECK_CHN_ID(21239, VeChn);

    pstChnRes = _MI_VENC_IMPL_GetChnResHandle(VeDev, VeChn);
    if (!pstChnRes || !pstChnRes->bCreate)
    {
        DBG_WRN(21244, "dev%u chn%u is not created.\n", VeDev, VeChn);
        return MI_ERR_VENC_UNEXIST;
    }

    CamOsRtMutexLock(&pstChnRes->stRtMutexLock);
    for (u32CustMapIndex = 0; u32CustMapIndex < 2; u32CustMapIndex++)
    {
        pstChnRes->stCustMap[u32CustMapIndex].bAvailable = FALSE;
    }

    if (pstChnRes->bStart)
    {
        pstChnRes->bSetCusMap = TRUE;
        CamOsRtMutexUnlock(&pstChnRes->stRtMutexLock);
        CamOsConditionTimedWait(&pstChnRes->CustMapWaitqueue, !pstChnRes->bSetCusMap, 100);
        CamOsRtMutexLock(&pstChnRes->stRtMutexLock);
    }

    s32Ret = _MI_VENC_IMPL_FreeCustMap(pstChnRes);
    CamOsRtMutexUnlock(&pstChnRes->stRtMutexLock);

    DBG_EXIT(21268, "dev%u chn%u s32Ret:0x%x\n", VeDev, VeChn, s32Ret);
    return s32Ret;
}


MI_S32 MI_VENC_IMPL_SetSmartDetInfo(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn, MI_VENC_SmartDetInfo_t *pstSmartDetInfo)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_VENC_IMPL_ChnRes_t *pstChnRes = NULL;
    MHAL_VENC_MD_INFO_t stMDInfo;

    VENC_CHECK_CHN_PTR(21278, VeDev, VeChn, pstSmartDetInfo);

    DBG_ENTER(21279, "dev%u chn%u eSmartDetType:%u u8ProtectFrmNum:%u\n", VeDev, VeChn, pstSmartDetInfo->eSmartDetType,
              pstSmartDetInfo->u8ProtectFrmNum);

    pstChnRes = _MI_VENC_IMPL_GetChnResHandle(VeDev, VeChn);
    if (!pstChnRes || !pstChnRes->bCreate)
    {
        DBG_WRN(21285, "dev%u chn%u is not created.\n", VeDev, VeChn);
        return MI_ERR_VENC_UNEXIST;
    }

    CamOsRtMutexLock(&pstChnRes->stRtMutexLock);
    MHAL_VENC_INIT_PARAM(MHAL_VENC_MD_INFO_t, stMDInfo, 2);
    memcpy(stMDInfo.u16SadRangeRatio, pstSmartDetInfo->stMdInfo.u16SadRangeRatio, sizeof(stMDInfo.u16SadRangeRatio));
    s32Ret = _MI_VENC_IMPL_MhalVencSetParam(pstChnRes, E_MHAL_VENC_MD_INFO, &stMDInfo);
    if (s32Ret != MI_SUCCESS)
    {
        DBG_ERR(21297, "dev%u chn%u MD_INFO err:0x%x\n", VeDev, VeChn, s32Ret);
        s32Ret = MI_ERR_VENC_UNDEFINED;
    }
    else if (pstChnRes->stDbgFsChnInfo.s32SedType == 2 && pstChnRes->stDbgFsChnInfo.bSedInfo)
    {
        DBG_ERR(21304, "dev%u chn%u,sad[0]=%2d,sad[1]=%2d, sad[2]=%d\n", VeDev, VeChn,
                pstSmartDetInfo->stMdInfo.u16SadRangeRatio[0], pstSmartDetInfo->stMdInfo.u16SadRangeRatio[1],
                pstSmartDetInfo->stMdInfo.u16SadRangeRatio[2]);
    }
    CamOsRtMutexUnlock(&pstChnRes->stRtMutexLock);

    DBG_EXIT(21310, "dev%u chn%u s32Ret:0x%x\n", VeDev, VeChn, s32Ret);
    return s32Ret;
}

MI_S32 MI_VENC_IMPL_SetIntraRefresh(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn, MI_VENC_IntraRefresh_t *pstIntraRefresh)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_VENC_IMPL_ChnRes_t *pstChnRes = NULL;
    MHAL_VENC_IntraRefresh_t stFrameInterFresh;

    VENC_CHECK_CHN_PTR(21320, VeDev, VeChn, pstIntraRefresh);

    DBG_ENTER(21321, "dev%u chn%u bEnable:%u u32RefreshLineNum:%u u32ReqIQp:%u\n", VeDev, VeChn, pstIntraRefresh->bEnable,
              pstIntraRefresh->u32RefreshLineNum, pstIntraRefresh->u32ReqIQp);

    pstChnRes = _MI_VENC_IMPL_GetChnResHandle(VeDev, VeChn);
    if (!pstChnRes || !pstChnRes->bCreate)
    {
        DBG_WRN(21327, "dev%u chn%u is not created.\n", VeDev, VeChn);
        return MI_ERR_VENC_UNEXIST;
    }

    CamOsRtMutexLock(&pstChnRes->stRtMutexLock);
    MHAL_VENC_INIT_PARAM(MHAL_VENC_IntraRefresh_t, stFrameInterFresh, 1);
    stFrameInterFresh.bEnable = pstIntraRefresh->bEnable;
    stFrameInterFresh.u32RefreshLineNum = pstIntraRefresh->u32RefreshLineNum;
    stFrameInterFresh.u32ReqIQp = pstIntraRefresh->u32ReqIQp;
    s32Ret = _MI_VENC_IMPL_MhalVencSetParam(pstChnRes, E_MHAL_VENC_INTRA_REFRESH, &stFrameInterFresh);
    if (s32Ret != MI_SUCCESS)
    {
        DBG_ERR(21341, "dev%u chn%u INTRA_REFRESH err:0x%x\n", VeDev, VeChn, s32Ret);
        s32Ret = MI_ERR_VENC_UNDEFINED;
    }
    else
    {
        pstChnRes->stFrameInterFresh = stFrameInterFresh;
    }
    CamOsRtMutexUnlock(&pstChnRes->stRtMutexLock);

    DBG_EXIT(21349, "dev%u chn%u s32Ret:0x%x\n", VeDev, VeChn, s32Ret);
    return s32Ret;
}

MI_S32 MI_VENC_IMPL_GetIntraRefresh(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn, MI_VENC_IntraRefresh_t *pstIntraRefresh)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_VENC_IMPL_ChnRes_t *pstChnRes = NULL;
    MHAL_VENC_IntraRefresh_t stIntraRefresh;

    VENC_CHECK_CHN_PTR(21359, VeDev, VeChn, pstIntraRefresh);

    DBG_ENTER(21360, "dev%u chn%u\n", VeDev, VeChn);

    pstChnRes = _MI_VENC_IMPL_GetChnResHandle(VeDev, VeChn);
    if (!pstChnRes || !pstChnRes->bCreate)
    {
        DBG_WRN(21365, "dev%u chn%u is not created.\n", VeDev, VeChn);
        return MI_ERR_VENC_UNEXIST;
    }

    CamOsRtMutexLock(&pstChnRes->stRtMutexLock);
    MHAL_VENC_INIT_PARAM(MHAL_VENC_IntraRefresh_t, stIntraRefresh, 1);
    s32Ret = _MI_VENC_IMPL_MhalVencGetParam(pstChnRes, E_MHAL_VENC_INTRA_REFRESH, &stIntraRefresh);
    if (s32Ret != MI_SUCCESS)
    {
        DBG_ERR(21374, "dev%u chn%u INTRA_REFRESH err:0x%x\n", VeDev, VeChn, s32Ret);
        s32Ret = MI_ERR_VENC_UNDEFINED;
    }
    else
    {
        pstIntraRefresh->bEnable = stIntraRefresh.bEnable;
        pstIntraRefresh->u32RefreshLineNum = stIntraRefresh.u32RefreshLineNum;
        pstIntraRefresh->u32ReqIQp = stIntraRefresh.u32ReqIQp;
    }
    CamOsRtMutexUnlock(&pstChnRes->stRtMutexLock);

    DBG_EXIT(21385, "dev%u chn%u bEnable:%u u32RefreshLineNum:%u u32ReqIQp:%u s32Ret:0x%x\n", VeDev, VeChn, pstIntraRefresh->bEnable,
             pstIntraRefresh->u32RefreshLineNum, pstIntraRefresh->u32ReqIQp, s32Ret);
    return s32Ret;
}

MI_S32 MI_VENC_IMPL_InitDev(MI_VENC_DEV VeDev, MI_VENC_InitParam_t *pstInitParam)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_VENC_IMPL_DevRes_t *pstDevRes;
    MI_U32 u32MaxWidth;
    MI_U32 u32MaxHeight;

    MI_U8 i;

    VENC_CHECK_NULL(21397, pstInitParam);
    VENC_CHECK_DEV(21397, VeDev);
    DBG_ENTER(21398, "init dev%d u32MaxWidth:%u u32MaxHeight:%u\n", VeDev, pstInitParam->u32MaxWidth, pstInitParam->u32MaxHeight);

    if (g_eCurrChipIdx >= E_MI_SYS_CHIP_IDX_MAX)
    {
        DBG_WRN(21403, "unknow chip:%d\n", g_eCurrChipIdx);
        return MI_ERR_VENC_NOT_SUPPORT;
    }

    for (i = 0; i < E_MI_VENC_DEV_ID_MAX; i++)
    {
        if (g_stDevArray[g_eCurrChipIdx].dev[i].bEnable && g_stDevArray[g_eCurrChipIdx].dev[i].u32DevId == VeDev)
        {
            break;
        }
    }
    if (i == E_MI_VENC_DEV_ID_MAX)
    {
        DBG_ERR(21404, "dev%d is not supported by this chip\n", VeDev);
        return MI_ERR_VENC_INVALID_DEVID;
    }

    CamOsTsemDown(&g_stModRes.semLock);
    if (g_stModRes.u32InitDev[VeDev])
    {
        DBG_WRN(21411, "dev%d has already init\n", VeDev);
        if (g_stModRes.bLeftOver[VeDev])
        {
            g_stModRes.bLeftOver[VeDev] = FALSE;
            g_stModRes.bCreateDevInChannel[VeDev] = FALSE;
        }
        else
        {
            g_stModRes.u32InitDev[VeDev]++;
        }
        CamOsTsemUp(&g_stModRes.semLock);
        return MI_SUCCESS;
    }

    pstDevRes = _MI_VENC_IMPL_AllocDevResHandle(VeDev);
    if (!pstDevRes)
    {
        CamOsTsemUp(&g_stModRes.semLock);
        return MI_ERR_VENC_NOMEM;
    }
    memset(pstDevRes, 0, sizeof(MI_VENC_IMPL_DevRes_t));

    if (_MI_VENC_IMPL_IsH26xDevice(VeDev))
    {
        u32MaxWidth = g_stMiVencModParam.max_h26x_width;
        u32MaxHeight = g_stMiVencModParam.max_h26x_height;
    }
    else
    {
        u32MaxWidth = g_stMiVencModParam.max_jpe_width;
        u32MaxHeight = g_stMiVencModParam.max_jpe_height;
    }
    pstDevRes->u32DevMaxWidth = u32MaxWidth;
    pstDevRes->u32DevMaxHeight = u32MaxHeight;

    if (pstInitParam->u32MaxWidth * pstInitParam->u32MaxHeight < 1280 * 720)
    {
        DBG_WRN(21438, "dev%d init width/height too small(%dx%d), use default value(%dx%d) instead\n", VeDev,
                pstInitParam->u32MaxWidth, pstInitParam->u32MaxHeight, u32MaxWidth, u32MaxHeight);
    }
    else
    {
        pstDevRes->u32DevMaxWidth = pstInitParam->u32MaxWidth;
        pstDevRes->u32DevMaxHeight = pstInitParam->u32MaxHeight;
    }

    s32Ret = _MI_VENC_IMPL_CreateDevice(VeDev);
    if (s32Ret != MI_SUCCESS)
    {
        CamOsTsemUp(&g_stModRes.semLock);
        return s32Ret;
    }

    _MI_VENC_IMPL_CreateMemCmdq(pstDevRes);
    g_stModRes.u32InitDev[VeDev]++;
    CamOsTsemUp(&g_stModRes.semLock);

    DBG_EXIT(21462, "init dev%d s32Ret:0x%x\n", VeDev, s32Ret);
    return s32Ret;
}

MI_S32 MI_VENC_IMPL_DeInitDev(MI_VENC_DEV VeDev, MI_BOOL bBlock)
{
    MI_S32 s32Ret = MI_SUCCESS;

    DBG_ENTER(21475, "deinit dev%d\n", VeDev);
    VENC_CHECK_DEV(21476, VeDev);

    CamOsTsemDown(&g_stModRes.semLock);
    if (!g_stModRes.u32InitDev[VeDev])
    {
        CamOsTsemUp(&g_stModRes.semLock);
        return MI_ERR_VENC_NOT_PERM;
    }

    g_stModRes.u32InitDev[VeDev]--;
    if (!g_stModRes.u32InitDev[VeDev])
    {
        s32Ret = _MI_VENC_IMPL_StopMiDevice(VeDev, bBlock);
        if (s32Ret == MI_SUCCESS)
        {
            _MI_VENC_IMPL_DestroyMemCmdq(g_stModRes.pastDevRes[VeDev]);
            s32Ret = _MI_VENC_IMPL_DestroyDevice(VeDev, bBlock);
        }
        else
        {
            s32Ret = MI_ERR_VENC_NOT_CONFIG;
        }
        if (s32Ret != MI_SUCCESS)
        {
            g_stModRes.u32InitDev[VeDev]++;
        }
    }
    CamOsTsemUp(&g_stModRes.semLock);

    DBG_EXIT(21492, "deinit dev%d s32Ret:0x%x\n", VeDev, s32Ret);
    return s32Ret;
}
