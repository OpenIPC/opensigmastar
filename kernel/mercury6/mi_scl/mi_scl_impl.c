#include <linux/module.h>
#include <linux/moduleparam.h>
#include <linux/fs.h>
#include <linux/uaccess.h>
#include <linux/string.h>

#include "cam_os_wrapper.h"
#include "cam_os_util_list.h"
#include "mi_sys_internal.h"
#include "mi_common_datatype.h"
#include "mhal_common.h"
#include "mi_sys_datatype.h"
#include "mi_scl_datatype.h"
#include "mhal_cmdq.h"
#include "mhal_vpe_common.h"
#include "mhal_vpe.h"
#include "mi_scl_internal_datatype.h"
#include "mi_scl_impl_datatype.h"
#include "mi_sys_mma_miu_protect_impl.h"
#include "mi_rgn_datatype.h"
#include "mi_rgn_datatype_internal.h"
#include "mi_print.h"
#include "mi_scl.h"
#include "mi_rgn_internal.h"
#include "mi_scl_impl.h"
#include "mi_sys_debug.h"

#define MI_SCL_DEV_MAX_NUM 4
#define MI_SCL_CHN_MAX_NUM 34
#define MI_SCL_INPUT_PORT_MAX_NUM 1
#define MI_SCL_OUTPUT_PORT_MAX_NUM 6
#define MI_SCL_HWSCL_MAX_NUM 6
#define MI_SCL_DROP_FENCE_NUM 8

#define MI_SCL_DEV_DBG_FLOW 0x2
#define MI_SCL_DEV_DBG_IRQ_DONE 0x4

#define MI_SCL_CHN_DBG_BUFFER 0x1
#define MI_SCL_CHN_DBG_LOOP 0x2
#define MI_SCL_CHN_DBG_PTS 0x4
#define MI_SCL_CHN_DBG_FENCE 0x8
#define MI_SCL_CHN_DBG_FUNC_TIME 0x10
#define MI_SCL_CHN_DBG_SIDEBAND 0x20

#define DBG_ENTER(line, fmt, args...) MI_SYS_DBG_PRINT(MI_DBG_API, line, "\033[1;36m>>>%s[%d] \n", fmt, ##args)
#define DBG_EXIT(line, fmt, args...) MI_SYS_DBG_PRINT(MI_DBG_API, line, "\033[1;36m<<<%s[%d] \n", fmt, ##args)

#define MI_SCL_DBG_PRINTK(cond, line, fmt, args...)                                     \
    do                                                                                  \
    {                                                                                   \
        if (cond)                                                                       \
            CamOsPrintf(KERN_DEBUG "[%s]:[%d]" fmt, __FUNCTION__, line, ##args);        \
    } while (0)

#define MI_SCL_GET_TIME_US(u64Time)                                                             \
    do                                                                                          \
    {                                                                                           \
        CamOsTimespec_t stTime1;                                                                \
        CamOsGetMonotonicTime(&stTime1);                                                        \
        (u64Time) = (MI_U64)stTime1.nSec * 1000000 + stTime1.nNanoSec / 1000;                  \
    } while (0)

#define MI_SCL_CHN_MUTEX(devId, chnId) (&g_stChnnRwMutex[(devId) * MI_SCL_CHN_MAX_NUM + (chnId)])

#define MI_SCL_RECORD_DOWN(line, pstChnRes, prev, cur)                                                           \
    do                                                                                                       \
    {                                                                                                        \
        (pstChnRes)->stChnMutexInfo[prev].s8DownFunction = (pstChnRes)->stChnMutexInfo[cur].s8DownFunction;  \
        (pstChnRes)->stChnMutexInfo[prev].u32DownLine = (pstChnRes)->stChnMutexInfo[cur].u32DownLine;        \
        (pstChnRes)->stChnMutexInfo[prev].u64DownTime = (pstChnRes)->stChnMutexInfo[cur].u64DownTime;        \
        (pstChnRes)->stChnMutexInfo[cur].s8DownFunction = (const MI_U8 *)__FUNCTION__;                       \
        (pstChnRes)->stChnMutexInfo[cur].u32DownLine = line;                                                 \
        MI_SCL_GET_TIME_US((pstChnRes)->stChnMutexInfo[cur].u64DownTime);                                    \
    } while (0)

#define MI_SCL_RECORD_UP(line, pstChnRes, prev, cur)                                                         \
    do                                                                                                   \
    {                                                                                                    \
        (pstChnRes)->stChnMutexInfo[prev].s8UpFunction = (pstChnRes)->stChnMutexInfo[cur].s8UpFunction;  \
        (pstChnRes)->stChnMutexInfo[prev].u32UpLine = (pstChnRes)->stChnMutexInfo[cur].u32UpLine;        \
        (pstChnRes)->stChnMutexInfo[prev].u64UpTime = (pstChnRes)->stChnMutexInfo[cur].u64UpTime;        \
        (pstChnRes)->stChnMutexInfo[cur].s8UpFunction = (const MI_U8 *)__FUNCTION__;                     \
        (pstChnRes)->stChnMutexInfo[cur].u32UpLine = line;                                               \
        MI_SCL_GET_TIME_US((pstChnRes)->stChnMutexInfo[cur].u64UpTime);                                  \
    } while (0)

#define MI_SCL_RECORD_DOWN_WRITE(line, pstChnRes) MI_SCL_RECORD_DOWN(line, pstChnRes, 0, 1)
#define MI_SCL_RECORD_UP_WRITE(line, pstChnRes) MI_SCL_RECORD_UP(line, pstChnRes, 0, 1)
#define MI_SCL_RECORD_DOWN_READ(line, pstChnRes) MI_SCL_RECORD_DOWN(line, pstChnRes, 2, 3)
#define MI_SCL_RECORD_UP_READ(line, pstChnRes) MI_SCL_RECORD_UP(line, pstChnRes, 2, 3)

#define MI_SCL_CHN_DOWN_WRITE(line, pstChnRes)                                          \
    do                                                                                  \
    {                                                                                   \
        CamOsRwsemDownWrite(MI_SCL_CHN_MUTEX((pstChnRes)->devId, (pstChnRes)->chnId));  \
        MI_SCL_RECORD_DOWN_WRITE(line, pstChnRes);                                      \
    } while (0)

#define MI_SCL_CHN_UP_WRITE(line, pstChnRes)                                            \
    do                                                                                  \
    {                                                                                   \
        MI_SCL_RECORD_UP_WRITE(line, pstChnRes);                                        \
        CamOsRwsemUpWrite(MI_SCL_CHN_MUTEX((pstChnRes)->devId, (pstChnRes)->chnId));    \
    } while (0)

#define MI_SCL_CHN_DOWN_READ(line, pstChnRes)                                           \
    do                                                                                  \
    {                                                                                   \
        CamOsRwsemDownRead(MI_SCL_CHN_MUTEX((pstChnRes)->devId, (pstChnRes)->chnId));   \
        MI_SCL_RECORD_DOWN_READ(line, pstChnRes);                                       \
    } while (0)

#define MI_SCL_CHN_UP_READ(line, pstChnRes)                                             \
    do                                                                                  \
    {                                                                                   \
        MI_SCL_RECORD_UP_READ(line, pstChnRes);                                         \
        CamOsRwsemUpRead(MI_SCL_CHN_MUTEX((pstChnRes)->devId, (pstChnRes)->chnId));     \
    } while (0)

#define MI_SYS_GET_FILED_VALUE(value, startbit, bitcnt) (((value) >> (startbit)) & ((1ULL << (bitcnt)) - 1))
#define MI_SYS_SIDEBAND_MSG_TYPE_START_BIT 61
#define MI_SYS_SIDEBAND_MSG_TYPE_BIT_CNT 3
#define MI_SYS_SIDEBAND_MSG_ACK_START_BIT 60
#define MI_SYS_SIDEBAND_MSG_ACK_BIT_CNT 1
#define MI_SYS_SIDEBAND_MSG_TYPE_PREFER_CROP_RECT 1
#define MI_SYS_SIDEBAND_MSG_TYPE_PREFER_ROTATE 2
#define MI_SYS_SIDEBAND_MSG_TYPE_PREFER_ALIGN 3
#define MI_SYS_GET_SIDEBAND_MSG_TYPE(u64SideBandMsg) \
    MI_SYS_GET_FILED_VALUE((u64SideBandMsg), MI_SYS_SIDEBAND_MSG_TYPE_START_BIT, MI_SYS_SIDEBAND_MSG_TYPE_BIT_CNT)
#define MI_SYS_GET_SIDEBAND_MSG_ACK(u64SideBandMsg) \
    MI_SYS_GET_FILED_VALUE((u64SideBandMsg), MI_SYS_SIDEBAND_MSG_ACK_START_BIT, MI_SYS_SIDEBAND_MSG_ACK_BIT_CNT)
#define MI_SYS_SET_SIDEBAND_MSG_ACK(u64SideBandMsg) ((u64SideBandMsg) |= (1ULL << MI_SYS_SIDEBAND_MSG_ACK_START_BIT))
#define MI_SYS_GET_PREFER_CROP_X(u64SideBandMsg) MI_SYS_GET_FILED_VALUE((u64SideBandMsg), 0, 13)
#define MI_SYS_GET_PREFER_CROP_Y(u64SideBandMsg) MI_SYS_GET_FILED_VALUE((u64SideBandMsg), 13, 12)
#define MI_SYS_GET_PREFER_CROP_W(u64SideBandMsg) MI_SYS_GET_FILED_VALUE((u64SideBandMsg), 25, 13)
#define MI_SYS_GET_PREFER_CROP_H(u64SideBandMsg) MI_SYS_GET_FILED_VALUE((u64SideBandMsg), 38, 12)
#define MI_SYS_GET_PREFER_CROP_PIXEL(u64SideBandMsg) MI_SYS_GET_FILED_VALUE((u64SideBandMsg), 50, 8)
#define MI_SYS_GET_PREFER_ALIGN_420H(u64SideBandMsg) MI_SYS_GET_FILED_VALUE((u64SideBandMsg), 0, 8)
#define MI_SYS_GET_PREFER_ALIGN_420W(u64SideBandMsg) MI_SYS_GET_FILED_VALUE((u64SideBandMsg), 8, 8)
#define MI_SYS_GET_PREFER_ALIGN_422H(u64SideBandMsg) MI_SYS_GET_FILED_VALUE((u64SideBandMsg), 16, 8)
#define MI_SYS_GET_PREFER_ALIGN_422W(u64SideBandMsg) MI_SYS_GET_FILED_VALUE((u64SideBandMsg), 24, 8)

#define MI_SCL_ALIGN_UP(x, align) ((((x) + (align) - 1) / (align)) * (align))
#define MI_SCL_ALIGN_DOWN(x, align) ((x) & ~((align) - 1))

#define MI_SCL_GET_PIXEL_ALIGN(line, ePixel, u16Align)                     \
    do                                                                     \
    {                                                                      \
        switch (ePixel)                                                    \
        {                                                                  \
            case E_MI_SYS_PIXEL_FRAME_YUV422_YUYV:                         \
            case E_MI_SYS_PIXEL_FRAME_YUV422_UYVY:                         \
            case E_MI_SYS_PIXEL_FRAME_YUV422_YVYU:                         \
            case E_MI_SYS_PIXEL_FRAME_YUV422_VYUY:                         \
                u16Align = 8;                                              \
                break;                                                     \
            case E_MI_SYS_PIXEL_FRAME_ARGB8888:                            \
            case E_MI_SYS_PIXEL_FRAME_ABGR8888:                            \
            case E_MI_SYS_PIXEL_FRAME_BGRA8888:                            \
                u16Align = 4;                                              \
                break;                                                     \
            case E_MI_SYS_PIXEL_FRAME_YUV_SEMIPLANAR_422:                  \
            case E_MI_SYS_PIXEL_FRAME_YUV_SEMIPLANAR_420:                  \
            case E_MI_SYS_PIXEL_FRAME_YUV_SEMIPLANAR_420_NV21:             \
                u16Align = 16;                                             \
                break;                                                     \
            case E_MI_SYS_PIXEL_FRAME_YUV422_PLANAR:                       \
            case E_MI_SYS_PIXEL_FRAME_YUV420_PLANAR:                       \
                u16Align = 32;                                             \
                break;                                                     \
            default:                                                       \
                DBG_ERR(line, "pixel %d unsupported\n", ePixel);           \
                u16Align = 1;                                              \
                break;                                                     \
        }                                                                  \
    } while (0)

#define MI_SYS_GEN_SIDEBAND_MSG(type, msg) (((MI_U64)(type) << 61) | (MI_U64)(msg))
#define MI_SYS_SIDEBAND_MSG_ACKED ((MI_U64)1 << 60)
#define MI_SCL_SIDEBAND_MSG_ENQUEUE(bEnqueue) (((MI_U64)4 << 61) | ((bEnqueue) ? 1 : 0))
#define MI_SYS_SIDEBAND_MSG_TYPE_TILE_MODE 2

#define MI_SCL_EXEC_FUNC(line, func)                        \
    do                                                      \
    {                                                       \
        if ((func) == TRUE)                                 \
            DBG_INFO(line, "exec function pass\n");         \
        else                                                \
            DBG_ERR(line, "exec function failed\n");        \
    } while (0)

#define MI_SCL_CHN_DOWN_READ_CHECK(line, devId, chnId, ret)                                         \
    do                                                                                              \
    {                                                                                               \
        MI_SCL_IMPL_ChnRes_t *pstChnnInfo;                                                          \
        CamOsRwsemDownRead(MI_SCL_CHN_MUTEX(devId, chnId));                                         \
        if ((chnId) >= MI_SCL_CHN_MAX_NUM || !(pstChnnInfo = g_stSclModRes.stDevRes[devId].pstChnRes[chnId]) \
            || pstChnnInfo->bCreate != TRUE)                                                        \
        {                                                                                           \
            DBG_ERR(line, "dev %d chnid %d, no create \n", devId, chnId);                           \
            CamOsRwsemUpRead(MI_SCL_CHN_MUTEX(devId, chnId));                                       \
            return ret;                                                                             \
        }                                                                                           \
        MI_SCL_RECORD_DOWN_READ(line, pstChnnInfo);                                                 \
    } while (0)

#define MI_SCL_CHN_UP_READ_BY_ID(line, devId, chnId)                                        \
    do                                                                                      \
    {                                                                                       \
        MI_SCL_IMPL_ChnRes_t *pstChnnInfo = g_stSclModRes.stDevRes[devId].pstChnRes[chnId]; \
        MI_SCL_RECORD_UP_READ(line, pstChnnInfo);                                           \
        CamOsRwsemUpRead(MI_SCL_CHN_MUTEX(devId, chnId));                                   \
    } while (0)

#define MI_SCL_PRINTK_LEVEL(eLevel, fmt, args...)               \
    do                                                          \
    {                                                           \
        if ((eLevel) == MI_DBG_ERR)                             \
            CamOsPrintf(KERN_ERR fmt, ##args);                  \
        else if ((eLevel) == MI_DBG_KMSG)                       \
            CamOsPrintf(KERN_DEBUG fmt, ##args);                \
    } while (0)


#define MI_SCL_TIME_DIFF(a, b) (((a) > (b)) ? ((a) - (b)) : ((b) - (a)))

#define MI_SCL_CHECK_POINTER(line, ptr)              \
    do                                               \
    {                                                \
        if (NULL == (ptr))                           \
        {                                            \
            DBG_ERR(line, "null pointer err\n");     \
            return MI_ERR_SCL_NULL_PTR;              \
        }                                            \
    } while (0)


struct proc_dir_entry *MI_DEVICE_GetSelfDir(void);
struct proc_dir_entry *MI_COMMON_RealGetSelfDir(struct proc_dir_entry *proc_dir_entry);

static inline void _MI_SCL_IMPL_TransPixelToString(MI_SYS_PixelFormat_e ePixel, char *sPixel);
static inline MS_S32 _MI_SCL_IMPL_MiSysAllocByDev(MI_SCL_DEV devId, MS_U8 *pu8Name, MS_U32 u32Size, MS_PHYADDR *phyAddr);
static inline MS_S32 _MI_SCL_IMPL_MiSysFreeByDev(MI_SCL_DEV devId, MS_PHYADDR phyAddr);
static inline MS_S32 _MI_SCL_IMPL_MiSysAlloc(MS_U8 *pu8Name, MS_U32 u32Size, MS_PHYADDR *phyAddr);
static MS_S32 _MI_SCL_IMPL_MiSysFree(MS_PHYADDR phyAddr);
static inline MS_S32 _MI_SCL_IMPL_MiSysFlashCache(void *pVirtAddr, MS_U32 u32Size);
static inline void *_MI_SCL_IMPL_MiSysMap(MS_PHYADDR u64PhyAddr, MS_U32 u32Size, MS_BOOL bCache);
static inline void _MI_SCL_IMPL_MiSysUnMap(void *pVirtAddr);
static inline void _MI_SCL_IMPL_DebugWriteFile(MI_U8 *pu8Name, MI_U8 *pu8Buf, MI_U32 u32Len, MI_U32 u32Offset);
static MI_S32 _MI_SCL_IMPL_TransStrideToWidth(MI_U32 u32Stride, MI_SYS_PixelFormat_e ePixel, MI_U32 *pu32Width);
static inline void _MI_SCL_IMPL_WriteInTaskFile(MI_SCL_DEV devId, mi_sys_ChnInputTaskInfo_t *pstInputTask);
static inline void _MI_SCL_IMPL_WriteOutTaskFile(MI_SCL_DEV devId, mi_sys_ChnOutputTaskInfo_t *pstChnTask);
static int _MI_SCL_IMPL_DumpTaskThread(void *param);
static inline void _MI_SCL_IMPL_DebugGetBufCnt(MI_SCL_DEV devId, mi_sys_ChnOutputTaskInfo_t *pstChnTask);
static MI_U16 _MI_SCL_IMPL_ReadFence(MHAL_CMDQ_CmdqInterface_t *cmdinf);
static inline MI_BOOL _MI_SCL_IMPL_CheckFenceDone(MI_U16 u16ReadFence, MI_U16 u16SwFence);
static inline MI_S32 _MI_SCL_IMPL_RequestIrq(MI_U32 u32IrqNum, CamOsIrqHandler pfnIsr, char *szName, void *pUserData);
static MI_S32 _MI_SCL_IMPL_ProtectOutBuffer(MI_SYS_BufInfo_t *pstOutputPortBufInfo, MI_SCL_IMPL_PortDebugInfo_t *pstPortDbgInfo, MI_BOOL bProtect);
static void _MI_SCL_IMPL_Isr(MI_U32 irq, void *data);
static inline MI_BOOL _MI_SCL_IMPL_NeedDropTask(MI_SCL_IMPL_DevRes_t *pstDevRes, MI_SCL_IMPL_ChnRes_t *pstChnRes, mi_sys_ChnOutputTaskInfo_t *pstOutputTask);
static MI_BOOL _MI_SCL_IMPL_CheckCropValid(MI_SYS_WindowRect_t *pstCropRect, MI_SYS_WindowRect_t *pstBuffSize);
static inline MI_S32 _MI_SCL_IMPL_ParseInPutPortSideBandMsg(mi_sys_ChnInputTaskInfo_t *pstInputTask, MI_SCL_IMPL_ChnRes_t *pstChnRes);
static inline MI_S32 _MI_SCL_IMPL_ParseOutPutPortSideBandMsg(MI_SCL_IMPL_DevRes_t *pstDevRes, MI_SCL_IMPL_ChnRes_t *pstChnRes);
static inline MI_S32 _MI_SCL_IMPL_RdmaSwCrop(MI_SYS_WindowRect_t *pstSrcWin, MI_SYS_PixelFormat_e eSrcPixel, MI_SCL_IMPL_InputRes_t *pstSclInputRes, MI_SYS_WindowRect_t *pstOutputCropWin);
static inline MI_BOOL _MI_SCL_IMPL_IsYuv422(MI_SYS_PixelFormat_e ePixelFormat);
static inline MI_S32 _MI_SCL_IMPL_HwIssueWorkAround(MI_SCL_IMPL_ChnRes_t *pstChnRes, MI_SYS_WindowRect_t *pstOutputCrop, MI_SYS_PixelFormat_e ePixel);
static inline MI_S32 MI_SCL_IMPL_GetSclSramSize(MI_SYS_PixelFormat_e ePixelFormat, MI_U16 u16Width, MI_U32 *pu32SramSize);
static MI_S32 MI_SCL_IMPL_FindSclJpegSramMaxSize(MI_SCL_DEV DevId, MI_SCL_PORT PortId);
static mi_sys_TaskPrepareRes_e _MI_SCL_IMPL_OnPreProcessInputTask(MHAL_CMDQ_CmdqInterface_t *pstMHALCMDQ, mi_sys_ChnInputTaskInfo_t *pstInputTask, mi_sys_ChnTaskOutBufConfig_t *pstBufConfig, void *pUsrData);
static mi_sys_TaskPrepareRes_e _MI_SCL_IMPL_OnPrepareOutputTaskMetaInfo(struct MHAL_CMDQ_CmdqInterface_s *pstMHALCMDQ, mi_sys_ChnInputTaskInfo_t *pstInputTask, mi_sys_ChnOutputTaskInfo_t *pstOutputTask, void *pUsrData);
static inline MI_S32 _MI_SCL_IMPL_CalcSwCropYCShift(MI_SYS_WindowRect_t *pstCropRect, MI_SYS_FrameData_t *pstBuffInfo, MI_U32 *pu32YShift, MI_U32 *pu32CShift, MI_U32 *pu32C1Shift);
static inline MI_S32 _MI_SCL_IMPL_TransMISclIdToMhalDmaPort(MI_SCL_HWSclId_e eMISclId, MHalVpeDmaPort_e *peMhalDmaPort);
static inline mi_rgn_ProcessSclId _MI_SCL_IMPL_TransMhalDmaPortToRgnSclId(MHalVpeDmaPort_e eDmaPort);
static inline MI_S32 _MI_SCL_IMPL_GetBindTypeByTask(MI_SYS_FrameData_PhySignalType ePhylayoutType, MI_U32 *pu32BindMode);
static MI_S32 _MI_SCL_IMPL_GetDmaTypeByBindType(MI_U32 u32BindMode, mi_sys_BindChnPort_t *pstBindModeInfo, MI_SYS_RAM_e eBuffRam, MI_U32 u32LowLatenyParam, MI_SYS_FrameData_PhySignalType ePhylayoutType, MHalVpeWDMAType_e *peDmaType);
static inline MI_S32 _MI_SCL_IMPL_OutputAttrConfig(MI_SCL_DEV devId, MI_SCL_IMPL_OutputRes_t *pstOutputPortRes, mi_sys_ChnOutputTaskInfo_t *pstOutputTask);
static inline MI_S32 _MI_SCL_IMPL_GetQpHistogram(MI_SCL_IMPL_ChnRes_t *pstChnRes, MI_SCL_PORT portId);
static inline void _MI_SCL_IMPL_SetProcessHandShakeCfg(MHalVideoBufferInfo_t *pVideoBufIno, MI_SYS_FrameData_t *pstFrameData, u16 u16FrameIdx);
static MI_S32 _MI_SCL_IMPL_Process(MI_SCL_DEV devId, MI_SCL_CHANNEL chnId, MI_SYS_BufInfo_t *pstInputBuffInfo, mi_sys_ChnOutputTaskInfo_t *pstOutputTask);
static mi_sys_TaskStatus_e _MI_SCL_IMPL_EnqueueInputTask(MHAL_CMDQ_CmdqInterface_t *pstMHALCMDQ, mi_sys_ChnInputTaskInfo_t *pstInputTask, mi_sys_ChnOutputTaskInfo_t *pstOutputTask, void *pUsrData);
static MI_S32 _MI_SCL_IMPL_BarrierInputTask(struct MHAL_CMDQ_CmdqInterface_s *pstMHALCMDQ, mi_sys_ChnInputTaskInfo_t *pstInputTask, mi_sys_ChnOutputTaskInfo_t *pstOutputTask, void *pUsrData);
static mi_sys_TaskStatus_e _MI_SCL_IMPL_CheckInputTaskStatus(MHAL_CMDQ_CmdqInterface_t *pstMHALCMDQ, mi_sys_ChnInputTaskInfo_t *pstInputTask, MI_U32 u32MillsecAfterTaskEnqueued, void *pUsrData);
static mi_sys_TaskStatus_e _MI_SCL_IMPL_DequeueInputTask(MHAL_CMDQ_CmdqInterface_t *pstMHALCMDQ, mi_sys_ChnInputTaskInfo_t *pstInputTask, void *pUsrData);
static inline MI_U32 _MI_SCL_IMPL_ResetDevPass(MI_SYS_DRV_HANDLE hDrvHandle, struct MHAL_CMDQ_CmdqInterface_s *pstMHALCMDQ, void *pUsrData);
static mi_sys_TaskStatus_e _MI_SCL_IMPL_CheckOutputTaskStatus(MHAL_CMDQ_CmdqInterface_t *pstMHALCMDQ, mi_sys_ChnOutputTaskInfo_t *pstOutputTask, MI_U32 u32MillsecAfterTaskEnqueued, void *pUsrData);
static mi_sys_TaskStatus_e _MI_SCL_IMPL_DequeueOutputTask(MHAL_CMDQ_CmdqInterface_t *pstMHALCMDQ, mi_sys_ChnOutputTaskInfo_t *pstOutputTask, void *pUsrData);
static MI_BOOL _MI_SCL_IMPL_NeedIndividualWorkThread(MI_SYS_DRV_HANDLE hDrvHandle, MI_U32 *pu32DummySyncRegAddr, void *pUsrData);
static MI_BOOL _MI_SCL_IMPL_RejectCmdq(MI_SYS_DRV_HANDLE hDrvHandle, MI_U32 u32PassId, MI_U32 *pu32CmdqSize, void *pUsrData);
static inline MI_S32 _MI_SCL_IMPL_FreeIrq(MI_U32 u32IrqNum, void *pUserData);
static MI_S32 _MI_SCL_IMPL_OnGetInputPortBindCapability(MI_SYS_DRV_HANDLE hDrvHandle, mi_sys_BindChnPort_t *pstChnCurInputPort, mi_sys_BindChnPort_t *pstChnPeerOutputPort, mi_sys_PortBindCaps_t *pstPortBindCaps, void *pUsrData);
static inline MI_S32 _MI_SCL_IMPL_OnGetOutputPortBindCapability(MI_SYS_DRV_HANDLE hDrvHandle, mi_sys_BindChnPort_t *pstChnCurOutputPort, mi_sys_BindChnPort_t *pstChnPeerInputPort, mi_sys_PortBindCaps_t *pstPortBindCaps, void *pUsrData);
static MI_S32 _MI_SCL_IMPL_OnBindInputPort(MI_SYS_DRV_HANDLE hDrvHandle, mi_sys_BindChnPort_t *pstChnCurInputPort, mi_sys_BindChnPort_t *pstChnPeerOutputPort, mi_sys_BindSetting_t *pstBindSetting, void *pUsrData);
static MI_S32 _MI_SCL_IMPL_OnUnBindInputPort(MI_SYS_DRV_HANDLE hDrvHandle, mi_sys_BindChnPort_t *pstChnCurInputPort, mi_sys_BindChnPort_t *pstChnPeerOutputPort, void *pUsrData);
static MI_S32 _MI_SCL_IMPL_OnBindOutputPort(MI_SYS_DRV_HANDLE hDrvHandle, mi_sys_BindChnPort_t *pstChnCurOutputPort, mi_sys_BindChnPort_t *pstChnPeerInputPort, mi_sys_BindSetting_t *pstBindSetting, void *pUsrData);
static MI_S32 _MI_SCL_IMPL_OnUnBindOutputPort(MI_SYS_DRV_HANDLE hDrvHandle, mi_sys_BindChnPort_t *pstChnCurOutputPort, mi_sys_BindChnPort_t *pstChnPeerInputPort, void *pUsrData);
static MI_U32 _MI_SCL_IMPL_OnGetPassInputPortNum(void);
static MI_U32 _MI_SCL_IMPL_GetPassOutputPortNum(void);
static MI_S32 _MI_SCL_IMPL_ModuleonGetInterBindInputPortPassId(MI_SYS_DRV_HANDLE hDrvHandle, MI_SYS_ChnPort_t *pstChnPort, MI_U32 *u32PassId, MI_U32 *u8PortId, void *pUsrData);
static MI_S32 _MI_SCL_IMPL_ModuleonGetInterBindOutputPortPassId(MI_SYS_DRV_HANDLE hDrvHandle, MI_SYS_ChnPort_t *pstChnPort, MI_U32 *u32PassId, MI_U32 *u8PortId, void *pUsrData);
static MI_S32 _MI_SCL_IMPL_ConfigSramBuf(MI_SYS_DRV_HANDLE hDrvHandle, MI_U32 u32DevId, MI_BOOL *pbNeedSram, MI_U32 *pu32SramSize, MI_BOOL *pUsePreDevBuf);
static inline MI_BOOL _MI_SCL_IMPL_AllowPreemptionSram(MI_SYS_DRV_HANDLE hDrvHandle, MI_U32 u32DevId);
static MI_BOOL _MI_SCL_IMPL_AllowMoveableSram(MI_SYS_DRV_HANDLE hDrvHandle, MI_U32 u32DevId);
static MI_S32 _MI_SCL_IMPL_OnDumpDevAttr(MI_SYS_DEBUG_HANDLE_t handle, MI_U32 u32DevId, void *pUsrData);
static MI_S32 _MI_SCL_IMPL_OnDumpChannelAttr(MI_SYS_DEBUG_HANDLE_t handle, MI_U32 u32DevId, void *pUsrData);
static MI_S32 _MI_SCL_IMPL_OnDumpInputPortAttr(MI_SYS_DEBUG_HANDLE_t handle, MI_U32 u32DevId, void *pUsrData);
static MI_S32 _MI_SCL_IMPL_OnDumpOutPortAttr(MI_SYS_DEBUG_HANDLE_t handle, MI_U32 u32DevId, void *pUsrData);
static MI_S32 _MI_SCL_IMPL_OnHelp(MI_SYS_DEBUG_HANDLE_t handle, MI_U32 u32DevId, void *pUsrData);
static MI_S32 _MI_SCL_IMPL_DebugMutexInfo(MI_SYS_DEBUG_HANDLE_t handle, MI_U32 u32DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData);
static MI_S32 _MI_SCL_IMPL_DebugSetPreCop(MI_SYS_DEBUG_HANDLE_t handle, MI_U32 u32DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData);
static MI_S32 _MI_SCL_IMPL_DebugStopChnl(MI_SYS_DEBUG_HANDLE_t handle, MI_U32 u32DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData);
static MI_S32 _MI_SCL_IMPL_DumpTaskFile(MI_SYS_DEBUG_HANDLE_t handle, MI_U32 u32DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData);
static inline MI_S32 _MI_SCL_IMPL_SetInitAtom(MI_SYS_DEBUG_HANDLE_t handle, MI_U32 u32DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData);
static MI_S32 _MI_SCL_IMPL_DebugSetPortMirrorFlip(MI_SYS_DEBUG_HANDLE_t handle, MI_U32 u32DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData);
static MI_S32 _MI_SCL_IMPL_DebugClearBuf(MI_SYS_DEBUG_HANDLE_t handle, MI_U32 u32DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData);
static MI_S32 _MI_SCL_IMPL_DebugGenOutPattern(MI_SYS_DEBUG_HANDLE_t handle, MI_U32 u32DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData);
static MI_S32 _MI_SCL_IMPL_DebugLv(MI_SYS_DEBUG_HANDLE_t handle, MI_U32 u32DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData);
static MI_S32 _MI_SCL_IMPL_DebugEnablePort(MI_SYS_DEBUG_HANDLE_t handle, MI_U32 u32DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData);
static MI_S32 _MI_SCL_IMPL_DebugSetProtectPort(MI_SYS_DEBUG_HANDLE_t handle, MI_U32 u32DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData);
static MI_S32 _MI_SCL_IMPL_ProcClearBindQ(MI_SYS_DEBUG_HANDLE_t handle, MI_U32 u32DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData);
static MI_S32 _MI_SCL_IMPL_ProcSetFpsThreshold(MI_SYS_DEBUG_HANDLE_t handle, MI_U32 u32DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData);
static MI_S32 _MI_SCL_IMPL_ProcSetPtsThreshold(MI_SYS_DEBUG_HANDLE_t handle, MI_U32 u32DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData);
static MI_S32 _MI_SCL_IMPL_DebugIrqMode(MI_SYS_DEBUG_HANDLE_t handle, MI_U32 u32DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData);
static MI_S32 _MI_SCL_IMPL_DebugResetDev(MI_SYS_DEBUG_HANDLE_t handle, MI_U32 u32DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData);
MI_S32 MI_SCL_IMPL_EarlyInitDevParam(char *cmd, char (*Param)[128]);
static inline MI_S32 _MI_SCL_IMPL_TransDevIdToSclSrcSelect(MI_SCL_DEV devId, MI_U32 *pU32SrcSelect);
static inline MI_S32 _MI_SCL_IMPL_RequestEnableIrq(MI_SCL_IMPL_DevRes_t *pstDevRes, MI_SCL_IMPL_SourceSelect_e eSrcSelect);
static inline MI_S32 _MI_SCL_IMPL_DisableFreeIrq(MI_SCL_IMPL_DevRes_t *pstDevRes, MI_SCL_IMPL_SourceSelect_e eSrcSelect);
static MI_S32 _MI_SCL_IMPL_ChnAttachScl(MI_SCL_IMPL_ChnRes_t *pstChnRes, MI_SCL_IMPL_SourceSelect_e eSrcSelect);
static inline MI_S32 _MI_SCL_IMPL_ChnDetachScl(MI_SCL_IMPL_ChnRes_t *pstChnRes);

static MI_SCL_IMPL_ModuleRes_t g_stSclModRes;
static CamOsMemCache_t g_internalCachep;

CamOsRwsem_t g_stChnnRwMutex[MI_SCL_DEV_MAX_NUM * MI_SCL_CHN_MAX_NUM];

static CAM_OS_LIST_HEAD(gDumpTaskList);

static int g_threadPriority = 98;
module_param(g_threadPriority, int, 0644);
MODULE_PARM_DESC(g_threadPriority, "set SCL work thread priority");

static int g_HwIssueReadMorePoint = 64;
module_param(g_HwIssueReadMorePoint, int, 0644);
MODULE_PARM_DESC(g_HwIssueReadMorePoint, "set SCL insize read more than points");

static bool g_bUseHwReset = false;
module_param(g_bUseHwReset, bool, 0644);
MODULE_PARM_DESC(g_bUseHwReset, "set SCL default hw reset 0:not use, 1:use");

static int u32CMDQ_SIZE = 0x16400;
module_param(u32CMDQ_SIZE, int, 0644);
MODULE_PARM_DESC(u32CMDQ_SIZE, "SCL use cmdq size");

static inline void _MI_SCL_IMPL_TransPixelToString(MI_SYS_PixelFormat_e ePixel, char *sPixel)
{
    switch (ePixel)
    {
        case E_MI_SYS_PIXEL_FRAME_YUV422_YUYV:
            strcpy(sPixel, "YUV422YUYV");
            break;
        case E_MI_SYS_PIXEL_FRAME_YUV422_UYVY:
            strcpy(sPixel, "YUV422UYVY");
            break;
        case E_MI_SYS_PIXEL_FRAME_YUV422_YVYU:
            strcpy(sPixel, "YUV422YVYU");
            break;
        case E_MI_SYS_PIXEL_FRAME_YUV422_VYUY:
            strcpy(sPixel, "YUV422VYUY");
            break;
        case E_MI_SYS_PIXEL_FRAME_ARGB8888:
            strcpy(sPixel, "ARGB8888");
            break;
        case E_MI_SYS_PIXEL_FRAME_ABGR8888:
            strcpy(sPixel, "ABGR8888");
            break;
        case E_MI_SYS_PIXEL_FRAME_BGRA8888:
            strcpy(sPixel, "BGRA8888");
            break;
        case E_MI_SYS_PIXEL_FRAME_RGB565:
            strcpy(sPixel, "RGB565");
            break;
        case E_MI_SYS_PIXEL_FRAME_ARGB1555:
            strcpy(sPixel, "ARGB1555");
            break;
        case E_MI_SYS_PIXEL_FRAME_ARGB4444:
            strcpy(sPixel, "ARGB4444");
            break;
        case E_MI_SYS_PIXEL_FRAME_I2:
            strcpy(sPixel, "I2");
            break;
        case E_MI_SYS_PIXEL_FRAME_I4:
            strcpy(sPixel, "I4");
            break;
        case E_MI_SYS_PIXEL_FRAME_I8:
            strcpy(sPixel, "I8");
            break;
        case E_MI_SYS_PIXEL_FRAME_YUV_SEMIPLANAR_422:
            strcpy(sPixel, "YUV422SP");
            break;
        case E_MI_SYS_PIXEL_FRAME_YUV_SEMIPLANAR_420:
            strcpy(sPixel, "YUV420SP");
            break;
        case E_MI_SYS_PIXEL_FRAME_YUV_SEMIPLANAR_420_NV21:
            strcpy(sPixel, "NV21");
            break;
        case E_MI_SYS_PIXEL_FRAME_YUV_TILE_420:
            strcpy(sPixel, "TILE420");
            break;
        case E_MI_SYS_PIXEL_FRAME_YUV422_PLANAR:
            strcpy(sPixel, "YUV422P");
            break;
        case E_MI_SYS_PIXEL_FRAME_YUV420_PLANAR:
            strcpy(sPixel, "YUV420P");
            break;
        case E_MI_SYS_PIXEL_FRAME_FBC_420:
            strcpy(sPixel, "FBC420");
            break;
        case E_MI_SYS_PIXEL_FRAME_FORMAT_MAX:
            strcpy(sPixel, "MAX");
            break;
        default:
            strcpy(sPixel, "ERR");
            break;
    }
}

static inline MS_S32 _MI_SCL_IMPL_MiSysAllocByDev(MI_SCL_DEV devId, MS_U8 *pu8Name, MS_U32 u32Size, MS_PHYADDR *phyAddr)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_SCL_IMPL_DevRes_t *pstDevRes = &g_stSclModRes.stDevRes[devId];

    MI_SYS_BUG_ON(291, NULL == phyAddr);

    if (pstDevRes->bCreate == FALSE)
    {
        DBG_ERR(295, "Dev %d, not Create cannot alloc \n");
        return -1;
    }

    s32Ret = mi_sys_PrivateDevChnHeapAlloc(pstDevRes->hMiDev, 0, NULL, pu8Name, u32Size, phyAddr, FALSE);

    if (pstDevRes->stDevDbgAttr.bProtectBuff == TRUE && !strcmp(pu8Name, pstDevRes->stDevDbgAttr.s8ProtectBuffName))
    {
        MS_PHYADDR phyprotect = *phyAddr;

        mi_sys_SetMiuProtect(0, 3, pstDevRes->stDevDbgAttr.s8IPClientId, (phyprotect + 0x1FFF) & ~0x1FFF,
                             (phyprotect + u32Size) & ~0x1FFF, TRUE);
        pstDevRes->stDevDbgAttr.u32ProtectBuffSize = u32Size;
        pstDevRes->stDevDbgAttr.phyProtectBuff = phyprotect;
    }

    return s32Ret;
}

static inline MS_S32 _MI_SCL_IMPL_MiSysFreeByDev(MI_SCL_DEV devId, MS_PHYADDR phyAddr)
{
    MS_S32 s32Ret = MI_SUCCESS;
    MI_SCL_IMPL_DevRes_t *pstDevRes = &g_stSclModRes.stDevRes[devId];

    if (pstDevRes->bCreate == FALSE)
    {
        DBG_ERR(333, "Dev %d, not Create cannot alloc \n");
        return -1;
    }

    if (pstDevRes->stDevDbgAttr.bProtectBuff == TRUE && phyAddr == pstDevRes->stDevDbgAttr.phyProtectBuff)
    {
        mi_sys_SetMiuProtect(0, 3, pstDevRes->stDevDbgAttr.s8IPClientId, (phyAddr + 0x1FFF) & ~0x1FFF,
                             (phyAddr + pstDevRes->stDevDbgAttr.u32ProtectBuffSize) & ~0x1FFF, FALSE);
    }

    s32Ret = mi_sys_PrivateDevChnHeapFree(pstDevRes->hMiDev, 0, phyAddr);

    return s32Ret;
}

static inline MS_S32 _MI_SCL_IMPL_MiSysAlloc(MS_U8 *pu8Name, MS_U32 u32Size, MS_PHYADDR *phyAddr)
{
    MI_S32 s32Ret = MI_SUCCESS;

    MI_SYS_BUG_ON(359, NULL == phyAddr);

    s32Ret = mi_sys_MMA_Alloc((MI_U8 *)"mma_heap_name0", pu8Name ? (MI_U8 *)"scl-mhal" : NULL, u32Size, phyAddr);

    return s32Ret;
}

static MS_S32 _MI_SCL_IMPL_MiSysFree(MS_PHYADDR phyAddr)
{
    MS_S32 s32Ret = MI_SUCCESS;

    s32Ret = mi_sys_MMA_Free(phyAddr);

    return s32Ret;
}

static inline MS_S32 _MI_SCL_IMPL_MiSysFlashCache(void *pVirtAddr, MS_U32 u32Size)
{
    MI_SYS_BUG_ON(384, NULL == pVirtAddr);

    return mi_sys_VFlushInvCache(pVirtAddr, u32Size);
}

static inline void *_MI_SCL_IMPL_MiSysMap(MS_PHYADDR u64PhyAddr, MS_U32 u32Size, MS_BOOL bCache)
{
    return mi_sys_Vmap(u64PhyAddr, u32Size, bCache);
}

static inline void _MI_SCL_IMPL_MiSysUnMap(void *pVirtAddr)
{
    MI_SYS_BUG_ON(396, NULL == pVirtAddr);

    mi_sys_UnVmap(pVirtAddr);
}

static inline void _MI_SCL_IMPL_DebugWriteFile(MI_U8 *pu8Name, MI_U8 *pu8Buf, MI_U32 u32Len, MI_U32 u32Offset)
{
    struct file *fp = NULL;
    mm_segment_t fs;
    struct inode *inode = NULL;

    fp = filp_open((char *)pu8Name, O_RDWR | O_CREAT, 0777);
    if (IS_ERR(fp))
    {
        DBG_ERR(412, "Open %s Faild  PTR_ERR_fp=%ld\n", pu8Name, PTR_ERR(fp));
        return;
    }

    inode = file_inode(fp);
    u32Offset = inode->i_size;

    fs = get_fs();
    set_fs(KERNEL_DS);
    fp->f_op->llseek(fp, u32Offset, SEEK_SET);

    if (vfs_write(fp, (char *)pu8Buf, u32Len, &fp->f_pos) != u32Len)
    {
        DBG_ERR(425, "fwrite %s failed\n", pu8Name);
    }
    else
    {
        DBG_WRN(429, "dump file(%s) v1 ok ..............[len:%d], offset %d\n", pu8Name, u32Len, u32Offset);
    }

    set_fs(fs);
    filp_close(fp, NULL);
}

static MI_S32 _MI_SCL_IMPL_TransStrideToWidth(MI_U32 u32Stride, MI_SYS_PixelFormat_e ePixel, MI_U32 *pu32Width)
{
    MI_U8 u8BytePerPixel = 0;
    MI_S32 s32Ret = MI_SUCCESS;

    switch (ePixel)
    {
        case E_MI_SYS_PIXEL_FRAME_YUV422_YUYV:
        case E_MI_SYS_PIXEL_FRAME_YUV422_UYVY:
        case E_MI_SYS_PIXEL_FRAME_YUV422_YVYU:
        case E_MI_SYS_PIXEL_FRAME_YUV422_VYUY:
            u8BytePerPixel = 2;
            break;
        case E_MI_SYS_PIXEL_FRAME_YUV_SEMIPLANAR_422:
        case E_MI_SYS_PIXEL_FRAME_YUV_SEMIPLANAR_420:
        case E_MI_SYS_PIXEL_FRAME_YUV_SEMIPLANAR_420_NV21:
        case E_MI_SYS_PIXEL_FRAME_YUV422_PLANAR:
        case E_MI_SYS_PIXEL_FRAME_YUV420_PLANAR:
            u8BytePerPixel = 1;
            break;
        case E_MI_SYS_PIXEL_FRAME_ARGB8888:
        case E_MI_SYS_PIXEL_FRAME_ABGR8888:
        case E_MI_SYS_PIXEL_FRAME_BGRA8888:
            u8BytePerPixel = 4;
            break;
        default:
            DBG_ERR(459, "pixel %d no support\n", ePixel);
            s32Ret = MI_ERR_SCL_ILLEGAL_PARAM;
            break;
    }

    *pu32Width = u32Stride / u8BytePerPixel;

    return s32Ret;
}

static inline void _MI_SCL_IMPL_WriteInTaskFile(MI_SCL_DEV devId, mi_sys_ChnInputTaskInfo_t *pstInputTask)
{
    MI_U8 u8PortId = 0;
    MI_U64 u64Ts = 0;
    MI_U32 u32BuffSize = 0;
    MI_U32 u32Stride = 0;
    MI_U16 u16Height = 0;
    MI_SYS_PixelFormat_e ePixel = E_MI_SYS_PIXEL_FRAME_FORMAT_MAX;
    MI_S32 s32Ret = MI_SUCCESS;
    MI_U8 u8BufferNum = 0, i = 0;
    MI_SYS_BufInfo_t *pstInputBufInfo = NULL;
    MI_PHY phyBuffer[4];
    MI_SCL_IMPL_ModuleRes_t *pstModeRes = &g_stSclModRes;
    MI_SCL_IMPL_DevRes_t *pstDevRest = &pstModeRes->stDevRes[devId];
    MI_SCL_IMPL_ChnRes_t *pstChnnInfo = pstModeRes->stDevRes[pstDevRest->devId].pstChnRes[pstInputTask->u32ChnId];
    MI_SCL_IMPL_ChnDbgInfo_t *pstChnDebugInfo = &pstChnnInfo->stChnDbgInfo;

    MI_SCL_GET_TIME_US(u64Ts);

    pstInputBufInfo = pstInputTask->pastInputPortBufInfo[u8PortId];
    if (pstInputBufInfo == NULL)
    {
        DBG_KMSG(487, "chn%d input0 buffer info %p \n", pstInputTask->u32ChnId, pstInputTask->pastInputPortBufInfo[0]);
        goto EXIT;
    }

    if (pstInputBufInfo->eBufType == E_MI_SYS_BUFDATA_FRAME)
    {
        MI_SYS_FrameData_t *pstFrameData = &pstInputBufInfo->stFrameData;

        u32BuffSize = pstFrameData->u32BufSize;
        u32Stride = pstFrameData->u32Stride[0];
        u16Height = pstFrameData->u16Height;
        ePixel = pstFrameData->ePixelFormat;
        phyBuffer[0] = pstFrameData->phyAddr[0];
        u8BufferNum = 1;
    }
    else if (pstInputBufInfo->eBufType == E_MI_SYS_BUFDATA_MULTIPLANE)
    {
        MI_SYS_FrameDataSubPlane_t *pstSubPlaneFrameData = &pstInputBufInfo->stFrameDataMultiPlane.stSubPlanes[0];

        u32BuffSize = pstSubPlaneFrameData->u32BufSize;
        u32Stride = pstSubPlaneFrameData->u16Stride[0];
        u16Height = pstSubPlaneFrameData->u16Height;
        ePixel = pstSubPlaneFrameData->ePixelFormat;
        u8BufferNum = pstInputBufInfo->stFrameDataMultiPlane.u8SubPlaneNum;
        for (i = 0; i < u8BufferNum; i++)
        {
            phyBuffer[i] = pstInputBufInfo->stFrameDataMultiPlane.stSubPlanes[i].phyAddr[0];
        }
    }
    else
    {
        DBG_ERR(518, "buffer type %d not support \n", pstInputBufInfo->eBufType);
        goto EXIT;
    }

    for (i = 0; i < u8BufferNum; i++)
    {
        MI_SCL_IMPL_DumpTaskList_t *pstDumpTaskList = CamOsMemAlloc(sizeof(MI_SCL_IMPL_DumpTaskList_t));

        if (pstDumpTaskList == NULL)
        {
            DBG_ERR(527, "alloc tasklist fail \n");
            break;
        }

        sprintf((char *)pstDumpTaskList->FileName, "%s/scl_chn%dinport%dPlane%d_%dx%d_pixel%d_fence%d_%llu.yuv",
                pstChnDebugInfo->s8DumpFilePath, pstInputTask->u32ChnId, u8PortId, i, u32Stride, u16Height, ePixel,
                pstInputTask->u16TaskFence, u64Ts);
        pstDumpTaskList->u32BufSize = u32BuffSize;
        pstDumpTaskList->devId = devId;
        s32Ret = _MI_SCL_IMPL_MiSysAllocByDev(devId, (MS_U8 *)"mi_scl_dumptaskbuffer", u32BuffSize, &pstDumpTaskList->phyBuffAddr);
        if (s32Ret != MI_SUCCESS)
        {
            DBG_ERR(542, "alloc taskfile mempory fail \n");
            CamOsMemRelease(pstDumpTaskList);
            break;
        }
        mi_sys_MemcpyPa(pstDumpTaskList->phyBuffAddr, phyBuffer[i], u32BuffSize);

        CamOsTsemDown(&pstModeRes->stDumpTask_semlock);
        CAM_OS_LIST_ADD_TAIL(&pstDumpTaskList->stDumpTaskList, &gDumpTaskList);
        CamOsTsemUp(&pstModeRes->stDumpTask_semlock);
    }

EXIT:
    pstChnDebugInfo->u16DumpTaskFileNum--;
}

static inline void _MI_SCL_IMPL_WriteOutTaskFile(MI_SCL_DEV devId, mi_sys_ChnOutputTaskInfo_t *pstChnTask)
{
    MI_U8 u8PortId = 0;
    MI_BOOL bDump = FALSE;
    MI_U64 u64Ts = 0;
    MI_S32 s32Ret = MI_SUCCESS;
    MI_SCL_IMPL_ModuleRes_t *pstModeRes = &g_stSclModRes;
    MI_SCL_IMPL_DevRes_t *pstDevRest = &pstModeRes->stDevRes[devId];
    MI_SCL_IMPL_ChnRes_t *pstChnnInfo = pstModeRes->stDevRes[pstDevRest->devId].pstChnRes[pstChnTask->u32ChnId];
    MI_SCL_IMPL_ChnDbgInfo_t *pstChnDebugInfo = &pstChnnInfo->stChnDbgInfo;

    MI_SCL_GET_TIME_US(u64Ts);

    for (u8PortId = 0; u8PortId < MI_SCL_OUTPUT_PORT_MAX_NUM; u8PortId++)
    {
        if (pstChnTask->pastOutputPortBufInfo[u8PortId] != NULL
            && pstChnTask->pastOutputPortBufInfo[u8PortId]->stFrameData.phyAddr[0] != 0
            && (pstChnTask->pastOutputPortBufInfo[u8PortId]->stFrameData.ePhylayoutType == NORMAL_FRAME_DATA
                || (pstChnTask->pastOutputPortBufInfo[u8PortId]->stFrameData.ePhylayoutType == RINGBUF_FRAME_DATA
                    && pstChnTask->phyRamAddr == (MI_PHY)-1)))
        {
            MI_U32 u32BuffSize = pstChnTask->pastOutputPortBufInfo[u8PortId]->stFrameData.u32BufSize;
            MI_U32 u32Stride = pstChnTask->pastOutputPortBufInfo[u8PortId]->stFrameData.u32Stride[0];
            MI_U16 u16Height = pstChnTask->pastOutputPortBufInfo[u8PortId]->stFrameData.u16Height, u16RealHeiht = 0;
            MI_SYS_PixelFormat_e ePixel = pstChnTask->pastOutputPortBufInfo[u8PortId]->stFrameData.ePixelFormat;
            MI_SCL_IMPL_PortDebugInfo_t *pstOutputPortDebugInfo = &pstChnnInfo->stOutputPortRes[u8PortId].stPortDebugInfo;

            if (pstChnTask->pastOutputPortBufInfo[u8PortId]->stFrameData.ePhylayoutType == RINGBUF_FRAME_DATA)
            {
                u16RealHeiht = pstChnTask->pastOutputPortBufInfo[u8PortId]->stFrameData.u16RingBufRealTotalHeight;
            }
            else
            {
                u16RealHeiht = u16Height;
            }

            if ((pstChnDebugInfo->bOnlyDumpResChange == FALSE
                 || pstOutputPortDebugInfo->u16DumpLastW != pstChnTask->pastOutputPortBufInfo[u8PortId]->stFrameData.u16Width
                 || pstOutputPortDebugInfo->u16DumpLastH != u16RealHeiht)
                && (pstChnDebugInfo->bDumpPort == 0x7fffffff || pstChnDebugInfo->bDumpPort == u8PortId))
            {
                MI_SCL_IMPL_DumpTaskList_t *pstDumpTaskList = CamOsMemAlloc(sizeof(MI_SCL_IMPL_DumpTaskList_t));

                pstOutputPortDebugInfo->u16DumpLastW = pstChnTask->pastOutputPortBufInfo[u8PortId]->stFrameData.u16Width;
                pstOutputPortDebugInfo->u16DumpLastH = u16RealHeiht;
                if (pstDumpTaskList == NULL)
                {
                    DBG_ERR(612, "alloc tasklist fail \n");
                    return;
                }

                sprintf((char *)pstDumpTaskList->FileName, "%s/scl_chn%doutport%d_%dx%d_pixel%d_fence%d_%llu.yuv",
                        pstChnDebugInfo->s8DumpFilePath, pstChnTask->u32ChnId, u8PortId, u32Stride, u16Height, ePixel,
                        pstChnTask->u16TaskFence, u64Ts);
                pstDumpTaskList->u32BufSize = u32BuffSize;
                pstDumpTaskList->devId = devId;
                s32Ret = _MI_SCL_IMPL_MiSysAllocByDev(devId, (MS_U8 *)"mi_scl_dumptaskbuffer", u32BuffSize, &pstDumpTaskList->phyBuffAddr);
                if (s32Ret != MI_SUCCESS)
                {
                    DBG_ERR(631, "alloc taskfile mempory fail \n");
                    CamOsMemRelease(pstDumpTaskList);
                    return;
                }
                mi_sys_MemcpyPa(pstDumpTaskList->phyBuffAddr, pstChnTask->pastOutputPortBufInfo[u8PortId]->stFrameData.phyAddr[0],
                                u32BuffSize);

                CamOsTsemDown(&pstModeRes->stDumpTask_semlock);
                CAM_OS_LIST_ADD_TAIL(&pstDumpTaskList->stDumpTaskList, &gDumpTaskList);
                CamOsTsemUp(&pstModeRes->stDumpTask_semlock);
                bDump = TRUE;
            }
        }
    }

    if (bDump == TRUE)
    {
        pstChnDebugInfo->u16DumpTaskFileNum--;
    }

    if (pstChnDebugInfo->u16DumpTaskFileNum == 0)
    {
        pstChnDebugInfo->bOnlyDumpResChange = FALSE;
        pstChnDebugInfo->bDumpPort = 0x7fffffff;
    }
}

static int _MI_SCL_IMPL_DumpTaskThread(void *param)
{
    struct CamOsListHead_t *pos = NULL;
    struct CamOsListHead_t *n = NULL;
    MI_SCL_IMPL_ModuleRes_t *pstModuAttr = &g_stSclModRes;

    while (CAM_OS_OK != CamOsThreadShouldStop())
    {
        if (!CAM_OS_LIST_EMPTY(&gDumpTaskList))
        {
            CAM_OS_LIST_FOR_EACH_SAFE(pos, n, &gDumpTaskList)
            {
                MI_SCL_IMPL_DumpTaskList_t *pstDumpTaskList = CAM_OS_LIST_ENTRY(pos, MI_SCL_IMPL_DumpTaskList_t, stDumpTaskList);
                MI_U8 *pBuffer = (MI_U8 *)_MI_SCL_IMPL_MiSysMap(pstDumpTaskList->phyBuffAddr, pstDumpTaskList->u32BufSize, FALSE);

                _MI_SCL_IMPL_DebugWriteFile(pstDumpTaskList->FileName, pBuffer, pstDumpTaskList->u32BufSize, 0);
                _MI_SCL_IMPL_MiSysUnMap(pBuffer);

                CamOsTsemDown(&pstModuAttr->stDumpTask_semlock);
                CAM_OS_LIST_DEL(pos);
                CamOsTsemUp(&pstModuAttr->stDumpTask_semlock);

                _MI_SCL_IMPL_MiSysFreeByDev(pstDumpTaskList->devId, pstDumpTaskList->phyBuffAddr);
                CamOsMemRelease(pstDumpTaskList);
            }
        }
        CamOsMsSleep(100);
    }

    if (!CAM_OS_LIST_EMPTY(&gDumpTaskList))
    {
        CAM_OS_LIST_FOR_EACH_SAFE(pos, n, &gDumpTaskList)
        {
            MI_SCL_IMPL_DumpTaskList_t *pstDumpTaskList = CAM_OS_LIST_ENTRY(pos, MI_SCL_IMPL_DumpTaskList_t, stDumpTaskList);

            CAM_OS_LIST_DEL(pos);
            _MI_SCL_IMPL_MiSysFreeByDev(pstDumpTaskList->devId, pstDumpTaskList->phyBuffAddr);
            CamOsMemRelease(pstDumpTaskList);
        }
    }

    return 0;
}

static inline void _MI_SCL_IMPL_DebugGetBufCnt(MI_SCL_DEV devId, mi_sys_ChnOutputTaskInfo_t *pstChnTask)
{
    MI_U8 u8PortId = 0;
    MI_U64 u64PtsInterVal = 0;
    MI_SCL_IMPL_ChnRes_t *pstChnInfo = g_stSclModRes.stDevRes[devId].pstChnRes[pstChnTask->u32ChnId];

    for (u8PortId = 0; u8PortId < MI_SCL_OUTPUT_PORT_MAX_NUM; u8PortId++)
    {
        if (pstChnTask->pastOutputPortBufInfo[u8PortId] != NULL)
        {
            MI_SCL_IMPL_PortDebugInfo_t *pstPortDebugInfo = &pstChnInfo->stOutputPortRes[u8PortId].stPortDebugInfo;

            pstPortDebugInfo->u64FinishOutputBufferCnt++;
            if (pstPortDebugInfo->u64FinishOutputBufferCnt == 1)
            {
                mi_sys_RecodeTimeStamp(720, "scl_FirstFrameDone");
            }
            pstPortDebugInfo->u32FrameCntpers++;
            MI_SCL_GET_TIME_US(pstPortDebugInfo->u64DoneFramePts);
            if (CamOsJiffiesDiff(pstPortDebugInfo->u64PerFramePts, pstPortDebugInfo->u64DoneFramePts) > 1000000)
            {
                u64PtsInterVal = pstPortDebugInfo->u64DoneFramePts - pstPortDebugInfo->u64PerFramePts;
                pstPortDebugInfo->u64PerFramePts = pstPortDebugInfo->u64DoneFramePts;
                pstPortDebugInfo->u8PortFps = (pstPortDebugInfo->u32FrameCntpers * 1000000) / u64PtsInterVal;
                pstPortDebugInfo->u8FloatFps =
                    ((pstPortDebugInfo->u32FrameCntpers * 1000000 - pstPortDebugInfo->u8PortFps * u64PtsInterVal) * 100) / u64PtsInterVal;
                pstPortDebugInfo->u32FrameCntpers = 0;
                if ((pstPortDebugInfo->u8PortFps * 1000 + pstPortDebugInfo->u8FloatFps)
                    < (pstPortDebugInfo->u8FpsTh * 1000 + pstPortDebugInfo->u16FpsFloatTh))
                {
                    DBG_WRN(742, "chn%d, port %d, current fps %5d.%02d < threshold %5d.%02d\n", pstChnTask->u32ChnId, u8PortId,
                            pstPortDebugInfo->u8PortFps, pstPortDebugInfo->u8FloatFps, pstPortDebugInfo->u8FpsTh,
                            pstPortDebugInfo->u16FpsFloatTh);
                }
            }
        }
    }
}

static MI_U16 _MI_SCL_IMPL_ReadFence(MHAL_CMDQ_CmdqInterface_t *cmdinf)
{
    MI_U16 u16Value = 0;

    cmdinf->MHAL_CMDQ_ReadDummyRegCmdq(cmdinf, &u16Value);

    return u16Value;
}

static inline MI_BOOL _MI_SCL_IMPL_CheckFenceDone(MI_U16 u16ReadFence, MI_U16 u16SwFence)
{
    if (u16ReadFence >= u16SwFence)
    {
        return ((u16ReadFence - u16SwFence) < 0x8000) ? TRUE : FALSE;
    }
    else
    {
        return ((0x10000 - u16SwFence + u16ReadFence) < 0x8000) ? TRUE : FALSE;
    }
}

static inline MI_S32 _MI_SCL_IMPL_RequestIrq(MI_U32 u32IrqNum, CamOsIrqHandler pfnIsr, char *szName, void *pUserData)
{
    int ret = 0;

    ret = CamOsIrqRequest(u32IrqNum, pfnIsr, szName, pUserData);

    return ret;
}

static MI_S32 _MI_SCL_IMPL_ProtectOutBuffer(MI_SYS_BufInfo_t *pstOutputPortBufInfo, MI_SCL_IMPL_PortDebugInfo_t *pstPortDbgInfo,
                                            MI_BOOL bProtect)
{
    if (pstPortDbgInfo->bProtectBuff && pstOutputPortBufInfo)
    {
        char *pu8ProtectId = pstPortDbgInfo->sIPClientId;
        MI_PHY phyStartAddr = mi_sys_Miu2Cpu_BusAddr(pstOutputPortBufInfo->stFrameData.phyAddr[0]);
        MI_U32 u32Size = pstOutputPortBufInfo->stFrameData.u32BufSize;

        mi_sys_SetMiuProtect(0, 3, pu8ProtectId, (phyStartAddr + 0x1FFF) & ~0x1FFF, (phyStartAddr + u32Size) & ~0x1FFF, bProtect);
    }

    if (bProtect == FALSE)
    {
        pstPortDbgInfo->bProtectBuff = pstPortDbgInfo->bProcSetProtect;
    }

    return MI_SUCCESS;
}

static void _MI_SCL_IMPL_Isr(MI_U32 irq, void *data)
{
    MI_SCL_IMPL_IsrAttr_t *pstSclIsrAttr = (MI_SCL_IMPL_IsrAttr_t *)data;
    MI_SCL_IMPL_DevRes_t *pstDevRes = &g_stSclModRes.stDevRes[pstSclIsrAttr->devId];
    MHalVpeIrqStatus_e eIrqStatus = E_MHAL_SCL_IRQ_NONE;
    MI_U8 u8NodeId = 0;
    MI_U8 i = 0;

    eIrqStatus = MHalVpeSclCheckIrq(&pstSclIsrAttr->stMhalIrqCfg);
    pstSclIsrAttr->eSclIrqStatus = eIrqStatus;
    if (eIrqStatus == E_MHAL_SCL_IRQ_NONE)
    {
        return;
    }

    MHalVpeSclClearIrq(pstSclIsrAttr->stMhalIrqCfg.enIrqMode);

    if (eIrqStatus & E_MHAL_SCL_IRQ_VSYNC)
    {
        pstSclIsrAttr->u32VsyncCnt++;
        if (pstSclIsrAttr->u32VsyncCnt == 1)
        {
            mi_sys_RecodeTimeStamp(826, "E_MHAL_SCL_IRQ_VSYNC");
        }
    }

    for (i = 0; i < MI_SCL_OUTPUT_PORT_MAX_NUM; i++)
    {
        if (eIrqStatus & (E_MHAL_SCL_IRQ_MATCHLINE_0 << i))
        {
            pstSclIsrAttr->u32LowLatencyIsrCnt[i]++;
            mi_sys_GetCurPts(&pstSclIsrAttr->u64FrameDoneTime);
            mi_sys_NotifyWakeupISREvent(pstDevRes->hMiDev, 0);
        }
    }

    if ((eIrqStatus & E_MHAL_SCL_IRQ_FRAMEDROP) || eIrqStatus == (E_MHAL_SCL_IRQ_VSYNC | E_MHAL_SCL_IRQ_FRAMEDONE))
    {
        if (pstDevRes->pstCmdQInf)
        {
            for (u8NodeId = 0; u8NodeId < MI_SCL_DROP_FENCE_NUM; u8NodeId++)
            {
                if (pstDevRes->stSclDropFence[u8NodeId].bStatus == FALSE)
                {
                    pstDevRes->stSclDropFence[u8NodeId].u16DropFence = _MI_SCL_IMPL_ReadFence(pstDevRes->pstCmdQInf);
                    pstDevRes->stSclDropFence[u8NodeId].bStatus = TRUE;
                    break;
                }
            }
        }
        pstSclIsrAttr->u32FrameDropCnt++;
    }

    if (eIrqStatus & (E_MHAL_SCL_IRQ_FRAMEDONE | E_MHAL_SCL_IRQ_FRAMEDROP))
    {
        pstSclIsrAttr->u32FrameDoneCnt++;
        MI_SCL_GET_TIME_US(pstSclIsrAttr->u64FrameDoneTime);
        MI_SCL_DBG_PRINTK(pstDevRes->stDevDbgAttr.u32Dbglev & MI_SCL_DEV_DBG_IRQ_DONE, 864, "dev%d scl donecnt %d status %d time %llu\n",
                          pstSclIsrAttr->u32FrameDoneCnt, eIrqStatus, pstSclIsrAttr->u64FrameDoneTime);
        mi_sys_GetCurPts(&pstSclIsrAttr->u64FrameDoneTime);
        mi_sys_NotifyWakeupISREvent(pstDevRes->hMiDev, 0);
    }
}

static inline MI_BOOL _MI_SCL_IMPL_NeedDropTask(MI_SCL_IMPL_DevRes_t *pstDevRes, MI_SCL_IMPL_ChnRes_t *pstChnRes,
                                                mi_sys_ChnOutputTaskInfo_t *pstOutputTask)
{
    MI_U32 u8PortId = 0;
    MI_BOOL bNeedDrop = FALSE;
    MI_SCL_IMPL_IsrAttr_t *pstSclIsrAttr = &g_stSclModRes.stSclIsrAttr[pstChnRes->eSrcSelect];

    if (pstDevRes->pstCmdQInf)
    {
        MI_U8 u8NodeId = 0;
        MI_U16 u16TaskFence = pstOutputTask->u16TaskFence;

        for (u8NodeId = 0; u8NodeId < MI_SCL_DROP_FENCE_NUM; u8NodeId++)
        {
            if (pstDevRes->stSclDropFence[u8NodeId].bStatus == TRUE)
            {
                if (u16TaskFence == pstDevRes->stSclDropFence[u8NodeId].u16DropFence
                    || u16TaskFence == pstDevRes->stSclDropFence[u8NodeId].u16DropFence + 1)
                {
                    bNeedDrop = TRUE;
                    pstDevRes->stSclDropFence[u8NodeId].bStatus = FALSE;
                }
                else if (u16TaskFence > pstDevRes->stSclDropFence[u8NodeId].u16DropFence)
                {
                    DBG_WRN(898, "Scl DROP Fence %d missed, maybe picture is bad \n", pstDevRes->stSclDropFence[u8NodeId].u16DropFence);
                    pstDevRes->stSclDropFence[u8NodeId].bStatus = FALSE;
                    pstDevRes->stSclDropFence[u8NodeId].u16DropFence = 0;
                }
            }
        }
    }
    else
    {
        if ((pstSclIsrAttr->eSclIrqStatus & E_MHAL_SCL_IRQ_FRAMEDROP)
            || pstSclIsrAttr->eSclIrqStatus == (E_MHAL_SCL_IRQ_VSYNC | E_MHAL_SCL_IRQ_FRAMEDONE))
        {
            bNeedDrop = TRUE;
        }
    }

    for (u8PortId = 0; u8PortId < MI_SCL_OUTPUT_PORT_MAX_NUM; u8PortId++)
    {
        if (pstOutputTask->pastOutputPortBufInfo[u8PortId] && pstOutputTask->pastOutputPortBufInfo[u8PortId]->bDrop == TRUE)
        {
            bNeedDrop = TRUE;
        }
    }

    return bNeedDrop;
}

static MI_BOOL _MI_SCL_IMPL_CheckCropValid(MI_SYS_WindowRect_t *pstCropRect, MI_SYS_WindowRect_t *pstBuffSize)
{
    MI_S32 s32Ret = MI_SUCCESS;

    if (pstCropRect->u16Width == 0 || pstCropRect->u16Height == 0)
    {
        pstCropRect->u16X = 0;
        pstCropRect->u16Y = 0;
        pstCropRect->u16Width = pstBuffSize->u16Width;
        pstCropRect->u16Height = pstBuffSize->u16Height;
    }

    if (pstCropRect->u16X + pstCropRect->u16Width > pstBuffSize->u16Width)
    {
        DBG_WRN(945, "Crop x %d, width %d > src width %d \n", pstCropRect->u16X, pstCropRect->u16Width, pstBuffSize->u16Width);
        pstCropRect->u16X = 0;
        pstCropRect->u16Width = pstBuffSize->u16Width;
        s32Ret = MI_ERR_SCL_ILLEGAL_PARAM;
    }

    if (pstCropRect->u16Y + pstCropRect->u16Height > pstBuffSize->u16Height)
    {
        DBG_WRN(956, "Crop y %d, height %d > src height %d \n", pstCropRect->u16Y, pstCropRect->u16Height, pstBuffSize->u16Height);
        pstCropRect->u16Y = 0;
        pstCropRect->u16Height = pstBuffSize->u16Height;
        s32Ret = MI_ERR_SCL_ILLEGAL_PARAM;
    }

    return s32Ret;
}

static inline MI_S32 _MI_SCL_IMPL_ParseInPutPortSideBandMsg(mi_sys_ChnInputTaskInfo_t *pstInputTask, MI_SCL_IMPL_ChnRes_t *pstChnRes)
{
    MI_U8 u8PortId = 0;
    MI_U64 *pu64SideBandMsg = NULL;
    MI_U64 u64SideBandMsgType = 0;

    MI_SYS_BUG_ON(974, !pstInputTask);

    for (u8PortId = 0; u8PortId < MI_SCL_INPUT_PORT_MAX_NUM; u8PortId++)
    {
        MI_SCL_IMPL_InputRes_t *pstInputPortRes = &pstChnRes->stInputPortRes[u8PortId];

        if (pstInputTask->pastInputPortBufInfo[u8PortId] == NULL)
        {
            continue;
        }

        pu64SideBandMsg = &pstInputTask->pastInputPortBufInfo[u8PortId]->u64SidebandMsg;
        u64SideBandMsgType = MI_SYS_GET_SIDEBAND_MSG_TYPE(*pu64SideBandMsg);
        if (u64SideBandMsgType == MI_SYS_SIDEBAND_MSG_TYPE_PREFER_CROP_RECT)
        {
            pstChnRes->stChnZoomCropWin.u16X = MI_SYS_GET_PREFER_CROP_X(*pu64SideBandMsg);
            pstChnRes->stChnZoomCropWin.u16Y = MI_SYS_GET_PREFER_CROP_Y(*pu64SideBandMsg);
            pstChnRes->stChnZoomCropWin.u16Width = MI_SYS_GET_PREFER_CROP_W(*pu64SideBandMsg);
            pstChnRes->stChnZoomCropWin.u16Height = MI_SYS_GET_PREFER_CROP_H(*pu64SideBandMsg);
            pstInputPortRes->eInputPixel = MI_SYS_GET_PREFER_CROP_PIXEL(*pu64SideBandMsg);
            if (pstChnRes->eSrcSelect == E_MI_SCL_SRC_FROM_RDMA0 || pstChnRes->eSrcSelect == E_MI_SCL_SRC_FROM_RDMA1
                || pstChnRes->eSrcSelect == E_MI_SCL_SRC_FROM_RDMA_ROT)
            {
                pstInputPortRes->bSetInputCrop = TRUE;
                pstInputPortRes->stInputRect = pstChnRes->stChnZoomCropWin;
                pstInputPortRes->stOrgInputRect = pstInputPortRes->stInputRect;
            }
            MI_SYS_SET_SIDEBAND_MSG_ACK(*pu64SideBandMsg);
        }
    }

    return MI_SUCCESS;
}

static inline MI_S32 _MI_SCL_IMPL_ParseOutPutPortSideBandMsg(MI_SCL_IMPL_DevRes_t *pstDevRes, MI_SCL_IMPL_ChnRes_t *pstChnRes)
{
    MI_SCL_PORT portId = 0;
    MI_U64 u64SideBandMsg = 0;
    MI_U64 u64SideBandMsgType = 0;
    MI_SCL_IMPL_ChnDbgInfo_t *pstChnDbgInfo = &pstChnRes->stChnDbgInfo;

    for (portId = 0; portId < MI_SCL_OUTPUT_PORT_MAX_NUM; portId++)
    {
        MI_SCL_IMPL_OutputRes_t *pstSclPortRes = &pstChnRes->stOutputPortRes[portId];

        if (pstSclPortRes->bEnable != TRUE)
        {
            continue;
        }

        mi_sys_GetOutputPortSidebandMsg(pstDevRes->hMiDev, pstChnRes->chnId, 0, portId, &u64SideBandMsg);
        u64SideBandMsgType = MI_SYS_GET_SIDEBAND_MSG_TYPE(u64SideBandMsg);
        MI_SCL_DBG_PRINTK(pstChnDbgInfo->u32Dbglev & MI_SCL_CHN_DBG_SIDEBAND, 1041, "Dev %d PassPortId %d sidebandmsg %llx, type %llx \n",
                          pstDevRes->devId, portId, u64SideBandMsg, u64SideBandMsgType);

        if (u64SideBandMsgType == MI_SYS_SIDEBAND_MSG_TYPE_PREFER_ALIGN)
        {
            MI_U8 u8Yuv420Walign = 0, u8Yuv420Halign = 0, u8Yuv422Walign = 0, u8Yuv422Halign = 0;
            MI_U8 u8WidthAlignt = 1, u8HeightAlignt = 1;
            MI_SYS_FrameBufExtraConfig_t stFrameBufAlignCfg;

            memset(&stFrameBufAlignCfg, 0, sizeof(MI_SYS_FrameBufExtraConfig_t));
            MI_SYS_BUG_ON(1051, MI_SYS_GET_SIDEBAND_MSG_TYPE(u64SideBandMsg) != MI_SYS_SIDEBAND_MSG_TYPE_PREFER_ALIGN);

            u8Yuv422Walign = MI_SYS_GET_PREFER_ALIGN_422W(u64SideBandMsg);
            u8Yuv422Halign = MI_SYS_GET_PREFER_ALIGN_422H(u64SideBandMsg);
            u8Yuv420Walign = MI_SYS_GET_PREFER_ALIGN_420W(u64SideBandMsg);
            u8Yuv420Halign = MI_SYS_GET_PREFER_ALIGN_420H(u64SideBandMsg);
            u8Yuv422Walign = u8Yuv422Walign ? u8Yuv422Walign : 1;
            u8Yuv422Halign = u8Yuv422Halign ? u8Yuv422Halign : 1;
            u8Yuv420Walign = u8Yuv420Walign ? u8Yuv420Walign : 1;
            u8Yuv420Halign = u8Yuv420Halign ? u8Yuv420Halign : 1;
            MI_SCL_DBG_PRINTK(pstChnDbgInfo->u32Dbglev & MI_SCL_CHN_DBG_SIDEBAND, 1058,
                              "port pixel%d 420W/H align(%dx%d), 422W/H align(%dx%d)\n", pstSclPortRes->stOutPutParam.ePixelFormat,
                              u8Yuv420Walign, u8Yuv420Halign, u8Yuv422Walign, u8Yuv422Halign);

            if (pstSclPortRes->stOutPutParam.ePixelFormat == E_MI_SYS_PIXEL_FRAME_YUV_SEMIPLANAR_420)
            {
                u8WidthAlignt = u8Yuv420Walign;
                u8HeightAlignt = u8Yuv420Halign;
            }
            else if (pstSclPortRes->stOutPutParam.ePixelFormat == E_MI_SYS_PIXEL_FRAME_YUV422_YUYV)
            {
                u8WidthAlignt = u8Yuv422Walign;
                u8HeightAlignt = u8Yuv422Halign;
            }

            if (pstSclPortRes->stOutPutParam.stSCLOutputSize.u16Width % u8WidthAlignt
                || pstSclPortRes->stOutPutParam.stSCLOutputSize.u16Height % u8HeightAlignt)
            {
                pstSclPortRes->stOutPutParam.stSCLOutputSize.u16Width =
                    MI_SCL_ALIGN_UP(pstSclPortRes->stOutPutParam.stSCLOutputSize.u16Width, u8WidthAlignt);
                pstSclPortRes->stOutPutParam.stSCLOutputSize.u16Height =
                    MI_SCL_ALIGN_UP(pstSclPortRes->stOutPutParam.stSCLOutputSize.u16Height, u8HeightAlignt);
            }

            stFrameBufAlignCfg.u16BufHAlignment = u8WidthAlignt;
            stFrameBufAlignCfg.u16BufVAlignment = u8HeightAlignt;
            stFrameBufAlignCfg.u16BufChromaAlignment = 1;
            stFrameBufAlignCfg.bClearPadding = FALSE;
            mi_sys_SetOutputPortBufExtConf(pstDevRes->hMiDev, pstChnRes->chnId, 0, portId, &stFrameBufAlignCfg);
            MI_SYS_SET_SIDEBAND_MSG_ACK(u64SideBandMsg);
            pstSclPortRes->bEnableTileMode = FALSE;
        }
        else if (u64SideBandMsgType == MI_SYS_SIDEBAND_MSG_TYPE_PREFER_ROTATE
                 && pstSclPortRes->stBindModeInfo.eModId == E_MI_MODULE_ID_DISP
                 && pstSclPortRes->stOutPutParam.ePixelFormat == E_MI_SYS_PIXEL_FRAME_YUV_SEMIPLANAR_420)
        {
            MI_SYS_FrameBufExtraConfig_t stFrameBufAlignCfg;

            memset(&stFrameBufAlignCfg, 0, sizeof(MI_SYS_FrameBufExtraConfig_t));
            if (pstSclPortRes->eHWSclId != E_MI_SCL_HWSCL5 || pstChnRes->eSrcSelect == E_MI_SCL_SRC_FROM_RDMA_ROT)
            {
                DBG_ERR(1108, "chn%d port %d, scl %d, source %d not support tile mode, cannot use disp rot \n", pstChnRes->chnId,
                        portId, pstSclPortRes->eHWSclId, pstChnRes->eSrcSelect);
                pstSclPortRes->bEnableTileMode = FALSE;
            }
            else
            {
                stFrameBufAlignCfg.u16BufHAlignment = 128;
                stFrameBufAlignCfg.u16BufVAlignment = 64;
                stFrameBufAlignCfg.u16BufChromaAlignment = 64;
                mi_sys_SetOutputPortBufExtConf(pstDevRes->hMiDev, pstChnRes->chnId, 0, portId, &stFrameBufAlignCfg);
                pstSclPortRes->bEnableTileMode = TRUE;
            }
        }
        else
        {
            pstSclPortRes->bEnableTileMode = FALSE;
        }
    }

    return MI_SUCCESS;
}

static inline MI_S32 _MI_SCL_IMPL_RdmaSwCrop(MI_SYS_WindowRect_t *pstSrcWin, MI_SYS_PixelFormat_e eSrcPixel,
                                             MI_SCL_IMPL_InputRes_t *pstSclInputRes, MI_SYS_WindowRect_t *pstOutputCropWin)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_SYS_WindowRect_t stSwCropWin;
    MI_U16 u16InputWAlign = 0;
    MI_SYS_WindowRect_t *pstOrgInputRect = &pstSclInputRes->stOrgInputRect;

    stSwCropWin = *pstOrgInputRect;
    MI_SCL_GET_PIXEL_ALIGN(1139, eSrcPixel, u16InputWAlign);

    stSwCropWin.u16X = MI_SCL_ALIGN_DOWN(pstOrgInputRect->u16X, u16InputWAlign);
    stSwCropWin.u16Y = MI_SCL_ALIGN_DOWN(pstOrgInputRect->u16Y, 2);
    stSwCropWin.u16Width = MI_SCL_ALIGN_UP(pstOrgInputRect->u16X + pstOrgInputRect->u16Width - stSwCropWin.u16X, u16InputWAlign);
    stSwCropWin.u16Height = MI_SCL_ALIGN_UP(pstOrgInputRect->u16Y + pstOrgInputRect->u16Height - stSwCropWin.u16Y, 2);
    s32Ret = _MI_SCL_IMPL_CheckCropValid(&stSwCropWin, pstSrcWin);

    pstOutputCropWin->u16X = MI_SCL_ALIGN_DOWN(pstOrgInputRect->u16X - stSwCropWin.u16X, 2);
    pstOutputCropWin->u16Y = MI_SCL_ALIGN_DOWN(pstOrgInputRect->u16Y - stSwCropWin.u16Y, 2);
    pstOutputCropWin->u16Width = MI_SCL_ALIGN_UP(pstOrgInputRect->u16Width, 2);
    pstOutputCropWin->u16Height = MI_SCL_ALIGN_UP(pstOrgInputRect->u16Height, 2);

    DBG_INFO(1154, "orginput crop rect(%d,%d,%d,%d), input crop(%d,%d,%d,%d), output crop(%d,%d,%d,%d) \n", pstOrgInputRect->u16X,
             pstOrgInputRect->u16Y, pstOrgInputRect->u16Width, pstOrgInputRect->u16Height, stSwCropWin.u16X, stSwCropWin.u16Y,
             stSwCropWin.u16Width, stSwCropWin.u16Height, pstOutputCropWin->u16X, pstOutputCropWin->u16Y, pstOutputCropWin->u16Width,
             pstOutputCropWin->u16Height);

    pstSclInputRes->stInputRect = stSwCropWin;

    return s32Ret;
}

static inline MI_BOOL _MI_SCL_IMPL_IsYuv422(MI_SYS_PixelFormat_e ePixelFormat)
{
    MI_BOOL isYuv422 = FALSE;

    switch (ePixelFormat)
    {
        case E_MI_SYS_PIXEL_FRAME_YUV_SEMIPLANAR_422:
        case E_MI_SYS_PIXEL_FRAME_YUV_SEMIPLANAR_420:
        case E_MI_SYS_PIXEL_FRAME_YUV_SEMIPLANAR_420_NV21:
        case E_MI_SYS_PIXEL_FRAME_YUV_TILE_420:
        case E_MI_SYS_PIXEL_FRAME_YUV422_PLANAR:
            isYuv422 = FALSE;
            break;
        default:
            isYuv422 = TRUE;
            break;
    }

    return isYuv422;
}

static inline MI_S32 _MI_SCL_IMPL_HwIssueWorkAround(MI_SCL_IMPL_ChnRes_t *pstChnRes, MI_SYS_WindowRect_t *pstOutputCrop, MI_SYS_PixelFormat_e ePixel)
{
    MI_U8 u8PortId = 0;
    MI_U16 u16InputWAlign = 0;
    MI_SCL_IMPL_InputRes_t *pstInputPortRes = &pstChnRes->stInputPortRes[0];

    MI_SCL_GET_PIXEL_ALIGN(1189, ePixel, u16InputWAlign);

    for (u8PortId = 0; u8PortId < MI_SCL_OUTPUT_PORT_MAX_NUM; u8PortId++)
    {
        MI_SCL_IMPL_OutputRes_t *pstOutputPortRes = &pstChnRes->stOutputPortRes[u8PortId];

        if (pstOutputPortRes->bEnable == TRUE)
        {
            if ((pstOutputCrop->u16Width < pstOutputPortRes->stOrigOutPutParam.stSCLOutputSize.u16Width
                 || pstOutputCrop->u16Height < pstOutputPortRes->stOrigOutPutParam.stSCLOutputSize.u16Height)
                && (pstInputPortRes->stInputRect.u16Width - (pstOutputCrop->u16X + pstOutputCrop->u16Width)) < g_HwIssueReadMorePoint)
            {
                MI_U16 u16WorkAroudSclInputW = 0;

                DBG_INFO(1204, "Timing issue chn %d port %d input crop(%d,%d,%d,%d), portcrop(%d,%d,%d,%d), output(%d,%d) \n",
                         pstChnRes->chnId, u8PortId, pstInputPortRes->stInputRect.u16X, pstInputPortRes->stInputRect.u16Y,
                         pstInputPortRes->stInputRect.u16Width, pstInputPortRes->stInputRect.u16Height, pstOutputCrop->u16X,
                         pstOutputCrop->u16Y, pstOutputCrop->u16Width, pstOutputCrop->u16Height,
                         pstOutputPortRes->stOrigOutPutParam.stSCLOutputSize.u16Width,
                         pstOutputPortRes->stOrigOutPutParam.stSCLOutputSize.u16Height);
                u16WorkAroudSclInputW = pstOutputCrop->u16X + pstOutputCrop->u16Width + g_HwIssueReadMorePoint;
                pstInputPortRes->stInputRect.u16Width = MI_SCL_ALIGN_UP(u16WorkAroudSclInputW, u16InputWAlign);
                DBG_INFO(1221, "chn %d Timing Issue change inputrect width %d \n", pstChnRes->chnId, pstInputPortRes->stInputRect.u16Width);
            }
        }
    }

    return MI_SUCCESS;
}

static inline MI_S32 MI_SCL_IMPL_GetSclSramSize(MI_SYS_PixelFormat_e ePixelFormat, MI_U16 u16Width, MI_U32 *pu32SramSize)
{
    MI_BOOL bIsYUV422 = _MI_SCL_IMPL_IsYuv422(ePixelFormat);
    MI_U8 u8BytePerPixel = bIsYUV422 ? 2 : 1;
    MI_U16 u16Stride = u8BytePerPixel * u16Width;

    if (bIsYUV422 == TRUE)
    {
        *pu32SramSize = u16Stride * 16;
    }
    else
    {
        *pu32SramSize = (u16Stride * 96) / 2;
    }

    return MI_SUCCESS;
}

static MI_S32 MI_SCL_IMPL_FindSclJpegSramMaxSize(MI_SCL_DEV DevId, MI_SCL_PORT PortId)
{
    MI_SCL_IMPL_DevRes_t *pstDevRes = &g_stSclModRes.stDevRes[DevId];
    MI_SCL_CHANNEL chnId = 0;

    for (chnId = 0; chnId < MI_SCL_CHN_MAX_NUM; chnId++)
    {
        if (pstDevRes->pstChnRes[chnId] != NULL && pstDevRes->pstChnRes[chnId]->bCreate == TRUE)
        {
            MI_SCL_IMPL_OutputRes_t *pstPortRes = &pstDevRes->pstChnRes[chnId]->stOutputPortRes[PortId];

            if (pstPortRes->bEnable == TRUE && pstPortRes->stBindSetting.u32BindMode == E_MI_SYS_BIND_TYPE_REALTIME)
            {
                MI_U32 u32SramSize = 0;

                MI_SCL_IMPL_GetSclSramSize(pstPortRes->stOrigOutPutParam.ePixelFormat,
                                           pstPortRes->stOrigOutPutParam.stSCLOutputSize.u16Width, &u32SramSize);
                if (u32SramSize > pstDevRes->u32MaxSclSramSize[pstPortRes->u8SclId])
                {
                    pstDevRes->u32MaxSclSramSize[pstPortRes->u8SclId] = u32SramSize;
                }
            }
        }
    }

    return MI_SUCCESS;
}

static inline MI_S32 _MI_SCL_IMPL_CheckRotOutput(MI_SCL_IMPL_ChnRes_t *pstChnRes, MI_SCL_IMPL_OutputRes_t *pstOutputPortRes)
{
    MI_SYS_WindowRect_t *pstInputRect = &pstChnRes->stInputPortRes[0].stInputRect;
    MI_SYS_WindowSize_t *pstOutputSize = &pstOutputPortRes->stOutPutParam.stSCLOutputSize;
    MI_U16 u16Width = MI_SCL_ALIGN_UP(pstInputRect->u16Width, 2);
    MI_U16 u16Height = MI_SCL_ALIGN_UP(pstInputRect->u16Height, 2);

    if (pstChnRes->stSclChnParam.eRot == E_MI_SYS_ROTATE_90 || pstChnRes->stSclChnParam.eRot == E_MI_SYS_ROTATE_270)
    {
        swap(u16Width, u16Height);
    }

    if (pstOutputSize->u16Width != u16Width || pstOutputSize->u16Height != u16Height)
    {
        DBG_ERR(1348, "dev%d, select src %d, not support scaling, rot after WxH(%d,%d), output size(%d, %d)\n", pstChnRes->devId,
                pstChnRes->eSrcSelect, u16Width, u16Height, pstOutputSize->u16Width, pstOutputSize->u16Height);
        return MI_ERR_SCL_ILLEGAL_PARAM;
    }

    return MI_SUCCESS;
}

static mi_sys_TaskPrepareRes_e _MI_SCL_IMPL_OnPreProcessInputTask(MHAL_CMDQ_CmdqInterface_t *pstMHALCMDQ, mi_sys_ChnInputTaskInfo_t *pstInputTask, mi_sys_ChnTaskOutBufConfig_t *pstBufConfig, void *pUsrData)
{
    MI_S32 u32AtomTask;
    MI_BOOL bNeedBuff = FALSE;
    MI_SCL_PORT portId;
    MI_U32 u32BufferWidth = 0;
    mi_sys_TaskPrepareRes_e ePrePareTaskStatus;
    MI_SYS_FrameData_t *pstInputTaskFrameData;
    MI_SCL_IMPL_DevRes_t *pstDevRes = (MI_SCL_IMPL_DevRes_t *)pUsrData;
    MI_SCL_IMPL_ChnRes_t *pstChnRes;
    MI_SCL_IMPL_ChnDbgInfo_t *pstChnDebugInfo;
    MI_SCL_IMPL_InputRes_t *pstInputPortRes;
    MI_SCL_IMPL_IsrAttr_t *pstSclIsrAttr;
    MI_SYS_WindowRect_t stInputBuffWin = {0};
    MI_SYS_WindowRect_t stOutputCropWin = {0};
    MI_U16 u16strideAlign = 0;
    MI_U16 u16InputWAlign;
    MI_SYS_WindowRect_t stContentCropWindow;

    MI_SYS_BUG_ON(1306, !pstBufConfig);
    MI_SYS_BUG_ON(1307, !pstInputTask);
    if (!pUsrData)
    {
        DBG_ERR(1308, "null pointer err\n");
        return MI_ERR_SCL_NULL_PTR;
    }
    MI_SCL_DBG_PRINTK(pstDevRes->stDevDbgAttr.u32Dbglev & MI_SCL_DEV_DBG_FLOW, 1310, "flow \n");
    if (pstDevRes->devId >= MI_SCL_DEV_MAX_NUM || pstInputTask->u32ChnId >= MI_SCL_CHN_MAX_NUM)
    {
        DBG_ERR(1314, "devid %d Max devid %d,chnid %d Max chnid %d, no support \n", pstDevRes->devId, MI_SCL_DEV_MAX_NUM,
                pstInputTask->u32ChnId, MI_SCL_CHN_MAX_NUM);
        return E_MI_SYS_TASK_PREPARE_DROP;
    }

    MI_SCL_CHN_DOWN_READ_CHECK(1319, pstDevRes->devId, pstInputTask->u32ChnId, E_MI_SYS_TASK_PREPARE_DROP);

    pstChnRes = g_stSclModRes.stDevRes[pstDevRes->devId].pstChnRes[pstInputTask->u32ChnId];
    pstSclIsrAttr = &g_stSclModRes.stSclIsrAttr[pstChnRes->eSrcSelect];
    pstChnDebugInfo = &pstChnRes->stChnDbgInfo;
    pstInputPortRes = &pstChnRes->stInputPortRes[0];
    pstChnDebugInfo->stPrePareFuncDbg.u64Cnt++;
    MI_SCL_GET_TIME_US(pstChnDebugInfo->stPrePareFuncDbg.u64EnterTime);

    if (pstInputTask->pastInputPortBufInfo[0]->eBufType != E_MI_SYS_BUFDATA_FRAME)
    {
        DBG_ERR(1346, "Dev %d, chn %d buffer type %d no support \n", pstDevRes->devId, pstInputTask->u32ChnId,
                pstInputTask->pastInputPortBufInfo[0]->eBufType);
        goto DROP_TASK;
    }

    pstInputTaskFrameData = &pstInputTask->pastInputPortBufInfo[0]->stFrameData;
    stInputBuffWin.u16Width = pstInputTaskFrameData->u16Width;
    stInputBuffWin.u16Height = pstInputTaskFrameData->u16Height;
    stContentCropWindow = pstInputTaskFrameData->stContentCropWindow;
    pstInputPortRes->u32InputBuffStride = pstInputTaskFrameData->u32Stride[0];
    pstInputPortRes->eInputPixel = pstInputTaskFrameData->ePixelFormat;
    pstInputPortRes->eCompressMode = pstInputTaskFrameData->eCompressMode;
    pstInputPortRes->ePhylayoutType = pstInputTaskFrameData->ePhylayoutType;

    if (pstChnRes->eSrcSelect == E_MI_SCL_SRC_FROM_RDMA0 || pstChnRes->eSrcSelect == E_MI_SCL_SRC_FROM_RDMA1
        || pstChnRes->eSrcSelect == E_MI_SCL_SRC_FROM_RDMA_ROT)
    {
        _MI_SCL_IMPL_TransStrideToWidth(pstInputPortRes->u32InputBuffStride, pstInputPortRes->eInputPixel, &u32BufferWidth);
        switch (pstInputPortRes->eInputPixel)
        {
            case E_MI_SYS_PIXEL_FRAME_YUV422_YUYV:
            case E_MI_SYS_PIXEL_FRAME_YUV422_UYVY:
            case E_MI_SYS_PIXEL_FRAME_YUV422_YVYU:
            case E_MI_SYS_PIXEL_FRAME_YUV422_VYUY:
                u16InputWAlign = 8;
                break;
            case E_MI_SYS_PIXEL_FRAME_YUV_SEMIPLANAR_422:
            case E_MI_SYS_PIXEL_FRAME_YUV_SEMIPLANAR_420:
            case E_MI_SYS_PIXEL_FRAME_YUV_SEMIPLANAR_420_NV21:
                u16InputWAlign = 16;
                break;
            case E_MI_SYS_PIXEL_FRAME_YUV422_PLANAR:
            case E_MI_SYS_PIXEL_FRAME_YUV420_PLANAR:
                u16InputWAlign = 32;
                break;
            case E_MI_SYS_PIXEL_FRAME_ARGB8888:
            case E_MI_SYS_PIXEL_FRAME_ABGR8888:
            case E_MI_SYS_PIXEL_FRAME_BGRA8888:
                u16InputWAlign = 4;
                break;
            default:
                DBG_ERR(1357, "pixel %d unsupported\n", pstInputPortRes->eInputPixel);
                u16InputWAlign = 1;
                break;
        }
        u16strideAlign = (pstInputPortRes->eInputPixel == E_MI_SYS_PIXEL_FRAME_YUV422_PLANAR
                          || pstInputPortRes->eInputPixel == E_MI_SYS_PIXEL_FRAME_YUV420_PLANAR) ? 32 : 16;
        stInputBuffWin.u16Width = u32BufferWidth & ~(u16InputWAlign - 1);
    }

    if (pstInputTask->u32MaxValidInputPortNum != 1 || !pstInputTask->pastInputPortBufInfo[0] || pstChnRes->bStart != TRUE)
    {
        MI_SCL_DBG_PRINTK(pstChnDebugInfo->u32Dbglev & MI_SCL_CHN_DBG_LOOP, 1366, "maxinputnum %d, inputbufinfo %p, status %d \n",
                          pstInputTask->u32MaxValidInputPortNum, pstInputTask->pastInputPortBufInfo[0], pstChnRes->bStart);
        goto DROP_TASK;
    }

    if (pstChnDebugInfo->bClearBindQ == TRUE)
    {
        MI_SCL_DBG_PRINTK(pstChnDebugInfo->u32Dbglev & MI_SCL_CHN_DBG_LOOP, 1375, "bClearBindQ %d Drop input\n", pstChnDebugInfo->bClearBindQ);
        goto DROP_TASK;
    }

    u32AtomTask = CamOsAtomicRead(&pstChnRes->stAtomTask);
    if (u32AtomTask > pstDevRes->u8InitAtomValue)
    {
        MI_SCL_DBG_PRINTK(pstChnDebugInfo->u32Dbglev & MI_SCL_CHN_DBG_LOOP, 1386, "u32AtomTask = %d, Init %d, rewind\n", u32AtomTask,
                          pstDevRes->u8InitAtomValue);
        ePrePareTaskStatus = E_MI_SYS_TASK_PREPARE_BUSY;
        goto EXIT;
    }

    if ((pstChnRes->eSrcSelect == E_MI_SCL_SRC_FROM_RDMA0 || pstChnRes->eSrcSelect == E_MI_SCL_SRC_FROM_RDMA1
         || pstChnRes->eSrcSelect == E_MI_SCL_SRC_FROM_RDMA_ROT)
        && (pstInputPortRes->u32InputBuffStride % u16strideAlign))
    {
        MI_SYS_FrameBufExtraConfig_t stFrameBufExtConfig;

        stFrameBufExtConfig.u16BufHAlignment = u16strideAlign;
        stFrameBufExtConfig.u16BufVAlignment = 2;
        stFrameBufExtConfig.u16BufChromaAlignment = 1;
        stFrameBufExtConfig.bClearPadding = FALSE;
        mi_sys_SetInputPortBufExtConf(pstDevRes->hMiDev, pstInputTask->u32ChnId, 0, 0, &stFrameBufExtConfig);
        DBG_WRN(1403, "input pixel %d, not align %d, set align \n", pstInputPortRes->eInputPixel, u16strideAlign);
        goto DROP_TASK;
    }

    if (!(pstInputPortRes->eInputPixel == E_MI_SYS_PIXEL_FRAME_YUV422_YUYV
          || pstInputPortRes->eInputPixel == E_MI_SYS_PIXEL_FRAME_YUV422_UYVY
          || pstInputPortRes->eInputPixel == E_MI_SYS_PIXEL_FRAME_YUV_SEMIPLANAR_420
          || pstInputPortRes->eInputPixel == E_MI_SYS_PIXEL_FRAME_YUV_SEMIPLANAR_422
          || pstInputPortRes->eInputPixel == E_MI_SYS_PIXEL_FRAME_YUV422_PLANAR
          || pstInputPortRes->eInputPixel == E_MI_SYS_PIXEL_FRAME_YUV420_PLANAR
          || pstInputPortRes->eInputPixel == E_MI_SYS_PIXEL_FRAME_ARGB8888
          || pstInputPortRes->eInputPixel == E_MI_SYS_PIXEL_FRAME_ABGR8888
          || pstInputPortRes->eInputPixel == E_MI_SYS_PIXEL_FRAME_BGRA8888
          || (pstChnRes->eSrcSelect != E_MI_SCL_SRC_FROM_RDMA_ROT
              && (pstInputPortRes->eInputPixel == E_MI_SYS_PIXEL_FRAME_YUV422_YVYU
                  || pstInputPortRes->eInputPixel == E_MI_SYS_PIXEL_FRAME_YUV422_VYUY
                  || pstInputPortRes->eInputPixel == E_MI_SYS_PIXEL_FRAME_YUV_SEMIPLANAR_420_NV21))))
    {
        DBG_ERR(1410, "dev%d, select src %d, not support pixel format %d\n", pstDevRes->devId, pstChnRes->eSrcSelect,
                pstInputPortRes->eInputPixel);
        goto DROP_TASK;
    }

    _MI_SCL_IMPL_ParseInPutPortSideBandMsg(pstInputTask, pstChnRes);

    if (pstInputPortRes->bSetInputCrop == FALSE)
    {
        if (pstChnRes->eSrcSelect == E_MI_SCL_SRC_FROM_RDMA0 || pstChnRes->eSrcSelect == E_MI_SCL_SRC_FROM_RDMA1
            || pstChnRes->eSrcSelect == E_MI_SCL_SRC_FROM_RDMA_ROT)
        {
            pstInputPortRes->stOrgInputRect = stContentCropWindow;
        }
        else
        {
            pstInputPortRes->stOrgInputRect.u16X = 0;
            pstInputPortRes->stOrgInputRect.u16Width = stInputBuffWin.u16Width;
            pstInputPortRes->stOrgInputRect.u16Height = stInputBuffWin.u16Height;
        }
    }
    else
    {
        if (_MI_SCL_IMPL_CheckCropValid(&pstInputPortRes->stOrgInputRect, &stInputBuffWin))
        {
            DBG_WRN(1437, "chn %d, input crop win param invalid \n", pstInputTask->u32ChnId);
        }
    }
    pstInputPortRes->stInputRect = pstInputPortRes->stOrgInputRect;

    if (pstChnRes->eSrcSelect == E_MI_SCL_SRC_FROM_RDMA0 || pstChnRes->eSrcSelect == E_MI_SCL_SRC_FROM_RDMA1)
    {
        if (_MI_SCL_IMPL_RdmaSwCrop(&stInputBuffWin, pstInputPortRes->eInputPixel, pstInputPortRes,
                                    &stOutputCropWin))
        {
            DBG_WRN(1449, "chn %d, content crop win  param invalid \n", pstInputTask->u32ChnId);
        }
        if (pstInputTaskFrameData->ePhylayoutType == NORMAL_FRAME_DATA)
        {
            _MI_SCL_IMPL_HwIssueWorkAround(pstChnRes, &stOutputCropWin, pstInputPortRes->eInputPixel);
        }
    }

    for (portId = 0; portId < MI_SCL_OUTPUT_PORT_MAX_NUM; portId++)
    {
        MI_SCL_IMPL_OutputRes_t *pstOutputPortRes = &pstChnRes->stOutputPortRes[portId];

        if (pstOutputPortRes->bEnable == TRUE)
        {
            pstOutputPortRes->stOutPutParam = pstOutputPortRes->stOrigOutPutParam;
            if (pstOutputPortRes->bUserSetOutPortCrop == FALSE)
            {
                if (pstChnRes->eSrcSelect == E_MI_SCL_SRC_FROM_RDMA0 || pstChnRes->eSrcSelect == E_MI_SCL_SRC_FROM_RDMA1)
                {
                    pstOutputPortRes->stOutPutParam.stSCLOutCropRect = stOutputCropWin;
                }
                else
                {
                    pstOutputPortRes->stOutPutParam.stSCLOutCropRect.u16X = pstChnRes->stChnZoomCropWin.u16X & 0xFFFE;
                    pstOutputPortRes->stOutPutParam.stSCLOutCropRect.u16Y = pstChnRes->stChnZoomCropWin.u16Y & 0xFFFE;
                    pstOutputPortRes->stOutPutParam.stSCLOutCropRect.u16Width = ALIGN(pstChnRes->stChnZoomCropWin.u16Width, 2);
                    pstOutputPortRes->stOutPutParam.stSCLOutCropRect.u16Height = ALIGN(pstChnRes->stChnZoomCropWin.u16Height, 2);
                }
            }
            else
            {
                MI_SYS_WindowRect_t *pstOutputRect = &pstOutputPortRes->stOutPutParam.stSCLOutCropRect;
                MI_SYS_WindowRect_t *pstOrigOutputRect = &pstOutputPortRes->stOrigOutPutParam.stSCLOutCropRect;
                MI_SYS_WindowRect_t *pstInputRect = &pstInputPortRes->stInputRect;
                MI_SYS_WindowRect_t *pstInputRectOrg = &pstInputPortRes->stOrgInputRect;

                pstOutputRect->u16X = (pstInputRectOrg->u16X - pstInputRect->u16X + pstOrigOutputRect->u16X) & 0xFFFE;
                pstOutputRect->u16Y = (pstInputRectOrg->u16Y - pstInputRect->u16Y + pstOrigOutputRect->u16Y) & 0xFFFE;
                pstOutputRect->u16Width = ALIGN(pstOutputRect->u16Width, 2);
                pstOutputRect->u16Height = ALIGN(pstOutputRect->u16Height, 2);
            }

            if (pstChnRes->eSrcSelect == E_MI_SCL_SRC_FROM_RDMA_ROT)
            {
                pstOutputPortRes->stOutPutParam.stSCLOutCropRect.u16X = 0;
                pstOutputPortRes->stOutPutParam.stSCLOutCropRect.u16Y = 0;
                pstOutputPortRes->stOutPutParam.stSCLOutCropRect.u16Width = 0;
                pstOutputPortRes->stOutPutParam.stSCLOutCropRect.u16Height = 0;
            }
            if (_MI_SCL_IMPL_CheckCropValid(&pstOutputPortRes->stOutPutParam.stSCLOutCropRect, &pstInputPortRes->stInputRect))
            {
                DBG_WRN(1514, "chn %d, port %d, crop win param invalid \n", pstInputTask->u32ChnId, portId);
            }
        }
    }

    _MI_SCL_IMPL_ParseOutPutPortSideBandMsg(pstDevRes, pstChnRes);

    for (portId = 0; portId < MI_SCL_OUTPUT_PORT_MAX_NUM; portId++)
    {
        MI_SCL_IMPL_OutputRes_t *pstOutputPortRes = &pstChnRes->stOutputPortRes[portId];

        if (pstOutputPortRes->bEnable == TRUE)
        {
            if (pstOutputPortRes->stBindSetting.u32BindMode == E_MI_SYS_BIND_TYPE_REALTIME
                && pstOutputPortRes->stBindModeInfo.eModId == E_MI_MODULE_ID_VENC && pstOutputPortRes->stBindModeInfo.u32DevId == 8)
            {
                MI_U32 u32SramSize = 0;

                MI_SCL_IMPL_GetSclSramSize(pstOutputPortRes->stOutPutParam.ePixelFormat,
                                           pstOutputPortRes->stOutPutParam.stSCLOutputSize.u16Width, &u32SramSize);
                if (u32SramSize > pstDevRes->u32MaxSclSramSize[pstOutputPortRes->u8SclId])
                {
                    pstDevRes->u32MaxSclSramSize[pstOutputPortRes->u8SclId] = u32SramSize;
                }
            }

            if (pstChnRes->eSrcSelect == E_MI_SCL_SRC_FROM_RDMA_ROT
                && _MI_SCL_IMPL_CheckRotOutput(pstChnRes, pstOutputPortRes) != MI_SUCCESS)
            {
                DBG_ERR(1651, "dev%d, select src %d, not support scaling \n", pstDevRes->devId, pstChnRes->eSrcSelect);
                goto DROP_TASK;
            }

            if (pstChnRes->eSrcSelect == E_MI_SCL_SRC_FROM_RDMA_ROT
                && pstOutputPortRes->stOutPutParam.ePixelFormat != pstInputPortRes->eInputPixel)
            {
                DBG_ERR(1534,
                        "dev%d, select src %d, not support pixel format conversion ,OrgPixel %d,DestPixel %d,pixel format Adaptive\n",
                        pstDevRes->devId, pstChnRes->eSrcSelect, pstInputPortRes->eInputPixel,
                        pstOutputPortRes->stOutPutParam.ePixelFormat);
                pstOutputPortRes->stOutPutParam.ePixelFormat = pstInputPortRes->eInputPixel;
            }
            bNeedBuff = TRUE;
            pstBufConfig->astOutputPortPerfBufConfig[portId].eBufType = E_MI_SYS_BUFDATA_FRAME;
            pstBufConfig->astOutputPortPerfBufConfig[portId].u64TargetPts = pstInputTask->pastInputPortBufInfo[0]->u64Pts;
            pstBufConfig->astOutputPortPerfBufConfig[portId].stFrameCfg.eFrameScanMode = E_MI_SYS_FRAME_SCAN_MODE_PROGRESSIVE;
            pstBufConfig->astOutputPortPerfBufConfig[portId].stFrameCfg.eFormat = pstOutputPortRes->stOutPutParam.ePixelFormat;
            pstBufConfig->astOutputPortPerfBufConfig[portId].stFrameCfg.u16Width =
                pstOutputPortRes->stOutPutParam.stSCLOutputSize.u16Width;
            pstBufConfig->astOutputPortPerfBufConfig[portId].stFrameCfg.u16Height =
                pstOutputPortRes->stOutPutParam.stSCLOutputSize.u16Height;
            pstBufConfig->bSupportInplaceProcess[portId] = FALSE;
            pstBufConfig->bNeedAllocOutputBuf[portId] = TRUE;
            DBG_INFO(1559, "port %d, width %d, height %d, pixel %d \n", portId,
                     pstBufConfig->astOutputPortPerfBufConfig[portId].stFrameCfg.u16Width,
                     pstBufConfig->astOutputPortPerfBufConfig[portId].stFrameCfg.u16Height,
                     pstBufConfig->astOutputPortPerfBufConfig[portId].stFrameCfg.eFormat);
        }
    }
    MI_SCL_DBG_PRINTK(pstDevRes->stDevDbgAttr.u32Dbglev & MI_SCL_DEV_DBG_FLOW, 1566, "flow \n");

    if (bNeedBuff == TRUE)
    {
        ePrePareTaskStatus = E_MI_SYS_TASK_PREPARE_SUCCESS;
        goto EXIT;
    }
    MI_SCL_DBG_PRINTK(pstChnDebugInfo->u32Dbglev & MI_SCL_CHN_DBG_LOOP, 1570, "all port disable, drop input\n");

DROP_TASK:
    ePrePareTaskStatus = E_MI_SYS_TASK_PREPARE_DROP;
EXIT:
    MI_SCL_GET_TIME_US(pstChnDebugInfo->stPrePareFuncDbg.u64DoneTime);
    MI_SCL_DBG_PRINTK(pstChnDebugInfo->u32Dbglev & MI_SCL_CHN_DBG_FUNC_TIME, 1581, "Prepare CostTime %llu, Isr->Prepare time %llu \n",
                      (pstChnDebugInfo->stPrePareFuncDbg.u64DoneTime > pstChnDebugInfo->stPrePareFuncDbg.u64EnterTime)
                          ? (pstChnDebugInfo->stPrePareFuncDbg.u64DoneTime - pstChnDebugInfo->stPrePareFuncDbg.u64EnterTime)
                          : (pstChnDebugInfo->stPrePareFuncDbg.u64EnterTime - pstChnDebugInfo->stPrePareFuncDbg.u64DoneTime),
                      (pstSclIsrAttr->u64FrameDoneTime >= pstChnDebugInfo->stPrePareFuncDbg.u64EnterTime)
                          ? (pstSclIsrAttr->u64FrameDoneTime - pstChnDebugInfo->stPrePareFuncDbg.u64EnterTime)
                          : (pstChnDebugInfo->stPrePareFuncDbg.u64EnterTime - pstSclIsrAttr->u64FrameDoneTime));

    if (ePrePareTaskStatus == E_MI_SYS_TASK_PREPARE_SUCCESS)
    {
        if (pstInputPortRes->stBindSetting.u32BindMode == E_MI_SYS_BIND_TYPE_FRAME_BASE
            && pstChnDebugInfo->bClearInputBuffer == TRUE
            && pstInputTask->pastInputPortBufInfo[0]->eBufType == E_MI_SYS_BUFDATA_FRAME)
        {
            void *pBuffer;
            MI_U32 u32BuffSize = pstInputTask->pastInputPortBufInfo[0]->stFrameData.u32BufSize;

            pBuffer = mi_sys_Vmap(pstInputTask->pastInputPortBufInfo[0]->stFrameData.phyAddr[0], u32BuffSize, FALSE);
            memset(pBuffer, 0, u32BuffSize);
            mi_sys_UnVmap(pBuffer);
        }
    }
    else if (ePrePareTaskStatus == E_MI_SYS_TASK_PREPARE_DROP)
    {
        pstChnDebugInfo->u64DropTaskCnt++;
        MI_SCL_DBG_PRINTK(pstChnDebugInfo->u32Dbglev & MI_SCL_CHN_DBG_LOOP, 1604, "drop task cnt %llu \n", pstChnDebugInfo->u64DropTaskCnt);
    }

    MI_SCL_CHN_UP_READ_BY_ID(1607, pstDevRes->devId, pstInputTask->u32ChnId);

    return ePrePareTaskStatus;
}

static mi_sys_TaskPrepareRes_e _MI_SCL_IMPL_OnPrepareOutputTaskMetaInfo(struct MHAL_CMDQ_CmdqInterface_s *pstMHALCMDQ, mi_sys_ChnInputTaskInfo_t *pstInputTask, mi_sys_ChnOutputTaskInfo_t *pstOutputTask, void *pUsrData)
{
    MI_U32 u8PortId;
    MI_SCL_IMPL_DevRes_t *pstDevRes = (MI_SCL_IMPL_DevRes_t *)pUsrData;
    MI_SCL_IMPL_ChnRes_t *pstChnRes;
    MI_SCL_IMPL_OutputRes_t *pstSclPortRes;

    MI_SCL_DBG_PRINTK(pstDevRes->stDevDbgAttr.u32Dbglev & MI_SCL_DEV_DBG_FLOW, 1621, "flow \n");
    if (pstDevRes->devId >= MI_SCL_DEV_MAX_NUM || pstInputTask->u32ChnId >= MI_SCL_CHN_MAX_NUM)
    {
        DBG_ERR(1626, "devid %d Max devid %d,chnid %d Max chnid %d, no support \n", pstDevRes->devId, MI_SCL_DEV_MAX_NUM,
                pstInputTask->u32ChnId, MI_SCL_CHN_MAX_NUM);
        return E_MI_SYS_TASK_PREPARE_DROP;
    }

    MI_SCL_CHN_DOWN_READ_CHECK(1630, pstDevRes->devId, pstInputTask->u32ChnId, E_MI_SYS_TASK_PREPARE_DROP);

    pstChnRes = g_stSclModRes.stDevRes[pstDevRes->devId].pstChnRes[pstInputTask->u32ChnId];
    for (u8PortId = 0; u8PortId < MI_SCL_OUTPUT_PORT_MAX_NUM; u8PortId++)
    {
        pstSclPortRes = &pstChnRes->stOutputPortRes[u8PortId];
        if (pstOutputTask->pastOutputPortBufInfo[u8PortId])
        {
            MI_SYS_FrameData_t *pstFrameData = &pstOutputTask->pastOutputPortBufInfo[u8PortId]->stFrameData;

            pstFrameData->stFrameIspInfo.eType = E_MI_SYS_FRAME_ISP_INFO_TYPE_GLOBAL_GRADIENT;
            pstFrameData->stFrameIspInfo.uIspInfo.u32GlobalGradient = pstSclPortRes->u32LastQpHistogram;
            if (pstSclPortRes->bEnableTileMode)
            {
                pstOutputTask->pastOutputPortBufInfo[u8PortId]->u64SidebandMsg =
                    MI_SYS_GEN_SIDEBAND_MSG(MI_SYS_SIDEBAND_MSG_TYPE_TILE_MODE, 0);
                pstOutputTask->pastOutputPortBufInfo[u8PortId]->u64SidebandMsg |= MI_SYS_SIDEBAND_MSG_ACKED;
            }
            if (pstInputTask->pastInputPortBufInfo[0]->bDrop == TRUE)
            {
                pstOutputTask->pastOutputPortBufInfo[u8PortId]->bDrop = TRUE;
                DBG_KMSG(1652, "SCL dev%d chn %d output %d drop output \n", pstDevRes->devId, pstInputTask->u32ChnId, u8PortId);
            }
            if (pstFrameData->ePhylayoutType == REALTIME_FRAME_DATA)
            {
                MI_BOOL bIsYUV422 = _MI_SCL_IMPL_IsYuv422(pstFrameData->ePixelFormat);

                pstFrameData->u16RingBufRealTotalHeight = (bIsYUV422 == TRUE) ? 16 : 32;
            }
        }
    }
    MI_SCL_DBG_PRINTK(pstDevRes->stDevDbgAttr.u32Dbglev & MI_SCL_DEV_DBG_FLOW, 1663, "flow \n");

    MI_SCL_CHN_UP_READ_BY_ID(1665, pstDevRes->devId, pstInputTask->u32ChnId);

    return E_MI_SYS_TASK_PREPARE_SUCCESS;
}

static inline MI_S32 _MI_SCL_IMPL_CalcSwCropYCShift(MI_SYS_WindowRect_t *pstCropRect, MI_SYS_FrameData_t *pstBuffInfo,
                                                    MI_U32 *pu32YShift, MI_U32 *pu32CShift, MI_U32 *pu32C1Shift)
{
    if (pstBuffInfo->ePixelFormat == E_MI_SYS_PIXEL_FRAME_YUV_SEMIPLANAR_420
        || pstBuffInfo->ePixelFormat == E_MI_SYS_PIXEL_FRAME_YUV_SEMIPLANAR_420_NV21)
    {
        *pu32YShift = pstBuffInfo->u32Stride[0] * pstCropRect->u16Y + pstCropRect->u16X;
        *pu32CShift = pstBuffInfo->u32Stride[1] * (pstCropRect->u16Y / 2) + pstCropRect->u16X;
    }
    else if (pstBuffInfo->ePixelFormat == E_MI_SYS_PIXEL_FRAME_YUV_SEMIPLANAR_422)
    {
        *pu32YShift = pstBuffInfo->u32Stride[0] * pstCropRect->u16Y + pstCropRect->u16X;
        *pu32CShift = pstBuffInfo->u32Stride[0] * pstCropRect->u16Y + pstCropRect->u16X;
    }
    else if (pstBuffInfo->ePixelFormat == E_MI_SYS_PIXEL_FRAME_YUV422_YUYV
             || pstBuffInfo->ePixelFormat == E_MI_SYS_PIXEL_FRAME_YUV422_UYVY
             || pstBuffInfo->ePixelFormat == E_MI_SYS_PIXEL_FRAME_YUV422_YVYU
             || pstBuffInfo->ePixelFormat == E_MI_SYS_PIXEL_FRAME_YUV422_VYUY)
    {
        *pu32YShift = pstBuffInfo->u32Stride[0] * pstCropRect->u16Y + pstCropRect->u16X * 2;
        *pu32CShift = 0;
    }
    else if (pstBuffInfo->ePixelFormat == E_MI_SYS_PIXEL_FRAME_ARGB8888
             || pstBuffInfo->ePixelFormat == E_MI_SYS_PIXEL_FRAME_ABGR8888
             || pstBuffInfo->ePixelFormat == E_MI_SYS_PIXEL_FRAME_BGRA8888)
    {
        *pu32YShift = pstBuffInfo->u32Stride[0] * pstCropRect->u16Y + pstCropRect->u16X * 4;
        *pu32CShift = 0;
    }
    else if (pstBuffInfo->ePixelFormat == E_MI_SYS_PIXEL_FRAME_YUV422_PLANAR)
    {
        *pu32YShift = pstBuffInfo->u32Stride[0] * pstCropRect->u16Y + pstCropRect->u16X;
        *pu32CShift = pstBuffInfo->u32Stride[1] * pstCropRect->u16Y + pstCropRect->u16X / 2;
        *pu32C1Shift = pstBuffInfo->u32Stride[2] * pstCropRect->u16Y + pstCropRect->u16X / 2;
    }
    else if (pstBuffInfo->ePixelFormat == E_MI_SYS_PIXEL_FRAME_YUV420_PLANAR)
    {
        *pu32YShift = pstBuffInfo->u32Stride[0] * pstCropRect->u16Y + pstCropRect->u16X;
        *pu32CShift = pstBuffInfo->u32Stride[1] * (pstCropRect->u16Y / 2) + pstCropRect->u16X / 2;
        *pu32C1Shift = pstBuffInfo->u32Stride[2] * (pstCropRect->u16Y / 2) + pstCropRect->u16X / 2;
    }

    return MI_SUCCESS;
}

static inline MI_S32 _MI_SCL_IMPL_TransMISclIdToMhalDmaPort(MI_SCL_HWSclId_e eMISclId, MHalVpeDmaPort_e *peMhalDmaPort)
{
    MI_S32 s32Ret = MI_SUCCESS;

    switch (eMISclId)
    {
        case E_MI_SCL_HWSCL0:
            *peMhalDmaPort = E_MHAL_SCL_OUTPUT_PORT0;
            break;
        case E_MI_SCL_HWSCL1:
            *peMhalDmaPort = E_MHAL_SCL_OUTPUT_PORT1;
            break;
        case E_MI_SCL_HWSCL2:
            *peMhalDmaPort = E_MHAL_SCL_OUTPUT_PORT2;
            break;
        case E_MI_SCL_HWSCL3:
            *peMhalDmaPort = E_MHAL_SCL_OUTPUT_PORT3;
            break;
        case E_MI_SCL_HWSCL4:
            *peMhalDmaPort = E_MHAL_SCL_OUTPUT_PORT4;
            break;
        case E_MI_SCL_HWSCL5:
            *peMhalDmaPort = E_MHAL_SCL_OUTPUT_PORT5;
            break;
        default:
            DBG_ERR(1744, "MI HW SclId %d invalid, find wdma id fail \n", eMISclId);
            s32Ret = MI_ERR_SCL_ILLEGAL_PARAM;
            break;
    }

    return s32Ret;
}

static inline mi_rgn_ProcessSclId _MI_SCL_IMPL_TransMhalDmaPortToRgnSclId(MHalVpeDmaPort_e eDmaPort)
{
    mi_rgn_ProcessSclId eRgnSclId;

    switch (eDmaPort)
    {
        case E_MHAL_SCL_OUTPUT_PORT0:
            eRgnSclId = E_MI_RGN_SCL0;
            break;
        case E_MHAL_SCL_OUTPUT_PORT1:
            eRgnSclId = E_MI_RGN_SCL1;
            break;
        case E_MHAL_SCL_OUTPUT_PORT2:
            eRgnSclId = E_MI_RGN_SCL2;
            break;
        case E_MHAL_SCL_OUTPUT_PORT3:
            eRgnSclId = E_MI_RGN_SCL3;
            break;
        case E_MHAL_SCL_OUTPUT_PORT4:
            eRgnSclId = E_MI_RGN_SCL4;
            break;
        case E_MHAL_SCL_OUTPUT_PORT5:
            eRgnSclId = E_MI_RGN_SCL5;
            break;
        case E_MHAL_SCL_OUTPUT_PORT6:
            eRgnSclId = E_MI_RGN_SCL6;
            break;
        case E_MHAL_SCL_OUTPUT_PORT7:
            eRgnSclId = E_MI_RGN_SCL7;
            break;
        case E_MHAL_SCL_OUTPUT_PORT8:
            eRgnSclId = E_MI_RGN_SCL8;
            break;
        case E_MHAL_SCL_OUTPUT_PORTROT:
            eRgnSclId = E_MI_RGN_SCL5;
            break;
        default:
            DBG_ERR(1788, "mhal wdma id  %d invalid\n", eDmaPort);
            eRgnSclId = E_MI_RGN_SCL_MAX;
            break;
    }

    return eRgnSclId;
}

static inline MI_S32 _MI_SCL_IMPL_GetBindTypeByTask(MI_SYS_FrameData_PhySignalType ePhylayoutType, MI_U32 *pu32BindMode)
{
    MI_S32 s32Ret = MI_SUCCESS;

    switch (ePhylayoutType)
    {
        case REALTIME_FRAME_DATA:
            *pu32BindMode = E_MI_SYS_BIND_TYPE_REALTIME;
            break;
        case RINGBUF_FRAME_DATA:
            *pu32BindMode = E_MI_SYS_BIND_TYPE_HW_RING;
            break;
        case NORMAL_FRAME_DATA:
            *pu32BindMode = E_MI_SYS_BIND_TYPE_FRAME_BASE;
            break;
        default:
            DBG_ERR(1812, "ePhylayoutType %d, err \n", ePhylayoutType);
            s32Ret = MI_ERR_SCL_ILLEGAL_PARAM;
            break;
    }

    return s32Ret;
}

static MI_S32 _MI_SCL_IMPL_GetDmaTypeByBindType(MI_U32 u32BindMode, mi_sys_BindChnPort_t *pstBindModeInfo, MI_SYS_RAM_e eBuffRam,
                                                MI_U32 u32LowLatenyParam, MI_SYS_FrameData_PhySignalType ePhylayoutType,
                                                MHalVpeWDMAType_e *peDmaType)
{
    MI_S32 s32Ret = MI_SUCCESS;

    if (u32BindMode != E_MI_SYS_BIND_TYPE_FRAME_BASE && u32BindMode != E_MI_SYS_BIND_TYPE_HW_RING
        && u32BindMode != E_MI_SYS_BIND_TYPE_REALTIME && u32BindMode != E_MI_SYS_BIND_TYPE_HW_AUTOSYNC)
    {
        DBG_ERR(1829, "bindmode %d, err \n", u32BindMode);
        _MI_SCL_IMPL_GetBindTypeByTask(ePhylayoutType, &u32BindMode);
    }

    switch (u32BindMode)
    {
        case E_MI_SYS_BIND_TYPE_REALTIME:
            if (eBuffRam == E_MI_SYS_SRAM)
            {
                *peDmaType = E_MHAL_VPE_WDMA_TYPE_HANDSHAKE_IMI;
            }
            else if (eBuffRam == E_MI_SYS_DRAM)
            {
                *peDmaType = E_MHAL_VPE_WDMA_TYPE_HANDSHAKE_RING_EMI;
            }
            break;
        case E_MI_SYS_BIND_TYPE_HW_RING:
            if (pstBindModeInfo->eModId == E_MI_MODULE_ID_VENC && pstBindModeInfo->u32DevId == 8)
            {
                *peDmaType = E_MHAL_VPE_WDMA_TYPE_HANDSHAKE_RING_EMI;
            }
            else
            {
                *peDmaType = E_MHAL_VPE_WDMA_TYPE_HANDSHAKE_RING;
            }
            break;
        case E_MI_SYS_BIND_TYPE_HW_AUTOSYNC:
            *peDmaType = E_MHAL_VPE_WDMA_TYPE_HANDSHAKE_RING;
            break;
        case E_MI_SYS_BIND_TYPE_FRAME_BASE:
            *peDmaType = E_MHAL_VPE_WDMA_TYPE_NORMAL;
            break;
        default:
            DBG_ERR(1870, "bindmode %d, err \n", u32BindMode);
            s32Ret = MI_ERR_SCL_ILLEGAL_PARAM;
            break;
    }

    if (u32LowLatenyParam)
    {
        if (u32BindMode != E_MI_SYS_BIND_TYPE_FRAME_BASE)
        {
            DBG_ERR(1878,
                    "Err setting !! low latency mode only support normal frame mode.force Low latency mode. Match line %d,bindType is %d\n",
                    u32LowLatenyParam, u32BindMode);
            s32Ret = MI_ERR_SCL_ILLEGAL_PARAM;
        }
        *peDmaType = E_MHAL_VPE_WDMA_TYPE_LOW_LATENCY;
    }

    return s32Ret;
}

static inline MI_S32 _MI_SCL_IMPL_OutputAttrConfig(MI_SCL_DEV devId, MI_SCL_IMPL_OutputRes_t *pstOutputPortRes,
                                                   mi_sys_ChnOutputTaskInfo_t *pstOutputTask)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MHalVpeDmaPort_e eMhalPort = pstOutputPortRes->eMhalDmaPortId;
    MI_U32 u32Width = pstOutputPortRes->stOutPutParam.stSCLOutputSize.u16Width,
           u32Height = pstOutputPortRes->stOutPutParam.stSCLOutputSize.u16Height;
    MI_SCL_PORT portId = pstOutputPortRes->OutputPortId;
    MI_SYS_FrameData_t *pstFrameData = &pstOutputTask->pastOutputPortBufInfo[portId]->stFrameData;
    MHalVpeWDMAType_e eWdmaType = E_MHAL_VPE_WDMA_TYPE_NORMAL;
    MI_SCL_IMPL_ChnRes_t *pstChnRes = g_stSclModRes.stDevRes[devId].pstChnRes[pstOutputTask->u32ChnId];
    MI_SCL_IMPL_DevRes_t *pstDevRes = &g_stSclModRes.stDevRes[devId];
    MI_SCL_IMPL_InputRes_t *pstInputRes = &pstChnRes->stInputPortRes[0];
    MI_SYS_WindowRect_t stSclRotAfterRect = {0};
    MI_SYS_WindowRect_t stSclInputRect = {0};
    MHalVpeSclDmaConfig_t *pstMhalSclDmaConfig = &pstOutputPortRes->stMhalSclDmaConfig;
    MHalVpeSclPreCropConfig_t *pstMhalPreCropCfg = &pstOutputPortRes->stMhalPreCropCfg;
    MHalVpeSclPortSizeConfig_t *pstMhalSclPortSizeCfg = &pstOutputPortRes->stMhalSclPortSizeCfg;
    MHalVpeSclPortMirrorFlipConfig_t *pstMhalSclPortMirrorFlipCfg = &pstOutputPortRes->stMhalSclPortMirrorFlipCfg;

    if (pstOutputPortRes->stBindSetting.u32BindMode == E_MI_SYS_BIND_TYPE_HW_RING)
    {
        u32Height = pstFrameData->u16RingBufRealTotalHeight;
    }

    if (pstChnRes->eSrcSelect == E_MI_SCL_SRC_FROM_RDMA_ROT)
    {
        if (pstOutputPortRes->eHWSclId != E_MI_SCL_HWSCL5)
        {
            DBG_ERR(1929, "Dev %d, srcSelect %d use Hwsclid %d invalid, must use scl5 \n", devId, pstChnRes->eSrcSelect,
                    pstOutputPortRes->eHWSclId);
            return MI_ERR_SCL_ILLEGAL_PARAM;
        }
        if (pstInputRes->stMhalSclRotCfg.enRotType == E_MHAL_SCL_ROTATION_90
            || pstInputRes->stMhalSclRotCfg.enRotType == E_MHAL_SCL_ROTATION_270)
        {
            stSclRotAfterRect.u16Width = ALIGN(pstInputRes->stMhalSclInputSizeCfg.u16Height, 2);
            stSclRotAfterRect.u16Height = ALIGN(pstInputRes->stMhalSclInputSizeCfg.u16Width, 2);
        }
        else
        {
            stSclRotAfterRect.u16Width = ALIGN(pstInputRes->stMhalSclInputSizeCfg.u16Width, 2);
            stSclRotAfterRect.u16Height = ALIGN(pstInputRes->stMhalSclInputSizeCfg.u16Height, 2);
        }
        stSclInputRect.u16Width = stSclRotAfterRect.u16Width;
        stSclInputRect.u16Height = stSclRotAfterRect.u16Height;
        if (stSclRotAfterRect.u16Width != u32Width
            || stSclRotAfterRect.u16Height != pstOutputPortRes->stOutPutParam.stSCLOutputSize.u16Height)
        {
            DBG_ERR(1956,
                    "dev%d, select src %d, not support crop/scaling, rot after wxh(%d,%d), crop(%d,%d), output size(%d, %d)\n",
                    pstDevRes->devId, pstChnRes->eSrcSelect, stSclRotAfterRect.u16Width, stSclRotAfterRect.u16Height,
                    pstOutputPortRes->stOutPutParam.stSCLOutCropRect.u16Width,
                    pstOutputPortRes->stOutPutParam.stSCLOutCropRect.u16Height,
                    pstOutputPortRes->stOutPutParam.stSCLOutputSize.u16Width,
                    pstOutputPortRes->stOutPutParam.stSCLOutputSize.u16Height);
        }
    }
    else
    {
        stSclInputRect.u16Width = pstInputRes->stMhalSclInputSizeCfg.u16Width;
        stSclInputRect.u16Height = pstInputRes->stMhalSclInputSizeCfg.u16Height;
    }

    s32Ret = _MI_SCL_IMPL_GetDmaTypeByBindType(pstOutputPortRes->stBindSetting.u32BindMode, &pstOutputPortRes->stBindModeInfo,
                                               pstOutputTask->eRam, pstOutputTask->au32LowLatenyParam[portId],
                                               pstFrameData->ePhylayoutType, &eWdmaType);
    if (s32Ret != MI_SUCCESS)
    {
        DBG_ERR(1977, "Dev%d, chn%d, outport%d, bindmode %d, eRAM %d, lowlatency %d, get dmatype err \n", devId,
                pstOutputTask->u32ChnId, portId, pstOutputPortRes->stBindSetting.u32BindMode, pstOutputTask->eRam,
                pstOutputTask->au32LowLatenyParam[portId]);
    }

    if (pstMhalSclDmaConfig->enFormat != (MHalPixelFormat_e)pstFrameData->ePixelFormat || pstMhalSclDmaConfig->enWdmaType != eWdmaType
        || pstMhalSclDmaConfig->u16MatchLine != pstOutputTask->au32LowLatenyParam[portId])
    {
        if (pstOutputTask->au32LowLatenyParam[portId] > u32Height)
        {
            DBG_ERR(1988, "port%d MatchLine is %d >  height %d\n", portId, pstOutputTask->au32LowLatenyParam[portId], u32Height);
            return MI_ERR_SCL_ILLEGAL_PARAM;
        }
        pstMhalSclDmaConfig->u16MatchLine = pstOutputTask->au32LowLatenyParam[portId];
        pstMhalSclDmaConfig->enPort = eMhalPort;
        pstMhalSclDmaConfig->enWdmaType = eWdmaType;
        pstMhalSclDmaConfig->enCompress = (MHalPixelCompressMode_e)pstFrameData->eCompressMode;
        if (pstOutputPortRes->bEnableTileMode == TRUE && pstFrameData->ePixelFormat == E_MI_SYS_PIXEL_FRAME_YUV_SEMIPLANAR_420)
        {
            pstMhalSclDmaConfig->enFormat = E_MHAL_PIXEL_FRAME_YUV_SEMIPLANAR_420_SSTILE;
        }
        else
        {
            pstMhalSclDmaConfig->enFormat = (MHalPixelFormat_e)pstFrameData->ePixelFormat;
        }
        DBG_KMSG(2006, "Dev%d chn %d MHalVpeSclDmaPortConfig: sclid: %d, enCompress: %d, enFormat: %d, dmatype %d，MatchLine %d\n",
                 devId, pstOutputTask->u32ChnId, pstMhalSclDmaConfig->enPort, pstMhalSclDmaConfig->enCompress,
                 pstMhalSclDmaConfig->enFormat, pstMhalSclDmaConfig->enWdmaType, pstMhalSclDmaConfig->u16MatchLine);
        if (MHalVpeSclDmaPortConfig(pstChnRes->pSclCtx, pstMhalSclDmaConfig) != TRUE)
        {
            DBG_ERR(2013, "Ch: %d sclport %d set SclDmaPortConfig fail.\n", pstChnRes->chnId, eMhalPort);
        }
    }

    if (pstMhalSclPortSizeCfg->u16Width != u32Width || pstMhalSclPortSizeCfg->u16Height != u32Height)
    {
        pstMhalSclPortSizeCfg->enPort = eMhalPort;
        pstMhalSclPortSizeCfg->u16Width = u32Width;
        pstMhalSclPortSizeCfg->u16Height = u32Height;
        DBG_KMSG(2022, "Dev%d chn %d MHalVpeSclPortSizeConfig: sclid: %d, u16Width: %u, u16Height: %d\n", devId,
                 pstOutputTask->u32ChnId, pstMhalSclPortSizeCfg->enPort, pstMhalSclPortSizeCfg->u16Width,
                 pstMhalSclPortSizeCfg->u16Height);
        if (MHalVpeSclPortSizeConfig(pstChnRes->pSclCtx, pstMhalSclPortSizeCfg) != TRUE)
        {
            DBG_ERR(2026, "exec function failed\n");
            return MI_ERR_SCL_ILLEGAL_PARAM;
        }
    }

    if (eMhalPort != E_MHAL_SCL_OUTPUT_PORTROT
        && (pstMhalPreCropCfg->stCropInfo.stCropWin.u16X != pstOutputPortRes->stOutPutParam.stSCLOutCropRect.u16X
            || pstMhalPreCropCfg->stCropInfo.stCropWin.u16Y != pstOutputPortRes->stOutPutParam.stSCLOutCropRect.u16Y
            || pstMhalPreCropCfg->stCropInfo.stCropWin.u16Width != pstOutputPortRes->stOutPutParam.stSCLOutCropRect.u16Width
            || pstMhalPreCropCfg->stCropInfo.stCropWin.u16Height != pstOutputPortRes->stOutPutParam.stSCLOutCropRect.u16Height
            || pstMhalPreCropCfg->stCropInfo.bCropEn == FALSE))
    {
        pstMhalPreCropCfg->enPort = eMhalPort;
        pstMhalPreCropCfg->stCropInfo.bCropEn = TRUE;
        pstMhalPreCropCfg->stCropInfo.stCropWin.u16X = pstOutputPortRes->stOutPutParam.stSCLOutCropRect.u16X;
        pstMhalPreCropCfg->stCropInfo.stCropWin.u16Y = pstOutputPortRes->stOutPutParam.stSCLOutCropRect.u16Y;
        pstMhalPreCropCfg->stCropInfo.stCropWin.u16Width = pstOutputPortRes->stOutPutParam.stSCLOutCropRect.u16Width;
        pstMhalPreCropCfg->stCropInfo.stCropWin.u16Height = pstOutputPortRes->stOutPutParam.stSCLOutCropRect.u16Height;
        DBG_KMSG(2043, "Dev%d chn %d,MHalVpeSclPreCropConfig port%d realcrop enable %d (%d,%d,%d,%d)\n", devId,
                 pstOutputTask->u32ChnId, pstMhalPreCropCfg->enPort, pstMhalPreCropCfg->stCropInfo.bCropEn,
                 pstMhalPreCropCfg->stCropInfo.stCropWin.u16X, pstMhalPreCropCfg->stCropInfo.stCropWin.u16Y,
                 pstMhalPreCropCfg->stCropInfo.stCropWin.u16Width, pstMhalPreCropCfg->stCropInfo.stCropWin.u16Height);
        if (MHalVpeSclPreCropConfig(pstChnRes->pSclCtx, pstMhalPreCropCfg) != TRUE)
        {
            DBG_ERR(2048, "exec function failed\n");
            return MI_ERR_SCL_ILLEGAL_PARAM;
        }
    }

    if (pstMhalSclPortMirrorFlipCfg->bMirror != pstOutputPortRes->stOutPutParam.bMirror
        || pstMhalSclPortMirrorFlipCfg->bFlip != pstOutputPortRes->stOutPutParam.bFlip)
    {
        pstMhalSclPortMirrorFlipCfg->enOutPort = eMhalPort;
        pstMhalSclPortMirrorFlipCfg->bMirror = pstOutputPortRes->stOutPutParam.bMirror;
        pstMhalSclPortMirrorFlipCfg->bFlip = pstOutputPortRes->stOutPutParam.bFlip;
        DBG_KMSG(2057, "Dev%d chn %d,MHalVpeSclPortMirrorFlipConfig enOutPort:%d, bMirror:%d, bFlip:%d\n", devId,
                 pstOutputTask->u32ChnId, pstMhalSclPortMirrorFlipCfg->enOutPort, pstMhalSclPortMirrorFlipCfg->bMirror,
                 pstMhalSclPortMirrorFlipCfg->bFlip);
        if (MHalVpeSclPortMirrorFlipConfig(pstChnRes->pSclCtx, pstMhalSclPortMirrorFlipCfg) != TRUE)
        {
            DBG_ERR(2061, "exec function failed\n");
            return MI_ERR_SCL_ILLEGAL_PARAM;
        }
    }

    if (pstMhalPreCropCfg->stCropInfo.bCropEn == TRUE)
    {
        pstOutputPortRes->stHVSPInSize.u16Width = pstMhalPreCropCfg->stCropInfo.stCropWin.u16Width;
        pstOutputPortRes->stHVSPInSize.u16Height = pstMhalPreCropCfg->stCropInfo.stCropWin.u16Height;
    }
    else
    {
        pstOutputPortRes->stHVSPInSize.u16Width = pstInputRes->stMhalSclInputSizeCfg.u16Width;
        pstOutputPortRes->stHVSPInSize.u16Height = pstInputRes->stMhalSclInputSizeCfg.u16Height;
    }

    return MI_SUCCESS;
}

static inline MI_S32 _MI_SCL_IMPL_GetQpHistogram(MI_SCL_IMPL_ChnRes_t *pstChnRes, MI_SCL_PORT portId)
{
    MI_U32 u32Histogram = 0;
    MI_U32 u32QPHsize, u32QPVsize;
    MI_U32 u32DestSize;
    MI_SCL_IMPL_OutputRes_t *pstSclPortRes = &pstChnRes->stOutputPortRes[portId];

    MHalVpeSclGetQpHistogram(pstChnRes->pSclCtx, pstSclPortRes->eMhalDmaPortId, &u32Histogram);
    u32QPHsize = pstSclPortRes->stHVSPInSize.u16Height * pstSclPortRes->stHVSPInSize.u16Width;
    u32QPVsize = ((pstSclPortRes->stMhalSclPortSizeCfg.u16Height < pstSclPortRes->stHVSPInSize.u16Height)
                      ? pstSclPortRes->stMhalSclPortSizeCfg.u16Height - 1
                      : pstSclPortRes->stHVSPInSize.u16Height - 1)
                 * pstSclPortRes->stMhalSclPortSizeCfg.u16Width;
    u32DestSize = u32QPHsize + u32QPVsize;
    if (u32DestSize)
    {
        pstSclPortRes->u32LastQpHistogram = pstSclPortRes->u32QpHistogram;
        pstSclPortRes->u32QpHistogram = ((MI_U64)u32Histogram << 10) / u32DestSize;
    }
    else
    {
        DBG_ERR(2123, "SclId %d, HVSP In (%dx%d), out (%dx%d), QPH %d, QPV %d, destsize ==0\n", pstSclPortRes->eMhalDmaPortId,
                pstSclPortRes->stHVSPInSize.u16Width, pstSclPortRes->stHVSPInSize.u16Height,
                pstSclPortRes->stMhalSclPortSizeCfg.u16Width, pstSclPortRes->stMhalSclPortSizeCfg.u16Height, u32QPHsize,
                u32QPVsize);
    }
    DBG_INFO(2129, "SclId %d, HVSP In (%dx%d), out (%dx%d), QPH %d, QPV %d, destsize %d, Histogram %d, Gardient %d\n",
             pstSclPortRes->eMhalDmaPortId, pstSclPortRes->stHVSPInSize.u16Width, pstSclPortRes->stHVSPInSize.u16Height,
             pstSclPortRes->stMhalSclPortSizeCfg.u16Width, pstSclPortRes->stMhalSclPortSizeCfg.u16Height, u32QPHsize, u32QPVsize,
             u32DestSize, u32Histogram, pstSclPortRes->u32QpHistogram);

    return MI_SUCCESS;
}

static inline void _MI_SCL_IMPL_SetProcessHandShakeCfg(MHalVideoBufferInfo_t *pVideoBufIno, MI_SYS_FrameData_t *pstFrameData, u16 u16FrameIdx)
{
    pVideoBufIno->u16FrameIdx = u16FrameIdx;
    pVideoBufIno->u16RingBufHeight = pstFrameData->u16Height;
    pVideoBufIno->u16RingBufStartLine = pstFrameData->u16RingBufStartLine;
    pVideoBufIno->u64PhyRingStartAddr[0] = pstFrameData->phyAddr[0];
    pVideoBufIno->u64PhyEndAddr[0] = pstFrameData->phyAddr[0] + pstFrameData->u32Stride[0] * pstFrameData->u16Height;
    pVideoBufIno->u64PhyRingStartAddr[1] =
        _MI_SCL_IMPL_IsYuv422(pstFrameData->ePixelFormat)
            ? pstFrameData->phyAddr[0] + pstFrameData->u32Stride[0] * pstFrameData->u16RingBufStartLine
            : pstFrameData->phyAddr[1];
    pVideoBufIno->u64PhyEndAddr[1] =
        _MI_SCL_IMPL_IsYuv422(pstFrameData->ePixelFormat)
            ? pstFrameData->phyAddr[0] + pstFrameData->u32Stride[0] * pstFrameData->u16Height
            : pstFrameData->phyAddr[0] + pstFrameData->u32Stride[0] * pstFrameData->u16Height / 2;
}

static MI_S32 _MI_SCL_IMPL_Process(MI_SCL_DEV devId, MI_SCL_CHANNEL chnId, MI_SYS_BufInfo_t *pstInputBuffInfo,
                                   mi_sys_ChnOutputTaskInfo_t *pstOutputTask)
{
    MI_SCL_IMPL_ModuleRes_t *pstModeRes = &g_stSclModRes;
    MI_SCL_IMPL_DevRes_t *pstDevRes = &g_stSclModRes.stDevRes[devId];
    MI_SCL_IMPL_ChnRes_t *pstChnRes = g_stSclModRes.stDevRes[devId].pstChnRes[chnId];
    MI_SCL_IMPL_InputRes_t *pstInputPortRes = &pstChnRes->stInputPortRes[0];
    MI_SCL_IMPL_ChnDbgInfo_t *pstChnDbgInfo = &pstChnRes->stChnDbgInfo;
    MI_SCL_IMPL_PortDebugInfo_t *pstPortDebugInfo = NULL;
    MI_U32 u32FrameIndex = 0;
    MI_SCL_PORT portId = 0;
    MI_U32 u32SramSizeOffset = 0;
    mi_rgn_ProcessCmdInfo_t stRgnCmd;

    memset(&stRgnCmd, 0, sizeof(mi_rgn_ProcessCmdInfo_t));

    memset(pstChnRes->pstSclOutBuffConfig, 0, sizeof(MHalVpeSclOutputBufferConfig_t));

    if (pstChnRes->eSrcSelect == E_MI_SCL_SRC_FROM_RDMA0 || pstChnRes->eSrcSelect == E_MI_SCL_SRC_FROM_RDMA1
        || pstChnRes->eSrcSelect == E_MI_SCL_SRC_FROM_RDMA_ROT)
    {
        MI_SYS_FrameData_t *pstFrameData = &pstInputBuffInfo->stFrameData;
        MI_U32 u32YaddrShift = 0, u32CaddrShift = 0, u32CaddrShift1 = 0;
        MI_U32 u32Stride =
            _MI_SCL_IMPL_IsYuv422(pstFrameData->ePixelFormat) ? pstFrameData->u16Width * 2 : pstFrameData->u16Width;
        MI_U16 u16StrideAlign = (pstFrameData->ePixelFormat == E_MI_SYS_PIXEL_FRAME_YUV422_PLANAR
                                 || pstFrameData->ePixelFormat == E_MI_SYS_PIXEL_FRAME_YUV420_PLANAR)
                                    ? 32
                                    : 16;

        if (pstInputPortRes->stBindSetting.u32BindMode != E_MI_SYS_BIND_TYPE_FRAME_BASE)
        {
            u32Stride = (u32Stride + u16StrideAlign - 1) / u16StrideAlign * u16StrideAlign;
        }

        if (pstInputPortRes->stBindSetting.u32BindMode == E_MI_SYS_BIND_TYPE_FRAME_BASE)
        {
            _MI_SCL_IMPL_CalcSwCropYCShift(&pstInputPortRes->stInputRect, pstFrameData, &u32YaddrShift, &u32CaddrShift,
                                           &u32CaddrShift1);
        }
        else if (pstInputPortRes->stBindSetting.u32BindMode == E_MI_SYS_BIND_TYPE_REALTIME)
        {
            pstChnRes->pstSclOutBuffConfig->stCfg[E_MHAL_SCL_INPUT_PORT].stBufferInfo.u16RingBufHeight =
                pstFrameData->u32BufSize / u32Stride;
        }
        else
        {
            DBG_ERR(2214, "Dev %d, chnId %d, SrcSelect %d  bindmode %d, nosupport \n", devId, chnId,
                    pstChnRes->eSrcSelect, pstInputPortRes->stBindSetting.u32BindMode);
            return MI_ERR_SCL_ILLEGAL_PARAM;
        }

        pstChnRes->pstSclOutBuffConfig->stCfg[E_MHAL_SCL_INPUT_PORT].stBufferInfo.u64PhyAddr[0] =
            pstFrameData->phyAddr[0] + u32YaddrShift;
        pstChnRes->pstSclOutBuffConfig->stCfg[E_MHAL_SCL_INPUT_PORT].stBufferInfo.u64PhyAddr[1] =
            pstFrameData->phyAddr[1] + u32CaddrShift;
        pstChnRes->pstSclOutBuffConfig->stCfg[E_MHAL_SCL_INPUT_PORT].stBufferInfo.u64PhyAddr[2] =
            pstFrameData->phyAddr[2] + u32CaddrShift1;
        pstChnRes->pstSclOutBuffConfig->stCfg[E_MHAL_SCL_INPUT_PORT].stBufferInfo.u32Stride[0] =
            pstFrameData->u32Stride[0];
        pstChnRes->pstSclOutBuffConfig->stCfg[E_MHAL_SCL_INPUT_PORT].stBufferInfo.u32Stride[1] =
            pstFrameData->u32Stride[1];
        pstChnRes->pstSclOutBuffConfig->stCfg[E_MHAL_SCL_INPUT_PORT].stBufferInfo.u32Stride[2] =
            pstFrameData->u32Stride[2];
        pstChnRes->pstSclOutBuffConfig->stCfg[E_MHAL_SCL_INPUT_PORT].bEn = TRUE;
    }

    for (portId = 0; portId < MI_SCL_OUTPUT_PORT_MAX_NUM; portId++)
    {
        MI_SCL_IMPL_OutputRes_t *pstOutputPortRes = &pstChnRes->stOutputPortRes[portId];
        MI_U8 u8SclId = pstOutputPortRes->eMhalDmaPortId;

        if (u8SclId >= E_MHAL_SCL_PORT_MAX)
        {
            continue;
        }
        pstPortDebugInfo = &pstOutputPortRes->stPortDebugInfo;

        if (pstOutputTask->pastOutputPortBufInfo[portId] != NULL
            && pstOutputTask->bRewindOutputPortBuf[portId] == FALSE)
        {
            MI_SYS_FrameData_t *pstFrameData = &pstOutputTask->pastOutputPortBufInfo[portId]->stFrameData;

            pstChnRes->bUseDMA = TRUE;
            if (_MI_SCL_IMPL_OutputAttrConfig(devId, pstOutputPortRes, pstOutputTask) != MI_SUCCESS)
            {
                return MI_ERR_SCL_ILLEGAL_PARAM;
            }

            stRgnCmd.stChnPortAttr.bEnable = TRUE;
            stRgnCmd.stChnPortAttr.bPpBuf = TRUE;
            stRgnCmd.stChnPortAttr.u8ProcessQNum = 2;
            stRgnCmd.stChnPortAttr.stPoint.u32X = 0;
            stRgnCmd.stChnPortAttr.stPoint.u32Y = 0;
            stRgnCmd.stChnPortAttr.eMirFlipMode = E_MI_RGN_MIRFLIP_NONE;
            stRgnCmd.stChnPortAttr.stSize.u32Width = pstOutputPortRes->stMhalSclPortSizeCfg.u16Width;
            stRgnCmd.stChnPortAttr.stSize.u32Height = pstOutputPortRes->stMhalSclPortSizeCfg.u16Height;
            stRgnCmd.stChnPortAttr.enType = E_MI_RGN_SRC_TYPE_SCL;
            stRgnCmd.stChnPortAttr.s32ProcessSourceId =
                _MI_SCL_IMPL_TransMhalDmaPortToRgnSclId(pstOutputPortRes->eMhalDmaPortId);
            stRgnCmd.stChnPort.eModId = E_MI_MODULE_ID_SCL;
            stRgnCmd.stChnPort.s32DevId = pstDevRes->devId;
            stRgnCmd.stChnPort.s32ChnId = pstOutputTask->u32ChnId;
            stRgnCmd.stChnPort.s32PortId = portId;

            if (pstModeRes->eCurrChipIdx < E_MI_SYS_CHIP_IDX_I6E)
            {
                u32FrameIndex = (pstOutputTask->pastOutputPortBufInfo[portId]->u32SequenceNumber % 4) + 1;
            }
            else
            {
                u32FrameIndex = 1 << (pstOutputTask->pastOutputPortBufInfo[portId]->u32SequenceNumber % 3);
            }

            if (pstOutputPortRes->stBindSetting.u32BindMode == E_MI_SYS_BIND_TYPE_REALTIME)
            {
                pstChnRes->pstSclOutBuffConfig->stCfg[u8SclId].stBufferInfo.u32Stride[0] = pstFrameData->u32Stride[0];
                pstChnRes->pstSclOutBuffConfig->stCfg[u8SclId].stBufferInfo.u32Stride[1] = pstFrameData->u32Stride[1];
                pstChnRes->pstSclOutBuffConfig->stCfg[u8SclId].stBufferInfo.u32Stride[2] = pstFrameData->u32Stride[2];
                pstChnRes->pstSclOutBuffConfig->stCfg[u8SclId].stBufferInfo.u16FrameIdx = u32FrameIndex;
                pstChnRes->pstSclOutBuffConfig->stCfg[u8SclId].bEn = TRUE;
                pstChnRes->pstSclOutBuffConfig->stCfg[u8SclId].stBufferInfo.u64PhyAddr[2] = 0;

                if (pstOutputTask->eRam < E_MI_SYS_NONE)
                {
                    MI_U32 u32AddrOffset = pstChnRes->pstSclOutBuffConfig->stCfg[u8SclId].stBufferInfo.u32Stride[0] * 32;

                    if (pstModeRes->eCurrChipIdx == E_MI_SYS_CHIP_IDX_M6)
                    {
                        pstChnRes->pstSclOutBuffConfig->stCfg[u8SclId].stBufferInfo.u64PhyAddr[0] =
                            pstOutputTask->phyRamAddr + u32SramSizeOffset;
                        pstChnRes->pstSclOutBuffConfig->stCfg[u8SclId].stBufferInfo.u64PhyAddr[1] =
                            pstChnRes->pstSclOutBuffConfig->stCfg[u8SclId].stBufferInfo.u64PhyAddr[0] + u32AddrOffset;
                        if (_MI_SCL_IMPL_IsYuv422(pstFrameData->ePixelFormat))
                        {
                            u32SramSizeOffset +=
                                pstChnRes->pstSclOutBuffConfig->stCfg[u8SclId].stBufferInfo.u32Stride[0] * 16;
                        }
                        else
                        {
                            u32SramSizeOffset +=
                                pstChnRes->pstSclOutBuffConfig->stCfg[u8SclId].stBufferInfo.u32Stride[0] * 32 * 3 / 2;
                        }
                    }
                    else
                    {
                        pstChnRes->pstSclOutBuffConfig->stCfg[u8SclId].stBufferInfo.u64PhyAddr[0] = 0;
                        pstChnRes->pstSclOutBuffConfig->stCfg[u8SclId].stBufferInfo.u64PhyAddr[1] = 0;
                    }
                    pstChnRes->pstSclOutBuffConfig->stCfg[u8SclId].stBufferInfo.u16RingBufHeight =
                        _MI_SCL_IMPL_IsYuv422(pstFrameData->ePixelFormat) ? 16 : 32;
                }
                else
                {
                    DBG_ERR(2329, "scl %d, realtime mode not sram addr \n", portId);
                    pstChnRes->pstSclOutBuffConfig->stCfg[u8SclId].bEn = FALSE;
                    return MI_ERR_SCL_ILLEGAL_PARAM;
                }
            }
            else
            {
                pstChnRes->pstSclOutBuffConfig->stCfg[u8SclId].stBufferInfo.u32Stride[0] = pstFrameData->u32Stride[0];
                pstChnRes->pstSclOutBuffConfig->stCfg[u8SclId].stBufferInfo.u32Stride[1] = pstFrameData->u32Stride[1];
                pstChnRes->pstSclOutBuffConfig->stCfg[u8SclId].stBufferInfo.u32Stride[2] = pstFrameData->u32Stride[2];
                pstChnRes->pstSclOutBuffConfig->stCfg[u8SclId].stBufferInfo.u64PhyAddr[0] = pstFrameData->phyAddr[0];
                pstChnRes->pstSclOutBuffConfig->stCfg[u8SclId].stBufferInfo.u64PhyAddr[1] = pstFrameData->phyAddr[1];
                pstChnRes->pstSclOutBuffConfig->stCfg[u8SclId].stBufferInfo.u64PhyAddr[2] = pstFrameData->phyAddr[2];
                pstChnRes->pstSclOutBuffConfig->stCfg[u8SclId].bEn = TRUE;

                if (pstOutputPortRes->stMhalSclDmaConfig.enWdmaType == E_MHAL_VPE_WDMA_TYPE_HANDSHAKE_RING_EMI)
                {
                    pstChnRes->pstSclOutBuffConfig->stCfg[u8SclId].stBufferInfo.u16RingBufStartLine = 0;
                    pstChnRes->pstSclOutBuffConfig->stCfg[u8SclId].stBufferInfo.u16RingBufHeight =
                        pstFrameData->u16Height;
                }
                _MI_SCL_IMPL_SetProcessHandShakeCfg(&pstChnRes->pstSclOutBuffConfig->stCfg[u8SclId].stBufferInfo,
                                                    pstFrameData, u32FrameIndex);
            }

            memcpy(pstOutputPortRes->u32OutputBuffStride,
                   pstChnRes->pstSclOutBuffConfig->stCfg[u8SclId].stBufferInfo.u32Stride, sizeof(MI_U32) * 3);

            if (mi_rgn_Process(&stRgnCmd, pstDevRes->pstCmdQInf) != MI_SUCCESS)
            {
                DBG_ERR(2359, "mi_rgn_VpeProcess failed.\n");
            }
        }
        else
        {
            pstChnRes->pstSclOutBuffConfig->stCfg[u8SclId].bEn = FALSE;

            if (pstOutputPortRes->bEnable == FALSE && pstOutputPortRes->stMhalPreCropCfg.stCropInfo.bCropEn == TRUE)
            {
                pstOutputPortRes->stMhalPreCropCfg.stCropInfo.bCropEn = FALSE;
                DBG_KMSG(2370, "Dev%d chn %d,MHalVpeSclPreCropConfig mhalport%d realcrop enable %d (%d,%d,%d,%d)\n",
                         devId, pstOutputTask->u32ChnId, pstOutputPortRes->stMhalPreCropCfg.enPort,
                         pstOutputPortRes->stMhalPreCropCfg.stCropInfo.bCropEn,
                         pstOutputPortRes->stMhalPreCropCfg.stCropInfo.stCropWin.u16X,
                         pstOutputPortRes->stMhalPreCropCfg.stCropInfo.stCropWin.u16Y,
                         pstOutputPortRes->stMhalPreCropCfg.stCropInfo.stCropWin.u16Width,
                         pstOutputPortRes->stMhalPreCropCfg.stCropInfo.stCropWin.u16Height);
                if (MHalVpeSclPreCropConfig(pstChnRes->pSclCtx, &pstOutputPortRes->stMhalPreCropCfg) != TRUE)
                {
                    DBG_ERR(2378, "exec function failed\n");
                }
                else
                {
                    DBG_INFO(2378, "exec function pass\n");
                }
            }
        }

        _MI_SCL_IMPL_ProtectOutBuffer(pstOutputTask->pastOutputPortBufInfo[portId], pstPortDebugInfo, TRUE);
    }

    if (pstDevRes->u32SquenceNumber != (MI_U32)-1)
    {
        MHalVpeSclMessage_t stMessgeCfg;
        MI_U16 u16Val[1], u16Mask[1];

        memset(&stMessgeCfg, 0, sizeof(MHalVpeSclMessage_t));
        u16Val[0] = pstDevRes->u32SquenceNumber;
        u16Mask[0] = 0xFFFF;
        stMessgeCfg.enType = E_MHAL_SCL_MESSAGE_VENC_FRAMECNT;
        stMessgeCfg.pstCmdQInfo = pstDevRes->pstCmdQInf;
        stMessgeCfg.u16MessageCnt = 1;
        stMessgeCfg.p16Val = u16Val;
        stMessgeCfg.p16Msk = u16Mask;

        MHalVpeSclSendSwMessage(pstChnRes->pSclCtx, &stMessgeCfg);
    }

    if (pstChnRes->bUseDMA == TRUE)
    {
        MI_S32 i;
        MI_BOOL bRet;
        MI_U64 u64SclProcessBegTime, u64SclProcessEndTime, u64SclProcessCostTime;

        MI_SCL_GET_TIME_US(u64SclProcessBegTime);
        bRet = MHalVpeSclProcess(pstChnRes->pSclCtx, pstDevRes->pstCmdQInf, pstChnRes->pstSclOutBuffConfig);
        MI_SCL_GET_TIME_US(u64SclProcessEndTime);

        u64SclProcessCostTime = (u64SclProcessEndTime > u64SclProcessBegTime) ? (u64SclProcessEndTime - u64SclProcessBegTime)
                                                                              : (u64SclProcessBegTime - u64SclProcessEndTime);
        if (u64SclProcessCostTime > pstChnDbgInfo->u64SclProcessMaxTime)
        {
            pstChnDbgInfo->u64SclProcessMaxTime = u64SclProcessCostTime;
        }

        if (bRet != TRUE || (pstChnDbgInfo->u32Dbglev & MI_SCL_CHN_DBG_BUFFER))
        {
            MI_DBG_LEVEL_e eDbgLevel;

            if (bRet != TRUE)
            {
                eDbgLevel = MI_DBG_ERR;
            }
            else
            {
                eDbgLevel = MI_DBG_KMSG;
            }

            MI_SCL_PRINTK_LEVEL(eDbgLevel, "Dev %d chn %d ctx %p \n", devId, chnId, pstChnRes->pSclCtx);
            for (i = 0; i < E_MHAL_SCL_PORT_MAX; i++)
            {
                MI_SCL_PRINTK_LEVEL(eDbgLevel, "scl[%d] address(0x%llx,0x%llx,0x%llx), strid(%u, %u, %u) bEn %d, sramsize %d\n", i,
                                    pstChnRes->pstSclOutBuffConfig->stCfg[i].stBufferInfo.u64PhyAddr[0],
                                    pstChnRes->pstSclOutBuffConfig->stCfg[i].stBufferInfo.u64PhyAddr[1],
                                    pstChnRes->pstSclOutBuffConfig->stCfg[i].stBufferInfo.u64PhyAddr[2],
                                    pstChnRes->pstSclOutBuffConfig->stCfg[i].stBufferInfo.u32Stride[0],
                                    pstChnRes->pstSclOutBuffConfig->stCfg[i].stBufferInfo.u32Stride[1],
                                    pstChnRes->pstSclOutBuffConfig->stCfg[i].stBufferInfo.u32Stride[2],
                                    pstChnRes->pstSclOutBuffConfig->stCfg[i].bEn, pstOutputTask->u32RamSize);
                MI_SCL_PRINTK_LEVEL(eDbgLevel, "scl[%d] u16FrameIdx: %u, ringbuf(%u, %u, 0x%llx, 0x%llx,0x%llx,0x%llx)\n", i,
                                    pstChnRes->pstSclOutBuffConfig->stCfg[i].stBufferInfo.u16FrameIdx,
                                    pstChnRes->pstSclOutBuffConfig->stCfg[i].stBufferInfo.u16RingBufHeight,
                                    pstChnRes->pstSclOutBuffConfig->stCfg[i].stBufferInfo.u16RingBufStartLine,
                                    pstChnRes->pstSclOutBuffConfig->stCfg[i].stBufferInfo.u64PhyEndAddr[0],
                                    pstChnRes->pstSclOutBuffConfig->stCfg[i].stBufferInfo.u64PhyEndAddr[1],
                                    pstChnRes->pstSclOutBuffConfig->stCfg[i].stBufferInfo.u64PhyRingStartAddr[0],
                                    pstChnRes->pstSclOutBuffConfig->stCfg[i].stBufferInfo.u64PhyRingStartAddr[1]);
            }
        }

        MI_SCL_DBG_PRINTK(pstChnDbgInfo->u32Dbglev & MI_SCL_CHN_DBG_FUNC_TIME, 2453,
                          "mhal scl Process cost time %llu, maxtime %llu \n", u64SclProcessCostTime,
                          pstChnDbgInfo->u64SclProcessMaxTime);

        if (bRet != TRUE)
        {
            return MI_ERR_SCL_ILLEGAL_PARAM;
        }
    }

    return MI_SUCCESS;
}

static mi_sys_TaskStatus_e _MI_SCL_IMPL_EnqueueInputTask(MHAL_CMDQ_CmdqInterface_t *pstMHALCMDQ,
                                                         mi_sys_ChnInputTaskInfo_t *pstInputTask,
                                                         mi_sys_ChnOutputTaskInfo_t *pstOutputTask, void *pUsrData)
{
    MI_BOOL bHasOutBuf = FALSE;
    MI_BOOL bAllFrameRateCtl = TRUE;
    mi_sys_TaskStatus_e eTaskStatus = E_MI_SYS_TASK_RUNING;
    MI_SCL_PORT portId = 0;
    MI_SCL_IMPL_DevRes_t *pstDevRes = (MI_SCL_IMPL_DevRes_t *)pUsrData;
    MI_SCL_IMPL_ChnRes_t *pstChnRes = NULL;
    MI_SCL_IMPL_ChnDbgInfo_t *pstChnDebugInfo = NULL;
    MI_SCL_IMPL_InputRes_t *pstInputRes = NULL;
    MI_SYS_FrameData_t *pstInputFrameData = NULL;
    MHalVpeWDMAType_e eInputdmaType = E_MHAL_VPE_WDMA_TYPE_NORMAL;
    MI_SCL_IMPL_IsrAttr_t *pstSclIsrAttr = NULL;

    MI_SCL_DBG_PRINTK(pstDevRes->stDevDbgAttr.u32Dbglev & MI_SCL_DEV_DBG_FLOW, 2477, "flow \n");

    MI_SYS_BUG_ON(2479, !pstInputTask);
    if (pstDevRes->devId >= MI_SCL_DEV_MAX_NUM || pstInputTask->u32ChnId >= MI_SCL_CHN_MAX_NUM)
    {
        DBG_ERR(2482, "devid %d Max devid %d,chnid %d Max chnid %d, no support \n", pstDevRes->devId,
                MI_SCL_DEV_MAX_NUM, pstInputTask->u32ChnId, MI_SCL_CHN_MAX_NUM);
        return E_MI_SYS_TASK_DROP;
    }

    MI_SCL_CHN_DOWN_READ_CHECK(2486, pstDevRes->devId, pstInputTask->u32ChnId, E_MI_SYS_TASK_DROP);

    pstChnRes = g_stSclModRes.stDevRes[pstDevRes->devId].pstChnRes[pstInputTask->u32ChnId];
    pstSclIsrAttr = &g_stSclModRes.stSclIsrAttr[pstChnRes->eSrcSelect];
    pstChnDebugInfo = &pstChnRes->stChnDbgInfo;
    pstInputRes = &pstChnRes->stInputPortRes[0];
    pstChnDebugInfo->stEnqueFuncDbg.u64Cnt++;

    if (pstInputRes->stBindSetting.u32BindMode == 0)
    {
        pstInputRes->stBindSetting.u32BindMode = E_MI_SYS_BIND_TYPE_FRAME_BASE;
    }

    if (pstInputTask->u32MaxValidInputPortNum != 1 || pstInputTask->pastInputPortBufInfo[0] == NULL)
    {
        MI_SCL_DBG_PRINTK(pstChnDebugInfo->u32Dbglev & MI_SCL_CHN_DBG_LOOP, 2505,
                          "maxValidinputNum %d, inputbufferinfo %p, chn bstart %d\n",
                          pstInputTask->u32MaxValidInputPortNum, pstInputTask->pastInputPortBufInfo[0],
                          pstChnRes->bStart);
        eTaskStatus = E_MI_SYS_TASK_DROP;
        goto EXIT;
    }

    if (pstOutputTask == NULL)
    {
        MI_SCL_DBG_PRINTK(pstChnDebugInfo->u32Dbglev & MI_SCL_CHN_DBG_LOOP, 2517, "output task %p \n", pstOutputTask);
        eTaskStatus = E_MI_SYS_TASK_DROP;
        pstChnDebugInfo->u32EnqueOutTaskNullCnt++;
        goto EXIT;
    }

    MI_SCL_GET_TIME_US(pstChnDebugInfo->stEnqueFuncDbg.u64EnterTime);

    if (pstMHALCMDQ == NULL)
    {
        pstInputTask->pInputTaskDrvPrivData = (void *)pstSclIsrAttr->u32FrameDoneCnt;
        pstOutputTask->pOutputTaskDrvPrivData = (void *)pstSclIsrAttr->u32FrameDoneCnt;
    }

    pstDevRes->pstCmdQInf = pstMHALCMDQ;

    if (_MI_SCL_IMPL_GetDmaTypeByBindType(pstInputRes->stBindSetting.u32BindMode, &pstInputRes->stBindModeInfo,
                                          pstInputTask->eRam, 0,
                                          pstInputTask->pastInputPortBufInfo[0]->stFrameData.ePhylayoutType,
                                          &eInputdmaType)
        != MI_SUCCESS)
    {
        DBG_ERR(2541, "Dev %d, chn %d, Inport %d, bindmode %d, eRam %d, lowlantency %d GetDmaType ERR \n",
                pstDevRes->devId, pstChnRes->chnId, 0, pstInputRes->stBindSetting.u32BindMode, pstOutputTask->eRam,
                pstOutputTask->au32LowLatenyParam[0]);
    }

    if (pstChnRes->eSrcSelect != E_MI_SCL_SRC_FROM_ISP_REALTIME
        && ((MHalPixelFormat_e)pstInputRes->eInputPixel != pstInputRes->stMhalSclInputDmaCfg.enFormat
            || pstInputRes->stMhalSclInputDmaCfg.enWdmaType != eInputdmaType))
    {
        pstInputRes->stMhalSclInputDmaCfg.enPort = E_MHAL_SCL_INPUT_PORT;
        pstInputRes->stMhalSclInputDmaCfg.enFormat = (MHalPixelFormat_e)pstInputRes->eInputPixel;
        pstInputRes->stMhalSclInputDmaCfg.enCompress = E_MHAL_COMPRESS_MODE_NONE;
        pstInputRes->stMhalSclInputDmaCfg.enWdmaType = eInputdmaType;
        DBG_KMSG(2554, "dev%d chn %d MHalVpeSclDmaPortConfig: eCompressMode: %d, ePixelFormat: %d, dmatype %d\n",
                 pstDevRes->devId, pstInputTask->u32ChnId, pstInputRes->stMhalSclInputDmaCfg.enCompress,
                 pstInputRes->stMhalSclInputDmaCfg.enFormat, pstInputRes->stMhalSclInputDmaCfg.enWdmaType);
        MHalVpeSclDmaPortConfig(pstChnRes->pSclCtx, &pstInputRes->stMhalSclInputDmaCfg);
    }

    if (pstInputRes->stInputRect.u16Width != pstInputRes->stMhalSclInputSizeCfg.u16Width
        || pstInputRes->stInputRect.u16Height != pstInputRes->stMhalSclInputSizeCfg.u16Height)
    {
        pstInputRes->stMhalSclInputSizeCfg.enPort = E_MHAL_SCL_INPUT_PORT;
        pstInputRes->stMhalSclInputSizeCfg.u16Width = pstInputRes->stInputRect.u16Width;
        pstInputRes->stMhalSclInputSizeCfg.u16Height = pstInputRes->stInputRect.u16Height;
        pstInputRes->stMhalSclInputSizeCfg.stCfg.enType = E_MHAL_VPE_SCL_FILTER_AUTO;
        DBG_KMSG(2568, "dev%d chn %d MHalVpeSclPortSizeConfig input:  res: %u*%u, filter type: %d \n",
                 pstDevRes->devId, pstInputTask->u32ChnId, pstInputRes->stMhalSclInputSizeCfg.u16Width,
                 pstInputRes->stMhalSclInputSizeCfg.u16Height, pstInputRes->stMhalSclInputSizeCfg.stCfg.enType);
        MHalVpeSclPortSizeConfig(pstChnRes->pSclCtx, &pstInputRes->stMhalSclInputSizeCfg);
    }

    if (pstInputRes->stBindSetting.u32BindMode == E_MI_SYS_BIND_TYPE_REALTIME && pstInputTask->u32RamSize
        && pstInputTask->pastInputPortBufInfo[0]->eBufType == E_MI_SYS_BUFDATA_FRAME)
    {
        MI_U32 u32YBuffSize = pstInputTask->u32RamSize * 2 / 3;

        pstInputFrameData = &pstInputTask->pastInputPortBufInfo[0]->stFrameData;
        pstInputFrameData->phyAddr[0] = pstInputTask->phyRamAddr;
        pstInputFrameData->phyAddr[1] =
            _MI_SCL_IMPL_IsYuv422(pstInputFrameData->ePixelFormat) ? 0 : pstInputFrameData->phyAddr[0] + u32YBuffSize;
        pstInputFrameData->u32BufSize = pstInputTask->u32RamSize;
    }

    if ((MHalVpeSclRotationType_e)pstChnRes->stSclChnParam.eRot != pstInputRes->stMhalSclRotCfg.enRotType
        && pstChnRes->eSrcSelect == E_MI_SCL_SRC_FROM_RDMA_ROT)
    {
        pstInputRes->stMhalSclRotCfg.enRotType = (MHalVpeSclRotationType_e)pstChnRes->stSclChnParam.eRot;
        DBG_KMSG(2590, "Dev%d, chn %d, MHalVpeSclRotationConfig %d \n", pstDevRes->devId, pstChnRes->chnId,
                 pstInputRes->stMhalSclRotCfg.enRotType);
        if (MHalVpeSclRotationConfig(pstChnRes->pSclCtx, &pstInputRes->stMhalSclRotCfg) != TRUE)
        {
            DBG_ERR(2592, "exec function failed\n");
        }
        else
        {
            DBG_INFO(2592, "exec function pass\n");
        }
    }

    for (portId = 0; portId < MI_SCL_OUTPUT_PORT_MAX_NUM; portId++)
    {
        MI_SCL_IMPL_OutputRes_t *pstSclOutputPortRes = &pstChnRes->stOutputPortRes[portId];

        if (pstOutputTask->pastOutputPortBufInfo[portId] != NULL)
        {
            pstSclOutputPortRes->stPortDebugInfo.u64GetOutputBufferCnt++;
            bHasOutBuf = TRUE;
            if (pstSclOutputPortRes->stBindSetting.u32BindMode == 0)
            {
                if (_MI_SCL_IMPL_GetBindTypeByTask(pstOutputTask->pastOutputPortBufInfo[portId]->stFrameData.ePhylayoutType,
                                                   &pstSclOutputPortRes->stBindSetting.u32BindMode)
                    != MI_SUCCESS)
                {
                    DBG_ERR(2609, "GET wdmatype err \n",
                            pstOutputTask->pastOutputPortBufInfo[portId]->stFrameData.ePhylayoutType);
                }
            }

            if (pstOutputTask->pastOutputPortBufInfo[portId]->stFrameData.u16Width
                    != pstSclOutputPortRes->stOutPutParam.stSCLOutputSize.u16Width
                || (pstOutputTask->pastOutputPortBufInfo[portId]->stFrameData.u16Height
                        != pstSclOutputPortRes->stOutPutParam.stSCLOutputSize.u16Height
                    && pstOutputTask->pastOutputPortBufInfo[portId]->stFrameData.u16RingBufRealTotalHeight
                           != pstSclOutputPortRes->stOutPutParam.stSCLOutputSize.u16Height))
            {
                DBG_WRN(2621, "Dev %d, chn %d, port %d, buffersize %dx%d, configsize %dx%d, invalid,drop \n",
                        pstDevRes->devId, pstChnRes->chnId, portId,
                        pstOutputTask->pastOutputPortBufInfo[portId]->stFrameData.u16Width,
                        pstOutputTask->pastOutputPortBufInfo[portId]->stFrameData.u16Height,
                        pstSclOutputPortRes->stOutPutParam.stSCLOutputSize.u16Width,
                        pstSclOutputPortRes->stOutPutParam.stSCLOutputSize.u16Height);
                pstOutputTask->bRewindOutputPortBuf[portId] = TRUE;
            }
        }
        else
        {
            if (pstSclOutputPortRes->bEnable == TRUE)
            {
                pstSclOutputPortRes->stPortDebugInfo.u64GetOutputBuffFailCnt++;
                bAllFrameRateCtl &= pstOutputTask->bOutputPortMaskedByFrmrateCtrl[portId];
            }
        }
    }

    if (bHasOutBuf == FALSE)
    {
        MI_SCL_DBG_PRINTK(pstChnDebugInfo->u32Dbglev & MI_SCL_CHN_DBG_LOOP, 2640,
                          "all output not get output buffer, drop \n");
        eTaskStatus = (bAllFrameRateCtl || pstInputRes->stBindSetting.u32BindMode == E_MI_SYS_BIND_TYPE_REALTIME)
                          ? E_MI_SYS_TASK_DROP
                          : E_MI_SYS_TASK_RETRY_LATER;
    }
    else
    {
        if (_MI_SCL_IMPL_Process(pstDevRes->devId, pstInputTask->u32ChnId, pstInputTask->pastInputPortBufInfo[0],
                                 pstOutputTask)
            != MI_SUCCESS)
        {
            DBG_ERR(2656, "Dev %d, chn %d, scl process fail \n", pstDevRes->devId, pstInputTask->u32ChnId);
            eTaskStatus = E_MI_SYS_TASK_DROP;
            goto EXIT;
        }


        if (pstChnRes->eSrcSelect == E_MI_SCL_SRC_FROM_YUV_REALTIME)
        {
            mi_sys_SetInputPortSidebandMsg(pstDevRes->hMiDev, pstChnRes->chnId, 0, 0, MI_SCL_SIDEBAND_MSG_ENQUEUE(TRUE));
        }

        MI_SCL_DBG_PRINTK(pstDevRes->stDevDbgAttr.u32Dbglev & MI_SCL_DEV_DBG_FLOW, 2656, "flow \n");
        eTaskStatus = E_MI_SYS_TASK_RUNING;
    }

EXIT:
    MI_SCL_GET_TIME_US(pstChnDebugInfo->stEnqueFuncDbg.u64DoneTime);
    MI_SCL_DBG_PRINTK(pstChnDebugInfo->u32Dbglev & MI_SCL_CHN_DBG_FUNC_TIME, 2663,
                      "enque %llu, Prepare->Enque time %llu \n",
                      (pstChnDebugInfo->stEnqueFuncDbg.u64DoneTime > pstChnDebugInfo->stEnqueFuncDbg.u64EnterTime)
                          ? (pstChnDebugInfo->stEnqueFuncDbg.u64DoneTime - pstChnDebugInfo->stEnqueFuncDbg.u64EnterTime)
                          : (pstChnDebugInfo->stEnqueFuncDbg.u64EnterTime - pstChnDebugInfo->stEnqueFuncDbg.u64DoneTime),
                      (pstChnDebugInfo->stEnqueFuncDbg.u64EnterTime > pstChnDebugInfo->stPrePareFuncDbg.u64DoneTime)
                          ? (pstChnDebugInfo->stEnqueFuncDbg.u64EnterTime - pstChnDebugInfo->stPrePareFuncDbg.u64DoneTime)
                          : (pstChnDebugInfo->stPrePareFuncDbg.u64DoneTime - pstChnDebugInfo->stEnqueFuncDbg.u64EnterTime));

    if (eTaskStatus == E_MI_SYS_TASK_DROP)
    {
        pstChnDebugInfo->u64DropTaskCnt++;
        MI_SCL_DBG_PRINTK(pstChnDebugInfo->u32Dbglev & MI_SCL_CHN_DBG_LOOP, 2670, "drop task cnt %llu \n",
                          pstChnDebugInfo->u64DropTaskCnt);
    }
    else if (eTaskStatus == E_MI_SYS_TASK_RUNING)
    {
        CamOsAtomicIncReturn(&pstChnRes->stAtomTask);
        for (portId = 0; portId < MI_SCL_OUTPUT_PORT_MAX_NUM; portId++)
        {
            MI_SCL_IMPL_OutputRes_t *pstSclOutputPortRes = &pstChnRes->stOutputPortRes[portId];

            if (pstOutputTask->pastOutputPortBufInfo[portId] != NULL && pstOutputTask->bRewindOutputPortBuf[portId] == FALSE
                && pstSclOutputPortRes->stBindSetting.u32BindMode == E_MI_SYS_BIND_TYPE_HW_AUTOSYNC)
            {
                if (pstDevRes->u32RingSclId == portId)
                {
                    pstDevRes->u32SquenceNumber = pstOutputTask->pastOutputPortBufInfo[portId]->u32SequenceNumber;
                }
                else if (pstDevRes->u32RingSclId > MI_SCL_OUTPUT_PORT_MAX_NUM)
                {
                    pstDevRes->u32SquenceNumber = pstOutputTask->pastOutputPortBufInfo[portId]->u32SequenceNumber;
                    pstDevRes->u32RingSclId = portId;
                }
                else
                {
                    DBG_ERR(2694, "scl ring only support same scl, have set scl %d, new set scl %d \n",
                            pstDevRes->u32RingSclId, portId);
                }
            }
        }
    }

    MI_SCL_CHN_UP_READ_BY_ID(2705, pstDevRes->devId, pstInputTask->u32ChnId);

    return eTaskStatus;
}

static MI_S32 _MI_SCL_IMPL_BarrierInputTask(struct MHAL_CMDQ_CmdqInterface_s *pstMHALCMDQ,
                                            mi_sys_ChnInputTaskInfo_t *pstInputTask,
                                            mi_sys_ChnOutputTaskInfo_t *pstOutputTask, void *pUsrData)
{
    MI_SCL_IMPL_DevRes_t *pstDevRes = (MI_SCL_IMPL_DevRes_t *)pUsrData;
    MI_SCL_IMPL_ChnRes_t *pstChnRes = NULL;
    MI_SCL_IMPL_ChnDbgInfo_t *pstChnDbgInfo = NULL;
    MI_U32 u32ChannelId = pstInputTask->u32ChnId;

    MI_SCL_DBG_PRINTK(pstDevRes->stDevDbgAttr.u32Dbglev & MI_SCL_DEV_DBG_FLOW, 2719, "flow \n");

    if (pstDevRes->devId >= MI_SCL_DEV_MAX_NUM || pstInputTask->u32ChnId >= MI_SCL_CHN_MAX_NUM)
    {
        DBG_ERR(2722, "devid %d Max devid %d,chnid %d Max chnid %d, no support \n", pstDevRes->devId,
                MI_SCL_DEV_MAX_NUM, pstInputTask->u32ChnId, MI_SCL_CHN_MAX_NUM);
        return E_MI_SYS_TASK_DROP;
    }

    MI_SCL_CHN_DOWN_READ_CHECK(2726, pstDevRes->devId, u32ChannelId, E_MI_SYS_TASK_DROP);

    pstChnRes = g_stSclModRes.stDevRes[pstDevRes->devId].pstChnRes[u32ChannelId];
    pstChnDbgInfo = &pstChnRes->stChnDbgInfo;

    MI_SCL_GET_TIME_US(pstChnDbgInfo->stBarierFuncDbg.u64EnterTime);
    pstChnDbgInfo->stBarierFuncDbg.u64Cnt++;

    if (pstChnRes->bUseDMA == TRUE)
    {
        if (MHalVpeSclSetWaitDone(pstChnRes->pSclCtx, pstMHALCMDQ, E_MHAL_VPE_WAITDONE_DMADONE) != TRUE)
        {
            DBG_ERR(2737, "exec function failed\n");
        }
        else
        {
            DBG_INFO(2737, "exec function pass\n");
        }
    }
    else
    {
        DBG_ERR(2741, "no Scl port enable\n");
    }

    MI_SCL_GET_TIME_US(pstChnDbgInfo->stBarierFuncDbg.u64DoneTime);
    MI_SCL_DBG_PRINTK(pstChnDbgInfo->u32Dbglev & MI_SCL_CHN_DBG_FUNC_TIME, 2745,
                      "Barrier CostTime %llu, Enque->Barrier time %llu \n",
                      (pstChnDbgInfo->stBarierFuncDbg.u64DoneTime > pstChnDbgInfo->stBarierFuncDbg.u64EnterTime)
                          ? (pstChnDbgInfo->stBarierFuncDbg.u64DoneTime - pstChnDbgInfo->stBarierFuncDbg.u64EnterTime)
                          : (pstChnDbgInfo->stBarierFuncDbg.u64EnterTime - pstChnDbgInfo->stBarierFuncDbg.u64DoneTime),
                      (pstChnDbgInfo->stBarierFuncDbg.u64EnterTime > pstChnDbgInfo->stEnqueFuncDbg.u64DoneTime)
                          ? (pstChnDbgInfo->stBarierFuncDbg.u64EnterTime - pstChnDbgInfo->stEnqueFuncDbg.u64DoneTime)
                          : (pstChnDbgInfo->stEnqueFuncDbg.u64DoneTime - pstChnDbgInfo->stBarierFuncDbg.u64EnterTime));

    MI_SCL_CHN_UP_READ_BY_ID(2749, pstDevRes->devId, u32ChannelId);

    return MI_SUCCESS;
}

static mi_sys_TaskStatus_e _MI_SCL_IMPL_CheckInputTaskStatus(MHAL_CMDQ_CmdqInterface_t *pstMHALCMDQ,
                                                             mi_sys_ChnInputTaskInfo_t *pstInputTask,
                                                             MI_U32 u32MillsecAfterTaskEnqueued, void *pUsrData)
{
    MI_SCL_IMPL_DevRes_t *pstDevRes = (MI_SCL_IMPL_DevRes_t *)pUsrData;
    MI_SCL_IMPL_ChnRes_t *pstChnRes = NULL;
    MI_SCL_IMPL_ChnDbgInfo_t *pstChnDebugInfo = NULL;
    mi_sys_TaskStatus_e eStatus = E_MI_SYS_TASK_RUNING;
    MI_SCL_IMPL_IsrAttr_t *pstSclIsrAttr = NULL;

    MI_SCL_DBG_PRINTK(pstDevRes->stDevDbgAttr.u32Dbglev & MI_SCL_DEV_DBG_FLOW, 2763, "flow \n");

    MI_SYS_BUG_ON(2765, !pstInputTask);
    if (pstDevRes->devId >= MI_SCL_DEV_MAX_NUM || pstInputTask->u32ChnId >= MI_SCL_CHN_MAX_NUM)
    {
        DBG_ERR(2768, "devid %d Max devid %d,chnid %d Max chnid %d, no support \n", pstDevRes->devId,
                MI_SCL_DEV_MAX_NUM, pstInputTask->u32ChnId, MI_SCL_CHN_MAX_NUM);
        return E_MI_SYS_TASK_DROP;
    }

    MI_SCL_CHN_DOWN_READ_CHECK(2772, pstDevRes->devId, pstInputTask->u32ChnId, E_MI_SYS_TASK_DROP);

    pstChnRes = g_stSclModRes.stDevRes[pstDevRes->devId].pstChnRes[pstInputTask->u32ChnId];
    pstChnDebugInfo = &pstChnRes->stChnDbgInfo;
    pstSclIsrAttr = &g_stSclModRes.stSclIsrAttr[pstChnRes->eSrcSelect];

    pstChnDebugInfo->stCheckInCnt.u64Cnt++;

    if (pstMHALCMDQ != NULL)
    {
        MI_U16 u16ReadFence = _MI_SCL_IMPL_ReadFence(pstMHALCMDQ);
        eStatus = _MI_SCL_IMPL_CheckFenceDone(u16ReadFence, pstInputTask->u16TaskFence) ? E_MI_SYS_TASK_DONE
                                                                                        : E_MI_SYS_TASK_RUNING;
    }
    else
    {
        MI_SCL_DBG_PRINTK(pstChnDebugInfo->u32Dbglev & MI_SCL_CHN_DBG_FENCE, 2794, "u32IsrNum %d, isrcnt %d \n",
                          pstInputTask->pInputTaskDrvPrivData, pstSclIsrAttr->u32FrameDoneCnt);
        eStatus = ((MI_U32)pstInputTask->pInputTaskDrvPrivData < pstSclIsrAttr->u32FrameDoneCnt) ? E_MI_SYS_TASK_DONE
                                                                                                 : E_MI_SYS_TASK_RUNING;
    }

    MI_SCL_CHN_UP_READ_BY_ID(2816, pstDevRes->devId, pstInputTask->u32ChnId);

    return eStatus;
}

static mi_sys_TaskStatus_e _MI_SCL_IMPL_DequeueInputTask(MHAL_CMDQ_CmdqInterface_t *pstMHALCMDQ,
                                                         mi_sys_ChnInputTaskInfo_t *pstInputTask, void *pUsrData)
{
    MI_SCL_IMPL_DevRes_t *pstDevRes = (MI_SCL_IMPL_DevRes_t *)pUsrData;
    MI_SCL_IMPL_ChnRes_t *pstChnRes = NULL;
    mi_sys_TaskStatus_e eStatus = E_MI_SYS_TASK_DONE;
    MI_SCL_IMPL_ChnDbgInfo_t *pstChnDebugInfo = NULL;
    MI_SCL_IMPL_InputRes_t *pstInputPortRes = NULL;

    MI_SYS_BUG_ON(2828, !pstInputTask);

    MI_SCL_DBG_PRINTK(pstDevRes->stDevDbgAttr.u32Dbglev & MI_SCL_DEV_DBG_FLOW, 2830, "flow \n");

    if (pstDevRes->devId >= MI_SCL_DEV_MAX_NUM || pstInputTask->u32ChnId >= MI_SCL_CHN_MAX_NUM)
    {
        DBG_ERR(2833, "devid %d Max devid %d,chnid %d Max chnid %d, no support \n", pstDevRes->devId,
                MI_SCL_DEV_MAX_NUM, pstInputTask->u32ChnId, MI_SCL_CHN_MAX_NUM);
        return E_MI_SYS_TASK_DROP;
    }

    MI_SCL_CHN_DOWN_READ_CHECK(2837, pstDevRes->devId, pstInputTask->u32ChnId, E_MI_SYS_TASK_DROP);

    pstChnRes = g_stSclModRes.stDevRes[pstDevRes->devId].pstChnRes[pstInputTask->u32ChnId];
    pstInputPortRes = &pstChnRes->stInputPortRes[0];
    pstChnDebugInfo = &pstChnRes->stChnDbgInfo;

    if (pstInputPortRes->stBindSetting.u32BindMode == E_MI_SYS_BIND_TYPE_FRAME_BASE)
    {
        if (pstChnDebugInfo->u16DumpTaskFileNum)
        {
            _MI_SCL_IMPL_WriteInTaskFile(pstDevRes->devId, pstInputTask);
        }
    }

    MI_SCL_CHN_UP_READ_BY_ID(2854, pstDevRes->devId, pstInputTask->u32ChnId);

    return eStatus;
}

static inline MI_U32 _MI_SCL_IMPL_ResetDevPass(MI_SYS_DRV_HANDLE hDrvHandle, struct MHAL_CMDQ_CmdqInterface_s *pstMHALCMDQ,
                                               void *pUsrData)
{
    if (g_bUseHwReset)
    {
        MI_SCL_IMPL_DevRes_t *pstDevRes = (MI_SCL_IMPL_DevRes_t *)pUsrData;
        MI_SCL_CHANNEL u32ChnId = 0;
        MI_SCL_IMPL_SourceSelect_e eSrcSelect = E_MI_SCL_SRC_FROM_INVALID;

        for (u32ChnId = 0; u32ChnId < MI_SCL_CHN_MAX_NUM; u32ChnId++)
        {
            MI_SCL_IMPL_ChnRes_t *pstChnRes = pstDevRes->pstChnRes[u32ChnId];

            if (pstChnRes != NULL && pstChnRes->pSclCtx != NULL && pstChnRes->eSrcSelect != eSrcSelect)
            {
                DBG_WRN(2874, "Dev%d srcselect %d reset\n", pstDevRes->devId, pstChnRes->eSrcSelect);
                MHalVpeSclReset(pstChnRes->pSclCtx);
                eSrcSelect = pstChnRes->eSrcSelect;
            }
        }
    }

    return MI_SUCCESS;
}

static mi_sys_TaskStatus_e _MI_SCL_IMPL_CheckOutputTaskStatus(MHAL_CMDQ_CmdqInterface_t *pstMHALCMDQ, mi_sys_ChnOutputTaskInfo_t *pstOutputTask,
                                                              MI_U32 u32MillsecAfterTaskEnqueued, void *pUsrData)
{
    MI_SCL_IMPL_DevRes_t *pstDevRes = (MI_SCL_IMPL_DevRes_t *)pUsrData;
    MI_SCL_IMPL_ChnRes_t *pstChnRes = NULL;
    mi_sys_TaskStatus_e eStatus = E_MI_SYS_TASK_RUNING;
    MI_BOOL bNeedDrop = FALSE;
    MI_SCL_IMPL_ChnDbgInfo_t *pstChnDebugInfo = NULL;
    MI_SCL_PORT portId = 0;
    MI_BOOL bPortLowLatencyDone = FALSE;
    MI_SCL_IMPL_IsrAttr_t *pstSclIsrAttr = NULL;

    MI_SCL_DBG_PRINTK(pstDevRes->stDevDbgAttr.u32Dbglev & MI_SCL_DEV_DBG_FLOW, 2899, "flow \n");

    MI_SYS_BUG_ON(2901, !pstOutputTask);

    if (pstDevRes->devId >= MI_SCL_DEV_MAX_NUM || pstOutputTask->u32ChnId >= MI_SCL_CHN_MAX_NUM)
    {
        DBG_ERR(2904, "devid %d Max devid %d,chnid %d Max chnid %d, no support \n", pstDevRes->devId, MI_SCL_DEV_MAX_NUM,
                pstOutputTask->u32ChnId, MI_SCL_CHN_MAX_NUM);
        return E_MI_SYS_TASK_DROP;
    }

    MI_SCL_CHN_DOWN_READ_CHECK(2908, pstDevRes->devId, pstOutputTask->u32ChnId, E_MI_SYS_TASK_DROP);

    pstChnRes = g_stSclModRes.stDevRes[pstDevRes->devId].pstChnRes[pstOutputTask->u32ChnId];

    pstSclIsrAttr = &g_stSclModRes.stSclIsrAttr[pstChnRes->eSrcSelect];
    pstChnDebugInfo = &pstChnRes->stChnDbgInfo;
    pstChnDebugInfo->stCheckOutCnt.u64Cnt++;

    for (portId = 0; portId < MI_SCL_OUTPUT_PORT_MAX_NUM; portId++)
    {
        if (pstSclIsrAttr->eSclIrqStatus & (E_MHAL_SCL_IRQ_MATCHLINE_0 << portId))
        {
            memset(pstChnRes->pstSclOutBuffConfig, 0, sizeof(MHalVpeSclOutputBufferConfig_t));

            MHalVpeSclGetActiveBuf(pstChnRes->pstSclOutBuffConfig);

            if (pstChnRes->pstSclOutBuffConfig->stCfg[portId].stBufferInfo.u64PhyAddr[0]
                == pstOutputTask->pastOutputPortBufInfo[portId]->stFrameData.phyAddr[0])
            {
                pstOutputTask->bOutputPortBufPartialDone[portId] = TRUE;
                pstOutputTask->pastOutputPortBufInfo[portId]->u64Pts = pstSclIsrAttr->u64FrameDoneTime;
                bPortLowLatencyDone = TRUE;
            }
        }
    }

    if (bPortLowLatencyDone)
    {
        eStatus = E_MI_SYS_TASK_PARTIAL_DONE;
    }
    else
    {
        bNeedDrop = _MI_SCL_IMPL_NeedDropTask(pstDevRes, pstChnRes, pstOutputTask);

        if (pstMHALCMDQ)
        {
            MI_U16 u16ReadFence = _MI_SCL_IMPL_ReadFence(pstMHALCMDQ);
            if (_MI_SCL_IMPL_CheckFenceDone(u16ReadFence, pstOutputTask->u16TaskFence))
            {
                if (bNeedDrop == TRUE)
                {
                    DBG_KMSG(2949, "scl irq status %d, drop framefence %d \n", pstSclIsrAttr->eSclIrqStatus,
                             pstOutputTask->u16TaskFence);
                    eStatus = E_MI_SYS_TASK_DROP;
                }
                else
                {
                    eStatus = E_MI_SYS_TASK_DONE;
                }
            }
            else
            {
                eStatus = E_MI_SYS_TASK_RUNING;
            }
            MI_SCL_DBG_PRINTK(pstChnDebugInfo->u32Dbglev & MI_SCL_CHN_DBG_FENCE, 2964, "readfence %d, taskfence %d, irqcnt %d \n",
                              u16ReadFence, pstOutputTask->u16TaskFence, pstSclIsrAttr->u32FrameDoneCnt);
        }
        else
        {
            MI_SCL_DBG_PRINTK(pstChnDebugInfo->u32Dbglev & MI_SCL_CHN_DBG_FENCE, 2969, "u32IsrNum %d, isrcnt %d \n",
                              (MI_U32)pstOutputTask->pOutputTaskDrvPrivData, pstSclIsrAttr->u32FrameDoneCnt);
            if ((MI_U32)pstOutputTask->pOutputTaskDrvPrivData < pstSclIsrAttr->u32FrameDoneCnt)
            {
                eStatus = E_MI_SYS_TASK_DONE;
            }
            else
            {
                eStatus = E_MI_SYS_TASK_RUNING;
            }

            if (bNeedDrop == TRUE)
            {
                DBG_KMSG(2982, "scl irq status %d, drop framefence %d \n", pstSclIsrAttr->eSclIrqStatus,
                         pstOutputTask->u16TaskFence);
                eStatus = E_MI_SYS_TASK_DROP;
            }
        }

        if (eStatus == E_MI_SYS_TASK_DONE)
        {
            if (pstChnDebugInfo->u16DumpTaskFileNum)
            {
                _MI_SCL_IMPL_WriteOutTaskFile(pstDevRes->devId, pstOutputTask);
            }
        }
        else if (eStatus == E_MI_SYS_TASK_RUNING)
        {
            if (u32MillsecAfterTaskEnqueued > 3000)
            {
                DBG_WRN(3002, "Dev%d NO frame done  more than 3 seconds!!!\n", pstDevRes->devId);
            }
        }
        else if (eStatus == E_MI_SYS_TASK_DROP)
        {
            pstChnDebugInfo->u64DropTaskCnt++;
            MI_SCL_DBG_PRINTK(pstChnDebugInfo->u32Dbglev & MI_SCL_CHN_DBG_LOOP, 3011, "Drop task cnt %llu \n",
                              pstChnDebugInfo->u64DropTaskCnt);
        }
    }

    if (pstChnRes->pfnDirectBuffCB && pstDevRes->devId == 3
        && pstChnRes->chnId == 33
        && pstOutputTask->pastOutputPortBufInfo[0]
        && pstOutputTask->pastOutputPortBufInfo[0]->eBufType == E_MI_SYS_BUFDATA_FRAME)
    {
        MI_SYS_FrameData_t *pstFrameData = &pstOutputTask->pastOutputPortBufInfo[0]->stFrameData;
        MI_SCL_DirectBuf_t stDirectBuff;

        memset(&stDirectBuff, 0, sizeof(MI_SCL_DirectBuf_t));
        stDirectBuff.phyAddr[0] = pstFrameData->phyAddr[0];
        stDirectBuff.phyAddr[1] = pstFrameData->phyAddr[1];
        stDirectBuff.ePixelFormat = pstFrameData->ePixelFormat;
        stDirectBuff.u32BuffSize = pstFrameData->u32BufSize;
        stDirectBuff.u32Width = pstFrameData->u16Width;
        stDirectBuff.u32Height = pstFrameData->u16Height;

        pstChnRes->pfnDirectBuffCB(&stDirectBuff, eStatus);
    }

    MI_SCL_CHN_UP_READ_BY_ID(3033, pstDevRes->devId, pstOutputTask->u32ChnId);

    return eStatus;
}

static void _MI_SCL_IMPL_RewindStaleOutput(MI_SCL_IMPL_ChnRes_t *pstChnRes, mi_sys_ChnOutputTaskInfo_t *pstOutputTask)
{
    MI_SCL_PORT portId;

    for (portId = 0; portId < MI_SCL_OUTPUT_PORT_MAX_NUM; portId++)
    {
        MI_SCL_IMPL_OutputRes_t *pstPortRes = &pstChnRes->stOutputPortRes[portId];
        MI_SCL_OutPortParam_t *pstParam = &pstPortRes->stOutPutParam;
        MI_SYS_BufInfo_t *pstBufInfo = pstOutputTask->pastOutputPortBufInfo[portId];

        if (pstBufInfo == NULL || pstBufInfo->stFrameData.ePhylayoutType != NORMAL_FRAME_DATA)
        {
            continue;
        }

        if (pstPortRes->bEnable != TRUE || pstBufInfo->stFrameData.u16Width != pstParam->stSCLOutputSize.u16Width
            || pstBufInfo->stFrameData.u16Height != pstParam->stSCLOutputSize.u16Height
            || pstBufInfo->stFrameData.ePixelFormat != pstParam->ePixelFormat)
        {
            DBG_WRN(885, "chn %d port %d enable %d, config %dx%d pixel %d, buffer %dx%d pixel %d, rewind \n", pstChnRes->chnId, portId,
                    pstPortRes->bEnable, pstParam->stSCLOutputSize.u16Width, pstParam->stSCLOutputSize.u16Height, pstParam->ePixelFormat,
                    pstBufInfo->stFrameData.u16Width, pstBufInfo->stFrameData.u16Height, pstBufInfo->stFrameData.ePixelFormat);
            pstOutputTask->bRewindOutputPortBuf[portId] = TRUE;
        }
    }
}

static mi_sys_TaskStatus_e _MI_SCL_IMPL_DequeueOutputTask(MHAL_CMDQ_CmdqInterface_t *pstMHALCMDQ, mi_sys_ChnOutputTaskInfo_t *pstOutputTask,
                                                          void *pUsrData)
{
    MI_SCL_IMPL_ChnRes_t *pstChnRes = NULL;
    MI_SCL_IMPL_DevRes_t *pstDevRes = (MI_SCL_IMPL_DevRes_t *)pUsrData;
    MI_U8 u8PortId = 0;
    mi_sys_TaskStatus_e eTaskStatus = E_MI_SYS_TASK_DONE;
    MI_SCL_IMPL_ChnDbgInfo_t *pstChnDebugInfo = NULL;
    MI_SCL_IMPL_IsrAttr_t *pstSclIsrAttr = NULL;

    MI_SCL_DBG_PRINTK(pstDevRes->stDevDbgAttr.u32Dbglev & MI_SCL_DEV_DBG_FLOW, 3048, "flow \n");

    MI_SYS_BUG_ON(3050, !pstOutputTask);

    if (pstDevRes->devId >= MI_SCL_DEV_MAX_NUM || pstOutputTask->u32ChnId >= MI_SCL_CHN_MAX_NUM)
    {
        DBG_ERR(3053, "devid %d Max devid %d,chnid %d Max chnid %d, no support \n", pstDevRes->devId, MI_SCL_DEV_MAX_NUM,
                pstOutputTask->u32ChnId, MI_SCL_CHN_MAX_NUM);
        return E_MI_SYS_TASK_DROP;
    }

    MI_SCL_CHN_DOWN_READ_CHECK(3057, pstDevRes->devId, pstOutputTask->u32ChnId, E_MI_SYS_TASK_DROP);

    pstChnRes = g_stSclModRes.stDevRes[pstDevRes->devId].pstChnRes[pstOutputTask->u32ChnId];

    pstSclIsrAttr = &g_stSclModRes.stSclIsrAttr[pstChnRes->eSrcSelect];
    pstChnDebugInfo = &pstChnRes->stChnDbgInfo;
    if (0 == CamOsAtomicRead(&pstChnRes->stAtomTask))
    {
        DBG_ERR(3066, "%s atom==0, no enque, drop task\n", __FUNCTION__);
        eTaskStatus = E_MI_SYS_TASK_DROP;
    }
    else
    {
        MI_RGN_ChnPort_t stRgnChnPort;

        for (u8PortId = 0; u8PortId < MI_SCL_OUTPUT_PORT_MAX_NUM; u8PortId++)
        {
            if (pstOutputTask->pastOutputPortBufInfo[u8PortId]
                && !pstOutputTask->bRewindOutputPortBuf[u8PortId])
            {
                stRgnChnPort.eModId = E_MI_MODULE_ID_SCL;
                stRgnChnPort.s32ChnId = pstOutputTask->u32ChnId;
                stRgnChnPort.s32DevId = pstDevRes->devId;
                stRgnChnPort.s32PortId = u8PortId;

                if (MI_SUCCESS != mi_rgn_NotifyFrameDone(&stRgnChnPort))
                {
                    DBG_ERR(3085, " mi_rgn_NotifyFenceDone failed.\n");
                }
            }
        }

        _MI_SCL_IMPL_RewindStaleOutput(pstChnRes, pstOutputTask);

        pstChnDebugInfo->stDequeFuncDbg.u64Cnt++;
        MI_SCL_GET_TIME_US(pstChnDebugInfo->stDequeFuncDbg.u64EnterTime);

        _MI_SCL_IMPL_DebugGetBufCnt(pstDevRes->devId, pstOutputTask);

        CamOsAtomicDecReturn(&pstChnRes->stAtomTask);

        if (0 == CamOsAtomicRead(&pstChnRes->stAtomTask))
        {
            pstChnDebugInfo->u32Atom0Cnt++;
        }

        for (u8PortId = 0; u8PortId < MI_SCL_OUTPUT_PORT_MAX_NUM; u8PortId++)
        {
            if (pstOutputTask->pastOutputPortBufInfo[u8PortId]
                && !pstOutputTask->bRewindOutputPortBuf[u8PortId])
            {
                MI_SCL_IMPL_OutputRes_t *pstSclOutputPortRes = &pstChnRes->stOutputPortRes[u8PortId];
                MI_SYS_FrameData_t *pstFrameData = &pstOutputTask->pastOutputPortBufInfo[u8PortId]->stFrameData;
                MI_SCL_IMPL_PortDebugInfo_t *pstPortDebugInfo = &pstSclOutputPortRes->stPortDebugInfo;

                _MI_SCL_IMPL_GetQpHistogram(pstChnRes, u8PortId);
                pstFrameData->stFrameIspInfo.eType = E_MI_SYS_FRAME_ISP_INFO_TYPE_GLOBAL_GRADIENT;
                pstFrameData->stFrameIspInfo.uIspInfo.u32GlobalGradient = pstSclOutputPortRes->u32QpHistogram;

                DBG_INFO(3117, "portid %d, GlobalGradient %d \n", u8PortId, pstFrameData->stFrameIspInfo.uIspInfo.u32GlobalGradient);

                if (pstOutputTask->pastOutputPortBufInfo[u8PortId]->u64Pts == (MI_U64)-1)
                {
                    MI_U64 u64PtsInterval;

                    pstOutputTask->pastOutputPortBufInfo[u8PortId]->u64Pts = pstSclIsrAttr->u64FrameDoneTime;
                    u64PtsInterval = pstOutputTask->pastOutputPortBufInfo[u8PortId]->u64Pts - pstPortDebugInfo->u64LastPts;
                    if ((pstPortDebugInfo->u64PtsIntervalMaxUs && u64PtsInterval > pstPortDebugInfo->u64PtsIntervalMaxUs)
                        || u64PtsInterval < pstPortDebugInfo->u64PtsIntervalMinUs)
                    {
                        DBG_WRN(3128, "Dev %d chn%d port %d, Pts IntervalTh(%llu, %llu), cur Pts %llu, over range \n",
                                pstDevRes->devId, pstOutputTask->u32ChnId, u8PortId, pstPortDebugInfo->u64PtsIntervalMaxUs,
                                pstPortDebugInfo->u64PtsIntervalMinUs, u64PtsInterval);
                    }
                    pstPortDebugInfo->u64LastPts = pstOutputTask->pastOutputPortBufInfo[u8PortId]->u64Pts;
                }

                if (pstPortDebugInfo->phyPatternAddr)
                {
                    if (pstFrameData->u32BufSize == pstPortDebugInfo->u32PatternSize)
                    {
                        mi_sys_MemcpyPa(pstFrameData->phyAddr[0], pstPortDebugInfo->phyPatternAddr, pstFrameData->u32BufSize);
                    }
                    else
                    {
                        MI_U16 j = 0;
                        MI_U16 u16CopyStride = (pstFrameData->u32Stride[0] > pstPortDebugInfo->u16PatternStride)
                                                   ? pstPortDebugInfo->u16PatternStride
                                                   : pstFrameData->u32Stride[0];
                        MI_U16 u16CopyHeight = (pstFrameData->u16Height > pstPortDebugInfo->u16PatternH)
                                                   ? pstPortDebugInfo->u16PatternH
                                                   : pstFrameData->u16Height;
                        MI_PHY phyPatternUVAddr =
                            pstPortDebugInfo->phyPatternAddr + pstPortDebugInfo->u16PatternW * pstPortDebugInfo->u16PatternH;

                        CamOsPrintf("copy stride %d, height %d \n", u16CopyStride, u16CopyHeight);
                        for (j = 0; j < u16CopyHeight; j++)
                        {
                            mi_sys_MemcpyPa(pstFrameData->phyAddr[0] + pstFrameData->u32Stride[0] * j,
                                            pstPortDebugInfo->phyPatternAddr + j * pstPortDebugInfo->u16PatternStride, u16CopyStride);
                        }

                        if (pstFrameData->ePixelFormat == E_MI_SYS_PIXEL_FRAME_YUV_SEMIPLANAR_420)
                        {
                            for (j = 0; j < u16CopyHeight / 2; j++)
                            {
                                mi_sys_MemcpyPa(pstFrameData->phyAddr[1] + pstFrameData->u32Stride[0] * j,
                                                phyPatternUVAddr + j * pstPortDebugInfo->u16PatternStride, u16CopyStride);
                            }
                        }
                    }
                }

                MI_SCL_DBG_PRINTK(pstChnDebugInfo->u32Dbglev & MI_SCL_CHN_DBG_BUFFER, 3171,
                                  "scl realpass free port %d, addr[0x%llx, 0x%llx, 0x%llx] \n", u8PortId, pstFrameData->phyAddr[0],
                                  pstFrameData->phyAddr[1], pstFrameData->phyAddr[2]);

                _MI_SCL_IMPL_ProtectOutBuffer(pstOutputTask->pastOutputPortBufInfo[u8PortId], pstPortDebugInfo, FALSE);
            }
        }

        MI_SCL_DBG_PRINTK(pstChnDebugInfo->u32Dbglev & MI_SCL_CHN_DBG_PTS, 3180, "ChnID %d,sclreal pass PTS = %llu\n", pstChnRes->chnId,
                          pstSclIsrAttr->u64FrameDoneTime);

        eTaskStatus = E_MI_SYS_TASK_DONE;
    }

    MI_SCL_GET_TIME_US(pstChnDebugInfo->stDequeFuncDbg.u64DoneTime);
    MI_SCL_DBG_PRINTK(pstChnDebugInfo->u32Dbglev & MI_SCL_CHN_DBG_FUNC_TIME, 3188, "deque output CostTime %llu, Barrier->Deque time %llu \n",
                      MI_SCL_TIME_DIFF(pstChnDebugInfo->stDequeFuncDbg.u64DoneTime, pstChnDebugInfo->stDequeFuncDbg.u64EnterTime),
                      MI_SCL_TIME_DIFF(pstChnDebugInfo->stDequeFuncDbg.u64EnterTime, pstChnDebugInfo->stBarierFuncDbg.u64DoneTime));

    MI_SCL_CHN_UP_READ_BY_ID(3192, pstDevRes->devId, pstOutputTask->u32ChnId);

    return eTaskStatus;
}

static MI_BOOL _MI_SCL_IMPL_NeedIndividualWorkThread(MI_SYS_DRV_HANDLE hDrvHandle, MI_U32 *pu32DummySyncRegAddr, void *pUsrData)
{
    return TRUE;
}

static MI_BOOL _MI_SCL_IMPL_RejectCmdq(MI_SYS_DRV_HANDLE hDrvHandle, MI_U32 u32PassId, MI_U32 *pu32CmdqSize, void *pUsrData)
{
    MI_BOOL bRejectCmdq = TRUE;
    MI_SCL_IMPL_DevRes_t *pstDevRes = (MI_SCL_IMPL_DevRes_t *)pUsrData;

    if (pstDevRes->stDevDbgAttr.bUseCmdq == TRUE)
    {
        *pu32CmdqSize = u32CMDQ_SIZE;
        bRejectCmdq = FALSE;
    }
    else
    {
        bRejectCmdq = TRUE;
    }

    return bRejectCmdq;
}

static inline MI_S32 _MI_SCL_IMPL_FreeIrq(MI_U32 u32IrqNum, void *pUserData)
{
    CamOsIrqFree(u32IrqNum, pUserData);
    return MI_SUCCESS;
}

static MI_S32 _MI_SCL_IMPL_OnGetInputPortBindCapability(MI_SYS_DRV_HANDLE hDrvHandle, mi_sys_BindChnPort_t *pstChnCurInputPort,
                                                        mi_sys_BindChnPort_t *pstChnPeerOutputPort, mi_sys_PortBindCaps_t *pstPortBindCaps,
                                                        void *pUsrData)
{
    MI_SCL_IMPL_ChnRes_t *pstChnRes = NULL;

    MI_SYS_BUG_ON(3240, pstPortBindCaps == NULL);

    if (pstChnCurInputPort->u32DevId >= MI_SCL_DEV_MAX_NUM || g_stSclModRes.stDevRes[pstChnCurInputPort->u32DevId].bCreate != TRUE
        || pstChnCurInputPort->u32ChnId >= MI_SCL_CHN_MAX_NUM
        || g_stSclModRes.stDevRes[pstChnCurInputPort->u32DevId].pstChnRes[pstChnCurInputPort->u32ChnId] == NULL
        || g_stSclModRes.stDevRes[pstChnCurInputPort->u32DevId].pstChnRes[pstChnCurInputPort->u32ChnId]->bCreate != TRUE)
    {
        DBG_ERR(3248, "Dev%d, chn%d, not create \n", pstChnCurInputPort->u32DevId, pstChnCurInputPort->u32ChnId);
        return MI_ERR_SCL_INVALID_DEVID;
    }

    pstChnRes = g_stSclModRes.stDevRes[pstChnCurInputPort->u32DevId].pstChnRes[pstChnCurInputPort->u32ChnId];
    if (pstChnRes->eSrcSelect == E_MI_SCL_SRC_FROM_ISP_REALTIME || pstChnRes->eSrcSelect == E_MI_SCL_SRC_FROM_YUV_REALTIME)
    {
        pstPortBindCaps->u32ExtSupportedBindMode = E_MI_SYS_BIND_TYPE_REALTIME;
    }
    else if (pstChnRes->eSrcSelect == E_MI_SCL_SRC_FROM_RDMA0 || pstChnRes->eSrcSelect == E_MI_SCL_SRC_FROM_RDMA1)
    {
        pstPortBindCaps->u32ExtSupportedBindMode = E_MI_SYS_BIND_TYPE_FRAME_BASE | E_MI_SYS_BIND_TYPE_REALTIME;
    }
    else if (pstChnRes->eSrcSelect == E_MI_SCL_SRC_FROM_RDMA_ROT)
    {
        pstPortBindCaps->u32ExtSupportedBindMode = E_MI_SYS_BIND_TYPE_FRAME_BASE;
    }
    else
    {
        DBG_ERR(3269, "dev%d,chn %d src%d get input bind capability %d err\n", pstChnCurInputPort->u32DevId,
                pstChnCurInputPort->u32ChnId, pstChnRes->eSrcSelect, pstPortBindCaps->u32ExtSupportedBindMode);
    }

    return MI_SUCCESS;
}

static inline MI_S32 _MI_SCL_IMPL_OnGetOutputPortBindCapability(MI_SYS_DRV_HANDLE hDrvHandle, mi_sys_BindChnPort_t *pstChnCurOutputPort,
                                                                mi_sys_BindChnPort_t *pstChnPeerInputPort, mi_sys_PortBindCaps_t *pstPortBindCaps,
                                                                void *pUsrData)
{
    MI_SYS_BUG_ON(3281, pstPortBindCaps == NULL);

    pstPortBindCaps->u32ExtSupportedBindMode =
        E_MI_SYS_BIND_TYPE_FRAME_BASE | E_MI_SYS_BIND_TYPE_REALTIME | E_MI_SYS_BIND_TYPE_HW_AUTOSYNC | E_MI_SYS_BIND_TYPE_HW_RING;

    return MI_SUCCESS;
}

static MI_S32 _MI_SCL_IMPL_OnBindInputPort(MI_SYS_DRV_HANDLE hDrvHandle, mi_sys_BindChnPort_t *pstChnCurInputPort,
                                           mi_sys_BindChnPort_t *pstChnPeerOutputPort, mi_sys_BindSetting_t *pstBindSetting, void *pUsrData)
{
    DBG_KMSG(3297, "input(%d-%d-%d-%d), output(%d-%d-%d-%d), bindtype %d\n", pstChnCurInputPort->eModId, pstChnCurInputPort->u32DevId,
             pstChnCurInputPort->u32ChnId, pstChnCurInputPort->u32PortId, pstChnPeerOutputPort->eModId, pstChnPeerOutputPort->u32DevId,
             pstChnPeerOutputPort->u32ChnId, pstChnPeerOutputPort->u32PortId, pstBindSetting->u32BindMode);

    if (pstChnCurInputPort->u32DevId < MI_SCL_DEV_MAX_NUM && g_stSclModRes.stDevRes[pstChnCurInputPort->u32DevId].bCreate == TRUE
        && pstChnCurInputPort->u32ChnId < MI_SCL_CHN_MAX_NUM
        && g_stSclModRes.stDevRes[pstChnCurInputPort->u32DevId].pstChnRes[pstChnCurInputPort->u32ChnId]
        && g_stSclModRes.stDevRes[pstChnCurInputPort->u32DevId].pstChnRes[pstChnCurInputPort->u32ChnId]->bCreate == TRUE
        && pstChnCurInputPort->u32PortId < MI_SCL_INPUT_PORT_MAX_NUM)
    {
        MI_SCL_IMPL_DevRes_t *pstDevRes = &g_stSclModRes.stDevRes[pstChnCurInputPort->u32DevId];
        MI_SCL_IMPL_ChnRes_t *pstChnRes = pstDevRes->pstChnRes[pstChnCurInputPort->u32ChnId];

        if (pstBindSetting->u32BindMode == E_MI_SYS_BIND_TYPE_REALTIME)
        {
            if (pstChnRes->eSrcSelect == E_MI_SCL_SRC_FROM_RDMA0 || pstChnRes->eSrcSelect == E_MI_SCL_SRC_FROM_RDMA1)
            {
                if (pstChnPeerOutputPort->eModId != E_MI_MODULE_ID_JPD)
                {
                    DBG_ERR(3316, "Dev%d srcselect %d inputbind mode %d, only Support realtime bind from JPD \n", pstDevRes->devId,
                            pstChnRes->eSrcSelect, pstChnPeerOutputPort->eModId);
                    return MI_ERR_SCL_ILLEGAL_PARAM;
                }
                pstDevRes->bUsePreDevSram = TRUE;
                pstDevRes->u32UsePreDevSramChnNum++;
            }
            else if (pstChnRes->eSrcSelect == E_MI_SCL_SRC_FROM_ISP_REALTIME)
            {
                if (pstChnPeerOutputPort->eModId != E_MI_MODULE_ID_ISP && pstChnPeerOutputPort->u32PortId != 0)
                {
                    DBG_ERR(3329,
                            "Dev%d srcselect %d inputbind mode %d, outputport%d, only Support realtime bind from mi_isp output port0 \n",
                            pstDevRes->devId, pstChnRes->eSrcSelect, pstChnPeerOutputPort->eModId, pstChnPeerOutputPort->u32PortId);
                    return MI_ERR_SCL_ILLEGAL_PARAM;
                }
            }
            else if (pstChnRes->eSrcSelect == E_MI_SCL_SRC_FROM_YUV_REALTIME)
            {
                if (pstChnPeerOutputPort->eModId != E_MI_MODULE_ID_VIF)
                {
                    DBG_ERR(3342, "Dev%d srcselect %d inputbind mode %d, outputport%d, only Support realtime bind from mi_vif\n",
                            pstDevRes->devId, pstChnRes->eSrcSelect, pstChnPeerOutputPort->eModId, pstChnPeerOutputPort->u32PortId);
                    return MI_ERR_SCL_ILLEGAL_PARAM;
                }
            }
        }
        else if (pstBindSetting->u32BindMode == E_MI_SYS_BIND_TYPE_FRAME_BASE)
        {
            if (pstChnRes->eSrcSelect != E_MI_SCL_SRC_FROM_RDMA0 && pstChnRes->eSrcSelect != E_MI_SCL_SRC_FROM_RDMA1
                && pstChnRes->eSrcSelect != E_MI_SCL_SRC_FROM_RDMA_ROT)
            {
                DBG_ERR(3356, "Dev %d, srcSelect %d no support framemode bind \n", pstDevRes->devId, pstChnRes->eSrcSelect);
                return MI_ERR_SCL_ILLEGAL_PARAM;
            }
        }

        pstChnRes->stInputPortRes[0].stBindModeInfo = *pstChnPeerOutputPort;
        pstChnRes->stInputPortRes[0].stBindSetting = *pstBindSetting;
    }
    else
    {
        DBG_ERR(3365, "scl dev%d chn %d, port %d not support or created\n", pstChnCurInputPort->u32DevId, pstChnCurInputPort->u32ChnId,
                pstChnCurInputPort->u32PortId);
    }

    return MI_SUCCESS;
}

static MI_S32 _MI_SCL_IMPL_OnUnBindInputPort(MI_SYS_DRV_HANDLE hDrvHandle, mi_sys_BindChnPort_t *pstChnCurInputPort,
                                             mi_sys_BindChnPort_t *pstChnPeerOutputPort, void *pUsrData)
{
    DBG_KMSG(3375, "input(%d-%d-%d-%d), output(%d-%d-%d-%d)\n", pstChnCurInputPort->eModId, pstChnCurInputPort->u32DevId,
             pstChnCurInputPort->u32ChnId, pstChnCurInputPort->u32PortId, pstChnPeerOutputPort->eModId, pstChnPeerOutputPort->u32DevId,
             pstChnPeerOutputPort->u32ChnId, pstChnPeerOutputPort->u32PortId);

    if (pstChnCurInputPort->u32DevId < MI_SCL_DEV_MAX_NUM && g_stSclModRes.stDevRes[pstChnCurInputPort->u32DevId].bCreate == TRUE
        && pstChnCurInputPort->u32ChnId < MI_SCL_CHN_MAX_NUM
        && g_stSclModRes.stDevRes[pstChnCurInputPort->u32DevId].pstChnRes[pstChnCurInputPort->u32ChnId]
        && g_stSclModRes.stDevRes[pstChnCurInputPort->u32DevId].pstChnRes[pstChnCurInputPort->u32ChnId]->bCreate == TRUE
        && pstChnCurInputPort->u32PortId < MI_SCL_INPUT_PORT_MAX_NUM)
    {
        MI_SCL_IMPL_DevRes_t *pstDevRes = &g_stSclModRes.stDevRes[pstChnCurInputPort->u32DevId];
        MI_SCL_IMPL_ChnRes_t *pstChnRes = pstDevRes->pstChnRes[pstChnCurInputPort->u32ChnId];

        pstDevRes->u8InitAtomValue = 4;

        if (pstChnPeerOutputPort->eModId == E_MI_MODULE_ID_JPD)
        {
            if (pstDevRes->u32UsePreDevSramChnNum)
            {
                pstDevRes->u32UsePreDevSramChnNum--;
            }
            if (pstDevRes->u32UsePreDevSramChnNum == 0)
            {
                pstDevRes->bUsePreDevSram = FALSE;
            }
        }

        memset(&pstChnRes->stInputPortRes[0].stBindModeInfo, 0, sizeof(mi_sys_BindChnPort_t));
        memset(&pstChnRes->stInputPortRes[0].stBindSetting, 0, sizeof(mi_sys_BindSetting_t));
    }
    else
    {
        DBG_WRN(3408, "dev%d chn %d, port %d not support or created \n", pstChnCurInputPort->u32DevId, pstChnCurInputPort->u32ChnId,
                pstChnCurInputPort->u32PortId);
    }

    return MI_SUCCESS;
}

static MI_S32 _MI_SCL_IMPL_OnBindOutputPort(MI_SYS_DRV_HANDLE hDrvHandle, mi_sys_BindChnPort_t *pstChnCurOutputPort,
                                            mi_sys_BindChnPort_t *pstChnPeerInputPort, mi_sys_BindSetting_t *pstBindSetting, void *pUsrData)
{
    DBG_KMSG(3419, "input(%d-%d-%d-%d), output(%d-%d-%d-%d), bindtype %d\n", pstChnPeerInputPort->eModId, pstChnPeerInputPort->u32DevId,
             pstChnPeerInputPort->u32ChnId, pstChnPeerInputPort->u32PortId, pstChnCurOutputPort->eModId, pstChnCurOutputPort->u32DevId,
             pstChnCurOutputPort->u32ChnId, pstChnCurOutputPort->u32PortId, pstBindSetting->u32BindMode);

    if ((pstBindSetting->u32BindMode == E_MI_SYS_BIND_TYPE_REALTIME || pstBindSetting->u32BindMode == E_MI_SYS_BIND_TYPE_HW_AUTOSYNC
         || pstBindSetting->u32BindMode == E_MI_SYS_BIND_TYPE_HW_RING)
        && pstChnPeerInputPort->eModId != E_MI_MODULE_ID_VENC)
    {
        DBG_ERR(3432, "port %d, peer module %d, only  realtime connect to venc \n", pstChnCurOutputPort->u32PortId,
                pstChnPeerInputPort->eModId);
    }

    if (pstChnCurOutputPort->u32DevId < MI_SCL_DEV_MAX_NUM && g_stSclModRes.stDevRes[pstChnCurOutputPort->u32DevId].bCreate == TRUE
        && pstChnCurOutputPort->u32ChnId < MI_SCL_CHN_MAX_NUM
        && g_stSclModRes.stDevRes[pstChnCurOutputPort->u32DevId].pstChnRes[pstChnCurOutputPort->u32ChnId]
        && g_stSclModRes.stDevRes[pstChnCurOutputPort->u32DevId].pstChnRes[pstChnCurOutputPort->u32ChnId]->bCreate == TRUE
        && pstChnCurOutputPort->u32PortId < MI_SCL_OUTPUT_PORT_MAX_NUM)
    {
        MI_SCL_IMPL_OutputRes_t *pstOutputPortRes = &g_stSclModRes.stDevRes[pstChnCurOutputPort->u32DevId]
                                                         .pstChnRes[pstChnCurOutputPort->u32ChnId]
                                                         ->stOutputPortRes[pstChnCurOutputPort->u32PortId];

        pstOutputPortRes->stBindModeInfo = *pstChnPeerInputPort;
        pstOutputPortRes->stBindSetting = *pstBindSetting;

        if (pstBindSetting->u32BindMode == E_MI_SYS_BIND_TYPE_REALTIME
            && pstChnPeerInputPort->eModId == E_MI_MODULE_ID_VENC)
        {
            if (pstOutputPortRes->u8SclId >= MI_SCL_HWSCL_MAX_NUM)
            {
                DBG_ERR(3453, "Dev %d, chn %d, port %d, sclid %d pixel %d err \n", pstChnCurOutputPort->u32DevId,
                        pstChnCurOutputPort->u32ChnId, pstChnCurOutputPort->u32PortId, pstOutputPortRes->u8SclId,
                        pstOutputPortRes->stOrigOutPutParam.ePixelFormat);
            }
            else if (pstChnPeerInputPort->u32DevId == 8)
            {
                MI_SCL_IMPL_DevRes_t *pstDevRes = &g_stSclModRes.stDevRes[pstChnCurOutputPort->u32DevId];
                MI_U32 u32SramSize = 0;

                pstDevRes->u8InitAtomValue = 1;
                MI_SCL_IMPL_GetSclSramSize(pstOutputPortRes->stOrigOutPutParam.ePixelFormat,
                                           pstOutputPortRes->stOrigOutPutParam.stSCLOutputSize.u16Width, &u32SramSize);
                if (pstDevRes->u32MaxSclSramSize[pstOutputPortRes->u8SclId] < u32SramSize)
                {
                    pstDevRes->u32MaxSclSramSize[pstOutputPortRes->u8SclId] = u32SramSize;
                }
            }
        }
    }
    else
    {
        DBG_ERR(3477, "scl dev%d chn %d, port %d not support or created\n", pstChnCurOutputPort->u32DevId, pstChnCurOutputPort->u32ChnId,
                pstChnCurOutputPort->u32PortId);
    }

    return MI_SUCCESS;
}

static MI_S32 _MI_SCL_IMPL_OnUnBindOutputPort(MI_SYS_DRV_HANDLE hDrvHandle, mi_sys_BindChnPort_t *pstChnCurOutputPort,
                                              mi_sys_BindChnPort_t *pstChnPeerInputPort, void *pUsrData)
{
    DBG_KMSG(3487, "input(%d-%d-%d-%d), output(%d-%d-%d-%d)\n", pstChnPeerInputPort->eModId, pstChnPeerInputPort->u32DevId,
             pstChnPeerInputPort->u32ChnId, pstChnPeerInputPort->u32PortId, pstChnCurOutputPort->eModId, pstChnCurOutputPort->u32DevId,
             pstChnCurOutputPort->u32ChnId, pstChnCurOutputPort->u32PortId);

    if (pstChnCurOutputPort->u32DevId < MI_SCL_DEV_MAX_NUM && g_stSclModRes.stDevRes[pstChnCurOutputPort->u32DevId].bCreate == TRUE
        && pstChnCurOutputPort->u32ChnId < MI_SCL_CHN_MAX_NUM
        && g_stSclModRes.stDevRes[pstChnCurOutputPort->u32DevId].pstChnRes[pstChnCurOutputPort->u32ChnId]
        && g_stSclModRes.stDevRes[pstChnCurOutputPort->u32DevId].pstChnRes[pstChnCurOutputPort->u32ChnId]->bCreate == TRUE
        && pstChnCurOutputPort->u32PortId < MI_SCL_OUTPUT_PORT_MAX_NUM)
    {
        MI_SCL_IMPL_DevRes_t *pstDevRes = &g_stSclModRes.stDevRes[pstChnCurOutputPort->u32DevId];
        MI_SCL_IMPL_OutputRes_t *pstOutputPortRes =
            &pstDevRes->pstChnRes[pstChnCurOutputPort->u32ChnId]->stOutputPortRes[pstChnCurOutputPort->u32PortId];

        if (pstOutputPortRes->stBindSetting.u32BindMode == E_MI_SYS_BIND_TYPE_REALTIME
            && pstOutputPortRes->stBindModeInfo.eModId == E_MI_MODULE_ID_VENC
            && pstOutputPortRes->bEnable == TRUE
            && pstOutputPortRes->stBindModeInfo.u32DevId == 8)
        {
            MI_SCL_IMPL_DevRes_t *pstDevRes = &g_stSclModRes.stDevRes[pstChnCurOutputPort->u32DevId];

            memset(&pstOutputPortRes->stBindModeInfo, 0, sizeof(mi_sys_BindChnPort_t));
            memset(&pstOutputPortRes->stBindSetting, 0, sizeof(mi_sys_BindSetting_t));

            pstDevRes->u32MaxSclSramSize[pstOutputPortRes->u8SclId] = 0;
            MI_SCL_IMPL_FindSclJpegSramMaxSize(pstChnCurOutputPort->u32DevId, pstChnCurOutputPort->u32PortId);
        }

        pstDevRes->u8InitAtomValue = 4;
        memset(&pstOutputPortRes->stBindModeInfo, 0, sizeof(mi_sys_BindChnPort_t));
        memset(&pstOutputPortRes->stBindSetting, 0, sizeof(mi_sys_BindSetting_t));
    }
    else
    {
        DBG_WRN(3525, "dev%d chn %d, port %d not support or created \n", pstChnCurOutputPort->u32DevId, pstChnCurOutputPort->u32ChnId,
                pstChnCurOutputPort->u32PortId);
    }

    return MI_SUCCESS;
}

static MI_U32 _MI_SCL_IMPL_OnGetPassInputPortNum(void)
{
    return MI_SCL_INPUT_PORT_MAX_NUM;
}

static MI_U32 _MI_SCL_IMPL_GetPassOutputPortNum(void)
{
    return MI_SCL_OUTPUT_PORT_MAX_NUM;
}

static MI_S32 _MI_SCL_IMPL_ModuleonGetInterBindInputPortPassId(MI_SYS_DRV_HANDLE hDrvHandle, MI_SYS_ChnPort_t *pstChnPort, MI_U32 *u32PassId,
                                                               MI_U32 *u8PortId, void *pUsrData)
{
    MI_SCL_CHECK_POINTER(3549, u32PassId);
    MI_SCL_CHECK_POINTER(3550, u8PortId);
    MI_SCL_CHECK_POINTER(3551, pstChnPort);

    *u32PassId = 0;
    *u8PortId = 0;

    return MI_SUCCESS;
}

static MI_S32 _MI_SCL_IMPL_ModuleonGetInterBindOutputPortPassId(MI_SYS_DRV_HANDLE hDrvHandle, MI_SYS_ChnPort_t *pstChnPort, MI_U32 *u32PassId,
                                                                MI_U32 *u8PortId, void *pUsrData)
{
    MI_SCL_CHECK_POINTER(3566, u32PassId);
    MI_SCL_CHECK_POINTER(3567, u8PortId);
    MI_SCL_CHECK_POINTER(3568, pstChnPort);

    *u32PassId = 0;
    *u8PortId = pstChnPort->u32PortId;

    return MI_SUCCESS;
}

static MI_S32 _MI_SCL_IMPL_ConfigSramBuf(MI_SYS_DRV_HANDLE hDrvHandle, MI_U32 u32DevId, MI_BOOL *pbNeedSram, MI_U32 *pu32SramSize,
                                         MI_BOOL *pUsePreDevBuf)
{
    MI_SCL_IMPL_DevRes_t *pstDev = &g_stSclModRes.stDevRes[u32DevId];
    MI_U8 u8SclId = 0;

    *pUsePreDevBuf = pstDev->bUsePreDevSram;

    for (u8SclId = 0; u8SclId < MI_SCL_HWSCL_MAX_NUM; u8SclId++)
    {
        *pu32SramSize += pstDev->u32MaxSclSramSize[u8SclId];
    }

    if (*pu32SramSize)
    {
        pstDev->bNeedSram = TRUE;
    }
    else
    {
        pstDev->bNeedSram = FALSE;
    }
    *pbNeedSram = pstDev->bNeedSram;

    DBG_INFO(3601, "needsram %d, use predevbuf %d, alloc size %d \n", *pbNeedSram, *pUsePreDevBuf, *pu32SramSize);

    return MI_SUCCESS;
}

static inline MI_BOOL _MI_SCL_IMPL_AllowPreemptionSram(MI_SYS_DRV_HANDLE hDrvHandle, MI_U32 u32DevId)
{
    return FALSE;
}

static MI_BOOL _MI_SCL_IMPL_AllowMoveableSram(MI_SYS_DRV_HANDLE hDrvHandle, MI_U32 u32DevId)
{
    return FALSE;
}

static MI_S32 _MI_SCL_IMPL_OnDumpDevAttr(MI_SYS_DEBUG_HANDLE_t handle, MI_U32 u32DevId, void *pUsrData)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_SCL_IMPL_ModuleRes_t *pstModuRes = &g_stSclModRes;
    MI_SCL_IMPL_DevRes_t *pstDev = NULL;
    MI_SCL_DEV devId = 0;
    MI_U8 u8SclSrcId = 0;

    MI_SYS_BUG_ON(3627, handle.OnPrintOut == NULL);

    handle.OnPrintOut(handle, "\r\n-------------------------- start dump SCL module info --------------------------------\n");
    handle.OnPrintOut(handle, "%9s%6s%9s%12s\n", "InitCnt", "chip", "version", "UseSclMask");
    handle.OnPrintOut(handle, "%9d", pstModuRes->u32InitCnt);
    handle.OnPrintOut(handle, "%6d", pstModuRes->eCurrChipIdx);
    handle.OnPrintOut(handle, "%9d", pstModuRes->u32ChipRevision);
    handle.OnPrintOut(handle, "0x%10x", pstModuRes->u32HaveUsedHWScl);

    handle.OnPrintOut(handle, "\r\n-------------------------- end dump SCL module info --------------------------------\n");

    handle.OnPrintOut(handle, "\r\n-------------------------- end dump SCL Dev info --------------------------------\n");
    handle.OnPrintOut(handle, "%7s%8s%8s%10s%11s%7s%9s%8s%10s%14s%9s%19s\n", "DevID", "refcnt", "source", "sclmask", "cmdq", "IrqEn",
                      "IrqMode", "Irqnum", "VsyncCnt", "FrameDoneCnt", "DropCnt", "LowLatencyIsrCnt");
    for (u8SclSrcId = 0; u8SclSrcId < E_MI_SCL_SRC_FROM_MAX; u8SclSrcId++)
    {
        MI_SCL_IMPL_IsrAttr_t *pstSclIsrAttr = &pstModuRes->stSclIsrAttr[u8SclSrcId];

        if (pstSclIsrAttr->devId < MI_SCL_DEV_MAX_NUM && pstModuRes->stDevRes[pstSclIsrAttr->devId].bCreate == TRUE)
        {
            devId = pstSclIsrAttr->devId;
            pstDev = &pstModuRes->stDevRes[devId];
            handle.OnPrintOut(handle, "%7d", devId);
            handle.OnPrintOut(handle, "%8d", pstDev->u32CreateRefCnt);
            handle.OnPrintOut(handle, "%8d", u8SclSrcId);
            handle.OnPrintOut(handle, " 0x%7x", pstDev->stSclDevAttr.u32NeedUseHWOutPortMask);
            handle.OnPrintOut(handle, "%11p", pstDev->pstCmdQInf);
            handle.OnPrintOut(handle, "%7d", pstSclIsrAttr->stMhalIrqCfg.u8En);
            handle.OnPrintOut(handle, "%9d", pstSclIsrAttr->stMhalIrqCfg.enIrqMode);
            handle.OnPrintOut(handle, "%8d", pstSclIsrAttr->u32IrqNum);
            handle.OnPrintOut(handle, "%10d", pstSclIsrAttr->u32VsyncCnt);
            handle.OnPrintOut(handle, "%14d", pstSclIsrAttr->u32FrameDoneCnt);
            handle.OnPrintOut(handle, "%9d", pstSclIsrAttr->u32FrameDropCnt);
            handle.OnPrintOut(handle, "%7d,%5d,%5d\n", pstSclIsrAttr->u32LowLatencyIsrCnt[0], pstSclIsrAttr->u32LowLatencyIsrCnt[1],
                              pstSclIsrAttr->u32LowLatencyIsrCnt[2]);
        }
    }

    handle.OnPrintOut(handle, "-------------------------- End dump SCL dev %d info --------------------------------\n", u32DevId);

    return s32Ret;
}

static MI_S32 _MI_SCL_IMPL_OnDumpChannelAttr(MI_SYS_DEBUG_HANDLE_t handle, MI_U32 u32DevId, void *pUsrData)
{
    MI_SCL_DEV devId = 0;
    MI_U32 u32ChnId = 0;
    MI_S32 s32Ret = MI_SUCCESS;
    MI_SCL_IMPL_ChnRes_t *pstChnInfo = NULL;
    MI_SCL_IMPL_DevRes_t *pstDev = NULL;
    MI_S8 s8Pixel[128];

    memset(s8Pixel, 0, sizeof(s8Pixel));

    MI_SYS_BUG_ON(3686, handle.OnPrintOut == NULL);

    handle.OnPrintOut(handle, "\r\n-------------------------- start dump SCL CHN info --------------------------------\n");
    handle.OnPrintOut(handle, "%7s%7s%7s%21s%5s%11s%10s%8s%6s%7s\n", "devId", "chnId", "start", "Crop", "rot", "Size", "pixel", "Stride",
                      "Atom", "Atom0");

    for (devId = 0; devId < MI_SCL_DEV_MAX_NUM; devId++)
    {
        pstDev = &g_stSclModRes.stDevRes[devId];
        if (pstDev->bCreate == TRUE)
        {
            for (u32ChnId = 0; u32ChnId < MI_SCL_CHN_MAX_NUM; u32ChnId++)
            {
                pstChnInfo = g_stSclModRes.stDevRes[pstDev->devId].pstChnRes[u32ChnId];
                if (pstChnInfo && pstChnInfo->bCreate == TRUE)
                {
                    handle.OnPrintOut(handle, "%7d", devId);
                    handle.OnPrintOut(handle, "%7d", u32ChnId);
                    handle.OnPrintOut(handle, "%7d", pstChnInfo->bStart);
                    handle.OnPrintOut(handle, "(%4d,%4d,%4d,%4d)", pstChnInfo->stInputPortRes[0].stInputRect.u16X,
                                      pstChnInfo->stInputPortRes[0].stInputRect.u16Y, pstChnInfo->stInputPortRes[0].stInputRect.u16Width,
                                      pstChnInfo->stInputPortRes[0].stInputRect.u16Height);
                    handle.OnPrintOut(handle, "%5d", pstChnInfo->stSclChnParam.eRot);
                    handle.OnPrintOut(handle, "(%4d,%4d)", pstChnInfo->stInputPortRes[0].stMhalSclInputSizeCfg.u16Width,
                                      pstChnInfo->stInputPortRes[0].stMhalSclInputSizeCfg.u16Height);
                    _MI_SCL_IMPL_TransPixelToString(pstChnInfo->stInputPortRes[0].eInputPixel, (char *)s8Pixel);
                    handle.OnPrintOut(handle, "%10s", s8Pixel);
                    handle.OnPrintOut(handle, "%8d", pstChnInfo->stInputPortRes[0].u32InputBuffStride);
                    handle.OnPrintOut(handle, "%6d", CamOsAtomicRead(&pstChnInfo->stAtomTask));
                    handle.OnPrintOut(handle, "%7d\n", pstChnInfo->stChnDbgInfo.u32Atom0Cnt);
                }
            }
        }
    }

    handle.OnPrintOut(handle, "\r\n %7s%7s%8s%8s%8s%9s%10s%8s%9s%11s\n", "devId", "chnId", "PreCnt", "EnqCnt", "BarCnt", "checkin",
                      "checkout", "DeqCnt", "DropCnt", "EnqOTNull");
    for (devId = 0; devId < MI_SCL_DEV_MAX_NUM; devId++)
    {
        pstDev = &g_stSclModRes.stDevRes[devId];
        if (pstDev->bCreate == TRUE)
        {
            for (u32ChnId = 0; u32ChnId < MI_SCL_CHN_MAX_NUM; u32ChnId++)
            {
                pstChnInfo = g_stSclModRes.stDevRes[pstDev->devId].pstChnRes[u32ChnId];
                if (pstChnInfo && pstChnInfo->bCreate == TRUE)
                {
                    MI_SCL_IMPL_ChnDbgInfo_t *pstChnDbgInfo = &pstChnInfo->stChnDbgInfo;

                    handle.OnPrintOut(handle, "%7d", devId);
                    handle.OnPrintOut(handle, "%7d", u32ChnId);
                    handle.OnPrintOut(handle, "%8llu", pstChnDbgInfo->stPrePareFuncDbg.u64Cnt);
                    handle.OnPrintOut(handle, "%8llu", pstChnDbgInfo->stEnqueFuncDbg.u64Cnt);
                    handle.OnPrintOut(handle, "%8llu", pstChnDbgInfo->stBarierFuncDbg.u64Cnt);
                    handle.OnPrintOut(handle, "%9llu", pstChnDbgInfo->stCheckInCnt.u64Cnt);
                    handle.OnPrintOut(handle, "%10llu", pstChnDbgInfo->stCheckOutCnt.u64Cnt);
                    handle.OnPrintOut(handle, "%8llu", pstChnDbgInfo->stDequeFuncDbg.u64Cnt);
                    handle.OnPrintOut(handle, "%9llu", pstChnDbgInfo->u64DropTaskCnt);
                    handle.OnPrintOut(handle, "%11d\n", pstChnDbgInfo->u32EnqueOutTaskNullCnt);
                }
            }
        }
    }

    handle.OnPrintOut(handle, "-------------------------- End dump SCL CHN info -------------------------------\n");

    return s32Ret;
}

static MI_S32 _MI_SCL_IMPL_OnDumpInputPortAttr(MI_SYS_DEBUG_HANDLE_t handle, MI_U32 u32DevId, void *pUsrData)
{
    return MI_SUCCESS;
}

static MI_S32 _MI_SCL_IMPL_OnDumpOutPortAttr(MI_SYS_DEBUG_HANDLE_t handle, MI_U32 u32DevId, void *pUsrData)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_U32 u32ChnId = 0, u32OutPortId = 0;
    MI_SCL_IMPL_ChnRes_t *pstChnInfo = NULL;
    MI_S8 s8Pixel[128];
    MI_SCL_DEV devId = 0;
    MI_SCL_IMPL_DevRes_t *pstDev = NULL;

    memset(s8Pixel, 0, sizeof(s8Pixel));

    MI_SYS_BUG_ON(3778, handle.OnPrintOut == NULL);

    handle.OnPrintOut(handle, "\r\n-------------------------- start dump scl OUTPUT PORT info -----------------------\n");
    handle.OnPrintOut(handle, "%7s%7s%8s%7s%9s%8s%11s%12s%19s%9s%9s%11s%11s%8s%8s%9s%11s%5s\n", "devId", "chnId", "portId", "sclid",
                      "bindtype", "Enable", "Pixel", "bMirr/flip", "PortCrop", "OutputW", "OutputH", "Histogram", "MatchLine", "Stride",
                      "GetCnt", "FailCnt", "FinishCnt", "fps");

    for (devId = 0; devId < MI_SCL_DEV_MAX_NUM; devId++)
    {
        pstDev = &g_stSclModRes.stDevRes[devId];
        if (pstDev->bCreate == TRUE)
        {
            for (u32ChnId = 0; u32ChnId < MI_SCL_CHN_MAX_NUM; u32ChnId++)
            {
                pstChnInfo = g_stSclModRes.stDevRes[pstDev->devId].pstChnRes[u32ChnId];
                if (pstChnInfo && pstChnInfo->bCreate == TRUE)
                {
                    for (u32OutPortId = 0; u32OutPortId < MI_SCL_OUTPUT_PORT_MAX_NUM; u32OutPortId++)
                    {
                        MI_SCL_IMPL_OutputRes_t *pstPortRes = &pstDev->pstChnRes[u32ChnId]->stOutputPortRes[u32OutPortId];

                        handle.OnPrintOut(handle, "%7d", devId);
                        handle.OnPrintOut(handle, "%7d", u32ChnId);
                        handle.OnPrintOut(handle, "%8d", u32OutPortId);
                        handle.OnPrintOut(handle, "%7d", pstPortRes->eMhalDmaPortId);
                        handle.OnPrintOut(handle, "%9s",
                                          (pstPortRes->stBindSetting.u32BindMode == E_MI_SYS_BIND_TYPE_REALTIME)     ? "Real"
                                          : (pstPortRes->stBindSetting.u32BindMode == E_MI_SYS_BIND_TYPE_HW_RING)    ? "Ring"
                                          : (pstPortRes->stBindSetting.u32BindMode == E_MI_SYS_BIND_TYPE_FRAME_BASE) ? "Frame"
                                          : (pstPortRes->stBindSetting.u32BindMode == E_MI_SYS_BIND_TYPE_HW_AUTOSYNC) ? "HWASYNC"
                                                                                                                       : "ERROR");
                        handle.OnPrintOut(handle, "%8d", pstPortRes->bEnable);
                        _MI_SCL_IMPL_TransPixelToString(pstPortRes->stOutPutParam.ePixelFormat, (char *)s8Pixel);
                        handle.OnPrintOut(handle, "%11s", s8Pixel);
                        handle.OnPrintOut(handle, "(%4d,%5d)", pstPortRes->stMhalSclPortMirrorFlipCfg.bMirror,
                                          pstPortRes->stMhalSclPortMirrorFlipCfg.bFlip);
                        handle.OnPrintOut(handle, "%4d,%4d,%4d,%4d", pstPortRes->stMhalPreCropCfg.stCropInfo.stCropWin.u16X,
                                          pstPortRes->stMhalPreCropCfg.stCropInfo.stCropWin.u16Y,
                                          pstPortRes->stMhalPreCropCfg.stCropInfo.stCropWin.u16Width,
                                          pstPortRes->stMhalPreCropCfg.stCropInfo.stCropWin.u16Height);
                        handle.OnPrintOut(handle, "%9d", pstPortRes->stMhalSclPortSizeCfg.u16Width);
                        handle.OnPrintOut(handle, "%9d", pstPortRes->stMhalSclPortSizeCfg.u16Height);
                        handle.OnPrintOut(handle, "%11d", pstPortRes->u32QpHistogram);
                        handle.OnPrintOut(handle, "%11d", pstPortRes->stMhalSclDmaConfig.u16MatchLine);
                        handle.OnPrintOut(handle, "%8d", pstPortRes->u32OutputBuffStride[0]);
                        handle.OnPrintOut(handle, "%8llu", pstPortRes->stPortDebugInfo.u64GetOutputBufferCnt);
                        handle.OnPrintOut(handle, "%9llu", pstPortRes->stPortDebugInfo.u64GetOutputBuffFailCnt);
                        handle.OnPrintOut(handle, "%11llu", pstPortRes->stPortDebugInfo.u64FinishOutputBufferCnt);
                        handle.OnPrintOut(handle, "%6d.%02d\n", pstPortRes->stPortDebugInfo.u8PortFps, pstPortRes->stPortDebugInfo.u8FloatFps);
                    }
                }
            }
        }
    }

    handle.OnPrintOut(handle, "-------------------------- End dump SCL OUTPUT PORT info -------------------------\n");

    return s32Ret;
}

static MI_S32 _MI_SCL_IMPL_OnHelp(MI_SYS_DEBUG_HANDLE_t handle, MI_U32 u32DevId, void *pUsrData)
{
    MI_SYS_BUG_ON(3839, handle.OnPrintOut == NULL);

    handle.OnPrintOut(handle, "\r\n debugmutex       [/];\n");
    handle.OnPrintOut(handle, "\r\n setprecrop       [chnid, portid, X, Y, Width, Height];\n");
    handle.OnPrintOut(handle, "\r\n stopchnl         [chnid, ON/OFF];\n");
    handle.OnPrintOut(handle, "\r\n dumptaskfile     [chnid, Cnt, /path/, bOnlyDumpResChange, bdumpport];\n");
    handle.OnPrintOut(handle, "\r\n setatom          [AtomValue];\n");
    handle.OnPrintOut(handle, "\r\n setmirrorflip    [chnid, portid, bmirror, bflip];\n");
    handle.OnPrintOut(handle, "\r\n clearbuf         [chnid, portid, bClearInput, bclearoutput, bcleardonebuff];\n");
    handle.OnPrintOut(handle, "\r\n debuglv          [level](2:flow,4:check irq done) \n");
    handle.OnPrintOut(handle, "                      [chnid][level] (1:check buffer,2:check loop,4:check frame pts,8:check fence done,16:check func time,32:check sidebandmsg)\n");
    handle.OnPrintOut(handle, "\r\n enableport       [chnid, portid, bEn];\n");
    handle.OnPrintOut(handle, "\r\n protectport      [chnid portid ben clientid];\n");
    handle.OnPrintOut(handle, "                      clientid:scl(0,1,2):0x19, 0x1c, 0x1d\n");
    handle.OnPrintOut(handle, "\r\n clearbindq       [chnid bclear];\n");
    handle.OnPrintOut(handle, "\r\n fpsth            [chnid portid fpsint fpsfloat];\n");
    handle.OnPrintOut(handle, "\r\n irqmode          [source IrqMode];\n");
    handle.OnPrintOut(handle, "                      source:0:isp realtime, 1:rdma0, 2:yuv realtime, 3:rdma1, 4:rdma rot\n");
    handle.OnPrintOut(handle, "                      Irqmode: 0x1:realtime, 0x2:framemode, 0x10:onlydoneint, 0x20:multiint\n");

    return MI_SUCCESS;
}

static MI_S32 _MI_SCL_IMPL_DebugMutexInfo(MI_SYS_DEBUG_HANDLE_t handle, MI_U32 u32DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_SCL_CHANNEL chnId = 0;
    MI_SCL_IMPL_ChnRes_t *pstChnInfo = NULL;
    MI_SCL_IMPL_DevRes_t *pstDev = (MI_SCL_IMPL_DevRes_t *)pUsrData;

    MI_SYS_BUG_ON(3875, handle.OnPrintOut == NULL);

    for (chnId = 0; chnId < MI_SCL_CHN_MAX_NUM; chnId++)
    {
        pstChnInfo = g_stSclModRes.stDevRes[pstDev->devId].pstChnRes[chnId];
        if (pstChnInfo != NULL && pstChnInfo->bCreate == TRUE)
        {
            handle.OnPrintOut(handle, "chnid %d write predown  function %s, line %d, time %llu\n", chnId,
                              pstChnInfo->stChnMutexInfo[0].s8DownFunction, pstChnInfo->stChnMutexInfo[0].u32DownLine,
                              pstChnInfo->stChnMutexInfo[0].u64DownTime);
            handle.OnPrintOut(handle, "chnid %d write preup    function %s, line %d, time %llu\n", chnId,
                              pstChnInfo->stChnMutexInfo[0].s8UpFunction, pstChnInfo->stChnMutexInfo[0].u32UpLine,
                              pstChnInfo->stChnMutexInfo[0].u64UpTime);
            handle.OnPrintOut(handle, "chnid %d write crudown  function %s, line %d, time %llu\n", chnId,
                              pstChnInfo->stChnMutexInfo[1].s8DownFunction, pstChnInfo->stChnMutexInfo[1].u32DownLine,
                              pstChnInfo->stChnMutexInfo[1].u64DownTime);
            handle.OnPrintOut(handle, "chnid %d write cruup    function %s, line %d, time %llu\n", chnId,
                              pstChnInfo->stChnMutexInfo[1].s8UpFunction, pstChnInfo->stChnMutexInfo[1].u32UpLine,
                              pstChnInfo->stChnMutexInfo[1].u64UpTime);
            handle.OnPrintOut(handle, "chnid %d read predown  function %s, line %d, time %llu\n", chnId,
                              pstChnInfo->stChnMutexInfo[2].s8DownFunction, pstChnInfo->stChnMutexInfo[0].u32DownLine,
                              pstChnInfo->stChnMutexInfo[2].u64DownTime);
            handle.OnPrintOut(handle, "chnid %d read preup    function %s, line %d, time %llu\n", chnId,
                              pstChnInfo->stChnMutexInfo[2].s8UpFunction, pstChnInfo->stChnMutexInfo[0].u32UpLine,
                              pstChnInfo->stChnMutexInfo[2].u64UpTime);
            handle.OnPrintOut(handle, "chnid %d read crudown  function %s, line %d, time %llu\n", chnId,
                              pstChnInfo->stChnMutexInfo[3].s8DownFunction, pstChnInfo->stChnMutexInfo[1].u32DownLine,
                              pstChnInfo->stChnMutexInfo[3].u64DownTime);
            handle.OnPrintOut(handle, "chnid %d read cruup    function %s, line %d, time %llu\n", chnId,
                              pstChnInfo->stChnMutexInfo[3].s8UpFunction, pstChnInfo->stChnMutexInfo[1].u32UpLine,
                              pstChnInfo->stChnMutexInfo[3].u64UpTime);
        }
    }

    return s32Ret;
}

static MI_S32 _MI_SCL_IMPL_DebugSetPreCop(MI_SYS_DEBUG_HANDLE_t handle, MI_U32 u32DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_SCL_CHANNEL chnId = 0;
    MI_SCL_PORT port = 0;
    MI_SYS_WindowRect_t stPreCrop;
    MI_SCL_IMPL_OutputRes_t *pstPortInfo = NULL;
    MI_SCL_IMPL_ChnRes_t *pstChnRest = NULL;
    MI_SCL_IMPL_DevRes_t *pstDev = (MI_SCL_IMPL_DevRes_t *)pUsrData;

    memset(&stPreCrop, 0, sizeof(MI_SYS_WindowRect_t));
    MI_SYS_BUG_ON(3930, handle.OnPrintOut == NULL);

    if (argc < 7)
    {
        handle.OnPrintOut(handle, "Unsupport command count: %d.\n", argc);
        handle.OnPrintOut(handle, "scl set precrop, channel port pre-crop(x,y.width,heighys)\n");
        return MI_ERR_SCL_NOT_SUPPORT;
    }

    chnId = (MI_U8)CamOsStrtoul(argv[1], NULL, 10);
    port = (MI_U8)CamOsStrtoul(argv[2], NULL, 10);
    stPreCrop.u16X = CamOsStrtoul(argv[3], NULL, 10);
    stPreCrop.u16Y = CamOsStrtoul(argv[4], NULL, 10);
    stPreCrop.u16Width = CamOsStrtoul(argv[5], NULL, 10);
    stPreCrop.u16Height = CamOsStrtoul(argv[6], NULL, 10);

    if (chnId >= MI_SCL_CHN_MAX_NUM || g_stSclModRes.stDevRes[pstDev->devId].pstChnRes[chnId] == NULL
        || g_stSclModRes.stDevRes[pstDev->devId].pstChnRes[chnId]->bCreate != TRUE || port >= MI_SCL_OUTPUT_PORT_MAX_NUM)
    {
        handle.OnPrintOut(handle, "channelID%d port%d is not Supported or not Create.\n", chnId, port);
        return MI_ERR_SCL_NOT_SUPPORT;
    }

    pstChnRest = g_stSclModRes.stDevRes[pstDev->devId].pstChnRes[chnId];
    if (pstChnRest->eSrcSelect == E_MI_SCL_SRC_FROM_RDMA_ROT)
    {
        handle.OnPrintOut(handle, "Dev%d, source %d, no support crop.\n", pstDev->devId, pstChnRest->eSrcSelect);
        return MI_ERR_SCL_NOT_SUPPORT;
    }

    pstPortInfo = &pstChnRest->stOutputPortRes[port];
    if (pstPortInfo->bEnable == TRUE)
    {
        MHalVpeSclPreCropConfig_t stSclPreCrop;

        memset(&stSclPreCrop, 0, sizeof(MHalVpeSclPreCropConfig_t));
        stSclPreCrop.enPort = pstPortInfo->eMhalDmaPortId;
        if (stPreCrop.u16Width && stPreCrop.u16Height)
        {
            stSclPreCrop.stCropInfo.bCropEn = TRUE;
        }
        stSclPreCrop.stCropInfo.stCropWin.u16X = stPreCrop.u16X;
        stSclPreCrop.stCropInfo.stCropWin.u16Y = stPreCrop.u16Y;
        stSclPreCrop.stCropInfo.stCropWin.u16Width = stPreCrop.u16Width;
        stSclPreCrop.stCropInfo.stCropWin.u16Height = stPreCrop.u16Height;
        MHalVpeSclPreCropConfig(pstChnRest->pSclCtx, &stSclPreCrop);
    }
    else
    {
        handle.OnPrintOut(handle, "ChanID %d port %d not enable\r\n", pstChnRest->chnId, pstPortInfo->OutputPortId);
    }

    handle.OnPrintOut(handle, "ChanID %d port %d, precrop(%d,%d,%d,%d) \r\n", chnId, port, stPreCrop.u16X, stPreCrop.u16Y,
                      stPreCrop.u16Width, stPreCrop.u16Height);

    return s32Ret;
}

static MI_S32 _MI_SCL_IMPL_DebugStopChnl(MI_SYS_DEBUG_HANDLE_t handle, MI_U32 u32DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_SCL_CHANNEL chnId = 0;
    MI_SCL_IMPL_DevRes_t *pstDevInfo = (MI_SCL_IMPL_DevRes_t *)pUsrData;

    MI_SYS_BUG_ON(4006, handle.OnPrintOut == NULL);

    if (argc < 3)
    {
        handle.OnPrintOut(handle, "Unsupport command count: %d.\n", argc);
        handle.OnPrintOut(handle, "scl stop chn ON/OFF \n");
        return MI_ERR_SCL_NOT_SUPPORT;
    }

    chnId = (MI_U8)CamOsStrtoul(argv[1], NULL, 10);
    if (chnId >= MI_SCL_CHN_MAX_NUM || g_stSclModRes.stDevRes[pstDevInfo->devId].pstChnRes[chnId] == NULL
        || g_stSclModRes.stDevRes[pstDevInfo->devId].pstChnRes[chnId]->bCreate != TRUE)
    {
        handle.OnPrintOut(handle, "chn %d, not created \n", chnId);
        return MI_ERR_SCL_NOT_SUPPORT;
    }

    if (strcmp((char *)argv[2], "ON") == 0)
    {
        MI_SCL_IMPL_StopChannel(pstDevInfo->devId, chnId);
    }
    else if (strcmp((char *)argv[2], "OFF") == 0)
    {
        MI_SCL_IMPL_StartChannel(pstDevInfo->devId, chnId);
    }

    handle.OnPrintOut(handle, "chnId %d set stop %s \r\n", chnId, argv[2]);

    return s32Ret;
}

static MI_S32 _MI_SCL_IMPL_DumpTaskFile(MI_SYS_DEBUG_HANDLE_t handle, MI_U32 u32DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_SCL_CHANNEL chnId = 0;
    MI_U16 u16DumpTaskFileNum = 0;
    MI_SCL_IMPL_ChnRes_t *pstChnInfo = NULL;
    MI_SCL_IMPL_ChnDbgInfo_t *pstChnDbgInfo = NULL;
    MI_SCL_IMPL_DevRes_t *pstDevInfo = (MI_SCL_IMPL_DevRes_t *)pUsrData;

    MI_SYS_BUG_ON(4053, handle.OnPrintOut == NULL);

    if (argc < 4)
    {
        handle.OnPrintOut(handle, "Unsupport command count: %d.\n", argc);
        handle.OnPrintOut(handle, "SCL DumpTaskFile chnid  num filepath.\n");
        return MI_ERR_SCL_NOT_SUPPORT;
    }

    chnId = (MI_U8)CamOsStrtoul(argv[1], NULL, 10);
    if (chnId >= MI_SCL_CHN_MAX_NUM || g_stSclModRes.stDevRes[pstDevInfo->devId].pstChnRes[chnId] == NULL
        || g_stSclModRes.stDevRes[pstDevInfo->devId].pstChnRes[chnId]->bCreate != TRUE)
    {
        handle.OnPrintOut(handle, "channelID[%d] is not Supported or not Create.\n", chnId);
        return MI_ERR_SCL_NOT_SUPPORT;
    }

    pstChnInfo = g_stSclModRes.stDevRes[pstDevInfo->devId].pstChnRes[chnId];
    pstChnDbgInfo = &pstChnInfo->stChnDbgInfo;

    u16DumpTaskFileNum = (MI_U16)CamOsStrtoul(argv[2], NULL, 10);
    if (u16DumpTaskFileNum == 0)
    {
        handle.OnPrintOut(handle, "argv[2] is %d error[0~65535].\n", u16DumpTaskFileNum);
        return MI_ERR_SCL_NOT_SUPPORT;
    }

    pstChnDbgInfo->u16DumpTaskFileNum = u16DumpTaskFileNum;
    if (strlen((char *)argv[3]) <= sizeof(pstChnDbgInfo->s8DumpFilePath))
    {
        strcpy((char *)pstChnDbgInfo->s8DumpFilePath, (char *)argv[3]);
    }
    else
    {
        handle.OnPrintOut(handle, "filepath %s lenth > %d.\n", argv[3], sizeof(pstChnDbgInfo->s8DumpFilePath));
    }

    if (argc > 4)
    {
        pstChnDbgInfo->bOnlyDumpResChange = (MI_U16)CamOsStrtoul(argv[4], NULL, 10) ? TRUE : FALSE;
        handle.OnPrintOut(handle, "bOnlyDumpResChange = %d\n", pstChnDbgInfo->bOnlyDumpResChange);
    }

    if (argc > 5)
    {
        pstChnDbgInfo->bDumpPort = (MI_S16)CamOsStrtoul(argv[5], NULL, 10);
        handle.OnPrintOut(handle, "bDumpPort = %d\n", pstChnDbgInfo->bDumpPort);
    }
    else
    {
        pstChnDbgInfo->bDumpPort = 0x7FFFFFFF;
    }

    handle.OnPrintOut(handle, "ChanID %d u16DumpTaskFileNum %d filepath %s \r\n", chnId, u16DumpTaskFileNum,
                      pstChnDbgInfo->s8DumpFilePath);

    return s32Ret;
}

static inline MI_S32 _MI_SCL_IMPL_SetInitAtom(MI_SYS_DEBUG_HANDLE_t handle, MI_U32 u32DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_U8 u8InitAtomValue = 0;
    MI_SCL_IMPL_DevRes_t *pstDevRes = (MI_SCL_IMPL_DevRes_t *)pUsrData;

    MI_SYS_BUG_ON(4135, handle.OnPrintOut == NULL);

    if (argc < 2)
    {
        handle.OnPrintOut(handle, "Unsupport command count: %d.\n", argc);
        return MI_ERR_SCL_NOT_SUPPORT;
    }

    if (pstDevRes->bCreate != TRUE)
    {
        handle.OnPrintOut(handle, "Dev%d not create.\n", pstDevRes->devId, pstDevRes->bCreate);
        return MI_ERR_SCL_NOT_SUPPORT;
    }

    u8InitAtomValue = CamOsStrtoul(argv[1], NULL, 10);
    pstDevRes->u8InitAtomValue = u8InitAtomValue;

    return s32Ret;
}

static MI_S32 _MI_SCL_IMPL_DebugSetPortMirrorFlip(MI_SYS_DEBUG_HANDLE_t handle, MI_U32 u32DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_SCL_CHANNEL chnId = 0;
    MI_SCL_PORT portId = 0;
    MI_BOOL bMirror = FALSE;
    MI_BOOL bFlip = FALSE;
    MI_SCL_IMPL_DevRes_t *pstDevInfo = (MI_SCL_IMPL_DevRes_t *)pUsrData;
    MI_SCL_IMPL_ChnRes_t *pstChnInfo = NULL;
    MI_SCL_IMPL_OutputRes_t *pstPortInfo = NULL;

    MI_SYS_BUG_ON(4173, handle.OnPrintOut == NULL);

    if (argc < 5)
    {
        handle.OnPrintOut(handle, "Unsupport command count: %d.\n", argc);
        handle.OnPrintOut(handle, "VPE set PortMirror flip, channel port bMirror bFlip\n");
        return MI_ERR_SCL_NOT_SUPPORT;
    }

    chnId = (MI_U8)CamOsStrtoul(argv[1], NULL, 10);
    portId = (MI_U8)CamOsStrtoul(argv[2], NULL, 10);
    bMirror = CamOsStrtoul(argv[3], NULL, 10);
    bFlip = CamOsStrtoul(argv[4], NULL, 10);

    if (chnId >= MI_SCL_CHN_MAX_NUM || g_stSclModRes.stDevRes[pstDevInfo->devId].pstChnRes[chnId] == NULL
        || g_stSclModRes.stDevRes[pstDevInfo->devId].pstChnRes[chnId]->bCreate != TRUE || portId >= MI_SCL_OUTPUT_PORT_MAX_NUM)
    {
        handle.OnPrintOut(handle, "channelID[%d] is not Supported or not Create.\n", chnId);
        return MI_ERR_SCL_NOT_SUPPORT;
    }

    pstChnInfo = g_stSclModRes.stDevRes[pstDevInfo->devId].pstChnRes[chnId];
    pstPortInfo = &pstChnInfo->stOutputPortRes[portId];
    if (pstPortInfo->bEnable == TRUE)
    {
        MI_SCL_OutPortParam_t stOutputParam;

        memset(&stOutputParam, 0, sizeof(MI_SCL_OutPortParam_t));
        MI_SCL_GetOutputPortParam(pstDevInfo->devId, chnId, portId, &stOutputParam);
        stOutputParam.bMirror = bMirror;
        stOutputParam.bFlip = bFlip;
        MI_SCL_SetOutputPortParam(pstDevInfo->devId, chnId, portId, &stOutputParam);
    }
    else
    {
        handle.OnPrintOut(handle, "ChanID %d port %d not enable\r\n", chnId, portId);
    }

    handle.OnPrintOut(handle, "ChanID %d port %d, set Mirror %d, flip %d \r\n", chnId, portId, bMirror, bFlip);

    return s32Ret;
}

static MI_S32 _MI_SCL_IMPL_DebugClearBuf(MI_SYS_DEBUG_HANDLE_t handle, MI_U32 u32DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_BOOL bClearInpuBuf = FALSE;
    MI_BOOL bClearOutpuBuf = FALSE;
    MI_SCL_CHANNEL chnId = 0;
    MI_U8 u8PortId = 0;
    MI_SCL_IMPL_DevRes_t *pstDevRes = (MI_SCL_IMPL_DevRes_t *)pUsrData;
    MI_SCL_IMPL_ChnRes_t *pstChnInfo = NULL;
    MI_SCL_IMPL_ChnDbgInfo_t *pstChnDbgInfo = NULL;

    MI_SYS_BUG_ON(4235, handle.OnPrintOut == NULL);

    if (argc < 5)
    {
        handle.OnPrintOut(handle, "Unsupport command count: %d.\n", argc);
        return MI_ERR_SCL_NOT_SUPPORT;
    }

    pstChnInfo = g_stSclModRes.stDevRes[pstDevRes->devId].pstChnRes[chnId];
    if (pstChnInfo == NULL || pstChnInfo->bCreate != TRUE)
    {
        handle.OnPrintOut(handle, "channelID[%d] is not Supported or not Create.\n", chnId);
        return MI_ERR_SCL_NOT_SUPPORT;
    }

    pstChnDbgInfo = &pstChnInfo->stChnDbgInfo;
    chnId = (MI_U8)CamOsStrtoul(argv[1], NULL, 10);
    u8PortId = CamOsStrtoul(argv[2], NULL, 10);
    bClearInpuBuf = CamOsStrtoul(argv[3], NULL, 10);
    bClearOutpuBuf = CamOsStrtoul(argv[4], NULL, 10);

    pstChnDbgInfo->bClearInputBuffer = bClearInpuBuf;
    mi_sys_SetOutputPortBufClearConf(pstDevRes->hMiDev, chnId, 0, u8PortId, bClearOutpuBuf);

    return s32Ret;
}

static MI_S32 _MI_SCL_IMPL_DebugGenOutPattern(MI_SYS_DEBUG_HANDLE_t handle, MI_U32 u32DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData)
{
    MI_SCL_CHANNEL chnId = 0;
    MI_U8 u8PortId = 0;
    MI_SCL_IMPL_DevRes_t *pstDevRes = (MI_SCL_IMPL_DevRes_t *)pUsrData;
    MI_SCL_IMPL_OutputRes_t *pstPortInfo = NULL;
    MI_SCL_IMPL_PortDebugInfo_t *pstPortDebugInfo = NULL;
    MI_U8 u8Pattern[8][3] = {{0xb4, 0x80, 0x80}, {0xa2, 0x2c, 0x8e}, {0x83, 0x9c, 0x2c}, {0x70, 0x48, 0x3a},
                             {0x4c, 0xd6, 0xed}, {0x41, 0x64, 0xd4}, {0x23, 0xd4, 0x72}, {0x10, 0x80, 0x80}};

    if (argc < 6)
    {
        handle.OnPrintOut(handle, "argc %d not enough.\n", argc);
        return MI_ERR_SCL_NOT_SUPPORT;
    }

    chnId = (MI_U8)CamOsStrtoul(argv[1], NULL, 10);
    u8PortId = CamOsStrtoul(argv[2], NULL, 10);
    if (chnId >= MI_SCL_CHN_MAX_NUM || g_stSclModRes.stDevRes[pstDevRes->devId].pstChnRes[chnId] == NULL
        || g_stSclModRes.stDevRes[pstDevRes->devId].pstChnRes[chnId]->bCreate != TRUE || u8PortId >= MI_SCL_OUTPUT_PORT_MAX_NUM)
    {
        handle.OnPrintOut(handle, "channelID[%d] PORT[%d] is not Supported or not Create.\n", chnId, u8PortId);
        return MI_ERR_SCL_NOT_SUPPORT;
    }

    pstPortInfo = &g_stSclModRes.stDevRes[pstDevRes->devId].pstChnRes[chnId]->stOutputPortRes[u8PortId];
    pstPortDebugInfo = &pstPortInfo->stPortDebugInfo;

    pstPortDebugInfo->bClearDoneBuffer = CamOsStrtoul(argv[3], NULL, 10);
    pstPortDebugInfo->u16PatternW = CamOsStrtoul(argv[4], NULL, 10);
    pstPortDebugInfo->u16PatternH = CamOsStrtoul(argv[5], NULL, 10);
    pstPortDebugInfo->u16PatternW = ((pstPortDebugInfo->u16PatternW + 1) / 2) * 2;
    pstPortDebugInfo->u16PatternH = ((pstPortDebugInfo->u16PatternH + 1) / 2) * 2;
    if (pstPortInfo->stOutPutParam.ePixelFormat == E_MI_SYS_PIXEL_FRAME_YUV_SEMIPLANAR_420
        || pstPortInfo->stOutPutParam.ePixelFormat == E_MI_SYS_PIXEL_FRAME_YUV_SEMIPLANAR_420_NV21)
    {
        pstPortDebugInfo->u32PatternSize = pstPortDebugInfo->u16PatternW * pstPortDebugInfo->u16PatternH * 3 / 2;
        pstPortDebugInfo->u16PatternStride = pstPortDebugInfo->u16PatternW;
    }
    else
    {
        pstPortDebugInfo->u32PatternSize = pstPortDebugInfo->u16PatternW * pstPortDebugInfo->u16PatternH * 2;
        pstPortDebugInfo->u16PatternStride = pstPortDebugInfo->u16PatternW * 2;
    }

    if (pstPortDebugInfo->phyPatternAddr)
    {
        _MI_SCL_IMPL_MiSysFree(pstPortDebugInfo->phyPatternAddr);
        pstPortDebugInfo->phyPatternAddr = 0;
    }

    handle.OnPrintOut(handle, "channelID[%d] PORT[%d] bClear %d, width %d, height %d\n", chnId, u8PortId,
                      pstPortDebugInfo->bClearDoneBuffer, pstPortDebugInfo->u16PatternW, pstPortDebugInfo->u16PatternH);

    if (pstPortDebugInfo->bClearDoneBuffer == TRUE)
    {
        MI_U8 *pu8PatternBuffY = NULL;
        MI_U8 *pu8PatternBuffU = NULL;
        MI_U16 i = 0, j = 0;
        MI_U16 u16PatternBlockW = pstPortDebugInfo->u16PatternW / 8;
        MI_U16 u16PatternBlockH = pstPortDebugInfo->u16PatternH / 8;

        _MI_SCL_IMPL_MiSysAlloc((MS_U8 *)"SclPattern", pstPortDebugInfo->u32PatternSize, &pstPortDebugInfo->phyPatternAddr);
        pu8PatternBuffY = _MI_SCL_IMPL_MiSysMap(pstPortDebugInfo->phyPatternAddr, pstPortDebugInfo->u32PatternSize, FALSE);
        handle.OnPrintOut(handle, "pattern addr %llx \n", pstPortDebugInfo->phyPatternAddr);
        if (pu8PatternBuffY)
        {
            handle.OnPrintOut(handle, "y/uv addr %p, %p \n", pu8PatternBuffY, pu8PatternBuffU);
            for (i = 0; i < pstPortDebugInfo->u16PatternH; i++)
            {
                MI_U16 u16PatternIndex = (i < u16PatternBlockH * 8) ? (i / u16PatternBlockH) : 7;
                MI_U16 u16PatternLineIndex = 1;

                for (j = 0; j < pstPortDebugInfo->u16PatternW; j++)
                {
                    MI_U32 u32Index = pstPortDebugInfo->u16PatternW * i + j;

                    if (j > u16PatternBlockW * u16PatternLineIndex)
                    {
                        u16PatternIndex++;
                        u16PatternLineIndex++;
                        if (u16PatternIndex >= 8)
                        {
                            u16PatternIndex = 0;
                        }
                    }

                    if (pstPortInfo->stOutPutParam.ePixelFormat == E_MI_SYS_PIXEL_FRAME_YUV_SEMIPLANAR_420)
                    {
                        pu8PatternBuffY[u32Index] = u8Pattern[u16PatternIndex][0];
                        if ((j & 1) == 0 && (i & 1) == 0)
                        {
                            MI_U16 u16UVindex = pstPortDebugInfo->u16PatternW * (i / 2) + j;

                            pu8PatternBuffU = pu8PatternBuffY + pstPortDebugInfo->u16PatternW * pstPortDebugInfo->u16PatternH;
                            pu8PatternBuffU[u16UVindex] = u8Pattern[u16PatternIndex][1];
                            pu8PatternBuffU[u16UVindex + 1] = u8Pattern[u16PatternIndex][2];
                        }
                    }
                    else if (pstPortInfo->stOutPutParam.ePixelFormat == E_MI_SYS_PIXEL_FRAME_YUV422_YUYV)
                    {
                        pu8PatternBuffY[u32Index * 2] = u8Pattern[u16PatternIndex][0];
                        pu8PatternBuffY[u32Index * 2 + 1] = (u32Index & 1) ? u8Pattern[u16PatternIndex][2] : u8Pattern[u16PatternIndex][1];
                    }
                }
            }
            _MI_SCL_IMPL_MiSysUnMap(pu8PatternBuffY);
        }
    }

    return MI_SUCCESS;
}

static MI_S32 _MI_SCL_IMPL_DebugLv(MI_SYS_DEBUG_HANDLE_t handle, MI_U32 u32DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_SCL_CHANNEL chnId = 0;
    MI_SCL_IMPL_DevRes_t *pstDevInfo = (MI_SCL_IMPL_DevRes_t *)pUsrData;
    MI_SCL_IMPL_ChnRes_t *pstChnInfo = NULL;
    MI_SCL_IMPL_ChnDbgInfo_t *pstChnDbgInfo = NULL;
    MI_U32 logLv = 0;

    MI_SYS_BUG_ON(4426, handle.OnPrintOut == NULL);

    if (argc > 2)
    {
        chnId = CamOsStrtoul(argv[1], NULL, 10);
        logLv = CamOsStrtoul(argv[2], NULL, 10);
        if (chnId >= MI_SCL_CHN_MAX_NUM || g_stSclModRes.stDevRes[pstDevInfo->devId].pstChnRes[chnId] == NULL
            || g_stSclModRes.stDevRes[pstDevInfo->devId].pstChnRes[chnId]->bCreate != TRUE)
        {
            handle.OnPrintOut(handle, "channelID[%d] is not Supported or not Create.\n", chnId);
            return MI_ERR_SCL_NOT_SUPPORT;
        }
        pstChnInfo = g_stSclModRes.stDevRes[pstDevInfo->devId].pstChnRes[chnId];
        pstChnDbgInfo = &pstChnInfo->stChnDbgInfo;
        pstChnDbgInfo->u32Dbglev = logLv;
        handle.OnPrintOut(handle, "ChanID %d set u32DbgLv %d \r\n", chnId, logLv);
    }
    else if (argc == 2)
    {
        logLv = CamOsStrtoul(argv[1], NULL, 10);
        pstDevInfo->stDevDbgAttr.u32Dbglev = logLv;
        handle.OnPrintOut(handle, "Set Dev Dbg level %u \r\n", logLv);
    }
    else
    {
        handle.OnPrintOut(handle, "Unsupport command count: %d.\n", argc);
        handle.OnPrintOut(handle, "SCL set loglevel: chn, loglevel \n");
        return MI_ERR_SCL_NOT_SUPPORT;
    }

    return s32Ret;
}

static MI_S32 _MI_SCL_IMPL_DebugEnablePort(MI_SYS_DEBUG_HANDLE_t handle, MI_U32 u32DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_SCL_CHANNEL chnId = 0;
    MI_SCL_PORT port = 0;
    MI_U16 u16Enable = 0;
    MI_SCL_IMPL_DevRes_t *pstDevInfo = (MI_SCL_IMPL_DevRes_t *)pUsrData;
    MI_SCL_IMPL_ChnRes_t *pstChnInfo = NULL;
    MI_SCL_IMPL_OutputRes_t *pstPortInfo = NULL;

    MI_SYS_BUG_ON(4479, handle.OnPrintOut == NULL);

    if (argc < 4)
    {
        handle.OnPrintOut(handle, "Unsupport command count: %d.\n", argc);
        handle.OnPrintOut(handle, "scl set portenable, channel port bEnable\n");
        return MI_ERR_SCL_NOT_SUPPORT;
    }

    chnId = (MI_U8)CamOsStrtoul(argv[1], NULL, 10);
    port = (MI_U8)CamOsStrtoul(argv[2], NULL, 10);
    u16Enable = CamOsStrtoul(argv[3], NULL, 10);

    if (chnId >= MI_SCL_CHN_MAX_NUM || g_stSclModRes.stDevRes[pstDevInfo->devId].pstChnRes[chnId] == NULL
        || g_stSclModRes.stDevRes[pstDevInfo->devId].pstChnRes[chnId]->bCreate != TRUE || port >= MI_SCL_OUTPUT_PORT_MAX_NUM)
    {
        handle.OnPrintOut(handle, "channelID[%d] is not Supported or not Create.\n", chnId);
        return MI_ERR_SCL_NOT_SUPPORT;
    }

    pstChnInfo = g_stSclModRes.stDevRes[pstDevInfo->devId].pstChnRes[chnId];
    pstPortInfo = &pstChnInfo->stOutputPortRes[port];
    if (u16Enable == 1)
    {
        MI_SCL_EnableOutputPort(pstDevInfo->devId, chnId, port);
    }
    else
    {
        MI_SCL_DisableOutputPort(pstDevInfo->devId, chnId, port);
    }

    handle.OnPrintOut(handle, "ChanID %d port %d, enable %d \r\n", chnId, port, pstPortInfo->bEnable);

    return s32Ret;
}

static MI_S32 _MI_SCL_IMPL_DebugSetProtectPort(MI_SYS_DEBUG_HANDLE_t handle, MI_U32 u32DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_SCL_IMPL_DevRes_t *pstDevInfo = (MI_SCL_IMPL_DevRes_t *)pUsrData;
    MI_SCL_IMPL_ChnRes_t *pstChnInfo = NULL;
    MI_SCL_IMPL_PortDebugInfo_t *pstPortDbgInfo = NULL;
    MI_SCL_CHANNEL chnId = 0;
    MI_U8 u8PortId = 0;
    MI_BOOL bProtect = FALSE;

    MI_SYS_BUG_ON(4532, handle.OnPrintOut == NULL);

    if (argc < 5)
    {
        handle.OnPrintOut(handle, "Unsupport command count: %d.\n", argc);
        handle.OnPrintOut(handle, "Scl set ProtectPort, channel port clientid bEnable\n");
        return MI_ERR_SCL_NOT_SUPPORT;
    }

    chnId = (MI_U8)CamOsStrtoul(argv[1], NULL, 10);
    u8PortId = CamOsStrtoul(argv[2], NULL, 10);
    bProtect = CamOsStrtoul(argv[3], NULL, 10);

    if (chnId >= MI_SCL_CHN_MAX_NUM || g_stSclModRes.stDevRes[pstDevInfo->devId].pstChnRes[chnId] == NULL
        || g_stSclModRes.stDevRes[pstDevInfo->devId].pstChnRes[chnId]->bCreate != TRUE || u8PortId >= MI_SCL_OUTPUT_PORT_MAX_NUM)
    {
        handle.OnPrintOut(handle, "channelID[%d] port %d is not Supported or not Create.\n", chnId);
        return MI_ERR_SCL_NOT_SUPPORT;
    }

    pstChnInfo = g_stSclModRes.stDevRes[pstDevInfo->devId].pstChnRes[chnId];
    pstPortDbgInfo = &pstChnInfo->stOutputPortRes[u8PortId].stPortDebugInfo;
    strcpy(pstPortDbgInfo->sIPClientId, (char *)argv[4]);
    pstPortDbgInfo->bProcSetProtect = bProtect;
    handle.OnPrintOut(handle, "ProtectPort channel %d, port %d, client %s, ben %d  \r\n", chnId, u8PortId, argv[4], bProtect);

    return s32Ret;
}

static MI_S32 _MI_SCL_IMPL_ProcClearBindQ(MI_SYS_DEBUG_HANDLE_t handle, MI_U32 u32DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData)
{
    MI_SCL_CHANNEL chnId = 0;
    MI_SCL_IMPL_ChnRes_t *pstChnInfo = NULL;
    MI_SCL_IMPL_ChnDbgInfo_t *pstChnDbgInfo = NULL;
    MI_BOOL bClearBindQ = FALSE;
    MI_S32 s32Ret = MI_SUCCESS;
    MI_SCL_IMPL_DevRes_t *pstDevInfo = (MI_SCL_IMPL_DevRes_t *)pUsrData;

    MI_SYS_BUG_ON(4580, handle.OnPrintOut == NULL);

    if (argc < 3)
    {
        handle.OnPrintOut(handle, "Unsupport command count: %d.\n", argc);
        handle.OnPrintOut(handle, "scl set clear bindQ, channel port clientid bEnable\n");
        return MI_ERR_SCL_NOT_SUPPORT;
    }

    chnId = CamOsStrtoul(argv[1], NULL, 10);
    bClearBindQ = CamOsStrtoul(argv[2], NULL, 10);

    if (chnId >= MI_SCL_CHN_MAX_NUM || g_stSclModRes.stDevRes[pstDevInfo->devId].pstChnRes[chnId] == NULL
        || g_stSclModRes.stDevRes[pstDevInfo->devId].pstChnRes[chnId]->bCreate != TRUE)
    {
        handle.OnPrintOut(handle, "channelID[%d] is not Supported or not Create.\n", chnId);
        return MI_ERR_SCL_NOT_SUPPORT;
    }

    pstChnInfo = g_stSclModRes.stDevRes[pstDevInfo->devId].pstChnRes[chnId];
    pstChnDbgInfo = &pstChnInfo->stChnDbgInfo;
    pstChnDbgInfo->bClearBindQ = bClearBindQ;

    return s32Ret;
}

static MI_S32 _MI_SCL_IMPL_ProcSetFpsThreshold(MI_SYS_DEBUG_HANDLE_t handle, MI_U32 u32DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData)
{
    MI_SCL_CHANNEL chnId = 0;
    MI_SCL_IMPL_ChnRes_t *pstChnInfo = NULL;
    MI_SCL_IMPL_PortDebugInfo_t *pstPortDbgInfo = NULL;
    MI_SCL_PORT u8PortId = 0;
    MI_U8 u8FpsTh = 0;
    MI_U16 u16FpsFloatTh = 0;
    MI_S32 s32Ret = MI_SUCCESS;
    MI_SCL_IMPL_DevRes_t *pstDevInfo = (MI_SCL_IMPL_DevRes_t *)pUsrData;

    MI_SYS_BUG_ON(4623, handle.OnPrintOut == NULL);

    if (argc < 5)
    {
        handle.OnPrintOut(handle, "Unsupport command count: %d.\n", argc);
        handle.OnPrintOut(handle, "scl set FpsThres, channel port fpsth FpsFloatTh\n");
        return MI_ERR_SCL_NOT_SUPPORT;
    }

    chnId = CamOsStrtoul(argv[1], NULL, 10);
    u8PortId = (MI_U8)CamOsStrtoul(argv[2], NULL, 10);
    u8FpsTh = CamOsStrtoul(argv[3], NULL, 10);
    u16FpsFloatTh = (MI_U8)CamOsStrtoul(argv[4], NULL, 10);

    if (chnId >= MI_SCL_CHN_MAX_NUM || g_stSclModRes.stDevRes[pstDevInfo->devId].pstChnRes[chnId] == NULL
        || g_stSclModRes.stDevRes[pstDevInfo->devId].pstChnRes[chnId]->bCreate != TRUE || u8PortId >= MI_SCL_OUTPUT_PORT_MAX_NUM)
    {
        handle.OnPrintOut(handle, "channelID[%d] is not Supported or not Create.\n", chnId);
        return MI_ERR_SCL_NOT_SUPPORT;
    }

    pstChnInfo = g_stSclModRes.stDevRes[pstDevInfo->devId].pstChnRes[chnId];
    pstPortDbgInfo = &pstChnInfo->stOutputPortRes[u8PortId].stPortDebugInfo;
    pstPortDbgInfo->u8FpsTh = u8FpsTh;
    pstPortDbgInfo->u16FpsFloatTh = u16FpsFloatTh;

    return s32Ret;
}

static MI_S32 _MI_SCL_IMPL_ProcSetPtsThreshold(MI_SYS_DEBUG_HANDLE_t handle, MI_U32 u32DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData)
{
    MI_SCL_CHANNEL chnId = 0;
    MI_SCL_IMPL_ChnRes_t *pstChnInfo = NULL;
    MI_SCL_IMPL_PortDebugInfo_t *pstPortDbgInfo = NULL;
    MI_SCL_PORT u8PortId = 0;
    MI_U64 u64MaxPtsInterval = 0;
    MI_U64 u64MinPtsInterval = 0;
    MI_S32 s32Ret = MI_SUCCESS;
    MI_SCL_IMPL_DevRes_t *pstDevInfo = (MI_SCL_IMPL_DevRes_t *)pUsrData;

    MI_SYS_BUG_ON(4669, handle.OnPrintOut == NULL);

    if (argc < 5)
    {
        handle.OnPrintOut(handle, "Unsupport command count: %d.\n", argc);
        handle.OnPrintOut(handle, "scl set PtsThres, channel port ptsmin ptsmax\n");
        return MI_ERR_SCL_NOT_SUPPORT;
    }

    chnId = CamOsStrtoul(argv[1], NULL, 10);
    u8PortId = (MI_U8)CamOsStrtoul(argv[2], NULL, 10);
    u64MinPtsInterval = (MI_U8)CamOsStrtoul(argv[3], NULL, 10);
    u64MaxPtsInterval = (MI_U8)CamOsStrtoul(argv[4], NULL, 10);

    if (chnId >= MI_SCL_CHN_MAX_NUM || g_stSclModRes.stDevRes[pstDevInfo->devId].pstChnRes[chnId] == NULL
        || g_stSclModRes.stDevRes[pstDevInfo->devId].pstChnRes[chnId]->bCreate != TRUE || u8PortId >= MI_SCL_OUTPUT_PORT_MAX_NUM)
    {
        handle.OnPrintOut(handle, "channelID[%d] is not Supported or not Create.\n", chnId);
        return MI_ERR_SCL_NOT_SUPPORT;
    }

    pstChnInfo = g_stSclModRes.stDevRes[pstDevInfo->devId].pstChnRes[chnId];
    pstPortDbgInfo = &pstChnInfo->stOutputPortRes[u8PortId].stPortDebugInfo;
    pstPortDbgInfo->u64PtsIntervalMaxUs = u64MaxPtsInterval;
    pstPortDbgInfo->u64PtsIntervalMinUs = u64MinPtsInterval;

    return s32Ret;
}

static MI_S32 _MI_SCL_IMPL_DebugIrqMode(MI_SYS_DEBUG_HANDLE_t handle, MI_U32 u32DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_U16 u16IrqMode = 0;
    MI_SCL_IMPL_DevRes_t *pstDevRes = (MI_SCL_IMPL_DevRes_t *)pUsrData;
    MI_SCL_IMPL_IsrAttr_t *pstSclIsrAttr = NULL;
    MHalVpeSclIrq_t *pstSclIrqMode = NULL;
    MI_SCL_IMPL_SourceSelect_e eSrcSelect = E_MI_SCL_SRC_FROM_INVALID;

    MI_SYS_BUG_ON(4716, handle.OnPrintOut == NULL);
    MI_SYS_BUG_ON(4717, pstDevRes == NULL);

    if (argc < 3)
    {
        handle.OnPrintOut(handle, "param err, not support The number of arguments is less than 3 \n");
        return MI_ERR_SCL_NOT_SUPPORT;
    }

    eSrcSelect = CamOsStrtoul(argv[1], NULL, 10);
    u16IrqMode = CamOsStrtoul(argv[2], NULL, 16);
    if (u16IrqMode == 0 || eSrcSelect > E_MI_SCL_SRC_FROM_MAX)
    {
        handle.OnPrintOut(handle, "param err, not support IrqMode[0x%x] \n", u16IrqMode);
        return MI_ERR_SCL_NOT_SUPPORT;
    }

    handle.OnPrintOut(handle, "IrqMode[0x%x] \n", u16IrqMode);
    pstSclIsrAttr = &g_stSclModRes.stSclIsrAttr[eSrcSelect];
    pstSclIrqMode = &pstSclIsrAttr->stMhalIrqCfg;
    pstSclIrqMode->u8En = TRUE;
    pstSclIrqMode->enIrqMode = u16IrqMode;
    handle.OnPrintOut(handle, "MHalVpeSclEnableIrq irqmode 0x%x, portmode 0x%x, bEn %d \n", pstSclIrqMode->enIrqMode,
                      pstSclIrqMode->enOutputPort, pstSclIrqMode->u8En);
    if (MHalVpeSclEnableIrq(pstSclIrqMode) == TRUE)
    {
        DBG_INFO(4742, "exec function pass\n");
    }
    else
    {
        DBG_ERR(4742, "exec function failed\n");
    }

    return s32Ret;
}

static MI_S32 _MI_SCL_IMPL_DebugResetDev(MI_SYS_DEBUG_HANDLE_t handle, MI_U32 u32DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData)
{
    MI_SCL_IMPL_DevRes_t *pstDevRes = (MI_SCL_IMPL_DevRes_t *)pUsrData;
    MI_SCL_IMPL_ChnRes_t *pstChnRes = NULL;
    MI_SCL_CHANNEL chnId = 0;

    chnId = CamOsStrtoul(argv[1], NULL, 10);
    if (chnId >= MI_SCL_CHN_MAX_NUM || g_stSclModRes.stDevRes[pstDevRes->devId].pstChnRes[chnId] == NULL
        || g_stSclModRes.stDevRes[pstDevRes->devId].pstChnRes[chnId]->bCreate != TRUE)
    {
        handle.OnPrintOut(handle, "channelID[%d] is not Supported or not Create.\n", chnId);
        return MI_ERR_SCL_NOT_SUPPORT;
    }

    pstChnRes = g_stSclModRes.stDevRes[pstDevRes->devId].pstChnRes[chnId];
    MHalVpeSclReset(pstChnRes->pSclCtx);

    return MI_SUCCESS;
}

MI_S32 MI_SCL_IMPL_EarlyInitDevParam(char *cmd, char (*Param)[128])
{
    MI_SCL_DEV devId = 0;
    MI_SCL_IMPL_DevRes_t *pstDevRes = NULL;
    MI_SCL_IMPL_DevDbgAttr_t *pstDevDbgAttr = NULL;

    if (strcmp(cmd, "help") == 0)
    {
        MI_COMMON_Print("\r\n encmdq        [devId] [bUseCmd1] \n");
        MI_COMMON_Print("\r\n debuglv       [devId] [level](1:isp api,2:flow,4:check irq done)\n");
        MI_COMMON_Print("\r\n irqmode       [devId] [IrqMode]\n");
    }

    devId = CamOsStrtoul(Param[0], NULL, 10);
    if (devId >= MI_SCL_DEV_MAX_NUM)
    {
        MI_COMMON_Print("Dev %d no support \n", devId);
        return MI_SUCCESS;
    }

    pstDevRes = &g_stSclModRes.stDevRes[devId];
    pstDevDbgAttr = &pstDevRes->stDevDbgAttr;
    if (strcmp(cmd, "encmdq") == 0)
    {
        pstDevDbgAttr->bUseCmdq = CamOsStrtoul(Param[1], NULL, 10);
        MI_COMMON_Print("Dev%d, cmdq en %d \n", devId, pstDevDbgAttr->bUseCmdq);
    }
    if (strcmp(cmd, "debuglv") == 0)
    {
        pstDevDbgAttr->u32Dbglev = CamOsStrtoul(Param[0], NULL, 10);
        MI_COMMON_Print("Set Device %d Debug level %d \n", devId, pstDevDbgAttr->u32Dbglev);
    }
    if (strcmp(cmd, "irqmode") == 0)
    {
        pstDevDbgAttr->u32IrqMode = (MI_U16)CamOsStrtoul(Param[1], NULL, 16);
        MI_COMMON_Print("Set Device[%d] IrqMode[0x%x] \n", devId, pstDevDbgAttr->u32IrqMode);
    }

    return MI_SUCCESS;
}

MI_S32 MI_SCL_IMPL_Init(void)
{
    MI_SCL_DEV devId = 0;
    MI_SCL_CHANNEL chnId = 0;
    MI_U8 u8SclSrc = 0;
    CamOsThreadAttrb_t stDumpTaskThreadAttr;
    MHalAllocPhyMem_t stMhalAlloc;
    MI_SCL_IMPL_ModuleRes_t *pstModuAttr = &g_stSclModRes;

    memset(&stDumpTaskThreadAttr, 0, sizeof(CamOsThreadAttrb_t));
    memset(&stMhalAlloc, 0, sizeof(MHalAllocPhyMem_t));

    DBG_ENTER(4830, "");

    if (pstModuAttr->u32InitCnt > 0)
    {
        pstModuAttr->u32InitCnt++;
        DBG_WRN(4835, "Already Initialized\n");
        return MI_SUCCESS;
    }
    pstModuAttr->u32InitCnt++;

    pstModuAttr->u32ChipRevision = CamOsChipRevision();
    pstModuAttr->eCurrChipIdx = mi_sys_GetPlatFormIdx();
    MI_COMMON_Print("chipidx %d, revision %d \n", pstModuAttr->eCurrChipIdx, pstModuAttr->u32ChipRevision);

    for (devId = 0; devId < MI_SCL_DEV_MAX_NUM; devId++)
    {
        MI_SCL_IMPL_DevRes_t *pstDevRes = &pstModuAttr->stDevRes[devId];

        pstDevRes->devId = devId;
        for (chnId = 0; chnId < MI_SCL_CHN_MAX_NUM; chnId++)
        {
            CamOsRwsemInit(MI_SCL_CHN_MUTEX(devId, chnId));
        }
    }

    for (u8SclSrc = 0; u8SclSrc < MI_SCL_HWSCL_MAX_NUM; u8SclSrc++)
    {
        MI_SCL_IMPL_IsrAttr_t *pstSclIsrAttr = &pstModuAttr->stSclIsrAttr[u8SclSrc];

        pstSclIsrAttr->devId = devId;
    }

    CamOsTsemInit(&pstModuAttr->stDumpTask_semlock, 1);
    CamOsMemCacheCreate(&g_internalCachep, "mi_scl_internal_cachep", sizeof(MHalVpeSclOutputBufferConfig_t), TRUE);

    stDumpTaskThreadAttr.szName = "SCL_DumpTaskThread";
    stDumpTaskThreadAttr.nPriority = 30;
    stDumpTaskThreadAttr.nStackSize = 1024;
    if (CamOsThreadCreate(&pstModuAttr->hDumptaskThread, &stDumpTaskThreadAttr, (void *(*)(void *))_MI_SCL_IMPL_DumpTaskThread, NULL) != CAM_OS_OK)
    {
        DBG_ERR(4870, "Fail to create dumptask Thread.\n");
    }

    stMhalAlloc.alloc = _MI_SCL_IMPL_MiSysAlloc;
    stMhalAlloc.free = _MI_SCL_IMPL_MiSysFree;
    stMhalAlloc.map = _MI_SCL_IMPL_MiSysMap;
    stMhalAlloc.unmap = _MI_SCL_IMPL_MiSysUnMap;
    stMhalAlloc.flush_cache = _MI_SCL_IMPL_MiSysFlashCache;

    DBG_KMSG(4878, "show  MHalVpeInit:  \n");
    if (!MHalVpeSclInit(&stMhalAlloc, NULL))
    {
        DBG_ERR(4881, "MHalVpeInit init fail \n");
    }

    DBG_EXIT(4884, "");

    return MI_SUCCESS;
}

MI_S32 MI_SCL_IMPL_DeInit(void)
{
    MI_SCL_DEV devId = 0;
    MI_SCL_CHANNEL chnId = 0;
    MI_SCL_PORT portId = 0;
    MI_SCL_IMPL_ModuleRes_t *pstModeRes = &g_stSclModRes;

    DBG_ENTER(4896, "");

    if (pstModeRes->u32InitCnt == 0)
    {
        DBG_ERR(4900, "-------------------MI_SCL already DeInit, return ok !-----------------------\n");
        return MI_SUCCESS;
    }

    pstModeRes->u32InitCnt--;
    if (pstModeRes->u32InitCnt != 0)
    {
        DBG_WRN(4906, "have another bin connect MI_SCL not Deinit\n");
        return MI_SUCCESS;
    }

    for (devId = 0; devId < MI_SCL_DEV_MAX_NUM; devId++)
    {
        MI_SCL_IMPL_DevRes_t *pstDevRes = &pstModeRes->stDevRes[devId];

        for (chnId = 0; chnId < 32; chnId++)
        {
            MI_SCL_IMPL_ChnRes_t *pstChnRes = pstDevRes->pstChnRes[chnId];

            if (pstChnRes != NULL && pstChnRes->bCreate == TRUE)
            {
                MI_SYS_ChnPort_t stDstChnPort;
                MI_SYS_ChnPort_t stSrcChnPort;

                stDstChnPort.eModId = E_MI_MODULE_ID_SCL;
                stDstChnPort.u32DevId = devId;
                stDstChnPort.u32ChnId = chnId;
                stDstChnPort.u32PortId = 0;
                mi_sys_UnBindChnPort(NULL, &stDstChnPort);

                stSrcChnPort.eModId = E_MI_MODULE_ID_SCL;
                stSrcChnPort.u32DevId = devId;
                stSrcChnPort.u32ChnId = chnId;
                stSrcChnPort.u32PortId = 0;
                mi_sys_UnBindChnPort(&stSrcChnPort, NULL);

                for (portId = 0; portId < MI_SCL_OUTPUT_PORT_MAX_NUM; portId++)
                {
                    MI_SCL_IMPL_OutputRes_t *pstOutputPortRes = &pstDevRes->pstChnRes[chnId]->stOutputPortRes[portId];

                    if (pstOutputPortRes->bEnable == TRUE)
                    {
                        MI_SCL_IMPL_DisableOutputPort(devId, chnId, portId);
                    }
                }

                if (pstChnRes->bStart == TRUE)
                {
                    MI_SCL_IMPL_StopChannel(devId, chnId);
                }
                MI_SCL_IMPL_DestroyChannel(devId, chnId);
            }
        }

        if (pstDevRes->bCreate == TRUE)
        {
            while (pstDevRes->u32CreateRefCnt)
            {
                MI_SCL_IMPL_DestroyDevice(devId);
            }
        }
    }

    for (devId = 0; devId < MI_SCL_DEV_MAX_NUM; devId++)
    {
        for (chnId = 0; chnId < MI_SCL_CHN_MAX_NUM; chnId++)
        {
            CamOsRwsemDeinit(MI_SCL_CHN_MUTEX(devId, chnId));
        }
    }

    CamOsThreadStop(pstModeRes->hDumptaskThread);
    CamOsTsemDeinit(&pstModeRes->stDumpTask_semlock);
    CamOsMemCacheDestroy(&g_internalCachep);

    DBG_KMSG(4972, "MHalDeInit \n");
    if (MHalVpeSclDeInit() == TRUE)
    {
        DBG_INFO(4973, "exec function pass\n");
    }
    else
    {
        DBG_ERR(4973, "exec function failed\n");
    }

    memset(pstModeRes->stSclIsrAttr, 0, sizeof(MI_SCL_IMPL_ModuleRes_t) - sizeof(pstModeRes->stDevRes));

    DBG_EXIT(4978, "");

    return MI_SUCCESS;
}

MI_S32 MI_SCL_IMPL_DevInitParam(void)
{
    MI_U8 u8DevId = 0;

    for (u8DevId = 0; u8DevId < MI_SCL_DEV_MAX_NUM; u8DevId++)
    {
        MI_SCL_IMPL_DevRes_t *pstDevRes = &g_stSclModRes.stDevRes[u8DevId];
        MI_SCL_IMPL_DevDbgAttr_t *pstDevDbgAttr = &pstDevRes->stDevDbgAttr;

        pstDevDbgAttr->bUseCmdq = TRUE;
        pstDevDbgAttr->eSclLevelMode = E_MHAL_SCL_OUTPUT_MODE_SCALING_1LEVEL_NONE_MODE;
        pstDevDbgAttr->u32Dbglev = 0;
        pstDevDbgAttr->u32IrqMode = 0;
    }

    return MI_SUCCESS;
}

static inline MI_S32 _MI_SCL_IMPL_TransDevIdToSclSrcSelect(MI_SCL_DEV devId, MI_U32 *pU32SrcSelect)
{
    switch (devId)
    {
        case 0:
            *pU32SrcSelect = 1 << E_MI_SCL_SRC_FROM_ISP_REALTIME;
            break;
        case 1:
            *pU32SrcSelect = 1 << E_MI_SCL_SRC_FROM_RDMA0;
            break;
        case 2:
            *pU32SrcSelect = 1 << E_MI_SCL_SRC_FROM_YUV_REALTIME;
            break;
        case 3:
            *pU32SrcSelect = (1 << E_MI_SCL_SRC_FROM_RDMA1) | (1 << E_MI_SCL_SRC_FROM_RDMA_ROT);
            break;
        default:
            break;
    }

    return MI_SUCCESS;
}

static inline MI_S32 _MI_SCL_IMPL_RequestEnableIrq(MI_SCL_IMPL_DevRes_t *pstDevRes, MI_SCL_IMPL_SourceSelect_e eSrcSelect)
{
    MI_SCL_IMPL_IsrAttr_t *pstSclIsrAttr = &g_stSclModRes.stSclIsrAttr[eSrcSelect];
    MHalVpeSclIrq_t *pstMhalIrqCfg = &pstSclIsrAttr->stMhalIrqCfg;
    MHalVpeIrqEnableMode_e eIrqMode = E_MHAL_SCL_IRQ_REALTIME_MODE;
    MI_S32 s32Ret = MI_SUCCESS;

    switch (eSrcSelect)
    {
        case E_MI_SCL_SRC_FROM_ISP_REALTIME:
            pstMhalIrqCfg->enInputMode = E_MHAL_SCL_INPUT_MODE_ISP;
            pstMhalIrqCfg->enInputDevNum = E_MHAL_SCL_INPUT_DEVICE_0;
            eIrqMode = E_MHAL_SCL_IRQ_REALTIME_MODE;
            break;
        case E_MI_SCL_SRC_FROM_RDMA0:
            pstMhalIrqCfg->enInputMode = E_MHAL_SCL_INPUT_MODE_RDMA;
            pstMhalIrqCfg->enInputDevNum = E_MHAL_SCL_INPUT_DEVICE_0;
            eIrqMode = E_MHAL_SCL_IRQ_FRAME_MODE;
            break;
        case E_MI_SCL_SRC_FROM_YUV_REALTIME:
            pstMhalIrqCfg->enInputMode = E_MHAL_SCL_INPUT_MODE_VIF;
            pstMhalIrqCfg->enInputDevNum = E_MHAL_SCL_INPUT_DEVICE_0;
            eIrqMode = E_MHAL_SCL_IRQ_REALTIME_MODE | E_MHAL_SCL_IRQ_MULTIINT_MODE;
            break;
        case E_MI_SCL_SRC_FROM_RDMA1:
            pstMhalIrqCfg->enInputMode = E_MHAL_SCL_INPUT_MODE_RDMA;
            pstMhalIrqCfg->enInputDevNum = E_MHAL_SCL_INPUT_DEVICE_1;
            eIrqMode = E_MHAL_SCL_IRQ_FRAME_MODE;
            break;
        case E_MI_SCL_SRC_FROM_RDMA_ROT:
            pstMhalIrqCfg->enInputMode = E_MHAL_SCL_INPUT_MODE_ROT;
            pstMhalIrqCfg->enInputDevNum = E_MHAL_SCL_INPUT_DEVICE_0;
            eIrqMode = E_MHAL_SCL_IRQ_FRAME_MODE;
            break;
        default:
            DBG_ERR(5063, "Source select %d, no support \n", eSrcSelect);
            return MI_ERR_SCL_NOT_SUPPORT;
    }

    if (pstDevRes->stDevDbgAttr.u32IrqMode)
    {
        eIrqMode = pstDevRes->stDevDbgAttr.u32IrqMode;
    }
    pstMhalIrqCfg->enIrqMode = eIrqMode;
    pstMhalIrqCfg->u8En = TRUE;
    pstMhalIrqCfg->enOutputPort = pstDevRes->stSclDevAttr.u32NeedUseHWOutPortMask;
    MHalVpeSclGetIrqNum(&pstSclIsrAttr->u32IrqNum, pstMhalIrqCfg);
    pstSclIsrAttr->devId = pstDevRes->devId;
    s32Ret = _MI_SCL_IMPL_RequestIrq(pstSclIsrAttr->u32IrqNum, _MI_SCL_IMPL_Isr, "SCL-IRQ", pstSclIsrAttr);
    if (s32Ret < 0)
    {
        DBG_ERR(5076, "SCL Fail to request_irq: %d.\n", pstSclIsrAttr->u32IrqNum);
    }

    DBG_KMSG(5079, "dev %d sorce %d MHalVpeSclEnableIrq inputmode %d irqmode 0x%x, portmode 0x%x, bEn %d \n", pstDevRes->devId,
             eSrcSelect, pstMhalIrqCfg->enInputMode, pstMhalIrqCfg->enIrqMode, pstMhalIrqCfg->enOutputPort, pstMhalIrqCfg->u8En);
    MI_SCL_EXEC_FUNC(5082, MHalVpeSclEnableIrq(pstMhalIrqCfg));

    return s32Ret;
}

static inline MI_S32 _MI_SCL_IMPL_DisableFreeIrq(MI_SCL_IMPL_DevRes_t *pstDevRes, MI_SCL_IMPL_SourceSelect_e eSrcSelect)
{
    MI_SCL_IMPL_IsrAttr_t *pstSclIsrAttr = &g_stSclModRes.stSclIsrAttr[eSrcSelect];
    MHalVpeSclIrq_t *pstMhalIrqCfg = &pstSclIsrAttr->stMhalIrqCfg;

    pstMhalIrqCfg->u8En = FALSE;
    DBG_KMSG(5094, "Dev %d, srcselect %d, MHalVpeSclEnableIrq irqmode0x%x, portmode 0x%0x, bEn %d \n", pstDevRes->devId, eSrcSelect,
             pstMhalIrqCfg->enIrqMode, pstMhalIrqCfg->enOutputPort, pstMhalIrqCfg->u8En);
    MI_SCL_EXEC_FUNC(5097, MHalVpeSclEnableIrq(pstMhalIrqCfg));
    _MI_SCL_IMPL_FreeIrq(pstSclIsrAttr->u32IrqNum, pstSclIsrAttr);

    return MI_SUCCESS;
}

static MI_S32 _MI_SCL_IMPL_ChnAttachScl(MI_SCL_IMPL_ChnRes_t *pstChnRes, MI_SCL_IMPL_SourceSelect_e eSrcSelect)
{
    MI_SCL_IMPL_IsrAttr_t *pstSclIsrAttr = &g_stSclModRes.stSclIsrAttr[eSrcSelect];
    MHalVpeSclAttach_t stSclAttachCfg;
    MHalVpeSclIrq_t *pstMhalSclIrqRes = &pstSclIsrAttr->stMhalIrqCfg;

    stSclAttachCfg.enInputPortMode = pstMhalSclIrqRes->enInputMode;
    stSclAttachCfg.enInputDevNum = pstMhalSclIrqRes->enInputDevNum;
    stSclAttachCfg.enOutmode = pstMhalSclIrqRes->enOutputPort;
    stSclAttachCfg.stDefaultSize.u16Width = 1280;
    stSclAttachCfg.stDefaultSize.u16Height = 720;
    DBG_KMSG(5119, "chn%d, MHalVpeSclInstanceAttach inputmode %d, inputdevnum %d, outputmode %d\n", pstChnRes->chnId,
             stSclAttachCfg.enInputPortMode, stSclAttachCfg.enInputDevNum, stSclAttachCfg.enOutmode);
    if (MHalVpeSclInstanceAttach(pstChnRes->pSclCtx, &stSclAttachCfg) != TRUE)
    {
        DBG_ERR(5121, "exec function failed\n");
        return E_MI_ERR_FAILED;
    }

    pstChnRes->bAttach = TRUE;

    return MI_SUCCESS;
}

static inline MI_S32 _MI_SCL_IMPL_ChnDetachScl(MI_SCL_IMPL_ChnRes_t *pstChnRes)
{
    MI_U8 u8PortId;

    if (pstChnRes->bAttach == TRUE)
    {
        DBG_KMSG(5132, "chn%d, MHalVpeSclInstanceDetach \n", pstChnRes->chnId);
        MI_SCL_EXEC_FUNC(5133, MHalVpeSclInstanceDetach(pstChnRes->pSclCtx));
        pstChnRes->bAttach = FALSE;
        memset(&pstChnRes->stInputPortRes[0].stMhalSclInputDmaCfg, 0, sizeof(MHalVpeSclDmaConfig_t));
        memset(&pstChnRes->stInputPortRes[0].stMhalSclRotCfg, 0, sizeof(MHalVpeSclRotationConfig_t));
        memset(&pstChnRes->stInputPortRes[0].stMhalSclInputSizeCfg, 0, sizeof(MHalVpeSclPortSizeConfig_t));
        pstChnRes->stInputPortRes[0].stMhalSclInputDmaCfg.enFormat = E_MHAL_PIXEL_FRAME_FORMAT_MAX;
        for (u8PortId = 0; u8PortId < MI_SCL_OUTPUT_PORT_MAX_NUM; u8PortId++)
        {
            memset(&pstChnRes->stOutputPortRes[u8PortId].stMhalSclDmaConfig, 0, sizeof(MHalVpeSclDmaConfig_t));
            memset(&pstChnRes->stOutputPortRes[u8PortId].stMhalPreCropCfg, 0, sizeof(MHalVpeSclPreCropConfig_t));
            memset(&pstChnRes->stOutputPortRes[u8PortId].stMhalSclPortMirrorFlipCfg, 0, sizeof(MHalVpeSclPortMirrorFlipConfig_t));
            memset(&pstChnRes->stOutputPortRes[u8PortId].stMhalSclPortSizeCfg, 0, sizeof(MHalVpeSclPortSizeConfig_t));
            pstChnRes->stOutputPortRes[u8PortId].stMhalSclDmaConfig.enFormat = E_MHAL_PIXEL_FRAME_FORMAT_MAX;
        }
    }
    else
    {
        DBG_ERR(5155, "chn%d, not attach \n", pstChnRes->chnId);
    }

    return MI_SUCCESS;
}

MI_S32 MI_SCL_IMPL_CreateDevice(MI_SCL_DEV DevId, MI_SCL_DevAttr_t *pstSclDevAttr)
{
    mi_sys_ModuleDevInfo_t stModInfo;
    MI_SCL_IMPL_DevRes_t *pstDevRes = NULL;
    MI_S32 s32Ret = MI_SUCCESS;
    MI_SCL_IMPL_ModuleRes_t *pstModRes = &g_stSclModRes;
    MI_U8 u8SrcSelectId = 0;
    mi_sys_ModuleDevProcfsOps_t stModuleProcfsOps;

    memset(&stModInfo, 0, sizeof(mi_sys_ModuleDevInfo_t));

    if (pstSclDevAttr == NULL)
    {
        DBG_ERR(5173, "null pointer err\n");
        return MI_ERR_SCL_NULL_PTR;
    }
    if (DevId >= MI_SCL_DEV_MAX_NUM)
    {
        DBG_ERR(5176, "DevId %d, no support \n", DevId);
        return MI_ERR_SCL_NOT_SUPPORT;
    }

    pstDevRes = &pstModRes->stDevRes[DevId];
    DBG_ENTER(5181, "Dev%d, HWSclUse 0x%x\n", DevId, pstSclDevAttr->u32NeedUseHWOutPortMask);

    if (pstSclDevAttr->u32NeedUseHWOutPortMask == E_MI_SCL_HWSCLID_INVALID
        || pstSclDevAttr->u32NeedUseHWOutPortMask >= E_MI_SCL_HWSCL_MAX)
    {
        DBG_ERR(5187, "Dev%d, u32NeedUseHWOutPortMask %d err \n", DevId, pstSclDevAttr->u32NeedUseHWOutPortMask);
        return MI_ERR_SCL_NOT_SUPPORT;
    }
    if (DevId == 3 && pstSclDevAttr->u32NeedUseHWOutPortMask != E_MI_SCL_HWSCL5)
    {
        DBG_ERR(5194, "Dev %d, use HWSclid %d, ROT rdma only support use HWSCL%d \n", DevId, pstSclDevAttr->u32NeedUseHWOutPortMask,
                E_MI_SCL_HWSCL5);
        return MI_ERR_SCL_NOT_SUPPORT;
    }

    if (pstDevRes->bCreate == TRUE)
    {
        if (pstSclDevAttr->u32NeedUseHWOutPortMask != pstDevRes->stSclDevAttr.u32NeedUseHWOutPortMask)
        {
            DBG_ERR(5204, "Dev %d, have create use sclmask 0x%x, current cfg 0x%x, is diffrent err \n", DevId,
                    pstDevRes->stSclDevAttr.u32NeedUseHWOutPortMask, pstSclDevAttr->u32NeedUseHWOutPortMask);
            return MI_ERR_SCL_ILLEGAL_PARAM;
        }
        MI_COMMON_Print("MI_SCL Dev%d have Create\n", DevId);
    }
    else
    {
        if (pstModRes->u32HaveUsedHWScl & pstSclDevAttr->u32NeedUseHWOutPortMask)
        {
            DBG_ERR(5216, "scl module have use sclmask 0x%x, dev%d user set use sclmask 0x%x, scl have been used \n",
                    pstModRes->u32HaveUsedHWScl, DevId, pstSclDevAttr->u32NeedUseHWOutPortMask);
            return MI_ERR_SCL_ILLEGAL_PARAM;
        }

        stModInfo.eModuleId = E_MI_MODULE_ID_SCL;
        stModInfo.u32DevId = DevId;
        stModInfo.u32DevInputPortNum = MI_SCL_INPUT_PORT_MAX_NUM;
        stModInfo.u32DevOutputPortNum = MI_SCL_OUTPUT_PORT_MAX_NUM;
        stModInfo.u32DevChnNum = MI_SCL_CHN_MAX_NUM;
        stModInfo.u32DevPassNum = 1;
        stModInfo.u32ThreadPriority = g_threadPriority;
        stModInfo.astModuleDevOps.onGetInterBindInputPortPassId = _MI_SCL_IMPL_ModuleonGetInterBindInputPortPassId;
        stModInfo.astModuleDevOps.onGetInterBindOutputPortPassId = _MI_SCL_IMPL_ModuleonGetInterBindOutputPortPassId;
        stModInfo.astDevPassOps[0].OnPreProcessInputTask = _MI_SCL_IMPL_OnPreProcessInputTask;
        stModInfo.astDevPassOps[0].OnPrepareOutputTaskMetaInfo = _MI_SCL_IMPL_OnPrepareOutputTaskMetaInfo;
        stModInfo.astDevPassOps[0].EnqueueInputTask = _MI_SCL_IMPL_EnqueueInputTask;
        stModInfo.astDevPassOps[0].BarrierInputTask = _MI_SCL_IMPL_BarrierInputTask;
        stModInfo.astDevPassOps[0].CheckInputTaskStatus = _MI_SCL_IMPL_CheckInputTaskStatus;
        stModInfo.astDevPassOps[0].DequeueInputTask = _MI_SCL_IMPL_DequeueInputTask;
        stModInfo.astDevPassOps[0].CheckOutputTaskStatus = _MI_SCL_IMPL_CheckOutputTaskStatus;
        stModInfo.astDevPassOps[0].DequeueOutputTask = _MI_SCL_IMPL_DequeueOutputTask;
        stModInfo.astDevPassOps[0].OnGetInputPortBindCapability = _MI_SCL_IMPL_OnGetInputPortBindCapability;
        stModInfo.astDevPassOps[0].OnGetOutputPortBindCapability = _MI_SCL_IMPL_OnGetOutputPortBindCapability;
        stModInfo.astDevPassOps[0].OnBindInputPort = _MI_SCL_IMPL_OnBindInputPort;
        stModInfo.astDevPassOps[0].OnUnBindInputPortPost = _MI_SCL_IMPL_OnUnBindInputPort;
        stModInfo.astDevPassOps[0].OnBindOutputPort = _MI_SCL_IMPL_OnBindOutputPort;
        stModInfo.astDevPassOps[0].OnUnBindOutputPortPost = _MI_SCL_IMPL_OnUnBindOutputPort;
        stModInfo.astDevPassOps[0].OnGetPassInputPortNum = _MI_SCL_IMPL_OnGetPassInputPortNum;
        stModInfo.astDevPassOps[0].OnGetPassOutputPortNum = _MI_SCL_IMPL_GetPassOutputPortNum;
        stModInfo.astDevPassOps[0].RejectCmdq = _MI_SCL_IMPL_RejectCmdq;
        stModInfo.astDevPassOps[0].OnResetDevPass = _MI_SCL_IMPL_ResetDevPass;
        stModInfo.astModuleDevOps.onConfigSramBuf = _MI_SCL_IMPL_ConfigSramBuf;
        stModInfo.astModuleDevOps.AllowPreemptionSram = _MI_SCL_IMPL_AllowPreemptionSram;
        stModInfo.astModuleDevOps.AllowMoveableSram = _MI_SCL_IMPL_AllowMoveableSram;
        if (pstDevRes->stDevDbgAttr.bUseCmdq == TRUE)
        {
            stModInfo.astDevPassOps[0].force_accept_multi_inputtsk_count = 0x88;
        }
        if (DevId == 1 || DevId == 3)
        {
            stModInfo.astDevPassOps[0].NeedIndividualWorkThread = _MI_SCL_IMPL_NeedIndividualWorkThread;
        }

        stModuleProcfsOps.OnDumpDevAttr = _MI_SCL_IMPL_OnDumpDevAttr;
        stModuleProcfsOps.OnDumpChannelAttr = _MI_SCL_IMPL_OnDumpChannelAttr;
        stModuleProcfsOps.OnDumpInputPortAttr = _MI_SCL_IMPL_OnDumpInputPortAttr;
        stModuleProcfsOps.OnDumpOutPortAttr = _MI_SCL_IMPL_OnDumpOutPortAttr;
        stModuleProcfsOps.OnHelp = _MI_SCL_IMPL_OnHelp;

        pstDevRes->hMiDev = mi_sys_RegisterDev(&stModInfo, pstDevRes, &stModuleProcfsOps, MI_COMMON_RealGetSelfDir(MI_DEVICE_GetSelfDir()));
        if (pstDevRes->hMiDev == NULL)
        {
            DBG_ERR(5295, "Fail to register dev[%d].", DevId);
            return MI_ERR_SCL_NOTREADY;
        }

        mi_sys_RegistCommand("debugmutex", 0, _MI_SCL_IMPL_DebugMutexInfo, pstDevRes->hMiDev);
        mi_sys_RegistCommand("setprecrop", 6, _MI_SCL_IMPL_DebugSetPreCop, pstDevRes->hMiDev);
        mi_sys_RegistCommand("stopchnl", 2, _MI_SCL_IMPL_DebugStopChnl, pstDevRes->hMiDev);
        mi_sys_RegistCommand("dumptaskfile", 5, _MI_SCL_IMPL_DumpTaskFile, pstDevRes->hMiDev);
        mi_sys_RegistCommand("setatom", 1, _MI_SCL_IMPL_SetInitAtom, pstDevRes->hMiDev);
        mi_sys_RegistCommand("setmirrorflip", 4, _MI_SCL_IMPL_DebugSetPortMirrorFlip, pstDevRes->hMiDev);
        mi_sys_RegistCommand("clearbuf", 4, _MI_SCL_IMPL_DebugClearBuf, pstDevRes->hMiDev);
        mi_sys_RegistCommand("debuglv", 2, _MI_SCL_IMPL_DebugLv, pstDevRes->hMiDev);
        mi_sys_RegistCommand("enableport", 3, _MI_SCL_IMPL_DebugEnablePort, pstDevRes->hMiDev);
        mi_sys_RegistCommand("protectport", 4, _MI_SCL_IMPL_DebugSetProtectPort, pstDevRes->hMiDev);
        mi_sys_RegistCommand("clearbindq", 2, _MI_SCL_IMPL_ProcClearBindQ, pstDevRes->hMiDev);
        mi_sys_RegistCommand("fpsth", 4, _MI_SCL_IMPL_ProcSetFpsThreshold, pstDevRes->hMiDev);
        mi_sys_RegistCommand("ptsth", 4, _MI_SCL_IMPL_ProcSetPtsThreshold, pstDevRes->hMiDev);
        mi_sys_RegistCommand("irqmode", 2, _MI_SCL_IMPL_DebugIrqMode, pstDevRes->hMiDev);
        mi_sys_RegistCommand("pattern", 5, _MI_SCL_IMPL_DebugGenOutPattern, pstDevRes->hMiDev);
        mi_sys_RegistCommand("resethw", 1, _MI_SCL_IMPL_DebugResetDev, pstDevRes->hMiDev);

        pstDevRes->devId = DevId;
        pstDevRes->u32SquenceNumber = 0xffffffff;
        pstDevRes->u32RingSclId = 0xffffffff;
        pstDevRes->bCreate = TRUE;
        pstDevRes->u8InitAtomValue = 4;
        pstDevRes->stSclDevAttr.u32NeedUseHWOutPortMask = pstSclDevAttr->u32NeedUseHWOutPortMask;
        pstModRes->u32HaveUsedHWScl |= pstSclDevAttr->u32NeedUseHWOutPortMask;

        _MI_SCL_IMPL_TransDevIdToSclSrcSelect(DevId, &pstDevRes->u32SclSrcMask);
        for (u8SrcSelectId = 0; u8SrcSelectId < E_MI_SCL_SRC_FROM_MAX; u8SrcSelectId++)
        {
            MI_U32 u32SrcSelect = 1 << u8SrcSelectId;

            if (pstDevRes->u32SclSrcMask & u32SrcSelect)
            {
                _MI_SCL_IMPL_RequestEnableIrq(pstDevRes, u8SrcSelectId);
            }
        }

        if (DevId == 3)
        {
            MI_SCL_ChannelAttr_t stSclChnAttr;
            MI_SYS_ChnPort_t stChnPort;

            memset(&stChnPort, 0, sizeof(MI_SYS_ChnPort_t));
            stSclChnAttr.u32Reserved = 0;
            MI_SCL_IMPL_CreateChannel(DevId, 32, &stSclChnAttr);
            MI_SCL_IMPL_StartChannel(DevId, 32);
            MI_SCL_IMPL_EnableOutputPort(DevId, 32, 0);
            stChnPort.eModId = E_MI_MODULE_ID_SCL;
            stChnPort.u32DevId = DevId;
            stChnPort.u32ChnId = 32;
            stChnPort.u32PortId = 0;
            mi_sys_SetChnOutputPortDepth(&stChnPort, 1, 2);

            MI_SCL_IMPL_CreateChannel(DevId, 33, &stSclChnAttr);
            MI_SCL_IMPL_StartChannel(DevId, 33);
            MI_SCL_IMPL_EnableOutputPort(DevId, 33, 0);
            stChnPort.u32ChnId = 33;
            mi_sys_SetChnOutputPortDepth(&stChnPort, 1, 2);
        }

        DBG_EXIT(5361, "");
    }

    pstDevRes->u32CreateRefCnt++;

    return s32Ret;
}

MI_S32 MI_SCL_IMPL_DestroyDevice(MI_SCL_DEV DevId)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_SCL_IMPL_DevRes_t *pstDevRes = NULL;
    MI_U32 u32NoRestSize = 0;
    MI_U8 u8SrcSelectId = 0;
    MI_SCL_IMPL_ModuleRes_t *pstModRes = &g_stSclModRes;

    DBG_ENTER(5379, "DevId %d \n", DevId);
    if (DevId >= MI_SCL_DEV_MAX_NUM || pstModRes->stDevRes[DevId].bCreate != TRUE)
    {
        DBG_ERR(5383, "Dev%d, check dev create fail \n", DevId);
        return MI_ERR_SCL_ILLEGAL_PARAM;
    }

    pstDevRes = &pstModRes->stDevRes[DevId];
    pstDevRes->u32CreateRefCnt--;
    if (pstDevRes->u32CreateRefCnt != 0)
    {
        MI_COMMON_Print("MI_SCL Dev%d refcnt %d not destroy\n", DevId, pstDevRes->u32CreateRefCnt);
        return MI_SUCCESS;
    }

    if (DevId == 3)
    {
        MI_SCL_IMPL_DisableOutputPort(DevId, 32, 0);
        MI_SCL_IMPL_StopChannel(DevId, 32);
        MI_SCL_IMPL_DestroyChannel(DevId, 32);
        MI_SCL_IMPL_DisableOutputPort(DevId, 33, 0);
        MI_SCL_IMPL_StopChannel(DevId, 33);
        MI_SCL_IMPL_DestroyChannel(DevId, 33);
    }

    for (u8SrcSelectId = 0; u8SrcSelectId < E_MI_SCL_SRC_FROM_MAX; u8SrcSelectId++)
    {
        MI_U32 u32SrcSelect = 1 << u8SrcSelectId;

        if (pstDevRes->u32SclSrcMask & u32SrcSelect)
        {
            _MI_SCL_IMPL_DisableFreeIrq(pstDevRes, u8SrcSelectId);
        }
    }

    DBG_KMSG(5416, "mi_sys_unregisterdev handle %p \n", pstDevRes->hMiDev);
    s32Ret = mi_sys_UnRegisterDev(pstDevRes->hMiDev);
    if (s32Ret != MI_SUCCESS)
    {
        DBG_ERR(5420, "mi_sys_UnRegisterDev :d%d %X\n", DevId, s32Ret);
    }

    pstModRes->u32HaveUsedHWScl &= ~pstDevRes->stSclDevAttr.u32NeedUseHWOutPortMask;
    u32NoRestSize = sizeof(MI_SCL_IMPL_DevDbgAttr_t);
    memset((MI_U8 *)pstDevRes + u32NoRestSize, 0, sizeof(MI_SCL_IMPL_DevRes_t) - u32NoRestSize);
    DBG_EXIT(5431, "\n");

    return s32Ret;
}

MI_S32 MI_SCL_IMPL_CreateChannel(MI_SCL_DEV DevId, MI_SCL_CHANNEL ChnId, MI_SCL_ChannelAttr_t *pstChnAttr)
{
    MI_SCL_IMPL_DevRes_t *pstDevRes = NULL;
    MI_SCL_IMPL_ChnRes_t *pstChnRes = NULL;
    MI_SCL_PORT portId = 0;
    MI_U8 u8SclId = 0;
    MI_U8 u8SrcSelectId = 0;
    MI_SYS_FrameBufExtraConfig_t stFrameBufExtConfig;
    MI_S32 s32Ret = MI_SUCCESS;

    memset(&stFrameBufExtConfig, 0, sizeof(MI_SYS_FrameBufExtraConfig_t));

    DBG_ENTER(5446, "dev%d, chn%d \n", DevId, ChnId);
    if (DevId >= MI_SCL_DEV_MAX_NUM || g_stSclModRes.stDevRes[DevId].bCreate != TRUE)
    {
        DBG_ERR(5450, "DevId %d, no create \n", DevId);
        return MI_ERR_SCL_NOT_SUPPORT;
    }

    pstDevRes = &g_stSclModRes.stDevRes[DevId];
    if (ChnId >= MI_SCL_CHN_MAX_NUM)
    {
        DBG_ERR(5456, "dev %d chnid %d, no support \n", DevId, ChnId);
        return MI_ERR_SCL_NOT_SUPPORT;
    }
    if (pstDevRes->pstChnRes[ChnId] != NULL && pstDevRes->pstChnRes[ChnId]->bCreate == TRUE)
    {
        DBG_ERR(5462, "dev %d chnid %d, have create \n", DevId, ChnId);
        return MI_ERR_SCL_NOT_SUPPORT;
    }

    pstDevRes->pstChnRes[ChnId] = CamOsMemAlloc(sizeof(MI_SCL_IMPL_ChnRes_t));
    pstChnRes = pstDevRes->pstChnRes[ChnId];
    if (pstChnRes == NULL)
    {
        DBG_ERR(5470, "dev %d chnid %d, Alloc fail \n", DevId, ChnId);
        return MI_ERR_SCL_NOMEM;
    }

    pstChnRes->devId = DevId;
    pstChnRes->chnId = ChnId;
    pstChnRes->pstSclOutBuffConfig = CamOsMemCacheAlloc(&g_internalCachep);
    if (pstChnRes->pstSclOutBuffConfig == NULL)
    {
        DBG_ERR(5480, "Channel id: %d alloc mem Fail.\n", ChnId);
        return MI_ERR_SCL_NOMEM;
    }

    MI_SCL_CHN_DOWN_WRITE(5484, pstChnRes);
    if (!MHalVpeCreateSclInstance(&pstChnRes->pSclCtx))
    {
        CamOsMemCacheFree(&g_internalCachep, pstChnRes->pstSclOutBuffConfig);
        pstChnRes->pstSclOutBuffConfig = NULL;
        DBG_ERR(5489, "Channel id: %d MHalVpeCreateSclInstance Fail.\n", ChnId);
        s32Ret = E_MI_ERR_ILLEGAL_PARAM;
    }
    else
    {
        DBG_KMSG(5494, "dev %d, chn %d  ctx %p \n", DevId, ChnId, pstChnRes->pSclCtx);
        if (DevId == 3)
        {
            pstChnRes->eSrcSelect = E_MI_SCL_SRC_FROM_RDMA1;
        }
        else
        {
            for (u8SrcSelectId = 0; u8SrcSelectId < E_MI_SCL_SRC_FROM_MAX; u8SrcSelectId++)
            {
                MI_U32 u32SrcSelect = 1 << u8SrcSelectId;

                if (pstDevRes->u32SclSrcMask & u32SrcSelect)
                {
                    pstChnRes->eSrcSelect = u8SrcSelectId;
                    break;
                }
            }
        }
        pstChnRes->stInputPortRes[0].stMhalSclInputDmaCfg.enFormat = E_MHAL_PIXEL_FRAME_FORMAT_MAX;
        pstChnRes->bCreate = TRUE;
        pstChnRes->stSclChnAttr = *pstChnAttr;
        CamOsAtomicSet(&pstChnRes->stAtomTask, 0);
        _MI_SCL_IMPL_ChnAttachScl(pstChnRes, pstChnRes->eSrcSelect);

        stFrameBufExtConfig.u16BufHAlignment = 16;
        stFrameBufExtConfig.u16BufVAlignment = 2;
        stFrameBufExtConfig.u16BufChromaAlignment = 1;
        mi_sys_SetInputPortBufExtConf(pstDevRes->hMiDev, ChnId, 0, 0, &stFrameBufExtConfig);

        for (portId = 0; portId < MI_SCL_OUTPUT_PORT_MAX_NUM; portId++)
        {
            MI_SCL_IMPL_OutputRes_t *pstOutputRes = &pstChnRes->stOutputPortRes[portId];
            MI_BOOL bHaveScl = FALSE;

            for (; u8SclId < MI_SCL_HWSCL_MAX_NUM; u8SclId++)
            {
                if (pstDevRes->stSclDevAttr.u32NeedUseHWOutPortMask & (1 << u8SclId))
                {
                    bHaveScl = TRUE;
                    break;
                }
            }

            if (bHaveScl == TRUE)
            {
                pstOutputRes->eHWSclId = 1 << u8SclId;
                _MI_SCL_IMPL_TransMISclIdToMhalDmaPort(pstOutputRes->eHWSclId, &pstOutputRes->eMhalDmaPortId);
                pstOutputRes->u8SclId = u8SclId;
                pstOutputRes->stMhalSclDmaConfig.enFormat = E_MHAL_PIXEL_FRAME_FORMAT_MAX;
                u8SclId++;
            }
            else
            {
                pstOutputRes->eHWSclId = E_MI_SCL_HWSCL_MAX;
                pstOutputRes->eMhalDmaPortId = E_MHAL_SCL_PORT_MAX;
                pstOutputRes->u8SclId = MI_SCL_HWSCL_MAX_NUM;
            }
        }
    }
    MI_SCL_CHN_UP_WRITE(5555, pstChnRes);

    return s32Ret;
}

MI_S32 MI_SCL_IMPL_DestroyChannel(MI_SCL_DEV DevId, MI_SCL_CHANNEL ChnId)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_U8 u8PortId = 0;

    DBG_ENTER(5563, "Dev%d chnId%d", DevId, ChnId);
    if (DevId < MI_SCL_DEV_MAX_NUM && g_stSclModRes.stDevRes[DevId].bCreate == TRUE && ChnId < MI_SCL_CHN_MAX_NUM
        && g_stSclModRes.stDevRes[DevId].pstChnRes[ChnId] != NULL && g_stSclModRes.stDevRes[DevId].pstChnRes[ChnId]->bCreate == TRUE)
    {
        MI_SCL_IMPL_DevRes_t *pstDevRes = &g_stSclModRes.stDevRes[DevId];
        MI_SCL_IMPL_ChnRes_t *pstChnRes = pstDevRes->pstChnRes[ChnId];

        MI_SCL_CHN_DOWN_WRITE(5570, pstChnRes);
        for (u8PortId = 0; u8PortId < MI_SCL_OUTPUT_PORT_MAX_NUM; u8PortId++)
        {
            MI_SCL_IMPL_OutputRes_t *pstPortRes = &pstChnRes->stOutputPortRes[u8PortId];

            if (pstPortRes->bEnable == TRUE)
            {
                DBG_WRN(5578, "Dev%d ChnId %d, portId %d, not disable \n", DevId, ChnId, u8PortId);
            }
        }
        _MI_SCL_IMPL_ChnDetachScl(pstChnRes);
        MI_SCL_EXEC_FUNC(5584, MHalVpeDestroySclInstance(pstChnRes->pSclCtx));
        CamOsMemCacheFree(&g_internalCachep, pstChnRes->pstSclOutBuffConfig);
        memset(pstChnRes, 0, sizeof(MI_SCL_IMPL_ChnRes_t));
        CamOsMemRelease(pstChnRes);
        pstDevRes->pstChnRes[ChnId] = NULL;
        CamOsRwsemUpWrite(MI_SCL_CHN_MUTEX(DevId, ChnId));
        DBG_EXIT(5595, "");
    }
    else
    {
        DBG_ERR(5600, "Invalid channel id: %d.\n", ChnId);
        return MI_ERR_SCL_INVALID_CHNID;
    }

    return s32Ret;
}

MI_S32 MI_SCL_IMPL_SetChnParam(MI_SCL_DEV DevId, MI_SCL_CHANNEL ChnId, MI_SCL_ChnParam_t *pstChnParam)
{
    MI_SCL_IMPL_ChnRes_t *pstChnRes = NULL;
    MI_S32 s32Ret = MI_SUCCESS;

    if (pstChnParam == NULL)
    {
        DBG_ERR(5611, "null pointer err\n");
        return MI_ERR_SCL_NULL_PTR;
    }
    DBG_ENTER(5613, "Dev%d, chn%d, rot %d \n", DevId, ChnId, pstChnParam->eRot);

    if (DevId >= MI_SCL_DEV_MAX_NUM || g_stSclModRes.stDevRes[DevId].bCreate != TRUE)
    {
        DBG_ERR(5617, "DevId %d, no create \n", DevId);
        return MI_ERR_SCL_NOT_SUPPORT;
    }
    if (ChnId >= MI_SCL_CHN_MAX_NUM || g_stSclModRes.stDevRes[DevId].pstChnRes[ChnId] == NULL
        || g_stSclModRes.stDevRes[DevId].pstChnRes[ChnId]->bCreate != TRUE)
    {
        DBG_ERR(5623, "dev %d chnid %d, have create \n", DevId, ChnId);
        return MI_ERR_SCL_NOT_SUPPORT;
    }

    pstChnRes = g_stSclModRes.stDevRes[DevId].pstChnRes[ChnId];
    MI_SCL_CHN_DOWN_WRITE(5629, pstChnRes);
    if (pstChnRes->bStart == TRUE)
    {
        DBG_ERR(5632, "dev%d, chn %d need stop channel first \n", DevId, ChnId);
        s32Ret = MI_ERR_SCL_NOT_SUPPORT;
        goto EXIT;
    }

    if (pstChnParam->eRot == E_MI_SYS_ROTATE_NONE)
    {
        if (DevId == 3 && pstChnRes->eSrcSelect != E_MI_SCL_SRC_FROM_RDMA1)
        {
            _MI_SCL_IMPL_ChnDetachScl(pstChnRes);
            pstChnRes->eSrcSelect = E_MI_SCL_SRC_FROM_RDMA1;
            pstChnRes->stOutputPortRes[0].eMhalDmaPortId = E_MHAL_SCL_OUTPUT_PORT5;
            _MI_SCL_IMPL_ChnAttachScl(pstChnRes, pstChnRes->eSrcSelect);
        }
        pstChnRes->stSclChnParam.eRot = pstChnParam->eRot;
    }
    else if (pstChnParam->eRot < E_MI_SYS_ROTATE_NUM)
    {
        if (pstChnRes->stOutputPortRes[0].stOrigOutPutParam.ePixelFormat == E_MI_SYS_PIXEL_FRAME_YUV_SEMIPLANAR_420_NV21
            || pstChnRes->stOutputPortRes[0].stOrigOutPutParam.ePixelFormat == E_MI_SYS_PIXEL_FRAME_YUV422_YVYU
            || pstChnRes->stOutputPortRes[0].stOrigOutPutParam.ePixelFormat == E_MI_SYS_PIXEL_FRAME_YUV422_VYUY)
        {
            DBG_ERR(5656, "Dev %d, chn%d set rot %d pixel %d, rot not support this pixel \n", DevId, ChnId, pstChnParam->eRot,
                    pstChnRes->stOutputPortRes[0].stOrigOutPutParam.ePixelFormat);
            s32Ret = MI_ERR_SCL_NOT_SUPPORT;
            goto EXIT;
        }
        if (DevId != 3)
        {
            DBG_ERR(5664, "Dev %d, not support rot \n", DevId);
            s32Ret = MI_ERR_SCL_NOT_SUPPORT;
            goto EXIT;
        }
        if (pstChnRes->eSrcSelect != E_MI_SCL_SRC_FROM_RDMA_ROT)
        {
            _MI_SCL_IMPL_ChnDetachScl(pstChnRes);
            pstChnRes->stOutputPortRes[0].eMhalDmaPortId = E_MHAL_SCL_OUTPUT_PORTROT;
            pstChnRes->eSrcSelect = E_MI_SCL_SRC_FROM_RDMA_ROT;
            _MI_SCL_IMPL_ChnAttachScl(pstChnRes, pstChnRes->eSrcSelect);
            pstChnRes->stOutputPortRes[0].stOrigOutPutParam.stSCLOutputSize.u16Width =
                ALIGN(pstChnRes->stOutputPortRes[0].stOrigOutPutParam.stSCLOutputSize.u16Width, 2);
            pstChnRes->stOutputPortRes[0].stOrigOutPutParam.stSCLOutputSize.u16Height =
                ALIGN(pstChnRes->stOutputPortRes[0].stOrigOutPutParam.stSCLOutputSize.u16Height, 2);
        }
        pstChnRes->stSclChnParam.eRot = pstChnParam->eRot;
    }
    else
    {
        DBG_ERR(5687, "chnId%d, set rot %d, invalid \n", pstChnRes->chnId, pstChnParam->eRot);
    }

EXIT:
    MI_SCL_CHN_UP_WRITE(5694, pstChnRes);

    return s32Ret;
}

MI_S32 MI_SCL_IMPL_GetChnParam(MI_SCL_DEV DevId, MI_SCL_CHANNEL ChnId, MI_SCL_ChnParam_t *pstChnParam)
{
    MI_SCL_IMPL_ChnRes_t *pstChnRes = NULL;
    MI_S32 s32Ret = MI_SUCCESS;

    if (pstChnParam == NULL)
    {
        DBG_ERR(5704, "null pointer err\n");
        return MI_ERR_SCL_NULL_PTR;
    }
    DBG_ENTER(5706, "Dev%d, chn%d\n", DevId, ChnId);

    if (DevId >= MI_SCL_DEV_MAX_NUM || g_stSclModRes.stDevRes[DevId].bCreate != TRUE)
    {
        DBG_ERR(5710, "DevId %d, no create \n", DevId);
        return MI_ERR_SCL_NOT_SUPPORT;
    }
    if (ChnId >= MI_SCL_CHN_MAX_NUM || g_stSclModRes.stDevRes[DevId].pstChnRes[ChnId] == NULL
        || g_stSclModRes.stDevRes[DevId].pstChnRes[ChnId]->bCreate != TRUE)
    {
        DBG_ERR(5716, "dev %d chnid %d, have create \n", DevId, ChnId);
        return MI_ERR_SCL_NOT_SUPPORT;
    }

    pstChnRes = g_stSclModRes.stDevRes[DevId].pstChnRes[ChnId];
    MI_SCL_CHN_DOWN_WRITE(5722, pstChnRes);
    pstChnParam->eRot = pstChnRes->stSclChnParam.eRot;
    MI_SCL_CHN_UP_WRITE(5724, pstChnRes);
    DBG_EXIT(5726, "get channel param rot %d \n", pstChnParam->eRot);

    return s32Ret;
}

MI_S32 MI_SCL_IMPL_SetInputPortCrop(MI_SCL_DEV DevId, MI_SCL_CHANNEL ChnId, MI_SYS_WindowRect_t *pstCropInfo)
{
    MI_SCL_IMPL_ChnRes_t *pstChnRes = NULL;
    MI_S32 s32Ret = MI_SUCCESS;

    if (pstCropInfo == NULL)
    {
        DBG_ERR(5735, "null pointer err\n");
        return MI_ERR_SCL_NULL_PTR;
    }
    DBG_ENTER(5736, "dev %d, chn %d, inputcrop(%d,%d,%d,%d) \n", DevId, ChnId, pstCropInfo->u16X, pstCropInfo->u16Y,
              pstCropInfo->u16Width, pstCropInfo->u16Height);

    if (DevId >= MI_SCL_DEV_MAX_NUM || g_stSclModRes.stDevRes[DevId].bCreate != TRUE)
    {
        DBG_ERR(5741, "DevId %d, no create \n", DevId);
        return MI_ERR_SCL_NOT_SUPPORT;
    }
    if (ChnId >= MI_SCL_CHN_MAX_NUM || g_stSclModRes.stDevRes[DevId].pstChnRes[ChnId] == NULL
        || g_stSclModRes.stDevRes[DevId].pstChnRes[ChnId]->bCreate != TRUE)
    {
        DBG_ERR(5747, "dev %d chnid %d, no create \n", DevId, ChnId);
        return MI_ERR_SCL_NOT_SUPPORT;
    }

    pstChnRes = g_stSclModRes.stDevRes[DevId].pstChnRes[ChnId];
    MI_SCL_CHN_DOWN_WRITE(5752, pstChnRes);
    if (pstChnRes->eSrcSelect == E_MI_SCL_SRC_FROM_ISP_REALTIME || pstChnRes->eSrcSelect == E_MI_SCL_SRC_FROM_YUV_REALTIME)
    {
        DBG_ERR(5757, "Dev%d, source %d, not support input crop \n", DevId, pstChnRes->eSrcSelect);
        s32Ret = MI_ERR_SCL_NOT_SUPPORT;
    }
    else if (pstCropInfo->u16Width == 0 || pstCropInfo->u16Height == 0)
    {
        DBG_INFO(5769, "Dev%d, chn%d, crop(%d,%d,%d,%d) \n", DevId, ChnId, pstCropInfo->u16X, pstCropInfo->u16Y, pstCropInfo->u16Width,
                 pstCropInfo->u16Height);
        pstChnRes->stInputPortRes[0].bSetInputCrop = FALSE;
    }
    else
    {
        pstChnRes->stInputPortRes[0].stOrgInputRect = *pstCropInfo;
        pstChnRes->stInputPortRes[0].bSetInputCrop = TRUE;
        DBG_EXIT(5776, "\n");
    }
    MI_SCL_CHN_UP_WRITE(5779, pstChnRes);

    return s32Ret;
}

MI_S32 MI_SCL_IMPL_GetInputPortCrop(MI_SCL_DEV DevId, MI_SCL_CHANNEL ChnId, MI_SYS_WindowRect_t *pstCropInfo)
{
    MI_SCL_IMPL_ChnRes_t *pstChnRes = NULL;

    if (pstCropInfo == NULL)
    {
        DBG_ERR(5788, "null pointer err\n");
        return MI_ERR_SCL_NULL_PTR;
    }
    DBG_ENTER(5789, "dev %d, chn %d\n", DevId, ChnId);

    if (DevId >= MI_SCL_DEV_MAX_NUM)
    {
        DBG_ERR(5793, "DevId %d, no support \n", DevId);
        return MI_ERR_SCL_NOT_SUPPORT;
    }
    if (ChnId >= MI_SCL_CHN_MAX_NUM)
    {
        DBG_ERR(5799, "dev %d chnid %d, no support \n", DevId, ChnId);
        return MI_ERR_SCL_NOT_SUPPORT;
    }

    pstChnRes = g_stSclModRes.stDevRes[DevId].pstChnRes[ChnId];
    if (pstChnRes == NULL || pstChnRes->bCreate != TRUE)
    {
        DBG_WRN(5805, "dev %d chnid %d, not created \n", DevId, ChnId);
    }
    else
    {
        MI_SCL_CHN_DOWN_WRITE(5811, pstChnRes);
        if (pstChnRes->stInputPortRes[0].stOrgInputRect.u16Width == 0 || pstChnRes->stInputPortRes[0].stOrgInputRect.u16Height == 0)
        {
            *pstCropInfo = pstChnRes->stInputPortRes[0].stInputRect;
        }
        else
        {
            *pstCropInfo = pstChnRes->stInputPortRes[0].stOrgInputRect;
        }
        MI_SCL_CHN_UP_WRITE(5823, pstChnRes);
    }
    DBG_EXIT(5826, "get inputcrop(%d,%d,%d,%d)\n", pstCropInfo->u16X, pstCropInfo->u16Y, pstCropInfo->u16Width, pstCropInfo->u16Height);

    return MI_SUCCESS;
}

MI_S32 MI_SCL_IMPL_StartChannel(MI_SCL_DEV DevId, MI_SCL_CHANNEL ChnId)
{
    MI_SCL_IMPL_ChnRes_t *pstChnRes = NULL;
    MI_SCL_IMPL_DevRes_t *pstDevRes = NULL;

    DBG_ENTER(5836, "dev %d, chn %d start\n", DevId, ChnId);
    if (DevId >= MI_SCL_DEV_MAX_NUM || g_stSclModRes.stDevRes[DevId].bCreate != TRUE)
    {
        DBG_ERR(5840, "DevId %d, no create \n", DevId);
        return MI_ERR_SCL_NOT_SUPPORT;
    }
    pstDevRes = &g_stSclModRes.stDevRes[DevId];
    if (ChnId >= MI_SCL_CHN_MAX_NUM || pstDevRes->pstChnRes[ChnId] == NULL || pstDevRes->pstChnRes[ChnId]->bCreate != TRUE)
    {
        DBG_ERR(5846, "dev %d chnid %d, no create \n", DevId, ChnId);
        return MI_ERR_SCL_NOT_SUPPORT;
    }

    pstChnRes = pstDevRes->pstChnRes[ChnId];
    MI_SCL_CHN_DOWN_WRITE(5852, pstChnRes);
    if (pstChnRes->bStart == FALSE)
    {
        pstChnRes->bStart = TRUE;
        MI_SYS_BUG_ON(5857, MI_SUCCESS != mi_sys_EnableInputPort(pstDevRes->hMiDev, ChnId, 0, 0));
        MI_SYS_BUG_ON(5858, MI_SUCCESS != mi_sys_EnableChannel(pstDevRes->hMiDev, ChnId));
        mi_sys_SetInputPortSidebandMsg(pstDevRes->hMiDev, ChnId, 0, 0, MI_SCL_SIDEBAND_MSG_ENQUEUE(FALSE));
    }
    else
    {
        DBG_WRN(5862, "Dev %d, chn %d have start \n", DevId, ChnId);
    }
    MI_SCL_CHN_UP_WRITE(5865, pstChnRes);
    DBG_EXIT(5867, "\n");

    return MI_SUCCESS;
}

MI_S32 MI_SCL_IMPL_StopChannel(MI_SCL_DEV DevId, MI_SCL_CHANNEL ChnId)
{
    MI_SCL_IMPL_ChnRes_t *pstChnRes = NULL;
    MI_SCL_IMPL_DevRes_t *pstDevRes = NULL;
    MI_U16 u16RetryCnt = 50;

    DBG_ENTER(5879, "dev %d, chn %d stop\n", DevId, ChnId);
    if (DevId >= MI_SCL_DEV_MAX_NUM || g_stSclModRes.stDevRes[DevId].bCreate != TRUE)
    {
        DBG_ERR(5883, "DevId %d, no create \n", DevId);
        return MI_ERR_SCL_NOT_SUPPORT;
    }
    pstDevRes = &g_stSclModRes.stDevRes[DevId];
    if (ChnId >= MI_SCL_CHN_MAX_NUM || pstDevRes->pstChnRes[ChnId] == NULL || pstDevRes->pstChnRes[ChnId]->bCreate != TRUE)
    {
        DBG_ERR(5889, "dev %d chnid %d, no create \n", DevId, ChnId);
        return MI_ERR_SCL_NOT_SUPPORT;
    }

    pstChnRes = pstDevRes->pstChnRes[ChnId];
    if (pstChnRes->bStart == TRUE)
    {
        MI_SCL_CHN_DOWN_WRITE(5898, pstChnRes);
        pstChnRes->bStart = FALSE;
        MI_SCL_CHN_UP_WRITE(5902, pstChnRes);

        if (MI_SUCCESS != mi_sys_BlockingDisableInputPort(pstDevRes->hMiDev, ChnId, 0, 0, 1000))
        {
            DBG_WRN(5900, "dev%d, chn%d, input buffers still in use after 1s\n", DevId, ChnId);
            MI_SYS_BUG_ON(5900, MI_SUCCESS != mi_sys_DisableInputPort(pstDevRes->hMiDev, ChnId, 0, 0));
        }
        MI_SYS_BUG_ON(5901, MI_SUCCESS != mi_sys_DisableChannel(pstDevRes->hMiDev, ChnId));
        mi_sys_SetInputPortSidebandMsg(pstDevRes->hMiDev, ChnId, 0, 0, MI_SCL_SIDEBAND_MSG_ENQUEUE(FALSE));
        while (CamOsAtomicRead(&pstChnRes->stAtomTask) != 0)
        {
            u16RetryCnt--;
            if (u16RetryCnt == 0)
            {
                DBG_WRN(5913, "dev%d, chn%d, try 1s, atom %d not ==0\n", DevId, ChnId, CamOsAtomicRead(&pstChnRes->stAtomTask));
                break;
            }
            CamOsMsSleep(20);
        }
    }
    else
    {
        DBG_WRN(5921, "Dev %d, chn %d have stop \n", DevId, ChnId);
    }
    DBG_EXIT(5924, "\n");

    return MI_SUCCESS;
}
MI_S32 MI_SCL_IMPL_SetOutputPortParam(MI_SCL_DEV DevId, MI_SCL_CHANNEL ChnId, MI_SCL_PORT portId, MI_SCL_OutPortParam_t *pstOutPortParam)
{
    MI_SCL_IMPL_ChnRes_t *pstChnRes = NULL;
    MI_SCL_IMPL_OutputRes_t *pstPortRes = NULL;
    MI_S32 s32Ret = MI_SUCCESS;

    if (pstOutPortParam == NULL)
    {
        DBG_ERR(5935, "null pointer err\n");
        return MI_ERR_SCL_NULL_PTR;
    }
    DBG_ENTER(5936, "dev %d, chn %d, port%d, croprect(%d,%d,%d,%d), dest(%dx%d), pixel %d, mirror/flip(%d,%d)\n", DevId, ChnId, portId,
              pstOutPortParam->stSCLOutCropRect.u16X, pstOutPortParam->stSCLOutCropRect.u16Y,
              pstOutPortParam->stSCLOutCropRect.u16Width, pstOutPortParam->stSCLOutCropRect.u16Height,
              pstOutPortParam->stSCLOutputSize.u16Width, pstOutPortParam->stSCLOutputSize.u16Height,
              pstOutPortParam->ePixelFormat, pstOutPortParam->bMirror, pstOutPortParam->bFlip);

    if (DevId >= MI_SCL_DEV_MAX_NUM || g_stSclModRes.stDevRes[DevId].bCreate != TRUE)
    {
        DBG_ERR(5944, "DevId %d, no create \n", DevId);
        return MI_ERR_SCL_NOT_SUPPORT;
    }
    if (ChnId >= MI_SCL_CHN_MAX_NUM || g_stSclModRes.stDevRes[DevId].pstChnRes[ChnId] == NULL
        || g_stSclModRes.stDevRes[DevId].pstChnRes[ChnId]->bCreate != TRUE)
    {
        DBG_ERR(5950, "dev %d chnid %d, no create \n", DevId, ChnId);
        return MI_ERR_SCL_NOT_SUPPORT;
    }
    pstChnRes = g_stSclModRes.stDevRes[DevId].pstChnRes[ChnId];
    if (portId >= MI_SCL_OUTPUT_PORT_MAX_NUM)
    {
        DBG_ERR(5956, "dev %d chnid %d, port %d no support \n", DevId, ChnId, portId);
        return MI_ERR_SCL_NOT_SUPPORT;
    }
    if (pstOutPortParam->stSCLOutputSize.u16Width == 0 || pstOutPortParam->stSCLOutputSize.u16Height == 0)
    {
        DBG_ERR(5962, "dev %d chnid %d, port %d dest w/h(%d,%d) \n", DevId, ChnId, portId,
                pstOutPortParam->stSCLOutputSize.u16Width, pstOutPortParam->stSCLOutputSize.u16Height);
        return MI_ERR_SCL_ILLEGAL_PARAM;
    }
    if (pstOutPortParam->bMirror > TRUE || pstOutPortParam->bFlip > TRUE)
    {
        DBG_ERR(5965, "mirror flip param invaild, mirror %d flip %d \n", pstOutPortParam->bMirror, pstOutPortParam->bFlip);
        return MI_ERR_SCL_ILLEGAL_PARAM;
    }

    if (pstOutPortParam->ePixelFormat != E_MI_SYS_PIXEL_FRAME_YUV422_YUYV
        && pstOutPortParam->ePixelFormat != E_MI_SYS_PIXEL_FRAME_ARGB8888
        && pstOutPortParam->ePixelFormat != E_MI_SYS_PIXEL_FRAME_ABGR8888
        && pstOutPortParam->ePixelFormat != E_MI_SYS_PIXEL_FRAME_BGRA8888
        && pstOutPortParam->ePixelFormat != E_MI_SYS_PIXEL_FRAME_YUV_SEMIPLANAR_422
        && pstOutPortParam->ePixelFormat != E_MI_SYS_PIXEL_FRAME_YUV_SEMIPLANAR_420
        && pstOutPortParam->ePixelFormat != E_MI_SYS_PIXEL_FRAME_YUV_SEMIPLANAR_420_NV21
        && pstOutPortParam->ePixelFormat != E_MI_SYS_PIXEL_FRAME_YUV422_UYVY
        && pstOutPortParam->ePixelFormat != E_MI_SYS_PIXEL_FRAME_YUV422_YVYU
        && pstOutPortParam->ePixelFormat != E_MI_SYS_PIXEL_FRAME_YUV422_VYUY
        && pstOutPortParam->ePixelFormat != E_MI_SYS_PIXEL_FRAME_YUV422_PLANAR
        && pstOutPortParam->ePixelFormat != E_MI_SYS_PIXEL_FRAME_YUV420_PLANAR)
    {
        DBG_ERR(5969, "dev %d chnid %d ,not support pixel format %d \n", DevId, ChnId, portId, pstOutPortParam->ePixelFormat);
        return MI_ERR_SCL_NOT_SUPPORT;
    }

    MI_SCL_CHN_DOWN_WRITE(5974, pstChnRes);
    pstPortRes = &g_stSclModRes.stDevRes[DevId].pstChnRes[ChnId]->stOutputPortRes[portId];
    if (pstChnRes->eSrcSelect == E_MI_SCL_SRC_FROM_RDMA_ROT && (pstOutPortParam->bMirror == TRUE || pstOutPortParam->bFlip == TRUE))
    {
        DBG_ERR(5980, "dev %d chnid %d,only support rotation,Mirror %d,Flip %d\n", DevId, ChnId, pstOutPortParam->bMirror,
                pstOutPortParam->bFlip);
        s32Ret = MI_ERR_SCL_NOT_SUPPORT;
        goto EXIT;
    }
    if (pstPortRes->u8SclId >= MI_SCL_HWSCL_MAX_NUM)
    {
        DBG_ERR(5987, "dev %d chnid %d, port %d bind sclid %d max err \n", DevId, ChnId, portId, pstPortRes->u8SclId);
        s32Ret = MI_ERR_SCL_ILLEGAL_PARAM;
        goto EXIT;
    }
    pstPortRes->stOrigOutPutParam = *pstOutPortParam;
    if (pstOutPortParam->stSCLOutCropRect.u16Width != 0 && pstOutPortParam->stSCLOutCropRect.u16Height != 0)
    {
        pstPortRes->stOrigOutPutParam.stSCLOutCropRect = pstOutPortParam->stSCLOutCropRect;
        pstPortRes->bUserSetOutPortCrop = TRUE;
    }
    else
    {
        pstPortRes->bUserSetOutPortCrop = FALSE;
    }
    pstPortRes->OutputPortId = portId;
    pstPortRes->stOrigOutPutParam.stSCLOutputSize.u16Width = ALIGN(pstPortRes->stOrigOutPutParam.stSCLOutputSize.u16Width, 2);
    pstPortRes->stOrigOutPutParam.stSCLOutputSize.u16Height = ALIGN(pstPortRes->stOrigOutPutParam.stSCLOutputSize.u16Height, 2);
    DBG_EXIT(6010, "\n");
EXIT:
    MI_SCL_CHN_UP_WRITE(6013, pstChnRes);
    return s32Ret;
}

MI_S32 MI_SCL_IMPL_GetOutputPortParam(MI_SCL_DEV DevId, MI_SCL_CHANNEL ChnId, MI_SCL_PORT PortId, MI_SCL_OutPortParam_t *pstOutPortParam)
{
    MI_SCL_IMPL_ChnRes_t *pstChnRes = NULL;
    MI_SCL_IMPL_OutputRes_t *pstPortRes = NULL;

    if (pstOutPortParam == NULL)
    {
        DBG_ERR(6023, "null pointer err\n");
        return MI_ERR_SCL_NULL_PTR;
    }
    DBG_ENTER(6024, "dev %d, chn %d, port%d\n", DevId, ChnId, PortId);

    if (DevId >= MI_SCL_DEV_MAX_NUM || g_stSclModRes.stDevRes[DevId].bCreate != TRUE)
    {
        DBG_ERR(6028, "DevId %d, no create \n", DevId);
        return MI_ERR_SCL_NOT_SUPPORT;
    }
    if (ChnId >= MI_SCL_CHN_MAX_NUM || g_stSclModRes.stDevRes[DevId].pstChnRes[ChnId] == NULL
        || g_stSclModRes.stDevRes[DevId].pstChnRes[ChnId]->bCreate != TRUE)
    {
        DBG_ERR(6034, "dev %d chnid %d, no create \n", DevId, ChnId);
        return MI_ERR_SCL_NOT_SUPPORT;
    }
    pstChnRes = g_stSclModRes.stDevRes[DevId].pstChnRes[ChnId];
    if (PortId >= MI_SCL_OUTPUT_PORT_MAX_NUM)
    {
        DBG_ERR(6040, "dev %d chnid %d, port %d no support \n", DevId, ChnId);
        return MI_ERR_SCL_NOT_SUPPORT;
    }

    MI_SCL_CHN_DOWN_WRITE(6045, pstChnRes);
    pstPortRes = &g_stSclModRes.stDevRes[DevId].pstChnRes[ChnId]->stOutputPortRes[PortId];
    *pstOutPortParam = pstPortRes->stOrigOutPutParam;
    MI_SCL_CHN_UP_WRITE(6049, pstChnRes);

    DBG_EXIT(6051, "getoutput param croprect(%d,%d,%d,%d), dest(%dx%d), pixel %d, mirror/flip(%d,%d)\n\n",
             pstOutPortParam->stSCLOutCropRect.u16X, pstOutPortParam->stSCLOutCropRect.u16Y,
             pstOutPortParam->stSCLOutCropRect.u16Width, pstOutPortParam->stSCLOutCropRect.u16Height,
             pstOutPortParam->stSCLOutputSize.u16Width, pstOutPortParam->stSCLOutputSize.u16Height,
             pstOutPortParam->ePixelFormat, pstOutPortParam->bMirror, pstOutPortParam->bFlip);
    return MI_SUCCESS;
}

MI_S32 MI_SCL_IMPL_EnableOutputPort(MI_SCL_DEV DevId, MI_SCL_CHANNEL ChnId, MI_SCL_PORT PortId)
{
    MI_SCL_IMPL_DevRes_t *pstDevRes = NULL;
    MI_SCL_IMPL_ChnRes_t *pstChnRes = NULL;
    MI_SCL_IMPL_OutputRes_t *pstPortRes = NULL;
    MI_SYS_FrameBufExtraConfig_t stPortExtAlignCfg;
    MI_S32 s32Ret = MI_SUCCESS;
    MI_U16 u16StrideAlign = 0;

    memset(&stPortExtAlignCfg, 0, sizeof(stPortExtAlignCfg));
    DBG_ENTER(6070, "dev %d, chn %d, port%d Enable\n", DevId, ChnId, PortId);

    if (DevId >= MI_SCL_DEV_MAX_NUM || g_stSclModRes.stDevRes[DevId].bCreate != TRUE)
    {
        DBG_ERR(6074, "DevId %d, no create \n", DevId);
        return MI_ERR_SCL_NOT_SUPPORT;
    }
    if (ChnId >= MI_SCL_CHN_MAX_NUM || g_stSclModRes.stDevRes[DevId].pstChnRes[ChnId] == NULL
        || g_stSclModRes.stDevRes[DevId].pstChnRes[ChnId]->bCreate != TRUE)
    {
        DBG_ERR(6080, "dev %d chnid %d, no create \n", DevId, ChnId);
        return MI_ERR_SCL_NOT_SUPPORT;
    }
    pstDevRes = &g_stSclModRes.stDevRes[DevId];
    pstChnRes = pstDevRes->pstChnRes[ChnId];
    if (PortId >= MI_SCL_OUTPUT_PORT_MAX_NUM)
    {
        DBG_ERR(6086, "dev %d chnid %d, port %d no support \n", DevId, ChnId);
        return MI_ERR_SCL_NOT_SUPPORT;
    }

    MI_SCL_CHN_DOWN_WRITE(6092, pstChnRes);
    pstPortRes = &pstDevRes->pstChnRes[ChnId]->stOutputPortRes[PortId];
    if (pstPortRes->eMhalDmaPortId >= E_MHAL_SCL_PORT_MAX)
    {
        DBG_ERR(6097, "Dev %d, chn %d, port %d,DmaPortId %d, Dev HwSclId %d, not scl for port Use \n", DevId, ChnId, PortId,
                pstPortRes->eMhalDmaPortId, pstDevRes->stSclDevAttr.u32NeedUseHWOutPortMask);
        s32Ret = MI_ERR_SCL_INVALID_PORTID;
        goto EXIT;
    }
    if (pstPortRes->bEnable == FALSE)
    {
        MI_SYS_BUG_ON(6105, MI_SUCCESS != mi_sys_EnableOutputPort(pstDevRes->hMiDev, ChnId, 0, PortId));
        if (pstPortRes->stOrigOutPutParam.ePixelFormat == E_MI_SYS_PIXEL_FRAME_YUV422_PLANAR
            || pstPortRes->stOrigOutPutParam.ePixelFormat == E_MI_SYS_PIXEL_FRAME_YUV420_PLANAR)
        {
            u16StrideAlign = 32;
        }
        else
        {
            u16StrideAlign = 16;
        }
        stPortExtAlignCfg.u16BufHAlignment = u16StrideAlign;
        stPortExtAlignCfg.u16BufVAlignment = 2;
        stPortExtAlignCfg.u16BufChromaAlignment = 1;
        stPortExtAlignCfg.bClearPadding = FALSE;
        mi_sys_SetOutputPortBufExtConf(pstDevRes->hMiDev, ChnId, 0, PortId, &stPortExtAlignCfg);
        pstPortRes->OutputPortId = PortId;
        pstPortRes->bEnable = TRUE;
        if (pstPortRes->u8SclId < MI_SCL_HWSCL_MAX_NUM)
        {
            if (pstPortRes->stBindSetting.u32BindMode == E_MI_SYS_BIND_TYPE_REALTIME)
            {
                MI_U32 u32SramSize = 0;

                MI_SCL_IMPL_GetSclSramSize(pstPortRes->stOrigOutPutParam.ePixelFormat,
                                           pstPortRes->stOrigOutPutParam.stSCLOutputSize.u16Width, &u32SramSize);
                if (u32SramSize > pstDevRes->u32MaxSclSramSize[pstPortRes->u8SclId])
                {
                    pstDevRes->u32MaxSclSramSize[pstPortRes->u8SclId] = u32SramSize;
                }
            }
        }
        else
        {
            DBG_ERR(6119, "Dev %d, chn %d, port %d, sclid %d err \n", DevId, ChnId, PortId, pstPortRes->u8SclId);
        }
    }
    else
    {
        DBG_WRN(6138, "Dev %d, chnId %d, port %d, have enable \n", DevId, ChnId, PortId);
    }
    DBG_EXIT(6141, "\n");
EXIT:
    MI_SCL_CHN_UP_WRITE(6144, pstChnRes);
    return s32Ret;
}

MI_S32 MI_SCL_IMPL_DisableOutputPort(MI_SCL_DEV DevId, MI_SCL_CHANNEL ChnId, MI_SCL_PORT PortId)
{
    MI_SCL_IMPL_DevRes_t *pstDevRes = NULL;
    MI_SCL_IMPL_ChnRes_t *pstChnRes = NULL;
    MI_SCL_IMPL_OutputRes_t *pstPortRes = NULL;

    DBG_ENTER(6154, "dev %d, chn %d, port%d Disable\n", DevId, ChnId, PortId);

    if (DevId >= MI_SCL_DEV_MAX_NUM || g_stSclModRes.stDevRes[DevId].bCreate != TRUE)
    {
        DBG_ERR(6158, "DevId %d, no create \n", DevId);
        return MI_ERR_SCL_NOT_SUPPORT;
    }
    if (ChnId >= MI_SCL_CHN_MAX_NUM || g_stSclModRes.stDevRes[DevId].pstChnRes[ChnId] == NULL
        || g_stSclModRes.stDevRes[DevId].pstChnRes[ChnId]->bCreate != TRUE)
    {
        DBG_ERR(6164, "dev %d chnid %d, no create \n", DevId, ChnId);
        return MI_ERR_SCL_NOT_SUPPORT;
    }
    pstDevRes = &g_stSclModRes.stDevRes[DevId];
    pstChnRes = pstDevRes->pstChnRes[ChnId];
    if (PortId >= MI_SCL_OUTPUT_PORT_MAX_NUM)
    {
        DBG_ERR(6170, "dev %d chnid %d, port %d no support \n", DevId, ChnId);
        return MI_ERR_SCL_NOT_SUPPORT;
    }

    MI_SCL_CHN_DOWN_WRITE(6176, pstChnRes);
    pstPortRes = &pstDevRes->pstChnRes[ChnId]->stOutputPortRes[PortId];
    if (pstPortRes->bEnable == TRUE)
    {
        pstPortRes->bEnable = FALSE;
        if (pstPortRes->stBindSetting.u32BindMode == E_MI_SYS_BIND_TYPE_REALTIME)
        {
            MI_U32 u32SramSize = 0;

            MI_SCL_IMPL_GetSclSramSize(pstPortRes->stOrigOutPutParam.ePixelFormat,
                                       pstPortRes->stOrigOutPutParam.stSCLOutputSize.u16Width, &u32SramSize);
            if (pstDevRes->u32MaxSclSramSize[pstPortRes->u8SclId] == u32SramSize)
            {
                pstDevRes->u32MaxSclSramSize[pstPortRes->u8SclId] = 0;
                MI_SCL_IMPL_FindSclJpegSramMaxSize(DevId, PortId);
            }
        }
        MI_SCL_CHN_UP_WRITE(6204, pstChnRes);

        if (MI_SUCCESS != mi_sys_BlockingDisableOutputPort(pstDevRes->hMiDev, ChnId, 0, PortId, 1000))
        {
            DBG_WRN(6181, "dev%d, chn%d, port%d, output buffers still in use after 1s\n", DevId, ChnId, PortId);
            MI_SYS_BUG_ON(6181, MI_SUCCESS != mi_sys_DisableOutputPort(pstDevRes->hMiDev, ChnId, 0, PortId));
        }
    }
    else
    {
        MI_SCL_CHN_UP_WRITE(6204, pstChnRes);
        DBG_WRN(6199, "Dev %d, chnId %d, port %d, have disable \n", DevId, ChnId, PortId);
    }
    DBG_EXIT(6202, "\n");
    return MI_SUCCESS;
}

static MI_S32 _MI_SCL_IMPL_DoStretchBuf(MI_SYS_DirectBufTask_t *pstDirectBuffTask, MI_SCL_DirectBuf_t *pstSrcBuf, MI_SYS_WindowRect_t *pstSrcCrop, MI_SCL_DirectBuf_t *pstDstBuf, MI_SCL_FilterType_e eFilterType)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_SCL_IMPL_DevRes_t *pstDevRes = &g_stSclModRes.stDevRes[3];
    MI_SCL_IMPL_OutputRes_t *pstOutputPortRes = &g_stSclModRes.stDevRes[3].pstChnRes[32]->stOutputPortRes[0];
    MI_SCL_OutPortParam_t stOutputParam;
    MI_SYS_WindowRect_t stInputCropWin;
    MI_U32 u32BufferWidth = 0;
    MI_U16 u16SrcBufferAlign = 0;
    MI_U16 u16DestBufferAlign = 0;
    MI_U16 u16SrcWidthAlign = 0;

    memset(&stOutputParam, 0, sizeof(stOutputParam));
    memset(&stInputCropWin, 0, sizeof(stInputCropWin));

    if (pstSrcBuf == NULL)
    {
        DBG_ERR(6227, "null pointer err\n");
        return MI_ERR_SCL_NULL_PTR;
    }
    if (pstSrcCrop == NULL)
    {
        DBG_ERR(6228, "null pointer err\n");
        return MI_ERR_SCL_NULL_PTR;
    }
    if (pstDstBuf == NULL)
    {
        DBG_ERR(6229, "null pointer err\n");
        return MI_ERR_SCL_NULL_PTR;
    }
    DBG_ENTER(6231,
              "src buffer wxh %dx%d, pixel %d, addr 0x%llx,size %d,stride %d, crop(%d,%d,%d,%d), dest buffer wxh %dx%d, pixel %d, addr 0x%llx,size %d, stride %d, filter %d\n",
              pstSrcBuf->u32Width, pstSrcBuf->u32Height, pstSrcBuf->ePixelFormat, pstSrcBuf->phyAddr[0], pstSrcBuf->u32BuffSize,
              pstSrcBuf->u32Stride[0], pstSrcCrop->u16X, pstSrcCrop->u16Y, pstSrcCrop->u16Width, pstSrcCrop->u16Height,
              pstDstBuf->u32Width, pstDstBuf->u32Height, pstDstBuf->ePixelFormat, pstDstBuf->phyAddr[0], pstDstBuf->u32BuffSize,
              pstDstBuf->u32Stride[0], eFilterType);

    if (pstSrcBuf->phyAddr[0] == 0 || pstDstBuf->phyAddr[0] == 0 || pstSrcBuf->u32BuffSize == 0 || pstDstBuf->u32BuffSize == 0
        || pstSrcBuf->u32Stride[0] == 0 || pstDstBuf->u32Stride[0] == 0)
    {
        DBG_ERR(6243, "srcBuf addr %llx size %d stride %d, destBuff addr %llx size %d stride %d invalid \n", pstSrcBuf->phyAddr[0],
                pstSrcBuf->u32BuffSize, pstSrcBuf->u32Stride[0], pstDstBuf->phyAddr[0], pstDstBuf->u32BuffSize, pstDstBuf->u32Stride[0]);
        return MI_ERR_SCL_ILLEGAL_PARAM;
    }

    if (pstDevRes->bCreate != TRUE)
    {
        DBG_ERR(6251, "need use Device3, need first create \n");
        return MI_ERR_SCL_INVALID_DEVID;
    }

    if (pstSrcBuf->ePixelFormat == E_MI_SYS_PIXEL_FRAME_YUV422_PLANAR || pstSrcBuf->ePixelFormat == E_MI_SYS_PIXEL_FRAME_YUV420_PLANAR)
    {
        u16SrcBufferAlign = 32;
    }
    else
    {
        u16SrcBufferAlign = 16;
    }
    if (pstDstBuf->ePixelFormat == E_MI_SYS_PIXEL_FRAME_YUV422_PLANAR || pstDstBuf->ePixelFormat == E_MI_SYS_PIXEL_FRAME_YUV420_PLANAR)
    {
        u16DestBufferAlign = 32;
    }
    else
    {
        u16DestBufferAlign = 16;
    }

    switch (pstSrcBuf->ePixelFormat)
    {
        case E_MI_SYS_PIXEL_FRAME_YUV422_YUYV:
        case E_MI_SYS_PIXEL_FRAME_YUV422_UYVY:
        case E_MI_SYS_PIXEL_FRAME_YUV422_YVYU:
        case E_MI_SYS_PIXEL_FRAME_YUV422_VYUY:
            u16SrcWidthAlign = 8;
            break;
        case E_MI_SYS_PIXEL_FRAME_ARGB8888:
        case E_MI_SYS_PIXEL_FRAME_ABGR8888:
        case E_MI_SYS_PIXEL_FRAME_BGRA8888:
            u16SrcWidthAlign = 4;
            break;
        case E_MI_SYS_PIXEL_FRAME_YUV_SEMIPLANAR_422:
        case E_MI_SYS_PIXEL_FRAME_YUV_SEMIPLANAR_420:
        case E_MI_SYS_PIXEL_FRAME_YUV_SEMIPLANAR_420_NV21:
            u16SrcWidthAlign = 16;
            break;
        case E_MI_SYS_PIXEL_FRAME_YUV422_PLANAR:
        case E_MI_SYS_PIXEL_FRAME_YUV420_PLANAR:
            u16SrcWidthAlign = 32;
            break;
        default:
            DBG_ERR(6257, "pixel %d unsupported\n", pstSrcBuf->ePixelFormat);
            u16SrcWidthAlign = 1;
            break;
    }

    if (pstSrcBuf->u32Width % u16SrcWidthAlign != 0 || pstDstBuf->u32Width % 8 != 0 || pstSrcBuf->u32Height % 2 != 0
        || pstDstBuf->u32Height % 2 != 0 || pstSrcBuf->u32Stride[0] % u16SrcBufferAlign != 0
        || pstDstBuf->u32Stride[0] % u16DestBufferAlign != 0)
    {
        DBG_ERR(6263, "SrcBuf stride %d, DstBuf stride %d, need align %d,%d, src width %d, dest width %d, need align %d,%d \n",
                pstSrcBuf->u32Stride[0], pstDstBuf->u32Stride[0], u16SrcBufferAlign, u16DestBufferAlign, pstSrcBuf->u32Width,
                pstDstBuf->u32Width, u16SrcWidthAlign, 8);
        return MI_ERR_SCL_ILLEGAL_PARAM;
    }

    _MI_SCL_IMPL_TransStrideToWidth(pstSrcBuf->u32Stride[0], pstSrcBuf->ePixelFormat, &u32BufferWidth);
    if (u32BufferWidth == 0)
    {
        DBG_ERR(6273, "buffer stride %d, pixel %d, get buff width %d err \n", pstSrcBuf->u32Stride[0], pstSrcBuf->ePixelFormat,
                u32BufferWidth);
        return MI_ERR_SCL_ILLEGAL_PARAM;
    }

    if (pstSrcCrop->u16Width == 0 || pstSrcCrop->u16Height == 0)
    {
        stInputCropWin.u16X = 0;
        stInputCropWin.u16Y = 0;
        stInputCropWin.u16Width = pstSrcBuf->u32Width;
        stInputCropWin.u16Height = pstSrcBuf->u32Height;
    }
    else
    {
        stInputCropWin.u16X = pstSrcCrop->u16X;
        stInputCropWin.u16Y = pstSrcCrop->u16Y;
        stInputCropWin.u16Width = pstSrcCrop->u16Width;
        stInputCropWin.u16Height = pstSrcCrop->u16Height;
    }
    s32Ret = MI_SCL_IMPL_SetInputPortCrop(3, 32, &stInputCropWin);
    if (s32Ret != MI_SUCCESS)
    {
        return MI_ERR_SCL_ILLEGAL_PARAM;
    }

    stOutputParam.stSCLOutputSize.u16Width = pstDstBuf->u32Width;
    stOutputParam.stSCLOutputSize.u16Height = pstDstBuf->u32Height;
    stOutputParam.ePixelFormat = pstDstBuf->ePixelFormat;
    s32Ret = MI_SCL_IMPL_SetOutputPortParam(3, 32, 0, &stOutputParam);
    if (s32Ret != MI_SUCCESS)
    {
        return MI_ERR_SCL_ILLEGAL_PARAM;
    }

    pstDirectBuffTask->miSysDrvHandle = pstDevRes->hMiDev;
    pstDirectBuffTask->u32PassId = 0;
    pstDirectBuffTask->u32ChnId = 32;
    pstDirectBuffTask->u32InputPortCnt = 1;
    pstDirectBuffTask->u32OutputPortCnt = 1;

    pstDirectBuffTask->stInputPortBufConf[0].eBufType = E_MI_SYS_BUFDATA_FRAME;
    pstDirectBuffTask->stInputPortBufConf[0].bDirectBuf = TRUE;
    pstDirectBuffTask->stInputPortBufConf[0].stFrameMetaCfg.phyAddr[0] = pstSrcBuf->phyAddr[0];
    pstDirectBuffTask->stInputPortBufConf[0].stFrameMetaCfg.phyAddr[1] = pstSrcBuf->phyAddr[1];
    pstDirectBuffTask->stInputPortBufConf[0].stFrameMetaCfg.u32BufSize = pstSrcBuf->u32BuffSize;
    pstDirectBuffTask->stInputPortBufConf[0].stFrameMetaCfg.u16Width = u32BufferWidth;
    pstDirectBuffTask->stInputPortBufConf[0].stFrameMetaCfg.u16Height = pstSrcBuf->u32Height;
    pstDirectBuffTask->stInputPortBufConf[0].stFrameMetaCfg.eFormat = pstSrcBuf->ePixelFormat;
    pstDirectBuffTask->stInputPortBufConf[0].stFrameMetaCfg.eFrameScanMode = E_MI_SYS_FRAME_SCAN_MODE_PROGRESSIVE;
    pstDirectBuffTask->stInputPortBufConf[0].stFrameMetaCfg.eCompressMode = E_MI_SYS_COMPRESS_MODE_NONE;
    pstDirectBuffTask->stInputPortBufConf[0].stFrameMetaCfg.u32Stride[0] = pstSrcBuf->u32Stride[0];
    pstDirectBuffTask->stInputPortBufConf[0].stFrameMetaCfg.u32Stride[1] = pstSrcBuf->u32Stride[1];

    pstDirectBuffTask->stOutputPortBufConf[0].eBufType = E_MI_SYS_BUFDATA_FRAME;
    pstDirectBuffTask->stOutputPortBufConf[0].bDirectBuf = TRUE;
    pstDirectBuffTask->stOutputPortBufConf[0].stFrameMetaCfg.phyAddr[0] = pstDstBuf->phyAddr[0];
    pstDirectBuffTask->stOutputPortBufConf[0].stFrameMetaCfg.phyAddr[1] = pstDstBuf->phyAddr[1];
    pstDirectBuffTask->stOutputPortBufConf[0].stFrameMetaCfg.u32BufSize = pstDstBuf->u32BuffSize;
    pstDirectBuffTask->stOutputPortBufConf[0].stFrameMetaCfg.u16Width = pstDstBuf->u32Width;
    pstDirectBuffTask->stOutputPortBufConf[0].stFrameMetaCfg.u16Height = pstDstBuf->u32Height;
    pstDirectBuffTask->stOutputPortBufConf[0].stFrameMetaCfg.eFormat = pstDstBuf->ePixelFormat;
    pstDirectBuffTask->stOutputPortBufConf[0].stFrameMetaCfg.eFrameScanMode = E_MI_SYS_FRAME_SCAN_MODE_PROGRESSIVE;
    pstDirectBuffTask->stOutputPortBufConf[0].stFrameMetaCfg.eCompressMode = E_MI_SYS_COMPRESS_MODE_NONE;
    pstDirectBuffTask->stOutputPortBufConf[0].stFrameMetaCfg.u32Stride[0] = pstDstBuf->u32Stride[0];
    pstDirectBuffTask->stOutputPortBufConf[0].stFrameMetaCfg.u32Stride[1] = pstDstBuf->u32Stride[1];

    DBG_KMSG(6343, "mi_sys_DoDirectBufTask\n");
    s32Ret = mi_sys_DoDirectBufTask(pstDirectBuffTask, -1);
    pstDstBuf->u32Stride[0] = pstOutputPortRes->u32OutputBuffStride[0];
    pstDstBuf->u32Stride[1] = pstOutputPortRes->u32OutputBuffStride[1];
    DBG_EXIT(6349, "dest buffer stride %d, %d\n", pstDstBuf->u32Stride[0], pstDstBuf->u32Stride[1]);

    return s32Ret;
}

MI_S32 MI_SCL_IMPL_StretchBuf(MI_SCL_DirectBuf_t *pstSrcBuf, MI_SYS_WindowRect_t *pstSrcCrop, MI_SCL_DirectBuf_t *pstDstBuf, MI_SCL_FilterType_e eFilterType)
{
    MI_S32 s32Ret;
    MI_SYS_DirectBufTask_t *pstDirectBuffTask = CamOsMemAlloc(sizeof(MI_SYS_DirectBufTask_t));

    if (pstDirectBuffTask == NULL)
    {
        DBG_ERR(6235, "no memory for the direct buffer task\n");
        return MI_ERR_SCL_NOMEM;
    }
    memset(pstDirectBuffTask, 0, sizeof(MI_SYS_DirectBufTask_t));
    s32Ret = _MI_SCL_IMPL_DoStretchBuf(pstDirectBuffTask, pstSrcBuf, pstSrcCrop, pstDstBuf, eFilterType);
    CamOsMemRelease(pstDirectBuffTask);

    return s32Ret;
}

static MI_S32 _MI_SCL_IMPL_DoStretchBufByVdec(MI_SYS_DirectBufTask_t *pstDirectBuffTask, mi_scl_DirectBuff_t *pstSrcBuf, MI_SYS_WindowRect_t *pstSrcCrop, mi_scl_DirectBuff_t *pstDstBuf, MI_SCL_StretchBuffCB_FUNC pfnCBFunction)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_SCL_IMPL_DevRes_t *pstDevRes = &g_stSclModRes.stDevRes[3];
    MI_SCL_IMPL_ChnRes_t *pstChnRes = g_stSclModRes.stDevRes[3].pstChnRes[33];
    MI_SCL_OutPortParam_t stOutputParam;
    MI_SYS_WindowRect_t stInputCropWin;
    MI_U32 u32BufferWidth = 0;
    MI_U32 u32SrcStride = 0;
    MI_U32 u32DstStride = 0;
    MI_U32 u32SrcWidth = 0;
    MI_U32 u32SrcHeight = 0;
    MI_U32 u32DstWidth = 0;
    MI_U32 u32DstHeight = 0;
    MI_SYS_PixelFormat_e eSrcPxlFmt = E_MI_SYS_PIXEL_FRAME_FORMAT_MAX;
    MI_SYS_PixelFormat_e eDstPxlFmt = E_MI_SYS_PIXEL_FRAME_FORMAT_MAX;

    memset(&stOutputParam, 0, sizeof(stOutputParam));
    memset(&stInputCropWin, 0, sizeof(stInputCropWin));

    if (pstSrcBuf == NULL)
    {
        DBG_ERR(6382, "null pointer err\n");
        return MI_ERR_SCL_NULL_PTR;
    }
    if (pstSrcCrop == NULL)
    {
        DBG_ERR(6383, "null pointer err\n");
        return MI_ERR_SCL_NULL_PTR;
    }
    if (pstDstBuf == NULL)
    {
        DBG_ERR(6384, "null pointer err\n");
        return MI_ERR_SCL_NULL_PTR;
    }
    if (pfnCBFunction == NULL)
    {
        DBG_ERR(6385, "null pointer err\n");
        return MI_ERR_SCL_NULL_PTR;
    }

    if (pstDevRes->bCreate != TRUE)
    {
        DBG_ERR(6389, "need use Device3, need first create \n");
        return MI_ERR_SCL_INVALID_DEVID;
    }

    if (pstSrcBuf->eBufType == E_MI_SYS_BUFDATA_FRAME)
    {
        u32SrcStride = pstSrcBuf->stFrameData.u32Stride[0];
        u32SrcWidth = pstSrcBuf->stFrameData.u32Width;
        u32SrcHeight = pstSrcBuf->stFrameData.u32Height;
        eSrcPxlFmt = pstSrcBuf->stFrameData.ePixelFormat;
    }
    else if (pstSrcBuf->eBufType == E_MI_SYS_BUFDATA_FBC)
    {
        u32SrcStride = pstSrcBuf->stFbcData.u32Stride[0];
        u32SrcWidth = pstSrcBuf->stFbcData.u16Width;
        u32SrcHeight = pstSrcBuf->stFbcData.u16Height;
        eSrcPxlFmt = pstSrcBuf->stFbcData.ePixelFormat;
    }
    else
    {
        DBG_WRN(6411, "src eBufType %d not support\n", pstSrcBuf->eBufType);
        return MI_ERR_SCL_NOT_SUPPORT;
    }

    if (pstDstBuf->eBufType == E_MI_SYS_BUFDATA_FRAME)
    {
        u32DstStride = pstDstBuf->stFrameData.u32Stride[0];
        u32DstWidth = pstDstBuf->stFrameData.u32Width;
        u32DstHeight = pstDstBuf->stFrameData.u32Height;
        eDstPxlFmt = pstDstBuf->stFrameData.ePixelFormat;
    }
    else if (pstDstBuf->eBufType == E_MI_SYS_BUFDATA_FBC)
    {
        u32DstStride = pstDstBuf->stFbcData.u32Stride[0];
        u32DstWidth = pstDstBuf->stFbcData.u16Width;
        u32DstHeight = pstDstBuf->stFbcData.u16Height;
        eDstPxlFmt = pstDstBuf->stFbcData.ePixelFormat;
    }
    else
    {
        DBG_WRN(6431, "dst eBufType %d not support\n", pstDstBuf->eBufType);
        return MI_ERR_SCL_NOT_SUPPORT;
    }

    DBG_ENTER(6435,
              "src buffer wxh %dx%d, pixel %d, stride %u, crop(%d,%d,%d,%d), dest buffer wxh %dx%d, pixel %d, stride %u, callback %p\n",
              u32SrcWidth, u32SrcHeight, eSrcPxlFmt, u32SrcStride, pstSrcCrop->u16X, pstSrcCrop->u16Y, pstSrcCrop->u16Width,
              pstSrcCrop->u16Height, u32DstWidth, u32DstHeight, eDstPxlFmt, u32DstStride, pfnCBFunction);

    _MI_SCL_IMPL_TransStrideToWidth(u32SrcStride, eSrcPxlFmt, &u32BufferWidth);
    if (u32BufferWidth == 0)
    {
        DBG_ERR(6445, "buffer stride %d, pixel %d, get buff width %d err \n", u32SrcStride, eSrcPxlFmt, u32BufferWidth);
        return MI_ERR_SCL_ILLEGAL_PARAM;
    }

    if (pstSrcCrop->u16Width == 0 || pstSrcCrop->u16Height == 0)
    {
        stInputCropWin.u16X = 0;
        stInputCropWin.u16Y = 0;
        stInputCropWin.u16Width = u32SrcWidth;
        stInputCropWin.u16Height = u32SrcHeight;
    }
    else
    {
        stInputCropWin.u16X = pstSrcCrop->u16X;
        stInputCropWin.u16Y = pstSrcCrop->u16Y;
        stInputCropWin.u16Width = pstSrcCrop->u16Width;
        stInputCropWin.u16Height = pstSrcCrop->u16Height;
    }

    pstChnRes->pfnDirectBuffCB = pfnCBFunction;
    if (pstSrcBuf->eBufType == E_MI_SYS_BUFDATA_FBC)
    {
        stOutputParam.stSCLOutCropRect = stInputCropWin;
    }
    else
    {
        s32Ret = MI_SCL_IMPL_SetInputPortCrop(3, 33, &stInputCropWin);
        if (s32Ret != MI_SUCCESS)
        {
            return MI_ERR_SCL_ILLEGAL_PARAM;
        }
    }

    stOutputParam.stSCLOutputSize.u16Width = u32DstWidth;
    stOutputParam.stSCLOutputSize.u16Height = u32DstHeight;
    stOutputParam.ePixelFormat = eDstPxlFmt;
    MI_SCL_IMPL_SetOutputPortParam(3, 33, 0, &stOutputParam);

    pstDirectBuffTask->miSysDrvHandle = pstDevRes->hMiDev;
    pstDirectBuffTask->u32PassId = 0;
    pstDirectBuffTask->u32ChnId = 33;
    pstDirectBuffTask->u32InputPortCnt = 1;
    pstDirectBuffTask->u32OutputPortCnt = 1;
    pstDirectBuffTask->stInputPortBufConf[0].bDirectBuf = TRUE;
    pstDirectBuffTask->stOutputPortBufConf[0].bDirectBuf = TRUE;

    if (pstSrcBuf->eBufType == E_MI_SYS_BUFDATA_FRAME)
    {
        pstDirectBuffTask->stInputPortBufConf[0].eBufType = E_MI_SYS_BUFDATA_FRAME;
        pstDirectBuffTask->stInputPortBufConf[0].stFrameMetaCfg.phyAddr[0] = pstSrcBuf->stFrameData.phyAddr[0];
        pstDirectBuffTask->stInputPortBufConf[0].stFrameMetaCfg.phyAddr[1] = pstSrcBuf->stFrameData.phyAddr[1];
        pstDirectBuffTask->stInputPortBufConf[0].stFrameMetaCfg.u32BufSize = pstSrcBuf->stFrameData.u32BuffSize;
        pstDirectBuffTask->stInputPortBufConf[0].stFrameMetaCfg.u16Width = u32BufferWidth;
        pstDirectBuffTask->stInputPortBufConf[0].stFrameMetaCfg.u16Height = pstSrcBuf->stFrameData.u32Height;
        pstDirectBuffTask->stInputPortBufConf[0].stFrameMetaCfg.eFormat = pstSrcBuf->stFrameData.ePixelFormat;
        pstDirectBuffTask->stInputPortBufConf[0].stFrameMetaCfg.eFrameScanMode = E_MI_SYS_FRAME_SCAN_MODE_PROGRESSIVE;
        pstDirectBuffTask->stInputPortBufConf[0].stFrameMetaCfg.eCompressMode = E_MI_SYS_COMPRESS_MODE_NONE;
        pstDirectBuffTask->stInputPortBufConf[0].stFrameMetaCfg.u32Stride[0] = pstSrcBuf->stFrameData.u32Stride[0];
        pstDirectBuffTask->stInputPortBufConf[0].stFrameMetaCfg.u32Stride[1] = pstSrcBuf->stFrameData.u32Stride[1];
    }
    else
    {
        pstDirectBuffTask->stInputPortBufConf[0].eBufType = E_MI_SYS_BUFDATA_FBC;
        memcpy(&pstDirectBuffTask->stInputPortBufConf[0].stFbcCfg, &pstSrcBuf->stFbcData, sizeof(MI_SYS_FbcData_t));
    }

    if (pstDstBuf->eBufType == E_MI_SYS_BUFDATA_FRAME)
    {
        pstDirectBuffTask->stOutputPortBufConf[0].eBufType = E_MI_SYS_BUFDATA_FRAME;
        pstDirectBuffTask->stOutputPortBufConf[0].stFrameMetaCfg.phyAddr[0] = pstDstBuf->stFrameData.phyAddr[0];
        pstDirectBuffTask->stOutputPortBufConf[0].stFrameMetaCfg.phyAddr[1] = pstDstBuf->stFrameData.phyAddr[1];
        pstDirectBuffTask->stOutputPortBufConf[0].stFrameMetaCfg.u32BufSize = pstDstBuf->stFrameData.u32BuffSize;
        pstDirectBuffTask->stOutputPortBufConf[0].stFrameMetaCfg.u16Width = pstDstBuf->stFrameData.u32Width;
        pstDirectBuffTask->stOutputPortBufConf[0].stFrameMetaCfg.u16Height = pstDstBuf->stFrameData.u32Height;
        pstDirectBuffTask->stOutputPortBufConf[0].stFrameMetaCfg.eFormat = pstDstBuf->stFrameData.ePixelFormat;
        pstDirectBuffTask->stOutputPortBufConf[0].stFrameMetaCfg.eFrameScanMode = E_MI_SYS_FRAME_SCAN_MODE_PROGRESSIVE;
        pstDirectBuffTask->stOutputPortBufConf[0].stFrameMetaCfg.eCompressMode = E_MI_SYS_COMPRESS_MODE_NONE;
        pstDirectBuffTask->stOutputPortBufConf[0].stFrameMetaCfg.u32Stride[0] = pstDstBuf->stFrameData.u32Stride[0];
        pstDirectBuffTask->stOutputPortBufConf[0].stFrameMetaCfg.u32Stride[1] = pstDstBuf->stFrameData.u32Stride[1];
    }
    else
    {
        pstDirectBuffTask->stOutputPortBufConf[0].eBufType = E_MI_SYS_BUFDATA_FBC;
        memcpy(&pstDirectBuffTask->stOutputPortBufConf[0].stFbcCfg, &pstDstBuf->stFbcData, sizeof(MI_SYS_FbcData_t));
    }

    DBG_KMSG(6537, "mi_sys_DoDirectBufTask\n");
    s32Ret = mi_sys_DoDirectBufTask(pstDirectBuffTask, 0);
    DBG_EXIT(6540, "\n");

    return s32Ret;
}

MI_S32 MI_SCL_IMPL_StretchBufByVdec(mi_scl_DirectBuff_t *pstSrcBuf, MI_SYS_WindowRect_t *pstSrcCrop, mi_scl_DirectBuff_t *pstDstBuf, MI_SCL_StretchBuffCB_FUNC pfnCBFunction)
{
    MI_S32 s32Ret;
    MI_SYS_DirectBufTask_t *pstDirectBuffTask = CamOsMemAlloc(sizeof(MI_SYS_DirectBufTask_t));

    if (pstDirectBuffTask == NULL)
    {
        DBG_ERR(6386, "no memory for the direct buffer task\n");
        return MI_ERR_SCL_NOMEM;
    }
    memset(pstDirectBuffTask, 0, sizeof(MI_SYS_DirectBufTask_t));
    s32Ret = _MI_SCL_IMPL_DoStretchBufByVdec(pstDirectBuffTask, pstSrcBuf, pstSrcCrop, pstDstBuf, pfnCBFunction);
    CamOsMemRelease(pstDirectBuffTask);

    return s32Ret;
}
