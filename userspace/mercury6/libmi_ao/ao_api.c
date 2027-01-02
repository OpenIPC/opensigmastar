#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <errno.h>
#include <fcntl.h>
#include <unistd.h>
#include <sys/ioctl.h>

#include "cam_os_wrapper.h"
#include "../include/mi_aio_rwlock.h"
#include "mi_common_datatype.h"
#include "mi_syscall.h"
#include "mi_sys_datatype.h"
#include "mi_aio_datatype.h"
#include "mi_ao_datatype.h"
#include "ao_ioctl.h"
#include "mi_print.h"

#define MI_AO_DEV_NUM_MAX           (6)
#define MI_AO_CHN_NUM_MAX           (2)
#define MI_AO_USR_BUFF_SIZE         (50 * 1024)
#define MI_AO_SEND_FRAME_MAX_SIZE   (25 * 1024)
#define MI_AO_DMA_RESERVED_SIZE     (128)
#define MI_AO_CHECK_INTERVAL_MS     (20)

#ifndef MIN
#define MIN(a, b) (((a) < (b)) ? (a) : (b))
#endif

#define MI_AO_CHECK_DEVID(line, AoDevId)                                                                      \
    if ((AoDevId) < 0 || (AoDevId) >= _MI_AO_GetDevNumOfChip())                                               \
    {                                                                                                         \
        DBG_ERR(line, "[%s:%d] invalid device id[%d], support device id[0, %d].\n", __func__, line, AoDevId,  \
                _MI_AO_GetDevNumOfChip() - 1);                                                                \
        return MI_AO_ERR_INVALID_DEVID;                                                                       \
    }

#define MI_AO_CHECK_CHNID(line, AoDevId, AoChn)                                                               \
    if (0 == _gastAoDevInfoUsr[AoDevId].stDevAttr.u32ChnCnt)                                                  \
    {                                                                                                         \
        DBG_ERR(line, "[%s:%d] device[%d] has not set device attr.\n", __func__, line, AoDevId);              \
        return MI_AO_ERR_INVALID_CHNID;                                                                       \
    }                                                                                                         \
    if ((AoChn) < 0 || (AoChn) >= _gastAoDevInfoUsr[AoDevId].stDevAttr.u32ChnCnt)                             \
    {                                                                                                         \
        DBG_ERR(line, "[%s:%d] invalid channel id[%d], support device id[0, %d].\n", __func__, line, AoChn,   \
                _gastAoDevInfoUsr[AoDevId].stDevAttr.u32ChnCnt - 1);                                          \
        return MI_AO_ERR_INVALID_CHNID;                                                                       \
    }

#define MI_AO_CHECK_POINTER(line, ptr)                                \
    if (NULL == (ptr))                                                \
    {                                                                 \
        DBG_ERR(line, "[%s:%d] null pointer.\n", __func__, line);     \
        return MI_AO_ERR_NULL_PTR;                                    \
    }

MI_MODULE_DEFINE()

typedef struct _MI_AO_QueueInfo_s
{
    MI_S32 s32Front;
    MI_S32 s32Rear;
    MI_S32 s32Max;
    MI_S32 s32Size;
    MI_U8 *pu8Buff;
} _MI_AO_QueueInfo_t;

typedef struct _MI_AO_ChanInfoUsr_s
{
    MI_BOOL bChanEnable;
    MI_U8 *pu8InputBuff;
    MI_U8 *pu8OutputBuff;
    _MI_AO_QueueInfo_t stChnOutputQueue;
    _MI_AIO_RwLock_t stChnBaseRwSem;
    MI_U64 u64GetTotalSize;
} _MI_AO_ChanInfoUsr_t;

typedef struct _MI_AO_DevInfoUsr_s
{
    MI_BOOL bDevEnable;
    MI_BOOL bDevAttrSet;
    MI_AUDIO_Attr_t stDevAttr;
    _MI_AO_ChanInfoUsr_t astChanInfo[MI_AO_CHN_NUM_MAX];
    _MI_AIO_RwLock_t stDevRwSem;
    MI_U64 u64StartTime;
    MI_U8 *pu8DevOutputBuff;
    MI_BOOL bDevPause;
} _MI_AO_DevInfoUsr_t;

typedef enum MI_AO_DumpType_e
{
    MI_AO_DUMP_PCM,
} MI_AO_DumpType;

static inline MI_U8 _MI_AO_GetDevNumOfChip(void);
static inline MI_S32 _MI_AO_mSleep(MI_S32 s32Time);
static inline MI_S32 _MI_AO_QueueInit(_MI_AO_QueueInfo_t *pstQueue, MI_S32 s32Size);
static inline MI_S32 _MI_AO_QueueDeinit(_MI_AO_QueueInfo_t *pstQueue);
static inline MI_S32 _MI_AO_QueueClear(_MI_AO_QueueInfo_t *pstQueue);
static inline MI_S32 _MI_AO_QueueInsert(_MI_AO_QueueInfo_t *pstQueue, MI_U8 *pu8InputBuff, MI_S32 s32Size);
static MI_S32 _MI_AO_QueueDraw(_MI_AO_QueueInfo_t *pstQueue, MI_U8 *pu8OutputBuff, MI_S32 s32Size);
MI_S32 _MI_AO_OpenDumpFile(MI_AUDIO_DEV AoDevId, MI_AO_CHN AoChn, MI_AO_DumpType type);
MI_S32 _MI_AO_CloseDumpFile(MI_AUDIO_DEV AoDevId, MI_AO_CHN AoChn, MI_AO_DumpType type);
static inline MI_S32 _MI_AO_SendToChnInputPort(MI_AUDIO_DEV AoDevId, MI_AO_CHN AoChn,
                                               _MI_AO_QueueInfo_t *pstInputQueue, MI_S32 s32MilliSec);
MI_S32 _MI_AO_InitGlobalData(void);
void _MI_AO_InitModule(void);
MI_S32 MI_AO_GetPubAttr(MI_AUDIO_DEV AoDevId, MI_AUDIO_Attr_t *pstAttr);
MI_S32 MI_AO_Enable(MI_AUDIO_DEV AoDevId);
MI_S32 MI_AO_EnableChn(MI_AUDIO_DEV AoDevId, MI_AO_CHN AoChn);
MI_S32 MI_AO_QueryChnStat(MI_AUDIO_DEV AoDevId, MI_AO_CHN AoChn, MI_AO_ChnState_t *pstStatus);

static MI_U8 u8ChipDevNum;
static MI_BOOL bInitLock;
static _MI_AO_DevInfoUsr_t *_gastAoDevInfoUsr;
static FILE *_gastPcmData[MI_AO_DEV_NUM_MAX][MI_AO_CHN_NUM_MAX];

static inline MI_U8 _MI_AO_GetDevNumOfChip(void)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_AO_GetChipDevNum_t stGetChipDevNum;

    if (0 == u8ChipDevNum)
    {
        memset(&stGetChipDevNum, 0, sizeof(MI_AO_GetChipDevNum_t));
        s32Ret = MI_SYSCALL(MI_AO_GET_CHIP_DEV_NUM, &stGetChipDevNum);
        if (MI_SUCCESS != s32Ret)
        {
            DBG_ERR(335, "Can not get AO dev num of this chip!!!\n");
            u8ChipDevNum = 0;
        }
        else
        {
            u8ChipDevNum = stGetChipDevNum.u8ChipDevNum;
        }
    }

    return u8ChipDevNum;
}

static inline MI_S32 _MI_AO_mSleep(MI_S32 s32Time)
{
    CamOsUsSleep(s32Time * 1000);
    return MI_SUCCESS;
}

static inline MI_S32 _MI_AO_QueueInit(_MI_AO_QueueInfo_t *pstQueue, MI_S32 s32Size)
{
    MI_AO_CHECK_POINTER(354, pstQueue);

    pstQueue->pu8Buff = (MI_U8 *)CamOsMemAlloc(s32Size);
    MI_AO_CHECK_POINTER(362, pstQueue->pu8Buff);
    pstQueue->s32Front = 0;
    pstQueue->s32Rear = 0;
    pstQueue->s32Max = s32Size;
    pstQueue->s32Size = 0;

    return MI_SUCCESS;
}

static inline MI_S32 _MI_AO_QueueDeinit(_MI_AO_QueueInfo_t *pstQueue)
{
    MI_AO_CHECK_POINTER(373, pstQueue);

    if (NULL == pstQueue->pu8Buff)
    {
        return MI_SUCCESS;
    }

    CamOsMemRelease(pstQueue->pu8Buff);
    pstQueue->pu8Buff = NULL;
    pstQueue->s32Front = 0;
    pstQueue->s32Rear = 0;
    pstQueue->s32Max = 0;
    pstQueue->s32Size = 0;

    return MI_SUCCESS;
}

static inline MI_S32 _MI_AO_QueueClear(_MI_AO_QueueInfo_t *pstQueue)
{
    if (NULL != pstQueue)
    {
        pstQueue->s32Front = 0;
        pstQueue->s32Rear = 0;
        pstQueue->s32Size = 0;
    }

    return MI_SUCCESS;
}

static inline MI_S32 _MI_AO_QueueInsert(_MI_AO_QueueInfo_t *pstQueue, MI_U8 *pu8InputBuff, MI_S32 s32Size)
{
    MI_S32 s32Tmp;

    MI_AO_CHECK_POINTER(408, pstQueue->pu8Buff);
    MI_AO_CHECK_POINTER(409, pu8InputBuff);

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

    MI_AO_CHECK_POINTER(445, pstQueue);
    MI_AO_CHECK_POINTER(446, pu8OutputBuff);

    if (s32Size < 0)
    {
        s32Size = 0;
    }

    if (pstQueue->s32Size - s32Size < 0)
    {
        DBG_WRN(456, "Queue has not enough data\n");
        DBG_WRN(457, "Input Size:%d, Remain data Size:%d\n", s32Size, pstQueue->s32Size);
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

MI_S32 _MI_AO_OpenDumpFile(MI_AUDIO_DEV AoDevId, MI_AO_CHN AoChn, MI_AO_DumpType type)
{
    char *pEnvValue = NULL;
    char tmpDumpFileName[512];
    char soundModeStr[128];
    MI_AUDIO_SampleRate_e eSampleRate = _gastAoDevInfoUsr[AoDevId].stDevAttr.eSamplerate;

    MI_AO_CHECK_DEVID(486, AoDevId);
    MI_AO_CHECK_CHNID(487, AoDevId, AoChn);

    switch (type)
    {
        case MI_AO_DUMP_PCM:
            pEnvValue = getenv("MI_AO_DUMP_PCM_ENABLE");
            break;
        default:
            DBG_ERR(499, "dump type error!!!\n");
            return MI_AO_ERR_ILLEGAL_PARAM;
    }

    if ((NULL != pEnvValue) && (0 != strlen(pEnvValue)) && (1 == atoi(pEnvValue)))
    {
        pEnvValue = getenv("MI_AO_DUMP_PATH");
        if ((NULL != pEnvValue) && (0 != strlen(pEnvValue)))
        {
            memset(soundModeStr, 0, sizeof(soundModeStr));
            if (E_MI_AUDIO_SOUND_MODE_MONO == _gastAoDevInfoUsr[AoDevId].stDevAttr.eSoundmode)
            {
                strcpy(soundModeStr, "Mono");
            }
            else if (E_MI_AUDIO_SOUND_MODE_STEREO == _gastAoDevInfoUsr[AoDevId].stDevAttr.eSoundmode)
            {
                strcpy(soundModeStr, "Stereo");
            }

            memset(tmpDumpFileName, 0, sizeof(tmpDumpFileName));
            snprintf(tmpDumpFileName, sizeof(tmpDumpFileName) - 1, "%s/MI_AO_Dev%dChn%d_%dK_%s.pcm", pEnvValue,
                     AoDevId, AoChn, eSampleRate / 1000, soundModeStr);

            _gastPcmData[AoDevId][AoChn] = fopen(tmpDumpFileName, "w+");
            if (NULL == _gastPcmData[AoDevId][AoChn])
            {
                DBG_ERR(535, "Open dump file failed! Dev[%d] Chn[%d] Path[%s]\n", AoDevId, AoChn, pEnvValue);
            }
            else
            {
                DBG_INFO(539, "Open file success! Dev[%d] Chn[%d] Path[%s] fd[%p].\n", AoDevId, AoChn, pEnvValue,
                         _gastPcmData[AoDevId][AoChn]);
            }
        }
        else
        {
            DBG_ERR(551, "Env variable \"MI_AI_DUMP_PATH\" has not set!!!\n");
        }
    }

    return MI_SUCCESS;
}

MI_S32 _MI_AO_CloseDumpFile(MI_AUDIO_DEV AoDevId, MI_AO_CHN AoChn, MI_AO_DumpType type)
{
    MI_AO_CHECK_DEVID(560, AoDevId);
    MI_AO_CHECK_CHNID(561, AoDevId, AoChn);

    switch (type)
    {
        case MI_AO_DUMP_PCM:
            if (NULL != _gastPcmData[AoDevId][AoChn])
            {
                fclose(_gastPcmData[AoDevId][AoChn]);
                _gastPcmData[AoDevId][AoChn] = NULL;
            }
            break;
        default:
            DBG_ERR(575, "dump type error!!!\n");
            return MI_AO_ERR_ILLEGAL_PARAM;
    }

    return MI_SUCCESS;
}

static inline MI_S32 _MI_AO_SendToChnInputPort(MI_AUDIO_DEV AoDevId, MI_AO_CHN AoChn,
                                               _MI_AO_QueueInfo_t *pstInputQueue, MI_S32 s32MilliSec)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_S32 s32BitwidthByte = 0;
    MI_U32 u32SendFrameMinSize = 0;
    MI_U32 u32PhyChnCntPerMiChn = 0;
    MI_U64 u64StartTime = 0;
    MI_U64 u64CurrentTime = 0;
    MI_AO_QueueStatus_t stQueueStatusInfo;
    MI_AO_SendFrame_t stSendFrame;
    MI_S16 *ps16OutputBuff = NULL, *ps16InputBuff = NULL;
    MI_AO_ChnState_t stStatus;
    MI_S32 s32CheckTimes = 0;
    MI_BOOL bBlockEndless = FALSE;
    CamOsTimespec_t cts;
    MI_U32 u32SendSizePerChn = 0, u32SendSize = 0, u32NeedDmaFreeSize = 0;
    MI_U32 u32ChnIdx, u32ChnCnt;
    MI_AUDIO_SoundMode_e eSoundMode;
    _MI_AO_QueueInfo_t *pstChnOutputQueue = NULL;
    MI_U32 u32SampleIndex = 0, u32SampleCnt = 0;
    MI_U32 u32OutputBufPhyAddr = 0;

    switch (_gastAoDevInfoUsr[AoDevId].stDevAttr.eBitwidth)
    {
        case E_MI_AUDIO_BIT_WIDTH_16:
            s32BitwidthByte = 2;
            break;
        case E_MI_AUDIO_BIT_WIDTH_24:
            s32BitwidthByte = 4;
            break;
        default:
            s32BitwidthByte = 0;
            DBG_ERR(612, "BitWidth is illegal = %u.\n", _gastAoDevInfoUsr[AoDevId].stDevAttr.eBitwidth);
            break;
    }

    switch (_gastAoDevInfoUsr[AoDevId].stDevAttr.eSoundmode)
    {
        case E_MI_AUDIO_SOUND_MODE_MONO:
        case E_MI_AUDIO_SOUND_MODE_QUEUE:
            u32PhyChnCntPerMiChn = 1;
            break;
        case E_MI_AUDIO_SOUND_MODE_STEREO:
            u32PhyChnCntPerMiChn = 2;
            break;
        default:
            u32PhyChnCntPerMiChn = 0;
            DBG_ERR(613, "eSoundmode is illegal = %u.\n", _gastAoDevInfoUsr[AoDevId].stDevAttr.eSoundmode);
            break;
    }

    u32SendFrameMinSize = s32BitwidthByte * u32PhyChnCntPerMiChn;
    if (0 == u32SendFrameMinSize)
    {
        return MI_AO_ERR_ILLEGAL_PARAM;
    }

    u32ChnCnt = _gastAoDevInfoUsr[AoDevId].stDevAttr.u32ChnCnt;
    eSoundMode = _gastAoDevInfoUsr[AoDevId].stDevAttr.eSoundmode;

    if ((2 == u32ChnCnt) && (E_MI_AUDIO_SOUND_MODE_MONO == eSoundMode))
    {
        u32SendSizePerChn = MIN(_gastAoDevInfoUsr[AoDevId].astChanInfo[0].stChnOutputQueue.s32Size,
                                _gastAoDevInfoUsr[AoDevId].astChanInfo[1].stChnOutputQueue.s32Size);
        u32SendSizePerChn = u32SendSizePerChn / u32SendFrameMinSize * u32SendFrameMinSize;
        u32NeedDmaFreeSize = u32SendSizePerChn * 2;
    }
    else if ((1 == u32ChnCnt) && (E_MI_AUDIO_SOUND_MODE_MONO == eSoundMode))
    {
        u32SendSizePerChn = _gastAoDevInfoUsr[AoDevId].astChanInfo[0].stChnOutputQueue.s32Size
                            / u32SendFrameMinSize * u32SendFrameMinSize;
        u32NeedDmaFreeSize = u32SendSizePerChn * 2;
    }
    else if ((1 == u32ChnCnt) && (E_MI_AUDIO_SOUND_MODE_STEREO == eSoundMode))
    {
        u32SendSizePerChn = _gastAoDevInfoUsr[AoDevId].astChanInfo[0].stChnOutputQueue.s32Size
                            / u32SendFrameMinSize * u32SendFrameMinSize;
        u32NeedDmaFreeSize = u32SendSizePerChn;
    }

    while (u32SendSizePerChn > 0)
    {
        do
        {
            s32Ret = MI_AO_QueryChnStat(AoDevId, AoChn, &stStatus);
            if (MI_SUCCESS != s32Ret)
            {
                return s32Ret;
            }

            if (stStatus.u32ChnFreeNum > u32NeedDmaFreeSize + MI_AO_DMA_RESERVED_SIZE)
            {
                break;
            }
        } while ((TRUE == bBlockEndless) || (s32CheckTimes-- > 0));

        if (stStatus.u32ChnFreeNum <= u32NeedDmaFreeSize + MI_AO_DMA_RESERVED_SIZE)
        {
            DBG_ERR(700, "Dma has not enough size.\n");
            return MI_AO_ERR_NOBUF;
        }

        u32SendSize = MIN(u32SendSizePerChn, MI_AO_SEND_FRAME_MAX_SIZE);
        ps16OutputBuff = (MI_S16 *)_gastAoDevInfoUsr[AoDevId].pu8DevOutputBuff;

        if ((1 == u32ChnCnt)
            && ((E_MI_AUDIO_SOUND_MODE_MONO == eSoundMode) || (E_MI_AUDIO_SOUND_MODE_STEREO == eSoundMode)))
        {
            memset(ps16OutputBuff, 0, MI_AO_USR_BUFF_SIZE);
            s32Ret = _MI_AO_QueueDraw(pstInputQueue, (MI_U8 *)ps16OutputBuff, u32SendSize);
            if (MI_SUCCESS != s32Ret)
            {
                DBG_ERR(721, "Input Queue has not enough data!!!!\n");
                return s32Ret;
            }

            if (NULL != _gastPcmData[AoDevId][AoChn])
            {
                fwrite(ps16OutputBuff, u32SendSize, 1, _gastPcmData[AoDevId][AoChn]);
            }
        }
        else if ((2 == u32ChnCnt) && (E_MI_AUDIO_SOUND_MODE_MONO == eSoundMode))
        {
            for (u32ChnIdx = 0; u32ChnIdx < u32ChnCnt; u32ChnIdx++)
            {
                ps16InputBuff = (MI_S16 *)_gastAoDevInfoUsr[AoDevId].astChanInfo[u32ChnIdx].pu8InputBuff;
                pstChnOutputQueue = &_gastAoDevInfoUsr[AoDevId].astChanInfo[u32ChnIdx].stChnOutputQueue;

                memset(ps16InputBuff, 0, MI_AO_USR_BUFF_SIZE);
                s32Ret = _MI_AO_QueueDraw(pstChnOutputQueue, (MI_U8 *)ps16InputBuff, u32SendSize);
                if (MI_SUCCESS != s32Ret)
                {
                    DBG_ERR(744, "Chn%d output Queue has not enough data!!!!\n", u32ChnIdx);
                    return s32Ret;
                }

                if (NULL != _gastPcmData[AoDevId][u32ChnIdx])
                {
                    fwrite(ps16InputBuff, u32SendSize, 1, _gastPcmData[AoDevId][u32ChnIdx]);
                }
            }

            memset(ps16OutputBuff, 0, MI_AO_USR_BUFF_SIZE);
            u32SampleCnt = u32SendSize / s32BitwidthByte;
            for (u32SampleIndex = 0; u32SampleIndex < u32SampleCnt; u32SampleIndex++)
            {
                if (4 == s32BitwidthByte)
                {
                    ((MI_S32 *)ps16OutputBuff)[2 * u32SampleIndex] =
                        ((MI_S32 *)_gastAoDevInfoUsr[AoDevId].astChanInfo[0].pu8InputBuff)[u32SampleIndex];
                    ((MI_S32 *)ps16OutputBuff)[2 * u32SampleIndex + 1] =
                        ((MI_S32 *)_gastAoDevInfoUsr[AoDevId].astChanInfo[1].pu8InputBuff)[u32SampleIndex];
                }
                else
                {
                    ps16OutputBuff[2 * u32SampleIndex] =
                        ((MI_S16 *)_gastAoDevInfoUsr[AoDevId].astChanInfo[0].pu8InputBuff)[u32SampleIndex];
                    ps16OutputBuff[2 * u32SampleIndex + 1] =
                        ((MI_S16 *)_gastAoDevInfoUsr[AoDevId].astChanInfo[1].pu8InputBuff)[u32SampleIndex];
                }
            }
        }

        memset(&stSendFrame, 0, sizeof(MI_AO_SendFrame_t));
        stSendFrame.AoDevId = AoDevId;
        stSendFrame.stData.apVirAddr[0] = _gastAoDevInfoUsr[AoDevId].pu8DevOutputBuff;
        stSendFrame.stData.u32Len[0] = u32SendSize * u32ChnCnt;
        s32Ret = MI_SYSCALL(MI_AO_SEND_FRAME, &stSendFrame);
        if (MI_SUCCESS != s32Ret)
        {
            return s32Ret;
        }

        u32SendSizePerChn -= u32SendSize;

        for (u32ChnIdx = 0; u32ChnIdx < u32ChnCnt; u32ChnIdx++)
        {
            u64StartTime = _gastAoDevInfoUsr[AoDevId].u64StartTime;
            stQueueStatusInfo.u64RunTime = 0;
            stQueueStatusInfo.AoDevId = AoDevId;
            stQueueStatusInfo.AoChn = u32ChnIdx;
            stQueueStatusInfo.s32Max = _gastAoDevInfoUsr[AoDevId].astChanInfo[u32ChnIdx].stChnOutputQueue.s32Max;
            stQueueStatusInfo.s32Size = _gastAoDevInfoUsr[AoDevId].astChanInfo[u32ChnIdx].stChnOutputQueue.s32Size;
            _gastAoDevInfoUsr[AoDevId].astChanInfo[u32ChnIdx].u64GetTotalSize += u32SendSize;
            stQueueStatusInfo.u64GetTotalSize = _gastAoDevInfoUsr[AoDevId].astChanInfo[u32ChnIdx].u64GetTotalSize;
            CamOsGetTimeOfDay(&cts);
            u64CurrentTime = cts.nSec;
            stQueueStatusInfo.u64RunTime = u64CurrentTime - u64StartTime;
            MI_SYSCALL(MI_AO_UPDATE_QUEUE_STATUS, &stQueueStatusInfo);
        }
    }

    return MI_SUCCESS;
}

inline MI_S32 _MI_AO_InitGlobalData(void)
{
    MI_U32 u32DeviceIdx, u32DeviceNum;

    if (NULL == _gastAoDevInfoUsr)
    {
        u32DeviceNum = _MI_AO_GetDevNumOfChip();
        _gastAoDevInfoUsr = (_MI_AO_DevInfoUsr_t *)CamOsMemAlloc(sizeof(_MI_AO_DevInfoUsr_t) * u32DeviceNum);
        if (NULL == _gastAoDevInfoUsr)
        {
            DBG_ERR(819, "Failed to alloc memory for AO global data.");
            return MI_AO_ERR_NOMEM;
        }

        memset(_gastAoDevInfoUsr, 0, sizeof(_MI_AO_DevInfoUsr_t) * u32DeviceNum);
    }

    return MI_SUCCESS;
}

inline void _MI_AO_InitModule(void)
{
    MI_U32 u32DevIdx, u32ChnIdx, u32DevNum;

    _MI_AO_InitGlobalData();

    if (FALSE == bInitLock)
    {
        u32DevNum = _MI_AO_GetDevNumOfChip();
        for (u32DevIdx = 0; u32DevIdx < u32DevNum; u32DevIdx++)
        {
            _MI_AIO_RwLockInit(&_gastAoDevInfoUsr[u32DevIdx].stDevRwSem);
            for (u32ChnIdx = 0; u32ChnIdx < MI_AO_CHN_NUM_MAX; u32ChnIdx++)
            {
                _MI_AIO_RwLockInit(&_gastAoDevInfoUsr[u32DevIdx].astChanInfo[u32ChnIdx].stChnBaseRwSem);
            }
        }
        bInitLock = TRUE;
    }
}

MI_S32 MI_AO_SetPubAttr(MI_AUDIO_DEV AoDevId, MI_AUDIO_Attr_t *pstAttr)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_AO_SetPubAttr_t stSetPubAttr;

    _MI_AO_InitModule();

    MI_AO_CHECK_DEVID(861, AoDevId);
    MI_AO_CHECK_POINTER(862, pstAttr);

    if (pstAttr->u32ChnCnt > MI_AO_CHN_NUM_MAX)
    {
        DBG_ERR(879, "Dev%d failed to set pub attr!!! error number:0x%x!!!\n", AoDevId, MI_AO_ERR_ILLEGAL_PARAM);
        return MI_AO_ERR_ILLEGAL_PARAM;
    }

    _MI_AIO_WriteLock(&_gastAoDevInfoUsr[AoDevId].stDevRwSem);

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
        DBG_ERR(879, "Dev%d failed to set pub attr!!! error number:0x%x!!!\n", AoDevId, s32Ret);
    }

    _MI_AIO_WriteUnlock(&_gastAoDevInfoUsr[AoDevId].stDevRwSem);

    return s32Ret;
}

MI_S32 MI_AO_GetPubAttr(MI_AUDIO_DEV AoDevId, MI_AUDIO_Attr_t *pstAttr)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_AO_GetPubAttr_t stGetPubAttr;

    _MI_AO_InitModule();

    MI_AO_CHECK_DEVID(895, AoDevId);
    MI_AO_CHECK_POINTER(896, pstAttr);

    _MI_AIO_ReadLock(&_gastAoDevInfoUsr[AoDevId].stDevRwSem);

    memset(&stGetPubAttr, 0, sizeof(MI_AO_GetPubAttr_t));
    stGetPubAttr.AoDevId = AoDevId;
    s32Ret = MI_SYSCALL(MI_AO_GET_PUB_ATTR, &stGetPubAttr);
    if (MI_SUCCESS == s32Ret)
    {
        memcpy(pstAttr, &stGetPubAttr.stPubAttr, sizeof(MI_AUDIO_Attr_t));
    }
    else
    {
        DBG_ERR(910, "Dev%d failed to get pub attr!!! error number:0x%x!!!\n", AoDevId, s32Ret);
    }

    _MI_AIO_ReadUnlock(&_gastAoDevInfoUsr[AoDevId].stDevRwSem);

    return s32Ret;
}

MI_S32 MI_AO_Enable(MI_AUDIO_DEV AoDevId)
{
    MI_S32 s32Ret = MI_SUCCESS;
    CamOsTimespec_t cts;
    MI_U32 u32ChnIdx;

    MI_AO_CHECK_DEVID(929, AoDevId);

    _MI_AIO_WriteLock(&_gastAoDevInfoUsr[AoDevId].stDevRwSem);

    if (TRUE != _gastAoDevInfoUsr[AoDevId].bDevAttrSet)
    {
        DBG_ERR(935, "Dev%d has not be set pub attribute.\n", AoDevId);
        s32Ret = MI_AO_ERR_NOT_CONFIG;
        goto UNLOCK_AND_RETURN;
    }

    if (TRUE == _gastAoDevInfoUsr[AoDevId].bDevEnable)
    {
        s32Ret = MI_SUCCESS;
        goto UNLOCK_AND_RETURN;
    }

    _gastAoDevInfoUsr[AoDevId].pu8DevOutputBuff = (MI_U8 *)CamOsMemAlloc(MI_AO_USR_BUFF_SIZE);
    if (NULL == _gastAoDevInfoUsr[AoDevId].pu8DevOutputBuff)
    {
        DBG_ERR(978, "Dev%d failed to alloc dev output buffer.\n", AoDevId);
        s32Ret = MI_AO_ERR_NOMEM;
        goto UNLOCK_AND_RETURN;
    }

    s32Ret = MI_SYSCALL(MI_AO_ENABLE, &AoDevId);
    if (MI_SUCCESS == s32Ret)
    {
        _gastAoDevInfoUsr[AoDevId].bDevEnable = TRUE;
        for (u32ChnIdx = 0; u32ChnIdx < _gastAoDevInfoUsr[AoDevId].stDevAttr.u32ChnCnt; u32ChnIdx++)
        {
            _gastAoDevInfoUsr[AoDevId].astChanInfo[u32ChnIdx].u64GetTotalSize = 0;
        }

        CamOsGetTimeOfDay(&cts);
        _gastAoDevInfoUsr[AoDevId].u64StartTime = cts.nSec;
    }
    else
    {
        DBG_ERR(997, "Dev%d failed to enable!!! error number:0x%x!!!\n", AoDevId, s32Ret);
    }

UNLOCK_AND_RETURN:
    _MI_AIO_WriteUnlock(&_gastAoDevInfoUsr[AoDevId].stDevRwSem);

    return s32Ret;
}

MI_S32 MI_AO_Disable(MI_AUDIO_DEV AoDevId)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_U32 u32ChnIdx;

    MI_AO_CHECK_DEVID(1014, AoDevId);

    _MI_AIO_WriteLock(&_gastAoDevInfoUsr[AoDevId].stDevRwSem);

    if (FALSE == _gastAoDevInfoUsr[AoDevId].bDevEnable)
    {
        goto UNLOCK_AND_RETURN;
    }

    for (u32ChnIdx = 0; u32ChnIdx < MI_AO_CHN_NUM_MAX; u32ChnIdx++)
    {
        if (TRUE == _gastAoDevInfoUsr[AoDevId].astChanInfo[u32ChnIdx].bChanEnable)
        {
            DBG_ERR(1028, "Dev%d Chn%d is enable.\n", AoDevId, u32ChnIdx);
            s32Ret = MI_AO_ERR_BUSY;
            goto UNLOCK_AND_RETURN;
        }
    }

    s32Ret = MI_SYSCALL(MI_AO_DISABLE, &AoDevId);
    if (MI_SUCCESS == s32Ret)
    {
        CamOsMemRelease(_gastAoDevInfoUsr[AoDevId].pu8DevOutputBuff);
        _gastAoDevInfoUsr[AoDevId].pu8DevOutputBuff = NULL;
        _gastAoDevInfoUsr[AoDevId].bDevEnable = FALSE;
    }

UNLOCK_AND_RETURN:
    _MI_AIO_WriteUnlock(&_gastAoDevInfoUsr[AoDevId].stDevRwSem);

    return s32Ret;
}

MI_S32 MI_AO_EnableChn(MI_AUDIO_DEV AoDevId, MI_AO_CHN AoChn)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_S32 s32Err = MI_SUCCESS;
    MI_AO_EnableChn_t stEnableChn;
    MI_AO_DisableChn_t stDisableChn;
    MI_BOOL bInitSuccess = TRUE;

    MI_AO_CHECK_DEVID(1076, AoDevId);
    MI_AO_CHECK_CHNID(1077, AoDevId, AoChn);

    _MI_AIO_ReadLock(&_gastAoDevInfoUsr[AoDevId].stDevRwSem);
    _MI_AIO_WriteLock(&_gastAoDevInfoUsr[AoDevId].astChanInfo[AoChn].stChnBaseRwSem);

    if (TRUE != _gastAoDevInfoUsr[AoDevId].bDevEnable)
    {
        DBG_ERR(1084, "Dev%d has not been enabled.\n", AoDevId);
        s32Ret = MI_AO_ERR_NOT_ENABLED;
        goto UNLOCK_AND_RETURN;
    }

    if (TRUE == _gastAoDevInfoUsr[AoDevId].astChanInfo[AoChn].bChanEnable)
    {
        s32Ret = MI_SUCCESS;
        goto UNLOCK_AND_RETURN;
    }

    stEnableChn.AoDevId = AoDevId;
    stEnableChn.AoChn = AoChn;
    s32Ret = MI_SYSCALL(MI_AO_ENABLE_CHN, &stEnableChn);
    if (MI_SUCCESS == s32Ret)
    {
        _MI_AO_QueueInit(&_gastAoDevInfoUsr[AoDevId].astChanInfo[AoChn].stChnOutputQueue, MI_AO_USR_BUFF_SIZE);
        _gastAoDevInfoUsr[AoDevId].astChanInfo[AoChn].pu8InputBuff = (MI_U8 *)CamOsMemAlloc(MI_AO_USR_BUFF_SIZE);
        _gastAoDevInfoUsr[AoDevId].astChanInfo[AoChn].pu8OutputBuff = (MI_U8 *)CamOsMemAlloc(MI_AO_USR_BUFF_SIZE);

        if ((NULL == _gastAoDevInfoUsr[AoDevId].astChanInfo[AoChn].pu8InputBuff)
            || (NULL == _gastAoDevInfoUsr[AoDevId].astChanInfo[AoChn].pu8OutputBuff)
            || (NULL == _gastAoDevInfoUsr[AoDevId].astChanInfo[AoChn].stChnOutputQueue.pu8Buff))
        {
            bInitSuccess = FALSE;
            s32Ret = MI_AO_ERR_NOMEM;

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

            DBG_ERR(1130, "Dev%d Chn%d Enable chn fail!!!\n", AoDevId, AoChn);
        }
        else
        {
            _MI_AO_OpenDumpFile(AoDevId, AoChn, MI_AO_DUMP_PCM);

            _gastAoDevInfoUsr[AoDevId].astChanInfo[AoChn].bChanEnable = TRUE;
        }
    }
    else
    {
        DBG_ERR(1142, "Dev%d Chn%d failed to enable channel!!! error number:0x%x!!!\n", AoDevId, AoChn, s32Ret);
    }

UNLOCK_AND_RETURN:

    if (FALSE == bInitSuccess)
    {
        stDisableChn.AoDevId = AoDevId;
        stDisableChn.AoChn = AoChn;
        s32Err = MI_SYSCALL(MI_AO_DISABLE_CHN, &stDisableChn);
        if (MI_SUCCESS != s32Err)
        {
            DBG_ERR(1155, "Dev%d Chn%d failed to disable channel in impl!!! error number:0x%x!!!\n", AoDevId, AoChn,
                    s32Err);
        }
    }

    _MI_AIO_WriteUnlock(&_gastAoDevInfoUsr[AoDevId].astChanInfo[AoChn].stChnBaseRwSem);
    _MI_AIO_ReadUnlock(&_gastAoDevInfoUsr[AoDevId].stDevRwSem);

    return s32Ret;
}

MI_S32 MI_AO_DupChn(MI_AUDIO_DEV AoDevId, MI_AO_CHN AoChn)
{
    MI_S32 s32Ret = MI_SUCCESS;

    _MI_AO_InitModule();

    if (FALSE == _gastAoDevInfoUsr[AoDevId].bDevAttrSet)
    {
        s32Ret = MI_AO_GetPubAttr(AoDevId, &_gastAoDevInfoUsr[AoDevId].stDevAttr);
        if (MI_SUCCESS != s32Ret)
        {
            return s32Ret;
        }
        _gastAoDevInfoUsr[AoDevId].bDevAttrSet = TRUE;
    }

    if (FALSE == _gastAoDevInfoUsr[AoDevId].bDevEnable)
    {
        s32Ret = MI_AO_Enable(AoDevId);
        if (MI_SUCCESS != s32Ret)
        {
            return s32Ret;
        }
    }

    s32Ret = MI_AO_EnableChn(AoDevId, AoChn);

    return s32Ret;
}

MI_S32 MI_AO_DisableChn(MI_AUDIO_DEV AoDevId, MI_AO_CHN AoChn)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_AO_DisableChn_t stDisableChn;

    MI_AO_CHECK_DEVID(1195, AoDevId);
    MI_AO_CHECK_CHNID(1196, AoDevId, AoChn);

    _MI_AIO_ReadLock(&_gastAoDevInfoUsr[AoDevId].stDevRwSem);
    _MI_AIO_WriteLock(&_gastAoDevInfoUsr[AoDevId].astChanInfo[AoChn].stChnBaseRwSem);

    if (TRUE != _gastAoDevInfoUsr[AoDevId].bDevEnable)
    {
        DBG_ERR(1204, "Dev%d has not been enabled.\n", AoDevId);
        s32Ret = MI_AO_ERR_NOT_ENABLED;
        goto UNLOCK_AND_RETURN;
    }

    if (FALSE == _gastAoDevInfoUsr[AoDevId].astChanInfo[AoChn].bChanEnable)
    {
        s32Ret = MI_SUCCESS;
        goto UNLOCK_AND_RETURN;
    }

    stDisableChn.AoDevId = AoDevId;
    stDisableChn.AoChn = AoChn;
    s32Ret = MI_SYSCALL(MI_AO_DISABLE_CHN, &stDisableChn);
    if ((MI_SUCCESS == s32Ret) || (NULL != _gastAoDevInfoUsr[AoDevId].astChanInfo[AoChn].pu8InputBuff)
        || (NULL != _gastAoDevInfoUsr[AoDevId].astChanInfo[AoChn].pu8OutputBuff))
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

        _MI_AO_CloseDumpFile(AoDevId, AoChn, MI_AO_DUMP_PCM);

        _gastAoDevInfoUsr[AoDevId].astChanInfo[AoChn].bChanEnable = FALSE;
    }
    else
    {
        DBG_ERR(1243, "Dev%d Chn%d failed to disable channel!!! error number:0x%x!!!\n", AoDevId, AoChn, s32Ret);
    }

UNLOCK_AND_RETURN:
    _MI_AIO_WriteUnlock(&_gastAoDevInfoUsr[AoDevId].astChanInfo[AoChn].stChnBaseRwSem);
    _MI_AIO_ReadUnlock(&_gastAoDevInfoUsr[AoDevId].stDevRwSem);

    return s32Ret;
}

MI_S32 MI_AO_SendFrame(MI_AUDIO_DEV AoDevId, MI_AO_CHN AoChn, MI_AUDIO_Frame_t *pstData, MI_S32 s32MilliSec)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_U32 u32ChnDataLen[MI_AO_CHN_NUM_MAX];
    _MI_AO_QueueInfo_t *pstChnOutputQueue = NULL;
    MI_BOOL bNoBuff = FALSE;
    MI_U32 u32ChnEstimatedTotalDataSize = 0;
    MI_U32 u32ChnEstimatedChnQueueSize = 0;
    MI_U32 u32NeedDmaFreeSize = 0;
    MI_U32 u32ChnIdx, u32ChnCnt;
    MI_U32 u32PhyChnNumPerMiChn __attribute__((unused)) = 0;
    MI_BOOL bHaveEnoughSize = FALSE;
    MI_AO_ChnState_t stStatus;
    MI_S32 s32CheckTimes = 0;
    MI_BOOL bBlockEndless = FALSE;
    _MI_AO_ChanInfoUsr_t *pstChanInfo = NULL;
    MI_AUDIO_SoundMode_e eSoundMode;

    MI_AO_CHECK_DEVID(1279, AoDevId);
    MI_AO_CHECK_CHNID(1281, AoDevId, AoChn);
    MI_AO_CHECK_POINTER(1283, pstData);

    if (s32MilliSec < -1)
    {
        DBG_ERR(1288, "The timeout param is illegal!!!!\n");
        return MI_AO_ERR_ILLEGAL_PARAM;
    }

    if (0 != AoChn)
    {
        DBG_ERR(1295, "Dev%d Chn%d only support Chn0 to send frame.\n", AoDevId, AoChn);
        return MI_AO_ERR_ILLEGAL_PARAM;
    }

    _MI_AIO_ReadLock(&_gastAoDevInfoUsr[AoDevId].stDevRwSem);

    eSoundMode = _gastAoDevInfoUsr[AoDevId].stDevAttr.eSoundmode;
    u32ChnCnt = _gastAoDevInfoUsr[AoDevId].stDevAttr.u32ChnCnt;

    for (u32ChnIdx = 0; u32ChnIdx < u32ChnCnt; u32ChnIdx++)
    {
        _MI_AIO_ReadLock(&_gastAoDevInfoUsr[AoDevId].astChanInfo[u32ChnIdx].stChnBaseRwSem);
    }

    if (TRUE != _gastAoDevInfoUsr[AoDevId].bDevEnable)
    {
        s32Ret = MI_AO_ERR_NOT_ENABLED;
        DBG_ERR(1315, "Dev%d is disable!!!\n", AoDevId);
        goto UNLOCK_AND_RETURN;
    }

    for (u32ChnIdx = 0; u32ChnIdx < u32ChnCnt; u32ChnIdx++)
    {
        if (TRUE != _gastAoDevInfoUsr[AoDevId].astChanInfo[u32ChnIdx].bChanEnable)
        {
            s32Ret = MI_AO_ERR_NOT_ENABLED;
            DBG_ERR(1325, "Dev%d Chn%d is disable!!!\n", AoDevId, u32ChnIdx);
            goto UNLOCK_AND_RETURN;
        }
    }

    for (u32ChnIdx = 0; u32ChnIdx < u32ChnCnt; u32ChnIdx++)
    {
        if ((0 == pstData->u32Len[u32ChnIdx]) || (pstData->u32Len[u32ChnIdx] > MI_AO_USR_BUFF_SIZE))
        {
            DBG_ERR(1335, "Dev%d Chn%d pstData->u32Len is error, pstData->u32Len[%d], range(0,%d].\n", AoDevId,
                    u32ChnIdx, pstData->u32Len[u32ChnIdx], MI_AO_USR_BUFF_SIZE);
            s32Ret = MI_AO_ERR_ILLEGAL_PARAM;
            goto UNLOCK_AND_RETURN;
        }
    }

    if (-1 == s32MilliSec)
    {
        bBlockEndless = TRUE;
    }
    else if (0 == s32MilliSec)
    {
        bBlockEndless = FALSE;
        s32CheckTimes = 0;
    }
    else if (s32MilliSec < MI_AO_CHECK_INTERVAL_MS)
    {
        bBlockEndless = FALSE;
        s32CheckTimes = 1;
    }
    else
    {
        s32CheckTimes = s32MilliSec / MI_AO_CHECK_INTERVAL_MS;
        bBlockEndless = FALSE;
    }

    if (E_MI_AUDIO_SOUND_MODE_MONO == eSoundMode)
    {
        u32PhyChnNumPerMiChn = 1;
    }
    else if (E_MI_AUDIO_SOUND_MODE_STEREO == eSoundMode)
    {
        u32PhyChnNumPerMiChn = 2;
    }
    else
    {
        DBG_ERR(1379, "Dev%d does not support queue mode.\n", AoDevId);
        s32Ret = MI_AO_ERR_ILLEGAL_PARAM;
        goto UNLOCK_AND_RETURN;
    }

    for (u32ChnIdx = 0; u32ChnIdx < u32ChnCnt; u32ChnIdx++)
    {
        pstChanInfo = &_gastAoDevInfoUsr[AoDevId].astChanInfo[u32ChnIdx];
        pstChnOutputQueue = &pstChanInfo->stChnOutputQueue;

        u32ChnEstimatedTotalDataSize = pstData->u32Len[u32ChnIdx];
        u32ChnEstimatedChnQueueSize = u32ChnEstimatedTotalDataSize + pstChnOutputQueue->s32Size;
        if (u32ChnEstimatedChnQueueSize > pstChnOutputQueue->s32Max)
        {
            DBG_ERR(1395, "Dev%d Chn%d Chn output queue has not enough space.\n", AoDevId, u32ChnIdx);
            bNoBuff = TRUE;
            u32ChnEstimatedChnQueueSize = pstChnOutputQueue->s32Size;
        }

        u32ChnDataLen[u32ChnIdx] = u32ChnEstimatedChnQueueSize;
    }

    if ((2 == u32ChnCnt) && (E_MI_AUDIO_SOUND_MODE_MONO == eSoundMode))
    {
        u32NeedDmaFreeSize = MIN(u32ChnDataLen[0], u32ChnDataLen[1]);
        u32NeedDmaFreeSize = u32NeedDmaFreeSize * 2;
    }
    else if ((1 == u32ChnCnt) && (E_MI_AUDIO_SOUND_MODE_MONO == eSoundMode))
    {
        u32NeedDmaFreeSize = u32ChnDataLen[0] * 2;
    }
    else if ((1 == u32ChnCnt) && (E_MI_AUDIO_SOUND_MODE_STEREO == eSoundMode))
    {
        u32NeedDmaFreeSize = u32ChnDataLen[0];
    }
    else
    {
        DBG_ERR(1422, "Dev%d does not support this mode.\n", AoDevId);
        s32Ret = MI_AO_ERR_ILLEGAL_PARAM;
        goto UNLOCK_AND_RETURN;
    }

    while ((TRUE == bBlockEndless) || (s32CheckTimes-- >= 0))
    {
        s32Ret = MI_AO_QueryChnStat(AoDevId, AoChn, &stStatus);
        if (MI_SUCCESS != s32Ret)
        {
            goto UNLOCK_AND_RETURN;
        }

        if (stStatus.u32ChnTotalNum <= u32NeedDmaFreeSize + MI_AO_DMA_RESERVED_SIZE)
        {
            DBG_ERR(1442, "Need size[%d] > total Dma buffer size[%d].\n", u32NeedDmaFreeSize + MI_AO_DMA_RESERVED_SIZE,
                    stStatus.u32ChnTotalNum);
            s32Ret = MI_AO_ERR_NOBUF;
            goto UNLOCK_AND_RETURN;
        }

        if (stStatus.u32ChnFreeNum > u32NeedDmaFreeSize + MI_AO_DMA_RESERVED_SIZE)
        {
            bHaveEnoughSize = TRUE;
            break;
        }

        if ((TRUE == bBlockEndless) && (_gastAoDevInfoUsr[AoDevId].bDevPause))
        {
            s32Ret = MI_AO_ERR_NOBUF;
            goto UNLOCK_AND_RETURN;
        }

        if ((TRUE == bBlockEndless) || (s32CheckTimes >= 0))
        {
            _MI_AO_mSleep(MI_AO_CHECK_INTERVAL_MS);
        }
    }

    if (FALSE == bHaveEnoughSize)
    {
        s32Ret = MI_AO_ERR_NOBUF;
        goto UNLOCK_AND_RETURN;
    }

    for (u32ChnIdx = 0; u32ChnIdx < u32ChnCnt; u32ChnIdx++)
    {
        pstChanInfo = &_gastAoDevInfoUsr[AoDevId].astChanInfo[u32ChnIdx];
        pstChnOutputQueue = &pstChanInfo->stChnOutputQueue;
        s32Ret = _MI_AO_QueueInsert(pstChnOutputQueue, (MI_U8 *)pstData->apVirAddr[u32ChnIdx],
                                    pstData->u32Len[u32ChnIdx]);
        if (MI_AO_ERR_BUF_FULL == s32Ret)
        {
            DBG_WRN(1484, "Dev%d Chn%d Chn output Queue has not enough space.\n", AoDevId, u32ChnIdx);
            bNoBuff = TRUE;
        }
    }

    s32Ret = _MI_AO_SendToChnInputPort(AoDevId, AoChn, pstChnOutputQueue, 0);
    if (MI_SUCCESS == s32Ret)
    {
        if (bNoBuff)
        {
            s32Ret = MI_AO_ERR_NOBUF;
        }
    }

UNLOCK_AND_RETURN:
    for (u32ChnIdx = 0; u32ChnIdx < u32ChnCnt; u32ChnIdx++)
    {
        _MI_AIO_ReadUnlock(&_gastAoDevInfoUsr[AoDevId].astChanInfo[u32ChnIdx].stChnBaseRwSem);
    }

    _MI_AIO_ReadUnlock(&_gastAoDevInfoUsr[AoDevId].stDevRwSem);

    return s32Ret;
}

MI_S32 MI_AO_PauseChn(MI_AUDIO_DEV AoDevId, MI_AO_CHN AoChn)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_AO_PauseDev_t stPauseDev;

    MI_AO_CHECK_DEVID(1519, AoDevId);

    _MI_AIO_ReadLock(&_gastAoDevInfoUsr[AoDevId].stDevRwSem);

    if (TRUE != _gastAoDevInfoUsr[AoDevId].bDevEnable)
    {
        s32Ret = MI_AO_ERR_NOT_ENABLED;
        DBG_ERR(1525, "Dev%d has not been enabled.\n", AoDevId);
        goto UNLOCK_AND_RETURN;
    }

    if (TRUE == _gastAoDevInfoUsr[AoDevId].bDevPause)
    {
        s32Ret = MI_AO_ERR_NOT_PERM;
        DBG_ERR(1532, "Dev%d has been paused.\n", AoDevId);
        goto UNLOCK_AND_RETURN;
    }

    stPauseDev.AoDevId = AoDevId;
    s32Ret = MI_SYSCALL(MI_AO_PAUSE_DEV, &stPauseDev);
    if (MI_SUCCESS == s32Ret)
    {
        _gastAoDevInfoUsr[AoDevId].bDevPause = TRUE;
    }
    else
    {
        DBG_ERR(1543, "Dev%d Chn%d failed to pause chn!!! error number:0x%x!!!\n", AoDevId, AoChn, s32Ret);
    }

UNLOCK_AND_RETURN:
    _MI_AIO_ReadUnlock(&_gastAoDevInfoUsr[AoDevId].stDevRwSem);

    return s32Ret;
}

MI_S32 MI_AO_ResumeChn(MI_AUDIO_DEV AoDevId, MI_AO_CHN AoChn)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_AO_ResumeDev_t stResumeDev;

    MI_AO_CHECK_DEVID(1561, AoDevId);

    _MI_AIO_ReadLock(&_gastAoDevInfoUsr[AoDevId].stDevRwSem);

    if (TRUE != _gastAoDevInfoUsr[AoDevId].bDevEnable)
    {
        s32Ret = MI_AO_ERR_NOT_ENABLED;
        DBG_ERR(1567, "Dev%d has not been enabled.\n", AoDevId);
        goto UNLOCK_AND_RETURN;
    }

    if (FALSE == _gastAoDevInfoUsr[AoDevId].bDevPause)
    {
        s32Ret = MI_AO_ERR_NOT_PERM;
        DBG_ERR(1574, "Dev%d Chn%d has been resumed.\n", AoDevId, AoChn);
        goto UNLOCK_AND_RETURN;
    }

    stResumeDev.AoDevId = AoDevId;
    s32Ret = MI_SYSCALL(MI_AO_RESUME_DEV, &stResumeDev);
    if (MI_SUCCESS == s32Ret)
    {
        _gastAoDevInfoUsr[AoDevId].bDevPause = FALSE;
    }
    else
    {
        DBG_ERR(1585, "Dev%d failed to resume chn!!! error number:0x%x!!!\n", AoDevId, s32Ret);
    }

UNLOCK_AND_RETURN:
    _MI_AIO_ReadUnlock(&_gastAoDevInfoUsr[AoDevId].stDevRwSem);

    return s32Ret;
}

MI_S32 MI_AO_ClearChnBuf(MI_AUDIO_DEV AoDevId, MI_AO_CHN AoChn)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_AO_ClearChnBuf_t stClearChnBuf;
    _MI_AO_QueueInfo_t *pstChnOutputQueue = NULL;

    MI_AO_CHECK_DEVID(1604, AoDevId);
    MI_AO_CHECK_CHNID(1605, AoDevId, AoChn);

    _MI_AIO_ReadLock(&_gastAoDevInfoUsr[AoDevId].stDevRwSem);
    _MI_AIO_ReadLock(&_gastAoDevInfoUsr[AoDevId].astChanInfo[AoChn].stChnBaseRwSem);

    if (TRUE != _gastAoDevInfoUsr[AoDevId].bDevEnable)
    {
        DBG_ERR(1612, "Dev%d has not been enabled.\n", AoDevId);
        s32Ret = MI_AO_ERR_NOT_ENABLED;
        goto UNLOCK_AND_RETURN;
    }

    if (TRUE != _gastAoDevInfoUsr[AoDevId].astChanInfo[AoChn].bChanEnable)
    {
        DBG_ERR(1619, "Dev%d Chn%d has not been enabled.\n", AoDevId, AoChn);
        s32Ret = MI_AO_ERR_NOT_ENABLED;
        goto UNLOCK_AND_RETURN;
    }

    stClearChnBuf.AoDevId = AoDevId;
    stClearChnBuf.AoChn = AoChn;
    s32Ret = MI_SYSCALL(MI_AO_CLEAR_CHN_BUF, &stClearChnBuf);
    if (MI_SUCCESS == s32Ret)
    {
        pstChnOutputQueue = &_gastAoDevInfoUsr[AoDevId].astChanInfo[AoChn].stChnOutputQueue;
        _MI_AO_QueueClear(pstChnOutputQueue);
    }
    else
    {
        DBG_ERR(1636, "Dev%d Chn%d failed to clear chn buffer!!! error number:0x%x!!!\n", AoDevId, AoChn, s32Ret);
    }

UNLOCK_AND_RETURN:
    _MI_AIO_ReadUnlock(&_gastAoDevInfoUsr[AoDevId].astChanInfo[AoChn].stChnBaseRwSem);
    _MI_AIO_ReadUnlock(&_gastAoDevInfoUsr[AoDevId].stDevRwSem);

    return s32Ret;
}

MI_S32 MI_AO_QueryChnStat(MI_AUDIO_DEV AoDevId, MI_AO_CHN AoChn, MI_AO_ChnState_t *pstStatus)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_AO_QueryChnStat_t stQueryChnStat;

    MI_AO_CHECK_DEVID(1650, AoDevId);
    MI_AO_CHECK_CHNID(1651, AoDevId, AoChn);
    MI_AO_CHECK_POINTER(1652, pstStatus);

    if (TRUE != _gastAoDevInfoUsr[AoDevId].bDevEnable)
    {
        DBG_ERR(1656, "Dev%d has not been enabled.\n", AoDevId);
        s32Ret = MI_AO_ERR_NOT_ENABLED;
        goto UNLOCK_AND_RETURN;
    }

    if (TRUE != _gastAoDevInfoUsr[AoDevId].astChanInfo[AoChn].bChanEnable)
    {
        DBG_ERR(1663, "Dev%d Chn%d has not been enabled.\n", AoDevId, AoChn);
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
        DBG_ERR(1679, "Dev%d Chn%d failed to get dma buffer info!!! error number:0x%x!!!\n", AoDevId, AoChn, s32Ret);
    }

UNLOCK_AND_RETURN:
    return s32Ret;
}

MI_S32 MI_AO_SetVolume(MI_AUDIO_DEV AoDevId, MI_AO_CHN AoChn, MI_S32 s32VolumeDb, MI_AO_GainFading_e eFading)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_AO_SetVolume_t stSetVolume;

    stSetVolume.AoDevId = AoDevId;
    stSetVolume.AoChn = AoChn;
    stSetVolume.s32VolumeDb = s32VolumeDb;
    stSetVolume.eFading = eFading;
    s32Ret = MI_SYSCALL(MI_AO_SET_VOLUME, &stSetVolume);
    if (MI_SUCCESS != s32Ret)
    {
        DBG_ERR(1698, "Dev%d failed to set valume!!! error number:0x%x!!!\n", AoDevId, s32Ret);
    }

    return s32Ret;
}

MI_S32 MI_AO_GetVolume(MI_AUDIO_DEV AoDevId, MI_AO_CHN AoChn, MI_S32 *ps32VolumeDb)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_AO_GetVolume_t stGetVolume;

    memset(&stGetVolume, 0, sizeof(MI_AO_GetVolume_t));
    stGetVolume.AoDevId = AoDevId;
    stGetVolume.AoChn = AoChn;
    s32Ret = MI_SYSCALL(MI_AO_GET_VOLUME, &stGetVolume);
    if (MI_SUCCESS == s32Ret)
    {
        *ps32VolumeDb = stGetVolume.s32VolumeDb;
    }
    else
    {
        DBG_ERR(1720, "Dev%d failed to get valume!!! error number:0x%x!!!\n", AoDevId, s32Ret);
    }

    return s32Ret;
}

MI_S32 MI_AO_SetLRVolume(MI_AUDIO_DEV AoDevId, MI_AO_CHN AoChn, MI_S32 s32LeftVolumeDb, MI_S32 s32RightVolumeDb,
                         MI_AO_GainFading_e eFading)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_AO_SetLRVolume_t stSetVolume;

    stSetVolume.AoDevId          = AoDevId;
    stSetVolume.AoChn            = AoChn;
    stSetVolume.s32LeftVolumeDb  = s32LeftVolumeDb;
    stSetVolume.s32RightVolumeDb = s32RightVolumeDb;
    stSetVolume.eFading          = eFading;
    s32Ret = MI_SYSCALL(MI_AO_SET_LR_VOLUME, &stSetVolume);
    if (MI_SUCCESS != s32Ret)
    {
        DBG_ERR(1742, "Dev%d failed to set LR valume!!! error number:0x%x!!!\n", AoDevId, s32Ret);
    }

    return s32Ret;
}

MI_S32 MI_AO_GetLRVolume(MI_AUDIO_DEV AoDevId, MI_AO_CHN AoChn, MI_S32 *ps32LeftVolumeDb, MI_S32 *ps32RightVolumeDb)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_AO_GetLRVolume_t stGetVolume;

    memset(&stGetVolume, 0, sizeof(MI_AO_GetLRVolume_t));
    stGetVolume.AoDevId = AoDevId;
    stGetVolume.AoChn   = AoChn;
    s32Ret = MI_SYSCALL(MI_AO_GET_LR_VOLUME, &stGetVolume);
    if (MI_SUCCESS == s32Ret)
    {
        *ps32LeftVolumeDb  = stGetVolume.s32LeftVolumeDb;
        *ps32RightVolumeDb = stGetVolume.s32RightVolumeDb;
    }
    else
    {
        DBG_ERR(1765, "Dev%d failed to get LR valume!!! error number:0x%x!!!\n", AoDevId, s32Ret);
    }

    return s32Ret;
}

MI_S32 MI_AO_SetMute(MI_AUDIO_DEV AoDevId, MI_AO_CHN AoChn, MI_BOOL bEnable)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_AO_SetMute_t stSetMute;

    memset(&stSetMute, 0, sizeof(MI_AO_SetMute_t));
    stSetMute.AoDevId = AoDevId;
    stSetMute.AoChn = AoChn;
    stSetMute.bEnable = bEnable;
    s32Ret = MI_SYSCALL(MI_AO_SET_MUTE, &stSetMute);
    if (MI_SUCCESS != s32Ret)
    {
        DBG_ERR(1739, "Dev%d Chn%d failed to set mute!!! error number:0x%x!!!\n", AoDevId, AoChn, s32Ret);
    }

    return s32Ret;
}

MI_S32 MI_AO_GetMute(MI_AUDIO_DEV AoDevId, MI_AO_CHN AoChn, MI_BOOL *pbEnable)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_AO_GetMute_t stGetMute;

    memset(&stGetMute, 0, sizeof(MI_AO_GetMute_t));
    stGetMute.AoDevId = AoDevId;
    stGetMute.AoChn = AoChn;
    s32Ret = MI_SYSCALL(MI_AO_GET_MUTE, &stGetMute);
    if (MI_SUCCESS == s32Ret)
    {
        *pbEnable = stGetMute.bEnable;
    }
    else
    {
        DBG_ERR(1760, "Dev%d Chn%d failed to get mute!!! error number:0x%x!!!\n", AoDevId, AoChn, s32Ret);
    }

    return s32Ret;
}

MI_S32 MI_AO_ClrPubAttr(MI_AUDIO_DEV AoDevId)
{
    MI_S32 s32Ret = MI_SUCCESS;

    s32Ret = MI_SYSCALL(MI_AO_CLR_PUB_ATTR, &AoDevId);
    if (MI_SUCCESS != s32Ret)
    {
        DBG_ERR(1773, "Dev%d failed to clear pub attr!!! error number:0x%x!!!\n", AoDevId, s32Ret);
    }

    return s32Ret;
}

MI_S32 MI_AO_GetAoStartPts(MI_AUDIO_DEV AoDevId, MI_U64 *pu64StartPts)
{
    DBG_ERR(1781, "This chip is not supported!!!\n");
    return MI_AO_ERR_NOT_SUPPORT;
}

MI_S32 MI_AO_ReadAoData(MI_AUDIO_DEV AoDevId, MI_U8 *pu8Buff, MI_U32 u32Count)
{
    DBG_ERR(1787, "This chip is not supported!!!\n");
    return MI_AO_ERR_NOT_SUPPORT;
}

MI_S32 MI_AO_LseekAoData(MI_AUDIO_DEV AoDevId, MI_S64 s64Offset, MI_S32 s32Origin)
{
    DBG_ERR(1793, "This chip is not supported!!!\n");
    return MI_AO_ERR_NOT_SUPPORT;
}

MI_S32 MI_AO_SetChnParam(MI_AUDIO_DEV AoDevId, MI_AO_CHN AoChn, MI_AO_ChnParam_t *pstChnParam)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_AO_SetChnParam_t stSetChnParam;

    memcpy(&stSetChnParam.stChnParam, pstChnParam, sizeof(MI_AO_ChnParam_t));
    stSetChnParam.AoDevId = AoDevId;
    stSetChnParam.AoChn = AoChn;
    s32Ret = MI_SYSCALL(MI_AO_SET_CHN_PARAM, &stSetChnParam);
    if (MI_SUCCESS != s32Ret)
    {
        DBG_ERR(1809, "Dev%d Chn%d failed to set channel paramter!!! error number:0x%x!!!\n", AoDevId, AoChn,
                s32Ret);
    }

    return s32Ret;
}

MI_S32 MI_AO_GetChnParam(MI_AUDIO_DEV AoDevId, MI_AO_CHN AoChn, MI_AO_ChnParam_t *pstChnParam)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_AO_GetChnParam_t stGetChnParam;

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
        DBG_ERR(1832, "Dev%d Chn%d failed to get channel paramter!!! error number:0x%x!!!\n", AoDevId, AoChn,
                s32Ret);
    }

    return s32Ret;
}

MI_S32 MI_AO_SetSrcGain(MI_AUDIO_DEV AoDevId, MI_S32 s32VolumeDb)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_AO_SetSrcGain_t stSetSrcGain;

    stSetSrcGain.AoDevId = AoDevId;
    stSetSrcGain.s32VolumeDb = s32VolumeDb;
    s32Ret = MI_SYSCALL(MI_AO_SET_SRC_GAIN, &stSetSrcGain);
    if (MI_SUCCESS != s32Ret)
    {
        DBG_ERR(1849, "Dev%d failed to set src gain!!! error number:0x%x!!!\n", AoDevId, s32Ret);
    }

    return s32Ret;
}

MI_S32 MI_AO_Init(void)
{
    _MI_AO_InitGlobalData();

    return MI_SYSCALL_VOID(MI_AO_INIT);
}

MI_S32 MI_AO_DeInit(void)
{
    return MI_SYSCALL_VOID(MI_AO_DEINIT);
}

MI_S32 MI_AO_EnableReSmp(MI_AUDIO_DEV AoDevId, MI_AO_CHN AoChn, MI_AUDIO_SampleRate_e eInSampleRate)
{
    MI_S32 s32Ret = MI_AO_ERR_NOT_SUPPORT;

    DBG_ERR(1886, "This interface is no longer supported in this version.\n");

    return s32Ret;
}

MI_S32 MI_AO_DisableReSmp(MI_AUDIO_DEV AoDevId, MI_AO_CHN AoChn)
{
    MI_S32 s32Ret = MI_AO_ERR_NOT_SUPPORT;

    DBG_ERR(1901, "This interface is no longer supported in this version.\n");

    return s32Ret;
}

MI_S32 MI_AO_SetVqeAttr(MI_AUDIO_DEV AoDevId, MI_AO_CHN AoChn, MI_AO_VqeConfig_t *pstVqeConfig)
{
    MI_S32 s32Ret = MI_AO_ERR_NOT_SUPPORT;

    DBG_ERR(1916, "This interface is no longer supported in this version.\n");

    return s32Ret;
}

MI_S32 MI_AO_GetVqeAttr(MI_AUDIO_DEV AoDevId, MI_AO_CHN AoChn, MI_AO_VqeConfig_t *pstVqeConfig)
{
    MI_S32 s32Ret = MI_AO_ERR_NOT_SUPPORT;

    DBG_ERR(1931, "This interface is no longer supported in this version.\n");

    return s32Ret;
}

MI_S32 MI_AO_EnableVqe(MI_AUDIO_DEV AoDevId, MI_AO_CHN AoChn)
{
    MI_S32 s32Ret = MI_AO_ERR_NOT_SUPPORT;

    DBG_ERR(1946, "This interface is no longer supported in this version.\n");

    return s32Ret;
}

MI_S32 MI_AO_DisableVqe(MI_AUDIO_DEV AoDevId, MI_AO_CHN AoChn)
{
    MI_S32 s32Ret = MI_AO_ERR_NOT_SUPPORT;

    DBG_ERR(1961, "This interface is no longer supported in this version.\n");

    return s32Ret;
}

MI_S32 MI_AO_SetAdecAttr(MI_AUDIO_DEV AoDevId, MI_AO_CHN AoChn, MI_AO_AdecConfig_t *pstAdecConfig)
{
    MI_S32 s32Ret = MI_AO_ERR_NOT_SUPPORT;

    DBG_ERR(1976, "This interface is no longer supported in this version.\n");

    return s32Ret;
}

MI_S32 MI_AO_GetAdecAttr(MI_AUDIO_DEV AoDevId, MI_AO_CHN AoChn, MI_AO_AdecConfig_t *pstAdecConfig)
{
    MI_S32 s32Ret = MI_AO_ERR_NOT_SUPPORT;

    DBG_ERR(1991, "This interface is no longer supported in this version.\n");

    return s32Ret;
}

MI_S32 MI_AO_EnableAdec(MI_AUDIO_DEV AoDevId, MI_AO_CHN AoChn)
{
    MI_S32 s32Ret = MI_AO_ERR_NOT_SUPPORT;

    DBG_ERR(2006, "This interface is no longer supported in this version.\n");

    return s32Ret;
}

MI_S32 MI_AO_DisableAdec(MI_AUDIO_DEV AoDevId, MI_AO_CHN AoChn)
{
    MI_S32 s32Ret = MI_AO_ERR_NOT_SUPPORT;

    DBG_ERR(2021, "This interface is no longer supported in this version.\n");

    return s32Ret;
}

MI_S32 MI_AO_InitDev(MI_AO_InitParam_t *pstInitParam)
{
    MI_S32 s32Ret = MI_SUCCESS;

    s32Ret = _MI_WRAPPER_DEVICE_Open();
    if (s32Ret < 0)
    {
        return E_MI_ERR_FAILED;
    }

    return MI_SUCCESS;
}

MI_S32 MI_AO_DeInitDev(void)
{
    MI_S32 s32Ret = MI_SUCCESS;

    s32Ret = MI_SYSCALL_CLOSE();

    return s32Ret;
}
