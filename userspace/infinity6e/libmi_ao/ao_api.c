#define MI_MODULE_NAME "ao"

#include <stdlib.h>

#include "mi_common_datatype.h"
#include "mi_sys_datatype.h"
#include "mi_aio_datatype.h"
#include "mi_ao_datatype.h"
#include "cam_os_wrapper.h"
#include "AudioProcess.h"
#include "AudioSRCProcess.h"
#include "g726.h"
#include "mi_ao.h"
#include "mi_assert.h"
#include "mi_print.h"
#include "mi_syscall.h"
#include "ao_ioctl.h"

extern int G711Decoder(unsigned char *g711_buf, short *pcm_buf, int num, int mode) __attribute__((weak));
extern unsigned int IaaApc_Config(APC_HANDLE handle, AudioAnrConfig *anr_config, AudioEqConfig *eq_config, AudioHpfConfig *hpf_config, void *vad_config, void *dr_config, AudioAgcConfig *agc_config) __attribute__((weak));
extern void IaaApc_Free(APC_HANDLE handle) __attribute__((weak));
extern unsigned int IaaApc_GetBufferSize(AudioApcBufferConfig *buffer_config) __attribute__((weak));
extern APC_HANDLE IaaApc_Init(char *const working_buffer_address, AudioProcessInit *audio_process_init, AudioApcBufferConfig *buffer_config) __attribute__((weak));
extern int IaaApc_Run(APC_HANDLE handle, short *pss_audio_in) __attribute__((weak));
extern unsigned int IaaSrc_GetBufferSize(SrcConversionMode mode) __attribute__((weak));
extern SRC_HANDLE IaaSrc_Init(char *workingBufferAddress, SRCStructProcess *src_struct) __attribute__((weak));
extern int IaaSrc_Release(SRC_HANDLE handle) __attribute__((weak));
extern int IaaSrc_Run(SRC_HANDLE handle, short *audioInput, short *audioOutput, int point_number) __attribute__((weak));
extern int g726_decode(stG726State_t *s, short *amp, const unsigned char *g726_data, int g726_bytes) __attribute__((weak));
extern stG726State_t *g726_init(stG726State_t *s, int bit_rate) __attribute__((weak));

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
    CamOsRwsem_t stChnBaseRwSem;
    CamOsRwsem_t stChnControlRwSem;
    CamOsRwsem_t stChnAlgorithmRwSem;
} _MI_AO_ChanInfoUsr_t;

typedef struct _MI_AO_DevInfoUsr_s
{
    MI_BOOL bDevEnable;
    MI_BOOL bDevAttrSet;
    MI_AUDIO_DEV AoDevId;
    MI_AUDIO_Attr_t stDevAttr;
    _MI_AO_ChanInfoUsr_t astChanInfo[2];
    MI_U64 u64PhyBufAddr;
    CamOsRwsem_t stDevRwSem;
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
static MI_BOOL bInitLock;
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
            DBG_ERR(606, "Can not get AO dev num of this chip!!!\n");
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
    MI_ASSERT_FAIL("ao_api.c", 625, (0 != pstQueue));
    if (s32Size <= 0)
    {
        return MI_AO_ERR_ILLEGAL_PARAM;
    }
    pstQueue->pu8Buff = CamOsMemAlloc(s32Size);
    MI_ASSERT_FAIL("ao_api.c", 633, (0 != pstQueue->pu8Buff));
    pstQueue->s32Front = 0;
    pstQueue->s32Rear = 0;
    pstQueue->s32Size = 0;
    pstQueue->s32Max = s32Size;
    return 0;
}

static MI_S32 _MI_AO_QueueDeinit(_MI_AO_QueueInfo_t *pstQueue)
{
    MI_ASSERT_FAIL("ao_api.c", 644, (0 != pstQueue));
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

    MI_ASSERT_FAIL("ao_api.c", 678, (0 != pstQueue));
    MI_ASSERT_FAIL("ao_api.c", 679, (0 != pstQueue->pu8Buff));
    MI_ASSERT_FAIL("ao_api.c", 680, (0 != pu8InputBuff));
    if (s32Size < 0)
    {
        s32Size = 0;
    }
    s32Tmp = pstQueue->s32Size + s32Size;
    if (s32Tmp > pstQueue->s32Max)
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

    MI_ASSERT_FAIL("ao_api.c", 716, (0 != pstQueue));
    MI_ASSERT_FAIL("ao_api.c", 717, (0 != pu8OutputBuff));
    if (s32Size < 0)
    {
        s32Size = 0;
    }
    s32Tmp = pstQueue->s32Size - s32Size;
    if (s32Tmp < 0)
    {
        DBG_WRN(727, "Queue has not enough data\n");
        DBG_WRN(728, "Input Size:%d, Remain data Size:%d\n", s32Size, pstQueue->s32Size);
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
        DBG_ERR(815, "open file[%s] failed\n", tmpDumpFileName);
    }
    return pFile;
}

MI_S32 _MI_AO_OpenDumpFile(MI_AUDIO_DEV AoDevId, MI_AO_DumpType type)
{
    char *pEnvValue = NULL;

    MI_ASSERT_FAIL("ao_api.c", 825, (AoDevId >= 0));
    MI_ASSERT_FAIL("ao_api.c", 825, (AoDevId < _MI_AO_GetDevNumOfChip()));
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
            DBG_ERR(861, "dump type error!!!\n");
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
                    if (_gastUserData != NULL)
                    {
                        break;
                    }
                    DBG_ERR(879, "Open dump file failed! Dev[%d] Path[%s] Dst \n", AoDevId, pEnvValue);
                    break;
                case MI_AO_DUMP_DST:
                    _gastPcmData = __MI_AO_OpenFile(pEnvValue, AoDevId, "Dst");
                    if (_gastPcmData != NULL)
                    {
                        break;
                    }
                    DBG_ERR(889, "Open dump file failed! Dev[%d] Path[%s] Dst \n", AoDevId, pEnvValue);
                    break;
                case MI_AO_DUMP_VQE:
                    _gastVqeInData = __MI_AO_OpenFile(pEnvValue, AoDevId, "VqeIn");
                    _gastVqeOutData = __MI_AO_OpenFile(pEnvValue, AoDevId, "VqeOut");
                    if (_gastVqeInData == NULL)
                    {
                        DBG_ERR(900, "Open dump file failed! Dev[%d] Path[%s] VqeIn \n", AoDevId, pEnvValue);
                    }
                    if (_gastVqeOutData != NULL)
                    {
                        break;
                    }
                    DBG_ERR(905, "Open dump file failed! Dev[%d] Path[%s] VqeOut \n", AoDevId, pEnvValue);
                    break;
                case MI_AO_DUMP_RES:
                    _gastResInData = __MI_AO_OpenFile(pEnvValue, AoDevId, "ResIn");
                    _gastResOutData = __MI_AO_OpenFile(pEnvValue, AoDevId, "ResOut");
                    if (_gastResInData == NULL)
                    {
                        DBG_ERR(916, "Open dump file failed! Dev[%d] Path[%s] ResIn \n", AoDevId, pEnvValue);
                    }
                    if (_gastResOutData != NULL)
                    {
                        break;
                    }
                    DBG_ERR(921, "Open dump file failed! Dev[%d] Path[%s] ResOut \n", AoDevId, pEnvValue);
                    break;
                case MI_AO_DUMP_DEC:
                    _gastDecInData = __MI_AO_OpenFile(pEnvValue, AoDevId, "DecIn");
                    _gastDecOutData = __MI_AO_OpenFile(pEnvValue, AoDevId, "DecOut");
                    if (_gastDecInData == NULL)
                    {
                        DBG_ERR(932, "Open dump file failed! Dev[%d] Path[%s] DecIn \n", AoDevId, pEnvValue);
                    }
                    if (_gastDecOutData == NULL && _MI_PRINT_GetDebugLevel("ao") != 0)
                    {
                        printf("\033[1;31m[MI ERR ]: %s[%d]: ", __FUNCTION__, 937);
                        printf("Open dump file failed! Dev[%d] Path[%s] DecOut \n", AoDevId, pEnvValue);
                        printf("\033[0m");
                        break;
                        break;
                        break;
                        break;
                        break;
                    }
                default:
                    break;
            }
        }
        else
        {
            DBG_ERR(945, "Env variable \"MI_AI_DUMP_PATH\" has not set!!!\n");
            goto out;
        }
    }
out:
    return 0;
}

MI_S32 _MI_AO_CloseDumpFile(MI_AUDIO_DEV AoDevId, MI_AO_DumpType type)
{
    MI_ASSERT_FAIL("ao_api.c", 954, (AoDevId >= 0));
    MI_ASSERT_FAIL("ao_api.c", 954, (AoDevId < _MI_AO_GetDevNumOfChip()));
    switch (type)
    {
        case MI_AO_DUMP_USER:
            if (_gastUserData == NULL)
            {
                break;
            }
            fclose(_gastUserData);
            _gastUserData = NULL;
            break;
        case MI_AO_DUMP_DST:
            if (_gastPcmData == NULL)
            {
                break;
            }
            fclose(_gastPcmData);
            _gastPcmData = NULL;
            break;
        case MI_AO_DUMP_VQE:
            if (_gastVqeInData != NULL)
            {
                fclose(_gastVqeInData);
                _gastVqeInData = NULL;
            }
            if (_gastVqeOutData == NULL)
            {
                break;
            }
            fclose(_gastVqeOutData);
            _gastVqeOutData = NULL;
            break;
        case MI_AO_DUMP_RES:
            if (_gastResInData != NULL)
            {
                fclose(_gastResInData);
                _gastResInData = NULL;
            }
            if (_gastResOutData == NULL)
            {
                break;
            }
            fclose(_gastResOutData);
            _gastResOutData = NULL;
            break;
        case MI_AO_DUMP_DEC:
            if (_gastDecInData != NULL)
            {
                fclose(_gastDecInData);
                _gastDecInData = NULL;
            }
            if (_gastDecOutData == NULL)
            {
                break;
            }
            fclose(_gastDecOutData);
            _gastDecOutData = NULL;
            break;
        default:
            DBG_ERR(1027, "dump type error!!!\n");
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
                    break;
            }
            DBG_ERR(1055, "Can't found correct mode for sample rate %d to %d\n", eInResampleRate, eOutSamplerate);
            goto out;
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
                    break;
            }
            DBG_ERR(1073, "Can't found correct mode for sample rate %d to %d\n", eInResampleRate, eOutSamplerate);
            goto out;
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
                    break;
            }
            DBG_ERR(1091, "Can't found correct mode for sample rate %d to %d\n", eInResampleRate, eOutSamplerate);
            goto out;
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
                    break;
            }
            DBG_ERR(1109, "Can't found correct mode for sample rate %d to %d\n", eInResampleRate, eOutSamplerate);
            goto out;
        default:
            DBG_ERR(1115, "Can't found correct mode for sample rate %d to %d\n", eInResampleRate, eOutSamplerate);
out:
            return MI_AO_ERR_ILLEGAL_PARAM;
    }
}

static MI_S32 _MI_AO_ReSmpInit(MI_AUDIO_DEV AoDevId, MI_AI_CHN AoChn, MI_AUDIO_SampleRate_e eInSampleRate)
{
    MI_S32 s32Ret = MI_SUCCESS;
    SRCStructProcess stSrcStruct;
    MI_AUDIO_SampleRate_e eAttrSampleRate = _gastAoDevInfoUsr[AoDevId].stDevAttr.eSamplerate;
    MI_U16 u16ChanlNum = _gastAoDevInfoUsr[AoDevId].stDevAttr.u32ChnCnt;
    MI_U32 u32SrcUnit;

    if (u16ChanlNum != 1 && u16ChanlNum != 2)
    {
        DBG_ERR(1138, "It can not support %d Channels.\n", u16ChanlNum);
        return MI_AO_ERR_ILLEGAL_PARAM;
    }
    u32SrcUnit = _gastAoDevInfoUsr[AoDevId].stDevAttr.u32PtNumPerFrm;
    stSrcStruct.WaveIn_srate = eInSampleRate / 1000;
    stSrcStruct.channel = u16ChanlNum;
    stSrcStruct.mode = _MI_AO_GetSrcConvertMode(eInSampleRate, eAttrSampleRate);
    MI_ASSERT_FAIL("ao_api.c", 1146, (stSrcStruct.mode != (((MI_S32)( ((0x80000000L + 0x20000000L)) | ((E_MI_MODULE_ID_AO) << 16 ) | ((E_MI_ERR_LEVEL_ERROR)<<12) | (E_MI_ERR_ILLEGAL_PARAM) )))));
    u32SrcUnit = 256;
    stSrcStruct.point_number = u32SrcUnit;
    _gastAoDevInfoUsr[AoDevId].astChanInfo[AoChn].pSrcWorkingBuf = CamOsMemAlloc(IaaSrc_GetBufferSize(stSrcStruct.mode));
    if (_gastAoDevInfoUsr[AoDevId].astChanInfo[AoChn].pSrcWorkingBuf == NULL)
    {
        DBG_ERR(1155, "Malloc IaaSrc_GetBufferSize failed.\n");
        return MI_AO_ERR_NOMEM;
    }
    _gastAoDevInfoUsr[AoDevId].astChanInfo[AoChn].hSrcHandle = IaaSrc_Init(_gastAoDevInfoUsr[AoDevId].astChanInfo[AoChn].pSrcWorkingBuf, (SRCStructProcess *)&stSrcStruct.WaveIn_srate);
    if (_gastAoDevInfoUsr[AoDevId].astChanInfo[AoChn].hSrcHandle == NULL)
    {
        DBG_ERR(1163, "_MI_AO_ReSmpInit Fail !!!!! \n");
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
        DBG_ERR(1194, "It can not support %d Channels.\n", u16ChanlNum);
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
            DBG_ERR(1199, "eIaaSampleRate is illegal %d\n", _gastAoDevInfoUsr[AoDevId].stDevAttr.eSamplerate);
    }
    memset(&stApcBufCfg, 0, sizeof(AudioApcBufferConfig));
    stApcBufCfg.agc_enable = stAoVqeConfig.bAgcOpen;
    stApcBufCfg.anr_enable = stAoVqeConfig.bAnrOpen;
    stApcBufCfg.dr_enable = 0;
    stApcBufCfg.eq_enable = stAoVqeConfig.bEqOpen != 0 || stAoVqeConfig.bHpfOpen != 0;
    stApcBufCfg.vad_enable = 0;
    u32ApcBufSize = IaaApc_GetBufferSize((AudioApcBufferConfig *)&stApcBufCfg.anr_enable);
    if (u32ApcBufSize == 0)
    {
        DBG_ERR(1213, "Apc buffer size is zero!!!\n");
        return MI_AO_ERR_ILLEGAL_PARAM;
    }
    CamOsPrintf("[%s:%d] Apc buffer size:%d.\n", __FUNCTION__, 1216, u32ApcBufSize);
    _gastAoDevInfoUsr[AoDevId].astChanInfo[AoChn].pApcWorkingBuf = CamOsMemAlloc(u32ApcBufSize);
    if (_gastAoDevInfoUsr[AoDevId].astChanInfo[AoChn].pApcWorkingBuf == NULL)
    {
        DBG_ERR(1221, "Malloc IaaApc_GetBuffer failed\n");
        return MI_AO_ERR_NOBUF;
    }
    _gastAoDevInfoUsr[AoDevId].astChanInfo[AoChn].hApcHandle = IaaApc_Init(_gastAoDevInfoUsr[AoDevId].astChanInfo[AoChn].pApcWorkingBuf, (AudioProcessInit *)&stApstruct.point_number, (AudioApcBufferConfig *)&stApcBufCfg.anr_enable);
    if (_gastAoDevInfoUsr[AoDevId].astChanInfo[AoChn].hApcHandle == NULL)
    {
        DBG_ERR(1232, "IaaApc_Init FAIL !!!!!!!!!!!!!!!!!!!\n");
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
            DBG_ERR(1240, "eIaaNrSpeed is illegal %d\n", stAoVqeConfig.stAnrCfg.eNrSpeed);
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
            DBG_ERR(1254, "eHpfFreq is illegal = %d \n", stAoVqeConfig.stHpfCfg.eHpfFreq);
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
        DBG_ERR(1286, "hApcHandle is NULL!!!!!!\n");
        return MI_AO_ERR_ILLEGAL_PARAM;
    }
    s32Ret = IaaApc_Config(_gastAoDevInfoUsr[AoDevId].astChanInfo[AoChn].hApcHandle, (AudioAnrConfig *)&stAnrInfo.anr_enable, (AudioEqConfig *)&stEqInfo.eq_enable, (AudioHpfConfig *)&stHpfInfo.hpf_enable, 0, 0, (AudioAgcConfig *)&stAgcInfo.agc_enable);
    if (s32Ret != MI_SUCCESS)
    {
        DBG_ERR(1294, "IaaPac_config FAIL !!!!!!!!!!!!!!!!!!!\n");
        return MI_AO_ERR_VQE_ERR;
    }
    return s32Ret;
}

MI_S32 _MI_AO_G726Init(MI_AUDIO_DEV AoDevId, stG726State_t *pstG726Info, MI_S32 s32BitRate)
{
    MI_ASSERT_FAIL("ao_api.c", 1303, (0 != pstG726Info));
    g726_init(pstG726Info, s32BitRate);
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
        MI_ASSERT_FAIL("ao_api.c", 1321, (0 != pstG726Info));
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
                DBG_ERR(1347, "G726 Mode is not find:%d\n", stAoAdecConfig.stAdecG726Cfg.eG726Mode);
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

    MI_ASSERT_FAIL("ao_api.c", 1371, (0 != pu8InputBuff));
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
            DBG_ERR(1372, "BitWidth is illegal = %u.\n", pstData->eBitwidth);
    }
    u16ChanlNum = _gastAoDevInfoUsr[AoDevId].stDevAttr.u32ChnCnt;
    if (u16ChanlNum != 1 && u16ChanlNum != 2)
    {
        DBG_ERR(1377, "It can not support %d Channels.\n", u16ChanlNum);
        return MI_AO_ERR_ILLEGAL_PARAM;
    }
    s32GetSize = (s32BitwidthByte * 128) * u16ChanlNum;
    hApcHandle = _gastAoDevInfoUsr[AoDevId].astChanInfo[AoChn].hApcHandle;
    if (s32GetSize > pstInputQueue->s32Size)
    {
        return s32Ret;
    }
    while (s32GetSize <= pstInputQueue->s32Size)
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
            DBG_ERR(1404, "hApcHandle is NULL!!!!!!\n");
        }
        else
        {
            s32Ret = IaaApc_Run(hApcHandle, (short int *)pu8InputBuff);
        }
        if (s32Ret != MI_SUCCESS)
        {
            DBG_WRN(1413, "IaaApc_Run failed\n");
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

    MI_ASSERT_FAIL("ao_api.c", 1440, (0 != pu8InputBuff));
    MI_ASSERT_FAIL("ao_api.c", 1441, (0 != pu8OutputBuff));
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
    switch (eG711Type)
    {
        case E_MI_AUDIO_ADEC_TYPE_G711A:
            G711Decoder(pu8OutputBuff, (short int *)pu8InputBuff, s32GetSize, 0);
            break;
        case E_MI_AUDIO_ADEC_TYPE_G711U:
            G711Decoder(pu8OutputBuff, (short int *)pu8InputBuff, s32GetSize, 1);
            break;
        default:
            DBG_ERR(1478, "G711 Decoder Type not find:%d\n", eG711Type);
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

    MI_ASSERT_FAIL("ao_api.c", 1506, (0 != pu8InputBuff));
    MI_ASSERT_FAIL("ao_api.c", 1507, (0 != pu8OutputBuff));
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
        DBG_ERR(1546, "hG726Handle is NULL!!!!!!\n");
    }
    else
    {
        s32WriteSize = g726_decode(hG726Handle, (short int *)pu8OutputBuff, pu8InputBuff, u32AdecUnit);
    }
    if (s32WriteSize <= 0)
    {
        DBG_WRN(1555, "s32WriteSize:%d\n", s32WriteSize);
        return 289;
    }
    if ((s32WriteSize * 2) > 51200)
    {
        DBG_WRN(1561, "g726 decode size is too big:%d\n", s32WriteSize);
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
            DBG_ERR(1596, "AdecType is not find:%d\n", pstAoAdecInfo->eAdecType);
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

    MI_ASSERT_FAIL("ao_api.c", 1616, (0 != pu8InputBuff));
    MI_ASSERT_FAIL("ao_api.c", 1617, (0 != pu8OutputBuff));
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
            DBG_ERR(1618, "BitWidth is illegal = %u.\n", pstData->eBitwidth);
    }
    u16ChanlNum = _gastAoDevInfoUsr[AoDevId].stDevAttr.u32ChnCnt;
    if (u16ChanlNum != 1 && u16ChanlNum != 2)
    {
        DBG_ERR(1623, "It can not support %d Channels.\n", u16ChanlNum);
        return MI_AO_ERR_ILLEGAL_PARAM;
    }
    hSrcHandle = _gastAoDevInfoUsr[AoDevId].astChanInfo[AoChn].hSrcHandle;
    u32SrcUnit = 256;
    s32GetSize = (s32BitwidthByte * u32SrcUnit) * u16ChanlNum;
    while (s32GetSize < pstInputQueue->s32Size)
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
            DBG_ERR(1650, "hSrcHandle is NULL!!!!!!.\n");
        }
        else
        {
            s32SrcOutSample = IaaSrc_Run(hSrcHandle, (short int *)pu8InputBuff, (short int *)pu8OutputBuff, u32SrcUnit);
        }
        if (((s32SrcOutSample * s32BitwidthByte) * u16ChanlNum) > 51200)
        {
            DBG_ERR(1659, "Src out size is too big:%d\n", (s32SrcOutSample * s32BitwidthByte) * u16ChanlNum);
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
            DBG_ERR(1698, "BitWidth is illegal = %u.\n", pstData->eBitwidth);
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
            DBG_ERR(1708, "The timeour param is illegal!!!\n");
            return MI_AO_ERR_ILLEGAL_PARAM;
        }
        if (s32MilliSec == 0)
        {
            bBlockEndless = 0;
            s32CheckTimes = 0;
        }
        else if (s32MilliSec <= 19)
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
                if (((s32GetSize + 64) * 2) < stStatus.u32ChnFreeNum)
                {
                    break;
                }
                if (bBlockEndless != 0 || s32CheckTimes-- > 0)
                {
                    _MI_AO_mSleep(20);
                    continue;
                }
                return MI_AO_ERR_NOBUF;
            }
            if ((s32GetSize + 128) < stStatus.u32ChnFreeNum)
            {
                break;
            }
            if (bBlockEndless != 0 || s32CheckTimes-- > 0)
            {
                _MI_AO_mSleep(20);
            }
            else
            {
                return MI_AO_ERR_NOBUF;
            }
        }
        s32Ret = _MI_AO_QueueDraw(pstInputQueue, pu8OutputBuff, s32GetSize);
        if (s32Ret != MI_SUCCESS)
        {
            DBG_ERR(1791, "Input Queue has not enough data!!!!\n");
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

void _MI_AO_InitLock(void)
{
    MI_U32 u32DevIdx;
    MI_U32 u32ChnIdx;
    MI_U32 u32DevNum = _MI_AO_GetDevNumOfChip();
    CamOsRet_e ret;

    if (bInitLock == 0)
    {
        for (u32DevIdx = 0; u32DevIdx < u32DevNum; u32DevIdx++)
        {
            ret = CamOsRwsemInit(&_gastAoDevInfoUsr[u32DevIdx].stDevRwSem);
            MI_ASSERT_FAIL("ao_api.c", 2839, (ret == CAM_OS_OK));
            for (u32ChnIdx = 0; u32ChnIdx <= 1; u32ChnIdx++)
            {
                CamOsRet_e ret = CamOsRwsemInit(&_gastAoDevInfoUsr[u32DevIdx].astChanInfo[u32ChnIdx].stChnBaseRwSem);
                MI_ASSERT_FAIL("ao_api.c", 2842, (ret == CAM_OS_OK));
                {
                    CamOsRet_e ret = CamOsRwsemInit(&_gastAoDevInfoUsr[u32DevIdx].astChanInfo[u32ChnIdx].stChnControlRwSem);
                    MI_ASSERT_FAIL("ao_api.c", 2843, (ret == CAM_OS_OK));
                }
                {
                    CamOsRet_e ret = CamOsRwsemInit(&_gastAoDevInfoUsr[u32DevIdx].astChanInfo[u32ChnIdx].stChnAlgorithmRwSem);
                    MI_ASSERT_FAIL("ao_api.c", 2844, (ret == CAM_OS_OK));
                }
            }
        }
        bInitLock = 1;
    }
}

MI_S32 MI_AO_SetPubAttr(MI_AUDIO_DEV AoDevId, MI_AUDIO_Attr_t *pstAttr)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_AO_SetPubAttr_t stSetPubAttr;

    _MI_AO_InitLock();
    MI_ASSERT_FAIL("ao_api.c", 2862, (AoDevId >= 0));
    MI_ASSERT_FAIL("ao_api.c", 2862, (AoDevId < _MI_AO_GetDevNumOfChip()));
    MI_ASSERT_FAIL("ao_api.c", 2863, (0 != pstAttr));
    CamOsRwsemDownWrite(&_gastAoDevInfoUsr[AoDevId].stDevRwSem);
    if (_gastAoDevInfoUsr[AoDevId].bDevEnable == 1)
    {
        DBG_ERR(2869, "Dev%d has been already enbale device!!!\n", AoDevId);
        s32Ret = MI_AO_ERR_NOT_PERM;
    }
    else if (pstAttr->eSamplerate != E_MI_AUDIO_SAMPLE_RATE_8000 && pstAttr->eSamplerate != E_MI_AUDIO_SAMPLE_RATE_11025 && pstAttr->eSamplerate != E_MI_AUDIO_SAMPLE_RATE_12000 && pstAttr->eSamplerate != E_MI_AUDIO_SAMPLE_RATE_16000 && pstAttr->eSamplerate != E_MI_AUDIO_SAMPLE_RATE_22050 && pstAttr->eSamplerate != E_MI_AUDIO_SAMPLE_RATE_24000 && pstAttr->eSamplerate != E_MI_AUDIO_SAMPLE_RATE_32000 && pstAttr->eSamplerate != E_MI_AUDIO_SAMPLE_RATE_44100 && pstAttr->eSamplerate != E_MI_AUDIO_SAMPLE_RATE_48000 && pstAttr->eSamplerate != E_MI_AUDIO_SAMPLE_RATE_96000)
    {
        DBG_ERR(2886, "Invalid sample rate!!!\n");
        s32Ret = MI_AO_ERR_ILLEGAL_PARAM;
    }
    else if (pstAttr->eSamplerate == E_MI_AUDIO_SAMPLE_RATE_96000)
    {
        DBG_ERR(2893, "This chip not support 96K sample rate!!!\n");
        s32Ret = MI_AO_ERR_ILLEGAL_PARAM;
    }
    else if (pstAttr->eBitwidth != E_MI_AUDIO_BIT_WIDTH_16)
    {
        DBG_ERR(2900, "Invalid bit width!!!\n");
        s32Ret = MI_AO_ERR_ILLEGAL_PARAM;
    }
    else if (pstAttr->u32PtNumPerFrm == 0 || pstAttr->u32PtNumPerFrm > pstAttr->eSamplerate)
    {
        DBG_ERR(2907, "Invalid PtNum!!!\n");
        s32Ret = MI_AO_ERR_ILLEGAL_PARAM;
    }
    else if (AoDevId == 1 && pstAttr->eWorkmode != E_MI_AUDIO_MODE_I2S_MASTER && pstAttr->eWorkmode != E_MI_AUDIO_MODE_I2S_SLAVE && pstAttr->eWorkmode != E_MI_AUDIO_MODE_TDM_MASTER && pstAttr->eWorkmode != E_MI_AUDIO_MODE_TDM_SLAVE)
    {
        DBG_ERR(2919, "Invalid I2S Mode!!!\n");
        s32Ret = MI_AO_ERR_ILLEGAL_PARAM;
    }
    else
    {
        memset(&stSetPubAttr, 0, sizeof(MI_AO_SetPubAttr_t));
        stSetPubAttr.AoDevId = AoDevId;
        memcpy(&stSetPubAttr.stPubAttr, pstAttr, sizeof(MI_AUDIO_Attr_t));
        s32Ret = MI_SYSCALL(MI_AO_SET_PUB_ATTR, &stSetPubAttr);
        if (s32Ret == MI_SUCCESS)
        {
            memcpy(&_gastAoDevInfoUsr[AoDevId].stDevAttr, pstAttr, sizeof(MI_AUDIO_Attr_t));
            _gastAoDevInfoUsr[AoDevId].bDevAttrSet = 1;
        }
        else if (_MI_PRINT_GetDebugLevel("ao") != 0)
        {
            printf("\033[1;31m[MI ERR ]: %s[%d]: ", __FUNCTION__, 2938);
            printf("Dev%d failed to set pub attr!!! error number:0x%x!!!\n", AoDevId, s32Ret);
            printf("\033[0m");
            goto out;
        }
    }
out:
    CamOsRwsemUpWrite(&_gastAoDevInfoUsr[AoDevId].stDevRwSem);
    return s32Ret;
}

MI_S32 MI_AO_GetPubAttr(MI_AUDIO_DEV AoDevId, MI_AUDIO_Attr_t *pstAttr)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_AO_GetPubAttr_t stGetPubAttr;

    _MI_AO_InitLock();
    MI_ASSERT_FAIL("ao_api.c", 2954, (AoDevId >= 0));
    MI_ASSERT_FAIL("ao_api.c", 2954, (AoDevId < _MI_AO_GetDevNumOfChip()));
    MI_ASSERT_FAIL("ao_api.c", 2955, (0 != pstAttr));
    CamOsRwsemDownRead(&_gastAoDevInfoUsr[AoDevId].stDevRwSem);
    memset(&stGetPubAttr, 0, sizeof(MI_AO_GetPubAttr_t));
    stGetPubAttr.AoDevId = AoDevId;
    s32Ret = MI_SYSCALL(MI_AO_GET_PUB_ATTR, &stGetPubAttr);
    if (s32Ret == MI_SUCCESS)
    {
        memcpy(pstAttr, &stGetPubAttr.stPubAttr, sizeof(MI_AUDIO_Attr_t));
    }
    else DBG_ERR(2969, "Dev%d failed to get pub attr!!! error number:0x%x!!!\n", AoDevId, s32Ret);
    CamOsRwsemUpRead(&_gastAoDevInfoUsr[AoDevId].stDevRwSem);
    return s32Ret;
}

MI_S32 MI_AO_Enable(MI_AUDIO_DEV AoDevId)
{
    MI_S32 s32Ret = MI_SUCCESS;

    MI_ASSERT_FAIL("ao_api.c", 2981, (AoDevId >= 0));
    MI_ASSERT_FAIL("ao_api.c", 2981, (AoDevId < _MI_AO_GetDevNumOfChip()));
    CamOsRwsemDownWrite(&_gastAoDevInfoUsr[AoDevId].stDevRwSem);
    if (_gastAoDevInfoUsr[AoDevId].bDevAttrSet != 1)
    {
        DBG_ERR(2987, "Dev%d has not be set pub attribute.\n", AoDevId);
        s32Ret = MI_AO_ERR_NOT_CONFIG;
    }
    else if (_gastAoDevInfoUsr[AoDevId].bDevEnable == 1)
    {
        s32Ret = 0;
    }
    else
    {
        s32Ret = MI_SYSCALL(MI_AO_ENABLE, &AoDevId);
        if (s32Ret == MI_SUCCESS)
        {
            _gastAoDevInfoUsr[AoDevId].bDevEnable = 1;
        }
        else if (_MI_PRINT_GetDebugLevel("ao") != 0)
        {
            printf("\033[1;31m[MI ERR ]: %s[%d]: ", __FUNCTION__, 3006);
            printf("Dev%d failed to enable!!! error number:0x%x!!!\n", AoDevId, s32Ret);
            printf("\033[0m");
            goto out;
        }
    }
out:
    CamOsRwsemUpWrite(&_gastAoDevInfoUsr[AoDevId].stDevRwSem);
    return s32Ret;
}

MI_S32 MI_AO_Disable(MI_AUDIO_DEV AoDevId)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_U32 u32ChnIdx;

    MI_ASSERT_FAIL("ao_api.c", 3030, (AoDevId >= 0));
    MI_ASSERT_FAIL("ao_api.c", 3030, (AoDevId < _MI_AO_GetDevNumOfChip()));
    CamOsRwsemDownWrite(&_gastAoDevInfoUsr[AoDevId].stDevRwSem);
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
                DBG_ERR(3045, "Dev%d Chn%d is enable.\n", AoDevId, u32ChnIdx);
                s32Ret = MI_AO_ERR_BUSY;
                goto out;
            }
        }
        s32Ret = MI_SYSCALL(MI_AO_DISABLE, &AoDevId);
        if (s32Ret == MI_SUCCESS)
        {
            _gastAoDevInfoUsr[AoDevId].bDevEnable = 0;
            goto out;
        }
    }
out:
    CamOsRwsemUpWrite(&_gastAoDevInfoUsr[AoDevId].stDevRwSem);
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

    MI_ASSERT_FAIL("ao_api.c", 3075, (AoDevId >= 0));
    MI_ASSERT_FAIL("ao_api.c", 3075, (AoDevId < _MI_AO_GetDevNumOfChip()));
    MI_ASSERT_FAIL("ao_api.c", 3076, (AoChn >= 0));
    MI_ASSERT_FAIL("ao_api.c", 3076, (AoChn < (2)));
    CamOsRwsemDownRead(&_gastAoDevInfoUsr[AoDevId].stDevRwSem);
    CamOsRwsemDownWrite(&_gastAoDevInfoUsr[AoDevId].astChanInfo[AoChn].stChnBaseRwSem);
    if (_gastAoDevInfoUsr[AoDevId].bDevEnable != 1)
    {
        DBG_ERR(3083, "Dev%d has not been enabled.\n", AoDevId);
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
                DBG_ERR(3166, "Enable chn fail!!!\n");
            }
            else
            {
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
        }
        else if (_MI_PRINT_GetDebugLevel("ao") != 0)
        {
            printf("\033[1;31m[MI ERR ]: %s[%d]: ", __FUNCTION__, 3185);
            printf("Dev%d Chn%d failed to enable channel!!! error number:0x%x!!!\n", AoDevId, AoChn, s32Ret);
            printf("\033[0m");
            goto out;
        }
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
            DBG_ERR(3198, "Dev%d Chn%d failed to disable channel in impl!!! error number:0x%x!!!\n", AoDevId, AoChn, s32Err);
        }
    }
    CamOsRwsemUpWrite(&_gastAoDevInfoUsr[AoDevId].astChanInfo[AoChn].stChnBaseRwSem);
    CamOsRwsemUpRead(&_gastAoDevInfoUsr[AoDevId].stDevRwSem);
    return s32Ret;
}

MI_S32 MI_AO_DisableChn(MI_AUDIO_DEV AoDevId, MI_AO_CHN AoChn)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_AO_DisableChn_t stDisableChn;

    MI_ASSERT_FAIL("ao_api.c", 3213, (AoDevId >= 0));
    MI_ASSERT_FAIL("ao_api.c", 3213, (AoDevId < _MI_AO_GetDevNumOfChip()));
    MI_ASSERT_FAIL("ao_api.c", 3214, (AoChn >= 0));
    MI_ASSERT_FAIL("ao_api.c", 3214, (AoChn < (2)));
    CamOsRwsemDownRead(&_gastAoDevInfoUsr[AoDevId].stDevRwSem);
    CamOsRwsemDownWrite(&_gastAoDevInfoUsr[AoDevId].astChanInfo[AoChn].stChnBaseRwSem);
    if (_gastAoDevInfoUsr[AoDevId].bDevEnable != 1)
    {
        DBG_ERR(3221, "Dev%d has not been enabled.\n", AoDevId);
        s32Ret = MI_AO_ERR_NOT_ENABLED;
    }
    else if (_gastAoDevInfoUsr[AoDevId].astChanInfo[AoChn].bChanEnable == 0)
    {
        s32Ret = 0;
    }
    else
    {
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
        else if (_MI_PRINT_GetDebugLevel("ao") != 0)
        {
            printf("\033[1;31m[MI ERR ]: %s[%d]: ", __FUNCTION__, 3277);
            printf("Dev%d Chn%d failed to disable channel!!! error number:0x%x!!!\n", AoDevId, AoChn, s32Ret);
            printf("\033[0m");
            goto out;
        }
    }
out:
    CamOsRwsemUpWrite(&_gastAoDevInfoUsr[AoDevId].astChanInfo[AoChn].stChnBaseRwSem);
    CamOsRwsemUpRead(&_gastAoDevInfoUsr[AoDevId].stDevRwSem);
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
    MI_BOOL bGetChnAlgLock = 0;

    MI_ASSERT_FAIL("ao_api.c", 3328, (AoDevId >= 0));
    MI_ASSERT_FAIL("ao_api.c", 3328, (AoDevId < _MI_AO_GetDevNumOfChip()));
    MI_ASSERT_FAIL("ao_api.c", 3329, (AoChn >= 0));
    MI_ASSERT_FAIL("ao_api.c", 3329, (AoChn < (2)));
    MI_ASSERT_FAIL("ao_api.c", 3330, (0 != pstData));
    CamOsRwsemDownRead(&_gastAoDevInfoUsr[AoDevId].stDevRwSem);
    CamOsRwsemDownRead(&_gastAoDevInfoUsr[AoDevId].astChanInfo[AoChn].stChnBaseRwSem);
    if (_gastAoDevInfoUsr[AoDevId].bDevEnable != 1)
    {
        s32Ret = MI_AO_ERR_NOT_ENABLED;
        DBG_ERR(3339, "Dev is disable!!!\n");
    }
    else
    {
        if (_gastAoDevInfoUsr[AoDevId].astChanInfo[AoChn].bChanEnable != 1)
        {
            s32Ret = MI_AO_ERR_NOT_ENABLED;
            DBG_ERR(3346, "Chn is disable!!!\n");
            goto out2;
        }
        if (pstData->u32Len == 0 || pstData->u32Len > 51200)
        {
            DBG_ERR(3352, "pstData->u32Len is error, pstData->u32Len[%d], range(0,%d].\n", pstData->u32Len, 51200);
            s32Ret = MI_AO_ERR_ILLEGAL_PARAM;
            goto out2;
        }
        if (s32MilliSec < 0 && s32MilliSec != -1)
        {
            DBG_ERR(3360, "The timeout param is illegal!!!!\n");
            s32Ret = MI_AO_ERR_ILLEGAL_PARAM;
            goto out2;
        }
        u32LenPerChanl = pstData->u32Len;
        pstData->eBitwidth = _gastAoDevInfoUsr[AoDevId].stDevAttr.eBitwidth;
        pstData->eSoundmode = _gastAoDevInfoUsr[AoDevId].stDevAttr.eSoundmode;
        pstChnOutputQueue = &_gastAoDevInfoUsr[AoDevId].astChanInfo[AoChn].stChnOutputQueue;
        if (s32MilliSec == -1)
        {
            bBlockEndless = 1;
        }
        else
        {
            if (s32MilliSec < 0)
            {
                DBG_ERR(3379, "The timeour param is illegal!!!\n");
                s32Ret = MI_AO_ERR_ILLEGAL_PARAM;
                goto out2;
            }
            if (s32MilliSec == 0)
            {
                bBlockEndless = 0;
                s32CheckTimes = 0;
            }
            else if (s32MilliSec <= 19)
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
        CamOsRwsemDownRead(&_gastAoDevInfoUsr[AoDevId].astChanInfo[AoChn].stChnAlgorithmRwSem);
        bGetChnAlgLock = 1;
        bResampleEnable = _gastAoDevInfoUsr[AoDevId].astChanInfo[AoChn].bResampleEnable;
        bAdecEnable = _gastAoDevInfoUsr[AoDevId].astChanInfo[AoChn].bAdecEnable;
        bVqeEnable = _gastAoDevInfoUsr[AoDevId].astChanInfo[AoChn].bVqeEnable;
        pstAdecInputQueue = &_gastAoDevInfoUsr[AoDevId].astChanInfo[AoChn].stAdecInputQueue;
        pstSrcInputQueue = &_gastAoDevInfoUsr[AoDevId].astChanInfo[AoChn].stSrcInputQueue;
        pstVqeInputQueue = &_gastAoDevInfoUsr[AoDevId].astChanInfo[AoChn].stVqeInputQueue;
        pstAoAdecInfo = &_gastAoDevInfoUsr[AoDevId].astChanInfo[AoChn].stAoAdecConfig;
        if (bAdecEnable != 0)
        {
            u32EstimatedAdecQueueSize = pstAdecInputQueue->s32Size + u32EstimatedTotalDataSize;
            if (u32EstimatedAdecQueueSize > pstAdecInputQueue->s32Max)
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
            if (u32EstimatedSrcQueueSize > pstSrcInputQueue->s32Max)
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
                    DBG_ERR(3490, "BitWidth is illegal = %u.\n", pstData->eBitwidth);
            }
            u16ChanlNum = _gastAoDevInfoUsr[AoDevId].stDevAttr.u32ChnCnt;
            s32GetSize = (s32BitwidthByte * u32SrcUnit) * u16ChanlNum;
            if (u32EstimatedSrcQueueSize >= s32GetSize)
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
            if (u32EstimatedVqeQueueSize > pstVqeInputQueue->s32Max)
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
                    DBG_ERR(3514, "BitWidth is illegal = %u.\n", pstData->eBitwidth);
            }
            u16ChanlNum = _gastAoDevInfoUsr[AoDevId].stDevAttr.u32ChnCnt;
            s32GetSize = (s32BitwidthByte * 128) * u16ChanlNum;
            u32EstimatedTotalDataSize = (u32EstimatedVqeQueueSize / s32GetSize) * s32GetSize;
        }
        u32EstimatedChnQueueSize = pstChnOutputQueue->s32Size + u32EstimatedTotalDataSize;
        if (u32EstimatedChnQueueSize > pstChnOutputQueue->s32Max)
        {
            bNoBuff = 1;
            u32EstimatedChnQueueSize = pstChnOutputQueue->s32Size;
        }
        u32EstimatedTotalDataSize = u32EstimatedChnQueueSize;
        while (bBlockEndless != 0 || s32CheckTimes-- >= 0)
        {
            s32Ret = MI_AO_QueryChnStat(AoDevId, AoChn, &stStatus);
            if (s32Ret != MI_SUCCESS) goto out2;
            if (u16ChanlNum == 1)
            {
                if (((u32EstimatedTotalDataSize + 64) * 2) >= stStatus.u32ChnTotalNum)
                {
                    DBG_ERR(3549, "Need size[%d] > total Dma buffer size[%d].\n", (u32EstimatedTotalDataSize + 64) * 2, stStatus.u32ChnTotalNum);
                    s32Ret = MI_AO_ERR_NOBUF;
                    goto out2;
                }
                if (((u32EstimatedTotalDataSize + 64) * 2) >= stStatus.u32ChnFreeNum)
                {
                    if (bBlockEndless != 0 && _gastAoDevInfoUsr[AoDevId].astChanInfo[AoChn].bChanPause != 0)
                    {
                        s32Ret = MI_AO_ERR_NOBUF;
                        goto out2;
                    }
                    bHaveEnoughSize = 0;
                    if (s32CheckTimes < 0)
                    {
                        continue;
                    }
                    _MI_AO_mSleep(20);
                    continue;
                }
                bHaveEnoughSize = 1;
                break;
            }
            if ((u32EstimatedTotalDataSize + 128) >= stStatus.u32ChnTotalNum)
            {
                DBG_ERR(3579, "Need size[%d] > total Dma buffer size[%d].\n", u32EstimatedTotalDataSize + 128, stStatus.u32ChnTotalNum);
                s32Ret = MI_AO_ERR_NOBUF;
                goto out2;
            }
            if ((u32EstimatedTotalDataSize + 128) >= stStatus.u32ChnFreeNum)
            {
                if (bBlockEndless != 0 && _gastAoDevInfoUsr[AoDevId].astChanInfo[AoChn].bChanPause != 0)
                {
                    s32Ret = MI_AO_ERR_NOBUF;
                    goto out2;
                }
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
            goto out2;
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
                DBG_WRN(3686, "_MI_AO_DoAdec failed\n");
                goto out2;
            }
        }
        else
        {
            if (bAdecEnable != 0 && bVqeEnable != 0)
            {
                s32Ret = _MI_AO_DoAdec(AoDevId, AoChn, pstAdecInputQueue, pstVqeInputQueue, pstAoAdecInfo);
                if (s32Ret == MI_SUCCESS) goto out;
                DBG_WRN(3695, "_MI_AO_DoAdec failed\n");
                goto out2;
            }
            if (bAdecEnable != 0)
            {
                s32Ret = _MI_AO_DoAdec(AoDevId, AoChn, pstAdecInputQueue, pstChnOutputQueue, pstAoAdecInfo);
                if (s32Ret != MI_SUCCESS)
                {
                    DBG_WRN(3704, "_MI_AO_DoAdec failed\n");
                    goto out2;
                }
            }
        }
out:
        if (bResampleEnable != 0 && bVqeEnable != 0)
        {
            s32Ret = _MI_AO_DoSrc(AoDevId, AoChn, pstData, pstSrcInputQueue, pstVqeInputQueue);
            if (s32Ret != MI_SUCCESS)
            {
                DBG_WRN(3714, "_MI_AO_DoSrc failed\n");
                goto out2;
            }
        }
        else if (bResampleEnable != 0)
        {
            s32Ret = _MI_AO_DoSrc(AoDevId, AoChn, pstData, pstSrcInputQueue, pstChnOutputQueue);
            if (s32Ret != MI_SUCCESS)
            {
                DBG_WRN(3723, "_MI_AO_DoSrc failed\n");
                goto out2;
            }
        }
        if (bVqeEnable != 0)
        {
            s32Ret = _MI_AO_DoVqe(AoDevId, AoChn, pstData, pstVqeInputQueue, pstChnOutputQueue);
            if (s32Ret != MI_SUCCESS)
            {
                DBG_WRN(3733, "_MI_AO_DoVqe failed\n");
                goto out2;
            }
        }
        CamOsRwsemUpRead(&_gastAoDevInfoUsr[AoDevId].astChanInfo[AoChn].stChnAlgorithmRwSem);
        bGetChnAlgLock = 0;
        s32Ret = _MI_AO_SendToChnInputPort(AoDevId, AoChn, pstChnOutputQueue, pstData, 0, 1);
        if (s32Ret != MI_SUCCESS) goto out2;
        if (bNoBuff == 0) goto out2;
        s32Ret = MI_AO_ERR_NOBUF;
        goto out2;
    }
    goto out2;
out2:
    if (bGetChnAlgLock != 0)
    {
        CamOsRwsemUpRead(&_gastAoDevInfoUsr[AoDevId].astChanInfo[AoChn].stChnAlgorithmRwSem);
    }
    CamOsRwsemUpRead(&_gastAoDevInfoUsr[AoDevId].astChanInfo[AoChn].stChnBaseRwSem);
    CamOsRwsemUpRead(&_gastAoDevInfoUsr[AoDevId].stDevRwSem);
    return s32Ret;
}

MI_S32 MI_AO_PauseChn(MI_AUDIO_DEV AoDevId, MI_AO_CHN AoChn)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_AO_PauseChn_t stPauseChn;

    MI_ASSERT_FAIL("ao_api.c", 3774, (AoDevId >= 0));
    MI_ASSERT_FAIL("ao_api.c", 3774, (AoDevId < _MI_AO_GetDevNumOfChip()));
    MI_ASSERT_FAIL("ao_api.c", 3775, (AoChn >= 0));
    MI_ASSERT_FAIL("ao_api.c", 3775, (AoChn < (2)));
    CamOsRwsemDownRead(&_gastAoDevInfoUsr[AoDevId].stDevRwSem);
    CamOsRwsemDownRead(&_gastAoDevInfoUsr[AoDevId].astChanInfo[AoChn].stChnBaseRwSem);
    CamOsRwsemDownWrite(&_gastAoDevInfoUsr[AoDevId].astChanInfo[AoChn].stChnControlRwSem);
    if (_gastAoDevInfoUsr[AoDevId].bDevEnable != 1)
    {
        DBG_ERR(3783, "Dev%d has not been enabled.\n", AoDevId);
        s32Ret = MI_AO_ERR_NOT_ENABLED;
    }
    else if (_gastAoDevInfoUsr[AoDevId].astChanInfo[AoChn].bChanEnable != 1)
    {
        DBG_ERR(3790, "Dev%d Chn%d has not been enabled.\n", AoDevId, AoChn);
        s32Ret = MI_AO_ERR_NOT_ENABLED;
    }
    else if (_gastAoDevInfoUsr[AoDevId].astChanInfo[AoChn].bChanPause == 1)
    {
        DBG_ERR(3797, "Dev%d Chn%d has been paused.\n", AoDevId, AoChn);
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
            DBG_ERR(3809, "Dev%d Chn%d failed to pause chn!!! error number:0x%x!!!\n", AoDevId, AoChn, s32Ret);
        }
        else
        {
            _gastAoDevInfoUsr[AoDevId].astChanInfo[AoChn].bChanPause = 1;
        }
    }
    CamOsRwsemUpWrite(&_gastAoDevInfoUsr[AoDevId].astChanInfo[AoChn].stChnControlRwSem);
    CamOsRwsemUpRead(&_gastAoDevInfoUsr[AoDevId].astChanInfo[AoChn].stChnBaseRwSem);
    CamOsRwsemUpRead(&_gastAoDevInfoUsr[AoDevId].stDevRwSem);
    return s32Ret;
}

MI_S32 MI_AO_ResumeChn(MI_AUDIO_DEV AoDevId, MI_AO_CHN AoChn)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_AO_ResumeChn_t stResumeChn;

    MI_ASSERT_FAIL("ao_api.c", 3830, (AoDevId >= 0));
    MI_ASSERT_FAIL("ao_api.c", 3830, (AoDevId < _MI_AO_GetDevNumOfChip()));
    MI_ASSERT_FAIL("ao_api.c", 3831, (AoChn >= 0));
    MI_ASSERT_FAIL("ao_api.c", 3831, (AoChn < (2)));
    CamOsRwsemDownRead(&_gastAoDevInfoUsr[AoDevId].stDevRwSem);
    CamOsRwsemDownRead(&_gastAoDevInfoUsr[AoDevId].astChanInfo[AoChn].stChnBaseRwSem);
    CamOsRwsemDownWrite(&_gastAoDevInfoUsr[AoDevId].astChanInfo[AoChn].stChnControlRwSem);
    if (_gastAoDevInfoUsr[AoDevId].bDevEnable != 1)
    {
        DBG_ERR(3839, "Dev%d has not been enabled.\n", AoDevId);
        s32Ret = MI_AO_ERR_NOT_ENABLED;
    }
    else if (_gastAoDevInfoUsr[AoDevId].astChanInfo[AoChn].bChanEnable != 1)
    {
        DBG_ERR(3846, "Dev%d Chn%d has not been enabled.\n", AoDevId, AoChn);
        s32Ret = MI_AO_ERR_NOT_ENABLED;
    }
    else if (_gastAoDevInfoUsr[AoDevId].astChanInfo[AoChn].bChanPause == 0)
    {
        DBG_ERR(3853, "Dev%d Chn%d has been resumed.\n", AoDevId, AoChn);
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
            DBG_ERR(3864, "Dev%d Chn%d failed to resume chn!!! error number:0x%x!!!\n", AoDevId, AoChn, s32Ret);
        }
        else
        {
            _gastAoDevInfoUsr[AoDevId].astChanInfo[AoChn].bChanPause = 0;
        }
    }
    CamOsRwsemUpWrite(&_gastAoDevInfoUsr[AoDevId].astChanInfo[AoChn].stChnControlRwSem);
    CamOsRwsemUpRead(&_gastAoDevInfoUsr[AoDevId].astChanInfo[AoChn].stChnBaseRwSem);
    CamOsRwsemUpRead(&_gastAoDevInfoUsr[AoDevId].stDevRwSem);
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

    MI_ASSERT_FAIL("ao_api.c", 3889, (AoDevId >= 0));
    MI_ASSERT_FAIL("ao_api.c", 3889, (AoDevId < _MI_AO_GetDevNumOfChip()));
    MI_ASSERT_FAIL("ao_api.c", 3890, (AoChn >= 0));
    MI_ASSERT_FAIL("ao_api.c", 3890, (AoChn < (2)));
    CamOsRwsemDownRead(&_gastAoDevInfoUsr[AoDevId].stDevRwSem);
    CamOsRwsemDownRead(&_gastAoDevInfoUsr[AoDevId].astChanInfo[AoChn].stChnBaseRwSem);
    CamOsRwsemDownWrite(&_gastAoDevInfoUsr[AoDevId].astChanInfo[AoChn].stChnAlgorithmRwSem);
    if (_gastAoDevInfoUsr[AoDevId].bDevEnable != 1)
    {
        DBG_ERR(3898, "Dev%d has not been enabled.\n", AoDevId);
        s32Ret = MI_AO_ERR_NOT_ENABLED;
    }
    else if (_gastAoDevInfoUsr[AoDevId].astChanInfo[AoChn].bChanEnable != 1)
    {
        DBG_ERR(3905, "Dev%d Chn%d has not been enabled.\n", AoDevId, AoChn);
        s32Ret = MI_AO_ERR_NOT_ENABLED;
    }
    else
    {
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
        else if (_MI_PRINT_GetDebugLevel("ao") != 0)
        {
            printf("\033[1;31m[MI ERR ]: %s[%d]: ", __FUNCTION__, 3928);
            printf("Dev%d Chn%d failed to clear chn buffer!!! error number:0x%x!!!\n", AoDevId, AoChn, s32Ret);
            printf("\033[0m");
            goto out;
        }
    }
out:
    CamOsRwsemUpWrite(&_gastAoDevInfoUsr[AoDevId].astChanInfo[AoChn].stChnAlgorithmRwSem);
    CamOsRwsemUpRead(&_gastAoDevInfoUsr[AoDevId].astChanInfo[AoChn].stChnBaseRwSem);
    CamOsRwsemUpRead(&_gastAoDevInfoUsr[AoDevId].stDevRwSem);
    return s32Ret;
}

MI_S32 MI_AO_QueryChnStat(MI_AUDIO_DEV AoDevId, MI_AO_CHN AoChn, MI_AO_ChnState_t *pstStatus)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_AO_QueryChnStat_t stQueryChnStat;

    MI_ASSERT_FAIL("ao_api.c", 3944, (AoDevId >= 0));
    MI_ASSERT_FAIL("ao_api.c", 3944, (AoDevId < _MI_AO_GetDevNumOfChip()));
    MI_ASSERT_FAIL("ao_api.c", 3945, (AoChn >= 0));
    MI_ASSERT_FAIL("ao_api.c", 3945, (AoChn < (2)));
    MI_ASSERT_FAIL("ao_api.c", 3946, (0 != pstStatus));
    if (_gastAoDevInfoUsr[AoDevId].bDevEnable != 1)
    {
        DBG_ERR(3950, "Dev%d has not been enabled.\n", AoDevId);
        s32Ret = MI_AO_ERR_NOT_ENABLED;
    }
    else if (_gastAoDevInfoUsr[AoDevId].astChanInfo[AoChn].bChanEnable != 1)
    {
        DBG_ERR(3957, "Dev%d Chn%d has not been enabled.\n", AoDevId, AoChn);
        s32Ret = MI_AO_ERR_NOT_ENABLED;
    }
    else
    {
        memset(&stQueryChnStat, 0, sizeof(MI_AO_QueryChnStat_t));
        stQueryChnStat.AoDevId = AoDevId;
        stQueryChnStat.AoChn = AoChn;
        s32Ret = MI_SYSCALL(MI_AO_QUERY_CHN_STAT, &stQueryChnStat);
        if (s32Ret == MI_SUCCESS)
        {
            memcpy(pstStatus, &stQueryChnStat.stStatus, sizeof(MI_AO_ChnState_t));
        }
        else if (_MI_PRINT_GetDebugLevel("ao") != 0)
        {
            printf("\033[1;31m[MI ERR ]: %s[%d]: ", __FUNCTION__, 3973);
            printf("Dev%d Chn%d failed to get dma buffer info!!! error number:0x%x!!!\n", AoDevId, AoChn, s32Ret);
            printf("\033[0m");
            goto out;
        }
    }
out:
    return s32Ret;
}

MI_S32 MI_AO_SetVolume(MI_AUDIO_DEV AoDevId, MI_S32 s32VolumeDb)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_AO_SetVolume_t stSetVolume;

    MI_ASSERT_FAIL("ao_api.c", 3992, (AoDevId >= 0));
    MI_ASSERT_FAIL("ao_api.c", 3992, (AoDevId < _MI_AO_GetDevNumOfChip()));
    if (s32VolumeDb > 30 || s32VolumeDb < -60)
    {
        DBG_ERR(4020, "s32VolumeDb is out of range!!!\n Ao [-60, 30].\n");
        s32Ret = MI_AO_ERR_ILLEGAL_PARAM;
    }
    else
    {
        memset(&stSetVolume, 0, sizeof(MI_AO_SetVolume_t));
        stSetVolume.AoDevId = AoDevId;
        stSetVolume.s32VolumeDb = s32VolumeDb;
        s32Ret = MI_SYSCALL(MI_AO_SET_VOLUME, &stSetVolume);
        if (s32Ret != MI_SUCCESS && _MI_PRINT_GetDebugLevel("ao") != 0)
        {
            printf("\033[1;31m[MI ERR ]: %s[%d]: ", __FUNCTION__, 4031);
            printf("Dev%d failed to set valume!!! error number:0x%x!!!\n", AoDevId, s32Ret);
            printf("\033[0m");
            goto out;
        }
    }
out:
    return s32Ret;
}

MI_S32 MI_AO_GetVolume(MI_AUDIO_DEV AoDevId, MI_S32 *ps32VolumeDb)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_AO_GetVolume_t stGetVolume;

    MI_ASSERT_FAIL("ao_api.c", 4045, (AoDevId >= 0));
    MI_ASSERT_FAIL("ao_api.c", 4045, (AoDevId < _MI_AO_GetDevNumOfChip()));
    MI_ASSERT_FAIL("ao_api.c", 4046, (0 != ps32VolumeDb));
    memset(&stGetVolume, 0, sizeof(MI_AO_GetVolume_t));
    stGetVolume.AoDevId = AoDevId;
    s32Ret = MI_SYSCALL(MI_AO_GET_VOLUME, &stGetVolume);
    if (s32Ret == MI_SUCCESS)
    {
        *ps32VolumeDb = stGetVolume.s32VolumeDb;
    }
    else DBG_ERR(4068, "Dev%d failed to get valume!!! error number:0x%x!!!\n", AoDevId, s32Ret);
    return s32Ret;
}

MI_S32 MI_AO_SetMute(MI_AUDIO_DEV AoDevId, MI_BOOL bEnable)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_AO_SetMute_t stSetMute;

    MI_ASSERT_FAIL("ao_api.c", 4083, (AoDevId >= 0));
    MI_ASSERT_FAIL("ao_api.c", 4083, (AoDevId < _MI_AO_GetDevNumOfChip()));
    CamOsRwsemDownRead(&_gastAoDevInfoUsr[AoDevId].stDevRwSem);
    if (_gastAoDevInfoUsr[AoDevId].bDevEnable != 1)
    {
        DBG_ERR(4089, "Dev%d has not been enabled.\n", AoDevId);
        s32Ret = MI_AO_ERR_NOT_ENABLED;
    }
    else
    {
        memset(&stSetMute, 0, sizeof(MI_AO_SetMute_t));
        stSetMute.AoDevId = AoDevId;
        stSetMute.bEnable = bEnable;
        s32Ret = MI_SYSCALL(MI_AO_SET_MUTE, &stSetMute);
        if (s32Ret != MI_SUCCESS && _MI_PRINT_GetDebugLevel("ao") != 0)
        {
            printf("\033[1;31m[MI ERR ]: %s[%d]: ", __FUNCTION__, 4101);
            printf("Dev%d failed to set mute!!! error number:0x%x!!!\n", AoDevId, s32Ret);
            printf("\033[0m");
            goto out;
        }
    }
out:
    CamOsRwsemUpRead(&_gastAoDevInfoUsr[AoDevId].stDevRwSem);
    return s32Ret;
}

MI_S32 MI_AO_GetMute(MI_AUDIO_DEV AoDevId, MI_BOOL *pbEnable)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_AO_GetMute_t stGetMute;

    MI_ASSERT_FAIL("ao_api.c", 4115, (AoDevId >= 0));
    MI_ASSERT_FAIL("ao_api.c", 4115, (AoDevId < _MI_AO_GetDevNumOfChip()));
    MI_ASSERT_FAIL("ao_api.c", 4116, (0 != pbEnable));
    CamOsRwsemDownRead(&_gastAoDevInfoUsr[AoDevId].stDevRwSem);
    if (_gastAoDevInfoUsr[AoDevId].bDevEnable != 1)
    {
        DBG_ERR(4122, "Dev%d has not been enabled.\n", AoDevId);
        s32Ret = MI_AO_ERR_NOT_ENABLED;
    }
    else
    {
        memset(&stGetMute, 0, sizeof(MI_AO_GetMute_t));
        stGetMute.AoDevId = AoDevId;
        s32Ret = MI_SYSCALL(MI_AO_GET_MUTE, &stGetMute);
        if (s32Ret == MI_SUCCESS)
        {
            *pbEnable = stGetMute.bEnable;
        }
        else if (_MI_PRINT_GetDebugLevel("ao") != 0)
        {
            printf("\033[1;31m[MI ERR ]: %s[%d]: ", __FUNCTION__, 4136);
            printf("Dev%d failed to get mute!!! error number:0x%x!!!\n", AoDevId, s32Ret);
            printf("\033[0m");
            goto out;
        }
    }
out:
    CamOsRwsemUpRead(&_gastAoDevInfoUsr[AoDevId].stDevRwSem);
    return s32Ret;
}

MI_S32 MI_AO_ClrPubAttr(MI_AUDIO_DEV AoDevId)
{
    MI_S32 s32Ret = MI_SUCCESS;

    MI_ASSERT_FAIL("ao_api.c", 4149, (AoDevId >= 0));
    MI_ASSERT_FAIL("ao_api.c", 4149, (AoDevId < _MI_AO_GetDevNumOfChip()));
    CamOsRwsemDownWrite(&_gastAoDevInfoUsr[AoDevId].stDevRwSem);
    if (_gastAoDevInfoUsr[AoDevId].bDevEnable != 0)
    {
        DBG_ERR(4155, "Dev%d has been enable!!!\n", AoDevId);
        s32Ret = MI_AO_ERR_NOT_ENABLED;
    }
    else
    {
        s32Ret = MI_SYSCALL(MI_AO_CLR_PUB_ATTR, &AoDevId);
        if (s32Ret != MI_SUCCESS && _MI_PRINT_GetDebugLevel("ao") != 0)
        {
            printf("\033[1;31m[MI ERR ]: %s[%d]: ", __FUNCTION__, 4163);
            printf("Dev%d failed to clear pub attr!!! error number:0x%x!!!\n", AoDevId, s32Ret);
            printf("\033[0m");
            goto out;
        }
    }
out:
    CamOsRwsemUpWrite(&_gastAoDevInfoUsr[AoDevId].stDevRwSem);
    return s32Ret;
}

MI_S32 MI_AO_GetAoStartPts(MI_AUDIO_DEV AoDevId, MI_U64 *pu64StartPts)
{
    DBG_ERR(4174, "This chip is not supported!!!\n");
    return MI_AO_ERR_NOT_SUPPORT;
}

MI_S32 MI_AO_ReadAoData(MI_AUDIO_DEV AoDevId, MI_U8 *pu8Buff, MI_U32 u32Count)
{
    DBG_ERR(4180, "This chip is not supported!!!\n");
    return MI_AO_ERR_NOT_SUPPORT;
}

MI_S32 MI_AO_LseekAoData(MI_AUDIO_DEV AoDevId, MI_S64 s64Offset, MI_S32 s32Origin)
{
    DBG_ERR(4186, "This chip is not supported!!!\n");
    return MI_AO_ERR_NOT_SUPPORT;
}

MI_S32 MI_AO_SetChnParam(MI_AUDIO_DEV AoDevId, MI_AO_CHN AoChn, MI_AO_ChnParam_t *pstChnParam)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_AO_SetChnParam_t stSetChnParam;
    MI_BOOL bEnableGainSetting = 0;

    MI_ASSERT_FAIL("ao_api.c", 4204, (AoDevId >= 0));
    MI_ASSERT_FAIL("ao_api.c", 4204, (AoDevId < _MI_AO_GetDevNumOfChip()));
    MI_ASSERT_FAIL("ao_api.c", 4205, (AoChn >= 0));
    MI_ASSERT_FAIL("ao_api.c", 4205, (AoChn < (2)));
    bEnableGainSetting = pstChnParam->stChnGain.bEnableGainSet;
    if (bEnableGainSetting == 1 && (pstChnParam->stChnGain.s16Gain < -60 || pstChnParam->stChnGain.s16Gain > 30))
    {
        DBG_ERR(4241, "Gain only support -60~30dB!!!\n");
        s32Ret = MI_AO_ERR_ILLEGAL_PARAM;
    }
    else
    {
        memset(&stSetChnParam, 0, sizeof(MI_AO_SetChnParam_t));
        stSetChnParam.AoDevId = AoDevId;
        stSetChnParam.AoChn = AoChn;
        memcpy(&stSetChnParam.stChnParam, pstChnParam, sizeof(MI_AO_ChnParam_t));
        s32Ret = MI_SYSCALL(MI_AO_SET_CHN_PARAM, &stSetChnParam);
        if (s32Ret != MI_SUCCESS && _MI_PRINT_GetDebugLevel("ao") != 0)
        {
            printf("\033[1;31m[MI ERR ]: %s[%d]: ", __FUNCTION__, 4254);
            printf("Dev%d Chn%d failed to set channel paramter!!! error number:0x%x!!!\n", AoDevId, AoChn, s32Ret);
            printf("\033[0m");
            goto out;
        }
    }
out:
    return s32Ret;
}

MI_S32 MI_AO_GetChnParam(MI_AUDIO_DEV AoDevId, MI_AO_CHN AoChn, MI_AO_ChnParam_t *pstChnParam)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_AO_GetChnParam_t stGetChnParam;

    MI_ASSERT_FAIL("ao_api.c", 4270, (AoDevId >= 0));
    MI_ASSERT_FAIL("ao_api.c", 4270, (AoDevId < _MI_AO_GetDevNumOfChip()));
    MI_ASSERT_FAIL("ao_api.c", 4271, (AoChn >= 0));
    MI_ASSERT_FAIL("ao_api.c", 4271, (AoChn < (2)));
    MI_ASSERT_FAIL("ao_api.c", 4272, (0 != pstChnParam));
    memset(&stGetChnParam, 0, sizeof(MI_AO_GetChnParam_t));
    stGetChnParam.AoDevId = AoDevId;
    stGetChnParam.AoChn = AoChn;
    s32Ret = MI_SYSCALL(MI_AO_GET_CHN_PARAM, &stGetChnParam);
    if (s32Ret == MI_SUCCESS)
    {
        memcpy(pstChnParam, &stGetChnParam.stChnParam, sizeof(MI_AO_ChnParam_t));
    }
    else DBG_ERR(4288, "Dev%d Chn%d failed to get channel paramter!!! error number:0x%x!!!\n", AoDevId, AoChn, s32Ret);
    return s32Ret;
}

MI_S32 MI_AO_SetSrcGain(MI_AUDIO_DEV AoDevId, MI_S32 s32VolumeDb)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_AO_SetSrcGain_t stSetSrcGain;

    MI_ASSERT_FAIL("ao_api.c", 4302, (AoDevId >= 0));
    MI_ASSERT_FAIL("ao_api.c", 4302, (AoDevId < _MI_AO_GetDevNumOfChip()));
    CamOsRwsemDownRead(&_gastAoDevInfoUsr[AoDevId].stDevRwSem);
    if (_gastAoDevInfoUsr[AoDevId].bDevEnable != 1)
    {
        DBG_ERR(4308, "Dev%d has not been enabled.\n", AoDevId);
        s32Ret = MI_AO_ERR_NOT_ENABLED;
    }
    else if (s32VolumeDb > 30 || s32VolumeDb < -60)
    {
        DBG_ERR(4315, "s32VolumeDb is out of range!!!\n Ao [-60, 30].\n");
        s32Ret = MI_AO_ERR_ILLEGAL_PARAM;
    }
    else
    {
        memset(&stSetSrcGain, 0, sizeof(MI_AO_SetSrcGain_t));
        stSetSrcGain.AoDevId = AoDevId;
        stSetSrcGain.s32VolumeDb = s32VolumeDb;
        s32Ret = MI_SYSCALL(MI_AO_SET_SRC_GAIN, &stSetSrcGain);
        if (s32Ret != MI_SUCCESS && _MI_PRINT_GetDebugLevel("ao") != 0)
        {
            printf("\033[1;31m[MI ERR ]: %s[%d]: ", __FUNCTION__, 4326);
            printf("Dev%d failed to set src gain!!! error number:0x%x!!!\n", AoDevId, s32Ret);
            printf("\033[0m");
            goto out;
        }
    }
out:
    CamOsRwsemUpRead(&_gastAoDevInfoUsr[AoDevId].stDevRwSem);
    return s32Ret;
}

MI_S32 MI_AO_Init(void)
{
    return MI_SYSCALL_NULL(MI_AO_INIT);
}

MI_S32 MI_AO_DeInit(void)
{
    return MI_SYSCALL_NULL(MI_AO_DE_INIT);
}

MI_S32 MI_AO_EnableReSmp(MI_AUDIO_DEV AoDevId, MI_AO_CHN AoChn, MI_AUDIO_SampleRate_e eInSampleRate)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_AO_EnableReSmp_t stEnableResmp;
    MI_AO_DisableReSmp_t stDisableResmp;
    MI_BOOL bInitSuccess = 1;
    MI_S32 s32Err = 0;

    MI_ASSERT_FAIL("ao_api.c", 4371, (AoDevId >= 0));
    MI_ASSERT_FAIL("ao_api.c", 4371, (AoDevId < _MI_AO_GetDevNumOfChip()));
    MI_ASSERT_FAIL("ao_api.c", 4372, (AoChn >= 0));
    MI_ASSERT_FAIL("ao_api.c", 4372, (AoChn < (2)));
    MI_ASSERT_FAIL("ao_api.c", 4373, ((eInSampleRate == E_MI_AUDIO_SAMPLE_RATE_8000) || (eInSampleRate == E_MI_AUDIO_SAMPLE_RATE_16000) || (eInSampleRate == E_MI_AUDIO_SAMPLE_RATE_32000) || (eInSampleRate == E_MI_AUDIO_SAMPLE_RATE_48000)));
    CamOsRwsemDownRead(&_gastAoDevInfoUsr[AoDevId].stDevRwSem);
    CamOsRwsemDownRead(&_gastAoDevInfoUsr[AoDevId].astChanInfo[AoChn].stChnBaseRwSem);
    CamOsRwsemDownWrite(&_gastAoDevInfoUsr[AoDevId].astChanInfo[AoChn].stChnAlgorithmRwSem);
    if (_gastAoDevInfoUsr[AoDevId].stDevAttr.eSamplerate != E_MI_AUDIO_SAMPLE_RATE_8000 && _gastAoDevInfoUsr[AoDevId].stDevAttr.eSamplerate != E_MI_AUDIO_SAMPLE_RATE_16000 && _gastAoDevInfoUsr[AoDevId].stDevAttr.eSamplerate != E_MI_AUDIO_SAMPLE_RATE_32000 && _gastAoDevInfoUsr[AoDevId].stDevAttr.eSamplerate != E_MI_AUDIO_SAMPLE_RATE_48000)
    {
        DBG_ERR(4385, "Device Sample Rate is illegal = %u.\n", _gastAoDevInfoUsr[AoDevId].stDevAttr.eSamplerate);
        s32Ret = MI_AO_ERR_ILLEGAL_PARAM;
    }
    else if (eInSampleRate == _gastAoDevInfoUsr[AoDevId].stDevAttr.eSamplerate)
    {
        DBG_ERR(4392, "Don't need to resample!!!\n");
        s32Ret = MI_AO_ERR_ILLEGAL_PARAM;
    }
    else if (_gastAoDevInfoUsr[AoDevId].bDevEnable != 1)
    {
        DBG_ERR(4399, "Dev%d has not been enable!!!\n", AoDevId);
        s32Ret = MI_AO_ERR_NOT_ENABLED;
    }
    else if (_gastAoDevInfoUsr[AoDevId].astChanInfo[AoChn].bChanEnable != 1)
    {
        DBG_ERR(4406, "Dev%d Chn%d has not been enable!!!\n", AoDevId, AoChn);
        s32Ret = MI_AO_ERR_NOT_ENABLED;
    }
    else if (_gastAoDevInfoUsr[AoDevId].astChanInfo[AoChn].bResampleEnable == 1)
    {
        DBG_ERR(4413, "Dev%d Chn%d has been enable resample!!!\n", AoDevId, AoChn);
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
                    IaaSrc_Release(_gastAoDevInfoUsr[AoDevId].astChanInfo[AoChn].hSrcHandle);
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
        else if (_MI_PRINT_GetDebugLevel("ao") != 0)
        {
            printf("\033[1;31m[MI ERR ]: %s[%d]: ", __FUNCTION__, 4471);
            printf("Dev%d Chn%d failed to enable resample!!! error number:0x%x!!!\n", AoDevId, AoChn, s32Ret);
            printf("\033[0m");
            goto out;
        }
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
            DBG_ERR(4487, "Dev%d Chn%d failed to disable resample!!! error number:0x%x!!!\n", AoDevId, AoChn, s32Err);
        }
    }
    CamOsRwsemUpWrite(&_gastAoDevInfoUsr[AoDevId].astChanInfo[AoChn].stChnAlgorithmRwSem);
    CamOsRwsemUpRead(&_gastAoDevInfoUsr[AoDevId].astChanInfo[AoChn].stChnBaseRwSem);
    CamOsRwsemUpRead(&_gastAoDevInfoUsr[AoDevId].stDevRwSem);
    return s32Ret;
}

MI_S32 MI_AO_DisableReSmp(MI_AUDIO_DEV AoDevId, MI_AO_CHN AoChn)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_AO_DisableReSmp_t stDisableResmp;

    MI_ASSERT_FAIL("ao_api.c", 4510, (AoDevId >= 0));
    MI_ASSERT_FAIL("ao_api.c", 4510, (AoDevId < _MI_AO_GetDevNumOfChip()));
    MI_ASSERT_FAIL("ao_api.c", 4511, (AoChn >= 0));
    MI_ASSERT_FAIL("ao_api.c", 4511, (AoChn < (2)));
    CamOsRwsemDownRead(&_gastAoDevInfoUsr[AoDevId].stDevRwSem);
    CamOsRwsemDownRead(&_gastAoDevInfoUsr[AoDevId].astChanInfo[AoChn].stChnBaseRwSem);
    CamOsRwsemDownWrite(&_gastAoDevInfoUsr[AoDevId].astChanInfo[AoChn].stChnAlgorithmRwSem);
    if (_gastAoDevInfoUsr[AoDevId].bDevEnable != 1)
    {
        DBG_ERR(4519, "Dev%d has not been enabled.\n", AoDevId);
        s32Ret = MI_AO_ERR_NOT_ENABLED;
    }
    else if (_gastAoDevInfoUsr[AoDevId].astChanInfo[AoChn].bChanEnable != 1)
    {
        DBG_ERR(4526, "Dev%d Chn%d has not been enabled.\n", AoDevId, AoChn);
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
                IaaSrc_Release(_gastAoDevInfoUsr[AoDevId].astChanInfo[AoChn].hSrcHandle);
                _gastAoDevInfoUsr[AoDevId].astChanInfo[AoChn].hSrcHandle = NULL;
            }
            if (_gastAoDevInfoUsr[AoDevId].astChanInfo[AoChn].pSrcWorkingBuf != NULL)
            {
                CamOsMemRelease(_gastAoDevInfoUsr[AoDevId].astChanInfo[AoChn].pSrcWorkingBuf);
                _gastAoDevInfoUsr[AoDevId].astChanInfo[AoChn].pSrcWorkingBuf = NULL;
            }
            _MI_AO_CloseDumpFile(AoDevId, MI_AO_DUMP_RES);
            _gastAoDevInfoUsr[AoDevId].astChanInfo[AoChn].bResampleEnable = 0;
            goto out;
        }
    }
out:
    CamOsRwsemUpWrite(&_gastAoDevInfoUsr[AoDevId].astChanInfo[AoChn].stChnAlgorithmRwSem);
    CamOsRwsemUpRead(&_gastAoDevInfoUsr[AoDevId].astChanInfo[AoChn].stChnBaseRwSem);
    CamOsRwsemUpRead(&_gastAoDevInfoUsr[AoDevId].stDevRwSem);
    return s32Ret;
}

MI_S32 MI_AO_SetVqeAttr(MI_AUDIO_DEV AoDevId, MI_AO_CHN AoChn, MI_AO_VqeConfig_t *pstVqeConfig)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_AO_SetVqeAttr_t stSetVqeAttr;

    MI_ASSERT_FAIL("ao_api.c", 4595, (AoDevId >= 0));
    MI_ASSERT_FAIL("ao_api.c", 4595, (AoDevId < _MI_AO_GetDevNumOfChip()));
    MI_ASSERT_FAIL("ao_api.c", 4596, (AoChn >= 0));
    MI_ASSERT_FAIL("ao_api.c", 4596, (AoChn < (2)));
    MI_ASSERT_FAIL("ao_api.c", 4597, (0 != pstVqeConfig));
    CamOsRwsemDownRead(&_gastAoDevInfoUsr[AoDevId].stDevRwSem);
    CamOsRwsemDownRead(&_gastAoDevInfoUsr[AoDevId].astChanInfo[AoChn].stChnBaseRwSem);
    CamOsRwsemDownWrite(&_gastAoDevInfoUsr[AoDevId].astChanInfo[AoChn].stChnAlgorithmRwSem);
    if (_gastAoDevInfoUsr[AoDevId].bDevEnable != 1)
    {
        DBG_ERR(4637, "Dev%d has not been enabled.\n", AoDevId);
        s32Ret = MI_AO_ERR_NOT_ENABLED;
    }
    else if (_gastAoDevInfoUsr[AoDevId].astChanInfo[AoChn].bChanEnable != 1)
    {
        DBG_ERR(4644, "Dev%d Chn%d has not been enabled.\n", AoDevId, AoChn);
        s32Ret = MI_AO_ERR_NOT_ENABLED;
    }
    else if (_gastAoDevInfoUsr[AoDevId].astChanInfo[AoChn].bVqeEnable != 0)
    {
        DBG_ERR(4651, "Dev%d Chn%d has been enabled vqe.\n", AoDevId, AoChn);
        s32Ret = MI_AO_ERR_NOT_PERM;
    }
    else if (_gastAoDevInfoUsr[AoDevId].stDevAttr.eSamplerate != pstVqeConfig->s32WorkSampleRate)
    {
        DBG_ERR(4658, "Dev%d Chn%d Vqe worKing sample rate is deifferent from device sample rate.\n", AoDevId, AoChn);
        s32Ret = MI_AO_ERR_NOT_PERM;
    }
    else if (pstVqeConfig->bHpfOpen == 1 && pstVqeConfig->s32WorkSampleRate != 8000 && pstVqeConfig->s32WorkSampleRate != 16000)
    {
        DBG_ERR(4668, "Hpf only supports 8/16K sampling rate!!!\n");
        s32Ret = MI_AO_ERR_ILLEGAL_PARAM;
    }
    else
    {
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
        else if (_MI_PRINT_GetDebugLevel("ao") != 0)
        {
            printf("\033[1;31m[MI ERR ]: %s[%d]: ", __FUNCTION__, 4689);
            printf("Dev%d Chn%d failed to clear pub attr!!! error number:0x%x!!!\n", AoDevId, AoChn, s32Ret);
            printf("\033[0m");
            goto out;
        }
    }
out:
    CamOsRwsemUpRead(&_gastAoDevInfoUsr[AoDevId].stDevRwSem);
    CamOsRwsemUpRead(&_gastAoDevInfoUsr[AoDevId].astChanInfo[AoChn].stChnBaseRwSem);
    CamOsRwsemUpWrite(&_gastAoDevInfoUsr[AoDevId].astChanInfo[AoChn].stChnAlgorithmRwSem);
    return s32Ret;
}

MI_S32 MI_AO_GetVqeAttr(MI_AUDIO_DEV AoDevId, MI_AO_CHN AoChn, MI_AO_VqeConfig_t *pstVqeConfig)
{
    MI_S32 s32Ret = MI_SUCCESS;

    MI_ASSERT_FAIL("ao_api.c", 4711, (AoDevId >= 0));
    MI_ASSERT_FAIL("ao_api.c", 4711, (AoDevId < _MI_AO_GetDevNumOfChip()));
    MI_ASSERT_FAIL("ao_api.c", 4712, (AoChn >= 0));
    MI_ASSERT_FAIL("ao_api.c", 4712, (AoChn < (2)));
    MI_ASSERT_FAIL("ao_api.c", 4713, (0 != pstVqeConfig));
    CamOsRwsemDownRead(&_gastAoDevInfoUsr[AoDevId].stDevRwSem);
    CamOsRwsemDownRead(&_gastAoDevInfoUsr[AoDevId].astChanInfo[AoChn].stChnAlgorithmRwSem);
    if (_gastAoDevInfoUsr[AoDevId].bDevEnable != 1)
    {
        DBG_ERR(4720, "Dev%d has not been enabled.\n", AoDevId);
        s32Ret = MI_AO_ERR_NOT_ENABLED;
    }
    else
    {
        memcpy(pstVqeConfig, &_gastAoDevInfoUsr[AoDevId].astChanInfo[AoChn].stAoVqeConfig, sizeof(MI_AO_VqeConfig_t));
    }
    CamOsRwsemUpRead(&_gastAoDevInfoUsr[AoDevId].astChanInfo[AoChn].stChnAlgorithmRwSem);
    CamOsRwsemUpRead(&_gastAoDevInfoUsr[AoDevId].stDevRwSem);
    return s32Ret;
}

MI_S32 MI_AO_EnableVqe(MI_AUDIO_DEV AoDevId, MI_AO_CHN AoChn)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_AO_EnableVqe_t stEnableVqe;
    MI_AO_DisableVqe_t stDisableVqe;
    MI_BOOL bInitSuccess = 1;
    MI_S32 s32Err = 0;

    MI_ASSERT_FAIL("ao_api.c", 4752, (AoDevId >= 0));
    MI_ASSERT_FAIL("ao_api.c", 4752, (AoDevId < _MI_AO_GetDevNumOfChip()));
    MI_ASSERT_FAIL("ao_api.c", 4753, (AoChn >= 0));
    MI_ASSERT_FAIL("ao_api.c", 4753, (AoChn < (2)));
    CamOsRwsemDownRead(&_gastAoDevInfoUsr[AoDevId].stDevRwSem);
    CamOsRwsemDownRead(&_gastAoDevInfoUsr[AoDevId].astChanInfo[AoChn].stChnBaseRwSem);
    CamOsRwsemDownWrite(&_gastAoDevInfoUsr[AoDevId].astChanInfo[AoChn].stChnAlgorithmRwSem);
    if (_gastAoDevInfoUsr[AoDevId].bDevEnable != 1)
    {
        DBG_ERR(4761, "Dev%d has not been enabled.\n", AoDevId);
        s32Ret = MI_AO_ERR_NOT_ENABLED;
    }
    else if (_gastAoDevInfoUsr[AoDevId].astChanInfo[AoChn].bChanEnable != 1)
    {
        DBG_ERR(4768, "Dev%d Chn%d has not been enabled.\n", AoDevId, AoChn);
        s32Ret = MI_AO_ERR_NOT_ENABLED;
    }
    else if (_gastAoDevInfoUsr[AoDevId].astChanInfo[AoChn].bVqeAttrSet != 1)
    {
        DBG_ERR(4775, "Dev%d Chn%d has not been set vqe attribute.\n", AoDevId, AoChn);
        s32Ret = MI_AO_ERR_NOT_PERM;
    }
    else if (_gastAoDevInfoUsr[AoDevId].astChanInfo[AoChn].bVqeEnable == 1)
    {
        s32Ret = 0;
    }
    else if (_gastAoDevInfoUsr[AoDevId].stDevAttr.eSamplerate != E_MI_AUDIO_SAMPLE_RATE_8000 && _gastAoDevInfoUsr[AoDevId].stDevAttr.eSamplerate != E_MI_AUDIO_SAMPLE_RATE_16000 && _gastAoDevInfoUsr[AoDevId].stDevAttr.eSamplerate != E_MI_AUDIO_SAMPLE_RATE_48000)
    {
        DBG_ERR(4791, "Only support 8/16/48K sample rate!!!\n");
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
                    IaaApc_Free(_gastAoDevInfoUsr[AoDevId].astChanInfo[AoChn].hApcHandle);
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
        else if (_MI_PRINT_GetDebugLevel("ao") != 0)
        {
            printf("\033[1;31m[MI ERR ]: %s[%d]: ", __FUNCTION__, 4848);
            printf("Dev%d Chn%d failed to enable vqe!!! error number:0x%x!!!\n", AoDevId, AoChn, s32Ret);
            printf("\033[0m");
            goto out;
        }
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
            DBG_ERR(4866, "Dev%d Chn%d failed to disable vqe!!! error number:0x%x!!!\n", AoDevId, AoChn, s32Err);
        }
    }
    CamOsRwsemUpWrite(&_gastAoDevInfoUsr[AoDevId].astChanInfo[AoChn].stChnAlgorithmRwSem);
    CamOsRwsemUpRead(&_gastAoDevInfoUsr[AoDevId].astChanInfo[AoChn].stChnBaseRwSem);
    CamOsRwsemUpRead(&_gastAoDevInfoUsr[AoDevId].stDevRwSem);
    return s32Ret;
}

MI_S32 MI_AO_DisableVqe(MI_AUDIO_DEV AoDevId, MI_AO_CHN AoChn)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_AO_DisableVqe_t stDisableVqe;

    MI_ASSERT_FAIL("ao_api.c", 4889, (AoDevId >= 0));
    MI_ASSERT_FAIL("ao_api.c", 4889, (AoDevId < _MI_AO_GetDevNumOfChip()));
    MI_ASSERT_FAIL("ao_api.c", 4890, (AoChn >= 0));
    MI_ASSERT_FAIL("ao_api.c", 4890, (AoChn < (2)));
    CamOsRwsemDownRead(&_gastAoDevInfoUsr[AoDevId].stDevRwSem);
    CamOsRwsemDownRead(&_gastAoDevInfoUsr[AoDevId].astChanInfo[AoChn].stChnBaseRwSem);
    CamOsRwsemDownWrite(&_gastAoDevInfoUsr[AoDevId].astChanInfo[AoChn].stChnAlgorithmRwSem);
    if (_gastAoDevInfoUsr[AoDevId].bDevEnable != 1)
    {
        DBG_ERR(4898, "Dev%d has not been enabled.\n", AoDevId);
        s32Ret = MI_AO_ERR_NOT_ENABLED;
    }
    else if (_gastAoDevInfoUsr[AoDevId].astChanInfo[AoChn].bChanEnable != 1)
    {
        DBG_ERR(4905, "Dev%d Chn%d has not been enabled.\n", AoDevId, AoChn);
        s32Ret = MI_AO_ERR_NOT_ENABLED;
    }
    else if (_gastAoDevInfoUsr[AoDevId].astChanInfo[AoChn].bVqeAttrSet != 1)
    {
        DBG_ERR(4912, "Dev%d Chn%d has not been set vqe attribute.\n", AoDevId, AoChn);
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
                IaaApc_Free(_gastAoDevInfoUsr[AoDevId].astChanInfo[AoChn].hApcHandle);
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
        else if (_MI_PRINT_GetDebugLevel("ao") != 0)
        {
            printf("\033[1;31m[MI ERR ]: %s[%d]: ", __FUNCTION__, 4950);
            printf("Dev%d Chn%d failed to disable vqe!!! error number:0x%x!!!\n", AoDevId, AoChn, s32Ret);
            printf("\033[0m");
            goto out;
        }
    }
out:
    CamOsRwsemUpWrite(&_gastAoDevInfoUsr[AoDevId].astChanInfo[AoChn].stChnAlgorithmRwSem);
    CamOsRwsemUpRead(&_gastAoDevInfoUsr[AoDevId].astChanInfo[AoChn].stChnBaseRwSem);
    CamOsRwsemUpRead(&_gastAoDevInfoUsr[AoDevId].stDevRwSem);
    return s32Ret;
}

MI_S32 MI_AO_SetAdecAttr(MI_AUDIO_DEV AoDevId, MI_AO_CHN AoChn, MI_AO_AdecConfig_t *pstAdecConfig)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_AO_SetAdecAttr_t stSetAdecAttr;

    MI_ASSERT_FAIL("ao_api.c", 4976, (AoDevId >= 0));
    MI_ASSERT_FAIL("ao_api.c", 4976, (AoDevId < _MI_AO_GetDevNumOfChip()));
    MI_ASSERT_FAIL("ao_api.c", 4977, (AoChn >= 0));
    MI_ASSERT_FAIL("ao_api.c", 4977, (AoChn < (2)));
    MI_ASSERT_FAIL("ao_api.c", 4978, (0 != pstAdecConfig));
    CamOsRwsemDownRead(&_gastAoDevInfoUsr[AoDevId].stDevRwSem);
    CamOsRwsemDownRead(&_gastAoDevInfoUsr[AoDevId].astChanInfo[AoChn].stChnBaseRwSem);
    CamOsRwsemDownWrite(&_gastAoDevInfoUsr[AoDevId].astChanInfo[AoChn].stChnAlgorithmRwSem);
    if (pstAdecConfig->eAdecType != E_MI_AUDIO_ADEC_TYPE_G711A && pstAdecConfig->eAdecType != E_MI_AUDIO_ADEC_TYPE_G711U && pstAdecConfig->eAdecType != E_MI_AUDIO_ADEC_TYPE_G726)
    {
        DBG_ERR(4989, "Invalid AdecType[%d], Dev[%d]Chn[%d]!!!\n", pstAdecConfig->eAdecType, AoDevId, AoChn);
        s32Ret = MI_AO_ERR_ILLEGAL_PARAM;
    }
    else if (_gastAoDevInfoUsr[AoDevId].bDevEnable != 1)
    {
        DBG_ERR(4996, "Dev%d has not been enable.\n", AoDevId);
        s32Ret = MI_AO_ERR_NOT_ENABLED;
    }
    else if (_gastAoDevInfoUsr[AoDevId].astChanInfo[AoChn].bChanEnable != 1)
    {
        DBG_ERR(5003, "Dev%d Chn%d has not been enabled.\n", AoDevId, AoChn);
        s32Ret = MI_AO_ERR_NOT_ENABLED;
    }
    else if (_gastAoDevInfoUsr[AoDevId].astChanInfo[AoChn].bAdecEnable != 0)
    {
        DBG_ERR(5010, "Dev%d Chn%d has been enabled adec.\n", AoDevId, AoChn);
        s32Ret = MI_AO_ERR_NOT_PERM;
    }
    else
    {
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
        else if (_MI_PRINT_GetDebugLevel("ao") != 0)
        {
            printf("\033[1;31m[MI ERR ]: %s[%d]: ", __FUNCTION__, 5029);
            printf("Dev%d Chn%d failed to set adec attr!!! error number:0x%x!!!\n", AoDevId, AoChn, s32Ret);
            printf("\033[0m");
            goto out;
        }
    }
out:
    CamOsRwsemUpWrite(&_gastAoDevInfoUsr[AoDevId].astChanInfo[AoChn].stChnAlgorithmRwSem);
    CamOsRwsemUpRead(&_gastAoDevInfoUsr[AoDevId].astChanInfo[AoChn].stChnBaseRwSem);
    CamOsRwsemUpRead(&_gastAoDevInfoUsr[AoDevId].stDevRwSem);
    return s32Ret;
}

MI_S32 MI_AO_GetAdecAttr(MI_AUDIO_DEV AoDevId, MI_AO_CHN AoChn, MI_AO_AdecConfig_t *pstAdecConfig)
{
    MI_S32 s32Ret = MI_SUCCESS;

    MI_ASSERT_FAIL("ao_api.c", 5051, (AoDevId >= 0));
    MI_ASSERT_FAIL("ao_api.c", 5051, (AoDevId < _MI_AO_GetDevNumOfChip()));
    MI_ASSERT_FAIL("ao_api.c", 5052, (AoChn >= 0));
    MI_ASSERT_FAIL("ao_api.c", 5052, (AoChn < (2)));
    MI_ASSERT_FAIL("ao_api.c", 5053, (0 != pstAdecConfig));
    CamOsRwsemDownRead(&_gastAoDevInfoUsr[AoDevId].stDevRwSem);
    CamOsRwsemDownRead(&_gastAoDevInfoUsr[AoDevId].astChanInfo[AoChn].stChnAlgorithmRwSem);
    if (_gastAoDevInfoUsr[AoDevId].bDevEnable != 1)
    {
        DBG_ERR(5060, "Dev%d has not been enable.\n", AoDevId);
        s32Ret = MI_AO_ERR_NOT_ENABLED;
    }
    else
    {
        memcpy(pstAdecConfig, &_gastAoDevInfoUsr[AoDevId].astChanInfo[AoChn].stAoAdecConfig, sizeof(MI_AO_AdecConfig_t));
    }
    CamOsRwsemUpRead(&_gastAoDevInfoUsr[AoDevId].astChanInfo[AoChn].stChnAlgorithmRwSem);
    CamOsRwsemUpRead(&_gastAoDevInfoUsr[AoDevId].stDevRwSem);
    return s32Ret;
}

MI_S32 MI_AO_EnableAdec(MI_AUDIO_DEV AoDevId, MI_AO_CHN AoChn)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_AO_EnableAdec_t stEnableAdec;
    MI_AO_DisableAdec_t stDisableAdec;
    MI_BOOL bInitSuccess = 1;
    MI_S32 s32Err = 0;

    MI_ASSERT_FAIL("ao_api.c", 5093, (AoDevId >= 0));
    MI_ASSERT_FAIL("ao_api.c", 5093, (AoDevId < _MI_AO_GetDevNumOfChip()));
    MI_ASSERT_FAIL("ao_api.c", 5094, (AoChn >= 0));
    MI_ASSERT_FAIL("ao_api.c", 5094, (AoChn < (2)));
    CamOsRwsemDownRead(&_gastAoDevInfoUsr[AoDevId].stDevRwSem);
    CamOsRwsemDownRead(&_gastAoDevInfoUsr[AoDevId].astChanInfo[AoChn].stChnBaseRwSem);
    CamOsRwsemDownWrite(&_gastAoDevInfoUsr[AoDevId].astChanInfo[AoChn].stChnAlgorithmRwSem);
    if (_gastAoDevInfoUsr[AoDevId].bDevEnable != 1)
    {
        DBG_ERR(5102, "Dev%d has not been enable.\n", AoDevId);
        s32Ret = MI_AO_ERR_NOT_ENABLED;
    }
    else if (_gastAoDevInfoUsr[AoDevId].astChanInfo[AoChn].bChanEnable != 1)
    {
        DBG_WRN(5109, "Dev%d Chn%d is not enable\n", AoDevId, AoChn);
        s32Ret = MI_AO_ERR_NOT_ENABLED;
    }
    else if (_gastAoDevInfoUsr[AoDevId].astChanInfo[AoChn].bAdecAttrSet != 1)
    {
        DBG_WRN(5116, "Dev%d Chn%d Adec Attr is not set\n", AoDevId, AoChn);
        s32Ret = MI_AO_ERR_NOT_PERM;
    }
    else if (_gastAoDevInfoUsr[AoDevId].astChanInfo[AoChn].bAdecEnable == 1)
    {
        s32Ret = 0;
    }
    else
    {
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
        else if (_MI_PRINT_GetDebugLevel("ao") != 0)
        {
            printf("\033[1;31m[MI ERR ]: %s[%d]: ", __FUNCTION__, 5173);
            printf("Dev%d Chn%d failed to enable adec!!! error number:0x%x!!!\n", AoDevId, AoChn, s32Ret);
            printf("\033[0m");
            goto out;
        }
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
            DBG_ERR(5189, "Dev%d Chn%d failed to disable adec!!! error number:0x%x!!!\n", AoDevId, AoChn, s32Err);
        }
    }
    CamOsRwsemUpWrite(&_gastAoDevInfoUsr[AoDevId].astChanInfo[AoChn].stChnAlgorithmRwSem);
    CamOsRwsemUpRead(&_gastAoDevInfoUsr[AoDevId].astChanInfo[AoChn].stChnBaseRwSem);
    CamOsRwsemUpRead(&_gastAoDevInfoUsr[AoDevId].stDevRwSem);
    return s32Ret;
}

MI_S32 MI_AO_DisableAdec(MI_AUDIO_DEV AoDevId, MI_AO_CHN AoChn)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_AO_DisableAdec_t stDisableAdec;

    MI_ASSERT_FAIL("ao_api.c", 5212, (AoDevId >= 0));
    MI_ASSERT_FAIL("ao_api.c", 5212, (AoDevId < _MI_AO_GetDevNumOfChip()));
    MI_ASSERT_FAIL("ao_api.c", 5213, (AoChn >= 0));
    MI_ASSERT_FAIL("ao_api.c", 5213, (AoChn < (2)));
    CamOsRwsemDownRead(&_gastAoDevInfoUsr[AoDevId].stDevRwSem);
    CamOsRwsemDownRead(&_gastAoDevInfoUsr[AoDevId].astChanInfo[AoChn].stChnBaseRwSem);
    CamOsRwsemDownWrite(&_gastAoDevInfoUsr[AoDevId].astChanInfo[AoChn].stChnAlgorithmRwSem);
    if (_gastAoDevInfoUsr[AoDevId].bDevEnable != 1)
    {
        DBG_ERR(5221, "Dev%d has not been enable.\n", AoDevId);
        s32Ret = MI_AO_ERR_NOT_ENABLED;
    }
    else if (_gastAoDevInfoUsr[AoDevId].astChanInfo[AoChn].bChanEnable != 1)
    {
        DBG_WRN(5228, "Dev%d Chn%d is not enable\n", AoDevId, AoChn);
        s32Ret = MI_AO_ERR_NOT_ENABLED;
    }
    else if (_gastAoDevInfoUsr[AoDevId].astChanInfo[AoChn].bAdecAttrSet != 1)
    {
        DBG_WRN(5235, "Dev%d Chn%d Aenc Attr is not set\n", AoDevId, AoChn);
        s32Ret = MI_AO_ERR_NOT_PERM;
    }
    else if (_gastAoDevInfoUsr[AoDevId].astChanInfo[AoChn].bAdecEnable == 0)
    {
        s32Ret = 0;
    }
    else
    {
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
        else if (_MI_PRINT_GetDebugLevel("ao") != 0)
        {
            printf("\033[1;31m[MI ERR ]: %s[%d]: ", __FUNCTION__, 5266);
            printf("Dev%d Chn%d failed to disable adec!!! error number:0x%x!!!\n", AoDevId, AoChn, s32Ret);
            printf("\033[0m");
            goto out;
        }
    }
out:
    CamOsRwsemUpWrite(&_gastAoDevInfoUsr[AoDevId].astChanInfo[AoChn].stChnAlgorithmRwSem);
    CamOsRwsemUpRead(&_gastAoDevInfoUsr[AoDevId].astChanInfo[AoChn].stChnBaseRwSem);
    CamOsRwsemUpRead(&_gastAoDevInfoUsr[AoDevId].stDevRwSem);
    return s32Ret;
}

MI_S32 MI_AO_InitDev(MI_AO_InitParam_t *pstInitParam)
{
    MI_S32 s32Ret = MI_SUCCESS;

    s32Ret = _MI_WRAPPER_DEVICE_Open();
    if (s32Ret < 0)
    {
        return 31;
    }
    return 0;
}

MI_S32 MI_AO_DeInitDev(void)
{
    MI_S32 s32Ret = MI_SUCCESS;

    s32Ret = MI_SYSCALL_CLOSE();
    return s32Ret;
}
