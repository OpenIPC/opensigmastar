#include <linux/module.h>
#include <linux/moduleparam.h>
#include <linux/kernel.h>
#include <linux/string.h>
#include <linux/fs.h>
#include <linux/uaccess.h>
#include <linux/err.h>

#include "cam_os_wrapper.h"
#include "cam_os_util_list.h"
#include "mi_sys_internal.h"
#include "mi_common_internal.h"
#include "mi_common_datatype.h"
#include "mi_sys_datatype.h"
#include "mi_device.h"
#include "mhal_common.h"
#include "mhal_cmdq.h"
#include "mi_vif_datatype.h"
#include "mi_vif_impl.h"
#include "mhal_vif_datatype.h"
#include "mi_print.h"
#include "mhal_vif.h"
#include "mi_sys_debug.h"

struct proc_dir_entry *MI_COMMON_RealGetSelfDir(struct proc_dir_entry *proc_dir_entry);

#define MI_VIF_MAX_DEV_NUM 3
#define MI_VIF_MAX_CHN_NUM_PER_DEV 4
#define MI_VIF_MAX_CHN_NUM (MI_VIF_MAX_DEV_NUM * MI_VIF_MAX_CHN_NUM_PER_DEV)
#define MI_VIF_MAX_PORT_NUM 2
#define MI_VIF_MAX_PIPE_NUM 8
#define MI_VIF_MAX_BUFFER_NUM 4
#define MI_VIF_PIPE_ID_AUTO 0xff
#define MI_VIF_CHN_ID_NONE 0xff
#define MI_VIF_MAX_REWIND_TIME_US 1000000

#define MI_VIF_GET_DEV_ID(u32VifChn) ((u32VifChn) / MI_VIF_MAX_CHN_NUM_PER_DEV)
#define MI_VIF_GET_CHN_ID_PER_DEV(u32VifChn) ((u32VifChn) % MI_VIF_MAX_CHN_NUM_PER_DEV)
#define MI_VIF_GET_MODULE_CHN_ID(u32VifDev, u32VifChn) ((u32VifDev) * MI_VIF_MAX_CHN_NUM_PER_DEV + (u32VifChn))

#define VIF_DBG_LEVEL_BUFF 0x1
#define VIF_DBG_LEVEL_DEV 0x2
#define VIF_DBG_LEVEL_ISR 0x4
#define VIF_DBG_LEVEL_FLOW 0x8

#define DBG_ENTER(line, fmt, args...) MI_SYS_DBG_PRINT(MI_DBG_API, line, "\033[1;36m>>>%s[%d] \n", fmt, ##args)
#define DBG_EXIT(line, fmt, args...) MI_SYS_DBG_PRINT(MI_DBG_API, line, "\033[1;36m<<<%s[%d] \n", fmt, ##args)

#define MI_VIF_CHECK_RANGE(line, para, min, max, ret)                                          \
    do                                                                                         \
    {                                                                                          \
        if ((para) < (min))                                                                    \
        {                                                                                      \
            DBG_ERR(line, "%d para too small [%d %d]!\n", para, min, max);                     \
            return ret;                                                                        \
        }                                                                                      \
        if ((para) >= (max))                                                                   \
        {                                                                                      \
            DBG_ERR(line, "%d para too big! [%d %d]\n", para, min, max);                       \
            return ret;                                                                        \
        }                                                                                      \
    } while (0)

#define MI_VIF_CHECK_DEVID(line, u32VifDev) \
    MI_VIF_CHECK_RANGE(line, u32VifDev, 0, MI_VIF_MAX_DEV_NUM, MI_ERR_VIF_INVALID_DEVID)
#define MI_VIF_CHECK_CHNID(line, u32VifChn) \
    MI_VIF_CHECK_RANGE(line, u32VifChn, 0, MI_VIF_MAX_CHN_NUM, MI_ERR_VIF_INVALID_CHNID)
#define MI_VIF_CHECK_PORTID(line, u32ChnPort) \
    MI_VIF_CHECK_RANGE(line, u32ChnPort, 0, MI_VIF_MAX_PORT_NUM, MI_ERR_VIF_INVALID_PORTID)

#define MI_VIF_CHECK_POINTER(line, pPtr)                                                       \
    do                                                                                         \
    {                                                                                          \
        if (NULL == (pPtr))                                                                    \
        {                                                                                      \
            DBG_ERR(line, "NULL pointer!!!\n");                                                \
            return MI_ERR_VIF_INVALID_NULL_PTR;                                                \
        }                                                                                      \
    } while (0)

struct MI_VIF_MutexInfo_s
{
    const MI_U8 *s8DownFunction;
    MI_U32 u32DownLine;
    MI_U64 u64DownTime;
    const MI_U8 *s8UpFunction;
    MI_U32 u32UpLine;
    MI_U64 u64UpTime;
};

typedef struct MI_VIF_MutexInfo_s MI_VIF_MutexInfo_t;

struct MI_VIF_PortRes_s
{
    MI_BOOL bEnable;
    MI_VIF_ChnPortAttr_t stChnPortAttr;
    MI_BOOL bFbcEn;
    MHalPixelFormat_e eMhalPixFormat;
    MHalDataPrecision_e eMhalDataPrec;
    MI_U32 u32FrameCount;
    MI_U32 u32FrameCountJiffies;
    MI_U32 u32FrameRate;
    MI_U32 u32ProcessInCount;
    MI_U32 u32ProcessOutCount;
    MI_U32 u32HalBufferHold;
    MI_U32 u32GetFailCount;
    MI_U64 u64MetaInfo;
    MI_U64 u64FBPts;
    MI_BOOL bDumpFrame;
    MI_S8 s8DumpPath[32];
    CamOsAtomic_t stAtomTask;
    MI_U16 u16InitAtom;
    MI_U32 u32BindMode;
    MI_U32 u32QueryFrameNum;
    MI_BOOL bFrc;
    MI_U32 u32OutputExtHeight;
    MI_BOOL bEraseBuffer;
    MI_U32 u32BrightnessLast;
    MI_U32 u32BrightnessNew;
    MI_U64 u64FrameCount;
};

typedef struct MI_VIF_PortRes_s MI_VIF_PortRes_t;

struct MI_VIF_ChnRes_s
{
    MI_BOOL bCreate;
    MI_VIF_PortRes_t stPortRes[2];
    struct MI_VIF_DevRes_s *pstDevRes;
    CamOsRwsem_t stChnnMutex;
    MI_BOOL bEnable;
    MI_VIF_MutexInfo_t stChnMutexInfo[2];
    MI_U32 u32PipeId;
    MI_U8 u8NeedUsePipeId;
    MI_BOOL bNeedVifUnmask;
    MI_BOOL bHaveChnCfg;
    MI_VIF_ChnAttr_t stChnAttr;
    MHal_VIF_ChnCfg_t stMhalChnAttr;
    MI_U64 u64LastRewindTime;
};

typedef struct MI_VIF_ChnRes_s MI_VIF_ChnRes_t;

struct MI_VIF_PipeAttr_s
{
    MI_U8 u8VifChnId;
    MI_BOOL bUsed;
    MHal_VIF_PipeCfg_t stPipecfg;
    MI_U32 u32Priority;
    MHal_VIF_PortCfg_t stPipePortCfg[2];
};

typedef struct MI_VIF_PipeAttr_s MI_VIF_PipeAttr_t;

struct MI_VIF_DevRes_s
{
    MI_VIF_CallBackList_t stCallBackList[3];
    MI_BOOL bInit;
    MI_U8 u8DevId;
    MI_SYS_DRV_HANDLE hMiDev;
    MI_VIF_ChnRes_t astChnRes[4];
    struct MI_VIF_ModRes_s *pstModRes;
    MI_BOOL bEnable;
    MI_VIF_DevAttr_t stDevAttr;
    MI_U32 u32ISRNum;
    MI_U32 u32EnqRunCnt;
    MI_VIF_SNRPad_e eBindSnrPadId;
    MI_U32 u32PlaneId;
    MI_U8 u8MainDevId;
    MI_U32 u32DevMapCnt;
    MI_U32 u32AsyncOutPutTaskCnt;
    MI_U32 u32EnqueCnt;
    MI_U32 u32BarrierCnt;
    MI_U32 u32CheckCnt;
    MI_U32 u32DequeCnt;
    MI_BOOL bUseTimer;
    mi_sys_ChipIdx_e eCurrChipIdx;
    CamOsTimer_t vif_fake_isr;
    MI_U32 u32AsyncLastIsrNum;
    MI_U32 u32DropTaskCnt;
};

typedef struct MI_VIF_DevRes_s MI_VIF_DevRes_t;

struct MI_VIF_ModRes_s
{
    MI_U8 u8InitCnt;
    MI_VIF_DevRes_t stDevRes[3];
    MI_VIF_PipeAttr_t stPipeAttr[8];
    CamOsMutex_t stMutex;
    MI_BOOL bAllPipeNeedUnmaskTogether;
    MI_BOOL bNeedVifReset;
    MI_U32 u32RestVifChn;
};

typedef struct MI_VIF_ModRes_s MI_VIF_ModRes_t;

#define VIF_DEV_DBG(devid, mask, line, fmt, args...)                                            \
    do                                                                                         \
    {                                                                                          \
        MI_U8 devLevel = dev_debug_level[devid];                                            \
        if (devLevel & (mask))                                                                 \
            CamOsPrintf(KERN_DEBUG "[%s]:[%d]" fmt, __FUNCTION__, line, ##args);               \
    } while (0)

#define VIF_GET_TIME_US(u64Time)                                                               \
    do                                                                                         \
    {                                                                                          \
        CamOsTimespec_t stTime1;                                                               \
        CamOsGetMonotonicTime(&stTime1);                                                       \
        (u64Time) = (MI_U64)stTime1.nSec * 1000000 + stTime1.nNanoSec / 1000;                  \
    } while (0)

#define _VIF_CHN_MUTEX_RECORD(line, pstChnRes, Func, Line, Time)                                \
    do                                                                                         \
    {                                                                                          \
        (pstChnRes)->stChnMutexInfo[0].Func = (pstChnRes)->stChnMutexInfo[1].Func;             \
        (pstChnRes)->stChnMutexInfo[0].Line = (pstChnRes)->stChnMutexInfo[1].Line;             \
        (pstChnRes)->stChnMutexInfo[0].Time = (pstChnRes)->stChnMutexInfo[1].Time;             \
        (pstChnRes)->stChnMutexInfo[1].Func = (const MI_U8 *)__FUNCTION__;                     \
        (pstChnRes)->stChnMutexInfo[1].Line = line;                                            \
        VIF_GET_TIME_US((pstChnRes)->stChnMutexInfo[1].Time);                                  \
    } while (0)

#define MI_VIF_CHN_DOWN_READ(line, pstChnRes)                                                  \
    do                                                                                         \
    {                                                                                          \
        _VIF_CHN_MUTEX_RECORD(line, pstChnRes, s8DownFunction, u32DownLine, u64DownTime);      \
        CamOsRwsemDownRead(&(pstChnRes)->stChnnMutex);                                          \
    } while (0)

#define MI_VIF_CHN_UP_READ(line, pstChnRes)                                                    \
    do                                                                                         \
    {                                                                                          \
        _VIF_CHN_MUTEX_RECORD(line, pstChnRes, s8UpFunction, u32UpLine, u64UpTime);            \
        CamOsRwsemUpRead(&(pstChnRes)->stChnnMutex);                                            \
    } while (0)

#define MI_VIF_CHN_DOWN_WRITE(line, pstChnRes)                                                 \
    do                                                                                         \
    {                                                                                          \
        _VIF_CHN_MUTEX_RECORD(line, pstChnRes, s8DownFunction, u32DownLine, u64DownTime);      \
        CamOsRwsemDownWrite(&(pstChnRes)->stChnnMutex);                                         \
    } while (0)

#define MI_VIF_CHN_UP_WRITE(line, pstChnRes)                                                   \
    do                                                                                         \
    {                                                                                          \
        _VIF_CHN_MUTEX_RECORD(line, pstChnRes, s8UpFunction, u32UpLine, u64UpTime);            \
        CamOsRwsemUpWrite(&(pstChnRes)->stChnnMutex);                                           \
    } while (0)

void VIF_TRANS_PIXEL_TOSTRING(MI_SYS_PixelFormat_e ePixel, char *sPixel);
MI_U32 _mi_vif_GetChnIdToDevId(MI_U32 u32ModuleChnID, MI_U32 *pu32DevId, MI_U32 *pu32DevChnID);
MI_S32 _mi_vif_GetFreePipeId(MI_U32 u32VifModuleChn, MI_U32 *pu32VifPipe);
MI_S32 _mi_vif_CheckDevAttr(MI_VIF_DevAttr_t *pstDevAttr);
MI_S32 _mi_vif_CheckChnPortAttr(MI_VIF_CHN u32VifChn, MI_VIF_PORT u32ChnPort, MI_VIF_ChnPortAttr_t *pstAttr);
MI_S32 _MI_VIF_PerformCallBackList(MI_VIF_DevRes_t *pstDevRes, MI_VIF_CallBackList_t *pstCallBackList);
void _MI_ISR_FrameEndCallback(MHal_VIF_CHN u32VifChn, MHal_VIF_EventType_e eType, MHal_VIF_RingBufElm_t *pstFbInfo, void *pPrivateData);
void _MI_ISR_FrameStartCallback(MHal_VIF_CHN u32VifChn, MHal_VIF_EventType_e eType, MHal_VIF_RingBufElm_t *pstFbInfo, void *pPrivateData);
void _MI_ISR_FrameLineCountCallback(MHal_VIF_CHN u32VifChn, MHal_VIF_EventType_e eType, MHal_VIF_RingBufElm_t *pstFbInfo, void *pPrivateData);
void _MI_ISR_FifoFullCallback(MHal_VIF_CHN u32VifChn, MHal_VIF_EventType_e eType, MHal_VIF_RingBufElm_t *pstFbInfo, void *pPrivateData);
static void mi_vif_timer_func(unsigned long data);
static void _mi_vif_DebugWriteFile(MI_U8 *pu8Name, MI_U8 *pu8Buf, MI_U32 u32Len, MI_U32 u32Offset);
static void _mi_vif_DumpFrame(MI_VIF_DevRes_t *pDevCtx, MI_VIF_PortRes_t *pPortCtx, MI_SYS_BufInfo_t *pstBufInfo);
static MI_S32 _MI_VIF_TransPixelFormatToBayerId(MI_SYS_PixelFormat_e eSysPixelFormat, MI_SYS_BayerId_e *peBayerId, MI_SYS_DataPrecision_e *peBitMode);
static MI_S32 _MI_VIF_TransMIPixelFrmotToMhal(MI_SYS_BayerId_e eBayerId, MI_SYS_DataPrecision_e eBitMode, MHalPixelFormat_e *peMhalPixel, MHalDataPrecision_e *peMhalPre);
static MI_S32 _MI_VIF_TransPixelFormatToMhal(MI_SYS_PixelFormat_e eSysPixelFormat, MHalPixelFormat_e *peMhalPixel, MHalDataPrecision_e *peMhalPre);
MI_S32 _mi_vif_Unmask(MI_U32 u32DevId, MI_U32 u32VifModuleChnId);
static MI_S32 _MI_VIF_AdjustFuncRewindStatus(MI_U64 *pu64LastRewindTime, MI_BOOL *pbOverTime);
static mi_sys_TaskStatus_e _MI_VIF_EnqueueOutputTaskDev(struct MHAL_CMDQ_CmdqInterface_s *pstMHALCMDQ, mi_sys_ChnOutputTaskInfo_t *pstOutputTask, void *pUsrData);
static MI_S32 _MI_VIF_BarrierOutputTaskDev(MHAL_CMDQ_CmdqInterface_t *pstMHALCMDQ, MI_U32 u32ChannelId, void *pUsrData);
static mi_sys_TaskStatus_e _MI_VIF_CheckOutputTaskStatusDev(MHAL_CMDQ_CmdqInterface_t *pstMHALCMDQ, mi_sys_ChnOutputTaskInfo_t *pstOutputTask, MI_U32 u32MillsecAfterTaskEnqueued, void *pUsrData);
static mi_sys_TaskStatus_e _MI_VIF_DequeueOutputTaskDev(MHAL_CMDQ_CmdqInterface_t *pstMHALCMDQ, mi_sys_ChnOutputTaskInfo_t *pstOutputTask, void *pUsrData);
static MI_S32 _MI_VIF_OnPollingAsyncOutputTaskConfigDev(MHAL_CMDQ_CmdqInterface_t *pstMHALCMDQ, mi_sys_ChnTaskOutBufConfig_t *pstOutBufConfig, MI_U32 u32TimeoutMs, void *pUsrData);
MI_S32 _MI_VIF_OnGetOutputPortBindCapability(MI_SYS_DRV_HANDLE hDrvHandle, mi_sys_BindChnPort_t *pstChnCurOutputPort, mi_sys_BindChnPort_t *pstChnPeerInputPort, mi_sys_PortBindCaps_t *pstPortBindCaps, void *pUsrData);
MI_S32 _MI_VIF_OnBindInputPort(MI_SYS_DRV_HANDLE hDrvHandle, mi_sys_BindChnPort_t *pstChnCurInputPort, mi_sys_BindChnPort_t *pstChnPeerOutputPort, mi_sys_BindSetting_t *pstBindSetting, void *pUsrData);
MI_S32 _MI_VIF_OnUnBindInputPort(MI_SYS_DRV_HANDLE hDrvHandle, mi_sys_BindChnPort_t *pstChnCurInputPort, mi_sys_BindChnPort_t *pstChnPeerOutputPort, void *pUsrData);
MI_S32 _MI_VIF_OnBindOutputPort(MI_SYS_DRV_HANDLE hDrvHandle, mi_sys_BindChnPort_t *pstChnCurOutputPort, mi_sys_BindChnPort_t *pstChnPeerInputPort, mi_sys_BindSetting_t *pstBindSetting, void *pUsrData);
MI_S32 _MI_VIF_OnUnBindOutputPort(MI_SYS_DRV_HANDLE hDrvHandle, mi_sys_BindChnPort_t *pstChnCurOutputPort, mi_sys_BindChnPort_t *pstChnPeerInputPort, void *pUsrData);
static MI_S32 _MI_VIF_OnDumpDevAttr(MI_SYS_DEBUG_HANDLE_t handle, MI_U32 u32DevId, void *pUsrData);
static MI_S32 _MI_VIF_OnDumpChannelAttr(MI_SYS_DEBUG_HANDLE_t handle, MI_U32 u32DevId, void *pUsrData);
static MI_S32 _MI_VIF_OnDumpInputPortAttr(MI_SYS_DEBUG_HANDLE_t handle, MI_U32 u32DevId, void *pUsrData);
static MI_S32 _MI_VIF_OnDumpOutPortAttr(MI_SYS_DEBUG_HANDLE_t handle, MI_U32 u32DevId, void *pUsrData);
static MI_S32 _MI_VIF_OnHelp(MI_SYS_DEBUG_HANDLE_t handle, MI_U32 u32DevId, void *pUsrData);
static MI_S32 _MI_VIF_ProcDumpFrame(MI_SYS_DEBUG_HANDLE_t handle, MI_U32 u32DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData);
static MI_S32 _MI_VIF_SetDevInitAtom(MI_SYS_DEBUG_HANDLE_t handle, MI_U32 u32DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData);
static MI_S32 _MI_VIF_SetVifTimer(MI_SYS_DEBUG_HANDLE_t handle, MI_U32 u32DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData);
static MI_S32 _MI_VIF_EraseBuffer(MI_SYS_DEBUG_HANDLE_t handle, MI_U32 u32DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData);
static MS_S32 _MI_VIF_IMPL_MiSysAlloc(MS_U8 *pu8Name, MS_U32 u32Size, MS_PHYADDR *phyAddr);
static MS_S32 _MI_VIF_IMPL_MiSysFree(MS_PHYADDR phyAddr);
static MS_S32 _MI_VIF_IMPL_MiSysFlashCache(void *pVirtAddr, MS_U32 u32Size);
static void *_MI_VIF_IMPL_MiSysMap(MS_PHYADDR u64PhyAddr, MS_U32 u32Size, MS_BOOL bCache);
static void _MI_VIF_IMPL_MiSysUnMap(void *pVirtAddr);
static MI_S32 _MI_VIF_CreateDevice(MI_U8 u8DevId);
static MI_S32 _MI_VIF_DestroyDevice(MI_U8 u8DevId);

static MI_VIF_ModRes_t _stModRes;

static MI_U32 thread_priority = 98;
module_param(thread_priority, int, 0644);
MODULE_PARM_DESC(thread_priority, "set vif work thread priority");

static bool vif_support_irq = 1;
module_param(vif_support_irq, bool, 0644);
MODULE_PARM_DESC(vif_support_irq, "0 (vif not support irq), 1 (vif support irq)");

static bool bFBCMode = 1;
module_param(bFBCMode, bool, 0644);
MODULE_PARM_DESC(bFBCMode, "0 (FBC OFF), 1 (FBC ON)");

static MI_U32 dev_debug_level[MI_VIF_MAX_DEV_NUM];
static MI_U32 u32param_num = MI_VIF_MAX_DEV_NUM;
module_param_array(dev_debug_level, int, &u32param_num, 0644);
MODULE_PARM_DESC(dev_debug_level, "set vif dev debug level");

static bool bHDN = 0;
module_param(bHDN, bool, 0644);
MODULE_PARM_DESC(bHDN, "0 (H_DNSample OFF), 1 (H_DNSample ON)");

void VIF_TRANS_PIXEL_TOSTRING(MI_SYS_PixelFormat_e ePixel, char *sPixel)
{
    if (ePixel == E_MI_SYS_PIXEL_FRAME_YUV422_YUYV)
        strcpy(sPixel, "YUV422YUYV");
    else if (ePixel == E_MI_SYS_PIXEL_FRAME_YUV422_UYVY)
        strcpy(sPixel, "YUV422UYVY");
    else if (ePixel == E_MI_SYS_PIXEL_FRAME_YUV422_YVYU)
        strcpy(sPixel, "YUV422YVYU");
    else if (ePixel == E_MI_SYS_PIXEL_FRAME_YUV422_VYUY)
        strcpy(sPixel, "YUV422VYUY");
    else if (ePixel == E_MI_SYS_PIXEL_FRAME_ARGB8888)
        strcpy(sPixel, "ARGB8888");
    else if (ePixel == E_MI_SYS_PIXEL_FRAME_ABGR8888)
        strcpy(sPixel, "ABGR8888");
    else if (ePixel == E_MI_SYS_PIXEL_FRAME_BGRA8888)
        strcpy(sPixel, "BGRA8888");
    else if (ePixel == E_MI_SYS_PIXEL_FRAME_RGB565)
        strcpy(sPixel, "RGB565");
    else if (ePixel == E_MI_SYS_PIXEL_FRAME_ARGB1555)
        strcpy(sPixel, "ARGB1555");
    else if (ePixel == E_MI_SYS_PIXEL_FRAME_ARGB4444)
        strcpy(sPixel, "ARGB4444");
    else if (ePixel == E_MI_SYS_PIXEL_FRAME_I2)
        strcpy(sPixel, "I2");
    else if (ePixel == E_MI_SYS_PIXEL_FRAME_I4)
        strcpy(sPixel, "I4");
    else if (ePixel == E_MI_SYS_PIXEL_FRAME_I8)
        strcpy(sPixel, "I8");
    else if (ePixel == E_MI_SYS_PIXEL_FRAME_YUV_SEMIPLANAR_422)
        strcpy(sPixel, "YUV422SP");
    else if (ePixel == E_MI_SYS_PIXEL_FRAME_YUV_SEMIPLANAR_420)
        strcpy(sPixel, "YUV420SP");
    else if (ePixel == E_MI_SYS_PIXEL_FRAME_YUV_MST_420)
        strcpy(sPixel, "MST420");
    else if (ePixel == E_MI_SYS_PIXEL_FRAME_FORMAT_MAX)
        strcpy(sPixel, "MAX");
    else
        sprintf(sPixel, "%s_%s",
                (ePixel - E_MI_SYS_PIXEL_FRAME_RGB_BAYER_BASE) % E_MI_SYS_PIXEL_BAYERID_MAX == E_MI_SYS_PIXEL_BAYERID_RG ? "RG" :
                (ePixel - E_MI_SYS_PIXEL_FRAME_RGB_BAYER_BASE) % E_MI_SYS_PIXEL_BAYERID_MAX == E_MI_SYS_PIXEL_BAYERID_GR ? "GR" :
                (ePixel - E_MI_SYS_PIXEL_FRAME_RGB_BAYER_BASE) % E_MI_SYS_PIXEL_BAYERID_MAX == E_MI_SYS_PIXEL_BAYERID_BG ? "BG" :
                (ePixel - E_MI_SYS_PIXEL_FRAME_RGB_BAYER_BASE) % E_MI_SYS_PIXEL_BAYERID_MAX == E_MI_SYS_PIXEL_BAYERID_GB ? "GB" :
                (ePixel - E_MI_SYS_PIXEL_FRAME_RGB_BAYER_BASE) % E_MI_SYS_PIXEL_BAYERID_MAX == E_MI_SYS_PIXEL_RGBIR_R0 ? "R0" :
                (ePixel - E_MI_SYS_PIXEL_FRAME_RGB_BAYER_BASE) % E_MI_SYS_PIXEL_BAYERID_MAX == E_MI_SYS_PIXEL_RGBIR_G0 ? "G0" :
                (ePixel - E_MI_SYS_PIXEL_FRAME_RGB_BAYER_BASE) % E_MI_SYS_PIXEL_BAYERID_MAX == E_MI_SYS_PIXEL_RGBIR_B0 ? "B0" :
                (ePixel - E_MI_SYS_PIXEL_FRAME_RGB_BAYER_BASE) % E_MI_SYS_PIXEL_BAYERID_MAX == E_MI_SYS_PIXEL_RGBIR_G1 ? "G1" :
                (ePixel - E_MI_SYS_PIXEL_FRAME_RGB_BAYER_BASE) % E_MI_SYS_PIXEL_BAYERID_MAX == E_MI_SYS_PIXEL_RGBIR_G2 ? "G2" :
                (ePixel - E_MI_SYS_PIXEL_FRAME_RGB_BAYER_BASE) % E_MI_SYS_PIXEL_BAYERID_MAX == E_MI_SYS_PIXEL_RGBIR_I0 ? "I0" :
                (ePixel - E_MI_SYS_PIXEL_FRAME_RGB_BAYER_BASE) % E_MI_SYS_PIXEL_BAYERID_MAX == E_MI_SYS_PIXEL_RGBIR_G3 ? "G3" : "I1",
                (ePixel >= RGB_BAYER_PIXEL(E_MI_SYS_DATA_PRECISION_8BPP, 0) && ePixel < RGB_BAYER_PIXEL(E_MI_SYS_DATA_PRECISION_10BPP, 0)) ? "8BPP" :
                (ePixel >= RGB_BAYER_PIXEL(E_MI_SYS_DATA_PRECISION_10BPP, 0) && ePixel < RGB_BAYER_PIXEL(E_MI_SYS_DATA_PRECISION_12BPP, 0)) ? "10BPP" :
                (ePixel >= RGB_BAYER_PIXEL(E_MI_SYS_DATA_PRECISION_12BPP, 0) && ePixel < RGB_BAYER_PIXEL(E_MI_SYS_DATA_PRECISION_14BPP, 0)) ? "12BPP" :
                (ePixel >= RGB_BAYER_PIXEL(E_MI_SYS_DATA_PRECISION_14BPP, 0) && ePixel < RGB_BAYER_PIXEL(E_MI_SYS_DATA_PRECISION_16BPP, 0)) ? "14BPP" :
                (ePixel >= RGB_BAYER_PIXEL(E_MI_SYS_DATA_PRECISION_16BPP, 0) && ePixel < RGB_BAYER_PIXEL(E_MI_SYS_DATA_PRECISION_MAX, 0)) ? "16BPP" :
                (ePixel >= RGB_BAYER_PIXEL(E_MI_SYS_DATA_PRECISION_MAX, 0) && ePixel < RGB_BAYER_PIXEL(E_MI_SYS_DATA_PRECISION_MAX, E_MI_SYS_PIXEL_BAYERID_MAX)) ? "MAX" : "ERROR");
}

MI_U32 _mi_vif_GetChnIdToDevId(MI_U32 u32ModuleChnID, MI_U32 *pu32DevId, MI_U32 *pu32DevChnID)
{
    MI_VIF_CHECK_POINTER(396, pu32DevId);
    MI_VIF_CHECK_POINTER(397, pu32DevChnID);

    *pu32DevId = MI_VIF_GET_DEV_ID(u32ModuleChnID);
    *pu32DevChnID = MI_VIF_GET_CHN_ID_PER_DEV(u32ModuleChnID);

    return MI_SUCCESS;
}

MI_S32 _mi_vif_GetFreePipeId(MI_U32 u32VifModuleChn, MI_U32 *pu32VifPipe)
{
    MI_U32 u32DevId = 0, u32DevChnId = 0;
    MI_VIF_DevRes_t *pstDevRes = NULL;
    MI_VIF_ChnRes_t *pstChnRes = NULL;
    MI_BOOL bFindPipeSuccess = FALSE;
    MI_S32 s32Ret = MI_SUCCESS;
    MI_U32 u32LowestPri = 0xffff;
    MI_U32 u32LowestPriPipeId = 0;

    _mi_vif_GetChnIdToDevId(u32VifModuleChn, &u32DevId, &u32DevChnId);
    pstDevRes = &_stModRes.stDevRes[u32DevId];
    pstChnRes = &pstDevRes->astChnRes[u32DevChnId];

    if (pstChnRes->u8NeedUsePipeId == MI_VIF_PIPE_ID_AUTO)
    {
        MI_U8 u8PipeId = 0;

        for (u8PipeId = 0; u8PipeId < MI_VIF_MAX_PIPE_NUM; u8PipeId++)
        {
            MI_VIF_PipeAttr_t *pstPipeAttr = &_stModRes.stPipeAttr[u8PipeId];

            if (pstPipeAttr->bUsed == FALSE)
            {
                if (pstPipeAttr->u32Priority < u32LowestPri
                    && (pstPipeAttr->u8VifChnId == MI_VIF_CHN_ID_NONE || pstPipeAttr->u8VifChnId == u32VifModuleChn))
                {
                    u32LowestPri = pstPipeAttr->u32Priority;
                    u32LowestPriPipeId = u8PipeId;
                    bFindPipeSuccess = TRUE;
                }
            }
        }

        if (bFindPipeSuccess == TRUE)
        {
            MI_VIF_PipeAttr_t *pstPipeAttr = &_stModRes.stPipeAttr[u32LowestPriPipeId];

            pstPipeAttr->bUsed = TRUE;
            pstPipeAttr->u8VifChnId = u32VifModuleChn;
            *pu32VifPipe = u32LowestPriPipeId;
        }
        else
        {
            DBG_ERR(448, "VIF chn%d, find pipe fail \n", u32VifModuleChn);
            *pu32VifPipe = MI_VIF_PIPE_ID_AUTO;
            return MI_ERR_VIF_INVALID_PARA;
        }
    }
    else if (pstChnRes->u8NeedUsePipeId < MI_VIF_MAX_PIPE_NUM)
    {
        MI_VIF_PipeAttr_t *pstPipeAttr = &_stModRes.stPipeAttr[pstChnRes->u8NeedUsePipeId];

        if (pstPipeAttr->bUsed == TRUE)
        {
            DBG_ERR(458, "chn%d, need use pipe %d, but have use by chn%d \n", u32VifModuleChn, pstChnRes->u8NeedUsePipeId,
                    pstPipeAttr->u8VifChnId);
            *pu32VifPipe = MI_VIF_PIPE_ID_AUTO;
            return MI_ERR_VIF_INVALID_PARA;
        }

        pstPipeAttr->bUsed = TRUE;
        pstPipeAttr->u8VifChnId = u32VifModuleChn;
        *pu32VifPipe = pstChnRes->u8NeedUsePipeId;
    }
    else
    {
        DBG_ERR(471, "VIF chn%d, u8NeedUsePipeId %d over range %d \n", u32VifModuleChn, pstChnRes->u8NeedUsePipeId,
                MI_VIF_MAX_PIPE_NUM);
        return MI_ERR_VIF_INVALID_PARA;
    }

    if (pstDevRes->stDevAttr.eHDRType != E_MI_VIF_HDR_TYPE_OFF)
    {
        if (*pu32VifPipe == MI_VIF_MAX_PIPE_NUM - 1)
        {
            DBG_ERR(480, "vif chn%d, hdr mode %d, get pipe %d err, retry \n", u32VifModuleChn,
                    pstDevRes->stDevAttr.eHDRType, *pu32VifPipe);
            *pu32VifPipe = MI_VIF_PIPE_ID_AUTO;
            return MI_ERR_VIF_INVALID_PARA;
        }
        else
        {
            MI_U32 u32Pipe_hdr = *pu32VifPipe + 1;
            MI_VIF_PipeAttr_t *pstPipeAttr_hdr = &_stModRes.stPipeAttr[u32Pipe_hdr];

            pstPipeAttr_hdr->bUsed = TRUE;
            pstPipeAttr_hdr->u8VifChnId = u32VifModuleChn;
            pstPipeAttr_hdr->stPipePortCfg[0].u32Port_EN = TRUE;
            pstPipeAttr_hdr->stPipecfg.u32PipeEnable = TRUE;
        }
    }

    return s32Ret;
}

MI_S32 _mi_vif_CheckDevAttr(MI_VIF_DevAttr_t *pstDevAttr)
{
    MI_VIF_CHECK_POINTER(501, pstDevAttr);
    MI_VIF_CHECK_RANGE(502, pstDevAttr->eIntfMode, E_MI_VIF_MODE_BT656, E_MI_VIF_MODE_MAX, MI_ERR_VIF_INVALID_PARA);
    MI_VIF_CHECK_RANGE(503, pstDevAttr->eWorkMode, E_MI_VIF_WORK_MODE_1MULTIPLEX, E_MI_VIF_WORK_MODE_MAX, MI_ERR_VIF_INVALID_PARA);
    MI_VIF_CHECK_RANGE(504, pstDevAttr->eClkEdge, E_MI_VIF_CLK_EDGE_SINGLE_UP, E_MI_VIF_CLK_EDGE_MAX, MI_ERR_VIF_INVALID_PARA);

    if (pstDevAttr->eIntfMode == E_MI_VIF_MODE_DIGITAL_CAMERA)
    {
        MI_VIF_CHECK_RANGE(508, pstDevAttr->eDataSeq, E_MI_VIF_INPUT_DATA_VUVU, E_MI_VIF_INPUT_DATA_MAX, MI_ERR_VIF_INVALID_PARA);
    }

    return MI_SUCCESS;
}

MI_S32 _mi_vif_CheckChnPortAttr(MI_VIF_CHN u32VifChn, MI_VIF_PORT u32ChnPort, MI_VIF_ChnPortAttr_t *pstAttr)
{
    MI_VIF_CHECK_RANGE(516, pstAttr->eCapSel, E_MI_SYS_FIELDTYPE_NONE, E_MI_SYS_FIELDTYPE_NUM, MI_ERR_VIF_INVALID_PARA);
    MI_VIF_CHECK_RANGE(517, pstAttr->eScanMode, E_MI_SYS_FRAME_SCAN_MODE_PROGRESSIVE, E_MI_SYS_FRAME_SCAN_MODE_MAX, MI_ERR_VIF_INVALID_PARA);
    MI_VIF_CHECK_RANGE(518, pstAttr->ePixFormat, E_MI_SYS_PIXEL_FRAME_YUV422_YUYV, E_MI_SYS_PIXEL_FRAME_FORMAT_MAX, MI_ERR_VIF_INVALID_PARA);
    MI_VIF_CHECK_RANGE(519, pstAttr->eFrameRate, E_MI_VIF_FRAMERATE_FULL, E_MI_VIF_FRAMERATE_MAX, MI_ERR_VIF_INVALID_PARA);

    if (pstAttr->stCapRect.u16Width < 32 || pstAttr->stCapRect.u16Height < 32)
        return MI_ERR_VIF_INVALID_PARA;

    if (u32ChnPort == 0)
    {
        if (pstAttr->stDestSize.u16Height != pstAttr->stCapRect.u16Height)
        {
            DBG_ERR(528, "Port 0 stCapRect.u32Height must equal stDestSize.u32Height!\n");
            return MI_ERR_VIF_INVALID_PARA;
        }

        if (pstAttr->stDestSize.u16Width != pstAttr->stCapRect.u16Width)
        {
            DBG_ERR(534, "Port 0 stCapRect.u32Width must equal stDestSize.u32Width!\n");
            return MI_ERR_VIF_INVALID_PARA;
        }
    }
    else if (u32ChnPort == 1)
    {
        if (pstAttr->stDestSize.u16Width > pstAttr->stCapRect.u16Width)
        {
            DBG_ERR(542, "port 1 only support scaling down cap width %d, dest width %d!\n", pstAttr->stCapRect.u16Width,
                    pstAttr->stDestSize.u16Width);
            return MI_ERR_VIF_INVALID_PARA;
        }

        if (pstAttr->stDestSize.u16Height > pstAttr->stCapRect.u16Height)
        {
            DBG_ERR(548, "port 1 only support scaling down cap height %d, dest height %d!\n", pstAttr->stCapRect.u16Height,
                    pstAttr->stDestSize.u16Height);
            return MI_ERR_VIF_INVALID_PARA;
        }
    }

    return MI_SUCCESS;
}

MI_S32 _MI_VIF_PerformCallBackList(MI_VIF_DevRes_t *pstDevRes, MI_VIF_CallBackList_t *pstCallBackList)
{
    if (!CAM_OS_LIST_EMPTY(&pstCallBackList->stCBListHead))
    {
        struct CamOsListHead_t *pos = NULL;
        struct CamOsListHead_t *n = NULL;

        CAM_OS_LIST_FOR_EACH_SAFE(pos, n, &pstCallBackList->stCBListHead)
        {
            MI_VIF_InternalCallBackParam_t *pstCallBackParam = NULL;

            pstCallBackParam = CAM_OS_LIST_ENTRY(pos, MI_VIF_InternalCallBackParam_t, stCallBackList);
            if (pstCallBackParam)
            {
                CamOsSpinLock(&pstCallBackList->stCBSpinLock);
                VIF_DEV_DBG(pstDevRes->u8DevId, VIF_DBG_LEVEL_BUFF, 570, "pfnCallBackFunc %p, data %llu \n",
                            pstCallBackParam->stCallBackParam.pfnCallBackFunc, pstCallBackParam->stCallBackParam.u64Data);
                pstCallBackParam->stCallBackParam.pfnCallBackFunc(pstCallBackParam->stCallBackParam.u64Data);
                CamOsSpinUnlock(&pstCallBackList->stCBSpinLock);
            }
        }
    }

    return MI_SUCCESS;
}

void _MI_ISR_FrameEndCallback(MHal_VIF_CHN u32VifChn, MHal_VIF_EventType_e eType, MHal_VIF_RingBufElm_t *pstFbInfo,
                              void *pPrivateData)
{
    MI_VIF_DevRes_t *pstDevRes = (MI_VIF_DevRes_t *)pPrivateData;

    if (pstDevRes && pstDevRes->bInit)
    {
        mi_sys_NotifyWakeupISREvent(pstDevRes->hMiDev, 0);
        _MI_VIF_PerformCallBackList(pstDevRes, &pstDevRes->stCallBackList[E_MI_VIF_IRQ_FRAMEEND]);
    }
}

void _MI_ISR_FrameStartCallback(MHal_VIF_CHN u32VifChn, MHal_VIF_EventType_e eType, MHal_VIF_RingBufElm_t *pstFbInfo,
                                void *pPrivateData)
{
    MI_VIF_DevRes_t *pstDevRes = (MI_VIF_DevRes_t *)pPrivateData;

    if (eType != E_VIF_EVENT_FRAME_START)
    {
        DBG_ERR(599, "VIF callback type %d, not frame start(%d) err \n", eType, E_VIF_EVENT_FRAME_START);
    }

    if (pstDevRes && pstDevRes->bInit)
    {
        MI_VIF_DevRes_t *pstMainDevRes = &_stModRes.stDevRes[pstDevRes->u8MainDevId];

        pstDevRes->u32ISRNum++;
        VIF_DEV_DBG(pstDevRes->u8DevId, VIF_DBG_LEVEL_ISR, 606, "DevId %d, isr num %d \n", pstDevRes->u8DevId,
                    pstDevRes->u32ISRNum);
        mi_sys_NotifyWakeupISREvent(pstMainDevRes->hMiDev, 0);
        _MI_VIF_PerformCallBackList(pstDevRes, &pstDevRes->stCallBackList[E_MI_VIF_IRQ_FRAMESTART]);
    }
}

void _MI_ISR_FrameLineCountCallback(MHal_VIF_CHN u32VifChn, MHal_VIF_EventType_e eType, MHal_VIF_RingBufElm_t *pstFbInfo,
                                    void *pPrivateData)
{
    MI_VIF_DevRes_t *pstDevRes = (MI_VIF_DevRes_t *)pPrivateData;

    if (pstDevRes && pstDevRes->bInit)
    {
        MI_U64 time;

        VIF_GET_TIME_US(time);
        DBG_INFO(621, "callback ts %llu\n", time);
        mi_sys_NotifyWakeupISREvent(pstDevRes->hMiDev, 0);
        _MI_VIF_PerformCallBackList(pstDevRes, &pstDevRes->stCallBackList[E_MI_VIF_IRQ_LINEHIT]);
    }
}

void _MI_ISR_FifoFullCallback(MHal_VIF_CHN u32VifChn, MHal_VIF_EventType_e eType, MHal_VIF_RingBufElm_t *pstFbInfo,
                              void *pPrivateData)
{
    MI_VIF_DevRes_t *pstDevRes = (MI_VIF_DevRes_t *)pPrivateData;

    if (pstDevRes && pstDevRes->bInit)
    {
        MI_U64 time;

        VIF_GET_TIME_US(time);
        DBG_INFO(637, "callback ts %llu\n", time);
        _stModRes.bNeedVifReset = TRUE;
        _stModRes.u32RestVifChn = u32VifChn * MI_VIF_MAX_CHN_NUM_PER_DEV;
        mi_sys_NotifyWakeupISREvent(pstDevRes->hMiDev, 0);
    }
}

static void mi_vif_timer_func(unsigned long data)
{
    MI_VIF_DevRes_t *pstDevRes = (MI_VIF_DevRes_t *)data;

    if (pstDevRes && pstDevRes->bInit)
    {
        pstDevRes->u32ISRNum++;
        mi_sys_NotifyWakeupISREvent(pstDevRes->hMiDev, 0);

        if (pstDevRes->u32ISRNum <= 5 || pstDevRes->bUseTimer == TRUE)
        {
            CamOsTimerModify(&pstDevRes->vif_fake_isr, 10);
        }
        else
        {
            CamOsTimerDelete(&pstDevRes->vif_fake_isr);
        }
    }
}

static void _mi_vif_DebugWriteFile(MI_U8 *pu8Name, MI_U8 *pu8Buf, MI_U32 u32Len, MI_U32 u32Offset)
{
    struct file *fp = NULL;
    mm_segment_t fs;

    fp = filp_open((char *)pu8Name, O_RDWR | O_CREAT, 0777);
    if (IS_ERR(fp))
    {
        DBG_ERR(676, "Open %s Faild  PTR_ERR_fp=%ld\n", pu8Name, PTR_ERR(fp));
        return;
    }

    fs = get_fs();
    set_fs(KERNEL_DS);
    fp->f_op->llseek(fp, u32Offset, SEEK_SET);

    if (u32Len != vfs_write(fp, (char *)pu8Buf, u32Len, &fp->f_pos))
    {
        DBG_ERR(686, "fwrite %s failed\n", pu8Name);
    }
    else
    {
        DBG_WRN(690, "dump file(%s) v1 ok ..............[len:%d]\n", pu8Name, u32Len);
    }

    set_fs(fs);
    filp_close(fp, NULL);
}

static void _mi_vif_DumpFrame(MI_VIF_DevRes_t *pDevCtx, MI_VIF_PortRes_t *pPortCtx, MI_SYS_BufInfo_t *pstBufInfo)
{
    MI_U8 aName[128];
    MI_U64 u64Time = 0;
    MI_U8 *pBuffer = NULL;
    MI_U8 i = 0, u8Buffnum = 0;
    MI_U32 u32Stride = 0;
    MI_U16 u16Height = 0;
    MI_SYS_PixelFormat_e ePixel = E_MI_SYS_PIXEL_FRAME_FORMAT_MAX;
    MI_U32 u32BuffSize = 0;
    MI_PHY phyaddr = 0;

    if (pPortCtx->bDumpFrame)
    {
        pPortCtx->bDumpFrame = FALSE;

        if (pstBufInfo->eBufType == E_MI_SYS_BUFDATA_FRAME)
        {
            u32Stride = pstBufInfo->stFrameData.u32Stride[0];
            u16Height = pstBufInfo->stFrameData.u16Height;
            u32BuffSize = pstBufInfo->stFrameData.u32BufSize;
            ePixel = pstBufInfo->stFrameData.ePixelFormat;
            phyaddr = pstBufInfo->stFrameData.phyAddr[0];
            u8Buffnum = 1;
        }
        else if (pstBufInfo->eBufType == E_MI_SYS_BUFDATA_MULTIPLANE)
        {
            u32Stride = pstBufInfo->stFrameDataMultiPlane.stSubPlanes[0].u16Stride[0];
            u16Height = pstBufInfo->stFrameDataMultiPlane.stSubPlanes[0].u16Height;
            u32BuffSize = pstBufInfo->stFrameDataMultiPlane.stSubPlanes[0].u32BufSize;
            ePixel = pstBufInfo->stFrameDataMultiPlane.stSubPlanes[0].ePixelFormat;
            phyaddr = pstBufInfo->stFrameDataMultiPlane.stSubPlanes[0].phyAddr[0];
            u8Buffnum = pstBufInfo->stFrameDataMultiPlane.u8SubPlaneNum;
        }

        for (i = 0; i < u8Buffnum; i++)
        {
            VIF_GET_TIME_US(u64Time);
            if (pDevCtx->stDevAttr.eHDRType == E_MI_VIF_HDR_TYPE_OFF)
            {
                sprintf((char *)aName, "%s/mi_vif_%dx%d_Pixel%d_%llu.raw", pPortCtx->s8DumpPath, u32Stride, u16Height,
                        ePixel, u64Time);
                pBuffer = mi_sys_Vmap(phyaddr, u32BuffSize, FALSE);
                _mi_vif_DebugWriteFile(aName, pBuffer, u32BuffSize, 0);
                mi_sys_UnVmap(pBuffer);
            }
            else
            {
                MI_U32 u32Stride = pstBufInfo->stFrameData.u32Stride[0];
                MI_U32 u32Size = u32Stride * pPortCtx->stChnPortAttr.stCapRect.u16Height;

                sprintf((char *)aName, "%s/mi_vif_%dx%d_Pixel%d_Hdr1_%llu.raw", pPortCtx->s8DumpPath, u32Stride,
                        u16Height, ePixel, u64Time);
                pBuffer = mi_sys_Vmap(phyaddr, u32BuffSize, FALSE);
                _mi_vif_DebugWriteFile(aName, pBuffer, u32Size, 0);
                mi_sys_UnVmap(pBuffer);

                sprintf((char *)aName, "%s/mi_vif_%dx%d_Pixel%d_Hdr2_%llu.raw", pPortCtx->s8DumpPath,
                        pstBufInfo->stFrameData.u32Stride[0], pstBufInfo->stFrameData.u16Height,
                        pstBufInfo->stFrameData.ePixelFormat, u64Time);
                pBuffer = mi_sys_Vmap(phyaddr + u32Size, u32Size, FALSE);
                _mi_vif_DebugWriteFile(aName, pBuffer, u32Size, 0);
                mi_sys_UnVmap(pBuffer);
            }
        }
    }
}

static MI_S32 _MI_VIF_TransPixelFormatToBayerId(MI_SYS_PixelFormat_e eSysPixelFormat, MI_SYS_BayerId_e *peBayerId,
                                                            MI_SYS_DataPrecision_e *peBitMode)
{
    MI_S32 s32Ret = MI_SUCCESS;

    if (eSysPixelFormat >= E_MI_SYS_PIXEL_FRAME_RGB_BAYER_BASE)
    {
        *peBitMode = (eSysPixelFormat - E_MI_SYS_PIXEL_FRAME_RGB_BAYER_BASE) / E_MI_SYS_PIXEL_BAYERID_MAX;
        *peBayerId = (eSysPixelFormat - E_MI_SYS_PIXEL_FRAME_RGB_BAYER_BASE) % E_MI_SYS_PIXEL_BAYERID_MAX;
        DBG_ENTER(777, "*peBitMode=%d, *peBayerId =%d\n", *peBitMode, *peBayerId);
    }
    else
    {
        DBG_ERR(770, "sys Pixel %d err\n", eSysPixelFormat);
        s32Ret = MI_ERR_VIF_NOT_SUPPORT;
    }

    return s32Ret;
}

static MI_S32 _MI_VIF_TransMIPixelFrmotToMhal(MI_SYS_BayerId_e eBayerId, MI_SYS_DataPrecision_e eBitMode,
                                                           MHalPixelFormat_e *peMhalPixel, MHalDataPrecision_e *peMhalPre)
{
    MI_S32 s32Ret = MI_SUCCESS;

    switch (eBayerId)
    {
        case E_MI_SYS_PIXEL_BAYERID_RG:
            *peMhalPixel = E_MHAL_PIXEL_FRAME_RGB_BAYER_RG;
            break;
        case E_MI_SYS_PIXEL_BAYERID_GR:
            *peMhalPixel = E_MHAL_PIXEL_FRAME_RGB_BAYER_GR;
            break;
        case E_MI_SYS_PIXEL_BAYERID_BG:
            *peMhalPixel = E_MHAL_PIXEL_FRAME_RGB_BAYER_BG;
            break;
        case E_MI_SYS_PIXEL_BAYERID_GB:
            *peMhalPixel = E_MHAL_PIXEL_FRAME_RGB_BAYER_GB;
            break;
        case E_MI_SYS_PIXEL_RGBIR_R0:
            *peMhalPixel = E_MHAL_PIXEL_FRAME_RGBIR_R0;
            break;
        case E_MI_SYS_PIXEL_RGBIR_G0:
            *peMhalPixel = E_MHAL_PIXEL_FRAME_RGBIR_G0;
            break;
        case E_MI_SYS_PIXEL_RGBIR_B0:
            *peMhalPixel = E_MHAL_PIXEL_FRAME_RGBIR_B0;
            break;
        case E_MI_SYS_PIXEL_RGBIR_G1:
            *peMhalPixel = E_MHAL_PIXEL_FRAME_RGBIR_G1;
            break;
        case E_MI_SYS_PIXEL_RGBIR_G2:
            *peMhalPixel = E_MHAL_PIXEL_FRAME_RGBIR_G2;
            break;
        case E_MI_SYS_PIXEL_RGBIR_I0:
            *peMhalPixel = E_MHAL_PIXEL_FRAME_RGBIR_I0;
            break;
        case E_MI_SYS_PIXEL_RGBIR_G3:
            *peMhalPixel = E_MHAL_PIXEL_FRAME_RGBIR_G3;
            break;
        case E_MI_SYS_PIXEL_RGBIR_I1:
            *peMhalPixel = E_MHAL_PIXEL_FRAME_RGBIR_I1;
            break;
        default:
            DBG_ERR(823, "sys pixel format %d err\n", eBayerId);
            s32Ret = MI_ERR_VIF_NOT_SUPPORT;
            break;
    }

    switch (eBitMode)
    {
        case E_MI_SYS_DATA_PRECISION_8BPP:
            *peMhalPre = E_MHAL_DATA_PRECISION_8BPP;
            break;
        case E_MI_SYS_DATA_PRECISION_10BPP:
            *peMhalPre = E_MHAL_DATA_PRECISION_10BPP;
            break;
        case E_MI_SYS_DATA_PRECISION_12BPP:
            *peMhalPre = E_MHAL_DATA_PRECISION_12BPP;
            break;
        case E_MI_SYS_DATA_PRECISION_14BPP:
            *peMhalPre = E_MHAL_DATA_PRECISION_14BPP;
            break;
        case E_MI_SYS_DATA_PRECISION_16BPP:
            *peMhalPre = E_MHAL_DATA_PRECISION_16BPP;
            break;
        default:
            DBG_ERR(846, "sys eBitMode %d err\n", eBitMode);
            s32Ret = MI_ERR_VIF_NOT_SUPPORT;
            break;
    }

    return s32Ret;
}

static MI_S32 _MI_VIF_TransPixelFormatToMhal(MI_SYS_PixelFormat_e eSysPixelFormat, MHalPixelFormat_e *peMhalPixel,
                                                  MHalDataPrecision_e *peMhalPre)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_SYS_BayerId_e eBayerId = E_MI_SYS_PIXEL_BAYERID_MAX;
    MI_SYS_DataPrecision_e eBitMode = E_MI_SYS_DATA_PRECISION_MAX;

    if (eSysPixelFormat == E_MI_SYS_PIXEL_FRAME_YUV422_YUYV || eSysPixelFormat == E_MI_SYS_PIXEL_FRAME_YUV422_UYVY
        || eSysPixelFormat == E_MI_SYS_PIXEL_FRAME_YUV422_YVYU || eSysPixelFormat == E_MI_SYS_PIXEL_FRAME_YUV422_VYUY
        || eSysPixelFormat == E_MI_SYS_PIXEL_FRAME_YUV_SEMIPLANAR_420)
    {
        *peMhalPixel = (MHalPixelFormat_e)eSysPixelFormat;
        *peMhalPre = E_MHAL_DATA_PRECISION_16BPP;
    }
    else
    {
        s32Ret = _MI_VIF_TransPixelFormatToBayerId(eSysPixelFormat, &eBayerId, &eBitMode);
        if (s32Ret != MI_SUCCESS)
        {
            DBG_ERR(873, "Trans pixelformat %d To BayerId Fail\n", eSysPixelFormat);
        }

        s32Ret = _MI_VIF_TransMIPixelFrmotToMhal(eBayerId, eBitMode, peMhalPixel, peMhalPre);
        if (s32Ret != MI_SUCCESS)
        {
            DBG_ERR(879, "Trans bayerid %d, bitmode %d To mhal Fail\n", eBayerId, eBitMode);
            return MI_ERR_VIF_NOT_SUPPORT;
        }
    }

    return s32Ret;
}

MI_S32 _mi_vif_Unmask(MI_U32 u32DevId, MI_U32 u32VifModuleChnId)
{
    MI_U32 u32VifChnIdInDev = MI_VIF_GET_CHN_ID_PER_DEV(u32VifModuleChnId);
    MI_VIF_DevRes_t *pstMainDevRes = NULL;
    MI_VIF_ChnRes_t *pstChnRes = NULL;
    MI_S32 s32Ret = MI_SUCCESS;
    MI_BOOL bVifMask = FALSE;

    CamOsMutexLock(&_stModRes.stMutex);

    if (_stModRes.bAllPipeNeedUnmaskTogether == TRUE)
    {
        MI_U8 u8DevId = 0;
        MI_U8 u8ChnId = 0;
        MI_U8 u8PortId = 0;
        MI_BOOL bHavePortNoEnable = FALSE;

        for (u8DevId = 0; u8DevId < MI_VIF_MAX_DEV_NUM; u8DevId++)
        {
            for (u8ChnId = 0; u8ChnId < MI_VIF_MAX_CHN_NUM_PER_DEV; u8ChnId++)
            {
                for (u8PortId = 0; u8PortId < MI_VIF_MAX_PORT_NUM; u8PortId++)
                {
                    MI_VIF_PortRes_t *pstPortRes = &_stModRes.stDevRes[u8DevId].astChnRes[u8ChnId].stPortRes[u8PortId];
                    MI_U32 u32PipeId = _stModRes.stDevRes[u8DevId].astChnRes[u8ChnId].u32PipeId;

                    if (pstPortRes->bEnable == TRUE)
                    {
                        if (u32PipeId < MI_VIF_MAX_PIPE_NUM)
                        {
                            MHal_VIF_PortCfg_t *pstPipePortCfg = &_stModRes.stPipeAttr[u32PipeId].stPipePortCfg[u8PortId];

                            if (pstPipePortCfg->u32Port_EN == FALSE)
                            {
                                bHavePortNoEnable = TRUE;
                                break;
                            }
                        }
                        else
                        {
                            bHavePortNoEnable = TRUE;
                        }
                    }
                }
            }
        }

        if (bHavePortNoEnable == FALSE)
        {
            for (u8DevId = 0; u8DevId < MI_VIF_MAX_DEV_NUM; u8DevId++)
            {
                MI_VIF_DevRes_t *pstMainDevRes = &_stModRes.stDevRes[u8DevId];

                for (u8ChnId = 0; u8ChnId < MI_VIF_MAX_CHN_NUM_PER_DEV; u8ChnId++)
                {
                    MI_U32 u32PipeId = pstMainDevRes->astChnRes[u8ChnId].u32PipeId;

                    if (u32PipeId < MI_VIF_MAX_PIPE_NUM)
                    {
                        MI_VIF_PipeAttr_t *pstPipeAttr = &_stModRes.stPipeAttr[u32PipeId];
                        MI_VIF_ChnRes_t *pstChnRes = &pstMainDevRes->astChnRes[u8ChnId];

                        if (pstPipeAttr->stPipecfg.u32PipeEnable == TRUE && pstChnRes->bNeedVifUnmask == TRUE)
                        {
                            MI_U32 u32VifModuleChnId = MI_VIF_GET_MODULE_CHN_ID(u8DevId, u8ChnId);

                            MHal_VIF_GetInputMask(u32VifModuleChnId, &bVifMask);
                            if (bVifMask == TRUE)
                            {
                                DBG_KMSG(1041, "MHal_VIF_InputMask:vif channel %d  FALSE\n", u32VifModuleChnId);
                                if (MHAL_SUCCESS != MHal_VIF_InputMask(u32VifModuleChnId, FALSE))
                                {
                                    DBG_ERR(1044, "vif chn %d, unmask fail\n", u32VifModuleChnId);
                                }
                                else
                                    pstChnRes->bNeedVifUnmask = FALSE;
                            }
                        }
                    }
                }
            }
        }
    }
    else
    {
        pstMainDevRes = &_stModRes.stDevRes[u32DevId];
        pstChnRes = &pstMainDevRes->astChnRes[u32VifChnIdInDev];
        if (pstChnRes->bNeedVifUnmask == TRUE)
        {
            MHal_VIF_GetInputMask(u32VifModuleChnId, &bVifMask);
            if (bVifMask == TRUE)
            {
                DBG_KMSG(1063, "MHal_VIF_InputMask:vif channel %d  FALSE\n", u32VifModuleChnId);
                if (MHAL_SUCCESS != MHal_VIF_InputMask(u32VifModuleChnId, FALSE))
                {
                    DBG_ERR(1066, "vif chn %d, unmask fail\n", u32VifModuleChnId);
                    s32Ret = -1;
                }
                else
                    pstChnRes->bNeedVifUnmask = FALSE;
            }
        }
    }

    CamOsMutexUnlock(&_stModRes.stMutex);

    return s32Ret;
}

static MI_S32 _MI_VIF_AdjustFuncRewindStatus(MI_U64 *pu64LastRewindTime, MI_BOOL *pbOverTime)
{
    MI_U64 u64CurrentTime = 0, u64DiffTime = 0;

    if (*pu64LastRewindTime == 0)
    {
        VIF_GET_TIME_US(*pu64LastRewindTime);
    }
    VIF_GET_TIME_US(u64CurrentTime);

    u64DiffTime = u64CurrentTime > *pu64LastRewindTime ? u64CurrentTime - *pu64LastRewindTime :
                                                        *pu64LastRewindTime - u64CurrentTime;
    if (u64DiffTime > MI_VIF_MAX_REWIND_TIME_US)
    {
        *pbOverTime = TRUE;
        *pu64LastRewindTime = 0;
        DBG_WRN(1098, "rewind over time %d us\n", MI_VIF_MAX_REWIND_TIME_US);
    }
    else
    {
        *pbOverTime = FALSE;
    }

    return MI_SUCCESS;
}

static MI_BOOL _MI_VIF_CheckVpeHasEnqueued(MI_VIF_DevRes_t *pstDevRes, mi_sys_ChnOutputTaskInfo_t *pstOutputTask)
{
    MI_BOOL bEnqueued = FALSE;
    MI_U64 u64SidebandMsg = 0;

    if (pstOutputTask->pastOutputPortBufInfo[0] != NULL
        && pstOutputTask->pastOutputPortBufInfo[0]->eBufType == E_MI_SYS_BUFDATA_FRAME
        && pstOutputTask->pastOutputPortBufInfo[0]->stFrameData.ePhylayoutType == REALTIME_FRAME_DATA)
    {
        mi_sys_GetOutputPortSidebandMsg(pstDevRes->hMiDev, pstOutputTask->u32ChnId, 0, 0, &u64SidebandMsg);
        if ((u64SidebandMsg >> 61) == 4)
            bEnqueued = u64SidebandMsg & 1;
    }
    else
    {
        bEnqueued = TRUE;
    }

    return bEnqueued;
}

static MI_S32 MI_VIF_IMPL_CheckBindModeSupport(MI_VIF_WorkMode_e eDevWorkMode, MI_U32 u32BindMode)
{
    MHal_VIF_PortWorkMode_e eTransWorkMode;
    MHal_VIF_PortWorkMode_e ePortWorkMode;

    if (eDevWorkMode == E_MI_VIF_WORK_MODE_1MULTIPLEX || eDevWorkMode == E_MI_VIF_WORK_MODE_2MULTIPLEX
        || eDevWorkMode == E_MI_VIF_WORK_MODE_4MULTIPLEX || eDevWorkMode == E_MI_VIF_WORK_MODE_RGB_FRAMEMODE)
    {
        eTransWorkMode = E_MHAL_VIF_PORT_WORK_MODE_FRAMEMODE;
    }
    else if (eDevWorkMode == E_MI_VIF_WORK_MODE_RGB_REALTIME)
    {
        eTransWorkMode = E_MHAL_VIF_PORT_WORK_MODE_REALTIME;
    }
    else
    {
        DBG_ERR(1148, "DevWorkMode %d not support \n", eDevWorkMode);
        return MI_ERR_VIF_NOT_SUPPORT;
    }

    ePortWorkMode = u32BindMode == E_MI_SYS_BIND_TYPE_REALTIME ? E_MHAL_VIF_PORT_WORK_MODE_REALTIME : E_MHAL_VIF_PORT_WORK_MODE_FRAMEMODE;
    if (eTransWorkMode != ePortWorkMode)
    {
        DBG_WRN(1155, "transDevWorkmode %d, portworkmode %d, not support different \n", eTransWorkMode, ePortWorkMode);
        return MI_ERR_VIF_NOT_SUPPORT;
    }

    return MI_SUCCESS;
}

static mi_sys_TaskStatus_e _MI_VIF_EnqueueOutputTaskDev(struct MHAL_CMDQ_CmdqInterface_s *pstMHALCMDQ,
                                                        mi_sys_ChnOutputTaskInfo_t *pstOutputTask, void *pUsrData)
{
    MI_VIF_DevRes_t *pstMainDevRes = (MI_VIF_DevRes_t *)pUsrData;
    MI_U32 u32PortIndex = 0;
    MI_VIF_CHN u32VifChnNumInDev = MI_VIF_GET_CHN_ID_PER_DEV(pstOutputTask->u32ChnId);
    MI_U32 u32BufCnt = 0;
    MI_U8 u8DevId = 0;
    MI_U8 u8BufferId = 0;
    MI_BOOL bHasBuff = FALSE;
    MI_BOOL bAllFrameRateCtl = TRUE;
    MI_VIF_ChnRes_t *pstMainChnRes = &pstMainDevRes->astChnRes[u32VifChnNumInDev];
    mi_sys_TaskStatus_e eEnqueueOutputTaskStatus = E_MI_SYS_TASK_RUNING;

    pstMainDevRes->u32EnqueCnt++;
    VIF_DEV_DBG(pstMainDevRes->u8DevId, VIF_DBG_LEVEL_FLOW, 1184, "flow dev %d, enquecnt %d \n", pstMainDevRes->u8DevId,
                pstMainDevRes->u32EnqueCnt);

    if (pstOutputTask == NULL)
    {
        VIF_DEV_DBG(pstMainDevRes->u8DevId, VIF_DBG_LEVEL_DEV, 1189, "dev %d, output task null \n", pstMainDevRes->u8DevId);
        return E_MI_SYS_TASK_RETRY_LATER;
    }

    pstMainDevRes->u32AsyncLastIsrNum = pstMainDevRes->u32ISRNum;

    MI_VIF_CHN_DOWN_READ(1195, pstMainChnRes);

    if (pstMainChnRes->bEnable == FALSE)
    {
        VIF_DEV_DBG(pstMainDevRes->u8DevId, VIF_DBG_LEVEL_DEV, 1200, "dev %d chn %d, enable %d \n", pstMainDevRes->u8DevId,
                    u32VifChnNumInDev, pstMainChnRes->bEnable);
        eEnqueueOutputTaskStatus = E_MI_SYS_TASK_RETRY_LATER;
        goto EXIT;
    }

    if (_stModRes.stDevRes[u8DevId].astChnRes[u32VifChnNumInDev].bNeedVifUnmask == TRUE
        && _MI_VIF_CheckVpeHasEnqueued(pstMainDevRes, pstOutputTask) == FALSE)
    {
        VIF_DEV_DBG(pstMainDevRes->u8DevId, VIF_DBG_LEVEL_DEV, 1212, "dev %d vpe has not enqueue\n", pstMainDevRes->u8DevId);
        eEnqueueOutputTaskStatus = E_MI_SYS_TASK_RETRY_LATER;
        goto EXIT;
    }

    for (u32PortIndex = 0; u32PortIndex < MI_VIF_MAX_PORT_NUM; u32PortIndex++)
    {
        MI_VIF_PortRes_t *pstPortRes = &pstMainChnRes->stPortRes[u32PortIndex];

        if (pstOutputTask->pastOutputPortBufInfo[u32PortIndex] != NULL)
        {
            bHasBuff = TRUE;
        }
        else
        {
            pstPortRes->u32GetFailCount++;
            bAllFrameRateCtl |= pstOutputTask->bOutputPortMaskedByFrmrateCtrl[u32PortIndex];
        }

        if (pstPortRes->u32BindMode != 0 && pstPortRes->bFrc == FALSE)
        {
            pstPortRes->bFrc = pstOutputTask->bOutputPortMaskedByFrmrateCtrl[u32PortIndex];
        }
    }

    for (u8DevId = 0; u8DevId < MI_VIF_MAX_DEV_NUM; u8DevId++)
    {
        MI_VIF_DevRes_t *pstSubDevRes = &_stModRes.stDevRes[u8DevId];
        MI_VIF_ChnRes_t *pstSubChnRes = &pstSubDevRes->astChnRes[u32VifChnNumInDev];
        MI_U32 u32VifModuleChnId = MI_VIF_GET_MODULE_CHN_ID(u8DevId, u32VifChnNumInDev);

        if (!(pstMainDevRes->stDevAttr.u32DevStitchMask & (1 << u8DevId)))
        {
            VIF_DEV_DBG(pstMainDevRes->u8DevId, VIF_DBG_LEVEL_DEV, 1252, "maindev %d, subDev %d & map %d \n",
                        pstMainDevRes->u8DevId, u8DevId, pstMainDevRes->stDevAttr.u32DevStitchMask);
            continue;
        }

        for (u32PortIndex = 0; u32PortIndex < MI_VIF_MAX_PORT_NUM; u32PortIndex++)
        {
            MI_VIF_PortRes_t *pstPortRes = &pstSubChnRes->stPortRes[u32PortIndex];
            MI_U16 u16BuffWidth = 0;
            MI_U16 u16Buffheight = 0;
            MI_U16 u16BuffStride[3] = {0};
            MI_PHY phyAddr[3] = {0};
            MI_U32 u32BufferSize = 0;
            MI_SYS_PixelFormat_e eBuffPixel = E_MI_SYS_PIXEL_FRAME_FORMAT_MAX;
            MHal_VIF_RingBufElm_t stFbInfo;
            MI_U32 eVifWorkMode = 0;
            MI_SYS_FrameData_PhySignalType ePhylayoutType;
            MS_S32 s32MhalRet = MHAL_SUCCESS;

            memset(&stFbInfo, 0, sizeof(stFbInfo));

            if (pstMainChnRes->stPortRes[u32PortIndex].u32BindMode == 0)
                pstMainChnRes->stPortRes[u32PortIndex].u32BindMode = E_MI_SYS_BIND_TYPE_FRAME_BASE;
            eVifWorkMode = pstMainChnRes->stPortRes[u32PortIndex].u32BindMode;

            if (pstOutputTask->pastOutputPortBufInfo[u32PortIndex] != NULL)
            {
                if (pstOutputTask->pastOutputPortBufInfo[u32PortIndex]->eBufType == E_MI_SYS_BUFDATA_FRAME)
                {
                    u16BuffWidth = pstOutputTask->pastOutputPortBufInfo[u32PortIndex]->stFrameData.u16Width;
                    u16Buffheight = pstOutputTask->pastOutputPortBufInfo[u32PortIndex]->stFrameData.u16Height
                                    - pstPortRes->u32OutputExtHeight;
                    u16BuffStride[0] = pstOutputTask->pastOutputPortBufInfo[u32PortIndex]->stFrameData.u32Stride[0];
                    u16BuffStride[1] = pstOutputTask->pastOutputPortBufInfo[u32PortIndex]->stFrameData.u32Stride[1];
                    eBuffPixel = pstOutputTask->pastOutputPortBufInfo[u32PortIndex]->stFrameData.ePixelFormat;
                    phyAddr[0] = pstOutputTask->pastOutputPortBufInfo[u32PortIndex]->stFrameData.phyAddr[0];
                    phyAddr[1] = pstOutputTask->pastOutputPortBufInfo[u32PortIndex]->stFrameData.phyAddr[1];
                    ePhylayoutType = pstOutputTask->pastOutputPortBufInfo[u32PortIndex]->stFrameData.ePhylayoutType;

                    pstOutputTask->pastOutputPortBufInfo[u32PortIndex]->stFrameData.stContentCropWindow.u16X = 0;
                    pstOutputTask->pastOutputPortBufInfo[u32PortIndex]->stFrameData.stContentCropWindow.u16Y = 0;
                    pstOutputTask->pastOutputPortBufInfo[u32PortIndex]->stFrameData.stContentCropWindow.u16Width = u16BuffWidth;
                    pstOutputTask->pastOutputPortBufInfo[u32PortIndex]->stFrameData.stContentCropWindow.u16Height = u16Buffheight;
                }
                else if (pstOutputTask->pastOutputPortBufInfo[u32PortIndex]->eBufType == E_MI_SYS_BUFDATA_MULTIPLANE)
                {
                    u16BuffWidth = pstOutputTask->pastOutputPortBufInfo[u32PortIndex]->stFrameDataMultiPlane.stSubPlanes[u8BufferId].u16Width;
                    u16Buffheight = pstOutputTask->pastOutputPortBufInfo[u32PortIndex]->stFrameDataMultiPlane.stSubPlanes[u8BufferId].u16Height
                                    - pstPortRes->u32OutputExtHeight;
                    u16BuffStride[0] = pstOutputTask->pastOutputPortBufInfo[u32PortIndex]->stFrameDataMultiPlane.stSubPlanes[u8BufferId].u16Stride[0];
                    u16BuffStride[1] = pstOutputTask->pastOutputPortBufInfo[u32PortIndex]->stFrameDataMultiPlane.stSubPlanes[u8BufferId].u16Stride[1];
                    eBuffPixel = pstOutputTask->pastOutputPortBufInfo[u32PortIndex]->stFrameDataMultiPlane.stSubPlanes[u8BufferId].ePixelFormat;
                    phyAddr[0] = pstOutputTask->pastOutputPortBufInfo[u32PortIndex]->stFrameDataMultiPlane.stSubPlanes[u8BufferId].phyAddr[0];
                    phyAddr[1] = pstOutputTask->pastOutputPortBufInfo[u32PortIndex]->stFrameDataMultiPlane.stSubPlanes[u8BufferId].phyAddr[1];
                    ePhylayoutType = NORMAL_FRAME_DATA;
                }
                u32BufferSize = pstOutputTask->pastOutputPortBufInfo[u32PortIndex]->stFrameData.u32BufSize;

                if (MI_SUCCESS != MI_VIF_IMPL_CheckBindModeSupport(pstMainDevRes->stDevAttr.eWorkMode, eVifWorkMode))
                {
                    DBG_ERR(1329, "Dev %d, not support workmode change \n", pstMainDevRes->u8DevId);
                    eEnqueueOutputTaskStatus = E_MI_SYS_TASK_DROP;
                    goto EXIT;
                }

                if ((pstMainChnRes->stPortRes[u32PortIndex].u32BindMode == E_MI_SYS_BIND_TYPE_REALTIME && ePhylayoutType != REALTIME_FRAME_DATA)
                    || (pstMainChnRes->stPortRes[u32PortIndex].u32BindMode == E_MI_SYS_BIND_TYPE_FRAME_BASE && ePhylayoutType != NORMAL_FRAME_DATA))
                {
                    DBG_ERR(1340, "layout type %d, bindmode %d not sync err \n", ePhylayoutType,
                            pstMainChnRes->stPortRes[u32PortIndex].u32BindMode);
                    eEnqueueOutputTaskStatus = E_MI_SYS_TASK_DROP;
                    goto EXIT;
                }

                if (eVifWorkMode != E_MI_SYS_BIND_TYPE_REALTIME && pstSubDevRes->stDevAttr.eHDRType != E_MI_VIF_HDR_TYPE_OFF)
                {
                    if (pstPortRes->stChnPortAttr.stDestSize.u16Height != (u16Buffheight >> 1))
                    {
                        DBG_WRN(1350, "HDR FRAME mode Invalid output buffer height config %d, buff %d !!!\n",
                                pstPortRes->stChnPortAttr.stDestSize.u16Height, u16Buffheight);
                        eEnqueueOutputTaskStatus = E_MI_SYS_TASK_DROP;
                        goto EXIT;
                    }
                }
                else if (pstPortRes->stChnPortAttr.stDestSize.u16Height != u16Buffheight)
                {
                    DBG_WRN(1357, "Invalid output buffer height config %d, buff %d !!!\n",
                            pstPortRes->stChnPortAttr.stDestSize.u16Height, u16Buffheight);
                    eEnqueueOutputTaskStatus = E_MI_SYS_TASK_DROP;
                    goto EXIT;
                }

                if (pstPortRes->stChnPortAttr.stDestSize.u16Width != u16BuffWidth
                    || pstPortRes->stChnPortAttr.ePixFormat != eBuffPixel)
                {
                    DBG_WRN(1365, "Invalid output buffer width/height for VIF output buf!!!\n");
                    eEnqueueOutputTaskStatus = E_MI_SYS_TASK_DROP;
                    goto EXIT;
                }
            }

            if (eVifWorkMode != E_MI_SYS_BIND_TYPE_REALTIME && pstPortRes->bEnable == TRUE && phyAddr[0] != 0)
            {
                stFbInfo.u64PhyAddr[0] = phyAddr[0];
                stFbInfo.u64PhyAddr[1] = phyAddr[1];
                stFbInfo.u32Stride[0] = u16BuffStride[0];
                stFbInfo.u32Stride[1] = u16BuffStride[1];
                stFbInfo.nCropX = pstPortRes->stChnPortAttr.stCapRect.u16X;
                stFbInfo.nCropY = pstPortRes->stChnPortAttr.stCapRect.u16Y;
                stFbInfo.nCropW = pstPortRes->stChnPortAttr.stCapRect.u16Width;
                stFbInfo.nCropH = pstPortRes->stChnPortAttr.stCapRect.u16Height;
                stFbInfo.nMiPriv = (MI_U32)pstOutputTask->pastOutputPortBufInfo[u32PortIndex];
                stFbInfo.nStatus = E_VIF_BUF_INVALID;
                stFbInfo.ePixelFormat = pstPortRes->eMhalPixFormat;
                stFbInfo.eDataPrec = pstPortRes->eMhalDataPrec;

                VIF_DEV_DBG(pstMainDevRes->u8DevId, VIF_DBG_LEVEL_BUFF, 1394,
                            "MHal_VIF_QueueFrameBuffer:DevID %d,chn %d, port %d, crop(%d,%d,%d,%d),status %d, eFieldType %d, ePixelFormat %d, eDataPrec %d, MiPriv %x, fbaddr %llx, bFrc %d, bEraseBuffer %d\n",
                            pstSubDevRes->u8DevId, u32VifModuleChnId, u32PortIndex, stFbInfo.nCropX, stFbInfo.nCropY,
                            stFbInfo.nCropW, stFbInfo.nCropH, stFbInfo.nStatus, stFbInfo.eFieldType, stFbInfo.ePixelFormat,
                            stFbInfo.eDataPrec, stFbInfo.nMiPriv, stFbInfo.u64PhyAddr[0],
                            pstOutputTask->bOutputPortMaskedByFrmrateCtrl[u32PortIndex], pstPortRes->bEraseBuffer);

                if (pstPortRes->bEraseBuffer == TRUE && u32BufferSize)
                {
                    void *pbuffer = mi_sys_Vmap(phyAddr[0], u32BufferSize, FALSE);

                    if (pbuffer)
                    {
                        memset(pbuffer, 0, u32BufferSize);
                        mi_sys_UnVmap(pbuffer);
                    }
                }

                s32MhalRet = MHal_VIF_QueueFrameBuffer(u32VifModuleChnId, u32PortIndex, &stFbInfo);
                if (s32MhalRet != MHAL_SUCCESS)
                {
                    DBG_WRN(1414, "MHal_VIF_QueueFrameBuffer s32MhalRet %d, chn%d port %d\n", s32MhalRet, u32VifModuleChnId, u32PortIndex);
                    eEnqueueOutputTaskStatus = E_MI_SYS_TASK_RETRY_LATER;
                    goto EXIT;
                }
            }

            if (pstOutputTask->pastOutputPortBufInfo[u32PortIndex] != NULL)
            {
                pstPortRes->u32HalBufferHold++;
                CamOsAtomicIncReturn(&pstPortRes->stAtomTask);
            }
        }

        if (pstSubChnRes->bNeedVifUnmask == TRUE && _MI_VIF_CheckVpeHasEnqueued(pstMainDevRes, pstOutputTask))
        {
            _mi_vif_Unmask(u8DevId, u32VifModuleChnId);
        }

        u8BufferId++;
        u32BufCnt++;
        if (u8BufferId >= MI_VIF_MAX_BUFFER_NUM)
        {
            DBG_WRN(1437, "bufferid %d max %d \n", u8BufferId, MI_VIF_MAX_BUFFER_NUM);
            u8BufferId = 0;
        }
    }

    if (pstMainDevRes->u32DevMapCnt != u32BufCnt)
    {
        DBG_WRN(1444, "DevMap %d, BufCnt %d \n", pstMainDevRes->u32DevMapCnt, u32BufCnt);
    }

    if (bHasBuff == FALSE)
    {
        if (bAllFrameRateCtl == TRUE)
            eEnqueueOutputTaskStatus = E_MI_SYS_TASK_RETRY_LATER;
        else
            eEnqueueOutputTaskStatus = E_MI_SYS_TASK_RUNING;
        VIF_DEV_DBG(pstMainDevRes->u8DevId, VIF_DBG_LEVEL_DEV, 1454, "dev %d chn %d, getbuff allbuffer fail \n",
                    pstMainDevRes->u8DevId, u32VifChnNumInDev);
    }
    else
        eEnqueueOutputTaskStatus = E_MI_SYS_TASK_RUNING;

EXIT:
    if (eEnqueueOutputTaskStatus != E_MI_SYS_TASK_RETRY_LATER && bHasBuff == FALSE)
    {
        MI_BOOL bOverTime = FALSE;

        _MI_VIF_AdjustFuncRewindStatus(&pstMainChnRes->u64LastRewindTime, &bOverTime);
        if (bOverTime == TRUE)
            eEnqueueOutputTaskStatus = E_MI_SYS_TASK_RETRY_LATER;
    }
    else
    {
        pstMainChnRes->u64LastRewindTime = 0;
    }
    MI_VIF_CHN_UP_READ(1469, pstMainChnRes);

    if (eEnqueueOutputTaskStatus == E_MI_SYS_TASK_RUNING)
    {
        pstMainDevRes->u32EnqRunCnt++;
        pstOutputTask->pOutputTaskDrvPrivData = (void *)pstMainDevRes->u32EnqRunCnt;
    }

    VIF_DEV_DBG(pstMainDevRes->u8DevId, VIF_DBG_LEVEL_FLOW, 1477, "flow dev %d, ret %d \n", pstMainDevRes->u8DevId,
                eEnqueueOutputTaskStatus);

    return eEnqueueOutputTaskStatus;
}

static MI_S32 _MI_VIF_BarrierOutputTaskDev(MHAL_CMDQ_CmdqInterface_t *pstMHALCMDQ, MI_U32 u32ChannelId, void *pUsrData)
{
    MI_VIF_DevRes_t *pstDevRes = (MI_VIF_DevRes_t *)pUsrData;
    MI_VIF_ChnRes_t *pstChnRes = NULL;
    MI_VIF_CHN u32VifChnNumInDev = MI_VIF_GET_CHN_ID_PER_DEV(u32ChannelId);
    MI_S32 s32Ret = MI_SUCCESS;

    pstDevRes->u32BarrierCnt++;

    pstChnRes = &pstDevRes->astChnRes[u32VifChnNumInDev];
    MI_VIF_CHN_DOWN_READ(1492, pstChnRes);
    if (pstChnRes->bEnable == FALSE)
    {
        s32Ret = MI_ERR_VIF_NOT_SUPPORT;
        goto EXIT;
    }

EXIT:
    MI_VIF_CHN_UP_READ(1499, pstChnRes);

    return s32Ret;
}

static mi_sys_TaskStatus_e _MI_VIF_CheckOutputTaskStatusDev(MHAL_CMDQ_CmdqInterface_t *pstMHALCMDQ,
                                                            mi_sys_ChnOutputTaskInfo_t *pstOutputTask,
                                                            MI_U32 u32MillsecAfterTaskEnqueued, void *pUsrData)
{
    MI_VIF_DevRes_t *pstMainDevRes = (MI_VIF_DevRes_t *)pUsrData;
    MI_U32 u32PortIndex = 0;
    MS_S32 s32MhalRet = MHAL_SUCCESS;
    MI_VIF_CHN u32VifChnNumInDev = MI_VIF_GET_CHN_ID_PER_DEV(pstOutputTask->u32ChnId);
    MI_U8 u8DevId = 0, u8BufferID = 0;
    mi_sys_TaskStatus_e eStatus = E_MI_SYS_TASK_RUNING;
    MI_VIF_ChnRes_t *pstMainChnRes = &pstMainDevRes->astChnRes[u32VifChnNumInDev];
    MI_BOOL bPortHaveFrameMode = FALSE;
    MI_U32 u32WaitFrameDoneCntPerTask = 0;
    MI_U32 u32FrameDoneCnt = 0, u32DequeFrameCnt = 0;
    MI_BOOL bNeedDrop = FALSE;

    pstMainDevRes->u32CheckCnt++;
    MI_VIF_CHN_DOWN_READ(1518, pstMainChnRes);

    VIF_DEV_DBG(pstMainDevRes->u8DevId, VIF_DBG_LEVEL_FLOW, 1520, "flow dev %d, checkcnt %d \n", pstMainDevRes->u8DevId,
                pstMainDevRes->u32CheckCnt);

    if (_stModRes.bNeedVifReset == TRUE && _stModRes.u32RestVifChn == pstOutputTask->u32ChnId)
    {
        CamOsMutexLock(&_stModRes.stMutex);
        if (_stModRes.bNeedVifReset == TRUE)
        {
            MI_VIF_DEV u32VifDev = 0;
            MI_VIF_CHN u32VifChn = 0;

            for (u32VifDev = 0; u32VifDev < MI_VIF_MAX_DEV_NUM; u32VifDev++)
            {
                MI_VIF_DevRes_t *pstDevRes = &_stModRes.stDevRes[u32VifDev];

                for (u32VifChn = 0; u32VifChn < MI_VIF_MAX_CHN_NUM_PER_DEV; u32VifChn++)
                {
                    MI_VIF_ChnRes_t *pstChnRes = &pstDevRes->astChnRes[u32VifChn];

                    if (pstChnRes->bEnable == TRUE)
                    {
                        MI_U32 u32MhalVifChn = MI_VIF_GET_MODULE_CHN_ID(u32VifDev, u32VifChn);

                        DBG_WRN(1539, "recovery set vif %d mask\n", u32MhalVifChn);
                        MHal_VIF_InputMask(u32MhalVifChn, TRUE);
                        pstChnRes->bNeedVifUnmask = TRUE;
                    }
                }
            }

            MHal_VIF_ChnReset(_stModRes.u32RestVifChn, 0);
            MHal_VIF_ChnReset(_stModRes.u32RestVifChn, 1);
            DBG_WRN(1548, "recovery set vif %d fifo/wdma, taskchn%d\n", _stModRes.u32RestVifChn, pstOutputTask->u32ChnId);
            _stModRes.bNeedVifReset = FALSE;
        }
        CamOsMutexUnlock(&_stModRes.stMutex);

        eStatus = E_MI_SYS_TASK_RUNING;
        goto EXIT;
    }

    for (u32PortIndex = 0; u32PortIndex < MI_VIF_MAX_PORT_NUM; u32PortIndex++)
    {
        if (pstOutputTask->pastOutputPortBufInfo[u32PortIndex] != NULL)
        {
            if (pstOutputTask->pastOutputPortBufInfo[u32PortIndex]->eBufType == E_MI_SYS_BUFDATA_MULTIPLANE)
            {
                u32WaitFrameDoneCntPerTask += pstOutputTask->pastOutputPortBufInfo[u32PortIndex]->stFrameDataMultiPlane.u8SubPlaneNum;
                bPortHaveFrameMode = TRUE;
            }
            else if (pstOutputTask->pastOutputPortBufInfo[u32PortIndex]->eBufType == E_MI_SYS_BUFDATA_FRAME
                     && pstOutputTask->pastOutputPortBufInfo[u32PortIndex]->stFrameData.ePhylayoutType == NORMAL_FRAME_DATA)
            {
                u32WaitFrameDoneCntPerTask++;
                bPortHaveFrameMode = TRUE;
            }
        }
    }

    for (u8DevId = 0; u8DevId < MI_VIF_MAX_DEV_NUM; u8DevId++)
    {
        MI_VIF_DevRes_t *pstSubDevRes = &_stModRes.stDevRes[u8DevId];
        MI_VIF_ChnRes_t *pstChnRes = &pstSubDevRes->astChnRes[u32VifChnNumInDev];
        MI_U32 u32VifChnNumInModule = MI_VIF_GET_MODULE_CHN_ID(u8DevId, u32VifChnNumInDev);

        if (pstMainDevRes->stDevAttr.u32DevStitchMask & (1 << u8DevId))
        {
            if (pstChnRes->bNeedVifUnmask == TRUE)
            {
                DBG_KMSG(1588, "MHal_VIF_InputMask:vif channel %d  FALSE\n", u32VifChnNumInModule);
                if (MHAL_SUCCESS != MHal_VIF_InputMask(u32VifChnNumInModule, FALSE))
                {
                    DBG_ERR(1591, "vif chn %d, unmask fail\n", u32VifChnNumInModule);
                }
                else
                    pstChnRes->bNeedVifUnmask = FALSE;
            }

            if (bPortHaveFrameMode == FALSE)
            {
                if ((MI_U32)pstOutputTask->pOutputTaskDrvPrivData == pstMainDevRes->u32ISRNum)
                {
                    VIF_DEV_DBG(pstMainDevRes->u8DevId, VIF_DBG_LEVEL_DEV, 1601, "privdata %d,  isr num %d \n",
                                (MI_U32)pstOutputTask->pOutputTaskDrvPrivData, pstMainDevRes->u32ISRNum);
                    eStatus = E_MI_SYS_TASK_RUNING;
                }
                else
                    eStatus = E_MI_SYS_TASK_DONE;
                goto EXIT;
            }

            for (u32PortIndex = 0; u32PortIndex < MI_VIF_MAX_PORT_NUM; u32PortIndex++)
            {
                MI_U32 u32BufferNum = 0;
                MI_VIF_PortRes_t *pstPortRes = &pstChnRes->stPortRes[u32PortIndex];

                if (pstOutputTask->pastOutputPortBufInfo[u32PortIndex] != NULL
                    && (pstOutputTask->pastOutputPortBufInfo[u32PortIndex]->eBufType == E_MI_SYS_BUFDATA_MULTIPLANE
                        || pstOutputTask->pastOutputPortBufInfo[u32PortIndex]->stFrameData.ePhylayoutType == NORMAL_FRAME_DATA))
                {
                    if (pstPortRes->bEnable == TRUE)
                    {
                        s32MhalRet = MHal_VIF_QueryFrames(u32VifChnNumInModule, u32PortIndex, &u32BufferNum);
                        VIF_DEV_DBG(pstMainDevRes->u8DevId, VIF_DBG_LEVEL_BUFF, 1623,
                                    "MHal_VIF_QueryFrames DevId%d, chn%d, port%d, buffer num %d ret %d atom %d\n",
                                    pstSubDevRes->u8DevId, u32VifChnNumInModule, u32PortIndex, u32BufferNum, s32MhalRet,
                                    CamOsAtomicRead(&pstPortRes->stAtomTask));
                        if (s32MhalRet == MHAL_SUCCESS && u32BufferNum > 0)
                        {
                            pstPortRes->u32QueryFrameNum = u32BufferNum;
                            u32FrameDoneCnt++;
                        }
                    }
                    else
                    {
                        bNeedDrop = TRUE;
                        u32FrameDoneCnt++;
                    }
                }
            }
        }
    }

    if (u32FrameDoneCnt == u32WaitFrameDoneCntPerTask)
    {
        for (u8DevId = 0; u8DevId < MI_VIF_MAX_DEV_NUM; u8DevId++)
        {
            MI_VIF_ChnRes_t *pstChnRes = &_stModRes.stDevRes[u8DevId].astChnRes[u32VifChnNumInDev];
            MI_VIF_DevRes_t *pstSubDevRes = &_stModRes.stDevRes[u8DevId];
            MI_VIF_CHN u32VifChnNumInModule = MI_VIF_GET_MODULE_CHN_ID(u8DevId, u32VifChnNumInDev);

            if (!(pstMainDevRes->stDevAttr.u32DevStitchMask & (1 << u8DevId)))
                continue;

            for (u32PortIndex = 0; u32PortIndex < MI_VIF_MAX_PORT_NUM; u32PortIndex++)
            {
                MHal_VIF_RingBufElm_t stFbInfo = {{0}};
                MI_VIF_PortRes_t *pstPortRes = &pstChnRes->stPortRes[u32PortIndex];

                if (pstOutputTask->pastOutputPortBufInfo[u32PortIndex] != NULL
                    && (pstPortRes->u32QueryFrameNum > 0 || pstPortRes->bEnable == FALSE))
                {
                    s32MhalRet = MHal_VIF_DequeueFrameBuffer(u32VifChnNumInModule, u32PortIndex, &stFbInfo);
                    VIF_DEV_DBG(pstMainDevRes->u8DevId, VIF_DBG_LEVEL_BUFF, 1665,
                                "MHal_VIF_DequeueFrameBuffer:DevID %d,chn%d, port%d, crop(%d,%d,%d,%d),status %d, eFieldType %d, ePixelFormat %d, eDataPrec %d, fbaddr %llx, taskaddr %llx, buffinfo %p\n",
                                pstSubDevRes->u8DevId, u32VifChnNumInModule, u32PortIndex, stFbInfo.nCropX, stFbInfo.nCropY,
                                stFbInfo.nCropW, stFbInfo.nCropH, stFbInfo.nStatus, stFbInfo.eFieldType,
                                stFbInfo.ePixelFormat, stFbInfo.eDataPrec, stFbInfo.u64PhyAddr[0],
                                pstOutputTask->pastOutputPortBufInfo[u32PortIndex]->stFrameData.phyAddr[0],
                                pstOutputTask->pastOutputPortBufInfo[u32PortIndex]);

                    if (stFbInfo.u32DropFrame)
                    {
                        bNeedDrop = TRUE;
                        VIF_DEV_DBG(pstMainDevRes->u8DevId, VIF_DBG_LEVEL_BUFF, 1672, "Dev%d, port%d dropframe %d \n",
                                    pstSubDevRes->u8DevId, u32PortIndex, stFbInfo.u32DropFrame);
                    }

                    if (s32MhalRet != MHAL_SUCCESS)
                    {
                        DBG_WRN(1677, "MHal_VIF_DequeueFrameBuffer port:%u,  Dequeue failed\n", u32PortIndex);
                        continue;
                    }

                    pstPortRes->u32QueryFrameNum--;

                    if (stFbInfo.u64MetaInfo >= pstPortRes->u64FrameCount)
                        pstOutputTask->pastOutputPortBufInfo[u32PortIndex]->u8CusFlag = pstPortRes->u32BrightnessNew;
                    else
                        pstOutputTask->pastOutputPortBufInfo[u32PortIndex]->u8CusFlag = pstPortRes->u32BrightnessLast;
                    VIF_DEV_DBG(pstMainDevRes->u8DevId, VIF_DBG_LEVEL_BUFF, 1687,
                                "u64MetaInfo %llx,u64FrameCount=%llx,u32BrightnessNew=%d,u32BrightnessLast=%d,u8CusFlag=%d\n",
                                stFbInfo.u64MetaInfo, pstPortRes->u64FrameCount, pstPortRes->u32BrightnessNew,
                                pstPortRes->u32BrightnessLast, pstOutputTask->pastOutputPortBufInfo[u32PortIndex]->u8CusFlag);

                    if (pstOutputTask->pastOutputPortBufInfo[u32PortIndex] != (MI_SYS_BufInfo_t *)stFbInfo.nMiPriv
                        && pstPortRes->bEnable == TRUE)
                    {
                        DBG_ERR(1693, "dev:%u chn:%u port%d buffer not mach  (mi:%x, mhal:%x)\n", pstSubDevRes->u8DevId,
                                pstOutputTask->u32ChnId, u32PortIndex,
                                (MI_U32)pstOutputTask->pastOutputPortBufInfo[u32PortIndex], stFbInfo.nMiPriv);
                        continue;
                    }

                    pstPortRes->u64MetaInfo = stFbInfo.u64MetaInfo;
                    pstPortRes->u64FBPts = stFbInfo.nPTS;

                    pstOutputTask->pastOutputPortBufInfo[u32PortIndex]->u64Pts = pstMainChnRes->stPortRes[u32PortIndex].u64FBPts;
                    if (pstOutputTask->pastOutputPortBufInfo[u32PortIndex]->eBufType == E_MI_SYS_BUFDATA_FRAME)
                        pstOutputTask->pastOutputPortBufInfo[u32PortIndex]->stFrameData.eFieldType = stFbInfo.eFieldType;
                    if (pstOutputTask->pastOutputPortBufInfo[u32PortIndex]->eBufType == E_MI_SYS_BUFDATA_MULTIPLANE)
                    {
                        pstOutputTask->pastOutputPortBufInfo[u32PortIndex]->stFrameDataMultiPlane.stSubPlanes[u8BufferID].u64FrameId = pstPortRes->u64MetaInfo;
                        u8BufferID++;
                    }
                    else
                    {
                        pstOutputTask->pastOutputPortBufInfo[u32PortIndex]->u64SidebandMsg = pstMainChnRes->stPortRes[u32PortIndex].u64MetaInfo;
                        pstOutputTask->pastOutputPortBufInfo[u32PortIndex]->u64SidebandMsg |= (1ULL << 60);
                    }

                    pstPortRes->u32HalBufferHold--;
                    u32DequeFrameCnt++;
                }
                else
                {
                    DBG_INFO(1720, "chn%d port%d QueryFrameNum %d\n", pstOutputTask->u32ChnId, u32PortIndex, pstPortRes->u32QueryFrameNum);
                }
            }
        }
    }

    if (u32WaitFrameDoneCntPerTask == u32FrameDoneCnt && u32FrameDoneCnt == u32DequeFrameCnt)
    {
        if (pstMainChnRes->bEnable == FALSE || bNeedDrop == TRUE)
        {
            eStatus = E_MI_SYS_TASK_DROP;
            pstMainDevRes->u32DropTaskCnt++;
        }
        else
            eStatus = E_MI_SYS_TASK_DONE;
    }
    else if (u32WaitFrameDoneCntPerTask > u32FrameDoneCnt || u32FrameDoneCnt > u32DequeFrameCnt)
    {
        eStatus = E_MI_SYS_TASK_RUNING;
    }
    else
    {
        DBG_ERR(1740, "DEV %d, DevMapCnt %d, Wait/FrameDone/dequeCntPerTask Cnt (%d,%d,%d) \n", pstMainDevRes->u8DevId,
                pstMainDevRes->u32DevMapCnt, u32WaitFrameDoneCntPerTask, u32FrameDoneCnt, u32DequeFrameCnt);
        eStatus = E_MI_SYS_TASK_DROP;
        pstMainDevRes->u32DropTaskCnt++;
    }

EXIT:
    if (bPortHaveFrameMode)
    {
        VIF_DEV_DBG(pstMainDevRes->u8DevId, VIF_DBG_LEVEL_FLOW, 1751, "flow dev %d, ret %d, wait/framedone/deque cnt(%d,%d,%d)\n",
                    pstMainDevRes->u8DevId, eStatus, u32WaitFrameDoneCntPerTask, u32FrameDoneCnt, u32DequeFrameCnt);
    }
    else
        VIF_DEV_DBG(pstMainDevRes->u8DevId, VIF_DBG_LEVEL_FLOW, 1755, "flow dev %d, ret %d, privdata/isrnum(%d,%d)\n",
                    pstMainDevRes->u8DevId, eStatus, (MI_U32)pstOutputTask->pOutputTaskDrvPrivData, pstMainDevRes->u32ISRNum);

    MI_VIF_CHN_UP_READ(1757, pstMainChnRes);

    return eStatus;
}

static mi_sys_TaskStatus_e _MI_VIF_DequeueOutputTaskDev(MHAL_CMDQ_CmdqInterface_t *pstMHALCMDQ,
                                                        mi_sys_ChnOutputTaskInfo_t *pstOutputTask, void *pUsrData)
{
    MI_VIF_DevRes_t *pstDevRes = (MI_VIF_DevRes_t *)pUsrData;
    MI_VIF_ChnRes_t *pstMainChnRes = NULL;
    MI_U32 u32PortIndex = 0;
    MI_VIF_PortRes_t *pPortCtx = NULL;
    MI_VIF_CHN u32VifChnNumInDev = MI_VIF_GET_CHN_ID_PER_DEV(pstOutputTask->u32ChnId);
    mi_sys_TaskStatus_e eDequeueOutputTaskStatus = E_MI_SYS_TASK_DONE;
    MI_U8 u8DevId = 0;

    pstMainChnRes = &pstDevRes->astChnRes[u32VifChnNumInDev];
    pstDevRes->u32DequeCnt++;
    MI_VIF_CHN_DOWN_READ(1774, pstMainChnRes);

    for (u8DevId = 0; u8DevId < MI_VIF_MAX_DEV_NUM; u8DevId++)
    {
        MI_VIF_DevRes_t *pstSubDevRes = &_stModRes.stDevRes[u8DevId];
        MI_VIF_ChnRes_t *pstSubChnRes = &pstSubDevRes->astChnRes[u32VifChnNumInDev];

        if (!(pstDevRes->stDevAttr.u32DevStitchMask & (1 << u8DevId)))
        {
            VIF_DEV_DBG(pstDevRes->u8DevId, VIF_DBG_LEVEL_DEV, 1782, "maindev %d, subDev %d & map %d \n", pstDevRes->u8DevId,
                        u8DevId, pstDevRes->stDevAttr.u32DevStitchMask);
            continue;
        }

        for (u32PortIndex = 0; u32PortIndex < MI_VIF_MAX_PORT_NUM; u32PortIndex++)
        {
            if (pstOutputTask->pastOutputPortBufInfo[u32PortIndex] != NULL)
            {
                pPortCtx = &pstSubChnRes->stPortRes[u32PortIndex];
                if (CamOsAtomicRead(&pPortCtx->stAtomTask) <= 0)
                {
                    DBG_WRN(1793, "devId%d chn%d port%d atom<=0 \n", u8DevId, u32VifChnNumInDev, u32PortIndex);
                    eDequeueOutputTaskStatus = E_MI_SYS_TASK_DROP;
                    goto EXIT;
                }
                CamOsAtomicDecReturn(&pPortCtx->stAtomTask);

                if ((MI_U32)jiffies - pPortCtx->u32FrameCountJiffies > SSTAR_CONFIG_HZ)
                {
                    pPortCtx->u32FrameRate = pPortCtx->u32FrameCount;
                    pPortCtx->u32FrameCount = 0;
                    pPortCtx->u32FrameCountJiffies = jiffies;
                }

                pPortCtx->u32FrameCount++;
                pPortCtx->u32ProcessOutCount++;
                if (pPortCtx->u32ProcessOutCount == 1)
                    mi_sys_RecodeTimeStamp(1810, "VIF_FirstFrameDone");

                _mi_vif_DumpFrame(pstDevRes, pPortCtx, pstOutputTask->pastOutputPortBufInfo[u32PortIndex]);
            }
        }
    }

EXIT:
    MI_VIF_CHN_UP_READ(1819, pstMainChnRes);

    return eDequeueOutputTaskStatus;
}

static MI_S32 _MI_VIF_OnPollingAsyncOutputTaskConfigDev(MHAL_CMDQ_CmdqInterface_t *pstMHALCMDQ,
                                                        mi_sys_ChnTaskOutBufConfig_t *pstOutBufConfig, MI_U32 u32TimeoutMs,
                                                        void *pUsrData)
{
    MI_S32 ePollingAsyncOutputTaskkStatus = E_MI_ERR_CHN_NO_CONTENT;
    MI_U32 u32ChnID = 0, u32PortId = 0;
    MI_BOOL bNeedAllocBuf = FALSE;
    MI_VIF_DevRes_t *pstDevRes = (MI_VIF_DevRes_t *)pUsrData;
    MI_VIF_CHN u32VifChnNumInDev = MI_VIF_GET_CHN_ID_PER_DEV(pstOutBufConfig->u32ChnId);
    MI_VIF_ChnRes_t *pstMainChnRes = &pstDevRes->astChnRes[u32VifChnNumInDev];
    MI_VIF_ChnRes_t *pstChnRes = NULL;
    MI_VIF_PortRes_t *pstPortRes = NULL;

    pstDevRes->u32AsyncOutPutTaskCnt++;
    VIF_DEV_DBG(pstDevRes->u8DevId, VIF_DBG_LEVEL_FLOW, 1835, "flow dev %d, pollingcnt %d \n", pstDevRes->u8DevId,
                pstDevRes->u32AsyncOutPutTaskCnt);
    if (pstDevRes->bInit == FALSE || pstDevRes->bEnable == FALSE || pstDevRes->u8MainDevId != pstDevRes->u8DevId)
    {
        VIF_DEV_DBG(pstDevRes->u8DevId, VIF_DBG_LEVEL_DEV, 1839, "dev %d, dev init %d, dev enable %d, maindev %d \n",
                    pstDevRes->u8DevId, pstDevRes->bInit, pstDevRes->bEnable, pstDevRes->u8MainDevId);
        return ePollingAsyncOutputTaskkStatus;
    }

    MI_VIF_CHN_DOWN_READ(1843, pstMainChnRes);

    if (pstMainChnRes->bEnable != TRUE)
    {
        VIF_DEV_DBG(pstDevRes->u8DevId, VIF_DBG_LEVEL_DEV, 1847, "dev %d chn%d no enable\n", pstDevRes->u8DevId,
                    pstOutBufConfig->u32ChnId);
        if (pstDevRes->u8DevId == 2)
            DBG_ENTER(1850, "dev %d chn%d no enable\n", pstDevRes->u8DevId, pstOutBufConfig->u32ChnId);
        goto EXIT;
    }

    for (u32ChnID = 0; u32ChnID < MI_VIF_MAX_CHN_NUM_PER_DEV; u32ChnID++)
    {
        pstChnRes = &pstDevRes->astChnRes[u32ChnID];

        for (u32PortId = 0; u32PortId < MI_VIF_MAX_PORT_NUM; u32PortId++)
        {
            pstPortRes = &pstChnRes->stPortRes[u32PortId];
            if (pstPortRes->bEnable == FALSE)
            {
                VIF_DEV_DBG(pstDevRes->u8DevId, VIF_DBG_LEVEL_DEV, 1864, "Dev%d, chn%d, port%d, porten %d", pstDevRes->u8DevId,
                            u32ChnID, u32PortId, pstPortRes->bEnable);
                continue;
            }

            if (CamOsAtomicRead(&pstPortRes->stAtomTask) > pstPortRes->u16InitAtom)
            {
                VIF_DEV_DBG(pstDevRes->u8DevId, VIF_DBG_LEVEL_DEV, 1870,
                            "dev %d chn%d port%d workmode %d, atom %d, initatom %d \n", pstDevRes->u8DevId, u32ChnID,
                            u32PortId, pstDevRes->stDevAttr.eWorkMode, CamOsAtomicRead(&pstPortRes->stAtomTask),
                            pstPortRes->u16InitAtom);
                pstOutBufConfig->bNeedAllocOutputBuf[u32PortId] = FALSE;
            }
            else if (pstDevRes->u32ISRNum > pstDevRes->u32AsyncLastIsrNum)
            {
                pstOutBufConfig->bNeedAllocOutputBuf[u32PortId] = TRUE;
                bNeedAllocBuf = TRUE;
            }
            else if (pstPortRes->bFrc == FALSE)
            {
                pstOutBufConfig->bNeedAllocOutputBuf[u32PortId] = TRUE;
                bNeedAllocBuf = TRUE;
            }
            else
            {
                pstOutBufConfig->bNeedAllocOutputBuf[u32PortId] = FALSE;
            }

            pstOutBufConfig->u32ChnId = MI_VIF_GET_MODULE_CHN_ID(pstDevRes->u8DevId, u32ChnID);
            pstOutBufConfig->astOutputPortPerfBufConfig[u32PortId].eBufType = pstDevRes->u32DevMapCnt == 1 ? E_MI_SYS_BUFDATA_FRAME : E_MI_SYS_BUFDATA_MULTIPLANE;
            pstOutBufConfig->astOutputPortPerfBufConfig[u32PortId].u32Flags = 0;
            if (pstOutBufConfig->astOutputPortPerfBufConfig[u32PortId].eBufType == E_MI_SYS_BUFDATA_FRAME)
            {
                pstOutBufConfig->astOutputPortPerfBufConfig[u32PortId].stFrameCfg.eFormat = pstPortRes->stChnPortAttr.ePixFormat;
                pstOutBufConfig->astOutputPortPerfBufConfig[u32PortId].stFrameCfg.eFrameScanMode = E_MI_SYS_FRAME_SCAN_MODE_PROGRESSIVE;
                pstOutBufConfig->astOutputPortPerfBufConfig[u32PortId].stFrameCfg.u16Width = pstPortRes->stChnPortAttr.stDestSize.u16Width;
                pstOutBufConfig->astOutputPortPerfBufConfig[u32PortId].stFrameCfg.eCompressMode = pstPortRes->bFbcEn == TRUE ? E_MI_SYS_COMPRESS_MODE_TO_8BIT : E_MI_SYS_COMPRESS_MODE_NONE;
                if (pstDevRes->stDevAttr.eHDRType != E_MI_VIF_HDR_TYPE_OFF && pstDevRes->stDevAttr.eWorkMode == E_MI_VIF_WORK_MODE_RGB_FRAMEMODE)
                {
                    pstOutBufConfig->astOutputPortPerfBufConfig[u32PortId].stFrameCfg.u16Height = pstPortRes->stChnPortAttr.stDestSize.u16Height * 2;
                }
                else
                    pstOutBufConfig->astOutputPortPerfBufConfig[u32PortId].stFrameCfg.u16Height = pstPortRes->stChnPortAttr.stDestSize.u16Height + pstPortRes->u32OutputExtHeight;
            }
            else
            {
                pstOutBufConfig->astOutputPortPerfBufConfig[u32PortId].stMultiPlaneCfg.u8SubPlaneNum = pstDevRes->u32DevMapCnt;
                pstOutBufConfig->astOutputPortPerfBufConfig[u32PortId].stMultiPlaneCfg.stFrameCfg.eFormat = pstPortRes->stChnPortAttr.ePixFormat;
                pstOutBufConfig->astOutputPortPerfBufConfig[u32PortId].stMultiPlaneCfg.stFrameCfg.eFrameScanMode = E_MI_SYS_FRAME_SCAN_MODE_PROGRESSIVE;
                pstOutBufConfig->astOutputPortPerfBufConfig[u32PortId].stMultiPlaneCfg.stFrameCfg.u16Width = pstPortRes->stChnPortAttr.stDestSize.u16Width;
                pstOutBufConfig->astOutputPortPerfBufConfig[u32PortId].stMultiPlaneCfg.stFrameCfg.eCompressMode = pstPortRes->bFbcEn == TRUE ? E_MI_SYS_COMPRESS_MODE_TO_8BIT : E_MI_SYS_COMPRESS_MODE_NONE;
                if (pstDevRes->stDevAttr.eHDRType != E_MI_VIF_HDR_TYPE_OFF && pstDevRes->stDevAttr.eWorkMode == E_MI_VIF_WORK_MODE_RGB_FRAMEMODE)
                {
                    pstOutBufConfig->astOutputPortPerfBufConfig[u32PortId].stMultiPlaneCfg.stFrameCfg.u16Height = pstPortRes->stChnPortAttr.stDestSize.u16Height * 2;
                }
                else
                    pstOutBufConfig->astOutputPortPerfBufConfig[u32PortId].stMultiPlaneCfg.stFrameCfg.u16Height = pstPortRes->stChnPortAttr.stDestSize.u16Height + pstPortRes->u32OutputExtHeight;
            }
        }
    }

    if (pstDevRes->u32ISRNum > pstDevRes->u32AsyncLastIsrNum)
        pstDevRes->u32AsyncLastIsrNum++;

    if (bNeedAllocBuf)
        ePollingAsyncOutputTaskkStatus = MI_SUCCESS;

EXIT:
    VIF_DEV_DBG(pstDevRes->u8DevId, VIF_DBG_LEVEL_FLOW, 1934, "flow dev %d, ret %d, bNeedAlloc(%d,%d)\n", pstDevRes->u8DevId,
                ePollingAsyncOutputTaskkStatus, pstOutBufConfig->bNeedAllocOutputBuf[0], pstOutBufConfig->bNeedAllocOutputBuf[1]);
    MI_VIF_CHN_UP_READ(1936, pstMainChnRes);

    return ePollingAsyncOutputTaskkStatus;
}

MI_S32 _MI_VIF_OnGetOutputPortBindCapability(MI_SYS_DRV_HANDLE hDrvHandle, mi_sys_BindChnPort_t *pstChnCurOutputPort,
                                             mi_sys_BindChnPort_t *pstChnPeerInputPort, mi_sys_PortBindCaps_t *pstPortBindCaps,
                                             void *pUsrData)
{
    MI_SYS_BUG_ON(1944, pstPortBindCaps == NULL);
    pstPortBindCaps->u32ExtSupportedBindMode = E_MI_SYS_BIND_TYPE_FRAME_BASE;

    if (pstChnCurOutputPort->u32PortId == 0 && pstChnPeerInputPort->eModId == E_MI_MODULE_ID_VPE)
    {
        pstPortBindCaps->u32ExtSupportedBindMode = E_MI_SYS_BIND_TYPE_FRAME_BASE | E_MI_SYS_BIND_TYPE_REALTIME;
    }

    return MI_SUCCESS;
}

MI_S32 _MI_VIF_OnBindInputPort(MI_SYS_DRV_HANDLE hDrvHandle, mi_sys_BindChnPort_t *pstChnCurInputPort,
                               mi_sys_BindChnPort_t *pstChnPeerOutputPort, mi_sys_BindSetting_t *pstBindSetting, void *pUsrData)
{
    return MI_SUCCESS;
}

MI_S32 _MI_VIF_OnUnBindInputPort(MI_SYS_DRV_HANDLE hDrvHandle, mi_sys_BindChnPort_t *pstChnCurInputPort,
                                 mi_sys_BindChnPort_t *pstChnPeerOutputPort, void *pUsrData)
{
    return MI_SUCCESS;
}

MI_S32 _MI_VIF_OnBindOutputPort(MI_SYS_DRV_HANDLE hDrvHandle, mi_sys_BindChnPort_t *pstChnCurOutputPort,
                                mi_sys_BindChnPort_t *pstChnPeerInputPort, mi_sys_BindSetting_t *pstBindSetting, void *pUsrData)
{
    MI_VIF_DevRes_t *pstDevRes = &_stModRes.stDevRes[pstChnCurOutputPort->u32DevId];
    MI_VIF_CHN u32VifChnNumInDev = MI_VIF_GET_CHN_ID_PER_DEV(pstChnCurOutputPort->u32ChnId);
    MI_VIF_ChnRes_t *pstChnRes = &pstDevRes->astChnRes[u32VifChnNumInDev];
    MI_VIF_PortRes_t *pstPortRes = &pstChnRes->stPortRes[pstChnCurOutputPort->u32PortId];

    DBG_ENTER(1975, "output(%d,%d,%d,%d,%d), input(%d,%d,%d,%d, %d), bindtype %d \n", pstChnCurOutputPort->eModId,
              pstChnCurOutputPort->u32DevId, pstChnCurOutputPort->u32ChnId, pstChnCurOutputPort->u32PassId,
              pstChnCurOutputPort->u32PortId, pstChnPeerInputPort->eModId, pstChnPeerInputPort->u32DevId,
              pstChnPeerInputPort->u32ChnId, pstChnPeerInputPort->u32PassId, pstChnPeerInputPort->u32PortId,
              pstBindSetting->u32BindMode);

    if (pstChnCurOutputPort->u32PortId == 0 && pstBindSetting->u32BindMode == E_MI_SYS_BIND_TYPE_REALTIME)
    {
        pstPortRes->u16InitAtom = 3;

        if (pstChnPeerInputPort->eModId == E_MI_MODULE_ID_VPE)
        {
            if (pstChnPeerInputPort->u32PassId == 0)
            {
                pstChnRes->u8NeedUsePipeId = 0;
                _stModRes.stPipeAttr[0].u8VifChnId = pstChnCurOutputPort->u32ChnId;
            }
            else if (pstChnPeerInputPort->u32PassId == 3)
            {
                pstChnRes->u8NeedUsePipeId = 2;
                _stModRes.stPipeAttr[2].u8VifChnId = pstChnCurOutputPort->u32ChnId;
            }
            else
            {
                DBG_ERR(1998, "realtime bind vpe, only support bind vpe input port 0/2 \n");
            }
        }
    }

    pstPortRes->u32BindMode = pstBindSetting->u32BindMode;

    return MI_SUCCESS;
}

MI_S32 _MI_VIF_OnUnBindOutputPort(MI_SYS_DRV_HANDLE hDrvHandle, mi_sys_BindChnPort_t *pstChnCurOutputPort,
                                  mi_sys_BindChnPort_t *pstChnPeerInputPort, void *pUsrData)
{
    MI_VIF_DevRes_t *pstDevRes = &_stModRes.stDevRes[pstChnCurOutputPort->u32DevId];
    MI_VIF_CHN u32VifChnNumInDev = MI_VIF_GET_CHN_ID_PER_DEV(pstChnCurOutputPort->u32ChnId);
    MI_VIF_ChnRes_t *pstChnRes = &pstDevRes->astChnRes[u32VifChnNumInDev];
    MI_VIF_PortRes_t *pstPortRes = &pstChnRes->stPortRes[pstChnCurOutputPort->u32PortId];

    DBG_ENTER(2015, "output(%d,%d,%d,%d,%d), input(%d,%d,%d,%d, %d), unbind\n", pstChnCurOutputPort->eModId,
              pstChnCurOutputPort->u32DevId, pstChnCurOutputPort->u32ChnId, pstChnCurOutputPort->u32PassId,
              pstChnCurOutputPort->u32PortId, pstChnPeerInputPort->eModId, pstChnPeerInputPort->u32DevId,
              pstChnPeerInputPort->u32ChnId, pstChnPeerInputPort->u32PassId, pstChnPeerInputPort->u32PortId);

    pstPortRes->bFrc = FALSE;

    return MI_SUCCESS;
}

static MI_S32 _MI_VIF_OnDumpDevAttr(MI_SYS_DEBUG_HANDLE_t handle, MI_U32 u32DevId, void *pUsrData)
{
    MI_U32 u32VifDevIdx = 0;
    MI_VIF_DevAttr_t *pstDevAttr = NULL;
    MI_S8 s8Pixel[20];

    memset(s8Pixel, 0, sizeof(s8Pixel));

    MI_SYS_BUG_ON(2032, handle.OnPrintOut == NULL);

    handle.OnPrintOut(handle, "\n----------------------------------dump Dev Attr--------------------------------------------------\n");
    handle.OnPrintOut(handle, "%5s%6s%11s%5s%5s%8s%15s%12s%10s%8s%11s%8s%10s%9s%9s\n", "Dev", "Intf", "Work", "Clk", "Hdr",
                      "IsrCnt", "incrop", "infmt", "AsyncCnt", "EnqCnt", "EnqRunCnt", "BarCnt", "CheckCnt", "DequCnt", "DropCnt");
    for (u32VifDevIdx = 0; u32VifDevIdx < MI_VIF_MAX_DEV_NUM; u32VifDevIdx++)
    {
        MI_VIF_ChnRes_t *pstChnRes = &_stModRes.stDevRes[u32VifDevIdx].astChnRes[0];

        if (_stModRes.stDevRes[u32VifDevIdx].bEnable)
        {
            pstDevAttr = &_stModRes.stDevRes[u32VifDevIdx].stDevAttr;
            VIF_TRANS_PIXEL_TOSTRING(pstChnRes->stChnAttr.eInputPixel, (char *)s8Pixel);
            handle.OnPrintOut(handle, "%5d%6s%11s%5d%5d%8d(%d,%d,%4d,%4d)%12s%10d%8d%11d%8d%10d%9d%9d\n", u32VifDevIdx,
                              pstDevAttr->eIntfMode == E_MI_VIF_MODE_BT656 ? "BT656" :
                              pstDevAttr->eIntfMode == E_MI_VIF_MODE_DIGITAL_CAMERA ? "DIG_CAM" :
                              pstDevAttr->eIntfMode == E_MI_VIF_MODE_BT1120_STANDARD ? "BT1120_ST" :
                              pstDevAttr->eIntfMode == E_MI_VIF_MODE_BT1120_INTERLEAVED ? "BT1120_INTE" :
                              pstDevAttr->eIntfMode == E_MI_VIF_MODE_MIPI ? "MIPI" :
                              pstDevAttr->eIntfMode == E_MI_VIF_MODE_MAX ? "MAX" : "ERROR",
                              pstDevAttr->eWorkMode == E_MI_VIF_WORK_MODE_1MULTIPLEX ? "1MULTIPLEX" :
                              pstDevAttr->eWorkMode == E_MI_VIF_WORK_MODE_2MULTIPLEX ? "2MULTIPLEX" :
                              pstDevAttr->eWorkMode == E_MI_VIF_WORK_MODE_4MULTIPLEX ? "4MULTIPLEX" :
                              pstDevAttr->eWorkMode == E_MI_VIF_WORK_MODE_RGB_REALTIME ? "RGB_REAL" :
                              pstDevAttr->eWorkMode == E_MI_VIF_WORK_MODE_RGB_FRAMEMODE ? "RGB_FRAME" :
                              pstDevAttr->eWorkMode == E_MI_VIF_WORK_MODE_MAX ? "MAX" : "ERROR",
                              pstDevAttr->eClkEdge, pstDevAttr->eHDRType, _stModRes.stDevRes[u32VifDevIdx].u32ISRNum,
                              pstChnRes->stChnAttr.stInputRect.u16X, pstChnRes->stChnAttr.stInputRect.u16Y,
                              pstChnRes->stChnAttr.stInputRect.u16Width, pstChnRes->stChnAttr.stInputRect.u16Height, s8Pixel,
                              _stModRes.stDevRes[u32VifDevIdx].u32AsyncOutPutTaskCnt, _stModRes.stDevRes[u32VifDevIdx].u32EnqueCnt,
                              _stModRes.stDevRes[u32VifDevIdx].u32EnqRunCnt, _stModRes.stDevRes[u32VifDevIdx].u32BarrierCnt,
                              _stModRes.stDevRes[u32VifDevIdx].u32CheckCnt, _stModRes.stDevRes[u32VifDevIdx].u32DequeCnt,
                              _stModRes.stDevRes[u32VifDevIdx].u32DropTaskCnt);

            if (pstDevAttr->eIntfMode == E_MI_VIF_MODE_DIGITAL_CAMERA)
            {
                handle.OnPrintOut(handle, "eDataSeq:%d\n", pstDevAttr->eDataSeq);
            }
        }
    }

    return MI_SUCCESS;
}

static MI_S32 _MI_VIF_OnDumpChannelAttr(MI_SYS_DEBUG_HANDLE_t handle, MI_U32 u32DevId, void *pUsrData)
{
    MI_U8 u8PipeId = 0;
    MI_U8 u8PortId = 0;

    handle.OnPrintOut(handle, "\n-------------------------------------dump pipe attr-----------------------------------------------\n");
    handle.OnPrintOut(handle, "%6s%8s%7s%5s%15s%11s%7s%8s%5s\n", "PipeId", "PortId", "ChnId", "Hdn", "crop", "Dest", "Pixel",
                      "wkmode", "Fbc");
    for (u8PipeId = 0; u8PipeId < MI_VIF_MAX_PIPE_NUM; u8PipeId++)
    {
        MI_VIF_PipeAttr_t *pstVifPipeAttr = &_stModRes.stPipeAttr[u8PipeId];

        if (pstVifPipeAttr->bUsed == TRUE && pstVifPipeAttr->stPipecfg.u32PipeEnable == TRUE)
        {
            for (u8PortId = 0; u8PortId < MI_VIF_MAX_PORT_NUM; u8PortId++)
            {
                MHal_VIF_PortCfg_t *pstPortCfg = &pstVifPipeAttr->stPipePortCfg[u8PortId];

                if (pstPortCfg->u32Port_EN == TRUE)
                {
                    handle.OnPrintOut(handle, "%6d", u8PipeId);
                    handle.OnPrintOut(handle, "%8d", u8PortId);
                    handle.OnPrintOut(handle, "%7d", pstVifPipeAttr->u8VifChnId);
                    handle.OnPrintOut(handle, "%5d", pstVifPipeAttr->stPipecfg.u32H_DNSample_EN);
                    handle.OnPrintOut(handle, "(%d,%d,%4d,%4d)", pstPortCfg->stInputCropWind.u16X, pstPortCfg->stInputCropWind.u16Y,
                                      pstPortCfg->stInputCropWind.u16Width, pstPortCfg->stInputCropWind.u16Height);
                    handle.OnPrintOut(handle, "(%4dx%4d)", pstPortCfg->u32OutputWidth, pstPortCfg->u32OutputHeight);
                    handle.OnPrintOut(handle, "%7d", pstPortCfg->eOutPixFormat);
                    handle.OnPrintOut(handle, "%8d", pstPortCfg->eVifPipeWorkMode);
                    handle.OnPrintOut(handle, "%5d\n", pstPortCfg->u32DmaFbcEnable);
                }
            }
        }
    }

    return MI_SUCCESS;
}

static MI_S32 _MI_VIF_OnDumpInputPortAttr(MI_SYS_DEBUG_HANDLE_t handle, MI_U32 u32DevId, void *pUsrData)
{
    return MI_SUCCESS;
}

static MI_S32 _MI_VIF_OnDumpOutPortAttr(MI_SYS_DEBUG_HANDLE_t handle, MI_U32 u32DevId, void *pUsrData)
{
    MI_VIF_CHN u32ChnIndex = 0;
    MI_VIF_PORT u32PortIndex = 0;
    MI_VIF_PortRes_t *pPortCtx = NULL;
    MI_U8 u8VifDevIdx = 0;
    MI_S8 s8Pixel[MI_VIF_MAX_CHN_NUM * MI_VIF_MAX_PORT_NUM][20];

    memset(s8Pixel, 0, sizeof(s8Pixel));

    MI_SYS_BUG_ON(2147, handle.OnPrintOut == NULL);

    handle.OnPrintOut(handle, "\n-------------------------------------dump outport attr-----------------------------------------------\n");
    handle.OnPrintOut(handle, "%5s%5s%6s%15s%11s%5s%6s%10s%6s%9s%6s%15s%10s%11s%5s\n", "Dev", "Chn", "Port", "Cap_size",
                      "Dest_size", "Sel", "Scan", "Fmt", "Rate", "LineCnt", "Atom", "MetaInfo", "OutCount", "FailCount", "Fps");
    for (u8VifDevIdx = 0; u8VifDevIdx < MI_VIF_MAX_DEV_NUM; u8VifDevIdx++)
    {
        for (u32ChnIndex = 0; u32ChnIndex < MI_VIF_MAX_CHN_NUM_PER_DEV; u32ChnIndex++)
        {
            for (u32PortIndex = 0; u32PortIndex < MI_VIF_MAX_PORT_NUM; u32PortIndex++)
            {
                MI_VIF_DevRes_t *pstDevRes = &_stModRes.stDevRes[u8VifDevIdx];
                MI_VIF_ChnRes_t *pstChnRes = &pstDevRes->astChnRes[u32ChnIndex];

                pPortCtx = &pstChnRes->stPortRes[u32PortIndex];
                if (pPortCtx->bEnable == TRUE)
                {
                    handle.OnPrintOut(handle, "%5d%5d%6d", u8VifDevIdx, u32ChnIndex, u32PortIndex);
                    handle.OnPrintOut(handle, "(%u,%u,%4u,%4u)", pPortCtx->stChnPortAttr.stCapRect.u16X,
                                      pPortCtx->stChnPortAttr.stCapRect.u16Y, pPortCtx->stChnPortAttr.stCapRect.u16Width,
                                      pPortCtx->stChnPortAttr.stCapRect.u16Height);
                    handle.OnPrintOut(handle, "(%4u,%4u)", pPortCtx->stChnPortAttr.stDestSize.u16Width,
                                      pPortCtx->stChnPortAttr.stDestSize.u16Height);
                    handle.OnPrintOut(handle, "%5d%6d", pPortCtx->stChnPortAttr.eCapSel, pPortCtx->stChnPortAttr.eScanMode);
                    VIF_TRANS_PIXEL_TOSTRING(pPortCtx->stChnPortAttr.ePixFormat,
                                             (char *)s8Pixel[u8VifDevIdx * MI_VIF_MAX_CHN_NUM_PER_DEV * MI_VIF_MAX_PORT_NUM + u32ChnIndex * MI_VIF_MAX_PORT_NUM + u32PortIndex]);
                    handle.OnPrintOut(handle, "%10s",
                                      s8Pixel[u8VifDevIdx * MI_VIF_MAX_CHN_NUM_PER_DEV * MI_VIF_MAX_PORT_NUM + u32ChnIndex * MI_VIF_MAX_PORT_NUM + u32PortIndex]);
                    handle.OnPrintOut(handle, "%6d%9d", pPortCtx->stChnPortAttr.eFrameRate, pPortCtx->stChnPortAttr.u32FrameModeLineCount);
                    handle.OnPrintOut(handle, "%6d", CamOsAtomicRead(&pPortCtx->stAtomTask));
                    handle.OnPrintOut(handle, "%15llx ", pPortCtx->u64MetaInfo);
                    handle.OnPrintOut(handle, "%9x%11x%5u\n", pPortCtx->u32ProcessOutCount, pPortCtx->u32GetFailCount, pPortCtx->u32FrameRate);
                }
            }
        }
    }

    handle.OnPrintOut(handle, "\n%5s%5s%6s%12s%12s%12s%9s%10s%10s%15s%14s%8s%14s%18s\n", "Dev", "Chn", "Port", "Recv_size",
                      "Out_size", "SubOut_size", "ReadIdx", "WriteIdx", "DequeIdx", "FrameStartCnt", "FrameDoneCnt", "VbFail",
                      "DropFrameCnt", "RingBufStatus");
    for (u8VifDevIdx = 0; u8VifDevIdx < MI_VIF_MAX_DEV_NUM; u8VifDevIdx++)
    {
        for (u32ChnIndex = 0; u32ChnIndex < MI_VIF_MAX_CHN_NUM_PER_DEV; u32ChnIndex++)
        {
            for (u32PortIndex = 0; u32PortIndex < MI_VIF_MAX_PORT_NUM; u32PortIndex++)
            {
                MI_VIF_DevRes_t *pstDevRes = &_stModRes.stDevRes[u8VifDevIdx];
                MI_VIF_ChnRes_t *pstChnRes = &pstDevRes->astChnRes[u32ChnIndex];
                MI_U32 u32MhalVifChn = MI_VIF_GET_MODULE_CHN_ID(u8VifDevIdx, u32ChnIndex);

                if (pstChnRes->stPortRes[u32PortIndex].bEnable == TRUE)
                {
                    MHal_VIF_ChnStat_t stMhalChnStat;

                    memset(&stMhalChnStat, 0, sizeof(stMhalChnStat));
                    if (u32PortIndex == 0)
                        MHal_VIF_ChnQuery(u32MhalVifChn, &stMhalChnStat);
                    else
                        MHal_VIF_SubChnQuery(u32MhalVifChn, &stMhalChnStat);

                    handle.OnPrintOut(handle, "%5d%5d%6d ", u8VifDevIdx, u32ChnIndex, u32PortIndex);
                    handle.OnPrintOut(handle, "(%4u,%4u) ", stMhalChnStat.nReceiveWidth, stMhalChnStat.nReceiveHeight);
                    handle.OnPrintOut(handle, "(%4u,%4u) ", stMhalChnStat.nOutputWidth, stMhalChnStat.nOutputHeight);
                    handle.OnPrintOut(handle, "(%4u,%4u) ", stMhalChnStat.nSubOutputWidth, stMhalChnStat.nSubOutputHeight);
                    handle.OnPrintOut(handle, "%8u%10u%10u", stMhalChnStat.nReadIdx, stMhalChnStat.nWriteIdx, stMhalChnStat.nDequeueIdx);
                    handle.OnPrintOut(handle, "%15x%14x%8x%14x ", stMhalChnStat.nFrameStartCnt, stMhalChnStat.nFrameDoneCnt,
                                      stMhalChnStat.u32VbFail, stMhalChnStat.nDropFrameCnt);
                    handle.OnPrintOut(handle, "(%u,%u,%u,%u,%u,%u,%u,%u)\n", stMhalChnStat.eStatus[0], stMhalChnStat.eStatus[1],
                                      stMhalChnStat.eStatus[2], stMhalChnStat.eStatus[3], stMhalChnStat.eStatus[4],
                                      stMhalChnStat.eStatus[5], stMhalChnStat.eStatus[6], stMhalChnStat.eStatus[7]);
                }
            }
        }
    }

    return MI_SUCCESS;
}

static MI_S32 _MI_VIF_OnHelp(MI_SYS_DEBUG_HANDLE_t handle, MI_U32 u32DevId, void *pUsrData)
{
    return MI_SUCCESS;
}

static MI_S32 _MI_VIF_ProcDumpFrame(MI_SYS_DEBUG_HANDLE_t handle, MI_U32 u32DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_VIF_CHN u32ChnIndex = 0;
    MI_VIF_PORT u32PortIndex = 0;
    MI_VIF_DEV u32VifDev = 0;
    MI_VIF_CHN u32VifChnNumInDev = 0;
    MI_VIF_DevRes_t *pstDevRes = NULL;
    MI_VIF_ChnRes_t *pstChnRes = NULL;
    MI_VIF_PortRes_t *pstPortRes = NULL;

    MI_SYS_BUG_ON(2235, handle.OnPrintOut == NULL);

    u32ChnIndex = CamOsStrtoul((char *)argv[1], NULL, 10);
    u32PortIndex = CamOsStrtoul((char *)argv[2], NULL, 10);

    u32VifDev = MI_VIF_GET_DEV_ID(u32ChnIndex);
    u32VifChnNumInDev = MI_VIF_GET_CHN_ID_PER_DEV(u32ChnIndex);
    pstDevRes = &_stModRes.stDevRes[u32VifDev];
    pstChnRes = &pstDevRes->astChnRes[u32VifChnNumInDev];
    pstPortRes = &pstChnRes->stPortRes[u32PortIndex];

    pstPortRes->bDumpFrame = TRUE;
    strcpy((char *)pstPortRes->s8DumpPath, (char *)argv[3]);

    handle.OnPrintOut(handle, "dump %d %d %s\n", u32ChnIndex, u32PortIndex, pstPortRes->s8DumpPath);

    return s32Ret;
}

static MI_S32 _MI_VIF_SetDevInitAtom(MI_SYS_DEBUG_HANDLE_t handle, MI_U32 u32DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_VIF_CHN u32ChnIndex = 0;
    MI_VIF_PORT u32PortIndex = 0;
    MI_VIF_DEV u32VifDev = 0;
    MI_VIF_CHN u32VifChnNumInDev = 0;
    MI_VIF_DevRes_t *pstDevRes = NULL;
    MI_VIF_ChnRes_t *pstChnRes = NULL;
    MI_VIF_PortRes_t *pstPortRes = NULL;
    MI_U16 u16InitAtom = 0;

    MI_SYS_BUG_ON(2266, handle.OnPrintOut == NULL);

    u32ChnIndex = CamOsStrtoul((char *)argv[1], NULL, 10);
    u32PortIndex = CamOsStrtoul((char *)argv[2], NULL, 10);
    u16InitAtom = CamOsStrtoul((char *)argv[3], NULL, 10);

    u32VifDev = MI_VIF_GET_DEV_ID(u32ChnIndex);
    u32VifChnNumInDev = MI_VIF_GET_CHN_ID_PER_DEV(u32ChnIndex);
    pstDevRes = &_stModRes.stDevRes[u32VifDev];
    pstChnRes = &pstDevRes->astChnRes[u32VifChnNumInDev];
    pstPortRes = &pstChnRes->stPortRes[u32PortIndex];

    pstPortRes->u16InitAtom = u16InitAtom;

    handle.OnPrintOut(handle, "Chn %d,port%d initatom %d \n", u32ChnIndex, u32PortIndex, pstPortRes->u16InitAtom);

    return s32Ret;
}

static MI_S32 _MI_VIF_SetVifTimer(MI_SYS_DEBUG_HANDLE_t handle, MI_U32 u32DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_VIF_DEV u32VifDev = 0;
    MI_VIF_DevRes_t *pstDevRes = NULL;

    MI_SYS_BUG_ON(2288, handle.OnPrintOut == NULL);

    if (argc < 3)
        return MI_ERR_VIF_INVALID_PARA;
    u32VifDev = CamOsStrtoul((char *)argv[1], NULL, 10);
    if (u32VifDev >= MI_VIF_MAX_DEV_NUM || !_stModRes.stDevRes[u32VifDev].bInit)
        return MI_ERR_VIF_INVALID_DEVID;
    pstDevRes = &_stModRes.stDevRes[u32VifDev];
    pstDevRes->bUseTimer = CamOsStrtoul((char *)argv[2], NULL, 10);

    if (pstDevRes->bUseTimer)
    {
        /* it may still run from the start of the device */
        CamOsTimerDeleteSync(&pstDevRes->vif_fake_isr);
        CamOsTimerInit(&pstDevRes->vif_fake_isr);
        CamOsTimerAdd(&pstDevRes->vif_fake_isr, 10, pstDevRes, mi_vif_timer_func);
    }
    else
    {
        CamOsTimerDelete(&pstDevRes->vif_fake_isr);
    }

    handle.OnPrintOut(handle, "Dev %d, bUseTimer %d \n", u32VifDev, pstDevRes->bUseTimer);

    return s32Ret;
}

static MI_S32 _MI_VIF_EraseBuffer(MI_SYS_DEBUG_HANDLE_t handle, MI_U32 u32DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_VIF_CHN u32ChnIndex = 0;
    MI_VIF_PORT u32PortIndex = 0;
    MI_VIF_DEV u32VifDev = 0;
    MI_VIF_CHN u32VifChnNumInDev = 0;
    MI_VIF_DevRes_t *pstDevRes = NULL;
    MI_VIF_ChnRes_t *pstChnRes = NULL;
    MI_VIF_PortRes_t *pstPortRes = NULL;
    MI_BOOL bErase = FALSE;

    MI_SYS_BUG_ON(2317, handle.OnPrintOut == NULL);

    u32ChnIndex = CamOsStrtoul((char *)argv[1], NULL, 10);
    u32PortIndex = CamOsStrtoul((char *)argv[2], NULL, 10);
    bErase = CamOsStrtoul((char *)argv[3], NULL, 10);

    u32VifDev = MI_VIF_GET_DEV_ID(u32ChnIndex);
    u32VifChnNumInDev = MI_VIF_GET_CHN_ID_PER_DEV(u32ChnIndex);
    pstDevRes = &_stModRes.stDevRes[u32VifDev];
    pstChnRes = &pstDevRes->astChnRes[u32VifChnNumInDev];
    pstPortRes = &pstChnRes->stPortRes[u32PortIndex];

    pstPortRes->bEraseBuffer = bErase;

    handle.OnPrintOut(handle, "Chn %d,port%d EraseBuffer %d \n", u32ChnIndex, u32PortIndex, pstPortRes->bEraseBuffer);

    return s32Ret;
}

static MS_S32 _MI_VIF_IMPL_MiSysAlloc(MS_U8 *pu8Name, MS_U32 u32Size, MS_PHYADDR *phyAddr)
{
    MI_SYS_BUG_ON(2339, NULL == phyAddr);

    if (pu8Name == NULL)
        return mi_sys_PrivateDevChnHeapAlloc(E_MI_MODULE_ID_VIF, 0, 0, (MS_U8 *)"vif-mhal", u32Size, phyAddr, FALSE);

    return mi_sys_PrivateDevChnHeapAlloc(E_MI_MODULE_ID_VIF, 0, 0, pu8Name, u32Size, phyAddr, FALSE);
}

static MS_S32 _MI_VIF_IMPL_MiSysFree(MS_PHYADDR phyAddr)
{
    return mi_sys_PrivateDevChnHeapFree(E_MI_MODULE_ID_VIF, 0, 0, phyAddr);
}

static MS_S32 _MI_VIF_IMPL_MiSysFlashCache(void *pVirtAddr, MS_U32 u32Size)
{
    MI_SYS_BUG_ON(2354, NULL == pVirtAddr);

    return mi_sys_VFlushInvCache(pVirtAddr, u32Size);
}

static void *_MI_VIF_IMPL_MiSysMap(MS_PHYADDR u64PhyAddr, MS_U32 u32Size, MS_BOOL bCache)
{
    return mi_sys_Vmap(u64PhyAddr, u32Size, bCache);
}

static void _MI_VIF_IMPL_MiSysUnMap(void *pVirtAddr)
{
    MI_SYS_BUG_ON(2366, NULL == pVirtAddr);

    mi_sys_UnVmap(pVirtAddr);
}

static MI_S32 _MI_VIF_CreateDevice(MI_U8 u8DevId)
{
    mi_sys_ModuleDevInfo_t stModInfo;
    MI_VIF_DevRes_t *pstDevRes = NULL;
    MI_VIF_ChnRes_t *pstChnRes = NULL;
    MI_VIF_CHN u32VifChn = 0;
    MI_VIF_PORT u32VifPort = 0;
    MI_S32 s32Ret = MI_SUCCESS;
    MI_U32 i = 0;
    mi_sys_ModuleDevProcfsOps_t stModuleProcfsOps;

    pstDevRes = &_stModRes.stDevRes[u8DevId];
    if (pstDevRes->bInit)
    {
        DBG_WRN(2427, "Already Initialized\n");
        return MI_SUCCESS;
    }

    memset(pstDevRes, 0, sizeof(MI_VIF_DevRes_t));
    pstDevRes->u8DevId = u8DevId;
    pstDevRes->eCurrChipIdx = mi_sys_GetPlatFormIdx();

    for (u32VifChn = 0; u32VifChn < MI_VIF_MAX_CHN_NUM_PER_DEV; u32VifChn++)
    {
        pstChnRes = &pstDevRes->astChnRes[u32VifChn];
        pstChnRes->u8NeedUsePipeId = MI_VIF_PIPE_ID_AUTO;
        pstChnRes->u32PipeId = MI_VIF_PIPE_ID_AUTO;
        CamOsRwsemInit(&pstChnRes->stChnnMutex);
        for (u32VifPort = 0; u32VifPort < MI_VIF_MAX_PORT_NUM; u32VifPort++)
        {
            pstChnRes->stPortRes[u32VifPort].u16InitAtom = 1;
        }
    }

    memset(&stModInfo, 0, sizeof(stModInfo));
    stModInfo.eModuleId = E_MI_MODULE_ID_VIF;
    stModInfo.u32DevId = u8DevId;
    stModInfo.u32DevInputPortNum = 0;
    stModInfo.u32DevOutputPortNum = MI_VIF_MAX_PORT_NUM;
    stModInfo.u32DevChnNum = MI_VIF_MAX_CHN_NUM;
    stModInfo.u32DevPassNum = 1;
    stModInfo.astDevPassOps[0].EnqueueAsyncOutputTask = _MI_VIF_EnqueueOutputTaskDev;
    stModInfo.astDevPassOps[0].BarrierAsyncOutputTask = _MI_VIF_BarrierOutputTaskDev;
    stModInfo.astDevPassOps[0].CheckOutputTaskStatus = _MI_VIF_CheckOutputTaskStatusDev;
    stModInfo.astDevPassOps[0].DequeueOutputTask = _MI_VIF_DequeueOutputTaskDev;
    stModInfo.astDevPassOps[0].OnPollingAsyncOutputTaskConfig = _MI_VIF_OnPollingAsyncOutputTaskConfigDev;
    stModInfo.astDevPassOps[0].OnGetOutputPortBindCapability = _MI_VIF_OnGetOutputPortBindCapability;
    stModInfo.astDevPassOps[0].OnBindInputPort = _MI_VIF_OnBindInputPort;
    stModInfo.astDevPassOps[0].OnUnBindInputPortPost = _MI_VIF_OnUnBindInputPort;
    stModInfo.astDevPassOps[0].OnBindOutputPort = _MI_VIF_OnBindOutputPort;
    stModInfo.astDevPassOps[0].OnUnBindOutputPortPost = _MI_VIF_OnUnBindOutputPort;
    stModInfo.astDevPassOps[0].reject_cmdq = 1;
    CamOsPrintf("u8DevId=%d\n", u8DevId);
    stModInfo.u32ThreadPriority = thread_priority;

    stModuleProcfsOps.OnDumpDevAttr = _MI_VIF_OnDumpDevAttr;
    stModuleProcfsOps.OnDumpChannelAttr = _MI_VIF_OnDumpChannelAttr;
    stModuleProcfsOps.OnDumpInputPortAttr = _MI_VIF_OnDumpInputPortAttr;
    stModuleProcfsOps.OnDumpOutPortAttr = _MI_VIF_OnDumpOutPortAttr;
    stModuleProcfsOps.OnHelp = _MI_VIF_OnHelp;

    pstDevRes->hMiDev = mi_sys_RegisterDev(&stModInfo, pstDevRes, &stModuleProcfsOps,
                                           MI_COMMON_RealGetSelfDir(MI_DEVICE_GetSelfDir()));
    if (pstDevRes->hMiDev == NULL)
    {
        DBG_ERR(2493, "Fail to register dev[%d].", u8DevId);
        s32Ret = E_MI_ERR_FAILED;
        goto EXIT;
    }

    mi_sys_RegistCommand((MI_U8 *)"dump", 3, _MI_VIF_ProcDumpFrame, pstDevRes->hMiDev);
    mi_sys_RegistCommand((MI_U8 *)"initatom", 3, _MI_VIF_SetDevInitAtom, pstDevRes->hMiDev);
    mi_sys_RegistCommand((MI_U8 *)"usetimer", 2, _MI_VIF_SetVifTimer, pstDevRes->hMiDev);
    mi_sys_RegistCommand((MI_U8 *)"erasebuffer", 3, _MI_VIF_EraseBuffer, pstDevRes->hMiDev);

    CamOsTimerInit(&pstDevRes->vif_fake_isr);
    CamOsTimerAdd(&pstDevRes->vif_fake_isr, 1, pstDevRes, mi_vif_timer_func);

    for (i = 0; i < E_MI_VIF_IRQ_MAX; i++)
    {
        CamOsSpinInit(&pstDevRes->stCallBackList[i].stCBSpinLock);
        if (pstDevRes->stCallBackList[i].stCBListHead.pNext == NULL || pstDevRes->stCallBackList[i].stCBListHead.pPrev == NULL)
        {
            CAM_OS_INIT_LIST_HEAD(&pstDevRes->stCallBackList[i].stCBListHead);
        }
    }

    if (vif_support_irq == FALSE)
    {
        pstDevRes->bUseTimer = TRUE;
    }

    pstDevRes->bInit = TRUE;
    DBG_EXIT(2520, "");

EXIT:
    return s32Ret;
}

MI_S32 MI_VIF_IMPL_Init(void)
{
    MI_S32 s32Ret = MI_SUCCESS, i = 0;
    MI_U32 u32PipeId = 0;

    DBG_ENTER(2532, "");

    mi_sys_RecodeTimeStamp(2534, "MI_VIF_IMPL_Init");
    if (_stModRes.u8InitCnt++)
    {
        DBG_ERR(2537, "MI_VIF already Inited, return ok !\n");
        return MI_SUCCESS;
    }

    memset(_stModRes.stPipeAttr, 0, sizeof(_stModRes.stPipeAttr));
    CamOsMutexInit(&_stModRes.stMutex);

    for (u32PipeId = 0; u32PipeId < MI_VIF_MAX_PIPE_NUM; u32PipeId++)
    {
        MI_VIF_PipeAttr_t *pstPipeAttr = &_stModRes.stPipeAttr[u32PipeId];

        pstPipeAttr->u8VifChnId = MI_VIF_CHN_ID_NONE;
    }
    _stModRes.stPipeAttr[0].u32Priority = 8;
    _stModRes.stPipeAttr[1].u32Priority = 7;

    for (i = 0; i < MI_VIF_MAX_DEV_NUM; i++)
    {
        s32Ret = _MI_VIF_CreateDevice(i);
        if (s32Ret != MI_SUCCESS)
            goto EXIT;
    }

    DBG_ENTER(2567, "MHal_VIF_Init\n");
    s32Ret = MHal_VIF_Init();
    if (s32Ret != MHAL_SUCCESS)
    {
        DBG_ERR(2570, " MHalVifInit failed!\n");
        MI_SYS_BUG_ON(2571, 1);
    }
    DBG_INFO(2575, "MHal_VIF_Init success!\n");

EXIT:
    DBG_ENTER(2579, "MHal_VIF_RegisterGetPtsCallback\n");
    MHal_VIF_RegisterGetPtsCallback((MHal_VIF_GetPts_fp)mi_sys_GetCurPts);

    return s32Ret;
}

static MI_S32 _MI_VIF_DestroyDevice(MI_U8 u8DevId)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_VIF_DevRes_t *pstDevRes = NULL;
    MI_VIF_ChnRes_t *pstChnRes = NULL;
    MI_VIF_CHN u32VifChn = 0;

    pstDevRes = &_stModRes.stDevRes[u8DevId];
    if (pstDevRes->bInit == FALSE)
    {
        DBG_INFO(2596, "MI_VIF dev %u already deinit, return ok !\n", u8DevId);
        return MI_SUCCESS;
    }

    /* A program that ends within 50 ms of opening the module leaves the timer running. It does nothing any more
     * with bInit cleared, and the "usetimer" command can start it until the device is gone. */
    pstDevRes->bInit = FALSE;
    CamOsTimerDeleteSync(&pstDevRes->vif_fake_isr);
    s32Ret = mi_sys_UnRegisterDev(pstDevRes->hMiDev);
    if (s32Ret != MI_SUCCESS)
    {
        DBG_ERR(2607, "mi_sys_UnRegisterDev :d%d %X\n", u8DevId, s32Ret);
    }
    CamOsTimerDeleteSync(&pstDevRes->vif_fake_isr);

    for (u32VifChn = 0; u32VifChn < MI_VIF_MAX_CHN_NUM_PER_DEV; u32VifChn++)
    {
        pstChnRes = &pstDevRes->astChnRes[u32VifChn];
        CamOsRwsemDeinit(&pstChnRes->stChnnMutex);
    }

    memset(&pstDevRes->bInit, 0, sizeof(MI_VIF_DevRes_t) - offsetof(MI_VIF_DevRes_t, bInit));
    pstDevRes->bInit = FALSE;

    return MI_SUCCESS;
}

MI_S32 MI_VIF_IMPL_DeInit(void)
{
    MI_VIF_CHN u32VifChn = 0;
    MI_VIF_PORT u32VifPort = 0;
    MI_VIF_DEV u32VifDev = 0;

    DBG_ENTER(2633, "");

    if (_stModRes.u8InitCnt == 0)
    {
        DBG_ERR(2637, "-------------------MI_VIF already DeInit, return ok !-----------------------\n");
        return MI_SUCCESS;
    }

    if (--_stModRes.u8InitCnt)
    {
        DBG_WRN(2641, "have another bin connect MI_VIF not Deinit\n");
        return MI_SUCCESS;
    }
    DBG_INFO(2644, "MI_VIF_IMPL_DeInit !\n");

    for (u32VifChn = 0; u32VifChn < MI_VIF_MAX_CHN_NUM; u32VifChn++)
    {
        for (u32VifPort = 0; u32VifPort < MI_VIF_MAX_PORT_NUM; u32VifPort++)
        {
            MI_VIF_IMPL_DisableChnPort(u32VifChn, u32VifPort);
        }
    }

    for (u32VifDev = 0; u32VifDev < MI_VIF_MAX_DEV_NUM; u32VifDev++)
    {
        MI_VIF_IMPL_DisableDev(u32VifDev);
    }

    DBG_ENTER(2659, "MHal_VIF_StopMCU");
    if (MHAL_SUCCESS != MHal_VIF_StopMCU())
    {
        DBG_ERR(2662, "MHal_VIF_StopMCU failed!\n");
        MI_SYS_BUG_ON(2663, 1);
    }

    DBG_ENTER(2666, "MHal_VIF_Deinit");
    if (MHAL_SUCCESS != MHal_VIF_Deinit())
    {
        DBG_ERR(2669, "create MHal_VIF_Deinit failed!\n");
        MI_SYS_BUG_ON(2670, 1);
    }

    for (u32VifDev = 0; u32VifDev < MI_VIF_MAX_DEV_NUM; u32VifDev++)
    {
        _MI_VIF_DestroyDevice(u32VifDev);
    }
    CamOsMutexDestroy(&_stModRes.stMutex);

    return MI_SUCCESS;
}

MI_S32 MI_VIF_IMPL_SetDevAttr(MI_VIF_DEV u32VifDev, MI_VIF_DevAttr_t *pstDevAttr)
{
    MI_U8 u8DevId = 0;
    MI_VIF_DevRes_t *pstMainDevRes = &_stModRes.stDevRes[u32VifDev];
    MI_U8 u8DevMapCnt = 0;

    DBG_ENTER(2687, "dev %d,intfmode %d,workmode %d,HDRtype %d,clkedge %d,dataSeq %d,bitorder %d, Hsyncpolar %d, vsyncPolarity %d, pclkPolarity %d, hsyncdelay %d, vsyncdelay %d, pclkdelay %d, multiDevMap %d\n",
              u32VifDev, pstDevAttr->eIntfMode, pstDevAttr->eWorkMode, pstDevAttr->eHDRType, pstDevAttr->eClkEdge,
              pstDevAttr->eDataSeq, pstDevAttr->eBitOrder, pstDevAttr->stSyncAttr.eHsyncPolarity,
              pstDevAttr->stSyncAttr.eVsyncPolarity, pstDevAttr->stSyncAttr.ePclkPolarity, pstDevAttr->stSyncAttr.HsyncDelay,
              pstDevAttr->stSyncAttr.VsyncDelay, pstDevAttr->stSyncAttr.PclkDelay, pstDevAttr->u32DevStitchMask);

    MI_VIF_CHECK_DEVID(2692, u32VifDev);
    MI_VIF_CHECK_POINTER(2693, pstDevAttr);

    if (pstDevAttr->eWorkMode == E_MI_VIF_WORK_MODE_RGB_REALTIME && pstDevAttr->u32DevStitchMask != 0)
    {
        DBG_ERR(2698, "workmode %d, multidevmap %d, not support \n", pstDevAttr->eWorkMode, pstDevAttr->u32DevStitchMask);
    }

    pstDevAttr->u32DevStitchMask |= 1 << u32VifDev;

    for (u8DevId = 0; u8DevId < MI_VIF_MAX_DEV_NUM; u8DevId++)
    {
        MI_VIF_DevRes_t *pstDevRes = &_stModRes.stDevRes[u8DevId];
        MHal_VIF_DevCfg_t stDevAttr;
        MHalAllocPhyMem_t stAlloc;

        memset(&stAlloc, 0, sizeof(stAlloc));

        if (pstDevAttr->u32DevStitchMask & (1 << u8DevId))
        {
            memcpy(&pstDevRes->stDevAttr, pstDevAttr, sizeof(MI_VIF_DevAttr_t));
            pstDevRes->u8DevId = u8DevId;
            pstDevRes->u8MainDevId = u32VifDev;

            if (pstDevRes->bEnable == TRUE)
            {
                DBG_ERR(2722, "dev %d has enabled!\n", u8DevId);
                return MI_ERR_VIF_FAILED_DEVNOTDISABLE;
            }

            _mi_vif_CheckDevAttr(pstDevAttr);

            stDevAttr.eIntfMode = (MHal_VIF_IntfMode_e)pstDevAttr->eIntfMode;
            stDevAttr.eWorkMode = (MHal_VIF_WorkMode_e)pstDevAttr->eWorkMode;
            stDevAttr.eHDRMode = (MHalHDRType_e)pstDevAttr->eHDRType;
            stDevAttr.eClkEdge = (MHal_VIF_ClkEdge_e)pstDevAttr->eClkEdge;
            stDevAttr.eDataSeq = (MHal_VIF_DataYuvSeq_e)pstDevAttr->eDataSeq;
            stDevAttr.eBitSwap = pstDevAttr->eBitOrder;
            stDevAttr.tSyncAttr.eHsyncPolarity = (MHal_VIF_Polar_e)pstDevAttr->stSyncAttr.eHsyncPolarity;
            stDevAttr.tSyncAttr.eVsyncPolarity = (MHal_VIF_Polar_e)pstDevAttr->stSyncAttr.eVsyncPolarity;
            stDevAttr.tSyncAttr.ePclkPolarity = (MHal_VIF_Polar_e)pstDevAttr->stSyncAttr.ePclkPolarity;
            stDevAttr.tSyncAttr.HsyncDelay = pstDevAttr->stSyncAttr.HsyncDelay;
            stDevAttr.tSyncAttr.VsyncDelay = pstDevAttr->stSyncAttr.VsyncDelay;
            stDevAttr.tSyncAttr.PclkDelay = pstDevAttr->stSyncAttr.PclkDelay;

            stAlloc.alloc = _MI_VIF_IMPL_MiSysAlloc;
            stAlloc.free = _MI_VIF_IMPL_MiSysFree;
            stAlloc.map = _MI_VIF_IMPL_MiSysMap;
            stAlloc.unmap = _MI_VIF_IMPL_MiSysUnMap;
            stAlloc.flush_cache = _MI_VIF_IMPL_MiSysFlashCache;

            DBG_ENTER(2747, "MHal_VIF_DevSetConfig u32VifDev %d, intfmode %d, workmode %d,clkedge %d, eHDRMode %d, dataseq %d, bitswap %d, H/V/Pclk polarity(%d,%d,%d), H/V/Pclk Delay(%d,%d,%d)\n",
                      u8DevId, stDevAttr.eIntfMode, stDevAttr.eWorkMode, stDevAttr.eClkEdge, stDevAttr.eHDRMode,
                      stDevAttr.eDataSeq, stDevAttr.eBitSwap, stDevAttr.tSyncAttr.eHsyncPolarity,
                      stDevAttr.tSyncAttr.eVsyncPolarity, stDevAttr.tSyncAttr.ePclkPolarity, stDevAttr.tSyncAttr.HsyncDelay,
                      stDevAttr.tSyncAttr.VsyncDelay, stDevAttr.tSyncAttr.PclkDelay);
            if (MHAL_SUCCESS != MHal_VIF_DevSetConfig(u8DevId, &stDevAttr, &stAlloc))
            {
                DBG_ERR(2753, "DevSetConfig failed!\n");
                MI_SYS_BUG_ON(2754, 1);
            }
            u8DevMapCnt++;
        }
    }
    pstMainDevRes->u32DevMapCnt = u8DevMapCnt;
    DBG_EXIT(2763, "");

    return MI_SUCCESS;
}

MI_S32 MI_VIF_IMPL_GetDevAttr(MI_VIF_DEV u32VifDev, MI_VIF_DevAttr_t *pstDevAttr)
{
    MI_VIF_DevRes_t *pstDevRes = NULL;

    DBG_ENTER(2770, "dev %d\n", u32VifDev);
    MI_VIF_CHECK_DEVID(2772, u32VifDev);
    MI_VIF_CHECK_POINTER(2773, pstDevAttr);

    pstDevRes = &_stModRes.stDevRes[u32VifDev];
    memcpy(pstDevAttr, &pstDevRes->stDevAttr, sizeof(MI_VIF_DevAttr_t));
    DBG_EXIT(2778, "dev %d,intfmode %d,workmode %d,HDRtype %d,clkedge %d,dataSeq %d,bitorder %d, Hsyncpolar %d, vsyncPolarity %d, pclkPolarity %d, hsyncdelay %d, vsyncdelay %d, pclkdelay %d\n",
             u32VifDev, pstDevAttr->eIntfMode, pstDevAttr->eWorkMode, pstDevAttr->eHDRType, pstDevAttr->eClkEdge,
             pstDevAttr->eDataSeq, pstDevAttr->eBitOrder, pstDevAttr->stSyncAttr.eHsyncPolarity,
             pstDevAttr->stSyncAttr.eVsyncPolarity, pstDevAttr->stSyncAttr.ePclkPolarity, pstDevAttr->stSyncAttr.HsyncDelay,
             pstDevAttr->stSyncAttr.VsyncDelay, pstDevAttr->stSyncAttr.PclkDelay);

    return MI_SUCCESS;
}

MI_S32 MI_VIF_IMPL_EnableDev(MI_VIF_DEV u32VifDev)
{
    MI_VIF_DevRes_t *pstMainDevRes = NULL;
    MI_U8 u8DevId = 0;
    MHal_VIFDev2SnrPadMuxConf_t stVifDev2SnrPad[MI_VIF_MAX_DEV_NUM];

    MI_VIF_CHECK_DEVID(2790, u32VifDev);

    memset(stVifDev2SnrPad, 0, sizeof(stVifDev2SnrPad));
    pstMainDevRes = &_stModRes.stDevRes[u32VifDev];
    DBG_ENTER(2796, "dev:%d, MultiDevMap %d \n", u32VifDev, pstMainDevRes->stDevAttr.u32DevStitchMask);

    for (u8DevId = 0; u8DevId < MI_VIF_MAX_DEV_NUM; u8DevId++)
    {
        MI_VIF_DevRes_t *pstSubDevRes = &_stModRes.stDevRes[u8DevId];

        if (!(pstMainDevRes->stDevAttr.u32DevStitchMask & (1 << u8DevId)))
            continue;

        DBG_ENTER(2807, "dev:%d bEnable:%d\n", u8DevId, pstSubDevRes->bEnable);
        if (pstSubDevRes->bEnable == FALSE)
        {
            DBG_ENTER(2811, "MHal_VIF_DevEnable:dev %d\n", u8DevId);
            if (MHAL_SUCCESS != MHal_VIF_DevEnable(u8DevId))
            {
                DBG_ERR(2814, "DevSetConfig failed!\n");
                return E_MI_ERR_FAILED;
            }
            pstSubDevRes->bEnable = TRUE;
        }
        DBG_EXIT(2820, "dev: %d isEnable: %d\n", u8DevId, pstSubDevRes->bEnable);
    }

    return MI_SUCCESS;
}

MI_S32 MI_VIF_IMPL_SetDevMclk(MI_VIF_DEV u32VifDev, MI_VIF_MclkSource_e eMclk)
{
    return MI_SUCCESS;
}

MI_S32 MI_VIF_IMPL_GetDevMclk(MI_VIF_DEV u32VifDev, MI_VIF_MclkSource_e *peMclk)
{
    return MI_SUCCESS;
}

MI_S32 MI_VIF_IMPL_DisableDev(MI_VIF_DEV u32VifDev)
{
    MI_VIF_DevRes_t *pstMainDevRes = NULL;
    MI_U8 u8DevId = 0;
    MI_U8 u8ChnId = 0;
    MI_U8 u8PortId = 0;

    MI_VIF_CHECK_DEVID(2842, u32VifDev);

    pstMainDevRes = &_stModRes.stDevRes[u32VifDev];
    for (u8DevId = 0; u8DevId < MI_VIF_MAX_DEV_NUM; u8DevId++)
    {
        MI_VIF_DevRes_t *pstSubDevRes = &_stModRes.stDevRes[u8DevId];

        if (!(pstMainDevRes->stDevAttr.u32DevStitchMask & (1 << u8DevId)))
            continue;

        DBG_ENTER(2855, "2VifDev:%d bEnable:%d\n", u8DevId, pstSubDevRes->bEnable);

        for (u8ChnId = 0; u8ChnId < MI_VIF_MAX_CHN_NUM_PER_DEV; u8ChnId++)
        {
            MI_VIF_ChnRes_t *pstVifChnRes = &pstSubDevRes->astChnRes[u8ChnId];
            MI_U8 u8VifChnInModule = MI_VIF_GET_MODULE_CHN_ID(u8DevId, u8ChnId);

            for (u8PortId = 0; u8PortId < MI_VIF_MAX_PORT_NUM; u8PortId++)
            {
                MI_VIF_PortRes_t *pstPortRes = &pstVifChnRes->stPortRes[u8PortId];

                if (pstPortRes->bEnable == TRUE)
                {
                    DBG_ERR(2866, "vif dev %d,chn%d, port%d, is enable, cannot MI_VIF_DisableDev, need MI_VIF_DisableChnPort first \n",
                            u32VifDev, u8VifChnInModule, u8PortId);
                    return MI_ERR_VIF_FAILED_NOTCONFIG;
                }
            }
        }

        if (pstSubDevRes->bEnable == TRUE)
        {
            DBG_ENTER(2875, "MHal_VIF_DevDisable:dev %d\n", u8DevId);
            if (MHAL_SUCCESS != MHal_VIF_DevDisable(u8DevId))
            {
                DBG_ERR(2878, "DisableDev failed!\n");
                return E_MI_ERR_FAILED;
            }
            pstSubDevRes->bEnable = FALSE;
        }

        for (u8ChnId = 0; u8ChnId < MI_VIF_MAX_CHN_NUM_PER_DEV; u8ChnId++)
        {
            MI_VIF_ChnRes_t *pstVifChnRes = &pstSubDevRes->astChnRes[u8ChnId];
            MI_U32 u32PipeId = pstVifChnRes->u32PipeId;

            if (u32PipeId < MI_VIF_MAX_PIPE_NUM)
            {
                _stModRes.stPipeAttr[u32PipeId].u8VifChnId = MI_VIF_CHN_ID_NONE;
                _stModRes.stPipeAttr[u32PipeId].bUsed = FALSE;
                pstVifChnRes->u32PipeId = MI_VIF_PIPE_ID_AUTO;
            }
        }
        DBG_EXIT(2899, "u32VifDev: %d isEnable: %d\n", u8DevId, pstSubDevRes->bEnable);
    }

    return MI_SUCCESS;
}

MI_S32 MI_VIF_IMPL_SetChnAttr(MI_VIF_DEV u32VifDev, MI_VIF_CHN u32VifChn, MI_VIF_ChnAttr_t *pstChnAttr)
{
    MI_VIF_CHN u32VifChnNumInDev = MI_VIF_GET_CHN_ID_PER_DEV(u32VifChn);
    MI_VIF_DevRes_t *pstMainDevRes = &_stModRes.stDevRes[u32VifDev];
    MI_S32 s32Ret = MI_SUCCESS;
    MI_U8 u8DevId = 0;
    MI_VIF_ChnRes_t *pstMainChnRes = &pstMainDevRes->astChnRes[u32VifChnNumInDev];

    DBG_ENTER(2912, "dev %d Chn:%d,cap(%d,%d,%d,%d),pixel %d\n", u32VifDev, u32VifChn, pstChnAttr->stInputRect.u16X,
              pstChnAttr->stInputRect.u16Y, pstChnAttr->stInputRect.u16Width, pstChnAttr->stInputRect.u16Height,
              pstChnAttr->eInputPixel);

    MI_VIF_CHECK_DEVID(2915, u32VifDev);
    MI_VIF_CHECK_CHNID(2916, u32VifChn);
    MI_VIF_CHECK_POINTER(2917, pstChnAttr);

    MI_VIF_CHN_DOWN_WRITE(2920, pstMainChnRes);

    for (u8DevId = 0; u8DevId < MI_VIF_MAX_DEV_NUM; u8DevId++)
    {
        MI_VIF_DevRes_t *pstSubDevRes = &_stModRes.stDevRes[u8DevId];
        MI_VIF_ChnRes_t *pstSubChnRes = &pstSubDevRes->astChnRes[u32VifChnNumInDev];
        MHalPixelFormat_e eMhalPixFormat = E_MHAL_PIXEL_FRAME_FORMAT_MAX;
        MHalDataPrecision_e eMhalDataPrec = E_MHAL_DATA_PRECISION_MAX;
        MI_U32 u32MhalVifChn = MI_VIF_GET_MODULE_CHN_ID(u8DevId, u32VifChnNumInDev);

        if (!(pstMainDevRes->stDevAttr.u32DevStitchMask & (1 << u8DevId)))
            continue;

        if (pstSubDevRes->bEnable == FALSE)
        {
            DBG_ERR(2938, "dev %d not enabled!\n", u8DevId);
            s32Ret = MI_ERR_VIF_FAILED_DEVNOTENABLE;
            goto EXIT;
        }

        _MI_VIF_TransPixelFormatToMhal(pstChnAttr->eInputPixel, &eMhalPixFormat, &eMhalDataPrec);

        if (pstSubChnRes->bHaveChnCfg == FALSE && pstChnAttr->stInputRect.u16Width > 0 && pstChnAttr->stInputRect.u16Height > 0)
        {
            MHal_VIF_ChnCfg_t stChnAttr;

            memset(&stChnAttr, 0, sizeof(stChnAttr));

            if (bFBCMode == TRUE && pstSubDevRes->stDevAttr.eWorkMode == E_MI_VIF_WORK_MODE_RGB_FRAMEMODE
                && (eMhalDataPrec == E_MHAL_DATA_PRECISION_10BPP || eMhalDataPrec == E_MHAL_DATA_PRECISION_12BPP))
            {
                stChnAttr.u32DmaFbcEnable = TRUE;
            }

            stChnAttr.stCapRect.u16X = pstChnAttr->stInputRect.u16X;
            stChnAttr.stCapRect.u16Y = pstChnAttr->stInputRect.u16Y;
            stChnAttr.stCapRect.u16Width = pstChnAttr->stInputRect.u16Width;
            stChnAttr.stCapRect.u16Height = pstChnAttr->stInputRect.u16Height;
            stChnAttr.ePixFormat = eMhalPixFormat;
            stChnAttr.eDataPrec = eMhalDataPrec;
            stChnAttr.eScanMode = 0;
            stChnAttr.eFrameRate = E_MHAL_VIF_FRAMERATE_FULL;
            stChnAttr.eCapSel = E_MHAL_FIELDTYPE_BOTH;

            DBG_ENTER(2978, "MHal_VIF_ChnSetConfig:vif channel %d, workmode %d,pixel %d dataprec %d, FBCmode %d, crop(%d,%d,%d,%d)\n",
                      u32MhalVifChn, pstSubDevRes->stDevAttr.eWorkMode, stChnAttr.ePixFormat, stChnAttr.eDataPrec,
                      stChnAttr.u32DmaFbcEnable, stChnAttr.stCapRect.u16X, stChnAttr.stCapRect.u16Y,
                      stChnAttr.stCapRect.u16Width, stChnAttr.stCapRect.u16Height);

            if (MHAL_SUCCESS != MHal_VIF_ChnSetConfig(u32MhalVifChn, &stChnAttr))
            {
                DBG_ERR(2984, "ChnSetConfig failed!\n");
                MI_SYS_BUG_ON(2985, 1);
            }
            else
            {
                pstSubChnRes->bHaveChnCfg = TRUE;
                bHDN = FALSE;
            }

            memcpy(&pstSubChnRes->stChnAttr, pstChnAttr, sizeof(MI_VIF_ChnAttr_t));
            pstSubChnRes->stMhalChnAttr = stChnAttr;
        }
        else
        {
            DBG_WRN(3004, "dev%d chn%d bhanvecfg%d CapRect(%d,%d) param err\n", u32VifDev, u32VifChn, pstSubChnRes->bHaveChnCfg,
                    pstChnAttr->stInputRect.u16Width, pstChnAttr->stInputRect.u16Height);
        }
    }

    DBG_EXIT(3011, "");

EXIT:
    MI_VIF_CHN_UP_WRITE(3015, pstMainChnRes);

    return s32Ret;
}

MI_S32 MI_VIF_IMPL_GetChnAttr(MI_VIF_DEV u32VifDev, MI_VIF_CHN u32VifChn, MI_VIF_ChnAttr_t *pstChnAttr)
{
    MI_VIF_DevRes_t *pstDevRes = NULL;
    MI_S32 s32Ret = MI_SUCCESS;
    MI_VIF_ChnRes_t *pstChnRes = NULL;
    MI_VIF_CHN u32VifChnNumInDev = MI_VIF_GET_CHN_ID_PER_DEV(u32VifChn);

    DBG_ENTER(3025, "\n");
    MI_VIF_CHECK_DEVID(3027, u32VifDev);
    MI_VIF_CHECK_CHNID(3028, u32VifChn);
    MI_VIF_CHECK_POINTER(3029, pstChnAttr);

    pstDevRes = &_stModRes.stDevRes[u32VifDev];
    pstChnRes = &pstDevRes->astChnRes[u32VifChnNumInDev];
    MI_VIF_CHN_DOWN_WRITE(3032, pstChnRes);

    memcpy(pstChnAttr, &pstChnRes->stChnAttr, sizeof(MI_VIF_ChnAttr_t));
    DBG_EXIT(3036, "dev %d Chn:%d,cap(%d,%d,%d,%d),pixel %d\n", u32VifDev, u32VifChn, pstChnAttr->stInputRect.u16X,
             pstChnAttr->stInputRect.u16Y, pstChnAttr->stInputRect.u16Width, pstChnAttr->stInputRect.u16Height,
             pstChnAttr->eInputPixel);
    MI_VIF_CHN_UP_WRITE(3039, pstChnRes);

    return s32Ret;
}

MI_S32 MI_VIF_IMPL_SetChnPortAttr(MI_VIF_CHN u32VifChn, MI_VIF_PORT u32ChnPort, MI_VIF_ChnPortAttr_t *pstAttr)
{
    MI_VIF_DEV u32VifDev = MI_VIF_GET_DEV_ID(u32VifChn);
    MI_VIF_CHN u32VifChnNumInDev = MI_VIF_GET_CHN_ID_PER_DEV(u32VifChn);
    MI_VIF_DevRes_t *pstMainDevRes = &_stModRes.stDevRes[u32VifDev];
    MI_S32 s32Ret = MI_SUCCESS;
    MI_U8 u8DevId = 0;
    MI_VIF_ChnRes_t *pstMainChnRes = &pstMainDevRes->astChnRes[u32VifChnNumInDev];

    DBG_ENTER(3053, "Chn:%d,Port:%d,cap(%d,%d,%d,%d),destsize(%d,%d),fieldTye %d,scanmode %d,pixel %d,framerate %d,linecount %d\n",
              u32VifChn, u32ChnPort, pstAttr->stCapRect.u16X, pstAttr->stCapRect.u16Y, pstAttr->stCapRect.u16Width,
              pstAttr->stCapRect.u16Height, pstAttr->stDestSize.u16Width, pstAttr->stDestSize.u16Height, pstAttr->eCapSel,
              pstAttr->eScanMode, pstAttr->ePixFormat, pstAttr->eFrameRate, pstAttr->u32FrameModeLineCount);

    MI_VIF_CHECK_CHNID(3057, u32VifChn);
    MI_VIF_CHECK_PORTID(3058, u32ChnPort);
    MI_VIF_CHECK_POINTER(3059, pstAttr);

    MI_VIF_CHN_DOWN_WRITE(3062, pstMainChnRes);

    for (u8DevId = 0; u8DevId < MI_VIF_MAX_DEV_NUM; u8DevId++)
    {
        MI_VIF_DevRes_t *pstSubDevRes = &_stModRes.stDevRes[u8DevId];
        MI_VIF_ChnRes_t *pstSubChnRes = &pstSubDevRes->astChnRes[u32VifChnNumInDev];
        MI_VIF_PortRes_t *pstPortRes = &pstSubChnRes->stPortRes[u32ChnPort];
        MHalPixelFormat_e eMhalPixFormat = E_MHAL_PIXEL_FRAME_FORMAT_MAX;
        MHalDataPrecision_e eMhalDataPrec = E_MHAL_DATA_PRECISION_MAX;
        MI_U32 u32MhalVifChn = MI_VIF_GET_MODULE_CHN_ID(u8DevId, u32VifChnNumInDev);

        if (!(pstMainDevRes->stDevAttr.u32DevStitchMask & (1 << u8DevId)))
            continue;

        if (pstSubDevRes->bEnable == FALSE)
        {
            DBG_ERR(3082, "dev %d not enabled!\n", u8DevId);
            s32Ret = MI_ERR_VIF_FAILED_DEVNOTENABLE;
            goto EXIT;
        }

        if (MI_SUCCESS != _mi_vif_CheckChnPortAttr(u32MhalVifChn, u32ChnPort, pstAttr))
        {
            s32Ret = MI_ERR_VIF_NOT_SUPPORT;
            goto EXIT;
        }

        _MI_VIF_TransPixelFormatToMhal(pstAttr->ePixFormat, &eMhalPixFormat, &eMhalDataPrec);
        if (bFBCMode == TRUE && (eMhalDataPrec == E_MHAL_DATA_PRECISION_10BPP || eMhalDataPrec == E_MHAL_DATA_PRECISION_12BPP))
        {
            pstPortRes->bFbcEn = TRUE;
        }
        else
        {
            pstPortRes->bFbcEn = FALSE;
        }

        if (u32ChnPort == 1)
        {
            if ((eMhalPixFormat != E_MHAL_PIXEL_FRAME_RGB_BAYER_RG && eMhalPixFormat != E_MHAL_PIXEL_FRAME_RGB_BAYER_GR
                 && eMhalPixFormat != E_MHAL_PIXEL_FRAME_RGB_BAYER_BG && eMhalPixFormat != E_MHAL_PIXEL_FRAME_RGB_BAYER_GB)
                || eMhalDataPrec != E_MHAL_DATA_PRECISION_12BPP)
            {
                DBG_ERR(3113, "port1 only support bayer 12bit format \n");
                s32Ret = MI_ERR_VIF_NOT_SUPPORT;
                goto EXIT;
            }
        }

        if (pstSubChnRes->bHaveChnCfg == FALSE)
        {
            MHal_VIF_ChnCfg_t stChnAttr;

            memset(&stChnAttr, 0, sizeof(stChnAttr));
            stChnAttr.stCapRect.u16X = pstAttr->stCapRect.u16X;
            stChnAttr.stCapRect.u16Y = pstAttr->stCapRect.u16Y;
            stChnAttr.stCapRect.u16Width = pstAttr->stCapRect.u16Width;
            stChnAttr.stCapRect.u16Height = pstAttr->stCapRect.u16Height;
            stChnAttr.ePixFormat = eMhalPixFormat;
            stChnAttr.eDataPrec = eMhalDataPrec;
            stChnAttr.eScanMode = (MHalFrameScanMode_e)pstAttr->eScanMode;
            stChnAttr.eFrameRate = (MHal_VIF_FrameRate_e)pstAttr->eFrameRate;
            stChnAttr.eCapSel = (MHalFieldType_e)pstAttr->eCapSel;

            if (pstSubDevRes->stDevAttr.eWorkMode == E_MI_VIF_WORK_MODE_RGB_FRAMEMODE)
            {
                stChnAttr.u32DmaFbcEnable = pstPortRes->bFbcEn;
            }

            DBG_ENTER(3145, "MHal_VIF_ChnSetConfig:vif channel %d, workmode %d,pixel %d dataprec %d, FBCmode %d, crop(%d,%d,%d,%d)\n",
                      u32MhalVifChn, pstSubDevRes->stDevAttr.eWorkMode, stChnAttr.ePixFormat, stChnAttr.eDataPrec,
                      stChnAttr.u32DmaFbcEnable, stChnAttr.stCapRect.u16X, stChnAttr.stCapRect.u16Y,
                      stChnAttr.stCapRect.u16Width, stChnAttr.stCapRect.u16Height);

            if (MHAL_SUCCESS != MHal_VIF_ChnSetConfig(u32MhalVifChn, &stChnAttr))
            {
                DBG_ERR(3151, "ChnSetConfig failed!\n");
                MI_SYS_BUG_ON(3152, 1);
            }

            memcpy(&pstSubChnRes->stChnAttr.stInputRect, &stChnAttr.stCapRect, sizeof(MI_SYS_WindowRect_t));
            pstSubChnRes->stChnAttr.eInputPixel = pstAttr->ePixFormat;
            pstSubChnRes->stMhalChnAttr = stChnAttr;
            bHDN = FALSE;
        }

        if (bHDN)
        {
            pstAttr->stDestSize.u16Width = pstAttr->stDestSize.u16Width / 2;
            pstAttr->stCapRect.u16Width = pstAttr->stCapRect.u16Width / 2;
        }

        pstPortRes->u32OutputExtHeight = 0;
        MI_COMMON_Print("HDN_sample %d, extheight %d \n", bHDN, pstPortRes->u32OutputExtHeight);
        pstPortRes->stChnPortAttr = *pstAttr;
        pstPortRes->stChnPortAttr.u32FrameModeLineCount = pstAttr->u32FrameModeLineCount ? pstAttr->u32FrameModeLineCount : pstAttr->stCapRect.u16Height;
        pstPortRes->eMhalPixFormat = eMhalPixFormat;
        pstPortRes->eMhalDataPrec = eMhalDataPrec;
        pstPortRes->u32BindMode = pstSubDevRes->stDevAttr.eWorkMode == E_MI_VIF_WORK_MODE_RGB_REALTIME ? E_MI_SYS_BIND_TYPE_REALTIME : E_MI_SYS_BIND_TYPE_FRAME_BASE;
    }

    DBG_EXIT(3195, "");

EXIT:
    MI_VIF_CHN_UP_WRITE(3199, pstMainChnRes);

    return s32Ret;
}

MI_S32 MI_VIF_IMPL_GetChnPortAttr(MI_VIF_CHN u32VifChn, MI_VIF_PORT u32ChnPort, MI_VIF_ChnPortAttr_t *pstAttr)
{
    MI_VIF_DEV u32VifDev = MI_VIF_GET_DEV_ID(u32VifChn);
    MI_VIF_CHN u32VifChnNumInDev = MI_VIF_GET_CHN_ID_PER_DEV(u32VifChn);
    MI_VIF_DevRes_t *pstDevRes = &_stModRes.stDevRes[u32VifDev];
    MI_VIF_ChnRes_t *pstChnRes = NULL;
    MI_VIF_PortRes_t *pstPortRes = NULL;

    DBG_ENTER(3210, "Chn:%d Port:%d\n", u32VifChn, u32ChnPort);
    MI_VIF_CHECK_CHNID(3212, u32VifChn);
    MI_VIF_CHECK_PORTID(3213, u32ChnPort);
    MI_VIF_CHECK_POINTER(3214, pstAttr);

    pstChnRes = &pstDevRes->astChnRes[u32VifChnNumInDev];
    pstPortRes = &pstChnRes->stPortRes[u32ChnPort];
    MI_VIF_CHN_DOWN_WRITE(3219, pstChnRes);
    memcpy(pstAttr, &pstPortRes->stChnPortAttr, sizeof(MI_VIF_ChnPortAttr_t));
    MI_VIF_CHN_UP_WRITE(3221, pstChnRes);
    DBG_EXIT(3222, "Chn:%d,Port:%d,cap(%d,%d,%d,%d),destsize(%d,%d),fieldTye %d,scanmode %d,pixel %d,framerate %d,linecount %d\n",
             u32VifChn, u32ChnPort, pstAttr->stCapRect.u16X, pstAttr->stCapRect.u16Y, pstAttr->stCapRect.u16Width,
             pstAttr->stCapRect.u16Height, pstAttr->stDestSize.u16Width, pstAttr->stDestSize.u16Height, pstAttr->eCapSel,
             pstAttr->eScanMode, pstAttr->ePixFormat, pstAttr->eFrameRate, pstAttr->u32FrameModeLineCount);

    return MI_SUCCESS;
}

MI_S32 MI_VIF_IMPL_EnableChnPort(MI_VIF_CHN u32VifChn, MI_VIF_PORT u32ChnPort)
{
    MI_VIF_DEV u32VifDev = MI_VIF_GET_DEV_ID(u32VifChn);
    MI_VIF_CHN u32VifChnNumInDev = MI_VIF_GET_CHN_ID_PER_DEV(u32VifChn);
    MHal_VIF_EventType_e eCallBackEvenType = E_VIF_EVENT_FRAME_START;
    MI_VIF_DevRes_t *pstMainDevRes = &_stModRes.stDevRes[u32VifDev];
    MI_S32 s32Ret = MI_SUCCESS;
    MI_VIF_ChnRes_t *pstMainChnRes = &pstMainDevRes->astChnRes[u32VifChnNumInDev];
    MI_U8 u8DevId = 0;

    DBG_ENTER(3237, "Chn:%d Port:%d\n", u32VifChn, u32ChnPort);

    MI_VIF_CHECK_CHNID(3239, u32VifChn);
    MI_VIF_CHECK_PORTID(3240, u32ChnPort);

    MI_VIF_CHN_DOWN_WRITE(3244, pstMainChnRes);
    for (u8DevId = 0; u8DevId < MI_VIF_MAX_DEV_NUM; u8DevId++)
    {
        MI_VIF_DevRes_t *pstSubDevRes = &_stModRes.stDevRes[u8DevId];
        MI_VIF_ChnRes_t *pstSubChnRes = &pstSubDevRes->astChnRes[u32VifChnNumInDev];
        MI_VIF_PortRes_t *pstPortRes = &pstSubChnRes->stPortRes[u32ChnPort];
        MI_U32 u32MhalVifChn = MI_VIF_GET_MODULE_CHN_ID(u8DevId, u32VifChnNumInDev);

        if (!(pstMainDevRes->stDevAttr.u32DevStitchMask & (1 << u8DevId)))
            continue;

        if (pstSubDevRes->bEnable == FALSE)
        {
            DBG_ERR(3262, "dev %d not enabled!\n", u8DevId);
            s32Ret = MI_ERR_VIF_FAILED_DEVNOTENABLE;
            goto EXIT;
        }

        if (pstSubChnRes->bEnable == FALSE)
        {
            DBG_ENTER(3269, "MHal_VIF_ChnSetConfig:vif channel %d, pixel %d dataprec %d, FBCmode %d, crop(%d,%d,%d,%d)\n",
                      u32MhalVifChn, pstSubChnRes->stMhalChnAttr.ePixFormat, pstSubChnRes->stMhalChnAttr.eDataPrec,
                      pstSubChnRes->stMhalChnAttr.u32DmaFbcEnable, pstSubChnRes->stMhalChnAttr.stCapRect.u16X,
                      pstSubChnRes->stMhalChnAttr.stCapRect.u16Y, pstSubChnRes->stMhalChnAttr.stCapRect.u16Width,
                      pstSubChnRes->stMhalChnAttr.stCapRect.u16Height);
            MHal_VIF_ChnSetConfig(u32MhalVifChn, &pstSubChnRes->stMhalChnAttr);

            DBG_ENTER(3275, "MHal_VIF_ChnEnable:vif channel %d\n", u32MhalVifChn);
            if (MHAL_SUCCESS != MHal_VIF_ChnEnable(u32MhalVifChn))
            {
                DBG_ERR(3278, "ChnEnable failed!\n");
                s32Ret = E_MI_ERR_FAILED;
                goto EXIT;
            }

            DBG_ENTER(3283, "MHal_VIF_RegisterEventCallback:vif channel %d, eCallBackEvenType %d\n", u32MhalVifChn, eCallBackEvenType);
            MHal_VIF_RegisterEventCallback(u32MhalVifChn, eCallBackEvenType, _MI_ISR_FrameStartCallback, 0, pstSubDevRes);
            MHal_VIF_RegisterEventCallback(u32VifChn, E_VIF_EVENT_FRAME_END, _MI_ISR_FrameEndCallback, 0, pstSubDevRes);
            MHal_VIF_RegisterEventCallback(u32VifChn, E_VIF_EVENT_LINE_COUNT_HIT0, _MI_ISR_FrameLineCountCallback, 0, pstSubDevRes);

            eCallBackEvenType = E_VIF_EVENT_FIFO_FULL;
            DBG_ENTER(3289, "MHal_VIF_RegisterEventCallback:vif channel %d, eCallBackEvenType %d\n", u32MhalVifChn, eCallBackEvenType);
            MHal_VIF_RegisterEventCallback(u32MhalVifChn, eCallBackEvenType, _MI_ISR_FifoFullCallback, 0, pstSubDevRes);

            pstSubChnRes->bEnable = TRUE;
            pstSubChnRes->bNeedVifUnmask = TRUE;
        }
        else
        {
            DBG_ENTER(3297, "the channel has been enabled\n");
        }

        CamOsAtomicSet(&pstPortRes->stAtomTask, 0);
        pstPortRes->bEnable = TRUE;
    }

    if (u32ChnPort == 1)
        _stModRes.bAllPipeNeedUnmaskTogether = TRUE;

    MI_SYS_BUG_ON(3307, MI_SUCCESS != mi_sys_EnableChannel(pstMainDevRes->hMiDev, u32VifChn));
    MI_SYS_BUG_ON(3308, MI_SUCCESS != mi_sys_EnableOutputPort(pstMainDevRes->hMiDev, u32VifChn, 0, u32ChnPort));

EXIT:
    MI_VIF_CHN_UP_WRITE(3311, pstMainChnRes);

    DBG_EXIT(3313, "");

    return s32Ret;
}

MI_S32 MI_VIF_IMPL_DisableChnPort(MI_VIF_CHN u32VifChn, MI_VIF_PORT u32ChnPort)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_VIF_DEV u32VifDev = MI_VIF_GET_DEV_ID(u32VifChn);
    MI_VIF_CHN u32VifChnNumInDev = MI_VIF_GET_CHN_ID_PER_DEV(u32VifChn);
    MI_VIF_DevRes_t *pstMainDevRes = &_stModRes.stDevRes[u32VifDev];
    MI_S32 s32AtomCnt = 0;
    MI_U8 u8DevId = 0;
    MI_VIF_ChnRes_t *pstMainChnRes = &pstMainDevRes->astChnRes[u32VifChnNumInDev];
    MI_BOOL bHavePortEn = FALSE;

    DBG_ENTER(3329, "Chn:%d Port:%d\n", u32VifChn, u32ChnPort);

    MI_VIF_CHECK_CHNID(3331, u32VifChn);
    MI_VIF_CHECK_PORTID(3332, u32ChnPort);

    MI_VIF_CHN_DOWN_WRITE(3337, pstMainChnRes);
    for (u8DevId = 0; u8DevId < MI_VIF_MAX_DEV_NUM; u8DevId++)
    {
        MI_VIF_DevRes_t *pstSubDevRes = &_stModRes.stDevRes[u8DevId];
        MI_VIF_ChnRes_t *pstSubChnRes = &pstSubDevRes->astChnRes[u32VifChnNumInDev];
        MI_VIF_PortRes_t *pstPortRes = &pstSubChnRes->stPortRes[u32ChnPort];
        MI_U32 u32MhalVifChn = MI_VIF_GET_MODULE_CHN_ID(u8DevId, u32VifChnNumInDev);
        MI_U8 u8PortId = 0;

        if (!(pstMainDevRes->stDevAttr.u32DevStitchMask & (1 << u8DevId)))
            continue;

        if (pstPortRes->bEnable == FALSE)
            continue;

        pstPortRes->bEnable = FALSE;
        for (u8PortId = 0; u8PortId < MI_VIF_MAX_PORT_NUM; u8PortId++)
        {
            if (pstSubChnRes->stPortRes[u8PortId].bEnable == TRUE)
                bHavePortEn = TRUE;
        }

        if (bHavePortEn == FALSE)
        {
            DBG_ENTER(3369, "MHal_VIF_InputMask:vif channel %d  TRUE\n", u32MhalVifChn);
            if (MHAL_SUCCESS != MHal_VIF_InputMask(u32MhalVifChn, TRUE))
            {
                DBG_ERR(3372, "VIF chn %d, mask fail \n", u32MhalVifChn);
                s32Ret = E_MI_ERR_FAILED;
            }

            DBG_ENTER(3434, "MHal_VIF_ChnDisable:vif channel %d\n", u32MhalVifChn);
            if (MHAL_SUCCESS != MHal_VIF_ChnDisable(u32MhalVifChn))
            {
                DBG_ERR(3437, "ChnDisable failed!\n");
                MI_SYS_BUG_ON(3438, 1);
            }
            pstSubChnRes->bEnable = FALSE;
            pstSubChnRes->bHaveChnCfg = FALSE;
        }
    }
    MI_VIF_CHN_UP_WRITE(3448, pstMainChnRes);

    for (u8DevId = 0; u8DevId < MI_VIF_MAX_DEV_NUM; u8DevId++)
    {
        MI_VIF_DevRes_t *pstSubDevRes = &_stModRes.stDevRes[u8DevId];
        MI_VIF_ChnRes_t *pstSubChnRes = &pstSubDevRes->astChnRes[u32VifChnNumInDev];
        MI_VIF_PortRes_t *pstPortRes = &pstSubChnRes->stPortRes[u32ChnPort];
        MI_U32 u32MhalVifChn = MI_VIF_GET_MODULE_CHN_ID(u8DevId, u32VifChnNumInDev);

        if (!(pstMainDevRes->stDevAttr.u32DevStitchMask & (1 << u8DevId)))
            continue;

        while (CamOsAtomicRead(&pstPortRes->stAtomTask))
        {
            _MI_ISR_FrameStartCallback(u32MhalVifChn, E_VIF_EVENT_FRAME_START, NULL, pstSubDevRes);
            if (s32AtomCnt++ < 50)
            {
                CamOsMsSleep(20);
            }
            else
            {
                DBG_WRN(3474, "try 50, mhal not return %d buffer\n", CamOsAtomicRead(&pstPortRes->stAtomTask));
                break;
            }
        }

        pstPortRes->u32HalBufferHold = 0;
        pstPortRes->u32FrameRate = 0;
        pstPortRes->u32FrameCountJiffies = 0;
        pstPortRes->u32ProcessOutCount = 0;
        pstPortRes->u32QueryFrameNum = 0;
    }

    MI_SYS_BUG_ON(3488, MI_SUCCESS != mi_sys_DisableOutputPort(pstMainDevRes->hMiDev, u32VifChn, 0, u32ChnPort));

    if (bHavePortEn == FALSE)
        MI_SYS_BUG_ON(3492, MI_SUCCESS != mi_sys_DisableChannel(pstMainDevRes->hMiDev, u32VifChn));

    DBG_EXIT(3495, "");

    return s32Ret;
}

MI_S32 MI_VIF_IMPL_Query(MI_VIF_CHN u32VifChn, MI_VIF_PORT u32ChnPort, MI_VIF_ChnPortStat_t *pstStat)
{
    MI_VIF_DEV u32VifDev = MI_VIF_GET_DEV_ID(u32VifChn);
    MI_VIF_CHN u32VifChnNumInDev = MI_VIF_GET_CHN_ID_PER_DEV(u32VifChn);
    MI_VIF_DevRes_t *pstDevRes = &_stModRes.stDevRes[u32VifDev];
    MI_VIF_ChnRes_t *pstChnRes = NULL;
    MI_VIF_PortRes_t *pstPortRes = NULL;
    MHal_VIF_ChnStat_t stMhalChnStat;
    MS_BOOL err = 0;

    memset(&stMhalChnStat, 0, sizeof(stMhalChnStat));

    DBG_ENTER(3511, "chn %d, port %d\n", u32VifChn, u32ChnPort);
    MI_VIF_CHECK_CHNID(3513, u32VifChn);
    MI_VIF_CHECK_PORTID(3514, u32ChnPort);
    MI_VIF_CHECK_POINTER(3515, pstStat);

    pstChnRes = &pstDevRes->astChnRes[u32VifChnNumInDev];
    pstPortRes = &pstChnRes->stPortRes[u32ChnPort];
    MI_VIF_CHN_DOWN_WRITE(3520, pstChnRes);

    pstStat->bEnable = pstPortRes->bEnable;
    pstStat->u32PicHeight = pstPortRes->stChnPortAttr.stDestSize.u16Height;
    pstStat->u32PicWidth = pstPortRes->stChnPortAttr.stDestSize.u16Width;
    pstStat->u32FrameRate = pstPortRes->u32FrameRate;
    pstStat->u32IntCnt = pstDevRes->u32ISRNum;

    if (u32ChnPort == 0)
    {
        DBG_ENTER(3530, "MHal_VIF_ChnQuery:vif channel %d\n", u32VifChn);
        err = MHal_VIF_ChnQuery(u32VifChn, &stMhalChnStat);
    }
    else
    {
        DBG_ENTER(3535, "MHal_VIF_SubChnQuery:vif channel %d\n", u32VifChn);
        MHal_VIF_SubChnQuery(u32VifChn, &stMhalChnStat);
    }

    if (err == 0)
    {
        pstStat->u32VbFail = stMhalChnStat.u32VbFail;
        pstStat->u32LostInt = stMhalChnStat.nDropFrameCnt;
    }
    else
    {
        pstStat->u32VbFail = 0;
        pstStat->u32LostInt = 0;
        DBG_ERR(3548, "get vbfail lostin cnt err \n");
    }
    DBG_EXIT(3551, "enable %d, intCnt %d, framerate %d, lostInt %d, vbfail %d, pic(%dx%d)\n", pstStat->bEnable, pstStat->u32IntCnt,
             pstStat->u32FrameRate, pstStat->u32LostInt, pstStat->u32VbFail, pstStat->u32PicWidth, pstStat->u32PicHeight);
    MI_VIF_CHN_UP_WRITE(3553, pstChnRes);

    return MI_SUCCESS;
}

MI_S32 MI_VIF_IMPL_SetDev2SnrPadMux(MI_VIF_Dev2SnrPadMuxCfg_t *pstVifDevMap, MI_U8 u8Length)
{
    MI_U8 u8VifDevId = 0;
    MI_S32 s32Ret = MI_SUCCESS;
    MI_VIF_Dev2SnrPadMuxCfg_t *pstMiVifDevMap = NULL;

    if (u8Length > MI_VIF_MAX_DEV_NUM)
    {
        DBG_ERR(3564, "%d devices, there are %d\n", u8Length, MI_VIF_MAX_DEV_NUM);
        u8Length = MI_VIF_MAX_DEV_NUM;
    }

    pstMiVifDevMap = CamOsMemAlloc(sizeof(MI_VIF_Dev2SnrPadMuxCfg_t) * u8Length);
    if (pstMiVifDevMap == NULL)
    {
        DBG_ERR(3567, "vmalloc size %d fail\n", sizeof(MI_VIF_Dev2SnrPadMuxCfg_t) * u8Length);
        return MI_ERR_VIF_INVALID_NULL_PTR;
    }

    s32Ret = CamOsCopyFromUpperLayer(pstMiVifDevMap, pstVifDevMap, sizeof(MI_VIF_Dev2SnrPadMuxCfg_t) * u8Length);
    if (s32Ret != MI_SUCCESS)
    {
        DBG_ERR(3577, "copy from user Fail ret %d\n", s32Ret);
        CamOsMemRelease(pstMiVifDevMap);
        return MI_ERR_VIF_INVALID_PARA;
    }

    for (u8VifDevId = 0; u8VifDevId < u8Length; u8VifDevId++)
    {
        MI_VIF_DevRes_t *pDevctx = &_stModRes.stDevRes[u8VifDevId];

        DBG_ENTER(3584, "Devid %d, sensorPadId %d, planeid %d\n", u8VifDevId, pstMiVifDevMap[u8VifDevId].eSensorPadID,
                  pstMiVifDevMap[u8VifDevId].u32PlaneID);
        pDevctx->eBindSnrPadId = pstMiVifDevMap[u8VifDevId].eSensorPadID;
        pDevctx->u32PlaneId = pstMiVifDevMap[u8VifDevId].u32PlaneID;
    }
    MHal_VIF_SetVIFDev2SensorPadMux((MHal_VIFDev2SnrPadMuxConf_t *)pstMiVifDevMap, u8Length);

    CamOsMemRelease(pstMiVifDevMap);
    return MI_SUCCESS;
}

MI_S32 MI_VIF_IMPL_GetDevStatus(MI_VIF_DEV u32Vifdev, MI_VIF_DevStatus_t *pstVifDevStatus)
{
    MI_U32 u32VifDevId = u32Vifdev;
    MI_U32 u32VifSubDevId = 0;
    MI_VIF_DevRes_t *pstMainDevRes = NULL;
    MI_VIF_DevRes_t *pstSubDevRes = NULL;
    MHal_VIFDev2SnrPadMuxConf_t stMhalVifDevStatus[MI_VIF_MAX_DEV_NUM];

    if (u32VifDevId >= MI_VIF_MAX_DEV_NUM)
    {
        DBG_ERR(3605, "Vif dev  %d is bigger than max %d\n", u32VifDevId, MI_VIF_MAX_DEV_NUM);
        return MI_ERR_VIF_INVALID_PARA;
    }
    MI_VIF_CHECK_POINTER(3608, pstVifDevStatus);

    DBG_ENTER(3610, "Devid %d\n", u32VifDevId);
    memset(pstVifDevStatus, 0, sizeof(MI_VIF_DevStatus_t));
    MHal_VIF_GetVIFDev2SensorPadMux(stMhalVifDevStatus, MI_VIF_MAX_DEV_NUM);
    pstMainDevRes = &_stModRes.stDevRes[u32VifDevId];
    pstVifDevStatus->stDev2SensrPad.eSensorPadID = (MI_VIF_SNRPad_e)stMhalVifDevStatus[u32VifDevId].eSNRPADId;
    pstVifDevStatus->stDev2SensrPad.u32PlaneID = stMhalVifDevStatus[u32VifDevId].u32PlaneID;
    if (pstMainDevRes->bEnable)
    {
        pstVifDevStatus->bDevEn = TRUE;
    }
    else
    {
        for (u32VifSubDevId = 0; u32VifSubDevId < MI_VIF_MAX_DEV_NUM; u32VifSubDevId++)
        {
            pstSubDevRes = &_stModRes.stDevRes[u32VifSubDevId];
            if (stMhalVifDevStatus[u32VifDevId].eSNRPADId == stMhalVifDevStatus[u32VifSubDevId].eSNRPADId
                && pstSubDevRes->stDevAttr.eHDRType != E_MI_VIF_HDR_TYPE_OFF)
            {
                pstVifDevStatus->bDevEn = TRUE;
                break;
            }
        }
    }
    DBG_EXIT(3634, "Devid %d, sensorPadId %d, planeid %d\n", u32VifDevId, pstVifDevStatus->stDev2SensrPad.eSensorPadID,
             pstVifDevStatus->stDev2SensrPad.u32PlaneID);
    return MI_SUCCESS;
}

MI_S32 MI_VIF_IMPL_CallBackTask_Register(MI_VIF_CHN u32VifChn, MI_VIF_InternalCallBackParam_t *pCallBackParam)
{
    MI_VIF_InternalCallBackParam_t *pCallBackListNode = NULL;
    MI_VIF_DEV u32VifDev = MI_VIF_GET_DEV_ID(u32VifChn);
    MI_VIF_DevRes_t *pstDevRes = &_stModRes.stDevRes[u32VifDev];
    MI_S32 s32Ret = MI_SUCCESS;
    struct CamOsListHead_t *pstCBListHead = NULL;
    CamOsSpinlock_t *pstCBSpinLock = NULL;

    if (pCallBackParam == NULL)
    {
        DBG_ERR(3649, "CallBackParam %p  err \n", pCallBackParam);
        return MI_ERR_VIF_INVALID_NULL_PTR;
    }

    DBG_ENTER(3654, "CallbackMode %d, IsrType %d, CallbackFunc %p, Data %lld \n", pCallBackParam->stCallBackParam.eCallBackMode,
              pCallBackParam->stCallBackParam.eIrqType, pCallBackParam->stCallBackParam.pfnCallBackFunc,
              pCallBackParam->stCallBackParam.u64Data);

    pCallBackListNode = CamOsMemAlloc(sizeof(MI_VIF_InternalCallBackParam_t));
    memcpy(pCallBackListNode, pCallBackParam, sizeof(MI_VIF_InternalCallBackParam_t));

    if (pCallBackListNode->stCallBackParam.eCallBackMode == E_MI_VIF_CALLBACK_ISR)
    {
        if (pCallBackListNode->stCallBackParam.eIrqType == E_MI_VIF_IRQ_FRAMESTART)
        {
            pstCBListHead = &pstDevRes->stCallBackList[E_MI_VIF_IRQ_FRAMESTART].stCBListHead;
            pstCBSpinLock = &pstDevRes->stCallBackList[E_MI_VIF_IRQ_FRAMESTART].stCBSpinLock;
        }
        else if (pCallBackListNode->stCallBackParam.eIrqType == E_MI_VIF_IRQ_FRAMEEND)
        {
            pstCBListHead = &pstDevRes->stCallBackList[E_MI_VIF_IRQ_FRAMEEND].stCBListHead;
            pstCBSpinLock = &pstDevRes->stCallBackList[E_MI_VIF_IRQ_FRAMEEND].stCBSpinLock;
        }
        else if (pCallBackListNode->stCallBackParam.eIrqType == E_MI_VIF_IRQ_LINEHIT)
        {
            pstCBListHead = &pstDevRes->stCallBackList[E_MI_VIF_IRQ_LINEHIT].stCBListHead;
            pstCBSpinLock = &pstDevRes->stCallBackList[E_MI_VIF_IRQ_LINEHIT].stCBSpinLock;
        }
        else
        {
            DBG_ERR(3679, "isrtype %d no support \n", pCallBackListNode->stCallBackParam.eIrqType);
            CamOsMemRelease(pCallBackListNode);
            return MI_ERR_VIF_INVALID_PARA;
        }

        if (pstCBListHead->pNext == NULL || pstCBListHead->pPrev == NULL)
        {
            CAM_OS_INIT_LIST_HEAD(pstCBListHead);
        }

        CamOsSpinLock(pstCBSpinLock);
        CAM_OS_LIST_ADD_TAIL(&pCallBackListNode->stCallBackList, pstCBListHead);
        CamOsSpinUnlock(pstCBSpinLock);
    }
    else
    {
        DBG_ERR(3696, "CallBackmode %d no support \n", pCallBackListNode->stCallBackParam.eCallBackMode);
        CamOsMemRelease(pCallBackListNode);
        return MI_ERR_VIF_INVALID_PARA;
    }

    return s32Ret;
}

MI_S32 MI_VIF_IMPL_CallBackTask_UnRegister(MI_VIF_CHN u32VifChn, MI_VIF_InternalCallBackParam_t *pCallBackParam)
{
    MI_VIF_DEV u32VifDev = MI_VIF_GET_DEV_ID(u32VifChn);
    MI_VIF_DevRes_t *pstDevRes = &_stModRes.stDevRes[u32VifDev];
    MI_S32 s32Ret = MI_SUCCESS;
    struct CamOsListHead_t *pos = NULL;
    struct CamOsListHead_t *n = NULL;
    struct CamOsListHead_t *pListHead = NULL;
    CamOsSpinlock_t *pstCallBackSpinLock = NULL;

    if (pCallBackParam == NULL)
    {
        DBG_ERR(3718, "Callbackparam %p  err \n", pCallBackParam);
        return MI_ERR_VIF_INVALID_NULL_PTR;
    }

    DBG_ENTER(3723, "CallbackMode %d, IsrType %d, CallbackFunc %p, Data %lld \n", pCallBackParam->stCallBackParam.eCallBackMode,
              pCallBackParam->stCallBackParam.eIrqType, pCallBackParam->stCallBackParam.pfnCallBackFunc,
              pCallBackParam->stCallBackParam.u64Data);

    if (pCallBackParam->stCallBackParam.eCallBackMode == E_MI_VIF_CALLBACK_ISR)
    {
        if (pCallBackParam->stCallBackParam.eIrqType == E_MI_VIF_IRQ_FRAMESTART)
        {
            pListHead = &pstDevRes->stCallBackList[E_MI_VIF_IRQ_FRAMESTART].stCBListHead;
            pstCallBackSpinLock = &pstDevRes->stCallBackList[E_MI_VIF_IRQ_FRAMESTART].stCBSpinLock;
        }
        else if (pCallBackParam->stCallBackParam.eIrqType == E_MI_VIF_IRQ_FRAMEEND)
        {
            pListHead = &pstDevRes->stCallBackList[E_MI_VIF_IRQ_FRAMEEND].stCBListHead;
            pstCallBackSpinLock = &pstDevRes->stCallBackList[E_MI_VIF_IRQ_FRAMEEND].stCBSpinLock;
        }
        else if (pCallBackParam->stCallBackParam.eIrqType == E_MI_VIF_IRQ_LINEHIT)
        {
            pListHead = &pstDevRes->stCallBackList[E_MI_VIF_IRQ_LINEHIT].stCBListHead;
            pstCallBackSpinLock = &pstDevRes->stCallBackList[E_MI_VIF_IRQ_LINEHIT].stCBSpinLock;
        }
        else
        {
            DBG_ERR(3745, "isrtype %d no support \n", pCallBackParam->stCallBackParam.eIrqType);
            return MI_ERR_VIF_INVALID_PARA;
        }
    }
    else
    {
        DBG_ERR(3752, "CallBackmode %d no support \n", pCallBackParam->stCallBackParam.eCallBackMode);
        return MI_ERR_VIF_INVALID_PARA;
    }

    if (!CAM_OS_LIST_EMPTY(pListHead))
    {
        CAM_OS_LIST_FOR_EACH_SAFE(pos, n, pListHead)
        {
            MI_VIF_InternalCallBackParam_t *pstCallBackParam = NULL;

            pstCallBackParam = CAM_OS_LIST_ENTRY(pos, MI_VIF_InternalCallBackParam_t, stCallBackList);
            if (pstCallBackParam)
            {
                DBG_ENTER(3766, "List CallBack func %p, Set func %p \n", pstCallBackParam->stCallBackParam.pfnCallBackFunc,
                          pstCallBackParam->stCallBackParam.pfnCallBackFunc);
                if (pstCallBackParam->stCallBackParam.pfnCallBackFunc == pCallBackParam->stCallBackParam.pfnCallBackFunc)
                {
                    CamOsSpinLock(pstCallBackSpinLock);
                    CAM_OS_LIST_DEL(pos);
                    CamOsSpinUnlock(pstCallBackSpinLock);

                    CamOsMemRelease(pstCallBackParam);
                }
            }
        }
    }

    return s32Ret;
}

MI_S32 MI_VIF_IMPL_SetChnPortCustInfo(MI_VIF_CHN u32VifChn, MI_VIF_PORT u32ChnPort, MI_VIF_ChnCustInfo_t *pstCustInfo)
{
    MI_VIF_DEV u32VifDev = MI_VIF_GET_DEV_ID(u32VifChn);
    MI_VIF_CHN u32VifChnNumInDev = MI_VIF_GET_CHN_ID_PER_DEV(u32VifChn);
    MI_VIF_DevRes_t *pstDevRes = &_stModRes.stDevRes[u32VifDev];
    MI_VIF_ChnRes_t *pstChnRes = &pstDevRes->astChnRes[u32VifChnNumInDev];
    MI_VIF_PortRes_t *pstPortRes = &pstChnRes->stPortRes[u32ChnPort];
    MI_S32 s32Ret = MI_SUCCESS;

    MI_VIF_CHECK_CHNID(3792, u32VifChn);
    MI_VIF_CHECK_PORTID(3793, u32ChnPort);
    MI_VIF_CHECK_POINTER(3794, pstCustInfo);

    pstPortRes->u64FrameCount = MHal_Vif_GetSensorFrmCnt64(u32VifChn);
    pstPortRes->u32BrightnessLast = pstPortRes->u32BrightnessNew;
    pstPortRes->u32BrightnessNew = pstCustInfo->u32IrBrightness;
    DBG_ENTER(3802, "Chn:%d,Port:%d,BrightnessNew= %d,u64FrameCount=%d\n", u32VifChn, u32ChnPort, pstPortRes->u32BrightnessNew,
              pstPortRes->u64FrameCount);

    return s32Ret;
}
