#include "cam_os_wrapper.h"
#include "cam_os_util_list.h"
#include <linux/kernel.h>
#include <linux/module.h>
#include <linux/string.h>
#include <linux/slab.h>
#include <linux/fs.h>
#include <linux/io.h>
#include <linux/uaccess.h>
#include <linux/jiffies.h>
#include <linux/interrupt.h>
#include <linux/seq_file.h>
#include "mi_sys_internal.h"
#include "mi_common_datatype.h"
#include "mi_sys_datatype.h"
#include "mhal_common.h"
#include "mhal_cmdq.h"
#include "mi_vif_datatype.h"
#include "mhal_vif_datatype.h"
#include "mi_print.h"
#include "mhal_vif.h"
#include "mi_sys_debug.h"

struct MI_VIF_PortRes_s
{
    MI_BOOL bEnable;
    MI_VIF_ChnPortAttr_t stChnPortAttr;
    MI_SYS_ChnPort_t stSysPort;
    MI_U32 u32FrameCount;
    MI_U32 u32FrameCountJiffies;
    MI_U32 u32FrameRate;
    MI_U32 u32ProcessInCount;
    MI_U32 u32ProcessOutCount;
    MI_U32 u32HalBufferHold;
    MI_U32 u32GetFailCount;
    MI_U64 u64MetaInfo;
    MI_BOOL bDumpFrame;
    MI_S8 s8DumpPath[32];
    MI_BOOL bCheckTimeOut;
    MI_SYS_BufInfo_t *pstWorkingBufInfo;
    MI_SYS_BufInfo_t *pstDoneBufInfo;
    MI_U32 u32DebugStride;
};

typedef struct MI_VIF_PortRes_s MI_VIF_PortRes_t;

struct mi_vif_MutexInfo_s
{
    const MI_U8 *s8DownFunction;
    MI_U32 u32DownLine;
    MI_U64 u64DownTime;
    const MI_U8 *s8UpFunction;
    MI_U32 u32UpLine;
    MI_U64 u64UpTime;
};

typedef struct mi_vif_MutexInfo_s mi_vif_MutexInfo_t;

struct MI_VIF_ChnRes_s
{
    MI_BOOL bCreate;
    MI_U32 u32LastBufReqISRNum;
    MI_VIF_PortRes_t stPortRes[2];
    struct MI_VIF_DevRes_s *pstDevRes;
    CamOsRwsem_t stChnnMutex;
    CamOsAtomic_t stAtomTask;
    MI_U16 u16InitAtom;
    MI_BOOL bEnable;
    mi_vif_MutexInfo_t stChnMutexInfo[2];
};

typedef struct MI_VIF_ChnRes_s MI_VIF_ChnRes_t;

struct MI_VIF_DevRes_s
{
    MI_BOOL bInit;
    MI_U8 u8DevId;
    MI_SYS_DRV_HANDLE hMiDev;
    MI_U32 u32MaxChnNum;
    MI_VIF_ChnRes_t astChnRes[4];
    struct MI_VIF_ModRes_s *pstModRes;
    MI_BOOL bEnable;
    MI_VIF_DevAttr_t stDevAttr;
    MI_U32 u32ISRNum;
    MI_VIF_SNRPad_e eBindSnrPadId;
    MI_U32 u32PlaneId;
    MI_U32 u32AsyncOutPutTaskCnt;
    MI_U32 u32EnqueCnt;
    MI_U32 u32BarrierCnt;
    MI_U32 u32CheckCnt;
    MI_U32 u32DequeCnt;
    mi_sys_ChipIdx_e eCurrChipIdx;
    CamOsTimer_t vif_fake_isr;
};

typedef struct MI_VIF_DevRes_s MI_VIF_DevRes_t;

struct MI_VIF_ModRes_s
{
    MI_U8 u8InitCnt;
    MI_VIF_DevRes_t stDevRes[2];
    MI_BOOL bVifDumpDmaBank;
    MI_BOOL bVifDumpChnBank;
    MI_BOOL bVifDumpClockBank;
};

typedef struct MI_VIF_ModRes_s MI_VIF_ModRes_t;

#define MI_VIF_MAX_DEV_NUM 2
#define MI_VIF_MAX_CHN_NUM_PER_DEV 4
#define MI_VIF_MAX_CHN_NUM (MI_VIF_MAX_DEV_NUM * MI_VIF_MAX_CHN_NUM_PER_DEV)
#define MI_VIF_MAX_PORT_NUM 2

#define MI_VIF_GET_DEVID(u32VifChn) ((u32VifChn) / MI_VIF_MAX_CHN_NUM_PER_DEV)
#define MI_VIF_GET_CHNID_IN_DEV(u32VifChn) ((u32VifChn) % MI_VIF_MAX_CHN_NUM_PER_DEV)

#define VIF_DBG_LEVEL_BUFF 0x1

#define VIF_DEV_DBG(devid, mask, fmt, args...)                                                 \
    do                                                                                         \
    {                                                                                          \
        MI_U8 devLevel = dev_debug_level >> ((devid)*8);                                       \
        if (devLevel & (mask))                                                                 \
            CamOsPrintf(KERN_WARNING fmt, ##args);                                             \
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
        CamOsRwsemDownRead(&(pstChnRes)->stChnnMutex);                                         \
    } while (0)

#define MI_VIF_CHN_UP_READ(line, pstChnRes)                                                    \
    do                                                                                         \
    {                                                                                          \
        _VIF_CHN_MUTEX_RECORD(line, pstChnRes, s8UpFunction, u32UpLine, u64UpTime);            \
        CamOsRwsemUpRead(&(pstChnRes)->stChnnMutex);                                           \
    } while (0)

#define MI_VIF_CHN_DOWN_WRITE(line, pstChnRes)                                                 \
    do                                                                                         \
    {                                                                                          \
        _VIF_CHN_MUTEX_RECORD(line, pstChnRes, s8DownFunction, u32DownLine, u64DownTime);      \
        CamOsRwsemDownWrite(&(pstChnRes)->stChnnMutex);                                        \
    } while (0)

#define MI_VIF_CHN_UP_WRITE(line, pstChnRes)                                                   \
    do                                                                                         \
    {                                                                                          \
        _VIF_CHN_MUTEX_RECORD(line, pstChnRes, s8UpFunction, u32UpLine, u64UpTime);            \
        CamOsRwsemUpWrite(&(pstChnRes)->stChnnMutex);                                          \
    } while (0)

#define MI_VIF_CHECK_PARA_MAX(line, para, min, max, ret)                                       \
    do                                                                                         \
    {                                                                                          \
        if ((para) >= (max))                                                                   \
        {                                                                                      \
            DBG_ERR(line, "%d para too big! [%d %d]\n", para, min, max);                       \
            return ret;                                                                        \
        }                                                                                      \
    } while (0)

#define MI_VIF_CHECK_PARA(line, para, min, max, ret)                                           \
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

#define MI_VIF_CHECK_DEVID(line, dev)                                                          \
    MI_VIF_CHECK_PARA(line, dev, 0, MI_VIF_MAX_DEV_NUM, MI_ERR_VIF_INVALID_DEVID)
#define MI_VIF_CHECK_CHNID(line, chn)                                                          \
    MI_VIF_CHECK_PARA(line, chn, 0, MI_VIF_MAX_CHN_NUM, MI_ERR_VIF_INVALID_CHNID)
#define MI_VIF_CHECK_PORTID(line, port)                                                        \
    MI_VIF_CHECK_PARA(line, port, 0, MI_VIF_MAX_PORT_NUM, MI_ERR_VIF_INVALID_PORTID)

#define MI_VIF_CHECK_POINTER(line, p)                                                          \
    do                                                                                         \
    {                                                                                          \
        if (NULL == (p))                                                                       \
        {                                                                                      \
            DBG_ERR(line, "NULL pointer!!!\n");                                                \
            return MI_ERR_VIF_INVALID_NULL_PTR;                                                \
        }                                                                                      \
    } while (0)

extern unsigned int SSTAR_CONFIG_HZ;

struct proc_dir_entry *MI_DEVICE_GetSelfDir(void);
struct proc_dir_entry *MI_COMMON_RealGetSelfDir(struct proc_dir_entry *proc_dir_entry);
MI_S32 _mi_vif_CheckDevAttr(MI_VIF_DevAttr_t *pstDevAttr);
MI_S32 _mi_vif_CheckChnPortAttr(MI_VIF_CHN u32VifChn, MI_VIF_PORT u32ChnPort, MI_VIF_ChnPortAttr_t *pstAttr);
inline void _MI_ISR_FrameEndCallback(MHal_VIF_CHN u32VifChn, MHal_VIF_EventType_e eType, MHal_VIF_RingBufElm_t *pstFbInfo, void *pPrivateData);
inline void _MI_ISR_FrameStartCallback(MHal_VIF_CHN u32VifChn, MHal_VIF_EventType_e eType, MHal_VIF_RingBufElm_t *pstFbInfo, void *pPrivateData);
inline void _MI_ISR_FrameLineCountCallback(MHal_VIF_CHN u32VifChn, MHal_VIF_EventType_e eType, MHal_VIF_RingBufElm_t *pstFbInfo, void *pPrivateData);
static void mi_vif_timer_func(long unsigned int data);
static void _mi_vif_DebugWriteFile(MI_U8 *pu8Name, MI_U8 *pu8Buf, MI_U32 u32Len, MI_U32 u32Offset);
static void _mi_vif_DumpFrame(MI_VIF_DevRes_t *pDevCtx, MI_VIF_PortRes_t *pPortCtx, MI_SYS_BufInfo_t *pstBufInfo);
static inline MI_S32 _MI_VIF_TransPixelFormatToBayerId(MI_SYS_PixelFormat_e eSysPixelFormat, MI_SYS_BayerId_e *peBayerId, MI_SYS_DataPrecision_e *peBitMode);
static inline MI_S32 _MI_VIF_TransMIPixelFrmotToMhal(MI_SYS_BayerId_e eBayerId, MI_SYS_DataPrecision_e eBitMode, MHalPixelFormat_e *peMhalPixel, MHalDataPrecision_e *peMhalPre);
static MI_S32 _MI_VIF_TransPixelFormatToMhal(MI_SYS_PixelFormat_e eSysPixelFormat, MHalPixelFormat_e *peMhalPixel, MHalDataPrecision_e *peMhalPre);
static mi_sys_TaskStatus_e _MI_VIF_EnqueueOutputTaskDev(struct MHAL_CMDQ_CmdqInterface_s *pstMHALCMDQ, mi_sys_ChnOutputTaskInfo_t *pstOutputTask, void *pUsrData);
static MI_S32 _MI_VIF_BarrierOutputTaskDev(MHAL_CMDQ_CmdqInterface_t *pstMHALCMDQ, MI_U32 u32ChannelId, void *pUsrData);
static mi_sys_TaskStatus_e _MI_VIF_CheckOutputTaskStatusDev(MHAL_CMDQ_CmdqInterface_t *pstMHALCMDQ, mi_sys_ChnOutputTaskInfo_t *pstOutputTask, MI_U32 u32MillsecAfterTaskEnqueued, void *pUsrData);
static mi_sys_TaskStatus_e _MI_VIF_DequeueOutputTaskDev(MHAL_CMDQ_CmdqInterface_t *pstMHALCMDQ, mi_sys_ChnOutputTaskInfo_t *pstOutputTask, void *pUsrData);
static MI_S32 _MI_VIF_OnPollingAsyncOutputTaskConfigDev(MHAL_CMDQ_CmdqInterface_t *pstMHALCMDQ, mi_sys_ChnTaskOutBufConfig_t *pstOutBufConfig, MI_U32 u32TimeoutMs, void *pUsrData);
inline MI_S32 _MI_VIF_OnGetOutputPortBindCapability(MI_SYS_DRV_HANDLE hDrvHandle, mi_sys_BindChnPort_t *pstChnCurOutputPort, mi_sys_BindChnPort_t *pstChnPeerInputPort, mi_sys_PortBindCaps_t *pstPortBindCaps, void *pUsrData);
MI_S32 _MI_VIF_OnBindInputPort(MI_SYS_DRV_HANDLE hDrvHandle, mi_sys_BindChnPort_t *pstChnCurInputPort, mi_sys_BindChnPort_t *pstChnPeerOutputPort, mi_sys_BindSetting_t *pstBindSetting, void *pUsrData);
MI_S32 _MI_VIF_OnUnBindInputPort(MI_SYS_DRV_HANDLE hDrvHandle, mi_sys_BindChnPort_t *pstChnCurInputPort, mi_sys_BindChnPort_t *pstChnPeerOutputPort, void *pUsrData);
MI_S32 _MI_VIF_OnBindOutputPort(MI_SYS_DRV_HANDLE hDrvHandle, mi_sys_BindChnPort_t *pstChnCurOutputPort, mi_sys_BindChnPort_t *pstChnPeerInputPort, mi_sys_BindSetting_t *pstBindSetting, void *pUsrData);
MI_S32 _MI_VIF_OnUnBindOutputPort(MI_SYS_DRV_HANDLE hDrvHandle, mi_sys_BindChnPort_t *pstChnCurOutputPort, mi_sys_BindChnPort_t *pstChnPeerInputPort, void *pUsrData);
static MI_S32 _MI_VIF_OnDumpDevAttr(MI_SYS_DEBUG_HANDLE_t handle, MI_U32 u32DevId, void *pUsrData);
static void mi_sys_DumpRiuBank(MI_SYS_DEBUG_HANDLE_t handle, MI_U32 u32Bank);
static MI_S32 _MI_VIF_OnDumpChannelAttr(MI_SYS_DEBUG_HANDLE_t handle, MI_U32 u32DevId, void *pUsrData);
static MI_S32 _MI_VIF_OnDumpInputPortAttr(MI_SYS_DEBUG_HANDLE_t handle, MI_U32 u32DevId, void *pUsrData);
static MI_S32 _MI_VIF_OnDumpOutPortAttr(MI_SYS_DEBUG_HANDLE_t handle, MI_U32 u32DevId, void *pUsrData);
static MI_S32 _MI_VIF_OnHelp(MI_SYS_DEBUG_HANDLE_t handle, MI_U32 u32DevId, void *pUsrData);
static inline MI_S32 _MI_VIF_ProcDumpFrame(MI_SYS_DEBUG_HANDLE_t handle, MI_U32 u32DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData);
static inline MI_S32 _MI_VIF_SetDevInitAtom(MI_SYS_DEBUG_HANDLE_t handle, MI_U32 u32DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData);
static inline MS_S32 _MI_VIF_IMPL_MiSysAlloc(MS_U8 *pu8Name, MS_U32 u32Size, MS_PHYADDR *phyAddr);
static MS_S32 _MI_VIF_IMPL_MiSysFree(MS_PHYADDR phyAddr);
static inline MS_S32 _MI_VIF_IMPL_MiSysFlashCache(void *pVirtAddr, MS_U32 u32Size);
static void *_MI_VIF_IMPL_MiSysMap(MS_PHYADDR u64PhyAddr, MS_U32 u32Size, MS_BOOL bCache);
static inline void _MI_VIF_IMPL_MiSysUnMap(void *pVirtAddr);
static inline MI_S32 _MI_VIF_CalcStride(MHalDataPrecision_e eDataPre, MI_U16 u16Width, MI_U32 *pu32stride);
static MI_S32 _MI_VIF_CreateDevice(MI_U8 u8DevId);
MI_S32 MI_VIF_IMPL_Init(void);
static inline MI_S32 _MI_VIF_DestroyDevice(MI_U8 u8DevId);
MI_S32 MI_VIF_IMPL_DeInit(void);
MI_S32 MI_VIF_IMPL_SetDevAttr(MI_VIF_DEV u32VifDev, MI_VIF_DevAttr_t *pstDevAttr);
MI_S32 MI_VIF_IMPL_GetDevAttr(MI_VIF_DEV u32VifDev, MI_VIF_DevAttr_t *pstDevAttr);
MI_S32 MI_VIF_IMPL_EnableDev(MI_VIF_DEV u32VifDev);
MI_S32 MI_VIF_IMPL_DisableDev(MI_VIF_DEV u32VifDev);
MI_S32 MI_VIF_IMPL_SetChnPortAttr(MI_VIF_CHN u32VifChn, MI_VIF_PORT u32ChnPort, MI_VIF_ChnPortAttr_t *pstAttr);
MI_S32 MI_VIF_IMPL_GetChnPortAttr(MI_VIF_CHN u32VifChn, MI_VIF_PORT u32ChnPort, MI_VIF_ChnPortAttr_t *pstAttr);
MI_S32 MI_VIF_IMPL_EnableChnPort(MI_VIF_CHN u32VifChn, MI_VIF_PORT u32ChnPort);
MI_S32 MI_VIF_IMPL_DisableChnPort(MI_VIF_CHN u32VifChn, MI_VIF_PORT u32ChnPort);
MI_S32 MI_VIF_IMPL_Query(MI_VIF_CHN u32VifChn, MI_VIF_PORT u32ChnPort, MI_VIF_ChnPortStat_t *pstStat);
MI_S32 MI_VIF_IMPL_SetDev2SnrPadMux(MI_VIF_Dev2SnrPadMuxCfg_t *pstVifDevMap, MI_U8 u8Length);

static MI_VIF_ModRes_t _stModRes;

static MI_U32 thread_priority = 98;
module_param(thread_priority, int, 0644);
MODULE_PARM_DESC(thread_priority, "set vif work thread priority");

static bool vif_support_irq = false;
module_param(vif_support_irq, bool, 0644);
MODULE_PARM_DESC(vif_support_irq, "0 (vif support irq), 1 (vif not support irq)");

static bool bFBCMode = false;
module_param(bFBCMode, bool, 0644);
MODULE_PARM_DESC(bFBCMode, "0 (FBC OFF), 1 (FBC ON)");

static MI_U32 dev_debug_level = 0;
module_param(dev_debug_level, int, 0644);
MODULE_PARM_DESC(dev_debug_level, "set vif dev debug level");

MI_S32 _mi_vif_CheckDevAttr(MI_VIF_DevAttr_t *pstDevAttr)
{
    MI_VIF_CHECK_POINTER(319, pstDevAttr);
    MI_VIF_CHECK_PARA_MAX(320, pstDevAttr->eIntfMode, 0, E_MI_VIF_MODE_MAX, MI_ERR_VIF_INVALID_PARA);
    MI_VIF_CHECK_PARA_MAX(321, pstDevAttr->eWorkMode, 0, E_MI_VIF_WORK_MODE_MAX, MI_ERR_VIF_INVALID_PARA);
    MI_VIF_CHECK_PARA_MAX(322, pstDevAttr->eClkEdge, 0, E_MI_VIF_CLK_EDGE_MAX, MI_ERR_VIF_INVALID_PARA);

    if (pstDevAttr->eIntfMode == E_MI_VIF_MODE_DIGITAL_CAMERA)
        MI_VIF_CHECK_PARA_MAX(326, pstDevAttr->eDataSeq, 0, E_MI_VIF_INPUT_DATA_MAX, MI_ERR_VIF_INVALID_PARA);

    return MI_SUCCESS;
}

MI_S32 _mi_vif_CheckChnPortAttr(MI_VIF_CHN u32VifChn, MI_VIF_PORT u32ChnPort, MI_VIF_ChnPortAttr_t *pstAttr)
{
    MI_VIF_CHECK_PARA_MAX(334, pstAttr->eCapSel, 0, E_MI_SYS_FIELDTYPE_NUM, MI_ERR_VIF_INVALID_PARA);
    MI_VIF_CHECK_PARA_MAX(335, pstAttr->eScanMode, 0, E_MI_SYS_FRAME_SCAN_MODE_MAX, MI_ERR_VIF_INVALID_PARA);
    MI_VIF_CHECK_PARA_MAX(336, pstAttr->ePixFormat, 0, E_MI_SYS_PIXEL_FRAME_FORMAT_MAX, MI_ERR_VIF_INVALID_PARA);
    MI_VIF_CHECK_PARA_MAX(337, pstAttr->eFrameRate, 0, E_MI_VIF_FRAMERATE_MAX, MI_ERR_VIF_INVALID_PARA);

    if (pstAttr->stCapRect.u16Width < 32)
        return MI_ERR_VIF_INVALID_PARA;
    if (pstAttr->stCapRect.u16Height < 32)
        return MI_ERR_VIF_INVALID_PARA;

    if (u32ChnPort == 0)
    {
        if (pstAttr->stDestSize.u16Height != pstAttr->stCapRect.u16Height)
        {
            DBG_ERR(358, "Port 0 stCapRect.u32Height must equal stDestSize.u32Height!\n");
            return MI_ERR_VIF_INVALID_PARA;
        }
        if (pstAttr->stDestSize.u16Width != pstAttr->stCapRect.u16Width)
        {
            DBG_ERR(364, "Port 0 stCapRect.u32Width must equal stDestSize.u32Width!\n");
            return MI_ERR_VIF_INVALID_PARA;
        }
    }

    return MI_SUCCESS;
}

inline void _MI_ISR_FrameEndCallback(MHal_VIF_CHN u32VifChn, MHal_VIF_EventType_e eType,
                                     MHal_VIF_RingBufElm_t *pstFbInfo, void *pPrivateData)
{
    MI_VIF_DevRes_t *pstDevRes = (MI_VIF_DevRes_t *)pPrivateData;

    if (pstDevRes && pstDevRes->bInit)
    {
        pstDevRes->u32ISRNum++;
        DBG_KMSG(401, "isr num %d \n", pstDevRes->u32ISRNum);
        mi_sys_NotifyWakeupISREvent(pstDevRes->hMiDev, 0);
    }
}

inline void _MI_ISR_FrameStartCallback(MHal_VIF_CHN u32VifChn, MHal_VIF_EventType_e eType,
                                       MHal_VIF_RingBufElm_t *pstFbInfo, void *pPrivateData)
{
    MI_VIF_DevRes_t *pstDevRes = (MI_VIF_DevRes_t *)pPrivateData;

    if (eType != E_VIF_EVENT_FRAME_START)
    {
        DBG_ERR(413, "VIF callback type %d, not frame start(%d) err \n", eType, E_VIF_EVENT_FRAME_START);
    }
    if (pstDevRes && pstDevRes->bInit)
    {
        pstDevRes->u32ISRNum++;
        mi_sys_NotifyWakeupISREvent(pstDevRes->hMiDev, 0);
    }
}

inline void _MI_ISR_FrameLineCountCallback(MHal_VIF_CHN u32VifChn, MHal_VIF_EventType_e eType,
                                           MHal_VIF_RingBufElm_t *pstFbInfo, void *pPrivateData)
{
    MI_VIF_DevRes_t *pstDevRes = (MI_VIF_DevRes_t *)pPrivateData;

    if (pstDevRes && pstDevRes->bInit)
    {
        MI_U64 time = 0;

        VIF_GET_TIME_US(time);
        DBG_INFO(440, "callback ts %llu\n", time);
        pstDevRes->u32ISRNum++;
        DBG_KMSG(443, "isr num %d \n", pstDevRes->u32ISRNum);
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
        if (pstDevRes->u32ISRNum <= 3)
            CamOsTimerModify(&pstDevRes->vif_fake_isr, 10);
        else
            CamOsTimerDelete(&pstDevRes->vif_fake_isr);
    }
}

static void _mi_vif_DebugWriteFile(MI_U8 *pu8Name, MI_U8 *pu8Buf, MI_U32 u32Len, MI_U32 u32Offset)
{
    struct file *fp = NULL;
    mm_segment_t fs;

    fp = filp_open(pu8Name, O_RDWR | O_CREAT, 0777);
    if (IS_ERR(fp))
    {
        DBG_ERR(480, "Open %s Faild  PTR_ERR_fp=%ld\n", pu8Name, PTR_ERR(fp));
        return;
    }
    fs = get_fs();
    set_fs(KERNEL_DS);
    fp->f_op->llseek(fp, u32Offset, SEEK_SET);
    if (vfs_write(fp, pu8Buf, u32Len, &fp->f_pos) != u32Len)
        DBG_ERR(490, "fwrite %s failed\n", pu8Name);
    else
        DBG_WRN(494, "dump file(%s) v1 ok ..............[len:%d]\n", pu8Name, u32Len);
    set_fs(fs);
    filp_close(fp, NULL);
}

static void _mi_vif_DumpFrame(MI_VIF_DevRes_t *pDevCtx, MI_VIF_PortRes_t *pPortCtx, MI_SYS_BufInfo_t *pstBufInfo)
{
    MI_U8 aName[128];
    MI_U64 u64Time = 0;
    MI_U8 *pBuffer = NULL;

    if (pPortCtx->bDumpFrame)
    {
        pPortCtx->bDumpFrame = FALSE;
        VIF_GET_TIME_US(u64Time);
        if (pDevCtx->stDevAttr.eHDRType == E_MI_VIF_HDR_TYPE_OFF)
        {
            sprintf(aName, "%s/mi_vif_%dx%d_Pixel%d_%llu.raw", pPortCtx->s8DumpPath,
                    pstBufInfo->stFrameData.u32Stride[0], pstBufInfo->stFrameData.u16Height,
                    pstBufInfo->stFrameData.ePixelFormat, u64Time);
            pBuffer = mi_sys_Vmap(pstBufInfo->stFrameData.phyAddr[0], pstBufInfo->stFrameData.u32BufSize, FALSE);
            _mi_vif_DebugWriteFile(aName, pBuffer, pstBufInfo->stFrameData.u32BufSize, 0);
            mi_sys_UnVmap(pBuffer);
        }
        else
        {
            MI_U32 u32Stride = bFBCMode ? pstBufInfo->stFrameData.u32Stride[0] : pPortCtx->u32DebugStride;
            MI_U32 u32Size = u32Stride * pPortCtx->stChnPortAttr.stCapRect.u16Height;

            sprintf(aName, "%s/mi_vif_%dx%d_Pixel%d_Hdr1_%llu.raw", pPortCtx->s8DumpPath,
                    pstBufInfo->stFrameData.u32Stride[0], pstBufInfo->stFrameData.u16Height,
                    pstBufInfo->stFrameData.ePixelFormat, u64Time);
            pBuffer = mi_sys_Vmap(pstBufInfo->stFrameData.phyAddr[0], u32Size, FALSE);
            _mi_vif_DebugWriteFile(aName, pBuffer, u32Size, 0);
            mi_sys_UnVmap(pBuffer);

            sprintf(aName, "%s/mi_vif_%dx%d_Pixel%d_Hdr2_%llu.raw", pPortCtx->s8DumpPath,
                    pstBufInfo->stFrameData.u32Stride[0], pstBufInfo->stFrameData.u16Height,
                    pstBufInfo->stFrameData.ePixelFormat, u64Time);
            pBuffer = mi_sys_Vmap(pstBufInfo->stFrameData.phyAddr[0] + u32Size, u32Size, FALSE);
            _mi_vif_DebugWriteFile(aName, pBuffer, u32Size, 0);
            mi_sys_UnVmap(pBuffer);
        }
    }
}

static inline MI_S32 _MI_VIF_TransPixelFormatToBayerId(MI_SYS_PixelFormat_e eSysPixelFormat, MI_SYS_BayerId_e *peBayerId,
                                                       MI_SYS_DataPrecision_e *peBitMode)
{
    MI_S32 s32Ret = MI_SUCCESS;

    if (eSysPixelFormat < E_MI_SYS_PIXEL_FRAME_RGB_BAYER_BASE)
    {
        DBG_ERR(550, "sys Pixel %d err\n", eSysPixelFormat);
        s32Ret = MI_ERR_VIF_NOT_SUPPORT;
    }
    else
    {
        *peBayerId = (eSysPixelFormat - E_MI_SYS_PIXEL_FRAME_RGB_BAYER_BASE) % E_MI_SYS_PIXEL_BAYERID_MAX;
        *peBitMode = (eSysPixelFormat - E_MI_SYS_PIXEL_FRAME_RGB_BAYER_BASE) / E_MI_SYS_PIXEL_BAYERID_MAX;
    }
    return s32Ret;
}

static inline MI_S32 _MI_VIF_TransMIPixelFrmotToMhal(MI_SYS_BayerId_e eBayerId, MI_SYS_DataPrecision_e eBitMode,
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
            DBG_ERR(602, "sys pixel format %d err\n", eBayerId);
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
            DBG_ERR(625, "sys eBitMode %d err\n", eBitMode);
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

    if (eSysPixelFormat == E_MI_SYS_PIXEL_FRAME_YUV_SEMIPLANAR_420
        || eSysPixelFormat == E_MI_SYS_PIXEL_FRAME_YUV422_YUYV || eSysPixelFormat == E_MI_SYS_PIXEL_FRAME_YUV422_UYVY
        || eSysPixelFormat == E_MI_SYS_PIXEL_FRAME_YUV422_YVYU || eSysPixelFormat == E_MI_SYS_PIXEL_FRAME_YUV422_VYUY)
    {
        *peMhalPixel = (MHalPixelFormat_e)eSysPixelFormat;
        *peMhalPre = E_MHAL_DATA_PRECISION_16BPP;
    }
    else
    {
        s32Ret = _MI_VIF_TransPixelFormatToBayerId(eSysPixelFormat, &eBayerId, &eBitMode);
        if (s32Ret != MI_SUCCESS)
            DBG_ERR(652, "Trans pixelformat %d To BayerId Fail\n", eSysPixelFormat);

        s32Ret = _MI_VIF_TransMIPixelFrmotToMhal(eBayerId, eBitMode, peMhalPixel, peMhalPre);
        if (s32Ret != MI_SUCCESS)
            DBG_ERR(658, "Trans bayerid %d, bitmode %d To mhal Fail\n", eBayerId, eBitMode);
    }
    return s32Ret;
}

static mi_sys_TaskStatus_e _MI_VIF_EnqueueOutputTaskDev(struct MHAL_CMDQ_CmdqInterface_s *pstMHALCMDQ,
                                                        mi_sys_ChnOutputTaskInfo_t *pstOutputTask, void *pUsrData)
{
    MI_VIF_DevRes_t *pstDevRes = (MI_VIF_DevRes_t *)pUsrData;
    MI_U32 u32PortIndex = 0;
    MHal_VIF_RingBufElm_t stFbInfo;
    MS_S32 s32MhalRet = 0;
    MI_VIF_CHN u32VifChnNumInDev = pstOutputTask->u32ChnId % MI_VIF_MAX_CHN_NUM_PER_DEV;
    MI_VIF_CHN u32VifChnNumInModule = pstOutputTask->u32ChnId;
    MI_VIF_ChnRes_t *pstChnRes = &pstDevRes->astChnRes[u32VifChnNumInDev];
    MI_VIF_PortRes_t *pstPortRes = NULL;
    MI_BOOL bHasBuf = FALSE;
    mi_sys_TaskStatus_e eTaskStatus = E_MI_SYS_TASK_RUNING;

    memset(&stFbInfo, 0, sizeof(stFbInfo));
    pstOutputTask->pOutputTaskDrvPrivData = (void *)pstDevRes->u32ISRNum;
    pstDevRes->u32EnqueCnt++;
    if (pstOutputTask->u32MaxValidOutputPortNum != 1)
        DBG_WRN(685, "Invalid output buffer config!!!\n");

    MI_VIF_CHN_DOWN_READ(688, pstChnRes);
    if (!pstChnRes->bEnable)
    {
        eTaskStatus = E_MI_SYS_TASK_DROP;
        goto EXIT;
    }

    for (u32PortIndex = 0; u32PortIndex < MI_VIF_MAX_PORT_NUM; u32PortIndex++)
    {
        pstPortRes = &pstChnRes->stPortRes[u32PortIndex];
        if (pstOutputTask->pastOutputPortBufInfo[u32PortIndex]
            && !pstOutputTask->bOutputPortMaskedByFrmrateCtrl[u32PortIndex])
        {
            MI_SYS_FrameData_t *pstFrameData = &pstOutputTask->pastOutputPortBufInfo[u32PortIndex]->stFrameData;

            if (pstDevRes->stDevAttr.eWorkMode == E_MI_VIF_WORK_MODE_RGB_REALTIME
                && pstFrameData->ePhylayoutType != REALTIME_FRAME_DATA)
            {
                DBG_WRN(706, "E_MI_VIF_WORK_MODE_RGB_REALTIME could only support RGB Realtime Frametype output buf!!!\n");
                eTaskStatus = E_MI_SYS_TASK_DROP;
                goto EXIT;
            }
            if (pstDevRes->stDevAttr.eWorkMode == E_MI_VIF_WORK_MODE_RGB_FRAMEMODE
                && pstDevRes->stDevAttr.eHDRType != E_MI_VIF_HDR_TYPE_OFF)
            {
                if (pstPortRes->stChnPortAttr.stDestSize.u16Height != pstFrameData->u16Height / 2)
                {
                    DBG_WRN(716, "HDR FRAME mode Invalid output buffer height config %d, buff %d !!!\n",
                            pstDevRes->astChnRes[u32VifChnNumInDev].stPortRes[u32PortIndex].stChnPortAttr.stDestSize.u16Height,
                            pstOutputTask->pastOutputPortBufInfo[0]->stFrameData.u16Height);
                    eTaskStatus = E_MI_SYS_TASK_DROP;
                    goto EXIT;
                }
            }
            else if (pstPortRes->stChnPortAttr.stDestSize.u16Height != pstFrameData->u16Height)
            {
                DBG_WRN(723, "Invalid output buffer height config %d, buff %d !!!\n",
                        pstDevRes->astChnRes[u32VifChnNumInDev].stPortRes[u32PortIndex].stChnPortAttr.stDestSize.u16Height,
                        pstFrameData->u16Height);
                eTaskStatus = E_MI_SYS_TASK_DROP;
                goto EXIT;
            }
            if (pstPortRes->stChnPortAttr.stDestSize.u16Width != pstFrameData->u16Width
                || pstPortRes->stChnPortAttr.ePixFormat != pstFrameData->ePixelFormat)
            {
                DBG_WRN(731, "Invalid output buffer width/height for VIF output buf!!!\n");
                eTaskStatus = E_MI_SYS_TASK_DROP;
                goto EXIT;
            }

            if (pstDevRes->stDevAttr.eWorkMode == E_MI_VIF_WORK_MODE_RGB_FRAMEMODE
                && pstFrameData->ePhylayoutType == NORMAL_FRAME_DATA)
            {
                MHalPixelFormat_e eMhalPixFormat;
                MHalDataPrecision_e eMhalDataPrec;

                _MI_VIF_TransPixelFormatToMhal(pstPortRes->stChnPortAttr.ePixFormat, &eMhalPixFormat, &eMhalDataPrec);
                stFbInfo.u64PhyAddr[0] = pstFrameData->phyAddr[0];
                stFbInfo.u64PhyAddr[1] = pstFrameData->phyAddr[1];
                if (bFBCMode)
                {
                    stFbInfo.u32Stride[0] = pstFrameData->u32Stride[0];
                    stFbInfo.u32Stride[1] = pstFrameData->u32Stride[1];
                }
                else
                {
                    stFbInfo.u32Stride[0] = pstPortRes->u32DebugStride;
                    stFbInfo.u32Stride[1] = pstPortRes->u32DebugStride;
                }
                stFbInfo.nCropX = pstPortRes->stChnPortAttr.stCapRect.u16X;
                stFbInfo.nCropY = pstPortRes->stChnPortAttr.stCapRect.u16Y;
                stFbInfo.nCropW = pstPortRes->stChnPortAttr.stCapRect.u16Width;
                stFbInfo.nCropH = pstPortRes->stChnPortAttr.stCapRect.u16Height;
                stFbInfo.nStatus = E_VIF_BUF_INVALID;
                stFbInfo.nMiPriv = (unsigned int)pstOutputTask->pastOutputPortBufInfo[u32PortIndex];
                stFbInfo.ePixelFormat = eMhalPixFormat;
                stFbInfo.eDataPrec = eMhalDataPrec;
                VIF_DEV_DBG(pstDevRes->u8DevId, VIF_DBG_LEVEL_BUFF,
                            "MHal_VIF_QueueFrameBuffer:DevID %d,chn%d, port%d, crop(%d,%d,%d,%d),status %d, eFieldType %d, ePixelFormat %d, eDataPrec %d\n",
                            pstDevRes->u8DevId, u32VifChnNumInModule, u32PortIndex, stFbInfo.nCropX, stFbInfo.nCropY,
                            stFbInfo.nCropW, stFbInfo.nCropH, stFbInfo.nStatus, stFbInfo.eFieldType,
                            stFbInfo.ePixelFormat, stFbInfo.eDataPrec);
                s32MhalRet = MHal_VIF_QueueFrameBuffer(u32VifChnNumInModule, u32PortIndex, &stFbInfo);
                if (s32MhalRet != 0)
                {
                    DBG_WRN(772, KERN_DEBUG "MHal_VIF_QueueFrameBuffer s32MhalRet %d, port %u\n", s32MhalRet,
                            u32PortIndex);
                    eTaskStatus = E_MI_SYS_TASK_DROP;
                    goto EXIT;
                }
                pstPortRes->u32HalBufferHold++;
            }
            bHasBuf = TRUE;
        }
        else
        {
            pstPortRes->u32GetFailCount++;
        }
    }

    if (bHasBuf)
        eTaskStatus = E_MI_SYS_TASK_RUNING;
    else
        eTaskStatus = E_MI_SYS_TASK_DROP;

EXIT:
    MI_VIF_CHN_UP_READ(799, pstChnRes);
    return eTaskStatus;
}

static MI_S32 _MI_VIF_BarrierOutputTaskDev(MHAL_CMDQ_CmdqInterface_t *pstMHALCMDQ, MI_U32 u32ChannelId, void *pUsrData)
{
    MI_VIF_DevRes_t *pstDevRes = (MI_VIF_DevRes_t *)pUsrData;
    MI_VIF_ChnRes_t *pstChnRes = NULL;
    MI_VIF_CHN u32VifChnNumInDev = u32ChannelId % MI_VIF_MAX_CHN_NUM_PER_DEV;
    MI_S32 s32Ret = MI_SUCCESS;

    pstDevRes->u32BarrierCnt++;
    pstChnRes = &pstDevRes->astChnRes[u32VifChnNumInDev];
    MI_VIF_CHN_DOWN_READ(815, pstChnRes);
    if (pstChnRes->bEnable)
        CamOsAtomicIncReturn(&pstChnRes->stAtomTask);
    else
        s32Ret = MI_ERR_VIF_NOT_SUPPORT;
    MI_VIF_CHN_UP_READ(823, pstChnRes);

    return s32Ret;
}

static mi_sys_TaskStatus_e _MI_VIF_CheckOutputTaskStatusDev(MHAL_CMDQ_CmdqInterface_t *pstMHALCMDQ,
                                                            mi_sys_ChnOutputTaskInfo_t *pstOutputTask,
                                                            MI_U32 u32MillsecAfterTaskEnqueued, void *pUsrData)
{
    MI_VIF_DevRes_t *pstDevRes = (MI_VIF_DevRes_t *)pUsrData;
    MI_U32 u32BufferNum = 0, u32PortIndex = 0;
    MS_S32 s32MhalRet = 0;
    MHal_VIF_RingBufElm_t stFbInfo;
    MI_VIF_ChnRes_t *pstChnRes = NULL;
    MI_VIF_PortRes_t *pstPortRes = NULL;
    MI_VIF_CHN u32VifChnNumInDev = pstOutputTask->u32ChnId % MI_VIF_MAX_CHN_NUM_PER_DEV;
    MI_VIF_CHN u32VifChnNumInModule = pstOutputTask->u32ChnId;
    mi_sys_TaskStatus_e eStatus = E_MI_SYS_TASK_DONE;

    memset(&stFbInfo, 0, sizeof(stFbInfo));
    pstDevRes->u32CheckCnt++;
    pstChnRes = &pstDevRes->astChnRes[u32VifChnNumInDev];
    MI_VIF_CHN_DOWN_READ(845, pstChnRes);

    if (pstDevRes->stDevAttr.eWorkMode == E_MI_VIF_WORK_MODE_RGB_REALTIME && pstOutputTask->pastOutputPortBufInfo[0]
        && pstOutputTask->pastOutputPortBufInfo[0]->stFrameData.ePhylayoutType == REALTIME_FRAME_DATA)
    {
        if (pstOutputTask->pOutputTaskDrvPrivData == (void *)pstDevRes->u32ISRNum)
        {
            DBG_KMSG(851, "privdata %d,  isr num %d, atom %d\n", (MI_U32)pstOutputTask->pOutputTaskDrvPrivData,
                     pstDevRes->u32ISRNum, CamOsAtomicRead(&pstChnRes->stAtomTask));
            eStatus = E_MI_SYS_TASK_RUNING;
        }
        goto EXIT;
    }

    for (u32PortIndex = 0; u32PortIndex < MI_VIF_MAX_PORT_NUM; u32PortIndex++)
    {
        pstPortRes = &pstChnRes->stPortRes[u32PortIndex];
        if (pstOutputTask->pastOutputPortBufInfo[u32PortIndex]
            && pstOutputTask->pastOutputPortBufInfo[0]->stFrameData.ePhylayoutType == NORMAL_FRAME_DATA)
        {
            if (pstChnRes->bEnable == TRUE)
            {
                VIF_DEV_DBG(pstDevRes->u8DevId, VIF_DBG_LEVEL_BUFF,
                            "MHal_VIF_QueryFrames DevId%d, chn%d, port%d, buffer num %d \n", pstDevRes->u8DevId,
                            u32VifChnNumInModule, u32PortIndex, u32BufferNum);
                s32MhalRet = MHal_VIF_QueryFrames(u32VifChnNumInModule, u32PortIndex, &u32BufferNum);
                if (s32MhalRet != 0 || u32BufferNum == 0)
                {
                    eStatus = E_MI_SYS_TASK_RUNING;
                    goto EXIT;
                }
            }
            s32MhalRet = MHal_VIF_DequeueFrameBuffer(u32VifChnNumInModule, u32PortIndex, &stFbInfo);
            VIF_DEV_DBG(pstDevRes->u8DevId, VIF_DBG_LEVEL_BUFF,
                        "MHal_VIF_DequeueFrameBuffer:DevID %d,chn%d, port%d, metainfo %llx, pts %llu, fieldtype %d\n",
                        pstDevRes->u8DevId, u32VifChnNumInModule, u32PortIndex, stFbInfo.u64MetaInfo, stFbInfo.nPTS,
                        stFbInfo.eFieldType);
            if (s32MhalRet != 0)
            {
                DBG_WRN(883, "MHal_VIF_DequeueFrameBuffer port:%u,  Dequeue failed\n", u32PortIndex);
                eStatus = E_MI_SYS_TASK_RUNING;
                goto EXIT;
            }
            pstPortRes->u32HalBufferHold--;
            pstPortRes->u64MetaInfo = stFbInfo.u64MetaInfo;
            if ((MI_U32)pstOutputTask->pastOutputPortBufInfo[u32PortIndex] != stFbInfo.nMiPriv)
                DBG_ERR(893, "dev:%u chn:%u buffer not mach  (mi:%u, mhal:%u)\n", pstDevRes->u8DevId,
                        pstOutputTask->u32ChnId, (MI_U32)pstOutputTask->pastOutputPortBufInfo[u32PortIndex],
                        stFbInfo.nMiPriv);
            pstOutputTask->pastOutputPortBufInfo[u32PortIndex]->u64Pts = stFbInfo.nPTS;
            pstOutputTask->pastOutputPortBufInfo[u32PortIndex]->stFrameData.eFieldType = (MI_SYS_FieldType_e)stFbInfo.eFieldType;
            pstOutputTask->pastOutputPortBufInfo[u32PortIndex]->u64SidebandMsg = stFbInfo.u64MetaInfo;
            pstOutputTask->pastOutputPortBufInfo[u32PortIndex]->u64SidebandMsg |= 0x1000000000000000ULL;
            if (!pstChnRes->bEnable)
            {
                eStatus = E_MI_SYS_TASK_DROP;
                goto EXIT;
            }
        }
    }

EXIT:
    MI_VIF_CHN_UP_READ(913, pstChnRes);
    return eStatus;
}

static mi_sys_TaskStatus_e _MI_VIF_DequeueOutputTaskDev(MHAL_CMDQ_CmdqInterface_t *pstMHALCMDQ,
                                                        mi_sys_ChnOutputTaskInfo_t *pstOutputTask, void *pUsrData)
{
    MI_VIF_DevRes_t *pstDevRes = (MI_VIF_DevRes_t *)pUsrData;
    MI_VIF_ChnRes_t *pstChnRes = NULL;
    MI_U32 u32PortIndex = 0;
    MI_VIF_PortRes_t *pPortCtx = NULL;
    MI_VIF_CHN u32VifChnNumInDev = pstOutputTask->u32ChnId % MI_VIF_MAX_CHN_NUM_PER_DEV;
    mi_sys_TaskStatus_e eDequeueOutputTaskStatus = E_MI_SYS_TASK_DONE;

    pstDevRes->u32DequeCnt++;
    pstChnRes = &pstDevRes->astChnRes[u32VifChnNumInDev];
    MI_VIF_CHN_DOWN_READ(931, pstChnRes);
    if (CamOsAtomicRead(&pstChnRes->stAtomTask) <= 0)
    {
        DBG_WRN(935, "%s drop task\n", __func__);
        eDequeueOutputTaskStatus = E_MI_SYS_TASK_DROP;
    }
    else
    {
        CamOsAtomicDecReturn(&pstChnRes->stAtomTask);
        pPortCtx = &pstChnRes->stPortRes[u32PortIndex];
        if (jiffies - pPortCtx->u32FrameCountJiffies > SSTAR_CONFIG_HZ)
        {
            pPortCtx->u32FrameCountJiffies = jiffies;
            pPortCtx->u32FrameRate = pPortCtx->u32FrameCount;
            pPortCtx->u32FrameCount = 0;
        }
        pPortCtx->u32FrameCount++;
        pPortCtx->u32ProcessOutCount++;
        if (pPortCtx->u32ProcessOutCount == 1)
            mi_sys_RecodeTimeStamp(952, "VIF_FirstFrameDone");
        _mi_vif_DumpFrame(pstDevRes, pPortCtx, pstOutputTask->pastOutputPortBufInfo[u32PortIndex]);
    }
    MI_VIF_CHN_UP_READ(959, pstChnRes);

    return eDequeueOutputTaskStatus;
}

static MI_S32 _MI_VIF_OnPollingAsyncOutputTaskConfigDev(MHAL_CMDQ_CmdqInterface_t *pstMHALCMDQ,
                                                        mi_sys_ChnTaskOutBufConfig_t *pstOutBufConfig,
                                                        MI_U32 u32TimeoutMs, void *pUsrData)
{
    MI_U32 u32ChnID = 0, u32PortId = 0;
    MI_BOOL bNeedAllocBuf = FALSE;
    MI_VIF_DevRes_t *pstDevRes = (MI_VIF_DevRes_t *)pUsrData;
    MI_VIF_ChnRes_t *pstChnRes = NULL;
    MI_VIF_PortRes_t *pstPortRes = NULL;
    MI_S32 ePollingAsyncOutputTaskkStatus = E_MI_ERR_CHN_NO_CONTENT;
    MI_VIF_CHN u32VifChnNumInDev = pstOutBufConfig->u32ChnId % MI_VIF_MAX_CHN_NUM_PER_DEV;
    MI_VIF_ChnRes_t *pstMainChnRes = NULL;

    pstDevRes->u32AsyncOutPutTaskCnt++;
    if (!pstDevRes->bInit || !pstDevRes->bEnable)
        return E_MI_ERR_CHN_NO_CONTENT;

    pstMainChnRes = &pstDevRes->astChnRes[u32VifChnNumInDev];
    MI_VIF_CHN_DOWN_READ(981, pstMainChnRes);
    for (u32ChnID = 0; u32ChnID < MI_VIF_MAX_CHN_NUM_PER_DEV; u32ChnID++)
    {
        pstChnRes = &pstDevRes->astChnRes[u32ChnID];
        if ((pstDevRes->stDevAttr.eWorkMode == E_MI_VIF_WORK_MODE_1MULTIPLEX
             || pstDevRes->stDevAttr.eWorkMode == E_MI_VIF_WORK_MODE_RGB_FRAMEMODE)
            && CamOsAtomicRead(&pstChnRes->stAtomTask) > pstChnRes->u16InitAtom)
            continue;

        if (pstChnRes->u32LastBufReqISRNum < pstDevRes->u32ISRNum
            || pstDevRes->stDevAttr.eWorkMode != E_MI_VIF_WORK_MODE_RGB_REALTIME)
        {
            pstChnRes->u32LastBufReqISRNum++;
            for (u32PortId = 0; u32PortId < MI_VIF_MAX_PORT_NUM; u32PortId++)
            {
                pstPortRes = &pstChnRes->stPortRes[u32PortId];
                if (pstPortRes->bEnable)
                {
                    if (u32PortId != 0)
                    {
                        DBG_WRN(1006, "Current version doesn't support VIF sub port output!!!\n");
                        continue;
                    }
                    bNeedAllocBuf = TRUE;
                    pstOutBufConfig->u32ChnId = u32ChnID + pstDevRes->u8DevId * MI_VIF_MAX_CHN_NUM_PER_DEV;
                    pstOutBufConfig->bNeedAllocOutputBuf[u32PortId] = TRUE;
                    pstOutBufConfig->astOutputPortPerfBufConfig[u32PortId].eBufType = E_MI_SYS_BUFDATA_FRAME;
                    pstOutBufConfig->astOutputPortPerfBufConfig[u32PortId].u32Flags = 0;
                    pstOutBufConfig->astOutputPortPerfBufConfig[u32PortId].stFrameCfg.eFormat = pstPortRes->stChnPortAttr.ePixFormat;
                    pstOutBufConfig->astOutputPortPerfBufConfig[u32PortId].stFrameCfg.eFrameScanMode = E_MI_SYS_FRAME_SCAN_MODE_PROGRESSIVE;
                    pstOutBufConfig->astOutputPortPerfBufConfig[u32PortId].stFrameCfg.u16Width = pstPortRes->stChnPortAttr.stDestSize.u16Width;
                    if (pstDevRes->stDevAttr.eHDRType != E_MI_VIF_HDR_TYPE_OFF
                        && pstDevRes->stDevAttr.eWorkMode == E_MI_VIF_WORK_MODE_RGB_FRAMEMODE)
                        pstOutBufConfig->astOutputPortPerfBufConfig[u32PortId].stFrameCfg.u16Height = pstPortRes->stChnPortAttr.stDestSize.u16Height * 2;
                    else
                        pstOutBufConfig->astOutputPortPerfBufConfig[u32PortId].stFrameCfg.u16Height = pstPortRes->stChnPortAttr.stDestSize.u16Height;
                }
            }
        }
    }
    if (bNeedAllocBuf == TRUE)
        ePollingAsyncOutputTaskkStatus = MI_SUCCESS;
    MI_VIF_CHN_UP_READ(1036, pstMainChnRes);

    return ePollingAsyncOutputTaskkStatus;
}

inline MI_S32 _MI_VIF_OnGetOutputPortBindCapability(MI_SYS_DRV_HANDLE hDrvHandle,
                                                    mi_sys_BindChnPort_t *pstChnCurOutputPort,
                                                    mi_sys_BindChnPort_t *pstChnPeerInputPort,
                                                    mi_sys_PortBindCaps_t *pstPortBindCaps, void *pUsrData)
{
    MI_SYS_BUG_ON(1044, pstPortBindCaps == NULL);
    pstPortBindCaps->u32ExtSupportedBindMode = E_MI_SYS_BIND_TYPE_FRAME_BASE;
    if (pstChnPeerInputPort->eModId == E_MI_MODULE_ID_VPE)
        pstPortBindCaps->u32ExtSupportedBindMode = E_MI_SYS_BIND_TYPE_REALTIME | E_MI_SYS_BIND_TYPE_FRAME_BASE;

    return MI_SUCCESS;
}

MI_S32 _MI_VIF_OnBindInputPort(MI_SYS_DRV_HANDLE hDrvHandle, mi_sys_BindChnPort_t *pstChnCurInputPort,
                               mi_sys_BindChnPort_t *pstChnPeerOutputPort, mi_sys_BindSetting_t *pstBindSetting,
                               void *pUsrData)
{
    return MI_SUCCESS;
}

MI_S32 _MI_VIF_OnUnBindInputPort(MI_SYS_DRV_HANDLE hDrvHandle, mi_sys_BindChnPort_t *pstChnCurInputPort,
                                 mi_sys_BindChnPort_t *pstChnPeerOutputPort, void *pUsrData)
{
    return MI_SUCCESS;
}

MI_S32 _MI_VIF_OnBindOutputPort(MI_SYS_DRV_HANDLE hDrvHandle, mi_sys_BindChnPort_t *pstChnCurOutputPort,
                                mi_sys_BindChnPort_t *pstChnPeerInputPort, mi_sys_BindSetting_t *pstBindSetting,
                                void *pUsrData)
{
    return MI_SUCCESS;
}

MI_S32 _MI_VIF_OnUnBindOutputPort(MI_SYS_DRV_HANDLE hDrvHandle, mi_sys_BindChnPort_t *pstChnCurOutputPort,
                                  mi_sys_BindChnPort_t *pstChnPeerInputPort, void *pUsrData)
{
    return MI_SUCCESS;
}

static MI_S32 _MI_VIF_OnDumpDevAttr(MI_SYS_DEBUG_HANDLE_t handle, MI_U32 u32DevId, void *pUsrData)
{
    MI_U32 u32VifDevIdx = 0;
    MI_VIF_DevAttr_t *pstDevAttr = NULL;

    MI_SYS_BUG_ON(1081, handle.OnPrintOut == NULL);
    handle.OnPrintOut(handle, "----------------------------------dump Dev Attr--------------------------------------------------\n");
    handle.OnPrintOut(handle, "dev intf work clk hdr isrcnt asynccnt enqcnt barcnt checkcnt dequcnt\n");
    for (u32VifDevIdx = 0; u32VifDevIdx < MI_VIF_MAX_DEV_NUM; u32VifDevIdx++)
    {
        pstDevAttr = &_stModRes.stDevRes[u32VifDevIdx].stDevAttr;
        if (_stModRes.stDevRes[u32VifDevIdx].bEnable)
        {
            handle.OnPrintOut(handle, "%3d %4d %4d %3d %3d %6d %8d %6d %6d %8d %7d\n", u32VifDevIdx,
                              pstDevAttr->eIntfMode, pstDevAttr->eWorkMode, pstDevAttr->eClkEdge, pstDevAttr->eHDRType,
                              _stModRes.stDevRes[u32VifDevIdx].u32ISRNum,
                              _stModRes.stDevRes[u32VifDevIdx].u32AsyncOutPutTaskCnt,
                              _stModRes.stDevRes[u32VifDevIdx].u32EnqueCnt,
                              _stModRes.stDevRes[u32VifDevIdx].u32BarrierCnt,
                              _stModRes.stDevRes[u32VifDevIdx].u32CheckCnt,
                              _stModRes.stDevRes[u32VifDevIdx].u32DequeCnt);
            if (pstDevAttr->eIntfMode == E_MI_VIF_MODE_DIGITAL_CAMERA)
                handle.OnPrintOut(handle, "eDataSeq:%d\n", pstDevAttr->eDataSeq);
        }
    }

    return MI_SUCCESS;
}

static void mi_sys_DumpRiuBank(MI_SYS_DEBUG_HANDLE_t handle, MI_U32 u32Bank)
{
    static MI_U32 u32RegBase = 0;
    MI_U32 *pu32BankVir = NULL;
    MI_U32 i = 0;
    MI_U32 idx = 0;

    if (!u32RegBase)
        u32RegBase = (MI_U32)ioremap(0x1F000000, 0x400000);
    pu32BankVir = (MI_U32 *)(u32RegBase + u32Bank * 0x200);

    handle.OnPrintOut(handle, "BANK = 0x%4X\n", u32Bank);
    for (i = 0; i < 16; i++)
    {
        idx = i * 8;
        handle.OnPrintOut(handle, "%02x: ", idx);
        handle.OnPrintOut(handle, "0x%04X ", pu32BankVir[idx]);
        handle.OnPrintOut(handle, "0x%04X ", pu32BankVir[idx + 1]);
        handle.OnPrintOut(handle, "0x%04X ", pu32BankVir[idx + 2]);
        handle.OnPrintOut(handle, "0x%04X ", pu32BankVir[idx + 3]);
        handle.OnPrintOut(handle, "0x%04X ", pu32BankVir[idx + 4]);
        handle.OnPrintOut(handle, "0x%04X ", pu32BankVir[idx + 5]);
        handle.OnPrintOut(handle, "0x%04X ", pu32BankVir[idx + 6]);
        handle.OnPrintOut(handle, "0x%04X ", pu32BankVir[idx + 7]);
        handle.OnPrintOut(handle, "\n");
    }
}

static MI_S32 _MI_VIF_OnDumpChannelAttr(MI_SYS_DEBUG_HANDLE_t handle, MI_U32 u32DevId, void *pUsrData)
{
    MI_U32 mi_vif_chn_bank[] = {0x1502, 0x1503, 0x1504, 0x1505, 0x1506, 0x1507, 0x1705, 0x1706};
    MI_U32 mi_vif_clock_bank[] = {0x100a, 0x100b, 0x1033, 0x1432};
    MI_U32 mi_vif_dma_bank[] = {0x1420, 0x1421, 0x1422, 0x1423, 0x1424, 0x1425, 0x1426, 0x1427, 0x1428, 0x1429, 0x142a, 0x142b, 0x142c, 0x142d, 0x142e, 0x142f, 0x1509, 0x1514, 0x1516, 0x1517, 0x153b};
    MI_U32 u32VifBankIdx = 0;

    MI_SYS_BUG_ON(1174, handle.OnPrintOut == NULL);
    if (_stModRes.bVifDumpChnBank)
    {
        handle.OnPrintOut(handle, "---------------------VIF CHN BANK----------------------------------\n");
        for (u32VifBankIdx = 0; u32VifBankIdx < sizeof(mi_vif_chn_bank) / sizeof(MI_U32); u32VifBankIdx++)
            mi_sys_DumpRiuBank(handle, mi_vif_chn_bank[u32VifBankIdx]);
    }
    if (_stModRes.bVifDumpDmaBank)
    {
        handle.OnPrintOut(handle, "---------------------VIF DMA BANK----------------------------------\n");
        for (u32VifBankIdx = 0; u32VifBankIdx < sizeof(mi_vif_dma_bank) / sizeof(MI_U32); u32VifBankIdx++)
            mi_sys_DumpRiuBank(handle, mi_vif_dma_bank[u32VifBankIdx]);
    }
    if (_stModRes.bVifDumpClockBank)
    {
        handle.OnPrintOut(handle, "---------------------VIF CLOCK BANK--------------------------------\n");
        for (u32VifBankIdx = 0; u32VifBankIdx < sizeof(mi_vif_clock_bank) / sizeof(MI_U32); u32VifBankIdx++)
            mi_sys_DumpRiuBank(handle, mi_vif_clock_bank[u32VifBankIdx]);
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

    MI_SYS_BUG_ON(1223, handle.OnPrintOut == NULL);
    handle.OnPrintOut(handle, "-------------------------------------dump outport attr-----------------------------------------------\n");
    handle.OnPrintOut(handle, "dev chn port cap             dest        sel scan fmt rate linecnt atom metainfo mi_frame_status\n");
    for (u8VifDevIdx = 0; u8VifDevIdx < MI_VIF_MAX_DEV_NUM; u8VifDevIdx++)
    {
        MI_VIF_DevRes_t *pstDevRes = &_stModRes.stDevRes[u8VifDevIdx];
        MI_VIF_ChnRes_t *pstChnRes = NULL;

        for (u32ChnIndex = 0; u32ChnIndex < MI_VIF_MAX_CHN_NUM_PER_DEV; u32ChnIndex++)
        {
            pstChnRes = &pstDevRes->astChnRes[u32ChnIndex];
            for (u32PortIndex = 0; u32PortIndex < MI_VIF_MAX_PORT_NUM; u32PortIndex++)
            {
                pPortCtx = &pstChnRes->stPortRes[u32PortIndex];
                if (pPortCtx->bEnable == TRUE)
                {
                    handle.OnPrintOut(handle, "%3d %3d %4d ", u8VifDevIdx, u32ChnIndex, u32PortIndex);
                    handle.OnPrintOut(handle, "(%u,%u,%4u,%4u) ", pPortCtx->stChnPortAttr.stCapRect.u16X,
                                      pPortCtx->stChnPortAttr.stCapRect.u16Y,
                                      pPortCtx->stChnPortAttr.stCapRect.u16Width,
                                      pPortCtx->stChnPortAttr.stCapRect.u16Height);
                    handle.OnPrintOut(handle, "(%4u,%4u) ", pPortCtx->stChnPortAttr.stDestSize.u16Width,
                                      pPortCtx->stChnPortAttr.stDestSize.u16Height);
                    handle.OnPrintOut(handle, "%3d %4d %3d %4d %7d ", pPortCtx->stChnPortAttr.eCapSel,
                                      pPortCtx->stChnPortAttr.eScanMode, pPortCtx->stChnPortAttr.ePixFormat,
                                      pPortCtx->stChnPortAttr.eFrameRate, pPortCtx->stChnPortAttr.u32FrameModeLineCount);
                    handle.OnPrintOut(handle, "%4d ", CamOsAtomicRead(&pstChnRes->stAtomTask));
                    handle.OnPrintOut(handle, "%8llx ", pPortCtx->u64MetaInfo);
                    handle.OnPrintOut(handle, "(%u,%x,%x,%x,%u)", pPortCtx->u32HalBufferHold, pPortCtx->u32ProcessInCount, pPortCtx->u32ProcessOutCount,
                                      pPortCtx->u32GetFailCount, pPortCtx->u32FrameRate);
                    handle.OnPrintOut(handle, "\n");
                }
            }
        }
    }

    handle.OnPrintOut(handle, "\ndev chn port recv_size   out_size    subout_size rwdidx  mhal_frame_status     ring_buf_status\n");
    for (u8VifDevIdx = 0; u8VifDevIdx < MI_VIF_MAX_DEV_NUM; u8VifDevIdx++)
    {
        MI_VIF_DevRes_t *pstDevRes = &_stModRes.stDevRes[u8VifDevIdx];
        MI_VIF_ChnRes_t *pstChnRes = NULL;

        for (u32ChnIndex = 0; u32ChnIndex < MI_VIF_MAX_CHN_NUM_PER_DEV; u32ChnIndex++)
        {
            pstChnRes = &pstDevRes->astChnRes[u32ChnIndex];
            for (u32PortIndex = 0; u32PortIndex < MI_VIF_MAX_PORT_NUM; u32PortIndex++)
            {
                pPortCtx = &pstChnRes->stPortRes[u32PortIndex];
                if (pPortCtx->bEnable == TRUE)
                {
                    MHal_VIF_ChnStat_t stMhalChnStat;

                    memset(&stMhalChnStat, 0, sizeof(stMhalChnStat));
                    if (u32PortIndex == 0)
                        MHal_VIF_ChnQuery(u32ChnIndex, &stMhalChnStat);
                    else
                        MHal_VIF_SubChnQuery(u32ChnIndex, &stMhalChnStat);
                    handle.OnPrintOut(handle, "%3d %3d %4d ", u8VifDevIdx, u32ChnIndex, u32PortIndex);
                    handle.OnPrintOut(handle, "(%4u,%4u) ", stMhalChnStat.nReceiveWidth, stMhalChnStat.nReceiveHeight);
                    handle.OnPrintOut(handle, "(%4u,%4u) ", stMhalChnStat.nOutputWidth, stMhalChnStat.nOutputHeight);
                    handle.OnPrintOut(handle, "(%4u,%4u) ", stMhalChnStat.nSubOutputWidth,
                                      stMhalChnStat.nSubOutputHeight);
                    handle.OnPrintOut(handle, "(%1u,%1u,%1u) ", stMhalChnStat.nReadIdx, stMhalChnStat.nWriteIdx,
                                      stMhalChnStat.nDequeueIdx);
                    handle.OnPrintOut(handle, "(%4x,%4x,%4x,%4x) ", stMhalChnStat.nFrameStartCnt,
                                      stMhalChnStat.nFrameDoneCnt, stMhalChnStat.u32VbFail, stMhalChnStat.nDropFrameCnt);
                    handle.OnPrintOut(handle, "(%u,%u,%u,%u,%u,%u,%u,%u)", stMhalChnStat.eStatus[0],
                                      stMhalChnStat.eStatus[1], stMhalChnStat.eStatus[2], stMhalChnStat.eStatus[3],
                                      stMhalChnStat.eStatus[4], stMhalChnStat.eStatus[5], stMhalChnStat.eStatus[6],
                                      stMhalChnStat.eStatus[7]);
                    handle.OnPrintOut(handle, "\n");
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

static inline MI_S32 _MI_VIF_ProcDumpFrame(MI_SYS_DEBUG_HANDLE_t handle, MI_U32 u32DevId, MI_U8 argc, MI_U8 **argv,
                                           void *pUsrData)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_VIF_CHN u32ChnIndex = 0;
    MI_VIF_PORT u32PortIndex = 0;
    MI_VIF_DEV u32VifDev = 0;
    MI_VIF_CHN u32VifChnNumInDev = 0;
    MI_VIF_DevRes_t *pstDevRes = NULL;
    MI_VIF_ChnRes_t *pstChnRes = NULL;
    MI_VIF_PortRes_t *pstPortRes = NULL;

    MI_SYS_BUG_ON(1308, handle.OnPrintOut == NULL);
    u32ChnIndex = CamOsStrtoul(argv[1], NULL, 10);
    u32PortIndex = CamOsStrtoul(argv[2], NULL, 10);
    u32VifDev = MI_VIF_GET_DEVID(u32ChnIndex);
    u32VifChnNumInDev = MI_VIF_GET_CHNID_IN_DEV(u32ChnIndex);
    pstDevRes = &_stModRes.stDevRes[u32VifDev];
    pstChnRes = &pstDevRes->astChnRes[u32VifChnNumInDev];
    pstPortRes = &pstChnRes->stPortRes[u32PortIndex];
    pstPortRes->bDumpFrame = TRUE;
    strcpy(pstPortRes->s8DumpPath, argv[3]);
    handle.OnPrintOut(handle, "dump %d %d %s\n", u32ChnIndex, u32PortIndex, pstPortRes->s8DumpPath);

    return s32Ret;
}

static inline MI_S32 _MI_VIF_SetDevInitAtom(MI_SYS_DEBUG_HANDLE_t handle, MI_U32 u32DevId, MI_U8 argc, MI_U8 **argv,
                                            void *pUsrData)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_VIF_CHN u32ChnIndex = 0;
    MI_VIF_DEV u32VifDev = 0;
    MI_VIF_CHN u32VifChnNumInDev = 0;
    MI_VIF_DevRes_t *pstDevRes = NULL;
    MI_VIF_ChnRes_t *pstChnRes = NULL;
    MI_U16 u16InitAtom = 0;

    MI_SYS_BUG_ON(1337, handle.OnPrintOut == NULL);
    u32ChnIndex = CamOsStrtoul(argv[1], NULL, 10);
    u16InitAtom = CamOsStrtoul(argv[2], NULL, 10);
    u32VifDev = MI_VIF_GET_DEVID(u32ChnIndex);
    u32VifChnNumInDev = MI_VIF_GET_CHNID_IN_DEV(u32ChnIndex);
    pstDevRes = &_stModRes.stDevRes[u32VifDev];
    pstChnRes = &pstDevRes->astChnRes[u32VifChnNumInDev];
    pstChnRes->u16InitAtom = u16InitAtom;
    handle.OnPrintOut(handle, "Chn %d, initatom %d \n", u32ChnIndex, u16InitAtom);

    return s32Ret;
}

static inline MS_S32 _MI_VIF_IMPL_MiSysAlloc(MS_U8 *pu8Name, MS_U32 u32Size, MS_PHYADDR *phyAddr)
{
    MI_SYS_BUG_ON(1357, NULL == phyAddr);
    if (NULL == pu8Name)
        pu8Name = "vif-mhal";
    return mi_sys_PrivateDevChnHeapAlloc(E_MI_MODULE_ID_VIF, 0, 0, pu8Name, u32Size, phyAddr, FALSE);
}

static MS_S32 _MI_VIF_IMPL_MiSysFree(MS_PHYADDR phyAddr)
{
    return mi_sys_PrivateDevChnHeapFree(E_MI_MODULE_ID_VIF, 0, 0, phyAddr);
}

static inline MS_S32 _MI_VIF_IMPL_MiSysFlashCache(void *pVirtAddr, MS_U32 u32Size)
{
    MI_SYS_BUG_ON(1372, NULL == pVirtAddr);
    return mi_sys_VFlushInvCache(pVirtAddr, u32Size);
}

static void *_MI_VIF_IMPL_MiSysMap(MS_PHYADDR u64PhyAddr, MS_U32 u32Size, MS_BOOL bCache)
{
    return mi_sys_Vmap(u64PhyAddr, u32Size, bCache);
}

static inline void _MI_VIF_IMPL_MiSysUnMap(void *pVirtAddr)
{
    MI_SYS_BUG_ON(1384, NULL == pVirtAddr);
    mi_sys_UnVmap(pVirtAddr);
}

static inline MI_S32 _MI_VIF_CalcStride(MHalDataPrecision_e eDataPre, MI_U16 u16Width, MI_U32 *pu32stride)
{
    switch (eDataPre)
    {
        case E_MHAL_DATA_PRECISION_8BPP:
        {
            MI_U8 denomt = 16;

            *pu32stride = min((u16Width + denomt - 1) / denomt, 0xfff) * 16;
            break;
        }
        case E_MHAL_DATA_PRECISION_10BPP:
        {
            MI_U8 denomt = 64;

            *pu32stride = min((u16Width + denomt - 1) / denomt * 80, 0xfff0);
            break;
        }
        case E_MHAL_DATA_PRECISION_12BPP:
        {
            MI_U8 denomt = 32;

            *pu32stride = min((u16Width + denomt - 1) / denomt * 48, 0xfff0);
            break;
        }
        case E_MHAL_DATA_PRECISION_14BPP:
        case E_MHAL_DATA_PRECISION_16BPP:
        {
            MI_U8 denomt = 8;

            *pu32stride = min((u16Width + denomt - 1) / denomt, 0xfff) * 16;
            break;
        }
        default:
            DBG_ERR(1420, "DataPrec %d err param \n", eDataPre);
            break;
    }

    return MI_SUCCESS;
}

static MI_S32 _MI_VIF_CreateDevice(MI_U8 u8DevId)
{
    mi_sys_ModuleDevInfo_t stModInfo;
    MI_VIF_DevRes_t *pstDevRes = &_stModRes.stDevRes[u8DevId];
    MI_VIF_CHN u32VifChn = 0;
    MI_S32 s32Ret = MI_SUCCESS;
    MI_VIF_ChnRes_t *pstChnRes = NULL;
    mi_sys_ModuleDevProcfsOps_t stModuleProcfsOps;

    if (pstDevRes->bInit)
    {
        DBG_WRN(1443, "Already Initialized\n");
        goto EXIT;
    }

    memset(pstDevRes, 0, sizeof(MI_VIF_DevRes_t));
    pstDevRes->u8DevId = u8DevId;
    pstDevRes->eCurrChipIdx = mi_sys_GetPlatFormIdx();
    for (u32VifChn = 0; u32VifChn < MI_VIF_MAX_CHN_NUM_PER_DEV; u32VifChn++)
    {
        pstChnRes = &pstDevRes->astChnRes[u32VifChn];
        CamOsRwsemInit(&pstChnRes->stChnnMutex);
    }

    memset(&stModInfo, 0, sizeof(stModInfo));
    stModInfo.eModuleId = E_MI_MODULE_ID_VIF;
    stModInfo.u32DevId = u8DevId;
    stModInfo.u32DevInputPortNum = 0;
    stModInfo.u32DevOutputPortNum = MI_VIF_MAX_PORT_NUM;
    stModInfo.u32DevChnNum = MI_VIF_MAX_CHN_NUM;
    stModInfo.u32DevPassNum = 1;
    stModInfo.astDevPassOps[0].OnBindInputPort = _MI_VIF_OnBindInputPort;
    stModInfo.astDevPassOps[0].OnUnBindInputPort = _MI_VIF_OnUnBindInputPort;
    stModInfo.astDevPassOps[0].OnBindOutputPort = _MI_VIF_OnBindOutputPort;
    stModInfo.astDevPassOps[0].OnUnBindOutputPort = _MI_VIF_OnUnBindOutputPort;
    stModInfo.astDevPassOps[0].OnGetInputPortBindCapability = NULL;
    stModInfo.astDevPassOps[0].OnGetOutputPortBindCapability = _MI_VIF_OnGetOutputPortBindCapability;
    stModInfo.astDevPassOps[0].EnqueueAsyncOutputTask = _MI_VIF_EnqueueOutputTaskDev;
    stModInfo.astDevPassOps[0].BarrierAsyncOutputTask = _MI_VIF_BarrierOutputTaskDev;
    stModInfo.astDevPassOps[0].CheckOutputTaskStatus = _MI_VIF_CheckOutputTaskStatusDev;
    stModInfo.astDevPassOps[0].DequeueOutputTask = _MI_VIF_DequeueOutputTaskDev;
    stModInfo.astDevPassOps[0].OnPollingAsyncOutputTaskConfig = _MI_VIF_OnPollingAsyncOutputTaskConfigDev;
    stModInfo.astDevPassOps[0].reject_cmdq = TRUE;
    stModInfo.u32ThreadPriority = thread_priority;

    memset(&stModuleProcfsOps, 0, sizeof(stModuleProcfsOps));
    stModuleProcfsOps.OnDumpDevAttr = _MI_VIF_OnDumpDevAttr;
    stModuleProcfsOps.OnDumpChannelAttr = _MI_VIF_OnDumpChannelAttr;
    stModuleProcfsOps.OnDumpInputPortAttr = _MI_VIF_OnDumpInputPortAttr;
    stModuleProcfsOps.OnDumpOutPortAttr = _MI_VIF_OnDumpOutPortAttr;
    stModuleProcfsOps.OnHelp = _MI_VIF_OnHelp;

    pstDevRes->hMiDev = mi_sys_RegisterDev(&stModInfo, pstDevRes, &stModuleProcfsOps,
                                           MI_COMMON_RealGetSelfDir(MI_DEVICE_GetSelfDir()));
    if (pstDevRes->hMiDev == NULL)
    {
        DBG_ERR(1499, "Fail to register dev[%d].", u8DevId);
        s32Ret = E_MI_ERR_FAILED;
        goto EXIT;
    }
    mi_sys_RegistCommand("dump", 3, _MI_VIF_ProcDumpFrame, pstDevRes->hMiDev);
    mi_sys_RegistCommand("initatom", 2, _MI_VIF_SetDevInitAtom, pstDevRes->hMiDev);
    CamOsTimerInit(&pstDevRes->vif_fake_isr);
    CamOsTimerAdd(&pstDevRes->vif_fake_isr, 1, pstDevRes, mi_vif_timer_func);
    pstDevRes->u32MaxChnNum = MI_VIF_MAX_CHN_NUM_PER_DEV;
    pstDevRes->bInit = TRUE;
    DBG_EXIT_OK(1511);

EXIT:
    return s32Ret;
}

MI_S32 MI_VIF_IMPL_Init(void)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_S32 i = 0;

    DBG_ENTER_ARG(1522, "");
    mi_sys_RecodeTimeStamp(1524, "MI_VIF_IMPL_Init");
    if (_stModRes.u8InitCnt++)
    {
        DBG_ERR(1527, "MI_VIF already Inited, return ok !\n");
        return MI_SUCCESS;
    }

    for (i = 0; i < MI_VIF_MAX_DEV_NUM; i++)
    {
        s32Ret = _MI_VIF_CreateDevice(i);
        if (s32Ret != MI_SUCCESS)
            goto EXIT;
    }

    DBG_ENTER_ARG(1542, "MHal_VIF_Init");
    if (MHal_VIF_Init() != 0)
    {
        DBG_ERR(1545, " MHalVifInit failed!\n");
        MI_SYS_BUG_ON(1546, 1);
    }
    DBG_INFO(1550, "MHal_VIF_Init success!\n");

EXIT:
    DBG_ENTER_ARG(1554, "MHal_VIF_RegisterGetPtsCallback");
    MHal_VIF_RegisterGetPtsCallback(mi_sys_GetCurPts);
    return s32Ret;
}

static inline MI_S32 _MI_VIF_DestroyDevice(MI_U8 u8DevId)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_VIF_DevRes_t *pstDevRes = &_stModRes.stDevRes[u8DevId];
    MI_U32 u32VifChn = 0;
    MI_VIF_ChnRes_t *pstChnRes = NULL;

    if (!pstDevRes->bInit)
    {
        DBG_INFO(1571, "MI_VIF dev %u already deinit, return ok !\n", u8DevId);
        MI_SYS_BUG_ON(1572, 1);
        return MI_SUCCESS;
    }

    /* the timer and the interrupts use the handle */
    pstDevRes->bInit = FALSE;
    CamOsTimerDeleteSync(&pstDevRes->vif_fake_isr);
    s32Ret = mi_sys_UnRegisterDev(pstDevRes->hMiDev);
    if (s32Ret != MI_SUCCESS)
        DBG_ERR(1582, "mi_sys_UnRegisterDev :d%d %X\n", u8DevId, s32Ret);
    for (u32VifChn = 0; u32VifChn < MI_VIF_MAX_CHN_NUM_PER_DEV; u32VifChn++)
    {
        pstChnRes = &pstDevRes->astChnRes[u32VifChn];
        CamOsRwsemDeinit(&pstChnRes->stChnnMutex);
    }
    pstDevRes->hMiDev = NULL;

    return s32Ret;
}

MI_S32 MI_VIF_IMPL_DeInit(void)
{
    MI_VIF_CHN u32VifChn = 0;
    MI_VIF_PORT u32VifPort = 0;
    MI_VIF_DEV u32VifDev = 0;

    DBG_ENTER_ARG(1604, "");
    if (_stModRes.u8InitCnt == 0)
    {
        DBG_ERR(1608, "-------------------MI_VIF already DeInit, return ok !-----------------------\n");
        return MI_SUCCESS;
    }
    _stModRes.u8InitCnt--;
    if (_stModRes.u8InitCnt)
    {
        DBG_WRN(1612, "have another bin connect MI_VIF not Deinit\n");
        return MI_SUCCESS;
    }
    DBG_INFO(1615, "MI_VIF_IMPL_DeInit !\n");

    for (u32VifChn = 0; u32VifChn < MI_VIF_MAX_CHN_NUM; u32VifChn++)
    {
        for (u32VifPort = 0; u32VifPort < MI_VIF_MAX_PORT_NUM; u32VifPort++)
            MI_VIF_IMPL_DisableChnPort(u32VifChn, u32VifPort);
    }
    for (u32VifDev = 0; u32VifDev < MI_VIF_MAX_DEV_NUM; u32VifDev++)
        MI_VIF_IMPL_DisableDev(u32VifDev);

    DBG_ENTER_ARG(1630, "MHal_VIF_StopMCU");
    if (MHal_VIF_StopMCU() != 0)
    {
        DBG_ERR(1633, "MHal_VIF_StopMCU failed!\n");
        MI_SYS_BUG_ON(1634, 1);
    }
    DBG_ENTER_ARG(1637, "MHal_VIF_Deinit");
    if (MHal_VIF_Deinit() != 0)
    {
        DBG_ERR(1640, "create MHal_VIF_Deinit failed!\n");
        MI_SYS_BUG_ON(1641, 1);
    }
    for (u32VifDev = 0; u32VifDev < MI_VIF_MAX_DEV_NUM; u32VifDev++)
        _MI_VIF_DestroyDevice(u32VifDev);

    return MI_SUCCESS;
}

MI_S32 MI_VIF_IMPL_SetDevAttr(MI_VIF_DEV u32VifDev, MI_VIF_DevAttr_t *pstDevAttr)
{
    MHal_VIF_DevCfg_t stDevAttr;
    MI_VIF_DevRes_t *pstDevRes = NULL;
    MHalAllocPhyMem_t stAlloc;

    DBG_ENTER_ARG(1656, "dev %d\n", u32VifDev);
    memset(&stAlloc, 0, sizeof(stAlloc));
    DBG_ENTER_ARG(1661,
                  "dev %d,intfmode %d,workmode %d,HDRtype %d,clkedge %d,dataSeq %d,bitorder %d, Hsyncpolar %d, vsyncPolarity %d, pclkPolarity %d, hsyncdelay %d, vsyncdelay %d, pclkdelay %d\n",
                  u32VifDev, pstDevAttr->eIntfMode, pstDevAttr->eWorkMode, pstDevAttr->eHDRType, pstDevAttr->eClkEdge,
                  pstDevAttr->eDataSeq, pstDevAttr->eBitOrder, pstDevAttr->stSyncAttr.eHsyncPolarity,
                  pstDevAttr->stSyncAttr.eVsyncPolarity, pstDevAttr->stSyncAttr.ePclkPolarity,
                  pstDevAttr->stSyncAttr.HsyncDelay, pstDevAttr->stSyncAttr.VsyncDelay,
                  pstDevAttr->stSyncAttr.PclkDelay);
    MI_VIF_CHECK_DEVID(1663, u32VifDev);
    MI_VIF_CHECK_POINTER(1664, pstDevAttr);

    pstDevRes = &_stModRes.stDevRes[u32VifDev];
    if (pstDevRes->bEnable == TRUE)
    {
        DBG_ERR(1670, "dev %d has enabled!\n", u32VifDev);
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
    DBG_ENTER_ARG(1695, "MHal_VIF_DevSetConfig u32VifDev %u, eHDRMode %d\n", u32VifDev, stDevAttr.eHDRMode);
    if (MHal_VIF_DevSetConfig(u32VifDev, &stDevAttr, &stAlloc) != 0)
    {
        DBG_ERR(1698, "DevSetConfig failed!\n");
        MI_SYS_BUG_ON(1699, 1);
        return E_MI_ERR_FAILED;
    }
    memcpy(&pstDevRes->stDevAttr, pstDevAttr, sizeof(MI_VIF_DevAttr_t));
    DBG_EXIT_ARG(1705, "");

    return MI_SUCCESS;
}

MI_S32 MI_VIF_IMPL_GetDevAttr(MI_VIF_DEV u32VifDev, MI_VIF_DevAttr_t *pstDevAttr)
{
    MI_VIF_DevRes_t *pstDevRes = NULL;

    DBG_ENTER_ARG(1712, "dev %d\n", u32VifDev);
    MI_VIF_CHECK_DEVID(1714, u32VifDev);
    MI_VIF_CHECK_POINTER(1715, pstDevAttr);

    pstDevRes = &_stModRes.stDevRes[u32VifDev];
    memcpy(pstDevAttr, &pstDevRes->stDevAttr, sizeof(MI_VIF_DevAttr_t));
    DBG_EXIT_ARG(1722,
                 "dev %d,intfmode %d,workmode %d,HDRtype %d,clkedge %d,dataSeq %d,bitorder %d, Hsyncpolar %d, vsyncPolarity %d, pclkPolarity %d, hsyncdelay %d, vsyncdelay %d, pclkdelay %d\n",
                 u32VifDev, pstDevAttr->eIntfMode, pstDevAttr->eWorkMode, pstDevAttr->eHDRType, pstDevAttr->eClkEdge,
                 pstDevAttr->eDataSeq, pstDevAttr->eBitOrder, pstDevAttr->stSyncAttr.eHsyncPolarity,
                 pstDevAttr->stSyncAttr.eVsyncPolarity, pstDevAttr->stSyncAttr.ePclkPolarity,
                 pstDevAttr->stSyncAttr.HsyncDelay, pstDevAttr->stSyncAttr.VsyncDelay,
                 pstDevAttr->stSyncAttr.PclkDelay);

    return MI_SUCCESS;
}

MI_S32 MI_VIF_IMPL_EnableDev(MI_VIF_DEV u32VifDev)
{
    MI_VIF_DevRes_t *pstDevRes = NULL;

    MI_VIF_CHECK_DEVID(1731, u32VifDev);
    pstDevRes = &_stModRes.stDevRes[u32VifDev];
    DBG_ENTER_ARG(1734, "dev:%d bEnable:%d\n", u32VifDev, pstDevRes->bEnable);
    if (pstDevRes->bEnable == FALSE)
    {
        DBG_ENTER_ARG(1738, "MHal_VIF_DevEnable:dev %d\n", u32VifDev);
        if (MHal_VIF_DevEnable(u32VifDev) != 0)
        {
            DBG_ERR(1741, "DevSetConfig failed!\n");
            return E_MI_ERR_FAILED;
        }
        pstDevRes->bEnable = TRUE;
    }
    DBG_EXIT_ARG(1747, "dev: %d isEnable: %d\n", u32VifDev, pstDevRes->bEnable);

    return MI_SUCCESS;
}

MI_S32 MI_VIF_IMPL_DisableDev(MI_VIF_DEV u32VifDev)
{
    MI_VIF_DevRes_t *pstDevRes = NULL;

    DBG_ENTER_ARG(1755, "u32VifDev:%d\n", u32VifDev);
    MI_VIF_CHECK_DEVID(1756, u32VifDev);
    pstDevRes = &_stModRes.stDevRes[u32VifDev];
    DBG_ENTER_ARG(1759, "VifDev:%d bEnable:%d\n", u32VifDev, pstDevRes->bEnable);
    if (pstDevRes->bEnable == TRUE)
    {
        DBG_ENTER_ARG(1763, "MHal_VIF_DevDisable:dev %d\n", u32VifDev);
        if (MHal_VIF_DevDisable(u32VifDev) != 0)
        {
            DBG_ERR(1766, "DisableDev failed!\n");
            return E_MI_ERR_FAILED;
        }
        pstDevRes->bEnable = FALSE;
    }
    DBG_EXIT_ARG(1773, "u32VifDev: %d isEnable: %d\n", u32VifDev, pstDevRes->bEnable);

    return MI_SUCCESS;
}

MI_S32 MI_VIF_IMPL_SetChnPortAttr(MI_VIF_CHN u32VifChn, MI_VIF_PORT u32ChnPort, MI_VIF_ChnPortAttr_t *pstAttr)
{
    MI_VIF_DEV u32VifDev = MI_VIF_GET_DEVID(u32VifChn);
    MI_VIF_CHN u32VifChnNumInDev = MI_VIF_GET_CHNID_IN_DEV(u32VifChn);
    MI_VIF_DevRes_t *pstDevRes = NULL;
    MI_VIF_ChnRes_t *pstChnRes = NULL;
    MI_VIF_PortRes_t *pstPortRes = NULL;
    MI_S32 s32Ret = MI_SUCCESS;
    MHalPixelFormat_e eMhalPixFormat = E_MHAL_PIXEL_FRAME_FORMAT_MAX;
    MHalDataPrecision_e eMhalDataPrec = E_MHAL_DATA_PRECISION_MAX;
    MI_U32 u32FrameModeLineCount = 0;

    DBG_ENTER_ARG(1792,
                  "Chn:%d,Port:%d,cap(%d,%d,%d,%d),destsize(%d,%d),fieldTye %d,scanmode %d,pixel %d,framerate %d,linecount %d\n",
                  u32VifChn, u32ChnPort, pstAttr->stCapRect.u16X, pstAttr->stCapRect.u16Y, pstAttr->stCapRect.u16Width,
                  pstAttr->stCapRect.u16Height, pstAttr->stDestSize.u16Width, pstAttr->stDestSize.u16Height,
                  pstAttr->eCapSel, pstAttr->eScanMode, pstAttr->ePixFormat, pstAttr->eFrameRate,
                  pstAttr->u32FrameModeLineCount);
    MI_VIF_CHECK_CHNID(1794, u32VifChn);
    MI_VIF_CHECK_PORTID(1795, u32ChnPort);
    MI_VIF_CHECK_POINTER(1796, pstAttr);

    pstDevRes = &_stModRes.stDevRes[u32VifDev];
    if (pstDevRes->bEnable == FALSE)
    {
        DBG_ERR(1803, "dev %d not enabled!\n", u32VifDev);
        return MI_ERR_VIF_FAILED_DEVNOTENABLE;
    }
    pstChnRes = &pstDevRes->astChnRes[u32VifChnNumInDev];
    pstPortRes = &pstChnRes->stPortRes[u32ChnPort];

    if ((pstDevRes->stDevAttr.eIntfMode == E_MI_VIF_MODE_MIPI
         || pstDevRes->stDevAttr.eIntfMode == E_MI_VIF_MODE_DIGITAL_CAMERA)
        && u32ChnPort == 1)
    {
        DBG_ERR(1818, "dev %d not support port %d!\n", u32VifDev, u32ChnPort);
        return MI_ERR_VIF_NOT_SUPPORT;
    }
    s32Ret = _mi_vif_CheckChnPortAttr(u32VifChn, u32ChnPort, pstAttr);
    if (s32Ret != MI_SUCCESS)
        return s32Ret;

    MI_VIF_CHN_DOWN_WRITE(1827, pstChnRes);
    _MI_VIF_TransPixelFormatToMhal(pstAttr->ePixFormat, &eMhalPixFormat, &eMhalDataPrec);
    if (u32ChnPort == 0)
    {
        MHal_VIF_ChnCfg_t stChnAttr;

        memset(&stChnAttr, 0, sizeof(stChnAttr));
        if (pstAttr->u32FrameModeLineCount == 0)
            u32FrameModeLineCount = pstAttr->stCapRect.u16Height;
        stChnAttr.stCapRect.u16X = pstAttr->stCapRect.u16X;
        stChnAttr.stCapRect.u16Y = pstAttr->stCapRect.u16Y;
        stChnAttr.stCapRect.u16Width = pstAttr->stCapRect.u16Width;
        stChnAttr.stCapRect.u16Height = pstAttr->stCapRect.u16Height;
        stChnAttr.eCapSel = (MHalFieldType_e)pstAttr->eCapSel;
        stChnAttr.eScanMode = (MHalFrameScanMode_e)pstAttr->eScanMode;
        stChnAttr.ePixFormat = eMhalPixFormat;
        stChnAttr.eDataPrec = eMhalDataPrec;
        stChnAttr.eFrameRate = (MHal_VIF_FrameRate_e)pstAttr->eFrameRate;
        stChnAttr.OnFrameStart = NULL;
        stChnAttr.OnFrameLineCount = NULL;
        if (u32VifChn == 0 || u32VifChn == 4)
            stChnAttr.OnFrameEnd = _MI_ISR_FrameEndCallback;
        else
            stChnAttr.OnFrameEnd = NULL;

        if (pstDevRes->stDevAttr.eWorkMode == E_MI_VIF_WORK_MODE_RGB_FRAMEMODE)
        {
            if (bFBCMode
                && (stChnAttr.eDataPrec == E_MHAL_DATA_PRECISION_10BPP
                    || stChnAttr.eDataPrec == E_MHAL_DATA_PRECISION_12BPP))
                stChnAttr.u32DmaFbcEnable = TRUE;
            if (pstDevRes->eCurrChipIdx == E_MI_SYS_CHIP_IDX_I6E && !bFBCMode)
            {
                MI_SYS_FrameBufExtraConfig_t stBufExtCfg;

                memset(&stBufExtCfg, 0, sizeof(stBufExtCfg));
                _MI_VIF_CalcStride(eMhalDataPrec, pstAttr->stCapRect.u16Width, &pstChnRes->stPortRes[0].u32DebugStride);
                MI_COMMON_Print("dataprec %d, width %d, Debug stride %d \n", eMhalDataPrec,
                                pstAttr->stCapRect.u16Width, pstChnRes->stPortRes[0].u32DebugStride);
                stBufExtCfg.bClearPadding = FALSE;
                stBufExtCfg.u16BufHAlignment = 1;
                if (pstDevRes->stDevAttr.eHDRType != E_MI_VIF_HDR_TYPE_OFF)
                    stBufExtCfg.u16BufVAlignment = pstAttr->stCapRect.u16Height * 3;
                else
                    stBufExtCfg.u16BufVAlignment = pstAttr->stCapRect.u16Height * 3 / 2;
                stBufExtCfg.u16BufChromaAlignment = 1;
                mi_sys_SetOutputPortBufExtConf(pstDevRes->hMiDev, u32VifChn, 0, 0, &stBufExtCfg);
            }
        }
        else if (pstDevRes->stDevAttr.eWorkMode == E_MI_VIF_WORK_MODE_RGB_REALTIME)
        {
            stChnAttr.OnFrameEnd = NULL;
            if (vif_support_irq && u32FrameModeLineCount)
            {
                stChnAttr.u32FrameModeLineCount = u32FrameModeLineCount;
                stChnAttr.OnFrameLineCount = _MI_ISR_FrameLineCountCallback;
                DBG_WRN(1910, "u32FrameModeLineCount = %d, OnFrameLineCount = %p\n", stChnAttr.u32FrameModeLineCount,
                        stChnAttr.OnFrameLineCount);
            }
        }
        DBG_ENTER_ARG(1914, "MHal_VIF_ChnSetConfig:vif channel %d, workmode %d, dataprec %d, FBCmode %d \n", u32VifChn,
                      pstDevRes->stDevAttr.eWorkMode, stChnAttr.eDataPrec, stChnAttr.u32DmaFbcEnable);
        if (MHal_VIF_ChnSetConfig(u32VifChn, &stChnAttr) != 0)
        {
            DBG_ERR(1917, "ChnSetConfig failed!\n");
            MI_SYS_BUG_ON(1918, 1);
        }
    }
    else
    {
        MHal_VIF_SubChnCfg_t stSubChnAttr;

        memset(&stSubChnAttr, 0, sizeof(stSubChnAttr));
        stSubChnAttr.eFrameRate = (MHal_VIF_FrameRate_e)pstAttr->eFrameRate;
        if (u32VifChn == 0 || u32VifChn == 4)
            stSubChnAttr.OnFrameEnd = _MI_ISR_FrameEndCallback;
        else
            stSubChnAttr.OnFrameEnd = NULL;
        DBG_ENTER_ARG(1936, "MHal_VIF_SubChnSetConfig:vif channel %d, workmode %d \n", u32VifChn,
                      pstDevRes->stDevAttr.eWorkMode);
        if (MHal_VIF_SubChnSetConfig(u32VifChn, &stSubChnAttr) != 0)
        {
            DBG_ERR(1939, "SubChnSetConfig failed!\n");
            MI_SYS_BUG_ON(1940, 1);
        }
    }

    memcpy(&pstPortRes->stChnPortAttr, pstAttr, sizeof(MI_VIF_ChnPortAttr_t));
    pstPortRes->stChnPortAttr.u32FrameModeLineCount = u32FrameModeLineCount;
    pstChnRes->u16InitAtom = 1;
    MI_VIF_CHN_UP_WRITE(1951, pstChnRes);
    DBG_EXIT_ARG(1952, "");

    return s32Ret;
}

MI_S32 MI_VIF_IMPL_GetChnPortAttr(MI_VIF_CHN u32VifChn, MI_VIF_PORT u32ChnPort, MI_VIF_ChnPortAttr_t *pstAttr)
{
    MI_VIF_DEV u32VifDev = MI_VIF_GET_DEVID(u32VifChn);
    MI_VIF_CHN u32VifChnNumInDev = MI_VIF_GET_CHNID_IN_DEV(u32VifChn);
    MI_VIF_DevRes_t *pstDevRes = NULL;
    MI_VIF_ChnRes_t *pstChnRes = NULL;
    MI_VIF_PortRes_t *pstPortRes = NULL;

    DBG_ENTER_ARG(1963, "Chn:%d Port:%d\n", u32VifChn, u32ChnPort);
    MI_VIF_CHECK_CHNID(1965, u32VifChn);
    MI_VIF_CHECK_PORTID(1966, u32ChnPort);
    MI_VIF_CHECK_POINTER(1967, pstAttr);

    pstDevRes = &_stModRes.stDevRes[u32VifDev];
    pstChnRes = &pstDevRes->astChnRes[u32VifChnNumInDev];
    pstPortRes = &pstChnRes->stPortRes[u32ChnPort];
    MI_VIF_CHN_DOWN_WRITE(1972, pstChnRes);
    memcpy(pstAttr, &pstPortRes->stChnPortAttr, sizeof(MI_VIF_ChnPortAttr_t));
    MI_VIF_CHN_UP_WRITE(1974, pstChnRes);
    DBG_EXIT_ARG(1977,
                 "Chn:%d,Port:%d,cap(%d,%d,%d,%d),destsize(%d,%d),fieldTye %d,scanmode %d,pixel %d,framerate %d,linecount %d\n",
                 u32VifChn, u32ChnPort, pstAttr->stCapRect.u16X, pstAttr->stCapRect.u16Y, pstAttr->stCapRect.u16Width,
                 pstAttr->stCapRect.u16Height, pstAttr->stDestSize.u16Width, pstAttr->stDestSize.u16Height,
                 pstAttr->eCapSel, pstAttr->eScanMode, pstAttr->ePixFormat, pstAttr->eFrameRate,
                 pstAttr->u32FrameModeLineCount);

    return MI_SUCCESS;
}

MI_S32 MI_VIF_IMPL_EnableChnPort(MI_VIF_CHN u32VifChn, MI_VIF_PORT u32ChnPort)
{
    MI_VIF_DEV u32VifDev = MI_VIF_GET_DEVID(u32VifChn);
    MI_VIF_CHN u32VifChnNumInDev = MI_VIF_GET_CHNID_IN_DEV(u32VifChn);
    MHal_VIF_EventType_e eCallBackEvenType = E_VIF_EVENT_FRAME_START;
    MI_VIF_DevRes_t *pstDevRes = NULL;
    MI_VIF_ChnRes_t *pstChnRes = NULL;
    MI_VIF_PortRes_t *pstPortRes = NULL;
    MI_S32 s32Ret = MI_SUCCESS;

    DBG_ENTER_ARG(1990, "Chn:%d Port:%d\n", u32VifChn, u32ChnPort);
    MI_VIF_CHECK_CHNID(1992, u32VifChn);
    MI_VIF_CHECK_PORTID(1993, u32ChnPort);

    pstDevRes = &_stModRes.stDevRes[u32VifDev];
    if (pstDevRes->bEnable == FALSE)
    {
        DBG_ERR(2001, "dev %d not enabled!\n", u32VifDev);
        return MI_ERR_VIF_FAILED_DEVNOTENABLE;
    }
    pstChnRes = &pstDevRes->astChnRes[u32VifChnNumInDev];
    pstPortRes = &pstChnRes->stPortRes[u32ChnPort];

    MI_VIF_CHN_DOWN_WRITE(2010, pstChnRes);
    if (pstPortRes->bEnable == FALSE)
    {
        if (u32ChnPort == 0)
        {
            DBG_ENTER_ARG(2016, "MHal_VIF_ChnEnable:vif channel %d\n", u32VifChn);
            if (MHal_VIF_ChnEnable(u32VifChn) != 0)
            {
                DBG_ERR(2019, "ChnEnable failed!\n");
                s32Ret = E_MI_ERR_FAILED;
                goto EXIT;
            }
        }
        else
        {
            DBG_ENTER_ARG(2026, "MHal_VIF_SubChnEnable:vif channel %d\n", u32VifChn);
            if (MHal_VIF_SubChnEnable(u32VifChn) != 0)
            {
                DBG_ERR(2029, "SubChnEnable failed!\n");
                s32Ret = E_MI_ERR_FAILED;
                goto EXIT;
            }
        }

        if (pstDevRes->stDevAttr.eWorkMode == E_MI_VIF_WORK_MODE_1MULTIPLEX
            || pstDevRes->stDevAttr.eWorkMode == E_MI_VIF_WORK_MODE_RGB_FRAMEMODE)
        {
            DBG_ENTER_ARG(2038, "MHal_VIF_InputMask:vif channel %d  FALSE\n", u32VifChn);
            if (MHal_VIF_InputMask(u32VifChn, FALSE) != 0)
            {
                DBG_ERR(2041, "vif chn %d, unmask fail\n", u32VifChn);
                s32Ret = E_MI_ERR_FAILED;
                goto EXIT;
            }
        }
        DBG_ENTER_ARG(2047, "MHal_VIF_RegisterEventCallback:vif channel %d, eCallBackEvenType %d\n", u32VifChn,
                      eCallBackEvenType);
        MHal_VIF_RegisterEventCallback(u32VifChn, eCallBackEvenType, _MI_ISR_FrameStartCallback, 0, pstDevRes);
        MI_SYS_BUG_ON(2050, MI_SUCCESS != mi_sys_EnableChannel(pstDevRes->hMiDev, u32VifChn));
        MI_SYS_BUG_ON(2051, MI_SUCCESS != mi_sys_EnableOutputPort(pstDevRes->hMiDev, u32VifChn, 0, u32ChnPort));
        CamOsAtomicSet(&pstChnRes->stAtomTask, 0);
        pstPortRes->bEnable = TRUE;
        pstChnRes->bEnable = TRUE;
    }
    else
    {
        DBG_WRN(2058, "the port has been enabled\n");
    }

EXIT:
    MI_VIF_CHN_UP_WRITE(2062, pstChnRes);
    DBG_EXIT_ARG(2063, "");

    return s32Ret;
}

MI_S32 MI_VIF_IMPL_DisableChnPort(MI_VIF_CHN u32VifChn, MI_VIF_PORT u32ChnPort)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_VIF_DEV u32VifDev = MI_VIF_GET_DEVID(u32VifChn);
    MI_VIF_CHN u32VifChnNumInDev = MI_VIF_GET_CHNID_IN_DEV(u32VifChn);
    MI_VIF_DevRes_t *pstDevRes = NULL;
    MI_VIF_ChnRes_t *pstChnRes = NULL;
    MI_VIF_PortRes_t *pstPortRes = NULL;
    MI_S32 s32AtomCnt = 0;

    DBG_ENTER_ARG(2078, "Chn:%d Port:%d\n", u32VifChn, u32ChnPort);
    MI_VIF_CHECK_CHNID(2080, u32VifChn);
    MI_VIF_CHECK_PORTID(2081, u32ChnPort);

    pstDevRes = &_stModRes.stDevRes[u32VifDev];
    pstChnRes = &pstDevRes->astChnRes[u32VifChnNumInDev];
    pstPortRes = &pstChnRes->stPortRes[u32ChnPort];
    MI_VIF_CHN_DOWN_WRITE(2087, pstChnRes);
    if (pstPortRes->bEnable == TRUE)
    {
        DBG_ENTER_ARG(2090, "MHal_VIF_InputMask:vif channel %d  TRUE\n", u32VifChn);
        if (MHal_VIF_InputMask(u32VifChn, TRUE) != 0)
        {
            DBG_ERR(2093, "VIF chn %d, mask fail \n", u32VifChn);
            s32Ret = E_MI_ERR_FAILED;
        }
        if (u32ChnPort == 0)
        {
            DBG_ENTER_ARG(2099, "MHal_VIF_ChnDisable:vif channel %d\n", u32VifChn);
            if (MHal_VIF_ChnDisable(u32VifChn) != 0)
            {
                DBG_ERR(2102, "ChnDisable failed!\n");
                MI_SYS_BUG_ON(2103, 1);
            }
        }
        else
        {
            DBG_ENTER_ARG(2110, "MHal_VIF_SubChnDisable:vif channel %d\n", u32VifChn);
            if (MHal_VIF_SubChnDisable(u32VifChn) != 0)
            {
                DBG_ERR(2113, "SubChnDisable failed!\n");
                MI_SYS_BUG_ON(2114, 1);
            }
        }
        pstPortRes->bEnable = FALSE;
        pstChnRes->bEnable = FALSE;
    }
    MI_VIF_CHN_UP_WRITE(2124, pstChnRes);

    while (CamOsAtomicRead(&pstChnRes->stAtomTask) != 0)
    {
        _MI_ISR_FrameStartCallback(u32VifChn, E_VIF_EVENT_FRAME_START, NULL, pstDevRes);
        s32AtomCnt++;
        if (s32AtomCnt > 50)
        {
            DBG_WRN(2135, "try 50, mhal not return %d buffer\n", CamOsAtomicRead(&pstChnRes->stAtomTask));
            break;
        }
        CamOsMsSleep(20);
    }

    MI_SYS_BUG_ON(2142, MI_SUCCESS != mi_sys_DisableOutputPort(pstDevRes->hMiDev, u32VifChn, 0, u32ChnPort));
    MI_SYS_BUG_ON(2143, MI_SUCCESS != mi_sys_DisableChannel(pstDevRes->hMiDev, u32VifChn));
    pstPortRes->u32HalBufferHold = 0;
    pstPortRes->u32FrameCountJiffies = 0;
    pstPortRes->u32FrameRate = 0;
    pstPortRes->u32ProcessOutCount = 0;
    DBG_EXIT_ARG(2150, "");

    return s32Ret;
}

MI_S32 MI_VIF_IMPL_Query(MI_VIF_CHN u32VifChn, MI_VIF_PORT u32ChnPort, MI_VIF_ChnPortStat_t *pstStat)
{
    MI_VIF_DEV u32VifDev = MI_VIF_GET_DEVID(u32VifChn);
    MI_VIF_CHN u32VifChnNumInDev = MI_VIF_GET_CHNID_IN_DEV(u32VifChn);
    MI_VIF_DevRes_t *pstDevRes = NULL;
    MI_VIF_ChnRes_t *pstChnRes = NULL;
    MI_VIF_PortRes_t *pstPortRes = NULL;
    MHal_VIF_ChnStat_t stMhalChnStat;
    MS_BOOL err = 0;

    memset(&stMhalChnStat, 0, sizeof(stMhalChnStat));
    DBG_ENTER_ARG(2166, "chn %d, port %d\n", u32VifChn, u32ChnPort);
    MI_VIF_CHECK_CHNID(2168, u32VifChn);
    MI_VIF_CHECK_PORTID(2169, u32ChnPort);
    MI_VIF_CHECK_POINTER(2170, pstStat);

    pstDevRes = &_stModRes.stDevRes[u32VifDev];
    pstChnRes = &pstDevRes->astChnRes[u32VifChnNumInDev];
    pstPortRes = &pstChnRes->stPortRes[u32ChnPort];
    MI_VIF_CHN_DOWN_WRITE(2175, pstChnRes);
    DBG_INFO(2177, "ChnID:%d\tPortID: %d\n", u32VifChn, u32ChnPort);

    pstStat->bEnable = pstPortRes->bEnable;
    pstStat->u32PicHeight = pstPortRes->stChnPortAttr.stDestSize.u16Height;
    pstStat->u32PicWidth = pstPortRes->stChnPortAttr.stDestSize.u16Width;
    pstStat->u32FrameRate = pstPortRes->u32FrameRate;
    if (u32ChnPort == 0)
    {
        DBG_ENTER_ARG(2189, "MHal_VIF_ChnQuery:vif channel %d\n", u32VifChn);
        err = MHal_VIF_ChnQuery(u32VifChn, &stMhalChnStat);
    }
    else
    {
        DBG_ENTER_ARG(2194, "MHal_VIF_SubChnQuery:vif channel %d\n", u32VifChn);
        err = MHal_VIF_SubChnQuery(u32VifChn, &stMhalChnStat);
    }
    if (err == 0)
    {
        pstStat->u32VbFail = stMhalChnStat.u32VbFail;
    }
    else
    {
        pstStat->u32VbFail = 0;
        MI_SYS_BUG_ON(2205, 1);
    }
    DBG_EXIT_ARG(2209, "enable %d, intCnt %d, framerate %d, lostInt %d, vbfail %d, pic(%dx%d)\n", pstStat->bEnable,
                 pstStat->u32IntCnt, pstStat->u32FrameRate, pstStat->u32LostInt, pstStat->u32VbFail,
                 pstStat->u32PicWidth, pstStat->u32PicHeight);
    MI_VIF_CHN_UP_WRITE(2210, pstChnRes);

    return MI_SUCCESS;
}

MI_S32 MI_VIF_IMPL_SetDev2SnrPadMux(MI_VIF_Dev2SnrPadMuxCfg_t *pstVifDevMap, MI_U8 u8Length)
{
    MI_U8 u8VifDevId = 0;
    MI_S32 s32Ret = MI_SUCCESS;
    MI_VIF_Dev2SnrPadMuxCfg_t *pstMiVifDevMap = NULL;

    if (u8Length > MI_VIF_MAX_DEV_NUM)
    {
        DBG_ERR(2224, "%d entries, %d devices\n", u8Length, MI_VIF_MAX_DEV_NUM);
        return MI_ERR_VIF_INVALID_PARA;
    }
    pstMiVifDevMap = CamOsMemAlloc(sizeof(MI_VIF_Dev2SnrPadMuxCfg_t) * u8Length);
    if (pstMiVifDevMap == NULL)
    {
        DBG_ERR(2224, "vmalloc size %d fail\n", sizeof(MI_VIF_Dev2SnrPadMuxCfg_t) * u8Length);
        return MI_ERR_VIF_INVALID_NULL_PTR;
    }
    s32Ret = CamOsCopyFromUpperLayer(pstMiVifDevMap, pstVifDevMap, sizeof(MI_VIF_Dev2SnrPadMuxCfg_t) * u8Length);
    if (s32Ret != 0)
    {
        DBG_ERR(2234, "copy from user Fail ret %d\n", s32Ret);
        CamOsMemRelease(pstMiVifDevMap);
        return MI_ERR_VIF_INVALID_NULL_PTR;
    }

    for (u8VifDevId = 0; u8VifDevId < u8Length; u8VifDevId++)
    {
        MI_VIF_DevRes_t *pDevctx = &_stModRes.stDevRes[u8VifDevId];

        DBG_ENTER_ARG(2241, "Devid %d, sensorPadId %d, planeid %d\n", u8VifDevId,
                      pstMiVifDevMap[u8VifDevId].eSensorPadID, pstMiVifDevMap[u8VifDevId].u32PlaneID);
        pDevctx->eBindSnrPadId = pstMiVifDevMap[u8VifDevId].eSensorPadID;
        pDevctx->u32PlaneId = pstMiVifDevMap[u8VifDevId].u32PlaneID;
    }
    MHal_VIF_SetVIFDev2SensorPadMux((MHal_VIFDev2SnrPadMuxConf_t *)pstMiVifDevMap, u8Length);
    CamOsMemRelease(pstMiVifDevMap);

    return MI_SUCCESS;
}
