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
#include "mi_common_datatype.h"
#include "mi_common_internal.h"
#include "mi_sys_datatype.h"
#include "mi_aio_datatype.h"
#include "mi_ao_datatype.h"
#include "AudioSRCProcess.h"
#include "AudioProcess.h"
#include "g726.h"
#include "ao_ioctl.h"
#include "mi_print.h"
#include "mi_sys_debug.h"

typedef MI_S32 (*MI_DEVICE_WrapperFunction_t)(struct MI_DEVICE_Context_s *, void *);

#define MI_AO_CHN_NUM_MAX           (2)
#define MI_AO_USR_BUFF_SIZE         (50 * 1024)
#define MI_AO_SEND_FRAME_MAX_SIZE   (25 * 1024)
#define MI_AO_DMA_RESERVED_SIZE     (128)
#define MI_AO_CHECK_INTERVAL_MS     (20)
#define MI_AO_G726_UNIT             (60)
#define MI_AO_G726_MAX_SIZE         (1200)
#define MI_AO_SRC_POINT_NUMBER      (256)
#define MI_AO_VQE_POINT_NUMBER      (128)
#define MI_AO_CHECK_DEVID(AoDevId)  BUG_ON((AoDevId) < 0 || (AoDevId) >= _MI_AO_GetDevNumOfChip())
#define MI_AO_CHECK_CHNID(AoChn)                  \
    do                                            \
    {                                             \
        BUG_ON((AoChn) < 0);                      \
        BUG_ON((AoChn) >= MI_AO_CHN_NUM_MAX);     \
    } while (0)
#define MI_AO_LOCK_DEV(DevId)                                                \
    do                                                                       \
    {                                                                        \
        MI_AO_CHECK_DEVID(DevId);                                             \
        CamOsMutexLock(&_gastAoDevInfoUsr[DevId].stDevMutex);                 \
    } while (0)
#define MI_AO_UNLOCK_DEV(DevId)                                              \
    do                                                                       \
    {                                                                        \
        MI_AO_CHECK_DEVID(DevId);                                             \
        CamOsMutexUnlock(&_gastAoDevInfoUsr[DevId].stDevMutex);               \
    } while (0)
#define MI_AO_LOCK_CHN(DevId, Chn)                                           \
    do                                                                       \
    {                                                                        \
        MI_AO_CHECK_DEVID(DevId);                                             \
        MI_AO_CHECK_CHNID(Chn);                                              \
        CamOsMutexLock(&_gastAoDevInfoUsr[DevId].astChanInfo[Chn].stChnMutex);\
    } while (0)
#define MI_AO_UNLOCK_CHN(DevId, Chn)                                         \
    do                                                                       \
    {                                                                        \
        MI_AO_CHECK_DEVID(DevId);                                             \
        MI_AO_CHECK_CHNID(Chn);                                              \
        CamOsMutexUnlock(&_gastAoDevInfoUsr[DevId].astChanInfo[Chn].stChnMutex); \
    } while (0)
#define MI_AO_CHECK_POINTER(ptr)    BUG_ON(NULL == (ptr))
#define MI_AO_TRANS_BITWIDTH_TO_BYTE(line, eBitwidth, u32Byte)                                                           \
    do                                                                                                                   \
    {                                                                                                                    \
        switch (eBitwidth)                                                                                               \
        {                                                                                                                \
            case E_MI_AUDIO_BIT_WIDTH_16:                                                                                \
                u32Byte = 2;                                                                                             \
                break;                                                                                                   \
            case E_MI_AUDIO_BIT_WIDTH_24:                                                                                \
                u32Byte = 4;                                                                                             \
                break;                                                                                                   \
            default:                                                                                                     \
                u32Byte = 0;                                                                                             \
                DBG_ERR(line, "BitWidth is illegal = %u.\n", eBitwidth);                                                 \
                break;                                                                                                   \
        }                                                                                                                \
    } while (0)
#define MI_SYSCALL(request, arg)                     \
    ({                                               \
        MI_S32 _rval;                                \
        MI_DEVICE_Context_t _env = {0};              \
        MI_DEVICE_WrapperFunction_t _func;           \
        _func = MI_DEVICE_WrapperFunction(request);  \
        _rval = _func(&_env, arg);                   \
        if (_env.pstMutex)                           \
            mutex_unlock(_env.pstMutex);             \
        _rval;                                       \
    })
#define MI_AO_SET_PUB_ATTR _IOW('i', E_MI_AO_CMD_SET_PUB_ATTR, MI_AO_SetPubAttr_t)
#define MI_AO_GET_PUB_ATTR _IOWR('i', E_MI_AO_CMD_GET_PUB_ATTR, MI_AO_GetPubAttr_t)
#define MI_AO_ENABLE _IOW('i', E_MI_AO_CMD_ENABLE, MI_AUDIO_DEV)
#define MI_AO_DISABLE _IOW('i', E_MI_AO_CMD_DISABLE, MI_AUDIO_DEV)
#define MI_AO_ENABLE_CHN _IOW('i', E_MI_AO_CMD_ENABLE_CHN, MI_AO_EnableChn_t)
#define MI_AO_DISABLE_CHN _IOW('i', E_MI_AO_CMD_DISABLE_CHN, MI_AO_DisableChn_t)
#define MI_AO_SEND_FRAME _IOW('i', E_MI_AO_CMD_SEND_FRAME, MI_AO_SendFrame_t)
#define MI_AO_PAUSE_CHN _IOW('i', E_MI_AO_CMD_PAUSE_CHN, MI_AO_PauseChn_t)
#define MI_AO_RESUME_CHN _IOW('i', E_MI_AO_CMD_RESUME_CHN, MI_AO_ResumeChn_t)
#define MI_AO_CLEAR_CHN_BUF _IOW('i', E_MI_AO_CMD_CLEAR_CHN_BUF, MI_AO_ClearChnBuf_t)
#define MI_AO_QUERY_CHN_STAT _IOWR('i', E_MI_AO_CMD_QUERY_CHN_STAT, MI_AO_QueryChnStat_t)
#define MI_AO_SET_VOLUME _IOW('i', E_MI_AO_CMD_SET_VOLUME, MI_AO_SetVolume_t)
#define MI_AO_GET_VOLUME _IOWR('i', E_MI_AO_CMD_GET_VOLUME, MI_AO_GetVolume_t)
#define MI_AO_SET_MUTE _IOW('i', E_MI_AO_CMD_SET_MUTE, MI_AO_SetMute_t)
#define MI_AO_GET_MUTE _IOWR('i', E_MI_AO_CMD_GET_MUTE, MI_AO_GetMute_t)
#define MI_AO_CLR_PUB_ATTR _IOW('i', E_MI_AO_CMD_CLR_PUB_ATTR, MI_AUDIO_DEV)
#define MI_AO_UPDATE_QUEUE_STATUS _IOW('i', E_MI_AO_CMD_UPDATE_QUEUE_STATUS, MI_AO_QueueStatus_t)
#define MI_AO_INIT _IO('i', E_MI_AO_CMD_INIT)
#define MI_AO_DEINIT _IO('i', E_MI_AO_CMD_DEINIT)
#define MI_AO_SET_CHN_PARAM _IOW('i', E_MI_AO_CMD_SET_CHN_PARAM, MI_AO_SetChnParam_t)
#define MI_AO_GET_CHN_PARAM _IOWR('i', E_MI_AO_CMD_GET_CHN_PARAM, MI_AO_GetChnParam_t)
#define MI_AO_SET_SRC_GAIN _IOW('i', E_MI_AO_CMD_SET_SRC_GAIN, MI_AO_SetSrcGain_t)
#define MI_AO_GET_CHIP_DEV_NUM _IOWR('i', E_MI_AO_CMD_GET_CHIP_DEV_NUM, MI_AO_GetChipDevNum_t)

MI_S32 (*MI_DEVICE_WrapperFunction(int))(MI_DEVICE_Context_t *, void *);

struct _MI_AO_QueueInfo_s
{
    MI_S32 s32Front;
    MI_S32 s32Rear;
    MI_S32 s32Max;
    MI_S32 s32Size;
    MI_U8 *pu8Buff;
};

typedef struct _MI_AO_QueueInfo_s _MI_AO_QueueInfo_t;

struct _MI_AO_SendDataInfo_s
{
    MI_AUDIO_DEV AoDevId;
    MI_AO_CHN AoChn;
};

typedef struct _MI_AO_SendDataInfo_s _MI_AO_SendDataInfo_t;

struct _MI_AO_ChanInfoUsr_s
{
    MI_BOOL bChanEnable;
    MI_BOOL bPortEnable;
    MI_S32 s32ChnId;
    MI_S32 s32InputPortId;
    MI_S32 s32OutputPortId;
    MI_BOOL bChanPause;
    MI_BOOL bResampleEnable;
    MI_AUDIO_SampleRate_e eInResampleRate;
    MI_BOOL bVqeEnable;
    MI_BOOL bVqeAttrSet;
    MI_AO_VqeConfig_t stAoVqeConfig;
    MI_BOOL bAdecAttrSet;
    MI_BOOL bAdecEnable;
    MI_AO_AdecConfig_t stAoAdecConfig;
    SRC_HANDLE hSrcHandle;
    void *pSrcWorkingBuf;
    APC_HANDLE hApcHandle;
    void *pApcWorkingBuf;
    g726_state_t *hG726Handle;
    _MI_AO_QueueInfo_t stAdecInputQueue;
    _MI_AO_QueueInfo_t stSrcInputQueue;
    _MI_AO_QueueInfo_t stVqeInputQueue;
    _MI_AO_QueueInfo_t stChnOutputQueue;
    MI_U8 *pu8InputBuff;
    MI_U8 *pu8OutputBuff;
    MI_U64 u64StartTime;
    MI_U64 u64GetTotalSize;
    _MI_AO_SendDataInfo_t stAoSendDataInfo;
    CamOsMutex_t stChnMutex;
};

typedef struct _MI_AO_ChanInfoUsr_s _MI_AO_ChanInfoUsr_t;

struct _MI_AO_DevInfoUsr_s
{
    MI_BOOL bDevEnable;
    MI_BOOL bDevAttrSet;
    MI_AUDIO_DEV AoDevId;
    MI_AUDIO_Attr_t stDevAttr;
    _MI_AO_ChanInfoUsr_t astChanInfo[2];
    MI_U64 u64PhyBufAddr;
    CamOsMutex_t stDevMutex;
};

typedef struct _MI_AO_DevInfoUsr_s _MI_AO_DevInfoUsr_t;

static MI_U8 _MI_AO_GetDevNumOfChip(void);
static MI_S32 _MI_AO_mSleep(MI_S32 s32Time);
static MI_S32 _MI_AO_QueueInit(_MI_AO_QueueInfo_t *pstQueue, MI_S32 s32Size);
static MI_S32 _MI_AO_QueueDeinit(_MI_AO_QueueInfo_t *pstQueue);
static MI_S32 _MI_AO_QueueClear(_MI_AO_QueueInfo_t *pstQueue);
static MI_S32 _MI_AO_QueueInsert(_MI_AO_QueueInfo_t *pstQueue, MI_U8 *pu8InputBuff, MI_S32 s32Size);
static MI_S32 _MI_AO_QueueDraw(_MI_AO_QueueInfo_t *pstQueue, MI_U8 *pu8OutputBuff, MI_S32 s32Size);
static MI_S32 _MI_AO_SendToChnInputPort(MI_AUDIO_DEV AoDevId, MI_AO_CHN AoChn, _MI_AO_QueueInfo_t *pstInputQueue, MI_AUDIO_Frame_t *pstData, MI_S32 s32MilliSec, MI_BOOL bReturnErr);
MI_S32 MI_AO_SetPubAttr(MI_AUDIO_DEV AoDevId, MI_AUDIO_Attr_t *pstAttr);
MI_S32 MI_AO_GetPubAttr(MI_AUDIO_DEV AoDevId, MI_AUDIO_Attr_t *pstAttr);
MI_S32 MI_AO_Enable(MI_AUDIO_DEV AoDevId);
MI_S32 MI_AO_Disable(MI_AUDIO_DEV AoDevId);
MI_S32 MI_AO_EnableChn(MI_AUDIO_DEV AoDevId, MI_AO_CHN AoChn);
MI_S32 MI_AO_DisableChn(MI_AUDIO_DEV AoDevId, MI_AO_CHN AoChn);
MI_S32 MI_AO_SendFrame(MI_AUDIO_DEV AoDevId, MI_AO_CHN AoChn, MI_AUDIO_Frame_t *pstData, MI_S32 s32MilliSec);
MI_S32 MI_AO_PauseChn(MI_AUDIO_DEV AoDevId, MI_AO_CHN AoChn);
MI_S32 MI_AO_ResumeChn(MI_AUDIO_DEV AoDevId, MI_AO_CHN AoChn);
MI_S32 MI_AO_ClearChnBuf(MI_AUDIO_DEV AoDevId, MI_AO_CHN AoChn);
MI_S32 MI_AO_QueryChnStat(MI_AUDIO_DEV AoDevId, MI_AO_CHN AoChn, MI_AO_ChnState_t *pstStatus);
MI_S32 MI_AO_SetVolume(MI_AUDIO_DEV AoDevId, MI_S32 s32VolumeDb);
MI_S32 MI_AO_GetVolume(MI_AUDIO_DEV AoDevId, MI_S32 *ps32VolumeDb);
MI_S32 MI_AO_SetMute(MI_AUDIO_DEV AoDevId, MI_BOOL bEnable);
MI_S32 MI_AO_GetMute(MI_AUDIO_DEV AoDevId, MI_BOOL *pbEnable);
MI_S32 MI_AO_ClrPubAttr(MI_AUDIO_DEV AoDevId);
MI_S32 MI_AO_GetAoStartPts(MI_AUDIO_DEV AoDevId, MI_U64 *pu64StartPts);
MI_S32 MI_AO_ReadAoData(MI_AUDIO_DEV AoDevId, MI_U8 *pu8Buff, MI_U32 u32Count);
MI_S32 MI_AO_LseekAoData(MI_AUDIO_DEV AoDevId, MI_S64 s64Offset, MI_S32 s32Origin);
MI_S32 MI_AO_SetChnParam(MI_AUDIO_DEV AoDevId, MI_AO_CHN AoChn, MI_AO_ChnParam_t *pstChnParam);
MI_S32 MI_AO_GetChnParam(MI_AUDIO_DEV AoDevId, MI_AO_CHN AoChn, MI_AO_ChnParam_t *pstChnParam);
MI_S32 MI_AO_SetSrcGain(MI_AUDIO_DEV AoDevId, MI_S32 s32VolumeDb);
MI_S32 MI_AO_Init(void);
MI_S32 MI_AO_DeInit(void);
MI_S32 MI_AO_EnableReSmp(MI_AUDIO_DEV AoDevId, MI_AO_CHN AoChn, MI_AUDIO_SampleRate_e eInSampleRate);
MI_S32 MI_AO_DisableReSmp(MI_AUDIO_DEV AoDevId, MI_AO_CHN AoChn);
MI_S32 MI_AO_SetVqeAttr(MI_AUDIO_DEV AoDevId, MI_AO_CHN AoChn, MI_AO_VqeConfig_t *pstVqeConfig);
MI_S32 MI_AO_GetVqeAttr(MI_AUDIO_DEV AoDevId, MI_AO_CHN AoChn, MI_AO_VqeConfig_t *pstVqeConfig);
MI_S32 MI_AO_EnableVqe(MI_AUDIO_DEV AoDevId, MI_AO_CHN AoChn);
MI_S32 MI_AO_DisableVqe(MI_AUDIO_DEV AoDevId, MI_AO_CHN AoChn);
MI_S32 MI_AO_SetAdecAttr(MI_AUDIO_DEV AoDevId, MI_AO_CHN AoChn, MI_AO_AdecConfig_t *pstAdecConfig);
MI_S32 MI_AO_GetAdecAttr(MI_AUDIO_DEV AoDevId, MI_AO_CHN AoChn, MI_AO_AdecConfig_t *pstAdecConfig);
MI_S32 MI_AO_EnableAdec(MI_AUDIO_DEV AoDevId, MI_AO_CHN AoChn);
MI_S32 MI_AO_DisableAdec(MI_AUDIO_DEV AoDevId, MI_AO_CHN AoChn);

static MI_U8 u8ChipDevNum;

static const MI_U32 u32AoSrcPointNumber;

static _MI_AO_DevInfoUsr_t _gastAoDevInfoUsr[4] = {{0}, {0, 0, 1}, {0, 0, 2}, {0, 0, 3}};

static MI_U8 _MI_AO_GetDevNumOfChip(void)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_AO_GetChipDevNum_t stGetChipDevNum;

    if (0 == u8ChipDevNum)
    {
        memset(&stGetChipDevNum, 0, sizeof(MI_AO_GetChipDevNum_t));
        s32Ret = MI_SYSCALL(MI_AO_GET_CHIP_DEV_NUM, &stGetChipDevNum);
        if (MI_SUCCESS != s32Ret)
        {
            DBG_ERR(515, "Can not get AI dev num of this chip!!!\n");
            u8ChipDevNum = 0;
        }
        else
        {
            u8ChipDevNum = stGetChipDevNum.u8ChipDevNum;
        }
    }

    return u8ChipDevNum;
}

static MI_S32 _MI_AO_mSleep(MI_S32 s32Time)
{
    CamOsUsSleep(s32Time * 1000);
    return MI_SUCCESS;
}

static MI_S32 _MI_AO_QueueInit(_MI_AO_QueueInfo_t *pstQueue, MI_S32 s32Size)
{
    MI_AO_CHECK_POINTER(pstQueue);
    pstQueue->pu8Buff = (MI_U8 *)CamOsMemAlloc(s32Size);
    MI_AO_CHECK_POINTER(pstQueue->pu8Buff);
    pstQueue->s32Max   = s32Size;
    pstQueue->s32Front = 0;
    pstQueue->s32Rear  = 0;
    pstQueue->s32Size  = 0;
    return MI_SUCCESS;
}

static MI_S32 _MI_AO_QueueDeinit(_MI_AO_QueueInfo_t *pstQueue)
{
    MI_AO_CHECK_POINTER(pstQueue);
    if (NULL != pstQueue->pu8Buff)
    {
        CamOsMemRelease(pstQueue->pu8Buff);
        pstQueue->pu8Buff  = NULL;
        pstQueue->s32Front = 0;
        pstQueue->s32Rear  = 0;
        pstQueue->s32Max   = 0;
        pstQueue->s32Size  = 0;
    }
    return MI_SUCCESS;
}

static MI_S32 _MI_AO_QueueClear(_MI_AO_QueueInfo_t *pstQueue)
{
    if (NULL != pstQueue)
    {
        pstQueue->s32Front = 0;
        pstQueue->s32Rear  = 0;
        pstQueue->s32Size  = 0;
    }
    return MI_SUCCESS;
}

static MI_S32 _MI_AO_QueueInsert(_MI_AO_QueueInfo_t *pstQueue, MI_U8 *pu8InputBuff, MI_S32 s32Size)
{
    MI_S32 s32Tmp;

    MI_AO_CHECK_POINTER(pstQueue);
    MI_AO_CHECK_POINTER(pstQueue->pu8Buff);
    MI_AO_CHECK_POINTER(pu8InputBuff);

    if (s32Size < 0)
    {
        s32Size = 0;
    }

    if (pstQueue->s32Size + s32Size > pstQueue->s32Max)
    {
        return MI_AO_ERR_BUF_FULL;
    }

    if (pstQueue->s32Front + s32Size > pstQueue->s32Max)
    {
        s32Tmp = pstQueue->s32Max - pstQueue->s32Front;
        memcpy(pstQueue->pu8Buff + pstQueue->s32Front, pu8InputBuff, s32Tmp);
        memcpy(pstQueue->pu8Buff, pu8InputBuff + s32Tmp, s32Size - s32Tmp);
    }
    else
    {
        memcpy(pstQueue->pu8Buff + pstQueue->s32Front, pu8InputBuff, s32Size);
    }

    pstQueue->s32Front = (pstQueue->s32Front + s32Size) % pstQueue->s32Max;
    pstQueue->s32Size += s32Size;
    return MI_SUCCESS;
}

static MI_S32 _MI_AO_QueueDraw(_MI_AO_QueueInfo_t *pstQueue, MI_U8 *pu8OutputBuff, MI_S32 s32Size)
{
    MI_S32 s32Tmp;

    MI_AO_CHECK_POINTER(pstQueue);
    MI_AO_CHECK_POINTER(pu8OutputBuff);

    if (s32Size < 0)
    {
        s32Size = 0;
    }

    if (pstQueue->s32Size - s32Size < 0)
    {
        DBG_WRN(636, "Queue has not enough data\n");
        DBG_WRN(637, "Input Size:%d, Remain data Size:%d\n", s32Size, pstQueue->s32Size);
        return MI_AO_ERR_BUF_EMPTY;
    }

    if (pstQueue->s32Rear + s32Size > pstQueue->s32Max)
    {
        s32Tmp = pstQueue->s32Max - pstQueue->s32Rear;
        memcpy(pu8OutputBuff, pstQueue->pu8Buff + pstQueue->s32Rear, s32Tmp);
        memcpy(pu8OutputBuff + s32Tmp, pstQueue->pu8Buff, s32Size - s32Tmp);
    }
    else
    {
        memcpy(pu8OutputBuff, pstQueue->pu8Buff + pstQueue->s32Rear, s32Size);
    }

    pstQueue->s32Rear = (pstQueue->s32Rear + s32Size) % pstQueue->s32Max;
    pstQueue->s32Size -= s32Size;
    return MI_SUCCESS;
}

static MI_S32 _MI_AO_SendToChnInputPort(MI_AUDIO_DEV AoDevId, MI_AO_CHN AoChn, _MI_AO_QueueInfo_t *pstInputQueue, MI_AUDIO_Frame_t *pstData, MI_S32 s32MilliSec, MI_BOOL bReturnErr)
{
    MI_S32 s32Ret          = MI_SUCCESS;
    MI_S32 s32BitwidthByte = 0;
    MI_S32 s32GetSize;
    MI_U16 u16ChanlNum  = 0;
    MI_U32 u32NumPerFrm = 0;
    MI_U64 u64StartTime = 0;
    MI_U64 u64CurrentTime;
    MI_AO_QueueStatus_t stQueueStatusInfo;
    MI_AO_SendFrame_t stSendFrame;
    MI_U8 *pu8OutputBuff = _gastAoDevInfoUsr[AoDevId].astChanInfo[AoChn].pu8OutputBuff;
    MI_AO_ChnState_t stStatus;
    MI_S32 s32CheckTimes  = 1;
    MI_BOOL bBlockEndless = FALSE;
    CamOsTimespec_t cts;

    MI_AO_TRANS_BITWIDTH_TO_BYTE(1726, pstData->eBitwidth, s32BitwidthByte);
    u16ChanlNum = _gastAoDevInfoUsr[AoDevId].stDevAttr.u32ChnCnt;

    while (pstInputQueue->s32Size > 0)
    {
        s32GetSize = pstInputQueue->s32Size;
        if (s32GetSize >= MI_AO_USR_BUFF_SIZE)
        {
            s32GetSize = MI_AO_USR_BUFF_SIZE;
        }

        while (1)
        {
            s32Ret = MI_AO_QueryChnStat(AoDevId, AoChn, &stStatus);
            if (MI_SUCCESS != s32Ret)
            {
                return s32Ret;
            }

            if (1 == u16ChanlNum)
            {
                if (stStatus.u32ChnFreeNum > (s32GetSize + MI_AO_DMA_RESERVED_SIZE / 2) * 2)
                {
                    break;
                }
                else if (s32CheckTimes > 0)
                {
                    _MI_AO_mSleep(MI_AO_CHECK_INTERVAL_MS);
                    s32CheckTimes--;
                }
                else
                {
                    return MI_AO_ERR_NOBUF;
                }
            }
            else
            {
                if (stStatus.u32ChnFreeNum > s32GetSize + MI_AO_DMA_RESERVED_SIZE)
                {
                    break;
                }
                else if (s32CheckTimes > 0)
                {
                    _MI_AO_mSleep(MI_AO_CHECK_INTERVAL_MS);
                    s32CheckTimes--;
                }
                else
                {
                    return MI_AO_ERR_NOBUF;
                }
            }
        }

        s32Ret = _MI_AO_QueueDraw(pstInputQueue, pu8OutputBuff, s32GetSize);
        if (MI_SUCCESS != s32Ret)
        {
            DBG_ERR(1814, "Input Queue has not enough data!!!!\n");
            return s32Ret;
        }

        memset(&stSendFrame, 0, sizeof(MI_AO_SendFrame_t));
        stSendFrame.AoDevId             = AoDevId;
        stSendFrame.AoChn               = AoChn;
        stSendFrame.stData.apVirAddr[0] = pu8OutputBuff;
        stSendFrame.stData.u32Len       = s32GetSize;
        s32Ret = MI_SYSCALL(MI_AO_SEND_FRAME, &stSendFrame);
        if (MI_SUCCESS != s32Ret)
        {
            return s32Ret;
        }

        u64StartTime = _gastAoDevInfoUsr[AoDevId].astChanInfo[AoChn].u64StartTime;
        memset(&stQueueStatusInfo, 0, sizeof(MI_AO_QueueStatus_t));
        stQueueStatusInfo.AoDevId = AoDevId;
        stQueueStatusInfo.AoChn   = AoChn;
        stQueueStatusInfo.s32Max  = pstInputQueue->s32Max;
        stQueueStatusInfo.s32Size = pstInputQueue->s32Size;
        _gastAoDevInfoUsr[AoDevId].astChanInfo[AoChn].u64GetTotalSize += s32GetSize;
        stQueueStatusInfo.u64GetTotalSize = _gastAoDevInfoUsr[AoDevId].astChanInfo[AoChn].u64GetTotalSize;
        CamOsGetTimeOfDay(&cts);
        u64CurrentTime               = cts.nSec;
        stQueueStatusInfo.u64RunTime = u64CurrentTime - u64StartTime;
        s32Ret = MI_SYSCALL(MI_AO_UPDATE_QUEUE_STATUS, &stQueueStatusInfo);
    }

    return s32Ret;
}

MI_S32 MI_AO_SetPubAttr(MI_AUDIO_DEV AoDevId, MI_AUDIO_Attr_t *pstAttr)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_AO_SetPubAttr_t stSetPubAttr;

    MI_AO_CHECK_DEVID(AoDevId);
    MI_AO_CHECK_POINTER(pstAttr);

    MI_AO_LOCK_DEV(AoDevId);

    if (TRUE == _gastAoDevInfoUsr[AoDevId].bDevEnable)
    {
        DBG_ERR(3164, "Dev%d has been already enbale device!!!\n", AoDevId);
        s32Ret = MI_AO_ERR_NOT_PERM;
        goto UNLOCK_AND_RETURN;
    }

    if ((E_MI_AUDIO_SAMPLE_RATE_8000 != pstAttr->eSamplerate)
        && (E_MI_AUDIO_SAMPLE_RATE_11025 != pstAttr->eSamplerate)
        && (E_MI_AUDIO_SAMPLE_RATE_12000 != pstAttr->eSamplerate)
        && (E_MI_AUDIO_SAMPLE_RATE_16000 != pstAttr->eSamplerate)
        && (E_MI_AUDIO_SAMPLE_RATE_22050 != pstAttr->eSamplerate)
        && (E_MI_AUDIO_SAMPLE_RATE_24000 != pstAttr->eSamplerate)
        && (E_MI_AUDIO_SAMPLE_RATE_32000 != pstAttr->eSamplerate)
        && (E_MI_AUDIO_SAMPLE_RATE_44100 != pstAttr->eSamplerate)
        && (E_MI_AUDIO_SAMPLE_RATE_48000 != pstAttr->eSamplerate)
        && (E_MI_AUDIO_SAMPLE_RATE_96000 != pstAttr->eSamplerate))
    {
        DBG_ERR(3181, "Invalid sample rate!!!\n");
        s32Ret = MI_AO_ERR_ILLEGAL_PARAM;
        goto UNLOCK_AND_RETURN;
    }

    if (E_MI_AUDIO_SAMPLE_RATE_96000 == pstAttr->eSamplerate)
    {
        DBG_ERR(3188, "This chip not support 96K sample rate!!!\n");
        s32Ret = MI_AO_ERR_ILLEGAL_PARAM;
        goto UNLOCK_AND_RETURN;
    }

    if (E_MI_AUDIO_BIT_WIDTH_16 != pstAttr->eBitwidth)
    {
        DBG_ERR(3195, "Invalid bit width!!!\n");
        s32Ret = MI_AO_ERR_ILLEGAL_PARAM;
        goto UNLOCK_AND_RETURN;
    }

    if ((0 == pstAttr->u32PtNumPerFrm) || (pstAttr->u32PtNumPerFrm > pstAttr->eSamplerate))
    {
        DBG_ERR(3202, "Invalid PtNum!!!\n");
        s32Ret = MI_AO_ERR_ILLEGAL_PARAM;
        goto UNLOCK_AND_RETURN;
    }

    if ((1 == AoDevId) && (pstAttr->eWorkmode >= E_MI_AUDIO_MODE_MAX))
    {
        DBG_ERR(3214, "Invalid I2S Mode!!!\n");
        s32Ret = MI_AO_ERR_ILLEGAL_PARAM;
        goto UNLOCK_AND_RETURN;
    }

    memset(&stSetPubAttr, 0, sizeof(MI_AO_SetPubAttr_t));
    stSetPubAttr.AoDevId = AoDevId;
    memcpy(&stSetPubAttr.stPubAttr, pstAttr, sizeof(MI_AUDIO_Attr_t));
    s32Ret = MI_SYSCALL(MI_AO_SET_PUB_ATTR, &stSetPubAttr);
    if (MI_SUCCESS == s32Ret)
    {
        memcpy(&_gastAoDevInfoUsr[AoDevId].stDevAttr, pstAttr, sizeof(MI_AUDIO_Attr_t));
        _gastAoDevInfoUsr[AoDevId].bDevAttrSet = TRUE;
    }
    else
    {
        DBG_ERR(3233, "Dev%d failed to set pub attr!!! error number:0x%x!!!\n", AoDevId, s32Ret);
    }

UNLOCK_AND_RETURN:
    MI_AO_UNLOCK_DEV(AoDevId);

    return s32Ret;
}
EXPORT_SYMBOL(MI_AO_SetPubAttr);

MI_S32 MI_AO_GetPubAttr(MI_AUDIO_DEV AoDevId, MI_AUDIO_Attr_t *pstAttr)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_AO_GetPubAttr_t stGetPubAttr;

    MI_AO_CHECK_DEVID(AoDevId);
    MI_AO_CHECK_POINTER(pstAttr);

    MI_AO_LOCK_DEV(AoDevId);

    memset(&stGetPubAttr, 0, sizeof(MI_AO_GetPubAttr_t));
    stGetPubAttr.AoDevId = AoDevId;
    s32Ret = MI_SYSCALL(MI_AO_GET_PUB_ATTR, &stGetPubAttr);
    if (MI_SUCCESS == s32Ret)
    {
        memcpy(pstAttr, &stGetPubAttr.stPubAttr, sizeof(MI_AUDIO_Attr_t));
    }
    else
    {
        DBG_ERR(3262, "Dev%d failed to get pub attr!!! error number:0x%x!!!\n", AoDevId, s32Ret);
    }

    MI_AO_UNLOCK_DEV(AoDevId);

    return s32Ret;
}
EXPORT_SYMBOL(MI_AO_GetPubAttr);

MI_S32 MI_AO_Enable(MI_AUDIO_DEV AoDevId)
{
    MI_S32 s32Ret = MI_SUCCESS;

    MI_AO_CHECK_DEVID(AoDevId);

    MI_AO_LOCK_DEV(AoDevId);

    if (TRUE != _gastAoDevInfoUsr[AoDevId].bDevAttrSet)
    {
        DBG_ERR(3280, "Dev%d has not be set pub attribute.\n", AoDevId);
        s32Ret = MI_AO_ERR_NOT_CONFIG;
        goto UNLOCK_AND_RETURN;
    }

    if (TRUE == _gastAoDevInfoUsr[AoDevId].bDevEnable)
    {
        s32Ret = MI_SUCCESS;
        goto UNLOCK_AND_RETURN;
    }

    s32Ret = MI_SYSCALL(MI_AO_ENABLE, &AoDevId);
    if (MI_SUCCESS == s32Ret)
    {
        _gastAoDevInfoUsr[AoDevId].bDevEnable = TRUE;
    }
    else
    {
        DBG_ERR(3309, "Dev%d failed to enable!!! error number:0x%x!!!\n", AoDevId, s32Ret);
    }

UNLOCK_AND_RETURN:
    MI_AO_UNLOCK_DEV(AoDevId);

    return s32Ret;
}
EXPORT_SYMBOL(MI_AO_Enable);

MI_S32 MI_AO_Disable(MI_AUDIO_DEV AoDevId)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_U32 u32ChnIdx;

    MI_AO_CHECK_DEVID(AoDevId);

    MI_AO_LOCK_DEV(AoDevId);

    if (FALSE == _gastAoDevInfoUsr[AoDevId].bDevEnable)
    {
        goto UNLOCK_AND_RETURN;
    }

    for (u32ChnIdx = 0; u32ChnIdx < MI_AO_CHN_NUM_MAX; u32ChnIdx++)
    {
        if (TRUE == _gastAoDevInfoUsr[AoDevId].astChanInfo[u32ChnIdx].bChanEnable)
        {
            DBG_ERR(3348, "Dev%d Chn%d is enable.\n", AoDevId, u32ChnIdx);
            s32Ret = MI_AO_ERR_BUSY;
            goto UNLOCK_AND_RETURN;
        }
    }

    s32Ret = MI_SYSCALL(MI_AO_DISABLE, &AoDevId);
    if (MI_SUCCESS == s32Ret)
    {
        _gastAoDevInfoUsr[AoDevId].bDevEnable = FALSE;
    }

UNLOCK_AND_RETURN:
    MI_AO_UNLOCK_DEV(AoDevId);

    return s32Ret;
}
EXPORT_SYMBOL(MI_AO_Disable);

MI_S32 MI_AO_EnableChn(MI_AUDIO_DEV AoDevId, MI_AO_CHN AoChn)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_AO_EnableChn_t stEnableChn;
    MI_AO_DisableChn_t stDisableChn;
    CamOsTimespec_t cts;
    MI_BOOL bInitSuccess = TRUE;

    MI_AO_CHECK_DEVID(AoDevId);
    MI_AO_CHECK_CHNID(AoChn);

    MI_AO_LOCK_CHN(AoDevId, AoChn);

    if (TRUE != _gastAoDevInfoUsr[AoDevId].bDevEnable)
    {
        DBG_ERR(3395, "Dev%d has not been enabled.\n", AoDevId);
        s32Ret = MI_AO_ERR_NOT_ENABLED;
        goto UNLOCK_AND_RETURN;
    }

    if (TRUE == _gastAoDevInfoUsr[AoDevId].astChanInfo[AoChn].bChanEnable)
    {
        s32Ret = MI_SUCCESS;
        goto UNLOCK_AND_RETURN;
    }

    memset(&stEnableChn, 0, sizeof(MI_AO_EnableChn_t));
    stEnableChn.AoDevId = AoDevId;
    stEnableChn.AoChn = AoChn;
    s32Ret = MI_SYSCALL(MI_AO_ENABLE_CHN, &stEnableChn);
    if (MI_SUCCESS == s32Ret)
    {
        _MI_AO_QueueInit(&_gastAoDevInfoUsr[AoDevId].astChanInfo[AoChn].stChnOutputQueue, MI_AO_USR_BUFF_SIZE);
        _gastAoDevInfoUsr[AoDevId].astChanInfo[AoChn].pu8InputBuff  = (MI_U8 *)CamOsMemAlloc(MI_AO_USR_BUFF_SIZE);
        _gastAoDevInfoUsr[AoDevId].astChanInfo[AoChn].pu8OutputBuff = (MI_U8 *)CamOsMemAlloc(MI_AO_USR_BUFF_SIZE);
        if ((NULL != _gastAoDevInfoUsr[AoDevId].astChanInfo[AoChn].pu8InputBuff) && (NULL != _gastAoDevInfoUsr[AoDevId].astChanInfo[AoChn].pu8OutputBuff))
        {
            CamOsGetTimeOfDay(&cts);
            _gastAoDevInfoUsr[AoDevId].astChanInfo[AoChn].u64StartTime             = cts.nSec;
            _gastAoDevInfoUsr[AoDevId].astChanInfo[AoChn].stAoSendDataInfo.AoDevId = AoDevId;
            _gastAoDevInfoUsr[AoDevId].astChanInfo[AoChn].stAoSendDataInfo.AoChn   = AoChn;
            _gastAoDevInfoUsr[AoDevId].astChanInfo[AoChn].u64GetTotalSize          = 0;
            _gastAoDevInfoUsr[AoDevId].astChanInfo[AoChn].bChanEnable              = TRUE;
            _gastAoDevInfoUsr[AoDevId].astChanInfo[AoChn].s32ChnId                 = AoChn;
            _gastAoDevInfoUsr[AoDevId].astChanInfo[AoChn].bPortEnable              = TRUE;
        }
        else
        {
            bInitSuccess = FALSE;
            _MI_AO_QueueDeinit(&_gastAoDevInfoUsr[AoDevId].astChanInfo[AoChn].stChnOutputQueue);
            if (NULL != _gastAoDevInfoUsr[AoDevId].astChanInfo[AoChn].pu8InputBuff)
            {
                CamOsMemRelease(_gastAoDevInfoUsr[AoDevId].astChanInfo[AoChn].pu8InputBuff);
                _gastAoDevInfoUsr[AoDevId].astChanInfo[AoChn].pu8InputBuff = NULL;
            }
            if (NULL != _gastAoDevInfoUsr[AoDevId].astChanInfo[AoChn].pu8OutputBuff)
            {
                CamOsMemRelease(_gastAoDevInfoUsr[AoDevId].astChanInfo[AoChn].pu8OutputBuff);
                _gastAoDevInfoUsr[AoDevId].astChanInfo[AoChn].pu8OutputBuff = NULL;
            }
            DBG_ERR(3478, "Enable chn fail!!!\n");
        }
    }
    else
    {
        DBG_ERR(3497, "Dev%d Chn%d failed to enable channel!!! error number:0x%x!!!\n", AoDevId, AoChn, s32Ret);
    }

    if (FALSE == bInitSuccess)
    {
        memset(&stDisableChn, 0, sizeof(MI_AO_DisableChn_t));
        stDisableChn.AoDevId = AoDevId;
        stDisableChn.AoChn   = AoChn;
        s32Ret = MI_SYSCALL(MI_AO_DISABLE_CHN, &stDisableChn);
        if (MI_SUCCESS != s32Ret)
        {
            DBG_ERR(3510, "Dev%d Chn%d failed to disable channel in impl!!! error number:0x%x!!!\n", AoDevId, AoChn, s32Ret);
        }
        s32Ret = MI_AO_ERR_NOMEM;
    }

UNLOCK_AND_RETURN:
    MI_AO_UNLOCK_CHN(AoDevId, AoChn);

    return s32Ret;
}
EXPORT_SYMBOL(MI_AO_EnableChn);

MI_S32 MI_AO_DisableChn(MI_AUDIO_DEV AoDevId, MI_AO_CHN AoChn)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_AO_DisableChn_t stDisableChn;

    MI_AO_CHECK_DEVID(AoDevId);
    MI_AO_CHECK_CHNID(AoChn);

    MI_AO_LOCK_CHN(AoDevId, AoChn);

    if (TRUE != _gastAoDevInfoUsr[AoDevId].bDevEnable)
    {
        DBG_ERR(3530, "Dev%d has not been enabled.\n", AoDevId);
        s32Ret = MI_AO_ERR_NOT_ENABLED;
        goto UNLOCK_AND_RETURN;
    }

    if (FALSE == _gastAoDevInfoUsr[AoDevId].astChanInfo[AoChn].bChanEnable)
    {
        s32Ret = MI_SUCCESS;
        goto UNLOCK_AND_RETURN;
    }

    memset(&stDisableChn, 0, sizeof(MI_AO_DisableChn_t));
    stDisableChn.AoDevId = AoDevId;
    stDisableChn.AoChn = AoChn;
    s32Ret = MI_SYSCALL(MI_AO_DISABLE_CHN, &stDisableChn);
    if (MI_SUCCESS == s32Ret)
    {
        _MI_AO_QueueDeinit(&_gastAoDevInfoUsr[AoDevId].astChanInfo[AoChn].stChnOutputQueue);
        if (NULL != _gastAoDevInfoUsr[AoDevId].astChanInfo[AoChn].pu8InputBuff)
        {
            CamOsMemRelease(_gastAoDevInfoUsr[AoDevId].astChanInfo[AoChn].pu8InputBuff);
            _gastAoDevInfoUsr[AoDevId].astChanInfo[AoChn].pu8InputBuff = NULL;
        }
        if (NULL != _gastAoDevInfoUsr[AoDevId].astChanInfo[AoChn].pu8OutputBuff)
        {
            CamOsMemRelease(_gastAoDevInfoUsr[AoDevId].astChanInfo[AoChn].pu8OutputBuff);
            _gastAoDevInfoUsr[AoDevId].astChanInfo[AoChn].pu8OutputBuff = NULL;
        }
        _gastAoDevInfoUsr[AoDevId].astChanInfo[AoChn].bChanEnable = FALSE;
        _gastAoDevInfoUsr[AoDevId].astChanInfo[AoChn].bPortEnable = FALSE;
    }
    else
    {
        DBG_ERR(3586, "Dev%d Chn%d failed to disable channel!!! error number:0x%x!!!\n", AoDevId, AoChn, s32Ret);
    }

UNLOCK_AND_RETURN:
    MI_AO_UNLOCK_CHN(AoDevId, AoChn);

    return s32Ret;
}
EXPORT_SYMBOL(MI_AO_DisableChn);

MI_S32 MI_AO_SendFrame(MI_AUDIO_DEV AoDevId, MI_AO_CHN AoChn, MI_AUDIO_Frame_t *pstData, MI_S32 s32MilliSec)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_U32 u32LenPerChanl;
    _MI_AO_QueueInfo_t *pstChnOutputQueue;
    MI_AO_AdecConfig_t *pstAoAdecInfo;
    _MI_AO_QueueInfo_t *pstAdecInputQueue;
    _MI_AO_QueueInfo_t *pstSrcInputQueue;
    _MI_AO_QueueInfo_t *pstVqeInputQueue;
    MI_BOOL bResampleEnable;
    MI_BOOL bAdecEnable;
    MI_BOOL bVqeEnable;
    MI_BOOL bNoBuff = FALSE;
    MI_U32 u32EstimatedTotalDataSize = 0;
    MI_U32 u32EstimatedChnQueueSize  = 0;
    MI_U32 u32EstimatedAdecQueueSize = 0;
    MI_U32 u32EstimatedSrcQueueSize  = 0;
    MI_U32 u32EstimatedVqeQueueSize  = 0;
    MI_U32 u32AdecUnit;
    MI_U32 u32SrcUnit;
    MI_S32 s32GetSize      = 0;
    MI_S32 s32BitwidthByte = 0;
    MI_U16 u16ChanlNum;
    MI_BOOL bHaveEnoughSize = FALSE;
    MI_AO_ChnState_t stStatus;
    MI_S32 s32CheckTimes   = 0;
    MI_BOOL bBlockEndless  = FALSE;

    MI_AO_CHECK_DEVID(AoDevId);
    MI_AO_CHECK_CHNID(AoChn);
    MI_AO_CHECK_POINTER(pstData);

    MI_AO_LOCK_CHN(AoDevId, AoChn);

    if (TRUE != _gastAoDevInfoUsr[AoDevId].bDevEnable)
    {
        DBG_ERR(3642, "Dev is disable!!!\n");
        s32Ret = MI_AO_ERR_NOT_ENABLED;
        goto UNLOCK_AND_RETURN;
    }

    if (TRUE != _gastAoDevInfoUsr[AoDevId].astChanInfo[AoChn].bChanEnable)
    {
        DBG_ERR(3649, "Chn is disable!!!\n");
        s32Ret = MI_AO_ERR_NOT_ENABLED;
        goto UNLOCK_AND_RETURN;
    }

    if ((0 == pstData->u32Len) || (pstData->u32Len > MI_AO_USR_BUFF_SIZE))
    {
        DBG_ERR(3656, "pstData->u32Len is error, pstData->u32Len[%d], range(0,%d].\n", pstData->u32Len, MI_AO_USR_BUFF_SIZE);
        s32Ret = MI_AO_ERR_ILLEGAL_PARAM;
        goto UNLOCK_AND_RETURN;
    }

    if (s32MilliSec < -1)
    {
        DBG_ERR(3663, "The timeout param is illegal!!!!\n");
        s32Ret = MI_AO_ERR_ILLEGAL_PARAM;
        goto UNLOCK_AND_RETURN;
    }

    u32LenPerChanl      = pstData->u32Len;
    pstData->eBitwidth  = _gastAoDevInfoUsr[AoDevId].stDevAttr.eBitwidth;
    pstData->eSoundmode = _gastAoDevInfoUsr[AoDevId].stDevAttr.eSoundmode;

    bResampleEnable   = _gastAoDevInfoUsr[AoDevId].astChanInfo[AoChn].bResampleEnable;
    bAdecEnable       = _gastAoDevInfoUsr[AoDevId].astChanInfo[AoChn].bAdecEnable;
    bVqeEnable        = _gastAoDevInfoUsr[AoDevId].astChanInfo[AoChn].bVqeEnable;
    pstAoAdecInfo     = &_gastAoDevInfoUsr[AoDevId].astChanInfo[AoChn].stAoAdecConfig;
    pstAdecInputQueue = &_gastAoDevInfoUsr[AoDevId].astChanInfo[AoChn].stAdecInputQueue;
    pstSrcInputQueue  = &_gastAoDevInfoUsr[AoDevId].astChanInfo[AoChn].stSrcInputQueue;
    pstVqeInputQueue  = &_gastAoDevInfoUsr[AoDevId].astChanInfo[AoChn].stVqeInputQueue;
    pstChnOutputQueue = &_gastAoDevInfoUsr[AoDevId].astChanInfo[AoChn].stChnOutputQueue;

    if (-1 == s32MilliSec)
    {
        bBlockEndless = TRUE;
    }
    else
    {
        if (s32MilliSec < MI_AO_CHECK_INTERVAL_MS)
        {
            bBlockEndless = FALSE;
            s32CheckTimes = 1;
        }
        else
        {
            s32CheckTimes = s32MilliSec / MI_AO_CHECK_INTERVAL_MS;
            bBlockEndless = FALSE;
        }
    }

    u16ChanlNum = _gastAoDevInfoUsr[AoDevId].stDevAttr.u32ChnCnt;
    u32EstimatedTotalDataSize = u32LenPerChanl;

    if (bAdecEnable)
    {
        u32EstimatedAdecQueueSize = pstAdecInputQueue->s32Size + u32EstimatedTotalDataSize;
        if (u32EstimatedAdecQueueSize > pstAdecInputQueue->s32Max)
        {
            bNoBuff                   = TRUE;
            u32EstimatedAdecQueueSize = pstAdecInputQueue->s32Size;
        }

        if ((E_MI_AUDIO_ADEC_TYPE_G711A == pstAoAdecInfo->eAdecType) || (E_MI_AUDIO_ADEC_TYPE_G711U == pstAoAdecInfo->eAdecType))
        {
            if (u32EstimatedAdecQueueSize >= MI_AO_SEND_FRAME_MAX_SIZE)
            {
                u32EstimatedTotalDataSize = MI_AO_SEND_FRAME_MAX_SIZE * 2;
            }
            else
            {
                u32EstimatedTotalDataSize = u32EstimatedAdecQueueSize * 2;
            }
        }
        else if (E_MI_AUDIO_ADEC_TYPE_G726 == pstAoAdecInfo->eAdecType)
        {
            u32AdecUnit = MI_AO_G726_UNIT;
            if (u32EstimatedAdecQueueSize < u32AdecUnit)
            {
                u32EstimatedTotalDataSize = 0;
            }
            else
            {
                if (u32EstimatedAdecQueueSize > MI_AO_G726_MAX_SIZE)
                {
                    s32GetSize = MI_AO_G726_MAX_SIZE;
                }
                else
                {
                    s32GetSize = u32EstimatedAdecQueueSize - u32EstimatedAdecQueueSize % u32AdecUnit;
                }

                if (E_MI_AUDIO_G726_MODE_16 == pstAoAdecInfo->stAdecG726Cfg.eG726Mode)
                {
                    u32EstimatedTotalDataSize = (MI_U32)s32GetSize / 2 * 16;
                }
                else if (E_MI_AUDIO_G726_MODE_24 == pstAoAdecInfo->stAdecG726Cfg.eG726Mode)
                {
                    u32EstimatedTotalDataSize = (MI_U32)s32GetSize / 3 * 16;
                }
                else if (E_MI_AUDIO_G726_MODE_32 == pstAoAdecInfo->stAdecG726Cfg.eG726Mode)
                {
                    u32EstimatedTotalDataSize = (MI_U32)s32GetSize / 4 * 16;
                }
                else if (E_MI_AUDIO_G726_MODE_40 == pstAoAdecInfo->stAdecG726Cfg.eG726Mode)
                {
                    u32EstimatedTotalDataSize = (MI_U32)s32GetSize / 5 * 16;
                }
            }
        }
    }

    if (bResampleEnable)
    {
        u32EstimatedSrcQueueSize = pstSrcInputQueue->s32Size + u32EstimatedTotalDataSize;
        if (u32EstimatedSrcQueueSize > pstSrcInputQueue->s32Max)
        {
            bNoBuff                  = TRUE;
            u32EstimatedSrcQueueSize = pstSrcInputQueue->s32Size;
        }

        MI_AO_TRANS_BITWIDTH_TO_BYTE(3785, pstData->eBitwidth, s32BitwidthByte);
        u16ChanlNum = _gastAoDevInfoUsr[AoDevId].stDevAttr.u32ChnCnt;
        u32SrcUnit = MI_AO_SRC_POINT_NUMBER * s32BitwidthByte * u16ChanlNum;
        if (u32EstimatedSrcQueueSize >= u32SrcUnit)
        {
            u32EstimatedTotalDataSize = u32EstimatedSrcQueueSize / u32SrcUnit * MI_AO_SRC_POINT_NUMBER * u16ChanlNum * s32BitwidthByte * _gastAoDevInfoUsr[AoDevId].stDevAttr.eSamplerate
                                        / _gastAoDevInfoUsr[AoDevId].astChanInfo[AoChn].eInResampleRate;
        }
        else
        {
            u32EstimatedTotalDataSize = 0;
        }
    }

    if (bVqeEnable)
    {
        u32EstimatedVqeQueueSize = pstVqeInputQueue->s32Size + u32EstimatedTotalDataSize;
        if (u32EstimatedVqeQueueSize > pstVqeInputQueue->s32Max)
        {
            bNoBuff                  = TRUE;
            u32EstimatedVqeQueueSize = pstVqeInputQueue->s32Size;
        }

        MI_AO_TRANS_BITWIDTH_TO_BYTE(3809, pstData->eBitwidth, s32BitwidthByte);
        u16ChanlNum = _gastAoDevInfoUsr[AoDevId].stDevAttr.u32ChnCnt;
        u32SrcUnit = MI_AO_VQE_POINT_NUMBER * u16ChanlNum * s32BitwidthByte;
        u32EstimatedTotalDataSize = u32EstimatedVqeQueueSize / u32SrcUnit * u32SrcUnit;
    }

    u32EstimatedChnQueueSize = pstChnOutputQueue->s32Size + u32EstimatedTotalDataSize;
    if (u32EstimatedChnQueueSize > pstChnOutputQueue->s32Max)
    {
        bNoBuff                  = TRUE;
        u32EstimatedChnQueueSize = pstChnOutputQueue->s32Size;
    }

    bHaveEnoughSize = FALSE;
    while ((TRUE == bBlockEndless) || (s32CheckTimes-- >= 0))
    {
        s32Ret = MI_AO_QueryChnStat(AoDevId, AoChn, &stStatus);
        if (MI_SUCCESS != s32Ret)
        {
            goto UNLOCK_AND_RETURN;
        }

        if (1 == u16ChanlNum)
        {
            if ((u32EstimatedChnQueueSize + MI_AO_DMA_RESERVED_SIZE / 2) * 2 >= stStatus.u32ChnTotalNum)
            {
                DBG_ERR(3844, "Need size[%d] > total Dma buffer size[%d].\n", (u32EstimatedChnQueueSize + MI_AO_DMA_RESERVED_SIZE / 2) * 2, stStatus.u32ChnTotalNum);
                s32Ret = MI_AO_ERR_NOBUF;
                goto UNLOCK_AND_RETURN;
            }

            if ((u32EstimatedChnQueueSize + MI_AO_DMA_RESERVED_SIZE / 2) * 2 >= stStatus.u32ChnFreeNum)
            {
                if (s32CheckTimes >= 0)
                {
                    _MI_AO_mSleep(MI_AO_CHECK_INTERVAL_MS);
                }
            }
            else
            {
                bHaveEnoughSize = TRUE;
                break;
            }
        }
        else
        {
            if (u32EstimatedChnQueueSize + MI_AO_DMA_RESERVED_SIZE >= stStatus.u32ChnTotalNum)
            {
                DBG_ERR(3868, "Need size[%d] > total Dma buffer size[%d].\n", u32EstimatedChnQueueSize + MI_AO_DMA_RESERVED_SIZE, stStatus.u32ChnTotalNum);
                s32Ret = MI_AO_ERR_NOBUF;
                goto UNLOCK_AND_RETURN;
            }

            if (u32EstimatedChnQueueSize + MI_AO_DMA_RESERVED_SIZE >= stStatus.u32ChnFreeNum)
            {
                if (s32CheckTimes >= 0)
                {
                    _MI_AO_mSleep(MI_AO_CHECK_INTERVAL_MS);
                }
            }
            else
            {
                bHaveEnoughSize = TRUE;
                break;
            }
        }
    }

    if (FALSE == bHaveEnoughSize)
    {
        s32Ret = MI_AO_ERR_NOBUF;
        goto UNLOCK_AND_RETURN;
    }

    s32Ret = _MI_AO_QueueInsert(pstChnOutputQueue, (MI_U8 *)pstData->apVirAddr[0], u32LenPerChanl);
    if (MI_AO_ERR_BUF_FULL == s32Ret)
    {
        bNoBuff = TRUE;
    }

    s32Ret = _MI_AO_SendToChnInputPort(AoDevId, AoChn, pstChnOutputQueue, pstData, s32MilliSec, FALSE);
    if ((MI_SUCCESS == s32Ret) && bNoBuff)
    {
        s32Ret = MI_AO_ERR_NOBUF;
    }

UNLOCK_AND_RETURN:
    MI_AO_UNLOCK_CHN(AoDevId, AoChn);

    return s32Ret;
}
EXPORT_SYMBOL(MI_AO_SendFrame);

MI_S32 MI_AO_PauseChn(MI_AUDIO_DEV AoDevId, MI_AO_CHN AoChn)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_AO_PauseChn_t stPauseChn;

    MI_AO_CHECK_DEVID(AoDevId);
    MI_AO_CHECK_CHNID(AoChn);

    MI_AO_LOCK_CHN(AoDevId, AoChn);

    if (TRUE != _gastAoDevInfoUsr[AoDevId].bDevEnable)
    {
        DBG_ERR(4058, "Dev%d has not been enabled.\n", AoDevId);
        s32Ret = MI_AO_ERR_NOT_ENABLED;
        goto UNLOCK_AND_RETURN;
    }

    if (TRUE != _gastAoDevInfoUsr[AoDevId].astChanInfo[AoChn].bChanEnable)
    {
        DBG_ERR(4065, "Dev%d Chn%d has not been enabled.\n", AoDevId, AoChn);
        s32Ret = MI_AO_ERR_NOT_ENABLED;
        goto UNLOCK_AND_RETURN;
    }

    if (TRUE == _gastAoDevInfoUsr[AoDevId].astChanInfo[AoChn].bChanPause)
    {
        DBG_ERR(4072, "Dev%d Chn%d has been paused.\n", AoDevId, AoChn);
        s32Ret = MI_AO_ERR_NOT_PERM;
        goto UNLOCK_AND_RETURN;
    }

    memset(&stPauseChn, 0, sizeof(MI_AO_PauseChn_t));
    stPauseChn.AoDevId = AoDevId;
    stPauseChn.AoChn = AoChn;
    s32Ret = MI_SYSCALL(MI_AO_PAUSE_CHN, &stPauseChn);
    if (MI_SUCCESS != s32Ret)
    {
        DBG_ERR(4084, "Dev%d Chn%d failed to pause chn!!! error number:0x%x!!!\n", AoDevId, AoChn, s32Ret);
        goto UNLOCK_AND_RETURN;
    }
    _gastAoDevInfoUsr[AoDevId].astChanInfo[AoChn].bChanPause = TRUE;

UNLOCK_AND_RETURN:
    MI_AO_UNLOCK_CHN(AoDevId, AoChn);

    return s32Ret;
}
EXPORT_SYMBOL(MI_AO_PauseChn);

MI_S32 MI_AO_ResumeChn(MI_AUDIO_DEV AoDevId, MI_AO_CHN AoChn)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_AO_ResumeChn_t stResumeChn;

    MI_AO_CHECK_DEVID(AoDevId);
    MI_AO_CHECK_CHNID(AoChn);

    MI_AO_LOCK_CHN(AoDevId, AoChn);

    if (TRUE != _gastAoDevInfoUsr[AoDevId].bDevEnable)
    {
        DBG_ERR(4108, "Dev%d has not been enabled.\n", AoDevId);
        s32Ret = MI_AO_ERR_NOT_ENABLED;
        goto UNLOCK_AND_RETURN;
    }

    if (TRUE != _gastAoDevInfoUsr[AoDevId].astChanInfo[AoChn].bChanEnable)
    {
        DBG_ERR(4115, "Dev%d Chn%d has not been enabled.\n", AoDevId, AoChn);
        s32Ret = MI_AO_ERR_NOT_ENABLED;
        goto UNLOCK_AND_RETURN;
    }

    if (FALSE == _gastAoDevInfoUsr[AoDevId].astChanInfo[AoChn].bChanPause)
    {
        DBG_ERR(4122, "Dev%d Chn%d has been resumed.\n", AoDevId, AoChn);
        s32Ret = MI_AO_ERR_NOT_PERM;
        goto UNLOCK_AND_RETURN;
    }

    memset(&stResumeChn, 0, sizeof(MI_AO_ResumeChn_t));
    stResumeChn.AoDevId = AoDevId;
    stResumeChn.AoChn = AoChn;
    s32Ret = MI_SYSCALL(MI_AO_RESUME_CHN, &stResumeChn);
    if (MI_SUCCESS != s32Ret)
    {
        DBG_ERR(4133, "Dev%d Chn%d failed to resume chn!!! error number:0x%x!!!\n", AoDevId, AoChn, s32Ret);
        goto UNLOCK_AND_RETURN;
    }
    _gastAoDevInfoUsr[AoDevId].astChanInfo[AoChn].bChanPause = FALSE;

UNLOCK_AND_RETURN:
    MI_AO_UNLOCK_CHN(AoDevId, AoChn);

    return s32Ret;
}
EXPORT_SYMBOL(MI_AO_ResumeChn);

MI_S32 MI_AO_ClearChnBuf(MI_AUDIO_DEV AoDevId, MI_AO_CHN AoChn)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_AO_ClearChnBuf_t stClearChnBuf;

    MI_AO_CHECK_DEVID(AoDevId);
    MI_AO_CHECK_CHNID(AoChn);

    MI_AO_LOCK_CHN(AoDevId, AoChn);

    if (TRUE != _gastAoDevInfoUsr[AoDevId].bDevEnable)
    {
        DBG_ERR(4161, "Dev%d has not been enabled.\n", AoDevId);
        s32Ret = MI_AO_ERR_NOT_ENABLED;
        goto UNLOCK_AND_RETURN;
    }

    if (TRUE != _gastAoDevInfoUsr[AoDevId].astChanInfo[AoChn].bChanEnable)
    {
        DBG_ERR(4168, "Dev%d Chn%d has not been enabled.\n", AoDevId, AoChn);
        s32Ret = MI_AO_ERR_NOT_ENABLED;
        goto UNLOCK_AND_RETURN;
    }

    memset(&stClearChnBuf, 0, sizeof(MI_AO_ClearChnBuf_t));
    stClearChnBuf.AoDevId = AoDevId;
    stClearChnBuf.AoChn = AoChn;
    s32Ret = MI_SYSCALL(MI_AO_CLEAR_CHN_BUF, &stClearChnBuf);
    if (MI_SUCCESS == s32Ret)
    {
        _MI_AO_QueueClear(&_gastAoDevInfoUsr[AoDevId].astChanInfo[AoChn].stAdecInputQueue);
        _MI_AO_QueueClear(&_gastAoDevInfoUsr[AoDevId].astChanInfo[AoChn].stChnOutputQueue);
        _MI_AO_QueueClear(&_gastAoDevInfoUsr[AoDevId].astChanInfo[AoChn].stSrcInputQueue);
        _MI_AO_QueueClear(&_gastAoDevInfoUsr[AoDevId].astChanInfo[AoChn].stVqeInputQueue);
    }
    else
    {
        DBG_ERR(4191, "Dev%d Chn%d failed to clear chn buffer!!! error number:0x%x!!!\n", AoDevId, AoChn, s32Ret);
    }

UNLOCK_AND_RETURN:
    MI_AO_UNLOCK_CHN(AoDevId, AoChn);

    return s32Ret;
}
EXPORT_SYMBOL(MI_AO_ClearChnBuf);

MI_S32 MI_AO_QueryChnStat(MI_AUDIO_DEV AoDevId, MI_AO_CHN AoChn, MI_AO_ChnState_t *pstStatus)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_AO_QueryChnStat_t stQueryChnStat;

    MI_AO_CHECK_DEVID(AoDevId);
    MI_AO_CHECK_CHNID(AoChn);
    MI_AO_CHECK_POINTER(pstStatus);

    if (TRUE != _gastAoDevInfoUsr[AoDevId].bDevEnable)
    {
        DBG_ERR(4210, "Dev%d has not been enabled.\n", AoDevId);
        s32Ret = MI_AO_ERR_NOT_ENABLED;
        goto UNLOCK_AND_RETURN;
    }

    if (TRUE != _gastAoDevInfoUsr[AoDevId].astChanInfo[AoChn].bChanEnable)
    {
        DBG_ERR(4217, "Dev%d Chn%d has not been enabled.\n", AoDevId, AoChn);
        s32Ret = MI_AO_ERR_NOT_ENABLED;
        goto UNLOCK_AND_RETURN;
    }

    memset(&stQueryChnStat, 0, sizeof(MI_AO_QueryChnStat_t));
    stQueryChnStat.AoDevId = AoDevId;
    stQueryChnStat.AoChn = AoChn;
    s32Ret = MI_SYSCALL(MI_AO_QUERY_CHN_STAT, &stQueryChnStat);
    if (MI_SUCCESS == s32Ret)
    {
        memcpy(pstStatus, &stQueryChnStat.stStatus, sizeof(MI_AO_ChnState_t));
    }
    else
    {
        DBG_ERR(4233, "Dev%d Chn%d failed to get dma buffer info!!! error number:0x%x!!!\n", AoDevId, AoChn, s32Ret);
    }

UNLOCK_AND_RETURN:
    return s32Ret;
}
EXPORT_SYMBOL(MI_AO_QueryChnStat);

MI_S32 MI_AO_SetVolume(MI_AUDIO_DEV AoDevId, MI_S32 s32VolumeDb)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_AO_SetVolume_t stSetVolume;

    MI_AO_CHECK_DEVID(AoDevId);

    if (TRUE != _gastAoDevInfoUsr[AoDevId].bDevEnable)
    {
        DBG_ERR(4270, "Dev%d has not been enabled.\n", AoDevId);
        return MI_AO_ERR_NOT_ENABLED;
    }

    if ((s32VolumeDb < -60) || (s32VolumeDb > 30))
    {
        DBG_ERR(4277, "s32VolumeDb is out of range!!!\n Ao [-60, 30].\n");
        return MI_AO_ERR_ILLEGAL_PARAM;
    }

    memset(&stSetVolume, 0, sizeof(MI_AO_SetVolume_t));
    stSetVolume.AoDevId = AoDevId;
    stSetVolume.s32VolumeDb = s32VolumeDb;
    s32Ret = MI_SYSCALL(MI_AO_SET_VOLUME, &stSetVolume);
    if (MI_SUCCESS != s32Ret)
    {
        DBG_ERR(4288, "Dev%d failed to set valume!!! error number:0x%x!!!\n", AoDevId, s32Ret);
    }

    return s32Ret;
}
EXPORT_SYMBOL(MI_AO_SetVolume);

MI_S32 MI_AO_GetVolume(MI_AUDIO_DEV AoDevId, MI_S32 *ps32VolumeDb)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_AO_GetVolume_t stGetVolume;

    MI_AO_CHECK_DEVID(AoDevId);
    MI_AO_CHECK_POINTER(ps32VolumeDb);

    if (TRUE != _gastAoDevInfoUsr[AoDevId].bDevEnable)
    {
        DBG_ERR(4307, "Dev%d has not been enabled.\n", AoDevId);
        return MI_AO_ERR_NOT_ENABLED;
    }

    memset(&stGetVolume, 0, sizeof(MI_AO_GetVolume_t));
    stGetVolume.AoDevId = AoDevId;
    s32Ret = MI_SYSCALL(MI_AO_GET_VOLUME, &stGetVolume);
    if (MI_SUCCESS == s32Ret)
    {
        *ps32VolumeDb = stGetVolume.s32VolumeDb;
    }
    else
    {
        DBG_ERR(4322, "Dev%d failed to get valume!!! error number:0x%x!!!\n", AoDevId, s32Ret);
    }

    return s32Ret;
}
EXPORT_SYMBOL(MI_AO_GetVolume);

MI_S32 MI_AO_SetMute(MI_AUDIO_DEV AoDevId, MI_BOOL bEnable)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_AO_SetMute_t stSetMute;

    MI_AO_CHECK_DEVID(AoDevId);

    if (TRUE != _gastAoDevInfoUsr[AoDevId].bDevEnable)
    {
        DBG_ERR(4340, "Dev%d has not been enabled.\n", AoDevId);
        s32Ret = MI_AO_ERR_NOT_ENABLED;
        goto UNLOCK_AND_RETURN;
    }

    memset(&stSetMute, 0, sizeof(MI_AO_SetMute_t));
    stSetMute.AoDevId = AoDevId;
    stSetMute.bEnable = bEnable;
    s32Ret = MI_SYSCALL(MI_AO_SET_MUTE, &stSetMute);
    if (MI_SUCCESS != s32Ret)
    {
        DBG_ERR(4352, "Dev%d failed to set mute!!! error number:0x%x!!!\n", AoDevId, s32Ret);
    }

UNLOCK_AND_RETURN:

    return s32Ret;
}
EXPORT_SYMBOL(MI_AO_SetMute);

MI_S32 MI_AO_GetMute(MI_AUDIO_DEV AoDevId, MI_BOOL *pbEnable)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_AO_GetMute_t stGetMute;

    MI_AO_CHECK_DEVID(AoDevId);
    MI_AO_CHECK_POINTER(pbEnable);

    if (TRUE != _gastAoDevInfoUsr[AoDevId].bDevEnable)
    {
        DBG_ERR(4371, "Dev%d has not been enabled.\n", AoDevId);
        s32Ret = MI_AO_ERR_NOT_ENABLED;
        goto UNLOCK_AND_RETURN;
    }

    memset(&stGetMute, 0, sizeof(MI_AO_GetMute_t));
    stGetMute.AoDevId = AoDevId;
    s32Ret = MI_SYSCALL(MI_AO_GET_MUTE, &stGetMute);
    if (MI_SUCCESS == s32Ret)
    {
        *pbEnable = stGetMute.bEnable;
    }
    else
    {
        DBG_ERR(4385, "Dev%d failed to get mute!!! error number:0x%x!!!\n", AoDevId, s32Ret);
    }

UNLOCK_AND_RETURN:

    return s32Ret;
}
EXPORT_SYMBOL(MI_AO_GetMute);

MI_S32 MI_AO_ClrPubAttr(MI_AUDIO_DEV AoDevId)
{
    MI_S32 s32Ret = MI_SUCCESS;

    MI_AO_CHECK_DEVID(AoDevId);

    MI_AO_LOCK_DEV(AoDevId);

    if (FALSE != _gastAoDevInfoUsr[AoDevId].bDevEnable)
    {
        DBG_ERR(4403, "Dev%d has been enable!!!\n", AoDevId);
        s32Ret = MI_AO_ERR_NOT_ENABLED;
        goto UNLOCK_AND_RETURN;
    }

    s32Ret = MI_SYSCALL(MI_AO_CLR_PUB_ATTR, &AoDevId);
    if (MI_SUCCESS != s32Ret)
    {
        DBG_ERR(4411, "Dev%d failed to clear pub attr!!! error number:0x%x!!!\n", AoDevId, s32Ret);
    }

UNLOCK_AND_RETURN:
    MI_AO_UNLOCK_DEV(AoDevId);

    return s32Ret;
}
EXPORT_SYMBOL(MI_AO_ClrPubAttr);

MI_S32 MI_AO_GetAoStartPts(MI_AUDIO_DEV AoDevId, MI_U64 *pu64StartPts)
{
    DBG_ERR(4421, "This chip is not supported!!!\n");
    return MI_AO_ERR_NOT_SUPPORT;
}
EXPORT_SYMBOL(MI_AO_GetAoStartPts);

MI_S32 MI_AO_ReadAoData(MI_AUDIO_DEV AoDevId, MI_U8 *pu8Buff, MI_U32 u32Count)
{
    DBG_ERR(4427, "This chip is not supported!!!\n");
    return MI_AO_ERR_NOT_SUPPORT;
}
EXPORT_SYMBOL(MI_AO_ReadAoData);

MI_S32 MI_AO_LseekAoData(MI_AUDIO_DEV AoDevId, MI_S64 s64Offset, MI_S32 s32Origin)
{
    DBG_ERR(4433, "This chip is not supported!!!\n");
    return MI_AO_ERR_NOT_SUPPORT;
}
EXPORT_SYMBOL(MI_AO_LseekAoData);

MI_S32 MI_AO_SetChnParam(MI_AUDIO_DEV AoDevId, MI_AO_CHN AoChn, MI_AO_ChnParam_t *pstChnParam)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_AO_SetChnParam_t stSetChnParam;

    MI_AO_CHECK_DEVID(AoDevId);
    MI_AO_CHECK_CHNID(AoChn);

    if (TRUE != _gastAoDevInfoUsr[AoDevId].bDevEnable)
    {
        DBG_ERR(4473, "Device is not enable!!!\n");
        return MI_AO_ERR_NOT_ENABLED;
    }

    if (TRUE == pstChnParam->stChnGain.bEnableGainSet)
    {
        if ((pstChnParam->stChnGain.s16Gain < -60) || (pstChnParam->stChnGain.s16Gain > 30))
        {
            DBG_ERR(4484, "Gain only support -60~30dB!!!\n");
            return MI_AO_ERR_ILLEGAL_PARAM;
        }
    }

    memset(&stSetChnParam, 0, sizeof(MI_AO_SetChnParam_t));
    memcpy(&stSetChnParam.stChnParam, pstChnParam, sizeof(MI_AO_ChnParam_t));
    stSetChnParam.AoDevId = AoDevId;
    stSetChnParam.AoChn   = AoChn;
    s32Ret = MI_SYSCALL(MI_AO_SET_CHN_PARAM, &stSetChnParam);
    if (MI_SUCCESS != s32Ret)
    {
        DBG_ERR(4497, "Dev%d Chn%d failed to set channel paramter!!! error number:0x%x!!!\n", AoDevId, AoChn, s32Ret);
    }

    return s32Ret;
}
EXPORT_SYMBOL(MI_AO_SetChnParam);

MI_S32 MI_AO_GetChnParam(MI_AUDIO_DEV AoDevId, MI_AO_CHN AoChn, MI_AO_ChnParam_t *pstChnParam)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_AO_GetChnParam_t stGetChnParam;

    MI_AO_CHECK_DEVID(AoDevId);
    MI_AO_CHECK_CHNID(AoChn);
    MI_AO_CHECK_POINTER(pstChnParam);

    memset(&stGetChnParam, 0, sizeof(MI_AO_GetChnParam_t));
    stGetChnParam.AoDevId = AoDevId;
    stGetChnParam.AoChn = AoChn;
    s32Ret = MI_SYSCALL(MI_AO_GET_CHN_PARAM, &stGetChnParam);
    if (MI_SUCCESS == s32Ret)
    {
        memcpy(pstChnParam, &stGetChnParam.stChnParam, sizeof(MI_AO_ChnParam_t));
    }
    else
    {
        DBG_ERR(4526, "Dev%d Chn%d failed to get channel paramter!!! error number:0x%x!!!\n", AoDevId, AoChn, s32Ret);
    }

    return s32Ret;
}
EXPORT_SYMBOL(MI_AO_GetChnParam);

MI_S32 MI_AO_SetSrcGain(MI_AUDIO_DEV AoDevId, MI_S32 s32VolumeDb)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_AO_SetSrcGain_t stSetSrcGain;

    MI_AO_CHECK_DEVID(AoDevId);

    if (TRUE != _gastAoDevInfoUsr[AoDevId].bDevEnable)
    {
        DBG_ERR(4543, "Dev%d has not been enabled.\n", AoDevId);
        s32Ret = MI_AO_ERR_NOT_ENABLED;
        goto UNLOCK_AND_RETURN;
    }

    if ((s32VolumeDb < -60) || (s32VolumeDb > 30))
    {
        DBG_ERR(4550, "s32VolumeDb is out of range!!!\n Ao [-60, 30].\n");
        s32Ret = MI_AO_ERR_ILLEGAL_PARAM;
        goto UNLOCK_AND_RETURN;
    }

    memset(&stSetSrcGain, 0, sizeof(MI_AO_SetSrcGain_t));
    stSetSrcGain.AoDevId = AoDevId;
    stSetSrcGain.s32VolumeDb = s32VolumeDb;
    s32Ret = MI_SYSCALL(MI_AO_SET_SRC_GAIN, &stSetSrcGain);
    if (MI_SUCCESS != s32Ret)
    {
        DBG_ERR(4561, "Dev%d failed to set src gain!!! error number:0x%x!!!\n", AoDevId, s32Ret);
    }

UNLOCK_AND_RETURN:

    return s32Ret;
}
EXPORT_SYMBOL(MI_AO_SetSrcGain);

MI_S32 MI_AO_Init(void)
{
    return MI_SYSCALL(MI_AO_INIT, NULL);
}
EXPORT_SYMBOL(MI_AO_Init);

MI_S32 MI_AO_DeInit(void)
{
    return MI_SYSCALL(MI_AO_DEINIT, NULL);
}
EXPORT_SYMBOL(MI_AO_DeInit);

MI_S32 MI_AO_EnableReSmp(MI_AUDIO_DEV AoDevId, MI_AO_CHN AoChn, MI_AUDIO_SampleRate_e eInSampleRate)
{
    MI_S32 s32Ret = MI_SUCCESS;

    MI_AO_CHECK_DEVID(AoDevId);
    MI_AO_CHECK_CHNID(AoChn);
    BUG_ON((E_MI_AUDIO_SAMPLE_RATE_8000 != eInSampleRate) && (E_MI_AUDIO_SAMPLE_RATE_16000 != eInSampleRate) && (E_MI_AUDIO_SAMPLE_RATE_32000 != eInSampleRate) && (E_MI_AUDIO_SAMPLE_RATE_48000 != eInSampleRate));

    MI_AO_LOCK_CHN(AoDevId, AoChn);

    if ((E_MI_AUDIO_SAMPLE_RATE_8000 != _gastAoDevInfoUsr[AoDevId].stDevAttr.eSamplerate) && (E_MI_AUDIO_SAMPLE_RATE_16000 != _gastAoDevInfoUsr[AoDevId].stDevAttr.eSamplerate) && (E_MI_AUDIO_SAMPLE_RATE_32000 != _gastAoDevInfoUsr[AoDevId].stDevAttr.eSamplerate) && (E_MI_AUDIO_SAMPLE_RATE_48000 != _gastAoDevInfoUsr[AoDevId].stDevAttr.eSamplerate))
    {
        DBG_ERR(4617, "Device Sample Rate is illegal = %u.\n", _gastAoDevInfoUsr[AoDevId].stDevAttr.eSamplerate);
        s32Ret = MI_AO_ERR_ILLEGAL_PARAM;
        goto UNLOCK_AND_RETURN;
    }

    if (eInSampleRate == _gastAoDevInfoUsr[AoDevId].stDevAttr.eSamplerate)
    {
        DBG_ERR(4624, "Don't need to resample!!!\n");
        s32Ret = MI_AO_ERR_ILLEGAL_PARAM;
        goto UNLOCK_AND_RETURN;
    }

    if (TRUE != _gastAoDevInfoUsr[AoDevId].bDevEnable)
    {
        DBG_ERR(4631, "Dev%d has not been enable!!!\n", AoDevId);
        s32Ret = MI_AO_ERR_NOT_ENABLED;
        goto UNLOCK_AND_RETURN;
    }

    if (TRUE != _gastAoDevInfoUsr[AoDevId].astChanInfo[AoChn].bChanEnable)
    {
        DBG_ERR(4638, "Dev%d Chn%d has not been enable!!!\n", AoDevId, AoChn);
        s32Ret = MI_AO_ERR_NOT_ENABLED;
        goto UNLOCK_AND_RETURN;
    }

    if (TRUE == _gastAoDevInfoUsr[AoDevId].astChanInfo[AoChn].bResampleEnable)
    {
        DBG_ERR(4645, "Dev%d Chn%d has been enable resample!!!\n", AoDevId, AoChn);
        s32Ret = MI_AO_ERR_NOT_PERM;
        goto UNLOCK_AND_RETURN;
    }

    DBG_ERR(4719, "Kernel mode not support!!!\n");
    s32Ret = MI_AO_ERR_NOT_SUPPORT;

UNLOCK_AND_RETURN:
    MI_AO_UNLOCK_CHN(AoDevId, AoChn);

    return s32Ret;
}
EXPORT_SYMBOL(MI_AO_EnableReSmp);

MI_S32 MI_AO_DisableReSmp(MI_AUDIO_DEV AoDevId, MI_AO_CHN AoChn)
{
    MI_S32 s32Ret = MI_SUCCESS;

    MI_AO_CHECK_DEVID(AoDevId);
    MI_AO_CHECK_CHNID(AoChn);

    MI_AO_LOCK_CHN(AoDevId, AoChn);

    if (TRUE != _gastAoDevInfoUsr[AoDevId].bDevEnable)
    {
        DBG_ERR(4759, "Dev%d has not been enabled.\n", AoDevId);
        s32Ret = MI_AO_ERR_NOT_ENABLED;
        goto UNLOCK_AND_RETURN;
    }

    if (TRUE != _gastAoDevInfoUsr[AoDevId].astChanInfo[AoChn].bChanEnable)
    {
        DBG_ERR(4766, "Dev%d Chn%d has not been enabled.\n", AoDevId, AoChn);
        s32Ret = MI_AO_ERR_NOT_ENABLED;
        goto UNLOCK_AND_RETURN;
    }

    if (FALSE == _gastAoDevInfoUsr[AoDevId].astChanInfo[AoChn].bResampleEnable)
    {
        s32Ret = MI_SUCCESS;
        goto UNLOCK_AND_RETURN;
    }

    DBG_ERR(4816, "Kernel mode not support!!!\n");
    s32Ret = MI_AO_ERR_NOT_SUPPORT;

UNLOCK_AND_RETURN:
    MI_AO_UNLOCK_CHN(AoDevId, AoChn);

    return s32Ret;
}
EXPORT_SYMBOL(MI_AO_DisableReSmp);

MI_S32 MI_AO_SetVqeAttr(MI_AUDIO_DEV AoDevId, MI_AO_CHN AoChn, MI_AO_VqeConfig_t *pstVqeConfig)
{
    MI_S32 s32Ret = MI_SUCCESS;

    MI_AO_CHECK_DEVID(AoDevId);
    MI_AO_CHECK_CHNID(AoChn);
    MI_AO_CHECK_POINTER(pstVqeConfig);

    MI_AO_LOCK_CHN(AoDevId, AoChn);

    if (TRUE != _gastAoDevInfoUsr[AoDevId].bDevEnable)
    {
        DBG_ERR(4885, "Dev%d has not been enabled.\n", AoDevId);
        s32Ret = MI_AO_ERR_NOT_ENABLED;
        goto UNLOCK_AND_RETURN;
    }

    if (TRUE != _gastAoDevInfoUsr[AoDevId].astChanInfo[AoChn].bChanEnable)
    {
        DBG_ERR(4892, "Dev%d Chn%d has not been enabled.\n", AoDevId, AoChn);
        s32Ret = MI_AO_ERR_NOT_ENABLED;
        goto UNLOCK_AND_RETURN;
    }

    if (FALSE != _gastAoDevInfoUsr[AoDevId].astChanInfo[AoChn].bVqeEnable)
    {
        DBG_ERR(4899, "Dev%d Chn%d has been enabled vqe.\n", AoDevId, AoChn);
        s32Ret = MI_AO_ERR_NOT_PERM;
        goto UNLOCK_AND_RETURN;
    }

    if (_gastAoDevInfoUsr[AoDevId].stDevAttr.eSamplerate != pstVqeConfig->s32WorkSampleRate)
    {
        DBG_ERR(4906, "Dev%d Chn%d Vqe worKing sample rate is deifferent from device sample rate.\n", AoDevId, AoChn);
        s32Ret = MI_AO_ERR_NOT_PERM;
        goto UNLOCK_AND_RETURN;
    }

    if ((TRUE == pstVqeConfig->bHpfOpen) && (E_MI_AUDIO_SAMPLE_RATE_8000 != pstVqeConfig->s32WorkSampleRate) && (E_MI_AUDIO_SAMPLE_RATE_16000 != pstVqeConfig->s32WorkSampleRate))
    {
        DBG_ERR(4916, "Hpf only supports 8/16K sampling rate!!!\n");
        s32Ret = MI_AO_ERR_ILLEGAL_PARAM;
        goto UNLOCK_AND_RETURN;
    }

    DBG_ERR(4941, "Kernel mode not support!!!\n");
    s32Ret = MI_AO_ERR_NOT_SUPPORT;

UNLOCK_AND_RETURN:
    MI_AO_UNLOCK_CHN(AoDevId, AoChn);

    return s32Ret;
}
EXPORT_SYMBOL(MI_AO_SetVqeAttr);

MI_S32 MI_AO_GetVqeAttr(MI_AUDIO_DEV AoDevId, MI_AO_CHN AoChn, MI_AO_VqeConfig_t *pstVqeConfig)
{
    MI_S32 s32Ret = MI_SUCCESS;

    MI_AO_CHECK_DEVID(AoDevId);
    MI_AO_CHECK_CHNID(AoChn);
    MI_AO_CHECK_POINTER(pstVqeConfig);

    MI_AO_LOCK_CHN(AoDevId, AoChn);

    if (TRUE != _gastAoDevInfoUsr[AoDevId].bDevEnable)
    {
        DBG_ERR(4965, "Dev%d has not been enabled.\n", AoDevId);
        s32Ret = MI_AO_ERR_NOT_ENABLED;
        goto UNLOCK_AND_RETURN;
    }

    DBG_ERR(4973, "Kernel mode not support!!!\n");
    s32Ret = MI_AO_ERR_NOT_SUPPORT;

UNLOCK_AND_RETURN:
    MI_AO_UNLOCK_CHN(AoDevId, AoChn);

    return s32Ret;
}
EXPORT_SYMBOL(MI_AO_GetVqeAttr);

MI_S32 MI_AO_EnableVqe(MI_AUDIO_DEV AoDevId, MI_AO_CHN AoChn)
{
    MI_S32 s32Ret = MI_SUCCESS;

    MI_AO_CHECK_DEVID(AoDevId);
    MI_AO_CHECK_CHNID(AoChn);

    MI_AO_LOCK_CHN(AoDevId, AoChn);

    if (TRUE != _gastAoDevInfoUsr[AoDevId].bDevEnable)
    {
        DBG_ERR(5003, "Dev%d has not been enabled.\n", AoDevId);
        s32Ret = MI_AO_ERR_NOT_ENABLED;
        goto UNLOCK_AND_RETURN;
    }

    if (TRUE != _gastAoDevInfoUsr[AoDevId].astChanInfo[AoChn].bChanEnable)
    {
        DBG_ERR(5010, "Dev%d Chn%d has not been enabled.\n", AoDevId, AoChn);
        s32Ret = MI_AO_ERR_NOT_ENABLED;
        goto UNLOCK_AND_RETURN;
    }

    if (TRUE != _gastAoDevInfoUsr[AoDevId].astChanInfo[AoChn].bVqeAttrSet)
    {
        DBG_ERR(5017, "Dev%d Chn%d has not been set vqe attribute.\n", AoDevId, AoChn);
        s32Ret = MI_AO_ERR_NOT_PERM;
        goto UNLOCK_AND_RETURN;
    }

    if (TRUE == _gastAoDevInfoUsr[AoDevId].astChanInfo[AoChn].bVqeEnable)
    {
        s32Ret = MI_SUCCESS;
        goto UNLOCK_AND_RETURN;
    }

    if ((E_MI_AUDIO_SAMPLE_RATE_8000 != _gastAoDevInfoUsr[AoDevId].stDevAttr.eSamplerate) && (E_MI_AUDIO_SAMPLE_RATE_16000 != _gastAoDevInfoUsr[AoDevId].stDevAttr.eSamplerate) && (E_MI_AUDIO_SAMPLE_RATE_48000 != _gastAoDevInfoUsr[AoDevId].stDevAttr.eSamplerate))
    {
        DBG_ERR(5033, "Only support 8/16/48K sample rate!!!\n");
        s32Ret = MI_AO_ERR_ILLEGAL_PARAM;
        goto UNLOCK_AND_RETURN;
    }

    DBG_ERR(5107, "Kernel mode not support!!!\n");
    s32Ret = MI_AO_ERR_NOT_SUPPORT;

UNLOCK_AND_RETURN:
    MI_AO_UNLOCK_CHN(AoDevId, AoChn);

    return s32Ret;
}
EXPORT_SYMBOL(MI_AO_EnableVqe);

MI_S32 MI_AO_DisableVqe(MI_AUDIO_DEV AoDevId, MI_AO_CHN AoChn)
{
    MI_S32 s32Ret = MI_SUCCESS;

    MI_AO_CHECK_DEVID(AoDevId);
    MI_AO_CHECK_CHNID(AoChn);

    MI_AO_LOCK_CHN(AoDevId, AoChn);

    if (TRUE != _gastAoDevInfoUsr[AoDevId].bDevEnable)
    {
        DBG_ERR(5148, "Dev%d has not been enabled.\n", AoDevId);
        s32Ret = MI_AO_ERR_NOT_ENABLED;
        goto UNLOCK_AND_RETURN;
    }

    if (TRUE != _gastAoDevInfoUsr[AoDevId].astChanInfo[AoChn].bChanEnable)
    {
        DBG_ERR(5155, "Dev%d Chn%d has not been enabled.\n", AoDevId, AoChn);
        s32Ret = MI_AO_ERR_NOT_ENABLED;
        goto UNLOCK_AND_RETURN;
    }

    if (TRUE != _gastAoDevInfoUsr[AoDevId].astChanInfo[AoChn].bVqeAttrSet)
    {
        DBG_ERR(5162, "Dev%d Chn%d has not been set vqe attribute.\n", AoDevId, AoChn);
        s32Ret = MI_AO_ERR_NOT_PERM;
        goto UNLOCK_AND_RETURN;
    }

    if (FALSE == _gastAoDevInfoUsr[AoDevId].astChanInfo[AoChn].bVqeEnable)
    {
        s32Ret = MI_SUCCESS;
        goto UNLOCK_AND_RETURN;
    }

    DBG_ERR(5216, "Kernel mode not support!!!\n");
    s32Ret = MI_AO_ERR_NOT_SUPPORT;

UNLOCK_AND_RETURN:
    MI_AO_UNLOCK_CHN(AoDevId, AoChn);

    return s32Ret;
}
EXPORT_SYMBOL(MI_AO_DisableVqe);

MI_S32 MI_AO_SetAdecAttr(MI_AUDIO_DEV AoDevId, MI_AO_CHN AoChn, MI_AO_AdecConfig_t *pstAdecConfig)
{
    MI_S32 s32Ret = MI_SUCCESS;

    MI_AO_CHECK_DEVID(AoDevId);
    MI_AO_CHECK_CHNID(AoChn);
    MI_AO_CHECK_POINTER(pstAdecConfig);

    MI_AO_LOCK_CHN(AoDevId, AoChn);

    if (pstAdecConfig->eAdecType >= E_MI_AUDIO_ADEC_TYPE_INVALID)
    {
        DBG_ERR(5247, "Invalid AdecType[%d], Dev[%d]Chn[%d]!!!\n", pstAdecConfig->eAdecType, AoDevId, AoChn);
        s32Ret = MI_AO_ERR_ILLEGAL_PARAM;
        goto UNLOCK_AND_RETURN;
    }

    if (TRUE != _gastAoDevInfoUsr[AoDevId].bDevEnable)
    {
        DBG_ERR(5254, "Dev%d has not been enable.\n", AoDevId);
        s32Ret = MI_AO_ERR_NOT_ENABLED;
        goto UNLOCK_AND_RETURN;
    }

    if (TRUE != _gastAoDevInfoUsr[AoDevId].astChanInfo[AoChn].bChanEnable)
    {
        DBG_ERR(5261, "Dev%d Chn%d has not been enabled.\n", AoDevId, AoChn);
        s32Ret = MI_AO_ERR_NOT_ENABLED;
        goto UNLOCK_AND_RETURN;
    }

    if (FALSE != _gastAoDevInfoUsr[AoDevId].astChanInfo[AoChn].bAdecEnable)
    {
        DBG_ERR(5268, "Dev%d Chn%d has been enabled adec.\n", AoDevId, AoChn);
        s32Ret = MI_AO_ERR_NOT_PERM;
        goto UNLOCK_AND_RETURN;
    }

    DBG_ERR(5291, "Kernel mode not support!!!\n");
    s32Ret = MI_AO_ERR_NOT_SUPPORT;

UNLOCK_AND_RETURN:
    MI_AO_UNLOCK_CHN(AoDevId, AoChn);

    return s32Ret;
}
EXPORT_SYMBOL(MI_AO_SetAdecAttr);

MI_S32 MI_AO_GetAdecAttr(MI_AUDIO_DEV AoDevId, MI_AO_CHN AoChn, MI_AO_AdecConfig_t *pstAdecConfig)
{
    MI_S32 s32Ret = MI_SUCCESS;

    MI_AO_CHECK_DEVID(AoDevId);
    MI_AO_CHECK_CHNID(AoChn);
    MI_AO_CHECK_POINTER(pstAdecConfig);

    MI_AO_LOCK_CHN(AoDevId, AoChn);

    if (TRUE != _gastAoDevInfoUsr[AoDevId].bDevEnable)
    {
        DBG_ERR(5315, "Dev%d has not been enable.\n", AoDevId);
        s32Ret = MI_AO_ERR_NOT_ENABLED;
        goto UNLOCK_AND_RETURN;
    }

    DBG_ERR(5324, "Kernel mode not support!!!\n");
    s32Ret = MI_AO_ERR_NOT_SUPPORT;

UNLOCK_AND_RETURN:
    MI_AO_UNLOCK_CHN(AoDevId, AoChn);

    return s32Ret;
}
EXPORT_SYMBOL(MI_AO_GetAdecAttr);

MI_S32 MI_AO_EnableAdec(MI_AUDIO_DEV AoDevId, MI_AO_CHN AoChn)
{
    MI_S32 s32Ret = MI_SUCCESS;

    MI_AO_CHECK_DEVID(AoDevId);
    MI_AO_CHECK_CHNID(AoChn);

    MI_AO_LOCK_CHN(AoDevId, AoChn);

    if (TRUE != _gastAoDevInfoUsr[AoDevId].bDevEnable)
    {
        DBG_ERR(5354, "Dev%d has not been enable.\n", AoDevId);
        s32Ret = MI_AO_ERR_NOT_ENABLED;
        goto UNLOCK_AND_RETURN;
    }

    if (TRUE != _gastAoDevInfoUsr[AoDevId].astChanInfo[AoChn].bChanEnable)
    {
        DBG_WRN(5361, "Dev%d Chn%d is not enable\n", AoDevId, AoChn);
        s32Ret = MI_AO_ERR_NOT_ENABLED;
        goto UNLOCK_AND_RETURN;
    }

    if (TRUE != _gastAoDevInfoUsr[AoDevId].astChanInfo[AoChn].bAdecAttrSet)
    {
        DBG_WRN(5368, "Dev%d Chn%d Adec Attr is not set\n", AoDevId, AoChn);
        s32Ret = MI_AO_ERR_NOT_PERM;
        goto UNLOCK_AND_RETURN;
    }

    if (TRUE == _gastAoDevInfoUsr[AoDevId].astChanInfo[AoChn].bAdecEnable)
    {
        s32Ret = MI_SUCCESS;
        goto UNLOCK_AND_RETURN;
    }

    DBG_ERR(5429, "Kernel mode not support!!!\n");
    s32Ret = MI_AO_ERR_NOT_SUPPORT;

UNLOCK_AND_RETURN:
    MI_AO_UNLOCK_CHN(AoDevId, AoChn);

    return s32Ret;
}
EXPORT_SYMBOL(MI_AO_EnableAdec);

MI_S32 MI_AO_DisableAdec(MI_AUDIO_DEV AoDevId, MI_AO_CHN AoChn)
{
    MI_S32 s32Ret = MI_SUCCESS;

    MI_AO_CHECK_DEVID(AoDevId);
    MI_AO_CHECK_CHNID(AoChn);

    MI_AO_LOCK_CHN(AoDevId, AoChn);

    if (TRUE != _gastAoDevInfoUsr[AoDevId].bDevEnable)
    {
        DBG_ERR(5468, "Dev%d has not been enable.\n", AoDevId);
        s32Ret = MI_AO_ERR_NOT_ENABLED;
        goto UNLOCK_AND_RETURN;
    }

    if (TRUE != _gastAoDevInfoUsr[AoDevId].astChanInfo[AoChn].bChanEnable)
    {
        DBG_WRN(5475, "Dev%d Chn%d is not enable\n", AoDevId, AoChn);
        s32Ret = MI_AO_ERR_NOT_ENABLED;
        goto UNLOCK_AND_RETURN;
    }

    if (TRUE != _gastAoDevInfoUsr[AoDevId].astChanInfo[AoChn].bAdecAttrSet)
    {
        DBG_WRN(5482, "Dev%d Chn%d Aenc Attr is not set\n", AoDevId, AoChn);
        s32Ret = MI_AO_ERR_NOT_PERM;
        goto UNLOCK_AND_RETURN;
    }

    if (FALSE == _gastAoDevInfoUsr[AoDevId].astChanInfo[AoChn].bAdecEnable)
    {
        s32Ret = MI_SUCCESS;
        goto UNLOCK_AND_RETURN;
    }

    DBG_ERR(5518, "Kernel mode not support!!!\n");
    s32Ret = MI_AO_ERR_NOT_SUPPORT;

UNLOCK_AND_RETURN:
    MI_AO_UNLOCK_CHN(AoDevId, AoChn);

    return s32Ret;
}
EXPORT_SYMBOL(MI_AO_DisableAdec);
