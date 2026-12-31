#define MI_MODULE_NAME "ao"

#include <dlfcn.h>
#include <pthread.h>
#include <stdlib.h>

#include "mi_common_datatype.h"
#include "mi_sys_datatype.h"
#include "mi_aio_datatype.h"
#include "mi_ao_datatype.h"
#include "cam_os_wrapper.h"
#include "AudioProcess.h"
#include "AudioSRCProcess.h"
#include "g726.h"
#include "mi_aio_internal.h"
#include "mi_ao.h"
#include "mi_assert.h"
#include "mi_print.h"
#include "mi_syscall.h"
#include "ao_ioctl.h"

extern int G711Decoder(unsigned char *g711_buf, short *pcm_buf, int num, int mode);
extern unsigned int IaaApc_Config(APC_HANDLE handle, AudioAnrConfig *anr_config, AudioEqConfig *eq_config, AudioHpfConfig *hpf_config, void *vad_config, void *dr_config, AudioAgcConfig *agc_config);
extern void IaaApc_Free(APC_HANDLE handle);
extern unsigned int IaaApc_GetBufferSize(AudioApcBufferConfig *buffer_config);
extern APC_HANDLE IaaApc_Init(char *const working_buffer_address, AudioProcessInit *audio_process_init, AudioApcBufferConfig *buffer_config);
extern int IaaApc_Run(APC_HANDLE handle, short *pss_audio_in);
extern unsigned int IaaSrc_GetBufferSize(SrcConversionMode mode);
extern SRC_HANDLE IaaSrc_Init(char *workingBufferAddress, SRCStructProcess *src_struct);
extern int IaaSrc_Release(SRC_HANDLE handle);
extern int IaaSrc_Run(SRC_HANDLE handle, short *audioInput, short *audioOutput, int point_number);
extern int g726_decode(stG726State_t *s, short *amp, const unsigned char *g726_data, int g726_bytes);
extern stG726State_t *g726_init(stG726State_t *s, int bit_rate);

typedef struct _MI_AO_QueueInfo_s
{
    MI_S32 s32Front;
    MI_S32 s32Rear;
    MI_S32 s32Max;
    MI_S32 s32Size;
    MI_U8 *pu8Buff;
} _MI_AO_QueueInfo_t;

typedef struct _MI_AO_SendDataInfo_s
{
    MI_AUDIO_DEV AoDevId;
    MI_AO_CHN AoChn;
} _MI_AO_SendDataInfo_t;

typedef struct _MI_AO_ChanInfoUsr_s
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
    stG726State_t *hG726Handle;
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
} _MI_AO_ChanInfoUsr_t;

typedef struct _MI_AO_DevInfoUsr_s
{
    MI_BOOL bDevEnable;
    MI_BOOL bDevAttrSet;
    MI_AUDIO_DEV AoDevId;
    MI_AUDIO_Attr_t stDevAttr;
    _MI_AO_ChanInfoUsr_t astChanInfo[2];
    MI_U64 u64PhyBufAddr;
    MI_AUDIO_VqeLibInfo_t stVqeLibInfo;
    MI_AUDIO_SrcLibInfo_t stSrcLibInfo;
    MI_AUDIO_G711LibInfo_t stG711LibInfo;
    MI_AUDIO_G726LibInfo_t stG726LibInfo;
    CamOsMutex_t stDevMutex;
} _MI_AO_DevInfoUsr_t;

typedef enum MI_AO_DumpType_e
{
    MI_AO_DUMP_USER,
    MI_AO_DUMP_DST,
    MI_AO_DUMP_VQE,
    MI_AO_DUMP_RES,
    MI_AO_DUMP_DEC,
} MI_AO_DumpType;

static MI_U8 u8ChipDevNum;
static const MI_U32 u32AoSrcPointNumber = 256;
static _MI_AO_DevInfoUsr_t _gastAoDevInfoUsr[4] = {
    [1] = {.AoDevId = 1},
    [2] = {.AoDevId = 2},
    [3] = {.AoDevId = 3}
};
static FILE *_gastUserData;
static FILE *_gastPcmData;
static FILE *_gastVqeInData;
static FILE *_gastVqeOutData;
static FILE *_gastResInData;
static FILE *_gastResOutData;
static FILE *_gastDecInData;
static FILE *_gastDecOutData;

#define AO_DEV_LOCK(line, dev) \
    do \
    { \
        MI_ASSERT_FAIL("ao_api.c", line, (dev >= 0)); \
        MI_ASSERT_FAIL("ao_api.c", line, (dev < _MI_AO_GetDevNumOfChip())); \
        CamOsMutexLock(&_gastAoDevInfoUsr[dev].stDevMutex); \
    } while (0)
#define AO_DEV_UNLOCK(line, dev) \
    do \
    { \
        MI_ASSERT_FAIL("ao_api.c", line, (dev >= 0)); \
        MI_ASSERT_FAIL("ao_api.c", line, (dev < _MI_AO_GetDevNumOfChip())); \
        CamOsMutexUnlock(&_gastAoDevInfoUsr[dev].stDevMutex); \
    } while (0)
#define AO_CHN_LOCK(line, dev, chn) \
    do \
    { \
        MI_ASSERT_FAIL("ao_api.c", line, (dev >= 0)); \
        MI_ASSERT_FAIL("ao_api.c", line, (dev < _MI_AO_GetDevNumOfChip())); \
        MI_ASSERT_FAIL("ao_api.c", line, (chn >= 0)); \
        MI_ASSERT_FAIL("ao_api.c", line, (chn < (2))); \
        CamOsMutexLock(&_gastAoDevInfoUsr[dev].astChanInfo[chn].stChnMutex); \
    } while (0)
#define AO_CHN_UNLOCK(line, dev, chn) \
    do \
    { \
        MI_ASSERT_FAIL("ao_api.c", line, (dev >= 0)); \
        MI_ASSERT_FAIL("ao_api.c", line, (dev < _MI_AO_GetDevNumOfChip())); \
        MI_ASSERT_FAIL("ao_api.c", line, (chn >= 0)); \
        MI_ASSERT_FAIL("ao_api.c", line, (chn < (2))); \
        CamOsMutexUnlock(&_gastAoDevInfoUsr[dev].astChanInfo[chn].stChnMutex); \
    } while (0)

MI_MODULE_DEFINE()

static MI_U8 _MI_AO_GetDevNumOfChip(void)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_AO_GetChipDevNum_t stGetChipDevNum;

    if (u8ChipDevNum == 0)
    {
        memset(&stGetChipDevNum, 0, 1);
        s32Ret = MI_SYSCALL(MI_AO_GET_DEV_NUM_OF_CHIP, &stGetChipDevNum);
        if (s32Ret != MI_SUCCESS)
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
    return 0;
}

static MI_S32 _MI_AO_QueueInit(_MI_AO_QueueInfo_t *pstQueue, MI_S32 s32Size)
{
    MI_ASSERT_FAIL("ao_api.c", 534, (0 != pstQueue));
    if (s32Size <= 0)
    {
        return MI_AO_ERR_ILLEGAL_PARAM;
    }
    pstQueue->pu8Buff = CamOsMemAlloc(s32Size);
    MI_ASSERT_FAIL("ao_api.c", 542, (0 != pstQueue->pu8Buff));
    pstQueue->s32Front = 0;
    pstQueue->s32Rear = 0;
    pstQueue->s32Size = 0;
    pstQueue->s32Max = s32Size;
    return 0;
}

static MI_S32 _MI_AO_QueueDeinit(_MI_AO_QueueInfo_t *pstQueue)
{
    MI_ASSERT_FAIL("ao_api.c", 553, (0 != pstQueue));
    if (pstQueue->pu8Buff == NULL)
    {
        return 0;
    }
    CamOsMemRelease(pstQueue->pu8Buff);
    pstQueue->pu8Buff = NULL;
    pstQueue->s32Front = 0;
    pstQueue->s32Rear = 0;
    pstQueue->s32Size = 0;
    pstQueue->s32Max = 0;
    return 0;
}

static MI_S32 _MI_AO_QueueClear(_MI_AO_QueueInfo_t *pstQueue)
{
    if (pstQueue != NULL)
    {
        pstQueue->s32Front = 0;
        pstQueue->s32Rear = 0;
        pstQueue->s32Size = 0;
    }
    return 0;
}

static MI_S32 _MI_AO_QueueInsert(_MI_AO_QueueInfo_t *pstQueue, MI_U8 *pu8InputBuff, MI_S32 s32Size)
{
    MI_S32 s32Tmp = 0;

    MI_ASSERT_FAIL("ao_api.c", 587, (0 != pstQueue));
    MI_ASSERT_FAIL("ao_api.c", 588, (0 != pstQueue->pu8Buff));
    MI_ASSERT_FAIL("ao_api.c", 589, (0 != pu8InputBuff));
    if (s32Size < 0)
    {
        s32Size = 0;
    }
    s32Tmp = pstQueue->s32Size + s32Size;
    if (pstQueue->s32Max < s32Tmp)
    {
        return MI_AO_ERR_NOBUF;
    }
    if ((pstQueue->s32Front + s32Size) > pstQueue->s32Max)
    {
        s32Tmp = pstQueue->s32Max - pstQueue->s32Front;
        memcpy(&pstQueue->pu8Buff[pstQueue->s32Front], pu8InputBuff, s32Tmp);
        memcpy(pstQueue->pu8Buff, &pu8InputBuff[s32Tmp], s32Size - s32Tmp);
    }
    else
    {
        memcpy(&pstQueue->pu8Buff[pstQueue->s32Front], pu8InputBuff, s32Size);
    }
    pstQueue->s32Front = (pstQueue->s32Front + s32Size) % pstQueue->s32Max;
    pstQueue->s32Size += s32Size;
    return 0;
}

static MI_S32 _MI_AO_QueueDraw(_MI_AO_QueueInfo_t *pstQueue, MI_U8 *pu8OutputBuff, MI_S32 s32Size)
{
    MI_S32 s32Tmp = 0;

    MI_ASSERT_FAIL("ao_api.c", 625, (0 != pstQueue));
    MI_ASSERT_FAIL("ao_api.c", 626, (0 != pu8OutputBuff));
    if (s32Size < 0)
    {
        s32Size = 0;
    }
    s32Tmp = pstQueue->s32Size - s32Size;
    if (s32Tmp < 0)
    {
        DBG_WRN(636, "Queue has not enough data\n");
        DBG_WRN(637, "Input Size:%d, Remain data Size:%d\n", s32Size, pstQueue->s32Size);
        return MI_AO_ERR_BUF_EMPTY;
    }
    if ((pstQueue->s32Rear + s32Size) > pstQueue->s32Max)
    {
        s32Tmp = pstQueue->s32Max - pstQueue->s32Rear;
        memcpy(pu8OutputBuff, &pstQueue->pu8Buff[pstQueue->s32Rear], s32Tmp);
        memcpy(&pu8OutputBuff[s32Tmp], pstQueue->pu8Buff, s32Size - s32Tmp);
    }
    else
    {
        memcpy(pu8OutputBuff, &pstQueue->pu8Buff[pstQueue->s32Rear], s32Size);
    }
    pstQueue->s32Rear = (pstQueue->s32Rear + s32Size) % pstQueue->s32Max;
    pstQueue->s32Size -= s32Size;
    return 0;
}

FILE *__MI_AO_OpenFile(const char *const path, MI_AUDIO_DEV AoDevId, const char *const tail)
{
    char tmpDumpFileName[512];
    char fileType[10];
    FILE *pFile = NULL;
    MI_AUDIO_SampleRate_e tmpSampleRate;

    if (path == NULL || tail == NULL)
    {
        return NULL;
    }
    if (AoDevId < 0 || AoDevId > 3)
    {
        return NULL;
    }
    memset(tmpDumpFileName, 0, 512);
    if (strcmp("User", tail) == 0)
    {
        strncpy(&fileType[0], "unknown", 9);
    }
    else if (strcmp("DecIn", tail) == 0)
    {
        if (_gastAoDevInfoUsr[AoDevId].astChanInfo[0].stAoAdecConfig.eAdecType == E_MI_AUDIO_ADEC_TYPE_G711A)
        {
            strncpy(&fileType[0], "g711a", 9);
        }
        else if (_gastAoDevInfoUsr[AoDevId].astChanInfo[0].stAoAdecConfig.eAdecType == E_MI_AUDIO_ADEC_TYPE_G711U)
        {
            strncpy(&fileType[0], "g711u", 9);
        }
        else if (_gastAoDevInfoUsr[AoDevId].astChanInfo[0].stAoAdecConfig.eAdecType == E_MI_AUDIO_ADEC_TYPE_G726)
        {
            strncpy(&fileType[0], "g726", 9);
        }
    }
    else
    {
        strncpy(&fileType[0], "pcm", 9);
    }
    if (strcmp("DecIn", tail) == 0 || strcmp("DecOut", tail) == 0 || strcmp("User", tail) == 0)
    {
        snprintf(tmpDumpFileName, 511, "%s/MI_AO_Dev%d_%s.%s", path, AoDevId, tail, fileType);
    }
    else if (strcmp("ResIn", tail) == 0)
    {
        tmpSampleRate = _gastAoDevInfoUsr[AoDevId].astChanInfo[0].eInResampleRate;
        snprintf(tmpDumpFileName, 511, "%s/MI_AO_Dev%d_%dK_%s.%s", path, AoDevId, tmpSampleRate / 1000, tail, fileType);
    }
    else
    {
        tmpSampleRate = _gastAoDevInfoUsr[AoDevId].stDevAttr.eSamplerate;
        snprintf(tmpDumpFileName, 511, "%s/MI_AO_Dev%d_%dK_%s.%s", path, AoDevId, tmpSampleRate / 1000, tail, fileType);
    }
    pFile = fopen(tmpDumpFileName, "w+");
    if (pFile == NULL)
    {
        DBG_ERR(724, "open file[%s] failed\n", tmpDumpFileName);
    }
    return pFile;
}

MI_S32 _MI_AO_OpenDumpFile(MI_AUDIO_DEV AoDevId, MI_AO_DumpType type)
{
    char *pEnvValue = NULL;

    MI_ASSERT_FAIL("ao_api.c", 734, (AoDevId >= 0));
    MI_ASSERT_FAIL("ao_api.c", 734, (AoDevId < _MI_AO_GetDevNumOfChip()));
    switch (type)
    {
        case MI_AO_DUMP_USER:
            pEnvValue = getenv("MI_AO_DUMP_USER_ENABLE");
            break;
        case MI_AO_DUMP_DST:
            pEnvValue = getenv("MI_AO_DUMP_PCM_ENABLE");
            break;
        case MI_AO_DUMP_VQE:
            pEnvValue = getenv("MI_AO_DUMP_VQE_ENABLE");
            break;
        case MI_AO_DUMP_RES:
            pEnvValue = getenv("MI_AO_DUMP_RES_ENABLE");
            break;
        case MI_AO_DUMP_DEC:
            pEnvValue = getenv("MI_AO_DUMP_DEC_ENABLE");
            break;
        default:
            DBG_ERR(770, "dump type error!!!\n");
            return MI_AO_ERR_ILLEGAL_PARAM;
    }
    if (pEnvValue != NULL && (*pEnvValue) != 0 && atoi(pEnvValue) == 1)
    {
        pEnvValue = getenv("MI_AO_DUMP_PATH");
        if (pEnvValue != NULL && (*pEnvValue) != 0)
        {
            switch (type)
            {
                case MI_AO_DUMP_USER:
                    _gastUserData = __MI_AO_OpenFile(pEnvValue, AoDevId, "User");
                    if (_gastUserData == NULL)
                    {
                        DBG_ERR(788, "Open dump file failed! Dev[%d] Path[%s] Dst \n", AoDevId, pEnvValue);
                    }
                    break;
                case MI_AO_DUMP_DST:
                    _gastPcmData = __MI_AO_OpenFile(pEnvValue, AoDevId, "Dst");
                    if (_gastPcmData == NULL)
                    {
                        DBG_ERR(798, "Open dump file failed! Dev[%d] Path[%s] Dst \n", AoDevId, pEnvValue);
                    }
                    break;
                case MI_AO_DUMP_VQE:
                    _gastVqeInData = __MI_AO_OpenFile(pEnvValue, AoDevId, "VqeIn");
                    _gastVqeOutData = __MI_AO_OpenFile(pEnvValue, AoDevId, "VqeOut");
                    if (_gastVqeInData == NULL)
                    {
                        DBG_ERR(809, "Open dump file failed! Dev[%d] Path[%s] VqeIn \n", AoDevId, pEnvValue);
                    }
                    if (_gastVqeOutData == NULL)
                    {
                        DBG_ERR(814, "Open dump file failed! Dev[%d] Path[%s] VqeOut \n", AoDevId, pEnvValue);
                    }
                    break;
                case MI_AO_DUMP_RES:
                    _gastResInData = __MI_AO_OpenFile(pEnvValue, AoDevId, "ResIn");
                    _gastResOutData = __MI_AO_OpenFile(pEnvValue, AoDevId, "ResOut");
                    if (_gastResInData == NULL)
                    {
                        DBG_ERR(825, "Open dump file failed! Dev[%d] Path[%s] ResIn \n", AoDevId, pEnvValue);
                    }
                    if (_gastResOutData == NULL)
                    {
                        DBG_ERR(830, "Open dump file failed! Dev[%d] Path[%s] ResOut \n", AoDevId, pEnvValue);
                    }
                    break;
                case MI_AO_DUMP_DEC:
                    _gastDecInData = __MI_AO_OpenFile(pEnvValue, AoDevId, "DecIn");
                    _gastDecOutData = __MI_AO_OpenFile(pEnvValue, AoDevId, "DecOut");
                    if (_gastDecInData == NULL)
                    {
                        DBG_ERR(841, "Open dump file failed! Dev[%d] Path[%s] DecIn \n", AoDevId, pEnvValue);
                    }
                    if (_gastDecOutData == NULL)
                    {
                        DBG_ERR(846, "Open dump file failed! Dev[%d] Path[%s] DecOut \n", AoDevId, pEnvValue);
                    }
                    break;
            }
        }
        else
        {
            DBG_ERR(854, "Env variable \"MI_AI_DUMP_PATH\" has not set!!!\n");
        }
    }
    return 0;
}

MI_S32 _MI_AO_CloseDumpFile(MI_AUDIO_DEV AoDevId, MI_AO_DumpType type)
{
    MI_ASSERT_FAIL("ao_api.c", 863, (AoDevId >= 0));
    MI_ASSERT_FAIL("ao_api.c", 863, (AoDevId < _MI_AO_GetDevNumOfChip()));
    switch (type)
    {
        case MI_AO_DUMP_USER:
            if (_gastUserData != NULL)
            {
                fclose(_gastUserData);
            }
            break;
        case MI_AO_DUMP_DST:
            if (_gastPcmData != NULL)
            {
                fclose(_gastPcmData);
            }
            break;
        case MI_AO_DUMP_VQE:
            if (_gastVqeInData != NULL)
            {
                fclose(_gastVqeInData);
            }
            if (_gastVqeOutData != NULL)
            {
                fclose(_gastVqeOutData);
            }
            break;
        case MI_AO_DUMP_RES:
            if (_gastResInData != NULL)
            {
                fclose(_gastResInData);
            }
            if (_gastResOutData != NULL)
            {
                fclose(_gastResOutData);
            }
            break;
        case MI_AO_DUMP_DEC:
            if (_gastDecInData != NULL)
            {
                fclose(_gastDecInData);
            }
            if (_gastDecOutData != NULL)
            {
                fclose(_gastDecOutData);
            }
            break;
        default:
            DBG_ERR(925, "dump type error!!!\n");
            return MI_AO_ERR_ILLEGAL_PARAM;
    }
    return 0;
}

static SrcConversionMode _MI_AO_GetSrcConvertMode(MI_AUDIO_SampleRate_e eInResampleRate, MI_AUDIO_SampleRate_e eOutSamplerate)
{
    switch (eInResampleRate)
    {
        case E_MI_AUDIO_SAMPLE_RATE_8000:
            switch (eOutSamplerate)
            {
                case E_MI_AUDIO_SAMPLE_RATE_16000:
                    return SRC_8k_to_16k;
                case E_MI_AUDIO_SAMPLE_RATE_32000:
                    return SRC_8k_to_32k;
                case E_MI_AUDIO_SAMPLE_RATE_48000:
                    return SRC_8k_to_48k;
                default:
                    DBG_ERR(953, "Can't found correct mode for sample rate %d to %d\n", eInResampleRate, eOutSamplerate);
                    break;
            }
            break;
        case E_MI_AUDIO_SAMPLE_RATE_16000:
            switch (eOutSamplerate)
            {
                case E_MI_AUDIO_SAMPLE_RATE_8000:
                    return SRC_16k_to_8k;
                case E_MI_AUDIO_SAMPLE_RATE_32000:
                    return SRC_16k_to_32k;
                case E_MI_AUDIO_SAMPLE_RATE_48000:
                    return SRC_16k_to_48k;
                default:
                    DBG_ERR(971, "Can't found correct mode for sample rate %d to %d\n", eInResampleRate, eOutSamplerate);
                    break;
            }
            break;
        case E_MI_AUDIO_SAMPLE_RATE_32000:
            switch (eOutSamplerate)
            {
                case E_MI_AUDIO_SAMPLE_RATE_8000:
                    return SRC_32k_to_8k;
                case E_MI_AUDIO_SAMPLE_RATE_16000:
                    return SRC_32k_to_16k;
                case E_MI_AUDIO_SAMPLE_RATE_48000:
                    return SRC_32k_to_48k;
                default:
                    DBG_ERR(989, "Can't found correct mode for sample rate %d to %d\n", eInResampleRate, eOutSamplerate);
                    break;
            }
            break;
        case E_MI_AUDIO_SAMPLE_RATE_48000:
            switch (eOutSamplerate)
            {
                case E_MI_AUDIO_SAMPLE_RATE_8000:
                    return SRC_48k_to_8k;
                case E_MI_AUDIO_SAMPLE_RATE_16000:
                    return SRC_48k_to_16k;
                case E_MI_AUDIO_SAMPLE_RATE_32000:
                    return SRC_48k_to_32k;
                default:
                    DBG_ERR(1007, "Can't found correct mode for sample rate %d to %d\n", eInResampleRate, eOutSamplerate);
                    break;
            }
            break;
        default:
            DBG_ERR(1013, "Can't found correct mode for sample rate %d to %d\n", eInResampleRate, eOutSamplerate);
            break;
    }
    return MI_AO_ERR_ILLEGAL_PARAM;
}

static MI_S32 _MI_AO_ReSmpInit(MI_AUDIO_DEV AoDevId, MI_AI_CHN AoChn, MI_AUDIO_SampleRate_e eInSampleRate)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_U32 u32SrcBufSize = 0;
    SRCStructProcess stSrcStruct;
    MI_AUDIO_SampleRate_e eAttrSampleRate = _gastAoDevInfoUsr[AoDevId].stDevAttr.eSamplerate;
    MI_U16 u16ChanlNum = _gastAoDevInfoUsr[AoDevId].stDevAttr.u32ChnCnt;
    MI_U32 u32SrcUnit;

    if (u16ChanlNum != 1 && u16ChanlNum != 2)
    {
        DBG_ERR(1041, "It can not support %d Channels.\n", u16ChanlNum);
        return MI_AO_ERR_ILLEGAL_PARAM;
    }
    u32SrcUnit = _gastAoDevInfoUsr[AoDevId].stDevAttr.u32PtNumPerFrm;
    stSrcStruct.WaveIn_srate = eInSampleRate / 1000;
    stSrcStruct.channel = u16ChanlNum;
    stSrcStruct.mode = _MI_AO_GetSrcConvertMode(eInSampleRate, eAttrSampleRate);
    MI_ASSERT_FAIL("ao_api.c", 1049, (stSrcStruct.mode != (((MI_S32)( ((0x80000000L + 0x20000000L)) | ((E_MI_MODULE_ID_AO) << 16 ) | ((E_MI_ERR_LEVEL_ERROR)<<12) | (E_MI_ERR_ILLEGAL_PARAM) )))));
    u32SrcUnit = 256;
    stSrcStruct.point_number = u32SrcUnit;
    if (_gastAoDevInfoUsr[AoDevId].stSrcLibInfo.IaaSrc_GetBufferSize == NULL)
    {
        DBG_ERR(1057, "IaaSrc_GetBufferSize function pointer is NULL!!!\n");
        return MI_AO_ERR_NULL_PTR;
    }
    u32SrcBufSize = _gastAoDevInfoUsr[AoDevId].stSrcLibInfo.IaaSrc_GetBufferSize(stSrcStruct.mode);
    if (u32SrcBufSize == 0)
    {
        DBG_ERR(1064, "Src buffer size is zero!!!\n");
        return MI_AO_ERR_ILLEGAL_PARAM;
    }
    CamOsPrintf("[%s:%d] Src Buffer size:%d.\n", __FUNCTION__, 1067, u32SrcBufSize);
    _gastAoDevInfoUsr[AoDevId].astChanInfo[AoChn].pSrcWorkingBuf = CamOsMemAlloc(u32SrcBufSize);
    if (_gastAoDevInfoUsr[AoDevId].astChanInfo[AoChn].pSrcWorkingBuf == NULL)
    {
        DBG_ERR(1079, "Malloc IaaSrc_GetBufferSize failed.\n");
        return MI_AO_ERR_NOMEM;
    }
    if (_gastAoDevInfoUsr[AoDevId].stSrcLibInfo.IaaSrc_Init == NULL)
    {
        DBG_ERR(1086, "IaaSrc_Init function pointer is NILL!!!\n");
        return MI_AO_ERR_NULL_PTR;
    }
    _gastAoDevInfoUsr[AoDevId].astChanInfo[AoChn].hSrcHandle = _gastAoDevInfoUsr[AoDevId].stSrcLibInfo.IaaSrc_Init(_gastAoDevInfoUsr[AoDevId].astChanInfo[AoChn].pSrcWorkingBuf, &stSrcStruct);
    if (_gastAoDevInfoUsr[AoDevId].astChanInfo[AoChn].hSrcHandle == NULL)
    {
        DBG_ERR(1100, "_MI_AO_ReSmpInit Fail !!!!! \n");
        return MI_AO_ERR_NULL_PTR;
    }
    return s32Ret;
}

static MI_S32 _MI_AO_VqeInit(MI_AUDIO_DEV AoDevId, MI_AO_CHN AoChn)
{
    MI_S32 s32Ret = MI_SUCCESS;
    AudioProcessInit stApstruct;
    AudioApcBufferConfig stApcBufCfg;
    MI_U16 u16ChanlNum;
    MI_AO_VqeConfig_t stAoVqeConfig;
    AudioAnrConfig stAnrInfo;
    AudioEqConfig stEqInfo;
    AudioHpfConfig stHpfInfo;
    AudioAgcConfig stAgcInfo;
    MI_U32 u32ApcBufSize = 0;

    stAoVqeConfig = _gastAoDevInfoUsr[AoDevId].astChanInfo[AoChn].stAoVqeConfig;
    memset(&stApstruct, 0, sizeof(AudioProcessInit));
    stApstruct.point_number = 128;
    u16ChanlNum = _gastAoDevInfoUsr[AoDevId].stDevAttr.u32ChnCnt;
    if (u16ChanlNum != 1 && u16ChanlNum != 2)
    {
        DBG_ERR(1131, "It can not support %d Channels.\n", u16ChanlNum);
        return MI_AO_ERR_ILLEGAL_PARAM;
    }
    stApstruct.channel = u16ChanlNum;
    switch (_gastAoDevInfoUsr[AoDevId].stDevAttr.eSamplerate)
    {
        case E_MI_AUDIO_SAMPLE_RATE_8000:
            stApstruct.sample_rate = IAA_APC_SAMPLE_RATE_8000;
            break;
        case E_MI_AUDIO_SAMPLE_RATE_16000:
            stApstruct.sample_rate = IAA_APC_SAMPLE_RATE_16000;
            break;
        case E_MI_AUDIO_SAMPLE_RATE_48000:
            stApstruct.sample_rate = IAA_APC_SAMPLE_RATE_48000;
            break;
        default:
            DBG_ERR(1136, "eIaaSampleRate is illegal %d\n", _gastAoDevInfoUsr[AoDevId].stDevAttr.eSamplerate);
            break;
    }
    memset(&stApcBufCfg, 0, sizeof(AudioApcBufferConfig));
    stApcBufCfg.agc_enable = stAoVqeConfig.bAgcOpen;
    stApcBufCfg.anr_enable = stAoVqeConfig.bAnrOpen;
    stApcBufCfg.dr_enable = 0;
    stApcBufCfg.eq_enable = stAoVqeConfig.bEqOpen != 0 || stAoVqeConfig.bHpfOpen != 0;
    stApcBufCfg.vad_enable = 0;
    if (_gastAoDevInfoUsr[AoDevId].stVqeLibInfo.IaaApc_GetBufferSize == NULL)
    {
        DBG_ERR(1150, "IaaApc_GetBufferSize function pointer is NULL!!!\n");
        return MI_AO_ERR_NULL_PTR;
    }
    u32ApcBufSize = _gastAoDevInfoUsr[AoDevId].stVqeLibInfo.IaaApc_GetBufferSize(&stApcBufCfg);
    if (u32ApcBufSize == 0)
    {
        DBG_ERR(1160, "Apc buffer size is zero!!!\n");
        return MI_AO_ERR_ILLEGAL_PARAM;
    }
    CamOsPrintf("[%s:%d] Apc buffer size:%d.\n", __FUNCTION__, 1163, u32ApcBufSize);
    _gastAoDevInfoUsr[AoDevId].astChanInfo[AoChn].pApcWorkingBuf = CamOsMemAlloc(u32ApcBufSize);
    if (_gastAoDevInfoUsr[AoDevId].astChanInfo[AoChn].pApcWorkingBuf == NULL)
    {
        DBG_ERR(1168, "Malloc IaaApc_GetBuffer failed\n");
        return MI_AO_ERR_NOBUF;
    }
    if (_gastAoDevInfoUsr[AoDevId].stVqeLibInfo.IaaApc_Init == NULL)
    {
        DBG_ERR(1175, "IaaApc_Init function pointer is NULL!!!\n");
        return MI_AO_ERR_NULL_PTR;
    }
    _gastAoDevInfoUsr[AoDevId].astChanInfo[AoChn].hApcHandle = _gastAoDevInfoUsr[AoDevId].stVqeLibInfo.IaaApc_Init(_gastAoDevInfoUsr[AoDevId].astChanInfo[AoChn].pApcWorkingBuf, &stApstruct, &stApcBufCfg);
    if (_gastAoDevInfoUsr[AoDevId].astChanInfo[AoChn].hApcHandle == NULL)
    {
        DBG_ERR(1191, "IaaApc_Init FAIL !!!!!!!!!!!!!!!!!!!\n");
        return MI_AO_ERR_VQE_ERR;
    }
    memset(&stAnrInfo, 0, sizeof(AudioAnrConfig));
    stAnrInfo.anr_enable = stAoVqeConfig.bAnrOpen;
    stAnrInfo.user_mode = stAoVqeConfig.stAnrCfg.eMode;
    switch (stAoVqeConfig.stAnrCfg.eNrSpeed)
    {
        case E_MI_AUDIO_NR_SPEED_LOW:
            stAnrInfo.anr_converge_speed = NR_SPEED_LOW;
            break;
        case E_MI_AUDIO_NR_SPEED_MID:
            stAnrInfo.anr_converge_speed = NR_SPEED_MID;
            break;
        case E_MI_AUDIO_NR_SPEED_HIGH:
            stAnrInfo.anr_converge_speed = NR_SPEED_HIGH;
            break;
        default:
            DBG_ERR(1199, "eIaaNrSpeed is illegal %d\n", stAoVqeConfig.stAnrCfg.eNrSpeed);
            break;
    }
    stAnrInfo.anr_intensity = stAoVqeConfig.stAnrCfg.u32NrIntensity;
    stAnrInfo.anr_smooth_level = stAoVqeConfig.stAnrCfg.u32NrSmoothLevel;
    memset(&stEqInfo, 0, sizeof(AudioEqConfig));
    stEqInfo.eq_enable = stAoVqeConfig.bEqOpen;
    stEqInfo.user_mode = stAoVqeConfig.stEqCfg.eMode;
    memcpy(stEqInfo.eq_gain_db, stAoVqeConfig.stEqCfg.s16EqGainDb, 258);
    memset(&stHpfInfo, 0, sizeof(AudioHpfConfig));
    stHpfInfo.hpf_enable = stAoVqeConfig.bHpfOpen;
    stHpfInfo.user_mode = stAoVqeConfig.stHpfCfg.eMode;
    switch (stAoVqeConfig.stHpfCfg.eHpfFreq)
    {
        case E_MI_AUDIO_HPF_FREQ_80:
            stHpfInfo.cutoff_frequency = AUDIO_HPF_FREQ_80;
            break;
        case E_MI_AUDIO_HPF_FREQ_120:
            stHpfInfo.cutoff_frequency = AUDIO_HPF_FREQ_120;
            break;
        case E_MI_AUDIO_HPF_FREQ_150:
            stHpfInfo.cutoff_frequency = AUDIO_HPF_FREQ_150;
            break;
        default:
            stHpfInfo.cutoff_frequency = AUDIO_HPF_FREQ_BUTT;
            DBG_ERR(1213, "eHpfFreq is illegal = %d \n", stAoVqeConfig.stHpfCfg.eHpfFreq);
            break;
    }
    memset(&stAgcInfo, 0, sizeof(AudioAgcConfig));
    stAgcInfo.agc_enable = stAoVqeConfig.bAgcOpen;
    stAgcInfo.user_mode = stAoVqeConfig.stAgcCfg.eMode;
    stAgcInfo.attack_time = stAoVqeConfig.stAgcCfg.u32AttackTime;
    stAgcInfo.release_time = stAoVqeConfig.stAgcCfg.u32ReleaseTime;
    memcpy(stAgcInfo.compression_ratio_input, stAoVqeConfig.stAgcCfg.s16Compression_ratio_input, sizeof(stAgcInfo.compression_ratio_input));
    memcpy(stAgcInfo.compression_ratio_output, stAoVqeConfig.stAgcCfg.s16Compression_ratio_output, sizeof(stAgcInfo.compression_ratio_output));
    stAgcInfo.drop_gain_max = stAoVqeConfig.stAgcCfg.u32DropGainMax;
    stAgcInfo.gain_info.gain_init = stAoVqeConfig.stAgcCfg.stAgcGainInfo.s32GainInit;
    stAgcInfo.gain_info.gain_max = stAoVqeConfig.stAgcCfg.stAgcGainInfo.s32GainMax;
    stAgcInfo.gain_info.gain_min = stAoVqeConfig.stAgcCfg.stAgcGainInfo.s32GainMin;
    stAgcInfo.noise_gate_attenuation_db = stAoVqeConfig.stAgcCfg.u32NoiseGateAttenuationDb;
    stAgcInfo.noise_gate_db = stAoVqeConfig.stAgcCfg.s32NoiseGateDb;
    stAgcInfo.target_level_db = stAoVqeConfig.stAgcCfg.s32TargetLevelDb;
    if (_gastAoDevInfoUsr[AoDevId].astChanInfo[AoChn].hApcHandle == NULL)
    {
        DBG_ERR(1245, "hApcHandle is NULL!!!!!!\n");
        return MI_AO_ERR_ILLEGAL_PARAM;
    }
    if (_gastAoDevInfoUsr[AoDevId].stVqeLibInfo.IaaApc_Config == NULL)
    {
        DBG_ERR(1252, "IaaApc_Config function pointer is NULL!!!\n");
        return MI_AO_ERR_NULL_PTR;
    }
    s32Ret = _gastAoDevInfoUsr[AoDevId].stVqeLibInfo.IaaApc_Config(_gastAoDevInfoUsr[AoDevId].astChanInfo[AoChn].hApcHandle, &stAnrInfo, &stEqInfo, &stHpfInfo, NULL, NULL, &stAgcInfo);
    if (s32Ret != MI_SUCCESS)
    {
        DBG_ERR(1263, "IaaPac_config FAIL !!!!!!!!!!!!!!!!!!!\n");
        return MI_AO_ERR_VQE_ERR;
    }
    return s32Ret;
}

MI_S32 _MI_AO_G726Init(MI_AUDIO_DEV AoDevId, stG726State_t *pstG726Info, MI_S32 s32BitRate)
{
    MI_ASSERT_FAIL("ao_api.c", 1272, (0 != pstG726Info));
    if (_gastAoDevInfoUsr[AoDevId].stG726LibInfo.g726_init == NULL)
    {
        DBG_ERR(1277, "g726_init function pointer is NULL!!!\n");
        return MI_AO_ERR_NULL_PTR;
    }
    _gastAoDevInfoUsr[AoDevId].stG726LibInfo.g726_init(pstG726Info, s32BitRate);
    return 0;
}

static MI_S32 _MI_AO_AdecInit(MI_AUDIO_DEV AoDevId, MI_AO_CHN AoChn)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_AO_AdecConfig_t stAoAdecConfig;
    stG726State_t *pstG726Info = NULL;

    stAoAdecConfig = _gastAoDevInfoUsr[AoDevId].astChanInfo[AoChn].stAoAdecConfig;
    if (stAoAdecConfig.eAdecType == E_MI_AUDIO_ADEC_TYPE_G726)
    {
        pstG726Info = CamOsMemAlloc(76);
        MI_ASSERT_FAIL("ao_api.c", 1299, (0 != pstG726Info));
        memset(pstG726Info, 0, sizeof(stG726State_t));
        switch (stAoAdecConfig.stAdecG726Cfg.eG726Mode)
        {
            case E_MI_AUDIO_G726_MODE_16:
                _MI_AO_G726Init(AoDevId, pstG726Info, 16000);
                CamOsPrintf("_MI_AO_G726Init 16k\n");
                break;
            case E_MI_AUDIO_G726_MODE_24:
                _MI_AO_G726Init(AoDevId, pstG726Info, 24000);
                CamOsPrintf("_MI_AO_G726Init 24k\n");
                break;
            case E_MI_AUDIO_G726_MODE_32:
                _MI_AO_G726Init(AoDevId, pstG726Info, 32000);
                CamOsPrintf("_MI_AO_G726Init 32k\n");
                break;
            case E_MI_AUDIO_G726_MODE_40:
                _MI_AO_G726Init(AoDevId, pstG726Info, 40000);
                CamOsPrintf("_MI_AO_G726Init 40k\n");
                break;
            default:
                DBG_ERR(1325, "G726 Mode is not find:%d\n", stAoAdecConfig.stAdecG726Cfg.eG726Mode);
                CamOsMemRelease(pstG726Info);
                return 289;
        }
    }
    _gastAoDevInfoUsr[AoDevId].astChanInfo[AoChn].hG726Handle = pstG726Info;
    return s32Ret;
}

static MI_S32 _MI_AO_DoVqe(MI_AUDIO_DEV AoDevId, MI_AO_CHN AoChn, MI_AUDIO_Frame_t *pstData, _MI_AO_QueueInfo_t *pstInputQueue, _MI_AO_QueueInfo_t *pstOutputQueue)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_S32 s32GetSize;
    MI_S32 s32BitwidthByte;
    MI_U16 u16ChanlNum;
    MI_U8 *pu8InputBuff = _gastAoDevInfoUsr[AoDevId].astChanInfo[AoChn].pu8InputBuff;
    APC_HANDLE hApcHandle;

    MI_ASSERT_FAIL("ao_api.c", 1349, (0 != pu8InputBuff));
    switch (pstData->eBitwidth)
    {
        case E_MI_AUDIO_BIT_WIDTH_16:
            s32BitwidthByte = 2;
            break;
        case E_MI_AUDIO_BIT_WIDTH_24:
            s32BitwidthByte = 4;
            break;
        default:
            s32BitwidthByte = 0;
            DBG_ERR(1350, "BitWidth is illegal = %u.\n", pstData->eBitwidth);
            break;
    }
    u16ChanlNum = _gastAoDevInfoUsr[AoDevId].stDevAttr.u32ChnCnt;
    if (u16ChanlNum != 1 && u16ChanlNum != 2)
    {
        DBG_ERR(1355, "It can not support %d Channels.\n", u16ChanlNum);
        return MI_AO_ERR_ILLEGAL_PARAM;
    }
    s32GetSize = 128 * s32BitwidthByte * u16ChanlNum;
    hApcHandle = _gastAoDevInfoUsr[AoDevId].astChanInfo[AoChn].hApcHandle;
    if (pstInputQueue->s32Size < s32GetSize)
    {
        return s32Ret;
    }
    while (pstInputQueue->s32Size >= s32GetSize)
    {
        memset(pu8InputBuff, 0, 51200);
        s32Ret = _MI_AO_QueueDraw(pstInputQueue, pu8InputBuff, s32GetSize);
        if (s32Ret != MI_SUCCESS)
        {
            return s32Ret;
        }
        if (_gastVqeInData != NULL)
        {
            fwrite(pu8InputBuff, s32GetSize, 1, _gastVqeInData);
        }
        if (hApcHandle == NULL)
        {
            DBG_ERR(1382, "hApcHandle is NULL!!!!!!\n");
        }
        else
        {
            if (_gastAoDevInfoUsr[AoDevId].stVqeLibInfo.IaaApc_Run == NULL)
            {
                DBG_ERR(1389, "IaaApc_Run function pointer is NULL!!!\n");
                return MI_AO_ERR_NULL_PTR;
            }
            s32Ret = _gastAoDevInfoUsr[AoDevId].stVqeLibInfo.IaaApc_Run(hApcHandle, (short int *)pu8InputBuff);
        }
        if (s32Ret != MI_SUCCESS)
        {
            DBG_WRN(1401, "IaaApc_Run failed\n");
            return MI_AO_ERR_VQE_ERR;
        }
        if (_gastVqeOutData != NULL)
        {
            fwrite(pu8InputBuff, s32GetSize, 1, _gastVqeOutData);
        }
        s32Ret = _MI_AO_QueueInsert(pstOutputQueue, pu8InputBuff, s32GetSize);
    }
    return s32Ret;
}

static MI_S32 _MI_AO_G711Decoder(MI_AUDIO_DEV AoDevId, MI_AO_CHN AoChn, _MI_AO_QueueInfo_t *pstInputQueue, _MI_AO_QueueInfo_t *pstOutputQueue, MI_AUDIO_AdecType_e eG711Type)
{
    MI_S32 s32GetSize = 0;
    MI_S32 s32Ret = MI_SUCCESS;
    MI_U8 *pu8InputBuff = _gastAoDevInfoUsr[AoDevId].astChanInfo[AoChn].pu8InputBuff;
    MI_U8 *pu8OutputBuff = _gastAoDevInfoUsr[AoDevId].astChanInfo[AoChn].pu8OutputBuff;

    MI_ASSERT_FAIL("ao_api.c", 1428, (0 != pu8InputBuff));
    MI_ASSERT_FAIL("ao_api.c", 1429, (0 != pu8OutputBuff));
    memset(pu8InputBuff, 0, 51200);
    memset(pu8OutputBuff, 0, 51200);
    if (pstInputQueue->s32Size < 25600)
    {
        s32GetSize = pstInputQueue->s32Size;
    }
    else
    {
        s32GetSize = 25600;
    }
    s32Ret = _MI_AO_QueueDraw(pstInputQueue, pu8InputBuff, s32GetSize);
    if (s32Ret != MI_SUCCESS)
    {
        return s32Ret;
    }
    if (_gastDecInData != NULL)
    {
        fwrite(pu8InputBuff, s32GetSize, 1, _gastDecInData);
    }
    if (_gastAoDevInfoUsr[AoDevId].stG711LibInfo.G711Decoder == NULL)
    {
        DBG_ERR(1458, "G711Decoder function pointer is NULL!!!\n");
        return MI_AO_ERR_NULL_PTR;
    }
    switch (eG711Type)
    {
        case E_MI_AUDIO_ADEC_TYPE_G711A:
            _gastAoDevInfoUsr[AoDevId].stG711LibInfo.G711Decoder((short int *)pu8OutputBuff, pu8InputBuff, s32GetSize, 0);
            break;
        case E_MI_AUDIO_ADEC_TYPE_G711U:
            _gastAoDevInfoUsr[AoDevId].stG711LibInfo.G711Decoder((short int *)pu8OutputBuff, pu8InputBuff, s32GetSize, 1);
            break;
        default:
            DBG_ERR(1484, "G711 Decoder Type not find:%d\n", eG711Type);
            return MI_AO_ERR_NOT_PERM;
    }
    if (_gastDecOutData != NULL)
    {
        fwrite(pu8OutputBuff, s32GetSize * 2, 1, _gastDecOutData);
    }
    s32Ret = _MI_AO_QueueInsert(pstOutputQueue, pu8OutputBuff, s32GetSize * 2);
    return s32Ret;
}

static MI_S32 _MI_AO_G726Decoder(MI_AUDIO_DEV AoDevId, MI_AO_CHN AoChn, _MI_AO_QueueInfo_t *pstInputQueue, _MI_AO_QueueInfo_t *pstOutputQueue, MI_AUDIO_G726Mode_e eG726Mode)
{
    MI_S32 s32WriteSize = 0;
    MI_S32 s32Ret = MI_SUCCESS;
    MI_U32 u32AdecUnit;
    MI_U8 *pu8InputBuff = _gastAoDevInfoUsr[AoDevId].astChanInfo[AoChn].pu8InputBuff;
    MI_U8 *pu8OutputBuff = _gastAoDevInfoUsr[AoDevId].astChanInfo[AoChn].pu8OutputBuff;
    stG726State_t *hG726Handle = NULL;

    MI_ASSERT_FAIL("ao_api.c", 1512, (0 != pu8InputBuff));
    MI_ASSERT_FAIL("ao_api.c", 1513, (0 != pu8OutputBuff));
    u32AdecUnit = pstInputQueue->s32Size;
    if (u32AdecUnit <= 59)
    {
        return 0;
    }
    if (u32AdecUnit > 1200)
    {
        u32AdecUnit = 1200;
    }
    else
    {
        u32AdecUnit -= (u32AdecUnit % 60);
    }
    memset(pu8InputBuff, 0, 51200);
    memset(pu8OutputBuff, 0, 51200);
    s32Ret = _MI_AO_QueueDraw(pstInputQueue, pu8InputBuff, u32AdecUnit);
    if (s32Ret != MI_SUCCESS)
    {
        return s32Ret;
    }
    if (_gastDecInData != NULL)
    {
        fwrite(pu8InputBuff, u32AdecUnit, 1, _gastDecInData);
    }
    hG726Handle = _gastAoDevInfoUsr[AoDevId].astChanInfo[AoChn].hG726Handle;
    if (hG726Handle == NULL)
    {
        DBG_ERR(1552, "hG726Handle is NULL!!!!!!\n");
    }
    else
    {
        if (_gastAoDevInfoUsr[AoDevId].stG726LibInfo.g726_decode == NULL)
        {
            DBG_ERR(1559, "g726_decode function pointer is NULL!!!\n");
            return MI_AO_ERR_NULL_PTR;
        }
        s32WriteSize = _gastAoDevInfoUsr[AoDevId].stG726LibInfo.g726_decode(hG726Handle, (short int *)pu8OutputBuff, pu8InputBuff, u32AdecUnit);
    }
    if (s32WriteSize <= 0)
    {
        DBG_WRN(1571, "s32WriteSize:%d\n", s32WriteSize);
        return 289;
    }
    if ((s32WriteSize * 2) > 51200)
    {
        DBG_WRN(1577, "g726 decode size is too big:%d\n", s32WriteSize);
        return 289;
    }
    if (_gastDecOutData != NULL)
    {
        fwrite(pu8OutputBuff, s32WriteSize * 2, 1, _gastDecOutData);
    }
    s32Ret = _MI_AO_QueueInsert(pstOutputQueue, pu8OutputBuff, s32WriteSize * 2);
    return s32Ret;
}

static MI_S32 _MI_AO_DoAdec(MI_AUDIO_DEV AoDevId, MI_AO_CHN AoChn, _MI_AO_QueueInfo_t *pstInputQueue, _MI_AO_QueueInfo_t *pstOutputQueue, MI_AO_AdecConfig_t *pstAoAdecInfo)
{
    MI_S32 s32Ret = MI_SUCCESS;

    switch (pstAoAdecInfo->eAdecType)
    {
        case E_MI_AUDIO_ADEC_TYPE_G711A:
        case E_MI_AUDIO_ADEC_TYPE_G711U:
            s32Ret = _MI_AO_G711Decoder(AoDevId, AoChn, pstInputQueue, pstOutputQueue, pstAoAdecInfo->eAdecType);
            break;
        case E_MI_AUDIO_ADEC_TYPE_G726:
            s32Ret = _MI_AO_G726Decoder(AoDevId, AoChn, pstInputQueue, pstOutputQueue, pstAoAdecInfo->stAdecG726Cfg.eG726Mode);
            break;
        default:
            DBG_ERR(1612, "AdecType is not find:%d\n", pstAoAdecInfo->eAdecType);
            s32Ret = MI_AO_ERR_NOT_PERM;
            break;
    }
    return s32Ret;
}

static MI_S32 _MI_AO_DoSrc(MI_AUDIO_DEV AoDevId, MI_AO_CHN AoChn, MI_AUDIO_Frame_t *pstData, _MI_AO_QueueInfo_t *pstInputQueue, _MI_AO_QueueInfo_t *pstOutputQueue)
{
    MI_S32 s32GetSize = 0;
    MI_S32 s32Ret = MI_SUCCESS;
    MI_U8 *pu8InputBuff = _gastAoDevInfoUsr[AoDevId].astChanInfo[AoChn].pu8InputBuff;
    MI_U8 *pu8OutputBuff = _gastAoDevInfoUsr[AoDevId].astChanInfo[AoChn].pu8OutputBuff;
    MI_S32 s32BitwidthByte;
    MI_U16 u16ChanlNum;
    SRC_HANDLE hSrcHandle;
    MI_U32 u32SrcUnit;
    MI_S32 s32SrcOutSample;

    MI_ASSERT_FAIL("ao_api.c", 1632, (0 != pu8InputBuff));
    MI_ASSERT_FAIL("ao_api.c", 1633, (0 != pu8OutputBuff));
    switch (pstData->eBitwidth)
    {
        case E_MI_AUDIO_BIT_WIDTH_16:
            s32BitwidthByte = 2;
            break;
        case E_MI_AUDIO_BIT_WIDTH_24:
            s32BitwidthByte = 4;
            break;
        default:
            s32BitwidthByte = 0;
            DBG_ERR(1634, "BitWidth is illegal = %u.\n", pstData->eBitwidth);
            break;
    }
    u16ChanlNum = _gastAoDevInfoUsr[AoDevId].stDevAttr.u32ChnCnt;
    if (u16ChanlNum != 1 && u16ChanlNum != 2)
    {
        DBG_ERR(1639, "It can not support %d Channels.\n", u16ChanlNum);
        return MI_AO_ERR_ILLEGAL_PARAM;
    }
    hSrcHandle = _gastAoDevInfoUsr[AoDevId].astChanInfo[AoChn].hSrcHandle;
    u32SrcUnit = 256;
    s32GetSize = (s32BitwidthByte * u32SrcUnit) * u16ChanlNum;
    while (pstInputQueue->s32Size > s32GetSize)
    {
        memset(pu8InputBuff, 0, 51200);
        memset(pu8OutputBuff, 0, 51200);
        s32Ret = _MI_AO_QueueDraw(pstInputQueue, pu8InputBuff, s32GetSize);
        if (s32Ret != MI_SUCCESS)
        {
            return s32Ret;
        }
        s32SrcOutSample = 0;
        if (_gastResInData != NULL)
        {
            fwrite(pu8InputBuff, s32GetSize, 1, _gastResInData);
        }
        if (hSrcHandle == NULL)
        {
            DBG_ERR(1666, "hSrcHandle is NULL!!!!!!.\n");
        }
        else
        {
            if (_gastAoDevInfoUsr[AoDevId].stSrcLibInfo.IaaSrc_Run == NULL)
            {
                DBG_ERR(1673, "IaaSrc_Run function pointer is NULL!!!\n");
                return MI_AO_ERR_NULL_PTR;
            }
            s32SrcOutSample = _gastAoDevInfoUsr[AoDevId].stSrcLibInfo.IaaSrc_Run(hSrcHandle, (short int *)pu8InputBuff, (short int *)pu8OutputBuff, u32SrcUnit);
        }
        if (((s32SrcOutSample * s32BitwidthByte) * u16ChanlNum) > 51200)
        {
            DBG_ERR(1685, "Src out size is too big:%d\n", (s32SrcOutSample * s32BitwidthByte) * u16ChanlNum);
            return MI_AO_ERR_NOBUF;
        }
        if (_gastResOutData != NULL)
        {
            fwrite(pu8OutputBuff, (s32SrcOutSample * s32BitwidthByte) * u16ChanlNum, 1, _gastResOutData);
        }
        s32Ret = _MI_AO_QueueInsert(pstOutputQueue, pu8OutputBuff, (s32SrcOutSample * s32BitwidthByte) * u16ChanlNum);
        if (s32Ret != MI_SUCCESS)
        {
            return s32Ret;
        }
    }
    return 0;
}

static MI_S32 _MI_AO_SendToChnInputPort(MI_AUDIO_DEV AoDevId, MI_AO_CHN AoChn, _MI_AO_QueueInfo_t *pstInputQueue, MI_AUDIO_Frame_t *pstData, MI_S32 s32MilliSec, MI_BOOL bReturnErr)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_S32 s32BitwidthByte;
    MI_S32 s32GetSize;
    MI_U16 u16ChanlNum;
    MI_U32 u32NumPerFrm;
    MI_U64 u64StartTime;
    MI_U64 u64CurrentTime = 0;
    MI_AO_QueueStatus_t stQueueStatusInfo;
    MI_AO_SendFrame_t stSendFrame;
    MI_U8 *pu8OutputBuff = _gastAoDevInfoUsr[AoDevId].astChanInfo[AoChn].pu8OutputBuff;
    MI_AO_ChnState_t stStatus;
    MI_S32 s32CheckTimes = 0;
    MI_BOOL bBlockEndless;
    CamOsTimespec_t cts;

    switch (pstData->eBitwidth)
    {
        case E_MI_AUDIO_BIT_WIDTH_16:
            s32BitwidthByte = 2;
            break;
        case E_MI_AUDIO_BIT_WIDTH_24:
            s32BitwidthByte = 4;
            break;
        default:
            s32BitwidthByte = 0;
            DBG_ERR(1726, "BitWidth is illegal = %u.\n", pstData->eBitwidth);
            break;
    }
    u16ChanlNum = _gastAoDevInfoUsr[AoDevId].stDevAttr.u32ChnCnt;
    if (s32MilliSec == -1)
    {
        bBlockEndless = 1;
    }
    else
    {
        if (s32MilliSec < 0)
        {
            DBG_ERR(1736, "The timeour param is illegal!!!\n");
            return MI_AO_ERR_ILLEGAL_PARAM;
        }
        if (s32MilliSec <= 19)
        {
            bBlockEndless = 0;
            s32CheckTimes = 1;
        }
        else
        {
            s32CheckTimes = s32MilliSec / 20;
            bBlockEndless = 0;
        }
    }
    u32NumPerFrm = _gastAoDevInfoUsr[AoDevId].stDevAttr.u32PtNumPerFrm;
    s32GetSize = (s32BitwidthByte * u32NumPerFrm) * u16ChanlNum;
    while (pstInputQueue->s32Size > 0)
    {
        s32GetSize = pstInputQueue->s32Size;
        if (s32GetSize >= 51200)
        {
            s32GetSize = 51200;
        }
        while (bBlockEndless != 0 || s32CheckTimes >= 0)
        {
            s32Ret = MI_AO_QueryChnStat(AoDevId, AoChn, &stStatus);
            if (s32Ret != MI_SUCCESS)
            {
                return s32Ret;
            }
            if (u16ChanlNum == 1)
            {
                if (((s32GetSize + 64) * 2) >= stStatus.u32ChnFreeNum)
                {
                    if (bBlockEndless != 0 || s32CheckTimes-- > 0)
                    {
                        _MI_AO_mSleep(20);
                        continue;
                    }
                    return MI_AO_ERR_NOBUF;
                }
                break;
            }
            if ((s32GetSize + 128) >= stStatus.u32ChnFreeNum)
            {
                if (bBlockEndless != 0 || s32CheckTimes-- > 0)
                {
                    _MI_AO_mSleep(20);
                    continue;
                }
                return MI_AO_ERR_NOBUF;
            }
            break;
        }
        s32Ret = _MI_AO_QueueDraw(pstInputQueue, pu8OutputBuff, s32GetSize);
        if (s32Ret != MI_SUCCESS)
        {
            DBG_ERR(1814, "Input Queue has not enough data!!!!\n");
            return s32Ret;
        }
        if (_gastPcmData != NULL)
        {
            fwrite(pu8OutputBuff, s32GetSize, 1, _gastPcmData);
        }
        memset(&stSendFrame, 0, sizeof(MI_AO_SendFrame_t));
        stSendFrame.AoChn = AoChn;
        stSendFrame.AoDevId = AoDevId;
        stSendFrame.stData.apVirAddr[0] = pu8OutputBuff;
        stSendFrame.stData.u32Len = s32GetSize;
        s32Ret = MI_SYSCALL(MI_AO_SEND_TO_CHN_INPUT_PORT, &stSendFrame);
        if (s32Ret != MI_SUCCESS)
        {
            return s32Ret;
        }
        u64StartTime = _gastAoDevInfoUsr[AoDevId].astChanInfo[AoChn].u64StartTime;
        memset(&stQueueStatusInfo, 0, sizeof(MI_AO_QueueStatus_t));
        stQueueStatusInfo.AoDevId = AoDevId;
        stQueueStatusInfo.AoChn = AoChn;
        stQueueStatusInfo.s32Max = pstInputQueue->s32Max;
        stQueueStatusInfo.s32Size = pstInputQueue->s32Size;
        _gastAoDevInfoUsr[AoDevId].astChanInfo[AoChn].u64GetTotalSize += s32GetSize;
        stQueueStatusInfo.u64GetTotalSize = _gastAoDevInfoUsr[AoDevId].astChanInfo[AoChn].u64GetTotalSize;
        CamOsGetTimeOfDay((CamOsTimespec_t *)&cts.nSec);
        u64CurrentTime = cts.nSec;
        stQueueStatusInfo.u64RunTime = u64CurrentTime - u64StartTime;
        s32Ret = MI_SYSCALL(MI_AO_QUEUE_STATUS, &stQueueStatusInfo);
    }
    return s32Ret;
}

static MI_BOOL _MI_AO_OpenVqeLib(MI_AUDIO_DEV AoDevId)
{
    _gastAoDevInfoUsr[AoDevId].stVqeLibInfo.pApcLibHandle = dlopen("libAPC_LINUX.so", 2);
    if (_gastAoDevInfoUsr[AoDevId].stVqeLibInfo.pApcLibHandle == NULL)
    {
        CamOsPrintf(" %s: Can not load libAPC_LINUX.so!\n", __FUNCTION__);
        return 0;
    }
    _gastAoDevInfoUsr[AoDevId].stVqeLibInfo.IaaApc_GetBufferSize = dlsym(_gastAoDevInfoUsr[AoDevId].stVqeLibInfo.pApcLibHandle, "IaaApc_GetBufferSize");
    if (_gastAoDevInfoUsr[AoDevId].stVqeLibInfo.IaaApc_GetBufferSize == NULL)
    {
        DBG_WRN(1878, " %s: dlsym IaaApc_GetBufferSize failed, %s\n", __FUNCTION__, dlerror());
        goto out;
    }
    _gastAoDevInfoUsr[AoDevId].stVqeLibInfo.IaaApc_Init = dlsym(_gastAoDevInfoUsr[AoDevId].stVqeLibInfo.pApcLibHandle, "IaaApc_Init");
    if (_gastAoDevInfoUsr[AoDevId].stVqeLibInfo.IaaApc_Init == NULL)
    {
        DBG_WRN(1886, " %s: dlsym IaaApc_Init failed, %s\n", __FUNCTION__, dlerror());
        goto out;
    }
    _gastAoDevInfoUsr[AoDevId].stVqeLibInfo.IaaApc_Config = dlsym(_gastAoDevInfoUsr[AoDevId].stVqeLibInfo.pApcLibHandle, "IaaApc_Config");
    if (_gastAoDevInfoUsr[AoDevId].stVqeLibInfo.IaaApc_Config == NULL)
    {
        DBG_WRN(1894, " %s: dlsym IaaApc_Config failed, %s\n", __FUNCTION__, dlerror());
        goto out;
    }
    _gastAoDevInfoUsr[AoDevId].stVqeLibInfo.IaaApc_Run = dlsym(_gastAoDevInfoUsr[AoDevId].stVqeLibInfo.pApcLibHandle, "IaaApc_Run");
    if (_gastAoDevInfoUsr[AoDevId].stVqeLibInfo.IaaApc_Run == NULL)
    {
        DBG_WRN(1902, " %s: dlsym IaaApc_Run failed, %s\n", __FUNCTION__, dlerror());
        goto out;
    }
    _gastAoDevInfoUsr[AoDevId].stVqeLibInfo.IaaApc_Free = dlsym(_gastAoDevInfoUsr[AoDevId].stVqeLibInfo.pApcLibHandle, "IaaApc_Free");
    if (_gastAoDevInfoUsr[AoDevId].stVqeLibInfo.IaaApc_Free == NULL)
    {
        DBG_WRN(1910, " %s: dlsym IaaApc_Free failed, %s\n", __FUNCTION__, dlerror());
        goto out;
    }
    _gastAoDevInfoUsr[AoDevId].stVqeLibInfo.IaaApc_GetLibVersion = dlsym(_gastAoDevInfoUsr[AoDevId].stVqeLibInfo.pApcLibHandle, "IaaApc_GetLibVersion");
    if (_gastAoDevInfoUsr[AoDevId].stVqeLibInfo.IaaApc_GetLibVersion == NULL)
    {
        DBG_WRN(1918, " %s: dlsym IaaApc_GetLibVersion failed, %s\n", __FUNCTION__, dlerror());
        goto out;
    }
    _gastAoDevInfoUsr[AoDevId].stVqeLibInfo.IaaApc_GetVadOut = dlsym(_gastAoDevInfoUsr[AoDevId].stVqeLibInfo.pApcLibHandle, "IaaApc_GetVadOut");
    if (_gastAoDevInfoUsr[AoDevId].stVqeLibInfo.IaaApc_GetVadOut == NULL)
    {
        DBG_WRN(1926, " %s: dlsym IaaApc_GetVadOut failed, %s\n", __FUNCTION__, dlerror());
        goto out;
    }
    _gastAoDevInfoUsr[AoDevId].stVqeLibInfo.IaaApc_GetConfig = dlsym(_gastAoDevInfoUsr[AoDevId].stVqeLibInfo.pApcLibHandle, "IaaApc_GetConfig");
    if (_gastAoDevInfoUsr[AoDevId].stVqeLibInfo.IaaApc_GetConfig == NULL)
    {
        DBG_WRN(1934, " %s: dlsym IaaApc_GetConfig failed, %s\n", __FUNCTION__, dlerror());
        goto out;
    }
    CamOsPrintf(" %s: success\n", __FUNCTION__);
    return 1;
out:
    if (_gastAoDevInfoUsr[AoDevId].stVqeLibInfo.pApcLibHandle != NULL)
    {
        dlclose(_gastAoDevInfoUsr[AoDevId].stVqeLibInfo.pApcLibHandle);
        _gastAoDevInfoUsr[AoDevId].stVqeLibInfo.pApcLibHandle = NULL;
    }
    memset(&_gastAoDevInfoUsr[AoDevId].stVqeLibInfo, 0, sizeof(MI_AUDIO_VqeLibInfo_t));
    return 0;
}

static void _MI_AO_CloseVqeLib(MI_AUDIO_DEV AoDevId)
{
    if (_gastAoDevInfoUsr[AoDevId].stVqeLibInfo.pApcLibHandle != NULL)
    {
        dlclose(_gastAoDevInfoUsr[AoDevId].stVqeLibInfo.pApcLibHandle);
        _gastAoDevInfoUsr[AoDevId].stVqeLibInfo.pApcLibHandle = NULL;
    }
    memset(&_gastAoDevInfoUsr[AoDevId].stVqeLibInfo, 0, sizeof(MI_AUDIO_VqeLibInfo_t));
}

static MI_BOOL _MI_AO_OpenSrcLib(MI_AUDIO_DEV AoDevId)
{
    _gastAoDevInfoUsr[AoDevId].stSrcLibInfo.pSrcLibHandle = dlopen("libSRC_LINUX.so", 2);
    if (_gastAoDevInfoUsr[AoDevId].stSrcLibInfo.pSrcLibHandle == NULL)
    {
        CamOsPrintf(" %s: Can not load libSRC_LINUX.so!\n", __FUNCTION__);
        return 0;
    }
    _gastAoDevInfoUsr[AoDevId].stSrcLibInfo.IaaSrc_GetBufferSize = dlsym(_gastAoDevInfoUsr[AoDevId].stSrcLibInfo.pSrcLibHandle, "IaaSrc_GetBufferSize");
    if (_gastAoDevInfoUsr[AoDevId].stSrcLibInfo.IaaSrc_GetBufferSize == NULL)
    {
        DBG_WRN(1980, " %s: dlsym IaaSrc_GetBufferSize failed, %s\n", __FUNCTION__, dlerror());
        goto out;
    }
    _gastAoDevInfoUsr[AoDevId].stSrcLibInfo.IaaSrc_Init = dlsym(_gastAoDevInfoUsr[AoDevId].stSrcLibInfo.pSrcLibHandle, "IaaSrc_Init");
    if (_gastAoDevInfoUsr[AoDevId].stSrcLibInfo.IaaSrc_Init == NULL)
    {
        DBG_WRN(1988, " %s: dlsym IaaSrc_Init failed, %s\n", __FUNCTION__, dlerror());
        goto out;
    }
    _gastAoDevInfoUsr[AoDevId].stSrcLibInfo.IaaSrc_Run = dlsym(_gastAoDevInfoUsr[AoDevId].stSrcLibInfo.pSrcLibHandle, "IaaSrc_Run");
    if (_gastAoDevInfoUsr[AoDevId].stSrcLibInfo.IaaSrc_Run == NULL)
    {
        DBG_WRN(1996, " %s: dlsym IaaSrc_Run failed, %s\n", __FUNCTION__, dlerror());
        goto out;
    }
    _gastAoDevInfoUsr[AoDevId].stSrcLibInfo.IaaSrc_Release = dlsym(_gastAoDevInfoUsr[AoDevId].stSrcLibInfo.pSrcLibHandle, "IaaSrc_Release");
    if (_gastAoDevInfoUsr[AoDevId].stSrcLibInfo.IaaSrc_Release == NULL)
    {
        DBG_WRN(2004, " %s: dlsym IaaSrc_Release failed, %s\n", __FUNCTION__, dlerror());
        goto out;
    }
    CamOsPrintf(" %s: success\n", __FUNCTION__);
    return 1;
out:
    if (_gastAoDevInfoUsr[AoDevId].stSrcLibInfo.pSrcLibHandle != NULL)
    {
        dlclose(_gastAoDevInfoUsr[AoDevId].stSrcLibInfo.pSrcLibHandle);
        _gastAoDevInfoUsr[AoDevId].stSrcLibInfo.pSrcLibHandle = NULL;
    }
    memset(&_gastAoDevInfoUsr[AoDevId].stSrcLibInfo, 0, sizeof(MI_AUDIO_SrcLibInfo_t));
    return 0;
}

static void _MI_AO_CloseSrcLib(MI_AUDIO_DEV AoDevId)
{
    if (_gastAoDevInfoUsr[AoDevId].stSrcLibInfo.pSrcLibHandle != NULL)
    {
        dlclose(_gastAoDevInfoUsr[AoDevId].stSrcLibInfo.pSrcLibHandle);
        _gastAoDevInfoUsr[AoDevId].stSrcLibInfo.pSrcLibHandle = NULL;
    }
    memset(&_gastAoDevInfoUsr[AoDevId].stSrcLibInfo, 0, sizeof(MI_AUDIO_SrcLibInfo_t));
}

static MI_BOOL _MI_AO_OpenG711Lib(MI_AUDIO_DEV AoDevId)
{
    _gastAoDevInfoUsr[AoDevId].stG711LibInfo.pG711LibHandle = dlopen("libg711.so", 2);
    if (_gastAoDevInfoUsr[AoDevId].stG711LibInfo.pG711LibHandle == NULL)
    {
        CamOsPrintf(" %s: Can not load libg711.so!\n", __FUNCTION__);
        return 0;
    }
    _gastAoDevInfoUsr[AoDevId].stG711LibInfo.G711Encoder = dlsym(_gastAoDevInfoUsr[AoDevId].stG711LibInfo.pG711LibHandle, "G711Encoder");
    if (_gastAoDevInfoUsr[AoDevId].stG711LibInfo.G711Encoder == NULL)
    {
        DBG_WRN(2050, " %s: dlsym G711Encoder failed, %s\n", __FUNCTION__, dlerror());
        goto out;
    }
    _gastAoDevInfoUsr[AoDevId].stG711LibInfo.G711Decoder = dlsym(_gastAoDevInfoUsr[AoDevId].stG711LibInfo.pG711LibHandle, "G711Decoder");
    if (_gastAoDevInfoUsr[AoDevId].stG711LibInfo.G711Decoder == NULL)
    {
        DBG_WRN(2058, " %s: dlsym G711Decoder failed, %s\n", __FUNCTION__, dlerror());
        goto out;
    }
    _gastAoDevInfoUsr[AoDevId].stG711LibInfo.G711Covert = dlsym(_gastAoDevInfoUsr[AoDevId].stG711LibInfo.pG711LibHandle, "G711Covert");
    if (_gastAoDevInfoUsr[AoDevId].stG711LibInfo.G711Covert == NULL)
    {
        DBG_WRN(2066, " %s: dlsym G711Covert failed, %s\n", __FUNCTION__, dlerror());
        goto out;
    }
    CamOsPrintf(" %s: success\n", __FUNCTION__);
    return 1;
out:
    if (_gastAoDevInfoUsr[AoDevId].stG711LibInfo.pG711LibHandle != NULL)
    {
        dlclose(_gastAoDevInfoUsr[AoDevId].stG711LibInfo.pG711LibHandle);
        _gastAoDevInfoUsr[AoDevId].stG711LibInfo.pG711LibHandle = NULL;
    }
    memset(&_gastAoDevInfoUsr[AoDevId].stG711LibInfo, 0, sizeof(MI_AUDIO_G711LibInfo_t));
    return 0;
}

static void _MI_AO_CloseG711Lib(MI_AUDIO_DEV AoDevId)
{
    if (_gastAoDevInfoUsr[AoDevId].stG711LibInfo.pG711LibHandle != NULL)
    {
        dlclose(_gastAoDevInfoUsr[AoDevId].stG711LibInfo.pG711LibHandle);
        _gastAoDevInfoUsr[AoDevId].stG711LibInfo.pG711LibHandle = NULL;
    }
    memset(&_gastAoDevInfoUsr[AoDevId].stG711LibInfo, 0, sizeof(MI_AUDIO_G711LibInfo_t));
}

static MI_BOOL _MI_AO_OpenG726Lib(MI_AUDIO_DEV AoDevId)
{
    _gastAoDevInfoUsr[AoDevId].stG726LibInfo.pG726LibHandle = dlopen("libg726.so", 2);
    if (_gastAoDevInfoUsr[AoDevId].stG726LibInfo.pG726LibHandle == NULL)
    {
        CamOsPrintf(" %s: Can not load libg726.so!\n", __FUNCTION__);
        return 0;
    }
    _gastAoDevInfoUsr[AoDevId].stG726LibInfo.g726_init = dlsym(_gastAoDevInfoUsr[AoDevId].stG726LibInfo.pG726LibHandle, "g726_init");
    if (_gastAoDevInfoUsr[AoDevId].stG726LibInfo.g726_init == NULL)
    {
        DBG_WRN(2113, " %s: dlsym g726_init failed, %s\n", __FUNCTION__, dlerror());
        goto out;
    }
    _gastAoDevInfoUsr[AoDevId].stG726LibInfo.g726_decode = dlsym(_gastAoDevInfoUsr[AoDevId].stG726LibInfo.pG726LibHandle, "g726_decode");
    if (_gastAoDevInfoUsr[AoDevId].stG726LibInfo.g726_decode == NULL)
    {
        DBG_WRN(2121, " %s: dlsym g726_decode failed, %s\n", __FUNCTION__, dlerror());
        goto out;
    }
    _gastAoDevInfoUsr[AoDevId].stG726LibInfo.g726_encode = dlsym(_gastAoDevInfoUsr[AoDevId].stG726LibInfo.pG726LibHandle, "g726_encode");
    if (_gastAoDevInfoUsr[AoDevId].stG726LibInfo.g726_encode == NULL)
    {
        DBG_WRN(2129, " %s: dlsym g726_encode failed, %s\n", __FUNCTION__, dlerror());
        goto out;
    }
    CamOsPrintf(" %s: success\n", __FUNCTION__);
    return 1;
out:
    if (_gastAoDevInfoUsr[AoDevId].stG726LibInfo.pG726LibHandle != NULL)
    {
        dlclose(_gastAoDevInfoUsr[AoDevId].stG726LibInfo.pG726LibHandle);
        _gastAoDevInfoUsr[AoDevId].stG726LibInfo.pG726LibHandle = NULL;
    }
    memset(&_gastAoDevInfoUsr[AoDevId].stG726LibInfo, 0, sizeof(MI_AUDIO_G726LibInfo_t));
    return 0;
}

static void _MI_AO_CloseG726Lib(MI_AUDIO_DEV AoDevId)
{
    if (_gastAoDevInfoUsr[AoDevId].stG726LibInfo.pG726LibHandle != NULL)
    {
        dlclose(_gastAoDevInfoUsr[AoDevId].stG726LibInfo.pG726LibHandle);
        _gastAoDevInfoUsr[AoDevId].stG726LibInfo.pG726LibHandle = NULL;
    }
    memset(&_gastAoDevInfoUsr[AoDevId].stG726LibInfo, 0, sizeof(MI_AUDIO_G726LibInfo_t));
}

MI_S32 MI_AO_SetPubAttr(MI_AUDIO_DEV AoDevId, MI_AUDIO_Attr_t *pstAttr)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_AO_SetPubAttr_t stSetPubAttr;

    MI_ASSERT_FAIL("ao_api.c", 3157, (AoDevId >= 0));
    MI_ASSERT_FAIL("ao_api.c", 3157, (AoDevId < _MI_AO_GetDevNumOfChip()));
    MI_ASSERT_FAIL("ao_api.c", 3158, (0 != pstAttr));
    AO_DEV_LOCK(3160, AoDevId);
    if (_gastAoDevInfoUsr[AoDevId].bDevEnable == 1)
    {
        DBG_ERR(3164, "Dev%d has been already enbale device!!!\n", AoDevId);
        s32Ret = MI_AO_ERR_NOT_PERM;
        goto out;
    }
    if (pstAttr->eSamplerate != E_MI_AUDIO_SAMPLE_RATE_8000 && pstAttr->eSamplerate != E_MI_AUDIO_SAMPLE_RATE_11025 && pstAttr->eSamplerate != E_MI_AUDIO_SAMPLE_RATE_12000 && pstAttr->eSamplerate != E_MI_AUDIO_SAMPLE_RATE_16000 && pstAttr->eSamplerate != E_MI_AUDIO_SAMPLE_RATE_22050 && pstAttr->eSamplerate != E_MI_AUDIO_SAMPLE_RATE_24000 && pstAttr->eSamplerate != E_MI_AUDIO_SAMPLE_RATE_32000 && pstAttr->eSamplerate != E_MI_AUDIO_SAMPLE_RATE_44100 && pstAttr->eSamplerate != E_MI_AUDIO_SAMPLE_RATE_48000 && pstAttr->eSamplerate != E_MI_AUDIO_SAMPLE_RATE_96000)
    {
        DBG_ERR(3181, "Invalid sample rate!!!\n");
        s32Ret = MI_AO_ERR_ILLEGAL_PARAM;
        goto out;
    }
    if (pstAttr->eSamplerate == E_MI_AUDIO_SAMPLE_RATE_96000)
    {
        DBG_ERR(3188, "This chip not support 96K sample rate!!!\n");
        s32Ret = MI_AO_ERR_ILLEGAL_PARAM;
        goto out;
    }
    if (pstAttr->eBitwidth != E_MI_AUDIO_BIT_WIDTH_16)
    {
        DBG_ERR(3195, "Invalid bit width!!!\n");
        s32Ret = MI_AO_ERR_ILLEGAL_PARAM;
        goto out;
    }
    if (pstAttr->u32PtNumPerFrm == 0 || pstAttr->u32PtNumPerFrm > pstAttr->eSamplerate)
    {
        DBG_ERR(3202, "Invalid PtNum!!!\n");
        s32Ret = MI_AO_ERR_ILLEGAL_PARAM;
        goto out;
    }
    if (AoDevId == 1 && pstAttr->eWorkmode != E_MI_AUDIO_MODE_I2S_MASTER && pstAttr->eWorkmode != E_MI_AUDIO_MODE_I2S_SLAVE && pstAttr->eWorkmode != E_MI_AUDIO_MODE_TDM_MASTER && pstAttr->eWorkmode != E_MI_AUDIO_MODE_TDM_SLAVE)
    {
        DBG_ERR(3214, "Invalid I2S Mode!!!\n");
        s32Ret = MI_AO_ERR_ILLEGAL_PARAM;
        goto out;
    }
    memset(&stSetPubAttr, 0, sizeof(MI_AO_SetPubAttr_t));
    stSetPubAttr.AoDevId = AoDevId;
    memcpy(&stSetPubAttr.stPubAttr, pstAttr, sizeof(MI_AUDIO_Attr_t));
    s32Ret = MI_SYSCALL(MI_AO_SET_PUB_ATTR, &stSetPubAttr);
    if (s32Ret == MI_SUCCESS)
    {
        memcpy(&_gastAoDevInfoUsr[AoDevId].stDevAttr, pstAttr, sizeof(MI_AUDIO_Attr_t));
        _gastAoDevInfoUsr[AoDevId].bDevAttrSet = 1;
    }
    else
    {
        DBG_ERR(3233, "Dev%d failed to set pub attr!!! error number:0x%x!!!\n", AoDevId, s32Ret);
    }
out:
    AO_DEV_UNLOCK(3236, AoDevId);
    return s32Ret;
}

MI_S32 MI_AO_GetPubAttr(MI_AUDIO_DEV AoDevId, MI_AUDIO_Attr_t *pstAttr)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_AO_GetPubAttr_t stGetPubAttr;

    MI_ASSERT_FAIL("ao_api.c", 3247, (AoDevId >= 0));
    MI_ASSERT_FAIL("ao_api.c", 3247, (AoDevId < _MI_AO_GetDevNumOfChip()));
    MI_ASSERT_FAIL("ao_api.c", 3248, (0 != pstAttr));
    AO_DEV_LOCK(3250, AoDevId);
    memset(&stGetPubAttr, 0, sizeof(MI_AO_GetPubAttr_t));
    stGetPubAttr.AoDevId = AoDevId;
    s32Ret = MI_SYSCALL(MI_AO_GET_PUB_ATTR, &stGetPubAttr);
    if (s32Ret == MI_SUCCESS)
    {
        memcpy(pstAttr, &stGetPubAttr.stPubAttr, sizeof(MI_AUDIO_Attr_t));
    }
    else DBG_ERR(3262, "Dev%d failed to get pub attr!!! error number:0x%x!!!\n", AoDevId, s32Ret);
    AO_DEV_UNLOCK(3265, AoDevId);
    return s32Ret;
}

MI_S32 MI_AO_Enable(MI_AUDIO_DEV AoDevId)
{
    MI_S32 s32Ret = MI_SUCCESS;

    MI_ASSERT_FAIL("ao_api.c", 3274, (AoDevId >= 0));
    MI_ASSERT_FAIL("ao_api.c", 3274, (AoDevId < _MI_AO_GetDevNumOfChip()));
    AO_DEV_LOCK(3276, AoDevId);
    if (_gastAoDevInfoUsr[AoDevId].bDevAttrSet != 1)
    {
        DBG_ERR(3280, "Dev%d has not be set pub attribute.\n", AoDevId);
        s32Ret = MI_AO_ERR_NOT_CONFIG;
        goto out;
    }
    if (_gastAoDevInfoUsr[AoDevId].bDevEnable == 1)
    {
        s32Ret = 0;
        goto out;
    }
    s32Ret = MI_SYSCALL(MI_AO_ENABLE, &AoDevId);
    if (s32Ret == MI_SUCCESS)
    {
        _MI_AO_OpenVqeLib(AoDevId);
        _MI_AO_OpenSrcLib(AoDevId);
        _MI_AO_OpenG711Lib(AoDevId);
        _MI_AO_OpenG726Lib(AoDevId);
        _gastAoDevInfoUsr[AoDevId].bDevEnable = 1;
    }
    else
    {
        DBG_ERR(3309, "Dev%d failed to enable!!! error number:0x%x!!!\n", AoDevId, s32Ret);
    }
out:
    AO_DEV_UNLOCK(3312, AoDevId);
    return s32Ret;
}

MI_S32 MI_AO_Disable(MI_AUDIO_DEV AoDevId)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_U32 u32ChnIdx;

    MI_ASSERT_FAIL("ao_api.c", 3333, (AoDevId >= 0));
    MI_ASSERT_FAIL("ao_api.c", 3333, (AoDevId < _MI_AO_GetDevNumOfChip()));
    AO_DEV_LOCK(3335, AoDevId);
    if (_gastAoDevInfoUsr[AoDevId].bDevEnable == 0)
    {
        s32Ret = 0;
    }
    else
    {
        for (u32ChnIdx = 0; u32ChnIdx <= 1; u32ChnIdx++)
        {
            if (_gastAoDevInfoUsr[AoDevId].astChanInfo[u32ChnIdx].bChanEnable == 1)
            {
                DBG_ERR(3348, "Dev%d Chn%d is enable.\n", AoDevId, u32ChnIdx);
                s32Ret = MI_AO_ERR_BUSY;
                goto out;
            }
        }
        s32Ret = MI_SYSCALL(MI_AO_DISABLE, &AoDevId);
        if (s32Ret == MI_SUCCESS)
        {
            _MI_AO_CloseVqeLib(AoDevId);
            _MI_AO_CloseSrcLib(AoDevId);
            _MI_AO_CloseG711Lib(AoDevId);
            _MI_AO_CloseG726Lib(AoDevId);
            _gastAoDevInfoUsr[AoDevId].bDevEnable = 0;
        }
    }
out:
    AO_DEV_UNLOCK(3370, AoDevId);
    return s32Ret;
}

MI_S32 MI_AO_EnableChn(MI_AUDIO_DEV AoDevId, MI_AO_CHN AoChn)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_S32 s32Err = 0;
    MI_AO_EnableChn_t stEnableChn;
    MI_AO_DisableChn_t stDisableChn;
    MI_BOOL bInitSuccess = 1;
    CamOsTimespec_t cts;

    MI_ASSERT_FAIL("ao_api.c", 3388, (AoDevId >= 0));
    MI_ASSERT_FAIL("ao_api.c", 3388, (AoDevId < _MI_AO_GetDevNumOfChip()));
    MI_ASSERT_FAIL("ao_api.c", 3389, (AoChn >= 0));
    MI_ASSERT_FAIL("ao_api.c", 3389, (AoChn < (2)));
    AO_CHN_LOCK(3391, AoDevId, AoChn);
    if (_gastAoDevInfoUsr[AoDevId].bDevEnable != 1)
    {
        DBG_ERR(3395, "Dev%d has not been enabled.\n", AoDevId);
        s32Ret = MI_AO_ERR_NOT_ENABLED;
    }
    else if (_gastAoDevInfoUsr[AoDevId].astChanInfo[AoChn].bChanEnable == 1)
    {
        s32Ret = 0;
    }
    else
    {
        memset(&stEnableChn, 0, sizeof(MI_AO_EnableChn_t));
        stEnableChn.AoDevId = AoDevId;
        stEnableChn.AoChn = AoChn;
        s32Ret = MI_SYSCALL(MI_AO_ENABLE_CHN, &stEnableChn);
        if (s32Ret == MI_SUCCESS)
        {
            s32Ret = _MI_AO_QueueInit(&_gastAoDevInfoUsr[AoDevId].astChanInfo[AoChn].stChnOutputQueue, 51200);
            _gastAoDevInfoUsr[AoDevId].astChanInfo[AoChn].pu8InputBuff = CamOsMemAlloc(51200);
            _gastAoDevInfoUsr[AoDevId].astChanInfo[AoChn].pu8OutputBuff = CamOsMemAlloc(51200);
            if (_gastAoDevInfoUsr[AoDevId].astChanInfo[AoChn].pu8InputBuff == NULL || _gastAoDevInfoUsr[AoDevId].astChanInfo[AoChn].pu8OutputBuff == NULL || s32Ret != MI_SUCCESS)
            {
                bInitSuccess = 0;
                s32Ret = MI_AO_ERR_NOMEM;
            }
            if (bInitSuccess == 0)
            {
                _MI_AO_QueueDeinit(&_gastAoDevInfoUsr[AoDevId].astChanInfo[AoChn].stChnOutputQueue);
                if (_gastAoDevInfoUsr[AoDevId].astChanInfo[AoChn].pu8InputBuff != NULL)
                {
                    CamOsMemRelease(_gastAoDevInfoUsr[AoDevId].astChanInfo[AoChn].pu8InputBuff);
                    _gastAoDevInfoUsr[AoDevId].astChanInfo[AoChn].pu8InputBuff = NULL;
                }
                if (_gastAoDevInfoUsr[AoDevId].astChanInfo[AoChn].pu8OutputBuff != NULL)
                {
                    CamOsMemRelease(_gastAoDevInfoUsr[AoDevId].astChanInfo[AoChn].pu8OutputBuff);
                    _gastAoDevInfoUsr[AoDevId].astChanInfo[AoChn].pu8OutputBuff = NULL;
                }
                DBG_ERR(3478, "Enable chn fail!!!\n");
                goto out;
            }
            CamOsGetTimeOfDay((CamOsTimespec_t *)&cts.nSec);
            _gastAoDevInfoUsr[AoDevId].astChanInfo[AoChn].u64StartTime = cts.nSec;
            _MI_AO_OpenDumpFile(AoDevId, MI_AO_DUMP_USER);
            _MI_AO_OpenDumpFile(AoDevId, MI_AO_DUMP_DST);
            _gastAoDevInfoUsr[AoDevId].astChanInfo[AoChn].stAoSendDataInfo.AoDevId = AoDevId;
            _gastAoDevInfoUsr[AoDevId].astChanInfo[AoChn].stAoSendDataInfo.AoChn = AoChn;
            _gastAoDevInfoUsr[AoDevId].astChanInfo[AoChn].u64GetTotalSize = 0;
            _gastAoDevInfoUsr[AoDevId].astChanInfo[AoChn].bChanEnable = 1;
            _gastAoDevInfoUsr[AoDevId].astChanInfo[AoChn].s32ChnId = AoChn;
            _gastAoDevInfoUsr[AoDevId].astChanInfo[AoChn].bPortEnable = 1;
        }
        else DBG_ERR(3497, "Dev%d Chn%d failed to enable channel!!! error number:0x%x!!!\n", AoDevId, AoChn, s32Ret);
    }
out:
    if (bInitSuccess == 0)
    {
        memset(&stDisableChn, 0, sizeof(MI_AO_DisableChn_t));
        stDisableChn.AoDevId = AoDevId;
        stDisableChn.AoChn = AoChn;
        s32Err = MI_SYSCALL(MI_AO_DISABLE_CHN, &stDisableChn);
        if (s32Err != 0)
        {
            DBG_ERR(3510, "Dev%d Chn%d failed to disable channel in impl!!! error number:0x%x!!!\n", AoDevId, AoChn, s32Err);
        }
    }
    AO_CHN_UNLOCK(3513, AoDevId, AoChn);
    return s32Ret;
}

MI_S32 MI_AO_DisableChn(MI_AUDIO_DEV AoDevId, MI_AO_CHN AoChn)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_AO_DisableChn_t stDisableChn;

    MI_ASSERT_FAIL("ao_api.c", 3523, (AoDevId >= 0));
    MI_ASSERT_FAIL("ao_api.c", 3523, (AoDevId < _MI_AO_GetDevNumOfChip()));
    MI_ASSERT_FAIL("ao_api.c", 3524, (AoChn >= 0));
    MI_ASSERT_FAIL("ao_api.c", 3524, (AoChn < (2)));
    AO_CHN_LOCK(3526, AoDevId, AoChn);
    if (_gastAoDevInfoUsr[AoDevId].bDevEnable != 1)
    {
        DBG_ERR(3530, "Dev%d has not been enabled.\n", AoDevId);
        s32Ret = MI_AO_ERR_NOT_ENABLED;
        goto out;
    }
    if (_gastAoDevInfoUsr[AoDevId].astChanInfo[AoChn].bChanEnable == 0)
    {
        s32Ret = 0;
        goto out;
    }
    memset(&stDisableChn, 0, sizeof(MI_AO_DisableChn_t));
    stDisableChn.AoDevId = AoDevId;
    stDisableChn.AoChn = AoChn;
    s32Ret = MI_SYSCALL(MI_AO_DISABLE_CHN, &stDisableChn);
    if (s32Ret == MI_SUCCESS)
    {
        _MI_AO_QueueDeinit(&_gastAoDevInfoUsr[AoDevId].astChanInfo[AoChn].stChnOutputQueue);
        if (_gastAoDevInfoUsr[AoDevId].astChanInfo[AoChn].pu8InputBuff != NULL)
        {
            CamOsMemRelease(_gastAoDevInfoUsr[AoDevId].astChanInfo[AoChn].pu8InputBuff);
            _gastAoDevInfoUsr[AoDevId].astChanInfo[AoChn].pu8InputBuff = NULL;
        }
        if (_gastAoDevInfoUsr[AoDevId].astChanInfo[AoChn].pu8OutputBuff != NULL)
        {
            CamOsMemRelease(_gastAoDevInfoUsr[AoDevId].astChanInfo[AoChn].pu8OutputBuff);
            _gastAoDevInfoUsr[AoDevId].astChanInfo[AoChn].pu8OutputBuff = NULL;
        }
        _MI_AO_CloseDumpFile(AoDevId, MI_AO_DUMP_USER);
        _MI_AO_CloseDumpFile(AoDevId, MI_AO_DUMP_DST);
        _gastAoDevInfoUsr[AoDevId].astChanInfo[AoChn].bChanEnable = 0;
        _gastAoDevInfoUsr[AoDevId].astChanInfo[AoChn].bPortEnable = 0;
    }
    else
    {
        DBG_ERR(3586, "Dev%d Chn%d failed to disable channel!!! error number:0x%x!!!\n", AoDevId, AoChn, s32Ret);
    }
out:
    AO_CHN_UNLOCK(3589, AoDevId, AoChn);
    return s32Ret;
}

MI_S32 MI_AO_SendFrame(MI_AUDIO_DEV AoDevId, MI_AO_CHN AoChn, MI_AUDIO_Frame_t *pstData, MI_S32 s32MilliSec)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_U32 u32LenPerChanl;
    _MI_AO_QueueInfo_t *pstChnOutputQueue = NULL;
    MI_AO_AdecConfig_t *pstAoAdecInfo = NULL;
    _MI_AO_QueueInfo_t *pstAdecInputQueue = NULL;
    _MI_AO_QueueInfo_t *pstSrcInputQueue = NULL;
    _MI_AO_QueueInfo_t *pstVqeInputQueue = NULL;
    MI_BOOL bResampleEnable = 0;
    MI_BOOL bAdecEnable = 0;
    MI_BOOL bVqeEnable = 0;
    MI_BOOL bNoBuff = 0;
    MI_U32 u32EstimatedTotalDataSize = 0;
    MI_U32 u32EstimatedChnQueueSize = 0;
    MI_U32 u32EstimatedAdecQueueSize = 0;
    MI_U32 u32EstimatedSrcQueueSize = 0;
    MI_U32 u32EstimatedVqeQueueSize = 0;
    MI_U32 u32AdecUnit;
    MI_U32 u32SrcUnit;
    MI_S32 s32GetSize;
    MI_S32 s32BitwidthByte;
    MI_U16 u16ChanlNum;
    MI_BOOL bHaveEnoughSize = 0;
    MI_AO_ChnState_t stStatus;
    MI_S32 s32CheckTimes = 0;
    MI_BOOL bBlockEndless;

    MI_ASSERT_FAIL("ao_api.c", 3632, (AoDevId >= 0));
    MI_ASSERT_FAIL("ao_api.c", 3632, (AoDevId < _MI_AO_GetDevNumOfChip()));
    MI_ASSERT_FAIL("ao_api.c", 3633, (AoChn >= 0));
    MI_ASSERT_FAIL("ao_api.c", 3633, (AoChn < (2)));
    MI_ASSERT_FAIL("ao_api.c", 3634, (0 != pstData));
    AO_CHN_LOCK(3636, AoDevId, AoChn);
    if (_gastAoDevInfoUsr[AoDevId].bDevEnable != 1)
    {
        s32Ret = MI_AO_ERR_NOT_ENABLED;
        DBG_ERR(3642, "Dev is disable!!!\n");
        goto out;
    }
    if (_gastAoDevInfoUsr[AoDevId].astChanInfo[AoChn].bChanEnable != 1)
    {
        s32Ret = MI_AO_ERR_NOT_ENABLED;
        DBG_ERR(3649, "Chn is disable!!!\n");
        goto out;
    }
    if (pstData->u32Len == 0 || pstData->u32Len > 51200)
    {
        DBG_ERR(3656, "pstData->u32Len is error, pstData->u32Len[%d], range(0,%d].\n", pstData->u32Len, 51200);
        s32Ret = MI_AO_ERR_ILLEGAL_PARAM;
        goto out;
    }
    if (s32MilliSec < 0 && s32MilliSec != -1)
    {
        DBG_ERR(3663, "The timeout param is illegal!!!!\n");
        s32Ret = MI_AO_ERR_ILLEGAL_PARAM;
        goto out;
    }
    u32LenPerChanl = pstData->u32Len;
    pstData->eBitwidth = _gastAoDevInfoUsr[AoDevId].stDevAttr.eBitwidth;
    pstData->eSoundmode = _gastAoDevInfoUsr[AoDevId].stDevAttr.eSoundmode;
    bResampleEnable = _gastAoDevInfoUsr[AoDevId].astChanInfo[AoChn].bResampleEnable;
    bAdecEnable = _gastAoDevInfoUsr[AoDevId].astChanInfo[AoChn].bAdecEnable;
    bVqeEnable = _gastAoDevInfoUsr[AoDevId].astChanInfo[AoChn].bVqeEnable;
    pstAdecInputQueue = &_gastAoDevInfoUsr[AoDevId].astChanInfo[AoChn].stAdecInputQueue;
    pstSrcInputQueue = &_gastAoDevInfoUsr[AoDevId].astChanInfo[AoChn].stSrcInputQueue;
    pstVqeInputQueue = &_gastAoDevInfoUsr[AoDevId].astChanInfo[AoChn].stVqeInputQueue;
    pstAoAdecInfo = &_gastAoDevInfoUsr[AoDevId].astChanInfo[AoChn].stAoAdecConfig;
    pstChnOutputQueue = &_gastAoDevInfoUsr[AoDevId].astChanInfo[AoChn].stChnOutputQueue;
    if (s32MilliSec == -1)
    {
        bBlockEndless = 1;
    }
    else
    {
        if (s32MilliSec < 0)
        {
            DBG_ERR(3691, "The timeour param is illegal!!!\n");
            s32Ret = MI_AO_ERR_ILLEGAL_PARAM;
            goto out;
        }
        if (s32MilliSec <= 19)
        {
            bBlockEndless = 0;
            s32CheckTimes = 1;
        }
        else
        {
            s32CheckTimes = s32MilliSec / 20;
            bBlockEndless = 0;
        }
    }
    u16ChanlNum = _gastAoDevInfoUsr[AoDevId].stDevAttr.u32ChnCnt;
    u32EstimatedTotalDataSize = u32LenPerChanl;
    if (bAdecEnable != 0)
    {
        u32EstimatedAdecQueueSize = pstAdecInputQueue->s32Size + u32EstimatedTotalDataSize;
        if (pstAdecInputQueue->s32Max < u32EstimatedAdecQueueSize)
        {
            bNoBuff = 1;
            u32EstimatedAdecQueueSize = pstAdecInputQueue->s32Size;
        }
        if (_gastAoDevInfoUsr[AoDevId].astChanInfo[AoChn].stAoAdecConfig.eAdecType == E_MI_AUDIO_ADEC_TYPE_G711A || _gastAoDevInfoUsr[AoDevId].astChanInfo[AoChn].stAoAdecConfig.eAdecType == E_MI_AUDIO_ADEC_TYPE_G711U)
        {
            if (u32EstimatedAdecQueueSize >= 25600)
            {
                u32EstimatedTotalDataSize = 51200;
            }
            else
            {
                u32EstimatedTotalDataSize = u32EstimatedAdecQueueSize * 2;
            }
        }
        else if (_gastAoDevInfoUsr[AoDevId].astChanInfo[AoChn].stAoAdecConfig.eAdecType == E_MI_AUDIO_ADEC_TYPE_G726)
        {
            u32AdecUnit = u32EstimatedAdecQueueSize;
            if (u32AdecUnit <= 59)
            {
                u32EstimatedTotalDataSize = 0;
            }
            else
            {
                if (u32AdecUnit > 1200)
                {
                    u32AdecUnit = 1200;
                }
                else
                {
                    u32AdecUnit -= (u32AdecUnit % 60);
                }
                if (_gastAoDevInfoUsr[AoDevId].astChanInfo[AoChn].stAoAdecConfig.stAdecG726Cfg.eG726Mode == E_MI_AUDIO_G726_MODE_16)
                {
                    u32EstimatedTotalDataSize = (u32AdecUnit >> 1) * 16;
                }
                else if (_gastAoDevInfoUsr[AoDevId].astChanInfo[AoChn].stAoAdecConfig.stAdecG726Cfg.eG726Mode == E_MI_AUDIO_G726_MODE_24)
                {
                    u32EstimatedTotalDataSize = (u32AdecUnit / 3) * 16;
                }
                else if (_gastAoDevInfoUsr[AoDevId].astChanInfo[AoChn].stAoAdecConfig.stAdecG726Cfg.eG726Mode == E_MI_AUDIO_G726_MODE_32)
                {
                    u32EstimatedTotalDataSize = (u32AdecUnit >> 2) * 16;
                }
                else if (_gastAoDevInfoUsr[AoDevId].astChanInfo[AoChn].stAoAdecConfig.stAdecG726Cfg.eG726Mode == E_MI_AUDIO_G726_MODE_40)
                {
                    u32EstimatedTotalDataSize = (u32AdecUnit / 5) * 16;
                }
            }
        }
    }
    if (bResampleEnable != 0)
    {
        u32EstimatedSrcQueueSize = pstSrcInputQueue->s32Size + u32EstimatedTotalDataSize;
        if (pstSrcInputQueue->s32Max < u32EstimatedSrcQueueSize)
        {
            bNoBuff = 1;
            u32EstimatedSrcQueueSize = pstSrcInputQueue->s32Size;
        }
        u32SrcUnit = 256;
        switch (pstData->eBitwidth)
        {
            case E_MI_AUDIO_BIT_WIDTH_16:
                s32BitwidthByte = 2;
                break;
            case E_MI_AUDIO_BIT_WIDTH_24:
                s32BitwidthByte = 4;
                break;
            default:
                s32BitwidthByte = 0;
                DBG_ERR(3785, "BitWidth is illegal = %u.\n", pstData->eBitwidth);
                break;
        }
        u16ChanlNum = _gastAoDevInfoUsr[AoDevId].stDevAttr.u32ChnCnt;
        s32GetSize = (s32BitwidthByte * u32SrcUnit) * u16ChanlNum;
        if (s32GetSize <= u32EstimatedSrcQueueSize)
        {
            u32EstimatedTotalDataSize = (((((u32EstimatedSrcQueueSize / s32GetSize) * s32BitwidthByte) * u16ChanlNum) * u32SrcUnit) * _gastAoDevInfoUsr[AoDevId].stDevAttr.eSamplerate) / _gastAoDevInfoUsr[AoDevId].astChanInfo[AoChn].eInResampleRate;
        }
        else
        {
            u32EstimatedTotalDataSize = 0;
        }
    }
    if (bVqeEnable != 0)
    {
        u32EstimatedVqeQueueSize = pstVqeInputQueue->s32Size + u32EstimatedTotalDataSize;
        if (pstVqeInputQueue->s32Max < u32EstimatedVqeQueueSize)
        {
            bNoBuff = 1;
            u32EstimatedVqeQueueSize = pstVqeInputQueue->s32Size;
        }
        switch (pstData->eBitwidth)
        {
            case E_MI_AUDIO_BIT_WIDTH_16:
                s32BitwidthByte = 2;
                break;
            case E_MI_AUDIO_BIT_WIDTH_24:
                s32BitwidthByte = 4;
                break;
            default:
                s32BitwidthByte = 0;
                DBG_ERR(3809, "BitWidth is illegal = %u.\n", pstData->eBitwidth);
                break;
        }
        u16ChanlNum = _gastAoDevInfoUsr[AoDevId].stDevAttr.u32ChnCnt;
        s32GetSize = 128 * s32BitwidthByte * u16ChanlNum;
        u32EstimatedTotalDataSize = (u32EstimatedVqeQueueSize / s32GetSize) * s32GetSize;
    }
    u32EstimatedChnQueueSize = pstChnOutputQueue->s32Size + u32EstimatedTotalDataSize;
    if (pstChnOutputQueue->s32Max < u32EstimatedChnQueueSize)
    {
        bNoBuff = 1;
        u32EstimatedChnQueueSize = pstChnOutputQueue->s32Size;
    }
    u32EstimatedTotalDataSize = u32EstimatedChnQueueSize;
    while (bBlockEndless != 0 || s32CheckTimes-- >= 0)
    {
        s32Ret = MI_AO_QueryChnStat(AoDevId, AoChn, &stStatus);
        if (s32Ret != MI_SUCCESS)
        {
            goto out;
        }
        if (u16ChanlNum == 1)
        {
            if (((u32EstimatedTotalDataSize + 64) * 2) >= stStatus.u32ChnTotalNum)
            {
                DBG_ERR(3844, "Need size[%d] > total Dma buffer size[%d].\n", (u32EstimatedTotalDataSize + 64) * 2, stStatus.u32ChnTotalNum);
                s32Ret = MI_AO_ERR_NOBUF;
                goto out;
            }
            if (((u32EstimatedTotalDataSize + 64) * 2) >= stStatus.u32ChnFreeNum)
            {
                bHaveEnoughSize = 0;
                if (s32CheckTimes >= 0)
                {
                    _MI_AO_mSleep(20);
                }
                continue;
            }
            bHaveEnoughSize = 1;
            break;
        }
        if ((u32EstimatedTotalDataSize + 128) >= stStatus.u32ChnTotalNum)
        {
            DBG_ERR(3868, "Need size[%d] > total Dma buffer size[%d].\n", u32EstimatedTotalDataSize + 128, stStatus.u32ChnTotalNum);
            s32Ret = MI_AO_ERR_NOBUF;
            goto out;
        }
        if ((u32EstimatedTotalDataSize + 128) >= stStatus.u32ChnFreeNum)
        {
            bHaveEnoughSize = 0;
            if (s32CheckTimes >= 0)
            {
                _MI_AO_mSleep(20);
            }
        }
        else
        {
            bHaveEnoughSize = 1;
            break;
        }
    }
    if (bHaveEnoughSize == 0)
    {
        s32Ret = MI_AO_ERR_NOBUF;
        goto out;
    }
    if (_gastUserData != NULL)
    {
        fwrite(pstData->apVirAddr[0], u32LenPerChanl, 1, _gastUserData);
    }
    if (bAdecEnable != 0)
    {
        s32Ret = _MI_AO_QueueInsert(pstAdecInputQueue, pstData->apVirAddr[0], u32LenPerChanl);
        if (s32Ret == MI_AO_ERR_NOBUF)
        {
            bNoBuff = 1;
        }
    }
    else if (bResampleEnable != 0)
    {
        s32Ret = _MI_AO_QueueInsert(pstSrcInputQueue, pstData->apVirAddr[0], u32LenPerChanl);
        if (s32Ret == MI_AO_ERR_NOBUF)
        {
            bNoBuff = 1;
        }
    }
    else if (bVqeEnable != 0)
    {
        s32Ret = _MI_AO_QueueInsert(pstVqeInputQueue, pstData->apVirAddr[0], u32LenPerChanl);
        if (s32Ret == MI_AO_ERR_NOBUF)
        {
            bNoBuff = 1;
        }
    }
    else
    {
        s32Ret = _MI_AO_QueueInsert(pstChnOutputQueue, pstData->apVirAddr[0], u32LenPerChanl);
        if (s32Ret == MI_AO_ERR_NOBUF)
        {
            bNoBuff = 1;
        }
    }
    if (bAdecEnable != 0 && bResampleEnable != 0)
    {
        s32Ret = _MI_AO_DoAdec(AoDevId, AoChn, pstAdecInputQueue, pstSrcInputQueue, pstAoAdecInfo);
        if (s32Ret != MI_SUCCESS)
        {
            DBG_WRN(3969, "_MI_AO_DoAdec failed\n");
            goto out;
        }
    }
    else if (bAdecEnable != 0 && bVqeEnable != 0)
    {
        s32Ret = _MI_AO_DoAdec(AoDevId, AoChn, pstAdecInputQueue, pstVqeInputQueue, pstAoAdecInfo);
        if (s32Ret != MI_SUCCESS)
        {
            DBG_WRN(3978, "_MI_AO_DoAdec failed\n");
            goto out;
        }
    }
    else if (bAdecEnable != 0)
    {
        s32Ret = _MI_AO_DoAdec(AoDevId, AoChn, pstAdecInputQueue, pstChnOutputQueue, pstAoAdecInfo);
        if (s32Ret != MI_SUCCESS)
        {
            DBG_WRN(3987, "_MI_AO_DoAdec failed\n");
            goto out;
        }
    }
    if (bResampleEnable != 0 && bVqeEnable != 0)
    {
        s32Ret = _MI_AO_DoSrc(AoDevId, AoChn, pstData, pstSrcInputQueue, pstVqeInputQueue);
        if (s32Ret != MI_SUCCESS)
        {
            DBG_WRN(3997, "_MI_AO_DoSrc failed\n");
            goto out;
        }
    }
    else if (bResampleEnable != 0)
    {
        s32Ret = _MI_AO_DoSrc(AoDevId, AoChn, pstData, pstSrcInputQueue, pstChnOutputQueue);
        if (s32Ret != MI_SUCCESS)
        {
            DBG_WRN(4006, "_MI_AO_DoSrc failed\n");
            goto out;
        }
    }
    if (bVqeEnable != 0)
    {
        s32Ret = _MI_AO_DoVqe(AoDevId, AoChn, pstData, pstVqeInputQueue, pstChnOutputQueue);
        if (s32Ret != MI_SUCCESS)
        {
            DBG_WRN(4016, "_MI_AO_DoVqe failed\n");
            goto out;
        }
    }
    s32Ret = _MI_AO_SendToChnInputPort(AoDevId, AoChn, pstChnOutputQueue, pstData, 0, 1);
    if (s32Ret != MI_SUCCESS)
    {
        goto out;
    }
    if (bNoBuff != 0)
    {
        s32Ret = MI_AO_ERR_NOBUF;
    }
out:
    AO_CHN_UNLOCK(4037, AoDevId, AoChn);
    return s32Ret;
}

MI_S32 MI_AO_PauseChn(MI_AUDIO_DEV AoDevId, MI_AO_CHN AoChn)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_AO_PauseChn_t stPauseChn;

    MI_ASSERT_FAIL("ao_api.c", 4051, (AoDevId >= 0));
    MI_ASSERT_FAIL("ao_api.c", 4051, (AoDevId < _MI_AO_GetDevNumOfChip()));
    MI_ASSERT_FAIL("ao_api.c", 4052, (AoChn >= 0));
    MI_ASSERT_FAIL("ao_api.c", 4052, (AoChn < (2)));
    AO_CHN_LOCK(4054, AoDevId, AoChn);
    if (_gastAoDevInfoUsr[AoDevId].bDevEnable != 1)
    {
        DBG_ERR(4058, "Dev%d has not been enabled.\n", AoDevId);
        s32Ret = MI_AO_ERR_NOT_ENABLED;
    }
    else if (_gastAoDevInfoUsr[AoDevId].astChanInfo[AoChn].bChanEnable != 1)
    {
        DBG_ERR(4065, "Dev%d Chn%d has not been enabled.\n", AoDevId, AoChn);
        s32Ret = MI_AO_ERR_NOT_ENABLED;
    }
    else if (_gastAoDevInfoUsr[AoDevId].astChanInfo[AoChn].bChanPause == 1)
    {
        DBG_ERR(4072, "Dev%d Chn%d has been paused.\n", AoDevId, AoChn);
        s32Ret = MI_AO_ERR_NOT_PERM;
    }
    else
    {
        memset(&stPauseChn, 0, sizeof(MI_AO_PauseChn_t));
        stPauseChn.AoDevId = AoDevId;
        stPauseChn.AoChn = AoChn;
        s32Ret = MI_SYSCALL(MI_AO_PAUSE_CHN, &stPauseChn);
        if (s32Ret != MI_SUCCESS)
        {
            DBG_ERR(4084, "Dev%d Chn%d failed to pause chn!!! error number:0x%x!!!\n", AoDevId, AoChn, s32Ret);
        }
        else
        {
            _gastAoDevInfoUsr[AoDevId].astChanInfo[AoChn].bChanPause = 1;
        }
    }
    AO_CHN_UNLOCK(4091, AoDevId, AoChn);
    return s32Ret;
}

MI_S32 MI_AO_ResumeChn(MI_AUDIO_DEV AoDevId, MI_AO_CHN AoChn)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_AO_ResumeChn_t stResumeChn;

    MI_ASSERT_FAIL("ao_api.c", 4101, (AoDevId >= 0));
    MI_ASSERT_FAIL("ao_api.c", 4101, (AoDevId < _MI_AO_GetDevNumOfChip()));
    MI_ASSERT_FAIL("ao_api.c", 4102, (AoChn >= 0));
    MI_ASSERT_FAIL("ao_api.c", 4102, (AoChn < (2)));
    AO_CHN_LOCK(4104, AoDevId, AoChn);
    if (_gastAoDevInfoUsr[AoDevId].bDevEnable != 1)
    {
        DBG_ERR(4108, "Dev%d has not been enabled.\n", AoDevId);
        s32Ret = MI_AO_ERR_NOT_ENABLED;
    }
    else if (_gastAoDevInfoUsr[AoDevId].astChanInfo[AoChn].bChanEnable != 1)
    {
        DBG_ERR(4115, "Dev%d Chn%d has not been enabled.\n", AoDevId, AoChn);
        s32Ret = MI_AO_ERR_NOT_ENABLED;
    }
    else if (_gastAoDevInfoUsr[AoDevId].astChanInfo[AoChn].bChanPause == 0)
    {
        DBG_ERR(4122, "Dev%d Chn%d has been resumed.\n", AoDevId, AoChn);
        s32Ret = MI_AO_ERR_NOT_PERM;
    }
    else
    {
        memset(&stResumeChn, 0, sizeof(MI_AO_ResumeChn_t));
        stResumeChn.AoDevId = AoDevId;
        stResumeChn.AoChn = AoChn;
        s32Ret = MI_SYSCALL(MI_AO_RESUME_CHN, &stResumeChn);
        if (s32Ret != MI_SUCCESS)
        {
            DBG_ERR(4133, "Dev%d Chn%d failed to resume chn!!! error number:0x%x!!!\n", AoDevId, AoChn, s32Ret);
        }
        else
        {
            _gastAoDevInfoUsr[AoDevId].astChanInfo[AoChn].bChanPause = 0;
        }
    }
    AO_CHN_UNLOCK(4140, AoDevId, AoChn);
    return s32Ret;
}

MI_S32 MI_AO_ClearChnBuf(MI_AUDIO_DEV AoDevId, MI_AO_CHN AoChn)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_AO_ClearChnBuf_t stClearChnBuf;
    _MI_AO_QueueInfo_t *pstAdecInputQueue = NULL;
    _MI_AO_QueueInfo_t *pstChnOutputQueue = NULL;
    _MI_AO_QueueInfo_t *pstSrcInputQueue = NULL;
    _MI_AO_QueueInfo_t *pstVqeInputQueue = NULL;

    MI_ASSERT_FAIL("ao_api.c", 4154, (AoDevId >= 0));
    MI_ASSERT_FAIL("ao_api.c", 4154, (AoDevId < _MI_AO_GetDevNumOfChip()));
    MI_ASSERT_FAIL("ao_api.c", 4155, (AoChn >= 0));
    MI_ASSERT_FAIL("ao_api.c", 4155, (AoChn < (2)));
    AO_CHN_LOCK(4157, AoDevId, AoChn);
    if (_gastAoDevInfoUsr[AoDevId].bDevEnable != 1)
    {
        DBG_ERR(4161, "Dev%d has not been enabled.\n", AoDevId);
        s32Ret = MI_AO_ERR_NOT_ENABLED;
        goto out;
    }
    if (_gastAoDevInfoUsr[AoDevId].astChanInfo[AoChn].bChanEnable != 1)
    {
        DBG_ERR(4168, "Dev%d Chn%d has not been enabled.\n", AoDevId, AoChn);
        s32Ret = MI_AO_ERR_NOT_ENABLED;
        goto out;
    }
    memset(&stClearChnBuf, 0, sizeof(MI_AO_ClearChnBuf_t));
    stClearChnBuf.AoDevId = AoDevId;
    stClearChnBuf.AoChn = AoChn;
    s32Ret = MI_SYSCALL(MI_AO_CLEAR_CHN_BUF, &stClearChnBuf);
    if (s32Ret == MI_SUCCESS)
    {
        pstAdecInputQueue = &_gastAoDevInfoUsr[AoDevId].astChanInfo[AoChn].stAdecInputQueue;
        pstChnOutputQueue = &_gastAoDevInfoUsr[AoDevId].astChanInfo[AoChn].stChnOutputQueue;
        pstSrcInputQueue = &_gastAoDevInfoUsr[AoDevId].astChanInfo[AoChn].stSrcInputQueue;
        pstVqeInputQueue = &_gastAoDevInfoUsr[AoDevId].astChanInfo[AoChn].stVqeInputQueue;
        _MI_AO_QueueClear(pstAdecInputQueue);
        _MI_AO_QueueClear(pstChnOutputQueue);
        _MI_AO_QueueClear(pstSrcInputQueue);
        _MI_AO_QueueClear(pstVqeInputQueue);
    }
    else
    {
        DBG_ERR(4191, "Dev%d Chn%d failed to clear chn buffer!!! error number:0x%x!!!\n", AoDevId, AoChn, s32Ret);
    }
out:
    AO_CHN_UNLOCK(4194, AoDevId, AoChn);
    return s32Ret;
}

MI_S32 MI_AO_QueryChnStat(MI_AUDIO_DEV AoDevId, MI_AO_CHN AoChn, MI_AO_ChnState_t *pstStatus)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_AO_QueryChnStat_t stQueryChnStat;

    MI_ASSERT_FAIL("ao_api.c", 4204, (AoDevId >= 0));
    MI_ASSERT_FAIL("ao_api.c", 4204, (AoDevId < _MI_AO_GetDevNumOfChip()));
    MI_ASSERT_FAIL("ao_api.c", 4205, (AoChn >= 0));
    MI_ASSERT_FAIL("ao_api.c", 4205, (AoChn < (2)));
    MI_ASSERT_FAIL("ao_api.c", 4206, (0 != pstStatus));
    if (_gastAoDevInfoUsr[AoDevId].bDevEnable != 1)
    {
        DBG_ERR(4210, "Dev%d has not been enabled.\n", AoDevId);
        s32Ret = MI_AO_ERR_NOT_ENABLED;
        goto out;
    }
    if (_gastAoDevInfoUsr[AoDevId].astChanInfo[AoChn].bChanEnable != 1)
    {
        DBG_ERR(4217, "Dev%d Chn%d has not been enabled.\n", AoDevId, AoChn);
        s32Ret = MI_AO_ERR_NOT_ENABLED;
        goto out;
    }
    memset(&stQueryChnStat, 0, sizeof(MI_AO_QueryChnStat_t));
    stQueryChnStat.AoDevId = AoDevId;
    stQueryChnStat.AoChn = AoChn;
    s32Ret = MI_SYSCALL(MI_AO_QUERY_CHN_STAT, &stQueryChnStat);
    if (s32Ret == MI_SUCCESS)
    {
        memcpy(pstStatus, &stQueryChnStat.stStatus, sizeof(MI_AO_ChnState_t));
    }
    else
    {
        DBG_ERR(4233, "Dev%d Chn%d failed to get dma buffer info!!! error number:0x%x!!!\n", AoDevId, AoChn, s32Ret);
    }
out:
    return s32Ret;
}

MI_S32 MI_AO_SetVolume(MI_AUDIO_DEV AoDevId, MI_S32 s32VolumeDb)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_AO_SetVolume_t stSetVolume;

    MI_ASSERT_FAIL("ao_api.c", 4252, (AoDevId >= 0));
    MI_ASSERT_FAIL("ao_api.c", 4252, (AoDevId < _MI_AO_GetDevNumOfChip()));
    if (_gastAoDevInfoUsr[AoDevId].bDevEnable != 1)
    {
        DBG_ERR(4270, "Dev%d has not been enabled.\n", AoDevId);
        s32Ret = MI_AO_ERR_NOT_ENABLED;
        goto out;
    }
    if (s32VolumeDb > 30 || s32VolumeDb < -60)
    {
        DBG_ERR(4277, "s32VolumeDb is out of range!!!\n Ao [-60, 30].\n");
        s32Ret = MI_AO_ERR_ILLEGAL_PARAM;
        goto out;
    }
    memset(&stSetVolume, 0, sizeof(MI_AO_SetVolume_t));
    stSetVolume.AoDevId = AoDevId;
    stSetVolume.s32VolumeDb = s32VolumeDb;
    s32Ret = MI_SYSCALL(MI_AO_SET_VOLUME, &stSetVolume);
    if (s32Ret != MI_SUCCESS)
    {
        DBG_ERR(4288, "Dev%d failed to set valume!!! error number:0x%x!!!\n", AoDevId, s32Ret);
    }
out:
    return s32Ret;
}

MI_S32 MI_AO_GetVolume(MI_AUDIO_DEV AoDevId, MI_S32 *ps32VolumeDb)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_AO_GetVolume_t stGetVolume;

    MI_ASSERT_FAIL("ao_api.c", 4301, (AoDevId >= 0));
    MI_ASSERT_FAIL("ao_api.c", 4301, (AoDevId < _MI_AO_GetDevNumOfChip()));
    MI_ASSERT_FAIL("ao_api.c", 4302, (0 != ps32VolumeDb));
    if (_gastAoDevInfoUsr[AoDevId].bDevEnable != 1)
    {
        DBG_ERR(4307, "Dev%d has not been enabled.\n", AoDevId);
        s32Ret = MI_AO_ERR_NOT_ENABLED;
        goto out;
    }
    memset(&stGetVolume, 0, sizeof(MI_AO_GetVolume_t));
    stGetVolume.AoDevId = AoDevId;
    s32Ret = MI_SYSCALL(MI_AO_GET_VOLUME, &stGetVolume);
    if (s32Ret == MI_SUCCESS)
    {
        memcpy(ps32VolumeDb, &stGetVolume.s32VolumeDb, 4);
        goto out;
    }
    else
    {
        DBG_ERR(4322, "Dev%d failed to get valume!!! error number:0x%x!!!\n", AoDevId, s32Ret);
    }
out:
    return s32Ret;
}

MI_S32 MI_AO_SetMute(MI_AUDIO_DEV AoDevId, MI_BOOL bEnable)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_AO_SetMute_t stSetMute;

    MI_ASSERT_FAIL("ao_api.c", 4335, (AoDevId >= 0));
    MI_ASSERT_FAIL("ao_api.c", 4335, (AoDevId < _MI_AO_GetDevNumOfChip()));
    if (_gastAoDevInfoUsr[AoDevId].bDevEnable != 1)
    {
        DBG_ERR(4340, "Dev%d has not been enabled.\n", AoDevId);
        s32Ret = MI_AO_ERR_NOT_ENABLED;
        goto out;
    }
    memset(&stSetMute, 0, sizeof(MI_AO_SetMute_t));
    stSetMute.AoDevId = AoDevId;
    stSetMute.bEnable = bEnable;
    s32Ret = MI_SYSCALL(MI_AO_SET_MUTE, &stSetMute);
    if (s32Ret != MI_SUCCESS)
    {
        DBG_ERR(4352, "Dev%d failed to set mute!!! error number:0x%x!!!\n", AoDevId, s32Ret);
    }
out:
    return s32Ret;
}

MI_S32 MI_AO_GetMute(MI_AUDIO_DEV AoDevId, MI_BOOL *pbEnable)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_AO_GetMute_t stGetMute;

    MI_ASSERT_FAIL("ao_api.c", 4365, (AoDevId >= 0));
    MI_ASSERT_FAIL("ao_api.c", 4365, (AoDevId < _MI_AO_GetDevNumOfChip()));
    MI_ASSERT_FAIL("ao_api.c", 4366, (0 != pbEnable));
    if (_gastAoDevInfoUsr[AoDevId].bDevEnable != 1)
    {
        DBG_ERR(4371, "Dev%d has not been enabled.\n", AoDevId);
        s32Ret = MI_AO_ERR_NOT_ENABLED;
        goto out;
    }
    memset(&stGetMute, 0, sizeof(MI_AO_GetMute_t));
    stGetMute.AoDevId = AoDevId;
    s32Ret = MI_SYSCALL(MI_AO_GET_MUTE, &stGetMute);
    if (s32Ret == MI_SUCCESS)
    {
        *pbEnable = stGetMute.bEnable;
    }
    else
    {
        DBG_ERR(4385, "Dev%d failed to get mute!!! error number:0x%x!!!\n", AoDevId, s32Ret);
    }
out:
    return s32Ret;
}

MI_S32 MI_AO_ClrPubAttr(MI_AUDIO_DEV AoDevId)
{
    MI_S32 s32Ret = MI_SUCCESS;

    MI_ASSERT_FAIL("ao_api.c", 4397, (AoDevId >= 0));
    MI_ASSERT_FAIL("ao_api.c", 4397, (AoDevId < _MI_AO_GetDevNumOfChip()));
    AO_DEV_LOCK(4399, AoDevId);
    if (_gastAoDevInfoUsr[AoDevId].bDevEnable != 0)
    {
        DBG_ERR(4403, "Dev%d has been enable!!!\n", AoDevId);
        s32Ret = MI_AO_ERR_NOT_ENABLED;
        goto out;
    }
    s32Ret = MI_SYSCALL(MI_AO_CLR_PUB_ATTR, &AoDevId);
    if (s32Ret != MI_SUCCESS)
    {
        DBG_ERR(4411, "Dev%d failed to clear pub attr!!! error number:0x%x!!!\n", AoDevId, s32Ret);
    }
out:
    AO_DEV_UNLOCK(4414, AoDevId);
    return s32Ret;
}

MI_S32 MI_AO_GetAoStartPts(MI_AUDIO_DEV AoDevId, MI_U64 *pu64StartPts)
{
    DBG_ERR(4421, "This chip is not supported!!!\n");
    return MI_AO_ERR_NOT_SUPPORT;
}

MI_S32 MI_AO_ReadAoData(MI_AUDIO_DEV AoDevId, MI_U8 *pu8Buff, MI_U32 u32Count)
{
    DBG_ERR(4427, "This chip is not supported!!!\n");
    return MI_AO_ERR_NOT_SUPPORT;
}

MI_S32 MI_AO_LseekAoData(MI_AUDIO_DEV AoDevId, MI_S64 s64Offset, MI_S32 s32Origin)
{
    DBG_ERR(4433, "This chip is not supported!!!\n");
    return MI_AO_ERR_NOT_SUPPORT;
}

MI_S32 MI_AO_SetChnParam(MI_AUDIO_DEV AoDevId, MI_AO_CHN AoChn, MI_AO_ChnParam_t *pstChnParam)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_AO_SetChnParam_t stSetChnParam;
    MI_BOOL bEnableGainSetting = 0;

    MI_ASSERT_FAIL("ao_api.c", 4451, (AoDevId >= 0));
    MI_ASSERT_FAIL("ao_api.c", 4451, (AoDevId < _MI_AO_GetDevNumOfChip()));
    MI_ASSERT_FAIL("ao_api.c", 4452, (AoChn >= 0));
    MI_ASSERT_FAIL("ao_api.c", 4452, (AoChn < (2)));
    if (_gastAoDevInfoUsr[AoDevId].bDevEnable != 1)
    {
        DBG_ERR(4473, "Device is not enable!!!\n");
        s32Ret = MI_AO_ERR_NOT_ENABLED;
        goto out;
    }
    bEnableGainSetting = pstChnParam->stChnGain.bEnableGainSet;
    if (bEnableGainSetting == 1 && (pstChnParam->stChnGain.s16Gain < -60 || pstChnParam->stChnGain.s16Gain > 30))
    {
        DBG_ERR(4484, "Gain only support -60~30dB!!!\n");
        s32Ret = MI_AO_ERR_ILLEGAL_PARAM;
        goto out;
    }
    memset(&stSetChnParam, 0, sizeof(MI_AO_SetChnParam_t));
    stSetChnParam.AoDevId = AoDevId;
    stSetChnParam.AoChn = AoChn;
    memcpy(&stSetChnParam.stChnParam, pstChnParam, sizeof(MI_AO_ChnParam_t));
    s32Ret = MI_SYSCALL(MI_AO_SET_CHN_PARAM, &stSetChnParam);
    if (s32Ret != MI_SUCCESS)
    {
        DBG_ERR(4497, "Dev%d Chn%d failed to set channel paramter!!! error number:0x%x!!!\n", AoDevId, AoChn, s32Ret);
    }
out:
    return s32Ret;
}

MI_S32 MI_AO_GetChnParam(MI_AUDIO_DEV AoDevId, MI_AO_CHN AoChn, MI_AO_ChnParam_t *pstChnParam)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_AO_GetChnParam_t stGetChnParam;

    MI_ASSERT_FAIL("ao_api.c", 4510, (AoDevId >= 0));
    MI_ASSERT_FAIL("ao_api.c", 4510, (AoDevId < _MI_AO_GetDevNumOfChip()));
    MI_ASSERT_FAIL("ao_api.c", 4511, (AoChn >= 0));
    MI_ASSERT_FAIL("ao_api.c", 4511, (AoChn < (2)));
    MI_ASSERT_FAIL("ao_api.c", 4512, (0 != pstChnParam));
    memset(&stGetChnParam, 0, sizeof(MI_AO_GetChnParam_t));
    stGetChnParam.AoDevId = AoDevId;
    stGetChnParam.AoChn = AoChn;
    s32Ret = MI_SYSCALL(MI_AO_GET_CHN_PARAM, &stGetChnParam);
    if (s32Ret == MI_SUCCESS)
    {
        memcpy(pstChnParam, &stGetChnParam.stChnParam, sizeof(MI_AO_ChnParam_t));
    }
    else DBG_ERR(4526, "Dev%d Chn%d failed to get channel paramter!!! error number:0x%x!!!\n", AoDevId, AoChn, s32Ret);
    return s32Ret;
}

MI_S32 MI_AO_SetSrcGain(MI_AUDIO_DEV AoDevId, MI_S32 s32VolumeDb)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_AO_SetSrcGain_t stSetSrcGain;

    MI_ASSERT_FAIL("ao_api.c", 4538, (AoDevId >= 0));
    MI_ASSERT_FAIL("ao_api.c", 4538, (AoDevId < _MI_AO_GetDevNumOfChip()));
    if (_gastAoDevInfoUsr[AoDevId].bDevEnable != 1)
    {
        DBG_ERR(4543, "Dev%d has not been enabled.\n", AoDevId);
        s32Ret = MI_AO_ERR_NOT_ENABLED;
        goto out;
    }
    if (s32VolumeDb > 30 || s32VolumeDb < -60)
    {
        DBG_ERR(4550, "s32VolumeDb is out of range!!!\n Ao [-60, 30].\n");
        s32Ret = MI_AO_ERR_ILLEGAL_PARAM;
        goto out;
    }
    memset(&stSetSrcGain, 0, sizeof(MI_AO_SetSrcGain_t));
    stSetSrcGain.AoDevId = AoDevId;
    stSetSrcGain.s32VolumeDb = s32VolumeDb;
    s32Ret = MI_SYSCALL(MI_AO_SET_SRC_GAIN, &stSetSrcGain);
    if (s32Ret != MI_SUCCESS)
    {
        DBG_ERR(4561, "Dev%d failed to set src gain!!! error number:0x%x!!!\n", AoDevId, s32Ret);
    }
out:
    return s32Ret;
}

MI_S32 MI_AO_Init(void)
{
    return MI_SYSCALL(MI_AO_INIT, NULL);
}

MI_S32 MI_AO_DeInit(void)
{
    return MI_SYSCALL(MI_AO_DE_INIT, NULL);
}

MI_S32 MI_AO_EnableReSmp(MI_AUDIO_DEV AoDevId, MI_AO_CHN AoChn, MI_AUDIO_SampleRate_e eInSampleRate)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_AO_EnableReSmp_t stEnableResmp;
    MI_AO_DisableReSmp_t stDisableResmp;
    MI_BOOL bInitSuccess = 1;
    MI_S32 s32Err = 0;

    MI_ASSERT_FAIL("ao_api.c", 4605, (AoDevId >= 0));
    MI_ASSERT_FAIL("ao_api.c", 4605, (AoDevId < _MI_AO_GetDevNumOfChip()));
    MI_ASSERT_FAIL("ao_api.c", 4606, (AoChn >= 0));
    MI_ASSERT_FAIL("ao_api.c", 4606, (AoChn < (2)));
    MI_ASSERT_FAIL("ao_api.c", 4607, ((eInSampleRate == E_MI_AUDIO_SAMPLE_RATE_8000) || (eInSampleRate == E_MI_AUDIO_SAMPLE_RATE_16000) || (eInSampleRate == E_MI_AUDIO_SAMPLE_RATE_32000) || (eInSampleRate == E_MI_AUDIO_SAMPLE_RATE_48000)));
    AO_CHN_LOCK(4609, AoDevId, AoChn);
    if (_gastAoDevInfoUsr[AoDevId].stDevAttr.eSamplerate != E_MI_AUDIO_SAMPLE_RATE_8000 && _gastAoDevInfoUsr[AoDevId].stDevAttr.eSamplerate != E_MI_AUDIO_SAMPLE_RATE_16000 && _gastAoDevInfoUsr[AoDevId].stDevAttr.eSamplerate != E_MI_AUDIO_SAMPLE_RATE_32000 && _gastAoDevInfoUsr[AoDevId].stDevAttr.eSamplerate != E_MI_AUDIO_SAMPLE_RATE_48000)
    {
        DBG_ERR(4617, "Device Sample Rate is illegal = %u.\n", _gastAoDevInfoUsr[AoDevId].stDevAttr.eSamplerate);
        s32Ret = MI_AO_ERR_ILLEGAL_PARAM;
    }
    else if (_gastAoDevInfoUsr[AoDevId].stDevAttr.eSamplerate == eInSampleRate)
    {
        DBG_ERR(4624, "Don't need to resample!!!\n");
        s32Ret = MI_AO_ERR_ILLEGAL_PARAM;
    }
    else if (_gastAoDevInfoUsr[AoDevId].bDevEnable != 1)
    {
        DBG_ERR(4631, "Dev%d has not been enable!!!\n", AoDevId);
        s32Ret = MI_AO_ERR_NOT_ENABLED;
    }
    else if (_gastAoDevInfoUsr[AoDevId].astChanInfo[AoChn].bChanEnable != 1)
    {
        DBG_ERR(4638, "Dev%d Chn%d has not been enable!!!\n", AoDevId, AoChn);
        s32Ret = MI_AO_ERR_NOT_ENABLED;
    }
    else if (_gastAoDevInfoUsr[AoDevId].astChanInfo[AoChn].bResampleEnable == 1)
    {
        DBG_ERR(4645, "Dev%d Chn%d has been enable resample!!!\n", AoDevId, AoChn);
        s32Ret = MI_AO_ERR_NOT_PERM;
    }
    else
    {
        memset(&stEnableResmp, 0, sizeof(MI_AO_EnableReSmp_t));
        stEnableResmp.AoDevId = AoDevId;
        stEnableResmp.AoChn = AoChn;
        stEnableResmp.eInSampleRate = eInSampleRate;
        s32Ret = MI_SYSCALL(MI_AO_ENABLE_RE_SMP, &stEnableResmp);
        if (s32Ret == MI_SUCCESS)
        {
            s32Ret = _MI_AO_ReSmpInit(AoDevId, AoChn, eInSampleRate);
            if (s32Ret != MI_SUCCESS)
            {
                bInitSuccess = 0;
            }
            else
            {
                s32Ret = _MI_AO_QueueInit(&_gastAoDevInfoUsr[AoDevId].astChanInfo[AoChn].stSrcInputQueue, 51200);
                if (s32Ret != MI_SUCCESS)
                {
                    bInitSuccess = 0;
                }
            }
            if (bInitSuccess == 0)
            {
                if (_gastAoDevInfoUsr[AoDevId].astChanInfo[AoChn].hSrcHandle != NULL)
                {
                    if (_gastAoDevInfoUsr[AoDevId].stSrcLibInfo.IaaSrc_Release == NULL)
                    {
                        DBG_ERR(4686, "IaaSrc_Release function pointer is NULL!!!\n");
                        s32Ret = MI_AO_ERR_NULL_PTR;
                        goto out;
                    }
                    _gastAoDevInfoUsr[AoDevId].stSrcLibInfo.IaaSrc_Release(_gastAoDevInfoUsr[AoDevId].astChanInfo[AoChn].hSrcHandle);
                    _gastAoDevInfoUsr[AoDevId].astChanInfo[AoChn].hSrcHandle = NULL;
                }
                if (_gastAoDevInfoUsr[AoDevId].astChanInfo[AoChn].pSrcWorkingBuf != NULL)
                {
                    CamOsMemRelease(_gastAoDevInfoUsr[AoDevId].astChanInfo[AoChn].pSrcWorkingBuf);
                    _gastAoDevInfoUsr[AoDevId].astChanInfo[AoChn].pSrcWorkingBuf = NULL;
                }
                _MI_AO_QueueDeinit(&_gastAoDevInfoUsr[AoDevId].astChanInfo[AoChn].stSrcInputQueue);
            }
            else
            {
                _gastAoDevInfoUsr[AoDevId].astChanInfo[AoChn].bResampleEnable = 1;
                _gastAoDevInfoUsr[AoDevId].astChanInfo[AoChn].eInResampleRate = eInSampleRate;
                _MI_AO_OpenDumpFile(AoDevId, MI_AO_DUMP_RES);
            }
        }
        else DBG_ERR(4715, "Dev%d Chn%d failed to enable resample!!! error number:0x%x!!!\n", AoDevId, AoChn, s32Ret);
    }
out:
    if (bInitSuccess == 0)
    {
        memset(&stDisableResmp, 0, sizeof(MI_AO_DisableReSmp_t));
        stDisableResmp.AoDevId = AoDevId;
        stDisableResmp.AoChn = AoChn;
        s32Err = MI_SYSCALL(MI_AO_DISABLE_RE_SMP, &stDisableResmp);
        if (s32Err != 0)
        {
            DBG_ERR(4731, "Dev%d Chn%d failed to disable resample!!! error number:0x%x!!!\n", AoDevId, AoChn, s32Err);
        }
    }
    AO_CHN_UNLOCK(4735, AoDevId, AoChn);
    return s32Ret;
}

MI_S32 MI_AO_DisableReSmp(MI_AUDIO_DEV AoDevId, MI_AO_CHN AoChn)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_AO_DisableReSmp_t stDisableResmp;

    MI_ASSERT_FAIL("ao_api.c", 4752, (AoDevId >= 0));
    MI_ASSERT_FAIL("ao_api.c", 4752, (AoDevId < _MI_AO_GetDevNumOfChip()));
    MI_ASSERT_FAIL("ao_api.c", 4753, (AoChn >= 0));
    MI_ASSERT_FAIL("ao_api.c", 4753, (AoChn < (2)));
    AO_CHN_LOCK(4755, AoDevId, AoChn);
    if (_gastAoDevInfoUsr[AoDevId].bDevEnable != 1)
    {
        DBG_ERR(4759, "Dev%d has not been enabled.\n", AoDevId);
        s32Ret = MI_AO_ERR_NOT_ENABLED;
    }
    else if (_gastAoDevInfoUsr[AoDevId].astChanInfo[AoChn].bChanEnable != 1)
    {
        DBG_ERR(4766, "Dev%d Chn%d has not been enabled.\n", AoDevId, AoChn);
        s32Ret = MI_AO_ERR_NOT_ENABLED;
    }
    else if (_gastAoDevInfoUsr[AoDevId].astChanInfo[AoChn].bResampleEnable == 0)
    {
        s32Ret = 0;
    }
    else
    {
        memset(&stDisableResmp, 0, sizeof(MI_AO_DisableReSmp_t));
        stDisableResmp.AoDevId = AoDevId;
        stDisableResmp.AoChn = AoChn;
        s32Ret = MI_SYSCALL(MI_AO_DISABLE_RE_SMP, &stDisableResmp);
        if (s32Ret == MI_SUCCESS)
        {
            _MI_AO_QueueDeinit(&_gastAoDevInfoUsr[AoDevId].astChanInfo[AoChn].stSrcInputQueue);
            if (_gastAoDevInfoUsr[AoDevId].astChanInfo[AoChn].hSrcHandle != NULL)
            {
                if (_gastAoDevInfoUsr[AoDevId].stSrcLibInfo.IaaSrc_Release == NULL)
                {
                    DBG_ERR(4791, "IaaSrc_Release function pointer is NULL!!!\n");
                    s32Ret = MI_AO_ERR_NULL_PTR;
                    goto out;
                }
                _gastAoDevInfoUsr[AoDevId].stSrcLibInfo.IaaSrc_Release(_gastAoDevInfoUsr[AoDevId].astChanInfo[AoChn].hSrcHandle);
                _gastAoDevInfoUsr[AoDevId].astChanInfo[AoChn].hSrcHandle = NULL;
            }
            if (_gastAoDevInfoUsr[AoDevId].astChanInfo[AoChn].pSrcWorkingBuf != NULL)
            {
                CamOsMemRelease(_gastAoDevInfoUsr[AoDevId].astChanInfo[AoChn].pSrcWorkingBuf);
                _gastAoDevInfoUsr[AoDevId].astChanInfo[AoChn].pSrcWorkingBuf = NULL;
            }
            _MI_AO_CloseDumpFile(AoDevId, MI_AO_DUMP_RES);
            _gastAoDevInfoUsr[AoDevId].astChanInfo[AoChn].bResampleEnable = 0;
        }
    }
out:
    AO_CHN_UNLOCK(4819, AoDevId, AoChn);
    return s32Ret;
}

MI_S32 MI_AO_SetVqeAttr(MI_AUDIO_DEV AoDevId, MI_AO_CHN AoChn, MI_AO_VqeConfig_t *pstVqeConfig)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_AO_SetVqeAttr_t stSetVqeAttr;

    MI_ASSERT_FAIL("ao_api.c", 4845, (AoDevId >= 0));
    MI_ASSERT_FAIL("ao_api.c", 4845, (AoDevId < _MI_AO_GetDevNumOfChip()));
    MI_ASSERT_FAIL("ao_api.c", 4846, (AoChn >= 0));
    MI_ASSERT_FAIL("ao_api.c", 4846, (AoChn < (2)));
    MI_ASSERT_FAIL("ao_api.c", 4847, (0 != pstVqeConfig));
    AO_CHN_LOCK(4849, AoDevId, AoChn);
    if (_gastAoDevInfoUsr[AoDevId].bDevEnable != 1)
    {
        DBG_ERR(4885, "Dev%d has not been enabled.\n", AoDevId);
        s32Ret = MI_AO_ERR_NOT_ENABLED;
        goto out;
    }
    if (_gastAoDevInfoUsr[AoDevId].astChanInfo[AoChn].bChanEnable != 1)
    {
        DBG_ERR(4892, "Dev%d Chn%d has not been enabled.\n", AoDevId, AoChn);
        s32Ret = MI_AO_ERR_NOT_ENABLED;
        goto out;
    }
    if (_gastAoDevInfoUsr[AoDevId].astChanInfo[AoChn].bVqeEnable != 0)
    {
        DBG_ERR(4899, "Dev%d Chn%d has been enabled vqe.\n", AoDevId, AoChn);
        s32Ret = MI_AO_ERR_NOT_PERM;
        goto out;
    }
    if (_gastAoDevInfoUsr[AoDevId].stDevAttr.eSamplerate != pstVqeConfig->s32WorkSampleRate)
    {
        DBG_ERR(4906, "Dev%d Chn%d Vqe worKing sample rate is deifferent from device sample rate.\n", AoDevId, AoChn);
        s32Ret = MI_AO_ERR_NOT_PERM;
        goto out;
    }
    if (pstVqeConfig->bHpfOpen == 1 && pstVqeConfig->s32WorkSampleRate != 8000 && pstVqeConfig->s32WorkSampleRate != 16000)
    {
        DBG_ERR(4916, "Hpf only supports 8/16K sampling rate!!!\n");
        s32Ret = MI_AO_ERR_ILLEGAL_PARAM;
        goto out;
    }
    memset(&stSetVqeAttr, 0, sizeof(MI_AO_SetVqeAttr_t));
    stSetVqeAttr.AoDevId = AoDevId;
    stSetVqeAttr.AoChn = AoChn;
    memcpy(&stSetVqeAttr.stVqeConfig, pstVqeConfig, sizeof(MI_AO_VqeConfig_t));
    s32Ret = MI_SYSCALL(MI_AO_SET_VQE_ATTR, &stSetVqeAttr);
    if (s32Ret == MI_SUCCESS)
    {
        _gastAoDevInfoUsr[AoDevId].astChanInfo[AoChn].bVqeAttrSet = 1;
        memcpy(&_gastAoDevInfoUsr[AoDevId].astChanInfo[AoChn].stAoVqeConfig, pstVqeConfig, sizeof(MI_AO_VqeConfig_t));
    }
    else
    {
        DBG_ERR(4937, "Dev%d Chn%d failed to clear pub attr!!! error number:0x%x!!!\n", AoDevId, AoChn, s32Ret);
    }
out:
    AO_CHN_UNLOCK(4944, AoDevId, AoChn);
    return s32Ret;
}

MI_S32 MI_AO_GetVqeAttr(MI_AUDIO_DEV AoDevId, MI_AO_CHN AoChn, MI_AO_VqeConfig_t *pstVqeConfig)
{
    MI_S32 s32Ret = MI_SUCCESS;

    MI_ASSERT_FAIL("ao_api.c", 4957, (AoDevId >= 0));
    MI_ASSERT_FAIL("ao_api.c", 4957, (AoDevId < _MI_AO_GetDevNumOfChip()));
    MI_ASSERT_FAIL("ao_api.c", 4958, (AoChn >= 0));
    MI_ASSERT_FAIL("ao_api.c", 4958, (AoChn < (2)));
    MI_ASSERT_FAIL("ao_api.c", 4959, (0 != pstVqeConfig));
    AO_CHN_LOCK(4961, AoDevId, AoChn);
    if (_gastAoDevInfoUsr[AoDevId].bDevEnable != 1)
    {
        DBG_ERR(4965, "Dev%d has not been enabled.\n", AoDevId);
        s32Ret = MI_AO_ERR_NOT_ENABLED;
    }
    else
    {
        memcpy(pstVqeConfig, &_gastAoDevInfoUsr[AoDevId].astChanInfo[AoChn].stAoVqeConfig, sizeof(MI_AO_VqeConfig_t));
    }
    AO_CHN_UNLOCK(4976, AoDevId, AoChn);
    return s32Ret;
}

MI_S32 MI_AO_EnableVqe(MI_AUDIO_DEV AoDevId, MI_AO_CHN AoChn)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_AO_EnableVqe_t stEnableVqe;
    MI_AO_DisableVqe_t stDisableVqe;
    MI_BOOL bInitSuccess = 1;
    MI_S32 s32Err = 0;

    MI_ASSERT_FAIL("ao_api.c", 4996, (AoDevId >= 0));
    MI_ASSERT_FAIL("ao_api.c", 4996, (AoDevId < _MI_AO_GetDevNumOfChip()));
    MI_ASSERT_FAIL("ao_api.c", 4997, (AoChn >= 0));
    MI_ASSERT_FAIL("ao_api.c", 4997, (AoChn < (2)));
    AO_CHN_LOCK(4999, AoDevId, AoChn);
    if (_gastAoDevInfoUsr[AoDevId].bDevEnable != 1)
    {
        DBG_ERR(5003, "Dev%d has not been enabled.\n", AoDevId);
        s32Ret = MI_AO_ERR_NOT_ENABLED;
    }
    else if (_gastAoDevInfoUsr[AoDevId].astChanInfo[AoChn].bChanEnable != 1)
    {
        DBG_ERR(5010, "Dev%d Chn%d has not been enabled.\n", AoDevId, AoChn);
        s32Ret = MI_AO_ERR_NOT_ENABLED;
    }
    else if (_gastAoDevInfoUsr[AoDevId].astChanInfo[AoChn].bVqeAttrSet != 1)
    {
        DBG_ERR(5017, "Dev%d Chn%d has not been set vqe attribute.\n", AoDevId, AoChn);
        s32Ret = MI_AO_ERR_NOT_PERM;
    }
    else if (_gastAoDevInfoUsr[AoDevId].astChanInfo[AoChn].bVqeEnable == 1)
    {
        s32Ret = 0;
    }
    else if (_gastAoDevInfoUsr[AoDevId].stDevAttr.eSamplerate != E_MI_AUDIO_SAMPLE_RATE_8000 && _gastAoDevInfoUsr[AoDevId].stDevAttr.eSamplerate != E_MI_AUDIO_SAMPLE_RATE_16000 && _gastAoDevInfoUsr[AoDevId].stDevAttr.eSamplerate != E_MI_AUDIO_SAMPLE_RATE_48000)
    {
        DBG_ERR(5033, "Only support 8/16/48K sample rate!!!\n");
        s32Ret = MI_AO_ERR_ILLEGAL_PARAM;
    }
    else
    {
        memset(&stEnableVqe, 0, sizeof(MI_AO_EnableVqe_t));
        stEnableVqe.AoDevId = AoDevId;
        stEnableVqe.AoChn = AoChn;
        s32Ret = MI_SYSCALL(MI_AO_ENABLE_VQE, &stEnableVqe);
        if (s32Ret == MI_SUCCESS)
        {
            s32Ret = _MI_AO_VqeInit(AoDevId, AoChn);
            if (s32Ret != MI_SUCCESS)
            {
                bInitSuccess = 0;
            }
            else
            {
                s32Ret = _MI_AO_QueueInit(&_gastAoDevInfoUsr[AoDevId].astChanInfo[AoChn].stVqeInputQueue, 51200);
                if (s32Ret != MI_SUCCESS)
                {
                    bInitSuccess = 0;
                }
            }
            if (bInitSuccess == 0)
            {
                if (_gastAoDevInfoUsr[AoDevId].astChanInfo[AoChn].hApcHandle != NULL)
                {
                    if (_gastAoDevInfoUsr[AoDevId].stVqeLibInfo.IaaApc_Free == NULL)
                    {
                        DBG_ERR(5075, "IaaApc_Free function pointer is NULL!!!\n");
                        s32Ret = MI_AO_ERR_NULL_PTR;
                        goto out;
                    }
                    _gastAoDevInfoUsr[AoDevId].stVqeLibInfo.IaaApc_Free(_gastAoDevInfoUsr[AoDevId].astChanInfo[AoChn].hApcHandle);
                    _gastAoDevInfoUsr[AoDevId].astChanInfo[AoChn].hApcHandle = NULL;
                }
                if (_gastAoDevInfoUsr[AoDevId].astChanInfo[AoChn].pApcWorkingBuf != NULL)
                {
                    CamOsMemRelease(_gastAoDevInfoUsr[AoDevId].astChanInfo[AoChn].pApcWorkingBuf);
                    _gastAoDevInfoUsr[AoDevId].astChanInfo[AoChn].pApcWorkingBuf = NULL;
                }
                _MI_AO_QueueDeinit(&_gastAoDevInfoUsr[AoDevId].astChanInfo[AoChn].stVqeInputQueue);
            }
            else
            {
                _MI_AO_OpenDumpFile(AoDevId, MI_AO_DUMP_VQE);
                _gastAoDevInfoUsr[AoDevId].astChanInfo[AoChn].bVqeEnable = 1;
            }
        }
        else DBG_ERR(5102, "Dev%d Chn%d failed to enable vqe!!! error number:0x%x!!!\n", AoDevId, AoChn, s32Ret);
    }
out:
    if (bInitSuccess == 0)
    {
        memset(&stDisableVqe, 0, sizeof(MI_AO_DisableVqe_t));
        stDisableVqe.AoDevId = AoDevId;
        stDisableVqe.AoChn = AoChn;
        s32Err = MI_SYSCALL(MI_AO_DISABLE_VQE, &stDisableVqe);
        if (s32Err != 0)
        {
            DBG_ERR(5120, "Dev%d Chn%d failed to disable vqe!!! error number:0x%x!!!\n", AoDevId, AoChn, s32Err);
        }
    }
    AO_CHN_UNLOCK(5124, AoDevId, AoChn);
    return s32Ret;
}

MI_S32 MI_AO_DisableVqe(MI_AUDIO_DEV AoDevId, MI_AO_CHN AoChn)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_AO_DisableVqe_t stDisableVqe;

    MI_ASSERT_FAIL("ao_api.c", 5141, (AoDevId >= 0));
    MI_ASSERT_FAIL("ao_api.c", 5141, (AoDevId < _MI_AO_GetDevNumOfChip()));
    MI_ASSERT_FAIL("ao_api.c", 5142, (AoChn >= 0));
    MI_ASSERT_FAIL("ao_api.c", 5142, (AoChn < (2)));
    AO_CHN_LOCK(5144, AoDevId, AoChn);
    if (_gastAoDevInfoUsr[AoDevId].bDevEnable != 1)
    {
        DBG_ERR(5148, "Dev%d has not been enabled.\n", AoDevId);
        s32Ret = MI_AO_ERR_NOT_ENABLED;
    }
    else if (_gastAoDevInfoUsr[AoDevId].astChanInfo[AoChn].bChanEnable != 1)
    {
        DBG_ERR(5155, "Dev%d Chn%d has not been enabled.\n", AoDevId, AoChn);
        s32Ret = MI_AO_ERR_NOT_ENABLED;
    }
    else if (_gastAoDevInfoUsr[AoDevId].astChanInfo[AoChn].bVqeAttrSet != 1)
    {
        DBG_ERR(5162, "Dev%d Chn%d has not been set vqe attribute.\n", AoDevId, AoChn);
        s32Ret = MI_AO_ERR_NOT_PERM;
    }
    else if (_gastAoDevInfoUsr[AoDevId].astChanInfo[AoChn].bVqeEnable == 0)
    {
        s32Ret = 0;
    }
    else
    {
        memset(&stDisableVqe, 0, sizeof(MI_AO_DisableVqe_t));
        stDisableVqe.AoDevId = AoDevId;
        stDisableVqe.AoChn = AoChn;
        s32Ret = MI_SYSCALL(MI_AO_DISABLE_VQE, &stDisableVqe);
        if (s32Ret == MI_SUCCESS)
        {
            if (_gastAoDevInfoUsr[AoDevId].astChanInfo[AoChn].hApcHandle != NULL)
            {
                if (_gastAoDevInfoUsr[AoDevId].stVqeLibInfo.IaaApc_Free == NULL)
                {
                    DBG_ERR(5187, "IaaApc_Free function pointer is NULL!!!\n");
                    s32Ret = MI_AO_ERR_NULL_PTR;
                    goto out;
                }
                _gastAoDevInfoUsr[AoDevId].stVqeLibInfo.IaaApc_Free(_gastAoDevInfoUsr[AoDevId].astChanInfo[AoChn].hApcHandle);
                _gastAoDevInfoUsr[AoDevId].astChanInfo[AoChn].hApcHandle = NULL;
            }
            if (_gastAoDevInfoUsr[AoDevId].astChanInfo[AoChn].pApcWorkingBuf != NULL)
            {
                CamOsMemRelease(_gastAoDevInfoUsr[AoDevId].astChanInfo[AoChn].pApcWorkingBuf);
                _gastAoDevInfoUsr[AoDevId].astChanInfo[AoChn].pApcWorkingBuf = NULL;
            }
            _MI_AO_QueueDeinit(&_gastAoDevInfoUsr[AoDevId].astChanInfo[AoChn].stVqeInputQueue);
            _MI_AO_CloseDumpFile(AoDevId, MI_AO_DUMP_VQE);
            _gastAoDevInfoUsr[AoDevId].astChanInfo[AoChn].bVqeEnable = 0;
        }
        else DBG_ERR(5212, "Dev%d Chn%d failed to disable vqe!!! error number:0x%x!!!\n", AoDevId, AoChn, s32Ret);
    }
out:
    AO_CHN_UNLOCK(5219, AoDevId, AoChn);
    return s32Ret;
}

MI_S32 MI_AO_SetAdecAttr(MI_AUDIO_DEV AoDevId, MI_AO_CHN AoChn, MI_AO_AdecConfig_t *pstAdecConfig)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_AO_SetAdecAttr_t stSetAdecAttr;

    MI_ASSERT_FAIL("ao_api.c", 5236, (AoDevId >= 0));
    MI_ASSERT_FAIL("ao_api.c", 5236, (AoDevId < _MI_AO_GetDevNumOfChip()));
    MI_ASSERT_FAIL("ao_api.c", 5237, (AoChn >= 0));
    MI_ASSERT_FAIL("ao_api.c", 5237, (AoChn < (2)));
    MI_ASSERT_FAIL("ao_api.c", 5238, (0 != pstAdecConfig));
    AO_CHN_LOCK(5240, AoDevId, AoChn);
    if (pstAdecConfig->eAdecType != E_MI_AUDIO_ADEC_TYPE_G711A && pstAdecConfig->eAdecType != E_MI_AUDIO_ADEC_TYPE_G711U && pstAdecConfig->eAdecType != E_MI_AUDIO_ADEC_TYPE_G726)
    {
        DBG_ERR(5247, "Invalid AdecType[%d], Dev[%d]Chn[%d]!!!\n", pstAdecConfig->eAdecType, AoDevId, AoChn);
        s32Ret = MI_AO_ERR_ILLEGAL_PARAM;
        goto out;
    }
    if (_gastAoDevInfoUsr[AoDevId].bDevEnable != 1)
    {
        DBG_ERR(5254, "Dev%d has not been enable.\n", AoDevId);
        s32Ret = MI_AO_ERR_NOT_ENABLED;
        goto out;
    }
    if (_gastAoDevInfoUsr[AoDevId].astChanInfo[AoChn].bChanEnable != 1)
    {
        DBG_ERR(5261, "Dev%d Chn%d has not been enabled.\n", AoDevId, AoChn);
        s32Ret = MI_AO_ERR_NOT_ENABLED;
        goto out;
    }
    if (_gastAoDevInfoUsr[AoDevId].astChanInfo[AoChn].bAdecEnable != 0)
    {
        DBG_ERR(5268, "Dev%d Chn%d has been enabled adec.\n", AoDevId, AoChn);
        s32Ret = MI_AO_ERR_NOT_PERM;
        goto out;
    }
    memset(&stSetAdecAttr, 0, sizeof(MI_AO_SetAdecAttr_t));
    stSetAdecAttr.AoDevId = AoDevId;
    stSetAdecAttr.AoChn = AoChn;
    memcpy(&stSetAdecAttr.stAdecConfig, pstAdecConfig, sizeof(MI_AO_AdecConfig_t));
    s32Ret = MI_SYSCALL(MI_AO_SET_ADEC_ATTR, &stSetAdecAttr);
    if (s32Ret == MI_SUCCESS)
    {
        _gastAoDevInfoUsr[AoDevId].astChanInfo[AoChn].bAdecAttrSet = 1;
        memcpy(&_gastAoDevInfoUsr[AoDevId].astChanInfo[AoChn].stAoAdecConfig, pstAdecConfig, sizeof(MI_AO_AdecConfig_t));
    }
    else
    {
        DBG_ERR(5287, "Dev%d Chn%d failed to set adec attr!!! error number:0x%x!!!\n", AoDevId, AoChn, s32Ret);
    }
out:
    AO_CHN_UNLOCK(5294, AoDevId, AoChn);
    return s32Ret;
}

MI_S32 MI_AO_GetAdecAttr(MI_AUDIO_DEV AoDevId, MI_AO_CHN AoChn, MI_AO_AdecConfig_t *pstAdecConfig)
{
    MI_S32 s32Ret = MI_SUCCESS;

    MI_ASSERT_FAIL("ao_api.c", 5307, (AoDevId >= 0));
    MI_ASSERT_FAIL("ao_api.c", 5307, (AoDevId < _MI_AO_GetDevNumOfChip()));
    MI_ASSERT_FAIL("ao_api.c", 5308, (AoChn >= 0));
    MI_ASSERT_FAIL("ao_api.c", 5308, (AoChn < (2)));
    MI_ASSERT_FAIL("ao_api.c", 5309, (0 != pstAdecConfig));
    AO_CHN_LOCK(5311, AoDevId, AoChn);
    if (_gastAoDevInfoUsr[AoDevId].bDevEnable != 1)
    {
        DBG_ERR(5315, "Dev%d has not been enable.\n", AoDevId);
        s32Ret = MI_AO_ERR_NOT_ENABLED;
    }
    else
    {
        memcpy(pstAdecConfig, &_gastAoDevInfoUsr[AoDevId].astChanInfo[AoChn].stAoAdecConfig, sizeof(MI_AO_AdecConfig_t));
    }
    AO_CHN_UNLOCK(5327, AoDevId, AoChn);
    return s32Ret;
}

MI_S32 MI_AO_EnableAdec(MI_AUDIO_DEV AoDevId, MI_AO_CHN AoChn)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_AO_EnableAdec_t stEnableAdec;
    MI_AO_DisableAdec_t stDisableAdec;
    MI_BOOL bInitSuccess = 1;
    MI_S32 s32Err = 0;

    MI_ASSERT_FAIL("ao_api.c", 5347, (AoDevId >= 0));
    MI_ASSERT_FAIL("ao_api.c", 5347, (AoDevId < _MI_AO_GetDevNumOfChip()));
    MI_ASSERT_FAIL("ao_api.c", 5348, (AoChn >= 0));
    MI_ASSERT_FAIL("ao_api.c", 5348, (AoChn < (2)));
    AO_CHN_LOCK(5350, AoDevId, AoChn);
    if (_gastAoDevInfoUsr[AoDevId].bDevEnable != 1)
    {
        DBG_ERR(5354, "Dev%d has not been enable.\n", AoDevId);
        s32Ret = MI_AO_ERR_NOT_ENABLED;
        goto out;
    }
    if (_gastAoDevInfoUsr[AoDevId].astChanInfo[AoChn].bChanEnable != 1)
    {
        DBG_WRN(5361, "Dev%d Chn%d is not enable\n", AoDevId, AoChn);
        s32Ret = MI_AO_ERR_NOT_ENABLED;
        goto out;
    }
    if (_gastAoDevInfoUsr[AoDevId].astChanInfo[AoChn].bAdecAttrSet != 1)
    {
        DBG_WRN(5368, "Dev%d Chn%d Adec Attr is not set\n", AoDevId, AoChn);
        s32Ret = MI_AO_ERR_NOT_PERM;
        goto out;
    }
    if (_gastAoDevInfoUsr[AoDevId].astChanInfo[AoChn].bAdecEnable == 1)
    {
        s32Ret = 0;
        goto out;
    }
    memset(&stEnableAdec, 0, sizeof(MI_AO_EnableAdec_t));
    stEnableAdec.AoDevId = AoDevId;
    stEnableAdec.AoChn = AoChn;
    s32Ret = MI_SYSCALL(MI_AO_ENABLE_ADEC, &stEnableAdec);
    if (s32Ret == MI_SUCCESS)
    {
        s32Ret = _MI_AO_AdecInit(AoDevId, AoChn);
        if (s32Ret != MI_SUCCESS)
        {
            bInitSuccess = 0;
        }
        else
        {
            s32Ret = _MI_AO_QueueInit(&_gastAoDevInfoUsr[AoDevId].astChanInfo[AoChn].stAdecInputQueue, 51200);
            if (s32Ret != MI_SUCCESS)
            {
                bInitSuccess = 0;
            }
        }
        if (bInitSuccess == 0)
        {
            if (_gastAoDevInfoUsr[AoDevId].astChanInfo[AoChn].hG726Handle != NULL)
            {
                CamOsMemRelease(_gastAoDevInfoUsr[AoDevId].astChanInfo[AoChn].hG726Handle);
                _gastAoDevInfoUsr[AoDevId].astChanInfo[AoChn].hG726Handle = NULL;
            }
            _MI_AO_QueueDeinit(&_gastAoDevInfoUsr[AoDevId].astChanInfo[AoChn].stAdecInputQueue);
        }
        else
        {
            _MI_AO_OpenDumpFile(AoDevId, MI_AO_DUMP_DEC);
            _gastAoDevInfoUsr[AoDevId].astChanInfo[AoChn].bAdecEnable = 1;
        }
    }
    else
    {
        DBG_ERR(5425, "Dev%d Chn%d failed to enable adec!!! error number:0x%x!!!\n", AoDevId, AoChn, s32Ret);
    }
out:
    if (bInitSuccess == 0)
    {
        memset(&stDisableAdec, 0, sizeof(MI_AO_DisableAdec_t));
        stDisableAdec.AoChn = AoChn;
        stDisableAdec.AoDevId = AoDevId;
        s32Err = MI_SYSCALL(MI_AO_DISABLE_ADEC, &stDisableAdec);
        if (s32Err != 0)
        {
            DBG_ERR(5441, "Dev%d Chn%d failed to disable adec!!! error number:0x%x!!!\n", AoDevId, AoChn, s32Err);
        }
    }
    AO_CHN_UNLOCK(5445, AoDevId, AoChn);
    return s32Ret;
}

MI_S32 MI_AO_DisableAdec(MI_AUDIO_DEV AoDevId, MI_AO_CHN AoChn)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_AO_DisableAdec_t stDisableAdec;

    MI_ASSERT_FAIL("ao_api.c", 5462, (AoDevId >= 0));
    MI_ASSERT_FAIL("ao_api.c", 5462, (AoDevId < _MI_AO_GetDevNumOfChip()));
    MI_ASSERT_FAIL("ao_api.c", 5463, (AoChn >= 0));
    MI_ASSERT_FAIL("ao_api.c", 5463, (AoChn < (2)));
    AO_CHN_LOCK(5465, AoDevId, AoChn);
    if (_gastAoDevInfoUsr[AoDevId].bDevEnable != 1)
    {
        DBG_ERR(5468, "Dev%d has not been enable.\n", AoDevId);
        s32Ret = MI_AO_ERR_NOT_ENABLED;
        goto out;
    }
    if (_gastAoDevInfoUsr[AoDevId].astChanInfo[AoChn].bChanEnable != 1)
    {
        DBG_WRN(5475, "Dev%d Chn%d is not enable\n", AoDevId, AoChn);
        s32Ret = MI_AO_ERR_NOT_ENABLED;
        goto out;
    }
    if (_gastAoDevInfoUsr[AoDevId].astChanInfo[AoChn].bAdecAttrSet != 1)
    {
        DBG_WRN(5482, "Dev%d Chn%d Aenc Attr is not set\n", AoDevId, AoChn);
        s32Ret = MI_AO_ERR_NOT_PERM;
        goto out;
    }
    if (_gastAoDevInfoUsr[AoDevId].astChanInfo[AoChn].bAdecEnable == 0)
    {
        s32Ret = 0;
        goto out;
    }
    memset(&stDisableAdec, 0, sizeof(MI_AO_DisableAdec_t));
    stDisableAdec.AoDevId = AoDevId;
    stDisableAdec.AoChn = AoChn;
    s32Ret = MI_SYSCALL(MI_AO_DISABLE_ADEC, &stDisableAdec);
    if (s32Ret == MI_SUCCESS)
    {
        _MI_AO_QueueDeinit(&_gastAoDevInfoUsr[AoDevId].astChanInfo[AoChn].stAdecInputQueue);
        if (_gastAoDevInfoUsr[AoDevId].astChanInfo[AoChn].hG726Handle != NULL)
        {
            CamOsMemRelease(_gastAoDevInfoUsr[AoDevId].astChanInfo[AoChn].hG726Handle);
            _gastAoDevInfoUsr[AoDevId].astChanInfo[AoChn].hG726Handle = NULL;
        }
        _MI_AO_CloseDumpFile(AoDevId, MI_AO_DUMP_DEC);
        _gastAoDevInfoUsr[AoDevId].astChanInfo[AoChn].bAdecEnable = 0;
    }
    else
    {
        DBG_ERR(5513, "Dev%d Chn%d failed to disable adec!!! error number:0x%x!!!\n", AoDevId, AoChn, s32Ret);
    }
out:
    AO_CHN_UNLOCK(5521, AoDevId, AoChn);
    return s32Ret;
}

