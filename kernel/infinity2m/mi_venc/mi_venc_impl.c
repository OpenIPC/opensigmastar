#include "cam_os_wrapper.h"
#include "cam_os_util_list.h"
#include <linux/kernel.h>
#include <linux/module.h>
#include <linux/string.h>
#include <linux/slab.h>
#include <linux/fs.h>
#include <linux/uaccess.h>
#include <linux/jiffies.h>
#include <linux/interrupt.h>
#include <linux/seq_file.h>
#include <linux/moduleparam.h>
#include <linux/sched.h>
#include "mi_sys_internal.h"
#include "mi_common_datatype.h"
#include "mi_sys_datatype.h"
#include "mhal_common.h"
#include "mhal_cmdq.h"
#include "mi_sys_proc_fs_internal.h"
#include "mi_syscfg_datatype.h"
#include "mi_venc_datatype.h"
#include "mhal_venc.h"
#include "mi_venc_internal.h"
#include "mhal_venc_dummy.h"
#include "venc_util.h"
#include "mi_print.h"
#include "file_access.h"
#include "video_anti_tamper.h"
#include "mi_syscfg.h"
#include "mi_device.h"
#include "mdrv_miu.h"

#define MI_VENC_TCOND_WAIT(tcond, cond, ms) \
    do { \
        unsigned long ulStart = jiffies; \
        do { \
            if (cond) \
                break; \
            CamOsTcondTimedWait(tcond, ms); \
        } while (jiffies - ulStart <= msecs_to_jiffies(ms)); \
    } while (0)
#define DBG_KMSG(line, fmt, args...) MI_SYS_DBG_PRINT(MI_DBG_API, line, "\033[1;32m[MI INFO]: %s[%d]: ", fmt, ##args)
#undef DBG_ENTER
#define DBG_ENTER(line, fmt, args...) MI_SYS_DBG_PRINT(MI_DBG_KMSG, line, "\033[1;36m>>>%s[%d] \n", fmt, ##args)
#define DBG_EXIT(line, fmt, args...) MI_SYS_DBG_PRINT(MI_DBG_KMSG, line, "\033[1;36m<<<%s[%d] \n", fmt, ##args)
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
#define _IS_VALID_VENC_CHANNEL(chn) ((MI_U32)(chn) < VENC_MAX_CHN_NUM)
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
#define MI_VENC_W_ALIGN(IsYUYV, u32BuffAlign) ((IsYUYV) ? (((u32BuffAlign) >> 24) & 0xFF) : (((u32BuffAlign) >> 8) & 0xFF))
#define MI_VENC_H_ALIGN(IsYUYV, u32BuffAlign) ((IsYUYV) ? (((u32BuffAlign) >> 16) & 0xFF) : ((u32BuffAlign) & 0xFF))
#define VENC_MAX_CHN_NUM (16)
#define VENC_FRM_LOST_WIN_MAX (32)
#define MI_VENC_MAX_USER_DATA_LEN (1024)
#define MAX_ROI_AREA (16)

typedef enum
{
    E_MI_VENC_BUFSTATE_IDLE = 0,
    E_MI_VENC_BUFSTATE_ENCODE = 1,
    E_MI_VENC_BUFSTATE_WAIT_CMDQ = 2,
    E_MI_VENC_BUFSTATE_CHECK = 3,
    E_MI_VENC_BUFSTATE_DROP = 4,
    E_MI_VENC_BUFSTATE_DROP_FORCE = 5,
    E_MI_VENC_BUFSTATE_RECOVER = 6,
    E_MI_VENC_BUFSTATE_BUF_FULL = 7,
    E_MI_VENC_BUFSTATE_MAX = 8,
} MI_VENC_BufferState_e;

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
    MI_SYS_RingPool_Record_t stNextFreeSpace;
    MI_U32 u32HasEncodeSize;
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
    MI_SYS_PixelFormat_e eInputFormat;
    MI_VENC_Dev_e eDevType;
    MI_VENC_ChnAttr_t stChnAttr;
    MI_VENC_RcParam_t stRcParam;
    MI_VENC_ParamRef_t stRefParam;
    MI_BOOL bSetConfig;
    MI_BOOL bSetVeAttr;
    MI_BOOL bSetRcAttr;
    MI_BOOL bSetRcParam;
    MI_BOOL bSetVui;
    MI_BOOL bSetRefParam;
    MI_BOOL bSetCrop;
    MI_U32 u32BufSize;
    MI_U32 u32RefBufNum;
    MI_U32 u32LeftStreamBytes;
    MI_BOOL bAllocBuffer;
    MI_BOOL bUseRingRef;
    MHAL_VENC_INST_HANDLE hInst;
    MHAL_VENC_InternalBuf_t stVencInternalBuf;
    MHAL_VENC_RoiCfg_t astRoiCfg[16];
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
        MI_U32 u32FrmBytes[VENC_FRM_LOST_WIN_MAX];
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
    MI_U32 u32DoneCnt;
    MI_VENC_BufferState_e eBufState;
    MI_U64 phyInputYUVBuf1;
    MI_U32 u32InputYUVSize;
    MI_BOOL bBind;
    MI_SYS_BindType_e eBindType;
    MI_U32 u32RingLineCnt;
    MI_U16 u16FrameIdx;
    MI_U16 u16RingBufStartline;
    MI_U16 u16RingBufHeight;
    CamOsTsem_t stPollSemlock;
    MI_COMMON_PollFile_t *pstPollFile;
    MI_U32 u32Gardient;
    MI_VENC_InputSourceConfig_t stInputSourceConfig;
    struct CamOsListHead_t list_head_record_buf_full;
    MI_U32 u32StateMachineMask;
    MI_VENC_DbgFsChnInfo_t stDbgFsChnInfo;
    MI_BOOL bEnabelHistoStaticInfo;
    MI_U32 u32CustMapEnCnt;
    MI_U32 u32CustMapDeCnt;
    MI_U32 u32PicNumIntra;
    MI_U32 u32PicNumMerge;
    MI_U32 u32PicNumSkip;
    MI_VENC_CustMap_t stCustMap[2];
    CamOsTcond_t CustMapWaitqueue;
    CamOsTcond_t ROIWaitqueue;
    MI_BOOL bForceStop;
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
    MI_U32 u32DevId;
    MI_SYS_DRV_HANDLE hMiDev;
    MI_VENC_Dev_e aeMiDevType[3];
    MI_U32 u32MbRate;
    MI_U32 u32MaxChnNum;
    MI_VENC_DevPassRes_t stDevPassRes;
    MI_VENC_ChnRes_t *pastChnRes[8];
    struct MI_VENC_ModRes_s *pstModRes;
    MHAL_VENC_DEV_HANDLE ahHalDev[3];
    MS_U32 au32IrqNum[3];
    MHAL_VENC_Drv_t *apstDrv[3];
    MHAL_VENC_ResolutionAlign_t astAlign[3];
    MHAL_VENC_ResolutionSpec_t astSpec[3];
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
    MI_U32 u32FakeBufFullIsrCnt;
    MI_U32 u32RingFullIsrCnt;
    MI_U32 u32OtherIsrCnt;
    MI_U32 u32ChnIdInJpegImi;
    CamOsTimer_t monitor_timer;
    MI_U32 u32RingChnBitmap;
    MI_S32 s32CacheMmaChn;
    MI_S64 last_wakeup_event_NS;
    MI_U8 u8MaxTaskCnt;
    CamOsAtomic_t stAtomTaskCnt;
    MI_BOOL abRunning[3];  /* a picture is with the encoder; an interrupt without one is not used */
};

struct MI_VENC_ModRes_s
{
    MI_BOOL bInit;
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

static inline void _MI_VENC_IMPL_ReleaseFd(MI_COMMON_PollFile_t *c);
static MI_COMMON_PollFlag_e _MI_VENC_IMPL_PollFdState(MI_COMMON_PollFile_t *c);
static noinline void _MI_VENC_IMPL_SetPollState(MI_VENC_ChnRes_t *pstChnRes);
static inline MS_S32 _MI_VENC_DumpInputBuf(MI_VENC_ChnRes_t *pstChnRes, MI_SYS_BufInfo_t *pstInBuf);
static inline MS_S32 _MI_VENC_DumpOutputBuf(MI_VENC_ChnRes_t *pstChnRes, void *pVir, MI_U32 u32Size);
static void _MI_VENC_ReportDevFps(MI_VENC_Utilization_t *pstUtil, void *pUser);
static inline void _MI_VENC_ReportChnFps(MI_VENC_Utilization_t *pstUtil, void *pUser);
static void _MI_VENC_ReportDevUtil(MI_VENC_Utilization_t *pstUtil, void *pUser);
noinline MS_S32 _MI_VENC_InsertAntiTamperData(MI_VENC_ChnRes_t *pstChnRes);
static inline MS_S32 _MI_VENC_InsertUserData(MI_VENC_ChnRes_t *pstChnRes);
static MI_S32 _MI_VENC_ConvertRc(MI_VENC_ChnRes_t *pstChnRes, MI_VENC_RcAttr_t *pstMiRc, MHAL_VENC_RcInfo_t *pstMhalRc);
static noinline MI_S32 _MI_VENC_GetRcIdx(MI_VENC_RcAttr_t *pstMiRc, MHAL_VENC_Idx_e *peMhalIdx);
static MI_S32 _MI_VENC_SetMhalMaxResolution(MI_VENC_ChnRes_t *pstChnRes, MI_VENC_ChnAttr_t *pstAttr);
static MI_S32 _MI_VENC_SetProfile(MI_VENC_ChnRes_t *pstChnRes, MI_VENC_ChnAttr_t *pstAttr);
static MI_S32 _MI_VENC_SetRestartInterval(MI_VENC_ChnRes_t *pstChnRes, MI_VENC_ChnAttr_t *pstAttr);
static MI_S32 _MI_VENC_ConfigVeAttr(MI_VENC_ChnRes_t *pstChnRes, MI_VENC_ChnAttr_t *pstAttr);
static noinline MI_S32 _MI_VENC_ConfigRcAttr(MI_VENC_ChnRes_t *pstChnRes, MI_VENC_ChnAttr_t *pstAttr);
static MI_S32 _MI_VENC_ConfigInstance(MI_VENC_ChnRes_t *pstChnRes, MI_VENC_ChnAttr_t *pstAttr);
static inline MI_S32 _MI_VENC_CalChnBufsize(MI_VENC_ChnRes_t *pstChnRes);
static MI_S32 _MI_VENC_FreeChnMemory(MI_VENC_ChnRes_t *pstChnRes);
static noinline MI_S32 _MI_VENC_FreeRingPool(MI_VENC_ChnRes_t *pstChnRes);
static MI_S32 _MI_VENC_CreateRingPool(MI_VENC_ChnRes_t *pstChnRes);
static MI_S32 _MI_VENC_AllocBuf(MI_VENC_ChnRes_t *pstChnRes);
static inline MI_S32 _MI_VENC_SetVui(MI_VENC_ChnRes_t *pstChnRes);
static inline MI_S32 _MI_VENC_SetRefParam(MI_VENC_ChnRes_t *pstChnRes, MI_VENC_ParamRef_t *pstRefParam);
static MI_S32 _MI_VENC_SetRcParam(MI_VENC_ChnRes_t *pstChnRes, MI_VENC_RcParam_t *pstRcParam);
static inline MI_S32 _MI_VENC_EnableIdr(MI_VENC_ChnRes_t *pstChnRes);
static inline MI_S32 _MI_VENC_EnableSliceIrq(MI_VENC_ChnRes_t *pstChnRes);
static noinline MI_S32 _MI_VENC_SetRoiCfg(MI_VENC_ChnRes_t *pstChnRes, MI_U32 u32Index);
static inline MI_S32 _MI_VENC_SetCrop(MI_VENC_ChnRes_t *pstChnRes);
static inline MI_S32 _MI_VENC_SetChnConfig(MI_VENC_ChnRes_t *pstChnRes, MI_U32 u32ChnId);
static noinline MI_S32 _MI_VENC_GetResolution(MI_VENC_ChnAttr_t *pstAttr, MI_U32 *pu32PicWidth, MI_U32 *pu32PicHeight);
static noinline MI_S32 _MI_VENC_SetResolution(MI_VENC_ChnAttr_t *pstAttr, MI_U32 u32PicWidth, MI_U32 u32PicHeight);
static noinline MI_S32 _MI_VENC_GetMaxResolution(MI_VENC_ChnAttr_t *pstAttr, MI_U32 *pu32PicWidth, MI_U32 *pu32PicHeight);
static void _MI_VENC_ProcessTaskDone(MI_U32 u32ChnId, MI_SYS_BufInfo_t *pstInBuf, MHAL_VENC_EncResult_t *pstEncResult);
static MI_S32 _MI_VENC_VerifyFps(MI_VENC_ChnAttr_t *pstAttr);
static inline MI_U32 _MI_VENC_ChooseIP(MI_VENC_CHN VeChn, MI_VENC_ChnAttr_t *pstAttr);
static MI_S32 _MI_VENC_ValidateResolution(MI_VENC_ChnAttr_t *pstAttr, MI_VENC_DevRes_t *pstDevRes);
static inline MI_S32 _MI_VENC_UpdateResolution(MI_VENC_ChnRes_t *pstChnRes, MI_U16 u16Width, MI_U16 u16Height);
static inline MI_S32 _MI_VENC_ConfigureEarlyTerminate(MI_VENC_ChnRes_t *pstChnRes, MI_BOOL bEnable);
static noinline MI_S32 _MI_VENC_GetRoiCfg(MI_VENC_ChnRes_t *pstChnRes, MHAL_VENC_RoiMode_e eRoiMode, MHAL_VENC_RoiCfg_t *pstMhalRoiCfg);
static inline MI_S32 _MI_VENC_RestoreChn(MI_VENC_ChnRes_t *pstChnRes);
static inline MI_S32 _MI_VENC_IsFrameLost(MI_VENC_ChnRes_t *pstChnRes, MHAL_VENC_EncResult_t *pstEncResult);
static inline MI_BOOL _MI_VENC_IsSuperFrame(MI_VENC_ChnRes_t *pstChnRes, MHAL_VENC_EncResult_t *pstEncResult);
static inline MI_S32 _MI_VENC_AbortFrame(MI_VENC_ChnRes_t *pstChnRes, MHAL_VENC_EncResult_t *pstEncResult, MI_BOOL *bReencode);
static inline MI_S32 _MI_VENC_SetRefMemRingMode(MI_VENC_ChnRes_t *pstChnRes, MI_BOOL bEnable);
static inline void _MI_VENC_ResetChnRes(MI_VENC_ChnRes_t *pstChnRes);
static inline MI_BOOL _MI_VENC_IsInputRingBufMode(MI_VENC_InputSrcBufferMode_e eInputSrcBufferMode);
static MI_BOOL _MI_VENC_CoherenceCheckRingMode(MI_U32 u32PicHDivideRingH, MI_VENC_InputSrcBufferMode_e eInputSrcBufferMode);
static inline MHAL_VENC_RingBufferMode_e _MI_VENC_MapInputRingModeMi2Mhal(MI_VENC_InputSrcBufferMode_e eInputSrcBufferMode);
static void mi_venc_worker_thread_timeout_monitor(long unsigned int data);
static inline MI_VENC_ChnRes_t *_MI_VENC_AllocChnResHandle(MI_VENC_CHN VeChn);
static inline MI_S32 _MI_VENC_FreeChnResHandle(MI_VENC_CHN VeChn);
static inline MI_VENC_ChnRes_t *_MI_VENC_GetChnResHandle(MI_VENC_CHN VeChn);
static MI_U32 _MI_VENC_FindChnIdByInputYuvAddr(MI_VENC_Dev_e eDevType, MI_VENC_DevRes_t *pstDevRes, MS_U64 phyCurrInBuf);
MI_VENC_Irqreturn_t VENC_MHE_ISR(unsigned int irq, void *data);
MI_VENC_Irqreturn_t VENC_MFE_ISR(unsigned int irq, void *data);
MI_VENC_Irqreturn_t VENC_JPE_ISR(unsigned int irq, void *data);
MI_VENC_Irqreturn_t VENC_IP_ISR(int irq, void *data);
static mi_sys_TaskPrepareRes_e _MI_VENC_OnPreProcessInputTask(MHAL_CMDQ_CmdqInterface_t *pstMHALCMDQ, mi_sys_ChnInputTaskInfo_t *pstInputTask, mi_sys_ChnTaskOutBufConfig_t *pstBufConfig, void *pUsrData);
static mi_sys_TaskStatus_e _MI_VENC_EnqueueInputTask(MHAL_CMDQ_CmdqInterface_t *pstMHALCMDQ, mi_sys_ChnInputTaskInfo_t *pstInputTask, mi_sys_ChnOutputTaskInfo_t *pstOutputTask, void *pUsrData);
static MI_S32 _MI_VENC_BarrierInputTask(MHAL_CMDQ_CmdqInterface_t *pstMHALCMDQ, MI_U32 u32ChnId, void *pUsrData);
static mi_sys_TaskStatus_e _MI_VENC_CheckInputTaskStatus(MHAL_CMDQ_CmdqInterface_t *pstMHALCMDQ, mi_sys_ChnInputTaskInfo_t *pstInputTask, MI_U32 u32MillsecAfterTaskEnqueued, void *pUsrData);
static mi_sys_TaskStatus_e _MI_VENC_DequeueInputTask(MHAL_CMDQ_CmdqInterface_t *pstMHALCMDQ, mi_sys_ChnInputTaskInfo_t *pstInputTask, void *pUsrData);
static mi_sys_TaskStatus_e _MI_VENC_CheckOutputTaskStatus(MHAL_CMDQ_CmdqInterface_t *pstMHALCMDQ, mi_sys_ChnOutputTaskInfo_t *pstOutputTask, MI_U32 u32MillsecAfterTaskEnqueued, void *pUsrData);
static mi_sys_TaskStatus_e _MI_VENC_DequeueOutputTask(MHAL_CMDQ_CmdqInterface_t *pstMHALCMDQ, mi_sys_ChnOutputTaskInfo_t *pstOutputTask, void *pUsrData);
inline MI_BOOL _MI_VENC_NeedIndividualWorkThread(MI_SYS_DRV_HANDLE hDrvHandle, MI_U32 *pu32DummySyncRegAddr, void *pUsrData);
static MI_S32 _MI_VENC_OnGetInputPortBindCapability(MI_SYS_DRV_HANDLE hDrvHandle, mi_sys_BindChnPort_t *pstChnCurInputPort, mi_sys_BindChnPort_t *pstChnPeerOutputPort, mi_sys_PortBindCaps_t *pstPortBindCaps, void *pUsrData);
inline MI_S32 _MI_VENC_OnGetOutputPortBindCapability(MI_SYS_DRV_HANDLE hDrvHandle, mi_sys_BindChnPort_t *pstChnCurOutputPort, mi_sys_BindChnPort_t *pstChnPeerInputPort, mi_sys_PortBindCaps_t *pstPortBindCaps, void *pUsrData);
MI_S32 _MI_VENC_OnBindInputPort(MI_SYS_DRV_HANDLE hDrvHandle, mi_sys_BindChnPort_t *pstChnCurInputPort, mi_sys_BindChnPort_t *pstChnPeerOutputPort, mi_sys_BindSetting_t *pstBindSetting, void *pUsrData);
MI_S32 _MI_VENC_OnUnBindInputPort(MI_SYS_DRV_HANDLE hDrvHandle, mi_sys_BindChnPort_t *pstChnCurInputPort, mi_sys_BindChnPort_t *pstChnPeerOutputPort, void *pUsrData);
MI_S32 _MI_VENC_OnBindOutputPort(MI_SYS_DRV_HANDLE hDrvHandle, mi_sys_BindChnPort_t *pstChnCurOutputPort, mi_sys_BindChnPort_t *pstChnPeerInputPort, mi_sys_BindSetting_t *pstBindSetting, void *pUsrData);
MI_S32 _MI_VENC_OnUnBindOutputPort(MI_SYS_DRV_HANDLE hDrvHandle, mi_sys_BindChnPort_t *pstChnCurOutputPort, mi_sys_BindChnPort_t *pstChnPeerInputPort, void *pUsrData);
static MI_S32 _MI_VENC_OnDumpDevAttr(MI_SYS_DEBUG_HANDLE_t handle, MI_U32 u32DevId, void *pUsrData);
static MI_S32 _MI_VENC_OnDumpChannelAttr(MI_SYS_DEBUG_HANDLE_t handle, MI_U32 u32DevId, void *pUsrData);
static MI_S32 _MI_VENC_OnDumpInputPortAttr(MI_SYS_DEBUG_HANDLE_t handle, MI_U32 u32DevId, void *pUsrData);
static MI_S32 _MI_VENC_OnDumpOutPortAttr(MI_SYS_DEBUG_HANDLE_t handle, MI_U32 u32DevId, void *pUsrData);
static MI_BOOL _MI_VENC_IsHelp(MI_U8 *szArg1);
static noinline MI_S32 _MI_VENC_ProcDbgfsInt(MI_SYS_DEBUG_HANDLE_t handle, MI_U32 u32DevId, MI_U8 argc, MI_U8 **argv, MI_VENC_DbgFsCmd_t *const pstDbgFsCmd, MI_S32 *ps32Value, MI_S32 s32Min, MI_S32 s32Max, char *szHelp);
static MI_S32 _MI_VENC_ProcDumpIn(MI_SYS_DEBUG_HANDLE_t handle, MI_U32 u32DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData);
static MI_S32 _MI_VENC_ProcDumpOut(MI_SYS_DEBUG_HANDLE_t handle, MI_U32 u32DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData);
static MI_S32 _MI_VENC_ProcDumpInBig(MI_SYS_DEBUG_HANDLE_t handle, MI_U32 u32DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData);
static MI_S32 _MI_VENC_ProcDumpDram(MI_SYS_DEBUG_HANDLE_t handle, MI_U32 u32DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData);
static MI_S32 _MI_VENC_ProcDropOut(MI_SYS_DEBUG_HANDLE_t handle, MI_U32 u32DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData);
static MI_S32 _MI_VENC_ProcDropIn(MI_SYS_DEBUG_HANDLE_t handle, MI_U32 u32DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData);
static MI_S32 _MI_VENC_ProcDbgSupFrm(MI_SYS_DEBUG_HANDLE_t handle, MI_U32 u32DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData);
static MI_S32 _MI_VENC_ProcDbgFrmLost(MI_SYS_DEBUG_HANDLE_t handle, MI_U32 u32DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData);
static MI_S32 _MI_VENC_ProcDbgGetStream(MI_SYS_DEBUG_HANDLE_t handle, MI_U32 u32DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData);
static MI_S32 _MI_VENC_ProcEnableRunSh(MI_SYS_DEBUG_HANDLE_t handle, MI_U32 u32DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData);
static inline MI_S32 _MI_VENC_ProcEnableRecover(MI_SYS_DEBUG_HANDLE_t handle, MI_U32 u32DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData);
static MI_S32 _MI_VENC_ProcShowAll(MI_SYS_DEBUG_HANDLE_t handle, MI_U32 u32DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData);
static MI_S32 _MI_VENC_ProcFrameCnt(MI_SYS_DEBUG_HANDLE_t handle, MI_U32 u32DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData);
static MI_S32 _MI_VENC_ProcShowOutInfo(MI_SYS_DEBUG_HANDLE_t handle, MI_U32 u32DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData);
static MI_S32 _MI_VENC_OnHelp(MI_SYS_DEBUG_HANDLE_t handle, MI_U32 u32DevId, void *pUsrData);
static noinline MI_VENC_Dev_e _MI_VENC_MappingModType(MI_VENC_ModType_e eModType);
static noinline MI_S32 _MI_VENC_GetDevIdByCodecType(MI_VENC_Dev_e eDevType, MI_U32 *pu32DevId);
static MI_S32 _MI_VENC_RequestIrq(MI_VENC_DevRes_t *pstDevRes, MI_VENC_Dev_e eDevType);
static noinline MI_S32 _MI_VENC_IMPL_FindChnByInstHandle(MI_VENC_DevId_e eDevId, MHAL_VENC_INST_HANDLE hInst);
static MS_S32 _MI_VENC_IMPL_MiSysAlloc(MHAL_VENC_INST_HANDLE hInst, MS_U8 *pu8MMAHeapName, MS_U8 *pu8Name, MS_U32 u32Size, MS_PHYADDR *phyAddr);
static MS_S32 _MI_VENC_IMPL_MiSysFree(MHAL_VENC_INST_HANDLE hInst, MS_PHYADDR phyAddr);
static void *_MI_VENC_IMPL_MiSysMap(MS_PHYADDR u64PhyAddr, MS_U32 u32Size, MS_BOOL bCache);
static inline void _MI_VENC_IMPL_MiSysUnMap(void *pVirtAddr);
static inline MS_S32 _MI_VENC_IMPL_MiSysVFlushInvCache(void *pVirtAddr, MI_U32 u32Size);
static MI_S32 _MI_VENC_CreateDevice(MI_U32 u32DevId, MI_VENC_Dev_e eDevType);
static inline void _MI_VENC_IMPL_InitModRes(void);
static MI_S32 _MI_VENC_DestroyDevice(MI_U32 u32DevId, MI_VENC_Dev_e eDevType);
MS_S32 MHAL_VENC_CreateDevice(MI_VENC_DevRes_t *pstDevRes, MI_VENC_Dev_e eDevType, void *pOsDev, void **ppBase, int *pSize, MHAL_VENC_DEV_HANDLE *phDev);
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
inline MS_S32 MHAL_VENC_WaitCmdQ(MI_VENC_ChnRes_t *pstChnRes, void *pCmdQ);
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
inline MI_S32 MI_VENC_IMPL_SetH264IdrPicId(MI_VENC_CHN VeChn, MI_VENC_H264IdrPicIdCfg_t *pstH264eIdrPicIdCfg);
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
inline MI_S32 MI_VENC_IMPL_SetModParam(MI_VENC_ModParam_t *pstModParam);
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
MI_S32 MI_VENC_IMPL_GetRuntimeRes(MI_VENC_CHN VeChn, MI_VENC_RuntimeRes_t *pstRuntimeRes);
MI_S32 MI_VENC_IMPL_ApplyCustomMap(MI_VENC_CHN VeChn, MI_VENC_ApplyMap_t *stApplyMap);
MI_S32 MI_VENC_IMPL_GetLastHistoStaticInfo(MI_VENC_CHN VeChn, MI_VENC_FrameHistoStaticInfo_t *pFrameHistoStaticInfo);
MI_S32 MI_VENC_IMPL_SetAdvCustRcAttr(MI_VENC_CHN VeChn, MI_VENC_AdvCustRcAttr_t *pstAdvCustRcAttr, MI_VENC_CustMapInfo_t *pstCustMapInfo);
MI_S32 MI_VENC_IMPL_FreeCustMap(MI_VENC_CHN VeChn);
MI_S32 MI_VENC_IMPL_SetSmartDetInfo(MI_VENC_CHN VeChn, MI_VENC_SmartDetInfo_t *pstSmartDetInfo);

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

static int _MI_VENC_GetFrmLostWin(void)
{
    int win = READ_ONCE(frm_lost_win);

    if (win < 1 || win > VENC_FRM_LOST_WIN_MAX)
    {
        win = win < 1 ? 1 : VENC_FRM_LOST_WIN_MAX;
        DBG_ERR(2663, "frm_lost_win must be 1 to %d\n", VENC_FRM_LOST_WIN_MAX);
        frm_lost_win = win;
    }
    return win;
}

char mock_in[64];
module_param_string(mock_in, mock_in, sizeof(mock_in), 0644);

char mock_out[64];
module_param_string(mock_out, mock_out, sizeof(mock_out), 0644);

int use_ring_ref = 1;
module_param(use_ring_ref, int, 0644);

bool support_hw_ring = TRUE;
module_param(support_hw_ring, bool, 0644);
module_param_named(VENC_support_HWRING, support_hw_ring, bool, 0644);

bool support_jpe_imi = TRUE;
module_param(support_jpe_imi, bool, 0644);
module_param_named(VENC_support_JPEIMI, support_jpe_imi, bool, 0644);

bool use_anti_tamper;
module_param(use_anti_tamper, bool, 0644);

bool h264_height_16x;
module_param(h264_height_16x, bool, 0644);

int max_width = 3840;
module_param(max_width, int, 0644);

int max_height = 2160;
module_param(max_height, int, 0644);

char fw_path[128];
module_param_string(fw_path, fw_path, sizeof(fw_path), 0644);

static MI_VENC_DbgFsCmd_t *pstProcDumpIn;

static MI_VENC_DbgFsCmd_t *pstProcDumpInBig;

static MI_VENC_DbgFsCmd_t *pstProcDumpOut;

static MI_VENC_DbgFsCmd_t *pstProcShowAll;

static MI_VENC_DbgFsCmd_t *pstProcFrameCnt;

static MI_VENC_DbgFsCmd_t *pstProcDropOut;

static MI_VENC_DbgFsCmd_t *pstProcDbgSupFrm;

static MI_VENC_DbgFsCmd_t *pstProcDbgFrmLost;

static MI_VENC_DbgFsCmd_t *pstProcDumpDram;

static MI_VENC_DbgFsCmd_t *pstProcEnableRunShellScirpt;

static MI_VENC_DbgFsCmd_t *pstProcEnableRecover;

static MI_VENC_DbgFsCmd_t *pstProcShowOutInfo;

static MI_VENC_DbgFsCmd_t *pstProcDbgGetStream;

static MI_VENC_DbgFsCmd_t *pstProcDropIn;

static MI_VENC_ModRes_t _stModRes;

static MI_U32 thread_priority = 70;
module_param(thread_priority, int, 0644);
MODULE_PARM_DESC(thread_priority, "set venc work thread priority");

const MHAL_VENC_DevConfig_t astMHalDevConfig[3] = {
    {VENC_IP_ISR, 0, &stDrvMfe, "mfe0", 0xA21FE},
    {VENC_IP_ISR, 0, &stDrvMhe, "mhe0", 0x839B6},
    {VENC_IP_ISR, 0, &stDrvJpe, "jpeg", 0x77880},
};

static const MHAL_VENC_ModuleConfig_t _astMhalModuleCfg[5] = {{NULL}, {NULL}, {"H264", 16, 0x80000001}, {"H265", 16, 0x80010001}, {"JPGE", 16, 0x80020002}};

static MI_VENC_DbgFsGlobalInfo_t _stDbgFsGlobal = {1};

static MI_VENC_DbgFsInfo_t _stDbgFsInfo[2] = {{0, "", 1}, {0, "", 1}};

static const _MI_VENC_DevArray_t _stDevArray[5] = {
    {"I5", {{E_MI_VENC_DEV_H264}, {E_MI_VENC_DEV_H265}, {E_MI_VENC_DEV_JPEG, 1}}},
    {"I6", {{E_MI_VENC_DEV_H264}, {E_MI_VENC_DEV_H265}, {E_MI_VENC_DEV_JPEG, 1}}},
    {"I2M", {{E_MI_VENC_DEV_JPEG, 1}, {E_MI_VENC_DEV_MAX}}},
    {"I6E", {{E_MI_VENC_DEV_H264}, {E_MI_VENC_DEV_H265}, {E_MI_VENC_DEV_JPEG, 1}}},
    {"I6b0", {{E_MI_VENC_DEV_H264}, {E_MI_VENC_DEV_H265}, {E_MI_VENC_DEV_JPEG, 1}}},
};

static mi_sys_ChipIdx_e _eCurrChipIdx;

static MI_VENC_DbgFsCmd_t _astDbgFsCmds[14] = {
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
    {"run_sh", 2, _MI_VENC_ProcEnableRunSh, &pstProcEnableRunShellScirpt},
    {"en_recover", 2, _MI_VENC_ProcEnableRecover, &pstProcEnableRecover},
    {"show_out", 1, _MI_VENC_ProcShowOutInfo, &pstProcShowOutInfo},
    {"dbg_getout", 2, _MI_VENC_ProcDbgGetStream, &pstProcDbgGetStream},
};

static inline void _MI_VENC_IMPL_ReleaseFd(MI_COMMON_PollFile_t *c)
{
    MI_VENC_ChnRes_t *pstChnRes;

    MI_VENC_BUG_ON(690, !c);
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
                mi_sys_Ringpool_GetRecordTotalNum(pstChnRes->htmpRingPoolHandle, FALSE, &pstChnRes->u32RingBufUnreadCount);
            }
            else
            {
                mi_sys_Ringpool_GetRecordTotalNum(pstChnRes->hRingPoolHandle, FALSE, &pstChnRes->u32RingBufUnreadCount);
            }
            if (pstChnRes->stDbgFsChnInfo.s32DbgLevelGetStream > 1)
            {
                MI_SYS_LOG_IMPL_PrintLog("\033[1;32m`%s[%d]: chn%u u32RingBufUnreadCount%u\n\033[0m", __FUNCTION__, 719,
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

static noinline void _MI_VENC_IMPL_SetPollState(MI_VENC_ChnRes_t *pstChnRes)
{
    if (pstChnRes && pstChnRes->pstPollFile)
    {
        CamOsTsemDown(&pstChnRes->stPollSemlock);
        if (pstChnRes->pstPollFile)
        {
            MI_COMMON_WakeUpClient(pstChnRes->pstPollFile);
        }
        CamOsTsemUp(&pstChnRes->stPollSemlock);
    }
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

static inline void _MI_VENC_ReportChnFps(MI_VENC_Utilization_t *pstUtil, void *pUser)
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

noinline MS_S32 _MI_VENC_InsertAntiTamperData(MI_VENC_ChnRes_t *pstChnRes)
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
    else if (E_MI_VENC_MODTYPE_H265E == pstChnRes->stChnAttr.stVeAttr.eType)
    {
        eType = E_MHAL_VENC_265_USER_DATA;
    }
    else
    {
        eType = E_MHAL_VENC_USER_DATA;
    }

    s32Ret = MHAL_VENC_SetParam(pstChnRes, eType, &stUserData);
    if (MI_SUCCESS != s32Ret)
    {
        DBG_ERR(932, "Set Param err 0x%X.\n", s32Ret);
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
        eType = E_MHAL_VENC_USER_DATA;
        if (E_MI_VENC_MODTYPE_H265E == pstChnRes->stChnAttr.stVeAttr.eType)
        {
            eType = E_MHAL_VENC_265_USER_DATA;
        }
    }

    s32Ret = MHAL_VENC_SetParam(pstChnRes, eType, &stUserData);
    if (MI_SUCCESS != s32Ret)
    {
        DBG_ERR(974, "Set Param err 0x%X.\n", s32Ret);
        return MI_ERR_VENC_UNDEFINED;
    }

    return MI_SUCCESS;
}

static MI_S32 _MI_VENC_ConvertRc(MI_VENC_ChnRes_t *pstChnRes, MI_VENC_RcAttr_t *pstMiRc, MHAL_VENC_RcInfo_t *pstMhalRc)
{
    MI_S32 s32Ret = MI_SUCCESS;

    MI_VENC_CHECK_POINTER(pstMiRc);
    MI_VENC_CHECK_POINTER(pstMhalRc);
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
        case E_MI_VENC_RC_MODE_MJPEGFIXQP:
        {
            MHAL_VENC_RcInfo_t stRc;
            int i;

            MHAL_VENC_INIT_PARAM(MHAL_VENC_RcInfo_t, stRc, 1);
            s32Ret = MHAL_VENC_GetParam(pstChnRes, E_MHAL_VENC_JPEG_RC, &stRc);
            if (MI_SUCCESS != s32Ret)
            {
                DBG_ERR(1079, "Get Param err 0x%X.\n", s32Ret);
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
                DBG_ERR(1104, "Get Param err 0x%X.\n", s32Ret);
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
            DBG_WRN(1126, "Unsupported RC mode %d\n", pstMiRc->eRcMode);
            return MI_ERR_VENC_ILLEGAL_PARAM;
    }

    return MI_SUCCESS;
}

static noinline MI_S32 _MI_VENC_GetRcIdx(MI_VENC_RcAttr_t *pstMiRc, MHAL_VENC_Idx_e *peMhalIdx)
{
    MI_VENC_CHECK_POINTER(pstMiRc);
    MI_VENC_CHECK_POINTER(peMhalIdx);

    switch (pstMiRc->eRcMode)
    {
        case E_MI_VENC_RC_MODE_H265CBR:
        case E_MI_VENC_RC_MODE_H265VBR:
        case E_MI_VENC_RC_MODE_H265FIXQP:
            *peMhalIdx = E_MHAL_VENC_265_RC;
            break;
        case E_MI_VENC_RC_MODE_H264CBR:
        case E_MI_VENC_RC_MODE_H264VBR:
        case E_MI_VENC_RC_MODE_H264ABR:
        case E_MI_VENC_RC_MODE_H264FIXQP:
            *peMhalIdx = E_MHAL_VENC_264_RC;
            break;
        case E_MI_VENC_RC_MODE_MJPEGCBR:
        case E_MI_VENC_RC_MODE_MJPEGFIXQP:
            *peMhalIdx = E_MHAL_VENC_JPEG_RC;
            break;
        default:
            DBG_WRN(1158, "Unsupported RC mode %d\n", pstMiRc->eRcMode);
            return MI_ERR_VENC_ILLEGAL_PARAM;
    }

    return MI_SUCCESS;
}

static MI_S32 _MI_VENC_SetMhalMaxResolution(MI_VENC_ChnRes_t *pstChnRes, MI_VENC_ChnAttr_t *pstAttr)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MHAL_VENC_IDX eIdxRes;
    MHAL_VENC_Resoluton_t stMHalResolution;

    MHAL_VENC_INIT_PARAM(MHAL_VENC_Resoluton_t, stMHalResolution, 1);
    stMHalResolution.eFmt = E_MHAL_VENC_FMT_NV12;

    s32Ret = _MI_VENC_GetMaxResolution(pstAttr, &stMHalResolution.u32Width, &stMHalResolution.u32Height);
    if (MI_SUCCESS != s32Ret)
    {
        DBG_ERR(1177, "Unable to get max resolution\n");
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

    if (_eCurrChipIdx >= E_MI_SYS_CHIP_IDX_I6E && E_MI_VENC_MODTYPE_JPEGE != pstAttr->stVeAttr.eType
        && stMHalResolution.u32Width * stMHalResolution.u32Height > max_width * max_height)
    {
        DBG_ERR(1202, "channel max width&heith(%d %d) is over than device max width&height(%d %d)\n",
                stMHalResolution.u32Width, stMHalResolution.u32Height, max_width, max_height);
        return MI_ERR_VENC_ILLEGAL_PARAM;
    }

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

    MHAL_VENC_INIT_PARAM(MHAL_VENC_ParamH264Profile_t, stH264Profile, 1);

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
            DBG_WRN(1231, "profile:%d is not support, set high profile as default\n",
                    pstAttr->stVeAttr.stAttrH264e.u32Profile);
        }

        s32Ret = MHAL_VENC_SetParam(pstChnRes, E_MHAL_VENC_264_PROFILE, &stH264Profile);
        if (MI_SUCCESS != s32Ret)
        {
            DBG_ERR(1236, "Unable to set profile\n");
            return MI_ERR_VENC_ILLEGAL_PARAM;
        }
    }

    return s32Ret;
}

static MI_S32 _MI_VENC_SetRestartInterval(MI_VENC_ChnRes_t *pstChnRes, MI_VENC_ChnAttr_t *pstAttr)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MHAL_VENC_RestartInterval_t stRestartInterval;

    MHAL_VENC_INIT_PARAM(MHAL_VENC_RestartInterval_t, stRestartInterval, 1);

    if (E_MI_VENC_MODTYPE_JPEGE == pstAttr->stVeAttr.eType)
    {
        stRestartInterval.u32RestartIntervalRowCount = pstAttr->stVeAttr.stAttrJpeg.u32RestartMakerPerRowCnt;
        s32Ret = MHAL_VENC_SetParam(pstChnRes, E_MHAL_VENC_JPEG_RESTART_INTERVAL, &stRestartInterval);
        if (MI_SUCCESS != s32Ret)
        {
            DBG_ERR(1255, "Unable to set jpeg restart interval, err:%d\n", s32Ret);
            return MI_ERR_VENC_ILLEGAL_PARAM;
        }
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
    else
    {
        DBG_WRN(1278, "YUV Format not support, use NV12 by default\n");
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

    s32Ret = _MI_VENC_GetResolution(pstAttr, &stMHalResolution.u32Width, &stMHalResolution.u32Height);
    if (MI_SUCCESS != s32Ret)
    {
        DBG_ERR(1299, "Unable to get resolution\n");
        return MI_ERR_VENC_ILLEGAL_PARAM;
    }

    s32Ret = MHAL_VENC_SetParam(pstChnRes, eIdxRes, &stMHalResolution);
    if (MI_SUCCESS != s32Ret)
    {
        DBG_ERR(1306, "Unable to set resolution\n");
        return MI_ERR_VENC_ILLEGAL_PARAM;
    }

    s32Ret = _MI_VENC_SetProfile(pstChnRes, pstAttr);
    if (MI_SUCCESS != s32Ret)
    {
        DBG_ERR(1313, "Unable to set profile\n");
        return MI_ERR_VENC_ILLEGAL_PARAM;
    }

    s32Ret = _MI_VENC_SetRestartInterval(pstChnRes, pstAttr);
    if (MI_SUCCESS != s32Ret)
    {
        DBG_ERR(1320, "Unable to set jpeg restart interval, err:%d\n", s32Ret);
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
                DBG_ERR(1362, "Input RC attr type:%d does not match with expected type:%d\n", eIdxRcIn, eIdxRcExpected);
                return MI_ERR_VENC_ILLEGAL_PARAM;
            }

            s32Ret = MHAL_VENC_SetParam(pstChnRes, eIdxRcExpected, &stMhalRcInfo);
            if (MI_SUCCESS != s32Ret)
            {
                DBG_ERR(1369, "Unable to set RC\n");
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
    else
    {
        DBG_WRN(1393, "YUV Format not support, use NV12 by default\n");
    }

    s32Ret = _MI_VENC_GetResolution(pstAttr, &stMHalResolution.u32Width, &stMHalResolution.u32Height);
    if (MI_SUCCESS != s32Ret)
    {
        DBG_ERR(1398, "Unable to get resolution\n");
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
                DBG_ERR(1430, "Input RC attr type:%d does not match with expected type:%d\n", eIdxRcIn, eIdxRcExpected);
                return MI_ERR_VENC_ILLEGAL_PARAM;
            }

            s32Ret = MHAL_VENC_SetParam(pstChnRes, eIdxRes, &stMHalResolution);
            if (MI_SUCCESS != s32Ret)
            {
                DBG_ERR(1436, "Unable to set resolution\n");
                return MI_ERR_VENC_ILLEGAL_PARAM;
            }

            s32Ret = MHAL_VENC_SetParam(pstChnRes, eIdxRcExpected, &stMhalRcInfo);
            if (MI_SUCCESS != s32Ret)
            {
                DBG_ERR(1443, "Unable to set RC\n");
                return MI_ERR_VENC_ILLEGAL_PARAM;
            }
        }
    }

    s32Ret = _MI_VENC_SetProfile(pstChnRes, pstAttr);
    if (MI_SUCCESS != s32Ret)
    {
        DBG_ERR(1451, "Unable to set profile\n");
        return MI_ERR_VENC_ILLEGAL_PARAM;
    }

    s32Ret = _MI_VENC_SetRestartInterval(pstChnRes, pstAttr);
    if (MI_SUCCESS != s32Ret)
    {
        DBG_ERR(1458, "Unable to set jpeg restart interval, err:%d\n", s32Ret);
        return MI_ERR_VENC_ILLEGAL_PARAM;
    }

    return s32Ret;
}

static inline MI_S32 _MI_VENC_CalChnBufsize(MI_VENC_ChnRes_t *pstChnRes)
{
    MI_S32 s32Ret = MI_SUCCESS;

    if (pstChnRes && !pstChnRes->u32BufSize)
    {
        MI_U32 u32W, u32H, u32Size;

        s32Ret = _MI_VENC_GetResolution(&pstChnRes->stChnAttr, &u32W, &u32H);
        if (MI_SUCCESS != s32Ret)
        {
            DBG_ERR(1480, "Unable to get resolution\n");
            return s32Ret;
        }

        u32Size = u32W * u32H / 2;
        if (u32Size > 640 * 480 / 2)
        {
            pstChnRes->u32BufSize = u32Size;
        }
        else
        {
            pstChnRes->u32BufSize = u32Size * 2;
        }
    }

    return s32Ret;
}

static MI_S32 _MI_VENC_FreeChnMemory(MI_VENC_ChnRes_t *pstChnRes)
{
    MI_S32 s32Ret = MI_ERR_VENC_NULL_PTR;
    int index;

    if (pstChnRes)
    {
        DBG_INFO(1500, "[%s][%d] channel[%u] AlMemInfo:phyAddr[0x%llx] pVirAddr[%p] RefMemInfo:phyAddr[0x%llx]\n",
                 __FUNCTION__, 1500, pstChnRes->u32ChnId, pstChnRes->stAlMemInfo.phyAddr, pstChnRes->stAlMemInfo.pVirAddr,
                 pstChnRes->stRefMemInfo.phyAddr);

        if (pstChnRes->stAlMemInfo.pVirAddr)
        {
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

static void _MI_VENC_FreeCustMaps(MI_VENC_ChnRes_t *pstChnRes)
{
    MI_U32 i;

    for (i = 0; i < ARRAY_SIZE(pstChnRes->stCustMap); i++)
    {
        pstChnRes->stCustMap[i].bAvailable = FALSE;
        if (pstChnRes->stCustMap[i].pVirAddr)
        {
            mi_sys_UnVmap(pstChnRes->stCustMap[i].pVirAddr);
            pstChnRes->stCustMap[i].pVirAddr = NULL;
        }
        if (pstChnRes->stCustMap[i].phyAddr)
        {
            mi_sys_PrivateDevChnHeapFree(E_MI_MODULE_ID_VENC, pstChnRes->pstDevRes->u32DevId, pstChnRes->u32ChnId,
                                         pstChnRes->stCustMap[i].phyAddr);
            pstChnRes->stCustMap[i].phyAddr = 0;
        }
    }
}

static noinline MI_S32 _MI_VENC_FreeRingPool(MI_VENC_ChnRes_t *pstChnRes)
{
    MI_S32 s32Ret = MI_SUCCESS;

    if (pstChnRes)
    {
        if (pstChnRes->hRingPoolHandle)
        {
            CamOsTsemDown(&pstChnRes->stPollSemlock);
            MI_VENC_BUG_ON(1545, mi_sys_RingPool_Destroy(E_MI_MODULE_ID_VENC, pstChnRes->pstDevRes->u32DevId , pstChnRes->u32ChnId,pstChnRes->hRingPoolHandle));
            pstChnRes->hRingPoolHandle = NULL;
            CamOsTsemUp(&pstChnRes->stPollSemlock);
        }

        if (pstChnRes->htmpRingPoolHandle)
        {
            MI_VENC_BUG_ON(1551, mi_sys_RingPool_Destroy(E_MI_MODULE_ID_VENC, pstChnRes->pstDevRes->u32DevId , pstChnRes->u32ChnId,pstChnRes->htmpRingPoolHandle));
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
        DBG_ERR(1570, "mi_sys_GetChnMMAConf failed 0x%x\n", s32Ret);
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
        MI_VENC_BUG_ON(1580, pstChnRes->u32MaxStrmCnt == 0);
        stRingPoolConfig.u32MinAllocSize = pstChnRes->u32BufSize / pstChnRes->u32MaxStrmCnt;

        stRingPoolConfig.u32Alignment = 32;
        stRingPoolConfig.OnContentAvailable = NULL;
        stRingPoolConfig.OnFreeSpaceAvailable = NULL;
        stRingPoolConfig.pDrvPrivateData = NULL;
        CamOsSnprintf(szBufName, sizeof(szBufName), "venc-ring-mem%d", pstChnRes->u32ChnId);

        CamOsTsemDown(&pstChnRes->stPollSemlock);
        s32Ret = mi_sys_RingPool_Create(E_MI_MODULE_ID_VENC, pstChnRes->pstDevRes->u32DevId, pstChnRes->u32ChnId, pu8MMAHeapName, (MI_U8 *)szBufName,
                                        &stRingPoolConfig, &pstChnRes->hRingPoolHandle);
        CamOsTsemUp(&pstChnRes->stPollSemlock);

        pstChnRes->u32BufSize = stRingPoolConfig.u32SizeOfPool;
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
        DBG_ERR(1638, "QueryBufSize\n");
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
                DBG_ERR(1653, "mi_sys_MMA_Alloc_Timeout %s\n", szBufName);
                return MI_ERR_VENC_NOTREADY;
            }

            pstChnRes->stAlMemInfo.pVirAddr =
                mi_sys_Vmap(pstChnRes->stAlMemInfo.phyAddr, pstChnRes->stAlMemInfo.u32BufSize, TRUE);
            if (!pstChnRes->stAlMemInfo.pVirAddr)
            {
                mi_sys_PrivateDevChnHeapFree(E_MI_MODULE_ID_VENC, pstChnRes->pstDevRes->u32DevId, pstChnRes->u32ChnId, pstChnRes->stAlMemInfo.phyAddr);
                pstChnRes->stAlMemInfo.phyAddr = 0;
                DBG_ERR(1664, "null stAlMemInfo.pVirAddr\n");
                return MI_ERR_VENC_NOTREADY;
            }
            DBG_INFO(1668, "[%s][%d] AlMemInfo:phyAddr[0x%llx] pVirAddr[%p] size[0x%x]\n", __FUNCTION__, 1668,
                     pstChnRes->stAlMemInfo.phyAddr, pstChnRes->stAlMemInfo.pVirAddr, pstChnRes->stAlMemInfo.u32BufSize);
        }
    }

    if (pstChnRes->stVencInternalBuf.u32IntrRefBufSize)
    {
        if (!pstChnRes->stVencInternalBuf.u32RefBufNum)
        {
            DBG_ERR(1677, "Split u32RefBufNum must > 0 \n", pstChnRes->stVencInternalBuf.u32RefBufNum);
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
                DBG_ERR(1688, "mi_sys_MMA_Alloc_Timeout %s\n", szBufName);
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
                DBG_ERR(1700, "mi_sys_MMA_Alloc_Timeout %s\n", szBufName);
                return MI_ERR_VENC_NOTREADY;
            }
            pstChnRes->stVencInternalBuf.stRefBuf[index].u64phyAddress = pstChnRes->stRefMemSplitInfo[index].phyAddr;
        }
    }

    pstChnRes->stVencInternalBuf.phyIntrAlPhyBuf = pstChnRes->stAlMemInfo.phyAddr;
    pstChnRes->stVencInternalBuf.pu8IntrAlVirBuf = pstChnRes->stAlMemInfo.pVirAddr;

    return MI_SUCCESS;
}

static inline MI_S32 _MI_VENC_SetVui(MI_VENC_ChnRes_t *pstChnRes)
{
    MI_S32 s32Ret = MI_SUCCESS;

    if (E_MI_VENC_MODTYPE_H264E == pstChnRes->stChnAttr.stVeAttr.eType)
        s32Ret = MHAL_VENC_SetParam(pstChnRes, E_MHAL_VENC_264_VUI, &pstChnRes->stH264Vui);
    else if (E_MI_VENC_MODTYPE_H265E == pstChnRes->stChnAttr.stVeAttr.eType)
        s32Ret = MHAL_VENC_SetParam(pstChnRes, E_MHAL_VENC_265_VUI, &pstChnRes->stH265Vui);
    else
    {
        return MI_ERR_VENC_NOT_SUPPORT;
    }

    if (MI_SUCCESS != s32Ret)
    {
        DBG_ERR(1744, "Set Param err 0x%X.\n", s32Ret);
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
            return MI_ERR_VENC_NOT_SUPPORT;
    }

    MHAL_VENC_INIT_PARAM(MHAL_VENC_ParamRef_t, stRefParam, 1);
    stRefParam.u32Base = pstRefParam->u32Base;
    stRefParam.u32Enhance = pstRefParam->u32Enhance;
    stRefParam.bEnablePred = pstRefParam->bEnablePred;

    s32Ret = MHAL_VENC_SetParam(pstChnRes, eMhalIndex, &stRefParam);
    if (MI_SUCCESS != s32Ret)
    {
        DBG_ERR(1778, "Set Param err 0x%X.\n", s32Ret);
        s32Ret = MI_ERR_VENC_ILLEGAL_PARAM;
    }
    else
    {
        s32Ret = _MI_VENC_SetMhalMaxResolution(pstChnRes, &pstChnRes->stChnAttr);
        if (MI_SUCCESS != s32Ret)
        {
            DBG_ERR(1786, "CH%2d Failed to set max resolution\n", pstChnRes->u32ChnId);
            s32Ret = MI_ERR_VENC_ILLEGAL_PARAM;
        }
        else
        {
            _MI_VENC_FreeChnMemory(pstChnRes);

            s32Ret = _MI_VENC_AllocBuf(pstChnRes);
            if (MI_SUCCESS != s32Ret)
            {
                _MI_VENC_FreeChnMemory(pstChnRes);
                DBG_ERR(1798, "CH%2d Failed to re-allocate :%X\n", pstChnRes->u32ChnId, s32Ret);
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
        DBG_ERR(1812, "fail\n");
        CamOsTsemUp(&pstChnRes->semLock);
        s32Ret = MI_VENC_IMPL_DestroyChn(pstChnRes->u32ChnId);
        CamOsTsemDown(&pstChnRes->semLock);
    }

    return s32Ret;
}

static MI_S32 _MI_VENC_SetRcParam(MI_VENC_ChnRes_t *pstChnRes, MI_VENC_RcParam_t *pstRcParam)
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
        DBG_WRN(1841, "Dev%d is not support SetRcParam\n", pstChnRes->stChnAttr.stVeAttr.eType);
        return MI_ERR_VENC_NOT_SUPPORT;
    }

    if (E_MI_VENC_RC_MODE_MJPEGCBR == pstChnRes->stChnAttr.stRcAttr.eRcMode)
    {
        MHAL_VENC_RcInfo_t stRcInfo;

        MHAL_VENC_INIT_PARAM(MHAL_VENC_RcInfo_t, stRcInfo, 1);
        s32Ret = MHAL_VENC_GetParam(pstChnRes, E_MHAL_VENC_JPEG_RC, &stRcInfo);
        if (MI_SUCCESS != s32Ret)
        {
            DBG_ERR(1852, "Get Param err 0x%X.\n", s32Ret);
            return MI_ERR_VENC_UNDEFINED;
        }
        stRcInfo.stAttrMJPGCbr.u32MaxQfactor = pstRcParam->stParamMjpegCbr.u32MaxQfactor;
        stRcInfo.stAttrMJPGCbr.u32MinQfactor = pstRcParam->stParamMjpegCbr.u32MinQfactor;
        s32Ret = MHAL_VENC_SetParam(pstChnRes, E_MHAL_VENC_JPEG_RC, &stRcInfo);
        if (MI_SUCCESS != s32Ret)
        {
            DBG_ERR(1862, "Get Param err 0x%X.\n", s32Ret);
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
        case E_MI_VENC_RC_MODE_H265CBR:
            stParamRcInfo.eRcMode = E_MHAL_VENC_RC_PARAM_H265CBR;
            break;
        case E_MI_VENC_RC_MODE_H265VBR:
            stParamRcInfo.eRcMode = E_MHAL_VENC_RC_PARAM_H265VBR;
            break;
        default:
            DBG_WRN(1882, "Chn%d Rc Mode is not support SetRcParam:%d\n", pstChnRes->pstDevRes->u32DevId,
                    pstChnRes->stChnAttr.stRcAttr.eRcMode);
            return MI_ERR_VENC_NOT_SUPPORT;
    }

    s32Ret = MHAL_VENC_GetParam(pstChnRes, eMhalIndex, &stParamRcInfo);
    if (MI_SUCCESS != s32Ret)
    {
        DBG_ERR(1888, "Get RC_Advance Param err 0x%X.\n", s32Ret);
        return MI_ERR_VENC_UNDEFINED;
    }

    if (pstChnRes->stChnAttr.stRcAttr.eRcMode == E_MI_VENC_RC_MODE_H264CBR)
    {
        stParamRcInfo.eRcMode = E_MHAL_VENC_RC_PARAM_H264CBR;
        stParamRcInfo.stParamH264Cbr.u32MaxQp = pstRcParam->stParamH264Cbr.u32MaxQp;
        stParamRcInfo.stParamH264Cbr.u32MinQp = pstRcParam->stParamH264Cbr.u32MinQp;
        stParamRcInfo.stParamH264Cbr.s32IPQPDelta = pstRcParam->stParamH264Cbr.s32IPQPDelta;
        stParamRcInfo.stParamH264Cbr.u32MaxIQp = pstRcParam->stParamH264Cbr.u32MaxIQp;
        stParamRcInfo.stParamH264Cbr.u32MinIQp = pstRcParam->stParamH264Cbr.u32MinIQp;
        stParamRcInfo.stParamH264Cbr.u32MaxIPProp = pstRcParam->stParamH264Cbr.u32MaxIPProp;
        stParamRcInfo.stParamH264Cbr.u32MaxISize = 0;
        stParamRcInfo.stParamH264Cbr.u32MaxPSize = 0;
    }
    else if (pstChnRes->stChnAttr.stRcAttr.eRcMode == E_MI_VENC_RC_MODE_H264VBR)
    {
        stParamRcInfo.eRcMode = E_MHAL_VENC_RC_PARAM_H264VBR;
        stParamRcInfo.stParamH264Vbr.s32IPQPDelta = pstRcParam->stParamH264VBR.s32IPQPDelta;
        stParamRcInfo.stParamH264Vbr.s32ChangePos = pstRcParam->stParamH264VBR.s32ChangePos;
        stParamRcInfo.stParamH264Vbr.u32MinIQP = pstRcParam->stParamH264VBR.u32MinIQp;
        stParamRcInfo.stParamH264Vbr.u32MaxIQP = pstRcParam->stParamH264VBR.u32MaxIQp;
        stParamRcInfo.stParamH264Vbr.u32MaxIPProp = pstRcParam->stParamH264VBR.u32MaxIPProp;
        stParamRcInfo.stParamH264Vbr.u32MaxISize = 0;
        stParamRcInfo.stParamH264Vbr.u32MaxPSize = 0;
    }
    else if (pstChnRes->stChnAttr.stRcAttr.eRcMode == E_MI_VENC_RC_MODE_H265CBR)
    {
        stParamRcInfo.eRcMode = E_MHAL_VENC_RC_PARAM_H265CBR;
        stParamRcInfo.stParamH265Cbr.u32MaxQp = pstRcParam->stParamH265Cbr.u32MaxQp;
        stParamRcInfo.stParamH265Cbr.u32MinQp = pstRcParam->stParamH265Cbr.u32MinQp;
        stParamRcInfo.stParamH265Cbr.s32IPQPDelta = pstRcParam->stParamH265Cbr.s32IPQPDelta;
        stParamRcInfo.stParamH265Cbr.u32MaxIQp = pstRcParam->stParamH265Cbr.u32MaxIQp;
        stParamRcInfo.stParamH265Cbr.u32MinIQp = pstRcParam->stParamH265Cbr.u32MinIQp;
        stParamRcInfo.stParamH265Cbr.u32MaxIPProp = pstRcParam->stParamH265Cbr.u32MaxIPProp;
        stParamRcInfo.stParamH265Cbr.u32MaxISize = 0;
        stParamRcInfo.stParamH265Cbr.u32MaxPSize = 0;
    }
    else if (pstChnRes->stChnAttr.stRcAttr.eRcMode == E_MI_VENC_RC_MODE_H265VBR)
    {
        stParamRcInfo.eRcMode = E_MHAL_VENC_RC_PARAM_H265VBR;
        stParamRcInfo.stParamH265Vbr.s32IPQPDelta = pstRcParam->stParamH265Vbr.s32IPQPDelta;
        stParamRcInfo.stParamH265Vbr.s32ChangePos = pstRcParam->stParamH265Vbr.s32ChangePos;
        stParamRcInfo.stParamH265Vbr.u32MinIQP = pstRcParam->stParamH265Vbr.u32MinIQp;
        stParamRcInfo.stParamH265Vbr.u32MaxIQP = pstRcParam->stParamH265Vbr.u32MaxIQp;
        stParamRcInfo.stParamH265Vbr.u32MaxIPProp = pstRcParam->stParamH265Vbr.u32MaxIPProp;
        stParamRcInfo.stParamH265Vbr.u32MaxISize = 0;
        stParamRcInfo.stParamH265Vbr.u32MaxPSize = 0;
    }
    else
    {
        DBG_WRN(1940, "Chn%d Rc Mode is not support SetRcParam:%d\n", pstChnRes->pstDevRes->u32DevId,
                pstChnRes->stChnAttr.stRcAttr.eRcMode);
        return MI_ERR_VENC_NOT_SUPPORT;
    }

    s32Ret = MHAL_VENC_SetParam(pstChnRes, eMhalIndex, &stParamRcInfo);
    if (MI_SUCCESS != s32Ret)
    {
        DBG_ERR(1947, "Set Param err 0x%X.\n", s32Ret);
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
        DBG_ERR(1964, "Set Param err 0x%X.\n", s32Ret);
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
    else if (E_MI_VENC_MODTYPE_H265E == pstChnRes->stChnAttr.stVeAttr.eType)
    {
        eIdx = E_MHAL_VENC_265_I_SPLIT_CTL;
    }
    else
    {
        return MI_ERR_VENC_NOT_SUPPORT;
    }
    if (pstChnRes->stCtx.bByFrame == TRUE)
    {
        return MI_ERR_VENC_NOT_SUPPORT;
    }

    stSplit.u32SliceRowCount = 16;
    stSplit.bSliceIrqEnable = TRUE;
    stSplit.bSplitEnable = TRUE;
    s32Ret = MHAL_VENC_SetParam(pstChnRes, eIdx, &stSplit);
    if (MI_SUCCESS != s32Ret)
    {
        DBG_ERR(1993, "Set Param err 0x%X.\n", s32Ret);
        return MI_ERR_VENC_UNDEFINED;
    }

    return s32Ret;
}

static noinline MI_S32 _MI_VENC_SetRoiCfg(MI_VENC_ChnRes_t *pstChnRes, MI_U32 u32Index)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MHAL_VENC_IDX eMhalIndex = E_MHAL_VENC_ROI;

    MI_VENC_BUG_ON(2003, pstChnRes == NULL || u32Index >= MAX_ROI_AREA);

    if (pstChnRes->astRoiCfg[u32Index].stVerCtl.u32Size == sizeof(MHAL_VENC_RoiCfg_t))
    {
        if (E_MI_VENC_MODTYPE_H264E == pstChnRes->stChnAttr.stVeAttr.eType)
        {
            eMhalIndex = E_MHAL_VENC_264_ROI;
        }
        else if (E_MI_VENC_MODTYPE_H265E == pstChnRes->stChnAttr.stVeAttr.eType)
        {
            eMhalIndex = E_MHAL_VENC_265_ROI;
        }

        s32Ret = MHAL_VENC_SetParam(pstChnRes, eMhalIndex, &pstChnRes->astRoiCfg[u32Index]);
        if (MI_SUCCESS != s32Ret)
        {
            DBG_ERR(2018, "Set Param err 0x%X.\n", s32Ret);
            return MI_ERR_VENC_UNDEFINED;
        }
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
        DBG_ERR(2045, "Set Param err 0x%X. en:%d (%d,%d %dx%d)\n", s32Ret, stCropCfg.bEnable, stCropCfg.stRect.u32X,
                stCropCfg.stRect.u32Y, stCropCfg.stRect.u32W, stCropCfg.stRect.u32H);
    }

    return s32Ret;
}

static inline MI_S32 _MI_VENC_SetChnConfig(MI_VENC_ChnRes_t *pstChnRes, MI_U32 u32ChnId)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_U32 i;

    DBG_ENTER(2056, "Chn %d\n", pstChnRes->u32ChnId);

    if (pstChnRes->bStart)
    {
        MI_S32 s32MhalRet;
        MHAL_VENC_ParamInt_t stDummy;

        MHAL_VENC_INIT_PARAM(MHAL_VENC_ParamInt_t, stDummy, 1);
        s32MhalRet = MHAL_VENC_SetParam(pstChnRes, E_MHAL_VENC_IDX_STREAM_OFF, &stDummy);
        if (MI_SUCCESS != s32MhalRet)
        {
            DBG_ERR(2065, "Unable to temp STREAM off at ch%2d err:%X\n", u32ChnId, s32MhalRet);
            return MI_ERR_VENC_UNDEFINED;
        }
    }

    if (pstChnRes->bSetVeAttr)
    {
        s32Ret = _MI_VENC_ConfigVeAttr(pstChnRes, &pstChnRes->stChnAttr);
        if (MI_SUCCESS != s32Ret)
        {
            DBG_ERR(2076, "CH%2d Failed to config instance\n", u32ChnId);
            return s32Ret;
        }
        pstChnRes->bSetVeAttr = FALSE;
    }

    if (pstChnRes->bSetRefParam)
    {
        s32Ret = _MI_VENC_SetRefParam(pstChnRes, &pstChnRes->stRefParam);
        if (MI_SUCCESS != s32Ret)
        {
            DBG_ERR(2088, "CH%2d Failed to Set RefParam, err 0x%X.\n", u32ChnId, s32Ret);
            return s32Ret;
        }
        pstChnRes->bSetRefParam = FALSE;
    }

    if (pstChnRes->bSetCrop)
    {
        s32Ret = _MI_VENC_SetCrop(pstChnRes);
        if (MI_SUCCESS != s32Ret)
        {
            DBG_ERR(2100, "CH%2d Failed to Set Crop, err 0x%X.\n", u32ChnId, s32Ret);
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
            DBG_ERR(2113, "Unable to temp STREAM on at ch%2d err:%X\n", u32ChnId, s32MhalRet);
            return MI_ERR_VENC_UNDEFINED;
        }

        for (i = 0; i < MAX_ROI_AREA; i++)
        {
            s32Ret = _MI_VENC_SetRoiCfg(pstChnRes, i);
            if (MI_SUCCESS != s32Ret)
            {
                DBG_ERR(2122, "CH%2d Failed to Set Roi, err 0x%X.\n", u32ChnId, s32Ret);
                return s32Ret;
            }
        }
    }

    return s32Ret;
}

static noinline MI_S32 _MI_VENC_GetResolution(MI_VENC_ChnAttr_t *pstAttr, MI_U32 *pu32PicWidth, MI_U32 *pu32PicHeight)
{
    MI_S32 s32Ret = MI_SUCCESS;

    MI_VENC_BUG_ON(2135, pstAttr==NULL || pu32PicWidth==NULL || pu32PicHeight==NULL);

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
            DBG_WRN(2152, "Unsupport the encode type[%u]\n", pstAttr->stVeAttr.eType);
            return MI_ERR_VENC_NOT_SUPPORT;
    }

    return s32Ret;
}

static noinline MI_S32 _MI_VENC_SetResolution(MI_VENC_ChnAttr_t *pstAttr, MI_U32 u32PicWidth, MI_U32 u32PicHeight)
{
    MI_S32 s32Ret = MI_SUCCESS;

    MI_VENC_BUG_ON(2162, pstAttr==NULL);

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
            DBG_WRN(2179, "Unsupport the encode type[%u]\n", pstAttr->stVeAttr.eType);
            return MI_ERR_VENC_NOT_SUPPORT;
    }

    return s32Ret;
}

static noinline MI_S32 _MI_VENC_GetMaxResolution(MI_VENC_ChnAttr_t *pstAttr, MI_U32 *pu32PicWidth, MI_U32 *pu32PicHeight)
{
    MI_S32 s32Ret = MI_SUCCESS;

    MI_VENC_BUG_ON(2190, pstAttr==NULL || pu32PicWidth==NULL || pu32PicHeight==NULL);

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
            DBG_WRN(2207, "Unsupport the encode type[%u]\n", pstAttr->stVeAttr.eType);
            return MI_ERR_VENC_NOT_SUPPORT;
    }

    return s32Ret;
}

static void _MI_VENC_ProcessTaskDone(MI_U32 u32ChnId, MI_SYS_BufInfo_t *pstInBuf, MHAL_VENC_EncResult_t *pstEncResult)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_VENC_DevRes_t *pstDevRes;
    MI_VENC_ChnRes_t *pstChnRes = _MI_VENC_GetChnResHandle(u32ChnId);
    MI_U32 u32CurEncodeSize;

    pstDevRes = pstChnRes->pstDevRes;
    MI_VENC_BUG_ON(2224, !pstInBuf || !pstEncResult);

    if (pstEncResult->u32OutputBufUsed <= pstChnRes->u32HasEncodeSize)
    {
        DBG_KMSG(2229, "chn[%u] u64SeqNum[%llu] u32OutputBufUsed[0x%x] u32HasEncodeSize[0x%x]\n", pstChnRes->u32ChnId,
                 pstChnRes->u64SeqNum, pstEncResult->u32OutputBufUsed, pstChnRes->u32HasEncodeSize);
        pstChnRes->u32HasEncodeSize = pstEncResult->u32OutputBufUsed;
    }

    u32CurEncodeSize = pstEncResult->u32OutputBufUsed - pstChnRes->u32HasEncodeSize;
    if (u32CurEncodeSize == 0)
    {
        DBG_KMSG(2243, "chn[%u] u64SeqNum[%llu] u32OutputBufUsed[0x%x] u32HasEncodeSize[0x%x] u32CurEncodeSize[0x%x] u32BufSize[0x%x]\n",
                 pstChnRes->u32ChnId, pstChnRes->u64SeqNum, pstEncResult->u32OutputBufUsed,
                 pstChnRes->u32HasEncodeSize, u32CurEncodeSize, pstChnRes->stNextFreeSpace.u32Length);
    }

    pstChnRes->stNextFreeSpace.u64ExtFlags |= (pstChnRes->stChnAttr.stVeAttr.eType << 1) | (pstEncResult->stFrameInfo.eRefType << 4);
    pstChnRes->stNextFreeSpace.u64ExtFlags |= 1;
    pstChnRes->stNextFreeSpace.u32Length = u32CurEncodeSize;
    if (pstInBuf->u64Pts == (MI_U64)-1)
    {
        pstChnRes->stNextFreeSpace.u64Pts = pstDevRes->last_wakeup_event_NS / 1000;
    }
    else
    {
        pstChnRes->stNextFreeSpace.u64Pts = pstInBuf->u64Pts;
    }
    pstChnRes->stNextFreeSpace.u64SeqNum = pstChnRes->u64SeqNum;
    pstChnRes->stNextFreeSpace.bEndOfStream = pstInBuf->bEndOfStream;

    _MI_VENC_DumpOutputBuf(pstChnRes, pstChnRes->stNextFreeSpace.VA_In_Kernel, u32CurEncodeSize);

    if (!pstChnRes->stDbgFsChnInfo.bDropOutputTask)
    {
        s32Ret = mi_sys_RingPool_AppendTailContentTailRecord(pstChnRes->hRingPoolHandle, FALSE, TRUE, &pstChnRes->stNextFreeSpace);
        if (MI_SUCCESS != s32Ret)
        {
            MI_VENC_BUG(2274);
        }
        _MI_VENC_IMPL_SetPollState(pstChnRes);
    }
    else
    {
        DBG_INFO(2282, "dev[%u] chn[%u] bDropOutputTask[%u] drop output task directly\n", pstDevRes->u32DevId,
                 pstChnRes->u32ChnId, pstChnRes->stDbgFsChnInfo.bDropOutputTask);
    }
    pstChnRes->u32HasEncodeSize = 0;
    pstChnRes->u64SeqNum++;
    pstChnRes->u32LeftStreamBytes += pstEncResult->u32OutputBufUsed;
}

static MI_S32 _MI_VENC_VerifyFps(MI_VENC_ChnAttr_t *pstAttr)
{
    MI_U32 *pu32SrcFrmRateNum, *pu32SrcFrmRateDen;

    switch (pstAttr->stRcAttr.eRcMode)
    {
        case E_MI_VENC_RC_MODE_H264CBR:
            pu32SrcFrmRateNum = &pstAttr->stRcAttr.stAttrH264Cbr.u32SrcFrmRateNum;
            pu32SrcFrmRateDen = &pstAttr->stRcAttr.stAttrH264Cbr.u32SrcFrmRateDen;
            break;
        case E_MI_VENC_RC_MODE_H264VBR:
            pu32SrcFrmRateNum = &pstAttr->stRcAttr.stAttrH264Vbr.u32SrcFrmRateNum;
            pu32SrcFrmRateDen = &pstAttr->stRcAttr.stAttrH264Vbr.u32SrcFrmRateDen;
            break;
        case E_MI_VENC_RC_MODE_H264FIXQP:
            pu32SrcFrmRateNum = &pstAttr->stRcAttr.stAttrH264FixQp.u32SrcFrmRateNum;
            pu32SrcFrmRateDen = &pstAttr->stRcAttr.stAttrH264FixQp.u32SrcFrmRateDen;
            break;
        case E_MI_VENC_RC_MODE_H264ABR:
            pu32SrcFrmRateNum = &pstAttr->stRcAttr.stAttrH264Abr.u32SrcFrmRateNum;
            pu32SrcFrmRateDen = &pstAttr->stRcAttr.stAttrH264Abr.u32SrcFrmRateDen;
            break;
        case E_MI_VENC_RC_MODE_MJPEGCBR:
            pu32SrcFrmRateNum = &pstAttr->stRcAttr.stAttrMjpegCbr.u32SrcFrmRateNum;
            pu32SrcFrmRateDen = &pstAttr->stRcAttr.stAttrMjpegCbr.u32SrcFrmRateDen;
            break;
        case E_MI_VENC_RC_MODE_MJPEGFIXQP:
            pu32SrcFrmRateNum = &pstAttr->stRcAttr.stAttrMjpegFixQp.u32SrcFrmRateNum;
            pu32SrcFrmRateDen = &pstAttr->stRcAttr.stAttrMjpegFixQp.u32SrcFrmRateDen;
            break;
        case E_MI_VENC_RC_MODE_H265CBR:
            pu32SrcFrmRateNum = &pstAttr->stRcAttr.stAttrH265Cbr.u32SrcFrmRateNum;
            pu32SrcFrmRateDen = &pstAttr->stRcAttr.stAttrH265Cbr.u32SrcFrmRateDen;
            break;
        case E_MI_VENC_RC_MODE_H265VBR:
            pu32SrcFrmRateNum = &pstAttr->stRcAttr.stAttrH265Vbr.u32SrcFrmRateNum;
            pu32SrcFrmRateDen = &pstAttr->stRcAttr.stAttrH265Vbr.u32SrcFrmRateDen;
            break;
        case E_MI_VENC_RC_MODE_H265FIXQP:
            pu32SrcFrmRateNum = &pstAttr->stRcAttr.stAttrH265FixQp.u32SrcFrmRateNum;
            pu32SrcFrmRateDen = &pstAttr->stRcAttr.stAttrH265FixQp.u32SrcFrmRateDen;
            break;
        default:
            DBG_ERR(2332, "Rc mode is not support\n", pstAttr->stRcAttr.eRcMode);
            return MI_ERR_VENC_ILLEGAL_PARAM;
    }

    if (*pu32SrcFrmRateDen == 0)
    {
        DBG_ERR(2337, "Input invalid u32SrcFrmRateDen:%d. Overwrite it into 1\n", *pu32SrcFrmRateDen);
        *pu32SrcFrmRateDen = 1;
    }

    if (*pu32SrcFrmRateNum == 0)
    {
        DBG_ERR(2342, "Input invalid u32SrcFrmRateNum:%d. Overwrite it into 30\n", *pu32SrcFrmRateNum);
        *pu32SrcFrmRateNum = 30;
    }

    if (*pu32SrcFrmRateNum / *pu32SrcFrmRateDen > 60)
    {
        DBG_ERR(2347, "Input invalid FPS:%d/%d is over 60, set 30/1 by default\n", *pu32SrcFrmRateNum,
                *pu32SrcFrmRateDen);
        *pu32SrcFrmRateNum = 30;
        *pu32SrcFrmRateDen = 1;
    }

    return MI_SUCCESS;
}

static inline MI_U32 _MI_VENC_ChooseIP(MI_VENC_CHN VeChn, MI_VENC_ChnAttr_t *pstAttr)
{
    MI_U32 u32DevId = E_MI_VENC_DEV_ID_MAX;
    MI_U32 u32MbCurChn;
    MI_VENC_DevRes_t *apstDevRes[2] = {NULL, NULL};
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
                case E_MI_VENC_RC_MODE_H264VBR:
                case E_MI_VENC_RC_MODE_H264ABR:
                    _stModRes.pastChnRes[VeChn]->u32MbRate = u32MbCurChn * pstAttr->stRcAttr.stAttrH264Cbr.u32SrcFrmRateNum
                                           / pstAttr->stRcAttr.stAttrH264Cbr.u32SrcFrmRateDen;
                    break;
                case E_MI_VENC_RC_MODE_H264FIXQP:
                    _stModRes.pastChnRes[VeChn]->u32MbRate = u32MbCurChn * pstAttr->stRcAttr.stAttrH264FixQp.u32SrcFrmRateNum
                                           / pstAttr->stRcAttr.stAttrH264FixQp.u32SrcFrmRateDen;
                    break;
                default:
                    DBG_ERR(2392, "stVeAttr.eType[%d] and stRcAttr.eRcMode[%d] dismatched\n", pstAttr->stVeAttr.eType,
                            pstAttr->stRcAttr.eRcMode);
                    return E_MI_VENC_DEV_ID_MAX;
            }
            u32DevId = apstDevRes[0] - _stModRes.astDevRes;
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
                case E_MI_VENC_RC_MODE_H265VBR:
                    _stModRes.pastChnRes[VeChn]->u32MbRate = u32MbCurChn * pstAttr->stRcAttr.stAttrH265Cbr.u32SrcFrmRateNum
                                           / pstAttr->stRcAttr.stAttrH265Cbr.u32SrcFrmRateDen;
                    break;
                case E_MI_VENC_RC_MODE_H265FIXQP:
                    _stModRes.pastChnRes[VeChn]->u32MbRate = u32MbCurChn * pstAttr->stRcAttr.stAttrH265FixQp.u32SrcFrmRateNum
                                           / pstAttr->stRcAttr.stAttrH265FixQp.u32SrcFrmRateDen;
                    break;
                default:
                    DBG_ERR(2422, "stVeAttr.eType[%d] and stRcAttr.eRcMode[%d] dismatched\n", pstAttr->stVeAttr.eType,
                            pstAttr->stRcAttr.eRcMode);
                    return E_MI_VENC_DEV_ID_MAX;
            }
            u32DevId = apstDevRes[0] - _stModRes.astDevRes;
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
    MI_U32 u32WAligned, u32HAligned;

    MI_VENC_Dev_e eDevType;

    s32Ret = _MI_VENC_GetResolution(pstAttr, &u32W, &u32H);
    if (s32Ret != MI_SUCCESS)
    {
        DBG_ERR(2449, "Unable to get resolution\n");
        return MI_ERR_VENC_ILLEGAL_PARAM;
    }

    s32Ret = _MI_VENC_GetMaxResolution(pstAttr, &u32MaxW, &u32MaxH);
    if (s32Ret != MI_SUCCESS)
    {
        DBG_ERR(2456, "Unable to get max resolution\n");
        return MI_ERR_VENC_ILLEGAL_PARAM;
    }

    if (u32W > u32MaxW || u32H > u32MaxH)
    {
        DBG_ERR(2462, "Resolution requested(%dx%d) exceeds max resolution(%dx%d)\n", u32W, u32H, u32MaxW, u32MaxH);
        return MI_ERR_VENC_ILLEGAL_PARAM;
    }

    eDevType = _MI_VENC_MappingModType(pstAttr->stVeAttr.eType);
    if (E_MI_VENC_DEV_MAX == eDevType)
    {
        DBG_ERR(2469, "Dev type error.\n");
        return MI_ERR_VENC_ILLEGAL_PARAM;
    }

    if (pstDevRes)
    {
        u32WAligned = u32W & (pstDevRes->astAlign[eDevType].u32AlignW - 1);
        u32HAligned = u32H & (pstDevRes->astAlign[eDevType].u32AlignH - 1);
        if (u32WAligned || u32HAligned)
        {
            DBG_ERR(2485, "Invalid Resolution %dx%d, which should align with %dx%d\n", u32W, u32H,
                    pstDevRes->astAlign[eDevType].u32AlignW, pstDevRes->astAlign[eDevType].u32AlignH);
            return MI_ERR_VENC_ILLEGAL_PARAM;
        }
    }
    else
    {
        DBG_WRN(2475, "NULL device\n");
    }
    if (u32W < pstDevRes->astSpec[eDevType].u32MinWidth || u32H < pstDevRes->astSpec[eDevType].u32MinHeight)
    {
        DBG_ERR(2492, "Invalid Resolution %dx%d, MinWidth is %d and MinHeight is %d\n", u32W, u32H,
                pstDevRes->astSpec[eDevType].u32MinWidth, pstDevRes->astSpec[eDevType].u32MinHeight);
        return MI_ERR_VENC_ILLEGAL_PARAM;
    }

    if (u32W > pstDevRes->astSpec[eDevType].u32MaxWidth || u32W * u32H > pstDevRes->astSpec[eDevType].u32MaxPixel)
    {
        DBG_ERR(2498, "Invalid Resolution %dx%d, MaxWidth is %d and MaxPixel is %d\n", u32W, u32H,
                pstDevRes->astSpec[eDevType].u32MaxWidth, pstDevRes->astSpec[eDevType].u32MaxPixel);
        return MI_ERR_VENC_ILLEGAL_PARAM;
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
        DBG_ERR(2515, "Unable to get resolution\n");
        return s32Ret;
    }

    s32Ret = _MI_VENC_SetResolution(pstAttr, u16Width, u16Height);
    if (s32Ret != MI_SUCCESS)
    {
        DBG_ERR(2522, "Unable to set resolution\n");
        return s32Ret;
    }

    s32Ret = _MI_VENC_ValidateResolution(pstAttr, pstChnRes->pstDevRes);
    if (s32Ret != MI_SUCCESS)
    {
        if (_MI_VENC_SetResolution(pstAttr, u32OriWidth, u32OriHeight) != MI_SUCCESS)
        {
            DBG_ERR(2532, "Unable to set resolution\n");
        }
        return s32Ret;
    }

    DBG_WRN(2538, "Auto change chn[%d] resolution from [%dx%d] to [%dx%d]\n", pstChnRes->u32ChnId, u32OriWidth, u32OriHeight,
            u16Width, u16Height);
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
            DBG_ERR(2558, "Unable to open early terminate\n");
            return MI_ERR_VENC_ILLEGAL_PARAM;
        }
        DBG_INFO(2562, "successfully configure early terminate:[%u]\n", bEnable);
    }

    return s32Ret;
}

static noinline MI_S32 _MI_VENC_GetRoiCfg(MI_VENC_ChnRes_t *pstChnRes, MHAL_VENC_RoiMode_e eRoiMode, MHAL_VENC_RoiCfg_t *pstMhalRoiCfg)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MHAL_VENC_IDX eMhalIndex = E_MHAL_VENC_ROI;

    if (pstMhalRoiCfg == NULL || pstChnRes == NULL)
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
    if (E_MI_VENC_MODTYPE_H264E == pstChnRes->stChnAttr.stVeAttr.eType)
    {
        eMhalIndex = E_MHAL_VENC_264_ROI;
    }
    else if (E_MI_VENC_MODTYPE_H265E == pstChnRes->stChnAttr.stVeAttr.eType)
    {
        eMhalIndex = E_MHAL_VENC_265_ROI;
    }
    pstMhalRoiCfg->eRoiMode = eRoiMode;

    s32Ret = MHAL_VENC_GetParam(pstChnRes, eMhalIndex, (MHAL_VENC_Param_t *)pstMhalRoiCfg);
    if (s32Ret != MI_SUCCESS)
    {
        DBG_ERR(2595, "Get Param err 0x%X.\n", s32Ret);
        return MI_ERR_VENC_UNDEFINED;
    }

    return s32Ret;
}

static inline MI_S32 _MI_VENC_RestoreChn(MI_VENC_ChnRes_t *pstChnRes)
{
    MI_S32 s32Ret;
    MHAL_VENC_ParamInt_t stInt;

    MHAL_VENC_INIT_PARAM(MHAL_VENC_ParamInt_t, stInt, 1);
    stInt.u32Val = 0;
    s32Ret = MHAL_VENC_SetParam(pstChnRes, E_MHAL_VENC_RESTORE, (MHAL_VENC_Param_t *)&stInt);
    if (s32Ret != MI_SUCCESS)
    {
        DBG_ERR(2609, "Unable to restore at CH%2d err:%X\n", pstChnRes->u32ChnId, s32Ret);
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
            MI_VENC_PRINT_LV(TRUE, 2622, "CH%2d I:%d\n", pstChnRes->u32ChnId, pstEncResult->u32OutputBufUsed);
        }
        else
        {
            MI_VENC_PRINT_LV(TRUE, 2626, "CH%2d P:%d\n", pstChnRes->u32ChnId, pstEncResult->u32OutputBufUsed);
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
                                   / _MI_VENC_GetFrmLostWin();
                if (u32CurFrameBytes > u32FrmThr)
                {
                    pstChnRes->stFLCtx.s16DropGap = pstChnRes->stFrameLost.u32EncFrmGaps - 1;
                    if (pstChnRes->stDbgFsChnInfo.s32DbgFrmLost > 0)
                    {
                        DBG_WRN(2657, "CH%2d Frame Lost\n", pstChnRes->u32ChnId);
                    }
                    pstChnRes->stFLCtx.u32WindowBytes -= pstChnRes->stFLCtx.u32FrmBytes[pstChnRes->stFLCtx.u16Idx];
                    pstChnRes->stFLCtx.u32FrmBytes[pstChnRes->stFLCtx.u16Idx] = 0;
                    pstChnRes->stFLCtx.u16Idx++;
                    if (pstChnRes->stFLCtx.u16Idx >= _MI_VENC_GetFrmLostWin())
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
            MI_VENC_PRINT_LV(pstChnRes->stDbgFsChnInfo.s32DbgFrmLost > 1, 2676, "--\n");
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
                DBG_ERR(2706, "0 byte rate\n");
                u32ByteRate = 1;
            }

            pstChnRes->stFLCtx.u32IFrmThr =
                (MI_U64)(pstChnRes->stFrameLost.u32FrmLostBpsThr / 8) * pstEncResult->u32OutputBufUsed / u32ByteRate;
            if (pstChnRes->stDbgFsChnInfo.s32DbgFrmLost > 1)
            {
                MI_VENC_PRINT_LV(TRUE, 2713, "u32ByteRate:%d (bps:%d)\n", u32ByteRate, u32ByteRate * 8);
                MI_VENC_PRINT_LV(TRUE, 2715, "New I.thr:%d  (%d/%d)\n", pstChnRes->stFLCtx.u32IFrmThr, u32ByteRate * 8,
                                 pstChnRes->stFrameLost.u32FrmLostBpsThr);
            }

            if (pstChnRes->stFLCtx.u32LastGopBytes && pstChnRes->stFLCtx.u32GopFrmCnt)
            {
                pstChnRes->stFLCtx.u32PFrmThr = (MI_U64)(pstChnRes->stFrameLost.u32FrmLostBpsThr / 8)
                                                * pstChnRes->stFLCtx.u32GopPBytes * 12 / 10 / u32ByteRate
                                                / pstChnRes->stFLCtx.u32GopFrmCnt;
                if (pstChnRes->stDbgFsChnInfo.s32DbgFrmLost > 1)
                {
                    MI_VENC_PRINT_LV(TRUE, 2724, "GopBytes:%d Last:%d cnt:%d\n", pstChnRes->stFLCtx.u32GopPBytes,
                                     pstChnRes->stFLCtx.u32LastGopBytes, pstChnRes->stFLCtx.u32GopFrmCnt);
                    MI_VENC_PRINT_LV(TRUE, 2725, "New P.thr:%d\n", pstChnRes->stFLCtx.u32PFrmThr);
                }
            }
        }
        else
        {
            pstChnRes->stFLCtx.u32WindowBytes = pstChnRes->stFLCtx.u32WindowBytes + pstEncResult->u32OutputBufUsed
                                                - pstChnRes->stFLCtx.u32FrmBytes[pstChnRes->stFLCtx.u16Idx];
            pstChnRes->stFLCtx.u32FrmBytes[pstChnRes->stFLCtx.u16Idx] = pstEncResult->u32OutputBufUsed;
            pstChnRes->stFLCtx.u16Idx++;
            if (pstChnRes->stFLCtx.u16Idx >= _MI_VENC_GetFrmLostWin())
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
            MI_VENC_PRINT_LV(pstChnRes->stDbgFsChnInfo.s32DbgSupFrm > 1, 2778, "CH%2d I_bit:%d\n", pstChnRes->u32ChnId,
                             pstEncResult->u32OutputBufUsed * 8);
            if (pstEncResult->u32OutputBufUsed * 8 >= pstChnRes->stSuperFrame.u32SuperIFrmBitsThr)
            {
                if (pstChnRes->stDbgFsChnInfo.s32DbgSupFrm > 0)
                {
                    DBG_WRN(2783, "Super I Frame: CH%02d bits:%d, thr:%d, times:%d\n", pstChnRes->u32ChnId,
                            pstEncResult->u32OutputBufUsed * 8, pstChnRes->stSuperFrame.u32SuperIFrmBitsThr,
                            pstChnRes->stFLCtx.u8AbortCnt);
                }
                bSuperFrame = TRUE;
            }
        }
        else
        {
            MI_VENC_PRINT_LV(pstChnRes->stDbgFsChnInfo.s32DbgSupFrm > 1, 2790, "CH%2d P_bit:%d\n", pstChnRes->u32ChnId,
                             pstEncResult->u32OutputBufUsed * 8);
            if (pstEncResult->u32OutputBufUsed * 8 >= pstChnRes->stSuperFrame.u32SuperPFrmBitsThr)
            {
                if (pstChnRes->stDbgFsChnInfo.s32DbgSupFrm > 0)
                {
                    DBG_WRN(2795, "Super P Frame: CH%02d bits:%d, thr:%d, times:%d\n", pstChnRes->u32ChnId,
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
    MI_S32 err = MI_SUCCESS;
    MS_S32 s32MhalRet;
    MI_BOOL bShrinkNextFrame = (E_MI_VENC_SUPERFRM_REENCODE == pstChnRes->stSuperFrame.eSuperFrmMode);

    if (pstChnRes->stChnAttr.stVeAttr.eType != E_MI_VENC_MODTYPE_JPEGE)
    {
        if (_eCurrChipIdx == E_MI_SYS_CHIP_IDX_I6E)
        {
            DBG_WRN(2818, "Fail to re-encode/discard, generate next GOP\n");
            pstChnRes->bRequestIdr = TRUE;
            *bReencode = FALSE;
            return err;
        }
        _MI_VENC_RestoreChn(pstChnRes);
    }

    if ((pstChnRes->stFLCtx.u8AbortCnt == reencode_max_cnt && bShrinkNextFrame)
        || (pstChnRes->stFLCtx.u8AbortCnt == discard_max_cnt && !bShrinkNextFrame))
    {
        pstChnRes->stFLCtx.u8AbortCnt--;
        DBG_WRN(2833, "Fail to re-encode/discard, generate next GOP\n");
        pstChnRes->bRequestIdr = TRUE;
        *bReencode = FALSE;
    }
    else
    {
        MHAL_VENC_FrameCfg_t stFrame;

        pstChnRes->stFLCtx.u8AbortCnt++;
        MHAL_VENC_INIT_PARAM(MHAL_VENC_FrameCfg_t, stFrame, 1);
        stFrame.s8QpOffset = pstChnRes->stFLCtx.u8AbortCnt * (bShrinkNextFrame ? reencode_dqp : discard_dqp);
        stFrame.u32IFrmSizeThr = pstChnRes->stSuperFrame.u32SuperIFrmBitsThr * 9 / 10;
        stFrame.u32PFrmSizeThr = pstChnRes->stSuperFrame.u32SuperPFrmBitsThr * 9 / 10;
        s32MhalRet = MHAL_VENC_SetParam(pstChnRes, E_MHAL_VENC_FRAME_CFG, (MHAL_VENC_Param_t *)&stFrame);
        if (s32MhalRet != MI_SUCCESS)
        {
            DBG_ERR(2857, "Unable to set frame cfg at CH%2d err:%X\n", pstChnRes->u32ChnId, s32MhalRet);
        }
    }

    return err;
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
        DBG_ERR(2873, "Set Param err 0x%X.\n", s32Ret);
        return s32Ret;
    }

    return s32Ret;
}

static inline void _MI_VENC_ResetChnRes(MI_VENC_ChnRes_t *pstChnRes)
{
    pstChnRes->bAllocBuffer = TRUE;
    pstChnRes->bRequestIdr = FALSE;
    pstChnRes->bEnableIdr = FALSE;
    pstChnRes->bRequestEnableIdr = FALSE;
    pstChnRes->bSetConfig = FALSE;
    pstChnRes->bSetVeAttr = FALSE;
    pstChnRes->bSetRcAttr = FALSE;
    pstChnRes->bSetRcParam = FALSE;
    pstChnRes->bCreate = FALSE;
    pstChnRes->bStart = FALSE;
    pstChnRes->u32InFrameCnt = 0;
    pstChnRes->u32InDropCnt = 0;
    pstChnRes->u32InBlockCnt = 0;
    pstChnRes->u32OutFrameCnt = 0;
    pstChnRes->u32OutDropCnt = 0;
    pstChnRes->u32ReEncCnt = 0;
    pstChnRes->u32DoneCnt = 0;
    pstChnRes->u32QueryCnt = 0;
    pstChnRes->u32GetStreamCnt = 0;
    pstChnRes->u32RlsStreamCnt = 0;
    pstChnRes->u32PollReadyCnt = 0;
    pstChnRes->u32PollFailCnt = 0;
    memset(pstChnRes->astRoiCfg, 0, sizeof(pstChnRes->astRoiCfg));
    pstChnRes->u32RingBufTotalCount = 0;
    pstChnRes->u32RingBufUnreadCount = 0;
    pstChnRes->hRingPoolHandle = NULL;
    pstChnRes->u32HasEncodeSize = 0;
}

static inline MI_BOOL _MI_VENC_IsInputRingBufMode(MI_VENC_InputSrcBufferMode_e eInputSrcBufferMode)
{
    return (eInputSrcBufferMode == E_MI_VENC_INPUT_MODE_RING_ONE_FRM
            || eInputSrcBufferMode == E_MI_VENC_INPUT_MODE_RING_HALF_FRM);
}

static MI_BOOL _MI_VENC_CoherenceCheckRingMode(MI_U32 u32PicHDivideRingH, MI_VENC_InputSrcBufferMode_e eInputSrcBufferMode)
{
    if (u32PicHDivideRingH == 1)
    {
        if (eInputSrcBufferMode == E_MI_VENC_INPUT_MODE_RING_ONE_FRM)
        {
            return TRUE;
        }
        DBG_ERR(2943, "eInputRingBufferMode:%u is wrong value\n", eInputSrcBufferMode);
        return FALSE;
    }
    else if (u32PicHDivideRingH == 2)
    {
        if (eInputSrcBufferMode == E_MI_VENC_INPUT_MODE_RING_HALF_FRM)
        {
            return TRUE;
        }
        DBG_ERR(2953, "eInputRingBufferMode:%u is wrong value\n", eInputSrcBufferMode);
        return FALSE;
    }
    else
    {
        DBG_ERR(2958, "only support one and half buffer mode\n");
        return FALSE;
    }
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
            DBG_ERR(2977, "cannot support this input ring mode:%u\n", eInputSrcBufferMode);
            break;
    }

    return eMhalRingBufferMode;
}

static void mi_venc_worker_thread_timeout_monitor(long unsigned int data)
{
    MI_VENC_DevRes_t *pstDevRes = (MI_VENC_DevRes_t *)data;

    mi_sys_NotifyWakeupISREvent(pstDevRes->hMiDev, 0);
}

static inline MI_VENC_ChnRes_t *_MI_VENC_AllocChnResHandle(MI_VENC_CHN VeChn)
{
    if (_stModRes.pastChnRes[VeChn] == NULL)
    {
        _stModRes.pastChnRes[VeChn] = CamOsMemAlloc(sizeof(MI_VENC_ChnRes_t));
        if (_stModRes.pastChnRes[VeChn] == NULL)
        {
            return NULL;
        }
        memset(_stModRes.pastChnRes[VeChn], 0, sizeof(MI_VENC_ChnRes_t));
        CamOsTsemInit(&_stModRes.pastChnRes[VeChn]->semLock, 1);
        CamOsTsemInit(&_stModRes.pastChnRes[VeChn]->stPollSemlock, 1);
        _stModRes.pastChnRes[VeChn]->pstPollFile = NULL;
    }

    return _stModRes.pastChnRes[VeChn];
}

static inline MI_S32 _MI_VENC_FreeChnResHandle(MI_VENC_CHN VeChn)
{
    if (_stModRes.pastChnRes[VeChn])
    {
        MI_COMMON_PollDetach(&_stModRes.pastChnRes[VeChn]->pstPollFile);
        CamOsTsemDeinit(&_stModRes.pastChnRes[VeChn]->semLock);
        CamOsTsemDeinit(&_stModRes.pastChnRes[VeChn]->stPollSemlock);
        CamOsMemRelease(_stModRes.pastChnRes[VeChn]);
        _stModRes.pastChnRes[VeChn] = NULL;
    }

    return MI_SUCCESS;
}

static inline MI_VENC_ChnRes_t *_MI_VENC_GetChnResHandle(MI_VENC_CHN VeChn)
{
    return _stModRes.pastChnRes[VeChn];
}

static MI_U32 _MI_VENC_FindChnIdByInputYuvAddr(MI_VENC_Dev_e eDevType, MI_VENC_DevRes_t *pstDevRes, MS_U64 phyCurrInBuf)
{
    MI_U32 u32ChnId;
    MI_U32 u32FoundChnId = -1;
    MI_VENC_ChnRes_t *pstChnRes;

    for (u32ChnId = 0; u32ChnId < VENC_MAX_CHN_NUM; u32ChnId++)
    {
        pstChnRes = _stModRes.pastChnRes[u32ChnId];
        if (pstChnRes && pstChnRes->bCreate && pstChnRes->pstDevRes == pstDevRes && pstChnRes->phyInputYUVBuf1 == phyCurrInBuf)
        {
            if (u32FoundChnId != -1)
            {
                DBG_ERR(3042, "dev[%u] found twice channel[%u/%u] occur isr, must be wrong\n", eDevType, u32FoundChnId, u32ChnId);
                MI_VENC_BUG(3043);
            }
            u32FoundChnId = u32ChnId;
        }
    }

    return u32FoundChnId;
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

MI_VENC_Irqreturn_t VENC_IP_ISR(int irq, void *data)
{
    MI_S32 s32Ret;
    MI_VENC_Dev_e eDevType = *(MI_VENC_Dev_e *)data;
    MI_U32 u32DevId;
    MHAL_VENC_EncStatus_t engStatus;
    MI_VENC_DevRes_t *pstDevRes = NULL;
    MI_VENC_ChnRes_t *pstChnRes = NULL;

    _MI_VENC_GetDevIdByCodecType(eDevType, &u32DevId);
    pstDevRes = _stModRes.astDevRes + u32DevId;
    if (pstDevRes)
    {
        if (pstDevRes->aeMiDevType[eDevType] >= E_MI_VENC_DEV_MAX)
        {
            DBG_ERR(3092, "Invalid eMiDevType %d\n", pstDevRes->aeMiDevType[eDevType]);
            return IRQ_HANDLED;
        }
    }
    else
    {
        DBG_ERR(3098, "Null input pointer.\n");
    }

    pstDevRes->u32IsrCnt++;
    s32Ret = MHAL_VENC_GetEngStatus(pstDevRes, eDevType, &engStatus);
    if (!READ_ONCE(pstDevRes->abRunning[eDevType]) || (s32Ret != MI_SUCCESS && s32Ret != MI_ERR_VENC_UNDEFINED))
    {
        if (s32Ret == MI_ERR_VENC_UNDEFINED)
        {
            MHAL_VENC_IsrProc(pstDevRes, eDevType);
        }
        pstDevRes->u32OtherIsrCnt++;
        return IRQ_NONE;
    }
    if (s32Ret != MI_ERR_VENC_UNDEFINED)
    {
        switch (engStatus.eEncSts)
        {
            case E_MHAL_VENC_FRM_DONE:
                DBG_INFO(3108, "eDevType[%u] frame done\n", eDevType);
                pstDevRes->u32FrmDoneIsrCnt++;
                break;
            case E_MHAL_VENC_BUF_RDY_UNDER_RUN:
            {
                MHAL_VENC_AddOutBuf_t addOutBuf;
                MI_U32 u32FoundChnId = _MI_VENC_FindChnIdByInputYuvAddr(eDevType, pstDevRes, engStatus.phyCurrInBuf);

                if (u32FoundChnId == -1)
                {
                    DBG_ERR(3048, "eDevType[%u] no channel encodes 0x%llx\n", eDevType, engStatus.phyCurrInBuf);
                    break;
                }
                pstChnRes = _MI_VENC_GetChnResHandle(u32FoundChnId);
                pstDevRes->u32BufFullIsrCnt++;

                if (pstChnRes->stNextFreeSpace.u32Length > engStatus.u32CurrOutBufSize)
                {
                    DBG_KMSG(3126, "chn%u stNextFreeSpace.u32Length:0x%x > engStatus.u32CurrOutBufSize:0x%x\n",
                             pstChnRes->u32ChnId, pstChnRes->stNextFreeSpace.u32Length, engStatus.u32CurrOutBufSize);
                    if (engStatus.u32CurrOutBufSize == 0)
                    {
                        DBG_ERR(3132, "chn%u stNextFreeSpace.u32Length:0x%x > engStatus.u32CurrOutBufSize:0x%x\n",
                                pstChnRes->u32ChnId, pstChnRes->stNextFreeSpace.u32Length, engStatus.u32CurrOutBufSize);
                        MHAL_VENC_EncodeCancel(pstChnRes);
                        pstChnRes->eBufState = E_MI_VENC_BUFSTATE_DROP_FORCE;
                        break;
                    }
                    pstDevRes->u32FakeBufFullIsrCnt++;
                    pstChnRes->stNextFreeSpace.u32Length = engStatus.u32CurrOutBufSize;
                }
                else if (pstChnRes->stNextFreeSpace.u32Length < engStatus.u32CurrOutBufSize)
                {
                    DBG_ERR(3146, "chn%u stNextFreeSpace.u32Length:0x%x < engStatus.u32CurrOutBufSize:0x%x\n",
                            pstChnRes->u32ChnId, pstChnRes->stNextFreeSpace.u32Length, engStatus.u32CurrOutBufSize);
                    MHAL_VENC_EncodeCancel(pstChnRes);
                    pstChnRes->eBufState = E_MI_VENC_BUFSTATE_DROP_FORCE;
                    break;
                }

                pstChnRes->u32HasEncodeSize += pstChnRes->stNextFreeSpace.u32Length;

                if (pstChnRes->stDbgFsChnInfo.s32DumpOut > 0 && pstChnRes->eBufState != E_MI_VENC_BUFSTATE_DROP)
                {
                    MI_VENC_BufFullRecord_t *pstRecord = kmalloc(sizeof(MI_VENC_BufFullRecord_t), GFP_ATOMIC);

                    if (pstRecord)
                    {
                        pstRecord->VA_In_Kernel = pstChnRes->stNextFreeSpace.VA_In_Kernel;
                        pstRecord->u32Length = pstChnRes->stNextFreeSpace.u32Length;
                        CAM_OS_LIST_ADD_TAIL(&pstRecord->list_entry_record_buf_full, &pstChnRes->list_head_record_buf_full);
                    }
                }

                if (pstChnRes->eBufState != E_MI_VENC_BUFSTATE_DROP)
                {
                    pstChnRes->stNextFreeSpace.bEndOfStream = FALSE;
                    pstChnRes->stNextFreeSpace.u64ExtFlags |= pstChnRes->stChnAttr.stVeAttr.eType << 1;
                    MI_VENC_BUG_ON(3170, pstChnRes->stNextFreeSpace.u32Length == 0);
                    s32Ret = mi_sys_RingPool_AppendTailContentTailRecord(pstChnRes->hRingPoolHandle, TRUE, FALSE, &pstChnRes->stNextFreeSpace);
                    if (s32Ret != MI_SUCCESS)
                    {
                        DBG_ERR(3175, "eDevType[%u] chn[%u] mi_sys_RingPool_AppendTailContentTailRecord ret=%d\n", eDevType, u32FoundChnId, s32Ret);
                        MI_VENC_BUG(3176);
                    }
                    pstChnRes->eBufState = E_MI_VENC_BUFSTATE_BUF_FULL;

                    s32Ret = mi_sys_RingPool_EnsureTailSpaceInISR(pstChnRes->hRingPoolHandle, &pstChnRes->stNextFreeSpace, FALSE);
                    if (s32Ret != MI_SUCCESS)
                    {
                        pstChnRes->eBufState = E_MI_VENC_BUFSTATE_DROP;
                        DBG_KMSG(3186, "eDevType[%u] chn[%u] drop frame due to output buffer full\n", eDevType, u32FoundChnId);
                    }
                }

                memset(&addOutBuf, 0, sizeof(addOutBuf));
                if (pstChnRes->eBufState == E_MI_VENC_BUFSTATE_DROP)
                {
                    addOutBuf.u32OutBuffSize = pstChnRes->stNextFreeSpace.u32Length & ~0xf;
                }
                else
                {
                    addOutBuf.u32OutBuffSize = pstChnRes->stNextFreeSpace.u32Length;
                }
                addOutBuf.phyOutBuff = pstChnRes->stNextFreeSpace.PA;
                MHAL_VENC_EncodeAddOutBuff(pstDevRes, eDevType, &addOutBuf);
                break;
            }
            case E_MHAL_VENC_SLICE_DONE:
            {
                MHAL_VENC_AddOutBuf_t addOutBuf;
                MI_U32 u32FoundChnId = _MI_VENC_FindChnIdByInputYuvAddr(eDevType, pstDevRes, engStatus.phyCurrInBuf);

                if (u32FoundChnId == -1)
                {
                    DBG_ERR(3048, "eDevType[%u] no channel encodes 0x%llx\n", eDevType, engStatus.phyCurrInBuf);
                    break;
                }
                pstChnRes = _MI_VENC_GetChnResHandle(u32FoundChnId);
                if (eDevType != E_MI_VENC_DEV_JPEG)
                {
                    pstChnRes->stNextFreeSpace.u32Length = engStatus.u32CurrOutBufSize;
                    pstChnRes->u32HasEncodeSize += engStatus.u32CurrOutBufSize;

                    if (pstChnRes->eBufState != E_MI_VENC_BUFSTATE_DROP)
                    {
                        pstChnRes->stNextFreeSpace.bEndOfStream = FALSE;
                        MI_VENC_BUG_ON(3214, pstChnRes->stNextFreeSpace.u32Length == 0);
                        s32Ret = mi_sys_RingPool_AppendTailContentTailRecord(pstChnRes->hRingPoolHandle, TRUE, FALSE, &pstChnRes->stNextFreeSpace);
                        if (s32Ret != MI_SUCCESS)
                        {
                            DBG_ERR(3219, "eDevType[%u] chn[%u] mi_sys_RingPool_AppendTailContentTailRecord ret=%d\n", eDevType, u32FoundChnId, s32Ret);
                            MI_VENC_BUG(3220);
                        }

                        s32Ret = mi_sys_RingPool_EnsureTailSpaceInISR(pstChnRes->hRingPoolHandle, &pstChnRes->stNextFreeSpace, FALSE);
                        if (s32Ret != MI_SUCCESS)
                        {
                            pstChnRes->eBufState = E_MI_VENC_BUFSTATE_DROP;
                            MI_COMMON_Print("eDevType[%u] chn[%u] drop frame due to output buffer full\n", eDevType, u32FoundChnId);
                        }
                    }

                    memset(&addOutBuf, 0, sizeof(addOutBuf));
                    addOutBuf.u32OutBuffSize = pstChnRes->stNextFreeSpace.u32Length;
                    addOutBuf.phyOutBuff = pstChnRes->stNextFreeSpace.PA;
                    MHAL_VENC_EncodeAddOutBuff(pstDevRes, eDevType, &addOutBuf);
                }
                else
                {
                    DBG_ERR(3239, "slice done in jpeg mode, chn:%d", pstChnRes->u32ChnId);
                    MI_VENC_BUG(3240);
                }
                break;
            }
            case E_MHAL_VENC_RING_FULL:
                pstDevRes->u32RingFullIsrCnt++;
                if (eDevType == E_MI_VENC_DEV_JPEG)
                {
                    MI_VENC_BUG_ON(3248, !_IS_VALID_VENC_CHANNEL(pstDevRes->u32ChnIdInJpegImi));
                    pstChnRes = _MI_VENC_GetChnResHandle(pstDevRes->u32ChnIdInJpegImi);
                    MHAL_VENC_EncodeCancel(pstChnRes);
                    pstChnRes->eBufState = E_MI_VENC_BUFSTATE_DROP_FORCE;
                    DBG_KMSG(3252, "eDevType[%u] chn[%u] drop frame due to jpeg imi overflow\n", eDevType, pstChnRes->u32ChnId);
                }
                break;
            case E_MHAL_VENC_RE_ENCODE:
            {
                MI_U32 u32FoundChnId = _MI_VENC_FindChnIdByInputYuvAddr(eDevType, pstDevRes, engStatus.phyCurrInBuf);

                if (u32FoundChnId == -1)
                {
                    DBG_ERR(3048, "eDevType[%u] no channel encodes 0x%llx\n", eDevType, engStatus.phyCurrInBuf);
                    break;
                }
                pstChnRes = _MI_VENC_GetChnResHandle(u32FoundChnId);
                if (eDevType != E_MI_VENC_DEV_JPEG)
                {
                    if (pstChnRes->eBufState == E_MI_VENC_BUFSTATE_BUF_FULL || pstChnRes->eBufState == E_MI_VENC_BUFSTATE_DROP)
                    {
                        s32Ret = mi_sys_RingPool_CancelUnFinishedTailRecord(pstChnRes->hRingPoolHandle, TRUE);
                        if (s32Ret != MI_SUCCESS)
                        {
                            DBG_ERR(3270, "chn[%u] mi_sys_RingPool_CannelUnFinishedTailRecord ret=%d\n", pstChnRes->u32ChnId, s32Ret);
                            MI_VENC_BUG(3271);
                        }
                    }
                    pstChnRes->eBufState = E_MI_VENC_BUFSTATE_ENCODE;
                    pstChnRes->u32HasEncodeSize = 0;
                }
                else
                {
                    DBG_ERR(3280, "reencode in jpeg mode, chn:%d", pstChnRes->u32ChnId);
                    MI_VENC_BUG(3281);
                }
                break;
            }
            default:
                DBG_KMSG(3287, "eDevType[%u] status[%u]!\n", eDevType, engStatus.eEncSts);
                pstDevRes->u32OtherIsrCnt++;
                break;
        }
    }
    else
    {
        MHAL_VENC_IsrProc(pstDevRes, eDevType);
    }

    CamOsTimerModify(&pstDevRes->monitor_timer, -1);
    mi_sys_NotifyWakeupISREvent(pstDevRes->hMiDev, 0);
    pstDevRes->last_wakeup_event_NS = mi_sys_get_boot_time_in_ns();

    return IRQ_HANDLED;
}

static mi_sys_TaskPrepareRes_e _MI_VENC_OnPreProcessInputTask(MHAL_CMDQ_CmdqInterface_t *pstMHALCMDQ, mi_sys_ChnInputTaskInfo_t *pstInputTask, mi_sys_ChnTaskOutBufConfig_t *pstBufConfig, void *pUsrData)
{
    MI_U32 u32ChnId;
    MI_VENC_DevRes_t *pstDevRes;
    MI_VENC_ChnRes_t *pstChnRes;
    MI_SYS_BufInfo_t *pstInputPortBufInfo;
    MI_U32 u32PicWidth;
    MI_U32 u32PicHeight;
    MI_U32 u32OriWidth = 0;
    MI_U32 u32OriHeight = 0;
    MI_S32 s32TaskCnt;
    MI_S32 s32Ret;

    DBG_ENTER(3319, "");
    MI_VENC_BUG_ON(3320, !pstBufConfig);
    MI_VENC_BUG_ON(3321, !pstInputTask);

    u32ChnId = pstInputTask->u32ChnId;
    if (u32ChnId >= VENC_MAX_CHN_NUM)
    {
        MI_VENC_BUG(3326);
    }

    pstChnRes = _MI_VENC_GetChnResHandle(u32ChnId);
    CamOsTsemDown(&pstChnRes->semLock);

    if (TRUE != pstChnRes->bStart)
    {
        DBG_WRN(3334, "chn[%u] Stopped\n", u32ChnId);
        goto drop;
    }

    pstDevRes = pstChnRes->pstDevRes;
    MI_VENC_BUG_ON(3339, !((FALSE==pstDevRes->stDevPassRes.stDevPassOpsInfo.reject_cmdq) ^ (NULL==pstMHALCMDQ)));

    pstInputPortBufInfo = pstInputTask->pastInputPortBufInfo[0];
    MI_VENC_BUG_ON(3342, !pstInputPortBufInfo);

    if (TRUE == pstChnRes->stDbgFsChnInfo.bDropInputTask)
        goto drop;

    s32TaskCnt = CamOsAtomicRead(&pstDevRes->stAtomTaskCnt);
    MI_VENC_BUG_ON(3348, s32TaskCnt < 0 || (s32TaskCnt > pstDevRes->u8MaxTaskCnt));
    if (pstDevRes->u8MaxTaskCnt == s32TaskCnt || pstChnRes->u32StateMachineMask)
    {
        DBG_INFO(3352, "chn[%u] u32StateMachineMask[%u]\n", u32ChnId, pstChnRes->u32StateMachineMask);
        if (REALTIME_FRAME_DATA == pstInputPortBufInfo->stFrameData.ePhylayoutType)
            goto drop;
        goto busy;
    }

    if (E_MI_SYS_BUFDATA_FRAME != pstInputPortBufInfo->eBufType
        || (E_MI_SYS_PIXEL_FRAME_YUV_SEMIPLANAR_420 != pstInputPortBufInfo->stFrameData.ePixelFormat
            && E_MI_SYS_PIXEL_FRAME_YUV422_YUYV != pstInputPortBufInfo->stFrameData.ePixelFormat))
    {
        DBG_KMSG(3364, "chn[%u] Unsupported in Buf Type %d or Pix Type %d, please check!!!\n", u32ChnId,
                 pstInputPortBufInfo->eBufType, pstInputPortBufInfo->stFrameData.ePixelFormat);
        goto drop;
    }

    if (pstInputPortBufInfo->stFrameData.stContentCropWindow.u16Width
        && pstInputPortBufInfo->stFrameData.stContentCropWindow.u16Height)
    {
        u32PicWidth = pstInputPortBufInfo->stFrameData.stContentCropWindow.u16Width;
        u32PicHeight = pstInputPortBufInfo->stFrameData.stContentCropWindow.u16Height;
    }
    else
    {
        u32PicWidth = pstInputPortBufInfo->stFrameData.u16Width;
        u32PicHeight = pstInputPortBufInfo->stFrameData.u16Height;
    }

    s32Ret = _MI_VENC_GetResolution(&pstChnRes->stChnAttr, &u32OriWidth, &u32OriHeight);
    if (MI_SUCCESS != s32Ret)
    {
        DBG_ERR(3382, "Unable to get resolution\n");
        goto drop;
    }

    if (u32OriWidth != u32PicWidth || u32OriHeight != u32PicHeight)
    {
        if (MI_SUCCESS != _MI_VENC_UpdateResolution(pstChnRes, u32PicWidth, u32PicHeight))
        {
            goto drop;
        }
    }

    pstInputTask->u32MaxValidInputPortNum = 1;
    pstBufConfig->bNeedAllocOutputBuf[0] = FALSE;
    CamOsTsemUp(&pstChnRes->semLock);
    DBG_EXIT(3410, "");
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

static mi_sys_TaskStatus_e _MI_VENC_EnqueueInputTask(MHAL_CMDQ_CmdqInterface_t *pstMHALCMDQ, mi_sys_ChnInputTaskInfo_t *pstInputTask, mi_sys_ChnOutputTaskInfo_t *pstOutputTask, void *pUsrData)
{
    MI_S32 s32Ret;
    MI_U32 u32ChnId;
    MI_VENC_ChnRes_t *pstChnRes;
    MI_VENC_DevRes_t *pstDevRes;
    MI_SYS_BufInfo_t *pstInBuf;
    MHAL_VENC_InOutBuf_t stEncBufs;
    MI_U16 u16FrmIdx;

    DBG_ENTER(3434, "");
    MI_VENC_BUG_ON(3435, !pstInputTask);

    u32ChnId = pstInputTask->u32ChnId;
    if (u32ChnId >= VENC_MAX_CHN_NUM)
    {
        MI_VENC_BUG(3441);
    }

    pstChnRes = _MI_VENC_GetChnResHandle(u32ChnId);
    CamOsTsemDown(&pstChnRes->semLock);

    if (TRUE != pstChnRes->bStart || TRUE != pstChnRes->bBind)
    {
        DBG_KMSG(3449, "Chn[%u] bStart[%u] bBind[%u]\n", u32ChnId, pstChnRes->bStart, pstChnRes->bBind);
        goto drop;
    }

    pstDevRes = pstChnRes->pstDevRes;
    MI_VENC_BUG_ON(3455, !((FALSE==pstDevRes->stDevPassRes.stDevPassOpsInfo.reject_cmdq) ^ (NULL==pstMHALCMDQ)));

    pstInBuf = pstInputTask->pastInputPortBufInfo[0];
    if (!pstInBuf)
    {
        DBG_ERR(3460, "Chn[%u] Invalid Input buffer, skip input frame\n", u32ChnId);
        goto drop;
    }

    MI_VENC_BUG_ON(3464, pstInBuf->eBufType != E_MI_SYS_BUFDATA_FRAME);

    if (pstInBuf->bEndOfStream) DBG_INFO(3466, "EOS\n");

    if (pstChnRes->u32StateMachineMask)
    {
        DBG_INFO(3470, "chn[%u] u32StateMachineMask[%u]\n", u32ChnId, pstChnRes->u32StateMachineMask);
        if (REALTIME_FRAME_DATA == pstInBuf->stFrameData.ePhylayoutType)
            goto drop;
        goto busy;
    }

    if (_eCurrChipIdx < E_MI_SYS_CHIP_IDX_I6E)
        u16FrmIdx = (pstInBuf->u32SequenceNumber & 0x3) + 1;
    else
        u16FrmIdx = 1 << (pstInBuf->u32SequenceNumber % 3);

    mi_sys_Ringpool_GetRecordUnreadNum(pstChnRes->hRingPoolHandle, FALSE, &pstChnRes->u32RingBufUnreadCount);
    if (pstChnRes->u32RingBufUnreadCount) _MI_VENC_IMPL_SetPollState(pstChnRes);
    mi_sys_Ringpool_GetRecordTotalNum(pstChnRes->hRingPoolHandle, FALSE, &pstChnRes->u32RingBufTotalCount);
    if (pstChnRes->u32RingBufTotalCount >= pstChnRes->u32MaxStrmCnt)
    {
        DBG_KMSG(3490, "chn[%u] ring buffer frame count[%u] has exceed %d\n", u32ChnId,
                 pstChnRes->u32RingBufTotalCount, pstChnRes->u32MaxStrmCnt);

        if (RINGBUF_FRAME_DATA == pstInBuf->stFrameData.ePhylayoutType
            && pstMHALCMDQ && _eCurrChipIdx == E_MI_SYS_CHIP_IDX_I6)
        {
            pstMHALCMDQ->MHAL_CMDQ_CmdqPollRegBits(pstMHALCMDQ, 0x132bfc, u16FrmIdx, 0xf, TRUE);
            pstMHALCMDQ->MHAL_CMDQ_KickOffCmdq(pstMHALCMDQ);
        }
        goto drop;
    }

    memset(&pstChnRes->stNextFreeSpace, 0, sizeof(pstChnRes->stNextFreeSpace));
    s32Ret = mi_sys_RingPool_EnsureTailSpaceTimeout(pstChnRes->hRingPoolHandle, 0, &pstChnRes->stNextFreeSpace,
                                                    E_MI_SYS_BIND_TYPE_REALTIME == pstChnRes->eBindType);
    if (MI_SUCCESS != s32Ret)
    {
        DBG_KMSG(3515, "chn[%u] mi_sys_RingPool_EnsureTailSpaceTimeout ret=%d\n", u32ChnId, s32Ret);
        if (MI_ERR_SYS_NOMEM == s32Ret)
        {
            if (RINGBUF_FRAME_DATA == pstInBuf->stFrameData.ePhylayoutType
                && pstMHALCMDQ && _eCurrChipIdx == E_MI_SYS_CHIP_IDX_I6)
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
    stEncBufs.u32InputYUVBuf2Size = 0;
    stEncBufs.u32InputYUVBuf3Size = 0;
    stEncBufs.u32InputYUVBuf1Stride = pstInBuf->stFrameData.u32Stride[0];
    stEncBufs.u32InputYUVBuf2Stride = pstInBuf->stFrameData.u32Stride[1];
    stEncBufs.u32InputYUVBuf3Stride = pstInBuf->stFrameData.u32Stride[2];
    stEncBufs.phyOutputBuf = pstChnRes->stNextFreeSpace.PA;
    stEncBufs.virtOutputBuf = (MS_U64)(MI_U32)pstChnRes->stNextFreeSpace.VA_In_Kernel;
    stEncBufs.pFlushCacheCb = mi_sys_VFlushInvCache;
    stEncBufs.u16FrameIdx = u16FrmIdx;
    stEncBufs.u16InputSource = pstChnRes->u16InputSource;
    stEncBufs.u32Gardient =
        (E_MI_SYS_FRAME_ISP_INFO_TYPE_GLOBAL_GRADIENT == pstInBuf->stFrameData.stFrameIspInfo.eType)
            ? pstInBuf->stFrameData.stFrameIspInfo.uIspInfo.u32GlobalGradient : 0;

    if (RINGBUF_FRAME_DATA == pstInBuf->stFrameData.ePhylayoutType)
    {
        stEncBufs.eInputMode = E_MHAL_VENC_INPUT_RING;
        stEncBufs.u16RingBufStartline = pstInBuf->stFrameData.u16RingBufStartLine;
        stEncBufs.u16RingBufHeight = pstInBuf->stFrameData.u16Height;
        stEncBufs.u64phyInputYUVBuf1End =
            stEncBufs.phyInputYUVBuf1 + stEncBufs.u16RingBufHeight * pstInBuf->stFrameData.u32Stride[0] - 1;
        stEncBufs.u64phyInputYUVBuf2End =
            stEncBufs.phyInputYUVBuf2 + stEncBufs.u16RingBufHeight * pstInBuf->stFrameData.u32Stride[0] / 2 - 1;
    }
    else if (REALTIME_FRAME_DATA == pstInBuf->stFrameData.ePhylayoutType)
    {
        if (E_MI_SYS_PIXEL_FRAME_YUV_SEMIPLANAR_420 == pstInBuf->stFrameData.ePixelFormat
            && pstInBuf->stFrameData.u16Width > 1856)
        {
            const MI_SYSCFG_MmapInfo_t *pstMmapInfo = NULL;

            MI_SYSCFG_GetMmapInfo("E_MMAP_ID_EMI", &pstMmapInfo);
            if (pstMmapInfo)
            {
                DBG_INFO(3576, "chn[%u] MmapInfo:addr[0x%x] u32Size[0x%x]\n", u32ChnId, pstMmapInfo->u32Addr,
                         pstMmapInfo->u32Size);
            }
            else
            {
                DBG_ERR(3580, "chn[%u] get emi mem from mmap.ini error\n", u32ChnId);
                MI_VENC_BUG(3581);
            }

            stEncBufs.eInputMode = E_MHAL_VENC_INPUT_EMI;
            stEncBufs.phyInputYUVBuf1 = pstMmapInfo->u32Addr;
            stEncBufs.u32InputYUVBuf1Size = pstInBuf->stFrameData.u16Width * 32;
            stEncBufs.u32InputYUVBuf1Size = ALIGN(stEncBufs.u32InputYUVBuf1Size, 256);
            stEncBufs.phyInputYUVBuf2 = stEncBufs.phyInputYUVBuf1 + stEncBufs.u32InputYUVBuf1Size;
            stEncBufs.u32InputYUVBuf2Size = stEncBufs.u32InputYUVBuf1Size / 2;
            stEncBufs.u32InputYUVBuf2Size = ALIGN(stEncBufs.u32InputYUVBuf2Size, 256);
            MI_VENC_BUG_ON(3595, stEncBufs.u32InputYUVBuf1Size+stEncBufs.u32InputYUVBuf2Size > pstMmapInfo->u32Size);
        }
        else
        {
            stEncBufs.eInputMode = E_MHAL_VENC_INPUT_IMI;
            stEncBufs.phyInputYUVBuf1 = 0;
            stEncBufs.phyInputYUVBuf2 = 0;
            stEncBufs.u32InputYUVBuf1Size = 0;
            stEncBufs.u32InputYUVBuf2Stride = 0;
            stEncBufs.u32InputYUVBuf3Stride = 0;
        }

        stEncBufs.u32InputYUVBuf1Stride = pstInBuf->stFrameData.u16Width;
        if (E_MI_SYS_PIXEL_FRAME_YUV422_YUYV == pstInBuf->stFrameData.ePixelFormat)
            stEncBufs.u32InputYUVBuf1Stride = stEncBufs.u32InputYUVBuf1Stride * 2;
    }

    stEncBufs.u32OutputBufSize = pstChnRes->stNextFreeSpace.u32Length;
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
            DBG_WRN(3633, "Dev:%d, yuv format(%d) not support\n", pstDevRes->u32DevId, pstInBuf->stFrameData.ePixelFormat);
        }
    }

    _MI_VENC_DumpInputBuf(pstChnRes, pstInBuf);

    s32Ret = _MI_VENC_InsertUserData(pstChnRes);
    if (MI_SUCCESS != s32Ret)
    {
        DBG_ERR(3648, "chn[%u] _MI_VENC_InsertUserData err\n", u32ChnId);
        goto drop;
    }

    s32Ret = _MI_VENC_InsertAntiTamperData(pstChnRes);
    if (MI_SUCCESS != s32Ret)
    {
        DBG_ERR(3654, "chn[%u] _MI_VENC_InsertAntiTamperData err\n", u32ChnId);
        goto drop;
    }

    if (pstChnRes->bSetVui)
    {
        s32Ret = _MI_VENC_SetVui(pstChnRes);
        if (MI_SUCCESS != s32Ret)
        {
            DBG_ERR(3662, "chn[%u] _MI_VENC_SetVui err\n", u32ChnId);
            goto drop;
        }
        pstChnRes->bSetVui = FALSE;
    }

    if (pstChnRes->bSetConfig)
    {
        s32Ret = _MI_VENC_SetChnConfig(pstChnRes, u32ChnId);
        if (MI_SUCCESS != s32Ret)
        {
            DBG_ERR(3672, "chn[%u] _MI_VENC_SetChnConfig err\n", u32ChnId);
            goto drop;
        }
        pstChnRes->bSetConfig = FALSE;
    }

    if (pstChnRes->bRequestEnableIdr)
    {
        s32Ret = _MI_VENC_EnableIdr(pstChnRes);
        if (MI_SUCCESS != s32Ret)
        {
            DBG_ERR(3682, "CH%2d Failed to Set EnableIdr, err 0x%X.\n", u32ChnId, s32Ret);
            goto drop;
        }
        pstChnRes->bRequestEnableIdr = FALSE;
    }

    if (pstChnRes->bSetRcAttr)
    {
        s32Ret = _MI_VENC_ConfigRcAttr(pstChnRes, &pstChnRes->stChnAttr);
        if (MI_SUCCESS != s32Ret)
        {
            DBG_ERR(3692, "CH%2d Failed to config RcAttr\n", u32ChnId);
            goto drop;
        }
        pstChnRes->bSetRcAttr = FALSE;
    }

    if (pstChnRes->bSetRcParam)
    {
        s32Ret = _MI_VENC_SetRcParam(pstChnRes, &pstChnRes->stRcParam);
        if (MI_SUCCESS != s32Ret)
        {
            DBG_ERR(3702, "chn[%u] _MI_VENC_SetRcParam err\n", u32ChnId);
            goto drop;
        }
        pstChnRes->bSetRcParam = FALSE;
    }

    mi_venc_RecSwStart(&pstChnRes->pstDevRes->stFps, 0);
    mi_venc_RecSwEnd(&pstChnRes->pstDevRes->stFps, 0, 0);

    if (RINGBUF_FRAME_DATA == pstInBuf->stFrameData.ePhylayoutType && 0 == pstChnRes->u64SeqNum)
    {
        if (pstMHALCMDQ && _eCurrChipIdx == E_MI_SYS_CHIP_IDX_I6)
        {
            pstMHALCMDQ->MHAL_CMDQ_CmdqPollRegBits(pstMHALCMDQ, 0x132bfc, u16FrmIdx, 0xf, FALSE);
            pstMHALCMDQ->MHAL_CMDQ_KickOffCmdq(pstMHALCMDQ);
        }
    }

    if (TRUE == pstChnRes->stCustMap[0].bAvailable)
    {
        pstInputTask->pInputTaskDrvPrivData = &pstChnRes->stCustMap[0].u32RefCnt;
        pstChnRes->stCustMap[0].u32RefCnt++;
    }
    else if (TRUE == pstChnRes->stCustMap[1].bAvailable)
    {
        pstInputTask->pInputTaskDrvPrivData = &pstChnRes->stCustMap[1].u32RefCnt;
        pstChnRes->stCustMap[1].u32RefCnt++;
    }
    pstChnRes->u32CustMapEnCnt++;

    pstChnRes->u32HasEncodeSize = 0;
    pstChnRes->stNextFreeSpace.u64Pts = pstInBuf->u64Pts;
    pstChnRes->stNextFreeSpace.u64SeqNum = pstChnRes->u64SeqNum;
    pstChnRes->stNextFreeSpace.u64ExtFlags = 0;
    pstChnRes->stNextFreeSpace.bEndOfStream = pstInBuf->bEndOfStream;
    pstChnRes->u16FrameIdx = stEncBufs.u16FrameIdx;
    pstChnRes->u16RingBufStartline = stEncBufs.u16RingBufStartline;
    pstChnRes->u16RingBufHeight = stEncBufs.u16RingBufHeight;
    pstChnRes->phyInputYUVBuf1 = stEncBufs.phyInputYUVBuf1;
    pstChnRes->u32InputYUVSize = pstInBuf->stFrameData.u32BufSize;
    pstChnRes->u32Gardient = stEncBufs.u32Gardient;
    pstChnRes->eBufState = E_MI_VENC_BUFSTATE_ENCODE;

    DBG_INFO(3761, "chn[%u] frmIdx:sys(%u)->mhal(%u) ringBuf:startLine%u height%u source%u mode%u YBuf(0x%llx 0x%llx %u) UVBuf(0x%llx 0x%llx %u) pCmdQ:0x%p Output:p0x%llx v0x%llx s0x%x\n",
             u32ChnId, pstInBuf->u32SequenceNumber, stEncBufs.u16FrameIdx, stEncBufs.u16RingBufStartline,
             stEncBufs.u16RingBufHeight, stEncBufs.u16InputSource, stEncBufs.eInputMode, stEncBufs.phyInputYUVBuf1,
             stEncBufs.u64phyInputYUVBuf1End, stEncBufs.u32InputYUVBuf1Stride, stEncBufs.phyInputYUVBuf2,
             stEncBufs.u64phyInputYUVBuf2End, stEncBufs.u32InputYUVBuf2Stride, stEncBufs.pCmdQ, stEncBufs.phyOutputBuf,
             stEncBufs.virtOutputBuf, stEncBufs.u32OutputBufSize);

    WRITE_ONCE(pstDevRes->abRunning[pstChnRes->eDevType], TRUE);
    s32Ret = MHAL_VENC_EncodeOneFrame(pstChnRes, &stEncBufs);
    if (MI_SUCCESS != s32Ret)
    {
        WRITE_ONCE(pstDevRes->abRunning[pstChnRes->eDevType], FALSE);
        DBG_ERR(3766, "chn[%u] MHAL_VENC_EncodeOneFrame err\n", u32ChnId);
        goto drop;
    }

    pstChnRes->u32InFrameCnt++;
    CamOsTimerModify(&pstDevRes->monitor_timer, 60);
    pstChnRes->u32StateMachineMask |= 1;
    CamOsAtomicIncReturn(&pstDevRes->stAtomTaskCnt);
    CamOsTsemUp(&pstChnRes->semLock);
    DBG_EXIT(3779, "");
    return E_MI_SYS_TASK_RUNING;

drop:
    if (TRUE == pstChnRes->stDbgFsChnInfo.bDropOutputTask)
    {
        MI_SYS_RingPool_Record_t stRingPoolRecord;

        while (MI_SUCCESS == mi_sys_RingPool_GetHeadRecordTimeout(pstChnRes->hRingPoolHandle, &stRingPoolRecord, TRUE, 0))
        {
            mi_sys_RingPool_ReleaseHeadRecord(pstChnRes->hRingPoolHandle, FALSE);
        }
    }
    pstChnRes->u32InDropCnt++;
    CamOsTsemUp(&pstChnRes->semLock);
    return E_MI_SYS_TASK_DROP;

busy:
    pstChnRes->u32InBlockCnt++;
    CamOsTsemUp(&pstChnRes->semLock);
    return E_MI_SYS_TASK_RETRY_LATER;
}

static MI_S32 _MI_VENC_BarrierInputTask(MHAL_CMDQ_CmdqInterface_t *pstMHALCMDQ, MI_U32 u32ChnId, void *pUsrData)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_VENC_ChnRes_t *pstChnRes;
    MI_VENC_DevRes_t *pstDevRes;

    DBG_ENTER(3810, "");
    if (u32ChnId >= VENC_MAX_CHN_NUM)
    {
        return MI_ERR_VENC_INVALID_CHNID;
    }

    pstChnRes = _MI_VENC_GetChnResHandle(u32ChnId);
    CamOsTsemDown(&pstChnRes->semLock);

    if (TRUE != pstChnRes->bStart)
    {
        CamOsTsemUp(&pstChnRes->semLock);
        return E_MI_ERR_CHN_NOT_STARTED;
    }

    pstDevRes = pstChnRes->pstDevRes;
    MI_VENC_BUG_ON(3826, !((FALSE==pstDevRes->stDevPassRes.stDevPassOpsInfo.reject_cmdq) ^ (NULL==pstMHALCMDQ)));

    if (pstChnRes->u32StateMachineMask != 1)
    {
        DBG_ERR(3831, "chn[%u] venc state[%u] is wrong, please check\n", u32ChnId, pstChnRes->u32StateMachineMask);
        CamOsTsemUp(&pstChnRes->semLock);
        return E_MI_ERR_FAILED;
    }

    pstChnRes->eBufState = E_MI_VENC_BUFSTATE_WAIT_CMDQ;
    pstChnRes->u32StateMachineMask &= ~1;
    pstChnRes->u32StateMachineMask |= 2;
    CamOsTsemUp(&pstChnRes->semLock);
    DBG_EXIT(3846, "");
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
    MI_U32 u32InputTaskTimeOutMS;

    DBG_ENTER(3860, "");

    u32ChnId = pstInputTask->u32ChnId;
    if (u32ChnId >= VENC_MAX_CHN_NUM)
    {
        MI_VENC_BUG(3865);
    }

    pstChnRes = _MI_VENC_GetChnResHandle(u32ChnId);
    CamOsTsemDown(&pstChnRes->semLock);

    if (TRUE != pstChnRes->bStart)
        goto drop;

    pstDevRes = pstChnRes->pstDevRes;
    MI_VENC_BUG_ON(3878, !((FALSE==pstDevRes->stDevPassRes.stDevPassOpsInfo.reject_cmdq) ^ (NULL==pstMHALCMDQ)));

    if (E_MI_VENC_BUFSTATE_DROP_FORCE == pstChnRes->eBufState)
    {
        DBG_WRN(3882, "chn[%u] drop frame\n", u32ChnId);
        goto drop;
    }

    pstInBuf = pstInputTask->pastInputPortBufInfo[0];
    u32InputTaskTimeOutMS = (E_MI_VENC_DEV_ID_JPEG == pstDevRes->u32DevId) ? 2000 : 120;

    s32Ret = MHAL_VENC_CheckInstanceStatus(pstChnRes, &eInstanceStatus);
    if (MI_SUCCESS == s32Ret)
    {
        switch (eInstanceStatus)
        {
            case E_MHAL_VENC_TASK_DONE:
                if (E_MI_VENC_BUFSTATE_DROP == pstChnRes->eBufState)
                {
                    goto cancel;
                }
                goto done;

            case E_MHAL_VENC_TASK_BUSY:
                if (_eCurrChipIdx > E_MI_SYS_CHIP_IDX_I2M && E_MI_VENC_DEV_ID_H26x == pstDevRes->u32DevId)
                {
                    goto running;
                }

                if (u32MillsecAfterTaskEnqueued >= u32InputTaskTimeOutMS
                    && NORMAL_FRAME_DATA == pstInBuf->stFrameData.ePhylayoutType)
                {
                    DBG_WRN(3917, "chn[%u] process frame data exceed timeout MillsecAfterTaskEnqueued[%u]\n", u32ChnId,
                            u32MillsecAfterTaskEnqueued);
                    goto recover;
                }
                else if (u32MillsecAfterTaskEnqueued >= max(u32InputTaskTimeOutMS,
                                                            pstChnRes->stCtx.u32SrcFrmRateDen * 4000 / pstChnRes->stCtx.u32SrcFrmRateNum))
                {
                    DBG_WRN(3922, "chn[%u] process ring data exceed timeout MillsecAfterTaskEnqueued[%u]\n", u32ChnId,
                            u32MillsecAfterTaskEnqueued);
                    goto recover;
                }
                else
                {
                    DBG_KMSG(3933, "chn[%u] wait process done MillsecAfterTaskEnqueued[%u]\n", u32ChnId,
                             u32MillsecAfterTaskEnqueued);
                    goto running;
                }

            case E_MHAL_VENC_TASK_HW_TIMEOUT:
                DBG_WRN(3940, "chn[%u] process exceed timeout MillsecAfterTaskEnqueued[%u]\n", u32ChnId,
                        u32MillsecAfterTaskEnqueued);
                goto recover;

            case E_MHAL_VENC_TASK_IDLE:
                goto running;

            default:
                DBG_ERR(3952, "chn[%u] MHAL_VENC_CheckInstanceStatus eInstanceStatus[%u] err\n", u32ChnId, eInstanceStatus);
                break;
        }
    }
    else
    {
        DBG_ERR(3961, "chn[%u] MHAL_VENC_CheckInstanceStatus s32Ret[%d] err\n", u32ChnId, s32Ret);
    }

drop:
    pstChnRes->eBufState = E_MI_VENC_BUFSTATE_DROP;
    goto cancel;

recover:
    if (!_stDbgFsInfo[pstDevRes->u32DevId].s32EnableRecover)
    {
        DBG_WRN(3969, "chn[%u] wait process done MillsecAfterTaskEnqueued[%u]\n", u32ChnId, u32MillsecAfterTaskEnqueued);
        goto running;
    }

    pstChnRes->eBufState = E_MI_VENC_BUFSTATE_RECOVER;
    if (_stDbgFsInfo[pstDevRes->u32DevId].s32EnableRunShellScriptWhenHang)
    {
        char szShellScriptAbsolutePath[128] = {0};
        char *argv[] = {"/bin/sh", "-c", szShellScriptAbsolutePath, NULL};
        char *envp[] = {"HOME=/", "PATH=/sbin:/usr/sbin:/bin:/usr/bin", "LD_LIBRARY_PATH=/lib", NULL};

        memcpy(szShellScriptAbsolutePath, _stDbgFsInfo[pstDevRes->u32DevId].szShellScriptAbsolutePath,
               strlen(_stDbgFsInfo[pstDevRes->u32DevId].szShellScriptAbsolutePath) + 1);
        s32Ret = call_usermodehelper(argv[0], argv, envp, UMH_WAIT_PROC);
        printk(KERN_DEBUG "[%s][%d] chn[%u] dump mhal venc status s32Ret[%d]\n", __FUNCTION__, 3989, u32ChnId, s32Ret);
    }

cancel:
    s32Ret = mi_sys_RingPool_CancelUnFinishedTailRecord(pstChnRes->hRingPoolHandle, FALSE);
    if (MI_SUCCESS != s32Ret)
    {
        DBG_ERR(3998, "chn[%u] mi_sys_RingPool_CannelUnFinishedTailRecord ret=%d\n", u32ChnId, s32Ret);
        MI_VENC_BUG(3999);
    }

    if (pstChnRes->stDbgFsChnInfo.s32DumpOut > 0)
    {
        MI_VENC_BufFullRecord_t *pstRecord;
        MI_VENC_BufFullRecord_t *pstTmpRecord;

        CAM_OS_LIST_FOR_EACH_ENTRY_SAFE(pstRecord, pstTmpRecord, &pstChnRes->list_head_record_buf_full, list_entry_record_buf_full)
        {
            CAM_OS_LIST_DEL_INIT(&pstRecord->list_entry_record_buf_full);
            CamOsMemRelease(pstRecord);
        }
    }

    CamOsTsemUp(&pstChnRes->semLock);
    return E_MI_SYS_TASK_DROP;

running:
    CamOsTimerModify(&pstDevRes->monitor_timer, 10);
    CamOsTsemUp(&pstChnRes->semLock);
    return E_MI_SYS_TASK_RUNING;

done:
    pstChnRes->eBufState = E_MI_VENC_BUFSTATE_CHECK;
    CamOsTsemUp(&pstChnRes->semLock);
    return E_MI_SYS_TASK_DONE;
}

static mi_sys_TaskStatus_e _MI_VENC_DequeueInputTask(MHAL_CMDQ_CmdqInterface_t *pstMHALCMDQ, mi_sys_ChnInputTaskInfo_t *pstInputTask, void *pUsrData)
{
    MI_S32 s32Ret;
    mi_sys_TaskStatus_e eTaskStatus = E_MI_SYS_TASK_DONE;
    MI_U32 u32ChnId;
    MI_VENC_ChnRes_t *pstChnRes;
    MI_VENC_DevRes_t *pstDevRes;
    MHAL_VENC_EncResult_t stEncResult;
    MI_SYS_BufInfo_t *pstInBuf;

    DBG_ENTER(4037, "");
    MI_VENC_BUG_ON(4038, !pstInputTask);

    u32ChnId = pstInputTask->u32ChnId;
    if (u32ChnId >= VENC_MAX_CHN_NUM)
    {
        MI_VENC_BUG(4043);
    }

    pstChnRes = _MI_VENC_GetChnResHandle(u32ChnId);
    pstDevRes = pstChnRes->pstDevRes;
    CamOsTsemDown(&pstChnRes->semLock);
    if (TRUE != pstChnRes->bStart)
    {
        DBG_KMSG(4051, "chn[%u] Stopped\n", u32ChnId);
        goto drop;
    }

    MI_VENC_BUG_ON(4055, !((FALSE==pstDevRes->stDevPassRes.stDevPassOpsInfo.reject_cmdq) ^ (NULL==pstMHALCMDQ)));
    if (!(pstChnRes->u32StateMachineMask & 2))
    {
        DBG_ERR(4059, "chn[%u] venc state[%u]\n", u32ChnId, pstChnRes->u32StateMachineMask);
        goto drop;
    }

    if (E_MI_VENC_BUFSTATE_RECOVER == pstChnRes->eBufState)
    {
        DBG_WRN(4066, "chn[%u] InFrameCnt:%u DoneCnt:%u IsrCnt:[frmDone%u bufFull(%u %u) ringFull%u other%u total%u]\n",
                u32ChnId, pstChnRes->u32InFrameCnt, pstChnRes->u32DoneCnt, pstDevRes->u32FrmDoneIsrCnt,
                pstDevRes->u32BufFullIsrCnt, pstDevRes->u32FakeBufFullIsrCnt, pstDevRes->u32RingFullIsrCnt,
                pstDevRes->u32OtherIsrCnt, pstDevRes->u32IsrCnt);
        MHAL_VENC_EncodeCancel(pstChnRes);
        if (E_MI_VENC_DEV_ID_JPEG == pstDevRes->u32DevId)
        {
            goto drop;
        }

        if (pstMHALCMDQ) pstMHALCMDQ->MHAL_CMDQ_CmdqResetEngine(pstMHALCMDQ);
    }

    memset(&stEncResult, 0, sizeof(stEncResult));
    s32Ret = MHAL_VENC_EncDone(pstChnRes, &stEncResult);
    WRITE_ONCE(pstDevRes->abRunning[pstChnRes->eDevType], FALSE);
    pstChnRes->u32DoneCnt++;
    pstChnRes->u32PicNumIntra = stEncResult.stFrameInfo.u32IntraCount;
    pstChnRes->u32PicNumMerge = stEncResult.stFrameInfo.u32MergeCount;
    pstChnRes->u32PicNumSkip = stEncResult.stFrameInfo.u32SkipCount;
    if (MI_SUCCESS != s32Ret
        || E_MI_VENC_BUFSTATE_DROP == pstChnRes->eBufState
        || E_MI_VENC_BUFSTATE_RECOVER == pstChnRes->eBufState
        || E_MHAL_VENC_Result_INPUT_RING_OVERFLOW == stEncResult.eStatus)
    {
        MI_COMMON_Print("[%s][%d] chn[%u] eBufState[%u] eStatus[%d] s32Ret[%d], drop frame here\n", __FUNCTION__, 4097,
                        u32ChnId, pstChnRes->eBufState, stEncResult.eStatus, s32Ret);
        if (E_MI_VENC_DEV_ID_JPEG != pstDevRes->u32DevId)
        {
            pstChnRes->bRequestIdr = TRUE;
        }
        goto drop;
    }
    else if (TRUE == pstChnRes->bRequestIdrInstant)
    {
        pstChnRes->bRequestIdrInstant = FALSE;
        goto drop;
    }
    else
    {
        MI_BOOL bNeedDrop;
        MI_BOOL bReencode = (E_MI_VENC_SUPERFRM_REENCODE == pstChnRes->stSuperFrame.eSuperFrmMode);

        bNeedDrop = _MI_VENC_IsSuperFrame(pstChnRes, &stEncResult);
        if (!bNeedDrop)
        {
            bNeedDrop = _MI_VENC_IsFrameLost(pstChnRes, &stEncResult);
        }

        if (bNeedDrop)
        {
            if (use_ring_ref)
            {
                MHAL_VENC_FrameCfg_t stFrame;

                MHAL_VENC_INIT_PARAM(MHAL_VENC_FrameCfg_t, stFrame, 1);
                if (pstChnRes->stFLCtx.u8AbortCnt < discard_max_cnt)
                {
                    pstChnRes->stFLCtx.u8AbortCnt++;
                }
                stFrame.s8QpOffset = pstChnRes->stFLCtx.u8AbortCnt * discard_dqp;
                stFrame.u32IFrmSizeThr = pstChnRes->stSuperFrame.u32SuperIFrmBitsThr * 9 / 10;
                stFrame.u32PFrmSizeThr = pstChnRes->stSuperFrame.u32SuperPFrmBitsThr * 9 / 10;
                s32Ret = MHAL_VENC_SetParam(pstChnRes, E_MHAL_VENC_FRAME_CFG, &stFrame);
                if (MI_SUCCESS != s32Ret)
                {
                    DBG_ERR(4138, "Unable to set frame cfg at CH%2d err:%X\n", pstChnRes->u32ChnId, s32Ret);
                }
                pstChnRes->bRequestIdr = TRUE;
                goto drop;
            }
            else
            {
                _MI_VENC_AbortFrame(pstChnRes, &stEncResult, &bReencode);
                if (bReencode)
                {
                    goto retry;
                }
                goto drop;
            }
        }
        else
        {
            pstChnRes->stFLCtx.u8AbortCnt = 0;
        }
    }

    if (stEncResult.u32OutputBufUsed > pstChnRes->u32HasEncodeSize
        && stEncResult.u32OutputBufUsed - pstChnRes->u32HasEncodeSize > pstChnRes->stNextFreeSpace.u32Length)
    {
        DBG_ERR(2253, "chn[%u] u64SeqNum[%llu] u32OutputBufUsed[0x%x] u32HasEncodeSize[0x%x] u32BufSize[0x%x]\n", u32ChnId,
                pstChnRes->u64SeqNum, stEncResult.u32OutputBufUsed, pstChnRes->u32HasEncodeSize,
                pstChnRes->stNextFreeSpace.u32Length);
        goto drop;
    }

    if (use_anti_tamper && 0 == pstChnRes->u32HasEncodeSize)
    {
        MI_U32 cfdOffset;

        if (!pstChnRes->pu8VatData)
        {
            pstChnRes->pu8VatData = CamOsMemAlloc(44);
        }

        if (pstChnRes->pu8VatData)
        {
            cfdOffset = MI_VENC_VAT_GetCFDOffset((MI_U8 *)pstChnRes->stNextFreeSpace.VA_In_Kernel, stEncResult.u32OutputBufUsed);
            if (MI_ERR_VENC_UNEXIST != cfdOffset)
            {
                MI_VENC_VAT_GetAntiTamperBytes(pstChnRes->stNextFreeSpace.PA + cfdOffset,
                                               stEncResult.u32OutputBufUsed - cfdOffset, pstChnRes->pu8VatData);
                pstChnRes->u32VatDataLen = 44;
            }
        }
    }

    pstInBuf = pstInputTask->pastInputPortBufInfo[0];
    _MI_VENC_ProcessTaskDone(u32ChnId, pstInBuf, &stEncResult);

    pstChnRes->u32OutFrameCnt++;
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

    pstChnRes->phyInputYUVBuf1 = 0;
    MI_VENC_BUG_ON(4199, pstChnRes->u32DoneCnt != pstChnRes->u32InFrameCnt);

    pstChnRes->eBufState = E_MI_VENC_BUFSTATE_IDLE;
    CamOsAtomicDecReturn(&pstDevRes->stAtomTaskCnt);
    pstChnRes->u32CustMapDeCnt++;
    if (pstChnRes->stCustMap[0].u32RefCnt || pstChnRes->stCustMap[1].u32RefCnt)
    {
        (*(MI_U32 *)pstInputTask->pInputTaskDrvPrivData)--;
        CamOsTcondSignalAll(&pstChnRes->CustMapWaitqueue);
    }
    pstChnRes->u32StateMachineMask &= ~2;
    CamOsTsemUp(&pstChnRes->semLock);
    DBG_EXIT(4214, "");
    return eTaskStatus;

drop:
    s32Ret = mi_sys_RingPool_CancelUnFinishedTailRecord(pstChnRes->hRingPoolHandle, FALSE);
    if (MI_SUCCESS != s32Ret)
    {
        DBG_ERR(4221, "chn[%u] mi_sys_RingPool_CannelUnFinishedTailRecord ret=%d\n", u32ChnId, s32Ret);
        MI_VENC_BUG(4222);
    }

    if (pstChnRes->u32DoneCnt < pstChnRes->u32InFrameCnt)
    {
        memset(&stEncResult, 0, sizeof(stEncResult));
        MHAL_VENC_EncDone(pstChnRes, &stEncResult);
        WRITE_ONCE(pstDevRes->abRunning[pstChnRes->eDevType], FALSE);
        pstChnRes->u32DoneCnt++;
        DBG_WRN(4230, "chn[%u] InFrameCnt:%u DoneCnt:%u IsrCnt:[frmDone%u bufFull(%u %u) ringFull%u other%u total%u]\n",
                u32ChnId, pstChnRes->u32InFrameCnt, pstChnRes->u32DoneCnt, pstDevRes->u32FrmDoneIsrCnt,
                pstDevRes->u32BufFullIsrCnt, pstDevRes->u32FakeBufFullIsrCnt, pstDevRes->u32RingFullIsrCnt,
                pstDevRes->u32OtherIsrCnt, pstDevRes->u32IsrCnt);
    }
    MI_VENC_BUG_ON(4233, pstChnRes->u32DoneCnt != pstChnRes->u32InFrameCnt);
    pstChnRes->u32OutDropCnt++;
    pstChnRes->u32StateMachineMask = 0;
    pstChnRes->eBufState = E_MI_VENC_BUFSTATE_IDLE;
    CamOsAtomicDecReturn(&pstDevRes->stAtomTaskCnt);
    pstChnRes->phyInputYUVBuf1 = 0;
    CamOsTsemUp(&pstChnRes->semLock);
    DBG_EXIT(4241, "");
    return E_MI_SYS_TASK_DROP;

retry:
    s32Ret = mi_sys_RingPool_CancelUnFinishedTailRecord(pstChnRes->hRingPoolHandle, FALSE);
    if (MI_SUCCESS != s32Ret)
    {
        DBG_ERR(4248, "chn[%u] mi_sys_RingPool_CannelUnFinishedTailRecord ret=%d\n", u32ChnId, s32Ret);
        MI_VENC_BUG(4249);
    }

    pstChnRes->u32StateMachineMask = 0;
    pstChnRes->eBufState = E_MI_VENC_BUFSTATE_IDLE;
    pstChnRes->u32ReEncCnt++;
    CamOsAtomicDecReturn(&pstDevRes->stAtomTaskCnt);
    pstChnRes->phyInputYUVBuf1 = 0;
    CamOsTsemUp(&pstChnRes->semLock);
    DBG_EXIT(4258, "");
    return E_MI_SYS_TASK_RETRY_LATER;
}

static mi_sys_TaskStatus_e _MI_VENC_CheckOutputTaskStatus(MHAL_CMDQ_CmdqInterface_t *pstMHALCMDQ, mi_sys_ChnOutputTaskInfo_t *pstOutputTask, MI_U32 u32MillsecAfterTaskEnqueued, void *pUsrData)
{
    DBG_ENTER(4264, "");
    DBG_EXIT(4265, "");

    return E_MI_SYS_TASK_DONE;
}

static mi_sys_TaskStatus_e _MI_VENC_DequeueOutputTask(MHAL_CMDQ_CmdqInterface_t *pstMHALCMDQ, mi_sys_ChnOutputTaskInfo_t *pstOutputTask, void *pUsrData)
{
    DBG_ENTER(4271, "");
    DBG_EXIT(4272, "");

    return E_MI_SYS_TASK_DONE;
}

inline MI_BOOL _MI_VENC_NeedIndividualWorkThread(MI_SYS_DRV_HANDLE hDrvHandle, MI_U32 *pu32DummySyncRegAddr, void *pUsrData)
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
        DBG_KMSG(4291, "chn[%u] bCreate[%u] bStart[%u] bBind[%u] eBindType[%u]\n", pstChnRes->u32ChnId,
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
    MI_VENC_ChnRes_t *pstChnRes;

    MI_VENC_BUG_ON(4471, pstPortBindCaps == NULL);
    pstPortBindCaps->u32ExtSupportedBindMode = E_MI_SYS_BIND_TYPE_FRAME_BASE;

    if (pstChnCurInputPort->u32ChnId >= VENC_MAX_CHN_NUM)
    {
        return E_MI_ERR_FAILED;
    }

    pstChnRes = _MI_VENC_GetChnResHandle(pstChnCurInputPort->u32ChnId);
    if (!pstChnRes || !pstChnRes->bCreate)
    {
        DBG_WRN(4480, "CH%2d is not created.\n", pstChnCurInputPort->u32ChnId);
        return MI_ERR_VENC_UNEXIST;
    }

    CamOsTsemDown(&pstChnRes->semLock);
    if (support_hw_ring
        && (pstChnRes->stChnAttr.stVeAttr.eType == E_MI_VENC_MODTYPE_H264E || pstChnRes->stChnAttr.stVeAttr.eType == E_MI_VENC_MODTYPE_H265E)
        && _eCurrChipIdx != E_MI_SYS_CHIP_IDX_I6E && pstChnPeerOutputPort->eModId == E_MI_MODULE_ID_VPE)
    {
        pstPortBindCaps->u32ExtSupportedBindMode |= E_MI_SYS_BIND_TYPE_HW_RING;
    }
    if (support_jpe_imi && pstChnRes->stChnAttr.stVeAttr.eType == E_MI_VENC_MODTYPE_JPEGE
        && pstChnPeerOutputPort->eModId == E_MI_MODULE_ID_VPE)
    {
        pstPortBindCaps->u32ExtSupportedBindMode |= E_MI_SYS_BIND_TYPE_REALTIME;
    }

    DBG_INFO(4502, "@@%d %d %d %d %d %08x.\n", support_hw_ring, support_jpe_imi, pstChnRes->stChnAttr.stVeAttr.eType,
             pstChnPeerOutputPort->eModId, pstChnPeerOutputPort->u32PortId, pstPortBindCaps->u32ExtSupportedBindMode);
    CamOsTsemUp(&pstChnRes->semLock);

    return MI_SUCCESS;
}

inline MI_S32 _MI_VENC_OnGetOutputPortBindCapability(MI_SYS_DRV_HANDLE hDrvHandle, mi_sys_BindChnPort_t *pstChnCurOutputPort, mi_sys_BindChnPort_t *pstChnPeerInputPort, mi_sys_PortBindCaps_t *pstPortBindCaps, void *pUsrData)
{
    MI_S32 s32Ret = MI_SUCCESS;

    MI_VENC_BUG_ON(4510, pstPortBindCaps == NULL);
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
        DBG_WRN(4525, "CH%2d is not created.\n", pstChnCurInputPort->u32ChnId);
        return MI_ERR_VENC_UNEXIST;
    }

    CamOsTsemDown(&pstChnRes->semLock);
    DBG_INFO(4533, "InputPort(%d %d %d %d), OutputPort(%d %d %d %d)\n", pstChnCurInputPort->eModId,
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
            DBG_ERR(4558, "ring height is zero\n");
            goto exit;
        }

        if (pstChnRes->bStart == TRUE)
        {
            MI_U32 u32PicHDivideRingH;

            if (!_MI_VENC_IsInputRingBufMode(pstChnRes->stInputSourceConfig.eInputSrcBufferMode))
            {
                DBG_ERR(4569, "Please call MI_VENC_SetInputSourceConfig to set input source\n");
                goto exit;
            }

            u32PicHDivideRingH = *pstChnRes->stCtx.pu32H / pstBindSetting->u32RingLineCnt;
            DBG_INFO(4575, "InputSrcBufferMode:%u picH:%u RingH:%u PicHDivideRingH:%u\n",
                     pstChnRes->stInputSourceConfig.eInputSrcBufferMode, *pstChnRes->stCtx.pu32H,
                     pstBindSetting->u32RingLineCnt, u32PicHDivideRingH);

            if (!_MI_VENC_CoherenceCheckRingMode(u32PicHDivideRingH, pstChnRes->stInputSourceConfig.eInputSrcBufferMode))
            {
                goto exit;
            }
        }
    }

    if (_eCurrChipIdx >= E_MI_SYS_CHIP_IDX_I6E && pstChnRes->eBindType != E_MI_SYS_BIND_TYPE_HW_RING)
    {
        if (pstChnRes->bStart == TRUE
            && _MI_VENC_IsInputRingBufMode(pstChnRes->stInputSourceConfig.eInputSrcBufferMode))
        {
            DBG_ERR(4589, "Please set bind type: E_MI_SYS_BIND_TYPE_HW_RING when call MI_VENC_SetInputSourceConfig as RING[%d]\n",
                    pstChnRes->stInputSourceConfig.eInputSrcBufferMode);
            goto exit;
        }
    }

    pstChnRes->bBind = TRUE;
    DBG_INFO(4597, "chnId[%u] bBind[%u] eBindType[%u]\n", pstChnRes->u32ChnId, pstChnRes->bBind, pstChnRes->eBindType);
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
    DBG_INFO(4621, "InputPort(%d %d %d %d), OutputPort(%d %d %d %d)\n", pstChnCurInputPort->eModId,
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

    handle.OnPrintOut(handle, "%7s%8s%12s%15s%15s%15s%12s\n", "DevId", "IrqNum", "IsrTotalCnt", "IsrFrmDoneCnt",
                      "IsrBufFullCnt", "IsrRingFullCnt", "IsrOtherCnt");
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
            handle.OnPrintOut(handle, "%4d/%d", pstDevRes->au32IrqNum[E_MI_VENC_DEV_H265],
                              pstDevRes->au32IrqNum[E_MI_VENC_DEV_H264]);
        }
        else
        {
            handle.OnPrintOut(handle, "%8d", pstDevRes->au32IrqNum[E_MI_VENC_DEV_JPEG]);
        }
        handle.OnPrintOut(handle, "%12d", pstDevRes->u32IsrCnt);
        handle.OnPrintOut(handle, "%15d", pstDevRes->u32FrmDoneIsrCnt);
        handle.OnPrintOut(handle, "%9d,", pstDevRes->u32BufFullIsrCnt);
        handle.OnPrintOut(handle, "%4d", pstDevRes->u32FakeBufFullIsrCnt);
        handle.OnPrintOut(handle, "%15d", pstDevRes->u32RingFullIsrCnt);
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
        handle.OnPrintOut(handle, "%5d%7d%8d%6d%9d%13d%10d%10d%5d.%02d%8d%5d.%02d%8d\n", u32ChnNum, pstChnRes->eBufState,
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
            handle.OnPrintOut(handle, "%5s%7s%9s %9s%8s%10s%10s%9s%10s%15s%14s%15s\n", "ChnId", "CODEC", "Profile",
                              "BufSize", "RefNum", "bByFrame", "FrameCnt", "DropCnt", "ReEncCnt",
                              "RingUnreadCnt", "RingTotalCnt", "UsrLockedCnt");
        }
        handle.OnPrintOut(handle, "%5d%7s%9d %9d%8d%10d%10d%9d%10d%15d%14d%15d\n", u32ChnNum, szType, u32Profile,
                          u32BufSize, u32RefNum, bByFrame, pstChnRes->u32OutFrameCnt,
                          pstChnRes->u32OutDropCnt, pstChnRes->u32ReEncCnt, pstChnRes->u32RingBufUnreadCount,
                          pstChnRes->u32RingBufTotalCount, CamOsAtomicRead(&pstChnRes->StreamRefCnt));
        bPrintHeader = FALSE;
    }

    for (u32GrpIdx = 0; u32GrpIdx < 5; u32GrpIdx++)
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
                        DBG_ERR(5115, "Get Param err 0x%X.\n", s32Ret);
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
                        DBG_ERR(5133, "Get Param err 0x%X.\n", s32Ret);
                    }
                    s32IPQPDelta = stParamRcInfo.stParamH264Vbr.s32IPQPDelta;
                    u32ChangePos = stParamRcInfo.stParamH264Vbr.s32ChangePos;
                    u32MaxIQp = stParamRcInfo.stParamH264Vbr.u32MaxIQP;
                    u32MinIQp = stParamRcInfo.stParamH264Vbr.u32MinIQP;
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
                        DBG_ERR(5153, "Get Param err 0x%X.\n", s32Ret);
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
                        DBG_ERR(5171, "Get Param err 0x%X.\n", s32Ret);
                    }
                    s32IPQPDelta = stParamRcInfo.stParamH265Vbr.s32IPQPDelta;
                    u32ChangePos = stParamRcInfo.stParamH265Vbr.s32ChangePos;
                    u32MaxIQp = stParamRcInfo.stParamH265Vbr.u32MaxIQP;
                    u32MinIQp = stParamRcInfo.stParamH265Vbr.u32MinIQP;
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
                        DBG_ERR(5188, "Get Param err 0x%X.\n", s32Ret);
                    }
                    u32IQp = stRc.stAttrMJPGFixQp.u32Qfactor;
                    break;
                case E_MI_VENC_RC_MODE_MJPEGCBR:
                    u32MaxBitRate = pstRcAttr->stAttrMjpegCbr.u32BitRate;
                    break;
                default:
                    break;
            }

            switch (pstRcAttr->eRcMode)
            {
                case E_MI_VENC_RC_MODE_H264CBR:
                case E_MI_VENC_RC_MODE_H265CBR:
                    szRc = "CBR";
                    if (bPrintHeader)
                    {
                        handle.OnPrintOut(handle, "%5s%8s%5s%11s%11s%7s%7s%8s%8s\n", "ChnId",
                                          "RateCtl", "GOP", "MaxBitrate", "IPQPDelta", "MaxQp", "MinQp", "MaxIQp",
                                          "MinIQp");
                    }
                    handle.OnPrintOut(handle, "%5d%8s%5d%11d%11d%7d%7d%8d%8d\n", u32ChnNum, szRc,
                                      u32Gop, u32MaxBitRate, s32IPQPDelta, u32MaxQp, u32MinQp, u32MaxIQp, u32MinIQp);
                    break;
                case E_MI_VENC_RC_MODE_H264VBR:
                case E_MI_VENC_RC_MODE_H265VBR:
                    szRc = "VBR";
                    if (bPrintHeader)
                    {
                        handle.OnPrintOut(handle, "%5s%8s%5s%11s%11s%7s%7s%8s%8s%11s\n", "ChnId",
                                          "RateCtl", "GOP", "MaxBitrate", "IPQPDelta", "MaxQp", "MinQp", "MaxIQp",
                                          "MinIQp", "ChangePos");
                    }
                    handle.OnPrintOut(handle, "%5d%8s%5d%11d%11d%7d%7d%8d%8d%11d\n", u32ChnNum, szRc,
                                      u32Gop, u32MaxBitRate, s32IPQPDelta, u32MaxQp, u32MinQp, u32MaxIQp, u32MinIQp, u32ChangePos);
                    break;
                case E_MI_VENC_RC_MODE_H264FIXQP:
                case E_MI_VENC_RC_MODE_H265FIXQP:
                    szRc = "FixQP";
                    if (bPrintHeader)
                    {
                        handle.OnPrintOut(handle, "%5s%8s%5s%6s%6s\n", "ChnId", "RateCtl", "GOP", "QP.I",
                                          "QP.P");
                    }
                    handle.OnPrintOut(handle, "%5d%8s%5d%6d%6d\n", u32ChnNum, szRc, u32Gop, u32IQp, u32PQp);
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

static noinline MI_S32 _MI_VENC_ProcDbgfsInt(MI_SYS_DEBUG_HANDLE_t handle, MI_U32 u32DevId, MI_U8 argc, MI_U8 **argv, MI_VENC_DbgFsCmd_t *const pstDbgFsCmd, MI_S32 *ps32Value, MI_S32 s32Min, MI_S32 s32Max, char *szHelp)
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
    DBG_WRN(5372, "dump channel[%d] output path[%s]\n", s32ChnId, pstChnRes->stDbgFsChnInfo.szDumpInPath);

    s32Ret = _MI_VENC_ProcDbgfsInt(handle, u32DevId, argc, argv + 1, pstProcDumpIn, &pstChnRes->stDbgFsChnInfo.s32DumpIn, 0,
                                   100, "[0-63]\t channel id [0-100]\n\t 0:None\n\t 1-10:dump input buffer for first few frames.\ndump path");

    if (pstChnRes->stDbgFsChnInfo.s32DumpIn > 0)
    {
        DBG_WRN(5385, "dump channel[%d] %d input frames\n", s32ChnId, pstChnRes->stDbgFsChnInfo.s32DumpIn);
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
    DBG_WRN(5441, "dump device[%u] channel[%d] output path[%s]\n", u32DevId, s32ChnId, pstChnRes->stDbgFsChnInfo.szDumpOutPath);

    s32Ret = _MI_VENC_ProcDbgfsInt(handle, u32DevId, argc, argv + 1, pstProcDumpOut, &pstChnRes->stDbgFsChnInfo.s32DumpOut,
                                   0, 1000, "[0-63]\t channel id [0-100]\n\t 0:None\n\t 1-1000:dump output buffer for first few frames.\ndump path");

    if (pstChnRes->stDbgFsChnInfo.s32DumpOut > 0)
    {
        DBG_WRN(5454, "dump channel[%d] %d output frames\n", s32ChnId, pstChnRes->stDbgFsChnInfo.s32DumpOut);
    }

    return s32Ret;
}

static MI_S32 _MI_VENC_ProcDumpInBig(MI_SYS_DEBUG_HANDLE_t handle, MI_U32 u32DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_VENC_DbgFsCmd_t *const pstDbgFsCmd = pstProcDumpInBig;
    MI_U8 u8Argc = pstDbgFsCmd ? pstDbgFsCmd->u8MaxArgc : 1;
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
                                   &pstChnRes->stDbgFsChnInfo.s32DumpBigIn, 0, 1,
                                   "[0-15]\t channel id [0-1]\n\t 0:None\n\t 1:Dump first N frames while big output bitstream in detected\ndump path");
    if (pstChnRes->stDbgFsChnInfo.s32DumpBigIn > 0)
    {
        DBG_WRN(5510, "dump channel[%d] %d big input frames\n", s32ChnId, pstChnRes->stDbgFsChnInfo.s32DumpBigIn);
    }
    memset(pstChnRes->stDbgFsChnInfo.szDumpBigInPath, 0, sizeof(pstChnRes->stDbgFsChnInfo.szDumpBigInPath));
    CamOsSnprintf(pstChnRes->stDbgFsChnInfo.szDumpBigInPath, sizeof(pstChnRes->stDbgFsChnInfo.szDumpBigInPath),
                  "%s", argv[3]);
    DBG_WRN(5515, "dump channel[%d] output path[%s]\n", s32ChnId, pstChnRes->stDbgFsChnInfo.szDumpBigInPath);
    return s32Ret;
}

static MI_S32 _MI_VENC_ProcDumpDram(MI_SYS_DEBUG_HANDLE_t handle, MI_U32 u32DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_VENC_DbgFsCmd_t *pstDbgFsCmd = pstProcDumpDram;
    MI_U8 u8Argc = pstDbgFsCmd ? pstDbgFsCmd->u8MaxArgc : 1;
    int count;
    MI_S32 s32ChnId;
    MI_VENC_DevRes_t *pstDevRes;
    MI_VENC_ChnRes_t *pstChnRes;
    char szDumpInPath[128] = {0};
    char szFn[128] = {0};
    MI_U64 u64pts = 0;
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
    DBG_WRN(5567, "dump chn[%u] path[%s]\n", s32ChnId, szDumpInPath);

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
        DBG_WRN(5588, "dump ref dram splict%d phy[0x%llx] virt[0x%p] size[0x%x]\n", index,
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
    DBG_WRN(5610, "dump al dram phy[0x%llx] virt[0x%p] size[0x%x]\n", phyAddr, pVirAddr,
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
    DBG_WRN(5631, "dump mfc dram phy[0x%llx] virt[0x%p] size[0x%x]\n", phyAddr, pVirAddr,
            u32BufSize);
    _MI_VENC_MapMemToFile(szFn, pVirAddr, u32BufSize);
    if (!pstChnRes->stVencInternalBuf.stMfcodec.pVirtualAddress)
    {
        mi_sys_UnVmap(pVirAddr);
    }

    if (pstChnRes->eBufState == E_MI_VENC_BUFSTATE_IDLE)
    {
        DBG_ERR(5644, "dump fail because chn[%u] is not working\n", pstChnRes->u32ChnId);
    }
    else
    {
        phyAddr = pstChnRes->phyInputYUVBuf1;
        u32BufSize = pstChnRes->u32InputYUVSize;
        CamOsSnprintf(szFn, sizeof(szFn), "%s/input_dev%dchn%02d_seq%03d_pts%x.yuv", szDumpInPath, pstDevRes->u32DevId,
                      pstChnRes->u32ChnId, (MI_U32)pstChnRes->u64SeqNum, (MI_U32)u64pts);
        pVirAddr = mi_sys_Vmap(phyAddr, u32BufSize, FALSE);
        DBG_WRN(5653, "dump input yuv phy[0x%llx] virt[0x%p] size[0x%x]\n", phyAddr,
                pVirAddr, u32BufSize);
        _MI_VENC_MapMemToFile(szFn, pVirAddr, u32BufSize);
        mi_sys_UnVmap(pVirAddr);
    }

    CamOsTsemUp(&pstChnRes->semLock);
    return s32Ret;
}

static MI_S32 _MI_VENC_ProcDropOut(MI_SYS_DEBUG_HANDLE_t handle, MI_U32 u32DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_VENC_DbgFsCmd_t *pstDbgFsCmd = pstProcDropOut;
    MI_U8 u8Argc = pstDbgFsCmd ? pstDbgFsCmd->u8MaxArgc : 1;
    MI_S32 s32ChnId = -1;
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
        DBG_WRN(5703, "All channel stream %s \n", bDrop ? "droped" : "released");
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
    DBG_WRN(5732, "channel %d stream %s \n", s32ChnId, bDrop ? "droped" : "released");

    return s32Ret;
}

static MI_S32 _MI_VENC_ProcDropIn(MI_SYS_DEBUG_HANDLE_t handle, MI_U32 u32DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_VENC_DbgFsCmd_t *pstDbgFsCmd = pstProcDropIn;
    MI_U8 u8Argc = pstDbgFsCmd ? pstDbgFsCmd->u8MaxArgc : 1;
    MI_S32 s32ChnId = -1;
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
        DBG_WRN(5775, "All channel input %s\n", bDrop ? "droped" : "released");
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
    DBG_WRN(5804, "channel %d stream %s \n", s32ChnId, bDrop ? "droped" : "released");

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
    DBG_WRN(5856, "Chn %d set super frame debug level: %d\n", s32ChnId, pstChnRes->stDbgFsChnInfo.s32DbgSupFrm);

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
    DBG_WRN(5905, "Chn %d set frame lost debug level: %d\n", s32ChnId, pstChnRes->stDbgFsChnInfo.s32DbgFrmLost);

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
    DBG_WRN(5956, "Chn %d set get stream debug level: %d\n", s32ChnId, pstChnRes->stDbgFsChnInfo.s32DbgLevelGetStream);

    return s32Ret;
}

static MI_S32 _MI_VENC_ProcEnableRunSh(MI_SYS_DEBUG_HANDLE_t handle, MI_U32 u32DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_S32 s32Enable = _stDbgFsInfo[u32DevId].s32EnableRunShellScriptWhenHang;

    if (argc < 2 || _MI_VENC_IsHelp(argv[1]))
    {
        handle.OnPrintOut(handle, "\nEnable to run shell scripts when hang\nparam: run_sh $is_enable $sh_path\nFor example:\nenable:echo run_sh 1 /mnt/dump_mhal_venc_status_hook.sh > /proc/mi_modules/mi_venc/mi_venc0\ndisable:echo run_sh 0 /mnt/dump_mhal_venc_status_hook.sh > /proc/mi_modules/mi_venc/mi_venc0\n");
        return s32Ret;
    }

    sscanf((char *)argv[1], "%d", &s32Enable);
    if (s32Enable && argc < 3)
    {
        handle.OnPrintOut(handle, "[ERROR] dev:%d argc:%d, no script given\n", u32DevId, argc);
        return MI_ERR_VENC_ILLEGAL_PARAM;
    }
    _stDbgFsInfo[u32DevId].s32EnableRunShellScriptWhenHang = s32Enable;
    DBG_WRN(5978, "s32EnableRunShellScriptWhenHang[%u]\n", _stDbgFsInfo[u32DevId].s32EnableRunShellScriptWhenHang);

    if (_stDbgFsInfo[u32DevId].s32EnableRunShellScriptWhenHang)
    {
        CamOsSnprintf(_stDbgFsInfo[u32DevId].szShellScriptAbsolutePath,
                      sizeof(_stDbgFsInfo[u32DevId].szShellScriptAbsolutePath), "%s", argv[2]);
        DBG_WRN(5982, "shell script absolute path[%s]\n", _stDbgFsInfo[u32DevId].szShellScriptAbsolutePath);
    }

    return s32Ret;
}

static inline MI_S32 _MI_VENC_ProcEnableRecover(MI_SYS_DEBUG_HANDLE_t handle, MI_U32 u32DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_S32 s32Value = 0;

    if (argc < 2 || _MI_VENC_IsHelp(argv[1]))
    {
        handle.OnPrintOut(handle, "\nEnable to recover when hang\nparam: en_recover $is_enable\nFor example:\nenable:echo en_recover 1 > /proc/mi_modules/mi_venc/mi_venc0\ndisable:echo en_recover 0 > /proc/mi_modules/mi_venc/mi_venc0\nshow:echo en_recover 2 > /proc/mi_modules/mi_venc/mi_venc0\n");
        return s32Ret;
    }

    sscanf((char *)argv[1], "%d", &s32Value);
    if (s32Value <= 1)
    {
        _stDbgFsInfo[u32DevId].s32EnableRecover = s32Value;
    }
    DBG_WRN(6010, "s32EnableRecover[%u]\n", _stDbgFsInfo[u32DevId].s32EnableRecover);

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

    DBG_WRN(6104, "show chn%u output stream info\n", pstChnRes->u32ChnId);
    if (!pstChnRes->hRingPoolHandle)
    {
        handle.OnPrintOut(handle, "[ERROR] s32ChnId:%d not started error\n", s32ChnId);
        return MI_ERR_VENC_CHN_NOT_STARTED;
    }

    mi_sys_RingPool_DumpRecordInfo(pstChnRes->hRingPoolHandle);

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

static noinline MI_VENC_Dev_e _MI_VENC_MappingModType(MI_VENC_ModType_e eModType)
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
            DBG_ERR(6167, "venc type[%u] is not support!!!\n", eModType);
            eDevType = E_MI_VENC_DEV_MAX;
            break;
    }
    return eDevType;
}

static noinline MI_S32 _MI_VENC_GetDevIdByCodecType(MI_VENC_Dev_e eDevType, MI_U32 *pu32DevId)
{
    MI_U32 i;

    MI_VENC_BUG_ON(7677, !pu32DevId);
    for (i = 0; i < E_MI_VENC_DEV_MAX; i++)
    {
        if (_stDevArray[_eCurrChipIdx].dev[i].eDev == eDevType)
        {
            *pu32DevId = _stDevArray[_eCurrChipIdx].dev[i].u32DevId;
            return MI_SUCCESS;
        }
    }

    DBG_ERR(6188, "DevID not found, %d\n", eDevType);
    return MI_ERR_VENC_UNEXIST;
}

static MI_S32 _MI_VENC_RequestIrq(MI_VENC_DevRes_t *pstDevRes, MI_VENC_Dev_e eDevType)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MHAL_VENC_ParamInt_t stParamInt;

    MHAL_VENC_INIT_PARAM(MHAL_VENC_ParamInt_t, stParamInt, 1);
    s32Ret = MHAL_VENC_GetDevConfig(pstDevRes, eDevType, E_MHAL_VENC_HW_IRQ_NUM, &stParamInt);
    if (s32Ret != MI_SUCCESS)
    {
        DBG_ERR(6202, "Unable to config IRQ :%X\n", s32Ret);
        return MI_ERR_VENC_NOT_CONFIG;
    }

    pstDevRes->au32IrqNum[eDevType] = stParamInt.u32Val;
    if (stParamInt.u32Val != 10000)
    {
        s32Ret = MI_VENC_RequestIrq(pstDevRes->au32IrqNum[eDevType], astMHalDevConfig[eDevType].IRQ, "VENC-ISR",
                                    &pstDevRes->aeMiDevType[eDevType]);
        if (s32Ret != MI_SUCCESS)
        {
            DBG_ERR(6212, "irq:%d ret %d\n", pstDevRes->au32IrqNum[eDevType], s32Ret);
            pstDevRes->au32IrqNum[eDevType] = 0;
            return MI_ERR_VENC_NOT_CONFIG;
        }
    }

    return MI_SUCCESS;
}

static noinline MI_S32 _MI_VENC_IMPL_FindChnByInstHandle(MI_VENC_DevId_e eDevId, MHAL_VENC_INST_HANDLE hInst)
{
    MI_VENC_DevRes_t *pstDevRes = _stModRes.astDevRes + eDevId;
    MI_VENC_ChnRes_t *pstChnRes;
    MI_S32 s32ChnId = -1;
    int i;

    if (hInst == NULL)
    {
        goto exit;
    }

    if (_IS_VALID_VENC_CHANNEL(pstDevRes->s32CacheMmaChn))
    {
        pstChnRes = _MI_VENC_GetChnResHandle(pstDevRes->s32CacheMmaChn);
        if (pstChnRes->hInst == hInst)
        {
            s32ChnId = pstDevRes->s32CacheMmaChn;
            goto exit;
        }
    }

    for (i = 0; i < ARRAY_SIZE(pstDevRes->pastChnRes); i++)
    {
        pstChnRes = pstDevRes->pastChnRes[i];
        if (pstChnRes && pstChnRes->hInst == hInst)
        {
            s32ChnId = pstChnRes->u32ChnId;
            goto exit;
        }
    }

    DBG_ERR(6254, "cannot find available channel by inst handle:0x%p\n", hInst);

exit:
    pstDevRes->s32CacheMmaChn = s32ChnId;
    return s32ChnId;
}

static MS_S32 _MI_VENC_IMPL_MiSysAlloc(MHAL_VENC_INST_HANDLE hInst, MS_U8 *pu8MMAHeapName, MS_U8 *pu8Name, MS_U32 u32Size, MS_PHYADDR *phyAddr)
{
    MI_VENC_DevId_e eDevId = E_MI_VENC_DEV_ID_H26x;
    MI_S32 s32ChnId;

    MI_VENC_BUG_ON(6267, NULL == phyAddr || (u32Size == 0));

    s32ChnId = _MI_VENC_IMPL_FindChnByInstHandle(eDevId, hInst);
    return mi_sys_PrivateDevChnHeapAlloc(E_MI_MODULE_ID_VENC, 0, s32ChnId, pu8Name, u32Size, phyAddr, FALSE);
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

static inline void _MI_VENC_IMPL_MiSysUnMap(void *pVirtAddr)
{
    MI_VENC_BUG_ON(6289, NULL == pVirtAddr);
    mi_sys_UnVmap(pVirtAddr);
}

static inline MS_S32 _MI_VENC_IMPL_MiSysVFlushInvCache(void *pVirtAddr, MI_U32 u32Size)
{
    MI_VENC_BUG_ON(6295, NULL == pVirtAddr);
    return mi_sys_VFlushInvCache(pVirtAddr, u32Size);
}

static MI_S32 _MI_VENC_CreateDevice(MI_U32 u32DevId, MI_VENC_Dev_e eDevType)
{
    MI_S32 s32Ret = MI_ERR_VENC_NOT_CONFIG;
    mi_sys_ModuleDevInfo_t stModInfo;
    mi_sys_ModuleDevProcfsOps_t stModuleProcfsOps;
    MI_VENC_DevRes_t *pstDevRes;
    MI_VENC_DevPassRes_t *pstDevPassRes;
    void *pBase;
    int size;
    MHAL_VENC_DEV_HANDLE hHalDev = NULL;
    MI_BOOL bMmuMma = FALSE;

    DBG_INFO(6317, "u32DevId[%u]\n", u32DevId);
    pstDevRes = _stModRes.astDevRes + u32DevId;
    if (!_stModRes.astDevRes[u32DevId].bInit)
    {
        memset(pstDevRes, 0, sizeof(MI_VENC_DevRes_t));
        pstDevRes->u32DevId = u32DevId;
    }

    pstDevRes->aeMiDevType[eDevType] = eDevType;
    pstDevRes->apstDrv[eDevType] = astMHalDevConfig[eDevType].pstDrv;

    if (_eCurrChipIdx > E_MI_SYS_CHIP_IDX_I2M && u32DevId == E_MI_VENC_DEV_ID_H26x && !_stModRes.astDevRes[u32DevId].bInit)
    {
        MHAL_VENC_Resoluton_t stMHalResolution;
        MHAL_VENC_MMA_CB_t stMmaCB;

        stMmaCB.AllocMma = _MI_VENC_IMPL_MiSysAlloc;
        stMmaCB.FreeMma = _MI_VENC_IMPL_MiSysFree;
        stMmaCB.Map = _MI_VENC_IMPL_MiSysMap;
        stMmaCB.Unmap = _MI_VENC_IMPL_MiSysUnMap;
        stMmaCB.Flush = _MI_VENC_IMPL_MiSysVFlushInvCache;
        s32Ret = MHAL_VENC_SetDevConfig(pstDevRes, eDevType, E_MHAL_VENC_MMA_CB, (MHAL_VENC_Param_t *)&stMmaCB);
        if (s32Ret != MI_SUCCESS)
        {
            DBG_ERR(6342, "Unable to config memory callback.\n");
            return MI_ERR_VENC_NOT_CONFIG;
        }

        MHAL_VENC_INIT_PARAM(MHAL_VENC_Resoluton_t, stMHalResolution, 1);
        stMHalResolution.u32Width = max_width;
        stMHalResolution.u32Height = max_height;
        s32Ret = MHAL_VENC_SetDevConfig(pstDevRes, eDevType, E_MHAL_VENC_MAX_ENCODE_RESOLUTION, &stMHalResolution);
        if (s32Ret != MI_SUCCESS)
        {
            DBG_ERR(6355, "Unable to set max resolution\n");
            return MI_ERR_VENC_NOT_CONFIG;
        }

        s32Ret = MHAL_VENC_SetDevConfig(pstDevRes, eDevType, E_MHAL_VENC_SET_FW_PATH, fw_path);
        if (s32Ret != MI_SUCCESS)
        {
            DBG_ERR(6362, "Unable to set fw path\n");
            return MI_ERR_VENC_NOT_CONFIG;
        }
    }

    s32Ret = MHAL_VENC_CreateDevice(pstDevRes, eDevType, NULL, &pBase, &size, &hHalDev);
    if (s32Ret != MI_SUCCESS)
    {
        DBG_ERR(6370, "Invalid DEVID %d. Unable to Create Device :%X\n", eDevType, s32Ret);
        return MI_ERR_VENC_INVALID_DEVID;
    }
    pstDevRes->ahHalDev[eDevType] = hHalDev;

    MHAL_VENC_INIT_PARAM(MHAL_VENC_ResolutionAlign_t, pstDevRes->astAlign[eDevType], 1);
    s32Ret = MHAL_VENC_GetDevConfig(pstDevRes, eDevType, E_MHAL_VENC_HW_RESOLUTION_ALIGN, &pstDevRes->astAlign[eDevType]);
    if (s32Ret != MI_SUCCESS)
    {
        DBG_ERR(6379, "Unable to config alignment.\n");
        return MI_ERR_VENC_NOT_CONFIG;
    }

    memset(&pstDevRes->astSpec[eDevType], 0, sizeof(pstDevRes->astSpec[eDevType]));
    pstDevRes->astSpec[eDevType].stVerCtl.u32Size = sizeof(pstDevRes->astSpec[eDevType]);
    pstDevRes->astSpec[eDevType].stVerCtl.u32Version = 1;
    s32Ret = MHAL_VENC_GetDevConfig(pstDevRes, eDevType, E_MHAL_VENC_HW_RESOLUTION_SPEC, &pstDevRes->astSpec[eDevType]);
    if (s32Ret != MI_SUCCESS)
    {
        DBG_ERR(6387, "Unable to config Spec.\n");
        return MI_ERR_VENC_NOT_CONFIG;
    }

    if (_stModRes.astDevRes[u32DevId].bInit)
    {
        if (_eCurrChipIdx <= E_MI_SYS_CHIP_IDX_I2M)
        {
            _MI_VENC_RequestIrq(pstDevRes, eDevType);
        }
        DBG_INFO(6397, "DevPassRes Already Initialized\n");
        return MI_SUCCESS;
    }

    pstDevPassRes = &pstDevRes->stDevPassRes;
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
    pstDevPassRes->stDevPassOpsInfo.force_accept_multi_inputtsk_count = 1;

    if (u32DevId == E_MI_VENC_DEV_ID_H26x && _eCurrChipIdx > E_MI_SYS_CHIP_IDX_I2M)
    {
        pstDevPassRes->stDevPassOpsInfo.reject_cmdq = TRUE;
    }

    if (!pstDevPassRes->stDevPassOpsInfo.reject_cmdq)
    {
        if (u32DevId == E_MI_VENC_DEV_ID_JPEG)
        {
            pstDevPassRes->stDevPassOpsInfo.u32CmdqBufSize = 0x4000;
        }
        else
        {
            pstDevPassRes->stDevPassOpsInfo.u32CmdqBufSize = 0x6000;
        }
    }
    pstDevPassRes->stDevPassOpsInfo.u16InputTaskTimeoutMS = (u32DevId == E_MI_VENC_DEV_ID_JPEG) ? 2000 : 120;
    pstDevPassRes->pstDevRes = pstDevRes;

    memset(&stModInfo, 0, sizeof(stModInfo));
    stModInfo.eModuleId = E_MI_MODULE_ID_VENC;
    stModInfo.u32DevId = u32DevId;
    stModInfo.u32DevInputPortNum = 1;
    stModInfo.u32DevOutputPortNum = 0;
    stModInfo.u32DevChnNum = VENC_MAX_CHN_NUM;
    stModInfo.u32DevPassNum = 1;
    stModInfo.u32ThreadPriority = thread_priority;
    mi_sys_IsMmuMma(&bMmuMma);
    if (bMmuMma && eDevType == E_MI_VENC_DEV_JPEG)
    {
        stModInfo.bEnableMmu = TRUE;
    }
    memcpy(&stModInfo.astDevPassOps[0], &pstDevPassRes->stDevPassOpsInfo, sizeof(mi_sys_DevPassOpsInfo_t));

    memset(&stModuleProcfsOps, 0, sizeof(stModuleProcfsOps));
    stModuleProcfsOps.OnDumpDevAttr = _MI_VENC_OnDumpDevAttr;
    stModuleProcfsOps.OnDumpChannelAttr = _MI_VENC_OnDumpChannelAttr;
    stModuleProcfsOps.OnDumpInputPortAttr = _MI_VENC_OnDumpInputPortAttr;
    stModuleProcfsOps.OnDumpOutPortAttr = _MI_VENC_OnDumpOutPortAttr;
    stModuleProcfsOps.OnHelp = _MI_VENC_OnHelp;
    pstDevRes->hMiDev = mi_sys_RegisterDev(&stModInfo, pstDevRes, &stModuleProcfsOps,
                                           MI_COMMON_RealGetSelfDir(MI_DEVICE_GetSelfDir()));
    if (pstDevRes->hMiDev == NULL)
    {
        DBG_ERR(6494, "Fail to register dev[%d].", u32DevId);
        s32Ret = MI_ERR_VENC_NOT_CONFIG;
        goto error;
    }

    pstDevRes->u32MaxChnNum = ARRAY_SIZE(pstDevRes->pastChnRes);
    pstDevRes->u32ChnIdInJpegImi = -1;
    pstDevRes->u8MaxTaskCnt = pstDevPassRes->stDevPassOpsInfo.force_accept_multi_inputtsk_count;
    CamOsAtomicSet(&pstDevRes->stAtomTaskCnt, 0);
    mi_venc_InitSw(&pstDevRes->stFps, 30, FALSE, _MI_VENC_ReportDevFps, pstDevRes);
    mi_venc_InitSw(&pstDevRes->stUtil, 50, FALSE, _MI_VENC_ReportDevUtil, pstDevRes);
    CamOsTimerInit(&pstDevRes->monitor_timer);
    CamOsTimerAdd(&pstDevRes->monitor_timer, -1, pstDevRes, mi_venc_worker_thread_timeout_monitor);
    _stModRes.astDevRes[u32DevId].bInit = TRUE;
    /* last: the handler uses all of the above, and an interrupt may be waiting */
    _MI_VENC_RequestIrq(pstDevRes, eDevType);
    DBG_EXIT(6512, "");
    return MI_SUCCESS;

error:
    if (pstDevRes->ahHalDev[eDevType])
    {
        MS_U32 u32DestroyRet = MHAL_VENC_DestroyDevice(pstDevRes, eDevType);

        if (u32DestroyRet != MI_SUCCESS)
        {
            DBG_ERR(6523, "Unable to destroy device type:%d %X\n", eDevType, s32Ret);
        }
        pstDevRes->ahHalDev[eDevType] = NULL;
    }
    return s32Ret;
}

static inline void _MI_VENC_IMPL_InitModRes(void)
{
    memset(&_stModRes, 0, sizeof(MI_VENC_ModRes_t));
}

void MI_VENC_IMPL_Init(void)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_U32 i, j;
    char *chipName;
    MI_BOOL bFoundChip = FALSE;

    if (_stModRes.bInit)
    {
        DBG_INFO(6545, "Already Initialized.\n");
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
        DBG_ERR(6562, "This platform is not support, %s\n", chipName);
        return;
    }

    for (i = 0; i < 3; i++)
    {
        if (_stDevArray[_eCurrChipIdx].dev[i].eDev == E_MI_VENC_DEV_MAX)
        {
            break;
        }
        MI_COMMON_Print("create dev:%d\n", _stDevArray[_eCurrChipIdx].dev[i].eDev);
        s32Ret = _MI_VENC_CreateDevice(_stDevArray[_eCurrChipIdx].dev[i].u32DevId, _stDevArray[_eCurrChipIdx].dev[i].eDev);
        if (s32Ret != MI_SUCCESS)
        {
            DBG_ERR(6573, "Unable to Create DEV%d.\n", _stDevArray[_eCurrChipIdx].dev[i].eDev);
            goto error;
        }
    }

    for (i = 0; i < ARRAY_SIZE(_astDbgFsCmds); i++)
    {
        for (j = 0; j < ARRAY_SIZE(_stModRes.astDevRes); j++)
        {
            if (_stModRes.astDevRes[j].bInit)
            {
                mi_sys_RegistCommand(_astDbgFsCmds[i].szName, _astDbgFsCmds[i].u8MaxArgc, _astDbgFsCmds[i].fpExecCmd,
                                     _stModRes.astDevRes[j].hMiDev);
                if (_astDbgFsCmds[i].ppstSelf)
                {
                    *_astDbgFsCmds[i].ppstSelf = &_astDbgFsCmds[i];
                }
            }
        }
    }

    _stModRes.bInit = TRUE;
    return;

error:
    for (i = 0; i < 3; i++)
    {
        if (_stDevArray[_eCurrChipIdx].dev[i].eDev == E_MI_VENC_DEV_MAX)
        {
            break;
        }
        s32Ret = _MI_VENC_DestroyDevice(_stDevArray[_eCurrChipIdx].dev[i].u32DevId, _stDevArray[_eCurrChipIdx].dev[i].eDev);
        if (s32Ret != MI_SUCCESS)
        {
            DBG_ERR(6614, "Unable to Create DEV%d.\n", _stDevArray[_eCurrChipIdx].dev[i].eDev);
            break;
        }
    }
    _stModRes.bInit = FALSE;
}

static MI_S32 _MI_VENC_DestroyDevice(MI_U32 u32DevId, MI_VENC_Dev_e eDevType)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_VENC_DevRes_t *pstDevRes = _stModRes.astDevRes + u32DevId;

    if (_stModRes.astDevRes[u32DevId].bInit)
    {
        int i, retry = 5;
        MI_BOOL bAllClear;

        while (--retry)
        {
            bAllClear = TRUE;
            for (i = 0; i < pstDevRes->u32MaxChnNum; i++)
            {
                if (pstDevRes->pastChnRes[i])
                {
                    MI_VENC_ChnRes_t *pstChnRes = pstDevRes->pastChnRes[i];
                    MI_U32 u32ChnId = pstChnRes->u32ChnId;

                    DBG_KMSG(6647, "pstChnRes:0x%p i:%u u32ChnId:%u\n", pstChnRes, i, u32ChnId);
                    if (pstChnRes->bStart)
                    {
                        DBG_WRN(6650, "CH%d is still running!\n", u32ChnId);
                        s32Ret = MI_VENC_IMPL_StopRecvPic(u32ChnId);
                        if (s32Ret != MI_SUCCESS)
                        {
                            DBG_ERR(6654, "Unable to stop ch%d\n", u32ChnId);
                            bAllClear = FALSE;
                        }
                    }
                    if (pstChnRes->bCreate)
                    {
                        DBG_WRN(6660, "CH%d is still created!\n", u32ChnId);
                        s32Ret = MI_VENC_IMPL_DestroyChn(u32ChnId);
                        if (s32Ret != MI_SUCCESS)
                        {
                            DBG_ERR(6664, "Unable to destroy ch%d\n", u32ChnId);
                            bAllClear = FALSE;
                        }
                    }
                    if (pstChnRes->pstPollFile)
                    {
                        MI_VENC_IMPL_PutPollData(u32ChnId);
                    }
                }
            }
            if (bAllClear)
            {
                break;
            }
            DBG_ERR(6679, "Sleep 1000\n");
            CamOsMsSleep(1000);
        }
    }

    if (_stModRes.astDevRes[u32DevId].bInit && pstDevRes->abRunning[eDevType])
    {
        MI_U32 i;

        for (i = 0; i < pstDevRes->u32MaxChnNum; i++)
        {
            MI_VENC_ChnRes_t *pstChnRes = pstDevRes->pastChnRes[i];

            if (pstChnRes && pstChnRes->eDevType == eDevType && pstChnRes->u32InFrameCnt != pstChnRes->u32DoneCnt)
            {
                MHAL_VENC_EncodeCancel(pstChnRes);
            }
        }
        pstDevRes->abRunning[eDevType] = FALSE;
    }

    if (pstDevRes->au32IrqNum[eDevType] && pstDevRes->au32IrqNum[eDevType] != 10000)
    {
        MI_VENC_FreeIrq(pstDevRes->au32IrqNum[eDevType], &pstDevRes->aeMiDevType[eDevType]);
        pstDevRes->au32IrqNum[eDevType] = 0;
    }

    if (pstDevRes->ahHalDev[eDevType])
    {
        s32Ret = MHAL_VENC_DestroyDevice(pstDevRes, eDevType);
        if (s32Ret != MI_SUCCESS)
        {
            DBG_ERR(6697, "Unable to destroy device type:d%d %X\n", eDevType, s32Ret);
        }
        pstDevRes->ahHalDev[eDevType] = NULL;
    }

    if (_stModRes.astDevRes[u32DevId].bInit)
    {
        CamOsTimerDelete(&pstDevRes->monitor_timer);
        s32Ret = mi_sys_UnRegisterDev(pstDevRes->hMiDev);
        if (s32Ret != MI_SUCCESS)
        {
            DBG_ERR(6711, "mi_sys_UnRegisterDev :d%d %X\n", u32DevId, s32Ret);
            s32Ret = MI_ERR_VENC_INVALID_DEVID;
        }
        _stModRes.astDevRes[u32DevId].bInit = FALSE;
    }

    return s32Ret;
}

void MI_VENC_IMPL_DeInit(void)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_U8 i;

    DBG_ENTER(6723, "");
    _stModRes.bQuit = TRUE;
    for (i = 0; i < 3; i++)
    {
        if (_stDevArray[_eCurrChipIdx].dev[i].eDev == E_MI_VENC_DEV_MAX)
        {
            break;
        }
        s32Ret = _MI_VENC_DestroyDevice(_stDevArray[_eCurrChipIdx].dev[i].u32DevId, _stDevArray[_eCurrChipIdx].dev[i].eDev);
        if (s32Ret != MI_SUCCESS)
        {
            DBG_ERR(6733, "Unable to Create DEV%d.\n", _stDevArray[_eCurrChipIdx].dev[i].eDev);
            break;
        }
    }

    for (i = 0; i < VENC_MAX_CHN_NUM; i++)
    {
        _MI_VENC_FreeChnResHandle(i);
    }
    _stModRes.bInit = FALSE;

    if (s32Ret == MI_SUCCESS)
    {
        DBG_EXIT(6745, "");
    }
    else
    {
        DBG_EXIT_ERR(6747, "err:0x%X\n", s32Ret);
    }
}

MS_S32 MHAL_VENC_CreateDevice(MI_VENC_DevRes_t *pstDevRes, MI_VENC_Dev_e eDevType, void *pOsDev, void **ppBase, int *pSize, MHAL_VENC_DEV_HANDLE *phDev)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_BOOL bMmuMma = FALSE;

    if (!pstDevRes)
    {
        DBG_ERR(6759, "Input Null Ptr\n");
        return MI_ERR_VENC_NULL_PTR;
    }
    if (eDevType >= E_MI_VENC_DEV_MAX)
    {
        DBG_ERR(6765, "Unsupported device type:%d\n", eDevType);
        return MI_ERR_VENC_NOT_SUPPORT;
    }

    mi_sys_IsMmuMma(&bMmuMma);
    if (bMmuMma && eDevType == E_MI_VENC_DEV_JPEG)
    {
        MDrv_MMU_AddClientId(4);
        MDrv_MMU_AddClientId(5);
        MDrv_MMU_Enable(TRUE);
    }

    if (pstDevRes->apstDrv[eDevType]->CreateDevice)
        s32Ret = pstDevRes->apstDrv[eDevType]->CreateDevice(astMHalDevConfig[eDevType].u8CoreId, phDev);

    return s32Ret;
}

MS_S32 MHAL_VENC_DestroyDevice(MI_VENC_DevRes_t *pstDevRes, MI_VENC_Dev_e eDevType)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_BOOL bMmuMma = FALSE;

    if (eDevType >= E_MI_VENC_DEV_MAX)
    {
        DBG_ERR(6795, "Dev type error.\n");
        return MI_ERR_VENC_ILLEGAL_PARAM;
    }
    if (!pstDevRes || !pstDevRes->apstDrv[eDevType])
    {
        DBG_ERR(6800, "Input Null Ptr\n");
        return MI_ERR_VENC_NULL_PTR;
    }

    if (pstDevRes->apstDrv[eDevType]->DestroyDevice)
        s32Ret = pstDevRes->apstDrv[eDevType]->DestroyDevice(pstDevRes->ahHalDev[eDevType]);

    pstDevRes->aeMiDevType[eDevType] = E_MI_VENC_DEV_MAX;
    pstDevRes->ahHalDev[eDevType] = NULL;
    pstDevRes->apstDrv[eDevType] = NULL;

    mi_sys_IsMmuMma(&bMmuMma);
    if (bMmuMma && eDevType == E_MI_VENC_DEV_JPEG)
    {
        MDrv_MMU_RemoveClientId(4);
        MDrv_MMU_RemoveClientId(5);
    }

    return s32Ret;
}

MS_S32 MHAL_VENC_SetDevConfig(MI_VENC_DevRes_t *pstDevRes, MI_VENC_Dev_e eDevType, MHAL_VENC_IDX eIdx, MHAL_VENC_Param_t *pstParam)
{
    MI_S32 s32Ret = MI_SUCCESS;

    if (eDevType >= E_MI_VENC_DEV_MAX)
    {
        DBG_ERR(6829, "Dev type error.\n");
        return MI_ERR_VENC_ILLEGAL_PARAM;
    }
    if (!pstDevRes || !pstDevRes->apstDrv[eDevType] || !pstParam)
    {
        DBG_ERR(6834, "Input Null Ptr\n");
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
        DBG_ERR(6853, "Dev type error.\n");
        return MI_ERR_VENC_ILLEGAL_PARAM;
    }
    if (!pstDevRes || !pstDevRes->apstDrv[eDevType] || !pstParam)
    {
        DBG_ERR(6858, "Input Null Ptr\n");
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
        DBG_ERR(6878, "Input Null Ptr\n");
        return MI_ERR_VENC_NULL_PTR;
    }
    if (eDevType >= E_MI_VENC_DEV_MAX)
    {
        DBG_ERR(6883, "invalid DevType:%d\n", eDevType);
        return MI_ERR_VENC_ILLEGAL_PARAM;
    }
    if (*phInst)
    {
        DBG_ERR(6888, "MHAL driver channel has already initialized.\n");
        return MI_ERR_VENC_INVALID_CHNID;
    }

    pstDrv = pstDevRes->apstDrv[eDevType];
    hDev = pstDevRes->ahHalDev[eDevType];
    if (!pstDrv || !hDev)
    {
        DBG_ERR(6897, "Dev:%d has not init\n", eDevType);
        return MI_ERR_VENC_NULL_PTR;
    }

    if (pstDrv->CreateInstance)
    {
        s32Ret = pstDrv->CreateInstance(hDev, phInst);
        if (s32Ret != MI_SUCCESS)
        {
            DBG_ERR(6906, "CreateInstance failed:%x\n", s32Ret);
            return s32Ret;
        }
    }
    if (!*phInst)
    {
        DBG_ERR(6913, "No Instance Ptr\n");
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
        DBG_ERR(6929, "Input Null Ptr\n");
        return MI_ERR_VENC_NULL_PTR;
    }
    eDevType = pstChnRes->eDevType;
    if (eDevType >= E_MI_VENC_DEV_MAX)
    {
        DBG_ERR(6935, "Dev type error.\n");
        return MI_ERR_VENC_ILLEGAL_PARAM;
    }
    if (!pstChnRes->pstDevRes->apstDrv[eDevType])
    {
        DBG_ERR(6941, "Input Null Ptr\n");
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
        DBG_ERR(6966, "Null Pointer.\n");
        return MI_ERR_VENC_NULL_PTR;
    }
    eDevType = pstChnRes->eDevType;
    if (eDevType >= E_MI_VENC_DEV_MAX)
    {
        DBG_ERR(6973, "Dev type error.\n");
        return MI_ERR_VENC_ILLEGAL_PARAM;
    }
    if (!pstChnRes->pstDevRes->apstDrv[eDevType])
    {
        DBG_ERR(6979, "Null Pointer.\n");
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
        DBG_ERR(6999, "Null Pointer.\n");
        return MI_ERR_VENC_NULL_PTR;
    }
    eDevType = pstChnRes->eDevType;
    if (eDevType >= E_MI_VENC_DEV_MAX)
    {
        DBG_ERR(7006, "Dev type error.\n");
        return MI_ERR_VENC_ILLEGAL_PARAM;
    }
    if (!pstChnRes->pstDevRes->apstDrv[eDevType])
    {
        DBG_ERR(7012, "Uninitialized drivers.\n");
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
        DBG_ERR(7031, "Null Pointer.\n");
        return MI_ERR_VENC_NULL_PTR;
    }
    eDevType = pstChnRes->eDevType;
    if (eDevType >= E_MI_VENC_DEV_MAX)
    {
        DBG_ERR(7038, "Dev type error.\n");
        return MI_ERR_VENC_ILLEGAL_PARAM;
    }
    if (!pstChnRes->pstDevRes->apstDrv[eDevType])
    {
        DBG_ERR(7044, "Uninitialized drivers.\n");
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
        DBG_ERR(7062, "Null Pointer.\n");
        return MI_ERR_VENC_NULL_PTR;
    }
    if (eDevType >= E_MI_VENC_DEV_MAX)
    {
        DBG_ERR(7067, "Dev type error.\n");
        return MI_ERR_VENC_ILLEGAL_PARAM;
    }
    if (!pstDevRes->apstDrv[eDevType])
    {
        DBG_ERR(7072, "Uninitialized drivers.\n");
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
        DBG_ERR(7091, "Null Pointer.\n");
        return MI_ERR_VENC_NULL_PTR;
    }
    eDevType = pstChnRes->eDevType;
    if (eDevType >= E_MI_VENC_DEV_MAX)
    {
        DBG_ERR(7098, "Dev type error.\n");
        return MI_ERR_VENC_ILLEGAL_PARAM;
    }
    if (!pstChnRes->pstDevRes->apstDrv[eDevType])
    {
        DBG_ERR(7103, "Null Pointer.\n");
        return MI_ERR_VENC_NULL_PTR;
    }
    pstDrv = pstChnRes->pstDevRes->apstDrv[eDevType];

    if (pstDrv->CheckInstanceStatus)
    {
        s32Ret = pstDrv->CheckInstanceStatus(pstChnRes->hInst, penStatus);
        if (s32Ret != MI_SUCCESS)
        {
            DBG_ERR(7113, "Returns :%d\n", s32Ret);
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
        DBG_ERR(7129, "Null Pointer.\n");
        return MI_ERR_VENC_NULL_PTR;
    }
    eDevType = pstChnRes->eDevType;
    if (eDevType >= E_MI_VENC_DEV_MAX)
    {
        DBG_ERR(7135, "Dev type error.\n");
        return MI_ERR_VENC_ILLEGAL_PARAM;
    }
    if (!pstChnRes->pstDevRes->apstDrv[eDevType])
    {
        DBG_ERR(7140, "Null Pointer.\n");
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
        DBG_ERR(7161, "Null Pointer.\n");
        return MI_ERR_VENC_NULL_PTR;
    }
    eDevType = pstChnRes->eDevType;
    if (eDevType >= E_MI_VENC_DEV_MAX)
    {
        DBG_ERR(7168, "Dev type error.\n");
        return MI_ERR_VENC_ILLEGAL_PARAM;
    }
    if (!pstChnRes->pstDevRes->apstDrv[eDevType])
    {
        DBG_ERR(7174, "Null Pointer.\n");
        return MI_ERR_VENC_NULL_PTR;
    }
    pstDrv = pstChnRes->pstDevRes->apstDrv[eDevType];

    if (pstDrv->EncodeOneFrame)
    {
        s32Ret = pstDrv->EncodeOneFrame(pstChnRes->hInst, pInOutBuf);
        if (s32Ret != MI_SUCCESS)
        {
            DBG_ERR(7184, "Returns :%d\n", s32Ret);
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
        DBG_ERR(7198, "Null Pointer.\n");
        return MI_ERR_VENC_NULL_PTR;
    }
    if (eDevType >= E_MI_VENC_DEV_MAX)
    {
        DBG_ERR(7203, "Dev type error.\n");
        return MI_ERR_VENC_ILLEGAL_PARAM;
    }
    if (!pstDevRes->apstDrv[eDevType])
    {
        DBG_ERR(7208, "Uninitialized drivers.\n");
        return MI_ERR_VENC_NULL_PTR;
    }
    pstDrv = pstDevRes->apstDrv[eDevType];

    if (pstDrv->EncodeAddOutBuff)
        s32Ret = pstDrv->EncodeAddOutBuff(pstDevRes->ahHalDev[eDevType], pstAddOutBuf);

    return s32Ret;
}

MS_S32 MHAL_VENC_IsrProc(MI_VENC_DevRes_t *pstDevRes, MI_VENC_Dev_e eDevType)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MHAL_VENC_Drv_t *pstDrv;
    MI_BOOL bStart;

    if (eDevType >= E_MI_VENC_DEV_MAX)
    {
        DBG_ERR(7236, "Dev type error.\n");
        return MI_ERR_VENC_ILLEGAL_PARAM;
    }
    if (!pstDevRes || !pstDevRes->apstDrv[eDevType])
    {
        DBG_ERR(7242, "Null Pointer.\n");
        return MI_ERR_VENC_NULL_PTR;
    }
    pstDrv = pstDevRes->apstDrv[eDevType];

    if (pstDrv->IsrProc)
    {
        s32Ret = pstDrv->IsrProc(pstDevRes->ahHalDev[eDevType]);
        if (s32Ret != MI_SUCCESS)
            DBG_ERR(7251, "Returns :%d\n", s32Ret);
    }

    bStart = mi_venc_RecSwEnd(&pstDevRes->stUtil, 0, 0);
    if (!bStart)
        mi_venc_RecSwStart(&pstDevRes->stUtil, 0);

    return s32Ret;
}

inline MS_S32 MHAL_VENC_WaitCmdQ(MI_VENC_ChnRes_t *pstChnRes, void *pCmdQ)
{
    return MI_SUCCESS;
}

MS_S32 MHAL_VENC_EncDone(MI_VENC_ChnRes_t *pstChnRes, MHAL_VENC_EncResult_t *pstEncRet)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MHAL_VENC_Drv_t *pstDrv;
    MI_VENC_Dev_e eDevType;

    if (!pstChnRes || !pstChnRes->pstDevRes || !pstEncRet)
    {
        DBG_ERR(7272, "Null Pointer.\n");
        return MI_ERR_VENC_NULL_PTR;
    }
    eDevType = pstChnRes->eDevType;
    if (eDevType >= E_MI_VENC_DEV_MAX)
    {
        DBG_ERR(7279, "Dev type error.\n");
        return MI_ERR_VENC_ILLEGAL_PARAM;
    }
    if (!pstChnRes->pstDevRes->apstDrv[eDevType])
    {
        DBG_ERR(7285, "Null Pointer.\n");
        return MI_ERR_VENC_NULL_PTR;
    }
    pstDrv = pstChnRes->pstDevRes->apstDrv[eDevType];

    if (pstDrv->EncodeDone)
    {
        s32Ret = pstDrv->EncodeDone(pstChnRes->hInst, pstEncRet);
        if (s32Ret != MI_SUCCESS)
            DBG_ERR(7295, "Returns :%d\n", s32Ret);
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
    MI_U32 u32DevId = E_MI_VENC_DEV_ID_MAX;
    MI_VENC_Dev_e eDevType;
    MI_S32 u32DevChn;

    DBG_INFO(7317, "Create Encode Chn :%d\n", VeChn);
    if (!pstAttr)
    {
        return MI_ERR_VENC_NULL_PTR;
    }
    eDevType = _MI_VENC_MappingModType(pstAttr->stVeAttr.eType);
    if (eDevType == E_MI_VENC_DEV_MAX)
    {
        DBG_ERR(7325, "Dev type error.\n");
        return MI_ERR_VENC_ILLEGAL_PARAM;
    }

    if (VeChn < 0 || VeChn >= VENC_MAX_CHN_NUM)
    {
        DBG_ERR(7330, "Invalid Channel\n");
        return MI_ERR_VENC_INVALID_CHNID;
    }

    pstChnRes = _MI_VENC_AllocChnResHandle(VeChn);
    if (!pstChnRes)
    {
        return MI_ERR_VENC_NOMEM;
    }
    CamOsTsemDown(&pstChnRes->semLock);
    if (pstChnRes->bCreate)
    {
        DBG_WRN(7338, "CH%2d is already created.\n", VeChn);
        CamOsTsemUp(&pstChnRes->semLock);
        return MI_SUCCESS;
    }
    CamOsTsemUp(&pstChnRes->semLock);
    CamOsTcondInit(&pstChnRes->CustMapWaitqueue);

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
            DBG_ERR(7357, "Unsupported mod type %d\n", pstAttr->stVeAttr.eType);
            return MI_ERR_VENC_ILLEGAL_PARAM;
    }

    if (u32DevId >= E_MI_VENC_DEV_ID_MAX)
    {
        DBG_ERR(7363, "Unsupported dev id %d\n", u32DevId);
        return MI_ERR_VENC_ILLEGAL_PARAM;
    }

    pstDevRes = _stModRes.astDevRes + u32DevId;

    s32Ret = _MI_VENC_ValidateResolution(pstAttr, pstDevRes);
    if (s32Ret != MI_SUCCESS)
    {
        DBG_ERR(7372, "Currently H.264/H.265 W and H must be multiples of 32\n");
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
        DBG_ERR(7388, "dev:%d already has too much channel\n", u32DevId);
        return MI_ERR_VENC_UNEXIST;
    }

    CamOsTsemDown(&pstChnRes->semLock);
    DBG_INFO(7394, "Create Instance\n");
    s32Ret = MHAL_VENC_CreateInstance(pstDevRes, eDevType, &pstChnRes->hInst);
    if (s32Ret != MI_SUCCESS)
    {
        DBG_ERR(7398, "CreateInstance failed for ch%d\n", VeChn);
        pstChnRes->hInst = NULL;
        s32Ret = MI_ERR_VENC_NOTREADY;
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
        DBG_ERR(7443, "CH%2d Failed to config attr, err:%d\n", VeChn, s32Ret);
        if (MHAL_VENC_DestroyInstance(pstChnRes) != MI_SUCCESS)
            DBG_ERR(7476, "Unable to destroy instance of ch%d\n", VeChn);
        s32Ret = MI_ERR_VENC_UNDEFINED;
        goto exit;
    }

    pstDevRes->u32MbRate += pstChnRes->u32MbRate;
    pstChnRes->u32ChnId = VeChn;
    pstChnRes->u32UpdateAttrCnt = 1;
    pstChnRes->bCreate = TRUE;
    pstChnRes->u64SeqNum = 0;
    pstChnRes->bAllocBuffer = TRUE;

    pstChnRes->u32RingBufTotalCount = 0;
    pstChnRes->u32RingBufUnreadCount = 0;

    CamOsAtomicSet(&pstChnRes->StreamRefCnt, 0);
    pstChnRes->u32MaxStrmCnt = 3;
    pstChnRes->hRingPoolHandle = NULL;
    pstChnRes->pu8UserData = NULL;
    pstChnRes->pu8VatData = NULL;

    pstChnRes->bSetConfig = FALSE;
    pstChnRes->bSetRcParam = FALSE;

    pstChnRes->u32Gardient = 0;

    memset(&pstChnRes->stFLCtx, 0, sizeof(pstChnRes->stFLCtx));
    mi_venc_InitSw(&pstChnRes->stFps1s, 0, 997000, _MI_VENC_ReportChnFps, (void *)VeChn);
    mi_venc_InitSw(&pstChnRes->stFps10s, 0, 9995000, _MI_VENC_ReportChnFps, (void *)VeChn);

    CAM_OS_INIT_LIST_HEAD(&pstChnRes->list_head_record_buf_full);

    CamOsTsemUp(&pstChnRes->semLock);
    DBG_INFO(7468, "Encode Chn%d Created\n", VeChn);

    return s32Ret;

exit:
    pstDevRes->pastChnRes[u32DevChn] = NULL;
    CamOsTsemUp(&pstChnRes->semLock);
    DBG_ERR(7481, "[NG] Create Encode Chn :%d err:%X\n", VeChn, s32Ret);
    return s32Ret;
}

MI_S32 MI_VENC_IMPL_DestroyChn(MI_VENC_CHN VeChn)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_VENC_ChnRes_t *pstChnRes = NULL;

    DBG_ENTER(7490, "");
    s32Ret = MI_VENC_IMPL_StopRecvPic(VeChn);
    if (s32Ret != MI_SUCCESS)
    {
        DBG_EXIT_ERR(7494, "Unable to stop 0x%X\n", s32Ret);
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
            pstChnRes->u32MbRate = 0;
            for (i = 0; i < ARRAY_SIZE(pstChnRes->pstDevRes->pastChnRes); i++)
            {
                if (pstChnRes->pstDevRes->pastChnRes[i] == pstChnRes)
                {
                    pstChnRes->pstDevRes->pastChnRes[i] = NULL;
                    break;
                }
            }
            if (i == ARRAY_SIZE(pstChnRes->pstDevRes->pastChnRes))
                DBG_ERR(7516, "Unable to find ch:%d to be destroyed.\n", VeChn);
        }

        s32Ret = MHAL_VENC_DestroyInstance(pstChnRes);
        if (s32Ret != MI_SUCCESS)
        {
            DBG_ERR(7522, "Unable to destroy ch%d instance %X\n", VeChn, s32Ret);
            goto exit_unlock;
        }

        if (pstChnRes->pu8UserData)
            CamOsMemRelease(pstChnRes->pu8UserData);
        pstChnRes->u32UserDataLen = 0;
        if (pstChnRes->pu8VatData)
            CamOsMemRelease(pstChnRes->pu8VatData);
        pstChnRes->u32VatDataLen = 0;
        _MI_VENC_FreeCustMaps(pstChnRes);
        _MI_VENC_FreeChnMemory(pstChnRes);
        _MI_VENC_FreeRingPool(pstChnRes);
        _MI_VENC_ResetChnRes(pstChnRes);

        CamOsTsemUp(&pstChnRes->semLock);
        DBG_EXIT(7538, "");
        return s32Ret;
    }
    else
    {
        DBG_EXIT_ERR(7542, "Unable to stop %X\n", s32Ret);
        return MI_ERR_VENC_CHN_NOT_STOPPED;
    }
exit_unlock:
    DBG_EXIT_ERR(7545, "Unable to stop %X\n", s32Ret);
    CamOsTsemUp(&pstChnRes->semLock);
    return MI_ERR_VENC_CHN_NOT_STOPPED;
}

/* the program is gone and gives nothing back any more */
void MI_VENC_IMPL_AbandonChn(MI_VENC_CHN VeChn)
{
    MI_VENC_ChnRes_t *pstChnRes = _MI_VENC_GetChnResHandle(VeChn);

    if (pstChnRes)
    {
        CamOsAtomicSet(&pstChnRes->StreamRefCnt, 0);
    }
}

/* never waits; with bForce only a picture the encoder still works on keeps the channel */
MI_S32 MI_VENC_IMPL_DestroyAbandonedChn(MI_VENC_CHN VeChn, MI_BOOL bForce)
{
    MI_VENC_ChnRes_t *pstChnRes = _MI_VENC_GetChnResHandle(VeChn);
    MI_S32 s32Ret;

    if (!pstChnRes || !pstChnRes->bCreate)
    {
        return MI_SUCCESS;
    }

    pstChnRes->bForceStop = bForce;
    s32Ret = MI_VENC_IMPL_StopRecvPic(VeChn);
    pstChnRes->bForceStop = FALSE;
    if (s32Ret == MI_SUCCESS)
    {
        s32Ret = MI_VENC_IMPL_DestroyChn(VeChn);
    }
    return s32Ret;
}

static void _MI_VENC_DropRecords(MI_SYS_RINGPOOL_HANDLE hRingPoolHandle)
{
    MI_SYS_RingPool_Record_t stRingPoolRecord;

    if (!hRingPoolHandle)
    {
        return;
    }
    while (mi_sys_RingPool_GetHeadRecordTimeout(hRingPoolHandle, &stRingPoolRecord, TRUE, 0) == MI_SUCCESS)
    {
        mi_sys_RingPool_ReleaseHeadRecord(hRingPoolHandle, FALSE);
    }
}

MI_S32 MI_VENC_IMPL_ResetChn(MI_VENC_CHN VeChn)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_VENC_ChnRes_t *pstChnRes;

    if (VeChn < 0 || VeChn >= VENC_MAX_CHN_NUM)
    {
        return MI_ERR_VENC_INVALID_CHNID;
    }

    pstChnRes = _MI_VENC_GetChnResHandle(VeChn);
    if (!pstChnRes || !pstChnRes->bCreate)
    {
        DBG_WRN(6747, "chn%d is not created.\n", VeChn);
        return MI_ERR_VENC_UNEXIST;
    }

    CamOsTsemDown(&pstChnRes->semLock);
    if (pstChnRes->bStart)
    {
        DBG_ERR(6754, "chn%d is started, please stop firstly\n", VeChn);
        s32Ret = MI_ERR_VENC_UNDEFINED;
    }
    else if (CamOsAtomicRead(&pstChnRes->StreamRefCnt) > 0)
    {
        /* the program still reads a picture that would be dropped */
        s32Ret = MI_ERR_VENC_BUSY;
    }
    else
    {
        _MI_VENC_DropRecords(pstChnRes->htmpRingPoolHandle);
        _MI_VENC_DropRecords(pstChnRes->hRingPoolHandle);
        pstChnRes->u32RingBufUnreadCount = 0;
    }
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
    MI_SYS_FrameBufExtraConfig_t stVencInputAlignment;
    MI_U32 i;

    if (VeChn < 0 || VeChn >= VENC_MAX_CHN_NUM)
    {
        return MI_ERR_VENC_CHN_NOT_STARTED;
    }

    pstChnRes = _MI_VENC_GetChnResHandle(VeChn);
    if (!pstChnRes || !pstChnRes->bCreate)
    {
        DBG_WRN(7577, "CH%2d is not created.\n", VeChn);
        return MI_ERR_VENC_UNEXIST;
    }

    CamOsTsemDown(&pstChnRes->semLock);
    if (pstChnRes->bStart == TRUE)
    {
        DBG_WRN(7584, "CH%2d is already started.\n", VeChn);
        CamOsTsemUp(&pstChnRes->semLock);
        return MI_SUCCESS;
    }

    DBG_KMSG(7588, "[%s]Chn %d\n", __FUNCTION__, VeChn);

    if (pstChnRes->bAllocBuffer == TRUE)
    {
        s32Ret = _MI_VENC_SetMhalMaxResolution(pstChnRes, &pstChnRes->stChnAttr);
        if (s32Ret != MI_SUCCESS)
        {
            DBG_ERR(7595, "_MI_VENC_SetMhalMaxResolution failed\n");
            goto exit;
        }

        _MI_VENC_SetRefMemRingMode(pstChnRes, use_ring_ref);

        DBG_INFO(7601, "[%s][%d] alloc buffer\n", __FUNCTION__, 7601);
        s32Ret = _MI_VENC_AllocBuf(pstChnRes);
        if (s32Ret != MI_SUCCESS)
        {
            DBG_ERR(7605, "_MI_VENC_AllocBuf failed\n");
            goto exit;
        }

        s32Ret = _MI_VENC_CreateRingPool(pstChnRes);
        if (s32Ret != MI_SUCCESS)
        {
            DBG_ERR(7612, "_MI_VENC_CreateRingPool failed\n");
            goto free_chn_memory;
        }

        s32Ret = _MI_VENC_ConfigInstance(pstChnRes, &pstChnRes->stChnAttr);
        if (s32Ret != MI_SUCCESS)
        {
            DBG_ERR(7619, "_MI_VENC_ConfigInstance failed\n");
            goto free_ring_pool;
        }

        if (!pstChnRes->stCtx.bByFrame
            && (pstChnRes->stChnAttr.stVeAttr.eType == E_MI_VENC_MODTYPE_H264E
                || pstChnRes->stChnAttr.stVeAttr.eType == E_MI_VENC_MODTYPE_H265E))
        {
            _MI_VENC_EnableSliceIrq(pstChnRes);
        }

        stVencInputAlignment.u16BufHAlignment = pstChnRes->pstDevRes->astAlign[pstChnRes->eDevType].u32AlignBufW;
        stVencInputAlignment.u16BufVAlignment = pstChnRes->pstDevRes->astAlign[pstChnRes->eDevType].u32AlignBufH;
        stVencInputAlignment.u16BufChromaAlignment = 1;
        stVencInputAlignment.bClearPadding = (pstChnRes->stChnAttr.stVeAttr.eType == E_MI_VENC_MODTYPE_JPEGE
                                              && (_eCurrChipIdx == E_MI_SYS_CHIP_IDX_I6 || _eCurrChipIdx == E_MI_SYS_CHIP_IDX_I6B0));
        s32Ret = mi_sys_SetInputPortBufExtConf(pstChnRes->pstDevRes->hMiDev, VeChn, 0, 0, &stVencInputAlignment);
        if (s32Ret != MI_SUCCESS)
        {
            DBG_ERR(7643, "mi_sys_SetInputPortBufExtConf\n");
            goto free_ring_pool;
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
        DBG_ERR(7663, "E_MHAL_VENC_FLUSH_FUNC, err:%d\n", s32Ret);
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
            DBG_ERR(7684, "Please call MI_VENC_SetInputSourceConfig to set input source\n");
            goto exit;
        }

        if (pstChnRes->bBind && pstChnRes->eBindType == E_MI_SYS_BIND_TYPE_HW_RING)
        {
            if (!pstChnRes->u32RingLineCnt)
            {
                DBG_ERR(7694, "ring height is zero\n");
                goto exit;
            }

            u32PicHDivideRingH = *pstChnRes->stCtx.pu32H / pstChnRes->u32RingLineCnt;
            DBG_INFO(7700, "InputSrcBufferMode:%u PicH:%u RingH:%u PicHDivideRingH:%u\n",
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
        DBG_ERR(7717, "E_MHAL_VENC_IDX_STREAM_ON, err:%d\n", s32Ret);
        goto exit;
    }

    for (i = 0; i < ARRAY_SIZE(pstChnRes->astRoiCfg); i++)
    {
        s32Ret = _MI_VENC_SetRoiCfg(pstChnRes, i);
        if (s32Ret != MI_SUCCESS)
        {
            goto exit;
        }
    }

    if (_eCurrChipIdx < E_MI_SYS_CHIP_IDX_I6E && pstChnRes->stChnAttr.stVeAttr.eType == E_MI_VENC_MODTYPE_H265E)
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
            DBG_WRN(7747, "Unable enable input port %X\n", s32Ret);
        }
        else
        {
            s32Ret = mi_sys_EnableChannel(pstChnRes->pstDevRes->hMiDev, VeChn);
            if (s32Ret != MI_SUCCESS)
                DBG_WRN(7761, "Unable enable output Ch%d %X", VeChn, s32Ret);
        }

        if (s32Ret != MI_SUCCESS)
            DBG_WRN(7766, "Unable to enable ports for channel[%d] %X\n", VeChn, s32Ret);
        else
            DBG_INFO(7770, "ports enabled Chn[%d].\n", VeChn);
    }

    if (!pstChnRes->bBind && !_MI_VENC_IsInputRingBufMode(pstChnRes->stInputSourceConfig.eInputSrcBufferMode))
    {
        pstChnRes->bBind = TRUE;
    }

    pstChnRes->bStart = TRUE;
    goto exit;

free_ring_pool:
    _MI_VENC_FreeRingPool(pstChnRes);
free_chn_memory:
    _MI_VENC_FreeChnMemory(pstChnRes);
exit:
    CamOsTsemUp(&pstChnRes->semLock);
    return s32Ret;
}

MI_S32 MI_VENC_IMPL_StopRecvPic(MI_VENC_CHN VeChn)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_VENC_ChnRes_t *pstChnRes = NULL;
    MI_U32 u32CheckTime = 0;
    MI_S32 refCnt;

    if (VeChn < 0 || VeChn >= VENC_MAX_CHN_NUM)
    {
        return MI_ERR_VENC_INVALID_CHNID;
    }

    pstChnRes = _MI_VENC_GetChnResHandle(VeChn);
    if (!pstChnRes || !pstChnRes->bCreate)
    {
        DBG_WRN(7812, "CH%2d is not created.\n", VeChn);
        return MI_ERR_VENC_UNEXIST;
    }

    if (!pstChnRes->bStart)
    {
        return MI_SUCCESS;
    }

    if (pstChnRes->pstDevRes && pstChnRes->pstDevRes->hMiDev)
    {
        s32Ret = mi_sys_DisableChannel(pstChnRes->pstDevRes->hMiDev, VeChn);
        if (s32Ret != MI_SUCCESS)
        {
            DBG_WRN(7827, "Unable disable channel[%d] %X\n", VeChn, s32Ret);
        }

        s32Ret = mi_sys_DisableInputPort(pstChnRes->pstDevRes->hMiDev, VeChn, 0, 0);
        if (s32Ret != MI_SUCCESS)
        {
            DBG_WRN(7832, "Unable disable input port %X\n", s32Ret);
        }

check_again:
        while (1)
        {
            mi_sys_ChnBufInfo_t stChnBufInfo;

            s32Ret = mi_sys_GetChnBufInfo(pstChnRes->pstDevRes->hMiDev, VeChn, 0, &stChnBufInfo);
            if (s32Ret != MI_SUCCESS)
            {
                DBG_ERR(7851, "Unable to get ChnBufInfo(stChnBufInfo)\n");
                return MI_ERR_VENC_NOTREADY;
            }

            DBG_INFO(7856, "au16InputPortBindConnectBufPendingCnt[%u] au16InputPortBufHoldByDrv[%u] au16InputPortUserBufPendingCnt[%u]\n",
                     stChnBufInfo.au16InputPortBindConnectBufPendingCnt[0], stChnBufInfo.au16InputPortBufHoldByDrv[0],
                     stChnBufInfo.au16InputPortUserBufPendingCnt[0]);
            refCnt = CamOsAtomicRead(&pstChnRes->StreamRefCnt);
            if (refCnt <= 0)
            {
                if (stChnBufInfo.au16InputPortBindConnectBufPendingCnt[0] + stChnBufInfo.au16InputPortBufHoldByDrv[0]
                            + stChnBufInfo.au16InputPortUserBufPendingCnt[0] == 0
                    && pstChnRes->u32InFrameCnt == pstChnRes->u32DoneCnt)
                {
                    break;
                }
            }
            else
            {
                DBG_INFO(7870, "Chn %d working: %d, lock: %d, hold: %d refCnt:%d\n", pstChnRes->u32ChnId,
                         stChnBufInfo.au16InputPortBindConnectBufPendingCnt[0],
                         stChnBufInfo.au16InputPortUserBufPendingCnt[0], stChnBufInfo.au16InputPortBufHoldByDrv[0],
                         refCnt);
            }

            if (pstChnRes->bForceStop)
            {
                break;
            }
            if (!_stModRes.bQuit)
            {
                return MI_ERR_VENC_BUSY;
            }

            u32CheckTime += 100;
            CamOsMsSleep(100);
            if (u32CheckTime >= 1000)
            {
                break;
            }
        }

        if (u32CheckTime >= 1000)
        {
            DBG_WRN(7884, "buffer locked, refCnt:%d\n", refCnt);
        }
    }

    CamOsTsemDown(&pstChnRes->semLock);
    if (pstChnRes->u32InFrameCnt != pstChnRes->u32DoneCnt)
    {
        CamOsTsemUp(&pstChnRes->semLock);
        if (pstChnRes->bForceStop || u32CheckTime >= 1000)
        {
            return MI_ERR_VENC_BUSY;
        }
        goto check_again;
    }

    {
        MHAL_VENC_ParamInt_t stDummy;

        MHAL_VENC_INIT_PARAM(MHAL_VENC_ParamInt_t, stDummy, 1);
        s32Ret = MHAL_VENC_SetParam(pstChnRes, E_MHAL_VENC_IDX_STREAM_OFF, &stDummy);
    }
    if (s32Ret != MI_SUCCESS)
    {
        DBG_ERR(7897, "E_MHAL_VENC_IDX_STREAM_OFF\n");
    }
    else
    {
        DBG_INFO(7902, "ports disabled Chn[%d]\n", VeChn);
        pstChnRes->pstDevRes->u32RingChnBitmap &= ~(1 << VeChn);
        pstChnRes->bStart = FALSE;
    }
    CamOsTsemUp(&pstChnRes->semLock);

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
        DBG_WRN(7927, "CH%2d is not created.\n", VeChn);
        return MI_ERR_VENC_UNEXIST;
    }

    CamOsTsemDown(&pstChnRes->semLock);

    if (!pstChnRes->hRingPoolHandle)
    {
        CamOsTsemUp(&pstChnRes->semLock);
        DBG_ERR(7935, "pstChnRes->hRingPoolHandle == NULL\n");
        return MI_ERR_VENC_NOTREADY;
    }

    s32Ret = mi_sys_GetChnBufInfo(pstChnRes->pstDevRes->hMiDev, VeChn, 0, &stChnBufInfo);
    if (s32Ret != MI_SUCCESS)
    {
        DBG_ERR(7942, "Unable to get ChnBufInfo(stChnBufInfo)\n");
        CamOsTsemUp(&pstChnRes->semLock);
        return MI_ERR_VENC_NOTREADY;
    }

    pstStat->u32LeftStreamFrames = pstChnRes->u32RingBufUnreadCount;

    pstStat->u32LeftPics = stChnBufInfo.au16InputPortBufHoldByDrv[0];

    mi_sys_Ringpool_GetHeadRecordTotalNum(pstChnRes->hRingPoolHandle, FALSE, &pstStat->u32CurPacks);
    if (!pstStat->u32CurPacks && pstChnRes->htmpRingPoolHandle)
        mi_sys_Ringpool_GetHeadRecordTotalNum(pstChnRes->htmpRingPoolHandle, FALSE, &pstStat->u32CurPacks);

    MI_VENC_PRINT_LV(pstChnRes->stDbgFsChnInfo.s32DbgLevelGetStream > 1, 7961, "chn%u u32CurPacks%u\n", pstChnRes->u32ChnId, pstStat->u32CurPacks);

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

    return s32Ret;
}

MI_S32 MI_VENC_IMPL_SetChnAttr(MI_VENC_CHN VeChn, MI_VENC_ChnAttr_t *pstAttr)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_VENC_ChnRes_t *pstChnRes = NULL;
    MI_VENC_Attr_t stTmpAttr;
    MI_VENC_RcAttr_t stRcAttr;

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
        DBG_WRN(7995, "CH%2d is not created.\n", VeChn);
        return MI_ERR_VENC_UNEXIST;
    }

    CamOsTsemDown(&pstChnRes->semLock);

    s32Ret = _MI_VENC_ValidateResolution(pstAttr, pstChnRes->pstDevRes);
    if (s32Ret != MI_SUCCESS)
    {
        DBG_ERR(8003, "Invalid Video resolution\n");
        CamOsTsemUp(&pstChnRes->semLock);
        return s32Ret;
    }

    stTmpAttr = pstAttr->stVeAttr;
    if (memcmp(&stTmpAttr, &pstChnRes->stChnAttr.stVeAttr, sizeof(MI_VENC_Attr_t)))
    {
        switch (pstAttr->stVeAttr.eType)
        {
            case E_MI_VENC_MODTYPE_H264E:
            case E_MI_VENC_MODTYPE_H265E:
                stTmpAttr.stAttrH264e.u32PicWidth = pstChnRes->stChnAttr.stVeAttr.stAttrH264e.u32PicWidth;
                stTmpAttr.stAttrH264e.u32PicHeight = pstChnRes->stChnAttr.stVeAttr.stAttrH264e.u32PicHeight;
                stTmpAttr.stAttrH264e.u32Profile = pstChnRes->stChnAttr.stVeAttr.stAttrH264e.u32Profile;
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
            DBG_ERR(8035, "stVeAttr allows only PicWidth/PicHeight/Profile change\n");
            CamOsTsemUp(&pstChnRes->semLock);
            return MI_ERR_VENC_ILLEGAL_PARAM;
        }

        pstChnRes->bSetVeAttr = TRUE;
        pstChnRes->bSetConfig = TRUE;
    }
    else
    {
                pstChnRes->bSetVeAttr = FALSE;
    }

    stRcAttr = pstAttr->stRcAttr;
    if (memcmp(&stRcAttr, &pstChnRes->stChnAttr.stRcAttr, sizeof(MI_VENC_RcAttr_t)))
    {
        pstChnRes->bSetRcAttr = TRUE;
    }
    else
    {
        pstChnRes->bSetRcAttr = FALSE;
    }

    _MI_VENC_VerifyFps(pstAttr);

    memcpy(&pstChnRes->stChnAttr, pstAttr, sizeof(MI_VENC_ChnAttr_t));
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
        DBG_WRN(8083, "CH%2d is not created.\n", VeChn);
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
        DBG_WRN(8106, "CH%2d is not created.\n", VeChn);
        return MI_ERR_VENC_UNEXIST;
    }

    CamOsTsemDown(&pstChnRes->semLock);
    MI_VENC_BUG_ON(8118, pstStream == NULL);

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
            DBG_ERR(8134, "Unknown channel module type %d\n",
                    pstChnRes->stChnAttr.stVeAttr.eType);
            CamOsTsemUp(&pstChnRes->semLock);
            return MI_ERR_VENC_NOT_CONFIG;
    }

    CamOsAtomicIncReturn(&pstChnRes->StreamRefCnt);
    MI_VENC_PRINT_LV(pstChnRes->stDbgFsChnInfo.s32DbgLevelGetStream > 1, 8141, "chn%u StreamRefCnt%u\n", pstChnRes->u32ChnId, CamOsAtomicRead(&pstChnRes->StreamRefCnt));

    pstChnRes->u32GetStreamCnt++;

    CamOsTsemUp(&pstChnRes->semLock);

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
        DBG_WRN(8170, "CH%2d is not created.\n", VeChn);
        return MI_ERR_VENC_UNEXIST;
    }

    CamOsTsemDown(&pstChnRes->semLock);
    MI_VENC_BUG_ON(8175, pstStream == NULL);

    refCnt = CamOsAtomicRead(&pstChnRes->StreamRefCnt);
    if (refCnt == 0)
    {
        DBG_WRN(8179, "pstRingPoolInfo->refCnt:%d\n", refCnt);
        CamOsTsemUp(&pstChnRes->semLock);
        return MI_ERR_VENC_NOBUF;
    }

    CamOsAtomicDecReturn(&pstChnRes->StreamRefCnt);

    if (!pstChnRes->hRingPoolHandle)
        pstChnRes->u32RingBufUnreadCount = 0;
    else if (!pstChnRes->bNextFreehtmpRingPoolHandle)
        mi_sys_Ringpool_GetRecordTotalNum(pstChnRes->hRingPoolHandle, FALSE, &pstChnRes->u32RingBufUnreadCount);
    else
        mi_sys_Ringpool_GetRecordTotalNum(pstChnRes->htmpRingPoolHandle, FALSE, &pstChnRes->u32RingBufUnreadCount);

    if (!pstChnRes->u32RingBufUnreadCount && pstChnRes->htmpRingPoolHandle && pstChnRes->bNextFreehtmpRingPoolHandle)
    {
        MI_VENC_BUG_ON(8200, mi_sys_RingPool_Destroy(E_MI_MODULE_ID_VENC, pstChnRes->pstDevRes->u32DevId , pstChnRes->u32ChnId,pstChnRes->htmpRingPoolHandle));
        CamOsTsemDown(&pstChnRes->stPollSemlock);
        pstChnRes->bNextFreehtmpRingPoolHandle = FALSE;
        pstChnRes->htmpRingPoolHandle = NULL;
        CamOsTsemUp(&pstChnRes->stPollSemlock);
    }

    pstChnRes->u32RlsStreamCnt++;

    CamOsTsemUp(&pstChnRes->semLock);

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
        DBG_WRN(8231, "CH%2d is not created.\n", VeChn);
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
            DBG_ERR(8247, "kmalloc fail\n");
            CamOsTsemUp(&pstChnRes->semLock);
            return MI_ERR_VENC_NOBUF;
        }
    }

    CamOsCopyFromUpperLayer(pstChnRes->pu8UserData, pu8Data, u32Len);
    pstChnRes->u32UserDataLen = u32Len;

    CamOsTsemUp(&pstChnRes->semLock);
    return s32Ret;
}

MI_S32 MI_VENC_IMPL_SetMaxStreamCnt(MI_VENC_CHN VeChn, MI_U32 u32MaxStrmCnt)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_VENC_ChnRes_t *pstChnRes = NULL;

    if (!u32MaxStrmCnt)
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
        DBG_WRN(8269, "CH%2d is not created.\n", VeChn);
        return MI_ERR_VENC_UNEXIST;
    }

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
        DBG_WRN(8294, "CH%2d is not created.\n", VeChn);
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
        DBG_WRN(8316, "CH%2d is not created.\n", VeChn);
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
    {
        MI_SYS_RingPool_Record_t stRingPoolRecord;

        while (mi_sys_RingPool_GetHeadRecordTimeout(pstChnRes->hRingPoolHandle, &stRingPoolRecord, TRUE, 0) == MI_SUCCESS)
        {
            mi_sys_RingPool_ReleaseHeadRecord(pstChnRes->hRingPoolHandle, FALSE);
        }
    }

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
        DBG_WRN(8361, "CH%2d is not created.\n", VeChn);
        return MI_ERR_VENC_UNEXIST;
    }

    CamOsTsemDown(&pstChnRes->semLock);
    pstChnRes->bEnableIdr = bEnableIdr;
    pstChnRes->bRequestEnableIdr = TRUE;
    CamOsTsemUp(&pstChnRes->semLock);

    return s32Ret;
}

inline MI_S32 MI_VENC_IMPL_SetH264IdrPicId(MI_VENC_CHN VeChn, MI_VENC_H264IdrPicIdCfg_t *pstH264eIdrPicIdCfg)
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
        DBG_WRN(8393, "CH%2d is not created.\n", VeChn);
        return MI_ERR_VENC_UNEXIST;
    }

    CamOsTsemDown(&pstChnRes->stPollSemlock);
    if (!pstChnRes->pstPollFile)
    {
        MI_COMMON_CreatePoll(&pstChnRes->pstPollFile, _MI_VENC_IMPL_PollFdState, _MI_VENC_IMPL_ReleaseFd);
        if (!pstChnRes->pstPollFile)
        {
            CamOsTsemUp(&pstChnRes->stPollSemlock);
            return MI_ERR_VENC_NOMEM;
        }
        pstChnRes->pstPollFile->private = pstChnRes;
    }
    *pPrivate = pstChnRes->pstPollFile;

    CamOsTsemUp(&pstChnRes->stPollSemlock);

    return s32Ret;
}

MI_S32 noinline MI_VENC_IMPL_PutPollData(MI_VENC_CHN VeChn)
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
        DBG_WRN(8421, "CH%2d is not created.\n", VeChn);
        return MI_ERR_VENC_UNEXIST;
    }

    MI_COMMON_PollDetach(&pstChnRes->pstPollFile);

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
        DBG_WRN(8452, "CH%2d is not created.\n", VeChn);
        return MI_ERR_VENC_UNEXIST;
    }

    CamOsTsemDown(&pstChnRes->semLock);
    if (!pstChnRes->bNextFreehtmpRingPoolHandle)
        *pHandle = (MI_HANDLE)pstChnRes->hRingPoolHandle;
    else
        *pHandle = (MI_HANDLE)pstChnRes->htmpRingPoolHandle;

    if (!*pHandle)
    {
        DBG_ERR(8462, "ring pool handle is NULL\n");
        CamOsTsemUp(&pstChnRes->semLock);
        return MI_ERR_VENC_NULL_PTR;
    }
    CamOsTsemUp(&pstChnRes->semLock);

    return s32Ret;
}

/* the handle comes from the caller: only the ring of a created channel may go to mi_sys */
MI_BOOL MI_VENC_IMPL_IsRingPoolHandle(MI_HANDLE hHandle)
{
    MI_VENC_ChnRes_t *pstChnRes;
    MI_U32 i;

    for (i = 0; i < VENC_MAX_CHN_NUM; i++)
    {
        pstChnRes = _MI_VENC_GetChnResHandle(i);
        if (hHandle && pstChnRes && pstChnRes->bCreate
            && (hHandle == (MI_HANDLE)pstChnRes->hRingPoolHandle || hHandle == (MI_HANDLE)pstChnRes->htmpRingPoolHandle))
        {
            return TRUE;
        }
    }

    return FALSE;
}

MI_S32 MI_VENC_IMPL_SetRoiCfg(MI_VENC_CHN VeChn, MI_VENC_RoiCfg_t *pstVencRoiCfg)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_VENC_ChnRes_t *pstChnRes = NULL;
    MHAL_VENC_RoiCfg_t *pstMhalRoi = NULL;
    MI_PHY phyAddr = 0;
    char BufName[20] = {0};
    MI_VENC_ChnAttr_t *pstAttr;
    MHAL_VENC_CustomerMapBuf_t stCustomerMapBuf;
    MI_VENC_RuntimeRes_t stRuntimeRes;
    MI_U32 u32MaxWidth;
    MI_U32 u32MaxHeight;
    MI_U32 u32MaxSize;

    if (VeChn < 0 || VeChn >= VENC_MAX_CHN_NUM)
    {
        return MI_ERR_VENC_INVALID_CHNID;
    }

    pstChnRes = _MI_VENC_GetChnResHandle(VeChn);
    if (!pstChnRes || !pstChnRes->bCreate)
    {
        DBG_WRN(8493, "CH%2d is not created.\n", VeChn);
        return MI_ERR_VENC_UNEXIST;
    }

    CamOsTsemDown(&pstChnRes->semLock);

    if (pstVencRoiCfg->u32Index >= ARRAY_SIZE(pstChnRes->astRoiCfg))
    {
        CamOsTsemUp(&pstChnRes->semLock);
        return MI_ERR_VENC_ILLEGAL_PARAM;
    }

    if (!pstChnRes->stCustMap[0].phyAddr)
    {
        MI_COMMON_Print("ROI Set MEM\n");
        pstAttr = &pstChnRes->stChnAttr;
        switch (pstAttr->stVeAttr.eType)
        {
            case E_MI_VENC_MODTYPE_H264E:
                u32MaxWidth = pstAttr->stVeAttr.stAttrH264e.u32MaxPicWidth;
                u32MaxHeight = pstAttr->stVeAttr.stAttrH264e.u32MaxPicHeight;
                u32MaxSize = ((u32MaxWidth + 15) >> 4) * ((u32MaxHeight + 15) >> 4);
                MI_COMMON_Print("H264E u32MaxWidth %d u32MaxHeight %d u32MaxSize %d \n", u32MaxWidth, u32MaxHeight, u32MaxSize);
                break;
            case E_MI_VENC_MODTYPE_H265E:
                u32MaxWidth = pstAttr->stVeAttr.stAttrH265e.u32MaxPicWidth;
                u32MaxHeight = pstAttr->stVeAttr.stAttrH265e.u32MaxPicHeight;
                u32MaxSize = ((u32MaxWidth + 63) >> 6) * ((u32MaxHeight + 63) >> 6) * 4;
                MI_COMMON_Print("H265E u32MaxWidth %d u32MaxHeight %d u32MaxSize %d \n", u32MaxWidth, u32MaxHeight, u32MaxSize);
                break;
            default:
                CamOsTsemUp(&pstChnRes->semLock);
                DBG_ERR(8530, "Only H.264/H.265 are supported.\n");
                return MI_ERR_VENC_ILLEGAL_PARAM;
        }

        sprintf(BufName, "Chn %d id %d", VeChn, 0);
        s32Ret = mi_sys_PrivateDevChnHeapAlloc(E_MI_MODULE_ID_VENC, pstChnRes->pstDevRes->u32DevId, VeChn, BufName, u32MaxSize, &phyAddr, FALSE);
        if (s32Ret == MI_SUCCESS)
        {
            pstChnRes->stCustMap[0].phyAddr = phyAddr;
            pstChnRes->stCustMap[0].pVirAddr = mi_sys_Vmap(phyAddr, u32MaxSize, FALSE);
            pstChnRes->stCustMap[0].bAvailable = TRUE;
            pstChnRes->stCustMap[0].u32RefCnt = 0;
            MI_COMMON_Print("phyAdd %llu pVirAddrAdd %p \n", pstChnRes->stCustMap[0].phyAddr, pstChnRes->stCustMap[0].pVirAddr);
        }
        else
        {
            DBG_ERR(8546, "mi_sys_PrivateDevChnHeapAlloc error\n");
            CamOsTsemUp(&pstChnRes->semLock);
            return s32Ret;
        }
    }

    pstChnRes->stCustMap[0].bAvailable = TRUE;
    MHAL_VENC_INIT_PARAM(MHAL_VENC_CustomerMapBuf_t, stCustomerMapBuf, 1);
    CamOsTsemUp(&pstChnRes->semLock);
    s32Ret = MI_VENC_IMPL_GetRuntimeRes(VeChn, &stRuntimeRes);
    CamOsTsemDown(&pstChnRes->semLock);
    if (s32Ret != MI_SUCCESS)
    {
        DBG_ERR(8560, "MI_VENC_IMPL_GetRuntimeRess error\n");
        CamOsTsemUp(&pstChnRes->semLock);
        return s32Ret;
    }

    stCustomerMapBuf.tCustomerMap.u64phyAddress = pstChnRes->stCustMap[0].phyAddr;
    stCustomerMapBuf.tCustomerMap.pVirtualAddress = pstChnRes->stCustMap[0].pVirAddr;
    stCustomerMapBuf.tCustomerMap.u32Size = stRuntimeRes.u32Size;

    if (pstChnRes->u32DoneCnt != pstChnRes->u32InFrameCnt)
    {
        CamOsTsemUp(&pstChnRes->semLock);
        MI_VENC_TCOND_WAIT(&pstChnRes->CustMapWaitqueue, pstChnRes->u32DoneCnt == pstChnRes->u32InFrameCnt, 100);
        CamOsTsemDown(&pstChnRes->semLock);
    }

    if (pstChnRes->u32DoneCnt == pstChnRes->u32InFrameCnt)
    {
        s32Ret = MHAL_VENC_SetParam(pstChnRes, E_MHAL_VENC_CUSTOMER_MAP_BUF, &stCustomerMapBuf);
        if (s32Ret == MI_SUCCESS)
        {
            pstChnRes->stCustMap[0].u32FailCnt = 0;
        }
        else
        {
            DBG_ERR(8580, "MHAL_VENC_SetParam error\n");
            CamOsTsemUp(&pstChnRes->semLock);
            return s32Ret;
        }
    }
    else
    {
        pstChnRes->stCustMap[0].u32FailCnt++;
        DBG_ERR(8589, "time out RefCnt %d FailCnt %d \n", pstChnRes->stCustMap[0].u32RefCnt, pstChnRes->stCustMap[0].u32FailCnt);
    }

    if (pstVencRoiCfg->stRect.u32Left > stRuntimeRes.u32Width)
    {
        DBG_ERR(8595, "Left point > max %u \n", stRuntimeRes.u32Width);
        CamOsTsemUp(&pstChnRes->semLock);
        return MI_ERR_VENC_ILLEGAL_PARAM;
    }
    if (pstVencRoiCfg->stRect.u32Top > stRuntimeRes.u32Height)
    {
        DBG_ERR(8601, "u32Top point > max %u \n", stRuntimeRes.u32Height);
        CamOsTsemUp(&pstChnRes->semLock);
        return MI_ERR_VENC_ILLEGAL_PARAM;
    }
    if (pstVencRoiCfg->stRect.u32Left + pstVencRoiCfg->stRect.u32Width > stRuntimeRes.u32Width)
    {
        DBG_ERR(8607, " Left + Width > max %u \n", stRuntimeRes.u32Width);
        CamOsTsemUp(&pstChnRes->semLock);
        return MI_ERR_VENC_ILLEGAL_PARAM;
    }
    if (pstVencRoiCfg->stRect.u32Top + pstVencRoiCfg->stRect.u32Height > stRuntimeRes.u32Height)
    {
        DBG_ERR(8613, "Top +  Height > max %u \n", stRuntimeRes.u32Height);
        CamOsTsemUp(&pstChnRes->semLock);
        return MI_ERR_VENC_ILLEGAL_PARAM;
    }

    if (pstChnRes->stChnAttr.stVeAttr.eType == E_MI_VENC_MODTYPE_H264E)
    {
        if ((pstVencRoiCfg->stRect.u32Top & 0xF) && (pstVencRoiCfg->stRect.u32Left & 0xF)
            && (pstVencRoiCfg->stRect.u32Width & 0xF) && (pstVencRoiCfg->stRect.u32Height & 0xF))
        {
            DBG_ERR(8625, "All members in H.264 ROI RECT must be 16-aligned\n");
            CamOsTsemUp(&pstChnRes->semLock);
            return MI_ERR_VENC_ILLEGAL_PARAM;
        }
    }
    else if (pstChnRes->stChnAttr.stVeAttr.eType == E_MI_VENC_MODTYPE_H265E)
    {
        if ((pstVencRoiCfg->stRect.u32Top & 0x1F) && (pstVencRoiCfg->stRect.u32Left & 0x1F)
            && (pstVencRoiCfg->stRect.u32Width & 0x1F) && (pstVencRoiCfg->stRect.u32Height & 0x1F))
        {
            DBG_ERR(8637, "All members in H.265 ROI RECT must be 32-aligned\n");
            CamOsTsemUp(&pstChnRes->semLock);
            return MI_ERR_VENC_ILLEGAL_PARAM;
        }
    }
    else
    {
        CamOsTsemUp(&pstChnRes->semLock);
        return MI_ERR_VENC_NOT_SUPPORT;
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

    if (pstChnRes->bStart)
    {
        s32Ret = _MI_VENC_SetRoiCfg(pstChnRes, pstVencRoiCfg->u32Index);
    }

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
        DBG_WRN(8688, "CH%2d is not created.\n", VeChn);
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
            DBG_ERR(8714, "Get Param err 0x%X.\n", s32Ret);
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
        DBG_WRN(8763, "CH%2d is not created.\n", VeChn);
        return MI_ERR_VENC_UNEXIST;
    }

    CamOsTsemDown(&pstChnRes->semLock);

    s32Ret = _MI_VENC_GetRoiCfg(pstChnRes, E_MHAL_VENC_ROI_MODE_BGFPS, &stVencRoiCfg);
    if (s32Ret != MI_SUCCESS)
    {
        DBG_ERR(8770, "Unable to get RoiCfg %X\n", s32Ret);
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
        DBG_ERR(8790, "Only H.264/H.265 are supported.\n");
        CamOsTsemUp(&pstChnRes->semLock);
        return MI_ERR_VENC_NOT_PERM;
    }

    stVencRoiCfg.RoiBgCtl.u32SrcFrmRate = pstRoiBgFrmRate->s32SrcFrmRate;
    stVencRoiCfg.RoiBgCtl.u32DstFrmRate = pstRoiBgFrmRate->s32DstFrmRate;
    s32Ret = MHAL_VENC_SetParam(pstChnRes, eMhalIndex, &stVencRoiCfg);
    if (s32Ret != MI_SUCCESS)
    {
        DBG_ERR(8799, "Set Param err 0x%X.\n", s32Ret);
        s32Ret = MI_ERR_VENC_UNDEFINED;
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
        DBG_WRN(8826, "CH%2d is not created.\n", VeChn);
        return MI_ERR_VENC_UNEXIST;
    }

    CamOsTsemDown(&pstChnRes->semLock);

    s32Ret = _MI_VENC_GetRoiCfg(pstChnRes, E_MHAL_VENC_ROI_MODE_BGFPS, &stVencRoiCfg);
    if (s32Ret != MI_SUCCESS)
    {
        DBG_ERR(8833, "Unable to get RoiCfg %X\n", s32Ret);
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
        DBG_WRN(8858, "CH%2d is not created.\n", VeChn);
        return MI_ERR_VENC_UNEXIST;
    }

    CamOsTsemDown(&pstChnRes->semLock);

    MHAL_VENC_INIT_PARAM(MHAL_VENC_ParamSplit_t, stH264ParamSplit, 2);
    stH264ParamSplit.bSplitEnable = pstSliceSplit->bSplitEnable;
    stH264ParamSplit.u32SliceRowCount = pstSliceSplit->u32SliceRowCount;
    stH264ParamSplit.bSliceIrqEnable = !pstChnRes->stCtx.bByFrame;
    s32Ret = MHAL_VENC_SetParam(pstChnRes, E_MHAL_VENC_264_I_SPLIT_CTL, &stH264ParamSplit);
    if (s32Ret != MI_SUCCESS)
    {
        DBG_ERR(8872, "Set Param err 0x%X.\n", s32Ret);
        CamOsTsemUp(&pstChnRes->semLock);
        return MI_ERR_VENC_UNDEFINED;
    }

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
        DBG_WRN(8899, "CH%2d is not created.\n", VeChn);
        return MI_ERR_VENC_UNEXIST;
    }

    CamOsTsemDown(&pstChnRes->semLock);

    MHAL_VENC_INIT_PARAM(MHAL_VENC_ParamSplit_t, stH264ParamSplit, 2);
    s32Ret = MHAL_VENC_GetParam(pstChnRes, E_MHAL_VENC_264_I_SPLIT_CTL, &stH264ParamSplit);
    if (s32Ret != MI_SUCCESS)
    {
        DBG_ERR(8908, "Get Param err 0x%X.\n", s32Ret);
        CamOsTsemUp(&pstChnRes->semLock);
        return MI_ERR_VENC_UNDEFINED;
    }
    pstSliceSplit->bSplitEnable = stH264ParamSplit.bSplitEnable;
    pstSliceSplit->u32SliceRowCount = stH264ParamSplit.u32SliceRowCount;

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
        DBG_WRN(8934, "CH%2d is not created.\n", VeChn);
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
        DBG_ERR(8955, "Set Param err 0x%X.\n", s32Ret);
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
        DBG_WRN(8982, "CH%2d is not created.\n", VeChn);
        return MI_ERR_VENC_UNEXIST;
    }

    CamOsTsemDown(&pstChnRes->semLock);

    MHAL_VENC_INIT_PARAM(MHAL_VENC_ParamH264InterPred_t, stH264InterPred, 1);
    s32Ret = MHAL_VENC_GetParam(pstChnRes, E_MHAL_VENC_264_INTER_PRED, &stH264InterPred);
    if (s32Ret != MI_SUCCESS)
    {
        DBG_ERR(8991, "Get Param err 0x%X.\n", s32Ret);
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
        DBG_WRN(9025, "CH%2d is not created.\n", VeChn);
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
        DBG_ERR(9043, "Set Param err 0x%X.\n", s32Ret);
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
        DBG_WRN(9070, "CH%2d is not created.\n", VeChn);
        return MI_ERR_VENC_UNEXIST;
    }

    CamOsTsemDown(&pstChnRes->semLock);

    MHAL_VENC_INIT_PARAM(MHAL_VENC_ParamH264IntraPred_t, stH264IntraPred, 1);
    s32Ret = MHAL_VENC_GetParam(pstChnRes, E_MHAL_VENC_264_INTRA_PRED, &stH264IntraPred);
    if (s32Ret != MI_SUCCESS)
    {
        DBG_ERR(9079, "Get Param err 0x%X.\n", s32Ret);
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
        DBG_WRN(9110, "CH%2d is not created.\n", VeChn);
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
        DBG_ERR(9124, "Set Param err 0x%X.\n", s32Ret);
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
        DBG_WRN(9151, "CH%2d is not created.\n", VeChn);
        return MI_ERR_VENC_UNEXIST;
    }

    CamOsTsemDown(&pstChnRes->semLock);
    MHAL_VENC_INIT_PARAM(MHAL_VENC_ParamH264Trans_t, stH264Trans, 1);
    s32Ret = MHAL_VENC_GetParam(pstChnRes, E_MHAL_VENC_264_TRANS, &stH264Trans);
    if (s32Ret != MI_SUCCESS)
    {
        DBG_ERR(9160, "Get Param err 0x%X.\n", s32Ret);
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
        DBG_WRN(9187, "CH%2d is not created.\n", VeChn);
        return MI_ERR_VENC_UNEXIST;
    }

    CamOsTsemDown(&pstChnRes->semLock);
    MHAL_VENC_INIT_PARAM(MHAL_VENC_ParamH264Entropy_t, stH264Entropy, 1);
    stH264Entropy.u32EntropyEncModeI = pstH264EntropyEnc->u32EntropyEncModeI;
    stH264Entropy.u32EntropyEncModeP = pstH264EntropyEnc->u32EntropyEncModeP;
    s32Ret = MHAL_VENC_SetParam(pstChnRes, E_MHAL_VENC_264_ENTROPY, &stH264Entropy);
    if (s32Ret != MI_SUCCESS)
    {
        DBG_ERR(9199, "Set Param err 0x%X.\n", s32Ret);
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
        DBG_WRN(9226, "CH%2d is not created.\n", VeChn);
        return MI_ERR_VENC_UNEXIST;
    }

    CamOsTsemDown(&pstChnRes->semLock);
    MHAL_VENC_INIT_PARAM(MHAL_VENC_ParamH264Entropy_t, stH264Entropy, 1);
    s32Ret = MHAL_VENC_GetParam(pstChnRes, E_MHAL_VENC_264_ENTROPY, &stH264Entropy);
    if (s32Ret != MI_SUCCESS)
    {
        DBG_ERR(9235, "Get Param err 0x%X.\n", s32Ret);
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
        DBG_WRN(9261, "CH%2d is not created.\n", VeChn);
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
        DBG_ERR(9275, "Set Param err 0x%X.\n", s32Ret);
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
        DBG_WRN(9302, "CH%2d is not created.\n", VeChn);
        return MI_ERR_VENC_UNEXIST;
    }

    CamOsTsemDown(&pstChnRes->semLock);
    MHAL_VENC_INIT_PARAM(MHAL_VENC_ParamH264Dblk_t, stH264Dblk, 1);
    s32Ret = MHAL_VENC_GetParam(pstChnRes, E_MHAL_VENC_264_DBLK, &stH264Dblk);
    if (s32Ret != MI_SUCCESS)
    {
        DBG_ERR(9311, "Get Param err 0x%X.\n", s32Ret);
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
        DBG_WRN(9337, "CH%2d is not created.\n", VeChn);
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
        DBG_WRN(9395, "CH%2d is not created.\n", VeChn);
        return MI_ERR_VENC_UNEXIST;
    }

    CamOsTsemDown(&pstChnRes->semLock);
    MHAL_VENC_INIT_PARAM(MHAL_VENC_ParamH264Vui_t, stH264Vui, 2);
    s32Ret = MHAL_VENC_GetParam(pstChnRes, E_MHAL_VENC_264_VUI, &stH264Vui);
    if (s32Ret != MI_SUCCESS)
    {
        DBG_ERR(9404, "Get Param err 0x%X.\n", s32Ret);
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
        DBG_WRN(9447, "CH%2d is not created.\n", VeChn);
        return MI_ERR_VENC_UNEXIST;
    }

    CamOsTsemDown(&pstChnRes->semLock);
    MHAL_VENC_INIT_PARAM(MHAL_VENC_ParamSplit_t, stH265ParamSplit, 2);
    stH265ParamSplit.bSplitEnable = pstSliceSplit->bSplitEnable;
    stH265ParamSplit.u32SliceRowCount = pstSliceSplit->u32SliceRowCount;
    stH265ParamSplit.bSliceIrqEnable = pstChnRes->stCtx.bByFrame ? FALSE : TRUE;
    s32Ret = MHAL_VENC_SetParam(pstChnRes, E_MHAL_VENC_265_I_SPLIT_CTL, &stH265ParamSplit);
    if (s32Ret != MI_SUCCESS)
    {
        DBG_ERR(9461, "Set Param err 0x%X.\n", s32Ret);
        CamOsTsemUp(&pstChnRes->semLock);
        return MI_ERR_VENC_UNDEFINED;
    }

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
        DBG_WRN(9488, "CH%2d is not created.\n", VeChn);
        return MI_ERR_VENC_UNEXIST;
    }

    CamOsTsemDown(&pstChnRes->semLock);
    MHAL_VENC_INIT_PARAM(MHAL_VENC_ParamSplit_t, stH265ParamSplit, 2);
    s32Ret = MHAL_VENC_GetParam(pstChnRes, E_MHAL_VENC_265_I_SPLIT_CTL, &stH265ParamSplit);
    if (s32Ret != MI_SUCCESS)
    {
        DBG_ERR(9497, "Get Param err 0x%X.\n", s32Ret);
        CamOsTsemUp(&pstChnRes->semLock);
        return MI_ERR_VENC_UNDEFINED;
    }
    pstSliceSplit->bSplitEnable = stH265ParamSplit.bSplitEnable;
    pstSliceSplit->u32SliceRowCount = stH265ParamSplit.u32SliceRowCount;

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
        DBG_WRN(9523, "CH%2d is not created.\n", VeChn);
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
        DBG_ERR(9547, "Set Param err 0x%X.\n", s32Ret);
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
        DBG_WRN(9570, "CH%2d is not created.\n", VeChn);
        return MI_ERR_VENC_UNEXIST;
    }

    CamOsTsemDown(&pstChnRes->semLock);
    MHAL_VENC_INIT_PARAM(MHAL_VENC_ParamH265InterPred_t, stH265InterPred, 1);
    s32Ret = MHAL_VENC_GetParam(pstChnRes, E_MHAL_VENC_265_INTER_PRED, &stH265InterPred);
    if (s32Ret != MI_SUCCESS)
    {
        DBG_ERR(9579, "Get Param err 0x%X.\n", s32Ret);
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
        DBG_WRN(9616, "CH%2d is not created.\n", VeChn);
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
        DBG_ERR(9634, "Set Param err 0x%X.\n", s32Ret);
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
        DBG_WRN(9661, "CH%2d is not created.\n", VeChn);
        return MI_ERR_VENC_UNEXIST;
    }

    CamOsTsemDown(&pstChnRes->semLock);
    MHAL_VENC_INIT_PARAM(MHAL_VENC_ParamH265IntraPred_t, stH265IntraPred, 1);
    s32Ret = MHAL_VENC_GetParam(pstChnRes, E_MHAL_VENC_265_INTRA_PRED, &stH265IntraPred);
    if (s32Ret != MI_SUCCESS)
    {
        DBG_ERR(9670, "Get Param err 0x%X.\n", s32Ret);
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
        DBG_WRN(9700, "CH%2d is not created.\n", VeChn);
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
        DBG_ERR(9715, "Set Param err 0x%X.\n", s32Ret);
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
        DBG_WRN(9742, "CH%2d is not created.\n", VeChn);
        return MI_ERR_VENC_UNEXIST;
    }

    CamOsTsemDown(&pstChnRes->semLock);
    MHAL_VENC_INIT_PARAM(MHAL_VENC_ParamH265Trans_t, stH265Trans, 1);
    s32Ret = MHAL_VENC_GetParam(pstChnRes, E_MHAL_VENC_265_TRANS, &stH265Trans);
    if (s32Ret != MI_SUCCESS)
    {
        DBG_ERR(9751, "Get Param err 0x%X.\n", s32Ret);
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
        DBG_WRN(9778, "CH%2d is not created.\n", VeChn);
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
        DBG_ERR(9792, "Set Param err 0x%X.\n", s32Ret);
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
        DBG_WRN(9819, "CH%2d is not created.\n", VeChn);
        return MI_ERR_VENC_UNEXIST;
    }

    CamOsTsemDown(&pstChnRes->semLock);
    MHAL_VENC_INIT_PARAM(MHAL_VENC_ParamH265Dblk_t, stH265Dblk, 1);
    s32Ret = MHAL_VENC_GetParam(pstChnRes, E_MHAL_VENC_265_DBLK, &stH265Dblk);
    if (s32Ret != MI_SUCCESS)
    {
        DBG_ERR(9828, "Get Param err 0x%X.\n", s32Ret);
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
        DBG_WRN(9854, "CH%2d is not created.\n", VeChn);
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
        DBG_WRN(9911, "CH%2d is not created.\n", VeChn);
        return MI_ERR_VENC_UNEXIST;
    }

    CamOsTsemDown(&pstChnRes->semLock);
    MHAL_VENC_INIT_PARAM(MHAL_VENC_ParamH265Vui_t, stH265Vui, 1);
    s32Ret = MHAL_VENC_GetParam(pstChnRes, E_MHAL_VENC_265_VUI, &stH265Vui);
    if (s32Ret != MI_SUCCESS)
    {
        DBG_ERR(9920, "Get Param err 0x%X.\n", s32Ret);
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
    MI_VENC_ChnRes_t *pstChnRes;
    MHAL_VENC_RcInfo_t stRc;
    int i;

    if (VeChn < 0 || VeChn >= VENC_MAX_CHN_NUM)
        return MI_ERR_VENC_INVALID_CHNID;
    pstChnRes = _MI_VENC_GetChnResHandle(VeChn);
    if (!pstChnRes || !pstChnRes->bCreate)
    {
        DBG_WRN(9964, "CH%2d is not created.\n", VeChn);
        return MI_ERR_VENC_UNEXIST;
    }

    CamOsTsemDown(&pstChnRes->semLock);
    MHAL_VENC_INIT_PARAM(MHAL_VENC_RcInfo_t, stRc, 1);
    s32Ret = MHAL_VENC_GetParam(pstChnRes, E_MHAL_VENC_JPEG_RC, &stRc);
    if (s32Ret != MI_SUCCESS)
    {
        DBG_ERR(9973, "Get Param err 0x%X.\n", s32Ret);
        CamOsTsemUp(&pstChnRes->semLock);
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
        DBG_ERR(9997, "Chn:%d RcMode:%d not support GetJpegParam\n", VeChn, stRc.eRcMode);
        CamOsTsemUp(&pstChnRes->semLock);
        return MI_ERR_VENC_NOT_SUPPORT;
    }

    s32Ret = MHAL_VENC_SetParam(pstChnRes, E_MHAL_VENC_JPEG_RC, &stRc);
    if (s32Ret != MI_SUCCESS)
    {
        DBG_ERR(10004, "Set Param err 0x%X.\n", s32Ret);
        CamOsTsemUp(&pstChnRes->semLock);
        return MI_ERR_VENC_UNDEFINED;
    }
    if (stRc.eRcMode == E_MHAL_VENC_RC_MODE_JPEGFIXQP)
        pstChnRes->stChnAttr.stRcAttr.stAttrMjpegFixQp.u32Qfactor = pstJpegParam->u32Qfactor;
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
        DBG_WRN(10036, "CH%2d is not created.\n", VeChn);
        return MI_ERR_VENC_UNEXIST;
    }

    CamOsTsemDown(&pstChnRes->semLock);
    MHAL_VENC_INIT_PARAM(MHAL_VENC_RcInfo_t, stRc, 1);
    s32Ret = MHAL_VENC_GetParam(pstChnRes, E_MHAL_VENC_JPEG_RC, &stRc);
    if (s32Ret != MI_SUCCESS)
    {
        DBG_ERR(10045, "Get Param err 0x%X.\n", s32Ret);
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
        DBG_WRN(10078, "CH%2d is not created.\n", VeChn);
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
            DBG_WRN(10087, "Chn%d ModType:%d is not support SetRcParam\n", pstChnRes->u32ChnId,
                    pstChnRes->stChnAttr.stVeAttr.eType);
            CamOsTsemUp(&pstChnRes->semLock);
            return MI_ERR_VENC_NOT_SUPPORT;
    }
    switch (pstChnRes->stChnAttr.stRcAttr.eRcMode)
    {
        case E_MI_VENC_RC_MODE_H264CBR:
        case E_MI_VENC_RC_MODE_H264VBR:
        case E_MI_VENC_RC_MODE_H265CBR:
        case E_MI_VENC_RC_MODE_H265VBR:
        case E_MI_VENC_RC_MODE_MJPEGCBR:
            break;
        default:
            DBG_WRN(1882, "Chn%d Rc Mode is not support SetRcParam:%d\n", pstChnRes->u32ChnId,
                    pstChnRes->stChnAttr.stRcAttr.eRcMode);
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
        DBG_WRN(10120, "CH%2d is not created.\n", VeChn);
        return MI_ERR_VENC_UNEXIST;
    }

    CamOsTsemDown(&pstChnRes->semLock);
    if (pstChnRes->stChnAttr.stVeAttr.eType == E_MI_VENC_MODTYPE_H264E)
    {
        eMhalIndex = E_MHAL_VENC_264_RC_ADVANCE;
    }
    else if (pstChnRes->stChnAttr.stVeAttr.eType == E_MI_VENC_MODTYPE_H265E)
    {
        eMhalIndex = E_MHAL_VENC_265_RC_ADVANCE;
    }
    else if (pstChnRes->stChnAttr.stVeAttr.eType == E_MI_VENC_MODTYPE_JPEGE)
    {
        eMhalIndex = E_MHAL_VENC_JPEG_RC;
    }
    else
    {
        DBG_WRN(10139, "Chn%d ModType:%d is not support GetRcParam\n", pstChnRes->u32ChnId,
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
            DBG_ERR(10151, "Get Param err 0x%X.\n", s32Ret);
            CamOsTsemUp(&pstChnRes->semLock);
            return MI_ERR_VENC_UNDEFINED;
        }
        pstRcParam->stParamMjpegCbr.u32MaxQfactor = stRcInfo.stAttrMJPGCbr.u32MaxQfactor;
        pstRcParam->stParamMjpegCbr.u32MinQfactor = stRcInfo.stAttrMJPGCbr.u32MinQfactor;
    }
    else
    {
        if (pstChnRes->stChnAttr.stRcAttr.eRcMode == E_MI_VENC_RC_MODE_H264CBR)
        {
            stParamRcInfo.eRcMode = E_MHAL_VENC_RC_PARAM_H264CBR;
        }
        else if (pstChnRes->stChnAttr.stRcAttr.eRcMode == E_MI_VENC_RC_MODE_H264VBR)
        {
            stParamRcInfo.eRcMode = E_MHAL_VENC_RC_PARAM_H264VBR;
        }
        else if (pstChnRes->stChnAttr.stRcAttr.eRcMode == E_MI_VENC_RC_MODE_H265CBR)
        {
            stParamRcInfo.eRcMode = E_MHAL_VENC_RC_PARAM_H265CBR;
        }
        else if (pstChnRes->stChnAttr.stRcAttr.eRcMode == E_MI_VENC_RC_MODE_H265VBR)
        {
            stParamRcInfo.eRcMode = E_MHAL_VENC_RC_PARAM_H265VBR;
        }
        else
        {
            DBG_WRN(10171, "Chn%d RcMode:%d is not support GetRcParam\n", pstChnRes->u32ChnId,
                    pstChnRes->stChnAttr.stRcAttr.eRcMode);
            CamOsTsemUp(&pstChnRes->semLock);
            return MI_ERR_VENC_NOT_SUPPORT;
        }

        s32Ret = MHAL_VENC_GetParam(pstChnRes, eMhalIndex, &stParamRcInfo);
        if (s32Ret != MI_SUCCESS)
        {
            DBG_ERR(10179, "Get Param err 0x%X.\n", s32Ret);
            CamOsTsemUp(&pstChnRes->semLock);
            return MI_ERR_VENC_UNDEFINED;
        }

        if (pstChnRes->stChnAttr.stRcAttr.eRcMode == E_MI_VENC_RC_MODE_H264CBR)
        {
            pstRcParam->stParamH264Cbr.u32MaxQp = stParamRcInfo.stParamH264Cbr.u32MaxQp;
            pstRcParam->stParamH264Cbr.u32MinQp = stParamRcInfo.stParamH264Cbr.u32MinQp;
            pstRcParam->stParamH264Cbr.s32IPQPDelta = stParamRcInfo.stParamH264Cbr.s32IPQPDelta;
            pstRcParam->stParamH264Cbr.u32MaxIQp = stParamRcInfo.stParamH264Cbr.u32MaxIQp;
            pstRcParam->stParamH264Cbr.u32MinIQp = stParamRcInfo.stParamH264Cbr.u32MinIQp;
            pstRcParam->stParamH264Cbr.u32MaxIPProp = stParamRcInfo.stParamH264Cbr.u32MaxIPProp;
        }
        else if (pstChnRes->stChnAttr.stRcAttr.eRcMode == E_MI_VENC_RC_MODE_H264VBR)
        {
            pstRcParam->stParamH264VBR.s32IPQPDelta = stParamRcInfo.stParamH264Vbr.s32IPQPDelta;
            pstRcParam->stParamH264VBR.s32ChangePos = stParamRcInfo.stParamH264Vbr.s32ChangePos;
            pstRcParam->stParamH264VBR.u32MaxIQp = stParamRcInfo.stParamH264Vbr.u32MaxIQP;
            pstRcParam->stParamH264VBR.u32MinIQp = stParamRcInfo.stParamH264Vbr.u32MinIQP;
            pstRcParam->stParamH264VBR.u32MaxIPProp = stParamRcInfo.stParamH264Vbr.u32MaxIPProp;
        }
        else if (pstChnRes->stChnAttr.stRcAttr.eRcMode == E_MI_VENC_RC_MODE_H265CBR)
        {
            pstRcParam->stParamH265Cbr.u32MaxQp = stParamRcInfo.stParamH265Cbr.u32MaxQp;
            pstRcParam->stParamH265Cbr.u32MinQp = stParamRcInfo.stParamH265Cbr.u32MinQp;
            pstRcParam->stParamH265Cbr.s32IPQPDelta = stParamRcInfo.stParamH265Cbr.s32IPQPDelta;
            pstRcParam->stParamH265Cbr.u32MaxIQp = stParamRcInfo.stParamH265Cbr.u32MaxIQp;
            pstRcParam->stParamH265Cbr.u32MinIQp = stParamRcInfo.stParamH265Cbr.u32MinIQp;
            pstRcParam->stParamH265Cbr.u32MaxIPProp = stParamRcInfo.stParamH265Cbr.u32MaxIPProp;
        }
        else if (pstChnRes->stChnAttr.stRcAttr.eRcMode == E_MI_VENC_RC_MODE_H265VBR)
        {
            pstRcParam->stParamH265Vbr.s32IPQPDelta = stParamRcInfo.stParamH265Vbr.s32IPQPDelta;
            pstRcParam->stParamH265Vbr.s32ChangePos = stParamRcInfo.stParamH265Vbr.s32ChangePos;
            pstRcParam->stParamH265Vbr.u32MaxIQp = stParamRcInfo.stParamH265Vbr.u32MaxIQP;
            pstRcParam->stParamH265Vbr.u32MinIQp = stParamRcInfo.stParamH265Vbr.u32MinIQP;
            pstRcParam->stParamH265Vbr.u32MaxIPProp = stParamRcInfo.stParamH265Vbr.u32MaxIPProp;
        }
        else
        {
            DBG_WRN(10220, "Chn%d Rc Mode is not support GetRcParam:%d\n", VeChn,
                    pstChnRes->stChnAttr.stRcAttr.eRcMode);
            CamOsTsemUp(&pstChnRes->semLock);
            return MI_ERR_VENC_NOT_SUPPORT;
        }
    }

    CamOsTsemUp(&pstChnRes->semLock);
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
        DBG_WRN(10255, "CH%2d is not created.\n", VeChn);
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
        DBG_WRN(10290, "CH%2d is not created.\n", VeChn);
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
        DBG_WRN(10325, "CH%2d is not created.\n", VeChn);
        return MI_ERR_VENC_UNEXIST;
    }

    CamOsTsemDown(&pstChnRes->semLock);
    if (pstChnRes->bStart)
    {
        CamOsTsemUp(&pstChnRes->semLock);
        return MI_ERR_VENC_NOT_PERM;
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
        DBG_ERR(10345, "Dev type error.\n");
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
        DBG_ERR(10364, "The crop of this CH%d is not set\n", VeChn);
        CamOsTsemUp(&pstChnRes->semLock);
        return MI_ERR_VENC_NOT_SUPPORT;
    }

    if (stRect.u32Width & (pstDevRes->astAlign[eDevType].u32AlignCropW - 1))
    {
        DBG_ERR(10370, "u32Width should be a multiple of %d.\n", pstDevRes->astAlign[eDevType].u32AlignCropW);
        CamOsTsemUp(&pstChnRes->semLock);
        return MI_ERR_VENC_ILLEGAL_PARAM;
    }
    if (stRect.u32Height & (pstDevRes->astAlign[eDevType].u32AlignCropH - 1))
    {
        DBG_ERR(10376, "u32Height should be a multiple of %d.\n", pstDevRes->astAlign[eDevType].u32AlignCropH);
        CamOsTsemUp(&pstChnRes->semLock);
        return MI_ERR_VENC_ILLEGAL_PARAM;
    }
    if (stRect.u32Left & (pstDevRes->astAlign[eDevType].u32AlignCropX - 1))
    {
        DBG_ERR(10382, "u32Left should be a multiple of %d.\n", pstDevRes->astAlign[eDevType].u32AlignCropX);
        CamOsTsemUp(&pstChnRes->semLock);
        return MI_ERR_VENC_ILLEGAL_PARAM;
    }
    if (stRect.u32Top & (pstDevRes->astAlign[eDevType].u32AlignCropY - 1))
    {
        DBG_ERR(10388, "u32Top should be a multiple of %d.\n", pstDevRes->astAlign[eDevType].u32AlignCropY);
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
        DBG_WRN(10421, "CH%2d is not created.\n", VeChn);
        return MI_ERR_VENC_UNEXIST;
    }

    CamOsTsemDown(&pstChnRes->semLock);
    eType = _astMhalModuleCfg[pstChnRes->stChnAttr.stVeAttr.eType].eCrop;
    MHAL_VENC_INIT_PARAM(MHAL_VENC_CropCfg_t, stCropCfg, 1);
    s32Ret = MHAL_VENC_GetParam(pstChnRes, eType, &stCropCfg);
    if (s32Ret != MI_SUCCESS)
    {
        DBG_ERR(10433, "Get Param err 0x%X.\n", s32Ret);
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
        DBG_WRN(10471, "CH%2d is not created.\n", VeChn);
        return MI_ERR_VENC_UNEXIST;
    }

    CamOsTsemDown(&pstChnRes->semLock);
    if (pstFrmLostParam->eFrmLostMode != E_MI_VENC_FRMLOST_NORMAL)
    {
        DBG_ERR(10480, "Only E_MI_VENC_FRMLOST_NORMAL is supported\n");
        CamOsTsemUp(&pstChnRes->semLock);
        return MI_ERR_VENC_NOT_SUPPORT;
    }
    if (pstChnRes->stChnAttr.stRcAttr.eRcMode == E_MI_VENC_RC_MODE_MJPEGFIXQP)
    {
        DBG_ERR(10489, "MJPEG FIX QP is unsupported\n");
        CamOsTsemUp(&pstChnRes->semLock);
        return MI_ERR_VENC_NOT_SUPPORT;
    }

    pstChnRes->stFrameLost = *pstFrmLostParam;
    memset(&pstChnRes->stFLCtx, 0, sizeof(pstChnRes->stFLCtx));
    pstChnRes->stFLCtx.u32PFrmThr = 0xFFFFFFFF;
    pstChnRes->stFLCtx.u32IFrmThr = 0xFFFFFFFF;
    {
        int i;
        int win = _MI_VENC_GetFrmLostWin();
        MI_U32 u32MaxBytes = 0xFFFFFFFF / (win * 2);

        for (i = 0; i < win; i++)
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
        DBG_WRN(10532, "CH%2d is not created.\n", VeChn);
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
        DBG_WRN(10558, "CH%2d is not created.\n", VeChn);
        return MI_ERR_VENC_UNEXIST;
    }

    CamOsTsemDown(&pstChnRes->semLock);
    if (pstSuperFrmParam->eSuperFrmMode >= E_MI_VENC_SUPERFRM_MAX)
    {
        DBG_ERR(10565, "Unsupported mode :%X\n", pstSuperFrmParam->eSuperFrmMode);
        CamOsTsemUp(&pstChnRes->semLock);
        return MI_ERR_VENC_NOT_SUPPORT;
    }

    pstChnRes->stSuperFrame = *pstSuperFrmParam;
    if (_eCurrChipIdx == E_MI_SYS_CHIP_IDX_I6E && pstChnRes->stSuperFrame.eSuperFrmMode == E_MI_VENC_SUPERFRM_REENCODE)
    {
        MHAL_VENC_INIT_PARAM(MHAL_VENC_FrameCfg_t, stFrame, 1);
        stFrame.s8QpOffset = reencode_dqp;
        stFrame.u32IFrmSizeThr = pstChnRes->stSuperFrame.u32SuperIFrmBitsThr * 9 / 10;
        stFrame.u32PFrmSizeThr = pstChnRes->stSuperFrame.u32SuperPFrmBitsThr * 9 / 10;
        s32Ret = MHAL_VENC_SetParam(pstChnRes, E_MHAL_VENC_FRAME_CFG, &stFrame);
        if (s32Ret != MI_SUCCESS)
        {
            DBG_ERR(10583, "Unable to set frame cfg at CH%2d err:%X\n", pstChnRes->u32ChnId, s32Ret);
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
        DBG_WRN(10609, "CH%2d is not created.\n", VeChn);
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
        DBG_WRN(10634, "CH%2d is not created.\n", VeChn);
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
        DBG_WRN(10647, "Set RC priority under Fixed QP!\n");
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
        DBG_WRN(10670, "CH%2d is not created.\n", VeChn);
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
        DBG_WRN(10686, "CH%2d is not created.\n", VeChn);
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
        DBG_WRN(10715, "CH%2d is not created.\n", VeChn);
        return MI_ERR_VENC_UNEXIST;
    }

    CamOsTsemDown(&pstChnRes->semLock);
    if (pstChnRes->bStart)
    {
        DBG_ERR(10722, "Please call this api before MI_VENC_StartRecvPic/MI_VENC_StartRecvPicEx\n");
        CamOsTsemUp(&pstChnRes->semLock);
        return MI_ERR_VENC_NOT_CONFIG;
    }

    if (pstInputSourceConfig->eInputSrcBufferMode >= E_MI_VENC_INPUT_MODE_MAX)
    {
        DBG_ERR(10729, "Unsupported mode :%X\n", pstInputSourceConfig->eInputSrcBufferMode);
        CamOsTsemUp(&pstChnRes->semLock);
        return MI_ERR_VENC_NOT_SUPPORT;
    }

    if (_MI_VENC_IsInputRingBufMode(pstInputSourceConfig->eInputSrcBufferMode))
    {
        if (pstChnRes->pstDevRes->u32RingChnBitmap && pstChnRes->pstDevRes->u32RingChnBitmap != (1 << VeChn))
        {
            DBG_ERR(10741, "Cannot create more than one ring channel\n");
            CamOsTsemUp(&pstChnRes->semLock);
            return MI_ERR_VENC_NOT_SUPPORT;
        }
        if (pstChnRes->pstDevRes->u32RingChnBitmap != (1 << VeChn))
            pstChnRes->pstDevRes->u32RingChnBitmap |= 1 << VeChn;
    }

    pstChnRes->stInputSourceConfig.eInputSrcBufferMode = pstInputSourceConfig->eInputSrcBufferMode;

    CamOsTsemUp(&pstChnRes->semLock);
    return s32Ret;
}

MI_S32 MI_VENC_IMPL_GetRuntimeRes(MI_VENC_CHN VeChn, MI_VENC_RuntimeRes_t *pstRuntimeRes)
{
    MI_VENC_ChnRes_t *pstChnRes;
    MI_VENC_ChnAttr_t *pstAttr;
    MI_U32 u32Width;
    MI_U32 u32Height;
    MI_U32 u32Size;

    if (VeChn < 0 || VeChn >= VENC_MAX_CHN_NUM)
    {
        return MI_ERR_VENC_INVALID_CHNID;
    }

    pstChnRes = _MI_VENC_GetChnResHandle(VeChn);
    if (!pstChnRes || !pstChnRes->bCreate)
    {
        return MI_ERR_VENC_UNEXIST;
    }
    CamOsTsemDown(&pstChnRes->semLock);

    pstAttr = &pstChnRes->stChnAttr;
    switch (pstAttr->stVeAttr.eType)
    {
        case E_MI_VENC_MODTYPE_H264E:
            u32Width = pstAttr->stVeAttr.stAttrH264e.u32PicWidth;
            u32Height = pstAttr->stVeAttr.stAttrH264e.u32PicHeight;
            u32Size = ((u32Width + 15) >> 4) * ((u32Height + 15) >> 4);
            break;
        case E_MI_VENC_MODTYPE_H265E:
            u32Width = pstAttr->stVeAttr.stAttrH265e.u32PicWidth;
            u32Height = pstAttr->stVeAttr.stAttrH265e.u32PicHeight;
            u32Size = ((u32Width + 63) >> 6) * ((u32Height + 63) >> 6) * 4;
            break;
        default:
            DBG_ERR(10792, "Only H.264/H.265 are supported.\n");
            CamOsTsemUp(&pstChnRes->semLock);
            return MI_ERR_VENC_ILLEGAL_PARAM;
    }

    pstRuntimeRes->u32Width = u32Width;
    pstRuntimeRes->u32Height = u32Height;
    pstRuntimeRes->u32Size = u32Size;
    CamOsTsemUp(&pstChnRes->semLock);

    return MI_SUCCESS;
}

MI_S32 MI_VENC_IMPL_ApplyCustomMap(MI_VENC_CHN VeChn, MI_VENC_ApplyMap_t *stApplyMap)
{
    MI_VENC_ChnRes_t *pstChnRes;
    MHAL_VENC_CustomerMapBuf_t stCustomerMapBuf;
    MI_S32 s32Ret = MI_ERR_VENC_UNDEFINED;

    if (VeChn < 0 || VeChn >= VENC_MAX_CHN_NUM)
    {
        return MI_ERR_VENC_INVALID_CHNID;
    }

    pstChnRes = _MI_VENC_GetChnResHandle(VeChn);
    if (!pstChnRes || !pstChnRes->bCreate)
    {
        return MI_ERR_VENC_UNEXIST;
    }
    if (!stApplyMap->phyAddr)
    {
        return MI_ERR_VENC_ILLEGAL_PARAM;
    }
    CamOsTsemDown(&pstChnRes->semLock);

    MHAL_VENC_INIT_PARAM(MHAL_VENC_CustomerMapBuf_t, stCustomerMapBuf, 1);
    stCustomerMapBuf.tCustomerMap.u64phyAddress = stApplyMap->phyAddr;
    stCustomerMapBuf.tCustomerMap.u32Size = stApplyMap->u32RunTimeCustMapSize;

    if (stCustomerMapBuf.tCustomerMap.u64phyAddress == pstChnRes->stCustMap[0].phyAddr)
    {
        pstChnRes->stCustMap[1].bAvailable = FALSE;
        stCustomerMapBuf.tCustomerMap.pVirtualAddress = pstChnRes->stCustMap[0].pVirAddr;

        if (pstChnRes->u32DoneCnt != pstChnRes->u32InFrameCnt)
        {
            CamOsTsemUp(&pstChnRes->semLock);
            MI_VENC_TCOND_WAIT(&pstChnRes->CustMapWaitqueue, pstChnRes->stCustMap[1].u32RefCnt == 0, 100);
            CamOsTsemDown(&pstChnRes->semLock);
        }

        if (pstChnRes->stCustMap[1].u32RefCnt == 0)
        {
            MHAL_VENC_SetParam(pstChnRes, E_MHAL_VENC_CUSTOMER_MAP_BUF, &stCustomerMapBuf);
            pstChnRes->stCustMap[0].bAvailable = TRUE;
            pstChnRes->stCustMap[1].u32FailCnt = 0;
            s32Ret = MI_SUCCESS;
        }
        else
        {
            DBG_ERR(10851, "phyAdd[0] timeout\n");
            pstChnRes->stCustMap[0].bAvailable = FALSE;
            pstChnRes->stCustMap[1].bAvailable = TRUE;
            pstChnRes->stCustMap[1].u32FailCnt++;
            if (pstChnRes->stCustMap[1].u32FailCnt >= 5)
            {
                DBG_ERR(10857, "phyAdd[0] u32RefCnt reset\n");
                pstChnRes->stCustMap[1].bAvailable = FALSE;
                pstChnRes->stCustMap[1].u32RefCnt = 0;
                pstChnRes->stCustMap[1].u32FailCnt = 0;
            }
            s32Ret = MI_ERR_VENC_BUSY;
        }
    }
    else if (stCustomerMapBuf.tCustomerMap.u64phyAddress == pstChnRes->stCustMap[1].phyAddr)
    {
        pstChnRes->stCustMap[0].bAvailable = FALSE;
        stCustomerMapBuf.tCustomerMap.pVirtualAddress = pstChnRes->stCustMap[1].pVirAddr;

        if (pstChnRes->u32DoneCnt != pstChnRes->u32InFrameCnt)
        {
            CamOsTsemUp(&pstChnRes->semLock);
            MI_VENC_TCOND_WAIT(&pstChnRes->CustMapWaitqueue, pstChnRes->stCustMap[0].u32RefCnt == 0, 100);
            CamOsTsemDown(&pstChnRes->semLock);
        }

        if (pstChnRes->stCustMap[0].u32RefCnt == 0)
        {
            MHAL_VENC_SetParam(pstChnRes, E_MHAL_VENC_CUSTOMER_MAP_BUF, &stCustomerMapBuf);
            pstChnRes->stCustMap[1].bAvailable = TRUE;
            pstChnRes->stCustMap[0].u32FailCnt = 0;
            s32Ret = MI_SUCCESS;
        }
        else
        {
            DBG_ERR(10886, "phyAdd[1] timeout\n");
            pstChnRes->stCustMap[1].bAvailable = FALSE;
            pstChnRes->stCustMap[0].bAvailable = TRUE;
            pstChnRes->stCustMap[0].u32FailCnt++;
            if (pstChnRes->stCustMap[0].u32FailCnt >= 5)
            {
                DBG_ERR(10892, "phyAdd[1] u32RefCnt reset\n");
                pstChnRes->stCustMap[0].bAvailable = FALSE;
                pstChnRes->stCustMap[0].u32RefCnt = 0;
                pstChnRes->stCustMap[0].u32FailCnt = 0;
            }
            s32Ret = MI_ERR_VENC_BUSY;
        }
    }
    else
    {
        DBG_ERR(10902, "add error\n");
    }

    CamOsTsemUp(&pstChnRes->semLock);
    return s32Ret;
}

MI_S32 MI_VENC_IMPL_GetLastHistoStaticInfo(MI_VENC_CHN VeChn, MI_VENC_FrameHistoStaticInfo_t *pFrameHistoStaticInfo)
{
    MI_VENC_ChnRes_t *pstChnRes;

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

    return MI_SUCCESS;
}

MI_S32 MI_VENC_IMPL_SetAdvCustRcAttr(MI_VENC_CHN VeChn, MI_VENC_AdvCustRcAttr_t *pstAdvCustRcAttr, MI_VENC_CustMapInfo_t *pstCustMapInfo)
{
    MI_VENC_ChnRes_t *pstChnRes;
    MI_VENC_ChnAttr_t *pstAttr;
    MHAL_VENC_IDX eMhalIndex;
    MI_U32 u32CustMapIndex;
    MI_U32 u32MaxWidth;
    MI_U32 u32MaxHeight;
    MI_U32 u32MaxSize = 0;
    MI_PHY phyAddr = 0;
    MHAL_VENC_RoiCfg_t stRoiCfg;
    MI_S32 s32Ret = MI_SUCCESS;
    char BufName[20] = {0};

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
        return MI_ERR_VENC_UNEXIST;
    }
    CamOsTsemDown(&pstChnRes->semLock);

    pstAttr = &pstChnRes->stChnAttr;
    switch (pstAttr->stVeAttr.eType)
    {
        case E_MI_VENC_MODTYPE_H264E:
            u32MaxWidth = pstAttr->stVeAttr.stAttrH264e.u32MaxPicWidth;
            u32MaxHeight = pstAttr->stVeAttr.stAttrH264e.u32MaxPicHeight;
            u32MaxSize = ((u32MaxWidth + 15) >> 4) * ((u32MaxHeight + 15) >> 4);
            DBG_INFO(10991, "H264E u32MaxWidth %d u32MaxHeight %d u32MaxSize %d \n", u32MaxWidth, u32MaxHeight, u32MaxSize);
            break;
        case E_MI_VENC_MODTYPE_H265E:
            u32MaxWidth = pstAttr->stVeAttr.stAttrH265e.u32MaxPicWidth;
            u32MaxHeight = pstAttr->stVeAttr.stAttrH265e.u32MaxPicHeight;
            u32MaxSize = ((u32MaxWidth + 63) >> 6) * ((u32MaxHeight + 63) >> 6) * 4;
            DBG_INFO(10997, "H265E u32MaxWidth %d u32MaxHeight %d u32MaxSize %d \n", u32MaxWidth, u32MaxHeight, u32MaxSize);
            break;
        default:
            DBG_ERR(11000, "Only H.264/H.265 are supported.\n");
            CamOsTsemUp(&pstChnRes->semLock);
            return MI_ERR_VENC_ILLEGAL_PARAM;
    }

    pstCustMapInfo->u32MaxWidth = u32MaxWidth;
    pstCustMapInfo->u32MaxHeight = u32MaxHeight;
    pstCustMapInfo->u32MaxSize = u32MaxSize;
    pstCustMapInfo->eType = pstAttr->stVeAttr.eType;

    for (u32CustMapIndex = 0; u32CustMapIndex < 2; u32CustMapIndex++)
    {
        if (!pstChnRes->stCustMap[u32CustMapIndex].phyAddr)
        {
            sprintf(BufName, "Chn %d id %d", VeChn, u32CustMapIndex);
            s32Ret = mi_sys_PrivateDevChnHeapAlloc(E_MI_MODULE_ID_VENC, pstChnRes->pstDevRes->u32DevId, VeChn, BufName, u32MaxSize, &phyAddr, FALSE);
            if (s32Ret == MI_SUCCESS)
            {
                pstChnRes->stCustMap[u32CustMapIndex].phyAddr = phyAddr;
                pstChnRes->stCustMap[u32CustMapIndex].pVirAddr = mi_sys_Vmap(phyAddr, u32MaxSize, FALSE);
                pstChnRes->stCustMap[u32CustMapIndex].bAvailable = FALSE;
                pstChnRes->stCustMap[u32CustMapIndex].u32RefCnt = 0;
                pstCustMapInfo->phyAddr[u32CustMapIndex] = phyAddr;
            }
            else
            {
                DBG_ERR(11027, "mi_sys_PrivateDevChnHeapAlloc error\n");
                CamOsTsemUp(&pstChnRes->semLock);
                return s32Ret;
            }
        }
        else
        {
            pstCustMapInfo->phyAddr[u32CustMapIndex] = pstChnRes->stCustMap[u32CustMapIndex].phyAddr;
        }
    }

    MHAL_VENC_INIT_PARAM(MHAL_VENC_RoiCfg_t, stRoiCfg, 2);
    if (pstAdvCustRcAttr->bEnableQPMap == TRUE)
    {
        stRoiCfg.eRoiMode = E_MHAL_VENC_ROI_MODE_QPMAP;
        stRoiCfg.stAttrQpMap.bEnable = TRUE;
    }
    stRoiCfg.stAttrQpMap.bAbsQp = pstAdvCustRcAttr->bAbsQP;
    stRoiCfg.stAttrQpMap.bEnableMode = pstAdvCustRcAttr->bEnableModeMap;
    pstChnRes->bEnabelHistoStaticInfo = pstAdvCustRcAttr->bEnabelHistoStaticInfo;
    DBG_INFO(11052, "bEnableQPMap %d bAbsQp %d bEnableMode %d bEnableModeMap %d\n", stRoiCfg.stAttrQpMap.bEnable,
             stRoiCfg.stAttrQpMap.bAbsQp, stRoiCfg.stAttrQpMap.bEnableMode, pstChnRes->bEnabelHistoStaticInfo);

    switch (pstChnRes->stChnAttr.stVeAttr.eType)
    {
        case E_MI_VENC_MODTYPE_H264E:
            eMhalIndex = E_MHAL_VENC_264_ROI;
            break;
        case E_MI_VENC_MODTYPE_H265E:
            eMhalIndex = E_MHAL_VENC_265_ROI;
            break;
        default:
            DBG_ERR(11064, "Only H.264/H.265 are supported.\n");
            CamOsTsemUp(&pstChnRes->semLock);
            return MI_ERR_VENC_NOT_PERM;
    }

    s32Ret = MHAL_VENC_SetParam(pstChnRes, eMhalIndex, &stRoiCfg);
    if (s32Ret != MI_SUCCESS)
    {
        DBG_ERR(11073, "Set Param err 0x%X.\n", s32Ret);
        CamOsTsemUp(&pstChnRes->semLock);
        return MI_ERR_VENC_UNDEFINED;
    }

    CamOsTsemUp(&pstChnRes->semLock);
    return s32Ret;
}

MI_S32 MI_VENC_IMPL_FreeCustMap(MI_VENC_CHN VeChn)
{
    MI_VENC_ChnRes_t *pstChnRes;

    if (VeChn < 0 || VeChn >= VENC_MAX_CHN_NUM)
    {
        return MI_ERR_VENC_INVALID_CHNID;
    }

    pstChnRes = _MI_VENC_GetChnResHandle(VeChn);
    if (!pstChnRes || !pstChnRes->bCreate)
    {
        return MI_ERR_VENC_UNEXIST;
    }
    CamOsTsemDown(&pstChnRes->semLock);

    _MI_VENC_FreeCustMaps(pstChnRes);

    CamOsTsemUp(&pstChnRes->semLock);
    return MI_SUCCESS;
}

MI_S32 MI_VENC_IMPL_SetSmartDetInfo(MI_VENC_CHN VeChn, MI_VENC_SmartDetInfo_t *pstSmartDetInfo)
{
    MI_S32 s32Ret;
    MI_VENC_ChnRes_t *pstChnRes;
    MHAL_VENC_MdInfo_t stMdInfo;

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
        return MI_ERR_VENC_UNEXIST;
    }
    CamOsTsemDown(&pstChnRes->semLock);

    MHAL_VENC_INIT_PARAM(MHAL_VENC_MdInfo_t, stMdInfo, 1);
    memcpy(stMdInfo.u8SadRangeRatio, pstSmartDetInfo->stMdInfo.u8SadRangeRatio, sizeof(stMdInfo.u8SadRangeRatio));
    s32Ret = MHAL_VENC_SetParam(pstChnRes, E_MHAL_VENC_MD_INFO, &stMdInfo);
    if (s32Ret != MI_SUCCESS)
    {
        DBG_ERR(11166, "MHAL_VENC_SetParam : 0x%X\n", s32Ret);
    }

    CamOsTsemUp(&pstChnRes->semLock);
    return s32Ret;
}
