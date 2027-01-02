#include <linux/module.h>
#include <linux/moduleparam.h>
#include <linux/kernel.h>
#include <linux/string.h>
#include <linux/sched.h>

#include "mi_sys_internal.h"
#include "cam_os_util_list.h"
#include "mi_common_datatype.h"
#include "mi_sys_datatype.h"
#include "mhal_common.h"
#include "mhal_cmdq.h"
#include "cam_os_condition.h"
#include "cam_os_wrapper.h"
#include "mi_sys_proc_fs_internal.h"
#include "mi_syscfg_datatype.h"
#include "mi_venc_datatype.h"
#include "mhal_venc.h"
#include "mi_venc_internal.h"
#include "mi_venc_impl.h"
#include "venc_util.h"
#include "mi_sys_mma_miu_protect_impl.h"
#include "mi_print.h"
#include "mi_sys_debug.h"
#include "file_access.h"
#include "video_anti_tamper.h"
#include "mi_syscfg.h"

MS_S32 MHAL_MHE_CreateDevice(MS_U32 u32DevId, MHAL_VENC_DEV_HANDLE *phDev);
MS_S32 MHAL_MHE_DestroyDevice(MHAL_VENC_DEV_HANDLE hDev);
MS_S32 MHAL_MHE_SetDevConfig(MHAL_VENC_DEV_HANDLE hDev, MHAL_VENC_IDX eType, MHAL_VENC_Param_t *pstParam);
MS_S32 MHAL_MHE_GetDevConfig(MHAL_VENC_DEV_HANDLE hDev, MHAL_VENC_IDX eType, MHAL_VENC_Param_t *pstParam);
MS_S32 MHAL_MHE_IsrProc(MHAL_VENC_DEV_HANDLE hDev);
MS_S32 MHAL_MHE_CreateInstance(MHAL_VENC_DEV_HANDLE hDev, MHAL_VENC_INST_HANDLE *phInst);
MS_S32 MHAL_MHE_DestroyInstance(MHAL_VENC_INST_HANDLE hInst);
MS_S32 MHAL_MHE_SetParam(MHAL_VENC_INST_HANDLE hInst, MHAL_VENC_IDX eType, MHAL_VENC_Param_t *pstParam);
MS_S32 MHAL_MHE_GetParam(MHAL_VENC_INST_HANDLE hInst, MHAL_VENC_IDX eType, MHAL_VENC_Param_t *pstParam);
MS_S32 MHAL_MHE_EncodeOneFrame(MHAL_VENC_INST_HANDLE hInst, MHAL_VENC_InOutBuf_t *pstInOutBuf);
MS_S32 MHAL_MHE_EncodeFrameDone(MHAL_VENC_INST_HANDLE hInst, MHAL_VENC_EncResult_t *pstEncRet);
MS_S32 MHAL_MHE_EncodeAddOutBuff(MHAL_VENC_DEV_HANDLE hDev, MHAL_VENC_AddOutBuf_t *pstAddOutBuf);
MS_S32 MHAL_MHE_QueryBufSize(MHAL_VENC_INST_HANDLE hInst, MHAL_VENC_InternalBuf_t *pstParam);
MS_S32 MHAL_MHE_GetEngStatus(MHAL_VENC_DEV_HANDLE hDev, MHAL_VENC_EncStatus_t *pstParam);
MS_S32 MHAL_MHE_CheckInstanceStatus(MHAL_VENC_INST_HANDLE hInst, MHAL_VENC_InstanceStatus_e *penStatus);
MS_S32 MHAL_MFE_CreateDevice(MS_U32 u32DevId, MHAL_VENC_DEV_HANDLE *phDev);
MS_S32 MHAL_MFE_DestroyDevice(MHAL_VENC_DEV_HANDLE hDev);
MS_S32 MHAL_MFE_SetDevConfig(MHAL_VENC_DEV_HANDLE hDev, MHAL_VENC_IDX eType, MHAL_VENC_Param_t *pstParam);
MS_S32 MHAL_MFE_GetDevConfig(MHAL_VENC_DEV_HANDLE hDev, MHAL_VENC_IDX eType, MHAL_VENC_Param_t *pstParam);
MS_S32 MHAL_MFE_IsrProc(MHAL_VENC_DEV_HANDLE hDev);
MS_S32 MHAL_MFE_CreateInstance(MHAL_VENC_DEV_HANDLE hDev, MHAL_VENC_INST_HANDLE *phInst);
MS_S32 MHAL_MFE_DestroyInstance(MHAL_VENC_INST_HANDLE hInst);
MS_S32 MHAL_MFE_SetParam(MHAL_VENC_INST_HANDLE hInst, MHAL_VENC_IDX eType, MHAL_VENC_Param_t *pstParam);
MS_S32 MHAL_MFE_GetParam(MHAL_VENC_INST_HANDLE hInst, MHAL_VENC_IDX eType, MHAL_VENC_Param_t *pstParam);
MS_S32 MHAL_MFE_EncodeOneFrame(MHAL_VENC_INST_HANDLE hInst, MHAL_VENC_InOutBuf_t *pstInOutBuf);
MS_S32 MHAL_MFE_EncodeFrameDone(MHAL_VENC_INST_HANDLE hInst, MHAL_VENC_EncResult_t *pstEncRet);
MS_S32 MHAL_MFE_EncodeAddOutBuff(MHAL_VENC_DEV_HANDLE hDev, MHAL_VENC_AddOutBuf_t *pstAddOutBuf);
MS_S32 MHAL_MFE_QueryBufSize(MHAL_VENC_INST_HANDLE hInst, MHAL_VENC_InternalBuf_t *pstParam);
MS_S32 MHAL_MFE_GetEngStatus(MHAL_VENC_DEV_HANDLE hDev, MHAL_VENC_EncStatus_t *pstParam);
MS_S32 MHAL_MFE_CheckInstanceStatus(MHAL_VENC_INST_HANDLE hInst, MHAL_VENC_InstanceStatus_e *penStatus);
MS_S32 MHAL_JPE_CreateDevice(MS_U32 u32DevId, MHAL_VENC_DEV_HANDLE *pDev);
MS_S32 MHAL_JPE_DestroyDevice(MHAL_VENC_DEV_HANDLE hDev);
MS_S32 MHAL_JPE_GetDevConfig(MHAL_VENC_DEV_HANDLE hDev, MHAL_VENC_IDX eType, MHAL_VENC_Param_t *pstParam);
MS_S32 MHAL_JPE_IsrProc(MHAL_VENC_DEV_HANDLE hDev);
MS_S32 MHAL_JPE_CreateInstance(MHAL_VENC_DEV_HANDLE hDev, MHAL_VENC_INST_HANDLE *phInst);
MS_S32 MHAL_JPE_DestroyInstance(MHAL_VENC_INST_HANDLE hInst);
MS_S32 MHAL_JPE_SetParam(MHAL_VENC_INST_HANDLE hInst, MHAL_VENC_IDX eType, MHAL_VENC_Param_t *pstParam);
MS_S32 MHAL_JPE_GetParam(MHAL_VENC_INST_HANDLE hInst, MHAL_VENC_IDX eType, MHAL_VENC_Param_t *pstParam);
MS_S32 MHAL_JPE_EncodeOneFrame(MHAL_VENC_INST_HANDLE hInst, MHAL_VENC_InOutBuf_t *pstInOutBuf);
MS_S32 MHAL_JPE_EncodeFrameDone(MHAL_VENC_INST_HANDLE hInst, MHAL_VENC_EncResult_t *pstEncRet);
MS_S32 MHAL_JPE_EncodeCancel(MHAL_VENC_INST_HANDLE hInst);
MS_S32 MHAL_JPE_EncodeAddOutBuff(MHAL_VENC_DEV_HANDLE hDev, MHAL_VENC_AddOutBuf_t *pstAddOutBuf);
MS_S32 MHAL_JPE_QueryBufSize(MHAL_VENC_INST_HANDLE hInst, MHAL_VENC_InternalBuf_t *pstParam);
MS_S32 MHAL_JPE_GetEngStatus(MHAL_VENC_DEV_HANDLE hDev, MHAL_VENC_EncStatus_t *pstParam);
MS_S32 MHAL_JPE_CheckInstanceStatus(MHAL_VENC_INST_HANDLE hInst, MHAL_VENC_InstanceStatus_e *penStatus);
MS_S32 MHAL_JPE_BarrierOneFrame(MHAL_VENC_INST_HANDLE hInst);

#define MI_VENC_DBG_ON(level)                                                         \
    (MI_DEVICE_GetDebugLevel() >= (level) || MI_DEVICE_IsDebugFuncMatch(__FUNCTION__) \
     || MI_DEVICE_IsDebugFileMatch(__FILE__))
#define DBG_ERR(line, fmt, args...) MI_SYS_DBG_PRINT(MI_DBG_ERR, line, "\033[1;31m[MI ERR ]: %s[%d]: ", fmt, ##args)
#define DBG_WRN(line, fmt, args...) MI_SYS_DBG_PRINT(MI_DBG_WRN, line, "\033[1;33m[MI WRN ]: %s[%d]: ", fmt, ##args)
#define DBG_KMSG(line, fmt, args...) MI_SYS_DBG_PRINT(MI_DBG_KMSG, line, "\033[1;32m[MI INFO]: %s[%d]: ", fmt, ##args)
#define DBG_INFO(line, fmt, args...) MI_SYS_DBG_PRINT(MI_DBG_INFO, line, "\033[1;32m[MI INFO]:%s[%d]: ", fmt, ##args)
#define DBG_ENTER(line, fmt, args...) MI_SYS_DBG_PRINT(MI_DBG_API, line, "\033[1;36m>>>%s[%d] \n", fmt, ##args)
#define DBG_EXIT(line, fmt, args...) MI_SYS_DBG_PRINT(MI_DBG_API, line, "\033[1;36m<<<%s[%d] \n", fmt, ##args)
#define DBG_EXIT_ERR(line, fmt, args...) MI_SYS_DBG_PRINT(MI_DBG_ERR, line, "\033[1;31m<<<%s[%d] ", fmt, ##args)
#define MI_VENC_PRINT_LV(cond, line, fmt, args...) \
    do \
    { \
        if (cond) \
            MI_SYS_LOG_IMPL_PrintLog("\033[1;32m`%s[%d]: " fmt "\033[0m", __FUNCTION__, line, ##args); \
    } while (0)

#define MI_VENC_BUG_ON(line, exp) \
    do { \
        if (exp) \
        { \
            MI_COMMON_Print("[%s][%d]Case %s BUG ON!!!\n", __PRETTY_FUNCTION__, line, #exp); \
            BUG(); \
        } \
    } while (0)
#define MI_VENC_BUG(line) MI_SYS_BUG_ON(line, 1)

#define MI_VENC_CHECK_POINTER(ptr) \
    do { \
        if (NULL == (ptr)) \
        { \
            return MI_ERR_VENC_NULL_PTR; \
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

#define MI_VENC_W_ALIGN(IsYUYV, u32BuffAlign) ((IsYUYV) ? (((u32BuffAlign) >> 24) & 0xFF) : (((u32BuffAlign) >> 8) & 0xFF))
#define MI_VENC_H_ALIGN(IsYUYV, u32BuffAlign) ((IsYUYV) ? (((u32BuffAlign) >> 16) & 0xFF) : ((u32BuffAlign) & 0xFF))

#define VENC_MAX_CHN_NUM (16)

#define MI_VENC_MAX_USER_DATA_LEN (1024)
#define MAX_ROI_AREA (16)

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
} MI_VENC_BufferState_e;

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
} MI_VENC_FlowId_e;

struct MI_VENC_FlowInfo_s
{
    MI_VENC_FlowId_e eFlowId;
    char *szName;
};
typedef struct MI_VENC_FlowInfo_s MI_VENC_FlowInfo_t;
struct MI_VENC_MemBufInfo_s
{
    MI_PHY phyAddr;
    void *pVirAddr;
    MI_U32 u32BufSize;
};
typedef struct MI_VENC_MemBufInfo_s MI_VENC_MemBufInfo_t;
struct MI_VENC_UtilStat_s
{
    MI_U32 u32Kbps;
    MI_U16 u16Fps;
    MI_U16 u16FpsFrac;
};
typedef struct MI_VENC_UtilStat_s MI_VENC_UtilStat_t;
struct MI_VENC_StatTimeInfo_s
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
typedef struct MI_VENC_StatTimeInfo_s MI_VENC_StatTimeInfo_t;
struct MI_VENC_DbgFsChnInfo_s
{
    MI_S32 s32DumpIn;
    char szDumpInPath[128];
    MI_S32 s32DumpOut;
    char szDumpOutPath[128];
    MI_S32 s32DumpBigIn;
    char szDumpBigInPath[128];
    MI_BOOL bDropOutputTask;
    MI_BOOL bDropInputTask;
    MI_S32 s32DbgSupFrm;
    MI_S32 s32DbgFrmLost;
    MI_S32 s32DbgLevelGetStream;
    MI_S32 s32DumpCustMap;
    char szDumpCustMapPath[128];
    MI_S32 s32SedType;
    MI_BOOL bSedInfo;
    MI_VENC_StatTimeInfo_t astContentPipeDelayInUS[1];
    MI_BOOL bEnableFlowStat;
    MI_VENC_StatTimeInfo_t astFlowStatTimeIntvl[33];
};
typedef struct MI_VENC_DbgFsChnInfo_s MI_VENC_DbgFsChnInfo_t;
struct MI_VENC_CustMap_s
{
    MI_PHY phyAddr;
    void *pVirAddr;
    MI_BOOL bAvailable;
    MI_U32 u32RefCnt;
    MI_U32 u32FailCnt;
};
typedef struct MI_VENC_CustMap_s MI_VENC_CustMap_t;
struct MI_VENC_BufFullRecord_s
{
    struct CamOsListHead_t list_entry_record_buf_full;
    char *VA_In_Kernel;
    MI_U32 u32Length;
};
typedef struct MI_VENC_BufFullRecord_s MI_VENC_BufFullRecord_t;
struct MI_VENC_TaskInfo_s
{
    struct CamOsListHead_t list_entry_task_info;
    struct CamOsListHead_t list_entry_task_info_of_device;
    MI_BOOL bUsed;
    MI_VENC_BufferState_e eBufState;
    MI_SYS_RingPool_Record_t stNextFreeSpace;
    MI_U32 u32HasEncodeSize;
    MI_U64 phyInputYUVBuf1;
    MI_U32 u32InputYUVSize;
    CamOsTimer_t monitor_timer;
    CamOsTimespec_t stEnqueTime;
};
typedef struct MI_VENC_TaskInfo_s MI_VENC_TaskInfo_t;
struct MI_VENC_FrcStat_s
{
    mi_sys_FrameRate_t stFrmRate;
    MI_U32 u32ContinuousCnt;
};
typedef struct MI_VENC_FrcStat_s MI_VENC_FrcStat_t;
struct MI_VENC_FrameData_s
{
    MI_U16 u16BufWidth;
    MI_U16 u16BufHeight;
    MI_U16 u16ContentWidth;
    MI_U16 u16ContentHeight;
    MI_U16 u16AlignMaxWidth;
    MI_U16 u16AlignMaxHeight;
};
typedef struct MI_VENC_FrameData_s MI_VENC_FrameData_t;
struct MI_VENC_ChnRes_s
{
    MI_BOOL bCreate;
    MI_BOOL bStart;
    MI_U32 u32ChnId;
    CamOsTsem_t semLock;
    struct MI_VENC_DevRes_s *pstDevRes;
    MI_VENC_MemBufInfo_t stRefMemInfo;
    MI_VENC_MemBufInfo_t stAlMemInfo;
    MI_VENC_MemBufInfo_t stRefMemSplitInfo[6];
    MI_VENC_MemBufInfo_t stMfCodecInfo;
    MI_SYS_RINGPOOL_HANDLE hRingPoolHandle;
    MI_SYS_RINGPOOL_HANDLE htmpRingPoolHandle;
    MI_BOOL bNextFreehtmpRingPoolHandle;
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
    MI_VENC_Dev_e eDevType;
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
    MI_BOOL bSetRefParam;
    MI_BOOL bSetCrop;
    MI_BOOL bSetCusMap;
    MI_U32 u32BufSize;
    MI_U32 u32RefBufNum;
    MI_U32 u32LeftStreamBytes;
    MI_U32 u32PrevSize;
    MI_U32 u32BuffOverrideCnt;
    MI_BOOL bAllocBuffer;
    MI_BOOL bUseRingRef;
    MI_BOOL bSetRoi;
    MHAL_VENC_INST_HANDLE hInst;
    MHAL_VENC_InternalBuf_t stVencInternalBuf;
    MHAL_VENC_RoiCfg_t astRoiCfg[16];
    MI_U32 u32RoiFlag;
    MHAL_VENC_ParamH264Vui_t stH264Vui;
    MHAL_VENC_ParamH265Vui_t stH265Vui;
    MI_VENC_CropCfg_t stCrop;
    MI_VENC_SuperFrameCfg_t stSuperFrame;
    MI_VENC_ParamFrameLost_t stFrameLost;
    struct
    {
        MI_U32 u32IFrmThr;
        MI_U32 u32PFrmThr;
        MI_U32 u32GopFrmCnt;
        MI_U32 u32GopPBytes;
        MI_U32 u32GopIBytes;
        MI_U32 u32LastGopBytes;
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
    } stCtx;
    MI_VENC_RcPriority_e eRcPriority;
    MI_U64 u64SeqNum;
    MI_U32 u32InFrameCnt;
    MI_U32 u32InDropCnt;
    MI_U32 u32InBlockCnt;
    MI_U32 u32OutFrameCnt;
    MI_U32 u32OutDropCnt;
    MI_U32 u32ReEncCnt;
    MI_U32 u32MbRate;
    MI_VENC_UtilStat_t stStat1s;
    MI_VENC_UtilStat_t stStat10s;
    MI_VENC_Utilization_t stFps1s;
    MI_VENC_Utilization_t stFps10s;
    MI_U32 u32UpdateAttrCnt;
    MI_U32 u32QueryCnt;
    MI_U32 u32GetStreamCnt;
    MI_U32 u32RlsStreamCnt;
    MI_U32 u32PollReadyCnt;
    MI_U32 u32PollFailCnt;
    MI_U16 u16InputSource;
    MI_BOOL bBind;
    MI_SYS_BindType_e eBindType;
    MI_U32 u32RingLineCnt;
    MI_U16 u16FrameIdx;
    MI_U16 u16RingBufStartline;
    MI_U16 u16RingBufHeight;
    CamOsTsem_t stPollSemlock;
    MI_COMMON_PollFile_t *pstPollFile;
    MI_S32 s32NeedDropCnt;
    MI_U32 u32Gardient;
    MI_VENC_InputSourceConfig_t stInputSourceConfig;
    struct CamOsListHead_t list_head_record_buf_full;
    MI_VENC_DbgFsChnInfo_t stDbgFsChnInfo;
    MI_BOOL bEnabelHistoStaticInfo;
    MI_BOOL bEnableQpMap;
    MI_BOOL bAbsQp;
    MI_BOOL bEnableModeMap;
    MI_U32 u32CustMapEnCnt;
    MI_U32 u32CustMapDeCnt;
    MI_U32 u32PicNumIntra;
    MI_U32 u32PicNumMerge;
    MI_U32 u32PicNumSkip;
    MI_VENC_CustMap_t stCustMap[2];
    CamOsCondition_t CustMapWaitqueue;
    CamOsCondition_t ROIWaitqueue;
    MI_U8 u8MaxTaskCnt;
    CamOsAtomic_t stAtomTaskCnt;
    MI_VENC_TaskInfo_t *pstTaskInfoPool;
    struct CamOsListHead_t list_head_task_info;
    MI_BOOL bSetSlice;
    MI_BOOL bSplitEnable;
    MI_U32 u32SliceRowCnt;
    MI_U32 u32MinAllocSize;
    MI_VENC_FrcStat_t stFrcStat;
    MI_VENC_FrameData_t stFrameData;
};

struct MI_VENC_DevPassRes_s
{
    MI_U8 u8PassId;
    mi_sys_DevPassOpsInfo_t stDevPassOpsInfo;
    struct MI_VENC_DevRes_s *pstDevRes;
};
typedef struct MI_VENC_DevPassRes_s MI_VENC_DevPassRes_t;
struct MI_VENC_DevRes_s
{
    MI_BOOL bInit;
    MI_BOOL bStart;
    MI_U32 u32DevId;
    MI_SYS_DRV_HANDLE hMiDev;
    MI_VENC_Dev_e aeMiDevType[3];
    MI_U32 u32MbRate;
    MI_U32 u32MaxChnNum;
    MI_VENC_DevPassRes_t stDevPassRes;
    MI_VENC_ChnRes_t *pastChnRes[9];
    struct MI_VENC_ModRes_s *pstModRes;
    MHAL_VENC_DEV_HANDLE ahHalDev[3];
    MI_U8 u8RequestIrqCnt;
    MS_U32 au32IrqNum[3];
    MHAL_VENC_Drv_t *apstDrv[3];
    MHAL_VENC_ResolutionAlign_t astAlign[3];
    MHAL_VENC_ResolutionSpec_t astSpec[3];
    MHAL_VENC_EXTRA_CAPABILITY_t astExtraCaps[3];
    MHAL_VENC_DEV_SW_SPEC_t astSWSpec[3];
    MHAL_CMDQ_CmdqInterface_t *pstCmdq;
    MHAL_VENC_ParamInt_t stParamIntCmdqBufSize;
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
    MI_U32 u32HwTimeoutIsrCnt;
    MI_U32 u32OtherIsrCnt;
    MI_U32 u32ChnIdInJpegImi;
    MI_U32 u32RingChnBitmap;
    MI_S32 s32CacheMmaChn;
    MI_S64 last_wakeup_event_US;
    MI_U8 u8MaxTaskCnt;
    CamOsAtomic_t stAtomTaskCnt;
    MI_BOOL bHWTimeout;
    MI_BOOL bMITimeout;
    CamOsCondition_t MITimeoutWaitqueue;
    CamOsTsem_t semLock;
    MI_BOOL bHasReset;
    MI_U32 u32LastResetTime;
    CamOsTimespec_t stResetTimeStart;
    CamOsTimespec_t stResetTimeEnd;
    struct CamOsListHead_t list_head_task_info_of_device;
    MHAL_VENC_DevSupport_t stDevSupport;
};

struct MI_VENC_ModRes_s
{
    MI_BOOL bInit;
    MI_BOOL bInitDev;
    MI_BOOL bQuit;
    MI_VENC_ChnRes_t *pastChnRes[16];
    MI_VENC_DevRes_t astDevRes[2];
};
typedef struct MI_VENC_ModRes_s MI_VENC_ModRes_t;
struct MHAL_VENC_DevConfig_s
{
    MI_VENC_PFN_IRQ IRQ;
    MS_U8 u8CoreId;
    MHAL_VENC_Drv_t *pstDrv;
    char *szName;
    MI_U32 u32MbRate;
};
typedef struct MHAL_VENC_DevConfig_s MHAL_VENC_DevConfig_t;
struct MHAL_VENC_ModuleConfig_s
{
    char *szName;
    MS_U32 u32RoiBlock;
    MHAL_VENC_IDX eCrop;
};
typedef struct MHAL_VENC_ModuleConfig_s MHAL_VENC_ModuleConfig_t;
struct MI_VENC_DbgFsGlobalInfo_s
{
    MI_S32 s32ShowAllDev;
};
typedef struct MI_VENC_DbgFsGlobalInfo_s MI_VENC_DbgFsGlobalInfo_t;
struct MI_VENC_DbgFsInfo_s
{
    MI_S32 s32EnableRunShellScriptWhenHang;
    char szShellScriptAbsolutePath[128];
    MI_S32 s32EnableRecover;
};
typedef struct MI_VENC_DbgFsInfo_s MI_VENC_DbgFsInfo_t;
struct MI_VENC_DbgFsCmd_s
{
    char *szName;
    MI_U8 u8MaxArgc;
    MI_S32 (*fpExecCmd)(MI_SYS_DEBUG_HANDLE_t, MI_U32, MI_U8, MI_U8 **, void *);
    struct MI_VENC_DbgFsCmd_s **ppstSelf;
};
typedef struct MI_VENC_DbgFsCmd_s MI_VENC_DbgFsCmd_t;
struct _MI_VENC_DevItem_s
{
    MI_VENC_Dev_e eDev;
    MI_S32 u32DevId;
};
typedef struct _MI_VENC_DevItem_s _MI_VENC_DevItem_t;
struct _MI_VENC_DevArray_s
{
    char *szName;
    _MI_VENC_DevItem_t dev[3];
};
typedef struct _MI_VENC_DevArray_s _MI_VENC_DevArray_t;

void MI_COMMON_PollDetach(MI_COMMON_PollFile_t **ppstPollFile);
MI_S32 MI_COMMON_CreatePoll(MI_COMMON_PollFile_t **ppstPollFile,
                            MI_COMMON_PollFlag_e (*fpGetState)(MI_COMMON_PollFile_t *),
                            void (*fpRelease)(MI_COMMON_PollFile_t *));
static void _MI_VENC_IMPL_ReleaseFd(MI_COMMON_PollFile_t *c);
static MI_COMMON_PollFlag_e _MI_VENC_IMPL_PollFdState(MI_COMMON_PollFile_t *c);
static void _MI_VENC_IMPL_SetPollState(MI_VENC_ChnRes_t *pstChnRes);
static inline void _MI_VENC_InitStatTimeIntvl(MI_VENC_StatTimeInfo_t *pstStatTimeIntvl);
static void _MI_VENC_AutoUpdateStatTimeIntvl(MI_BOOL bEnable, MI_VENC_StatTimeInfo_t *pstStatTimeIntvl);
static void _MI_VENC_StartRecordStatTimeIntvl(MI_BOOL bEnable, MI_VENC_StatTimeInfo_t *pstStatTimeIntvl);
static void _MI_VENC_EndRecordStatTimeIntvl(MI_BOOL bEnable, MI_VENC_StatTimeInfo_t *pstStatTimeIntvl);
static inline void _MI_VENC_InitFlowStatTimeIntvl(MI_VENC_ChnRes_t *pstChnRes);
static inline const char *_MI_VENC_GetFlowNameById(MI_VENC_FlowId_e eFlowId);
static inline MS_S32 _MI_VENC_DumpInputBufIfOutputRaised(MI_VENC_ChnRes_t *pstChnRes, MI_SYS_BufInfo_t *pstInBuf, MHAL_VENC_EncResult_t *pstEncResult);
static inline MI_S32 _MI_VENC_DumpInputBuf(MI_VENC_ChnRes_t *pstChnRes, MI_SYS_BufInfo_t *pstInBuf);
static inline MI_S32 _MI_VENC_DumpOutputBuf(MI_VENC_ChnRes_t *pstChnRes, void *pVir, MI_U32 u32Size);
static inline MI_S32 _MI_VENC_DumpCustMap(MI_VENC_ChnRes_t *pstChnRes);
static void _MI_VENC_ReportDevFps(MI_VENC_Utilization_t *pstUtil, void *pUser);
static void _MI_VENC_ReportChnFps(MI_VENC_Utilization_t *pstUtil, void *pUser);
static void _MI_VENC_ReportDevUtil(MI_VENC_Utilization_t *pstUtil, void *pUser);
MS_S32 _MI_VENC_InsertAntiTamperData(MI_VENC_ChnRes_t *pstChnRes);
static MS_S32 _MI_VENC_InsertUserData(MI_VENC_ChnRes_t *pstChnRes);
static MI_S32 _MI_VENC_ConvertRc(MI_VENC_ChnRes_t *pstChnRes, MI_VENC_RcAttr_t *pstMiRc, MHAL_VENC_RcInfo_t *pstMhalRc);
static MI_S32 _MI_VENC_GetRcIdx(MI_VENC_RcAttr_t *pstMiRc, MHAL_VENC_Idx_e *peMhalIdx);
static MI_S32 _MI_VENC_SetMhalMaxResolution(MI_VENC_ChnRes_t *pstChnRes, MI_VENC_ChnAttr_t *pstAttr);
static MI_S32 _MI_VENC_SetProfile(MI_VENC_ChnRes_t *pstChnRes, MI_VENC_ChnAttr_t *pstAttr);
static MI_S32 _MI_VENC_UpdateRecordMinAllocSize(MI_VENC_ChnRes_t *pstChnRes);
static MI_S32 _MI_VENC_SetRestartInterval(MI_VENC_ChnRes_t *pstChnRes, MI_VENC_ChnAttr_t *pstAttr);
static MI_S32 _MI_VENC_ConfigVeAttr(MI_VENC_ChnRes_t *pstChnRes, MI_VENC_ChnAttr_t *pstAttr);
static noinline MI_S32 _MI_VENC_ConfigRcAttr(MI_VENC_ChnRes_t *pstChnRes, MI_VENC_ChnAttr_t *pstAttr);
static MI_S32 _MI_VENC_ConfigInstance(MI_VENC_ChnRes_t *pstChnRes, MI_VENC_ChnAttr_t *pstAttr);
static MI_S32 _MI_VENC_CalChnStdBufsize(MI_VENC_ChnRes_t *pstChnRes, MI_U32 *pu32BufSize);
static MI_S32 _MI_VENC_CalChnBufsize(MI_VENC_ChnRes_t *pstChnRes);
static MI_S32 _MI_VENC_CalcMinAllocSize(MI_VENC_ChnRes_t *pstChnRes, MI_U32 *pu32MinAllocSize);
static MI_S32 _MI_VENC_FreeCustMap(MI_VENC_ChnRes_t *pstChnRes);
static MI_S32 _MI_VENC_FreeChnMemory(MI_VENC_ChnRes_t *pstChnRes);
static MI_S32 _MI_VENC_FreeRingPool(MI_VENC_ChnRes_t *pstChnRes);
static MI_S32 _MI_VENC_CreateRingPool(MI_VENC_ChnRes_t *pstChnRes);
static MI_S32 _MI_VENC_AllocBuf(MI_VENC_ChnRes_t *pstChnRes);
static MI_S32 _MI_VENC_SetVui(MI_VENC_ChnRes_t *pstChnRes);
static MI_S32 _MI_VENC_SetRefParam(MI_VENC_ChnRes_t *pstChnRes, MI_VENC_ParamRef_t *pstRefParam);
static noinline MI_S32 _MI_VENC_SetRcParam(MI_VENC_ChnRes_t *pstChnRes, MI_VENC_RcParam_t *pstRcParam);
static MI_S32 _MI_VENC_EnableIdr(MI_VENC_ChnRes_t *pstChnRes);
static MI_S32 _MI_VENC_EnableSliceIrq(MI_VENC_ChnRes_t *pstChnRes);
static MI_S32 _MI_VENC_SetRoiCfg(MI_VENC_ChnRes_t *pstChnRes, MI_U32 u32Index);
static MI_S32 _MI_VENC_SetCustomMap(MI_VENC_ChnRes_t *pstChnRes);
static MI_S32 _MI_VENC_SetCrop(MI_VENC_ChnRes_t *pstChnRes);
static MI_S32 _MI_VENC_SetChnConfig(MI_VENC_ChnRes_t *pstChnRes, MI_U32 u32ChnId);
static MI_S32 _MI_VENC_GetResolution(MI_VENC_ChnAttr_t *pstAttr, MI_U32 *pu32PicWidth, MI_U32 *pu32PicHeight);
static MI_S32 _MI_VENC_SetResolution(MI_VENC_ChnAttr_t *pstAttr, MI_U32 u32PicWidth, MI_U32 u32PicHeight);
static MI_S32 _MI_VENC_GetMaxResolution(MI_VENC_ChnAttr_t *pstAttr, MI_U32 *pu32PicWidth, MI_U32 *pu32PicHeight);
static MI_U32 _MI_VENC_GetMaxAlignWidth(MI_U32 u32Width, MI_VENC_Dev_e eDevType);
static MI_U32 _MI_VENC_GetMaxAlignHeight(MI_U32 u32Height, MI_VENC_Dev_e eDevType);
static void _MI_VENC_ProcessTaskDone(MI_U32 u32ChnId, MI_SYS_BufInfo_t *pstInBuf, mi_sys_ChnInputTaskInfo_t *pstInputTask, MHAL_VENC_EncResult_t *pstEncResult);
static MI_S32 _MI_VENC_VerifyFps(MI_VENC_ChnAttr_t *pstAttr);
static MI_U32 _MI_VENC_ChooseIP(MI_VENC_CHN VeChn, MI_VENC_ChnAttr_t *pstAttr);
static MI_S32 _MI_VENC_ValidateResolution(MI_VENC_ChnAttr_t *pstAttr, MI_VENC_DevRes_t *pstDevRes);
static inline MI_S32 _MI_VENC_ClearRoiAttrIfResChange(MI_U32 u32OriWidth, MI_U32 u32OriHeight, MI_VENC_ChnRes_t *pstChnRes);
static inline MI_S32 _MI_VENC_UpdateResolution(MI_VENC_ChnRes_t *pstChnRes, MI_U16 u16Width, MI_U16 u16Height);
static MI_S32 _MI_VENC_ConfigureEarlyTerminate(MI_VENC_ChnRes_t *pstChnRes, MI_BOOL bEnable);
static MI_S32 _MI_VENC_GetRoiCfg(MI_VENC_ChnRes_t *pstChnRes, MHAL_VENC_RoiMode_e eRoiMode, MHAL_VENC_RoiCfg_t *pstMhalRoiCfg);
static inline MI_S32 _MI_VENC_RestoreChn(MI_VENC_ChnRes_t *pstChnRes);
static inline MI_S32 _MI_VENC_IsFrameLost(MI_VENC_ChnRes_t *pstChnRes, MHAL_VENC_EncResult_t *pstEncResult);
static inline MI_BOOL _MI_VENC_IsSuperFrame(MI_VENC_ChnRes_t *pstChnRes, MHAL_VENC_EncResult_t *pstEncResult);
static MI_S32 _MI_VENC_AbortFrame(MI_VENC_ChnRes_t *pstChnRes, MHAL_VENC_EncResult_t *pstEncResult, MI_BOOL *bReencode);
static MI_S32 _MI_VENC_SetRefMemRingMode(MI_VENC_ChnRes_t *pstChnRes, MI_BOOL bEnable);
static void _MI_VENC_ResetChnRes(MI_VENC_ChnRes_t *pstChnRes);
static inline MI_BOOL _MI_VENC_IsInputRingBufMode(MI_VENC_InputSrcBufferMode_e eInputSrcBufferMode);
static MI_BOOL _MI_VENC_CoherenceCheckRingMode(MI_U32 u32PicHDivideRingH, MI_VENC_InputSrcBufferMode_e eInputSrcBufferMode);
static MHAL_VENC_RingBufferMode_e _MI_VENC_MapInputRingModeMi2Mhal(MI_VENC_InputSrcBufferMode_e eInputSrcBufferMode);
static MI_S32 _MI_VENC_SetInputPortSideBindMsg(MI_VENC_ChnRes_t *pstChnRes);
static MI_S32 _MI_VENC_SetInputPortBufExtConf(MI_VENC_ChnRes_t *pstChnRes);
static void mi_venc_worker_thread_timeout_monitor(long unsigned int data);
static void _MI_VENC_InitChnOsRes(MI_VENC_CHN VeChn);
static void _MI_VENC_DeInitChnOsRes(MI_VENC_CHN VeChn);
static MI_VENC_ChnRes_t *_MI_VENC_AllocChnResHandle(MI_VENC_CHN VeChn);
static MI_S32 _MI_VENC_FreeChnResHandle(MI_VENC_CHN VeChn);
static inline MI_VENC_ChnRes_t *_MI_VENC_GetChnResHandle(MI_VENC_CHN VeChn);
static MI_S32 _MI_VENC_FindChnIdByInOutAddr(MI_VENC_DevRes_t *pstDevRes, MS_U64 phyCurrInBuf, MS_U64 phyCurrOutBuf);
static MI_VENC_TaskInfo_t *_MI_VENC_FindTaskInfoByInOutAddr(MI_VENC_ChnRes_t *pstChnRes, MS_U64 phyCurrInBuf, MS_U64 phyCurrOutBuf);
static MI_S32 _MI_VENC_IMPL_FindChnByInstHandle(MI_VENC_DevId_e eDevId, MHAL_VENC_INST_HANDLE hInst);
static void _MI_VENC_ReleaseRingPoolRecords(MI_VENC_ChnRes_t *pstChnRes);
MI_VENC_TaskInfo_t *_MI_VENC_GetFreeTaskInfo(MI_VENC_ChnRes_t *pstChnRes);
static inline void _MI_VENC_PrintIsrInfo(MI_VENC_DevRes_t *pstDevRes, MI_VENC_ChnRes_t *pstChnRes);
void _MI_VENC_PutTaskInfo(MI_VENC_TaskInfo_t *pstTaskInfo);
void _MI_VENC_AllocChnTaskInfo(MI_VENC_ChnRes_t *pstChnRes);
void _MI_VENC_FreeChnTaskInfo(MI_VENC_ChnRes_t *pstChnRes);
MI_VENC_Irqreturn_t VENC_MHE_ISR(unsigned int irq, void *data);
MI_VENC_Irqreturn_t VENC_MFE_ISR(unsigned int irq, void *data);
MI_VENC_Irqreturn_t VENC_JPE_ISR(unsigned int irq, void *data);
MI_S32 _MI_VENC_HandleIsr(MI_VENC_DevRes_t *pstDevRes, MI_VENC_Dev_e eDevType, MHAL_VENC_EncStatus_t *pEngStatus);
MI_VENC_Irqreturn_t VENC_IP_ISR(int irq, void *data);
static mi_sys_TaskPrepareRes_e _MI_VENC_OnPreProcessInputTask(MHAL_CMDQ_CmdqInterface_t *pstMHALCMDQ, mi_sys_ChnInputTaskInfo_t *pstInputTask, mi_sys_ChnTaskOutBufConfig_t *pstBufConfig, void *pUsrData);
static mi_sys_TaskStatus_e _MI_VENC_EnqueueInputTask(MHAL_CMDQ_CmdqInterface_t *pstMHALCMDQ, mi_sys_ChnInputTaskInfo_t *pstInputTask, mi_sys_ChnOutputTaskInfo_t *pstOutputTask, void *pUsrData);
static MI_S32 _MI_VENC_BarrierInputTask(MHAL_CMDQ_CmdqInterface_t *pstMHALCMDQ, MI_U32 u32ChnId, void *pUsrData);
static mi_sys_TaskStatus_e _MI_VENC_CheckInputTaskStatus(MHAL_CMDQ_CmdqInterface_t *pstMHALCMDQ, mi_sys_ChnInputTaskInfo_t *pstInputTask, MI_U32 u32MillsecAfterTaskEnqueued, void *pUsrData);
static mi_sys_TaskStatus_e _MI_VENC_DequeueInputTask(MHAL_CMDQ_CmdqInterface_t *pstMHALCMDQ, mi_sys_ChnInputTaskInfo_t *pstInputTask, void *pUsrData);
static mi_sys_TaskStatus_e _MI_VENC_CheckOutputTaskStatus(MHAL_CMDQ_CmdqInterface_t *pstMHALCMDQ, mi_sys_ChnOutputTaskInfo_t *pstOutputTask, MI_U32 u32MillsecAfterTaskEnqueued, void *pUsrData);
static mi_sys_TaskStatus_e _MI_VENC_DequeueOutputTask(MHAL_CMDQ_CmdqInterface_t *pstMHALCMDQ, mi_sys_ChnOutputTaskInfo_t *pstOutputTask, void *pUsrData);
MI_BOOL _MI_VENC_NeedIndividualWorkThread(MI_SYS_DRV_HANDLE hDrvHandle, MI_U32 *pu32DummySyncRegAddr, void *pUsrData);
static MI_S32 _MI_VENC_OnGetInputPortBindCapability(MI_SYS_DRV_HANDLE hDrvHandle, mi_sys_BindChnPort_t *pstChnCurInputPort, mi_sys_BindChnPort_t *pstChnPeerOutputPort, mi_sys_PortBindCaps_t *pstPortBindCaps, void *pUsrData);
MI_S32 _MI_VENC_OnGetOutputPortBindCapability(MI_SYS_DRV_HANDLE hDrvHandle, mi_sys_BindChnPort_t *pstChnCurOutputPort, mi_sys_BindChnPort_t *pstChnPeerInputPort, mi_sys_PortBindCaps_t *pstPortBindCaps, void *pUsrData);
MI_S32 _MI_VENC_OnBindInputPort(MI_SYS_DRV_HANDLE hDrvHandle, mi_sys_BindChnPort_t *pstChnCurInputPort, mi_sys_BindChnPort_t *pstChnPeerOutputPort, mi_sys_BindSetting_t *pstBindSetting, void *pUsrData);
MI_S32 _MI_VENC_OnUnBindInputPort(MI_SYS_DRV_HANDLE hDrvHandle, mi_sys_BindChnPort_t *pstChnCurInputPort, mi_sys_BindChnPort_t *pstChnPeerOutputPort, void *pUsrData);
MI_S32 _MI_VENC_OnBindOutputPort(MI_SYS_DRV_HANDLE hDrvHandle, mi_sys_BindChnPort_t *pstChnCurOutputPort, mi_sys_BindChnPort_t *pstChnPeerInputPort, mi_sys_BindSetting_t *pstBindSetting, void *pUsrData);
MI_S32 _MI_VENC_OnUnBindOutputPort(MI_SYS_DRV_HANDLE hDrvHandle, mi_sys_BindChnPort_t *pstChnCurOutputPort, mi_sys_BindChnPort_t *pstChnPeerInputPort, void *pUsrData);
MI_U32 _MI_VENC_OnInputPortFrcChanged(MI_SYS_DRV_HANDLE hDrvHandle, mi_sys_BindChnPort_t *pstChnCurInputPort, mi_sys_FrameRate_t *pstFRC);
static MI_S32 _MI_VENC_OnDumpDevAttr(MI_SYS_DEBUG_HANDLE_t handle, MI_U32 u32DevId, void *pUsrData);
static MI_S32 _MI_VENC_OnDumpChannelAttr(MI_SYS_DEBUG_HANDLE_t handle, MI_U32 u32DevId, void *pUsrData);
static MI_S32 _MI_VENC_OnDumpInputPortAttr(MI_SYS_DEBUG_HANDLE_t handle, MI_U32 u32DevId, void *pUsrData);
static MI_S32 _MI_VENC_OnDumpOutPortAttr(MI_SYS_DEBUG_HANDLE_t handle, MI_U32 u32DevId, void *pUsrData);
static MI_BOOL _MI_VENC_IsHelp(MI_U8 *szArg1);
static MI_S32 _MI_VENC_ProcDbgfsInt(MI_SYS_DEBUG_HANDLE_t handle, MI_U32 u32DevId, MI_U8 argc, MI_U8 **argv, MI_VENC_DbgFsCmd_t *const pstDbgFsCmd, MI_S32 *ps32Value, MI_S32 s32Min, MI_S32 s32Max, char *szHelp);
static MI_S32 _MI_VENC_ProcDumpIn(MI_SYS_DEBUG_HANDLE_t handle, MI_U32 u32DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData);
static MI_S32 _MI_VENC_ProcDumpOut(MI_SYS_DEBUG_HANDLE_t handle, MI_U32 u32DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData);
static MI_S32 _MI_VENC_ProcDumpInBig(MI_SYS_DEBUG_HANDLE_t handle, MI_U32 u32DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData);
static MI_S32 _MI_VENC_ProcDumpDram(MI_SYS_DEBUG_HANDLE_t handle, MI_U32 u32DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData);
static MI_S32 _MI_VENC_ProcDumpCustMap(MI_SYS_DEBUG_HANDLE_t handle, MI_U32 u32DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData);
static MI_S32 _MI_VENC_ProcDropOut(MI_SYS_DEBUG_HANDLE_t handle, MI_U32 u32DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData);
static MI_S32 _MI_VENC_ProcDropIn(MI_SYS_DEBUG_HANDLE_t handle, MI_U32 u32DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData);
static MI_S32 _MI_VENC_ProcDbgSupFrm(MI_SYS_DEBUG_HANDLE_t handle, MI_U32 u32DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData);
static MI_S32 _MI_VENC_ProcDbgFrmLost(MI_SYS_DEBUG_HANDLE_t handle, MI_U32 u32DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData);
static MI_S32 _MI_VENC_ProcDbgGetStream(MI_SYS_DEBUG_HANDLE_t handle, MI_U32 u32DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData);
static MI_S32 _MI_VENC_ProcSetSrchWin(MI_SYS_DEBUG_HANDLE_t handle, MI_U32 u32DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData);
static MI_S32 _MI_VENC_ProcEnableRunSh(MI_SYS_DEBUG_HANDLE_t handle, MI_U32 u32DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData);
static MI_S32 _MI_VENC_ProcEnableRecover(MI_SYS_DEBUG_HANDLE_t handle, MI_U32 u32DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData);
static MI_S32 _MI_VENC_ProcShowAll(MI_SYS_DEBUG_HANDLE_t handle, MI_U32 u32DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData);
static MI_S32 _MI_VENC_ProcFrameCnt(MI_SYS_DEBUG_HANDLE_t handle, MI_U32 u32DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData);
static MI_S32 _MI_VENC_ProcShowOutInfo(MI_SYS_DEBUG_HANDLE_t handle, MI_U32 u32DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData);
static MI_S32 _MI_VENC_DebugSedInfo(MI_SYS_DEBUG_HANDLE_t handle, MI_U32 u32DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData);
static MI_S32 _MI_VENC_ProcFlowStat(MI_SYS_DEBUG_HANDLE_t handle, MI_U32 u32DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData);
static MI_S32 _MI_VENC_OnHelp(MI_SYS_DEBUG_HANDLE_t handle, MI_U32 u32DevId, void *pUsrData);
static MI_VENC_Dev_e _MI_VENC_MappingModType(MI_VENC_ModType_e eModType);
static inline const char *_MI_VENC_IMPL_ActionName(MI_VENC_CHNOPS_e eOps);
void _MI_VENC_IMPL_InitStatTimeInfo(MI_VENC_ChnRes_t *pstChnRes);
static void _MI_VENC_IMPL_UpdateStatTimeInfo(MI_VENC_StatTimeInfo_t *pstStatTimeInfo, MI_U32 u32PipelinelatencyInUS);
void MI_VENC_IMPL_UpdateStatTimeInfo(MI_U32 VeChn, MI_VENC_CHNOPS_e eOps, MI_U32 u32PipelinelatencyInUS);
static MI_S32 _MI_VENC_GetDevIdByCodecType(MI_VENC_Dev_e eDevType, MI_U32 *pu32DevId);
static MI_S32 _MI_VENC_RequestIrq(MI_VENC_DevRes_t *pstDevRes, MI_VENC_Dev_e eDevType);
static MS_S32 _MI_VENC_IMPL_MiSysAlloc(MHAL_VENC_INST_HANDLE hInst, MS_U8 *pu8MMAHeapName, MS_U8 *pu8Name, MS_U32 u32Size, MS_PHYADDR *phyAddr);
static MS_S32 _MI_VENC_IMPL_MiSysFree(MHAL_VENC_INST_HANDLE hInst, MS_PHYADDR phyAddr);
static void *_MI_VENC_IMPL_MiSysMap(MS_PHYADDR u64PhyAddr, MS_U32 u32Size, MS_BOOL bCache);
static void _MI_VENC_IMPL_MiSysUnMap(void *pVirtAddr);
static MS_S32 _MI_VENC_IMPL_MiSysVFlushInvCache(void *pVirtAddr, MI_U32 u32Size);
static MS_S32 _MI_VENC_IMPL_MiSysGetModuleMMaHeapName(MS_U8 *pu8MmaHeapName, MS_U32 u32BufferSize, MHAL_VENC_HEAP_TYPE_e eHeapType);
static MS_S32 _MI_VENC_IMPL_MiSysSetMiuProtectMMa(MS_U8 *pu8MmaHeapName, MS_U32 *pu32ProtectId, MS_U32 u32ClientIdNum, MS_BOOL bEnable);
static MI_S32 _MI_VENC_CreateMiDevice(MI_U32 u32DevId, MI_VENC_Dev_e eDevType);
static MI_S32 _MI_VENC_CreateMhalDevice(MI_U32 u32DevId, MI_VENC_Dev_e eDevType);
static MI_S32 _MI_VENC_CreateDevice(void);
static void _MI_VENC_IMPL_InitModRes(void);
void MI_VENC_IMPL_Init(void);
static MI_S32 _MI_VENC_StopMiDevice(MI_U32 u32DevId);
static MI_S32 _MI_VENC_DestroyMiDevice(MI_U32 u32DevId);
static MI_S32 _MI_VENC_DestroyMhalDevice(MI_U32 u32DevId, MI_VENC_Dev_e eDevType);
static MI_S32 _MI_VENC_DestroyDevice(void);
void MI_VENC_IMPL_DeInit(void);
MS_S32 MHAL_VENC_CreateDevice(MI_VENC_DevRes_t *pstDevRes, MI_VENC_Dev_e eDevType, MHAL_VENC_DEV_HANDLE *phDev);
MS_S32 MHAL_VENC_DestroyDevice(MI_VENC_DevRes_t *pstDevRes, MI_VENC_Dev_e eDevType);
MS_S32 MHAL_VENC_SetDevConfig(MI_VENC_DevRes_t *pstDevRes, MI_VENC_Dev_e eDevType, MHAL_VENC_IDX eIdx, MHAL_VENC_Param_t *pstParam);
MS_S32 MHAL_VENC_GetDevConfig(MI_VENC_DevRes_t *pstDevRes, MI_VENC_Dev_e eDevType, MHAL_VENC_IDX eIdx, MHAL_VENC_Param_t *pstParam);
MS_S32 MHAL_VENC_CreateInstance(MI_VENC_DevRes_t *pstDevRes, MI_VENC_Dev_e eDevType, MHAL_VENC_INST_HANDLE *phInst);
MS_S32 MHAL_VENC_DestroyInstance(MI_VENC_ChnRes_t *pstChnRes);
MS_S32 MHAL_VENC_QueryBufSize(MI_VENC_ChnRes_t *pstChnRes, MHAL_VENC_InternalBuf_t *pstSize);
MS_S32 MHAL_VENC_SetParam(MI_VENC_ChnRes_t *pstChnRes, MHAL_VENC_IDX eType, MHAL_VENC_Param_t *pstParam);
MS_S32 MHAL_VENC_GetParam(MI_VENC_ChnRes_t *pstChnRes, MHAL_VENC_IDX eType, MHAL_VENC_Param_t *pstParam);
MS_S32 MHAL_VENC_GetEngStatus(MI_VENC_DevRes_t *pstDevRes, MI_VENC_Dev_e eDevType, MHAL_VENC_EncStatus_t *pstEncStatus);
MS_S32 MHAL_VENC_CheckInstanceStatus(MI_VENC_ChnRes_t *pstChnRes, MHAL_VENC_InstanceStatus_e *penStatus);
MS_S32 MHAL_VENC_EncodeCancel(MI_VENC_ChnRes_t *pstChnRes);
MS_S32 MHAL_VENC_EncodeOneFrame(MI_VENC_ChnRes_t *pstChnRes, MHAL_VENC_InOutBuf_t *pInOutBuf);
MS_S32 MHAL_VENC_EncodeAddOutBuff(MI_VENC_DevRes_t *pstDevRes, MI_VENC_Dev_e eDevType, MHAL_VENC_AddOutBuf_t *pstAddOutBuf);
MS_S32 MHAL_VENC_BarrierOneFrame(MI_VENC_ChnRes_t *pstChnRes, void *pCmdQ);
MS_S32 MHAL_VENC_IsrProc(MI_VENC_DevRes_t *pstDevRes, MI_VENC_Dev_e eDevType);
MS_S32 MHAL_VENC_EncDone(MI_VENC_ChnRes_t *pstChnRes, MHAL_VENC_EncResult_t *pstEncRet);
MI_S32 MI_VENC_IMPL_CreateChn(MI_VENC_CHN VeChn, MI_VENC_ChnAttr_t *pstAttr);
MI_S32 MI_VENC_IMPL_DestroyChn(MI_VENC_CHN VeChn);
MI_S32 MI_VENC_IMPL_ResetChn(MI_VENC_CHN VeChn);
MI_S32 MI_VENC_IMPL_StartRecvPic(MI_VENC_CHN VeChn);
MI_S32 MI_VENC_IMPL_StartRecvPicEx(MI_VENC_CHN VeChn, MI_VENC_RecvPicParam_t *pstRecvParam);
MI_S32 MI_VENC_IMPL_StopRecvPic(MI_VENC_CHN VeChn);
MI_S32 MI_VENC_IMPL_Query(MI_VENC_CHN VeChn, MI_VENC_ChnStat_t *pstStat);
MI_S32 MI_VENC_IMPL_SetChnAttr(MI_VENC_CHN VeChn, MI_VENC_ChnAttr_t *pstAttr);
MI_S32 MI_VENC_IMPL_GetChnAttr(MI_VENC_CHN VeChn, MI_VENC_ChnAttr_t *pstAttr);
MI_S32 MI_VENC_IMPL_GetStream(MI_VENC_CHN VeChn, MI_VENC_Stream_t *pstStream, MI_S32 s32MilliSec);
MI_S32 MI_VENC_IMPL_ReleaseStream(MI_VENC_CHN VeChn, MI_VENC_Stream_t *pstStream);
MI_S32 MI_VENC_IMPL_InsertUserData(MI_VENC_CHN VeChn, MI_U8 *pu8Data, MI_U32 u32Len);
MI_S32 MI_VENC_IMPL_SetMaxStreamCnt(MI_VENC_CHN VeChn, MI_U32 u32MaxStrmCnt);
MI_S32 MI_VENC_IMPL_GetMaxStreamCnt(MI_VENC_CHN VeChn, MI_U32 *pu32MaxStrmCnt);
MI_S32 MI_VENC_IMPL_RequestIdr(MI_VENC_CHN VeChn, MI_BOOL bInstant);
MI_S32 MI_VENC_IMPL_EnableIdr(MI_VENC_CHN VeChn, MI_BOOL bEnableIdr);
MI_S32 MI_VENC_IMPL_SetH264IdrPicId(MI_VENC_CHN VeChn, MI_VENC_H264IdrPicIdCfg_t *pstH264eIdrPicIdCfg);
MI_S32 MI_VENC_IMPL_GetH264IdrPicId(MI_VENC_CHN VeChn, MI_VENC_H264IdrPicIdCfg_t *pstH264eIdrPicIdCfg);
MI_S32 MI_VENC_IMPL_GetPollData(MI_VENC_CHN VeChn, void **pPrivate);
MI_S32 MI_VENC_IMPL_PutPollData(MI_VENC_CHN VeChn);
MI_S32 MI_VENC_IMPL_GetRingPoolHandle(MI_VENC_CHN VeChn, MI_HANDLE *pHandle);
MI_S32 MI_VENC_IMPL_SetRoiCfg(MI_VENC_CHN VeChn, MI_VENC_RoiCfg_t *pstVencRoiCfg);
MI_S32 MI_VENC_IMPL_GetRoiCfg(MI_VENC_CHN VeChn, MI_U32 u32Index, MI_VENC_RoiCfg_t *pstVencRoiCfg);
MI_S32 MI_VENC_IMPL_SetRoiBgFrameRate(MI_VENC_CHN VeChn, MI_VENC_RoiBgFrameRate_t *pstRoiBgFrmRate);
MI_S32 MI_VENC_IMPL_GetRoiBgFrameRate(MI_VENC_CHN VeChn, MI_VENC_RoiBgFrameRate_t *pstRoiBgFrmRate);
MI_S32 MI_VENC_IMPL_SetH264SliceSplit(MI_VENC_CHN VeChn, MI_VENC_ParamH264SliceSplit_t *pstSliceSplit);
MI_S32 MI_VENC_IMPL_GetH264SliceSplit(MI_VENC_CHN VeChn, MI_VENC_ParamH264SliceSplit_t *pstSliceSplit);
MI_S32 MI_VENC_IMPL_SetH264InterPred(MI_VENC_CHN VeChn, MI_VENC_ParamH264InterPred_t *pstH264InterPred);
MI_S32 MI_VENC_IMPL_GetH264InterPred(MI_VENC_CHN VeChn, MI_VENC_ParamH264InterPred_t *pstH264InterPred);
MI_S32 MI_VENC_IMPL_SetH264IntraPred(MI_VENC_CHN VeChn, MI_VENC_ParamH264IntraPred_t *pstH264IntraPred);
MI_S32 MI_VENC_IMPL_GetH264IntraPred(MI_VENC_CHN VeChn, MI_VENC_ParamH264IntraPred_t *pstH264IntraPred);
MI_S32 MI_VENC_IMPL_SetH264Trans(MI_VENC_CHN VeChn, MI_VENC_ParamH264Trans_t *pstH264Trans);
MI_S32 MI_VENC_IMPL_GetH264Trans(MI_VENC_CHN VeChn, MI_VENC_ParamH264Trans_t *pstH264Trans);
MI_S32 MI_VENC_IMPL_SetH264Entropy(MI_VENC_CHN VeChn, MI_VENC_ParamH264Entropy_t *pstH264EntropyEnc);
MI_S32 MI_VENC_IMPL_GetH264Entropy(MI_VENC_CHN VeChn, MI_VENC_ParamH264Entropy_t *pstH264EntropyEnc);
MI_S32 MI_VENC_IMPL_SetH264Dblk(MI_VENC_CHN VeChn, MI_VENC_ParamH264Dblk_t *pstH264Dblk);
MI_S32 MI_VENC_IMPL_GetH264Dblk(MI_VENC_CHN VeChn, MI_VENC_ParamH264Dblk_t *pstH264Dblk);
MI_S32 MI_VENC_IMPL_SetH264Vui(MI_VENC_CHN VeChn, MI_VENC_ParamH264Vui_t *pstH264Vui);
MI_S32 MI_VENC_IMPL_GetH264Vui(MI_VENC_CHN VeChn, MI_VENC_ParamH264Vui_t *pstH264Vui);
MI_S32 MI_VENC_IMPL_SetH265SliceSplit(MI_VENC_CHN VeChn, MI_VENC_ParamH265SliceSplit_t *pstSliceSplit);
MI_S32 MI_VENC_IMPL_GetH265SliceSplit(MI_VENC_CHN VeChn, MI_VENC_ParamH265SliceSplit_t *pstSliceSplit);
MI_S32 MI_VENC_IMPL_SetH265InterPred(MI_VENC_CHN VeChn, MI_VENC_ParamH265InterPred_t *pstH265InterPred);
MI_S32 MI_VENC_IMPL_GetH265InterPred(MI_VENC_CHN VeChn, MI_VENC_ParamH265InterPred_t *pstH265InterPred);
MI_S32 MI_VENC_IMPL_SetH265IntraPred(MI_VENC_CHN VeChn, MI_VENC_ParamH265IntraPred_t *pstH265IntraPred);
MI_S32 MI_VENC_IMPL_GetH265IntraPred(MI_VENC_CHN VeChn, MI_VENC_ParamH265IntraPred_t *pstH265IntraPred);
MI_S32 MI_VENC_IMPL_SetH265Trans(MI_VENC_CHN VeChn, MI_VENC_ParamH265Trans_t *pstH265Trans);
MI_S32 MI_VENC_IMPL_GetH265Trans(MI_VENC_CHN VeChn, MI_VENC_ParamH265Trans_t *pstH265Trans);
MI_S32 MI_VENC_IMPL_SetH265Dblk(MI_VENC_CHN VeChn, MI_VENC_ParamH265Dblk_t *pstH265Dblk);
MI_S32 MI_VENC_IMPL_GetH265Dblk(MI_VENC_CHN VeChn, MI_VENC_ParamH265Dblk_t *pstH265Dblk);
MI_S32 MI_VENC_IMPL_SetH265Vui(MI_VENC_CHN VeChn, MI_VENC_ParamH265Vui_t *pstH265Vui);
MI_S32 MI_VENC_IMPL_GetH265Vui(MI_VENC_CHN VeChn, MI_VENC_ParamH265Vui_t *pstH265Vui);
MI_S32 MI_VENC_IMPL_SetJpegParam(MI_VENC_CHN VeChn, MI_VENC_ParamJpeg_t *pstJpegParam);
MI_S32 MI_VENC_IMPL_GetJpegParam(MI_VENC_CHN VeChn, MI_VENC_ParamJpeg_t *pstJpegParam);
MI_S32 MI_VENC_IMPL_SetRcParam(MI_VENC_CHN VeChn, MI_VENC_RcParam_t *pstRcParam);
MI_S32 MI_VENC_IMPL_GetRcParam(MI_VENC_CHN VeChn, MI_VENC_RcParam_t *pstRcParam);
MI_S32 MI_VENC_IMPL_SetModParam(MI_VENC_ModParam_t *pstModParam);
MI_S32 MI_VENC_IMPL_GetModParam(MI_VENC_ModParam_t *pstModParam);
MI_S32 MI_VENC_IMPL_SetRefParam(MI_VENC_CHN VeChn, MI_VENC_ParamRef_t *pstRefParam);
MI_S32 MI_VENC_IMPL_GetRefParam(MI_VENC_CHN VeChn, MI_VENC_ParamRef_t *pstRefParam);
MI_S32 MI_VENC_IMPL_SetCrop(MI_VENC_CHN VeChn, MI_VENC_CropCfg_t *pstCropCfg);
MI_S32 MI_VENC_IMPL_GetCrop(MI_VENC_CHN VeChn, MI_VENC_CropCfg_t *pstCropCfg);
MI_S32 MI_VENC_IMPL_SetFrameLostStrategy(MI_VENC_CHN VeChn, MI_VENC_ParamFrameLost_t *pstFrmLostParam);
MI_S32 MI_VENC_IMPL_GetFrameLostStrategy(MI_VENC_CHN VeChn, MI_VENC_ParamFrameLost_t *pstFrmLostParam);
MI_S32 MI_VENC_IMPL_SetSuperFrameCfg(MI_VENC_CHN VeChn, MI_VENC_SuperFrameCfg_t *pstSuperFrmParam);
MI_S32 MI_VENC_IMPL_GetSuperFrameCfg(MI_VENC_CHN VeChn, MI_VENC_SuperFrameCfg_t *pstSuperFrmParam);
MI_S32 MI_VENC_IMPL_SetRcPriority(MI_VENC_CHN VeChn, MI_VENC_RcPriority_e *peRcPriority);
MI_S32 MI_VENC_IMPL_GetRcPriority(MI_VENC_CHN VeChn, MI_VENC_RcPriority_e *peRcPriority);
MI_S32 MI_VENC_IMPL_GetChnDevid(MI_VENC_CHN VeChn, MI_U32 *pu32Devid);
MI_S32 MI_VENC_IMPL_SetInputSourceConfig(MI_VENC_CHN VeChn, MI_VENC_InputSourceConfig_t *pstInputSourceConfig);
MI_S32 MI_VENC_IMPL_ApplyCustomMap(MI_VENC_CHN VeChn, MI_PHY phyAddr);
MI_S32 MI_VENC_IMPL_GetLastHistoStaticInfo(MI_VENC_CHN VeChn, MI_VENC_FrameHistoStaticInfo_t *pFrameHistoStaticInfo);
MI_S32 MI_VENC_IMPL_AllocCustomMaps(MI_VENC_CHN VeChn, MI_PHY *pPhyAddr, MI_U32 *pu32MaxSize);
MI_S32 MI_VENC_IMPL_SetAdvCustRcAttr(MI_VENC_CHN VeChn, MI_VENC_AdvCustRcAttr_t *pstAdvCustRcAttr);
MI_S32 MI_VENC_IMPL_FreeCustMap(MI_VENC_CHN VeChn);
MI_S32 MI_VENC_IMPL_SetSmartDetInfo(MI_VENC_CHN VeChn, MI_VENC_SmartDetInfo_t *pstSmartDetInfo);
MI_S32 MI_VENC_IMPL_SetIntraRefresh(MI_VENC_CHN VeChn, MI_VENC_IntraRefresh_t *pstIntraRefresh);
MI_S32 MI_VENC_IMPL_GetIntraRefresh(MI_VENC_CHN VeChn, MI_VENC_IntraRefresh_t *pstIntraRefresh);
MI_S32 MI_VENC_IMPL_InitDev(MI_VENC_InitParam_t *pstInitParam);
MI_S32 MI_VENC_IMPL_DeInitDev(void);

int reencode_dqf = 8;
int reencode_dqp = 4;
int reencode_max_cnt = 4;
int discard_dqf = 8;
int discard_dqp = 4;
int discard_max_cnt = 4;
int frm_lost_win = 6;
char mock_in[64];
char mock_out[64];
module_param(reencode_dqf, int, 0644);
module_param(reencode_dqp, int, 0644);
module_param(reencode_max_cnt, int, 0644);
module_param(discard_dqf, int, 0644);
module_param(discard_dqp, int, 0644);
module_param(discard_max_cnt, int, 0644);
module_param(frm_lost_win, int, 0644);
module_param_string(mock_in, mock_in, sizeof(mock_in), 0644);
module_param_string(mock_out, mock_out, sizeof(mock_out), 0644);

bool use_anti_tamper;
bool h264_height_16x;
module_param(use_anti_tamper, bool, 0644);
module_param(h264_height_16x, bool, 0644);

int use_ring_ref;
int max_width = 3840;
int max_height = 2160;
int max_h26x_task = 1;
int max_jpe_task = 2;
module_param(use_ring_ref, int, 0644);
module_param(max_width, int, 0644);
module_param(max_height, int, 0644);
module_param(max_h26x_task, int, 0644);
module_param(max_jpe_task, int, 0644);

char fw_path[128];
module_param_string(fw_path, fw_path, sizeof(fw_path), 0644);
bool mi_timeout_reset;
bool out_pos_reset = 1;
module_param(mi_timeout_reset, bool, 0644);
module_param(out_pos_reset, bool, 0644);

static MI_VENC_DbgFsCmd_t *pstProcDumpIn;
static MI_VENC_DbgFsCmd_t *pstProcDumpInBig;
static MI_VENC_DbgFsCmd_t *pstProcDumpOut;
static MI_VENC_DbgFsCmd_t *pstProcShowAll;
static MI_VENC_DbgFsCmd_t *pstProcFrameCnt;
static MI_VENC_DbgFsCmd_t *pstProcDropOut;
static MI_VENC_DbgFsCmd_t *pstProcDbgSupFrm;
static MI_VENC_DbgFsCmd_t *pstProcDbgFrmLost;
static MI_VENC_DbgFsCmd_t *pstProcDumpDram;
static MI_VENC_DbgFsCmd_t *pstProcDumpCustMap;
static MI_VENC_DbgFsCmd_t *pstProcEnableRunShellScirpt;
static MI_VENC_DbgFsCmd_t *pstProcEnableRecover;
static MI_VENC_DbgFsCmd_t *pstProcShowOutInfo;
static MI_VENC_DbgFsCmd_t *pstProcDbgGetStream;
static MI_VENC_DbgFsCmd_t *pstProcDropIn;
static MI_VENC_DbgFsCmd_t *pstProcSrchWin;
static MI_VENC_DbgFsCmd_t *pstProcDebugSedInfo;
static MI_VENC_DbgFsCmd_t *pstProcDebugSramInfo;
static MI_VENC_DbgFsCmd_t *pstProcFlowStat;
static MI_VENC_DbgFsCmd_t *pstProcForceReset;

static MI_VENC_ModRes_t _stModRes;

static MI_U32 thread_priority = 99;
module_param(thread_priority, int, 0644);
MODULE_PARM_DESC(thread_priority, "set venc work thread priority");

static MHAL_VENC_Drv_t stDrvMhe = {
    .CreateDevice = MHAL_MHE_CreateDevice,
    .DestroyDevice = MHAL_MHE_DestroyDevice,
    .SetDevConfig = MHAL_MHE_SetDevConfig,
    .GetDevConfig = MHAL_MHE_GetDevConfig,
    .IsrProc = MHAL_MHE_IsrProc,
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

static MHAL_VENC_Drv_t stDrvMfe = {
    .CreateDevice = MHAL_MFE_CreateDevice,
    .DestroyDevice = MHAL_MFE_DestroyDevice,
    .SetDevConfig = MHAL_MFE_SetDevConfig,
    .GetDevConfig = MHAL_MFE_GetDevConfig,
    .IsrProc = MHAL_MFE_IsrProc,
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

static MHAL_VENC_Drv_t stDrvJpe = {
    .CreateDevice = MHAL_JPE_CreateDevice,
    .DestroyDevice = MHAL_JPE_DestroyDevice,
    .GetDevConfig = MHAL_JPE_GetDevConfig,
    .IsrProc = MHAL_JPE_IsrProc,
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

const MHAL_VENC_DevConfig_t astMHalDevConfig[E_MI_VENC_DEV_MAX] = {
    [E_MI_VENC_DEV_H264] = {VENC_IP_ISR, 0, &stDrvMfe, "mfe0", 664062},
    [E_MI_VENC_DEV_H265] = {VENC_IP_ISR, 0, &stDrvMhe, "mhe0", 539062},
    [E_MI_VENC_DEV_JPEG] = {VENC_IP_ISR, 0, &stDrvJpe, "jpeg", 489600},
};

static MHAL_VENC_ModuleConfig_t _astMhalModuleCfg[E_MI_VENC_MODTYPE_MAX] = {
    [E_MI_VENC_MODTYPE_H264E] = {"H264", 16, E_MHAL_VENC_264_CROP},
    [E_MI_VENC_MODTYPE_H265E] = {"H265", 16, E_MHAL_VENC_265_CROP},
    [E_MI_VENC_MODTYPE_JPEGE] = {"JPGE", 16, E_MHAL_VENC_JPEG_CROP},
};

static MI_VENC_DbgFsGlobalInfo_t _stDbgFsGlobal = {
    .s32ShowAllDev = 1,
};

static _MI_VENC_DevArray_t _stDevArray[E_MI_SYS_CHIP_IDX_I6B0 + 1] = {
    [E_MI_SYS_CHIP_IDX_I5] = {"I5", {{E_MI_VENC_DEV_H264, 0}, {E_MI_VENC_DEV_H265, 0}, {E_MI_VENC_DEV_JPEG, 1}}},
    [E_MI_SYS_CHIP_IDX_I6] = {"I6", {{E_MI_VENC_DEV_H264, 0}, {E_MI_VENC_DEV_H265, 0}, {E_MI_VENC_DEV_JPEG, 1}}},
    [E_MI_SYS_CHIP_IDX_I2M] = {"I2M", {{E_MI_VENC_DEV_JPEG, 1}, {E_MI_VENC_DEV_MAX, 0}}},
    [E_MI_SYS_CHIP_IDX_I6E] = {"I6E", {{E_MI_VENC_DEV_H264, 0}, {E_MI_VENC_DEV_H265, 0}, {E_MI_VENC_DEV_JPEG, 1}}},
    [E_MI_SYS_CHIP_IDX_I6B0] = {"I6b0", {{E_MI_VENC_DEV_H264, 0}, {E_MI_VENC_DEV_H265, 0}, {E_MI_VENC_DEV_JPEG, 1}}},
};

static MI_VENC_FlowInfo_t _astFlowInfo[E_MI_VENC_FLOW_ID_MAX] = {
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

static MI_VENC_DbgFsCmd_t _astDbgFsCmds[] = {
    {"dump_in", 3, _MI_VENC_ProcDumpIn, &pstProcDumpIn},
    {"dump_in_big", 3, _MI_VENC_ProcDumpInBig, &pstProcDumpInBig},
    {"dump_out", 3, _MI_VENC_ProcDumpOut, &pstProcDumpOut},
    {"show_all", 1, _MI_VENC_ProcShowAll, &pstProcShowAll},
    {"frame_cnt", 1, _MI_VENC_ProcFrameCnt, &pstProcFrameCnt},
    {"drop_out", 2, _MI_VENC_ProcDropOut, &pstProcDropOut},
    {"drop_in", 2, _MI_VENC_ProcDropIn, &pstProcDropIn},
    {"dbg_supfrm", 2, _MI_VENC_ProcDbgSupFrm, &pstProcDbgSupFrm},
    {"dbg_frmlost", 2, _MI_VENC_ProcDbgFrmLost, &pstProcDbgFrmLost},
    {"dump_dram", 2, _MI_VENC_ProcDumpDram, &pstProcDumpDram},
    {"dump_map", 3, _MI_VENC_ProcDumpCustMap, &pstProcDumpCustMap},
    {"run_sh", 2, _MI_VENC_ProcEnableRunSh, &pstProcEnableRunShellScirpt},
    {"en_recover", 2, _MI_VENC_ProcEnableRecover, &pstProcEnableRecover},
    {"show_out", 1, _MI_VENC_ProcShowOutInfo, &pstProcShowOutInfo},
    {"dbg_getout", 2, _MI_VENC_ProcDbgGetStream, &pstProcDbgGetStream},
    {"search_window", 3, _MI_VENC_ProcSetSrchWin, &pstProcSrchWin},
    {"debug_sed", 4, _MI_VENC_DebugSedInfo, &pstProcDebugSedInfo},
    {"flow_stat", 2, _MI_VENC_ProcFlowStat, &pstProcFlowStat},
};

static mi_sys_ChipIdx_e _eCurrChipIdx = E_MI_SYS_CHIP_IDX_MAX;

static MI_VENC_DbgFsInfo_t _stDbgFsInfo[E_MI_VENC_DEV_ID_MAX] = {
    [E_MI_VENC_DEV_ID_H26x] = {.s32EnableRecover = 1},
    [E_MI_VENC_DEV_ID_JPEG] = {.s32EnableRecover = 1},
};

static void _MI_VENC_IMPL_ReleaseFd(MI_COMMON_PollFile_t *c)
{
    MI_VENC_ChnRes_t *pstChnRes;

    MI_VENC_BUG_ON(1057, !c);
    pstChnRes = (MI_VENC_ChnRes_t *)c->private;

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
    MI_VENC_ChnRes_t *pstChnRes = c ? (MI_VENC_ChnRes_t *)c->private : NULL;

    if (pstChnRes && pstChnRes->pstPollFile)
    {
        CamOsTsemDown(&pstChnRes->stPollSemlock);
        if (pstChnRes->pstPollFile && pstChnRes->hRingPoolHandle)
        {
            if (pstChnRes->bNextFreehtmpRingPoolHandle && pstChnRes->htmpRingPoolHandle)
            {
                mi_sys_Ringpool_GetRecordUnreadNum(pstChnRes->htmpRingPoolHandle, FALSE, &pstChnRes->u32RingBufUnreadCount);
            }
            else
            {
                mi_sys_Ringpool_GetRecordUnreadNum(pstChnRes->hRingPoolHandle, FALSE, &pstChnRes->u32RingBufUnreadCount);
            }
            if (pstChnRes->stDbgFsChnInfo.s32DbgLevelGetStream > 1)
            {
                MI_SYS_LOG_IMPL_PrintLog("\033[1;32m`%s[%d]: chn%u u32RingBufUnreadCount%u\n\033[0m", __FUNCTION__, 1087,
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
        }
        CamOsTsemUp(&pstChnRes->stPollSemlock);
    }
    return ePollFlag;
}

static void _MI_VENC_IMPL_SetPollState(MI_VENC_ChnRes_t *pstChnRes)
{
    if (pstChnRes && pstChnRes->pstPollFile)
    {
        MI_COMMON_WakeUpClient(pstChnRes->pstPollFile);
    }
}

static void _MI_VENC_InitStatTimeIntvl(MI_VENC_StatTimeInfo_t *pstStatTimeIntvl)
{
    memset(pstStatTimeIntvl, 0, sizeof(MI_VENC_StatTimeInfo_t));
    pstStatTimeIntvl->u64MinTimeInUS = (MI_U64)-1;
}

static void _MI_VENC_AutoUpdateStatTimeIntvl(MI_BOOL bEnable, MI_VENC_StatTimeInfo_t *pstStatTimeIntvl)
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

static void _MI_VENC_StartRecordStatTimeIntvl(MI_BOOL bEnable, MI_VENC_StatTimeInfo_t *pstStatTimeIntvl)
{
    if (bEnable)
    {
        pstStatTimeIntvl->u64PreTimeInUS = mi_sys_get_boot_time_in_ns() / 1000;
        pstStatTimeIntvl->bStartRecord = TRUE;
    }
}

static void _MI_VENC_EndRecordStatTimeIntvl(MI_BOOL bEnable, MI_VENC_StatTimeInfo_t *pstStatTimeIntvl)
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

static inline void _MI_VENC_InitFlowStatTimeIntvl(MI_VENC_ChnRes_t *pstChnRes)
{
    int i;

    for (i = 0; i < E_MI_VENC_FLOW_ID_MAX; i++)
    {
        _MI_VENC_InitStatTimeIntvl(&pstChnRes->stDbgFsChnInfo.astFlowStatTimeIntvl[i]);
    }
}

static inline const char *_MI_VENC_GetFlowNameById(MI_VENC_FlowId_e eFlowId)
{
    int i;

    for (i = 0; i < E_MI_VENC_FLOW_ID_MAX; i++)
    {
        if (i == eFlowId)
        {
            return _astFlowInfo[i].szName;
        }
    }

    DBG_ERR(1196, "invalid flow id:%d\n", eFlowId);
    MI_VENC_BUG(1197);
    return NULL;
}

static inline MS_S32 _MI_VENC_DumpInputBufIfOutputRaised(MI_VENC_ChnRes_t *pstChnRes, MI_SYS_BufInfo_t *pstInBuf, MHAL_VENC_EncResult_t *pstEncResult)
{
    MI_VENC_DevRes_t *pstDevRes = pstChnRes->pstDevRes;

    if (pstEncResult->u32OutputBufUsed >= pstChnRes->u32PrevSize * 2 && E_MHAL_VENC_REF_TYPE_BASE_IDR != pstEncResult->stFrameInfo.eRefType)
    {
        if (pstChnRes->stDbgFsChnInfo.s32DumpBigIn > 0)
        {
            char szFn[128] = {0};
            MI_U64 u64Pts = 0;

            mi_sys_GetCurPts(&u64Pts);
            CamOsSnprintf(szFn, sizeof(szFn), "%s/input_big_res%dx%d_dev%dchn%02d_seq%03d_pixelFormat%u_pts%llu.yuv",
                          pstChnRes->stDbgFsChnInfo.szDumpBigInPath, pstInBuf->stFrameData.u16Width,
                          pstInBuf->stFrameData.u16Height, pstDevRes->u32DevId, pstChnRes->u32ChnId,
                          (MI_S32)pstChnRes->u64SeqNum, pstInBuf->stFrameData.ePixelFormat, u64Pts);

            pstInBuf->stFrameData.pVirAddr[0] =
                mi_sys_Vmap(pstInBuf->stFrameData.phyAddr[0], pstInBuf->stFrameData.u32BufSize, TRUE);
            _MI_VENC_MapMemToFile(szFn, pstInBuf->stFrameData.pVirAddr[0], pstInBuf->stFrameData.u32BufSize);
            mi_sys_VFlushInvCache(pstInBuf->stFrameData.pVirAddr[0], pstInBuf->stFrameData.u32BufSize);
            mi_sys_UnVmap(pstInBuf->stFrameData.pVirAddr[0]);
            pstInBuf->stFrameData.pVirAddr[0] = NULL;
            pstChnRes->stDbgFsChnInfo.s32DumpBigIn--;
        }
    }

    return MI_SUCCESS;
}

static inline MS_S32 _MI_VENC_DumpInputBuf(MI_VENC_ChnRes_t *pstChnRes, MI_SYS_BufInfo_t *pstInBuf)
{
    MI_VENC_DevRes_t *pstDevRes = pstChnRes->pstDevRes;

    if (pstChnRes->stDbgFsChnInfo.s32DumpIn > 0)
    {
        char szFn[128] = {0};
        MI_U64 u64Pts = 0;

        mi_sys_GetCurPts(&u64Pts);
        CamOsSnprintf(szFn, sizeof(szFn), "%s/input_res%dx%d_dev%dchn%02d_seq%03d_pixelFormat%u_pts%llu.yuv",
                      pstChnRes->stDbgFsChnInfo.szDumpInPath, pstInBuf->stFrameData.u16Width,
                      pstInBuf->stFrameData.u16Height, pstDevRes->u32DevId, pstChnRes->u32ChnId,
                      (MI_S32)pstChnRes->u64SeqNum, pstInBuf->stFrameData.ePixelFormat, u64Pts);

        pstInBuf->stFrameData.pVirAddr[0] =
            mi_sys_Vmap(pstInBuf->stFrameData.phyAddr[0], pstInBuf->stFrameData.u32BufSize, TRUE);
        _MI_VENC_MapMemToFile(szFn, pstInBuf->stFrameData.pVirAddr[0], pstInBuf->stFrameData.u32BufSize);
        mi_sys_VFlushInvCache(pstInBuf->stFrameData.pVirAddr[0], pstInBuf->stFrameData.u32BufSize);
        mi_sys_UnVmap(pstInBuf->stFrameData.pVirAddr[0]);
        pstInBuf->stFrameData.pVirAddr[0] = NULL;
        pstChnRes->stDbgFsChnInfo.s32DumpIn--;
    }

    return MI_SUCCESS;
}

static inline MS_S32 _MI_VENC_DumpOutputBuf(MI_VENC_ChnRes_t *pstChnRes, void *pVir, MI_U32 u32Size)
{
    MI_VENC_DevRes_t *pstDevRes = pstChnRes->pstDevRes;

    if (pstChnRes->stDbgFsChnInfo.s32DumpOut > 0)
    {
        char szFn[128] = {0};
        MI_VENC_BufFullRecord_t *pstRecord;
        MI_VENC_BufFullRecord_t *pstTmpRecord;

        if (E_MI_VENC_DEV_ID_JPEG == pstDevRes->u32DevId)
        {
            MI_U64 u64Pts = 0;

            mi_sys_GetCurPts(&u64Pts);
            CamOsSnprintf(szFn, sizeof(szFn), "%s/output_dev%dchn%02d_seq%u_pts%llu.jpeg", pstChnRes->stDbgFsChnInfo.szDumpOutPath,
                          pstDevRes->u32DevId, pstChnRes->u32ChnId, pstChnRes->u32OutFrameCnt, u64Pts);
        }
        else
        {
            CamOsSnprintf(szFn, sizeof(szFn), "%s", pstChnRes->stDbgFsChnInfo.szDumpOutPath);
        }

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
    }

    return MI_SUCCESS;
}

static inline MI_S32 _MI_VENC_DumpCustMap(MI_VENC_ChnRes_t *pstChnRes)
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
        DBG_WRN(1310, "can't find available map\n");
        return MI_ERR_VENC_UNDEFINED;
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
        DBG_ERR(1326, "Chn%d cust map:%d un-maped\n", pstChnRes->u32ChnId, index);
        return MI_ERR_VENC_UNDEFINED;
    }

    CamOsSnprintf(szFn, sizeof(szFn), "%s/cust_map_chn%02d_seq%03d_pts%x_%d.bin", pstChnRes->stDbgFsChnInfo.szDumpCustMapPath,
                  pstChnRes->u32ChnId, (MI_S32)pstChnRes->u64SeqNum, (MI_U32)u64pts, index);


    DBG_WRN(1334, "dump CustMap%d phy[0x%llx] virt[0x%p] size[0x%x]\n", index, phyAddr, pVirAddr, u32BufSize);
    _MI_VENC_MapMemToFile(szFn, pVirAddr, u32BufSize);

    return MI_SUCCESS;
}

static void _MI_VENC_ReportDevFps(MI_VENC_Utilization_t *pstUtil, void *pUser)
{
    MI_VENC_DevRes_t *pstDevRes = (MI_VENC_DevRes_t *)pUser;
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

static void _MI_VENC_ReportChnFps(MI_VENC_Utilization_t *pstUtil, void *pUser)
{
    MI_U32 VeChn = (MI_U32)pUser;
    MI_VENC_ChnRes_t *pstChnRes;
    MI_U64 u64Divisor;
    MI_VENC_UtilStat_t *pstStat;

    if (VeChn >= VENC_MAX_CHN_NUM)
    {
        return;
    }

    pstChnRes = _MI_VENC_GetChnResHandle(VeChn);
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

static void _MI_VENC_ReportDevUtil(MI_VENC_Utilization_t *pstUtil, void *pUser)
{
    MI_S32 i;
    MI_VENC_DevRes_t *pstDevRes = (MI_VENC_DevRes_t *)pUser;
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

MS_S32 _MI_VENC_InsertAntiTamperData(MI_VENC_ChnRes_t *pstChnRes)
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

    s32Ret = MHAL_VENC_SetParam(pstChnRes, eType, &stUserData);
    if (MI_SUCCESS != s32Ret)
    {
        DBG_ERR(1453, "Set Param err 0x%X.\n", s32Ret);
        return MI_ERR_VENC_UNDEFINED;
    }

    return MI_SUCCESS;
}

static inline MS_S32 _MI_VENC_InsertUserData(MI_VENC_ChnRes_t *pstChnRes)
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

    s32Ret = MHAL_VENC_SetParam(pstChnRes, eType, &stUserData);
    if (MI_SUCCESS != s32Ret)
    {
        DBG_ERR(1494, "Set Param err 0x%X.\n", s32Ret);
        return MI_ERR_VENC_UNDEFINED;
    }

    return MI_SUCCESS;
}

static MI_S32 _MI_VENC_ConvertRc(MI_VENC_ChnRes_t *pstChnRes, MI_VENC_RcAttr_t *pstMiRc, MHAL_VENC_RcInfo_t *pstMhalRc)
{
    MI_S32 s32Ret = MI_SUCCESS;

    MI_VENC_CHECK_POINTER(pstMiRc);
    MI_VENC_CHECK_POINTER(pstChnRes);

    MHAL_VENC_INIT_PARAM(MHAL_VENC_RcInfo_t, *pstMhalRc, 1);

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
        case E_MI_VENC_RC_MODE_MJPEGFIXQP:
        {
            MHAL_VENC_RcInfo_t stRc;
            int i;

            MHAL_VENC_INIT_PARAM(MHAL_VENC_RcInfo_t, stRc, 1);
            s32Ret = MHAL_VENC_GetParam(pstChnRes, E_MHAL_VENC_JPEG_RC, &stRc);
            if (MI_SUCCESS != s32Ret)
            {
                DBG_ERR(1626, "Get Param err 0x%X.\n", s32Ret);
                return MI_ERR_VENC_UNDEFINED;
            }

            for (i = 0; i < 64; i++)
            {
                pstMhalRc->stAttrMJPGFixQp.u8YQt[i] = stRc.stAttrMJPGFixQp.u8YQt[i];
                pstMhalRc->stAttrMJPGFixQp.u8CbCrQt[i] = stRc.stAttrMJPGFixQp.u8CbCrQt[i];
            }

            pstMhalRc->eRcMode = E_MHAL_VENC_RC_MODE_JPEGFIXQP;
            pstMhalRc->stAttrMJPGFixQp.u32Qfactor = pstMiRc->stAttrMjpegFixQp.u32Qfactor;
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

            MHAL_VENC_INIT_PARAM(MHAL_VENC_RcInfo_t, stRc, 1);
            s32Ret = MHAL_VENC_GetParam(pstChnRes, E_MHAL_VENC_JPEG_RC, &stRc);
            if (MI_SUCCESS != s32Ret)
            {
                DBG_ERR(1651, "Get Param err 0x%X.\n", s32Ret);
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
        default:
            DBG_WRN(1673, "Unsupported RC mode %d\n", pstMiRc->eRcMode);
            return MI_ERR_VENC_ILLEGAL_PARAM;
    }

    return MI_SUCCESS;
}

static MI_S32 _MI_VENC_GetRcIdx(MI_VENC_RcAttr_t *pstMiRc, MHAL_VENC_Idx_e *peMhalIdx)
{
    MI_VENC_CHECK_POINTER(pstMiRc);

    switch (pstMiRc->eRcMode)
    {
        case E_MI_VENC_RC_MODE_H265CBR:
        case E_MI_VENC_RC_MODE_H265VBR:
        case E_MI_VENC_RC_MODE_H265FIXQP:
        case E_MI_VENC_RC_MODE_H265AVBR:
            *peMhalIdx = E_MHAL_VENC_265_RC;
            break;
        case E_MI_VENC_RC_MODE_H264CBR:
        case E_MI_VENC_RC_MODE_H264VBR:
        case E_MI_VENC_RC_MODE_H264ABR:
        case E_MI_VENC_RC_MODE_H264FIXQP:
        case E_MI_VENC_RC_MODE_H264AVBR:
            *peMhalIdx = E_MHAL_VENC_264_RC;
            break;
        case E_MI_VENC_RC_MODE_MJPEGCBR:
        case E_MI_VENC_RC_MODE_MJPEGFIXQP:
            *peMhalIdx = E_MHAL_VENC_JPEG_RC;
            break;
        default:
            DBG_WRN(1704, "Unsupported RC mode %d\n", pstMiRc->eRcMode);
            return MI_ERR_VENC_ILLEGAL_PARAM;
    }

    return MI_SUCCESS;
}

static MI_S32 _MI_VENC_SetMhalMaxResolution(MI_VENC_ChnRes_t *pstChnRes, MI_VENC_ChnAttr_t *pstAttr)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MHAL_VENC_IDX eIdxRes;
    MI_VENC_Dev_e eDevType;
    MHAL_VENC_Resoluton_t stMHalResolution;

    MHAL_VENC_INIT_PARAM(MHAL_VENC_Resoluton_t, stMHalResolution, 1);

    s32Ret = _MI_VENC_GetMaxResolution(pstAttr, &stMHalResolution.u32Width, &stMHalResolution.u32Height);
    if (MI_SUCCESS != s32Ret)
    {
        DBG_ERR(1724, "Unable to get max resolution\n");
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

    eDevType = _MI_VENC_MappingModType(pstAttr->stVeAttr.eType);
    if (eDevType >= E_MI_VENC_DEV_MAX)
    {
        DBG_ERR(1746, "Dev type:%u error\n", eDevType);
        return MI_ERR_VENC_ILLEGAL_PARAM;
    }

    stMHalResolution.u32Width = _MI_VENC_GetMaxAlignWidth(stMHalResolution.u32Width, eDevType);
    stMHalResolution.u32Height = _MI_VENC_GetMaxAlignHeight(stMHalResolution.u32Height, eDevType);
    if (stMHalResolution.u32Width > _MI_VENC_GetMaxAlignWidth(max_width, eDevType)
        || stMHalResolution.u32Width * stMHalResolution.u32Height
               > _MI_VENC_GetMaxAlignWidth(max_width, eDevType) * _MI_VENC_GetMaxAlignHeight(max_height, eDevType))
    {
        DBG_ERR(1756, "chn%u max width&heith(%d %d) is over than device max width&height(%d %d %d %d)\n", pstChnRes->u32ChnId,
                stMHalResolution.u32Width, stMHalResolution.u32Height, max_width, max_height,
                _MI_VENC_GetMaxAlignWidth(max_width, eDevType), _MI_VENC_GetMaxAlignHeight(max_height, eDevType));
        return MI_ERR_VENC_ILLEGAL_PARAM;
    }

    pstChnRes->stFrameData.u16AlignMaxWidth = stMHalResolution.u32Width;
    pstChnRes->stFrameData.u16AlignMaxHeight = stMHalResolution.u32Height;

    s32Ret = MHAL_VENC_SetParam(pstChnRes, eIdxRes, &stMHalResolution);
    if (MI_SUCCESS != s32Ret)
    {
        return MI_ERR_VENC_ILLEGAL_PARAM;
    }

    return s32Ret;
}

static MI_S32 _MI_VENC_SetProfile(MI_VENC_ChnRes_t *pstChnRes, MI_VENC_ChnAttr_t *pstAttr)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MHAL_VENC_ParamH264Profile_t stH264Profile;

    stH264Profile.stVerCtl.u32Size = sizeof(MHAL_VENC_ParamH264Profile_t);
    stH264Profile.stVerCtl.u32Version = 1;

    if (E_MI_VENC_MODTYPE_H264E == pstAttr->stVeAttr.eType)
    {
        if (pstAttr->stVeAttr.stAttrH264e.u32Profile == 0)
        {
            stH264Profile.eProfile = E_MHAL_VENC_264_PROFILE_BP;
        }
        else if (pstAttr->stVeAttr.stAttrH264e.u32Profile == 1)
        {
            stH264Profile.eProfile = E_MHAL_VENC_264_PROFILE_MP;
        }
        else if (pstAttr->stVeAttr.stAttrH264e.u32Profile == 2)
        {
            stH264Profile.eProfile = E_MHAL_VENC_264_PROFILE_HP;
        }
        else
        {
            stH264Profile.eProfile = E_MHAL_VENC_264_PROFILE_HP;
            DBG_WRN(1789, "profile:%d is not support, set high profile as default\n",
                    pstAttr->stVeAttr.stAttrH264e.u32Profile);
        }

        s32Ret = MHAL_VENC_SetParam(pstChnRes, E_MHAL_VENC_264_PROFILE, &stH264Profile);
        if (MI_SUCCESS != s32Ret)
        {
            DBG_ERR(1794, "Unable to set profile\n");
            return MI_ERR_VENC_ILLEGAL_PARAM;
        }
    }

    return s32Ret;
}

static MI_S32 _MI_VENC_UpdateRecordMinAllocSize(MI_VENC_ChnRes_t *pstChnRes)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_SYS_RingPool_Config_t stRingPoolConfig;
    MI_U32 u32HeightInBlock;
    MI_U32 u32BlockHeight = 0;
    MI_U32 u32SliceTotalCnt;

    memset(&stRingPoolConfig, 0, sizeof(stRingPoolConfig));
    if (pstChnRes->bSetSlice && pstChnRes->hRingPoolHandle && !pstChnRes->htmpRingPoolHandle)
    {
        s32Ret = mi_sys_RingPool_GetRingPoolConfig(pstChnRes->hRingPoolHandle, &stRingPoolConfig);
        if (MI_SUCCESS != s32Ret)
        {
            DBG_ERR(1816, "mi_sys_RingPool_GetRingPoolConfig err:0x%x\n", s32Ret);
            return MI_ERR_VENC_UNDEFINED;
        }

        pstChnRes->u32BufSize = stRingPoolConfig.u32SizeOfPool;
        _MI_VENC_CalcMinAllocSize(pstChnRes, &pstChnRes->u32MinAllocSize);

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
            DBG_ERR(1841, "mi_sys_RingPool_SetRecordMinAllocSize err:0x%x\n", s32Ret);
            return MI_ERR_VENC_UNDEFINED;
        }

        pstChnRes->bSetSlice = FALSE;
    }

    return s32Ret;
}

static MI_S32 _MI_VENC_SetRestartInterval(MI_VENC_ChnRes_t *pstChnRes, MI_VENC_ChnAttr_t *pstAttr)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MHAL_VENC_RestartInterval_t stRestartInterval;

    MHAL_VENC_INIT_PARAM(MHAL_VENC_RestartInterval_t, stRestartInterval, 2);

    if (E_MI_VENC_MODTYPE_JPEGE == pstAttr->stVeAttr.eType)
    {
        stRestartInterval.u32RestartIntervalRowCount = pstAttr->stVeAttr.stAttrJpeg.u32RestartMakerPerRowCnt;

        if (stRestartInterval.u32RestartIntervalRowCount
            && stRestartInterval.u32RestartIntervalRowCount < ALIGN(pstAttr->stVeAttr.stAttrJpeg.u32PicHeight, 16) / 16)
        {
            stRestartInterval.bRstIrqEnable = TRUE;
        }

        s32Ret = MHAL_VENC_SetParam(pstChnRes, E_MHAL_VENC_JPEG_RESTART_INTERVAL, &stRestartInterval);
        if (MI_SUCCESS != s32Ret)
        {
            DBG_ERR(1867, "Unable to set jpeg restart interval, err:%d\n", s32Ret);
            return MI_ERR_VENC_ILLEGAL_PARAM;
        }

        pstChnRes->u32SliceRowCnt = stRestartInterval.u32RestartIntervalRowCount;
        pstChnRes->bSetSlice = TRUE;
    }

    return s32Ret;
}

static MI_S32 _MI_VENC_ConfigVeAttr(MI_VENC_ChnRes_t *pstChnRes, MI_VENC_ChnAttr_t *pstAttr)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MHAL_VENC_IDX eIdxRes;
    MHAL_VENC_Resoluton_t stMHalResolution;

    MI_VENC_CHECK_POINTER(pstChnRes);
    MI_VENC_CHECK_POINTER(pstAttr);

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
        DBG_ERR(1894, "chn%u YUV Format not support, use NV12 by default\n", pstChnRes->u32ChnId);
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
            DBG_ERR(1908, "not support eType:%u\n", pstAttr->stVeAttr.eType);
            return MI_ERR_VENC_NOT_SUPPORT;
    }

    s32Ret = _MI_VENC_GetResolution(pstAttr, &stMHalResolution.u32Width, &stMHalResolution.u32Height);
    if (MI_SUCCESS != s32Ret)
    {
        DBG_ERR(1915, "Unable to get resolution\n");
        return MI_ERR_VENC_ILLEGAL_PARAM;
    }

    s32Ret = MHAL_VENC_SetParam(pstChnRes, eIdxRes, &stMHalResolution);
    if (MI_SUCCESS != s32Ret)
    {
        DBG_ERR(1922, "Unable to set resolution\n");
        return MI_ERR_VENC_ILLEGAL_PARAM;
    }

    s32Ret = _MI_VENC_SetProfile(pstChnRes, pstAttr);
    if (MI_SUCCESS != s32Ret)
    {
        DBG_ERR(1929, "Unable to set profile\n");
        return MI_ERR_VENC_ILLEGAL_PARAM;
    }

    s32Ret = _MI_VENC_SetRestartInterval(pstChnRes, pstAttr);
    if (MI_SUCCESS != s32Ret)
    {
        DBG_ERR(1936, "Unable to set jpeg restart interval, err:%d\n", s32Ret);
        return MI_ERR_VENC_ILLEGAL_PARAM;
    }

    return s32Ret;
}

static noinline MI_S32 _MI_VENC_ConfigRcAttr(MI_VENC_ChnRes_t *pstChnRes, MI_VENC_ChnAttr_t *pstAttr)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MHAL_VENC_IDX eIdxRcExpected;
    MHAL_VENC_IDX eIdxRcIn;
    MHAL_VENC_RcInfo_t stMhalRcInfo;

    MI_VENC_CHECK_POINTER(pstChnRes);
    MI_VENC_CHECK_POINTER(pstAttr);

    MHAL_VENC_INIT_PARAM(MHAL_VENC_RcInfo_t, stMhalRcInfo, 1);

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
            DBG_ERR(1964, "not support eType:%u\n", pstAttr->stVeAttr.eType);
            return MI_ERR_VENC_NOT_SUPPORT;
    }

    s32Ret = _MI_VENC_ConvertRc(pstChnRes, &pstAttr->stRcAttr, &stMhalRcInfo);
    if (MI_SUCCESS == s32Ret)
    {
        s32Ret = _MI_VENC_GetRcIdx(&pstAttr->stRcAttr, (MHAL_VENC_Idx_e *)&eIdxRcIn);
        if (MI_SUCCESS == s32Ret)
        {
            if (eIdxRcIn != eIdxRcExpected)
            {
                DBG_ERR(1976, "Input RC attr type:%d does not match with expected type:%d\n", eIdxRcIn, eIdxRcExpected);
                return MI_ERR_VENC_ILLEGAL_PARAM;
            }

            s32Ret = MHAL_VENC_SetParam(pstChnRes, eIdxRcExpected, &stMhalRcInfo);
            if (MI_SUCCESS != s32Ret)
            {
                DBG_ERR(1983, "Unable to set RC\n");
                return MI_ERR_VENC_ILLEGAL_PARAM;
            }
        }
    }

    return s32Ret;
}

static MI_S32 _MI_VENC_ConfigInstance(MI_VENC_ChnRes_t *pstChnRes, MI_VENC_ChnAttr_t *pstAttr)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MHAL_VENC_IDX eIdxRes;
    MHAL_VENC_IDX eIdxRcExpected;
    MHAL_VENC_IDX eIdxRcIn;
    MHAL_VENC_Resoluton_t stMHalResolution;
    MHAL_VENC_RcInfo_t stMhalRcInfo;

    MI_VENC_CHECK_POINTER(pstChnRes);
    MI_VENC_CHECK_POINTER(pstAttr);

    MHAL_VENC_INIT_PARAM(MHAL_VENC_Resoluton_t, stMHalResolution, 1);
    MHAL_VENC_INIT_PARAM(MHAL_VENC_RcInfo_t, stMhalRcInfo, 1);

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
        DBG_WRN(2010, "YUV Format not support, use NV12 by default\n");
    }

    s32Ret = _MI_VENC_GetResolution(pstAttr, &stMHalResolution.u32Width, &stMHalResolution.u32Height);
    if (MI_SUCCESS != s32Ret)
    {
        DBG_ERR(2015, "Unable to get resolution\n");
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
            DBG_ERR(2034, "not support eType:%u\n", pstAttr->stVeAttr.eType);
            return MI_ERR_VENC_NOT_SUPPORT;
    }

    s32Ret = _MI_VENC_ConvertRc(pstChnRes, &pstAttr->stRcAttr, &stMhalRcInfo);
    if (MI_SUCCESS == s32Ret)
    {
        s32Ret = _MI_VENC_GetRcIdx(&pstAttr->stRcAttr, (MHAL_VENC_Idx_e *)&eIdxRcIn);
        if (MI_SUCCESS == s32Ret)
        {
            if (eIdxRcIn != eIdxRcExpected)
            {
                DBG_ERR(2046, "Input RC attr type:%d does not match with expected type:%d\n", eIdxRcIn, eIdxRcExpected);
                return MI_ERR_VENC_ILLEGAL_PARAM;
            }

            s32Ret = MHAL_VENC_SetParam(pstChnRes, eIdxRes, &stMHalResolution);
            if (MI_SUCCESS != s32Ret)
            {
                DBG_ERR(2052, "Unable to set resolution\n");
                return MI_ERR_VENC_ILLEGAL_PARAM;
            }

            s32Ret = MHAL_VENC_SetParam(pstChnRes, eIdxRcExpected, &stMhalRcInfo);
            if (MI_SUCCESS != s32Ret)
            {
                DBG_ERR(2059, "Unable to set RC\n");
                return MI_ERR_VENC_ILLEGAL_PARAM;
            }
        }
    }

    s32Ret = _MI_VENC_SetProfile(pstChnRes, pstAttr);
    if (MI_SUCCESS != s32Ret)
    {
        DBG_ERR(2068, "Unable to set profile\n");
        return MI_ERR_VENC_ILLEGAL_PARAM;
    }

    s32Ret = _MI_VENC_SetRestartInterval(pstChnRes, pstAttr);
    if (MI_SUCCESS != s32Ret)
    {
        DBG_ERR(2075, "Unable to set jpeg restart interval, err:%d\n", s32Ret);
        return MI_ERR_VENC_ILLEGAL_PARAM;
    }

    return s32Ret;
}

static MI_S32 _MI_VENC_CalChnStdBufsize(MI_VENC_ChnRes_t *pstChnRes, MI_U32 *pu32BufSize)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_U32 u32Ratio = 2;
    MI_U32 u32PicWidth;
    MI_U32 u32PicHeight;

    MI_VENC_BUG_ON(2089, !pstChnRes);
    MI_VENC_BUG_ON(2090, !pu32BufSize);

    s32Ret = _MI_VENC_GetMaxResolution(&pstChnRes->stChnAttr, &u32PicWidth, &u32PicHeight);
    if (MI_SUCCESS != s32Ret)
    {
        DBG_ERR(2095, "Unable to get resolution\n");
        return MI_ERR_VENC_ILLEGAL_PARAM;
    }

    *pu32BufSize = u32PicWidth * u32PicHeight / u32Ratio;
    if (*pu32BufSize <= 153600)
    {
        *pu32BufSize = u32PicWidth * u32PicHeight / u32Ratio * u32Ratio;
    }

    return s32Ret;
}

static inline MI_S32 _MI_VENC_CalChnBufsize(MI_VENC_ChnRes_t *pstChnRes)
{
    MI_S32 s32Ret = MI_SUCCESS;

    MI_VENC_BUG_ON(2111, !pstChnRes);

    if (!pstChnRes->u32BufSize)
    {
        s32Ret = _MI_VENC_CalChnStdBufsize(pstChnRes, &pstChnRes->u32BufSize);
    }

    return s32Ret;
}

static MI_S32 _MI_VENC_CalcMinAllocSize(MI_VENC_ChnRes_t *pstChnRes, MI_U32 *pu32MinAllocSize)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_U32 u32StdBufSize = 0;

    MI_VENC_BUG_ON(2123, !pstChnRes);
    MI_VENC_BUG_ON(2124, !pu32MinAllocSize);

    _MI_VENC_CalChnStdBufsize(pstChnRes, &u32StdBufSize);
    MI_VENC_BUG_ON(2127, pstChnRes->u32MaxStrmCnt == 0);
    *pu32MinAllocSize = max(u32StdBufSize / 3, pstChnRes->u32BufSize / pstChnRes->u32MaxStrmCnt);

    return s32Ret;
}

static MI_S32 _MI_VENC_FreeCustMap(MI_VENC_ChnRes_t *pstChnRes)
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
            s32Ret = mi_sys_PrivateDevChnHeapFree(E_MI_MODULE_ID_VENC, pstChnRes->pstDevRes->u32DevId, pstChnRes->u32ChnId,
                                                  pstChnRes->stCustMap[u32CustMapIndex].phyAddr);
            if (MI_SUCCESS != s32Ret)
            {
                DBG_ERR(2152, "mi_sys_PrivateDevChnHeapFree err:0x%x\n", s32Ret);
                return s32Ret;
            }
        }

        pstChnRes->stCustMap[u32CustMapIndex].phyAddr = 0;
        pstChnRes->stCustMap[u32CustMapIndex].pVirAddr = NULL;
        pstChnRes->stCustMap[u32CustMapIndex].u32RefCnt = 0;
    }

    return s32Ret;
}

static MI_S32 _MI_VENC_FreeChnMemory(MI_VENC_ChnRes_t *pstChnRes)
{
    MI_S32 s32Ret = MI_ERR_VENC_NULL_PTR;
    int index;

    if (pstChnRes)
    {
        DBG_INFO(2170, "[%s][%d] channel[%u] AlMemInfo:phyAddr[0x%llx] pVirAddr[%p] RefMemInfo:phyAddr[0x%llx]\n",
                 __FUNCTION__, 2170, pstChnRes->u32ChnId, pstChnRes->stAlMemInfo.phyAddr, pstChnRes->stAlMemInfo.pVirAddr,
                 pstChnRes->stRefMemInfo.phyAddr);

        if (pstChnRes->stAlMemInfo.pVirAddr)
        {
            mi_sys_VFlushInvCache(pstChnRes->stAlMemInfo.pVirAddr, pstChnRes->stAlMemInfo.u32BufSize);
            mi_sys_UnVmap(pstChnRes->stAlMemInfo.pVirAddr);
            pstChnRes->stAlMemInfo.pVirAddr = NULL;
        }

        if (pstChnRes->stAlMemInfo.phyAddr)
        {
            mi_sys_PrivateDevChnHeapFree(E_MI_MODULE_ID_VENC, pstChnRes->pstDevRes->u32DevId, pstChnRes->u32ChnId, pstChnRes->stAlMemInfo.phyAddr);
            pstChnRes->stAlMemInfo.phyAddr = 0;
        }

        if (pstChnRes->stRefMemInfo.phyAddr)
        {
            mi_sys_PrivateDevChnHeapFree(E_MI_MODULE_ID_VENC, pstChnRes->pstDevRes->u32DevId, pstChnRes->u32ChnId, pstChnRes->stRefMemInfo.phyAddr);
            pstChnRes->stRefMemInfo.phyAddr = 0;
        }

        if (pstChnRes->stMfCodecInfo.phyAddr)
        {
            mi_sys_PrivateDevChnHeapFree(E_MI_MODULE_ID_VENC, pstChnRes->pstDevRes->u32DevId, pstChnRes->u32ChnId, pstChnRes->stMfCodecInfo.phyAddr);
            pstChnRes->stMfCodecInfo.phyAddr = 0;
        }

        for (index = 0; index < pstChnRes->u32RefBufNum; index++)
        {
            if (pstChnRes->stRefMemSplitInfo[index].phyAddr)
            {
                mi_sys_PrivateDevChnHeapFree(E_MI_MODULE_ID_VENC, pstChnRes->pstDevRes->u32DevId, pstChnRes->u32ChnId,
                                             pstChnRes->stRefMemSplitInfo[index].phyAddr);
                pstChnRes->stRefMemSplitInfo[index].phyAddr = 0;
            }
        }

        s32Ret = MI_SUCCESS;
    }

    return s32Ret;
}

static MI_S32 _MI_VENC_FreeRingPool(MI_VENC_ChnRes_t *pstChnRes)
{
    MI_S32 s32Ret = MI_SUCCESS;

    if (pstChnRes)
    {
        if (pstChnRes->hRingPoolHandle)
        {
            CamOsTsemDown(&pstChnRes->stPollSemlock);
            MI_VENC_BUG_ON(2223, mi_sys_RingPool_Destroy(E_MI_MODULE_ID_VENC, pstChnRes->pstDevRes->u32DevId, pstChnRes->u32ChnId, pstChnRes->hRingPoolHandle));
            pstChnRes->hRingPoolHandle = NULL;
            CamOsTsemUp(&pstChnRes->stPollSemlock);
        }

        if (pstChnRes->htmpRingPoolHandle)
        {
            MI_VENC_BUG_ON(2230, mi_sys_RingPool_Destroy(E_MI_MODULE_ID_VENC, pstChnRes->pstDevRes->u32DevId, pstChnRes->u32ChnId, pstChnRes->htmpRingPoolHandle));
            pstChnRes->htmpRingPoolHandle = NULL;
        }
    }

    return s32Ret;
}

static MI_S32 _MI_VENC_CreateRingPool(MI_VENC_ChnRes_t *pstChnRes)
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
        DBG_ERR(2252, "mi_sys_GetChnMMAConf failed 0x%x\n", s32Ret);
        return s32Ret;
    }

    if (u8MMAHeapName[0] == 0)
    {
        pu8MMAHeapName = NULL;
    }

    if (!pstChnRes->hRingPoolHandle)
    {
        _MI_VENC_CalChnBufsize(pstChnRes);
        stRingPoolConfig.u32SizeOfPool = pstChnRes->u32BufSize;
        _MI_VENC_CalcMinAllocSize(pstChnRes, &stRingPoolConfig.u32MinAllocSize);

        stRingPoolConfig.u32Alignment = 32;
        stRingPoolConfig.OnContentAvailable = NULL;
        stRingPoolConfig.OnFreeSpaceAvailable = NULL;
        stRingPoolConfig.pDrvPrivateData = NULL;
        stRingPoolConfig.u32RingPoolNum = pstChnRes->u8MaxTaskCnt;
        stRingPoolConfig.bByFrame = pstChnRes->stCtx.bByFrame;
        CamOsSnprintf(szBufName, sizeof(szBufName), "venc-ring-mem%d", pstChnRes->u32ChnId);

        CamOsTsemDown(&pstChnRes->stPollSemlock);
        s32Ret = mi_sys_RingPool_Create(E_MI_MODULE_ID_VENC, pstChnRes->pstDevRes->u32DevId, pstChnRes->u32ChnId, pu8MMAHeapName, (MI_U8 *)szBufName,
                                        &stRingPoolConfig, &pstChnRes->hRingPoolHandle);
        CamOsTsemUp(&pstChnRes->stPollSemlock);

        pstChnRes->u32BufSize = stRingPoolConfig.u32SizeOfPool;
        pstChnRes->u32MinAllocSize = stRingPoolConfig.u32MinAllocSize;
    }

    return s32Ret;
}

static MI_S32 _MI_VENC_AllocBuf(MI_VENC_ChnRes_t *pstChnRes)
{
    MI_S32 s32Ret = MI_SUCCESS;
    char szBufName[32] = {0};
    MI_U8 index;

    MHAL_VENC_INIT_PARAM(MHAL_VENC_InternalBuf_t, pstChnRes->stVencInternalBuf, 1);

    s32Ret = MHAL_VENC_QueryBufSize(pstChnRes, &pstChnRes->stVencInternalBuf);
    if (MI_SUCCESS != s32Ret)
    {
        DBG_ERR(2321, "QueryBufSize\n");
        return MI_ERR_VENC_NOTREADY;
    }

    pstChnRes->stAlMemInfo.u32BufSize = pstChnRes->stVencInternalBuf.u32IntrAlBufSize;
    pstChnRes->stRefMemInfo.u32BufSize = pstChnRes->stVencInternalBuf.u32IntrRefBufSize;

    if (pstChnRes->stVencInternalBuf.u32IntrAlBufSize)
    {
        if (!pstChnRes->stAlMemInfo.phyAddr && !pstChnRes->stAlMemInfo.pVirAddr)
        {
            CamOsSnprintf(szBufName, sizeof(szBufName), "venc-algo-mem%d", pstChnRes->u32ChnId);
            s32Ret = mi_sys_PrivateDevChnHeapAlloc(E_MI_MODULE_ID_VENC, pstChnRes->pstDevRes->u32DevId, pstChnRes->u32ChnId, (MI_U8 *)szBufName,
                                                   pstChnRes->stVencInternalBuf.u32IntrAlBufSize,
                                                   &pstChnRes->stAlMemInfo.phyAddr, FALSE);
            if (MI_SUCCESS != s32Ret)
            {
                DBG_ERR(2338, "mi_sys_MMA_Alloc_Timeout %s\n", szBufName);
                return MI_ERR_VENC_NOTREADY;
            }

            pstChnRes->stAlMemInfo.pVirAddr =
                mi_sys_Vmap(pstChnRes->stAlMemInfo.phyAddr, pstChnRes->stAlMemInfo.u32BufSize, TRUE);
            if (!pstChnRes->stAlMemInfo.pVirAddr)
            {
                mi_sys_PrivateDevChnHeapFree(E_MI_MODULE_ID_VENC, pstChnRes->pstDevRes->u32DevId, pstChnRes->u32ChnId, pstChnRes->stAlMemInfo.phyAddr);
                pstChnRes->stAlMemInfo.phyAddr = 0;
                DBG_ERR(2350, "null stAlMemInfo.pVirAddr\n");
                return MI_ERR_VENC_NOTREADY;
            }
            DBG_INFO(2353, "[%s][%d] AlMemInfo:phyAddr[0x%llx] pVirAddr[%p] size[0x%x]\n", __FUNCTION__, 2353,
                     pstChnRes->stAlMemInfo.phyAddr, pstChnRes->stAlMemInfo.pVirAddr, pstChnRes->stAlMemInfo.u32BufSize);

        }
    }

    if (pstChnRes->stVencInternalBuf.u32IntrRefBufSize)
    {
        if (!pstChnRes->stVencInternalBuf.u32RefBufNum)
        {
            DBG_ERR(2363, "Split u32RefBufNum must > 0 \n", pstChnRes->stVencInternalBuf.u32RefBufNum);
            return MI_ERR_VENC_NOTREADY;
        }

        pstChnRes->u32RefBufNum = pstChnRes->stVencInternalBuf.u32RefBufNum;

        if (!pstChnRes->stMfCodecInfo.phyAddr)
        {
            CamOsSnprintf(szBufName, sizeof(szBufName), "venc-mfc-mem%d", pstChnRes->u32ChnId);
            s32Ret = mi_sys_PrivateDevChnHeapAlloc(E_MI_MODULE_ID_VENC, pstChnRes->pstDevRes->u32DevId, pstChnRes->u32ChnId, (MI_U8 *)szBufName,
                                                   pstChnRes->stVencInternalBuf.stMfcodec.u32Size,
                                                   &pstChnRes->stMfCodecInfo.phyAddr, FALSE);
            if (MI_SUCCESS != s32Ret)
            {
                _MI_VENC_FreeChnMemory(pstChnRes);
                DBG_ERR(2376, "mi_sys_MMA_Alloc_Timeout %s\n", szBufName);
                return MI_ERR_VENC_NOTREADY;
            }
            pstChnRes->stVencInternalBuf.stMfcodec.u64phyAddress = pstChnRes->stMfCodecInfo.phyAddr;
        }

        for (index = 0; index < pstChnRes->stVencInternalBuf.u32RefBufNum; index++)
        {
            CamOsSnprintf(szBufName, sizeof(szBufName), "venc-ref-mem%d-%d", pstChnRes->u32ChnId, index);
            s32Ret = mi_sys_PrivateDevChnHeapAlloc(E_MI_MODULE_ID_VENC, pstChnRes->pstDevRes->u32DevId, pstChnRes->u32ChnId, (MI_U8 *)szBufName,
                                                   pstChnRes->stVencInternalBuf.stRefBuf[index].u32Size,
                                                   &pstChnRes->stRefMemSplitInfo[index].phyAddr, FALSE);
            if (MI_SUCCESS != s32Ret)
            {
                _MI_VENC_FreeChnMemory(pstChnRes);
                DBG_ERR(2390, "mi_sys_MMA_Alloc_Timeout %s\n", szBufName);
                return MI_ERR_VENC_NOTREADY;
            }
            pstChnRes->stVencInternalBuf.stRefBuf[index].u64phyAddress = pstChnRes->stRefMemSplitInfo[index].phyAddr;
        }
    }

    pstChnRes->stVencInternalBuf.phyIntrAlPhyBuf = pstChnRes->stAlMemInfo.phyAddr;
    pstChnRes->stVencInternalBuf.pu8IntrAlVirBuf = pstChnRes->stAlMemInfo.pVirAddr;

    return MI_SUCCESS;

}

static MI_S32 _MI_VENC_SetVui(MI_VENC_ChnRes_t *pstChnRes)
{
    MI_S32 s32Ret = MI_SUCCESS;

    if (E_MI_VENC_MODTYPE_H264E == pstChnRes->stChnAttr.stVeAttr.eType)
        s32Ret = MHAL_VENC_SetParam(pstChnRes, E_MHAL_VENC_264_VUI, &pstChnRes->stH264Vui);
    else if (E_MI_VENC_MODTYPE_H265E == pstChnRes->stChnAttr.stVeAttr.eType)
        s32Ret = MHAL_VENC_SetParam(pstChnRes, E_MHAL_VENC_265_VUI, &pstChnRes->stH265Vui);
    else
    {
        DBG_ERR(2432, "not support eType:%u\n", pstChnRes->stChnAttr.stVeAttr.eType);
        return MI_ERR_VENC_NOT_SUPPORT;
    }

    if (MI_SUCCESS != s32Ret)
    {
        DBG_ERR(2438, "Set Param err 0x%X.\n", s32Ret);
        return MI_ERR_VENC_UNDEFINED;
    }

    return s32Ret;
}

static inline MI_S32 _MI_VENC_SetRefParam(MI_VENC_ChnRes_t *pstChnRes, MI_VENC_ParamRef_t *pstRefParam)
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
            DBG_ERR(2461, "not support eType:%u\n", pstChnRes->stChnAttr.stVeAttr.eType);
            return MI_ERR_VENC_NOT_SUPPORT;
    }

    MHAL_VENC_INIT_PARAM(MHAL_VENC_ParamRef_t, stRefParam, 1);
    stRefParam.u32Base = pstRefParam->u32Base;
    stRefParam.u32Enhance = pstRefParam->u32Enhance;
    stRefParam.bEnablePred = pstRefParam->bEnablePred;

    s32Ret = MHAL_VENC_SetParam(pstChnRes, eMhalIndex, &stRefParam);
    if (MI_SUCCESS != s32Ret)
    {
        DBG_ERR(2473, "Set Param err 0x%X.\n", s32Ret);
        s32Ret = MI_ERR_VENC_ILLEGAL_PARAM;
    }
    else
    {
        s32Ret = _MI_VENC_SetMhalMaxResolution(pstChnRes, &pstChnRes->stChnAttr);
        if (MI_SUCCESS != s32Ret)
        {
            DBG_ERR(2481, "CH%2d Failed to set max resolution\n", pstChnRes->u32ChnId);
            s32Ret = MI_ERR_VENC_ILLEGAL_PARAM;
        }
        else
        {
            _MI_VENC_FreeChnMemory(pstChnRes);

            s32Ret = _MI_VENC_AllocBuf(pstChnRes);
            if (MI_SUCCESS != s32Ret)
            {
                _MI_VENC_FreeChnMemory(pstChnRes);
                DBG_ERR(2493, "CH%2d Failed to re-allocate :%X\n", pstChnRes->u32ChnId, s32Ret);
                s32Ret = MI_ERR_VENC_NOMEM;
            }
            else
            {
                s32Ret = _MI_VENC_ConfigInstance(pstChnRes, &pstChnRes->stChnAttr);
                pstChnRes->bAllocBuffer = FALSE;
            }
        }
    }

    if (MI_SUCCESS != s32Ret)
    {
        DBG_ERR(2507, "fail\n");
        CamOsTsemUp(&pstChnRes->semLock);
        s32Ret = MI_VENC_IMPL_DestroyChn(pstChnRes->u32ChnId);
        CamOsTsemDown(&pstChnRes->semLock);
    }

    return s32Ret;
}

static noinline MI_S32 _MI_VENC_SetRcParam(MI_VENC_ChnRes_t *pstChnRes, MI_VENC_RcParam_t *pstRcParam)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MHAL_VENC_IDX eMhalIndex;
    MHAL_VENC_ParamRcInfo_t stParamRcInfo;

    MHAL_VENC_INIT_PARAM(MHAL_VENC_ParamRcInfo_t, stParamRcInfo, 1);

    if (E_MI_VENC_MODTYPE_H264E == pstChnRes->stChnAttr.stVeAttr.eType)
    {
        eMhalIndex = E_MHAL_VENC_264_RC_ADVANCE;
    }
    else if (E_MI_VENC_MODTYPE_H265E == pstChnRes->stChnAttr.stVeAttr.eType)
    {
        eMhalIndex = E_MHAL_VENC_265_RC_ADVANCE;
    }
    else if (E_MI_VENC_MODTYPE_JPEGE == pstChnRes->stChnAttr.stVeAttr.eType)
    {
        eMhalIndex = E_MHAL_VENC_JPEG_RC;
    }
    else
    {
        DBG_ERR(2537, "not support eType:%u\n", pstChnRes->stChnAttr.stVeAttr.eType);
        return MI_ERR_VENC_NOT_SUPPORT;
    }

    if (E_MI_VENC_RC_MODE_MJPEGCBR == pstChnRes->stChnAttr.stRcAttr.eRcMode)
    {
        MHAL_VENC_RcInfo_t stRcInfo;

        MHAL_VENC_INIT_PARAM(MHAL_VENC_RcInfo_t, stRcInfo, 1);
        s32Ret = MHAL_VENC_GetParam(pstChnRes, E_MHAL_VENC_JPEG_RC, &stRcInfo);
        if (MI_SUCCESS != s32Ret)
        {
            DBG_ERR(2548, "Get Param err 0x%X.\n", s32Ret);
            return MI_ERR_VENC_UNDEFINED;
        }
        stRcInfo.stAttrMJPGCbr.u32MaxQfactor = pstRcParam->stParamMjpegCbr.u32MaxQfactor;
        stRcInfo.stAttrMJPGCbr.u32MinQfactor = pstRcParam->stParamMjpegCbr.u32MinQfactor;
        s32Ret = MHAL_VENC_SetParam(pstChnRes, E_MHAL_VENC_JPEG_RC, &stRcInfo);
        if (MI_SUCCESS != s32Ret)
        {
            DBG_ERR(2558, "Get Param err 0x%X.\n", s32Ret);
        }
        return s32Ret;
    }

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
            DBG_WRN(2584, "Chn%d Rc Mode is not support GetRcParam:%d\n", pstChnRes->pstDevRes->u32DevId,
                    pstChnRes->stChnAttr.stRcAttr.eRcMode);
            return MI_ERR_VENC_NOT_SUPPORT;
    }

    s32Ret = MHAL_VENC_GetParam(pstChnRes, eMhalIndex, &stParamRcInfo);
    if (MI_SUCCESS != s32Ret)
    {
        DBG_ERR(2591, "Get RC_Advance Param err 0x%X.\n", s32Ret);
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
            stParamRcInfo.stParamH264Cbr.u32MaxISize = 0;
            stParamRcInfo.stParamH264Cbr.u32MaxPSize = 0;
            break;
        case E_MI_VENC_RC_MODE_H264VBR:
            stParamRcInfo.eRcMode = E_MHAL_VENC_RC_PARAM_H264VBR;
            stParamRcInfo.stParamH264Vbr.s32IPQPDelta = pstRcParam->stParamH264VBR.s32IPQPDelta;
            stParamRcInfo.stParamH264Vbr.s32ChangePos = pstRcParam->stParamH264VBR.s32ChangePos;
            stParamRcInfo.stParamH264Vbr.u32MinIQP = pstRcParam->stParamH264VBR.u32MinIQp;
            stParamRcInfo.stParamH264Vbr.u32MaxIQP = pstRcParam->stParamH264VBR.u32MaxIQp;
            stParamRcInfo.stParamH264Vbr.u32MaxIPProp = pstRcParam->stParamH264VBR.u32MaxIPProp;
            stParamRcInfo.stParamH264Vbr.u32MaxISize = 0;
            stParamRcInfo.stParamH264Vbr.u32MaxPSize = 0;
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
        case E_MI_VENC_RC_MODE_H265CBR:
            stParamRcInfo.eRcMode = E_MHAL_VENC_RC_PARAM_H265CBR;
            stParamRcInfo.stParamH265Cbr.u32MaxQp = pstRcParam->stParamH265Cbr.u32MaxQp;
            stParamRcInfo.stParamH265Cbr.u32MinQp = pstRcParam->stParamH265Cbr.u32MinQp;
            stParamRcInfo.stParamH265Cbr.s32IPQPDelta = pstRcParam->stParamH265Cbr.s32IPQPDelta;
            stParamRcInfo.stParamH265Cbr.u32MaxIQp = pstRcParam->stParamH265Cbr.u32MaxIQp;
            stParamRcInfo.stParamH265Cbr.u32MinIQp = pstRcParam->stParamH265Cbr.u32MinIQp;
            stParamRcInfo.stParamH265Cbr.u32MaxIPProp = pstRcParam->stParamH265Cbr.u32MaxIPProp;
            stParamRcInfo.stParamH265Cbr.u32MaxISize = 0;
            stParamRcInfo.stParamH265Cbr.u32MaxPSize = 0;
            break;
        case E_MI_VENC_RC_MODE_H265VBR:
            stParamRcInfo.eRcMode = E_MHAL_VENC_RC_PARAM_H265VBR;
            stParamRcInfo.stParamH265Vbr.s32IPQPDelta = pstRcParam->stParamH265Vbr.s32IPQPDelta;
            stParamRcInfo.stParamH265Vbr.s32ChangePos = pstRcParam->stParamH265Vbr.s32ChangePos;
            stParamRcInfo.stParamH265Vbr.u32MinIQP = pstRcParam->stParamH265Vbr.u32MinIQp;
            stParamRcInfo.stParamH265Vbr.u32MaxIQP = pstRcParam->stParamH265Vbr.u32MaxIQp;
            stParamRcInfo.stParamH265Vbr.u32MaxIPProp = pstRcParam->stParamH265Vbr.u32MaxIPProp;
            stParamRcInfo.stParamH265Vbr.u32MaxISize = 0;
            stParamRcInfo.stParamH265Vbr.u32MaxPSize = 0;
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
            DBG_WRN(2666, "Chn%d Rc Mode is not support SetRcParam:%d\n", pstChnRes->pstDevRes->u32DevId,
                    pstChnRes->stChnAttr.stRcAttr.eRcMode);
            return MI_ERR_VENC_NOT_SUPPORT;
    }

    s32Ret = MHAL_VENC_SetParam(pstChnRes, eMhalIndex, &stParamRcInfo);
    if (MI_SUCCESS != s32Ret)
    {
        DBG_ERR(2674, "Set Param err 0x%X.\n", s32Ret);
        return MI_ERR_VENC_UNDEFINED;
    }

    return s32Ret;
}

static inline MI_S32 _MI_VENC_EnableIdr(MI_VENC_ChnRes_t *pstChnRes)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MHAL_VENC_EnableIdr_t stEnableIdr;

    MHAL_VENC_INIT_PARAM(MHAL_VENC_EnableIdr_t, stEnableIdr, 1);
    stEnableIdr.bEnable = pstChnRes->bEnableIdr;

    s32Ret = MHAL_VENC_SetParam(pstChnRes, E_MHAL_VENC_ENABLE_IDR, &stEnableIdr);
    if (MI_SUCCESS != s32Ret)
    {
        DBG_ERR(2748, "Set Param err 0x%X.\n", s32Ret);
        return s32Ret;
    }

    return s32Ret;
}

static inline MI_S32 _MI_VENC_EnableSliceIrq(MI_VENC_ChnRes_t *pstChnRes)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MHAL_VENC_IDX eIdx;
    MHAL_VENC_ParamSplit_t stSplit;

    MHAL_VENC_INIT_PARAM(MHAL_VENC_ParamSplit_t, stSplit, 2);

    if (E_MI_VENC_MODTYPE_H264E == pstChnRes->stChnAttr.stVeAttr.eType)
    {
        eIdx = E_MHAL_VENC_264_I_SPLIT_CTL;
    }
    else
    {
        eIdx = E_MHAL_VENC_265_I_SPLIT_CTL;
    }

    stSplit.u32SliceRowCount = 16;
    stSplit.bSliceIrqEnable = TRUE;
    stSplit.bSplitEnable = TRUE;
    s32Ret = MHAL_VENC_SetParam(pstChnRes, eIdx, &stSplit);
    if (MI_SUCCESS != s32Ret)
    {
        DBG_ERR(2783, "Set Param err 0x%X.\n", s32Ret);
        return MI_ERR_VENC_UNDEFINED;
    }

    return s32Ret;
}

static MI_S32 _MI_VENC_SetRoiCfg(MI_VENC_ChnRes_t *pstChnRes, MI_U32 u32Index)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MHAL_VENC_IDX eMhalIndex;

    MI_VENC_BUG_ON(2793, pstChnRes == NULL || u32Index >= MAX_ROI_AREA);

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
                DBG_ERR(2807, "not support eType:%u\n", pstChnRes->stChnAttr.stVeAttr.eType);
                return MI_ERR_VENC_NOT_SUPPORT;
        }

        s32Ret = MHAL_VENC_SetParam(pstChnRes, eMhalIndex, &pstChnRes->astRoiCfg[u32Index]);
        if (MI_SUCCESS != s32Ret)
        {
            memset(&pstChnRes->astRoiCfg[u32Index], 0, sizeof(MHAL_VENC_RoiCfg_t));
            DBG_ERR(2814, "Set Param err 0x%X.\n", s32Ret);
            return MI_ERR_VENC_UNDEFINED;
        }

        if (!pstChnRes->astRoiCfg[u32Index].stAttrRoiArea.bEnable)
        {
            pstChnRes->u32RoiFlag &= ~(1 << u32Index);
        }

        if ((0 == pstChnRes->stDbgFsChnInfo.s32SedType || 1 == pstChnRes->stDbgFsChnInfo.s32SedType)
            && pstChnRes->stDbgFsChnInfo.bSedInfo)
        {
            DBG_ERR(2824, "chn%u,\n{roi[0].x=%d, roi[0].y=%d}\n{roi[0].w=%d, roi[0].h=%d}\n", pstChnRes->u32ChnId,
                    pstChnRes->astRoiCfg[0].stAttrRoiArea.stRect.u32X, pstChnRes->astRoiCfg[0].stAttrRoiArea.stRect.u32Y,
                    pstChnRes->astRoiCfg[0].stAttrRoiArea.stRect.u32W, pstChnRes->astRoiCfg[0].stAttrRoiArea.stRect.u32H);
        }
    }

    return s32Ret;
}

static inline MI_S32 _MI_VENC_SetCustomMap(MI_VENC_ChnRes_t *pstChnRes)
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

    s32Ret = MHAL_VENC_SetParam(pstChnRes, E_MHAL_VENC_CUSTOMER_MAP_BUF, &stCustomerMapBuf);
    if (MI_SUCCESS != s32Ret)
    {
        DBG_ERR(2866, "MHAL_VENC_SetParam error:%d\n", s32Ret);
        return MI_ERR_VENC_UNDEFINED;
    }

    return s32Ret;
}

static inline MI_S32 _MI_VENC_SetCrop(MI_VENC_ChnRes_t *pstChnRes)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MHAL_VENC_CropCfg_t stCropCfg;
    MHAL_VENC_IDX eType;

    eType = _astMhalModuleCfg[pstChnRes->stChnAttr.stVeAttr.eType].eCrop;

    MHAL_VENC_INIT_PARAM(MHAL_VENC_CropCfg_t, stCropCfg, 1);
    stCropCfg.bEnable = pstChnRes->stCrop.bEnable;
    stCropCfg.stRect.u32X = pstChnRes->stCrop.stRect.u32Left;
    stCropCfg.stRect.u32Y = pstChnRes->stCrop.stRect.u32Top;
    stCropCfg.stRect.u32W = pstChnRes->stCrop.stRect.u32Width;
    stCropCfg.stRect.u32H = pstChnRes->stCrop.stRect.u32Height;

    s32Ret = MHAL_VENC_SetParam(pstChnRes, eType, &stCropCfg);
    if (MI_SUCCESS != s32Ret)
    {
        DBG_ERR(2891, "Set Param err 0x%X. en:%d (%d,%d %dx%d)\n", s32Ret, stCropCfg.bEnable, stCropCfg.stRect.u32X,
                stCropCfg.stRect.u32Y, stCropCfg.stRect.u32W, stCropCfg.stRect.u32H);
        return s32Ret;
    }

    return s32Ret;
}

static inline MI_S32 _MI_VENC_SetChnConfig(MI_VENC_ChnRes_t *pstChnRes, MI_U32 u32ChnId)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_U32 i;

    DBG_ENTER(2903, "Chn %d\n", pstChnRes->u32ChnId);

    if (pstChnRes->bStart)
    {
        MI_S32 s32MhalRet;
        MHAL_VENC_ParamInt_t stDummy;

        MHAL_VENC_INIT_PARAM(MHAL_VENC_ParamInt_t, stDummy, 1);
        s32MhalRet = MHAL_VENC_SetParam(pstChnRes, E_MHAL_VENC_IDX_STREAM_OFF, &stDummy);
        if (MI_SUCCESS != s32MhalRet)
        {
            DBG_ERR(2912, "Unable to temp STREAM off at ch%2d err:%X\n", u32ChnId, s32MhalRet);
            return MI_ERR_VENC_UNDEFINED;
        }
    }

    if (pstChnRes->bSetVeAttr)
    {
        s32Ret = _MI_VENC_ConfigVeAttr(pstChnRes, &pstChnRes->stChnAttr);
        if (MI_SUCCESS != s32Ret)
        {
            DBG_ERR(2923, "CH%2d Failed to config instance\n", u32ChnId);
            return s32Ret;
        }
        pstChnRes->bSetVeAttr = FALSE;
    }

    if (pstChnRes->bSetRefParam)
    {
        s32Ret = _MI_VENC_SetRefParam(pstChnRes, &pstChnRes->stRefParam);
        if (MI_SUCCESS != s32Ret)
        {
            DBG_ERR(2935, "CH%2d Failed to Set RefParam, err 0x%X.\n", u32ChnId, s32Ret);
            return s32Ret;
        }
        pstChnRes->bSetRefParam = FALSE;
    }

    if (pstChnRes->bSetCrop)
    {
        s32Ret = _MI_VENC_SetCrop(pstChnRes);
        if (MI_SUCCESS != s32Ret)
        {
            DBG_ERR(2947, "CH%2d Failed to Set Crop, err 0x%X.\n", u32ChnId, s32Ret);
            return s32Ret;
        }
        pstChnRes->bSetCrop = FALSE;
    }

    if (pstChnRes->bStart)
    {
        MI_S32 s32MhalRet;

        s32MhalRet = MHAL_VENC_SetParam(pstChnRes, E_MHAL_VENC_IDX_STREAM_ON, &pstChnRes->stVencInternalBuf);
        if (MI_SUCCESS != s32MhalRet)
        {
            DBG_ERR(2961, "Unable to temp STREAM on at ch%2d err:%X\n", u32ChnId, s32MhalRet);
            return MI_ERR_VENC_UNDEFINED;
        }

        for (i = 0; i < MAX_ROI_AREA; i++)
        {
            s32Ret = _MI_VENC_SetRoiCfg(pstChnRes, i);
            if (MI_SUCCESS != s32Ret)
            {
                DBG_ERR(2970, "CH%2d Failed to Set Roi, err 0x%X.\n", u32ChnId, s32Ret);
            }
        }
    }

    return s32Ret;
}

static MI_S32 _MI_VENC_GetResolution(MI_VENC_ChnAttr_t *pstAttr, MI_U32 *pu32PicWidth, MI_U32 *pu32PicHeight)
{
    MI_S32 s32Ret = MI_SUCCESS;

    MI_VENC_BUG_ON(2982, pstAttr == NULL || pu32PicWidth == NULL || pu32PicHeight == NULL);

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
            DBG_ERR(2999, "not support eType:%u\n", pstAttr->stVeAttr.eType);
            return MI_ERR_VENC_NOT_SUPPORT;
    }

    return s32Ret;
}

static MI_S32 _MI_VENC_SetResolution(MI_VENC_ChnAttr_t *pstAttr, MI_U32 u32PicWidth, MI_U32 u32PicHeight)
{
    MI_S32 s32Ret = MI_SUCCESS;

    MI_VENC_BUG_ON(3009, pstAttr == NULL);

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
            DBG_ERR(3026, "not support eType:%u\n", pstAttr->stVeAttr.eType);
            return MI_ERR_VENC_NOT_SUPPORT;
    }

    return s32Ret;
}

static MI_S32 _MI_VENC_GetMaxResolution(MI_VENC_ChnAttr_t *pstAttr, MI_U32 *pu32PicWidth, MI_U32 *pu32PicHeight)
{
    MI_S32 s32Ret = MI_SUCCESS;

    MI_VENC_BUG_ON(3036, pstAttr == NULL || pu32PicWidth == NULL || pu32PicHeight == NULL);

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
            DBG_ERR(3053, "not support eType:%u\n", pstAttr->stVeAttr.eType);
            return MI_ERR_VENC_NOT_SUPPORT;
    }

    return s32Ret;
}

static MI_U32 _MI_VENC_GetMaxAlignWidth(MI_U32 u32Width, MI_VENC_Dev_e eDevType)
{
    MI_U32 u32DevId = 0;
    MI_VENC_DevRes_t *pstDevRes;
    MI_U32 u32MaxAlignBufW;
    MI_U32 u32MaxAlignWidth;

    _MI_VENC_GetDevIdByCodecType(eDevType, &u32DevId);
    pstDevRes = _stModRes.astDevRes + u32DevId;
    u32MaxAlignBufW = max_t(MI_U32,
                            max_t(MI_U32,
                                  max_t(MI_U32,
                                        max_t(MI_U32,
                                              max_t(MI_U32,
                                                    max_t(MI_U32, pstDevRes->astAlign[eDevType].u32AlignBufW,
                                                          pstDevRes->astAlign[eDevType].tInputNormal.u32AlignBufW),
                                                    1),
                                              pstDevRes->astAlign[eDevType].tInputRing.u32AlignBufW),
                                        pstDevRes->astAlign[eDevType].tInputIMI.u32AlignBufW),
                                  pstDevRes->astAlign[eDevType].tInputRing422.u32AlignBufW),
                            pstDevRes->astAlign[eDevType].tInputIMI422.u32AlignBufW);
    u32MaxAlignWidth = ALIGN(u32Width, u32MaxAlignBufW);

    return u32MaxAlignWidth;
}

static MI_U32 _MI_VENC_GetMaxAlignHeight(MI_U32 u32Height, MI_VENC_Dev_e eDevType)
{
    MI_U32 u32DevId = 0;
    MI_VENC_DevRes_t *pstDevRes;
    MI_U32 u32MaxAlignBufH;
    MI_U32 u32MaxAlignHeight;

    _MI_VENC_GetDevIdByCodecType(eDevType, &u32DevId);
    pstDevRes = _stModRes.astDevRes + u32DevId;
    u32MaxAlignBufH = max_t(MI_U32,
                            max_t(MI_U32,
                                  max_t(MI_U32,
                                        max_t(MI_U32,
                                              max_t(MI_U32,
                                                    max_t(MI_U32, pstDevRes->astAlign[eDevType].u32AlignBufH,
                                                          pstDevRes->astAlign[eDevType].tInputNormal.u32AlignBufH),
                                                    1),
                                              pstDevRes->astAlign[eDevType].tInputRing.u32AlignBufH),
                                        pstDevRes->astAlign[eDevType].tInputIMI.u32AlignBufH),
                                  pstDevRes->astAlign[eDevType].tInputRing422.u32AlignBufH),
                            pstDevRes->astAlign[eDevType].tInputIMI422.u32AlignBufH);
    u32MaxAlignHeight = ALIGN(u32Height, u32MaxAlignBufH);

    return u32MaxAlignHeight;
}

static void _MI_VENC_ProcessTaskDone(MI_U32 u32ChnId, MI_SYS_BufInfo_t *pstInBuf, mi_sys_ChnInputTaskInfo_t *pstInputTask, MHAL_VENC_EncResult_t *pstEncResult)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_VENC_DevRes_t *pstDevRes;
    MI_VENC_ChnRes_t *pstChnRes;
    MI_U32 u32CurEncodeSize;
    MI_VENC_TaskInfo_t *pstTaskInfo;

    MI_VENC_BUG_ON(3110, !pstInBuf || !pstEncResult);
    pstChnRes = _MI_VENC_GetChnResHandle(u32ChnId);
    pstDevRes = pstChnRes->pstDevRes;
    pstTaskInfo = CAM_OS_LIST_FIRST_ENTRY(&pstChnRes->list_head_task_info, MI_VENC_TaskInfo_t, list_entry_task_info);

    if (pstEncResult->u32OutputBufUsed <= pstTaskInfo->u32HasEncodeSize)
    {
        DBG_KMSG(3117, "chn[%u] u64SeqNum[%llu] u32OutputBufUsed[0x%x] u32HasEncodeSize[0x%x]\n", pstChnRes->u32ChnId,
                 pstChnRes->u64SeqNum, pstEncResult->u32OutputBufUsed, pstTaskInfo->u32HasEncodeSize);
        pstTaskInfo->u32HasEncodeSize = pstEncResult->u32OutputBufUsed;
    }

    u32CurEncodeSize = pstEncResult->u32OutputBufUsed - pstTaskInfo->u32HasEncodeSize;
    if (u32CurEncodeSize == 0)
    {
        DBG_KMSG(3130, "chn[%u] u64SeqNum[%llu] u32OutputBufUsed[0x%x] u32HasEncodeSize[0x%x] u32CurEncodeSize[0x%x] u32BufSize[0x%x]\n",
                 pstChnRes->u32ChnId, pstChnRes->u64SeqNum, pstEncResult->u32OutputBufUsed,
                 pstTaskInfo->u32HasEncodeSize, u32CurEncodeSize, pstTaskInfo->stNextFreeSpace.u32Length);
    }
    else if (u32CurEncodeSize > pstTaskInfo->stNextFreeSpace.u32Length)
    {
        DBG_ERR(3141, "chn[%u] u64SeqNum[%llu] u32OutputBufUsed[0x%x] u32HasEncodeSize[0x%x] u32CurEncodeSize[0x%x] u32BufSize[0x%x]\n",
                pstChnRes->u32ChnId, pstChnRes->u64SeqNum, pstEncResult->u32OutputBufUsed,
                pstTaskInfo->u32HasEncodeSize, u32CurEncodeSize, pstTaskInfo->stNextFreeSpace.u32Length);
        MI_VENC_BUG(3146);
    }

    pstTaskInfo->stNextFreeSpace.u64ExtFlags |= (pstEncResult->stFrameInfo.eRefType << 4);
    pstTaskInfo->stNextFreeSpace.u64ExtFlags |= (pstChnRes->stChnAttr.stVeAttr.eType << 1) | 1;
    pstTaskInfo->stNextFreeSpace.u32Length = u32CurEncodeSize;
    if (pstInBuf->u64Pts == (MI_U64)-1)
    {
        pstTaskInfo->stNextFreeSpace.u64Pts = pstDevRes->last_wakeup_event_US;
    }
    else
    {
        pstTaskInfo->stNextFreeSpace.u64Pts = pstInBuf->u64Pts;
    }
    pstTaskInfo->stNextFreeSpace.u64SeqNum = pstChnRes->u64SeqNum;
    pstTaskInfo->stNextFreeSpace.bEndOfStream = pstInBuf->bEndOfStream;
    pstTaskInfo->stNextFreeSpace.u32ChnId = u32ChnId;
    pstTaskInfo->stNextFreeSpace.s64TaskBufContentTimeStampInNS = pstInputTask->s64TaskBufContentTimeStampInNS;
    pstTaskInfo->stNextFreeSpace.u32TaskBufContentPendingInUS = pstInputTask->u32TaskBufContentPendingInUS;

    _MI_VENC_DumpOutputBuf(pstChnRes, pstTaskInfo->stNextFreeSpace.VA_In_Kernel, u32CurEncodeSize);

    if (!pstChnRes->stDbgFsChnInfo.bDropOutputTask)
    {
        s32Ret = mi_sys_RingPool_AppendTailContentTailRecord(pstChnRes->hRingPoolHandle, FALSE, TRUE, &pstTaskInfo->stNextFreeSpace);
        if (MI_SUCCESS != s32Ret)
        {
            MI_VENC_BUG(3170);
        }
        _MI_VENC_IMPL_SetPollState(pstChnRes);
    }
    else
    {
        DBG_INFO(3177, "dev[%u] chn[%u] bDropOutputTask[%u] drop output task directly\n", pstDevRes->u32DevId,
                 pstChnRes->u32ChnId, pstChnRes->stDbgFsChnInfo.bDropOutputTask);
    }
    pstTaskInfo->u32HasEncodeSize = 0;
    pstChnRes->u64SeqNum++;
    pstChnRes->u32LeftStreamBytes += pstEncResult->u32OutputBufUsed;
}

static MI_S32 _MI_VENC_VerifyFps(MI_VENC_ChnAttr_t *pstAttr)
{
    MI_U32 *pu32SrcFrmRateNum, *pu32SrcFrmRateDen;

    switch (pstAttr->stRcAttr.eRcMode)
    {
        case E_MI_VENC_RC_MODE_H264FIXQP:
        case E_MI_VENC_RC_MODE_MJPEGCBR:
        case E_MI_VENC_RC_MODE_H265FIXQP:
            pu32SrcFrmRateNum = &pstAttr->stRcAttr.stAttrH264FixQp.u32SrcFrmRateNum;
            pu32SrcFrmRateDen = &pstAttr->stRcAttr.stAttrH264FixQp.u32SrcFrmRateDen;
            break;
        case E_MI_VENC_RC_MODE_H264CBR:
        case E_MI_VENC_RC_MODE_H264VBR:
        case E_MI_VENC_RC_MODE_H264ABR:
        case E_MI_VENC_RC_MODE_H264AVBR:
        case E_MI_VENC_RC_MODE_H265CBR:
        case E_MI_VENC_RC_MODE_H265VBR:
        case E_MI_VENC_RC_MODE_H265AVBR:
            pu32SrcFrmRateNum = &pstAttr->stRcAttr.stAttrH264Cbr.u32SrcFrmRateNum;
            pu32SrcFrmRateDen = &pstAttr->stRcAttr.stAttrH264Cbr.u32SrcFrmRateDen;
            break;
        case E_MI_VENC_RC_MODE_MJPEGFIXQP:
            pu32SrcFrmRateNum = &pstAttr->stRcAttr.stAttrMjpegFixQp.u32SrcFrmRateNum;
            pu32SrcFrmRateDen = &pstAttr->stRcAttr.stAttrMjpegFixQp.u32SrcFrmRateDen;
            break;
        default:
            DBG_ERR(3236, "Rc mode:%u is not support\n", pstAttr->stRcAttr.eRcMode);
            return MI_ERR_VENC_ILLEGAL_PARAM;
    }

    if (*pu32SrcFrmRateDen == 0)
    {
        DBG_ERR(3241, "Input invalid u32SrcFrmRateDen:%d. Overwrite it into 1\n", *pu32SrcFrmRateDen);
        *pu32SrcFrmRateDen = 1;
    }

    if (*pu32SrcFrmRateNum == 0)
    {
        DBG_ERR(3246, "Input invalid u32SrcFrmRateNum:%d. Overwrite it into 30\n", *pu32SrcFrmRateNum);
        *pu32SrcFrmRateNum = 30;
    }

    if (*pu32SrcFrmRateNum / *pu32SrcFrmRateDen > 120)
    {
        DBG_ERR(3251, "Input invalid FPS:%d/%d is over %d, set 30/1 by default\n", *pu32SrcFrmRateNum,
                *pu32SrcFrmRateDen, 120);
        *pu32SrcFrmRateNum = 30;
        *pu32SrcFrmRateDen = 1;
    }

    return MI_SUCCESS;
}

static inline MI_U32 _MI_VENC_ChooseIP(MI_VENC_CHN VeChn, MI_VENC_ChnAttr_t *pstAttr)
{
    MI_U32 u32MbCurChn;
    MI_VENC_DevRes_t *apstDevRes[2] = {NULL, NULL};
    MI_U32 u32DevId;
    MI_VENC_Dev_e eDevType;

    switch (pstAttr->stVeAttr.eType)
    {
        case E_MI_VENC_MODTYPE_H264E:
            eDevType = E_MI_VENC_DEV_H264;
            _MI_VENC_GetDevIdByCodecType(eDevType, &u32DevId);
            apstDevRes[0] = _stModRes.astDevRes + u32DevId;
            u32MbCurChn = (ALIGN(pstAttr->stVeAttr.stAttrH264e.u32MaxPicWidth, 16) >> 4)
                          * (ALIGN(pstAttr->stVeAttr.stAttrH264e.u32MaxPicHeight, 16) >> 4);
            switch (pstAttr->stRcAttr.eRcMode)
            {
                case E_MI_VENC_RC_MODE_H264CBR:
                    _stModRes.pastChnRes[VeChn]->u32MbRate =
                        u32MbCurChn * pstAttr->stRcAttr.stAttrH264Cbr.u32SrcFrmRateNum / pstAttr->stRcAttr.stAttrH264Cbr.u32SrcFrmRateDen;
                    break;
                case E_MI_VENC_RC_MODE_H264VBR:
                    _stModRes.pastChnRes[VeChn]->u32MbRate =
                        u32MbCurChn * pstAttr->stRcAttr.stAttrH264Vbr.u32SrcFrmRateNum / pstAttr->stRcAttr.stAttrH264Vbr.u32SrcFrmRateDen;
                    break;
                case E_MI_VENC_RC_MODE_H264ABR:
                    _stModRes.pastChnRes[VeChn]->u32MbRate =
                        u32MbCurChn * pstAttr->stRcAttr.stAttrH264Abr.u32SrcFrmRateNum / pstAttr->stRcAttr.stAttrH264Abr.u32SrcFrmRateDen;
                    break;
                case E_MI_VENC_RC_MODE_H264AVBR:
                    _stModRes.pastChnRes[VeChn]->u32MbRate =
                        u32MbCurChn * pstAttr->stRcAttr.stAttrH264Avbr.u32SrcFrmRateNum / pstAttr->stRcAttr.stAttrH264Avbr.u32SrcFrmRateDen;
                    break;
                case E_MI_VENC_RC_MODE_H264FIXQP:
                    _stModRes.pastChnRes[VeChn]->u32MbRate =
                        u32MbCurChn * pstAttr->stRcAttr.stAttrH264FixQp.u32SrcFrmRateNum / pstAttr->stRcAttr.stAttrH264FixQp.u32SrcFrmRateDen;
                    break;
                default:
                    DBG_ERR(3300, "stVeAttr.eType[%d] and stRcAttr.eRcMode[%d] dismatched\n", pstAttr->stVeAttr.eType,
                            pstAttr->stRcAttr.eRcMode);
                    return E_MI_VENC_DEV_ID_MAX;
            }
            u32DevId = apstDevRes[0] - &_stModRes.astDevRes[0];
            break;
        case E_MI_VENC_MODTYPE_H265E:
            eDevType = E_MI_VENC_DEV_H265;
            _MI_VENC_GetDevIdByCodecType(eDevType, &u32DevId);
            apstDevRes[0] = _stModRes.astDevRes + u32DevId;
            u32MbCurChn = (ALIGN(pstAttr->stVeAttr.stAttrH265e.u32MaxPicWidth, 16) >> 4)
                          * (ALIGN(pstAttr->stVeAttr.stAttrH265e.u32MaxPicHeight, 16) >> 4);
            switch (pstAttr->stRcAttr.eRcMode)
            {
                case E_MI_VENC_RC_MODE_H265CBR:
                    _stModRes.pastChnRes[VeChn]->u32MbRate =
                        u32MbCurChn * pstAttr->stRcAttr.stAttrH265Cbr.u32SrcFrmRateNum / pstAttr->stRcAttr.stAttrH265Cbr.u32SrcFrmRateDen;
                    break;
                case E_MI_VENC_RC_MODE_H265VBR:
                    _stModRes.pastChnRes[VeChn]->u32MbRate =
                        u32MbCurChn * pstAttr->stRcAttr.stAttrH265Vbr.u32SrcFrmRateNum / pstAttr->stRcAttr.stAttrH265Vbr.u32SrcFrmRateDen;
                    break;
                case E_MI_VENC_RC_MODE_H265AVBR:
                    _stModRes.pastChnRes[VeChn]->u32MbRate =
                        u32MbCurChn * pstAttr->stRcAttr.stAttrH265Avbr.u32SrcFrmRateNum / pstAttr->stRcAttr.stAttrH265Avbr.u32SrcFrmRateDen;
                    break;
                case E_MI_VENC_RC_MODE_H265FIXQP:
                    _stModRes.pastChnRes[VeChn]->u32MbRate =
                        u32MbCurChn * pstAttr->stRcAttr.stAttrH265FixQp.u32SrcFrmRateNum / pstAttr->stRcAttr.stAttrH265FixQp.u32SrcFrmRateDen;
                    break;
                default:
                    DBG_ERR(3333, "stVeAttr.eType[%d] and stRcAttr.eRcMode[%d] dismatched\n", pstAttr->stVeAttr.eType,
                            pstAttr->stRcAttr.eRcMode);
                    return E_MI_VENC_DEV_ID_MAX;
            }
            u32DevId = apstDevRes[0] - &_stModRes.astDevRes[0];
            break;
        case E_MI_VENC_MODTYPE_JPEGE:
            eDevType = E_MI_VENC_DEV_JPEG;
            _MI_VENC_GetDevIdByCodecType(eDevType, &u32DevId);
            break;
        default:
            break;
    }

    return u32DevId;
}

static MI_S32 _MI_VENC_ValidateResolution(MI_VENC_ChnAttr_t *pstAttr, MI_VENC_DevRes_t *pstDevRes)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_U32 u32W = 0, u32H = 0;
    MI_U32 u32MaxW = 0, u32MaxH = 0;
    MI_VENC_Dev_e eDevType;

    s32Ret = _MI_VENC_GetResolution(pstAttr, &u32W, &u32H);
    if (s32Ret != MI_SUCCESS)
    {
        DBG_ERR(3361, "Unable to get resolution\n");
        return MI_ERR_VENC_ILLEGAL_PARAM;
    }

    s32Ret = _MI_VENC_GetMaxResolution(pstAttr, &u32MaxW, &u32MaxH);
    if (s32Ret != MI_SUCCESS)
    {
        DBG_ERR(3368, "Unable to get max resolution\n");
        return MI_ERR_VENC_ILLEGAL_PARAM;
    }

    eDevType = _MI_VENC_MappingModType(pstAttr->stVeAttr.eType);
    if (eDevType >= E_MI_VENC_DEV_MAX)
    {
        DBG_ERR(3375, "Dev type:%u error\n", eDevType);
        return MI_ERR_VENC_ILLEGAL_PARAM;
    }

    u32MaxW = _MI_VENC_GetMaxAlignWidth(u32MaxW, eDevType);
    u32MaxH = _MI_VENC_GetMaxAlignHeight(u32MaxH, eDevType);
    if (u32W > u32MaxW)
    {
        DBG_ERR(3383, "Resolution requested(%dx%d) exceeds max resolution(%dx%d)\n", u32W, u32H, u32MaxW, u32MaxH);
        return MI_ERR_VENC_ILLEGAL_PARAM;
    }

    if (u32MaxW * u32MaxH > _MI_VENC_GetMaxAlignWidth(max_width, eDevType) * _MI_VENC_GetMaxAlignHeight(max_height, eDevType))
    {
        DBG_ERR(3389, "Channel max resolution(%dx%d) exceeds device max resolution(%dx%d, %dx%d)\n", u32MaxW, u32MaxH,
                max_width, max_height, _MI_VENC_GetMaxAlignWidth(max_width, eDevType),
                _MI_VENC_GetMaxAlignHeight(max_height, eDevType));
        return MI_ERR_VENC_ILLEGAL_PARAM;
    }

    if (!pstDevRes)
    {
        DBG_WRN(3396, "NULL device\n");
    }
    else
    {

        if ((u32W & (pstDevRes->astAlign[eDevType].u32AlignW - 1)) | (u32H & (pstDevRes->astAlign[eDevType].u32AlignH - 1)))
        {
            DBG_ERR(3406, "Invalid Resolution %dx%d, which should align with %dx%d\n", u32W, u32H,
                    pstDevRes->astAlign[eDevType].u32AlignW, pstDevRes->astAlign[eDevType].u32AlignH);
            return MI_ERR_VENC_ILLEGAL_PARAM;
        }
    }
    if (u32W < pstDevRes->astSpec[eDevType].u32MinWidth || u32H < pstDevRes->astSpec[eDevType].u32MinHeight)
    {
        DBG_ERR(3413, "Invalid Resolution %dx%d, MinWidth is %d and MinHeight is %d\n", u32W, u32H,
                pstDevRes->astSpec[eDevType].u32MinWidth, pstDevRes->astSpec[eDevType].u32MinHeight);
        return MI_ERR_VENC_ILLEGAL_PARAM;
    }

    if (u32W > pstDevRes->astSpec[eDevType].u32MaxWidth || u32W * u32H > pstDevRes->astSpec[eDevType].u32MaxPixel)
    {
        DBG_ERR(3419, "Invalid Resolution %dx%d, MaxWidth is %d and MaxPixel is %d\n", u32W, u32H,
                pstDevRes->astSpec[eDevType].u32MaxWidth, pstDevRes->astSpec[eDevType].u32MaxPixel);
        return MI_ERR_VENC_ILLEGAL_PARAM;
    }

    return s32Ret;
}

static inline MI_S32 _MI_VENC_ClearRoiAttrIfResChange(MI_U32 u32OriWidth, MI_U32 u32OriHeight, MI_VENC_ChnRes_t *pstChnRes)
{
    MI_S32 s32Ret;
    MI_U32 u32Width;
    MI_U32 u32Height;

    s32Ret = _MI_VENC_GetResolution(&pstChnRes->stChnAttr, &u32Width, &u32Height);
    if (s32Ret != MI_SUCCESS)
    {
        DBG_ERR(3436, "Unable to get resolution\n");
        return s32Ret;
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
        pstChnRes->bSetCusMap = TRUE;
        pstChnRes->bSetRoi = FALSE;
        DBG_WRN(3451, "the resolution (%u %u) has been changed to (%u %u), clear the ROI area\n", u32OriWidth, u32OriHeight,
                u32Width, u32Height);
    }

    return s32Ret;
}

static inline MI_S32 _MI_VENC_UpdateResolution(MI_VENC_ChnRes_t *pstChnRes, MI_U16 u16Width, MI_U16 u16Height)
{
    MI_S32 s32Ret;
    MI_U32 u32OriWidth;
    MI_U32 u32OriHeight;
    MI_VENC_ChnAttr_t *pstAttr = &pstChnRes->stChnAttr;

    s32Ret = _MI_VENC_GetResolution(pstAttr, &u32OriWidth, &u32OriHeight);
    if (s32Ret != MI_SUCCESS)
    {
        DBG_ERR(3468, "Unable to get resolution\n");
        return s32Ret;
    }

    s32Ret = _MI_VENC_SetResolution(pstAttr, u16Width, u16Height);
    if (s32Ret != MI_SUCCESS)
    {
        DBG_ERR(3475, "Unable to set resolution\n");
        return s32Ret;
    }

    s32Ret = _MI_VENC_ValidateResolution(pstAttr, pstChnRes->pstDevRes);
    if (s32Ret != MI_SUCCESS)
    {
        if (_MI_VENC_SetResolution(pstAttr, u32OriWidth, u32OriHeight) != MI_SUCCESS)
        {
            DBG_ERR(3485, "Unable to set resolution\n");
        }
        return s32Ret;
    }

    DBG_WRN(3490, "Auto change chn[%d] resolution from [%dx%d] to [%dx%d]\n", pstChnRes->u32ChnId, u32OriWidth, u32OriHeight,
            u16Width, u16Height);
    _MI_VENC_ClearRoiAttrIfResChange(u32OriWidth, u32OriHeight, pstChnRes);
    pstChnRes->bSetConfig = TRUE;
    pstChnRes->bSetVeAttr = TRUE;

    return s32Ret;
}

static inline MI_S32 _MI_VENC_ConfigureEarlyTerminate(MI_VENC_ChnRes_t *pstChnRes, MI_BOOL bEnable)
{
    MI_S32 s32Ret = MI_SUCCESS;

    if (pstChnRes->stChnAttr.stVeAttr.eType == E_MI_VENC_MODTYPE_H265E)
    {
        MHAL_VENC_EarlyTerminate_t stEarlyTerm;

        memset(&stEarlyTerm, 0, sizeof(stEarlyTerm));
        stEarlyTerm.stVerCtl.u32Size = sizeof(stEarlyTerm);
        stEarlyTerm.stVerCtl.u32Version = 1;
        stEarlyTerm.bEnable = bEnable;
        if (MHAL_VENC_SetParam(pstChnRes, E_MHAL_VENC_265_EARLY_TERMINATE, (MHAL_VENC_Param_t *)&stEarlyTerm) != MI_SUCCESS)
        {
            DBG_ERR(3512, "Unable to open early terminate\n");
            return MI_ERR_VENC_ILLEGAL_PARAM;
        }
        DBG_INFO(3516, "successfully configure early terminate:[%u]\n", bEnable);
    }

    return s32Ret;
}

static MI_S32 _MI_VENC_GetRoiCfg(MI_VENC_ChnRes_t *pstChnRes, MHAL_VENC_RoiMode_e eRoiMode, MHAL_VENC_RoiCfg_t *pstMhalRoiCfg)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MHAL_VENC_IDX eMhalIndex;

    if (pstChnRes == NULL)
    {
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
            DBG_ERR(3547, "not support eType:%u\n", pstChnRes->stChnAttr.stVeAttr.eType);
            return MI_ERR_VENC_NOT_SUPPORT;
    }
    pstMhalRoiCfg->eRoiMode = eRoiMode;

    s32Ret = MHAL_VENC_GetParam(pstChnRes, eMhalIndex, (MHAL_VENC_Param_t *)pstMhalRoiCfg);
    if (s32Ret != MI_SUCCESS)
    {
        DBG_ERR(3555, "Get Param err 0x%X.\n", s32Ret);
        return MI_ERR_VENC_UNDEFINED;
    }

    return s32Ret;
}

static inline MI_S32 _MI_VENC_RestoreChn(MI_VENC_ChnRes_t *pstChnRes)
{
    MI_S32 s32Ret;
    MHAL_VENC_ParamInt_t stInt;

    stInt.stVerCtl.u32Size = sizeof(stInt);
    stInt.stVerCtl.u32Version = 1;
    stInt.u32Val = use_ring_ref;
    s32Ret = MHAL_VENC_SetParam(pstChnRes, E_MHAL_VENC_RESTORE, (MHAL_VENC_Param_t *)&stInt);
    if (s32Ret != MI_SUCCESS)
    {
        DBG_ERR(3570, "Unable to restore at CH%2d err:%X\n", pstChnRes->u32ChnId, s32Ret);
        return s32Ret;
    }

    return s32Ret;
}

static inline MI_S32 _MI_VENC_IsFrameLost(MI_VENC_ChnRes_t *pstChnRes, MHAL_VENC_EncResult_t *pstEncResult)
{
    MI_BOOL bDropFrame = FALSE;

    if (pstChnRes->stDbgFsChnInfo.s32DbgFrmLost > 1)
    {
        if (pstEncResult->stFrameInfo.eRefType == E_MHAL_VENC_REF_TYPE_BASE_IDR)
        {
            MI_VENC_PRINT_LV(TRUE, 3584, "CH%2d I:%d\n", pstChnRes->u32ChnId, pstEncResult->u32OutputBufUsed);
        }
        else
        {
            MI_VENC_PRINT_LV(TRUE, 3588, "CH%2d P:%d\n", pstChnRes->u32ChnId, pstEncResult->u32OutputBufUsed);
        }
    }

    if (pstChnRes->stFrameLost.bFrmLostOpen && pstChnRes->stChnAttr.stVeAttr.eType != E_MI_VENC_MODTYPE_JPEGE)
    {
        if (pstChnRes->stFLCtx.s16DropGap < 0)
        {
            MI_U32 u32FrmThr = pstChnRes->stFLCtx.u32PFrmThr;

            if (pstEncResult->stFrameInfo.eRefType != E_MHAL_VENC_REF_TYPE_BASE_IDR)
            {
                MI_U32 u32CurFrameBytes;

                u32CurFrameBytes = (pstChnRes->stFLCtx.u32WindowBytes + pstEncResult->u32OutputBufUsed
                                    - pstChnRes->stFLCtx.u32FrmBytes[pstChnRes->stFLCtx.u16Idx])
                                   / frm_lost_win;
                if (u32CurFrameBytes > u32FrmThr)
                {
                    pstChnRes->stFLCtx.s16DropGap = pstChnRes->stFrameLost.u32EncFrmGaps - 1;
                    if (pstChnRes->stDbgFsChnInfo.s32DbgFrmLost > 0)
                    {
                        DBG_WRN(3620, "CH%2d Frame Lost\n", pstChnRes->u32ChnId);
                    }
                    pstChnRes->stFLCtx.u32WindowBytes -= pstChnRes->stFLCtx.u32FrmBytes[pstChnRes->stFLCtx.u16Idx];
                    pstChnRes->stFLCtx.u32FrmBytes[pstChnRes->stFLCtx.u16Idx] = 0;
                    pstChnRes->stFLCtx.u16Idx++;
                    if (frm_lost_win == 0)
                    {
                        DBG_ERR(3626, "frm_lost_win must > 0\n");
                        frm_lost_win = 1;
                    }
                    if (pstChnRes->stFLCtx.u16Idx >= frm_lost_win)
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
            MI_VENC_PRINT_LV(pstChnRes->stDbgFsChnInfo.s32DbgFrmLost > 1, 3637, "--\n");
        }

        if (pstEncResult->stFrameInfo.eRefType == E_MHAL_VENC_REF_TYPE_BASE_IDR)
        {
            MI_U32 u32ByteRate;

            if (pstChnRes->stFLCtx.u32GopPBytes)
            {
                pstChnRes->stFLCtx.u32LastGopBytes = pstChnRes->stFLCtx.u32GopIBytes + pstChnRes->stFLCtx.u32GopPBytes;
            }

            if (pstChnRes->stFLCtx.u32LastGopBytes == 0)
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
                u32ByteRate = pstChnRes->stFLCtx.u32LastGopBytes / (pstChnRes->stFLCtx.u32GopFrmCnt + 1)
                              * pstChnRes->stCtx.u32SrcFrmRateNum / pstChnRes->stCtx.u32SrcFrmRateDen;
            }

            if (u32ByteRate == 0)
            {
                DBG_ERR(3667, "0 byte rate\n");
                u32ByteRate = 1;
            }

            pstChnRes->stFLCtx.u32IFrmThr =
                (MI_U64)(pstChnRes->stFrameLost.u32FrmLostBpsThr / 8) * pstEncResult->u32OutputBufUsed / u32ByteRate;
            if (pstChnRes->stDbgFsChnInfo.s32DbgFrmLost > 1)
            {
                MI_VENC_PRINT_LV(TRUE, 3674, "u32ByteRate:%d (bps:%d)\n", u32ByteRate, u32ByteRate * 8);
                MI_VENC_PRINT_LV(TRUE, 3675, "New I.thr:%d  (%d/%d)\n", pstChnRes->stFLCtx.u32IFrmThr, u32ByteRate * 8,
                                 pstChnRes->stFrameLost.u32FrmLostBpsThr);
            }

            if (pstChnRes->stFLCtx.u32LastGopBytes && pstChnRes->stFLCtx.u32GopFrmCnt)
            {
                pstChnRes->stFLCtx.u32PFrmThr = (MI_U64)(pstChnRes->stFrameLost.u32FrmLostBpsThr / 8)
                                                * pstChnRes->stFLCtx.u32GopPBytes * 12 / 10 / u32ByteRate
                                                / pstChnRes->stFLCtx.u32GopFrmCnt;
                if (pstChnRes->stDbgFsChnInfo.s32DbgFrmLost > 1)
                {
                    MI_VENC_PRINT_LV(TRUE, 3685, "GopBytes:%d Last:%d cnt:%d\n", pstChnRes->stFLCtx.u32GopPBytes,
                                     pstChnRes->stFLCtx.u32LastGopBytes, pstChnRes->stFLCtx.u32GopFrmCnt);
                    MI_VENC_PRINT_LV(TRUE, 3687, "New P.thr:%d\n", pstChnRes->stFLCtx.u32PFrmThr);
                }
            }
        }
        else
        {
            pstChnRes->stFLCtx.u32WindowBytes = pstChnRes->stFLCtx.u32WindowBytes + pstEncResult->u32OutputBufUsed
                                                - pstChnRes->stFLCtx.u32FrmBytes[pstChnRes->stFLCtx.u16Idx];
            pstChnRes->stFLCtx.u32FrmBytes[pstChnRes->stFLCtx.u16Idx] = pstEncResult->u32OutputBufUsed;
            pstChnRes->stFLCtx.u16Idx++;
            if (frm_lost_win == 0)
            {
                DBG_ERR(3711, "frm_lost_win must > 0\n");
                frm_lost_win = 1;
            }
            if (pstChnRes->stFLCtx.u16Idx >= frm_lost_win)
            {
                pstChnRes->stFLCtx.u16Idx = 0;
            }
            pstChnRes->stFLCtx.u32GopPBytes += pstEncResult->u32OutputBufUsed;
            pstChnRes->stFLCtx.u32GopFrmCnt++;
        }
    }

    return bDropFrame;
}

static inline MI_BOOL _MI_VENC_IsSuperFrame(MI_VENC_ChnRes_t *pstChnRes, MHAL_VENC_EncResult_t *pstEncResult)
{
    MI_BOOL bDrop = FALSE;

    if (pstChnRes->stSuperFrame.eSuperFrmMode != E_MI_VENC_SUPERFRM_NONE
        && !(pstChnRes->eRcPriority == E_MI_VENC_RC_PRIORITY_BITRATE_FIRST
             && pstChnRes->stStat1s.u32Kbps * 1000 < pstChnRes->stCtx.u32TargetBitrate))
    {
        MI_BOOL bSuperFrame = FALSE;

        if (pstChnRes->stChnAttr.stVeAttr.eType == E_MI_VENC_MODTYPE_JPEGE
            || pstEncResult->stFrameInfo.eRefType == E_MHAL_VENC_REF_TYPE_BASE_IDR)
        {
            MI_VENC_PRINT_LV(pstChnRes->stDbgFsChnInfo.s32DbgSupFrm > 1, 3740, "CH%2d I_bit:%d\n", pstChnRes->u32ChnId,
                             pstEncResult->u32OutputBufUsed * 8);
            if (pstEncResult->u32OutputBufUsed * 8 >= pstChnRes->stSuperFrame.u32SuperIFrmBitsThr)
            {
                if (pstChnRes->stDbgFsChnInfo.s32DbgSupFrm > 0)
                {
                    DBG_WRN(3745, "Super I Frame: CH%02d bits:%d, thr:%d, times:%d\n", pstChnRes->u32ChnId,
                            pstEncResult->u32OutputBufUsed * 8, pstChnRes->stSuperFrame.u32SuperIFrmBitsThr,
                            pstChnRes->stFLCtx.u8AbortCnt);
                }
                bSuperFrame = TRUE;
            }
        }
        else
        {
            MI_VENC_PRINT_LV(pstChnRes->stDbgFsChnInfo.s32DbgSupFrm > 1, 3754, "CH%2d P_bit:%d\n", pstChnRes->u32ChnId,
                             pstEncResult->u32OutputBufUsed * 8);
            if (pstEncResult->u32OutputBufUsed * 8 >= pstChnRes->stSuperFrame.u32SuperPFrmBitsThr)
            {
                if (pstChnRes->stDbgFsChnInfo.s32DbgSupFrm > 0)
                {
                    DBG_WRN(3759, "Super P Frame: CH%02d bits:%d, thr:%d, times:%d\n", pstChnRes->u32ChnId,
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

static inline MI_S32 _MI_VENC_AbortFrame(MI_VENC_ChnRes_t *pstChnRes, MHAL_VENC_EncResult_t *pstEncResult, MI_BOOL *bReencode)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MS_S32 s32MhalRet;
    MI_BOOL bShrinkNextFrame;

    if (pstChnRes->stChnAttr.stVeAttr.eType != E_MI_VENC_MODTYPE_JPEGE)
    {
        if (_eCurrChipIdx > E_MI_SYS_CHIP_IDX_I2M)
        {
            DBG_WRN(3785, "Fail to re-encode/discard, generate next GOP.SuperFrmMode:%u IFrmBitsThr:%u PFrmBitsThr:%u\n",
                    pstChnRes->stSuperFrame.eSuperFrmMode, pstChnRes->stSuperFrame.u32SuperIFrmBitsThr,
                    pstChnRes->stSuperFrame.u32SuperPFrmBitsThr);
            pstChnRes->bRequestIdr = TRUE;
            bShrinkNextFrame = (pstChnRes->stSuperFrame.eSuperFrmMode == E_MI_VENC_SUPERFRM_DISCARD);
            if (bShrinkNextFrame)
            {
                MHAL_VENC_FrameCfg_t stFrame;

                memset(&stFrame, 0, sizeof(stFrame));
                stFrame.stVerCtl.u32Size = sizeof(stFrame);
                stFrame.stVerCtl.u32Version = 1;
                if (pstChnRes->stFLCtx.u8AbortCnt < discard_max_cnt)
                {
                    pstChnRes->stFLCtx.u8AbortCnt++;
                }
                stFrame.u32IFrmSizeThr = 0;
                stFrame.u32PFrmSizeThr = 0;
                s32MhalRet = MHAL_VENC_SetParam(pstChnRes, E_MHAL_VENC_FRAME_CFG, (MHAL_VENC_Param_t *)&stFrame);
                if (s32MhalRet != MI_SUCCESS)
                {
                    DBG_ERR(3806, "Unable to set frame cfg at CH%2d err:%X\n", pstChnRes->u32ChnId, s32MhalRet);
                }
            }
            *bReencode = FALSE;
            return s32Ret;
        }
        _MI_VENC_RestoreChn(pstChnRes);
    }

    if ((pstChnRes->stFLCtx.u8AbortCnt == reencode_max_cnt && *bReencode)
        || (pstChnRes->stFLCtx.u8AbortCnt == discard_max_cnt && !*bReencode))
    {
        pstChnRes->stFLCtx.u8AbortCnt--;
        DBG_WRN(3821, "Fail to re-encode/discard, generate next GOP\n");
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
        if (*bReencode)
        {
            stFrame.s8QpOffset = pstChnRes->stFLCtx.u8AbortCnt * reencode_dqp;
        }
        else
        {
            stFrame.s8QpOffset = pstChnRes->stFLCtx.u8AbortCnt * discard_dqp;
        }
        stFrame.u32IFrmSizeThr = pstChnRes->stSuperFrame.u32SuperIFrmBitsThr * 9 / 10;
        stFrame.u32PFrmSizeThr = pstChnRes->stSuperFrame.u32SuperPFrmBitsThr * 9 / 10;
        s32MhalRet = MHAL_VENC_SetParam(pstChnRes, E_MHAL_VENC_FRAME_CFG, (MHAL_VENC_Param_t *)&stFrame);
        if (s32MhalRet != MI_SUCCESS)
        {
            DBG_ERR(3847, "Unable to set frame cfg at CH%2d err:%X\n", pstChnRes->u32ChnId, s32MhalRet);
        }
    }

    return s32Ret;
}

static inline MI_S32 _MI_VENC_SetRefMemRingMode(MI_VENC_ChnRes_t *pstChnRes, MI_BOOL bEnable)
{
    MI_S32 s32Ret;
    MHAL_VENC_RecRefRing_t stRecRefRing;

    MHAL_VENC_INIT_PARAM(MHAL_VENC_RecRefRing_t, stRecRefRing, 1);
    stRecRefRing.bEnable = bEnable;
    s32Ret = MHAL_VENC_SetParam(pstChnRes, E_MHAL_VENC_REC_REF_RING_ENABLE, (MHAL_VENC_Param_t *)&stRecRefRing);
    if (s32Ret != MI_SUCCESS)
    {
        DBG_ERR(3863, "Set Param err 0x%X.\n", s32Ret);
        return s32Ret;
    }

    return s32Ret;
}

static inline void _MI_VENC_ResetChnRes(MI_VENC_ChnRes_t *pstChnRes)
{
    pstChnRes->bCreate = FALSE;
}

static inline MI_BOOL _MI_VENC_IsInputRingBufMode(MI_VENC_InputSrcBufferMode_e eInputSrcBufferMode)
{
    return (eInputSrcBufferMode == E_MI_VENC_INPUT_MODE_RING_ONE_FRM
            || eInputSrcBufferMode == E_MI_VENC_INPUT_MODE_RING_HALF_FRM);
}

static MI_BOOL _MI_VENC_CoherenceCheckRingMode(MI_U32 u32PicHDivideRingH, MI_VENC_InputSrcBufferMode_e eInputSrcBufferMode)
{
    switch (u32PicHDivideRingH)
    {
        case 1:
            if (eInputSrcBufferMode != E_MI_VENC_INPUT_MODE_RING_ONE_FRM)
            {
                DBG_ERR(3898, "eInputRingBufferMode:%u is wrong value\n", eInputSrcBufferMode);
                return FALSE;
            }
            break;
        case 2:
            if (eInputSrcBufferMode != E_MI_VENC_INPUT_MODE_RING_HALF_FRM)
            {
                DBG_ERR(3908, "eInputRingBufferMode:%u is wrong value\n", eInputSrcBufferMode);
                return FALSE;
            }
            break;
        default:
            DBG_ERR(3913, "only support one and half buffer mode\n");
            return FALSE;
    }

    return TRUE;
}

static inline MHAL_VENC_RingBufferMode_e _MI_VENC_MapInputRingModeMi2Mhal(MI_VENC_InputSrcBufferMode_e eInputSrcBufferMode)
{
    MHAL_VENC_RingBufferMode_e eMhalRingBufferMode = E_MHAL_VENC_RING_BUFFER_ONE;

    switch (eInputSrcBufferMode)
    {
        case E_MI_VENC_INPUT_MODE_RING_ONE_FRM:
            eMhalRingBufferMode = E_MHAL_VENC_RING_BUFFER_ONE;
            break;
        case E_MI_VENC_INPUT_MODE_RING_HALF_FRM:
            eMhalRingBufferMode = E_MHAL_VENC_RING_BUFFER_HALF;
            break;
        default:
            DBG_ERR(3932, "cannot support this input ring mode:%u\n", eInputSrcBufferMode);
            break;
    }

    return eMhalRingBufferMode;
}

static inline MI_S32 _MI_VENC_SetInputPortSideBindMsg(MI_VENC_ChnRes_t *pstChnRes)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_U64 u64Msg = 0;
    MI_U8 u8AlignBuff422W, u8AlignBuff422H;
    MI_U8 u8AlignBuffW, u8AlignBuffH;
    MI_VENC_DevRes_t *pstDevRes;

    if (pstChnRes == NULL || pstChnRes->pstDevRes == NULL)
    {
        DBG_ERR(3948, "null pointer error, pstChnRes:%p\n", pstChnRes);
        return MI_ERR_VENC_NULL_PTR;
    }
    pstDevRes = pstChnRes->pstDevRes;

    if (pstChnRes->eBindType == E_MI_SYS_BIND_TYPE_HW_RING)
    {
        u8AlignBuffW = pstDevRes->astAlign[pstChnRes->eDevType].tInputRing.u32AlignBufW;
        u8AlignBuffH = pstDevRes->astAlign[pstChnRes->eDevType].tInputRing.u32AlignBufH;
        u8AlignBuff422W = pstDevRes->astAlign[pstChnRes->eDevType].tInputRing422.u32AlignBufW;
        u8AlignBuff422H = pstDevRes->astAlign[pstChnRes->eDevType].tInputRing422.u32AlignBufH;
    }
    else if (pstChnRes->eBindType == E_MI_SYS_BIND_TYPE_REALTIME)
    {
        u8AlignBuffW = pstDevRes->astAlign[pstChnRes->eDevType].tInputIMI.u32AlignBufW;
        u8AlignBuffH = pstDevRes->astAlign[pstChnRes->eDevType].tInputIMI.u32AlignBufH;
        u8AlignBuff422W = pstDevRes->astAlign[pstChnRes->eDevType].tInputIMI422.u32AlignBufW;
        u8AlignBuff422H = pstDevRes->astAlign[pstChnRes->eDevType].tInputIMI422.u32AlignBufH;
    }
    else
    {
        u8AlignBuffW = pstDevRes->astAlign[pstChnRes->eDevType].u32AlignW;
        u8AlignBuffH = pstDevRes->astAlign[pstChnRes->eDevType].u32AlignH;
        u8AlignBuff422W = u8AlignBuffW;
        u8AlignBuff422H = u8AlignBuffH;
    }

    pstChnRes->u32BuffAlign = (u8AlignBuff422W << 24) | (u8AlignBuff422H << 16) | (u8AlignBuffW << 8) | u8AlignBuffH;
    u64Msg = ((MI_U64)0x60000000 << 32) | pstChnRes->u32BuffAlign;
    s32Ret = mi_sys_SetInputPortSidebandMsg(pstDevRes->hMiDev, pstChnRes->u32ChnId, 0, 0, u64Msg);

    return s32Ret;
}

static MI_S32 _MI_VENC_SetInputPortBufExtConf(MI_VENC_ChnRes_t *pstChnRes)
{
    MI_S32 s32Ret;
    MI_VENC_DevRes_t *pstDevRes;
    MI_SYS_FrameBufExtraConfig_t stVencInputAlignment;

    if (pstChnRes == NULL || pstChnRes->pstDevRes == NULL)
    {
        DBG_ERR(3995, "null pointer error, pstChnRes:%p\n", pstChnRes);
        return MI_ERR_VENC_NULL_PTR;
    }
    pstDevRes = pstChnRes->pstDevRes;

    if (pstChnRes->eBindType == E_MI_SYS_BIND_TYPE_FRAME_BASE)
    {
        if (pstChnRes->eDevType == E_MI_VENC_DEV_JPEG)
        {
            stVencInputAlignment.u16BufHAlignment = pstDevRes->astAlign[E_MI_VENC_DEV_JPEG].tInputNormal.u32AlignBufW * 2;
            stVencInputAlignment.u16BufVAlignment = pstDevRes->astAlign[E_MI_VENC_DEV_JPEG].tInputNormal.u32AlignBufH;
        }
        else
        {
            stVencInputAlignment.u16BufHAlignment = pstDevRes->astAlign[pstChnRes->eDevType].tInputNormal.u32AlignBufW;
            stVencInputAlignment.u16BufVAlignment = pstDevRes->astAlign[pstChnRes->eDevType].tInputNormal.u32AlignBufH;
        }
    }
    else
    {
        stVencInputAlignment.u16BufHAlignment = 1;
        stVencInputAlignment.u16BufVAlignment = 1;
    }
    stVencInputAlignment.bClearPadding = pstDevRes->astExtraCaps[pstChnRes->eDevType].bNeedPadding;
    if (_eCurrChipIdx > E_MI_SYS_CHIP_IDX_I2M && pstDevRes->u32DevId == 0 && (*pstChnRes->stCtx.pu32H % 8) != 0)
    {
        stVencInputAlignment.bClearPadding = TRUE;
    }
    stVencInputAlignment.u16BufChromaAlignment = 1;

    s32Ret = mi_sys_SetInputPortBufExtConf(pstDevRes->hMiDev, pstChnRes->u32ChnId, 0, 0, &stVencInputAlignment);
    if (s32Ret != MI_SUCCESS)
    {
        DBG_ERR(4038, "chn%u mi_sys_SetInputPortBufExtConf err:0x%x\n", pstChnRes->u32ChnId, s32Ret);
    }

    return s32Ret;
}

static void mi_venc_worker_thread_timeout_monitor(long unsigned int data)
{
    MI_VENC_DevRes_t *pstDevRes = (MI_VENC_DevRes_t *)data;

    mi_sys_NotifyWakeupISREvent(pstDevRes->hMiDev, 0);
}

static inline void _MI_VENC_InitChnOsRes(MI_VENC_CHN VeChn)
{
    MI_VENC_BUG_ON(4051, !_stModRes.pastChnRes[VeChn]);
    CamOsConditionInit(&_stModRes.pastChnRes[VeChn]->CustMapWaitqueue);
    CamOsTsemInit(&_stModRes.pastChnRes[VeChn]->semLock, 1);
    CamOsTsemInit(&_stModRes.pastChnRes[VeChn]->stPollSemlock, 1);
}

static void _MI_VENC_DeInitChnOsRes(MI_VENC_CHN VeChn)
{
    MI_VENC_BUG_ON(4059, !_stModRes.pastChnRes[VeChn]);
    CamOsTsemDeinit(&_stModRes.pastChnRes[VeChn]->semLock);
    CamOsTsemDeinit(&_stModRes.pastChnRes[VeChn]->stPollSemlock);
    CamOsConditionDeinit(&_stModRes.pastChnRes[VeChn]->CustMapWaitqueue);
}

static inline MI_VENC_ChnRes_t *_MI_VENC_AllocChnResHandle(MI_VENC_CHN VeChn)
{
    MI_COMMON_PollFile_t *pstPollFile = NULL;

    if (_stModRes.pastChnRes[VeChn] == NULL)
    {
        _stModRes.pastChnRes[VeChn] = CamOsMemAlloc(sizeof(MI_VENC_ChnRes_t));
        if (_stModRes.pastChnRes[VeChn] == NULL)
        {
            DBG_WRN(4073, "CamOsMemAlloc chn:%d res failed.\n", VeChn);
            return NULL;
        }
    }
    else if (_stModRes.pastChnRes[VeChn]->bCreate)
    {
        DBG_WRN(4081, "CH%2d is already created.\n", VeChn);
        return NULL;
    }
    else
    {
        _MI_VENC_DeInitChnOsRes(VeChn);
        pstPollFile = _stModRes.pastChnRes[VeChn]->pstPollFile;
    }

    memset(_stModRes.pastChnRes[VeChn], 0, sizeof(MI_VENC_ChnRes_t));
    _MI_VENC_InitChnOsRes(VeChn);
    if (pstPollFile)
    {
        _stModRes.pastChnRes[VeChn]->pstPollFile = pstPollFile;
    }

    return _stModRes.pastChnRes[VeChn];
}

/* Waits for a poll in progress, which takes stPollSemlock: not to be called with it held. */
static void _MI_VENC_DetachPollFile(MI_VENC_ChnRes_t *pstChnRes)
{
    MI_COMMON_PollFile_t *pstPollFile;

    CamOsTsemDown(&pstChnRes->stPollSemlock);
    pstPollFile = pstChnRes->pstPollFile;
    pstChnRes->pstPollFile = NULL;
    CamOsTsemUp(&pstChnRes->stPollSemlock);
    MI_COMMON_PollDetach(&pstPollFile);
}

static inline MI_S32 _MI_VENC_FreeChnResHandle(MI_VENC_CHN VeChn)
{
    MI_S32 s32Ret = MI_SUCCESS;

    if (_stModRes.pastChnRes[VeChn])
    {
        _MI_VENC_DetachPollFile(_stModRes.pastChnRes[VeChn]);
        _MI_VENC_DeInitChnOsRes(VeChn);
        CamOsMemRelease(_stModRes.pastChnRes[VeChn]);
        _stModRes.pastChnRes[VeChn] = NULL;
    }

    return s32Ret;
}

static inline MI_VENC_ChnRes_t *_MI_VENC_GetChnResHandle(MI_VENC_CHN VeChn)
{
    if (VeChn < 0 || VeChn >= VENC_MAX_CHN_NUM)
    {
        DBG_ERR(4118, "Invalid channel id:%d\n", VeChn);
        return NULL;
    }

    return _stModRes.pastChnRes[VeChn];
}

static MI_S32 _MI_VENC_FindChnIdByInOutAddr(MI_VENC_DevRes_t *pstDevRes, MS_U64 phyCurrInBuf, MS_U64 phyCurrOutBuf)
{
    MI_S32 s32ChnId;
    MI_VENC_ChnRes_t *pstChnRes;
    MI_VENC_TaskInfo_t *pstTaskInfo;

    if (phyCurrOutBuf == 0)
    {
        DBG_ERR(4133, "output addr is zero!!!\n");
    }
    else
    {
        for (s32ChnId = 0; s32ChnId < VENC_MAX_CHN_NUM; s32ChnId++)
        {
            pstChnRes = _stModRes.pastChnRes[s32ChnId];
            if (pstChnRes && pstChnRes->bCreate && pstChnRes->pstDevRes == pstDevRes)
            {
                CAM_OS_LIST_FOR_EACH_ENTRY(pstTaskInfo, &pstChnRes->list_head_task_info, list_entry_task_info)
                {
                    if (phyCurrInBuf == pstTaskInfo->phyInputYUVBuf1 && phyCurrOutBuf == pstTaskInfo->stNextFreeSpace.PA)
                    {
                        return s32ChnId;
                    }
                }
            }
        }
    }

    DBG_ERR(4155, "phyCurrInBuf:0x%llx phyCurrOutBuf:0x%llx\n", phyCurrInBuf, phyCurrOutBuf);
    for (s32ChnId = 0; s32ChnId < VENC_MAX_CHN_NUM; s32ChnId++)
    {
        pstChnRes = _stModRes.pastChnRes[s32ChnId];
        if (pstChnRes && pstChnRes->bCreate && pstChnRes->pstDevRes == pstDevRes)
        {
            CAM_OS_LIST_FOR_EACH_ENTRY(pstTaskInfo, &pstChnRes->list_head_task_info, list_entry_task_info)
            {
                DBG_ERR(4163, "phyInputYUVBuf1:0x%llx PA:0x%llx\n", pstTaskInfo->phyInputYUVBuf1,
                        pstTaskInfo->stNextFreeSpace.PA);
            }
        }
    }
    MI_VENC_BUG(4167);

    return -1;
}

static inline MI_VENC_TaskInfo_t *_MI_VENC_FindTaskInfoByInOutAddr(MI_VENC_ChnRes_t *pstChnRes, MS_U64 phyCurrInBuf, MS_U64 phyCurrOutBuf)
{
    MI_VENC_TaskInfo_t *pstTaskInfo;

    MI_VENC_BUG_ON(4177, NULL == pstChnRes);
    CAM_OS_LIST_FOR_EACH_ENTRY(pstTaskInfo, &pstChnRes->list_head_task_info, list_entry_task_info)
    {
        if (phyCurrInBuf == pstTaskInfo->phyInputYUVBuf1 && phyCurrOutBuf == pstTaskInfo->stNextFreeSpace.PA)
        {
            return pstTaskInfo;
        }
    }

    DBG_ERR(4186, "Chn%d can't find task info\n", pstChnRes->u32ChnId);
    MI_VENC_BUG(4187);
    return NULL;
}

static MI_S32 _MI_VENC_IMPL_FindChnByInstHandle(MI_VENC_DevId_e eDevId, MHAL_VENC_INST_HANDLE hInst)
{
    MI_VENC_DevRes_t *pstDevRes;
    MI_VENC_ChnRes_t *pstChnRes;
    MI_S32 s32ChnId = -1;
    int i;

    pstDevRes = _stModRes.astDevRes + eDevId;
    MI_VENC_BUG_ON(4201, NULL == pstDevRes);

    if (hInst != NULL)
    {
        s32ChnId = pstDevRes->s32CacheMmaChn;
        if (!(s32ChnId >= 0 && s32ChnId < VENC_MAX_CHN_NUM && _stModRes.pastChnRes[s32ChnId]
              && _stModRes.pastChnRes[s32ChnId]->hInst == hInst))
        {
            s32ChnId = -1;
            for (i = 0; i < ARRAY_SIZE(pstDevRes->pastChnRes); i++)
            {
                pstChnRes = pstDevRes->pastChnRes[i];
                if (pstChnRes && pstChnRes->hInst == hInst)
                {
                    s32ChnId = pstChnRes->u32ChnId;
                    break;
                }
            }
            if (i == ARRAY_SIZE(pstDevRes->pastChnRes))
            {
                DBG_ERR(4226, "cannot find available channel by inst handle:0x%p\n", hInst);
            }
        }
    }

    pstDevRes->s32CacheMmaChn = s32ChnId;
    return s32ChnId;
}

static void _MI_VENC_ReleaseRingPoolRecords(MI_VENC_ChnRes_t *pstChnRes)
{
    MI_S32 s32Ret;
    MI_SYS_RingPool_Record_t stRingPoolRecord;

    if (!pstChnRes->hRingPoolHandle)
    {
        return;
    }
    s32Ret = mi_sys_RingPool_GetHeadRecordTimeout(pstChnRes->hRingPoolHandle, &stRingPoolRecord, TRUE, 0);
    while (MI_SUCCESS == s32Ret)
    {
        mi_sys_RingPool_ReleaseHeadRecord(pstChnRes->hRingPoolHandle, FALSE);
        s32Ret = mi_sys_RingPool_GetHeadRecordTimeout(pstChnRes->hRingPoolHandle, &stRingPoolRecord, TRUE, 0);
    }
}

MI_VENC_TaskInfo_t *_MI_VENC_GetFreeTaskInfo(MI_VENC_ChnRes_t *pstChnRes)
{
    MI_U32 u32TaskIndex;
    MI_VENC_TaskInfo_t *pstTaskInfo = NULL;

    for (u32TaskIndex = 0; u32TaskIndex < pstChnRes->u8MaxTaskCnt; u32TaskIndex++)
    {
        pstTaskInfo = &pstChnRes->pstTaskInfoPool[u32TaskIndex];
        if (!pstTaskInfo->bUsed)
        {
            memset(pstTaskInfo, 0, sizeof(MI_VENC_TaskInfo_t));
            CAM_OS_INIT_LIST_HEAD(&pstTaskInfo->list_entry_task_info);
            CAM_OS_INIT_LIST_HEAD(&pstTaskInfo->list_entry_task_info_of_device);
            pstTaskInfo->bUsed = TRUE;
            break;
        }
    }

    MI_VENC_BUG_ON(4266, u32TaskIndex == pstChnRes->u8MaxTaskCnt);
    return pstTaskInfo;
}

static inline void _MI_VENC_PrintIsrInfo(MI_VENC_DevRes_t *pstDevRes, MI_VENC_ChnRes_t *pstChnRes)
{
    MI_VENC_BUG_ON(4272, NULL == pstDevRes);
    DBG_WRN(4274, "chn[%u] InFrameCnt:%u OutFrameCnt:%u IsrCnt:[frmDone%u bufFull(%u %u) sliceDone%u ringFull%u timeout%u other%u total%u]\n",
            pstChnRes->u32ChnId, pstChnRes->u32InFrameCnt, pstChnRes->u32OutFrameCnt, pstDevRes->u32FrmDoneIsrCnt,
            pstDevRes->u32BufFullIsrCnt, pstDevRes->u32FakeBufFullIsrCnt, pstDevRes->u32SliceDoneIsrCnt,
            pstDevRes->u32RingFullIsrCnt, pstDevRes->u32HwTimeoutIsrCnt, pstDevRes->u32OtherIsrCnt, pstDevRes->u32IsrCnt);
}

void _MI_VENC_PutTaskInfo(MI_VENC_TaskInfo_t *pstTaskInfo)
{
    if (pstTaskInfo)
    {
        CAM_OS_LIST_DEL(&pstTaskInfo->list_entry_task_info);
        CAM_OS_LIST_DEL(&pstTaskInfo->list_entry_task_info_of_device);
        memset(pstTaskInfo, 0, sizeof(MI_VENC_TaskInfo_t));
    }
}

void _MI_VENC_AllocChnTaskInfo(MI_VENC_ChnRes_t *pstChnRes)
{
    MI_VENC_DevRes_t *pstDevRes = pstChnRes->pstDevRes;

    pstChnRes->u8MaxTaskCnt = min(pstDevRes->astExtraCaps[pstChnRes->eDevType].u8MaxCountPerChn, pstDevRes->u8MaxTaskCnt);
    if (!pstChnRes->pstTaskInfoPool)
    {
        pstChnRes->pstTaskInfoPool = CamOsMemAlloc(sizeof(MI_VENC_TaskInfo_t) * pstChnRes->u8MaxTaskCnt);
        memset(pstChnRes->pstTaskInfoPool, 0, sizeof(MI_VENC_TaskInfo_t) * pstChnRes->u8MaxTaskCnt);
    }
}

void _MI_VENC_FreeChnTaskInfo(MI_VENC_ChnRes_t *pstChnRes)
{
    if (pstChnRes->pstTaskInfoPool)
    {
        CamOsMemRelease(pstChnRes->pstTaskInfoPool);
        pstChnRes->pstTaskInfoPool = NULL;
    }
}

MI_VENC_Irqreturn_t VENC_MHE_ISR(unsigned int irq, void *data)
{
    MI_VENC_Dev_e eDevType = E_MI_VENC_DEV_H265;

    VENC_IP_ISR(irq, &eDevType);
    return IRQ_HANDLED;
}

MI_VENC_Irqreturn_t VENC_MFE_ISR(unsigned int irq, void *data)
{
    MI_VENC_Dev_e eDevType = E_MI_VENC_DEV_H264;

    VENC_IP_ISR(irq, &eDevType);
    return IRQ_HANDLED;
}

MI_VENC_Irqreturn_t VENC_JPE_ISR(unsigned int irq, void *data)
{
    MI_VENC_Dev_e eDevType = E_MI_VENC_DEV_JPEG;

    VENC_IP_ISR(irq, &eDevType);
    return IRQ_HANDLED;
}

MI_S32 _MI_VENC_HandleIsr(MI_VENC_DevRes_t *pstDevRes, MI_VENC_Dev_e eDevType, MHAL_VENC_EncStatus_t *pEngStatus)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MHAL_VENC_AddOutBuf_t addOutBuf;
    MI_S32 s32FoundChnId;
    MI_VENC_ChnRes_t *pstChnRes;
    MI_VENC_TaskInfo_t *pstTaskInfo;
    MI_U32 u32TempBufSize;

    s32FoundChnId = _MI_VENC_IMPL_FindChnByInstHandle(pstDevRes->u32DevId, pEngStatus->phInst);
    if (s32FoundChnId < 0)
    {
        s32FoundChnId = _MI_VENC_FindChnIdByInOutAddr(pstDevRes, pEngStatus->phyCurrInBuf, pEngStatus->phyCurrOutBuf);
    }
    MI_VENC_BUG_ON(4352, s32FoundChnId < 0);

    pstChnRes = _MI_VENC_GetChnResHandle(s32FoundChnId);
    pstTaskInfo = _MI_VENC_FindTaskInfoByInOutAddr(pstChnRes, pEngStatus->phyCurrInBuf, pEngStatus->phyCurrOutBuf);
    u32TempBufSize = pstTaskInfo->stNextFreeSpace.u32Length;
    CamOsTimerModify(&pstTaskInfo->monitor_timer, 60);

    if (pEngStatus->eEncSts == E_MHAL_VENC_BUF_RDY_UNDER_RUN || pEngStatus->eEncSts == E_MHAL_VENC_SLICE_DONE)
    {
        if (pstChnRes->stDbgFsChnInfo.s32DumpOut > 0 && pstTaskInfo->eBufState != E_MI_VENC_BUFSTATE_BUF_OVERRIDE)
        {
            MI_VENC_BufFullRecord_t *pstRecord;

            pstRecord = CamOsMemAlloc(sizeof(MI_VENC_BufFullRecord_t));
            pstRecord->VA_In_Kernel = pstTaskInfo->stNextFreeSpace.VA_In_Kernel;
            pstRecord->u32Length = pstTaskInfo->stNextFreeSpace.u32Length;
            CAM_OS_LIST_ADD_TAIL(&pstRecord->list_entry_record_buf_full, &pstChnRes->list_head_record_buf_full);
        }

        if (pEngStatus->eEncSts == E_MHAL_VENC_BUF_RDY_UNDER_RUN)
        {
            if (pstTaskInfo->stNextFreeSpace.u32Length > pEngStatus->u32CurrOutBufSize)
            {
                DBG_KMSG(4377, "chn%u stNextFreeSpace.u32Length:0x%x > engStatus.u32CurrOutBufSize:0x%x\n", pstChnRes->u32ChnId,
                          pstTaskInfo->stNextFreeSpace.u32Length, pEngStatus->u32CurrOutBufSize);
                if (pEngStatus->u32CurrOutBufSize == 0)
                {
                    DBG_ERR(4383, "chn%u stNextFreeSpace.u32Length:0x%x > engStatus.u32CurrOutBufSize:0x%x\n", pstChnRes->u32ChnId,
                            pstTaskInfo->stNextFreeSpace.u32Length, pEngStatus->u32CurrOutBufSize);
                    MI_VENC_BUG(4386);
                }
                pstDevRes->u32FakeBufFullIsrCnt++;
                pstTaskInfo->stNextFreeSpace.u32Length = pEngStatus->u32CurrOutBufSize;
            }
            else if (pstTaskInfo->stNextFreeSpace.u32Length < pEngStatus->u32CurrOutBufSize)
            {
                DBG_ERR(4397, "chn%u stNextFreeSpace.u32Length:0x%x < engStatus.u32CurrOutBufSize:0x%x\n", pstChnRes->u32ChnId,
                        pstTaskInfo->stNextFreeSpace.u32Length, pEngStatus->u32CurrOutBufSize);
                MI_VENC_BUG(4400);
            }
        }
        else
        {
            if (pstTaskInfo->stNextFreeSpace.u32Length < pEngStatus->u32CurrOutBufSize)
            {
                DBG_ERR(4412, "chn%u stNextFreeSpace.u32Length:0x%x < engStatus.u32CurrOutBufSize:0x%x\n", pstChnRes->u32ChnId,
                        pstTaskInfo->stNextFreeSpace.u32Length, pEngStatus->u32CurrOutBufSize);
                MI_VENC_BUG(4415);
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
            pstTaskInfo->stNextFreeSpace.u64ExtFlags |= (pstChnRes->stChnAttr.stVeAttr.eType << 1);
            MI_VENC_BUG_ON(4427, pstTaskInfo->stNextFreeSpace.u32Length == 0);

            s32Ret = mi_sys_RingPool_AppendTailContentTailRecord(pstChnRes->hRingPoolHandle, TRUE, FALSE,
                                                                &pstTaskInfo->stNextFreeSpace);
            if (s32Ret != MI_SUCCESS)
            {
                DBG_ERR(4432, "eDevType[%u] chn[%u] mi_sys_RingPool_AppendTailContentTailRecord ret=%d\n", eDevType, s32FoundChnId,
                        s32Ret);
                MI_VENC_BUG(4434);
            }

            if (pEngStatus->eEncSts == E_MHAL_VENC_SLICE_DONE)
            {
                _MI_VENC_IMPL_SetPollState(pstChnRes);
            }

            s32Ret = mi_sys_RingPool_EnsureTailSpaceInISR(pstChnRes->hRingPoolHandle, &pstTaskInfo->stNextFreeSpace,
                                                          &pstTaskInfo->stNextFreeSpace, TRUE);
            if (s32Ret != MI_SUCCESS)
            {
                pstTaskInfo->eBufState = E_MI_VENC_BUFSTATE_BUF_OVERRIDE;
                DBG_KMSG(4451, "eDevType[%u] chn[%u] drop frame due to output buffer full\n", eDevType, s32FoundChnId);
            }
        }

        if (pstTaskInfo->eBufState == E_MI_VENC_BUFSTATE_BUF_OVERRIDE)
        {
            pstTaskInfo->stNextFreeSpace.u32Length = u32TempBufSize;
        }

        memset(&addOutBuf, 0, sizeof(addOutBuf));
        addOutBuf.phyOutBuff = pstTaskInfo->stNextFreeSpace.PA;
        addOutBuf.u32OutBuffSize = pstTaskInfo->stNextFreeSpace.u32Length;
        MHAL_VENC_EncodeAddOutBuff(pstDevRes, eDevType, &addOutBuf);
    }
    else
    {
        DBG_ERR(4465, "eDevType[%u] status[%u]!\n", eDevType, pEngStatus->eEncSts);
    }

    return s32Ret;
}

MI_VENC_Irqreturn_t VENC_IP_ISR(int irq, void *data)
{
    MI_S32 s32Ret;
    MI_VENC_Dev_e eDevType;
    MI_U32 u32DevId;
    MHAL_VENC_EncStatus_t engStatus;
    MI_VENC_DevRes_t *pstDevRes;
    MI_VENC_ChnRes_t *pstChnRes;

    eDevType = *(MI_VENC_Dev_e *)data;
    _MI_VENC_GetDevIdByCodecType(eDevType, &u32DevId);
    pstDevRes = _stModRes.astDevRes + u32DevId;
    if (pstDevRes)
    {
        if (pstDevRes->aeMiDevType[eDevType] >= E_MI_VENC_DEV_MAX)
        {
            DBG_ERR(4487, "Invalid eMiDevType %d\n", pstDevRes->aeMiDevType[eDevType]);
            return IRQ_HANDLED;
        }
    }
    else
    {
        DBG_ERR(4493, "Null input pointer.\n");
    }

    pstDevRes->u32IsrCnt++;
    s32Ret = MHAL_VENC_GetEngStatus(pstDevRes, eDevType, &engStatus);
    if (s32Ret != MI_ERR_VENC_UNDEFINED)
    {
        switch (engStatus.eEncSts)
        {
            case E_MHAL_VENC_FRM_DONE:
                DBG_INFO(4502, "eDevType[%u] frame done\n", eDevType);
                pstDevRes->u32FrmDoneIsrCnt++;
                break;
            case E_MHAL_VENC_BUF_RDY_UNDER_RUN:
                _MI_VENC_HandleIsr(pstDevRes, eDevType, &engStatus);
                pstDevRes->u32BufFullIsrCnt++;
                break;
            case E_MHAL_VENC_SLICE_DONE:
                _MI_VENC_HandleIsr(pstDevRes, eDevType, &engStatus);
                pstDevRes->u32SliceDoneIsrCnt++;
                break;
            case E_MHAL_VENC_RING_FULL:
                if (eDevType == E_MI_VENC_DEV_JPEG)
                {
                    MI_VENC_TaskInfo_t *pstTaskInfo;

                    if (pstDevRes->u32ChnIdInJpegImi >= VENC_MAX_CHN_NUM)
                    {
                        DBG_ERR(4519, "u32ChnIdInJpegImi:%d\n", pstDevRes->u32ChnIdInJpegImi);
                        MI_VENC_BUG(4520);
                    }
                    pstChnRes = _stModRes.pastChnRes[pstDevRes->u32ChnIdInJpegImi];
                    CAM_OS_LIST_FOR_EACH_ENTRY(pstTaskInfo, &pstChnRes->list_head_task_info, list_entry_task_info)
                    {
                        if (pstTaskInfo->eBufState != E_MI_VENC_BUFSTATE_DROP)
                        {
                            MHAL_VENC_EncodeCancel(pstChnRes);
                            pstTaskInfo->eBufState = E_MI_VENC_BUFSTATE_DROP;
                        }
                    }
                    DBG_KMSG(4531, "eDevType[%u] chn[%u] drop frame due to jpeg imi overflow\n", eDevType, pstChnRes->u32ChnId);
                }
                pstDevRes->u32RingFullIsrCnt++;
                break;
            case E_MHAL_VENC_RE_ENCODE:
            {
                MI_S32 s32FoundChnId;
                MI_VENC_TaskInfo_t *pstTaskInfo;

                s32FoundChnId = _MI_VENC_IMPL_FindChnByInstHandle(u32DevId, engStatus.phInst);
                if (s32FoundChnId < 0)
                {
                    s32FoundChnId = _MI_VENC_FindChnIdByInOutAddr(pstDevRes, engStatus.phyCurrInBuf, engStatus.phyCurrOutBuf);
                }
                pstChnRes = _MI_VENC_GetChnResHandle(s32FoundChnId);
                if (eDevType != E_MI_VENC_DEV_JPEG)
                {
                    pstTaskInfo = CAM_OS_LIST_FIRST_ENTRY(&pstChnRes->list_head_task_info, MI_VENC_TaskInfo_t, list_entry_task_info);
                    CamOsTimerModify(&pstTaskInfo->monitor_timer, 60);
                    if (pstTaskInfo->eBufState == E_MI_VENC_BUFSTATE_BUF_OVERRIDE || pstTaskInfo->eBufState == E_MI_VENC_BUFSTATE_BUF_FULL)
                    {
                        s32Ret = mi_sys_RingPool_CancelUnFinishedTailRecord(pstChnRes->hRingPoolHandle, &pstTaskInfo->stNextFreeSpace, TRUE, TRUE);
                        if (s32Ret != MI_SUCCESS)
                        {
                            DBG_ERR(4558, "chn[%u] mi_sys_RingPool_CannelUnFinishedTailRecord ret=%d\n", pstChnRes->u32ChnId, s32Ret);
                            MI_VENC_BUG(4559);
                        }
                    }
                    pstTaskInfo->eBufState = E_MI_VENC_BUFSTATE_ENCODE;
                    pstTaskInfo->u32HasEncodeSize = 0;
                }
                else
                {
                    DBG_ERR(4568, "reencode in jpeg mode, chn:%d", pstChnRes->u32ChnId);
                    MI_VENC_BUG(4569);
                }
                break;
            }
            case E_MHAL_VENC_HW_TIMEOUT:
                CamOsGetMonotonicTime(&pstDevRes->stResetTimeStart);
                if (_eCurrChipIdx > E_MI_SYS_CHIP_IDX_I2M && pstDevRes->u32DevId == 0)
                {
                    pstDevRes->bHWTimeout = TRUE;
                }
                DBG_ERR(4577, "eDevType[%u] timeout\n", eDevType);
                pstDevRes->bHWTimeout = TRUE;
                pstDevRes->u32HwTimeoutIsrCnt++;
                break;
            default:
                DBG_KMSG(4583, "eDevType[%u] status[%u]!\n", eDevType, engStatus.eEncSts);
                pstDevRes->u32OtherIsrCnt++;
                break;
        }
    }
    else
    {
        MHAL_VENC_IsrProc(pstDevRes, eDevType);
    }

    mi_sys_NotifyWakeupISREvent(pstDevRes->hMiDev, 0);
    mi_sys_GetCurPts(&pstDevRes->last_wakeup_event_US);

    return IRQ_HANDLED;
}

static mi_sys_TaskPrepareRes_e _MI_VENC_OnPreProcessInputTask(MHAL_CMDQ_CmdqInterface_t *pstMHALCMDQ, mi_sys_ChnInputTaskInfo_t *pstInputTask, mi_sys_ChnTaskOutBufConfig_t *pstBufConfig, void *pUsrData)
{
    MI_U32 u32ChnId;
    MI_VENC_DevRes_t *pstDevRes;
    MI_VENC_ChnRes_t *pstChnRes;
    MI_SYS_BufInfo_t *pstInputPortBufInfo;
    MI_SYS_BufInfo_t *pstInBuf;
    MI_U32 u32PicWidth;
    MI_U32 u32PicHeight;
    MI_U32 u32OriWidth = 0;
    MI_U32 u32OriHeight = 0;
    MI_S32 s32DevTaskCnt;
    MI_S32 s32ChnTaskCnt;
    MI_S32 s32Ret;

    DBG_ENTER(4615, "");
    MI_VENC_BUG_ON(4616, !pstBufConfig);
    MI_VENC_BUG_ON(4617, !pstInputTask);

    u32ChnId = pstInputTask->u32ChnId;
    if (u32ChnId >= VENC_MAX_CHN_NUM)
    {
        MI_VENC_BUG(4622);
    }

    pstChnRes = _MI_VENC_GetChnResHandle(u32ChnId);
    if (!pstChnRes || !pstChnRes->bCreate)
    {
        DBG_WRN(4628, "chn%u is not created.\n", u32ChnId);
        return E_MI_SYS_TASK_PREPARE_DROP;
    }

    MI_VENC_FLOW_STAT_END(pstChnRes, E_MI_VENC_FLOW_ID_START_TO_FIRST_FRAME_IN);

    MI_VENC_FLOW_STAT_END(pstChnRes, E_MI_VENC_FLOW_ID_DEQUEUE_TO_PREPARE);

    MI_VENC_FLOW_STAT_START(pstChnRes, E_MI_VENC_FLOW_ID_PREPARE_TO_DEQUEUE);

    MI_VENC_FLOW_STAT_AUTO(pstChnRes, E_MI_VENC_FLOW_ID_PREPARE_TO_PREPARE);

    MI_VENC_FLOW_STAT_START(pstChnRes, E_MI_VENC_FLOW_ID_PREPARE);


    CamOsTsemDown(&pstChnRes->semLock);

    if (TRUE != pstChnRes->bStart)
    {
        DBG_WRN(4646, "chn[%u] Stopped\n", u32ChnId);
        goto drop;
    }

    pstDevRes = pstChnRes->pstDevRes;
    MI_VENC_BUG_ON(4651, !((FALSE == pstDevRes->stDevPassRes.stDevPassOpsInfo.reject_cmdq) ^ (NULL == pstMHALCMDQ)));
    pstDevRes->pstCmdq = pstMHALCMDQ;

    pstInputPortBufInfo = pstInputTask->pastInputPortBufInfo[0];
    MI_VENC_BUG_ON(4655, !pstInputPortBufInfo);

    if (!pstChnRes->pstTaskInfoPool)
    {
        _MI_VENC_AllocChnTaskInfo(pstChnRes);
    }

    if (!pstChnRes->hRingPoolHandle)
    {
        if (NORMAL_FRAME_DATA == pstInputPortBufInfo->stFrameData.ePhylayoutType && E_MI_VENC_DEV_ID_JPEG == pstDevRes->u32DevId)
        {
            pstChnRes->u8MaxTaskCnt = 1;
        }
        s32Ret = _MI_VENC_CreateRingPool(pstChnRes);
        if (MI_SUCCESS != s32Ret)
        {
            DBG_ERR(4669, "_MI_VENC_CreateRingPool failed\n");
            goto drop;
        }
    }

    if (pstInputTask->pastInputPortBufInfo[0]->bDrop)
    {
        if (pstChnRes->s32NeedDropCnt > 0)
            pstChnRes->s32NeedDropCnt--;
        DBG_KMSG(4677, "chn[%u]  pastInputPortBufInfo[0]->bDrop %d)\n", u32ChnId, pstInputTask->pastInputPortBufInfo[0]->bDrop);
        goto drop;
    }

    if (TRUE == pstChnRes->stDbgFsChnInfo.bDropInputTask)
        goto drop;

    s32DevTaskCnt = CamOsAtomicRead(&pstDevRes->stAtomTaskCnt);
    MI_VENC_BUG_ON(4684, s32DevTaskCnt < 0 || (s32DevTaskCnt > pstDevRes->u8MaxTaskCnt));

    s32ChnTaskCnt = CamOsAtomicRead(&pstChnRes->stAtomTaskCnt);
    MI_VENC_BUG_ON(4686, s32ChnTaskCnt < 0 || (s32ChnTaskCnt > pstChnRes->u8MaxTaskCnt));
    MI_VENC_BUG_ON(4687, s32ChnTaskCnt > s32DevTaskCnt);

    if (pstDevRes->u8MaxTaskCnt == s32DevTaskCnt
        || pstChnRes->u8MaxTaskCnt == s32ChnTaskCnt
        || TRUE == pstDevRes->bHWTimeout
        || TRUE == pstDevRes->bMITimeout)
    {
        DBG_INFO(4691, "chn[%u] s32ChnTaskCnt[%u] s32DevTaskCnt[%u]\n", u32ChnId, s32ChnTaskCnt, s32DevTaskCnt);
        if (REALTIME_FRAME_DATA == pstInputPortBufInfo->stFrameData.ePhylayoutType)
            goto drop;
        goto busy;
    }

    pstInBuf = pstInputPortBufInfo;
    if (E_MI_SYS_BUFDATA_FRAME != pstInBuf->eBufType)
    {
        DBG_ERR(4701, "chn%u Unsupported in Buf Type %d, please check!!!\n", u32ChnId, pstInBuf->eBufType);
        goto drop;
    }

    if (E_MI_SYS_PIXEL_FRAME_YUV_SEMIPLANAR_420 != pstInBuf->stFrameData.ePixelFormat
        && E_MI_SYS_PIXEL_FRAME_YUV422_YUYV != pstInBuf->stFrameData.ePixelFormat
        && E_MI_SYS_PIXEL_FRAME_YUV_SEMIPLANAR_420_NV21 != pstInBuf->stFrameData.ePixelFormat)
    {
        DBG_ERR(4711, "chn%u Unsupported in Pix Type %d, please check!!!\n", u32ChnId,
                pstInBuf->stFrameData.ePixelFormat);
        goto drop;
    }

    if (E_MI_SYS_PIXEL_FRAME_YUV_SEMIPLANAR_420 != pstInBuf->stFrameData.ePixelFormat
        && E_MI_VENC_DEV_ID_JPEG != pstDevRes->u32DevId)
    {
        DBG_ERR(4720, "Dev%d chn%u only jpeg support in Pix Type %d, please check!!!\n", pstDevRes->u32DevId,
                u32ChnId, pstInBuf->stFrameData.ePixelFormat);
        goto drop;
    }

    if (pstInBuf->stFrameData.stContentCropWindow.u16Width
        && pstInBuf->stFrameData.stContentCropWindow.u16Height)
    {
        u32PicWidth = pstInBuf->stFrameData.stContentCropWindow.u16Width;
        u32PicHeight = pstInBuf->stFrameData.stContentCropWindow.u16Height;
    }
    else
    {
        u32PicWidth = pstInBuf->stFrameData.u16Width;
        u32PicHeight = pstInBuf->stFrameData.u16Height;
    }

    if (RINGBUF_FRAME_DATA == pstInBuf->stFrameData.ePhylayoutType)
    {
        u32PicHeight = pstInBuf->stFrameData.u16RingBufRealTotalHeight;
    }

    pstChnRes->stFrameData.u16BufWidth = pstInBuf->stFrameData.u16Width;
    pstChnRes->stFrameData.u16BufHeight = pstInBuf->stFrameData.u16Height;
    pstChnRes->stFrameData.u16ContentWidth = pstInBuf->stFrameData.stContentCropWindow.u16Width;
    pstChnRes->stFrameData.u16ContentHeight = pstInBuf->stFrameData.stContentCropWindow.u16Height;

    s32Ret = _MI_VENC_GetResolution(&pstChnRes->stChnAttr, &u32OriWidth, &u32OriHeight);
    if (MI_SUCCESS != s32Ret)
    {
        DBG_ERR(4750, "Unable to get resolution\n");
        goto drop;
    }

    if (u32OriWidth != u32PicWidth || u32OriHeight != u32PicHeight)
    {
        if (RINGBUF_FRAME_DATA == pstInBuf->stFrameData.ePhylayoutType)
        {
            MI_BOOL IsYUYV = (E_MI_SYS_PIXEL_FRAME_YUV422_YUYV == pstInBuf->stFrameData.ePixelFormat);

            if (ALIGN(u32OriWidth, MI_VENC_W_ALIGN(IsYUYV, pstChnRes->u32BuffAlign)) == u32PicWidth
                || ALIGN(u32OriHeight, MI_VENC_H_ALIGN(IsYUYV, pstChnRes->u32BuffAlign)) == u32PicHeight)
            {
                DBG_WRN(4762, "chn%u RINGBUF_FRAME_DATA change resolution in dynamic, res[%dx%d]->[%dx%d]\n",
                        pstChnRes->u32ChnId, u32OriWidth, u32OriHeight, u32PicWidth, u32PicHeight);
            }
            else
            {
                DBG_ERR(4766, "chn%u RINGBUF_FRAME_DATA do not support change resolution in dynamic, res[%dx%d]->[%dx%d]\n",
                        pstChnRes->u32ChnId, u32OriWidth, u32OriHeight, u32PicWidth, u32PicHeight);
                goto drop;
            }
        }
        else
        {
            MI_BOOL IsYUYV = (E_MI_SYS_PIXEL_FRAME_YUV422_YUYV == pstInBuf->stFrameData.ePixelFormat);

            if (ALIGN(u32OriWidth, MI_VENC_W_ALIGN(IsYUYV, pstChnRes->u32BuffAlign)) == u32PicWidth
                || ALIGN(u32OriHeight, MI_VENC_H_ALIGN(IsYUYV, pstChnRes->u32BuffAlign)) == u32PicHeight)
            {
                DBG_INFO(4781, "chn%u NORMAL_FRAME_DATA don't need change resolution in dynamic, res[%dx%d]->[%dx%d]\n",
                          pstChnRes->u32ChnId, u32OriWidth, u32OriHeight, u32PicWidth, u32PicHeight);
                goto resolution_done;
            }
        }

        if (MI_SUCCESS != _MI_VENC_UpdateResolution(pstChnRes, u32PicWidth, u32PicHeight))
        {
            goto drop;
        }
    }

resolution_done:
    if (pstChnRes->s32NeedDropCnt > 0 && E_MI_SYS_BIND_TYPE_HW_RING == pstChnRes->eBindType)
    {
        pstChnRes->s32NeedDropCnt--;
        DBG_KMSG(4797, "drop frame %d after bind\n", pstChnRes->s32NeedDropCnt);
        goto drop;
    }

    pstInputTask->u32MaxValidInputPortNum = 1;

    pstBufConfig->bNeedAllocOutputBuf[0] = FALSE;

    CamOsTsemUp(&pstChnRes->semLock);

    MI_VENC_FLOW_STAT_END(pstChnRes, E_MI_VENC_FLOW_ID_PREPARE);

    MI_VENC_FLOW_STAT_START(pstChnRes, E_MI_VENC_FLOW_ID_PREPARE_TO_ENQUEUE);


    return E_MI_SYS_TASK_PREPARE_SUCCESS;

drop:
    pstChnRes->u32InDropCnt++;
    CamOsTsemUp(&pstChnRes->semLock);
    return E_MI_SYS_TASK_PREPARE_DROP;

busy:
    pstChnRes->u32InBlockCnt++;
    CamOsTsemUp(&pstChnRes->semLock);
    return E_MI_SYS_TASK_PREPARE_BUSY;
}

static noinline MI_S32 _MI_VENC_SetJpegParam(MI_VENC_ChnRes_t *pstChnRes, MI_VENC_ParamJpeg_t *pstJpegParam)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MHAL_VENC_RcInfo_t stRc;
    int i;

    MHAL_VENC_INIT_PARAM(MHAL_VENC_RcInfo_t, stRc, 1);
    s32Ret = MHAL_VENC_GetParam(pstChnRes, E_MHAL_VENC_JPEG_RC, &stRc);
    if (MI_SUCCESS != s32Ret)
    {
        DBG_ERR(2690, "dev%u chn%u get param err:0x%x.\n", pstChnRes->pstDevRes->u32DevId, pstChnRes->u32ChnId, s32Ret);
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
    else
    {
        DBG_ERR(2714, "dev%u chn%u RcMode:%d not support GetJpegParam\n", pstChnRes->pstDevRes->u32DevId,
                pstChnRes->u32ChnId, stRc.eRcMode);
        return MI_ERR_VENC_NOT_SUPPORT;
    }
    s32Ret = MHAL_VENC_SetParam(pstChnRes, E_MHAL_VENC_JPEG_RC, &stRc);
    if (MI_SUCCESS != s32Ret)
    {
        DBG_ERR(2723, "dev%u chn%u set param err:0x%x.\n", pstChnRes->pstDevRes->u32DevId, pstChnRes->u32ChnId, s32Ret);
        return MI_ERR_VENC_UNDEFINED;
    }
    if (stRc.eRcMode == E_MHAL_VENC_RC_MODE_JPEGFIXQP)
    {
        pstChnRes->stChnAttr.stRcAttr.stAttrMjpegFixQp.u32Qfactor = pstJpegParam->u32Qfactor;
    }
    return MI_SUCCESS;
}

static mi_sys_TaskStatus_e _MI_VENC_EnqueueInputTask(MHAL_CMDQ_CmdqInterface_t *pstMHALCMDQ, mi_sys_ChnInputTaskInfo_t *pstInputTask, mi_sys_ChnOutputTaskInfo_t *pstOutputTask, void *pUsrData)
{
    MI_S32 s32Ret;
    MI_U32 u32ChnId;
    MI_VENC_ChnRes_t *pstChnRes;
    MI_VENC_DevRes_t *pstDevRes;
    MI_SYS_BufInfo_t *pstInBuf;
    MHAL_VENC_InOutBuf_t stEncBufs;
    MI_U16 u16FrmIdx;
    MI_VENC_TaskInfo_t *pstTaskInfo = NULL;

    DBG_ENTER(4839, "");
    MI_VENC_BUG_ON(4840, !pstInputTask);

    u32ChnId = pstInputTask->u32ChnId;
    if (u32ChnId >= VENC_MAX_CHN_NUM)
    {
        MI_VENC_BUG(4846);
    }

    pstChnRes = _MI_VENC_GetChnResHandle(u32ChnId);
    if (!pstChnRes || !pstChnRes->bCreate)
    {
        DBG_WRN(4852, "chn%u is not created.\n", u32ChnId);
        return E_MI_SYS_TASK_DROP;
    }

    MI_VENC_FLOW_STAT_END(pstChnRes, E_MI_VENC_FLOW_ID_PREPARE_TO_ENQUEUE);

    MI_VENC_FLOW_STAT_AUTO(pstChnRes, E_MI_VENC_FLOW_ID_ENQUEUE_TO_ENQUEUE);

    MI_VENC_FLOW_STAT_START(pstChnRes, E_MI_VENC_FLOW_ID_ENQUEUE);

    CamOsTsemDown(&pstChnRes->semLock);
    pstDevRes = pstChnRes->pstDevRes;
    MI_VENC_BUG_ON(4864, !((FALSE == pstDevRes->stDevPassRes.stDevPassOpsInfo.reject_cmdq) ^ (NULL == pstMHALCMDQ)));

    if (TRUE != pstChnRes->bStart || TRUE != pstChnRes->bBind)
    {
        DBG_KMSG(4869, "Chn[%u] bStart[%u] bBind[%u]\n", u32ChnId, pstChnRes->bStart, pstChnRes->bBind);
        goto drop;
    }

    pstInBuf = pstInputTask->pastInputPortBufInfo[0];
    if (!pstInBuf)
    {
        DBG_ERR(4877, "Chn[%u] Invalid Input buffer, skip input frame\n", u32ChnId);
        goto drop;
    }

    MI_VENC_BUG_ON(4881, pstInBuf->eBufType != E_MI_SYS_BUFDATA_FRAME);

    if (pstInBuf->bEndOfStream) DBG_INFO(4882, "EOS\n");

    if (_eCurrChipIdx < E_MI_SYS_CHIP_IDX_I6E)
        u16FrmIdx = (pstInBuf->u32SequenceNumber & 0x3) + 1;
    else
        u16FrmIdx = 1 << (pstInBuf->u32SequenceNumber % 3);

    mi_sys_Ringpool_GetRecordUnreadNum(pstChnRes->hRingPoolHandle, FALSE, &pstChnRes->u32RingBufUnreadCount);
    if (pstChnRes->u32RingBufUnreadCount) _MI_VENC_IMPL_SetPollState(pstChnRes);
    mi_sys_Ringpool_GetRecordTotalNum(pstChnRes->hRingPoolHandle, FALSE, &pstChnRes->u32RingBufTotalCount);
    if (pstChnRes->u32RingBufTotalCount >= pstChnRes->u32MaxStrmCnt)
    {
        DBG_KMSG(4895, "chn[%u] ring buffer frame count[%u] has exceed %d\n", u32ChnId,
                  pstChnRes->u32RingBufTotalCount, pstChnRes->u32MaxStrmCnt);

        if (RINGBUF_FRAME_DATA == pstInBuf->stFrameData.ePhylayoutType
            && pstMHALCMDQ && _eCurrChipIdx < E_MI_SYS_CHIP_IDX_I6E)
        {
            pstMHALCMDQ->MHAL_CMDQ_CmdqPollRegBits(pstMHALCMDQ, 0x132bfc, u16FrmIdx, 0xf, TRUE);
            pstMHALCMDQ->MHAL_CMDQ_KickOffCmdq(pstMHALCMDQ);
        }
        goto drop;
    }

    _MI_VENC_UpdateRecordMinAllocSize(pstChnRes);

    pstTaskInfo = _MI_VENC_GetFreeTaskInfo(pstChnRes);
    s32Ret = mi_sys_RingPool_EnsureTailSpaceTimeout(pstChnRes->hRingPoolHandle, 0, &pstTaskInfo->stNextFreeSpace, NULL,
                                                    out_pos_reset || E_MI_SYS_BIND_TYPE_REALTIME == pstChnRes->eBindType);
    if (MI_SUCCESS != s32Ret)
    {
        DBG_KMSG(4930, "chn[%u] mi_sys_RingPool_EnsureTailSpaceTimeout ret=%d\n", u32ChnId, s32Ret);
        if (MI_ERR_SYS_NOMEM == s32Ret)
        {
            if (RINGBUF_FRAME_DATA == pstInBuf->stFrameData.ePhylayoutType
                && pstMHALCMDQ && _eCurrChipIdx < E_MI_SYS_CHIP_IDX_I6E)
            {
                pstMHALCMDQ->MHAL_CMDQ_CmdqPollRegBits(pstMHALCMDQ, 0x132bfc, u16FrmIdx, 0xf, TRUE);
                pstMHALCMDQ->MHAL_CMDQ_KickOffCmdq(pstMHALCMDQ);
            }
            goto drop;
        }
        goto busy;
    }

    memset(&stEncBufs, 0, sizeof(stEncBufs));
    stEncBufs.phyInputYUVBuf1 = pstInBuf->stFrameData.phyAddr[0];
    stEncBufs.phyInputYUVBuf2 = pstInBuf->stFrameData.phyAddr[1];
    stEncBufs.phyInputYUVBuf3 = pstInBuf->stFrameData.phyAddr[2];
    stEncBufs.pCmdQ = pstMHALCMDQ;
    stEncBufs.u32InputYUVBuf1Size = pstInBuf->stFrameData.u32Stride[0] * pstInBuf->stFrameData.u16Height;


    stEncBufs.u32InputYUVBuf1Stride = pstInBuf->stFrameData.u32Stride[0];
    stEncBufs.u32InputYUVBuf2Stride = pstInBuf->stFrameData.u32Stride[1];
    stEncBufs.u32InputYUVBuf3Stride = pstInBuf->stFrameData.u32Stride[2];
    stEncBufs.phyOutputBuf = pstTaskInfo->stNextFreeSpace.PA;
    stEncBufs.virtOutputBuf = (MS_U64)(MI_U32)pstTaskInfo->stNextFreeSpace.VA_In_Kernel;
    stEncBufs.pFlushCacheCb = mi_sys_VFlushInvCache;
    stEncBufs.u16FrameIdx = u16FrmIdx;
    stEncBufs.u16InputSource = pstChnRes->u16InputSource;
    stEncBufs.u32Gardient =
        (E_MI_SYS_FRAME_ISP_INFO_TYPE_GLOBAL_GRADIENT == pstInBuf->stFrameData.stFrameIspInfo.eType)
            ? pstInBuf->stFrameData.stFrameIspInfo.uIspInfo.u32GlobalGradient
            : (_eCurrChipIdx >= E_MI_SYS_CHIP_IDX_I6E ? 0x40000 : 0);

    if (RINGBUF_FRAME_DATA == pstInBuf->stFrameData.ePhylayoutType)
    {
        if (E_MI_VENC_INPUT_MODE_RING_ONE_FRM == pstChnRes->stInputSourceConfig.eInputSrcBufferMode)
        {
            stEncBufs.eInputMode = E_MHAL_VENC_INPUT_RING;
            stEncBufs.u16InputSource = pstChnRes->u16InputSource;
            stEncBufs.u16RingBufStartline = 0;
            stEncBufs.u16RingBufHeight = pstInBuf->stFrameData.u16Height;
            stEncBufs.u32InputYUVBuf2Size = stEncBufs.u32InputYUVBuf1Size / 2;
        }
        else
        {
            stEncBufs.eInputMode = E_MHAL_VENC_INPUT_RING;
            stEncBufs.u16InputSource = pstChnRes->u16InputSource;
            stEncBufs.u16RingBufStartline = pstInBuf->stFrameData.u16RingBufStartLine;
            stEncBufs.u16RingBufHeight = pstInBuf->stFrameData.u16Height;
        }

        stEncBufs.u64phyInputYUVBuf1End =
            stEncBufs.phyInputYUVBuf1 + stEncBufs.u16RingBufHeight * pstInBuf->stFrameData.u32Stride[0] - 1;
        stEncBufs.u64phyInputYUVBuf2End =
            stEncBufs.phyInputYUVBuf2 + stEncBufs.u16RingBufHeight * pstInBuf->stFrameData.u32Stride[0] / 2 - 1;
    }
    else if (REALTIME_FRAME_DATA == pstInBuf->stFrameData.ePhylayoutType)
    {
        if (E_MI_SYS_PIXEL_FRAME_YUV_SEMIPLANAR_420 == pstInBuf->stFrameData.ePixelFormat
            || E_MI_SYS_PIXEL_FRAME_YUV_SEMIPLANAR_420_NV21 == pstInBuf->stFrameData.ePixelFormat)
        {
            if (pstInBuf->stFrameData.u16Width > pstChnRes->pstDevRes->astExtraCaps[pstChnRes->eDevType].u32ImiMaxWidth420)
            {
                const MI_SYSCFG_MmapInfo_t *pstMmapInfo = NULL;
                MI_SYSCFG_GetMmapInfo("E_MMAP_ID_EMI", &pstMmapInfo);

                if (pstMmapInfo)
                {
                    DBG_INFO(5008, "chn[%u] MmapInfo:addr[0x%x] u32Size[0x%x]\n", u32ChnId, pstMmapInfo->u32Addr,
                              pstMmapInfo->u32Size);
                }
                else
                {
                    DBG_ERR(5012, "chn[%u] get emi mem from mmap.ini error\n", u32ChnId);
                    MI_VENC_BUG(5013);
                }

                stEncBufs.eInputMode = E_MHAL_VENC_INPUT_EMI;
                stEncBufs.phyInputYUVBuf1 = pstMmapInfo->u32Addr;
                stEncBufs.u32InputYUVBuf1Size = pstInBuf->stFrameData.u16Width * 32;
                stEncBufs.u32InputYUVBuf1Size = ALIGN(stEncBufs.u32InputYUVBuf1Size, 256);


                stEncBufs.phyInputYUVBuf2 = stEncBufs.phyInputYUVBuf1 + stEncBufs.u32InputYUVBuf1Size;
                stEncBufs.u32InputYUVBuf2Size = stEncBufs.u32InputYUVBuf1Size / 2;
                stEncBufs.u32InputYUVBuf2Size = ALIGN(stEncBufs.u32InputYUVBuf2Size, 256);


                MI_VENC_BUG_ON(5027, stEncBufs.u32InputYUVBuf1Size + stEncBufs.u32InputYUVBuf2Size > pstMmapInfo->u32Size);
                goto set_stride;
            }
        }

        stEncBufs.eInputMode = E_MHAL_VENC_INPUT_IMI;
        stEncBufs.phyInputYUVBuf1 = 0;
        stEncBufs.phyInputYUVBuf2 = 0;
        stEncBufs.u32InputYUVBuf1Size = 0;
        stEncBufs.u32InputYUVBuf2Size = 0;
        stEncBufs.u32InputYUVBuf2Stride = 0;
        stEncBufs.u32InputYUVBuf3Stride = 0;
set_stride:
        stEncBufs.u32InputYUVBuf1Stride = ALIGN((MI_U32)pstInBuf->stFrameData.u16Width,
                                                pstChnRes->pstDevRes->astAlign[pstChnRes->eDevType].u32AlignBufW);
        if (E_MI_SYS_PIXEL_FRAME_YUV422_YUYV == pstInBuf->stFrameData.ePixelFormat)
            stEncBufs.u32InputYUVBuf1Stride = stEncBufs.u32InputYUVBuf1Stride * 2;
    }

    stEncBufs.u32OutputBufSize = pstTaskInfo->stNextFreeSpace.u32Length;
    stEncBufs.bRequestI = pstChnRes->bRequestIdr;
    pstChnRes->bRequestIdr = FALSE;
    pstChnRes->bRequestIdrInstant = FALSE;

    if (pstChnRes->eInputFormat != pstInBuf->stFrameData.ePixelFormat)
    {
        if (E_MI_VENC_DEV_ID_JPEG == pstDevRes->u32DevId)
        {
            pstChnRes->eInputFormat = pstInBuf->stFrameData.ePixelFormat;

            pstChnRes->bSetConfig = TRUE;
            pstChnRes->bSetVeAttr = TRUE;
        }
        else
        {
            DBG_ERR(5067, "dev%u chn%u yuv format(%d) not support\n", pstDevRes->u32DevId, pstChnRes->u32ChnId,
                    pstInBuf->stFrameData.ePixelFormat);
            goto drop;
        }
    }

    _MI_VENC_DumpInputBuf(pstChnRes, pstInBuf);

    s32Ret = _MI_VENC_InsertUserData(pstChnRes);
    if (MI_SUCCESS != s32Ret)
    {
        DBG_ERR(5084, "chn[%u] _MI_VENC_InsertUserData err\n", u32ChnId);
        goto drop;
    }

    s32Ret = _MI_VENC_InsertAntiTamperData(pstChnRes);
    if (MI_SUCCESS != s32Ret)
    {
        DBG_ERR(5091, "chn[%u] _MI_VENC_InsertAntiTamperData err\n", u32ChnId);
        goto drop;
    }

    if (pstChnRes->bSetVui)
    {
        s32Ret = _MI_VENC_SetVui(pstChnRes);
        if (MI_SUCCESS != s32Ret)
        {
            DBG_ERR(5100, "chn[%u] _MI_VENC_SetVui err\n", u32ChnId);
        }
        pstChnRes->bSetVui = FALSE;
    }

    if (pstChnRes->bSetConfig)
    {
        s32Ret = _MI_VENC_SetChnConfig(pstChnRes, u32ChnId);
        if (MI_SUCCESS != s32Ret)
        {
            DBG_ERR(5110, "chn[%u] _MI_VENC_SetChnConfig err\n", u32ChnId);
        }

        pstChnRes->bSetConfig = FALSE;
    }

    if (pstChnRes->bRequestEnableIdr)
    {
        s32Ret = _MI_VENC_EnableIdr(pstChnRes);
        if (MI_SUCCESS != s32Ret)
        {
            DBG_ERR(5120, "CH%2d Failed to Set EnableIdr, err 0x%X.\n", u32ChnId, s32Ret);
        }

        pstChnRes->bRequestEnableIdr = FALSE;
    }

    if (pstChnRes->bSetRcAttr)
    {
        s32Ret = _MI_VENC_ConfigRcAttr(pstChnRes, &pstChnRes->stChnAttr);
        if (MI_SUCCESS != s32Ret)
        {
            DBG_ERR(5130, "CH%2d Failed to config RcAttr\n", u32ChnId);
        }

        pstChnRes->bSetRcAttr = FALSE;
    }

    if (pstChnRes->bSetRcParam)
    {
        s32Ret = _MI_VENC_SetRcParam(pstChnRes, &pstChnRes->stRcParam);
        if (MI_SUCCESS != s32Ret)
        {
            DBG_ERR(5140, "chn[%u] _MI_VENC_SetRcParam err\n", u32ChnId);
        }

        pstChnRes->bSetRcParam = FALSE;
    }

    if (pstChnRes->bSetJpegParam)
    {
        s32Ret = _MI_VENC_SetJpegParam(pstChnRes, &pstChnRes->stJpegParam);
        if (MI_SUCCESS != s32Ret)
        {
            DBG_ERR(5150, "chn%u _MI_VENC_SetJpegParam err:0x%x\n", u32ChnId, s32Ret);
        }

        pstChnRes->bSetJpegParam = FALSE;
    }

    if (pstChnRes->bSetCusMap)
    {
        s32Ret = _MI_VENC_SetCustomMap(pstChnRes);
        if (MI_SUCCESS != s32Ret)
        {
            DBG_ERR(5161, "chn[%u] _MI_VENC_SetCustomMap err\n", u32ChnId);
        }
        if (pstChnRes->stDbgFsChnInfo.s32DumpCustMap)
        {
            _MI_VENC_DumpCustMap(pstChnRes);
            pstChnRes->stDbgFsChnInfo.s32DumpCustMap--;
        }
        pstChnRes->bSetCusMap = FALSE;
        CamOsConditionWakeUpAll(&pstChnRes->CustMapWaitqueue);
    }

    mi_venc_RecSwStart(&pstChnRes->pstDevRes->stFps, 0);
    mi_venc_RecSwEnd(&pstChnRes->pstDevRes->stFps, 0, 0);

    if (RINGBUF_FRAME_DATA == pstInBuf->stFrameData.ePhylayoutType && 0 == pstChnRes->u64SeqNum)
    {
        if (pstMHALCMDQ && _eCurrChipIdx < E_MI_SYS_CHIP_IDX_I6E)
        {
            pstMHALCMDQ->MHAL_CMDQ_CmdqPollRegBits(pstMHALCMDQ, 0x132bfc, u16FrmIdx, 0xf, FALSE);
            pstMHALCMDQ->MHAL_CMDQ_KickOffCmdq(pstMHALCMDQ);
        }
    }

    pstChnRes->u32CustMapEnCnt++;

    pstTaskInfo->u32HasEncodeSize = 0;
    pstTaskInfo->stNextFreeSpace.u64Pts = pstInBuf->u64Pts;
    pstTaskInfo->stNextFreeSpace.u64SeqNum = pstChnRes->u64SeqNum;
    pstTaskInfo->stNextFreeSpace.u64ExtFlags = 0;
    pstTaskInfo->stNextFreeSpace.bEndOfStream = pstInBuf->bEndOfStream;
    pstTaskInfo->phyInputYUVBuf1 = stEncBufs.phyInputYUVBuf1;
    pstTaskInfo->u32InputYUVSize = pstInBuf->stFrameData.u32BufSize;
    pstTaskInfo->eBufState = E_MI_VENC_BUFSTATE_ENCODE;
    pstChnRes->u16FrameIdx = stEncBufs.u16FrameIdx;
    pstChnRes->u16RingBufStartline = stEncBufs.u16RingBufStartline;
    pstChnRes->u16RingBufHeight = stEncBufs.u16RingBufHeight;
    pstChnRes->u32Gardient = stEncBufs.u32Gardient;

    DBG_INFO(5209, "chn[%u] frmIdx:sys(%u)->mhal(%u) ringBuf:startLine%u height%u source%u mode%u YBuf(0x%llx 0x%llx %u) UVBuf(0x%llx 0x%llx %u) pCmdQ:0x%p Output:p0x%llx v0x%llx s0x%x\n",
             u32ChnId, pstInBuf->u32SequenceNumber, stEncBufs.u16FrameIdx, stEncBufs.u16RingBufStartline,
             stEncBufs.u16RingBufHeight, stEncBufs.u16InputSource, stEncBufs.eInputMode, stEncBufs.phyInputYUVBuf1,
             stEncBufs.u64phyInputYUVBuf1End, stEncBufs.u32InputYUVBuf1Stride, stEncBufs.phyInputYUVBuf2,
             stEncBufs.u64phyInputYUVBuf2End, stEncBufs.u32InputYUVBuf2Stride, stEncBufs.pCmdQ, stEncBufs.phyOutputBuf,
             stEncBufs.virtOutputBuf, stEncBufs.u32OutputBufSize);

    CAM_OS_LIST_ADD_TAIL(&pstTaskInfo->list_entry_task_info, &pstChnRes->list_head_task_info);
    CAM_OS_LIST_ADD_TAIL(&pstTaskInfo->list_entry_task_info_of_device, &pstDevRes->list_head_task_info_of_device);

    CamOsTimerInit(&pstTaskInfo->monitor_timer);
    CamOsTimerAdd(&pstTaskInfo->monitor_timer, 60, (void *)pstDevRes, mi_venc_worker_thread_timeout_monitor);

    s32Ret = MHAL_VENC_EncodeOneFrame(pstChnRes, &stEncBufs);
    if (MI_SUCCESS != s32Ret)
    {
        if (pstTaskInfo)
            CamOsTimerDelete(&pstTaskInfo->monitor_timer);
        DBG_ERR(5233, "chn[%u] MHAL_VENC_EncodeOneFrame err\n", u32ChnId);
        goto drop;
    }

    if (pstDevRes->bHasReset)
    {
        CamOsGetMonotonicTime(&pstDevRes->stResetTimeEnd);
        pstDevRes->u32LastResetTime = CamOsTimeDiff(&pstDevRes->stResetTimeStart, &pstDevRes->stResetTimeEnd, CAM_OS_TIME_DIFF_MS);
        pstDevRes->bHasReset = FALSE;
    }

    CamOsGetMonotonicTime(&pstTaskInfo->stEnqueTime);
    CamOsAtomicIncReturn(&pstChnRes->stAtomTaskCnt);
    CamOsAtomicIncReturn(&pstDevRes->stAtomTaskCnt);

    pstChnRes->u32InFrameCnt++;


    CamOsTsemUp(&pstChnRes->semLock);

    MI_VENC_FLOW_STAT_END(pstChnRes, E_MI_VENC_FLOW_ID_ENQUEUE);

    MI_VENC_FLOW_STAT_START(pstChnRes, E_MI_VENC_FLOW_ID_ENQUEUE_TO_BARRIER);


    return E_MI_SYS_TASK_RUNING;

drop:
    if (TRUE == pstChnRes->stDbgFsChnInfo.bDropOutputTask)
    {
        MI_SYS_RingPool_Record_t stRingPoolRecord;
        while (MI_SUCCESS == mi_sys_RingPool_GetHeadRecordTimeout(pstChnRes->hRingPoolHandle, &stRingPoolRecord, TRUE, 0))
            mi_sys_RingPool_ReleaseHeadRecord(pstChnRes->hRingPoolHandle, FALSE);
    }
    _MI_VENC_PutTaskInfo(pstTaskInfo);
    pstChnRes->u32InDropCnt++;
    CamOsTsemUp(&pstChnRes->semLock);
    return E_MI_SYS_TASK_DROP;

busy:
    _MI_VENC_PutTaskInfo(pstTaskInfo);
    pstChnRes->u32InBlockCnt++;
    CamOsTsemUp(&pstChnRes->semLock);
    return E_MI_SYS_TASK_RETRY_LATER;
}

static MI_S32 _MI_VENC_BarrierInputTask(MHAL_CMDQ_CmdqInterface_t *pstMHALCMDQ, MI_U32 u32ChnId, void *pUsrData)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_VENC_ChnRes_t *pstChnRes;
    MI_VENC_DevRes_t *pstDevRes;
    MI_S32 s32ChnTaskCnt;

    DBG_ENTER(5289, "");
    if (u32ChnId >= VENC_MAX_CHN_NUM)
    {
        return MI_ERR_VENC_INVALID_CHNID;
    }

    pstChnRes = _MI_VENC_GetChnResHandle(u32ChnId);
    if (!pstChnRes || !pstChnRes->bCreate)
    {
        DBG_WRN(5298, "chn%u is not created.\n", u32ChnId);
        return E_MI_ERR_ILLEGAL_PARAM;
    }

    MI_VENC_FLOW_STAT_END(pstChnRes, E_MI_VENC_FLOW_ID_ENQUEUE_TO_BARRIER);

    MI_VENC_FLOW_STAT_AUTO(pstChnRes, E_MI_VENC_FLOW_ID_BARRIER_TO_BARRIER);

    MI_VENC_FLOW_STAT_START(pstChnRes, E_MI_VENC_FLOW_ID_BARRIER);

    CamOsTsemDown(&pstChnRes->semLock);

    if (TRUE != pstChnRes->bStart)
    {
        CamOsTsemUp(&pstChnRes->semLock);
        return E_MI_ERR_CHN_NOT_STARTED;
    }

    pstDevRes = pstChnRes->pstDevRes;
    MI_VENC_BUG_ON(5317, !((FALSE == pstDevRes->stDevPassRes.stDevPassOpsInfo.reject_cmdq) ^ (NULL == pstMHALCMDQ)));

    s32ChnTaskCnt = CamOsAtomicRead(&pstChnRes->stAtomTaskCnt);
    if (0 == s32ChnTaskCnt
        || s32ChnTaskCnt > pstChnRes->u8MaxTaskCnt)
    {
        DBG_ERR(5323, "chn[%u] venc s32ChnTaskCnt[%u] is wrong, please check\n", u32ChnId, s32ChnTaskCnt);
        CamOsTsemUp(&pstChnRes->semLock);
        return E_MI_ERR_FAILED;
    }

    if (_eCurrChipIdx > E_MI_SYS_CHIP_IDX_I2M)
        MHAL_VENC_BarrierOneFrame(pstChnRes, pstMHALCMDQ);

    CamOsTsemUp(&pstChnRes->semLock);

    MI_VENC_FLOW_STAT_END(pstChnRes, E_MI_VENC_FLOW_ID_BARRIER);

    MI_VENC_FLOW_STAT_START(pstChnRes, E_MI_VENC_FLOW_ID_BARRIER_TO_CHECK);


    return s32Ret;
}

static mi_sys_TaskStatus_e _MI_VENC_CheckInputTaskStatus(MHAL_CMDQ_CmdqInterface_t *pstMHALCMDQ, mi_sys_ChnInputTaskInfo_t *pstInputTask, MI_U32 u32MillsecAfterTaskEnqueued, void *pUsrData)
{
    MI_S32 s32Ret;
    MI_U32 u32ChnId;
    MI_VENC_ChnRes_t *pstChnRes;
    MI_VENC_DevRes_t *pstDevRes;
    MHAL_VENC_InstanceStatus_e eInstanceStatus;
    MI_SYS_BufInfo_t *pstInBuf;
    MI_U32 u32InputTaskTimeOutMS = 500;
    MI_VENC_TaskInfo_t *pstTaskInfo;
    CamOsTimespec_t stCheckTime;
    MI_U32 u32RunningMillsec;

    DBG_ENTER(5357, "");

    u32ChnId = pstInputTask->u32ChnId;
    if (u32ChnId >= VENC_MAX_CHN_NUM)
    {
        MI_VENC_BUG(5362);
    }

    pstChnRes = _MI_VENC_GetChnResHandle(u32ChnId);
    if (!pstChnRes || !pstChnRes->bCreate)
    {
        DBG_WRN(5368, "chn%u is not created.\n", u32ChnId);
        return E_MI_SYS_TASK_DROP;
    }

    MI_VENC_FLOW_STAT_END(pstChnRes, E_MI_VENC_FLOW_ID_BARRIER_TO_CHECK);

    MI_VENC_FLOW_STAT_AUTO(pstChnRes, E_MI_VENC_FLOW_ID_CHECK_TO_CHECK);

    MI_VENC_FLOW_STAT_START(pstChnRes, E_MI_VENC_FLOW_ID_CHECK);

    CamOsTsemDown(&pstChnRes->semLock);

    pstTaskInfo = CAM_OS_LIST_FIRST_ENTRY(&pstChnRes->list_head_task_info, MI_VENC_TaskInfo_t, list_entry_task_info);

    if (TRUE != pstChnRes->bStart)
        goto drop;

    pstDevRes = pstChnRes->pstDevRes;
    MI_VENC_BUG_ON(5387, !((FALSE == pstDevRes->stDevPassRes.stDevPassOpsInfo.reject_cmdq) ^ (NULL == pstMHALCMDQ)));

    if ((E_MI_VENC_BUFSTATE_DROP == pstTaskInfo->eBufState && _eCurrChipIdx < E_MI_SYS_CHIP_IDX_I6E)
        || pstDevRes->bMITimeout)
    {
        DBG_WRN(5392, "chn[%u] drop frame\n", u32ChnId);
        goto drop;
    }

    pstInBuf = pstInputTask->pastInputPortBufInfo[0];

    CamOsGetMonotonicTime(&stCheckTime);
    u32RunningMillsec = CamOsTimeDiff(&pstTaskInfo->stEnqueTime, &stCheckTime, CAM_OS_TIME_DIFF_MS);
    u32RunningMillsec = (u32RunningMillsec < u32MillsecAfterTaskEnqueued) ? u32RunningMillsec : u32MillsecAfterTaskEnqueued;

    s32Ret = MHAL_VENC_CheckInstanceStatus(pstChnRes, &eInstanceStatus);
    if (MI_SUCCESS == s32Ret)
    {
        switch (eInstanceStatus)
        {
            case E_MHAL_VENC_TASK_IDLE:
                goto running;

            case E_MHAL_VENC_TASK_DONE:
                if (E_MI_VENC_BUFSTATE_BUF_OVERRIDE == pstTaskInfo->eBufState)
                {
                    goto cancel;
                }

                goto done;

            case E_MHAL_VENC_TASK_BUSY:
                if (u32RunningMillsec >= u32InputTaskTimeOutMS
                    && (NORMAL_FRAME_DATA == pstInBuf->stFrameData.ePhylayoutType
                        || u32RunningMillsec >= max(u32InputTaskTimeOutMS,
                                                    pstChnRes->stCtx.u32SrcFrmRateDen * 8000 / pstChnRes->stCtx.u32SrcFrmRateNum)))
                {
                    if (_eCurrChipIdx > E_MI_SYS_CHIP_IDX_I2M && E_MI_VENC_DEV_ID_H26x == pstDevRes->u32DevId)
                    {
                        MHAL_VENC_DevPreReset_t stDevPreReset;

                        if (!mi_timeout_reset)
                        {
                            goto running;
                        }

                        MHAL_VENC_INIT_PARAM(MHAL_VENC_DevPreReset_t, stDevPreReset, 1);
                        CamOsTsemUp(&pstChnRes->semLock);
                        if (pstDevRes)
                            CamOsTsemDown(&pstDevRes->semLock);
                        s32Ret = MHAL_VENC_SetDevConfig(pstDevRes, pstChnRes->eDevType, E_MHAL_VENC_DEV_HW_PRERESET, &stDevPreReset);
                        if (MI_SUCCESS != s32Ret)
                        {
                            DBG_ERR(5442, "Unable to pre set\n");
                        }
                        pstDevRes->bMITimeout = TRUE;
                        if (pstDevRes)
                            CamOsTsemUp(&pstDevRes->semLock);
                        CamOsTsemDown(&pstChnRes->semLock);
                    }

                    DBG_WRN(5453, "chn%u process data exceed timeout MillsecAfterTaskEnqueued[%u, %u]\n", u32ChnId,
                            u32RunningMillsec, u32MillsecAfterTaskEnqueued);
                    if (E_MI_VENC_DEV_ID_JPEG == pstDevRes->u32DevId)
                    {
                        MHAL_VENC_EncodeCancel(pstChnRes);
                        goto running;
                    }
                    goto recover;
                }
                DBG_KMSG(5471, "chn%u wait process done MillsecAfterTaskEnqueued[%u, %u]\n", u32ChnId,
                         u32RunningMillsec, u32MillsecAfterTaskEnqueued);
                goto running;

            case E_MHAL_VENC_TASK_HW_TIMEOUT:
                DBG_WRN(5478, "chn%u process exceed timeout MillsecAfterTaskEnqueued[%u, %u]\n", u32ChnId,
                        u32RunningMillsec, u32MillsecAfterTaskEnqueued);
                if (E_MI_VENC_DEV_ID_JPEG == pstDevRes->u32DevId)
                {
                    MHAL_VENC_EncodeCancel(pstChnRes);
                    goto running;
                }
                goto recover;

            default:
                DBG_ERR(5498, "chn[%u] MHAL_VENC_CheckInstanceStatus eInstanceStatus[%u] err\n", u32ChnId, eInstanceStatus);
                break;
        }
    }
    else
    {
        DBG_ERR(5507, "chn[%u] MHAL_VENC_CheckInstanceStatus s32Ret[%d] err\n", u32ChnId, s32Ret);
    }

drop:
    pstTaskInfo->eBufState = E_MI_VENC_BUFSTATE_DROP;
    goto cancel;

recover:
    if (!_stDbgFsInfo[pstDevRes->u32DevId].s32EnableRecover)
    {
        DBG_WRN(5515, "chn%u wait process done MillsecAfterTaskEnqueued[%u, %u]\n", u32ChnId, u32RunningMillsec,
                u32MillsecAfterTaskEnqueued);
        goto running;
    }

    pstTaskInfo->eBufState = E_MI_VENC_BUFSTATE_RECOVER;
    if (_stDbgFsInfo[pstDevRes->u32DevId].s32EnableRunShellScriptWhenHang)
    {
        char szShellScriptAbsolutePath[128] = {0};
        char *argv[] = {"/bin/sh", "-c", szShellScriptAbsolutePath, NULL};
        char *envp[] = {"HOME=/", "PATH=/sbin:/usr/sbin:/bin:/usr/bin", "LD_LIBRARY_PATH=/lib", NULL};
        memcpy(szShellScriptAbsolutePath, _stDbgFsInfo[pstDevRes->u32DevId].szShellScriptAbsolutePath,
               strlen(_stDbgFsInfo[pstDevRes->u32DevId].szShellScriptAbsolutePath) + 1);
        s32Ret = call_usermodehelper(argv[0], argv, envp, UMH_WAIT_PROC);
        printk(KERN_DEBUG "[%s][%d] chn[%u] dump mhal venc status s32Ret[%d]\n", __FUNCTION__, 5531, u32ChnId, s32Ret);
    }

cancel:
    s32Ret = mi_sys_RingPool_CancelUnFinishedTailRecord(pstChnRes->hRingPoolHandle, &pstTaskInfo->stNextFreeSpace, FALSE, FALSE);
    if (MI_SUCCESS != s32Ret)
    {
        DBG_ERR(5541, "chn[%u] mi_sys_RingPool_CannelUnFinishedTailRecord ret=%d\n", u32ChnId, s32Ret);
        MI_VENC_BUG(5542);
    }

    if (pstChnRes->stDbgFsChnInfo.s32DumpOut > 0)
    {
        MI_VENC_BufFullRecord_t *pstRecord, *pstTmpRecord;

        CAM_OS_LIST_FOR_EACH_ENTRY_SAFE(pstRecord, pstTmpRecord, &pstChnRes->list_head_record_buf_full, list_entry_record_buf_full)
        {
            CAM_OS_LIST_DEL_INIT(&pstRecord->list_entry_record_buf_full);
            CamOsMemRelease(pstRecord);
        }
    }

    CamOsTsemUp(&pstChnRes->semLock);
    return E_MI_SYS_TASK_DROP;
running:
    CamOsTimerModify(&pstTaskInfo->monitor_timer, 10);
    CamOsTsemUp(&pstChnRes->semLock);
    return E_MI_SYS_TASK_RUNING;

done:
    pstTaskInfo->eBufState = E_MI_VENC_BUFSTATE_DONE;
    CamOsTsemUp(&pstChnRes->semLock);

    MI_VENC_FLOW_STAT_END(pstChnRes, E_MI_VENC_FLOW_ID_CHECK);

    MI_VENC_FLOW_STAT_START(pstChnRes, E_MI_VENC_FLOW_ID_CHECK_TO_DEQUEUE);


    return E_MI_SYS_TASK_DONE;

}

static mi_sys_TaskStatus_e _MI_VENC_DequeueInputTask(MHAL_CMDQ_CmdqInterface_t *pstMHALCMDQ, mi_sys_ChnInputTaskInfo_t *pstInputTask, void *pUsrData)
{
    mi_sys_TaskStatus_e eTaskStatus = E_MI_SYS_TASK_DONE;
    MI_S32 s32Ret;
    MI_U32 u32ChnId;
    MI_VENC_ChnRes_t *pstChnRes;
    MI_VENC_DevRes_t *pstDevRes;
    MHAL_VENC_EncResult_t stEncResult;
    MI_SYS_BufInfo_t *pstInBuf;
    MI_VENC_TaskInfo_t *pstTaskInfo = NULL;
    MI_S32 s32DevTaskCnt;

    DBG_ENTER(5590, "");
    MI_VENC_BUG_ON(5591, !pstInputTask);

    u32ChnId = pstInputTask->u32ChnId;
    if (u32ChnId >= VENC_MAX_CHN_NUM)
    {
        MI_VENC_BUG(5596);
    }

    pstChnRes = _MI_VENC_GetChnResHandle(u32ChnId);
    if (!pstChnRes || !pstChnRes->bCreate)
    {
        DBG_WRN(5602, "chn%u is not created.\n", u32ChnId);
        return E_MI_SYS_TASK_DROP;
    }

    MI_VENC_FLOW_STAT_END(pstChnRes, E_MI_VENC_FLOW_ID_CHECK_TO_DEQUEUE);

    MI_VENC_FLOW_STAT_AUTO(pstChnRes, E_MI_VENC_FLOW_ID_DEQUEUE_TO_DEQUEUE);

    MI_VENC_FLOW_STAT_START(pstChnRes, E_MI_VENC_FLOW_ID_DEQUEUE);

    pstDevRes = pstChnRes->pstDevRes;
    CamOsTsemDown(&pstChnRes->semLock);
    if (TRUE != pstChnRes->bStart)
    {
        DBG_KMSG(5616, "chn[%u] Stopped\n", u32ChnId);
        goto drop;
    }

    MI_VENC_BUG_ON(5620, !((FALSE == pstDevRes->stDevPassRes.stDevPassOpsInfo.reject_cmdq) ^ (NULL == pstMHALCMDQ)));

    pstTaskInfo = CAM_OS_LIST_FIRST_ENTRY(&pstChnRes->list_head_task_info, MI_VENC_TaskInfo_t, list_entry_task_info);

    if (E_MI_VENC_BUFSTATE_RECOVER == pstTaskInfo->eBufState || TRUE == pstDevRes->bHWTimeout
        || TRUE == pstDevRes->bMITimeout)
    {
        _MI_VENC_PrintIsrInfo(pstDevRes, pstChnRes);

        if (_eCurrChipIdx > E_MI_SYS_CHIP_IDX_I2M && E_MI_VENC_DEV_ID_H26x == pstDevRes->u32DevId)
        {
            if (TRUE == pstDevRes->bMITimeout)
                goto drop;
        }
        else if (E_MI_VENC_DEV_ID_H26x == pstDevRes->u32DevId)
        {
            MHAL_VENC_EncodeCancel(pstChnRes);

            if (pstMHALCMDQ) pstMHALCMDQ->MHAL_CMDQ_CmdqResetEngine(pstMHALCMDQ);
        }
    }

    {
        MI_VENC_TaskInfo_t *pos, *n;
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
    s32Ret = MHAL_VENC_EncDone(pstChnRes, &stEncResult);
    pstChnRes->u32PicNumIntra = stEncResult.stFrameInfo.u32IntraCount;
    pstChnRes->u32PicNumMerge = stEncResult.stFrameInfo.u32MergeCount;
    pstChnRes->u32PicNumSkip = stEncResult.stFrameInfo.u32SkipCount;
    if (E_MI_VENC_BUFSTATE_BUF_OVERRIDE == pstTaskInfo->eBufState)
    {
        MHAL_VENC_FrameCfg_t stFrame;
        MHAL_VENC_INIT_PARAM(MHAL_VENC_FrameCfg_t, stFrame, 1);
        MHAL_VENC_GetParam(pstChnRes, E_MHAL_VENC_FRAME_CFG, &stFrame);
        stFrame.s8QpOffset = pstChnRes->u32BuffOverrideCnt * discard_dqp;
        s32Ret = MHAL_VENC_SetParam(pstChnRes, E_MHAL_VENC_FRAME_CFG, &stFrame);
        if (MI_SUCCESS != s32Ret)
        {
            DBG_ERR(5685, "Unable to set frame cfg at CH%2d err:%X\n", pstChnRes->u32ChnId, s32Ret);
        }
        pstChnRes->u32BuffOverrideCnt = (pstChnRes->u32BuffOverrideCnt + 1 > 6) ? 6 : pstChnRes->u32BuffOverrideCnt + 1;
    }

    if (MI_SUCCESS != s32Ret
        || E_MI_VENC_BUFSTATE_DROP == pstTaskInfo->eBufState
        || E_MI_VENC_BUFSTATE_BUF_OVERRIDE == pstTaskInfo->eBufState
        || E_MI_VENC_BUFSTATE_RECOVER == pstTaskInfo->eBufState
        || E_MHAL_VENC_Result_INPUT_RING_OVERFLOW == stEncResult.eStatus
        || E_MHAL_VENC_Result_Requset_I == stEncResult.eStatus
        || TRUE == pstDevRes->bHWTimeout)
    {
        MI_COMMON_Print("[%s][%d] chn[%u] eBufState[%u] eStatus[%d] s32Ret[%d], drop frame here\n", __FUNCTION__, 5696,
                        u32ChnId, pstTaskInfo->eBufState, stEncResult.eStatus, s32Ret);

        if (E_MI_VENC_DEV_ID_JPEG != pstDevRes->u32DevId)
            pstChnRes->bRequestIdr = TRUE;
        goto drop;
    }
    else if (TRUE == pstChnRes->bRequestIdrInstant)
    {
        pstChnRes->bRequestIdrInstant = FALSE;

        if (E_MI_SYS_BIND_TYPE_FRAME_BASE != pstChnRes->eBindType)
            goto drop;
        goto retry;
    }
    else
    {
        MI_BOOL bReencode = (E_MI_VENC_SUPERFRM_REENCODE == pstChnRes->stSuperFrame.eSuperFrmMode);

        if (_MI_VENC_IsSuperFrame(pstChnRes, &stEncResult) || _MI_VENC_IsFrameLost(pstChnRes, &stEncResult))
        {
            if (use_ring_ref)
            {
                MHAL_VENC_FrameCfg_t stFrame;
                MHAL_VENC_INIT_PARAM(MHAL_VENC_FrameCfg_t, stFrame, 1);

                if (pstChnRes->stFLCtx.u8AbortCnt < discard_max_cnt)
                    pstChnRes->stFLCtx.u8AbortCnt++;

                stFrame.u32IFrmSizeThr = pstChnRes->stSuperFrame.u32SuperIFrmBitsThr * 9 / 10;
                stFrame.u32PFrmSizeThr = pstChnRes->stSuperFrame.u32SuperPFrmBitsThr * 9 / 10;
                s32Ret = MHAL_VENC_SetParam(pstChnRes, E_MHAL_VENC_FRAME_CFG, &stFrame);
                if (MI_SUCCESS != s32Ret) DBG_ERR(5738, "Unable to set frame cfg at CH%2d err:%X\n", pstChnRes->u32ChnId, s32Ret);

                pstChnRes->bRequestIdr = TRUE;
                goto drop;
            }
            else
            {
                _MI_VENC_AbortFrame(pstChnRes, &stEncResult, &bReencode);

                if (bReencode)
                    goto retry;
                goto drop;
            }
        }
        else
        {
            pstChnRes->stFLCtx.u8AbortCnt = 0;
        }
    }

    if (use_anti_tamper && 0 == pstTaskInfo->u32HasEncodeSize)
    {
        MI_U32 cfdOffset;

        if (!pstChnRes->pu8VatData) pstChnRes->pu8VatData = CamOsMemAlloc(44);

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

    pstInBuf = pstInputTask->pastInputPortBufInfo[0];

    _MI_VENC_ProcessTaskDone(u32ChnId, pstInBuf, pstInputTask, &stEncResult);

    pstChnRes->u32OutFrameCnt++;
    if (1 == pstChnRes->u32OutFrameCnt)
        mi_sys_RecodeTimeStamp(5787, "VENC_FirstFrameDone");

    if (pstChnRes->u32OutFrameCnt >= pstChnRes->u32MaxStrmCnt
        && pstChnRes->hRingPoolHandle && pstChnRes->htmpRingPoolHandle && !pstChnRes->bNextFreehtmpRingPoolHandle)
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

    pstChnRes->u32CustMapDeCnt++;
    pstChnRes->u32BuffOverrideCnt = 0;
    _MI_VENC_DumpInputBufIfOutputRaised(pstChnRes, pstInBuf, &stEncResult);
    pstChnRes->u32PrevSize = stEncResult.u32OutputBufUsed;

release:
    CamOsAtomicDecReturn(&pstChnRes->stAtomTaskCnt);
    CamOsAtomicDecReturn(&pstDevRes->stAtomTaskCnt);
    CamOsTimerDelete(&pstTaskInfo->monitor_timer);
    _MI_VENC_PutTaskInfo(pstTaskInfo);
    CamOsTsemUp(&pstChnRes->semLock);

    MI_VENC_FLOW_STAT_END(pstChnRes, E_MI_VENC_FLOW_ID_DEQUEUE);

    MI_VENC_FLOW_STAT_END(pstChnRes, E_MI_VENC_FLOW_ID_START_TO_FIRST_FRAME_OUT);

    MI_VENC_FLOW_STAT_END(pstChnRes, E_MI_VENC_FLOW_ID_PREPARE_TO_DEQUEUE);

    MI_VENC_FLOW_STAT_START(pstChnRes, E_MI_VENC_FLOW_ID_DEQUEUE_TO_PREPARE);


    return eTaskStatus;

drop:
    CamOsTimerModify(&pstTaskInfo->monitor_timer, 60);

    s32Ret = mi_sys_RingPool_CancelUnFinishedTailRecord(pstChnRes->hRingPoolHandle, &pstTaskInfo->stNextFreeSpace, FALSE, FALSE);
    if (MI_SUCCESS != s32Ret)
    {
        DBG_ERR(5837, "chn[%u] mi_sys_RingPool_CannelUnFinishedTailRecord ret=%d\n", u32ChnId, s32Ret);
        MI_VENC_BUG(5838);
    }

    s32DevTaskCnt = CamOsAtomicRead(&pstDevRes->stAtomTaskCnt);
    if (1 == s32DevTaskCnt && (TRUE == pstDevRes->bHWTimeout || TRUE == pstDevRes->bMITimeout))
    {
        MHAL_VENC_ParamInt_t stParamInt;

        MHAL_VENC_INIT_PARAM(MHAL_VENC_ParamInt_t, stParamInt, 1);
        if (TRUE == pstDevRes->bMITimeout)
        {
            MI_U32 u32ChnNum;
            MI_VENC_ChnRes_t *pstTmpChnRes;

            CamOsTsemUp(&pstChnRes->semLock);
            for (u32ChnNum = 0; u32ChnNum < VENC_MAX_CHN_NUM; u32ChnNum++)
            {
                pstTmpChnRes = _stModRes.pastChnRes[u32ChnNum];
                if (pstTmpChnRes && pstTmpChnRes->bCreate && pstTmpChnRes->pstDevRes == pstChnRes->pstDevRes)
                {
                    CamOsTsemDown(&pstTmpChnRes->semLock);
                    if (pstTmpChnRes->bStart)
                    {
                        MHAL_VENC_ParamInt_t stDummy;

                        MHAL_VENC_INIT_PARAM(MHAL_VENC_ParamInt_t, stDummy, 1);
                        s32Ret = MHAL_VENC_SetParam(pstTmpChnRes, E_MHAL_VENC_IDX_STREAM_OFF, &stDummy);
                        if (MI_SUCCESS != s32Ret)
                        {
                            DBG_ERR(5867, "Unable to temp STREAM off at ch%2d err:%X\n", pstTmpChnRes->u32ChnId, s32Ret);
                        }
                    }
                    CamOsTsemUp(&pstTmpChnRes->semLock);
                }
            }
            CamOsTsemDown(&pstChnRes->semLock);
        }

        s32Ret = MHAL_VENC_SetDevConfig(pstDevRes, pstChnRes->eDevType, E_MHAL_VENC_HW_RESET, &stParamInt);
        if (MI_SUCCESS != s32Ret)
        {
            DBG_ERR(5879, "Unable to reset HW, error code:0x%x, try again\n", s32Ret);
            CamOsMsSleep(500);
            goto drop;
        }

        pstDevRes->bHWTimeout = FALSE;
        if (TRUE == pstDevRes->bMITimeout)
        {
            MI_U32 u32ChnNum;
            MI_VENC_ChnRes_t *pstTmpChnRes;
            int i;

            CamOsTsemUp(&pstChnRes->semLock);
            for (u32ChnNum = 0; u32ChnNum < VENC_MAX_CHN_NUM; u32ChnNum++)
            {
                pstTmpChnRes = _stModRes.pastChnRes[u32ChnNum];
                if (pstTmpChnRes && pstTmpChnRes->bCreate && pstTmpChnRes->pstDevRes == pstChnRes->pstDevRes)
                {
                    CamOsTsemDown(&pstTmpChnRes->semLock);
                    if (pstTmpChnRes->bStart)
                    {
                        s32Ret = MHAL_VENC_SetParam(pstTmpChnRes, E_MHAL_VENC_IDX_STREAM_ON, &pstTmpChnRes->stVencInternalBuf);
                        if (MI_SUCCESS != s32Ret)
                        {
                            DBG_ERR(5905, "Unable to temp STREAM on at ch%2d err:%X\n", pstTmpChnRes->u32ChnId, s32Ret);
                        }
                        for (i = 0; i < MAX_ROI_AREA; i++)
                        {
                            s32Ret = _MI_VENC_SetRoiCfg(pstTmpChnRes, i);
                            if (MI_SUCCESS != s32Ret)
                            {
                                DBG_ERR(5912, "CH%2d Failed to Set Roi, err 0x%X.\n", pstTmpChnRes->u32ChnId, s32Ret);
                            }
                        }
                    }
                    CamOsTsemUp(&pstTmpChnRes->semLock);
                }
            }
            if (pstDevRes)
                CamOsTsemDown(&pstDevRes->semLock);
            pstDevRes->bMITimeout = FALSE;
            if (pstDevRes)
                CamOsTsemUp(&pstDevRes->semLock);
            CamOsConditionWakeUpAll(&pstDevRes->MITimeoutWaitqueue);
            CamOsTsemDown(&pstChnRes->semLock);
        }
        DBG_WRN(5926, "chn[%u] reset\n", u32ChnId);
        pstDevRes->bHasReset = TRUE;
    }

    pstChnRes->u32OutDropCnt++;
    eTaskStatus = E_MI_SYS_TASK_DROP;
    goto release;

retry:
    s32Ret = mi_sys_RingPool_CancelUnFinishedTailRecord(pstChnRes->hRingPoolHandle, &pstTaskInfo->stNextFreeSpace, FALSE, FALSE);
    if (MI_SUCCESS != s32Ret)
    {
        DBG_ERR(5939, "chn[%u] mi_sys_RingPool_CannelUnFinishedTailRecord ret=%d\n", u32ChnId, s32Ret);
        MI_VENC_BUG(5940);
    }

    pstChnRes->u32ReEncCnt++;
    eTaskStatus = E_MI_SYS_TASK_RETRY_LATER;
    goto release;
}

static mi_sys_TaskStatus_e _MI_VENC_CheckOutputTaskStatus(MHAL_CMDQ_CmdqInterface_t *pstMHALCMDQ, mi_sys_ChnOutputTaskInfo_t *pstOutputTask, MI_U32 u32MillsecAfterTaskEnqueued, void *pUsrData)
{
    DBG_ENTER(5951, "");
    DBG_EXIT(5952, "");

    return E_MI_SYS_TASK_DONE;
}

static mi_sys_TaskStatus_e _MI_VENC_DequeueOutputTask(MHAL_CMDQ_CmdqInterface_t *pstMHALCMDQ, mi_sys_ChnOutputTaskInfo_t *pstOutputTask, void *pUsrData)
{
    DBG_ENTER(5959, "");
    DBG_EXIT(5960, "");

    return E_MI_SYS_TASK_DONE;
}

MI_BOOL _MI_VENC_NeedIndividualWorkThread(MI_SYS_DRV_HANDLE hDrvHandle, MI_U32 *pu32DummySyncRegAddr, void *pUsrData)
{
    MI_VENC_DevRes_t *pstDevRes = (MI_VENC_DevRes_t *)pUsrData;

    *pu32DummySyncRegAddr = 0;
    if (pstDevRes->u32DevId == E_MI_VENC_DEV_ID_JPEG && pstDevRes->u32ChnIdInJpegImi < VENC_MAX_CHN_NUM)
    {
        MI_VENC_ChnRes_t *pstChnRes = _stModRes.pastChnRes[pstDevRes->u32ChnIdInJpegImi];

        if (!pstChnRes || !pstChnRes->bCreate)
        {
            return FALSE;
        }
        DBG_KMSG(5977, "chn[%u] bCreate[%u] bStart[%u] bBind[%u] eBindType[%u]\n", pstChnRes->u32ChnId,
                 pstChnRes->bCreate, pstChnRes->bStart, pstChnRes->bBind, pstChnRes->eBindType);
        if (!pstChnRes->bCreate)
        {
            return FALSE;
        }
        if (pstChnRes->bBind)
        {
            return pstChnRes->eBindType != E_MI_SYS_BIND_TYPE_REALTIME;
        }
    }

    return TRUE;
}

static MI_S32 _MI_VENC_OnGetInputPortBindCapability(MI_SYS_DRV_HANDLE hDrvHandle, mi_sys_BindChnPort_t *pstChnCurInputPort, mi_sys_BindChnPort_t *pstChnPeerOutputPort, mi_sys_PortBindCaps_t *pstPortBindCaps, void *pUsrData)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_VENC_ChnRes_t *pstChnRes;

    MI_VENC_BUG_ON(6155, pstPortBindCaps == NULL);
    pstPortBindCaps->u32ExtSupportedBindMode = E_MI_SYS_BIND_TYPE_FRAME_BASE;

    if (pstChnCurInputPort->u32ChnId >= VENC_MAX_CHN_NUM)
    {
        return E_MI_ERR_FAILED;
    }

    pstChnRes = _MI_VENC_GetChnResHandle(pstChnCurInputPort->u32ChnId);
    if (!pstChnRes || !pstChnRes->bCreate)
    {
        DBG_WRN(6163, "CH%2d is not created.\n", pstChnCurInputPort->u32ChnId);
        return MI_ERR_VENC_UNEXIST;
    }

    CamOsTsemDown(&pstChnRes->semLock);
    if (pstChnRes->pstDevRes->astExtraCaps[pstChnRes->eDevType].bExternalRingSupport
        && pstChnPeerOutputPort->eModId == E_MI_MODULE_ID_VPE)
    {
        pstPortBindCaps->u32ExtSupportedBindMode |= E_MI_SYS_BIND_TYPE_HW_RING;
    }
    if (pstChnRes->pstDevRes->astExtraCaps[pstChnRes->eDevType].bImiSupport
        && pstChnPeerOutputPort->eModId == E_MI_MODULE_ID_VPE)
    {
        pstPortBindCaps->u32ExtSupportedBindMode |= E_MI_SYS_BIND_TYPE_REALTIME;
    }

    DBG_INFO(6183, "@@%d %d %d %d %d %08x.\n", pstChnRes->pstDevRes->astExtraCaps[pstChnRes->eDevType].bExternalRingSupport,
             pstChnRes->pstDevRes->astExtraCaps[pstChnRes->eDevType].bImiSupport, pstChnRes->stChnAttr.stVeAttr.eType,
             pstChnPeerOutputPort->eModId, pstChnPeerOutputPort->u32PortId, pstPortBindCaps->u32ExtSupportedBindMode);
    CamOsTsemUp(&pstChnRes->semLock);

    return s32Ret;
}

MI_S32 _MI_VENC_OnGetOutputPortBindCapability(MI_SYS_DRV_HANDLE hDrvHandle, mi_sys_BindChnPort_t *pstChnCurOutputPort, mi_sys_BindChnPort_t *pstChnPeerInputPort, mi_sys_PortBindCaps_t *pstPortBindCaps, void *pUsrData)
{
    MI_S32 s32Ret = MI_SUCCESS;

    MI_VENC_BUG_ON(6195, pstPortBindCaps == NULL);
    pstPortBindCaps->u32ExtSupportedBindMode = E_MI_SYS_BIND_TYPE_FRAME_BASE;
    return s32Ret;
}

MI_S32 _MI_VENC_OnBindInputPort(MI_SYS_DRV_HANDLE hDrvHandle, mi_sys_BindChnPort_t *pstChnCurInputPort, mi_sys_BindChnPort_t *pstChnPeerOutputPort, mi_sys_BindSetting_t *pstBindSetting, void *pUsrData)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_VENC_ChnRes_t *pstChnRes;


    if (pstChnCurInputPort->u32ChnId >= VENC_MAX_CHN_NUM)
    {
        return E_MI_ERR_FAILED;
    }

    pstChnRes = _MI_VENC_GetChnResHandle(pstChnCurInputPort->u32ChnId);
    if (!pstChnRes || !pstChnRes->bCreate)
    {
        DBG_WRN(6211, "CH%2d is not created.\n", pstChnCurInputPort->u32ChnId);
        return MI_ERR_VENC_UNEXIST;
    }

    CamOsTsemDown(&pstChnRes->semLock);
    DBG_INFO(6217, "InputPort(%d %d %d %d), OutputPort(%d %d %d %d)\n", pstChnCurInputPort->eModId,
             pstChnCurInputPort->u32DevId, pstChnCurInputPort->u32ChnId, pstChnCurInputPort->u32PortId,
             pstChnPeerOutputPort->eModId, pstChnPeerOutputPort->u32DevId, pstChnPeerOutputPort->u32ChnId,
             pstChnPeerOutputPort->u32PortId);

    if (pstChnPeerOutputPort->eModId == E_MI_MODULE_ID_VPE)
    {
        pstChnRes->u16InputSource = pstChnPeerOutputPort->u32PortId;
    }

    pstChnRes->eBindType = pstBindSetting->u32BindMode;

    if (pstChnRes->eBindType == E_MI_SYS_BIND_TYPE_REALTIME)
    {
        pstChnRes->pstDevRes->u32ChnIdInJpegImi = pstChnRes->u32ChnId;
    }

    if (_eCurrChipIdx >= E_MI_SYS_CHIP_IDX_I6E && pstChnRes->eBindType == E_MI_SYS_BIND_TYPE_HW_RING)
    {
        pstChnRes->u32RingLineCnt = pstBindSetting->u32RingLineCnt;
        if (pstChnRes->u32RingLineCnt == 0)
        {
            DBG_ERR(6242, "ring height is zero\n");
            goto exit;
        }

        if (pstChnRes->bStart == TRUE)
        {
            MI_U32 u32PicHDivideRingH;

            if (!_MI_VENC_IsInputRingBufMode(pstChnRes->stInputSourceConfig.eInputSrcBufferMode))
            {
                DBG_ERR(6253, "Please call MI_VENC_SetInputSourceConfig to set input source\n");
                goto exit;
            }

            u32PicHDivideRingH = *pstChnRes->stCtx.pu32H / pstBindSetting->u32RingLineCnt;
            DBG_INFO(6258, "InputSrcBufferMode:%u picH:%u RingH:%u PicHDivideRingH:%u\n",
                     pstChnRes->stInputSourceConfig.eInputSrcBufferMode, *pstChnRes->stCtx.pu32H,
                     pstBindSetting->u32RingLineCnt, u32PicHDivideRingH);

            if (!_MI_VENC_CoherenceCheckRingMode(u32PicHDivideRingH, pstChnRes->stInputSourceConfig.eInputSrcBufferMode))
            {
                goto exit;
            }
        }
        else
        {
            MI_U32 u32PicHDivideRingH;

            u32PicHDivideRingH = *pstChnRes->stCtx.pu32H / pstBindSetting->u32RingLineCnt;
            if (MI_VENC_DBG_ON(MI_DBG_INFO))
            {
                CamOsTimespec_t stTime;

                CamOsGetMonotonicTime(&stTime);
                CamOsPrintf(KERN_DEBUG "\033[1;32m[MI VENC INFO]:%s[%d] ms[%lld] chn%u InputSrcBufferMode:%u picH:%u RingH:%u PicHDivideRingH:%u\n\033[0m",
                            __FUNCTION__, 6269, ((MI_S64)stTime.nSec * 1000000000 + stTime.nNanoSec) / 1000000,
                            pstChnRes->u32ChnId, pstChnRes->stInputSourceConfig.eInputSrcBufferMode,
                            *pstChnRes->stCtx.pu32H, pstBindSetting->u32RingLineCnt, u32PicHDivideRingH);
            }
            if (E_MI_VENC_MODTYPE_JPEGE == pstChnRes->stChnAttr.stVeAttr.eType && 2 == u32PicHDivideRingH)
            {
                DBG_ERR(6275, "chn%u is jpeg coding, can not bind half ring mode.\n", pstChnRes->u32ChnId);
                goto exit;
            }
        }
    }

    if (_eCurrChipIdx >= E_MI_SYS_CHIP_IDX_I6E && pstChnRes->eBindType != E_MI_SYS_BIND_TYPE_HW_RING)
    {
        if (pstChnRes->bStart == TRUE
            && _MI_VENC_IsInputRingBufMode(pstChnRes->stInputSourceConfig.eInputSrcBufferMode))
        {
            DBG_ERR(6288, "Please set bind type: E_MI_SYS_BIND_TYPE_HW_RING when call MI_VENC_SetInputSourceConfig as RING[%d]\n",
                    pstChnRes->stInputSourceConfig.eInputSrcBufferMode);
            goto exit;
        }
    }

    if ((pstChnRes->eBindType == E_MI_SYS_BIND_TYPE_REALTIME || pstChnRes->eBindType == E_MI_SYS_BIND_TYPE_HW_RING)
        && pstChnPeerOutputPort->eModId == E_MI_MODULE_ID_VPE)
    {
        _MI_VENC_SetInputPortSideBindMsg(pstChnRes);
    }

    _MI_VENC_SetInputPortBufExtConf(pstChnRes);

    pstChnRes->s32NeedDropCnt = 0;

    pstChnRes->bBind = TRUE;
    DBG_INFO(6305, "chnId[%u] bBind[%u] eBindType[%u]\n", pstChnRes->u32ChnId, pstChnRes->bBind, pstChnRes->eBindType);
    CamOsTsemUp(&pstChnRes->semLock);
    return s32Ret;

exit:
    CamOsTsemUp(&pstChnRes->semLock);
    return E_MI_ERR_FAILED;
}

MI_S32 _MI_VENC_OnUnBindInputPort(MI_SYS_DRV_HANDLE hDrvHandle, mi_sys_BindChnPort_t *pstChnCurInputPort, mi_sys_BindChnPort_t *pstChnPeerOutputPort, void *pUsrData)
{
    MI_VENC_ChnRes_t *pstChnRes;

    if (pstChnCurInputPort->u32ChnId >= VENC_MAX_CHN_NUM)
    {
        return E_MI_ERR_FAILED;
    }

    pstChnRes = _MI_VENC_GetChnResHandle(pstChnCurInputPort->u32ChnId);
    if (!pstChnRes || !pstChnRes->bCreate)
    {
        return E_MI_ERR_FAILED;
    }

    CamOsTsemDown(&pstChnRes->semLock);
    DBG_INFO(6327, "InputPort(%d %d %d %d), OutputPort(%d %d %d %d)\n", pstChnCurInputPort->eModId,
             pstChnCurInputPort->u32DevId, pstChnCurInputPort->u32ChnId, pstChnCurInputPort->u32PortId,
             pstChnPeerOutputPort->eModId, pstChnPeerOutputPort->u32DevId, pstChnPeerOutputPort->u32ChnId,
             pstChnPeerOutputPort->u32PortId);
    pstChnRes->bBind = FALSE;
    if (pstChnRes->eBindType == E_MI_SYS_BIND_TYPE_REALTIME)
    {
        pstChnRes->pstDevRes->u32ChnIdInJpegImi = (MI_U32)-1;
    }
    CamOsTsemUp(&pstChnRes->semLock);

    return MI_SUCCESS;
}

MI_S32 _MI_VENC_OnBindOutputPort(MI_SYS_DRV_HANDLE hDrvHandle, mi_sys_BindChnPort_t *pstChnCurOutputPort, mi_sys_BindChnPort_t *pstChnPeerInputPort, mi_sys_BindSetting_t *pstBindSetting, void *pUsrData)
{
    MI_S32 s32Ret = MI_SUCCESS;

    return s32Ret;
}

MI_S32 _MI_VENC_OnUnBindOutputPort(MI_SYS_DRV_HANDLE hDrvHandle, mi_sys_BindChnPort_t *pstChnCurOutputPort, mi_sys_BindChnPort_t *pstChnPeerInputPort, void *pUsrData)
{
    MI_S32 s32Ret = MI_SUCCESS;

    return s32Ret;
}

MI_U32 _MI_VENC_OnInputPortFrcChanged(MI_SYS_DRV_HANDLE hDrvHandle, mi_sys_BindChnPort_t *pstChnCurInputPort, mi_sys_FrameRate_t *pstFRC)
{
    MI_VENC_ChnRes_t *pstChnRes;
    MI_U32 u32RoundFrcFps;
    MI_U32 u32OrigFps;

    if (pstChnCurInputPort->u32ChnId >= VENC_MAX_CHN_NUM)
    {
        return E_MI_ERR_FAILED;
    }

    pstChnRes = _MI_VENC_GetChnResHandle(pstChnCurInputPort->u32ChnId);
    if (!pstChnRes || !pstChnRes->bCreate)
    {
        return E_MI_ERR_FAILED;
    }

    CamOsTsemDown(&pstChnRes->semLock);
    DBG_INFO(6364, "InputPort(%d %d %d %d) frc:(num:%d den:%d div:%d)\n", pstChnCurInputPort->eModId,
             pstChnCurInputPort->u32DevId, pstChnCurInputPort->u32ChnId, pstChnCurInputPort->u32PortId, pstFRC->u32Num,
             pstFRC->u32Den, pstFRC->u32Num / pstFRC->u32Den);

    if (pstFRC->u32Den == 0 || pstFRC->u32Num < pstFRC->u32Den)
    {
        pstChnRes->stFrcStat.u32ContinuousCnt = 0;
        goto exit;
    }

    u32RoundFrcFps = (pstFRC->u32Num + pstFRC->u32Den / 2) / pstFRC->u32Den;
    u32OrigFps = pstChnRes->stCtx.u32SrcFrmRateNum / pstChnRes->stCtx.u32SrcFrmRateDen;
    if (pstFRC->u32Num / pstFRC->u32Den == pstChnRes->stFrcStat.stFrmRate.u32Num / pstChnRes->stFrcStat.stFrmRate.u32Den
        && abs(u32RoundFrcFps - u32OrigFps) > 1)
    {
        pstChnRes->stFrcStat.u32ContinuousCnt++;
    }
    else
    {
        pstChnRes->stFrcStat.u32ContinuousCnt = 0;
    }
    pstChnRes->stFrcStat.stFrmRate.u32Num = pstFRC->u32Num;
    pstChnRes->stFrcStat.stFrmRate.u32Den = pstFRC->u32Den;

    if (u32OrigFps >= u32RoundFrcFps * 2 || u32RoundFrcFps >= u32OrigFps * 2
        || (u32RoundFrcFps != u32OrigFps && pstChnRes->stFrcStat.u32ContinuousCnt > 4))
    {
        MHAL_VENC_ParamInt_t stRealTimeFramrate;

        DBG_INFO(6388, "Chn%u auto change fps from (%d/%d) to (%d/%d)\n", pstChnRes->u32ChnId,
                 pstChnRes->stCtx.u32SrcFrmRateNum, pstChnRes->stCtx.u32SrcFrmRateDen, pstFRC->u32Num, pstFRC->u32Den);
        stRealTimeFramrate.stVerCtl.u32Size = sizeof(MHAL_VENC_ParamInt_t);
        stRealTimeFramrate.stVerCtl.u32Version = 1;
        stRealTimeFramrate.u32Val = u32RoundFrcFps;
        MHAL_VENC_SetParam(pstChnRes, E_MHAL_VENC_REALTIME_FPS, &stRealTimeFramrate);
    }

exit:
    CamOsTsemUp(&pstChnRes->semLock);
    return MI_SUCCESS;
}

static MI_S32 _MI_VENC_OnDumpDevAttr(MI_SYS_DEBUG_HANDLE_t handle, MI_U32 u32DevId, void *pUsrData)
{
    MI_VENC_DevRes_t *pstDevRes;
    MI_U32 u32MinDevId;
    MI_U32 u32MaxDevId;
    MI_U32 i;
    MI_BOOL bUsed[E_MI_VENC_DEV_ID_MAX];
    MI_U32 u32ChnNum;
    MI_VENC_ChnRes_t *pstChnRes;

    for (i = 0; i < E_MI_VENC_DEV_ID_MAX; i++)
    {
        bUsed[i] = FALSE;
    }

    if (_stDbgFsGlobal.s32ShowAllDev)
    {
        for (u32ChnNum = 0; u32ChnNum < VENC_MAX_CHN_NUM; u32ChnNum++)
        {
            pstChnRes = _MI_VENC_GetChnResHandle(u32ChnNum);
            if (pstChnRes && pstChnRes->bCreate && pstChnRes->pstDevRes)
            {
                bUsed[pstChnRes->pstDevRes->u32DevId] = TRUE;
            }
        }
        handle.OnPrintOut(handle, "\n------------------------------ All VENC Dev info ------------------------------");
    }

    u32MinDevId = _stDbgFsGlobal.s32ShowAllDev ? E_MI_VENC_DEV_ID_H26x : u32DevId;
    u32MaxDevId = _stDbgFsGlobal.s32ShowAllDev ? E_MI_VENC_DEV_ID_JPEG : u32DevId;
    handle.OnPrintOut(handle, "\n------------------------------- VENC%2d Dev info -------------------------------\n", u32DevId);

    handle.OnPrintOut(handle, "%7s%8s%12s%15s%15s%16s%15s%15s%12s\n", "DevId", "IrqNum", "IsrTotalCnt",
                      "IsrFrmDoneCnt", "IsrBufFullCnt", "IsrSliceDoneCnt", "IsrRingFullCnt",
                      "IsrTimeoutCnt", "IsrOtherCnt");
    for (i = u32MinDevId; i <= u32MaxDevId; i++)
    {
        if (!bUsed[i])
        {
            continue;
        }
        pstDevRes = _stModRes.astDevRes + i;
        handle.OnPrintOut(handle, "%7d", pstDevRes->u32DevId);
        if (i == E_MI_VENC_DEV_ID_H26x)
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
        handle.OnPrintOut(handle, "%15d", pstDevRes->u32HwTimeoutIsrCnt);
        handle.OnPrintOut(handle, "%12d\n", pstDevRes->u32OtherIsrCnt);
    }

    handle.OnPrintOut(handle, "%7s%12s%18s%8s%8s%8s%8s%8s%12s%4s\n", "DevId", "MaxTaskCnt", "WorkingTaskCnt", "UtilHw",
                      "UtilMi", "PeakHw", "PeakMi", "FPS", "MbRate", " %");
    for (i = u32MinDevId; i <= u32MaxDevId; i++)
    {
        if (!bUsed[i])
        {
            continue;
        }
        pstDevRes = _stModRes.astDevRes + i;
        handle.OnPrintOut(handle, "%7d%12d%18d%8d%8d%8d%8d%5d.%02d%12d%4d\n", pstDevRes->u32DevId,
                          pstDevRes->u8MaxTaskCnt, CamOsAtomicRead(&pstDevRes->stAtomTaskCnt),
                          pstDevRes->_stStat.au16Util[0], pstDevRes->_stStat.au16Util[1],
                          pstDevRes->_stStat.au16PeakUtil[0], pstDevRes->_stStat.au16PeakUtil[1],
                          pstDevRes->_stStat.u16Fps, pstDevRes->_stStat.u16FpsFrac, pstDevRes->u32MbRate,
                          pstDevRes->u32MbRate * 100 / astMHalDevConfig[i].u32MbRate);
    }

    handle.OnPrintOut(handle, "%7s%12s%12s%12s%12s%12s%11s%5s%5s%10s%10s\n", "DevId", "SupportRing", "SupportImi",
                      "NeedPadding", "CmdqHandle", "CmdqBufSize", "ResetTime", "MaxW", "MaxH", "AlignMaxW",
                      "AlignMaxH");
    for (i = u32MinDevId; i <= u32MaxDevId; i++)
    {
        MI_VENC_Dev_e eDevType;

        if (!bUsed[i])
        {
            continue;
        }
        pstDevRes = _stModRes.astDevRes + i;
        eDevType = (i == E_MI_VENC_DEV_ID_H26x) ? E_MI_VENC_DEV_H264 : E_MI_VENC_DEV_JPEG;
        handle.OnPrintOut(handle, "%7d%12d%12d%12d%12p%12x%11d%5d%5d%10d%10d\n", pstDevRes->u32DevId,
                          pstDevRes->astExtraCaps[eDevType].bExternalRingSupport,
                          pstDevRes->astExtraCaps[eDevType].bImiSupport,
                          pstDevRes->astExtraCaps[eDevType].bNeedPadding, pstDevRes->pstCmdq,
                          pstDevRes->stParamIntCmdqBufSize.u32Val, pstDevRes->u32LastResetTime, max_width, max_height,
                          _MI_VENC_GetMaxAlignWidth(max_width, eDevType),
                          _MI_VENC_GetMaxAlignHeight(max_height, eDevType));
    }

    return MI_SUCCESS;
}

static MI_S32 _MI_VENC_OnDumpChannelAttr(MI_SYS_DEBUG_HANDLE_t handle, MI_U32 u32DevId, void *pUsrData)
{
    MI_VENC_DevRes_t *pstDevRes;
    MI_VENC_ChnRes_t *pstChnRes;
    MI_U32 u32ChnNum;

    pstDevRes = _stModRes.astDevRes + u32DevId;

    handle.OnPrintOut(handle, "\n------------------------------- VENC%2d CHN info -------------------------------\n", u32DevId);

    handle.OnPrintOut(handle, "%5s%7s%8s%10s%12s%9s%9s%11s\n", "ChnId", "DevId", "bStart", "RefMemPA", "RefMemSize",
                      "AlMemPA", "AlMemVA", "AlMemSize");
    for (u32ChnNum = 0; u32ChnNum < VENC_MAX_CHN_NUM; u32ChnNum++)
    {
        pstChnRes = _MI_VENC_GetChnResHandle(u32ChnNum);
        if (!pstChnRes || !pstChnRes->bCreate || !pstChnRes->pstDevRes)
        {
            continue;
        }
        if (!_stDbgFsGlobal.s32ShowAllDev && pstChnRes->pstDevRes != pstDevRes)
        {
            continue;
        }
        handle.OnPrintOut(handle, "%5d%7d%8d%10llX%12d%9llX%9p%11d\n", u32ChnNum, pstChnRes->pstDevRes->u32DevId,
                          pstChnRes->bStart, pstChnRes->stRefMemInfo.phyAddr, pstChnRes->stRefMemInfo.u32BufSize,
                          pstChnRes->stAlMemInfo.phyAddr, pstChnRes->stAlMemInfo.pVirAddr,
                          pstChnRes->stAlMemInfo.u32BufSize);
    }

    handle.OnPrintOut(handle, "%5s%7s%8s%6s%9s%13s%10s%10s%8s%8s%8s%8s\n", "ChnId", "State", "EnPred", "base",
                      "enhance", "MaxStreamCnt", "FrameIdx", "Gardient", "Fps_1s", "kbps", "Fps10s", "kbps");
    for (u32ChnNum = 0; u32ChnNum < VENC_MAX_CHN_NUM; u32ChnNum++)
    {
        pstChnRes = _MI_VENC_GetChnResHandle(u32ChnNum);
        if (!pstChnRes || !pstChnRes->bCreate || !pstChnRes->pstDevRes)
        {
            continue;
        }
        if (!_stDbgFsGlobal.s32ShowAllDev && pstChnRes->pstDevRes != pstDevRes)
        {
            continue;
        }
        handle.OnPrintOut(handle, "%5d%7d%8d%6d%9d%13d%10d%10d%5d.%02d%8d%5d.%02d%8d\n", u32ChnNum, 0,
                          pstChnRes->stRefParam.bEnablePred, pstChnRes->stRefParam.u32Base,
                          pstChnRes->stRefParam.u32Enhance, pstChnRes->u32MaxStrmCnt, pstChnRes->u16FrameIdx,
                          pstChnRes->u32Gardient, pstChnRes->stStat1s.u16Fps, pstChnRes->stStat1s.u16FpsFrac,
                          pstChnRes->stStat1s.u32Kbps, pstChnRes->stStat10s.u16Fps, pstChnRes->stStat10s.u16FpsFrac,
                          pstChnRes->stStat10s.u32Kbps);
    }

    handle.OnPrintOut(handle, "%5s%18s%15s%9s%15s%15s%15s%15s\n", "ChnId", "RingBufStartLine", "RingBufHeight",
                      "QueryCnt", "GetStreamCnt", "RlsStreamCnt", "PollReadyCnt", "PollFailCnt");
    for (u32ChnNum = 0; u32ChnNum < VENC_MAX_CHN_NUM; u32ChnNum++)
    {
        pstChnRes = _MI_VENC_GetChnResHandle(u32ChnNum);
        if (!pstChnRes || !pstChnRes->bCreate || !pstChnRes->pstDevRes)
        {
            continue;
        }
        if (!_stDbgFsGlobal.s32ShowAllDev && pstChnRes->pstDevRes != pstDevRes)
        {
            continue;
        }
        handle.OnPrintOut(handle, "%5d%18d%15d%9d%15d%15d%15d%15d\n", u32ChnNum, pstChnRes->u16RingBufStartline,
                          pstChnRes->u16RingBufHeight, pstChnRes->u32QueryCnt, pstChnRes->u32GetStreamCnt,
                          pstChnRes->u32RlsStreamCnt, pstChnRes->u32PollReadyCnt, pstChnRes->u32PollFailCnt);
    }

    handle.OnPrintOut(handle, "%5s%10s%10s%13s%15s%10s%10s\n", "ChnId", "BufWidth", "BufHeight", "ContentWidth",
                      "ContentHeight", "AlignMaxW", "AlignMaxH");
    for (u32ChnNum = 0; u32ChnNum < VENC_MAX_CHN_NUM; u32ChnNum++)
    {
        pstChnRes = _MI_VENC_GetChnResHandle(u32ChnNum);
        if (!pstChnRes || !pstChnRes->bCreate || !pstChnRes->pstDevRes)
        {
            continue;
        }
        if (!_stDbgFsGlobal.s32ShowAllDev && pstChnRes->pstDevRes != pstDevRes)
        {
            continue;
        }
        handle.OnPrintOut(handle, "%5d%10d%10d%13d%15d%10d%10d\n", u32ChnNum, pstChnRes->stFrameData.u16BufWidth,
                          pstChnRes->stFrameData.u16BufHeight, pstChnRes->stFrameData.u16ContentWidth,
                          pstChnRes->stFrameData.u16ContentHeight, pstChnRes->stFrameData.u16AlignMaxWidth,
                          pstChnRes->stFrameData.u16AlignMaxHeight);
    }

    handle.OnPrintOut(handle, "%5s%17s%18s%18s%18s\n", "ChnId", "SuperFrmCfgMode", "SuperIFrmBitsThr",
                      "SuperPFrmBitsThr", "SuperBFrmBitsThr");
    for (u32ChnNum = 0; u32ChnNum < VENC_MAX_CHN_NUM; u32ChnNum++)
    {
        pstChnRes = _MI_VENC_GetChnResHandle(u32ChnNum);
        if (!pstChnRes || !pstChnRes->bCreate || !pstChnRes->pstDevRes)
        {
            continue;
        }
        if (!_stDbgFsGlobal.s32ShowAllDev && pstChnRes->pstDevRes != pstDevRes)
        {
            continue;
        }
        handle.OnPrintOut(handle, "%5d%17d%18d%18d%18d\n", u32ChnNum, pstChnRes->stSuperFrame.eSuperFrmMode,
                          pstChnRes->stSuperFrame.u32SuperIFrmBitsThr, pstChnRes->stSuperFrame.u32SuperPFrmBitsThr,
                          pstChnRes->stSuperFrame.u32SuperBFrmBitsThr);
    }

    for (u32ChnNum = 0; u32ChnNum < VENC_MAX_CHN_NUM; u32ChnNum++)
    {
        pstChnRes = _MI_VENC_GetChnResHandle(u32ChnNum);
        if (!pstChnRes || !pstChnRes->bCreate || !pstChnRes->pstDevRes)
        {
            continue;
        }
        if (!_stDbgFsGlobal.s32ShowAllDev && pstChnRes->pstDevRes != pstDevRes)
        {
            continue;
        }
        handle.OnPrintOut(handle, "----------------------------chn%u pipeline delay in us----------------------------\n", u32ChnNum);
        handle.OnPrintOut(handle, "%20s%15s%15s%15s%15s\n", "Flow", "Min", "Max", "Avg", "Diff");
        handle.OnPrintOut(handle, "%20s%15lld%15lld%15lld%15lld\n", "GetStream",
                          pstChnRes->stDbgFsChnInfo.astContentPipeDelayInUS[0].u64MinTimeInUS,
                          pstChnRes->stDbgFsChnInfo.astContentPipeDelayInUS[0].u64MaxTimeInUS,
                          pstChnRes->stDbgFsChnInfo.astContentPipeDelayInUS[0].u64AvgTimeInUS,
                          pstChnRes->stDbgFsChnInfo.astContentPipeDelayInUS[0].u64DiffTimeInUS);
    }

    for (u32ChnNum = 0; u32ChnNum < VENC_MAX_CHN_NUM; u32ChnNum++)
    {
        pstChnRes = _MI_VENC_GetChnResHandle(u32ChnNum);
        if (!pstChnRes || !pstChnRes->bCreate || !pstChnRes->pstDevRes)
        {
            continue;
        }
        if (!_stDbgFsGlobal.s32ShowAllDev && pstChnRes->pstDevRes != pstDevRes)
        {
            continue;
        }
        if (pstChnRes->stDbgFsChnInfo.bEnableFlowStat)
        {
            MI_VENC_FlowId_e eFlowId;

            handle.OnPrintOut(handle, "------------------chn%d flow stat time interval in us---------------------\n", pstChnRes->u32ChnId);
            handle.OnPrintOut(handle, "%50s%13s%13s%13s%13s%13s\n", "Flow", "Min", "Max", "Avg", "Cur", "StatCnt");
            for (eFlowId = E_MI_VENC_FLOW_ID_START; eFlowId < E_MI_VENC_FLOW_ID_MAX; eFlowId++)
            {
                MI_VENC_StatTimeInfo_t *pstStat = &pstChnRes->stDbgFsChnInfo.astFlowStatTimeIntvl[eFlowId];

                handle.OnPrintOut(handle, "%50s%13lld%13lld%13lld%13lld%13lld\n", _MI_VENC_GetFlowNameById(eFlowId),
                                  pstStat->u64MinTimeInUS, pstStat->u64MaxTimeInUS, pstStat->u64AvgTimeInUS,
                                  pstStat->u64DiffTimeInUS, pstStat->u64StatCnt);
            }
        }
    }

    return MI_SUCCESS;
}

static MI_S32 _MI_VENC_OnDumpInputPortAttr(MI_SYS_DEBUG_HANDLE_t handle, MI_U32 u32DevId, void *pUsrData)
{
    MI_BOOL bPrintHeader = TRUE;
    MI_VENC_ChnRes_t *pstChnRes;
    MI_VENC_DevRes_t *pstDevRes;
    MI_U32 u32ChnNum;

    pstDevRes = _stModRes.astDevRes + u32DevId;

    handle.OnPrintOut(handle, "----------------------------- InputPort of dev:%2d -----------------------------\n", u32DevId);

    for (u32ChnNum = 0; u32ChnNum < VENC_MAX_CHN_NUM; u32ChnNum++)
    {
        pstChnRes = _MI_VENC_GetChnResHandle(u32ChnNum);
        if (!pstChnRes || !pstChnRes->bCreate || !pstChnRes->pstDevRes)
        {
            continue;
        }
        if (!_stDbgFsGlobal.s32ShowAllDev && pstChnRes->pstDevRes != pstDevRes)
        {
            continue;
        }

        if (pstChnRes->stChnAttr.stVeAttr.eType >= E_MI_VENC_MODTYPE_MAX)
        {
            return MI_ERR_VENC_ILLEGAL_PARAM;
        }

        if (bPrintHeader)
        {
            handle.OnPrintOut(handle, "%5s%7s%8s%12s%6s%6s%10s%9s%10s\n", "ChnId", "Width", "Height", "SrcFrmRate",
                              "MaxW", "MaxH", "FrameCnt", "DropCnt", "BlockCnt");
        }
        handle.OnPrintOut(handle, "%5d%7d%8d%6d/%-5d%6d%6d%10d%9d%10d\n", u32ChnNum, *pstChnRes->stCtx.pu32W,
                          *pstChnRes->stCtx.pu32H, pstChnRes->stCtx.u32SrcFrmRateNum, pstChnRes->stCtx.u32SrcFrmRateDen,
                          *pstChnRes->stCtx.pu32MaxW, *pstChnRes->stCtx.pu32MaxH, pstChnRes->u32InFrameCnt,
                          pstChnRes->u32InDropCnt, pstChnRes->u32InBlockCnt);
        bPrintHeader = FALSE;
    }

    return MI_SUCCESS;
}

static MI_S32 _MI_VENC_OnDumpOutPortAttr(MI_SYS_DEBUG_HANDLE_t handle, MI_U32 u32DevId, void *pUsrData)
{
    MI_BOOL bPrintHeader = TRUE;
    MI_VENC_ChnRes_t *pstChnRes;
    MI_VENC_DevRes_t *pstDevRes;
    MI_U32 u32ChnNum;
    MI_U32 u32Grp, u32GrpIdx;
    char *szType;

    pstDevRes = _stModRes.astDevRes + u32DevId;
    handle.OnPrintOut(handle, "---------------------------- OutputPort of dev:%2d -----------------------------\n", u32DevId);

    for (u32ChnNum = 0; u32ChnNum < VENC_MAX_CHN_NUM; u32ChnNum++)
    {
        MI_VENC_Attr_t *pstVeAttr;
        MI_U32 u32BufSize;
        MI_U32 u32Profile = 0;
        MI_BOOL bByFrame;
        MI_U32 u32RefNum = 0;

        pstChnRes = _MI_VENC_GetChnResHandle(u32ChnNum);
        if (!pstChnRes || !pstChnRes->bCreate || !pstChnRes->pstDevRes)
        {
            continue;
        }
        if (!_stDbgFsGlobal.s32ShowAllDev && pstChnRes->pstDevRes != pstDevRes)
        {
            continue;
        }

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
                szType = "JPGE";
                break;
            default:
                szType = "????";
                break;
        }
        u32BufSize = pstChnRes->u32BufSize;
        bByFrame = pstChnRes->stCtx.bByFrame;

        if (pstChnRes->hRingPoolHandle)
        {
            mi_sys_Ringpool_GetRecordUnreadNum(pstChnRes->hRingPoolHandle, 0, &pstChnRes->u32RingBufUnreadCount);
            mi_sys_Ringpool_GetRecordTotalNum(pstChnRes->hRingPoolHandle, 0, &pstChnRes->u32RingBufTotalCount);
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
    }

    for (u32GrpIdx = 0; u32GrpIdx < 6; u32GrpIdx++)
    {
        bPrintHeader = TRUE;
        for (u32ChnNum = 0; u32ChnNum < VENC_MAX_CHN_NUM; u32ChnNum++)
        {
            MI_VENC_RcAttr_t *pstRcAttr;
            MI_S32 s32Ret;
            MHAL_VENC_ParamRcInfo_t stParamRcInfo;
            MHAL_VENC_RcInfo_t stRc;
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
            MI_U32 u32MotionSensitivity = 0;
            MI_U32 u32MaxISize = 0;
            MI_U32 u32MaxPSize = 0;
            MI_U32 u32MaxIPProp = 0;
            MI_BOOL bEnableQpMap;
            MI_BOOL bAbsQp;
            MI_BOOL bEnableModeMap;

            pstChnRes = _MI_VENC_GetChnResHandle(u32ChnNum);
            if (!pstChnRes || !pstChnRes->bCreate || !pstChnRes->pstDevRes)
            {
                continue;
            }
            if (!_stDbgFsGlobal.s32ShowAllDev && pstChnRes->pstDevRes != pstDevRes)
            {
                continue;
            }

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
                default:
                    u32Grp = 100;
                    break;
            }
            if (u32Grp != u32GrpIdx)
            {
                continue;
            }

            switch (pstRcAttr->eRcMode)
            {
                case E_MI_VENC_RC_MODE_H264CBR:
                    u32Gop = pstRcAttr->stAttrH264Cbr.u32Gop;
                    u32MaxBitRate = pstRcAttr->stAttrH264Cbr.u32BitRate;
                    MHAL_VENC_INIT_PARAM(MHAL_VENC_ParamRcInfo_t, stParamRcInfo, 1);
                    stParamRcInfo.eRcMode = E_MHAL_VENC_RC_PARAM_H264CBR;
                    s32Ret = MHAL_VENC_GetParam(pstChnRes, E_MHAL_VENC_264_RC_ADVANCE, &stParamRcInfo);
                    if (s32Ret)
                    {
                        DBG_ERR(6941, "Get Param err 0x%X.\n", s32Ret);
                    }
                    s32IPQPDelta = stParamRcInfo.stParamH264Cbr.s32IPQPDelta;
                    u32MaxQp = stParamRcInfo.stParamH264Cbr.u32MaxQp;
                    u32MinQp = stParamRcInfo.stParamH264Cbr.u32MinQp;
                    u32MaxIQp = stParamRcInfo.stParamH264Cbr.u32MaxIQp;
                    u32MinIQp = stParamRcInfo.stParamH264Cbr.u32MinIQp;
                    break;
                case E_MI_VENC_RC_MODE_H264VBR:
                    u32Gop = pstRcAttr->stAttrH264Vbr.u32Gop;
                    u32MaxBitRate = pstRcAttr->stAttrH264Vbr.u32MaxBitRate;
                    u32MaxQp = pstRcAttr->stAttrH264Vbr.u32MaxQp;
                    u32MinQp = pstRcAttr->stAttrH264Vbr.u32MinQp;
                    MHAL_VENC_INIT_PARAM(MHAL_VENC_ParamRcInfo_t, stParamRcInfo, 1);
                    stParamRcInfo.eRcMode = E_MHAL_VENC_RC_PARAM_H264VBR;
                    s32Ret = MHAL_VENC_GetParam(pstChnRes, E_MHAL_VENC_264_RC_ADVANCE, &stParamRcInfo);
                    if (s32Ret)
                    {
                        DBG_ERR(6959, "Get Param err 0x%X.\n", s32Ret);
                    }
                    s32IPQPDelta = stParamRcInfo.stParamH264Vbr.s32IPQPDelta;
                    u32ChangePos = stParamRcInfo.stParamH264Vbr.s32ChangePos;
                    u32MaxIQp = stParamRcInfo.stParamH264Vbr.u32MaxIQP;
                    u32MinIQp = stParamRcInfo.stParamH264Vbr.u32MinIQP;
                    break;
                case E_MI_VENC_RC_MODE_H264AVBR:
                    u32Gop = pstRcAttr->stAttrH264Avbr.u32Gop;
                    u32MaxBitRate = pstRcAttr->stAttrH264Avbr.u32MaxBitRate;
                    u32MaxQp = pstRcAttr->stAttrH264Avbr.u32MaxQp;
                    u32MinQp = pstRcAttr->stAttrH264Avbr.u32MinQp;
                    MHAL_VENC_INIT_PARAM(MHAL_VENC_ParamRcInfo_t, stParamRcInfo, 1);
                    stParamRcInfo.eRcMode = E_MHAL_VENC_RC_PARAM_H264AVBR;
                    s32Ret = MHAL_VENC_GetParam(pstChnRes, E_MHAL_VENC_264_RC_ADVANCE, &stParamRcInfo);
                    if (s32Ret)
                    {
                        DBG_ERR(6976, "Get Param err 0x%X.\n", s32Ret);
                    }
                    s32IPQPDelta = stParamRcInfo.stParamH264Avbr.s32IPQPDelta;
                    u32ChangePos = stParamRcInfo.stParamH264Avbr.s32ChangePos;
                    u32MaxIQp = stParamRcInfo.stParamH264Avbr.u32MaxIQP;
                    u32MinIQp = stParamRcInfo.stParamH264Avbr.u32MinIQP;
                    u32MinStillPercent = stParamRcInfo.stParamH264Avbr.u32MinStillPercent;
                    u32MotionSensitivity = stParamRcInfo.stParamH264Avbr.u32MotionSensitivity;
                    u32MaxISize = stParamRcInfo.stParamH264Avbr.u32MaxISize;
                    u32MaxPSize = stParamRcInfo.stParamH264Avbr.u32MaxPSize;
                    u32MaxIPProp = stParamRcInfo.stParamH264Avbr.u32MaxIPProp;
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
                    s32Ret = MHAL_VENC_GetParam(pstChnRes, E_MHAL_VENC_265_RC_ADVANCE, &stParamRcInfo);
                    if (s32Ret)
                    {
                        DBG_ERR(7001, "Get Param err 0x%X.\n", s32Ret);
                    }
                    s32IPQPDelta = stParamRcInfo.stParamH265Cbr.s32IPQPDelta;
                    u32MaxQp = stParamRcInfo.stParamH265Cbr.u32MaxQp;
                    u32MinQp = stParamRcInfo.stParamH265Cbr.u32MinQp;
                    u32MaxIQp = stParamRcInfo.stParamH265Cbr.u32MaxIQp;
                    u32MinIQp = stParamRcInfo.stParamH265Cbr.u32MinIQp;
                    break;
                case E_MI_VENC_RC_MODE_H265VBR:
                    u32Gop = pstRcAttr->stAttrH265Vbr.u32Gop;
                    u32MaxBitRate = pstRcAttr->stAttrH265Vbr.u32MaxBitRate;
                    u32MaxQp = pstRcAttr->stAttrH265Vbr.u32MaxQp;
                    u32MinQp = pstRcAttr->stAttrH265Vbr.u32MinQp;
                    MHAL_VENC_INIT_PARAM(MHAL_VENC_ParamRcInfo_t, stParamRcInfo, 1);
                    stParamRcInfo.eRcMode = E_MHAL_VENC_RC_PARAM_H265VBR;
                    s32Ret = MHAL_VENC_GetParam(pstChnRes, E_MHAL_VENC_265_RC_ADVANCE, &stParamRcInfo);
                    if (s32Ret)
                    {
                        DBG_ERR(7019, "Get Param err 0x%X.\n", s32Ret);
                    }
                    s32IPQPDelta = stParamRcInfo.stParamH265Vbr.s32IPQPDelta;
                    u32ChangePos = stParamRcInfo.stParamH265Vbr.s32ChangePos;
                    u32MaxIQp = stParamRcInfo.stParamH265Vbr.u32MaxIQP;
                    u32MinIQp = stParamRcInfo.stParamH265Vbr.u32MinIQP;
                    break;
                case E_MI_VENC_RC_MODE_H265AVBR:
                    u32Gop = pstRcAttr->stAttrH265Avbr.u32Gop;
                    u32MaxBitRate = pstRcAttr->stAttrH265Avbr.u32MaxBitRate;
                    u32MaxQp = pstRcAttr->stAttrH265Avbr.u32MaxQp;
                    u32MinQp = pstRcAttr->stAttrH265Avbr.u32MinQp;
                    MHAL_VENC_INIT_PARAM(MHAL_VENC_ParamRcInfo_t, stParamRcInfo, 1);
                    stParamRcInfo.eRcMode = E_MHAL_VENC_RC_PARAM_H265AVBR;
                    s32Ret = MHAL_VENC_GetParam(pstChnRes, E_MHAL_VENC_265_RC_ADVANCE, &stParamRcInfo);
                    if (s32Ret)
                    {
                        DBG_ERR(7036, "Get Param err 0x%X.\n", s32Ret);
                    }
                    s32IPQPDelta = stParamRcInfo.stParamH265Avbr.s32IPQPDelta;
                    u32ChangePos = stParamRcInfo.stParamH265Avbr.s32ChangePos;
                    u32MaxIQp = stParamRcInfo.stParamH265Avbr.u32MaxIQP;
                    u32MinIQp = stParamRcInfo.stParamH265Avbr.u32MinIQP;
                    u32MinStillPercent = stParamRcInfo.stParamH265Avbr.u32MinStillPercent;
                    u32MotionSensitivity = stParamRcInfo.stParamH265Avbr.u32MotionSensitivity;
                    u32MaxISize = stParamRcInfo.stParamH265Avbr.u32MaxISize;
                    u32MaxPSize = stParamRcInfo.stParamH265Avbr.u32MaxPSize;
                    u32MaxIPProp = stParamRcInfo.stParamH265Avbr.u32MaxIPProp;
                    break;
                case E_MI_VENC_RC_MODE_H265FIXQP:
                    u32Gop = pstRcAttr->stAttrH265FixQp.u32Gop;
                    u32IQp = pstRcAttr->stAttrH265FixQp.u32IQp;
                    u32PQp = pstRcAttr->stAttrH265FixQp.u32PQp;
                    break;
                case E_MI_VENC_RC_MODE_MJPEGFIXQP:
                    MHAL_VENC_INIT_PARAM(MHAL_VENC_RcInfo_t, stRc, 1);
                    s32Ret = MHAL_VENC_GetParam(pstChnRes, E_MHAL_VENC_JPEG_RC, &stRc);
                    if (s32Ret)
                    {
                        DBG_ERR(7058, "Get Param err 0x%X.\n", s32Ret);
                    }
                    u32IQp = stRc.stAttrMJPGFixQp.u32Qfactor;
                    break;
                case E_MI_VENC_RC_MODE_MJPEGCBR:
                    u32MaxBitRate = pstRcAttr->stAttrMjpegCbr.u32BitRate;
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
                        handle.OnPrintOut(handle, "%5s%8s%5s%11s%11s%7s%7s%8s%8s%7s%7s%9s\n", "ChnId",
                                          "RateCtl", "GOP", "MaxBitrate", "IPQPDelta", "MaxQp", "MinQp", "MaxIQp",
                                          "MinIQp", "QpMap", "AbsQp", "ModeMap");
                    }
                    handle.OnPrintOut(handle, "%5d%8s%5d%11d%11d%7d%7d%8d%8d%7d%7d%9d\n", u32ChnNum, szRc,
                                      u32Gop, u32MaxBitRate, s32IPQPDelta, u32MaxQp, u32MinQp, u32MaxIQp, u32MinIQp,
                                      bEnableQpMap, bAbsQp, bEnableModeMap);
                    break;
                case E_MI_VENC_RC_MODE_H264VBR:
                case E_MI_VENC_RC_MODE_H265VBR:
                    szRc = "VBR";
                    if (bPrintHeader)
                    {
                        handle.OnPrintOut(handle, "%5s%8s%5s%11s%11s%7s%7s%8s%8s%11s%7s%7s%9s\n", "ChnId",
                                          "RateCtl", "GOP", "MaxBitrate", "IPQPDelta", "MaxQp", "MinQp", "MaxIQp",
                                          "MinIQp", "ChangePos", "QpMap", "AbsQp", "ModeMap");
                    }
                    handle.OnPrintOut(handle, "%5d%8s%5d%11d%11d%7d%7d%8d%8d%11d%7d%7d%9d\n", u32ChnNum, szRc,
                                      u32Gop, u32MaxBitRate, s32IPQPDelta, u32MaxQp, u32MinQp, u32MaxIQp, u32MinIQp,
                                      u32ChangePos, bEnableQpMap, bAbsQp, bEnableModeMap);
                    break;
                case E_MI_VENC_RC_MODE_H264FIXQP:
                case E_MI_VENC_RC_MODE_H265FIXQP:
                    szRc = "FixQP";
                    if (bPrintHeader)
                    {
                        handle.OnPrintOut(handle, "%5s%8s%5s%6s%6s%7s%7s%9s\n", "ChnId", "RateCtl", "GOP", "QP.I",
                                          "QP.P", "QpMap", "AbsQp", "ModeMap");
                    }
                    handle.OnPrintOut(handle, "%5d%8s%5d%6d%6d%7d%7d%9d\n", u32ChnNum, szRc, u32Gop, u32IQp, u32PQp,
                                      bEnableQpMap, bAbsQp, bEnableModeMap);
                    break;
                case E_MI_VENC_RC_MODE_H264AVBR:
                case E_MI_VENC_RC_MODE_H265AVBR:
                    szRc = "AVBR";
                    if (bPrintHeader)
                    {
                        handle.OnPrintOut(handle, "%5s%8s%5s%11s%11s%7s%7s%8s%8s%11s%10s%12s%9s%9s%10s%7s%7s%9s\n",
                                          "ChnId", "RateCtl", "GOP", "MaxBitrate", "IPQPDelta", "MaxQp", "MinQp",
                                          "MaxIQp", "MinIQp", "ChangePos", "MinStPct", "MotionSens", "MaxISize",
                                          "MaxPSize", "MaxIPProp", "QpMap", "AbsQp", "ModeMap");
                    }
                    handle.OnPrintOut(handle, "%5d%8s%5d%11d%11d%7d%7d%8d%8d%11d%10d%12d%9d%9d%10d%7d%7d%9d\n",
                                      u32ChnNum, szRc, u32Gop, u32MaxBitRate, s32IPQPDelta, u32MaxQp, u32MinQp,
                                      u32MaxIQp, u32MinIQp, u32ChangePos, u32MinStillPercent, u32MotionSensitivity,
                                      u32MaxISize, u32MaxPSize, u32MaxIPProp, bEnableQpMap, bAbsQp, bEnableModeMap);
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
                        handle.OnPrintOut(handle, "%5s%9s%9s\n", "ChnId", "RateCtl", "Bitrate");
                    }
                    handle.OnPrintOut(handle, "%5d%9s%9d\n", u32ChnNum, szRc, u32MaxBitRate);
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
        }
    }

    return MI_SUCCESS;
}

static MI_BOOL _MI_VENC_IsHelp(MI_U8 *szArg1)
{
    if (szArg1 && (strcmp("-h", (char *)szArg1) == 0 || strcmp("help", (char *)szArg1) == 0))
    {
        return TRUE;
    }
    return FALSE;
}

static MI_S32 _MI_VENC_ProcDbgfsInt(MI_SYS_DEBUG_HANDLE_t handle, MI_U32 u32DevId, MI_U8 argc, MI_U8 **argv, MI_VENC_DbgFsCmd_t *const pstDbgFsCmd, MI_S32 *ps32Value, MI_S32 s32Min, MI_S32 s32Max, char *szHelp)
{
    MI_S32 s32;
    int cnt;
    MI_U8 u8Argc;

    if (!ps32Value || !pstDbgFsCmd)
    {
        return MI_ERR_VENC_NULL_PTR;
    }

    u8Argc = pstDbgFsCmd->u8MaxArgc;
    if (argc <= u8Argc || _MI_VENC_IsHelp(argv[1]))
    {
        handle.OnPrintOut(handle, "\n%s %s", pstDbgFsCmd->szName, szHelp);
        return MI_ERR_VENC_UNDEFINED;
    }

    if (strcmp("-g", (char *)argv[1]) == 0 || strcmp("get", (char *)argv[1]) == 0)
    {
        handle.OnPrintOut(handle, "dev:%d %s=%d\n", u32DevId, pstDbgFsCmd->szName, *ps32Value);
        return MI_SUCCESS;
    }

    cnt = sscanf((char *)argv[1], "%d", &s32);
    if (cnt == 1)
    {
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
    }
    else
    {
        handle.OnPrintOut(handle, "[ERROR] dev:%d argc:%d, argument error\n", u32DevId, argc);
    }

    return MI_SUCCESS;
}

static MI_S32 _MI_VENC_ProcDumpIn(MI_SYS_DEBUG_HANDLE_t handle, MI_U32 u32DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_U8 u8Argc = pstProcDumpIn ? pstProcDumpIn->u8MaxArgc : 1;
    MI_S32 s32ChnId;
    int count;
    MI_VENC_ChnRes_t *pstChnRes;

    if (argc <= u8Argc || _MI_VENC_IsHelp(argv[1]))
    {
        handle.OnPrintOut(handle, "\ndump input buffer\nparam:dump_in $channel_num $frame_num $dump_path\nFor example:\necho dump_in 0 10 /mnt > /proc/mi_modules/mi_venc/mi_venc0\n");
        return s32Ret;
    }

    count = sscanf((char *)argv[1], "%d", &s32ChnId);
    if (count != 1)
    {
        handle.OnPrintOut(handle, "[ERROR] dev:%d s32ChnId:%d argc:%d, argument error\n", u32DevId, s32ChnId, argc);
        return MI_ERR_VENC_ILLEGAL_PARAM;
    }
    if (s32ChnId < 0 || s32ChnId >= VENC_MAX_CHN_NUM)
    {
        handle.OnPrintOut(handle, "[ERROR] s32ChnId:%d error\n", s32ChnId);
        return MI_ERR_VENC_ILLEGAL_PARAM;
    }

    pstChnRes = _MI_VENC_GetChnResHandle(s32ChnId);
    if (!pstChnRes || !pstChnRes->bCreate)
    {
        handle.OnPrintOut(handle, "[ERROR] s32ChnId:%d not created error\n", s32ChnId);
        return MI_ERR_VENC_UNEXIST;
    }

    memset(pstChnRes->stDbgFsChnInfo.szDumpInPath, 0, sizeof(pstChnRes->stDbgFsChnInfo.szDumpInPath));
    CamOsSnprintf(pstChnRes->stDbgFsChnInfo.szDumpInPath, sizeof(pstChnRes->stDbgFsChnInfo.szDumpInPath), "%s", argv[3]);
    DBG_WRN(7252, "dump channel[%d] output path[%s]\n", s32ChnId, pstChnRes->stDbgFsChnInfo.szDumpInPath);

    s32Ret = _MI_VENC_ProcDbgfsInt(handle, u32DevId, argc, argv + 1, pstProcDumpIn, &pstChnRes->stDbgFsChnInfo.s32DumpIn, 0,
                                   100, "[0-63]\t channel id [0-100]\n\t 0:None\n\t 1-10:dump input buffer for first few frames.\ndump path");

    if (pstChnRes->stDbgFsChnInfo.s32DumpIn > 0)
    {
        DBG_WRN(7265, "dump channel[%d] %d input frames\n", s32ChnId, pstChnRes->stDbgFsChnInfo.s32DumpIn);
    }

    return s32Ret;
}

static MI_S32 _MI_VENC_ProcDumpOut(MI_SYS_DEBUG_HANDLE_t handle, MI_U32 u32DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_U8 u8Argc = pstProcDumpOut ? pstProcDumpOut->u8MaxArgc : 1;
    MI_S32 s32ChnId;
    int count;
    MI_VENC_ChnRes_t *pstChnRes;

    if (argc <= u8Argc || _MI_VENC_IsHelp(argv[1]))
    {
        handle.OnPrintOut(handle, "\ndump output stream\nparam:dump_out $channel_num $frame_num $dump_path\nFor example:\nh264/h265:echo dump_out 0 100 /mnt > /proc/mi_modules/mi_venc/mi_venc0\njpeg:echo dump_out 0 100 /mnt > /proc/mi_modules/mi_venc/mi_venc1\n");
        return s32Ret;
    }

    count = sscanf((char *)argv[1], "%d", &s32ChnId);
    if (count != 1)
    {
        handle.OnPrintOut(handle, "[ERROR] dev:%d s32ChnId:%d argc:%d, argument error\n", u32DevId, s32ChnId, argc);
        return MI_ERR_VENC_ILLEGAL_PARAM;
    }
    if (s32ChnId < 0 || s32ChnId >= VENC_MAX_CHN_NUM)
    {
        handle.OnPrintOut(handle, "[ERROR] s32ChnId:%d error\n", s32ChnId);
        return MI_ERR_VENC_ILLEGAL_PARAM;
    }

    pstChnRes = _MI_VENC_GetChnResHandle(s32ChnId);
    if (!pstChnRes || !pstChnRes->bCreate)
    {
        handle.OnPrintOut(handle, "[ERROR] s32ChnId:%d not created error\n", s32ChnId);
        return MI_ERR_VENC_UNEXIST;
    }

    memset(pstChnRes->stDbgFsChnInfo.szDumpOutPath, 0, sizeof(pstChnRes->stDbgFsChnInfo.szDumpOutPath));
    if (u32DevId == E_MI_VENC_DEV_ID_H26x)
    {
        MI_U64 u64Pts = 0;

        mi_sys_GetCurPts(&u64Pts);
        CamOsSnprintf(pstChnRes->stDbgFsChnInfo.szDumpOutPath, sizeof(pstChnRes->stDbgFsChnInfo.szDumpOutPath),
                      "%s/output_dev%dchn%02d_pts%llu.es", argv[3], u32DevId, s32ChnId, u64Pts);
    }
    else
    {
        CamOsSnprintf(pstChnRes->stDbgFsChnInfo.szDumpOutPath, sizeof(pstChnRes->stDbgFsChnInfo.szDumpOutPath),
                      "%s", argv[3]);
    }
    DBG_WRN(7322, "dump device[%u] channel[%d] output path[%s]\n", u32DevId, s32ChnId, pstChnRes->stDbgFsChnInfo.szDumpOutPath);

    s32Ret = _MI_VENC_ProcDbgfsInt(handle, u32DevId, argc, argv + 1, pstProcDumpOut, &pstChnRes->stDbgFsChnInfo.s32DumpOut,
                                   0, 1000, "[0-63]\t channel id [0-100]\n\t 0:None\n\t 1-1000:dump output buffer for first few frames.\ndump path");

    if (pstChnRes->stDbgFsChnInfo.s32DumpOut > 0)
    {
        DBG_WRN(7335, "dump channel[%d] %d output frames\n", s32ChnId, pstChnRes->stDbgFsChnInfo.s32DumpOut);
    }

    return s32Ret;
}

static MI_S32 _MI_VENC_ProcDumpInBig(MI_SYS_DEBUG_HANDLE_t handle, MI_U32 u32DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_U8 u8Argc = pstProcDumpInBig ? pstProcDumpInBig->u8MaxArgc : 1;
    MI_S32 s32ChnId;
    int count;
    MI_VENC_ChnRes_t *pstChnRes;

    if (argc <= u8Argc || _MI_VENC_IsHelp(argv[1]))
    {
        handle.OnPrintOut(handle, "\nparam:dump_in_big $channel_num $frame_num $dump_path\nFor example:\necho dump_in_big 0 10 /mnt > /proc/mi_modules/mi_venc/mi_venc0\n");
        return s32Ret;
    }
    count = sscanf((char *)argv[1], "%d", &s32ChnId);
    if (count != 1)
    {
        handle.OnPrintOut(handle, "[ERROR] dev:%d s32ChnId:%d argc:%d, argument error\n", u32DevId, s32ChnId, argc);
        return MI_ERR_VENC_ILLEGAL_PARAM;
    }
    if (s32ChnId < 0 || s32ChnId >= VENC_MAX_CHN_NUM)
    {
        handle.OnPrintOut(handle, "[ERROR] s32ChnId:%d error\n", s32ChnId);
        return MI_ERR_VENC_ILLEGAL_PARAM;
    }
    pstChnRes = _stModRes.pastChnRes[s32ChnId];
    if (!pstChnRes || !pstChnRes->bCreate)
    {
        handle.OnPrintOut(handle, "[ERROR] s32ChnId:%d not created error\n", s32ChnId);
        return MI_ERR_VENC_UNEXIST;
    }
    s32Ret = _MI_VENC_ProcDbgfsInt(handle, u32DevId, argc, argv + 1, pstProcDumpInBig,
                                   &pstChnRes->stDbgFsChnInfo.s32DumpBigIn, 0, 200,
                                   "[0-15]\t channel id [0-1]\n\t 0:None\n\t 1:Dump first N frames while big output bitstream in detected\ndump path");
    if (pstChnRes->stDbgFsChnInfo.s32DumpBigIn > 0)
    {
        DBG_WRN(7391, "dump channel[%d] %d big input frames\n", s32ChnId, pstChnRes->stDbgFsChnInfo.s32DumpBigIn);
    }
    memset(pstChnRes->stDbgFsChnInfo.szDumpBigInPath, 0, sizeof(pstChnRes->stDbgFsChnInfo.szDumpBigInPath));
    CamOsSnprintf(pstChnRes->stDbgFsChnInfo.szDumpBigInPath, sizeof(pstChnRes->stDbgFsChnInfo.szDumpBigInPath),
                  "%s", argv[3]);
    DBG_WRN(7396, "dump channel[%d] output path[%s]\n", s32ChnId, pstChnRes->stDbgFsChnInfo.szDumpBigInPath);
    return s32Ret;
}

static MI_S32 _MI_VENC_ProcDumpDram(MI_SYS_DEBUG_HANDLE_t handle, MI_U32 u32DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_VENC_DbgFsCmd_t *pstDbgFsCmd = pstProcDumpDram;
    int count;
    MI_S32 s32ChnId;
    MI_VENC_DevRes_t *pstDevRes;
    MI_VENC_ChnRes_t *pstChnRes;
    char szDumpInPath[128] = {0};
    char szFn[128] = {0};
    MI_U64 u64pts = 0;
    MI_U8 u8Argc = pstDbgFsCmd ? pstDbgFsCmd->u8MaxArgc : 1;
    void *pVirAddr;
    MI_U64 phyAddr;
    MI_U32 u32BufSize;
    int index;

    if (argc <= u8Argc || _MI_VENC_IsHelp(argv[1]))
    {
        handle.OnPrintOut(handle, "\nparam:dump_dram $channel_num $dump_path\nFor example:\necho dump_dram 0 /mnt > /proc/mi_modules/mi_venc/mi_venc0\n");
        return s32Ret;
    }

    count = sscanf((char *)argv[1], "%d", &s32ChnId);
    if (count != 1)
    {
        handle.OnPrintOut(handle, "[ERROR] dev:%d u32ChnId:%d argc:%d, argument error\n", u32DevId, s32ChnId, argc);
        return MI_ERR_VENC_ILLEGAL_PARAM;
    }
    if (s32ChnId < 0 || s32ChnId >= VENC_MAX_CHN_NUM)
    {
        handle.OnPrintOut(handle, "[ERROR] u32ChnId:%d error\n", s32ChnId);
        return MI_ERR_VENC_ILLEGAL_PARAM;
    }

    pstChnRes = _MI_VENC_GetChnResHandle(s32ChnId);
    if (!pstChnRes || !pstChnRes->bCreate)
    {
        handle.OnPrintOut(handle, "[ERROR] s32ChnId:%d not created error\n", s32ChnId);
        return MI_ERR_VENC_UNEXIST;
    }

    CamOsSnprintf(szDumpInPath, sizeof(szDumpInPath), "%s", argv[2]);
    DBG_WRN(7448, "dump chn[%u] path[%s]\n", s32ChnId, szDumpInPath);

    mi_sys_GetCurPts(&u64pts);
    pstDevRes = _stModRes.astDevRes + u32DevId;
    CamOsTsemDown(&pstChnRes->semLock);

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
        DBG_WRN(7469, "dump ref dram splict%d phy[0x%llx] virt[0x%p] size[0x%x]\n", index,
                phyAddr, pVirAddr, u32BufSize);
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
    pVirAddr = pstChnRes->stVencInternalBuf.pu8IntrAlVirBuf;
    if (!pVirAddr)
    {
        pVirAddr = mi_sys_Vmap(phyAddr, u32BufSize, FALSE);
    }
    DBG_WRN(7490, "dump al dram phy[0x%llx] virt[0x%p] size[0x%x]\n", phyAddr, pVirAddr,
            u32BufSize);
    _MI_VENC_MapMemToFile(szFn, pVirAddr, u32BufSize);
    if (!pstChnRes->stVencInternalBuf.pu8IntrAlVirBuf)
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
    DBG_WRN(7510, "dump mfc dram phy[0x%llx] virt[0x%p] size[0x%x]\n", phyAddr, pVirAddr,
            u32BufSize);
    _MI_VENC_MapMemToFile(szFn, pVirAddr, u32BufSize);
    if (!pstChnRes->stVencInternalBuf.stMfcodec.pVirtualAddress)
    {
        mi_sys_UnVmap(pVirAddr);
    }

    CamOsSnprintf(szFn, sizeof(szFn), "%s/input_dev%dchn%02d_seq%03d_pts%x.yuv", szDumpInPath, pstDevRes->u32DevId,
                  pstChnRes->u32ChnId, (MI_U32)pstChnRes->u64SeqNum, (MI_U32)u64pts);
    phyAddr = 0;
    u32BufSize = 0;
    pVirAddr = mi_sys_Vmap(phyAddr, u32BufSize, FALSE);
    DBG_WRN(7531, "dump input yuv phy[0x%llx] virt[0x%p] size[0x%x]\n", phyAddr,
            pVirAddr, u32BufSize);
    _MI_VENC_MapMemToFile(szFn, pVirAddr, u32BufSize);
    mi_sys_UnVmap(pVirAddr);

    CamOsTsemUp(&pstChnRes->semLock);
    return s32Ret;
}

static MI_S32 _MI_VENC_ProcDumpCustMap(MI_SYS_DEBUG_HANDLE_t handle, MI_U32 u32DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_VENC_DbgFsCmd_t *pstDbgFsCmd = pstProcDumpCustMap;
    MI_U8 u8Argc = pstDbgFsCmd ? pstDbgFsCmd->u8MaxArgc : 1;
    int count;
    MI_S32 s32ChnId;
    MI_S32 s32DumpCnt;
    MI_VENC_ChnRes_t *pstChnRes;

    if (argc < u8Argc || _MI_VENC_IsHelp(argv[1]))
    {
        handle.OnPrintOut(handle, "\nparam:dump_map $channel_num $dump_times $dump_path\nFor example:\necho dump_map 0 1 /mnt > /proc/mi_modules/mi_venc/mi_venc0\n");
        return s32Ret;
    }

    count = sscanf((char *)argv[1], "%d", &s32ChnId);
    if (count != 1)
    {
        handle.OnPrintOut(handle, "[ERROR] dev:%d u32ChnId:%d argc:%d, argument error\n", u32DevId, s32ChnId, argc);
        return MI_ERR_VENC_ILLEGAL_PARAM;
    }
    if (s32ChnId < 0 || s32ChnId >= VENC_MAX_CHN_NUM)
    {
        handle.OnPrintOut(handle, "[ERROR] u32ChnId:%d error\n", s32ChnId);
        return MI_ERR_VENC_ILLEGAL_PARAM;
    }

    pstChnRes = _MI_VENC_GetChnResHandle(s32ChnId);
    if (!pstChnRes || !pstChnRes->bCreate)
    {
        handle.OnPrintOut(handle, "[ERROR] s32ChnId:%d not created error\n", s32ChnId);
        return MI_ERR_VENC_UNEXIST;
    }

    if (u32DevId != E_MI_VENC_DEV_ID_H26x)
    {
        handle.OnPrintOut(handle, "[ERROR] u32DevId:%d is not support QpMap\n", u32DevId);
        return MI_ERR_VENC_NOT_SUPPORT;
    }

    count = sscanf((char *)argv[2], "%d", &s32DumpCnt);
    if (count != 1)
    {
        handle.OnPrintOut(handle, "[ERROR] dev:%d s32DumpCnt:%d argc:%d, argument error\n", u32DevId, s32DumpCnt, argc);
        return MI_ERR_VENC_ILLEGAL_PARAM;
    }
    if (s32DumpCnt <= 0)
    {
        handle.OnPrintOut(handle, "[ERROR] s32DumpCnt:%d is not support for dump QpMap\n", s32DumpCnt);
        return MI_ERR_VENC_NOT_SUPPORT;
    }

    CamOsSnprintf(pstChnRes->stDbgFsChnInfo.szDumpCustMapPath, sizeof(pstChnRes->stDbgFsChnInfo.szDumpCustMapPath), "%s",
                  argv[3]);
    pstChnRes->stDbgFsChnInfo.s32DumpCustMap = s32DumpCnt;
    DBG_WRN(7603, "dump chn[%u] QpMap path[%s], times:%d\n", s32ChnId, pstChnRes->stDbgFsChnInfo.szDumpCustMapPath,
            s32DumpCnt);

    return s32Ret;
}

static MI_S32 _MI_VENC_ProcDropOut(MI_SYS_DEBUG_HANDLE_t handle, MI_U32 u32DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_VENC_DbgFsCmd_t *pstDbgFsCmd = pstProcDropOut;
    MI_U8 u8Argc = pstDbgFsCmd ? pstDbgFsCmd->u8MaxArgc : 1;
    MI_S32 s32ChnId;
    MI_BOOL bDrop = FALSE;
    int i;
    MI_VENC_ChnRes_t *pstChnRes;

    if (argc <= u8Argc || _MI_VENC_IsHelp(argv[1]))
    {
        handle.OnPrintOut(handle, "\ndrop the corresponding channel output task: drop_stream $channel_num d\nFor example:echo drop_out 0 d > /proc/mi_modules/mi_venc/mi_venc0\n\nrelease the corresponding channel output task: drop_out $channel_num r\nFor example:echo drop_out 0 r > /proc/mi_modules/mi_venc/mi_venc0\n\ndrop the whole channel output task: drop_out a d\nFor example:echo drop_out a d > /proc/mi_modules/mi_venc/mi_venc0\n\nrelease the whole channel output task: drop_out a r\nFor example:echo drop_out a r > /proc/mi_modules/mi_venc/mi_venc0\n");
        return s32Ret;
    }

    bDrop = (argv[2][0] == 'd') ? TRUE : FALSE;

    if (argv[1][0] == 'a')
    {
        for (i = 0; i < VENC_MAX_CHN_NUM; i++)
        {
            pstChnRes = _MI_VENC_GetChnResHandle(i);
            if (pstChnRes && pstChnRes->bCreate)
            {
                pstChnRes->stDbgFsChnInfo.bDropOutputTask = bDrop;
            }
        }
        DBG_WRN(7646, "All channel stream %s \n", bDrop ? "droped" : "released");
        return s32Ret;
    }

    s32Ret = _MI_VENC_ProcDbgfsInt(handle, u32DevId, argc, argv, pstDbgFsCmd, &s32ChnId, 0, VENC_MAX_CHN_NUM - 1,
                                   "[0, 15]|a  d|r\n\t [0, 15]: The channel id\n\t a: All channel.\n\t d: droped.\n\t r: released.\n");
    if (s32Ret == MI_ERR_VENC_UNDEFINED)
    {
        return MI_SUCCESS;
    }

    if (s32ChnId < 0 || s32ChnId >= VENC_MAX_CHN_NUM)
    {
        handle.OnPrintOut(handle, "[ERROR] u32ChnId:%d error\n", s32ChnId);
        return MI_ERR_VENC_ILLEGAL_PARAM;
    }

    pstChnRes = _MI_VENC_GetChnResHandle(s32ChnId);
    if (!pstChnRes || !pstChnRes->bCreate)
    {
        handle.OnPrintOut(handle, "[ERROR] s32ChnId:%d not created error\n", s32ChnId);
        return MI_ERR_VENC_UNEXIST;
    }

    pstChnRes->stDbgFsChnInfo.bDropOutputTask = bDrop;
    DBG_WRN(7674, "channel %d stream %s \n", s32ChnId, bDrop ? "droped" : "released");

    return s32Ret;
}

static MI_S32 _MI_VENC_ProcDropIn(MI_SYS_DEBUG_HANDLE_t handle, MI_U32 u32DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_VENC_DbgFsCmd_t *pstDbgFsCmd = pstProcDropIn;
    MI_U8 u8Argc = pstDbgFsCmd ? pstDbgFsCmd->u8MaxArgc : 1;
    MI_S32 s32ChnId;
    MI_BOOL bDrop = FALSE;
    int i;
    MI_VENC_ChnRes_t *pstChnRes;

    if (argc <= u8Argc || _MI_VENC_IsHelp(argv[1]))
    {
        handle.OnPrintOut(handle, "\ndrop the corresponding channel input task: drop_in $channel_num d\nFor example:echo drop_in 0 d > /proc/mi_modules/mi_venc/mi_venc0\n\nrelease the corresponding channel input task: drop_in $channel_num r\nFor example:echo drop_in 0 r > /proc/mi_modules/mi_venc/mi_venc0\n\ndrop the whole channel input task: drop_in a d\nFor example:echo drop_in a d > /proc/mi_modules/mi_venc/mi_venc0\n\nrelease the whole channel input task: drop_in a r\nFor example:echo drop_in a r > /proc/mi_modules/mi_venc/mi_venc0\n");
        return s32Ret;
    }

    bDrop = (argv[2][0] == 'd') ? TRUE : FALSE;

    if (argv[1][0] == 'a')
    {
        for (i = 0; i < VENC_MAX_CHN_NUM; i++)
        {
            pstChnRes = _MI_VENC_GetChnResHandle(i);
            if (pstChnRes && pstChnRes->bCreate)
            {
                pstChnRes->stDbgFsChnInfo.bDropInputTask = bDrop;
            }
        }
        DBG_WRN(7716, "All channel input %s\n", bDrop ? "droped" : "released");
        return s32Ret;
    }

    s32Ret = _MI_VENC_ProcDbgfsInt(handle, u32DevId, argc, argv, pstDbgFsCmd, &s32ChnId, 0, VENC_MAX_CHN_NUM - 1,
                                   "[0, 15]|a  d|r\n\t [0, 15]: The channel id\n\t a: All channel.\n\t d: droped.\n\t r: released.\n");
    if (s32Ret == MI_ERR_VENC_UNDEFINED)
    {
        return MI_SUCCESS;
    }

    if (s32ChnId < 0 || s32ChnId >= VENC_MAX_CHN_NUM)
    {
        handle.OnPrintOut(handle, "[ERROR] u32ChnId:%d error\n", s32ChnId);
        return MI_ERR_VENC_ILLEGAL_PARAM;
    }

    pstChnRes = _MI_VENC_GetChnResHandle(s32ChnId);
    if (!pstChnRes || !pstChnRes->bCreate)
    {
        handle.OnPrintOut(handle, "[ERROR] s32ChnId:%d not created error\n", s32ChnId);
        return MI_ERR_VENC_UNEXIST;
    }

    pstChnRes->stDbgFsChnInfo.bDropInputTask = bDrop;
    DBG_WRN(7744, "channel %d stream %s \n", s32ChnId, bDrop ? "droped" : "released");

    return s32Ret;
}

static MI_S32 _MI_VENC_ProcDbgSupFrm(MI_SYS_DEBUG_HANDLE_t handle, MI_U32 u32DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_S32 s32ChnId = 0;
    MI_VENC_ChnRes_t *pstChnRes;

    if (_MI_VENC_IsHelp(argv[1]))
    {
        handle.OnPrintOut(handle, "\nSet debug level for super frame flow\nparam: dbg_supfrm $channel_num $debug_level\n$debug_level range:0.none 1.warn 2.info\nFor example:\necho dbg_supfrm 0 2 > /proc/mi_modules/mi_venc/mi_venc0\n");
        return s32Ret;
    }

    _MI_VENC_ProcDbgfsInt(handle, u32DevId, argc, argv, pstProcDbgSupFrm, &s32ChnId, 0, VENC_MAX_CHN_NUM - 1,
                          "[0~15] [0~2][0~15]: The channel to debug.\n[0~2]:  Debug level, 0.none, 1.main, 2.all info");
    if (s32ChnId < 0 || s32ChnId >= VENC_MAX_CHN_NUM)
    {
        handle.OnPrintOut(handle, "[ERROR] u32ChnId:%d error\n", s32ChnId);
        return MI_ERR_VENC_ILLEGAL_PARAM;
    }

    pstChnRes = _MI_VENC_GetChnResHandle(s32ChnId);
    if (!pstChnRes || !pstChnRes->bCreate)
    {
        handle.OnPrintOut(handle, "[ERROR] s32ChnId:%d not created error\n", s32ChnId);
        return MI_ERR_VENC_UNEXIST;
    }

    s32Ret = _MI_VENC_ProcDbgfsInt(handle, u32DevId, argc, argv + 1, pstProcDbgSupFrm,
                                   &pstChnRes->stDbgFsChnInfo.s32DbgSupFrm, 0, 2,
                                   "[0~15] [0~2][0~15]: The channel to debug.\n[0~2]:  Debug level, 0.none, 1.main, 2.all info");
    DBG_WRN(7793, "Chn %d set super frame debug level: %d\n", s32ChnId, pstChnRes->stDbgFsChnInfo.s32DbgSupFrm);

    return s32Ret;
}

static MI_S32 _MI_VENC_ProcDbgFrmLost(MI_SYS_DEBUG_HANDLE_t handle, MI_U32 u32DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_S32 s32ChnId = 0;
    MI_VENC_ChnRes_t *pstChnRes;

    if (_MI_VENC_IsHelp(argv[1]))
    {
        handle.OnPrintOut(handle, "\nSet debug level for frame lost flow\nparam: dbg_frmlost $channel_num $debug_level\n$debug_level range:0.none 1.warn 2.info\nFor example:\necho dbg_frmlost 0 2 > /proc/mi_modules/mi_venc/mi_venc0\n");
        return s32Ret;
    }

    _MI_VENC_ProcDbgfsInt(handle, u32DevId, argc, argv, pstProcDbgFrmLost, &s32ChnId, 0, VENC_MAX_CHN_NUM - 1,
                          "[0~15] [0~2][0~15]: The channel to debug.\n[0~2]:  Debug level, 0.none, 1.main, 2.all info");
    if (s32ChnId < 0 || s32ChnId >= VENC_MAX_CHN_NUM)
    {
        handle.OnPrintOut(handle, "[ERROR] u32ChnId:%d error\n", s32ChnId);
        return MI_ERR_VENC_ILLEGAL_PARAM;
    }

    pstChnRes = _MI_VENC_GetChnResHandle(s32ChnId);
    if (!pstChnRes || !pstChnRes->bCreate)
    {
        handle.OnPrintOut(handle, "[ERROR] s32ChnId:%d not created error\n", s32ChnId);
        return MI_ERR_VENC_UNEXIST;
    }

    s32Ret = _MI_VENC_ProcDbgfsInt(handle, u32DevId, argc, argv + 1, pstProcDbgFrmLost,
                                   &pstChnRes->stDbgFsChnInfo.s32DbgFrmLost, 0, 2,
                                   "[0~15] [0~2][0~15]: The channel to debug.\n[0~2]:  Debug level, 0.none, 1.main, 2.all info");
    DBG_WRN(7841, "Chn %d set frame lost debug level: %d\n", s32ChnId, pstChnRes->stDbgFsChnInfo.s32DbgFrmLost);

    return s32Ret;
}

static MI_S32 _MI_VENC_ProcDbgGetStream(MI_SYS_DEBUG_HANDLE_t handle, MI_U32 u32DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_S32 s32ChnId = 0;
    MI_VENC_ChnRes_t *pstChnRes;

    if (_MI_VENC_IsHelp(argv[1]))
    {
        handle.OnPrintOut(handle, "\nSet debug level for get stream flow\nparam: dbg_getout $channel_num $debug_level\n$debug_level range:0.none 1.warn 2.info\nFor example:\necho dbg_getout 0 2 > /proc/mi_modules/mi_venc/mi_venc0\n");
        return s32Ret;
    }

    _MI_VENC_ProcDbgfsInt(handle, u32DevId, argc, argv, pstProcDbgGetStream, &s32ChnId, 0, VENC_MAX_CHN_NUM - 1,
                          "[0~15] [0~2][0~15]: The channel to debug.\n[0~2]:  Debug level, 0.none, 1.main, 2.all info");
    if (s32ChnId < 0 || s32ChnId >= VENC_MAX_CHN_NUM)
    {
        handle.OnPrintOut(handle, "[ERROR] u32ChnId:%d error\n", s32ChnId);
        return MI_ERR_VENC_ILLEGAL_PARAM;
    }

    pstChnRes = _MI_VENC_GetChnResHandle(s32ChnId);
    if (!pstChnRes || !pstChnRes->bCreate)
    {
        handle.OnPrintOut(handle, "[ERROR] s32ChnId:%d not created error\n", s32ChnId);
        return MI_ERR_VENC_UNEXIST;
    }

    s32Ret = _MI_VENC_ProcDbgfsInt(handle, u32DevId, argc, argv + 1, pstProcDbgGetStream,
                                   &pstChnRes->stDbgFsChnInfo.s32DbgLevelGetStream, 0, 2,
                                   "[0~15] [0~2][0~15]: The channel to debug.\n[0~2]:  Debug level, 0.none, 1.main, 2.all info");
    DBG_WRN(7889, "Chn %d set get stream debug level: %d\n", s32ChnId, pstChnRes->stDbgFsChnInfo.s32DbgLevelGetStream);

    return s32Ret;
}

static MI_S32 _MI_VENC_ProcSetSrchWin(MI_SYS_DEBUG_HANDLE_t handle, MI_U32 u32DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_U32 u32ChnId = 0, u32HWSize = 0, u32VWSize = 0;
    MI_VENC_ChnRes_t *pstChnRes;

    if (_MI_VENC_IsHelp(argv[1]))
    {
        handle.OnPrintOut(handle, "\nSet venc search window, only used for SSC32x series with h26x format\nparam: search_window $chnid $HWsize $VWsize\nFor example:\necho search_window 0 96 48 > /proc/mi_modules/mi_venc/mi_venc0\n");
        return s32Ret;
    }

    sscanf((char *)argv[1], "%d", &u32ChnId);
    sscanf((char *)argv[2], "%d", &u32HWSize);
    sscanf((char *)argv[3], "%d", &u32VWSize);

    if (u32ChnId >= VENC_MAX_CHN_NUM)
    {
        handle.OnPrintOut(handle, "[ERROR] u32ChnId:%d error\n", u32ChnId);
        return MI_ERR_VENC_ILLEGAL_PARAM;
    }

    pstChnRes = _MI_VENC_GetChnResHandle(u32ChnId);
    if (!pstChnRes || !pstChnRes->bCreate)
    {
        handle.OnPrintOut(handle, "[ERROR] u32ChnId:%d is not created\n", u32ChnId);
        return MI_ERR_VENC_ILLEGAL_PARAM;
    }

    if (pstChnRes->stChnAttr.stVeAttr.eType == E_MI_VENC_MODTYPE_JPEGE)
    {
        handle.OnPrintOut(handle, "[ERROR] u32ChnId:%d is not h26x\n", u32ChnId);
        return MI_ERR_VENC_NOT_SUPPORT;
    }

    if (_eCurrChipIdx >= E_MI_SYS_CHIP_IDX_I6E)
    {
        handle.OnPrintOut(handle, "[ERROR] venc version is not support\n");
        return MI_ERR_VENC_NOT_SUPPORT;
    }

    u32HWSize = (u32HWSize >= 96) ? 96 : 32;
    u32VWSize = (u32VWSize >= 48) ? 48 : 16;

    if (pstChnRes->stChnAttr.stVeAttr.eType == E_MI_VENC_MODTYPE_H264E)
    {
        MI_VENC_ParamH264InterPred_t stH264InterPred;

        s32Ret = MI_VENC_IMPL_GetH264InterPred(u32ChnId, &stH264InterPred);
        if (s32Ret != MI_SUCCESS)
        {
            DBG_WRN(7954, "Get H264 Inter Pred failed:%x", s32Ret);
            return s32Ret;
        }
        stH264InterPred.u32HWSize = u32HWSize;
        stH264InterPred.u32VWSize = u32VWSize;
        s32Ret = MI_VENC_IMPL_SetH264InterPred(u32ChnId, &stH264InterPred);
        if (s32Ret != MI_SUCCESS)
        {
            DBG_WRN(7962, "Set H264 Inter Pred failed:%x", s32Ret);
            return s32Ret;
        }
    }
    else
    {
        MI_VENC_ParamH265InterPred_t stH265InterPred;

        s32Ret = MI_VENC_IMPL_GetH265InterPred(u32ChnId, &stH265InterPred);
        if (s32Ret != MI_SUCCESS)
        {
            DBG_WRN(7972, "Get H265 Inter Pred failed:%x", s32Ret);
            return s32Ret;
        }
        stH265InterPred.u32HWSize = u32HWSize;
        stH265InterPred.u32VWSize = u32VWSize;
        s32Ret = MI_VENC_IMPL_SetH265InterPred(u32ChnId, &stH265InterPred);
        if (s32Ret != MI_SUCCESS)
        {
            DBG_WRN(7980, "Set H265 Inter Pred failed:%x", s32Ret);
            return s32Ret;
        }
    }

    DBG_WRN(7984, "set chn:%d Search window to (H,V):(%d,%d)\n", u32ChnId, u32HWSize, u32VWSize);

    return s32Ret;
}

static MI_S32 _MI_VENC_ProcEnableRunSh(MI_SYS_DEBUG_HANDLE_t handle, MI_U32 u32DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData)
{
    MI_S32 s32Ret = MI_SUCCESS;

    if (_MI_VENC_IsHelp(argv[1]))
    {
        handle.OnPrintOut(handle, "\nEnable to run shell scripts when hang\nparam: run_sh $is_enable $sh_path\nFor example:\nenable:echo run_sh 1 /mnt/dump_mhal_venc_status_hook.sh > /proc/mi_modules/mi_venc/mi_venc0\ndisable:echo run_sh 0 /mnt/dump_mhal_venc_status_hook.sh > /proc/mi_modules/mi_venc/mi_venc0\n");
        return s32Ret;
    }

    sscanf((char *)argv[1], "%d", &_stDbgFsInfo[u32DevId].s32EnableRunShellScriptWhenHang);
    DBG_WRN(8005, "s32EnableRunShellScriptWhenHang[%u]\n", _stDbgFsInfo[u32DevId].s32EnableRunShellScriptWhenHang);

    if (_stDbgFsInfo[u32DevId].s32EnableRunShellScriptWhenHang)
    {
        CamOsSnprintf(_stDbgFsInfo[u32DevId].szShellScriptAbsolutePath,
                      sizeof(_stDbgFsInfo[u32DevId].szShellScriptAbsolutePath), "%s", argv[2]);
        DBG_WRN(8009, "shell script absolute path[%s]\n", _stDbgFsInfo[u32DevId].szShellScriptAbsolutePath);
    }

    return s32Ret;
}

static MI_S32 _MI_VENC_ProcEnableRecover(MI_SYS_DEBUG_HANDLE_t handle, MI_U32 u32DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_S32 s32Value = 0;

    if (_MI_VENC_IsHelp(argv[1]))
    {
        handle.OnPrintOut(handle, "\nEnable to recover when hang\nparam: en_recover $is_enable\nFor example:\nenable:echo en_recover 1 > /proc/mi_modules/mi_venc/mi_venc0\ndisable:echo en_recover 0 > /proc/mi_modules/mi_venc/mi_venc0\nshow:echo en_recover 2 > /proc/mi_modules/mi_venc/mi_venc0\n");
        return s32Ret;
    }

    sscanf((char *)argv[1], "%d", &s32Value);
    if (s32Value <= 1)
    {
        _stDbgFsInfo[u32DevId].s32EnableRecover = s32Value;
    }
    DBG_WRN(8038, "s32EnableRecover[%u]\n", _stDbgFsInfo[u32DevId].s32EnableRecover);

    return s32Ret;
}

static MI_S32 _MI_VENC_ProcShowAll(MI_SYS_DEBUG_HANDLE_t handle, MI_U32 u32DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData)
{
    MI_S32 s32Ret;

    s32Ret = _MI_VENC_ProcDbgfsInt(handle, u32DevId, argc, argv, pstProcShowAll, &_stDbgFsGlobal.s32ShowAllDev, 0, 1,
                                   "param:show_all [0-1]\n\t 0:Show only requested device info.\n\t 1:Show all used device info. (with created channels)\nFor example:\necho show_all 1 > /proc/mi_modules/mi_venc/mi_venc0\n");
    return s32Ret;
}

static MI_S32 _MI_VENC_ProcFrameCnt(MI_SYS_DEBUG_HANDLE_t handle, MI_U32 u32DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData)
{
    MI_S32 s32Ret;
    MI_S32 s32ChnId = 0;
    MI_VENC_ChnRes_t *pstChnRes;

    s32Ret = _MI_VENC_ProcDbgfsInt(handle, u32DevId, argc, argv, pstProcFrameCnt, &s32ChnId, 0, VENC_MAX_CHN_NUM - 1,
                                   "show output frame countparam:frame_cnt $channel_num\nFor example:\necho frame_cnt 0 > /proc/mi_modules/mi_venc/mi_venc0\n");
    if (s32ChnId < 0 || s32ChnId >= VENC_MAX_CHN_NUM)
    {
        handle.OnPrintOut(handle, "[ERROR] u32ChnId:%d error\n", s32ChnId);
        return MI_ERR_VENC_ILLEGAL_PARAM;
    }

    pstChnRes = _MI_VENC_GetChnResHandle(s32ChnId);
    if (!pstChnRes || !pstChnRes->bCreate)
    {
        handle.OnPrintOut(handle, "[ERROR] s32ChnId:%d not created error\n", s32ChnId);
        return MI_ERR_VENC_UNEXIST;
    }

    CamOsPrintf("%d\n", pstChnRes->u32OutFrameCnt);

    return s32Ret;
}

static MI_S32 _MI_VENC_ProcShowOutInfo(MI_SYS_DEBUG_HANDLE_t handle, MI_U32 u32DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_U8 u8Argc = pstProcShowOutInfo ? pstProcShowOutInfo->u8MaxArgc : 1;
    MI_S32 s32ChnId;
    int count;
    MI_VENC_ChnRes_t *pstChnRes;

    if (argc <= u8Argc || _MI_VENC_IsHelp(argv[1]))
    {
        handle.OnPrintOut(handle, "\nshow output stream info\nparam:show_out $channel_num\nFor example:\necho show_out 0 > /proc/mi_modules/mi_venc/mi_venc0\n");
        return s32Ret;
    }

    count = sscanf((char *)argv[1], "%d", &s32ChnId);
    if (count != 1)
    {
        handle.OnPrintOut(handle, "[ERROR] dev:%d s32ChnId:%d argc:%d, argument error\n", u32DevId, s32ChnId, argc);
        return MI_ERR_VENC_ILLEGAL_PARAM;
    }
    if (s32ChnId < 0 || s32ChnId >= VENC_MAX_CHN_NUM)
    {
        handle.OnPrintOut(handle, "[ERROR] s32ChnId:%d error\n", s32ChnId);
        return MI_ERR_VENC_ILLEGAL_PARAM;
    }

    pstChnRes = _MI_VENC_GetChnResHandle(s32ChnId);
    if (!pstChnRes || !pstChnRes->bCreate)
    {
        handle.OnPrintOut(handle, "[ERROR] s32ChnId:%d not created error\n", s32ChnId);
        return MI_ERR_VENC_UNEXIST;
    }

    DBG_WRN(8130, "show chn%u output stream info\n", pstChnRes->u32ChnId);
    if (pstChnRes->hRingPoolHandle)
    {
        mi_sys_RingPool_DumpRecordInfo(pstChnRes->hRingPoolHandle);
    }

    return s32Ret;
}

static MI_S32 _MI_VENC_DebugSedInfo(MI_SYS_DEBUG_HANDLE_t handle, MI_U32 u32DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData)
{
    MI_S32 s32Ret = MI_SUCCESS;
    int count;
    MI_S32 s32ChnId = 0;
    MI_VENC_ChnRes_t *pstChnRes;

    if (_MI_VENC_IsHelp(argv[1]))
    {
        handle.OnPrintOut(handle, "\nshow the corresponding channel sed info: debug_sed  $channel_num $algorithm type $enable\nFor example:echo debug_sed  0 0 true > /proc/mi_modules/mi_venc/mi_venc0\n\nshow ive detector algorithm roi info : debug_sed  $channel_num 0 true r\n\ndisable ive detector algorithm roi info : debug_sed  $channel_num 0 false r\nFor example:echo debug_sed  0 1 true > /proc/mi_modules/mi_venc/mi_venc0\n\nshow cnn detector algorithm roi info : debug_sed  $channel_num 1 true r\n\ndisable cnn detector algorithm roi info : debug_sed  $channel_num 1 false r\nFor example:echo debug_sed  0 2 true > /proc/mi_modules/mi_venc/mi_venc0\n\nshow motion detector algorithm roi info : debug_sed  $channel_num 2 true r\n\ndisable motion detector algorithm roi info : debug_sed  $channel_num 2 false r\n");
        return s32Ret;
    }

    count = sscanf((char *)argv[1], "%d", &s32ChnId);
    if (count != 1)
    {
        handle.OnPrintOut(handle, "[ERROR] dev:%d chn:%d argc:%d, argument error\n", u32DevId, s32ChnId, argc);
        return MI_ERR_VENC_ILLEGAL_PARAM;
    }
    if (s32ChnId < 0 || s32ChnId >= VENC_MAX_CHN_NUM)
    {
        handle.OnPrintOut(handle, "[ERROR] chn:%d error\n", s32ChnId);
        return MI_ERR_VENC_ILLEGAL_PARAM;
    }

    pstChnRes = _MI_VENC_GetChnResHandle(s32ChnId);
    if (!pstChnRes || !pstChnRes->bCreate)
    {
        handle.OnPrintOut(handle, "[ERROR] chn:%d not created error\n", s32ChnId);
        return MI_ERR_VENC_UNEXIST;
    }

    sscanf((char *)argv[2], "%d", &pstChnRes->stDbgFsChnInfo.s32SedType);
    if (strncmp("true", (char *)argv[3], 4) == 0)
    {
        pstChnRes->stDbgFsChnInfo.bSedInfo = TRUE;
    }
    else
    {
        pstChnRes->stDbgFsChnInfo.bSedInfo = FALSE;
    }

    return s32Ret;
}

static MI_S32 _MI_VENC_ProcFlowStat(MI_SYS_DEBUG_HANDLE_t handle, MI_U32 u32DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_S32 s32ChnId = 0;
    MI_U8 u8Argc = pstProcFlowStat ? pstProcFlowStat->u8MaxArgc : 1;
    MI_VENC_ChnRes_t *pstChnRes;
    MI_U32 u32EnableFlowStat;

    if (argc <= u8Argc || _MI_VENC_IsHelp(argv[1]))
    {
        handle.OnPrintOut(handle, "\ncontrol channel function stat info\nparam: flow_stat $channel_num $enable\n$enable range:0->disable 1->enable\nFor example:\necho flow_stat 0 1 > /proc/mi_modules/mi_venc/mi_venc0\n");
        return s32Ret;
    }

    _MI_VENC_ProcDbgfsInt(handle, u32DevId, argc, argv, pstProcDbgGetStream, &s32ChnId, 0, VENC_MAX_CHN_NUM - 1,
                          "[0~31] [0~1][0~31]: The channel to debug.\n[0~1]:  0.disable, 1.enable");
    if (s32ChnId < 0 || s32ChnId >= VENC_MAX_CHN_NUM)
    {
        handle.OnPrintOut(handle, "[ERROR] chn:%d error\n", s32ChnId);
        return MI_ERR_VENC_ILLEGAL_PARAM;
    }

    pstChnRes = _MI_VENC_GetChnResHandle(s32ChnId);
    if (!pstChnRes || !pstChnRes->bCreate)
    {
        handle.OnPrintOut(handle, "[ERROR] chn:%d not created error\n", s32ChnId);
        return MI_ERR_VENC_UNEXIST;
    }

    s32Ret = _MI_VENC_ProcDbgfsInt(handle, u32DevId, argc, argv + 1, pstProcDbgGetStream, (MI_S32 *)&u32EnableFlowStat, 0,
                                   1, "[0~31] [0~1][0~31]: The channel to debug.\n[0~1]:  0.disable, 1.enable");
    pstChnRes->stDbgFsChnInfo.bEnableFlowStat = u32EnableFlowStat;
    DBG_WRN(8241, "chn%d set flow stat:%d\n", s32ChnId, pstChnRes->stDbgFsChnInfo.bEnableFlowStat);

    return s32Ret;
}

static MI_S32 _MI_VENC_OnHelp(MI_SYS_DEBUG_HANDLE_t handle, MI_U32 u32DevId, void *pUsrData)
{
    handle.OnPrintOut(handle, "\n====================== MI_VENC Help =====================\n");
    {
        MI_U32 i;
        MI_U8 *argv[2] = {NULL, (MI_U8 *)"-h"};

        for (i = 0; i < sizeof(_astDbgFsCmds) / sizeof(_astDbgFsCmds[0]); i++)
        {
            if (_astDbgFsCmds[i].fpExecCmd)
            {
                argv[0] = (MI_U8 *)_astDbgFsCmds[i].szName;
                handle.OnPrintOut(handle, "\n" ASCII_COLOR_YELLOW "%s" ASCII_COLOR_END " usage: ", _astDbgFsCmds[i].szName);
                _astDbgFsCmds[i].fpExecCmd(handle, u32DevId, 2, argv, pUsrData);
            }
        }
    }
    return MI_SUCCESS;
}

static MI_VENC_Dev_e _MI_VENC_MappingModType(MI_VENC_ModType_e eModType)
{
    MI_VENC_Dev_e eDevType;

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
            DBG_ERR(8306, "venc type[%u] is not support!!!\n", eModType);
            eDevType = E_MI_VENC_DEV_MAX;
            break;
    }
    return eDevType;
}

static inline const char *_MI_VENC_IMPL_ActionName(MI_VENC_CHNOPS_e eOps)
{
}

void _MI_VENC_IMPL_InitStatTimeInfo(MI_VENC_ChnRes_t *pstChnRes)
{
    MI_VENC_CHNOPS_e eOps;

    memset(pstChnRes->stDbgFsChnInfo.astContentPipeDelayInUS, 0, sizeof(pstChnRes->stDbgFsChnInfo.astContentPipeDelayInUS));
    for (eOps = E_MI_VENC_CHNOPS_GET_STREAM; eOps < E_MI_VENC_CHNOPS_MAX; eOps++)
    {
        pstChnRes->stDbgFsChnInfo.astContentPipeDelayInUS[eOps].u64MinTimeInUS = (MI_U64)-1;
    }
}

static void _MI_VENC_IMPL_UpdateStatTimeInfo(MI_VENC_StatTimeInfo_t *pstStatTimeInfo, MI_U32 u32PipelinelatencyInUS)
{
    pstStatTimeInfo->u64DiffTimeInUS = u32PipelinelatencyInUS;
    pstStatTimeInfo->u64MinTimeInUS = min(pstStatTimeInfo->u64MinTimeInUS, pstStatTimeInfo->u64DiffTimeInUS);
    pstStatTimeInfo->u64MaxTimeInUS = max(pstStatTimeInfo->u64MaxTimeInUS, pstStatTimeInfo->u64DiffTimeInUS);
    pstStatTimeInfo->u64SumTimeInUS += pstStatTimeInfo->u64DiffTimeInUS;
    pstStatTimeInfo->u64StatCnt++;
    pstStatTimeInfo->u64AvgTimeInUS = pstStatTimeInfo->u64SumTimeInUS / pstStatTimeInfo->u64StatCnt;
}

void MI_VENC_IMPL_UpdateStatTimeInfo(MI_U32 VeChn, MI_VENC_CHNOPS_e eOps, MI_U32 u32PipelinelatencyInUS)
{
    MI_VENC_ChnRes_t *pstChnRes;

    if (eOps >= E_MI_VENC_CHNOPS_MAX || VeChn >= VENC_MAX_CHN_NUM)
    {
        return;
    }

    pstChnRes = _stModRes.pastChnRes[VeChn];
    if (!pstChnRes || !pstChnRes->bCreate)
    {
        return;
    }

    CamOsTsemDown(&pstChnRes->semLock);
    _MI_VENC_IMPL_UpdateStatTimeInfo(&pstChnRes->stDbgFsChnInfo.astContentPipeDelayInUS[eOps], u32PipelinelatencyInUS);
    CamOsTsemUp(&pstChnRes->semLock);
}

static MI_S32 _MI_VENC_GetDevIdByCodecType(MI_VENC_Dev_e eDevType, MI_U32 *pu32DevId)
{
    MI_U32 i;

    for (i = 0; i < E_MI_VENC_DEV_MAX; i++)
    {
        if (eDevType == _stDevArray[_eCurrChipIdx].dev[i].eDev)
        {
            *pu32DevId = _stDevArray[_eCurrChipIdx].dev[i].u32DevId;
            return MI_SUCCESS;
        }
    }

    DBG_ERR(8383, "DevID not found, %d\n", eDevType);
    return MI_ERR_VENC_UNEXIST;
}

static inline MI_S32 _MI_VENC_RequestIrq(MI_VENC_DevRes_t *pstDevRes, MI_VENC_Dev_e eDevType)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MHAL_VENC_ParamInt_t stParamInt;

    if (_eCurrChipIdx > E_MI_SYS_CHIP_IDX_I2M && pstDevRes->u8RequestIrqCnt)
    {
        DBG_INFO(8398, "DEV:%u has called requestIrq\n", pstDevRes->u32DevId);
        return s32Ret;
    }

    MHAL_VENC_INIT_PARAM(MHAL_VENC_ParamInt_t, stParamInt, 1);
    s32Ret = MHAL_VENC_GetDevConfig(pstDevRes, eDevType, E_MHAL_VENC_HW_IRQ_NUM, &stParamInt);
    if (s32Ret != MI_SUCCESS)
    {
        DBG_ERR(8407, "Unable to config IRQ :%X\n", s32Ret);
        return s32Ret;
    }

    pstDevRes->au32IrqNum[eDevType] = stParamInt.u32Val;

    if (stParamInt.u32Val == 10000)
    {
        return s32Ret;
    }

    s32Ret = MI_VENC_RequestIrq(pstDevRes->au32IrqNum[eDevType], astMHalDevConfig[eDevType].IRQ, "VENC-ISR",
                                &pstDevRes->aeMiDevType[eDevType]);
    if (s32Ret != MI_SUCCESS)
    {
        DBG_ERR(8418, "irq:%d ret %d\n", pstDevRes->au32IrqNum[eDevType], s32Ret);
        return s32Ret;
    }

    pstDevRes->u8RequestIrqCnt++;
    return s32Ret;
}

static MS_S32 _MI_VENC_IMPL_MiSysAlloc(MHAL_VENC_INST_HANDLE hInst, MS_U8 *pu8MMAHeapName, MS_U8 *pu8Name, MS_U32 u32Size, MS_PHYADDR *phyAddr)
{
    MS_S32 ret;
    MI_VENC_DevId_e eDevId = E_MI_VENC_DEV_ID_H26x;
    MI_S32 s32ChnId;

    MI_VENC_BUG_ON(8436, NULL == phyAddr || (u32Size == 0));

    s32ChnId = _MI_VENC_IMPL_FindChnByInstHandle(eDevId, hInst);
    if (pu8MMAHeapName)
    {
        ret = mi_sys_MMA_Alloc(pu8MMAHeapName, pu8Name, u32Size, phyAddr);
    }
    else
    {
        ret = mi_sys_PrivateDevChnHeapAlloc(E_MI_MODULE_ID_VENC, 0, s32ChnId, pu8Name, u32Size, phyAddr, FALSE);
    }
    return ret;
}

static MS_S32 _MI_VENC_IMPL_MiSysFree(MHAL_VENC_INST_HANDLE hInst, MS_PHYADDR phyAddr)
{
    MI_VENC_DevId_e eDevId = E_MI_VENC_DEV_ID_H26x;
    MI_S32 s32ChnId;

    s32ChnId = _MI_VENC_IMPL_FindChnByInstHandle(eDevId, hInst);
    return mi_sys_PrivateDevChnHeapFree(E_MI_MODULE_ID_VENC, 0, s32ChnId, phyAddr);
}

static void *_MI_VENC_IMPL_MiSysMap(MS_PHYADDR u64PhyAddr, MS_U32 u32Size, MS_BOOL bCache)
{
    return mi_sys_Vmap(u64PhyAddr, u32Size, bCache);
}

static void _MI_VENC_IMPL_MiSysUnMap(void *pVirtAddr)
{
    MI_VENC_BUG_ON(8468, NULL == pVirtAddr);
    mi_sys_UnVmap(pVirtAddr);
}

static MS_S32 _MI_VENC_IMPL_MiSysVFlushInvCache(void *pVirtAddr, MI_U32 u32Size)
{
    MI_VENC_BUG_ON(8474, NULL == pVirtAddr);
    return mi_sys_VFlushInvCache(pVirtAddr, u32Size);
}

static MS_S32 _MI_VENC_IMPL_MiSysGetModuleMMaHeapName(MS_U8 *pu8MmaHeapName, MS_U32 u32BufferSize, MHAL_VENC_HEAP_TYPE_e eHeapType)
{
    MS_S32 ret;
    MI_ModuleId_e eModId = E_MI_MODULE_ID_VENC;

    ret = mi_sys_GetModuleMMaHeapName(eModId, pu8MmaHeapName, u32BufferSize);
    return ret;
}

static MS_S32 _MI_VENC_IMPL_MiSysSetMiuProtectMMa(MS_U8 *pu8MmaHeapName, MS_U32 *pu32ProtectId, MS_U32 u32ClientIdNum, MS_BOOL bEnable)
{
    return mi_sys_setMiuProtectMMa(pu8MmaHeapName, pu32ProtectId, u32ClientIdNum, bEnable);
}

static MI_S32 _MI_VENC_CreateMiDevice(MI_U32 u32DevId, MI_VENC_Dev_e eDevType)
{
    extern struct proc_dir_entry *MI_DEVICE_GetSelfDir(void);
    extern struct proc_dir_entry *MI_COMMON_RealGetSelfDir(struct proc_dir_entry *proc_dir_entry);
    MI_S32 s32Ret = MI_SUCCESS;
    mi_sys_ModuleDevInfo_t stModInfo;
    mi_sys_ModuleDevProcfsOps_t stModuleProcfsOps;
    MI_VENC_DevRes_t *pstDevRes = _stModRes.astDevRes + u32DevId;
    MI_VENC_DevPassRes_t *pstDevPassRes = &pstDevRes->stDevPassRes;
    MI_BOOL bMmuMma = FALSE;
    MI_U32 u32MaxTask;

    if (pstDevRes->bInit)
    {
        DBG_WRN(8511, "mi device:%u has been inited\n", pstDevRes->u32DevId);
        return MI_SUCCESS;
    }

    memset(pstDevRes, 0, sizeof(MI_VENC_DevRes_t));
    pstDevRes->u32DevId = u32DevId;
    pstDevRes->aeMiDevType[eDevType] = eDevType;
    pstDevRes->apstDrv[eDevType] = astMHalDevConfig[eDevType].pstDrv;

    MHAL_VENC_INIT_PARAM(MHAL_VENC_DevSupport_t, pstDevRes->stDevSupport, 1);
    s32Ret = MHAL_VENC_GetDevConfig(pstDevRes, eDevType, E_MHAL_VENC_DEV_SUPPORT, &pstDevRes->stDevSupport);
    if (s32Ret != MI_SUCCESS)
    {
        DBG_ERR(8523, "Unable to get dev config for dev support\n");
        return MI_ERR_VENC_NOT_CONFIG;
    }
    if (!pstDevRes->stDevSupport.bSupport)
    {
        DBG_WRN(8529, "dev:%u eDevType:%u not support\n", u32DevId, eDevType);
        return MI_ERR_VENC_NOT_SUPPORT;
    }

    pstDevPassRes->u8PassId = 0;
    pstDevPassRes->stDevPassOpsInfo.OnPreProcessInputTask = _MI_VENC_OnPreProcessInputTask;
    pstDevPassRes->stDevPassOpsInfo.EnqueueInputTask = _MI_VENC_EnqueueInputTask;
    pstDevPassRes->stDevPassOpsInfo.BarrierInputTask = _MI_VENC_BarrierInputTask;
    pstDevPassRes->stDevPassOpsInfo.CheckInputTaskStatus = _MI_VENC_CheckInputTaskStatus;
    pstDevPassRes->stDevPassOpsInfo.DequeueInputTask = _MI_VENC_DequeueInputTask;
    pstDevPassRes->stDevPassOpsInfo.CheckOutputTaskStatus = _MI_VENC_CheckOutputTaskStatus;
    pstDevPassRes->stDevPassOpsInfo.DequeueOutputTask = _MI_VENC_DequeueOutputTask;
    pstDevPassRes->stDevPassOpsInfo.OnGetInputPortBindCapability = _MI_VENC_OnGetInputPortBindCapability;
    pstDevPassRes->stDevPassOpsInfo.OnGetOutputPortBindCapability = _MI_VENC_OnGetOutputPortBindCapability;
    pstDevPassRes->stDevPassOpsInfo.NeedIndividualWorkThread = _MI_VENC_NeedIndividualWorkThread;
    pstDevPassRes->stDevPassOpsInfo.OnBindInputPort = _MI_VENC_OnBindInputPort;
    pstDevPassRes->stDevPassOpsInfo.OnUnBindInputPort = _MI_VENC_OnUnBindInputPort;
    pstDevPassRes->stDevPassOpsInfo.OnBindOutputPort = _MI_VENC_OnBindOutputPort;
    pstDevPassRes->stDevPassOpsInfo.OnUnBindOutputPort = _MI_VENC_OnUnBindOutputPort;
    pstDevPassRes->stDevPassOpsInfo.OnInputPortFrcChanged = _MI_VENC_OnInputPortFrcChanged;

    u32MaxTask = (u32DevId == E_MI_VENC_DEV_ID_H26x) ? max_h26x_task : max_jpe_task;
    if (u32MaxTask < 1 || u32MaxTask > 4)
    {
        DBG_WRN(8559, "module param max_xxx_task:(%d) should be [1,4], set to 1 as default\n", u32MaxTask);
        u32MaxTask = 1;
    }

    MHAL_VENC_INIT_PARAM(MHAL_VENC_EXTRA_CAPABILITY_t, pstDevRes->astExtraCaps[eDevType], 2);
    s32Ret = MHAL_VENC_GetDevConfig(pstDevRes, eDevType, E_MHAL_VENC_EXTRA_CAPABILITY, &pstDevRes->astExtraCaps[eDevType]);
    if (s32Ret != MI_SUCCESS)
    {
        DBG_ERR(8569, "Unable to get extra capabilities. s32Ret=%d\n", s32Ret);
        return s32Ret;
    }

    if (!pstDevRes->astExtraCaps[eDevType].bParallelChannelInqueue)
    {
        pstDevPassRes->stDevPassOpsInfo.force_accept_multi_inputtsk_count =
            min(u32MaxTask, (MI_U32)pstDevRes->astExtraCaps[eDevType].u8MaxCountPerChn);
    }
    else
    {
        pstDevPassRes->stDevPassOpsInfo.force_accept_multi_inputtsk_count = u32MaxTask;
    }

    if (u32DevId == E_MI_VENC_DEV_ID_H26x && _eCurrChipIdx > E_MI_SYS_CHIP_IDX_I2M)
    {
        pstDevPassRes->stDevPassOpsInfo.reject_cmdq = TRUE;
    }

    if (!pstDevPassRes->stDevPassOpsInfo.reject_cmdq)
    {
        MHAL_VENC_INIT_PARAM(MHAL_VENC_ParamInt_t, pstDevRes->stParamIntCmdqBufSize, 1);
        s32Ret = MHAL_VENC_GetDevConfig(pstDevRes, eDevType, E_MHAL_VENC_HW_CMDQ_BUF_LEN, &pstDevRes->stParamIntCmdqBufSize);
        if (s32Ret != MI_SUCCESS)
        {
            DBG_ERR(8601, "Unable to get cmdq buffer size err:0x%x\n", s32Ret);
            return MI_ERR_VENC_NOT_CONFIG;
        }
        pstDevPassRes->stDevPassOpsInfo.u32CmdqBufSize = pstDevRes->stParamIntCmdqBufSize.u32Val;
    }

    pstDevPassRes->stDevPassOpsInfo.u16InputTaskTimeoutMS = 500;
    pstDevPassRes->pstDevRes = pstDevRes;

    memset(&stModInfo, 0, sizeof(mi_sys_ModuleDevInfo_t));
    stModInfo.eModuleId = E_MI_MODULE_ID_VENC;
    stModInfo.u32DevId = u32DevId;
    stModInfo.u32DevChnNum = VENC_MAX_CHN_NUM;
    stModInfo.u32DevPassNum = 1;
    stModInfo.u32DevInputPortNum = 1;
    stModInfo.u32DevOutputPortNum = 0;
    stModInfo.u32ThreadPriority = thread_priority;
    mi_sys_IsMmuMma(&bMmuMma);
    if (bMmuMma && u32DevId == E_MI_VENC_DEV_ID_JPEG)
        stModInfo.bEnableMmu = TRUE;
    memcpy(&stModInfo.astDevPassOps[0], &pstDevPassRes->stDevPassOpsInfo, sizeof(mi_sys_DevPassOpsInfo_t));

    stModuleProcfsOps.OnDumpDevAttr = _MI_VENC_OnDumpDevAttr;
    stModuleProcfsOps.OnDumpChannelAttr = _MI_VENC_OnDumpChannelAttr;
    stModuleProcfsOps.OnDumpInputPortAttr = _MI_VENC_OnDumpInputPortAttr;
    stModuleProcfsOps.OnDumpOutPortAttr = _MI_VENC_OnDumpOutPortAttr;
    stModuleProcfsOps.OnHelp = _MI_VENC_OnHelp;

    pstDevRes->hMiDev = mi_sys_RegisterDev(&stModInfo, pstDevRes, &stModuleProcfsOps, MI_COMMON_RealGetSelfDir(MI_DEVICE_GetSelfDir()));
    if (!pstDevRes->hMiDev)
    {
        DBG_ERR(8648, "Fail to register dev[%d].", u32DevId);
        return MI_ERR_VENC_NOT_CONFIG;
    }

    pstDevRes->u32MaxChnNum = ARRAY_SIZE(pstDevRes->pastChnRes);
    pstDevRes->u32ChnIdInJpegImi = (MI_U32)-1;
    pstDevRes->u8MaxTaskCnt = pstDevPassRes->stDevPassOpsInfo.force_accept_multi_inputtsk_count;
    CamOsAtomicSet(&pstDevRes->stAtomTaskCnt, 0);
    mi_venc_InitSw(&pstDevRes->stFps, 30, 0, _MI_VENC_ReportDevFps, pstDevRes);
    mi_venc_InitSw(&pstDevRes->stUtil, 50, 0, _MI_VENC_ReportDevUtil, pstDevRes);
    CamOsTsemInit(&pstDevRes->semLock, 1);
    CamOsConditionInit(&pstDevRes->MITimeoutWaitqueue);
    CAM_OS_INIT_LIST_HEAD(&pstDevRes->list_head_task_info_of_device);
    pstDevRes->bInit = TRUE;
    pstDevRes->bStart = TRUE;
    DBG_EXIT(8666, "");

    return s32Ret;
}

static MI_S32 _MI_VENC_CreateMhalDevice(MI_U32 u32DevId, MI_VENC_Dev_e eDevType)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_VENC_DevRes_t *pstDevRes = _stModRes.astDevRes + u32DevId;
    MHAL_VENC_DEV_HANDLE hHalDev = NULL;

    if (!pstDevRes->stDevSupport.bSupport)
    {
        return MI_ERR_VENC_NOT_SUPPORT;
    }

    if (!pstDevRes->bInit)
    {
        DBG_INFO(8685, "mi device:%u has not been inited\n", u32DevId);
        return MI_ERR_VENC_NOT_CONFIG;
    }

    pstDevRes->aeMiDevType[eDevType] = eDevType;
    pstDevRes->apstDrv[eDevType] = astMHalDevConfig[eDevType].pstDrv;

    MHAL_VENC_INIT_PARAM(MHAL_VENC_ResolutionAlign_t, pstDevRes->astAlign[eDevType], 2);
    s32Ret = MHAL_VENC_GetDevConfig(pstDevRes, eDevType, E_MHAL_VENC_HW_RESOLUTION_ALIGN, &pstDevRes->astAlign[eDevType]);
    if (s32Ret != MI_SUCCESS)
    {
        DBG_ERR(8695, "Unable to config alignment.\n");
        return MI_ERR_VENC_NOT_CONFIG;
    }

    MHAL_VENC_INIT_PARAM(MHAL_VENC_ResolutionSpec_t, pstDevRes->astSpec[eDevType], 1);
    s32Ret = MHAL_VENC_GetDevConfig(pstDevRes, eDevType, E_MHAL_VENC_HW_RESOLUTION_SPEC, &pstDevRes->astSpec[eDevType]);
    if (s32Ret != MI_SUCCESS)
    {
        DBG_ERR(8703, "Unable to config Spec.\n");
        return MI_ERR_VENC_NOT_CONFIG;
    }

    if (_MI_VENC_GetMaxAlignWidth(max_width, eDevType) < pstDevRes->astSpec[eDevType].u32MinWidth
        || _MI_VENC_GetMaxAlignHeight(max_height, eDevType) < pstDevRes->astSpec[eDevType].u32MinHeight)
    {
        DBG_ERR(8727, "max_width:%u or max_height:%u is lower than device min_width:%u or min_height:%u\n",
                _MI_VENC_GetMaxAlignWidth(max_width, eDevType), _MI_VENC_GetMaxAlignHeight(max_height, eDevType),
                pstDevRes->astSpec[eDevType].u32MinWidth, pstDevRes->astSpec[eDevType].u32MinHeight);
        return MI_ERR_VENC_ILLEGAL_PARAM;
    }

    if (_MI_VENC_GetMaxAlignWidth(max_width, eDevType) > pstDevRes->astSpec[eDevType].u32MaxWidth
        || _MI_VENC_GetMaxAlignWidth(max_width, eDevType) * _MI_VENC_GetMaxAlignHeight(max_height, eDevType)
               > pstDevRes->astSpec[eDevType].u32MaxPixel)
    {
        DBG_ERR(8737, "max_width:%u x max_height:%u is higer than max_pixel:%u\n",
                _MI_VENC_GetMaxAlignWidth(max_width, eDevType), _MI_VENC_GetMaxAlignHeight(max_height, eDevType),
                pstDevRes->astSpec[eDevType].u32MaxPixel);
        return MI_ERR_VENC_ILLEGAL_PARAM;
    }

    if (_eCurrChipIdx > E_MI_SYS_CHIP_IDX_I2M && u32DevId == E_MI_VENC_DEV_ID_H26x
        && !pstDevRes->ahHalDev[E_MI_VENC_DEV_H264] && !pstDevRes->ahHalDev[E_MI_VENC_DEV_H265])
    {
        MHAL_VENC_Resoluton_t stMHalResolution;
        MHAL_VENC_MMA_CB_t stMmaCB;

        stMmaCB.AllocMma = _MI_VENC_IMPL_MiSysAlloc;
        stMmaCB.FreeMma = _MI_VENC_IMPL_MiSysFree;
        stMmaCB.Map = _MI_VENC_IMPL_MiSysMap;
        stMmaCB.Unmap = _MI_VENC_IMPL_MiSysUnMap;
        stMmaCB.Flush = _MI_VENC_IMPL_MiSysVFlushInvCache;
        stMmaCB.GetMMaHeapName = _MI_VENC_IMPL_MiSysGetModuleMMaHeapName;
        stMmaCB.SetMiuProtectMMa = _MI_VENC_IMPL_MiSysSetMiuProtectMMa;
        s32Ret = MHAL_VENC_SetDevConfig(pstDevRes, eDevType, E_MHAL_VENC_MMA_CB, &stMmaCB);
        if (s32Ret != MI_SUCCESS)
        {
            DBG_ERR(8759, "Unable to config memory callback.\n");
            return MI_ERR_VENC_NOT_CONFIG;
        }

        MHAL_VENC_INIT_PARAM(MHAL_VENC_Resoluton_t, stMHalResolution, 1);
        stMHalResolution.u32Width = _MI_VENC_GetMaxAlignWidth(max_width, eDevType);
        stMHalResolution.u32Height = _MI_VENC_GetMaxAlignHeight(max_height, eDevType);
        s32Ret = MHAL_VENC_SetDevConfig(pstDevRes, eDevType, E_MHAL_VENC_MAX_ENCODE_RESOLUTION, &stMHalResolution);
        if (s32Ret != MI_SUCCESS)
        {
            DBG_ERR(8770, "Unable to set max resolution\n");
            return MI_ERR_VENC_NOT_CONFIG;
        }

        s32Ret = MHAL_VENC_SetDevConfig(pstDevRes, eDevType, E_MHAL_VENC_SET_FW_PATH, fw_path);
        if (s32Ret != MI_SUCCESS)
        {
            DBG_ERR(8777, "Unable to set fw path\n");
            return MI_ERR_VENC_NOT_CONFIG;
        }
    }

    s32Ret = MHAL_VENC_CreateDevice(pstDevRes, eDevType, &hHalDev);
    if (s32Ret != MI_SUCCESS)
    {
        DBG_ERR(8785, "Invalid DEVID %d. Unable to Create Device :%X\n", eDevType, s32Ret);
        return MI_ERR_VENC_INVALID_DEVID;
    }
    pstDevRes->ahHalDev[eDevType] = hHalDev;

    MHAL_VENC_INIT_PARAM(MHAL_VENC_EXTRA_CAPABILITY_t, pstDevRes->astExtraCaps[eDevType], 2);
    s32Ret = MHAL_VENC_GetDevConfig(pstDevRes, eDevType, E_MHAL_VENC_EXTRA_CAPABILITY, &pstDevRes->astExtraCaps[eDevType]);
    if (s32Ret != MI_SUCCESS)
    {
        DBG_ERR(8794, "Unable to get extra capabilities.\n");
        goto EXIT;
    }

    if (eDevType != E_MI_VENC_DEV_JPEG)
    {
        MHAL_VENC_INIT_PARAM(MHAL_VENC_DEV_SW_SPEC_t, pstDevRes->astSWSpec[eDevType], 1);
        s32Ret = MHAL_VENC_GetDevConfig(pstDevRes, eDevType, E_MHAL_VENC_DEV_SW_SPEC, &pstDevRes->astSWSpec[eDevType]);
        if (s32Ret != MI_SUCCESS)
        {
            DBG_ERR(8804, "Unable to get Software Spec.\n");
            goto EXIT;
        }
    }

    _MI_VENC_RequestIrq(pstDevRes, eDevType);
    DBG_EXIT(8811, "");

    return MI_SUCCESS;

EXIT:
    if (pstDevRes->ahHalDev[eDevType])
    {
        s32Ret = MHAL_VENC_DestroyDevice(pstDevRes, eDevType);
        if (s32Ret != MI_SUCCESS)
            DBG_ERR(8820, "Unable to destroy device type:%d %X\n", eDevType, s32Ret);
        pstDevRes->ahHalDev[eDevType] = NULL;
    }
    return MI_ERR_VENC_NOT_CONFIG;
}

static inline MI_S32 _MI_VENC_CreateDevice(void)
{
    MI_S32 s32Ret = MI_SUCCESS;
    int i;

    for (i = 0; i < 3; i++)
    {
        if (_stDevArray[_eCurrChipIdx].dev[i].eDev == E_MI_VENC_DEV_MAX)
            break;
        MI_COMMON_Print("Create mi dev%u\n", _stDevArray[_eCurrChipIdx].dev[i].u32DevId);
        s32Ret = _MI_VENC_CreateMiDevice(_stDevArray[_eCurrChipIdx].dev[i].u32DevId, _stDevArray[_eCurrChipIdx].dev[i].eDev);
        if (s32Ret != MI_ERR_VENC_NOT_SUPPORT && s32Ret != MI_SUCCESS)
        {
            DBG_ERR(8846, "Unable to Create mi DEV%d.\n", _stDevArray[_eCurrChipIdx].dev[i].u32DevId);
            return MI_ERR_VENC_NOT_CONFIG;
        }
    }

    for (i = 0; i < 3; i++)
    {
        if (_stDevArray[_eCurrChipIdx].dev[i].eDev == E_MI_VENC_DEV_MAX)
            break;
        MI_COMMON_Print("Create mhal DEV%d.\n", _stDevArray[_eCurrChipIdx].dev[i].eDev);
        s32Ret = _MI_VENC_CreateMhalDevice(_stDevArray[_eCurrChipIdx].dev[i].u32DevId, _stDevArray[_eCurrChipIdx].dev[i].eDev);
        if (s32Ret != MI_ERR_VENC_NOT_SUPPORT && s32Ret != MI_SUCCESS)
        {
            DBG_ERR(8864, "Unable to Create mhal DEV%d.\n", _stDevArray[_eCurrChipIdx].dev[i].eDev);
            return MI_ERR_VENC_NOT_CONFIG;
        }
    }

    return s32Ret;
}

static inline void _MI_VENC_IMPL_InitModRes(void)
{
    memset(&_stModRes, 0, sizeof(MI_VENC_ModRes_t));
}

void MI_VENC_IMPL_Init(void)
{
    MI_U32 i;
    char *chipName;
    MI_BOOL bFoundChip = FALSE;

    mi_sys_RecodeTimeStamp(8887, "MI_VENC_IMPL_Init");
    if (_stModRes.bInit)
    {
        DBG_INFO(8890, "Already Initialized.\n");
        return;
    }

    _MI_VENC_IMPL_InitModRes();
    chipName = Chip_Get_Platform_Name();
    for (i = 0; i < E_MI_SYS_CHIP_IDX_MAX; i++)
    {
        if (!strncasecmp(_stDevArray[i].szName, chipName, max(strlen(_stDevArray[i].szName), strlen(chipName))))
        {
            _eCurrChipIdx = i;
            bFoundChip = TRUE;
            break;
        }
    }
    if (!bFoundChip)
    {
        DBG_ERR(8908, "This platform is not support, %s\n", chipName);
        return;
    }

    _stModRes.bInit = TRUE;
}

static inline MI_S32 _MI_VENC_StopMiDevice(MI_U32 u32DevId)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_VENC_DevRes_t *pstDevRes = _stModRes.astDevRes + u32DevId;
    int i;
    int retry = 5;
    MI_BOOL bAllClear;

    if (!pstDevRes->bStart)
        return MI_SUCCESS;

    while (--retry)
    {
        bAllClear = TRUE;
        for (i = 0; i < pstDevRes->u32MaxChnNum; i++)
        {
            MI_VENC_ChnRes_t *pstChnRes = pstDevRes->pastChnRes[i];
            MI_U32 u32ChnId;

            if (!pstChnRes)
                continue;
            u32ChnId = pstChnRes->u32ChnId;
            DBG_KMSG(8939, "pstChnRes:0x%p i:%u u32ChnId:%u\n", pstChnRes, i, u32ChnId);
            if (pstChnRes->bStart)
            {
                DBG_WRN(8942, "CH%d is still running!\n", u32ChnId);
                s32Ret = MI_VENC_IMPL_StopRecvPic(u32ChnId);
                if (s32Ret != MI_SUCCESS)
                {
                    DBG_ERR(8946, "Unable to stop ch%d\n", u32ChnId);
                    bAllClear = FALSE;
                }
            }
            if (pstChnRes->bCreate)
            {
                DBG_WRN(8952, "CH%d is still created!\n", u32ChnId);
                s32Ret = MI_VENC_IMPL_DestroyChn(u32ChnId);
                if (s32Ret != MI_SUCCESS)
                {
                    DBG_ERR(8956, "Unable to destroy ch%d\n", u32ChnId);
                    bAllClear = FALSE;
                }
            }
        }
        if (bAllClear)
            break;
        DBG_ERR(8966, "Sleep 1000\n");
        CamOsMsSleep(1000);
    }
    pstDevRes->bStart = FALSE;

    return s32Ret;
}

static inline MI_S32 _MI_VENC_DestroyMiDevice(MI_U32 u32DevId)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_VENC_DevRes_t *pstDevRes = _stModRes.astDevRes + u32DevId;

    if (pstDevRes->bInit)
    {
        CamOsTsemDeinit(&pstDevRes->semLock);
        s32Ret = mi_sys_UnRegisterDev(pstDevRes->hMiDev);
        if (s32Ret != MI_SUCCESS)
        {
            DBG_ERR(8991, "mi_sys_UnRegisterDev :d%d %X\n", u32DevId, s32Ret);
            return s32Ret;
        }
    }
    pstDevRes->bInit = FALSE;

    return s32Ret;
}

static inline MI_S32 _MI_VENC_DestroyMhalDevice(MI_U32 u32DevId, MI_VENC_Dev_e eDevType)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_VENC_DevRes_t *pstDevRes = _stModRes.astDevRes + u32DevId;

    if (pstDevRes->au32IrqNum[eDevType] && pstDevRes->au32IrqNum[eDevType] != 10000)
    {
        MI_VENC_FreeIrq(pstDevRes->au32IrqNum[eDevType], &pstDevRes->aeMiDevType[eDevType]);
        pstDevRes->au32IrqNum[eDevType] = 0;
        pstDevRes->u8RequestIrqCnt--;
    }

    if (pstDevRes->ahHalDev[eDevType])
    {
        s32Ret = MHAL_VENC_DestroyDevice(pstDevRes, eDevType);
        if (s32Ret != MI_SUCCESS)
            DBG_ERR(9020, "Unable to destroy device type:d%d %X\n", eDevType, s32Ret);
        pstDevRes->ahHalDev[eDevType] = NULL;
    }

    return s32Ret;
}

static MI_S32 _MI_VENC_DestroyDevice(void)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_U8 i;

    for (i = 0; i < 3; i++)
    {
        if (_stDevArray[_eCurrChipIdx].dev[i].eDev == E_MI_VENC_DEV_MAX)
            break;
        s32Ret = _MI_VENC_StopMiDevice(_stDevArray[_eCurrChipIdx].dev[i].u32DevId);
        if (s32Ret != MI_SUCCESS)
        {
            DBG_ERR(9040, "Unable to stop mi DEV%d.\n", _stDevArray[_eCurrChipIdx].dev[i].u32DevId);
            return MI_ERR_VENC_NOT_CONFIG;
        }
    }

    for (i = 0; i < 3; i++)
    {
        if (_stDevArray[_eCurrChipIdx].dev[i].eDev == E_MI_VENC_DEV_MAX)
            break;
        s32Ret = _MI_VENC_DestroyMhalDevice(_stDevArray[_eCurrChipIdx].dev[i].u32DevId, _stDevArray[_eCurrChipIdx].dev[i].eDev);
        if (s32Ret != MI_SUCCESS)
        {
            DBG_ERR(9052, "Unable to destroy mhal DEV%d.\n", _stDevArray[_eCurrChipIdx].dev[i].eDev);
            return MI_ERR_VENC_NOT_CONFIG;
        }
    }

    for (i = 0; i < 3; i++)
    {
        if (_stDevArray[_eCurrChipIdx].dev[i].eDev == E_MI_VENC_DEV_MAX)
            break;
        s32Ret = _MI_VENC_DestroyMiDevice(_stDevArray[_eCurrChipIdx].dev[i].u32DevId);
        if (s32Ret != MI_SUCCESS)
        {
            DBG_ERR(9064, "Unable to destroy mi DEV%d.\n", _stDevArray[_eCurrChipIdx].dev[i].u32DevId);
            return MI_ERR_VENC_NOT_CONFIG;
        }
    }

    return MI_SUCCESS;
}

void MI_VENC_IMPL_DeInit(void)
{
    MI_U8 i;

    DBG_ENTER(9075, "");
    _stModRes.bQuit = TRUE;
    MI_VENC_IMPL_DeInitDev();
    _stModRes.bQuit = FALSE;
    for (i = 0; i < VENC_MAX_CHN_NUM; i++)
    {
        if (_stModRes.pastChnRes[i])
        {
            _MI_VENC_DetachPollFile(_stModRes.pastChnRes[i]);
            _MI_VENC_DeInitChnOsRes(i);
            CamOsMemRelease(_stModRes.pastChnRes[i]);
            _stModRes.pastChnRes[i] = NULL;
        }
    }
    _stModRes.bInit = FALSE;
    DBG_EXIT(9088, "");
}

MS_S32 MHAL_VENC_CreateDevice(MI_VENC_DevRes_t *pstDevRes, MI_VENC_Dev_e eDevType, MHAL_VENC_DEV_HANDLE *phDev)
{
    MI_S32 s32Ret = MI_SUCCESS;

    if (!pstDevRes)
    {
        DBG_ERR(9100, "Input Null Ptr\n");
        return MI_ERR_VENC_NULL_PTR;
    }
    if (eDevType >= E_MI_VENC_DEV_MAX)
    {
        DBG_ERR(9106, "Unsupported device type:%d\n", eDevType);
        return MI_ERR_VENC_NOT_SUPPORT;
    }

    if (pstDevRes->apstDrv[eDevType]->CreateDevice)
        s32Ret = pstDevRes->apstDrv[eDevType]->CreateDevice(astMHalDevConfig[eDevType].u8CoreId, phDev);

    return s32Ret;
}

MS_S32 MHAL_VENC_DestroyDevice(MI_VENC_DevRes_t *pstDevRes, MI_VENC_Dev_e eDevType)
{
    MI_S32 s32Ret = MI_SUCCESS;

    if (eDevType >= E_MI_VENC_DEV_MAX)
    {
        DBG_ERR(9137, "Dev type error.\n");
        return MI_ERR_VENC_ILLEGAL_PARAM;
    }
    if (!pstDevRes || !pstDevRes->apstDrv[eDevType])
    {
        DBG_ERR(9142, "Input Null Ptr\n");
        return MI_ERR_VENC_NULL_PTR;
    }

    if (pstDevRes->apstDrv[eDevType]->DestroyDevice)
        s32Ret = pstDevRes->apstDrv[eDevType]->DestroyDevice(pstDevRes->ahHalDev[eDevType]);

    pstDevRes->aeMiDevType[eDevType] = E_MI_VENC_DEV_MAX;
    pstDevRes->ahHalDev[eDevType] = NULL;
    pstDevRes->apstDrv[eDevType] = NULL;

    return s32Ret;
}

MS_S32 MHAL_VENC_SetDevConfig(MI_VENC_DevRes_t *pstDevRes, MI_VENC_Dev_e eDevType, MHAL_VENC_IDX eIdx, MHAL_VENC_Param_t *pstParam)
{
    MI_S32 s32Ret = MI_SUCCESS;

    if (eDevType >= E_MI_VENC_DEV_MAX)
    {
        DBG_ERR(9173, "Dev type error.\n");
        return MI_ERR_VENC_ILLEGAL_PARAM;
    }
    if (!pstDevRes || !pstDevRes->apstDrv[eDevType] || !pstParam)
    {
        DBG_ERR(9178, "Input Null Ptr\n");
        return MI_ERR_VENC_NULL_PTR;
    }

    if (pstDevRes->apstDrv[eDevType]->SetDevConfig)
        s32Ret = pstDevRes->apstDrv[eDevType]->SetDevConfig(pstDevRes->ahHalDev[eDevType], eIdx, pstParam);

    return s32Ret;
}

MS_S32 MHAL_VENC_GetDevConfig(MI_VENC_DevRes_t *pstDevRes, MI_VENC_Dev_e eDevType, MHAL_VENC_IDX eIdx, MHAL_VENC_Param_t *pstParam)
{
    MI_S32 s32Ret = MI_SUCCESS;

    if (eDevType >= E_MI_VENC_DEV_MAX)
    {
        DBG_ERR(9197, "Dev type error.\n");
        return MI_ERR_VENC_ILLEGAL_PARAM;
    }
    if (!pstDevRes || !pstDevRes->apstDrv[eDevType] || !pstParam)
    {
        DBG_ERR(9202, "Input Null Ptr\n");
        return MI_ERR_VENC_NULL_PTR;
    }

    if (pstDevRes->apstDrv[eDevType]->GetDevConfig)
        s32Ret = pstDevRes->apstDrv[eDevType]->GetDevConfig(pstDevRes->ahHalDev[eDevType], eIdx, pstParam);

    return s32Ret;
}

MS_S32 MHAL_VENC_CreateInstance(MI_VENC_DevRes_t *pstDevRes, MI_VENC_Dev_e eDevType, MHAL_VENC_INST_HANDLE *phInst)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MHAL_VENC_Drv_t *pstDrv;
    MHAL_VENC_DEV_HANDLE hDev;

    if (!pstDevRes || !phInst)
    {
        DBG_ERR(9222, "Input Null Ptr\n");
        return MI_ERR_VENC_NULL_PTR;
    }
    if (eDevType >= E_MI_VENC_DEV_MAX)
    {
        DBG_ERR(9227, "invalid DevType:%d\n", eDevType);
        return MI_ERR_VENC_ILLEGAL_PARAM;
    }
    if (*phInst)
    {
        DBG_ERR(9232, "MHAL driver channel has already initialized.\n");
        return MI_ERR_VENC_INVALID_CHNID;
    }

    pstDrv = pstDevRes->apstDrv[eDevType];
    hDev = pstDevRes->ahHalDev[eDevType];
    if (!pstDrv || !hDev)
    {
        DBG_ERR(9241, "Dev:%d has not init\n", eDevType);
        return MI_ERR_VENC_NULL_PTR;
    }

    if (pstDrv->CreateInstance)
    {
        s32Ret = pstDrv->CreateInstance(hDev, phInst);
        if (s32Ret != MI_SUCCESS)
        {
            DBG_ERR(9250, "CreateInstance failed:%x\n", s32Ret);
            return s32Ret;
        }
    }
    if (!*phInst)
    {
        DBG_ERR(9257, "No Instance Ptr\n");
        return MI_ERR_VENC_NULL_PTR;
    }

    return s32Ret;
}

MS_S32 MHAL_VENC_DestroyInstance(MI_VENC_ChnRes_t *pstChnRes)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MHAL_VENC_Drv_t *pstDrv;
    MI_VENC_Dev_e eDevType;

    if (!pstChnRes || !pstChnRes->pstDevRes)
    {
        DBG_ERR(9272, "Input Null Ptr\n");
        return MI_ERR_VENC_NULL_PTR;
    }
    eDevType = pstChnRes->eDevType;
    if (eDevType >= E_MI_VENC_DEV_MAX)
    {
        DBG_ERR(9278, "Dev type error.\n");
        return MI_ERR_VENC_ILLEGAL_PARAM;
    }
    if (!pstChnRes->pstDevRes->apstDrv[eDevType])
    {
        DBG_ERR(9284, "Input Null Ptr\n");
        return MI_ERR_VENC_NULL_PTR;
    }
    pstDrv = pstChnRes->pstDevRes->apstDrv[eDevType];

    if (pstChnRes->hInst && pstDrv->DestroyInstance)
    {
        s32Ret = pstDrv->DestroyInstance(pstChnRes->hInst);
        pstChnRes->hInst = NULL;
    }

    return s32Ret;
}

MS_S32 MHAL_VENC_QueryBufSize(MI_VENC_ChnRes_t *pstChnRes, MHAL_VENC_InternalBuf_t *pstSize)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MHAL_VENC_Drv_t *pstDrv;
    MI_VENC_Dev_e eDevType;

    if (!pstChnRes || !pstChnRes->pstDevRes || !pstSize)
    {
        DBG_ERR(9310, "Null Pointer.\n");
        return MI_ERR_VENC_NULL_PTR;
    }
    eDevType = pstChnRes->eDevType;
    if (eDevType >= E_MI_VENC_DEV_MAX)
    {
        DBG_ERR(9317, "Dev type error.\n");
        return MI_ERR_VENC_ILLEGAL_PARAM;
    }
    if (!pstChnRes->pstDevRes->apstDrv[eDevType])
    {
        DBG_ERR(9323, "Null Pointer.\n");
        return MI_ERR_VENC_NULL_PTR;
    }
    pstDrv = pstChnRes->pstDevRes->apstDrv[eDevType];

    if (pstDrv->QueryBufSize)
        s32Ret = pstDrv->QueryBufSize(pstChnRes->hInst, pstSize);

    return s32Ret;
}

MS_S32 MHAL_VENC_SetParam(MI_VENC_ChnRes_t *pstChnRes, MHAL_VENC_IDX eType, MHAL_VENC_Param_t *pstParam)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MHAL_VENC_Drv_t *pstDrv;
    MI_VENC_Dev_e eDevType;

    if (!pstChnRes || !pstChnRes->pstDevRes || !pstParam)
    {
        DBG_ERR(9344, "Null Pointer.\n");
        return MI_ERR_VENC_NULL_PTR;
    }
    eDevType = pstChnRes->eDevType;
    if (eDevType >= E_MI_VENC_DEV_MAX)
    {
        DBG_ERR(9351, "Dev type error.\n");
        return MI_ERR_VENC_ILLEGAL_PARAM;
    }
    if (!pstChnRes->pstDevRes->apstDrv[eDevType])
    {
        DBG_ERR(9357, "Uninitialized drivers.\n");
        return MI_ERR_VENC_NULL_PTR;
    }
    pstDrv = pstChnRes->pstDevRes->apstDrv[eDevType];

    if (pstDrv->SetParam)
        s32Ret = pstDrv->SetParam(pstChnRes->hInst, eType, pstParam);

    return s32Ret;
}

MS_S32 MHAL_VENC_GetParam(MI_VENC_ChnRes_t *pstChnRes, MHAL_VENC_IDX eType, MHAL_VENC_Param_t *pstParam)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MHAL_VENC_Drv_t *pstDrv;
    MI_VENC_Dev_e eDevType;

    if (!pstChnRes || !pstChnRes->pstDevRes || !pstParam)
    {
        DBG_ERR(9377, "Null Pointer.\n");
        return MI_ERR_VENC_NULL_PTR;
    }
    eDevType = pstChnRes->eDevType;
    if (eDevType >= E_MI_VENC_DEV_MAX)
    {
        DBG_ERR(9384, "Dev type error.\n");
        return MI_ERR_VENC_ILLEGAL_PARAM;
    }
    if (!pstChnRes->pstDevRes->apstDrv[eDevType])
    {
        DBG_ERR(9390, "Uninitialized drivers.\n");
        return MI_ERR_VENC_NULL_PTR;
    }
    pstDrv = pstChnRes->pstDevRes->apstDrv[eDevType];

    if (pstDrv->SetParam)
        s32Ret = pstDrv->GetParam(pstChnRes->hInst, eType, pstParam);

    return s32Ret;
}

MS_S32 MHAL_VENC_GetEngStatus(MI_VENC_DevRes_t *pstDevRes, MI_VENC_Dev_e eDevType, MHAL_VENC_EncStatus_t *pstEncStatus)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MHAL_VENC_Drv_t *pstDrv;

    if (!pstDevRes || !pstEncStatus)
    {
        DBG_ERR(9409, "Null Pointer.\n");
        return MI_ERR_VENC_NULL_PTR;
    }
    if (eDevType >= E_MI_VENC_DEV_MAX)
    {
        DBG_ERR(9414, "Dev type error.\n");
        return MI_ERR_VENC_ILLEGAL_PARAM;
    }
    if (!pstDevRes->apstDrv[eDevType])
    {
        DBG_ERR(9419, "Uninitialized drivers.\n");
        return MI_ERR_VENC_NULL_PTR;
    }
    pstDrv = pstDevRes->apstDrv[eDevType];

    if (pstDrv->GetEngStatus)
        s32Ret = pstDrv->GetEngStatus(pstDevRes->ahHalDev[eDevType], pstEncStatus);

    return s32Ret;
}

MS_S32 MHAL_VENC_CheckInstanceStatus(MI_VENC_ChnRes_t *pstChnRes, MHAL_VENC_InstanceStatus_e *penStatus)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MHAL_VENC_Drv_t *pstDrv;
    MI_VENC_Dev_e eDevType;

    if (!pstChnRes || !pstChnRes->pstDevRes || !penStatus)
    {
        DBG_ERR(9439, "Null Pointer.\n");
        return MI_ERR_VENC_NULL_PTR;
    }
    eDevType = pstChnRes->eDevType;
    if (eDevType >= E_MI_VENC_DEV_MAX)
    {
        DBG_ERR(9446, "Dev type error.\n");
        return MI_ERR_VENC_ILLEGAL_PARAM;
    }
    if (!pstChnRes->pstDevRes->apstDrv[eDevType])
    {
        DBG_ERR(9451, "Null Pointer.\n");
        return MI_ERR_VENC_NULL_PTR;
    }
    pstDrv = pstChnRes->pstDevRes->apstDrv[eDevType];

    if (pstDrv->CheckInstanceStatus)
    {
        s32Ret = pstDrv->CheckInstanceStatus(pstChnRes->hInst, penStatus);
        if (s32Ret != MI_SUCCESS)
        {
            DBG_ERR(9461, "Returns :%d\n", s32Ret);
            return s32Ret;
        }
    }

    return s32Ret;
}

MS_S32 MHAL_VENC_EncodeCancel(MI_VENC_ChnRes_t *pstChnRes)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MHAL_VENC_Drv_t *pstDrv;
    MI_VENC_Dev_e eDevType;

    if (!pstChnRes || !pstChnRes->pstDevRes)
    {
        DBG_ERR(9476, "Null Pointer.\n");
        return MI_ERR_VENC_NULL_PTR;
    }
    eDevType = pstChnRes->eDevType;
    if (eDevType >= E_MI_VENC_DEV_MAX)
    {
        DBG_ERR(9482, "Dev type error.\n");
        return MI_ERR_VENC_ILLEGAL_PARAM;
    }
    if (!pstChnRes->pstDevRes->apstDrv[eDevType])
    {
        DBG_ERR(9487, "Null Pointer.\n");
        return MI_ERR_VENC_NULL_PTR;
    }
    pstDrv = pstChnRes->pstDevRes->apstDrv[eDevType];

    if (pstDrv->EncodeCancel)
        s32Ret = pstDrv->EncodeCancel(pstChnRes->hInst);

    return s32Ret;
}

MS_S32 MHAL_VENC_EncodeOneFrame(MI_VENC_ChnRes_t *pstChnRes, MHAL_VENC_InOutBuf_t *pInOutBuf)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MHAL_VENC_Drv_t *pstDrv;
    MI_VENC_Dev_e eDevType;

    if (!pstChnRes || !pstChnRes->pstDevRes || !pInOutBuf)
    {
        DBG_ERR(9508, "Null Pointer.\n");
        return MI_ERR_VENC_NULL_PTR;
    }
    eDevType = pstChnRes->eDevType;
    if (eDevType >= E_MI_VENC_DEV_MAX)
    {
        DBG_ERR(9515, "Dev type error.\n");
        return MI_ERR_VENC_ILLEGAL_PARAM;
    }
    if (!pstChnRes->pstDevRes->apstDrv[eDevType])
    {
        DBG_ERR(9521, "Null Pointer.\n");
        return MI_ERR_VENC_NULL_PTR;
    }
    pstDrv = pstChnRes->pstDevRes->apstDrv[eDevType];

    if (pstDrv->EncodeOneFrame)
    {
        s32Ret = pstDrv->EncodeOneFrame(pstChnRes->hInst, pInOutBuf);
        if (s32Ret != MI_SUCCESS)
        {
            DBG_ERR(9531, "Returns :%d\n", s32Ret);
            return s32Ret;
        }
    }

    return s32Ret;
}

MS_S32 MHAL_VENC_EncodeAddOutBuff(MI_VENC_DevRes_t *pstDevRes, MI_VENC_Dev_e eDevType, MHAL_VENC_AddOutBuf_t *pstAddOutBuf)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MHAL_VENC_Drv_t *pstDrv;

    if (!pstDevRes || !pstAddOutBuf)
    {
        DBG_ERR(9545, "Null Pointer.\n");
        return MI_ERR_VENC_NULL_PTR;
    }
    if (eDevType >= E_MI_VENC_DEV_MAX)
    {
        DBG_ERR(9550, "Dev type error.\n");
        return MI_ERR_VENC_ILLEGAL_PARAM;
    }
    if (!pstDevRes->apstDrv[eDevType])
    {
        DBG_ERR(9555, "Uninitialized drivers.\n");
        return MI_ERR_VENC_NULL_PTR;
    }
    pstDrv = pstDevRes->apstDrv[eDevType];

    if (pstDrv->EncodeAddOutBuff)
        s32Ret = pstDrv->EncodeAddOutBuff(pstDevRes->ahHalDev[eDevType], pstAddOutBuf);

    return s32Ret;
}

MS_S32 MHAL_VENC_BarrierOneFrame(MI_VENC_ChnRes_t *pstChnRes, void *pCmdQ)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MHAL_VENC_Drv_t *pstDrv;
    MI_VENC_Dev_e eDevType;

    if (!pstChnRes || !pstChnRes->pstDevRes)
    {
        DBG_ERR(9576, "Null Pointer.\n");
        return MI_ERR_VENC_NULL_PTR;
    }
    eDevType = pstChnRes->eDevType;
    if (eDevType >= E_MI_VENC_DEV_MAX)
    {
        DBG_ERR(9583, "Dev type error.\n");
        return MI_ERR_VENC_ILLEGAL_PARAM;
    }
    if (!pstChnRes->pstDevRes->apstDrv[eDevType])
    {
        DBG_ERR(9589, "Null Pointer.\n");
        return MI_ERR_VENC_NULL_PTR;
    }
    pstDrv = pstChnRes->pstDevRes->apstDrv[eDevType];

    if (pstDrv->BarrierOneFrame)
    {
        s32Ret = pstDrv->BarrierOneFrame(pstChnRes->hInst);
        if (s32Ret != MI_SUCCESS)
        {
            DBG_ERR(9599, "Returns :%d\n", s32Ret);
            return s32Ret;
        }
    }

    return s32Ret;
}

MS_S32 MHAL_VENC_IsrProc(MI_VENC_DevRes_t *pstDevRes, MI_VENC_Dev_e eDevType)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MHAL_VENC_Drv_t *pstDrv;
    MI_BOOL bStart;

    if (eDevType >= E_MI_VENC_DEV_MAX)
    {
        DBG_ERR(9614, "Dev type error.\n");
        return MI_ERR_VENC_ILLEGAL_PARAM;
    }
    if (!pstDevRes || !pstDevRes->apstDrv[eDevType])
    {
        DBG_ERR(9620, "Null Pointer.\n");
        return MI_ERR_VENC_NULL_PTR;
    }
    pstDrv = pstDevRes->apstDrv[eDevType];

    if (pstDrv->IsrProc)
    {
        s32Ret = pstDrv->IsrProc(pstDevRes->ahHalDev[eDevType]);
        if (s32Ret != MI_SUCCESS)
            DBG_ERR(9629, "Returns :%d\n", s32Ret);
    }

    bStart = mi_venc_RecSwEnd(&pstDevRes->stUtil, 0, 0);
    if (!bStart)
        mi_venc_RecSwStart(&pstDevRes->stUtil, 0);

    return s32Ret;
}

MS_S32 MHAL_VENC_EncDone(MI_VENC_ChnRes_t *pstChnRes, MHAL_VENC_EncResult_t *pstEncRet)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MHAL_VENC_Drv_t *pstDrv;
    MI_VENC_Dev_e eDevType;

    if (!pstChnRes || !pstChnRes->pstDevRes || !pstEncRet)
    {
        DBG_ERR(9650, "Null Pointer.\n");
        return MI_ERR_VENC_NULL_PTR;
    }
    eDevType = pstChnRes->eDevType;
    if (eDevType >= E_MI_VENC_DEV_MAX)
    {
        DBG_ERR(9657, "Dev type error.\n");
        return MI_ERR_VENC_ILLEGAL_PARAM;
    }
    if (!pstChnRes->pstDevRes->apstDrv[eDevType])
    {
        DBG_ERR(9663, "Null Pointer.\n");
        return MI_ERR_VENC_NULL_PTR;
    }
    pstDrv = pstChnRes->pstDevRes->apstDrv[eDevType];

    if (pstDrv->EncodeDone)
    {
        s32Ret = pstDrv->EncodeDone(pstChnRes->hInst, pstEncRet);
        if (s32Ret != MI_SUCCESS)
            DBG_ERR(9673, "Returns :%d\n", s32Ret);
    }

    mi_venc_RecSwEnd(&pstChnRes->pstDevRes->stUtil, 1, 0);
    mi_venc_RecSwStart(&pstChnRes->stFps1s, 0);
    mi_venc_RecSwEnd(&pstChnRes->stFps1s, 0, pstEncRet->u32OutputBufUsed);
    mi_venc_RecSwStart(&pstChnRes->stFps10s, 0);
    mi_venc_RecSwEnd(&pstChnRes->stFps10s, 0, pstEncRet->u32OutputBufUsed);

    return s32Ret;
}

MI_S32 MI_VENC_IMPL_CreateChn(MI_VENC_CHN VeChn, MI_VENC_ChnAttr_t *pstAttr)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_VENC_DevRes_t *pstDevRes = NULL;
    MI_VENC_ChnRes_t *pstChnRes = NULL;
    MI_U32 u32DevId;
    MI_VENC_Dev_e eDevType;
    MI_S32 u32DevChn;

    DBG_INFO(9695, "Create Encode Chn :%d\n", VeChn);
    if (!pstAttr)
    {
        return MI_ERR_VENC_NULL_PTR;
    }
    eDevType = _MI_VENC_MappingModType(pstAttr->stVeAttr.eType);
    if (eDevType == E_MI_VENC_DEV_MAX)
    {
        DBG_ERR(9702, "Dev type error.\n");
        return MI_ERR_VENC_ILLEGAL_PARAM;
    }

    if (VeChn < 0 || VeChn >= VENC_MAX_CHN_NUM)
    {
        DBG_ERR(9707, "Invalid Channel\n");
        return MI_ERR_VENC_INVALID_CHNID;
    }

    if (!_stModRes.bInitDev)
    {
        MI_VENC_InitParam_t stInitParam;

        stInitParam.u32MaxWidth = max_width;
        stInitParam.u32MaxHeight = max_height;
        s32Ret = MI_VENC_IMPL_InitDev(&stInitParam);
        if (s32Ret != MI_SUCCESS)
        {
            DBG_ERR(9720, "Init Dev error:0x%x\n", s32Ret);
            return s32Ret;
        }
    }

    pstChnRes = _MI_VENC_AllocChnResHandle(VeChn);
    if (!pstChnRes)
        return MI_ERR_VENC_EXIST;

    _MI_VENC_VerifyFps(pstAttr);

    switch (pstAttr->stVeAttr.eType)
    {
        case E_MI_VENC_MODTYPE_H264E:
        case E_MI_VENC_MODTYPE_H265E:
            u32DevId = _MI_VENC_ChooseIP(VeChn, pstAttr);
            break;
        case E_MI_VENC_MODTYPE_JPEGE:
            _MI_VENC_GetDevIdByCodecType(E_MI_VENC_DEV_JPEG, &u32DevId);
            break;
        default:
            DBG_ERR(9739, "Unsupported mod type %d\n", pstAttr->stVeAttr.eType);
            return MI_ERR_VENC_ILLEGAL_PARAM;
    }

    if (u32DevId >= E_MI_VENC_DEV_ID_MAX)
    {
        DBG_ERR(9745, "Unsupported dev id %d\n", u32DevId);
        return MI_ERR_VENC_ILLEGAL_PARAM;
    }

    pstDevRes = _stModRes.astDevRes + u32DevId;

    s32Ret = _MI_VENC_ValidateResolution(pstAttr, pstDevRes);
    if (s32Ret != MI_SUCCESS)
    {
        DBG_ERR(9754, "Currently H.264/H.265 W and H must be multiples of 32\n");
        return s32Ret;
    }

    for (u32DevChn = 0; u32DevChn < pstDevRes->u32MaxChnNum; u32DevChn++)
    {
        if (!pstDevRes->pastChnRes[u32DevChn])
        {
            pstDevRes->pastChnRes[u32DevChn] = pstChnRes;
            break;
        }
    }
    if (u32DevChn == pstDevRes->u32MaxChnNum)
    {
        DBG_ERR(9770, "dev:%d already has too much channel\n", u32DevId);
        return MI_ERR_VENC_UNEXIST;
    }

    DBG_INFO(9774, "Create Instance\n");
    s32Ret = MHAL_VENC_CreateInstance(pstDevRes, eDevType, &pstChnRes->hInst);
    if (s32Ret != MI_SUCCESS)
    {
        DBG_ERR(9778, "CreateInstance failed for ch%d\n", VeChn);
        goto exit;
    }

    memcpy(&pstChnRes->stChnAttr, pstAttr, sizeof(MI_VENC_ChnAttr_t));
    pstChnRes->pstDevRes = pstDevRes;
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


    s32Ret = _MI_VENC_ConfigVeAttr(pstChnRes, &pstChnRes->stChnAttr);
    if (s32Ret != MI_SUCCESS)
    {
        DBG_ERR(9822, "CH%2d Failed to config attr, err:%d\n", VeChn, s32Ret);
        CamOsTsemUp(&pstChnRes->semLock);
        return MI_ERR_VENC_UNDEFINED;
    }


    pstDevRes->u32MbRate += pstChnRes->u32MbRate;
    pstChnRes->u32UpdateAttrCnt = 1;
    pstChnRes->u32ChnId = VeChn;
    pstChnRes->u64SeqNum = 0;
    pstChnRes->bAllocBuffer = TRUE;

    pstChnRes->u32RingBufTotalCount = 0;
    pstChnRes->u32RingBufUnreadCount = 0;
    pstChnRes->hRingPoolHandle = NULL;

    pstChnRes->pu8UserData = NULL;
    pstChnRes->pu8VatData = NULL;

    pstChnRes->bSetConfig = FALSE;
    pstChnRes->bSetRcParam = FALSE;

    pstChnRes->u32MaxStrmCnt = 3;
    CamOsAtomicSet(&pstChnRes->StreamRefCnt, 0);

    pstChnRes->u32Gardient = 0;

    memset(&pstChnRes->stFLCtx, 0, sizeof(pstChnRes->stFLCtx));
    mi_venc_InitSw(&pstChnRes->stFps1s, 0, 997000, _MI_VENC_ReportChnFps, (void *)VeChn);
    mi_venc_InitSw(&pstChnRes->stFps10s, 0, 9995000, _MI_VENC_ReportChnFps, (void *)VeChn);

    CAM_OS_INIT_LIST_HEAD(&pstChnRes->list_head_record_buf_full);

    CAM_OS_INIT_LIST_HEAD(&pstChnRes->list_head_task_info);
    CamOsAtomicSet(&pstChnRes->stAtomTaskCnt, 0);

    _MI_VENC_IMPL_InitStatTimeInfo(pstChnRes);
    _MI_VENC_InitFlowStatTimeIntvl(pstChnRes);

    pstChnRes->bCreate = TRUE;
    DBG_INFO(9853, "Encode Chn%d Created\n", VeChn);

    return s32Ret;

exit:
    s32Ret = MHAL_VENC_DestroyInstance(pstChnRes);
    if (s32Ret != MI_SUCCESS)
        DBG_ERR(9861, "Unable to destroy instance %X\n", s32Ret);

    pstDevRes->pastChnRes[u32DevChn] = NULL;
    DBG_ERR(9865, "[NG] Create Encode Chn :%d err:%X\n", VeChn, s32Ret);
    return MI_ERR_VENC_NOTREADY;
}

MI_S32 MI_VENC_IMPL_DestroyChn(MI_VENC_CHN VeChn)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_VENC_ChnRes_t *pstChnRes = NULL;
    MI_U32 u32TryCnt = 100;


    DBG_ENTER(9875, "");
    do
    {
        s32Ret = MI_VENC_IMPL_StopRecvPic(VeChn);
        if (s32Ret == MI_ERR_VENC_BUSY)
        {
            CamOsMsSleep(10);
            continue;
        }
        break;
    } while (u32TryCnt-- > 0);

    if (s32Ret != MI_SUCCESS)
    {
        DBG_EXIT_ERR(9888, "Unable to stop 0x%X\n", s32Ret);
        return s32Ret;
    }

    pstChnRes = _MI_VENC_GetChnResHandle(VeChn);
    if (pstChnRes)
    {
        CamOsTsemDown(&pstChnRes->semLock);

        if (pstChnRes->pstDevRes)
        {
            int i;

            pstChnRes->pstDevRes->u32MbRate -= pstChnRes->u32MbRate;
            for (i = 0; i < ARRAY_SIZE(pstChnRes->pstDevRes->pastChnRes); i++)
            {
                if (pstChnRes->pstDevRes->pastChnRes[i] == pstChnRes)
                {
                    pstChnRes->pstDevRes->pastChnRes[i] = NULL;
                    break;
                }
            }
            if (i == ARRAY_SIZE(pstChnRes->pstDevRes->pastChnRes))
                DBG_ERR(9910, "Unable to find ch:%d to be destroyed.\n", VeChn);
        }

        s32Ret = MHAL_VENC_DestroyInstance(pstChnRes);
        if (s32Ret != MI_SUCCESS)
        {
            DBG_ERR(9916, "Unable to destroy ch%d instance %X\n", VeChn, s32Ret);
            goto exit_unlock;
        }

        if (pstChnRes->pu8UserData)
            CamOsMemRelease(pstChnRes->pu8UserData);
        pstChnRes->u32UserDataLen = 0;
        if (pstChnRes->pu8VatData)
            CamOsMemRelease(pstChnRes->pu8VatData);

        _MI_VENC_FreeCustMap(pstChnRes);
        _MI_VENC_FreeChnTaskInfo(pstChnRes);
        _MI_VENC_FreeChnMemory(pstChnRes);
        _MI_VENC_FreeRingPool(pstChnRes);
        _MI_VENC_ResetChnRes(pstChnRes);

        CamOsTsemUp(&pstChnRes->semLock);
        DBG_EXIT(9930, "");
        return s32Ret;
    }
    else
    {
        DBG_EXIT_ERR(9934, "Unable to stop %X\n", s32Ret);
        return MI_ERR_VENC_CHN_NOT_STOPPED;
    }
exit_unlock:
    DBG_EXIT_ERR(9938, "Unable to stop %X\n", s32Ret);
    CamOsTsemUp(&pstChnRes->semLock);
    return MI_ERR_VENC_CHN_NOT_STOPPED;
}

MI_S32 MI_VENC_IMPL_ResetChn(MI_VENC_CHN VeChn)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_VENC_ChnRes_t *pstChnRes = NULL;

    if (VeChn < 0 || VeChn >= VENC_MAX_CHN_NUM)
    {
        return MI_ERR_VENC_INVALID_CHNID;
    }

    pstChnRes = _MI_VENC_GetChnResHandle(VeChn);
    if (!pstChnRes || !pstChnRes->bCreate)
    {
        DBG_WRN(9956, "CH%2d is not created.\n", VeChn);
        return MI_ERR_VENC_UNEXIST;
    }

    CamOsTsemDown(&pstChnRes->semLock);
    if (pstChnRes->bStart)
    {
        DBG_ERR(9963, "CH%2d is started, please stop firstly\n", pstChnRes->u32ChnId);
        s32Ret = MI_ERR_VENC_UNDEFINED;
        goto exit;
    }

    _MI_VENC_ReleaseRingPoolRecords(pstChnRes);

exit:
    CamOsTsemUp(&pstChnRes->semLock);
    return s32Ret;
}

MI_S32 MI_VENC_IMPL_StartRecvPic(MI_VENC_CHN VeChn)
{
    MI_S32 s32Ret;

    s32Ret = MI_VENC_IMPL_StartRecvPicEx(VeChn, NULL);
    return s32Ret;
}

MI_S32 MI_VENC_IMPL_StartRecvPicEx(MI_VENC_CHN VeChn, MI_VENC_RecvPicParam_t *pstRecvParam)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_VENC_ChnRes_t *pstChnRes = NULL;
    MHAL_VENC_FlushCacheCfg_t stFlushCacheCfg_t;
    MI_U32 i;

    if (VeChn < 0 || VeChn >= VENC_MAX_CHN_NUM)
    {
        return MI_ERR_VENC_CHN_NOT_STARTED;
    }

    pstChnRes = _MI_VENC_GetChnResHandle(VeChn);
    if (!pstChnRes || !pstChnRes->bCreate)
    {
        DBG_WRN(9995, "CH%2d is not created.\n", VeChn);
        return MI_ERR_VENC_UNEXIST;
    }

    if (pstChnRes->bStart == TRUE)
    {
        DBG_WRN(10001, "CH%2d is already started.\n", VeChn);
        return MI_SUCCESS;
    }

    DBG_KMSG(10004, "[%s]Chn %d\n", __FUNCTION__, VeChn);

    MI_VENC_FLOW_STAT_END(pstChnRes, E_MI_VENC_FLOW_ID_STOP_TO_START);
    MI_VENC_FLOW_STAT_AUTO(pstChnRes, E_MI_VENC_FLOW_ID_START_TO_START);
    MI_VENC_FLOW_STAT_START(pstChnRes, E_MI_VENC_FLOW_ID_START);

    if (pstChnRes->pstDevRes)
        CamOsTsemDown(&pstChnRes->pstDevRes->semLock);
    CamOsTsemDown(&pstChnRes->semLock);

    if (pstChnRes->pstDevRes && pstChnRes->pstDevRes->bMITimeout == TRUE)
    {
        CamOsTsemUp(&pstChnRes->semLock);
        if (pstChnRes->pstDevRes)
            CamOsTsemUp(&pstChnRes->pstDevRes->semLock);
        CamOsConditionTimedWait(&pstChnRes->pstDevRes->MITimeoutWaitqueue, pstChnRes->pstDevRes->bMITimeout == FALSE,
                                10000);
        if (pstChnRes->pstDevRes)
            CamOsTsemDown(&pstChnRes->pstDevRes->semLock);
        CamOsTsemDown(&pstChnRes->semLock);
    }

    if (pstChnRes->bAllocBuffer == TRUE)
    {
        s32Ret = _MI_VENC_SetMhalMaxResolution(pstChnRes, &pstChnRes->stChnAttr);
        if (s32Ret != MI_SUCCESS)
        {
            DBG_ERR(10032, "_MI_VENC_SetMhalMaxResolution failed\n");
            goto exit;
        }

        _MI_VENC_SetRefMemRingMode(pstChnRes, use_ring_ref);

        DBG_INFO(10038, "[%s][%d] alloc buffer\n", __FUNCTION__, 10038);
        s32Ret = _MI_VENC_AllocBuf(pstChnRes);
        if (s32Ret != MI_SUCCESS)
        {
            DBG_ERR(10042, "_MI_VENC_AllocBuf failed\n");
            goto exit;
        }

        s32Ret = _MI_VENC_ConfigInstance(pstChnRes, &pstChnRes->stChnAttr);
        if (s32Ret != MI_SUCCESS)
        {
            DBG_ERR(10049, "_MI_VENC_ConfigInstance failed\n");
            _MI_VENC_FreeChnMemory(pstChnRes);
            goto exit;
        }

        if (!pstChnRes->stCtx.bByFrame
            && (pstChnRes->stChnAttr.stVeAttr.eType == E_MI_VENC_MODTYPE_H264E
                || pstChnRes->stChnAttr.stVeAttr.eType == E_MI_VENC_MODTYPE_H265E))
        {
            _MI_VENC_EnableSliceIrq(pstChnRes);
        }

        if (h264_height_16x && pstChnRes->stChnAttr.stVeAttr.eType == E_MI_VENC_MODTYPE_H264E)
        {
            MHAL_VENC_ParamCustomer_t stParamCustom;

            MHAL_VENC_INIT_PARAM(MHAL_VENC_ParamCustomer_t, stParamCustom, 1);
            stParamCustom.eCustomerCmd = E_MHAL_VENC_CUSTOMER_HEADER_FORCE_16;
            stParamCustom.bHeaderForce16Align = TRUE;
            MHAL_VENC_SetParam(pstChnRes, E_MHAL_VENC_CUSTOMER_CMD, &stParamCustom);
        }

        pstChnRes->bAllocBuffer = FALSE;
    }

    MHAL_VENC_INIT_PARAM(MHAL_VENC_FlushCacheCfg_t, stFlushCacheCfg_t, 1);
    stFlushCacheCfg_t.pFlushCacheCb = mi_sys_VFlushInvCache;
    s32Ret = MHAL_VENC_SetParam(pstChnRes, E_MHAL_VENC_FLUSH_FUNC, &stFlushCacheCfg_t);
    if (s32Ret != MI_SUCCESS)
    {
        DBG_ERR(10076, "E_MHAL_VENC_FLUSH_FUNC, err:%d\n", s32Ret);
        goto exit;
    }

    if (_eCurrChipIdx >= E_MI_SYS_CHIP_IDX_I6E
        && ((pstChnRes->bBind && pstChnRes->eBindType == E_MI_SYS_BIND_TYPE_HW_RING)
            || _MI_VENC_IsInputRingBufMode(pstChnRes->stInputSourceConfig.eInputSrcBufferMode)))
    {
        MHAL_VENC_InPutMode_t input_mode;
        MI_U32 u32PicHDivideRingH;

        if (!_MI_VENC_IsInputRingBufMode(pstChnRes->stInputSourceConfig.eInputSrcBufferMode))
        {
            DBG_ERR(10096, "Please call MI_VENC_SetInputSourceConfig to set input source\n");
            goto exit;
        }

        if (pstChnRes->bBind && pstChnRes->eBindType == E_MI_SYS_BIND_TYPE_HW_RING)
        {
            if (!pstChnRes->u32RingLineCnt)
            {
                DBG_ERR(10105, "ring height is zero\n");
                goto exit;
            }

            u32PicHDivideRingH = *pstChnRes->stCtx.pu32H / pstChnRes->u32RingLineCnt;
            DBG_INFO(10109, "InputSrcBufferMode:%u PicH:%u RingH:%u PicHDivideRingH:%u\n",
                     pstChnRes->stInputSourceConfig.eInputSrcBufferMode, *pstChnRes->stCtx.pu32H,
                     pstChnRes->u32RingLineCnt, u32PicHDivideRingH);
            if (!_MI_VENC_CoherenceCheckRingMode(u32PicHDivideRingH, pstChnRes->stInputSourceConfig.eInputSrcBufferMode))
                goto exit;
        }

        {
            MHAL_VENC_INIT_PARAM(MHAL_VENC_InPutMode_t, input_mode, 1);
            input_mode.eInputMode = E_MHAL_VENC_INPUT_RING;
            input_mode.eBufMode = _MI_VENC_MapInputRingModeMi2Mhal(pstChnRes->stInputSourceConfig.eInputSrcBufferMode);
            MHAL_VENC_SetParam(pstChnRes, E_MHAL_VENC_INPUT_MODE, &input_mode);
        }
    }

    s32Ret = MHAL_VENC_SetParam(pstChnRes, E_MHAL_VENC_IDX_STREAM_ON, &pstChnRes->stVencInternalBuf);
    if (s32Ret != MI_SUCCESS)
    {
        DBG_ERR(10127, "E_MHAL_VENC_IDX_STREAM_ON, err:%d\n", s32Ret);
        goto exit;
    }


    for (i = 0; i < ARRAY_SIZE(pstChnRes->astRoiCfg); i++)
    {
        s32Ret = _MI_VENC_SetRoiCfg(pstChnRes, i);
        if (s32Ret != MI_SUCCESS)
            DBG_WRN(10137, "Set roi failed, 0x%x\n", s32Ret);
    }

    if (_eCurrChipIdx < E_MI_SYS_CHIP_IDX_I6E)
    {
        s32Ret = _MI_VENC_ConfigureEarlyTerminate(pstChnRes, TRUE);
        if (s32Ret != MI_SUCCESS)
            goto exit;
    }

    if (pstChnRes->pstDevRes && pstChnRes->pstDevRes->hMiDev)
    {
        s32Ret = mi_sys_EnableInputPort(pstChnRes->pstDevRes->hMiDev, VeChn, 0, 0);
        if (s32Ret != MI_SUCCESS)
        {
            DBG_WRN(10155, "Unable enable input port %X\n", s32Ret);
        }
        else
        {
            s32Ret = mi_sys_EnableChannel(pstChnRes->pstDevRes->hMiDev, VeChn);
            if (s32Ret != MI_SUCCESS)
                DBG_WRN(10167, "Unable enable output Ch%d %X", VeChn, s32Ret);
        }

        if (s32Ret != MI_SUCCESS)
            DBG_WRN(10172, "Unable to enable ports for channel[%d] %X\n", VeChn, s32Ret);
        else
            DBG_INFO(10176, "ports enabled Chn[%d].\n", VeChn);
    }

    if (!pstChnRes->bBind && !_MI_VENC_IsInputRingBufMode(pstChnRes->stInputSourceConfig.eInputSrcBufferMode))
    {
        pstChnRes->bBind = TRUE;
        pstChnRes->eBindType = E_MI_SYS_BIND_TYPE_FRAME_BASE;
        _MI_VENC_SetInputPortBufExtConf(pstChnRes);
    }

    pstChnRes->bStart = TRUE;
    CamOsTsemUp(&pstChnRes->semLock);
    if (pstChnRes->pstDevRes)
        CamOsTsemUp(&pstChnRes->pstDevRes->semLock);
    return s32Ret;

exit:
    CamOsTsemUp(&pstChnRes->semLock);
    if (pstChnRes->pstDevRes)
        CamOsTsemUp(&pstChnRes->pstDevRes->semLock);

    MI_VENC_FLOW_STAT_END(pstChnRes, E_MI_VENC_FLOW_ID_START);
    MI_VENC_FLOW_STAT_START(pstChnRes, E_MI_VENC_FLOW_ID_START_TO_FIRST_FRAME_IN);
    MI_VENC_FLOW_STAT_START(pstChnRes, E_MI_VENC_FLOW_ID_START_TO_FIRST_FRAME_OUT);
    MI_VENC_FLOW_STAT_START(pstChnRes, E_MI_VENC_FLOW_ID_START_TO_FIRST_FRAME_QUERY);
    MI_VENC_FLOW_STAT_START(pstChnRes, E_MI_VENC_FLOW_ID_START_TO_FIRST_FRAME_GET_STREAM);
    MI_VENC_FLOW_STAT_START(pstChnRes, E_MI_VENC_FLOW_ID_START_TO_FIRST_FRAME_RELEASE_STREAM);
    MI_VENC_FLOW_STAT_START(pstChnRes, E_MI_VENC_FLOW_ID_START_TO_STOP);

    return s32Ret;
}

MI_S32 MI_VENC_IMPL_StopRecvPic(MI_VENC_CHN VeChn)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_VENC_ChnRes_t *pstChnRes = NULL;
    MHAL_VENC_ParamInt_t stDummy;
    MI_U32 u32CheckTime = 0;
    MI_S32 refCnt;

    if (VeChn < 0 || VeChn >= VENC_MAX_CHN_NUM)
    {
        return MI_ERR_VENC_INVALID_CHNID;
    }

    pstChnRes = _MI_VENC_GetChnResHandle(VeChn);
    if (!pstChnRes || !pstChnRes->bCreate)
    {
        DBG_WRN(10231, "CH%2d is not created.\n", VeChn);
        return MI_ERR_VENC_UNEXIST;
    }

    if (pstChnRes->bStart)
    {
        MI_VENC_FLOW_STAT_END(pstChnRes, E_MI_VENC_FLOW_ID_START_TO_STOP);
        MI_VENC_FLOW_STAT_AUTO(pstChnRes, E_MI_VENC_FLOW_ID_STOP_TO_STOP);
        MI_VENC_FLOW_STAT_START(pstChnRes, E_MI_VENC_FLOW_ID_STOP);

        if (pstChnRes->pstDevRes && pstChnRes->pstDevRes->hMiDev)
        {
            s32Ret = mi_sys_DisableChannel(pstChnRes->pstDevRes->hMiDev, VeChn);
            if (s32Ret != MI_SUCCESS)
                DBG_WRN(10252, "Unable disable channel[%d] %X\n", VeChn, s32Ret);

            s32Ret = mi_sys_DisableInputPort(pstChnRes->pstDevRes->hMiDev, VeChn, 0, 0);
            if (s32Ret != MI_SUCCESS)
                DBG_WRN(10257, "Unable disable input port %X\n", s32Ret);

        check_again:
            while (1)
            {
                mi_sys_ChnBufInfo_t stChnBufInfo;

                s32Ret = mi_sys_GetChnBufInfo(pstChnRes->pstDevRes->hMiDev, VeChn, 0, &stChnBufInfo);
                if (s32Ret != MI_SUCCESS)
                {
                    DBG_ERR(10276, "Unable to get ChnBufInfo(stChnBufInfo)\n");
                    return MI_ERR_VENC_NOTREADY;
                }


                DBG_INFO(10279, "au16InputPortBindConnectBufPendingCnt[%u] au16InputPortBufHoldByDrv[%u] au16InputPortUserBufPendingCnt[%u]\n",
                         stChnBufInfo.au16InputPortBindConnectBufPendingCnt[0], stChnBufInfo.au16InputPortBufHoldByDrv[0],
                         stChnBufInfo.au16InputPortUserBufPendingCnt[0]);
                refCnt = CamOsAtomicRead(&pstChnRes->StreamRefCnt);
                if (refCnt > 0)
                {
                    DBG_INFO(10293, "Chn %d working: %d, lock: %d, hold: %d refCnt:%d\n", pstChnRes->u32ChnId,
                             stChnBufInfo.au16InputPortBindConnectBufPendingCnt[0],
                             stChnBufInfo.au16InputPortUserBufPendingCnt[0], stChnBufInfo.au16InputPortBufHoldByDrv[0],
                             refCnt);
                }
                else if (stChnBufInfo.au16InputPortBindConnectBufPendingCnt[0] + stChnBufInfo.au16InputPortBufHoldByDrv[0]
                                 + stChnBufInfo.au16InputPortUserBufPendingCnt[0]
                             == 0
                         && CamOsAtomicRead(&pstChnRes->stAtomTaskCnt) == 0)
                    break;

                if (!_stModRes.bQuit)
                    return MI_ERR_VENC_BUSY;

                u32CheckTime += 100;
                CamOsMsSleep(100);
                if (u32CheckTime >= 1000)
                    break;
            }
            if (u32CheckTime >= 1000)
                DBG_WRN(10307, "buffer locked, refCnt:%d\n", refCnt);
        }

        if (pstChnRes->pstDevRes)
            CamOsTsemDown(&pstChnRes->pstDevRes->semLock);
        CamOsTsemDown(&pstChnRes->semLock);

        if (CamOsAtomicRead(&pstChnRes->stAtomTaskCnt))
        {
            CamOsTsemUp(&pstChnRes->semLock);
            if (pstChnRes->pstDevRes)
                CamOsTsemUp(&pstChnRes->pstDevRes->semLock);
            goto check_again;
        }

        if (pstChnRes->pstDevRes && pstChnRes->pstDevRes->bMITimeout == TRUE)
        {
            CamOsTsemUp(&pstChnRes->semLock);
            if (pstChnRes->pstDevRes)
                CamOsTsemUp(&pstChnRes->pstDevRes->semLock);
            CamOsConditionTimedWait(&pstChnRes->pstDevRes->MITimeoutWaitqueue,
                                    pstChnRes->pstDevRes->bMITimeout == FALSE, 10000);
            if (pstChnRes->pstDevRes)
                CamOsTsemDown(&pstChnRes->pstDevRes->semLock);
            CamOsTsemDown(&pstChnRes->semLock);
        }

        MHAL_VENC_INIT_PARAM(MHAL_VENC_ParamInt_t, stDummy, 1);
        s32Ret = MHAL_VENC_SetParam(pstChnRes, E_MHAL_VENC_IDX_STREAM_OFF, &stDummy);
        if (s32Ret != MI_SUCCESS)
        {
            DBG_ERR(10336, "E_MHAL_VENC_IDX_STREAM_OFF\n");
        }
        else
        {
            DBG_INFO(10340, "ports disabled Chn[%d]\n", VeChn);
            pstChnRes->pstDevRes->u32RingChnBitmap &= ~(1 << VeChn);
            pstChnRes->bStart = FALSE;
        }

        CamOsTsemUp(&pstChnRes->semLock);
        if (pstChnRes->pstDevRes)
            CamOsTsemUp(&pstChnRes->pstDevRes->semLock);

        MI_VENC_FLOW_STAT_END(pstChnRes, E_MI_VENC_FLOW_ID_STOP);
        MI_VENC_FLOW_STAT_START(pstChnRes, E_MI_VENC_FLOW_ID_STOP_TO_START);

    }

    return s32Ret;
}

MI_S32 MI_VENC_IMPL_Query(MI_VENC_CHN VeChn, MI_VENC_ChnStat_t *pstStat)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_VENC_ChnRes_t *pstChnRes = NULL;
    mi_sys_ChnBufInfo_t stChnBufInfo;

    if (!pstStat)
    {
        return MI_ERR_VENC_NULL_PTR;
    }
    if (VeChn < 0 || VeChn >= VENC_MAX_CHN_NUM)
    {
        return MI_ERR_VENC_INVALID_CHNID;
    }

    pstChnRes = _MI_VENC_GetChnResHandle(VeChn);
    if (!pstChnRes || !pstChnRes->bCreate)
    {
        DBG_WRN(10373, "CH%2d is not created.\n", VeChn);
        return MI_ERR_VENC_UNEXIST;
    }

    MI_VENC_FLOW_STAT_END(pstChnRes, E_MI_VENC_FLOW_ID_START_TO_FIRST_FRAME_QUERY);
    MI_VENC_FLOW_STAT_AUTO(pstChnRes, E_MI_VENC_FLOW_ID_QUERY_TO_QUERY);
    MI_VENC_FLOW_STAT_START(pstChnRes, E_MI_VENC_FLOW_ID_QUERY);

    CamOsTsemDown(&pstChnRes->semLock);

    if (!pstChnRes->hRingPoolHandle)
    {
        CamOsTsemUp(&pstChnRes->semLock);
        if (!pstChnRes->bStart)
        {
            DBG_ERR(10390, "pstChnRes->hRingPoolHandle == NULL\n");
            return MI_ERR_VENC_NOTREADY;
        }
        pstStat->u32LeftStreamFrames = 0;
        pstStat->u32CurPacks = 0;
        return MI_SUCCESS;
    }

    s32Ret = mi_sys_GetChnBufInfo(pstChnRes->pstDevRes->hMiDev, VeChn, 0, &stChnBufInfo);
    if (s32Ret != MI_SUCCESS)
    {
        DBG_ERR(10405, "Unable to get ChnBufInfo(stChnBufInfo)\n");
        CamOsTsemUp(&pstChnRes->semLock);
        return MI_ERR_VENC_NOTREADY;
    }

    if (pstChnRes->hRingPoolHandle)
        mi_sys_Ringpool_GetRecordUnreadNum(pstChnRes->hRingPoolHandle, FALSE, &pstChnRes->u32RingBufUnreadCount);
    if (pstChnRes->htmpRingPoolHandle && !pstChnRes->u32RingBufUnreadCount)
        mi_sys_Ringpool_GetRecordUnreadNum(pstChnRes->htmpRingPoolHandle, FALSE, &pstChnRes->u32RingBufUnreadCount);
    pstStat->u32LeftStreamFrames = pstChnRes->u32RingBufUnreadCount;

    pstStat->u32LeftPics = stChnBufInfo.au16InputPortBufHoldByDrv[0];

    if (pstChnRes->hRingPoolHandle)
        mi_sys_Ringpool_GetHeadRecordTotalNum(pstChnRes->hRingPoolHandle, FALSE, &pstStat->u32CurPacks);
    if (pstChnRes->htmpRingPoolHandle && !pstStat->u32CurPacks)
        mi_sys_Ringpool_GetHeadRecordTotalNum(pstChnRes->htmpRingPoolHandle, FALSE, &pstStat->u32CurPacks);

    MI_VENC_PRINT_LV(pstChnRes->stDbgFsChnInfo.s32DbgLevelGetStream > 1, 10429, "chn%u u32CurPacks%u\n", pstChnRes->u32ChnId, pstStat->u32CurPacks);

    pstStat->u32LeftRecvPics = 0;
    pstStat->u32LeftEncPics = 0;
    pstStat->u32LeftStreamBytes = pstChnRes->u32LeftStreamBytes;
    pstStat->u32LeftStreamMillisec = pstStat->u32LeftStreamFrames * pstChnRes->stCtx.u32SrcFrmRateDen * 1000
                                     / pstChnRes->stCtx.u32SrcFrmRateNum;
    pstStat->u32FrmRateNum = pstChnRes->stStat1s.u16Fps * 65537 + pstChnRes->stStat1s.u16FpsFrac * 65537 / 100;
    pstStat->u32FrmRateDen = 65537;
    pstStat->u32BitRate = pstChnRes->stStat1s.u32Kbps;
    pstChnRes->u32QueryCnt++;

    CamOsTsemUp(&pstChnRes->semLock);

    MI_VENC_FLOW_STAT_END(pstChnRes, E_MI_VENC_FLOW_ID_QUERY);

    return s32Ret;
}

MI_S32 MI_VENC_IMPL_SetChnAttr(MI_VENC_CHN VeChn, MI_VENC_ChnAttr_t *pstAttr)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_VENC_ChnRes_t *pstChnRes = NULL;
    MI_VENC_Attr_t stTmpAttr;
    MI_VENC_RcAttr_t stRcAttr;
    MI_U32 u32OriWidth = 0;
    MI_U32 u32OriHeight = 0;

    if (!pstAttr)
    {
        return MI_ERR_VENC_NULL_PTR;
    }
    if (VeChn < 0 || VeChn >= VENC_MAX_CHN_NUM)
    {
        return MI_ERR_VENC_INVALID_CHNID;
    }

    pstChnRes = _MI_VENC_GetChnResHandle(VeChn);
    if (!pstChnRes || !pstChnRes->bCreate)
    {
        DBG_WRN(10468, "CH%2d is not created.\n", VeChn);
        return MI_ERR_VENC_UNEXIST;
    }

    CamOsTsemDown(&pstChnRes->semLock);

    s32Ret = _MI_VENC_ValidateResolution(pstAttr, pstChnRes->pstDevRes);
    if (s32Ret != MI_SUCCESS)
    {
        DBG_ERR(10476, "Invalid Video resolution\n");
        CamOsTsemUp(&pstChnRes->semLock);
        return s32Ret;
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
                CamOsTsemUp(&pstChnRes->semLock);
                return MI_ERR_VENC_NOT_SUPPORT;
        }

        if (memcmp(&stTmpAttr, &pstChnRes->stChnAttr.stVeAttr, sizeof(MI_VENC_Attr_t)))
        {
            DBG_ERR(10508, "stVeAttr allows only PicWidth/PicHeight/Profile change\n");
            CamOsTsemUp(&pstChnRes->semLock);
            return MI_ERR_VENC_ILLEGAL_PARAM;
        }

        pstChnRes->bSetConfig = TRUE;
        pstChnRes->bSetVeAttr = TRUE;
    }
    else
    {
        if (!pstChnRes->bSetConfig)
            pstChnRes->bSetVeAttr = FALSE;
    }

    s32Ret = _MI_VENC_GetResolution(&pstChnRes->stChnAttr, &u32OriWidth, &u32OriHeight);
    if (s32Ret != MI_SUCCESS)
    {
        DBG_ERR(10528, "Unable to get resolution\n");
        CamOsTsemUp(&pstChnRes->semLock);
        return MI_ERR_VENC_ILLEGAL_PARAM;
    }

    stRcAttr = pstAttr->stRcAttr;
    if (memcmp(&stRcAttr, &pstChnRes->stChnAttr.stRcAttr, sizeof(MI_VENC_RcAttr_t)))
    {
        pstChnRes->bSetRcAttr = TRUE;
        pstChnRes->bSetRcParam = FALSE;
    }

    _MI_VENC_VerifyFps(pstAttr);

    memcpy(&pstChnRes->stChnAttr, pstAttr, sizeof(MI_VENC_ChnAttr_t));
    _MI_VENC_ClearRoiAttrIfResChange(u32OriWidth, u32OriHeight, pstChnRes);
    pstChnRes->u32UpdateAttrCnt++;

    CamOsTsemUp(&pstChnRes->semLock);
    return s32Ret;
}

MI_S32 MI_VENC_IMPL_GetChnAttr(MI_VENC_CHN VeChn, MI_VENC_ChnAttr_t *pstAttr)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_VENC_ChnRes_t *pstChnRes = NULL;

    if (!pstAttr)
    {
        return MI_ERR_VENC_NULL_PTR;
    }
    if (VeChn < 0 || VeChn >= VENC_MAX_CHN_NUM)
    {
        return MI_ERR_VENC_INVALID_CHNID;
    }

    pstChnRes = _MI_VENC_GetChnResHandle(VeChn);
    if (!pstChnRes || !pstChnRes->bCreate)
    {
        DBG_WRN(10568, "CH%2d is not created.\n", VeChn);
        return MI_ERR_VENC_UNEXIST;
    }

    CamOsTsemDown(&pstChnRes->semLock);
    memcpy(pstAttr, &pstChnRes->stChnAttr, sizeof(MI_VENC_ChnAttr_t));
    CamOsTsemUp(&pstChnRes->semLock);

    return s32Ret;
}

MI_S32 MI_VENC_IMPL_GetStream(MI_VENC_CHN VeChn, MI_VENC_Stream_t *pstStream, MI_S32 s32MilliSec)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_VENC_ChnRes_t *pstChnRes = NULL;

    if (VeChn < 0 || VeChn >= VENC_MAX_CHN_NUM)
    {
        return MI_ERR_VENC_INVALID_CHNID;
    }

    pstChnRes = _MI_VENC_GetChnResHandle(VeChn);
    if (!pstChnRes || !pstChnRes->bCreate)
    {
        DBG_WRN(10593, "CH%2d is not created.\n", VeChn);
        return MI_ERR_VENC_UNEXIST;
    }

    MI_VENC_FLOW_STAT_END(pstChnRes, E_MI_VENC_FLOW_ID_START_TO_FIRST_FRAME_GET_STREAM);
    MI_VENC_FLOW_STAT_AUTO(pstChnRes, E_MI_VENC_FLOW_ID_GET_STREAM_TO_GET_STREAM);
    MI_VENC_FLOW_STAT_START(pstChnRes, E_MI_VENC_FLOW_ID_GET_STREAM);

    CamOsTsemDown(&pstChnRes->semLock);
    MI_VENC_BUG_ON(10612, pstStream == NULL);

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
            DBG_ERR(10628, "Unknown channel module type %d\n",
                    pstChnRes->stChnAttr.stVeAttr.eType);
            CamOsTsemUp(&pstChnRes->semLock);
            return MI_ERR_VENC_NOT_CONFIG;
    }

    CamOsAtomicIncReturn(&pstChnRes->StreamRefCnt);
    MI_VENC_PRINT_LV(pstChnRes->stDbgFsChnInfo.s32DbgLevelGetStream > 1, 10635, "chn%u StreamRefCnt%u\n", pstChnRes->u32ChnId, CamOsAtomicRead(&pstChnRes->StreamRefCnt));

    pstChnRes->u32GetStreamCnt++;

    CamOsTsemUp(&pstChnRes->semLock);

    MI_VENC_FLOW_STAT_END(pstChnRes, E_MI_VENC_FLOW_ID_GET_STREAM);

    return s32Ret;
}

MI_S32 MI_VENC_IMPL_ReleaseStream(MI_VENC_CHN VeChn, MI_VENC_Stream_t *pstStream)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_VENC_ChnRes_t *pstChnRes = NULL;
    MI_S32 refCnt;

    if (VeChn < 0 || VeChn >= VENC_MAX_CHN_NUM)
    {
        return MI_ERR_VENC_INVALID_CHNID;
    }

    pstChnRes = _MI_VENC_GetChnResHandle(VeChn);
    if (!pstChnRes || !pstChnRes->bCreate)
    {
        DBG_WRN(10668, "CH%2d is not created.\n", VeChn);
        return MI_ERR_VENC_UNEXIST;
    }

    MI_VENC_FLOW_STAT_END(pstChnRes, E_MI_VENC_FLOW_ID_START_TO_FIRST_FRAME_RELEASE_STREAM);
    MI_VENC_FLOW_STAT_AUTO(pstChnRes, E_MI_VENC_FLOW_ID_RELEASE_STREAM_TO_RELEASE_STREAM);
    MI_VENC_FLOW_STAT_START(pstChnRes, E_MI_VENC_FLOW_ID_RELEASE_STREAM);

    CamOsTsemDown(&pstChnRes->semLock);
    MI_VENC_BUG_ON(10680, pstStream == NULL);

    refCnt = CamOsAtomicRead(&pstChnRes->StreamRefCnt);
    if (refCnt == 0)
    {
        DBG_WRN(10684, "pstRingPoolInfo->refCnt:%d\n", refCnt);
        CamOsTsemUp(&pstChnRes->semLock);
        return MI_ERR_VENC_NOBUF;
    }

    CamOsAtomicDecReturn(&pstChnRes->StreamRefCnt);

    if (!pstChnRes->bNextFreehtmpRingPoolHandle)
        mi_sys_Ringpool_GetRecordTotalNum(pstChnRes->hRingPoolHandle, FALSE, &pstChnRes->u32RingBufTotalCount);
    else
        mi_sys_Ringpool_GetRecordTotalNum(pstChnRes->htmpRingPoolHandle, FALSE, &pstChnRes->u32RingBufTotalCount);

    if (!pstChnRes->u32RingBufTotalCount && pstChnRes->htmpRingPoolHandle && pstChnRes->bNextFreehtmpRingPoolHandle)
    {
        MI_VENC_BUG_ON(10705, mi_sys_RingPool_Destroy(E_MI_MODULE_ID_VENC, pstChnRes->pstDevRes->u32DevId, pstChnRes->u32ChnId, pstChnRes->htmpRingPoolHandle));
        CamOsTsemDown(&pstChnRes->stPollSemlock);
        pstChnRes->bNextFreehtmpRingPoolHandle = FALSE;
        pstChnRes->htmpRingPoolHandle = NULL;
        CamOsTsemUp(&pstChnRes->stPollSemlock);
    }

    pstChnRes->u32RlsStreamCnt++;

    CamOsTsemUp(&pstChnRes->semLock);

    MI_VENC_FLOW_STAT_END(pstChnRes, E_MI_VENC_FLOW_ID_RELEASE_STREAM);

    return s32Ret;
}

MI_S32 MI_VENC_IMPL_InsertUserData(MI_VENC_CHN VeChn, MI_U8 *pu8Data, MI_U32 u32Len)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_VENC_ChnRes_t *pstChnRes = NULL;

    if (u32Len > MI_VENC_MAX_USER_DATA_LEN)
    {
        return MI_ERR_VENC_ILLEGAL_PARAM;
    }
    if (VeChn < 0 || VeChn >= VENC_MAX_CHN_NUM)
    {
        return MI_ERR_VENC_INVALID_CHNID;
    }


    pstChnRes = _MI_VENC_GetChnResHandle(VeChn);
    if (!pstChnRes || !pstChnRes->bCreate)
    {
        DBG_WRN(10740, "CH%2d is not created.\n", VeChn);
        return MI_ERR_VENC_UNEXIST;
    }

    CamOsTsemDown(&pstChnRes->semLock);

    if (pstChnRes->stChnAttr.stVeAttr.eType != E_MI_VENC_MODTYPE_H264E
        && pstChnRes->stChnAttr.stVeAttr.eType != E_MI_VENC_MODTYPE_H265E)
    {
        CamOsTsemUp(&pstChnRes->semLock);
        return MI_ERR_VENC_NOT_SUPPORT;
    }

    if (!pstChnRes->pu8UserData)
    {
        pstChnRes->pu8UserData = CamOsMemAlloc(MI_VENC_MAX_USER_DATA_LEN);
        if (!pstChnRes->pu8UserData)
        {
            DBG_ERR(10756, "kmalloc fail\n");
            CamOsTsemUp(&pstChnRes->semLock);
            return MI_ERR_VENC_NOBUF;
        }
    }

    if (CamOsCopyFromUpperLayer(pstChnRes->pu8UserData, pu8Data, u32Len))
    {
        pstChnRes->u32UserDataLen = 0;
        s32Ret = MI_ERR_VENC_ILLEGAL_PARAM;
    }
    else
    {
        pstChnRes->u32UserDataLen = u32Len;
    }

    CamOsTsemUp(&pstChnRes->semLock);
    return s32Ret;
}

MI_S32 MI_VENC_IMPL_SetMaxStreamCnt(MI_VENC_CHN VeChn, MI_U32 u32MaxStrmCnt)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_VENC_ChnRes_t *pstChnRes = NULL;

    if (VeChn < 0 || VeChn >= VENC_MAX_CHN_NUM)
    {
        return MI_ERR_VENC_INVALID_CHNID;
    }

    pstChnRes = _MI_VENC_GetChnResHandle(VeChn);
    if (!pstChnRes || !pstChnRes->bCreate)
    {
        DBG_WRN(10783, "CH%2d is not created.\n", VeChn);
        return MI_ERR_VENC_UNEXIST;
    }

    if (!u32MaxStrmCnt)
        return MI_ERR_VENC_ILLEGAL_PARAM;

    CamOsTsemDown(&pstChnRes->semLock);
    pstChnRes->u32MaxStrmCnt = u32MaxStrmCnt;
    CamOsTsemUp(&pstChnRes->semLock);

    return s32Ret;
}

MI_S32 MI_VENC_IMPL_GetMaxStreamCnt(MI_VENC_CHN VeChn, MI_U32 *pu32MaxStrmCnt)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_VENC_ChnRes_t *pstChnRes = NULL;

    if (!pu32MaxStrmCnt)
    {
        return MI_ERR_VENC_NULL_PTR;
    }
    if (VeChn < 0 || VeChn >= VENC_MAX_CHN_NUM)
    {
        return MI_ERR_VENC_INVALID_CHNID;
    }

    pstChnRes = _MI_VENC_GetChnResHandle(VeChn);
    if (!pstChnRes || !pstChnRes->bCreate)
    {
        DBG_WRN(10809, "CH%2d is not created.\n", VeChn);
        return MI_ERR_VENC_UNEXIST;
    }

    CamOsTsemDown(&pstChnRes->semLock);
    *pu32MaxStrmCnt = pstChnRes->u32MaxStrmCnt;
    CamOsTsemUp(&pstChnRes->semLock);

    return s32Ret;
}

MI_S32 MI_VENC_IMPL_RequestIdr(MI_VENC_CHN VeChn, MI_BOOL bInstant)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_VENC_ChnRes_t *pstChnRes = NULL;

    if (VeChn < 0 || VeChn >= VENC_MAX_CHN_NUM)
    {
        return MI_ERR_VENC_INVALID_CHNID;
    }

    pstChnRes = _MI_VENC_GetChnResHandle(VeChn);
    if (!pstChnRes || !pstChnRes->bCreate)
    {
        DBG_WRN(10831, "CH%2d is not created.\n", VeChn);
        return MI_ERR_VENC_UNEXIST;
    }

    CamOsTsemDown(&pstChnRes->semLock);

    if (!pstChnRes->bStart)
    {
        CamOsTsemUp(&pstChnRes->semLock);
        return MI_ERR_VENC_CHN_NOT_STARTED;
    }

    if (pstChnRes->stChnAttr.stVeAttr.eType != E_MI_VENC_MODTYPE_H264E
        && pstChnRes->stChnAttr.stVeAttr.eType != E_MI_VENC_MODTYPE_H265E)
    {
        CamOsTsemUp(&pstChnRes->semLock);
        return MI_ERR_VENC_NOT_SUPPORT;
    }

    pstChnRes->bRequestIdr = TRUE;
    pstChnRes->bRequestIdrInstant = bInstant;
    if (bInstant)
        _MI_VENC_ReleaseRingPoolRecords(pstChnRes);

    CamOsTsemUp(&pstChnRes->semLock);
    return s32Ret;
}

MI_S32 MI_VENC_IMPL_EnableIdr(MI_VENC_CHN VeChn, MI_BOOL bEnableIdr)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_VENC_ChnRes_t *pstChnRes = NULL;

    if (VeChn < 0 || VeChn >= VENC_MAX_CHN_NUM)
    {
        return MI_ERR_VENC_INVALID_CHNID;
    }

    pstChnRes = _MI_VENC_GetChnResHandle(VeChn);
    if (!pstChnRes || !pstChnRes->bCreate)
    {
        DBG_WRN(10871, "CH%2d is not created.\n", VeChn);
        return MI_ERR_VENC_UNEXIST;
    }

    CamOsTsemDown(&pstChnRes->semLock);
    pstChnRes->bEnableIdr = bEnableIdr;
    pstChnRes->bRequestEnableIdr = TRUE;
    CamOsTsemUp(&pstChnRes->semLock);

    return s32Ret;
}

MI_S32 MI_VENC_IMPL_SetH264IdrPicId(MI_VENC_CHN VeChn, MI_VENC_H264IdrPicIdCfg_t *pstH264eIdrPicIdCfg)
{
    return MI_ERR_VENC_NOT_SUPPORT;
}

MI_S32 MI_VENC_IMPL_GetH264IdrPicId(MI_VENC_CHN VeChn, MI_VENC_H264IdrPicIdCfg_t *pstH264eIdrPicIdCfg)
{
    return MI_ERR_VENC_NOT_SUPPORT;
}

MI_S32 MI_VENC_IMPL_GetPollData(MI_VENC_CHN VeChn, void **pPrivate)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_VENC_ChnRes_t *pstChnRes = NULL;

    if (VeChn < 0 || VeChn >= VENC_MAX_CHN_NUM)
    {
        return MI_ERR_VENC_INVALID_CHNID;
    }

    pstChnRes = _MI_VENC_GetChnResHandle(VeChn);
    if (!pstChnRes || !pstChnRes->bCreate)
    {
        DBG_WRN(10904, "CH%2d is not created.\n", VeChn);
        return MI_ERR_VENC_UNEXIST;
    }

    CamOsTsemDown(&pstChnRes->stPollSemlock);
    if (!pstChnRes->pstPollFile)
    {
        if (MI_COMMON_CreatePoll(&pstChnRes->pstPollFile, _MI_VENC_IMPL_PollFdState, _MI_VENC_IMPL_ReleaseFd) != MI_SUCCESS)
        {
            CamOsTsemUp(&pstChnRes->stPollSemlock);
            return MI_ERR_VENC_NOMEM;
        }
        pstChnRes->pstPollFile->private = pstChnRes;
    }
    /* the file is there already when another program asked before */
    *pPrivate = pstChnRes->pstPollFile;
    CamOsTsemUp(&pstChnRes->stPollSemlock);

    return s32Ret;
}

MI_S32 MI_VENC_IMPL_PutPollData(MI_VENC_CHN VeChn)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_VENC_ChnRes_t *pstChnRes = NULL;

    if (VeChn < 0 || VeChn >= VENC_MAX_CHN_NUM)
    {
        return MI_ERR_VENC_INVALID_CHNID;
    }

    pstChnRes = _MI_VENC_GetChnResHandle(VeChn);
    if (!pstChnRes)
    {
        DBG_WRN(10932, "CH%2d is not created.\n", VeChn);
        return MI_ERR_VENC_UNEXIST;
    }

    _MI_VENC_DetachPollFile(pstChnRes);

    return s32Ret;
}

MI_S32 MI_VENC_IMPL_GetRingPoolHandle(MI_VENC_CHN VeChn, MI_HANDLE *pHandle)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_VENC_ChnRes_t *pstChnRes = NULL;

    if (VeChn < 0 || VeChn >= VENC_MAX_CHN_NUM)
    {
        return MI_ERR_VENC_INVALID_CHNID;
    }

    if (!pHandle)
    {
        return MI_ERR_VENC_NULL_PTR;
    }

    pstChnRes = _MI_VENC_GetChnResHandle(VeChn);
    if (!pstChnRes || !pstChnRes->bCreate)
    {
        DBG_WRN(10963, "CH%2d is not created.\n", VeChn);
        return MI_ERR_VENC_UNEXIST;
    }

    CamOsTsemDown(&pstChnRes->semLock);
    if (!pstChnRes->bNextFreehtmpRingPoolHandle)
        *pHandle = (MI_HANDLE)pstChnRes->hRingPoolHandle;
    else
        *pHandle = (MI_HANDLE)pstChnRes->htmpRingPoolHandle;

    if (!*pHandle)
    {
        DBG_ERR(10973, "ring pool handle is NULL\n");
        CamOsTsemUp(&pstChnRes->semLock);
        return MI_ERR_VENC_NULL_PTR;
    }
    CamOsTsemUp(&pstChnRes->semLock);

    return s32Ret;
}

MI_S32 MI_VENC_IMPL_SetRoiCfg(MI_VENC_CHN VeChn, MI_VENC_RoiCfg_t *pstVencRoiCfg)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_VENC_ChnRes_t *pstChnRes = NULL;
    MHAL_VENC_RoiCfg_t *pstMhalRoi = NULL;
    MI_PHY phyAddr = 0;
    char szBufName[32] = {0};
    MI_U32 u32PicWidth = 0, u32PicHeight = 0;
    MI_U32 u32MaxSize;
    MI_VENC_Dev_e eDevType;
    MI_VENC_DevRes_t *pstDevRes;

    if (VeChn < 0 || VeChn >= VENC_MAX_CHN_NUM)
    {
        return MI_ERR_VENC_INVALID_CHNID;
    }

    pstChnRes = _MI_VENC_GetChnResHandle(VeChn);
    if (!pstChnRes || !pstChnRes->bCreate)
    {
        DBG_WRN(11002, "CH%2d is not created.\n", VeChn);
        return MI_ERR_VENC_UNEXIST;
    }

    CamOsTsemDown(&pstChnRes->semLock);

    if (pstVencRoiCfg->u32Index >= ARRAY_SIZE(pstChnRes->astRoiCfg))
    {
        CamOsTsemUp(&pstChnRes->semLock);
        return MI_ERR_VENC_ILLEGAL_PARAM;
    }

    pstDevRes = pstChnRes->pstDevRes;
    if (!pstDevRes)
    {
        CamOsTsemUp(&pstChnRes->semLock);
        return MI_ERR_VENC_NOTREADY;
    }

    eDevType = _MI_VENC_MappingModType(pstChnRes->stChnAttr.stVeAttr.eType);
    if (eDevType == E_MI_VENC_DEV_MAX)
    {
        DBG_ERR(11023, "Dev type error.\n");
        CamOsTsemUp(&pstChnRes->semLock);
        return MI_ERR_VENC_ILLEGAL_PARAM;
    }

    s32Ret = _MI_VENC_GetResolution(&pstChnRes->stChnAttr, &u32PicWidth, &u32PicHeight);
    if (s32Ret != MI_SUCCESS)
    {
        DBG_ERR(11031, "Unable to get resolution\n");
        CamOsTsemUp(&pstChnRes->semLock);
        return MI_ERR_VENC_ILLEGAL_PARAM;
    }

    if (pstVencRoiCfg->stRect.u32Left > u32PicWidth || pstVencRoiCfg->stRect.u32Top > u32PicHeight
        || pstVencRoiCfg->stRect.u32Left + pstVencRoiCfg->stRect.u32Width > u32PicWidth
        || pstVencRoiCfg->stRect.u32Top + pstVencRoiCfg->stRect.u32Height > u32PicHeight)
    {
        DBG_ERR(11039, "ROI(x:%u, y:%u, w:%u, h:%u) out range of picture resolution(%ux%u)\n", pstVencRoiCfg->stRect.u32Left, pstVencRoiCfg->stRect.u32Top,
                pstVencRoiCfg->stRect.u32Width, pstVencRoiCfg->stRect.u32Height, u32PicWidth, u32PicHeight);
        CamOsTsemUp(&pstChnRes->semLock);
        return MI_ERR_VENC_ILLEGAL_PARAM;
    }

    if (pstChnRes->stChnAttr.stVeAttr.eType == E_MI_VENC_MODTYPE_H264E)
    {
        if ((pstVencRoiCfg->stRect.u32Top & 0xF) && (pstVencRoiCfg->stRect.u32Left & 0xF)
            && (pstVencRoiCfg->stRect.u32Width & 0xF) && (pstVencRoiCfg->stRect.u32Height & 0xF))
        {
            DBG_ERR(11051, "All members in H.264 ROI Rect(x:%u, y:%u, w:%u, h:%u) must be 16-aligned\n", pstVencRoiCfg->stRect.u32Left, pstVencRoiCfg->stRect.u32Top,
                    pstVencRoiCfg->stRect.u32Width, pstVencRoiCfg->stRect.u32Height);
            CamOsTsemUp(&pstChnRes->semLock);
            return MI_ERR_VENC_ILLEGAL_PARAM;
        }
    }
    else if (pstChnRes->stChnAttr.stVeAttr.eType == E_MI_VENC_MODTYPE_H265E)
    {
        if ((pstVencRoiCfg->stRect.u32Top & 0x1F) && (pstVencRoiCfg->stRect.u32Left & 0x1F)
            && (pstVencRoiCfg->stRect.u32Width & 0x1F) && (pstVencRoiCfg->stRect.u32Height & 0x1F))
        {
            DBG_ERR(11062, "All members in H.265 ROI Rect(x:%u, y:%u, w:%u, h:%u) must be 32-aligned\n", pstVencRoiCfg->stRect.u32Left, pstVencRoiCfg->stRect.u32Top,
                    pstVencRoiCfg->stRect.u32Width, pstVencRoiCfg->stRect.u32Height);
            CamOsTsemUp(&pstChnRes->semLock);
            return MI_ERR_VENC_ILLEGAL_PARAM;
        }
    }
    else
    {
        CamOsTsemUp(&pstChnRes->semLock);
        return MI_ERR_VENC_NOT_SUPPORT;
    }

    if (_eCurrChipIdx >= E_MI_SYS_CHIP_IDX_I6E)
    {
        if (pstVencRoiCfg->bAbsQp == TRUE)
        {
            DBG_ERR(11078, "the current chip does not support absolute qp\n");
            CamOsTsemUp(&pstChnRes->semLock);
            return MI_ERR_VENC_ILLEGAL_PARAM;
        }

        if (pstVencRoiCfg->s32Qp > pstDevRes->astSWSpec[eDevType].s32RelativeQpMax
            || pstVencRoiCfg->s32Qp < pstDevRes->astSWSpec[eDevType].s32RelativeQpMin)
        {
            DBG_ERR(11085, "the relative qp must be in the range of [%d, %d]\n",
                    pstDevRes->astSWSpec[eDevType].s32RelativeQpMin, pstDevRes->astSWSpec[eDevType].s32RelativeQpMax);
            CamOsTsemUp(&pstChnRes->semLock);
            return MI_ERR_VENC_ILLEGAL_PARAM;
        }
    }
    else
    {
        if (pstVencRoiCfg->bAbsQp == TRUE)
        {
            if ((MI_U32)pstVencRoiCfg->s32Qp > pstDevRes->astSWSpec[eDevType].u32MaxQp
                || (MI_U32)pstVencRoiCfg->s32Qp < pstDevRes->astSWSpec[eDevType].u32MinQp)
            {
                DBG_ERR(11098, "the relative qp must be in the range of [%d, %d]\n",
                        pstDevRes->astSWSpec[eDevType].s32RelativeQpMin, pstDevRes->astSWSpec[eDevType].s32RelativeQpMax);
                CamOsTsemUp(&pstChnRes->semLock);
                return MI_ERR_VENC_ILLEGAL_PARAM;
            }
        }
        else
        {
            if (pstVencRoiCfg->s32Qp > pstDevRes->astSWSpec[eDevType].s32RelativeQpMax
                || pstVencRoiCfg->s32Qp < pstDevRes->astSWSpec[eDevType].s32RelativeQpMin)
            {
                DBG_ERR(11109, "the absolute qp must be in the range of [%d, %d]\n",
                        pstDevRes->astSWSpec[eDevType].u32MinQp, pstDevRes->astSWSpec[eDevType].u32MaxQp);
                CamOsTsemUp(&pstChnRes->semLock);
                return MI_ERR_VENC_ILLEGAL_PARAM;
            }
        }
    }

    pstMhalRoi = &pstChnRes->astRoiCfg[pstVencRoiCfg->u32Index];
    *pstMhalRoi = (MHAL_VENC_RoiCfg_t){.stVerCtl = {.u32Size = sizeof(MHAL_VENC_RoiCfg_t), .u32Version = 2}};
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
            DBG_ERR(11138, "chn[%d] type[%d] Get cust map size error\n", pstChnRes->u32ChnId, pstChnRes->eDevType);
            CamOsTsemUp(&pstChnRes->semLock);
            return MI_ERR_VENC_ILLEGAL_PARAM;
        }

        CamOsSnprintf(szBufName, sizeof(szBufName), "venc-map-%d-%d", pstChnRes->u32ChnId, 0);
        s32Ret = mi_sys_PrivateDevChnHeapAlloc(E_MI_MODULE_ID_VENC, pstChnRes->pstDevRes->u32DevId, VeChn, (MI_U8 *)szBufName,
                                               u32MaxSize, &phyAddr, FALSE);
        if (s32Ret == MI_SUCCESS)
        {
            pstChnRes->stCustMap[0].phyAddr = phyAddr;
            pstChnRes->stCustMap[0].pVirAddr = mi_sys_Vmap(phyAddr, u32MaxSize, FALSE);
            pstChnRes->stCustMap[0].bAvailable = TRUE;
            pstChnRes->stCustMap[0].u32RefCnt = 0;
            pstChnRes->bSetCusMap = TRUE;
        }
        else
        {
            DBG_ERR(11154, "mi_sys_PrivateDevChnHeapAlloc error\n");
            CamOsTsemUp(&pstChnRes->semLock);
            return s32Ret;
        }

        CamOsTsemUp(&pstChnRes->semLock);
        CamOsConditionTimedWait(&pstChnRes->CustMapWaitqueue, !pstChnRes->bSetCusMap, 100);
        CamOsTsemDown(&pstChnRes->semLock);
    }

    if (pstChnRes->bStart)
        s32Ret = _MI_VENC_SetRoiCfg(pstChnRes, pstVencRoiCfg->u32Index);

    CamOsTsemUp(&pstChnRes->semLock);
    return s32Ret;
}

MI_S32 MI_VENC_IMPL_GetRoiCfg(MI_VENC_CHN VeChn, MI_U32 u32Index, MI_VENC_RoiCfg_t *pstVencRoiCfg)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_VENC_ChnRes_t *pstChnRes = NULL;
    MHAL_VENC_RoiCfg_t stVencRoiCfg;
    MHAL_VENC_IDX eMhalIndex;

    if (!pstVencRoiCfg)
    {
        return MI_ERR_VENC_NULL_PTR;
    }
    if (VeChn < 0 || VeChn >= VENC_MAX_CHN_NUM)
    {
        return MI_ERR_VENC_INVALID_CHNID;
    }

    pstChnRes = _MI_VENC_GetChnResHandle(VeChn);
    if (!pstChnRes || !pstChnRes->bCreate)
    {
        DBG_WRN(11194, "CH%2d is not created.\n", VeChn);
        return MI_ERR_VENC_UNEXIST;
    }

    CamOsTsemDown(&pstChnRes->semLock);

    if (u32Index >= ARRAY_SIZE(pstChnRes->astRoiCfg))
    {
        CamOsTsemUp(&pstChnRes->semLock);
        return MI_ERR_VENC_ILLEGAL_PARAM;
    }

    if (pstChnRes->bStart)
    {
        MHAL_VENC_INIT_PARAM(MHAL_VENC_RoiCfg_t, stVencRoiCfg, 2);
        stVencRoiCfg.eRoiMode = E_MHAL_VENC_ROI_MODE_ROIAREA;
        eMhalIndex = E_MHAL_VENC_ROI;
        if (pstChnRes->stChnAttr.stVeAttr.eType == E_MI_VENC_MODTYPE_H264E)
        {
            eMhalIndex = E_MHAL_VENC_264_ROI;
        }
        else if (pstChnRes->stChnAttr.stVeAttr.eType == E_MI_VENC_MODTYPE_H265E)
        {
            eMhalIndex = E_MHAL_VENC_265_ROI;
        }

        stVencRoiCfg.stAttrRoiArea.u32Index = u32Index;
        s32Ret = MHAL_VENC_GetParam(pstChnRes, eMhalIndex, &stVencRoiCfg);
        if (s32Ret != MI_SUCCESS)
        {
            DBG_ERR(11220, "Get Param err 0x%X.\n", s32Ret);
            CamOsTsemUp(&pstChnRes->semLock);
            return MI_ERR_VENC_UNDEFINED;
        }

        pstVencRoiCfg->u32Index = stVencRoiCfg.stAttrRoiArea.u32Index;
        pstVencRoiCfg->bEnable = stVencRoiCfg.stAttrRoiArea.bEnable;
        pstVencRoiCfg->s32Qp = stVencRoiCfg.stAttrRoiArea.s32Qp;
        pstVencRoiCfg->bAbsQp = stVencRoiCfg.stAttrRoiArea.bAbsQp;
        pstVencRoiCfg->stRect.u32Height = stVencRoiCfg.stAttrRoiArea.stRect.u32H;
        pstVencRoiCfg->stRect.u32Width = stVencRoiCfg.stAttrRoiArea.stRect.u32W;
        pstVencRoiCfg->stRect.u32Left = stVencRoiCfg.stAttrRoiArea.stRect.u32X;
        pstVencRoiCfg->stRect.u32Top = stVencRoiCfg.stAttrRoiArea.stRect.u32Y;
    }
    else
    {
        pstVencRoiCfg->u32Index = u32Index;
        pstVencRoiCfg->bEnable = pstChnRes->astRoiCfg[u32Index].stAttrRoiArea.bEnable;
        pstVencRoiCfg->s32Qp = pstChnRes->astRoiCfg[u32Index].stAttrRoiArea.s32Qp;
        pstVencRoiCfg->bAbsQp = pstChnRes->astRoiCfg[u32Index].stAttrRoiArea.bAbsQp;
        pstVencRoiCfg->stRect.u32Height = pstChnRes->astRoiCfg[u32Index].stAttrRoiArea.stRect.u32H;
        pstVencRoiCfg->stRect.u32Width = pstChnRes->astRoiCfg[u32Index].stAttrRoiArea.stRect.u32W;
        pstVencRoiCfg->stRect.u32Left = pstChnRes->astRoiCfg[u32Index].stAttrRoiArea.stRect.u32X;
        pstVencRoiCfg->stRect.u32Top = pstChnRes->astRoiCfg[u32Index].stAttrRoiArea.stRect.u32Y;
    }

    CamOsTsemUp(&pstChnRes->semLock);
    return s32Ret;
}

MI_S32 MI_VENC_IMPL_SetRoiBgFrameRate(MI_VENC_CHN VeChn, MI_VENC_RoiBgFrameRate_t *pstRoiBgFrmRate)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_VENC_ChnRes_t *pstChnRes = NULL;
    MHAL_VENC_RoiCfg_t stVencRoiCfg;
    MHAL_VENC_IDX eMhalIndex;

    if (!pstRoiBgFrmRate)
    {
        return MI_ERR_VENC_NULL_PTR;
    }
    if (VeChn < 0 || VeChn >= VENC_MAX_CHN_NUM)
    {
        return MI_ERR_VENC_INVALID_CHNID;
    }

    pstChnRes = _MI_VENC_GetChnResHandle(VeChn);
    if (!pstChnRes || !pstChnRes->bCreate)
    {
        DBG_WRN(11270, "CH%2d is not created.\n", VeChn);
        return MI_ERR_VENC_UNEXIST;
    }

    CamOsTsemDown(&pstChnRes->semLock);

    s32Ret = _MI_VENC_GetRoiCfg(pstChnRes, E_MHAL_VENC_ROI_MODE_BGFPS, &stVencRoiCfg);
    if (s32Ret != MI_SUCCESS)
    {
        DBG_ERR(11277, "Unable to get RoiCfg %X\n", s32Ret);
        CamOsTsemUp(&pstChnRes->semLock);
        return s32Ret;
    }

    if (!pstChnRes->bStart)
    {
        CamOsTsemUp(&pstChnRes->semLock);
        return MI_ERR_VENC_NOT_PERM;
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
        DBG_ERR(11297, "Only H.264/H.265 are supported.\n");
        CamOsTsemUp(&pstChnRes->semLock);
        return MI_ERR_VENC_NOT_PERM;
    }

    stVencRoiCfg.RoiBgCtl.u32SrcFrmRate = pstRoiBgFrmRate->s32SrcFrmRate;
    stVencRoiCfg.RoiBgCtl.u32DstFrmRate = pstRoiBgFrmRate->s32DstFrmRate;
    s32Ret = MHAL_VENC_SetParam(pstChnRes, eMhalIndex, &stVencRoiCfg);
    if (s32Ret != MI_SUCCESS)
    {
        DBG_ERR(11306, "Set Param err 0x%X.\n", s32Ret);
        CamOsTsemUp(&pstChnRes->semLock);
        return MI_ERR_VENC_UNDEFINED;
    }

    CamOsTsemUp(&pstChnRes->semLock);
    return s32Ret;
}

MI_S32 MI_VENC_IMPL_GetRoiBgFrameRate(MI_VENC_CHN VeChn, MI_VENC_RoiBgFrameRate_t *pstRoiBgFrmRate)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_VENC_ChnRes_t *pstChnRes = NULL;
    MHAL_VENC_RoiCfg_t stVencRoiCfg;

    if (!pstRoiBgFrmRate)
    {
        return MI_ERR_VENC_NULL_PTR;
    }
    if (VeChn < 0 || VeChn >= VENC_MAX_CHN_NUM)
    {
        return MI_ERR_VENC_INVALID_CHNID;
    }

    pstChnRes = _MI_VENC_GetChnResHandle(VeChn);
    if (!pstChnRes || !pstChnRes->bCreate)
    {
        DBG_WRN(11334, "CH%2d is not created.\n", VeChn);
        return MI_ERR_VENC_UNEXIST;
    }

    CamOsTsemDown(&pstChnRes->semLock);

    s32Ret = _MI_VENC_GetRoiCfg(pstChnRes, E_MHAL_VENC_ROI_MODE_BGFPS, &stVencRoiCfg);
    if (s32Ret != MI_SUCCESS)
    {
        DBG_ERR(11341, "Unable to get RoiCfg %X\n", s32Ret);
        CamOsTsemUp(&pstChnRes->semLock);
        return s32Ret;
    }

    pstRoiBgFrmRate->s32SrcFrmRate = stVencRoiCfg.RoiBgCtl.u32SrcFrmRate;
    pstRoiBgFrmRate->s32DstFrmRate = stVencRoiCfg.RoiBgCtl.u32DstFrmRate;

    CamOsTsemUp(&pstChnRes->semLock);
    return s32Ret;
}

MI_S32 MI_VENC_IMPL_SetH264SliceSplit(MI_VENC_CHN VeChn, MI_VENC_ParamH264SliceSplit_t *pstSliceSplit)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_VENC_ChnRes_t *pstChnRes = NULL;
    MHAL_VENC_ParamSplit_t stH264ParamSplit;

    if (VeChn < 0 || VeChn >= VENC_MAX_CHN_NUM)
    {
        return MI_ERR_VENC_INVALID_CHNID;
    }

    pstChnRes = _MI_VENC_GetChnResHandle(VeChn);
    if (!pstChnRes || !pstChnRes->bCreate)
    {
        DBG_WRN(11367, "CH%2d is not created.\n", VeChn);
        return MI_ERR_VENC_UNEXIST;
    }

    if ((pstChnRes->pstDevRes->u32RingChnBitmap & (1 << pstChnRes->u32ChnId)) && pstSliceSplit->bSplitEnable == TRUE
        && !pstChnRes->stCtx.bByFrame)
    {
        DBG_WRN(11373, "chn%d is ringmode, can not set SplitEnable! u32RingChnBitmap:0x%x\n", VeChn,
                pstChnRes->pstDevRes->u32RingChnBitmap);
        return MI_ERR_VENC_NOT_SUPPORT;
    }

    CamOsTsemDown(&pstChnRes->semLock);

    MHAL_VENC_INIT_PARAM(MHAL_VENC_ParamSplit_t, stH264ParamSplit, 2);
    stH264ParamSplit.bSplitEnable = pstSliceSplit->bSplitEnable;
    stH264ParamSplit.u32SliceRowCount = pstSliceSplit->u32SliceRowCount;
    stH264ParamSplit.bSliceIrqEnable = !pstChnRes->stCtx.bByFrame;
    s32Ret = MHAL_VENC_SetParam(pstChnRes, E_MHAL_VENC_264_I_SPLIT_CTL, &stH264ParamSplit);
    if (s32Ret != MI_SUCCESS)
    {
        DBG_ERR(11388, "Set Param err 0x%X.\n", s32Ret);
        CamOsTsemUp(&pstChnRes->semLock);
        return MI_ERR_VENC_UNDEFINED;
    }
    pstChnRes->bSplitEnable = pstSliceSplit->bSplitEnable;
    CamOsTsemUp(&pstChnRes->semLock);
    return s32Ret;
}

MI_S32 MI_VENC_IMPL_GetH264SliceSplit(MI_VENC_CHN VeChn, MI_VENC_ParamH264SliceSplit_t *pstSliceSplit)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_VENC_ChnRes_t *pstChnRes = NULL;
    MHAL_VENC_ParamSplit_t stH264ParamSplit;

    if (!pstSliceSplit)
    {
        return MI_ERR_VENC_NULL_PTR;
    }
    if (VeChn < 0 || VeChn >= VENC_MAX_CHN_NUM)
    {
        return MI_ERR_VENC_INVALID_CHNID;
    }

    pstChnRes = _MI_VENC_GetChnResHandle(VeChn);
    if (!pstChnRes || !pstChnRes->bCreate)
    {
        DBG_WRN(11417, "CH%2d is not created.\n", VeChn);
        return MI_ERR_VENC_UNEXIST;
    }

    CamOsTsemDown(&pstChnRes->semLock);

    MHAL_VENC_INIT_PARAM(MHAL_VENC_ParamSplit_t, stH264ParamSplit, 2);
    s32Ret = MHAL_VENC_GetParam(pstChnRes, E_MHAL_VENC_264_I_SPLIT_CTL, &stH264ParamSplit);
    if (s32Ret != MI_SUCCESS)
    {
        DBG_ERR(11426, "Get Param err 0x%X.\n", s32Ret);
        CamOsTsemUp(&pstChnRes->semLock);
        return MI_ERR_VENC_UNDEFINED;
    }
    pstSliceSplit->bSplitEnable = stH264ParamSplit.bSplitEnable;
    pstSliceSplit->u32SliceRowCount = stH264ParamSplit.u32SliceRowCount;
    pstChnRes->bSplitEnable = pstSliceSplit->bSplitEnable;
    CamOsTsemUp(&pstChnRes->semLock);
    return s32Ret;
}

MI_S32 MI_VENC_IMPL_SetH264InterPred(MI_VENC_CHN VeChn, MI_VENC_ParamH264InterPred_t *pstH264InterPred)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_VENC_ChnRes_t *pstChnRes = NULL;
    MHAL_VENC_ParamH264InterPred_t stH264InterPred;

    if (VeChn < 0 || VeChn >= VENC_MAX_CHN_NUM)
    {
        return MI_ERR_VENC_INVALID_CHNID;
    }

    pstChnRes = _MI_VENC_GetChnResHandle(VeChn);
    if (!pstChnRes || !pstChnRes->bCreate)
    {
        DBG_WRN(11454, "CH%2d is not created.\n", VeChn);
        return MI_ERR_VENC_UNEXIST;
    }

    CamOsTsemDown(&pstChnRes->semLock);

    MHAL_VENC_INIT_PARAM(MHAL_VENC_ParamH264InterPred_t, stH264InterPred, 1);
    stH264InterPred.u32HWSize = pstH264InterPred->u32HWSize;
    stH264InterPred.u32VWSize = pstH264InterPred->u32VWSize;
    stH264InterPred.bInter16x16PredEn = pstH264InterPred->bInter16x16PredEn;
    stH264InterPred.bInter16x8PredEn = pstH264InterPred->bInter16x8PredEn;
    stH264InterPred.bInter8x16PredEn = pstH264InterPred->bInter8x16PredEn;
    stH264InterPred.bInter8x8PredEn = pstH264InterPred->bInter8x8PredEn;
    stH264InterPred.bInter8x4PredEn = pstH264InterPred->bInter8x4PredEn;
    stH264InterPred.bInter4x8PredEn = pstH264InterPred->bInter4x8PredEn;
    stH264InterPred.bInter4x4PredEn = pstH264InterPred->bInter4x4PredEn;
    stH264InterPred.bExtedgeEn = pstH264InterPred->bExtedgeEn;
    s32Ret = MHAL_VENC_SetParam(pstChnRes, E_MHAL_VENC_264_INTER_PRED, &stH264InterPred);
    if (s32Ret != MI_SUCCESS)
    {
        DBG_ERR(11475, "Set Param err 0x%X.\n", s32Ret);
        CamOsTsemUp(&pstChnRes->semLock);
        return MI_ERR_VENC_UNDEFINED;
    }
    CamOsTsemUp(&pstChnRes->semLock);
    return s32Ret;
}

MI_S32 MI_VENC_IMPL_GetH264InterPred(MI_VENC_CHN VeChn, MI_VENC_ParamH264InterPred_t *pstH264InterPred)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_VENC_ChnRes_t *pstChnRes = NULL;
    MHAL_VENC_ParamH264InterPred_t stH264InterPred;

    if (!pstH264InterPred)
    {
        return MI_ERR_VENC_NULL_PTR;
    }
    if (VeChn < 0 || VeChn >= VENC_MAX_CHN_NUM)
    {
        return MI_ERR_VENC_INVALID_CHNID;
    }

    pstChnRes = _MI_VENC_GetChnResHandle(VeChn);
    if (!pstChnRes || !pstChnRes->bCreate)
    {
        DBG_WRN(11503, "CH%2d is not created.\n", VeChn);
        return MI_ERR_VENC_UNEXIST;
    }

    CamOsTsemDown(&pstChnRes->semLock);

    MHAL_VENC_INIT_PARAM(MHAL_VENC_ParamH264InterPred_t, stH264InterPred, 1);
    s32Ret = MHAL_VENC_GetParam(pstChnRes, E_MHAL_VENC_264_INTER_PRED, &stH264InterPred);
    if (s32Ret != MI_SUCCESS)
    {
        DBG_ERR(11512, "Get Param err 0x%X.\n", s32Ret);
        CamOsTsemUp(&pstChnRes->semLock);
        return MI_ERR_VENC_UNDEFINED;
    }
    pstH264InterPred->u32HWSize = stH264InterPred.u32HWSize;
    pstH264InterPred->u32VWSize = stH264InterPred.u32VWSize;
    pstH264InterPred->bInter16x16PredEn = stH264InterPred.bInter16x16PredEn;
    pstH264InterPred->bInter16x8PredEn = stH264InterPred.bInter16x8PredEn;
    pstH264InterPred->bInter8x16PredEn = stH264InterPred.bInter8x16PredEn;
    pstH264InterPred->bInter8x8PredEn = stH264InterPred.bInter8x8PredEn;
    pstH264InterPred->bInter8x4PredEn = stH264InterPred.bInter8x4PredEn;
    pstH264InterPred->bInter4x8PredEn = stH264InterPred.bInter4x8PredEn;
    pstH264InterPred->bInter4x4PredEn = stH264InterPred.bInter4x4PredEn;
    pstH264InterPred->bExtedgeEn = stH264InterPred.bExtedgeEn;
    CamOsTsemUp(&pstChnRes->semLock);
    return s32Ret;
}

MI_S32 MI_VENC_IMPL_SetH264IntraPred(MI_VENC_CHN VeChn, MI_VENC_ParamH264IntraPred_t *pstH264IntraPred)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_VENC_ChnRes_t *pstChnRes = NULL;
    MHAL_VENC_ParamH264IntraPred_t stH264IntraPred;

    if (VeChn < 0 || VeChn >= VENC_MAX_CHN_NUM)
    {
        return MI_ERR_VENC_INVALID_CHNID;
    }

    pstChnRes = _MI_VENC_GetChnResHandle(VeChn);
    if (!pstChnRes || !pstChnRes->bCreate)
    {
        DBG_WRN(11547, "CH%2d is not created.\n", VeChn);
        return MI_ERR_VENC_UNEXIST;
    }

    CamOsTsemDown(&pstChnRes->semLock);

    MHAL_VENC_INIT_PARAM(MHAL_VENC_ParamH264IntraPred_t, stH264IntraPred, 1);
    stH264IntraPred.bIntra16x16PredEn = pstH264IntraPred->bIntra16x16PredEn;
    stH264IntraPred.bIntraNxNPredEn = pstH264IntraPred->bIntraNxNPredEn;
    stH264IntraPred.bConstrainedIntraPredFlag = pstH264IntraPred->bConstrainedIntraPredFlag;
    stH264IntraPred.bIpcmEn = pstH264IntraPred->bIpcmEn;
    stH264IntraPred.u32Intra16x16Penalty = pstH264IntraPred->u32Intra16x16Penalty;
    stH264IntraPred.u32Intra4x4Penalty = pstH264IntraPred->u32Intra4x4Penalty;
    stH264IntraPred.bIntraPlanarPenalty = pstH264IntraPred->bIntraPlanarPenalty;
    s32Ret = MHAL_VENC_SetParam(pstChnRes, E_MHAL_VENC_264_INTRA_PRED, &stH264IntraPred);
    if (s32Ret != MI_SUCCESS)
    {
        DBG_ERR(11565, "Set Param err 0x%X.\n", s32Ret);
        CamOsTsemUp(&pstChnRes->semLock);
        return MI_ERR_VENC_UNDEFINED;
    }
    CamOsTsemUp(&pstChnRes->semLock);
    return s32Ret;
}

MI_S32 MI_VENC_IMPL_GetH264IntraPred(MI_VENC_CHN VeChn, MI_VENC_ParamH264IntraPred_t *pstH264IntraPred)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_VENC_ChnRes_t *pstChnRes = NULL;
    MHAL_VENC_ParamH264IntraPred_t stH264IntraPred;

    if (!pstH264IntraPred)
    {
        return MI_ERR_VENC_NULL_PTR;
    }
    if (VeChn < 0 || VeChn >= VENC_MAX_CHN_NUM)
    {
        return MI_ERR_VENC_INVALID_CHNID;
    }

    pstChnRes = _MI_VENC_GetChnResHandle(VeChn);
    if (!pstChnRes || !pstChnRes->bCreate)
    {
        DBG_WRN(11593, "CH%2d is not created.\n", VeChn);
        return MI_ERR_VENC_UNEXIST;
    }

    CamOsTsemDown(&pstChnRes->semLock);

    MHAL_VENC_INIT_PARAM(MHAL_VENC_ParamH264IntraPred_t, stH264IntraPred, 1);
    s32Ret = MHAL_VENC_GetParam(pstChnRes, E_MHAL_VENC_264_INTRA_PRED, &stH264IntraPred);
    if (s32Ret != MI_SUCCESS)
    {
        DBG_ERR(11602, "Get Param err 0x%X.\n", s32Ret);
        CamOsTsemUp(&pstChnRes->semLock);
        return MI_ERR_VENC_UNDEFINED;
    }
    pstH264IntraPred->bIntra16x16PredEn = stH264IntraPred.bIntra16x16PredEn;
    pstH264IntraPred->bIntraNxNPredEn = stH264IntraPred.bIntraNxNPredEn;
    pstH264IntraPred->bConstrainedIntraPredFlag = stH264IntraPred.bConstrainedIntraPredFlag;
    pstH264IntraPred->bIpcmEn = stH264IntraPred.bIpcmEn;
    pstH264IntraPred->bIntraPlanarPenalty = stH264IntraPred.bIntraPlanarPenalty;
    pstH264IntraPred->u32Intra16x16Penalty = stH264IntraPred.u32Intra16x16Penalty;
    pstH264IntraPred->u32Intra4x4Penalty = stH264IntraPred.u32Intra4x4Penalty;
    CamOsTsemUp(&pstChnRes->semLock);
    return s32Ret;
}

MI_S32 MI_VENC_IMPL_SetH264Trans(MI_VENC_CHN VeChn, MI_VENC_ParamH264Trans_t *pstH264Trans)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MHAL_VENC_ParamH264Trans_t stH264Trans;
    MI_VENC_ChnRes_t *pstChnRes = NULL;

    if (VeChn < 0 || VeChn >= VENC_MAX_CHN_NUM)
    {
        return MI_ERR_VENC_INVALID_CHNID;
    }
    pstChnRes = _MI_VENC_GetChnResHandle(VeChn);
    if (!pstChnRes || !pstChnRes->bCreate)
    {
        DBG_WRN(11634, "CH%2d is not created.\n", VeChn);
        return MI_ERR_VENC_UNEXIST;
    }

    CamOsTsemDown(&pstChnRes->semLock);
    MHAL_VENC_INIT_PARAM(MHAL_VENC_ParamH264Trans_t, stH264Trans, 1);
    stH264Trans.u32IntraTransMode = pstH264Trans->u32IntraTransMode;
    stH264Trans.u32InterTransMode = pstH264Trans->u32InterTransMode;
    stH264Trans.s32ChromaQpIndexOffset = pstH264Trans->s32ChromaQpIndexOffset;
    s32Ret = MHAL_VENC_SetParam(pstChnRes, E_MHAL_VENC_264_TRANS, &stH264Trans);
    if (s32Ret != MI_SUCCESS)
    {
        DBG_ERR(11648, "Set Param err 0x%X.\n", s32Ret);
        CamOsTsemUp(&pstChnRes->semLock);
        return MI_ERR_VENC_UNDEFINED;
    }
    CamOsTsemUp(&pstChnRes->semLock);

    return s32Ret;
}

MI_S32 MI_VENC_IMPL_GetH264Trans(MI_VENC_CHN VeChn, MI_VENC_ParamH264Trans_t *pstH264Trans)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MHAL_VENC_ParamH264Trans_t stH264Trans;
    MI_VENC_ChnRes_t *pstChnRes = NULL;

    if (!pstH264Trans)
    {
        return MI_ERR_VENC_NULL_PTR;
    }

    if (VeChn < 0 || VeChn >= VENC_MAX_CHN_NUM)
    {
        return MI_ERR_VENC_INVALID_CHNID;
    }
    pstChnRes = _MI_VENC_GetChnResHandle(VeChn);
    if (!pstChnRes || !pstChnRes->bCreate)
    {
        DBG_WRN(11676, "CH%2d is not created.\n", VeChn);
        return MI_ERR_VENC_UNEXIST;
    }

    CamOsTsemDown(&pstChnRes->semLock);
    MHAL_VENC_INIT_PARAM(MHAL_VENC_ParamH264Trans_t, stH264Trans, 1);
    s32Ret = MHAL_VENC_GetParam(pstChnRes, E_MHAL_VENC_264_TRANS, &stH264Trans);
    if (s32Ret != MI_SUCCESS)
    {
        DBG_ERR(11685, "Get Param err 0x%X.\n", s32Ret);
        CamOsTsemUp(&pstChnRes->semLock);
        return MI_ERR_VENC_UNDEFINED;
    }
    pstH264Trans->u32IntraTransMode = stH264Trans.u32IntraTransMode;
    pstH264Trans->u32InterTransMode = stH264Trans.u32InterTransMode;
    pstH264Trans->s32ChromaQpIndexOffset = stH264Trans.s32ChromaQpIndexOffset;
    CamOsTsemUp(&pstChnRes->semLock);

    return s32Ret;
}

MI_S32 MI_VENC_IMPL_SetH264Entropy(MI_VENC_CHN VeChn, MI_VENC_ParamH264Entropy_t *pstH264EntropyEnc)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MHAL_VENC_ParamH264Entropy_t stH264Entropy;
    MI_VENC_ChnRes_t *pstChnRes = NULL;

    if (VeChn < 0 || VeChn >= VENC_MAX_CHN_NUM)
    {
        return MI_ERR_VENC_INVALID_CHNID;
    }
    pstChnRes = _MI_VENC_GetChnResHandle(VeChn);
    if (!pstChnRes || !pstChnRes->bCreate)
    {
        DBG_WRN(11713, "CH%2d is not created.\n", VeChn);
        return MI_ERR_VENC_UNEXIST;
    }

    CamOsTsemDown(&pstChnRes->semLock);
    MHAL_VENC_INIT_PARAM(MHAL_VENC_ParamH264Entropy_t, stH264Entropy, 1);
    stH264Entropy.u32EntropyEncModeI = pstH264EntropyEnc->u32EntropyEncModeI;
    stH264Entropy.u32EntropyEncModeP = pstH264EntropyEnc->u32EntropyEncModeP;
    s32Ret = MHAL_VENC_SetParam(pstChnRes, E_MHAL_VENC_264_ENTROPY, &stH264Entropy);
    if (s32Ret != MI_SUCCESS)
    {
        DBG_ERR(11725, "Set Param err 0x%X.\n", s32Ret);
        CamOsTsemUp(&pstChnRes->semLock);
        return MI_ERR_VENC_UNDEFINED;
    }
    CamOsTsemUp(&pstChnRes->semLock);

    return s32Ret;
}

MI_S32 MI_VENC_IMPL_GetH264Entropy(MI_VENC_CHN VeChn, MI_VENC_ParamH264Entropy_t *pstH264EntropyEnc)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MHAL_VENC_ParamH264Entropy_t stH264Entropy;
    MI_VENC_ChnRes_t *pstChnRes = NULL;

    if (!pstH264EntropyEnc)
    {
        return MI_ERR_VENC_NULL_PTR;
    }

    if (VeChn < 0 || VeChn >= VENC_MAX_CHN_NUM)
    {
        return MI_ERR_VENC_INVALID_CHNID;
    }
    pstChnRes = _MI_VENC_GetChnResHandle(VeChn);
    if (!pstChnRes || !pstChnRes->bCreate)
    {
        DBG_WRN(11753, "CH%2d is not created.\n", VeChn);
        return MI_ERR_VENC_UNEXIST;
    }

    CamOsTsemDown(&pstChnRes->semLock);
    MHAL_VENC_INIT_PARAM(MHAL_VENC_ParamH264Entropy_t, stH264Entropy, 1);
    s32Ret = MHAL_VENC_GetParam(pstChnRes, E_MHAL_VENC_264_ENTROPY, &stH264Entropy);
    if (s32Ret != MI_SUCCESS)
    {
        DBG_ERR(11762, "Get Param err 0x%X.\n", s32Ret);
        CamOsTsemUp(&pstChnRes->semLock);
        return MI_ERR_VENC_UNDEFINED;
    }
    pstH264EntropyEnc->u32EntropyEncModeI = stH264Entropy.u32EntropyEncModeI;
    pstH264EntropyEnc->u32EntropyEncModeP = stH264Entropy.u32EntropyEncModeP;
    CamOsTsemUp(&pstChnRes->semLock);

    return s32Ret;
}

MI_S32 MI_VENC_IMPL_SetH264Dblk(MI_VENC_CHN VeChn, MI_VENC_ParamH264Dblk_t *pstH264Dblk)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MHAL_VENC_ParamH264Dblk_t stH264Dblk;
    MI_VENC_ChnRes_t *pstChnRes = NULL;

    if (VeChn < 0 || VeChn >= VENC_MAX_CHN_NUM)
    {
        return MI_ERR_VENC_INVALID_CHNID;
    }
    pstChnRes = _MI_VENC_GetChnResHandle(VeChn);
    if (!pstChnRes || !pstChnRes->bCreate)
    {
        DBG_WRN(11789, "CH%2d is not created.\n", VeChn);
        return MI_ERR_VENC_UNEXIST;
    }

    CamOsTsemDown(&pstChnRes->semLock);
    MHAL_VENC_INIT_PARAM(MHAL_VENC_ParamH264Dblk_t, stH264Dblk, 1);
    stH264Dblk.disable_deblocking_filter_idc = pstH264Dblk->disable_deblocking_filter_idc;
    stH264Dblk.slice_alpha_c0_offset_div2 = pstH264Dblk->slice_alpha_c0_offset_div2;
    stH264Dblk.slice_beta_offset_div2 = pstH264Dblk->slice_beta_offset_div2;
    s32Ret = MHAL_VENC_SetParam(pstChnRes, E_MHAL_VENC_264_DBLK, &stH264Dblk);
    if (s32Ret != MI_SUCCESS)
    {
        DBG_ERR(11803, "Set Param err 0x%X.\n", s32Ret);
        CamOsTsemUp(&pstChnRes->semLock);
        return MI_ERR_VENC_UNDEFINED;
    }
    CamOsTsemUp(&pstChnRes->semLock);

    return s32Ret;
}

MI_S32 MI_VENC_IMPL_GetH264Dblk(MI_VENC_CHN VeChn, MI_VENC_ParamH264Dblk_t *pstH264Dblk)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MHAL_VENC_ParamH264Dblk_t stH264Dblk;
    MI_VENC_ChnRes_t *pstChnRes = NULL;

    if (!pstH264Dblk)
    {
        return MI_ERR_VENC_NULL_PTR;
    }

    if (VeChn < 0 || VeChn >= VENC_MAX_CHN_NUM)
    {
        return MI_ERR_VENC_INVALID_CHNID;
    }
    pstChnRes = _MI_VENC_GetChnResHandle(VeChn);
    if (!pstChnRes || !pstChnRes->bCreate)
    {
        DBG_WRN(11831, "CH%2d is not created.\n", VeChn);
        return MI_ERR_VENC_UNEXIST;
    }

    CamOsTsemDown(&pstChnRes->semLock);
    MHAL_VENC_INIT_PARAM(MHAL_VENC_ParamH264Dblk_t, stH264Dblk, 1);
    s32Ret = MHAL_VENC_GetParam(pstChnRes, E_MHAL_VENC_264_DBLK, &stH264Dblk);
    if (s32Ret != MI_SUCCESS)
    {
        DBG_ERR(11840, "Get Param err 0x%X.\n", s32Ret);
        CamOsTsemUp(&pstChnRes->semLock);
        return MI_ERR_VENC_UNDEFINED;
    }
    pstH264Dblk->disable_deblocking_filter_idc = stH264Dblk.disable_deblocking_filter_idc;
    pstH264Dblk->slice_alpha_c0_offset_div2 = stH264Dblk.slice_alpha_c0_offset_div2;
    pstH264Dblk->slice_beta_offset_div2 = stH264Dblk.slice_beta_offset_div2;
    CamOsTsemUp(&pstChnRes->semLock);

    return s32Ret;
}

MI_S32 MI_VENC_IMPL_SetH264Vui(MI_VENC_CHN VeChn, MI_VENC_ParamH264Vui_t *pstH264Vui)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MHAL_VENC_ParamH264Vui_t *pstParamH264Vui = NULL;
    MI_VENC_ChnRes_t *pstChnRes = NULL;

    if (VeChn < 0 || VeChn >= VENC_MAX_CHN_NUM)
    {
        return MI_ERR_VENC_INVALID_CHNID;
    }
    pstChnRes = _MI_VENC_GetChnResHandle(VeChn);
    if (!pstChnRes || !pstChnRes->bCreate)
    {
        DBG_WRN(11867, "CH%2d is not created.\n", VeChn);
        return MI_ERR_VENC_UNEXIST;
    }

    CamOsTsemDown(&pstChnRes->semLock);
    if (pstChnRes->stChnAttr.stVeAttr.eType != E_MI_VENC_MODTYPE_H264E)
    {
        CamOsTsemUp(&pstChnRes->semLock);
        return MI_ERR_VENC_NOT_SUPPORT;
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


    CamOsTsemUp(&pstChnRes->semLock);
    return s32Ret;
}

MI_S32 MI_VENC_IMPL_GetH264Vui(MI_VENC_CHN VeChn, MI_VENC_ParamH264Vui_t *pstH264Vui)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MHAL_VENC_ParamH264Vui_t stH264Vui;
    MI_VENC_ChnRes_t *pstChnRes = NULL;

    if (!pstH264Vui)
    {
        return MI_ERR_VENC_NULL_PTR;
    }

    if (VeChn < 0 || VeChn >= VENC_MAX_CHN_NUM)
    {
        return MI_ERR_VENC_INVALID_CHNID;
    }
    pstChnRes = _MI_VENC_GetChnResHandle(VeChn);
    if (!pstChnRes || !pstChnRes->bCreate)
    {
        DBG_WRN(11927, "CH%2d is not created.\n", VeChn);
        return MI_ERR_VENC_UNEXIST;
    }

    CamOsTsemDown(&pstChnRes->semLock);
    MHAL_VENC_INIT_PARAM(MHAL_VENC_ParamH264Vui_t, stH264Vui, 2);
    s32Ret = MHAL_VENC_GetParam(pstChnRes, E_MHAL_VENC_264_VUI, &stH264Vui);
    if (s32Ret != MI_SUCCESS)
    {
        DBG_ERR(11936, "Get Param err 0x%X.\n", s32Ret);
        CamOsTsemUp(&pstChnRes->semLock);
        return MI_ERR_VENC_UNDEFINED;
    }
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
    CamOsTsemUp(&pstChnRes->semLock);

    return s32Ret;
}

MI_S32 MI_VENC_IMPL_SetH265SliceSplit(MI_VENC_CHN VeChn, MI_VENC_ParamH265SliceSplit_t *pstSliceSplit)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MHAL_VENC_ParamSplit_t stH265ParamSplit;
    MI_VENC_ChnRes_t *pstChnRes = NULL;

    if (VeChn < 0 || VeChn >= VENC_MAX_CHN_NUM)
    {
        return MI_ERR_VENC_INVALID_CHNID;
    }
    pstChnRes = _MI_VENC_GetChnResHandle(VeChn);
    if (!pstChnRes || !pstChnRes->bCreate)
    {
        DBG_WRN(11980, "CH%2d is not created.\n", VeChn);
        return MI_ERR_VENC_UNEXIST;
    }

    if ((pstChnRes->pstDevRes->u32RingChnBitmap & (1 << pstChnRes->u32ChnId)) && pstSliceSplit->bSplitEnable == TRUE
        && !pstChnRes->stCtx.bByFrame)
    {
        DBG_WRN(11986, "chn%d is ringmode, can not set SplitEnable! u32RingChnBitmap:0x%x\n", VeChn,
                pstChnRes->pstDevRes->u32RingChnBitmap);
        return MI_ERR_VENC_NOT_SUPPORT;
    }

    CamOsTsemDown(&pstChnRes->semLock);
    MHAL_VENC_INIT_PARAM(MHAL_VENC_ParamSplit_t, stH265ParamSplit, 2);
    stH265ParamSplit.bSplitEnable = pstSliceSplit->bSplitEnable;
    stH265ParamSplit.u32SliceRowCount = pstSliceSplit->u32SliceRowCount;
    stH265ParamSplit.bSliceIrqEnable = pstChnRes->stCtx.bByFrame ? FALSE : TRUE;
    s32Ret = MHAL_VENC_SetParam(pstChnRes, E_MHAL_VENC_265_I_SPLIT_CTL, &stH265ParamSplit);
    if (s32Ret != MI_SUCCESS)
    {
        DBG_ERR(12001, "Set Param err 0x%X.\n", s32Ret);
        CamOsTsemUp(&pstChnRes->semLock);
        return MI_ERR_VENC_UNDEFINED;
    }
    pstChnRes->bSplitEnable = pstSliceSplit->bSplitEnable;
    CamOsTsemUp(&pstChnRes->semLock);

    return s32Ret;
}

MI_S32 MI_VENC_IMPL_GetH265SliceSplit(MI_VENC_CHN VeChn, MI_VENC_ParamH265SliceSplit_t *pstSliceSplit)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MHAL_VENC_ParamSplit_t stH265ParamSplit;
    MI_VENC_ChnRes_t *pstChnRes = NULL;

    if (!pstSliceSplit)
    {
        return MI_ERR_VENC_NULL_PTR;
    }

    if (VeChn < 0 || VeChn >= VENC_MAX_CHN_NUM)
    {
        return MI_ERR_VENC_INVALID_CHNID;
    }
    pstChnRes = _MI_VENC_GetChnResHandle(VeChn);
    if (!pstChnRes || !pstChnRes->bCreate)
    {
        DBG_WRN(12030, "CH%2d is not created.\n", VeChn);
        return MI_ERR_VENC_UNEXIST;
    }

    CamOsTsemDown(&pstChnRes->semLock);
    MHAL_VENC_INIT_PARAM(MHAL_VENC_ParamSplit_t, stH265ParamSplit, 2);
    s32Ret = MHAL_VENC_GetParam(pstChnRes, E_MHAL_VENC_265_I_SPLIT_CTL, &stH265ParamSplit);
    if (s32Ret != MI_SUCCESS)
    {
        DBG_ERR(12039, "Get Param err 0x%X.\n", s32Ret);
        CamOsTsemUp(&pstChnRes->semLock);
        return MI_ERR_VENC_UNDEFINED;
    }
    pstSliceSplit->bSplitEnable = stH265ParamSplit.bSplitEnable;
    pstSliceSplit->u32SliceRowCount = stH265ParamSplit.u32SliceRowCount;
    pstChnRes->bSplitEnable = pstSliceSplit->bSplitEnable;
    CamOsTsemUp(&pstChnRes->semLock);

    return s32Ret;
}

MI_S32 MI_VENC_IMPL_SetH265InterPred(MI_VENC_CHN VeChn, MI_VENC_ParamH265InterPred_t *pstH265InterPred)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MHAL_VENC_ParamH265InterPred_t stH265InterPred;
    MI_VENC_ChnRes_t *pstChnRes = NULL;

    if (VeChn < 0 || VeChn >= VENC_MAX_CHN_NUM)
    {
        return MI_ERR_VENC_INVALID_CHNID;
    }
    pstChnRes = _MI_VENC_GetChnResHandle(VeChn);
    if (!pstChnRes || !pstChnRes->bCreate)
    {
        DBG_WRN(12067, "CH%2d is not created.\n", VeChn);
        return MI_ERR_VENC_UNEXIST;
    }

    CamOsTsemDown(&pstChnRes->semLock);
    MHAL_VENC_INIT_PARAM(MHAL_VENC_ParamH265InterPred_t, stH265InterPred, 1);
    stH265InterPred.u32HWSize = pstH265InterPred->u32HWSize;
    stH265InterPred.u32VWSize = pstH265InterPred->u32VWSize;
    stH265InterPred.bInter16x16PredEn = pstH265InterPred->bInter16x16PredEn;
    stH265InterPred.bInter16x8PredEn = pstH265InterPred->bInter16x8PredEn;
    stH265InterPred.bInter8x16PredEn = pstH265InterPred->bInter8x16PredEn;
    stH265InterPred.bInter8x8PredEn = pstH265InterPred->bInter8x8PredEn;
    stH265InterPred.bInter8x4PredEn = pstH265InterPred->bInter8x4PredEn;
    stH265InterPred.bInter4x8PredEn = pstH265InterPred->bInter4x8PredEn;
    stH265InterPred.bInter4x4PredEn = pstH265InterPred->bInter4x4PredEn;
    stH265InterPred.u32Inter32x32Penalty = pstH265InterPred->u32Inter32x32Penalty;
    stH265InterPred.u32Inter16x16Penalty = pstH265InterPred->u32Inter16x16Penalty;
    stH265InterPred.u32Inter8x8Penalty = pstH265InterPred->u32Inter8x8Penalty;
    stH265InterPred.bExtedgeEn = pstH265InterPred->bExtedgeEn;
    s32Ret = MHAL_VENC_SetParam(pstChnRes, E_MHAL_VENC_265_INTER_PRED, &stH265InterPred);
    if (s32Ret != MI_SUCCESS)
    {
        DBG_ERR(12091, "Set Param err 0x%X.\n", s32Ret);
        CamOsTsemUp(&pstChnRes->semLock);
        return MI_ERR_VENC_UNDEFINED;
    }
    CamOsTsemUp(&pstChnRes->semLock);

    return s32Ret;
}

MI_S32 MI_VENC_IMPL_GetH265InterPred(MI_VENC_CHN VeChn, MI_VENC_ParamH265InterPred_t *pstH265InterPred)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MHAL_VENC_ParamH265InterPred_t stH265InterPred;
    MI_VENC_ChnRes_t *pstChnRes = NULL;

    if (VeChn < 0 || VeChn >= VENC_MAX_CHN_NUM)
    {
        return MI_ERR_VENC_INVALID_CHNID;
    }
    pstChnRes = _MI_VENC_GetChnResHandle(VeChn);
    if (!pstChnRes || !pstChnRes->bCreate)
    {
        DBG_WRN(12115, "CH%2d is not created.\n", VeChn);
        return MI_ERR_VENC_UNEXIST;
    }

    CamOsTsemDown(&pstChnRes->semLock);
    MHAL_VENC_INIT_PARAM(MHAL_VENC_ParamH265InterPred_t, stH265InterPred, 1);
    s32Ret = MHAL_VENC_GetParam(pstChnRes, E_MHAL_VENC_265_INTER_PRED, &stH265InterPred);
    if (s32Ret != MI_SUCCESS)
    {
        DBG_ERR(12124, "Get Param err 0x%X.\n", s32Ret);
        CamOsTsemUp(&pstChnRes->semLock);
        return MI_ERR_VENC_UNDEFINED;
    }
    pstH265InterPred->u32HWSize = stH265InterPred.u32HWSize;
    pstH265InterPred->u32VWSize = stH265InterPred.u32VWSize;
    pstH265InterPred->bInter16x16PredEn = stH265InterPred.bInter16x16PredEn;
    pstH265InterPred->bInter16x8PredEn = stH265InterPred.bInter16x8PredEn;
    pstH265InterPred->bInter8x16PredEn = stH265InterPred.bInter8x16PredEn;
    pstH265InterPred->bInter8x8PredEn = stH265InterPred.bInter8x8PredEn;
    pstH265InterPred->bInter8x4PredEn = stH265InterPred.bInter8x4PredEn;
    pstH265InterPred->bInter4x8PredEn = stH265InterPred.bInter4x8PredEn;
    pstH265InterPred->bInter4x4PredEn = stH265InterPred.bInter4x4PredEn;
    pstH265InterPred->u32Inter32x32Penalty = stH265InterPred.u32Inter32x32Penalty;
    pstH265InterPred->u32Inter16x16Penalty = stH265InterPred.u32Inter16x16Penalty;
    pstH265InterPred->u32Inter8x8Penalty = stH265InterPred.u32Inter8x8Penalty;
    pstH265InterPred->bExtedgeEn = stH265InterPred.bExtedgeEn;
    CamOsTsemUp(&pstChnRes->semLock);

    return s32Ret;
}

MI_S32 MI_VENC_IMPL_SetH265IntraPred(MI_VENC_CHN VeChn, MI_VENC_ParamH265IntraPred_t *pstH265IntraPred)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MHAL_VENC_ParamH265IntraPred_t stH265IntraPred;
    MI_VENC_ChnRes_t *pstChnRes = NULL;

    if (VeChn < 0 || VeChn >= VENC_MAX_CHN_NUM)
    {
        return MI_ERR_VENC_INVALID_CHNID;
    }
    pstChnRes = _MI_VENC_GetChnResHandle(VeChn);
    if (!pstChnRes || !pstChnRes->bCreate)
    {
        DBG_WRN(12162, "CH%2d is not created.\n", VeChn);
        return MI_ERR_VENC_UNEXIST;
    }

    CamOsTsemDown(&pstChnRes->semLock);
    MHAL_VENC_INIT_PARAM(MHAL_VENC_ParamH265IntraPred_t, stH265IntraPred, 1);
    stH265IntraPred.bIntra32x32PredEn = pstH265IntraPred->bIntra32x32PredEn;
    stH265IntraPred.bIntra16x16PredEn = pstH265IntraPred->bIntra16x16PredEn;
    stH265IntraPred.bIntra8x8PredEn = pstH265IntraPred->bIntra8x8PredEn;
    stH265IntraPred.bConstrainedIntraPredFlag = pstH265IntraPred->bConstrainedIntraPredFlag;
    stH265IntraPred.u32Intra32x32Penalty = pstH265IntraPred->u32Intra32x32Penalty;
    stH265IntraPred.u32Intra16x16Penalty = pstH265IntraPred->u32Intra16x16Penalty;
    stH265IntraPred.u32Intra8x8Penalty = pstH265IntraPred->u32Intra8x8Penalty;
    s32Ret = MHAL_VENC_SetParam(pstChnRes, E_MHAL_VENC_265_INTRA_PRED, &stH265IntraPred);
    if (s32Ret != MI_SUCCESS)
    {
        DBG_ERR(12180, "Set Param err 0x%X.\n", s32Ret);
        CamOsTsemUp(&pstChnRes->semLock);
        return MI_ERR_VENC_UNDEFINED;
    }
    CamOsTsemUp(&pstChnRes->semLock);

    return s32Ret;
}

MI_S32 MI_VENC_IMPL_GetH265IntraPred(MI_VENC_CHN VeChn, MI_VENC_ParamH265IntraPred_t *pstH265IntraPred)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MHAL_VENC_ParamH265IntraPred_t stH265IntraPred;
    MI_VENC_ChnRes_t *pstChnRes = NULL;

    if (!pstH265IntraPred)
    {
        return MI_ERR_VENC_NULL_PTR;
    }

    if (VeChn < 0 || VeChn >= VENC_MAX_CHN_NUM)
    {
        return MI_ERR_VENC_INVALID_CHNID;
    }
    pstChnRes = _MI_VENC_GetChnResHandle(VeChn);
    if (!pstChnRes || !pstChnRes->bCreate)
    {
        DBG_WRN(12208, "CH%2d is not created.\n", VeChn);
        return MI_ERR_VENC_UNEXIST;
    }

    CamOsTsemDown(&pstChnRes->semLock);
    MHAL_VENC_INIT_PARAM(MHAL_VENC_ParamH265IntraPred_t, stH265IntraPred, 1);
    s32Ret = MHAL_VENC_GetParam(pstChnRes, E_MHAL_VENC_265_INTRA_PRED, &stH265IntraPred);
    if (s32Ret != MI_SUCCESS)
    {
        DBG_ERR(12217, "Get Param err 0x%X.\n", s32Ret);
        CamOsTsemUp(&pstChnRes->semLock);
        return MI_ERR_VENC_UNDEFINED;
    }
    pstH265IntraPred->bIntra32x32PredEn = stH265IntraPred.bIntra32x32PredEn;
    pstH265IntraPred->bIntra16x16PredEn = stH265IntraPred.bIntra16x16PredEn;
    pstH265IntraPred->bIntra8x8PredEn = stH265IntraPred.bIntra8x8PredEn;
    pstH265IntraPred->u32Intra32x32Penalty = stH265IntraPred.u32Intra32x32Penalty;
    pstH265IntraPred->u32Intra16x16Penalty = stH265IntraPred.u32Intra16x16Penalty;
    pstH265IntraPred->u32Intra8x8Penalty = stH265IntraPred.u32Intra8x8Penalty;
    CamOsTsemUp(&pstChnRes->semLock);

    return s32Ret;
}

MI_S32 MI_VENC_IMPL_SetH265Trans(MI_VENC_CHN VeChn, MI_VENC_ParamH265Trans_t *pstH265Trans)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MHAL_VENC_ParamH265Trans_t stH265Trans;
    MI_VENC_ChnRes_t *pstChnRes = NULL;

    if (VeChn < 0 || VeChn >= VENC_MAX_CHN_NUM)
    {
        return MI_ERR_VENC_INVALID_CHNID;
    }
    pstChnRes = _MI_VENC_GetChnResHandle(VeChn);
    if (!pstChnRes || !pstChnRes->bCreate)
    {
        DBG_WRN(12248, "CH%2d is not created.\n", VeChn);
        return MI_ERR_VENC_UNEXIST;
    }

    CamOsTsemDown(&pstChnRes->semLock);
    MHAL_VENC_INIT_PARAM(MHAL_VENC_ParamH265Trans_t, stH265Trans, 1);
    stH265Trans.u32IntraTransMode = pstH265Trans->u32IntraTransMode;
    stH265Trans.u32InterTransMode = pstH265Trans->u32InterTransMode;
    stH265Trans.s32ChromaQpIndexOffset = pstH265Trans->s32ChromaQpIndexOffset;
    stH265Trans.s32CbQpOffset = stH265Trans.s32ChromaQpIndexOffset;
    stH265Trans.s32CrQpOffset = stH265Trans.s32ChromaQpIndexOffset;
    s32Ret = MHAL_VENC_SetParam(pstChnRes, E_MHAL_VENC_265_TRANS, &stH265Trans);
    if (s32Ret != MI_SUCCESS)
    {
        DBG_ERR(12263, "Set Param err 0x%X.\n", s32Ret);
        CamOsTsemUp(&pstChnRes->semLock);
        return MI_ERR_VENC_UNDEFINED;
    }
    CamOsTsemUp(&pstChnRes->semLock);

    return s32Ret;
}

MI_S32 MI_VENC_IMPL_GetH265Trans(MI_VENC_CHN VeChn, MI_VENC_ParamH265Trans_t *pstH265Trans)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MHAL_VENC_ParamH265Trans_t stH265Trans;
    MI_VENC_ChnRes_t *pstChnRes = NULL;

    if (!pstH265Trans)
    {
        return MI_ERR_VENC_NULL_PTR;
    }

    if (VeChn < 0 || VeChn >= VENC_MAX_CHN_NUM)
    {
        return MI_ERR_VENC_INVALID_CHNID;
    }
    pstChnRes = _MI_VENC_GetChnResHandle(VeChn);
    if (!pstChnRes || !pstChnRes->bCreate)
    {
        DBG_WRN(12291, "CH%2d is not created.\n", VeChn);
        return MI_ERR_VENC_UNEXIST;
    }

    CamOsTsemDown(&pstChnRes->semLock);
    MHAL_VENC_INIT_PARAM(MHAL_VENC_ParamH265Trans_t, stH265Trans, 1);
    s32Ret = MHAL_VENC_GetParam(pstChnRes, E_MHAL_VENC_265_TRANS, &stH265Trans);
    if (s32Ret != MI_SUCCESS)
    {
        DBG_ERR(12300, "Get Param err 0x%X.\n", s32Ret);
        CamOsTsemUp(&pstChnRes->semLock);
        return MI_ERR_VENC_UNDEFINED;
    }
    pstH265Trans->u32IntraTransMode = stH265Trans.u32IntraTransMode;
    pstH265Trans->u32InterTransMode = stH265Trans.u32InterTransMode;
    pstH265Trans->s32ChromaQpIndexOffset = stH265Trans.s32ChromaQpIndexOffset;
    CamOsTsemUp(&pstChnRes->semLock);

    return s32Ret;
}

MI_S32 MI_VENC_IMPL_SetH265Dblk(MI_VENC_CHN VeChn, MI_VENC_ParamH265Dblk_t *pstH265Dblk)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MHAL_VENC_ParamH265Dblk_t stH265Dblk;
    MI_VENC_ChnRes_t *pstChnRes = NULL;

    if (VeChn < 0 || VeChn >= VENC_MAX_CHN_NUM)
    {
        return MI_ERR_VENC_INVALID_CHNID;
    }
    pstChnRes = _MI_VENC_GetChnResHandle(VeChn);
    if (!pstChnRes || !pstChnRes->bCreate)
    {
        DBG_WRN(12328, "CH%2d is not created.\n", VeChn);
        return MI_ERR_VENC_UNEXIST;
    }

    CamOsTsemDown(&pstChnRes->semLock);
    MHAL_VENC_INIT_PARAM(MHAL_VENC_ParamH265Dblk_t, stH265Dblk, 1);
    stH265Dblk.disable_deblocking_filter_idc = pstH265Dblk->disable_deblocking_filter_idc;
    stH265Dblk.slice_tc_offset_div2 = pstH265Dblk->slice_tc_offset_div2;
    stH265Dblk.slice_beta_offset_div2 = pstH265Dblk->slice_beta_offset_div2;
    s32Ret = MHAL_VENC_SetParam(pstChnRes, E_MHAL_VENC_265_DBLK, &stH265Dblk);
    if (s32Ret != MI_SUCCESS)
    {
        DBG_ERR(12342, "Set Param err 0x%X.\n", s32Ret);
        CamOsTsemUp(&pstChnRes->semLock);
        return MI_ERR_VENC_UNDEFINED;
    }
    CamOsTsemUp(&pstChnRes->semLock);

    return s32Ret;
}

MI_S32 MI_VENC_IMPL_GetH265Dblk(MI_VENC_CHN VeChn, MI_VENC_ParamH265Dblk_t *pstH265Dblk)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MHAL_VENC_ParamH265Dblk_t stH265Dblk;
    MI_VENC_ChnRes_t *pstChnRes = NULL;

    if (!pstH265Dblk)
    {
        return MI_ERR_VENC_NULL_PTR;
    }

    if (VeChn < 0 || VeChn >= VENC_MAX_CHN_NUM)
    {
        return MI_ERR_VENC_INVALID_CHNID;
    }
    pstChnRes = _MI_VENC_GetChnResHandle(VeChn);
    if (!pstChnRes || !pstChnRes->bCreate)
    {
        DBG_WRN(12370, "CH%2d is not created.\n", VeChn);
        return MI_ERR_VENC_UNEXIST;
    }

    CamOsTsemDown(&pstChnRes->semLock);
    MHAL_VENC_INIT_PARAM(MHAL_VENC_ParamH265Dblk_t, stH265Dblk, 1);
    s32Ret = MHAL_VENC_GetParam(pstChnRes, E_MHAL_VENC_265_DBLK, &stH265Dblk);
    if (s32Ret != MI_SUCCESS)
    {
        DBG_ERR(12379, "Get Param err 0x%X.\n", s32Ret);
        CamOsTsemUp(&pstChnRes->semLock);
        return MI_ERR_VENC_UNDEFINED;
    }
    pstH265Dblk->disable_deblocking_filter_idc = stH265Dblk.disable_deblocking_filter_idc;
    pstH265Dblk->slice_tc_offset_div2 = stH265Dblk.slice_tc_offset_div2;
    pstH265Dblk->slice_beta_offset_div2 = stH265Dblk.slice_beta_offset_div2;
    CamOsTsemUp(&pstChnRes->semLock);

    return s32Ret;
}

MI_S32 MI_VENC_IMPL_SetH265Vui(MI_VENC_CHN VeChn, MI_VENC_ParamH265Vui_t *pstH265Vui)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MHAL_VENC_ParamH265Vui_t *pstParamH265Vui = NULL;
    MI_VENC_ChnRes_t *pstChnRes = NULL;

    if (VeChn < 0 || VeChn >= VENC_MAX_CHN_NUM)
    {
        return MI_ERR_VENC_INVALID_CHNID;
    }
    pstChnRes = _MI_VENC_GetChnResHandle(VeChn);
    if (!pstChnRes || !pstChnRes->bCreate)
    {
        DBG_WRN(12406, "CH%2d is not created.\n", VeChn);
        return MI_ERR_VENC_UNEXIST;
    }

    CamOsTsemDown(&pstChnRes->semLock);
    if (pstChnRes->stChnAttr.stVeAttr.eType != E_MI_VENC_MODTYPE_H265E)
    {
        CamOsTsemUp(&pstChnRes->semLock);
        return MI_ERR_VENC_NOT_SUPPORT;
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


    CamOsTsemUp(&pstChnRes->semLock);
    return s32Ret;
}

MI_S32 MI_VENC_IMPL_GetH265Vui(MI_VENC_CHN VeChn, MI_VENC_ParamH265Vui_t *pstH265Vui)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MHAL_VENC_ParamH265Vui_t stH265Vui;
    MI_VENC_ChnRes_t *pstChnRes = NULL;

    if (!pstH265Vui)
    {
        return MI_ERR_VENC_NULL_PTR;
    }

    if (VeChn < 0 || VeChn >= VENC_MAX_CHN_NUM)
    {
        return MI_ERR_VENC_INVALID_CHNID;
    }
    pstChnRes = _MI_VENC_GetChnResHandle(VeChn);
    if (!pstChnRes || !pstChnRes->bCreate)
    {
        DBG_WRN(12465, "CH%2d is not created.\n", VeChn);
        return MI_ERR_VENC_UNEXIST;
    }

    CamOsTsemDown(&pstChnRes->semLock);
    MHAL_VENC_INIT_PARAM(MHAL_VENC_ParamH265Vui_t, stH265Vui, 1);
    s32Ret = MHAL_VENC_GetParam(pstChnRes, E_MHAL_VENC_265_VUI, &stH265Vui);
    if (s32Ret != MI_SUCCESS)
    {
        DBG_ERR(12474, "Get Param err 0x%X.\n", s32Ret);
        CamOsTsemUp(&pstChnRes->semLock);
        return MI_ERR_VENC_UNDEFINED;
    }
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
    CamOsTsemUp(&pstChnRes->semLock);

    return s32Ret;
}

MI_S32 MI_VENC_IMPL_SetJpegParam(MI_VENC_CHN VeChn, MI_VENC_ParamJpeg_t *pstJpegParam)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_VENC_ChnRes_t *pstChnRes = NULL;

    if (VeChn < 0 || VeChn >= VENC_MAX_CHN_NUM)
    {
        return MI_ERR_VENC_INVALID_CHNID;
    }
    pstChnRes = _MI_VENC_GetChnResHandle(VeChn);
    if (!pstChnRes || !pstChnRes->bCreate)
    {
        DBG_WRN(12515, "CH%2d is not created.\n", VeChn);
        return MI_ERR_VENC_UNEXIST;
    }

    CamOsTsemDown(&pstChnRes->semLock);
    if (pstChnRes->stChnAttr.stVeAttr.eType != E_MI_VENC_MODTYPE_JPEGE)
    {
        DBG_ERR(12522, "Chn:%d eType:%d not support SetJpegParam\n", VeChn, pstChnRes->stChnAttr.stVeAttr.eType);
        CamOsTsemUp(&pstChnRes->semLock);
        return MI_ERR_VENC_NOT_SUPPORT;
    }
    memcpy(&pstChnRes->stJpegParam, pstJpegParam, sizeof(MI_VENC_ParamJpeg_t));
    pstChnRes->bSetJpegParam = TRUE;
    CamOsTsemUp(&pstChnRes->semLock);

    return s32Ret;
}

MI_S32 MI_VENC_IMPL_GetJpegParam(MI_VENC_CHN VeChn, MI_VENC_ParamJpeg_t *pstJpegParam)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MHAL_VENC_RcInfo_t stRc;
    int i;
    MI_VENC_ChnRes_t *pstChnRes = NULL;

    if (!pstJpegParam)
    {
        return MI_ERR_VENC_NULL_PTR;
    }

    if (VeChn < 0 || VeChn >= VENC_MAX_CHN_NUM)
    {
        return MI_ERR_VENC_INVALID_CHNID;
    }
    pstChnRes = _MI_VENC_GetChnResHandle(VeChn);
    if (!pstChnRes || !pstChnRes->bCreate)
    {
        DBG_WRN(12555, "CH%2d is not created.\n", VeChn);
        return MI_ERR_VENC_UNEXIST;
    }

    CamOsTsemDown(&pstChnRes->semLock);
    MHAL_VENC_INIT_PARAM(MHAL_VENC_RcInfo_t, stRc, 1);
    s32Ret = MHAL_VENC_GetParam(pstChnRes, E_MHAL_VENC_JPEG_RC, &stRc);
    if (s32Ret != MI_SUCCESS)
    {
        DBG_ERR(12564, "Get Param err 0x%X.\n", s32Ret);
        CamOsTsemUp(&pstChnRes->semLock);
        return MI_ERR_VENC_UNDEFINED;
    }
    pstJpegParam->u32Qfactor = stRc.stAttrMJPGFixQp.u32Qfactor;
    pstJpegParam->u32McuPerEcs = 0;
    for (i = 0; i < 64; i++)
{
    pstJpegParam->au8YQt[i] = stRc.stAttrMJPGFixQp.u8YQt[i];
    pstJpegParam->au8CbCrQt[i] = stRc.stAttrMJPGFixQp.u8CbCrQt[i];
}
s32Ret = MI_SUCCESS;
    CamOsTsemUp(&pstChnRes->semLock);

    return s32Ret;
}

MI_S32 MI_VENC_IMPL_SetRcParam(MI_VENC_CHN VeChn, MI_VENC_RcParam_t *pstRcParam)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_VENC_ChnRes_t *pstChnRes = NULL;

    if (!pstRcParam)
    {
        return MI_ERR_VENC_NULL_PTR;
    }

    if (VeChn < 0 || VeChn >= VENC_MAX_CHN_NUM)
    {
        return MI_ERR_VENC_INVALID_CHNID;
    }
    pstChnRes = _MI_VENC_GetChnResHandle(VeChn);
    if (!pstChnRes || !pstChnRes->bCreate)
    {
        DBG_WRN(12598, "CH%2d is not created.\n", VeChn);
        return MI_ERR_VENC_UNEXIST;
    }

    CamOsTsemDown(&pstChnRes->semLock);
    switch (pstChnRes->stChnAttr.stVeAttr.eType)
    {
        case E_MI_VENC_MODTYPE_H264E:
        case E_MI_VENC_MODTYPE_H265E:
        case E_MI_VENC_MODTYPE_JPEGE:
            break;
        default:
            DBG_WRN(12607, "Chn%d ModType:%d is not support SetRcParam\n", pstChnRes->u32ChnId,
                    pstChnRes->stChnAttr.stVeAttr.eType);
            CamOsTsemUp(&pstChnRes->semLock);
            return MI_ERR_VENC_NOT_SUPPORT;
    }
    pstChnRes->stRcParam = *pstRcParam;
    pstChnRes->bSetRcParam = TRUE;
    CamOsTsemUp(&pstChnRes->semLock);

    return s32Ret;
}

MI_S32 MI_VENC_IMPL_GetRcParam(MI_VENC_CHN VeChn, MI_VENC_RcParam_t *pstRcParam)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MHAL_VENC_ParamRcInfo_t stParamRcInfo;
    MHAL_VENC_IDX eMhalIndex;
    MI_VENC_ChnRes_t *pstChnRes = NULL;

    MHAL_VENC_INIT_PARAM(MHAL_VENC_ParamRcInfo_t, stParamRcInfo, 1);
    if (!pstRcParam)
    {
        return MI_ERR_VENC_NULL_PTR;
    }

    if (VeChn < 0 || VeChn >= VENC_MAX_CHN_NUM)
    {
        return MI_ERR_VENC_INVALID_CHNID;
    }
    pstChnRes = _MI_VENC_GetChnResHandle(VeChn);
    if (!pstChnRes || !pstChnRes->bCreate)
    {
        DBG_WRN(12642, "CH%2d is not created.\n", VeChn);
        return MI_ERR_VENC_UNEXIST;
    }

    CamOsTsemDown(&pstChnRes->semLock);
    if (E_MI_VENC_MODTYPE_H264E == pstChnRes->stChnAttr.stVeAttr.eType)
    {
        eMhalIndex = E_MHAL_VENC_264_RC_ADVANCE;
    }
    else if (E_MI_VENC_MODTYPE_H265E == pstChnRes->stChnAttr.stVeAttr.eType)
    {
        eMhalIndex = E_MHAL_VENC_265_RC_ADVANCE;
    }
    else if (E_MI_VENC_MODTYPE_JPEGE == pstChnRes->stChnAttr.stVeAttr.eType)
    {
        eMhalIndex = E_MHAL_VENC_JPEG_RC;
    }
    else
    {
        DBG_WRN(12661, "Chn%d ModType:%d is not support GetRcParam\n", pstChnRes->u32ChnId,
                pstChnRes->stChnAttr.stVeAttr.eType);
        CamOsTsemUp(&pstChnRes->semLock);
        return MI_ERR_VENC_NOT_SUPPORT;
    }

    if (pstChnRes->stChnAttr.stRcAttr.eRcMode == E_MI_VENC_RC_MODE_MJPEGCBR)
    {
        MHAL_VENC_RcInfo_t stRcInfo;

        MHAL_VENC_INIT_PARAM(MHAL_VENC_RcInfo_t, stRcInfo, 1);
        s32Ret = MHAL_VENC_GetParam(pstChnRes, E_MHAL_VENC_JPEG_RC, &stRcInfo);
        if (s32Ret != MI_SUCCESS)
        {
            DBG_ERR(12673, "Get Param err 0x%X.\n", s32Ret);
            CamOsTsemUp(&pstChnRes->semLock);
            return MI_ERR_VENC_UNDEFINED;
        }
        pstRcParam->stParamMjpegCbr.u32MaxQfactor = stRcInfo.stAttrMJPGCbr.u32MaxQfactor;
        pstRcParam->stParamMjpegCbr.u32MinQfactor = stRcInfo.stAttrMJPGCbr.u32MinQfactor;
    }
    else
    {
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
                DBG_WRN(12704, "Chn%d RcMode:%d is not support GetRcParam\n", pstChnRes->u32ChnId,
                        pstChnRes->stChnAttr.stRcAttr.eRcMode);
                CamOsTsemUp(&pstChnRes->semLock);
                return MI_ERR_VENC_NOT_SUPPORT;
        }

        s32Ret = MHAL_VENC_GetParam(pstChnRes, eMhalIndex, &stParamRcInfo);
        if (s32Ret != MI_SUCCESS)
        {
            DBG_ERR(12712, "Get Param err 0x%X.\n", s32Ret);
            CamOsTsemUp(&pstChnRes->semLock);
            return MI_ERR_VENC_UNDEFINED;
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
                DBG_WRN(12774, "Chn%d Rc Mode is not support GetRcParam:%d\n", VeChn,
                        pstChnRes->stChnAttr.stRcAttr.eRcMode);
                CamOsTsemUp(&pstChnRes->semLock);
                return MI_ERR_VENC_NOT_SUPPORT;
        }
    }

    CamOsTsemUp(&pstChnRes->semLock);
    return s32Ret;
}

MI_S32 MI_VENC_IMPL_SetModParam(MI_VENC_ModParam_t *pstModParam)
{
    return MI_ERR_VENC_NOT_SUPPORT;
}

MI_S32 MI_VENC_IMPL_GetModParam(MI_VENC_ModParam_t *pstModParam)
{
    return MI_ERR_VENC_NOT_SUPPORT;
}

MI_S32 MI_VENC_IMPL_SetRefParam(MI_VENC_CHN VeChn, MI_VENC_ParamRef_t *pstRefParam)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_VENC_ChnRes_t *pstChnRes = NULL;

    if (!pstRefParam)
    {
        return MI_ERR_VENC_NULL_PTR;
    }

    if (VeChn < 0 || VeChn >= VENC_MAX_CHN_NUM)
    {
        return MI_ERR_VENC_INVALID_CHNID;
    }
    pstChnRes = _MI_VENC_GetChnResHandle(VeChn);
    if (!pstChnRes || !pstChnRes->bCreate)
    {
        DBG_WRN(12810, "CH%2d is not created.\n", VeChn);
        return MI_ERR_VENC_UNEXIST;
    }

    CamOsTsemDown(&pstChnRes->semLock);
    if (pstChnRes->stChnAttr.stVeAttr.eType != E_MI_VENC_MODTYPE_H264E
        && pstChnRes->stChnAttr.stVeAttr.eType != E_MI_VENC_MODTYPE_H265E)
    {
        CamOsTsemUp(&pstChnRes->semLock);
        return MI_ERR_VENC_NOT_SUPPORT;
    }
    pstChnRes->stRefParam = *pstRefParam;
    pstChnRes->bSetConfig = TRUE;
    pstChnRes->bSetRefParam = TRUE;
    CamOsTsemUp(&pstChnRes->semLock);

    return s32Ret;
}

MI_S32 MI_VENC_IMPL_GetRefParam(MI_VENC_CHN VeChn, MI_VENC_ParamRef_t *pstRefParam)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_VENC_ChnRes_t *pstChnRes = NULL;

    if (!pstRefParam)
    {
        return MI_ERR_VENC_NULL_PTR;
    }

    if (VeChn < 0 || VeChn >= VENC_MAX_CHN_NUM)
    {
        return MI_ERR_VENC_INVALID_CHNID;
    }
    pstChnRes = _MI_VENC_GetChnResHandle(VeChn);
    if (!pstChnRes || !pstChnRes->bCreate)
    {
        DBG_WRN(12846, "CH%2d is not created.\n", VeChn);
        return MI_ERR_VENC_UNEXIST;
    }

    CamOsTsemDown(&pstChnRes->semLock);
    if (pstChnRes->stChnAttr.stVeAttr.eType != E_MI_VENC_MODTYPE_H264E
        && pstChnRes->stChnAttr.stVeAttr.eType != E_MI_VENC_MODTYPE_H265E)
    {
        CamOsTsemUp(&pstChnRes->semLock);
        return MI_ERR_VENC_NOT_SUPPORT;
    }
    pstRefParam->u32Base = pstChnRes->stRefParam.u32Base;
    pstRefParam->u32Enhance = pstChnRes->stRefParam.u32Enhance;
    pstRefParam->bEnablePred = pstChnRes->stRefParam.bEnablePred;
    CamOsTsemUp(&pstChnRes->semLock);

    return s32Ret;
}

MI_S32 MI_VENC_IMPL_SetCrop(MI_VENC_CHN VeChn, MI_VENC_CropCfg_t *pstCropCfg)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_VENC_Rect_t stRect;
    MI_VENC_DevRes_t *pstDevRes = NULL;
    MI_VENC_Dev_e eDevType;
    MI_VENC_ChnRes_t *pstChnRes = NULL;

    if (VeChn < 0 || VeChn >= VENC_MAX_CHN_NUM)
    {
        return MI_ERR_VENC_INVALID_CHNID;
    }
    pstChnRes = _MI_VENC_GetChnResHandle(VeChn);
    if (!pstChnRes || !pstChnRes->bCreate)
    {
        DBG_WRN(12882, "CH%2d is not created.\n", VeChn);
        return MI_ERR_VENC_UNEXIST;
    }

    CamOsTsemDown(&pstChnRes->semLock);
    pstDevRes = pstChnRes->pstDevRes;
    if (!pstDevRes)
    {
        CamOsTsemUp(&pstChnRes->semLock);
        return MI_ERR_VENC_NOTREADY;
    }

    eDevType = _MI_VENC_MappingModType(pstChnRes->stChnAttr.stVeAttr.eType);
    if (eDevType == E_MI_VENC_DEV_MAX)
    {
        DBG_ERR(12897, "Dev type error.\n");
        CamOsTsemUp(&pstChnRes->semLock);
        return MI_ERR_VENC_ILLEGAL_PARAM;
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
        DBG_ERR(12917, "The crop of this CH%d is not set\n", VeChn);
        CamOsTsemUp(&pstChnRes->semLock);
        return MI_ERR_VENC_NOT_SUPPORT;
    }

    if (stRect.u32Width & (pstDevRes->astAlign[eDevType].u32AlignCropW - 1))
    {
        DBG_ERR(12923, "u32Width should be a multiple of %d.\n", pstDevRes->astAlign[eDevType].u32AlignCropW);
        CamOsTsemUp(&pstChnRes->semLock);
        return MI_ERR_VENC_ILLEGAL_PARAM;
    }
    if (stRect.u32Height & (pstDevRes->astAlign[eDevType].u32AlignCropH - 1))
    {
        DBG_ERR(12929, "u32Height should be a multiple of %d.\n", pstDevRes->astAlign[eDevType].u32AlignCropH);
        CamOsTsemUp(&pstChnRes->semLock);
        return MI_ERR_VENC_ILLEGAL_PARAM;
    }
    if (stRect.u32Left & (pstDevRes->astAlign[eDevType].u32AlignCropX - 1))
    {
        DBG_ERR(12935, "u32Left should be a multiple of %d.\n", pstDevRes->astAlign[eDevType].u32AlignCropX);
        CamOsTsemUp(&pstChnRes->semLock);
        return MI_ERR_VENC_ILLEGAL_PARAM;
    }
    if (stRect.u32Top & (pstDevRes->astAlign[eDevType].u32AlignCropY - 1))
    {
        DBG_ERR(12941, "u32Top should be a multiple of %d.\n", pstDevRes->astAlign[eDevType].u32AlignCropY);
        CamOsTsemUp(&pstChnRes->semLock);
        return MI_ERR_VENC_ILLEGAL_PARAM;
    }

    pstChnRes->stCrop.bEnable = pstCropCfg->bEnable;
    pstChnRes->stCrop.stRect = stRect;
    pstChnRes->bSetCrop = TRUE;
    pstChnRes->bSetConfig = TRUE;

    CamOsTsemUp(&pstChnRes->semLock);
    return s32Ret;
}

MI_S32 MI_VENC_IMPL_GetCrop(MI_VENC_CHN VeChn, MI_VENC_CropCfg_t *pstCropCfg)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MHAL_VENC_CropCfg_t stCropCfg;
    MHAL_VENC_IDX eType;
    MI_VENC_ChnRes_t *pstChnRes = NULL;

    if (!pstCropCfg)
    {
        return MI_ERR_VENC_NULL_PTR;
    }

    if (VeChn < 0 || VeChn >= VENC_MAX_CHN_NUM)
    {
        return MI_ERR_VENC_INVALID_CHNID;
    }
    pstChnRes = _MI_VENC_GetChnResHandle(VeChn);
    if (!pstChnRes || !pstChnRes->bCreate)
    {
        DBG_WRN(12975, "CH%2d is not created.\n", VeChn);
        return MI_ERR_VENC_UNEXIST;
    }

    CamOsTsemDown(&pstChnRes->semLock);
    eType = _astMhalModuleCfg[pstChnRes->stChnAttr.stVeAttr.eType].eCrop;
    MHAL_VENC_INIT_PARAM(MHAL_VENC_CropCfg_t, stCropCfg, 1);
    s32Ret = MHAL_VENC_GetParam(pstChnRes, eType, &stCropCfg);
    if (s32Ret != MI_SUCCESS)
    {
        DBG_ERR(12986, "Get Param err 0x%X.\n", s32Ret);
        CamOsTsemUp(&pstChnRes->semLock);
        return MI_ERR_VENC_UNDEFINED;
    }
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
    CamOsTsemUp(&pstChnRes->semLock);

    return s32Ret;
}

MI_S32 MI_VENC_IMPL_SetFrameLostStrategy(MI_VENC_CHN VeChn, MI_VENC_ParamFrameLost_t *pstFrmLostParam)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_VENC_ChnRes_t *pstChnRes = NULL;

    if (!pstFrmLostParam)
    {
        return MI_ERR_VENC_NULL_PTR;
    }

    if (VeChn < 0 || VeChn >= VENC_MAX_CHN_NUM)
    {
        return MI_ERR_VENC_INVALID_CHNID;
    }
    pstChnRes = _MI_VENC_GetChnResHandle(VeChn);
    if (!pstChnRes || !pstChnRes->bCreate)
    {
        DBG_WRN(13023, "CH%2d is not created.\n", VeChn);
        return MI_ERR_VENC_UNEXIST;
    }

    CamOsTsemDown(&pstChnRes->semLock);
    if (pstFrmLostParam->eFrmLostMode != E_MI_VENC_FRMLOST_NORMAL)
    {
        DBG_ERR(13032, "Only E_MI_VENC_FRMLOST_NORMAL is supported\n");
        CamOsTsemUp(&pstChnRes->semLock);
        return MI_ERR_VENC_NOT_SUPPORT;
    }
    if (pstChnRes->stChnAttr.stRcAttr.eRcMode == E_MI_VENC_RC_MODE_MJPEGFIXQP)
    {
        DBG_ERR(13041, "MJPEG FIX QP is unsupported\n");
        CamOsTsemUp(&pstChnRes->semLock);
        return MI_ERR_VENC_NOT_SUPPORT;
    }

    pstChnRes->stFrameLost = *pstFrmLostParam;
    memset(&pstChnRes->stFLCtx, 0, sizeof(pstChnRes->stFLCtx));
    pstChnRes->stFLCtx.u32PFrmThr = 0xFFFFFFFF;
    pstChnRes->stFLCtx.u32IFrmThr = 0xFFFFFFFF;
    {
        int i;
        MI_U32 u32MaxBytes = 0xFFFFFFFF / (frm_lost_win * 2);

        for (i = 0; i < frm_lost_win; i++)
        {
            pstChnRes->stFLCtx.u32FrmBytes[i] = u32MaxBytes;
            pstChnRes->stFLCtx.u32WindowBytes += u32MaxBytes;
        }
    }

    CamOsTsemUp(&pstChnRes->semLock);
    return s32Ret;
}

MI_S32 MI_VENC_IMPL_GetFrameLostStrategy(MI_VENC_CHN VeChn, MI_VENC_ParamFrameLost_t *pstFrmLostParam)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_VENC_ChnRes_t *pstChnRes = NULL;

    if (!pstFrmLostParam)
    {
        return MI_ERR_VENC_NULL_PTR;
    }

    if (VeChn < 0 || VeChn >= VENC_MAX_CHN_NUM)
    {
        return MI_ERR_VENC_INVALID_CHNID;
    }
    pstChnRes = _MI_VENC_GetChnResHandle(VeChn);
    if (!pstChnRes || !pstChnRes->bCreate)
    {
        DBG_WRN(13084, "CH%2d is not created.\n", VeChn);
        return MI_ERR_VENC_UNEXIST;
    }

    CamOsTsemDown(&pstChnRes->semLock);
    *pstFrmLostParam = pstChnRes->stFrameLost;
    CamOsTsemUp(&pstChnRes->semLock);

    return s32Ret;
}

MI_S32 MI_VENC_IMPL_SetSuperFrameCfg(MI_VENC_CHN VeChn, MI_VENC_SuperFrameCfg_t *pstSuperFrmParam)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_VENC_ChnRes_t *pstChnRes = NULL;
    MHAL_VENC_FrameCfg_t stFrame;

    if (!pstSuperFrmParam)
    {
        return MI_ERR_VENC_NULL_PTR;
    }

    if (VeChn < 0 || VeChn >= VENC_MAX_CHN_NUM)
    {
        return MI_ERR_VENC_INVALID_CHNID;
    }
    pstChnRes = _MI_VENC_GetChnResHandle(VeChn);
    if (!pstChnRes || !pstChnRes->bCreate)
    {
        DBG_WRN(13112, "CH%2d is not created.\n", VeChn);
        return MI_ERR_VENC_UNEXIST;
    }

    CamOsTsemDown(&pstChnRes->semLock);
    if (pstSuperFrmParam->eSuperFrmMode >= E_MI_VENC_SUPERFRM_MAX)
    {
        DBG_ERR(13119, "Unsupported mode :%X\n", pstSuperFrmParam->eSuperFrmMode);
        CamOsTsemUp(&pstChnRes->semLock);
        return MI_ERR_VENC_NOT_SUPPORT;
    }

    pstChnRes->stSuperFrame = *pstSuperFrmParam;
    MHAL_VENC_INIT_PARAM(MHAL_VENC_FrameCfg_t, stFrame, 1);
    if (_eCurrChipIdx >= E_MI_SYS_CHIP_IDX_I6E)
    {
        switch (pstSuperFrmParam->eSuperFrmMode)
        {
            case E_MI_VENC_SUPERFRM_REENCODE:
                stFrame.u32IFrmSizeThr = pstChnRes->stSuperFrame.u32SuperIFrmBitsThr * 9 / 10;
                stFrame.u32PFrmSizeThr = pstChnRes->stSuperFrame.u32SuperPFrmBitsThr * 9 / 10;
                s32Ret = MHAL_VENC_SetParam(pstChnRes, E_MHAL_VENC_FRAME_CFG, &stFrame);
                if (s32Ret != MI_SUCCESS)
                {
                    DBG_ERR(13137, "Unable to set frame cfg at CH%2d err:%X\n", pstChnRes->u32ChnId, s32Ret);
                    CamOsTsemUp(&pstChnRes->semLock);
                    return s32Ret;
                }
                break;
            case E_MI_VENC_SUPERFRM_DISCARD:
                break;
            default:
                s32Ret = MHAL_VENC_SetParam(pstChnRes, E_MHAL_VENC_FRAME_CFG, &stFrame);
                if (s32Ret != MI_SUCCESS)
                {
                    DBG_ERR(13152, "Unable to set frame cfg at CH%2d err:%X\n", pstChnRes->u32ChnId, s32Ret);
                    CamOsTsemUp(&pstChnRes->semLock);
                    return s32Ret;
                }
                break;
        }
    }

    CamOsTsemUp(&pstChnRes->semLock);
    return s32Ret;
}

MI_S32 MI_VENC_IMPL_GetSuperFrameCfg(MI_VENC_CHN VeChn, MI_VENC_SuperFrameCfg_t *pstSuperFrmParam)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_VENC_ChnRes_t *pstChnRes = NULL;

    if (!pstSuperFrmParam)
    {
        return MI_ERR_VENC_NULL_PTR;
    }

    if (VeChn < 0 || VeChn >= VENC_MAX_CHN_NUM)
    {
        return MI_ERR_VENC_INVALID_CHNID;
    }
    pstChnRes = _MI_VENC_GetChnResHandle(VeChn);
    if (!pstChnRes || !pstChnRes->bCreate)
    {
        DBG_WRN(13184, "CH%2d is not created.\n", VeChn);
        return MI_ERR_VENC_UNEXIST;
    }

    CamOsTsemDown(&pstChnRes->semLock);
    *pstSuperFrmParam = pstChnRes->stSuperFrame;
    CamOsTsemUp(&pstChnRes->semLock);

    return s32Ret;
}

MI_S32 MI_VENC_IMPL_SetRcPriority(MI_VENC_CHN VeChn, MI_VENC_RcPriority_e *peRcPriority)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_VENC_ChnRes_t *pstChnRes = NULL;

    if (!peRcPriority)
    {
        return MI_ERR_VENC_NULL_PTR;
    }

    if (VeChn < 0 || VeChn >= VENC_MAX_CHN_NUM)
    {
        return MI_ERR_VENC_INVALID_CHNID;
    }
    pstChnRes = _MI_VENC_GetChnResHandle(VeChn);
    if (!pstChnRes || !pstChnRes->bCreate)
    {
        DBG_WRN(13210, "CH%2d is not created.\n", VeChn);
        return MI_ERR_VENC_UNEXIST;
    }

    CamOsTsemDown(&pstChnRes->semLock);
    if (*peRcPriority != E_MI_VENC_RC_PRIORITY_BITRATE_FIRST && *peRcPriority != E_MI_VENC_RC_PRIORITY_FRAMEBITS_FIRST)
    {
        CamOsTsemUp(&pstChnRes->semLock);
        return MI_ERR_VENC_ILLEGAL_PARAM;
    }
    if (pstChnRes->stCtx.u32TargetBitrate == 0)
{
    DBG_WRN(13223, "Set RC priority under Fixed QP!\n");
}
    pstChnRes->eRcPriority = *peRcPriority;
    CamOsTsemUp(&pstChnRes->semLock);

    return s32Ret;
}

MI_S32 MI_VENC_IMPL_GetRcPriority(MI_VENC_CHN VeChn, MI_VENC_RcPriority_e *peRcPriority)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_VENC_ChnRes_t *pstChnRes = NULL;

    if (!peRcPriority)
    {
        return MI_ERR_VENC_NULL_PTR;
    }

    if (VeChn < 0 || VeChn >= VENC_MAX_CHN_NUM)
    {
        return MI_ERR_VENC_INVALID_CHNID;
    }
    pstChnRes = _MI_VENC_GetChnResHandle(VeChn);
    if (!pstChnRes || !pstChnRes->bCreate)
    {
        DBG_WRN(13247, "CH%2d is not created.\n", VeChn);
        return MI_ERR_VENC_UNEXIST;
    }

    CamOsTsemDown(&pstChnRes->semLock);
    *peRcPriority = pstChnRes->eRcPriority;
    CamOsTsemUp(&pstChnRes->semLock);

    return s32Ret;
}

MI_S32 MI_VENC_IMPL_GetChnDevid(MI_VENC_CHN VeChn, MI_U32 *pu32Devid)
{
    MI_VENC_ChnRes_t *pstChnRes = NULL;

    if (VeChn < 0 || VeChn >= VENC_MAX_CHN_NUM)
    {
        return MI_ERR_VENC_INVALID_CHNID;
    }
    pstChnRes = _MI_VENC_GetChnResHandle(VeChn);
    if (!pstChnRes || !pstChnRes->bCreate)
    {
        DBG_WRN(13264, "CH%2d is not created.\n", VeChn);
        return MI_ERR_VENC_UNEXIST;
    }

    if (!pstChnRes->pstDevRes)
    {
        return MI_ERR_VENC_NULL_PTR;
    }

    *pu32Devid = pstChnRes->pstDevRes->u32DevId;

    return MI_SUCCESS;
}

MI_S32 MI_VENC_IMPL_SetInputSourceConfig(MI_VENC_CHN VeChn, MI_VENC_InputSourceConfig_t *pstInputSourceConfig)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_VENC_ChnRes_t *pstChnRes = NULL;

    if (!pstInputSourceConfig)
    {
        return MI_ERR_VENC_NULL_PTR;
    }

    if (VeChn < 0 || VeChn >= VENC_MAX_CHN_NUM)
    {
        return MI_ERR_VENC_INVALID_CHNID;
    }
    pstChnRes = _MI_VENC_GetChnResHandle(VeChn);
    if (!pstChnRes || !pstChnRes->bCreate)
    {
        DBG_WRN(13293, "CH%2d is not created.\n", VeChn);
        return MI_ERR_VENC_UNEXIST;
    }

    CamOsTsemDown(&pstChnRes->semLock);
    if (pstChnRes->bStart)
    {
        DBG_ERR(13300, "Please call this api before MI_VENC_StartRecvPic/MI_VENC_StartRecvPicEx\n");
        CamOsTsemUp(&pstChnRes->semLock);
        return MI_ERR_VENC_NOT_CONFIG;
    }

    if (pstInputSourceConfig->eInputSrcBufferMode >= E_MI_VENC_INPUT_MODE_MAX)
    {
        DBG_ERR(13307, "Unsupported mode :%X\n", pstInputSourceConfig->eInputSrcBufferMode);
        CamOsTsemUp(&pstChnRes->semLock);
        return MI_ERR_VENC_NOT_SUPPORT;
    }

    if (_MI_VENC_IsInputRingBufMode(pstInputSourceConfig->eInputSrcBufferMode)
        && pstChnRes->pstDevRes->u32RingChnBitmap && pstChnRes->pstDevRes->u32RingChnBitmap != (1 << VeChn))
    {
        DBG_ERR(13318, "Cannot create more than one ring channel\n");
        CamOsTsemUp(&pstChnRes->semLock);
        return MI_ERR_VENC_NOT_SUPPORT;
    }

    if (!pstChnRes->stCtx.bByFrame && pstChnRes->bSplitEnable == TRUE
        && pstInputSourceConfig->eInputSrcBufferMode != E_MI_VENC_INPUT_MODE_NORMAL_FRMBASE)
    {
        DBG_ERR(13325, "chn%d is slice mode, can not set Ringmode!\n", pstChnRes->u32ChnId);
        CamOsTsemUp(&pstChnRes->semLock);
        return MI_ERR_VENC_NOT_SUPPORT;
    }
    if (pstChnRes->stChnAttr.stVeAttr.eType == E_MI_VENC_MODTYPE_JPEGE
        && pstInputSourceConfig->eInputSrcBufferMode == E_MI_VENC_INPUT_MODE_RING_HALF_FRM)
    {
        DBG_ERR(13332, "chn%d is jpeg coding, can not set half ring mode\n", pstChnRes->u32ChnId);
        CamOsTsemUp(&pstChnRes->semLock);
        return MI_ERR_VENC_NOT_SUPPORT;
    }
    if (pstInputSourceConfig->eInputSrcBufferMode != E_MI_VENC_INPUT_MODE_NORMAL_FRMBASE
        && pstChnRes->pstDevRes->u32RingChnBitmap != (1 << VeChn))
    {
        pstChnRes->pstDevRes->u32RingChnBitmap |= 1 << VeChn;
    }
    pstChnRes->stInputSourceConfig.eInputSrcBufferMode = pstInputSourceConfig->eInputSrcBufferMode;

    CamOsTsemUp(&pstChnRes->semLock);
    return s32Ret;
}

MI_S32 MI_VENC_IMPL_ApplyCustomMap(MI_VENC_CHN VeChn, MI_PHY phyAddr)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_VENC_ChnRes_t *pstChnRes = NULL;


    if (VeChn < 0 || VeChn >= VENC_MAX_CHN_NUM)
    {
        return MI_ERR_VENC_INVALID_CHNID;
    }
    pstChnRes = _MI_VENC_GetChnResHandle(VeChn);
    if (!pstChnRes || !pstChnRes->bCreate)
    {
        DBG_WRN(13360, "CH%2d is not created.\n", VeChn);
        return MI_ERR_VENC_UNEXIST;
    }

    CamOsTsemDown(&pstChnRes->semLock);
    if (phyAddr == pstChnRes->stCustMap[0].phyAddr)
    {
        pstChnRes->stCustMap[1].bAvailable = FALSE;
        pstChnRes->stCustMap[0].bAvailable = TRUE;
        pstChnRes->bSetCusMap = TRUE;
        CamOsTsemUp(&pstChnRes->semLock);
        CamOsConditionTimedWait(&pstChnRes->CustMapWaitqueue, !pstChnRes->bSetCusMap, 100);
    }
    else if (phyAddr == pstChnRes->stCustMap[1].phyAddr)
    {
        pstChnRes->stCustMap[0].bAvailable = FALSE;
        pstChnRes->stCustMap[1].bAvailable = TRUE;
        pstChnRes->bSetCusMap = TRUE;
        CamOsTsemUp(&pstChnRes->semLock);
        CamOsConditionTimedWait(&pstChnRes->CustMapWaitqueue, !pstChnRes->bSetCusMap, 100);
    }
    else
    {
        DBG_ERR(13387, "Apply addr invalid:%llx, cust map (0):%llx, (1):%llx\n", phyAddr,
                pstChnRes->stCustMap[0].phyAddr, pstChnRes->stCustMap[1].phyAddr);
        CamOsTsemUp(&pstChnRes->semLock);
    }

    return s32Ret;
}

MI_S32 MI_VENC_IMPL_GetLastHistoStaticInfo(MI_VENC_CHN VeChn, MI_VENC_FrameHistoStaticInfo_t *pFrameHistoStaticInfo)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_VENC_ChnRes_t *pstChnRes = NULL;

    if (!pFrameHistoStaticInfo)
    {
        return MI_ERR_VENC_NULL_PTR;
    }

    if (VeChn < 0 || VeChn >= VENC_MAX_CHN_NUM)
    {
        return MI_ERR_VENC_INVALID_CHNID;
    }
    pstChnRes = _MI_VENC_GetChnResHandle(VeChn);
    if (!pstChnRes || !pstChnRes->bCreate)
    {
        DBG_WRN(13410, "CH%2d is not created.\n", VeChn);
        return MI_ERR_VENC_UNEXIST;
    }

    CamOsTsemDown(&pstChnRes->semLock);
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
    CamOsTsemUp(&pstChnRes->semLock);

    return s32Ret;
}

MI_S32 MI_VENC_IMPL_AllocCustomMaps(MI_VENC_CHN VeChn, MI_PHY *pPhyAddr, MI_U32 *pu32MaxSize)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_VENC_ChnRes_t *pstChnRes = NULL;
    MI_U32 u32MaxSize;
    MI_U32 u32CustMapIndex;
    MI_PHY phyAddr = 0;
    char szBufName[32] = {0};

    if (!pPhyAddr || !pu32MaxSize)
    {
        DBG_ERR(13447, "pPhyAddr:%p, pu32MaxSize:%p\n", pPhyAddr, pu32MaxSize);
        return MI_ERR_VENC_NULL_PTR;
    }
    pstChnRes = _MI_VENC_GetChnResHandle(VeChn);
    if (!pstChnRes || !pstChnRes->bCreate)
    {
        DBG_WRN(13454, "CH%2d is not created.\n", VeChn);
        return MI_ERR_VENC_UNEXIST;
    }

    CamOsTsemDown(&pstChnRes->semLock);
    u32MaxSize = (pstChnRes->eDevType == E_MI_VENC_DEV_H264)
                     ? ((*pstChnRes->stCtx.pu32MaxW + 15) >> 4) * ((*pstChnRes->stCtx.pu32MaxH + 15) >> 4)
                     : ((pstChnRes->eDevType == E_MI_VENC_DEV_H265)
                            ? ((*pstChnRes->stCtx.pu32MaxW + 63) >> 6) * ((*pstChnRes->stCtx.pu32MaxH + 63) >> 6) * 4
                            : 0);
    DBG_INFO(13461, "H264E u32MaxWidth %d u32MaxHeight %d u32MaxSize %d \n", *pstChnRes->stCtx.pu32MaxW,
             *pstChnRes->stCtx.pu32MaxH, u32MaxSize);
    if (u32MaxSize == 0)
    {
        DBG_ERR(13466, "chn[%d] type[%d] Get cust map size error\n", pstChnRes->u32ChnId, pstChnRes->eDevType);
        s32Ret = MI_ERR_VENC_ILLEGAL_PARAM;
        CamOsTsemUp(&pstChnRes->semLock);
        return s32Ret;
    }

    for (u32CustMapIndex = 0; u32CustMapIndex < 2; u32CustMapIndex++)
    {
        if (pstChnRes->stCustMap[u32CustMapIndex].phyAddr == 0)
        {
            CamOsSnprintf(szBufName, sizeof(szBufName), "venc-map-%d-%d", pstChnRes->u32ChnId, u32CustMapIndex);
            s32Ret = mi_sys_PrivateDevChnHeapAlloc(E_MI_MODULE_ID_VENC, pstChnRes->pstDevRes->u32DevId, VeChn, (MI_U8 *)szBufName,
                                                   u32MaxSize, &phyAddr, FALSE);
            if (s32Ret == MI_SUCCESS)
            {
                pstChnRes->stCustMap[u32CustMapIndex].phyAddr = phyAddr;
                pstChnRes->stCustMap[u32CustMapIndex].pVirAddr = mi_sys_Vmap(phyAddr, u32MaxSize, FALSE);
                pstChnRes->stCustMap[u32CustMapIndex].bAvailable = FALSE;
                pstChnRes->stCustMap[u32CustMapIndex].u32RefCnt = 0;
                pPhyAddr[u32CustMapIndex] = phyAddr;
            }
            else
            {
                DBG_ERR(13489, "mi_sys_PrivateDevChnHeapAlloc error:%x\n", s32Ret);
                CamOsTsemUp(&pstChnRes->semLock);
                return s32Ret;
            }
        }
        else
        {
            pPhyAddr[u32CustMapIndex] = pstChnRes->stCustMap[u32CustMapIndex].phyAddr;
        }
    }
    *pu32MaxSize = u32MaxSize;

    CamOsTsemUp(&pstChnRes->semLock);
    return s32Ret;
}

MI_S32 MI_VENC_IMPL_SetAdvCustRcAttr(MI_VENC_CHN VeChn, MI_VENC_AdvCustRcAttr_t *pstAdvCustRcAttr)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_VENC_ChnAttr_t *pstAttr = NULL;
    MI_VENC_ChnRes_t *pstChnRes = NULL;
    MHAL_VENC_IDX eMhalIndex;
    MHAL_VENC_RoiCfg_t stRoiCfg;

    if (!pstAdvCustRcAttr)
    {
        return MI_ERR_VENC_NULL_PTR;
    }

    if (VeChn < 0 || VeChn >= VENC_MAX_CHN_NUM)
    {
        return MI_ERR_VENC_INVALID_CHNID;
    }
    pstChnRes = _MI_VENC_GetChnResHandle(VeChn);
    if (!pstChnRes || !pstChnRes->bCreate)
    {
        DBG_WRN(13525, "CH%2d is not created.\n", VeChn);
        return MI_ERR_VENC_UNEXIST;
    }

    CamOsTsemDown(&pstChnRes->semLock);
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
            DBG_ERR(13552, "Only H.264/H.265 are supported.\n");
            CamOsTsemUp(&pstChnRes->semLock);
            return MI_ERR_VENC_NOT_PERM;
        }

        s32Ret = MHAL_VENC_SetParam(pstChnRes, eMhalIndex, &stRoiCfg);
        if (s32Ret != MI_SUCCESS)
        {
            DBG_ERR(13560, "Set Param err 0x%X.\n", s32Ret);
            CamOsTsemUp(&pstChnRes->semLock);
            return MI_ERR_VENC_UNDEFINED;
        }

        pstChnRes->bEnabelHistoStaticInfo = pstAdvCustRcAttr->bEnabelHistoStaticInfo;
        pstChnRes->bEnableQpMap = pstAdvCustRcAttr->bEnableQPMap;
        pstChnRes->bAbsQp = pstAdvCustRcAttr->bAbsQP;
        pstChnRes->bEnableModeMap = pstAdvCustRcAttr->bEnableModeMap;
        DBG_INFO(13570, "bEnableQPMap:%d bAbsQp:%d bEnableModeMap:%d bEnabelHistoStaticInfo:%d\n",
                 stRoiCfg.stAttrQpMap.bEnable, stRoiCfg.stAttrQpMap.bAbsQp, stRoiCfg.stAttrQpMap.bEnableMode,
                 pstChnRes->bEnabelHistoStaticInfo);
    }

    CamOsTsemUp(&pstChnRes->semLock);
    return s32Ret;
}

MI_S32 MI_VENC_IMPL_FreeCustMap(MI_VENC_CHN VeChn)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_VENC_ChnRes_t *pstChnRes = NULL;
    MI_U32 u32CustMapIndex;


    if (VeChn < 0 || VeChn >= VENC_MAX_CHN_NUM)
    {
        return MI_ERR_VENC_INVALID_CHNID;
    }
    pstChnRes = _MI_VENC_GetChnResHandle(VeChn);
    if (!pstChnRes || !pstChnRes->bCreate)
    {
        DBG_WRN(13593, "CH%2d is not created.\n", VeChn);
        return MI_ERR_VENC_UNEXIST;
    }

    CamOsTsemDown(&pstChnRes->semLock);
    for (u32CustMapIndex = 0; u32CustMapIndex < 2; u32CustMapIndex++)
    {
        pstChnRes->stCustMap[u32CustMapIndex].bAvailable = FALSE;
    }

    if (pstChnRes->bStart)
    {
        pstChnRes->bSetCusMap = TRUE;
        CamOsTsemUp(&pstChnRes->semLock);
        CamOsConditionTimedWait(&pstChnRes->CustMapWaitqueue, !pstChnRes->bSetCusMap, 100);
        CamOsTsemDown(&pstChnRes->semLock);
    }

    s32Ret = _MI_VENC_FreeCustMap(pstChnRes);
    CamOsTsemUp(&pstChnRes->semLock);

    return s32Ret;
}

MI_S32 MI_VENC_IMPL_SetSmartDetInfo(MI_VENC_CHN VeChn, MI_VENC_SmartDetInfo_t *pstSmartDetInfo)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_VENC_ChnRes_t *pstChnRes = NULL;
    MHAL_VENC_MD_INFO_t stMDInfo;

    if (!pstSmartDetInfo)
    {
        return MI_ERR_VENC_NULL_PTR;
    }

    if (VeChn < 0 || VeChn >= VENC_MAX_CHN_NUM)
    {
        return MI_ERR_VENC_INVALID_CHNID;
    }
    pstChnRes = _MI_VENC_GetChnResHandle(VeChn);
    if (!pstChnRes || !pstChnRes->bCreate)
    {
        DBG_WRN(13635, "CH%2d is not created.\n", VeChn);
        return MI_ERR_VENC_UNEXIST;
    }

    CamOsTsemDown(&pstChnRes->semLock);
    MHAL_VENC_INIT_PARAM(MHAL_VENC_MD_INFO_t, stMDInfo, 2);
    memcpy(stMDInfo.u16SadRangeRatio, pstSmartDetInfo->stMdInfo.u16SadRangeRatio, sizeof(stMDInfo.u16SadRangeRatio));
    s32Ret = MHAL_VENC_SetParam(pstChnRes, E_MHAL_VENC_MD_INFO, &stMDInfo);
    if (s32Ret != MI_SUCCESS)
    {
        DBG_ERR(13647, "MHAL_VENC_SetParam err:0x%x\n", s32Ret);
    }
    else if (pstChnRes->stDbgFsChnInfo.s32SedType == 2 && pstChnRes->stDbgFsChnInfo.bSedInfo)
    {
        DBG_ERR(13654, "chn%u,sad[0]=%2d,sad[1]=%2d, sad[2]=%d\n", pstChnRes->u32ChnId,
                pstSmartDetInfo->stMdInfo.u16SadRangeRatio[0], pstSmartDetInfo->stMdInfo.u16SadRangeRatio[1],
                pstSmartDetInfo->stMdInfo.u16SadRangeRatio[2]);
    }
    CamOsTsemUp(&pstChnRes->semLock);

    return s32Ret;
}

MI_S32 MI_VENC_IMPL_SetIntraRefresh(MI_VENC_CHN VeChn, MI_VENC_IntraRefresh_t *pstIntraRefresh)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_VENC_ChnRes_t *pstChnRes = NULL;
    MHAL_VENC_IntraRefresh_t stFrameInterFresh;

    if (VeChn < 0 || VeChn >= VENC_MAX_CHN_NUM)
    {
        return MI_ERR_VENC_INVALID_CHNID;
    }
    pstChnRes = _MI_VENC_GetChnResHandle(VeChn);
    if (!pstChnRes || !pstChnRes->bCreate)
    {
        DBG_WRN(13676, "CH%2d is not created.\n", VeChn);
        return MI_ERR_VENC_UNEXIST;
    }

    CamOsTsemDown(&pstChnRes->semLock);
    MHAL_VENC_INIT_PARAM(MHAL_VENC_IntraRefresh_t, stFrameInterFresh, 1);
    stFrameInterFresh.bEnable = pstIntraRefresh->bEnable;
    stFrameInterFresh.u32RefreshLineNum = pstIntraRefresh->u32RefreshLineNum;
    stFrameInterFresh.u32ReqIQp = pstIntraRefresh->u32ReqIQp;
    s32Ret = MHAL_VENC_SetParam(pstChnRes, E_MHAL_VENC_INTRA_REFRESH, &stFrameInterFresh);
    if (s32Ret != MI_SUCCESS)
    {
        DBG_ERR(13689, "MHAL_VENC_SetParam err:0x%x\n", s32Ret);
    }
    CamOsTsemUp(&pstChnRes->semLock);

    return s32Ret;
}

MI_S32 MI_VENC_IMPL_GetIntraRefresh(MI_VENC_CHN VeChn, MI_VENC_IntraRefresh_t *pstIntraRefresh)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_VENC_ChnRes_t *pstChnRes = NULL;
    MHAL_VENC_IntraRefresh_t stIntraRefresh;

    if (VeChn < 0 || VeChn >= VENC_MAX_CHN_NUM)
    {
        return MI_ERR_VENC_INVALID_CHNID;
    }
    pstChnRes = _MI_VENC_GetChnResHandle(VeChn);
    if (!pstChnRes || !pstChnRes->bCreate)
    {
        DBG_WRN(13711, "CH%2d is not created.\n", VeChn);
        return MI_ERR_VENC_UNEXIST;
    }

    CamOsTsemDown(&pstChnRes->semLock);
    MHAL_VENC_INIT_PARAM(MHAL_VENC_IntraRefresh_t, stIntraRefresh, 1);
    s32Ret = MHAL_VENC_GetParam(pstChnRes, E_MHAL_VENC_INTRA_REFRESH, &stIntraRefresh);
    if (s32Ret != MI_SUCCESS)
    {
        DBG_ERR(13719, "MHAL_VENC_SetParam err:0x%x\n", s32Ret);
    }
    else
    {
        pstIntraRefresh->bEnable = stIntraRefresh.bEnable;
        pstIntraRefresh->u32RefreshLineNum = stIntraRefresh.u32RefreshLineNum;
        pstIntraRefresh->u32ReqIQp = stIntraRefresh.u32ReqIQp;
    }
    CamOsTsemUp(&pstChnRes->semLock);

    return s32Ret;
}

MI_S32 MI_VENC_IMPL_InitDev(MI_VENC_InitParam_t *pstInitParam)
{
    MI_S32 s32Ret = MI_SUCCESS;

    if (!pstInitParam)
    {
        return MI_ERR_VENC_NULL_PTR;
    }

    if (_stModRes.bInitDev == TRUE)
    {
        DBG_WRN(13739, "Dev has already init\n");
        return MI_ERR_VENC_NOT_PERM;
    }

    if (_eCurrChipIdx > E_MI_SYS_CHIP_IDX_I6B0)
    {
        DBG_WRN(13745, "unknow chip:%d\n", _eCurrChipIdx);
        return MI_ERR_VENC_NOT_SUPPORT;
    }

    if (pstInitParam->u32MaxWidth * pstInitParam->u32MaxHeight < 1280 * 720)
    {
        DBG_WRN(13751, "Dev init width/height too small(%dx%d), use default value(%dx%d) instead\n",
                pstInitParam->u32MaxWidth, pstInitParam->u32MaxHeight, max_width, max_height);
    }
    else if (pstInitParam->u32MaxWidth * pstInitParam->u32MaxHeight > 3840 * 2176)
    {
        DBG_WRN(13756, "Dev init width/height too big(%dx%d), use default value(%dx%d) instead\n",
                pstInitParam->u32MaxWidth, pstInitParam->u32MaxHeight, max_width, max_height);
    }
    else
    {
        max_width = pstInitParam->u32MaxWidth;
        max_height = pstInitParam->u32MaxHeight;
    }

    s32Ret = _MI_VENC_CreateDevice();
    if (s32Ret != MI_SUCCESS)
    {
        goto EXIT;
    }

    {
        MI_U32 i;
        MI_U32 j;

        for (i = 0; i < sizeof(_astDbgFsCmds) / sizeof(_astDbgFsCmds[0]); i++)
        {
            for (j = 0; j < sizeof(_stModRes.astDevRes) / sizeof(_stModRes.astDevRes[0]); j++)
            {
                if (_stModRes.astDevRes[j].bInit)
                {
                    mi_sys_RegistCommand(_astDbgFsCmds[i].szName, _astDbgFsCmds[i].u8MaxArgc,
                                         _astDbgFsCmds[i].fpExecCmd, _stModRes.astDevRes[j].hMiDev);
                    if (_astDbgFsCmds[i].ppstSelf)
                    {
                        *_astDbgFsCmds[i].ppstSelf = &_astDbgFsCmds[i];
                    }
                }
            }
        }
    }

    _stModRes.bInitDev = TRUE;
    return MI_SUCCESS;

EXIT:
    _MI_VENC_DestroyDevice();
    return s32Ret;
}

MI_S32 MI_VENC_IMPL_DeInitDev(void)
{
    MI_S32 s32Ret = MI_SUCCESS;


    if (!_stModRes.bInitDev)
    {
        return MI_ERR_VENC_NOT_PERM;
    }

    s32Ret = _MI_VENC_DestroyDevice();
    if (s32Ret == MI_SUCCESS)
    {
        _stModRes.bInitDev = FALSE;
    }

    return s32Ret;
}

