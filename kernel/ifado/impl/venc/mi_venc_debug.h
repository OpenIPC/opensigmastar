#ifndef _IMPL_VENC_MI_VENC_DEBUG_H_
#define _IMPL_VENC_MI_VENC_DEBUG_H_

#include "../../interface/include/sys/mi_sys_internal_rel.h"
#include "../../interface/include/venc/mi_venc_internal.h"
#include "cam_os_wrapper.h"
#include "hal_common/hal/common/inc/mhve_def.h"
#include "mi_common_datatype.h"
#include "mi_venc_core.h"
#include "mi_venc_datatype.h"
#include "mi_venc_impl.h"

struct CamOsListHead_t;

#define MI_VENC_DEBUG_DEV_NUM 10
#define MI_VENC_DEBUG_CHN_NUM 8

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
    E_MI_VENC_FLOW_ID_ENQUEUE_TO_DEQUEUE = 33,
    E_MI_VENC_FLOW_ID_ENQUEUE_TO_ISR = 34,
    E_MI_VENC_FLOW_ID_MAX = 35,
} MI_VENC_DEBUG_FlowId_e;

struct MI_VENC_IMPL_FlowInfo_s
{
    MI_VENC_DEBUG_FlowId_e eFlowId;
    char *szName;
};

typedef struct MI_VENC_IMPL_FlowInfo_s MI_VENC_IMPL_FlowInfo_t;

struct MI_VENC_IMPL_DbgFsGlobalInfo_s
{
    MI_S32 s32ShowAllDev;
};

typedef struct MI_VENC_IMPL_DbgFsGlobalInfo_s MI_VENC_IMPL_DbgFsGlobalInfo_t;

struct MI_VENC_DEBUG_DbgFsCmd_s
{
    char *szName;
    MI_U8 u8MaxArgc;
    MI_S32 (*fpExecCmd)(MI_SYS_DEBUG_HANDLE_t, MI_U8, MI_U8, MI_U8 **, void *);
    struct MI_VENC_DEBUG_DbgFsCmd_s **ppstSelf;
};

typedef struct MI_VENC_DEBUG_DbgFsCmd_s MI_VENC_DEBUG_DbgFsCmd_t;

struct MI_VENC_DEBUG_StatTimeInfo_s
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

typedef struct MI_VENC_DEBUG_StatTimeInfo_s MI_VENC_DEBUG_StatTimeInfo_t;

struct MI_VENC_DEBUG_DbgFsDevInfo_s
{
    MI_BOOL bEnableDynamicProc;
    MI_S32 s32EnableRecover;
    MI_S32 s32EnableShowStat;
    MI_S32 s32EnableRunShellScriptWhenHang;
    char szShellScriptAbsolutePath[128];
    CamOsWorkQueue MiVencProcWorkQueue;
    MI_BOOL bEnableFlowStat;
    MI_VENC_DEBUG_StatTimeInfo_t stFlowStatTimeIntvl;
};

typedef struct MI_VENC_DEBUG_DbgFsDevInfo_s MI_VENC_DEBUG_DbgFsDevInfo_t;

struct MI_VENC_DEBUG_DbgFsChnInfo_s
{
    MI_S32 s32DumpIn;
    char szDumpInPath[128];
    MI_BOOL bStartDumpOut;
    MI_S32 s32DumpOut;
    char szDumpOutPath[128];
    MI_S32 s32DumpBigIn;
    char szDumpBigInPath[128];
    MI_U32 u32DumpBigInEncSize;
    MI_BOOL bDropOutputTask;
    MI_BOOL bDropInputTask;
    MI_S32 s32DbgSupFrm;
    MI_S32 s32DbgFrmLost;
    MI_S32 s32DumpCustMap;
    char szDumpCustMapPath[128];
    MI_S32 s32SedType;
    MI_VENC_DEBUG_StatTimeInfo_t astContentPipeDelayInUS[1];
    MI_BOOL bEnableFlowStat;
    MI_VENC_DEBUG_StatTimeInfo_t astFlowStatTimeIntvl[35];
    MI_BOOL bForceReset;
    MI_U32 u32ForceResetCriticalCount;
    MI_U32 u32ForceResetTotalCount;
    MI_BOOL bEnableDumpRecordInfo;
    struct CamOsListHead_t list_head_record_buf_full;
};

typedef struct MI_VENC_DEBUG_DbgFsChnInfo_s MI_VENC_DEBUG_DbgFsChnInfo_t;

struct MI_VENC_DEBUG_ProcfsOps_s
{
    void (*mi_venc_impl_ModuleParamInit)(void);
    void *(*mi_venc_impl_ModuleParamGetHandle)(void);
    MI_BOOL (*mi_venc_impl_IsH26xDevice)(mi_venc_DevId_e);
    MI_S32 (*mi_venc_impl_MapMemToFile)(char *, void *, MI_U32);
    MI_S32 (*mi_venc_impl_GetParamRcAdvance)(MI_VENC_DEV, MI_VENC_CHN, MI_VENC_RcMode_e, MI_VENC_RcParam_t *);
    MI_S32 (*mi_jpe_wrapper_GetParamRc)(MHAL_VENC_INST_HANDLE, MI_VENC_IMPL_MjpegRcInfo_t *);
    void (*VencProcShowExlog)(PROC_PRINT, void *, void *);
    MI_S32 (*VencProcWriteRamlog)(MI_U8 *, MI_U32, MI_U8 *);
    MI_S32 (*VencProcWriteRclog)(MI_U8 *, MI_U32, MI_U32);
    MI_S32 (*VencProcWriteMultiRingEntryLog)(MI_U8 *, MI_U32);
    MI_S32 (*VencResetFirmware)(MHAL_VENC_DEV_HANDLE);
    void (*VencProcShowLogCtrl)(PROC_PRINT, void *, void *);
    void (*VencProcWriteLogCtrl)(MI_U32);
    void (*VencProcShowFilterTable)(PROC_PRINT, void *, void *);
    void (*VencProcWriteFilterTable)(char *, MI_U32);
    MI_S32 (*VencSetParams)(MI_VENC_DEV, MI_VENC_CHN, MI_VENC_IMPL_CmdType_e, void *);
    MI_S32 (*VencGetParams)(MI_VENC_DEV, MI_VENC_CHN, MI_VENC_IMPL_CmdType_e, void *);
};

typedef struct MI_VENC_DEBUG_ProcfsOps_s MI_VENC_DEBUG_ProcfsOps_t;

struct MI_VENC_DBEUG_ModuleParam_s
{
    MI_VENC_CORE_ModRes_t *pstVencModuleRes;
    MI_VENC_DEBUG_DbgFsDevInfo_t *pstDbgFsDevInfo[MI_VENC_DEBUG_DEV_NUM];
    MI_VENC_DEBUG_DbgFsChnInfo_t *pstDbgFsChnInfo[MI_VENC_DEBUG_DEV_NUM][MI_VENC_DEBUG_CHN_NUM];
    MI_VENC_DEBUG_ProcfsOps_t *pstVencProcfsOps;
    MI_U32 u32InitCnt;
};

typedef struct MI_VENC_DBEUG_ModuleParam_s MI_VENC_DEBUG_ModuleParam_t;

void MI_VENC_DEBUG_InitFlowStatTimeIntvl(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn);

void MI_VENC_DEBUG_InitStatTimeInfo(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn);

void MI_VENC_DEBUG_StartRecordStatTimeIntvl(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn, MI_VENC_DEBUG_FlowId_e eFlowId);

void MI_VENC_DEBUG_EndRecordStatTimeIntvl(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn, MI_VENC_DEBUG_FlowId_e eFlowId);

void MI_VENC_DEBUG_AutoUpdateStatTimeIntvl(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn, MI_VENC_DEBUG_FlowId_e eFlowId);

void MI_VENC_DEBUG_UpdateStatTimeInfo(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn, MI_VENC_IMPL_CHNOPS_e eOps, MI_U32 u32PipelinelatencyInUS);

void MI_VENC_DEBUG_GetStatTimeInfo(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn, MI_VENC_DEBUG_FlowId_e eFlowId, MI_VENC_DEBUG_StatTimeInfo_t *pstDstTimeInfo);

void MI_VENC_DEBUG_DumpInputBufIfOutputRaised(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn, MI_VENC_IMPL_EncResult_t *pstEncResult);

void MI_VENC_DEBUG_DumpInputBuf(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn);

void MI_VENC_DEBUG_DumpOutputBuf(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn, void *pVir, MI_U32 u32Size);

void MI_VENC_DEBUG_DumpCustMap(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn);

void MI_VENC_DEBUG_UpdateForceResetFrameCount(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn);

MI_BOOL MI_VENC_DEBUG_NeedForceReset(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn);

void MI_VENC_DEBUG_ShowOutInfo(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn);

MI_BOOL MI_VENC_DEBUG_IsProcfsEnableRecover(mi_venc_DevId_e eDevId);

void MI_VENC_DEBUG_DumpMhalRegWhenHang(mi_venc_DevId_e eDevId);

MI_S32 MI_VENC_DEBUG_AllocDevDbgFsInfoHandle(MI_VENC_DEV VeDev);

void MI_VENC_DEBUG_FreeDevDbgFsInfoHandle(MI_VENC_DEV VeDev);

MI_S32 MI_VENC_DEBUG_AllocChnDbgFsInfoHandle(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn);

void MI_VENC_DEBUG_FreeChnDbgFsInfoHandle(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn);

void MI_VENC_DEBUG_SetStartDumpOut(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn);

void MI_VENC_DEBUG_InitBufferFullRecordList(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn);

void MI_VENC_DEBUG_AddBufferFullRecord(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn, struct CamOsListHead_t *pListHead);

void MI_VENC_DEBUG_DelBufferFullRecord(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn);

MI_BOOL MI_VENC_DEBUG_IsDropInputTask(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn);

MI_BOOL MI_VENC_DEBUG_IsDropOutputTask(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn);

MI_BOOL MI_VENC_DEBUG_IsDumpOut(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn);

MI_BOOL MI_VENC_DEBUG_IsFrcChangedDumpMode(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn);

MI_BOOL MI_VENC_DEBUG_IsDbgSupFrmInfoMode(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn);

MI_BOOL MI_VENC_DEBUG_IsDbgSupFrmWrnMode(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn);

MI_BOOL MI_VENC_DEBUG_IsDbgFrmLostInfoMode(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn);

MI_BOOL MI_VENC_DEBUG_IsDbgFrmLostWrnMode(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn);

void *MI_VENC_DEBUG_InitProcfsParam(void);

void MI_VENC_DEBUG_DeInitProcfsParam(void);

void MI_VENC_Debug_InitProcFs(void);

void MI_VENC_Debug_DeinitProcFs(void);

#endif
