#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <errno.h>
#include <fcntl.h>
#include <unistd.h>
#include <sys/ioctl.h>
#include <sys/select.h>
#include <sys/time.h>

#include "cam_os_wrapper.h"
#include "../include/mi_aio_rwlock.h"
#include "mi_common_datatype.h"
#include "mi_syscall.h"
#include "mi_sys_datatype.h"
#include "mi_aio_datatype.h"
#include "mi_ai_datatype.h"
#include "ai_ioctl.h"
#include "mi_print.h"
#include "mi_sys.h"

#define MI_AI_DEV_NUM_MAX      (8)
#define MI_AI_CHN_NUM_MAX      (8)
#define MI_AI_WAIT_SLICE_MS    (100)
#define MI_AI_ECHO_SRC_NUM_MAX (2)

#define MI_AI_CHECK_DEVID(line, AiDevId)                                                                      \
    if ((AiDevId) < 0 || (AiDevId) >= _MI_AI_GetDevNumOfChip())                                               \
    {                                                                                                         \
        DBG_ERR(line, "[%s:%d] invalid device id[%d], support device id[0, %d].\n", __func__, line, AiDevId,  \
                _MI_AI_GetDevNumOfChip() - 1);                                                                \
        return MI_AI_ERR_INVALID_DEVID;                                                                       \
    }

#define MI_AI_CHECK_CHNID(line, AiDevId, AiChn)                                                               \
    if (0 == _gastAiDevInfoUsr[AiDevId].stDevAttr.u32ChnCnt)                                                  \
    {                                                                                                         \
        DBG_ERR(line, "[%s:%d] device[%d] has not set device attr.\n", __func__, line, AiDevId);              \
        return MI_AI_ERR_INVALID_CHNID;                                                                       \
    }                                                                                                         \
    if ((AiChn) < 0 || (AiChn) >= _gastAiDevInfoUsr[AiDevId].stDevAttr.u32ChnCnt)                             \
    {                                                                                                         \
        DBG_ERR(line, "[%s:%d] invalid channel id[%d], support device id[0, %d].\n", __func__, line, AiChn,   \
                _gastAiDevInfoUsr[AiDevId].stDevAttr.u32ChnCnt - 1);                                          \
        return MI_AI_ERR_INVALID_CHNID;                                                                       \
    }

#define MI_AI_CHECK_POINTER(line, ptr)                                \
    if (NULL == (ptr))                                                \
    {                                                                 \
        DBG_ERR(line, "[%s:%d] null pointer.\n", __func__, line);     \
        return MI_AI_ERR_NULL_PTR;                                    \
    }

MI_MODULE_DEFINE()

typedef struct _MI_AI_ChanInfoUsr_s
{
    MI_BOOL bChanEnable;
    MI_SYS_BUF_HANDLE hBufHandle;
    void *pVirBufAddr;
    _MI_AIO_RwLock_t stChnBaseRwSem;
    MI_U32 u32Seq;
    MI_S32 s32ChnFd;
} _MI_AI_ChanInfoUsr_t;

typedef struct _MI_AI_DevInfoUsr_s
{
    MI_BOOL bDevEnable;
    MI_BOOL bDevAttrSet;
    MI_AUDIO_Attr_t stDevAttr;
    _MI_AI_ChanInfoUsr_t astChanInfo[MI_AI_CHN_NUM_MAX];
    MI_U64 u64PhyBufAddr;
    _MI_AIO_RwLock_t stDevRwSem;
} _MI_AI_DevInfoUsr_t;

typedef enum MI_AI_DumpType_e
{
    MI_AI_DUMP_PCM,
    MI_AI_DUMP_ECHO,
} MI_AI_DumpType;

static inline MI_S32 _MI_AI_InitGlobalData(void);
static MI_S32 _MI_AI_OpenDumpFile(MI_AUDIO_DEV AiDevId, MI_AI_CHN AiChn, MI_AI_DumpType type);
static MI_S32 _MI_AI_CloseDumpFile(MI_AUDIO_DEV AiDevId, MI_AI_CHN AiChn, MI_AI_DumpType type);
static inline MI_U8 _MI_AI_GetDevNumOfChip(void);
extern inline MI_S32 _MI_AI_InitModule(void);

static MI_U8 u8ChipDevNum;
static MI_BOOL bInitLock;
static _MI_AI_DevInfoUsr_t *_gastAiDevInfoUsr;

static FILE *_gastPcmData[MI_AI_DEV_NUM_MAX][MI_AI_CHN_NUM_MAX];
static FILE *_gastEchoData[MI_AI_DEV_NUM_MAX][MI_AI_CHN_NUM_MAX][MI_AI_ECHO_SRC_NUM_MAX];

static inline MI_S32 _MI_AI_InitGlobalData(void)
{
    MI_U32 u32DeviceIdx = 0, u32DeviceNum = 0, u32ChannelIdx = 0;

    if (NULL == _gastAiDevInfoUsr)
    {
        u32DeviceNum      = _MI_AI_GetDevNumOfChip();
        if (0 == u32DeviceNum)
        {
            return MI_AI_ERR_SYS_NOTREADY;
        }

        _gastAiDevInfoUsr = (_MI_AI_DevInfoUsr_t *)CamOsMemAlloc(sizeof(_MI_AI_DevInfoUsr_t) * u32DeviceNum);
        if (NULL == _gastAiDevInfoUsr)
        {
            DBG_ERR(389, "Failed to alloc memory for AI global data.\n");
            return MI_AI_ERR_NOMEM;
        }

        memset(_gastAiDevInfoUsr, 0, sizeof(_MI_AI_DevInfoUsr_t) * u32DeviceNum);

        for (u32DeviceIdx = 0; u32DeviceIdx < u32DeviceNum; u32DeviceIdx++)
        {
            for (u32ChannelIdx = 0; u32ChannelIdx < MI_AI_CHN_NUM_MAX; u32ChannelIdx++)
            {
                _gastAiDevInfoUsr[u32DeviceIdx].astChanInfo[u32ChannelIdx].s32ChnFd = -1;
            }
        }
    }

    return MI_SUCCESS;
}

static MI_S32 _MI_AI_OpenDumpFile(MI_AUDIO_DEV AiDevId, MI_AI_CHN AiChn, MI_AI_DumpType type)
{
    MI_U32 u32ChnIdx = 0;
    MI_U32 u32ChnCnt = 0;
    MI_U32 u32SrcIdx = 0;
    char *pEnvValue  = NULL;
    char tmpDumpFileName[512];
    char soundModeStr[128];
    MI_AUDIO_SampleRate_e eSampleRate = _gastAiDevInfoUsr[AiDevId].stDevAttr.eSamplerate;

    MI_AI_CHECK_DEVID(422, AiDevId);
    MI_AI_CHECK_CHNID(423, AiDevId, AiChn);

    if (MI_AI_DUMP_PCM == type)
    {
        pEnvValue = getenv("MI_AI_DUMP_PCM_ENABLE");
    }
    else if (MI_AI_DUMP_ECHO == type)
    {
        pEnvValue = getenv("MI_AI_DUMP_ECHO_ENABLE");
    }

    if ((NULL != pEnvValue) && (0 != pEnvValue[0]) && (1 == atoi(pEnvValue)))
    {
        pEnvValue = getenv("MI_AI_DUMP_PATH");
        if ((NULL != pEnvValue) && (0 != pEnvValue[0]))
        {
            if (E_MI_AUDIO_SOUND_MODE_QUEUE == _gastAiDevInfoUsr[AiDevId].stDevAttr.eSoundmode)
            {
                u32ChnIdx = 0;
                u32ChnCnt = _gastAiDevInfoUsr[AiDevId].stDevAttr.u32ChnCnt;
            }
            else if ((E_MI_AUDIO_SOUND_MODE_MONO == _gastAiDevInfoUsr[AiDevId].stDevAttr.eSoundmode)
                     || (E_MI_AUDIO_SOUND_MODE_STEREO == _gastAiDevInfoUsr[AiDevId].stDevAttr.eSoundmode))
            {
                u32ChnIdx = AiChn;
                u32ChnCnt = AiChn + 1;
            }

            memset(soundModeStr, 0, sizeof(soundModeStr));

            switch (_gastAiDevInfoUsr[AiDevId].stDevAttr.eSoundmode)
            {
                case E_MI_AUDIO_SOUND_MODE_MONO:
                case E_MI_AUDIO_SOUND_MODE_QUEUE:
                    strcpy(soundModeStr, "Mono");
                    break;

                case E_MI_AUDIO_SOUND_MODE_STEREO:
                    strcpy(soundModeStr, "Stereo");
                    break;

                default:
                    break;
            }

            for (; u32ChnIdx < u32ChnCnt; u32ChnIdx++)
            {
                if (MI_AI_DUMP_PCM == type)
                {
                    memset(tmpDumpFileName, 0, sizeof(tmpDumpFileName));
                    snprintf(tmpDumpFileName, sizeof(tmpDumpFileName) - 1, "%s/MI_AI_Dev%dChn%d_%dK_%s.pcm", pEnvValue,
                             AiDevId, u32ChnIdx, eSampleRate / 1000, soundModeStr);

                    _gastPcmData[AiDevId][u32ChnIdx] = fopen(tmpDumpFileName, "w+");
                    if (NULL == _gastPcmData[AiDevId][u32ChnIdx])
                    {
                        DBG_ERR(495, "Open dump pcm file failed! Dev[%d] Chn[%d] Path[%s] \n", AiDevId, u32ChnIdx,
                                pEnvValue);
                    }
                }
                else if (MI_AI_DUMP_ECHO == type)
                {
                    if ((E_MI_AUDIO_SOUND_MODE_MONO == _gastAiDevInfoUsr[AiDevId].stDevAttr.eSoundmode)
                        || (E_MI_AUDIO_SOUND_MODE_STEREO == _gastAiDevInfoUsr[AiDevId].stDevAttr.eSoundmode)
                        || ((E_MI_AUDIO_SOUND_MODE_QUEUE == _gastAiDevInfoUsr[AiDevId].stDevAttr.eSoundmode)
                            && (0 == u32ChnIdx)))
                    {
                        for (u32SrcIdx = 0; u32SrcIdx < MI_AI_ECHO_SRC_NUM_MAX; u32SrcIdx++)
                        {
                            memset(tmpDumpFileName, 0, sizeof(tmpDumpFileName));
                            snprintf(tmpDumpFileName, sizeof(tmpDumpFileName) - 1,
                                     "%s/MI_AI_Dev%dChn%dSrc%d_%dK_Echo_%s.pcm", pEnvValue, AiDevId, u32ChnIdx,
                                     u32SrcIdx, eSampleRate / 1000, soundModeStr);

                            _gastEchoData[AiDevId][u32ChnIdx][u32SrcIdx] = fopen(tmpDumpFileName, "w+");
                            if (NULL == _gastEchoData[AiDevId][u32ChnIdx][u32SrcIdx])
                            {
                                DBG_ERR(515, "Open dump echo file failed! Dev[%d] Chn[%d] Src[%d] Path[%s] \n",
                                        AiDevId, u32ChnIdx, u32SrcIdx, pEnvValue);
                            }
                        }
                    }
                }
            }
        }
        else
        {
            DBG_ERR(526, "Env variable \"MI_AI_DUMP_PATH\" has not set!!!\n");
        }
    }

    return MI_SUCCESS;
}

static MI_S32 _MI_AI_CloseDumpFile(MI_AUDIO_DEV AiDevId, MI_AI_CHN AiChn, MI_AI_DumpType type)
{
    MI_U32 u32ChnIdx = 0;
    MI_U32 u32ChnCnt = 0;
    MI_U32 u32SrcIdx = 0;

    MI_AI_CHECK_DEVID(539, AiDevId);
    MI_AI_CHECK_CHNID(540, AiDevId, AiChn);

    if (E_MI_AUDIO_SOUND_MODE_QUEUE == _gastAiDevInfoUsr[AiDevId].stDevAttr.eSoundmode)
    {
        u32ChnIdx = 0;
        u32ChnCnt = _gastAiDevInfoUsr[AiDevId].stDevAttr.u32ChnCnt;
    }
    else if ((E_MI_AUDIO_SOUND_MODE_MONO == _gastAiDevInfoUsr[AiDevId].stDevAttr.eSoundmode)
             || (E_MI_AUDIO_SOUND_MODE_STEREO == _gastAiDevInfoUsr[AiDevId].stDevAttr.eSoundmode))
    {
        u32ChnIdx = AiChn;
        u32ChnCnt = AiChn + 1;
    }

    for (; u32ChnIdx < u32ChnCnt; u32ChnIdx++)
    {
        if (MI_AI_DUMP_PCM == type)
        {
            if (NULL != _gastPcmData[AiDevId][u32ChnIdx])
            {
                fclose(_gastPcmData[AiDevId][u32ChnIdx]);
                _gastPcmData[AiDevId][u32ChnIdx] = NULL;
            }
        }
        else if (MI_AI_DUMP_ECHO == type)
        {
            for (u32SrcIdx = 0; u32SrcIdx < MI_AI_ECHO_SRC_NUM_MAX; u32SrcIdx++)
            {
                if (NULL != _gastEchoData[AiDevId][u32ChnIdx][u32SrcIdx])
                {
                    fclose(_gastEchoData[AiDevId][u32ChnIdx][u32SrcIdx]);
                    _gastEchoData[AiDevId][u32ChnIdx][u32SrcIdx] = NULL;
                }
            }
        }
    }

    return MI_SUCCESS;
}

static inline MI_U8 _MI_AI_GetDevNumOfChip(void)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_AI_GetChipDevNum_t stGetChipDevNum;

    if (0 != u8ChipDevNum)
    {
        return u8ChipDevNum;
    }

    memset(&stGetChipDevNum, 0, sizeof(stGetChipDevNum));
    s32Ret = MI_SYSCALL(MI_AI_GET_CHIP_DEV_NUM, &stGetChipDevNum);
    if (MI_SUCCESS != s32Ret)
    {
        DBG_ERR(603, "Can not get AI dev num of this chip!!!\n");
        u8ChipDevNum = 0;
    }
    else
    {
        u8ChipDevNum = stGetChipDevNum.u8ChipDevNum;
    }

    return u8ChipDevNum;
}

inline MI_S32 _MI_AI_InitModule(void)
{
    MI_U32 u32DevIdx = 0, u32ChnIdx = 0, u32DevNum = 0;
    MI_S32 s32Ret;

    s32Ret = _MI_AI_InitGlobalData();
    if (MI_SUCCESS != s32Ret)
    {
        return s32Ret;
    }

    if (FALSE == bInitLock)
    {
        u32DevNum = _MI_AI_GetDevNumOfChip();
        for (u32DevIdx = 0; u32DevIdx < u32DevNum; u32DevIdx++)
        {
            _MI_AIO_RwLockInit(&_gastAiDevInfoUsr[u32DevIdx].stDevRwSem);
            for (u32ChnIdx = 0; u32ChnIdx < MI_AI_CHN_NUM_MAX; u32ChnIdx++)
            {
                _MI_AIO_RwLockInit(&_gastAiDevInfoUsr[u32DevIdx].astChanInfo[u32ChnIdx].stChnBaseRwSem);
            }
        }
        bInitLock = TRUE;
    }

    return MI_SUCCESS;
}

MI_S32 MI_AI_SetPubAttr(MI_AUDIO_DEV AiDevId, MI_AUDIO_Attr_t *pstAttr)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_AI_SetPubAttr_t stSetPubAttr;

    s32Ret = _MI_AI_InitModule();
    if (MI_SUCCESS != s32Ret)
    {
        return s32Ret;
    }

    MI_AI_CHECK_DEVID(647, AiDevId);
    MI_AI_CHECK_POINTER(648, pstAttr);

    _MI_AIO_WriteLock(&_gastAiDevInfoUsr[AiDevId].stDevRwSem);

    stSetPubAttr.AiDevId = AiDevId;
    memcpy(&stSetPubAttr.stAttr, pstAttr, sizeof(MI_AUDIO_Attr_t));
    s32Ret = MI_SYSCALL(MI_AI_SET_PUB_ATTR, &stSetPubAttr);
    if (MI_SUCCESS == s32Ret)
    {
        _gastAiDevInfoUsr[AiDevId].bDevAttrSet = TRUE;
        memcpy(&_gastAiDevInfoUsr[AiDevId].stDevAttr, pstAttr, sizeof(MI_AUDIO_Attr_t));
    }
    else
    {
        DBG_ERR(663, "Dev%d failed to set pub attr!!! error number:0x%x!!!\n", AiDevId, s32Ret);
    }

    _MI_AIO_WriteUnlock(&_gastAiDevInfoUsr[AiDevId].stDevRwSem);

    return s32Ret;
}

MI_S32 MI_AI_GetPubAttr(MI_AUDIO_DEV AiDevId, MI_AUDIO_Attr_t *pstAttr)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_AI_GetPubAttr_t stGetPubAttr;

    s32Ret = _MI_AI_InitModule();
    if (MI_SUCCESS != s32Ret)
    {
        return s32Ret;
    }

    MI_AI_CHECK_DEVID(678, AiDevId);
    MI_AI_CHECK_POINTER(679, pstAttr);

    _MI_AIO_ReadLock(&_gastAiDevInfoUsr[AiDevId].stDevRwSem);

    memset(&stGetPubAttr, 0, sizeof(stGetPubAttr));
    stGetPubAttr.AiDevId = AiDevId;
    s32Ret = MI_SYSCALL(MI_AI_GET_PUB_ATTR, &stGetPubAttr);
    if (MI_SUCCESS == s32Ret)
    {
        memcpy(pstAttr, &stGetPubAttr.stAttr, sizeof(MI_AUDIO_Attr_t));
    }
    else
    {
        DBG_ERR(691, "Dev%d failed to get pub attr!!! error number:0x%x!!!\n", AiDevId, s32Ret);
    }

    _MI_AIO_ReadUnlock(&_gastAiDevInfoUsr[AiDevId].stDevRwSem);

    return s32Ret;
}

MI_S32 MI_AI_Enable(MI_AUDIO_DEV AiDevId)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_U32 u32ChnIdx = 0;

    MI_AI_CHECK_DEVID(705, AiDevId);

    _MI_AIO_WriteLock(&_gastAiDevInfoUsr[AiDevId].stDevRwSem);

    s32Ret = MI_SYSCALL(MI_AI_ENABLE, &AiDevId);
    if (MI_SUCCESS == s32Ret)
    {
        _gastAiDevInfoUsr[AiDevId].bDevEnable = TRUE;

        for (u32ChnIdx = 0; u32ChnIdx < _gastAiDevInfoUsr[AiDevId].stDevAttr.u32ChnCnt; u32ChnIdx++)
        {
            _gastAiDevInfoUsr[AiDevId].astChanInfo[u32ChnIdx].u32Seq = 0;
        }
    }
    else
    {
        DBG_ERR(721, "Dev%d failed to enable!!! error number:0x%x!!!\n", AiDevId, s32Ret);
    }

    _MI_AIO_WriteUnlock(&_gastAiDevInfoUsr[AiDevId].stDevRwSem);

    return s32Ret;
}

MI_S32 MI_AI_Disable(MI_AUDIO_DEV AiDevId)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_U32 u32ChnIdx = 0;

    MI_AI_CHECK_DEVID(734, AiDevId);

    _MI_AIO_WriteLock(&_gastAiDevInfoUsr[AiDevId].stDevRwSem);

    s32Ret = MI_SYSCALL(MI_AI_DISABLE, &AiDevId);
    if (MI_SUCCESS == s32Ret)
    {
        for (u32ChnIdx = 0; u32ChnIdx < _gastAiDevInfoUsr[AiDevId].stDevAttr.u32ChnCnt; u32ChnIdx++)
        {
            _MI_AIO_WriteLock(&_gastAiDevInfoUsr[AiDevId].astChanInfo[u32ChnIdx].stChnBaseRwSem);
            if (-1 != _gastAiDevInfoUsr[AiDevId].astChanInfo[u32ChnIdx].s32ChnFd)
            {
                MI_SYS_CloseFd(_gastAiDevInfoUsr[AiDevId].astChanInfo[u32ChnIdx].s32ChnFd);
            }
            if (TRUE == _gastAiDevInfoUsr[AiDevId].astChanInfo[u32ChnIdx].bChanEnable)
            {
                _MI_AI_CloseDumpFile(AiDevId, u32ChnIdx, MI_AI_DUMP_PCM);
                _MI_AI_CloseDumpFile(AiDevId, u32ChnIdx, MI_AI_DUMP_ECHO);
            }
            _gastAiDevInfoUsr[AiDevId].astChanInfo[u32ChnIdx].s32ChnFd    = -1;
            _gastAiDevInfoUsr[AiDevId].astChanInfo[u32ChnIdx].bChanEnable = FALSE;
            _gastAiDevInfoUsr[AiDevId].astChanInfo[u32ChnIdx].u32Seq      = 0;
            _gastAiDevInfoUsr[AiDevId].astChanInfo[u32ChnIdx].hBufHandle  = 0;
            _gastAiDevInfoUsr[AiDevId].astChanInfo[u32ChnIdx].pVirBufAddr = NULL;
            _MI_AIO_WriteUnlock(&_gastAiDevInfoUsr[AiDevId].astChanInfo[u32ChnIdx].stChnBaseRwSem);
        }

        _gastAiDevInfoUsr[AiDevId].bDevEnable = FALSE;
    }
    else
    {
        DBG_ERR(759, "Dev%d failed to disable!!! error number:0x%x!!!\n", AiDevId, s32Ret);
    }

    _MI_AIO_WriteUnlock(&_gastAiDevInfoUsr[AiDevId].stDevRwSem);

    return s32Ret;
}

MI_S32 MI_AI_EnableChn(MI_AUDIO_DEV AiDevId, MI_AI_CHN AiChn)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_AI_EnableChn_t stEnableChn;
    MI_SYS_ChnPort_t stChnPort;
    MI_S32 s32Fd;

    MI_AI_CHECK_DEVID(778, AiDevId);
    MI_AI_CHECK_CHNID(781, AiDevId, AiChn);

    _MI_AIO_ReadLock(&_gastAiDevInfoUsr[AiDevId].stDevRwSem);
    _MI_AIO_WriteLock(&_gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].stChnBaseRwSem);

    stEnableChn.AiDevId = AiDevId;
    stEnableChn.AiChn   = AiChn;
    s32Ret = MI_SYSCALL(MI_AI_ENABLE_CHN, &stEnableChn);
    if (MI_SUCCESS == s32Ret)
    {
        if (-1 == _gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].s32ChnFd)
        {
            stChnPort.eModId    = E_MI_MODULE_ID_AI;
            stChnPort.u32DevId  = AiDevId;
            stChnPort.u32ChnId  = AiChn;
            stChnPort.u32PortId = 0;

            s32Ret = MI_SYS_GetFd(&stChnPort, &s32Fd);
            if (MI_SUCCESS != s32Ret)
            {
                DBG_ERR(803, "Dev%d Chn%d failed to MI_SYS_GetFd!!!\n", AiDevId, AiChn);
                goto EXIT;
            }

            _gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].s32ChnFd = s32Fd;
            DBG_INFO(809, "Dev%d Chn%d get fd[%d] from sys.\n", AiDevId, AiChn, s32Fd);
        }

        _MI_AI_OpenDumpFile(AiDevId, AiChn, MI_AI_DUMP_PCM);
        _MI_AI_OpenDumpFile(AiDevId, AiChn, MI_AI_DUMP_ECHO);

        _gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].bChanEnable = TRUE;
        _gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].u32Seq      = 0;
        _gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].hBufHandle  = 0;
        _gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].pVirBufAddr = NULL;
    }
    else
    {
        DBG_ERR(825, "Dev%d Chn%d failed to enable channel!!! error number:0x%x!!!\n", AiDevId, AiChn, s32Ret);
    }

EXIT:
    _MI_AIO_WriteUnlock(&_gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].stChnBaseRwSem);
    _MI_AIO_ReadUnlock(&_gastAiDevInfoUsr[AiDevId].stDevRwSem);

    return s32Ret;
}

MI_S32 MI_AI_DupChn(MI_AUDIO_DEV AiDevId, MI_AI_CHN AiChn)
{
    MI_S32 s32Ret = MI_SUCCESS;

    s32Ret = _MI_AI_InitModule();
    if (MI_SUCCESS != s32Ret)
    {
        return s32Ret;
    }

    MI_AI_CHECK_DEVID(843, AiDevId);

    if (FALSE == _gastAiDevInfoUsr[AiDevId].bDevAttrSet)
    {
        s32Ret = MI_AI_GetPubAttr(AiDevId, &_gastAiDevInfoUsr[AiDevId].stDevAttr);
        if (MI_SUCCESS != s32Ret)
        {
            return s32Ret;
        }
        _gastAiDevInfoUsr[AiDevId].bDevAttrSet = TRUE;
    }

    if (FALSE == _gastAiDevInfoUsr[AiDevId].bDevEnable)
    {
        s32Ret = MI_AI_Enable(AiDevId);
        if (MI_SUCCESS != s32Ret)
        {
            return s32Ret;
        }
    }

    s32Ret = MI_AI_EnableChn(AiDevId, AiChn);

    return s32Ret;
}

MI_S32 MI_AI_DisableChn(MI_AUDIO_DEV AiDevId, MI_AI_CHN AiChn)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_AI_DisableChn_t stDisableChn;

    MI_AI_CHECK_DEVID(870, AiDevId);
    MI_AI_CHECK_CHNID(873, AiDevId, AiChn);

    _MI_AIO_ReadLock(&_gastAiDevInfoUsr[AiDevId].stDevRwSem);
    _MI_AIO_WriteLock(&_gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].stChnBaseRwSem);

    stDisableChn.AiDevId = AiDevId;
    stDisableChn.AiChn   = AiChn;
    s32Ret = MI_SYSCALL(MI_AI_DISABLE_CHN, &stDisableChn);
    if (MI_SUCCESS == s32Ret)
    {
        if (-1 != _gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].s32ChnFd)
        {
            DBG_INFO(889, "Dev%d Chn%d close fd[%d].\n", AiDevId, AiChn,
                     _gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].s32ChnFd);
            MI_SYS_CloseFd(_gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].s32ChnFd);
            _gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].s32ChnFd = -1;
        }

        _MI_AI_CloseDumpFile(AiDevId, AiChn, MI_AI_DUMP_PCM);
        _MI_AI_CloseDumpFile(AiDevId, AiChn, MI_AI_DUMP_ECHO);

        _gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].bChanEnable = FALSE;
        _gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].u32Seq      = 0;
        _gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].hBufHandle  = 0;
        _gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].pVirBufAddr = NULL;
    }
    else
    {
        DBG_ERR(906, "Dev%d Chn%d failed to disable channel!!! error number:0x%x!!!\n", AiDevId, AiChn, s32Ret);
    }

    _MI_AIO_WriteUnlock(&_gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].stChnBaseRwSem);
    _MI_AIO_ReadUnlock(&_gastAiDevInfoUsr[AiDevId].stDevRwSem);

    return s32Ret;
}

MI_S32 MI_AI_GetFrame(MI_AUDIO_DEV AiDevId, MI_AI_CHN AiChn, MI_AUDIO_Frame_t *pstFrm, MI_AUDIO_AecFrame_t *pstAecFrm,
                      MI_S32 s32MilliSec)
{
    MI_S32 s32Ret           = MI_SUCCESS;
    MI_U32 u32ChnIndex      = 0;
    MI_U32 u32BufIndex      = 0;
    MI_U32 u32CopySize      = 0;
    MI_U32 u32MiChnCopySize = 0;
    MI_U32 u32SrcChnCnt     = 0;
    MI_SYS_BufInfo_t stAiBufInfo;
    MI_SYS_BUF_HANDLE hAiHandle = 0;
    MI_SYS_ChnPort_t stAiChnOutputPort0;
    MI_BOOL bMute = FALSE;
    MI_AI_GetChnMuteStatus_t stGetMuteStatus;
    MI_U32 u32MicChnCnt = 0;
    MI_AI_GetChnDataInfo_t stGetChnDataInfo;
    fd_set readFdSet;
    struct timeval stTimeOut;
    MI_S32 s32WaitMs;

    MI_AI_CHECK_DEVID(939, AiDevId);
    MI_AI_CHECK_CHNID(942, AiDevId, AiChn);
    MI_AI_CHECK_POINTER(945, pstFrm);

    if (s32MilliSec < -1)
    {
        DBG_ERR(950, "Dev%d Chn%d invalid paramter s32MilliSec[%d]!!!\n", AiDevId, AiChn, s32MilliSec);
        return MI_AI_ERR_ILLEGAL_PARAM;
    }

WAIT_AGAIN:
    _MI_AIO_ReadLock(&_gastAiDevInfoUsr[AiDevId].stDevRwSem);
    _MI_AIO_ReadLock(&_gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].stChnBaseRwSem);

    if (TRUE != _gastAiDevInfoUsr[AiDevId].bDevEnable)
    {
        s32Ret = MI_AI_ERR_NOT_ENABLED;
        goto EXIT;
    }

    if (TRUE != _gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].bChanEnable)
    {
        s32Ret = MI_AI_ERR_NOT_ENABLED;
        goto EXIT;
    }

    if (-1 == _gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].s32ChnFd)
    {
        DBG_ERR(974, "Dev%d Chn%d Fd:%d is error!!!\n", AiDevId, AiChn,
                _gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].s32ChnFd);
        s32Ret = MI_AI_ERR_SYS_NOTREADY;
        goto EXIT;
    }

    memset(pstFrm, 0, sizeof(MI_AUDIO_Frame_t));
    stAiChnOutputPort0.eModId    = E_MI_MODULE_ID_AI;
    stAiChnOutputPort0.u32DevId  = AiDevId;
    stAiChnOutputPort0.u32ChnId  = AiChn;
    stAiChnOutputPort0.u32PortId = 0;

    memset(&stAiBufInfo, 0, sizeof(MI_SYS_BufInfo_t));

    FD_ZERO(&readFdSet);
    FD_SET(_gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].s32ChnFd, &readFdSet);
    /* Wait in short pieces and let go of the locks between them: DisableChn and
     * Disable get their turn, and the descriptor is not used after it was closed. */
    s32WaitMs = (-1 == s32MilliSec || s32MilliSec > MI_AI_WAIT_SLICE_MS) ? MI_AI_WAIT_SLICE_MS : s32MilliSec;
    stTimeOut.tv_sec  = 0;
    stTimeOut.tv_usec = s32WaitMs * 1000;
    s32Ret = select(_gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].s32ChnFd + 1, &readFdSet, NULL, NULL, &stTimeOut);
    if (0 == s32Ret && s32WaitMs != s32MilliSec)
    {
        _MI_AIO_ReadUnlock(&_gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].stChnBaseRwSem);
        _MI_AIO_ReadUnlock(&_gastAiDevInfoUsr[AiDevId].stDevRwSem);
        if (-1 != s32MilliSec)
        {
            s32MilliSec -= s32WaitMs;
        }
        goto WAIT_AGAIN;
    }

    if ((s32Ret <= 0) || !FD_ISSET(_gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].s32ChnFd, &readFdSet))
    {
        s32Ret = MI_AI_ERR_NOBUF;
        goto EXIT;
    }

    s32Ret = MI_SYS_ChnOutputPortGetBuf(&stAiChnOutputPort0, &stAiBufInfo, &hAiHandle);
    if (MI_SUCCESS != s32Ret)
    {
        goto EXIT;
    }

    stGetMuteStatus.AiDevId = AiDevId;
    stGetMuteStatus.AiChn   = AiChn;
    s32Ret = MI_SYSCALL(MI_AI_GET_CHN_MUTE_STATUS, &stGetMuteStatus);
    if (MI_SUCCESS == s32Ret)
    {
        bMute = stGetMuteStatus.bMute;
    }
    else
    {
        DBG_ERR(1098, "Dev%d Chn%d failed to get mute status of channel.\n", AiDevId, AiChn);
    }

    memset(&stGetChnDataInfo, 0, sizeof(stGetChnDataInfo));
    stGetChnDataInfo.AiDevId = AiDevId;
    stGetChnDataInfo.AiChn   = AiChn;
    s32Ret = MI_SYSCALL(MI_AI_GET_CHN_DATA_INFO, &stGetChnDataInfo);
    if (MI_SUCCESS == s32Ret)
    {
        u32MicChnCnt = stGetChnDataInfo.u32MicDataChnCnt;
        u32SrcChnCnt = stGetChnDataInfo.u32SrcDataChnCnt;
    }
    else
    {
        DBG_ERR(1112, "Dev%d Chn%d failed to get data info of channel.\n", AiDevId, AiChn);
    }

    if (MI_SUCCESS != s32Ret || 0 == u32MicChnCnt + u32SrcChnCnt)
    {
        MI_SYS_ChnOutputPortPutBuf(hAiHandle);
        if (MI_SUCCESS == s32Ret)
        {
            s32Ret = MI_AI_ERR_NOBUF;
        }
        goto EXIT;
    }

    _gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].hBufHandle = hAiHandle;
    u32BufIndex = stAiBufInfo.stRawData.u64SeqNum;
    if (u32BufIndex != _gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].u32Seq)
    {
        DBG_WRN(1119, "Dev%d Chn%d Buffer(s) is lost due to slow fetching!!!\n", AiDevId, AiChn);
        DBG_WRN(1120, "Current buf index[%d], recording buf index[%d].\n", u32BufIndex,
                _gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].u32Seq);
        _gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].u32Seq = u32BufIndex;
    }

    pstFrm->eBitwidth    = _gastAiDevInfoUsr[AiDevId].stDevAttr.eBitwidth;
    pstFrm->eSoundmode   = _gastAiDevInfoUsr[AiDevId].stDevAttr.eSoundmode;
    pstFrm->u64TimeStamp = stAiBufInfo.u64Pts;
    pstFrm->u32Seq       = _gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].u32Seq;

    for (u32ChnIndex = 0; u32ChnIndex < MI_AI_CHN_NUM_MAX; u32ChnIndex++)
    {
        pstFrm->apVirAddr[u32ChnIndex]       = NULL;
        pstFrm->apSrcPcmVirAddr[u32ChnIndex] = NULL;
    }
    pstFrm->u32Len[0]       = 0;
    pstFrm->u32SrcPcmLen[0] = 0;

    u32CopySize = stAiBufInfo.stRawData.u32BufSize / (u32MicChnCnt + u32SrcChnCnt);

    if ((E_MI_AUDIO_SOUND_MODE_MONO == pstFrm->eSoundmode) || (E_MI_AUDIO_SOUND_MODE_STEREO == pstFrm->eSoundmode))
    {
        u32MiChnCopySize = u32CopySize * u32MicChnCnt;

        pstFrm->apVirAddr[0]       = stAiBufInfo.stRawData.pVirAddr;
        pstFrm->apSrcPcmVirAddr[0] = stAiBufInfo.stRawData.pVirAddr;
        pstFrm->u32Len[0]          = u32MiChnCopySize;
        pstFrm->u32SrcPcmLen[0]    = u32MiChnCopySize;

        if (TRUE == bMute)
        {
            memset(pstFrm->apVirAddr[0], 0, u32MiChnCopySize);
            memset(pstFrm->apSrcPcmVirAddr[0], 0, u32MiChnCopySize);
        }

        if (NULL != _gastPcmData[AiDevId][AiChn])
        {
            fwrite(pstFrm->apVirAddr[0], pstFrm->u32Len[0], 1, _gastPcmData[AiDevId][AiChn]);
        }

        if (E_MI_AUDIO_SOUND_MODE_MONO == _gastAiDevInfoUsr[AiDevId].stDevAttr.eSoundmode)
        {
            for (u32ChnIndex = 0; u32ChnIndex < u32SrcChnCnt; u32ChnIndex++)
            {
                if (NULL != _gastEchoData[AiDevId][AiChn][u32ChnIndex])
                {
                    fwrite((MI_U8 *)pstFrm->apVirAddr[0] + u32MiChnCopySize + u32ChnIndex * u32CopySize,
                           u32MiChnCopySize, 1, _gastEchoData[AiDevId][AiChn][u32ChnIndex]);
                }
            }
        }
        else
        {
            if (NULL != _gastEchoData[AiDevId][AiChn][0])
            {
                fwrite((MI_U8 *)pstFrm->apVirAddr[0] + u32MiChnCopySize, u32MiChnCopySize, 1,
                       _gastEchoData[AiDevId][AiChn][0]);
            }
        }
    }
    else if (E_MI_AUDIO_SOUND_MODE_QUEUE == pstFrm->eSoundmode)
    {
        for (u32ChnIndex = 0; u32ChnIndex < u32MicChnCnt; u32ChnIndex++)
        {
            pstFrm->apVirAddr[u32ChnIndex]       = (MI_U8 *)stAiBufInfo.stRawData.pVirAddr + u32ChnIndex * u32CopySize;
            pstFrm->u32Len[u32ChnIndex]          = u32CopySize;
            pstFrm->apSrcPcmVirAddr[u32ChnIndex] = pstFrm->apVirAddr[u32ChnIndex];
            pstFrm->u32SrcPcmLen[u32ChnIndex]    = u32CopySize;

            if (TRUE == bMute)
            {
                memset(pstFrm->apVirAddr[u32ChnIndex], 0, u32CopySize);
                memset(pstFrm->apSrcPcmVirAddr[u32ChnIndex], 0, u32CopySize);
            }

            if (NULL != _gastPcmData[AiDevId][u32ChnIndex])
            {
                fwrite(pstFrm->apVirAddr[u32ChnIndex], pstFrm->u32Len[u32ChnIndex], 1, _gastPcmData[AiDevId][u32ChnIndex]);
            }
        }

        for (u32ChnIndex = 0; u32ChnIndex < u32SrcChnCnt; u32ChnIndex++)
        {
            if (NULL != _gastEchoData[AiDevId][0][u32ChnIndex])
            {
                fwrite((MI_U8 *)pstFrm->apVirAddr[0] + u32MicChnCnt * u32CopySize + u32ChnIndex * u32CopySize,
                       u32CopySize, 1, _gastEchoData[AiDevId][0][u32ChnIndex]);
            }
        }
    }

    if (NULL != pstAecFrm)
    {
        pstAecFrm->stRefFrame.eBitwidth    = _gastAiDevInfoUsr[AiDevId].stDevAttr.eBitwidth;
        pstAecFrm->stRefFrame.eSoundmode   = _gastAiDevInfoUsr[AiDevId].stDevAttr.eSoundmode;
        pstAecFrm->stRefFrame.u64TimeStamp = stAiBufInfo.u64Pts;
        pstAecFrm->stRefFrame.u32Seq       = _gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].u32Seq;
        pstAecFrm->bValid                  = FALSE;

        for (u32ChnIndex = 0; u32ChnIndex < MI_AI_CHN_NUM_MAX; u32ChnIndex++)
        {
            pstAecFrm->stRefFrame.apVirAddr[u32ChnIndex] = NULL;
            pstAecFrm->stRefFrame.u32Len[u32ChnIndex]    = 0;
        }

        if (0 != u32SrcChnCnt)
        {
            pstAecFrm->bValid = TRUE;

            if ((E_MI_AUDIO_SOUND_MODE_MONO == pstAecFrm->stRefFrame.eSoundmode)
                || (E_MI_AUDIO_SOUND_MODE_QUEUE == pstAecFrm->stRefFrame.eSoundmode))
            {
                for (u32ChnIndex = 0; u32ChnIndex < u32SrcChnCnt; u32ChnIndex++)
                {
                    pstAecFrm->stRefFrame.apVirAddr[u32ChnIndex] =
                        (MI_U8 *)stAiBufInfo.stRawData.pVirAddr + (u32MicChnCnt + u32ChnIndex) * u32CopySize;
                    pstAecFrm->stRefFrame.u32Len[u32ChnIndex] = u32CopySize;
                }
            }
            else if (E_MI_AUDIO_SOUND_MODE_STEREO == pstAecFrm->stRefFrame.eSoundmode)
            {
                for (u32ChnIndex = 0; u32ChnIndex < u32SrcChnCnt / 2; u32ChnIndex++)
                {
                    pstAecFrm->stRefFrame.apVirAddr[u32ChnIndex] =
                        (MI_U8 *)stAiBufInfo.stRawData.pVirAddr + u32MicChnCnt * u32CopySize;
                    pstAecFrm->stRefFrame.u32Len[u32ChnIndex] = u32SrcChnCnt * u32CopySize;
                }
            }
        }
    }

    _gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].u32Seq++;

EXIT:
    _MI_AIO_ReadUnlock(&_gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].stChnBaseRwSem);
    _MI_AIO_ReadUnlock(&_gastAiDevInfoUsr[AiDevId].stDevRwSem);

    return s32Ret;
}

MI_S32 MI_AI_ReleaseFrame(MI_AUDIO_DEV AiDevId, MI_AI_CHN AiChn, MI_AUDIO_Frame_t *pstFrm,
                          MI_AUDIO_AecFrame_t *pstAecFrm)
{
    MI_S32 s32Ret = MI_SUCCESS;

    MI_AI_CHECK_DEVID(1280, AiDevId);
    MI_AI_CHECK_CHNID(1281, AiDevId, AiChn);

    _MI_AIO_ReadLock(&_gastAiDevInfoUsr[AiDevId].stDevRwSem);
    _MI_AIO_ReadLock(&_gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].stChnBaseRwSem);

    if (TRUE != _gastAiDevInfoUsr[AiDevId].bDevEnable)
    {
        s32Ret = MI_AI_ERR_NOT_ENABLED;
        goto EXIT;
    }

    if (TRUE != _gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].bChanEnable)
    {
        s32Ret = MI_AI_ERR_NOT_ENABLED;
        goto EXIT;
    }

    MI_SYS_ChnOutputPortPutBuf(_gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].hBufHandle);

EXIT:
    _MI_AIO_ReadUnlock(&_gastAiDevInfoUsr[AiDevId].astChanInfo[AiChn].stChnBaseRwSem);
    _MI_AIO_ReadUnlock(&_gastAiDevInfoUsr[AiDevId].stDevRwSem);

    return s32Ret;
}

MI_S32 MI_AI_SetChnParam(MI_AUDIO_DEV AiDevId, MI_AI_CHN AiChn, MI_AI_ChnParam_t *pstChnParam)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_AI_SetChnParam_t stSetChnParam;

    MI_AI_CHECK_POINTER(1337, pstChnParam);

    stSetChnParam.AiDevId = AiDevId;
    stSetChnParam.AiChn   = AiChn;
    memcpy(&stSetChnParam.stChnParam, pstChnParam, sizeof(MI_AI_ChnParam_t));
    s32Ret = MI_SYSCALL(MI_AI_SET_CHN_PARAM, &stSetChnParam);
    if (MI_SUCCESS != s32Ret)
    {
        DBG_ERR(1346, "Dev%d Chn%d failed to set channel paramter!!! error number:0x%x!!!\n", AiDevId, AiChn,
                s32Ret);
    }

    return s32Ret;
}

MI_S32 MI_AI_GetChnParam(MI_AUDIO_DEV AiDevId, MI_AI_CHN AiChn, MI_AI_ChnParam_t *pstChnParam)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_AI_GetChnParam_t stGetChnParam;

    MI_AI_CHECK_POINTER(1357, pstChnParam);

    memset(&stGetChnParam, 0, sizeof(stGetChnParam));
    stGetChnParam.AiDevId = AiDevId;
    stGetChnParam.AiChn   = AiChn;
    s32Ret = MI_SYSCALL(MI_AI_GET_CHN_PARAM, &stGetChnParam);
    if (MI_SUCCESS == s32Ret)
    {
        memcpy(pstChnParam, &stGetChnParam.stChnParam, sizeof(MI_AI_ChnParam_t));
    }
    else
    {
        DBG_ERR(1369, "Dev%d Chn%d failed to get channel paramter!!! error number:0x%x!!!\n", AiDevId, AiChn,
                s32Ret);
    }

    return s32Ret;
}

MI_S32 MI_AI_EnableReSmp(MI_AUDIO_DEV AiDevId, MI_AI_CHN AiChn, MI_AUDIO_SampleRate_e eOutSampleRate)
{
    MI_S32 s32Ret = MI_AI_ERR_NOT_SUPPORT;

    DBG_ERR(1381, "This interface is no longer supported in this version.\n");

    return s32Ret;
}

MI_S32 MI_AI_DisableReSmp(MI_AUDIO_DEV AiDevId, MI_AI_CHN AiChn)
{
    MI_S32 s32Ret = MI_AI_ERR_NOT_SUPPORT;

    DBG_ERR(1396, "This interface is no longer supported in this version.\n");

    return s32Ret;
}

MI_S32 MI_AI_SetVqeAttr(MI_AUDIO_DEV AiDevId, MI_AI_CHN AiChn, MI_AUDIO_DEV AoDevId, MI_AO_CHN AoChn,
                        MI_AI_VqeConfig_t *pstVqeConfig)
{
    MI_S32 s32Ret = MI_AI_ERR_NOT_SUPPORT;

    DBG_ERR(1416, "This interface is no longer supported in this version.\n");

    return s32Ret;
}

MI_S32 MI_AI_GetVqeAttr(MI_AUDIO_DEV AiDevId, MI_AI_CHN AiChn, MI_AI_VqeConfig_t *pstVqeConfig)
{
    MI_S32 s32Ret = MI_AI_ERR_NOT_SUPPORT;

    DBG_ERR(1431, "This interface is no longer supported in this version.\n");

    return s32Ret;
}

MI_S32 MI_AI_EnableVqe(MI_AUDIO_DEV AiDevId, MI_AI_CHN AiChn)
{
    MI_S32 s32Ret = MI_AI_ERR_NOT_SUPPORT;

    DBG_ERR(1446, "This interface is no longer supported in this version.\n");

    return s32Ret;
}

MI_S32 MI_AI_DisableVqe(MI_AUDIO_DEV AiDevId, MI_AI_CHN AiChn)
{
    MI_S32 s32Ret = MI_AI_ERR_NOT_SUPPORT;

    DBG_ERR(1461, "This interface is no longer supported in this version.\n");

    return s32Ret;
}

MI_S32 MI_AI_SetAencAttr(MI_AUDIO_DEV AiDevId, MI_AI_CHN AiChn, MI_AI_AencConfig_t *pstAencConfig)
{
    MI_S32 s32Ret = MI_AI_ERR_NOT_SUPPORT;

    DBG_ERR(1476, "This interface is no longer supported in this version.\n");

    return s32Ret;
}

MI_S32 MI_AI_GetAencAttr(MI_AUDIO_DEV AiDevId, MI_AI_CHN AiChn, MI_AI_AencConfig_t *pstAencConfig)
{
    MI_S32 s32Ret = MI_AI_ERR_NOT_SUPPORT;

    DBG_ERR(1491, "This interface is no longer supported in this version.\n");

    return s32Ret;
}

MI_S32 MI_AI_EnableAenc(MI_AUDIO_DEV AiDevId, MI_AI_CHN AiChn)
{
    MI_S32 s32Ret = MI_AI_ERR_NOT_SUPPORT;

    DBG_ERR(1506, "This interface is no longer supported in this version.\n");

    return s32Ret;
}

MI_S32 MI_AI_DisableAenc(MI_AUDIO_DEV AiDevId, MI_AI_CHN AiChn)
{
    MI_S32 s32Ret = MI_AI_ERR_NOT_SUPPORT;

    DBG_ERR(1521, "This interface is no longer supported in this version.\n");

    return s32Ret;
}

MI_S32 MI_AI_ClrPubAttr(MI_AUDIO_DEV AiDevId)
{
    MI_S32 s32Ret = MI_SUCCESS;

    s32Ret = MI_SYSCALL(MI_AI_CLR_PUB_ATTR, &AiDevId);
    if (MI_SUCCESS != s32Ret)
    {
        DBG_ERR(1537, "Dev%d failed to clear pub attr!!! error number:0x%x!!!\n", AiDevId, s32Ret);
    }
    else if (NULL != _gastAiDevInfoUsr && AiDevId >= 0 && AiDevId < _MI_AI_GetDevNumOfChip())
    {
        _MI_AIO_WriteLock(&_gastAiDevInfoUsr[AiDevId].stDevRwSem);
        _gastAiDevInfoUsr[AiDevId].bDevAttrSet = FALSE;
        memset(&_gastAiDevInfoUsr[AiDevId].stDevAttr, 0, sizeof(MI_AUDIO_Attr_t));
        _MI_AIO_WriteUnlock(&_gastAiDevInfoUsr[AiDevId].stDevRwSem);
    }

    return s32Ret;
}

MI_S32 MI_AI_SaveFile(MI_AUDIO_DEV AiDevId, MI_AI_CHN AiChn, MI_AUDIO_SaveFileInfo_t *pstSaveFileInfo)
{
    MI_S32 s32Ret = MI_AI_ERR_NOT_SUPPORT;

    DBG_ERR(1549, "This interface is no longer supported in this version.\n");

    return s32Ret;
}

MI_S32 MI_AI_SetVqeVolume(MI_AUDIO_DEV AiDevId, MI_AI_CHN AiChn, MI_S32 s32VolumeDb)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_AI_SetVqeVolume_t stVqeVolume;

    stVqeVolume.AiDevId     = AiDevId;
    stVqeVolume.AiChn       = AiChn;
    stVqeVolume.s32VolumeDb = s32VolumeDb;
    s32Ret = MI_SYSCALL(MI_AI_SET_VQE_VOLUME, &stVqeVolume);
    if (MI_SUCCESS != s32Ret)
    {
        DBG_ERR(1570, "Dev%d Chn%d failed to set vqe volume!!! error number:0x%x!!!\n", AiDevId, AiChn, s32Ret);
    }

    return s32Ret;
}

MI_S32 MI_AI_GetVqeVolume(MI_AUDIO_DEV AiDevId, MI_AI_CHN AiChn, MI_S32 *ps32VolumeDb)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_AI_GetVqeVolume_t stVqeVolume;

    MI_AI_CHECK_POINTER(1581, ps32VolumeDb);

    memset(&stVqeVolume, 0, sizeof(stVqeVolume));
    stVqeVolume.AiDevId = AiDevId;
    stVqeVolume.AiChn   = AiChn;
    s32Ret = MI_SYSCALL(MI_AI_GET_VQE_VOLUME, &stVqeVolume);
    if (MI_SUCCESS == s32Ret)
    {
        *ps32VolumeDb = stVqeVolume.s32VolumeDb;
    }
    else
    {
        DBG_ERR(1593, "Dev%d Chn%d failed to get vqe volume!!! error number:0x%x!!!\n", AiDevId, AiChn, s32Ret);
    }

    return s32Ret;
}

MI_S32 MI_AI_Init(void)
{
    _MI_AI_InitGlobalData();

    return MI_SYSCALL_VOID(MI_AI_INIT);
}

MI_S32 MI_AI_DeInit(void)
{
    return MI_SYSCALL_VOID(MI_AI_DEINIT);
}

MI_S32 MI_AI_SetAedAttr(MI_AUDIO_DEV AiDevId, MI_AI_CHN AiChn, MI_AI_AedConfig_t *pstAedConfig)
{
    MI_S32 s32Ret = MI_AI_ERR_NOT_SUPPORT;

    DBG_ERR(1619, "This interface is no longer supported in this version.\n");

    return s32Ret;
}

MI_S32 MI_AI_GetAedAttr(MI_AUDIO_DEV AiDevId, MI_AI_CHN AiChn, MI_AI_AedConfig_t *pstAedConfig)
{
    MI_S32 s32Ret = MI_AI_ERR_NOT_SUPPORT;

    DBG_ERR(1634, "This interface is no longer supported in this version.\n");

    return s32Ret;
}

MI_S32 MI_AI_EnableAed(MI_AUDIO_DEV AiDevId, MI_AI_CHN AiChn)
{
    MI_S32 s32Ret = MI_AI_ERR_NOT_SUPPORT;

    DBG_ERR(1649, "This interface is no longer supported in this version.\n");

    return s32Ret;
}

MI_S32 MI_AI_DisableAed(MI_AUDIO_DEV AiDevId, MI_AI_CHN AiChn)
{
    MI_S32 s32Ret = MI_AI_ERR_NOT_SUPPORT;

    DBG_ERR(1664, "This interface is no longer supported in this version.\n");

    return s32Ret;
}

MI_S32 MI_AI_GetAedResult(MI_AUDIO_DEV AiDevId, MI_AI_CHN AiChn, MI_AI_AedResult_t *pstAedResult)
{
    MI_S32 s32Ret = MI_AI_ERR_NOT_SUPPORT;

    DBG_ERR(1679, "This interface is no longer supported in this version.\n");

    return s32Ret;
}

MI_S32 MI_AI_SetExtAecChn(MI_AUDIO_DEV AiDevId, MI_AI_CHN AiChn, MI_AI_CHN AiAECSndChn)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_AI_SetExtAecChn_t stSetExtAecChn;

    stSetExtAecChn.AiDevId     = AiDevId;
    stSetExtAecChn.AiChn       = AiChn;
    stSetExtAecChn.AiAECSndChn = AiAECSndChn;
    s32Ret = MI_SYSCALL(MI_AI_SET_EXT_AEC_CHN, &stSetExtAecChn);
    if (MI_SUCCESS != s32Ret)
    {
        DBG_ERR(1699, "Dev%d Chn%d failed to set ext aec channel!!! error number:0x%x!!!\n", AiDevId, AiChn,
                s32Ret);
    }

    return s32Ret;
}

MI_S32 MI_AI_SetSslInitAttr(MI_AUDIO_DEV AiDevId, MI_AI_CHN AiChn, MI_AI_SslInitAttr_t *pstSslInitAttr)
{
    MI_S32 s32Ret = MI_AI_ERR_NOT_SUPPORT;

    DBG_ERR(1711, "This interface is no longer supported in this version.\n");

    return s32Ret;
}

MI_S32 MI_AI_GetSslInitAttr(MI_AUDIO_DEV AiDevId, MI_AI_CHN AiChn, MI_AI_SslInitAttr_t *pstSslInitAttr)
{
    MI_S32 s32Ret = MI_AI_ERR_NOT_SUPPORT;

    DBG_ERR(1726, "This interface is no longer supported in this version.\n");

    return s32Ret;
}

MI_S32 MI_AI_SetSslConfigAttr(MI_AUDIO_DEV AiDevId, MI_AI_CHN AiChn, MI_AI_SslConfigAttr_t *pstSslConfigAttr)
{
    MI_S32 s32Ret = MI_AI_ERR_NOT_SUPPORT;

    DBG_ERR(1741, "This interface is no longer supported in this version.\n");

    return s32Ret;
}

MI_S32 MI_AI_GetSslConfigAttr(MI_AUDIO_DEV AiDevId, MI_AI_CHN AiChn, MI_AI_SslConfigAttr_t *pstSslConfigAttr)
{
    MI_S32 s32Ret = MI_AI_ERR_NOT_SUPPORT;

    DBG_ERR(1756, "This interface is no longer supported in this version.\n");

    return s32Ret;
}

MI_S32 MI_AI_EnableSsl(MI_AUDIO_DEV AiDevId, MI_AI_CHN AiChn)
{
    MI_S32 s32Ret = MI_AI_ERR_NOT_SUPPORT;

    DBG_ERR(1771, "This interface is no longer supported in this version.\n");

    return s32Ret;
}

MI_S32 MI_AI_DisableSsl(MI_AUDIO_DEV AiDevId, MI_AI_CHN AiChn)
{
    MI_S32 s32Ret = MI_AI_ERR_NOT_SUPPORT;

    DBG_ERR(1786, "This interface is no longer supported in this version.\n");

    return s32Ret;
}

MI_S32 MI_AI_GetSslDoa(MI_AUDIO_DEV AiDevId, MI_AI_CHN AiChn, MI_S32 *ps32SslDoa)
{
    MI_S32 s32Ret = MI_AI_ERR_NOT_SUPPORT;

    DBG_ERR(1801, "This interface is no longer supported in this version.\n");

    return s32Ret;
}

MI_S32 MI_AI_SetBfInitAttr(MI_AUDIO_DEV AiDevId, MI_AI_CHN AiChn, MI_AI_BfInitAttr_t *pstBfInitAttr)
{
    MI_S32 s32Ret = MI_AI_ERR_NOT_SUPPORT;

    DBG_ERR(1816, "This interface is no longer supported in this version.\n");

    return s32Ret;
}

MI_S32 MI_AI_GetBfInitAttr(MI_AUDIO_DEV AiDevId, MI_AI_CHN AiChn, MI_AI_BfInitAttr_t *pstBfInitAttr)
{
    MI_S32 s32Ret = MI_AI_ERR_NOT_SUPPORT;

    DBG_ERR(1831, "This interface is no longer supported in this version.\n");

    return s32Ret;
}

MI_S32 MI_AI_SetBfConfigAttr(MI_AUDIO_DEV AiDevId, MI_AI_CHN AiChn, MI_AI_BfConfigAttr_t *pstBfConfigAttr)
{
    MI_S32 s32Ret = MI_AI_ERR_NOT_SUPPORT;

    DBG_ERR(1846, "This interface is no longer supported in this version.\n");

    return s32Ret;
}

MI_S32 MI_AI_GetBfConfigAttr(MI_AUDIO_DEV AiDevId, MI_AI_CHN AiChn, MI_AI_BfConfigAttr_t *pstBfConfigAttr)
{
    MI_S32 s32Ret = MI_AI_ERR_NOT_SUPPORT;

    DBG_ERR(1861, "This interface is no longer supported in this version.\n");

    return s32Ret;
}

MI_S32 MI_AI_EnableBf(MI_AUDIO_DEV AiDevId, MI_AI_CHN AiChn)
{
    MI_S32 s32Ret = MI_AI_ERR_NOT_SUPPORT;

    DBG_ERR(1876, "This interface is no longer supported in this version.\n");

    return s32Ret;
}

MI_S32 MI_AI_DisableBf(MI_AUDIO_DEV AiDevId, MI_AI_CHN AiChn)
{
    MI_S32 s32Ret = MI_AI_ERR_NOT_SUPPORT;

    DBG_ERR(1891, "This interface is no longer supported in this version.\n");

    return s32Ret;
}

MI_S32 MI_AI_SetBfAngle(MI_AUDIO_DEV AiDevId, MI_AI_CHN AiChn, MI_S32 s32BfAngle)
{
    MI_S32 s32Ret = MI_AI_ERR_NOT_SUPPORT;

    DBG_ERR(1906, "This interface is no longer supported in this version.\n");

    return s32Ret;
}

MI_S32 MI_AI_SetMute(MI_AUDIO_DEV AiDevId, MI_AI_CHN AiChn, MI_BOOL bMute)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_AI_MuteChn_t stMuteChn;

    memset(&stMuteChn, 0, sizeof(stMuteChn));
    stMuteChn.AiDevId = AiDevId;
    stMuteChn.AiChn   = AiChn;
    stMuteChn.bMute   = bMute;
    s32Ret = MI_SYSCALL(MI_AI_MUTE_CHN, &stMuteChn);
    if (MI_SUCCESS != s32Ret)
    {
        DBG_ERR(1930, "Dev%d Chn%d failed to mute channel!!! error number:0x%x!!!\n", AiDevId, AiChn, s32Ret);
    }

    return s32Ret;
}

MI_S32 MI_AI_GetMute(MI_AUDIO_DEV AiDevId, MI_AI_CHN AiChn, MI_BOOL *pbMute)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_AI_GetChnMuteStatus_t stGetMuteStatus;

    stGetMuteStatus.AiDevId = AiDevId;
    stGetMuteStatus.AiChn   = AiChn;
    s32Ret = MI_SYSCALL(MI_AI_GET_CHN_MUTE_STATUS, &stGetMuteStatus);
    if (MI_SUCCESS == s32Ret)
    {
        *pbMute = stGetMuteStatus.bMute;
    }
    else
    {
        DBG_ERR(1951, "Dev%d Chn%d failed to get channel mute status!!! error number:0x%x!!!\n", AiDevId, AiChn,
                s32Ret);
    }

    return s32Ret;
}

MI_S32 MI_AI_InitDev(MI_AI_InitParam_t *pstInitParam)
{
    MI_S32 s32Ret = MI_SUCCESS;

    if (_MI_WRAPPER_DEVICE_Open() < 0)
    {
        s32Ret = E_MI_ERR_FAILED;
    }

    return s32Ret;
}

MI_S32 MI_AI_DeInitDev(void)
{
    MI_S32 s32Ret = MI_SUCCESS;

    s32Ret = MI_SYSCALL_CLOSE();

    return s32Ret;
}
